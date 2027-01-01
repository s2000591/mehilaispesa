#pragma once
// Mehiläispesä: parvisyntikka (ei JUCEa).
//
// Jokainen nuotti synnyttää parven mehiläisiä (1–24). Jokainen mehiläinen on surina-oskillaattori
// (siipien lyöntitaajuus ~ nuotin taajuus, polyBLEP-saha + pulssi), joka lentää omaa reittiään
// kuulijan ympärillä: etäisyys vaimentaa ja tummentaa (ilman vaimennus), liike tekee dopplerin.
//
// Pesä ↔ Instrumentti (0..1): pesässä mehiläisten vireet hajoavat satunnaisesti (± oktaavin
// kolmannes), ne huojuvat, lepattavat ja lentävät. Instrumentin puolella vireet järjestyvät
// tasavälein nuotin ympärille (supersaw), liike pysähtyy ja mehiläiset asettuvat kaareen eteen.
// Vihaisuus: korkeampi ja kireämpi surina, nopeampi lento, lepatus ja syöksyt kohti kuulijaa.
// Kuulokkeet (binauraalinen): korvien välinen aikaero (Woodworth), pään varjo (taso + alipäästö
// kauempaan korvaan) ja takaa tulevan tummuus, jolloin mehiläiset kiertävät pään ympäri.
// Taustapesä: jatkuva pesän humina (kaukaiset mehiläiset + kaistanpäästetty kohina) nuoteista
// riippumatta. Sisällä: pesän sisällä (tumma, joka puolella) ↔ pesän vieressä (edessä, ilmava).
#if defined (__SSE2__) || defined (_M_X64) || defined (_M_AMD64)
 #include <emmintrin.h>
 #define MH_SSE2 1
#endif
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "Fx.h"
#include "KhFilters.h"

// Lajit (0.2.0): jokaisella lajilla on oma vire, lento ja sointi. Laji 1 ja Laji 2 sekoitetaan
// Sekoitus-säätimellä (osuus mehiläisistä, jotka ovat lajia 2). Kuningatar piippaa (queen piping):
// pitkä tööt ja lyhyiden töötien sarja; joka toinen kuningatar vastaa kvaakkimalla (matalampi, lyhyet).
// Kärpänen laskeutuu välillä (hiljenee hetkeksi) ja lentää sahaten.
//
// Suodin (0.2.0): jokaisella nuotilla oma alipäästö (kirjaston Villapaita, 4-napainen) ja oma
// ADSR-suodinverho. Kokonaan auki ja Verho 0 = suodin ohitetaan (vanhat soundit ennallaan).

namespace mh
{
constexpr double kPi = 3.14159265358979323846;
constexpr int kVoices = 6;
constexpr int kBeesPerVoice = 24;
constexpr int kBg = 16;
constexpr int kDelay = 256;          // ITD ja interpolointi turvallisesti 8–384 kHz:llä
constexpr int kCtl = 16;             // lennon ja kertoimien päivitys

constexpr int kLohko = 32;           // äänilohkon enimmäispituus (lohko päättyy aina viimeistään ohjausaskeleeseen)

struct Params
{
    int density = 12;          // mehiläisiä per nuotti 1..24
    float anger = 0.2f;        // Vihaisuus 0..1
    float instrument = 0.0f;   // Pesä 0 .. Instrumentti 1
    float detune = 0.4f;       // Hajonta 0..1 (pesässä vireen hajonta, instrumentissa supersaw-detune)
    float flight = 0.5f;       // Lento: liikkeen nopeus ja laajuus 0..1
    float distance = 0.4f;     // Etäisyys 0 (korvan juuressa) .. 1 (kaukana)
    bool binaural = false;     // Kuulokkeet
    float hive = 0.3f;         // Taustapesä 0..1
    float inside = 0.3f;       // Sisällä 0..1
    float bright = 0.5f;       // Kirkkaus 0..1
    float attack = 0.3f, release = 0.8f;
    float width = 0.8f;        // stereoleveys (kaiutintila)
    float spring = 0.1f;
    float tune = 0.0f;
    float volumeDb = 0.0f;
    // lajit
    int species1 = 0, species2 = 0;
    float mix = 0.0f;          // osuus mehiläisistä, jotka ovat lajia 2
    // suodin ja suodinverho
    float cutoff = 20000.0f;   // Hz; täysin auki + verho 0 = ohitus
    float reso = 0.2f;         // 0..1
    float drive = 0.2f;        // Villapaidan sisääntulon vahvistus 0..1
    float envAmt = 0.0f;       // -1..1 (= ±6 oktaavia)
    float keytrack = 0.5f;     // 0..1 (1 = cutoff seuraa nuottia täysin, keskipiste C4)
    float fAttack = 0.005f, fDecay = 0.4f, fSustain = 0.5f, fRelease = 0.6f;
    // 0.3.0: kokeellinen parven käyttäytyminen. Vanhat presetit saavat nollat.
    float flock = 0, sync = 0, cavity = 0, wings = 0;
    float emergence = 0;      // 0.3.1: paikallinen vaiheverkosto, kiihtymys ja nuottien vuorovaikutus
};

// Morfi: kahden säädintilan välissä (x = Pesä-instrumentti-liukusäädin). Kokonaisluvut ja lajit
// vaihtuvat puolivälissä; Kuulokkeet ja itse liukusäädin eivät morfaudu.
inline Params lerpParams (const Params& a, const Params& b, float x)
{
    auto L = [x] (float u, float v) { return u + (v - u) * x; };
    Params p = a;
    p.density = (int) std::lround (L ((float) a.density, (float) b.density));
    p.anger = L (a.anger, b.anger); p.detune = L (a.detune, b.detune); p.flight = L (a.flight, b.flight);
    p.distance = L (a.distance, b.distance); p.hive = L (a.hive, b.hive); p.inside = L (a.inside, b.inside);
    p.bright = L (a.bright, b.bright); p.width = L (a.width, b.width); p.spring = L (a.spring, b.spring);
    p.tune = L (a.tune, b.tune); p.volumeDb = L (a.volumeDb, b.volumeDb); p.mix = L (a.mix, b.mix);
    // ajat ja taajuudet logaritmisesti
    auto G = [x] (float u, float v) { return u * std::pow (v / u, x); };
    p.attack = G (a.attack, b.attack); p.release = G (a.release, b.release); p.cutoff = G (a.cutoff, b.cutoff);
    p.fAttack = G (a.fAttack, b.fAttack); p.fDecay = G (a.fDecay, b.fDecay); p.fRelease = G (a.fRelease, b.fRelease);
    p.reso = L (a.reso, b.reso); p.drive = L (a.drive, b.drive); p.envAmt = L (a.envAmt, b.envAmt);
    p.keytrack = L (a.keytrack, b.keytrack); p.fSustain = L (a.fSustain, b.fSustain);
    p.flock = L (a.flock, b.flock); p.sync = L (a.sync, b.sync);
    p.cavity = L (a.cavity, b.cavity); p.wings = L (a.wings, b.wings);
    p.emergence = L (a.emergence, b.emergence);
    p.species1 = x < 0.5f ? a.species1 : b.species1;
    p.species2 = x < 0.5f ? a.species2 : b.species2;
    return p;
}

// Lajien ominaisuudet. oct = vire pesässä (oktaaveina; instrumentissa pyöristetään oktaaveihin),
// speed/erratic = lennon nopeus ja sahaavuus, jitter = vireen huojunta, flutter = lepatus,
// saw/pulse/sine = sointi, tone = kirkkaus, gain = taso, near = hakeutuu korvan juureen,
// pattern: 0 = jatkuva, 1 = laskeutuu välillä (kärpänen), 2 = piippaa (kuningatar).
struct Species
{
    const char* name;
    double oct, speed, erratic, jitter, flutter, saw, pulse, sine, tone, gain, near;
    int pattern;
};
inline const std::array<Species, 7>& speciesTable()
{
    static const std::array<Species, 7> t { {
        { "Mehiläinen",   0.0,  1.0, 1.0, 1.0,  1.0, 0.6,  0.4,  0.0, 1.0, 1.0,  0.0, 0 },
        { "Kimalainen",  -0.75, 0.5, 0.6, 0.6,  0.5, 0.85, 0.15, 0.35, 0.55, 1.25, 0.0, 0 },
        { "Ampiainen",    0.35, 1.7, 1.8, 1.4,  1.6, 0.3,  0.8,  0.0, 1.5, 0.8,  0.0, 0 },
        { "Herhiläinen", -1.2,  0.7, 0.7, 0.5,  0.4, 0.9,  0.3,  0.45, 0.45, 1.45, 0.0, 0 },
        { "Hyttynen",     1.4,  0.5, 1.2, 0.8,  0.3, 0.15, 0.1,  0.9, 1.3, 0.6,  1.0, 0 },
        { "Kärpänen",    -0.15, 2.2, 2.5, 1.2,  1.2, 0.5,  0.6,  0.0, 1.1, 0.9,  0.0, 1 },
        { "Kuningatar",   0.9,  0.25, 0.3, 0.15, 0.1, 0.45, 0.05, 0.7, 0.8, 1.15, 0.0, 2 },
    } };
    return t;
}
constexpr int kSpecies = 7;

struct Rng
{
    uint32_t s = 0x9E3779B9u;
    double uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (double) (s >> 8) * (1.0 / 16777216.0); }
    double bi() { return uni() * 2.0 - 1.0; }
    double normal() { const double u = std::max (1e-9, uni()), v = uni(); return std::sqrt (-2.0 * std::log (u)) * std::cos (2.0 * kPi * v); }
};

inline double polyBlep (double t, double dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0; }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
    return 0.0;
}

