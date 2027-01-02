// Neue Spielweisen aus den Tabellen in Muster.cpp: Gitarren, Piano, Bass, Drums, Orgel und Synthies
#include "Muster.h"
#include <set>
#include <map>
#include "Natur.h"
namespace ba {
void bogen (Dyn&, const std::vector<std::array<double, 3>>&, uint64_t, float, const std::function<float (double)>&, float, double);
static int len (const char* q) { return (int) std::strlen (q); }
void Planner::gitarreNeu (const Slot&, const Ctx& c, int r0, int r1, int z)
{
    const auto& m = kGtr[(size_t) (c.pat - 11)]; const int b = c.bar; const double o = b * 4.; const char* q = takt (m.q, b); const bool wechsel = r1 != z || b % 2; const bool lauf = uE >= 2 && (b % 2 || imWeg (b)) && wechsel && c.pat != 15; const int stop = lauf ? 12 : 16; auto root = [&] (int p) { return p >= 8 ? r1 : r0; };
    auto A = [&] (int p, double l, int k, int n, float ac, bool up) { riff.push_back ({ o + p * .25, l * .25, k, n, ac, up, {} }); };
    for (int p = 0; p < stop; ++p)
    {
        const char k = q[p]; if (k == '.' || k == '-') continue; int l = 1; while (p + l < stop && q[p + l] == '.') ++l; const int R = root (p); const auto LL = L (b, p >= 8 ? 2 : 0); int hoch = step (R, 1, LL), tief = step (R, -1, LL); if (tief < 35) tief += 12;
        switch (k) { case 'm': A (p, ba::mn (l, 2), 0, R, 0, p % 2); break; case 'M': A (p, ba::mn (l, 5), 0, R, p % 8 == 0 ? 1.f : .5f, false); break; case 'P': A (p, l, 1, R, p == 0 ? 1.f : .5f, false); break; case 'u': A (p, l, 1, hoch, .5f, false); break; case 'v': A (p, l, 1, tief, .5f, false); break; case 'O': A (p, l, 2, R, .5f, false); break; case 'o': A (p, l, 2, hoch, .4f, p % 4 != 0); break; case 'D': A (p, l, 4, R, .7f, false); break;
            case 'T': case 't': { const int n = k == 'T' ? (p % 8 < 4 ? R + 12 : nearPc (ch (b, p * .25).quint(), R + 12)) : step (R + 12, 1, LL); Riff x { o + p * .25, .25, 3, n, 0, p % 2 == 1, {} }; x.l.push_back ({ o + p * .25, n }); riff.push_back (x); break; } default: break; }
    }
    if (lauf) { const int n = uE == 3 || vI > .6f ? 4 : 2; auto w = wayTo (r1, z, L (b, 3), n, 36); Riff x { o + 3, 1, 3, w[0], 0, false, {} }; for (int i = 0; i < n; ++i) x.l.push_back ({ o + 3 + i * 1. / n, w[(size_t) i] }); riff.push_back (x); }
}
void Planner::saitenNeu (const Slot& sl, int g, const std::vector<Grip>& G, const std::vector<Voicing>& V)
{
    jeTakt (sl, [&] (const Ctx& c)
    {
        if (c.pat < 18 || c.pat > 25) return; const auto& m = kGtr[(size_t) (c.pat - 11)]; const bool cl = m.art == 'K'; if (cl && g) return; const int b = c.bar; const double o = b * 4.; const float v = .45f + .4f * c.lv; Rng r (mix (c.seed, (uint64_t) b * 3 + 11 + (uint64_t) g)); const char* q = takt (m.q, b); const int N = len (q);
        auto zup = [&] (double p, double l, int n, float vel, int st, int art) -> Ev& { Ev& e = add (iGtr, o + p, l, n, vel); e.line = (uint8_t) g; e.str = (uint8_t) st; e.art = (uint8_t) art; e.rel = cl ? .06f : .03f; return e; }; auto bn = [&] (double p) { return 40 + (ch (b, p).bass + 8) % 12; }; const int z = 40 + (ch (b + 1 < bars ? b + 1 : 0).bass + 8) % 12; const bool weg = uE >= 2 && (b % 4 == 3 || imWeg (b));
        for (int k = 0; k < N; ++k)
        {
            const char x = q[k]; if (x == '.' || x == '-') continue; int l = 1; while (k + l < N && q[k + l] == '.') ++l; const double p = 4. * k / N, d = 4. * l / N; if (weg && p >= 3) break; const float ac = k == 0 ? .10f : k % 8 == 0 ? .06f : k % 4 == 0 ? .02f : -.06f; const auto& w = V[(size_t) b * 2 + (p >= 2)];
            if (x == 'A' || x == 'a' || x == 'x') { const bool up = x == 'a'; for (int j = 0; j < 3; ++j) { Ev& e = zup (p, x == 'x' ? .1 : d, w[(size_t) j] + (cl && j == 2 && x != 'x' ? 0 : 0), v + ac + r.n (.02f) - (x == 'x' ? .12f : 0), 2 + j, x == 'x' ? 4 : cl ? 5 : 3); e.sp = (cl ? .009f : .006f) * (float) (up ? 2 - j : j); e.up = up; } if (x == 'A' && (k == 0 || k == N / 2) && c.pat != 23 && c.pat != 21) zup (p, d, bn (p), v + ac, 0, cl ? 5 : 3); }
            else if (x == '5' && ! cl) { zup (p, d, bn (p), v + ac, 0, 3); zup (p, d, bn (p) + 7, v + ac, 1, 3); } else if (x == '6' && ! cl) { zup (p, d, bn (p), v + ac, 0, 3); zup (p, d, bn (p) + (L (b, p)[(size_t) ((bn (p) + 9) % 12)] ? 9 : 8), v + ac, 1, 3); }
            else if (x >= '0' && x <= '8') { const auto& gr = G[(size_t) b * 2 + (p >= 2)]; auto s1 = [&] (int s, float dv) { int lo = 0; while (lo < 5 && gr[(size_t) lo] < 0) ++lo; s = s == 0 ? lo : ba::mx (lo, s); zup (p, x == '0' ? 4 - p : ba::mx (d, 1.8), kOpen[s] + ba::mx (0, gr[(size_t) s]) + (c.pat == 25 && s > 2 ? 12 : 0), v - .10f + ac + dv + r.n (.02f), s, 5); }; if (x == '6') { s1 (2, 0); s1 (3, -.03f); } else if (x == '7') { s1 (3, 0); s1 (4, -.03f); } else if (x == '8') { s1 (4, 0); s1 (5, -.03f); } else s1 (x - '0', 0); }
        }
        if (weg) { auto w = wayTo (bn (2), z, L (b, 3), 2, 40); zup (3, .5, w[0], v + .06f, 0, cl ? 5 : 3); zup (3.5, .5, w[1], v + .08f, 0, cl ? 5 : 3); }
    });
}
void Planner::leadNeu (const Slot& sl)
{
    std::vector<std::array<double, 3>> M; melodie (sl, 66, 86, 76, M, mix (base, 9177)); auto V = leadVoices (C, 3, 64, 86, 74, 14);
    jeTakt (sl, [&] (const Ctx& c)
    {
        if (c.pat < 26) return; const int b = c.bar; const double o = b * 4.; Rng r (mix (c.seed, (uint64_t) b + 3)); const char art = kGtr[(size_t) (c.pat - 11)].art == 'L' ? kGtr[(size_t) (c.pat - 11)].q[0][0] : 'O'; auto E = [&] (double t, double d, int n, int line, float v) -> Ev& { Ev& e = add (iGtr, t, d, n, v); e.art = 6; e.line = (uint8_t) line; e.rel = .05f; return e; };
        if (art == 'O' || art == 'T') { for (auto& m : M) if (m[0] >= o - 1e-6 && m[0] < o + 4 - 1e-6) { const int n = (int) m[2]; Ev& e = E (m[0], m[1], n, 2, .85f); e.leg = 1; const auto LL = L (b, m[0] - o); int zw = step (step (n, 1, LL), 1, LL); const Chord& ak = ch (b, m[0] - o); if (m[1] >= .9 && ak.hat (n)) { for (int k = 3; k <= 9; ++k) if (ak.hat (n + k)) { zw = n + k; break; } } Ev& f = E (m[0], m[1], art == 'O' ? n - 12 : zw, 3, .78f); f.dt = .006f; f.leg = 1; } }
        else if (art == 'A') { for (int k = 0; k < 16; k += 2) { const auto& w = V[(size_t) b * 2 + (k >= 8)]; const int F[8] = { 0, 1, 2, 1, 0, 1, 2, 1 }; const int i = k / 2; int a = w[(size_t) F[i % 4]] + (i % 8 >= 4 ? 0 : 0), z = w[(size_t) F[(i % 4) + 1]]; Ev& e = E (o + k * .25, .5, a, 2, .82f + .08f * (k % 4 == 0)); if (std::abs (z - a) <= 5) e.b[e.nb++] = { (float) (.25 * sek), (float) (z - a), .005f }; } }
        else { static const double Q[2][5] = { { 0, .75, 1.5, 2, 3 }, { 0, .75, 1.5, 2.5, 3.5 } }; static const int F[2][5] = { { 2, 1, 2, 3, 2 }, { 2, 1, 2, 0, 1 } }; for (int i = 0; i < 5; ++i) { const double p = Q[b % 2][i]; const auto& w = V[(size_t) b * 2 + (p >= 2)]; const int j = F[b % 2][i]; E (o + p, (i < 4 ? Q[b % 2][i + 1] : 4) - p, j == 3 ? w[0] + 12 : w[(size_t) j], 2, .84f + (i == 0 ? .06f : 0)).leg = 1; } }
    });
}
void Planner::pianoNeu (const Slot& sl)
{
    auto V = leadVoices (C, 3, 57, 80, 67, 12), VH = leadVoices (C, 3, 66, 90, 78, 12); auto B = bassLine (C, 31, 45, 37); std::vector<std::array<double, 3>> M; melodie (sl, 67, 88, 77, M, mix (base, 4311));
    jeTakt (sl, [&] (const Ctx& c)
    {
        if (c.pat < 8) return; const auto& m = kPiano[(size_t) ba::mn ((int) kPiano.size() - 1, c.pat - 8)]; const int b = c.bar; const double o = b * 4.; Rng r (mix (c.seed, (uint64_t) b * 13 + 1)); const float v = .30f + .42f * c.lv + m.v; const bool hoch = c.pat == 18 || c.pat == 22; auto rest = [&] (double p) { return (p < 2 && halb (b) ? 2 : 4) - p; };
        auto t = [&] (double p, double d, int n, float vel) -> Ev& { Ev& e = add (iPiano, o + p, d, n, vel); e.rel = n < 50 ? .22f : m.kurz ? .07f : .13f; return e; }; const char* lh = takt (m.l, b); const char* rh = takt (m.r, b); int N = len (lh); const bool weg = uE >= 2 && c.last;
        for (int k = 0; k < N; ++k) { const char x = lh[k]; if (x == '.') continue; int l = 1; while (k + l < N && lh[k + l] == '.') ++l; const double p = 4. * k / N, d = m.kurz ? ba::mn (4. * l / N, .8) * .8 : rest (p); const int R = B[(size_t) b * 2 + (p >= 2)]; const Chord& h = ch (b, p); const float a = v + (k == 0 ? .06f : -.02f); if (x == 'B') t (p, d, R, a); if (x == 'O') { t (p, d, R, a); t (p, d, R + 12, a - .05f); } if (x == 'o') t (p, d, R + 12, a - .04f); if (x == '5') t (p, d, nearPc (h.quint(), R + 7), a - .05f); if (x == 't') t (p, d, nearPc (h.terz(), R + 16), a - .02f); }
        if (rh[0] == '?') { for (auto& q : M) if (q[0] >= o - 1e-6 && q[0] < o + 4 - 1e-6) t (q[0] - o, q[1], (int) q[2], v + .12f); return; } N = len (rh);
        for (int k = 0; k < N; ++k)
        {
            const char x = rh[k]; if (x == '.') continue; int l = 1; while (k + l < N && rh[k + l] == '.') ++l; const double p = 4. * k / N; if (weg && p >= 3) break; const double d = m.kurz ? ba::mn (4. * l / N, 1.) * .85 : rest (p); const auto& w = (hoch ? VH : V)[(size_t) b * 2 + (p >= 2)]; const float a = v + (k == 0 ? .05f : k % 4 == 0 ? .02f : -.05f) + r.n (.012f);
            if (x == 'C' || x == 'c') for (int j = 0; j < 3; ++j) t (p, d, w[(size_t) j], a + (x == 'c' ? -.09f : 0) + (j == 2 ? .06f : -.03f)).sp = .004f * (float) j; else if (x == '6') { t (p, d, w[1], a - .03f); t (p, d, w[2], a + .03f); } else if (x >= '1' && x <= '4') t (p, d, x == '4' ? w[0] + 12 : w[(size_t) (x - '1')], a + (x == '4' ? .04f : 0));
        }
        if (weg) { const auto& a = V[(size_t) b * 2 + 1]; const auto& n = V[ba::mn (V.size() - 1, (size_t) b * 2 + 2)]; const int cnt = uE == 3 || vI > .65f ? 4 : 2; auto q = wayTo (a[2], n[2], L (b, 3), cnt, 55); for (int k = 0; k < cnt; ++k) t (3 + k * 1. / cnt, 1.1 / cnt, q[(size_t) k], v - .02f + .03f * (float) k); }
    });
}
void Planner::drumsNeu (const Ctx& c)
{
    const auto& D = kDrum[(size_t) ba::mn ((int) kDrum.size() - 1, tafelNr (iDrums, c.pat) - 15)]; const int b = c.bar; const double o = b * 4.; Rng r (mix (c.seed, (uint64_t) b * 19 + 7)); const float v = .42f + .46f * c.lv; auto H = [&] (double p, int pc, float vel) { Ev& e = add (iDrums, o + p, .5, pc, vel); e.str = (uint8_t) (pc >= 3 && pc <= 6 ? 1 : 0); };
    const float ub = (size_t) b < UB.size() ? UB[(size_t) b] : -1.f; const bool eig = ub > 0 && uE > 0, fill = eig || (D.fill > 0 && uE > 0 && ub != 0 && (c.last || b % 8 == 7)), crash = c.first || (b % 8 == 0 && c.ref); double stop = fill ? (c.vorRef && c.lv > .4f ? 2 : c.lv > .6f && D.fill >= 1 ? 2.5 : 3) : 4; if (fill) { if (uE == 1) stop = 3; else if (uE == 3 && c.last && D.fill >= 1 && c.lv > .45f) stop = c.vorRef ? 1 : 2; } if (eig) stop = 4 - (double) ub; if (crash && D.fill >= 1) H (0, c.ref ? 10 : 11, v + .06f);
    for (auto& s : D.s) { const char* q = takt (s.q, b); const int N = len (q); int pc = s.pc; if (pc == 3 && c.lv > .72f && S->kit != 2 && N <= 8) pc = 4; if (pc == 12 && c.lv < .3f) pc = 3; for (int k = 0; k < N; ++k) { const double p = 4. * k / N; if (q[k] == '.' || p >= stop) continue; if (crash && k == 0 && D.fill >= 1 && (pc >= 3 && pc <= 6)) continue; H (p, pc, q[k] == 'g' ? .16f + r.u (0, .07f) : v + s.v + (q[k] == 'X' ? .08f : -.02f) + r.n (.012f)); } }
    if (stop < 4) { if (D.fill < 1.5f) { fuell (c, stop, v); return; } /* elektronisch: die Kick setzt aus, ein Clap-Wirbel zieht hoch, letzte Sechzehntel frei */ fillAb[b] = stop; const int n = (int) std::lround ((4 - stop) * 4); for (int k = 0; k < n - 1; ++k) { const float u = (float) k / (float) n; H (stop + k * .25, 2, v - .20f + .28f * u); if (c.vorRef && u >= .5f) H (stop + k * .25 + .125, 2, v - .22f + .26f * u); } }
}
void Planner::fuell (const Ctx& c, double stop, float v)
{
    fillAb[c.bar] = stop; Rng r (mix (c.seed, (uint64_t) c.bar * 23 + 9)); const double o = c.bar * 4.; auto H = [&] (double p, int pc, float vel) { Ev& e = add (iDrums, o + p, .5, pc, vel); (void) e; }; const int n = (int) std::round ((4 - stop) * 4), fo = r.i (5); const float st = c.vorRef ? .08f : 0;
    for (int k = 0; k < n; ++k)
    {
        const float u = (float) k / (float) n; int pc = 1; switch (fo) { case 0: pc = u < .4f ? 1 : u < .65f ? 7 : u < .85f ? 8 : 9; break; case 1: pc = k % 4 < 2 ? 1 : u < .5f ? 7 : 9; break; case 2: pc = k % 3 == 0 ? 0 : u < .5f ? 1 : u < .75f ? 8 : 9; break; case 3: pc = k % 4 == 0 ? 7 : k % 4 == 1 ? 8 : k % 4 == 2 ? 9 : 0; break; default: pc = 1; }
        if (fo != 0 && fo != 4 && r.p (.18f) && k > 0) continue; H (stop + k * .25, pc, v - .12f + (.22f + st) * u + (k % 2 ? -.09f : .03f)); if (c.vorRef && fo == 4 && u >= .5f) H (stop + k * .25 + .125, 1, v - .18f + .20f * u);
    }
    if (c.vorRef) { H (3.5, 0, v); H (3.75, 0, v + .03f); H (3.5, 11, v - .05f); } else H (3.5, 0, v - .05f);
}
void Planner::orgel (const Slot& sl) { synth (sl); }
/** Synthies: Stimmen fuehren wie bei allen anderen, Melodie und Lauf in den naechsten Teil inklusive */
void Planner::synth (const Slot& sl)
{
    const int I = sl.inst; const int mi = I == iPad ? 62 : I == iLead ? 74 : I == iPluck ? 70 : I == iArp ? 64 : I == iPulse ? 55 : 64; auto V4 = leadVoices (C, 4, mi - 13, mi + 13, mi, 19); auto V3 = leadVoices (C, 3, mi - 9, mi + 13, mi, 13); auto B = bassLine (C, I == iSBass ? 26 : I == iPulse ? 29 : 34, I == iSBass ? 38 : I == iPulse ? 41 : 46, I == iSBass ? 31 : I == iPulse ? 34 : 39); std::vector<std::array<double, 3>> M; melodie (sl, 66, 86, 76, M, mix (base, 700 + (uint64_t) I)); const int npad = patCount (I); (void) npad;
    std::map<int, Ev*> halt; (void) halt; std::vector<std::array<double, 4>> H; // liegende Toene ueber Takte zusammenfassen: t, d, n, v
    jeTakt (sl, [&] (const Ctx& c)
    {
        const auto& m = musterSyn (I, c.pat); const int b = c.bar; const double o = b * 4.; Rng r (mix (c.seed, (uint64_t) b * 7 + 3)); const float v = .34f + .52f * c.lv; auto E = [&] (double p, double d, int n, float vel) -> Ev& { Ev& e = add (I, o + p, d, n, vel); e.rel = .1f; return e; }; const char* q = takt (m.q, b); const int N = len (q); auto rest = [&] (double p) { return (p < 2 && halb (b) ? 2 : 4) - p; }; auto Vo = [&] (double p) -> const Voicing& { return V4[(size_t) b * 2 + (p >= 2)]; };
        const bool weg = uE >= 2 && c.last && (I == iLead || I == iPluck || (I == iOrg && m.typ != 2));
        if (m.typ == 2 || (N == 1 && q[0] == '?')) { if (N == 1 && q[0] == '?' && b % 4 >= 2 && b % 2 == 0) { const auto& w = V3[(size_t) b * 2]; E (0, 3.5, w[2] + 12, v - .08f); } else if (! (N == 1 && q[0] == '?' && b % 4 == 3)) for (auto& x : M) if (x[0] >= o - 1e-6 && x[0] < o + 4 - 1e-6) { Ev& e = E (x[0] - o, x[1] * .98, (int) x[2], v + .05f); e.leg = 1; } if (I == iOrg) for (int n : Vo (0)) H.push_back ({ o, 4, (double) n, v - .12f }); return; }
        if (m.typ == 3)
        {
            const int st = b % 2 || imWeg (b) ? uE : ba::mn (1, uE); const int z = b + 1 < bars ? B[(size_t) b * 2 + 2] : B[0]; const int r1 = B[(size_t) b * 2 + 1]; const bool lauf = st >= 1 && r1 != z && N == 16 && c.pat != 0 && c.pat != 4 && tafelNr (I, c.pat) < 11;
            for (int k = 0; k < N; ++k) { const char x = q[k]; if (x == '.' || x == '-' || x == '_') continue; int l = 1; while (k + l < N && q[k + l] == '.') ++l; const double p = 4. * k / N; if (lauf && p >= (st >= 2 ? 3. : 3.5)) break; const double d = 4. * l / N; const int R = p >= 2 ? r1 : B[(size_t) b * 2]; const Chord& h = ch (b, p); int n = R; if (x == 'O') n = R + 12; if (x == '5') n = nearPc (h.quint(), R + 7); if (x == '3') n = nearPc (h.terz(), R + 4); Ev& e = E (p, d * m.lang, n, v + (k % 4 == 0 ? .08f : -.03f)); if (k + l < N && q[k + l] == '_') { e.d = 4. * (l + 1) / N; const int zn = nearPc (h.quint(), n + 5); e.b[e.nb++] = { (float) (d * sek - .05), (float) (zn - n), .09f }; } if (c.pat == 1 && k == 0 && b % 2 == 0) { e.b[e.nb++] = { 0, 0, .01f }; } }
            if (lauf) { const int cnt = st >= 2 ? 2 : 1; auto w = wayTo (r1, z, L (b, 3), cnt, 24); for (int k = 0; k < cnt; ++k) E (4 - .5 * cnt + .5 * k, .5 * m.lang, w[(size_t) k], v); } return;
        }
        if (m.typ == 5)
        {
            // Der Ton bleibt gleich, springt auf Akkordtoene oder nimmt auch Reibungen mit. Betonung, Filter und Ort wechseln je Schritt und wiederholen sich alle zwei Takte
            const bool auf = uE >= 1 && c.last; const int z = b + 1 < bars ? B[(size_t) b * 2 + 2] : B[0]; const int mode = S->pTon; const bool melo = c.pat == 13 || c.pat == 14; const uint64_t ws = mix ((uint64_t) S->pWurf * 7919 + 17, (uint64_t) c.pat);
            auto T = [&] (double p, double d, int n, float vel, float ton, int k) -> Ev& { Ev& e = E (p, d, n, vel); Rng q2 (mix (ws, (uint64_t) ((b % 2) * 16 + k) + 400)); e.tone = clampf (ton + q2.u (-.28f, .28f), -1.f, 1.f); e.pan = (k % 2 ? 1.f : -1.f) * q2.u (.05f, .45f) * (ton > .5f ? .3f : 1.f); return e; };
            for (int k = 0; k < N; ++k)
            {
                const char x = q[k]; if (x == '.' || x == '-') continue; int l = 1; while (k + l < N && q[k + l] == '.') ++l; const double p = 4. * k / N; if (auf && p >= (uE >= 2 ? 2.99 : 3.49)) break; const int hv = p >= 2; const int R = B[(size_t) b * 2 + (size_t) hv]; const Chord& h = ch (b, p); const auto& w = V3[(size_t) b * 2 + (size_t) hv];
                const bool stark = x == 'R' || x == 'O' || x == 'C'; const float steig = m.okt ? -.22f + .30f * (float) k / (float) N : 0; const float a = clampf (v + (stark ? .12f : -.12f) + (k == 0 ? .05f : 0) + steig + r.n (.015f), .12f, 1.f); const double d = 4. * l / N * m.lang * (stark ? 1.08 : .9); float ton = (stark ? .42f : -.30f) + (x == 'O' || x == 'o' ? .45f : 0) + (m.okt ? -.5f + 1.f * (float) k / (float) N : 0);
                if (x == 'C' || x == 'c') { for (int n : w) T (p, d, n, a - .06f, ton, k).art = 1; T (p, d, R, a, ton, k); continue; }
                int n = R; Rng wq (mix (ws, (uint64_t) ((b % 2) * 16 + k))); const float y = wq.u(); if (melo && x >= '1' && x <= '9') { const int i = x - '1'; n = w[(size_t) (i % 3)] + 12 * (i / 3) - 12; }
                else if (mode == 0) n = R; else { if (x == 'O' || x == 'o') n = R + 12; else if (x == 'q') n = nearPc (h.quint(), R + 7); else if (x >= '1' && x <= '9') { const int i = x - '1'; n = w[(size_t) (i % 3)] + 12 * (i / 3) - 12; } else if (! stark && y < .42f) n = y < .16f ? nearPc (h.quint(), R + 7) : y < .28f ? nearPc (h.terz(), R + 15) : R + 12; if (mode == 2 && ! stark && y > .74f) n = R + (y > .90f ? 6 : y > .82f ? 1 : 13); }
                // kurze Stotterer mit dem Wuerfel, mehr davon bei hoher Verspieltheit
                if (! stark && l == 1 && N == 16 && wq.u() < .05f + .22f * vI) { const int t3 = wq.u() < .35f ? 3 : 2; for (int i = 0; i < t3; ++i) T (p + .25 * i / t3, d / t3, n, a + .03f * (float) i, ton + .25f * (float) i, k); continue; } T (p, d, n, a, ton, k);
            }
            if (auf) { const int cnt = uE >= 2 ? 8 : 4; const double st = uE >= 2 ? 3. : 3.5; const int R = B[(size_t) b * 2 + 1]; for (int k = 0; k < cnt; ++k) { const int n = mode && k >= cnt - 2 ? nearPc (ch (b, 3.9).quint(), z + (R > z ? 5 : -5)) : R; T (st + .125 * k, .125 * m.lang, n, clampf (v - .04f + .22f * (float) k / (float) cnt, .1f, 1.f), -.3f + 1.2f * (float) k / (float) cnt, k); } } return;
        }
        if (m.typ == 4) { std::vector<int> T; const auto& w = V3[(size_t) b * 2]; (void) w; for (int k = 0; k < N; ++k) { const double p = 4. * k / N; const auto& x = V3[(size_t) b * 2 + (p >= 2)]; const int i = q[k] - '1'; E (p, 4. / N * m.lang * 1.6, x[(size_t) (i % 3)] + 12 * (i / 3) - 5 + 5, v + (k % 4 == 0 ? .07f : k % 2 ? -.06f : -.02f) + r.n (.015f)); } return; }
        for (int k = 0; k < N; ++k)
        {
            const char x = q[k]; if (x == '.' || x == '-') continue; int l = 1; while (k + l < N && q[k + l] == '.') ++l; const double p = 4. * k / N; if (weg && p >= 3) break; const float a = v + (k == 0 ? .05f : k % 4 == 0 ? .02f : -.04f);
            if (x == 'C' || x == 'c' || x == 'W' || x == 'V')
            {
                Voicing w = Vo (p); if (m.okt > 0) for (int& n : w) n += 12; if (x == 'W') { w[0] -= 12; if (w.size() > 2) w[2] += 12; } if (x == 'V') { const int R = B[(size_t) b * 2 + (p >= 2)]; w = { R, R + 12, nearPc (ch (b, p).quint(), R + 19) }; } const double d = m.lang >= .8f && l * 4. / N >= 1.9 ? ba::mn (rest (p), 4. * l / N) : 4. * l / N * m.lang;
                if (d >= 1.9) { for (int n : w) H.push_back ({ o + p, d, (double) n, a }); if (p < 2 && halb (b)) { Voicing u = Vo (2); if (m.okt > 0) for (int& n : u) n += 12; if (x == 'W') { u[0] -= 12; if (u.size() > 2) u[2] += 12; } if (l * 4. / N > 2.1) for (int n : u) H.push_back ({ o + 2, 2, (double) n, a }); } } else for (int n : w) E (p, d, n, a + (x == 'c' ? -.10f : 0));
            }
            else if (x >= '1' && x <= '9') { const auto& w = V3[(size_t) b * 2 + (p >= 2)]; const int i = x - '1'; const double d = m.lang > 4 ? rest (p) : 4. * l / N * m.lang; Ev& e = E (p, d, w[(size_t) (i % 3)] + 12 * (i / 3 - (I == iLead ? 0 : 0)) + 12 * m.okt - (I == iLead ? 7 - 7 : 0), a); if (I == iLead) e.leg = 1; }
        }
        if (weg) { const auto& a = V3[(size_t) b * 2 + 1]; const auto& n = V3[ba::mn (V3.size() - 1, (size_t) b * 2 + 2)]; const int cnt = c.vorRef || vI > .6f ? 4 : 2; auto w = wayTo (a[2], n[2], L (b, 3), cnt, 50); for (int k = 0; k < cnt; ++k) E (3 + k * 1. / cnt, .9 / cnt, w[(size_t) k], v + .03f * (float) k).leg = 1; }
    });
    // gleiche Toene ueber den Taktstrich binden
    std::stable_sort (H.begin(), H.end(), [] (auto& a, auto& b) { return a[0] < b[0]; }); std::vector<char> weg (H.size(), 0);
    for (size_t i = 0; i < H.size(); ++i) { if (weg[i]) continue; for (size_t j = i + 1; j < H.size() && H[j][0] <= H[i][0] + H[i][1] + 1e-6; ++j) if (! weg[j] && H[j][2] == H[i][2] && std::fabs (H[j][0] - H[i][0] - H[i][1]) < 1e-6 && H[i][1] < 15) { H[i][1] += H[j][1]; weg[j] = 1; } Ev& e = add (I, H[i][0], H[i][1] * .995, (int) H[i][2], (float) H[i][3]); e.rel = .4f; }
    if (I == iOrg) menschlich (I, 3.f, .02f); else menschlich (I, 1.2f, .02f);
}
// ------------------------------------------------------------------ Wege in den naechsten Akkord und in den naechsten Teil
void Planner::wege (const Slot& sl)
{
    UE.assign ((size_t) bars, 0); UB.assign ((size_t) bars, -1.f); if (sl.ueb >= 0) { std::fill (UE.begin(), UE.end(), sl.ueb); return; }
    for (int b = 0; b < bars; ++b)
    {
        const Clip* k = clipBei (sl, b); if (! k) continue; bool teil = b + 1 == (int) std::ceil (k->b); for (auto& p : PT) teil |= b + 1 == (int) p.b; const float x = teil ? sl.uT : sl.uA; Rng r (mix (base, 4243 + (uint64_t) sl.inst * 977 + (uint64_t) b * 31 + (uint64_t) k->seed * 7)); if (x < .02f) continue; int n;
        if (teil) { const float y = x * r.u (.72f, 1.12f); n = 1 + (y > .28f) + (y > .60f); } else { if (! r.p (.22f + .75f * x)) { UE[(size_t) b] = x > .5f; continue; } const float y = x * r.u (.45f, 1.25f); n = 1 + (y > .30f) + (y > .74f); }
        UE[(size_t) b] = n;
    }
    // selbst gezeichnete Uebergaenge: der letzte Takt gehoert ganz dem Weg in den naechsten Teil, davor baut es sich Takt fuer Takt auf
    const bool frueh = istSchlag (sl.inst) ? sl.inst == iDrums : sl.inst == iEns || sl.inst == iBass || sl.inst == iPulse || sl.inst == iAco; // diese bereiten schon auf der ersten Stufe etwas vor, die anderen brauchen die zweite
    for (auto& w : WG)
    {
        const int e = (int) std::ceil (w.b - 1e-6); const double len = (w.b - w.a) * 4; if (e < 1 || e > bars) continue; if (len < .5) { UB[(size_t) e - 1] = 0; UE[(size_t) e - 1] = 0; continue; }
        if (w.vorgabe) { const size_t b = (size_t) e - 1; if (clipBei (sl, (int) b) && UE[b] > 0) { UB[b] = (float) ba::mn (4., len); UE[b] = ba::mn (UE[b], len < 3 ? 2 : 3); } continue; }
        const int n = ba::mx (1, (int) std::ceil (len / 4 - 1e-6)); for (int k = 0; k < n && e - 1 - k >= 0; ++k)
        {
            const size_t b = (size_t) (e - 1 - k); if (! clipBei (sl, (int) b)) continue; const float s = k == 0 ? (float) ba::mn (4., len) : k == 1 ? 2.f : k == 2 || k == n - 1 || k % 2 == 0 ? 1.f : 0.f; if (s <= 0) continue;
            UB[b] = s; UE[b] = sl.uT < .02f ? 0 : ba::mn (s >= 3 ? 3 : s >= 2 || ! frueh ? 2 : 1, sl.uT < .2f ? 1 : sl.uT < .45f ? 2 : 3);
        }
    }
    for (auto& v : VL) { const size_t b = (size_t) v.first; UB[b] = ohneVL ? 0.f : v.second; UE[b] = ohneVL ? 0 : sl.inst == iEns || sl.inst == iBass || sl.inst == iDrums ? (v.second >= 2 ? 2 : 1) : 2; }
}
double vorlaufVon (const std::vector<Clip>& L, const Clip& c)
{
    if (c.vor < .24) return 0; double lo = ba::mx (0., c.a - c.vor); for (auto& q : L) if (q.a < c.a - 1e-6) lo = ba::mx (lo, q.b); const double v = c.a - lo; return v < .24 ? 0 : v;
}
/** Ankuendigung: von t0 bis t1 spielt das Instrument schon mit, danach kommt sein eigentlicher Einsatz. Kurz vor dem Einsatz bleibt bei Drums, Bass und E-Gitarre nur der Weg hinein (Fill, Auftakt), alle anderen spielen ihr Pattern leise vorweg */
void Planner::kuendige (const Slot& sl, const Plan& ohne, std::vector<Ev>& E, double t0, double t1)
{
    const int I = sl.inst; const double tb = std::floor (t0 / 4 + 1e-6) * 4; const bool kurz = t1 - t0 <= 4 + 1e-6;
    if (kurz && (I == iDrums || I == iBass || I == iGtr)) { auto F = E; const auto r0 = riff; siebe (sl, ohne, F, t0, t1, I == iDrums ? 0 : 4); int n = 0; for (auto& e : F) n += e.t >= t0 - 1e-6 && e.t < t1 - 1e-6; riff = r0; if (n >= 2) E = F; }
    { /* nichts da, was hineinreicht: der letzte Anschlag davor rueckt an den Anfang */ bool was = false; double l = -1; for (auto& e : E) { if (e.t >= t1 - 1e-6 || e.t < tb - 1e-6) continue; was |= e.t >= t0 - 1e-6 || (e.t + e.d >= t0 + .4 && ! istSchlag (I)); if (e.t < t0) l = ba::mx (l, e.t); } if (! was && l >= 0) for (auto& e : E) if (e.t > l - .13 && e.t < t0 - 1e-6 && e.t >= tb - 1e-6) { e.t = t0; e.d = ba::mn (ba::mx (e.d, .5), t1 - t0); } }
    std::set<std::pair<int, int>> da; for (auto& e : E) if (e.t >= t0 - 1e-6 && e.t < t0 + .2) da.insert ({ e.line, e.note });
    E.erase (std::remove_if (E.begin(), E.end(), [&] (Ev& e)
    {
        if (e.t < tb - 1e-6 || e.t >= t1 - 1e-6) return false;
        if (e.t < t0 - 1e-6) { /* liegende Toene aus der ersten Takthaelfte setzen erst am Anfang der Ankuendigung ein */ if (istSchlag (I) || e.t + e.d < t0 + .4 || ! da.insert ({ e.line, e.note }).second) return true; e.d -= t0 - e.t; e.t = t0; e.nb = 0; }
        if (I == iDrums && ! kurz && e.t < t1 - 4 - 1e-6) { /* lange Ankuendigung: erst nur Hi-Hat und Ride, in der zweiten Haelfte kommt die Kick dazu */ const bool hut = (e.note >= 3 && e.note <= 6) || e.note == 12 || e.note == 13; if (! hut && ! (e.note == 0 && e.t >= .5 * (t0 + t1))) return true; }
        if (I == iDrums && e.note >= 10 && e.note != 12 && e.note != 13) return true; // das Becken gehoert der Eins des neuen Teils
        return false;
    }), E.end());
    std::map<int, double> erst; for (auto& e : E) if (e.t >= t0 - 1e-6 && e.t < t1 + 4) { auto f = erst.find (e.line); if (f == erst.end() || e.t < f->second) erst[e.line] = e.t; } for (auto& e : E) if (e.t >= t0 - 1e-6 && e.t < t1 + 4 && std::fabs (erst[e.line] - e.t) < 1e-6) { e.leg = 0; e.gest = 0; }
    if (I == iGtr) riff.erase (std::remove_if (riff.begin(), riff.end(), [&] (const Riff& q) { return q.t >= tb - 1e-6 && q.t < t1 - 1e-6; }), riff.end());
}
/** Vom Takt vor dem Einstieg bleibt nur der Weg hinein. ohne: dieselbe Stelle ohne Uebergang gespielt, was dort auch klingt, ist kein Vorlaeufer */
void Planner::siebe (const Slot& sl, const Plan& ohne, std::vector<Ev>& E, double t0, double t1, double dichteAb)
{
    std::map<int, int> takt; int kurz_ = 0; for (auto& e : E) if (e.t >= t1 - 1e-6 && e.t < t1 + 4 - 1e-6) { if (! takt[(int) std::lround (e.t * 24)]++) ++kurz_; } const bool passt = kurz_ >= dichteAb || (sl.inst == iEns && kurz_ >= 2);
    std::set<std::pair<int, int>> A; if (sl.inst != iDrums) for (auto& e : ohne.ev[sl.inst]) if (e.t >= t1 - 4 - 1e-6 && e.t < t1 - 1e-6) A.insert ({ (int) std::lround (e.t * 24), e.note });
    E.erase (std::remove_if (E.begin(), E.end(), [&] (const Ev& e) { return e.t >= t1 - 4 - 1e-6 && e.t < t1 - 1e-6 && (! passt || e.t < t0 - 1e-6 || A.count ({ (int) std::lround (e.t * 24), e.note })); }), E.end());
    std::map<int, double> erst; for (auto& e : E) if (e.t >= t0 - 1e-6 && e.t < t1 + 4) { auto f = erst.find (e.line); if (f == erst.end() || e.t < f->second) erst[e.line] = e.t; } for (auto& e : E) if (e.t >= t0 - 1e-6 && e.t < t1 + 4 && std::fabs (erst[e.line] - e.t) < 1e-6) { e.leg = 0; e.gest = 0; }
    if (sl.inst == iGtr) riff.erase (std::remove_if (riff.begin(), riff.end(), [&] (const Riff& q) { return q.t >= t1 - 4 - 1e-6 && q.t < t1 - 1e-6; }), riff.end());
}
/** Lauf auf z zu (z selbst nicht enthalten): gerade, in Vierergruppen, erst hinab dann hinauf, oder als gebrochener Akkord mit Anlauf */
std::vector<int> Planner::anlauf (int z, int n, int form, const std::array<bool, 12>& SK, int lo) const
{
    std::vector<int> O; for (int i = 0; i < n; ++i) O.push_back (i - n); if (form == 1 && n >= 8) { O.clear(); const int g = n / 4; for (int i = 0; i < n; ++i) { const int q = i / 4, k = i % 4; O.push_back (2 * q + k - (2 * (g - 1) + 4)); } } else if (form == 2 && n >= 8) { O.clear(); const int m = n / 2; for (int i = 0; i < m; ++i) O.push_back (-i); for (int i = m; i < n; ++i) O.push_back (i - n); if (n % 2 == 0) O[(size_t) m] = -m; } else if (form == 3 && n >= 6) { O.clear(); for (int i = 0; i < n; ++i) O.push_back (i < n - 4 ? -4 - 2 * (n - 4 - i) + (i % 2) : i - n); }
    std::vector<int> W; for (int o : O) { int x = z; for (int i = 0; i < std::abs (o); ++i) x = step (x, o < 0 ? -1 : 1, SK); while (x < lo) x += 12; W.push_back (x); } return W;
}
/** Spielt das Schlagzeug triolisch (Shuffle und Verwandte), schwingen alle anderen mit: gerade Achtel ruecken auf die dritte Triole, Sechzehntel passend dazwischen.
    Schwingt mindestens ein Drittel der Schlagzeug-Takte, dann der ganze Song, sonst nur diese Takte. Wer auf einem Viertel selbst Triolen spielt, bleibt dort unveraendert */
void Planner::schwinge (const std::vector<Settings>& s, std::vector<std::shared_ptr<Plan>>& O)
{
    static const std::set<int> T = [] { std::set<int> r; int k = 0; for (auto& p : patterns()) if (p.inst == iDrums) { const std::string n = p.name; if (n == "Shuffle" || n == "Ballade in Triolen" || n == "Sofa-Groove") r.insert (k); ++k; } return r; }();
    std::set<int> da, weich; for (auto& x : s) for (auto& b : x.band) if (b.inst == iDrums && ! b.mute) for (auto& c : b.clips) for (int t = (int) c.a; t < (int) std::ceil (c.b - 1e-6); ++t) { da.insert (t); if (T.count (c.pat)) weich.insert (t); } if (weich.empty()) return; const bool alles = weich.size() * 3 >= da.size();
    auto w = [] (double t) { const double g = std::floor (t + 1e-9), u = ba::mx (0., t - g); return g + (u < .5 ? u * 4 / 3 : 2. / 3 + (u - .5) * 2 / 3); };
    for (auto& P : O) for (int i = 0; i < iCount; ++i)
    {
        if (i == iFx || i == iBeat || i == iKino) continue; auto& E = P->ev[i]; std::set<int> eigen; for (auto& e : E) { const double u = e.t - std::floor (e.t + 1e-4); if (std::fabs (u - 1. / 3) < .03 || std::fabs (u - 2. / 3) < .03) eigen.insert ((int) std::floor (e.t + 1e-4)); }
        auto frei = [&] (double t) { const int b = (int) (t / 4 + 1e-6); return (alles || weich.count (b)) && ! eigen.count ((int) std::floor (t + 1e-4)); }; for (auto& e : E) { const double z = e.t + e.d, z2 = frei (ba::mx (0., z - 1e-4)) ? w (z) : z; if (frei (e.t)) e.t = w (e.t); e.d = ba::mx (.03, z2 - e.t); }
        std::stable_sort (E.begin(), E.end(), [] (const Ev& a, const Ev& b) { return a.t < b.t; });
    }
}
std::vector<std::shared_ptr<Plan>> Planner::alle (const std::vector<Settings>& s, const std::vector<Chord>& cells, uint64_t wurf)
{
    std::vector<Riff> ref; std::vector<std::vector<Riff>> R; int mit = 0; fremd = nullptr; for (auto& x : s) for (auto& b : x.band) if (b.inst == iGtr) { ++mit; break; }
    if (mit > 1 || (mit && s.size() > 1))
    {
        for (auto& x : s) for (auto& b : x.band) if (b.inst == iGtr) { Settings g = x; g.band = { b }; R.push_back (build (g, cells, wurf)->riff); break; }
        const int n = (int) cells.size() / 2 + 1; for (int b = 0; b < n; ++b) for (auto& r : R) { bool da = false; for (auto& q : r) if (q.t >= b * 4. - 1e-6 && q.t < b * 4. + 4 - 1e-6 && q.k != 3) da = true; if (! da) continue; for (auto& q : r) if (q.t >= b * 4. - 1e-6 && q.t < b * 4. + 4 - 1e-6) ref.push_back (q); break; } std::stable_sort (ref.begin(), ref.end(), [] (const Riff& a, const Riff& b) { return a.t < b.t; }); fremd = &ref;
    }
    std::vector<std::shared_ptr<Plan>> O; for (auto& x : s) O.push_back (build (x, cells, wurf)); fremd = nullptr; schwinge (s, O); return O;
}
// ------------------------------------------------------------------ Variationen: jede Nummer veraendert Rhythmus und Toene ein Stueck, immer gleich fuer beide Takes
void Planner::variiereRiff (const Slot& sl)
{
    bool was = false; for (auto& c : sl.clips) was |= c.seed > 0; if (! was) return; std::vector<Riff> N;
    for (auto& q : riff)
    {
        const int b = ba::mn (bars - 1, (int) (q.t / 4 + 1e-6)); const Clip* c = clipBei (sl, b); if (! c || c->seed <= 0 || (q.k == 3 && q.l.size() != 1)) { N.push_back (q); continue; } if (q.k == 3) { const double p1 = q.t - b * 4.; Rng r1 (mix (mix ((uint64_t) c->seed, 7003), (uint64_t) (((b - (int) c->a) % 4 + 4) % 4) * 8 + (uint64_t) (p1 * 2 + .01))); Riff z = q; const auto LL = L (b, p1); const float y1 = r1.u(); int n = z.n; if (p1 >= .45 && y1 < .5f) { const int k = y1 < .14f ? 1 : y1 < .28f ? 2 : y1 < .40f ? -1 : 4; for (int i = 0; i < std::abs (k); ++i) n = step (n, k > 0 ? 1 : -1, LL); if (n < 40) n += 12; } z.n = n; z.l[0].second = n; N.push_back (z); continue; } const double p = q.t - b * 4.; Rng r (mix (mix ((uint64_t) c->seed, 7001), (uint64_t) (((b - (int) c->a) % 4 + 4) % 4) * 64 + (uint64_t) std::lround (p * 12))); const bool weak = std::fmod (p, 1.) > .01, eins = p < .01; const float x = r.u(), y = r.u(); Riff a = q;
        if (weak && x < .12f) continue; if (a.k == 0 && y < .10f && ! eins) { a.k = 1; a.ac = .6f; } else if (a.k == 0 && y < .24f && weak) { const auto LL = L (b, p); int n = step (a.n, y < .17f ? 1 : -1, LL); if (n < 35) n += 12; a.n = n; } else if (a.k == 1 && y < .16f && ! eins) a.k = 2; else if (a.k == 1 && y < .30f && ! eins) { const auto LL = L (b, p); int n = step (a.n, y < .23f ? 1 : -1, LL); if (n < 35) n += 12; a.n = n; }
        if (x > .86f && a.d >= .45) { Riff z = a; z.d = a.d * .5; z.t = a.t + z.d; z.ac = 0; if (z.k == 1) z.k = 0; a.d = z.d; N.push_back (a); N.push_back (z); continue; } if (x > .78f && weak && a.d <= .26 && a.k == 0) { a.d = .125; Riff z = a; z.t += .125; z.up = true; N.push_back (a); N.push_back (z); continue; } N.push_back (a);
    }
    riff = N; std::stable_sort (riff.begin(), riff.end(), [] (const Riff& a, const Riff& b) { return a.t < b.t; });
}
void Planner::variiere (const Slot& sl, std::vector<Ev>& E)
{
    bool was = false; for (auto& c : sl.clips) was |= c.seed > 0; if (! was || E.empty()) return; std::stable_sort (E.begin(), E.end(), [] (const Ev& a, const Ev& b) { return a.t < b.t; }); std::vector<Ev> N; N.reserve (E.size() + 64); const int I = sl.inst; std::vector<double> T; for (auto& e : E) if (T.empty() || e.t > T.back() + 1e-4) T.push_back (e.t); auto frei = [&] (double t) { auto i = std::lower_bound (T.begin(), T.end(), t - .02); return i == T.end() || *i > t + .02; };
    for (size_t i = 0; i < E.size();)
    {
        size_t j = i + 1; while (j < E.size() && E[j].t < E[i].t + 1e-4) ++j; const double t = E[i].t; const int b = ba::mn (bars - 1, ba::mx (0, (int) (t / 4 + 1e-6))); const Clip* c = clipBei (sl, b); if (! c || c->seed <= 0 || basisNr (I, c->pat) >= 0) { for (; i < j; ++i) N.push_back (E[i]); continue; }
        const double p = t - b * 4.; const uint64_t ort = (uint64_t) (((b - (int) c->a) % 4 + 4) % 4) * 64 + (uint64_t) std::lround (p * 12); const uint64_t sd = mix ((uint64_t) c->seed, (uint64_t) I * 7919 + 13); const bool weak = std::fmod (p, 1.) > .01, eins = p < .01;
        if (istEffekt (I)) { for (; i < j; ++i) N.push_back (E[i]); continue; }
        if (I == iPerc || I == iKino) { for (; i < j; ++i) { Rng r (mix (sd, ort * 32 + (uint64_t) E[i].note)); const float x = r.u(); if (weak && x < .14f) continue; N.push_back (E[i]); if (x > .86f && E[i].len <= 0 && frei (t + .25) && p < 3.7) { Ev f = E[i]; f.t += .25; f.vel *= .7f; N.push_back (f); } } continue; }
        if (I == iDrums) { Rng hr (mix (sd, 555)); const int hv = hr.i (4); for (; i < j; ++i) { Ev e = E[i]; if (e.note >= 3 && e.note <= 4 && hv) { Rng q (mix (sd, ort * 32 + 77)); const float w = q.u(); if (hv == 1 && std::fabs (p - 3.5) < .01) e.note = 5; else if (hv == 2 && w < .35f && p < 3.6) { Ev f = e; f.t += .25; if (frei (f.t)) { f.vel *= .62f; N.push_back (f); } } else if (hv == 3 && weak && w < .30f) continue; } if (e.note == 12 && hv == 2 && weak) { Rng q (mix (sd, ort * 32 + 78)); if (q.p (.25f)) e.note = 13; } Rng r (mix (sd, ort * 32 + (uint64_t) e.note)); const float x = r.u(); if (e.note == 0 && weak && x < .22f) continue; if (e.note == 0 && weak && x < .40f && p < 3.7) { e.t += x < .31f ? .25 : -.25; } if (e.note == 1 && e.vel < .3f && x < .35f) continue; if (e.note == 3 && x < .06f && weak) { e.note = 5; } else if ((e.note == 3 || e.note == 4) && x > .94f && weak) continue; N.push_back (e); } if (eins) { Rng r (mix (sd, ort + 9999)); if (r.p (.55f)) { static const double W[7] = { .75, 1.25, 1.75, 2.25, 2.75, 3.25, 3.75 }; const double q = b * 4. + W[r.i (7)]; if (frei (q) || r.p (.5f)) { Ev e = add (I, q, .5, 0, E[i - 1].vel * .85f); P->ev[I].pop_back(); N.push_back (e); } } if (r.p (.5f)) { static const double W[5] = { .75, 1.75, 2.25, 2.75, 3.75 }; Ev e = add (I, b * 4. + W[r.i (5)], .5, 1, r.u (.15f, .24f)); P->ev[I].pop_back(); N.push_back (e); } } continue; }
        Rng r (mix (sd, ort)); const float x = r.u(), y = r.u(); int lo = 200, hi = 0; bool bow = false, riffG = false; double d = 0; for (size_t k = i; k < j; ++k) { lo = ba::mn (lo, (int) E[k].note); hi = ba::mx (hi, (int) E[k].note); bow |= E[k].kind == kBow; riffG |= I == iGtr && E[k].art <= 2; d = ba::mx (d, E[k].d); } const bool einzeln = lo == hi, bassI = I == iBass || I == iSBass || I == iKb;
        // liegende Toene: andere Umkehrung, neuer Einsatz auf der Drei oder Quinte im Bass
        const bool liegt = d >= 1.9 && (bow || I == iPad || I == iOrg || I == iSBass || I == iKb || (I == iPiano && ! einzeln && lo > 48)); if (liegt)
        {
            const int um = y < .30f ? 1 : y < .55f ? -1 : 0; for (; i < j; ++i) { Ev e = E[i]; const bool mel = e.kind == kBow && ((I == iEns && e.line >= 9 && e.line <= 11) || ((I == iChor || I == iKiese || I == iViolin || I == iViola || I == iCello) && e.line == 0)); if (mel || e.d < 1.9) { if (mel && e.d >= (I == iChor ? (S->bpm > 132 ? 3.9 : 1.9) : .9) && y <= .42f) { const double h = e.d >= 2.9 ? e.d - 1 : I == iChor ? 1. : e.d * .5; Ev f = e; f.t = e.t + h; f.d = e.d - h; e.d = h; f.note = (int16_t) step (e.note, y < .21f ? 1 : -1, L (b, ba::mn (3.9, p + h))); f.leg = e.kind == kBow; f.gest = 0; f.rnd ^= 77; N.push_back (e); N.push_back (f); } else N.push_back (e); continue; } const bool tief = bassI || (I == iEns && e.str == 4) || ((I == iChor || I == iKiese) && e.str == 3); if (tief) { if (x < .40f && e.d >= 1.9) { Ev f = e; const double h = e.d * .5; f.t = e.t + h; f.d = h; e.d = h; int q5 = nearPc (ch (b, ba::mn (3.9, p + h)).quint(), e.note + 3); if (q5 >= 24 && q5 <= 55) f.note = (int16_t) q5; f.leg = e.kind == kBow; f.gest = 0; f.rnd ^= 55; N.push_back (e); N.push_back (f); } else N.push_back (e); continue; } if (um) { const int n = schieb (e.note, b, p, um, I, false); if (n >= 40 && n <= 91) e.note = (int16_t) n; } if (x > .62f && e.d >= 3.8) { Ev f = e; const double h = 2; f.t = e.t + h; f.d = e.d - h; e.d = h; const int n = schieb (e.note, b, ba::mn (3.9, p + h), um ? -um : 1, I, false); if (n >= 40 && n <= 91) f.note = (int16_t) n; f.leg = e.kind == kBow; f.gest = 0; f.rnd ^= 33; N.push_back (e); N.push_back (f); continue; } N.push_back (e); }
            continue;
        }
        for (; i < j; ++i)
        {
            Ev e = E[i]; if (I == iGtr && e.art <= 2) { N.push_back (e); continue; }
            if (e.kind == kBow) { const bool mel = I == iEns ? (e.line >= 9 && e.line <= 11) : I == iChor ? e.line == 0 : e.line == 0; if (! mel || e.d < (I == iChor ? (S->bpm > 132 ? 3.9 : 1.9) : .9) || y > .42f) { N.push_back (e); continue; } const double h = e.d >= 2.9 ? e.d - 1 : I == iChor ? 1. : e.d * .5; const auto LL = L (b, p + h); const int n2 = step (e.note, r.s == 0 || y < .21f ? 1 : -1, LL); Ev f = e; e.d = h; f.t = e.t + h; f.d = d > 0 ? E[i].d - h : h; f.note = (int16_t) n2; f.leg = 1; f.gest = 0; f.rnd ^= 77; N.push_back (e); N.push_back (f); continue; }
            const bool kurz = e.d <= 1.6 || I == iAco || I == iPiano; if (kurz && ! eins && x < (weak ? .13f : .06f) && ! (I == iPiano && e.note < 45)) continue; double sh = 0; if (kurz && weak && x > .90f && p > .3 && p < 3.6 && frei (t + (y < .5f ? .25 : -.25))) sh = y < .5f ? .25 : -.25; e.t += sh;
            if (e.nb == 0 || einzeln) { int z = e.note; if (bassI) { if (! eins && einzeln && y < .30f && e.art != 1) { const int q5 = nearPc (ch (b, p).quint(), z + (y < .15f ? 5 : -4)); if (q5 >= 23 && q5 <= 48) z = q5; } else if (! eins && einzeln && y < .42f && weak) { z = step (z, y < .36f ? 1 : -1, L (b, p)); } } else if (einzeln && y < .36f && ! (I == iAco && e.str <= 1)) z = schieb (z, b, p, y < .20f ? 1 : -1, I, false); else if (einzeln && y < .52f && weak) z = step (z, y < .44f ? 1 : -1, L (b, p)); else if (! einzeln && e.note == hi && y < .22f && I != iAco && I != iGtr) z = schieb (z, b, p, y < .13f ? 1 : -1, I, false); if (z != e.note && z >= 16 && z <= 106) { if (I == iAco) { int s = e.str; while (s < 5 && z - kOpen[s] > 9) ++s; while (s > 0 && z < kOpen[s]) --s; if (z >= kOpen[s]) { e.str = (uint8_t) s; e.note = (int16_t) z; } } else e.note = (int16_t) z; } }
            if (kurz && sh == 0 && x > (weak ? .76f : .84f) && x <= .90f && e.d >= .24 && e.nb == 0) { Ev f = e; const double h = e.d >= .9 ? .5 : e.d * .5; f.t = e.t + h; f.d = ba::mx (.1, e.d - h); f.vel *= .84f; f.rnd ^= 991; if (I != iPiano && I != iAco) e.d = h; N.push_back (e); N.push_back (f); continue; } N.push_back (e);
        }
    }
    E = N;
}
// ------------------------------------------------------------------ Noten-Editor: Aenderungen folgen den Akkorden
int Planner::editTon (const Edit& e, const Chord& c, const std::array<bool, 12>& LL) { int pc; if (e.k >= 100) return nearPc ((c.root + e.k - 100) % 12, e.ref); if (e.k >= 0) pc = (c.root + c.iv[(size_t) e.k % c.iv.size()]) % 12; else { int n = c.root + 60; for (int i = 0; i < -e.k - 1; ++i) n = step (n, 1, LL); pc = n % 12; } return nearPc (pc, e.ref); }
int Planner::editFunktion (int note, const Chord& c, const std::array<bool, 12>& LL) { for (size_t i = 0; i < c.iv.size(); ++i) if ((c.root + c.iv[i]) % 12 == note % 12) return (int) i; int n = c.root + 60; for (int i = 0; i < 7; ++i) { if (((n - note) % 12 + 12) % 12 == 0) return -i - 1; const int m = step (n, 1, LL); if (((m - note) % 12 + 12) % 12 > 6 || ((m - note) % 12 + 12) % 12 == 0) { if (((m - note) % 12 + 12) % 12 == 0) return -i - 2; } n = m; } return 100 + ((note - c.root) % 12 + 12) % 12; }
/** Schlagzeug, in dem einzelne Noten geaendert sind: genau das Bild aus dem Notenfenster als vollstaendige Notenliste. Das Muster selbst spielt je nach Takt und Intensitaet andere Becken, die im Fenster nie zu sehen waren */
std::vector<Edit> Planner::sichtbar (const Slot& sl, const Clip& c)
{
    const int a = (int) c.a; Settings T = *S; Slot s = sl; Clip k = c; k.a = 0; k.b = 4; k.lv = .7f; k.tempo = 0; k.vor = 0; k.ed.clear(); s.clips = { k }; s.kurve.clear(); s.ueb = -1; s.uA = .35f; s.uT = .3f; T.band = { s }; T.lay = 0; T.wege = { { 4, 4 } }; for (auto& x : T.kt) x.clear(); int art = aSonst; for (auto& p : PT) if (a >= p.a && a < p.b) art = p.art; T.parts = { { 0, 4, art } };
    std::vector<Chord> K; for (int i = 0; i < 8; ++i) K.push_back (C[(size_t) ba::mn ((int) C.size() - 1, a * 2 + i)]); for (auto& x : K) x.leer = false; std::vector<Riff> R; for (auto q : riff) if (q.t >= a * 4. - 1e-6 && q.t < a * 4. + 16 - 1e-6) { q.t -= a * 4.; for (auto& x : q.l) x.first -= a * 4.; R.push_back (q); }
    Planner n; n.fremd = &R; auto Q = n.build (T, K, wurf_); std::vector<Edit> O; Edit l; l.k = kLeer; l.neu = false; O.push_back (l);
    for (auto& e : Q->ev[sl.inst]) { if (e.t >= 16 - 1e-6) continue; const int b = (int) (e.t / 4 + 1e-6); const double p = e.t - b * 4.; bool weg = false; for (auto& d : c.ed) weg |= ! d.neu && d.k != kLeer && d.b == b && std::fabs (d.p - p) <= .045 && d.ref == e.note; if (weg) continue; Edit x; x.b = b; x.p = (float) p; x.d = (float) e.d; x.v = e.vel; x.k = 0; x.ref = e.note; x.art = sl.inst == iDrums && (e.note == 10 || e.note == 11) && b == 0 && p < .01 ? 9 : -1; O.push_back (x); }
    for (auto& d : c.ed) if (d.neu) O.push_back (d); return O;
}
void Planner::bearbeite (const Slot& sl, std::vector<Ev>& E)
{
    const int I = sl.inst; for (auto& c0 : sl.clips)
    {
        if (c0.ed.empty()) continue; Clip c = c0; if (istSchlag (I) && ! istEffekt (I) && std::none_of (c.ed.begin(), c.ed.end(), [] (const Edit& d) { return d.k == kLeer || d.k >= kNote; })) c.ed = sichtbar (sl, c0); const int a = (int) c.a, z = ba::mn (bars, (int) std::ceil (c.b)); bool leer = false, lern = false; const bool fest = basisNr (I, c.pat) >= 0; /* Basic Key: alles bezieht sich auf die Grundtonart */ const Chord TC = akkordVon (ton); const auto TL = leiterVon (ton); auto cc = [&] (int b, double p) -> const Chord& { return fest ? TC : ch (b, p); }; auto LL = [&] (int b, double p) { return fest ? TL : L (b, p); }; for (auto& d : c.ed) { lern |= d.k >= kNote; leer |= d.k == kLeer || d.k >= kNote; }
        // ersetztes Pattern: vom Muster bleibt nur, was gerade in den naechsten Teil fuehrt
        auto von = [&] (int b) { if (! leer || fest) return 9.; const float ub = (size_t) b < UB.size() ? UB[(size_t) b] : -1.f; const int u = (size_t) b < UE.size() ? UE[(size_t) b] : 0; bool teil = b + 1 == z || ub > 0; for (auto& p : PT) teil |= std::fabs (p.b - (b + 1)) < .01; if (! teil || u <= 0 || ub == 0) return 9.; if (I == iDrums) { auto f = fillAb.find (b); return f == fillAb.end() ? 9. : f->second; } if (istSchlag (I)) return ub > 0 ? 4. - (double) ub : 9.; if (istStreicher (I)) return u == 1 ? 3. : u == 2 ? 2. : ub > 0 ? 0. : 2.; return u >= 2 && I != iPad && I != iChor && I != iKiese ? 3. : 9.; }; std::vector<Ev> alt; for (auto& e : E) if (e.t >= a * 4. - 1e-6 && e.t < z * 4. - 1e-6) alt.push_back (e);
        E.erase (std::remove_if (E.begin(), E.end(), [&] (const Ev& e) { if (e.t < a * 4. - 1e-6 || e.t >= z * 4. - 1e-6) return false; const int b = (int) (e.t / 4 + 1e-6); const double p = e.t - b * 4.; if (leer) return p < von (b) - 1e-6; for (auto& d : c.ed) { if (d.k == kLoch) { if (d.b == (b - a) % 4 && p >= d.p - .045 && p < d.p + d.d - .045) return true; continue; } if (d.neu || d.b != (b - a) % 4 || std::fabs (d.p - p) > .045) continue; if (istSchlag (I)) { if (d.ref == e.note) return true; continue; } const int n = editTon (d, cc (b, p), LL (b, p)); if (n % 12 == e.note % 12 && std::abs (n - e.note) <= 7) return true; } return false; }), E.end());
        std::map<int, double> bindet; // gebundene Toene: jede Stimme haengt am Ton davor
        auto setz = [&] (double t, double len, int n, float vel, int art, const std::vector<Bend>& B)
        {
            while (n < 21) n += 12; while (n > 103) n -= 12; len = ba::mx (.1, len); if (art < 0)
            {
                const Ev* vb = nullptr; double bd = 1e9; for (auto& e : alt) { const double q = std::fabs (e.t - t) + .02 * std::abs (e.note - n); if (q < bd) { bd = q; vb = &e; } } Ev v; if (vb) v = *vb;
                if (I == iGtr) art = ! vb ? 3 : v.art == 1 && len > ba::mx (.35, v.d * 1.6) ? 0 : v.art == 1 && n > 48 ? 2 : (v.art == 0 && len < .3) ? 2 : v.art; else if (istStreicher (I)) art = len >= .7 ? 0 : vb && v.kind == kPluck && v.art == 3 ? 4 : 3; else if (I == iChor) art = vb ? v.art : 0; else if (I == iKiese) art = vb && (v.kind == kBow) == (len >= .7) ? v.art : len >= .7 ? 2 : 1; else if (istNatur (I)) art = len * sek < .3 ? 1 : 0; else art = 0;
                if (! istStreicher (I) && I != iGtr && I != iAco && I != iBass && I != iPiano && I != iChor && I != iKiese && vb) { Ev& e = add (I, t, len, n, vel); e.art = istNatur (I) ? (uint8_t) art : v.art; e.rel = v.rel; e.line = v.line; e.pan = v.pan; e.str = v.str; e.nb = (uint8_t) ba::mn (4, (int) B.size()); for (int q = 0; q < e.nb; ++q) e.b[q] = B[(size_t) q]; return; }
            }
            int nr = 0; if (((istStreicher (I) && art == 1) || (istSatz (I) && art == 3))) for (auto& e : E) if (std::fabs (e.t - t) < .06 && e.line >= 30 && e.line < 38) ++nr;
            for (auto& w : stimmen (I, n, vel, len, art, *S, sek))
            {
                Ev& e = add (I, t, w.d, n, vel); e.art = w.art; e.kind = w.kind; e.line = w.line; e.str = w.str; e.pan = w.pan; e.rel = w.rel; e.leg = w.leg; e.gest = w.gest; e.nb = (uint8_t) ba::mn (4, (int) B.size()); for (int q = 0; q < e.nb; ++q) e.b[q] = B[(size_t) q];
                if (w.leg) { e.line = (uint8_t) (30 + ba::mn (7, nr)); auto f = bindet.find (e.line); const double vor = f == bindet.end() ? -9 : f->second; bindet[e.line] = t; const int ln = e.line; const double tt = t; if (t - vor > 8) e.leg = 0; else for (auto& o : E) if (o.line == ln && std::fabs (o.t - vor) < 1e-6 && o.t + o.d > tt - .6) o.d = tt - o.t; }
                if (e.kind == kBow) { auto& D = P->dyn[I * 100 + e.line].p; D.push_back ({ t, .18f + .7f * vel }); D.push_back ({ t + len * .5, .24f + .74f * vel }); D.push_back ({ t + len, .16f + .7f * vel }); std::stable_sort (D.begin(), D.end(), [] (auto& x, auto& y) { return x.first < y.first; }); }
            }
        };
        for (int b = a; b < z; ++b) for (auto& d : c.ed)
        {
            if (lern || ! d.neu || d.k == kLeer || d.k == kLoch || d.b != (b - a) % 4) continue; const double p = d.p; if (I == iDrums && d.art == 9 && b != a && std::none_of (PT.begin(), PT.end(), [&] (const Part& x) { return b == (int) x.a; })) continue; /* das Becken am Anfang gehoert der Eins des Teils, nicht jedem vierten Takt */ const float lk = [&] { if (! istSchlag (I)) return 1.f; float l = c.lv; if ((size_t) b < sl.kurve.size()) l = (.30f + l) * sl.kurve[(size_t) b]; return (.42f + .46f * clampf (l, 0, 1)) / .742f; }(); const float dv = clampf (d.v * lk, .02f, 1.f); if (leer && p >= von (b) - 1e-6) continue; if (ch (b, p).leer) continue; const double t = b * 4. + p; if (t >= c.b * 4 - 1e-6) continue; if (istEffekt (I)) continue; if (I == iKino) { kino (b, p, ba::mn (kKinoTeile - 1, ba::mx (0, d.ref)), dv); continue; } if (I == iPerc) { Ev& e = add (I, t, .5, ba::mn (22, ba::mx (0, d.ref)), dv); e.line = e.str = (uint8_t) e.note; continue; } if (I == iDrums) { Ev& e = add (I, t, ba::mx (.05, (double) d.d), ba::mn (17, ba::mx (0, d.ref)), dv); e.str = (uint8_t) (d.ref >= 3 && d.ref <= 6 ? 1 : 0); continue; }
            setz (t, d.d, editTon (d, cc (b, p), LL (b, p)), d.v, d.art, {});
        }
        if (lern && fest) lerneBasis (sl, c, a, z, setz); else if (lern) lerne (sl, c, a, z, von, setz);
        // die anderen hoeren auf das neue Riff: Bass und Drums folgen ihm wie dem alten
        if (leer && ! fest && I == iGtr)
        {
            riff.erase (std::remove_if (riff.begin(), riff.end(), [&] (const Riff& q) { return q.t >= a * 4. - 1e-6 && q.t < z * 4. - 1e-6 && q.t - 4. * std::floor (q.t / 4 + 1e-6) < von ((int) (q.t / 4 + 1e-6)) - 1e-6; }), riff.end()); std::map<int, Riff> N; 
            for (auto& e : E) { if (e.t < a * 4. - 1e-6 || e.t >= z * 4. - 1e-6 || e.t - 4. * std::floor (e.t / 4 + 1e-6) >= von ((int) (e.t / 4 + 1e-6)) - 1e-6) continue; const int tk = (int) std::lround (e.t * 96); auto f = N.find (tk); if (f == N.end()) N[tk] = Riff { e.t, e.d, e.art == 1 ? 0 : 1, e.note, e.vel, e.up != 0, {} }; else { f->second.n = ba::mn (f->second.n, (int) e.note); f->second.d = ba::mx (f->second.d, e.d); } }
            for (auto& q : N) riff.push_back (q.second); std::stable_sort (riff.begin(), riff.end(), [] (const Riff& x, const Riff& y) { return x.t < y.t; });
        }
    }
}
// ------------------------------------------------------------------ Chor: vier Gruppen. str/line 0 Sopran 1 Alt 2 Tenor 3 Bass, art = Vokal: 0 Ah 1 Oh 2 Uh 3 Eh
void Planner::chor (const Slot& sl)
{
    auto V = leadVoices (C, 3, 55, 79, 66, 15); auto B = bassLine (C, 41, 55, 47); std::vector<float> lvb ((size_t) bars, 0.f); std::vector<int> pb ((size_t) bars, -1), arb ((size_t) bars, aSonst); uint64_t sd = 1; jeTakt (sl, [&] (const Ctx& c) { lvb[(size_t) c.bar] = c.lv; pb[(size_t) c.bar] = c.pat; arb[(size_t) c.bar] = c.art; sd = c.seed; });
    auto M_ = [&] (int b) -> const MChor& { return kChor[(size_t) ba::mn ((int) kChor.size() - 1, ba::mx (0, pb[(size_t) b]))]; }; auto vok = [&] (int b, bool kurz) { if (S->vokal >= 0) return S->vokal; const auto& m = M_ (b); if (m.vokal >= 0) return m.vokal; const float l = lvb[(size_t) b]; return kurz ? (l > .8f ? 3 : 0) : l < .40f ? 2 : l < .60f ? 1 : 0; };
    auto lvl = [&] (double t) { const int b = ba::mn (bars - 1, ba::mx (0, (int) (t / 4))); float l = lvb[(size_t) b]; if (pb[(size_t) b] >= 0) if (const float s0 = M_ (b).schwell) l = clampf (l + s0 * (.42f * (float) (std::fmod (t / 4., 4.) / 4.) - .24f), .04f, 1.f); const float ln = lvb[(size_t) ba::mn (bars - 1, b + 1)]; if (ln > l + .08f) l += (ln - l) * .8f * smooth ((float) ((t - b * 4.) / 4. - .25)); return .14f + .74f * l; };
    std::vector<std::array<double, 3>> MS, MT; melodie (sl, 66, 81, 73, MS, mix (sd, 31)); melodie (sl, 55, 67, 61, MT, mix (sd, 37)); std::vector<std::array<double, 3>> N[6]; Rng r (mix (sd, 41));
    // der Chor singt nie schneller als Viertel: kurze Toene gehen im langen davor auf
    const double RR = S->bpm > 132 ? 2. : 1.; auto ruhig = [&] (std::vector<std::array<double, 3>>& Z) { std::vector<std::array<double, 3>> O; for (auto m : Z) { const double e = m[0] + m[1]; m[0] = std::floor (m[0] / RR + .25) * RR; m[1] = ba::mx (RR, e - m[0]); if (O.size() && (m[0] - O.back()[0] < RR - .01 || (e - m[0] < .8 && m[0] - (O.back()[0] + O.back()[1]) < .3))) { O.back()[1] = ba::mx (O.back()[1], e - O.back()[0]); continue; } if (O.size() && O.back()[0] + O.back()[1] > m[0]) O.back()[1] = m[0] - O.back()[0]; O.push_back (m); } Z = O; }; ruhig (MS); ruhig (MT);
    auto mel = [&] (int b, std::vector<std::array<double, 3>>& Z, const std::vector<std::array<double, 3>>& Q, int vs) { for (auto& m : Q) if (m[0] >= b * 4. - 1e-6 && m[0] < b * 4. + 4 - 1e-6) Z.push_back ({ m[0], m[1], m[2] + vs }); };
    for (int b = 0; b < bars; ++b)
    {
        if (pb[(size_t) b] < 0) continue; ueAt (b); const auto& m = M_ (b); const double o = b * 4.; const int h2 = halb (b) ? 2 : 1; auto halt = [&] (int j) { for (int h = 0; h < h2; ++h) { const int n = j == 3 ? B[(size_t) b * 2 + (size_t) h] : V[(size_t) b * 2 + (size_t) h][(size_t) (2 - j)]; const int nz = b + 1 < bars ? (j == 3 ? B[(size_t) b * 2 + 2] : V[(size_t) b * 2 + 2][(size_t) (2 - j)]) : n; if (h2 == 1 && m.typ == 1 && j < 3 && (b + j) % 2 == 0) { const int nb = step (n, r.p (.6f) ? 1 : -1, L (b, 2)); if (std::abs (nb - n) <= 2) { N[j].push_back ({ o, 2, (double) n }); N[j].push_back ({ o + 2, 1, (double) nb }); N[j].push_back ({ o + 3, 1, (double) n }); continue; } } if (h2 == 1 && uE >= 2 && std::abs (nz - n) >= 3 && std::abs (nz - n) <= 5 && j < 3) { N[j].push_back ({ o, 3, (double) n }); N[j].push_back ({ o + 3, 1, (double) wayTo (n, nz, L (b, 3), 1, 40)[0] }); } else N[j].push_back ({ o + h * 2, h2 == 2 ? 2. : 4., (double) n }); } };
        auto will = [&] (int j) { return (m.stimmen >> j & 1) != 0; };
        switch (m.typ)
        {
            case 0: case 1: for (int j = 0; j < 4; ++j) if (will (j)) halt (j); break;
            case 2: mel (b, N[0], MS, 0); for (int j = 1; j < 4; ++j) if (will (j)) halt (j); break;
            case 3: mel (b, N[0], MS, 0); mel (b, N[2], MS, -12); if (lvb[(size_t) b] > .5f) { halt (1); halt (3); } break;
            case 4: if (b % 4 < 2) { mel (b, N[2], MT, 0); halt (3); } else { mel (b, N[0], MS, 0); halt (1); } break;
            case 6: for (int k = 0; k < 2; ++k) for (int j = 0; j < 4; ++j) { int n = j == 3 ? B[(size_t) b * 2 + (size_t) k] : V[(size_t) b * 2 + (size_t) k][(size_t) (2 - j)]; if (k && j != 3 && h2 == 1 && (j + b) % 3 == 0) n = step (n, j == 1 ? -1 : 1, L (b, 2)); if (k && j == 3 && h2 == 1 && b + 1 < bars && uE > 0) n = wayTo (n, B[(size_t) b * 2 + 2], L (b, 2), 1, 38)[0]; N[j].push_back ({ o + k * 2, 2, (double) n }); } break;
            case 8: halt (0); halt (3); for (int j = 1; j < 3; ++j) for (int k = 0; k < 2; ++k) { int n = V[(size_t) b * 2 + (size_t) k][(size_t) (2 - j)]; if (h2 == 1 && k == (j + b) % 2) n = step (n, (b / 2 + j) % 2 ? 1 : -1, L (b, k * 2)); N[j].push_back ({ o + k * 2, 2, (double) n }); } break;
            case 9: halt (0); halt (3); halt (2); for (int k = 0; k < h2; ++k) { const int n = V[(size_t) b * 2 + (size_t) k][1], u = step (n, 1, L (b, k * 2)); const double d = h2 == 2 ? 1. : 2.; if (u - n <= 2) { N[1].push_back ({ o + k * 2, d, (double) u }); N[1].push_back ({ o + k * 2 + d, d, (double) n }); } else N[1].push_back ({ o + k * 2, 2 * d, (double) n }); } break;
            case 10: halt (2); halt (3); if (b == 0 || pb[(size_t) b - 1] != pb[(size_t) b] || b % 4 == 0) { for (int j = 0; j < 2; ++j) N[j].push_back ({ o + 1 + (1 - j), 3. - (1 - j), (double) V[(size_t) b * 2 + 1][(size_t) (2 - j)] }); } else { halt (0); halt (1); } break;
            case 7: mel (b, N[0], MS, 0); break;
            default: break;
        }
        const char* q = takt (m.q, b); const int nn = len (q); const float v = .34f + .56f * lvb[(size_t) b]; for (int k = 0; k < nn; ++k) { if (q[k] == '.' || q[k] == '-') continue; int l = 1; while (k + l < nn && q[k + l] == '.') ++l; const double p = 4. * k / nn; const float ph = .05f * (float) std::sin (kPi * (b % 4) / 3.); for (int j = 0; j < 4; ++j) { if (q[k] == 'm' && j < 2) continue; if (q[k] == 'f' && j > 1) continue; const int n = j == 3 ? B[(size_t) b * 2 + (p >= 2)] : V[(size_t) b * 2 + (p >= 2)][(size_t) (2 - j)]; Ev& e = add (iChor, o + p, ba::mn (4. * l / nn * .85, m.typ == 5 ? .9 : .5), n, v + ph + (q[k] == 'X' ? .10f : -.08f)); e.line = (uint8_t) (20 + j); e.str = (uint8_t) j; e.art = (uint8_t) vok (b, true); e.rel = .13f; e.dt = r.n (.007f * hU); } }
        bool teil = imWeg (b); for (auto& t : PT) teil |= std::fabs (t.a - (b + 1)) < .01; if (teil && uE >= 2 && m.typ != 5 && b + 1 < bars && pb[(size_t) b + 1] >= 0 && N[0].size()) { int z = V[(size_t) b * 2 + 2][2]; const int n = uE == 3 ? 2 : 1; const double ab = o + 4 - n; auto w = wayTo ((int) N[0].back()[2], z, L (b, 3), n, 58); std::vector<std::array<double, 3>> O; for (auto& x : N[0]) { if (x[0] + x[1] <= ab + 1e-6) O.push_back (x); else if (x[0] < ab - .2) O.push_back ({ x[0], ab - x[0], x[2] }); } N[0] = O; for (int k = 0; k < n; ++k) N[0].push_back ({ ab + k, 1., (double) w[(size_t) k] }); }
        if (arb[(size_t) b] == aRefrain && lvb[(size_t) b] > .7f && (m.typ == 2 || m.typ == 0) && m.stimmen == 15) for (int h = 0; h < h2; ++h) { const int n = B[(size_t) b * 2 + (size_t) h]; N[4].push_back ({ o + h * 2, h2 == 2 ? 2. : 4., (double) (n - 12 >= 38 ? n - 12 : n + 12) }); }
    }
    for (int j = 0; j < 5; ++j)
    {
        std::stable_sort (N[j].begin(), N[j].end(), [] (auto& a, auto& b) { return a[0] < b[0]; }); ruhig (N[j]); std::vector<std::array<double, 3>> Q; for (auto& n : N[j]) { if (! Q.empty() && Q.back()[2] == n[2] && std::fabs (Q.back()[0] + Q.back()[1] - n[0]) < 1e-6 && n[1] >= 2 && Q.back()[1] < 7.9 && Rng (mix (sd, 9000 + (uint64_t) j * 101 + (uint64_t) std::lround (n[0] * 4) * 7)).p (.5f)) Q.back()[1] += n[1]; else Q.push_back (n); }
        const bool vorn = j == 0; bogen (P->dyn[iChor * 100 + j], Q, mix (sd, 60 + (uint64_t) j), 0, [&] (double t) { const int b = ba::mn (bars - 1, (int) (t / 4)); const int ty = pb[(size_t) b] >= 0 ? M_ (b).typ : 0; const float x = ty == 2 || ty == 3 ? (vorn ? .10f : -.08f) : 0; return clampf (lvl (t) + x, .04f, .97f); }, .13f, j * .03); Rng q (mix (sd, 80 + (uint64_t) j));
        for (size_t i = 0; i < Q.size(); ++i) { Ev& e = add (iChor, Q[i][0], Q[i][1], (int) Q[i][2], .7f); e.kind = kBow; e.line = (uint8_t) j; e.str = (uint8_t) (j == 4 ? 3 : j); e.art = (uint8_t) vok (ba::mn (bars - 1, (int) (Q[i][0] / 4 + 1e-6)), false); e.leg = i && std::fabs (Q[i - 1][0] + Q[i - 1][1] - Q[i][0]) < 1e-6; e.gest = e.leg && Q[i - 1][2] == Q[i][2] ? 3 : 0; e.dt = q.n (.012f * hU); e.rel = .45f; }
    }
}
// ------------------------------------------------------------------ Kiese: Pop-Chor, Barbershop und Unsinn. str/line 0 Hoch 1 Mitte 2 Tief 3 Bass; lange Toene art 0 bis 5, kurze 0 Bom 1 Dou 2 dumm
void Planner::kiese (const Slot& sl)
{
    auto V = leadVoices (C, 3, 48, 70, 59, 15); auto B = bassLine (C, 40, 53, 46); const size_t nb = (size_t) bars; std::vector<float> lvb (nb, 0.f); std::vector<int> pb (nb, -1); uint64_t sd = 1; jeTakt (sl, [&] (const Ctx& c) { lvb[(size_t) c.bar] = c.lv; pb[(size_t) c.bar] = c.pat; sd = c.seed; });
    auto M_ = [&] (int b) -> const MKiese& { return kKiese[(size_t) ba::mn ((int) kKiese.size() - 1, ba::mx (0, pb[(size_t) b]))]; }; auto vz = [&] (int b, double p) -> size_t { return (size_t) b * 2 + (p >= 2 - 1e-6 ? 1 : 0); }; auto laut = [&] (int b, double p) { if (S->kVokal >= 0) return S->kVokal == 0 ? 1 : S->kVokal; const auto& m = M_ (b); (void) p; return m.typ == 4 ? (b % 2 ? 1 : 2) : m.typ == 7 ? (b % 4 < 2 ? 1 : 2) : m.lang; };
    auto lvl = [&] (double t) { const int b = ba::mn (bars - 1, ba::mx (0, (int) (t / 4))); float l = lvb[(size_t) b]; if (pb[(size_t) b] >= 0) if (const float s0 = M_ (b).schwell) l = clampf (l + s0 * (.40f * (float) (std::fmod (t / 4., 2.) / 2.) - .20f), .05f, 1.f); const float ln = lvb[(size_t) ba::mn (bars - 1, b + 1)]; if (ln > l + .08f) l += (ln - l) * .8f * smooth ((float) ((t - b * 4.) / 4. - .25)); return .18f + .72f * l; };
    std::vector<std::array<double, 3>> MS; melodie (sl, 55, 71, 63, MS, mix (sd, 31)); std::vector<std::array<double, 3>> N[4]; Rng r (mix (sd, 41)); int wechsel = 0;
    auto kurz = [&] (int j, double t, double d, int n, float v, char a) { Ev& e = add (iKiese, t, d, n, v); e.line = (uint8_t) (20 + j); e.str = (uint8_t) j; e.art = (uint8_t) (a == 'B' ? 0 : a == 'H' ? 2 : a == 'w' ? wechsel++ % 2 : a == 'q' ? 1 + (wechsel++ % 3 == 2) : 1); e.rel = .09f; e.dt = r.n (.004f * hU) + (j < 3 ? .0025f * (float) j * hU : 0); };
    auto ton = [&] (int b, double p, int k) { const auto& v = V[vz (b, p)]; const int o = (k - 1) / 3; int n = v[(size_t) ((k - 1) % 3)] + 12 * o; while (n > 74) n -= 12; return n; };
    for (int b = 0; b < bars; ++b)
    {
        if (pb[(size_t) b] < 0) continue; ueAt (b); const auto& m = M_ (b); const double o = b * 4.; const bool h = halb (b); const int nx = ba::mn (bars - 1, b + 1); bool teil = imWeg (b); for (auto& t : PT) teil |= std::fabs (t.a - (b + 1)) < .01; const float lv = lvb[(size_t) b]; const float v0 = .36f + .52f * lv; const float ph = .04f * (float) std::sin (kPi * (b % 4) / 3.);
        const char* qb = takt (m.bass, b); const char* qa = takt (m.akk, b); const char* qm = takt (m.mel, b); const char* ql = takt (m.lq, b); const bool bassKurz = len (qb) > 0; auto stimme = [&] (int j, double p) { return j == 3 ? B[vz (b, p)] : V[vz (b, p)][(size_t) (2 - j)]; };
        if (m.lang >= 0)
        {
            const bool mel = m.typ == 2 || m.typ == 3 || (m.typ == 7 && b % 4 < 2); if (mel) for (auto& x : MS) if (x[0] >= o - 1e-6 && x[0] < o + 4 - 1e-6) N[0].push_back (x);
            for (int j = mel ? 1 : 0; j < 4; ++j)
            {
                if ((j == 3 && bassKurz) || m.typ == 3 || (m.typ == 7 && b % 4 < 2 && j != 3)) continue;
                if (m.typ == 6) { const int nn = len (ql); for (int k = 0; k < nn; ++k) { if (ql[k] != 'X') continue; int l = 1; while (k + l < nn && ql[k + l] == '.') ++l; const double p = 4. * k / nn; N[j].push_back ({ o + p, ba::mx (.2, 4. * l / nn - .08), (double) stimme (j, p) }); } continue; }
                if (m.typ == 5) { const double a = (3 - j) * .5; if (b % 2 == 0 || h) { N[j].push_back ({ o + a, (h ? 2. : 4.) - a, (double) stimme (j, 0) }); if (h) N[j].push_back ({ o + 2, 2, (double) stimme (j, 2) }); } else N[j].push_back ({ o, 4, (double) stimme (j, 0) }); continue; }
                const int n = stimme (j, 0), nz = j == 3 ? B[(size_t) nx * 2] : V[(size_t) nx * 2][(size_t) (2 - j)]; if (h) { N[j].push_back ({ o, 2, (double) n }); N[j].push_back ({ o + 2, 2, (double) stimme (j, 2) }); continue; }
                if ((m.typ == 1 || m.typ == 2) && j < 3 && (b + j) % 2 == 0) { const int k = step (n, r.p (.6f) ? 1 : -1, L (b, 2)); N[j].push_back ({ o, 2, (double) n }); N[j].push_back ({ o + 2, 1, (double) k }); N[j].push_back ({ o + 3, 1, (double) n }); continue; }
                // Barbershop: vor der Quinte abwaerts rutscht die Mitte in die kleine Septime
                const Chord& c = ch (b, 2); if (bassKurz && j == 1 && ! c.moll && ch (nx).root == (c.root + 5) % 12) { const int s7 = nearPc ((c.root + 10) % 12, n, 48, 70); if (std::abs (s7 - n) <= 4) { N[j].push_back ({ o, 3, (double) n }); N[j].push_back ({ o + 3, 1, (double) s7 }); continue; } }
                if (uE >= 2 && std::abs (nz - n) >= 3 && std::abs (nz - n) <= 5) { N[j].push_back ({ o, 3, (double) n }); N[j].push_back ({ o + 3, 1, (double) wayTo (n, nz, L (b, 3), 1, 38)[0] }); } else N[j].push_back ({ o, 4, (double) n });
            }
        }
        const double steigt = teil && uE >= 2 ? (uE == 3 ? 3. : 3.5) : 9.; auto wie = [&] (size_t i) { const size_t n = std::strlen (m.art); return n ? m.art[ba::mn (n - 1, i)] : 'D'; };
        { const int nn = len (qb); int gang = 0; for (int k = 0; k < nn; ++k) gang += qb[k] == 'W'; int g = 0, alt = B[(size_t) b * 2]; const int z = B[(size_t) nx * 2]; for (int k = 0; k < nn; ++k) { const char c = qb[k]; if (c == '.' || c == '-') continue; const double p = 4. * k / nn; int l = 1; while (k + l < nn && qb[k + l] == '.') ++l; const int R = B[vz (b, p)]; const Chord& a = ch (b, p); int n = R; if (c == '5') { n = nearPc (a.quint(), R - 1, 38, 57); } else if (c == '3') n = nearPc (a.terz(), R + 3, 38, 57); else if (c == 'W') { const auto w = wayTo (alt, z, L (b, p), ba::mx (1, gang), 38); n = b + 1 < bars && uE > 0 ? w[(size_t) ba::mn ((int) w.size() - 1, g)] : R; ++g; } alt = n; kurz (3, o + p, ba::mn (4. * l / nn * .92, .85), n, v0 + ph + (k == 0 ? .10f : c == 'R' ? .03f : -.02f), wie (0)); } }
        { const int nn = len (qa); for (int k = 0; k < nn; ++k) { const char c = qa[k]; if (c == '.' || c == '-') continue; const double p = 4. * k / nn; if (p >= steigt - 1e-6) continue; int l = 1; while (k + l < nn && qa[k + l] == '.') ++l; for (int j = 0; j < 3; ++j) { if (c == 'f' && j == 2) continue; kurz (j, o + p, ba::mn (4. * l / nn * .9, .6), stimme (j, p), v0 + ph + (c == 'X' ? .06f : -.10f), wie (1)); } } }
        { const int nn = len (qm); for (int k = 0; k < nn; ++k) { const char c = qm[k]; if (c < '1' || c > '6') continue; const double p = 4. * k / nn; if (p >= steigt - 1e-6 && len (qa) == 0) continue; int l = 1; while (k + l < nn && qm[k + l] == '.') ++l; kurz (0, o + p, ba::mn (4. * l / nn * .95, .7), ton (b, p, c - '0'), v0 + ph + (k % 4 == 0 ? .06f : -.05f), wie (2)); } }
        // in den naechsten Teil: alle Stimmen laufen gemeinsam hinein
        if (steigt < 4 && (len (qa) || len (qm)) && b + 1 < bars && pb[(size_t) nx] >= 0) { const int n = steigt < 3.2 ? 4 : 2; const double s = (4 - steigt) / n; for (int j = 0; j < 3; ++j) { const auto w = wayTo (stimme (j, 3), V[(size_t) nx * 2][(size_t) (2 - j)], L (b, 3), n, 46); for (int k = 0; k < n; ++k) kurz (j, o + steigt + k * s, s * .9, w[(size_t) k], v0 + .03f + .05f * (float) k, wie (1)); } }
    }
    for (int j = 0; j < 4; ++j)
    {
        std::stable_sort (N[j].begin(), N[j].end(), [] (auto& a, auto& b) { return a[0] < b[0]; }); std::vector<std::array<double, 3>> Q; for (auto& n : N[j]) { const bool gleich = Q.size() && laut ((int) (Q.back()[0] / 4 + 1e-6), 0) == laut (ba::mn (bars - 1, (int) (n[0] / 4 + 1e-6)), 0); if (gleich && Q.back()[2] == n[2] && std::fabs (Q.back()[0] + Q.back()[1] - n[0]) < 1e-6 && n[1] >= 2 && Q.back()[1] < 11.9 && r.p (.6f)) Q.back()[1] += n[1]; else Q.push_back (n); }
        bogen (P->dyn[iKiese * 100 + j], Q, mix (sd, 60 + (uint64_t) j), 0, [&] (double t) { const int b = ba::mn (bars - 1, (int) (t / 4)); const int ty = pb[(size_t) b] >= 0 ? M_ (b).typ : 0; const float x = ty == 2 || ty == 7 ? (j == 0 ? .10f : -.10f) : 0; return clampf (lvl (t) + x, .04f, .97f); }, .13f, j * .03); Rng q (mix (sd, 80 + (uint64_t) j));
        for (size_t i = 0; i < Q.size(); ++i) { Ev& e = add (iKiese, Q[i][0], Q[i][1], (int) Q[i][2], .7f); e.kind = kBow; e.line = (uint8_t) j; e.str = (uint8_t) j; e.art = (uint8_t) ba::mx (0, laut (ba::mn (bars - 1, (int) (Q[i][0] / 4 + 1e-6)), 0)); e.leg = i && std::fabs (Q[i - 1][0] + Q[i - 1][1] - Q[i][0]) < 1e-6; e.gest = e.leg && Q[i - 1][2] == Q[i][2] ? 3 : 0; e.dt = q.n (.010f * hU); e.rel = Q[i][1] < 1.2 ? .16f : .40f; }
    }
}
} // namespace ba
