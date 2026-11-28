#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

IronAcousticAudioProcessor::IronAcousticAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout IronAcousticAudioProcessor::createParameterLayout()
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

    // Dynamics & Distortion
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "gate", 1 }, "Gate",
        juce::NormalisableRange<float> (-80.0f, -10.0f, 0.5f), -52.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "comp", 1 }, "Compressor",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "drive", 1 }, "Drive",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 78.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "clipper", 1 }, "Clipper",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f,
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

juce::File IronAcousticAudioProcessor::getTestAudioPrefsFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("IronAcoustic_last_test_audio.txt");
}

bool IronAcousticAudioProcessor::loadTestAudioFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats(); // Includes MP3, WAV, AIFF, FLAC

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;

    const int numChannels = juce::jlimit (1, 2, static_cast<int> (reader->numChannels));
    const int maxSamples  = static_cast<int> (reader->sampleRate * 180.0); // Cap at 3 minutes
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

bool IronAcousticAudioProcessor::tryAutoLoadLastTestAudio()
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

juce::String IronAcousticAudioProcessor::getLoadedTestAudioName() const
{
    const juce::SpinLock::ScopedLockType lock (testAudioLock);
    return loadedTestAudioName;
}

bool IronAcousticAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    if (mainOut != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void IronAcousticAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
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

    // Automatic Acoustic Pre-EQ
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

    // Overlord Parallel Wall
    overlordSubStates.assign (numChannels, MultiOctaveSubState{});
    overlordOctUpDC.assign (numChannels, DCBlockerState{});
    overlordChorusSize = static_cast<int> (sampleRate * 0.045) + 32;
    overlordChorusBuffers.assign (numChannels, std::vector<float> (static_cast<size_t> (overlordChorusSize), 0.0f));
    overlordChorusWritePos.assign (numChannels, 0);
    overlordLfoPhaseL = 0.0;
    overlordLfoPhaseR = 1.5707963;

    overlordSubBuffer.setSize (static_cast<int> (numChannels), safeBlock * 2, false, true, true);
    overlordWetBuffer.setSize (static_cast<int> (numChannels), safeBlock * 2, false, true, true);

    overlordLowShelf.prepare (spec);
    overlordHighShelf.prepare (spec);
    *overlordLowShelf.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (
        sampleRate, 95.0f, 0.707f, juce::Decibels::decibelsToGain (8.5f));
    *overlordHighShelf.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (
        sampleRate, 5500.0f, 0.707f, juce::Decibels::decibelsToGain (8.0f));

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

    // Reset filter cache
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

    // Real-time analyzer buffers
    analyzerFifo.reset();
    analyzerPreScratch.assign (static_cast<size_t> (safeBlock * 2), 0.0f);
    analyzerPostScratch.assign (static_cast<size_t> (safeBlock * 2), 0.0f);
}

void IronAcousticAudioProcessor::releaseResources()
{
    if (oversampler)
        oversampler->reset();
}

