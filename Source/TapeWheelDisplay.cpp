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

float TapeWheelDisplay::wheelAngleToNormalizedPosition() const
{
    if (recordingLengthSamples <= 0)
        return 0.0f;

    // Convert wheel angle to audio samples
    // wheelAngle (radians) / 2π = rotations
    // rotations × SECONDS_PER_ROTATION × sampleRate = audio samples
    float rotations = wheelAngle / juce::MathConstants<float>::twoPi;
    float audioSamples = rotations * SECONDS_PER_ROTATION * static_cast<float>(currentSampleRate);

    // Wrap to buffer length and normalize
    float wrappedSamples = std::fmod(audioSamples, static_cast<float>(recordingLengthSamples));
    if (wrappedSamples < 0.0f)
        wrappedSamples += static_cast<float>(recordingLengthSamples);

    return wrappedSamples / static_cast<float>(recordingLengthSamples);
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

    // Show status based on motor and interaction state
    if (motorEnabled || isDragging || isInMomentum)
    {
        // Calculate playback speed as a multiple of normal speed
        float samplesPerSec = std::abs(angularVelocityToSamplesPerSecond());
        float speedMultiple = samplesPerSec / static_cast<float>(currentSampleRate);

        juce::String speedText;
        juce::String modeText;

        if (isDragging)
        {
            // User is interacting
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
            // Motor running
            if (isInMomentum)
                modeText = "RESUMING";  // Transitioning back to motor speed
            else
                modeText = "PLAY";

            speedText = juce::String(speedMultiple, 1) + "x";
        }
        else
        {
            // Momentum decay (motor off)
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

        // Mode label
        g.setColour((motorEnabled ? juce::Colour(0xff00ff88) : juce::Colour(0xff00aaff)).withAlpha(0.7f));
        auto modeLabelBounds = bounds.removeFromBottom(20.0f);
        g.drawText(modeText, modeLabelBounds, juce::Justification::centred);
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

    // Touch immediately pauses the wheel (velocity = 0)
    // This simulates putting your finger on a spinning platter
    angularVelocity = 0.0f;

    // Timer should keep running if motor is enabled
    if (!motorEnabled)
    {
        stopTimer();
        startTimerHz(static_cast<int>(TIMER_HZ));
        listeners.call([](Listener& l) { l.wheelPlaybackStarted(); });
    }

    notifyVelocityChange();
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
    notifyPositionChange();  // Wheel position drives playback position
    repaint();
}

void TapeWheelDisplay::mouseUp(const juce::MouseEvent&)
{
    isDragging = false;

    if (motorEnabled)
    {
        // Motor is running - trigger smooth transition back to motor speed
        // isInMomentum means "transitioning" in motor mode
        isInMomentum = true;
        // Timer already running, timerCallback will handle acceleration to target
    }
    else
    {
        // Motor off - original scrub behavior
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
            listeners.call([](Listener& l) { l.wheelPlaybackStopped(); });
        }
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
        listeners.call([](Listener& l) { l.wheelPlaybackStarted(); });
    }

    notifyVelocityChange();
    repaint();

    // Quick decay for mouse wheel - stop scrub after brief moment
    angularVelocity = 0.0f;
    notifyVelocityChange();
    listeners.call([](Listener& l) { l.wheelPlaybackStopped(); });
}

void TapeWheelDisplay::timerCallback()
{
    float deltaTime = 1.0f / TIMER_HZ;

    if (isDragging)
    {
        // During drag, velocity is calculated in mouseDrag
        // Just ensure we're reporting it
        return;
    }

    if (motorEnabled)
    {
        // Motor is running (playback mode)
        if (isInMomentum)
        {
            // User just released - blend from current velocity back to motor target
            // Physics: motor force + friction combine, direction-aware

            float velocityDiff = motorTargetVelocity - angularVelocity;

            // Check if current velocity opposes motor direction
            // Opposing means: motor wants forward (+) but we're going backward (-), or vice versa
            bool isOpposingMotor = (motorTargetVelocity > 0 && angularVelocity < 0) ||
                                   (motorTargetVelocity < 0 && angularVelocity > 0);

            // Also consider "overshooting" - going faster than motor in same direction
            bool isOvershooting = (motorTargetVelocity > 0 && angularVelocity > motorTargetVelocity) ||
                                  (motorTargetVelocity < 0 && angularVelocity < motorTargetVelocity);

            if (std::abs(velocityDiff) < MIN_ANGULAR_VELOCITY)
            {
                // Close enough to target, snap to it
                angularVelocity = motorTargetVelocity;
                isInMomentum = false;
            }
            else if (isOpposingMotor)
            {
                // Going AGAINST motor direction - motor + friction both fight the motion
                // This should feel like the motor is actively braking

                // Apply strong motor brake force
                float brakeForce = MOTOR_OPPOSING_BRAKE;
                float acceleration = (velocityDiff > 0) ? brakeForce : -brakeForce;
                angularVelocity += acceleration * deltaTime;

                // Also apply boosted friction (motor resistance)
                angularVelocity *= MOTOR_FRICTION_BOOST;

                // Check if we've crossed zero (stopped opposing)
                if ((motorTargetVelocity > 0 && angularVelocity >= 0) ||
                    (motorTargetVelocity < 0 && angularVelocity <= 0))
                {
                    // Crossed zero - now accelerating toward target
                    // Don't overshoot into opposing again
                    if (std::abs(angularVelocity) > std::abs(motorTargetVelocity))
                        angularVelocity = motorTargetVelocity;
                }
            }
            else if (isOvershooting)
            {
                // Going faster than motor wants - friction + motor pull back
                // Less aggressive than opposing, but still decelerates

                // Apply normal motor force (pulling back toward target)
                float acceleration = (velocityDiff > 0) ? MOTOR_ACCELERATION : -MOTOR_ACCELERATION;
                angularVelocity += acceleration * deltaTime;

                // Apply normal friction
                angularVelocity *= DEFAULT_WHEEL_FRICTION;

                // Don't undershoot
                if ((motorTargetVelocity > 0 && angularVelocity < motorTargetVelocity) ||
                    (motorTargetVelocity < 0 && angularVelocity > motorTargetVelocity))
                {
                    angularVelocity = motorTargetVelocity;
                    isInMomentum = false;
                }
            }
            else
            {
                // Going same direction but slower than motor - motor accelerates us
                // This is the "helping hand" case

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

        // Update wheel visual angle based on velocity
        float angleDelta = angularVelocity * deltaTime;
        wheelAngle += angleDelta;

        notifyVelocityChange();
        notifyPositionChange();  // Wheel position drives playback position
        repaint();
    }
    else if (isInMomentum)
    {
        // Motor off, but user momentum is decaying (original scrub behavior)

        // Check if velocity is below threshold
        if (std::abs(angularVelocity) < MIN_ANGULAR_VELOCITY)
        {
            angularVelocity = 0.0f;
            isInMomentum = false;
            stopTimer();
            notifyVelocityChange();
            listeners.call([](Listener& l) { l.wheelPlaybackStopped(); });
            repaint();
            return;
        }

        // Apply physics: friction and drag
        angularVelocity *= DEFAULT_WHEEL_FRICTION;
        angularVelocity -= angularVelocity * DEFAULT_WHEEL_DRAG;

        // Update wheel visual angle based on velocity
        float angleDelta = angularVelocity * deltaTime;
        wheelAngle += angleDelta;

        notifyVelocityChange();
        notifyPositionChange();  // Wheel position drives playback position
        repaint();
    }
    else
    {
        // Nothing happening, stop timer
        stopTimer();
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

    // When motor is enabled, wheel angle is driven by timerCallback
    // We only update playheadPosition for display purposes (percentage text)
    if (motorEnabled)
    {
        // Don't update wheelAngle - it's driven by motor velocity
        lastPlayheadPosition = position;
        playheadPosition = position;
        repaint();
        return;
    }

    // When NOT motor-driven and NOT scrubbing, update wheel rotation based on audio time elapsed
    // This maintains the 1.8s per rotation standard during external playback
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
    listeners.call([samplesPerSecond](Listener& l) { l.wheelVelocityChanged(samplesPerSecond); });
}

void TapeWheelDisplay::notifyPositionChange()
{
    // Notify listeners of the current wheel position in the buffer
    float position = wheelAngleToNormalizedPosition();
    playheadPosition = position;  // Update for display
    listeners.call([position](Listener& l) { l.wheelPositionChanged(position); });
}

void TapeWheelDisplay::addListener(Listener* listener)
{
    listeners.add(listener);
}

void TapeWheelDisplay::removeListener(Listener* listener)
{
    listeners.remove(listener);
}

void TapeWheelDisplay::setMotorEnabled(bool enabled)
{
    if (motorEnabled == enabled)
        return;

    motorEnabled = enabled;

    if (motorEnabled)
    {
        // Calculate target velocity: 1 rotation per SECONDS_PER_ROTATION
        // At normal speed (1.0x), angular velocity = 2π / SECONDS_PER_ROTATION rad/s
        motorTargetVelocity = (juce::MathConstants<float>::twoPi / SECONDS_PER_ROTATION) * motorSpeed;

        // Start timer if not already running
        if (!isTimerRunning())
            startTimerHz(static_cast<int>(TIMER_HZ));

        // Notify that scrubbing/playback has started
        listeners.call([](Listener& l) { l.wheelPlaybackStarted(); });
    }
    else
    {
        motorTargetVelocity = 0.0f;

        // If not in momentum or dragging, stop everything
        if (!isDragging && !isInMomentum)
        {
            angularVelocity = 0.0f;
            stopTimer();
            notifyVelocityChange();
            listeners.call([](Listener& l) { l.wheelPlaybackStopped(); });
        }
    }

    repaint();
}

void TapeWheelDisplay::setMotorSpeed(float speedMultiplier)
{
    motorSpeed = juce::jlimit(0.0f, 4.0f, speedMultiplier);

    // Update target velocity if motor is running
    if (motorEnabled)
    {
        motorTargetVelocity = (juce::MathConstants<float>::twoPi / SECONDS_PER_ROTATION) * motorSpeed;
    }
}
