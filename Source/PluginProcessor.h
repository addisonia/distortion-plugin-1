#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <memory>
#include <vector>

class IronAcousticAudioProcessor : public juce::AudioProcessor
{
public:
    IronAcousticAudioProcessor();
    ~IronAcousticAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    using FilterDuplicator = juce::dsp::ProcessorDuplicator<
        juce::dsp::IIR::Filter<float>,
        juce::dsp::IIR::Coefficients<float>>;

    struct DCBlockerState
    {
        float x1 = 0.0f;
        float y1 = 0.0f;

        float process (float x) noexcept
        {
            const float y = x - x1 + 0.995f * y1;
            x1 = x;
            y1 = y;
            return y;
        }
    };

    void updateFilters (float tightFreq, float lowDb, float midDb, float highDb);

    double currentSampleRate = 44100.0;

    // 1. Input Gate
    juce::dsp::NoiseGate<float> noiseGate;

    // 2. Pre-Distortion Acoustic Tamer
    FilterDuplicator preHPF;
    FilterDuplicator preMidPush;
    FilterDuplicator preFizzCut;

    // 3. 4x Oversampler + Cascaded DC Blockers
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    std::vector<DCBlockerState> dcBlockStage1;
    std::vector<DCBlockerState> dcBlockStage2;

    // 4. Post-Distortion 3-Band Tone Stack
    FilterDuplicator postLow;
    FilterDuplicator postMid;
    FilterDuplicator postHigh;

    // 5. Built-In 4x12 Cabinet Emulation
    FilterDuplicator cabHPF;
    FilterDuplicator cabThump;
    FilterDuplicator cabFizzNotch;
    FilterDuplicator cabLPF1;
    FilterDuplicator cabLPF2;

    // Cached parameters to avoid rebuilding filter coefficients every block
    float lastTightFreq = -1.0f;
    float lastLowDb     = -999.0f;
    float lastMidDb     = -999.0f;
    float lastHighDb    = -999.0f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDrive;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedOutputGain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (IronAcousticAudioProcessor)
};