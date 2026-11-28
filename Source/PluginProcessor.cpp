#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

FSDistortion1AudioProcessor::FSDistortion1AudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout()),
      factoryPresets (buildFactoryPresets())
{
}

std::vector<FactoryPreset> FSDistortion1AudioProcessor::buildFactoryPresets()
{
    // name, in, out, gate, comp, trem, clip, drive, low, loMid, hiMid, high, cab, dark, noisy, sludge, harsh, cold, overlord
    return {
        { "Default (Acoustic Metal)",  0.0f, -4.0f, -52.0f, 15.0f,  0.0f,  0.0f, 78.0f,  2.5f, -2.5f,  1.5f,  2.5f, true,   0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },
        { "Blank Template (Init)",     0.0f,  0.0f, -80.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f, false,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },
        { "Overlord Cathedral Wall",   2.0f, -5.5f, -48.0f, 35.0f,  0.0f, 20.0f, 82.0f,  1.5f, -3.0f,  2.5f,  3.5f, true,  10.0f,  0.0f,  0.0f, 15.0f, 15.0f, 75.0f },
        { "Modern Djent Chug",         3.0f, -4.5f, -40.0f, 45.0f,  0.0f, 40.0f, 84.0f,  2.0f, -5.0f,  4.5f,  3.0f, true,   0.0f,  0.0f,  0.0f, 22.0f,  0.0f, 15.0f },
        { "Swedish Chainsaw HM-2",     4.0f, -5.5f, -45.0f, 25.0f,  0.0f, 35.0f, 92.0f,  4.0f, -1.5f,  5.5f,  4.5f, true,   0.0f, 18.0f, 12.0f, 82.0f,  0.0f,  0.0f },
        { "Cavernous Doom Sludge",     2.0f, -5.0f, -56.0f, 40.0f,  0.0f, 25.0f, 88.0f,  3.5f,  3.0f, -2.5f, -2.0f, true,  48.0f, 15.0f, 80.0f,  0.0f,  0.0f, 40.0f },
        { "Frostbitten Black Metal",   3.0f, -5.0f, -50.0f, 20.0f,  0.0f, 30.0f, 90.0f, -4.0f, -5.5f,  3.5f,  6.0f, true,   0.0f, 42.0f,  0.0f, 45.0f, 78.0f, 30.0f },
        { "Industrial Stutter Trem",   2.0f, -4.5f, -44.0f, 50.0f, 68.0f, 45.0f, 85.0f,  2.0f, -4.0f,  3.0f,  4.0f, true,   0.0f, 10.0f,  0.0f, 35.0f, 35.0f, 55.0f },
        { "Lo-Fi Broken Amp",          1.0f, -4.0f, -62.0f, 60.0f, 18.0f, 55.0f, 72.0f, -2.5f,  4.0f,  2.0f, -3.5f, true,  30.0f, 75.0f, 45.0f, 20.0f,  0.0f,  0.0f },
        { "Acoustic Fuzz Monster",     4.0f, -6.0f, -50.0f, 30.0f,  0.0f, 65.0f, 96.0f,  3.0f,  1.0f, -1.5f,  1.5f, true,  35.0f, 22.0f, 62.0f, 30.0f,  0.0f, 48.0f }
    };
}

juce::AudioProcessorValueTreeState::ParameterLayout FSDistortion1AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // FabFilter-Style Input & Output Gains
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "inputGain", 1 }, "Input Gain",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output", 1 }, "Output Gain",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), -4.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    // Top Row: Dynamics, Tremolo, Clipper & Hero Drive
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "gate", 1 }, "Gate",
        juce::NormalisableRange<float> (-80.0f, -10.0f, 0.5f), -52.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "comp", 1 }, "Compressor",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 15.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tremolo", 1 }, "Tremolo",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "clipper", 1 }, "Clipper",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "drive", 1 }, "Drive",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 78.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    // 4-Band Metal Tone Stack
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "low", 1 }, "Low",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 2.5f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "loMid", 1 }, "Lower Mid",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), -2.5f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "hiMid", 1 }, "Upper Mid",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 1.5f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "high", 1 }, "High",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 2.5f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "cabSim", 1 }, "Cab Sim", true));

    // Tone Mutations + Overlord
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "dark", 1 }, "Dark",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "noisy", 1 }, "Noisy",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sludge", 1 }, "Sludge",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "harsh", 1 }, "Harsh",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "cold", 1 }, "Cold",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "overlord", 1 }, "Overlord",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    return { params.begin(), params.end() };
}

int FSDistortion1AudioProcessor::getNumPrograms()
{
    return static_cast<int> (factoryPresets.size());
}

int FSDistortion1AudioProcessor::getCurrentProgram()
{
    return currentPresetIndex.load();
}

void FSDistortion1AudioProcessor::setCurrentProgram (int index)
{
    applyPreset (index);
}

const juce::String FSDistortion1AudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < static_cast<int> (factoryPresets.size()))
        return factoryPresets[static_cast<size_t> (index)].name;
    return {};
}

