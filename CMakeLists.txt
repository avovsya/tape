cmake_minimum_required(VERSION 3.21)

# Platform detection and configuration - MUST be before project()
option(BUILD_FOR_IOS "Build for iOS/iPadOS" OFF)

if(BUILD_FOR_IOS)
    # iOS-specific settings
    set(CMAKE_SYSTEM_NAME iOS)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Minimum iOS version")
    set(CMAKE_OSX_ARCHITECTURES "arm64")
else()
    # macOS deployment settings
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")
endif()

project(TapeVST VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Additional iOS Xcode attributes
if(BUILD_FOR_IOS)
    set(CMAKE_XCODE_ATTRIBUTE_ONLY_ACTIVE_ARCH "NO")
    set(CMAKE_XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2") # iPhone and iPad
    set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "iPhone Developer")
    # Apple Developer Team ID (from Morph project)
    set(DEVELOPMENT_TEAM_ID "459NG4GM5R" CACHE STRING "Apple Developer Team ID")
    set(CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${DEVELOPMENT_TEAM_ID}")
    set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Automatic")

    # Generate Xcode schemes for all targets
    set(CMAKE_XCODE_GENERATE_SCHEME ON)

    # iOS-specific compiler flags
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-deprecated-declarations")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wno-deprecated-declarations")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DJUCE_DISABLE_JUCE_VERSION_PRINTING=1")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DJUCE_DISABLE_CAUTIOUS_PARAMETER_ID_CHECKING=1")
else()
    # macOS-specific settings
    if(APPLE)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-deprecated-declarations")
        set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wno-deprecated-declarations")
    endif()
endif()

# Add JUCE as a subdirectory
add_subdirectory(JUCE)

# Platform-specific plugin formats
if(BUILD_FOR_IOS)
    # iOS needs both Standalone (host app) and AUv3 (plugin extension embedded in the host)
    set(PLUGIN_FORMATS AUv3 Standalone)
else()
    set(PLUGIN_FORMATS VST3 Standalone)
endif()

# Create audio effect plugin
juce_add_plugin(TapeVST
    VERSION 1.0.0
    COMPANY_NAME "dope"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE DOPE
    PLUGIN_CODE TAPE
    FORMATS ${PLUGIN_FORMATS}
    PRODUCT_NAME "Tape VST"
    PLUGIN_MANUFACTURER_EMAIL "contact@example.com"
    PLUGIN_MANUFACTURER_WEBSITE "https://example.com"
    BUNDLE_ID com.dope.tapevst
    DISPLAY_NAME "Tape VST"
    VST3_CATEGORIES "Fx|Generator"
    AU_MAIN_TYPE "kAudioUnitType_MusicEffect"
    IPHONE_SCREEN_ORIENTATIONS UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
    IPAD_SCREEN_ORIENTATIONS UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
    LAUNCH_STORYBOARD_FILE "${CMAKE_CURRENT_SOURCE_DIR}/Resources/LaunchScreen.storyboard"
    CUSTOM_XCASSETS_FOLDER "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Images.xcassets"
    PLIST_TO_MERGE ${CMAKE_CURRENT_SOURCE_DIR}/Resources/Info.plist
    # Microphone permission for recording audio
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "Tape VST needs microphone access to record audio into the tape buffer."
)

# Generate JuceHeader.h
juce_generate_juce_header(TapeVST)

# Add source files
target_sources(TapeVST
    PRIVATE
        # Core
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/ParameterManager.cpp
        Source/StateManager.cpp
        # Audio
        Source/AudioUtilities.cpp
        Source/RecordingEngine.cpp
        Source/PlaybackEngine.cpp
        Source/PlaybackPositionMapper.cpp
        Source/TempoSync.cpp
        # MIDI
        Source/MidiHandler.cpp
        # UI
        Source/TapeWheelDisplay.cpp
        Source/WaveformDisplay.cpp
        Source/TransportControls.cpp
        Source/RecordingLengthControls.cpp
        Source/SliceControls.cpp
        Source/LayoutManager.cpp
        # Managers
        Source/SliceManager.cpp
        Source/EditorStateManager.cpp
        # Headers
        Source/PluginProcessor.h
        Source/PluginEditor.h
        Source/ParameterManager.h
        Source/StateManager.h
        Source/AudioUtilities.h
        Source/RecordingEngine.h
        Source/PlaybackEngine.h
        Source/PlaybackPositionMapper.h
        Source/TempoSync.h
        Source/MidiHandler.h
        Source/MidiConstants.h
        Source/TapeWheelDisplay.h
        Source/WaveformDisplay.h
        Source/TransportControls.h
        Source/RecordingLengthControls.h
        Source/SliceControls.h
        Source/LayoutManager.h
        Source/SliceManager.h
        Source/EditorStateManager.h
)

# Add include directories
target_include_directories(TapeVST
    PRIVATE
        Source
)

# Link JUCE modules
target_link_libraries(TapeVST
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra
        juce::juce_audio_formats
        juce::juce_audio_devices
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Compiler definitions
target_compile_definitions(TapeVST
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISABLE_JUCE_VERSION_PRINTING=1
        JUCE_DISABLE_CAUTIOUS_PARAMETER_ID_CHECKING=1
)

# Set code signing and debug info for iOS targets
if(BUILD_FOR_IOS)
    set_target_properties(TapeVST PROPERTIES
        XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${DEVELOPMENT_TEAM_ID}"
        XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Automatic"
        XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "iPhone Developer"
        XCODE_ATTRIBUTE_DEBUG_INFORMATION_FORMAT "dwarf-with-dsym"
        XCODE_ATTRIBUTE_GCC_GENERATE_DEBUGGING_SYMBOLS "YES"
    )

    if(TARGET TapeVST_Standalone)
        set_target_properties(TapeVST_Standalone PROPERTIES
            XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${DEVELOPMENT_TEAM_ID}"
            XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Automatic"
            XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "iPhone Developer"
            XCODE_ATTRIBUTE_DEBUG_INFORMATION_FORMAT "dwarf-with-dsym"
            XCODE_ATTRIBUTE_GCC_GENERATE_DEBUGGING_SYMBOLS "YES"
        )
    endif()

    if(TARGET TapeVST_AUv3)
        set_target_properties(TapeVST_AUv3 PROPERTIES
            XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${DEVELOPMENT_TEAM_ID}"
            XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Automatic"
            XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "iPhone Developer"
            XCODE_ATTRIBUTE_DEBUG_INFORMATION_FORMAT "dwarf-with-dsym"
            XCODE_ATTRIBUTE_GCC_GENERATE_DEBUGGING_SYMBOLS "YES"
        )
    endif()
endif()
