#include "PluginEditor.h"

TapeVSTAudioProcessorEditor::FlatLookAndFeel::FlatLookAndFeel()
{
    setColour(juce::Slider::backgroundColourId, juce::Colour(0xff2a2a2a));
    setColour(juce::Slider::trackColourId, juce::Colour(0xff00aaff));
    setColour(juce::Slider::thumbColourId, juce::Colours::white);
}

void TapeVSTAudioProcessorEditor::FlatLookAndFeel::drawLinearSlider(
    juce::Graphics& g, int x, int y, int width, int height,
    float sliderPos, float minSliderPos, float maxSliderPos,
    const juce::Slider::SliderStyle style, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float>(x, y, width, height);

    // Track background
    g.setColour(slider.findColour(juce::Slider::backgroundColourId));
    g.fillRoundedRectangle(bounds, 4.0f);

    // Filled portion
    auto filledWidth = sliderPos - x;
    g.setColour(slider.findColour(juce::Slider::trackColourId));
    g.fillRoundedRectangle(x, y, filledWidth, height, 4.0f);

    // Thumb
    g.setColour(slider.findColour(juce::Slider::thumbColourId));
    g.fillEllipse(sliderPos - 6.0f, y + height / 2.0f - 6.0f, 12.0f, 12.0f);
}

TapeVSTAudioProcessorEditor::TapeVSTAudioProcessorEditor(TapeVSTAudioProcessor& p)
    : AudioProcessorEditor(&p)
    , audioProcessor(p)
    , waveformDisplay(p.getRecordingEngine(), p.getSliceManager(), p.getStateManager())
    , transportControls(p.getParameterManager())
    , recordingLengthControls(p.getParameterManager())
    , sliceControls(p.getParameterManager())
{
    setLookAndFeel(&flatLookAndFeel);
    setupUI();
    setSize(LayoutManager::DEFAULT_WIDTH, LayoutManager::DEFAULT_HEIGHT);
    startTimerHz(30);
}

TapeVSTAudioProcessorEditor::~TapeVSTAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void TapeVSTAudioProcessorEditor::setupUI()
{
    // Enable keyboard focus for spacebar handling
    setWantsKeyboardFocus(true);

    // Tape wheel
    addAndMakeVisible(tapeWheel);
    tapeWheel.addListener(this);
    tapeWheel.setSampleRate(audioProcessor.getSampleRate());

    // Waveform display
    addAndMakeVisible(waveformDisplay);
    waveformDisplay.addListener(this);

    // Transport controls
    addAndMakeVisible(transportControls);
    transportControls.addListener(this);

    // Recording length controls
    addAndMakeVisible(recordingLengthControls);

    // Slice controls
    addAndMakeVisible(sliceControls);
    sliceControls.addListener(this);

    // Mix slider
    mixSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    mixSlider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    addAndMakeVisible(mixSlider);

    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getParameterManager().getAPVTS(),
        ParameterManager::MIX_PARAM_ID,
        mixSlider
    );

    // Mix labels
    mixLabelLeft.setText("INPUT", juce::dontSendNotification);
    mixLabelLeft.setFont(juce::Font(10.0f));
    mixLabelLeft.setColour(juce::Label::textColourId, juce::Colours::grey);
    mixLabelLeft.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(mixLabelLeft);

    mixLabelRight.setText("PLUGIN", juce::dontSendNotification);
    mixLabelRight.setFont(juce::Font(10.0f));
    mixLabelRight.setColour(juce::Label::textColourId, juce::Colours::grey);
    mixLabelRight.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(mixLabelRight);

    // BPM label
    bpmLabel.setFont(juce::Font(14.0f));
    bpmLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    bpmLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(bpmLabel);
}

void TapeVSTAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1a1a1a));
}

void TapeVSTAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();

    // Top bar
    auto topBar = LayoutManager::getTopBarBounds(bounds);
    bpmLabel.setBounds(topBar.removeFromLeft(100));

    auto mixArea = topBar.removeFromRight(200);
    mixLabelLeft.setBounds(mixArea.removeFromLeft(40));
    mixLabelRight.setBounds(mixArea.removeFromRight(45));
    mixSlider.setBounds(mixArea);

    // Wheel section
    auto wheelBounds = LayoutManager::getWheelBounds(bounds);
    tapeWheel.setBounds(wheelBounds);

    // Waveform
    auto waveformBounds = LayoutManager::getWaveformBounds(bounds);
    waveformDisplay.setBounds(waveformBounds);

    // Controls
    auto controlsBounds = LayoutManager::getControlsBounds(bounds);
    auto transportBounds = controlsBounds.removeFromLeft(120);
    transportControls.setBounds(transportBounds);

    auto recordingLengthBounds = controlsBounds.removeFromLeft(200);
    recordingLengthControls.setBounds(recordingLengthBounds);

    sliceControls.setBounds(controlsBounds);
}

void TapeVSTAudioProcessorEditor::timerCallback()
{
    // Update BPM display
    double bpm = audioProcessor.getTempoSync().getCurrentTempo();
    if (bpm > 0)
    {
        bpmLabel.setText(juce::String(bpm, 1) + " BPM", juce::dontSendNotification);
    }
    else
    {
        bpmLabel.setText("-- BPM", juce::dontSendNotification);
    }

    // Update playhead
    updatePlayheadPosition();

    // Check for new recording
    if (audioProcessor.getRecordingEngine().hasNewRecording())
    {
        onNewRecordingAvailable();
    }
}

