// Zufaellige Songs, die mitten im Spiel gewechselt werden: Speicherfehler, unendliche Werte, Haenger nach dem Stopp
#include "../Source/core/Engine.h"
#include <cstdio>
using namespace ba;
int main (int c, char** v)
{
    if (c < 4) return 1; Pack a, b; a.open (std::string (v[1])); b.open (std::string (v[2])); Rng r (5); const char* AK[] = { "Am", "F", "C", "G", "Em", "Dm", "Bb", "F#m7b5", "D/F#", "E5", "Asus4", "Ebmaj7" }; int fehl = 0; Buehne e; Pack d; if (c > 4) d.open (std::string (v[4])); Pack d4; if (c > 5) d4.open (std::string (v[5])); e.pk4 = &d4; e.pk = &a; e.pk2 = &b; e.pk3 = &d; float still = 0;
    for (int n = 0; n < atoi (v[3]); ++n)
    {
        const double sr = n % 3 == 0 ? 44100 : n % 3 == 1 ? 48000 : 96000; const int blk = n % 4 == 0 ? 64 : n % 4 == 1 ? 511 : 1024; e.prepare (sr, blk); double bpm = r.u (70, 190), ppq = r.i (20); std::vector<float> L ((size_t) blk), R ((size_t) blk); float pk = 0; bool nan = false;
        for (int w = 0; w < 7; ++w)
        {
            std::vector<Settings> SS; std::vector<Chord> C; const int nl = 1 + r.i (3); for (int ly = 0; ly < nl; ++ly) { Settings S; S.lay = ly; S.wahl[0] = r.i (9); S.wahl[1] = r.i (13); S.vokal = r.i (5) - 1; S.bpm = (float) bpm; S.kit = r.i (3); S.ekit = r.i (10); S.metal = r.u(); S.bassAmp = r.i (4); S.kino = r.u(); S.sumDruck = r.u(); if (! ly) for (int i = 0; i < 24; ++i) { Chord q; parseChord (AK[r.i (12)], q); C.push_back (q); } S.parts = { { 0, 6, aStrophe }, { 6, 12, aRefrain } };
            for (int i = 0; i < iCount; ++i) { S.klang[i] = r.i (18); S.hallL[i] = r.u(); S.druck[i] = r.u(); S.eqAn[i] = r.p (.4f); for (auto& q : S.eq[i]) q = { r.u (20, 18000), r.u (-18, 18), r.u (.3f, 6) }; for (float& x : S.syn[i]) x = r.u(); if (r.p (ly ? .15f : .4f)) { Slot s; s.inst = i; s.vol = r.u (.3f, .9f); s.solo = r.p (.05f); s.mute = r.p (.05f); s.uA = r.u(); s.uT = r.u(); if (r.p (.5f)) for (int q = 0; q < 12; ++q) s.kurve.push_back (r.u()); for (double q = 0; q < 12;) { Clip k; k.a = q; k.b = q + 2 + r.i (5); k.lv = r.u (.2f, 1); k.pat = r.i (patCount (i)); k.seed = r.i (9); k.tempo = r.i (3) - 1; k.up = r.i (5) - 2; for (int q = r.i (4); q > 0; --q) k.ed.push_back ({ r.i (4), (float) r.i (16) * .25f, r.u (.1f, 3), r.u(), r.p (.7f), r.i (8) - 4, i == iDrums ? r.i (17) : 40 + r.i (40) }); s.clips.push_back (k); q = k.b; } S.band.push_back (s); } } for (float& x : S.dAtt) x = r.u (-1, 1); for (float& x : S.dSus) x = r.u (-1, 1); SS.push_back (S); }
            Planner p; e.setSettings (SS); e.setPlan (p.alle (SS, C, (uint64_t) w + 1)); const bool lp = r.p (.5f); const double la = r.i (5) * 4., lb = la + 4 * (1 + r.i (4)); const int N = (int) (r.u (.2f, .9f) * sr / blk); for (int q = 0; q < N; ++q) { e.process (L.data(), R.data(), blk, ppq, bpm, true, lp ? la : 0, lp ? lb : 0); if (r.p (.004f)) e.e[0]->schlag (r.i (2), r.i (10), r.u()); for (float x : L) { nan |= ! std::isfinite (x); pk = std::max (pk, std::fabs (x)); } ppq += blk * bpm / 60 / sr; if (lp && ppq >= lb) ppq -= lb - la; if (ppq > 46) ppq = 0; } if (r.p (.3f)) ppq = r.i (40);
        }
        for (int q = 0; q < (int) (9 * sr / blk); ++q) { e.process (L.data(), R.data(), blk, ppq, bpm, false); } still = 0; for (float x : L) still = std::max (still, std::fabs (x)); if (nan || pk > 1.01f || still > .003f || e.aktiveStimmen()) { ++fehl; printf ("Durchlauf %d: Spitze %.2f, danach %.5f, Stimmen %d%s\n", n, pk, still, e.aktiveStimmen(), nan ? " NAN" : ""); }
    }
    printf ("%s Durchlaeufe, %d auffaellig\n", v[3], fehl); return fehl > 0;
}
