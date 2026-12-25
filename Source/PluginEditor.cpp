#include "PluginEditor.h"

using namespace juce;

namespace
{
const Colour wax (0xff1c1408), waxHi (0xff2a1e0b), comb (0xff3b2a0d), honey (0xfff2b233), amber (0xffd98a14),
             cream (0xfff6e7c1), creamDim (0xffb8a57a), stripe (0xff1a1a1a);

Path hexagon (Point<float> c, float r, float rot = 0.0f)
{
    Path p;
    for (int i = 0; i < 6; ++i)
    {
        const float a = rot + MathConstants<float>::pi / 3.0f * (float) i;
        const Point<float> q (c.x + r * std::cos (a), c.y + r * std::sin (a));
        if (i == 0) p.startNewSubPath (q); else p.lineTo (q);
    }
    p.closeSubPath();
    return p;
}

void drawBee (Graphics& g, Point<float> c, float s, float alpha, float wing)
{
    // siivet (lepattavat), raidallinen ruumis
    g.setColour (Colours::white.withAlpha (0.45f * alpha));
    const float wy = 0.55f + 0.25f * wing;
    g.fillEllipse (c.x - s * 0.9f, c.y - s * (0.6f + wy), s * 0.9f, s * wy);
    g.fillEllipse (c.x, c.y - s * (0.6f + wy), s * 0.9f, s * wy);
    g.setColour (honey.withAlpha (alpha));
    g.fillEllipse (c.x - s * 0.75f, c.y - s * 0.45f, s * 1.5f, s * 0.9f);
    g.setColour (stripe.withAlpha (alpha));
    g.fillRect (c.x - s * 0.2f, c.y - s * 0.42f, s * 0.22f, s * 0.84f);
    g.fillRect (c.x + s * 0.25f, c.y - s * 0.38f, s * 0.18f, s * 0.76f);
}
} // namespace

// ---------------------------------------------------------------------------
PesaLook::PesaLook()
{
    setColour (Slider::textBoxTextColourId, creamDim);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Label::textColourId, cream);
    setColour (ComboBox::backgroundColourId, waxHi);
    setColour (ComboBox::outlineColourId, amber.withAlpha (0.6f));
    setColour (ComboBox::textColourId, cream);
    setColour (ComboBox::arrowColourId, honey);
    setColour (PopupMenu::backgroundColourId, waxHi);
    setColour (PopupMenu::textColourId, cream);
    setColour (PopupMenu::highlightedBackgroundColourId, amber.withAlpha (0.4f));
    setColour (PopupMenu::highlightedTextColourId, cream);
    setColour (TooltipWindow::backgroundColourId, Colour (0xf0140e05));
    setColour (TooltipWindow::textColourId, cream);
    setColour (TooltipWindow::outlineColourId, amber);
    setColour (TextButton::buttonColourId, waxHi);
    setColour (TextButton::buttonOnColourId, amber);
    setColour (TextButton::textColourOffId, cream);
    setColour (TextButton::textColourOnId, wax);
    setColour (ComboBox::buttonColourId, waxHi);
}

Label* PesaLook::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (FontOptions (12.5f));
    l->setColour (Label::backgroundColourId, Colours::transparentBlack);
    l->setColour (Label::outlineColourId, Colours::transparentBlack);
    l->setColour (Label::textColourId, creamDim);
    return l;
}

