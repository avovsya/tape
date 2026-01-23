#include "SliceControls.h"
#include "ParameterManager.h"

SliceControls::SliceControls(ParameterManager& pm)
    : parameterManager(pm)
{
    setupButtons();
}

void SliceControls::setupButtons()
{
    for (size_t i = 0; i < sliceCounts.size(); ++i)
    {
        auto* button = new juce::TextButton(juce::String(sliceCounts[i]));
        button->setClickingTogglesState(false);
        button->onClick = [this, i]()
        {
            selectedIndex = static_cast<int>(i);
            updateButtonStates();

            // Update parameter
            int paramIndex = ParameterManager::sliceCountToIndex(sliceCounts[selectedIndex]);
            if (auto* param = parameterManager.getAPVTS().getParameter(ParameterManager::SLICE_COUNT_PARAM_ID))
            {
                param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(paramIndex)));
            }

            listeners.call([this](Listener& l) { l.sliceCountChanged(sliceCounts[selectedIndex]); });
        };

        addAndMakeVisible(button);
        sliceButtons.add(button);
    }

    // Initialize from parameter
    selectedIndex = ParameterManager::sliceCountToIndex(parameterManager.getSliceCount());
    updateButtonStates();
}

void SliceControls::updateButtonStates()
{
    for (int i = 0; i < sliceButtons.size(); ++i)
    {
        bool isSelected = (i == selectedIndex);
        sliceButtons[i]->setToggleState(isSelected, juce::dontSendNotification);

        if (isSelected)
        {
            sliceButtons[i]->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff00aaff));
            sliceButtons[i]->setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        }
        else
        {
            sliceButtons[i]->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff3a3a3a));
            sliceButtons[i]->setColour(juce::TextButton::textColourOffId, juce::Colours::grey);
        }
    }

    repaint();
}

void SliceControls::paint(juce::Graphics& g)
{
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(12.0f));
    g.drawText("Slices:", 0, 0, 50, getHeight(), juce::Justification::centredLeft);
}

void SliceControls::resized()
{
    auto bounds = getLocalBounds();
    bounds.removeFromLeft(55); // Space for label

    int buttonWidth = bounds.getWidth() / static_cast<int>(sliceButtons.size());

    for (int i = 0; i < sliceButtons.size(); ++i)
    {
        sliceButtons[i]->setBounds(bounds.removeFromLeft(buttonWidth).reduced(2));
    }
}

int SliceControls::getSelectedSliceCount() const
{
    return sliceCounts[selectedIndex];
}

void SliceControls::addListener(Listener* listener)
{
    listeners.add(listener);
}

void SliceControls::removeListener(Listener* listener)
{
    listeners.remove(listener);
}
