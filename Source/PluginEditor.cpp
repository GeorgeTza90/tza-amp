#include "PluginEditor.h"

namespace
{
    const char* kNames[]   = { "INPUT", "GATE", "PRE FX", "AMP", "CAB", "POST FX", "OUTPUT" };
    const char* kEnables[] = { "enInput", "enGate", "enPreFx", "enAmp", "enCab", "enPostFx", "enOutput" };
}

GuitarChainEditor::GuitarChainEditor (GuitarChainProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    buildPages();

    for (int i = 0; i < numPages; ++i)
    {
        tabs[(size_t) i].setButtonText (kNames[i]);
        tabs[(size_t) i].setClickingTogglesState (true);
        tabs[(size_t) i].setRadioGroupId (1);
        tabs[(size_t) i].onClick = [this, i] { showPage (i); };
        addAndMakeVisible (tabs[(size_t) i]);

        enables[(size_t) i].setButtonText ("on");
        addAndMakeVisible (enables[(size_t) i]);
        enableAttach.push_back (std::make_unique<APVTS::ButtonAttachment> (proc.apvts, kEnables[i], enables[(size_t) i]));

        addChildComponent (*pages[(size_t) i]);
    }

    refreshIR();
    setSize (1000, 800);
    tabs[0].setToggleState (true, juce::dontSendNotification);
    showPage (0);
    startTimerHz (20);
}

GuitarChainEditor::~GuitarChainEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void GuitarChainEditor::buildPages()
{
    auto& a = proc.apvts;
    for (auto& pg : pages) pg = std::make_unique<Page>();

    // 1. INPUT
    {
        auto& g = pages[0]->addGroup ("INPUT");
        g.addKnob (a, "inputGain", "Gain");
        g.addKnob (a, "tunerRef", "Tuner Ref");
        auto& t = pages[0]->addGroup ("TUNER");
        auto td = std::make_unique<TunerDisplay>();
        tunerView = td.get();
        t.add (std::move (td), 300);
    }
    // 2. GATE
    {
        auto& g = pages[1]->addGroup ("NOISE GATE");
        g.addKnob (a, "gateThresh", "Threshold");
        g.addKnob (a, "gateAttack", "Attack");
        g.addKnob (a, "gateRelease", "Release");
    }
    // 3. PRE FX
    {
        auto& w = pages[2]->addGroup ("WAH");
        w.addToggle (a, "wahOn", "On"); w.addKnob (a, "wahPos", "Position");
        auto& c = pages[2]->addGroup ("COMPRESSOR");
        c.addToggle (a, "compOn", "On"); c.addKnob (a, "compThresh", "Threshold"); c.addKnob (a, "compRatio", "Ratio");
        c.addKnob (a, "compAttack", "Attack"); c.addKnob (a, "compRelease", "Release"); c.addKnob (a, "compMakeup", "Makeup");
        auto& d = pages[2]->addGroup ("OVERDRIVE");
        d.addToggle (a, "odOn", "On"); d.addKnob (a, "odDrive", "Drive"); d.addKnob (a, "odTone", "Tone"); d.addKnob (a, "odLevel", "Level");
    }
    // 4. AMP
    {
        auto& g = pages[3]->addGroup ("PREAMP");
        g.addChoice (a, "ampChannel", "Channel"); g.addKnob (a, "ampGain", "Gain");
        auto& t = pages[3]->addGroup ("TONE STACK");
        t.addKnob (a, "ampBass", "Bass"); t.addKnob (a, "ampMid", "Mid"); t.addKnob (a, "ampTreble", "Treble");
        auto& p = pages[3]->addGroup ("POWER AMP");
        p.addKnob (a, "ampPresence", "Presence"); p.addKnob (a, "ampResonance", "Resonance"); p.addKnob (a, "ampMaster", "Master");
    }
    // 5. CAB
    {
        auto& g = pages[4]->addGroup ("IMPULSE RESPONSES (mix A + B)");
        auto sa = std::make_unique<IRSlotView> ("IR A"); irA = sa.get();
        auto sb = std::make_unique<IRSlotView> ("IR B"); irB = sb.get();
        irA->loadButton.onClick  = [this] { pickIR (0); };
        irA->clearButton.onClick = [this] { proc.clearIR (0); refreshIR(); };
        irB->loadButton.onClick  = [this] { pickIR (1); };
        irB->clearButton.onClick = [this] { proc.clearIR (1); refreshIR(); };
        g.add (std::move (sa), 220); g.addKnob (a, "cabLevelA", "A Level");
        g.add (std::move (sb), 220); g.addKnob (a, "cabLevelB", "B Level");
    }
    // 6. POST FX
    {
        auto& e = pages[5]->addGroup ("EQ");
        e.addToggle (a, "eqOn", "On"); e.addKnob (a, "eqLow", "Low"); e.addKnob (a, "eqMid", "Mid"); e.addKnob (a, "eqHigh", "High");
        auto& m = pages[5]->addGroup ("MODULATION");
        m.addToggle (a, "modOn", "On"); m.addChoice (a, "modType", "Type");
        m.addKnob (a, "modRate", "Rate"); m.addKnob (a, "modDepth", "Depth"); m.addKnob (a, "modMix", "Mix");
        auto& d = pages[5]->addGroup ("DELAY");
        d.addToggle (a, "delayOn", "On"); d.addKnob (a, "delayTime", "Time"); d.addKnob (a, "delayFeedback", "Feedback"); d.addKnob (a, "delayMix", "Mix");
        auto& r = pages[5]->addGroup ("REVERB");
        r.addToggle (a, "reverbOn", "On"); r.addKnob (a, "reverbSize", "Size"); r.addKnob (a, "reverbDamp", "Damping"); r.addKnob (a, "reverbMix", "Mix");
    }
    // 7. OUTPUT
    {
        auto& g = pages[6]->addGroup ("OUTPUT");
        g.addKnob (a, "outGain", "Gain"); g.addToggle (a, "outLimiter", "Limiter");
    }
}