// kuusikulmainen nuppi: hunajaa täyttyvä kennorengas ja vahanupin osoitin
void PesaLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider&)
{
    const auto b = Rectangle<int> (x, y, w, h).toFloat();
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f - 3.0f;
    const auto c = b.getCentre();
    // asteikko: pienet kennot
    for (int i = 0; i <= 10; ++i)
    {
        const float a = start + (end - start) * (float) i / 10.0f;
        const bool on = (float) i / 10.0f <= pos + 0.001f;
        g.setColour (on ? honey : comb.brighter (0.3f));
        g.fillPath (hexagon (c.getPointOnCircumference (r - 2.0f, a), 2.8f));
    }
    const float kr = r - 9.0f;
    g.setColour (Colours::black.withAlpha (0.5f));
    g.fillPath (hexagon (c.translated (1.5f, 2.5f), kr, MathConstants<float>::pi / 6.0f));
    g.setGradientFill (ColourGradient (amber.brighter (0.2f), c.x - kr, c.y - kr, amber.darker (0.8f), c.x + kr, c.y + kr, false));
    g.fillPath (hexagon (c, kr, MathConstants<float>::pi / 6.0f));
    g.setColour (wax);
    g.strokePath (hexagon (c, kr, MathConstants<float>::pi / 6.0f), PathStrokeType (1.2f));
    g.setColour (honey.brighter (0.4f).withAlpha (0.5f));
    g.fillPath (hexagon (c, kr * 0.55f, MathConstants<float>::pi / 6.0f));
    const float ang = start + pos * (end - start);
    g.setColour (wax);
    g.drawLine ({ c.getPointOnCircumference (kr * 0.2f, ang), c.getPointOnCircumference (kr - 2.0f, ang) }, 3.0f);
}

// Pesä ↔ Instrumentti: kennorivi, joka järjestyy vasemmalta oikealle
void PesaLook::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle style, Slider& s)
{
    if (style != Slider::LinearHorizontal) { LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0, 0, style, s); return; }
    const auto b = Rectangle<int> (x, y, w, h).toFloat();
    const float cy = b.getCentreY();
    const int cells = 22;
    const float step = b.getWidth() / (float) cells;
    Random rnd (11);
    const float t = (float) s.valueToProportionOfLength (s.getValue());
    for (int i = 0; i < cells; ++i)
    {
        const float cx = b.getX() + step * ((float) i + 0.5f);
        // pesän puolella kennot heittelevät, instrumentin puolella ne ovat suorassa rivissä
        const float jit = (1.0f - t) * (rnd.nextFloat() - 0.5f) * b.getHeight() * 0.5f;
        const bool filled = cx <= pos;
        g.setColour (filled ? honey.withAlpha (0.35f + 0.65f * (float) i / (float) cells) : comb.brighter (0.2f));
        g.fillPath (hexagon ({ cx, cy + jit }, step * 0.48f));
        g.setColour (wax);
        g.strokePath (hexagon ({ cx, cy + jit }, step * 0.48f), PathStrokeType (1.0f));
    }
    // kahva: mehiläinen
    drawBee (g, { pos, cy }, 13.0f, 1.0f, 0.5f);
}

void PesaLook::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? honey : waxHi.brighter (over ? 0.15f : 0.05f));
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (on ? amber : amber.withAlpha (0.5f));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.2f);
    const auto c = Point<float> (r.getX() + 18.0f, r.getCentreY());
    g.setColour (on ? wax : cream);
    if (b.getButtonText() != "KUULOKKEET")
    {   // morfi-kytkin: kaksi kennoa ja nuoli
        g.fillPath (hexagon ({ c.x - 6.0f, c.y }, 5.0f));
        g.strokePath (hexagon ({ c.x + 8.0f, c.y }, 5.0f), PathStrokeType (1.5f));
        g.setFont (FontOptions (13.0f, Font::bold));
        g.drawText (b.getButtonText(), r.withTrimmedLeft (34.0f), Justification::centredLeft);
        return;
    }
    // kuulokkeiden kuva
    Path hp; hp.addCentredArc (c.x, c.y + 2.0f, 8.0f, 8.0f, 0.0f, -MathConstants<float>::halfPi, MathConstants<float>::halfPi, true);
    g.strokePath (hp, PathStrokeType (2.0f));
    g.fillRoundedRectangle (c.x - 10.0f, c.y, 4.5f, 8.0f, 1.5f);
    g.fillRoundedRectangle (c.x + 5.5f, c.y, 4.5f, 8.0f, 1.5f);
    g.setFont (FontOptions (13.0f, Font::bold));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (34.0f), Justification::centredLeft);
}

// ---------------------------------------------------------------------------
PesaPanel::Knob& PesaPanel::knob (const char* pid, const String& name, const String& tip)
{
    auto k = std::make_unique<Knob>();
    k->slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 16);
    k->slider.setTooltip (tip);
    k->label.setText (name, dontSendNotification);
    k->label.setJustificationType (Justification::centred);
    k->label.setFont (FontOptions (13.0f, Font::bold));
    k->label.setMinimumHorizontalScale (0.7f);
    k->att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, pid, k->slider);
    addAndMakeVisible (k->slider);
    addAndMakeVisible (k->label);
    byId[pid] = k.get();
    knobs.push_back (std::move (k));
    return *knobs.back();
}