void FSDistortion1AudioProcessor::applyPreset (int index)
{
    if (index < 0 || index >= static_cast<int> (factoryPresets.size()))
        return;

    currentPresetIndex.store (index);
    const auto& p = factoryPresets[static_cast<size_t> (index)];

    auto setParam = [this] (const char* paramID, float value)
    {
        if (auto* param = apvts.getParameter (paramID))
        {
            const float norm = param->convertTo0to1 (value);
            param->beginChangeGesture();
            param->setValueNotifyingHost (norm);
            param->endChangeGesture();
        }
    };

    setParam ("inputGain", p.inputGain);
    setParam ("output",    p.output);
    setParam ("gate",      p.gate);
    setParam ("comp",      p.comp);
    setParam ("tremolo",   p.tremolo);
    setParam ("clipper",   p.clipper);
    setParam ("drive",     p.drive);
    setParam ("low",       p.low);
    setParam ("loMid",     p.loMid);
    setParam ("hiMid",     p.hiMid);
    setParam ("high",      p.high);
    setParam ("cabSim",    p.cabSim ? 1.0f : 0.0f);
    setParam ("dark",      p.dark);
    setParam ("noisy",     p.noisy);
    setParam ("sludge",    p.sludge);
    setParam ("harsh",     p.harsh);
    setParam ("cold",      p.cold);
    setParam ("overlord",  p.overlord);
}

juce::File FSDistortion1AudioProcessor::getTestAudioPrefsFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("FS_DISTORTION_1_last_test_audio.txt");
}

bool FSDistortion1AudioProcessor::loadTestAudioFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;

    const int numChannels = juce::jlimit (1, 2, static_cast<int> (reader->numChannels));
    const int maxSamples  = static_cast<int> (reader->sampleRate * 180.0);
    const int numSamples  = static_cast<int> (juce::jmin<juce::int64> (reader->lengthInSamples, maxSamples));

    juce::AudioBuffer<float> tempBuffer (numChannels, numSamples);
    reader->read (&tempBuffer, 0, numSamples, 0, true, numChannels > 1);

    {
        const juce::SpinLock::ScopedLockType lock (testAudioLock);
        testAudioBuffer     = std::move (tempBuffer);
        testAudioSampleRate = reader->sampleRate;
        testAudioPlayhead   = 0.0;
        loadedTestAudioName = file.getFileName();
    }

    testAudioLoaded.store (true);
    getTestAudioPrefsFile().replaceWithText (file.getFullPathName());
    return true;
}

bool FSDistortion1AudioProcessor::tryAutoLoadLastTestAudio()
{
    if (! isStandalone() || hasAttemptedAutoLoad)
        return testAudioLoaded.load();

    hasAttemptedAutoLoad = true;
    const auto prefsFile = getTestAudioPrefsFile();
    if (prefsFile.existsAsFile())
    {
        const auto savedPath = prefsFile.loadFileAsString().trim();
        if (savedPath.isNotEmpty())
            return loadTestAudioFile (juce::File (savedPath));
    }
    return false;
}

juce::String FSDistortion1AudioProcessor::getLoadedTestAudioName() const
{
    const juce::SpinLock::ScopedLockType lock (testAudioLock);
    return loadedTestAudioName;
}

