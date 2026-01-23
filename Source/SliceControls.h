#pragma once

#include <JuceHeader.h>

class ParameterManager;

/**
 * SliceControls - Simplified slice count selection for Tape VST.
 *
 * No playback mode selection (always uses Trigger mode).
 */
class SliceControls : public juce::Component
{
public:
    // Listener interface
    class Listener
    {
    public:
        virtual ~Listener() = default;
        virtual void sliceCountChanged(int newCount) = 0;
    };

    SliceControls(ParameterManager& parameterManager);
    ~SliceControls() override = default;

    // Component overrides
    void paint(juce::Graphics& g) override;
    void resized() override;

    // State
    int getSelectedSliceCount() const;

    // Listener management
    void addListener(Listener* listener);
    void removeListener(Listener* listener);

private:
    void setupButtons();
    void updateButtonStates();

    ParameterManager& parameterManager;

    juce::OwnedArray<juce::TextButton> sliceButtons;
    juce::ListenerList<Listener> listeners;

    std::vector<int> sliceCounts = {1, 4, 8, 16, 32};
    int selectedIndex = 1; // Default to 4 slices

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SliceControls)
};
