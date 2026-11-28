#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    struct EqBandSpec
    {
        float freq;
        float q;
        int   type; // 0 = LowShelf, 1 = Peak, 2 = HighShelf
        const char* label;
    };

    const EqBandSpec kEqSpecs[5][9] =
    {
        // 0: 3-BAND
        {
            {  115.0f, 0.707f, 0, "LOW"  },
            {  850.0f, 0.90f,  1, "MID"  },
            { 3800.0f, 0.707f, 2, "HIGH" },
            { 1000.0f, 1.0f, 1, "" }, { 1000.0f, 1.0f, 1, "" }, { 1000.0f, 1.0f, 1, "" },
            { 1000.0f, 1.0f, 1, "" }, { 1000.0f, 1.0f, 1, "" }, { 1000.0f, 1.0f, 1, "" }
        },
        // 1: 4-BAND
        {
            {  115.0f, 0.707f, 0, "LOW"    },
            {  400.0f, 1.00f,  1, "LO MID" },
            { 1800.0f, 1.00f,  1, "HI MID" },
            { 4000.0f, 0.707f, 2, "HIGH"   },
            { 1000.0f, 1.0f, 1, "" }, { 1000.0f, 1.0f, 1, "" },
            { 1000.0f, 1.0f, 1, "" }, { 1000.0f, 1.0f, 1, "" }, { 1000.0f, 1.0f, 1, "" }
        },
        // 2: 5-BAND (Classic Metal Graphic EQ)
        {
            {   80.0f, 0.707f, 0, "80 Hz"   },
            {  240.0f, 1.20f,  1, "240 Hz"  },
            {  750.0f, 1.20f,  1, "750 Hz"  },
            { 2200.0f, 1.20f,  1, "2.2 kHz" },
            { 6600.0f, 0.707f, 2, "6.6 kHz" },
            { 1000.0f, 1.0f, 1, "" }, { 1000.0f, 1.0f, 1, "" },
            { 1000.0f, 1.0f, 1, "" }, { 1000.0f, 1.0f, 1, "" }
        },
        // 3: 7-BAND
        {
            {    63.0f, 0.707f, 0, "63 Hz"   },
            {   160.0f, 1.40f,  1, "160 Hz"  },
            {   400.0f, 1.40f,  1, "400 Hz"  },
            {  1000.0f, 1.40f,  1, "1 kHz"   },
            {  2500.0f, 1.40f,  1, "2.5 kHz" },
            {  6300.0f, 1.40f,  1, "6.3 kHz" },
            { 12000.0f, 0.707f, 2, "12 kHz"  },
            { 1000.0f, 1.0f, 1, "" }, { 1000.0f, 1.0f, 1, "" }
        },
        // 4: 9-BAND
        {
            {    63.0f, 0.707f, 0, "63 Hz"  },
            {   125.0f, 1.60f,  1, "125 Hz" },
            {   250.0f, 1.60f,  1, "250 Hz" },
            {   500.0f, 1.60f,  1, "500 Hz" },
            {  1000.0f, 1.60f,  1, "1 kHz"  },
            {  2000.0f, 1.60f,  1, "2 kHz"  },
            {  4000.0f, 1.60f,  1, "4 kHz"  },
            {  8000.0f, 1.60f,  1, "8 kHz"  },
            { 16000.0f, 0.707f, 2, "16 kHz" }
        }
    };
}

FSDistortion1AudioProcessor::FSDistortion1AudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout()),
      factoryPresets (buildFactoryPresets())
{
    lastEqDb.fill (-999.0f);
}

int FSDistortion1AudioProcessor::getNumBandsForEqMode (int eqMode) noexcept
{
    switch (juce::jlimit (0, 4, eqMode))
    {
        case 0: return 3;
        case 1: return 4;
        case 2: return 5;
        case 3: return 7;
        case 4: return 9;
        default: return 4;
    }
}

const char* FSDistortion1AudioProcessor::getEqBandLabel (int eqMode, int bandIndex) noexcept
{
    const int m = juce::jlimit (0, 4, eqMode);
    const int b = juce::jlimit (0, 8, bandIndex);
    return kEqSpecs[m][b].label;
}