struct Bee
{
    // oskillaattori
    double ph = 0, inc = 0, smoothInc = 0;
    double sawMix = 0.6, pulseMix = 0.4, sineMix = 0;
    double sawT = 0.6, pulseT = 0.4, sineT = 0;
    double octDev = 0;        // pesän vireen poikkeama (oktaaveina, normaalijakauma)
    double sawDet = 0;        // supersaw-paikka -1..1
    double jit = 0, jitT = 0; int jitN = 0;      // hidas vireen ajelehtiminen
    double am = 1, amT = 1, amK = 0.01;          // lepatus (amplitudi)
    // lento (metreinä, kuulija origossa, +y eteen, +x oikealle, +z ylös)
    double x = 0, y = 1, z = 0, vx = 0, vy = 0, vz = 0, tx = 0, ty = 1, tz = 0;
    int wpN = 0;
    bool diving = false;
    double prevDist = 1, doppler = 1;
    // tilaääni
    double gL = 0.5, gR = 0.5, tgL = 0.5, tgR = 0.5;   // vahvistus (liukuu)
    double aL = 0.5, aR = 0.5;                          // korvakohtaiset alipäästökertoimet
    double lpL = 0, lpR = 0, air = 0, airA = 0.5;
    double dL = 0, dR = 0, tdL = 0, tdR = 0;            // ITD-viive näytteinä
    std::array<float, kDelay> buf {};
    int w = 0;
    Rng rng;
    // laji ja kuvio (piippaus, laskeutuminen)
    int idx = 0, sp = 0;
    double gate = 1, gateT = 1;
    int patN = 0, patStep = 0, patLeft = 0;
    double glide = 0;
    double presence = 0, pullHz = 0, coherence = 1, syncTrim = 1;
    double fx = 0, fy = 1, fz = 0; // kuunneltu sijainti (myös UI:lle)
    double ax = 0, ay = 0, az = 0; // parven naapureiden vaikutus
    int reply = 0;
    bool wasCaller = false, listenQueen = false;
    // 0.3.1: oma satunnaislähde, jotta off-tila säilyy 0.3.0:n kaltaisena.
    Rng lifeRng;
    double temperament = 0.5, alarm = 0, fatigue = 0, lifeTime = 0, alarmAudio = 0;
    bool excited = false, spark = false;
    std::array<float, kBeesPerVoice> links {}; // etumerkillinen vaiheverkko, päivitetään ~375 Hz
    double linkWeight = 0, crossHz = 0, crossColour = 0;

};

class Engine
{
public:
    void prepare (double sampleRate)
    {
        fs = std::isfinite (sampleRate) ? std::clamp (sampleRate, 8000.0, 384000.0) : 48000.0;
        ctlStep = std::max (1, (int) std::lround (fs / 3000.0));
        motionTime = 0; flockCounter = 0; humCounter = 0; age = 0; replies = 0; alarms = transmittedAlarms = 0; crossWorking=false;
        bend = bendTarget = wheel = wheelTarget = 0; pedal = false;
        positionK = coeff (0.0104); densityK = coeff (0.018); wetK = positionK; pitchK = coeff (0.002);
        dcR = std::exp (-2.0 * kPi * 3.82 / fs);
        humK = coeff (0.4167);
        hiveNow = p.hive; instrumentNow = p.instrument;
        flockNow = p.flock; syncNow = p.sync; cavityNow = p.cavity; wingsNow = p.wings; emergenceNow = p.emergence;
        for (auto& f : cavityL) f.reset();
        for (auto& f : cavityR) f.reset();
        const double modes[] = { 178.0, 317.0, 583.0, 1040.0 };
        for (int j = 0; j < 4; ++j)
        {
            cavityL[j].set (modes[j], 4.0 + j, fs);
            cavityR[j].set (modes[j] * (j % 2 ? 1.035 : 0.975), 4.0 + j, fs);
        }
        spring.prepare (fs);
        gateK = 1.0 - std::exp (-1.0 / (0.006 * fs));
        for (int v = 0; v < kVoices; ++v)
        {
            auto& vo = voices[(size_t) v];
            vo = Voice {};
            for (int b = 0; b < kBeesPerVoice; ++b) { initBee (vo.bees[(size_t) b], 0x2468ACu + 7919u * (uint32_t) (v * kBeesPerVoice + b)); vo.bees[(size_t) b].idx = b; }
            vo.fL.prepare (fs); vo.fR.prepare (fs);
        }
        for (int b = 0; b < kBg; ++b)
        {
            initBee (bg[(size_t) b], 0xB0B0u + 104729u * (uint32_t) b);
            bg[(size_t) b].idx = b;
            auto& e = bg[(size_t) b];
            e.octDev = 0.08 * e.rng.normal();
            placeAround (e, hiveCentre(), hiveRadius(), true);
        }
        noise = {}; hum1.reset(); hum2.reset(); hum3.reset(); humAm = 0.5; humAmT = 0.5; ctl = 0;
        dcL = dcRight = dcXL = dcXR = 0;
    }
    void setParams (const Params& np) { p = np; }
    void pitchBend (float normalized) { bendTarget = 2.0 * std::clamp ((double) normalized, -1.0, 1.0); }
    void modWheel (float normalized) { wheelTarget = std::clamp ((double) normalized, 0.0, 1.0); }
    void sustain (bool down)
    {
        pedal = down;
        if (! down) for (auto& v : voices) if (! v.keyDown) v.gate = false;
    }
    // Diagnostiikka testejä varten, ei UI-säikeestä.
    double meanCoherence(int harmonic = 1) const
    {
        double sum = 0; int n = 0;
        for (const auto& v : voices) if (v.active)
        {
            std::array<double, kSpecies> c {}, s {};
            std::array<int, kSpecies> count {};
            for (const auto& b : v.bees) if (b.presence > 0.1)
            {
                const size_t sp = (size_t) b.sp;
                c[sp] += std::cos (2 * kPi * harmonic * b.ph);
                s[sp] += std::sin (2 * kPi * harmonic * b.ph);
                ++count[sp];
            }
            for (size_t sp = 0; sp < count.size(); ++sp) if (count[sp] > 1)
            { sum += std::sqrt (c[sp]*c[sp] + s[sp]*s[sp]); n += count[sp]; }
        }
        return n ? sum / n : 0;
    }
    unsigned queenReplies() const { return replies; }
    unsigned alarmStarts() const { return alarms; }
    unsigned propagatedAlarms() const { return transmittedAlarms; }
    double meanAlarm() const
    {
        double sum = 0; int n = 0;
        for (const auto& v : voices) if (v.active)
            for (const auto& b : v.bees) if (b.presence > 0.1) { sum += b.alarm; ++n; }
        return n ? sum / n : 0;
    }
    double meanFatigue() const
    {
        double sum = 0; int n = 0;
        for (const auto& v : voices) if (v.active)
            for (const auto& b : v.bees) if (b.presence > 0.1) { sum += b.fatigue; ++n; }
        return n ? sum / n : 0;
    }
    double meanCrossPull() const
    {
        double sum = 0; int n = 0;
        for (const auto& v : voices) if (v.active)
            for (const auto& b : v.bees) if (b.presence > 0.1) { sum += std::abs (b.crossHz); ++n; }
        return n ? sum / n : 0;
    }
    // Ensimmäisten aktiivisten oskillaattorien harmoninen vaihe-ero diagnostiseen A/B-kokeeseen.
    double pairPhase(int low, int high) const
    {
        int a=0, b=0;
        if (! harmonicRatio(high-low,a,b)) return 0;
        const Voice* lo=nullptr; const Voice* hi=nullptr;
        for (const auto& v : voices) if (v.active)
        { if (v.note==low) lo=&v; if (v.note==high) hi=&v; }
        return lo && hi ? std::cos (2*kPi*(a*lo->bees[0].ph-b*hi->bees[0].ph)) : 0;
    }

    void noteOn (int note, float vel)
    {
        Voice* v = nullptr;
        for (auto& x : voices) if (x.active && x.note == note) { v = &x; break; }
        if (! v) for (auto& x : voices) if (! x.active) { v = &x; break; }
        if (! v) { v = &voices[0]; for (auto& x : voices) if (x.age < v->age) v = &x; }
        const bool fresh = ! v->active;
        v->active = true; v->gate = true; v->keyDown = true; v->note = note; v->vel = vel; v->age = ++age;
        v->fStage = 0;                       // suodinverho alkaa alusta (nykyisestä arvosta)
        if (fresh)
        {
            v->env = 0;
            v->fEnv = 0; v->wet = filterWanted() ? 1.0 : 0.0; v->fL.reset(); v->fR.reset(); updateFilter (*v);
            const int n = kBeesPerVoice;
            for (int i = 0; i < n; ++i)
            {
                auto& b = v->bees[(size_t) i];
                b.ph = b.rng.uni();
                b.octDev = std::clamp (b.rng.normal(), -2.2, 2.2);
                // supersaw-paikat: tasavälein, keskellä tiheämpi (kuten JP-8000:n detune-käyrä)
                const double t = (i % 2 ? 1.0 : -1.0) * (double) ((i + 1) / 2) / (double) (n / 2);
                b.sawDet = t * std::abs (t) * 0.7 + t * 0.3;
                // parvi lentää paikalle kauempaa
                placeAround (b, swarmCentre(), swarmRadius() * 1.8, false);
                b.wpN = 0;
                b.gate = b.gateT = 1; b.patN = 0; b.patStep = 0; b.glide = 0;
                b.presence = i < std::clamp (p.density, 1, kBeesPerVoice) ? 1.0 : 0.0;
                b.pullHz = 0; b.coherence = 0; b.syncTrim = 1; b.ax = b.ay = b.az = 0;
                b.reply = 0; b.wasCaller = b.listenQueen = false; b.sp = speciesOf (b);
                b.gL = b.gR = b.tgL = b.tgR = 0.5;
                b.buf.fill (0); b.w = 0; b.air = b.lpL = b.lpR = 0;
                b.dL = b.dR = b.tdL = b.tdR = 0;
                b.doppler = 1;
                // Muisti säilyy äänen uudelleenallokoinnissa, mutta kasautunut väsymys purkautuu levossa.
                b.fatigue *= std::exp (-std::max (0.0, motionTime - b.lifeTime) / 4.0);
                b.lifeTime = motionTime; b.alarm = b.alarmAudio = 0; b.excited = false;
                b.spark = p.emergence > 0.01f && i == 0 && vel > 0.70f;
                b.links.fill (0); b.linkWeight = b.crossHz = b.crossColour = 0;
                // Myös ensimmäiset render-näytteet käyttävät tämän nuotin virettä.
                control (b, note, false); b.smoothInc = b.inc;
                b.sawMix = b.sawT; b.pulseMix = b.pulseT; b.sineMix = b.sineT;
            }
        }
    }

