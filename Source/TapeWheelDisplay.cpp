#include "TapeWheelDisplay.h"

TapeWheelDisplay::TapeWheelDisplay()
{
    setOpaque(false);
}

TapeWheelDisplay::~TapeWheelDisplay()
{
    stopTimer();
}

float TapeWheelDisplay::angularVelocityToSamplesPerSecond() const
{
    // Convert angular velocity (rad/s) to audio samples per second
    // Formula: samples/rotation = SECONDS_PER_ROTATION * sampleRate
    //          samples/second = angular_velocity * samples/rotation / (2 * PI)
    float samplesPerRotation = SECONDS_PER_ROTATION * static_cast<float>(currentSampleRate);
    return angularVelocity * samplesPerRotation / juce::MathConstants<float>::twoPi;
}

void TapeWheelDisplay::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(4.0f);
    auto center = bounds.getCentre();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f - 10.0f;

    auto wheelBounds = juce::Rectangle<float>(
        center.x - radius, center.y - radius,
        radius * 2.0f, radius * 2.0f
    );

    drawWheel(g, wheelBounds);
    drawSliceIndicators(g, wheelBounds);
    drawPositionMarker(g, wheelBounds);
    drawSpeedDisplay(g, bounds);
}

void TapeWheelDisplay::drawWheel(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    auto center = bounds.getCentre();
    float radius = bounds.getWidth() / 2.0f;

    // Outer ring
    g.setColour(juce::Colour(0xff2a2a2a));
    g.fillEllipse(bounds);

    // Inner circle
    g.setColour(juce::Colour(0xff1a1a1a));
    g.fillEllipse(bounds.reduced(radius * 0.2f));

    // Wheel texture lines (rotating with wheel angle)
    g.setColour(juce::Colour(0xff3a3a3a));
    int numLines = 12;
    for (int i = 0; i < numLines; ++i)
    {
        float angle = wheelAngle + (i * juce::MathConstants<float>::twoPi / numLines);
        float innerRadius = radius * 0.25f;
        float outerRadius = radius * 0.85f;

        juce::Point<float> start(
            center.x + std::cos(angle) * innerRadius,
            center.y + std::sin(angle) * innerRadius
        );
        juce::Point<float> end(
            center.x + std::cos(angle) * outerRadius,
            center.y + std::sin(angle) * outerRadius
        );

        g.drawLine(start.x, start.y, end.x, end.y, 2.0f);
    }

    // Center dot
    g.setColour(juce::Colour(0xff4a4a4a));
    g.fillEllipse(center.x - 8.0f, center.y - 8.0f, 16.0f, 16.0f);
}

void TapeWheelDisplay::drawPositionMarker(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    auto center = bounds.getCentre();
    float radius = bounds.getWidth() / 2.0f;

    // Position marker follows wheel rotation, not buffer position
    // This gives consistent visual feedback: 1 rotation = 1.8s of audio
    float markerAngle = -juce::MathConstants<float>::halfPi + wheelAngle;
    float markerRadius = radius * 0.9f;

    juce::Point<float> markerPos(
        center.x + std::cos(markerAngle) * markerRadius,
        center.y + std::sin(markerAngle) * markerRadius
    );

    // Glowing marker
    g.setColour(juce::Colour(0xff00aaff).withAlpha(0.3f));
    g.fillEllipse(markerPos.x - 12.0f, markerPos.y - 12.0f, 24.0f, 24.0f);

    g.setColour(juce::Colour(0xff00aaff));
    g.fillEllipse(markerPos.x - 6.0f, markerPos.y - 6.0f, 12.0f, 12.0f);
}

void TapeWheelDisplay::drawSliceIndicators(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    if (normalizedSlicePositions.empty())
        return;

    auto center = bounds.getCentre();
    float radius = bounds.getWidth() / 2.0f;

    g.setColour(juce::Colour(0xffff6600).withAlpha(0.6f));

    for (float pos : normalizedSlicePositions)
    {
        float angle = -juce::MathConstants<float>::halfPi + (pos * juce::MathConstants<float>::twoPi);
        float innerRadius = radius * 0.88f;
        float outerRadius = radius * 0.98f;

        juce::Point<float> start(
            center.x + std::cos(angle) * innerRadius,
            center.y + std::sin(angle) * innerRadius
        );
        juce::Point<float> end(
            center.x + std::cos(angle) * outerRadius,
            center.y + std::sin(angle) * outerRadius
        );

        g.drawLine(start.x, start.y, end.x, end.y, 2.0f);
    }
}

