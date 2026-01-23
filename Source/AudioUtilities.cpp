#include "AudioUtilities.h"

//==============================================================================
// Constants are defined inline in the header file (C++17)

//==============================================================================
// Level Calculation Methods
float AudioUtilities::calculateRMS(const juce::AudioBuffer<float>& buffer)
{
    if (buffer.getNumSamples() == 0 || buffer.getNumChannels() == 0)
        return 0.0f;
    
    float sum = 0.0f;
    int totalSamples = 0;
    
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* channelData = buffer.getReadPointer(channel);
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            sum += channelData[sample] * channelData[sample];
            totalSamples++;
        }
    }
    
    return std::sqrt(sum / totalSamples);
}

float AudioUtilities::calculatePeak(const juce::AudioBuffer<float>& buffer)
{
    if (buffer.getNumSamples() == 0 || buffer.getNumChannels() == 0)
        return 0.0f;
    
    float peak = 0.0f;
    
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* channelData = buffer.getReadPointer(channel);
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            peak = juce::jmax(peak, std::abs(channelData[sample]));
        }
    }
    
    return peak;
}

float AudioUtilities::calculateChannelRMS(const juce::AudioBuffer<float>& buffer, int channel)
{
    if (channel < 0 || channel >= buffer.getNumChannels() || buffer.getNumSamples() == 0)
        return 0.0f;
    
    auto* channelData = buffer.getReadPointer(channel);
    float sum = 0.0f;
    
    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        sum += channelData[sample] * channelData[sample];
    }
    
    return std::sqrt(sum / buffer.getNumSamples());
}

float AudioUtilities::calculateChannelPeak(const juce::AudioBuffer<float>& buffer, int channel)
{
    if (channel < 0 || channel >= buffer.getNumChannels() || buffer.getNumSamples() == 0)
        return 0.0f;
    
    auto* channelData = buffer.getReadPointer(channel);
    float peak = 0.0f;
    
    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        peak = juce::jmax(peak, std::abs(channelData[sample]));
    }
    
    return peak;
}

//==============================================================================
// Buffer Management Methods
void AudioUtilities::copyInputBuffer(const juce::AudioBuffer<float>& inputBuffer, 
                                    juce::AudioBuffer<float>& outputBuffer)
{
    outputBuffer.setSize(inputBuffer.getNumChannels(), inputBuffer.getNumSamples());
    
    for (int channel = 0; channel < inputBuffer.getNumChannels(); ++channel)
    {
        outputBuffer.copyFrom(channel, 0, inputBuffer, channel, 0, inputBuffer.getNumSamples());
    }
}

void AudioUtilities::clearUnusedChannels(juce::AudioBuffer<float>& buffer, 
                                        int numInputChannels, 
                                        int numOutputChannels)
{
    for (int channel = numInputChannels; channel < numOutputChannels; ++channel)
    {
        buffer.clear(channel, 0, buffer.getNumSamples());
    }
}

//==============================================================================
// Mixing and Gain Methods
void AudioUtilities::applyGain(juce::AudioBuffer<float>& buffer, float gain)
{
    gain = clampGain(gain);
    
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* channelData = buffer.getWritePointer(channel);
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            channelData[sample] *= gain;
        }
    }
}

void AudioUtilities::applyChannelGain(juce::AudioBuffer<float>& buffer, int channel, float gain)
{
    if (channel < 0 || channel >= buffer.getNumChannels())
        return;
    
    gain = clampGain(gain);
    auto* channelData = buffer.getWritePointer(channel);
    
    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        channelData[sample] *= gain;
    }
}

void AudioUtilities::mixBuffers(juce::AudioBuffer<float>& outputBuffer, 
                               const juce::AudioBuffer<float>& inputBuffer, 
                               float mixRatio)
{
    mixRatio = clampMixRatio(mixRatio);
    
    float outputGain = 1.0f - mixRatio;
    float inputGain = mixRatio;
    
    mixBuffersWithGain(outputBuffer, inputBuffer, outputGain, inputGain);
}

void AudioUtilities::mixBuffersWithGain(juce::AudioBuffer<float>& outputBuffer, 
                                       const juce::AudioBuffer<float>& inputBuffer, 
                                       float outputGain, 
                                       float inputGain)
{
    outputGain = clampGain(outputGain);
    inputGain = clampGain(inputGain);
    
    int numChannels = juce::jmin(outputBuffer.getNumChannels(), inputBuffer.getNumChannels());
    int numSamples = juce::jmin(outputBuffer.getNumSamples(), inputBuffer.getNumSamples());
    
    for (int channel = 0; channel < numChannels; ++channel)
    {
        auto* outputData = outputBuffer.getWritePointer(channel);
        auto* inputData = inputBuffer.getReadPointer(channel);
        
        for (int sample = 0; sample < numSamples; ++sample)
        {
            outputData[sample] = outputData[sample] * outputGain + inputData[sample] * inputGain;
        }
    }
}