bool FSDistortion1AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    if (mainOut != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void FSDistortion1AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    const auto numChannels = static_cast<juce::uint32> (juce::jmax (1, getTotalNumOutputChannels()));
    const int  safeBlock   = juce::jmax (64, samplesPerBlock);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (safeBlock);
    spec.numChannels      = numChannels;

    // Gate & Pre-Compressor
    noiseGate.prepare (spec);
    noiseGate.setRatio (12.0f);
    noiseGate.setAttack (1.5f);
    noiseGate.setRelease (75.0f);

    preCompressor.prepare (spec);
    preCompressor.setAttack (7.0f);
    preCompressor.setRelease (85.0f);
    compDryBuffer.setSize (static_cast<int> (numChannels), safeBlock * 2, false, true, true);

    // Pre-EQ
    preHPF.prepare (spec);
    preMidPush.prepare (spec);
    preFizzCut.prepare (spec);

    *preMidPush.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        sampleRate, 1050.0f, 0.85f, juce::Decibels::decibelsToGain (5.5f));
    *preFizzCut.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass (
        sampleRate, 5200.0f, 0.707f);

    // 4x Oversampling
    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
        numChannels, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
    oversampler->initProcessing (static_cast<size_t> (safeBlock));
    setLatencySamples (static_cast<int> (oversampler->getLatencyInSamples()));

    dcBlockStage1.assign (numChannels, DCBlockerState{});
    dcBlockStage2.assign (numChannels, DCBlockerState{});
    sludgeEnv.assign (numChannels, 0.0f);

    // Tone Mutations
    darkSubStates.assign (numChannels, MultiOctaveSubState{});
    noiseStates.resize (numChannels);
    for (size_t ch = 0; ch < numChannels; ++ch)
        noiseStates[ch].seed = 0x12345678u + static_cast<uint32_t> (ch) * 0x9E3779B9u;

    coldDelaySize = static_cast<int> (sampleRate * 0.025) + 16;
    coldDelayBuffers.assign (numChannels, std::vector<float> (static_cast<size_t> (coldDelaySize), 0.0f));
    coldWritePos.assign (numChannels, 0);
    coldRingPhase = 0.0;

    darkLPF.prepare (spec);
    sludgeMidBloom.prepare (spec);
    harshChainsaw.prepare (spec);
    harshBite.prepare (spec);
    coldScoop.prepare (spec);
    coldIceShelf.prepare (spec);

    // Tremolo
    tremoloPhase = 0.0;

    // Overlord Parallel Wall (Chorus + Stereo Widening Delay + Balanced Epic EQ)
    overlordSubStates.assign (numChannels, MultiOctaveSubState{});
    overlordOctUpDC.assign (numChannels, DCBlockerState{});

    overlordChorusSize = static_cast<int> (sampleRate * 0.045) + 32;
    overlordChorusBuffers.assign (numChannels, std::vector<float> (static_cast<size_t> (overlordChorusSize), 0.0f));
    overlordChorusWritePos.assign (numChannels, 0);
    overlordLfoPhaseL = 0.0;
    overlordLfoPhaseR = 1.5707963;

    overlordDelaySize = static_cast<int> (sampleRate * 0.25) + 64;
    overlordDelayBuffers.assign (numChannels, std::vector<float> (static_cast<size_t> (overlordDelaySize), 0.0f));
    overlordDelayWritePos.assign (numChannels, 0);
    overlordDelayDamp.assign (numChannels, 0.0f);

    overlordSubBuffer.setSize (static_cast<int> (numChannels), safeBlock * 2, false, true, true);
    overlordWetBuffer.setSize (static_cast<int> (numChannels), safeBlock * 2, false, true, true);

    overlordHPF.prepare (spec);
    overlordLowShelf.prepare (spec);
    overlordHighShelf.prepare (spec);

    // Tight, controlled low foundation + crisp airy highs (prevents boomy sub buildup)
    *overlordHPF.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (
        sampleRate, 55.0f, 0.75f);
    *overlordLowShelf.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (
        sampleRate, 110.0f, 0.707f, juce::Decibels::decibelsToGain (2.5f));
    *overlordHighShelf.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (
        sampleRate, 5000.0f, 0.707f, juce::Decibels::decibelsToGain (5.5f));

    // 4-Band Tone Stack
    postLow.prepare (spec);
    postLoMid.prepare (spec);
    postHiMid.prepare (spec);
    postHigh.prepare (spec);

    // 4x12 Cabinet Emulation
    cabHPF.prepare (spec);
    cabThump.prepare (spec);
    cabFizzNotch.prepare (spec);
    cabLPF1.prepare (spec);
    cabLPF2.prepare (spec);

    *cabHPF.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 85.0f, 0.8f);
    *cabThump.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        sampleRate, 118.0f, 1.6f, juce::Decibels::decibelsToGain (3.5f));
    *cabFizzNotch.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        sampleRate, 3600.0f, 2.2f, juce::Decibels::decibelsToGain (-5.5f));
    *cabLPF1.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 4600.0f, 0.85f);
    *cabLPF2.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 4600.0f, 0.85f);

    lastAutoHPF = -1.0f;
    lastLowDb = lastLoMidDb = lastHiMidDb = lastHighDb = -999.0f;
    lastDark = lastSludge = lastHarsh = lastCold = -1.0f;

    smoothedInputGain.reset (sampleRate, 0.02);
    smoothedInputGain.setCurrentAndTargetValue (
        juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("inputGain")->load()));

    smoothedDrive.reset (sampleRate * 4.0, 0.02);
    smoothedDrive.setCurrentAndTargetValue (apvts.getRawParameterValue ("drive")->load() / 100.0f);

    smoothedOutputGain.reset (sampleRate, 0.02);
    smoothedOutputGain.setCurrentAndTargetValue (
        juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("output")->load()));

    analyzerFifo.reset();
    analyzerPreScratch.assign (static_cast<size_t> (safeBlock * 2), 0.0f);
    analyzerPostScratch.assign (static_cast<size_t> (safeBlock * 2), 0.0f);
}

void FSDistortion1AudioProcessor::releaseResources()
{
    if (oversampler)
        oversampler->reset();
}

