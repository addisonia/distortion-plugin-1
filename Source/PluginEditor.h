#pragma once

#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

class MetalLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MetalLookAndFeel();
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;
};

class IronAcousticAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit IronAcousticAudioProcessorEditor (IronAcousticAudioProcessor&);
    ~IronAcousticAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void configureKnob (juce::Slider& slider, juce::Label& label, const juce::String& title);

    IronAcousticAudioProcessor& audioProcessor;
    MetalLookAndFeel metalLookAndFeel;

    // Controls (declared BEFORE attachments so attachments destroy first)
    juce::Slider gateSlider, tightSlider, driveSlider;
    juce::Slider lowSlider, midSlider, highSlider, outputSlider;
    juce::Label  gateLabel, tightLabel, driveLabel;
    juce::Label  lowLabel, midLabel, highLabel, outputLabel;
    juce::ToggleButton cabSimButton { "4x12 CAB SIM" };

    // APVTS Attachments
    std::unique_ptr<SliderAttachment> gateAtt, tightAtt, driveAtt;
    std::unique_ptr<SliderAttachment> lowAtt, midAtt, highAtt, outputAtt;
    std::unique_ptr<ButtonAttachment> cabSimAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (IronAcousticAudioProcessorEditor)
};