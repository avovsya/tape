#include "PlaybackEngine.h"

PlaybackEngine::PlaybackEngine(RecordingEngine& recordingEngineRef)
    : recordingEngine(recordingEngineRef)
    , currentSampleRate(44100.0)
    , currentBlockSize(512)
{
    previewBuffer.setSize(2, 1024);
    previewBuffer.clear();
}

void PlaybackEngine::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    currentBlockSize = samplesPerBlock;

    previewBuffer.setSize(2, samplesPerBlock);
    previewBuffer.clear();

    playbackPosition.store(0);
    playbackStartSample.store(0);
    playbackEndSample.store(0);
    playbackVelocity.store(1.0f);
    playbackPitchRatio.store(1.0f);
    isPlayingPreview.store(false);

    currentPlayheadPosition.store(0.0f);
    playheadActive.store(false);

    scrubActive.store(false);
    scrubVelocity.store(0.0f);
    scrubPosition.store(0.0f);
}

void PlaybackEngine::releaseResources()
{
    if (isPlayingPreview.load())
        stopSamplePlayback();

    previewBuffer.clear();
}

void PlaybackEngine::startSamplePlayback(const juce::AudioBuffer<float>& sampleBuffer)
{
    juce::ScopedLock lock(previewBufferLock);

    previewBuffer.makeCopyOf(sampleBuffer);
    playbackPosition.store(0);
    playbackStartSample.store(0);
    playbackEndSample.store(sampleBuffer.getNumSamples());
    playbackVelocity.store(1.0f);
    playbackPitchRatio.store(1.0f);
    isPlayingPreview.store(true);

    currentPlayheadPosition.store(0.0f);
    playheadActive.store(false);
}

void PlaybackEngine::startSlicePlaybackFromRecordingBuffer(int startSample, int endSample, float velocity, float pitchRatio, PlaybackDirection direction)
{
    juce::ScopedLock lock(previewBufferLock);

    int bufferSize = recordingEngine.getRecordingBuffer().getNumSamples();

    int absoluteStart = startSample % bufferSize;
    int absoluteEnd = endSample % bufferSize;
    int sliceLength = endSample - startSample;

    if (sliceLength > 0)
    {
        positionMapper = PlaybackPositionMapperFactory::createMapper(direction);

        playbackPosition.store(0.0f);
        playbackStartSample.store(absoluteStart);
        playbackEndSample.store(absoluteEnd);
        playbackVelocity.store(AudioUtilities::clamp(velocity, MIN_VELOCITY, MAX_VELOCITY));
        playbackPitchRatio.store(AudioUtilities::clampPitchRatio(pitchRatio));
        isPlayingPreview.store(true);

        previewBuffer.setSize(recordingEngine.getRecordingBuffer().getNumChannels(), 0);

        currentPlayheadPosition.store(positionMapper->getInitialPosition());
        playheadActive.store(false);
    }
}

void PlaybackEngine::stopSamplePlayback()
{
    juce::ScopedLock lock(previewBufferLock);

    isPlayingPreview.store(false);
    playbackPosition.store(0.0f);
    playbackStartSample.store(0);
    playbackEndSample.store(0);
    playbackVelocity.store(1.0f);
    playbackPitchRatio.store(1.0f);
    positionMapper.reset();

    currentPlayheadPosition.store(0.0f);
    playheadActive.store(false);
}

bool PlaybackEngine::isPlayingSample() const
{
    return isPlayingPreview.load();
}

void PlaybackEngine::startScrubPlayback()
{
    scrubActive.store(true);
    scrubVelocity.store(0.0f);
    playheadActive.store(true);
}

void PlaybackEngine::updateScrubVelocity(float velocity)
{
    scrubVelocity.store(velocity);
}

void PlaybackEngine::stopScrubPlayback()
{
    scrubActive.store(false);
    scrubVelocity.store(0.0f);
}

bool PlaybackEngine::isScrubbing() const
{
    return scrubActive.load();
}

void PlaybackEngine::setScrubPosition(float normalizedPosition)
{
    scrubPosition.store(juce::jlimit(0.0f, 1.0f, normalizedPosition));
    currentPlayheadPosition.store(scrubPosition.load());
}

