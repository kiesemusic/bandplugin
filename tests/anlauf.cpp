// Prueft die Ankuendigungen: jedes Pattern jedes Instruments, 1/2 bis 6 Takte vor dem Einsatz. Klingt etwas, bleibt es davor still, bleibt danach alles beim Alten?
#include "../Source/core/Plan.h"
#include <cstdio>
#include <set>
using namespace ba;
int main()
{
    std::vector<Chord> C; for (int k = 0; k < 2; ++k) for (auto* n : { "Am", "Am", "F", "F", "C", "C", "G", "G", "Am", "Am", "F", "F", "C", "G/B", "Dm", "G" }) { Chord c; parseChord (n, c); C.push_back (c); }
    int schlecht = 0; for (int i = 0; i < iCount; ++i)
    {
        printf ("%-14s", instId (i)); for (double vor : { .5, 1., 1.5, 6. }) for (int tempo : { 0, 1 })
        {
            int stumm = 0, frueh = 0, fehlt = 0; for (int p = 0; p < patCount (i); ++p)
            {
                auto plan = [&] (double v) { Settings S; S.bpm = 120; S.parts = { { 0, 8, aStrophe }, { 8, 16, aRefrain } }; S.wege = { { 7.5, 8, true } }; Slot g; g.inst = i == iPiano ? iAco : iPiano; Clip a; a.b = 8; g.clips = { a }; g.kurve.assign (16, .5f); Slot s; s.inst = i; Clip b; b.a = 8; b.b = 16; b.pat = p; b.tempo = tempo; b.vor = v; s.clips = { b }; s.kurve.assign (16, .5f); for (int q = 8; q < 16; ++q) s.kurve[(size_t) q] = .9f; S.band = { g, s }; Planner P; return P.build (S, C, 7)->ev[i]; };
                auto A = plan (0), B = plan (vor); int n = 0; for (auto& e : B) { if (! std::isfinite (e.t) || e.d <= 0) ++schlecht; if (e.t < 32 - vor * 4 - 1e-6) ++frueh; else if (e.t < 32 - 1e-6) ++n; } if (! n) ++stumm; int na = 0, nb = 0; for (auto& e : A) na += e.t >= 32 - 1e-6; for (auto& e : B) nb += e.t >= 32 - 1e-6; if (std::abs (na - nb) > na / 6 + 2) ++fehlt; for (auto& e : A) if (e.t < 32 - 1e-6) ++schlecht;
            }
            printf (" | %.1f%s still %d frueh %d danach %d", vor, tempo ? "x2" : "", stumm, frueh, fehlt); schlecht += frueh + fehlt;
        }
        printf (" von %d\n", patCount (i));
    }
    printf ("Fehler %d\n", schlecht); return schlecht != 0;
}
