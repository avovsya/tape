#include "MidiHandler.h"
#include "StateManager.h"
#include "PlaybackEngine.h"
#include "SliceManager.h"

MidiHandler::MidiHandler(StateManager& sm, PlaybackEngine& pe, SliceManager& slm)
    : stateManager(sm)
    , playbackEngine(pe)
    , sliceManager(slm)
{
}

void MidiHandler::processMidiMessage(const juce::MidiMessage& message)
{
    if (message.isNoteOn())
    {
        handleNoteOn(message.getNoteNumber(), message.getFloatVelocity());
    }
    else if (message.isNoteOff())
    {
        handleNoteOff(message.getNoteNumber());
    }
    else if (message.isPitchWheel())
    {
        handlePitchBend(message.getPitchWheelValue());
    }
}

void MidiHandler::handleNoteOn(int noteNumber, float velocity)
{
    activeNote = noteNumber;
    triggerSliceFromMidiNote(noteNumber, velocity);
}

void MidiHandler::handleNoteOff(int noteNumber)
{
    if (noteNumber == activeNote)
    {
        activeNote = -1;
        // In Trigger mode (always used), note off doesn't stop playback
    }
}

void MidiHandler::handlePitchBend(int pitchBendValue)
{
    // Convert MIDI pitch bend (0-16383, center at 8192) to pitch ratio
    // Range: -2 to +2 semitones = 0.89 to 1.12 pitch ratio
    float normalizedBend = (pitchBendValue - 8192) / 8192.0f;
    float semitones = normalizedBend * 2.0f; // +/- 2 semitones
    currentPitchRatio = std::pow(2.0f, semitones / 12.0f);
}

void MidiHandler::triggerSliceFromMidiNote(int noteNumber, float velocity)
{
    // Map MIDI note to slice index
    // C1 (36) = slice 0, C#1 (37) = slice 1, etc.
    int sliceIndex = noteNumber - MidiConstants::BASE_MIDI_NOTE;

    auto markers = stateManager.getSliceMarkers();
    int sliceCount = static_cast<int>(markers.size()) - 1;

    if (sliceIndex >= 0 && sliceIndex < sliceCount)
    {
        int startSample = markers[sliceIndex];
        int endSample = markers[sliceIndex + 1];

        playbackEngine.startSlicePlaybackFromRecordingBuffer(
            startSample,
            endSample,
            velocity,
            currentPitchRatio,
            PlaybackDirection::Forward
        );
    }
}