void GuitarChainEditor::showPage (int i)
{
    currentPage = i;
    for (int k = 0; k < numPages; ++k) pages[(size_t) k]->setVisible (k == i);
}

void GuitarChainEditor::pickIR (int slot)
{
    chooser = std::make_unique<juce::FileChooser> ("Select an impulse response", juce::File(), "*.wav;*.aif;*.aiff;*.flac");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this, slot] (const juce::FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (f.existsAsFile()) { proc.loadIR (slot, f); refreshIR(); }
                          });
}

void GuitarChainEditor::refreshIR()
{
    if (irA) irA->setName (proc.getIRName (0));
    if (irB) irB->setName (proc.getIRName (1));
}

void GuitarChainEditor::paint (juce::Graphics& g)
{
    g.fillAll (Ui::bg);
    g.setColour (Ui::accent);
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("GUITARCHAIN", 20, 10, 300, 24, juce::Justification::centredLeft);
}

void GuitarChainEditor::resized()
{
    auto r = getLocalBounds().reduced (20);
    r.removeFromTop (30);
    auto strip = r.removeFromTop (66);
    const int w = strip.getWidth() / numPages;
    for (int i = 0; i < numPages; ++i)
    {
        auto cell = strip.removeFromLeft (w).reduced (3, 0);
        tabs[(size_t) i].setBounds (cell.removeFromTop (38));
        enables[(size_t) i].setBounds (cell.withTrimmedTop (4));
    }
    r.removeFromTop (14);
    for (auto& p : pages) p->setBounds (r);
}

void GuitarChainEditor::timerCallback()
{
    if (currentPage != 0 || tunerView == nullptr) return;

    const float f = proc.getInput().tuner.detect (proc.getCurrentSampleRate());
    if (f <= 0.0f) { tunerView->setReading ({}, 0, false); return; }

    const float ref   = proc.apvts.getRawParameterValue ("tunerRef")->load();
    const double midi = 69.0 + 12.0 * std::log2 (f / ref);
    const int note    = (int) std::lround (midi);
    const int cents   = (int) std::lround ((midi - note) * 100.0);

    static const char* names[] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
    tunerView->setReading (juce::String (names[((note % 12) + 12) % 12]) + juce::String (note / 12 - 1), cents, true);
}
