#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
VoidFilterAudioProcessorEditor::VoidFilterAudioProcessorEditor (VoidFilterAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Configure title label
    titleLabel.setText("VoidFilter", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(24.0f, juce::Font::bold));
    titleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(titleLabel);

    // Configure cutoff slider
    cutoffSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    cutoffSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    cutoffSlider.setRange(20.0, 20000.0, 1.0);
    cutoffSlider.setValue(1000.0);
    cutoffSlider.setSkewFactorFromMidPoint(1000.0); // Logarithmic feel
    cutoffSlider.setTextValueSuffix(" Hz");
    addAndMakeVisible(cutoffSlider);

    cutoffLabel.setText("Cutoff", juce::dontSendNotification);
    cutoffLabel.attachToComponent(&cutoffSlider, false);
    cutoffLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(cutoffLabel);

    cutoffValueLabel.setText("1000 Hz", juce::dontSendNotification);
    cutoffValueLabel.setJustificationType(juce::Justification::centred);
    cutoffValueLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(cutoffValueLabel);

    // Configure resonance slider
    resonanceSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    resonanceSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    resonanceSlider.setRange(0.0, 10.0, 0.01);
    resonanceSlider.setValue(1.0);
    addAndMakeVisible(resonanceSlider);

    resonanceLabel.setText("Resonance", juce::dontSendNotification);
    resonanceLabel.attachToComponent(&resonanceSlider, false);
    resonanceLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(resonanceLabel);

    resonanceValueLabel.setText("1.00", juce::dontSendNotification);
    resonanceValueLabel.setJustificationType(juce::Justification::centred);
    resonanceValueLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(resonanceValueLabel);

    // Configure mode combo box (0-based indexing to match parameter)
    modeComboBox.addItem("Lowpass", 1);
    modeComboBox.addItem("Highpass", 2);
    modeComboBox.addItem("Bandpass", 3);
    modeComboBox.setSelectedId(1); // Default to Lowpass (index 0 maps to ID 1)
    modeComboBox.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(modeComboBox);

    modeLabel.setText("Mode", juce::dontSendNotification);
    modeLabel.attachToComponent(&modeComboBox, false);
    modeLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(modeLabel);

    // Create parameter attachments
    cutoffAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "cutoff", cutoffSlider);
    
    resonanceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "resonance", resonanceSlider);
    
    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.getValueTreeState(), "mode", modeComboBox);

    // Set up timer for throttled repainting
    startTimer(REPAINT_INTERVAL_MS);

    // Make sure that before the constructor has finished, you've set the
    // editor's size to whatever you need it to be.
    setSize (400, 500);
}

VoidFilterAudioProcessorEditor::~VoidFilterAudioProcessorEditor()
{
    stopTimer();
}

//==============================================================================
void VoidFilterAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Fill background with gradient
    juce::ColourGradient gradient(
        juce::Colour(0xff1a1a1a), 0.0f, 0.0f,
        juce::Colour(0xff0a0a0a), 0.0f, static_cast<float>(getHeight()),
        false
    );
    g.setGradientFill(gradient);
    g.fillAll();

    // Draw border
    g.setColour(juce::Colour(0xff333333));
    g.drawRect(getLocalBounds(), 2);
}

void VoidFilterAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds().reduced(20);
    
    // Title at top
    titleLabel.setBounds(bounds.removeFromTop(40));
    bounds.removeFromTop(10);

    // Cutoff section
    auto cutoffSection = bounds.removeFromTop(180);
    cutoffLabel.setBounds(cutoffSection.removeFromTop(20));
    cutoffSection.removeFromTop(5);
    cutoffSlider.setBounds(cutoffSection.removeFromTop(120));
    cutoffValueLabel.setBounds(cutoffSection.removeFromTop(20));

    bounds.removeFromTop(20);

    // Resonance section
    auto resonanceSection = bounds.removeFromTop(180);
    resonanceLabel.setBounds(resonanceSection.removeFromTop(20));
    resonanceSection.removeFromTop(5);
    resonanceSlider.setBounds(resonanceSection.removeFromTop(120));
    resonanceValueLabel.setBounds(resonanceSection.removeFromTop(20));

    bounds.removeFromTop(20);

    // Mode section
    auto modeSection = bounds.removeFromTop(60);
    modeLabel.setBounds(modeSection.removeFromTop(20));
    modeSection.removeFromTop(5);
    modeComboBox.setBounds(modeSection.removeFromTop(30));
}

void VoidFilterAudioProcessorEditor::timerCallback()
{
    // Update value labels with current parameter values
    // This provides visual feedback without blocking the audio thread
    
    float cutoffValue = static_cast<float>(cutoffSlider.getValue());
    cutoffValueLabel.setText(juce::String(cutoffValue, 1) + " Hz", juce::dontSendNotification);

    float resonanceValue = static_cast<float>(resonanceSlider.getValue());
    resonanceValueLabel.setText(juce::String(resonanceValue, 2), juce::dontSendNotification);

    // Repaint to update display (throttled to ~30 Hz)
    repaint();
}

