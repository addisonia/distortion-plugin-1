#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

//==============================================================================
// MetalLookAndFeel
//==============================================================================
MetalLookAndFeel::MetalLookAndFeel()
{
    setColour (juce::Slider::rotarySliderFillColourId,   juce::Colour (0xffff3b30));
    setColour (juce::Slider::textBoxTextColourId,        juce::Colour (0xffeaeaea));
    setColour (juce::Slider::textBoxOutlineColourId,     juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId,  juce::Colour (0xff1a1a1f));
    setColour (juce::ToggleButton::textColourId,         juce::Colour (0xffeaeaea));
    setColour (juce::ToggleButton::tickColourId,         juce::Colour (0xffff3b30));
    setColour (juce::ToggleButton::tickDisabledColourId, juce::Colour (0xff555555));
    setColour (juce::TextButton::buttonColourId,         juce::Colour (0xff26262e));
    setColour (juce::TextButton::buttonOnColourId,       juce::Colour (0xffff3b30));
    setColour (juce::TextButton::textColourOffId,        juce::Colour (0xfff0f0f5));
    setColour (juce::TextButton::textColourOnId,         juce::Colour (0xffffffff));
}

void MetalLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                         juce::Slider& slider)
{
    const bool isCompact = static_cast<bool> (slider.getProperties().getWithDefault ("compactIO", false));
    const bool isBipolar = static_cast<bool> (slider.getProperties().getWithDefault ("bipolar", false));

    const float pad    = isCompact ? 3.5f : 5.5f;
    const auto radius  = static_cast<float> (juce::jmin (width / 2, height / 2)) - pad;
    const auto centreX = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const auto centreY = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const auto rx      = centreX - radius;
    const auto ry      = centreY - radius;
    const auto rw      = radius * 2.0f;
    const auto angle   = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Background track arc
    juce::Path bgArc;
    bgArc.addCentredArc (centreX, centreY, radius + 2.5f, radius + 2.5f, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xff2c2c35));
    g.strokePath (bgArc, juce::PathStrokeType (isCompact ? 2.2f : 2.8f,
                                               juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    // Knob body
    g.setColour (isCompact ? juce::Colour (0xff1d1d24) : juce::Colour (0xff24242b));
    g.fillEllipse (rx, ry, rw, rw);

    g.setColour (juce::Colour (0xff3c3c46));
    g.drawEllipse (rx, ry, rw, rw, isCompact ? 1.4f : 1.8f);

    // Active value arc (bipolar sweeps from 0 dB center; unipolar sweeps from start)
    float arcStart = rotaryStartAngle;
    if (isBipolar)
    {
        const double zeroNorm = slider.valueToProportionOfLength (0.0);
        arcStart = rotaryStartAngle + static_cast<float> (zeroNorm) * (rotaryEndAngle - rotaryStartAngle);
    }

    juce::Path valueArc;
    valueArc.addCentredArc (centreX, centreY, radius + 2.5f, radius + 2.5f, 0.0f,
                            juce::jmin (arcStart, angle), juce::jmax (arcStart, angle), true);
    g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId));
    g.strokePath (valueArc, juce::PathStrokeType (isCompact ? 2.4f : 3.0f,
                                                  juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

    // Pointer indicator
    juce::Path pointer;
    const float pointerLength    = radius * (isCompact ? 0.60f : 0.64f);
    const float pointerThickness = isCompact ? 2.2f : 2.8f;
    pointer.addRoundedRectangle (-pointerThickness * 0.5f, -radius + 3.0f,
                                 pointerThickness, pointerLength, 1.2f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centreX, centreY));

    g.setColour (juce::Colour (0xfff5f5f5));
    g.fillPath (pointer);
}

