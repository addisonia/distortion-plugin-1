#include "PluginEditor.h"

MetalLookAndFeel::MetalLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId,       juce::Colour (0xffeaeaea));
    setColour (juce::Slider::textBoxOutlineColourId,    juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff1a1a1d));
    setColour (juce::ToggleButton::textColourId,        juce::Colour (0xffeaeaea));
    setColour (juce::ToggleButton::tickColourId,        juce::Colour (0xffff3b30));
    setColour (juce::ToggleButton::tickDisabledColourId, juce::Colour (0xff555555));
}

void MetalLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                         juce::Slider&)
{
    const auto radius  = static_cast<float> (juce::jmin (width / 2, height / 2)) - 6.0f;
    const auto centreX = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const auto centreY = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const auto rx      = centreX - radius;
    const auto ry      = centreY - radius;
    const auto rw      = radius * 2.0f;
    const auto angle   = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Dark brushed knob body
    g.setColour (juce::Colour (0xff242429));
    g.fillEllipse (rx, ry, rw, rw);

    g.setColour (juce::Colour (0xff3c3c44));
    g.drawEllipse (rx, ry, rw, rw, 2.0f);

    // Value arc
    juce::Path arc;
    arc.addCentredArc (centreX, centreY, radius + 3.0f, radius + 3.0f, 0.0f,
                       rotaryStartAngle, angle, true);
    g.setColour (juce::Colour (0xffff3b30));
    g.strokePath (arc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));

    // Pointer indicator
    juce::Path pointer;
    const float pointerLength    = radius * 0.65f;
    const float pointerThickness = 3.0f;
    pointer.addRoundedRectangle (-pointerThickness * 0.5f, -radius + 4.0f,
                                 pointerThickness, pointerLength, 1.5f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centreX, centreY));

    g.setColour (juce::Colour (0xfff5f5f5));
    g.fillPath (pointer);
}

IronAcousticAudioProcessorEditor::IronAcousticAudioProcessorEditor (IronAcousticAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&metalLookAndFeel);

    configureKnob (gateSlider,   gateLabel,   "GATE");
    configureKnob (tightSlider,  tightLabel,  "TIGHT");
    configureKnob (driveSlider,  driveLabel,  "DRIVE");
    configureKnob (lowSlider,    lowLabel,    "LOW");
    configureKnob (midSlider,    midLabel,    "MID");
    configureKnob (highSlider,   highLabel,   "HIGH");
    configureKnob (outputSlider, outputLabel, "OUTPUT");

    addAndMakeVisible (cabSimButton);

    auto& apvts = audioProcessor.apvts;
    gateAtt   = std::make_unique<SliderAttachment> (apvts, "gate",   gateSlider);
    tightAtt  = std::make_unique<SliderAttachment> (apvts, "tight",  tightSlider);
    driveAtt  = std::make_unique<SliderAttachment> (apvts, "drive",  driveSlider);
    lowAtt    = std::make_unique<SliderAttachment> (apvts, "low",    lowSlider);
    midAtt    = std::make_unique<SliderAttachment> (apvts, "mid",    midSlider);
    highAtt   = std::make_unique<SliderAttachment> (apvts, "high",   highSlider);
    outputAtt = std::make_unique<SliderAttachment> (apvts, "output", outputSlider);
    cabSimAtt = std::make_unique<ButtonAttachment> (apvts, "cabSim", cabSimButton);

    setSize (620, 340);
}

IronAcousticAudioProcessorEditor::~IronAcousticAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void IronAcousticAudioProcessorEditor::configureKnob (juce::Slider& slider, juce::Label& label,
                                                      const juce::String& title)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 68, 20);
    addAndMakeVisible (slider);

    label.setText (title, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    label.setColour (juce::Label::textColourId, juce::Colour (0xffb8b8c0));
    addAndMakeVisible (label);
}

void IronAcousticAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff121215));

    // Top crimson accent bar
    g.setColour (juce::Colour (0xffff3b30));
    g.fillRect (0, 0, getWidth(), 4);

    // Header
    g.setColour (juce::Colour (0xfff2f2f5));
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("IRON ACOUSTIC", 24, 16, 260, 28, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff888892));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("HIGH-GAIN ACOUSTIC DISTORTION", 24, 42, 260, 16, juce::Justification::centredLeft);

    // Subtle divider between top row (Input/Drive) and bottom row (Tone/Out)
    g.setColour (juce::Colour (0xff25252b));
    g.drawHorizontalLine (194, 24.0f, static_cast<float> (getWidth() - 24));
}

void IronAcousticAudioProcessorEditor::resized()
{
    cabSimButton.setBounds (getWidth() - 150, 20, 126, 28);

    auto placeKnob = [] (juce::Slider& s, juce::Label& l, int x, int y, int w, int h)
    {
        l.setBounds (x, y, w, 18);
        s.setBounds (x, y + 18, w, h - 18);
    };

    // Top Row: Gate, Tight, Drive
    const int topY = 70;
    placeKnob (gateSlider,  gateLabel,  60,  topY, 130, 114);
    placeKnob (tightSlider, tightLabel, 245, topY, 130, 114);
    placeKnob (driveSlider, driveLabel, 430, topY, 130, 114);

    // Bottom Row: Low, Mid, High, Output
    const int botY = 208;
    const int colW = 135;
    placeKnob (lowSlider,    lowLabel,    35,             botY, colW, 114);
    placeKnob (midSlider,    midLabel,    35 + colW,      botY, colW, 114);
    placeKnob (highSlider,   highLabel,   35 + colW * 2,  botY, colW, 114);
    placeKnob (outputSlider, outputLabel, 35 + colW * 3,  botY, colW, 114);
}