#include "PlaybackPositionMapper.h"

//==============================================================================
// ForwardPositionMapper Implementation

float ForwardPositionMapper::mapLogicalToPhysical(float logicalPos,
                                                  int sliceStart,
                                                  int sliceEnd) const
{
    logicalPos = juce::jlimit(0.0f, 1.0f, logicalPos);
    float sliceLength = static_cast<float>(sliceEnd - sliceStart);
    return static_cast<float>(sliceStart) + (logicalPos * sliceLength);
}

float ForwardPositionMapper::mapPhysicalToLogical(int physicalPos,
                                                  int sliceStart,
                                                  int sliceEnd) const
{
    physicalPos = juce::jlimit(sliceStart, sliceEnd, physicalPos);
    float sliceLength = static_cast<float>(sliceEnd - sliceStart);
    if (sliceLength <= 0.0f) return 0.0f;
    return static_cast<float>(physicalPos - sliceStart) / sliceLength;
}

bool ForwardPositionMapper::shouldContinue(float logicalPos) const
{
    return logicalPos < 1.0f;
}

int ForwardPositionMapper::getRelativePosition(float logicalPos, float physicalPos,
                                               int sliceStart, int sliceEnd) const
{
    juce::ignoreUnused(logicalPos, sliceEnd);
    return static_cast<int>(physicalPos) - sliceStart;
}

float ForwardPositionMapper::getLogicalIncrement(int sliceLength, float pitchRatio) const
{
    return (1.0f / static_cast<float>(sliceLength)) * pitchRatio;
}

float ForwardPositionMapper::getDisplayPosition(float logicalPos) const
{
    return logicalPos;
}

//==============================================================================
// ReversePositionMapper Implementation

float ReversePositionMapper::mapLogicalToPhysical(float logicalPos,
                                                  int sliceStart,
                                                  int sliceEnd) const
{
    logicalPos = juce::jlimit(0.0f, 1.0f, logicalPos);
    float sliceLength = static_cast<float>(sliceEnd - sliceStart);
    return static_cast<float>(sliceEnd) - (logicalPos * sliceLength);
}

float ReversePositionMapper::mapPhysicalToLogical(int physicalPos,
                                                  int sliceStart,
                                                  int sliceEnd) const
{
    physicalPos = juce::jlimit(sliceStart, sliceEnd, physicalPos);
    float sliceLength = static_cast<float>(sliceEnd - sliceStart);
    if (sliceLength <= 0.0f) return 0.0f;
    return static_cast<float>(sliceEnd - physicalPos) / sliceLength;
}

bool ReversePositionMapper::shouldContinue(float logicalPos) const
{
    return logicalPos < 1.0f;
}

int ReversePositionMapper::getRelativePosition(float logicalPos, float physicalPos,
                                               int sliceStart, int sliceEnd) const
{
    juce::ignoreUnused(logicalPos, sliceStart);
    return sliceEnd - static_cast<int>(physicalPos);
}

float ReversePositionMapper::getLogicalIncrement(int sliceLength, float pitchRatio) const
{
    return (1.0f / static_cast<float>(sliceLength)) * pitchRatio;
}

float ReversePositionMapper::getDisplayPosition(float logicalPos) const
{
    return 1.0f - logicalPos;
}

//==============================================================================
// PingPongPositionMapper Implementation

float PingPongPositionMapper::mapLogicalToPhysical(float logicalPos,
                                                   int sliceStart,
                                                   int sliceEnd) const
{
    logicalPos = juce::jlimit(0.0f, 1.0f, logicalPos);
    float sliceLength = static_cast<float>(sliceEnd - sliceStart);

    if (logicalPos <= 0.5f)
    {
        float forwardPos = logicalPos * 2.0f;
        return static_cast<float>(sliceStart) + (forwardPos * sliceLength);
    }
    else
    {
        float reversePos = (logicalPos - 0.5f) * 2.0f;
        return static_cast<float>(sliceEnd) - (reversePos * sliceLength);
    }
}

