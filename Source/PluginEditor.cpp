#include "PluginEditor.h"
#include <algorithm>
#include <cmath>
#include <cstring>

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
    setColour (juce::TextButton::buttonColourId,         juce::Colour (0xff24252e));
    setColour (juce::TextButton::buttonOnColourId,       juce::Colour (0xffff3b30));
    setColour (juce::TextButton::textColourOffId,        juce::Colour (0xfff0f0f5));
    setColour (juce::TextButton::textColourOnId,         juce::Colour (0xffffffff));
    setColour (juce::ComboBox::backgroundColourId,       juce::Colour (0xff1c1d24));
    setColour (juce::ComboBox::outlineColourId,          juce::Colour (0xff353745));
    setColour (juce::ComboBox::textColourId,             juce::Colour (0xfff0f1f6));
    setColour (juce::ComboBox::arrowColourId,            juce::Colour (0xffff5c4d));
    setColour (juce::PopupMenu::backgroundColourId,      juce::Colour (0xff181920));
    setColour (juce::PopupMenu::textColourId,            juce::Colour (0xffe8eaf0));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xffff3b30));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colour (0xffffffff));
}

void MetalLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                         juce::Slider& slider)
{
    const bool isCompact = static_cast<bool> (slider.getProperties().getWithDefault ("compactIO", false));
    const bool isBipolar = static_cast<bool> (slider.getProperties().getWithDefault ("bipolar", false));
    const bool isHero    = static_cast<bool> (slider.getProperties().getWithDefault ("heroDrive", false));

    const float pad    = isCompact ? 3.5f : (isHero ? 7.0f : 5.5f);
    const auto radius  = juce::jmax (6.0f, static_cast<float> (juce::jmin (width / 2, height / 2)) - pad);
    const auto centreX = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const auto centreY = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const auto rx      = centreX - radius;
    const auto ry      = centreY - radius;
    const auto rw      = radius * 2.0f;
    const auto angle   = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const auto accent  = slider.findColour (juce::Slider::rotarySliderFillColourId);

    // Molten outer halo for the standout Hero DRIVE knob
    if (isHero)
    {
        const float glowRadius = radius + 6.5f;
        juce::ColourGradient halo (accent.withAlpha (0.28f + sliderPos * 0.25f), centreX, centreY,
                                   accent.withAlpha (0.0f), centreX + glowRadius, centreY, true);
        g.setGradientFill (halo);
        g.fillEllipse (centreX - glowRadius, centreY - glowRadius, glowRadius * 2.0f, glowRadius * 2.0f);
    }

    // Background track arc
    const float arcRadius = radius + (isHero ? 4.0f : 2.5f);
    juce::Path bgArc;
    bgArc.addCentredArc (centreX, centreY, arcRadius, arcRadius, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xff2c2c35));
    g.strokePath (bgArc, juce::PathStrokeType (isHero ? 4.2f : (isCompact ? 2.2f : 2.8f),
                                               juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    // Knob body
    if (isHero)
    {
        juce::ColourGradient bodyGrad (juce::Colour (0xff342327), centreX, ry,
                                       juce::Colour (0xff19161a), centreX, ry + rw, false);
        g.setGradientFill (bodyGrad);
        g.fillEllipse (rx, ry, rw, rw);

        g.setColour (accent.withAlpha (0.85f));
        g.drawEllipse (rx, ry, rw, rw, 2.2f);
    }
    else
    {
        g.setColour (isCompact ? juce::Colour (0xff1d1d24) : juce::Colour (0xff24242b));
        g.fillEllipse (rx, ry, rw, rw);

        g.setColour (juce::Colour (0xff3c3c46));
        g.drawEllipse (rx, ry, rw, rw, isCompact ? 1.4f : 1.8f);
    }

    // Active value arc
    float arcStart = rotaryStartAngle;
    if (isBipolar)
    {
        const double zeroNorm = slider.valueToProportionOfLength (0.0);
        arcStart = rotaryStartAngle + static_cast<float> (zeroNorm) * (rotaryEndAngle - rotaryStartAngle);
    }

    juce::Path valueArc;
    valueArc.addCentredArc (centreX, centreY, arcRadius, arcRadius, 0.0f,
                            juce::jmin (arcStart, angle), juce::jmax (arcStart, angle), true);
    g.setColour (accent);
    g.strokePath (valueArc, juce::PathStrokeType (isHero ? 4.4f : (isCompact ? 2.4f : 3.0f),
                                                  juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

    // Pointer indicator
    juce::Path pointer;
    const float pointerLength    = radius * (isHero ? 0.68f : (isCompact ? 0.60f : 0.64f));
    const float pointerThickness = isHero ? 3.8f : (isCompact ? 2.2f : 2.8f);
    pointer.addRoundedRectangle (-pointerThickness * 0.5f, -radius + 3.5f,
                                 pointerThickness, pointerLength, 1.5f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centreX, centreY));

    g.setColour (isHero ? juce::Colour (0xffffffff) : juce::Colour (0xfff5f5f5));
    g.fillPath (pointer);
}

//==============================================================================
// ProSpectrumAnalyzer (Tall 4096-pt Pro-Q 3 Style Pre/Post FFT + Live Waveform)
//==============================================================================
ProSpectrumAnalyzer::ProSpectrumAnalyzer (FSDistortion1AudioProcessor& p)
    : processor (p)
{
    preSpectrumDb.fill (-78.0f);
    postSpectrumDb.fill (-78.0f);
    postPeakDb.fill (-78.0f);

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
    modeToggleButton.setBounds (getWidth() - 64, 8, 54, 20);
}

void ProSpectrumAnalyzer::mouseMove (const juce::MouseEvent& event)
{
    mouseInside = true;
    hoverPos    = event.position;
}

void ProSpectrumAnalyzer::mouseExit (const juce::MouseEvent&)
{
    mouseInside = false;
}

juce::String ProSpectrumAnalyzer::freqToNoteName (float freqHz)
{
    static const char* noteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    if (freqHz <= 16.0f)
        return {};

    const int midi = static_cast<int> (std::round (69.0 + 12.0 * std::log2 (static_cast<double> (freqHz) / 440.0)));
    const int note = ((midi % 12) + 12) % 12;
    const int oct  = (midi / 12) - 1;
    return juce::String (noteNames[note]) + juce::String (oct);
}

void ProSpectrumAnalyzer::computeSpectrum (const std::array<float, 4096>& timeBuf,
                                           std::array<float, 320>& smoothedDb,
                                           std::array<float, 320>* peakHoldDb)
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

        // Pro-Q 3 style +3 dB/oct visual tilt centered around 1 kHz for clear high-end harmonic detail
        const float fMid   = std::sqrt (f0 * f1);
        const float tiltDb = 3.0f * std::log2 (fMid / 1000.0f);
        const float rawDb  = juce::Decibels::gainToDecibels (mag / normDiv, -84.0f) + tiltDb;
        const float db     = juce::jlimit (-78.0f, 3.0f, rawDb);

        const float prev  = smoothedDb[static_cast<size_t> (i)];
        const float alpha = (db > prev) ? 0.52f : 0.14f;
        const float next  = prev + alpha * (db - prev);
        smoothedDb[static_cast<size_t> (i)] = next;

        if (peakHoldDb != nullptr)
        {
            float& pk = (*peakHoldDb)[static_cast<size_t> (i)];
            pk = juce::jmax (next, pk - 0.28f);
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
        for (float& s : preTimeBuf)  s *= 0.86f;
        for (float& s : postTimeBuf) s *= 0.86f;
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
    juce::ColourGradient bgGrad (juce::Colour (0xff0c0d12), 0.0f, 0.0f,
                                 juce::Colour (0xff090a0e), 0.0f, bounds.getHeight(), false);
    g.setGradientFill (bgGrad);
    g.fillRoundedRectangle (bounds, 7.0f);

    g.setColour (juce::Colour (0xff272936));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 7.0f, 1.0f);

    const auto plot    = bounds.reduced (12.0f, 9.0f);
    const float left   = plot.getX();
    const float right  = plot.getRight();
    const float top    = plot.getY();
    const float bottom = plot.getBottom() - 16.0f;
    const float plotW  = right - left;
    const float plotH  = bottom - top;

    if (! showWaveform)
    {
        const float minDb = -78.0f;
        const float maxDb = 3.0f;
        auto dbToY = [&] (float db)
        {
            const float norm = (db - minDb) / (maxDb - minDb);
            return bottom - juce::jlimit (0.0f, 1.0f, norm) * plotH;
        };

        // Detailed horizontal dB grid
        g.setFont (juce::FontOptions (10.0f));
        for (float db : { -72.0f, -60.0f, -48.0f, -36.0f, -24.0f, -12.0f, 0.0f })
        {
            const float y = dbToY (db);
            g.setColour (db == 0.0f ? juce::Colour (0xff2c2f3f) : juce::Colour (0xff181a24));
            g.drawHorizontalLine (static_cast<int> (y), left, right);
            g.setColour (juce::Colour (0xff5c6075));
            g.drawText (juce::String (static_cast<int> (db)), static_cast<int> (left) + 2,
                        static_cast<int> (y) - 11, 28, 11, juce::Justification::centredLeft);
        }

        const float minFreq  = 20.0f;
        const float maxFreq  = 20000.0f;
        const float logRatio = std::log (maxFreq / minFreq);
        auto freqToX = [&] (float f)
        {
            return left + (std::log (f / minFreq) / logRatio) * plotW;
        };

        // Subtle minor vertical grid lines
        for (float f : { 40.0f, 60.0f, 80.0f, 150.0f, 400.0f, 700.0f, 1500.0f, 4000.0f, 7000.0f, 12000.0f })
        {
            const float x = freqToX (f);
            g.setColour (juce::Colour (0xff13151e));
            g.drawVerticalLine (static_cast<int> (x), top, bottom);
        }

        // Major vertical frequency grid lines + labels
        struct GridFreq { float hz; const char* label; };
        const GridFreq gridFreqs[] = {
            { 30.0f, "30" }, { 50.0f, "50" }, { 100.0f, "100" }, { 200.0f, "200" },
            { 300.0f, "300" }, { 500.0f, "500" }, { 1000.0f, "1k" }, { 2000.0f, "2k" },
            { 3000.0f, "3k" }, { 5000.0f, "5k" }, { 10000.0f, "10k" }, { 15000.0f, "15k" }
        };

        for (const auto& gf : gridFreqs)
        {
            const float x = freqToX (gf.hz);
            g.setColour (juce::Colour (0xff1d202c));
            g.drawVerticalLine (static_cast<int> (x), top, bottom);
            g.setColour (juce::Colour (0xff6c7086));
            g.drawText (gf.label, static_cast<int> (x) - 16, static_cast<int> (bottom) + 3,
                        32, 12, juce::Justification::centred);
        }

        // Build silky quadratic-smoothed Pre, Post, and Peak-Hold paths
        auto buildSmoothCurve = [&] (const std::array<float, numPoints>& arr, juce::Path& line, juce::Path* fill)
        {
            float prevX = left;
            float prevY = dbToY (arr[0]);
            line.startNewSubPath (prevX, prevY);
            if (fill != nullptr)
            {
                fill->startNewSubPath (prevX, bottom);
                fill->lineTo (prevX, prevY);
            }

            for (int i = 1; i < numPoints; ++i)
            {
                const float x = left + (static_cast<float> (i) / static_cast<float> (numPoints - 1)) * plotW;
                const float y = dbToY (arr[static_cast<size_t> (i)]);
                const float midX = 0.5f * (prevX + x);
                const float midY = 0.5f * (prevY + y);

                line.quadraticTo (prevX, prevY, midX, midY);
                if (fill != nullptr)
                    fill->quadraticTo (prevX, prevY, midX, midY);

                prevX = x;
                prevY = y;
            }

            line.lineTo (prevX, prevY);
            if (fill != nullptr)
            {
                fill->lineTo (prevX, prevY);
                fill->lineTo (right, bottom);
                fill->closeSubPath();
            }
        };

        juce::Path preLine, preFill, postLine, postFill, peakLine;
        buildSmoothCurve (preSpectrumDb,  preLine,  &preFill);
        buildSmoothCurve (postSpectrumDb, postLine, &postFill);
        buildSmoothCurve (postPeakDb,     peakLine, nullptr);

        // Pre-FX ghost spectrum
        g.setColour (juce::Colour (0x227c93b8));
        g.fillPath (preFill);
        g.setColour (juce::Colour (0x8590a8cc));
        g.strokePath (preLine, juce::PathStrokeType (1.2f));

        // Post-FX Pro-Q style glowing fill
        juce::ColourGradient postGrad (juce::Colour (0xa8ff3b30), 0.0f, top,
                                       juce::Colour (0x12ff9500), 0.0f, bottom, false);
        g.setGradientFill (postGrad);
        g.fillPath (postFill);

        // Peak-hold hairline
        g.setColour (juce::Colour (0x5effb347));
        g.strokePath (peakLine, juce::PathStrokeType (1.0f));

        // Crisp Post-FX foreground line
        g.setColour (juce::Colour (0xffff5c4d));
        g.strokePath (postLine, juce::PathStrokeType (1.85f));

        // Pro-Q 3 style interactive hover crosshair (Hz, Note, dB)
        if (mouseInside && hoverPos.x >= left && hoverPos.x <= right && hoverPos.y >= top && hoverPos.y <= bottom)
        {
            g.setColour (juce::Colour (0x44ffffff));
            g.drawVerticalLine (static_cast<int> (hoverPos.x), top, bottom);
            g.drawHorizontalLine (static_cast<int> (hoverPos.y), left, right);

            const float xNorm = (hoverPos.x - left) / plotW;
            const float yNorm = (bottom - hoverPos.y) / plotH;
            const float hz    = minFreq * std::exp (xNorm * logRatio);
            const float dbVal = minDb + yNorm * (maxDb - minDb);

            juce::String freqText = (hz >= 1000.0f)
                ? juce::String (hz / 1000.0f, 2) + " kHz"
                : juce::String (static_cast<int> (std::round (hz))) + " Hz";

            const juce::String readout = freqText + " (" + freqToNoteName (hz) + ")  "
                                       + juce::String (dbVal, 1) + " dB";

            const float boxW = 148.0f;
            const float boxH = 18.0f;
            float boxX = hoverPos.x + 8.0f;
            if (boxX + boxW > right - 68.0f)
                boxX = hoverPos.x - boxW - 8.0f;
            float boxY = juce::jlimit (top + 2.0f, bottom - boxH - 2.0f, hoverPos.y - 22.0f);

            g.setColour (juce::Colour (0xd914161f));
            g.fillRoundedRectangle (boxX, boxY, boxW, boxH, 4.0f);
            g.setColour (juce::Colour (0xff3c4054));
            g.drawRoundedRectangle (boxX, boxY, boxW, boxH, 4.0f, 1.0f);
            g.setColour (juce::Colour (0xfff0f2f8));
            g.setFont (juce::FontOptions (10.5f));
            g.drawText (readout, static_cast<int> (boxX) + 5, static_cast<int> (boxY),
                        static_cast<int> (boxW) - 10, static_cast<int> (boxH), juce::Justification::centredLeft);
        }
    }
    else
    {
        // Tall Live Triggered Oscilloscope Waveshape View
        const float midY = top + plotH * 0.5f;
        const float amp  = plotH * 0.45f;

        g.setColour (juce::Colour (0xff262936));
        g.drawHorizontalLine (static_cast<int> (midY), left, right);

        for (float level : { -1.0f, -0.5f, 0.5f, 1.0f })
        {
            const float y = midY - level * amp;
            g.setColour (juce::Colour (0xff181a24));
            g.drawHorizontalLine (static_cast<int> (y), left, right);
        }

        const int windowSamples = 640;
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
        g.strokePath (postWave, juce::PathStrokeType (2.1f));

        g.setFont (juce::FontOptions (10.0f));
        g.setColour (juce::Colour (0xff6c7086));
        g.drawText ("LIVE WAVESHAPE OSCILLOSCOPE  (+/- 0 dBFS)", static_cast<int> (left),
                    static_cast<int> (bottom) + 2, 280, 12, juce::Justification::centredLeft);
    }

    // Legend in top-left of analyzer
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.setColour (juce::Colour (0xff90a8cc));
    g.drawText ("PRE", static_cast<int> (left) + 34, static_cast<int> (top) + 1, 30, 13, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xffff5c4d));
    g.drawText ("POST", static_cast<int> (left) + 66, static_cast<int> (top) + 1, 38, 13, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xff5c6075));
    g.setFont (juce::FontOptions (10.0f));
    g.drawText ("4096-PT FFT  |  3 dB/OCT", static_cast<int> (left) + 114, static_cast<int> (top) + 1, 160, 13, juce::Justification::centredLeft);
}