void TapeVSTAudioProcessorEditor::updatePlayheadPosition()
{
    // When motor playback is active, the wheel drives the position
    // Position updates flow: wheel → wheelPositionChanged → PlaybackEngine & waveform
    // So we don't need to read back from PlaybackEngine

    if (!motorPlaybackActive && !tapeWheel.isScrubbing())
    {
        // When not in motor mode and not scrubbing, sync from PlaybackEngine
        // (for slice playback or other external position changes)
        float position = audioProcessor.getPlaybackEngine().getCurrentPlayheadPosition();
        tapeWheel.setPlayheadPosition(position);
        waveformDisplay.setPlayheadPosition(position);
    }
}

void TapeVSTAudioProcessorEditor::onNewRecordingAvailable()
{
    // Recalculate slices
    int sliceCount = audioProcessor.getParameterManager().getSliceCount();
    int recordingLength = audioProcessor.getRecordingEngine().getRecordingLengthInSamples();
    audioProcessor.getSliceManager().calculateSliceMarkers(recordingLength, sliceCount);

    // Update wheel slice markers and recording info for physics calculations
    auto markers = audioProcessor.getSliceManager().getSliceMarkers();
    tapeWheel.setSliceMarkers(markers, recordingLength);
    tapeWheel.setRecordingLength(recordingLength);
    tapeWheel.setSampleRate(audioProcessor.getSampleRate());

    waveformDisplay.updateWaveform();
}

// TapeWheelDisplay::Listener
void TapeVSTAudioProcessorEditor::wheelPositionChanged(float position)
{
    // Wheel position IS the playback position - they are tightly coupled
    // Update PlaybackEngine and waveform display
    audioProcessor.getPlaybackEngine().setScrubPosition(position);
    waveformDisplay.setPlayheadPosition(position);
}

void TapeVSTAudioProcessorEditor::wheelVelocityChanged(float velocity)
{
    // Update scrub velocity for audio playback
    audioProcessor.getPlaybackEngine().updateScrubVelocity(velocity);
}

void TapeVSTAudioProcessorEditor::wheelPlaybackStarted()
{
    // Start scrub playback mode
    audioProcessor.getPlaybackEngine().startScrubPlayback();
}

void TapeVSTAudioProcessorEditor::wheelPlaybackStopped()
{
    // Stop scrub playback mode (only if motor is not running)
    if (!motorPlaybackActive)
    {
        audioProcessor.getPlaybackEngine().stopScrubPlayback();
    }
}

// WaveformDisplay::Listener
void TapeVSTAudioProcessorEditor::sliceClicked(int sliceIndex)
{
    auto& sliceManager = audioProcessor.getSliceManager();
    int startSample = sliceManager.getSliceStartSample(sliceIndex);
    int endSample = sliceManager.getSliceEndSample(sliceIndex);

    audioProcessor.getPlaybackEngine().startSlicePlaybackFromRecordingBuffer(
        startSample, endSample, 1.0f, 1.0f, PlaybackDirection::Forward
    );
}

void TapeVSTAudioProcessorEditor::markerDragged(int markerIndex, int newPosition)
{
    // Marker position already updated via SliceManager
}

// SliceControls::Listener
void TapeVSTAudioProcessorEditor::sliceCountChanged(int newCount)
{
    int recordingLength = audioProcessor.getRecordingEngine().getRecordingLengthInSamples();
    audioProcessor.getSliceManager().calculateSliceMarkers(recordingLength, newCount);

    auto markers = audioProcessor.getSliceManager().getSliceMarkers();
    tapeWheel.setSliceMarkers(markers, recordingLength);
}

// TransportControls::Listener
void TapeVSTAudioProcessorEditor::recordButtonClicked(bool isRecording)
{
    if (isRecording)
    {
        audioProcessor.getRecordingEngine().setRecordingArmed(true);
    }
    else
    {
        if (audioProcessor.getRecordingEngine().getContinuousRecording())
        {
            audioProcessor.getRecordingEngine().requestStopContinuousAtEndOfQuantization();
        }
        else
        {
            audioProcessor.getRecordingEngine().stopRecordingImmediately();
        }
        audioProcessor.getRecordingEngine().setRecordingArmed(false);
    }
}

void TapeVSTAudioProcessorEditor::continuousRecordingChanged(bool continuous)
{
    // Continuous recording parameter is managed by TransportControls via APVTS
    juce::ignoreUnused(continuous);
}

bool TapeVSTAudioProcessorEditor::keyPressed(const juce::KeyPress& key)
{
    // Spacebar toggles motor playback
    if (key == juce::KeyPress::spaceKey)
    {
        toggleMotorPlayback();
        return true;
    }

    return false;
}

void TapeVSTAudioProcessorEditor::toggleMotorPlayback()
{
    setMotorPlayback(!motorPlaybackActive);
}

void TapeVSTAudioProcessorEditor::setMotorPlayback(bool enabled)
{
    // Only allow playback if there's a recording
    if (enabled && audioProcessor.getRecordingEngine().getRecordingLengthInSamples() <= 0)
        return;

    motorPlaybackActive = enabled;

    // Enable/disable motor on tape wheel
    tapeWheel.setMotorEnabled(enabled);

    // Start/stop scrub mode in PlaybackEngine
    if (enabled)
    {
        audioProcessor.getPlaybackEngine().startScrubPlayback();
    }
    else
    {
        audioProcessor.getPlaybackEngine().stopScrubPlayback();
    }
}
