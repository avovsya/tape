#pragma once

#include <cstdint>
#include <JuceHeader.h>

class TapeVSTAudioProcessor;

/**
 * TapeWheelDisplay - TP-7/CDJ style rotary jog wheel for tape scrubbing.
 *
 * Architecture: Wheel drives playback position via delta notifications.
 * - Wheel rotation sends sample deltas to PlaybackEngine
 * - 1 rotation = 1.8 seconds of audio (CDJ/vinyl standard)
 * - Motor mode: wheel spins during playback, can be touched to pause
 * - Physics: inertia/friction for natural feel
 *
 * Data Flow:
 *   User drag → angle delta → sample delta → listener.wheelScrubDelta()
 *   Motor tick → velocity → sample delta → listener.wheelScrubDelta()
 */
class TapeWheelDisplay : public juce::Component, public juce::Timer
{
public:
    // Listener interface - delta-based for single source of truth
    class Listener
    {
    public:
        virtual ~Listener() = default;

        // Called when wheel moves (drag or momentum) - delta in samples
        // velocitySamplesPerSec: current scrub velocity in samples/second (for audio playback)
        virtual void wheelScrubDelta(int64_t deltaSamples, float velocitySamplesPerSec) = 0;

        // Called when user starts touching wheel
        virtual void wheelInteractionStarted() = 0;

        // Called when user releases wheel
        virtual void wheelInteractionEnded() = 0;
    };

    TapeWheelDisplay();
    ~TapeWheelDisplay() override;

    // Component overrides
    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

    // Timer for physics simulation
    void timerCallback() override;

    // Set marker position for visual sync (when not interacting)
    // Called by editor after reading from PlaybackEngine
    void setMarkerSample(int64_t samplePosition);

    // Set normalized position for display (0-1)
    void setDisplayPosition(float normalizedPosition);

    // Configuration
    void setRecordingLength(int lengthInSamples) { recordingLengthSamples = lengthInSamples; }
    void setSampleRate(double sampleRate) { currentSampleRate = sampleRate; }
    void setSliceMarkers(const std::vector<int>& markers, int totalLength);

    // State queries
    bool isScrubbing() const { return isDragging || isInMomentum; }
    bool isUserInteracting() const { return isDragging; }
    bool isInMomentumPhase() const { return isInMomentum; }
    float getCurrentVelocity() const { return angularVelocity; }

    // Motor control (for playback)
    void setMotorEnabled(bool enabled);
    void setMotorSpeed(float speedMultiplier);  // 1.0 = normal speed
    bool isMotorEnabled() const { return motorEnabled; }

    // Listener management
    void addListener(Listener* listener);
    void removeListener(Listener* listener);

private:
    void drawWheel(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawPositionMarker(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawSliceIndicators(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawSpeedDisplay(juce::Graphics& g, juce::Rectangle<float> bounds);

    float getAngleFromPosition(juce::Point<float> pos, juce::Point<float> center);

    // Convert angle to samples based on 1.8s per rotation
    int64_t angleToSamples(float angleRadians) const;

    // Convert samples to angle for visual display
    float samplesToAngle(int64_t samples) const;

    // Notify listeners of sample delta and velocity
    void notifyScrubDelta(int64_t deltaSamples, float velocitySamplesPerSec);

    // Convert angular velocity (rad/s) to sample velocity (samples/s)
    float angularVelocityToSampleVelocity(float angularVel) const;

    // Visual state
    float wheelAngle = 0.0f;           // Current wheel rotation angle (radians)
    float displayPosition = 0.0f;       // Normalized position for display (0-1)

    // Physics state
    float angularVelocity = 0.0f;      // Radians per second

    // Motor state (for playback)
    bool motorEnabled = false;         // Is motor running (playback active)
    float motorSpeed = 1.0f;           // Speed multiplier (1.0 = normal)
    float motorTargetVelocity = 0.0f;  // Target angular velocity when motor at full speed

    // Interaction state
    bool isDragging = false;
    bool isInMomentum = false;
    juce::Point<float> lastDragPosition;
    float lastAngle = 0.0f;
    juce::int64 lastDragTime = 0;

    // Recording/audio info
    int recordingLengthSamples = 0;
    double currentSampleRate = 44100.0;

    // Slice visualization
    std::vector<float> normalizedSlicePositions;

    // Listeners
    juce::ListenerList<Listener> listeners;

    // Physics constants (CDJ/vinyl standard)
    static constexpr float SECONDS_PER_ROTATION = 1.8f;    // 1 rotation = 1.8s of audio
    static constexpr float DEFAULT_WHEEL_FRICTION = 0.92f;  // Momentum decay per frame
    static constexpr float DEFAULT_WHEEL_DRAG = 0.02f;      // Velocity-dependent resistance
    static constexpr float MIN_ANGULAR_VELOCITY = 0.001f;   // Stop threshold (rad/s)
    static constexpr float TIMER_HZ = 60.0f;                // Timer frequency

    // Motor physics constants
    static constexpr float MOTOR_ACCELERATION = 8.0f;       // rad/s² - normal acceleration
    static constexpr float MOTOR_OPPOSING_BRAKE = 80.0f;    // rad/s² - brake when opposing motor
    static constexpr float MOTOR_FRICTION_BOOST = 0.7f;     // Extra friction when opposing

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TapeWheelDisplay)
};