void PlaybackEngine::processScrubPlayback(juce::AudioBuffer<float>& buffer)
{
    if (!scrubActive.load())
        return;

    int recordingLength = recordingEngine.getRecordingLengthInSamples();
    if (recordingLength <= 0)
        return;

    // Velocity is now in samples/second from TapeWheelDisplay
    float velocity = scrubVelocity.load();
    float currentPos = scrubPosition.load();  // Normalized 0.0-1.0

    // If velocity is essentially zero, don't play audio
    if (std::abs(velocity) < 1.0f)
        return;

    int numSamples = buffer.getNumSamples();
    int numChannels = juce::jmin(buffer.getNumChannels(), recordingEngine.getRecordingBuffer().getNumChannels());

    // Calculate position increment per output sample
    // velocity is in samples/second, so divide by sample rate to get samples per output sample
    float samplesPerOutputSample = velocity / static_cast<float>(currentSampleRate);

    // Convert current normalized position to sample position
    float currentSamplePos = currentPos * static_cast<float>(recordingLength);

    const auto& recordingBuffer = recordingEngine.getRecordingBuffer();

    for (int channel = 0; channel < numChannels; ++channel)
    {
        auto* outputData = buffer.getWritePointer(channel);

        for (int i = 0; i < numSamples; ++i)
        {
            // Calculate source position for this output sample
            float sourcePos = currentSamplePos + (static_cast<float>(i) * samplesPerOutputSample);

            // Wrap position for looping behavior (fmod handles negative values correctly with adjustment)
            float wrappedPos = std::fmod(sourcePos, static_cast<float>(recordingLength));
            if (wrappedPos < 0.0f)
                wrappedPos += static_cast<float>(recordingLength);

            // Use Hermite interpolation for high-quality scrub audio
            float interpolatedSample = AudioUtilities::readSampleHermite(
                recordingBuffer, channel, wrappedPos, recordingLength);

            // Apply velocity-based gain (quieter at slower speeds, max at normal speed)
            float normalSpeed = static_cast<float>(currentSampleRate);  // 1x = sample rate
            float speedRatio = std::abs(velocity) / normalSpeed;
            float gainFactor = juce::jmin(1.0f, speedRatio);

            outputData[i] += interpolatedSample * gainFactor;
        }
    }

    // Update position for next buffer
    float totalIncrement = static_cast<float>(numSamples) * samplesPerOutputSample;
    float newSamplePos = currentSamplePos + totalIncrement;

    // Wrap position for looping
    newSamplePos = std::fmod(newSamplePos, static_cast<float>(recordingLength));
    if (newSamplePos < 0.0f)
        newSamplePos += static_cast<float>(recordingLength);

    // Convert back to normalized position
    float newPos = newSamplePos / static_cast<float>(recordingLength);
    scrubPosition.store(newPos);
    currentPlayheadPosition.store(newPos);
}

void PlaybackEngine::processPlayback(juce::AudioBuffer<float>& buffer)
{
    // Process scrub playback if active
    if (scrubActive.load())
    {
        processScrubPlayback(buffer);
        return;
    }

    if (!isPlayingPreview.load() || !positionMapper)
        return;

    juce::ScopedLock lock(previewBufferLock);

    auto logicalPos = playbackPosition.load();
    auto startSample = playbackStartSample.load();
    auto endSample = playbackEndSample.load();
    int bufferSize = recordingEngine.getRecordingBuffer().getNumSamples();
    float velocityGain = playbackVelocity.load();
    float pitchRatio = playbackPitchRatio.load();

    int sliceLength = endSample - startSample;
    if (sliceLength <= 0)
    {
        stopSamplePlayback();
        return;
    }

    float physicalPos = positionMapper->mapLogicalToPhysical(logicalPos, startSample, endSample);
    int relativePos = positionMapper->getRelativePosition(logicalPos, physicalPos, startSample, endSample);

    int maxSamplesToPlay = calculateSamplesToPlay(bufferSize, startSample, endSample, relativePos);
    auto samplesToPlay = juce::jmin(buffer.getNumSamples(), juce::jmax(0, maxSamplesToPlay));

    if (samplesToPlay > 0)
    {
        for (int channel = 0; channel < juce::jmin(buffer.getNumChannels(), recordingEngine.getRecordingBuffer().getNumChannels()); ++channel)
        {
            auto* outputData = buffer.getWritePointer(channel);

            for (int sample = 0; sample < samplesToPlay; ++sample)
            {
                float sampleIncrement = positionMapper->getLogicalIncrement(sliceLength, pitchRatio);
                float sampleLogicalPos = logicalPos + (sample * sampleIncrement);
                float samplePhysicalPos = positionMapper->mapLogicalToPhysical(sampleLogicalPos, startSample, endSample);
                float sourcePos = samplePhysicalPos - static_cast<float>(startSample);

                float interpolatedSample = AudioUtilities::readPitchShiftedSample(
                    recordingEngine.getRecordingBuffer(), channel, startSample, sourcePos, bufferSize);

                outputData[sample] += interpolatedSample * velocityGain;
            }
        }

        float sampleIncrement = positionMapper->getLogicalIncrement(sliceLength, pitchRatio);
        float newLogicalPos = logicalPos + (samplesToPlay * sampleIncrement);
        playbackPosition.store(newLogicalPos);

        float displayPos = positionMapper->getDisplayPosition(newLogicalPos);
        currentPlayheadPosition.store(displayPos);
        playheadActive.store(true);

        // Check if playback should continue
        if (!positionMapper->shouldContinue(newLogicalPos))
        {
            stopSamplePlayback();
        }
    }
    else
    {
        stopSamplePlayback();
    }
}

