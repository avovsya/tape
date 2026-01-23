#pragma once

#include <cstdint>
#include <JuceHeader.h>
#include "AudioUtilities.h"
#include "RecordingEngine.h"
#include "PlaybackPositionMapper.h"

/**
 * PlaybackEngine - Handles all playback functionality for the tape sampler.
 *
 * Architecture: Single source of truth for playback position.
 * - playbackMarkerSample: The ONE position marker (in samples, can exceed buffer length)
 * - All position queries derive from this marker
 * - Wheel/UI sends delta adjustments via scrubByDelta()
 * - Motor playback advances marker in audio thread
 *
 * Inspired by Teenage Engineering TP-7: wheel directly represents playback position.
 */
class PlaybackEngine
{
public:
    PlaybackEngine(RecordingEngine& recordingEngine);
    ~PlaybackEngine() = default;

    // Initialization
    void prepareToPlay(double sampleRate, int samplesPerBlock);
    void releaseResources();

    // === SINGLE SOURCE OF TRUTH: Marker Position ===

    // Get marker position (normalized 0-1 for display)
    float getNormalizedPosition() const;

    // Get raw marker sample (can exceed buffer length, wraps on read)
    int64_t getMarkerSample() const;

    // Adjust marker by delta samples (atomic, thread-safe)
    // Used by wheel for scrubbing - positive = forward, negative = backward
    void scrubByDelta(int64_t deltaSamples);

    // Set absolute marker position (in samples)
    void setMarkerSample(int64_t samplePosition);

    // === MOTOR PLAYBACK (looped playback) ===

    void setMotorEnabled(bool enabled);
    bool isMotorEnabled() const;

    void setMotorSpeed(float speedMultiplier);  // 1.0 = normal
    float getMotorSpeed() const;

    // Pause/resume motor (for user interaction)
    void pauseMotor();
    void resumeMotor();
    bool isMotorPaused() const;

    // === LEGACY SLICE PLAYBACK (kept for compatibility) ===

    void startSlicePlaybackFromRecordingBuffer(int startSample, int endSample,
                                                float velocity, float pitchRatio,
                                                PlaybackDirection direction = PlaybackDirection::Forward);
    void stopSamplePlayback();
    bool isPlayingSample() const;
    PlaybackDirection getCurrentPlaybackDirection() const;

    // === AUDIO PROCESSING ===

    void processPlayback(juce::AudioBuffer<float>& buffer);

    // === STATE PERSISTENCE ===

    void getStateInformation(juce::MemoryBlock& destData);
    void setStateInformation(const void* data, int sizeInBytes);

    // === DEPRECATED (kept for transition, will be removed) ===

    void startScrubPlayback();
    void stopScrubPlayback();
    bool isScrubbing() const;
    void updateScrubVelocity(float velocity);
    void setScrubPosition(float normalizedPosition);
    float getCurrentPlayheadPosition() const;
    bool isPlayheadActive() const;
    void setPlayheadPosition(float position);
    void setPlayheadActive(bool active);
    int getPlaybackPosition() const;
    int getPlaybackStartSample() const;
    int getPlaybackEndSample() const;
    float getPlaybackVelocity() const;
    float getPlaybackPitchRatio() const;
    void startSamplePlayback(const juce::AudioBuffer<float>& sampleBuffer);

private:
    int calculateSamplesToPlay(int bufferSize, int startSample, int endSample, int currentPos) const;
    void processMotorPlayback(juce::AudioBuffer<float>& buffer);
    void processSlicePlayback(juce::AudioBuffer<float>& buffer);

    // Wrap marker to valid buffer position
    int wrapMarkerToBuffer(int64_t marker, int bufferLength) const;

    // Dependencies
    RecordingEngine& recordingEngine;

    // Audio processing state
    double currentSampleRate;
    int currentBlockSize;

    // === SINGLE SOURCE OF TRUTH ===
    std::atomic<int64_t> playbackMarkerSample{0};  // The ONE position marker

    // === MOTOR STATE ===
    std::atomic<bool> motorEnabled{false};
    std::atomic<bool> motorPaused{false};      // Paused by user interaction
    std::atomic<float> motorSpeed{1.0f};       // Speed multiplier (1.0 = normal)

    // === AUDIO QUALITY STATE (audio thread only, not atomic) ===
    float smoothedVelocity = 0.0f;             // Smoothed playback velocity
    float smoothedGain = 1.0f;                 // Smoothed output gain
    float lastVelocitySign = 1.0f;             // For direction change detection

    // Direction change crossfade
    int crossfadeSamplesTotal = 0;
    int crossfadeSamplesRemaining = 0;
    int64_t preReversalMarker = 0;

    // Motor start/stop envelope
    float motorEnvelopeGain = 0.0f;
    bool motorWasEnabled = false;

    // === LEGACY SLICE PLAYBACK STATE ===
    juce::AudioBuffer<float> previewBuffer;
    std::atomic<bool> isPlayingPreview{false};
    std::atomic<float> playbackPosition{0.0f};
    std::atomic<int> playbackStartSample{0};
    std::atomic<int> playbackEndSample{0};
    std::atomic<float> playbackVelocity{1.0f};
    std::atomic<float> playbackPitchRatio{1.0f};
    std::unique_ptr<PlaybackPositionMapper> positionMapper;
    juce::CriticalSection previewBufferLock;

    // Legacy playhead (deprecated, forwards to marker)
    std::atomic<float> currentPlayheadPosition{0.0f};
    std::atomic<bool> playheadActive{false};

    // Legacy scrub state (deprecated, forwards to motor)
    std::atomic<bool> scrubActive{false};
    std::atomic<float> scrubVelocity{0.0f};
    std::atomic<float> scrubPosition{0.0f};

    // Constants
    static constexpr float MIN_VELOCITY = 0.0f;
    static constexpr float MAX_VELOCITY = 1.0f;
    static constexpr float MIN_PITCH_RATIO = 0.5f;
    static constexpr float MAX_PITCH_RATIO = 2.0f;
    static constexpr float MIN_PLAYHEAD_POSITION = 0.0f;
    static constexpr float MAX_PLAYHEAD_POSITION = 1.0f;

    // Audio quality constants
    static constexpr float VELOCITY_SMOOTHING_MS = 5.0f;      // Velocity smoothing time
    static constexpr float GAIN_SMOOTHING_MS = 10.0f;         // Gain envelope time
    static constexpr float CROSSFADE_MS = 3.0f;               // Direction change crossfade
    static constexpr float MOTOR_ENVELOPE_MS = 5.0f;          // Motor start/stop envelope

    // CDJ/vinyl standard: 1 rotation = 1.8 seconds of audio
    static constexpr float SECONDS_PER_ROTATION = 1.8f;
};
