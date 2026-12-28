// Zufaellige Songs durch die Planung schicken (mit -fsanitize=address,undefined uebersetzen)
#include "../Source/core/Engine.h"
#include <cstdio>
using namespace ba;
int main (int c, char** v)
{
    const int N = c > 1 ? atoi (v[1]) : 400; Rng r (77); const char* AK[] = { "Am", "F", "C", "G", "Em", "Dm", "Bb", "F#m7b5", "C#dim", "Ebmaj7", "G7", "Asus4", "D/F#", "E5", "B7#9", "Abadd9", "C+", "Gm9" }; size_t ev = 0, schlecht = 0;
    for (int n = 0; n < N; ++n)
    {
        Settings S; S.bpm = r.u (45, 215); S.kit = r.i (3); S.ekit = r.i (10); S.bassAmp = r.i (4); S.bassArt = r.i (2); S.kino = r.u(); S.dbl = r.i (3); const int bars = 1 + r.i (40); std::vector<Chord> C; for (int i = 0; i < bars * 2; ++i) { Chord q; if (r.p (.08f)) { q.leer = true; q.name = "-"; } else parseChord (AK[r.i (18)], q); C.push_back (q); } double a = 0; while (a < bars + 4 && r.p (.95f)) { const double b = a + 1 + r.i (9); S.parts.push_back ({ a, b, r.i (9) }); a = b + (r.p (.2f) ? 1 : 0); }
        for (int i = 0; i < iCount; ++i) if (r.p (.45f)) { Slot s; s.inst = i; s.ueb = r.i (5) - 1; s.uA = r.u(); s.uT = r.u(); s.virt = r.u(); s.human = r.u() * 1.15f; if (r.p (.4f)) for (int k = r.i (bars + 3); k > 0; --k) s.kurve.push_back (r.u()); double q = r.i (4); while (q < bars + 3) { Clip k; k.a = q; k.b = q + 1 + r.i (12); k.lv = r.u(); k.pat = r.i (patCount (i)); k.seed = r.i (50); k.tempo = r.i (3) - 1; k.up = r.i (19) - 9; for (int q = r.p (.3f) ? r.i (9) : 0; q > 0; --q) k.ed.push_back ({ r.i (4), r.u (0, 4), r.u (.01f, 5), r.u(), r.p (.6f), r.i (10) - 5, i == iDrums ? r.i (20) : r.i (120) }); s.clips.push_back (k); q = k.b + (r.p (.3f) ? r.i (4) : 0); } S.band.push_back (s); }
        Planner p; auto P = p.build (S, C, (uint64_t) n + 1); for (int i = 0; i < iCount; ++i) { double t = -1; for (auto& e : P->ev[i]) { ++ev; if (! std::isfinite (e.t) || ! std::isfinite (e.d) || e.t < t - 1e-9 || e.d < 0 || (! istSchlag (i) && (e.note < 12 || e.note > 115))) { if (schlecht++ < 12) printf ("Song %d %s t %.3f d %.3f Note %d\n", n, instId (i), e.t, e.d, e.note); } t = e.t; } }
    }
    printf ("%d Songs, %zu Noten, %zu auffaellig\n", N, ev, schlecht); return schlecht > 0;
}
