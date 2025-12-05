#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
VoidFilterAudioProcessor::VoidFilterAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
#endif
    parameters(*this, nullptr, juce::Identifier("VoidFilterParameters"), createParameterLayout())
{
}

VoidFilterAudioProcessor::~VoidFilterAudioProcessor()
{
}

//==============================================================================
const juce::String VoidFilterAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool VoidFilterAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool VoidFilterAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool VoidFilterAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double VoidFilterAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int VoidFilterAudioProcessor::getNumPrograms()
{
    return 1;
}

int VoidFilterAudioProcessor::getCurrentProgram()
{
    return 0;
}

void VoidFilterAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String VoidFilterAudioProcessor::getProgramName (int index)
{
    return {};
}

void VoidFilterAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void VoidFilterAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    
    // Prepare filters for each channel
    for (auto& filter : filters)
    {
        filter.prepare(sampleRate);
    }

    // Initialize smoothed values to current parameter values
    cutoffSmoothed = *parameters.getRawParameterValue(CUTOFF_ID);
    resonanceSmoothed = *parameters.getRawParameterValue(RESONANCE_ID);

    // Update smoothing coefficients
    updateSmoothingCoefficients();

    // Set initial filter parameters
    for (auto& filter : filters)
    {
        filter.setCutoff(cutoffSmoothed);
        filter.setResonance(resonanceSmoothed);
        
        int modeValue = static_cast<int>(*parameters.getRawParameterValue(MODE_ID));
        filter.setMode(static_cast<FilterDSP::Mode>(modeValue));
    }
}

void VoidFilterAudioProcessor::releaseResources()
{
    // Release any resources here
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool VoidFilterAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
    #endif

    return true;
  #endif
}
#endif

void VoidFilterAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();

    // Clear any output channels that don't contain input data
    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    // Get current parameter values
    const float cutoffTarget = *parameters.getRawParameterValue(CUTOFF_ID);
    const float resonanceTarget = *parameters.getRawParameterValue(RESONANCE_ID);
    const int modeValue = static_cast<int>(*parameters.getRawParameterValue(MODE_ID));

    // Process each sample with parameter smoothing
    const int numSamples = buffer.getNumSamples();
    
    for (int sample = 0; sample < numSamples; ++sample)
    {
        // Smooth cutoff frequency
        cutoffSmoothed += smoothingCoeffCutoff * (cutoffTarget - cutoffSmoothed);
        
        // Smooth resonance
        resonanceSmoothed += smoothingCoeffResonance * (resonanceTarget - resonanceSmoothed);

        // Clamp smoothed values to prevent issues
        cutoffSmoothed = std::clamp(cutoffSmoothed, 20.0f, 20000.0f);
        resonanceSmoothed = std::clamp(resonanceSmoothed, 0.0f, 10.0f);

        // Update filter parameters per sample (necessary for smooth automation)
        for (auto& filter : filters)
        {
            filter.setCutoff(cutoffSmoothed);
            filter.setResonance(resonanceSmoothed);
            filter.setMode(static_cast<FilterDSP::Mode>(modeValue));
        }

        // Process each channel
        for (int channel = 0; channel < totalNumInputChannels; ++channel)
        {
            if (channel < static_cast<int>(filters.size()))
            {
                float* channelData = buffer.getWritePointer(channel);
                channelData[sample] = filters[channel].processSample(channelData[sample]);
            }
        }
    }
}

//==============================================================================
bool VoidFilterAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* VoidFilterAudioProcessor::createEditor()
{
    return new VoidFilterAudioProcessorEditor (*this);
}

//==============================================================================
void VoidFilterAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void VoidFilterAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));

    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (parameters.state.getType()))
            parameters.replaceState (juce::ValueTree::fromXml (*xmlState));
}

//==============================================================================
void VoidFilterAudioProcessor::updateSmoothingCoefficients()
{
    if (currentSampleRate > 0.0)
    {
        // Calculate smoothing coefficient: 1 - exp(-1 / (timeConstant * sampleRate))
        smoothingCoeffCutoff = 1.0f - std::exp(-1.0f / (SMOOTHING_TIME_CONSTANT * static_cast<float>(currentSampleRate)));
        smoothingCoeffResonance = smoothingCoeffCutoff; // Use same time constant for both
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout VoidFilterAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Cutoff frequency parameter (20 Hz to 20 kHz, logarithmic scale)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        CUTOFF_ID,
        "Cutoff",
        juce::NormalisableRange<float>(20.0f, 20000.0f, 1.0f, 0.25f), // Skew factor 0.25 for logarithmic feel
        1000.0f
    ));

    // Resonance parameter (0.0 to 10.0)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        RESONANCE_ID,
        "Resonance",
        juce::NormalisableRange<float>(0.0f, 10.0f, 0.01f),
        1.0f
    ));

    // Filter mode parameter
    juce::StringArray modeChoices;
    modeChoices.add("Lowpass");
    modeChoices.add("Highpass");
    modeChoices.add("Bandpass");
    
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        MODE_ID,
        "Mode",
        modeChoices,
        0
    ));

    return { params.begin(), params.end() };
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VoidFilterAudioProcessor();
}

