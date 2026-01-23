#pragma once

#include <JuceHeader.h>

/**
 * EditorStateManager - Manages transient UI state for Tape VST editor.
 *
 * Handles playhead position, MIDI indicator, and other UI feedback.
 */
class EditorStateManager
{
public:
    // Listener interface
    class Listener
    {
    public:
        virtual ~Listener() = default;
        virtual void playheadPositionChanged(float position) {}
        virtual void midiActivityChanged(bool active) {}
    };

    EditorStateManager() = default;
    ~EditorStateManager() = default;

    // Playhead State
    void setPlayheadDisplayPosition(float position);
    float getPlayheadDisplayPosition() const;
    void setPlayheadActive(bool active);
    bool isPlayheadActive() const;

    // MIDI Indicator
    void setMidiActive(bool active);
    bool isMidiActive() const;
    void triggerMidiIndicator();

    // Listener Management
    void addListener(Listener* listener);
    void removeListener(Listener* listener);

private:
    std::atomic<float> playheadPosition{0.0f};
    std::atomic<bool> playheadActive{false};
    std::atomic<bool> midiActive{false};

    juce::ListenerList<Listener> listeners;
};
