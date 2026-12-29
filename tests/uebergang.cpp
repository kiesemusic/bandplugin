#include "../Source/core/Plan.h"
#include <cstdio>
using namespace ba;
int main() { Planner pl; Settings S; S.bpm = 140; std::vector<Chord> C; for (int i = 0; i < 96; ++i) { Chord c; parseChord (i % 4 < 2 ? "Em" : "C", c); C.push_back (c); }
 S.parts = { { 0, 4, aIntro }, { 4, 12, aStrophe }, { 12, 16, aPre }, { 16, 24, aRefrain }, { 24, 32, aStrophe }, { 32, 40, aRefrain }, { 40, 44, aBreakdown }, { 44, 48, aRefrain } };
 int k = 0; for (auto& p : patterns()) { if (p.inst != iFx) continue; const int nr = k++; if (std::string (p.cat) != "Part-Übergang") continue; Settings T = S; Slot s; s.inst = iFx; for (auto& t : S.parts) { Clip c; c.a = t.a; c.b = t.b; c.pat = nr; s.clips.push_back (c); } T.band = { s }; std::vector<Settings> V { T }; auto P = pl.alle (V, C, 1); printf ("%-46s", p.name); for (auto& e : P[0]->ev[iFx]) printf (" %s%g", e.note < 6 ? "R" : e.note < 20 ? "H" : "S", e.t / 4 + 1); puts (""); } }
