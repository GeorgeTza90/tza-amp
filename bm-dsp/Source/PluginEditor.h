#pragma once
#include "PluginProcessor.h"
#include "UiComponents.h"
#include "UI/MetronomeOverlay.h"

class GuitarChainEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GuitarChainEditor (GuitarChainProcessor&);
    ~GuitarChainEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    static constexpr int numPages = 4;

    void buildPages();
    void showPage (int i);
    void refreshIR();
    void pickIR (int slot);
    void refreshPresets();
    void stepPreset (int dir);
    void saveCurrent();
    void saveAs();
    void deleteCurrent();
    void showSettings();
    void setTunerOpen (bool open);
    void timerCallback() override;

    GuitarChainProcessor& proc;
    DarkLookAndFeel lnf;

    // tabs + pages
    std::vector<std::unique_ptr<TabButton>> tabs;
    std::array<std::unique_ptr<Page>, numPages> pages;
    int currentPage = 1;

    // top strip
    LevelMeter inMeter, outMeter;
    std::unique_ptr<Knob> inKnob, gateKnob, dblKnob, outKnob;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, deleteBtn { "DELETE" }, saveBtn { "SAVE" }, saveAsBtn { "SAVE AS..." };
    juce::ComboBox presetBox;

    // footer
    juce::TextButton tunerBtn { "TUNER" }, metroBtn { "METRONOME" }, settingsBtn { "SETTINGS" };
    juce::ToggleButton metroPower;   // On/Off μετρονόμου
    juce::ComboBox sizeBox;   // Small / Medium / Large
    juce::Slider bpmSlider;
    std::unique_ptr<APVTS::SliderAttachment> bpmAttach;
    juce::Label brand;

    TunerOverlay tunerOverlay;
    MetronomeOverlay metroOverlay;
    int tick = 0;

    IRSlotView* irA = nullptr;
    IRSlotView* irB = nullptr;
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GuitarChainEditor)
};