#include "ParameterManager.h"

juce::AudioProcessorValueTreeState::ParameterLayout ParameterManager::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> parameters;

    // Slice count parameter (1, 4, 8, 16, 32 slices)
    parameters.push_back(std::make_unique<juce::AudioParameterChoice>(
        SLICE_COUNT_PARAM_ID,
        "Slice Count",
        juce::StringArray{"1", "4", "8", "16", "32"},
        0,  // Default to 1 slice
        juce::AudioParameterChoiceAttributes{}
            .withLabel("slices")
            .withStringFromValueFunction([](float value, int) {
                return juce::String(indexToSliceCount(static_cast<int>(value)));
            })
    ));

    // Mix parameter (0.0 = only input, 1.0 = only plugin output)
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(
        MIX_PARAM_ID,
        "Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f, 1.0f),
        0.5f,
        juce::AudioParameterFloatAttributes{}
            .withLabel("%")
            .withStringFromValueFunction([](float value, int) {
                return juce::String(static_cast<int>(value * 100)) + "%";
            })
    ));

    // Continuous recording parameter
    parameters.push_back(std::make_unique<juce::AudioParameterBool>(
        CONTINUOUS_RECORDING_PARAM_ID,
        "Continuous Recording",
        false,
        juce::AudioParameterBoolAttributes{}
            .withLabel("enabled")
    ));

    // Recording length parameter (1, 2, 4, 8, 16, 32 bars) - Extended range
    parameters.push_back(std::make_unique<juce::AudioParameterChoice>(
        RECORDING_LENGTH_PARAM_ID,
        "Recording Length",
        juce::StringArray{"1", "2", "4", "8", "16", "32"},
        2,  // Default to 4 bars
        juce::AudioParameterChoiceAttributes{}
            .withLabel("bars")
            .withStringFromValueFunction([](float value, int) {
                return juce::String(indexToRecordingLength(static_cast<int>(value))) + " bar" +
                       (indexToRecordingLength(static_cast<int>(value)) == 1 ? "" : "s");
            })
    ));

    // Recording quantization parameter (1, 2, 4, 8 bars)
    parameters.push_back(std::make_unique<juce::AudioParameterChoice>(
        RECORDING_QUANTIZATION_PARAM_ID,
        "Recording Quantization",
        juce::StringArray{"1", "2", "4", "8"},
        0,  // Default to 1 bar
        juce::AudioParameterChoiceAttributes{}
            .withLabel("bars")
    ));

    // Tape speed parameter (0.25 to 4.0)
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(
        TAPE_SPEED_PARAM_ID,
        "Tape Speed",
        juce::NormalisableRange<float>(0.25f, 4.0f, 0.01f, 0.5f), // Skewed for better control around 1.0
        1.0f,
        juce::AudioParameterFloatAttributes{}
            .withLabel("x")
            .withStringFromValueFunction([](float value, int) {
                return juce::String(value, 2) + "x";
            })
    ));

    // Scrub sensitivity parameter (0.1 to 2.0)
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(
        SCRUB_SENSITIVITY_PARAM_ID,
        "Scrub Sensitivity",
        juce::NormalisableRange<float>(0.1f, 2.0f, 0.01f, 1.0f),
        1.0f,
        juce::AudioParameterFloatAttributes{}
            .withLabel("")
            .withStringFromValueFunction([](float value, int) {
                return juce::String(value, 2);
            })
    ));

    return { parameters.begin(), parameters.end() };
}

ParameterManager::ParameterManager(juce::AudioProcessorValueTreeState& apvtsRef)
    : apvts(apvtsRef)
{
}

ParameterManager::~ParameterManager()
{
    detachAll();
}

int ParameterManager::getSliceCount() const
{
    int index = getChoiceParameterValue(SLICE_COUNT_PARAM_ID, 0);  // Default index 0 = 1 slice
    return indexToSliceCount(index);
}

float ParameterManager::getMix() const
{
    return getFloatParameterValue(MIX_PARAM_ID, 0.5f);
}

bool ParameterManager::getContinuousRecording() const
{
    return getBoolParameterValue(CONTINUOUS_RECORDING_PARAM_ID, false);
}

int ParameterManager::getRecordingLength() const
{
    int index = getChoiceParameterValue(RECORDING_LENGTH_PARAM_ID, 2);
    return indexToRecordingLength(index);
}

int ParameterManager::getRecordingQuantization() const
{
    int index = getChoiceParameterValue(RECORDING_QUANTIZATION_PARAM_ID, 0);
    // Reuse recording length conversion for quantization (1, 2, 4, 8)
    switch (index)
    {
        case 0: return 1;
        case 1: return 2;
        case 2: return 4;
        case 3: return 8;
        default: return 1;
    }
}