//==============================================================================
// FSDistortion1AudioProcessorEditor
//==============================================================================
FSDistortion1AudioProcessorEditor::FSDistortion1AudioProcessorEditor (FSDistortion1AudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), analyzer (p)
{
    setLookAndFeel (&metalLookAndFeel);

    // Header FabFilter-style Preset Selector (< [Preset Dropdown] >)
    addAndMakeVisible (prevPresetButton);
    addAndMakeVisible (presetComboBox);
    addAndMakeVisible (nextPresetButton);
    addAndMakeVisible (cabSimButton);

    const auto& presets = audioProcessor.getFactoryPresets();
    for (int i = 0; i < static_cast<int> (presets.size()); ++i)
        presetComboBox.addItem (presets[static_cast<size_t> (i)].name, i + 1);

    presetComboBox.setSelectedId (audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);

    presetComboBox.onChange = [this]
    {
        const int idx = presetComboBox.getSelectedId() - 1;
        if (idx >= 0)
            audioProcessor.applyPreset (idx);
    };

    prevPresetButton.onClick = [this]
    {
        const int count = audioProcessor.getNumPrograms();
        if (count > 0)
            selectPresetByIndex ((audioProcessor.getCurrentProgram() - 1 + count) % count);
    };

    nextPresetButton.onClick = [this]
    {
        const int count = audioProcessor.getNumPrograms();
        if (count > 0)
            selectPresetByIndex ((audioProcessor.getCurrentProgram() + 1) % count);
    };

    // Tall High-Detail Analyzer
    addAndMakeVisible (analyzer);

    const auto steel = juce::Colour (0xffd9465a);

    // Row 1: Gate, Comp, Tremolo, Clip + Standout Far-Right Hero DRIVE
    configureKnob (gateSlider,    gateLabel,    "GATE",    juce::Colour (0xffe05252));
    configureKnob (compSlider,    compLabel,    "COMP",    juce::Colour (0xfff97316));
    configureKnob (tremoloSlider, tremoloLabel, "TREMOLO", juce::Colour (0xffc084fc));
    configureKnob (clipperSlider, clipperLabel, "CLIP",    juce::Colour (0xffe11d48));
    configureKnob (driveSlider,   driveLabel,   "DRIVE",   juce::Colour (0xffff2e20), false, true);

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

    // Bottom-Right FabFilter-Style Input & Output Gains
    configureMiniIOKnob (inputGainSlider,  inputGainLabel,  "IN",  juce::Colour (0xff38bdf8));
    configureMiniIOKnob (outputGainSlider, outputGainLabel, "OUT", juce::Colour (0xffff5c4d));

    auto& apvts = audioProcessor.apvts;
    inputGainAtt  = std::make_unique<SliderAttachment> (apvts, "inputGain", inputGainSlider);
    outputGainAtt = std::make_unique<SliderAttachment> (apvts, "output",    outputGainSlider);

    gateAtt       = std::make_unique<SliderAttachment> (apvts, "gate",      gateSlider);
    compAtt       = std::make_unique<SliderAttachment> (apvts, "comp",      compSlider);
    tremoloAtt    = std::make_unique<SliderAttachment> (apvts, "tremolo",   tremoloSlider);
    clipperAtt    = std::make_unique<SliderAttachment> (apvts, "clipper",   clipperSlider);
    driveAtt      = std::make_unique<SliderAttachment> (apvts, "drive",     driveSlider);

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

    // Standalone Audio Test Bar (WAV / MP3 / FLAC / AIFF) — hidden inside Studio One VST3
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

            juce::Component::SafePointer<FSDistortion1AudioProcessorEditor> safeThis (this);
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

    setSize (820, 756);
}

