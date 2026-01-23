#pragma once

#include <JuceHeader.h>

class TapeVSTAudioProcessor;

/**
 * TapeWheelDisplay - TP-7/CDJ style rotary jog wheel for tape scrubbing.
 *
 * Features:
 * - Drag to rotate and scrub through audio (plays audio while scrubbing)
 * - Fixed rotation-to-time mapping: 1 rotation = 1.8 seconds (CDJ/vinyl standard)
 * - Velocity-based physics with mass, friction, and drag
 * - Momentum physics for realistic jog wheel feel
 * - Visual slice position indicators
 * - Mouse wheel support for fine control
 */
class TapeWheelDisplay : public juce::Component, public juce::Timer
{
public:
    // Listener interface
    class Listener
    {
    public:
        virtual ~Listener() = default;
        virtual void scrubPositionChanged(float position) = 0;
        virtual void scrubVelocityChanged(float velocity) = 0;  // velocity in samples/second
        virtual void scrubStarted() {}
        virtual void scrubEnded() {}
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

    // Timer for momentum and continuous scrub updates
    void timerCallback() override;

    // State
    void setPlayheadPosition(float position);
    float getPlayheadPosition() const;
    void setSliceMarkers(const std::vector<int>& markers, int totalLength);
    void setRecordingLength(int lengthInSamples) { recordingLengthSamples = lengthInSamples; }
    void setSampleRate(double sampleRate) { currentSampleRate = sampleRate; }

    // Scrub state
    bool isScrubbing() const { return isDragging || isInMomentum; }
    float getCurrentVelocity() const { return angularVelocity; }

    // Listener management
    void addListener(Listener* listener);
    void removeListener(Listener* listener);

private:
    void drawWheel(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawPositionMarker(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawSliceIndicators(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawSpeedDisplay(juce::Graphics& g, juce::Rectangle<float> bounds);

    float getAngleFromPosition(juce::Point<float> pos, juce::Point<float> center);
    void updateFromAngularVelocity(float deltaTime);
    void notifyVelocityChange();
    float angularVelocityToSamplesPerSecond() const;

    // Visual state
    float wheelAngle = 0.0f;           // Current wheel rotation angle (radians)
    float playheadPosition = 0.0f;     // Normalized position 0.0-1.0
    float lastPlayheadPosition = 0.0f; // For tracking position changes

    // Physics state
    float angularVelocity = 0.0f;      // Radians per second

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
    static constexpr float SECONDS_PER_ROTATION = 1.8f;   // 1 rotation = 1.8s of audio
    static constexpr float DEFAULT_WHEEL_FRICTION = 0.92f; // Momentum decay per frame
    static constexpr float DEFAULT_WHEEL_DRAG = 0.02f;    // Velocity-dependent resistance
    static constexpr float MIN_ANGULAR_VELOCITY = 0.001f; // Stop threshold (rad/s)
    static constexpr float TIMER_HZ = 60.0f;              // Timer frequency

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TapeWheelDisplay)
};
