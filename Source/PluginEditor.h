#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "TapeWheelDisplay.h"
#include "WaveformDisplay.h"
#include "TransportControls.h"
#include "RecordingLengthControls.h"
#include "SliceControls.h"
#include "LayoutManager.h"
#include "EditorStateManager.h"

/**
 * TapeVSTAudioProcessorEditor - Main editor for Tape VST.
 *
 * UI featuring:
 * - Tape wheel for scrubbing
 * - Waveform display with slice markers
 * - Transport and recording controls
 * - Mix slider
 */
class TapeVSTAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     public juce::Timer,
                                     public TapeWheelDisplay::Listener,
                                     public WaveformDisplay::Listener,
                                     public SliceControls::Listener,
                                     public TransportControls::Listener
{
public:
    TapeVSTAudioProcessorEditor(TapeVSTAudioProcessor&);
    ~TapeVSTAudioProcessorEditor() override;

    // Component overrides
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;

    // Timer
    void timerCallback() override;

    // TapeWheelDisplay::Listener
    void wheelPositionChanged(float position) override;
    void wheelVelocityChanged(float velocity) override;
    void wheelPlaybackStarted() override;
    void wheelPlaybackStopped() override;

    // WaveformDisplay::Listener
    void sliceClicked(int sliceIndex) override;
    void markerDragged(int markerIndex, int newPosition) override;

    // SliceControls::Listener
    void sliceCountChanged(int newCount) override;

    // TransportControls::Listener
    void recordButtonClicked(bool isRecording) override;
    void continuousRecordingChanged(bool continuous) override;

    // State
    EditorStateManager editorStateManager;

    // Playback control
    void toggleMotorPlayback();
    void setMotorPlayback(bool enabled);

private:
    void setupUI();
    void updatePlayheadPosition();
    void onNewRecordingAvailable();

    TapeVSTAudioProcessor& audioProcessor;

    // Playback state
    bool motorPlaybackActive = false;

    // UI Components
    TapeWheelDisplay tapeWheel;
    WaveformDisplay waveformDisplay;
    TransportControls transportControls;
    RecordingLengthControls recordingLengthControls;
    SliceControls sliceControls;

    // Mix slider
    juce::Slider mixSlider;
    juce::Label mixLabelLeft;
    juce::Label mixLabelRight;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;

    // BPM display
    juce::Label bpmLabel;

    // Look and feel
    class FlatLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        FlatLookAndFeel();
        void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                              float sliderPos, float minSliderPos, float maxSliderPos,
                              const juce::Slider::SliderStyle style, juce::Slider& slider) override;
    };

    FlatLookAndFeel flatLookAndFeel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TapeVSTAudioProcessorEditor)
};