void TapeWheelDisplay::drawSpeedDisplay(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    // Display current position percentage in center
    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(14.0f));

    juce::String posText = juce::String(static_cast<int>(playheadPosition * 100)) + "%";
    g.drawText(posText, bounds, juce::Justification::centred);

    // Show scrub indicator and speed when scrubbing
    if (isDragging || isInMomentum)
    {
        // Calculate playback speed as a multiple of normal speed
        // Normal speed = sampleRate samples/second
        float samplesPerSec = std::abs(angularVelocityToSamplesPerSecond());
        float speedMultiple = samplesPerSec / static_cast<float>(currentSampleRate);

        juce::String speedText;

        if (angularVelocity > MIN_ANGULAR_VELOCITY)
            speedText = ">> " + juce::String(speedMultiple, 1) + "x";
        else if (angularVelocity < -MIN_ANGULAR_VELOCITY)
            speedText = "<< " + juce::String(speedMultiple, 1) + "x";
        else
            speedText = "PAUSED";

        g.setColour(juce::Colour(0xff00aaff));
        g.setFont(juce::FontOptions(10.0f));

        auto labelBounds = bounds;
        labelBounds = labelBounds.removeFromBottom(40.0f).removeFromTop(20.0f);
        g.drawText(speedText, labelBounds, juce::Justification::centred);

        // "SCRUB" label
        g.setColour(juce::Colour(0xff00aaff).withAlpha(0.7f));
        auto scrubLabelBounds = bounds.removeFromBottom(20.0f);
        g.drawText("SCRUB", scrubLabelBounds, juce::Justification::centred);
    }
}

void TapeWheelDisplay::resized()
{
}

void TapeWheelDisplay::mouseDown(const juce::MouseEvent& event)
{
    isDragging = true;
    isInMomentum = false;
    lastDragPosition = event.position;
    lastAngle = getAngleFromPosition(event.position, getLocalBounds().toFloat().getCentre());
    lastDragTime = juce::Time::currentTimeMillis();
    angularVelocity = 0.0f;

    stopTimer();

    // Start the timer for continuous velocity updates during scrub
    startTimerHz(static_cast<int>(TIMER_HZ));

    listeners.call([](Listener& l) { l.scrubStarted(); });
    notifyVelocityChange();
}

void TapeWheelDisplay::mouseDrag(const juce::MouseEvent& event)
{
    if (!isDragging)
        return;

    auto center = getLocalBounds().toFloat().getCentre();
    float currentAngle = getAngleFromPosition(event.position, center);

    juce::int64 currentTime = juce::Time::currentTimeMillis();
    float timeDelta = static_cast<float>(currentTime - lastDragTime) / 1000.0f;
    if (timeDelta < 0.001f) timeDelta = 0.001f;  // Prevent division by zero

    float angleDelta = currentAngle - lastAngle;

    // Handle wrap-around
    if (angleDelta > juce::MathConstants<float>::pi)
        angleDelta -= juce::MathConstants<float>::twoPi;
    else if (angleDelta < -juce::MathConstants<float>::pi)
        angleDelta += juce::MathConstants<float>::twoPi;

    // Update wheel visual angle
    wheelAngle += angleDelta;

    // Calculate angular velocity (radians per second)
    // Positive = clockwise = forward, Negative = counter-clockwise = backward
    angularVelocity = angleDelta / timeDelta;

    // Clamp angular velocity to reasonable range (about +/- 4 rotations per second)
    angularVelocity = juce::jlimit(-25.0f, 25.0f, angularVelocity);

    // NOTE: We do NOT calculate position here. PlaybackEngine owns the position.
    // The wheel only reports velocity, and PlaybackEngine reports position back.

    lastAngle = currentAngle;
    lastDragPosition = event.position;
    lastDragTime = currentTime;

    notifyVelocityChange();
    repaint();
}

void TapeWheelDisplay::mouseUp(const juce::MouseEvent&)
{
    isDragging = false;

    // Start momentum if there's significant angular velocity
    if (std::abs(angularVelocity) > MIN_ANGULAR_VELOCITY * 10)
    {
        isInMomentum = true;
        // Timer already running from mouseDown
    }
    else
    {
        // No momentum, stop scrubbing
        isInMomentum = false;
        angularVelocity = 0.0f;
        stopTimer();
        notifyVelocityChange();
        listeners.call([](Listener& l) { l.scrubEnded(); });
    }

    repaint();
}

