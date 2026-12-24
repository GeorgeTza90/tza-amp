#include "PluginEditor.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#include <BinaryData.h>

static juce::Image backgroundImage =
    juce::ImageCache::getFromMemory (
        BinaryData::background_png,
        BinaryData::background_pngSize
    );

static juce::Image graphicEqImage =
    juce::ImageCache::getFromMemory (
        BinaryData::grapheq_png,
        BinaryData::grapheq_pngSize
    );

static juce::Image modulationImage =
    juce::ImageCache::getFromMemory (
        BinaryData::modulation_png,
        BinaryData::modulation_pngSize
    );

static juce::Image delayImage =
    juce::ImageCache::getFromMemory (
        BinaryData::delay_png,
        BinaryData::delay_pngSize
    );

static juce::Image reverbImage =
    juce::ImageCache::getFromMemory (
        BinaryData::reverb_png,
        BinaryData::reverb_pngSize
    );

GuitarChainEditor::GuitarChainEditor (GuitarChainProcessor& p)
    : AudioProcessorEditor (&p), proc (p), tunerOverlay (p.apvts)
{
    setLookAndFeel (&lnf);
    buildPages();

    // ---- tabs ----
    const TabButton::Kind kinds[] { TabButton::Pedal, TabButton::Amp, TabButton::Cab, TabButton::Eq };
    for (int i = 0; i < numPages; ++i)
    {
        tabs.push_back (std::make_unique<TabButton> (kinds[i]));
        tabs.back()->onClick = [this, i] { showPage (i); };
        addAndMakeVisible (*tabs.back());
        addChildComponent (*pages[(size_t) i]);
    }

    // ---- top strip ----
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    inKnob   = std::make_unique<Knob> (proc.apvts, "inputGain", "Input");
    gateKnob = std::make_unique<Knob> (proc.apvts, "gateThresh", "Gate", "enGate");
    outKnob  = std::make_unique<Knob> (proc.apvts, "outGain", "Output");
    addAndMakeVisible (*inKnob); addAndMakeVisible (*gateKnob); addAndMakeVisible (*outKnob);
    dblKnob  = std::make_unique<Knob> (proc.apvts, "dblSpread", "Doubler", "dblOn");
    addAndMakeVisible (*dblKnob);

    for (auto* b : { &prevBtn, &nextBtn, &deleteBtn, &saveBtn, &saveAsBtn }) addAndMakeVisible (*b);
    addAndMakeVisible (presetBox);
    presetBox.setTextWhenNothingSelected ("Init");
    presetBox.onChange = [this]
    {
        if (presetBox.getSelectedId() > 0)
        {
            proc.loadPreset (presetBox.getText());
            refreshIR();
        }
    };
    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (1); };
    saveBtn.onClick = [this] { saveCurrent(); };
    saveAsBtn.onClick = [this] { saveAs(); };
    deleteBtn.onClick = [this] { deleteCurrent(); };
    refreshPresets();

    // ---- footer ----
    for (auto* b : { &tunerBtn, &metroBtn, &settingsBtn }) addAndMakeVisible (*b);
    tunerBtn.setClickingTogglesState (true);
    tunerBtn.onClick = [this] { setTunerOpen (tunerBtn.getToggleState()); };
    metroBtn.setClickingTogglesState (true);
    metroBtn.onClick = [this]
    {
        proc.setMetronome (metroBtn.getToggleState());
        metroBtn.setButtonText (metroBtn.getToggleState() ? "METRONOME  ||" : "METRONOME  >");
    };
    metroBtn.setButtonText ("METRONOME  >");
    settingsBtn.onClick = [this] { showSettings(); };

    bpmSlider.setSliderStyle (juce::Slider::LinearBar);
    bpmSlider.setTextValueSuffix (" BPM");
    bpmSlider.setColour (juce::Slider::trackColourId, juce::Colour (0xff2a2836));
    bpmSlider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    bpmSlider.setTooltip ("Drag to change tempo");
    addAndMakeVisible (bpmSlider);
    bpmAttach = std::make_unique<APVTS::SliderAttachment> (proc.apvts, "metroBpm", bpmSlider);

    brand.setText ("TZA-AMP", juce::dontSendNotification);
    brand.setFont (Ui::font (12.0f, true));
    brand.setColour (juce::Label::textColourId, Ui::dim);
    brand.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (brand);

    addChildComponent (tunerOverlay);
    tunerOverlay.mute.onClick = [this] { proc.setTunerMute (tunerOverlay.mute.getToggleState()); };

    refreshIR();
    setSize (1100, 820);
    tabs[(size_t) currentPage]->setToggleState (true, juce::dontSendNotification);
    showPage (currentPage);
    startTimerHz (30);
}

