#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <cstring>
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
    // 0.2.0
    inline constexpr auto species1 = "species1", species2 = "species2", mix = "mix",
                          cutoff = "cutoff", reso = "reso", drive = "drive", envAmt = "envAmt", keytrack = "keytrack",
                          fAttack = "fAttack", fDecay = "fDecay", fSustain = "fSustain", fRelease = "fRelease",
                          morph = "morph";
    inline constexpr auto flock = "flock", sync = "sync", cavity = "cavity", wings = "wings", emergence = "emergence";
}

// Morfin piiriin kuuluvat säätimet (kaikki paitsi itse liukusäädin, Kuulokkeet ja Morfi-kytkin)
constexpr int kMorphN = 31;
inline const std::array<const char*, kMorphN>& morphIds()
{
    static const std::array<const char*, kMorphN> ids { id::density, id::anger, id::detune, id::flight, id::distance, id::hive, id::inside,
        id::bright, id::attack, id::release, id::width, id::spring, id::tune, id::volume,
        id::species1, id::species2, id::mix, id::cutoff, id::reso, id::drive, id::envAmt, id::keytrack,
        id::fAttack, id::fDecay, id::fSustain, id::fRelease, id::flock, id::sync, id::cavity, id::wings, id::emergence };
    return ids;
}

inline bool morphIdsContain (const char* pid)
{
    for (auto* m : morphIds()) if (std::strcmp (m, pid) == 0) return true;
    return false;
}

inline juce::StringArray speciesNames()
{
    juce::StringArray a;
    for (const auto& s : speciesTable()) a.add (u8 (s.name));
    return a;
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
    fl (id::distance, "Etäisyys", { 0.0f, 1.0f }, 0.4f, pct);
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
    // 0.2.0: lajit
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id::species1, 1 }, "Laji 1", speciesNames(), 0));
    v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id::species2, 1 }, "Laji 2", speciesNames(), 1));
    fl (id::mix, "Sekoitus", { 0.0f, 1.0f }, 0.0f, [] (float x, int) {
        return x < 0.005f ? u8 ("vain laji 1") : x > 0.995f ? u8 ("vain laji 2") : String (roundToInt (x * 100.0f)) + u8 (" % lajia 2"); });
    // 0.2.0: suodin ja suodinverho
    fl (id::cutoff, "Suodin", skewed (20.0f, 20000.0f, 1000.0f), 20000.0f, [] (float x, int) {
        return x >= 19500.0f ? u8 ("auki") : x < 1000.0f ? String (roundToInt (x)) + " Hz" : String (x / 1000.0f, 1) + " kHz"; });
    fl (id::reso, "Resonanssi", { 0.0f, 1.0f }, 0.2f, pct);
    fl (id::drive, "Ajo", { 0.0f, 1.0f }, 0.2f, pct);
    fl (id::envAmt, "Verho", { -1.0f, 1.0f }, 0.0f, [] (float x, int) {
        return (x > 0.0f ? "+" : "") + String (x * 6.0f, 1) + u8 (" okt"); });
    fl (id::keytrack, "Seuranta", { 0.0f, 1.0f }, 0.5f, pct);
    fl (id::fAttack, "Suodin A", skewed (0.0005f, 5.0f, 0.15f), 0.005f, secs);
    fl (id::fDecay, "Suodin D", skewed (0.005f, 8.0f, 0.5f), 0.4f, secs);
    fl (id::fSustain, "Suodin S", { 0.0f, 1.0f }, 0.5f, pct);
    fl (id::fRelease, "Suodin R", skewed (0.005f, 10.0f, 0.8f), 0.6f, secs);
    v.push_back (std::make_unique<AudioParameterBool> (ParameterID { id::morph, 1 }, "Morfi", false));
    fl (id::flock, "Yhteisö", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::sync, "Tahdistus", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::cavity, "Kenno", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::wings, "Siivet", { 0.0f, 1.0f }, 0.0f, pct);
    fl (id::emergence, "Ilmiöt", { 0.0f, 1.0f }, 0.0f, pct);
    return { v.begin(), v.end() };
}

// Get: (const char* pid) -> float (todellinen arvo)
template <typename Get> Params paramsFrom (Get p)
{
    Params e;
    e.density = (int) std::lround (p (id::density)); e.anger = p (id::anger); e.instrument = p (id::instrument);
    e.detune = p (id::detune); e.flight = p (id::flight); e.distance = p (id::distance); e.binaural = p (id::binaural) > 0.5f;
    e.hive = p (id::hive); e.inside = p (id::inside); e.bright = p (id::bright); e.attack = p (id::attack); e.release = p (id::release);
    e.width = p (id::width); e.spring = p (id::spring); e.tune = p (id::tune); e.volumeDb = p (id::volume);
    e.species1 = (int) std::lround (p (id::species1)); e.species2 = (int) std::lround (p (id::species2)); e.mix = p (id::mix);
    e.cutoff = p (id::cutoff); e.reso = p (id::reso); e.drive = p (id::drive); e.envAmt = p (id::envAmt); e.keytrack = p (id::keytrack);
    e.fAttack = p (id::fAttack); e.fDecay = p (id::fDecay); e.fSustain = p (id::fSustain); e.fRelease = p (id::fRelease);
    e.flock = p (id::flock); e.sync = p (id::sync); e.cavity = p (id::cavity); e.wings = p (id::wings); e.emergence = p (id::emergence);
    return e;
}
// Kuulokkeet-kytkin jätetään pois: se on kuuntelutapa, eikä presetin vaihto saa kääntää sitä
template <typename Set> void paramsTo (const Params& e, Set set)
{
    set (id::density, (float) e.density); set (id::anger, e.anger); set (id::instrument, e.instrument); set (id::detune, e.detune);
    set (id::flight, e.flight); set (id::distance, e.distance); set (id::hive, e.hive); set (id::inside, e.inside);
    set (id::bright, e.bright); set (id::attack, e.attack); set (id::release, e.release); set (id::width, e.width);
    set (id::spring, e.spring); set (id::tune, e.tune); set (id::volume, e.volumeDb);
    set (id::species1, (float) e.species1); set (id::species2, (float) e.species2); set (id::mix, e.mix);
    set (id::cutoff, e.cutoff); set (id::reso, e.reso); set (id::drive, e.drive); set (id::envAmt, e.envAmt);
    set (id::keytrack, e.keytrack); set (id::fAttack, e.fAttack); set (id::fDecay, e.fDecay);
    set (id::fSustain, e.fSustain); set (id::fRelease, e.fRelease);
    set (id::flock, e.flock); set (id::sync, e.sync); set (id::cavity, e.cavity); set (id::wings, e.wings); set (id::emergence, e.emergence);
}
} // namespace mh

