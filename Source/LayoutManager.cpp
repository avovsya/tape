#include "LayoutManager.h"

juce::Rectangle<int> LayoutManager::getTopBarBounds(juce::Rectangle<int> totalBounds)
{
    return totalBounds.removeFromTop(TOP_BAR_HEIGHT).reduced(PADDING, 0);
}

juce::Rectangle<int> LayoutManager::getWheelBounds(juce::Rectangle<int> totalBounds)
{
    auto bounds = totalBounds;
    bounds.removeFromTop(TOP_BAR_HEIGHT + PADDING);

    int availableHeight = bounds.getHeight() - WAVEFORM_HEIGHT - CONTROLS_HEIGHT - PADDING * 3;
    int wheelHeight = juce::jmax(150, availableHeight);

    return bounds.removeFromTop(wheelHeight).reduced(PADDING, 0);
}

juce::Rectangle<int> LayoutManager::getWaveformBounds(juce::Rectangle<int> totalBounds)
{
    auto bounds = totalBounds;
    bounds.removeFromTop(TOP_BAR_HEIGHT + PADDING);

    int availableHeight = bounds.getHeight() - CONTROLS_HEIGHT - PADDING * 2;
    int wheelHeight = juce::jmax(150, availableHeight - WAVEFORM_HEIGHT - PADDING);
    bounds.removeFromTop(wheelHeight + PADDING);

    return bounds.removeFromTop(WAVEFORM_HEIGHT).reduced(PADDING, 0);
}

juce::Rectangle<int> LayoutManager::getControlsBounds(juce::Rectangle<int> totalBounds)
{
    return totalBounds.removeFromBottom(CONTROLS_HEIGHT).reduced(PADDING, 0);
}
