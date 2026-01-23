#include "RecordingEngine.h"

RecordingEngine::RecordingEngine(ParameterManager& paramManager, TempoSync& sync)
    : parameterManager(paramManager)
    , tempoSync(sync)
    , currentSampleRate(44100.0)
    , currentBlockSize(512)
{
    if (recordingBuffer.getNumSamples() == 0)
    {
        recordingBuffer.setSize(2, 1024);
        recordingBuffer.clear();
    }
}

void RecordingEngine::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    // Handle sample rate changes: scale fixed length proportionally
    if (hasFixedLength.load() && recordedSampleRate > 0.0 && sampleRate != recordedSampleRate)
    {
        double scaleFactor = sampleRate / recordedSampleRate;
        int oldFixedLength = fixedRecordingLengthSamples.load();
        int newFixedLength = static_cast<int>(oldFixedLength * scaleFactor);
        fixedRecordingLengthSamples.store(newFixedLength);
        recordedSampleRate = sampleRate;
    }

    currentSampleRate = sampleRate;
    currentBlockSize = samplesPerBlock;

    bool hasExistingAudio = newRecordingAvailable.load() && recordingPosition.load() > 0;
    int existingRecordingPosition = recordingPosition.load();

    static bool audioAlreadyPreserved = false;
    if (hasExistingAudio && audioAlreadyPreserved)
        return;

    int bufferSize = static_cast<int>(sampleRate * 60); // 1 minute buffer
    bufferSize = juce::jlimit(MIN_BUFFER_SIZE, MAX_BUFFER_SIZE, bufferSize);

    if (hasExistingAudio)
    {
        juce::AudioBuffer<float> tempBuffer;
        tempBuffer.makeCopyOf(recordingBuffer);

        recordingBuffer.setSize(2, bufferSize);
        recordingBuffer.clear();

        int copyLength = juce::jmin(existingRecordingPosition, bufferSize);
        for (int channel = 0; channel < juce::jmin(tempBuffer.getNumChannels(), recordingBuffer.getNumChannels()); ++channel)
        {
            recordingBuffer.copyFrom(channel, 0, tempBuffer, channel, 0, copyLength);
        }
        recordingPosition.store(copyLength);
        audioAlreadyPreserved = true;
    }
    else
    {
        recordingBuffer.setSize(2, bufferSize);
        recordingBuffer.clear();
        recordingPosition.store(0);
        recordingActive.store(false);
        recordingArmed.store(false);
        newRecordingAvailable.store(false);
        lastAttemptedBar.store(-1);
        continuousRecording.store(false);
        stopContinuousAtEndOfQuantization.store(false);
        audioAlreadyPreserved = false;
    }
}

void RecordingEngine::releaseResources()
{
    if (recordingActive.load())
        stopRecording();

    if (!newRecordingAvailable.load() || recordingPosition.load() == 0)
        recordingBuffer.clear();
}

void RecordingEngine::setRecordingArmed(bool armed)
{
    recordingArmed.store(armed);

    if (armed)
        lastAttemptedBar.store(-1);

    if (!armed && recordingActive.load())
        stopRecording();
}

bool RecordingEngine::isRecordingArmed() const { return recordingArmed.load(); }
bool RecordingEngine::isRecording() const { return recordingActive.load(); }
bool RecordingEngine::hasNewRecording() const { return newRecordingAvailable.load(); }
bool RecordingEngine::getContinuousRecording() const { return continuousRecording.load(); }
void RecordingEngine::clearNewRecordingFlag() { newRecordingAvailable.store(false); }

void RecordingEngine::startRecording()
{
    juce::ScopedLock lock(recordingBufferLock);

    double currentBPM = tempoSync.getCurrentTempo();
    if (currentBPM <= 0.0)
        currentBPM = 120.0;

    recordedBPM.store(currentBPM);
    recordedSampleRate = currentSampleRate;

    int recordingLengthBars = parameterManager.getRecordingLength();
    int barLengthInSamples = getBarLengthInSamples();
    int calculatedLength = recordingLengthBars * barLengthInSamples;

    fixedRecordingLengthSamples.store(calculatedLength);
    hasFixedLength.store(true);

    recordingActive.store(true);
    recordingArmed.store(false);
    newRecordingAvailable.store(true);
    recordingPosition.store(0);
    continuousRecording.store(parameterManager.getContinuousRecording());
    stopContinuousAtEndOfQuantization.store(false);
    recordingJustStarted.store(true);
}

