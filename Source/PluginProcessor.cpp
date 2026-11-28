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

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "gate", 1 }, "Gate",
        juce::NormalisableRange<float> (-80.0f, -10.0f, 0.5f), -52.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tight", 1 }, "Tight",
        juce::NormalisableRange<float> (60.0f, 400.0f, 1.0f, 0.5f), 190.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "drive", 1 }, "Drive",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 78.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "low", 1 }, "Low",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 2.5f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mid", 1 }, "Mid",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), -3.5f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "high", 1 }, "High",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 3.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output", 1 }, "Output",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), -4.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "cabSim", 1 }, "Cab Sim", true));

    return { params.begin(), params.end() };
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

    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels      = numChannels;

    // Gate setup
    noiseGate.prepare (spec);
    noiseGate.setRatio (12.0f);
    noiseGate.setAttack (1.5f);
    noiseGate.setRelease (75.0f);

    // Pre-EQ setup
    preHPF.prepare (spec);
    preMidPush.prepare (spec);
    preFizzCut.prepare (spec);

    // Push pick attack (~1 kHz) and roll off shrill acoustic upper harmonics before clipping
    *preMidPush.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        sampleRate, 1050.0f, 0.85f, juce::Decibels::decibelsToGain (5.5f));
    *preFizzCut.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass (
        sampleRate, 5200.0f, 0.707f);

    // 4x Oversampling (factor = 2 => 2^2 = 4x)
    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
        numChannels, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
    oversampler->initProcessing (static_cast<size_t> (samplesPerBlock));
    setLatencySamples (static_cast<int> (oversampler->getLatencyInSamples()));

    dcBlockStage1.assign (numChannels, DCBlockerState{});
    dcBlockStage2.assign (numChannels, DCBlockerState{});

    // Post-EQ setup
    postLow.prepare (spec);
    postMid.prepare (spec);
    postHigh.prepare (spec);

    // 4x12 Cabinet Emulation setup (tight low end + resonant thump + 24dB/oct speaker roll-off)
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

    // Force initial coefficient calculation
    lastTightFreq = -1.0f;
    lastLowDb     = -999.0f;
    lastMidDb     = -999.0f;
    lastHighDb    = -999.0f;

    smoothedDrive.reset (sampleRate * 4.0, 0.02);
    smoothedDrive.setCurrentAndTargetValue (apvts.getRawParameterValue ("drive")->load() / 100.0f);

    smoothedOutputGain.reset (sampleRate, 0.02);
    smoothedOutputGain.setCurrentAndTargetValue (
        juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("output")->load()));
}

void IronAcousticAudioProcessor::releaseResources()
{
    if (oversampler)
        oversampler->reset();
}

void IronAcousticAudioProcessor::updateFilters (float tightFreq, float lowDb, float midDb, float highDb)
{
    if (std::abs (tightFreq - lastTightFreq) > 0.01f)
    {
        *preHPF.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (
            currentSampleRate, tightFreq, 0.85f);
        lastTightFreq = tightFreq;
    }

    if (std::abs (lowDb - lastLowDb) > 0.01f)
    {
        *postLow.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (
            currentSampleRate, 115.0f, 0.707f, juce::Decibels::decibelsToGain (lowDb));
        lastLowDb = lowDb;
    }

    if (std::abs (midDb - lastMidDb) > 0.01f)
    {
        *postMid.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
            currentSampleRate, 750.0f, 1.1f, juce::Decibels::decibelsToGain (midDb));
        lastMidDb = midDb;
    }

    if (std::abs (highDb - lastHighDb) > 0.01f)
    {
        *postHigh.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (
            currentSampleRate, 3200.0f, 0.707f, juce::Decibels::decibelsToGain (highDb));
        lastHighDb = highDb;
    }
}

void IronAcousticAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels  = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    const float gateDb    = apvts.getRawParameterValue ("gate")->load();
    const float tightFreq = apvts.getRawParameterValue ("tight")->load();
    const float driveNorm = apvts.getRawParameterValue ("drive")->load() / 100.0f;
    const float lowDb     = apvts.getRawParameterValue ("low")->load();
    const float midDb     = apvts.getRawParameterValue ("mid")->load();
    const float highDb    = apvts.getRawParameterValue ("high")->load();
    const float outDb     = apvts.getRawParameterValue ("output")->load();
    const bool  cabOn     = apvts.getRawParameterValue ("cabSim")->load() > 0.5f;

    noiseGate.setThreshold (gateDb);
    updateFilters (tightFreq, lowDb, midDb, highDb);

    smoothedDrive.setTargetValue (driveNorm);
    smoothedOutputGain.setTargetValue (juce::Decibels::decibelsToGain (outDb));

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);

    // Stage 1: Gate + Acoustic Pre-EQ
    noiseGate.process (context);
    preHPF.process (context);
    preMidPush.process (context);
    preFizzCut.process (context);

    // Stage 2: 4x Oversampled Cascaded High-Gain Metal Distortion
    auto oversampledBlock = oversampler->processSamplesUp (block);
    const auto osChannels = oversampledBlock.getNumChannels();
    const auto osSamples  = oversampledBlock.getNumSamples();

    for (size_t s = 0; s < osSamples; ++s)
    {
        const float d     = smoothedDrive.getNextValue();
        const float gain1 = 3.0f + d * 24.0f; // Overdrive / preamp boost
        const float gain2 = 2.0f + d * 18.0f; // High-gain saturation stage

        for (size_t ch = 0; ch < osChannels; ++ch)
        {
            auto* channelData = oversampledBlock.getChannelPointer (ch);
            float x = channelData[s];

            // Preamp stage: biased soft clipping (adds even-order tube harmonics)
            x = std::tanh (x * gain1 + 0.18f) - std::tanh (0.18f);
            x = dcBlockStage1[ch].process (x);

            // Power/High-Gain stage: tight asymmetric waveshaper
            float driven = x * gain2;
            if (driven >= 0.0f)
                x = std::tanh (driven * 1.65f);
            else
                x = std::tanh (driven * 0.95f) * 1.05f;

            x = dcBlockStage2[ch].process (x);

            // Normalize hot distortion level before tone stack
            channelData[s] = x * 0.45f;
        }
    }

    oversampler->processSamplesDown (block);

    // Stage 3: 3-Band Tone Stack
    postLow.process (context);
    postMid.process (context);
    postHigh.process (context);

    // Stage 4: Toggleable 4x12 Cab Sim
    if (cabOn)
    {
        cabHPF.process (context);
        cabThump.process (context);
        cabFizzNotch.process (context);
        cabLPF1.process (context);
        cabLPF2.process (context);
    }

    // Stage 5: Output Volume + Safety Soft Ceiling
    const auto numSamples = buffer.getNumSamples();
    for (int s = 0; s < numSamples; ++s)
    {
        const float outGain = smoothedOutputGain.getNextValue();
        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            const float sample = buffer.getSample (ch, s) * outGain;
            buffer.setSample (ch, s, std::tanh (sample));
        }
    }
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