void FSDistortion1AudioProcessor::updateFilters (float lowDb, float loMidDb, float hiMidDb, float highDb,
                                                 float dark, float sludge, float harsh, float cold)
{
    const float autoHPF = juce::jmax (65.0f, 155.0f - sludge * 90.0f);
    if (std::abs (autoHPF - lastAutoHPF) > 0.01f)
    {
        *preHPF.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (
            currentSampleRate, autoHPF, 0.85f);
        lastAutoHPF = autoHPF;
    }

    if (std::abs (lowDb - lastLowDb) > 0.01f)
    {
        *postLow.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (
            currentSampleRate, 115.0f, 0.707f, juce::Decibels::decibelsToGain (lowDb));
        lastLowDb = lowDb;
    }

    if (std::abs (loMidDb - lastLoMidDb) > 0.01f)
    {
        *postLoMid.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
            currentSampleRate, 400.0f, 1.0f, juce::Decibels::decibelsToGain (loMidDb));
        lastLoMidDb = loMidDb;
    }

    if (std::abs (hiMidDb - lastHiMidDb) > 0.01f)
    {
        *postHiMid.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
            currentSampleRate, 1800.0f, 1.0f, juce::Decibels::decibelsToGain (hiMidDb));
        lastHiMidDb = hiMidDb;
    }

    if (std::abs (highDb - lastHighDb) > 0.01f)
    {
        *postHigh.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (
            currentSampleRate, 4000.0f, 0.707f, juce::Decibels::decibelsToGain (highDb));
        lastHighDb = highDb;
    }

    if (std::abs (dark - lastDark) > 0.001f)
    {
        const float cutoff = 16000.0f * std::pow (1400.0f / 16000.0f, dark);
        *darkLPF.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass (
            currentSampleRate, juce::jmin (cutoff, static_cast<float> (currentSampleRate * 0.45)), 0.8f);
        lastDark = dark;
    }

    if (std::abs (sludge - lastSludge) > 0.001f)
    {
        *sludgeMidBloom.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
            currentSampleRate, 210.0f, 0.95f, juce::Decibels::decibelsToGain (sludge * 7.5f));
        lastSludge = sludge;
    }

    if (std::abs (harsh - lastHarsh) > 0.001f)
    {
        *harshChainsaw.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
            currentSampleRate, 1380.0f, 1.6f, juce::Decibels::decibelsToGain (harsh * 11.0f));
        *harshBite.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
            currentSampleRate, 4100.0f, 1.4f, juce::Decibels::decibelsToGain (harsh * 7.0f));
        lastHarsh = harsh;
    }

    if (std::abs (cold - lastCold) > 0.001f)
    {
        *coldScoop.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
            currentSampleRate, 290.0f, 0.9f, juce::Decibels::decibelsToGain (-cold * 8.5f));
        *coldIceShelf.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (
            currentSampleRate, 6200.0f, 0.707f, juce::Decibels::decibelsToGain (cold * 6.5f));
        lastCold = cold;
    }
}

