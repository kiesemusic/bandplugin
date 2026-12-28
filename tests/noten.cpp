// Was im Notenfenster steht, klingt auch: Schlagzeug-Bearbeitungen in jedem Teil, bei jeder Intensitaet
#include "../Source/core/Plan.h"
#include <cstdio>
#include <set>
using namespace ba;
int main()
{
    int f = 0; std::vector<Chord> C; for (int i = 0; i < 32; ++i) { Chord c; parseChord (i % 4 < 2 ? "Am" : "F", c); C.push_back (c); }
    auto spiel = [&] (std::vector<Edit> ed, int inst, int pat, int art, float lv, std::vector<float> kv, int a, int b, float uT) { Settings S; S.bpm = 120; Slot s; s.inst = inst; s.uT = uT; Clip c; c.a = a; c.b = b; c.pat = pat; c.lv = lv; c.ed = ed; s.clips = { c }; s.kurve = kv; S.band = { s }; S.parts = { { 0, (double) a, aIntro }, { (double) a, (double) b, art } }; Planner p; return p.build (S, C, 1)->ev[inst]; };
    for (int pat = 0; pat < patCount (iDrums); ++pat) for (int art : { aStrophe, aRefrain, aIntro }) for (float k : { .3f, .7f, 1.f })
    {
        // wie im Fenster: 4 Takte bei .7, alle Haende loeschen, nur Kick bleibt
        auto B = [&] { Settings S; S.bpm = 120; Slot s; s.inst = iDrums; s.uA = .35f; s.uT = .3f; Clip c; c.b = 4; c.pat = pat; s.clips = { c }; S.band = { s }; S.parts = { { 0, 4, art } }; std::vector<Chord> K (C.begin() + 8, C.begin() + 16); Planner p; S.wege = { { 4, 4 } }; return p.build (S, K, 1)->ev[iDrums]; }();
        std::vector<Edit> ed; for (auto& e : B) if (e.note != 0) { Edit d; d.neu = false; d.b = (int) (e.t / 4 + 1e-6); d.p = (float) (e.t - d.b * 4.); d.ref = e.note; ed.push_back (d); } if (ed.empty()) continue;
        auto V = spiel (ed, iDrums, pat, art, .7f, std::vector<float> (16, k), 4, 12, .0f); int fremd = 0, kick = 0; for (auto& e : V) { if (e.note != 0) ++fremd; else ++kick; } int soll = 0; for (auto& e : B) soll += e.note == 0; if (fremd || kick != soll * 2) { ++f; if (f < 12) printf ("Pattern %d Teil %d Intensitaet %.1f: %d fremde Schlaege, Kick %d statt %d\n", pat, art, k, fremd, kick, soll * 2); }
    }
    printf ("Fehler: %d\n", f); return f > 0;
}
