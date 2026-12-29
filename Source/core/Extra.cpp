#include "Natur.h"
// Kino Drums, Sound FX und Beats: Schlaege im Raster und Klaenge, die auf eine Stelle im Block zielen
// Kino Drums: 0 Donner (viele Trommeln auf einmal), 1 grosse Trommel, 2 tiefe Reihe, 3 hohe Reihe, 4 gedaempfte Reihe, 5 Raender, 6 Amboss, 7 Bremstrommel, 8 Gong, 9 Becken, 10 Beckenwirbel, 11 Peitsche, 12 Trommelwirbel, 13 Pauke Grundton, 14 Pauke Quinte
// Sound FX: 0 Wind, 1 Turbine, 2 Raster ein Takt, 3 Raster zwei Takte, 4 Becken rueckwaerts, 5 abwaerts, 10 bis 15 Impacts, 20 bis 23 Sub Drops (enden auf dem Grundton), 24 und 25 Braam, 30 bis 33 Hits, 40 bis 47 Glitches
namespace ba {
Ev& Planner::kino (int bar, double p, int teil, float vel)
{
    Ev& e = add (iKino, bar * 4. + p, .5, teil, vel); e.line = e.str = (uint8_t) teil; const Chord& c = ch (bar, p); if (teil >= 13) { const int g = 40 + ((teil == 13 ? c.root : c.quint()) + 120 - 4) % 12; e.tone = (float) (teil == 14 && g < 43 ? g + 12 : g); } if (teil == 10 || teil == 12) e.len = 4; return e;
}
void Planner::extra (const Slot& sl)
{
    const int I = sl.inst; int eins = -1; jeTakt (sl, [&] (const Ctx& c)
    {
        const int b = c.bar; const double o = b * 4.; const Clip* k = clipBei (sl, b); if (! k) return; const int a = (int) std::floor (k->a + 1e-6), z = ba::mn (bars, (int) std::ceil (k->b - 1e-6)), rel = b - a; const float v = .36f + .5f * c.lv;
        if (I == iBeat) { for (int q = 0; q < 4; ++q) { Ev& e = add (I, o + q, 1, 60, ba::mn (1.f, v + .12f)); e.line = (uint8_t) c.pat; e.str = (uint8_t) (rel % 4 * 4 + q); e.len = 1; } return; }
        const auto& m = naturMuster (I, c.pat); Rng r (mix (c.seed, (uint64_t) b * 11 + 3));
        auto setz = [&] (double p, int pc, float vel, double lang) { vel = clampf (vel, .08f, 1.f); if (I == iKino) { Ev& e = kino (b, p, pc, vel); if (lang > 0 && (pc == 10 || pc == 12)) { e.len = (float) lang; e.d = lang; } return; } Ev& e = add (I, o + p, lang > 0 ? lang : 1, pc, vel); e.line = (uint8_t) pc; e.len = (float) (lang > 0 ? lang : pc >= 40 ? 1 : 4); const int g = 23 + ((p >= 4 - 1e-6 ? ch (ba::mn (bars - 1, b + 1)) : ch (b, p)).bass + 120 - 11) % 12; e.tone = (float) g; };
        auto raster = [&] (const Spur& s, const char* q) { const int N = (int) std::strlen (q); for (int i = 0; i < N; ++i) { if (q[i] == '.' || q[i] == '-') continue; const double p = 4. * i / N; const float w = v + s.v + (q[i] == 'X' ? .08f : -.10f); if (q[i] == 'r') { int l = 1; while (i + l < N && q[i + l] == '.') ++l; const int n = ba::mx (2, (int) std::lround (32. * l / N)); for (int j = 0; j < n; ++j) setz (p + 4. * l / N * j / n, s.pc, w * (.34f + .66f * (float) j / (float) n) + r.n (.03f * hU), 0); continue; } setz (p, s.pc, w + r.n (.03f * hU), 0); } };
        for (auto& s : m.s)
        {
            const char* q = takt (s.q, rel); if (q[0] != '@') { raster (s, q); continue; } const char art = q[1]; char* w = nullptr; const int n = (int) std::strtol (q + 2, &w, 10); int l = 1; if (art == 'L' && *w == ',') l = (int) std::strtol (w + 1, &w, 10); const float x = v + s.v; const bool klein = z - a < n;
            if (art == 'A' && b == a) setz (0, s.pc, x, n > 0 ? 4. * n : 0); else if (art == 'P' || art == 'R' || art == 'V' || art == 'N' || art == 'W')
            {
                /* Part-Grenzen statt Blockgrenzen: P auf die erste Eins, R bis zum Ende, V nur wenn ein Refrain oder Breakdown folgt. N und W: Schlag auf die erste Eins des naechsten Parts, W nur in Refrain und Breakdown */ int pa = -1, pb = -1; const Part* nx = nullptr; for (auto& t : PT) if (b >= t.a - .01 && b < t.b - .01) { pa = (int) std::lround (t.a); pb = (int) std::lround (t.b); } for (auto& t : PT) if (pb >= 0 && std::fabs (t.a - pb) < .01) nx = &t;
                if (pa < a) pa = a; if (pb < 0 || pb > z) { if (pb > z) nx = nullptr; pb = z; } const int L = ba::mn (n, pb - pa); const bool ziel = PT.size() < 2 || (nx && (nx->art == aRefrain || nx->art == aBreakdown)); if (art == 'N' || art == 'W') { if (b == pb - 1 && (nx || PT.size() < 2) && (art == 'N' || ziel)) { setz (4, s.pc, x, 0); eins = pb; } } else if (art == 'P') { /* hat der Part davor schon auf diese Eins geschlagen, kommt kein zweiter Hit */ if (b == pa && eins != pa) setz (0, s.pc, x, 0); } else if (L > 0 && b == pb - L && (art == 'R' || ziel)) setz (0, s.pc, x, 4. * L);
            }
            else if (art == 'T' && rel % ba::mx (1, n) == 0) setz (0, s.pc, x, 0); else if (art == 'E') { const int L = ba::mn (n, z - a); if (b == z - L) setz (0, s.pc, x, 4. * L); }
            else if (art == 'L') { if (klein ? b == z - 1 : rel % n == n - l) setz (0, s.pc, x, 4. * (klein ? 1 : l)); } else if (art == 'F' && (klein ? b == z - 1 : rel % n == n - 1)) raster (s, w);
        }
    });
    if (I == iKino) menschlich (I, 5.f, .04f);
}
}
