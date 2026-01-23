#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
 * AudioUtilities - Static utility functions for audio processing operations.
 * 
 * This class provides reusable audio processing functions that can be used
 * throughout the plugin. All methods are static for easy access without
 * instantiation.
 * 
 * Benefits:
 * - Reusable audio processing algorithms
 * - Centralized audio utility functions
 * - Easy to test and maintain
 * - Performance optimized implementations
 * - Follows JUCE audio processing conventions
 */
class AudioUtilities
{
public:
    //==============================================================================
    // Level Calculation Methods
    
    /**
     * Calculates RMS (Root Mean Square) level of an audio buffer.
     * @param buffer The audio buffer to analyze
     * @return RMS level (0.0 to 1.0+)
     */
    static float calculateRMS(const juce::AudioBuffer<float>& buffer);
    
    /**
     * Calculates peak level of an audio buffer.
     * @param buffer The audio buffer to analyze
     * @return Peak level (0.0 to 1.0+)
     */
    static float calculatePeak(const juce::AudioBuffer<float>& buffer);
    
    /**
     * Calculates RMS level for a specific channel of an audio buffer.
     * @param buffer The audio buffer to analyze
     * @param channel The channel index
     * @return RMS level for the specified channel
     */
    static float calculateChannelRMS(const juce::AudioBuffer<float>& buffer, int channel);
    
    /**
     * Calculates peak level for a specific channel of an audio buffer.
     * @param buffer The audio buffer to analyze
     * @param channel The channel index
     * @return Peak level for the specified channel
     */
    static float calculateChannelPeak(const juce::AudioBuffer<float>& buffer, int channel);
    
    //==============================================================================
    // Buffer Management Methods
    
    /**
     * Copies input buffer to a separate buffer for processing.
     * @param inputBuffer The source buffer
     * @param outputBuffer The destination buffer (will be resized if needed)
     */
    static void copyInputBuffer(const juce::AudioBuffer<float>& inputBuffer, 
                               juce::AudioBuffer<float>& outputBuffer);
    
    /**
     * Clears unused output channels that don't have corresponding input channels.
     * @param buffer The audio buffer to clear
     * @param numInputChannels Number of input channels
     * @param numOutputChannels Number of output channels
     */
    static void clearUnusedChannels(juce::AudioBuffer<float>& buffer, 
                                   int numInputChannels, 
                                   int numOutputChannels);
    
    //==============================================================================
    // Mixing and Gain Methods
    
    /**
     * Applies gain to an audio buffer.
     * @param buffer The audio buffer to process
     * @param gain The gain factor to apply (1.0 = no change, 0.5 = -6dB, etc.)
     */
    static void applyGain(juce::AudioBuffer<float>& buffer, float gain);
    
    /**
     * Applies gain to a specific channel of an audio buffer.
     * @param buffer The audio buffer to process
     * @param channel The channel index
     * @param gain The gain factor to apply
     */
    static void applyChannelGain(juce::AudioBuffer<float>& buffer, int channel, float gain);
    
    /**
     * Mixes two audio buffers with specified mix ratio.
     * @param outputBuffer The destination buffer (will contain the mixed result)
     * @param inputBuffer The input buffer to mix in
     * @param mixRatio Mix ratio (0.0 = only output, 1.0 = only input, 0.5 = equal mix)
     */
    static void mixBuffers(juce::AudioBuffer<float>& outputBuffer, 
                          const juce::AudioBuffer<float>& inputBuffer, 
                          float mixRatio);
    
    /**
     * Mixes two audio buffers with separate gain controls.
     * @param outputBuffer The destination buffer (will contain the mixed result)
     * @param inputBuffer The input buffer to mix in
     * @param outputGain Gain for the output buffer
     * @param inputGain Gain for the input buffer
     */
    static void mixBuffersWithGain(juce::AudioBuffer<float>& outputBuffer, 
                                  const juce::AudioBuffer<float>& inputBuffer, 
                                  float outputGain, 
                                  float inputGain);
    
    //==============================================================================
    // Pitch Shifting and Interpolation Methods
    
    /**
     * Performs linear interpolation between two sample values.
     * @param sample1 First sample value
     * @param sample2 Second sample value
     * @param fraction Interpolation fraction (0.0 = sample1, 1.0 = sample2)
     * @return Interpolated sample value
     */
    static float linearInterpolate(float sample1, float sample2, float fraction);

    /**
     * Performs 4-point Hermite (Catmull-Rom) interpolation for high-quality resampling.
     * This provides -40dB stopband attenuation vs -13dB for linear interpolation,
     * significantly reducing metallic artifacts during scrubbing.
     * @param y0 Sample before the interpolation region
     * @param y1 First sample of the interpolation region
     * @param y2 Second sample of the interpolation region
     * @param y3 Sample after the interpolation region
     * @param fraction Interpolation fraction (0.0 = y1, 1.0 = y2)
     * @return Interpolated sample value
     */
    static float hermiteInterpolate(float y0, float y1, float y2, float y3, float fraction);
    
