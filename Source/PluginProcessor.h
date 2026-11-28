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
    const char* category; // "", "Light", "Heavy", "Unique Tones", "Effects"
    const char* name;

    float gate;
    float gateKnee;
    float gateAttack;
    float gateRelease;

    float comp;
    float compRatio;
    float compAttack;
    float compRelease;

    float tremolo;
    float tremSpeed;
    bool  tremPan;

    float clipper;
    float clipSoftness;
    float clipWarmth;

    float drive;
    int   driveMode; // 0 = SOFT, 1 = CRUNCH, 2 = DESTROY

    int   ampModel;  // 0 = OFF, 1 = IRON 4x12, 2 = RECTO DUAL, 3 = BRIT PLEXI, 4 = DOOM 2x15, 5 = FROST COMBO
    int   eqMode;    // 0 = 3-BAND, 1 = 4-BAND, 2 = 5-BAND, 3 = 7-BAND, 4 = 9-BAND
    std::array<float, 9> eqBands;

    float dark;
    float noisy;
    float sludge;
    float harsh;
    float cold;
    float resonate;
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
    double getTailLengthSeconds() const override { return 0.5; }

    // FabFilter-Style Factory Presets (preserves IN, OUT, VOL, and STEREO/MONO)
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    const std::vector<FactoryPreset>& getFactoryPresets() const noexcept { return factoryPresets; }
    void applyPreset (int index);

    static int getNumBandsForEqMode (int eqMode) noexcept;
    static const char* getEqBandLabel (int eqMode, int bandIndex) noexcept;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Standalone Audio Test Player + Timeline Scrubbing (inactive inside VST3)
    bool isStandalone() const noexcept { return wrapperType == wrapperType_Standalone; }
    bool loadTestAudioFile (const juce::File& file);
    bool tryAutoLoadLastTestAudio();
    void setTestAudioPlaying (bool shouldPlay) noexcept { testAudioPlaying.store (shouldPlay); }
    bool isTestAudioPlaying() const noexcept { return testAudioPlaying.load(); }
    bool hasTestAudioLoaded() const noexcept { return testAudioLoaded.load(); }
    juce::String getLoadedTestAudioName() const;

    void seekTestAudioNormalized (double normalizedPos) noexcept;
    double getTestAudioPositionNormalized() const noexcept { return testAudioPosNorm.load(); }
    double getTestAudioDurationSeconds() const noexcept    { return testAudioDurationSec.load(); }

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

    void updateFilters (int eqMode, const std::array<float, 9>& eqDb, int ampModel,
                        float dark, float sludge, float harsh, float cold);

    std::vector<FactoryPreset> factoryPresets;
    std::atomic<int> currentPresetIndex { 0 };

    double currentSampleRate = 44100.0;

    // 1. Custom Stereo-Linked Soft-Knee Noise Gate & Pre-Compressor
    float gateEnvState  = 0.0f;
    float gateGainState = 1.0f;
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

    // 5. Tremolo / Auto-Pan LFO
    double tremoloPhase = 0.0;

    // Shared clean-tracked multi-octave buffers (feeds Resonate & Overlord)
    std::vector<MultiOctaveSubState> octSubStates;
    juce::AudioBuffer<float> subOct1Buffer;
    juce::AudioBuffer<float> subOct2Buffer;

    // 6a. RESONATE
    std::vector<DCBlockerState> resOctUpDC;
    std::vector<std::vector<float>> resChorusBuffers;
    std::vector<int> resChorusWritePos;
    int resChorusSize = 2048;
    double resLfoPhaseL = 0.0;
    double resLfoPhaseR = 1.5707963;

    std::vector<std::vector<float>> resDelayBuffers;
    std::vector<int> resDelayWritePos;
    std::vector<float> resDelayDamp;
    int resDelaySize = 8192;

    juce::AudioBuffer<float> resWetBuffer;
    FilterDuplicator resHPF;
    FilterDuplicator resLowShelf;
    FilterDuplicator resHighShelf;

    // 6b. OVERLORD (Massive Guitar Orchestra)
    std::vector<DCBlockerState> ovlOctUpDC;
    std::vector<std::vector<float>> ovlEnsBuffers;
    std::vector<int> ovlEnsWritePos;
    int ovlEnsSize = 4096;
    std::array<double, 4> ovlLfoPhases { 0.0, 1.5707963, 3.1415926, 4.7123889 };

    std::vector<std::vector<float>> ovlDelayBuffers;
    std::vector<int> ovlDelayWritePos;
    std::vector<float> ovlDelayDamp;
    int ovlDelaySize = 24576;

    juce::AudioBuffer<float> ovlWetBuffer;
    FilterDuplicator ovlHPF;
    FilterDuplicator ovlLowShelf;
    FilterDuplicator ovlMidScoop;
    FilterDuplicator ovlHighShelf;

    // 7. Clipper Warmth States
    std::vector<DCBlockerState> clipWarmDC;
    std::vector<float> clipWarmLP;

    // 8. Dynamic 3 / 4 / 5 / 7 / 9-Band EQ Adjuster
    std::array<FilterDuplicator, 9> eqFilters;

    // 9. 5-Model Amp / Cab Voicing Engine
    FilterDuplicator ampHPF;
    FilterDuplicator ampPeak1;
    FilterDuplicator ampPeak2;
    FilterDuplicator ampLPF1;
    FilterDuplicator ampLPF2;

    // Cached filter parameters
    float lastAutoHPF = -1.0f;
    int   lastEqMode  = -1;
    std::array<float, 9> lastEqDb {};
    int   lastAmpModel = -1;
    float lastDark     = -1.0f;
    float lastSludge   = -1.0f;
    float lastHarsh    = -1.0f;
    float lastCold     = -1.0f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedInputGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         smoothedDrive;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedOutputGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>         smoothedMasterVol;

    // Real-Time Analyzer Bridge
    AnalyzerFifo analyzerFifo;
    std::vector<float> analyzerPreScratch;
    std::vector<float> analyzerPostScratch;

    // Standalone Audio Test Player + Timeline State
    mutable juce::SpinLock testAudioLock;
    juce::AudioBuffer<float> testAudioBuffer;
    double testAudioSampleRate = 44100.0;
    double testAudioPlayhead   = 0.0;
    juce::String loadedTestAudioName;
    std::atomic<bool>   testAudioLoaded       { false };
    std::atomic<bool>   testAudioPlaying      { false };
    std::atomic<double> testAudioPosNorm      { 0.0 };
    std::atomic<double> testAudioDurationSec  { 0.0 };
    std::atomic<double> pendingSeekNormalized { -1.0 };
    bool hasAttemptedAutoLoad = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FSDistortion1AudioProcessor)
};