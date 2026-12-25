// Offline-testi: presetit, polyfonia, mono/liuku, tilan tallennus ja käyttöliittymän kuva.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce;

namespace
{
constexpr double SR = 48000.0;
struct Ev { double t; int note; uint8 vel; bool on; };

AudioBuffer<float> render (PesaProcessor& proc, const std::vector<Ev>& ev, double secs)
{
    const int block = 256, total = (int) (secs * SR);
    proc.setPlayConfigDetails (0, 2, SR, block);
    proc.prepareToPlay (SR, block);
    AudioBuffer<float> out (2, total), buf (2, block);
    for (int pos = 0; pos < total; pos += block)
    {
        const int len = jmin (block, total - pos);
        buf.setSize (2, len, false, false, true);
        MidiBuffer midi;
        for (auto& e : ev)
        {
            const int s = (int) std::lround (e.t * SR);
            if (s >= pos && s < pos + len)
                midi.addEvent (e.on ? MidiMessage::noteOn (1, e.note, e.vel) : MidiMessage::noteOff (1, e.note), s - pos);
        }
        proc.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, pos, buf, ch, 0, len);
    }
    return out;
}

std::vector<Ev> pattern()
{
    std::vector<Ev> ev;
    const int notes[] = { 45, 57, 52, 60, 45, 64, 55, 57 };
    const double step = 60.0 / 140.0 / 2.0;
    for (int i = 0; i < 8; ++i)
    {
        ev.push_back ({ 0.05 + i * step, notes[i], (uint8) (i % 2 ? 80 : 120), true });
        ev.push_back ({ 0.05 + i * step + step * 0.8, notes[i], 0, false });
    }
    ev.push_back ({ 2.0, 48, 110, true }); ev.push_back ({ 2.0, 55, 100, true }); ev.push_back ({ 2.0, 64, 100, true });
    ev.push_back ({ 2.8, 48, 0, false }); ev.push_back ({ 2.8, 55, 0, false }); ev.push_back ({ 2.8, 64, 0, false });
    return ev;
}

