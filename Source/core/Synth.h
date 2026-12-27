// Synthies: bandbegrenzte Oszillatoren, Wavetables mit Uebergang, FM, Filter, Huellkurven, Chorus, Rotor. Laeuft im Audio-Thread ohne Speicheranforderung.
#pragma once
#include "Plan.h"
namespace ba {
enum Welle { wSaege, wPuls, wDreieck, wSinus, wWeich, wGlas, wAah, wOoh, wHohl, wDigital, wOrgel, wSaiten, wGlocke, wAnzahl };
struct Osz { int w = wSaege, w2 = -1, n = 1; float semi = 0, det = 0, lev = 1, breit = .5f; };
struct Klang
{
    const char* name = ""; const char* kat = ""; Osz o[2]; int no = 1; float sub = 0, rausch = 0, fm = 0, fmR = 2, fmD = .3f, fmS = 0; int ft = 0; float cut = 4000, res = .15f, env = 0, key = .4f, fa = .005f, fd = .4f, fs = .3f, fr = .3f, a = .005f, d = .4f, s = .8f, r = .3f; float lr = .2f, lp = 0, lc = 0, la = 0, lm = 0, vib = 0, pw = .5f, drift = 4, drive = 0, gleit = 0, cho = .3f, crush = 0, pump = 0, rotor = 0, klick = 0, perc = 0, gain = 1, hall = 0, echo = 0, pitchE = 0, pitchD = .05f; bool mono = false;
    Klang (const char* nm, const char* kt) : name (nm), kat (kt) {}
    Klang& osz (int w, int n, float det, float lev = 1, float semi = 0, int w2 = -1, float breit = .6f) { Osz& q = o[no0]; q.w = w; q.w2 = w2; q.n = n; q.det = det; q.lev = lev; q.semi = semi; q.breit = breit; no = ++no0; return *this; }
    Klang& filter (float c, float rs, float e = 0, float fa_ = .005f, float fd_ = .4f, float fs_ = .3f, float k = .4f, int typ = 0) { cut = c; res = rs; env = e; fa = fa_; fd = fd_; fs = fs_; key = k; ft = typ; fr = .3f; return *this; }
    Klang& amp (float a_, float d_, float s_, float r_) { a = a_; d = d_; s = s_; r = r_; fr = r_; return *this; }
    Klang& lfo (float rate, float cutO, float morph = 0, float trem = 0, float vibC = 0) { lr = rate; lc = cutO; lm = morph; la = trem; vib = vibC; return *this; }
    Klang& fmod (float idx, float ratio, float dec, float sus = 0) { fm = idx; fmR = ratio; fmD = dec; fmS = sus; return *this; }
    Klang& fx (float ch, float hl = 0, float ec = 0, float dr = 0) { cho = ch; hall = hl; echo = ec; drive = dr; return *this; }
    template <class F> Klang& mit (F f) { f (*this); return *this; }
private: int no0 = 0;
};
const std::vector<Klang>& klaenge (int inst); // iPad .. iPulse
struct SynSt { double ph[2][7]; float amp = 0, fe = 0, fmE = 1, pcE = 1, kl = 1; int as = 0, fst = 0; float z[2][4] {}; };
struct SynV { bool an = false; int inst = 0, note = 0; const Klang* k = nullptr; SynSt s; double t0 = 0, off = 0; int64_t on = 0, aus = 0; float vel = .7f, pan = 0, note0 = 0, lp = 0, rnd = 0, cent = 0; double fmP = 0, subP = 0, pcP = 0; Bend b[4]; int nb = 0; bool stirbt = false; float hold = 1; int64_t start = 0; Rng r { 1 }; };
struct SynBus { std::vector<float> d[2]; int w = 0; double ph = 0, rp = 0; float ch = 0, z[4] {}, halt[2] {}; int hz = 0; float rate = .8f; };
class SynthMaschine
{
public:
    void prepare (double fs, int mx); void note (const Ev& e, double delay, double spb, const Settings& S, int64_t uhr); void still (int64_t uhr, bool hart, int inst = -1); void aus (int inst, int note, int64_t t) { for (auto& v : V) if (v.an && v.inst == inst && (int) (v.note + .5f) == note && v.aus > t) v.aus = t; } int aktiv() const { int n = 0; for (auto& v : V) n += v.an; return n; }
    /** schreibt die Synth-Instrumente in L[i], R[i] (i = 0 fuer iPad) */
    void render (float* const* L, float* const* R, int n, double ppq, double bpm, bool play, const Settings& S, int64_t uhr, bool* da);
private:
    static constexpr int NV = 72; std::vector<SynV> V; SynBus bus[7]; double sr = 48000; float letzte[7] {}; 
};
} // namespace ba
