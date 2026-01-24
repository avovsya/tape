#include "TapeWheelDisplay.h"

TapeWheelDisplay::TapeWheelDisplay()
{
    setOpaque(false);
}

TapeWheelDisplay::~TapeWheelDisplay()
{
    stopTimer();
}

// === CONVERSION HELPERS ===

int64_t TapeWheelDisplay::angleToSamples(float angleRadians) const
{
    // 2π radians = 1 rotation = 1.8s of audio = 1.8 × sampleRate samples
    float rotations = angleRadians / juce::MathConstants<float>::twoPi;
    return static_cast<int64_t>(rotations * SECONDS_PER_ROTATION * currentSampleRate);
}

float TapeWheelDisplay::samplesToAngle(int64_t samples) const
{
    // Inverse of angleToSamples
    float samplesPerRotation = SECONDS_PER_ROTATION * static_cast<float>(currentSampleRate);
    if (samplesPerRotation <= 0.0f)
        return 0.0f;

    float rotations = static_cast<float>(samples) / samplesPerRotation;
    return rotations * juce::MathConstants<float>::twoPi;
}

void TapeWheelDisplay::notifyScrubDelta(int64_t deltaSamples, float velocitySamplesPerSec)
{
    listeners.call([deltaSamples, velocitySamplesPerSec](Listener& l) {
        l.wheelScrubDelta(deltaSamples, velocitySamplesPerSec);
    });
}

float TapeWheelDisplay::angularVelocityToSampleVelocity(float angularVel) const
{
    // Angular velocity (rad/s) → sample velocity (samples/s)
    // 2π radians = 1 rotation = 1.8s × sampleRate samples
    float samplesPerRadian = (SECONDS_PER_ROTATION * static_cast<float>(currentSampleRate)) /
                              juce::MathConstants<float>::twoPi;
    return angularVel * samplesPerRadian;
}

// === VISUAL SYNC ===

void TapeWheelDisplay::setMarkerSample(int64_t samplePosition)
{
    // Only update visual when not interacting
    if (isDragging || isInMomentum)
        return;

    wheelAngle = samplesToAngle(samplePosition);

    // Update display position
    if (recordingLengthSamples > 0)
    {
        int64_t wrappedSample = samplePosition % recordingLengthSamples;
        if (wrappedSample < 0)
            wrappedSample += recordingLengthSamples;
        displayPosition = static_cast<float>(wrappedSample) / static_cast<float>(recordingLengthSamples);
    }

    repaint();
}

void TapeWheelDisplay::setDisplayPosition(float normalizedPosition)
{
    displayPosition = juce::jlimit(0.0f, 1.0f, normalizedPosition);
    repaint();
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

// === DRAWING ===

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

    // Position marker follows wheel rotation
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

    juce::String posText = juce::String(static_cast<int>(displayPosition * 100)) + "%";
    g.drawText(posText, bounds, juce::Justification::centred);

    // Show status
    if (motorEnabled || isDragging || isInMomentum)
    {
        float samplesPerSec = std::abs(angleToSamples(angularVelocity));
        float speedMultiple = samplesPerSec / static_cast<float>(currentSampleRate);

        juce::String speedText;
        juce::String modeText;

        if (isDragging)
        {
            if (std::abs(angularVelocity) < MIN_ANGULAR_VELOCITY)
                speedText = "PAUSED";
            else if (angularVelocity > 0)
                speedText = ">> " + juce::String(speedMultiple, 1) + "x";
            else
                speedText = "<< " + juce::String(speedMultiple, 1) + "x";
            modeText = "SCRUB";
        }
        else if (motorEnabled)
        {
            modeText = isInMomentum ? "RESUMING" : "PLAY";
            speedText = juce::String(speedMultiple, 1) + "x";
        }
        else
        {
            if (angularVelocity > MIN_ANGULAR_VELOCITY)
                speedText = ">> " + juce::String(speedMultiple, 1) + "x";
            else if (angularVelocity < -MIN_ANGULAR_VELOCITY)
                speedText = "<< " + juce::String(speedMultiple, 1) + "x";
            else
                speedText = "STOPPED";
            modeText = "SCRUB";
        }

        g.setColour(motorEnabled ? juce::Colour(0xff00ff88) : juce::Colour(0xff00aaff));
        g.setFont(juce::FontOptions(10.0f));

        auto labelBounds = bounds;
        labelBounds = labelBounds.removeFromBottom(40.0f).removeFromTop(20.0f);
        g.drawText(speedText, labelBounds, juce::Justification::centred);

        g.setColour((motorEnabled ? juce::Colour(0xff00ff88) : juce::Colour(0xff00aaff)).withAlpha(0.7f));
        auto modeLabelBounds = bounds.removeFromBottom(20.0f);
        g.drawText(modeText, modeLabelBounds, juce::Justification::centred);
    }
}

void TapeWheelDisplay::resized()
{
}

// === MOUSE INTERACTION ===