void RecordingEngine::stopRecording()
{
    juce::ScopedLock lock(recordingBufferLock);
    recordingActive.store(false);
    newRecordingAvailable.store(true);
    stopContinuousAtEndOfQuantization.store(false);
}

void RecordingEngine::stopRecordingImmediately() { stopRecording(); }

void RecordingEngine::requestStopContinuousAtEndOfQuantization()
{
    setStopContinuousAtEndOfQuantization(true);
}

void RecordingEngine::setStopContinuousAtEndOfQuantization(bool stop)
{
    stopContinuousAtEndOfQuantization.store(stop);
}

bool RecordingEngine::shouldStopRecording() const
{
    return !continuousRecording.load() || stopContinuousAtEndOfQuantization.load();
}

void RecordingEngine::processRecordingInput(const juce::AudioBuffer<float>& inputBuffer, int startSampleOffset)
{
    juce::ScopedLock lock(recordingBufferLock);

    if (!recordingActive.load())
        return;

    auto currentPos = recordingPosition.load();
    auto endPos = getRecordingLengthInSamples();
    auto numSamples = inputBuffer.getNumSamples();
    auto numChannels = juce::jmin(inputBuffer.getNumChannels(), recordingBuffer.getNumChannels());

    int startSample = 0;
    if (recordingJustStarted.load())
    {
        startSample = juce::jmax(0, startSampleOffset);
        recordingJustStarted.store(false);
    }

    for (int sample = startSample; sample < numSamples; ++sample)
    {
        for (int channel = 0; channel < numChannels; ++channel)
        {
            recordingBuffer.setSample(channel, currentPos, inputBuffer.getSample(channel, sample));
        }

        currentPos = currentPos + 1;

        if (currentPos >= endPos)
        {
            if (shouldStopRecording())
            {
                stopRecording();
                break;
            }
            else
            {
                currentPos = 0;
            }
        }
    }

    recordingPosition.store(currentPos);
}

void RecordingEngine::updateRecordingState()
{
    if (recordingArmed.load() || recordingActive.load())
    {
        if (recordingArmed.load() && !recordingActive.load())
        {
            if (shouldStartRecording())
                startRecording();
        }
    }
}

const juce::AudioBuffer<float>& RecordingEngine::getRecordingBuffer() const { return recordingBuffer; }
int RecordingEngine::getRecordingPosition() const { return recordingPosition.load(); }

int RecordingEngine::getRecordingLengthInSamples() const
{
    if (hasFixedLength.load())
    {
        int fixedLength = fixedRecordingLengthSamples.load();
        if (fixedLength > 0)
            return fixedLength;
    }

    int recordingLengthBars = parameterManager.getRecordingLength();
    return static_cast<int>(recordingLengthBars * getBarLengthInSamples());
}

int RecordingEngine::getBarLengthInSamples() const
{
    double tempo = tempoSync.getCurrentTempo();
    if (tempo <= 0.0)
        tempo = 120.0;

    double beatsPerBar = 4.0;
    double samplesPerBeat = (currentSampleRate * 60.0) / tempo;
    return static_cast<int>(beatsPerBar * samplesPerBeat);
}

void RecordingEngine::getStateInformation(juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream(destData, true);

    stream.writeBool(recordingActive.load());
    stream.writeBool(recordingArmed.load());
    stream.writeInt(recordingPosition.load());
    stream.writeBool(newRecordingAvailable.load());
    stream.writeInt(lastAttemptedBar.load());
    stream.writeBool(continuousRecording.load());
    stream.writeBool(stopContinuousAtEndOfQuantization.load());

    stream.writeDouble(recordedBPM.load());
    stream.writeInt(fixedRecordingLengthSamples.load());
    stream.writeBool(hasFixedLength.load());
    stream.writeDouble(recordedSampleRate);

    int bufferSize = recordingBuffer.getNumSamples();
    int numChannels = recordingBuffer.getNumChannels();
    stream.writeInt(bufferSize);
    stream.writeInt(numChannels);

    for (int channel = 0; channel < numChannels; ++channel)
    {
        auto* channelData = recordingBuffer.getReadPointer(channel);
        stream.write(channelData, bufferSize * sizeof(float));
    }
}

