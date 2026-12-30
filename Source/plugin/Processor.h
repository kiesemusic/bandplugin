#pragma once
#include <JuceHeader.h>
#include "../core/Engine.h"
#include "AkkAnker.h"
#include "Reaper.h"
#include <set>
class BandProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    BandProcessor(); ~BandProcessor() override;
    const juce::String getName() const override { return "Session Director"; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void prepareToPlay (double, int) override; void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override; std::shared_ptr<const std::vector<std::byte>> avatarDaten() { const juce::ScopedLock l (avL); return avatar; } void releaseResources() override {} void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override; juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } juce::VST3ClientExtensions* getVST3ClientExtensions() override { return &reaper; }
    // ---- Oberflaeche
    bool einlegen (const juce::File& f) const { return reaper.legeEin (f); }
    void vonUI (const juce::String& t, const juce::var& d); std::function<void (const juce::String&, const juce::var&)> anUI; std::function<void (const juce::Array<juce::File>&)> gedruckt; juce::var startDaten(); static juce::File ordner(); void umzug(); void umzug (const juce::File& alt, const juce::File& neu); void storyImport (const juce::Array<juce::File>&); juce::var liveDaten(); juce::var akkordDaten(); juce::Array<juce::File> letzterDruck;
    /** oeffnet die Sample-Pakete im Hintergrund */ void ladePaket (const juce::Array<juce::File>&, bool vomNutzer = false); bool laedtPaket() const { return laedt; } /** nur fuer Tests: wartet, bis alles offen ist */ void warteAufPaket(); void notiere (const juce::String&); /** Dateiarbeit laeuft immer hier, nie im Fenster-Faden */ template <class F> void imHintergrund (F f) { dateiFaden.addJob (std::move (f)); } bool paketDa() const { return pack.ok(); } bool paket2Da() const { return pack2.ok(); } bool paket3Da() const { return pack3.ok(); } bool paket4Da() const { return pack4.ok(); } bool paket5Da() const { return pack5.ok(); } bool paket6Da() const { return pack6.ok(); } ReaperBruecke reaper;
