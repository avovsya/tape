#pragma once

#include <JuceHeader.h>

/**
 * ParameterManager - Centralized parameter management for Tape VST.
 *
 * Simplified parameter set for tape-style sampler (no sequencer parameters).
 */
class ParameterManager
{
public:
    // Parameter IDs
    static constexpr auto SLICE_COUNT_PARAM_ID = "sliceCount";
    static constexpr auto MIX_PARAM_ID = "mix";
    static constexpr auto CONTINUOUS_RECORDING_PARAM_ID = "continuousRecording";
    static constexpr auto RECORDING_LENGTH_PARAM_ID = "recordingLength";
    static constexpr auto RECORDING_QUANTIZATION_PARAM_ID = "recordingQuantization";
    static constexpr auto TAPE_SPEED_PARAM_ID = "tapeSpeed";
    static constexpr auto SCRUB_SENSITIVITY_PARAM_ID = "scrubSensitivity";

    // Parameter Layout
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Constructor/Destructor
    explicit ParameterManager(juce::AudioProcessorValueTreeState& apvts);
    ~ParameterManager();

    // Parameter Access
    int getSliceCount() const;
    float getMix() const;
    bool getContinuousRecording() const;
    int getRecordingLength() const;
    int getRecordingQuantization() const;
    float getTapeSpeed() const;
    float getScrubSensitivity() const;

    // Validation
    static bool isValidSliceCount(int sliceCount);
    static bool isValidRecordingLength(int recordingLength);
    static bool isValidRecordingQuantization(int recordingQuantization);

    // Conversion Utilities
    static int indexToSliceCount(int index);
    static int sliceCountToIndex(int sliceCount);
    static int indexToRecordingLength(int index);
    static int recordingLengthToIndex(int barCount);

    // Parameter Listeners
    void addParameterListener(const juce::String& parameterID, juce::AudioProcessorValueTreeState::Listener* listener);
    void removeParameterListener(const juce::String& parameterID, juce::AudioProcessorValueTreeState::Listener* listener);

    // Attachment Management
    void attachSlider(juce::Slider& slider, const juce::String& parameterID);
    void attachButton(juce::Button& button, const juce::String& parameterID);
    void attachComboBox(juce::ComboBox& comboBox, const juce::String& parameterID);
    void addParameterListener(const juce::String& parameterID, std::function<void(float)> callback);
    void detachAll();

    // APVTS Access
    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    const juce::AudioProcessorValueTreeState& getAPVTS() const { return apvts; }

private:
    juce::AudioProcessorValueTreeState& apvts;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboBoxAttachments;

    struct ParameterCallback {
        juce::String parameterID;
        std::function<void(float)> callback;
        std::unique_ptr<juce::AudioProcessorValueTreeState::Listener> listener;
    };
    std::vector<ParameterCallback> parameterCallbacks;

    int getChoiceParameterValue(const juce::String& paramId, int defaultValue) const;
    float getFloatParameterValue(const juce::String& paramId, float defaultValue) const;
    bool getBoolParameterValue(const juce::String& paramId, bool defaultValue) const;
};
