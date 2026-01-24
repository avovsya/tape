#include <cstdint>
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

    // Reset marker and motor state
    playbackMarkerSample.store(0);
    motorEnabled.store(false);
    motorPaused.store(false);
    motorSpeed.store(1.0f);

    // Reset audio quality state
    smoothedVelocity = 0.0f;
    smoothedGain = 1.0f;
    lastVelocitySign = 1.0f;
    crossfadeSamplesTotal = 0;
    crossfadeSamplesRemaining = 0;
    motorEnvelopeGain = 0.0f;
    motorWasEnabled = false;

    // Legacy state reset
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

// === SINGLE SOURCE OF TRUTH: Marker Position ===

float PlaybackEngine::getNormalizedPosition() const
{
    int recordingLength = recordingEngine.getRecordingLengthInSamples();
    if (recordingLength <= 0)
        return 0.0f;

    int64_t marker = playbackMarkerSample.load(std::memory_order_relaxed);
    int wrappedPos = wrapMarkerToBuffer(marker, recordingLength);
    return static_cast<float>(wrappedPos) / static_cast<float>(recordingLength);
}

int64_t PlaybackEngine::getMarkerSample() const
{
    return playbackMarkerSample.load(std::memory_order_relaxed);
}

void PlaybackEngine::scrubByDelta(int64_t deltaSamples)
{
    // Atomic read-modify-write to prevent race conditions
    playbackMarkerSample.fetch_add(deltaSamples, std::memory_order_relaxed);

    // Update legacy state for compatibility
    float newPos = getNormalizedPosition();
    scrubPosition.store(newPos);
    currentPlayheadPosition.store(newPos);
}

void PlaybackEngine::setMarkerSample(int64_t samplePosition)
{
    playbackMarkerSample.store(samplePosition, std::memory_order_relaxed);

    // Update legacy state
    float newPos = getNormalizedPosition();
    scrubPosition.store(newPos);
    currentPlayheadPosition.store(newPos);
}

int PlaybackEngine::wrapMarkerToBuffer(int64_t marker, int bufferLength) const
{
    if (bufferLength <= 0)
        return 0;

    // Handle negative values correctly
    int64_t wrapped = marker % bufferLength;
    if (wrapped < 0)
        wrapped += bufferLength;

    return static_cast<int>(wrapped);
}

// === MOTOR PLAYBACK ===

void PlaybackEngine::setMotorEnabled(bool enabled)
{
    motorEnabled.store(enabled, std::memory_order_relaxed);

    // Legacy compatibility
    scrubActive.store(enabled);
    playheadActive.store(enabled);
}

bool PlaybackEngine::isMotorEnabled() const
{
    return motorEnabled.load(std::memory_order_relaxed);
}

void PlaybackEngine::setMotorSpeed(float speedMultiplier)
{
    motorSpeed.store(juce::jlimit(0.0f, 4.0f, speedMultiplier), std::memory_order_relaxed);
}

float PlaybackEngine::getMotorSpeed() const
{
    return motorSpeed.load(std::memory_order_relaxed);
}

void PlaybackEngine::pauseMotor()
{
    motorPaused.store(true, std::memory_order_relaxed);
}

void PlaybackEngine::resumeMotor()
{
    motorPaused.store(false, std::memory_order_relaxed);

    // When motor resumes, stop scrub mode so motor takes over
    if (motorEnabled.load(std::memory_order_relaxed))
    {
        scrubActive.store(false);
        scrubVelocity.store(0.0f);
    }
}

bool PlaybackEngine::isMotorPaused() const
{
    return motorPaused.load(std::memory_order_relaxed);
}

// === AUDIO PROCESSING ===

void PlaybackEngine::processPlayback(juce::AudioBuffer<float>& buffer)
{
    // Process motor/scrub playback (new system)
    bool motor = motorEnabled.load(std::memory_order_relaxed);
    bool paused = motorPaused.load(std::memory_order_relaxed);

    if (motor || scrubActive.load())
    {
        processMotorPlayback(buffer);
    }

    // Process legacy slice playback if active
    if (isPlayingPreview.load() && positionMapper)
    {
        processSlicePlayback(buffer);
    }
}

