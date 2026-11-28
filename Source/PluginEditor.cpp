#include "PluginEditor.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace
{
    const juce::Colour kCrimson       (0xff99082c); // Signature #99082c
    const juce::Colour kCrimsonBright (0xffc91240);
    const juce::Colour kCrimsonDim    (0xff5e051b);
    const juce::Colour kDustyRed      (0xffb05353); // Gate, Comp, Tremolo, Clip, Tone Stack
}

//==============================================================================
// MetalLookAndFeel (Share Tech Mono labels + crisp Segoe UI regular numbers)
//==============================================================================
MetalLookAndFeel::MetalLookAndFeel()
{
    setDefaultSansSerifTypefaceName ("Share Tech Mono");

    setColour (juce::Slider::rotarySliderFillColourId,         kCrimson);
    setColour (juce::Slider::trackColourId,                    kDustyRed);
    setColour (juce::Slider::textBoxTextColourId,              juce::Colour (0xffeef0f6));
    setColour (juce::Slider::textBoxOutlineColourId,           juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId,        juce::Colour (0xff191a22));
    setColour (juce::ToggleButton::textColourId,               juce::Colour (0xffeaeaea));
    setColour (juce::ToggleButton::tickColourId,               kCrimsonBright);
    setColour (juce::ToggleButton::tickDisabledColourId,       juce::Colour (0xff555555));
    setColour (juce::TextButton::buttonColourId,               juce::Colour (0xff22232c));
    setColour (juce::TextButton::buttonOnColourId,             kCrimson);
    setColour (juce::TextButton::textColourOffId,              juce::Colour (0xffdfe1ea));
    setColour (juce::TextButton::textColourOnId,               juce::Colour (0xffffffff));
    setColour (juce::ComboBox::backgroundColourId,             juce::Colour (0xff1a1b22));
    setColour (juce::ComboBox::outlineColourId,                juce::Colour (0xff353745));
    setColour (juce::ComboBox::textColourId,                   juce::Colour (0xfff0f1f6));
    setColour (juce::ComboBox::arrowColourId,                  kCrimsonBright);
    setColour (juce::PopupMenu::backgroundColourId,            juce::Colour (0xff16171e));
    setColour (juce::PopupMenu::textColourId,                  juce::Colour (0xffe8eaf0));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, kCrimson);
    setColour (juce::PopupMenu::highlightedTextColourId,       juce::Colour (0xffffffff));
}

juce::Font MetalLookAndFeel::makeTechFont (float height, bool bold)
{
    auto opts = juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain)
                    .withName ("Share Tech Mono");
    return juce::Font (opts);
}

juce::Font MetalLookAndFeel::makeNumberFont (float height)
{
    auto opts = juce::FontOptions (height, juce::Font::plain)
                    .withName ("Segoe UI");
    return juce::Font (opts);
}

juce::Font MetalLookAndFeel::getLabelFont (juce::Label& label)
{
    if (static_cast<bool> (label.getProperties().getWithDefault ("numericFont", false)))
        return makeNumberFont (label.getFont().getHeight() > 0.0f ? label.getFont().getHeight() : 11.5f);

    const float h = label.getFont().getHeight();
    return makeTechFont (h > 0.0f ? h : 12.0f, label.getFont().isBold());
}

juce::Font MetalLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return makeTechFont (juce::jlimit (10.0f, 13.0f, static_cast<float> (buttonHeight) * 0.52f), true);
}

juce::Font MetalLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return makeTechFont (12.5f, false);
}

juce::Font MetalLookAndFeel::getPopupMenuFont()
{
    return makeTechFont (12.5f, false);
}

juce::Label* MetalLookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (slider);
    const bool isMicro   = static_cast<bool> (slider.getProperties().getWithDefault ("microFader", false));
    const bool isCompact = static_cast<bool> (slider.getProperties().getWithDefault ("compactIO",  false));

    l->getProperties().set ("numericFont", true);
    l->setFont (makeNumberFont (isMicro ? 11.0f : (isCompact ? 11.5f : 12.0f)));
    l->setColour (juce::Label::textColourId, juce::Colour (0xffe8eaf2));
    if (isMicro)
    {
        l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        l->setJustificationType (juce::Justification::centredRight);
    }
    return l;
}

void MetalLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                         juce::Slider& slider)
{
    const bool isCompact = static_cast<bool> (slider.getProperties().getWithDefault ("compactIO", false));
    const bool isBipolar = static_cast<bool> (slider.getProperties().getWithDefault ("bipolar",   false));
    const bool isHero    = static_cast<bool> (slider.getProperties().getWithDefault ("heroDrive", false));
    const bool colorFade = static_cast<bool> (slider.getProperties().getWithDefault ("colorFade", false));

    const float pad    = isCompact ? 3.5f : (isHero ? 7.5f : 5.0f);
    const auto radius  = juce::jmax (5.0f, static_cast<float> (juce::jmin (width / 2, height / 2)) - pad);
    const auto centreX = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const auto centreY = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const auto rx      = centreX - radius;
    const auto ry      = centreY - radius;
    const auto rw      = radius * 2.0f;
    const auto angle   = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const auto accent  = slider.findColour (juce::Slider::rotarySliderFillColourId);

    // Outer glow for Hero DRIVE or Color-Fading Mutation Dials
    if (isHero)
    {
        const float glowRadius = radius + 8.0f;
        juce::ColourGradient halo (kCrimsonBright.withAlpha (0.34f + sliderPos * 0.28f), centreX, centreY,
                                   kCrimson.withAlpha (0.0f), centreX + glowRadius, centreY, true);
        g.setGradientFill (halo);
        g.fillEllipse (centreX - glowRadius, centreY - glowRadius, glowRadius * 2.0f, glowRadius * 2.0f);
    }
    else if (colorFade && sliderPos > 0.01f)
    {
        const float glowRadius = radius + 6.5f;
        juce::ColourGradient halo (accent.withAlpha (0.38f * sliderPos), centreX, centreY,
                                   accent.withAlpha (0.0f), centreX + glowRadius, centreY, true);
        g.setGradientFill (halo);
        g.fillEllipse (centreX - glowRadius, centreY - glowRadius, glowRadius * 2.0f, glowRadius * 2.0f);
    }

    const float arcRadius = radius + (isHero ? 4.2f : 2.6f);
    const float trackW    = isHero ? 4.4f : (isCompact ? 2.2f : 3.0f);
    juce::Path bgArc;
    bgArc.addCentredArc (centreX, centreY, arcRadius, arcRadius, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xff2b2c36));
    g.strokePath (bgArc, juce::PathStrokeType (trackW, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    // Knob Body Fill
    juce::Colour pointerColour (0xfff5f5f8);

    if (isHero)
    {
        juce::ColourGradient bodyGrad (juce::Colour (0xff31141c), centreX, ry,
                                       juce::Colour (0xff140c10), centreX, ry + rw, false);
        g.setGradientFill (bodyGrad);
        g.fillEllipse (rx, ry, rw, rw);

        g.setColour (kCrimsonBright);
        g.drawEllipse (rx, ry, rw, rw, 2.2f);
    }
    else if (colorFade)
    {
        // Smoothly fades the knob body from dark metallic charcoal into its respective color as sliderPos -> 1.0
        const juce::Colour baseTop (0xff272831);
        const juce::Colour baseBot (0xff1b1c23);
        const juce::Colour fadeTop = baseTop.interpolatedWith (accent.brighter (0.14f), sliderPos * 0.92f);
        const juce::Colour fadeBot = baseBot.interpolatedWith (accent.darker   (0.18f), sliderPos * 0.88f);

        juce::ColourGradient bodyGrad (fadeTop, centreX, ry, fadeBot, centreX, ry + rw, false);
        g.setGradientFill (bodyGrad);
        g.fillEllipse (rx, ry, rw, rw);

        const juce::Colour rimCol = juce::Colour (0xff3d3e4a).interpolatedWith (accent.brighter (0.35f), sliderPos);
        g.setColour (rimCol);
        g.drawEllipse (rx, ry, rw, rw, 1.8f);

        // Switch pointer to dark obsidian on bright colors (Noisy, Harsh, Cold) when turned up
        const juce::Colour midCol = fadeTop.interpolatedWith (fadeBot, 0.5f);
        if (midCol.getPerceivedBrightness() > 0.56f)
            pointerColour = juce::Colour (0xff121318);
    }
    else
    {
        g.setColour (isCompact ? juce::Colour (0xff1c1d24) : juce::Colour (0xff23242c));
        g.fillEllipse (rx, ry, rw, rw);

        g.setColour (juce::Colour (0xff3c3d48));
        g.drawEllipse (rx, ry, rw, rw, isCompact ? 1.2f : 1.7f);
    }

    // Active Value Arc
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
    g.strokePath (valueArc, juce::PathStrokeType (isHero ? 4.6f : (isCompact ? 2.4f : 3.2f),
                                                  juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

    // Pointer Indicator
    juce::Path pointer;
    const float pointerLength    = radius * (isHero ? 0.68f : 0.60f);
    const float pointerThickness = isHero ? 3.8f : (isCompact ? 2.2f : 2.7f);
    pointer.addRoundedRectangle (-pointerThickness * 0.5f, -radius + 3.2f,
                                 pointerThickness, pointerLength, 1.2f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centreX, centreY));

    g.setColour (pointerColour);
    g.fillPath (pointer);
}

void MetalLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float, float,
                                         const juce::Slider::SliderStyle, juce::Slider& slider)
{
    const bool isMicro = static_cast<bool> (slider.getProperties().getWithDefault ("microFader", false));
    const float midY   = static_cast<float> (y) + static_cast<float> (height) * 0.5f;

    if (isMicro)
    {
        const float left  = static_cast<float> (x) + 3.0f;
        const float right = static_cast<float> (x + width) - 3.0f;
        const float pos   = juce::jlimit (left, right, sliderPos);
        const float trkH  = 5.5f;
        const auto accent = slider.findColour (juce::Slider::trackColourId);

        g.setColour (juce::Colour (0xff262834));
        g.fillRoundedRectangle (left, midY - trkH * 0.5f, right - left, trkH, 2.75f);

        if (pos > left)
        {
            g.setColour (accent);
            g.fillRoundedRectangle (left, midY - trkH * 0.5f, pos - left, trkH, 2.75f);
        }

        g.setColour (juce::Colour (0xfff2f3f7));
        g.fillRoundedRectangle (pos - 2.4f, midY - 6.5f, 4.8f, 13.0f, 2.0f);
        return;
    }

    // Standalone Audio Timeline Scrubber
    const float trackH     = 6.0f;
    const float left       = static_cast<float> (x) + 4.0f;
    const float right      = static_cast<float> (x + width) - 4.0f;
    const float clampedPos = juce::jlimit (left, right, sliderPos);

    g.setColour (juce::Colour (0xff262834));
    g.fillRoundedRectangle (left, midY - trackH * 0.5f, right - left, trackH, 3.0f);

    if (clampedPos > left)
    {
        juce::ColourGradient fillGrad (kCrimson, left, midY, kCrimsonBright, clampedPos, midY, false);
        g.setGradientFill (fillGrad);
        g.fillRoundedRectangle (left, midY - trackH * 0.5f, clampedPos - left, trackH, 3.0f);
    }

    g.setColour (juce::Colour (0xfff4f5f8));
    g.fillEllipse (clampedPos - 5.5f, midY - 5.5f, 11.0f, 11.0f);
    g.setColour (kCrimson);
    g.drawEllipse (clampedPos - 5.5f, midY - 5.5f, 11.0f, 11.0f, 1.8f);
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
    modeToggleButton.setTooltip ("Switch between Spectrum Analyzer and Live Waveshape");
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

    juce::ColourGradient bgGrad (juce::Colour (0xff0b0c11), 0.0f, 0.0f,
                                 juce::Colour (0xff08090d), 0.0f, bounds.getHeight(), false);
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

        g.setFont (MetalLookAndFeel::makeNumberFont (10.5f));
        for (float db : { -72.0f, -60.0f, -48.0f, -36.0f, -24.0f, -12.0f, 0.0f })
        {
            const float y = dbToY (db);
            g.setColour (db == 0.0f ? juce::Colour (0xff2c2f3f) : juce::Colour (0xff181a24));
            g.drawHorizontalLine (static_cast<int> (y), left, right);
            g.setColour (juce::Colour (0xff787d94));
            g.drawText (juce::String (static_cast<int> (db)), static_cast<int> (left) + 2,
                        static_cast<int> (y) - 11, 28, 12, juce::Justification::centredLeft);
        }

        const float minFreq  = 20.0f;
        const float maxFreq  = 20000.0f;
        const float logRatio = std::log (maxFreq / minFreq);
        auto freqToX = [&] (float f)
        {
            return left + (std::log (f / minFreq) / logRatio) * plotW;
        };

        for (float f : { 40.0f, 60.0f, 80.0f, 150.0f, 400.0f, 700.0f, 1500.0f, 4000.0f, 7000.0f, 12000.0f })
        {
            const float x = freqToX (f);
            g.setColour (juce::Colour (0xff13151e));
            g.drawVerticalLine (static_cast<int> (x), top, bottom);
        }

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
            g.setColour (juce::Colour (0xff82879e));
            g.drawText (gf.label, static_cast<int> (x) - 16, static_cast<int> (bottom) + 2,
                        32, 13, juce::Justification::centred);
        }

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
                const float x    = left + (static_cast<float> (i) / static_cast<float> (numPoints - 1)) * plotW;
                const float y    = dbToY (arr[static_cast<size_t> (i)]);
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

        g.setColour (juce::Colour (0x227c93b8));
        g.fillPath (preFill);
        g.setColour (juce::Colour (0x8590a8cc));
        g.strokePath (preLine, juce::PathStrokeType (1.2f));

        juce::ColourGradient postGrad (kCrimson.withAlpha (0.85f), 0.0f, top,
                                       kCrimsonDim.withAlpha (0.10f), 0.0f, bottom, false);
        g.setGradientFill (postGrad);
        g.fillPath (postFill);

        g.setColour (kCrimsonBright.withAlpha (0.45f));
        g.strokePath (peakLine, juce::PathStrokeType (1.0f));

        g.setColour (kCrimsonBright);
        g.strokePath (postLine, juce::PathStrokeType (1.9f));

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

            const float boxW = 158.0f;
            const float boxH = 20.0f;
            float boxX = hoverPos.x + 8.0f;
            if (boxX + boxW > right - 68.0f)
                boxX = hoverPos.x - boxW - 8.0f;
            float boxY = juce::jlimit (top + 2.0f, bottom - boxH - 2.0f, hoverPos.y - 22.0f);

            g.setColour (juce::Colour (0xe614161f));
            g.fillRoundedRectangle (boxX, boxY, boxW, boxH, 4.0f);
            g.setColour (kCrimson);
            g.drawRoundedRectangle (boxX, boxY, boxW, boxH, 4.0f, 1.0f);
            g.setColour (juce::Colour (0xfff2f4fa));
            g.setFont (MetalLookAndFeel::makeNumberFont (11.5f));
            g.drawText (readout, static_cast<int> (boxX) + 6, static_cast<int> (boxY),
                        static_cast<int> (boxW) - 12, static_cast<int> (boxH), juce::Justification::centredLeft);
        }
    }
    else
    {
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
            const float x     = left + (static_cast<float> (i) / static_cast<float> (windowSamples - 1)) * plotW;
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

        g.setColour (kCrimsonBright);
        g.strokePath (postWave, juce::PathStrokeType (2.1f));

        g.setFont (MetalLookAndFeel::makeNumberFont (10.5f));
        g.setColour (juce::Colour (0xff82879e));
        g.drawText ("LIVE WAVESHAPE OSCILLOSCOPE (+/- 0 dBFS)", static_cast<int> (left),
                    static_cast<int> (bottom) + 2, 300, 12, juce::Justification::centredLeft);
    }

    // Legend
    g.setFont (MetalLookAndFeel::makeTechFont (10.5f, true));
    g.setColour (juce::Colour (0xff90a8cc));
    g.drawText ("PRE", static_cast<int> (left) + 34, static_cast<int> (top) + 1, 30, 13, juce::Justification::centredLeft);
    g.setColour (kCrimsonBright);
    g.drawText ("POST", static_cast<int> (left) + 68, static_cast<int> (top) + 1, 38, 13, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xff6e738a));
    g.setFont (MetalLookAndFeel::makeNumberFont (10.5f));
    g.drawText ("4096-PT FFT  |  3 dB/OCT", static_cast<int> (left) + 116, static_cast<int> (top) + 1, 180, 13, juce::Justification::centredLeft);
}

