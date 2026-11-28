#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

struct AnalyzerFifo
{
    static constexpr int capacity = 16384;

    juce::AbstractFifo fifo { capacity };
    std::array<float, capacity> pre  {};
    std::array<float, capacity> post {};

    void pushBlock (const float* preSrc, const float* postSrc, int numSamples) noexcept
    {
        if (numSamples <= 0)
            return;

        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        fifo.prepareToWrite (numSamples, start1, size1, start2, size2);

        if (size1 > 0)
        {
            std::copy_n (preSrc,  size1, pre.begin()  + start1);
            std::copy_n (postSrc, size1, post.begin() + start1);
        }
        if (size2 > 0)
        {
            std::copy_n (preSrc  + size1, size2, pre.begin()  + start2);
            std::copy_n (postSrc + size1, size2, post.begin() + start2);
        }

        fifo.finishedWrite (size1 + size2);
    }

    int pullSamples (float* preDst, float* postDst, int maxSamples) noexcept
    {
        const int available = juce::jmin (fifo.getNumReady(), maxSamples);
        if (available <= 0)
            return 0;

        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        fifo.prepareToRead (available, start1, size1, start2, size2);

        if (size1 > 0)
        {
            std::copy_n (pre.begin()  + start1, size1, preDst);
            std::copy_n (post.begin() + start1, size1, postDst);
        }
        if (size2 > 0)
        {
            std::copy_n (pre.begin()  + start2, size2, preDst  + size1);
            std::copy_n (post.begin() + start2, size2, postDst + size1);
        }

        fifo.finishedRead (size1 + size2);
        return size1 + size2;
    }

    void reset() noexcept { fifo.reset(); }
};

struct FactoryPreset
{
    const char* name;
    float inputGain;
    float output;
    float gate;
    float comp;
    float tremolo;
    float clipper;
    float drive;
    float low;
    float loMid;
    float hiMid;
    float high;
    bool  cabSim;
    float dark;
    float noisy;
    float sludge;
    float harsh;
    float cold;
    float overlord;
};

class FSDistortion1AudioProcessor : public juce::AudioProcessor
{
public:
    FSDistortion1AudioProcessor();
    ~FSDistortion1AudioProcessor() override = default;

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
    double getTailLengthSeconds() const override { return 0.25; }

    // FabFilter-style Factory Presets + Host Program Support
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    const std::vector<FactoryPreset>& getFactoryPresets() const noexcept { return factoryPresets; }
    void applyPreset (int index);

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Standalone Audio Test Player helpers (inactive inside VST3)
    bool isStandalone() const noexcept { return wrapperType == wrapperType_Standalone; }
    bool loadTestAudioFile (const juce::File& file);
    bool tryAutoLoadLastTestAudio();
    void setTestAudioPlaying (bool shouldPlay) noexcept { testAudioPlaying.store (shouldPlay); }
    bool isTestAudioPlaying() const noexcept { return testAudioPlaying.load(); }
    bool hasTestAudioLoaded() const noexcept { return testAudioLoaded.load(); }
    juce::String getLoadedTestAudioName() const;

    AnalyzerFifo& getAnalyzerFifo() noexcept { return analyzerFifo; }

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

    struct MultiOctaveSubState
    {
        float lp = 0.0f;
        float prevLp = 0.0f;
        float sub1Sign = 1.0f;
        float sub2Sign = 1.0f;
        float env = 0.0f;
        float sub1Lp = 0.0f;
        float sub2Lp = 0.0f;

        void process (float x, float lpCoeff, float envAtt, float envRel,
                      float& outSub1, float& outSub2) noexcept
        {
            const float absX = std::abs (x);
            env += (absX > env ? envAtt : envRel) * (absX - env);

            lp += lpCoeff * (x - lp);
            if (prevLp <= 0.0f && lp > 0.0f)
            {
                sub1Sign = -sub1Sign;
                if (sub1Sign > 0.0f)
                    sub2Sign = -sub2Sign;
            }
            prevLp = lp;

            sub1Lp += lpCoeff * (sub1Sign * env - sub1Lp);
            sub2Lp += (lpCoeff * 0.65f) * (sub2Sign * env - sub2Lp);

            outSub1 = sub1Lp;
            outSub2 = sub2Lp;
        }
    };

    struct NoiseState
    {
        uint32_t seed = 0x12345678u;
        float pinkState = 0.0f;

        float nextWhite() noexcept
        {
            uint32_t x = seed;
            x ^= x << 13;
            x ^= x >> 17;
            x ^= x << 5;
            seed = x;
            return static_cast<float> (static_cast<int32_t> (x)) * (1.0f / 2147483648.0f);
        }

