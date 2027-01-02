#pragma once
#include "UiCommon.h"
#include "../Metronome.h"

// ============================ Metronome ============================
class MetronomeOverlay : public juce::Component, private juce::Timer
{
public:
    std::function<void (bool)> onPlay;

    juce::Slider volume, pan;
    juce::ComboBox timeSig, sound, rhythm;

    MetronomeOverlay (APVTS& a, Metronome& m)
        : metro (m), bpmAttach (*a.getParameter ("metroBpm"),
                     [this] (float v) { bpm = v; repaint(); })
    {
        for (auto* s : { &volume, &pan })
        {
            s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
            s->setColour (juce::Slider::rotarySliderFillColourId, juce::Colours::white);
            addAndMakeVisible (*s);
        }
        volume.setRange (-60.0, 12.0, 0.1);
        volume.setValue (metro.volDb.load());
        volume.onValueChange = [this] { metro.volDb = (float) volume.getValue(); };
        volume.setTextValueSuffix (" dB");
        pan.setRange (-100.0, 100.0, 1.0);
        pan.setValue (metro.pan.load());
        pan.onValueChange = [this] { metro.pan = (float) pan.getValue(); };

        timeSig.addItemList ({ "2/4", "3/4", "4/4", "5/4", "7/4" }, 1);
        const int n = metro.beats.load();
        timeSig.setText (juce::String (n) + "/4", juce::dontSendNotification);
        timeSig.onChange = [this] { metro.beats = beats(); repaint(); };
        sound.addItemList ({ "Click", "Drum Kit", "Beep" }, 1);
        sound.setSelectedId (metro.sound.load(), juce::dontSendNotification);
        sound.onChange = [this] { metro.sound = sound.getSelectedId(); };
        rhythm.addItemList ({ "1/4", "1/8", "1/16" }, 1);
        rhythm.setSelectedId (metro.div.load() == 4 ? 3 : metro.div.load(), juce::dontSendNotification);
        rhythm.onChange = [this] { metro.div = 1 << (rhythm.getSelectedId() - 1); };
        for (auto* c : { &timeSig, &sound, &rhythm }) addAndMakeVisible (*c);

        for (auto* b : { &closeBtn, &upBtn, &downBtn, &tapBtn, &playBtn }) addAndMakeVisible (*b);
        closeBtn.onClick = [this] { setVisible (false); };
        upBtn.onClick    = [this] { bpmAttach.setValueAsCompleteGesture (bpm + 1.0f); };
        downBtn.onClick  = [this] { bpmAttach.setValueAsCompleteGesture (bpm - 1.0f); };
        tapBtn.onClick   = [this] { tap(); };
        playBtn.onClick  = [this] { setPlaying (! playing); };

        bpmAttach.sendInitialUpdate();
    }

    // το καλούν και το PLAY και ο διακόπτης στην κάτω μπάρα
    void setPlaying (bool shouldPlay)
    {
        playing = shouldPlay;
        playBtn.setButtonText (playing ? "STOP" : "PLAY");
        if (playing) startTimerHz (30); else stopTimer();
        if (onPlay) onPlay (playing);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black.withAlpha (0.5f));

        const auto p = panel().toFloat();
        const float x = p.getX(), y = p.getY();

        g.setColour (juce::Colour (0xff212121));
        g.fillRoundedRectangle (p, 14.0f);
        g.setColour (juce::Colours::black);
        g.fillRect (x, y + 190.0f, p.getWidth(), 2.0f);

        g.setColour (juce::Colours::white);
        g.setFont (Ui::font (18.0f, true));
        label (g, "Metronome", 22, 14, 200, 30);

        g.setFont (Ui::font (12.0f, true));
        label (g, "VOLUME", 40, 64, 90, 16);
        label (g, "TIME SIGNATURE", 150, 64, 160, 16);
        label (g, "SOUND", 345, 64, 160, 16);
        label (g, "PAN", 535, 64, 60, 16);
        label (g, "BPM", 48, 230, 60, 16);
        label (g, "RHYTHM", 355, 230, 100, 16);

        g.setFont (Ui::font (52.0f, true));
        label (g, juce::String (juce::roundToInt (bpm)), 80, 262, 130, 60);

        g.setColour (juce::Colours::black);
        for (auto* b : { &tapBtn, &playBtn })
            g.fillEllipse (b->getBounds().toFloat());

        // κουκκίδες χτύπων
        const int n = beats();
        for (int i = 0; i < n; ++i)
        {
            const float cx = x + p.getWidth() * ((float) i + 0.5f) / (float) n;
            g.setColour (juce::Colours::white.withAlpha (playing && i == metro.current.load() ? 1.0f : 0.3f));
            g.fillEllipse (cx - 13.0f, y + 385.0f, 26.0f, 26.0f);
        }
    }

    void resized() override
    {
        const auto o = panel().getPosition();
        auto place = [o] (juce::Component& c, int x, int y, int w, int h)
        {
            c.setBounds (o.x + x, o.y + y, w, h);
        };

        place (closeBtn, 592, 14, 32, 30);
        place (volume,    40, 84, 90, 90);
        place (timeSig,  150, 94, 160, 32);
        place (sound,    345, 94, 160, 32);
        place (pan,      520, 84, 90, 90);
        place (upBtn,     36, 262, 34, 28);
        place (downBtn,   36, 294, 34, 28);
        place (tapBtn,   240, 252, 78, 78);
        place (rhythm,   355, 276, 160, 32);
        place (playBtn,  540, 252, 78, 78);
    }

    // κλικ έξω από το panel το κλείνει
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! panel().contains (e.getPosition())) setVisible (false);
    }

private:
    juce::Rectangle<int> panel() const { return getLocalBounds().withSizeKeepingCentre (640, 440); }

    void label (juce::Graphics& g, const juce::String& t, int x, int y, int w, int h) const
    {
        const auto o = panel().getPosition();
        g.drawText (t, o.x + x, o.y + y, w, h, juce::Justification::centredLeft);
    }

    int beats() const { return juce::jmax (1, timeSig.getText().upToFirstOccurrenceOf ("/", false, false).getIntValue()); }

    void timerCallback() override { repaint(); }

    void tap()
    {
        const double now = juce::Time::getMillisecondCounterHiRes();
        const double gap = now - lastTap;
        lastTap = now;
        if (gap < 2000.0 && gap > 100.0)
            bpmAttach.setValueAsCompleteGesture ((float) (60000.0 / gap));
    }

    juce::TextButton closeBtn { "X" }, upBtn { "+" }, downBtn { "-" }, tapBtn { "TAP" }, playBtn { "PLAY" };
    float bpm = 120.0f;
    bool playing = false;
    double lastTap = 0.0;
    Metronome& metro;
    juce::ParameterAttachment bpmAttach;
};