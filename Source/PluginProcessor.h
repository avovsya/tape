#pragma once

#include <JuceHeader.h>
#include "ParameterManager.h"
#include "StateManager.h"
#include "RecordingEngine.h"
#include "PlaybackEngine.h"
#include "TempoSync.h"
#include "MidiHandler.h"
#include "SliceManager.h"

/**
 * TapeVSTAudioProcessor - Main audio processor for Tape VST.
 *
 * Simplified tape-style sampler with ring buffer recording,
 * slice playback, and scrubbing capability.
 */
class TapeVSTAudioProcessor : public juce::AudioProcessor,
                               public juce::AudioProcessorValueTreeState::Listener,
                               public StateManager::Listener
{
public:
    TapeVSTAudioProcessor();
    ~TapeVSTAudioProcessor() override;

    // AudioProcessor overrides
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    // Editor
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    // Plugin info
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    // Programs
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    // State
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // APVTS Listener
    void parameterChanged(const juce::String& parameterID, float newValue) override;

    // StateManager Listener
    void stateChanged(const juce::Identifier& property) override;

    // Component access
    ParameterManager& getParameterManager() { return parameterManager; }
    StateManager& getStateManager() { return stateManager; }
    RecordingEngine& getRecordingEngine() { return recordingEngine; }
    PlaybackEngine& getPlaybackEngine() { return playbackEngine; }
    SliceManager& getSliceManager() { return sliceManager; }
    TempoSync& getTempoSync() { return tempoSync; }

    // Mix parameter access
    float getMix() const { return parameterManager.getMix(); }

private:
    // APVTS must be first (lifetime dependency)
    juce::AudioProcessorValueTreeState apvts;

    // Core components
    ParameterManager parameterManager;
    StateManager stateManager;
    TempoSync tempoSync;
    RecordingEngine recordingEngine;
    PlaybackEngine playbackEngine;
    SliceManager sliceManager;
    std::unique_ptr<MidiHandler> midiHandler;

    // Audio buffers
    juce::AudioBuffer<float> inputBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TapeVSTAudioProcessor)
};