//==============================================================================
// ProSpectrumAnalyzer (Pro-Q 3 Style Pre/Post FFT + Live Waveform Toggle)
//==============================================================================
ProSpectrumAnalyzer::ProSpectrumAnalyzer (IronAcousticAudioProcessor& p)
    : processor (p)
{
    preSpectrumDb.fill (-66.0f);
    postSpectrumDb.fill (-66.0f);
    postPeakDb.fill (-66.0f);

    addAndMakeVisible (modeToggleButton);
    modeToggleButton.setTooltip ("Switch between Pro-Q 3 Spectrum and Live Waveshape");
    modeToggleButton.onClick = [this]
    {
        showWaveform = ! showWaveform;
        modeToggleButton.setButtonText (showWaveform ? "WAVE" : "SPEC");
        repaint();
    };

    startTimerHz (30);
}

ProSpectrumAnalyzer::~ProSpectrumAnalyzer()
{
    stopTimer();
}

void ProSpectrumAnalyzer::resized()
{
    modeToggleButton.setBounds (getWidth() - 62, 7, 54, 20);
}

void ProSpectrumAnalyzer::computeSpectrum (const std::array<float, 2048>& timeBuf,
                                           std::array<float, 160>& smoothedDb,
                                           std::array<float, 160>* peakHoldDb)
{
    fftData.fill (0.0f);
    std::copy (timeBuf.begin(), timeBuf.end(), fftData.begin());
    window.multiplyWithWindowingTable (fftData.data(), fftSize);
    fft.performFrequencyOnlyForwardTransform (fftData.data(), true);

    double sr = processor.getSampleRate();
    if (sr <= 0.0)
        sr = 44100.0;

    const float minFreq  = 20.0f;
    const float maxFreq  = 20000.0f;
    const float logRatio = std::log (maxFreq / minFreq);
    const int   maxBin   = fftSize / 2;
    const float normDiv  = static_cast<float> (fftSize) * 0.25f;

    for (int i = 0; i < numPoints; ++i)
    {
        const float x0 = static_cast<float> (i) / static_cast<float> (numPoints - 1);
        const float x1 = static_cast<float> (juce::jmin (numPoints - 1, i + 1)) / static_cast<float> (numPoints - 1);

        const float f0 = minFreq * std::exp (x0 * logRatio);
        const float f1 = minFreq * std::exp (x1 * logRatio);

        const float b0f = f0 * static_cast<float> (fftSize) / static_cast<float> (sr);
        const float b1f = f1 * static_cast<float> (fftSize) / static_cast<float> (sr);

        float mag = 0.0f;
        if (b1f - b0f <= 1.0f)
        {
            const int idx0   = juce::jlimit (0, maxBin - 1, static_cast<int> (b0f));
            const int idx1   = juce::jmin (maxBin, idx0 + 1);
            const float frac = juce::jlimit (0.0f, 1.0f, b0f - static_cast<float> (idx0));
            mag = fftData[static_cast<size_t> (idx0)] * (1.0f - frac)
                + fftData[static_cast<size_t> (idx1)] * frac;
        }
        else
        {
            const int startBin = juce::jlimit (0, maxBin, static_cast<int> (std::floor (b0f)));
            const int endBin   = juce::jlimit (startBin, maxBin, static_cast<int> (std::ceil (b1f)));
            for (int b = startBin; b <= endBin; ++b)
                mag = juce::jmax (mag, fftData[static_cast<size_t> (b)]);
        }

        const float db = juce::jlimit (-66.0f, 3.0f,
                                       juce::Decibels::gainToDecibels (mag / normDiv, -72.0f));

        const float prev  = smoothedDb[static_cast<size_t> (i)];
        const float alpha = (db > prev) ? 0.55f : 0.16f;
        const float next  = prev + alpha * (db - prev);
        smoothedDb[static_cast<size_t> (i)] = next;

        if (peakHoldDb != nullptr)
        {
            float& pk = (*peakHoldDb)[static_cast<size_t> (i)];
            pk = juce::jmax (next, pk - 0.35f);
        }
    }
}

