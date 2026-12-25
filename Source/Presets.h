#pragma once
// Tehdaspresetit moottorin Params-muodossa (ei JUCEa): plugin ja demotyökalu käyttävät samoja.
// Kuulokkeet-kytkin ei kuulu presetteihin (se on kuuntelutapa, ei soundi).
#include <vector>
#include "Engine.h"

namespace mh
{
// morph = true: p on pesäpää (näkyy nupeissa) ja b instrumenttipää; Pesä-instrumentti-liukusäädin morfaa niiden välillä
struct Preset { const char* name; const char* file; Params p; bool morph = false; Params b {}; };

inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> list = []
    {
        std::vector<Preset> v;
        auto add = [&v] (const char* n, const char* f, auto fn) { Params p; fn (p); v.push_back ({ n, f, p }); };
        auto addMorph = [&v] (const char* n, const char* f, auto fa, auto fb) { Params a, b; fa (a); fb (b); v.push_back ({ n, f, a, true, b }); };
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
        // 0.2.0: lajit
        add ("Kimalaisniitty", "kimalaisniitty", [] (Params& p) { p.species1 = 1; p.hive = 0.4f; p.inside = 0.0f; p.density = 8; p.distance = 0.5f; p.flight = 0.4f; p.anger = 0.1f; p.attack = 1.0f; p.release = 2.0f; });
        add ("Ampiaisten pesä", "ampiaisten_pesa", [] (Params& p) { p.species1 = 2; p.hive = 0.6f; p.inside = 0.5f; p.density = 16; p.anger = 0.5f; p.flight = 0.7f; p.distance = 0.3f; p.bright = 0.6f; p.volumeDb = -2; });
        add ("Herhiläinen", "herhilainen", [] (Params& p) { p.species1 = 3; p.density = 3; p.hive = 0.0f; p.distance = 0.4f; p.flight = 0.6f; p.anger = 0.3f; p.attack = 0.4f; p.release = 1.5f; });
        add ("Hyttynen yöllä", "hyttynen", [] (Params& p) { p.species1 = 4; p.density = 1; p.hive = 0.0f; p.distance = 0.1f; p.flight = 0.6f; p.anger = 0.2f; p.attack = 0.3f; p.release = 1.0f; p.volumeDb = 4; });
        add ("Kärpänen ikkunassa", "karpanen", [] (Params& p) { p.species1 = 5; p.density = 2; p.hive = 0.0f; p.distance = 0.3f; p.flight = 0.8f; p.attack = 0.1f; p.release = 0.8f; });
        add ("Kuningatar piippaa", "kuningatar_piippaa", [] (Params& p) { p.species1 = 6; p.density = 3; p.hive = 0.5f; p.inside = 0.9f; p.flight = 0.1f; p.anger = 0.0f; p.detune = 0.2f; p.attack = 0.05f; p.release = 1.5f; p.bright = 0.45f; p.volumeDb = 4; });
        add ("Sekaparvi", "sekaparvi", [] (Params& p) { p.species1 = 0; p.species2 = 2; p.mix = 0.3f; p.density = 18; p.hive = 0.4f; p.anger = 0.4f; p.flight = 0.6f; });
        // 0.2.0: suodin
        add ("Kimalaisbasso", "kimalaisbasso", [] (Params& p) { p.instrument = 1.0f; p.species1 = 1; p.density = 7; p.detune = 0.35f; p.hive = 0.0f; p.anger = 0.0f; p.attack = 0.005f; p.release = 0.25f;
             p.cutoff = 300.0f; p.reso = 0.45f; p.drive = 0.35f; p.envAmt = 0.55f; p.keytrack = 0.6f; p.fAttack = 0.002f; p.fDecay = 0.35f; p.fSustain = 0.15f; p.fRelease = 0.2f; p.spring = 0.0f; p.volumeDb = 2; });
        add ("Suodatettu supersaw", "suodatettu_supersaw", [] (Params& p) { p.instrument = 1.0f; p.density = 10; p.detune = 0.5f; p.hive = 0.0f; p.anger = 0.0f; p.attack = 0.01f; p.release = 0.4f;
             p.cutoff = 500.0f; p.reso = 0.35f; p.envAmt = 0.6f; p.fDecay = 0.6f; p.fSustain = 0.3f; p.bright = 0.8f; p.spring = 0.2f; p.volumeDb = 1; });
        add ("Hunajasweep", "hunajasweep", [] (Params& p) { p.instrument = 0.85f; p.density = 14; p.detune = 0.6f; p.anger = 0.1f; p.hive = 0.1f; p.attack = 1.5f; p.release = 2.5f;
             p.cutoff = 250.0f; p.reso = 0.5f; p.envAmt = 0.65f; p.fAttack = 3.0f; p.fDecay = 4.0f; p.fSustain = 0.6f; p.fRelease = 3.0f; p.spring = 0.3f; });
        // 0.2.0: morfi (Pesä-instrumentti-liukusäädin vie kaikki nupit pesäpäästä instrumenttipäähän)
        addMorph ("Morfi: pesästä soittimeksi", "morfi_pesasta_soittimeksi",
            [] (Params& p) { p.hive = 0.7f; p.inside = 0.2f; p.density = 16; p.anger = 0.3f; p.flight = 0.6f; p.distance = 0.5f; p.attack = 1.0f; p.release = 2.0f; },
            [] (Params& p) { p.instrument = 1.0f; p.hive = 0.0f; p.density = 9; p.anger = 0.0f; p.detune = 0.45f; p.attack = 0.005f; p.release = 0.35f; p.bright = 0.8f;
                             p.cutoff = 400.0f; p.reso = 0.4f; p.envAmt = 0.6f; p.fDecay = 0.45f; p.fSustain = 0.2f; p.spring = 0.15f; p.volumeDb = -3; });
        addMorph ("Morfi: ampiaisista kuningattariin", "morfi_ampiaisista_kuningattariin",
            [] (Params& p) { p.species1 = 2; p.density = 18; p.anger = 0.7f; p.flight = 0.8f; p.hive = 0.5f; p.inside = 0.5f; p.distance = 0.25f; p.attack = 0.3f; p.release = 1.0f; p.bright = 0.7f; p.volumeDb = -3; },
            [] (Params& p) { p.species1 = 6; p.density = 12; p.anger = 0.0f; p.flight = 0.1f; p.hive = 0.2f; p.inside = 0.9f; p.detune = 0.3f; p.attack = 1.2f; p.release = 2.5f; p.bright = 0.4f;
                             p.cutoff = 1500.0f; p.reso = 0.3f; p.spring = 0.35f; });
        // 0.3.0: uudet soundit vanhojen perään, indeksit säilyvät
        add ("Yhteinen lento", "yhteinen_lento", [] (Params& p) {
            p.density = 18; p.flock = 0.95f; p.wings = 0.7f; p.inside = 0.65f; p.hive = 0.12f;
            p.flight = 0.6f; p.anger = 0.35f; p.distance = 0.6f; p.spring = 0.06f; });
        add ("Kuningattarien kuoro", "kuningattarien_kuoro", [] (Params& p) {
            p.species1 = 6; p.density = 5; p.flock = 1; p.inside = 0.8f; p.hive = 0; p.cavity = 0.6f;
            p.wings = 0.25f; p.detune = 0.18f; p.flight = 0.18f; p.anger = 0.05f; p.spring = 0.08f; });
        add ("Parvi löytää vireen", "parvi_loytaa_vireen", [] (Params& p) {
            p.instrument = 0.83f; p.density = 15; p.detune = 0.2f; p.sync = 0.9f; p.flock = 0.55f;
            p.anger = 0.1f; p.hive = 0; p.bright = 0.7f; p.attack = 0.5f; p.release = 1.6f; p.spring = 0.2f; });
        add ("Vahakenno", "vahakenno", [] (Params& p) {
            p.species1 = 1; p.species2 = 0; p.mix = 0.42f; p.density = 14; p.instrument = 0.18f;
            p.cavity = 1; p.wings = 0.65f; p.flock = 0.55f; p.inside = 1; p.hive = 0.45f;
            p.bright = 0.55f; p.spring = 0.08f; p.volumeDb = -4; });
        add ("Hyttysen lento", "hyttysen_lento", [] (Params& p) {
            p.species1 = 4; p.density = 3; p.wings = 0.8f; p.flock = 0.85f; p.hive = 0;
            p.distance = 0.28f; p.flight = 0.75f; p.inside = 0.85f; p.anger = 0.2f; p.spring = 0; p.volumeDb = -5; });
        addMorph ("Morfi: villi lento ja yhteinen vire", "morfi_villi_lento",
            [] (Params& p) { p.density = 16; p.flock = 0.95f; p.wings = 0.75f; p.cavity = 0.7f; p.inside = 0.6f;
                p.hive = 0.3f; p.anger = 0.4f; p.flight = 0.7f; p.distance = 0.55f; p.release = 1.8f; },
            [] (Params& p) { p.instrument = 1; p.density = 16; p.flock = 0.2f; p.sync = 0.8f; p.wings = 0.2f;
                p.detune = 0.28f; p.hive = 0; p.anger = 0; p.bright = 0.85f; p.spring = 0.22f; p.release = 1.8f; });
        // 0.3.1: Ilmiöt. Vanhat 28 presetiä säilyvät edellä.
        add ("Kaksijakoinen parvi", "kaksijakoinen_parvi", [] (Params& p) {
            p.instrument=0.96f; p.detune=0.035f; p.anger=0.08f; p.flock=0.85f;
            p.sync=1; p.emergence=1; p.density=16; p.hive=0; p.spring=0; p.attack=0.03f; p.volumeDb=-7;
        });
        add ("Tarttuva levottomuus", "tarttuva_levottomuus", [] (Params& p) {
            p.instrument=0.28f; p.emergence=0.85f; p.flock=0.9f; p.sync=0.25f; p.anger=0.37f;
            p.density=20; p.species1=0; p.species2=2; p.mix=0.25f; p.wings=0.5f; p.distance=0.42f;
            p.hive=0.08f; p.inside=0.6f; p.spring=0.08f; p.volumeDb=-5;
        });
        add ("Osasävelsopu", "osasavelsopu", [] (Params& p) {
            p.instrument=1; p.emergence=0.72f; p.sync=0.95f; p.flock=0.55f; p.detune=0.018f;
            p.density=5; p.anger=0.02f; p.hive=0; p.bright=0.69f; p.attack=0.17f; p.release=1.1f;
            p.spring=0.10f; p.volumeDb=-8;
        });
        addMorph ("Morfi: parven muisti", "morfi_parven_muisti",
            [] (Params& p) { p.emergence=1; p.flock=0.9f; p.density=18; p.anger=0.28f; p.flight=0.6f;
                p.hive=0.1f; p.wings=0.8f;p.cavity=0.45f;p.inside=0.65f;p.distance=0.5f;p.release=1.3f; },
            [] (Params& p) { p.instrument=1; p.emergence=0.85f;p.sync=0.85f;p.density=18;p.detune=0.12f;
                p.anger=0.05f;p.hive=0;p.spring=0.18f;p.flock=0.45f;p.release=1.3f;p.volumeDb=-6; });
        return v;
    }();
    return list;
}
} // namespace mh

