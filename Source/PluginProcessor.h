#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include <array>
#include "FilterDSP.h"

//==============================================================================
/**
*/
class VoidFilterAudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    VoidFilterAudioProcessor();
    ~VoidFilterAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    juce::AudioProcessorValueTreeState& getValueTreeState() { return parameters; }

private:
    //==============================================================================
    juce::AudioProcessorValueTreeState parameters;

    // Parameter IDs
    static constexpr const char* CUTOFF_ID = "cutoff";
    static constexpr const char* RESONANCE_ID = "resonance";
    static constexpr const char* MODE_ID = "mode";

    // Filter instances (one per channel)
    std::array<FilterDSP, 2> filters;

    // Parameter smoothing
    float cutoffSmoothed = 1000.0f;
    float resonanceSmoothed = 1.0f;
    float smoothingCoeffCutoff = 0.0f;
    float smoothingCoeffResonance = 0.0f;
    
    static constexpr float SMOOTHING_TIME_CONSTANT = 0.05f; // 50ms smoothing

    // Current sample rate
    double currentSampleRate = 44100.0;

    // Update smoothing coefficients based on sample rate
    void updateSmoothingCoefficients();

    // Create parameter layout
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoidFilterAudioProcessor)
};

