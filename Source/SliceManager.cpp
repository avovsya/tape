#include "SliceManager.h"
#include "StateManager.h"

SliceManager::SliceManager(StateManager& sm)
    : stateManager(sm)
{
    cachedMarkers = {0};
}

void SliceManager::calculateSliceMarkers(int recordingLength, int sliceCount)
{
    if (recalculationBlocked || recordingLength <= 0 || sliceCount <= 0)
        return;

    std::vector<int> markers;
    markers.reserve(sliceCount + 1);

    int sliceLength = recordingLength / sliceCount;
    int remainder = recordingLength % sliceCount;

    int currentPosition = 0;
    for (int i = 0; i <= sliceCount; ++i)
    {
        markers.push_back(currentPosition);

        if (i < sliceCount)
        {
            int currentSliceLength = sliceLength;
            // Distribute remainder across first slices
            if (i < remainder)
                currentSliceLength++;
            currentPosition += currentSliceLength;
        }
    }

    // Ensure last marker is exactly at recording length
    if (!markers.empty())
        markers.back() = recordingLength;

    cachedMarkers = markers;
    cachedSliceCount = sliceCount;

    stateManager.setSliceMarkers(markers);
    notifyListeners();
}

std::vector<int> SliceManager::getSliceMarkers() const
{
    return stateManager.getSliceMarkers();
}

int SliceManager::getSliceCount() const
{
    auto markers = getSliceMarkers();
    return markers.empty() ? 0 : static_cast<int>(markers.size()) - 1;
}

int SliceManager::getSliceStartSample(int sliceIndex) const
{
    auto markers = getSliceMarkers();
    if (sliceIndex >= 0 && sliceIndex < static_cast<int>(markers.size()) - 1)
        return markers[sliceIndex];
    return 0;
}

int SliceManager::getSliceEndSample(int sliceIndex) const
{
    auto markers = getSliceMarkers();
    if (sliceIndex >= 0 && sliceIndex < static_cast<int>(markers.size()) - 1)
        return markers[sliceIndex + 1];
    return 0;
}

void SliceManager::updateMarkerPosition(int markerIndex, int newPosition)
{
    stateManager.updateSingleMarker(markerIndex, newPosition);
    notifyListeners();
}

void SliceManager::blockRecalculation(bool block)
{
    recalculationBlocked = block;
    stateManager.blockRecalculation(block);
}

bool SliceManager::isRecalculationBlocked() const
{
    return recalculationBlocked;
}

void SliceManager::addListener(Listener* listener)
{
    listeners.add(listener);
}

void SliceManager::removeListener(Listener* listener)
{
    listeners.remove(listener);
}

void SliceManager::notifyListeners()
{
    listeners.call([](Listener& l) { l.sliceMarkersChanged(); });
}
