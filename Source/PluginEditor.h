#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_graphics/juce_graphics.h>
#include "PluginProcessor.h"

//==============================================================================
/**
*/
class VoidFilterAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                        public juce::Timer
{
public:
    VoidFilterAudioProcessorEditor (VoidFilterAudioProcessor&);
    ~VoidFilterAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    VoidFilterAudioProcessor& audioProcessor;

    // UI Components
    juce::Slider cutoffSlider;
    juce::Slider resonanceSlider;
    juce::ComboBox modeComboBox;

    juce::Label cutoffLabel;
    juce::Label resonanceLabel;
    juce::Label modeLabel;
    juce::Label titleLabel;

    // Value displays
    juce::Label cutoffValueLabel;
    juce::Label resonanceValueLabel;

    // Parameter attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cutoffAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> resonanceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;

    // Throttle repainting to prevent GUI lag
    static constexpr int REPAINT_INTERVAL_MS = 33; // ~30 Hz

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoidFilterAudioProcessorEditor)
};

