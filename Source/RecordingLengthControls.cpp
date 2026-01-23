#include "RecordingLengthControls.h"

//==============================================================================
RecordingLengthControls::RecordingLengthControls(ParameterManager& paramManager)
    : parameterManager(paramManager)
{
    setupRecordingLengthButtons();

    // Register as parameter listener
    parameterManager.addParameterListener(
        ParameterManager::RECORDING_LENGTH_PARAM_ID, this);

    // Initialize UI from current parameter value
    updateRecordingLengthUI(parameterManager.getRecordingLength());
}

RecordingLengthControls::~RecordingLengthControls()
{
    parameterManager.removeParameterListener(
        ParameterManager::RECORDING_LENGTH_PARAM_ID, this);
}

//==============================================================================
void RecordingLengthControls::paint(juce::Graphics& g)
{
    juce::ignoreUnused(g);
}

void RecordingLengthControls::resized()
{
    auto bounds = getLocalBounds();

    // Horizontal layout with equal spacing (6 buttons)
    auto buttonWidth = bounds.getWidth() / 6;

    bars1Button.setBounds(bounds.removeFromLeft(buttonWidth).reduced(2));
    bars2Button.setBounds(bounds.removeFromLeft(buttonWidth).reduced(2));
    bars4Button.setBounds(bounds.removeFromLeft(buttonWidth).reduced(2));
    bars8Button.setBounds(bounds.removeFromLeft(buttonWidth).reduced(2));
    bars16Button.setBounds(bounds.removeFromLeft(buttonWidth).reduced(2));
    bars32Button.setBounds(bounds.reduced(2));
}

//==============================================================================
void RecordingLengthControls::setupRecordingLengthButtons()
{
    // Configure recording length buttons as radio buttons
    bars1Button.setButtonText("1");
    bars1Button.setRadioGroupId(3);
    bars1Button.onClick = [this]() { setRecordingLength(1); };
    addAndMakeVisible(bars1Button);

    bars2Button.setButtonText("2");
    bars2Button.setRadioGroupId(3);
    bars2Button.onClick = [this]() { setRecordingLength(2); };
    addAndMakeVisible(bars2Button);

    bars4Button.setButtonText("4");
    bars4Button.setRadioGroupId(3);
    bars4Button.setToggleState(true, juce::dontSendNotification); // Default
    bars4Button.onClick = [this]() { setRecordingLength(4); };
    addAndMakeVisible(bars4Button);

    bars8Button.setButtonText("8");
    bars8Button.setRadioGroupId(3);
    bars8Button.onClick = [this]() { setRecordingLength(8); };
    addAndMakeVisible(bars8Button);

    bars16Button.setButtonText("16");
    bars16Button.setRadioGroupId(3);
    bars16Button.onClick = [this]() { setRecordingLength(16); };
    addAndMakeVisible(bars16Button);

    bars32Button.setButtonText("32");
    bars32Button.setRadioGroupId(3);
    bars32Button.onClick = [this]() { setRecordingLength(32); };
    addAndMakeVisible(bars32Button);
}

//==============================================================================
void RecordingLengthControls::setRecordingLength(int bars)
{
    // Update APVTS parameter
    if (auto* choiceParam = dynamic_cast<juce::AudioParameterChoice*>(
        parameterManager.getAPVTS().getParameter(ParameterManager::RECORDING_LENGTH_PARAM_ID)))
    {
        int paramIndex = ParameterManager::recordingLengthToIndex(bars);
        choiceParam->setValueNotifyingHost(choiceParam->convertTo0to1(paramIndex));
    }

    currentRecordingLength = bars;
    updateRecordingLengthUI(bars);
}

void RecordingLengthControls::updateRecordingLengthUI(int bars)
{
    bars1Button.setToggleState(bars == 1, juce::dontSendNotification);
    bars2Button.setToggleState(bars == 2, juce::dontSendNotification);
    bars4Button.setToggleState(bars == 4, juce::dontSendNotification);
    bars8Button.setToggleState(bars == 8, juce::dontSendNotification);
    bars16Button.setToggleState(bars == 16, juce::dontSendNotification);
    bars32Button.setToggleState(bars == 32, juce::dontSendNotification);

    currentRecordingLength = bars;
    repaint();
}

//==============================================================================
void RecordingLengthControls::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (parameterID == ParameterManager::RECORDING_LENGTH_PARAM_ID)
    {
        int bars = ParameterManager::indexToRecordingLength(static_cast<int>(newValue));
        updateRecordingLengthUI(bars);
    }
}