    void noteOff (int note)
    {
        for (auto& v : voices) if (v.active && v.note == note)
        { v.keyDown = false; if (! pedal) v.gate = false; }
    }
    void allNotesOff (bool hard)
    {
        pedal = false;
        for (auto& v : voices) { v.keyDown = v.gate = false; if (hard) v.active = false; }
    }

    void render (float* L, float* R, int n)
    {
        const double vol = std::pow (10.0, p.volumeDb / 20.0) * 0.28;
        const double kA = 1.0 - std::exp (-1.0 / (std::max (0.002, (double) p.attack) * fs * 0.3));
        const double kR = 1.0 - std::exp (-1.0 / (std::max (0.005, (double) p.release) * fs * 0.3));
        const int dens = std::clamp (p.density, 1, kBeesPerVoice);

        {
            // pesän huminan kaistat seuraavat vihaisuutta (kiihtyneet mehiläiset surisevat korkeammalta)
            const double spOct = speciesTable()[(size_t) std::clamp (p.species1, 0, kSpecies - 1)].oct;
            const double hf = 225.0 * std::pow (2.0, 0.3 * p.anger + p.tune / 12.0 + spOct);
            hum1.set (hf, 3.0, fs); hum2.set (hf * 2.0, 3.0, fs); hum3.set (2500.0 * (1.0 - 0.5 * p.inside), 0.8, fs);
        }
        // suodinverhon kertoimet (attack lineaarinen, decay ja release eksponentiaalisia)
        const double fAinc = 1.0 / (std::max (0.0005, (double) p.fAttack) * fs);
        const double fDk = 1.0 - std::exp (-1.0 / (std::max (0.001, (double) p.fDecay) * fs * 0.3));
        const double fRk = 1.0 - std::exp (-1.0 / (std::max (0.001, (double) p.fRelease) * fs * 0.3));
        const double wetT = filterWanted() ? 1.0 : 0.0;
        flutterK = -std::expm1 (std::log1p (-(0.02 + 0.1 * p.anger)) * 48000.0 / fs);
        // Lohko kerrallaan ohjausaskelten välissä: kukin mehiläinen lasketaan koko lohkon yli, kaksi rinnakkain.
        // Laskutoimitukset ja summausjärjestys ovat samat kuin näyte kerrallaan, joten ääni on bitilleen sama.
        for (int start = 0; start < n;)
        {
            Ohjaus o;
            liu (o, 0);
            if (--ctl <= 0)
            {
                ctl = ctlStep;
                motionTime += ctlStep / fs;
                const bool neighbours = (++flockCounter & 7) == 1;
                for (auto& v : voices) if (v.active)
                {
                    for (int b = 0; b < kBeesPerVoice; ++b)
                    {
                        auto& bee = v.bees[(size_t) b];
                        if (b < dens || bee.presence > 1e-5) control (bee, v.note, false);
                    }
                    collective (v.bees, dens, false, neighbours);
                }
                if (hiveNow > 1e-5 || p.hive > 0)
                {
                    for (auto& b : bg) control (b, 0, true);
                    collective (bg, kBg, true, neighbours);
                }
                harmonicInteractions (dens);
            }
            const int len = std::min ({ ctl, n - start, kLohko });
            for (int i = 1; i < len; ++i) liu (o, i);
            ctl -= len - 1;
            std::array<double, kLohko> l {}, r {};
            for (auto& v : voices) if (v.active) aani (v, o, len, dens, kA, kR, fAinc, fDk, fRk, wetT, l, r);
            tausta (o, len, l, r);
            for (int i = 0; i < len; ++i)
            {
                if (o.cavity[(size_t) i] > 1e-5)
                {
                    // Pienet, vaimennetut ontelomoodit. Ei mitatun pesän kopio.
                    const double a = cavity (cavityL, l[(size_t) i]), b = cavity (cavityR, r[(size_t) i]);
                    const double mix = o.cavity[(size_t) i] * (0.3 + 0.7 * p.inside);
                    l[(size_t) i] += mix * (a - 0.23 * l[(size_t) i]);
                    r[(size_t) i] += mix * (b - 0.23 * r[(size_t) i]);
                }
                else if (cavityNow != 0 && p.cavity == 0)
                {
                    cavityNow = 0;
                    for (auto& f : cavityL) f.reset();
                    for (auto& f : cavityR) f.reset();
                }
                const double ol = l[(size_t) i] - dcXL + dcR * dcL; dcXL = l[(size_t) i]; dcL = ol;
                const double orr = r[(size_t) i] - dcXR + dcR * dcRight; dcXR = r[(size_t) i]; dcRight = orr;
                float fl = (float) (ol * vol), fr = (float) (orr * vol);
                spring.process (fl, fr, p.spring * 0.9f);
                L[start + i] = fl; R[start + i] = fr;
            }
            start += len;
        }
    }

    int activeVoices() const { int c = 0; for (auto& v : voices) c += v.active; return c; }

    // käyttöliittymälle: mehiläisten paikat ylhäältä katsottuna (x, y metreinä) ja voimakkuus
    int snapshot (float* xs, float* ys, float* lv, int maxN, float* excitement = nullptr) const
    {
        int k = 0;
        const int dens = std::clamp (p.density, 1, kBeesPerVoice);
        for (auto& v : voices)
        {
            if (! v.active) continue;
            for (int b = 0; b < kBeesPerVoice && k < maxN; ++b)
            {
                const auto& e = v.bees[(size_t) b];
                if (b >= dens && e.presence < 1e-5) continue;
                const double m = instrumentNow;
                xs[k] = (float) e.fx; ys[k] = (float) e.fy; lv[k] = (float) (v.env * e.presence * (1.0 - 0.3 * m));
                if (excitement) excitement[k]=(float)e.alarmAudio;
                ++k;
            }
        }
        if (p.hive > 0.0005f)
            for (auto& e : bg) if (k < maxN) { xs[k] = (float) e.fx; ys[k] = (float) e.fy; lv[k] = (float) (0.35 * hiveNow); if(excitement) excitement[k]=(float)e.alarmAudio; ++k; }
        return k;
    }

private:
    // Lohkon aikana liukuvat yhteiset säädöt näyte kerrallaan
    struct Ohjaus { std::array<double, kLohko> instrument, hive, wings, cavity, emergence; };
    void liu (Ohjaus& o, int i)
    {
        instrumentNow += (p.instrument - instrumentNow) * positionK;
        hiveNow += (p.hive - hiveNow) * densityK;
        flockNow += (p.flock - flockNow) * densityK;
        syncNow += (p.sync - syncNow) * densityK;
        wingsNow += (p.wings - wingsNow) * densityK;
        cavityNow += (p.cavity - cavityNow) * densityK;
        emergenceNow += (p.emergence - emergenceNow) * densityK;
        bend += (bendTarget - bend) * positionK;
        wheel += (wheelTarget - wheel) * positionK;
        const auto k = (size_t) i;
        o.instrument[k] = instrumentNow; o.hive[k] = hiveNow; o.wings[k] = wingsNow; o.cavity[k] = cavityNow; o.emergence[k] = emergenceNow;
    }

    struct Voice
    {
        bool active = false, gate = false, keyDown = false;
        int note = 60;
        float vel = 1;
        uint64_t age = 0;
        double env = 0;
        std::array<Bee, kBeesPerVoice> bees {};
        // suodin ja sen verho
        kh::VillapaitaFilter fL, fR;
        double fEnv = 0, wet = 0;
        int fStage = 0;
        unsigned fCtl = 0;
        double setFc = -1; float setReso = -1, setDrive = -1;
    };

    bool filterWanted() const { return p.cutoff < 19500.0f || std::abs (p.envAmt) > 0.0005f; }

    void updateFilter (Voice& v)
    {
        const double oct = (double) p.envAmt * 6.0 * v.fEnv + (double) p.keytrack * (v.note + p.tune - 60.0) / 12.0;
        const double fc = std::clamp ((double) p.cutoff * std::pow (2.0, oct), 20.0, 20000.0);
        if (fc == v.setFc && p.reso == v.setReso && p.drive == v.setDrive) return;      // kertoimet ovat jo samat
        v.setFc = fc; v.setReso = p.reso; v.setDrive = p.drive;
        v.fL.set (fc, p.reso, p.drive); v.fR.set (fc, p.reso, p.drive);
    }

    // mehiläisen laji: indeksistä laskettu kiinteä järjestys, joten Sekoitus lisää lajin 2 yksilöitä tasaisesti
    int speciesOf (const Bee& b) const
    {
        const double h = std::fmod ((double) b.idx * 0.6180339887 + 0.31, 1.0);
        const int s = h < (double) p.mix ? p.species2 : p.species1;
        return std::clamp (s, 0, kSpecies - 1);
    }

    Params p;
    double fs = 48000;
    double gateK = 0.003;
    std::array<Voice, kVoices> voices {};
    std::array<Bee, kBg> bg {};
    uint64_t age = 0;
    int ctl = 0;
    Rng noise;
    kfx::Svf hum1, hum2, hum3;
    double humAm = 0.5, humAmT = 0.5;
    double dcL = 0, dcRight = 0, dcXL = 0, dcXR = 0, dcR = 0.9995;
    int ctlStep = kCtl, humCounter = 0;
    unsigned flockCounter = 0;
    double motionTime = 0, bend = 0, bendTarget = 0, wheel = 0, wheelTarget = 0;
    double positionK = 0.002, wetK = 0.002, densityK = 0.001, humK = 0.00005, flutterK = 0.02, pitchK = 0.01;
    double hiveNow = 0, instrumentNow = 0, flockNow = 0, syncNow = 0, cavityNow = 0, wingsNow = 0, emergenceNow = 0;
    double muistiOrbit = 0, orbitSin = 0, orbitCos = 1, muistiSavel = 0, savelKerroin = 1;   // control (): koko parven yhteiset luvut
    bool pedal = false, crossWorking=false;
    unsigned replies = 0, alarms = 0, transmittedAlarms = 0;
    std::array<kfx::Svf, 4> cavityL {}, cavityR {};
    double coeff (double seconds) const { return -std::expm1 (-1.0 / (seconds * fs)); }
    static double cavity (std::array<kfx::Svf, 4>& modes, double x)
    {
        double sum = 0;
        for (auto& f : modes)
        {
            double bp, hp;
            f.tick (x, bp, hp);
            sum += bp * f.k;
        }
        return sum * 0.53;
    }
    kfx::Spring spring;