std::vector<FactoryPreset> FSDistortion1AudioProcessor::buildFactoryPresets()
{
    // Note: IN, OUT, VOL, and STEREO/MONO are preserved when switching presets.
    // category ("", "Subtle", "Heavy", "Harsh", "Sludge", "Effects"), name,
    // gate, gKnee, gAtt, gRel,
    // comp, cRat, cAtt, cRel,
    // trem, tSpd, tPan,
    // clip, cSoft, cWarm,
    // drive, dMode(0=SOFT,1=CRUNCH,2=DESTROY),
    // ampModel(0=OFF,1=IRON4x12,2=RECTO,3=PLEXI,4=DOOM2x15,5=FROST),
    // eqMode(0=3B,1=4B,2=5B,3=7B,4=9B), { eq1..eq9 },
    // dark, noisy, sludge, harsh, cold, resonate, overlord
    return {
        // --- Top-Level Templates ---
        { "", "Default",                -52.0f,  6.0f, 2.0f,  80.0f,  15.0f, 4.0f,  8.0f,  90.0f,   0.0f,  6.5f, false,   0.0f, 25.0f, 20.0f,  50.0f, 0,  1, 1, {  2.5f, -2.5f,  1.5f,  2.5f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },   0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },
        { "", "Blank Template (Init)",  -80.0f,  6.0f, 2.0f,  80.0f,   0.0f, 4.0f,  8.0f,  90.0f,   0.0f,  6.5f, false,   0.0f, 25.0f,  0.0f,   0.0f, 1,  0, 1, {  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },   0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },

        // --- Subtle (Clean-to-crunch, singing leads & nuanced overdrive) ---
        { "Subtle", "Comfortably Strummed",     -64.0f, 14.0f, 4.0f, 165.0f,  64.0f, 5.0f, 11.0f, 160.0f,   0.0f,  4.0f, false,  34.0f, 80.0f, 88.0f,  74.0f, 0,  1, 2, {  2.0f,  1.5f,  3.5f,  3.0f,  1.5f,  0.0f,  0.0f,  0.0f,  0.0f },   4.0f,  0.0f, 22.0f,  0.0f,  0.0f, 54.0f, 18.0f },
        { "Subtle", "Gravity Eyeballs",         -60.0f, 10.0f, 3.0f, 140.0f,  44.0f, 4.0f, 10.0f, 130.0f,   0.0f,  4.0f, false,  18.0f, 68.0f, 55.0f,  54.0f, 0,  1, 1, {  1.5f, -1.5f,  2.0f,  2.5f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },  18.0f,  0.0f,  0.0f,  0.0f, 24.0f, 52.0f, 22.0f },
        { "Subtle", "Warm Tube Acoustic Grit",  -64.0f, 12.0f, 4.0f, 150.0f,  42.0f, 3.0f, 18.0f, 130.0f,   0.0f,  4.0f, false,  32.0f, 85.0f, 85.0f,  46.0f, 0,  3, 0, {  2.0f,  1.5f,  1.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },   0.0f,  0.0f,  8.0f,  0.0f,  0.0f, 20.0f,  0.0f },
        { "Subtle", "Bluesy Acoustic Edge",     -66.0f, 14.0f, 4.5f, 160.0f,  35.0f, 3.0f, 15.0f, 120.0f,   0.0f,  4.0f, false,  22.0f, 75.0f, 75.0f,  38.0f, 0,  3, 0, {  1.5f,  2.0f,  0.5f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },   0.0f,  0.0f,  0.0f,  0.0f,  0.0f, 14.0f,  0.0f },
        { "Subtle", "Indie Sparkle Crunch",     -60.0f, 10.0f, 3.0f, 110.0f,  32.0f, 3.5f, 12.0f, 100.0f,   0.0f,  4.0f, false,  14.0f, 60.0f, 40.0f,  42.0f, 0,  5, 1, { -1.5f, -1.0f,  2.5f,  4.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },   0.0f,  0.0f,  0.0f,  0.0f, 10.0f, 26.0f,  0.0f },
        { "Subtle", "Midnight Tape Overdrive",  -64.0f, 12.0f, 4.0f, 150.0f,  48.0f, 3.5f, 16.0f, 140.0f,   0.0f,  4.0f, false,  38.0f, 90.0f, 92.0f,  34.0f, 0,  1, 0, {  2.5f,  0.0f, -1.5f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },  14.0f,  6.0f,  0.0f,  0.0f,  0.0f, 18.0f,  0.0f },
        { "Subtle", "Resonant Arena Lead",      -52.0f,  8.0f, 3.0f, 120.0f,  42.0f, 4.5f,  8.0f, 110.0f,   0.0f,  6.0f, false,  18.0f, 55.0f, 45.0f,  68.0f, 0,  3, 1, {  1.0f, -1.5f,  3.5f,  3.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },   0.0f,  0.0f,  0.0f,  0.0f, 12.0f, 74.0f, 18.0f },

        // --- Heavy (Tight prog, modern metal & huge wall-of-sound rhythm) ---
        { "Heavy", "Chromosome",                -42.0f,  3.0f, 1.0f,  55.0f,  34.0f, 5.5f,  6.0f,  80.0f,   0.0f,  6.0f, false,  24.0f, 35.0f, 45.0f,  80.0f, 1,  3, 2, {  2.5f,  1.5f, -1.0f,  4.5f, -1.0f,  0.0f,  0.0f,  0.0f,  0.0f },  12.0f,  0.0f, 15.0f, 10.0f,  0.0f,  0.0f,  0.0f },
        { "Heavy", "Deadheaded",                -46.0f,  6.0f, 1.8f,  95.0f,  48.0f, 6.0f,  8.0f, 110.0f,   0.0f,  5.0f, false,  32.0f, 40.0f, 30.0f,  85.0f, 1,  2, 2, {  3.0f, -2.5f, -3.5f,  3.0f,  4.5f,  0.0f,  0.0f,  0.0f,  0.0f },   8.0f,  0.0f,  0.0f,  8.0f, 16.0f, 42.0f, 86.0f },
        { "Heavy", "Stockholm",                 -48.0f,  6.0f, 2.0f,  90.0f,  30.0f, 4.5f, 10.0f,  95.0f,   0.0f,  6.0f, false,  20.0f, 55.0f, 65.0f,  76.0f, 1,  1, 1, {  2.5f,  1.5f,  2.5f,  0.5f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },  16.0f,  0.0f, 14.0f,  0.0f,  0.0f, 15.0f,  0.0f },
        { "Heavy", "Fear of a Fuzz Planet",     -44.0f,  4.0f, 1.5f,  75.0f,  42.0f, 5.5f,  7.0f,  90.0f,   0.0f,  6.0f, false,  40.0f, 45.0f, 55.0f,  84.0f, 1,  2, 2, {  3.0f, -2.0f, -3.5f,  3.5f,  2.5f,  0.0f,  0.0f,  0.0f,  0.0f },   6.0f,  0.0f, 24.0f, 16.0f,  0.0f, 22.0f, 18.0f },
        { "Heavy", "Modern Djent Chug",         -38.0f,  2.0f, 0.8f,  40.0f,  50.0f, 8.0f,  3.0f,  60.0f,   0.0f,  8.0f, false,  42.0f, 15.0f, 15.0f,  84.0f, 1,  2, 2, {  3.5f, -3.5f, -5.0f,  4.5f,  3.0f,  0.0f,  0.0f,  0.0f,  0.0f },   0.0f,  0.0f,  0.0f, 20.0f,  0.0f, 12.0f,  0.0f },
        { "Heavy", "Overlord Guitar Orchestra", -48.0f,  8.0f, 2.0f, 110.0f,  35.0f, 5.0f, 10.0f, 100.0f,   0.0f,  5.0f, false,  22.0f, 45.0f, 35.0f,  82.0f, 1,  2, 2, {  3.0f, -2.0f, -4.5f,  3.5f,  4.0f,  0.0f,  0.0f,  0.0f,  0.0f },  10.0f,  0.0f,  0.0f, 12.0f, 10.0f, 25.0f, 82.0f },
        { "Heavy", "Thrash Pit Razor",          -40.0f,  2.5f, 0.8f,  45.0f,  40.0f, 7.0f,  4.0f,  65.0f,   0.0f,  6.0f, false,  34.0f, 18.0f, 15.0f,  86.0f, 1,  3, 2, {  2.0f, -2.5f, -4.0f,  5.0f,  4.0f,  0.0f,  0.0f,  0.0f,  0.0f },   0.0f,  0.0f,  0.0f, 28.0f,  0.0f,  0.0f,  0.0f },

        // --- Harsh (Bright, biting, chainsaw, black metal & abrasive lo-fi) ---
        { "Harsh", "Gilded Age",                -68.0f, 12.0f, 4.0f, 160.0f,  58.0f, 6.5f, 10.0f, 120.0f,   0.0f,  2.0f, false,  46.0f, 76.0f, 92.0f,  34.0f, 0,  0, 3, {-12.0f,-12.0f, -5.0f,  8.5f,  6.0f,-12.0f,-12.0f,  0.0f,  0.0f },   0.0f, 56.0f,  0.0f, 12.0f,  0.0f,  0.0f,  0.0f },
        { "Harsh", "Swedish Chainsaw HM-2",     -45.0f,  4.0f, 1.5f,  70.0f,  30.0f, 6.0f,  6.0f,  85.0f,   0.0f,  6.5f, false,  38.0f, 10.0f, 20.0f,  90.0f, 2,  1, 1, {  4.0f, -1.5f,  5.5f,  4.5f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },   0.0f, 16.0f, 12.0f, 82.0f,  0.0f,  0.0f,  0.0f },
        { "Harsh", "Frostbitten Black Metal",   -50.0f,  4.0f, 1.5f,  90.0f,  22.0f, 5.0f,  6.0f,  80.0f,   0.0f, 12.0f, false,  35.0f, 10.0f,  0.0f,  86.0f, 2,  5, 1, { -4.0f, -5.5f,  3.5f,  6.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },   0.0f, 42.0f,  0.0f, 45.0f, 78.0f, 28.0f, 35.0f },
        { "Harsh", "Industrial Destroy Fuzz",   -44.0f,  3.0f, 1.0f,  55.0f,  38.0f, 7.0f,  5.0f,  75.0f,   0.0f,  8.0f, false,  58.0f,  5.0f, 10.0f,  92.0f, 2,  1, 3, {  1.5f, -1.0f, -3.5f,  2.0f,  5.0f,  4.0f,  2.0f,  0.0f,  0.0f },   0.0f,  8.0f,  0.0f, 55.0f, 15.0f, 20.0f,  0.0f },
        { "Harsh", "Glass Shatter Shimmer",     -52.0f,  6.0f, 2.0f,  95.0f,  46.0f, 6.0f,  6.0f,  90.0f,   0.0f,  6.0f, false,  38.0f, 12.0f,  0.0f,  74.0f, 2,  0, 1, { -5.0f, -4.5f,  4.0f,  8.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },   0.0f, 18.0f,  0.0f, 36.0f, 94.0f, 65.0f, 50.0f },
        { "Harsh", "Broken Radio Static",       -60.0f,  8.0f, 3.0f, 120.0f,  68.0f, 12.0f, 4.0f,  75.0f,   0.0f,  5.0f, false,  72.0f, 20.0f, 35.0f,  78.0f, 2,  5, 2, { -9.0f, -4.0f,  8.0f,  6.0f, -6.0f,  0.0f,  0.0f,  0.0f,  0.0f },  15.0f, 88.0f,  0.0f, 48.0f, 32.0f,  0.0f,  0.0f },
        { "Harsh", "Lo-Fi Broken Amp",          -62.0f, 10.0f, 5.0f, 140.0f,  60.0f, 8.0f, 10.0f, 110.0f,   0.0f,  4.8f, false,  55.0f, 45.0f, 75.0f,  72.0f, 0,  5, 1, { -2.5f,  4.0f,  2.0f, -3.5f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },  30.0f, 75.0f, 45.0f, 20.0f,  0.0f,  0.0f,  0.0f },
        { "Harsh", "Razor Treble Buzzsaw",      -42.0f,  2.5f, 1.0f,  50.0f,  36.0f, 7.5f,  4.0f,  65.0f,   0.0f,  7.0f, false,  64.0f,  0.0f,  0.0f,  94.0f, 2,  5, 1, { -3.5f, -4.0f,  6.5f,  7.5f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },   0.0f, 28.0f,  0.0f, 90.0f, 44.0f,  0.0f,  0.0f },

        // --- Sludge (The heaviest, primal, earth-shaking & apocalyptic presets) ---
        { "Sludge", "Carnivore",                -48.0f,  4.0f, 1.0f,  75.0f,  54.0f, 8.0f,  4.0f,  85.0f,   0.0f,  5.0f, false,  62.0f, 14.0f, 42.0f,  95.0f, 2,  4, 2, {  5.5f,  4.0f, -1.5f,  6.0f,  1.5f,  0.0f,  0.0f,  0.0f,  0.0f },  36.0f, 22.0f, 68.0f, 52.0f,  0.0f, 14.0f, 26.0f },
        { "Sludge", "Leviathonator",            -46.0f,  5.0f, 1.5f,  85.0f,  38.0f, 6.0f,  7.0f,  90.0f,   0.0f,  6.0f, false,  44.0f, 30.0f, 60.0f,  88.0f, 1,  3, 1, {  3.5f,  2.0f,  3.5f,  1.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },  18.0f,  8.0f, 44.0f, 22.0f,  0.0f,  0.0f, 15.0f },
        { "Sludge", "Semi Truck",               -50.0f,  8.0f, 2.5f, 120.0f,  52.0f, 7.5f,  8.0f, 110.0f,   0.0f,  5.0f, false,  54.0f, 24.0f, 68.0f,  88.0f, 2,  4, 2, {  6.0f,  4.5f,  1.5f,  2.0f, -4.5f,  0.0f,  0.0f,  0.0f,  0.0f },  42.0f, 32.0f, 74.0f, 22.0f,  0.0f, 16.0f, 46.0f },
        { "Sludge", "Earthquake",               -58.0f, 14.0f, 5.0f, 200.0f,  62.0f, 8.0f, 10.0f, 150.0f,   0.0f,  3.0f, false,  66.0f, 58.0f, 84.0f,  94.0f, 2,  4, 3, { 11.0f,  8.0f,  1.5f, -5.0f, -7.5f,-10.0f,-12.0f,  0.0f,  0.0f },  84.0f, 36.0f, 88.0f,  0.0f,  0.0f, 48.0f, 98.0f },
        { "Sludge", "Mariana Trench",           -68.0f, 18.0f, 8.0f, 280.0f,  74.0f, 9.0f, 16.0f, 220.0f,   0.0f,  1.5f, false,  42.0f, 92.0f, 95.0f,  82.0f, 1,  4, 3, { 12.0f,  7.5f, -2.0f, -8.5f,-11.0f,-12.0f,-12.0f,  0.0f,  0.0f }, 100.0f, 18.0f, 78.0f,  0.0f, 54.0f, 68.0f, 96.0f },
        { "Sludge", "Hydrogen Bomb",            -56.0f,  0.0f, 0.5f,  90.0f,  94.0f, 20.0f, 1.0f,  60.0f,   0.0f,  8.0f, false, 100.0f,  0.0f, 55.0f, 100.0f, 2,  4, 2, { 12.0f,  5.5f, -4.5f,  9.5f, 10.5f,  0.0f,  0.0f,  0.0f,  0.0f },  58.0f, 82.0f, 92.0f, 95.0f, 38.0f, 85.0f, 100.0f },
        { "Sludge", "Symphony of Doom",         -54.0f, 10.0f, 4.0f, 160.0f,  45.0f, 6.0f, 12.0f, 140.0f,   0.0f,  3.0f, false,  30.0f, 60.0f, 55.0f,  86.0f, 1,  4, 1, {  2.5f,  1.5f, -1.5f,  1.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },  38.0f, 10.0f, 45.0f,  0.0f,  0.0f, 30.0f, 92.0f },
        { "Sludge", "Sub-Bass Baritone Wall",   -46.0f,  6.0f, 2.0f,  90.0f,  52.0f, 6.5f,  6.0f,  95.0f,   0.0f,  6.0f, false,  45.0f, 35.0f, 50.0f,  86.0f, 1,  4, 4, {  3.5f,  2.0f, -3.0f, -4.0f,  1.0f,  3.5f,  2.5f,  1.0f,  0.0f },  45.0f,  0.0f, 32.0f, 18.0f,  0.0f, 35.0f, 65.0f },
        { "Sludge", "Acoustic Fuzz Monster",    -50.0f,  8.0f, 3.0f, 110.0f,  35.0f, 5.5f,  8.0f, 100.0f,   0.0f,  6.0f, false,  65.0f, 55.0f, 70.0f,  96.0f, 2,  4, 1, {  3.0f,  1.0f, -1.5f,  1.5f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },  35.0f, 22.0f, 62.0f, 30.0f,  0.0f, 30.0f, 52.0f },

        // --- Effects (Rhythmic tremolo, stereo auto-pan & cavernous modulation) ---
        { "Effects", "Killswitch Stutter",       -42.0f,  2.0f, 0.8f,  45.0f,  55.0f, 10.0f, 4.0f,  65.0f,  92.0f, 13.5f, false,  48.0f, 10.0f, 15.0f,  85.0f, 2,  2, 1, {  2.0f, -4.0f,  3.5f,  4.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },   0.0f, 10.0f,  0.0f, 30.0f, 30.0f, 35.0f, 45.0f },
        { "Effects", "Haunted Stereo Auto-Pan",  -58.0f, 10.0f, 3.0f, 140.0f,  35.0f,  4.0f, 12.0f, 120.0f,  82.0f,  2.8f, true,   15.0f, 70.0f, 60.0f,  64.0f, 0,  3, 0, {  1.5f, -1.0f,  2.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },  28.0f, 12.0f,  0.0f,  0.0f, 40.0f, 40.0f, 68.0f },
        { "Effects", "Blackgaze Shoegaze Wall",  -60.0f, 12.0f, 5.0f, 180.0f,  48.0f,  4.5f, 12.0f, 130.0f,  36.0f,  1.8f, true,   25.0f, 65.0f, 45.0f,  76.0f, 1,  2, 2, {  2.0f, -1.5f, -2.5f,  2.5f,  5.0f,  0.0f,  0.0f,  0.0f,  0.0f },  15.0f, 20.0f, 18.0f, 15.0f, 48.0f, 55.0f, 95.0f },
        { "Effects", "Cybernetic Ice Machine",   -42.0f,  3.0f, 1.0f,  50.0f,  45.0f,  9.0f,  4.0f,  60.0f,  70.0f, 14.0f, true,   62.0f,  0.0f,  0.0f,  88.0f, 2,  5, 1, { -2.0f, -6.0f,  4.0f,  6.5f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },   0.0f, 25.0f,  0.0f, 50.0f, 92.0f, 40.0f, 55.0f },
        { "Effects", "Helicopter Chop Pan",      -44.0f,  3.0f, 1.0f,  55.0f,  50.0f,  8.0f,  5.0f,  70.0f,  96.0f,  9.2f, true,   36.0f, 25.0f, 30.0f,  78.0f, 1,  1, 1, {  2.0f, -2.5f,  2.5f,  3.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },   0.0f,  0.0f,  0.0f, 18.0f, 20.0f, 45.0f, 50.0f },
        { "Effects", "Cathedral Octave Swell",   -64.0f, 14.0f, 6.0f, 200.0f,  56.0f,  4.0f, 20.0f, 170.0f,  42.0f,  1.2f, true,   12.0f, 80.0f, 70.0f,  58.0f, 0,  2, 1, {  2.0f, -2.0f,  1.5f,  4.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },  20.0f,  0.0f,  0.0f,  0.0f, 30.0f, 75.0f, 100.0f },
        { "Effects", "Swarming Doom Tremolo",    -52.0f,  8.0f, 3.0f, 130.0f,  46.0f,  6.0f, 10.0f, 120.0f,  76.0f,  5.4f, false,  34.0f, 50.0f, 60.0f,  86.0f, 1,  4, 1, {  3.5f,  2.0f, -2.0f,  0.5f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },  42.0f, 14.0f, 58.0f,  0.0f,  0.0f, 36.0f, 62.0f }
    };
}