void RecordingEngine::setStateInformation(const void* data, int sizeInBytes)
{
    if (sizeInBytes <= 0)
        return;

    juce::MemoryInputStream stream(data, sizeInBytes, false);

    recordingActive.store(stream.readBool());
    recordingArmed.store(stream.readBool());
    recordingPosition.store(stream.readInt());
    newRecordingAvailable.store(stream.readBool());
    lastAttemptedBar.store(stream.readInt());
    continuousRecording.store(stream.readBool());
    stopContinuousAtEndOfQuantization.store(stream.readBool());

    int64 positionBeforeBPM = stream.getPosition();
    bool hasNewFormat = false;

    try
    {
        int64 bytesRemaining = sizeInBytes - positionBeforeBPM;
        const int64 newFieldsSize = sizeof(double) + sizeof(int) + sizeof(bool) + sizeof(double);

        if (bytesRemaining >= newFieldsSize)
        {
            double tempBPM = stream.readDouble();
            int tempLength = stream.readInt();
            bool tempHasFixed = stream.readBool();
            double tempSampleRate = stream.readDouble();

            if (tempBPM > 0.0 && tempBPM <= 300.0 && tempSampleRate > 0.0 && tempSampleRate <= 192000.0)
            {
                recordedBPM.store(tempBPM);
                fixedRecordingLengthSamples.store(tempLength);
                hasFixedLength.store(tempHasFixed);
                recordedSampleRate = tempSampleRate;
                hasNewFormat = true;
            }
        }
    }
    catch (...) {}

    if (!hasNewFormat)
    {
        stream.setPosition(positionBeforeBPM);
        recordedBPM.store(0.0);
        fixedRecordingLengthSamples.store(0);
        hasFixedLength.store(false);
        recordedSampleRate = 0.0;
    }

    int bufferSize = stream.readInt();
    int numChannels = stream.readInt();

    if (bufferSize > 0 && numChannels > 0 && bufferSize <= MAX_BUFFER_SIZE)
    {
        recordingBuffer.setSize(numChannels, bufferSize);

        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto* channelData = recordingBuffer.getWritePointer(channel);
            stream.read(channelData, bufferSize * sizeof(float));
        }
    }
}

juce::String RecordingEngine::encodeRecordingBufferToBase64() const
{
    juce::ScopedLock lock(recordingBufferLock);

    int numChannels = recordingBuffer.getNumChannels();
    int actualRecordedLength;

    if (continuousRecording.load())
        actualRecordedLength = recordingBuffer.getNumSamples();
    else
        actualRecordedLength = recordingPosition.load();

    if (actualRecordedLength == 0 && !recordingActive.load())
        return juce::String();

    if (actualRecordedLength == 0 && recordingActive.load())
        return juce::String();

    juce::MemoryBlock memoryBlock;
    juce::MemoryOutputStream stream(memoryBlock, true);

    stream.writeInt(numChannels);
    stream.writeInt(actualRecordedLength);
    stream.writeDouble(currentSampleRate);

    stream.writeBool(recordingActive.load());
    stream.writeBool(recordingArmed.load());
    stream.writeBool(newRecordingAvailable.load());
    stream.writeInt(lastAttemptedBar.load());
    stream.writeBool(continuousRecording.load());
    stream.writeBool(stopContinuousAtEndOfQuantization.load());

    stream.writeDouble(recordedBPM.load());
    stream.writeInt(fixedRecordingLengthSamples.load());
    stream.writeBool(hasFixedLength.load());
    stream.writeDouble(recordedSampleRate);

    bool hasAudioData = false;
    for (int channel = 0; channel < numChannels; ++channel)
    {
        auto* channelData = recordingBuffer.getReadPointer(channel);
        for (int sample = 0; sample < actualRecordedLength; ++sample)
        {
            if (std::abs(channelData[sample]) > 0.0001f)
            {
                hasAudioData = true;
                break;
            }
        }
        if (hasAudioData) break;
    }

    if (!hasAudioData)
        return juce::String();

    for (int channel = 0; channel < numChannels; ++channel)
    {
        auto* channelData = recordingBuffer.getReadPointer(channel);
        stream.write(channelData, actualRecordedLength * sizeof(float));
    }

    return memoryBlock.toBase64Encoding();
}

