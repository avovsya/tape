#include "TapeWheelDisplay.h"

TapeWheelDisplay::TapeWheelDisplay()
{
    setOpaque(false);
}

TapeWheelDisplay::~TapeWheelDisplay()
{
    stopTimer();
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

    // Position marker (playhead indicator)
    float markerAngle = -juce::MathConstants<float>::halfPi + (playheadPosition * juce::MathConstants<float>::twoPi);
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
    g.setFont(juce::Font(14.0f));

    juce::String posText = juce::String(static_cast<int>(playheadPosition * 100)) + "%";
    g.drawText(posText, bounds, juce::Justification::centred);

    // "SCRUB" label when dragging
    if (isDragging)
    {
        g.setColour(juce::Colour(0xff00aaff));
        g.setFont(juce::Font(10.0f));
        auto labelBounds = bounds.removeFromBottom(20.0f);
        g.drawText("SCRUB", labelBounds, juce::Justification::centred);
    }
}

void TapeWheelDisplay::resized()
{
}

void TapeWheelDisplay::mouseDown(const juce::MouseEvent& event)
{
    isDragging = true;
    lastDragPosition = event.position;
    lastAngle = getAngleFromPosition(event.position, getLocalBounds().toFloat().getCentre());
    scrubVelocity = 0.0f;

    stopTimer();

    listeners.call([](Listener& l) { l.scrubStarted(); });
}

void TapeWheelDisplay::mouseDrag(const juce::MouseEvent& event)
{
    if (!isDragging)
        return;

    auto center = getLocalBounds().toFloat().getCentre();
    float currentAngle = getAngleFromPosition(event.position, center);

    float angleDelta = currentAngle - lastAngle;

    // Handle wrap-around
    if (angleDelta > juce::MathConstants<float>::pi)
        angleDelta -= juce::MathConstants<float>::twoPi;
    else if (angleDelta < -juce::MathConstants<float>::pi)
        angleDelta += juce::MathConstants<float>::twoPi;

    updatePositionFromAngle(angleDelta);

    scrubVelocity = angleDelta * SENSITIVITY;
    lastAngle = currentAngle;
    lastDragPosition = event.position;

    repaint();
}

void TapeWheelDisplay::mouseUp(const juce::MouseEvent& event)
{
    isDragging = false;

    // Start momentum timer if there's velocity
    if (std::abs(scrubVelocity) > MIN_VELOCITY)
    {
        startTimerHz(60);
    }

    listeners.call([](Listener& l) { l.scrubEnded(); });
}

void TapeWheelDisplay::mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    float delta = wheel.deltaY * 0.05f;
    playheadPosition = juce::jlimit(0.0f, 1.0f, playheadPosition + delta);
    wheelAngle += delta * juce::MathConstants<float>::twoPi;

    listeners.call([this](Listener& l) { l.scrubPositionChanged(playheadPosition); });
    repaint();
}

void TapeWheelDisplay::timerCallback()
{
    if (std::abs(scrubVelocity) < MIN_VELOCITY)
    {
        scrubVelocity = 0.0f;
        stopTimer();
        return;
    }

    // Apply momentum
    float angleDelta = scrubVelocity / SENSITIVITY;
    updatePositionFromAngle(angleDelta);

    // Apply friction
    scrubVelocity *= FRICTION;

    repaint();
}

void TapeWheelDisplay::setPlayheadPosition(float position)
{
    if (!isDragging)
    {
        playheadPosition = juce::jlimit(0.0f, 1.0f, position);
        wheelAngle = position * juce::MathConstants<float>::twoPi;
        repaint();
    }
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

void TapeWheelDisplay::updatePositionFromAngle(float angleDelta)
{
    // Update wheel visual angle
    wheelAngle += angleDelta;

    // Update playhead position (normalized 0-1)
    float positionDelta = angleDelta / juce::MathConstants<float>::twoPi;
    playheadPosition = juce::jlimit(0.0f, 1.0f, playheadPosition + positionDelta);

    listeners.call([this](Listener& l) { l.scrubPositionChanged(playheadPosition); });
}

void TapeWheelDisplay::addListener(Listener* listener)
{
    listeners.add(listener);
}

void TapeWheelDisplay::removeListener(Listener* listener)
{
    listeners.remove(listener);
}
