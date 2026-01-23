#include "TransportControls.h"

//==============================================================================
TransportControls::TransportControls(ParameterManager& paramManager)
    : parameterManager(paramManager)
{
    // Set up record button
    recordButton.setButtonText("");
    recordButton.onClick = [this]() { onRecordButtonClicked(); };
    recordButton.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    recordButton.setColour(juce::TextButton::buttonOnColourId, juce::Colours::transparentBlack);
    recordButton.setColour(juce::TextButton::textColourOffId, juce::Colours::transparentBlack);
    recordButton.setColour(juce::TextButton::textColourOnId, juce::Colours::transparentBlack);
    addAndMakeVisible(recordButton);

    // Set up continuous recording button
    continuousRecordingButton.setButtonText("Loop");
    continuousRecordingButton.setToggleState(false, juce::dontSendNotification);
    continuousRecordingButton.onClick = [this]()
    {
        listeners.call([this](Listener& l) {
            l.continuousRecordingChanged(continuousRecordingButton.getToggleState());
        });
    };
    addAndMakeVisible(continuousRecordingButton);

    // Attach continuous button to APVTS
    continuousAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        parameterManager.getAPVTS(),
        ParameterManager::CONTINUOUS_RECORDING_PARAM_ID,
        continuousRecordingButton
    );
}

//==============================================================================
void TransportControls::paint(juce::Graphics& g)
{
    drawTransportButton(g, recordButton.getBounds());
}

void TransportControls::resized()
{
    auto bounds = getLocalBounds();

    // Record button - circular button on the left
    auto buttonSize = 39;
    auto recordButtonArea = bounds.removeFromLeft(buttonSize);
    recordButton.setBounds(recordButtonArea.withSizeKeepingCentre(buttonSize, buttonSize));

    // Continuous recording button - to the right of record button
    auto continuousArea = bounds.removeFromLeft(60);
    continuousRecordingButton.setBounds(continuousArea.reduced(2));
}

//==============================================================================
void TransportControls::setRecordState(RecordState newState)
{
    if (currentRecordState != newState)
    {
        currentRecordState = newState;
        repaint();
    }
}

//==============================================================================
void TransportControls::drawTransportButton(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    auto buttonBounds = bounds.toFloat();

    juce::Colour backgroundColor;
    juce::Colour symbolColor = juce::Colours::red;

    switch (currentRecordState)
    {
        case RecordState::Inactive:
            backgroundColor = juce::Colour(0xffe0e0e0);
            break;
        case RecordState::Armed:
            backgroundColor = juce::Colour(0xffffaaaa);
            break;
        case RecordState::Recording:
            backgroundColor = juce::Colours::red;
            symbolColor = juce::Colours::white;
            break;
    }

    // Draw button background (circle)
    g.setColour(backgroundColor);
    g.fillEllipse(buttonBounds);

    // Draw record symbol (filled circle)
    auto symbolSize = buttonBounds.getWidth() * 0.4f;
    auto symbolBounds = buttonBounds.withSizeKeepingCentre(symbolSize, symbolSize);
    g.setColour(symbolColor);
    g.fillEllipse(symbolBounds);
}

void TransportControls::onRecordButtonClicked()
{
    switch (currentRecordState)
    {
        case RecordState::Inactive:
            setRecordState(RecordState::Armed);
            listeners.call([](Listener& l) { l.recordButtonClicked(true); });
            break;
        case RecordState::Armed:
            setRecordState(RecordState::Inactive);
            listeners.call([](Listener& l) { l.recordButtonClicked(false); });
            break;
        case RecordState::Recording:
            setRecordState(RecordState::Inactive);
            listeners.call([](Listener& l) { l.recordButtonClicked(false); });
            break;
    }
}
