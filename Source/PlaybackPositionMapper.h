#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
 * PlaybackDirection - Enumeration of available playback directions.
 */
enum class PlaybackDirection
{
    Forward,         // 0.0 -> 1.0 (start to end)
    Reverse,         // 1.0 -> 0.0 (end to start)
    PingPong,        // 0.0 -> 1.0 -> 0.0 (triangle wave)
    ReversePingPong, // 1.0 -> 0.0 -> 1.0 (reverse triangle)
    Random           // Random positions (future)
};

//==============================================================================
/**
 * PlaybackPositionMapper - Abstract base class for position mapping strategies.
 */
class PlaybackPositionMapper
{
public:
    virtual ~PlaybackPositionMapper() = default;

    /**
     * Maps a logical position (0.0-1.0) to a physical buffer position.
     */
    virtual float mapLogicalToPhysical(float logicalPos,
                                       int sliceStart,
                                       int sliceEnd) const = 0;

    /**
     * Maps a physical buffer position back to a logical position (0.0-1.0).
     */
    virtual float mapPhysicalToLogical(int physicalPos,
                                       int sliceStart,
                                       int sliceEnd) const = 0;

    /**
     * Determines whether playback should continue based on current position.
     */
    virtual bool shouldContinue(float logicalPos) const = 0;

    /**
     * Gets the initial logical position for this playback direction.
     */
    virtual float getInitialPosition() const = 0;

    /**
     * Gets the direction type of this mapper.
     */
    virtual PlaybackDirection getDirection() const = 0;

    /**
     * Gets the relative position within slice for calculateSamplesToPlay().
     */
    virtual int getRelativePosition(float logicalPos,
                                    float physicalPos,
                                    int sliceStart,
                                    int sliceEnd) const = 0;

    /**
     * Gets the logical increment per sample (handles speed adjustment).
     */
    virtual float getLogicalIncrement(int sliceLength,
                                      float pitchRatio) const = 0;

    /**
     * Gets the display position for waveform playhead visualization (0.0-1.0).
     */
    virtual float getDisplayPosition(float logicalPos) const = 0;
};

//==============================================================================
/**
 * ForwardPositionMapper - Maps logical positions linearly from start to end.
 */
class ForwardPositionMapper : public PlaybackPositionMapper
{
public:
    float mapLogicalToPhysical(float logicalPos,
                               int sliceStart,
                               int sliceEnd) const override;

    float mapPhysicalToLogical(int physicalPos,
                               int sliceStart,
                               int sliceEnd) const override;

    bool shouldContinue(float logicalPos) const override;

    float getInitialPosition() const override { return 0.0f; }
    PlaybackDirection getDirection() const override { return PlaybackDirection::Forward; }

    int getRelativePosition(float logicalPos, float physicalPos,
                           int sliceStart, int sliceEnd) const override;

    float getLogicalIncrement(int sliceLength, float pitchRatio) const override;

    float getDisplayPosition(float logicalPos) const override;
};

//==============================================================================
/**
 * ReversePositionMapper - Maps logical positions linearly from end to start.
 */
class ReversePositionMapper : public PlaybackPositionMapper
{
public:
    float mapLogicalToPhysical(float logicalPos,
                               int sliceStart,
                               int sliceEnd) const override;

    float mapPhysicalToLogical(int physicalPos,
                               int sliceStart,
                               int sliceEnd) const override;

    bool shouldContinue(float logicalPos) const override;

    float getInitialPosition() const override { return 0.0f; }
    PlaybackDirection getDirection() const override { return PlaybackDirection::Reverse; }

    int getRelativePosition(float logicalPos, float physicalPos,
                           int sliceStart, int sliceEnd) const override;

    float getLogicalIncrement(int sliceLength, float pitchRatio) const override;

    float getDisplayPosition(float logicalPos) const override;
};

//==============================================================================
/**
 * PingPongPositionMapper - Maps logical positions in a ping-pong pattern.
 */
class PingPongPositionMapper : public PlaybackPositionMapper
{
public:
    float mapLogicalToPhysical(float logicalPos,
                               int sliceStart,
                               int sliceEnd) const override;

    float mapPhysicalToLogical(int physicalPos,
                               int sliceStart,
                               int sliceEnd) const override;

    bool shouldContinue(float logicalPos) const override;

    float getInitialPosition() const override { return 0.0f; }
    PlaybackDirection getDirection() const override { return PlaybackDirection::PingPong; }

    int getRelativePosition(float logicalPos, float physicalPos,
                           int sliceStart, int sliceEnd) const override;

    float getLogicalIncrement(int sliceLength, float pitchRatio) const override;

    float getDisplayPosition(float logicalPos) const override;
};

//==============================================================================
/**
 * ReversePingPongPositionMapper - Maps logical positions in reverse ping-pong.
 */
class ReversePingPongPositionMapper : public PlaybackPositionMapper
{
public:
    float mapLogicalToPhysical(float logicalPos,
                               int sliceStart,
                               int sliceEnd) const override;

    float mapPhysicalToLogical(int physicalPos,
                               int sliceStart,
                               int sliceEnd) const override;

    bool shouldContinue(float logicalPos) const override;

    float getInitialPosition() const override { return 0.0f; }
    PlaybackDirection getDirection() const override { return PlaybackDirection::ReversePingPong; }

    int getRelativePosition(float logicalPos, float physicalPos,
                           int sliceStart, int sliceEnd) const override;

    float getLogicalIncrement(int sliceLength, float pitchRatio) const override;

    float getDisplayPosition(float logicalPos) const override;
};

//==============================================================================
/**
 * PlaybackPositionMapperFactory - Factory for creating position mappers.
 */
class PlaybackPositionMapperFactory
{
public:
    static std::unique_ptr<PlaybackPositionMapper> createMapper(PlaybackDirection direction);
};
