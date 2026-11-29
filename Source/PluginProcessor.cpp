#include "PluginProcessor.h"
#include "PluginEditor.h"

PesaProcessor::PesaProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", mh::createLayout())
{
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
    return mh::paramsFrom ([this] (const juce::String& pid) { return apvts.getRawParameterValue (pid)->load(); });
}

void PesaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    if (! prepared || buffer.getNumChannels() < 2)
        return;

    engine.setParams (readParams());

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
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            engine.allNotesOff (m.isAllSoundOff());
    }
    if (cursor < total)
        engine.render (L + cursor, R + cursor, total - cursor);

    {
        float xs[kShow], ys[kShow], ls[kShow];
        const int n = engine.snapshot (xs, ys, ls, kShow);
        for (int i = 0; i < n; ++i) { swarmX[(size_t) i].store (xs[i]); swarmY[(size_t) i].store (ys[i]); swarmL[(size_t) i].store (ls[i]); }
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
    mh::paramsTo (presets[(size_t) index].p, [this] (const juce::String& pid, float value)
    {
        if (auto* rp = apvts.getParameter (pid))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
    });
}

juce::AudioProcessorEditor* PesaProcessor::createEditor() { return new PesaEditor (*this); }

void PesaProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void PesaProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

#ifndef MH_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PesaProcessor(); }
#endif