void TapeWheelDisplay::mouseDown(const juce::MouseEvent& event)
{
    isDragging = true;
    isInMomentum = false;

    // Touch immediately stops the wheel
    angularVelocity = 0.0f;

    lastDragPosition = event.position;
    lastAngle = getAngleFromPosition(event.position, getLocalBounds().toFloat().getCentre());
    lastDragTime = juce::Time::currentTimeMillis();

    // Start timer for physics
    if (!isTimerRunning())
        startTimerHz(static_cast<int>(TIMER_HZ));

    // Notify that interaction started (pauses motor in PlaybackEngine)
    listeners.call([](Listener& l) { l.wheelInteractionStarted(); });

    repaint();
}

void TapeWheelDisplay::mouseDrag(const juce::MouseEvent& event)
{
    if (!isDragging)
        return;

    auto center = getLocalBounds().toFloat().getCentre();
    float currentAngle = getAngleFromPosition(event.position, center);

    juce::int64 currentTime = juce::Time::currentTimeMillis();
    float timeDelta = static_cast<float>(currentTime - lastDragTime) / 1000.0f;
    if (timeDelta < 0.001f)
        timeDelta = 0.001f;

    float angleDelta = currentAngle - lastAngle;

    // Handle wrap-around
    if (angleDelta > juce::MathConstants<float>::pi)
        angleDelta -= juce::MathConstants<float>::twoPi;
    else if (angleDelta < -juce::MathConstants<float>::pi)
        angleDelta += juce::MathConstants<float>::twoPi;

    // Update wheel visual angle for immediate feedback
    wheelAngle += angleDelta;

    // Calculate angular velocity (radians per second)
    angularVelocity = angleDelta / timeDelta;
    angularVelocity = juce::jlimit(-25.0f, 25.0f, angularVelocity);

    // Convert angle delta to sample delta and notify with velocity
    int64_t deltaSamples = angleToSamples(angleDelta);
    float velocitySamplesPerSec = angularVelocityToSampleVelocity(angularVelocity);
    notifyScrubDelta(deltaSamples, velocitySamplesPerSec);

    // Update display position
    if (recordingLengthSamples > 0)
    {
        int64_t currentSamples = angleToSamples(wheelAngle);
        int64_t wrappedSamples = currentSamples % recordingLengthSamples;
        if (wrappedSamples < 0)
            wrappedSamples += recordingLengthSamples;
        displayPosition = static_cast<float>(wrappedSamples) / static_cast<float>(recordingLengthSamples);
    }

    lastAngle = currentAngle;
    lastDragPosition = event.position;
    lastDragTime = currentTime;

    repaint();
}

void TapeWheelDisplay::mouseUp(const juce::MouseEvent&)
{
    isDragging = false;

    // Start momentum if there's significant velocity
    if (std::abs(angularVelocity) > MIN_ANGULAR_VELOCITY * 10)
    {
        isInMomentum = true;
    }
    else
    {
        angularVelocity = 0.0f;
        isInMomentum = false;
    }

    // Notify that interaction ended (resumes motor if enabled)
    listeners.call([](Listener& l) { l.wheelInteractionEnded(); });

    repaint();
}

void TapeWheelDisplay::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    // Mouse wheel provides fine scrub control
    float rotationFraction = wheel.deltaY * 0.1f;
    float angleDelta = rotationFraction * juce::MathConstants<float>::twoPi;

    wheelAngle += angleDelta;

    // Estimate velocity based on wheel movement (assume ~30fps input rate)
    float estimatedAngularVelocity = angleDelta * 30.0f;

    // Convert to samples and notify with velocity
    int64_t deltaSamples = angleToSamples(angleDelta);
    float velocitySamplesPerSec = angularVelocityToSampleVelocity(estimatedAngularVelocity);
    notifyScrubDelta(deltaSamples, velocitySamplesPerSec);

    // Update display position
    if (recordingLengthSamples > 0)
    {
        int64_t currentSamples = angleToSamples(wheelAngle);
        int64_t wrappedSamples = currentSamples % recordingLengthSamples;
        if (wrappedSamples < 0)
            wrappedSamples += recordingLengthSamples;
        displayPosition = static_cast<float>(wrappedSamples) / static_cast<float>(recordingLengthSamples);
    }

    repaint();
}

// === PHYSICS TIMER ===