//==============================================================================
// FSDistortion1AudioProcessorEditor
//==============================================================================
FSDistortion1AudioProcessorEditor::FSDistortion1AudioProcessorEditor (FSDistortion1AudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), analyzer (p)
{
    setLookAndFeel (&metalLookAndFeel);

    // Header: Preset Selector + 5-Model Amp Dropdown
    addAndMakeVisible (prevPresetButton);
    addAndMakeVisible (presetComboBox);
    addAndMakeVisible (nextPresetButton);
    addAndMakeVisible (ampLabel);
    addAndMakeVisible (ampComboBox);

    ampLabel.setText ("AMP", juce::dontSendNotification);
    ampLabel.setFont (MetalLookAndFeel::makeTechFont (12.0f, true));
    ampLabel.setColour (juce::Label::textColourId, juce::Colour (0xff9fa3b8));
    ampLabel.setJustificationType (juce::Justification::centredRight);

    ampComboBox.addItem ("OFF (DIRECT)",       1);
    ampComboBox.addItem ("IRON 4x12 STACK",    2);
    ampComboBox.addItem ("RECTO DUAL 4x12",    3);
    ampComboBox.addItem ("BRIT PLEXI 800",     4);
    ampComboBox.addItem ("DOOM ORANGE 2x15",   5);
    ampComboBox.addItem ("FROST METAL COMBO",  6);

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

    // Row 1: Gate, Comp, Tremolo, Clip — all using #b05353
    configureKnob       (gateSlider,      gateLabel,      "GATE",    kDustyRed);
    configureMicroFader (gateKneeSlider,  gateKneeLabel,  "KNEE",    kDustyRed);
    configureMicroFader (gateAttSlider,   gateAttLabel,   "ATT",     kDustyRed);
    configureMicroFader (gateRelSlider,   gateRelLabel,   "REL",     kDustyRed);

    configureKnob       (compSlider,      compLabel,      "COMP",    kDustyRed);
    configureMicroFader (compRatioSlider, compRatioLabel, "RATIO",   kDustyRed);
    configureMicroFader (compAttSlider,   compAttLabel,   "ATT",     kDustyRed);
    configureMicroFader (compRelSlider,   compRelLabel,   "REL",     kDustyRed);

    configureKnob       (tremoloSlider,   tremoloLabel,   "TREMOLO", kDustyRed);
    configureMicroFader (tremSpeedSlider, tremSpeedLabel, "SPEED",   kDustyRed);

    for (auto* btn : { &tremModeBtn, &panModeBtn })
    {
        btn->setClickingTogglesState (false);
        btn->setColour (juce::TextButton::buttonOnColourId, kDustyRed);
        addAndMakeVisible (*btn);
    }

    configureKnob       (clipperSlider,   clipperLabel,   "CLIP",    kDustyRed);
    configureMicroFader (clipSoftSlider,  clipSoftLabel,  "SOFT",    kDustyRed);
    configureMicroFader (clipWarmSlider,  clipWarmLabel,  "WARM",    kDustyRed);

    // Standout Far-Right Hero DRIVE (#99082c) + 3-Way Character Buttons (SOFT / CRUNCH / DESTROY)
    configureKnob (driveSlider, driveLabel, "DRIVE", kCrimsonBright, false, true, false);

    for (auto* btn : { &driveSoftBtn, &driveCrunchBtn, &driveDestroyBtn })
    {
        btn->setClickingTogglesState (false);
        addAndMakeVisible (*btn);
    }

    // Row 2: Dynamic 3 / 4 / 5 / 7 / 9-Band Tone Stack (all #b05353)
    addAndMakeVisible (eqModeComboBox);
    eqModeComboBox.addItem ("3-BAND", 1);
    eqModeComboBox.addItem ("4-BAND", 2);
    eqModeComboBox.addItem ("5-BAND", 3);
    eqModeComboBox.addItem ("7-BAND", 4);
    eqModeComboBox.addItem ("9-BAND", 5);

    for (int i = 0; i < 9; ++i)
        configureKnob (eqSliders[static_cast<size_t> (i)], eqLabels[static_cast<size_t> (i)],
                       "EQ", kDustyRed, true, false, false);

    // Row 3: Tone Mutations (custom hex colors + dynamic color fade as turned up)
    configureKnob (darkSlider,     darkLabel,     "DARK",     juce::Colour (0xff2f3652), false, false, true);
    configureKnob (noisySlider,    noisyLabel,    "NOISY",    juce::Colour (0xffd4d4cb), false, false, true);
    configureKnob (sludgeSlider,   sludgeLabel,   "SLUDGE",   juce::Colour (0xff233622), false, false, true);
    configureKnob (harshSlider,    harshLabel,    "HARSH",    juce::Colour (0xffdec36d), false, false, true);
    configureKnob (coldSlider,     coldLabel,     "COLD",     juce::Colour (0xff91dbdb), false, false, true);
    configureKnob (resonateSlider, resonateLabel, "RESONATE", juce::Colour (0xff47d183), false, false, true);
    configureKnob (overlordSlider, overlordLabel, "OVERLORD", juce::Colour (0xff3e0080), false, false, true);

    // Bottom Footer: STEREO / MONO Toggle + I/O + Overall Master Volume
    for (auto* btn : { &stereoBtn, &monoBtn })
    {
        btn->setClickingTogglesState (false);
        addAndMakeVisible (*btn);
    }

    configureMiniIOKnob (inputGainSlider,  inputGainLabel,  "IN",  juce::Colour (0xff38bdf8), true);
    configureMiniIOKnob (outputGainSlider, outputGainLabel, "OUT", kCrimsonBright,            true);
    configureMiniIOKnob (masterVolSlider,  masterVolLabel,  "VOL", juce::Colour (0xfff4f5f8), false);

    // APVTS Attachments
    auto& apvts = audioProcessor.apvts;
    inputGainAtt   = std::make_unique<SliderAttachment> (apvts, "inputGain",    inputGainSlider);
    outputGainAtt  = std::make_unique<SliderAttachment> (apvts, "output",       outputGainSlider);
    masterVolAtt   = std::make_unique<SliderAttachment> (apvts, "masterVol",    masterVolSlider);

    if (auto* monoParam = apvts.getParameter ("monoMode"))
    {
        monoModeAtt = std::make_unique<juce::ParameterAttachment> (
            *monoParam,
            [this] (float newVal) { updateStereoMonoButtons (newVal > 0.5f); });
        monoModeAtt->sendInitialUpdate();

        stereoBtn.onClick = [this] { if (monoModeAtt) monoModeAtt->setValueAsCompleteGesture (0.0f); };
        monoBtn.onClick   = [this] { if (monoModeAtt) monoModeAtt->setValueAsCompleteGesture (1.0f); };
    }

    gateAtt        = std::make_unique<SliderAttachment> (apvts, "gate",         gateSlider);
    gateKneeAtt    = std::make_unique<SliderAttachment> (apvts, "gateKnee",     gateKneeSlider);
    gateAttTimeAtt = std::make_unique<SliderAttachment> (apvts, "gateAttack",   gateAttSlider);
    gateRelTimeAtt = std::make_unique<SliderAttachment> (apvts, "gateRelease",  gateRelSlider);

    compAtt        = std::make_unique<SliderAttachment> (apvts, "comp",         compSlider);
    compRatioAtt   = std::make_unique<SliderAttachment> (apvts, "compRatio",    compRatioSlider);
    compAttTimeAtt = std::make_unique<SliderAttachment> (apvts, "compAttack",   compAttSlider);
    compRelTimeAtt = std::make_unique<SliderAttachment> (apvts, "compRelease",  compRelSlider);

    tremoloAtt     = std::make_unique<SliderAttachment> (apvts, "tremolo",      tremoloSlider);
    tremSpeedAtt   = std::make_unique<SliderAttachment> (apvts, "tremSpeed",    tremSpeedSlider);

    if (auto* panParam = apvts.getParameter ("tremPan"))
    {
        tremPanAtt = std::make_unique<juce::ParameterAttachment> (
            *panParam,
            [this] (float newVal) { updateTremPanButtons (newVal > 0.5f); });
        tremPanAtt->sendInitialUpdate();

        tremModeBtn.onClick = [this] { if (tremPanAtt) tremPanAtt->setValueAsCompleteGesture (0.0f); };
        panModeBtn.onClick  = [this] { if (tremPanAtt) tremPanAtt->setValueAsCompleteGesture (1.0f); };
    }

    clipperAtt     = std::make_unique<SliderAttachment> (apvts, "clipper",      clipperSlider);
    clipSoftAtt    = std::make_unique<SliderAttachment> (apvts, "clipSoftness", clipSoftSlider);
    clipWarmAtt    = std::make_unique<SliderAttachment> (apvts, "clipWarmth",   clipWarmSlider);

    driveAtt       = std::make_unique<SliderAttachment> (apvts, "drive",        driveSlider);

    if (auto* modeParam = apvts.getParameter ("driveMode"))
    {
        driveModeAtt = std::make_unique<juce::ParameterAttachment> (
            *modeParam,
            [this] (float newVal) { updateDriveModeButtons (static_cast<int> (std::round (newVal))); });
        driveModeAtt->sendInitialUpdate();

        driveSoftBtn.onClick    = [this] { if (driveModeAtt) driveModeAtt->setValueAsCompleteGesture (0.0f); };
        driveCrunchBtn.onClick  = [this] { if (driveModeAtt) driveModeAtt->setValueAsCompleteGesture (1.0f); };
        driveDestroyBtn.onClick = [this] { if (driveModeAtt) driveModeAtt->setValueAsCompleteGesture (2.0f); };
    }

    ampModelAtt = std::make_unique<ComboBoxAttachment> (apvts, "ampModel", ampComboBox);

    for (int i = 0; i < 9; ++i)
        eqAtts[static_cast<size_t> (i)] = std::make_unique<SliderAttachment> (
            apvts, "eq" + juce::String (i + 1), eqSliders[static_cast<size_t> (i)]);

    if (auto* eqParam = apvts.getParameter ("eqMode"))
    {
        eqModeAtt = std::make_unique<juce::ParameterAttachment> (
            *eqParam,
            [this] (float newVal)
            {
                const int m = juce::jlimit (0, 4, static_cast<int> (std::round (newVal)));
                eqModeComboBox.setSelectedId (m + 1, juce::dontSendNotification);
                updateEqBandLayout (m);
            });
        eqModeAtt->sendInitialUpdate();

        eqModeComboBox.onChange = [this]
        {
            const int idx = eqModeComboBox.getSelectedId() - 1;
            if (idx >= 0 && eqModeAtt != nullptr)
                eqModeAtt->setValueAsCompleteGesture (static_cast<float> (idx));
        };
    }

    darkAtt        = std::make_unique<SliderAttachment> (apvts, "dark",         darkSlider);
    noisyAtt       = std::make_unique<SliderAttachment> (apvts, "noisy",        noisySlider);
    sludgeAtt      = std::make_unique<SliderAttachment> (apvts, "sludge",       sludgeSlider);
    harshAtt       = std::make_unique<SliderAttachment> (apvts, "harsh",        harshSlider);
    coldAtt        = std::make_unique<SliderAttachment> (apvts, "cold",         coldSlider);
    resonateAtt    = std::make_unique<SliderAttachment> (apvts, "resonate",     resonateSlider);
    overlordAtt    = std::make_unique<SliderAttachment> (apvts, "overlord",     overlordSlider);

    // Standalone Audio Player + Scrubbable Timeline Bar
    if (audioProcessor.isStandalone())
    {
        audioProcessor.tryAutoLoadLastTestAudio();

        addAndMakeVisible (loadAudioButton);
        addAndMakeVisible (playAudioButton);
        addAndMakeVisible (timelineSlider);
        addAndMakeVisible (timeReadoutLabel);
        addAndMakeVisible (audioFileLabel);

        playAudioButton.setClickingTogglesState (true);

        timelineSlider.setSliderStyle (juce::Slider::LinearHorizontal);
        timelineSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        timelineSlider.setRange (0.0, 1.0, 0.0001);
        timelineSlider.onDragStart = [this] { isScrubbingTimeline = true; };
        timelineSlider.onDragEnd   = [this]
        {
            isScrubbingTimeline = false;
            if (audioProcessor.hasTestAudioLoaded())
                audioProcessor.seekTestAudioNormalized (timelineSlider.getValue());
        };
        timelineSlider.onValueChange = [this]
        {
            if (! updatingTimelineFromTimer && audioProcessor.hasTestAudioLoaded())
            {
                const double pos = timelineSlider.getValue();
                audioProcessor.seekTestAudioNormalized (pos);
                const double dur = audioProcessor.getTestAudioDurationSeconds();
                timeReadoutLabel.setText (formatTimeMMSS (pos * dur) + " / " + formatTimeMMSS (dur),
                                          juce::dontSendNotification);
            }
        };

        timeReadoutLabel.getProperties().set ("numericFont", true);
        timeReadoutLabel.setFont (MetalLookAndFeel::makeNumberFont (12.0f));
        timeReadoutLabel.setColour (juce::Label::textColourId, juce::Colour (0xffe0e3ee));
        timeReadoutLabel.setJustificationType (juce::Justification::centredRight);
        timeReadoutLabel.setText ("00:00 / 00:00", juce::dontSendNotification);

        audioFileLabel.setFont (MetalLookAndFeel::makeTechFont (11.5f));
        audioFileLabel.setColour (juce::Label::textColourId, juce::Colour (0xff9fa2b2));
        audioFileLabel.setJustificationType (juce::Justification::centredLeft);

        if (audioProcessor.hasTestAudioLoaded())
        {
            const bool playing = audioProcessor.isTestAudioPlaying();
            playAudioButton.setToggleState (playing, juce::dontSendNotification);
            playAudioButton.setButtonText (playing ? "STOP" : "PLAY");
            audioFileLabel.setText ("TRACK: " + audioProcessor.getLoadedTestAudioName(), juce::dontSendNotification);
        }
        else
        {
            audioFileLabel.setText ("LOAD .WAV OR .MP3 TO SCRUB & LOOP-TEST", juce::dontSendNotification);
        }

        loadAudioButton.onClick = [this]
        {
            audioFileChooser = std::make_unique<juce::FileChooser> (
                "Select Audio File (WAV / MP3 / FLAC / AIFF)",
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
                        safeThis->audioFileLabel.setText ("TRACK: " + file.getFileName(), juce::dontSendNotification);
                    }
                    else
                    {
                        safeThis->audioFileLabel.setText ("FAILED TO DECODE AUDIO FILE", juce::dontSendNotification);
                    }
                }
            });
        };

        playAudioButton.onClick = [this]
        {
            if (! audioProcessor.hasTestAudioLoaded())
            {
                playAudioButton.setToggleState (false, juce::dontSendNotification);
                audioFileLabel.setText ("CLICK LOAD FIRST", juce::dontSendNotification);
                return;
            }

            const bool shouldPlay = playAudioButton.getToggleState();
            audioProcessor.setTestAudioPlaying (shouldPlay);
            playAudioButton.setButtonText (shouldPlay ? "STOP" : "PLAY");
        };

        startTimerHz (15);
        setSize (1100, 932);
    }
    else
    {
        setSize (1100, 888);
    }
}

