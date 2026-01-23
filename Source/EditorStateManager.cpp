#include "EditorStateManager.h"

void EditorStateManager::setPlayheadDisplayPosition(float position)
{
    playheadPosition.store(position);
    listeners.call([position](Listener& l) { l.playheadPositionChanged(position); });
}

float EditorStateManager::getPlayheadDisplayPosition() const
{
    return playheadPosition.load();
}

void EditorStateManager::setPlayheadActive(bool active)
{
    playheadActive.store(active);
}

bool EditorStateManager::isPlayheadActive() const
{
    return playheadActive.load();
}

void EditorStateManager::setMidiActive(bool active)
{
    midiActive.store(active);
    listeners.call([active](Listener& l) { l.midiActivityChanged(active); });
}

bool EditorStateManager::isMidiActive() const
{
    return midiActive.load();
}

void EditorStateManager::triggerMidiIndicator()
{
    setMidiActive(true);
    // The indicator should be cleared by a timer in the UI
}

void EditorStateManager::addListener(Listener* listener)
{
    listeners.add(listener);
}

void EditorStateManager::removeListener(Listener* listener)
{
    listeners.remove(listener);
}
