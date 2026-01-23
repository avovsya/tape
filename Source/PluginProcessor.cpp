#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "AudioUtilities.h"

TapeVSTAudioProcessor::TapeVSTAudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , apvts(*this, nullptr, "Parameters", ParameterManager::createParameterLayout())
    , parameterManager(apvts)
    , tempoSync()
    , recordingEngine(parameterManager, tempoSync)
    , playbackEngine(recordingEngine)
    , sliceManager(stateManager)
{
    // Create MidiHandler
    midiHandler = std::make_unique<MidiHandler>(stateManager, playbackEngine, sliceManager);

    // Add parameter listeners
    apvts.addParameterListener(ParameterManager::SLICE_COUNT_PARAM_ID, this);
    apvts.addParameterListener(ParameterManager::MIX_PARAM_ID, this);
    apvts.addParameterListener(ParameterManager::RECORDING_LENGTH_PARAM_ID, this);

    // Add state listener
    stateManager.addListener(this);
}

TapeVSTAudioProcessor::~TapeVSTAudioProcessor()
{
    apvts.removeParameterListener(ParameterManager::SLICE_COUNT_PARAM_ID, this);
    apvts.removeParameterListener(ParameterManager::MIX_PARAM_ID, this);
    apvts.removeParameterListener(ParameterManager::RECORDING_LENGTH_PARAM_ID, this);
    stateManager.removeListener(this);
}

void TapeVSTAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    recordingEngine.prepareToPlay(sampleRate, samplesPerBlock);
    playbackEngine.prepareToPlay(sampleRate, samplesPerBlock);

    inputBuffer.setSize(2, samplesPerBlock);
}

void TapeVSTAudioProcessor::releaseResources()
{
    recordingEngine.releaseResources();
    playbackEngine.releaseResources();
}

bool TapeVSTAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void TapeVSTAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    // Update tempo sync
    if (auto* playHead = getPlayHead())
    {
        tempoSync.update(playHead, buffer.getNumSamples(), getSampleRate());
    }

    // Copy input for mixing
    AudioUtilities::copyInputBuffer(buffer, inputBuffer);

    // Process MIDI
    for (const auto metadata : midiMessages)
    {
        midiHandler->processMidiMessage(metadata.getMessage());
    }

    // Update recording state
    recordingEngine.updateRecordingState();

    // Process recording input
    if (recordingEngine.isRecording())
    {
        int sampleOffset = tempoSync.getBarBoundarySampleOffset();
        recordingEngine.processRecordingInput(buffer, sampleOffset);
    }

    // Clear buffer for playback
    buffer.clear();

    // Process playback
    playbackEngine.processPlayback(buffer);

    // Mix with input (equal-power crossfade)
    float mix = parameterManager.getMix();
    float inputGain = std::cos(mix * juce::MathConstants<float>::halfPi);
    float pluginGain = std::sin(mix * juce::MathConstants<float>::halfPi);

    AudioUtilities::applyGain(buffer, pluginGain);
    AudioUtilities::mixBuffersWithGain(buffer, inputBuffer, 1.0f, inputGain);
}

juce::AudioProcessorEditor* TapeVSTAudioProcessor::createEditor()
{
    return new TapeVSTAudioProcessorEditor(*this);
}

void TapeVSTAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // Save APVTS state
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());

    // Add recording buffer
    juce::String bufferData = recordingEngine.encodeRecordingBufferToBase64();
    if (bufferData.isNotEmpty())
    {
        xml->setAttribute("recordingBuffer", bufferData);
    }

    // Add state manager state
    auto stateTree = stateManager.getStateTree();
    if (stateTree.isValid())
    {
        std::unique_ptr<juce::XmlElement> stateXml(stateTree.createXml());
        if (stateXml)
        {
            xml->addChildElement(stateXml.release());
        }
    }

    copyXmlToBinary(*xml, destData);
}

void TapeVSTAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));

    if (xml && xml->hasTagName(apvts.state.getType()))
    {
        // Restore APVTS state
        apvts.replaceState(juce::ValueTree::fromXml(*xml));

        // Restore recording buffer
        juce::String bufferData = xml->getStringAttribute("recordingBuffer");
        if (bufferData.isNotEmpty())
        {
            recordingEngine.decodeRecordingBufferFromBase64(bufferData);

            // Recalculate slices after restoring buffer
            int sliceCount = parameterManager.getSliceCount();
            int recordingLength = recordingEngine.getRecordingLengthInSamples();
            sliceManager.calculateSliceMarkers(recordingLength, sliceCount);
        }

        // Restore state manager state
        auto* stateXml = xml->getChildByName("TapeVSTState");
        if (stateXml)
        {
            auto stateTree = juce::ValueTree::fromXml(*stateXml);
            stateManager.loadStateTree(stateTree);
        }
    }
}

void TapeVSTAudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (parameterID == ParameterManager::SLICE_COUNT_PARAM_ID)
    {
        int sliceCount = parameterManager.getSliceCount();
        int recordingLength = recordingEngine.getRecordingLengthInSamples();
        sliceManager.calculateSliceMarkers(recordingLength, sliceCount);
    }
    else if (parameterID == ParameterManager::RECORDING_LENGTH_PARAM_ID)
    {
        // Recording length changed - recalculate slices
        int sliceCount = parameterManager.getSliceCount();
        int recordingLength = recordingEngine.getRecordingLengthInSamples();
        sliceManager.calculateSliceMarkers(recordingLength, sliceCount);
    }
}

void TapeVSTAudioProcessor::stateChanged(const juce::Identifier& property)
{
    // Handle state changes if needed
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TapeVSTAudioProcessor();
}
