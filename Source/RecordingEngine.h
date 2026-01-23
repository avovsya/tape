#pragma once

#include <JuceHeader.h>
#include "ParameterManager.h"
#include "TempoSync.h"

/**
 * RecordingEngine - Handles all recording functionality for the tape sampler.
 *
 * Features:
 * - Circular buffer recording with configurable length (1-32 bars)
 * - Quantized recording start/stop
 * - Continuous recording mode
 * - Thread-safe state management
 * - Real-time recording position tracking
 * - BPM-independent recording length
 */
class RecordingEngine
{
public:
    RecordingEngine(ParameterManager& parameterManager, TempoSync& tempoSync);
    ~RecordingEngine() = default;

    // Initialization
    void prepareToPlay(double sampleRate, int samplesPerBlock);
    void releaseResources();

    // Recording State
    void setRecordingArmed(bool armed);
    bool isRecordingArmed() const;
    bool isRecording() const;
    bool hasNewRecording() const;
    bool getContinuousRecording() const;
    void clearNewRecordingFlag();

    // Recording Control
    void startRecording();
    void stopRecording();
    void stopRecordingImmediately();
    void requestStopContinuousAtEndOfQuantization();
    void setStopContinuousAtEndOfQuantization(bool stop);
    bool shouldStopRecording() const;

    // Recording Processing
    void processRecordingInput(const juce::AudioBuffer<float>& inputBuffer, int startSampleOffset = 0);
    void updateRecordingState();

    // Recording Data Access
    const juce::AudioBuffer<float>& getRecordingBuffer() const;
    int getRecordingPosition() const;
    int getRecordingLengthInSamples() const;
    int getBarLengthInSamples() const;

    // State Persistence
    void getStateInformation(juce::MemoryBlock& destData);
    void setStateInformation(const void* data, int sizeInBytes);
    juce::String encodeRecordingBufferToBase64() const;
    bool decodeRecordingBufferFromBase64(const juce::String& base64String);

private:
    bool shouldStartRecording() const;

    // Dependencies
    ParameterManager& parameterManager;
    TempoSync& tempoSync;

    // Audio processing state
    double currentSampleRate;
    int currentBlockSize;

    // Recording buffer and state
    juce::AudioBuffer<float> recordingBuffer;
    std::atomic<bool> recordingActive{false};
    std::atomic<bool> recordingArmed{false};
    std::atomic<int> recordingPosition{0};
    std::atomic<bool> newRecordingAvailable{false};
    std::atomic<int> lastAttemptedBar{-1};
    std::atomic<bool> continuousRecording{false};
    std::atomic<bool> stopContinuousAtEndOfQuantization{false};
    std::atomic<bool> recordingJustStarted{false};

    // BPM-independent recording length
    std::atomic<double> recordedBPM{0.0};
    std::atomic<int> fixedRecordingLengthSamples{0};
    std::atomic<bool> hasFixedLength{false};
    double recordedSampleRate{0.0};

    mutable juce::CriticalSection recordingBufferLock;

    static constexpr int MIN_BUFFER_SIZE = 1024;
    static constexpr int MAX_BUFFER_SIZE = 48000 * 300; // 5 minutes at 48kHz
};