PesaPanel::PesaPanel (PesaProcessor& p) : proc (p), swarm (p)
{
    using namespace mh;

    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
    presetBox.onChange = [this] { if (const int i = presetBox.getSelectedId(); i > 0) proc.setCurrentProgram (i - 1); };
    addAndMakeVisible (presetBox);
    addAndMakeVisible (swarm);

    morph.setSliderStyle (Slider::LinearHorizontal);
    morph.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    morph.setTooltip (u8 ("Pesä ↔ Instrumentti. Vasemmalla mehiläiset surisevat omilla vireillään ja lentävät ympärilläsi. "
                          "Oikealle vietäessä vireet järjestyvät soitetun nuotin ympärille (supersaw), lento pysähtyy "
                          "ja parvi asettuu eteesi kaareksi. Välissä parvi laulaa nuottia mutta huojuu ja lentää vielä."));
    morphAtt = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id::instrument, morph);
    addAndMakeVisible (morph);

    phones.setTooltip (u8 ("Binauraalinen tila kuulokkeille: korvien välinen aikaero, pään varjo ja takaa tulevan tummuus. "
                           "Mehiläiset lentävät pään ympäri. Kaiuttimilla pidä pois päältä (silloin tavallinen stereo)."));
    phonesAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id::binaural, phones);
    addAndMakeVisible (phones);

    knob (id::flock, u8 ("Yhteisö"), u8 ("Mehiläiset reagoivat naapureiden lentoon ja kaartavat yhdessä. Kuningattaret vastaavat toistensa piippauksiin. Vaikutus vähenee instrumentin puolella."));
    knob (id::sync, "Tahdistus", u8 ("Saman lajin oskillaattorit vetävät toistensa vaiheita puoleensa. Osittain lukittuva parvi sykkii. Modulaatiopyörä lisää vaikutusta."));
    knob (id::cavity, "Kenno", u8 ("Kuvitteellisen pesän vaimennettuja onteloresonansseja. Sisällä lisää vaikutusta."));
    knob (id::wings, "Siivet", u8 ("Lisää surinaan toinen hieman epäsymmetrinen siiveniskupulssi. Pesässä vahvempi kuin instrumentissa."));
    knob (id::emergence, u8 ("Ilmiöt"), u8 ("Paikallinen tahdistus, vastavaiheiset ryhmät, tarttuva kiihtymys ja väsymys. Tahdistus ja Yhteisö vaikuttavat muihin mehiläisiin. Instrumenttipäässä yhteiset osasävelet vetävät toisiaan."));
    knob (id::density, "Tiheys", u8 ("Mehiläisiä nuottia kohti (1–24). Instrumentin puolella = supersawin äänten määrä."));
    knob (id::anger, "Vihaisuus", u8 ("Kiihtyneet mehiläiset: korkeampi ja kireämpi surina, nopeampi lento, lepatus ja syöksyt kohti kuulijaa. "
                                       "Instrumentin puolella vire alkaa vapista."));
    knob (id::flight, "Lento", u8 ("Lennon nopeus ja vilkkaus. 0 = mehiläiset leijuvat paikoillaan."));
    knob (id::distance, u8 ("Etäisyys"), u8 ("Kuinka kaukana parvi lentää: 0 = korvan juuressa, 1 = metrien päässä."));
    knob (id::detune, "Hajonta", u8 ("Pesässä mehiläisten vireiden hajonta. Instrumentissa supersawin detune."));
    knob (id::bright, "Kirkkaus", u8 ("Surinan kirkkaus (ilma ja etäisyys tummentavat lisää)."));
    knob (id::attack, "Attack", u8 ("Kuinka nopeasti parvi saapuu."));
    knob (id::release, "Release", u8 ("Kuinka hitaasti parvi hiljenee koskettimen noustessa."));
    knob (id::hive, u8 ("Taustapesä"), u8 ("Jatkuva pesän humina (kaukaiset mehiläiset ja pesän sisäinen suhina), soi ilman nuottejakin."));
    knob (id::inside, u8 ("Sisällä"), u8 ("0 = pesän vieressä (pesä edessä, ilmava), 1 = pesän sisällä (joka puolella, tumma ja resonoiva)."));
    knob (id::width, "Leveys", u8 ("Stereoleveys kaiutintilassa ja instrumentin kaaren leveys."));
    knob (id::spring, "Kaiku", u8 ("Jousikaiku (kirjaston kfx::Spring)."));
    knob (id::tune, "Viritys", u8 ("Puolisävelinä. Luonnollinen mehiläinen surisee noin A3:n (220 Hz) kohdalla."));
    knob (id::volume, "Voimakkuus", "");

    // --- lajit
    for (auto* cb : { &species1Box, &species2Box })
    {
        cb->addItemList (speciesNames(), 1);
        addAndMakeVisible (*cb);
    }
    species1Box.setTooltip (u8 ("Parven päälaji. Kimalainen: matala ja raskas. Ampiainen: ohut ja hermostunut. "
                                "Herhiläinen: syvä ja uhkaava. Hyttynen: korkea vinkuna korvan juuressa. "
                                "Kärpänen: sahaa ja laskeutuu välillä. Kuningatar: piippaa (pitkä tööt ja lyhyiden töötien sarja), "
                                "joka toinen vastaa kvaakkimalla. Instrumentin puolella lajien vireet pyöristyvät oktaaveihin."));
    species2Box.setTooltip (u8 ("Toinen laji. Sekoitus kertoo, kuinka suuri osa parvesta on tätä lajia."));
    species1Att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id::species1, species1Box);
    species2Att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id::species2, species2Box);
    knob (id::mix, "Sekoitus", u8 ("Kuinka suuri osa parvesta on lajia 2 (0 = vain laji 1, 100 % = vain laji 2)."));

    // --- suodin
    knob (id::cutoff, "Suodin", u8 ("Alipäästösuotimen rajataajuus (4-napainen, kirjaston Villapaita). Täysin auki ja Verho 0 = suodin ohitetaan."));
    knob (id::reso, "Resonanssi", u8 ("Suotimen resonanssi. Ylhäällä suodin laulaa ja lopulta soi itsekseen."));
    knob (id::drive, "Ajo", u8 ("Suotimen sisääntulon vahvistus: pienellä siisti, isolla pureva ja villainen."));
    knob (id::envAmt, "Verho", u8 ("Suodinverhon määrä, ±6 oktaavia. Negatiivinen sulkee suodinta iskun aikana."));
    knob (id::keytrack, "Seuranta", u8 ("Seuraako rajataajuus soitettua nuottia (100 % = täysin, keskipiste C4)."));
    knob (id::fAttack, "A", u8 ("Suodinverhon attack."));
    knob (id::fDecay, "D", u8 ("Suodinverhon decay."));
    knob (id::fSustain, "S", u8 ("Suodinverhon sustain."));
    knob (id::fRelease, "R", u8 ("Suodinverhon release."));

    // --- morfi
    morphOn.setTooltip (u8 ("Morfi: Pesä-instrumentti-liukusäädin vie kaikki nupit pesäpään tilasta instrumenttipään tilaan. "
                            "Tallenna päät ensin (TALLENNA PESÄ / TALLENNA INSTR.). Morfin ollessa päällä nupit himmenevät ja "
                            "hunajapiste näyttää todellisen arvon. Tallentamaton pää käyttää nuppien omia arvoja."));
    morphOnAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id::morph, morphOn);
    addAndMakeVisible (morphOn);
    storeA.setTooltip (u8 ("Tallenna nykyiset nupit morfin pesäpääksi."));
    storeB.setTooltip (u8 ("Tallenna nykyiset nupit morfin instrumenttipääksi."));
    recallA.setTooltip (u8 ("Hae pesäpään tila nuppeihin (esim. muokataksesi sitä)."));
    recallB.setTooltip (u8 ("Hae instrumenttipään tila nuppeihin (esim. muokataksesi sitä)."));
    storeA.onClick = [this] { proc.storeEnd (0); updateMorphUi(); };
    storeB.onClick = [this] { proc.storeEnd (1); updateMorphUi(); };
    recallA.onClick = [this] { proc.recallEnd (0); };
    recallB.onClick = [this] { proc.recallEnd (1); };
    for (auto* b : { &storeA, &recallA, &storeB, &recallB }) addAndMakeVisible (*b);

    sendLookAndFeelChange();
    setSize (kW, kH);
    updateMorphUi();
    startTimerHz (20);
}

