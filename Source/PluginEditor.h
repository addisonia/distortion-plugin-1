#pragma once

#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <memory>

class MetalLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MetalLookAndFeel();

    static juce::Typeface::Ptr getEmbeddedTechTypeface();
    static juce::Font makeTechFont (float height, bool bold = false);
    static juce::Font makeNumberFont (float height);

    juce::Font getLabelFont (juce::Label& label) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Label* createSliderTextBox (juce::Slider& slider) override;

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           const juce::Slider::SliderStyle style, juce::Slider& slider) override;
};

class EqSelectorLookAndFeel : public MetalLookAndFeel
{
public:
    EqSelectorLookAndFeel();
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
    static constexpr int fftSize   = 1 << fftOrder;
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

class FSDistortion1AudioProcessorEditor : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit FSDistortion1AudioProcessorEditor (FSDistortion1AudioProcessor&);
    ~FSDistortion1AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    void timerCallback() override;
    void populatePresetMenu();
    void configureKnob (juce::Slider& slider, juce::Label& label,
                        const juce::String& title, juce::Colour accentColour,
                        bool bipolar = false, bool heroDrive = false, bool colorFade = false);
    void configureMicroFader (juce::Slider& slider, juce::Label& label,
                              const juce::String& title, juce::Colour accentColour);
    void configureMiniIOKnob (juce::Slider& slider, juce::Label& label,
                              const juce::String& title, juce::Colour accentColour,
                              bool bipolar);
    void selectPresetByIndex (int index);
    void updateDriveModeButtons (int mode);
    void updateTremPanButtons (bool isPan);
    void updateStereoMonoButtons (bool isMono);
    void updateEqBandLayout (int eqMode);
    static juce::String formatTimeMMSS (double seconds);

    FSDistortion1AudioProcessor& audioProcessor;
    MetalLookAndFeel      metalLookAndFeel;
    EqSelectorLookAndFeel eqSelectorLookAndFeel;

    // Header: Centered Foldered Preset Selector + 5-Model Amp Dropdown
    juce::TextButton prevPresetButton { "<" };
    juce::ComboBox   presetComboBox;
    juce::TextButton nextPresetButton { ">" };
    juce::Label      ampLabel;
    juce::ComboBox   ampComboBox;

    // Tall High-Detail Pro-Q 3 Style Analyzer
    ProSpectrumAnalyzer analyzer;

    // Row 1 Main Knobs
    juce::Slider gateSlider, compSlider, tremoloSlider, clipperSlider, driveSlider;
    juce::Label  gateLabel,  compLabel,  tremoloLabel,  clipperLabel,  driveLabel;

    // Row 1 Clean Horizontal Micro-Fader Sub-Options
    juce::Slider gateKneeSlider, gateAttSlider, gateRelSlider;
    juce::Label  gateKneeLabel,  gateAttLabel,  gateRelLabel;

    juce::Slider compRatioSlider, compAttSlider, compRelSlider;
    juce::Label  compRatioLabel,  compAttLabel,  compRelLabel;

    juce::Slider     tremSpeedSlider;
    juce::Label      tremSpeedLabel;
    juce::TextButton tremModeBtn { "TREM" };
    juce::TextButton panModeBtn  { "PAN" };

    juce::Slider clipSoftSlider, clipWarmSlider;
    juce::Label  clipSoftLabel,  clipWarmLabel;

    // 3-Way Drive Character Buttons (SOFT / CRUNCH / DESTROY)
    juce::TextButton driveSoftBtn    { "SOFT" };
    juce::TextButton driveCrunchBtn  { "CRUNCH" };
    juce::TextButton driveDestroyBtn { "DESTROY" };

    // Row 2: Dynamic 3 / 4 / 5 / 7 / 9-Band EQ Adjuster
    juce::ComboBox eqModeComboBox;
    std::array<juce::Slider, 9> eqSliders;
    std::array<juce::Label,  9> eqLabels;
    int activeEqMode = 1;

    // Row 3: Tone Mutations (Color-Fading Dials)
    juce::Slider darkSlider, noisySlider, sludgeSlider, harshSlider, coldSlider, resonateSlider, overlordSlider;
    juce::Label  darkLabel,  noisyLabel,  sludgeLabel,  harshLabel,  coldLabel,  resonateLabel,  overlordLabel;

    // Bottom Footer: STEREO / MONO Toggle + I/O + Overall Master Volume
    juce::TextButton stereoBtn { "STEREO" };
    juce::TextButton monoBtn   { "MONO" };
    juce::Slider     inputGainSlider, outputGainSlider, masterVolSlider;
    juce::Label      inputGainLabel,  outputGainLabel,  masterVolLabel;

    // Standalone Audio Player + Scrubbable Timeline Bar
    juce::TextButton loadAudioButton { "LOAD" };
    juce::TextButton playAudioButton { "PLAY" };
    juce::Slider     timelineSlider;
    juce::Label      timeReadoutLabel;
    juce::Label      audioFileLabel;
    std::unique_ptr<juce::FileChooser> audioFileChooser;
    bool isScrubbingTimeline       = false;
    bool updatingTimelineFromTimer = false;

    // APVTS Attachments (MUST remain declared AFTER all UI components)
    std::unique_ptr<SliderAttachment> inputGainAtt, outputGainAtt, masterVolAtt;
    std::unique_ptr<juce::ParameterAttachment> monoModeAtt;
    std::unique_ptr<SliderAttachment> gateAtt, gateKneeAtt, gateAttTimeAtt, gateRelTimeAtt;
    std::unique_ptr<SliderAttachment> compAtt, compRatioAtt, compAttTimeAtt, compRelTimeAtt;
    std::unique_ptr<SliderAttachment> tremoloAtt, tremSpeedAtt;
    std::unique_ptr<juce::ParameterAttachment> tremPanAtt;
    std::unique_ptr<SliderAttachment> clipperAtt, clipSoftAtt, clipWarmAtt;
    std::unique_ptr<SliderAttachment> driveAtt;
    std::unique_ptr<juce::ParameterAttachment> driveModeAtt;
    std::unique_ptr<ComboBoxAttachment> ampModelAtt;
    std::unique_ptr<juce::ParameterAttachment> eqModeAtt;
    std::array<std::unique_ptr<SliderAttachment>, 9> eqAtts;
    std::unique_ptr<SliderAttachment> darkAtt, noisyAtt, sludgeAtt, harshAtt, coldAtt, resonateAtt, overlordAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FSDistortion1AudioProcessorEditor)
};