void TapeWheelDisplay::timerCallback()
{
    float deltaTime = 1.0f / TIMER_HZ;

    if (isDragging)
    {
        // Drag handles its own updates
        return;
    }

    if (motorEnabled)
    {
        // Motor is running
        if (isInMomentum)
        {
            // User just released - blend velocity toward motor target
            float velocityDiff = motorTargetVelocity - angularVelocity;

            // Check if going opposite to motor
            bool isOpposing = (motorTargetVelocity > 0 && angularVelocity < 0) ||
                              (motorTargetVelocity < 0 && angularVelocity > 0);

            if (std::abs(velocityDiff) < MIN_ANGULAR_VELOCITY)
            {
                // Close enough to target
                angularVelocity = motorTargetVelocity;
                isInMomentum = false;
            }
            else if (isOpposing)
            {
                // Going AGAINST motor - strong brake
                float brakeForce = MOTOR_OPPOSING_BRAKE;
                float acceleration = (velocityDiff > 0) ? brakeForce : -brakeForce;
                angularVelocity += acceleration * deltaTime;
                angularVelocity *= MOTOR_FRICTION_BOOST;

                // Check if crossed zero
                if ((motorTargetVelocity > 0 && angularVelocity >= 0) ||
                    (motorTargetVelocity < 0 && angularVelocity <= 0))
                {
                    if (std::abs(angularVelocity) > std::abs(motorTargetVelocity))
                        angularVelocity = motorTargetVelocity;
                }
            }
            else
            {
                // Same direction - normal acceleration
                float acceleration = (velocityDiff > 0) ? MOTOR_ACCELERATION : -MOTOR_ACCELERATION;
                angularVelocity += acceleration * deltaTime;

                // Don't overshoot
                if ((velocityDiff > 0 && angularVelocity > motorTargetVelocity) ||
                    (velocityDiff < 0 && angularVelocity < motorTargetVelocity))
                {
                    angularVelocity = motorTargetVelocity;
                    isInMomentum = false;
                }
            }
        }
        else
        {
            // Motor at target speed
            angularVelocity = motorTargetVelocity;
        }

        // Update wheel visual ONLY (PlaybackEngine handles marker advancement)
        float angleDelta = angularVelocity * deltaTime;
        wheelAngle += angleDelta;

        // NOTE: Do NOT call notifyScrubDelta() here - PlaybackEngine advances marker
        // when motor is running. Calling it here would cause double-speed playback.

        // Update display position (will be synced from PlaybackEngine via setMarkerSample)
        repaint();
    }
    else if (isInMomentum)
    {
        // Motor off, momentum decaying - scrub playback with friction
        if (std::abs(angularVelocity) < MIN_ANGULAR_VELOCITY)
        {
            angularVelocity = 0.0f;
            isInMomentum = false;
            // Notify with zero velocity to stop scrub audio
            notifyScrubDelta(0, 0.0f);
            stopTimer();
            repaint();
            return;
        }

        // Apply friction
        angularVelocity *= DEFAULT_WHEEL_FRICTION;
        angularVelocity -= angularVelocity * DEFAULT_WHEEL_DRAG;

        // Update wheel visual and notify with velocity for scrub audio
        float angleDelta = angularVelocity * deltaTime;
        wheelAngle += angleDelta;

        int64_t deltaSamples = angleToSamples(angleDelta);
        float velocitySamplesPerSec = angularVelocityToSampleVelocity(angularVelocity);
        notifyScrubDelta(deltaSamples, velocitySamplesPerSec);

        // Update display position
        if (recordingLengthSamples > 0)
        {
            int64_t currentSamples = angleToSamples(wheelAngle);
            int64_t wrappedSamples = currentSamples % recordingLengthSamples;
            if (wrappedSamples < 0)
                wrappedSamples += recordingLengthSamples;
            displayPosition = static_cast<float>(wrappedSamples) / static_cast<float>(recordingLengthSamples);
        }

        repaint();
    }
    else
    {
        // Nothing happening
        stopTimer();
    }
}

// === MOTOR CONTROL ===

void TapeWheelDisplay::setMotorEnabled(bool enabled)
{
    if (motorEnabled == enabled)
        return;

    motorEnabled = enabled;

    if (motorEnabled)
    {
        // Calculate target velocity: 1 rotation per SECONDS_PER_ROTATION
        motorTargetVelocity = (juce::MathConstants<float>::twoPi / SECONDS_PER_ROTATION) * motorSpeed;

        if (!isTimerRunning())
            startTimerHz(static_cast<int>(TIMER_HZ));
    }
    else
    {
        motorTargetVelocity = 0.0f;

        if (!isDragging && !isInMomentum)
        {
            angularVelocity = 0.0f;
            stopTimer();
        }
    }

    repaint();
}

void TapeWheelDisplay::setMotorSpeed(float speedMultiplier)
{
    motorSpeed = juce::jlimit(0.0f, 4.0f, speedMultiplier);

    if (motorEnabled)
    {
        motorTargetVelocity = (juce::MathConstants<float>::twoPi / SECONDS_PER_ROTATION) * motorSpeed;
    }
}

// === HELPERS ===

float TapeWheelDisplay::getAngleFromPosition(juce::Point<float> pos, juce::Point<float> center)
{
    return std::atan2(pos.y - center.y, pos.x - center.x);
}

void TapeWheelDisplay::addListener(Listener* listener)
{
    listeners.add(listener);
}

void TapeWheelDisplay::removeListener(Listener* listener)
{
    listeners.remove(listener);
}
