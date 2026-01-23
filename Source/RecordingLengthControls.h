#pragma once

#include <JuceHeader.h>
#include "ParameterManager.h"

//==============================================================================
/**
 * RecordingLengthControls - Component for selecting recording length
 */
class RecordingLengthControls : public juce::Component,
                                public juce::AudioProcessorValueTreeState::Listener
{
public:
    RecordingLengthControls(ParameterManager& paramManager);
    ~RecordingLengthControls() override;

    //==============================================================================
    void paint(juce::Graphics& g) override;
    void resized() override;

    //==============================================================================
    void setRecordingLength(int bars);
    void updateRecordingLengthUI(int bars);

    //==============================================================================
    void parameterChanged(const juce::String& parameterID, float newValue) override;

private:
    ParameterManager& parameterManager;

    // Recording length buttons (1, 2, 4, 8, 16, 32 bars)
    juce::TextButton bars1Button;
    juce::TextButton bars2Button;
    juce::TextButton bars4Button;
    juce::TextButton bars8Button;
    juce::TextButton bars16Button;
    juce::TextButton bars32Button;

    int currentRecordingLength = 4;

    void setupRecordingLengthButtons();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RecordingLengthControls)
};
