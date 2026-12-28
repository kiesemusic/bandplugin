// Prueft die gezeichneten Uebergaenge und ersetzte Patterns fuer jedes Pattern: ab wann aendert sich etwas, und bleibt davor alles gleich?
#include "../Source/core/Plan.h"
#include <cstdio>
#include <set>
using namespace ba;
int main()
{
    std::vector<Chord> C; for (auto* n : { "Am", "Am", "F", "F", "C", "C", "G", "G", "Am", "Am", "F", "F", "C", "G/B", "Dm", "G", "Am", "Am", "F", "F", "C", "C", "G", "G", "Am", "Am", "F", "F", "C", "C", "G", "G" }) { Chord c; parseChord (n, c); C.push_back (c); }
    auto plan = [&] (int inst, int pat, double len, bool leer) { Settings S; S.bpm = 120; S.kit = pat % 3; S.parts = { { 0, 8, aStrophe }, { 8, 16, aRefrain } }; Slot s; s.inst = inst; Clip a; a.a = 0; a.b = 8; a.pat = pat; if (leer) { Edit e; e.neu = false; e.k = kLeer; a.ed.push_back (e); for (int b = 0; b < 4; ++b) { Edit n; n.b = b; n.p = 1; n.d = .5f; n.k = istSchlag (inst) ? 0 : 101; n.ref = istSchlag (inst) ? 1 : 50; a.ed.push_back (n); } } Clip b = a; b.a = 8; b.b = 16; b.ed.clear(); s.clips = { a, b }; s.kurve.assign (16, .55f); for (int i = 8; i < 16; ++i) s.kurve[(size_t) i] = .9f; S.band.push_back (s); if (len >= 0) S.wege = { { 8 - len, 8 } }; Planner p; auto P = p.build (S, C, 7); std::set<std::pair<int, int>> E; for (auto& e : P->ev[inst]) { if (! std::isfinite (e.t) || ! std::isfinite (e.vel) || e.t < 0) printf ("KAPUTT %s %d\n", instId (inst), pat); E.insert ({ (int) std::lround (e.t * 48), e.note }); } return E; };
    int schlecht = 0; for (int i = 0; i < iCount; ++i)
    {
        printf ("%-14s", instId (i)); for (double len : { .25, .5, 1., 2., 4. }) { int wirkt = 0, frueh = 0, n = patCount (i); double sum = 0; for (int p = 0; p < n; ++p) { auto A = plan (i, p, 0, false), B = plan (i, p, len, false); double t = 1e9; for (auto& x : A) if (! B.count (x)) t = std::min (t, x.first / 48.); for (auto& x : B) if (! A.count (x)) t = std::min (t, x.first / 48.); if (t < 1e8) { ++wirkt; sum += (32 - t) / 4; if (t < 32 - std::ceil (len) * 4 - .01) ++frueh; } } printf ("  %4.2f: %2d/%2d ab %.2f%s", len, wirkt, n, wirkt ? sum / wirkt : 0, frueh ? " ZU FRUEH" : ""); schlecht += frueh; }
        int fremd = 0, fehlt = 0; /* Sound FX und Beats haben keine Noten zum Ersetzen */ for (int p = 0; p < (istEffekt (i) ? 0 : patCount (i)); ++p) { auto B = plan (i, p, 0, true); int gut = 0; for (auto& x : B) if (x.first < 32 * 48) { if ((x.first / 48.) - 4 * std::floor (x.first / 192.) == 1.) ++gut; else ++fremd; } if (gut < 8) ++fehlt; } printf ("  | ersetzt: fremd %d, fehlt %d\n", fremd, fehlt); schlecht += fremd + fehlt;
    }
    printf ("Fehler %d\n", schlecht); return schlecht != 0;
}