FSDistortion1AudioProcessorEditor::~FSDistortion1AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

juce::String FSDistortion1AudioProcessorEditor::formatTimeMMSS (double seconds)
{
    const int total = juce::jmax (0, static_cast<int> (std::floor (seconds)));
    const int mins  = total / 60;
    const int secs  = total % 60;
    return juce::String (mins).paddedLeft ('0', 2) + ":" + juce::String (secs).paddedLeft ('0', 2);
}

void FSDistortion1AudioProcessorEditor::timerCallback()
{
    if (! audioProcessor.isStandalone() || ! audioProcessor.hasTestAudioLoaded() || isScrubbingTimeline)
        return;

    const double posNorm = audioProcessor.getTestAudioPositionNormalized();
    const double durSec  = audioProcessor.getTestAudioDurationSeconds();

    updatingTimelineFromTimer = true;
    timelineSlider.setValue (posNorm, juce::dontSendNotification);
    updatingTimelineFromTimer = false;

    timeReadoutLabel.setText (formatTimeMMSS (posNorm * durSec) + " / " + formatTimeMMSS (durSec),
                              juce::dontSendNotification);
}

void FSDistortion1AudioProcessorEditor::selectPresetByIndex (int index)
{
    audioProcessor.applyPreset (index);
    presetComboBox.setSelectedId (index + 1, juce::dontSendNotification);
}

