#pragma once
#include <JuceHeader.h>
#include "../core/Engine.h"
#include "KMChordLink.h"
#include "Reaper.h"
class BandProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    BandProcessor(); ~BandProcessor() override;
    const juce::String getName() const override { return "Band Architect"; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void prepareToPlay (double, int) override; void releaseResources() override {} void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override; juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } juce::VST3ClientExtensions* getVST3ClientExtensions() override { return &reaper; }
    // ---- Oberflaeche
    void vonUI (const juce::String& t, const juce::var& d); std::function<void (const juce::String&, const juce::var&)> anUI; std::function<void (const juce::Array<juce::File>&)> gedruckt; juce::var startDaten(); juce::var liveDaten(); juce::var akkordDaten(); juce::Array<juce::File> letzterDruck;
    bool ladePaket (const juce::File&); bool paketDa() const { return pack.ok(); } bool paket2Da() const { return pack2.ok(); } ReaperBruecke reaper;
private:
    void timerCallback() override; void lesen (const juce::var& k); void planen(); void sucheAkkorde(); void warm(); void drucken (double a, double b); juce::String paketText() const; std::vector<ba::Chord> zellen(); void sichereMidi(); void oeffne2 (const juce::File&); void spiel (int an);
    ba::Pack pack, pack2; ba::Engine eng; ba::Planner planer; ba::Settings S; std::vector<ba::Chord> C; juce::var merk, konfig; juce::File paketDatei;
    std::atomic<double> hostPpq { 0 }, hostBpm { 120 }, hostZeit { 0 }, pos { 0 }, vorPpq { 0 }, versatz { 0 }, loopA { 0 }, loopB { 0 }, ende { 208 }; std::atomic<bool> hostSpielt { false }, vor { false }, bereit { false }; double sr = 48000; int mxBlk = 512;
    int src = 0, start = 1, takte = 32; uint64_t wurf = 1; std::vector<ba::Chord> eigene, demo; bool schleife = true, istDemo = false; std::map<int, juce::String> korr; bool schmutz = true; float planBpm = 0; double rCur = -1; int tick = 0; kmchord::Timeline tl; juce::Time tlZeit; double tlPpq0 = 0; juce::String info, letzteAkk;
    struct MidiWechsel { double ppq; uint16_t pcs; int8_t bass; }; juce::AbstractFifo mf { 1024 }; std::array<MidiWechsel, 1024> mbuf {}; std::array<bool, 128> an {}; int seitWechsel = -1; std::map<int, juce::String> midiZellen; // halber Takt -> Akkordname
    std::unique_ptr<juce::Thread> druckT, warmT; juce::CriticalSection packLock; JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BandProcessor)
};