    struct V3 { double x, y, z; };
    // parvi: sisällä kuulijan ympärillä, vieressä edessä
    double swarmRadius() const { return 0.25 + 2.5 * p.distance; }
    V3 swarmCentre() const { return { 0.0, (1.0 - p.inside) * (0.4 + 1.4 * p.distance), 0.0 }; }
    double hiveRadius() const { return 0.3 + 1.5 * p.inside; }
    V3 hiveCentre() const { return { 0.0, (1.0 - p.inside) * 1.6, -0.2 * (1.0 - p.inside) }; }

    void initBee (Bee& b, uint32_t seed)
    {
        b = Bee {};
        b.rng.s = seed;
        b.lifeRng.s = seed ^ 0xA341316Cu;
        if (b.lifeRng.s == 0) b.lifeRng.s = 1;
        b.temperament = 0.15 + 0.7 * b.lifeRng.uni();
        b.ph = b.rng.uni();
        b.amK = 0.002 + 0.01 * b.rng.uni();
    }

    void placeAround (Bee& b, V3 c, double r, bool still)
    {
        // satunnainen piste pallonkuoren sisältä (litistetty pystysuunnassa)
        double x, y, z;
        do { x = b.rng.bi(); y = b.rng.bi(); z = b.rng.bi(); } while (x * x + y * y + z * z > 1.0);
        b.x = c.x + r * x; b.y = c.y + r * y; b.z = c.z + 0.5 * r * z;
        b.vx = b.vy = b.vz = 0;
        if (! still) { b.vx = -x * 2.0; b.vy = -y * 2.0; }
        b.tx = b.x; b.ty = b.y; b.tz = b.z;
        b.prevDist = std::sqrt (b.x * b.x + b.y * b.y + b.z * b.z); b.fx = b.x; b.fy = b.y; b.fz = b.z;
    }

    // ohjausnopeudella: lento, vire, tilaäänen kertoimet
    void control (Bee& b, int note, bool background)
    {
        const double dt = ctlStep / fs;
        const double m = background ? 0.0 : instrumentNow;
        const double life = emergenceNow * b.alarm;
        const double ang = std::clamp ((double) p.anger + 0.48 * life, 0.0, 1.0);
        const int species = speciesOf (b);
        if (species != b.sp)
        {
            b.patN = b.patStep = b.patLeft = b.reply = 0;
            b.glide = 0; b.wasCaller = b.listenQueen = false; b.sp = species;
        }
        const Species& sp = speciesTable()[(size_t) b.sp];
        V3 c = background ? hiveCentre() : swarmCentre();
        double R = background ? hiveRadius() : swarmRadius();
        if (sp.near > 0.0 && ! background)
        {   // hyttynen hakeutuu korvan juureen
            c = { c.x * (1.0 - sp.near), c.y + (0.25 - c.y) * sp.near, c.z * (1.0 - sp.near) };
            R *= 1.0 - 0.6 * sp.near;
        }
        // Parven yhteinen kaarteleva lentorata liikuttaa paikallista reittipistepilveä.
        const double social = flockNow * (1.0 - m) * (background ? 0.35 : 1.0);
        const double orbit = motionTime * (0.55 + 1.5 * p.flight);
        if (orbit != muistiOrbit) { muistiOrbit = orbit; orbitSin = std::sin (orbit); orbitCos = std::cos (orbit * 1.13); }   // sama koko parvelle
        c.x += social * R * 0.84 * orbitSin;
        c.y += social * R * 0.62 * orbitCos;
        const bool landed = pattern (b, sp, m);

        // --- lento: kohti satunnaista reittipistettä, vihaisena nopeammin ja syöksyjä
        if (--b.wpN <= 0 || ((b.x - b.tx) * (b.x - b.tx) + (b.y - b.ty) * (b.y - b.ty) < 0.01))
        {
            b.diving = false;
            if (! background && ang > 0.05 && b.rng.uni() < 0.04 * ang * ang)
            {
                // syöksy kohti päätä (ohi korvan)
                const double a = b.rng.uni() * 2.0 * kPi;
                b.tx = 0.12 * std::cos (a); b.ty = 0.12 * std::sin (a); b.tz = 0.05 * b.rng.bi();
                b.diving = true;
            }
            else
            {
                double x, y, z;
                do { x = b.rng.bi(); y = b.rng.bi(); z = b.rng.bi(); } while (x * x + y * y + z * z > 1.0);
                b.tx = c.x + R * x; b.ty = c.y + R * y; b.tz = c.z + 0.5 * R * z;
            }
            b.wpN = (int) ((0.3 + 1.5 * b.rng.uni()) * fs / ctlStep);
        }
        const double vmax = (0.4 + 3.0 * p.flight) * (1.0 + 2.0 * ang) * (b.diving ? 2.5 : 1.0) * (background ? 0.5 : 1.0) * sp.speed;
        double dx = b.tx - b.x, dy = b.ty - b.y, dz = b.tz - b.z;
        const double dl = std::max (1e-6, std::sqrt (dx * dx + dy * dy + dz * dz));
        const double spd = std::min (vmax, dl * 4.0);
        const double steer = std::min (1.0, dt * (2.0 + 4.0 * ang + 3.0 * p.flight));
        const double er = sp.erratic;
        b.vx += (dx / dl * spd - b.vx) * steer + b.rng.bi() * vmax * 0.6 * dt * 10.0 * er;
        b.vy += (dy / dl * spd - b.vy) * steer + b.rng.bi() * vmax * 0.6 * dt * 10.0 * er;
        b.vz += (dz / dl * spd - b.vz) * steer + b.rng.bi() * vmax * 0.3 * dt * 10.0 * er;
        b.vx += b.ax * dt * social; b.vy += b.ay * dt * social; b.vz += b.az * dt * social;
        const double speed = std::sqrt (b.vx*b.vx + b.vy*b.vy + b.vz*b.vz);
        if (speed > vmax * 1.4) { const double g = vmax * 1.4 / speed; b.vx *= g; b.vy *= g; b.vz *= g; }
        const double move = (1.0 - m) * (landed ? 0.0 : 1.0);   // instrumentissa liike pysähtyy, laskeutunut kärpänen istuu
        b.x += b.vx * dt * move; b.y += b.vy * dt * move; b.z += b.vz * dt * move;
        // instrumentin paikat: kaari edessä 1,5 m:ssä
        const double az = b.sawDet * 1.1 * p.width;
        const double fx = m != 0 ? 1.5 * std::sin (az) : 0, fy = m != 0 ? 1.5 * std::cos (az) : 0;
        double px = b.x + (fx - b.x) * m, py = b.y + (fy - b.y) * m, pz = b.z * (1.0 - m);
        // ei pään sisään
        double dist = std::sqrt (px * px + py * py + pz * pz);
        if (dist < 0.1) { const double k = 0.1 / std::max (1e-6, dist); px *= k; py *= k; pz *= k; dist = 0.1; }
        b.fx = px; b.fy = py; b.fz = pz;   // lentotila ei muutu instrumenttikaaren vuoksi

        // doppler: säteittäinen nopeus
        const double vr = (px * b.vx + py * b.vy + pz * b.vz) / std::max (0.1, dist)
                        * (landed ? 0.0 : 1.0);
        b.prevDist = dist;
        b.doppler += (343.0 / std::clamp (343.0 + vr, 250.0, 450.0) - b.doppler) * 0.3;

        // --- vire
        if (--b.jitN <= 0) { b.jitT = b.rng.bi(); b.jitN = (int) ((0.05 + 0.3 * b.rng.uni()) * fs / ctlStep); }
        b.jit += (b.jitT - b.jit) * (0.05 + 0.2 * ang);
        const double savel = background ? p.tune / 12.0 : (note + p.tune + bend - 69.0) / 12.0;
        if (savel != muistiSavel) { muistiSavel = savel; savelKerroin = std::pow (2.0, savel); }      // sama koko parvelle
        const double f0 = (background ? 230.0 : 440.0) * savelKerroin;
        const double hiveOct = b.octDev * (0.05 + 0.3 * p.detune) + ang * 0.3 + b.jit * (0.015 + 0.05 * ang) * sp.jitter;
        const double sawOct = b.sawDet * p.detune * 0.9 / 12.0 + ang * 0.004 * b.jit + 0.009 * life * (b.temperament - 0.45);
        // lajin vire: pesässä luonnollinen, instrumentissa pyöristettynä oktaaveihin (pysyy sävelessä)
        double spOct = (1.0 - m) * sp.oct + m * std::round (sp.oct);
        if (sp.pattern == 2) spOct += b.glide - ((b.idx & 1) ? 0.35 * (1.0 - m) : 0.0);   // kvaakkija matalampi
        const double oct = (1.0 - m) * hiveOct + m * sawOct + spOct;
        const double f = f0 * std::pow (2.0, oct) * (1.0 + (1.0 - m) * (b.doppler - 1.0));
        b.inc = std::clamp (f / fs, 1e-7, 0.45);
        // Lajin vaihto ja aaltomuodon morfi eivät vaihda painoja yhdellä näytteellä.
        b.sawT = ((1-m)*sp.saw + m*(1-0.7*sp.sine)) * sp.gain;
        b.pulseT = ((1-m)*sp.pulse + 0.16 * m * life + 0.22 * b.crossColour) * sp.gain;
        b.sineT = ((1-m)*sp.sine + m*0.9*sp.sine) * sp.gain;

        // lepatus: amplitudi hyppii satunnaisesti (siivet, lentoasento)
        if (b.rng.uni() < (0.03 + 0.15 * ang) * (1.0 - m) * sp.flutter) b.amT = 0.35 + 0.65 * b.rng.uni();
        b.amT += (1.0 - b.amT) * 0.01 * m;
        b.amK = flutterK;

        // --- tilaääni
        // 1/r suhteessa parven tyypilliseen etäisyyteen: ohilennot erottuvat, mutta kokonaistaso pysyy
        const double cd = std::sqrt (c.x * c.x + c.y * c.y + c.z * c.z);
        const double typ = (1.0 - m) * std::max (0.25, cd + 0.6 * R) + m * 1.5;
        const double gDist = std::min (3.0, typ / std::max (0.1, dist)) * 0.8;
        const double bright = 0.15 + 0.85 * p.bright;
        double fc = (1200.0 + 15000.0 * std::min (1.0, bright * bright + 0.4 * life)) / (1.0 + 0.35 * dist) * (1.0 - 0.55 * p.inside) * (background ? 0.35 : 1.0) * sp.tone;
        b.airA = 1.0 - std::exp (-2.0 * kPi * std::min (fc, 0.45 * fs) / fs);
        const double lat = std::clamp (px / dist, -1.0, 1.0);      // sivusuunta: -1 vasen .. +1 oikea
        if (p.binaural)
        {
            const double theta = std::asin (lat);
            const double itd = std::min ((double) kDelay - 2, 0.0875 / 343.0 * (std::abs (theta) + std::sin (std::abs (theta))) * fs);   // Woodworth
            b.tdL = lat > 0 ? itd : 0.0;
            b.tdR = lat < 0 ? itd : 0.0;
            const double sh = std::abs (lat);
            const double farG = 1.0 - 0.5 * sh, nearG = 1.0 + 0.2 * sh;
            const double back = py < 0 ? 0.6 : 1.0;                    // takaa tumma
            const double fNear = std::min (0.45 * fs, 16000.0 * back), fFar = std::min (0.45 * fs, (900.0 + 14000.0 * (1.0 - sh) * (1.0 - sh)) * back);
            const double aNear = 1.0 - std::exp (-2.0 * kPi * fNear / fs), aFar = 1.0 - std::exp (-2.0 * kPi * fFar / fs);
            b.tgL = gDist * (lat > 0 ? farG : nearG) * 0.7;
            b.tgR = gDist * (lat > 0 ? nearG : farG) * 0.7;
            b.aL = lat > 0 ? aFar : aNear;
            b.aR = lat > 0 ? aNear : aFar;
        }
        else
        {
            const double pan = std::clamp (lat * p.width, -1.0, 1.0);
            b.tgL = gDist * std::sqrt (0.5 * (1.0 - pan));
            b.tgR = gDist * std::sqrt (0.5 * (1.0 + pan));
            b.tdL = b.tdR = 0;
            b.aL = b.aR = 1.0;
        }
    }

