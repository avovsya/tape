#pragma once

#include <JuceHeader.h>
#include "AudioUtilities.h"
#include "RecordingEngine.h"
#include "PlaybackPositionMapper.h"

/**
 * PlaybackEngine - Handles all playback functionality for the tape sampler.
 *
 * Features:
 * - Sample and slice playback with pitch shifting
 * - Real-time playhead position tracking
 * - Velocity and pitch ratio control
 * - Support for different playback directions (Forward, Reverse, PingPong)
 */
class PlaybackEngine
{
public:
    PlaybackEngine(RecordingEngine& recordingEngine);
    ~PlaybackEngine() = default;

    // Initialization
    void prepareToPlay(double sampleRate, int samplesPerBlock);
    void releaseResources();

    // Playback Control
    void startSamplePlayback(const juce::AudioBuffer<float>& sampleBuffer);
    void startSlicePlaybackFromRecordingBuffer(int startSample, int endSample, float velocity, float pitchRatio, PlaybackDirection direction = PlaybackDirection::Forward);
    void stopSamplePlayback();
    bool isPlayingSample() const;

    // Scrub Playback Control
    void startScrubPlayback();
    void updateScrubVelocity(float velocity);  // velocity: negative = backward, positive = forward
    void stopScrubPlayback();
    bool isScrubbing() const;
    void setScrubPosition(float normalizedPosition);  // 0.0 to 1.0

    // Playback Processing
    void processPlayback(juce::AudioBuffer<float>& buffer);

    // Playhead Management
    float getCurrentPlayheadPosition() const;
    bool isPlayheadActive() const;
    PlaybackDirection getCurrentPlaybackDirection() const;
    void setPlayheadPosition(float position);
    void setPlayheadActive(bool active);

    // Playback State Access
    int getPlaybackPosition() const;
    int getPlaybackStartSample() const;
    int getPlaybackEndSample() const;
    float getPlaybackVelocity() const;
    float getPlaybackPitchRatio() const;

    // State Persistence
    void getStateInformation(juce::MemoryBlock& destData);
    void setStateInformation(const void* data, int sizeInBytes);

private:
    int calculateSamplesToPlay(int bufferSize, int startSample, int endSample, int currentPos) const;
    void processScrubPlayback(juce::AudioBuffer<float>& buffer);

    // Dependencies
    RecordingEngine& recordingEngine;

    // Audio processing state
    double currentSampleRate;
    int currentBlockSize;

    // Playback state
    juce::AudioBuffer<float> previewBuffer;
    std::atomic<bool> isPlayingPreview{false};
    std::atomic<float> playbackPosition{0.0f};
    std::atomic<int> playbackStartSample{0};
    std::atomic<int> playbackEndSample{0};
    std::atomic<float> playbackVelocity{1.0f};
    std::atomic<float> playbackPitchRatio{1.0f};
    std::unique_ptr<PlaybackPositionMapper> positionMapper;
    juce::CriticalSection previewBufferLock;

    // Playhead tracking
    std::atomic<float> currentPlayheadPosition{0.0f};
    std::atomic<bool> playheadActive{false};

    // Scrub playback state
    std::atomic<bool> scrubActive{false};
    std::atomic<float> scrubVelocity{0.0f};      // Negative = backward, positive = forward
    std::atomic<float> scrubPosition{0.0f};      // 0.0 to 1.0 normalized position in buffer

    static constexpr float MIN_VELOCITY = 0.0f;
    static constexpr float MAX_VELOCITY = 1.0f;
    static constexpr float MIN_PITCH_RATIO = 0.5f;
    static constexpr float MAX_PITCH_RATIO = 2.0f;
    static constexpr float MIN_PLAYHEAD_POSITION = 0.0f;
    static constexpr float MAX_PLAYHEAD_POSITION = 1.0f;

    // Scrub audio quality: 1 full wheel rotation = 1.8 seconds of audio (CDJ/vinyl standard)
    static constexpr float SECONDS_PER_ROTATION = 1.8f;
};