void ProSpectrumAnalyzer::timerCallback()
{
    auto& fifo = processor.getAnalyzerFifo();
    const int pulled = fifo.pullSamples (pullPre.data(), pullPost.data(), static_cast<int> (pullPre.size()));

    if (pulled > 0)
    {
        if (pulled >= fftSize)
        {
            const int offset = pulled - fftSize;
            std::copy_n (pullPre.begin()  + offset, fftSize, preTimeBuf.begin());
            std::copy_n (pullPost.begin() + offset, fftSize, postTimeBuf.begin());
        }
        else
        {
            const int keep = fftSize - pulled;
            std::memmove (preTimeBuf.data(),  preTimeBuf.data()  + pulled, static_cast<size_t> (keep) * sizeof (float));
            std::memmove (postTimeBuf.data(), postTimeBuf.data() + pulled, static_cast<size_t> (keep) * sizeof (float));
            std::copy_n (pullPre.begin(),  pulled, preTimeBuf.begin()  + keep);
            std::copy_n (pullPost.begin(), pulled, postTimeBuf.begin() + keep);
        }
    }
    else
    {
        for (float& s : preTimeBuf)  s *= 0.85f;
        for (float& s : postTimeBuf) s *= 0.85f;
    }

    if (! showWaveform)
    {
        computeSpectrum (preTimeBuf,  preSpectrumDb,  nullptr);
        computeSpectrum (postTimeBuf, postSpectrumDb, &postPeakDb);
    }

    repaint();
}

