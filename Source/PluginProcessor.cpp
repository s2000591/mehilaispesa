#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstring>
#include <limits>

PesaProcessor::PesaProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", mh::createLayout())
{
    const auto& ids = mh::morphIds();
    for (int i = 0; i < mh::kMorphN; ++i)
    {
        rawPtr[(size_t) i] = apvts.getRawParameterValue (ids[(size_t) i]);
        ends[0][(size_t) i].store (std::numeric_limits<float>::quiet_NaN());
        ends[1][(size_t) i].store (std::numeric_limits<float>::quiet_NaN());
        shown[(size_t) i].store (std::numeric_limits<float>::quiet_NaN());
    }
    rawInstrument = apvts.getRawParameterValue (mh::id::instrument);
    rawBinaural = apvts.getRawParameterValue (mh::id::binaural);
    rawMorph = apvts.getRawParameterValue (mh::id::morph);
}

int PesaProcessor::indexOf (const char* pid) const
{
    const auto& ids = mh::morphIds();
    for (int i = 0; i < mh::kMorphN; ++i)
        if (ids[(size_t) i] == pid || std::strcmp (ids[(size_t) i], pid) == 0) return i;
    return -1;
}

float PesaProcessor::raw (const char* pid) const
{
    if (const int i = indexOf (pid); i >= 0) return rawPtr[(size_t) i]->load();
    if (std::strcmp (pid, mh::id::instrument) == 0) return rawInstrument->load();
    if (std::strcmp (pid, mh::id::binaural) == 0) return rawBinaural->load();
    return 0.0f;
}

void PesaProcessor::storeEnd (int end)
{
    for (int i = 0; i < mh::kMorphN; ++i) ends[(size_t) end][(size_t) i].store (rawPtr[(size_t) i]->load());
}

void PesaProcessor::recallEnd (int end)
{
    const auto& ids = mh::morphIds();
    for (int i = 0; i < mh::kMorphN; ++i)
    {
        const float v = ends[(size_t) end][(size_t) i].load();
        if (std::isnan (v)) continue;
        if (auto* rp = apvts.getParameter (ids[(size_t) i]))
            rp->setValueNotifyingHost (rp->convertTo0to1 (v));
    }
}

bool PesaProcessor::hasEnd (int end) const
{
    for (int i = 0; i < mh::kMorphN; ++i) if (! std::isnan (ends[(size_t) end][(size_t) i].load())) return true;
    return false;
}

float PesaProcessor::morphedValue (const char* pid) const
{
    if (rawMorph->load() < 0.5f) return std::numeric_limits<float>::quiet_NaN();
    const int i = indexOf (pid);
    return i < 0 ? std::numeric_limits<float>::quiet_NaN() : shown[(size_t) i].load();
}

bool PesaProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void PesaProcessor::prepareToPlay (double sampleRate, int)
{
    engine.setParams (readParams());
    engine.prepare (sampleRate);
    safety.prepare (sampleRate);
    prepared = true;
}

mh::Params PesaProcessor::readParams() const
{
    const auto base = mh::paramsFrom ([this] (const char* pid) { return raw (pid); });
    if (rawMorph->load() < 0.5f)
        return base;
    // morfi: kummankin pään säädintila (tallentamaton säädin = nupin oma arvo), liukusäädin morfaa
    auto endParams = [this] (int end)
    {
        return mh::paramsFrom ([this, end] (const char* pid)
        {
            const int i = indexOf (pid);
            if (i >= 0) { const float v = ends[(size_t) end][(size_t) i].load(); if (! std::isnan (v)) return v; }
            return raw (pid);
        });
    };
    auto e = mh::lerpParams (endParams (0), endParams (1), base.instrument);
    e.instrument = base.instrument;
    e.binaural = base.binaural;
    return e;
}

void PesaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    if (! prepared || buffer.getNumChannels() < 2)
        return;

    {
        const auto e = readParams();
        engine.setParams (e);
        mh::paramsTo (e, [this] (const char* pid, float v) { if (const int i = indexOf (pid); i >= 0) shown[(size_t) i].store (v); });
    }

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    const int total = buffer.getNumSamples();
    int cursor = 0;
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, total, meta.samplePosition);
        if (at > cursor)
        {
            engine.render (L + cursor, R + cursor, at - cursor);
            cursor = at;
        }
        const auto m = meta.getMessage();
        if (m.isNoteOn())
            engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff())
            engine.noteOff (m.getNoteNumber());
        else if (m.isPitchWheel())
            engine.pitchBend ((m.getPitchWheelValue() - 8192) / 8192.0f);
        else if (m.isControllerOfType (1))
            engine.modWheel (m.getControllerValue() / 127.0f);
        else if (m.isSustainPedalOn() || m.isSustainPedalOff())
            engine.sustain (m.isSustainPedalOn());
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            engine.allNotesOff (m.isAllSoundOff());
    }
    if (cursor < total)
        engine.render (L + cursor, R + cursor, total - cursor);

    {
        float xs[kShow], ys[kShow], ls[kShow], as[kShow];
        const int n = engine.snapshot (xs, ys, ls, kShow, as);
        for (int i = 0; i < n; ++i) { swarmX[(size_t) i].store (xs[i]); swarmY[(size_t) i].store (ys[i]); swarmL[(size_t) i].store (ls[i]); swarmA[(size_t) i].store (as[i]); }
        swarmN.store (n);
    }
    safety.process (L, R, total);
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, total);
}

int PesaProcessor::getNumPrograms() { return (int) mh::presets().size(); }

const juce::String PesaProcessor::getProgramName (int index)
{
    const auto& p = mh::presets();
    return juce::isPositiveAndBelow (index, (int) p.size()) ? mh::u8 (p[(size_t) index].name) : juce::String();
}

void PesaProcessor::setCurrentProgram (int index)
{
    const auto& presets = mh::presets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;
    currentProgram = index;
    const auto& pr = presets[(size_t) index];
    mh::paramsTo (pr.p, [this] (const char* pid, float value)
    {
        if (auto* rp = apvts.getParameter (pid))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
    });
    // morfin päät: morfipresetissä pesäpää = nupit ja instrumenttipää = b, muuten tyhjät
    for (int end = 0; end < 2; ++end)
        for (auto& a : ends[(size_t) end]) a.store (std::numeric_limits<float>::quiet_NaN());
    if (pr.morph)
        for (int end = 0; end < 2; ++end)
            mh::paramsTo (end == 0 ? pr.p : pr.b, [this, end] (const char* pid, float v)
                          { if (const int i = indexOf (pid); i >= 0) ends[(size_t) end][(size_t) i].store (v); });
    if (auto* m = apvts.getParameter (mh::id::morph))
        m->setValueNotifyingHost (pr.morph ? 1.0f : 0.0f);
}

juce::AudioProcessorEditor* PesaProcessor::createEditor() { return new PesaEditor (*this); }

void PesaProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    juce::ValueTree m ("MORPH");
    const auto& ids = mh::morphIds();
    for (int end = 0; end < 2; ++end)
        for (int i = 0; i < mh::kMorphN; ++i)
            if (const float v = ends[(size_t) end][(size_t) i].load(); ! std::isnan (v))
                m.setProperty (juce::String (end == 0 ? "a_" : "b_") + ids[(size_t) i], v, nullptr);
    state.removeChild (state.getChildWithName ("MORPH"), nullptr);
    state.appendChild (m, nullptr);
    if (const double s = uiScale.load(); s > 0.0)
        state.setProperty ("uiScale", s, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PesaProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            const auto m = state.getChildWithName ("MORPH");
            const auto& ids = mh::morphIds();
            for (int end = 0; end < 2; ++end)
                for (int i = 0; i < mh::kMorphN; ++i)
                {
                    const auto key = juce::Identifier (juce::String (end == 0 ? "a_" : "b_") + ids[(size_t) i]);
                    ends[(size_t) end][(size_t) i].store (m.isValid() && m.hasProperty (key) ? (float) m[key] : std::numeric_limits<float>::quiet_NaN());
                }
            if (state.hasProperty ("uiScale"))
                uiScale.store ((double) state["uiScale"]);
            // 0.3.x: puuttuvat uudet parametrit nollaan myös silloin, kun tämän
            // instanssin aiempi preset käytti parven uusia toimintoja.
            for (const auto* pid : { mh::id::flock, mh::id::sync, mh::id::cavity, mh::id::wings, mh::id::emergence })
            {
                if (! state.getChildWithProperty ("id", juce::String (pid)).isValid())
                {
                    juce::ValueTree param ("PARAM");
                    param.setProperty ("id", juce::String (pid), nullptr);
                    param.setProperty ("value", 0.0f, nullptr);
                    state.appendChild (param, nullptr);
                }
            }
            apvts.replaceState (state);
        }
}

#ifndef MH_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PesaProcessor(); }
#endif