void PesaPanel::updateMorphUi()
{
    shownA = proc.hasEnd (0); shownB = proc.hasEnd (1);
    recallA.setEnabled (shownA); recallB.setEnabled (shownB);
    storeA.setColour (TextButton::buttonColourId, shownA ? amber.withAlpha (0.45f) : waxHi);
    storeB.setColour (TextButton::buttonColourId, shownB ? amber.withAlpha (0.45f) : waxHi);
}

void PesaPanel::timerCallback()
{
    const bool on = proc.apvts.getRawParameterValue (mh::id::morph)->load() > 0.5f;
    if (on != shownMorph)
    {
        shownMorph = on;
        for (const auto& [pid, k] : byId) if (mh::morphIdsContain (pid.toRawUTF8())) k->slider.setAlpha (on ? 0.5f : 1.0f);
        species1Box.setAlpha (on ? 0.5f : 1.0f); species2Box.setAlpha (on ? 0.5f : 1.0f);
        repaint();
    }
    if (proc.hasEnd (0) != shownA || proc.hasEnd (1) != shownB) updateMorphUi();
    if (presetBox.getSelectedId() != proc.getCurrentProgram() + 1) presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
    if (! on) return;
    bool changed = false;
    for (const auto& [pid, k] : byId)
    {
        const float v = proc.morphedValue (pid.toRawUTF8());
        if (std::isnan (v)) continue;
        auto& old = shownVals[pid];
        if (std::abs (v - old) > 1e-4f * (1.0f + std::abs (v))) { old = v; changed = true; }
    }
    if (changed) repaint();
}

