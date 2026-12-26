// Klang: Stimmen, Amps, Mischpult. Laeuft komplett im Audio-Thread ohne Speicheranforderungen nach prepare().
#pragma once
#include "Plan.h"
#include "Synth.h"
#include "Pack.h"
#include <atomic>
namespace ba {
struct Pluck
{
    const Smp* s = nullptr; double pos = 0; float cents = 0, g = 1; Bend b[4]; int nb = 0; int64_t t0 = 0, on = 0, off = 0, chk = -1; float rel = .05f, chT = .015f, chL = 0; uint8_t inst = 0, line = 0, str = 0, art = 0; double ev = 0; float pl = 1, pr = 1, hi = 1, z[2] {}, vib = 0, decay = 0; int comb = 0; float ko = 0, dA = 0, dS = 0; int bus = 0; bool aktiv = false, eins = false;
};
struct Bow
{
    struct Kopf { double pos = 0; float g = 0; }; const Smp* s = nullptr; Kopf a, b; bool x = false; int xn = 0, xl = 1; float rho = 0; int64_t on = 0, fin = 0, fout = -1, relAt = -1; int fl = 1, ol = 1; float rel = .3f, note = 0, cent = 0, g = 1; float bv = 0, nv = 0; int64_t bt = 0, nt = 0; int bw = 1, nw = 1; float dip = 0; uint8_t inst = 0, line = 0, str = 0, layer = 0; int layers = 1; bool solo = false, aktiv = false, stumm = false; float z[2] {}, pl = 1, pr = 1; double end = 0; Rng r { 1 }; float ein = .2f; bool trem = false; float ph = 0, sg = 1;
};
class Engine
{
public:
    const Pack* pk = nullptr; const Pack* pk2 = nullptr; const std::vector<Smp>& hol (const std::string& n) const { auto& a = pk->get (n); return a.empty() && pk2 ? pk2->get (n) : a; } Settings S; // S nur ueber setSettings aendern
    void prepare (double sampleRate, int maxBlock);
    void setPlan (std::shared_ptr<Plan> p) { std::shared_ptr<Plan> weg; while (lock.test_and_set (std::memory_order_acquire)) {} weg = std::move (alt); p.swap (neu); neuDa = true; lock.clear (std::memory_order_release); } // Altes wird hier freigegeben, nie im Audio-Thread
    void setSettings (const Settings& s) { while (lock.test_and_set (std::memory_order_acquire)) {} S2 = s; sDa = true; lock.clear (std::memory_order_release); }
    /** out wird ueberschrieben. einzeln: optionale Einzelspuren (iCount Stereopaare) fuer Druck und Pruefung */
    void process (float* L, float* R, int n, double ppq, double bpm, bool play, float** einzeln = nullptr);
    void stopp() { reset = true; }
    std::atomic<float> meter[iCount * 2 + 2] {}, gr[iCount + 1] {}, trom[8] {}; std::atomic<float> peak { 0 }; int aktiveStimmen() const { return zahl.load(); }
    float lautKorr[iCount]; int rohBus = -1; // Kalibrierung
private:
    double sr = 48000; int64_t uhr = 0; double ppq0 = -1e9; bool spielt = false; std::atomic<bool> reset { false }; std::atomic<int> zahl { 0 };
    std::shared_ptr<Plan> plan, neu, alt; Settings S2; bool neuDa = false, sDa = false; std::atomic_flag lock = ATOMIC_FLAG_INIT;
    static constexpr int NP = 220, NB = 72; std::vector<Pluck> P; std::vector<Bow> B; size_t idx[iCount] {}; struct Mem { int id[9] {}; int w = 0; }; std::vector<Mem> mem;
    enum { bMetL, bMetR, bCruL, bCruR, bClean, bLead, bBass, bPiano, bAco, bDrums, bEns, bViolin, bViola, bCello, bKb, bPad, bLead2, bPluck, bArp, bSBass, bOrg, bCount }; std::vector<float> buf[bCount][2]; float rest[bCount] {}; 
    Amp aM[2], aC[2], aCl, aL, aB; Fir fM[2], fC[2], fCl, fL, fB, preM[2], preL; Biquad q[bCount][2][5]; Comp co[iCount]; Biquad mq[iCount][2][4], sumQ[2][3]; Druck dru[iCount], sumD; SynthMaschine syn; Biquad tiefQ[iCount][2]; Transient tr[iCount]; DeHarsh dh[iCount]; Biquad teil[2], box[2][2][2], bLow[4], mLow[2][3]; Reverb saal, raum_; Echo echo; Comp mc, cc; Pole duck[iCount]; float envL[2] {}; int bAmp = -1; float bDrive = -1, gDrive = -1; float  ziel[iCount * 2] {}; Rng rng { 77 }; 
    const Smp* waehle (const std::vector<Smp>& L, int note, int dyn, int st, int nah, int key);
    void starte (const Ev& e, double delay, double spb); void bogen (const Ev& e, double delay, double spb); void ampBass(); void klang(); void wechsel (double bpm);
    void rendere (int n, double ppq, double spb); void rendereBow (Bow& v, int n, double ppq, double dppq);
    float bowPitch (const Bow& v, int64_t t) const; void sprung (Bow& v, double st); double andocken (const Bow& neu_, double p, const Bow* alt_, double st, float& rho);
};
} // namespace ba