void ProSpectrumAnalyzer::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Deep Pro-Q 3 style dark canvas
    g.setColour (juce::Colour (0xff0b0c10));
    g.fillRoundedRectangle (bounds, 6.0f);

    g.setColour (juce::Colour (0xff262833));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

    const auto plot = bounds.reduced (10.0f, 8.0f);
    const float left   = plot.getX();
    const float right  = plot.getRight();
    const float top    = plot.getY();
    const float bottom = plot.getBottom() - 14.0f;
    const float plotW  = right - left;
    const float plotH  = bottom - top;

    if (! showWaveform)
    {
        // Horizontal dB grid (-60, -45, -30, -15, 0 dB)
        const float minDb = -66.0f;
        const float maxDb = 3.0f;
        auto dbToY = [&] (float db)
        {
            const float norm = (db - minDb) / (maxDb - minDb);
            return bottom - juce::jlimit (0.0f, 1.0f, norm) * plotH;
        };

        g.setFont (juce::FontOptions (10.0f));
        for (float db : { -60.0f, -45.0f, -30.0f, -15.0f, 0.0f })
        {
            const float y = dbToY (db);
            g.setColour (juce::Colour (0xff191b24));
            g.drawHorizontalLine (static_cast<int> (y), left, right);
            g.setColour (juce::Colour (0xff585b6e));
            g.drawText (juce::String (static_cast<int> (db)), static_cast<int> (left) + 2,
                        static_cast<int> (y) - 11, 28, 11, juce::Justification::centredLeft);
        }

        // Vertical logarithmic frequency grid
        const float minFreq  = 20.0f;
        const float maxFreq  = 20000.0f;
        const float logRatio = std::log (maxFreq / minFreq);
        auto freqToX = [&] (float f)
        {
            return left + (std::log (f / minFreq) / logRatio) * plotW;
        };

        struct GridFreq { float hz; const char* label; };
        const GridFreq gridFreqs[] = {
            { 50.0f, "50" }, { 100.0f, "100" }, { 200.0f, "200" }, { 500.0f, "500" },
            { 1000.0f, "1k" }, { 2000.0f, "2k" }, { 5000.0f, "5k" }, { 10000.0f, "10k" }
        };

        for (const auto& gf : gridFreqs)
        {
            const float x = freqToX (gf.hz);
            g.setColour (juce::Colour (0xff191b24));
            g.drawVerticalLine (static_cast<int> (x), top, bottom);
            g.setColour (juce::Colour (0xff666a7d));
            g.drawText (gf.label, static_cast<int> (x) - 16, static_cast<int> (bottom) + 2,
                        32, 12, juce::Justification::centred);
        }

        // Build Pre-FX, Post-FX, and Peak-Hold paths
        juce::Path preLine, preFill, postLine, postFill, peakLine;

        for (int i = 0; i < numPoints; ++i)
        {
            const float xNorm = static_cast<float> (i) / static_cast<float> (numPoints - 1);
            const float x     = left + xNorm * plotW;
            const float yPre  = dbToY (preSpectrumDb[static_cast<size_t> (i)]);
            const float yPost = dbToY (postSpectrumDb[static_cast<size_t> (i)]);
            const float yPeak = dbToY (postPeakDb[static_cast<size_t> (i)]);

            if (i == 0)
            {
                preLine.startNewSubPath (x, yPre);
                preFill.startNewSubPath (x, bottom);
                preFill.lineTo (x, yPre);

                postLine.startNewSubPath (x, yPost);
                postFill.startNewSubPath (x, bottom);
                postFill.lineTo (x, yPost);

                peakLine.startNewSubPath (x, yPeak);
            }
            else
            {
                preLine.lineTo (x, yPre);
                preFill.lineTo (x, yPre);

                postLine.lineTo (x, yPost);
                postFill.lineTo (x, yPost);

                peakLine.lineTo (x, yPeak);
            }
        }

        preFill.lineTo (right, bottom);
        preFill.closeSubPath();
        postFill.lineTo (right, bottom);
        postFill.closeSubPath();

        // Pre-FX ghost spectrum (cool grey-blue)
        g.setColour (juce::Colour (0x247c93b8));
        g.fillPath (preFill);
        g.setColour (juce::Colour (0x8090a8cc));
        g.strokePath (preLine, juce::PathStrokeType (1.25f));

        // Post-FX spectrum (glowing Pro-Q style gradient fill)
        juce::ColourGradient postGrad (juce::Colour (0x99ff3b30), 0.0f, top,
                                       juce::Colour (0x14ff9500), 0.0f, bottom, false);
        g.setGradientFill (postGrad);
        g.fillPath (postFill);

        // Peak-hold hairline
        g.setColour (juce::Colour (0x55ffb347));
        g.strokePath (peakLine, juce::PathStrokeType (1.0f));

        // Crisp Post-FX top curve
        g.setColour (juce::Colour (0xffff5c4d));
        g.strokePath (postLine, juce::PathStrokeType (1.8f));
    }
    else
    {
        // Live Triggered Oscilloscope Waveshape View (Pre vs Post)
        const float midY = top + plotH * 0.5f;
        const float amp  = plotH * 0.44f;

        // Zero & ceiling guides
        g.setColour (juce::Colour (0xff232531));
        g.drawHorizontalLine (static_cast<int> (midY), left, right);
        g.setColour (juce::Colour (0xff191b24));
        g.drawHorizontalLine (static_cast<int> (midY - amp), left, right);
        g.drawHorizontalLine (static_cast<int> (midY + amp), left, right);

        // Find rising zero-crossing trigger in Post buffer for rock-steady waveform lock
        const int windowSamples = 512;
        int trigger = fftSize - windowSamples;
        const int searchStart = fftSize / 2;
        const int searchEnd   = fftSize - windowSamples - 1;
        for (int i = searchStart; i < searchEnd; ++i)
        {
            if (postTimeBuf[static_cast<size_t> (i)] <= 0.0f && postTimeBuf[static_cast<size_t> (i + 1)] > 0.0f)
            {
                trigger = i;
                break;
            }
        }

        juce::Path preWave, postWave;
        for (int i = 0; i < windowSamples; ++i)
        {
            const float x = left + (static_cast<float> (i) / static_cast<float> (windowSamples - 1)) * plotW;
            const float yPre  = midY - juce::jlimit (-1.0f, 1.0f, preTimeBuf[static_cast<size_t> (trigger + i)])  * amp;
            const float yPost = midY - juce::jlimit (-1.0f, 1.0f, postTimeBuf[static_cast<size_t> (trigger + i)]) * amp;

            if (i == 0)
            {
                preWave.startNewSubPath (x, yPre);
                postWave.startNewSubPath (x, yPost);
            }
            else
            {
                preWave.lineTo (x, yPre);
                postWave.lineTo (x, yPost);
            }
        }

        g.setColour (juce::Colour (0x7890a8cc));
        g.strokePath (preWave, juce::PathStrokeType (1.3f));

        g.setColour (juce::Colour (0xffff4d40));
        g.strokePath (postWave, juce::PathStrokeType (2.0f));

        g.setFont (juce::FontOptions (10.0f));
        g.setColour (juce::Colour (0xff666a7d));
        g.drawText ("WAVESHAPE OSCILLOSCOPE  (+/- 0 dBFS)", static_cast<int> (left),
                    static_cast<int> (bottom) + 1, 260, 12, juce::Justification::centredLeft);
    }

    // Legend in top-left of analyzer
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.setColour (juce::Colour (0xff90a8cc));
    g.drawText ("PRE", static_cast<int> (left) + 34, static_cast<int> (top) + 1, 30, 13, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xffff5c4d));
    g.drawText ("POST", static_cast<int> (left) + 66, static_cast<int> (top) + 1, 38, 13, juce::Justification::centredLeft);
}

