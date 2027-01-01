#include "Natur.h"
namespace ba {
std::shared_ptr<Plan> Planner::build (const Settings& s, const std::vector<Chord>& cells, uint64_t wurf)
{
    auto pl = std::make_shared<Plan>(); S = &s; wurf_ = wurf; P = pl.get(); C = cells; if (C.size() % 2) C.push_back (C.back()); bars = (int) C.size() / 2; pl->cells = C; pl->laenge = bars * 4.0; base = mix (wurf, 991 + (uint64_t) s.lay * 57); sek = 60.0 / ba::mx (30.f, s.bpm); if (! bars) return pl;
    std::vector<Chord> K; for (auto& c : C) if (! c.leer) K.push_back (c); if (K.empty()) return pl; { Chord v = K[0]; for (auto& c : C) if (c.leer) { c = v; c.leer = true; } else v = c; } sc = scaleOf (K); ton = s.tonR >= 0 ? Tonart { s.tonR % 12, s.tonM } : tonartVon (K); riff.clear();
    const auto Call = C; const int ball = bars; const double sall = sek; std::vector<Riff> alle; auto reihe = s.band; std::stable_sort (reihe.begin(), reihe.end(), [] (const Slot& a, const Slot& b) { return (a.inst == iGtr) > (b.inst == iGtr); }); if (fremd) alle = *fremd;
    for (auto& b : reihe)
    {
        vI = clampf (.5f * b.virt + .5f * ba::mx (b.uA, b.uT), 0, 1); hU = b.human; struct Job { double f; int a, z; const Clip* k; double vor; }; std::vector<Job> J { { 1, 0, ball, nullptr, 0 } }; for (auto& k : b.clips) if (k.tempo) J.push_back ({ k.tempo < 0 ? 2. : .5, ba::mx (0, (int) k.a), ba::mn (ball, (int) std::ceil (k.b)), &k, 0 }); /* halbe und doppelte Zeit: die Ankuendigung spielt normal */ for (auto& k : b.clips) if (k.tempo) if (const double v = vorlaufVon (b.clips, k); v > 0 && k.a <= ball) J.push_back ({ 1, (int) std::floor (k.a - v + 1e-6), (int) k.a, &k, v });
        std::vector<Riff> neuR; int nr = -1; for (auto& j : J)
        {
            ++nr; if (j.z <= j.a) continue; double f = j.f; const int ra = j.a, rz = j.z; if (f == 2. && b.inst != iDrums) for (int k = ra; k < rz; ++k) if (! (Call[(size_t) k * 2] == Call[(size_t) k * 2 + 1])) f = 1; // zwei Akkorde im Takt: halbe Zeit wuerde den Wechsel verschlucken
            Slot sl = b; sl.clips.clear(); C.clear(); PT.clear(); WG.clear(); if (! j.k) { C = Call; PT = s.parts; WG = s.wege; for (auto& k : b.clips) if (! k.tempo) sl.clips.push_back (k); if (sl.clips.empty()) continue; }
            VL.clear(); std::vector<std::pair<double, double>> AN; auto kv = [&] (double t0, double t1, int b, float ziel) { const double u = clampf ((float) ((b + .5 - t0) / ba::mx (.5, t1 - t0)), 0, 1); return ba::mx (.16f, ziel * (.52f + .36f * (float) u)); };
            if (! j.k) { const auto echt = sl.clips; for (auto& k : echt) { const double v = vorlaufVon (b.clips, k); if (v <= 0) continue; const int za = (int) std::floor (k.a - v + 1e-6), zb = (int) k.a; if (zb > ball || zb <= za) continue; Clip z = k; z.a = za; z.b = zb; z.vor = 0; if (v <= 1 && std::none_of (z.ed.begin(), z.ed.end(), [] (const Edit& e) { return e.k == kLeer; })) z.ed.clear(); sl.clips.push_back (z); AN.push_back ({ (k.a - v) * 4, k.a * 4 }); VL.push_back ({ zb - 1, (float) ba::mn (4., v * 4) }); if ((size_t) zb < sl.kurve.size()) for (int q = za; q < zb; ++q) sl.kurve[(size_t) q] = kv (k.a - v, k.a, q, sl.kurve[(size_t) zb]); } }
            else { const int nv = (int) std::ceil ((rz - ra) / f); for (int k = 0; k <= nv; ++k) for (int h = 0; h < 2; ++h) { const double rc = ra * 2 + (k * 2 + h) * f; C.push_back (Call[(size_t) ((int) (rc + 1e-6) % (int) Call.size())]); } Part p; p.a = 0; p.b = nv; p.art = aSonst; for (auto& q : s.parts) if (ra >= q.a && ra < q.b) p.art = q.art; PT.push_back (p); for (auto& q : s.parts) if (std::fabs (q.a - rz) < .01) { Part n; n.a = nv; n.b = nv + 4; n.art = q.art; PT.push_back (n); break; } for (auto& q : s.wege) if (q.b > ra + .01 && q.b <= rz + .01) WG.push_back ({ (ba::mx ((double) ra, q.a) - ra) / f, (q.b - ra) / f }); Clip k = *j.k; k.a = 0; k.b = nv; k.tempo = 0; sl.clips.push_back (k); sl.kurve.clear(); for (int q = 0; q < nv; ++q) { const size_t i = (size_t) (ra + q * f); sl.kurve.push_back (i < b.kurve.size() ? b.kurve[i] : .5f); } if (j.vor > 0) { AN.push_back ({ nv * 4 - j.vor * 4, nv * 4. }); VL.push_back ({ nv - 1, (float) ba::mn (4., j.vor * 4) }); const float ziel = (size_t) j.k->a < b.kurve.size() ? b.kurve[(size_t) j.k->a] : .5f; for (int q = 0; q < nv; ++q) sl.kurve[(size_t) q] = kv (nv - j.vor, nv, q, ziel); } }
            bars = (int) C.size() / 2; sek = sall * f; Plan T; P = &T; riff.clear(); if (b.inst != iGtr) for (auto q : alle) { if (q.t < ra * 4 - 1e-6 || q.t >= rz * 4 - 1e-6) continue; q.t = (q.t - ra * 4) / f; q.d /= f; for (auto& x : q.l) x.first = (x.first - ra * 4) / f; riff.push_back (q); } base = mix (mix (wurf, 991 + (uint64_t) s.lay * 57), (uint64_t) nr * 31);
            const auto riff0 = riff; auto los = [&] { fillAb.clear(); wege (sl); spiele (sl); basis (sl, T.ev[b.inst]); umkehren (sl, T.ev[b.inst]); variiere (sl, T.ev[b.inst]); if (sl.inst == iSolo) stimmlage (sl, T.ev[b.inst]); bearbeite (sl, T.ev[b.inst]); }; Plan ohne; if (! VL.empty()) { ohneVL = true; los(); std::swap (ohne, T); T = Plan(); riff = riff0; ohneVL = false; } los(); for (auto& v : AN) kuendige (sl, ohne, T.ev[b.inst], v.first, v.second);
            const double off = ra * 4., gr = rz * 4.; if (b.inst == iGtr) for (auto q : riff) { q.t = q.t * f + off; q.d *= f; for (auto& x : q.l) x.first = x.first * f + off; if (q.t < gr - 1e-6) neuR.push_back (q); }
            for (int i = 0; i < iCount; ++i) for (auto e : T.ev[i]) { e.t = e.t * f + off; e.d *= f; if (i >= iKino && i <= iBeat) e.len *= (float) f; if (j.k) { if (e.t >= gr - 1e-6) continue; if (e.t + e.d > gr) e.d = gr - e.t; } pl->ev[i].push_back (e); } for (auto& d : T.dyn) for (auto x : d.second.p) pl->dyn[d.first].p.push_back ({ x.first * f + off, x.second });
        }
        if (b.inst == iGtr) { std::stable_sort (neuR.begin(), neuR.end(), [] (const Riff& x, const Riff& y) { return x.t < y.t; }); pl->riff = neuR; if (! fremd) alle = neuR; }
    }
    P = pl.get(); C = Call; bars = ball; sek = sall; for (auto& d : pl->dyn) std::stable_sort (d.second.p.begin(), d.second.p.end(), [] (auto& x, auto& y) { return x.first < y.first; });
    for (int i = 0; i < iCount; ++i) if (! istSchlag (i)) for (auto& e : P->ev[i]) { const int ob = i == iGtr ? 100 : 108; while (e.note > ob) e.note = (int16_t) (e.note - 12); while (e.note < 16) e.note = (int16_t) (e.note + 12); }
    if (s.kt[iGtr].empty()) { if (s.gAmp > 0 || s.gtrDblS) gitarrenSound (P->ev[iGtr], s.gAmp, s.gtrDbl != 0, s.gtrDblS != 0); }
    else { /* jedes Stueck mit seinem eigenen Sound */ std::vector<Ev> N; auto rest = P->ev[iGtr]; for (auto& t : s.kt[iGtr]) { std::vector<Ev> A, B; for (auto& e : rest) (e.t >= t.a * 4 - .13 && e.t < t.b * 4 - .13 ? A : B).push_back (e); rest.swap (B); if (t.k) gitarrenSound (A, t.k->gAmp, t.k->gtrDbl != 0, t.k->gtrDblS != 0); N.insert (N.end(), A.begin(), A.end()); } gitarrenSound (rest, s.gAmp, s.gtrDbl != 0, s.gtrDblS != 0); N.insert (N.end(), rest.begin(), rest.end()); P->ev[iGtr].swap (N); }
    for (int i = 0; i < iCount; ++i) std::stable_sort (P->ev[i].begin(), P->ev[i].end(), [] (const Ev& a, const Ev& b) { return a.t < b.t; }); return pl;
}
/** Eine Umkehrung weiter: Akkordtoene ruecken auf den naechsten Akkordton, Durchgangstoene um eine Terz in der Tonleiter */
int Planner::schieb (int n, int bar, double p, int up, int inst, bool power) const
{
    if (! up || istSchlag (inst)) return n; static const int LO[iCount] = { 28, 21, 36, 23, 0, 28, 55, 48, 36, 24, 36, 48, 48, 40, 22, 36, 21, 40, 38, 38, 29, 48, 28, 40, 55, 40, 48, 48, 47, 36, 0, 29, 24, 28, 0, 0, 0, 43 }, HI[iCount] = { 92, 106, 88, 55, 0, 96, 98, 88, 79, 52, 98, 100, 100, 102, 55, 96, 76, 84, 74, 84, 79, 105, 100, 84, 84, 79, 88, 96, 84, 93, 0, 86, 96, 101, 0, 0, 0, 84 };
    if (inst == iBass || inst == iKb || inst == iSBass) { for (int k = 0; k < std::abs (up); ++k) { const int m = n + (up > 0 ? 12 : -12); if (m >= LO[inst] && m <= HI[inst]) n = m; } return n; }
    const Chord& c = ch (bar, p); const auto LL = L (bar, p); const int d = up > 0 ? 1 : -1; for (int k = 0; k < std::abs (up); ++k) { int m = n; auto drin = [&] (int x) { const int q = ((x % 12) + 12) % 12; return power ? q == c.root || q == c.quint() : c.hat (x); }; if (drin (n)) { do m += d; while (! drin (m)); } else if (power) m += 6 * d; else { m = step (n, d, LL); m = step (m, d, LL); } if (m < LO[inst] || m > HI[inst]) break; n = m; } return n;
}
void Planner::umkehren (const Slot& sl, std::vector<Ev>& E)
{
    bool was = false; for (auto& c : sl.clips) was |= c.up != 0; if (! was || istSchlag (sl.inst)) return;
    for (auto& e : E) { const int b = ba::mn (bars - 1, ba::mx (0, (int) std::floor (e.t / 4 + 1e-6))); const Clip* c = clipBei (sl, b); if (! c || ! c->up || basisNr (sl.inst, c->pat) >= 0) continue; const double p = e.t - b * 4.; const bool pw = sl.inst == iGtr && e.art <= 2; int alt = e.note, neu = schieb (alt, b, p, c->up, sl.inst, pw); const int n0 = neu; e.note = (int16_t) neu; int lauf = alt, laufN = n0; for (int k = 0; k < e.nb; ++k) { const int d = (int) std::lround (e.b[k].d); if (std::fabs (e.b[k].d - d) > .01f) continue; lauf += d; const int zn = schieb (lauf, b, p, c->up, sl.inst, pw); e.b[k].d = (float) (zn - laufN); laufN = zn; } }
}
/** Solostimmen bleiben dort, wo diese Stimme wirklich aufgenommen ist: erst den ganzen Block um Oktaven legen, dann einzelne Ausreisser */
void Planner::stimmlage (const Slot& sl, std::vector<Ev>& E)
{
    // je Ton der Umfang seiner Aufnahmen. Kurze Toene (art 4) gibt es nur von der Frau und vom Kinderchor, der Mann leiht sie sich von der Frau
    static const int LO[4] = { 57, 43, 58, 60 }, HI[4] = { 78, 63, 81, 78 }; const int k = ba::mn (2, ba::mx (0, S->klang[iSolo])); auto art = [&] (const Ev& e) { return e.art == 4 && k < 2 ? 3 : k; }; auto in = [&] (const Clip& c, const Ev& e) { return e.t >= c.a * 4 - 1e-6 && e.t < c.b * 4 - 1e-6; };
    for (auto& c : sl.clips) { int best = 0, kost = 1 << 30; for (int o : { 0, -12, 12, -24, 24 }) { int x = std::abs (o) / 12; for (auto& e : E) if (in (c, e)) { const int n = e.note + o, a = art (e); x += 4 * (n < LO[a] ? LO[a] - n : n > HI[a] ? n - HI[a] : 0); } if (x < kost) { kost = x; best = o; } }
        for (auto& e : E) if (in (c, e)) { const int a = art (e); int n = e.note + best; while (n > HI[a]) n -= 12; while (n < LO[a]) n += 12; e.note = (int16_t) n; } }
}
void Planner::spiele (const Slot& b)
{
    switch (b.inst) { case iGtr: gitarreRiff (b); gitarre (b); break; case iPiano: piano (b); break; case iAco: akustik (b); break; case iBass: bass (b); break; case iDrums: drums (b); break; case iEns: ensemble (b); break; case iViolin: case iViola: case iCello: solo (b); break; case iKb: kontra (b); break; case iOrg: orgel (b); break; case iChor: chor (b); break; case iKiese: kiese (b); break; default: if (istSynth (b.inst)) synth (b); else if (b.inst >= iKino && b.inst <= iBeat) extra (b); else if (istNatur (b.inst)) natur (b); }
}
/** Timing und Anschlag schwanken zusammenhaengend, nicht zufaellig je Ton */
void Planner::menschlich (int inst, float ms, float vs, int gr)
{
    auto& E = P->ev[inst]; std::stable_sort (E.begin(), E.end(), [] (const Ev& a, const Ev& b) { return a.t < b.t; }); const float h = hU; for (int g = 0; g < gr; ++g) { Rng r (mix (base, (uint64_t) (inst * 17 + g))); float dr = 0, vd = 0; double lt = -9; float jt = 0; for (auto& e : E) { if (gr > 1 && e.line != g) continue; if (e.t > lt + .01) { dr = .86f * dr + r.n (ms * .55f * h); vd = .8f * vd + r.n (vs * .6f * h); jt = r.n (ms * .30f * h); lt = e.t; } e.dt += (dr + jt) * .001f; e.vel = clampf (e.vel + vd + r.n (vs * .35f * h), .03f, 1.f); } }
}
// ------------------------------------------------------------------ E-Gitarre
void Planner::gitarreRiff (const Slot& sl)
{
    std::vector<int> R; for (auto& c : C) R.push_back (36 + (c.root - 0 + 120) % 12); R.push_back (R[0]);
    jeTakt (sl, [&] (const Ctx& c)
    {
        if (c.pat > 4 && (c.pat < 11 || c.pat > 17)) return; const int b = c.bar; const double o = b * 4.0; Rng r (mix (c.seed, (uint64_t) (b % 4) + (uint64_t) (b / 8) * 77)); const int r0 = R[(size_t) b * 2], r1 = R[(size_t) b * 2 + 1], z = R[ba::mn (R.size() - 1, (size_t) b * 2 + 2)]; auto root = [&] (double p) { return p >= 2 ? r1 : r0; };
        auto A = [&] (double p16, double l, int k, int n = -1, float ac = 0, bool up = false) { riff.push_back ({ o + p16 / 4, l / 4, k, n < 0 ? root (p16 / 4) : n, ac, up, {} }); };
        auto lauf = [&] (double p16, std::vector<double> l) { auto w = wayTo (r1, z, L (b, 3), (int) l.size(), 36); Riff q { o + p16 / 4, 0, 3, w[0], 0, false, {} }; double t = 0; for (size_t i = 0; i < l.size(); ++i) { q.l.push_back ({ o + (p16 + t) / 4, w[i] }); t += l[i]; } q.d = t / 4; riff.push_back (q); }; const bool wechsel = r1 != z || b % 2 || imWeg (b); const int U = uE; const float vt = vI;
        auto ende = [&] (int basis) { if (U == 0 || ! wechsel) { for (int p = basis; p < 16; ++p) A (p, 1, 0, -1, p % 4 == 0 ? .5f : 0, p % 2); return; } if (U == 1) { for (int p = basis; p < 14; ++p) A (p, 1, 0, -1, 0, p % 2); lauf (14, { 2 }); } else if (vt > .6f || U == 3) lauf (12, { 1, 1, 1, 1 }); else lauf (12, { 2, 2 }); if (U >= 2) for (int p = basis; p < 12; ++p) A (p, 1, 0, -1, 0, p % 2); };
        if (c.pat >= 11) { gitarreNeu (sl, c, r0, r1, z); return; }
        if (c.pat == 0) { const int v = (int) r.i (3); static const char* M[3] = { "m m M . m m O . m m O .", "m m M . m m M . O . . m", "M . m m M . m O . m m m" }; const char* q = M[(b + v) % 3]; for (int p = 0; p < 12; ++p) { const char k = q[p * 2]; if (k == 'm') A (p, 1, 0, -1, p == 0 ? 1.f : 0, p % 2); if (k == 'M') A (p, 2, 0, -1, .3f); if (k == 'O') A (p, 2, 2, -1); } ende (12); }
        if (c.pat == 1) { A (0, 2, 1, -1, 1); for (int p = 2; p < 6; ++p) A (p, 1, 0, -1, 0, p % 2); A (6, 2, 1); for (int p = 8; p < 12; ++p) A (p, 1, 0, -1, p == 8 ? .5f : 0, p % 2); ende (12); }
        if (c.pat == 2) { A (0, 1, 0, -1, 1); A (1, 2, 0); A (3, 3, 1); A (6, 1, 0); A (7, 1, 0, -1, 0, true); if (vt > .5f && b % 2) { const auto LL = L (b); std::vector<double> l { 1, 1, 1, 1 }; Riff q { o + 2, 1, 3, r1, 0, false, {} }; int n = r1; for (int i = 0; i < 4; ++i) { q.l.push_back ({ o + 2 + i * .25, n }); n = step (n, i < 2 ? 1 : -1, LL); } riff.push_back (q); } else A (8, 4, 1, -1, .5f); ende (12); }
        if (c.pat == 3) { static const char* M[4] = { "M.....m.M.....mm", "M..m..M.........", "M.....m.M..M..M.", "D.......M.m.M..." }; const char* q = M[b % 4]; for (int p = 0; p < 16; ++p) { int l = 1; while (p + l < 16 && q[p + l] == '.') ++l; if (q[p] == 'M' || q[p] == 'm') A (p, ba::mn (l, 6), 0, -1, q[p] == 'M' ? 1.f : .2f); if (q[p] == 'D') A (p, 7, 4, -1, .6f); } }
        if (c.pat == 4) { A (0, 6, 1, -1, 1); A (6, 2, 0); if (halb (b)) A (8, 4, 1, -1, .6f); else { A (8, 4, 1); } if (U >= 2 && wechsel) lauf (12, vt > .6f ? std::vector<double> { 1, 1, 1, 1 } : std::vector<double> { 2, 2 }); else A (12, 4, 1); }
    });
    std::stable_sort (riff.begin(), riff.end(), [] (const Riff& a, const Riff& b) { return a.t < b.t; }); variiereRiff (sl);
}
void Planner::gitarre (const Slot& sl)
{
    const auto G = gripLine (C, 0); auto V = leadVoices (C, 3, 50, 71, 60, 14); const int gits = S->gtrDbl ? 2 : 1;
    for (int g = 0; g < gits; ++g)
    {
        Rng r (mix (base, 500 + (uint64_t) g)); const size_t i0 = P->ev[iGtr].size();
        for (auto& q : riff)
        {
            auto pl = [&] (double t, double d, int n, int st, float v, int art, float sp = 0) -> Ev& { Ev& e = add (iGtr, t, d, n, v); e.line = (uint8_t) g; e.str = (uint8_t) st; e.art = (uint8_t) art; e.sp = sp; e.rel = .022f; return e; };
            if (q.k == 0) { Ev& e = pl (q.t, q.d, q.n, 0, .82f + .10f * q.ac - (q.up ? .08f : 0), 1); e.up = q.up; e.rel = .012f; }
            else if (q.k == 1 || q.k == 2 || q.k == 4) { const int iv[3][3] = { { 0, 7, 12 }, { 0, 12, 0 }, { 0, 6, 13 } }; const int* w = iv[q.k == 1 ? 0 : q.k == 2 ? 1 : 2]; const int n0 = q.k == 2 ? q.n + 12 : q.n; for (int k = 0; k < (q.k == 2 ? 2 : 3); ++k) pl (q.t, q.d, n0 + w[k], k, .86f + .08f * q.ac, 0, .005f * (float) k); }
            else // Lauf: gebunden, was die Hand binden kann
            {
                size_t i = 0; while (i < q.l.size()) { size_t j = i + 1; int mn = q.l[i].second, mx = mn; const double du = (i + 1 < q.l.size() ? q.l[i + 1].first : q.t + q.d) - q.l[i].first; while (j < q.l.size() && j - i < 4) { const int D = std::abs (q.l[j].second - q.l[j - 1].second); mn = ba::mn (mn, q.l[j].second); mx = ba::mx (mx, q.l[j].second); if (D == 0 || D > (du * sek > .22 ? 4 : 3) || mx - mn > 5) break; ++j; } const double e0 = j < q.l.size() ? q.l[j].first : q.t + q.d; Ev& e = pl (q.l[i].first, e0 - q.l[i].first, q.l[i].second, 1, .9f, 2); for (size_t k = i + 1; k < j; ++k) e.b[e.nb++] = { (float) ((q.l[k].first - q.l[i].first) * sek), (float) (q.l[k].second - q.l[k - 1].second), .006f }; i = j; }
            }
        }
        // Crunch und Clean: Akkorde Saite fuer Saite
        jeTakt (sl, [&] (const Ctx& c)
        {
            if (c.pat < 5 || c.pat > 8) return; const int b = c.bar; const double o = b * 4.0; const float v = .45f + .4f * c.lv; Rng q (mix (c.seed, (uint64_t) b * 3 + 1)); if (c.pat >= 7 && g) return;
            auto zup = [&] (double p, double l, int n, float vel, int st, int art) -> Ev& { Ev& e = add (iGtr, o + p, l, n, vel); e.line = (uint8_t) g; e.str = (uint8_t) st; e.art = (uint8_t) art; e.rel = .06f; return e; };
            auto akk = [&] (double p, double l, float vel, bool up) { const auto& w = V[(size_t) b * 2 + (p >= 2)]; for (int k = 0; k < 3; ++k) { Ev& e = zup (p, l, w[(size_t) k], vel, 2 + k, 3); e.sp = .007f * (float) (up ? 2 - k : k); e.rel = .03f; e.up = up; } }; const int bn = 40 + (ch (b).bass - 4 + 12) % 12, bn2 = 40 + (ch (b, 2).bass - 4 + 12) % 12, z = 40 + (ch (b + 1 < bars ? b + 1 : 0).bass - 4 + 12) % 12;
            if (c.pat == 5) { zup (0, .5, bn, v + .15f, 0, 3); akk (.5, 1, v, false); zup (1.5, .5, bn, v - .15f, 0, 4); akk (2, .5, v, true); akk (2.5, .5, v + .05f, false); if (uE > 1 || b % 2) { auto w = wayTo (bn2, z, L (b, 3), 2, 40); Ev& e = zup (3, 1, w[0], v + .1f, 0, 3); if (std::abs (w[1] - w[0]) <= 3) e.b[e.nb++] = { (float) (.5 * sek), (float) (w[1] - w[0]), .006f }; } else { akk (3, .5, v - .05f, true); zup (3.5, .5, z > bn2 ? z - 1 : z + 1, v, 0, 3); } }
            if (c.pat == 6) { akk (0, 1.5, v + .1f, false); zup (0, 1.5, bn, v + .1f, 0, 3); akk (1.5, 1, v - .05f, true); akk (2.5, .5, v, false); akk (3, 1, v + .03f, false); zup (2.5, 1.5, bn2, v, 0, 3); }
            if (c.pat >= 7) { const auto& gr = G[(size_t) b * 2]; std::vector<int> N; for (int s = 0; s < 6; ++s) if (gr[(size_t) s] >= 0) N.push_back (s); static const int F[3][8] = { { 0, 2, 3, 4, 5, 4, 3, 2 }, { 0, 3, 2, 4, 3, 5, 4, 3 }, { 0, 2, 4, 3, 5, 3, 4, 2 } }; const int* f = F[q.i (3)]; for (int k = 0; k < 8; ++k) { const auto& g2 = G[(size_t) b * 2 + (k >= 4)]; int s = f[k] == 0 ? N[0] : f[k]; if (g2[(size_t) s] < 0) s = 3; if (c.pat == 8 && k % 4 == 3) continue; zup (k * .5, (k == 0 ? 4 : 1.6), kOpen[s] + g2[(size_t) s] + (c.pat == 8 && s > 2 ? 12 : 0), v - .12f + (k == 0 ? .12f : 0) + q.n (.03f), s, 5); } }
        });
        saitenNeu (sl, g, G, V);
        for (size_t i = i0; i < P->ev[iGtr].size(); ++i) { auto& e = P->ev[iGtr][i]; if (e.art == 5) e.pan = -.25f; else e.pan = gits == 2 ? (g ? .92f : -.92f) : 0; }
    }
    // Lead
    std::vector<std::array<double, 3>> M; bool lead = false; jeTakt (sl, [&] (const Ctx& c) { lead |= c.pat == 9 || c.pat == 10; });
    if (lead) { melodie (sl, 64, 86, 76, M, mix (base, 9100)); jeTakt (sl, [&] (const Ctx& c) { if (c.pat != 9 && c.pat != 10) return; const double o = c.bar * 4.0; Rng r (mix (c.seed, (uint64_t) c.bar));
        if (c.pat == 9 || c.bar % 2 == 0) { for (auto& m : M) if (m[0] >= o - 1e-6 && m[0] < o + 4 - 1e-6) { Ev& e = add (iGtr, m[0], m[1], (int) m[2], .85f); e.art = 6; e.rel = .05f; e.line = 2; const int below = step ((int) m[2], -1, L (c.bar)); if (m[1] >= 1.5 && (int) m[2] - below <= 2 && r.p (.6f)) { e.note = (int16_t) below; e.b[e.nb++] = { .09f, (float) ((int) m[2] - below), .11f }; } e.leg = 1; } }
        else { auto LL = L (c.bar); int a = nearPc (ch (c.bar).terz(), 70), z = nearPc (ch (c.bar + 1 < bars ? c.bar + 1 : 0).root, 81); auto w = wayTo (a, z, LL, 16, 62); for (int k = 0; k < 16; k += 2) { Ev& e = add (iGtr, o + k * .25, .5, w[(size_t) k], .8f + .1f * (k % 4 == 0)); e.art = 6; e.line = 2; e.b[e.nb++] = { (float) (.25 * sek), (float) (w[(size_t) k + 1] - w[(size_t) k]), .006f }; } } }); }
    leadNeu (sl); menschlich (iGtr, 5.f, .035f, 4);
}
// ------------------------------------------------------------------ Melodie: Zieltoene auf der Eins, Schritte dazwischen, Seufzer-Vorhalte
std::vector<std::pair<double, int>> Planner::melodie (const Slot&, int lo, int hi, int mitte, std::vector<std::array<double, 3>>& out, uint64_t seed)
{
    std::vector<int> Z; int pv = mitte; Rng r (seed);
    for (int b = 0; b <= bars; ++b) { const Chord& c = ch (b < bars ? b : 0); const double bog = 4.0 * std::sin (kPi * (double) (b % 8) / 8.0) + ((b / 8) % 2 ? 2 : 0); float best = 1e9f; int bn = pv; for (int n = lo; n <= hi; ++n) { if (! c.hat (n)) continue; const int d = std::abs (n - pv); float k = (float) d * .5f + (d == 0 ? 1.3f : 0) + (d > 5 ? 3.f : 0) + .22f * std::abs ((float) (n - mitte - bog)) + ((n % 12) == c.terz() ? -.6f : 0) + r.u (0, .8f); if (k < best) { best = k; bn = n; } } Z.push_back (bn); pv = bn; }
    static const std::vector<std::vector<double>> RH[3] = { { { 3, 1 }, { 1.5, .5, 1, 1 }, { 2, 1, 1 }, { 3, .5, .5 } }, { { 2, 1, 1 }, { 3, 1 }, { 1.5, .5, 2 }, { 4 } }, { { 1.5, 1.5, 1 }, { 3, 1 }, { 2, .5, .5, 1 }, { 2, 2 } } }; const auto& Q = RH[r.i (3)];
    for (int b = 0; b < bars; ++b) { const auto& q = Q[(size_t) (b % 4)]; auto w = q.size() > 1 ? wayTo (Z[(size_t) b], Z[(size_t) b + 1], L (b, 3), (int) q.size() - 1, lo - 3) : std::vector<int>(); double t = b * 4.0; for (size_t k = 0; k < q.size(); ++k) { int n = k ? w[k - 1] : Z[(size_t) b]; const Chord& c = ch (b, t - b * 4.0); if (q[k] >= 1.5 && ! c.hat (n)) n = nearPc (c.hat (n + 1) ? (n + 1) % 12 : c.hat (n - 1) ? (n + 11) % 12 : c.terz(), n);
        if (k == 0 && q[0] >= 2 && r.p (.45f)) { const int vh = step (n, 1, L (b)); if (vh - n <= 2) { out.push_back ({ t, .5 * (q[0] >= 3 ? 2 : 1), (double) vh }); out.push_back ({ t + .5 * (q[0] >= 3 ? 2 : 1), q[0] - .5 * (q[0] >= 3 ? 2 : 1), (double) n }); t += q[0]; continue; } } out.push_back ({ t, q[k], (double) n }); t += q[k]; } } return {};
}
// ------------------------------------------------------------------ Piano
void Planner::piano (const Slot& sl)
{
    auto V = leadVoices (C, 3, 55, 78, 65, 12); auto VT = leadVoices (C, 3, 60, 82, 71, 12); auto B = bassLine (C, 31, 45, 37); std::vector<std::array<double, 3>> M; melodie (sl, 67, 88, 77, M, mix (base, 4200));
    jeTakt (sl, [&] (const Ctx& c)
    {
        if (c.pat >= 8) return; const int b = c.bar; const double o = b * 4.0; Rng r (mix (c.seed, (uint64_t) (b * 13))); const float v = .30f + .42f * c.lv; const int ci = b * 2; const auto& w = V[(size_t) ci]; const auto& w2 = V[(size_t) ci + 1]; const auto& nx = V[ba::mn (V.size() - 1, (size_t) ci + 2)]; auto W = [&] (double p) -> const Voicing& { return p >= 2 ? w2 : w; };
        auto t = [&] (double p, double d, int n, float vel) -> Ev& { Ev& e = add (iPiano, o + p, d, n, vel); e.rel = n < 50 ? .22f : .13f; return e; }; const double pe = halb (b) ? 2 : 4; auto end = [&] (double p) { return p < 2 && pe == 2 ? 2 - p : 4 - p; }; // Pedal bis zum Akkordwechsel
        auto bs = [&] (float vel) { t (0, end (0), B[(size_t) ci], vel); if (pe == 2) t (2, 2, B[(size_t) ci + 1], vel); }; auto grif = [&] (double p, double d, const Voicing& x, float vel) { for (size_t k = 0; k < x.size(); ++k) { Ev& e = t (p, d, x[k], vel + (k + 1 == x.size() ? .07f : -.03f)); e.sp = .004f * (float) k; } };
        auto weg = [&] (double p, double st, float vel) { const auto& a = W (p); int n = a.back(); auto q = wayTo (n, nx.back(), L (b, 3), (int) std::round ((4 - p) / st), 55); for (size_t k = 0; k < q.size(); ++k) t (p + (double) k * st, st * 1.1, q[k], vel - .03f + .02f * (float) k); };
        switch (c.pat)
        {
            case 0: { bs (v); static const int F[4][8] = { { -1, 0, 1, 2, 1, 0, 1, 2 }, { -1, 0, 2, 1, 2, 1, 0, 1 }, { -1, 1, 0, 2, 1, 2, 0, 1 }, { -1, 0, 1, 2, 3, 2, 1, 0 } }; const int* f = F[(b + r.i (2)) % 4]; const int stop = uE >= 2 && (b % 2 || imWeg (b)) ? 6 : 8; for (int k = 1; k < stop; ++k) { const auto& x = W (k * .5); const int n = f[k] == 3 ? x[0] + 12 : x[(size_t) ba::mx (0, f[k])]; t (k * .5, end (k * .5), n, v - .08f + (n > 70 ? .06f : 0) + (k == 4 ? .04f : 0)); } if (stop == 6) weg (3, .5, v); break; }
            case 1: bs (v); grif (0, end (0), w, v - .02f); if (pe == 2) grif (2, 2, w2, v - .03f); else if (b % 2) { auto x = w; const int u = step (x.back(), 1, L (b)); t (2, 1, u, v - .02f); t (3, 1, x.back(), v - .06f); } break;
            case 2: { bs (v); for (int k = 0; k < 8; ++k) { const auto& x = W (k * .5); t (k * .5, end (k * .5), k % 2 ? x[0] : x[(size_t) (1 + (k / 2 + b) % 2)], v - .06f + (k % 4 == 0 ? .06f : 0)); } break; }
            case 3: bs (v + .05f); for (int k = 0; k < 8; ++k) if (! (uE >= 2 && b % 2 && k > 5)) grif (k * .5, .42, W (k * .5), v - .04f + (k % 2 ? -.07f : .05f)); if (uE >= 2 && b % 2) weg (3, .5, v + .02f); break;
            case 4: { bs (v + .04f); static const double Q[3][4] = { { 0, 1.5, 2.5, 3 }, { .5, 1.5, 2, 3.5 }, { 0, .75, 1.5, 2.5 } }; const double* q = Q[(b + r.i (2)) % 3]; for (int k = 0; k < 4; ++k) grif (q[k], k < 3 ? q[k + 1] - q[k] : 4 - q[k], W (q[k]), v + (k == 0 ? .05f : 0)); break; }
            case 5: { const auto& x = VT[(size_t) ci]; for (int k = 0; k < 8; ++k) { const auto& y = k >= 4 ? VT[(size_t) ci + 1] : x; grif (k * .5, .45, y, v + .10f + (k % 2 ? -.08f : .04f)); t (k * .5, .45, B[(size_t) ci + (k >= 4)] + (k % 2 ? 12 : 0), v + .05f); } break; }
            case 6: bs (v); grif (0, end (0), w, v - .13f); if (pe == 2) grif (2, 2, w2, v - .13f); for (auto& m : M) if (m[0] >= o - 1e-6 && m[0] < o + 4 - 1e-6) t (m[0] - o, m[1] * 1.05, (int) m[2], v + .12f); break;
            default: { static const int F[2][8] = { { 2, 1, 2, 0, 2, 1, 3, 1 }, { 2, 0, 1, 2, 3, 2, 1, 0 } }; const int* f = F[b % 2]; for (int k = 0; k < 8; ++k) { const auto& x = VT[(size_t) ci + (k >= 4)]; t (k * .5, 1.2, f[k] == 3 ? x[0] + 24 : x[(size_t) f[k]] + 12, v + (k % 4 == 0 ? .05f : -.05f)); } }
        }
    });
    pianoNeu (sl); { std::vector<std::pair<int, float>> RF ((size_t) bars, { 0, 0.f }); jeTakt (sl, [&] (const Ctx& c) { RF[(size_t) c.bar] = { c.ref ? 1 : 0, c.lv }; }); auto& E = P->ev[iPiano]; const size_t n = E.size(); for (size_t i = 0; i < n; ++i) { const Ev e = E[i]; const int b = ba::mn (bars - 1, (int) (e.t / 4 + 1e-6)); if (! RF[(size_t) b].first || RF[(size_t) b].second < .68f) continue; const double p = e.t - b * 4.; if (e.note < 48 && e.note >= 36 && std::fmod (p, 2.) < .01) { bool da = false; for (size_t k = 0; k < n; ++k) da |= std::fabs (E[k].t - e.t) < .01 && E[k].note == e.note - 12; if (! da) { Ev u = e; u.note = (int16_t) (e.note - 12); u.vel *= .9f; E.push_back (u); } } } }
    menschlich (iPiano, 4.f, .03f);
}
// ------------------------------------------------------------------ Akustikgitarre
void Planner::akustik (const Slot& sl)
{
    const int takes = S->dbl ? 2 : 1; std::vector<std::array<double, 3>> M; melodie (sl, 64, 83, 74, M, mix (base, 6100));
    for (int g = 0; g < takes; ++g)
    {
        auto G = gripLine (C, g && S->dbl == 2 ? 1 : 0);
        jeTakt (sl, [&] (const Ctx& c)
        {
            const int b = c.bar; const double o = b * 4.0; Rng r (mix (c.seed, (uint64_t) (b * 31 + g * 7))), rp (mix (c.seed, (uint64_t) (b * 5))); const float v = .34f + .46f * c.lv; const Grip& ga = G[(size_t) b * 2]; const Grip& gb = G[(size_t) b * 2 + 1]; const Grip& gn = G[ba::mn (G.size() - 1, (size_t) b * 2 + 2)]; auto gr = [&] (double p) -> const Grip& { return p >= 2 ? gb : ga; };
            auto s1 = [&] (double p, double l, int s, int n, float vel) -> Ev& { Ev& e = add (iAco, o + p, l, n, vel); e.line = (uint8_t) g; e.str = (uint8_t) s; e.rel = .06f; e.pan = takes == 2 ? (g ? .88f : -.88f) : 0; return e; }; auto rest = [&] (double p) { return (p < 2 && halb (b) ? 2 : 4) - p; };
            // Schlag ueber die Saiten: Abschlag von tief nach hoch, Aufschlag nur oben und schneller
            auto schlag = [&] (double p, char k, float vel)
            {
                const Grip& x = gr (p); int lo = 0; while (lo < 5 && x[(size_t) lo] < 0) ++lo; const bool up = k == 'u' || k == 'U'; const bool dead = k == 'x'; const float sp = (up ? .0052f : .0078f) * r.u (.75f, 1.3f) * (1.25f - .45f * vel); int cnt = 0; int from = up ? 5 : lo, to = up ? (k == 'U' ? 1 : 2 + (r.p (.4f) ? 1 : 0)) : 5; if (k == 'b') to = ba::mn (5, lo + 1); if (k == 'd' && r.p (.35f)) from = ba::mn (3, lo + 1);
                for (int s = from; up ? s >= ba::mx (to, lo) : s <= to; up ? --s : ++s) { const float edge = up ? -.05f * (float) cnt : (s < 2 ? .02f : 0) - .015f * (float) ba::mx (0, cnt - 3); Ev& e = s1 (p, rest (p), s, kOpen[s] + ba::mx (0, (int) x[(size_t) s]), vel + edge + r.n (.025f)); e.sp = sp * (float) cnt * (1.f - .05f * (float) cnt); e.up = up; if (dead) { e.d = .06; e.art = 1; e.rel = .02f; } ++cnt; }
            };
            const bool voll = c.last || (uE > 0 && b % 2); const MAco* neu = c.pat >= 9 ? &kAco[(size_t) ba::mn ((int) kAco.size() - 1, c.pat - 9)] : nullptr;
            if (neu && neu->art == 'P')
            {
                const char* q = takt (neu->q, b); const int N = (int) std::strlen (q); const bool fill = uE >= 2 && voll; for (int k = 0; k < N; ++k) { const char x = q[k]; if (x < '0' || x > '8') continue; const double p = 4. * k / N; if (fill && p >= 3) break; const Grip& gx = gr (p); int l2 = 0; while (l2 < 3 && gx[(size_t) l2] < 0) ++l2; auto z1 = [&] (int s, float dv) { if (s == 0) s = l2; else if (s == 1) s = ba::mn (3, l2 + 1); if (s < l2) s = l2; const int n = kOpen[s] + ba::mx (0, (int) gx[(size_t) s]); Ev& e = s1 (p, rest (p), s, n, v - .10f + dv + (k == 0 ? .10f : k % 4 == 0 ? .03f : 0) + (s == 5 ? .04f : 0)); if (N == 16 && k % 8 == 6 && r.p (.18f)) { const int h = step (n, 1, L (b, p)); if (h - n <= 2) e.b[e.nb++] = { (float) (.125 * sek), (float) (h - n), .007f }; } }; if (x == '7') { z1 (3, 0); z1 (4, -.03f); } else if (x == '8') { z1 (4, 0); z1 (5, -.03f); } else if (x != '6') z1 (x - '0', 0); }
                if (fill) { const int a = kOpen[4] + ba::mx (0, (int) gb[4]), z = kOpen[4] + ba::mx (0, (int) gn[4]); auto w = wayTo (a + (a == z ? 3 : 0), z, L (b, 3), 2, 59); Ev& e = s1 (3, 1, 4, w[0], v); e.b[e.nb++] = { (float) (.5 * sek), (float) (w[1] - w[0]), .008f }; }
            }
            else if (c.pat < 4 || neu)
            {
                static const char* SP[4][4] = { { "D...d.u...u.d.u.", "D...d.u..uu.d.u.", "D...d.u...u.d.u.", "D...d.u.d.u.d.uu" }, { "D.....d.u.u.D.u.", "D.....d.u.u.D.uu", "D.....d...u.D.u.", "D.....d.u.u.D.du" }, { "D.duxudu.udux.du", "D.duxudu.uduxudu", "D.du.udu.udux.du", "D.duxudu.uduxudU" }, { "D.......D.....d.", "D.......D...d.u.", "D.......D.....du", "D.......D...d.uu" } };
                const char* q = neu ? takt (neu->q, b) : SP[c.pat][b % 4]; const int N = (int) std::strlen (q); const bool kurzG = neu && std::strchr (q, '-'); const int stop = N == 16 && ! kurzG && uE >= 1 && voll ? (uE >= 2 ? 12 : 14) : 16;
                for (int k = 0; k < ba::mn (N, stop); ++k) { if (q[k] == '.' || q[k] == '-') continue; const size_t i0 = P->ev[iAco].size(); float a = k == 0 ? .10f : k == 8 ? .05f : k == 4 || k == 12 ? .07f : k % 4 == 2 ? -.06f : -.13f; if (rp.p (.06f) && k % 2) continue; schlag (k * 4. / N, ! neu && k % 2 && c.pat != 2 ? 'u' : q[k], v + a); if (kurzG) for (size_t i = i0; i < P->ev[iAco].size(); ++i) { P->ev[iAco][i].d = .22; P->ev[iAco][i].rel = .035f; } }
                if (N == 16 && stop < 16) // Ueberleitung: Basslauf auf den tiefen Saiten in den naechsten Akkord, die Akkorde klingen weiter
                {
                    int la = 0; while (la < 3 && gb[(size_t) la] < 0) ++la; int ln = 0; while (ln < 3 && gn[(size_t) ln] < 0) ++ln; const int a = kOpen[la] + ba::mx (0, gb[(size_t) la]), z = kOpen[ln] + ba::mx (0, gn[(size_t) ln]); auto w = wayTo (a, z, L (b, 3), stop == 12 ? 2 : 1, 40); for (size_t k = 0; k < w.size(); ++k) { int s = w[k] < 45 ? 0 : w[k] < 50 ? 1 : 2; Ev& e = s1 (stop * .25 + (double) k * .5, .5, s, w[k], v + .08f); if (uE == 3 && k == 0 && w.size() > 1 && std::abs (w[1] - w[0]) <= 2) { e.d = 1; e.b[e.nb++] = { (float) (.5 * sek), (float) (w[1] - w[0]), .007f }; break; } } if (stop == 12) schlag (3.5, 'u', v - .14f);
                }
            }
            else if (c.pat < 7)
            {
                static const int F[3][3][8] = { { { 0, 3, 4, 5, 4, 3, 4, 3 }, { 0, 3, 4, 3, 5, 3, 4, 3 }, { 0, 3, 5, 4, 3, 4, 5, 4 } }, { { 0, 4, 2, 5, 1, 4, 2, 3 }, { 0, 5, 2, 4, 1, 5, 2, 4 }, { 0, 4, 2, 3, 1, 5, 2, 4 } }, { { 0, 2, 3, 4, 5, 4, 3, 2 }, { 0, 2, 3, 4, 5, 3, 4, 5 }, { 0, 3, 2, 4, 3, 5, 4, 3 } } };
                const int* f = F[c.pat - 4][(b + rp.i (2)) % 3]; int lo = 0; while (lo < 3 && ga[(size_t) lo] < 0) ++lo; const bool fill = uE >= 2 && voll;
                for (int k = 0; k < (fill ? 6 : 8); ++k) { const double p = k * .5; const Grip& x = gr (p); int s = f[k]; int l2 = 0; while (l2 < 3 && x[(size_t) l2] < 0) ++l2; if (s == 0) s = l2; else if (s == 1) s = ba::mn (3, l2 + 1); if (s < l2) s = l2; int n = kOpen[s] + ba::mx (0, (int) x[(size_t) s]); Ev& e = s1 (p, rest (p), s, n, v - .10f + (k == 0 ? .10f : k == 4 ? .04f : s == 5 ? .05f : 0)); if (k == 2 && b % 2 && r.p (.5f)) { const int h = step (n, 1, L (b, p)); if (h - n <= 2) { e.b[e.nb++] = { (float) (.25 * sek), (float) (h - n), .007f }; } } }
                if (! halb (b) && c.pat == 4) s1 (2, 2, ba::mn (3, lo + 1), kOpen[ba::mn (3, lo + 1)] + ba::mx (0, (int) ga[(size_t) ba::mn (3, lo + 1)]), v - .12f);
                if (fill) { const int a = kOpen[4] + ba::mx (0, (int) gb[4]), z = kOpen[4] + ba::mx (0, (int) gn[4]); auto w = wayTo (a + (a == z ? 3 : 0), z, L (b, 3), 2, 59); Ev& e = s1 (3, 1, 4, w[0], v); e.b[e.nb++] = { (float) (.5 * sek), (float) (w[1] - w[0]), .008f }; }
            }
            else
            {
                if (c.pat == 7 || b % 2 == 0) { int lo = 0; while (lo < 3 && ga[(size_t) lo] < 0) ++lo; for (double p : { 0., 2. }) { const Grip& x = gr (p); int l2 = 0; while (l2 < 3 && x[(size_t) l2] < 0) ++l2; s1 (p, 2, l2, kOpen[l2] + ba::mx (0, (int) x[(size_t) l2]), v - .04f); s1 (p + 1, 1, 2, kOpen[2] + ba::mx (0, (int) x[2]), v - .16f); s1 (p + 1.5, .5, 3, kOpen[3] + ba::mx (0, (int) x[3]), v - .18f); } }
                if (c.pat == 7) for (auto& m : M) if (m[0] >= o - 1e-6 && m[0] < o + 4 - 1e-6) { const int n = (int) m[2]; Ev& e = s1 (m[0] - o, m[1], n >= 64 ? 5 : 4, n, v + .10f); if (m[1] >= 2) { e.gest = 1; } }
                if (c.pat == 8 && b % 2) { auto LL = L (b); int a = nearPc (ch (b).quint(), 71), z = nearPc (ch (b + 1 < bars ? b + 1 : 0).terz(), 76); auto w = wayTo (a, z, LL, 8, 60); schlag (0, 'D', v); for (int k = 2; k < 8; k += 2) { Ev& e = s1 (k * .5, 1, w[(size_t) k] >= 64 ? 5 : 4, w[(size_t) k], v + .06f); const int d = w[(size_t) k + 1] - w[(size_t) k]; if (std::abs (d) <= 2) e.b[e.nb++] = { (float) (.5 * sek), (float) d, .007f }; } }
            }
        });
    }
    menschlich (iAco, 4.5f, .03f, takes);
}
// ------------------------------------------------------------------ Bass
void Planner::bass (const Slot& sl)
{
    static const int BL[9][3] = { { 28, 46, 34 }, { 28, 46, 34 }, { 28, 39, 32 }, { 28, 39, 31 }, { 28, 40, 33 }, { 28, 39, 30 }, { 28, 39, 30 }, { 23, 35, 28 }, { 23, 35, 28 } };
    std::map<int, std::vector<int>> RR; jeTakt (sl, [&] (const Ctx& c)
    {
        const MBass* neu = c.pat >= 9 ? &kBass[(size_t) ba::mn ((int) kBass.size() - 1, c.pat - 9)] : nullptr; const int pt = neu ? (neu->tief ? 7 : 5) : c.pat, b = c.bar; if (! RR.count (pt)) { auto CC = C; CC.push_back (C[0]); RR[pt] = bassLine (CC, BL[pt][0], BL[pt][1], BL[pt][2]); } const auto& R = RR[pt]; const double o = b * 4.0; Rng r (mix (c.seed, (uint64_t) b * 11 + 3)); const float v = .30f + .50f * c.lv; const int lo = BL[pt][0], r0 = R[(size_t) b * 2], r1 = R[(size_t) b * 2 + 1], z = R[ba::mn (R.size() - 1, (size_t) b * 2 + 2)]; struct N { double p, l; int n; float v; int art; std::vector<std::array<double, 3>> h; }; std::vector<N> T;
        auto root = [&] (double p) { return p >= 2 ? r1 : r0; }; auto A = [&] (double p, double l, int n, float vv, int art = 0) { T.push_back ({ p, l, n, vv, art, {} }); }; auto f5 = [&] (int x, double p) { int q = nearPc (ch (b, p).quint(), x + 7, lo); if (q <= x) q += 12; return q > 45 ? q - 12 : q; }; auto okt = [&] (int x) { return x + 12 <= 47 ? x + 12 : x; }; const int k4_ = b % 4;
        auto frei = [&] (double p) { std::vector<N> O; for (auto& e : T) { if (e.p >= p - 1e-6) continue; if (e.p + e.l > p) e.l = p - e.p; O.push_back (e); } T = O; };
        auto ueber = [&] (int st) // 0 nichts | 1 ein Leitton | 2 halber Takt Achtel | 3 Lauf mit Hammer-ons und Oktave
        {
            const auto LL = L (b, 3); if (st == 0) return; if (r1 == z && st < 2) return;
            if (st == 1) { frei (3.5); int w = z + (r.p (.35f) && z + 1 != r1 ? 1 : -1); if (w < lo - 1) w = z + 1; A (3.5, .5, w, v + .02f); return; }
            if (st == 2) { frei (2); const int f = f5 (r1, 2); auto w = wayTo (f != z ? f : r1, z, LL, 3, lo); A (2, .5, f, v + .05f); for (int j = 0; j < 3; ++j) A (2.5 + j * .5, .5, w[(size_t) j], v - .02f + .04f * (float) j); return; }
            frei (2); const int u = okt (r1); auto w = wayTo (f5 (r1, 2), z, LL, 5, lo); A (2, .25, r1, v + .04f); const int un = step (u, -1, LL); A (2.25, .5, un, v + .10f); if (u - un <= 3) T.back().h.push_back ({ .25, (double) (u - un), .009 }); auto paar = [&] (double p, int a, int q, float vv) { A (p, .5, a, vv); if (a != q && std::abs (a - q) <= 3) T.back().h.push_back ({ .25, (double) (q - a), .009 }); }; paar (2.75, w[0], w[1], v); A (3.25, .25, w[2], v - .03f); paar (3.5, w[3], w[4], v + .05f);
        };
        const int U = uE; const int st = b % 2 || imWeg (b) ? U : ba::mn (1, U);
        if (neu) { const char* q = takt (neu->q, b); auto q4 = [&] (int x, double p) { const int y = nearPc (ch (b, p).quint(), x - 5); return y >= lo ? y : f5 (x, p); }; for (int k = 0; k < 16; ++k) { const char x = q[k]; if (x == '.' || x == '-') continue; int l = 1; while (k + l < 16 && q[k + l] == '.') ++l; const double p = k * .25; const int R0 = root (p); const float a = v + (k == 0 ? .10f : k % 4 == 0 ? .04f : -.04f); if (x == 'x') A (p, .2, R0, .42f, 1); else A (p, l * .25, x == 'O' ? okt (R0) : x == '5' ? f5 (R0, p) : x == '4' ? q4 (R0, p) : x == '3' ? nearPc (ch (b, p).terz(), R0 + 4) : R0, x == 'r' ? a - .06f : a); } ueber (neu->tief ? ba::mn (1, st) : st); }
        else switch (pt)
        {
            case 0: A (0, halb (b) ? 2 : 3.5, r0, v); if (halb (b)) A (2, 1.5, r1, v - .04f); if (k4_ == 3 && U >= 2) ueber (2); else ueber (ba::mn (1, U)); break;
            case 1: { const int f = f5 (r0, 0), u = okt (r0), t10 = nearPc (ch (b).terz(), r0 + 15); if (k4_ == 0 || halb (b)) { A (0, 2, r0, v); A (2, 1.5, r1, v - .05f); A (3.5, .5, f5 (r1, 2) <= 43 ? f5 (r1, 2) : r1, v - .12f); ueber (ba::mn (1, U)); } else if (k4_ == 1) { A (0, 1.5, r0, v); A (1.5, .5, f, v - .1f); A (2, 2, u, v - .05f); if (std::abs (t10 - u) <= 5 && t10 > u) T.back().h.push_back ({ 1., (double) (t10 - u), .14 }); } else if (k4_ == 2) { A (0, 3, r0, v + .02f); A (3, 1, f, v - .1f); ueber (ba::mn (1, U)); } else { A (0, 1.5, r0, v); A (1.5, .5, f, v - .08f); A (2, 1, u, v); ueber (U >= 2 ? U : 1); } break; }
            case 2: { const int f = f5 (r0, 0), u = okt (r0); if (k4_ == 0) { A (0, 1.5, r0, v + .1f); A (1.5, 1, r0, v); A (2.5, .5, f, v - .03f); A (3, .5, r1, v + .04f); A (3.5, .5, r1, v); } if (k4_ == 1) { A (0, .75, r0, v + .1f); A (.75, .2, r0, .4f, 1); A (1, .5, r0, v); A (1.5, 1, u, v + .03f); A (2.5, .5, r1, v + .02f); A (3, 1, r1, v + .04f); } if (k4_ == 2) { A (0, 1.5, r0, v + .1f); A (1.5, .5, r0, v - .02f); A (2, .5, r1, v + .05f); A (2.5, .5, f, v); A (3, 1, r1, v + .03f); } if (k4_ == 3) { A (0, .75, r0, v + .1f); A (.75, .25, r0, v - .06f); A (1, .5, r0, v + .02f); A (1.5, .5, f, v); A (2, .2, r1, .4f, 1); A (2.25, .25, r1, v); A (2.5, .5, u, v + .05f); A (3, .5, r1, v); A (3.5, .5, f, v + .02f); } if (halb (b)) for (auto& e : T) if (e.p >= 2 && e.art == 0) e.n = e.n == u ? okt (r1) : e.n == f ? f5 (r1, 2) : r1; ueber (st); break; }
            case 3: for (int k = 0; k < 8; ++k) A (k * .5, .5, k % 2 ? okt (root (k * .5)) : root (k * .5), v + (k % 2 ? .0f : .06f)); ueber (st); break;
            case 4: { const int f = f5 (r0, 0), u = okt (r0); if (b % 2 == 0) { A (0, 1.45, r0, v + .1f); A (1.5, .25, r0, v); A (1.75, .2, r0, .4f, 1); A (2, .5, r1, v); A (2.5, .25, okt (r1), v + .03f); A (2.75, .25, f5 (r1, 2), v - .05f); A (3, .5, r1, v + .05f); A (3.5, .5, f5 (r1, 2), v - .04f); } else { A (0, .75, r0, v + .1f); A (.75, .25, r0, v - .05f); A (1, .2, r0, .42f, 1); A (1.25, .25, u, v); A (1.5, .5, f, v); A (2, .2, r1, .4f, 1); A (2.25, .25, r1, v); A (2.5, .5, okt (r1), v + .05f); A (3, .75, r1, v + .02f); A (3.75, .2, r1, .38f, 1); } ueber (st); break; }
            case 5: case 6:
            {
                const int q = b % 8; auto d5 = [&] (int x, double p) { const int y = nearPc (ch (b, p).quint(), x - 5); return y >= lo ? y : f5 (x, p); }; auto ak = [&] (double p) { return p == 0 ? .11f : (p == 2.5 && q % 2) ? .07f : std::fmod (p, 1.) == 0 ? .03f : -.05f; }; const float bog = .05f * (float) std::sin (kPi * k4_ / 3); struct Q { double p, l; int w; }; // w: 0 Grundton 1 Oktave 2 Quinte oben 3 Quinte unten 4 Ghost
                static const std::vector<Q> A5[8] = { { { 0, .5, 0 }, { .5, .5, 0 }, { 1, .5, 0 }, { 1.5, .5, 0 }, { 2, .5, 0 }, { 2.5, .5, 0 }, { 3, .5, 0 }, { 3.5, .5, 0 } }, { { 0, .5, 0 }, { .5, .5, 0 }, { 1, .5, 0 }, { 1.5, 1, 0 }, { 2.5, .5, 0 }, { 3, .5, 3 }, { 3.5, .5, 0 } }, { { 0, 1, 0 }, { 1, .5, 0 }, { 1.5, .5, 0 }, { 2, .5, 0 }, { 2.5, .5, 2 }, { 3, .5, 0 }, { 3.5, .5, 0 } }, { { 0, .5, 0 }, { .5, .5, 0 }, { 1, .25, 0 }, { 1.25, .2, 4 }, { 1.5, .5, 0 }, { 2, .5, 1 }, { 2.5, .5, 2 }, { 3, .5, 0 }, { 3.5, .5, 3 } }, { { 0, .5, 0 }, { .5, .5, 0 }, { 1, .5, 0 }, { 1.5, .5, 0 }, { 2, .5, 0 }, { 2.5, .5, 0 }, { 3, 1, 0 } }, { { 0, 1.5, 0 }, { 1.5, .5, 0 }, { 2, .5, 0 }, { 2.5, .5, 1 }, { 3, .5, 0 }, { 3.5, .5, 0 } }, { { 0, .5, 0 }, { .5, .5, 0 }, { 1, .5, 0 }, { 1.5, .5, 3 }, { 2, .5, 0 }, { 2.5, .5, 0 }, { 3, .5, 0 }, { 3.5, .5, 2 } }, { { 0, .5, 0 }, { .5, .25, 0 }, { .75, .25, 0 }, { 1, .5, 0 }, { 1.5, .5, 0 }, { 2, 1, 1 }, { 3, .5, 2 }, { 3.5, .5, 0 } } };
                static const std::vector<Q> A6[4] = { { { 0, 1.5, 0 }, { 1.5, .5, 0 }, { 2, 1.5, 0 }, { 3.5, .5, 2 } }, { { 0, 1, 0 }, { 1, .2, 4 }, { 1.5, 1, 0 }, { 2.5, .5, 1 }, { 3, 1, 0 } }, { { 0, 1.5, 0 }, { 1.5, .5, 3 }, { 2, 1, 0 }, { 3, .5, 0 }, { 3.5, .5, 0 } }, { { 0, .5, 0 }, { .5, 1, 0 }, { 1.5, .5, 2 }, { 2, .5, 1 }, { 2.5, .5, 2 }, { 3, 1, 0 } } };
                for (auto& e : (pt == 5 ? A5[q] : A6[k4_])) { const int x = root (e.p); if (e.w == 4) A (e.p, e.l, x, .5f, 1); else A (e.p, e.l, e.w == 0 ? x : e.w == 1 ? okt (x) : e.w == 2 ? f5 (x, e.p) : d5 (x, e.p), v + ak (e.p) + bog); } ueber (st); break;
            }
            case 7:
            {
                bool any = false; for (auto& q : riff) { if (q.t < o - 1e-6 || q.t >= o + 4 - 1e-6) continue; any = true; const double p = q.t - o; auto tief = [] (int n) { return n - 12 >= 22 ? n - 12 : n; }; const float bg = .05f * (float) std::sin (2 * kPi * p / 8);
                    if (q.k == 3) { size_t i = 0; while (i < q.l.size()) { const double e0 = i + 1 < q.l.size() ? q.l[i + 1].first : q.t + q.d, e1 = i + 2 < q.l.size() ? q.l[i + 2].first : q.t + q.d; const int d = i + 1 < q.l.size() ? q.l[i + 1].second - q.l[i].second : 0; if (d && std::abs (d) <= 2) { A (q.l[i].first - o, e1 - q.l[i].first, tief (q.l[i].second), v + .12f); T.back().h.push_back ({ e0 - q.l[i].first, (double) d, .009 }); i += 2; } else { A (q.l[i].first - o, e0 - q.l[i].first, tief (q.l[i].second), v + .1f); ++i; } } }
                    else A (p, q.d, tief (q.k == 2 ? root (p) + 12 : q.n), v + .10f + .06f * q.ac - (q.up ? .07f : 0) + bg); }
                if (! any) { for (int k = 0; k < 8; ++k) A (k * .5, .5, root (k * .5), v + .08f + (k % 2 ? -.05f : 0)); ueber (st); } break;
            }
            default: for (int k = 0; k < 16; ++k) A (k * .25, .25, root (k * .25), v + .04f + (k % 4 == 0 ? .08f : k % 2 ? -.07f : 0)); ueber (st);
        }
        std::sort (T.begin(), T.end(), [] (const N& a, const N& q) { return a.p < q.p; });
        for (size_t i = 0; i < T.size(); ++i) { auto& e = T[i]; const double nx = i + 1 < T.size() ? T[i + 1].p : 4; if (e.art == 0 && nx - e.p - e.l < .16 / sek && ! (neu && neu->tief)) e.l = nx - e.p; Ev& x = add (iBass, o + e.p, e.l, e.n, e.v); x.art = (uint8_t) e.art; x.str = 0; x.rel = e.v > .6f ? .045f : .07f; x.up = (int) std::llround (e.p * (pt >= 7 ? 4 : 2)) % 2; for (auto& h : e.h) if (x.nb < 4) x.b[x.nb++] = { (float) (h[0] * sek - (h[2] > .05 ? h[2] : 0)), (float) h[1], (float) h[2] }; if (e.l * sek > 1.0 && ! S->bassArt) x.gest = 1; }
    });
    menschlich (iBass, 3.6f, .035f);
}
// ------------------------------------------------------------------ Drums. Teile: 0 Kick 1 Snare 2 Stick 3 Hat zu 4 Hat halb 5 Hat offen 6 Fuss 7-9 Toms 10 Crash 11 Crash2 12 Ride 13 Glocke 14 China
void Planner::drums (const Slot& sl)
{
    jeTakt (sl, [&] (const Ctx& c)
    {
        if (c.pat >= 15) { drumsNeu (c); return; } const int b = c.bar; const double o = b * 4.0; Rng r (mix (c.seed, (uint64_t) b * 19 + 5)), ph (mix (c.seed, (uint64_t) (b / 4) * 3 + 1)); const float v = .42f + .46f * c.lv; auto H = [&] (double p, int pc, float vel) -> Ev& { Ev& e = add (iDrums, o + p, .5, pc, vel); e.str = (uint8_t) (pc == 3 || pc == 4 || pc == 5 || pc == 6 ? 1 : 0); return e; };
        const float ub = (size_t) b < UB.size() ? UB[(size_t) b] : -1.f; const bool fill = (c.last || b % 8 == 7) && uE > 0 && ub != 0, klein = b % 4 == 3 && ! fill, crash = c.first || (b % 8 == 0 && c.ref); const bool el = S->kit == 2; double stop = 4; // ab hier spielt der Fill
        const int hat = c.lv > .72f ? 4 : 3; const int pt = c.pat; if (fill && pt < 9 && pt != 1 && pt != 0) stop = c.lv > .6f ? 2 : 3; if (fill && c.vorRef && pt > 1 && pt < 9 && c.lv > .4f) stop = 2; if (stop < 4 && pt != 0) stop = uE == 1 ? 3 : uE == 3 && c.last ? (c.vorRef && c.lv > .5f ? 1 : 2) : stop; if (fill && pt == 0) stop = 3.5; if (ub > 0 && uE > 0) stop = 4 - (double) ub;
        auto raster = [&] (const char* q, int pc, float vel, float ak = .10f) { const int n = (int) std::strlen (q); for (int k = 0; k < n; ++k) { const double p = 4. * k / n; if (p >= stop || q[k] == '.') continue; const char x = q[k]; H (p, pc, x == 'X' ? vel + ak : x == 'g' ? .16f + r.u (0, .07f) : vel); } };
        auto hats = [&] (int pc, int n, float vel) { for (int k = 0; k < n; ++k) { const double p = 4. * k / n; if (p >= stop) break; if (crash && k == 0) continue; const bool bt = n == 16 ? k % 4 == 0 : k % 2 == 0; H (p, pc, vel + (bt ? .07f : -.07f) + (n == 16 && k % 4 == 2 ? .03f : 0)); } };
        if (crash && pt != 0 && pt < 9) H (0, c.ref ? 10 : 11, v + .06f);
        switch (pt)
        {
            case 0: raster ("X.......x.x.....", 0, v - .10f); raster ("....X.......X...", 2, v - .05f); hats (3, 8, v - .24f); if (crash && b) H (0, 12, v - .15f); break;
            case 1: raster (klein ? "X.....x.....x..." : "X.........x.....", 0, v); raster ("........X......g", 1, v + .02f); hats (c.lv > .6f ? 12 : 3, 8, v - .16f); break;
            case 2: { static const char* K[4] = { "X.....x.X.......", "X.....xxx.......", "X..x..x.X.......", "X.....x.X..x...." }; raster (K[(b + ph.i (4)) % 4], 0, v); raster (b % 2 ? "....X..g.g..X..g" : "....X..g....X...", 1, v + .03f); if (el || c.lv < .55f) hats (3, 8, v - .14f); else hats (hat, 8, v - .12f); if (klein) H (3.5, 5, v - .1f); break; }
            case 3: raster ("X...X...X...X...", 0, v + .02f); raster ("....X.......X...", 1, v); hats (3, 16, v - .20f); for (double p : { .5, 1.5, 2.5, 3.5 }) if (p < stop && c.lv > .5f) H (p, 5, v - .12f); break;
            case 4: { static const char* K[4] = { "X.....x.X.x.....", "X.x.....X.x.....", "X.....x.X.x...x.", "X.x...x.X......." }; raster (K[(b + ph.i (4)) % 4], 0, v + .04f); raster (b % 2 ? "....X..g....X.g." : "....X.......X...", 1, v + .06f); hats (c.ref ? 12 : c.lv > .62f ? 5 : 4, 8, c.ref ? v - .06f : v - .10f); if (klein) H (3.5, 5, v); break; }
            case 5: raster ("X...X..xX...X...", 0, v + .02f); raster ("..X...X...X...X.", 1, v + .02f); hats (c.ref ? 12 : 4, 8, v - .08f); break;
            case 6: raster (b % 2 ? "xxxxxxxxxxxxxxxx" : "xxxx.xxxxxxx.xxx", 0, v - .02f, .05f); raster ("....X.......X...", 1, v + .10f); hats (c.ref ? 10 : 12, 4, v - .06f); break;
            case 7: raster ("X.....x.X.....xx", 0, v + .06f); raster ("........X.......", 1, v + .10f); for (int k = 0; k < 4; ++k) if (! (crash && ! k)) H (k, 14, v - .06f + (k % 2 ? -.08f : 0)); break;
            case 8:
            {
                bool any = false; for (auto& q : riff) if (q.t >= o - 1e-6 && q.t < o + stop - 1e-6 && q.k != 3) { any = true; H (q.t - o, 0, v + .06f * q.ac); } if (! any) raster ("X.....x.X.x.....", 0, v); const bool bd = S->band.size() && any && c.ref; raster (bd ? "........X......." : "....X.......X...", 1, v + .10f); hats (c.ref ? 14 : 4, 4, v - .04f); break;
            }
            case 9: raster ("X...X...X...X...", 0, .95f); raster ("..X...X...X...X.", 5, v - .05f); raster ("xxxxxxxxxxxxxxxx", 3, v - .30f, .1f); raster (b % 2 ? "....X.......X..x" : "....X.......X...", 2, v - .05f); raster (b % 4 == 1 ? "...x..x...x..x.." : "......x....x....", 13, v - .22f); if (b % 8 == 7) raster ("............xxxx", 1, v - .12f); break;
            case 10: raster ("X...X...X...X...", 0, .92f); raster ("..X...X...X...X.", 5, v - .02f); raster ("....X.......X...", 1, v); raster (b % 2 ? "x..x..x...x.x..." : "..x..x..x..x..x.", 7 + b % 2 * 6, v - .24f); raster (".x.x.x.x.x.x.x.x", 3, v - .28f); break;
            case 11: { static const char* K[4] = { "X.....x...X.....", "X..x......X..x..", "X.....x.x.X.....", "X..x..x...X....." }; raster (K[(b + ph.i (3)) % 4], 0, v + .06f); raster ("........X.......", 1, v + .05f); for (int k = 0; k < 16; ++k) { const double p = k * .25; if (k % 2 == 0) H (p, 3, v - .12f + (k % 4 ? -.05f : 0)); if ((b % 2 && k == 14) || (b % 4 == 3 && (k == 6 || k == 12))) for (int j = 1; j < 4; ++j) H (p + j * .125 / (k == 14 ? 1. : 1.5), 3, v - .22f + .04f * (float) j); } if (b % 4 == 3) H (3.5, 5, v - .15f); break; }
            case 12: { static const char* K[3] = { "X......x..X.....", "X.....x...X..x..", "X......x.xX....." }; raster (K[(b + ph.i (3)) % 3], 0, v - .02f); raster ("....X.......X...", 1, v - .05f); raster (b % 2 ? "x.x.x.xxx.x.x.x." : "x.x.x.x.x.x.x.x.", 3, v - .24f); if (r.p (.4f)) H (r.p (.5f) ? 1.75 : 3.75, 1, .2f); break; }
            case 13: raster (b % 2 ? "X.........X..X.." : "X.........X.....", 0, v + .06f); raster (b % 2 ? "....X..g.g..X..g" : "....X..g.g..X...", 1, v + .05f); raster ("X.x.X.x.X.x.X.xx", 3, v - .18f); if (b % 4 == 3) H (2.5, 5, v - .15f); break;
            default: raster (b % 2 ? "X..............." : "X.........x.....", 0, v - .15f); if (b % 2) raster ("........X.......", 1, v - .25f); raster (b % 2 ? "...x......x....." : "......x.......x.", 13, v - .32f); raster ("..x...x...x...x.", 3, v - .34f); if (b % 4 == 0) H (0, 10, v - .3f);
        }
        if (ub > 0 && uE > 0) { auto& E = P->ev[iDrums]; E.erase (std::remove_if (E.begin(), E.end(), [&] (const Ev& e) { return e.t >= o + stop - 1e-6 && e.t < o + 4 - 1e-6; }), E.end()); fuell (c, stop, v); return; }
        if (stop < 4 && pt < 9) // Fills: aus der Dynamik der Phrase, jedes Mal anders
        {
            if (stop >= 3.4) { fillAb[b] = 3.5; H (3.5, 2, v - .1f); H (3.75, 0, v - .1f); return; } fuell (c, stop, v);
        }
    });
    // Swing fuer Lo-Fi und Trap-Hats bleibt gerade; Snare liegt minimal hinten
    menschlich (iDrums, S->kit == 2 ? 1.2f : 3.2f, S->kit == 2 ? .02f : .035f); for (auto& e : P->ev[iDrums]) if (e.note == 1 && S->kit != 2) e.dt += .004f * hU; else if (e.note == 0) /* Ton fuer gestimmte Kicks. Hardstyle folgt den Akkorden */ e.tone = 1.f + (float) (S->ekit == 13 ? ch (ba::mn (bars - 1, ba::mx (0, (int) (e.t / 4 + 1e-6))), std::fmod (e.t, 4.)).root : ton.root);
}
// ------------------------------------------------------------------ Streicher
/** Lebendiger Bogen: jeder Akkord schwillt anders, jede Stimme zu ihrer Zeit, die Phrase hat ein Ziel */
void bogen (Dyn& D, const std::vector<std::array<double, 3>>& N, uint64_t seed, float lv0, const std::function<float (double)>& lvl, float tiefe, double versatz)
{
    Rng r (seed); (void) lv0; D.p.clear(); for (size_t i = 0; i < N.size(); ++i)
    {
        const double t = N[i][0], d = N[i][1]; const double tk = t / 4.; const float ph = .10f * (float) std::sin (kPi * std::fmod (tk, 8.) / 8.) + .05f * (float) std::sin (kPi * std::fmod (tk, 4.) / 4.); const float g = lvl (t) + ph; const float a = tiefe * r.u (.7f, 1.35f); const bool wachs = std::fmod (tk, 4.) >= 3 || r.p (.22f); const double pk = r.u (.45f, .70f);
        if (d >= 1.8) { D.p.push_back ({ t + versatz, g - a * .55f }); D.p.push_back ({ t + d * .22 + versatz, g - a * .1f }); if (wachs) D.p.push_back ({ t + d * .96, g + a * 1.0f }); else { D.p.push_back ({ t + d * pk + versatz, g + a * .75f }); D.p.push_back ({ t + d * .95, g - a * .35f }); } }
        else { D.p.push_back ({ t, g - a * .12f }); D.p.push_back ({ t + d * .55, g + a * .28f }); }
    }
    std::stable_sort (D.p.begin(), D.p.end(), [] (auto& a, auto& b) { return a.first < b.first; });
}
void Planner::ensemble (const Slot& sl)
{
    auto V = leadVoices (C, 4, 52, 81, 66, 21); auto B = bassLine (C, 28, 43, 35); std::vector<float> lvb ((size_t) bars, 0.f); std::vector<int> pb ((size_t) bars, -1); std::vector<char> rfb ((size_t) bars, 0); uint64_t sd = 1; jeTakt (sl, [&] (const Ctx& c) { lvb[(size_t) c.bar] = c.lv; pb[(size_t) c.bar] = c.pat; rfb[(size_t) c.bar] = c.vorRef; sd = c.seed; });
    std::vector<int> arb ((size_t) bars, aSonst); jeTakt (sl, [&] (const Ctx& c) { arb[(size_t) c.bar] = c.art; });
    auto eTyp0 = [] (int p) { return p < 0 ? -1 : p < 8 ? (p <= 2 || p == 7 ? p : -1) : kEns[(size_t) ba::mn ((int) kEns.size() - 1, p - 8)].pad; }; auto schw = [&] (int p) { return p < 8 ? 0.f : kEns[(size_t) ba::mn ((int) kEns.size() - 1, p - 8)].schwell; };
    // Regie: die grossen Muster halten in der Strophe Luft, sammeln im Pre-Chorus und oeffnen erst im Refrain ganz. 0 ruhig, 1 unterwegs, 2 voll
    auto stufe = [&] (int b) { const float l = lvb[(size_t) b]; const int a = arb[(size_t) b]; if (a == aRefrain || a == aSolo) return l > .5f ? 2 : 1; if (a == aPre) return l < .45f ? 0 : 1; return l < .46f ? 0 : l < .74f ? 1 : 2; }; auto gross = [&] (int b) { const int p = pb[(size_t) b]; return p == 7 || p >= 19; }; auto eTyp = [&] (int b) { const int p = pb[(size_t) b], t = eTyp0 (p); if (t != 7) return t; const int st = stufe (b); return st == 2 ? 7 : st == 1 ? 1 : 0; };
    auto lvl = [&] (double t) { const int b = ba::mn (bars - 1, ba::mx (0, (int) (t / 4))); float l = lvb[(size_t) b]; if (const float s0 = schw (pb[(size_t) b])) l = clampf (l + s0 * (.34f * (float) (std::fmod (t / 4., 4.) / 4.) - .20f), .05f, 1.f); const int n = ba::mn (bars - 1, b + 1); const float ln = lvb[(size_t) n]; if (ln > l + .08f) l += (ln - l) * .8f * smooth ((float) ((t - b * 4.) / 4. - .25)); return .18f + .66f * l; };
    // vier Stimmen: liegende Toene bleiben, Durchgaenge und Vorhalte wandern durch die Stimmen
    for (int j = 0; j < 4; ++j)
    {
        std::vector<std::array<double, 3>> N; Rng r (mix (sd, 40 + (uint64_t) j)); auto pad = [&] (int p) { return eTyp (p) >= 0; };
        for (int b = 0; b < bars; ++b)
        {
            if (pb[(size_t) b] < 0 || ! pad (b)) continue; ueAt (b); const int p = eTyp (b); const int n0 = V[(size_t) b * 2][(size_t) j], n1 = V[(size_t) b * 2 + 1][(size_t) j], nz = b + 1 < bars ? V[(size_t) b * 2 + 2][(size_t) j] : V[0][(size_t) j]; const double o = b * 4.; const float bew = p == 1 ? .85f : p == 7 ? .5f : p == 2 ? 0 : .30f; auto LL = L (b, 3); const bool dran = (b + j) % 4 == (int) (sd % 4) || r.p (bew * .5f);
            const int vor = ! N.empty() ? (int) N.back()[2] : -1; const int vh = step (n0, 1, L (b)); const bool halt = dran && p != 2 && vor == vh && vh - n0 <= 2 && r.p (bew + .15f);
            if (halb (b)) { N.push_back ({ o, 2, (double) n0 }); N.push_back ({ o + 2, 2, (double) n1 }); continue; }
            if (halt) { N.push_back ({ o, 1, (double) vh }); N.push_back ({ o + 1, 3, (double) n0 }); }
            else if (dran && r.p (bew) && std::abs (nz - n0) >= 3 && std::abs (nz - n0) <= 5) { auto w = wayTo (n0, nz, LL, 1, 40); N.push_back ({ o, 3, (double) n0 }); N.push_back ({ o + 3, 1, (double) w[0] }); }
            else if (dran && r.p (bew * .7f)) { const int nb = step (n0, r.p (.6f) ? 1 : -1, LL); if (std::abs (nb - n0) <= 2) { N.push_back ({ o, 2, (double) n0 }); N.push_back ({ o + 2, 1, (double) nb }); N.push_back ({ o + 3, 1, (double) n0 }); } else N.push_back ({ o, 4, (double) n0 }); }
            else N.push_back ({ o, 4, (double) n0 });
        }
        // gleiche Toene ueber den Taktstrich: mal verbinden, mal neuer Bogen
        std::vector<std::array<double, 3>> Q; for (auto& n : N) { if (! Q.empty() && Q.back()[2] == n[2] && std::fabs (Q.back()[0] + Q.back()[1] - n[0]) < 1e-6 && Q.back()[1] < 7.9 && r.p (.55f)) Q.back()[1] += n[1]; else Q.push_back (n); }
        for (int u = 0; u < 2; ++u) { const int ln = j * 2 + u; bogen (P->dyn[iEns * 100 + ln], Q, mix (sd, 60 + (uint64_t) ln), 0, lvl, .15f + (pb[0] == 2 ? .1f : 0), (j - 1.5) * .05 + u * .03); Rng q (mix (sd, 80 + (uint64_t) ln)); const float seat = q.n (.008f) + (u ? .009f : -.006f); for (size_t i = 0; i < Q.size(); ++i) { auto& n = Q[i]; const bool leg = i && std::fabs (Q[i - 1][0] + Q[i - 1][1] - n[0]) < 1e-6; Ev& e = add (iEns, n[0], n[1], (int) n[2], .7f); e.kind = kBow; e.line = (uint8_t) ln; e.leg = leg; e.art = (uint8_t) (eTyp (ba::mn (bars - 1, (int) (n[0] / 4))) == 2 ? 1 : 0); e.str = (uint8_t) j; e.tone = (u ? 3.5f : -3.5f); e.dt = seat * hU + (leg ? q.n (.010f * hU) : q.n (.014f * hU)); e.gest = (uint8_t) (leg && n[1] >= 2 && std::abs (Q[i - 1][2] - n[2]) >= 2 && std::abs (Q[i - 1][2] - n[2]) <= 5 && q.p (.22f) ? 2 : leg && Q[i - 1][2] == n[2] ? 3 : 0); e.rel = .35f; } }
    }
    // Bass der Gruppe
    { std::vector<std::array<double, 3>> N; for (int b = 0; b < bars; ++b) { if (pb[(size_t) b] < 0 || eTyp (b) < 0 || lvb[(size_t) b] < .38f) continue; if (halb (b)) { N.push_back ({ b * 4., 2, (double) B[(size_t) b * 2] }); N.push_back ({ b * 4. + 2, 2, (double) B[(size_t) b * 2 + 1] }); } else N.push_back ({ b * 4., 4, (double) B[(size_t) b * 2] }); } bogen (P->dyn[iEns * 100 + 8], N, mix (sd, 71), 0, lvl, .12f, -.04); for (size_t i = 0; i < N.size(); ++i) { Ev& e = add (iEns, N[i][0], N[i][1], (int) N[i][2], .7f); e.kind = kBow; e.line = 8; e.str = 4; e.leg = i && std::fabs (N[i - 1][0] + N[i - 1][1] - N[i][0]) < 1e-6; e.gest = e.leg && N[i - 1][2] == N[i][2] ? 3 : 0; e.rel = .3f; } }
    // Melodie in der Hymne, Anlauf in den naechsten Teil: ein Viertel, ein halber oder ein ganzer Takt, jedes Mal anders gebaut
    { std::vector<std::array<double, 3>> M, N; melodie (sl, 71, 88, 79, M, mix (sd, 5)); for (auto& m : M) { const int b = (int) (m[0] / 4); if (eTyp (b) == 7) N.push_back (m); }
      for (int b = 0; b + 1 < bars; ++b)
      {
          if (pb[(size_t) b] < 0 || pb[(size_t) b + 1] < 0) continue; const bool teil = arb[(size_t) b + 1] != arb[(size_t) b] || rfb[(size_t) b] || imWeg (b), hoch = lvb[(size_t) b + 1] > lvb[(size_t) b] + .05f || rfb[(size_t) b] || imWeg (b); if (! teil || ! hoch || ueAt (b) < 1) continue;
          int z = V[(size_t) b * 2 + 2][3]; for (auto& m : N) if (std::fabs (m[0] - (b * 4. + 4)) < .01) z = (int) m[2]; const double st = sek < .62 ? .25 : 1. / 6; int n = uE == 1 ? (int) std::lround (1 / st) : uE == 2 ? (int) std::lround (2 / st) : (int) std::lround (4 / st); Rng q (mix (sd, 700 + (uint64_t) b)); const auto w = anlauf (z, n, q.i (4), L (b, 3), 50); const double ab = b * 4. + 4 - n * st; std::vector<std::array<double, 3>> O; for (auto& m : N) { if (m[0] >= b * 4. + 4 - 1e-6 || m[0] + m[1] <= ab + 1e-6) O.push_back (m); else if (m[0] < ab - .2) O.push_back ({ m[0], ab - m[0], m[2] }); } N = O; for (int k = 0; k < n; ++k) N.push_back ({ ab + k * st, st, (double) w[(size_t) k] }); if (eTyp (b + 1) != 7) N.push_back ({ b * 4. + 4, 2, (double) z });
      }
      std::stable_sort (N.begin(), N.end(), [] (auto& a, auto& b) { return a[0] < b[0]; }); for (int u = 0; u < 2; ++u) { const int ln = 9 + u; bogen (P->dyn[iEns * 100 + ln], N, mix (sd, 90 + (uint64_t) u), 0, [&] (double t) { return ba::mn (.95f, lvl (t) + .12f); }, .13f, u * .03); Rng q (mix (sd, 95 + (uint64_t) u)); for (size_t i = 0; i < N.size(); ++i) { Ev& e = add (iEns, N[i][0], N[i][1], (int) N[i][2], .8f); e.kind = kBow; e.line = (uint8_t) ln; e.str = 3; e.leg = i && std::fabs (N[i - 1][0] + N[i - 1][1] - N[i][0]) < 1e-6; e.gest = e.leg && N[i - 1][2] == N[i][2] ? 3 : 0; e.tone = u ? 3.f : -3.f; e.dt = q.n (.009f * hU); e.rel = .3f; } }
      std::vector<std::array<double, 3>> T; for (auto& n : N) { const int b = ba::mn (bars - 1, (int) (n[0] / 4 + 1e-6)); if (stufe (b) == 2 && (gross (b) || arb[(size_t) b] == aRefrain) && lvb[(size_t) b] > .6f) T.push_back ({ n[0], n[1], n[2] - 12 }); } bogen (P->dyn[iEns * 100 + 11], T, mix (sd, 97), 0, [&] (double t) { return ba::mn (.95f, lvl (t) + .06f); }, .12f, .02); Rng q (mix (sd, 98)); for (size_t i = 0; i < T.size(); ++i) { Ev& e = add (iEns, T[i][0], T[i][1], (int) T[i][2], .75f); e.kind = kBow; e.line = 11; e.str = 1; e.leg = i && std::fabs (T[i - 1][0] + T[i - 1][1] - T[i][0]) < 1e-6; e.gest = e.leg && T[i - 1][2] == T[i][2] ? 3 : 0; e.dt = q.n (.010f * hU); e.rel = .32f; }
      std::vector<std::array<double, 3>> H; for (int b = 0; b < bars; ++b) if (pb[(size_t) b] >= 0 && arb[(size_t) b] == aRefrain && lvb[(size_t) b] > .66f && eTyp (b) >= 0 && eTyp (b) != 7) { for (int h = 0; h < 2; ++h) { const int n = V[(size_t) b * 2 + (size_t) h][3] + 12; if (n > 93) continue; if (h && H.size() && H.back()[2] == n && H.back()[0] >= b * 4. - .01) H.back()[1] = 4; else H.push_back ({ b * 4. + h * 2, 2, (double) n }); } } bogen (P->dyn[iEns * 100 + 12], H, mix (sd, 99), 0, [&] (double t) { return lvl (t) - .14f; }, .12f, 0); for (size_t i = 0; i < H.size(); ++i) { Ev& e = add (iEns, H[i][0], H[i][1], (int) H[i][2], .6f); e.kind = kBow; e.line = 12; e.str = 3; e.leg = i && std::fabs (H[i - 1][0] + H[i - 1][1] - H[i][0]) < 1e-6; e.gest = e.leg && H[i - 1][2] == H[i][2] ? 3 : 0; e.rel = .4f; } }
    // kurze Toene
    for (int b = 0; b < bars; ++b)
    {
        ueAt (b); if (pb[(size_t) b] >= 8) { const auto& m = kEns[(size_t) ba::mn ((int) kEns.size() - 1, pb[(size_t) b] - 8)]; const char* q = takt (m.q, b); const int sf = gross (b) ? stufe (b) : 1; if (m.pad == 7 && sf < 2) { static const char* RU[4] = { "X...x...X...x...", "X...x...X.x.x...", "X...x...X...x...", "X...x.x.X.x.x.x." }; static const char* UN[4] = { "X.x.X.x.X.x.X.x.", "X.x.X.x.X.x.X.xx", "X.x.X.xxX.x.X.x.", "X.x.X.xxX.xxXxXx" }; if (sf == 0) q = RU[b % 4]; else if (std::strlen (q) == 16 && q[1] != '.') q = UN[b % 4]; } const int N = (int) std::strlen (q); const float v = .30f + .50f * lvb[(size_t) b] + schw (pb[(size_t) b]) * (.16f * (float) (b % 4) / 3.f - .08f), ph = .06f * (float) std::sin (kPi * (b % 4) / 3.); static const int F[8] = { 0, 1, 2, 3, 2, 3, 2, 1 }; for (int k = 0; k < N; ++k) { if (q[k] == '.') continue; const double t = 4. * k / N; for (int j = 0; j < 4; ++j) { if (m.arp && j != F[(k * 16 / N / (m.art == 3 ? 2 : 1)) % 8]) continue; if (m.pad == 7 && j == 3) continue; if (m.pad == 7 && sf == 0 && j == 2) continue; if (! m.arp && j == 0 && N == 16 && q[k] == 'x' && k % 4 && m.art == 2 && pb[(size_t) b] != 14) continue; int n = V[(size_t) b * 2 + (t >= 2)][(size_t) j]; const int nz = b + 1 < bars ? V[(size_t) b * 2 + 2][(size_t) j] : n; if (t >= 3 && uE >= 1 && ! m.arp && std::abs (nz - n) >= 3) n = wayTo (n, nz, L (b, 3), 1, 40)[0]; Ev& e = add (iEns, b * 4. + t, .25, n, v + ph + (q[k] == 'X' ? .12f : -.10f) + (j == 3 ? .04f : 0) - (m.pad >= 0 ? .06f : 0) - (m.pad == 7 && sf < 2 ? .07f : 0)); e.art = (uint8_t) m.art; e.str = (uint8_t) j; e.line = (uint8_t) (20 + j); } if (q[k] == 'X' && k * 16 / N % 8 == 0 && ! m.arp) { Ev& e = add (iEns, b * 4. + t, .25, B[(size_t) b * 2 + (t >= 2)], v + .05f); e.art = (uint8_t) m.art; e.str = 4; e.line = 24; } } continue; }
        const int p = pb[(size_t) b]; if (p < 3 || p > 6) continue; static const char* Q[4][4] = { { "X.x.X.x.X.x.X.x.", "X.x.X.x.X.x.X.x.", "X.x.X.x.X.x.X.x.", "X.x.X.x.X.x.X.X." }, { "X..x..X...x.X...", "X..x..X.x.x.X...", "X..x..X...X.x.x.", "X..x..X.X..X..X." }, { "XxxxXxxxXxxxXxxx", "XxxxXxxxXxXxXxxx", "XxxxXxxxXxxxXxxx", "XxxxXxxxXxxXXxXx" }, { "X...x...X...x...", "X...x.x.X...x...", "X...x...X...x.x.", "X.x.x...X.x.x.x." } }; const char* q = Q[p - 3][b % 4]; const float v = .30f + .50f * lvb[(size_t) b]; const float ph = .06f * (float) std::sin (kPi * (b % 4) / 3.);
        for (int k = 0; k < 16; ++k) { if (q[k] == '.') continue; const double t = k * .25; const float lin = .09f * (float) (k % 8) / 8.f; for (int j = 0; j < 4; ++j) { if (p == 5 && j == 0 && k % 4) continue; if (p == 3 && j == 0 && k % 4 == 2 && lvb[(size_t) b] < .6f) continue; int n = V[(size_t) b * 2 + (t >= 2)][(size_t) j]; const int nz = b + 1 < bars ? V[(size_t) b * 2 + 2][(size_t) j] : n; if (t >= 3 && uE >= 1 && std::abs (nz - n) >= 3) n = wayTo (n, nz, L (b, 3), 1, 40)[0]; if (p == 5 && j == 3 && k % 4 == 2 && vI > .4f) n = step (n, 1, L (b, t)); Ev& e = add (iEns, b * 4. + t, .25, n, v + ph + lin + (q[k] == 'X' ? .12f : -.10f) + (j == 3 ? .04f : 0)); e.art = (uint8_t) (p == 6 ? 3 : 2); e.str = (uint8_t) j; e.line = (uint8_t) (20 + j); e.dt = -.002f * (float) (j == 0); } if (k % 4 == 0 && (q[k] == 'X') && (k % 8 == 0)) { Ev& e = add (iEns, b * 4. + t, .25, B[(size_t) b * 2 + (t >= 2)], v + .05f); e.art = (uint8_t) (p == 6 ? 3 : 2); e.str = 4; e.line = 24; } }
    }
    { Rng r (mix (sd, 3)); float d[5] {}; for (auto& e : P->ev[iEns]) if (e.kind == kPluck) { const int j = ba::mn (4, (int) e.str); d[j] = .85f * d[j] + r.n (.0022f * hU); e.dt += d[j] + r.n (.0018f * hU); e.vel = clampf (e.vel + r.n (.035f * hU), .05f, 1.f); } }
}
void Planner::solo (const Slot& sl)
{
    const int I = sl.inst, k = I == iViolin ? 0 : I == iViola ? 1 : 2; static const int LO[3] = { 67, 55, 45 }, HI[3] = { 88, 77, 69 }, MI[3] = { 77, 66, 57 }; auto V = leadVoices (C, 3, LO[k], HI[k], MI[k], 14); auto B = bassLine (C, 36, 50, 41); std::vector<float> lvb ((size_t) bars, 0.f); std::vector<int> pb ((size_t) bars, -1); uint64_t sd = 1; jeTakt (sl, [&] (const Ctx& c) { lvb[(size_t) c.bar] = c.lv; pb[(size_t) c.bar] = c.pat; sd = c.seed; });
    auto teilw = [&] (int b) { if (b + 1 >= bars || pb[(size_t) b] < 0 || pb[(size_t) b + 1] < 0) return false; if (imWeg (b)) return true; for (auto& q : PT) if (std::fabs (q.a - (b + 1)) < .01) return true; return false; };
    auto lvl = [&] (double t) { const int b = ba::mn (bars - 1, ba::mx (0, (int) (t / 4))); return .24f + .58f * lvb[(size_t) b]; }; std::vector<std::array<double, 3>> M, N; melodie (sl, LO[k], HI[k], MI[k], M, mix (sd, 21)); Rng r (mix (sd, 22));
    const bool cel_ = I == iCello; const int neuAb = cel_ ? 5 : 4; auto neu = [&] (int p) -> const MSolo* { if (p < neuAb) return nullptr; auto& K = cel_ ? kCello : kSolo; return &K[(size_t) ba::mn ((int) K.size() - 1, p - neuAb)]; }; auto lt = [&] (int b) { const int p = pb[(size_t) b]; if (p < 0) return -1; if (auto* m = neu (p)) return m->lang; return p < 2 ? p : -1; };
    for (auto& m : M) if (lt ((int) (m[0] / 4)) == 0) N.push_back (m);
    for (int b = 0; b < bars; ++b) if (lt (b) == 2) { const auto LL = L (b); const int a = V[(size_t) b * 2][0], q2 = V[(size_t) b * 2 + 1][1], z = b + 1 < bars ? V[(size_t) b * 2 + 2][0] : V[0][0]; auto w = wayTo (q2, z, L (b, 3), 2, LO[k] - 3); if (b % 2) { N.push_back ({ b * 4., 2, (double) a }); N.push_back ({ b * 4. + 2, 1, (double) w[0] }); N.push_back ({ b * 4. + 3, 1, (double) w[1] }); } else { N.push_back ({ b * 4., 1.5, (double) a }); N.push_back ({ b * 4. + 1.5, .5, (double) step (a, 1, LL) }); N.push_back ({ b * 4. + 2, 2, (double) q2 }); } }
    else if (lt (b) == 4) { for (int h = 0; h < 2; ++h) { const int n = V[(size_t) b * 2 + (size_t) h][2], u = step (n, 1, L (b, h * 2)); if (u - n <= 2) { N.push_back ({ b * 4. + h * 2, 1, (double) u }); N.push_back ({ b * 4. + h * 2 + 1, 1, (double) n }); } else N.push_back ({ b * 4. + h * 2, 2, (double) n }); } }
    else if (lt (b) == 1 || lt (b) == 3) { ueAt (b); const int j = lt (b) == 3 ? 2 : 1; const int n0 = V[(size_t) b * 2][j], nz = b + 1 < bars ? V[(size_t) b * 2 + 2][j] : V[0][j]; if (halb (b)) { N.push_back ({ b * 4., 2, (double) n0 }); N.push_back ({ b * 4. + 2, 2, (double) V[(size_t) b * 2 + 1][j] }); } else if (std::abs (nz - n0) >= 3 && uE >= 1) { N.push_back ({ b * 4., 3, (double) n0 }); N.push_back ({ b * 4. + 3, 1, (double) wayTo (n0, nz, L (b, 3), 1, 36)[0] }); } else N.push_back ({ b * 4., 4, (double) n0 }); }
    for (int b = 0; b < bars; ++b) if (lt (b) >= 0 && lt (b + 1 < bars ? b + 1 : b) >= 0 && teilw (b) && ueAt (b) >= 2) // Anlauf in den naechsten Teil
    {
        int z = V[(size_t) b * 2 + 2][lt (b + 1) == 1 ? 1 : 2]; for (auto& m : N) if (std::fabs (m[0] - (b * 4. + 4)) < .01) z = (int) m[2]; const int n = uE == 3 ? (sek < .62 ? 8 : 12) : 4; const double st = uE == 3 && sek >= .62 ? 1. / 6 : .25, ab = b * 4. + 4 - n * st; Rng q (mix (sd, 810 + (uint64_t) b)); const auto w = anlauf (z, n, q.i (4), L (b, 3), LO[k] - 7); std::vector<std::array<double, 3>> O; for (auto& m : N) { if (m[0] >= b * 4. + 4 - 1e-6 || m[0] + m[1] <= ab + 1e-6) O.push_back (m); else if (m[0] < ab - .2) O.push_back ({ m[0], ab - m[0], m[2] }); } N = O; for (int i = 0; i < n; ++i) N.push_back ({ ab + i * st, st, (double) w[(size_t) i] });
    }
    // Cello-Rhythmen: am Ende ein gehaltener Ton oder Lauf in den naechsten Akkord
    for (int b = 0; b < bars; ++b)
    {
        const int p = pb[(size_t) b]; if (p < 2 || lt (b) >= 0) continue; ueAt (b); const float v = .34f + .5f * lvb[(size_t) b]; const double o = b * 4.; const MSolo* mu = neu (p); const int kart = mu ? mu->art : 2; auto K = [&] (double t, int n, float vel) { Ev& e = add (I, o + t, .25, n, vel); e.art = (uint8_t) kart; e.line = 20; };
        static const char* Q[5][2] = { { "F.rR.rF.r.F.rrr.", "F.rR.rF.rRF.F.r." }, { "F..F..F...F.F.r.", "F..F..F.r.F.R.r." }, { "AbcbCbabAbcbCbcb", "AbcbCbabCbabAbcb" }, { "A.bc.bA.b.cb", "A.bc.bC.b.ab" }, { "A.b.c.b.C.b.c.b.", "A.b.c.C.b.c.b.a." } };
        const bool cel = I == iCello; const char* q = mu ? takt (mu->q, b) : cel ? Q[p == 2 ? 0 : p == 3 ? 1 : 2][b % 2] : Q[p == 2 ? 4 : 2][b % 2]; const int N_ = (int) std::strlen (q); const double stop = cel && uE >= 1 && b % 2 ? 3 : 4; const int nx = b + 1 < bars ? B[(size_t) b * 2 + 2] : B[0];
        for (int i = 0; i < N_; ++i) { const double t = i * 4. / N_; if (t >= stop || q[i] == '.') continue; const int ci = b * 2 + (t >= 2); const int R = B[(size_t) ci]; const auto& w = V[(size_t) ci]; int n = R; float a = 0; switch (q[i]) { case 'F': n = R; a = .14f; break; case 'R': a = .04f; break; case 'r': a = -.12f; break; case 'A': n = cel ? R : w[0]; a = .10f; break; case 'a': n = cel ? R : w[0]; a = -.06f; break; case 'b': n = cel ? nearPc (ch (b, t).quint(), R + 7) : w[1]; a = -.08f; break; case 'c': n = cel ? nearPc (ch (b, t).terz(), R + 15) : w[2]; a = -.04f; break; default: n = cel ? R + 12 : w[2]; a = .04f; } K (t, n, v + a); if (cel && q[i] == 'F' && p == 3) K (t, nearPc (ch (b, t).quint(), R + 7), v + a - .10f); }
        if (stop < 4) { const int R = B[(size_t) b * 2 + 1]; auto w = wayTo (R, nx, L (b, 3), 2, 36); N.push_back ({ o + 3, .5, (double) w[0] }); N.push_back ({ o + 3.5, .5, (double) w[1] }); }
    }
    std::stable_sort (N.begin(), N.end(), [] (auto& a, auto& b) { return a[0] < b[0]; }); bogen (P->dyn[I * 100], N, mix (sd, 23), 0, lvl, .16f, 0); int seit = 9; for (size_t i = 0; i < N.size(); ++i) { Ev& e = add (I, N[i][0], N[i][1], (int) N[i][2], .8f); e.kind = kBow; e.line = 0; e.leg = i && std::fabs (N[i - 1][0] + N[i - 1][1] - N[i][0]) < 1e-6; const int d = i ? std::abs ((int) (N[i][2] - N[i - 1][2])) : 0; ++seit; if (e.leg && d == 0) e.gest = 3; else if (e.leg && N[i][1] >= 2 && d >= 3 && d <= 7 && seit > 4 && r.p (.45f)) { e.gest = 2; seit = 0; } else if (e.leg && std::fmod (N[i][0], 4.) < .01 && r.p (.30f)) e.gest = 4; e.dt = r.n (.005f * hU); e.rel = .30f; e.art = 0; }
    { Rng q (mix (sd, 33)); float d = 0; for (auto& e : P->ev[I]) if (e.kind == kPluck) { d = .86f * d + q.n (.0022f * hU); e.dt += d; e.vel = clampf (e.vel + q.n (.04f * hU), .05f, 1.f); } }
}
void Planner::kontra (const Slot& sl)
{
    auto B = bassLine (C, 28, 43, 34); std::vector<std::array<double, 3>> N; std::vector<float> lv ((size_t) bars, .6f); uint64_t sd = 1;
    jeTakt (sl, [&] (const Ctx& c) { const int b = c.bar; const double o = b * 4.; lv[(size_t) b] = c.lv; sd = c.seed; const int a = B[(size_t) b * 2], a2 = B[(size_t) b * 2 + 1], z = b + 1 < bars ? B[(size_t) b * 2 + 2] : B[0]; const float v = .34f + .5f * c.lv; auto K = [&] (double t, int n, float vel, int art) { Ev& e = add (iKb, o + t, .5, n, vel); e.art = (uint8_t) art; e.line = 20; };
        if (c.pat == 0) { if (halb (b)) { N.push_back ({ o, 2, (double) a }); N.push_back ({ o + 2, 2, (double) a2 }); } else if (uE >= 1 && b % 2 && std::abs (z - a) >= 3) { N.push_back ({ o, 3, (double) a }); N.push_back ({ o + 3, 1, (double) wayTo (a, z, L (b, 3), 1, 26)[0] }); } else N.push_back ({ o, 4, (double) a }); }
        else if (c.pat == 3) { for (int k = 0; k < 8; ++k) K (k * .5, k < 4 ? a : a2, v + (k % 4 == 0 ? .10f : -.04f), 2); }
        else if (c.pat == 4) { const int q5 = nearPc (ch (b, 2).quint(), a - 5, 28) >= 28 ? nearPc (ch (b, 2).quint(), a - 5, 28) : nearPc (ch (b, 2).quint(), a + 7); N.push_back ({ o, 2, (double) a }); N.push_back ({ o + 2, 2, (double) (halb (b) ? a2 : q5) }); }
        else if (c.pat == 5) { K (0, a, v + .12f, 2); K (.75, a, v - .04f, 2); K (1, a, v, 2); K (2, a2, v + .10f, 2); K (2.75, a2, v - .04f, 2); K (3, a2, v, 2); if (uE >= 1 && b % 2) K (3.5, z > a2 ? z - 1 : z + 1, v, 2); }
        else if (c.pat == 1) { K (0, a, v, 3); K (2, halb (b) ? a2 : nearPc (ch (b, 2).quint(), a + 5, 28), v - .06f, 3); if (b % 2) { auto w = wayTo (a2, z, L (b, 3), 2, 28); K (3, w[0], v - .06f, 3); K (3.5, w[1], v - .04f, 3); } } else { K (0, a, v + .1f, 2); K (1.5, a, v, 2); K (2.5, a2, v + .04f, 2); if (b % 2) K (3.5, z > a2 ? z - 1 : z + 1, v, 2); } });
    bogen (P->dyn[iKb * 100], N, mix (sd, 3), 0, [&] (double t) { return .22f + .6f * lv[(size_t) ba::mn (bars - 1, (int) (t / 4))]; }, .12f, 0); for (size_t i = 0; i < N.size(); ++i) { Ev& e = add (iKb, N[i][0], N[i][1], (int) N[i][2], .7f); e.kind = kBow; e.leg = i && std::fabs (N[i - 1][0] + N[i - 1][1] - N[i][0]) < 1e-6; e.gest = e.leg && N[i - 1][2] == N[i][2] ? 3 : 0; e.rel = .3f; }
}
} // namespace ba