// morfin todellinen arvo: hunajapiste nupin kehällä
void PesaPanel::paintOverChildren (Graphics& g)
{
    if (! shownMorph) return;
    for (const auto& [pid, k] : byId)
    {
        const float v = proc.morphedValue (pid.toRawUTF8());
        if (std::isnan (v)) continue;
        auto& sl = k->slider;
        const auto rp = sl.getRotaryParameters();
        const double prop = jlimit (0.0, 1.0, sl.valueToProportionOfLength (v));
        const auto kb = sl.getBounds().toFloat().withTrimmedBottom (16.0f);   // tekstilaatikko alla
        const auto c = kb.getCentre();
        const float r = jmin (kb.getWidth(), kb.getHeight()) * 0.5f - 3.0f;
        const float ang = rp.startAngleRadians + (float) prop * (rp.endAngleRadians - rp.startAngleRadians);
        const auto q = c.getPointOnCircumference (r - 2.0f, ang);
        g.setColour (wax);
        g.fillEllipse (q.x - 6.0f, q.y - 6.0f, 12.0f, 12.0f);
        g.setColour (honey.brighter (0.3f));
        g.fillEllipse (q.x - 4.5f, q.y - 4.5f, 9.0f, 9.0f);
        // todellinen arvo nupin oman arvon päälle
        const auto tb = sl.getBounds().removeFromBottom (16).toFloat().reduced (4.0f, 0.0f);
        g.setColour (wax);
        g.fillRoundedRectangle (tb, 4.0f);
        g.setColour (honey.brighter (0.3f));
        g.setFont (FontOptions (11.5f, Font::bold));
        g.drawText (sl.getTextFromValue (v), tb, Justification::centred);
    }
}

PesaPanel::~PesaPanel() { stopTimer(); }