//==============================================================================
// IronAcousticAudioProcessorEditor
//==============================================================================
IronAcousticAudioProcessorEditor::IronAcousticAudioProcessorEditor (IronAcousticAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), analyzer (p)
{
    setLookAndFeel (&metalLookAndFeel);

    addAndMakeVisible (analyzer);

    const auto crimson = juce::Colour (0xffff3b30);
    const auto steel   = juce::Colour (0xffd9465a);

    // Row 1: Dynamics & Drive
    configureKnob (gateSlider,    gateLabel,    "GATE",  crimson);
    configureKnob (compSlider,    compLabel,    "COMP",  juce::Colour (0xfff97316));
    configureKnob (driveSlider,   driveLabel,   "DRIVE", crimson);
    configureKnob (clipperSlider, clipperLabel, "CLIP",  juce::Colour (0xffe11d48));

    // Row 2: 4-Band EQ (bipolar arcs centered at 0 dB)
    configureKnob (lowSlider,   lowLabel,   "LOW",    steel, true);
    configureKnob (loMidSlider, loMidLabel, "LO MID", steel, true);
    configureKnob (hiMidSlider, hiMidLabel, "HI MID", steel, true);
    configureKnob (highSlider,  highLabel,  "HIGH",   steel, true);

    // Row 3: 5 Weird Tone Mutations + Overlord
    configureKnob (darkSlider,     darkLabel,     "DARK",     juce::Colour (0xff8b5cf6));
    configureKnob (noisySlider,    noisyLabel,    "NOISY",    juce::Colour (0xfff59e0b));
    configureKnob (sludgeSlider,   sludgeLabel,   "SLUDGE",   juce::Colour (0xff84cc16));
    configureKnob (harshSlider,    harshLabel,    "HARSH",    juce::Colour (0xffff4500));
    configureKnob (coldSlider,     coldLabel,     "COLD",     juce::Colour (0xff38bdf8));
    configureKnob (overlordSlider, overlordLabel, "OVERLORD", juce::Colour (0xfffacc15));

    addAndMakeVisible (cabSimButton);

    // Bottom-Right FabFilter-Style Input & Output Gains
    configureMiniIOKnob (inputGainSlider,  inputGainLabel,  "IN",  juce::Colour (0xff38bdf8));
    configureMiniIOKnob (outputGainSlider, outputGainLabel, "OUT", juce::Colour (0xffff5c4d));

    auto& apvts = audioProcessor.apvts;
    inputGainAtt  = std::make_unique<SliderAttachment> (apvts, "inputGain", inputGainSlider);
    outputGainAtt = std::make_unique<SliderAttachment> (apvts, "output",    outputGainSlider);

    gateAtt       = std::make_unique<SliderAttachment> (apvts, "gate",      gateSlider);
    compAtt       = std::make_unique<SliderAttachment> (apvts, "comp",      compSlider);
    driveAtt      = std::make_unique<SliderAttachment> (apvts, "drive",     driveSlider);
    clipperAtt    = std::make_unique<SliderAttachment> (apvts, "clipper",   clipperSlider);

    lowAtt        = std::make_unique<SliderAttachment> (apvts, "low",       lowSlider);
    loMidAtt      = std::make_unique<SliderAttachment> (apvts, "loMid",     loMidSlider);
    hiMidAtt      = std::make_unique<SliderAttachment> (apvts, "hiMid",     hiMidSlider);
    highAtt       = std::make_unique<SliderAttachment> (apvts, "high",      highSlider);

    darkAtt       = std::make_unique<SliderAttachment> (apvts, "dark",      darkSlider);
    noisyAtt      = std::make_unique<SliderAttachment> (apvts, "noisy",     noisySlider);
    sludgeAtt     = std::make_unique<SliderAttachment> (apvts, "sludge",    sludgeSlider);
    harshAtt      = std::make_unique<SliderAttachment> (apvts, "harsh",     harshSlider);
    coldAtt       = std::make_unique<SliderAttachment> (apvts, "cold",      coldSlider);
    overlordAtt   = std::make_unique<SliderAttachment> (apvts, "overlord",  overlordSlider);

    cabSimAtt     = std::make_unique<ButtonAttachment> (apvts, "cabSim",    cabSimButton);

    // Standalone Audio Test Bar (WAV / MP3 / FLAC / AIFF) — hidden in Studio One VST3
    if (audioProcessor.isStandalone())
    {
        audioProcessor.tryAutoLoadLastTestAudio();

        addAndMakeVisible (loadAudioButton);
        addAndMakeVisible (playAudioButton);
        addAndMakeVisible (audioFileLabel);

        playAudioButton.setClickingTogglesState (true);
        audioFileLabel.setFont (juce::FontOptions (11.5f));
        audioFileLabel.setColour (juce::Label::textColourId, juce::Colour (0xffb0b0bc));
        audioFileLabel.setJustificationType (juce::Justification::centredLeft);

        if (audioProcessor.hasTestAudioLoaded())
        {
            const bool playing = audioProcessor.isTestAudioPlaying();
            playAudioButton.setToggleState (playing, juce::dontSendNotification);
            playAudioButton.setButtonText (playing ? "STOP" : "PLAY");
            audioFileLabel.setText (audioProcessor.getLoadedTestAudioName(), juce::dontSendNotification);
        }
        else
        {
            audioFileLabel.setText ("Load .wav or .mp3 to loop-test", juce::dontSendNotification);
        }

        loadAudioButton.onClick = [this]
        {
            audioFileChooser = std::make_unique<juce::FileChooser> (
                "Select Acoustic Guitar Audio File (WAV / MP3 / FLAC / AIFF)",
                juce::File{},
                "*.wav;*.mp3;*.aiff;*.aif;*.flac");

            const auto flags = juce::FileBrowserComponent::openMode
                             | juce::FileBrowserComponent::canSelectFiles;

            juce::Component::SafePointer<IronAcousticAudioProcessorEditor> safeThis (this);
            audioFileChooser->launchAsync (flags, [safeThis] (const juce::FileChooser& fc)
            {
                if (safeThis == nullptr)
                    return;

                const auto file = fc.getResult();
                if (file.existsAsFile())
                {
                    if (safeThis->audioProcessor.loadTestAudioFile (file))
                    {
                        safeThis->audioProcessor.setTestAudioPlaying (true);
                        safeThis->playAudioButton.setToggleState (true, juce::dontSendNotification);
                        safeThis->playAudioButton.setButtonText ("STOP");
                        safeThis->audioFileLabel.setText (file.getFileName(), juce::dontSendNotification);
                    }
                    else
                    {
                        safeThis->audioFileLabel.setText ("Failed to decode audio file", juce::dontSendNotification);
                    }
                }
            });
        };

        playAudioButton.onClick = [this]
        {
            if (! audioProcessor.hasTestAudioLoaded())
            {
                playAudioButton.setToggleState (false, juce::dontSendNotification);
                audioFileLabel.setText ("Click LOAD AUDIO first", juce::dontSendNotification);
                return;
            }

            const bool shouldPlay = playAudioButton.getToggleState();
            audioProcessor.setTestAudioPlaying (shouldPlay);
            playAudioButton.setButtonText (shouldPlay ? "STOP" : "PLAY");
        };
    }

    setSize (760, 648);
}

