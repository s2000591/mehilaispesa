// Mehiläispesän demot ilman JUCEa:  g++ -O2 -std=c++17 -Ilib/kirjasto/include tools/render.cpp -o render && ./render kansio
#include "../Source/Presets.h"
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>
using namespace mh;

static void wav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb"); if (! f) return;
    auto u32 = [f] (uint32_t v) { std::fwrite (&v, 4, 1, f); }; auto u16 = [f] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    const uint32_t n = (uint32_t) L.size();
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + n * 4); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (2); u32 (sr); u32 (sr * 4); u16 (4); u16 (16); std::fwrite ("data", 1, 4, f); u32 (n * 4);
    for (uint32_t i = 0; i < n; ++i)
        for (float v : { L[i], R[i] }) { int16_t s = (int16_t) std::lround (std::clamp (v, -1.f, 1.f) * 32767); std::fwrite (&s, 2, 1, f); }
    std::fclose (f);
}

struct Ev { double t; int note; float vel; bool on; };
static int fails = 0;

static std::vector<float> scene (const std::string& dir, const std::string& name, const Params& p, const std::vector<Ev>& ev, double secs,
                                 std::vector<float>* Rout = nullptr, bool quiet = false)
{
    const int sr = 48000; Engine e; e.setParams (p); e.prepare (sr);
    const int N = (int) (secs * sr); std::vector<float> L (N), R (N);
    size_t k = 0; int pos = 0;
    auto t0 = std::chrono::steady_clock::now();
    while (pos < N)
    {
        int next = N;
        if (k < ev.size()) next = std::min (N, (int) (ev[k].t * sr));
        while (pos < next) { int n = std::min (64, next - pos); e.render (&L[(size_t) pos], &R[(size_t) pos], n); pos += n; }
        while (k < ev.size() && (int) (ev[k].t * sr) <= pos) { if (ev[k].on) e.noteOn (ev[k].note, ev[k].vel); else e.noteOff (ev[k].note); ++k; }
    }
    const double cpu = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / secs * 100;
    double rms = 0; float pk = 0; bool fin = true;
    for (int i = 0; i < N; ++i) { rms += L[(size_t) i] * L[(size_t) i]; pk = std::max (pk, std::abs (L[(size_t) i])); fin &= std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]); }
    rms = std::sqrt (rms / N);
    const bool ok = fin && rms > 0.01 && pk < (name == "99_stressi" ? 3.0f : 1.0f);
    if (! ok) ++fails;
    if (! quiet) std::printf ("%s %-26s rms %.3f  huippu %.2f  cpu %.1f %%\n", ok ? "  ok  " : "  FAIL", name.c_str(), rms, pk, cpu);
    if (! dir.empty()) wav (dir + "/" + name + ".wav", L, R, sr);
    if (Rout) *Rout = R;
    return L;
}

