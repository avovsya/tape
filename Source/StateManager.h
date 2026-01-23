#pragma once

#include <JuceHeader.h>

/**
 * StateManager - Simplified state management for Tape VST.
 *
 * Only manages slice markers state (no sequencer state).
 */
class StateManager
{
public:
    // State IDs
    static inline const juce::Identifier SLICE_MARKERS{"SliceMarkers"};
    static inline const juce::Identifier RECORDING_LENGTH_BARS{"RecordingLengthBars"};

    // Listener interface
    class Listener
    {
    public:
        virtual ~Listener() = default;
        virtual void stateChanged(const juce::Identifier& property) = 0;
    };

    StateManager();
    ~StateManager() = default;

    // Slice Markers
    void setSliceMarkers(const std::vector<int>& markers);
    std::vector<int> getSliceMarkers() const;
    void updateSingleMarker(int index, int position);
    int getSliceMarkerCount() const;
    void blockRecalculation(bool block);
    bool isRecalculationBlocked() const;

    // Recording Length
    void setRecordingLengthBars(int bars);
    int getRecordingLengthBars() const;

    // Listener Management
    void addListener(Listener* listener);
    void removeListener(Listener* listener);

    // State Persistence
    juce::ValueTree getStateTree() const;
    void loadStateTree(const juce::ValueTree& tree);

private:
    void notifyListeners(const juce::Identifier& property);

    juce::ValueTree state;
    juce::ListenerList<Listener> listeners;

    std::vector<int> sliceMarkers;
    int recordingLengthBars = 4;
    bool recalculationBlocked = false;

    mutable juce::CriticalSection stateLock;
};