    // Kuviot ohjausnopeudella. Palauttaa true, kun kärpänen istuu paikallaan.
    // Lajilla 0 (jatkuva) ei kuluteta satunnaislukuja, joten vanhat soundit pysyvät ennallaan.
    bool pattern (Bee& b, const Species& sp, double m)
    {
        if (sp.pattern == 0) { b.gateT = 1.0; return false; }
        const double tick = fs / ctlStep;                        // ohjausaskelia sekunnissa
        auto secs = [&] (double lo, double hi) { return std::max (1, (int) ((lo + (hi - lo) * b.rng.uni()) * tick)); };
        double g = 1.0;
        bool landed = false;
        if (sp.pattern == 1)
        {   // kärpänen: lentää, laskeutuu hetkeksi (hiljenee ja istuu), lähtee taas
            if (b.patN > 0) --b.patN;
            else if (b.patStep == 0) { if (b.rng.uni() < 1.0 / (3.5 * tick)) { b.patStep = 1; b.patN = secs (0.25, 1.6); } }
            else { b.patStep = 0; b.patN = secs (0.8, 2.0); }
            g = b.patStep == 1 ? 0.0 : 1.0;
            landed = b.patStep == 1;
        }
        else
        {   // kuningatar: tooter = pitkä tööt + lyhyiden töötien sarja + tauko; kvaakkija (pariton) vastaa lyhyin kvaakuin
            const bool quack = (b.idx & 1) != 0;
            enum { start = 0, longOn = 1, gap1 = 2, shortOn = 3, gap = 4, rest = 5 };
            auto beginSeries = [&] { b.patLeft = quack ? 6 + (int) (6 * b.rng.uni()) : 3 + (int) (6 * b.rng.uni()); };
            // Parven viesti voi katkaista levon, ei kesken olevaa vastausta.
            if (quack && (b.patStep == start || b.patStep == rest))
            {
                if (b.reply > 0)
                {
                    if (--b.reply == 0)
                    {
                        b.patStep = shortOn; b.patN = secs (0.05, 0.09); beginSeries(); ++replies;
                    }
                    else { b.gateT = m; return false; }
                }
                else if (b.listenQueen) { b.gateT = m; return false; }
            }
            if (b.patN > 0) --b.patN;
            else switch (b.patStep)
            {
                case start:
                    if (quack) { b.patStep = rest; b.patN = secs (0.6, 2.0); }
                    else { b.patStep = longOn; b.patN = secs (0.7, 1.2); b.glide = -0.03; }
                    break;
                case longOn: b.patStep = gap1; b.patN = secs (0.1, 0.15); break;
                case gap1:   b.patStep = shortOn; b.patN = secs (0.18, 0.26); b.glide = -0.02; beginSeries(); break;
                case shortOn: b.patStep = gap; b.patN = quack ? secs (0.05, 0.08) : secs (0.08, 0.13); break;
                case gap:
                    if (--b.patLeft > 0) { b.patStep = shortOn; b.patN = quack ? secs (0.05, 0.09) : secs (0.18, 0.26); b.glide = -0.02; }
                    else { b.patStep = rest; b.patN = secs (1.2, 3.5); }
                    break;
                default:  // lepo päättyy
                    if (quack) { b.patStep = shortOn; b.patN = secs (0.05, 0.09); beginSeries(); }
                    else { b.patStep = longOn; b.patN = secs (0.7, 1.2); b.glide = -0.03; }
                    break;
            }
            g = (b.patStep == longOn || b.patStep == shortOn) ? 1.0 : 0.0;
            b.glide += (0.05 - b.glide) * 0.004;                // tööt nousee hieman loppua kohti
        }
        b.gateT = g + (1.0 - g) * m;                          // instrumentin puolella kuvio sulautuu jatkuvaksi
        return landed && m < 0.5;
    }

    // 0.3.1: yhteinen paikallinen verkko. Vain topologia ja hitaat tilat ~375 Hz;
    // vaihe-erot itsessään arvioidaan tuoreista vaiheista jokaisella ohjausaskeleella.
    template <size_t N>
    void updateLife (std::array<Bee,N>& bees, int count, bool background)
    {
        const double dt = 8.0 * ctlStep / fs;
        const double e = emergenceNow;
        std::array<double,N> alarmsBefore {};
        for (int i=0;i<count;++i) alarmsBefore[(size_t)i] = bees[(size_t)i].alarm;
        const double radius = 0.65 + 1.3 * p.distance + 0.45 * p.flock;
        const double r2 = radius * radius;
        // Lentotila on olemassa myös instrumentin puolella; lisäksi siellä läheinen vire luo naapuruutta.
        const double m = background ? 0.0 : instrumentNow;
        for (size_t i=0;i<N;++i)
        {
            auto& b=bees[i];
            b.links.fill (0); b.linkWeight=0;
            if (i >= (size_t)count || e < 1e-5)
            {
                b.excited=false; b.spark=false;
                b.alarm *= std::exp (-dt/0.18); b.fatigue *= std::exp (-dt/4.0); b.lifeTime=motionTime;
                if(b.alarm<1e-5)b.alarm=0;
                if(b.fatigue<1e-5)b.fatigue=0;
                continue;
            }
            double mean=0, maxAlarm=0, mass=0;
            for (int j=0;j<count;++j) if ((size_t)j != i)
            {
                const auto& o=bees[(size_t)j];
                const double dx=o.x-b.x,dy=o.y-b.y,dz=o.z-b.z;
                const double ds=(dx*dx+dy*dy+dz*dz)/r2;
                const double distW=1.0/((1+ds)*(1+ds));
                // Läheiset vireet kytkeytyvät myös, kun näkyvä lento on pysäytetty.
                const double diff=(b.sawDet-o.sawDet)*4.0;
                const double w=(1.0-0.65*m)*distW + 0.65*m/(1.0+diff*diff);
                const double contact=w*std::clamp (o.presence,0.0,1.0);
                // Kokeelliset lajien signaaliroolit: ampiainen/herhiläinen vahvistavat, kimalainen hillitsee.
                const double signalGain=o.sp==2 ? 1.25 : o.sp==3 ? 1.12 : o.sp==1 ? 0.65 : 1.0;
                const double other=std::min(1.0,alarmsBefore[(size_t)j]*signalGain);
                mean += contact*other; mass+=contact;
                maxAlarm=std::max (maxAlarm,other*std::sqrt(contact));
                if (b.sp != o.sp) continue;  // vaiheviritys vain sama laji
                // Yksilöillä on kaksi lievää vaihepreferenssiä, mutta naapuruus muuttuu lennossa.
                // Korkea Ilmiöt heikentää eri preferenssien vetovoimaa ja voi kääntää sen hylkiväksi.
                const bool unlike = ((b.idx ^ o.idx)&1)!=0;
                const double sign = unlike ? (1.0 - 1.85*e) : 1.0;
                const float link=(float)(contact*sign);
                b.links[(size_t)j]=link; b.linkWeight+=std::abs(link);
            }
            // Kiihtyminen neljällä aikaskaalalla: ärsyke -> nopea nousu -> väsyminen -> hidas palautuminen.
            const double neighbour = 0.45*mean/std::max(0.01,mass)+0.75*maxAlarm;
            const double stimulus = neighbour * (0.55 + 0.85*p.flock) * e;
            const double role = b.sp==1 ? 0.07 : b.sp==2 ? -0.06 : 0.0;
            const double threshold = 0.29 + 0.21*(1.0-b.temperament) + 0.23*b.fatigue - 0.18*p.anger + role;
            const double recoveryLimit=0.25 + 0.12*p.anger;
            const bool spontaneous=b.lifeRng.uni() < dt*e*(0.012+0.12*p.anger)*(0.5+b.temperament);
            if (b.excited && b.fatigue > 0.65 - 0.08*b.temperament) b.excited=false;
            if (!b.excited && b.fatigue < recoveryLimit &&
                (b.spark || spontaneous || stimulus > threshold))
            {
                b.excited=true; ++alarms;
                if (!b.spark && !spontaneous && stimulus > threshold) ++transmittedAlarms;
            }
            b.spark=false;
            b.alarm += ((b.excited?1.0:0.0)-b.alarm) * std::min(1.0,dt/(b.excited?0.065:0.24));
            b.fatigue += ((b.excited?1.0:0.0)-b.fatigue)*std::min(1.0,dt/(b.excited?0.7+0.8*b.temperament:3.0+2.0*b.temperament));
            b.alarm=std::clamp(b.alarm,0.0,1.0);b.fatigue=std::clamp(b.fatigue,0.0,1.0);b.lifeTime=motionTime;
        }
    }

