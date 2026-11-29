#pragma once
// Tehdaspresetit moottorin Params-muodossa (ei JUCEa): plugin ja demotyökalu käyttävät samoja.
// Kuulokkeet-kytkin ei kuulu presetteihin (se on kuuntelutapa, ei soundi).
#include <vector>
#include "Engine.h"

namespace mh
{
struct Preset { const char* name; const char* file; Params p; };

inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> list = []
    {
        std::vector<Preset> v;
        auto add = [&v] (const char* n, const char* f, auto fn) { Params p; fn (p); v.push_back ({ n, f, p }); };
        add ("Init", "init", [] (Params&) {});
        add ("Pesän vieressä", "pesan_vieressa", [] (Params& p) { p.hive = 0.7f; p.inside = 0.0f; p.density = 10; p.anger = 0.15f; p.distance = 0.6f; p.flight = 0.5f; p.attack = 1.0f; p.release = 2.0f; });
        add ("Pesän sisällä", "pesan_sisalla", [] (Params& p) { p.hive = 0.9f; p.inside = 1.0f; p.density = 16; p.anger = 0.2f; p.distance = 0.2f; p.flight = 0.4f; p.attack = 1.5f; p.release = 2.5f; p.bright = 0.35f; });
        add ("Vihainen parvi", "vihainen_parvi", [] (Params& p) { p.hive = 0.5f; p.inside = 0.6f; p.density = 20; p.anger = 0.9f; p.distance = 0.2f; p.flight = 0.9f; p.attack = 0.4f; p.bright = 0.7f; p.volumeDb = -3; });
        add ("Ohilentäjä", "ohilentaja", [] (Params& p) { p.hive = 0.0f; p.density = 2; p.anger = 0.3f; p.distance = 0.35f; p.flight = 1.0f; p.inside = 1.0f; p.attack = 0.2f; p.volumeDb = 2; });
        add ("Puolivälissä", "puolivalissa", [] (Params& p) { p.instrument = 0.5f; p.density = 14; p.anger = 0.25f; p.detune = 0.5f; p.hive = 0.2f; p.attack = 0.4f; p.release = 1.2f; });
        add ("Mehiläis-supersaw", "supersaw", [] (Params& p) { p.instrument = 1.0f; p.density = 9; p.detune = 0.5f; p.hive = 0.0f; p.anger = 0.0f; p.attack = 0.01f; p.release = 0.35f; p.bright = 0.75f; p.spring = 0.15f; p.volumeDb = -3; });
        add ("Vihainen supersaw", "vihainen_supersaw", [] (Params& p) { p.instrument = 1.0f; p.density = 12; p.detune = 0.75f; p.anger = 0.6f; p.hive = 0.0f; p.attack = 0.005f; p.release = 0.3f; p.bright = 0.9f; p.volumeDb = -4; });
        add ("Hunajapadi", "hunajapadi", [] (Params& p) { p.instrument = 0.85f; p.density = 14; p.detune = 0.6f; p.anger = 0.1f; p.hive = 0.15f; p.attack = 1.5f; p.release = 2.5f; p.bright = 0.3f; p.spring = 0.3f; });
        add ("Kuningatar", "kuningatar", [] (Params& p) { p.instrument = 0.3f; p.density = 24; p.anger = 0.1f; p.flight = 0.2f; p.tune = -12.0f; p.hive = 0.4f; p.inside = 0.8f; p.attack = 2.0f; p.release = 3.0f; p.bright = 0.4f; });
        return v;
    }();
    return list;
}
} // namespace mh
