// Pulses: jeder Ton besteht aus drei getrennt verzerrten Schichten (sauberer Bass, dreckige Mitte, tickende Hoehen). Dahinter Bewegung, Breite und Pumpen auf der ganzen Spur
#pragma once
#include "Synth.h"
namespace ba {
struct PKlang { const char* name; int osz; float det; int n; float fm, fmR, dreck; int art; float cut, env, res, dec, sus, tief, oben; int obenArt; float beweg, tempo, breit, crush, gain; };
const std::vector<PKlang>& pulsKlaenge();
class PulsMaschine
{
public:
    void prepare (double fs); void note (const Ev& e, double delay, double spb, const Settings& S, int64_t uhr); void still (int64_t uhr, bool hart); void aus (int note, int64_t t) { for (auto& v : V) if (v.an && (int) (v.note + .5f) == note && v.aus > t) v.aus = t; } int aktiv() const { int n = 0; for (auto& v : V) n += v.an; return n; }
    bool render (float* L, float* R, int n, double ppq, double bpm, bool play, const Settings& S, int64_t uhr);
private:
    struct St { bool an = false; double p[7] {}, sub = 0, fm = 0, top = 0; int64_t on = 0, aus = 0; float amp = 0, vel = .7f, ton = 0, pan = 0, note = 40, hoch = 1; const PKlang* k = nullptr; float z[2][6] {}, tz[2][2] {}, alt[2] {}, halt = 0; int hz = 0; Rng r { 1 }; bool stirbt = false, akkord = false; };
    static constexpr int NV = 24; std::vector<St> V; double sr = 48000; float ap[2][6] {}, rueck[2] {}, dc[2][2] {}, hp[2][2] {}, env = 0; double lf[3] {}; std::vector<float> dl[2]; int dw = 0, hz = 0; float rest = 0, hl[2] {};
};
}
