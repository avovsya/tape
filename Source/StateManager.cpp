#include "StateManager.h"

StateManager::StateManager()
    : state("TapeVSTState")
{
    sliceMarkers = {0}; // Default single marker at start
}

void StateManager::setSliceMarkers(const std::vector<int>& markers)
{
    juce::ScopedLock lock(stateLock);
    sliceMarkers = markers;

    // Convert to string for ValueTree storage
    juce::String markersString;
    for (size_t i = 0; i < markers.size(); ++i)
    {
        if (i > 0) markersString += " ";
        markersString += juce::String(markers[i]);
    }
    state.setProperty(SLICE_MARKERS, markersString, nullptr);

    notifyListeners(SLICE_MARKERS);
}

std::vector<int> StateManager::getSliceMarkers() const
{
    juce::ScopedLock lock(stateLock);
    return sliceMarkers;
}

void StateManager::updateSingleMarker(int index, int position)
{
    juce::ScopedLock lock(stateLock);
    if (index >= 0 && index < static_cast<int>(sliceMarkers.size()))
    {
        sliceMarkers[index] = position;

        // Update ValueTree
        juce::String markersString;
        for (size_t i = 0; i < sliceMarkers.size(); ++i)
        {
            if (i > 0) markersString += " ";
            markersString += juce::String(sliceMarkers[i]);
        }
        state.setProperty(SLICE_MARKERS, markersString, nullptr);

        notifyListeners(SLICE_MARKERS);
    }
}

int StateManager::getSliceMarkerCount() const
{
    juce::ScopedLock lock(stateLock);
    return static_cast<int>(sliceMarkers.size());
}

void StateManager::blockRecalculation(bool block)
{
    recalculationBlocked = block;
}

bool StateManager::isRecalculationBlocked() const
{
    return recalculationBlocked;
}

void StateManager::setRecordingLengthBars(int bars)
{
    juce::ScopedLock lock(stateLock);
    recordingLengthBars = bars;
    state.setProperty(RECORDING_LENGTH_BARS, bars, nullptr);
    notifyListeners(RECORDING_LENGTH_BARS);
}

int StateManager::getRecordingLengthBars() const
{
    juce::ScopedLock lock(stateLock);
    return recordingLengthBars;
}

void StateManager::addListener(Listener* listener)
{
    listeners.add(listener);
}

void StateManager::removeListener(Listener* listener)
{
    listeners.remove(listener);
}

juce::ValueTree StateManager::getStateTree() const
{
    juce::ScopedLock lock(stateLock);
    return state.createCopy();
}

void StateManager::loadStateTree(const juce::ValueTree& tree)
{
    juce::ScopedLock lock(stateLock);

    if (tree.isValid())
    {
        state = tree.createCopy();

        // Restore slice markers
        juce::String markersString = state.getProperty(SLICE_MARKERS, "0").toString();
        sliceMarkers.clear();

        juce::StringArray tokens;
        tokens.addTokens(markersString, " ", "");

        for (const auto& token : tokens)
        {
            if (token.isNotEmpty())
            {
                sliceMarkers.push_back(token.getIntValue());
            }
        }

        if (sliceMarkers.empty())
        {
            sliceMarkers.push_back(0);
        }

        // Restore recording length
        recordingLengthBars = state.getProperty(RECORDING_LENGTH_BARS, 4);
    }
}

void StateManager::notifyListeners(const juce::Identifier& property)
{
    listeners.call([&property](Listener& l) { l.stateChanged(property); });
}