GuitarChainEditor::~GuitarChainEditor()
{
    stopTimer();
    proc.setTunerMute (false);
    setLookAndFeel (nullptr);
}

void GuitarChainEditor::buildPages()
{
    auto& a = proc.apvts;
    for (auto& pg : pages) pg = std::make_unique<Page>();

    // ---- PRE FX: pedalboard ----
    {
        auto board = std::make_unique<PedalBoard>();

        board->add (std::make_unique<StompBox> (
            a, "OCTAVER", juce::Colour (0xff3f6d3a), "octOn",
            std::vector<StompBox::K> {
                { "octDry", "Dry" },
                { "octDown", "Oct -1" },
                { "octUp", "Oct +1" }
            },
            juce::ImageCache::getFromMemory (
                BinaryData::octaver_png, BinaryData::octaver_pngSize
            )
        ));

        board->add (std::make_unique<StompBox> (
            a, "COMPRESSOR", juce::Colour (0xff3a5f8a), "compOn",
            std::vector<StompBox::K> {
                { "compThresh", "Thresh" },
                { "compRatio", "Ratio" },
                { "compAttack", "Attack" },
                { "compRelease", "Release" },
                { "compMakeup", "Makeup" }
            },
            juce::ImageCache::getFromMemory (
                BinaryData::compressor_png, BinaryData::compressor_pngSize
            )
        ));

        board->add (std::make_unique<StompBox> (
            a, "OVERDRIVE", juce::Colour (0xff3c8a4a), "odOn",
            std::vector<StompBox::K> {
                { "odDrive", "Drive" },
                { "odTone", "Tone" },
                { "odLevel", "Level" }
            },
            juce::ImageCache::getFromMemory (
                BinaryData::overdrive_png, BinaryData::overdrive_pngSize
            )
        ));

        board->add (std::make_unique<StompBox> (
            a, "EQ", juce::Colour (0xff6a4a8a), "peqOn",
            std::vector<StompBox::K> {
                { "peqLow", "Low" },
                { "peqMid", "Mid" },
                { "peqMidFreq", "Freq" },
                { "peqHigh", "High" }
            },
            juce::ImageCache::getFromMemory (
                BinaryData::eq_png, BinaryData::eq_pngSize
            )
        ));

        pages[0]->setHeader (std::move (board), 430);
    }

    // ---- AMP ----
    pages[1]->setHeader (std::make_unique<AmpFace> (a), 480);

    // ---- CAB ----
    {
        pages[2]->setHeader (std::make_unique<CabFace>(), 240);

        auto& ga = pages[2]->addGroup ("MIC A  -  DYNAMIC");
        ga.addToggle (a, "micAOn", "On");
        ga.addKnob (a, "micAPos", "Position");
        ga.addKnob (a, "micALevel", "Level");
        ga.addKnob (a, "micAPan", "Pan");

        auto sa = std::make_unique<IRSlotView> ("CUSTOM IR");
        irA = sa.get();
        ga.add (std::move (sa), 190);

        auto& gb = pages[2]->addGroup ("MIC B  -  RIBBON");
        gb.addToggle (a, "micBOn", "On");
        gb.addKnob (a, "micBPos", "Position");
        gb.addKnob (a, "micBLevel", "Level");
        gb.addKnob (a, "micBPan", "Pan");

        auto sb = std::make_unique<IRSlotView> ("CUSTOM IR");
        irB = sb.get();
        gb.add (std::move (sb), 190);

        pages[2]->setCabLayout (true);

        irA->loadButton.onClick  = [this] { pickIR (0); };
        irA->clearButton.onClick = [this] { proc.clearIR (0); refreshIR(); };
        irB->loadButton.onClick  = [this] { pickIR (1); };
        irB->clearButton.onClick = [this] { proc.clearIR (1); refreshIR(); };
    }

    // ---- POST FX ----
    {
        // Four full-width horizontal strips.
        pages[3]->setPostFxLayout (true);

        // GRAPHIC EQ
        auto& e = pages[3]->addGroup ("GRAPHIC EQ");
        e.setPostFxHeight (120);
        e.setBackgroundImage (graphicEqImage);
        e.setPostFxOnOffOffsetY (-12);
        e.setPostFxSwitchOffsetY (-18);

        e.addToggle (a, "geqOn", "On", 64, juce::Colours::white, true);

        const std::pair<const char*, const char*> bands[] {
            { "geqHp", "HP" }, { "geq1", "63" }, { "geq2", "125" }, { "geq3", "250" },
            { "geq4", "500" }, { "geq5", "1k" }, { "geq6", "2k" }, { "geq7", "4k" },
            { "geq10", "6k" }, { "geq8", "8k" }, { "geq11", "12k" }, { "geqLp", "LP" }
        };

        for (auto& band : bands)
            e.addKnob (a, band.first, band.second, 56);

        // MODULATION
        auto& m = pages[3]->addGroup ("MODULATION");
        m.setPostFxHeight (115);
        m.setBackgroundImage (modulationImage);
        m.setPostFxOnOffOffsetY (-18);
        m.setPostFxSwitchOffsetY (-30);

        m.addToggle (a, "modOn", "On", 64, juce::Colours::black, true);
        m.addChoice (a, "modType", "Type", juce::Colours::white);
        m.addKnob (a, "modRate", "Rate", 94, juce::Colours::white, juce::Colours::black);
        m.addKnob (a, "modDepth", "Depth", 94, juce::Colours::white, juce::Colours::black);
        m.addKnob (a, "modMix", "Mix", 94, juce::Colours::white, juce::Colours::black);

        // DELAY
        auto& d = pages[3]->addGroup ("DELAY");
        d.setPostFxHeight (110);
        d.setBackgroundImage (delayImage);
        d.setPostFxOnOffOffsetY (-8);
        d.setPostFxSwitchOffsetY (-18);

        d.addToggle (a, "delayOn", "On", 64, juce::Colours::black, true);
        d.addChoice (a, "delayDiv", "Sync", juce::Colours::white);
        d.addKnob (a, "delayTime", "Time", 94, juce::Colours::white, juce::Colours::black);
        d.addKnob (a, "delayFeedback", "Feedback", 94, juce::Colours::white, juce::Colours::black);
        d.addKnob (a, "delayMix", "Mix", 94, juce::Colours::white, juce::Colours::black);
        d.addToggle (a, "delayPingPong", "Ping Pong", 64, juce::Colours::black, true);

        // REVERB
        auto& r = pages[3]->addGroup ("REVERB");
        r.setPostFxHeight (150);
        r.setBackgroundImage (reverbImage);
        r.setPostFxOnOffOffsetY (-8);
        r.setPostFxSwitchOffsetY (-18);

        r.addToggle (a, "reverbOn", "On", 64, juce::Colours::black, true);
        r.addChoice (a, "reverbType", "Type", juce::Colours::white);
        r.addKnob (a, "reverbSize", "Size", 94, juce::Colours::white, juce::Colours::black);
        r.addKnob (a, "reverbDamp", "Damping", 94, juce::Colours::white, juce::Colours::black);
        r.addKnob (a, "reverbMix", "Mix", 94, juce::Colours::white, juce::Colours::black);
        r.addToggle (a, "shimmerOn", "On", 64, juce::Colours::black, true);
        r.addKnob (a, "shimmerMix", "Shimmer", 94, juce::Colours::white, juce::Colours::black);
    }
}