        float nextColored() noexcept
        {
            const float w = nextWhite();
            pinkState = 0.82f * pinkState + 0.18f * w;
            return pinkState * 2.6f + w * 0.35f;
        }
    };

    static std::vector<FactoryPreset> buildFactoryPresets();
    static juce::File getTestAudioPrefsFile();

    void updateFilters (float lowDb, float loMidDb, float hiMidDb, float highDb,
                        float dark, float sludge, float harsh, float cold);

    std::vector<FactoryPreset> factoryPresets;
    std::atomic<int> currentPresetIndex { 0 };

    double currentSampleRate = 44100.0;

    // 1. Gate & Pre-Compressor
    juce::dsp::NoiseGate<float> noiseGate;
    juce::dsp::Compressor<float> preCompressor;
    juce::AudioBuffer<float> compDryBuffer;

    // 2. Pre-Distortion Acoustic Tamer
    FilterDuplicator preHPF;
    FilterDuplicator preMidPush;
    FilterDuplicator preFizzCut;

    // 3. 4x Oversampler + Distortion States
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    std::vector<DCBlockerState> dcBlockStage1;
    std::vector<DCBlockerState> dcBlockStage2;
    std::vector<float> sludgeEnv;

    // 4. Tone Mutations
    std::vector<MultiOctaveSubState> darkSubStates;
    std::vector<NoiseState> noiseStates;
    std::vector<std::vector<float>> coldDelayBuffers;
    std::vector<int> coldWritePos;
    int coldDelaySize = 1024;
    double coldRingPhase = 0.0;

    FilterDuplicator darkLPF;
    FilterDuplicator sludgeMidBloom;
    FilterDuplicator harshChainsaw;
    FilterDuplicator harshBite;
    FilterDuplicator coldScoop;
    FilterDuplicator coldIceShelf;

    // 5. Tremolo LFO
    double tremoloPhase = 0.0;

    // 6. Overlord Epic Parallel Wall (Multi-Octaves + Stereo Chorus + Widening Delay + Crisp Highs/Tight Lows)
    std::vector<MultiOctaveSubState> overlordSubStates;
    std::vector<DCBlockerState> overlordOctUpDC;
    std::vector<std::vector<float>> overlordChorusBuffers;
    std::vector<int> overlordChorusWritePos;
    int overlordChorusSize = 2048;
    double overlordLfoPhaseL = 0.0;
    double overlordLfoPhaseR = 1.5707963;

    std::vector<std::vector<float>> overlordDelayBuffers;
    std::vector<int> overlordDelayWritePos;
    std::vector<float> overlordDelayDamp;
    int overlordDelaySize = 8192;

    juce::AudioBuffer<float> overlordSubBuffer;
    juce::AudioBuffer<float> overlordWetBuffer;
    FilterDuplicator overlordHPF;
    FilterDuplicator overlordLowShelf;
    FilterDuplicator overlordHighShelf;

    // 7. Post-Distortion 4-Band Tone Stack
    FilterDuplicator postLow;
    FilterDuplicator postLoMid;
    FilterDuplicator postHiMid;
    FilterDuplicator postHigh;

    // 8. Built-In 4x12 Cabinet Emulation
    FilterDuplicator cabHPF;
    FilterDuplicator cabThump;
    FilterDuplicator cabFizzNotch;
    FilterDuplicator cabLPF1;
    FilterDuplicator cabLPF2;

    // Cached filter parameters
    float lastAutoHPF  = -1.0f;
    float lastLowDb    = -999.0f;
    float lastLoMidDb  = -999.0f;
    float lastHiMidDb  = -999.0f;
    float lastHighDb   = -999.0f;
    float lastDark     = -1.0f;
    float lastSludge   = -1.0f;
    float lastHarsh    = -1.0f;
    float lastCold     = -1.0f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedInputGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         smoothedDrive;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedOutputGain;

    // Real-Time Analyzer Bridge
    AnalyzerFifo analyzerFifo;
    std::vector<float> analyzerPreScratch;
    std::vector<float> analyzerPostScratch;

    // Standalone Audio Test Player state
    mutable juce::SpinLock testAudioLock;
    juce::AudioBuffer<float> testAudioBuffer;
    double testAudioSampleRate = 44100.0;
    double testAudioPlayhead   = 0.0;
    juce::String loadedTestAudioName;
    std::atomic<bool> testAudioLoaded  { false };
    std::atomic<bool> testAudioPlaying { false };
    bool hasAttemptedAutoLoad = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FSDistortion1AudioProcessor)
};