FSDistortion1AudioProcessorEditor::~FSDistortion1AudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void FSDistortion1AudioProcessorEditor::selectPresetByIndex (int index)
{
    audioProcessor.applyPreset (index);
    presetComboBox.setSelectedId (index + 1, juce::dontSendNotification);
}

void FSDistortion1AudioProcessorEditor::configureKnob (juce::Slider& slider, juce::Label& label,
                                                       const juce::String& title,
                                                       juce::Colour accentColour,
                                                       bool bipolar, bool heroDrive)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, heroDrive ? 74 : 64, heroDrive ? 20 : 18);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accentColour);
    slider.getProperties().set ("bipolar", bipolar);
    slider.getProperties().set ("heroDrive", heroDrive);
    addAndMakeVisible (slider);

    label.setText (title, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (heroDrive ? 14.0f : 11.5f, juce::Font::bold));
    label.setColour (juce::Label::textColourId, heroDrive ? juce::Colour (0xffff5247) : juce::Colour (0xffc2c2cc));
    addAndMakeVisible (label);
}

void FSDistortion1AudioProcessorEditor::configureMiniIOKnob (juce::Slider& slider, juce::Label& label,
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

void FSDistortion1AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff121216));

    // Top crimson accent bar
    g.setColour (juce::Colour (0xffff3b30));
    g.fillRect (0, 0, getWidth(), 4);

    // Header Title
    g.setColour (juce::Colour (0xfff4f5f8));
    g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
    g.drawText ("FS_DISTORTION_1", 24, 12, 210, 22, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff828596));
    g.setFont (juce::FontOptions (10.5f));
    g.drawText ("HEAVY METAL ACOUSTIC DISTORTION", 24, 34, 220, 14, juce::Justification::centredLeft);

    // Subtle highlighted card behind the standout Hero DRIVE knob
    g.setColour (juce::Colour (0xff191518));
    g.fillRoundedRectangle (606.0f, 304.0f, 190.0f, 128.0f, 8.0f);
    g.setColour (juce::Colour (0x55ff3b30));
    g.drawRoundedRectangle (606.0f, 304.0f, 190.0f, 128.0f, 8.0f, 1.2f);

    // Row Dividers & Section Headers
    g.setColour (juce::Colour (0xff24252e));
    g.drawHorizontalLine (440, 24.0f, static_cast<float> (getWidth() - 24));
    g.drawHorizontalLine (564, 24.0f, static_cast<float> (getWidth() - 24));

    g.setColour (juce::Colour (0xff6e7080));
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("DYNAMICS, TREMOLO & CLIP", 24, 304, 220, 14, juce::Justification::centredLeft);
    g.drawText ("4-BAND TONE STACK",        24, 446, 200, 14, juce::Justification::centredLeft);
    g.drawText ("TONE MUTATIONS & OVERLORD", 24, 570, 240, 14, juce::Justification::centredLeft);

    // Bottom FabFilter-style I/O Footer Bar
    g.setColour (juce::Colour (0xff181920));
    g.fillRect (0, 696, getWidth(), getHeight() - 696);
    g.setColour (juce::Colour (0xff2b2d38));
    g.drawHorizontalLine (696, 0.0f, static_cast<float> (getWidth()));

    if (! audioProcessor.isStandalone())
    {
        g.setColour (juce::Colour (0xff6a6d7e));
        g.setFont (juce::FontOptions (11.0f));
        g.drawText ("FS_DISTORTION_1  |  4x OVERSAMPLED  |  PRO SPECTRUM ANALYZER", 24, 715, 420, 22,
                    juce::Justification::centredLeft);
    }
}

