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

    // Slice controls (hidden for now, may use for trimming later)
    // addAndMakeVisible(sliceControls);
    // sliceControls.addListener(this);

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

    // Controls - simplified layout without slice controls
    auto controlsBounds = LayoutManager::getControlsBounds(bounds);
    auto transportBounds = controlsBounds.removeFromLeft(160);  // Wider for Play button
    transportControls.setBounds(transportBounds);

    auto recordingLengthBounds = controlsBounds.removeFromLeft(200);
    recordingLengthControls.setBounds(recordingLengthBounds);

    // Slice controls hidden
    // sliceControls.setBounds(controlsBounds);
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

    // Update playhead position
    updatePlayheadPosition();

    // Check for new recording
    if (audioProcessor.getRecordingEngine().hasNewRecording())
    {
        onNewRecordingAvailable();
    }
}

void TapeVSTAudioProcessorEditor::updatePlayheadPosition()
{
    // Read from single source of truth
    float position = audioProcessor.getPlaybackEngine().getNormalizedPosition();

    // Update waveform display
    waveformDisplay.setPlayheadPosition(position);

    // Update wheel visual (only when not interacting)
    if (!tapeWheel.isUserInteracting() && !tapeWheel.isInMomentumPhase())
    {
        int64_t markerSample = audioProcessor.getPlaybackEngine().getMarkerSample();
        tapeWheel.setMarkerSample(markerSample);
    }

    // Also update display position for percentage
    tapeWheel.setDisplayPosition(position);
}

void TapeVSTAudioProcessorEditor::onNewRecordingAvailable()
{
    // Recalculate slices (default to 1 slice = entire buffer)
    int sliceCount = 1;  // Simplified: always 1 slice
    int recordingLength = audioProcessor.getRecordingEngine().getRecordingLengthInSamples();
    audioProcessor.getSliceManager().calculateSliceMarkers(recordingLength, sliceCount);

    // Update wheel with recording info
    auto markers = audioProcessor.getSliceManager().getSliceMarkers();
    tapeWheel.setSliceMarkers(markers, recordingLength);
    tapeWheel.setRecordingLength(recordingLength);
    tapeWheel.setSampleRate(audioProcessor.getSampleRate());

    waveformDisplay.updateWaveform();
}

// === TapeWheelDisplay::Listener (delta-based) ===

void TapeVSTAudioProcessorEditor::wheelScrubDelta(int64_t deltaSamples, float velocitySamplesPerSec)
{
    // Forward delta to PlaybackEngine (atomic operation)
    audioProcessor.getPlaybackEngine().scrubByDelta(deltaSamples);

    // Update scrub velocity for audio playback
    audioProcessor.getPlaybackEngine().updateScrubVelocity(velocitySamplesPerSec);
}

void TapeVSTAudioProcessorEditor::wheelInteractionStarted()
{
    // Pause motor advancement
    audioProcessor.getPlaybackEngine().pauseMotor();

    // Start scrub playback mode (enables audio output during scrubbing)
    audioProcessor.getPlaybackEngine().startScrubPlayback();
}

void TapeVSTAudioProcessorEditor::wheelInteractionEnded()
{
    // Resume motor if it was enabled (will take over audio playback)
    audioProcessor.getPlaybackEngine().resumeMotor();

    // Note: Don't stop scrub playback here - momentum phase still needs it
    // Scrub playback will stop when wheel stops (velocity reaches 0)
}

// === WaveformDisplay::Listener ===

void TapeVSTAudioProcessorEditor::sliceClicked(int sliceIndex)
{
    // Simplified: clicking waveform could seek to position
    // For now, keep legacy slice playback behavior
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
    juce::ignoreUnused(markerIndex, newPosition);
}

// === SliceControls::Listener ===

void TapeVSTAudioProcessorEditor::sliceCountChanged(int newCount)
{
    int recordingLength = audioProcessor.getRecordingEngine().getRecordingLengthInSamples();
    audioProcessor.getSliceManager().calculateSliceMarkers(recordingLength, newCount);

    auto markers = audioProcessor.getSliceManager().getSliceMarkers();
    tapeWheel.setSliceMarkers(markers, recordingLength);
}

// === TransportControls::Listener ===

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

void TapeVSTAudioProcessorEditor::playButtonClicked(bool isPlaying)
{
    setMotorPlayback(isPlaying);
}

// === Keyboard Handling ===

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
    bool currentState = audioProcessor.getPlaybackEngine().isMotorEnabled();
    setMotorPlayback(!currentState);
}

void TapeVSTAudioProcessorEditor::setMotorPlayback(bool enabled)
{
    // Only allow playback if there's a recording
    if (enabled && audioProcessor.getRecordingEngine().getRecordingLengthInSamples() <= 0)
        return;

    // Update PlaybackEngine
    audioProcessor.getPlaybackEngine().setMotorEnabled(enabled);

    // Update wheel visual motor state
    tapeWheel.setMotorEnabled(enabled);

    // Update transport button state
    transportControls.setPlayButtonState(enabled);
}