// ---------------------------------------------------------------------------
PesaEditor::PesaEditor (PesaProcessor& p) : AudioProcessorEditor (p), proc (p), panel (p)
{
    addAndMakeVisible (panel);
    setLookAndFeel (&look);          // välittyy paneelille ja kaikille nupeille

    constexpr double W = PesaPanel::kW, H = PesaPanel::kH;
    constexpr double minS = 0.45, maxS = 1.6;
    setResizable (true, true);
    setResizeLimits (roundToInt (W * minS), roundToInt (H * minS), roundToInt (W * maxS), roundToInt (H * maxS));
    if (auto* c = getConstrainer()) c->setFixedAspectRatio (W / H);

    // aloituskoko: viimeksi käytetty, tai ensimmäisellä kerralla sellainen, joka mahtuu näytölle
    // (varaa tilaa isännän ikkunan otsikkopalkille ja tehtäväpalkille)
    double s = proc.uiScale.load();
    if (s <= 0.0)
    {
        s = 1.0;
        if (auto* d = Desktop::getInstance().getDisplays().getPrimaryDisplay(); d != nullptr && d->userArea.getHeight() > 300)
            s = jmin (1.0, (d->userArea.getHeight() - 140) / H, (d->userArea.getWidth() - 60) / W);
    }
    s = jlimit (minS, maxS, s);
    setSize (roundToInt (W * s), roundToInt (H * s));
}

PesaEditor::~PesaEditor() { setLookAndFeel (nullptr); }

void PesaEditor::resized()
{
    const float s = (float) getWidth() / (float) PesaPanel::kW;
    panel.setBounds (0, 0, PesaPanel::kW, PesaPanel::kH);
    panel.setTransform (AffineTransform::scale (s));
    proc.uiScale.store (s);
}

Rectangle<int> PesaPanel::section (Rectangle<int> r, const String& title)
{
    sections.push_back ({ title, r });
    return r.reduced (8, 0).withTrimmedTop (26).withTrimmedBottom (6);
}

void PesaPanel::placeRow (Rectangle<int> area, std::initializer_list<Knob*> ks)
{
    const int w = area.getWidth() / jmax (1, (int) ks.size());
    for (auto* k : ks)
    {
        auto cell = area.removeFromLeft (w).reduced (2, 0);
        k->label.setBounds (cell.removeFromTop (18));
        k->slider.setBounds (cell);
    }
}

void PesaPanel::paint (Graphics& g)
{
    g.fillAll (wax);
    // hunajakennotausta
    const float hr = 22.0f;
    const float dx = hr * 1.5f, dy = hr * std::sqrt (3.0f);
    for (int col = -1; col * dx < (float) getWidth() + dx; ++col)
        for (int row = -1; row * dy < (float) getHeight() + dy; ++row)
        {
            const Point<float> c ((float) col * dx, (float) row * dy + ((col & 1) ? dy * 0.5f : 0.0f));
            g.setColour (comb.withAlpha (0.55f));
            g.strokePath (hexagon (c, hr - 1.5f), PathStrokeType (1.5f));
        }
    // otsikko
    g.setColour (honey);
    g.setFont (FontOptions (34.0f, Font::bold));
    g.drawText (mh::u8 ("MEHILÄISPESÄ"), 24, 12, 360, 44, Justification::centredLeft);
    g.setColour (creamDim);
    g.setFont (FontOptions (12.5f));
    g.drawText (mh::u8 ("parvisyntikka · vihaisuus · binauraalinen · pesä ↔ supersaw · v" MH_VERSION), 26, 54, 520, 16, Justification::centredLeft);

    for (const auto& s : sections)
    {
        const auto r = s.r.toFloat();
        g.setColour (wax.withAlpha (0.85f));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (amber.withAlpha (0.55f));
        g.drawRoundedRectangle (r, 8.0f, 1.2f);
        g.setColour (honey);
        g.setFont (FontOptions (13.0f, Font::bold));
        g.drawText (s.title, r.withHeight (24.0f).withTrimmedLeft (12.0f).toNearestInt(), Justification::centredLeft);
    }
    // morph-otsikot
    auto m = morph.getBounds().toFloat();
    g.setColour (cream);
    g.setFont (FontOptions (14.0f, Font::bold));
    g.drawText (mh::u8 ("PESÄ"), m.withY (m.getY() - 22.0f).withHeight (20.0f).toNearestInt(), Justification::centredLeft);
    g.drawText ("INSTRUMENTTI", m.withY (m.getY() - 22.0f).withHeight (20.0f).toNearestInt(), Justification::centredRight);
}

