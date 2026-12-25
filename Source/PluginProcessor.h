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

    // Morfi: säädintilat pesä- (0) ja instrumenttipäässä (1), todellisina arvoina. NaN = ei tallennettu
    // (silloin käytetään nupin omaa arvoa).
    void storeEnd (int end);               // nykyiset nupit -> pää
    void recallEnd (int end);              // pää -> nupit
    bool hasEnd (int end) const;
    // käyttöliittymälle: säätimen todellinen (morfattu) arvo, NaN jos morfi pois tai säädin ei morfaudu
    float morphedValue (const char* pid) const;

    // parvinäkymälle: mehiläisten paikat (äänisäie kirjoittaa, editori lukee)
    std::atomic<double> uiScale { 0.0 };   // käyttöliittymän koko; 0 = ei vielä valittu (sovitetaan näytölle)
    static constexpr int kShow = 160;
    std::array<std::atomic<float>, kShow> swarmX {}, swarmY {}, swarmL {}, swarmA {};
    std::atomic<int> swarmN { 0 };

private:
    mh::Params readParams() const;
    int indexOf (const char* pid) const;
    float raw (const char* pid) const;

    std::array<std::atomic<float>*, mh::kMorphN> rawPtr {};
    std::atomic<float>* rawInstrument = nullptr;
    std::atomic<float>* rawBinaural = nullptr;
    std::atomic<float>* rawMorph = nullptr;
    std::array<std::array<std::atomic<float>, mh::kMorphN>, 2> ends;
    std::array<std::atomic<float>, mh::kMorphN> shown;   // viimeisin morfattu arvo (UI lukee)

    mh::Engine engine;
    kh::SafetyChain safety;
    bool prepared = false;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PesaProcessor)
};

