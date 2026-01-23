#pragma once

#include <JuceHeader.h>

class TapeVSTAudioProcessor;

/**
 * TapeWheelDisplay - TP-7/CDJ style rotary jog wheel for tape scrubbing.
 *
 * Features:
 * - Drag to rotate and scrub through audio
 * - Momentum physics for tape-like feel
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

    // Timer for momentum
    void timerCallback() override;

    // State
    void setPlayheadPosition(float position);
    float getPlayheadPosition() const;
    void setSliceMarkers(const std::vector<int>& markers, int totalLength);

    // Scrub state
    bool isScrubbing() const { return isDragging; }

    // Listener management
    void addListener(Listener* listener);
    void removeListener(Listener* listener);

private:
    void drawWheel(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawPositionMarker(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawSliceIndicators(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawSpeedDisplay(juce::Graphics& g, juce::Rectangle<float> bounds);

    float getAngleFromPosition(juce::Point<float> pos, juce::Point<float> center);
    void updatePositionFromAngle(float angleDelta);

    // Visual state
    float wheelAngle = 0.0f;
    float playheadPosition = 0.0f;
    float scrubVelocity = 0.0f;

    // Interaction state
    bool isDragging = false;
    juce::Point<float> lastDragPosition;
    float lastAngle = 0.0f;

    // Slice visualization
    std::vector<float> normalizedSlicePositions;

    // Listeners
    juce::ListenerList<Listener> listeners;

    // Momentum physics
    static constexpr float FRICTION = 0.92f;
    static constexpr float MIN_VELOCITY = 0.0005f;
    static constexpr float SENSITIVITY = 0.002f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TapeWheelDisplay)
};
