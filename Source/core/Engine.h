// Klang: Stimmen, Amps, Mischpult. Laeuft komplett im Audio-Thread ohne Speicheranforderungen nach prepare().
#pragma once
#include "Plan.h"
#include "Puls.h"
#include "Natur.h"
#include "Pack.h"
#include <atomic>
namespace ba {
struct Pluck
{
    int16_t live = -1;
    const Smp* s = nullptr; double pos = 0; float cents = 0, g = 1; Bend b[4]; int nb = 0; int64_t t0 = 0, on = 0, off = 0, chk = -1; float rel = .05f, chT = .015f, chL = 0; uint8_t inst = 0, line = 0, str = 0, art = 0; double ev = 0; float pl = 1, pr = 1, hi = 1, z[2] {}, vib = 0, decay = 0; int comb = 0; float ko = 0, dA = 0, dS = 0; int bus = 0; float fein = 0; bool aktiv = false, eins = false; float peg = 0; bool eigen = false, loop = false; uint8_t extra = 0; /* Drums: 1 Kick, 2 Snare */ int dk = 0; float dv = .6f, hi0 = 1, vibR = 0, vibA = .35f;
};
struct Bow
{
    int16_t live = -1; float ld = .6f;
    struct Kopf { double pos = 0; float g = 0; }; const Smp* s = nullptr; Kopf a, b; bool x = false; int xn = 0, xl = 1; float rho = 0; int64_t on = 0, fin = 0, fout = -1, relAt = -1; int fl = 1, ol = 1; float rel = .3f, note = 0, cent = 0, g = 1; float bv = 0, nv = 0; int64_t bt = 0, nt = 0; int bw = 1, nw = 1; float dip = 0; uint8_t inst = 0, line = 0, str = 0, layer = 0; bool einzel = false; int layers = 1; bool solo = false, aktiv = false, stumm = false; float z[2] {}, pl = 1, pr = 1; double end = 0; Rng r { 1 }; float ein = .2f; double vs = 0; bool trem = false; float ph = 0, sg = 1; uint8_t art = 0; float peg = 0;
};
/** Federhall fuer die Pedal Steel: zwei Federn aus Allpassketten, dunkel und tropfend */
struct Feder
{
    std::vector<float> d[2]; float ap[2][48] {}, z[2] {}, lp[2] {}; int w = 0; double fs = 48000; void set (double r) { fs = r; for (auto& x : d) x.assign ((size_t) (r * .07) + 8, 0.f); w = 0; for (auto& a : ap) for (float& x : a) x = 0; z[0] = z[1] = lp[0] = lp[1] = 0; }
    void operator() (float x, float& l, float& r) { float o[2]; static const float T[2] = { .0411f, .0367f }; const int N = (int) d[0].size(); for (int c = 0; c < 2; ++c) { int p = w - (int) (T[c] * fs); if (p < 0) p += N; float y = d[c][(size_t) p]; lp[c] += .36f * (y - lp[c]); y = lp[c]; float q = x + y * -.66f; for (int i = 0; i < 48; ++i) { const float v = -.62f * q + ap[c][i]; ap[c][i] = q + .62f * v; q = v; } if (! endlich (q)) { q = 0; for (float& a : ap[c]) a = 0; } d[c][(size_t) w] = q; o[c] = y; } if (++w >= N) w = 0; l = o[0] * .8f + o[1] * .25f; r = o[1] * .8f + o[0] * .25f; }
};
/** Sammelschiene aller Schichten vor Hall und Summe */
struct Schiene { std::vector<float> a[2], h[2], k[2], l[2], sn[2], e; float snZeit = 0; void set (int mx) { for (auto* q : { a, h, k, l, sn }) for (int c = 0; c < 2; ++c) q[c].assign ((size_t) mx + 8, 0.f); e.assign ((size_t) mx + 8, 0.f); } void leer (int n) { snZeit = 0; for (auto* q : { a, h, k, l, sn }) for (int c = 0; c < 2; ++c) std::fill (q[c].begin(), q[c].begin() + n, 0.f); std::fill (e.begin(), e.begin() + n, 0.f); } };
/** letzte Millisekunden eines Kanals fuer die Spektrum-Anzeige */
struct Ring { static constexpr int N = 4096; std::vector<float> d; std::atomic<int> w { 0 }; void push (float x) { const int i = w.load (std::memory_order_relaxed); d[(size_t) i] = x; w.store ((i + 1) & (N - 1), std::memory_order_relaxed); } void lies (float* o) const { const int i = w.load(); for (int k = 0; k < N; ++k) o[k] = d[(size_t) ((i + k) & (N - 1))]; } };
/** eine Schicht: jedes Instrument hoechstens einmal */
class Engine
{
public:
    const Pack* pk = nullptr; const Pack* pk2 = nullptr; const Pack* pk3 = nullptr; const Pack* pk4 = nullptr; const Pack* pk5 = nullptr; const Pack* pk6 = nullptr; const std::vector<Smp>& hol (const std::string& n) const { auto& a = pk->get (n); if (! a.empty()) return a; if (pk2) { auto& b = pk2->get (n); if (! b.empty()) return b; } if (pk3) { auto& c = pk3->get (n); if (! c.empty()) return c; } if (pk4) { auto& d = pk4->get (n); if (! d.empty()) return d; } if (pk5) { auto& f = pk5->get (n); if (! f.empty()) return f; } return pk6 ? pk6->get (n) : a; } Settings S; // S nur ueber setSettings aendern
    void prepare (double sampleRate, int maxBlock);
    void setPlan (std::shared_ptr<Plan> p) { std::shared_ptr<Plan> weg; while (lock.test_and_set (std::memory_order_acquire)) {} weg = std::move (alt); p.swap (neu); neuDa = true; lock.clear (std::memory_order_release); } // Altes wird hier freigegeben, nie im Audio-Thread
    void setSettings (const Settings& s) { while (lock.test_and_set (std::memory_order_acquire)) {} S2 = s; sDa = true; lock.clear (std::memory_order_release); }
    /** addiert auf die Sammelschiene. la/lb: Schleife in Vierteln (lb <= la: keine), einzeln: optionale Einzelspuren (iCount Stereopaare) */
    void process (Schiene& m, int n, double ppq, double bpm, bool play, double la, double lb, bool solo, float** einzeln = nullptr);
    /** einzelner Schlag zum Vorhoeren: Teil, Auswahl (0 Set, 1.. Vorrat, -1 eigene Datei) */
    // Live vom Keyboard: nur aus dem Audio-Faden. typ 0 aus, 1 an, 2 Pedal, 3 Modulationsrad, 4 Pitchbend (v in Halbtoenen), 5 alles aus
    void live (int typ, int inst, int note, float v, int art, int delay) { if (lqN < 64) lq[(size_t) lqN++] = { (uint8_t) typ, (int8_t) inst, (int8_t) note, (int8_t) art, v, delay }; }
    void schlag (int pc, int wahl, float vel) { pTeil = pc; pWahl = wahl; pVel = vel; pDa.store (true, std::memory_order_release); } bool leer() const { return leer_.load(); } Ring ring[iCount];
    void stopp() { reset = true; }
    std::atomic<float> meter[iCount * 2] {}, gr[iCount] {}, trom[8] {}; int aktiveStimmen() const { return zahl.load(); }
    float lautKorr[iCount]; int rohBus = -1; // Kalibrierung
    /** fuehrende hoerbare Stimme von Kiese fuer die Lippen: Bit 0 da, 1 dumm, 2..5 Art (0 bis 5 lang, 6 Bom, 7 Dou, 8 dumm, 15 Ersatz), 6..12 Note, 13..15 Round Robin, 16..29 Quellposition in ms, 32..47 Pegel */ std::atomic<uint64_t> mund { 0 };
private:
    double sr = 48000; int64_t uhr = 0; double ppq0 = -1e9; bool spielt = false; std::atomic<bool> reset { false }; std::atomic<int> zahl { 0 };
    std::atomic<bool> pDa { false }, leer_ { true }; int pTeil = 0, pWahl = 0; float pVel = .9f; size_t idxN[iCount] {}; bool nDa = false; double vsNeu = 0; int wahlJetzt = -99; int64_t probeT = 0; std::shared_ptr<Plan> plan, neu, alt; Settings S2; bool neuDa = false, sDa = false; std::atomic_flag lock = ATOMIC_FLAG_INIT;
    static constexpr int NP = 220, NB = 80; std::vector<Pluck> P; std::vector<Bow> B; size_t idx[iCount] {}; struct Mem { int id[9] {}; int w = 0; }; std::vector<Mem> mem;
    enum { bMetL, bMetR, bCruL, bCruR, bClean, bLead, bBass, bPiano, bAco, bDrums, bEns, bViolin, bViola, bCello, bKb, bPad, bLead2, bPluck, bArp, bSBass, bOrg, bPulse, bChor, bKiese, bNat, bCount = bNat + iCount - iBrass }; std::vector<float> buf[bCount][2]; float rest[bCount] {}; 
    Amp aM[2], aC[2], aCl, aL, aB, aCl2, aL2; Fir fM[2], fC[2], fCl, fL, fB, preM[2], preL, fCl2, fL2, preL2; WeichQ q[bCount][2][5], xq[2][2][10]; std::vector<float> xbuf[2][2]; bool xda[2] {}; int xrest[2] {}; Comp co[iCount]; WeichQ mq[iCount][2][4]; Druck dru[iCount]; Dichte dic[iCount]; SynthMaschine syn; PulsMaschine pul; Feder feder; double tremP = 0; WeichQ tiefQ[iCount][2]; Transient tr[iCount]; DeHarsh dh[iCount]; Biquad teil[2], box[2][2][2], bLow[4], mLow[2][3]; Comp cc, cc2; Pole duck[iCount]; std::vector<float> oper[2]; bool operDa = false; const void* mundWer = nullptr; double mundEv = 0; void lippen(); float envL[2] {}; int bAmp = -1; float bDrive = -1, gDrive = -1; float  ziel[iCount * 2] {}; Rng rng { 77 }; 
    struct LiveEv { uint8_t typ; int8_t inst, note, art; float v; int delay; }; std::array<LiveEv, 64> lq {}; int lqN = 0; int liveNote = -1; int ktAkt[iCount] {}; float liveD = .6f, liveB = 0, liveRad = -1; bool pedal = false; std::array<bool, 128> haengt {}; int liveBind = -1; void liveSpiel (double ppq, double spb); void liveAus (int note, int delay); float eM[iCount][8] {}, eVol[iCount] {}; bool eNeu = true; void teilMix (double takt, int n); const char* kieseName (bool lang, int art, int note, bool& ersatz) const; const Smp* waehle (const std::vector<Smp>& L, int note, int dyn, int st, int nah, int key);
    void starte (const Ev& e, double delay, double spb); void bogen (const Ev& e, double delay, double spb); void ampBass(); void klang(); void wechsel (double bpm);
    void rendere (int n, double ppq, double spb); void rendereBow (Bow& v, int n, double ppq, double dppq);
    float bowPitch (const Bow& v, int64_t t) const; void sprung (Bow& v, double st); double andocken (const Bow& neu_, double p, const Bow* alt_, double st, float& rho);
};
/** Buehne: beliebig viele Spuren desselben Instruments liegen in Schichten, danach gemeinsamer Hall und Summe */
class Buehne
{
public:
    static constexpr int MAX = 8; const Pack *pk = nullptr, *pk2 = nullptr, *pk3 = nullptr, *pk4 = nullptr, *pk5 = nullptr, *pk6 = nullptr; std::array<std::unique_ptr<Engine>, MAX> e; std::atomic<float> meter[2] {}, gr { 1 }; Ring ring; std::atomic<float> spitze { 0 }; /** Pegel vor der weichen Begrenzung */ uint64_t mund() const { uint64_t b = 0; bool d = false; for (int i = 0; i < anzahl(); ++i) { const uint64_t x = e[(size_t) i]->mund.load (std::memory_order_relaxed); d |= (x & 2) != 0; if (x & 1 && (x >> 32) >= (b >> 32)) b = x; } return b && d ? b | 2 : b; }
    void prepare (double fs, int mx); /** nur aus dem Nachrichten-Thread */ void setSettings (const std::vector<Settings>& s); void setPlan (const std::vector<std::shared_ptr<Plan>>& p); void stopp() { for (int i = 0; i < anzahl(); ++i) e[(size_t) i]->stopp(); }
    int anzahl() const { return n_.load (std::memory_order_acquire); } int aktiveStimmen() const { int n = 0; for (int i = 0; i < anzahl(); ++i) n += e[(size_t) i]->aktiveStimmen(); return n; }
    /** einzeln[Schicht] = Zeiger auf iCount Stereopaare */ void process (float* L, float* R, int n, double ppq, double bpm, bool play, double la = 0, double lb = 0, float*** einzeln = nullptr);
private:
    std::atomic<int> n_ { 0 }; double sr = 48000; int mx_ = 512; Schiene m; Settings S, S2; Reverb platte; Grenze gz; bool sDa = false, solo = false, solo2 = false; std::atomic_flag lock = ATOMIC_FLAG_INIT; Reverb saal, raum_, lang; Echo echo; Glue mc; WeichQ sumQ[2][3]; Dichte sumD; void klang(); void sichern (int k);
};
} // namespace ba