IronAcousticAudioProcessorEditor::~IronAcousticAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void IronAcousticAudioProcessorEditor::configureKnob (juce::Slider& slider, juce::Label& label,
                                                      const juce::String& title,
                                                      juce::Colour accentColour, bool bipolar)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 18);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accentColour);
    slider.getProperties().set ("bipolar", bipolar);
    addAndMakeVisible (slider);

    label.setText (title, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    label.setColour (juce::Label::textColourId, juce::Colour (0xffc2c2cc));
    addAndMakeVisible (label);
}

void IronAcousticAudioProcessorEditor::configureMiniIOKnob (juce::Slider& slider, juce::Label& label,
                                                            const juce::String& title,
                                                            juce::Colour accentColour)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, 20);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accentColour);
    slider.getProperties().set ("compactIO", true);
    slider.getProperties().set ("bipolar", true);
    addAndMakeVisible (slider);

    label.setText (title, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centredRight);
    label.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    label.setColour (juce::Label::textColourId, accentColour.withAlpha (0.9f));
    addAndMakeVisible (label);
}

void IronAcousticAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff121216));

    // Top crimson accent bar
    g.setColour (juce::Colour (0xffff3b30));
    g.fillRect (0, 0, getWidth(), 4);

    // Header
    g.setColour (juce::Colour (0xfff2f2f5));
    g.setFont (juce::FontOptions (21.0f, juce::Font::bold));
    g.drawText ("IRON ACOUSTIC", 24, 12, 260, 24, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff848696));
    g.setFont (juce::FontOptions (11.5f));
    g.drawText ("HIGH-GAIN ACOUSTIC DISTORTION & MUTATION SUITE", 24, 34, 360, 15, juce::Justification::centredLeft);

    // Row Dividers & Section Headers
    g.setColour (juce::Colour (0xff24252e));
    g.drawHorizontalLine (332, 24.0f, static_cast<float> (getWidth() - 24));
    g.drawHorizontalLine (452, 24.0f, static_cast<float> (getWidth() - 24));

    g.setColour (juce::Colour (0xff6e7080));
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("DYNAMICS & SATURATION", 24, 214, 200, 14, juce::Justification::centredLeft);
    g.drawText ("4-BAND TONE STACK",     24, 336, 200, 14, juce::Justification::centredLeft);
    g.drawText ("TONE MUTATIONS & OVERLORD", 24, 456, 240, 14, juce::Justification::centredLeft);

    // Bottom FabFilter-style I/O Footer Bar
    g.setColour (juce::Colour (0xff181920));
    g.fillRect (0, 590, getWidth(), getHeight() - 590);
    g.setColour (juce::Colour (0xff2b2d38));
    g.drawHorizontalLine (590, 0.0f, static_cast<float> (getWidth()));

    // Subtle VST3 footer status on left when not in Standalone
    if (! audioProcessor.isStandalone())
    {
        g.setColour (juce::Colour (0xff6a6d7e));
        g.setFont (juce::FontOptions (11.0f));
        g.drawText ("4x OVERSAMPLED  |  REAL-TIME SPECTRUM & WAVESHAPE", 24, 608, 360, 22,
                    juce::Justification::centredLeft);
    }
}

