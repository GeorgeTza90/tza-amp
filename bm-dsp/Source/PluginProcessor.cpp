#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DSP/Global/GateStage.h"
#include "PreFxStage.h"
#include "AmpStage.h"
#include "PostFxStage.h"
#include "DSP/Global/OutputStage.h"

namespace
{
    using PID = juce::ParameterID;

    void addFloat (APVTS::ParameterLayout& l, const char* id, const char* name, float lo, float hi,
                   float def, const char* suffix = "", int decimals = 1)
    {
        l.add (std::make_unique<juce::AudioParameterFloat> (
            PID { id, 1 }, name, juce::NormalisableRange<float> (lo, hi), def,
            juce::AudioParameterFloatAttributes()
                .withLabel (suffix)
                .withStringFromValueFunction ([decimals] (float v, int) { return juce::String (v, decimals); })));
    }
    void addFreq (APVTS::ParameterLayout& l, const char* id, const char* name, float lo, float hi, float mid, float def)
    {
        juce::NormalisableRange<float> range (lo, hi);
        range.setSkewForCentre (mid);
        l.add (std::make_unique<juce::AudioParameterFloat> (
            PID { id, 1 }, name, range, def,
            juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction ([] (float v, int) { return juce::String ((int) std::lround (v)) + " Hz"; })));
    }
    void addBool (APVTS::ParameterLayout& l, const char* id, const char* name, bool def)
    {
        l.add (std::make_unique<juce::AudioParameterBool> (PID { id, 1 }, name, def));
    }
    void addChoice (APVTS::ParameterLayout& l, const char* id, const char* name, juce::StringArray items, int def)
    {
        l.add (std::make_unique<juce::AudioParameterChoice> (PID { id, 1 }, name, items, def));
    }
}

APVTS::ParameterLayout GuitarChainProcessor::createLayout()
{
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
    addBool  (l, "compOn", "Comp On", false);
    addFloat (l, "compThresh", "Comp Threshold", -60.0f, 0.0f, -20.0f, " dB");
    addFloat (l, "compRatio", "Comp Ratio", 1.0f, 20.0f, 4.0f, ":1");
    addFloat (l, "compAttack", "Comp Attack", 1.0f, 100.0f, 10.0f, " ms", 0);
    addFloat (l, "compRelease", "Comp Release", 10.0f, 1000.0f, 150.0f, " ms", 0);
    addFloat (l, "compMakeup", "Comp Makeup", 0.0f, 24.0f, 0.0f, " dB");
    addBool  (l, "odOn", "Drive On", false);
    addFloat (l, "odDrive", "Drive", 0.0f, 10.0f, 4.0f);
    addFloat (l, "odTone", "Drive Tone", 0.0f, 10.0f, 5.0f);
    addFloat (l, "odLevel", "Drive Level", -30.0f, 6.0f, -10.0f, " dB");
    addBool  (l, "peqOn", "EQ On", false);
    addFloat (l, "peqLow", "EQ Low", -12.0f, 12.0f, 0.0f, " dB");
    addFloat (l, "peqMid", "EQ Mid", -12.0f, 12.0f, 0.0f, " dB");
    addFloat (l, "peqMidFreq", "EQ Mid Freq", 300.0f, 3000.0f, 800.0f, " Hz", 0);
    addFloat (l, "peqHigh", "EQ High", -12.0f, 12.0f, 0.0f, " dB");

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
    addFloat (l, "micALevel", "Mic A Level", -24.0f, 6.0f, 0.0f, " dB");
    addFloat (l, "micAPan", "Mic A Pan", -1.0f, 1.0f, -0.6f, "", 2);
    addFloat (l, "micBPos", "Mic B Position", 0.0f, 10.0f, 5.0f);
    addFloat (l, "micBLevel", "Mic B Level", -24.0f, 6.0f, -3.0f, " dB");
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
    addBool  (l, "micAOn", "Mic A On", true);
    addBool  (l, "micBOn", "Mic B On", true);
    addFloat (l, "geq10", "EQ 6k", -12.0f, 12.0f, 0.0f, " dB");
    addFloat (l, "geq11", "EQ 12k", -12.0f, 12.0f, 0.0f, " dB");
    addFreq  (l, "geqHp", "EQ High-Pass", 20.0f, 500.0f, 100.0f, 20.0f);
    addFreq  (l, "geqLp", "EQ Low-Pass", 2000.0f, 20000.0f, 7000.0f, 20000.0f);
    addChoice (l, "delayDiv", "Delay Sync", { "Off", "1/4", "1/8.", "1/8", "1/8T" }, 0);
    addBool  (l, "shimmerOn", "Shimmer On", false);
    addFloat (l, "shimmerMix", "Shimmer Mix", 0.0f, 1.0f, 0.35f, "", 2);

    return l;
}

