// 0.3.0: toistettavat DSP-kuuntelukokeet, ei JUCEa eikä ulkoisia sampleja.
#include "Engine.h"
#include "Presets.h"
#include "SafetyChain.h"
#include <filesystem>
#include <initializer_list>
#include <fstream>
#include <iostream>
#include <memory>
#include <vector>
#include <string>

namespace {
constexpr int rate = 48000, chunk = 120;
using Audio = std::vector<float>;
void silence(Audio& out, double sec) { out.resize(out.size() + 2 * static_cast<size_t>(sec * rate), 0); }

template<class Automate>
void segment(Audio& out, mh::Params p, double seconds, Automate automate, bool diagnostics = false, std::initializer_list<int> notes = {57}) {
    auto engine = std::make_unique<mh::Engine>();
    kh::SafetyChain safety;
    p.binaural = true; engine->setParams(p); engine->prepare(rate); safety.prepare(rate);
    for(int note:notes)engine->noteOn(note,0.8f); // pidetyt testitaajuudet, ei musiikkia
    int total = static_cast<int>(seconds * rate);
    for (int i = 0; i < total; i += chunk) {
        const double t = double(i) / rate;
        auto q = automate(p, t); q.binaural = true; engine->setParams(q);
        if (diagnostics && i % rate == 0) std::cout << t << " s: R=" << engine->meanCoherence()
                                                   << ", queen replies=" << engine->queenReplies()
                                                   << ", R2=" << engine->meanCoherence(2) << ", alarm=" << engine->meanAlarm()
                                                   << ", fatigue=" << engine->meanFatigue() << ", transmitted=" << engine->propagatedAlarms()
                                                   << ", crossHz=" << engine->meanCrossPull() << '\n';
        float l[chunk], r[chunk]; int n = std::min(chunk, total - i);
        engine->render(l,r,n); safety.process(l,r,n);
        for (int j = 0; j < n; ++j) {
            double elapsed = double(i+j)/rate;
            float fade = static_cast<float>(std::min({1.0,elapsed/0.12,(seconds-elapsed)/0.28}));
            out.push_back(l[j]*fade);out.push_back(r[j]*fade);
        }
    }
    if (diagnostics) std::cout << "total replies: " << engine->queenReplies() << '\n';
}
auto unchanged = [](mh::Params p,double) {return p;};
void little(std::ofstream& f, uint32_t v,int n) {
    while (n--) { f.put(static_cast<char>(v & 255));v >>= 8; }
}
void save(const std::filesystem::path& path,const Audio& a,float gain) {
    std::ofstream f(path,std::ios::binary);
    uint32_t bytes=static_cast<uint32_t>(2*a.size());
    f.write("RIFF",4);little(f,36+bytes,4);f.write("WAVEfmt ",8);little(f,16,4);
    little(f,1,2);little(f,2,2);little(f,rate,4);little(f,rate*4,4);little(f,4,2);little(f,16,2);
    f.write("data",4);little(f,bytes,4);
    for(float x:a) little(f,static_cast<uint16_t>(static_cast<int16_t>(std::lround(32767*std::clamp(x*gain,-1.f,1.f)))),2);
    if (!f) throw std::runtime_error("WAV write failed");
}
}
int main(int argc,char** argv) {
    std::filesystem::path dir=argc>1?argv[1]:"swarm_demos";
    std::filesystem::create_directories(dir);
    std::vector<std::pair<std::string,Audio>> clips;
    auto next=[&](const char* name)->Audio&{clips.emplace_back(name,Audio{});std::cout << name << '\n';return clips.back().second;};
    if(argc>2 && std::string(argv[2])=="emergence")
    {
        {
            auto& a=next("06-vastavaiheet");
            auto p=mh::presets()[28].p;p.emergence=0;
            segment(a,p,22,[](mh::Params q,double t){
                q.emergence=(float)std::clamp(std::min((t-3)/7,(21-t)/4),0.0,1.0);return q;
            },true);
        }
        {
            auto& a=next("07-ketjureaktio");
            auto p=mh::presets()[29].p; float e=p.emergence;p.emergence=0;
            segment(a,p,8,unchanged);silence(a,0.5);p.emergence=e;segment(a,p,22,unchanged,true);
        }
        {
            auto& a=next("08-osasavelsopu");
            mh::Params p; p.instrument=1;p.detune=0;p.anger=0;p.flock=0.7f;p.sync=0.9f;
            p.hive=0;p.spring=0;p.density=1;p.attack=0.01f;p.volumeDb=-9;
            segment(a,p,9,unchanged,false,{57,64});silence(a,0.5);p.emergence=1;
            segment(a,p,9,unchanged,true,{57,64});
        }
        {
            auto& a=next("09-parven-muisti");
            const auto pr=mh::presets()[31];
            segment(a,pr.p,26,[&](mh::Params,double t){
                const float m=(float)std::clamp(std::min((t-3)/8,(25-t)/8),0.0,1.0);
                auto q=mh::lerpParams(pr.p,pr.b,m);q.instrument=m;return q;
            },true);
        }
    }
    else
    {
    {
        auto& a=next("01-yhteinen-lento");
        auto p=mh::presets()[22].p;p.flock=0;
        segment(a,p,8,unchanged);silence(a,0.5);p.flock=0.95f;segment(a,p,8,unchanged);
    }
    {
        auto& a=next("02-tahdistus");
        auto p=mh::presets()[24].p;p.sync=0;p.spring=0;p.detune=0.13f;
        segment(a,p,18,[](mh::Params q,double t) {
            q.sync=static_cast<float>(std::clamp(std::min((t-3)/9,(17-t)/3),0.0,1.0));return q;
        },true);
    }
    {
        auto& a=next("03-kuningattaret");
        segment(a,mh::presets()[23].p,20,unchanged,true);
    }
    {
        auto& a=next("04-kenno-ja-siivet");
        auto p=mh::presets()[25].p;p.wings=p.cavity=0;
        segment(a,p,6,unchanged);silence(a,0.5);p.wings=0.95f;
        segment(a,p,6,unchanged);silence(a,0.5);p.cavity=1;segment(a,p,6,unchanged);
    }
    {
        auto& a=next("05-muodonmuutos");
        const auto pr=mh::presets()[27];
        segment(a,pr.p,22,[&](mh::Params,double t) {
            float m=static_cast<float>(std::clamp(std::min((t-2)/8,(21-t)/8),0.0,1.0));
            auto q=mh::lerpParams(pr.p,pr.b,m);q.instrument=m;return q;
        },true);
    }
    }
    // Yksi yhteinen gain säilyttää A/B-vertailun suhteelliset tasot.
    float peak=0;for(auto& c:clips)for(float x:c.second) peak=std::max(peak,std::abs(x));
    float gain=0.70f/std::max(peak,0.001f);
    for(auto& c:clips) {
        save(dir/(c.first+".wav"),c.second,gain);
        std::cout << c.first << ": " << c.second.size()/2.0/rate << " s, common gain " << gain << '\n';
    }
}
