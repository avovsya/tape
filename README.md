# Tape VST v1

A TP-7 inspired tape recorder audio plugin built with JUCE. Record audio, scrub through it like physical tape, and play slices with MIDI control.

## Features

- **Ring Buffer Recording**: Record 1-32 bars of audio with tempo synchronization
- **Slice Playback**: Divide recording into 1, 4, 8, 16, or 32 slices, trigger via MIDI
- **Tape Wheel Scrub**: TP-7/CDJ style rotary jog wheel with momentum physics
- **Live Recording + Playback**: Play slices while recording continues
- **Mix Control**: Blend between input audio and plugin output (equal-power crossfade)
- **Playback Directions**: Forward, Reverse, PingPong, ReversePingPong
- **State Persistence**: Recording buffer saved/restored with DAW project

## Supported Formats

- **macOS**: VST3, Standalone
- **iOS**: AUv3, Standalone

## Building

### Prerequisites

- CMake 3.22+
- Xcode (for macOS/iOS builds)
- JUCE 8.0.8 (included via symlink)

### macOS Build

```bash
# Debug build
./Scripts/build.sh

# Release build
./Scripts/build.sh --release
```

Output:
- `build/TapeVST_artefacts/Debug/Standalone/Tape VST.app`
- `build/TapeVST_artefacts/Debug/VST3/Tape VST.vst3`

### iOS Build

```bash
./Scripts/build_ios.sh
```

Then open `build_ios/TapeVST.xcodeproj` in Xcode and build for device.

## MIDI Mapping

| Note | Slice |
|------|-------|
| C1 (36) | Slice 1 |
| C#1 (37) | Slice 2 |
| D1 (38) | Slice 3 |
| ... | ... |
| C#2 (49) | Slice 14 |

## Parameters

| Parameter | Range | Default | Description |
|-----------|-------|---------|-------------|
| sliceCount | 1,4,8,16,32 | 1 | Number of slices |
| mix | 0.0-1.0 | 0.5 | Input/Output mix |
| continuousRecording | on/off | off | Loop recording mode |
| recordingLength | 1,2,4,8,16,32 | 4 | Bars to record |
| recordingQuantization | 1,2,4,8 | 1 | Quantization bars |
| tapeSpeed | 0.25-4.0 | 1.0 | Playback speed |
| scrubSensitivity | 0.1-2.0 | 1.0 | Wheel sensitivity |

## Project Structure

```
tape_vst_v1/
├── CMakeLists.txt              # Build configuration
├── JUCE/                       # Symlink to JUCE framework
├── Scripts/
│   ├── build.sh               # macOS build script
│   └── build_ios.sh           # iOS build script
└── Source/
    ├── PluginProcessor.h/.cpp  # Audio processing core
    ├── PluginEditor.h/.cpp     # Main UI
    ├── ParameterManager.h/.cpp # Parameter management
    ├── StateManager.h/.cpp     # State persistence
    ├── RecordingEngine.h/.cpp  # Ring buffer recording
    ├── PlaybackEngine.h/.cpp   # Sample playback
    ├── PlaybackPositionMapper.h/.cpp # Direction strategies
    ├── TempoSync.h/.cpp        # Host tempo sync
    ├── MidiHandler.h/.cpp      # MIDI processing
    ├── SliceManager.h/.cpp     # Slice calculations
    ├── TapeWheelDisplay.h/.cpp # Rotary jog wheel (NEW)
    ├── WaveformDisplay.h/.cpp  # Waveform visualization
    ├── TransportControls.h/.cpp # Record/Loop buttons
    ├── RecordingLengthControls.h/.cpp # Bar selection
    ├── SliceControls.h/.cpp    # Slice count selection
    ├── LayoutManager.h/.cpp    # UI layout
    ├── EditorStateManager.h/.cpp # Editor state
    ├── AudioUtilities.h/.cpp   # Audio helpers
    └── MidiConstants.h         # MIDI definitions
```

## Architecture

This project is a simplified version of cheeky_sampler_vst, with all sequencer functionality removed:

**Removed from cheeky_sampler:**
- MatrixSequencer
- ValueSequencer (Velocity, Pitch, Direction, Chance)
- RatchetEngine
- SequencerTabs
- PageSelector
- HapticFeedback

**Added:**
- TapeWheelDisplay - TP-7 style rotary jog wheel with momentum physics

## Future Enhancements

- Tape stop/start effects
- Half-speed effect
- Beat repeat/stutter
- Loop grabber (SP-404 style)

## License

Copyright 2024. All rights reserved.
