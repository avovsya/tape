#pragma once

#include <JuceHeader.h>

/**
 * LayoutManager - Simplified layout management for Tape VST.
 */
class LayoutManager
{
public:
    // Layout constants
    static constexpr int TOP_BAR_HEIGHT = 40;
    static constexpr int WHEEL_SECTION_HEIGHT = 250;
    static constexpr int WAVEFORM_HEIGHT = 100;
    static constexpr int CONTROLS_HEIGHT = 60;
    static constexpr int PADDING = 8;

    // Calculate bounds for each section
    static juce::Rectangle<int> getTopBarBounds(juce::Rectangle<int> totalBounds);
    static juce::Rectangle<int> getWheelBounds(juce::Rectangle<int> totalBounds);
    static juce::Rectangle<int> getWaveformBounds(juce::Rectangle<int> totalBounds);
    static juce::Rectangle<int> getControlsBounds(juce::Rectangle<int> totalBounds);

    // Minimum window size
    static constexpr int MIN_WIDTH = 400;
    static constexpr int MIN_HEIGHT = TOP_BAR_HEIGHT + WHEEL_SECTION_HEIGHT + WAVEFORM_HEIGHT + CONTROLS_HEIGHT + PADDING * 5;

    // Default window size
    static constexpr int DEFAULT_WIDTH = 500;
    static constexpr int DEFAULT_HEIGHT = 500;
};