float PingPongPositionMapper::mapPhysicalToLogical(int physicalPos,
                                                   int sliceStart,
                                                   int sliceEnd) const
{
    physicalPos = juce::jlimit(sliceStart, sliceEnd, physicalPos);
    float sliceLength = static_cast<float>(sliceEnd - sliceStart);
    if (sliceLength <= 0.0f) return 0.0f;
    float relativePos = static_cast<float>(physicalPos - sliceStart) / sliceLength;
    return relativePos * 0.5f;
}

bool PingPongPositionMapper::shouldContinue(float logicalPos) const
{
    return logicalPos < 1.0f;
}

int PingPongPositionMapper::getRelativePosition(float logicalPos, float physicalPos,
                                               int sliceStart, int sliceEnd) const
{
    if (logicalPos <= 0.5f)
    {
        return static_cast<int>(physicalPos) - sliceStart;
    }
    else
    {
        return sliceEnd - static_cast<int>(physicalPos);
    }
}

float PingPongPositionMapper::getLogicalIncrement(int sliceLength, float pitchRatio) const
{
    return (0.5f / static_cast<float>(sliceLength)) * pitchRatio;
}

float PingPongPositionMapper::getDisplayPosition(float logicalPos) const
{
    if (logicalPos <= 0.5f)
    {
        return logicalPos * 2.0f;
    }
    else
    {
        return 2.0f - (logicalPos * 2.0f);
    }
}

//==============================================================================
// ReversePingPongPositionMapper Implementation

float ReversePingPongPositionMapper::mapLogicalToPhysical(float logicalPos,
                                                          int sliceStart,
                                                          int sliceEnd) const
{
    logicalPos = juce::jlimit(0.0f, 1.0f, logicalPos);
    float sliceLength = static_cast<float>(sliceEnd - sliceStart);

    if (logicalPos <= 0.5f)
    {
        float reversePos = logicalPos * 2.0f;
        return static_cast<float>(sliceEnd) - (reversePos * sliceLength);
    }
    else
    {
        float forwardPos = (logicalPos - 0.5f) * 2.0f;
        return static_cast<float>(sliceStart) + (forwardPos * sliceLength);
    }
}

float ReversePingPongPositionMapper::mapPhysicalToLogical(int physicalPos,
                                                          int sliceStart,
                                                          int sliceEnd) const
{
    physicalPos = juce::jlimit(sliceStart, sliceEnd, physicalPos);
    float sliceLength = static_cast<float>(sliceEnd - sliceStart);
    if (sliceLength <= 0.0f) return 0.0f;
    float relativePos = static_cast<float>(sliceEnd - physicalPos) / sliceLength;
    return relativePos * 0.5f;
}

bool ReversePingPongPositionMapper::shouldContinue(float logicalPos) const
{
    return logicalPos < 1.0f;
}

int ReversePingPongPositionMapper::getRelativePosition(float logicalPos, float physicalPos,
                                                       int sliceStart, int sliceEnd) const
{
    if (logicalPos <= 0.5f)
    {
        return sliceEnd - static_cast<int>(physicalPos);
    }
    else
    {
        return static_cast<int>(physicalPos) - sliceStart;
    }
}

float ReversePingPongPositionMapper::getLogicalIncrement(int sliceLength, float pitchRatio) const
{
    return (0.5f / static_cast<float>(sliceLength)) * pitchRatio;
}

float ReversePingPongPositionMapper::getDisplayPosition(float logicalPos) const
{
    if (logicalPos <= 0.5f)
    {
        return 1.0f - (logicalPos * 2.0f);
    }
    else
    {
        return (logicalPos - 0.5f) * 2.0f;
    }
}

//==============================================================================
// PlaybackPositionMapperFactory Implementation

std::unique_ptr<PlaybackPositionMapper> PlaybackPositionMapperFactory::createMapper(PlaybackDirection direction)
{
    switch (direction)
    {
        case PlaybackDirection::Forward:
            return std::make_unique<ForwardPositionMapper>();

        case PlaybackDirection::Reverse:
            return std::make_unique<ReversePositionMapper>();

        case PlaybackDirection::PingPong:
            return std::make_unique<PingPongPositionMapper>();

        case PlaybackDirection::ReversePingPong:
            return std::make_unique<ReversePingPongPositionMapper>();

        case PlaybackDirection::Random:
            return std::make_unique<ForwardPositionMapper>(); // Fallback

        default:
            return std::make_unique<ForwardPositionMapper>();
    }
}