void GuitarChainEditor::showPage (int i)
{
    currentPage = i;
    for (int k = 0; k < numPages; ++k) pages[(size_t) k]->setVisible (k == i);
}

// ---------------- IR ----------------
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

// ---------------- Presets ----------------
void GuitarChainEditor::refreshPresets()
{
    const auto names = proc.getPresetNames();
    const auto cur = proc.getCurrentPresetName();
    presetBox.clear (juce::dontSendNotification);
    for (int i = 0; i < names.size(); ++i) presetBox.addItem (names[i], i + 1);
    const int idx = names.indexOf (cur);
    if (idx >= 0) presetBox.setSelectedId (idx + 1, juce::dontSendNotification);
    else { presetBox.setSelectedId (0, juce::dontSendNotification); presetBox.setText (cur.isEmpty() ? "Init" : cur, juce::dontSendNotification); }
}

void GuitarChainEditor::stepPreset (int dir)
{
    const auto names = proc.getPresetNames();
    if (names.isEmpty()) return;
    int idx = names.indexOf (proc.getCurrentPresetName());
    idx = idx < 0 ? (dir > 0 ? 0 : names.size() - 1) : (idx + dir + names.size()) % names.size();
    proc.loadPreset (names[idx]);
    refreshPresets(); refreshIR();
}