    /**
     * Calculates pitch-shifted sample position.
     * @param currentPosition Current playback position
     * @param sampleIndex Sample index within the current block
     * @param pitchRatio Pitch ratio (1.0 = normal, 2.0 = octave up, 0.5 = octave down)
     * @return Pitch-shifted position
     */
    static float calculatePitchShiftedPosition(float currentPosition, 
                                              int sampleIndex, 
                                              float pitchRatio);
    
    /**
     * Reads a sample from a circular buffer with pitch shifting (linear interpolation).
     * @param buffer The circular buffer
     * @param channel The channel index
     * @param startPosition Start position in the buffer
     * @param sourcePosition Source position (may be fractional for interpolation)
     * @param bufferSize Size of the circular buffer
     * @return Interpolated sample value
     */
    static float readPitchShiftedSample(const juce::AudioBuffer<float>& buffer,
                                       int channel,
                                       int startPosition,
                                       float sourcePosition,
                                       int bufferSize);

    /**
     * Reads a sample using Hermite interpolation for high-quality scrub playback.
     * Uses 4 surrounding samples with proper buffer boundary handling.
     * @param buffer The audio buffer
     * @param channel The channel index
     * @param position Fractional position in the buffer
     * @param bufferLength Total length of valid audio in the buffer
     * @return Hermite-interpolated sample value
     */
    static float readSampleHermite(const juce::AudioBuffer<float>& buffer,
                                   int channel,
                                   float position,
                                   int bufferLength);
    
    //==============================================================================
    // Buffer Position and Wrapping Methods
    
    /**
     * Wraps a position to stay within buffer bounds (circular buffer).
     * @param position The position to wrap
     * @param bufferSize The size of the buffer
     * @return Wrapped position
     */
    static int wrapBufferPosition(int position, int bufferSize);
    
    /**
     * Wraps a position to stay within buffer bounds (circular buffer).
     * @param position The position to wrap (can be fractional)
     * @param bufferSize The size of the buffer
     * @return Wrapped position
     */
    static float wrapBufferPosition(float position, int bufferSize);
    
    /**
     * Calculates the length of a slice in a circular buffer.
     * @param startSample Start sample position
     * @param endSample End sample position
     * @param bufferSize Size of the circular buffer
     * @return Length of the slice
     */
    static int calculateSliceLength(int startSample, int endSample, int bufferSize);
    
    //==============================================================================
    // Validation and Safety Methods
    
    /**
     * Validates that a gain value is within reasonable bounds.
     * @param gain The gain value to validate
     * @return true if gain is valid, false otherwise
     */
    static bool isValidGain(float gain);
    
    /**
     * Validates that a mix ratio is within valid bounds (0.0 to 1.0).
     * @param mixRatio The mix ratio to validate
     * @return true if mix ratio is valid, false otherwise
     */
    static bool isValidMixRatio(float mixRatio);
    
    /**
     * Validates that a pitch ratio is within reasonable bounds.
     * @param pitchRatio The pitch ratio to validate
     * @return true if pitch ratio is valid, false otherwise
     */
    static bool isValidPitchRatio(float pitchRatio);
    
    /**
     * Clamps a value to a specified range.
     * @param value The value to clamp
     * @param minValue Minimum allowed value
     * @param maxValue Maximum allowed value
     * @return Clamped value
     */
    static float clamp(float value, float minValue, float maxValue);
    
    /**
     * Clamps a gain value to reasonable bounds (0.0 to 10.0).
     * @param gain The gain value to clamp
     * @return Clamped gain value
     */
    static float clampGain(float gain);
    
    /**
     * Clamps a mix ratio to valid bounds (0.0 to 1.0).
     * @param mixRatio The mix ratio to clamp
     * @return Clamped mix ratio
     */
    static float clampMixRatio(float mixRatio);
    
    /**
     * Clamps a pitch ratio to reasonable bounds (0.1 to 4.0).
     * @param pitchRatio The pitch ratio to clamp
     * @return Clamped pitch ratio
     */
    static float clampPitchRatio(float pitchRatio);

private:
    //==============================================================================
    // Private constructor to prevent instantiation
    AudioUtilities() = delete;
    
    //==============================================================================
    // Constants
    static constexpr float MIN_GAIN = 0.0f;
    static constexpr float MAX_GAIN = 10.0f;
    static constexpr float MIN_MIX_RATIO = 0.0f;
    static constexpr float MAX_MIX_RATIO = 1.0f;
    static constexpr float MIN_PITCH_RATIO = 0.1f;
    static constexpr float MAX_PITCH_RATIO = 4.0f;
};