void TapeWheelDisplay::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    // Mouse wheel provides fine scrub control via velocity impulse
    float rotationFraction = wheel.deltaY * 0.1f;  // Small increments

    // Update wheel visual angle
    wheelAngle += rotationFraction * juce::MathConstants<float>::twoPi;

    // Provide a velocity impulse for audio scrubbing
    // Convert rotation to angular velocity (rad/s) - assume wheel scroll takes ~0.1s
    angularVelocity = rotationFraction * juce::MathConstants<float>::twoPi * 10.0f;

    // Start scrub if not already
    if (!isDragging && !isInMomentum)
    {
        listeners.call([](Listener& l) { l.scrubStarted(); });
    }

    notifyVelocityChange();
    repaint();

    // Quick decay for mouse wheel - stop scrub after brief moment
    angularVelocity = 0.0f;
    notifyVelocityChange();
    listeners.call([](Listener& l) { l.scrubEnded(); });
}

void TapeWheelDisplay::timerCallback()
{
    if (isDragging)
    {
        // During drag, just notify velocity (already calculated in mouseDrag)
        return;
    }

    if (isInMomentum)
    {
        float deltaTime = 1.0f / TIMER_HZ;

        // Check if velocity is below threshold
        if (std::abs(angularVelocity) < MIN_ANGULAR_VELOCITY)
        {
            angularVelocity = 0.0f;
            isInMomentum = false;
            stopTimer();
            notifyVelocityChange();
            listeners.call([](Listener& l) { l.scrubEnded(); });
            repaint();
            return;
        }

        // Apply physics: friction and drag
        // friction = constant decay factor
        // drag = velocity-dependent resistance
        angularVelocity *= DEFAULT_WHEEL_FRICTION;
        angularVelocity -= angularVelocity * DEFAULT_WHEEL_DRAG;

        // Update wheel visual angle based on velocity
        float angleDelta = angularVelocity * deltaTime;
        wheelAngle += angleDelta;

        // NOTE: We do NOT calculate position here. PlaybackEngine owns the position.
        // The wheel only reports velocity, and PlaybackEngine reports position back.

        notifyVelocityChange();
        repaint();
    }
}

void TapeWheelDisplay::updateFromAngularVelocity(float deltaTime)
{
    // This helper could be used for updating position from velocity
    // Currently the logic is inline in timerCallback
}

void TapeWheelDisplay::setPlayheadPosition(float position)
{
    position = juce::jlimit(0.0f, 1.0f, position);

    // When NOT scrubbing, update wheel rotation based on audio time elapsed
    // This maintains the 1.8s per rotation standard during normal playback
    if (!isDragging && !isInMomentum && recordingLengthSamples > 0)
    {
        float positionDelta = position - lastPlayheadPosition;

        // Handle wrap-around (looping)
        if (positionDelta > 0.5f)
            positionDelta -= 1.0f;
        else if (positionDelta < -0.5f)
            positionDelta += 1.0f;

        // Convert position delta to audio time
        float recordingDuration = static_cast<float>(recordingLengthSamples) / static_cast<float>(currentSampleRate);
        float audioTimeDelta = positionDelta * recordingDuration;

        // Convert audio time to wheel rotation (1 rotation = 1.8s)
        float rotationDelta = (audioTimeDelta / SECONDS_PER_ROTATION) * juce::MathConstants<float>::twoPi;
        wheelAngle += rotationDelta;
    }

    lastPlayheadPosition = position;
    playheadPosition = position;
    repaint();
}

float TapeWheelDisplay::getPlayheadPosition() const
{
    return playheadPosition;
}

void TapeWheelDisplay::setSliceMarkers(const std::vector<int>& markers, int totalLength)
{
    normalizedSlicePositions.clear();

    if (totalLength > 0)
    {
        for (int marker : markers)
        {
            normalizedSlicePositions.push_back(static_cast<float>(marker) / totalLength);
        }
    }

    repaint();
}

float TapeWheelDisplay::getAngleFromPosition(juce::Point<float> pos, juce::Point<float> center)
{
    return std::atan2(pos.y - center.y, pos.x - center.x);
}

void TapeWheelDisplay::notifyVelocityChange()
{
    // Convert angular velocity to samples per second for audio playback
    float samplesPerSecond = angularVelocityToSamplesPerSecond();
    listeners.call([samplesPerSecond](Listener& l) { l.scrubVelocityChanged(samplesPerSecond); });
}

void TapeWheelDisplay::addListener(Listener* listener)
{
    listeners.add(listener);
}

void TapeWheelDisplay::removeListener(Listener* listener)
{
    listeners.remove(listener);
}