void PlaybackEngine::processMotorPlayback(juce::AudioBuffer<float>& buffer)
{
    int recordingLength = recordingEngine.getRecordingLengthInSamples();
    if (recordingLength <= 0)
        return;

    int numSamples = buffer.getNumSamples();
    int numChannels = juce::jmin(buffer.getNumChannels(),
                                  recordingEngine.getRecordingBuffer().getNumChannels());

    // Read atomic state at start of buffer
    int64_t marker = playbackMarkerSample.load(std::memory_order_relaxed);
    bool motor = motorEnabled.load(std::memory_order_relaxed);
    bool paused = motorPaused.load(std::memory_order_relaxed);
    float speed = motorSpeed.load(std::memory_order_relaxed);

    // Calculate target velocity (samples per second)
    // Priority: motor (when running and not paused) > scrub velocity
    float targetVelocity = 0.0f;

    if (motor && !paused)
    {
        // Motor is running - use motor speed
        targetVelocity = static_cast<float>(currentSampleRate) * speed;
    }
    else
    {
        // Motor paused or off - use scrub velocity if any
        float legacyScrubVel = scrubVelocity.load(std::memory_order_relaxed);
        if (std::abs(legacyScrubVel) > 1.0f)
        {
            targetVelocity = legacyScrubVel;
        }
    }

    // Calculate smoothing coefficients
    float velSmoothCoeff = 1.0f - std::exp(-1.0f / (VELOCITY_SMOOTHING_MS * 0.001f * static_cast<float>(currentSampleRate)));
    float gainSmoothCoeff = 1.0f - std::exp(-1.0f / (GAIN_SMOOTHING_MS * 0.001f * static_cast<float>(currentSampleRate)));

    // Audio envelope - enabled when motor running OR scrubbing with velocity
    bool scrubbing = scrubActive.load(std::memory_order_relaxed);
    bool shouldPlayAudio = (motor && !paused) || (scrubbing && std::abs(targetVelocity) > 1.0f);
    float targetMotorEnvelope = shouldPlayAudio ? 1.0f : 0.0f;

    // Check for direction change (sign of velocity crosses zero)
    float currentVelocitySign = (targetVelocity >= 0.0f) ? 1.0f : -1.0f;
    bool directionChanged = (currentVelocitySign != lastVelocitySign) &&
                            (std::abs(smoothedVelocity) > static_cast<float>(currentSampleRate) * 0.01f);

    if (directionChanged && crossfadeSamplesRemaining <= 0)
    {
        // Start direction change crossfade
        crossfadeSamplesTotal = static_cast<int>(CROSSFADE_MS * 0.001f * currentSampleRate);
        crossfadeSamplesRemaining = crossfadeSamplesTotal;
        preReversalMarker = marker;
    }
    lastVelocitySign = currentVelocitySign;

    const auto& recordingBuffer = recordingEngine.getRecordingBuffer();

    for (int i = 0; i < numSamples; ++i)
    {
        // Smooth velocity
        smoothedVelocity += (targetVelocity - smoothedVelocity) * velSmoothCoeff;

        // Smooth motor envelope
        motorEnvelopeGain += (targetMotorEnvelope - motorEnvelopeGain) * gainSmoothCoeff;

        // Calculate target gain based on speed ratio (quieter at slow speeds)
        float absVelocity = std::abs(smoothedVelocity);
        float targetGain = juce::jmin(1.0f, absVelocity / static_cast<float>(currentSampleRate));
        smoothedGain += (targetGain - smoothedGain) * gainSmoothCoeff;

        // Skip audio output if velocity is essentially zero
        if (absVelocity < 1.0f)
            continue;

        // Calculate position increment per sample
        float samplesPerOutputSample = smoothedVelocity / static_cast<float>(currentSampleRate);

        // Current read position
        float readPos = static_cast<float>(wrapMarkerToBuffer(marker, recordingLength));
        readPos += static_cast<float>(i) * samplesPerOutputSample;

        // Handle direction change crossfade
        float crossfadeMix = 1.0f;
        float preReversalSample = 0.0f;

        if (crossfadeSamplesRemaining > 0)
        {
            crossfadeMix = 1.0f - (static_cast<float>(crossfadeSamplesRemaining) /
                                   static_cast<float>(crossfadeSamplesTotal));

            // Read from pre-reversal position (fading out)
            float preRevPos = static_cast<float>(wrapMarkerToBuffer(preReversalMarker, recordingLength));
            // Continue in old direction
            float oldDirection = (lastVelocitySign < 0) ? 1.0f : -1.0f;  // Opposite of new direction
            preRevPos += static_cast<float>(crossfadeSamplesTotal - crossfadeSamplesRemaining) *
                         oldDirection * std::abs(samplesPerOutputSample);

            crossfadeSamplesRemaining--;
        }

        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto* outputData = buffer.getWritePointer(channel);

            // Read current position sample with Hermite interpolation
            float wrappedPos = std::fmod(readPos, static_cast<float>(recordingLength));
            if (wrappedPos < 0.0f)
                wrappedPos += static_cast<float>(recordingLength);

            float sample = AudioUtilities::readSampleHermite(
                recordingBuffer, channel, wrappedPos, recordingLength);

            // Apply crossfade if active
            if (crossfadeSamplesRemaining > 0 || crossfadeMix < 1.0f)
            {
                float preRevWrapped = std::fmod(readPos - samplesPerOutputSample * 2.0f,
                                                static_cast<float>(recordingLength));
                if (preRevWrapped < 0.0f)
                    preRevWrapped += static_cast<float>(recordingLength);

                float oldSample = AudioUtilities::readSampleHermite(
                    recordingBuffer, channel, preRevWrapped, recordingLength);

                sample = oldSample * (1.0f - crossfadeMix) + sample * crossfadeMix;
            }

            // Apply gain and motor envelope
            float finalGain = smoothedGain * motorEnvelopeGain;
            outputData[i] += sample * finalGain;
        }
    }

    // Advance marker based on velocity
    if (std::abs(smoothedVelocity) > 1.0f)
    {
        int64_t advancement = static_cast<int64_t>(smoothedVelocity / static_cast<float>(currentSampleRate) *
                                                    static_cast<float>(numSamples));
        playbackMarkerSample.fetch_add(advancement, std::memory_order_relaxed);
    }
    else if (motor && !paused)
    {
        // Motor running at normal speed
        int64_t advancement = static_cast<int64_t>(static_cast<float>(numSamples) * speed);
        playbackMarkerSample.fetch_add(advancement, std::memory_order_relaxed);
    }

    // Update legacy position state
    float newPos = getNormalizedPosition();
    currentPlayheadPosition.store(newPos, std::memory_order_relaxed);
    scrubPosition.store(newPos, std::memory_order_relaxed);

    motorWasEnabled = motor;
}

