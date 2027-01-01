// Solostimmen: jedes Pattern mit jedem Klang, in allen Parts und Intensitaeten: nie zwei Toene zugleich, immer im Umfang der Aufnahmen, mitschwingender Ton reibt nicht
#include "../Source/core/Engine.h"
#include <cstdio>
using namespace ba;
int main()
{
    for (int p = 0; p < patCount (iSolo); ++p) { int k = 0; for (auto& x : patterns()) if (x.inst == iSolo && k++ == p) printf ("%d %s / %s\n", p, x.cat, x.name); }
    int fehl = 0, n = 0, reib = 0, lang = 0, wechsel = 0; const char* CC[] = { "C G Am F", "Am F C G", "C#m7 F#9 Emaj7 G#m", "Dm Bb F C/E", "Ebmaj7 Cm7 Fm7 Bb7", "Bm E7 A F#m", "Em C D B" };
    for (auto* cc : CC) for (int p = 0; p < patCount (iSolo); ++p) for (int kl = 0; kl < 3; ++kl) for (int f = 0; f < 3; ++f)
    {
        std::vector<Chord> C; std::string t = cc; size_t a = 0; while (a < t.size()) { size_t q = t.find (' ', a); if (q == std::string::npos) q = t.size(); Chord c; parseChord (t.substr (a, q - a), c); C.push_back (c); C.push_back (c); a = q + 1; } { auto D = C; C.insert (C.end(), D.begin(), D.end()); }
        Settings S; S.bpm = 70 + 30.f * (float) f; S.klang[iSolo] = kl; S.parts = { { 0, 4, aStrophe }, { 4, 8, aRefrain } }; Slot s; s.inst = iSolo; s.vol = .7f; s.virt = .5f * (float) f; for (int k = 0; k < 2; ++k) { Clip c; c.a = k * 4; c.b = c.a + 4; c.pat = p; c.seed = f * 3; c.lv = .3f + .3f * (float) f; s.clips.push_back (c); } S.band = { s };
        std::vector<Settings> SS { S }; Planner pl; auto plan = pl.alle (SS, C, 1); auto E = plan[0]->ev[iSolo]; std::stable_sort (E.begin(), E.end(), [] (const Ev& x, const Ev& y) { return x.t < y.t; }); if (E.empty()) { printf ("LEER %s Pattern %d Klang %d\n", cc, p, kl); ++fehl; } const int lo[] = { 56, 43, 57 }, hi[] = { 79, 63, 81 };
        for (size_t i = 0; i < E.size(); ++i) { ++n; const auto& e = E[i]; const bool kurz = p >= 17; if (kurz != (e.art == 4)) { printf ("ART Pattern %d\n", p); ++fehl; } const int kl_ = kurz && kl == 1 ? 0 : kl; if (e.note < lo[kl_] - 1 || e.note > hi[kl_] + 1) { printf ("UMFANG %s Pattern %d Klang %d Ton %d\n", cc, p, kl, e.note); ++fehl; } if (i && E[i - 1].t + E[i - 1].d > e.t + .26 ) { printf ("ZWEI %s Pattern %d Klang %d bei %.2f: %d %.2f+%.2f\n", cc, p, kl, e.t, E[i - 1].note, E[i - 1].t, E[i - 1].d); ++fehl; } if (i && E[i - 1].t > e.t - .05) { printf ("GLEICHZEITIG %d\n", p); ++fehl; }
            if (p == 0) { ++lang; wechsel += i && E[i - 1].note != e.note; for (double b = e.t; b < e.t + e.d - .3; b += 2) { const auto& c = C[(size_t) std::min<double> ((double) C.size() - 1, b / 2)]; const int iv = ((e.note - c.root) % 12 + 12) % 12; reib += iv == 1 || iv == 6; } } }
    }
    printf ("%d Toene, mitschwingend: %d Toene, %d Wechsel, %d reibende Halbtakte\nFehler %d\n", n, lang, wechsel, reib, fehl); return fehl || reib;
}