void writeWav (const File& f, const AudioBuffer<float>& a)
{
    f.deleteFile();
    WavAudioFormat wav;
    if (auto os = f.createOutputStream())
        if (auto w = std::unique_ptr<AudioFormatWriter> (wav.createWriterFor (os.get(), SR, 2, 24, {}, 0)))
        {
            os.release();
            w->writeFromAudioSampleBuffer (a, 0, a.getNumSamples());
        }
}
} // namespace

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const File dir = argc > 1 ? File::getCurrentWorkingDirectory().getChildFile (argv[1]) : File::getCurrentWorkingDirectory();
    dir.createDirectory();
    int failures = 0;
    auto check = [&] (bool ok, const String& what) { std::printf ("%s %s\n", ok ? "  ok  " : "  FAIL", what.toRawUTF8()); if (! ok) ++failures; };

    {
        PesaProcessor proc;
        for (int i = 0; i < proc.getNumPrograms(); ++i)
        {
            proc.setCurrentProgram (i);
            auto a = render (proc, pattern(), 4.0);
            float peak = 0; bool finite = true; double s = 0;
            for (int n = 0; n < a.getNumSamples(); ++n)
            {
                const float v = a.getSample (0, n);
                finite &= std::isfinite (v); peak = jmax (peak, std::abs (v)); s += v * v;
            }
            const double rms = std::sqrt (s / a.getNumSamples());
            check (finite && rms > 0.01 && peak <= 1.0f, "preset " + proc.getProgramName (i) + String::formatted (": peak %.2f rms %.3f", peak, rms));
            writeWav (dir.getChildFile ("preset_" + String (i) + ".wav"), a);
        }
    }
    { // ääni vapautuu: hiljaisuus pitkän tauon jälkeen
        PesaProcessor proc;
        if (auto* rp = proc.apvts.getParameter (mh::id::hive)) rp->setValueNotifyingHost (0.0f);
        auto a = render (proc, { { 0.05, 60, 100, true }, { 0.1, 60, 0, false } }, 6.0);
        float tail = 0;
        for (int n = (int) (5.0 * SR); n < a.getNumSamples(); ++n) tail = jmax (tail, std::abs (a.getSample (0, n)));
        check (tail < 1e-3f, String::formatted ("ääni hiljenee: häntä %.5f", tail));
    }
    { // tila
        PesaProcessor a, b;
        if (auto* rp = a.apvts.getParameter (mh::id::anger)) rp->setValueNotifyingHost (0.8f);
        for (const auto* pid : { mh::id::flock, mh::id::sync, mh::id::cavity, mh::id::wings, mh::id::emergence })
            a.apvts.getParameter (pid)->setValueNotifyingHost (0.65f);
        MemoryBlock mb; a.getStateInformation (mb); b.setStateInformation (mb.getData(), (int) mb.getSize());
        const auto ep = b.engineParams();
        check (std::abs (ep.flock-0.65f)<0.01f && std::abs (ep.sync-0.65f)<0.01f &&
               std::abs (ep.cavity-0.65f)<0.01f && std::abs (ep.wings-0.65f)<0.01f && std::abs (ep.emergence-0.65f)<0.01f, "parven elama: tila");
        const float f = b.apvts.getRawParameterValue (mh::id::anger)->load();
        check (std::abs (f - 0.8f) < 0.01f, String::formatted ("tila: vihaisuus %.2f", f));
    }
    { // morfi: päät tallentuvat tilaan ja liukusäädin vie niiden välillä
        PesaProcessor a, b;
        auto setP = [] (PesaProcessor& p, const char* pid, float real) { auto* rp = p.apvts.getParameter (pid); rp->setValueNotifyingHost (rp->convertTo0to1 (real)); };
        setP (a, mh::id::cutoff, 20000.0f); a.storeEnd (0);
        setP (a, mh::id::cutoff, 300.0f); a.storeEnd (1);
        setP (a, mh::id::morph, 1.0f); setP (a, mh::id::instrument, 1.0f);
        MemoryBlock mb; a.getStateInformation (mb); b.setStateInformation (mb.getData(), (int) mb.getSize());
        const float c1 = b.engineParams().cutoff;
        setP (b, mh::id::instrument, 0.0f);
        const float c0 = b.engineParams().cutoff;
        check (b.hasEnd (0) && b.hasEnd (1) && std::abs (c1 - 300.0f) < 1.0f && c0 > 19000.0f,
               String::formatted ("morfi tilassa: instrumenttipää %.0f Hz, pesäpää %.0f Hz", c1, c0));
        setP (b, mh::id::morph, 0.0f);
        check (std::abs (b.engineParams().cutoff - 300.0f) < 1.0f, "morfi pois: nupin oma arvo");
    }
    { // vanha tila (ilman uusia säätimiä) latautuu oletuksin: suodin auki, laji mehiläinen
        PesaProcessor p;
        for (const auto* pid : { mh::id::flock, mh::id::sync, mh::id::cavity, mh::id::wings, mh::id::emergence })
            p.apvts.getParameter (pid)->setValueNotifyingHost (1.0f);
        auto xml = std::make_unique<XmlElement> ("PARAMS");
        auto* e = xml->createNewChildElement ("PARAM"); e->setAttribute ("id", "anger"); e->setAttribute ("value", 0.7);
        MemoryBlock mb; AudioProcessor::copyXmlToBinary (*xml, mb); p.setStateInformation (mb.getData(), (int) mb.getSize());
        const auto ep = p.engineParams();
        check (ep.flock == 0 && ep.sync == 0 && ep.cavity == 0 && ep.wings == 0 && ep.emergence == 0, "vanha tila: uudet parametrit nollaan");
        check (ep.cutoff >= 19999.0f && ep.species1 == 0 && std::abs (ep.anger - 0.7f) < 0.01f, "vanha tila: oletukset kunnossa");
    }
    {
        PesaProcessor proc;
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        // soita parvi hetki, jotta näkymässä on mehiläisiä
        proc.setCurrentProgram (20);   // morfipreset: hunajapisteet näkyvät
        if (auto* rp = proc.apvts.getParameter (mh::id::instrument)) rp->setValueNotifyingHost (0.6f);
        if (auto* rp = proc.apvts.getParameter (mh::id::binaural)) rp->setValueNotifyingHost (1.0f);
        render (proc, { { 0.05, 57, 100, true }, { 0.05, 64, 100, true } }, 2.0);
        if (auto* pe = dynamic_cast<PesaEditor*> (ed.get())) pe->pollNow();
        ed->setSize (PesaPanel::kW, PesaPanel::kH);   // README-kuva täysikokoisena
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        File f = dir.getChildFile ("editor.png"); f.deleteFile();
        if (auto os = f.createOutputStream()) PNGImageFormat().writeImageToStream (img, *os);

        // pienennetty ikkuna: koko käyttöliittymä skaalautuu, kuvasuhde säilyy
        ed->setSize (PesaPanel::kW * 6 / 10, PesaPanel::kH * 6 / 10);
        check (ed->getWidth() == PesaPanel::kW * 6 / 10 && std::abs (proc.uiScale.load() - 0.6) < 0.01,
               String::formatted ("skaalaus: %d x %d, uiScale %.2f", ed->getWidth(), ed->getHeight(), proc.uiScale.load()));
        auto small = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        File fs = dir.getChildFile ("editor_small.png"); fs.deleteFile();
        if (auto os = fs.createOutputStream()) PNGImageFormat().writeImageToStream (small, *os);

        // koko tallentuu tilaan ja palautuu
        MemoryBlock mb; proc.getStateInformation (mb);
        PesaProcessor p2; p2.setStateInformation (mb.getData(), (int) mb.getSize());
        check (std::abs (p2.uiScale.load() - 0.6) < 0.01, "skaalaus tallentuu tilaan");
    }
    std::printf (failures == 0 ? "KAIKKI OK\n" : "%d VIRHETTÄ\n", failures);
    return failures == 0 ? 0 : 1;
}