void IronAcousticAudioProcessor::updateFilters (float lowDb, float loMidDb, float hiMidDb, float highDb,
                                                float dark, float sludge, float harsh, float cold)
{
    // Automatic acoustic boom tamer (~155 Hz tight metal cut, relaxes down to 65 Hz under Sludge)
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

void IronAcousticAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels  = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();
    const auto numSamples             = buffer.getNumSamples();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, numSamples);

    // Standalone Audio File Looper (WAV/MP3/FLAC/AIFF)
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
    const float driveNorm = apvts.getRawParameterValue ("drive")->load() / 100.0f;
    const float clipper   = apvts.getRawParameterValue ("clipper")->load() / 100.0f;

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

    // Stage 0: Input Gain + Capture Pre-FX audio for Real-Time Analyzer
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

    noiseGate.setThreshold (gateDb);
    updateFilters (lowDb, loMidDb, hiMidDb, highDb, dark, sludge, harsh, cold);

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);

    // Stage 1: Gate + Automatic Acoustic Pre-EQ
    noiseGate.process (context);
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

    // Track clean Overlord multi-octaves (-1 & -2 Oct) BEFORE heavy distortion smears pitch
    const int safeOverlordSamples = juce::jmin (numSamples, overlordSubBuffer.getNumSamples());
    if (overlord > 0.005f && safeOverlordSamples > 0)
    {
        const float lpCoeff = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 165.0f
                                               / static_cast<float> (currentSampleRate));
        const float envAtt  = 1.0f - std::exp (-1.0f / (0.004f * static_cast<float> (currentSampleRate)));
        const float envRel  = 1.0f - std::exp (-1.0f / (0.110f * static_cast<float> (currentSampleRate)));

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
                subDst[s] = std::tanh ((sub1 * 1.6f + sub2 * 1.25f) * 2.2f);
            }
        }
    }

    preMidPush.process (context);
    preFizzCut.process (context);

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
                    x += sub1 * (dark * 0.85f);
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

    // Stage 2: 4x Oversampled Cascaded Metal Distortion + SLUDGE & HARSH Waveshaping
    auto oversampledBlock = oversampler->processSamplesUp (block);
    const auto osChannels = oversampledBlock.getNumChannels();
    const auto osSamples  = oversampledBlock.getNumSamples();
    const float osSR      = static_cast<float> (currentSampleRate * 4.0);
    const float sagAtt    = 1.0f - std::exp (-1.0f / (0.014f * osSR));
    const float sagRel    = 1.0f - std::exp (-1.0f / (0.160f * osSR));

    for (size_t s = 0; s < osSamples; ++s)
    {
        const float d     = smoothedDrive.getNextValue();
        const float gain1 = 3.0f + d * 24.0f + sludge * 12.0f + harsh * 10.0f;
        const float gain2 = 2.0f + d * 18.0f + sludge * 14.0f + harsh * 12.0f;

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

    // Stage 6: OVERLORD (Duplicate + Multi-Octaves [-2, -1, +1] + Stereo Chorus + Crisp Highs & Powerful Lows)
    if (overlord > 0.005f && safeOverlordSamples > 0 && numSamples <= overlordWetBuffer.getNumSamples())
    {
        const double incL = (2.0 * juce::MathConstants<double>::pi * 0.47) / currentSampleRate;
        const double incR = (2.0 * juce::MathConstants<double>::pi * 0.63) / currentSampleRate;

        for (int s = 0; s < safeOverlordSamples; ++s)
        {
            const float lfoL = static_cast<float> (std::sin (overlordLfoPhaseL));
            const float lfoR = static_cast<float> (std::sin (overlordLfoPhaseR));

            overlordLfoPhaseL += incL;
            overlordLfoPhaseR += incR;
            if (overlordLfoPhaseL >= 2.0 * juce::MathConstants<double>::pi) overlordLfoPhaseL -= 2.0 * juce::MathConstants<double>::pi;
            if (overlordLfoPhaseR >= 2.0 * juce::MathConstants<double>::pi) overlordLfoPhaseR -= 2.0 * juce::MathConstants<double>::pi;

            for (int ch = 0; ch < totalNumOutputChannels && ch < overlordWetBuffer.getNumChannels(); ++ch)
            {
                const auto chIdx = static_cast<size_t> (ch);
                if (chIdx >= overlordChorusBuffers.size())
                    continue;

                const float src = buffer.getSample (ch, s);

                // +1 Octave shimmer via full-wave rectification + DC block
                const float octUp = overlordOctUpDC[chIdx].process (std::abs (src)) * 0.85f;
                const float dupFeed = src + octUp * 0.55f;

                // Slight stereo-spread chorus / doubler
                auto& cBuf = overlordChorusBuffers[chIdx];
                int& wp    = overlordChorusWritePos[chIdx];
                cBuf[static_cast<size_t> (wp)] = dupFeed;

                const float baseMs  = (ch % 2 == 0) ? 9.5f : 13.5f;
                const float modMs   = ((ch % 2 == 0) ? lfoL : lfoR) * (1.6f + overlord * 1.4f);
                const float dSamp   = juce::jlimit (2.0f, static_cast<float> (overlordChorusSize - 3),
                                                    static_cast<float> (currentSampleRate) * (baseMs + modMs) * 0.001f);

                float readPos = static_cast<float> (wp) - dSamp;
                if (readPos < 0.0f)
                    readPos += static_cast<float> (overlordChorusSize);

                const int idx0   = static_cast<int> (readPos) % overlordChorusSize;
                const int idx1   = (idx0 + 1) % overlordChorusSize;
                const float frac = readPos - std::floor (readPos);

                const float chorusedDup = cBuf[static_cast<size_t> (idx0)] * (1.0f - frac)
                                        + cBuf[static_cast<size_t> (idx1)] * frac;

                wp = (wp + 1) % overlordChorusSize;

                // Combine chorused duplicate + octave-up + clean-tracked -1/-2 sub-octaves
                const float subOct = overlordSubBuffer.getSample (ch, s);
                overlordWetBuffer.setSample (ch, s, chorusedDup * 0.85f + octUp * 0.30f + subOct * 0.55f);
            }
        }

        // Shape the Overlord layer with Powerful Lows (95 Hz) and Crisp Highs (5.5 kHz)
        juce::dsp::AudioBlock<float> wetBlock (overlordWetBuffer.getArrayOfWritePointers(),
                                               static_cast<size_t> (totalNumOutputChannels),
                                               static_cast<size_t> (safeOverlordSamples));
        juce::dsp::ProcessContextReplacing<float> wetCtx (wetBlock);
        overlordLowShelf.process (wetCtx);
        overlordHighShelf.process (wetCtx);

        const float mainKeep = 1.0f - overlord * 0.12f;
        const float wetGain  = overlord * 0.85f;
        for (int ch = 0; ch < totalNumOutputChannels && ch < overlordWetBuffer.getNumChannels(); ++ch)
        {
            auto* dst = buffer.getWritePointer (ch);
            const auto* wet = overlordWetBuffer.getReadPointer (ch);
            for (int s = 0; s < safeOverlordSamples; ++s)
                dst[s] = dst[s] * mainKeep + wet[s] * wetGain;
        }
    }

    // Stage 7: Master Clipper (hard-shaves peaks for loudness & squared waveshape)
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

    // Stage 8: Output Gain + Safety Soft Ceiling + Push Post-FX to Real-Time Analyzer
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

juce::AudioProcessorEditor* IronAcousticAudioProcessor::createEditor()
{
    return new IronAcousticAudioProcessorEditor (*this);
}

void IronAcousticAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void IronAcousticAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new IronAcousticAudioProcessor();
}