void PesaPanel::resized()
{
    using namespace mh;
    sections.clear();
    auto K = [this] (const char* pid) { return byId[pid]; };
    presetBox.setBounds (getWidth() - 300, 20, 280, 30);
    swarm.setBounds (16, 80, 420, getHeight() - 96 - 150 - 8);
    auto life = section (Rectangle<int> (16, getHeight() - 166, 420, 150), u8 ("PARVEN ELÄMÄ"));
    placeRow (life, { K (id::flock), K (id::sync), K (id::cavity), K (id::wings), K (id::emergence) });

    auto right = getLocalBounds().withTrimmedLeft (452).withTrimmedTop (80).withTrimmedRight (16).withTrimmedBottom (16);
    const int kh = 100, rowH = 150, gap = 8;
    auto mr = section (right.removeFromTop (126), mh::u8 ("PESÄ ↔ INSTRUMENTTI"));
    morph.setBounds (mr.removeFromTop (44).withTrimmedTop (20));
    {
        auto br = mr.withTrimmedTop (6).withHeight (32);
        morphOn.setBounds (br.removeFromLeft (120));
        br.removeFromLeft (10);
        const int w = (br.getWidth() - 20) / 2;
        auto a = br.removeFromLeft (w);
        recallA.setBounds (a.removeFromRight (56).reduced (2));
        storeA.setBounds (a.reduced (2));
        br.removeFromLeft (20);
        recallB.setBounds (br.removeFromRight (56).reduced (2));
        storeB.setBounds (br.reduced (2));
    }
    right.removeFromTop (gap);
    {
        auto r = section (right.removeFromTop (rowH), "PARVI");
        placeRow (r.withHeight (kh + 18), { K (id::density), K (id::anger), K (id::flight), K (id::distance) });
    }
    right.removeFromTop (gap);
    {
        auto row = right.removeFromTop (rowH);
        auto r = section (row.removeFromLeft (row.getWidth() / 2 - 4), "LAJIT");
        auto combos = r.removeFromLeft (r.getWidth() - 100);
        combos = combos.withSizeKeepingCentre (combos.getWidth() - 8, 72);
        species1Box.setBounds (combos.removeFromTop (30));
        combos.removeFromTop (12);
        species2Box.setBounds (combos.removeFromTop (30));
        placeRow (r.withHeight (kh + 18), { K (id::mix) });
        row.removeFromLeft (8);
        r = section (row, mh::u8 ("ÄÄNI"));
        placeRow (r.withHeight (kh + 18), { K (id::detune), K (id::bright), K (id::attack), K (id::release) });
    }
    right.removeFromTop (gap);
    {
        auto row = right.removeFromTop (rowH);
        auto r = section (row.removeFromLeft (row.getWidth() * 5 / 9 - 4), "SUODIN");
        placeRow (r.withHeight (kh + 18), { K (id::cutoff), K (id::reso), K (id::drive), K (id::envAmt), K (id::keytrack) });
        row.removeFromLeft (8);
        r = section (row, "SUODINVERHO");
        placeRow (r.withHeight (kh + 18), { K (id::fAttack), K (id::fDecay), K (id::fSustain), K (id::fRelease) });
    }
    right.removeFromTop (gap);
    {
        auto row = right;
        auto r = section (row.removeFromLeft (row.getWidth() / 2 - 4), mh::u8 ("PESÄ"));
        auto ph = r.removeFromRight (150);
        phones.setBounds (ph.withSizeKeepingCentre (146, 34).translated (0, 6));
        placeRow (r.withHeight (kh + 18), { K (id::hive), K (id::inside) });
        row.removeFromLeft (8);
        r = section (row, "ULOS");
        placeRow (r.withHeight (kh + 18), { K (id::width), K (id::spring), K (id::tune), K (id::volume) });
    }
}

// ---------------------------------------------------------------------------
SwarmView::SwarmView (PesaProcessor& p) : proc (p) { startTimerHz (30); }