float PlaybackEngine::getCurrentPlayheadPosition() const { return currentPlayheadPosition.load(); }
bool PlaybackEngine::isPlayheadActive() const { return playheadActive.load(); }

PlaybackDirection PlaybackEngine::getCurrentPlaybackDirection() const
{
    if (positionMapper)
        return positionMapper->getDirection();
    return PlaybackDirection::Forward;
}

void PlaybackEngine::setPlayheadPosition(float position)
{
    currentPlayheadPosition.store(AudioUtilities::clamp(position, MIN_PLAYHEAD_POSITION, MAX_PLAYHEAD_POSITION));
}

void PlaybackEngine::setPlayheadActive(bool active) { playheadActive.store(active); }

int PlaybackEngine::getPlaybackPosition() const { return playbackPosition.load(); }
int PlaybackEngine::getPlaybackStartSample() const { return playbackStartSample.load(); }
int PlaybackEngine::getPlaybackEndSample() const { return playbackEndSample.load(); }
float PlaybackEngine::getPlaybackVelocity() const { return playbackVelocity.load(); }
float PlaybackEngine::getPlaybackPitchRatio() const { return playbackPitchRatio.load(); }

void PlaybackEngine::getStateInformation(juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream(destData, true);

    stream.writeBool(isPlayingPreview.load());
    stream.writeInt(playbackPosition.load());
    stream.writeInt(playbackStartSample.load());
    stream.writeInt(playbackEndSample.load());
    stream.writeFloat(playbackVelocity.load());
    stream.writeFloat(playbackPitchRatio.load());

    stream.writeFloat(currentPlayheadPosition.load());
    stream.writeBool(playheadActive.load());

    int bufferSize = previewBuffer.getNumSamples();
    int numChannels = previewBuffer.getNumChannels();
    stream.writeInt(bufferSize);
    stream.writeInt(numChannels);

    for (int channel = 0; channel < numChannels; ++channel)
    {
        auto* channelData = previewBuffer.getReadPointer(channel);
        stream.write(channelData, bufferSize * sizeof(float));
    }
}

void PlaybackEngine::setStateInformation(const void* data, int sizeInBytes)
{
    if (sizeInBytes <= 0)
        return;

    juce::MemoryInputStream stream(data, sizeInBytes, false);

    isPlayingPreview.store(stream.readBool());
    playbackPosition.store(stream.readInt());
    playbackStartSample.store(stream.readInt());
    playbackEndSample.store(stream.readInt());
    playbackVelocity.store(stream.readFloat());
    playbackPitchRatio.store(stream.readFloat());

    currentPlayheadPosition.store(stream.readFloat());
    playheadActive.store(stream.readBool());

    int bufferSize = stream.readInt();
    int numChannels = stream.readInt();

    if (bufferSize > 0 && numChannels > 0)
    {
        previewBuffer.setSize(numChannels, bufferSize);

        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto* channelData = previewBuffer.getWritePointer(channel);
            stream.read(channelData, bufferSize * sizeof(float));
        }
    }
}

int PlaybackEngine::calculateSamplesToPlay(int bufferSize, int startSample, int endSample, int currentPos) const
{
    // Always use Trigger mode - play until end of slice
    int sliceLength = AudioUtilities::calculateSliceLength(startSample, endSample, bufferSize);
    return juce::jmin(currentBlockSize, sliceLength - currentPos);
}