void GuitarChainEditor::saveCurrent()
{
    const auto cur = proc.getCurrentPresetName();
    if (cur.isEmpty()) { saveAs(); return; }
    proc.savePreset (cur);
    refreshPresets();
}

void GuitarChainEditor::saveAs()
{
    juce::Component::SafePointer<GuitarChainEditor> safe (this);
    auto* w = new juce::AlertWindow ("Save preset", "Preset name:", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", proc.getCurrentPresetName());
    w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (r == 1 && safe != nullptr)
        {
            const auto name = w->getTextEditorContents ("name");
            if (safe->proc.savePreset (name)) safe->refreshPresets();
        }
    }), true);
}

void GuitarChainEditor::deleteCurrent()
{
    const auto cur = proc.getCurrentPresetName();
    if (cur.isEmpty() || ! proc.getPresetNames().contains (cur)) return;
    juce::Component::SafePointer<GuitarChainEditor> safe (this);
    auto* w = new juce::AlertWindow ("Delete preset", "Delete \"" + cur + "\"?", juce::MessageBoxIconType::WarningIcon, this);
    w->addButton ("Delete", 1);
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, cur] (int r)
    {
        if (r == 1 && safe != nullptr) { safe->proc.deletePreset (cur); safe->refreshPresets(); }
    }), true);
}

// ---------------- Footer ----------------
void GuitarChainEditor::showSettings()
{
    if (auto* holder = juce::StandalonePluginHolder::getInstance())
    {
        holder->showAudioSettingsDialog();
        return;
    }
    juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Audio settings",
                                            "Σε VST3 οι ρυθμίσεις ήχου (κάρτα, ASIO, buffer) γίνονται από το DAW.",
                                            "OK", this);
}

void GuitarChainEditor::setTunerOpen (bool open)
{
    tunerOverlay.setVisible (open);
    if (open) tunerOverlay.toFront (false);
    proc.setTunerMute (open && tunerOverlay.mute.getToggleState());
}

