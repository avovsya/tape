#include "TempoSync.h"

TempoSync::TempoSync()
{
    // Initialize with default values
}

TempoSync::~TempoSync()
{
}

void TempoSync::update(juce::AudioPlayHead* playHead, int numSamples, double sampleRate)
{
    // Don't reset flags here - they will be reset after all processing is complete
    // This prevents race conditions where flags are reset before recording logic can see them
    
    if (playHead == nullptr)
        return;
        
    if (auto positionInfo = playHead->getPosition())
    {
        // Update transport state
        wasTransportPlaying = isTransportPlaying;
        isTransportPlaying = positionInfo->getIsPlaying();
        
        // Check for transport state changes
        if (isTransportPlaying != wasTransportPlaying)
        {
            transportStateChanged = true;
            
            // Set specific start/stop flags
            if (isTransportPlaying && !wasTransportPlaying)
            {
                transportJustStarted = true;
                newStepDetected = true;
                lastStepPosition = -1.0; // Reset to ensure proper step detection
            }
            else if (!isTransportPlaying && wasTransportPlaying)
            {
                transportJustStopped = true;
            }
        }
        
        // Update tempo information
        if (auto bpm = positionInfo->getBpm())
        {
            currentTempo = *bpm;
            samplesPerBeat = (sampleRate * 60.0) / currentTempo;
        }
        
        // Update position information
        if (auto ppqPos = positionInfo->getPpqPosition())
        {
            currentPositionBeats = *ppqPos;
            
            // Detect new beats
            if (isTransportPlaying)
            {
                // Check if we've crossed a beat boundary
                double currentBeatFloor = std::floor(currentPositionBeats);
                double lastBeatFloor = std::floor(lastBeatPosition);
                
                if (currentBeatFloor > lastBeatFloor && lastBeatPosition >= 0.0)
                {
                    newBeatDetected = true;
                }
                
                lastBeatPosition = currentPositionBeats;
            }
            
            // Detect new 16th note steps
            if (isTransportPlaying)
            {
                // Calculate position in 16th notes (4 per beat)
                double currentPositionIn16ths = currentPositionBeats * 4.0;
                
                // Check if we've crossed a 16th note boundary
                double currentStepFloor = std::floor(currentPositionIn16ths);
                double lastStepFloor = std::floor(lastStepPosition);
                
                if (currentStepFloor > lastStepFloor && lastStepPosition >= 0.0)
                {
                    newStepDetected = true;
                }
                
                lastStepPosition = currentPositionIn16ths;
                
                // Calculate current step within bar (0-15 for 16 steps)
                // Assuming 4/4 time signature = 4 beats = 16 sixteenth notes per bar
                double stepsInBar = 16.0;
                double stepInBar = std::fmod(currentPositionIn16ths, stepsInBar);
                currentStep = static_cast<int>(stepInBar);
                
                // Ensure step is in valid range (0-15)
                if (currentStep < 0) currentStep = 0;
                if (currentStep >= 16) currentStep = 15;
            }
        }
        
        // Update bar and beat information
        if (auto barPos = positionInfo->getBarCount())
        {
            // Detect new bar and calculate sample-accurate offset
            if (currentBar != *barPos)
            {
                // Only set newBarDetected if we're not at the very beginning (lastBar == 0)
                // or if we've actually moved to a new bar
                if (lastBar != 0 || *barPos > 1)
                {
                    newBarDetected = true;
                    
                    // Calculate sample-accurate offset where bar boundary occurs
                    // Use PPQ position to determine exact sample within buffer
                    if (auto ppqPos = positionInfo->getPpqPosition())
                    {
                        double beatsInBar = 4.0; // Default 4/4
                        if (auto timeSig = positionInfo->getTimeSignature())
                            beatsInBar = timeSig->numerator;
                        
                        // Calculate how far we are past the bar boundary (in beats)
                        double beatsPastBar = std::fmod(*ppqPos, beatsInBar);
                        
                        // Convert to samples
                        double samplesPastBar = beatsPastBar * samplesPerBeat;
                        
                        // Bar boundary is (numSamples - samplesPastBar) samples ago
                        // So it occurs at offset (numSamples - samplesPastBar) in current buffer
                        barBoundarySampleOffset = numSamples - static_cast<int>(samplesPastBar);
                        
                        // Clamp to valid range [0, numSamples)
                        barBoundarySampleOffset = juce::jlimit(0, numSamples - 1, barBoundarySampleOffset);
                    }
                }
            }
            else
            {
                barBoundarySampleOffset = -1; // No bar boundary in this buffer
            }
            lastBar = currentBar;
            currentBar = *barPos;
        }
        
        // Calculate beat within bar (1-based) and position in bar
        if (auto timeSig = positionInfo->getTimeSignature())
        {
            double beatsInBar = timeSig->numerator;
            positionInBar = std::fmod(currentPositionBeats, beatsInBar);
            currentBeat = static_cast<int>(positionInBar) + 1;
        }
        else
        {
            // Default to 4/4 time
            positionInBar = std::fmod(currentPositionBeats, 4.0);
            currentBeat = static_cast<int>(positionInBar) + 1;
        }
    }
    
    // Update sample-accurate position
    currentSamplePosition += numSamples;
}

void TempoSync::resetFlags()
{
    transportStateChanged = false;
    transportJustStarted = false;
    transportJustStopped = false;
    newBeatDetected = false;
    newBarDetected = false;
    newStepDetected = false;
    barBoundarySampleOffset = -1;
}

bool TempoSync::isAtBarStart() const
{
    // For precise recording timing, be more strict about bar start detection
    // Consider we're at bar start if position is within first 32nd note of the bar
    return positionInBar < 0.125; // 0.125 beats = one 32nd note in 4/4 time
}

double TempoSync::getPositionInBar() const
{
    return positionInBar;
}