    // Pienet kokonaislukusuhteet, riittävän lähellä tasavireistä MIDI-intervallia.
    // m*f_low ~ n*f_high. Ei muuta koskettimien nimellistä virettä.
    static bool harmonicRatio(int semitones, int& m, int& n)
    {
        switch(semitones)
        {
            case 3: m=6;n=5;return true;
            case 4: m=5;n=4;return true;
            case 5: m=4;n=3;return true;
            case 7: m=3;n=2;return true;
            case 9: m=5;n=3;return true;
            case 12:m=2;n=1;return true;
            case 19:m=3;n=1;return true;
            case 24:m=4;n=1;return true;
            default:return false;
        }
    }
    struct HarmonicMean { double c=0,s=0,w=0; };
    // Yhden äänen mehiläisten vaihekulmien kosini ja sini kerrannaisella h; lasketaan kerran ohjausaskelta kohti.
    struct Kulmat { bool valmis=false; std::array<double,kBeesPerVoice> c,s; };
    static const Kulmat& kulmat(Kulmat& k, const Voice& v, int harmonic, int count)
    {
        if(!k.valmis) for(int i=0;i<count;++i)
        {
            const double a=2*kPi*harmonic*v.bees[(size_t)i].ph;
            k.c[(size_t)i]=std::cos(a);k.s[(size_t)i]=std::sin(a);
        }
        k.valmis=true;return k;
    }
    static HarmonicMean harmonicMean(const Voice& v, const Kulmat& q, int species, int count)
    {
        HarmonicMean h;
        for(int i=0;i<count;++i)
        {
            const auto& b=v.bees[(size_t)i];
            if(b.sp!=species) continue;
            const double weight=b.presence*b.gate;
            h.c+=weight*q.c[(size_t)i];h.s+=weight*q.s[(size_t)i];h.w+=weight;
        }
        if(h.w>1e-8){h.c/=h.w;h.s/=h.w;}
        return h;
    }
    // Nuottien osasävelten vaiheiden vetovoima. Vaikutus vähäinen pesässä
    // ja rajoitettu Hz:iin; eri lajeja ei pakoteta toistensa harmonioihin.
    void harmonicInteractions(int count)
    {
        const double strength=activeVoices()>1 ? emergenceNow*std::clamp(syncNow+0.75*wheel,0.0,1.0)*instrumentNow*instrumentNow : 0;
        if(strength < 1e-5)
        {
            // Älä tee raskasta verkkoa off-tilassa. Jäljellä oleva korjaus liukuu nollaan.
            if(!crossWorking) return;
            bool left=false;
            for(auto& v:voices) if(v.active) for(auto& b:v.bees)
            {
                b.crossHz*=0.80;b.crossColour*=0.93;
                if(std::abs(b.crossHz)<1e-8)b.crossHz=0;
                if(b.crossColour<1e-8)b.crossColour=0;
                left|=b.crossHz!=0 || b.crossColour!=0;
            }
            crossWorking=left;return;
        }
        crossWorking=true;
        std::array<std::array<double,kBeesPerVoice>,kVoices> pull {}, colour {}, norm {};
        std::array<std::array<Kulmat,7>,kVoices> muisti;      // kerrannaiset 1..6, ks. harmonicRatio
        for(int i=0;i<kVoices;++i) for(int j=i+1;j<kVoices;++j)
        {
            const auto& x=voices[(size_t)i];const auto& y=voices[(size_t)j];
            if(!x.active || !y.active)continue;
            int a=0,b=0;
            if(!harmonicRatio(std::abs(y.note-x.note),a,b))continue;
            if(x.note>y.note)std::swap(a,b);
            for(int sp=0;sp<kSpecies;++sp)
            {
                if(sp!=p.species1 && sp!=p.species2)continue;
                const auto& qx=kulmat(muisti[(size_t)i][(size_t)a],x,a,count); const auto& qy=kulmat(muisti[(size_t)j][(size_t)b],y,b,count);
                const auto hx=harmonicMean(x,qx,sp,count), hy=harmonicMean(y,qy,sp,count);
                if(hx.w<1e-5 || hy.w<1e-5)continue;
                auto apply=[&](int vi,const Voice& v,int h,const Kulmat& q,const HarmonicMean& other)
                {
                    for(int k=0;k<count;++k)
                    {
                        const auto& bee=v.bees[(size_t)k];if(bee.sp!=sp)continue;
                        const double c=q.c[(size_t)k],s=q.s[(size_t)k];
                        const double maxHz=std::min(18.0,bee.inc*fs*0.075);
                        pull[(size_t)vi][(size_t)k] += maxHz*(other.s*c-other.c*s)/h;
                        colour[(size_t)vi][(size_t)k] += std::max(0.0,other.c*c+other.s*s);
                        norm[(size_t)vi][(size_t)k] += 1.0;
                    }
                };
                apply(i,x,a,qx,hy); apply(j,y,b,qy,hx);
            }
        }
        for(int i=0;i<kVoices;++i)if(voices[(size_t)i].active)
            for(int k=0;k<kBeesPerVoice;++k)
            {
                auto& b=voices[(size_t)i].bees[(size_t)k];
                const double div=std::max(1.0,norm[(size_t)i][(size_t)k]);
                b.crossHz += 0.20*(strength*pull[(size_t)i][(size_t)k]/div-b.crossHz);
                b.crossColour += 0.035*(strength*colour[(size_t)i][(size_t)k]/div-b.crossColour);
            }
    }

    // Kaikki jäsenet luetaan samasta ohjaushetkestä. Vaiheiden keskiarvo lasketaan lajikohtaisesti,
    // jotta kahta eri lentotaajuutta ei yritetä pakottaa samaan vireeseen.
    template <size_t N>
    void collective (std::array<Bee, N>& bees, int count, bool background, bool neighbours)
    {
        const double m = background ? 0.0 : instrumentNow;
        const double social = flockNow * (1.0 - m);
        const double lock = std::clamp (syncNow + 0.75 * wheel, 0.0, 1.0) * (background ? 0.0 : 1.0);
        std::array<double, kSpecies> c {}, s {}, weights {};
        std::array<double,N> phaseC {}, phaseS {};
        const double e=emergenceNow;
        if(neighbours)
        {
            bool lifeNeeded=e>1e-5 || p.emergence>0;
            if(!lifeNeeded)for(const auto& b:bees)if(b.excited || b.alarm>1e-5 || b.fatigue>1e-5)
                {lifeNeeded=true;break;}
            if(lifeNeeded)updateLife(bees,count,background);
        }
        if (lock > 1e-5)
            for (int i = 0; i < count; ++i)
            {
                const auto& b = bees[(size_t) i];
                const size_t sp = (size_t) b.sp;
                const double a = 2 * kPi * b.ph;
                const double cx=std::cos(a), sy=std::sin(a);
                phaseC[(size_t)i]=cx; phaseS[(size_t)i]=sy;
                c[sp] += cx; s[sp] += sy; weights[sp] += 1.0;
            }
        bool call = false, hasCaller = false;
        for (int i = 0; i < count; ++i)
        {
            auto& b = bees[(size_t) i];
            hasCaller |= b.sp == 6 && (b.idx & 1) == 0;
            const bool caller = b.sp == 6 && (b.idx & 1) == 0 && b.patStep == 1;
            if (b.wasCaller && ! caller && b.sp == 6 && b.patStep == 2) call = true;
            b.wasCaller = caller;
        }
        for (int i = 0; i < count; ++i)
            bees[(size_t) i].listenQueen = hasCaller && social > 0.60;
        if (call && social > 0.01)
            for (int i = 0; i < count; ++i)
            {
                auto& b = bees[(size_t) i];
                if (b.sp == 6 && (b.idx & 1) && (b.patStep == 0 || b.patStep == 5)
                    && b.reply == 0 && b.rng.uni() < social)
                    b.reply = std::max (1, (int) ((0.12 + 0.36 * b.rng.uni()) * fs / ctlStep));
            }
        const double breathing = 0.70 + 0.30 * std::sin (motionTime * 1.9);
        for (size_t i = 0; i < N; ++i)
        {
            auto& b = bees[i];
            const size_t sp = (size_t) b.sp;
            double target = 0, r = 0;
            if (i < (size_t) count && lock > 1e-5 && weights[sp] > 1)
            {
                const double x = c[sp] / weights[sp], y = s[sp] / weights[sp];
                r = std::sqrt (x*x + y*y);
                // Kuramoton sin(naapurin vaihe - oma vaihe), yhteinen vahvuus aaltoilee.
                // Kytkentä enintään muutamia prosentteja taajuudesta; ei vaiheen nollauksia.
                const double hz = std::min (30.0, b.inc * fs * 0.09);
                const double global = y * phaseC[i] - x * phaseS[i];
                target = lock * breathing * hz * global;
                if(e>1e-5 && b.linkWeight>1e-6)
                {
                    const double cx=phaseC[i], sy=phaseS[i];
                    double localC=0,localS=0;
                    for(int j=0;j<count;++j)
                    {
                        const double w=b.links[(size_t)j];
                        localC+=w*phaseC[(size_t)j];localS+=w*phaseS[(size_t)j];
                    }
                    const double local=(localS*cx-localC*sy)/b.linkWeight;
                    // Ison Ilmiöt-arvon jälkeen yleinen vetovoima väistyy.
                    const double blend=e*(0.86+0.13*p.flock);
                    target=lock*hz*((1.0-blend)*breathing*global+blend*local*(0.82-0.28*b.fatigue));
                }
            }
            b.pullHz += 0.24 * (target - b.pullHz);
            if (std::abs (b.pullHz) < 1e-8) b.pullHz = 0;
            b.coherence = r;
            // Koherentin summan lisävahvistusta hillitään, täysin synkroninen parvi ei räjähdä.
            const double trim = 1.0 / std::sqrt (1.0 + lock * std::max (0.0, weights[sp] * r*r - 1.0));
            b.syncTrim += 0.07 * (trim - b.syncTrim);
            if (! neighbours) continue;
            b.ax = b.ay = b.az = 0;
            if (i >= (size_t) count || social <= 1e-5) continue;
            double nearN = 0;
            const double radius = 0.65 + 0.8 * p.distance;
            for (int j = 0; j < count; ++j)
            {
                if ((size_t) j == i) continue;
                const auto& o = bees[(size_t) j];
                const double dx = o.x-b.x, dy = o.y-b.y, dz = o.z-b.z;
                const double d2 = dx*dx + dy*dy + dz*dz;
                if (d2 >= radius*radius) continue;
                const double w = 1 - d2 / (radius*radius);
                const double repel = d2 < 0.055 ? 0.065 / std::max (0.009, d2) : 0;
                b.ax += w * (1.7*dx + 1.8*(o.vx-b.vx) - repel*dx);
                b.ay += w * (1.7*dy + 1.8*(o.vy-b.vy) - repel*dy);
                b.az += w * (1.7*dz + 1.8*(o.vz-b.vz) - repel*dz);
                nearN += w;
            }
            const double norm = 1.0 / std::max (1.0, nearN);
            b.ax = std::clamp (b.ax*norm, -12.0, 12.0);
            b.ay = std::clamp (b.ay*norm, -12.0, 12.0);
            b.az = std::clamp (b.az*norm, -8.0, 8.0);
        }
    }

