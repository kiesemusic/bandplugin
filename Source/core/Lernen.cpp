// Eigene Aufnahmen: Spielarten je Note und die Uebertragung vom Lernpattern auf beliebige Akkorde
#include "Plan.h"
#include "Natur.h"
#include <map>
#include <algorithm>
namespace ba {
const std::vector<std::pair<int, const char*>>& spielarten (int i)
{
    using L = std::vector<std::pair<int, const char*>>; static const L leer, gtr { { 0, "Klingend" }, { 1, "Palm Mute" }, { 2, "Kurz" }, { 3, "Crunch" }, { 4, "Crunch kurz" }, { 5, "Clean" }, { 6, "Lead" } }, bass { { 0, "Normal" }, { 1, "Ghost" }, { 2, "Vibrato" } }, aco { { 0, "Offen" }, { 1, "Abgedämpft" } }, ens { { 0, "Lang" }, { 1, "Gebunden" }, { 2, "Tremolo" }, { 3, "Kurz" }, { 4, "Gezupft" } }, solo { { 0, "Lang" }, { 1, "Gebunden" }, { 3, "Kurz" } }, kb { { 0, "Lang" }, { 1, "Gebunden" }, { 3, "Kurz" }, { 4, "Gezupft" } }, chor { { 0, "Ah" }, { 1, "Oh" }, { 2, "Uh" }, { 3, "Eh" } }, blas { { 0, "Lang" }, { 3, "Gebunden" }, { 1, "Kurz" } }, pop { { 0, "Lang" }, { 3, "Gebunden" }, { 1, "Kurz" }, { 2, "Fall" } };
    return i == iGtr ? gtr : i == iBass ? bass : i == iAco ? aco : i == iEns ? ens : i == iKb ? kb : i == iViolin || i == iViola || i == iCello ? solo : i == iChor ? chor : i == iBrass ? pop : istSatz (i) ? blas : leer;
}
int artVon (const Ev& e) { if (istStreicher (e.inst)) return e.kind == kBow ? (e.art == 1 ? 2 : e.leg ? 1 : 0) : e.art == 3 ? 4 : 3; if (istSatz (e.inst)) return e.art == 0 && e.leg ? 3 : e.art; if (e.inst == iBass) return e.art == 1 ? 1 : e.gest ? 2 : 0; return e.art; }
void gitarrenSound (std::vector<Ev>& E, int amp, bool doppelt, bool doppeltS)
{
    if (amp <= 0 && ! doppeltS) return; std::vector<Ev> N; N.reserve (E.size() * 2);
    /* dieselbe Stelle ein zweites Mal gespielt, mit eigener kleiner Ungenauigkeit */
    auto zweite = [] (Ev z) { Rng r (mix (77 + (uint64_t) z.note, (uint64_t) std::llround (z.t * 960))); z.rnd = (uint32_t) mix (z.rnd, 4711); z.dt += r.n (.007f); z.vel = clampf (z.vel + r.n (.03f), .05f, 1.f); z.line = (uint8_t) (z.line + 1); return z; };
    for (auto e : E)
    {
        const bool einzeln = e.art >= 5; const int klang = amp > 0 ? amp : e.art <= 2 ? 3 : e.art <= 4 ? 2 : e.art == 5 ? 1 : 4; if (amp > 0) e.amp = (uint8_t) amp;
        if (klang == 2 || klang == 3) // Crunch und Rhythm: links und rechts, sonst mittig
        {
            if (! einzeln) { N.push_back (e); continue; } e.line = 0; e.pan = doppelt ? -.92f : 0; N.push_back (e); if (doppelt) { Ev z = zweite (e); z.pan = .92f; N.push_back (z); } continue;
        }
        if (! einzeln && e.line == 1) continue; e.pan = 0; if (! doppeltS) { N.push_back (e); continue; } // Clean und Lead: eine Gitarre, auf Wunsch zwei
        e.seite = -1; N.push_back (e); Ev z = zweite (e); z.seite = 1; N.push_back (z);
    }
    E.swap (N);
}
std::vector<Ev> stimmen (int I, int n, float vel, double len, int art, const Settings& S, double sek)
{
    std::vector<Ev> R; auto neu = [&] (int line, float pan) -> Ev& { Ev e; e.inst = (uint8_t) I; e.note = (int16_t) n; e.vel = vel; e.d = len; e.line = (uint8_t) line; e.pan = pan; e.art = (uint8_t) ba::mx (0, art); R.push_back (e); return R.back(); };
    if (I == iGtr) { if (art <= 4) for (int g = 0; g < (S.gtrDbl ? 2 : 1); ++g) { Ev& e = neu (g, S.gtrDbl ? (g ? .92f : -.92f) : 0); e.str = 4; if (art == 1) e.d = ba::mn (e.d, .25); } else { Ev& e = neu (art == 5 ? 0 : 4, art == 5 ? -.25f : 0); e.str = 5; } }
    else if (I == iAco) { static const int OF[6] = { 40, 45, 50, 55, 59, 64 }; int s = 5; while (s > 0 && OF[s] > n) --s; for (int g = 0; g < (S.dbl ? 2 : 1); ++g) { Ev& e = neu (g, S.dbl ? (g ? .88f : -.88f) : 0); e.str = (uint8_t) s; e.rel = .06f; } }
    else if (istStreicher (I))
    {
        const int st = n >= 74 ? 3 : n >= 67 ? 2 : n >= 55 ? 1 : n >= 43 || I != iEns ? 0 : 4; if (art <= 2) { Ev& e = neu (art == 1 ? 30 : art == 2 ? 15 : I == iEns ? 14 : 2, 0); e.kind = kBow; e.str = (uint8_t) st; e.leg = art == 1; e.rel = .3f; e.art = art == 2 ? 1 : 0; } else { Ev& e = neu (20 + st, 0); e.kind = kPluck; e.str = (uint8_t) st; e.art = art == 4 ? 3 : 2; }
    }
    else if (I == iChor || I == iKiese) { const int st = I == iKiese ? (n >= 62 ? 0 : n >= 57 ? 1 : n >= 50 ? 2 : 3) : n >= 67 ? 0 : n >= 60 ? 1 : n >= 52 ? 2 : 3; const bool lang = I == iKiese ? art >= 2 && len >= .7 : len >= .7; Ev& e = neu (lang ? 6 : 20 + st, 0); e.kind = lang ? kBow : kPluck; e.str = (uint8_t) st; e.rel = .3f; }
    else if (istNatur (I)) { Ev& e = neu (22, 0); e.rel = .1f; if (istSatz (I) && art == 3) { e.leg = 1; e.art = 0; e.line = 30; } }
    else { Ev& e = neu (0, 0); if (I == iBass) { e.rel = .05f; e.art = art == 1 ? 1 : 0; e.gest = art == 2 ? 1 : 0; } else if (I == iPiano) e.rel = .13f; else e.rel = .08f; }
    if (I == iGtr) gitarrenSound (R, S.gAmp, S.gtrDbl != 0, S.gtrDblS != 0); (void) sek; return R;
}
// ------------------------------------------------------------------ Lernen
namespace {
struct Note { double p, d; float v; int n, art; std::vector<Bend> b; };
using Leiter = std::array<bool, 12>;
int abstand (int a, int b) { const int d = ((a - b) % 12 + 12) % 12; return ba::mn (d, 12 - d); }
bool gleich (const Chord& a, const Chord& b) { return a.root == b.root && a.iv == b.iv; }
int stufen (int von, int bis, const Leiter& L) { int k = 0, n = von; if (bis > von) while (n < bis && k < 60) { n = step (n, 1, L); ++k; } else while (n > bis && k > -60) { n = step (n, -1, L); --k; } return k; }
int gehe (int n, int k, const Leiter& L) { while (k > 0) { n = step (n, 1, L); --k; } while (k < 0) { n = step (n, -1, L); ++k; } return n; }
/** Griff uebertragen: jeder Akkordton behaelt seine Aufgabe, die Umkehrung ergibt sich aus der gespielten Lage und dem Griff davor */
std::map<int, int> griff (const std::vector<int>& von, const Chord& A, const Leiter& LA, const Chord& B, const std::vector<int>& davor)
{
    std::map<int, int> M; if (gleich (A, B)) { for (int n : von) M[n] = n; return M; } const size_t m = von.size(); if (! m) return M; struct K { int n; float c; int w; }; std::vector<std::vector<K>> T (m);
    for (size_t i = 0; i < m; ++i)
    {
        const int f = Planner::editFunktion (von[i], A, LA); const int pc = f >= 0 && f < 100 ? (B.root + B.iv[(size_t) f % B.iv.size()]) % 12 : (B.root + ((von[i] - A.root) % 12 + 12)) % 12;
        const bool fest = i == 0 && von[i] < 52; for (int n = von[i] - 9; n <= von[i] + 9; ++n) if (((n % 12) + 12) % 12 == pc) { float c = (float) std::abs (n - von[i]); if (! fest && ! davor.empty()) { int best = 99; for (int q : davor) best = ba::mn (best, std::abs (q - n)); c += .35f * (float) best; } T[i].push_back ({ n, c, -1 }); }
        if (T[i].empty()) T[i].push_back ({ von[i], 9, -1 });
        if (i) for (auto& k : T[i]) { float best = 1e9f; int w = 0; for (size_t q = 0; q < T[i - 1].size(); ++q) { const auto& o = T[i - 1][q]; const int dn = k.n - o.n, ds = von[i] - von[i - 1]; const float c = o.c + (dn <= 0 ? 40.f : 0.f) + .4f * (float) std::abs (dn - ds); if (c < best) { best = c; w = (int) q; } } k.c += best; k.w = w; }
    }
    size_t e = 0; for (size_t q = 0; q < T[m - 1].size(); ++q) if (T[m - 1][q].c < T[m - 1][e].c) e = q; for (size_t i = m; i-- > 0;) { M[von[i]] = T[i][e].n; e = (size_t) ba::mx (0, T[i][e].w); } return M;
}
}
void Planner::lerne (const Slot& sl, const Clip& c, int a, int z, const std::function<double (int)>& von, const std::function<void (double, double, int, float, int, const std::vector<Bend>&)>& setz)
{
    static const std::vector<Chord> LC = [] { std::vector<Chord> R; for (auto* n : { "C", "G", "Am", "F", "Ab", "Bb", "C", "C" }) { Chord x; parseChord (n, x); R.push_back (x); } return R; }(); static const Leiter DUR = scaleOf ({ LC[0], LC[1], LC[2], LC[3] });
    const int I = sl.inst; const bool schlag = istSchlag (I); std::map<int, std::array<std::vector<Note>, kLernTakte>> D; std::map<int, std::vector<std::pair<double, float>>> rad, beuge;
    for (auto& e : c.ed) { const int ps = e.b / kLernTakte; const double t = e.b % kLernTakte * 4. + e.p; if (e.k == kNote) D[ps][(size_t) (e.b % kLernTakte)].push_back ({ e.p, e.d, e.v, e.ref, e.art, {} }); else if (e.k == kRad) rad[ps].push_back ({ t, e.v }); else if (e.k == kBeuge) beuge[ps].push_back ({ t, (float) (e.ref - 60) + e.v }); } if (D.empty()) return;
    std::vector<int> durch; for (auto& q : D) durch.push_back (q.first); for (auto& q : D) for (int b = 0; b < kLernTakte; ++b) { auto& N = q.second[(size_t) b]; std::stable_sort (N.begin(), N.end(), [] (const Note& x, const Note& y) { return x.p < y.p - 1e-6 || (std::fabs (x.p - y.p) < 1e-6 && x.n < y.n); }); auto w = beuge.find (q.first); if (w == beuge.end()) continue; auto& W = w->second; std::stable_sort (W.begin(), W.end(), [] (auto& x, auto& y) { return x.first < y.first; });
        for (auto& n : N) { const double t0 = b * 4. + n.p; float st = 0; for (auto& x : W) if (x.first <= t0 + .02) st = x.second; float l = st; for (auto& x : W) if (x.first > t0 + .02 && x.first < t0 + n.d && std::fabs (x.second - l) > .3f && n.b.size() < 4) { Bend g; g.t = (float) ((x.first - t0) * sek); g.d = x.second - l; g.w = .06f; n.b.push_back (g); l = x.second; } } }
    // Welcher gespielte Takt passt am besten? Tongeschlecht, Weg in den naechsten Akkord, Stelle in der Phrase, und lieber zusammenhaengend aus einem Durchgang
    auto LS = [&] (int b) { return localScale (DUR, LC[(size_t) b]); }; const uint64_t sd = mix (base, 7411 + (uint64_t) c.seed * 131); const int nb = z - a; std::vector<std::pair<int, int>> W ((size_t) nb, { durch[0], 0 });
    for (int i = 0; i < nb; ++i)
    {
        const int b = a + i; const Chord &x = ch (b), &y = ch (b + 1); const int lieb = durch[mix (sd, 17 + (uint64_t) (i / 8)) % durch.size()]; float best = 1e9f;
        for (int ps : durch) for (int q = 0; q < kLernTakte; ++q) { const auto& A = LC[(size_t) q]; const auto& B = LC[(size_t) ((q + 1) % kLernTakte)]; float k = (i % 8 == q ? 0 : .7f) + (i % 4 == q % 4 ? 0 : .5f) + (ps == lieb ? 0 : .6f); if (! schlag) { k += x.moll != A.moll ? 1.6f : 0; k += .35f * (float) abstand (y.root - x.root, B.root - A.root); k += y.moll != B.moll ? .3f : 0; if (gleich (x, A)) k -= 2.2f; /* genau dieser Akkord wurde gespielt: das hat Vorrang */ } if (i && W[(size_t) i - 1].first == ps && W[(size_t) i - 1].second + 1 == q) k -= .3f; k += .05f * (float) (mix (sd, (uint64_t) (b * 97 + ps * 8 + q)) % 100) / 100.f; if (k < best) { best = k; W[(size_t) i] = { ps, q }; } }
    }
    std::vector<int> davor; struct Lauf { double t, d; float v; int art, vom, ziel, q; std::vector<Bend> b; int takt; }; std::vector<Lauf> laeufe; std::map<int, std::map<int, int>> erste; // je Takt: der erste Griff und was daraus wurde
    for (int i = 0; i < nb; ++i)
    {
        const int b = a + i, q = W[(size_t) i].second; const auto& N = D[W[(size_t) i].first][(size_t) q]; const auto& A = LC[(size_t) q]; const Leiter LA = LS (q); const double e0 = von (b); if (schlag) { for (auto& n : N) if (n.p < e0 - 1e-6) setz (b * 4. + n.p, n.d, n.n, n.v, n.art, {}); continue; }
        // Laeufe: einzelne Toene in schnellen Schritten durch die Tonleiter
        std::vector<char> lauf (N.size(), 0); auto allein = [&] (size_t k) { return (k == 0 || N[k].p - N[k - 1].p > .06) && (k + 1 >= N.size() || N[k + 1].p - N[k].p > .06); };
        for (size_t k = 0; k < N.size();) { size_t j = k; while (j + 1 < N.size() && allein (j) && allein (j + 1) && N[j + 1].p - N[j].p < .56 && std::abs (N[j + 1].n - N[j].n) <= 2 && N[j + 1].n != N[j].n) ++j; if (j - k >= 2) for (size_t m = k; m <= j; ++m) lauf[m] = 1; k = ba::mx (j, k + 1); }
        std::map<int, int> G[2]; for (int h = 0; h < 2; ++h) { const Chord& B = ch (b, h * 2); if (B.leer) continue; std::vector<int> T; for (size_t k = 0; k < N.size(); ++k) if (! lauf[k] && (N[k].p >= 2 - 1e-6) == (h == 1 || false)) { const int f = editFunktion (N[k].n, A, LA); if (f >= 0 && f < 100) T.push_back (N[k].n); } if (h == 0 || ! gleich (ch (b, 0), ch (b, 2))) {} else for (auto& m : G[0]) T.push_back (m.first); std::sort (T.begin(), T.end()); T.erase (std::unique (T.begin(), T.end()), T.end()); G[h] = griff (T, A, LA, B, davor); if (! G[h].empty()) { davor.clear(); for (auto& m : G[h]) davor.push_back (m.second); } }
        for (size_t k = 0; k < N.size(); ++k)
        {
            const auto& n = N[k]; const int h = n.p >= 2 - 1e-6; const Chord& B = ch (b, n.p); if (B.leer) continue; int ziel; const auto& M = G[h]; auto f = M.find (n.n); if (f != M.end()) ziel = f->second;
            else { int sch = 0, best = 99; for (auto& m : M) if (std::abs (m.first - n.n) < best) { best = std::abs (m.first - n.n); sch = m.second - m.first; } if (M.empty()) { sch = ((B.root - A.root) % 12 + 18) % 12 - 6; } Edit e; e.k = editFunktion (n.n, A, LA); e.ref = n.n + sch; ziel = gleich (A, B) ? n.n : editTon (e, B, L (b, n.p)); }
            double d = n.d; if (! gleich (ch (b, 0), ch (b, 2)) && n.p < 2 && n.p + d > 2 && ! ch (b, 2).hat (ziel)) d = 2 - n.p; if (n.p <= N[0].p + .06) erste[b][n.n] = ziel; if (lauf[k]) { laeufe.push_back ({ b * 4. + n.p, d, n.v, n.art, n.n, ziel, q, n.b, b }); continue; } if (n.p < e0 - 1e-6) setz (b * 4. + n.p, d, ziel, n.v, n.art, n.b);
        }
    }
    // jeder Lauf landet auf dem Ton, zu dem er hinfuehrt, und geht rueckwaerts in der Tonleiter des neuen Akkords
    for (size_t k = 0; k < laeufe.size();)
    {
        size_t j = k; while (j + 1 < laeufe.size() && laeufe[j + 1].takt == laeufe[k].takt && laeufe[j + 1].t - laeufe[j].t < .56) ++j; const auto& l = laeufe[j]; const int b = l.takt; const int i = b - a; int zv = l.vom, zz = l.ziel; bool halt = false; const auto& w = W[(size_t) i];
        const auto& N = D[w.first][(size_t) l.q]; double pn = -1; int nah = 99; const Note* nn = nullptr; for (auto& n : N) if (n.p > l.t - b * 4. + .06) { if (pn < 0) pn = n.p; if (n.p > pn + .06) break; if (std::abs (n.n - l.vom) < nah) { nah = std::abs (n.n - l.vom); nn = &n; } } if (nn) { const Note& n = *nn; const Chord& B = ch (b, n.p); Edit e; e.k = editFunktion (n.n, LC[(size_t) l.q], LS (l.q)); e.ref = n.n + l.ziel - l.vom; zv = n.n; zz = gleich (LC[(size_t) l.q], B) ? n.n : editTon (e, B, L (b, n.p)); halt = true; }
        if (! halt && l.t - b * 4. > 2.4 && i + 1 < nb) { const auto& nx = D[w.first][(size_t) ((l.q + 1) % kLernTakte)]; auto f = erste.find (b + 1); if (! nx.empty() && f != erste.end() && ! f->second.empty()) { int d = 99; for (auto& n : nx) if (n.p <= nx[0].p + .06 && std::abs (n.n - l.vom) < d) { d = std::abs (n.n - l.vom); zv = n.n; } auto g = f->second.find (zv); if (g != f->second.end() && std::abs (g->second - l.ziel) <= 9) zz = g->second; else { int e = 99; for (auto& m : f->second) if (std::abs (m.second - l.ziel - (zv - l.vom)) < e) { e = std::abs (m.second - l.ziel - (zv - l.vom)); zz = m.second; } } } }
        const Chord& B = ch (b, l.t - b * 4.); const Leiter LA = LS (l.q), LB = L (b, l.t - b * 4.); const bool selbe = gleich (LC[(size_t) l.q], B) && zv == zz; auto rein = [] (int n, const Leiter& X) { return X[(size_t) (((n % 12) + 12) % 12)]; };
        for (size_t m = k; m <= j; ++m) { auto& x = laeufe[m]; int n = x.ziel; if (selbe) n = x.vom; else if (rein (x.vom, LA) && rein (zv, LA)) { int s0 = zz; if (! rein (s0, LB)) s0 = step (s0, zv > x.vom ? -1 : 1, LB); n = gehe (s0, stufen (zv, x.vom, LA), LB); } if (x.t - x.takt * 4. < von (x.takt) - 1e-6) setz (x.t, x.d, n, x.v, x.art, x.b); } k = j + 1;
    }
    // Modulationsrad: Dynamik der gestrichenen und gesungenen Toene
    if (! rad.empty()) for (int i = 0; i < nb; ++i) { auto f = rad.find (W[(size_t) i].first); if (f == rad.end()) continue; const double q0 = W[(size_t) i].second * 4.; for (auto& y : P->dyn) if (y.first / 100 == I) { auto& p = y.second.p; const double t0 = (a + i) * 4.; float wert = -1; for (auto& x : f->second) if (x.first <= q0 + 1e-6) wert = x.second; if (wert < 0 && (f->second.empty() || f->second[0].first >= q0 + 4)) continue; p.erase (std::remove_if (p.begin(), p.end(), [&] (auto& x) { return x.first >= t0 - 1e-6 && x.first < t0 + 4 - 1e-6; }), p.end()); if (wert >= 0) p.push_back ({ t0, .12f + .85f * wert }); for (auto& x : f->second) if (x.first > q0 && x.first < q0 + 4) p.push_back ({ t0 + x.first - q0, .12f + .85f * x.second }); std::stable_sort (p.begin(), p.end(), [] (auto& u, auto& v) { return u.first < v.first; }); } }
}
}
