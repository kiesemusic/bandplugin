// Neue Spielweisen aus den Tabellen in Muster.cpp: Gitarren, Piano, Bass, Drums, Orgel und Synthies
#include "Muster.h"
namespace ba {
static int len (const char* q) { return (int) std::strlen (q); }
void Planner::gitarreNeu (const Slot&, const Ctx& c, int r0, int r1, int z)
{
    const auto& m = kGtr[(size_t) (c.pat - 11)]; const int b = c.bar; const double o = b * 4.; const char* q = takt (m.q, b); const bool wechsel = r1 != z || b % 2; const bool lauf = uE >= 2 && b % 2 && wechsel && c.pat != 15; const int stop = lauf ? 12 : 16; auto root = [&] (int p) { return p >= 8 ? r1 : r0; };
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
        auto zup = [&] (double p, double l, int n, float vel, int st, int art) -> Ev& { Ev& e = add (iGtr, o + p, l, n, vel); e.line = (uint8_t) g; e.str = (uint8_t) st; e.art = (uint8_t) art; e.rel = cl ? .06f : .03f; return e; }; auto bn = [&] (double p) { return 40 + (ch (b, p).bass + 8) % 12; }; const int z = 40 + (ch (b + 1 < bars ? b + 1 : 0).bass + 8) % 12; const bool weg = uE >= 2 && b % 4 == 3;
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
    const auto& D = kDrum[(size_t) ba::mn ((int) kDrum.size() - 1, c.pat - 15)]; const int b = c.bar; const double o = b * 4.; Rng r (mix (c.seed, (uint64_t) b * 19 + 7)); const float v = .42f + .46f * c.lv; auto H = [&] (double p, int pc, float vel) { Ev& e = add (iDrums, o + p, .5, pc, vel); e.str = (uint8_t) (pc >= 3 && pc <= 6 ? 1 : 0); };
    const bool fill = D.fill > 0 && (c.last || b % 8 == 7), crash = c.first || (b % 8 == 0 && c.ref); const double stop = fill ? (c.vorRef && c.lv > .4f ? 2 : c.lv > .6f && D.fill >= 1 ? 2.5 : 3) : 4; if (crash && D.fill >= 1) H (0, c.ref ? 10 : 11, v + .06f);
    for (auto& s : D.s) { const char* q = takt (s.q, b); const int N = len (q); int pc = s.pc; if (pc == 3 && c.lv > .72f && S->kit != 2 && N <= 8) pc = 4; if (pc == 12 && c.lv < .3f) pc = 3; for (int k = 0; k < N; ++k) { const double p = 4. * k / N; if (q[k] == '.' || p >= stop) continue; if (crash && k == 0 && D.fill >= 1 && (pc >= 3 && pc <= 6)) continue; H (p, pc, q[k] == 'g' ? .16f + r.u (0, .07f) : v + s.v + (q[k] == 'X' ? .08f : -.02f) + r.n (.012f)); } }
    if (stop < 4) fuell (c, stop, v);
}
void Planner::fuell (const Ctx& c, double stop, float v)
{
    Rng r (mix (c.seed, (uint64_t) c.bar * 23 + 9)); const double o = c.bar * 4.; auto H = [&] (double p, int pc, float vel) { Ev& e = add (iDrums, o + p, .5, pc, vel); (void) e; }; const int n = (int) std::round ((4 - stop) * 4), fo = r.i (5); const float st = c.vorRef ? .08f : 0;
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
    const int I = sl.inst; const int mi = I == iPad ? 62 : I == iLead ? 74 : I == iPluck ? 70 : I == iArp ? 64 : 64; auto V4 = leadVoices (C, 4, mi - 13, mi + 13, mi, 19); auto V3 = leadVoices (C, 3, mi - 9, mi + 13, mi, 13); auto B = bassLine (C, I == iSBass ? 26 : 34, I == iSBass ? 38 : 46, I == iSBass ? 31 : 39); std::vector<std::array<double, 3>> M; melodie (sl, 66, 86, 76, M, mix (base, 700 + (uint64_t) I)); const int npad = patCount (I); (void) npad;
    std::map<int, Ev*> halt; (void) halt; std::vector<std::array<double, 4>> H; // liegende Toene ueber Takte zusammenfassen: t, d, n, v
    jeTakt (sl, [&] (const Ctx& c)
    {
        const auto& m = musterSyn (I, c.pat); const int b = c.bar; const double o = b * 4.; Rng r (mix (c.seed, (uint64_t) b * 7 + 3)); const float v = .34f + .52f * c.lv; auto E = [&] (double p, double d, int n, float vel) -> Ev& { Ev& e = add (I, o + p, d, n, vel); e.rel = .1f; return e; }; const char* q = takt (m.q, b); const int N = len (q); auto rest = [&] (double p) { return (p < 2 && halb (b) ? 2 : 4) - p; }; auto Vo = [&] (double p) -> const Voicing& { return V4[(size_t) b * 2 + (p >= 2)]; };
        const bool weg = uE >= 2 && c.last && (I == iLead || I == iPluck || (I == iOrg && m.typ != 2));
        if (m.typ == 2 || (N == 1 && q[0] == '?')) { if (N == 1 && q[0] == '?' && b % 4 >= 2 && b % 2 == 0) { const auto& w = V3[(size_t) b * 2]; E (0, 3.5, w[2] + 12, v - .08f); } else if (! (N == 1 && q[0] == '?' && b % 4 == 3)) for (auto& x : M) if (x[0] >= o - 1e-6 && x[0] < o + 4 - 1e-6) { Ev& e = E (x[0] - o, x[1] * .98, (int) x[2], v + .05f); e.leg = 1; } if (I == iOrg) for (int n : Vo (0)) H.push_back ({ o, 4, (double) n, v - .12f }); return; }
        if (m.typ == 3)
        {
            const int st = b % 2 ? uE : ba::mn (1, uE); const int z = b + 1 < bars ? B[(size_t) b * 2 + 2] : B[0]; const int r1 = B[(size_t) b * 2 + 1]; const bool lauf = st >= 1 && r1 != z && N == 16 && c.pat != 0 && c.pat != 4;
            for (int k = 0; k < N; ++k) { const char x = q[k]; if (x == '.' || x == '-' || x == '_') continue; int l = 1; while (k + l < N && q[k + l] == '.') ++l; const double p = 4. * k / N; if (lauf && p >= (st >= 2 ? 3. : 3.5)) break; const double d = 4. * l / N; const int R = p >= 2 ? r1 : B[(size_t) b * 2]; const Chord& h = ch (b, p); int n = R; if (x == 'O') n = R + 12; if (x == '5') n = nearPc (h.quint(), R + 7); if (x == '3') n = nearPc (h.terz(), R + 4); Ev& e = E (p, d * m.lang, n, v + (k % 4 == 0 ? .08f : -.03f)); if (k + l < N && q[k + l] == '_') { e.d = 4. * (l + 1) / N; const int zn = nearPc (h.quint(), n + 5); e.b[e.nb++] = { (float) (d * sek - .05), (float) (zn - n), .09f }; } if (c.pat == 1 && k == 0 && b % 2 == 0) { e.b[e.nb++] = { 0, 0, .01f }; } }
            if (lauf) { const int cnt = st >= 2 ? 2 : 1; auto w = wayTo (r1, z, L (b, 3), cnt, 24); for (int k = 0; k < cnt; ++k) E (4 - .5 * cnt + .5 * k, .5 * m.lang, w[(size_t) k], v); } return;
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
} // namespace ba
