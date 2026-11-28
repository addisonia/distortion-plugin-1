#pragma once

#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <memory>

class MetalLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MetalLookAndFeel();
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;
};

class ProSpectrumAnalyzer : public juce::Component, private juce::Timer
{
public:
    explicit ProSpectrumAnalyzer (FSDistortion1AudioProcessor& p);
    ~ProSpectrumAnalyzer() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;

private:
    void timerCallback() override;
    void computeSpectrum (const std::array<float, 4096>& timeBuf,
                          std::array<float, 320>& smoothedDb,
                          std::array<float, 320>* peakHoldDb);

    static juce::String freqToNoteName (float freqHz);

    static constexpr int fftOrder  = 12;
    static constexpr int fftSize   = 1 << fftOrder; // 4096-point high-detail FFT
    static constexpr int numPoints = 320;

    FSDistortion1AudioProcessor& processor;
    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { fftSize, juce::dsp::WindowingFunction<float>::hann };

    std::array<float, fftSize>     preTimeBuf  {};
    std::array<float, fftSize>     postTimeBuf {};
    std::array<float, fftSize * 2> fftData     {};
    std::array<float, 8192>        pullPre     {};
    std::array<float, 8192>        pullPost    {};

    std::array<float, numPoints> preSpectrumDb  {};
    std::array<float, numPoints> postSpectrumDb {};
    std::array<float, numPoints> postPeakDb     {};

    bool showWaveform = false;
    bool mouseInside  = false;
    juce::Point<float> hoverPos;
    juce::TextButton modeToggleButton { "SPEC" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ProSpectrumAnalyzer)
};

class FSDistortion1AudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit FSDistortion1AudioProcessorEditor (FSDistortion1AudioProcessor&);
    ~FSDistortion1AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void configureKnob (juce::Slider& slider, juce::Label& label,
                        const juce::String& title, juce::Colour accentColour,
                        bool bipolar = false, bool heroDrive = false);
    void configureMiniIOKnob (juce::Slider& slider, juce::Label& label,
                              const juce::String& title, juce::Colour accentColour);
    void selectPresetByIndex (int index);

    FSDistortion1AudioProcessor& audioProcessor;
    MetalLookAndFeel metalLookAndFeel;

    // Header FabFilter-Style Preset Selector + Cab Toggle
    juce::TextButton prevPresetButton { "<" };
    juce::ComboBox   presetComboBox;
    juce::TextButton nextPresetButton { ">" };
    juce::ToggleButton cabSimButton { "4x12 CAB SIM" };

    // Tall High-Detail Pro-Q 3 Style Analyzer
    ProSpectrumAnalyzer analyzer;

    // Row 1: Gate, Comp, Tremolo, Clip + Far-Right Hero Drive
    juce::Slider gateSlider, compSlider, tremoloSlider, clipperSlider, driveSlider;
    juce::Label  gateLabel,  compLabel,  tremoloLabel,  clipperLabel,  driveLabel;

    // Row 2: 4-Band EQ
    juce::Slider lowSlider, loMidSlider, hiMidSlider, highSlider;
    juce::Label  lowLabel,  loMidLabel,  hiMidLabel,  highLabel;

    // Row 3: Tone Mutations + Overlord
    juce::Slider darkSlider, noisySlider, sludgeSlider, harshSlider, coldSlider, overlordSlider;
    juce::Label  darkLabel,  noisyLabel,  sludgeLabel,  harshLabel,  coldLabel,  overlordLabel;

    // Bottom-Right FabFilter-Style Input & Output Gain Knobs
    juce::Slider inputGainSlider, outputGainSlider;
    juce::Label  inputGainLabel,  outputGainLabel;

    // Bottom-Left Standalone Audio Test Player (WAV / MP3 / FLAC / AIFF)
    juce::TextButton loadAudioButton { "LOAD AUDIO" };
    juce::TextButton playAudioButton { "PLAY" };
    juce::Label      audioFileLabel;
    std::unique_ptr<juce::FileChooser> audioFileChooser;

    // APVTS Attachments (MUST stay below all UI widgets)
    std::unique_ptr<SliderAttachment> inputGainAtt, outputGainAtt;
    std::unique_ptr<SliderAttachment> gateAtt, compAtt, tremoloAtt, clipperAtt, driveAtt;
    std::unique_ptr<SliderAttachment> lowAtt, loMidAtt, hiMidAtt, highAtt;
    std::unique_ptr<SliderAttachment> darkAtt, noisyAtt, sludgeAtt, harshAtt, coldAtt, overlordAtt;
    std::unique_ptr<ButtonAttachment> cabSimAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FSDistortion1AudioProcessorEditor)
};