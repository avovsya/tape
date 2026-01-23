#pragma once

//==============================================================================
/**
 * MidiConstants - MIDI mapping constants for unified MIDI processing
 * 
 * This namespace defines all MIDI-related constants used for the unified
 * MIDI pipeline, including note mapping, CC assignments, and pitch bend ranges.
 * 
 * Architecture Notes:
 * - Constants are configurable for future MIDI learn functionality
 * - Designed to support external MIDI output and routing
 * - Future-proofed for additional automation lanes (filter, pan, etc.)
 */
namespace MidiConstants
{
    //==============================================================================
    // Note Mapping
    
    /**
     * Base MIDI note for slice 0 (C1 = MIDI note 36)
     * Slices map sequentially: slice 0 = C1, slice 1 = C#1, etc.
     */
    constexpr int BASE_MIDI_NOTE = 36; // C1
    
    /**
     * Maximum number of slices supported (C1 to B2 = 24 semitones)
     * Can be extended up to 127 - BASE_MIDI_NOTE if needed
     */
    constexpr int MAX_SLICES = 32;
    
    //==============================================================================
    // Control Change (CC) Assignments
    
    /**
     * CC number for playback direction control
     * Values: 0=Forward, 1=Reverse, 2=PingPong, 3=ReversePingPong
     * 
     * TODO: Make configurable via MIDI learn in future
     */
    constexpr int DIRECTION_CC = 20;
    
    /**
     * Future automation lanes (reserved for expansion)
     * These can be used when additional ValueSequencers are added
     */
    constexpr int VELOCITY_CC = 21;  // Future: Per-step velocity automation
    constexpr int FILTER_CC = 22;    // Future: Filter cutoff automation
    constexpr int PAN_CC = 23;       // Future: Pan position automation
    constexpr int REVERB_CC = 24;    // Future: Reverb send automation
    
    //==============================================================================
    // Pitch Bend Configuration
    
    /**
     * Center value for pitch bend (no pitch shift)
     * MIDI pitch bend range: 0 to 16383, center at 8192
     */
    constexpr int PITCH_BEND_CENTER = 8192;
    
    /**
     * Pitch bend range from center (±8192)
     * Full range: 0 to 16383
     */
    constexpr int PITCH_BEND_RANGE = 8192;
    
    /**
     * Pitch bend range in semitones (±1 octave = ±12 semitones)
     * Used for pitch ratio to pitch bend conversion
     * 
     * Formula: pitchRatio 0.5-2.0 maps to ±12 semitones
     * TODO: Make configurable via parameter in future
     */
    constexpr float PITCH_BEND_SEMITONES = 12.0f;
    
    //==============================================================================
    // MIDI Protocol Constants
    
    /**
     * MIDI velocity range (0-127)
     */
    constexpr int MIDI_VELOCITY_MIN = 0;
    constexpr int MIDI_VELOCITY_MAX = 127;
    
    /**
     * Default MIDI channel (1-based, channel 1)
     * TODO: Support multiple channels for MPE in future
     */
    constexpr int DEFAULT_MIDI_CHANNEL = 1;
    
    //==============================================================================
    // Conversion Helpers
    
    /**
     * Converts pitch ratio (0.5 to 2.0) to MIDI pitch bend value (0 to 16383)
     * 
     * @param pitchRatio Pitch ratio where 1.0 = no pitch shift, 0.5 = -1 octave, 2.0 = +1 octave
     * @return MIDI pitch bend value (0 to 16383)
     */
    inline int pitchRatioToPitchBend(float pitchRatio)
    {
        // Convert pitch ratio to semitones: log2(ratio) * 12
        float semitones = std::log2(pitchRatio) * 12.0f;
        
        // Clamp to ±PITCH_BEND_SEMITONES
        semitones = juce::jlimit(-PITCH_BEND_SEMITONES, PITCH_BEND_SEMITONES, semitones);
        
        // Convert semitones to pitch bend value
        // Formula: center + (semitones / range * PITCH_BEND_RANGE)
        float normalized = semitones / PITCH_BEND_SEMITONES; // -1.0 to 1.0
        int pitchBend = PITCH_BEND_CENTER + static_cast<int>(normalized * PITCH_BEND_RANGE);
        
        // Clamp to valid MIDI pitch bend range
        return juce::jlimit(0, 16383, pitchBend);
    }
    
    /**
     * Converts MIDI pitch bend value (0 to 16383) to pitch ratio (0.5 to 2.0)
     * 
     * @param pitchBendValue MIDI pitch bend value (0 to 16383)
     * @return Pitch ratio where 1.0 = no pitch shift
     */
    inline float pitchBendToPitchRatio(int pitchBendValue)
    {
        // Clamp to valid range
        pitchBendValue = juce::jlimit(0, 16383, pitchBendValue);
        
        // Convert to normalized value (-1.0 to 1.0)
        float normalized = static_cast<float>(pitchBendValue - PITCH_BEND_CENTER) / PITCH_BEND_RANGE;
        
        // Convert to semitones
        float semitones = normalized * PITCH_BEND_SEMITONES;
        
        // Convert to pitch ratio: 2^(semitones/12)
        float pitchRatio = std::pow(2.0f, semitones / 12.0f);
        
        // Clamp to reasonable range
        return juce::jlimit(0.25f, 4.0f, pitchRatio);
    }
    
    /**
     * Converts velocity (0.0 to 1.0) to MIDI velocity (0 to 127)
     * 
     * @param velocity Normalized velocity (0.0 to 1.0)
     * @return MIDI velocity value (0 to 127)
     */
    inline int velocityToMidiVelocity(float velocity)
    {
        int midiVelocity = static_cast<int>(velocity * MIDI_VELOCITY_MAX);
        return juce::jlimit(MIDI_VELOCITY_MIN, MIDI_VELOCITY_MAX, midiVelocity);
    }
    
    /**
     * Converts MIDI velocity (0 to 127) to normalized velocity (0.0 to 1.0)
     * 
     * @param midiVelocity MIDI velocity value (0 to 127)
     * @return Normalized velocity (0.0 to 1.0)
     */
    inline float midiVelocityToVelocity(int midiVelocity)
    {
        midiVelocity = juce::jlimit(MIDI_VELOCITY_MIN, MIDI_VELOCITY_MAX, midiVelocity);
        return static_cast<float>(midiVelocity) / MIDI_VELOCITY_MAX;
    }
}

