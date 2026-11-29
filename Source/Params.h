#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include "Engine.h"
#include "Presets.h"

namespace mh
{
inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

namespace id
{
    inline constexpr auto density = "density", anger = "anger", instrument = "instrument", detune = "detune", flight = "flight",
                          distance = "distance", binaural = "binaural", hive = "hive", inside = "inside", bright = "bright",
                          attack = "attack", release = "release", width = "width", spring = "spring", tune = "tune", volume = "volume";
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> v;
    auto fl = [&] (const char* pid, const char* name, NormalisableRange<float> r, float def, std::function<String (float, int)> toText)
    {
        v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { pid, 1 }, u8 (name), r, def,
                                                            AudioParameterFloatAttributes().withStringFromValueFunction (toText)));
    };
    auto pct = [] (float x, int) { return String (roundToInt (x * 100.0f)) + " %"; };
    auto secs = [] (float x, int) { return x < 1.0f ? String (roundToInt (x * 1000.0f)) + " ms" : String (x, 2) + " s"; };
    auto skewed = [] (float lo, float hi, float c) { NormalisableRange<float> r (lo, hi); r.setSkewForCentre (c); return r; };
    v.push_back (std::make_unique<AudioParameterInt> (ParameterID { id::density, 1 }, u8 ("Tiheys"), 1, kBeesPerVoice, 12));
    fl (id::anger, "Vihaisuus", { 0.0f, 1.0f }, 0.2f, pct);
    fl (id::instrument, "Pesä-instrumentti", { 0.0f, 1.0f }, 0.0f, [] (float x, int) {
        return x < 0.02f ? u8 ("Pesä") : x > 0.98f ? u8 ("Instrumentti") : String (roundToInt (x * 100.0f)) + " %"; });
    fl (id::detune, "Hajonta", { 0.0f, 1.0f }, 0.4f, pct);
    fl (id::flight, "Lento", { 0.0f, 1.0f }, 0.5f, pct);
    fl (id::distance, u8 ("Etäisyys").toRawUTF8(), { 0.0f, 1.0f }, 0.4f, pct);
    v.push_back (std::make_unique<AudioParameterBool> (ParameterID { id::binaural, 1 }, "Kuulokkeet", false));
    fl (id::hive, "Taustapesä", { 0.0f, 1.0f }, 0.3f, pct);
    fl (id::inside, "Sisällä", { 0.0f, 1.0f }, 0.3f, pct);
    fl (id::bright, "Kirkkaus", { 0.0f, 1.0f }, 0.5f, pct);
    fl (id::attack, "Attack", skewed (0.002f, 8.0f, 0.4f), 0.3f, secs);
    fl (id::release, "Release", skewed (0.005f, 10.0f, 0.8f), 0.8f, secs);
    fl (id::width, "Leveys", { 0.0f, 1.0f }, 0.8f, pct);
    fl (id::spring, "Kaiku", { 0.0f, 1.0f }, 0.1f, pct);
    fl (id::tune, "Viritys", { -24.0f, 24.0f }, 0.0f, [] (float x, int) { return String (x, 2) + " st"; });
    fl (id::volume, "Voimakkuus", { -30.0f, 6.0f }, 0.0f, [] (float x, int) { return String (x, 1) + " dB"; });
    return { v.begin(), v.end() };
}

template <typename Get> Params paramsFrom (Get p)
{
    Params e;
    e.density = (int) std::lround (p (id::density)); e.anger = p (id::anger); e.instrument = p (id::instrument);
    e.detune = p (id::detune); e.flight = p (id::flight); e.distance = p (id::distance); e.binaural = p (id::binaural) > 0.5f;
    e.hive = p (id::hive); e.inside = p (id::inside); e.bright = p (id::bright); e.attack = p (id::attack); e.release = p (id::release);
    e.width = p (id::width); e.spring = p (id::spring); e.tune = p (id::tune); e.volumeDb = p (id::volume);
    return e;
}
// Kuulokkeet-kytkin jätetään pois: se on kuuntelutapa, eikä presetin vaihto saa kääntää sitä
template <typename Set> void paramsTo (const Params& e, Set set)
{
    set (id::density, (float) e.density); set (id::anger, e.anger); set (id::instrument, e.instrument); set (id::detune, e.detune);
    set (id::flight, e.flight); set (id::distance, e.distance); set (id::hive, e.hive); set (id::inside, e.inside);
    set (id::bright, e.bright); set (id::attack, e.attack); set (id::release, e.release); set (id::width, e.width);
    set (id::spring, e.spring); set (id::tune, e.tune); set (id::volume, e.volumeDb);
}
} // namespace mh
