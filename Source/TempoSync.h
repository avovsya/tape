#pragma once

#include <JuceHeader.h>

/**
 * TempoSync - Handles tempo synchronization and transport information from the host.
 * Uses JUCE's AudioPlayHead to get accurate timing information instead of relying on MIDI clock.
 * Provides beat detection, transport state monitoring, and tempo-based timing.
 */
class TempoSync
{
public:
    TempoSync();
    ~TempoSync();
    
    /** Update with current audio playhead information */
    void update(juce::AudioPlayHead* playHead, int numSamples, double sampleRate);
    
    /** Check if transport is playing */
    bool isPlaying() const { return isTransportPlaying; }
    
    /** Check if transport state changed (for visual feedback) */
    bool hasTransportChanged() const { return transportStateChanged; }
    
    /** Check if transport just started playing */
    bool hasTransportStarted() const { return transportJustStarted; }
    
    /** Check if transport just stopped */
    bool hasTransportStopped() const { return transportJustStopped; }
    
    /** Check if a new beat occurred (for triggering samples) */
    bool hasNewBeat() const { return newBeatDetected; }
    
    /** Check if a new bar started */
    bool hasNewBar() const { return newBarDetected; }
    
    /** Check if a new 16th note step occurred (for step sequencer) */
    bool hasNewStep() const { return newStepDetected; }
    
    /** Check if we're currently at the beginning of a bar */
    bool isAtBarStart() const;
    
    /** Get position within current bar (0.0 to 4.0 for 4/4 time) */
    double getPositionInBar() const;
    
    /** Get current 16th note step within bar (0-15) */
    int getCurrentStep() const { return currentStep; }
    
    /** Get current tempo in BPM */
    double getCurrentTempo() const { return currentTempo; }
    
    /** Get current transport position in beats */
    double getCurrentPositionInBeats() const { return currentPositionBeats; }
    
    /** Get current bar position */
    int getCurrentBar() const { return currentBar; }
    
    /** Get current beat within bar */
    int getCurrentBeat() const { return currentBeat; }
    
    /** Get sample offset within current buffer where bar boundary occurs (-1 if no bar boundary) */
    int getBarBoundarySampleOffset() const { return barBoundarySampleOffset; }
    
    /** Get samples per 16th note (for ratchet timing) */
    double getSamplesPerSixteenth() const { return samplesPerBeat / 4.0; }
    
    /** Reset state (call after processing flags) */
    void resetFlags();

private:
    // Transport state
    bool isTransportPlaying = false;
    bool wasTransportPlaying = false;
    bool transportStateChanged = false;
    bool transportJustStarted = false;
    bool transportJustStopped = false;
    
    // Tempo information
    double currentTempo = 120.0;
    double currentPositionBeats = 0.0;
    int currentBar = 1;
    int currentBeat = 1;
    double positionInBar = 0.0; // Position within current bar (0.0 to 4.0 for 4/4)
    
    // Beat detection
    double lastBeatPosition = -1.0;
    bool newBeatDetected = false;
    
    // Bar detection
    int lastBar = 0;
    bool newBarDetected = false;
    
    // Step detection (16th notes)
    double lastStepPosition = -1.0;
    bool newStepDetected = false;
    int currentStep = 0; // 0-15 for 16 steps per bar
    
    // Sample-accurate timing
    double samplesPerBeat = 0.0;
    double currentSamplePosition = 0.0;
    int barBoundarySampleOffset = -1; // Sample offset where bar starts in current buffer
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TempoSync)
};
