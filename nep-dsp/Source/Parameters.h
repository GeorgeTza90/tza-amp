#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Stage.h"
#include <cmath>
#include "DSP/Cab/CabIRs.h"

// Όλα τα parameters του plugin (knobs, διακόπτες, λίστες) και τα όριά τους
namespace ParamHelpers
{
    using PID = juce::ParameterID;

    inline void addFloat (APVTS::ParameterLayout& l, const char* id, const char* name, float lo, float hi,
                   float def, const char* suffix = "", int decimals = 1)
    {
        l.add (std::make_unique<juce::AudioParameterFloat> (
            PID { id, 1 }, name, juce::NormalisableRange<float> (lo, hi), def,
            juce::AudioParameterFloatAttributes()
                .withLabel (suffix)
                .withStringFromValueFunction ([decimals] (float v, int) { return juce::String (v, decimals); })));
    }
    inline void addFreq (APVTS::ParameterLayout& l, const char* id, const char* name, float lo, float hi, float mid, float def)
    {
        juce::NormalisableRange<float> range (lo, hi);
        range.setSkewForCentre (mid);
        l.add (std::make_unique<juce::AudioParameterFloat> (
            PID { id, 1 }, name, range, def,
            juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction ([] (float v, int) { return juce::String ((int) std::lround (v)) + " Hz"; })));
    }
    inline void addBool (APVTS::ParameterLayout& l, const char* id, const char* name, bool def)
    {
        l.add (std::make_unique<juce::AudioParameterBool> (PID { id, 1 }, name, def));
    }
    inline void addChoice (APVTS::ParameterLayout& l, const char* id, const char* name, juce::StringArray items, int def)
    {
        l.add (std::make_unique<juce::AudioParameterChoice> (PID { id, 1 }, name, items, def));
    }
}