float ParameterManager::getTapeSpeed() const
{
    return getFloatParameterValue(TAPE_SPEED_PARAM_ID, 1.0f);
}

float ParameterManager::getScrubSensitivity() const
{
    return getFloatParameterValue(SCRUB_SENSITIVITY_PARAM_ID, 1.0f);
}

bool ParameterManager::isValidSliceCount(int sliceCount)
{
    return sliceCount == 1 || sliceCount == 4 || sliceCount == 8 ||
           sliceCount == 16 || sliceCount == 32;
}

bool ParameterManager::isValidRecordingLength(int recordingLength)
{
    return recordingLength == 1 || recordingLength == 2 ||
           recordingLength == 4 || recordingLength == 8 ||
           recordingLength == 16 || recordingLength == 32;
}

bool ParameterManager::isValidRecordingQuantization(int recordingQuantization)
{
    return recordingQuantization == 1 || recordingQuantization == 2 ||
           recordingQuantization == 4 || recordingQuantization == 8;
}

int ParameterManager::indexToSliceCount(int index)
{
    switch (index)
    {
        case 0: return 1;
        case 1: return 4;
        case 2: return 8;
        case 3: return 16;
        case 4: return 32;
        default: return 1;  // Default to 1 slice
    }
}

int ParameterManager::sliceCountToIndex(int sliceCount)
{
    switch (sliceCount)
    {
        case 1: return 0;
        case 4: return 1;
        case 8: return 2;
        case 16: return 3;
        case 32: return 4;
        default: return 0;  // Default to index 0 = 1 slice
    }
}

int ParameterManager::indexToRecordingLength(int index)
{
    switch (index)
    {
        case 0: return 1;
        case 1: return 2;
        case 2: return 4;
        case 3: return 8;
        case 4: return 16;
        case 5: return 32;
        default: return 4;
    }
}

int ParameterManager::recordingLengthToIndex(int barCount)
{
    switch (barCount)
    {
        case 1: return 0;
        case 2: return 1;
        case 4: return 2;
        case 8: return 3;
        case 16: return 4;
        case 32: return 5;
        default: return -1;
    }
}

void ParameterManager::addParameterListener(const juce::String& parameterID, juce::AudioProcessorValueTreeState::Listener* listener)
{
    apvts.addParameterListener(parameterID, listener);
}

void ParameterManager::removeParameterListener(const juce::String& parameterID, juce::AudioProcessorValueTreeState::Listener* listener)
{
    apvts.removeParameterListener(parameterID, listener);
}

int ParameterManager::getChoiceParameterValue(const juce::String& paramId, int defaultValue) const
{
    auto choiceParam = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(paramId));
    return choiceParam ? choiceParam->getIndex() : defaultValue;
}

float ParameterManager::getFloatParameterValue(const juce::String& paramId, float defaultValue) const
{
    auto floatParam = dynamic_cast<juce::AudioParameterFloat*>(apvts.getParameter(paramId));
    return floatParam ? floatParam->get() : defaultValue;
}

bool ParameterManager::getBoolParameterValue(const juce::String& paramId, bool defaultValue) const
{
    auto boolParam = dynamic_cast<juce::AudioParameterBool*>(apvts.getParameter(paramId));
    return boolParam ? boolParam->get() : defaultValue;
}

void ParameterManager::attachSlider(juce::Slider& slider, const juce::String& parameterID)
{
    auto attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, parameterID, slider);
    sliderAttachments.push_back(std::move(attachment));
}

void ParameterManager::attachButton(juce::Button& button, const juce::String& parameterID)
{
    auto attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, parameterID, button);
    buttonAttachments.push_back(std::move(attachment));
}

void ParameterManager::attachComboBox(juce::ComboBox& comboBox, const juce::String& parameterID)
{
    auto attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        apvts, parameterID, comboBox);
    comboBoxAttachments.push_back(std::move(attachment));
}

void ParameterManager::addParameterListener(const juce::String& parameterID, std::function<void(float)> callback)
{
    class CallbackListener : public juce::AudioProcessorValueTreeState::Listener
    {
    public:
        CallbackListener(std::function<void(float)> cb) : callback(std::move(cb)) {}

        void parameterChanged(const juce::String&, float newValue) override
        {
            callback(newValue);
        }

    private:
        std::function<void(float)> callback;
    };

    auto listener = std::make_unique<CallbackListener>(std::move(callback));
    apvts.addParameterListener(parameterID, listener.get());

    parameterCallbacks.push_back({parameterID, callback, std::move(listener)});
}

void ParameterManager::detachAll()
{
    for (auto& callback : parameterCallbacks)
    {
        apvts.removeParameterListener(callback.parameterID, callback.listener.get());
    }
    parameterCallbacks.clear();

    sliderAttachments.clear();
    buttonAttachments.clear();
    comboBoxAttachments.clear();
}