juce::AudioProcessorValueTreeState::ParameterLayout FSDistortion1AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Bottom Footer: I/O, Master Volume & Stereo/Mono (preserved across presets)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "inputGain", 1 }, "Input Gain",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output", 1 }, "Output Gain",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), -4.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "masterVol", 1 }, "Volume",
        juce::NormalisableRange<float> (-60.0f, 6.0f, 0.1f, 1.6f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "monoMode", 1 }, "Mono Output", false));

    // Gate + Suboptions
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "gate", 1 }, "Gate",
        juce::NormalisableRange<float> (-80.0f, -10.0f, 0.5f), -52.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "gateKnee", 1 }, "Gate Knee",
        juce::NormalisableRange<float> (0.0f, 24.0f, 0.5f), 6.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "gateAttack", 1 }, "Gate Attack",
        juce::NormalisableRange<float> (0.5f, 50.0f, 0.5f, 0.5f), 2.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "gateRelease", 1 }, "Gate Release",
        juce::NormalisableRange<float> (15.0f, 500.0f, 1.0f, 0.5f), 80.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    // Compressor + Suboptions
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "comp", 1 }, "Compressor",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 15.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compRatio", 1 }, "Comp Ratio",
        juce::NormalisableRange<float> (1.5f, 20.0f, 0.5f, 0.5f), 4.0f,
        juce::AudioParameterFloatAttributes().withLabel (":1")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compAttack", 1 }, "Comp Attack",
        juce::NormalisableRange<float> (1.0f, 80.0f, 0.5f, 0.5f), 8.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compRelease", 1 }, "Comp Release",
        juce::NormalisableRange<float> (20.0f, 500.0f, 1.0f, 0.5f), 90.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    // Tremolo + Speed + Trem/Pan Mode
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tremolo", 1 }, "Tremolo",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tremSpeed", 1 }, "Tremolo Speed",
        juce::NormalisableRange<float> (0.5f, 20.0f, 0.1f, 0.6f), 6.5f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "tremPan", 1 }, "Tremolo Auto-Pan", false));

    // Clipper + Suboptions
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "clipper", 1 }, "Clipper",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "clipSoftness", 1 }, "Clip Softness",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 25.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "clipWarmth", 1 }, "Clip Warmth",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 20.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    // Hero Drive + 3-Way Character Mode (Default: 50% SOFT)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "drive", 1 }, "Drive",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "driveMode", 1 }, "Drive Character",
        juce::StringArray { "SOFT", "CRUNCH", "DESTROY" }, 0));

    // 5 Amp / Cab Options + Direct Bypass
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "ampModel", 1 }, "Amp Model",
        juce::StringArray {
            "OFF (DIRECT)",
            "IRON 4x12 STACK",
            "RECTO DUAL 4x12",
            "BRIT PLEXI 800",
            "DOOM ORANGE 2x15",
            "FROST METAL COMBO"
        }, 1));

    // Dynamic EQ Adjuster Mode + 9 Bands
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "eqMode", 1 }, "EQ Adjuster Bands",
        juce::StringArray { "3-BAND", "4-BAND", "5-BAND", "7-BAND", "9-BAND" }, 1));

    const float defaultEqVals[9] = { 2.5f, -2.5f, 1.5f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    for (int i = 0; i < 9; ++i)
    {
        const juce::String id   = "eq" + juce::String (i + 1);
        const juce::String name = "EQ Band " + juce::String (i + 1);
        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name,
            juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), defaultEqVals[i],
            juce::AudioParameterFloatAttributes().withLabel ("dB")));
    }

    // Tone Mutations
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
        juce::ParameterID { "resonate", 1 }, "Resonate",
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

    auto setParam = [this] (const juce::String& paramID, float value)
    {
        if (auto* param = apvts.getParameter (paramID))
        {
            const float norm = param->convertTo0to1 (value);
            param->beginChangeGesture();
            param->setValueNotifyingHost (norm);
            param->endChangeGesture();
        }
    };

    // Preserve IN, OUT, VOL, and STEREO/MONO when switching presets
    setParam ("gate",         p.gate);
    setParam ("gateKnee",     p.gateKnee);
    setParam ("gateAttack",   p.gateAttack);
    setParam ("gateRelease",  p.gateRelease);
    setParam ("comp",         p.comp);
    setParam ("compRatio",    p.compRatio);
    setParam ("compAttack",   p.compAttack);
    setParam ("compRelease",  p.compRelease);
    setParam ("tremolo",      p.tremolo);
    setParam ("tremSpeed",    p.tremSpeed);
    setParam ("tremPan",      p.tremPan ? 1.0f : 0.0f);
    setParam ("clipper",      p.clipper);
    setParam ("clipSoftness", p.clipSoftness);
    setParam ("clipWarmth",   p.clipWarmth);
    setParam ("drive",        p.drive);
    setParam ("driveMode",    static_cast<float> (p.driveMode));
    setParam ("ampModel",     static_cast<float> (p.ampModel));
    setParam ("eqMode",       static_cast<float> (p.eqMode));

    for (int i = 0; i < 9; ++i)
        setParam ("eq" + juce::String (i + 1), p.eqBands[static_cast<size_t> (i)]);

    setParam ("dark",         p.dark);
    setParam ("noisy",        p.noisy);
    setParam ("sludge",       p.sludge);
    setParam ("harsh",        p.harsh);
    setParam ("cold",         p.cold);
    setParam ("resonate",     p.resonate);
    setParam ("overlord",     p.overlord);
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
    const int maxSamples  = static_cast<int> (reader->sampleRate * 900.0);
    const int numSamples  = static_cast<int> (juce::jmin<juce::int64> (reader->lengthInSamples, maxSamples));

    juce::AudioBuffer<float> tempBuffer (numChannels, numSamples);
    reader->read (&tempBuffer, 0, numSamples, 0, true, numChannels > 1);

    const double durationSec = static_cast<double> (numSamples) / juce::jmax (1.0, reader->sampleRate);

    {
        const juce::SpinLock::ScopedLockType lock (testAudioLock);
        testAudioBuffer     = std::move (tempBuffer);
        testAudioSampleRate = reader->sampleRate;
        testAudioPlayhead   = 0.0;
        loadedTestAudioName = file.getFileName();
    }

    testAudioPosNorm.store (0.0);
    testAudioDurationSec.store (durationSec);
    pendingSeekNormalized.store (-1.0);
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

