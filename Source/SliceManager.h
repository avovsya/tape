#pragma once

#include <JuceHeader.h>

class StateManager;

/**
 * SliceManager - Manages slice calculations and markers for Tape VST.
 */
class SliceManager
{
public:
    // Listener interface
    class Listener
    {
    public:
        virtual ~Listener() = default;
        virtual void sliceMarkersChanged() = 0;
    };

    SliceManager(StateManager& stateManager);
    ~SliceManager() = default;

    // Slice Calculation
    void calculateSliceMarkers(int recordingLength, int sliceCount);
    std::vector<int> getSliceMarkers() const;
    int getSliceCount() const;

    // Marker Access
    int getSliceStartSample(int sliceIndex) const;
    int getSliceEndSample(int sliceIndex) const;

    // Marker Editing
    void updateMarkerPosition(int markerIndex, int newPosition);
    void blockRecalculation(bool block);
    bool isRecalculationBlocked() const;

    // Listener Management
    void addListener(Listener* listener);
    void removeListener(Listener* listener);

private:
    void notifyListeners();

    StateManager& stateManager;
    juce::ListenerList<Listener> listeners;

    std::vector<int> cachedMarkers;
    int cachedSliceCount = 1;  // Default to 1 slice
    bool recalculationBlocked = false;
};