    void beeTick (Bee& b, double& l, double& r, bool background, double presence, double instrument, double wings, double emergence)
    {
        // surina: saha + kapea pulssi (pesässä pulssimaisempi), polyBLEP
        if (b.smoothInc <= 0) b.smoothInc = b.inc;
        b.smoothInc += (b.inc - b.smoothInc) * pitchK;
        const double dt = std::clamp (b.smoothInc + (b.pullHz + b.crossHz) / fs, 1e-7, 0.45);
        b.ph += dt; if (b.ph >= 1.0) b.ph -= 1.0;
        double saw = 2.0 * b.ph - 1.0 - polyBlep (b.ph, dt);
        double ph2 = b.ph + 0.7; if (ph2 >= 1.0) ph2 -= 1.0;
        const double pulse = saw - (2.0 * ph2 - 1.0 - polyBlep (ph2, dt));   // pulssi 30 %
        const double m = background ? 0.0 : instrument;
        b.sawMix += (b.sawT - b.sawMix) * positionK;
        b.pulseMix += (b.pulseT - b.pulseMix) * positionK;
        b.sineMix += (b.sineT - b.sineMix) * positionK;
        const double t = 2.0 * b.ph - 1.0;
        const double sine = -4.0 * t * (1.0 - std::abs (t));
        double s = saw*b.sawMix + pulse*b.pulseMix + sine*b.sineMix;
        b.gate += (b.gateT - b.gate) * gateK;
        // Kaksi erikokoista siiveniskua jaksoa kohti. Käytetään BLEP-korjattuja pulssieroja.
        // Taajuus ja väri ovat kokeellisia, eivät mitatusta hyönteisaineistosta.
        if (wings > 1e-5)
        {
            const double amount = wings * (1.0 - 0.65 * m);
            const double w = std::clamp (0.12 + 0.065 * b.jit + 0.016 * b.sp, 0.045, 0.32);
            double a = b.ph + (0.46 + 0.045 * b.jit); if (a >= 1) a -= 1;
            double z = a + 1 - w; if (z >= 1) z -= 1;
            const double wing = 2.0 * (a - z) - polyBlep (a, dt) + polyBlep (z, dt);
            s = (1.0 - 0.28 * amount) * s + 0.56 * amount * wing;
        }
        b.am += (b.amT - b.am) * b.amK;
        b.alarmAudio += (emergence * b.alarm - b.alarmAudio) * positionK;
        s *= b.gate * b.am * b.syncTrim * presence * (1.0 + 0.28 * b.alarmAudio);
        b.air += b.airA * (s - b.air);
        s = b.air;
        // liukuvat vahvistukset ja viiveet (ei naksahduksia)
        b.gL += (b.tgL - b.gL) * positionK; b.gR += (b.tgR - b.gR) * positionK;
        b.dL += (b.tdL - b.dL) * positionK; b.dR += (b.tdR - b.dR) * positionK;
        b.buf[(size_t) b.w] = (float) s;
        const double sl = b.dL > 0.01 ? lueViive (b, b.dL) : s, sr = b.dR > 0.01 ? lueViive (b, b.dR) : s;
        if (++b.w >= kDelay) b.w = 0;
        b.lpL += b.aL * (sl - b.lpL); b.lpR += b.aR * (sr - b.lpR);
        l += b.lpL * b.gL; r += b.lpR * b.gR;
    }

