#pragma once

#include <JuceHeader.h>
#include "MidiConstants.h"

class StateManager;
class PlaybackEngine;
class SliceManager;

/**
 * MidiHandler - Simplified MIDI handling for Tape VST.
 *
 * Handles MIDI note input to trigger slice playback.
 * No sequencer integration.
 */
class MidiHandler
{
public:
    MidiHandler(StateManager& stateManager, PlaybackEngine& playbackEngine, SliceManager& sliceManager);
    ~MidiHandler() = default;

    // MIDI Processing
    void processMidiMessage(const juce::MidiMessage& message);
    void handleNoteOn(int noteNumber, float velocity);
    void handleNoteOff(int noteNumber);
    void handlePitchBend(int pitchBendValue);

    // State
    float getCurrentPitchRatio() const { return currentPitchRatio; }
    void setCurrentPitchRatio(float ratio) { currentPitchRatio = ratio; }

private:
    void triggerSliceFromMidiNote(int noteNumber, float velocity);

    StateManager& stateManager;
    PlaybackEngine& playbackEngine;
    SliceManager& sliceManager;

    float currentPitchRatio = 1.0f;
    int activeNote = -1;
};