GuitarChainProcessor::GuitarChainProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::mono(),   true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    inputGainParam = apvts.getRawParameterValue ("inputGain");
    metroBpm       = apvts.getRawParameterValue ("metroBpm");
    dblOn          = apvts.getRawParameterValue ("dblOn");
    dblSpread      = apvts.getRawParameterValue ("dblSpread");

    auto add = [this] (std::unique_ptr<Stage> s, const char* enableId, bool mono)
    {
        slots.push_back ({ std::move (s), enableId ? apvts.getRawParameterValue (enableId) : nullptr, mono });
    };
    add (std::make_unique<GateStage> (apvts),   "enGate", true);
    add (std::make_unique<PreFxStage> (apvts),  nullptr,  true);
    add (std::make_unique<AmpStage> (apvts),    "ampOn",  true);
    auto cabStage = std::make_unique<CabStage> (apvts);
    cab = cabStage.get();
    add (std::move (cabStage),                  nullptr,  false);
    add (std::make_unique<PostFxStage> (apvts), nullptr,  false);
    add (std::make_unique<OutputStage> (apvts), nullptr,  false);
}

bool GuitarChainProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in  = l.getMainInputChannelSet();
    const auto out = l.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void GuitarChainProcessor::prepareToPlay (double sr, int bs)
{
    currentSampleRate = sr;
    juce::dsp::ProcessSpec monoSpec { sr, (juce::uint32) bs, 1 };
    juce::dsp::ProcessSpec stereoSpec { sr, (juce::uint32) bs, (juce::uint32) juce::jmax (1, getTotalNumOutputChannels()) };
    input.prepare (monoSpec);
    doubler.prepare (sr, bs);
    int latency = 0;
    for (auto& s : slots)
    {
        s.stage->prepare (s.mono ? monoSpec : stereoSpec);
        latency += s.stage->getLatencySamples();
    }
    setLatencySamples (latency);
    restoreIRs();
    metroCounter = 0.0; metroBeat = -1;
}

void GuitarChainProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0) return;

    // Το σήμα της κιθάρας είναι mono μέχρι το cab (κανάλι 0)
    juce::AudioBuffer<float> mono (buffer.getArrayOfWritePointers(), 1, n);

    input.setGainDb (inputGainParam->load());
    input.process (mono);
    {
        const float* d = mono.getReadPointer (0);
        float pk = 0.0f;
        for (int i = 0; i < n; ++i) pk = juce::jmax (pk, std::abs (d[i]));
        keepMax (inPeak, pk);
    }

    // Tempo για το synced delay: από το DAW, αλλιώς από τον μετρονόμο
    float bpm = metroBpm->load();
    if (wrapperType != wrapperType_Standalone)
        if (auto* head = getPlayHead())
            if (auto pos = head->getPosition())
                if (auto hostBpm = pos->getBpm())
                    bpm = (float) *hostBpm;
    static_cast<PostFxStage*> (slots[slots.size() - 2].stage.get())->setBpm (bpm);

    for (size_t i = 0; i < slots.size(); ++i)
    {
        // Doubler: μετά το cab, πριν τα post FX (προτελευταίο slot)
        if (i == slots.size() - 2)
            doubler.process (buffer, dblOn->load() > 0.5f, dblSpread->load());

        auto& s = slots[i];
        if (s.enable == nullptr || s.enable->load() > 0.5f)
            s.stage->process (s.mono ? mono : buffer);
    }

    if (tunerMuted.load()) buffer.clear();

    if (metroOn.load())
    {
        const double spb = currentSampleRate * 60.0 / (double) juce::jmax (1.0f, metroBpm->load());
        const float decay = std::exp (-1.0f / (0.02f * (float) currentSampleRate));
        for (int i = 0; i < n; ++i)
        {
            if (metroCounter <= 0.0)
            {
                metroCounter += spb; clickEnv = 1.0f; clickPhase = 0.0;
                metroBeat = (metroBeat + 1) % 4;
            }
            metroCounter -= 1.0;
            const double f = metroBeat == 0 ? 1500.0 : 1000.0;
            const float s = (float) std::sin (clickPhase) * clickEnv * 0.2f;
            clickPhase += 2.0 * juce::MathConstants<double>::pi * f / currentSampleRate;
            clickEnv *= decay;
            for (int c = 0; c < buffer.getNumChannels(); ++c) buffer.getWritePointer (c)[i] += s;
        }
    }
    else { metroCounter = 0.0; metroBeat = -1; clickEnv = 0.0f; }

    float pk = 0.0f;
    for (int c = 0; c < buffer.getNumChannels(); ++c)
        pk = juce::jmax (pk, buffer.getMagnitude (c, 0, n));
    keepMax (outPeak, pk);
}

