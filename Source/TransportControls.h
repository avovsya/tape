#pragma once

#include <JuceHeader.h>
#include "ParameterManager.h"

/**
 * TransportControls - Component for recording and playback transport.
 *
 * Features:
 * - Record button (arm/recording states)
 * - Play button (motor playback toggle)
 */
class TransportControls : public juce::Component
{
public:
    // Recording states
    enum class RecordState
    {
        Inactive,   // Light background + red circle
        Armed,      // Light red background + red circle
        Recording   // Bright red background + white circle
    };

    // Listener interface
    class Listener
    {
    public:
        virtual ~Listener() = default;
        virtual void recordButtonClicked(bool isRecording) = 0;
        virtual void playButtonClicked(bool isPlaying) = 0;
    };

    TransportControls(ParameterManager& paramManager);
    ~TransportControls() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

    // Record state
    void setRecordState(RecordState newState);
    RecordState getRecordState() const { return currentRecordState; }

    // Play state
    void setPlayButtonState(bool isPlaying);
    bool isPlaying() const { return playButtonActive; }

    // Listeners
    void addListener(Listener* listener) { listeners.add(listener); }
    void removeListener(Listener* listener) { listeners.remove(listener); }

    // Button access
    juce::TextButton& getRecordButton() { return recordButton; }
    juce::TextButton& getPlayButton() { return playButton; }

private:
    ParameterManager& parameterManager;

    juce::TextButton recordButton;
    juce::TextButton playButton;

    RecordState currentRecordState = RecordState::Inactive;
    bool playButtonActive = false;

    juce::ListenerList<Listener> listeners;

    void drawRecordButton(juce::Graphics& g, juce::Rectangle<int> bounds);
    void drawPlayButton(juce::Graphics& g, juce::Rectangle<int> bounds);
    void onRecordButtonClicked();
    void onPlayButtonClicked();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TransportControls)
};
