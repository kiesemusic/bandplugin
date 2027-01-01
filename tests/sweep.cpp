// Spielt jedes Pattern jedes Instruments (und jeden Synth-Klang) und meldet Auffaelligkeiten: stumm, zu laut, Spruenge, unendliche Werte
#include "../Source/core/Engine.h"
#include "../Source/core/Synth.h"
#include <cstdio>
using namespace ba;
int main (int c, char** v)
{
    if (c < 3) return 1; Pack a, b, d, d4, d5, d6, d7; a.open (std::string (v[1])); b.open (std::string (v[2])); { std::string q = v[2]; q.replace (q.rfind ("_2"), 2, "_3"); d.open (q); q.replace (q.rfind ("_3"), 2, "_4"); d4.open (q); q.replace (q.rfind ("_4"), 2, "_5"); d5.open (q); q.replace (q.rfind ("_5"), 2, "_6"); d6.open (q); q.replace (q.rfind ("_6"), 2, "_7"); d7.open (q); } const int nur = c > 3 ? instOf (v[3]) : -1; int fehl = 0, n = 0; auto ak = [&] (const char* s) { std::vector<Chord> C; std::string t = s; size_t p = 0; while (p < t.size()) { size_t q = t.find (' ', p); if (q == std::string::npos) q = t.size(); Chord x; parseChord (t.substr (p, q - p), x); C.push_back (x); p = q + 1; } return C; };
    const std::vector<std::vector<Chord>> CC { ak ("Am Am F F C C G G Am C/E F Fm Csus4 C G7 G#dim"), ak ("C#m7 C#m7 F#9 B Emaj7 Emaj7 A#m7b5 D#7 G#m G#m D#+ D#+ F#m/A B7 E5 E5") };
    for (int i = 0; i < iCount; ++i) if (nur < 0 || nur == i) for (int p = 0; p < patCount (i); ++p) for (int f = 0; f < 3; ++f)
    {
        Buehne e; e.pk = &a; e.pk2 = &b; e.pk3 = &d; e.pk4 = &d4; e.pk5 = &d5; e.pk6 = &d6; e.pk7 = &d7; Settings S; S.bpm = f == 0 ? 92.f : f == 1 ? 128.f : 178.f; S.kit = i == iDrums ? (p >= 9 && p <= 14) || p >= 34 ? 2 : f % 2 ? 1 : f ? 1 : 0 : 0; S.metal = .3f * (float) f; S.parts = { { 0, 4, aStrophe }, { 4, 8, aRefrain } }; Slot s; s.inst = i; s.vol = .78f; s.ueb = f - 1; s.uA = .5f; s.uT = 1; s.virt = .5f * (float) f; Clip k; k.a = 0; k.b = 4; k.pat = p; k.seed = f * 3; k.lv = f == 0 ? .3f : .6f; k.up = f - 1; s.clips.push_back (k); k.a = 4; k.b = 8; k.lv = f == 1 ? 1.f : .75f; k.tempo = f - 1; s.clips.push_back (k); S.band.push_back (s); if (i == iBass) S.bassAmp = f + 1; if (istSynth (i)) S.klang[i] = p % (int) klaenge (i).size(); if (istNatur (i)) S.klang[i] = (p + f) % (int) naturKlaenge (i).size(); S.pTon = f; S.syn[i][2] = .5f * (float) f;
        Planner pl; auto plan = pl.build (S, CC[(size_t) f % 2], (uint64_t) p + 1); int lo = 999, hi = -1; for (auto& x : plan->ev[i]) { lo = ba::mn (lo, (int) x.note); hi = ba::mx (hi, (int) x.note); }
        e.prepare (48000, 512); e.setSettings ({ S }); e.setPlan ({ plan }); std::vector<float> L (512), R (512); double ppq = 0; float pk = 0, sp = 0, lz = 0; double en[8] {}; bool nan = false; const double tot = 32 * 60 / S.bpm + 1; for (int64_t q = 0; q < tot * 48000; q += 512) { e.process (L.data(), R.data(), 512, ppq, S.bpm, ppq < 32); const int t = (int) (ppq / 4); for (float x : L) { if (! std::isfinite (x)) nan = true; pk = ba::mx (pk, std::fabs (x)); sp = ba::mx (sp, std::fabs (x - lz)); lz = x; if (t < 8) en[t] += x * x; } ppq += 512 * S.bpm / 60. / 48000; }
        int still = 0; for (double x : en) still += x < 1e-3; ++n; const bool schlecht = nan || pk > .995f || pk < .02f || still > (i == iFx ? 7 : (i == iKino && p == 16) || (i == iHarfe && p == 6) ? 6 : 1); if (schlecht) { ++fehl; printf ("%-10s %2d %-26s f%d Noten %zu [%d..%d] Spitze %.2f Sprung %.2f stille Takte %d%s\n", instId (i), p, patName (i, p).c_str(), f, plan->ev[i].size(), lo, hi, pk, sp, still, nan ? " NAN" : ""); }
    }
    printf ("%d Durchlaeufe, %d auffaellig\n", n, fehl); return 0;
}