//==============================================================================
// Pitch Shifting and Interpolation Methods
float AudioUtilities::linearInterpolate(float sample1, float sample2, float fraction)
{
    fraction = clamp(fraction, 0.0f, 1.0f);
    return sample1 + fraction * (sample2 - sample1);
}

float AudioUtilities::hermiteInterpolate(float y0, float y1, float y2, float y3, float fraction)
{
    // 4-point Hermite (Catmull-Rom) interpolation
    // Provides ~-40dB stopband attenuation vs ~-13dB for linear
    float c0 = y1;
    float c1 = 0.5f * (y2 - y0);
    float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * fraction + c2) * fraction + c1) * fraction + c0;
}

float AudioUtilities::calculatePitchShiftedPosition(float currentPosition, 
                                                   int sampleIndex, 
                                                   float pitchRatio)
{
    pitchRatio = clampPitchRatio(pitchRatio);
    return currentPosition + (sampleIndex * pitchRatio);
}

float AudioUtilities::readPitchShiftedSample(const juce::AudioBuffer<float>& buffer,
                                            int channel,
                                            int startPosition,
                                            float sourcePosition,
                                            int bufferSize)
{
    if (channel < 0 || channel >= buffer.getNumChannels())
        return 0.0f;

    // Calculate the actual positions in the circular buffer
    int sourceSample = static_cast<int>(sourcePosition);
    float fraction = sourcePosition - sourceSample;

    int bufferPos1 = wrapBufferPosition(startPosition + sourceSample, bufferSize);
    int bufferPos2 = wrapBufferPosition(startPosition + sourceSample + 1, bufferSize);

    // Linear interpolation for pitch shifting
    float sample1 = buffer.getSample(channel, bufferPos1);
    float sample2 = buffer.getSample(channel, bufferPos2);

    return linearInterpolate(sample1, sample2, fraction);
}

float AudioUtilities::readSampleHermite(const juce::AudioBuffer<float>& buffer,
                                        int channel,
                                        float position,
                                        int bufferLength)
{
    if (channel < 0 || channel >= buffer.getNumChannels() || bufferLength <= 0)
        return 0.0f;

    // Get integer and fractional parts
    int intPos = static_cast<int>(position);
    float fraction = position - static_cast<float>(intPos);

    // Get 4 sample positions with wrapping for buffer looping
    // y0 = sample before, y1 = current, y2 = next, y3 = after next
    auto getSample = [&](int offset) -> float {
        int idx = intPos + offset;
        // Wrap position for looping behavior
        idx = ((idx % bufferLength) + bufferLength) % bufferLength;
        return buffer.getSample(channel, idx);
    };

    float y0 = getSample(-1);
    float y1 = getSample(0);
    float y2 = getSample(1);
    float y3 = getSample(2);

    return hermiteInterpolate(y0, y1, y2, y3, fraction);
}

//==============================================================================
// Buffer Position and Wrapping Methods
int AudioUtilities::wrapBufferPosition(int position, int bufferSize)
{
    if (bufferSize <= 0)
        return 0;
    
    return ((position % bufferSize) + bufferSize) % bufferSize;
}

float AudioUtilities::wrapBufferPosition(float position, int bufferSize)
{
    if (bufferSize <= 0)
        return 0.0f;
    
    int intPosition = static_cast<int>(position);
    float fraction = position - intPosition;
    
    int wrappedIntPosition = wrapBufferPosition(intPosition, bufferSize);
    int wrappedNextPosition = wrapBufferPosition(intPosition + 1, bufferSize);
    
    return static_cast<float>(wrappedIntPosition) + fraction * (wrappedNextPosition - wrappedIntPosition);
}

int AudioUtilities::calculateSliceLength(int startSample, int endSample, int bufferSize)
{
    if (endSample >= startSample)
    {
        return endSample - startSample;
    }
    else
    {
        return bufferSize - startSample + endSample;
    }
}

//==============================================================================
// Validation and Safety Methods
bool AudioUtilities::isValidGain(float gain)
{
    return gain >= MIN_GAIN && gain <= MAX_GAIN;
}

bool AudioUtilities::isValidMixRatio(float mixRatio)
{
    return mixRatio >= MIN_MIX_RATIO && mixRatio <= MAX_MIX_RATIO;
}

bool AudioUtilities::isValidPitchRatio(float pitchRatio)
{
    return pitchRatio >= MIN_PITCH_RATIO && pitchRatio <= MAX_PITCH_RATIO;
}

float AudioUtilities::clamp(float value, float minValue, float maxValue)
{
    return juce::jlimit(minValue, maxValue, value);
}

float AudioUtilities::clampGain(float gain)
{
    return clamp(gain, MIN_GAIN, MAX_GAIN);
}

float AudioUtilities::clampMixRatio(float mixRatio)
{
    return clamp(mixRatio, MIN_MIX_RATIO, MAX_MIX_RATIO);
}

float AudioUtilities::clampPitchRatio(float pitchRatio)
{
    return clamp(pitchRatio, MIN_PITCH_RATIO, MAX_PITCH_RATIO);
}