void FSDistortion1AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels  = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();
    const auto numSamples             = buffer.getNumSamples();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, numSamples);

    // Standalone Audio File Looper (WAV / MP3 / FLAC / AIFF)
    if (isStandalone() && testAudioLoaded.load())
    {
        buffer.clear();
        if (testAudioPlaying.load())
        {
            const juce::SpinLock::ScopedTryLockType lock (testAudioLock);
            if (lock.isLocked() && testAudioBuffer.getNumSamples() > 1)
            {
                const int srcSamples  = testAudioBuffer.getNumSamples();
                const int srcChannels = testAudioBuffer.getNumChannels();
                const double ratio    = testAudioSampleRate / currentSampleRate;

                for (int s = 0; s < numSamples; ++s)
                {
                    const int idx0   = static_cast<int> (testAudioPlayhead) % srcSamples;
                    const int idx1   = (idx0 + 1) % srcSamples;
                    const float frac = static_cast<float> (testAudioPlayhead - std::floor (testAudioPlayhead));

                    for (int ch = 0; ch < totalNumOutputChannels; ++ch)
                    {
                        const int srcCh = ch % srcChannels;
                        const float y0  = testAudioBuffer.getSample (srcCh, idx0);
                        const float y1  = testAudioBuffer.getSample (srcCh, idx1);
                        buffer.setSample (ch, s, y0 + frac * (y1 - y0));
                    }

                    testAudioPlayhead += ratio;
                    if (testAudioPlayhead >= static_cast<double> (srcSamples))
                        testAudioPlayhead -= static_cast<double> (srcSamples);
                }
            }
        }
    }

    // Load parameters
    const float inDb      = apvts.getRawParameterValue ("inputGain")->load();
    const float outDb     = apvts.getRawParameterValue ("output")->load();
    const float gateDb    = apvts.getRawParameterValue ("gate")->load();
    const float comp      = apvts.getRawParameterValue ("comp")->load() / 100.0f;
    const float tremolo   = apvts.getRawParameterValue ("tremolo")->load() / 100.0f;
    const float clipper   = apvts.getRawParameterValue ("clipper")->load() / 100.0f;
    const float driveNorm = apvts.getRawParameterValue ("drive")->load() / 100.0f;

    const float lowDb     = apvts.getRawParameterValue ("low")->load();
    const float loMidDb   = apvts.getRawParameterValue ("loMid")->load();
    const float hiMidDb   = apvts.getRawParameterValue ("hiMid")->load();
    const float highDb    = apvts.getRawParameterValue ("high")->load();
    const bool  cabOn     = apvts.getRawParameterValue ("cabSim")->load() > 0.5f;

    const float dark      = apvts.getRawParameterValue ("dark")->load() / 100.0f;
    const float noisy     = apvts.getRawParameterValue ("noisy")->load() / 100.0f;
    const float sludge    = apvts.getRawParameterValue ("sludge")->load() / 100.0f;
    const float harsh     = apvts.getRawParameterValue ("harsh")->load() / 100.0f;
    const float cold      = apvts.getRawParameterValue ("cold")->load() / 100.0f;
    const float overlord  = apvts.getRawParameterValue ("overlord")->load() / 100.0f;

    smoothedInputGain.setTargetValue (juce::Decibels::decibelsToGain (inDb));
    smoothedDrive.setTargetValue (driveNorm);
    smoothedOutputGain.setTargetValue (juce::Decibels::decibelsToGain (outDb));

    // Stage 0: Input Gain + Capture Pre-FX Audio for Real-Time Analyzer
    const int analyzerCount = juce::jmin (numSamples, static_cast<int> (analyzerPreScratch.size()));
    const float invCh = 1.0f / static_cast<float> (juce::jmax (1, totalNumOutputChannels));

    for (int s = 0; s < numSamples; ++s)
    {
        const float inGain = smoothedInputGain.getNextValue();
        float monoSum = 0.0f;
        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            const float x = buffer.getSample (ch, s) * inGain;
            buffer.setSample (ch, s, x);
            monoSum += x;
        }
        if (s < analyzerCount)
            analyzerPreScratch[static_cast<size_t> (s)] = monoSum * invCh;
    }

    updateFilters (lowDb, loMidDb, hiMidDb, highDb, dark, sludge, harsh, cold);

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);

    // Stage 1: Noise Gate (bypassed cleanly at -80 dB for Blank Template)
    if (gateDb > -79.5f)
    {
        noiseGate.setThreshold (gateDb);
        noiseGate.process (context);
    }

    const bool distortionActive = (driveNorm > 0.005f || sludge > 0.005f || harsh > 0.005f);

    if (distortionActive)
        preHPF.process (context);

    // Stage 1b: Pre-Distortion Punch Compressor
    if (comp > 0.005f && numSamples <= compDryBuffer.getNumSamples())
    {
        for (int ch = 0; ch < totalNumOutputChannels && ch < compDryBuffer.getNumChannels(); ++ch)
            compDryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);

        preCompressor.setThreshold (-6.0f - comp * 28.0f);
        preCompressor.setRatio (1.5f + comp * 8.5f);
        preCompressor.process (context);

        const float makeup = juce::Decibels::decibelsToGain (comp * 8.5f);
        const float wetMix = juce::jmin (1.0f, comp * 1.6f);
        const float dryMix = 1.0f - wetMix;

        for (int ch = 0; ch < totalNumOutputChannels && ch < compDryBuffer.getNumChannels(); ++ch)
        {
            auto* dst = buffer.getWritePointer (ch);
            const auto* dry = compDryBuffer.getReadPointer (ch);
            for (int s = 0; s < numSamples; ++s)
                dst[s] = dry[s] * dryMix + (dst[s] * makeup) * wetMix;
        }
    }

    // Track clean Overlord sub-octaves (-1 & -2 Oct) BEFORE heavy distortion smears pitch
    const int safeOverlordSamples = juce::jmin (numSamples, overlordSubBuffer.getNumSamples());
    if (overlord > 0.005f && safeOverlordSamples > 0)
    {
        const float lpCoeff = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 155.0f
                                               / static_cast<float> (currentSampleRate));
        const float envAtt  = 1.0f - std::exp (-1.0f / (0.004f * static_cast<float> (currentSampleRate)));
        const float envRel  = 1.0f - std::exp (-1.0f / (0.105f * static_cast<float> (currentSampleRate)));

        for (int ch = 0; ch < totalNumOutputChannels && ch < overlordSubBuffer.getNumChannels(); ++ch)
        {
            const auto chIdx = static_cast<size_t> (ch);
            if (chIdx >= overlordSubStates.size())
                continue;

            const auto* src = buffer.getReadPointer (ch);
            auto* subDst    = overlordSubBuffer.getWritePointer (ch);

            for (int s = 0; s < safeOverlordSamples; ++s)
            {
                float sub1 = 0.0f, sub2 = 0.0f;
                overlordSubStates[chIdx].process (src[s], lpCoeff, envAtt, envRel, sub1, sub2);
                // Controlled sub blend so Overlord adds huge weight without drowning the mix
                subDst[s] = std::tanh ((sub1 * 0.55f + sub2 * 0.24f) * 1.6f);
            }
        }
    }

    if (distortionActive)
    {
        preMidPush.process (context);
        preFizzCut.process (context);
    }

    // Pre-Distortion Mutations: DARK sub-octave & NOISY raw static/crackle
    if (dark > 0.005f || noisy > 0.005f)
    {
        const float lpCoeff = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 150.0f
                                               / static_cast<float> (currentSampleRate));
        const float envAtt  = 1.0f - std::exp (-1.0f / (0.005f * static_cast<float> (currentSampleRate)));
        const float envRel  = 1.0f - std::exp (-1.0f / (0.090f * static_cast<float> (currentSampleRate)));

        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            const auto chIdx = static_cast<size_t> (ch);
            if (chIdx >= darkSubStates.size() || chIdx >= noiseStates.size())
                continue;

            auto* data = buffer.getWritePointer (ch);
            for (int s = 0; s < numSamples; ++s)
            {
                float x = data[s];

                if (dark > 0.005f)
                {
                    float sub1 = 0.0f, sub2 = 0.0f;
                    darkSubStates[chIdx].process (x, lpCoeff, envAtt, envRel, sub1, sub2);
                    x += sub1 * (dark * 0.65f);
                }

                if (noisy > 0.005f)
                {
                    const float n = noiseStates[chIdx].nextColored();
                    const float w = noiseStates[chIdx].nextWhite();
                    const float grit    = n * (std::abs (x) * 1.8f + 0.015f) * noisy;
                    const float crackle = (std::abs (w) > 0.988f ? w * 0.45f * std::abs (x) * noisy : 0.0f);
                    const float hiss    = n * (noisy * noisy * 0.012f);
                    x += grit + crackle + hiss;
                }

                data[s] = x;
            }
        }
    }

    // Stage 2: 4x Oversampled Cascaded Metal Distortion (clean pass-through when Drive/Sludge/Harsh = 0)
    if (distortionActive)
    {
        auto oversampledBlock = oversampler->processSamplesUp (block);
        const auto osChannels = oversampledBlock.getNumChannels();
        const auto osSamples  = oversampledBlock.getNumSamples();
        const float osSR      = static_cast<float> (currentSampleRate * 4.0);
        const float sagAtt    = 1.0f - std::exp (-1.0f / (0.014f * osSR));
        const float sagRel    = 1.0f - std::exp (-1.0f / (0.160f * osSR));

        for (size_t s = 0; s < osSamples; ++s)
        {
            const float d     = smoothedDrive.getNextValue();
            const float gain1 = 2.5f + d * 25.0f + sludge * 12.0f + harsh * 10.0f;
            const float gain2 = 1.8f + d * 19.0f + sludge * 14.0f + harsh * 12.0f;

            for (size_t ch = 0; ch < osChannels; ++ch)
            {
                if (ch >= dcBlockStage1.size())
                    continue;

                auto* channelData = oversampledBlock.getChannelPointer (ch);
                float x = channelData[s];

                const float absX = std::abs (x);
                float& env = sludgeEnv[ch];
                env += (absX > env ? sagAtt : sagRel) * (absX - env);

                const float dynamicBias = 0.18f + sludge * (0.35f + juce::jmin (env * 4.0f, 1.4f));
                x = std::tanh (x * gain1 + dynamicBias) - std::tanh (dynamicBias);
                x = dcBlockStage1[ch].process (x);

                const float driven = x * gain2;
                if (driven >= 0.0f)
                    x = std::tanh (driven * (1.65f + sludge * 0.9f));
                else
                    x = std::tanh (driven * (0.95f - sludge * 0.25f)) * 1.05f;

                if (harsh > 0.005f)
                {
                    const float folded  = std::sin (x * (2.6f + harsh * 4.5f));
                    const float clipped = juce::jlimit (-0.52f, 0.52f, x * (1.5f + harsh * 2.2f)) * 1.75f;
                    x = x * (1.0f - harsh * 0.55f) + (folded * 0.45f + clipped * 0.55f) * (harsh * 0.72f);
                }

                if (sludge > 0.005f)
                    x /= (1.0f + sludge * env * 2.8f);

                x = dcBlockStage2[ch].process (x);
                channelData[s] = x * 0.45f;
            }
        }

        oversampler->processSamplesDown (block);
    }
    else
    {
        smoothedDrive.skip (numSamples * 4);
    }

    // Stage 3: 4-Band Tone Stack (Low, Lo Mid, Hi Mid, High)
    postLow.process (context);
    postLoMid.process (context);
    postHiMid.process (context);
    postHigh.process (context);

    // Stage 4: Weird Tone Post-EQ & COLD Metallic Comb / Ring-Mod
    if (sludge > 0.005f)
        sludgeMidBloom.process (context);

    if (harsh > 0.005f)
    {
        harshChainsaw.process (context);
        harshBite.process (context);
    }

    if (cold > 0.005f)
    {
        coldScoop.process (context);
        coldIceShelf.process (context);

        const double ringInc = (2.0 * juce::MathConstants<double>::pi * 373.0) / currentSampleRate;
        const float fb       = 0.15f + cold * 0.50f;

        for (int s = 0; s < numSamples; ++s)
        {
            const float ring = static_cast<float> (std::sin (coldRingPhase));
            coldRingPhase += ringInc;
            if (coldRingPhase >= 2.0 * juce::MathConstants<double>::pi)
                coldRingPhase -= 2.0 * juce::MathConstants<double>::pi;

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                const auto chIdx = static_cast<size_t> (ch);
                if (chIdx >= coldDelayBuffers.size())
                    continue;

                auto& delayBuf = coldDelayBuffers[chIdx];
                int& wp        = coldWritePos[chIdx];

                const float delayMs    = (ch % 2 == 0) ? 4.6f : 5.4f;
                const int delaySamples = juce::jlimit (1, coldDelaySize - 2,
                                                       static_cast<int> (currentSampleRate * delayMs * 0.001));
                int readIdx = wp - delaySamples;
                if (readIdx < 0)
                    readIdx += coldDelaySize;

                float x = buffer.getSample (ch, s);
                const float delayed = delayBuf[static_cast<size_t> (readIdx)];
                delayBuf[static_cast<size_t> (wp)] = std::tanh (x + delayed * fb);
                wp = (wp + 1) % coldDelaySize;

                x = x * (1.0f - cold * 0.35f) + delayed * (cold * 0.55f);
                x = x * (1.0f - cold * 0.18f) + (x * ring) * (cold * 0.28f);
                buffer.setSample (ch, s, x);
            }
        }
    }

    if (dark > 0.005f)
        darkLPF.process (context);

    // Stage 5: Toggleable 4x12 Cab Sim
    if (cabOn)
    {
        cabHPF.process (context);
        cabThump.process (context);
        cabFizzNotch.process (context);
        cabLPF1.process (context);
        cabLPF2.process (context);
    }

    // Stage 5b: Rhythmic Metal Tremolo (placed before Overlord so epic delay blooms off the chops)
    if (tremolo > 0.005f)
    {
        const double rateHz  = 2.5 + static_cast<double> (tremolo) * 11.5; // 2.5 Hz doom pulse -> 14 Hz stutter
        const double phaseInc = (2.0 * juce::MathConstants<double>::pi * rateHz) / currentSampleRate;
        const float depth     = juce::jmin (0.94f, tremolo * 0.96f);
        const float steepness = 1.0f + tremolo * 4.5f;
        const float normTanh  = 1.0f / std::tanh (steepness);

        for (int s = 0; s < numSamples; ++s)
        {
            const float sineVal = static_cast<float> (std::sin (tremoloPhase));
            const float shaped  = std::tanh (sineVal * steepness) * normTanh;
            const float envGain = 1.0f - depth * (0.5f - 0.5f * shaped);

            tremoloPhase += phaseInc;
            if (tremoloPhase >= 2.0 * juce::MathConstants<double>::pi)
                tremoloPhase -= 2.0 * juce::MathConstants<double>::pi;

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
                buffer.setSample (ch, s, buffer.getSample (ch, s) * envGain);
        }
    }

    // Stage 6: OVERLORD (Balanced Multi-Octaves + Stereo Chorus Doubler + Widening Stereo Delay + Crisp Highs/Tight Lows)
    if (overlord > 0.005f && safeOverlordSamples > 0 && numSamples <= overlordWetBuffer.getNumSamples())
    {
        const double incL = (2.0 * juce::MathConstants<double>::pi * 0.45) / currentSampleRate;
        const double incR = (2.0 * juce::MathConstants<double>::pi * 0.61) / currentSampleRate;

        const int delaySamplesL = juce::jlimit (16, overlordDelaySize - 4,
                                                static_cast<int> (currentSampleRate * (0.024 + overlord * 0.018)));
        const int delaySamplesR = juce::jlimit (16, overlordDelaySize - 4,
                                                static_cast<int> (currentSampleRate * (0.037 + overlord * 0.026)));
        const float delayFb = 0.14f + overlord * 0.22f;

        for (int s = 0; s < safeOverlordSamples; ++s)
        {
            const float lfoL = static_cast<float> (std::sin (overlordLfoPhaseL));
            const float lfoR = static_cast<float> (std::sin (overlordLfoPhaseR));

            overlordLfoPhaseL += incL;
            overlordLfoPhaseR += incR;
            if (overlordLfoPhaseL >= 2.0 * juce::MathConstants<double>::pi) overlordLfoPhaseL -= 2.0 * juce::MathConstants<double>::pi;
            if (overlordLfoPhaseR >= 2.0 * juce::MathConstants<double>::pi) overlordLfoPhaseR -= 2.0 * juce::MathConstants<double>::pi;

            // Read existing stereo widening delay taps first so cross-channel echo can interact cleanly
            float delayedTap[2] = { 0.0f, 0.0f };
            const int activeCh = juce::jmin (2, totalNumOutputChannels);
            for (int ch = 0; ch < activeCh; ++ch)
            {
                const auto chIdx = static_cast<size_t> (ch);
                if (chIdx >= overlordDelayBuffers.size())
                    continue;

                const int dSamp = (ch == 0) ? delaySamplesL : delaySamplesR;
                int rIdx = overlordDelayWritePos[chIdx] - dSamp;
                if (rIdx < 0)
                    rIdx += overlordDelaySize;
                delayedTap[ch] = overlordDelayBuffers[chIdx][static_cast<size_t> (rIdx)];
            }

            for (int ch = 0; ch < totalNumOutputChannels && ch < overlordWetBuffer.getNumChannels(); ++ch)
            {
                const auto chIdx = static_cast<size_t> (ch);
                if (chIdx >= overlordChorusBuffers.size() || chIdx >= overlordDelayBuffers.size())
                    continue;

                const float src = buffer.getSample (ch, s);

                // +1 Octave shimmer via full-wave rectification + DC block
                const float octUp   = overlordOctUpDC[chIdx].process (std::abs (src)) * 0.72f;
                const float dupFeed = src * 0.85f + octUp * 0.42f;

                // Slight stereo chorus doubler
                auto& cBuf = overlordChorusBuffers[chIdx];
                int& cWp   = overlordChorusWritePos[chIdx];
                cBuf[static_cast<size_t> (cWp)] = dupFeed;

                const float baseMs = (ch % 2 == 0) ? 8.5f : 12.8f;
                const float modMs  = ((ch % 2 == 0) ? lfoL : lfoR) * (1.4f + overlord * 1.2f);
                const float dSamp  = juce::jlimit (2.0f, static_cast<float> (overlordChorusSize - 3),
                                                   static_cast<float> (currentSampleRate) * (baseMs + modMs) * 0.001f);

                float readPos = static_cast<float> (cWp) - dSamp;
                if (readPos < 0.0f)
                    readPos += static_cast<float> (overlordChorusSize);

                const int idx0   = static_cast<int> (readPos) % overlordChorusSize;
                const int idx1   = (idx0 + 1) % overlordChorusSize;
                const float frac = readPos - std::floor (readPos);

                const float chorusedDup = cBuf[static_cast<size_t> (idx0)] * (1.0f - frac)
                                        + cBuf[static_cast<size_t> (idx1)] * frac;
                cWp = (cWp + 1) % overlordChorusSize;

                // Widening stereo delay with gentle cross-feed and warm damping
                const float otherTap = (activeCh > 1) ? delayedTap[1 - (ch % 2)] : delayedTap[0];
                const float fbSignal = delayedTap[ch % 2] * 0.65f + otherTap * 0.35f;
                overlordDelayDamp[chIdx] = 0.68f * overlordDelayDamp[chIdx] + 0.32f * fbSignal;

                int& dWp = overlordDelayWritePos[chIdx];
                overlordDelayBuffers[chIdx][static_cast<size_t> (dWp)] =
                    std::tanh (chorusedDup + overlordDelayDamp[chIdx] * delayFb);
                dWp = (dWp + 1) % overlordDelaySize;

                // Controlled sub-octave layer + chorused duplicate + crisp +1 oct + wide delay
                const float subOct = overlordSubBuffer.getSample (ch, s);
                const float epicLayer = chorusedDup * 0.58f
                                      + delayedTap[ch % 2] * 0.44f
                                      + octUp * 0.24f
                                      + subOct * 0.22f;

                overlordWetBuffer.setSample (ch, s, epicLayer);
            }
        }

        // Shape Overlord with 55 Hz sub-cleanup HPF, tight +2.5 dB low weight, and +5.5 dB crisp highs
        juce::dsp::AudioBlock<float> wetBlock (overlordWetBuffer.getArrayOfWritePointers(),
                                               static_cast<size_t> (totalNumOutputChannels),
                                               static_cast<size_t> (safeOverlordSamples));
        juce::dsp::ProcessContextReplacing<float> wetCtx (wetBlock);
        overlordHPF.process (wetCtx);
        overlordLowShelf.process (wetCtx);
        overlordHighShelf.process (wetCtx);

        const float mainKeep = 1.0f - overlord * 0.14f;
        const float wetGain  = overlord * 0.72f;
        for (int ch = 0; ch < totalNumOutputChannels && ch < overlordWetBuffer.getNumChannels(); ++ch)
        {
            auto* dst = buffer.getWritePointer (ch);
            const auto* wet = overlordWetBuffer.getReadPointer (ch);
            for (int s = 0; s < safeOverlordSamples; ++s)
                dst[s] = dst[s] * mainKeep + wet[s] * wetGain;
        }
    }

    // Stage 7: Master Clipper
    if (clipper > 0.005f)
    {
        const float preDrive = 1.0f + clipper * 3.8f;
        const float ceiling  = 0.96f - clipper * 0.42f;
        const float makeup   = 1.0f + clipper * 0.40f;

        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            for (int s = 0; s < numSamples; ++s)
            {
                const float u      = (data[s] * preDrive) / ceiling;
                const float hard   = juce::jlimit (-1.0f, 1.0f, u);
                const float soft   = std::tanh (u);
                const float shaped = soft * (1.0f - clipper * 0.85f) + hard * (clipper * 0.85f);
                data[s] = juce::jlimit (-1.0f, 1.0f, shaped * ceiling * makeup);
            }
        }
    }

    // Stage 8: Output Gain + Safety Ceiling + Push Post-FX to Real-Time Analyzer
    for (int s = 0; s < numSamples; ++s)
    {
        const float outGain = smoothedOutputGain.getNextValue();
        float monoSum = 0.0f;
        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            const float sample = std::tanh (buffer.getSample (ch, s) * outGain);
            buffer.setSample (ch, s, sample);
            monoSum += sample;
        }
        if (s < analyzerCount)
            analyzerPostScratch[static_cast<size_t> (s)] = monoSum * invCh;
    }

    if (analyzerCount > 0)
        analyzerFifo.pushBlock (analyzerPreScratch.data(), analyzerPostScratch.data(), analyzerCount);
}

juce::AudioProcessorEditor* FSDistortion1AudioProcessor::createEditor()
{
    return new FSDistortion1AudioProcessorEditor (*this);
}

void FSDistortion1AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetIndex", currentPresetIndex.load(), nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void FSDistortion1AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml (*xmlState);
        if (tree.hasProperty ("presetIndex"))
            currentPresetIndex.store (static_cast<int> (tree.getProperty ("presetIndex")));
        apvts.replaceState (tree);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new FSDistortion1AudioProcessor();
}