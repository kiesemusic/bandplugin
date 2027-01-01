// Basic Key Patterns: Motive, die immer in der Grundtonart bleiben, egal welcher Akkord gerade laeuft
#include "Muster.h"
#include <algorithm>
namespace ba {
namespace {
/** 16 Zeichen je Takt (12 = Triolen). 1 bis 7 Stufe in der Grundtonart, a bis g eine Oktave hoeher, A bis G eine tiefer, . haelt, - Pause. Dur und Moll getrennt, damit jedes Motiv zu allen Akkorden der Tonart passt */
struct Motiv { const char* name; const char* dur[4]; const char* moll[4]; };
const Motiv M[] = {
    { "Leitmotiv", { "2.3.3.2.3.3.1...", "2.3.3.2.3.3.5..." }, { "2.3.3.2.3.3.1...", "2.3.3.2.3.3.5..." } },
    { "Leitmotiv reduziert", { "2.3.....3...1...", "................" }, { "2.3.....3...1...", "................" } },
    { "Pentatonik-Welle", { "5.3.2.1.2.3.5.6.", "5.3.2.1.2...1..." }, { "5.4.3.1.3.4.5.7.", "5.4.3.1.3...1..." } },
    { "Tonart-Motor", { "15a515a516a516a5" }, { "15a515a517a517a5" } },
    { "Drei gegen vier", { "5..3..2.5..3..1.", "5..3..2.6..5..3." }, { "5..4..3.5..4..1.", "5..4..3.7..5..4." } },
    { "Fallende Linie", { "a...5...6...5...", "3...2...1......." }, { "a...5...7...5...", "4...3...1......." } },
    { "Glockenruf", { "5.......a.......", "6.......5......." }, { "5.......a.......", "7.......5......." } },
    { "Pendel", { "1.5.1.5.1.6.1.5." }, { "1.5.1.5.1.7.1.5." } },
    { "Hymnen-Linie", { "1...2...3.....5.", "3...2...1......." }, { "1...3...4.....5.", "4...3...1......." } },
    { "Stotter-Hook", { "33-33-3-22-2-1--", "33-33-3-55-5-2--" }, { "33-33-3-44-4-1--", "33-33-3-55-5-4--" } },
    { "Triolen-Welle", { "135a53135a53" }, { "135a53135a53" } },
    { "Zwei Töne", { "2.......1......." }, { "3.......1......." } },
    { "Liegender Grundton", { "1..............." }, { "1..............." } },
    { "Quint-Puls", { "5.5.5.5.5.5.5.5." }, { "5.5.5.5.5.5.5.5." } },
    { "Tonart auf und ab", { "1.2.3.5.6.5.3.2." }, { "1.3.4.5.7.5.4.3." } },
    { "Ruf und Echo", { "3.5.a...--------", "3.5.6...--------" }, { "3.5.a...--------", "4.5.7...--------" } },
    { "Tonart-Arpeggio", { "135a531356a65321" }, { "135a531457a75431" } },
    { "Orgelpunkt in Achteln", { "1.1.1.1.1.1.1.1." }, { "1.1.1.1.1.1.1.1." } },
    { "Riff auf dem Grundton", { "1.11.1a.1.11.6.5" }, { "1.11.1a.1.11.7.5" } },
    { "Orgelpunkt mit Oktaven", { "1.a.1.a.1.a.1.a5" }, { "1.a.1.a.1.a.1.a7" } } };
enum { mLeit, mLeitR, mWelle, mMotor, mDrei, mFall, mGlocke, mPendel, mHymne, mStotter, mTriole, mZwei, mLiegend, mQuint, mAufAb, mRuf, mArp, mPunkt, mRiff, mOkt };
/** art wie spielarten(), okt: verschiebt um Oktaven gegenueber der Grundlage, lang: Anteil der Notenlaenge, dop: Oktave dazu */
struct B { int inst, m, okt; float lang; int art; const char* zusatz; bool dop; };
const std::vector<B>& tafel()
{
    static const std::vector<B> T = [] { std::vector<B> R; auto n = [&] (int i, std::initializer_list<int> L, int okt = 0, float lang = 1.f, int art = 0, const char* z = "", bool dop = false) { for (int m : L) R.push_back ({ i, m, okt, lang, art, z, dop }); };
        n (iGtr, { mLeit, mLeitR, mWelle, mDrei, mFall, mStotter, mRuf, mArp }, 0, 1, 6, " (Lead)"); n (iGtr, { mLeit, mMotor, mPendel, mAufAb, mGlocke }, -1, 1.6f, 5, " (Clean)"); n (iGtr, { mRiff, mMotor }, -2, .8f, 1, " (Palm Mute)");
        n (iPiano, { mLeit, mLeitR, mWelle, mMotor, mDrei, mFall, mGlocke, mStotter, mTriole, mAufAb, mRuf }); n (iPiano, { mHymne }, 0, 1, 0, "", true);
        n (iEP, { mLeit, mLeitR, mWelle, mPendel, mDrei, mFall, mGlocke, mTriole, mRuf }); n (iOrg, { mLeit, mLeitR, mWelle, mHymne, mStotter, mAufAb, mQuint, mLiegend }, 0, .92f); n (iKirche, { mHymne, mFall, mMotor, mTriole, mLiegend }, 0, .95f); n (iCemb, { mLeit, mMotor, mTriole, mArp, mAufAb }, 0, .9f);
        n (iAco, { mLeit, mLeitR, mPendel, mMotor, mAufAb, mTriole, mGlocke }, 0, 1.8f); n (iNylon, { mLeit, mPendel, mTriole, mAufAb, mFall }, 0, 1.6f); n (iUke, { mLeit, mPendel, mAufAb, mStotter }, 0, 1.2f); n (iBanjo, { mMotor, mArp, mPendel, mLeit }, 0, 1.2f); n (iSteel, { mFall, mHymne, mLeitR, mZwei });
        n (iBass, { mPunkt, mRiff, mOkt, mPendel, mLiegend }, 0, .92f); n (iSBass, { mPunkt, mRiff, mOkt, mMotor, mLiegend }, 0, .9f); n (iKb, { mPunkt, mLiegend, mPendel }, 0, .95f);
        n (iViolin, { mLeit, mFall, mHymne, mZwei, mLiegend, mWelle }, 0, 1, 0); n (iViolin, { mMotor, mQuint }, 0, .5f, 3, " (Staccato)"); n (iViola, { mLeit, mFall, mHymne, mZwei, mLiegend }, 0, 1, 0); n (iViola, { mPendel, mQuint }, 0, .5f, 3, " (Staccato)"); n (iCello, { mLeit, mFall, mHymne, mZwei, mLiegend }, 0, 1, 0); n (iCello, { mMotor, mRiff }, 0, .5f, 3, " (Staccato)");
        n (iEns, { mHymne, mFall, mZwei, mLiegend }, 0, 1, 0, "", true); n (iEns, { mLeit, mMotor, mQuint, mPendel }, 0, .5f, 3, " (Staccato)"); n (iEns, { mPendel, mAufAb }, 0, .5f, 4, " (Pizzicato)");
        n (iLead, { mLeit, mLeitR, mWelle, mMotor, mDrei, mStotter, mArp, mHymne }, 0, .95f); n (iPluck, { mLeit, mMotor, mDrei, mPendel, mArp, mTriole, mAufAb }, 0, .8f); n (iArp, { mMotor, mArp, mTriole, mPendel, mAufAb }, 0, .8f); n (iPad, { mLiegend, mZwei, mFall, mGlocke }, 0, 1); n (iPulse, { mPunkt, mMotor, mRiff, mOkt }, 0, .8f);
        n (iMallet, { mLeit, mLeitR, mGlocke, mPendel, mTriole, mAufAb, mRuf }, 0, 1.6f); n (iChor, { mHymne, mZwei, mLiegend, mFall }, 0, 1, 1); n (iKiese, { mZwei, mHymne, mLiegend }, 0, 1, 2); n (iKiese, { mStotter }, 0, .7f, 1);
        n (iBrass, { mLeit, mStotter, mHymne, mRuf }, 0, .9f); n (iOBrass, { mHymne, mFall, mZwei, mLeit }, 0, .95f); n (iWood, { mLeit, mWelle, mFall, mAufAb, mRuf }, 0, .95f); n (iHarm, { mLeit, mFall, mRuf, mZwei }, 0, .95f); n (iAkk, { mLeit, mWelle, mHymne, mTriole }, 0, .92f); n (iHarfe, { mLeit, mGlocke, mPendel, mTriole, mAufAb, mFall }, 0, 2.f); n (iSolo, { mHymne, mFall, mZwei, mLiegend, mLeitR, mGlocke }, 0, 1.f); return R; }(); return T;
}
/** Lage des Grundtons bei C */
int lage (int i) { switch (i) { case iBass: case iSBass: case iKb: return 36; case iGtr: case iPiano: case iViolin: case iLead: case iPluck: case iWood: case iHarm: case iAkk: case iCemb: case iUke: return 72; case iMallet: return 84; case iCello: case iOBrass: case iPulse: case iKiese: return 48; default: return 60; } }
const int DUR[7] = { 0, 2, 4, 5, 7, 9, 11 }, MOLL[7] = { 0, 2, 3, 5, 7, 8, 10 };
}
void basisPatterns (std::vector<PatInfo>& P) { static std::vector<std::string> N; if (N.empty()) { N.reserve (tafel().size()); for (auto& b : tafel()) N.push_back (std::string (M[b.m].name) + b.zusatz); } size_t i = 0; for (auto& b : tafel()) P.push_back ({ b.inst, "Basic Key", N[i++].c_str() }); }
int basisNr (int inst, int pat)
{
    static const std::vector<std::vector<int>> K = [] { std::vector<std::vector<int>> R ((size_t) iCount); std::vector<int> z ((size_t) iCount, 0); for (auto& p : patterns()) { if (std::string (p.cat) == "Basic Key" && R[(size_t) p.inst].empty()) R[(size_t) p.inst] = { z[(size_t) p.inst] }; ++z[(size_t) p.inst]; } for (int i = 0; i < iCount; ++i) if (! R[(size_t) i].empty()) { int n = 0; for (auto& b : tafel()) n += b.inst == i; R[(size_t) i].push_back (n); } return R; }();
    if (inst < 0 || inst >= iCount || K[(size_t) inst].size() < 2) return -1; const int n = pat - K[(size_t) inst][0]; return n >= 0 && n < K[(size_t) inst][1] ? n : -1;
}
int versatzVon (int root) { return root > 6 ? root - 12 : root; }
std::vector<Edit> basisNoten (int inst, int nr, int root, bool moll, int seed)
{
    const B* b = nullptr; for (auto& x : tafel()) if (x.inst == inst && nr-- == 0) { b = &x; break; } std::vector<Edit> R; if (! b) return R; const char* const* Q = moll ? M[b->m].moll : M[b->m].dur; const int* L = moll ? MOLL : DUR; int n = 0; while (n < 4 && Q[n]) ++n; Rng r (mix (9311 + (uint64_t) seed * 77, (uint64_t) (inst * 131 + b->m))); const int G = lage (inst) + versatzVon (root) + 12 * b->okt; static const int PD[5] = { 0, 1, 2, 4, 5 }, PM[5] = { 0, 2, 3, 4, 6 }; const int* PT = moll ? PM : PD;
    std::vector<std::pair<int, int>> V; if (seed > 0) for (int k = 0; k < 64; ++k) { const float x = r.u(); V.push_back ({ x < .16f ? 1 : x < .40f ? 2 : x < .48f ? 3 : 0, r.i (5) }); } /* Variation: Note weglassen, durch einen Nachbarn aus der Fuenftonleiter ersetzen oder oktavieren. Jede Wiederholung gleich */ int lauf = 0;
    for (int t = 0; t < 4; ++t)
    {
        const char* q = Q[t % n]; const int N = (int) std::string (q).size(); for (int k = 0; k < N; ++k)
        {
            const char x = q[k]; int s, o = 0; if (x >= '1' && x <= '7') s = x - '1'; else if (x >= 'a' && x <= 'g') { s = x - 'a'; o = 1; } else if (x >= 'A' && x <= 'G') { s = x - 'A'; o = -1; } else continue; int l = 1; while (k + l < N && q[k + l] == '.') ++l; const double p = 4. * k / N, d = 4. * l / N; const size_t id = (size_t) (t % n * 16 + k); float v = p < .01 ? .84f : std::fmod (p, 2.) < .01 ? .78f : std::fmod (p, 1.) < .01 ? .72f : .64f;
            if (seed > 0 && id < V.size()) { if (V[id].first == 1 && p > .01) continue; if (V[id].first == 2) { int best = s, bd = 99; for (int j = 0; j < 5; ++j) if (PT[j] != s) { const int w = std::abs (PT[j] - s) * 2 + (j == V[id].second ? 0 : 1); if (w < bd) { bd = w; best = PT[j]; } } s = best; } if (V[id].first == 3) o += o > 0 ? -1 : 1; }
            const int note = G + L[s] + 12 * o; for (int z = 0; z < (b->dop ? 2 : 1); ++z) { Edit e; e.b = t; e.p = (float) p; e.d = (float) (d * b->lang); e.v = z ? v - .08f : v; e.k = 100 + ((note - root) % 12 + 12) % 12; e.ref = note + 12 * z; e.art = b->art; R.push_back (e); } ++lauf;
        }
    }
    return R;
}
// ------------------------------------------------------------------ Lernen aus eigenen Aufnahmen
/** Jede Wiederholung des Motivs ist ein Beispiel. Alle werden auf die gewuenschte Tonart gebracht, daraus entsteht ein Durchschnitt: was oft genug vorkommt, bleibt, Zeit, Laenge und Anschlag werden gemittelt */
void Planner::lerneBasis (const Slot& sl, const Clip& c, int a, int z, const std::function<void (double, double, int, float, int, const std::vector<Bend>&)>& setz)
{
    struct N { double t, d; float v; int n, art; std::vector<Bend> b; }; struct Durch { int root = 0, len = 8; bool moll = false, ton = false; std::vector<N> n; std::vector<std::pair<double, float>> rad, beuge; }; std::map<int, Durch> D; std::vector<Edit> E = c.ed; (void) sl;
    for (auto& e : E) { auto& q = D[e.b / kLernTakte]; const double t = e.b % kLernTakte * 4. + e.p; if (e.k == kNote) q.n.push_back ({ t, e.d, e.v, e.ref, e.art, {} }); else if (e.k == kRad) q.rad.push_back ({ t, e.v }); else if (e.k == kBeuge) q.beuge.push_back ({ t, (float) (e.ref - 60) + e.v }); else if (e.k == kTon) { q.root = e.ref % 12; q.moll = e.ref >= 12; q.len = ba::mx (1, ba::mn (kLernTakte, (int) std::lround (e.d))); q.ton = true; } }
    for (auto i = D.begin(); i != D.end();) if (i->second.n.empty()) i = D.erase (i); else ++i; if (D.empty()) return; const int len = D.begin()->second.len; bool gleich = false; for (auto& q : D) gleich |= q.second.moll == ton.moll;
    auto wechsle = [&] (int rel) { const int o = (int) std::floor (rel / 12.), s = rel - o * 12; const int x = ton.moll ? (s == 4 ? 3 : s == 9 ? 8 : s == 11 ? 10 : s) : (s == 3 ? 4 : s == 8 ? 9 : s == 10 ? 11 : s); return o * 12 + x; }; std::vector<std::vector<N>> W; const double LB = len * 4.;
    for (auto& pr : D)
    {
        auto& q = pr.second; if (q.moll != ton.moll && gleich) continue; for (auto& n : q.n) { float st = 0; for (auto& x : q.beuge) if (x.first <= n.t + .02) st = x.second; float l = st; for (auto& x : q.beuge) if (x.first > n.t + .02 && x.first < n.t + n.d && std::fabs (x.second - l) > .3f && n.b.size() < 4) { Bend g; g.t = (float) ((x.first - n.t) * sek); g.d = x.second - l; g.w = .06f; n.b.push_back (g); l = x.second; } }
        for (int w = 0; w * len < kLernTakte; ++w) { std::vector<N> T; for (auto n : q.n) { double t = n.t - w * LB; if (w == 0 && t > kLernTakte * 4. - .14) t -= kLernTakte * 4.; if (t < -.14 || t >= LB - .14) continue; n.t = ba::mx (0., t); int rel = n.n - q.root; if (q.moll != ton.moll) rel = wechsle (rel); n.n = rel + q.root - versatzVon (q.root) + versatzVon (ton.root); T.push_back (n); } if (! T.empty()) W.push_back (std::move (T)); }
    }
    if (W.empty()) return; std::vector<N> G; struct Hauf { double t = 0, d = 0; float v = 0; int n = 0; std::vector<const N*> l; std::vector<size_t> von; }; std::vector<Hauf> H; double mittel = 0;
    for (size_t w = 0; w < W.size(); ++w) { mittel += (double) W[w].size() / (double) W.size(); for (auto& n : W[w]) { Hauf* best = nullptr; double bd = .2; for (auto& h : H) if (h.n == n.n && std::find (h.von.begin(), h.von.end(), w) == h.von.end()) { const double q = std::fabs (h.t - n.t); if (q < bd) { bd = q; best = &h; } } if (! best) { H.push_back ({}); best = &H.back(); best->n = n.n; } best->l.push_back (&n); best->von.push_back (w); best->t = best->d = 0; best->v = 0; for (auto* x : best->l) { best->t += x->t / (double) best->l.size(); best->d += x->d / (double) best->l.size(); best->v += x->v / (float) best->l.size(); } } }
    const size_t noetig = W.size() == 1 ? 1 : (W.size() + 1) / 2; size_t da = 0; for (auto& h : H) da += h.l.size() >= noetig; const bool einig = (double) da >= .45 * mittel; /* sonst sind es eigenstaendige Varianten: je Wiederholung eine davon */ const uint64_t sd = mix (base, 5177 + (uint64_t) c.seed * 131);
    for (int b = a, w = 0; b < z; b += len, ++w)
    {
        auto raus = [&] (const N& n, double t) { const double T = b * 4. + t; if (T >= c.b * 4. - 1e-6 || T >= z * 4. - 1e-6) return; const Chord& x = ch ((int) (T / 4 + 1e-6), std::fmod (T, 4.)); if (x.leer) return; setz (T, n.d, n.n + 12 * c.up, n.v, n.art, n.b); };
        if (einig) for (auto& h : H) { if (h.l.size() < noetig) continue; if (c.seed > 0 && h.l.size() < W.size() && mix (sd, (uint64_t) (&h - &H[0])) % 3 == 0) continue; const N* v = h.l[mix (sd, (uint64_t) (w * 31) + (uint64_t) (&h - &H[0])) % h.l.size()]; N n = *v; n.d = h.d; n.v = .6f * h.v + .4f * v->v; raus (n, ba::mx (0., h.t + .4 * (v->t - h.t))); }
        else for (auto& n : W[mix (sd, (uint64_t) w) % W.size()]) raus (n, n.t);
    }
    const auto& R = D.begin()->second.rad; if (! R.empty()) for (auto& y : P->dyn) if (y.first / 100 == sl.inst) { auto& p = y.second.p; p.erase (std::remove_if (p.begin(), p.end(), [&] (auto& x) { return x.first >= a * 4. - 1e-6 && x.first < z * 4. - 1e-6; }), p.end()); for (int b = a; b < z; b += len) for (auto& x : R) if (x.first < LB && b * 4. + x.first < z * 4.) p.push_back ({ b * 4. + x.first, .12f + .85f * x.second }); std::stable_sort (p.begin(), p.end(), [] (auto& u, auto& v) { return u.first < v.first; }); }
}
/** Bloecke mit Basic Key Patterns spielen: feste Noten in der Grundtonart, Staerke folgt dem Song */
void Planner::basis (const Slot& sl, std::vector<Ev>& E)
{
    Slot q = sl; q.clips.clear(); for (auto& c : sl.clips) { const int nr = basisNr (sl.inst, c.pat); if (nr < 0) continue; Clip k = c; k.ed = basisNoten (sl.inst, nr, ton.root, ton.moll, c.seed); for (auto& e : k.ed) e.ref += 12 * c.up; q.clips.push_back (k); } if (q.clips.empty()) return;
    std::vector<Ev> vor; std::swap (vor, E); bearbeite (q, E); std::vector<float> LV ((size_t) bars, -1.f); jeTakt (sl, [&] (const Ctx& c) { LV[(size_t) c.bar] = c.lv; }, true); E.erase (std::remove_if (E.begin(), E.end(), [&] (const Ev& e) { return LV[(size_t) ba::mn (bars - 1, ba::mx (0, (int) (e.t / 4 + 1e-6)))] < 0; }), E.end()); for (auto& e : E) e.vel = clampf (e.vel * (.52f + .66f * LV[(size_t) ba::mn (bars - 1, ba::mx (0, (int) (e.t / 4 + 1e-6)))]), .04f, 1.f);
    if (! istStreicher (sl.inst)) menschlich (sl.inst, 4.f, .03f); E.insert (E.end(), vor.begin(), vor.end()); std::stable_sort (E.begin(), E.end(), [] (const Ev& x, const Ev& y) { return x.t < y.t; });
}
} // namespace ba