void PlaybackEngine::processSlicePlayback(juce::AudioBuffer<float>& buffer)
{
    // Legacy slice playback implementation (unchanged from original)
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
        for (int channel = 0; channel < juce::jmin(buffer.getNumChannels(),
                                                    recordingEngine.getRecordingBuffer().getNumChannels()); ++channel)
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

// === LEGACY METHODS (kept for compatibility) ===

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

void PlaybackEngine::startSlicePlaybackFromRecordingBuffer(int startSample, int endSample,
                                                           float velocity, float pitchRatio,
                                                           PlaybackDirection direction)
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
    return scrubActive.load() || motorEnabled.load();
}

void PlaybackEngine::setScrubPosition(float normalizedPosition)
{
    normalizedPosition = juce::jlimit(0.0f, 1.0f, normalizedPosition);
    scrubPosition.store(normalizedPosition);
    currentPlayheadPosition.store(normalizedPosition);

    // Update marker to match
    int recordingLength = recordingEngine.getRecordingLengthInSamples();
    if (recordingLength > 0)
    {
        int64_t newMarker = static_cast<int64_t>(normalizedPosition * recordingLength);
        playbackMarkerSample.store(newMarker, std::memory_order_relaxed);
    }
}

float PlaybackEngine::getCurrentPlayheadPosition() const
{
    return getNormalizedPosition();
}

bool PlaybackEngine::isPlayheadActive() const
{
    return playheadActive.load() || motorEnabled.load();
}

PlaybackDirection PlaybackEngine::getCurrentPlaybackDirection() const
{
    if (positionMapper)
        return positionMapper->getDirection();
    return PlaybackDirection::Forward;
}

void PlaybackEngine::setPlayheadPosition(float position)
{
    setScrubPosition(position);
}

void PlaybackEngine::setPlayheadActive(bool active)
{
    playheadActive.store(active);
}

int PlaybackEngine::getPlaybackPosition() const
{
    return static_cast<int>(playbackPosition.load());
}

int PlaybackEngine::getPlaybackStartSample() const
{
    return playbackStartSample.load();
}

int PlaybackEngine::getPlaybackEndSample() const
{
    return playbackEndSample.load();
}

float PlaybackEngine::getPlaybackVelocity() const
{
    return playbackVelocity.load();
}

float PlaybackEngine::getPlaybackPitchRatio() const
{
    return playbackPitchRatio.load();
}

// === STATE PERSISTENCE ===

void PlaybackEngine::getStateInformation(juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream(destData, true);

    // New marker state
    stream.writeInt64(playbackMarkerSample.load());
    stream.writeBool(motorEnabled.load());
    stream.writeFloat(motorSpeed.load());

    // Legacy state for compatibility
    stream.writeBool(isPlayingPreview.load());
    stream.writeInt(static_cast<int>(playbackPosition.load()));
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

    // New marker state
    playbackMarkerSample.store(stream.readInt64());
    motorEnabled.store(stream.readBool());
    motorSpeed.store(stream.readFloat());

    // Legacy state
    isPlayingPreview.store(stream.readBool());
    playbackPosition.store(static_cast<float>(stream.readInt()));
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
    int sliceLength = AudioUtilities::calculateSliceLength(startSample, endSample, bufferSize);
    return juce::jmin(currentBlockSize, sliceLength - currentPos);
}