inline APVTS::ParameterLayout createParameterLayout()
{
    using namespace ParamHelpers;
    APVTS::ParameterLayout l;

    // Input / Gate / Output (πάνω μπάρα)
    addFloat (l, "inputGain", "Input Gain", -24.0f, 24.0f, 0.0f, " dB");
    addFloat (l, "tunerRef", "Tuner Ref", 430.0f, 450.0f, 440.0f, " Hz");
    addBool  (l, "enGate", "Gate On", true);
    addFloat (l, "gateThresh", "Gate Threshold", -80.0f, 0.0f, -60.0f, " dB");
    addFloat (l, "gateAttack", "Gate Attack", 0.1f, 50.0f, 1.0f, " ms");
    addFloat (l, "gateRelease", "Gate Release", 5.0f, 500.0f, 100.0f, " ms", 0);
    addFloat (l, "outGain", "Output Gain", -24.0f, 12.0f, 0.0f, " dB");
    addBool  (l, "outLimiter", "Limiter", true);

    // PRE FX: octaver, compressor, overdrive, EQ
    addBool  (l, "octOn", "Octaver On", false);
    addFloat (l, "octDry", "Octaver Dry", 0.0f, 1.0f, 1.0f, "", 2);
    addFloat (l, "octDown", "Octaver Down", 0.0f, 1.0f, 0.5f, "", 2);
    addFloat (l, "octUp", "Octaver Up", 0.0f, 1.0f, 0.0f, "", 2);

    addFloat (l, "octFifthDown", "Octaver Fifth Down", 0.0f, 1.0f, 0.0f, "", 2);
    addFloat (l, "octFifthUp", "Octaver Fifth Up", 0.0f, 1.0f, 0.0f, "", 2);

    // Compressor 3 μπαντών (compThresh / compMakeup = η mid μπάντα)
    addBool  (l, "compOn", "Comp On", false);
    addFloat (l, "compLowThresh", "Comp Low Threshold", -60.0f, 0.0f, -20.0f, " dB");
    addFloat (l, "compThresh", "Comp Mid Threshold", -60.0f, 0.0f, -20.0f, " dB");
    addFloat (l, "compHighThresh", "Comp High Threshold", -60.0f, 0.0f, -20.0f, " dB");
    addFloat (l, "compLowMakeup", "Comp Low Makeup", 0.0f, 24.0f, 0.0f, " dB");
    addFloat (l, "compMakeup", "Comp Mid Makeup", 0.0f, 24.0f, 0.0f, " dB");
    addFloat (l, "compHighMakeup", "Comp High Makeup", 0.0f, 24.0f, 0.0f, " dB");
    addFloat (l, "compRatio", "Comp Ratio", 1.0f, 20.0f, 4.0f, ":1");
    addFloat (l, "compAttack", "Comp Attack", 1.0f, 100.0f, 10.0f, " ms", 0);
    addFloat (l, "compRelease", "Comp Release", 10.0f, 1000.0f, 150.0f, " ms", 0);

    addBool  (l, "odOn", "Drive On", false);
    addFloat (l, "odDrive", "Drive", 0.0f, 10.0f, 4.0f);
    addFloat (l, "odTone", "Drive Tone", 0.0f, 10.0f, 5.0f);
    addFloat (l, "odLevel", "Drive Level", -30.0f, 6.0f, -10.0f, " dB");

    // Pre EQ (τύπου ParaEQ MKII Deluxe)
    addBool  (l, "peqOn", "EQ On", false);
    // Low band
    addFreq  (l, "peqLowFreq", "EQ Low Freq", 35.0f, 500.0f, 130.0f, 120.0f);
    addFloat (l, "peqLow", "EQ Low", -15.0f, 15.0f, 0.0f, " dB");
    addFloat (l, "peqLowQ", "EQ Low Q", 1.0f, 4.0f, 1.0f, "", 2);
    // Mid band
    addFreq  (l, "peqMidFreq", "EQ Mid Freq", 250.0f, 5000.0f, 1100.0f, 800.0f);
    addFloat (l, "peqMid", "EQ Mid", -15.0f, 15.0f, 0.0f, " dB");
    addFloat (l, "peqMidQ", "EQ Mid Q", 1.0f, 4.0f, 1.0f, "", 2);
    // High band
    addFreq  (l, "peqHighFreq", "EQ High Freq", 1000.0f, 20000.0f, 4500.0f, 3000.0f);
    addFloat (l, "peqHigh", "EQ High", -15.0f, 15.0f, 0.0f, " dB");
    addFloat (l, "peqHighQ", "EQ High Q", 1.0f, 4.0f, 1.0f, "", 2);
    // Φίλτρα και shelves
    addFreq  (l, "peqHp", "EQ Pre High-Pass", 10.0f, 330.0f, 60.0f, 10.0f);
    addFloat (l, "peqLowShelf", "EQ Low Shelf", -15.0f, 15.0f, 0.0f, " dB");
    addFloat (l, "peqHighShelf", "EQ High Shelf", -15.0f, 15.0f, 0.0f, " dB");
    addFreq  (l, "peqLp", "EQ Pre Low-Pass", 1500.0f, 22000.0f, 6000.0f, 22000.0f);
    // Boost (δικό του footswitch)
    addBool  (l, "peqBoostOn", "EQ Boost On", false);
    addFloat (l, "peqBoost", "EQ Boost", 0.0f, 30.0f, 0.0f, " dB");

    // AMP (5150-style)
    addChoice (l, "ampChannel", "Channel",
           { "Clean", "Crunch", "Lead" }, 2);
    addFloat (l, "ampPreGain", "Pre Gain", 0.0f, 10.0f, 5.0f);
    addFloat (l, "ampTight", "Tight", 0.0f, 10.0f, 5.0f);
    addFloat (l, "ampLow", "Low", 0.0f, 10.0f, 5.0f);
    addFloat (l, "ampMid", "Mid", 0.0f, 10.0f, 5.0f);
    addFloat (l, "ampHigh", "High", 0.0f, 10.0f, 5.0f);
    addFloat (l, "ampPostGain", "Post Gain", 0.0f, 10.0f, 5.0f);
    addFloat (l, "ampResonance", "Resonance", 0.0f, 10.0f, 5.0f);
    addFloat (l, "ampPresence", "Presence", 0.0f, 10.0f, 5.0f);
    addFloat (l, "ampMaster", "Master", 0.0f, 10.0f, 5.0f);

    // CAB 4x12: δύο μικρόφωνα με pan L/R
    addFloat (l, "micAPos", "Mic A Position", 0.0f, 10.0f, 3.0f);
    addFloat (l, "micALevel", "Mic A Level", -24.0f, 6.0f, -1.5f, " dB");
    addFloat (l, "micAPan", "Mic A Pan", -1.0f, 1.0f, -0.6f, "", 2);
    addFloat (l, "micBPos", "Mic B Position", 0.0f, 10.0f, 5.0f);
    addFloat (l, "micBLevel", "Mic B Level", -24.0f, 6.0f, -1.5f, " dB");
    addFloat (l, "micBPan", "Mic B Pan", -1.0f, 1.0f, 0.6f, "", 2);

    // POST FX: graphic EQ, modulation, delay, reverb
    addBool (l, "geqOn", "Graphic EQ On", false);
    for (int i = 0; i < 10; ++i)
        addFloat (l, ("geq" + juce::String (i)).toRawUTF8(), ("EQ Band " + juce::String (i + 1)).toRawUTF8(), -12.0f, 12.0f, 0.0f, " dB");
    addBool (l, "modOn", "Mod On", false);
    addChoice (l, "modType", "Mod Type", { "Chorus", "Phaser", "Flanger" }, 0);
    addFloat (l, "modRate", "Mod Rate", 0.05f, 8.0f, 0.8f, " Hz", 2);
    addFloat (l, "modDepth", "Mod Depth", 0.0f, 1.0f, 0.5f, "", 2);
    addFloat (l, "modMix", "Mod Mix", 0.0f, 1.0f, 0.4f, "", 2);
    addBool (l, "delayOn", "Delay On", false);
    addFloat (l, "delayTime", "Delay Time", 20.0f, 1500.0f, 380.0f, " ms", 0);
    addFloat (l, "delayFeedback", "Delay Feedback", 0.0f, 0.95f, 0.35f, "", 2);
    addFloat (l, "delayMix", "Delay Mix", 0.0f, 1.0f, 0.3f, "", 2);
    addBool (l, "reverbOn", "Reverb On", false);
    addFloat (l, "reverbSize", "Reverb Size", 0.0f, 1.0f, 0.5f, "", 2);
    addFloat (l, "reverbDamp", "Reverb Damping", 0.0f, 1.0f, 0.5f, "", 2);
    addFloat (l, "reverbMix", "Reverb Mix", 0.0f, 1.0f, 0.25f, "", 2);

    addFloat (l, "metroBpm", "Metronome BPM", 40.0f, 240.0f, 120.0f, " BPM", 0);
    addChoice (l, "reverbType", "Reverb Type", { "Room", "Plate", "Hall" }, 1);
    addBool  (l, "delayPingPong", "Delay Ping-Pong", false);
    addFloat (l, "geqLevel", "EQ Level", -12.0f, 12.0f, 0.0f, " dB");

    addBool  (l, "dblOn", "Doubler On", false);
    addFloat (l, "dblSpread", "Doubler Spread", 0.0f, 1.0f, 0.7f, "", 2);

    addBool  (l, "ampOn", "Amp On", true);
    juce::StringArray mics { "Off" };
    for (auto* name : cabirs::names) mics.add (name);
    addChoice (l, "micAType", "Mic A Type", mics, 8);   // SM57 A
    addChoice (l, "micBType", "Mic B Type", mics, 5);   // Ribbon 121
    addFloat (l, "geq10", "EQ 6k", -12.0f, 12.0f, 0.0f, " dB");
    addFloat (l, "geq11", "EQ 12k", -12.0f, 12.0f, 0.0f, " dB");
    addFreq  (l, "geqHp", "EQ High-Pass", 20.0f, 500.0f, 100.0f, 20.0f);
    addFreq  (l, "geqLp", "EQ Low-Pass", 2000.0f, 20000.0f, 7000.0f, 20000.0f);
    // Η σειρά εδώ πρέπει να ταιριάζει με τον πίνακα beats στο PostFxStage.h
    const juce::StringArray divs { "Off",
                                   "1/1", "1/1.", "1/1T",
                                   "1/2", "1/2.", "1/2T",
                                   "1/4", "1/4.", "1/4T",
                                   "1/8", "1/8.", "1/8T" };
    addChoice (l, "delayDiv", "Delay Sync L", divs, 0);
    addChoice (l, "delayDivR", "Delay Sync R", divs, 0);
    addBool  (l, "shimmerOn", "Shimmer On", false);
    addFloat (l, "shimmerMix", "Shimmer Mix", 0.0f, 1.0f, 0.35f, "", 2);

    // Tone (high cut) στα Post FX: 1 = τελείως ανοιχτό
    addFloat (l, "modTone", "Mod Tone", 0.0f, 1.0f, 1.0f, "", 2);
    addFloat (l, "delayTone", "Delay Tone", 0.0f, 1.0f, 1.0f, "", 2);
    addFloat (l, "reverbTone", "Reverb Tone", 0.0f, 1.0f, 1.0f, "", 2);

    return l;
}