void FSDistortion1AudioProcessor::seekTestAudioNormalized (double normalizedPos) noexcept
{
    const double clamped = juce::jlimit (0.0, 0.9999, normalizedPos);
    pendingSeekNormalized.store (clamped);
    testAudioPosNorm.store (clamped);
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

    gateEnvState  = 0.0f;
    gateGainState = 1.0f;
    preCompressor.prepare (spec);
    compDryBuffer.setSize (static_cast<int> (numChannels), safeBlock * 2, false, true, true);

    preHPF.prepare (spec);
    preMidPush.prepare (spec);
    preFizzCut.prepare (spec);

    *preMidPush.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        sampleRate, 1050.0f, 0.85f, juce::Decibels::decibelsToGain (5.5f));
    *preFizzCut.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass (
        sampleRate, 5200.0f, 0.707f);

    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
        numChannels, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
    oversampler->initProcessing (static_cast<size_t> (safeBlock));
    setLatencySamples (static_cast<int> (oversampler->getLatencyInSamples()));

    dcBlockStage1.assign (numChannels, DCBlockerState{});
    dcBlockStage2.assign (numChannels, DCBlockerState{});
    sludgeEnv.assign (numChannels, 0.0f);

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

    tremoloPhase = 0.0;

    octSubStates.assign (numChannels, MultiOctaveSubState{});
    subOct1Buffer.setSize (static_cast<int> (numChannels), safeBlock * 2, false, true, true);
    subOct2Buffer.setSize (static_cast<int> (numChannels), safeBlock * 2, false, true, true);

    resOctUpDC.assign (numChannels, DCBlockerState{});
    resChorusSize = static_cast<int> (sampleRate * 0.045) + 32;
    resChorusBuffers.assign (numChannels, std::vector<float> (static_cast<size_t> (resChorusSize), 0.0f));
    resChorusWritePos.assign (numChannels, 0);
    resLfoPhaseL = 0.0;
    resLfoPhaseR = 1.5707963;

    resDelaySize = static_cast<int> (sampleRate * 0.25) + 64;
    resDelayBuffers.assign (numChannels, std::vector<float> (static_cast<size_t> (resDelaySize), 0.0f));
    resDelayWritePos.assign (numChannels, 0);
    resDelayDamp.assign (numChannels, 0.0f);

    resWetBuffer.setSize (static_cast<int> (numChannels), safeBlock * 2, false, true, true);
    resHPF.prepare (spec);
    resLowShelf.prepare (spec);
    resHighShelf.prepare (spec);

    *resHPF.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 55.0f, 0.75f);
    *resLowShelf.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (
        sampleRate, 110.0f, 0.707f, juce::Decibels::decibelsToGain (2.5f));
    *resHighShelf.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (
        sampleRate, 5000.0f, 0.707f, juce::Decibels::decibelsToGain (5.5f));

    ovlOctUpDC.assign (numChannels, DCBlockerState{});
    ovlEnsSize = static_cast<int> (sampleRate * 0.08) + 64;
    ovlEnsBuffers.assign (numChannels, std::vector<float> (static_cast<size_t> (ovlEnsSize), 0.0f));
    ovlEnsWritePos.assign (numChannels, 0);
    ovlLfoPhases = { 0.0, 1.5707963, 3.1415926, 4.7123889 };

    ovlDelaySize = static_cast<int> (sampleRate * 0.45) + 64;
    ovlDelayBuffers.assign (numChannels, std::vector<float> (static_cast<size_t> (ovlDelaySize), 0.0f));
    ovlDelayWritePos.assign (numChannels, 0);
    ovlDelayDamp.assign (numChannels, 0.0f);

    ovlWetBuffer.setSize (static_cast<int> (numChannels), safeBlock * 2, false, true, true);
    ovlHPF.prepare (spec);
    ovlLowShelf.prepare (spec);
    ovlMidScoop.prepare (spec);
    ovlHighShelf.prepare (spec);

    *ovlHPF.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 48.0f, 0.75f);
    *ovlLowShelf.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (
        sampleRate, 105.0f, 0.707f, juce::Decibels::decibelsToGain (4.5f));
    *ovlMidScoop.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        sampleRate, 360.0f, 0.9f, juce::Decibels::decibelsToGain (-2.5f));
    *ovlHighShelf.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (
        sampleRate, 5200.0f, 0.707f, juce::Decibels::decibelsToGain (6.5f));

    clipWarmDC.assign (numChannels, DCBlockerState{});
    clipWarmLP.assign (numChannels, 0.0f);

    for (auto& f : eqFilters)
        f.prepare (spec);

    ampHPF.prepare (spec);
    ampPeak1.prepare (spec);
    ampPeak2.prepare (spec);
    ampLPF1.prepare (spec);
    ampLPF2.prepare (spec);

    lastAutoHPF  = -1.0f;
    lastEqMode   = -1;
    lastEqDb.fill (-999.0f);
    lastAmpModel = -1;
    lastDark = lastSludge = lastHarsh = lastCold = -1.0f;

    smoothedInputGain.reset (sampleRate, 0.02);
    smoothedInputGain.setCurrentAndTargetValue (
        juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("inputGain")->load()));

    smoothedDrive.reset (sampleRate * 4.0, 0.02);
    smoothedDrive.setCurrentAndTargetValue (apvts.getRawParameterValue ("drive")->load() / 100.0f);

    smoothedOutputGain.reset (sampleRate, 0.02);
    smoothedOutputGain.setCurrentAndTargetValue (
        juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("output")->load()));

    smoothedMasterVol.reset (sampleRate, 0.02);
    const float volDb = apvts.getRawParameterValue ("masterVol")->load();
    smoothedMasterVol.setCurrentAndTargetValue (volDb <= -59.5f ? 0.0f : juce::Decibels::decibelsToGain (volDb));

    analyzerFifo.reset();
    analyzerPreScratch.assign (static_cast<size_t> (safeBlock * 2), 0.0f);
    analyzerPostScratch.assign (static_cast<size_t> (safeBlock * 2), 0.0f);
}