void FSDistortion1AudioProcessorEditor::updateDriveModeButtons (int mode)
{
    driveSoftBtn.setToggleState    (mode == 0, juce::dontSendNotification);
    driveCrunchBtn.setToggleState  (mode == 1, juce::dontSendNotification);
    driveDestroyBtn.setToggleState (mode == 2, juce::dontSendNotification);
}

void FSDistortion1AudioProcessorEditor::updateTremPanButtons (bool isPan)
{
    tremModeBtn.setToggleState (! isPan, juce::dontSendNotification);
    panModeBtn.setToggleState  (isPan,   juce::dontSendNotification);
}

void FSDistortion1AudioProcessorEditor::updateStereoMonoButtons (bool isMono)
{
    stereoBtn.setToggleState (! isMono, juce::dontSendNotification);
    monoBtn.setToggleState   (isMono,   juce::dontSendNotification);
}

void FSDistortion1AudioProcessorEditor::updateEqBandLayout (int eqMode)
{
    activeEqMode = juce::jlimit (0, 4, eqMode);
    const int numBands = FSDistortion1AudioProcessor::getNumBandsForEqMode (activeEqMode);

    for (int i = 0; i < 9; ++i)
    {
        const bool visible = (i < numBands);
        eqSliders[static_cast<size_t> (i)].setVisible (visible);
        eqLabels[static_cast<size_t> (i)].setVisible (visible);
        if (visible)
            eqLabels[static_cast<size_t> (i)].setText (
                FSDistortion1AudioProcessor::getEqBandLabel (activeEqMode, i),
                juce::dontSendNotification);
    }

    resized();
}