void FSDistortion1AudioProcessorEditor::resized()
{
    // Header: FabFilter-style Preset Selector centered + 4x12 Cab Sim on right
    const int presetY = 16;
    const int presetH = 26;
    prevPresetButton.setBounds (272, presetY, 26, presetH);
    presetComboBox.setBounds   (302, presetY, 236, presetH);
    nextPresetButton.setBounds (542, presetY, 26, presetH);

    cabSimButton.setBounds (getWidth() - 150, 16, 126, 26);

    // Taller, High-Detail Pro-Q 3 Style Analyzer (238 px tall)
    analyzer.setBounds (24, 56, getWidth() - 48, 238);

    auto placeKnob = [] (juce::Slider& s, juce::Label& l, int x, int y, int w, int h, int labelH = 16)
    {
        l.setBounds (x, y, w, labelH);
        s.setBounds (x, y + labelH, w, h - labelH);
    };

    // Row 1: Gate, Comp, Tremolo, Clip (left 4) + Standout Hero DRIVE (far right)
    const int row1Y = 324;
    const int r1W   = 140;
    placeKnob (gateSlider,    gateLabel,    24,           row1Y, r1W, 102);
    placeKnob (compSlider,    compLabel,    24 + r1W,     row1Y, r1W, 102);
    placeKnob (tremoloSlider, tremoloLabel, 24 + r1W * 2, row1Y, r1W, 102);
    placeKnob (clipperSlider, clipperLabel, 24 + r1W * 3, row1Y, r1W, 102);

    // Standout far-right Hero DRIVE knob
    placeKnob (driveSlider, driveLabel, 616, 308, 170, 120, 18);

    // Row 2: 4-Band EQ (Low, Lo Mid, Hi Mid, High)
    const int row2Y = 462;
    const int r2W   = 160;
    const int r2X   = (getWidth() - r2W * 4) / 2;
    placeKnob (lowSlider,   lowLabel,   r2X,           row2Y, r2W, 96);
    placeKnob (loMidSlider, loMidLabel, r2X + r2W,     row2Y, r2W, 96);
    placeKnob (hiMidSlider, hiMidLabel, r2X + r2W * 2, row2Y, r2W, 96);
    placeKnob (highSlider,  highLabel,  r2X + r2W * 3, row2Y, r2W, 96);

    // Row 3: Tone Mutations + Overlord
    const int row3Y = 586;
    const int mutW  = 128;
    const int mutX  = (getWidth() - mutW * 6) / 2;
    placeKnob (darkSlider,     darkLabel,     mutX,            row3Y, mutW, 102);
    placeKnob (noisySlider,    noisyLabel,    mutX + mutW,     row3Y, mutW, 102);
    placeKnob (sludgeSlider,   sludgeLabel,   mutX + mutW * 2, row3Y, mutW, 102);
    placeKnob (harshSlider,    harshLabel,    mutX + mutW * 3, row3Y, mutW, 102);
    placeKnob (coldSlider,     coldLabel,     mutX + mutW * 4, row3Y, mutW, 102);
    placeKnob (overlordSlider, overlordLabel, mutX + mutW * 5, row3Y, mutW, 102);

    // Bottom Footer: Standalone Audio Player (Left)
    if (audioProcessor.isStandalone())
    {
        loadAudioButton.setBounds (20,  711, 96, 30);
        playAudioButton.setBounds (124, 711, 68, 30);
        audioFileLabel.setBounds  (200, 711, 300, 30);
    }

    // Bottom Footer: FabFilter-Style IN & OUT Gain Knobs (Right)
    inputGainLabel.setBounds   (getWidth() - 284, 716, 26, 20);
    inputGainSlider.setBounds  (getWidth() - 256, 707, 104, 38);

    outputGainLabel.setBounds  (getWidth() - 146, 716, 32, 20);
    outputGainSlider.setBounds (getWidth() - 112, 707, 100, 38);
}