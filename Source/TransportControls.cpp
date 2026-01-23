#include "TransportControls.h"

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

    // Set up play button
    playButton.setButtonText("");
    playButton.onClick = [this]() { onPlayButtonClicked(); };
    playButton.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    playButton.setColour(juce::TextButton::buttonOnColourId, juce::Colours::transparentBlack);
    playButton.setColour(juce::TextButton::textColourOffId, juce::Colours::transparentBlack);
    playButton.setColour(juce::TextButton::textColourOnId, juce::Colours::transparentBlack);
    addAndMakeVisible(playButton);
}

void TransportControls::paint(juce::Graphics& g)
{
    drawRecordButton(g, recordButton.getBounds());
    drawPlayButton(g, playButton.getBounds());
}

void TransportControls::resized()
{
    auto bounds = getLocalBounds();

    // Record button - circular button
    auto buttonSize = 39;
    auto recordButtonArea = bounds.removeFromLeft(buttonSize);
    recordButton.setBounds(recordButtonArea.withSizeKeepingCentre(buttonSize, buttonSize));

    // Small gap
    bounds.removeFromLeft(8);

    // Play button - circular button
    auto playButtonArea = bounds.removeFromLeft(buttonSize);
    playButton.setBounds(playButtonArea.withSizeKeepingCentre(buttonSize, buttonSize));
}

void TransportControls::setRecordState(RecordState newState)
{
    if (currentRecordState != newState)
    {
        currentRecordState = newState;
        repaint();
    }
}

void TransportControls::setPlayButtonState(bool isPlaying)
{
    if (playButtonActive != isPlaying)
    {
        playButtonActive = isPlaying;
        repaint();
    }
}

void TransportControls::drawRecordButton(juce::Graphics& g, juce::Rectangle<int> bounds)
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

void TransportControls::drawPlayButton(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    auto buttonBounds = bounds.toFloat();

    juce::Colour backgroundColor;
    juce::Colour symbolColor;

    if (playButtonActive)
    {
        // Playing - green background, show pause bars
        backgroundColor = juce::Colour(0xff00cc66);
        symbolColor = juce::Colours::white;
    }
    else
    {
        // Stopped - light background, show play triangle
        backgroundColor = juce::Colour(0xffe0e0e0);
        symbolColor = juce::Colour(0xff00cc66);
    }

    // Draw button background (circle)
    g.setColour(backgroundColor);
    g.fillEllipse(buttonBounds);

    auto center = buttonBounds.getCentre();
    auto size = buttonBounds.getWidth() * 0.35f;

    if (playButtonActive)
    {
        // Draw pause bars
        float barWidth = size * 0.3f;
        float barHeight = size;
        float gap = size * 0.3f;

        g.setColour(symbolColor);
        g.fillRoundedRectangle(center.x - gap / 2 - barWidth, center.y - barHeight / 2,
                               barWidth, barHeight, 2.0f);
        g.fillRoundedRectangle(center.x + gap / 2, center.y - barHeight / 2,
                               barWidth, barHeight, 2.0f);
    }
    else
    {
        // Draw play triangle
        juce::Path triangle;
        float offset = size * 0.1f;  // Slight offset to center visually
        triangle.addTriangle(
            center.x - size * 0.4f + offset, center.y - size * 0.5f,
            center.x - size * 0.4f + offset, center.y + size * 0.5f,
            center.x + size * 0.6f + offset, center.y
        );

        g.setColour(symbolColor);
        g.fillPath(triangle);
    }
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

void TransportControls::onPlayButtonClicked()
{
    bool newState = !playButtonActive;
    listeners.call([newState](Listener& l) { l.playButtonClicked(newState); });
}