void FSDistortion1AudioProcessorEditor::configureKnob (juce::Slider& slider, juce::Label& label,
                                                       const juce::String& title,
                                                       juce::Colour accentColour,
                                                       bool bipolar, bool heroDrive, bool colorFade)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, heroDrive ? 80 : 68, heroDrive ? 20 : 18);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accentColour);
    slider.getProperties().set ("bipolar",   bipolar);
    slider.getProperties().set ("heroDrive", heroDrive);
    slider.getProperties().set ("colorFade", colorFade);
    addAndMakeVisible (slider);

    label.setText (title, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (MetalLookAndFeel::makeTechFont (heroDrive ? 15.5f : 12.0f, true));
    label.setColour (juce::Label::textColourId, heroDrive ? kCrimsonBright : juce::Colour (0xffc8cad6));
    addAndMakeVisible (label);
}

void FSDistortion1AudioProcessorEditor::configureMicroFader (juce::Slider& slider, juce::Label& label,
                                                             const juce::String& title,
                                                             juce::Colour accentColour)
{
    slider.setSliderStyle (juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 50, 20);
    slider.setColour (juce::Slider::trackColourId, accentColour);
    slider.getProperties().set ("microFader", true);
    addAndMakeVisible (slider);

    label.setText (title, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centredLeft);
    label.setFont (MetalLookAndFeel::makeTechFont (10.5f, true));
    label.setColour (juce::Label::textColourId, juce::Colour (0xff979bad));
    addAndMakeVisible (label);
}

