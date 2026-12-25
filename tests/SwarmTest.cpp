#include "Engine.h"
#include "Presets.h"
#include "SafetyChain.h"
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <iomanip>

namespace {
void require(bool ok, const char* what) { if (!ok) throw std::runtime_error(what); }
struct Fixture {
    std::unique_ptr<mh::Engine> engine = std::make_unique<mh::Engine>();
    kh::SafetyChain safety;
    double fs;
    float l[128] {}, r[128] {};
    double peak = 0, power = 0;
    long samples = 0;
    Fixture(double rate, const mh::Params& p) : fs(rate) {
        engine->setParams(p); engine->prepare(rate); safety.prepare(rate);
    }
    void render(int n, bool safe = true) {
        while (n > 0) {
            const int k = std::min(n,128);
            engine->render(l,r,k);
            for (int i=0;i<k;++i)
                require(std::isfinite(l[i]) && std::isfinite(r[i]) && std::max(std::abs(l[i]),std::abs(r[i])) < 100,"raw output invalid");
            if (safe) safety.process(l,r,k);
            for (int i=0;i<k;++i) {
                peak=std::max({peak,double(std::abs(l[i])),double(std::abs(r[i]))});
                power+=(l[i]*l[i]+r[i]*r[i])*0.5;
                if (safe) require(std::abs(l[i])<=1 && std::abs(r[i])<=1,"output bound");
            }
            samples+=k;n-=k;
        }
    }
    void clearStats() { peak=power=0;samples=0; }
    double rms() const { return std::sqrt(power/std::max(1L,samples)); }
};
double syncTrial(float amount) {
    mh::Params p; p.instrument=0.88f; p.detune=0.13f; p.anger=0; p.density=16; p.hive=0;
    p.attack=0.01f;p.spring=0;p.sync=amount;p.volumeDb=-12;
    Fixture f(48000,p);f.engine->noteOn(57,1);
    double c=0;
    for(int i=0;i<140;++i){f.render(2400);if(i>=40)c+=f.engine->meanCoherence();}
    return c/100;
}
}
int main() {
    try {
        const double loose=syncTrial(0), partial=syncTrial(0.25f), locked=syncTrial(1);
        std::cout<<"phase order (0..1): "<<loose<<" -> "<<partial<<" -> "<<locked<<'\n';
        require(locked>loose+0.12,"phase coupling failed");
        {
            auto p=mh::presets()[23].p;
            Fixture f(48000,p);
            f.engine->noteOn(57,1); f.render(12*48000);
            std::cout<<"queen responses: "<<f.engine->queenReplies()<<'\n';
            require(f.engine->queenReplies()>0,"queen response");
        }
        {
            mh::Params p; p.hive=0;p.spring=0;p.release=0.05f;p.attack=0.003f;
            Fixture f(48000,p);f.engine->noteOn(57,1);f.render(4800);
            f.engine->sustain(true);f.engine->noteOff(57);f.render(24000);
            require(f.engine->activeVoices()==1,"sustain hold");
            f.engine->sustain(false);f.render(48000);require(f.engine->activeVoices()==0,"sustain release");
            f.engine->noteOn(57,1);f.engine->allNotesOff(true);require(f.engine->activeVoices()==0,"panic");
        }
        { // Same deterministic background at different host block sizes and morph positions.
            mh::Params p; p.hive=0.65f; p.spring=0; p.flock=0.8f;p.wings=0.8f;p.cavity=0.4f;
            auto capture = [](const mh::Params& q, int block) {
                auto e = std::make_unique<mh::Engine>(); e->setParams(q); e->prepare(48000);
                std::vector<float> l(48000),r(48000);
                for (int i=0;i<48000;i+=block) e->render(l.data()+i,r.data()+i,std::min(block,48000-i));
                return l;
            };
            const auto a=capture(p,17), b=capture(p,512);p.instrument=1;
            const auto c=capture(p,83);
            float err=0,morphErr=0;
            for(size_t i=0;i<a.size();++i) {err=std::max(err,std::abs(a[i]-b[i]));morphErr=std::max(morphErr,std::abs(a[i]-c[i]));}
            std::cout<<"background max block error: "<<err<<", morph error: "<<morphErr<<'\n';
            require(err<1e-6f,"block dependent background");
            require(morphErr<1e-6f,"background depends on instrument morph");
        }
        { // 0.3.1: paikallinen vaiheverkosto, tarttuva kiihtymys ja hidas palautuminen.
            mh::Params p=mh::presets()[28].p; p.volumeDb=-12;
            Fixture f(48000,p);f.engine->noteOn(57,0.95f);
            double r1=0,r2=0,lo=1,hi=0;
            for(int i=0;i<200;++i)
            {
                f.render(2400);
                if(i>=60){r1+=f.engine->meanCoherence();r2+=f.engine->meanCoherence(2);
                    lo=std::min(lo,f.engine->meanAlarm());hi=std::max(hi,f.engine->meanAlarm());}
            }
            std::cout<<"phase clusters R1 "<<r1/140<<" R2 "<<r2/140
                     <<" alarm range "<<lo<<" .. "<<hi<<" transmitted "<<f.engine->propagatedAlarms()<<'\n';
            require(r1/140<0.25 && r2/140>0.8,"opposed phase clusters");
            require(hi>0.6 && lo<0.2 && f.engine->propagatedAlarms()>3,"alarm propagation and recovery");
            const double before=f.engine->meanFatigue();
            f.engine->allNotesOff(true);f.engine->noteOn(57,0.95f);
            const double immediate=f.engine->meanFatigue();
            f.engine->allNotesOff(true);f.render(8*48000);f.engine->noteOn(57,0.95f);
            const double rested=f.engine->meanFatigue();
            std::cout<<"fatigue "<<before<<" -> immediate "<<immediate<<" -> rested "<<rested<<'\n';
            require(before>0.05 && immediate>before*0.9 && rested<immediate*0.3,"memory/recovery");
        }
        {
            auto pairTrial=[](float emergence,int interval){
                mh::Params p;p.emergence=emergence;p.instrument=1;p.detune=0;p.anger=0;p.flock=0.7f;
                p.sync=0.9f;p.hive=0;p.spring=0;p.density=1;p.attack=0.01f;
                Fixture f(48000,p);f.engine->noteOn(57,0.6f);f.engine->noteOn(57+interval,0.6f);
                double phase=0,pull=0;
                for(int i=0;i<300;++i){f.render(1270);if(i>=100){phase+=f.engine->pairPhase(57,57+interval);pull+=f.engine->meanCrossPull();}}
                return std::pair<double,double>{phase/200,pull/200};
            };
            const auto free=pairTrial(0,7), fifth=pairTrial(1,7), third=pairTrial(1,4), unrelated=pairTrial(1,6);
            std::cout<<"cross note phase: free "<<free.first<<" fifth "<<fifth.first<<" third "<<third.first
                     <<" pull "<<fifth.second<<" unrelated "<<unrelated.second<<'\n';
            require(std::abs(free.first)<0.2 && fifth.first>0.9 && third.first>0.8 && fifth.second>0.01,"cross note harmonic locking");
            require(unrelated.second<1e-8,"unrelated interval must not couple");
        }
        { // New life network is also independent of host render block length.
            auto p=mh::presets()[31].b;p.instrument=p.emergence=1;p.hive=0.2f;
            auto capture=[&](int block){
                auto e=std::make_unique<mh::Engine>();e->setParams(p);e->prepare(48000);
                e->noteOn(57,0.95f);e->noteOn(64,0.9f);
                std::vector<float> l(72000),r(72000);
                for(int i=0;i<72000;i+=block)e->render(l.data()+i,r.data()+i,std::min(block,72000-i));
                return l;
            };
            const auto a=capture(17),b=capture(512);
            require(a==b,"new network block dependent");
        }
        // Every factory sound and the old preset IDs remain present.
        require(mh::presets().size()==32 && std::string(mh::presets()[20].file)=="morfi_pesasta_soittimeksi","preset order");
        for (const auto& pr : mh::presets()) {
            Fixture f(48000,pr.p); f.engine->noteOn(57,0.8f);f.render(48000);
            require(f.rms()>0.001 && f.peak<=1,"preset audio");
            std::cout<<"preset: "<<pr.file<<" rms "<<f.rms()<<'\n';
        }
        for (double sr : {8000.,44100.,48000.,96000.,192000.,384000.}) {
            mh::Params p; p.binaural=true;p.hive=0.35f;p.density=24;p.flock=1;p.sync=1;p.wings=1;p.cavity=1;p.emergence=1;
            p.spring=0.2f;p.attack=0.002f;p.release=0.06f;p.distance=0.07f;p.inside=0.9f;
            p.species1=6;p.species2=4;p.mix=0.35f;p.anger=0.85f;p.flight=0.9f;p.volumeDb=-12;
            Fixture f(sr,p);
            for (int note=42;note<48;++note) f.engine->noteOn(note,0.8f);
            for (int j=0;j<20;++j) {
                auto q=p;q.density=1+(j*11)%24;q.instrument=(float)j/19;q.binaural=j%5!=0;q.emergence=(j%4)/3.0f;
                q.cutoff=j%2 ? 20000.f : 2300.f; q.reso=0.7f;
                f.engine->setParams(q);f.engine->pitchBend((j%3-1)*0.8f);f.engine->modWheel((float)j/19);
                f.render((int)(0.033*sr));
                float x[160],y[160],v[160],a[160];
                int n=f.engine->snapshot(x,y,v,160,a);require(n>=0 && n<=160,"snapshot size");
                for(int i=0;i<n;++i)require(std::isfinite(x[i])&&std::isfinite(y[i])&&std::isfinite(v[i])&&std::isfinite(a[i])&&a[i]>=0&&a[i]<=1.001f,"snapshot finite");
            }
            p.hive=p.spring=0;p.release=0.03f;f.engine->setParams(p);f.engine->allNotesOff(false);f.render((int)(1.0*sr));
            require(f.engine->activeVoices()==0,"release");
            f.clearStats(); f.render((int)(0.15*sr));
            require(f.rms()<0.0005,"tail silence");
            std::cout<<sr<<" Hz: finite, density/morph/midi, decay rms "<<f.rms()<<'\n';
        }
        std::cout<<"ALL OK\n";
    } catch (const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