void IronAcousticAudioProcessorEditor::resized()
{
    cabSimButton.setBounds (getWidth() - 150, 15, 126, 26);

    // Pro-Q 3 Style Analyzer
    analyzer.setBounds (24, 54, getWidth() - 48, 154);

    auto placeKnob = [] (juce::Slider& s, juce::Label& l, int x, int y, int w, int h)
    {
        l.setBounds (x, y, w, 16);
        s.setBounds (x, y + 16, w, h - 16);
    };

    // Row 1: Gate, Comp, Drive, Clipper
    const int row1Y = 230;
    const int r1W   = 150;
    const int r1X   = (getWidth() - r1W * 4) / 2;
    placeKnob (gateSlider,    gateLabel,    r1X,           row1Y, r1W, 96);
    placeKnob (compSlider,    compLabel,    r1X + r1W,     row1Y, r1W, 96);
    placeKnob (driveSlider,   driveLabel,   r1X + r1W * 2, row1Y, r1W, 96);
    placeKnob (clipperSlider, clipperLabel, r1X + r1W * 3, row1Y, r1W, 96);

    // Row 2: Low, Lo Mid, Hi Mid, High
    const int row2Y = 352;
    const int r2W   = 150;
    const int r2X   = (getWidth() - r2W * 4) / 2;
    placeKnob (lowSlider,   lowLabel,   r2X,           row2Y, r2W, 96);
    placeKnob (loMidSlider, loMidLabel, r2X + r2W,     row2Y, r2W, 96);
    placeKnob (hiMidSlider, hiMidLabel, r2X + r2W * 2, row2Y, r2W, 96);
    placeKnob (highSlider,  highLabel,  r2X + r2W * 3, row2Y, r2W, 96);

    // Row 3: Dark, Noisy, Sludge, Harsh, Cold, Overlord
    const int row3Y = 474;
    const int mutW  = 118;
    const int mutX  = (getWidth() - mutW * 6) / 2;
    placeKnob (darkSlider,     darkLabel,     mutX,            row3Y, mutW, 104);
    placeKnob (noisySlider,    noisyLabel,    mutX + mutW,     row3Y, mutW, 104);
    placeKnob (sludgeSlider,   sludgeLabel,   mutX + mutW * 2, row3Y, mutW, 104);
    placeKnob (harshSlider,    harshLabel,    mutX + mutW * 3, row3Y, mutW, 104);
    placeKnob (coldSlider,     coldLabel,     mutX + mutW * 4, row3Y, mutW, 104);
    placeKnob (overlordSlider, overlordLabel, mutX + mutW * 5, row3Y, mutW, 104);

    // Bottom Footer: Standalone Audio Player (Left)
    if (audioProcessor.isStandalone())
    {
        loadAudioButton.setBounds (20,  604, 96, 30);
        playAudioButton.setBounds (124, 604, 68, 30);
        audioFileLabel.setBounds  (200, 604, 240, 30);
    }

    // Bottom Footer: FabFilter-Style IN & OUT Gain Knobs (Right)
    inputGainLabel.setBounds   (getWidth() - 284, 609, 26, 20);
    inputGainSlider.setBounds  (getWidth() - 256, 600, 104, 38);

    outputGainLabel.setBounds  (getWidth() - 146, 609, 32, 20);
    outputGainSlider.setBounds (getWidth() - 112, 600, 100, 38);
}