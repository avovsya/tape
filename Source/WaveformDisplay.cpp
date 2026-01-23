#include "WaveformDisplay.h"
#include "RecordingEngine.h"
#include "SliceManager.h"
#include "StateManager.h"

WaveformDisplay::WaveformDisplay(RecordingEngine& re, SliceManager& sm, StateManager& stm)
    : recordingEngine(re)
    , sliceManager(sm)
    , stateManager(stm)
{
    startTimerHz(30);
}

WaveformDisplay::~WaveformDisplay()
{
    stopTimer();
}

void WaveformDisplay::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Background
    g.setColour(juce::Colour(0xff1a1a1a));
    g.fillRect(bounds);

    // Border
    g.setColour(juce::Colour(0xff3a3a3a));
    g.drawRect(bounds, 1.0f);

    auto waveformBounds = bounds.reduced(2.0f);

    drawWaveform(g, waveformBounds);
    drawRecordingProgress(g, waveformBounds);
    drawSliceMarkers(g, waveformBounds);
    drawPlayhead(g, waveformBounds);
}

void WaveformDisplay::drawWaveform(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    if (waveformPeaks.empty())
        return;

    g.setColour(juce::Colour(0xff00aaff).withAlpha(0.7f));

    float centerY = bounds.getCentreY();
    float halfHeight = bounds.getHeight() / 2.0f * 0.9f;
    float xStep = bounds.getWidth() / static_cast<float>(waveformPeaks.size());

    juce::Path waveformPath;
    bool pathStarted = false;

    for (size_t i = 0; i < waveformPeaks.size(); ++i)
    {
        float x = bounds.getX() + i * xStep;
        float peakHeight = waveformPeaks[i] * halfHeight;

        if (!pathStarted)
        {
            waveformPath.startNewSubPath(x, centerY - peakHeight);
            pathStarted = true;
        }
        else
        {
            waveformPath.lineTo(x, centerY - peakHeight);
        }
    }

    // Draw bottom half (mirrored)
    for (int i = static_cast<int>(waveformPeaks.size()) - 1; i >= 0; --i)
    {
        float x = bounds.getX() + i * xStep;
        float peakHeight = waveformPeaks[i] * halfHeight;
        waveformPath.lineTo(x, centerY + peakHeight);
    }

    waveformPath.closeSubPath();
    g.fillPath(waveformPath);
}

void WaveformDisplay::drawSliceMarkers(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    auto markers = sliceManager.getSliceMarkers();
    int recordingLength = recordingEngine.getRecordingLengthInSamples();

    if (recordingLength <= 0 || markers.empty())
        return;

    for (size_t i = 0; i < markers.size(); ++i)
    {
        float x = bounds.getX() + (static_cast<float>(markers[i]) / recordingLength) * bounds.getWidth();

        // Draw marker line
        if (i == 0 || i == markers.size() - 1)
        {
            // First and last markers (boundaries)
            g.setColour(juce::Colour(0xffff6600).withAlpha(0.5f));
        }
        else
        {
            // Interior markers
            g.setColour(juce::Colour(0xffff6600));
        }

        g.drawLine(x, bounds.getY(), x, bounds.getBottom(), 1.5f);

        // Draw marker handle
        g.fillRect(x - 3.0f, bounds.getY(), 6.0f, 8.0f);
    }
}

void WaveformDisplay::drawPlayhead(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    if (playheadPosition < 0.0f || playheadPosition > 1.0f)
        return;

    float x = bounds.getX() + playheadPosition * bounds.getWidth();

    // Playhead line
    g.setColour(juce::Colours::white);
    g.drawLine(x, bounds.getY(), x, bounds.getBottom(), 2.0f);

    // Triangle indicator at top
    juce::Path triangle;
    triangle.addTriangle(x - 5.0f, bounds.getY(), x + 5.0f, bounds.getY(), x, bounds.getY() + 8.0f);
    g.fillPath(triangle);
}

void WaveformDisplay::drawRecordingProgress(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    if (!recordingEngine.isRecording())
        return;

    int recordingPos = recordingEngine.getRecordingPosition();
    int recordingLength = recordingEngine.getRecordingLengthInSamples();

    if (recordingLength <= 0)
        return;

    float progress = static_cast<float>(recordingPos) / recordingLength;
    float x = bounds.getX() + progress * bounds.getWidth();

    // Recording progress indicator
    g.setColour(juce::Colours::red.withAlpha(0.3f));
    g.fillRect(bounds.getX(), bounds.getY(), x - bounds.getX(), bounds.getHeight());

    // Recording line
    g.setColour(juce::Colours::red);
    g.drawLine(x, bounds.getY(), x, bounds.getBottom(), 2.0f);
}

