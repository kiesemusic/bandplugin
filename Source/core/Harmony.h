// Akkorde lesen, Leiter schaetzen, Stimmfuehrung mit kleinsten Wegen, Gitarrengriffe
#pragma once
#include "Dsp.h"
#include <string>
#include <map>
#include <functional>
namespace ba {
struct Chord { int root = 0, bass = 0; std::vector<int> iv { 0, 4, 7 }; bool moll = false, leer = false; std::string name = "C"; int terz() const { return iv.size() > 1 ? (root + iv[1]) % 12 : root; } int quint() const { for (int i : iv) if (i >= 6 && i <= 8) return (root + i) % 12; return (root + 7) % 12; } bool hat (int pc) const { for (int i : iv) if ((root + i) % 12 == ((pc % 12) + 12) % 12) return true; return false; } bool operator== (const Chord& o) const { return root == o.root && bass == o.bass && iv == o.iv && leer == o.leer; } };
inline int noteName (const std::string& s, size_t& i)
{
    if (i >= s.size()) return -1; static const int N[7] = { 9, 11, 0, 2, 4, 5, 7 }; int c = toupper ((unsigned char) s[i]); int p; if (c == 'H') p = 11; else if (c >= 'A' && c <= 'G') p = N[c - 'A']; else return -1; ++i;
    while (i < s.size() && (s[i] == '#' || s[i] == 'b')) { p += s[i] == '#' ? 1 : -1; ++i; } return (p + 12) % 12;
}
inline bool parseChord (const std::string& t, Chord& c)
{
    std::string s; for (char q : t) if (! isspace ((unsigned char) q)) s += q; c = Chord(); c.name = s; if (s.empty()) return false; if (s == "-" || s == "NC" || s == "N.C.") { c.leer = true; return true; }
    size_t i = 0; const int r = noteName (s, i); if (r < 0) return false; c.root = c.bass = r; std::string q = s.substr (i); const size_t sl = q.find ('/'); if (sl != std::string::npos) { size_t j = 0; const std::string b = q.substr (sl + 1); const int n = noteName (b, j); if (n >= 0) { c.bass = n; q = q.substr (0, sl); } }
    auto has = [&] (const char* k) { return q.find (k) != std::string::npos; }; const bool maj = has ("maj") || has ("M7") || has ("Maj"); c.moll = ! maj && (q.rfind ("m", 0) == 0 || q.rfind ("-", 0) == 0 || q.rfind ("min", 0) == 0);
    int t3 = c.moll ? 3 : 4, q5 = 7; if (has ("dim") || has ("°")) { t3 = 3; q5 = 6; c.moll = true; } if (has ("aug") || has ("+")) q5 = 8; if (has ("b5")) q5 = 6; if (has ("sus2")) t3 = 2; else if (has ("sus")) t3 = 5;
    c.iv = { 0, t3, q5 }; if (q == "5") c.iv = { 0, 7 }; if (maj && (has ("7") || has ("9"))) c.iv.push_back (11); else if (has ("7") || (has ("9") && ! has ("add"))) c.iv.push_back (has ("dim7") ? 9 : 10); else if (has ("6")) c.iv.push_back (9); if (has ("add9") || has ("9")) c.iv.push_back (2); return true;
}
// Leiter: die sieben Toene, die am besten zu allen Akkorden passen
inline std::array<bool, 12> scaleOf (const std::vector<Chord>& C)
{
    float w[12] {}; for (auto& c : C) if (! c.leer) for (size_t k = 0; k < c.iv.size(); ++k) w[(c.root + c.iv[k]) % 12] += k < 3 ? 1.f : .5f; if (! C.empty()) { w[C[0].root] += .8f; w[C.back().root] += .4f; }
    static const int M[7] = { 0, 2, 4, 5, 7, 9, 11 }; float best = -1; int bk = 0; for (int k = 0; k < 12; ++k) { float s = 0; for (int m : M) s += w[(k + m) % 12]; int tn = k, mo = (k + 9) % 12; if (! C.empty()) s += (C[0].root == tn ? .3f : C[0].root == mo ? .35f : 0); if (s > best) { best = s; bk = k; } } std::array<bool, 12> S {}; for (int m : M) S[(size_t) ((bk + m) % 12)] = true; return S;
}
/** Grundtonart: aus den Akkorden geschaetzt oder von Hand gesetzt */
struct Tonart { int root = 0; bool moll = false; };
inline Tonart tonartVon (const std::vector<Chord>& C)
{
    Tonart T; if (C.empty()) return T; const auto S = scaleOf (C); int k = 0; for (int i = 0; i < 12; ++i) { bool ok = true; for (int m : { 0, 2, 4, 5, 7, 9, 11 }) ok &= S[(size_t) ((i + m) % 12)]; if (ok) k = i; }
    float du = 0, mo = 0; for (size_t i = 0; i < C.size(); ++i) { const float w = i == 0 ? 3.f : i + 1 == C.size() ? 1.5f : 1.f; if (C[i].root == k && ! C[i].moll) du += w; if (C[i].root == (k + 9) % 12 && C[i].moll) mo += w; } T.moll = mo > du; T.root = T.moll ? (k + 9) % 12 : k; return T;
}
inline std::array<bool, 12> leiterVon (const Tonart& T) { std::array<bool, 12> S {}; for (int m : { 0, 2, 4, 5, 7, 9, 11 }) S[(size_t) ((T.root + (T.moll ? 3 : 0) + m) % 12)] = true; return S; }
inline Chord akkordVon (const Tonart& T) { Chord c; c.root = c.bass = T.root; c.moll = T.moll; c.iv = { 0, T.moll ? 3 : 4, 7 }; return c; }
inline std::array<bool, 12> localScale (std::array<bool, 12> S, const Chord& c) { for (int i : c.iv) { const int p = (c.root + i) % 12; if (! S[(size_t) p]) { const int a = (p + 1) % 12, b = (p + 11) % 12; if (! c.hat (a)) S[(size_t) a] = false; if (! c.hat (b) && ! S[(size_t) a]) {} if (! c.hat (b) && i == (c.moll ? 3 : 4)) S[(size_t) b] = false; S[(size_t) p] = true; } } return S; }
inline int step (int n, int d, const std::array<bool, 12>& S) { do n += d; while (! S[(size_t) (((n % 12) + 12) % 12)]); return n; }
/** n Toene, die schrittweise auf z zulaufen (z selbst nicht enthalten) */
inline std::vector<int> wayTo (int a, int z, const std::array<bool, 12>& S, int n, int lo = 20)
{
    auto run = [&] (int d) { std::vector<int> L; int x = z; while ((int) L.size() < n) { x = step (x, -d, S); L.push_back (x); } std::reverse (L.begin(), L.end()); return L; }; int d = z > a ? 1 : z < a ? -1 : (n % 2 ? 1 : -1); auto L = run (d);
    if (*std::min_element (L.begin(), L.end()) < lo || (a != z && (L[0] - a) * d < -2)) { auto M = run (-d); L = (*std::min_element (M.begin(), M.end()) >= lo && std::abs (M[0] - a) <= 12) ? M : run (-1); } return L;
}
inline int nearPc (int pc, int around, int lo = 0, int hi = 127) { int b = -1; float bd = 1e9f; for (int n = lo; n <= hi; ++n) if (n % 12 == pc) { const float d = std::abs ((float) (n - around)) + (n < around ? .1f : 0.f); if (d < bd) { bd = d; b = n; } } return b < 0 ? around : b; }

using Voicing = std::vector<int>;
/** Stimmfuehrung: gleiche Toene bleiben liegen, alle anderen gehen den kleinsten Weg (Viterbi ueber das ganze Stueck) */
inline std::vector<Voicing> leadVoices (const std::vector<Chord>& C, int nv, int lo, int hi, int mitte, int maxSpan)
{
    std::map<std::string, std::vector<Voicing>> cache; auto cand = [&] (const Chord& c) -> const std::vector<Voicing>&
    {
        auto it = cache.find (c.name); if (it != cache.end()) return it->second; std::vector<int> P; for (int n = lo; n <= hi; ++n) if (c.hat (n)) P.push_back (n); std::vector<std::pair<float, Voicing>> R; Voicing v;
        std::function<void (size_t)> rec = [&] (size_t s) { if ((int) v.size() == nv) { int need = 0, got = 0; for (size_t k = 0; k < c.iv.size() && k < (size_t) nv + (nv < 4 ? 1 : 0); ++k) { if (nv == 3 && c.iv.size() > 3 && k == 2) continue; if (k >= 4) break; ++need; for (int n : v) if (n % 12 == (c.root + c.iv[k]) % 12) { ++got; break; } } float sum = 0; for (int n : v) sum += (float) n; float k = 3.f * (float) (need - got) + .10f * std::abs (sum / (float) nv - (float) mitte); for (size_t a = 1; a < v.size(); ++a) { const int d = v[a] - v[a - 1]; if (d < 3) k += v[a] < 60 ? 1.6f : .5f; if (d > 9) k += .8f; } R.push_back ({ k, v }); return; }
            for (size_t i = s; i < P.size(); ++i) { if (! v.empty() && P[i] - v[0] > maxSpan) break; v.push_back (P[i]); rec (i + 1); v.pop_back(); } };
        rec (0); std::sort (R.begin(), R.end(), [] (auto& a, auto& b) { return a.first < b.first; }); std::vector<Voicing> O; for (size_t i = 0; i < R.size() && i < 60; ++i) O.push_back (R[i].second); if (O.empty()) { Voicing f; for (int i = 0; i < nv; ++i) f.push_back (nearPc ((c.root + c.iv[(size_t) i % c.iv.size()]) % 12, mitte - 6 + i * 4)); std::sort (f.begin(), f.end()); O.push_back (f); } return cache[c.name] = O;
    };
    const size_t N = C.size(); std::vector<Voicing> out (N); if (! N) return out; std::vector<std::vector<float>> D (N); std::vector<std::vector<int>> B (N); auto move = [] (const Voicing& a, const Voicing& b) { float s = 0; for (size_t i = 0; i < a.size(); ++i) { const float d = (float) std::abs (a[i] - b[i]); s += d + .10f * d * d; } return s; };
    for (size_t i = 0; i < N; ++i) { auto& c = cand (C[i]); D[i].assign (c.size(), 1e9f); B[i].assign (c.size(), 0); for (size_t k = 0; k < c.size(); ++k) { float ctr = 0; for (int n : c[k]) ctr += (float) n; const float own = .22f * std::abs (ctr / (float) nv - (float) mitte) + .06f * (float) k; if (! i) { D[i][k] = own; continue; } auto& p = cand (C[i - 1]); for (size_t j = 0; j < p.size(); ++j) { const float q = D[i - 1][j] + move (p[j], c[k]) + own; if (q < D[i][k]) { D[i][k] = q; B[i][k] = (int) j; } } } }
    int k = (int) (std::min_element (D[N - 1].begin(), D[N - 1].end()) - D[N - 1].begin()); for (size_t i = N; i-- > 0;) { out[i] = cand (C[i])[(size_t) k]; k = B[i][(size_t) k]; } return out;
}
/** Basslage: kleinste Spruenge ueber das ganze Stueck */
inline std::vector<int> bassLine (const std::vector<Chord>& C, int lo, int hi, int mitte)
{
    const size_t N = C.size(); std::vector<int> O (N, mitte); if (! N) return O; std::vector<std::vector<int>> K (N), B (N); std::vector<std::vector<float>> D (N);
    for (size_t i = 0; i < N; ++i) { for (int n = lo; n <= hi; ++n) if (n % 12 == C[i].bass) K[i].push_back (n); if (K[i].empty()) K[i].push_back (nearPc (C[i].bass, mitte)); for (int n : K[i]) { const float own = .35f * (float) std::abs (n - mitte); float b = i ? 1e9f : own; int bi = 0; if (i) for (size_t j = 0; j < K[i - 1].size(); ++j) { const float q = D[i - 1][j] + (float) std::abs (n - K[i - 1][j]) + own; if (q < b) { b = q; bi = (int) j; } } D[i].push_back (b); B[i].push_back (bi); } }
    int k = (int) (std::min_element (D[N - 1].begin(), D[N - 1].end()) - D[N - 1].begin()); for (size_t i = N; i-- > 0;) { O[i] = K[i][(size_t) k]; k = B[i][(size_t) k]; } return O;
}
/** Griff: Bund je Saite, -1 = nicht gespielt. lage 0 = offen, 1 = weiter oben fuer die zweite Gitarre */
using Grip = std::array<int, 6>; constexpr int kOpen[6] = { 40, 45, 50, 55, 59, 64 };
inline std::vector<Grip> gripLine (const std::vector<Chord>& C, int lage)
{
    std::map<std::string, std::vector<std::pair<float, Grip>>> cache; auto cand = [&] (const Chord& c) -> const std::vector<std::pair<float, Grip>>&
    {
        auto it = cache.find (c.name); if (it != cache.end()) return it->second; std::vector<std::pair<float, Grip>> R;
        for (int w = 1; w <= 9; ++w)
        {
            std::array<std::vector<int>, 6> o; for (int s = 0; s < 6; ++s) { if (s < 3) o[(size_t) s].push_back (-1); if (w <= 4 && c.hat (kOpen[s])) o[(size_t) s].push_back (0); for (int f = w; f < w + 4; ++f) if (c.hat (kOpen[s] + f)) o[(size_t) s].push_back (f); if (o[(size_t) s].empty()) o[(size_t) s].push_back (-1); } Grip g;
            std::function<void (int)> rec = [&] (int s)
            {
                if (s < 6) { for (int f : o[(size_t) s]) { g[(size_t) s] = f; rec (s + 1); } return; } int first = 0; while (first < 6 && g[(size_t) first] < 0) ++first; if (first > 2) return; for (int k = first; k < 6; ++k) if (g[(size_t) k] < 0) return; const int bp = (kOpen[first] + g[(size_t) first]) % 12; float k = bp == c.bass ? 0.f : 6.f;
                int mn = 99, mx = 0, cnt = 0, atmin = 0; bool open = false, lastOpenAfter = false; for (int q = first; q < 6; ++q) { const int f = g[(size_t) q]; if (f > 0) { mn = ba::mn (mn, f); mx = ba::mx (mx, f); ++cnt; } else open = true; } for (int q = first; q < 6; ++q) if (g[(size_t) q] == mn) ++atmin; if (open) for (int q = first; q < 6; ++q) lastOpenAfter |= g[(size_t) q] == 0; int fingers = cnt; if (! lastOpenAfter && atmin >= 2) fingers = cnt - atmin + 1; if (fingers > 4) return; if (cnt && mx - mn > 3) return;
                bool third = false; for (int q = first; q < 6; ++q) third |= (kOpen[q] + g[(size_t) q]) % 12 == c.terz(); int same = 0; for (int q = first + 1; q < 6; ++q) if (kOpen[q] + g[(size_t) q] == kOpen[q - 1] + g[(size_t) (q - 1)]) ++same; if (! third) k += 3.f; k += (float) same * 1.4f + (float) fingers * .18f + (float) (first) * .35f + (cnt ? .16f * (float) mx : 0.f);
                for (size_t q = 3; q < c.iv.size(); ++q) { bool h = false; for (int x = first; x < 6; ++x) h |= (kOpen[x] + g[(size_t) x]) % 12 == (c.root + c.iv[q]) % 12; if (! h) k += 1.5f; } if (lage) k += open ? 2.2f : 0.f, k += .3f * (float) std::abs (mn - 5); R.push_back ({ k, g });
            }; rec (0);
        }
        std::sort (R.begin(), R.end(), [] (auto& a, auto& b) { return a.first < b.first; }); if (R.size() > 24) R.resize (24); if (R.empty()) { Grip g; g.fill (-1); for (int s = 0; s < 6; ++s) for (int f = 0; f < 5; ++f) if (c.hat (kOpen[s] + f)) { g[(size_t) s] = f; break; } R.push_back ({ 0.f, g }); } return cache[c.name] = R;
    };
    const size_t N = C.size(); std::vector<Grip> O (N); if (! N) return O; std::vector<std::vector<float>> D (N); std::vector<std::vector<int>> B (N);
    for (size_t i = 0; i < N; ++i) { auto& c = cand (C[i]); for (auto& x : c) { float b = i ? 1e9f : x.first; int bi = 0; if (i) { auto& p = cand (C[i - 1]); for (size_t j = 0; j < p.size(); ++j) { float m = 0; for (int s = 0; s < 6; ++s) { const int u = p[j].second[(size_t) s], v = x.second[(size_t) s]; if (u != v) m += (u <= 0 || v <= 0) ? .12f : .06f + .10f * (float) std::abs (u - v); } if (D[i - 1][j] + m + x.first < b) { b = D[i - 1][j] + m + x.first; bi = (int) j; } } } D[i].push_back (b); B[i].push_back (bi); } }
    int k = (int) (std::min_element (D[N - 1].begin(), D[N - 1].end()) - D[N - 1].begin()); for (size_t i = N; i-- > 0;) { O[i] = cand (C[i])[(size_t) k].second; k = B[i][(size_t) k]; } return O;
}
} // namespace ba