void SwarmView::timerCallback()
{
    n = std::min (proc.swarmN.load(), PesaProcessor::kShow);
    for (int i = 0; i < n; ++i)
    {
        xs[(size_t) i] = proc.swarmX[(size_t) i].load();
        ys[(size_t) i] = proc.swarmY[(size_t) i].load();
        ls[(size_t) i] = proc.swarmL[(size_t) i].load();
        alarms[(size_t) i] = proc.swarmA[(size_t) i].load();
    }
    wing = 1.0f - wing;
    repaint();
}

void SwarmView::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (wax.withAlpha (0.9f));
    g.fillRoundedRectangle (b, 10.0f);
    g.setColour (amber.withAlpha (0.55f));
    g.drawRoundedRectangle (b.reduced (0.5f), 10.0f, 1.2f);
    g.setColour (honey);
    g.setFont (FontOptions (13.0f, Font::bold));
    g.drawText (mh::u8 ("PARVI  (ylhäältä)"), b.reduced (12.0f, 8.0f).removeFromTop (18.0f).toNearestInt(), Justification::centredLeft);

    auto area = b.reduced (16.0f).withTrimmedTop (22.0f);
    const auto c = area.getCentre();
    const float R = jmin (area.getWidth(), area.getHeight()) * 0.5f;
    // etäisyysrenkaat (0,5 / 1,5 / 3 m), neliöjuuriasteikko: lähellä enemmän tilaa
    auto toPx = [R] (float m) { return R * std::sqrt (jmin (1.0f, m / 4.0f)); };
    g.setColour (comb.brighter (0.3f));
    for (float m : { 0.5f, 1.5f, 3.0f })
    {
        const float rr = toPx (m);
        g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 1.0f);
        g.setFont (FontOptions (10.5f));
        g.drawText (String (m, 1) + " m", Rectangle<float> (c.x + rr * 0.7f, c.y + rr * 0.7f, 40.0f, 12.0f), Justification::left);
    }
    // pää (nenä ylös = eteen), korvat
    const bool phonesOn = proc.apvts.getRawParameterValue (mh::id::binaural)->load() > 0.5f;
    g.setColour (cream.withAlpha (0.85f));
    g.fillEllipse (c.x - 13.0f, c.y - 15.0f, 26.0f, 30.0f);
    Path nose; nose.addTriangle (c.x - 5.0f, c.y - 13.0f, c.x + 5.0f, c.y - 13.0f, c.x, c.y - 21.0f);
    g.fillPath (nose);
    g.setColour (phonesOn ? honey : cream.withAlpha (0.85f));
    g.fillRoundedRectangle (c.x - 18.0f, c.y - 6.0f, 6.0f, 12.0f, 2.0f);
    g.fillRoundedRectangle (c.x + 12.0f, c.y - 6.0f, 6.0f, 12.0f, 2.0f);
    // mehiläiset
    for (int i = 0; i < n; ++i)
    {
        const float x = xs[(size_t) i], y = ys[(size_t) i];
        const float d = std::sqrt (x * x + y * y);
        if (d < 1e-4f) continue;
        const float rp = toPx (d);
        const Point<float> q (c.x + x / d * rp, c.y - y / d * rp);
        const float lv = jlimit (0.0f, 1.0f, ls[(size_t) i]);
        if (lv < 0.02f) continue;
        const float alarm = jlimit (0.0f, 1.0f, alarms[(size_t) i]);
        if (alarm > 0.025f)
        {
            const float size = 8.0f + 6.0f * alarm;
            g.setColour (Colour (0xfff36b48).withAlpha (0.65f * alarm * lv));
            g.drawEllipse (q.x - size, q.y - size, size * 2.0f, size * 2.0f, 1.3f);
        }
        drawBee (g, q, 5.0f + 2.0f * lv, 0.35f + 0.65f * lv, ((i & 1) ? wing : 1.0f - wing));
    }
    g.setColour (creamDim);
    g.setFont (FontOptions (11.5f));
    g.drawText (phonesOn ? mh::u8 ("kuulokkeet: binauraalinen") : mh::u8 ("kaiuttimet: stereo"),
                b.reduced (12.0f, 8.0f).removeFromBottom (16.0f).toNearestInt(), Justification::centredRight);
}