// ---------------- IR ----------------
void GuitarChainProcessor::loadIR (int slot, const juce::File& f)
{
    cab->load (slot, f);
    apvts.state.setProperty (slot == 0 ? "irPathA" : "irPathB", f.getFullPathName(), nullptr);
}
void GuitarChainProcessor::clearIR (int slot)
{
    cab->clear (slot);
    apvts.state.setProperty (slot == 0 ? "irPathA" : "irPathB", "", nullptr);
}
juce::String GuitarChainProcessor::getIRName (int slot) const
{
    const juce::String p = apvts.state.getProperty (slot == 0 ? "irPathA" : "irPathB").toString();
    return p.isEmpty() ? juce::String (slot == 0 ? "Built-in 4x12 (dynamic)" : "Built-in 4x12 (ribbon)")
                       : juce::File (p).getFileName();
}
void GuitarChainProcessor::restoreIRs()
{
    for (int slot = 0; slot < 2; ++slot)
    {
        const juce::String p = apvts.state.getProperty (slot == 0 ? "irPathA" : "irPathB").toString();
        if (p.isNotEmpty() && juce::File (p).existsAsFile()) cab->load (slot, juce::File (p));
        else cab->clear (slot);
    }
}

// ---------------- Presets ----------------
juce::File GuitarChainProcessor::getPresetDir() const
{
    auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                 .getChildFile ("GuitarChain").getChildFile ("Presets");
    d.createDirectory();
    return d;
}
juce::StringArray GuitarChainProcessor::getPresetNames() const
{
    juce::StringArray names;
    for (auto& f : getPresetDir().findChildFiles (juce::File::findFiles, false, "*.gcpreset"))
        names.add (f.getFileNameWithoutExtension());
    names.sort (true);
    return names;
}
juce::String GuitarChainProcessor::getCurrentPresetName() const
{
    return apvts.state.getProperty ("presetName").toString();
}
bool GuitarChainProcessor::savePreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    apvts.state.setProperty ("presetName", clean, nullptr);
    if (auto xml = apvts.copyState().createXml())
        return xml->writeTo (getPresetDir().getChildFile (clean + ".gcpreset"));
    return false;
}
bool GuitarChainProcessor::loadPreset (const juce::String& name)
{
    const auto f = getPresetDir().getChildFile (name + ".gcpreset");
    if (auto xml = juce::parseXML (f))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            apvts.state.setProperty ("presetName", name, nullptr);
            restoreIRs();
            return true;
        }
    return false;
}
bool GuitarChainProcessor::deletePreset (const juce::String& name)
{
    const bool ok = getPresetDir().getChildFile (name + ".gcpreset").deleteFile();
    if (ok && getCurrentPresetName() == name) apvts.state.setProperty ("presetName", "", nullptr);
    return ok;
}

juce::AudioProcessorEditor* GuitarChainProcessor::createEditor() { return new GuitarChainEditor (*this); }

void GuitarChainProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}
void GuitarChainProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            restoreIRs();
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GuitarChainProcessor(); }