// ---------------- Paint / layout ----------------
void GuitarChainEditor::paint (juce::Graphics& g)
{
    // Background image - 1100 x 820
    if (backgroundImage.isValid())
    {
        g.drawImage (backgroundImage,
                     getLocalBounds().toFloat(),
                     juce::RectanglePlacement::stretchToFit);
    }
    else
    {
        g.fillAll (juce::Colour (0xff09080e));
    }

    // Bottom control bar
    g.setColour (juce::Colour (0xff050507));
    g.fillRect (getLocalBounds().removeFromBottom (44));

    // Separator line
    g.setColour (juce::Colour (0xff23212b));
    g.drawHorizontalLine (getHeight() - 44, 0.0f, (float) getWidth());

    // Control separators
    g.setColour (juce::Colour (0xff2a2836));
    g.fillRect (276, 96, 1, 112);
    g.fillRect (getWidth() - 277, 96, 1, 112);
}

void GuitarChainEditor::resized()
{
    auto r = getLocalBounds();
    const int W = getWidth();

    // footer
    auto footer = r.removeFromBottom (44);
    {
        auto f = footer.reduced (16, 8);
        tunerBtn.setBounds (f.removeFromLeft (80)); f.removeFromLeft (14);
        bpmSlider.setBounds (f.removeFromLeft (110).reduced (0, 2)); f.removeFromLeft (14);
        metroBtn.setBounds (f.removeFromLeft (140)); f.removeFromLeft (14);
        settingsBtn.setBounds (f.removeFromLeft (100));
        brand.setBounds (f.removeFromRight (140));
    }

    // tabs
    auto top = r.removeFromTop (84).reduced (0, 10);
    {
        const int tw = 76, gap = 14, total = numPages * tw + (numPages - 1) * gap;
        int x = (W - total) / 2;
        for (auto& t : tabs) { t->setBounds (x, top.getY(), tw, top.getHeight()); x += tw + gap; }
    }

    // top strip
    auto strip = r.removeFromTop (130);
    inMeter.setBounds (16, strip.getY() + 6, 14, 118);
    outMeter.setBounds (W - 30, strip.getY() + 6, 14, 118);
    inKnob->setBounds (46, strip.getY(), 100, 126);
    gateKnob->setBounds (154, strip.getY(), 112, 126);
    dblKnob->setBounds (W - 266, strip.getY(), 112, 126);
    outKnob->setBounds (W - 146, strip.getY(), 100, 126);
    {
        auto c = juce::Rectangle<int> (290, strip.getY(), W - 580, 126);
        auto row1 = c.removeFromTop (30);
        prevBtn.setBounds (row1.getCentreX() - 60, row1.getY(), 40, 28);
        nextBtn.setBounds (row1.getCentreX() + 20, row1.getY(), 40, 28);
        c.removeFromTop (8);
        presetBox.setBounds (c.removeFromTop (38));
        c.removeFromTop (10);
        auto row3 = c.removeFromTop (28);
        const int bw = 90, gap = 12, tot = bw * 3 + gap * 2;
        int x = row3.getCentreX() - tot / 2;
        deleteBtn.setBounds (x, row3.getY(), bw, 28); x += bw + gap;
        saveBtn.setBounds (x, row3.getY(), bw, 28);   x += bw + gap;
        saveAsBtn.setBounds (x, row3.getY(), bw, 28);
    }

    // pages
    r.removeFromTop (6);
    const auto area = r.reduced (20, 6);
    for (auto& p : pages) p->setBounds (area);
    tunerOverlay.setBounds (area);
}

void GuitarChainEditor::timerCallback()
{
    inMeter.push (proc.takeInPeak());
    outMeter.push (proc.takeOutPeak());

    if (! tunerOverlay.isVisible() || (++tick % 3) != 0) return;

    const float f = proc.getInput().tuner.detect (proc.getCurrentSampleRate());
    if (f <= 0.0f) { tunerOverlay.display.setReading ({}, 0, false); return; }

    const float ref   = proc.apvts.getRawParameterValue ("tunerRef")->load();
    const double midi = 69.0 + 12.0 * std::log2 (f / ref);
    const int note    = (int) std::lround (midi);
    const int cents   = (int) std::lround ((midi - note) * 100.0);

    static const char* names[] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
    tunerOverlay.display.setReading (juce::String (names[((note % 12) + 12) % 12]) + juce::String (note / 12 - 1), cents, true);
}