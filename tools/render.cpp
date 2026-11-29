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
    { // stressi: 6 ääntä, 24 mehiläistä, vihainen, kuulokkeet
        Params p; p.density = 24; p.anger = 1; p.flight = 1; p.binaural = true; p.hive = 1; p.distance = 0; p.inside = 1; p.bright = 1;
        std::vector<Ev> ev; for (int i = 0; i < 6; ++i) ev.push_back ({ 0.05 + 0.1 * i, 40 + 7 * i, 1.0f, true });
        scene (dir, "99_stressi", p, ev, 3.0);
    }
    std::printf (fails ? "%d VIRHETTÄ\n" : "KAIKKI OK\n", fails);
    return fails ? 1 : 0;
}
