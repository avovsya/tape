#pragma once

#include <JuceHeader.h>

class RecordingEngine;
class SliceManager;
class StateManager;

/**
 * WaveformDisplay - Simplified waveform display for Tape VST.
 *
 * Shows recorded audio waveform with slice markers.
 * Click on slice to trigger playback.
 */
class WaveformDisplay : public juce::Component, public juce::Timer
{
public:
    // Listener interface
    class Listener
    {
    public:
        virtual ~Listener() = default;
        virtual void sliceClicked(int sliceIndex) = 0;
        virtual void markerDragged(int markerIndex, int newPosition) {}
    };

    WaveformDisplay(RecordingEngine& recordingEngine, SliceManager& sliceManager, StateManager& stateManager);
    ~WaveformDisplay() override;

    // Component overrides
    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

    // Timer for waveform updates
    void timerCallback() override;

    // State
    void setPlayheadPosition(float position);
    void updateWaveform();

    // Listener management
    void addListener(Listener* listener);
    void removeListener(Listener* listener);

private:
    void drawWaveform(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawSliceMarkers(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawPlayhead(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawRecordingProgress(juce::Graphics& g, juce::Rectangle<float> bounds);

    int screenXToSamplePosition(float x) const;
    float samplePositionToScreenX(int samplePos) const;
    int findNearestMarker(float x) const;
    int findSliceAtPosition(float x) const;

    RecordingEngine& recordingEngine;
    SliceManager& sliceManager;
    StateManager& stateManager;

    juce::ListenerList<Listener> listeners;

    // Cached waveform data
    std::vector<float> waveformPeaks;
    int cachedRecordingLength = 0;

    // Playhead
    float playheadPosition = 0.0f;

    // Marker dragging
    int draggingMarkerIndex = -1;
    static constexpr int MARKER_DRAG_THRESHOLD = 10;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformDisplay)
};