    using Lohko = std::array<double, kLohko>;
    // Yhden nuotin parvi, suodin ja verhot lohkon yli
    void aani (Voice& v, const Ohjaus& o, int len, int dens, double kA, double kR, double fAinc, double fDk, double fRk, double wetT, Lohko& l, Lohko& r)
    {
        Lohko env, vl {}, vr {}, energy {};
        for (int i = 0; i < len; ++i)
        {
            if (v.gate) v.env += (1.0 - v.env) * kA;
            else { v.env -= v.env * kR; if (v.env < 1e-5) { v.active = false; len = i; break; } }
            env[(size_t) i] = v.env;
        }
        for (int b = 0; b < kBeesPerVoice; ++b)
        {
            auto& bee = v.bees[(size_t) b];
            const double target = b < dens ? 1.0 : 0.0;
            if (target == 0 && bee.presence == 0) continue;
            if (target == 1.0 && bee.presence == 1.0)
            {
                const bool pari = b + 1 < dens && v.bees[(size_t) b + 1].presence == 1.0;
                for (int i = 0; i < len; ++i) energy[(size_t) i] += 1.0;
                if (pari)
                {
                    for (int i = 0; i < len; ++i) energy[(size_t) i] += 1.0;
                    beePari (bee, v.bees[(size_t) b + 1], vl, vr, o, len, false);
                    ++b;
                }
                else for (int i = 0; i < len; ++i) tick1 (bee, vl, vr, o, i, false, 1.0);
                continue;
            }
            for (int i = 0; i < len; ++i)        // saapuva tai poistuva mehiläinen
            {
                bee.presence += (target - bee.presence) * densityK;
                if (target == 0 && bee.presence < 1e-5) { bee.presence = 0; break; }
                if (std::abs (target - bee.presence) < 1e-5) bee.presence = target;
                energy[(size_t) i] += bee.presence * bee.presence;
                tick1 (bee, vl, vr, o, i, false, bee.presence);
            }
        }
        for (int n = 0; n < len; ++n)
        {
            const auto i = (size_t) n;
            const double beeNorm = 1.0 / std::sqrt (std::max (1.0, energy[i]));
            // suodinverho
            if (! v.gate) v.fEnv -= v.fEnv * fRk;
            else if (v.fStage == 0) { v.fEnv += fAinc; if (v.fEnv >= 1.0) { v.fEnv = 1.0; v.fStage = 1; } }
            else v.fEnv += ((double) p.fSustain - v.fEnv) * fDk;
            // suodin (liukuu päälle ja pois, ettei naksahda)
            if (v.wet != wetT)
            {
                if (v.wet == 0.0) { v.fL.reset(); v.fR.reset(); updateFilter (v); }
                v.wet += (wetT - v.wet) * wetK;
                if (std::abs (v.wet - wetT) < 1e-4) v.wet = wetT;
            }
            if (v.wet > 0.0)
            {
                if ((++v.fCtl & 3) == 0) updateFilter (v);     // cutoff päivitetään 4 näytteen välein
                // suotimen sisääntulo normitetaan parven koon mukaan, jotta Ajo käyttäytyy samoin tiheydestä riippumatta
                const double fl = v.fL.process ((float) (vl[i] * beeNorm)) / beeNorm, fr = v.fR.process ((float) (vr[i] * beeNorm)) / beeNorm;
                vl[i] += (fl - vl[i]) * v.wet; vr[i] += (fr - vr[i]) * v.wet;
            }
            const double g = env[i] * (0.35 + 0.65 * v.vel) * beeNorm * (1.0 + 1.2 * o.instrument[i]);
            l[i] += vl[i] * g; r[i] += vr[i] * g;
        }
    }
    void tausta (const Ohjaus& o, int len, Lohko& l, Lohko& r)
    {
        Lohko hl {}, hr {}; int soi = 0;
        for (int i = 0; i < len; ++i) soi += o.hive[(size_t) i] > 1e-5;
        if (soi == 0) return;
        if (soi == len) for (size_t b = 0; b + 1 < bg.size(); b += 2) beePari (bg[b], bg[b + 1], hl, hr, o, len, true);
        else for (auto& b : bg) for (int i = 0; i < len; ++i) if (o.hive[(size_t) i] > 1e-5) tick1 (b, hl, hr, o, i, true, 1.0);
        for (int n = 0; n < len; ++n)
        {
            const auto i = (size_t) n;
            if (! (o.hive[i] > 1e-5)) continue;
            // pesän humina: kohina kaistanpäästöjen läpi, hidas sykintä
            const double nz = noise.bi();
            double bp1, bp2, bp3, hp;
            hum1.tick (nz, bp1, hp); hum2.tick (nz, bp2, hp); hum3.tick (nz, bp3, hp);
            if (++humCounter >= std::max (1, (int) std::lround (fs / 750.0)))
            {
                humCounter = 0;
                if (noise.uni() < 0.004) humAmT = 0.3 + 0.7 * noise.uni();
            }
            humAm += (humAmT - humAm) * humK;
            const double hum = (bp1 * 1.0 + bp2 * 0.6 + bp3 * 0.25 * (1.0 - p.inside)) * humAm * (0.6 + 0.8 * p.inside);
            const double hg = o.hive[i] * 0.6;
            l[i] += (hl[i] * 0.25 + hum * 0.5) * hg;
            r[i] += (hr[i] * 0.25 + hum * 0.5 * (p.binaural ? 0.97 : 1.0)) * hg;
        }
    }
    void tick1 (Bee& b, Lohko& l, Lohko& r, const Ohjaus& o, int i, bool background, double presence)
    {
        const auto k = (size_t) i;
        beeTick (b, l[k], r[k], background, presence, o.instrument[k], o.wings[k], o.emergence[k]);
    }
#if MH_SSE2
    static __m128d blep2 (__m128d t, __m128d dt)
    {
        const __m128d yksi = _mm_set1_pd (1.0), alku = _mm_cmplt_pd (t, dt), loppu = _mm_cmpgt_pd (t, _mm_sub_pd (yksi, dt));
        if (_mm_movemask_pd (_mm_or_pd (alku, loppu)) == 0) return _mm_setzero_pd();
        const __m128d u = _mm_div_pd (_mm_sub_pd (t, _mm_andnot_pd (alku, yksi)), dt), uu = _mm_mul_pd (u, u);
        const __m128d a = _mm_sub_pd (_mm_sub_pd (_mm_add_pd (u, u), uu), yksi), b = _mm_add_pd (_mm_add_pd (_mm_add_pd (uu, u), u), yksi);
        return _mm_or_pd (_mm_and_pd (alku, a), _mm_and_pd (_mm_andnot_pd (alku, loppu), b));
    }
#endif
    // Kaksi täysin läsnä olevaa mehiläistä koko lohkon yli. Sama lasku kuin beeTick, kun presence = 1.
    void beePari (Bee& x, Bee& y, Lohko& l, Lohko& r, const Ohjaus& o, int len, bool background)
    {
#if MH_SSE2
        for (Bee* b : { &x, &y }) if (b->smoothInc <= 0) b->smoothInc = b->inc;
        const auto k1 = [] (double v) { return _mm_set1_pd (v); };
        const auto hae = [&] (double Bee::* q) { return _mm_set_pd (y.*q, x.*q); };
        const auto pane = [&] (double Bee::* q, __m128d v) { _mm_storel_pd (&(x.*q), v); _mm_storeh_pd (&(y.*q), v); };
        const auto liuku = [] (__m128d& v, __m128d t, __m128d k) { v = _mm_add_pd (v, _mm_mul_pd (_mm_sub_pd (t, v), k)); };
        const __m128d yksi = k1 (1.0), kaksi = k1 (2.0), posK = k1 (positionK), pK = k1 (pitchK), gK = k1 (gateK), itseis = k1 (-0.0);
        const auto kierra = [yksi] (__m128d v) { return _mm_sub_pd (v, _mm_and_pd (_mm_cmpge_pd (v, yksi), yksi)); };
        const __m128d inc = hae (&Bee::inc), veto = _mm_div_pd (_mm_add_pd (hae (&Bee::pullHz), hae (&Bee::crossHz)), k1 (fs));
        const __m128d sawT = hae (&Bee::sawT), pulseT = hae (&Bee::pulseT), sineT = hae (&Bee::sineT), gateT = hae (&Bee::gateT);
        const __m128d amT = hae (&Bee::amT), amK = hae (&Bee::amK), alarm = hae (&Bee::alarm), trim = hae (&Bee::syncTrim), airA = hae (&Bee::airA);
        const __m128d tgL = hae (&Bee::tgL), tgR = hae (&Bee::tgR), tdL = hae (&Bee::tdL), tdR = hae (&Bee::tdR), aL = hae (&Bee::aL), aR = hae (&Bee::aR);
        __m128d sinc = hae (&Bee::smoothInc), ph = hae (&Bee::ph), sawMix = hae (&Bee::sawMix), pulseMix = hae (&Bee::pulseMix), sineMix = hae (&Bee::sineMix);
        __m128d gate = hae (&Bee::gate), am = hae (&Bee::am), alarmAudio = hae (&Bee::alarmAudio), air = hae (&Bee::air);
        __m128d gL = hae (&Bee::gL), gR = hae (&Bee::gR), dL = hae (&Bee::dL), dR = hae (&Bee::dR), lpL = hae (&Bee::lpL), lpR = hae (&Bee::lpR);
        const auto siipi = [] (const Bee& b) { return std::clamp (0.12 + 0.065 * b.jit + 0.016 * b.sp, 0.045, 0.32); };
        const __m128d w = _mm_set_pd (siipi (y), siipi (x)), siipiPh = _mm_set_pd (0.46 + 0.045 * y.jit, 0.46 + 0.045 * x.jit);
        for (int n = 0; n < len; ++n)
        {
            const auto i = (size_t) n;
            liuku (sinc, inc, pK);
            const __m128d dt = _mm_min_pd (_mm_max_pd (_mm_add_pd (sinc, veto), k1 (1e-7)), k1 (0.45));
            ph = kierra (_mm_add_pd (ph, dt));
            const __m128d t = _mm_sub_pd (_mm_mul_pd (kaksi, ph), yksi), saw = _mm_sub_pd (t, blep2 (ph, dt));
            const __m128d ph2 = kierra (_mm_add_pd (ph, k1 (0.7)));
            const __m128d pulse = _mm_sub_pd (saw, _mm_sub_pd (_mm_sub_pd (_mm_mul_pd (kaksi, ph2), yksi), blep2 (ph2, dt)));
            liuku (sawMix, sawT, posK); liuku (pulseMix, pulseT, posK); liuku (sineMix, sineT, posK);
            const __m128d sine = _mm_mul_pd (_mm_mul_pd (k1 (-4.0), t), _mm_sub_pd (yksi, _mm_andnot_pd (itseis, t)));
            __m128d s = _mm_add_pd (_mm_add_pd (_mm_mul_pd (saw, sawMix), _mm_mul_pd (pulse, pulseMix)), _mm_mul_pd (sine, sineMix));
            liuku (gate, gateT, gK);
            if (o.wings[i] > 1e-5)
            {
                const double amount = o.wings[i] * (1.0 - 0.65 * (background ? 0.0 : o.instrument[i]));
                const __m128d a = kierra (_mm_add_pd (ph, siipiPh)), z = kierra (_mm_sub_pd (_mm_add_pd (a, yksi), w));
                const __m128d wing = _mm_add_pd (_mm_sub_pd (_mm_mul_pd (kaksi, _mm_sub_pd (a, z)), blep2 (a, dt)), blep2 (z, dt));
                s = _mm_add_pd (_mm_mul_pd (k1 (1.0 - 0.28 * amount), s), _mm_mul_pd (k1 (0.56 * amount), wing));
            }
            liuku (am, amT, amK);
            liuku (alarmAudio, _mm_mul_pd (k1 (o.emergence[i]), alarm), posK);
            s = _mm_mul_pd (s, _mm_mul_pd (_mm_mul_pd (_mm_mul_pd (gate, am), trim), _mm_add_pd (yksi, _mm_mul_pd (k1 (0.28), alarmAudio))));
            air = _mm_add_pd (air, _mm_mul_pd (airA, _mm_sub_pd (s, air)));
            liuku (gL, tgL, posK); liuku (gR, tgR, posK); liuku (dL, tdL, posK); liuku (dR, tdR, posK);
            alignas (16) double ulos[2]; _mm_store_pd (ulos, air);
            x.buf[(size_t) x.w] = (float) ulos[0]; y.buf[(size_t) y.w] = (float) ulos[1];
            const __m128d sl = viive (x, y, dL, air), sr = viive (x, y, dR, air);
            if (++x.w >= kDelay) x.w = 0;
            if (++y.w >= kDelay) y.w = 0;
            lpL = _mm_add_pd (lpL, _mm_mul_pd (aL, _mm_sub_pd (sl, lpL))); lpR = _mm_add_pd (lpR, _mm_mul_pd (aR, _mm_sub_pd (sr, lpR)));
            _mm_store_pd (ulos, _mm_mul_pd (lpL, gL)); l[i] += ulos[0]; l[i] += ulos[1];
            _mm_store_pd (ulos, _mm_mul_pd (lpR, gR)); r[i] += ulos[0]; r[i] += ulos[1];
        }
        pane (&Bee::smoothInc, sinc); pane (&Bee::ph, ph); pane (&Bee::sawMix, sawMix); pane (&Bee::pulseMix, pulseMix); pane (&Bee::sineMix, sineMix);
        pane (&Bee::gate, gate); pane (&Bee::am, am); pane (&Bee::alarmAudio, alarmAudio); pane (&Bee::air, air);
        pane (&Bee::gL, gL); pane (&Bee::gR, gR); pane (&Bee::dL, dL); pane (&Bee::dR, dR); pane (&Bee::lpL, lpL); pane (&Bee::lpR, lpR);
#else
        for (int i = 0; i < len; ++i) tick1 (x, l, r, o, i, background, 1.0);
        for (int i = 0; i < len; ++i) tick1 (y, l, r, o, i, background, 1.0);
#endif
    }
#if MH_SSE2
    static __m128d viive (const Bee& x, const Bee& y, __m128d d, __m128d suora)
    {
        const int luku = _mm_movemask_pd (_mm_cmpgt_pd (d, _mm_set1_pd (0.01)));
        if (luku == 0) return suora;
        alignas (16) double dd[2], u[2]; _mm_store_pd (dd, d); _mm_store_pd (u, suora);
        if (luku & 1) u[0] = lueViive (x, dd[0]);
        if (luku & 2) u[1] = lueViive (y, dd[1]);
        return _mm_load_pd (u);
    }
#endif
    static double lueViive (const Bee& b, double d)
    {
        double rp = b.w - std::clamp (d, 0.0, (double) kDelay - 2); if (rp < 0) rp += kDelay;
        const int i0 = (int) rp; const double f = rp - i0;
        return b.buf[(size_t) i0] * (1.0 - f) + b.buf[(size_t) ((i0 + 1) % kDelay)] * f;
    }
};
} // namespace mh