/** Sprache der Oberflaeche */ bool englisch() const { return pcCache["sprache"].toString() == "en"; }
private:
    void timerCallback() override; void lesen (const juce::var& k); void planen(); void sucheAkkorde(); void warm(); void drucken (double a, double b); juce::String paketText() const; std::vector<ba::Chord> zellen(); void sichereMidi(); void klangLesen (ba::Settings&, int, const juce::var&, const juce::var&); void noten (const juce::var&); bool scanne (bool immer); void uebernimmPaket(); void packeKomplett(); std::atomic<bool> packt { false }; void eigenerListenlauf(); void dateiSchreiben (const juce::var&); juce::var spektrum(); std::shared_ptr<const ba::Eigen> eigenerSchlag (const juce::String& ord, const juce::String& name); static juce::var eigeneListe(); void spiel (int an);
    ba::Pack pack, pack2, pack3, pack4, pack5, pack6; ba::Buehne eng; ba::Planner planer, planerN; std::vector<ba::Settings> S { ba::Settings() }; struct Spur { juce::String u, name; int lay, inst; }; std::vector<Spur> spuren; bool probe = false; juce::StringArray spekU; std::map<juce::String, std::vector<float>> spekG; std::map<juce::String, std::pair<juce::Time, std::shared_ptr<const ba::Eigen>>> eigenC; double schlaf = 0; double schlA = 0, schlB = 0; std::shared_ptr<bool> lebt = std::make_shared<bool> (true); std::vector<ba::Chord> C; int sitzNr = 0; public: inline static juce::CriticalSection sitzL; inline static juce::String sitzText; inline static std::atomic<int> sitzGen { 0 }; private: juce::var merk, konfig; juce::File paketDatei, paketWunsch;
    std::atomic<double> hostPpq { 0 }, hostBpm { 120 }, hostZeit { 0 }, pos { 0 }, vorPpq { 0 }, versatz { 0 }, loopA { 0 }, loopB { 0 }, hostA { 0 }, hostB { 0 }, ende { 208 }; std::atomic<bool> hostSpielt { false }, vor { false }, bereit { false }; double sr = 48000; int mxBlk = 512;
    int src = 0, start = 1, takte = 32; uint64_t wurf = 1; struct Teil { double a, b; int t; float s; juce::String n; }; std::vector<Teil> teile; std::vector<ba::Chord> eigene, demo; bool schleife = true, istDemo = false; std::map<int, juce::String> korr; bool schmutz = true; float planBpm = 0; double rCur = -1; int tick = 0; AkkAnker anker; bool tlAkk = false; juce::var songtext; juce::String songtextS; void textLesen (const kmchord::Timeline&, const std::function<double (double)>&); std::atomic<bool> tempoBekannt { false }; juce::Time tlZeit; double tlPpq0 = 0; juce::String info, letzteAkk;
    struct MidiWechsel { double ppq; uint16_t pcs; int8_t bass; }; juce::AbstractFifo mf { 1024 }; std::array<MidiWechsel, 1024> mbuf {}; std::array<bool, 128> an {}; int seitWechsel = -1; std::map<int, juce::String> midiZellen; // halber Takt -> Akkordname
    // Live-Spiel und Aufnahme im DEV-Fenster. Alles im Audio-Faden, die Oberflaeche holt sich die Ereignisse ab
    struct LiveNote { double t; uint8_t typ, a; float v; }; juce::AbstractFifo lf { 4096 }; std::array<LiveNote, 4096> lbuf {}; std::atomic<int> liveInst { -1 }, liveLay { 0 }, liveArt { 0 }, recAn { 0 }, recTakte { 8 }, recRunden { 3 }; std::atomic<bool> liveStill { false }, klickAn { true }; std::atomic<double> recPos { -1e9 }; int klickN = 0; bool klickHoch = false, recWar = false; double klickP = 0; void liveEin (const juce::MidiMessage&, int offset, double bpm); juce::var aufnDaten();
    std::unique_ptr<juce::Thread> druckT, warmT;
    // Avatar: Datei liegt neben den Paketen, alle Fenster teilen sich eine Kopie im Speicher
    std::shared_ptr<const std::vector<std::byte>> avatar; juce::CriticalSection avL; void ladeAvatar (const juce::File& neben);
    struct Mundbild { std::atomic<double> q { 0 }; std::atomic<uint64_t> m { 0 }; }; std::array<Mundbild, 512> mundR; std::atomic<uint32_t> mundW { 0 }; double mundAlt = -1e9; juce::int64 mundZeit = 0; uint64_t mundZuletzt = 1; juce::var mundDaten(); void merkeMund (double q); double hoerbar() const;
    std::atomic<uint32_t> puls { 0 }; std::atomic<bool> umgangen { false }; uint32_t pulsAlt = 0; int pulsStill = 0; std::atomic<float> spitze { 0 }; int halb = 0;
    struct Offen { ba::Pack p[6]; juce::File f; bool ok = false, nutzer = false; }; std::unique_ptr<Offen> fertig; juce::CriticalSection fertigL; std::atomic<bool> laedt { false }, schluss { false }, scannt { false };
    // Zwischenspeicher: das Fenster bekommt immer sofort eine Antwort
    juce::var dCache, eCache, pcCache; juce::CriticalSection cacheL; struct Gelesen { juce::int64 zeit = 0, gr = 0; juce::String text; }; std::map<juce::String, Gelesen> gelesen; juce::int64 dStand = 0; double t0 = juce::Time::getMillisecondCounterHiRes(); std::atomic<int> notizen { 0 };
    juce::ThreadPool dateiFaden { juce::ThreadPoolOptions{}.withNumberOfThreads (1).withThreadName ("BA Dateien").withDesiredThreadPriority (juce::Thread::Priority::low) }; JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BandProcessor)
};
