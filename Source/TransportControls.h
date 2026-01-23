#pragma once

#include <JuceHeader.h>
#include "ParameterManager.h"

//==============================================================================
/**
 * TransportControls - Component for recording and transport functionality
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
        virtual void continuousRecordingChanged(bool continuous) = 0;
    };

    TransportControls(ParameterManager& paramManager);
    ~TransportControls() override = default;

    //==============================================================================
    void paint(juce::Graphics& g) override;
    void resized() override;

    //==============================================================================
    void setRecordState(RecordState newState);
    RecordState getRecordState() const { return currentRecordState; }

    void addListener(Listener* listener) { listeners.add(listener); }
    void removeListener(Listener* listener) { listeners.remove(listener); }

    juce::TextButton& getRecordButton() { return recordButton; }
    juce::ToggleButton& getContinuousRecordingButton() { return continuousRecordingButton; }

private:
    ParameterManager& parameterManager;

    juce::TextButton recordButton;
    juce::ToggleButton continuousRecordingButton;
    RecordState currentRecordState = RecordState::Inactive;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> continuousAttachment;

    juce::ListenerList<Listener> listeners;

    void drawTransportButton(juce::Graphics& g, juce::Rectangle<int> bounds);
    void onRecordButtonClicked();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TransportControls)
};