bool RecordingEngine::decodeRecordingBufferFromBase64(const juce::String& base64String)
{
    if (base64String.isEmpty())
        return false;

    try
    {
        juce::MemoryBlock memoryBlock;
        if (!memoryBlock.fromBase64Encoding(base64String))
            return false;

        juce::MemoryInputStream stream(memoryBlock, false);

        int numChannels = stream.readInt();
        int recordedLength = stream.readInt();
        double sampleRate = stream.readDouble();

        bool recordingActiveState = stream.readBool();
        bool recordingArmedState = stream.readBool();
        bool newRecordingAvailableState = stream.readBool();
        int lastAttemptedBarState = stream.readInt();
        bool continuousRecordingState = stream.readBool();
        bool stopContinuousAtEndOfQuantizationState = stream.readBool();

        int64 positionBeforeBPM = stream.getPosition();
        int64 bytesRemaining = memoryBlock.getSize() - positionBeforeBPM;
        const int64 newFieldsSize = sizeof(double) + sizeof(int) + sizeof(bool) + sizeof(double);
        bool hasNewFormat = false;

        if (bytesRemaining >= newFieldsSize)
        {
            try
            {
                double tempBPM = stream.readDouble();
                int tempLength = stream.readInt();
                bool tempHasFixed = stream.readBool();
                double tempSampleRate = stream.readDouble();

                if (tempBPM > 0.0 && tempBPM <= 300.0 && tempSampleRate > 0.0 && tempSampleRate <= 192000.0)
                {
                    recordedBPM.store(tempBPM);
                    fixedRecordingLengthSamples.store(tempLength);
                    hasFixedLength.store(tempHasFixed);
                    recordedSampleRate = tempSampleRate;
                    hasNewFormat = true;
                }
            }
            catch (...) {}
        }

        if (!hasNewFormat)
        {
            recordedBPM.store(0.0);
            fixedRecordingLengthSamples.store(0);
            hasFixedLength.store(false);
            recordedSampleRate = (sampleRate > 0.0) ? sampleRate : currentSampleRate;
        }

        if (numChannels <= 0 || recordedLength <= 0 || recordedLength > MAX_BUFFER_SIZE)
            return false;

        juce::ScopedLock lock(recordingBufferLock);
        recordingBuffer.setSize(numChannels, recordedLength);

        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto* channelData = recordingBuffer.getWritePointer(channel);
            stream.read(channelData, recordedLength * sizeof(float));
        }

        recordingPosition.store(recordedLength);
        recordingActive.store(recordingActiveState);
        recordingArmed.store(recordingArmedState);
        newRecordingAvailable.store(newRecordingAvailableState);
        lastAttemptedBar.store(lastAttemptedBarState);
        continuousRecording.store(continuousRecordingState);
        stopContinuousAtEndOfQuantization.store(stopContinuousAtEndOfQuantizationState);

        if (sampleRate > 0.0)
            currentSampleRate = sampleRate;

        return true;
    }
    catch (...)
    {
        return false;
    }
}

bool RecordingEngine::shouldStartRecording() const
{
    bool isTransportPlaying = tempoSync.isPlaying();
    bool hasNewBar = tempoSync.hasNewBar();
    bool isAtBarStart = tempoSync.isAtBarStart();

    int currentBar = tempoSync.getCurrentBar();
    int quantizationBars = parameterManager.getRecordingQuantization();

    bool isAtQuantizationStart = (currentBar % quantizationBars) == 0;
    bool hasNewQuantization = hasNewBar && isAtQuantizationStart;

    if (isTransportPlaying && (hasNewQuantization ||
        (isAtBarStart && isAtQuantizationStart && lastAttemptedBar.load() != currentBar)))
    {
        return true;
    }

    return false;
}
