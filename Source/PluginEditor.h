#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include "PluginProcessor.h"
#include "ui/Tooltip.h"

// Hunajakennoteema: tumma vaha, meripihka ja hunaja; kuusikulmaiset nupit.
class PesaLook : public juce::LookAndFeel_V4
{
public:
    PesaLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> a) override
        { return kh::ui::tooltipBounds (t, p, a); }
    void drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) override { kh::ui::drawTooltip (*this, g, t, w, h); }
};

// Parvi ylhäältä katsottuna: kuulijan pää keskellä, mehiläiset lentävät ympärillä
class SwarmView : public juce::Component, private juce::Timer
{
public:
    explicit SwarmView (PesaProcessor&);
    void paint (juce::Graphics&) override;
    void pollNow() { timerCallback(); }

private:
    void timerCallback() override;
    PesaProcessor& proc;
    int n = 0;
    std::array<float, PesaProcessor::kShow> xs {}, ys {}, ls {}, alarms {};
    float wing = 0;
};

// Koko käyttöliittymä suunnittelukoossa kW × kH. PesaEditor skaalaa sen ikkunan kokoon.
class PesaPanel : public juce::Component, private juce::Timer
{
public:
    static constexpr int kW = 1140, kH = 860;
    explicit PesaPanel (PesaProcessor&);
    ~PesaPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void paintOverChildren (juce::Graphics&) override;
    void pollNow() { swarm.pollNow(); timerCallback(); }

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    struct Section { juce::String title; juce::Rectangle<int> r; };

    Knob& knob (const char* pid, const juce::String& name, const juce::String& tip);
    void placeRow (juce::Rectangle<int> area, std::initializer_list<Knob*> ks);
    juce::Rectangle<int> section (juce::Rectangle<int> r, const juce::String& title);

    PesaProcessor& proc;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::map<juce::String, Knob*> byId;
    std::vector<Section> sections;

    juce::Slider morph;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> morphAtt;
    juce::ToggleButton phones { "KUULOKKEET" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> phonesAtt;
    juce::ComboBox presetBox;

    // 0.2.0: lajit ja morfi
    juce::ComboBox species1Box, species2Box;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> species1Att, species2Att;
    juce::ToggleButton morphOn { "MORFI" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> morphOnAtt;
    juce::TextButton storeA { juce::String::fromUTF8 ("TALLENNA PESÄ") }, recallA { "HAE" },
                     storeB { "TALLENNA INSTR." }, recallB { "HAE" };
    void timerCallback() override;
    void updateMorphUi();
    bool shownMorph = false, shownA = false, shownB = false;
    std::map<juce::String, float> shownVals;
    SwarmView swarm;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PesaPanel)
};

// Skaalautuva ikkuna: kulmasta venytettävä, kuvasuhde lukittu. Ensimmäisellä avauksella
// koko sovitetaan näytölle; myöhemmin käytetään viimeksi valittua kokoa (tallentuu tilaan).
class PesaEditor : public juce::AudioProcessorEditor
{
public:
    explicit PesaEditor (PesaProcessor&);
    ~PesaEditor() override;
    void resized() override;
    void pollNow() { panel.pollNow(); }

private:
    PesaProcessor& proc;
    PesaLook look;
    PesaPanel panel;
    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PesaEditor)
};