void FSDistortion1AudioProcessorEditor::configureMiniIOKnob (juce::Slider& slider, juce::Label& label,
                                                             const juce::String& title,
                                                             juce::Colour accentColour,
                                                             bool bipolar)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 54, 20);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accentColour);
    slider.getProperties().set ("compactIO", true);
    slider.getProperties().set ("bipolar",   bipolar);
    addAndMakeVisible (slider);

    label.setText (title, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centredRight);
    label.setFont (MetalLookAndFeel::makeTechFont (11.5f, true));
    label.setColour (juce::Label::textColourId, accentColour.withAlpha (0.95f));
    addAndMakeVisible (label);
}

void FSDistortion1AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff111116));

    // Top #99082c accent bar
    g.setColour (kCrimson);
    g.fillRect (0, 0, getWidth(), 4);

    // Header Title
    g.setColour (juce::Colour (0xfff4f5f8));
    g.setFont (MetalLookAndFeel::makeTechFont (22.0f, true));
    g.drawText ("FS_DISTORTION_1", 24, 13, 240, 28, juce::Justification::centredLeft);

    // Row 1 Clean, Roomy Modular Cards
    auto drawCard = [&] (float x, float y, float w, float h, bool hero)
    {
        g.setColour (hero ? juce::Colour (0xff190d12) : juce::Colour (0xff16171e));
        g.fillRoundedRectangle (x, y, w, h, 7.0f);
        g.setColour (hero ? kCrimson : juce::Colour (0xff262834));
        g.drawRoundedRectangle (x, y, w, h, 7.0f, hero ? 1.5f : 1.0f);
    };

    const float cardY = 308.0f;
    const float cardH = 208.0f;
    drawCard (24.0f,  cardY, 204.0f, cardH, false); // GATE
    drawCard (240.0f, cardY, 204.0f, cardH, false); // COMP
    drawCard (456.0f, cardY, 188.0f, cardH, false); // TREMOLO
    drawCard (656.0f, cardY, 188.0f, cardH, false); // CLIP
    drawCard (856.0f, cardY, 220.0f, cardH, true);  // HERO DRIVE

    // Subtle internal separator lines inside the 4 left cards
    g.setColour (juce::Colour (0xff222430));
    g.drawHorizontalLine (412, 34.0f,  218.0f);
    g.drawHorizontalLine (412, 250.0f, 434.0f);
    g.drawHorizontalLine (412, 466.0f, 634.0f);
    g.drawHorizontalLine (412, 666.0f, 834.0f);

    // Row Dividers & Section Headers
    g.setColour (juce::Colour (0xff242632));
    g.drawHorizontalLine (528, 24.0f, static_cast<float> (getWidth() - 24));
    g.drawHorizontalLine (672, 24.0f, static_cast<float> (getWidth() - 24));

    g.setColour (juce::Colour (0xff76798c));
    g.setFont (MetalLookAndFeel::makeTechFont (11.5f, true));
    g.drawText ("TONE STACK",     24, 537, 100, 18, juce::Justification::centredLeft);
    g.drawText ("TONE MUTATIONS", 24, 681, 200, 18, juce::Justification::centredLeft);

    // Standalone Timeline Bar Background
    const int footerY = audioProcessor.isStandalone() ? 874 : 830;
    if (audioProcessor.isStandalone())
    {
        g.setColour (juce::Colour (0xff14151c));
        g.fillRect (0, 830, getWidth(), 44);
        g.setColour (juce::Colour (0xff282a36));
        g.drawHorizontalLine (830, 0.0f, static_cast<float> (getWidth()));
    }

    // Bottom I/O & Volume Footer Bar
    g.setColour (juce::Colour (0xff181921));
    g.fillRect (0, footerY, getWidth(), getHeight() - footerY);
    g.setColour (juce::Colour (0xff2c2e3a));
    g.drawHorizontalLine (footerY, 0.0f, static_cast<float> (getWidth()));

    if (! audioProcessor.isStandalone())
    {
        g.setColour (juce::Colour (0xff6a6d7e));
        g.setFont (MetalLookAndFeel::makeTechFont (11.5f));
        g.drawText ("FS_DISTORTION_1  |  4x OVERSAMPLED  |  PRO SPECTRUM ANALYZER",
                    24, footerY + 18, 460, 22, juce::Justification::centredLeft);
    }
}