void WaveformDisplay::resized()
{
    updateWaveform();
}

void WaveformDisplay::mouseDown(const juce::MouseEvent& event)
{
    // Check if clicking near a marker
    draggingMarkerIndex = findNearestMarker(event.position.x);

    if (draggingMarkerIndex >= 0)
    {
        sliceManager.blockRecalculation(true);
    }
}

void WaveformDisplay::mouseDrag(const juce::MouseEvent& event)
{
    if (draggingMarkerIndex >= 0)
    {
        int newPosition = screenXToSamplePosition(event.position.x);
        newPosition = juce::jmax(0, juce::jmin(newPosition, recordingEngine.getRecordingLengthInSamples()));

        sliceManager.updateMarkerPosition(draggingMarkerIndex, newPosition);
        listeners.call([this, newPosition](Listener& l) { l.markerDragged(draggingMarkerIndex, newPosition); });
        repaint();
    }
}

void WaveformDisplay::mouseUp(const juce::MouseEvent& event)
{
    if (draggingMarkerIndex >= 0)
    {
        sliceManager.blockRecalculation(false);
        draggingMarkerIndex = -1;
    }
    else
    {
        // Click on slice to trigger playback
        int sliceIndex = findSliceAtPosition(event.position.x);
        if (sliceIndex >= 0)
        {
            listeners.call([sliceIndex](Listener& l) { l.sliceClicked(sliceIndex); });
        }
    }
}

void WaveformDisplay::timerCallback()
{
    // Update waveform if recording
    if (recordingEngine.isRecording() || recordingEngine.hasNewRecording())
    {
        updateWaveform();
        repaint();
    }
}

void WaveformDisplay::setPlayheadPosition(float position)
{
    playheadPosition = position;
    repaint();
}

void WaveformDisplay::updateWaveform()
{
    const auto& buffer = recordingEngine.getRecordingBuffer();
    int recordingLength = recordingEngine.getRecordingLengthInSamples();

    if (recordingLength <= 0 || buffer.getNumSamples() == 0)
    {
        waveformPeaks.clear();
        return;
    }

    // Calculate number of peaks based on display width
    int numPeaks = juce::jmax(100, getWidth());
    waveformPeaks.resize(numPeaks);

    int samplesPerPeak = recordingLength / numPeaks;
    if (samplesPerPeak < 1) samplesPerPeak = 1;

    for (int i = 0; i < numPeaks; ++i)
    {
        int startSample = i * samplesPerPeak;
        int endSample = juce::jmin(startSample + samplesPerPeak, recordingLength);

        float maxPeak = 0.0f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            const float* data = buffer.getReadPointer(ch);
            for (int s = startSample; s < endSample && s < buffer.getNumSamples(); ++s)
            {
                maxPeak = juce::jmax(maxPeak, std::abs(data[s]));
            }
        }

        waveformPeaks[i] = maxPeak;
    }

    cachedRecordingLength = recordingLength;
}

int WaveformDisplay::screenXToSamplePosition(float x) const
{
    auto bounds = getLocalBounds().toFloat().reduced(2.0f);
    float normalizedX = (x - bounds.getX()) / bounds.getWidth();
    return static_cast<int>(normalizedX * recordingEngine.getRecordingLengthInSamples());
}

float WaveformDisplay::samplePositionToScreenX(int samplePos) const
{
    auto bounds = getLocalBounds().toFloat().reduced(2.0f);
    int recordingLength = recordingEngine.getRecordingLengthInSamples();
    if (recordingLength <= 0) return bounds.getX();
    return bounds.getX() + (static_cast<float>(samplePos) / recordingLength) * bounds.getWidth();
}

int WaveformDisplay::findNearestMarker(float x) const
{
    auto markers = sliceManager.getSliceMarkers();

    for (size_t i = 1; i < markers.size() - 1; ++i) // Skip first and last
    {
        float markerX = samplePositionToScreenX(markers[i]);
        if (std::abs(x - markerX) < MARKER_DRAG_THRESHOLD)
        {
            return static_cast<int>(i);
        }
    }

    return -1;
}

int WaveformDisplay::findSliceAtPosition(float x) const
{
    auto markers = sliceManager.getSliceMarkers();
    int samplePos = screenXToSamplePosition(x);

    for (size_t i = 0; i < markers.size() - 1; ++i)
    {
        if (samplePos >= markers[i] && samplePos < markers[i + 1])
        {
            return static_cast<int>(i);
        }
    }

    return -1;
}

void WaveformDisplay::addListener(Listener* listener)
{
    listeners.add(listener);
}

void WaveformDisplay::removeListener(Listener* listener)
{
    listeners.remove(listener);
}