void FSDistortion1AudioProcessor::releaseResources()
{
    if (oversampler)
        oversampler->reset();
}

void FSDistortion1AudioProcessor::updateFilters (int eqMode, const std::array<float, 9>& eqDb, int ampModel,
                                                 float dark, float sludge, float harsh, float cold)
{
    const float maxFreq = static_cast<float> (currentSampleRate * 0.45);

    const float autoHPF = juce::jmax (65.0f, 155.0f - sludge * 90.0f);
    if (std::abs (autoHPF - lastAutoHPF) > 0.01f)
    {
        *preHPF.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (
            currentSampleRate, autoHPF, 0.85f);
        lastAutoHPF = autoHPF;
    }

    const int mode         = juce::jlimit (0, 4, eqMode);
    const int numBands     = getNumBandsForEqMode (mode);
    const bool modeChanged = (mode != lastEqMode);

    for (int i = 0; i < numBands; ++i)
    {
        const auto idx = static_cast<size_t> (i);
        if (modeChanged || std::abs (eqDb[idx] - lastEqDb[idx]) > 0.01f)
        {
            const auto& spec = kEqSpecs[mode][i];
            const float freq = juce::jmin (spec.freq, maxFreq);
            const float gain = juce::Decibels::decibelsToGain (eqDb[idx]);

            if (spec.type == 0)
                *eqFilters[idx].state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (currentSampleRate, freq, spec.q, gain);
            else if (spec.type == 1)
                *eqFilters[idx].state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, freq, spec.q, gain);
            else
                *eqFilters[idx].state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (currentSampleRate, freq, spec.q, gain);

            lastEqDb[idx] = eqDb[idx];
        }
    }
    lastEqMode = mode;

    if (ampModel != lastAmpModel)
    {
        switch (ampModel)
        {
            case 1: // IRON 4x12 STACK
                *ampHPF.state   = *juce::dsp::IIR::Coefficients<float>::makeHighPass (currentSampleRate, 85.0f, 0.80f);
                *ampPeak1.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, 118.0f, 1.6f, juce::Decibels::decibelsToGain (3.5f));
                *ampPeak2.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, 3600.0f, 2.2f, juce::Decibels::decibelsToGain (-5.5f));
                *ampLPF1.state  = *juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, juce::jmin (4600.0f, maxFreq), 0.85f);
                *ampLPF2.state  = *juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, juce::jmin (4600.0f, maxFreq), 0.85f);
                break;

            case 2: // RECTO DUAL 4x12
                *ampHPF.state   = *juce::dsp::IIR::Coefficients<float>::makeHighPass (currentSampleRate, 70.0f, 0.85f);
                *ampPeak1.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, 98.0f, 1.4f, juce::Decibels::decibelsToGain (5.0f));
                *ampPeak2.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, 620.0f, 1.1f, juce::Decibels::decibelsToGain (-5.5f));
                *ampLPF1.state  = *juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, juce::jmin (5200.0f, maxFreq), 0.95f);
                *ampLPF2.state  = *juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, juce::jmin (5200.0f, maxFreq), 0.95f);
                break;

            case 3: // BRIT PLEXI 800
                *ampHPF.state   = *juce::dsp::IIR::Coefficients<float>::makeHighPass (currentSampleRate, 115.0f, 0.75f);
                *ampPeak1.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, 1450.0f, 1.2f, juce::Decibels::decibelsToGain (5.0f));
                *ampPeak2.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, 4100.0f, 2.0f, juce::Decibels::decibelsToGain (-3.5f));
                *ampLPF1.state  = *juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, juce::jmin (4300.0f, maxFreq), 0.80f);
                *ampLPF2.state  = *juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, juce::jmin (4300.0f, maxFreq), 0.80f);
                break;

            case 4: // DOOM ORANGE 2x15
                *ampHPF.state   = *juce::dsp::IIR::Coefficients<float>::makeHighPass (currentSampleRate, 55.0f, 0.80f);
                *ampPeak1.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, 165.0f, 1.1f, juce::Decibels::decibelsToGain (5.5f));
                *ampPeak2.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, 2600.0f, 1.3f, juce::Decibels::decibelsToGain (-4.5f));
                *ampLPF1.state  = *juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, juce::jmin (3300.0f, maxFreq), 0.75f);
                *ampLPF2.state  = *juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, juce::jmin (3300.0f, maxFreq), 0.75f);
                break;

            case 5: // FROST METAL COMBO
                *ampHPF.state   = *juce::dsp::IIR::Coefficients<float>::makeHighPass (currentSampleRate, 175.0f, 0.80f);
                *ampPeak1.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, 2500.0f, 1.4f, juce::Decibels::decibelsToGain (5.5f));
                *ampPeak2.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, 500.0f, 1.1f, juce::Decibels::decibelsToGain (-4.5f));
                *ampLPF1.state  = *juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, juce::jmin (6500.0f, maxFreq), 0.90f);
                *ampLPF2.state  = *juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, juce::jmin (6500.0f, maxFreq), 0.90f);
                break;

            default:
                break;
        }
        lastAmpModel = ampModel;
    }

    if (std::abs (dark - lastDark) > 0.001f)
    {
        const float cutoff = 16000.0f * std::pow (1400.0f / 16000.0f, dark);
        *darkLPF.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass (
            currentSampleRate, juce::jmin (cutoff, maxFreq), 0.8f);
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

    // Standalone Audio File Looper + Timeline Scrubbing
    if (isStandalone() && testAudioLoaded.load())
    {
        buffer.clear();
        const juce::SpinLock::ScopedTryLockType lock (testAudioLock);
        if (lock.isLocked() && testAudioBuffer.getNumSamples() > 1)
        {
            const int srcSamples  = testAudioBuffer.getNumSamples();
            const int srcChannels = testAudioBuffer.getNumChannels();

            const double reqSeek = pendingSeekNormalized.exchange (-1.0);
            if (reqSeek >= 0.0)
                testAudioPlayhead = juce::jlimit (0.0, static_cast<double> (srcSamples - 1),
                                                  reqSeek * static_cast<double> (srcSamples));

            if (testAudioPlaying.load())
            {
                const double ratio = testAudioSampleRate / currentSampleRate;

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

            testAudioPosNorm.store (testAudioPlayhead / static_cast<double> (srcSamples));
        }
    }

    // Load parameters
    const float inDb         = apvts.getRawParameterValue ("inputGain")->load();
    const float outDb        = apvts.getRawParameterValue ("output")->load();
    const float masterVolDb  = apvts.getRawParameterValue ("masterVol")->load();
    const bool  monoMode     = apvts.getRawParameterValue ("monoMode")->load() > 0.5f;

    const float gateDb       = apvts.getRawParameterValue ("gate")->load();
    const float gateKneeDb   = apvts.getRawParameterValue ("gateKnee")->load();
    const float gateAttMs    = apvts.getRawParameterValue ("gateAttack")->load();
    const float gateRelMs    = apvts.getRawParameterValue ("gateRelease")->load();

    const float comp         = apvts.getRawParameterValue ("comp")->load() / 100.0f;
    const float compRatio    = apvts.getRawParameterValue ("compRatio")->load();
    const float compAttMs    = apvts.getRawParameterValue ("compAttack")->load();
    const float compRelMs    = apvts.getRawParameterValue ("compRelease")->load();

    const float tremolo      = apvts.getRawParameterValue ("tremolo")->load() / 100.0f;
    const float tremSpeedHz  = apvts.getRawParameterValue ("tremSpeed")->load();
    const bool  tremPan      = apvts.getRawParameterValue ("tremPan")->load() > 0.5f;

    const float clipper      = apvts.getRawParameterValue ("clipper")->load() / 100.0f;
    const float clipSoftness = apvts.getRawParameterValue ("clipSoftness")->load() / 100.0f;
    const float clipWarmth   = apvts.getRawParameterValue ("clipWarmth")->load() / 100.0f;

    const float driveNorm    = apvts.getRawParameterValue ("drive")->load() / 100.0f;
    const int   driveMode    = static_cast<int> (std::round (apvts.getRawParameterValue ("driveMode")->load()));

    const int   ampModel     = static_cast<int> (std::round (apvts.getRawParameterValue ("ampModel")->load()));
    const int   eqMode       = static_cast<int> (std::round (apvts.getRawParameterValue ("eqMode")->load()));

    std::array<float, 9> eqDb {};
    static const char* eqIds[9] = { "eq1", "eq2", "eq3", "eq4", "eq5", "eq6", "eq7", "eq8", "eq9" };
    for (int i = 0; i < 9; ++i)
        eqDb[static_cast<size_t> (i)] = apvts.getRawParameterValue (eqIds[i])->load();

    const float dark         = apvts.getRawParameterValue ("dark")->load() / 100.0f;
    const float noisy        = apvts.getRawParameterValue ("noisy")->load() / 100.0f;
    const float sludge       = apvts.getRawParameterValue ("sludge")->load() / 100.0f;
    const float harsh        = apvts.getRawParameterValue ("harsh")->load() / 100.0f;
    const float cold         = apvts.getRawParameterValue ("cold")->load() / 100.0f;
    const float resonate     = apvts.getRawParameterValue ("resonate")->load() / 100.0f;
    const float overlord     = apvts.getRawParameterValue ("overlord")->load() / 100.0f;

    smoothedInputGain.setTargetValue (juce::Decibels::decibelsToGain (inDb));
    smoothedDrive.setTargetValue (driveNorm);
    smoothedOutputGain.setTargetValue (juce::Decibels::decibelsToGain (outDb));
    smoothedMasterVol.setTargetValue (masterVolDb <= -59.5f ? 0.0f : juce::Decibels::decibelsToGain (masterVolDb));

    // Stage 0: Input Gain + Capture Pre-FX Audio for Analyzer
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

    updateFilters (eqMode, eqDb, ampModel, dark, sludge, harsh, cold);

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);

    // Stage 1: Stereo-Linked Soft-Knee Noise Gate
    if (gateDb > -79.5f)
    {
        const float srF      = static_cast<float> (currentSampleRate);
        const float detAtt   = 1.0f - std::exp (-1.0f / (0.001f * srF));
        const float detRel   = 1.0f - std::exp (-1.0f / (0.025f * srF));
        const float gainAtt  = 1.0f - std::exp (-1.0f / (juce::jmax (0.0005f, gateAttMs * 0.001f) * srF));
        const float gainRel  = 1.0f - std::exp (-1.0f / (juce::jmax (0.005f,  gateRelMs * 0.001f) * srF));
        const float halfKnee = gateKneeDb * 0.5f;
        const float expSlope = 0.90f;

        for (int s = 0; s < numSamples; ++s)
        {
            float peak = 0.0f;
            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
                peak = juce::jmax (peak, std::abs (buffer.getSample (ch, s)));

            gateEnvState += (peak > gateEnvState ? detAtt : detRel) * (peak - gateEnvState);
            const float levelDb = juce::Decibels::gainToDecibels (gateEnvState, -100.0f);

            float targetGainDb = 0.0f;
            if (levelDb >= gateDb + halfKnee)
                targetGainDb = 0.0f;
            else if (gateKneeDb > 0.05f && levelDb > gateDb - halfKnee)
            {
                const float diff = (gateDb + halfKnee) - levelDb;
                targetGainDb = -expSlope * (diff * diff) / (2.0f * gateKneeDb);
            }
            else
                targetGainDb = expSlope * (levelDb - gateDb);

            targetGainDb = juce::jlimit (-66.0f, 0.0f, targetGainDb);
            const float targetGain = juce::Decibels::decibelsToGain (targetGainDb);

            gateGainState += (targetGain > gateGainState ? gainAtt : gainRel) * (targetGain - gateGainState);

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
                buffer.setSample (ch, s, buffer.getSample (ch, s) * gateGainState);
        }
    }
    else
    {
        gateGainState = 1.0f;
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
        preCompressor.setRatio (compRatio);
        preCompressor.setAttack (compAttMs);
        preCompressor.setRelease (compRelMs);
        preCompressor.process (context);

        const float ratioMakeup = juce::jlimit (0.0f, 4.0f, (compRatio - 1.5f) * 0.22f);
        const float makeup      = juce::Decibels::decibelsToGain (comp * (6.5f + ratioMakeup));
        const float wetMix      = juce::jmin (1.0f, comp * 1.6f);
        const float dryMix      = 1.0f - wetMix;

        for (int ch = 0; ch < totalNumOutputChannels && ch < compDryBuffer.getNumChannels(); ++ch)
        {
            auto* dst = buffer.getWritePointer (ch);
            const auto* dry = compDryBuffer.getReadPointer (ch);
            for (int s = 0; s < numSamples; ++s)
                dst[s] = dry[s] * dryMix + (dst[s] * makeup) * wetMix;
        }
    }

    // Track clean -1 & -2 Octaves BEFORE heavy distortion
    const int safeOctSamples = juce::jmin (numSamples, subOct1Buffer.getNumSamples());
    if ((resonate > 0.005f || overlord > 0.005f) && safeOctSamples > 0)
    {
        const float lpCoeff = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 155.0f
                                               / static_cast<float> (currentSampleRate));
        const float envAtt  = 1.0f - std::exp (-1.0f / (0.004f * static_cast<float> (currentSampleRate)));
        const float envRel  = 1.0f - std::exp (-1.0f / (0.110f * static_cast<float> (currentSampleRate)));

        for (int ch = 0; ch < totalNumOutputChannels && ch < subOct1Buffer.getNumChannels(); ++ch)
        {
            const auto chIdx = static_cast<size_t> (ch);
            if (chIdx >= octSubStates.size())
                continue;

            const auto* src = buffer.getReadPointer (ch);
            auto* s1Dst     = subOct1Buffer.getWritePointer (ch);
            auto* s2Dst     = subOct2Buffer.getWritePointer (ch);

            for (int s = 0; s < safeOctSamples; ++s)
            {
                float sub1 = 0.0f, sub2 = 0.0f;
                octSubStates[chIdx].process (src[s], lpCoeff, envAtt, envRel, sub1, sub2);
                s1Dst[s] = std::tanh (sub1 * 1.9f);
                s2Dst[s] = std::tanh (sub2 * 1.7f);
            }
        }
    }

    if (distortionActive)
    {
        preMidPush.process (context);
        preFizzCut.process (context);
    }

    // Pre-Distortion Mutations: DARK & NOISY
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

    // Stage 2: 4x Oversampled Distortion (SOFT / CRUNCH / DESTROY)
    if (distortionActive)
    {
        auto oversampledBlock = oversampler->processSamplesUp (block);
        const auto osChannels = oversampledBlock.getNumChannels();
        const auto osSamples  = oversampledBlock.getNumSamples();
        const float osSR      = static_cast<float> (currentSampleRate * 4.0);
        const float sagAtt    = 1.0f - std::exp (-1.0f / (0.014f * osSR));
        const float sagRel    = 1.0f - std::exp (-1.0f / (0.160f * osSR));
        const float modeScale = (driveMode == 0) ? 0.62f : (driveMode == 2 ? 1.55f : 1.0f);

        for (size_t s = 0; s < osSamples; ++s)
        {
            const float d     = smoothedDrive.getNextValue();
            const float gain1 = (2.5f + d * 25.0f) * modeScale + sludge * 12.0f + harsh * 10.0f;
            const float gain2 = (1.8f + d * 19.0f) * modeScale + sludge * 14.0f + harsh * 12.0f;

            for (size_t ch = 0; ch < osChannels; ++ch)
            {
                if (ch >= dcBlockStage1.size())
                    continue;

                auto* channelData = oversampledBlock.getChannelPointer (ch);
                float x = channelData[s];

                const float absX = std::abs (x);
                float& env = sludgeEnv[ch];
                env += (absX > env ? sagAtt : sagRel) * (absX - env);

                const float baseBias    = (driveMode == 0) ? 0.10f : (driveMode == 2 ? 0.35f : 0.18f);
                const float dynamicBias = baseBias + sludge * (0.35f + juce::jmin (env * 4.0f, 1.4f));

                if (driveMode == 0)
                {
                    x = (2.0f / juce::MathConstants<float>::pi) * std::atan (x * gain1 * 1.15f + dynamicBias)
                      - (2.0f / juce::MathConstants<float>::pi) * std::atan (dynamicBias);
                    x = dcBlockStage1[ch].process (x);
                    x = std::tanh (x * (gain2 * 0.72f));
                }
                else if (driveMode == 1)
                {
                    x = std::tanh (x * gain1 + dynamicBias) - std::tanh (dynamicBias);
                    x = dcBlockStage1[ch].process (x);

                    const float driven = x * gain2;
                    if (driven >= 0.0f)
                        x = std::tanh (driven * (1.65f + sludge * 0.9f));
                    else
                        x = std::tanh (driven * (0.95f - sludge * 0.25f)) * 1.05f;
                }
                else
                {
                    x = std::tanh (x * gain1 * 1.15f + dynamicBias) - std::tanh (dynamicBias);
                    x = dcBlockStage1[ch].process (x);

                    const float fold     = std::sin (x * (3.6f + d * 6.8f));
                    const float octFuzz  = (std::abs (x) * 2.2f - 0.75f);
                    const float hardClip = juce::jlimit (-0.75f, 0.75f, x * gain2 * 0.85f) * 1.25f;
                    const float rawMix   = fold * 0.42f + octFuzz * 0.33f + hardClip * 0.45f;

                    const float steps    = 14.0f - d * 6.0f;
                    const float crushed  = std::round (rawMix * steps) / steps;
                    x = std::tanh ((rawMix * 0.72f + crushed * 0.28f) * 1.35f);
                }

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

    // Stage 3: Dynamic 3 / 4 / 5 / 7 / 9-Band EQ Adjuster
    const int activeEqBands = getNumBandsForEqMode (eqMode);
    for (int i = 0; i < activeEqBands; ++i)
        eqFilters[static_cast<size_t> (i)].process (context);

    // Stage 4: Tone Mutation Post-EQ & COLD Comb / Ring-Mod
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

    // Stage 5: 5-Model Amp / Cab Voicing Engine
    if (ampModel > 0)
    {
        ampHPF.process (context);
        ampPeak1.process (context);
        ampPeak2.process (context);
        ampLPF1.process (context);
        ampLPF2.process (context);
    }

    // Stage 5b: Rhythmic Tremolo or Stereo Auto-Pan
    if (tremolo > 0.005f)
    {
        const double phaseInc = (2.0 * juce::MathConstants<double>::pi * static_cast<double> (tremSpeedHz))
                                / currentSampleRate;
        const float effDepth  = juce::jmin (0.96f, tremolo * 0.96f);
        const float steepness = tremPan ? (1.0f + tremolo * 2.2f) : (1.0f + tremolo * 4.5f);
        const float normTanh  = 1.0f / std::tanh (steepness);
        const float panScale  = 1.41421356f * (1.0f - 0.12f * effDepth);

        for (int s = 0; s < numSamples; ++s)
        {
            const float sineVal = static_cast<float> (std::sin (tremoloPhase));
            const float shaped  = std::tanh (sineVal * steepness) * normTanh;

            tremoloPhase += phaseInc;
            if (tremoloPhase >= 2.0 * juce::MathConstants<double>::pi)
                tremoloPhase -= 2.0 * juce::MathConstants<double>::pi;

            if (tremPan && totalNumOutputChannels >= 2)
            {
                const float panPos = juce::jlimit (0.0f, 1.0f, 0.5f + 0.5f * shaped * effDepth);
                const float angle  = panPos * juce::MathConstants<float>::halfPi;
                const float gainL  = std::cos (angle) * panScale;
                const float gainR  = std::sin (angle) * panScale;

                buffer.setSample (0, s, buffer.getSample (0, s) * gainL);
                buffer.setSample (1, s, buffer.getSample (1, s) * gainR);
            }
            else
            {
                const float envGain = 1.0f - effDepth * (0.5f - 0.5f * shaped);
                for (int ch = 0; ch < totalNumOutputChannels; ++ch)
                    buffer.setSample (ch, s, buffer.getSample (ch, s) * envGain);
            }
        }
    }

    // Stage 6a: RESONATE
    if (resonate > 0.005f && safeOctSamples > 0 && numSamples <= resWetBuffer.getNumSamples())
    {
        const double incL = (2.0 * juce::MathConstants<double>::pi * 0.45) / currentSampleRate;
        const double incR = (2.0 * juce::MathConstants<double>::pi * 0.61) / currentSampleRate;

        const int delaySamplesL = juce::jlimit (16, resDelaySize - 4,
                                                static_cast<int> (currentSampleRate * (0.024 + resonate * 0.018)));
        const int delaySamplesR = juce::jlimit (16, resDelaySize - 4,
                                                static_cast<int> (currentSampleRate * (0.037 + resonate * 0.026)));
        const float delayFb = 0.14f + resonate * 0.22f;

        for (int s = 0; s < safeOctSamples; ++s)
        {
            const float lfoL = static_cast<float> (std::sin (resLfoPhaseL));
            const float lfoR = static_cast<float> (std::sin (resLfoPhaseR));

            resLfoPhaseL += incL;
            resLfoPhaseR += incR;
            if (resLfoPhaseL >= 2.0 * juce::MathConstants<double>::pi) resLfoPhaseL -= 2.0 * juce::MathConstants<double>::pi;
            if (resLfoPhaseR >= 2.0 * juce::MathConstants<double>::pi) resLfoPhaseR -= 2.0 * juce::MathConstants<double>::pi;

            float delayedTap[2] = { 0.0f, 0.0f };
            const int activeCh = juce::jmin (2, totalNumOutputChannels);
            for (int ch = 0; ch < activeCh; ++ch)
            {
                const auto chIdx = static_cast<size_t> (ch);
                if (chIdx >= resDelayBuffers.size())
                    continue;
                const int dSamp = (ch == 0) ? delaySamplesL : delaySamplesR;
                int rIdx = resDelayWritePos[chIdx] - dSamp;
                if (rIdx < 0)
                    rIdx += resDelaySize;
                delayedTap[ch] = resDelayBuffers[chIdx][static_cast<size_t> (rIdx)];
            }

            for (int ch = 0; ch < totalNumOutputChannels && ch < resWetBuffer.getNumChannels(); ++ch)
            {
                const auto chIdx = static_cast<size_t> (ch);
                if (chIdx >= resChorusBuffers.size() || chIdx >= resDelayBuffers.size())
                    continue;

                const float src     = buffer.getSample (ch, s);
                const float octUp   = resOctUpDC[chIdx].process (std::abs (src)) * 0.72f;
                const float dupFeed = src * 0.85f + octUp * 0.42f;

                auto& cBuf = resChorusBuffers[chIdx];
                int& cWp   = resChorusWritePos[chIdx];
                cBuf[static_cast<size_t> (cWp)] = dupFeed;

                const float baseMs = (ch % 2 == 0) ? 8.5f : 12.8f;
                const float modMs  = ((ch % 2 == 0) ? lfoL : lfoR) * (1.4f + resonate * 1.2f);
                const float dSamp  = juce::jlimit (2.0f, static_cast<float> (resChorusSize - 3),
                                                   static_cast<float> (currentSampleRate) * (baseMs + modMs) * 0.001f);

                float readPos = static_cast<float> (cWp) - dSamp;
                if (readPos < 0.0f)
                    readPos += static_cast<float> (resChorusSize);

                const int idx0   = static_cast<int> (readPos) % resChorusSize;
                const int idx1   = (idx0 + 1) % resChorusSize;
                const float frac = readPos - std::floor (readPos);

                const float chorusedDup = cBuf[static_cast<size_t> (idx0)] * (1.0f - frac)
                                        + cBuf[static_cast<size_t> (idx1)] * frac;
                cWp = (cWp + 1) % resChorusSize;

                const float otherTap = (activeCh > 1) ? delayedTap[1 - (ch % 2)] : delayedTap[0];
                const float fbSignal = delayedTap[ch % 2] * 0.65f + otherTap * 0.35f;
                resDelayDamp[chIdx] = 0.68f * resDelayDamp[chIdx] + 0.32f * fbSignal;

                int& dWp = resDelayWritePos[chIdx];
                resDelayBuffers[chIdx][static_cast<size_t> (dWp)] =
                    std::tanh (chorusedDup + resDelayDamp[chIdx] * delayFb);
                dWp = (dWp + 1) % resDelaySize;

                const float subMix = subOct1Buffer.getSample (ch, s) * 0.55f + subOct2Buffer.getSample (ch, s) * 0.24f;
                const float resLayer = chorusedDup * 0.58f
                                     + delayedTap[ch % 2] * 0.44f
                                     + octUp * 0.24f
                                     + subMix * 0.22f;

                resWetBuffer.setSample (ch, s, resLayer);
            }
        }

        juce::dsp::AudioBlock<float> wetBlock (resWetBuffer.getArrayOfWritePointers(),
                                               static_cast<size_t> (totalNumOutputChannels),
                                               static_cast<size_t> (safeOctSamples));
        juce::dsp::ProcessContextReplacing<float> wetCtx (wetBlock);
        resHPF.process (wetCtx);
        resLowShelf.process (wetCtx);
        resHighShelf.process (wetCtx);

        const float mainKeep = 1.0f - resonate * 0.14f;
        const float wetGain  = resonate * 0.72f;
        for (int ch = 0; ch < totalNumOutputChannels && ch < resWetBuffer.getNumChannels(); ++ch)
        {
            auto* dst = buffer.getWritePointer (ch);
            const auto* wet = resWetBuffer.getReadPointer (ch);
            for (int s = 0; s < safeOctSamples; ++s)
                dst[s] = dst[s] * mainKeep + wet[s] * wetGain;
        }
    }

    // Stage 6b: OVERLORD (Massive Guitar Orchestra)
    if (overlord > 0.005f && safeOctSamples > 0 && numSamples <= ovlWetBuffer.getNumSamples())
    {
        const double lfoRates[4] = { 0.37, 0.61, 0.89, 1.23 };
        double lfoInc[4];
        for (int i = 0; i < 4; ++i)
            lfoInc[i] = (2.0 * juce::MathConstants<double>::pi * lfoRates[i]) / currentSampleRate;

        const int tapL1 = juce::jlimit (16, ovlDelaySize - 4, static_cast<int> (currentSampleRate * (0.052 + overlord * 0.018)));
        const int tapL2 = juce::jlimit (16, ovlDelaySize - 4, static_cast<int> (currentSampleRate * (0.118 + overlord * 0.036)));
        const int tapR1 = juce::jlimit (16, ovlDelaySize - 4, static_cast<int> (currentSampleRate * (0.079 + overlord * 0.024)));
        const int tapR2 = juce::jlimit (16, ovlDelaySize - 4, static_cast<int> (currentSampleRate * (0.156 + overlord * 0.044)));
        const float ovlFb = 0.22f + overlord * 0.26f;

        auto readInterp = [] (const std::vector<float>& buf, int bufSize, int wp, float delaySamples) -> float
        {
            float rPos = static_cast<float> (wp) - delaySamples;
            if (rPos < 0.0f)
                rPos += static_cast<float> (bufSize);
            const int i0 = static_cast<int> (rPos) % bufSize;
            const int i1 = (i0 + 1) % bufSize;
            const float f = rPos - std::floor (rPos);
            return buf[static_cast<size_t> (i0)] * (1.0f - f) + buf[static_cast<size_t> (i1)] * f;
        };

        for (int s = 0; s < safeOctSamples; ++s)
        {
            float lfo[4];
            for (int i = 0; i < 4; ++i)
            {
                lfo[i] = static_cast<float> (std::sin (ovlLfoPhases[static_cast<size_t> (i)]));
                ovlLfoPhases[static_cast<size_t> (i)] += lfoInc[i];
                if (ovlLfoPhases[static_cast<size_t> (i)] >= 2.0 * juce::MathConstants<double>::pi)
                    ovlLfoPhases[static_cast<size_t> (i)] -= 2.0 * juce::MathConstants<double>::pi;
            }

            float delaySum[2] = { 0.0f, 0.0f };
            const int activeCh = juce::jmin (2, totalNumOutputChannels);
            for (int ch = 0; ch < activeCh; ++ch)
            {
                const auto chIdx = static_cast<size_t> (ch);
                if (chIdx >= ovlDelayBuffers.size())
                    continue;

                const int t1 = (ch == 0) ? tapL1 : tapR1;
                const int t2 = (ch == 0) ? tapL2 : tapR2;
                int r1 = ovlDelayWritePos[chIdx] - t1;
                int r2 = ovlDelayWritePos[chIdx] - t2;
                if (r1 < 0) r1 += ovlDelaySize;
                if (r2 < 0) r2 += ovlDelaySize;

                delaySum[ch] = ovlDelayBuffers[chIdx][static_cast<size_t> (r1)] * 0.62f
                             + ovlDelayBuffers[chIdx][static_cast<size_t> (r2)] * 0.44f;
            }

            for (int ch = 0; ch < totalNumOutputChannels && ch < ovlWetBuffer.getNumChannels(); ++ch)
            {
                const auto chIdx = static_cast<size_t> (ch);
                if (chIdx >= ovlEnsBuffers.size() || chIdx >= ovlDelayBuffers.size())
                    continue;

                const float src   = buffer.getSample (ch, s);
                const float octUp = ovlOctUpDC[chIdx].process (std::abs (src)) * 0.95f;
                const float sub1  = subOct1Buffer.getSample (ch, s);
                const float sub2  = subOct2Buffer.getSample (ch, s);

                auto& eBuf = ovlEnsBuffers[chIdx];
                int& eWp   = ovlEnsWritePos[chIdx];
                eBuf[static_cast<size_t> (eWp)] = src * 0.9f + octUp * 0.58f;

                const float v1BaseMs = (ch % 2 == 0) ? 11.5f : 15.8f;
                const float v2BaseMs = (ch % 2 == 0) ? 23.4f : 31.2f;
                const float depthMs  = 2.1f + overlord * 2.4f;

                const float v1Delay = juce::jlimit (2.0f, static_cast<float> (ovlEnsSize - 4),
                    static_cast<float> (currentSampleRate) * (v1BaseMs + lfo[(ch % 2 == 0) ? 0 : 1] * depthMs) * 0.001f);
                const float v2Delay = juce::jlimit (2.0f, static_cast<float> (ovlEnsSize - 4),
                    static_cast<float> (currentSampleRate) * (v2BaseMs + lfo[(ch % 2 == 0) ? 2 : 3] * (depthMs * 1.25f)) * 0.001f);

                const float voice1 = readInterp (eBuf, ovlEnsSize, eWp, v1Delay);
                const float voice2 = readInterp (eBuf, ovlEnsSize, eWp, v2Delay);
                eWp = (eWp + 1) % ovlEnsSize;

                const float otherDelay = (activeCh > 1) ? delaySum[1 - (ch % 2)] : delaySum[0];
                const float crossFb    = delaySum[ch % 2] * 0.45f + otherDelay * 0.55f;
                ovlDelayDamp[chIdx]    = 0.58f * ovlDelayDamp[chIdx] + 0.42f * crossFb;

                const float ensembleChoir = (voice1 * 0.58f + voice2 * 0.52f) + octUp * 0.28f;

                int& dWp = ovlDelayWritePos[chIdx];
                ovlDelayBuffers[chIdx][static_cast<size_t> (dWp)] =
                    std::tanh (ensembleChoir + ovlDelayDamp[chIdx] * ovlFb);
                dWp = (dWp + 1) % ovlDelaySize;

                const float subFoundation  = sub1 * 0.44f + sub2 * 0.28f;
                const float orchestralWall = std::tanh ((ensembleChoir * 0.68f
                                                       + delaySum[ch % 2] * 0.58f
                                                       + otherDelay * 0.16f
                                                       + subFoundation * 0.48f) * (1.15f + overlord * 0.45f));

                ovlWetBuffer.setSample (ch, s, orchestralWall);
            }
        }

        juce::dsp::AudioBlock<float> ovlBlock (ovlWetBuffer.getArrayOfWritePointers(),
                                               static_cast<size_t> (totalNumOutputChannels),
                                               static_cast<size_t> (safeOctSamples));
        juce::dsp::ProcessContextReplacing<float> ovlCtx (ovlBlock);
        ovlHPF.process (ovlCtx);
        ovlLowShelf.process (ovlCtx);
        ovlMidScoop.process (ovlCtx);
        ovlHighShelf.process (ovlCtx);

        const float mainKeep = 1.0f - overlord * 0.10f;
        const float wetGain  = overlord * 0.92f;
        for (int ch = 0; ch < totalNumOutputChannels && ch < ovlWetBuffer.getNumChannels(); ++ch)
        {
            auto* dst = buffer.getWritePointer (ch);
            const auto* wet = ovlWetBuffer.getReadPointer (ch);
            for (int s = 0; s < safeOctSamples; ++s)
                dst[s] = dst[s] * mainKeep + wet[s] * wetGain;
        }
    }

    // Stage 7: Master Clipper (Amount, Softness, Warmth)
    if (clipper > 0.005f)
    {
        const float preDrive = 1.0f + clipper * 3.8f;
        const float ceiling  = 0.96f - clipper * 0.42f;
        const float makeup   = 1.0f + clipper * 0.40f;
        const float warmBias = clipWarmth * 0.24f;
        const float warmLpA  = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 7800.0f
                                                / static_cast<float> (currentSampleRate));

        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            const auto chIdx = static_cast<size_t> (ch);
            auto* data = buffer.getWritePointer (ch);

            for (int s = 0; s < numSamples; ++s)
            {
                float u = (data[s] * preDrive) / ceiling;
                if (clipWarmth > 0.005f)
                    u += warmBias;

                const float hard = juce::jlimit (-1.0f, 1.0f, u);
                const float soft = std::tanh (u);
                float shaped     = hard * (1.0f - clipSoftness) + soft * clipSoftness;

                if (clipWarmth > 0.005f && chIdx < clipWarmDC.size())
                {
                    shaped = clipWarmDC[chIdx].process (shaped);
                    clipWarmLP[chIdx] += warmLpA * (shaped - clipWarmLP[chIdx]);
                    shaped = shaped * (1.0f - clipWarmth * 0.35f) + clipWarmLP[chIdx] * (clipWarmth * 0.35f);
                }

                data[s] = juce::jlimit (-1.0f, 1.0f, shaped * ceiling * makeup);
            }
        }
    }

    // Stage 7b: Global Stereo -> Mono Collapse Toggle
    if (monoMode && totalNumOutputChannels >= 2)
    {
        for (int s = 0; s < numSamples; ++s)
        {
            float sum = 0.0f;
            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
                sum += buffer.getSample (ch, s);
            const float mono = sum * invCh;
            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
                buffer.setSample (ch, s, mono);
        }
    }

    // Stage 8: Output Gain -> Safety Ceiling -> Overall Master Volume -> Analyzer
    for (int s = 0; s < numSamples; ++s)
    {
        const float outGain   = smoothedOutputGain.getNextValue();
        const float masterVol = smoothedMasterVol.getNextValue();
        float monoSum = 0.0f;

        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            const float limited     = std::tanh (buffer.getSample (ch, s) * outGain);
            const float finalSample = limited * masterVol;
            buffer.setSample (ch, s, finalSample);
            monoSum += finalSample;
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