static std::vector<Ev> chord (std::vector<int> notes, double on, double off)
{ std::vector<Ev> ev; for (int n : notes) { ev.push_back ({ on, n, 0.8f, true }); ev.push_back ({ off, n, 0, false }); } return ev; }

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : "";
    const auto& ps = presets();
    for (size_t i = 0; i < ps.size(); ++i)
    {
        char name[64]; std::snprintf (name, 64, "%02d_%s", (int) i, ps[i].file);
        std::vector<Ev> ev;
        if (ps[i].p.instrument > 0.6f)
        {   // soitettava: sointukulku
            ev = chord ({ 45, 52, 57, 60 }, 0.05, 2.4);
            auto b = chord ({ 43, 50, 55, 62 }, 2.5, 4.8); ev.insert (ev.end(), b.begin(), b.end());
        }
        else ev = chord ({ 57 }, 0.05, 6.0);
        scene (dir, name, ps[i].p, ev, 7.0);
    }
    { // kuulokedemot: binauraalinen
        Params p = ps[4].p; p.binaural = true;
        scene (dir, "10_kuulokkeet_ohilentaja", p, chord ({ 57 }, 0.05, 9.0), 10.0);
        Params q = ps[2].p; q.binaural = true;
        scene (dir, "11_kuulokkeet_pesan_sisalla", q, chord ({ 57 }, 0.05, 9.0), 10.0);
    }
    { // binauraalinen: vasemmalla oleva mehiläinen kuuluu ensin ja kovempana vasemmassa korvassa
        Params p; p.binaural = true; p.density = 1; p.flight = 0.0f; p.hive = 0; p.distance = 0.2f; p.inside = 1.0f; p.attack = 0.002f;
        Engine e; e.setParams (p); e.prepare (48000);
        e.noteOn (57, 1.0f);
        std::vector<float> L (48000), R (48000);
        for (int i = 0; i < 48000; i += 64) e.render (&L[(size_t) i], &R[(size_t) i], 64);
        double el = 0, er = 0; for (int i = 24000; i < 48000; ++i) { el += L[(size_t) i] * L[(size_t) i]; er += R[(size_t) i] * R[(size_t) i]; }
        const double diff = 10 * std::log10 ((el + 1e-12) / (er + 1e-12));
        const bool ok = std::abs (diff) > 1.0; if (! ok) ++fails;
        std::printf ("%s binauraalinen: korvien tasoero %.1f dB (yksi sivulla oleva mehiläinen)\n", ok ? "  ok  " : "  FAIL", diff);
    }
    { // instrumentti: perustaajuus = nuotti (supersaw järjestyy)
        Params p; p.instrument = 1.0f; p.detune = 0.2f; p.hive = 0; p.anger = 0; p.attack = 0.002f; p.spring = 0;
        Engine e; e.setParams (p); e.prepare (48000); e.noteOn (57, 1.0f);
        std::vector<float> L (48000), R (48000);
        for (int i = 0; i < 48000; i += 64) e.render (&L[(size_t) i], &R[(size_t) i], 64);
        double best = 0, bf = 0;
        for (double f = 200; f < 240; f += 0.25)
        {
            double re = 0, im = 0;
            for (int i = 12000; i < 48000; ++i) { re += L[(size_t) i] * std::cos (2 * kPi * f * i / 48000); im += L[(size_t) i] * std::sin (2 * kPi * f * i / 48000); }
            if (re * re + im * im > best) { best = re * re + im * im; bf = f; }
        }
        const bool ok = std::abs (bf - 220.0) < 1.5; if (! ok) ++fails;
        std::printf ("%s instrumentti: perustaajuus %.2f Hz (A3 = 220)\n", ok ? "  ok  " : "  FAIL", bf);
    }
    { // vapautus
        Params p; p.hive = 0; Engine e; e.setParams (p); e.prepare (48000); e.noteOn (60, 1); 
        std::vector<float> L (48000), R (48000);
        for (int i = 0; i < 4800; i += 64) e.render (&L[(size_t) i], &R[(size_t) i], 64);
        e.noteOff (60);
        for (int k = 0; k < 10; ++k) for (int i = 0; i < 48000; i += 64) e.render (&L[(size_t) i], &R[(size_t) i], 64);
        const bool ok = e.activeVoices() == 0; if (! ok) ++fails;
        std::printf ("%s vapautus: aktiivisia ääniä %d\n", ok ? "  ok  " : "  FAIL", e.activeVoices());
    }
    // ---------------- 0.2.0 ----------------
    auto renderP = [] (const Params& p, int note, double secs, int offAt = -1)
    {
        Engine e; e.setParams (p); e.prepare (48000); e.noteOn (note, 1.0f);
        const int N = (int) (secs * 48000); std::vector<float> L ((size_t) N), R ((size_t) N);
        for (int i = 0; i < N; i += 64) { if (offAt >= 0 && i == offAt) e.noteOff (note); e.render (&L[(size_t) i], &R[(size_t) i], std::min (64, N - i)); }
        return L;
    };
    auto hfRatio = [] (const std::vector<float>& x, size_t a, size_t b)
    {   // kirkkaus: erotuksen energia / signaalin energia
        double d = 0, s = 0;
        for (size_t i = a + 1; i < b; ++i) { const double df = x[i] - x[i - 1]; d += df * df; s += (double) x[i] * x[i]; }
        return d / (s + 1e-12);
    };
    auto peakFreq = [] (const std::vector<float>& x, double lo, double hi, double step)
    {
        double best = 0, bf = 0;
        for (double f = lo; f < hi; f += step)
        {
            double re = 0, im = 0;
            for (size_t i = 12000; i < x.size(); ++i) { re += x[i] * std::cos (2 * kPi * f * (double) i / 48000); im += x[i] * std::sin (2 * kPi * f * (double) i / 48000); }
            if (re * re + im * im > best) { best = re * re + im * im; bf = f; }
        }
        return bf;
    };
    Params inst; inst.instrument = 1.0f; inst.detune = 0.3f; inst.hive = 0; inst.anger = 0; inst.attack = 0.002f; inst.spring = 0; inst.bright = 1.0f;
    { // suodin leikkaa ylätaajuudet
        Params q = inst; q.cutoff = 400.0f; q.reso = 0.1f;
        const double open = hfRatio (renderP (inst, 45, 1.0), 12000, 48000), shut = hfRatio (renderP (q, 45, 1.0), 12000, 48000);
        const double db = 10 * std::log10 (shut / open);
        const bool ok = db < -12.0; if (! ok) ++fails;
        std::printf ("%s suodin 400 Hz: kirkkaus %.1f dB (auki = 0)\n", ok ? "  ok  " : "  FAIL", db);
    }
    { // suodinverho: alku kirkkaampi kuin loppu
        Params q = inst; q.cutoff = 200.0f; q.envAmt = 0.8f; q.fAttack = 0.002f; q.fDecay = 0.15f; q.fSustain = 0.0f;
        auto x = renderP (q, 45, 1.0);
        const double early = hfRatio (x, 200, 2400), late = hfRatio (x, 30000, 48000);
        const double db = 10 * std::log10 (early / late);
        const bool ok = db > 10.0; if (! ok) ++fails;
        std::printf ("%s suodinverho: alku %.1f dB kirkkaampi kuin loppu\n", ok ? "  ok  " : "  FAIL", db);
    }
    { // suodin ohitettu, kun auki ja verho 0: täsmälleen sama kuin ennen
        Params q = inst; q.reso = 0.9f; q.drive = 1.0f;
        auto a = renderP (inst, 45, 0.5), b = renderP (q, 45, 0.5);
        const bool ok = a == b; if (! ok) ++fails;
        std::printf ("%s suodin auki = ohitus (bittitarkka)\n", ok ? "  ok  " : "  FAIL");
    }
    { // lajien vire: pesässä luonnollinen, instrumentissa nuotissa
        Params q; q.density = 1; q.detune = 0.0f; q.anger = 0.0f; q.hive = 0; q.flight = 0.0f; q.attack = 0.002f; q.spring = 0; q.species1 = 1;
        const double fh = peakFreq (renderP (q, 57, 1.0), 100, 180, 0.5);
        bool ok = std::abs (fh - 220.0 * std::pow (2.0, -0.75)) < 4.0; if (! ok) ++fails;
        std::printf ("%s kimalainen pesässä: %.1f Hz (odotus %.1f)\n", ok ? "  ok  " : "  FAIL", fh, 220.0 * std::pow (2.0, -0.75));
        Params r = inst; r.detune = 0.1f; r.species1 = 2;
        const double fi = peakFreq (renderP (r, 57, 1.0), 200, 240, 0.25);
        ok = std::abs (fi - 220.0) < 1.5; if (! ok) ++fails;
        std::printf ("%s ampiainen instrumentissa: %.2f Hz (A3 = 220)\n", ok ? "  ok  " : "  FAIL", fi);
    }
    { // kuningatar piippaa: tööttejä ja taukoja
        Params q; q.density = 1; q.species1 = 6; q.hive = 0; q.attack = 0.002f; q.spring = 0; q.flight = 0;
        auto x = renderP (q, 57, 8.0);
        std::vector<double> fr; double mx = 0;
        for (size_t i = 0; i + 480 <= x.size(); i += 480) { double e = 0; for (size_t k = i; k < i + 480; ++k) e += (double) x[k] * x[k]; fr.push_back (e); mx = std::max (mx, e); }
        int quiet = 0; for (double e : fr) quiet += e < mx * 1e-3;
        const double share = (double) quiet / (double) fr.size();
        const bool ok = share > 0.15 && share < 0.85; if (! ok) ++fails;
        std::printf ("%s kuningatar: hiljaisia jaksoja %.0f %% (piippaus)\n", ok ? "  ok  " : "  FAIL", share * 100);
    }
    { // morfi: päät täsmäävät ja liuku on jatkuva
        Params a, b; b.cutoff = 300; b.density = 5; b.species1 = 6; b.attack = 2.0f;
        auto m0 = lerpParams (a, b, 0.0f), m1 = lerpParams (a, b, 1.0f), mh = lerpParams (a, b, 0.5f);
        const bool ok = m0.cutoff == a.cutoff && std::abs (m1.cutoff - b.cutoff) < 0.01f && m1.density == 5 && m1.species1 == 6
                        && mh.cutoff > 2000 && mh.cutoff < 3000 && mh.species1 == 6;
        if (! ok) ++fails;
        std::printf ("%s morfi: päät ja puoliväli (cutoff %.0f Hz)\n", ok ? "  ok  " : "  FAIL", mh.cutoff);
    }
    { // morfidemot: liukusäädin pesästä instrumenttiin 10 sekunnissa
        for (const auto& pr : ps)
        {
            if (! pr.morph) continue;
            Engine e; e.prepare (48000); const int N = 12 * 48000; std::vector<float> L ((size_t) N), R ((size_t) N);
            bool first = true;
            for (int i = 0; i < N; i += 64)
            {
                const float x = std::clamp (((float) i / 48000.0f - 1.0f) / 9.0f, 0.0f, 1.0f);
                Params p = lerpParams (pr.p, pr.b, x); p.instrument = x; e.setParams (p);
                if (first) { e.prepare (48000); first = false; for (int n : { 45, 52, 57 }) e.noteOn (n, 0.8f); }
                if (i == (int) (4.0 * 48000) || i == (int) (8.0 * 48000)) { for (int n : { 45, 52, 57 }) e.noteOff (n); }
                if (i == (int) (4.2 * 48000) || i == (int) (8.2 * 48000)) { for (int n : { 43, 50, 59 }) e.noteOn (n, 0.8f); }
                e.render (&L[(size_t) i], &R[(size_t) i], 64);
            }
            float pk = 0; bool fin = true; for (int i = 0; i < N; ++i) { pk = std::max (pk, std::abs (L[(size_t) i])); fin &= std::isfinite (L[(size_t) i]); }
            const bool ok = fin && pk < 1.0f && pk > 0.05f; if (! ok) ++fails;
            std::printf ("%s morfiliuku %-32s huippu %.2f\n", ok ? "  ok  " : "  FAIL", pr.file, pk);
            if (! dir.empty()) wav (dir + "/liuku_" + pr.file + ".wav", L, R, 48000);
        }
    }
    { // stressi: 6 ääntä, 24 mehiläistä, vihainen, kuulokkeet
        Params p; p.density = 24; p.anger = 1; p.flight = 1; p.binaural = true; p.hive = 1; p.distance = 0; p.inside = 1; p.bright = 1;
        std::vector<Ev> ev; for (int i = 0; i < 6; ++i) ev.push_back ({ 0.05 + 0.1 * i, 40 + 7 * i, 1.0f, true });
        scene (dir, "99_stressi", p, ev, 3.0);
    }
    std::printf (fails ? "%d VIRHETTÄ\n" : "KAIKKI OK\n", fails);
    return fails ? 1 : 0;
}