void FSDistortion1AudioProcessorEditor::resized()
{
    // Header: Preset Selector + 5-Model Amp Selector
    const int headerY = 14;
    const int headerH = 26;
    prevPresetButton.setBounds (304, headerY, 28, headerH);
    presetComboBox.setBounds   (336, headerY, 310, headerH);
    nextPresetButton.setBounds (650, headerY, 28, headerH);

    ampLabel.setBounds    (getWidth() - 266, headerY, 36,  headerH);
    ampComboBox.setBounds (getWidth() - 226, headerY, 202, headerH);

    // Tall High-Detail Pro-Q 3 Analyzer
    analyzer.setBounds (24, 52, getWidth() - 48, 244);

    auto placeKnob = [] (juce::Slider& s, juce::Label& l, int x, int y, int w, int h, int labelH = 15)
    {
        l.setBounds (x, y, w, labelH);
        s.setBounds (x, y + labelH, w, h - labelH);
    };

    auto placeMicroFader = [] (juce::Slider& s, juce::Label& l, int x, int y, int totalW, int labelW = 40, int h = 24)
    {
        l.setBounds (x, y, labelW, h);
        s.setBounds (x + labelW, y, totalW - labelW, h);
    };

    // Row 1 Card 1: GATE + Wide Horizontal Micro-Faders (KNEE, ATT, REL)
    placeKnob       (gateSlider,     gateLabel,     46, 314, 160, 92);
    placeMicroFader (gateKneeSlider, gateKneeLabel, 34, 421, 184, 40, 24);
    placeMicroFader (gateAttSlider,  gateAttLabel,  34, 450, 184, 40, 24);
    placeMicroFader (gateRelSlider,  gateRelLabel,  34, 479, 184, 40, 24);

    // Row 1 Card 2: COMP + Wide Horizontal Micro-Faders (RATIO, ATT, REL)
    placeKnob       (compSlider,      compLabel,      262, 314, 160, 92);
    placeMicroFader (compRatioSlider, compRatioLabel, 250, 421, 184, 44, 24);
    placeMicroFader (compAttSlider,   compAttLabel,   250, 450, 184, 44, 24);
    placeMicroFader (compRelSlider,   compRelLabel,   250, 479, 184, 44, 24);

    // Row 1 Card 3: TREMOLO + Wide SPEED Fader + TREM / PAN Toggle
    placeKnob       (tremoloSlider,   tremoloLabel,   476, 314, 148, 92);
    placeMicroFader (tremSpeedSlider, tremSpeedLabel, 466, 428, 168, 42, 26);
    tremModeBtn.setBounds (472, 468, 74, 26);
    panModeBtn.setBounds  (554, 468, 74, 26);

    // Row 1 Card 4: CLIP + Wide SOFT & WARM Faders
    placeKnob       (clipperSlider,  clipperLabel,  676, 314, 148, 92);
    placeMicroFader (clipSoftSlider, clipSoftLabel, 666, 430, 168, 40, 26);
    placeMicroFader (clipWarmSlider, clipWarmLabel, 666, 466, 168, 40, 26);

    // Row 1 Card 5: Standout Far-Right Hero DRIVE + 3-Way Character Buttons
    placeKnob (driveSlider, driveLabel, 870, 314, 192, 146, 18);
    const int modeBtnY = 474;
    const int modeBtnH = 28;
    driveSoftBtn.setBounds    (868,  modeBtnY, 62, modeBtnH);
    driveCrunchBtn.setBounds  (935,  modeBtnY, 62, modeBtnH);
    driveDestroyBtn.setBounds (1002, modeBtnY, 62, modeBtnH);

    // Row 2: Tone Stack Mode Selector + Dynamic 3 / 4 / 5 / 7 / 9 EQ Dials
    eqModeComboBox.setBounds (128, 535, 100, 22);

    const int numBands = FSDistortion1AudioProcessor::getNumBandsForEqMode (activeEqMode);
    const int eqAreaW  = getWidth() - 48;
    const int slotW    = juce::jmin (176, eqAreaW / juce::jmax (1, numBands));
    const int totalEqW = slotW * numBands;
    const int eqStartX = (getWidth() - totalEqW) / 2;

    for (int i = 0; i < numBands; ++i)
    {
        auto& s = eqSliders[static_cast<size_t> (i)];
        auto& l = eqLabels[static_cast<size_t> (i)];
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, numBands >= 9 ? 60 : 66, 18);
        placeKnob (s, l, eqStartX + i * slotW, 564, slotW, 96);
    }

    // Row 3: Tone Mutations (7 Color-Fading Knobs with extra breathing room)
    const int row3Y = 708;
    const int mutW  = 148;
    const int mutX  = (getWidth() - mutW * 7) / 2;
    placeKnob (darkSlider,     darkLabel,     mutX,            row3Y, mutW, 110);
    placeKnob (noisySlider,    noisyLabel,    mutX + mutW,     row3Y, mutW, 110);
    placeKnob (sludgeSlider,   sludgeLabel,   mutX + mutW * 2, row3Y, mutW, 110);
    placeKnob (harshSlider,    harshLabel,    mutX + mutW * 3, row3Y, mutW, 110);
    placeKnob (coldSlider,     coldLabel,     mutX + mutW * 4, row3Y, mutW, 110);
    placeKnob (resonateSlider, resonateLabel, mutX + mutW * 5, row3Y, mutW, 110);
    placeKnob (overlordSlider, overlordLabel, mutX + mutW * 6, row3Y, mutW, 110);

    const int footerY = audioProcessor.isStandalone() ? 874 : 830;

    // Standalone Interactive Timeline Scrub Bar
    if (audioProcessor.isStandalone())
    {
        loadAudioButton.setBounds  (24,  839, 78,  26);
        playAudioButton.setBounds  (108, 839, 66,  26);
        timelineSlider.setBounds   (184, 839, 766, 26);
        timeReadoutLabel.setBounds (958, 839, 118, 26);

        audioFileLabel.setBounds   (24, footerY + 17, 465, 24);
    }

    // Bottom Footer: STEREO / MONO Toggle + IN, OUT, and Overall VOL Knobs
    stereoBtn.setBounds (getWidth() - 586, footerY + 17, 60, 24);
    monoBtn.setBounds   (getWidth() - 522, footerY + 17, 54, 24);

    inputGainLabel.setBounds   (getWidth() - 450, footerY + 19, 26,  20);
    inputGainSlider.setBounds  (getWidth() - 422, footerY + 10, 108, 38);

    outputGainLabel.setBounds  (getWidth() - 308, footerY + 19, 32,  20);
    outputGainSlider.setBounds (getWidth() - 274, footerY + 10, 108, 38);

    masterVolLabel.setBounds   (getWidth() - 160, footerY + 19, 32,  20);
    masterVolSlider.setBounds  (getWidth() - 126, footerY + 10, 102, 38);
}