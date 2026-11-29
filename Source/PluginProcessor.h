#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include "Engine.h"
#include "Params.h"
#include "SafetyChain.h"

class PesaProcessor : public juce::AudioProcessor
{
public:
    PesaProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Mehilaispesa"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    mh::Params engineParams() const { return readParams(); }

    // parvinäkymälle: mehiläisten paikat (äänisäie kirjoittaa, editori lukee)
    static constexpr int kShow = 160;
    std::array<std::atomic<float>, kShow> swarmX {}, swarmY {}, swarmL {};
    std::atomic<int> swarmN { 0 };

private:
    mh::Params readParams() const;

    mh::Engine engine;
    kh::SafetyChain safety;
    bool prepared = false;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PesaProcessor)
};
