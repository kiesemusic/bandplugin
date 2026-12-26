// Zufaellige Songs, die mitten im Spiel gewechselt werden: Speicherfehler, unendliche Werte, Haenger nach dem Stopp
#include "../Source/core/Engine.h"
#include <cstdio>
using namespace ba;
int main (int c, char** v)
{
    if (c < 4) return 1; Pack a, b; a.open (std::string (v[1])); b.open (std::string (v[2])); Rng r (5); const char* AK[] = { "Am", "F", "C", "G", "Em", "Dm", "Bb", "F#m7b5", "D/F#", "E5", "Asus4", "Ebmaj7" }; int fehl = 0; Engine e; e.pk = &a; e.pk2 = &b; float still = 0;
    for (int n = 0; n < atoi (v[3]); ++n)
    {
        const double sr = n % 3 == 0 ? 44100 : n % 3 == 1 ? 48000 : 96000; const int blk = n % 4 == 0 ? 64 : n % 4 == 1 ? 511 : 1024; e.prepare (sr, blk); double bpm = r.u (70, 190), ppq = r.i (20); std::vector<float> L ((size_t) blk), R ((size_t) blk); float pk = 0; bool nan = false;
        for (int w = 0; w < 7; ++w)
        {
            Settings S; S.bpm = (float) bpm; S.kit = r.i (3); S.ekit = r.i (10); S.metal = r.u(); S.bassAmp = r.i (4); S.kino = r.u(); S.sumDruck = r.u(); std::vector<Chord> C; for (int i = 0; i < 24; ++i) { Chord q; parseChord (AK[r.i (12)], q); C.push_back (q); } S.parts = { { 0, 6, aStrophe }, { 6, 12, aRefrain } };
            for (int i = 0; i < iCount; ++i) { S.klang[i] = r.i (18); S.druck[i] = r.u(); S.eqAn[i] = r.p (.4f); for (auto& q : S.eq[i]) q = { r.u (20, 18000), r.u (-18, 18), r.u (.3f, 6) }; for (float& x : S.syn[i]) x = r.u(); if (r.p (.4f)) { Slot s; s.inst = i; s.vol = r.u (.3f, .9f); s.solo = r.p (.05f); s.mute = r.p (.05f); for (double q = 0; q < 12;) { Clip k; k.a = q; k.b = q + 2 + r.i (5); k.lv = r.u (.2f, 1); k.pat = r.i (patCount (i)); k.seed = r.i (9); k.tempo = r.i (3) - 1; k.up = r.i (5) - 2; s.clips.push_back (k); q = k.b; } S.band.push_back (s); } } for (float& x : S.dAtt) x = r.u (-1, 1); for (float& x : S.dSus) x = r.u (-1, 1);
            Planner p; e.setSettings (S); e.setPlan (p.build (S, C, (uint64_t) w + 1)); const int N = (int) (r.u (.2f, .9f) * sr / blk); for (int q = 0; q < N; ++q) { e.process (L.data(), R.data(), blk, ppq, bpm, true); for (float x : L) { nan |= ! std::isfinite (x); pk = std::max (pk, std::fabs (x)); } ppq += blk * bpm / 60 / sr; if (ppq > 46) ppq = 0; } if (r.p (.3f)) ppq = r.i (40);
        }
        for (int q = 0; q < (int) (9 * sr / blk); ++q) { e.process (L.data(), R.data(), blk, ppq, bpm, false); } still = 0; for (float x : L) still = std::max (still, std::fabs (x)); if (nan || pk > 1.01f || still > .003f || e.aktiveStimmen()) { ++fehl; printf ("Durchlauf %d: Spitze %.2f, danach %.5f, Stimmen %d%s\n", n, pk, still, e.aktiveStimmen(), nan ? " NAN" : ""); }
    }
    printf ("%s Durchlaeufe, %d auffaellig\n", v[3], fehl); return fehl > 0;
}
