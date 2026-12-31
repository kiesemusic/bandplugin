// Session Director - DSP-Bausteine ohne Fremdabhaengigkeiten
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include <array>
#include <algorithm>
namespace ba {
// Kleinster/groesster Wert als Wert statt als Referenz: std::min/max mit Zwischenwerten ist der wahrscheinliche Grund fuer den Windows-Absturz in Planner::ch (Code unter ASan und Valgrind sauber)
template <class T> constexpr T mn (T a, T b) { return b < a ? b : a; }
template <class T> constexpr T mx (T a, T b) { return a < b ? b : a; }
constexpr double kPi = 3.14159265358979323846;
inline float db (float d) { return std::pow (10.0f, d / 20.0f); }
inline float clampf (float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
inline float smooth (float u) { u = clampf (u, 0, 1); return u * u * (3 - 2 * u); }

inline double ftanh (double x) { if (x > 4.9) return 1; if (x < -4.9) return -1; const double q = x * x; const double y = x * (135135. + q * (17325. + q * (378. + q))) / (135135. + q * (62370. + q * (3150. + q * 28.))); return y > 1 ? 1 : y < -1 ? -1 : y; }
inline bool endlich (float x) { uint32_t u; std::memcpy (&u, &x, 4); return (u & 0x7f800000u) != 0x7f800000u; }
struct Rng // deterministisch: gleicher Wurf klingt immer gleich
{
    uint64_t s;
    explicit Rng (uint64_t seed = 1) : s (seed * 0x9E3779B97F4A7C15ull + 0x1234567) { next(); next(); }
    uint64_t next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return s; }
    float u() { return (float) ((next() >> 40) & 0xFFFFFF) / 16777216.0f; }
    float u (float a, float b) { return a + (b - a) * u(); }
    int i (int n) { return n <= 1 ? 0 : (int) (u() * (float) n) % n; }
    float n (float sd = 1.f) { float a = 0; for (int k = 0; k < 6; ++k) a += u(); return (a - 3.f) * 1.4142f * sd; }
    bool p (float q) { return u() < q; }
};
inline uint64_t mix (uint64_t a, uint64_t b) { a ^= b + 0x9E3779B97F4A7C15ull + (a << 6) + (a >> 2); return a * 0xff51afd7ed558ccdull; }

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    enum T { LP, HP, PK, LS, HS };
    void set (T t, double fs, double f, double q, double g = 0)
    {
        f = ba::mn (f, fs * .47); const double A = std::pow (10, g / 40), w = 2 * kPi * f / fs, c = std::cos (w), s = std::sin (w), al = s / (2 * q), r = 2 * std::sqrt (A) * al; double B0, B1, B2, A0, A1, A2;
        switch (t)
        {
            case LP: B0 = (1 - c) / 2; B1 = 1 - c; B2 = B0; A0 = 1 + al; A1 = -2 * c; A2 = 1 - al; break;
            case HP: B0 = (1 + c) / 2; B1 = -(1 + c); B2 = B0; A0 = 1 + al; A1 = -2 * c; A2 = 1 - al; break;
            case PK: B0 = 1 + al * A; B1 = -2 * c; B2 = 1 - al * A; A0 = 1 + al / A; A1 = -2 * c; A2 = 1 - al / A; break;
            case LS: B0 = A * ((A + 1) - (A - 1) * c + r); B1 = 2 * A * ((A - 1) - (A + 1) * c); B2 = A * ((A + 1) - (A - 1) * c - r); A0 = (A + 1) + (A - 1) * c + r; A1 = -2 * ((A - 1) + (A + 1) * c); A2 = (A + 1) + (A - 1) * c - r; break;
            default: B0 = A * ((A + 1) + (A - 1) * c + r); B1 = -2 * A * ((A - 1) + (A + 1) * c); B2 = A * ((A + 1) + (A - 1) * c - r); A0 = (A + 1) - (A - 1) * c + r; A1 = 2 * ((A - 1) - (A + 1) * c); A2 = (A + 1) - (A - 1) * c - r;
        }
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
    /** Betrag bei f, einmal digital, einmal wie ein analoger EQ */
    double betrag (double fs, double f) const { const double w = 2 * kPi * f / fs, c = std::cos (w), s = std::sin (w), c2 = 2 * c * c - 1, s2 = 2 * s * c, n = sq (b0 + b1 * c + b2 * c2) + sq (b1 * s + b2 * s2), d = sq (1 + a1 * c + a2 * c2) + sq (a1 * s + a2 * s2); return std::sqrt (n / d); }
    static double sq (double x) { return x * x; }
    static double analog (T t, double f0, double q, double g, double f) { const double A = std::pow (10, g / 40), x = f / f0, x2 = x * x; if (t == PK) return std::sqrt ((sq (1 - x2) + sq (x * A / q)) / (sq (1 - x2) + sq (x / (A * q)))); const double m = sq (std::sqrt (A) / q * x), u = sq (A - x2) + m, v = sq (1 - A * x2) + m; return A * std::sqrt (t == LS ? u / v : v / u); }
    /** EQ ohne Stauchung unter der halben Abtastrate: Glocken und Kuhschwaenze behalten oben ihre analoge Form (nach Vicanek: Pole impulsinvariant, Zaehler an drei Frequenzen angepasst). Nimmt den besseren der beiden Entwuerfe */
    void genau (T t, double fs, double f, double q, double g)
    {
        set (t, fs, f, q, g); if (t < PK || g == 0) return; f = ba::mn (f, fs * .47); const double A = std::pow (10, g / 40), ze = t == PK ? 1 / (2 * A * q) : 1 / (2 * q), w = 2 * kPi * f / fs * (t == PK ? 1 : t == LS ? 1 / std::sqrt (A) : std::sqrt (A)); if (w > 2.8) return;
        Biquad n; n.a2 = std::exp (-2 * ze * w); n.a1 = -2 * std::exp (-ze * w) * (ze <= 1 ? std::cos (std::sqrt (1 - ze * ze) * w) : std::cosh (std::sqrt (ze * ze - 1) * w)); const double p1 = sq (std::sin (w / 2)), p0 = 1 - p1, p2 = 4 * p0 * p1, A0 = sq (1 + n.a1 + n.a2), A1 = sq (1 - n.a1 + n.a2), A2 = -4 * n.a2;
        const double B0 = A0 * sq (analog (t, f, q, g, 0)), B1 = A1 * sq (analog (t, f, q, g, fs / 2)), fw = w * fs / (2 * kPi), B2 = ((A0 * p0 + A1 * p1 + A2 * p2) * sq (analog (t, f, q, g, fw)) - B0 * p0 - B1 * p1) / p2, W = .5 * (std::sqrt (B0) + std::sqrt (B1)), r = W * W + B2; if (! (r >= 0)) return; n.b0 = .5 * (W + std::sqrt (r)); if (! (n.b0 > 1e-9)) return; n.b1 = .5 * (std::sqrt (B0) - std::sqrt (B1)); n.b2 = -B2 / (4 * n.b0);
        double e0 = 0, e1 = 0; for (double h : { 40., 200., 800., 2000., 4000., 7000., 10000., 13000., 16000., 19000. }) { if (h > fs * .45) break; const double z = analog (t, f, q, g, h); e0 = ba::mx (e0, std::fabs (std::log (betrag (fs, h) / z))); e1 = ba::mx (e1, std::fabs (std::log (n.betrag (fs, h) / z))); } if (e1 < e0) { b0 = n.b0; b1 = n.b1; b2 = n.b2; a1 = n.a1; a2 = n.a2; }
    }
    inline double operator() (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0; }
};
/** Filter fuer alles, was man waehrend des Spielens verstellt: neue Werte werden Abtastwert fuer Abtastwert eingeblendet (20 ms). Ein Sprung der Beiwerte wuerde knistern. Zwischenwerte zweier stabiler Filter sind immer stabil */
struct WeichQ
{
    Biquad q, z; double d[5] {}; int n = 0; bool da = false, neutral = true; double alt[5] { -1, 0, 0, 0, 0 };
    void set (Biquad::T t, double fs, double f, double gu, double g = 0, bool genau = false)
    {
        const double k[5] = { (double) t, fs, f, gu, g }; bool gleich = da; fein = genau; for (int i = 0; i < 5; ++i) { gleich &= k[i] == alt[i]; alt[i] = k[i]; } if (gleich) return;
        if (genau) z.genau (t, fs, f, gu, g); else z.set (t, fs, f, gu, g); if (g == 0 && t >= Biquad::PK) { if (neutral && da) return; z.b0 = 1; z.b1 = z.a1; z.b2 = z.a2; }
        const bool war = neutral; neutral = false; if (! da) { da = true; const double a = q.z1, b = q.z2; q = z; q.z1 = a; q.z2 = b; n = 0; neutral = g == 0 && t >= Biquad::PK; return; }
        if (war) { q = z; q.b0 = 1; q.b1 = q.a1; q.b2 = q.a2; q.z1 = q.z2 = 0; } n = ba::mx (1, (int) (fs * .02)); d[0] = (z.b0 - q.b0) / n; d[1] = (z.b1 - q.b1) / n; d[2] = (z.b2 - q.b2) / n; d[3] = (z.a1 - q.a1) / n; d[4] = (z.a2 - q.a2) / n;
    }
    inline double operator() (double x)
    {
        if (neutral) return x; if (n > 0) { q.b0 += d[0]; q.b1 += d[1]; q.b2 += d[2]; q.a1 += d[3]; q.a2 += d[4]; if (--n == 0) { q.b0 = z.b0; q.b1 = z.b1; q.b2 = z.b2; q.a1 = z.a1; q.a2 = z.a2; } }
        const double y = q (x); if (n == 0 && alt[4] == 0 && alt[0] >= Biquad::PK && std::fabs (q.z1) + std::fabs (q.z2) < 1e-7) { neutral = true; q.reset(); return x; } return y;
    }
    void reset() { q.reset(); } /** dieselbe Einstellung wie ein anderer */ void wie (const WeichQ& o) { if (o.da) set ((Biquad::T) (int) o.alt[0], o.alt[1], o.alt[2], o.alt[3], o.alt[4], o.fein); } bool fein = false;
};
struct Pole { float z = 0, a = 1; void set (double fs, double f) { a = (float) (1 - std::exp (-2 * kPi * f / fs)); } inline float lp (float x) { return z += a * (x - z); } void reset() { z = 0; } };

struct Fir // direkte Faltung, kurz genug fuer null Latenz
{
    std::vector<float> h, x; int n = 0, w = 0;
    void set (const std::vector<float>& ir) { n = (int) ir.size(); h.assign (ir.rbegin(), ir.rend()); x.assign ((size_t) (2 * ba::mx (1, n)), 0.f); w = 0; }
    inline float operator() (float v)
    {
        if (! n) return v;
        x[(size_t) w] = x[(size_t) (w + n)] = v; w = (w + 1) % n; const float* p = x.data() + w; const float* q = h.data(); float s0 = 0, s1 = 0, s2 = 0, s3 = 0; int i = 0;
        for (; i + 16 <= n; i += 16) { float a = 0, b = 0, c = 0, d = 0; for (int k = 0; k < 4; ++k) { a += p[i + k] * q[i + k]; b += p[i + 4 + k] * q[i + 4 + k]; c += p[i + 8 + k] * q[i + 8 + k]; d += p[i + 12 + k] * q[i + 12 + k]; } s0 += a; s1 += b; s2 += c; s3 += d; }
        for (; i < n; ++i) s0 += p[i] * q[i];
        return s0 + s1 + s2 + s3;
    }
    void reset() { std::fill (x.begin(), x.end(), 0.f); }
};

// Roehrenamp, streamend, 4-fach Oversampling
} // namespace ba
#include "Raum.h"
namespace ba
{
struct Amp
{
    double g = 1, ms = 1, th = 0, env = 0, gt = 0, sag = 0; int st = 2; Mehrfach vo, en; double sg = 2e-6, t12 = std::tanh (.12), t30 = std::tanh (.30), t18 = std::tanh (.18);
    Biquad hp, hp2, pre, plp, ba, mi, tr, ps, rs; Pole k1, k2, k3, l1, l2, l3;
    void set (double fs, const std::array<double, 12>& p)
    {
        vo.set (fs > 80000 ? 4 : 8); en.set (fs > 80000 ? 2 : 4); const double F = fs * vo.faktor(), F2 = fs * en.faktor(); /* sg: Anlauf der Endstufe */ sg = 8e-6 * 48000 / F2;
        hp.set (Biquad::HP, fs, p[1], .707); hp2.set (Biquad::HP, fs, p[1] * .8, .9); pre.set (Biquad::PK, fs, p[10], .55, p[2]); plp.set (Biquad::LP, fs, 7200, .707);
        k1.set (F, 38); k2.set (F, p[11]); k3.set (F, p[11] * .65); l1.set (F, 14000); l2.set (F, 9500); l3.set (F, 8500);
        ba.set (Biquad::LS, fs, 130, .7, p[3]); mi.set (Biquad::PK, fs, 620, .75, p[4]); tr.set (Biquad::HS, fs, 2600, .7, p[5]); ps.set (Biquad::HS, F2, 3800, .7, p[6]); rs.set (Biquad::PK, F2, 105, .9, p[6] * .4);
        g = std::pow (10, p[0] / 20); ms = std::pow (10, p[7] / 20); th = std::pow (10, p[8] / 20); st = (int) p[9];
    }
    inline float operator() (float in)
    {
        double x = in, a = std::fabs (x); env += (a > env ? .02 : .0006) * (a - env); const double t = env > th ? 1 : (env < th * .5 ? 0 : (env - th * .5) / (th * .5)); gt += (t > gt ? .01 : .0009) * (t - gt);
        x = plp (pre (hp2 (hp (x)))) * gt;
        double o = vo.eins (x, [this] (double v)
        {
            v = ftanh (v * g * .9 + .12) - t12; v -= k1.lp ((float) v); v = l1.lp ((float) v);
            if (st > 2) { v = t30 - ftanh (v * 3.6 + .30); v -= k2.lp ((float) v); v = l2.lp ((float) v); }
            if (st > 3) { v = ftanh (v * 3.2 + .18) - t18; v -= k3.lp ((float) v); v = l3.lp ((float) v); }
            return v;
        });
        o = tr (mi (ba (o))); const double r = en.eins (o, [this] (double v) { v = rs (ps (v)); sag += sg * (std::fabs (v) - sag); return ftanh (v * ms / (1 + .35 * sag * ms)) * .9; });
        return (float) r;
    }
};

struct Comp // weich, stereo gekoppelt
{
    float e = 0, thr = .1f, sl = .5f, a = .01f, r = .001f, mk = 1;
    void set (double fs, float schwelle, float ratio, float att, float rel, float make = 1.f) { thr = schwelle; sl = 1.f / ratio - 1.f; a = 1 - std::exp (-1.f / (float) (fs * att)); r = 1 - std::exp (-1.f / (float) (fs * rel)); mk = make; gc = 1 - std::exp (-1.f / (float) (fs * .008)); }
    /** weiches Knie, 6 dB breit: der Einsatz ist nicht zu hoeren */ inline float kennlinie (float q) const { if (q <= .7071f) return 1; if (q >= 1.4142f) return std::pow (q, sl); const float o = std::log (q) + .34657f; return std::exp (sl * o * o / 1.38629f); }
    float red = 1; inline float gain (float p) { e += (p > e ? a : r) * (p - e); const float g = kennlinie (e / thr); if (g < red) red = g; return g * mk; }
    /** fuer Toene: die Regelung laeuft ruhiger, der Ton bleibt sauber */ float gw = 1, gc = .003f; inline float ton (float p) { gw += gc * (gain (p) - gw); return gw; }
};
/** Glue: haelt den Mix zusammen, ohne zu pumpen. Die Grundregelung folgt langsam der mittleren Lautheit, nur ein kleiner Rest reagiert schnell. Der Bass zieht kaum an der Regelung, weiches Knie, in Pausen bleibt sie stehen */
struct Glue
{
    float thr = -12, ra = 0, mk = 1, red = 1, sl = 0, fa = 0, aS = 0, rS = 0, aF = 0, rF = 0, hz[2] {}, hc = 0, me = 1e-9f, mc = .001f;
    void prepare (double fs) { auto c = [&] (double t) { return (float) (1 - std::exp (-1. / (fs * t))); }; aS = c (.12); rS = c (1.4); aF = c (.012); rF = c (.16); hc = (float) (1 - std::exp (-2 * kPi * 110 / fs)); mc = c (.012); sl = fa = 0; me = 1e-9f; hz[0] = hz[1] = 0; }
    void set (float k) { thr = 20 * std::log10 (.5f * std::pow (.28f, k)); ra = 1 - 1 / (1 + 2.4f * k); mk = std::pow (1.55f, k); }
    static float knie (float o) { return o <= -5 ? 0 : o >= 5 ? o : (o + 5) * (o + 5) / 20; }
    float gain (float L, float R)
    {
        hz[0] += hc * (L - hz[0]); hz[1] += hc * (R - hz[1]); const float a = L - .8f * hz[0], b = R - .8f * hz[1]; me += mc * (ba::mx (a * a, b * b) - me); const float x = 4.343f * std::log (me + 1e-12f) + 3, z = ra * knie (x - thr);
        if (x > thr - 24) sl += (z > sl ? aS : rS) * (z - sl); const float f = ba::mx (0.f, z - sl) * .3f; fa += (f > fa ? aF : rF) * (f - fa); const float g = std::exp (-.11513f * (sl + fa)); if (g < red) red = g; return g * mk;
    }
};
/** Spitzenbegrenzer mit 1,5 ms Vorausschau statt Verzerrung: sieht die Spitze kommen und nimmt sie weich weg. Kurze Spitzen erholen sich schnell, dauernd Lautes langsam */
struct Grenze
{
    static constexpr float C = .94f; int la = 72, w = 0, hn = 0, hv = 0; std::vector<float> dl, dr, box; std::vector<std::pair<int, float>> q; int64_t t = 0; double su = 0; float s1 = 0, s2 = 0, r1 = 0, r2 = 0, a2 = 0;
    void prepare (double fs) { la = ba::mx (8, (int) (fs * .0015)); dl.assign ((size_t) la, 0.f); dr = dl; box = dl; q.assign ((size_t) la + 2, {}); hv = hn = w = 0; t = 0; su = 0; s1 = s2 = 0; auto c = [&] (double z) { return (float) (1 - std::exp (-1. / (fs * z))); }; r1 = c (.045); r2 = c (.6); a2 = c (.09); }
    inline void operator() (float& L, float& R)
    {
        const float p = ba::mx (std::fabs (L), std::fabs (R)), d = p > C ? 1 - C / p : 0; const int m = (int) q.size(); while (hn > 0 && q[(size_t) ((hv + hn - 1) % m)].second <= d) --hn; q[(size_t) ((hv + hn) % m)] = { (int) (t & 0x3fffffff), d }; ++hn; while ((((int) (t & 0x3fffffff)) - q[(size_t) hv].first & 0x3fffffff) > la) { hv = (hv + 1) % m; --hn; }
        const float z = q[(size_t) hv].second; s2 += (z > s2 ? a2 : r2) * (z - s2); s1 = z > s1 ? z : ba::mx (ba::mx (z, s2 * .8f), s1 + r1 * (z - s1)); su += (double) s1 - box[(size_t) w]; box[(size_t) w] = s1; const float g = 1 - (float) (su / la); std::swap (L, dl[(size_t) w]); std::swap (R, dr[(size_t) w]); if (++w >= la) { w = 0; su = 0; for (float x : box) su += x; } ++t; if (g < 1) { L *= g; R *= g; }
    }
};
/** Kappt kurze Spitzen weich, wie es im Techno ueblich ist: nur bei viel Saettigung im Master (ueber 70 %). Die Schwelle folgt der mittleren Lautheit, dadurch klingt es bei jeder Master-Lautstaerke gleich. */
struct Kappe
{
    float q = 0, au = .001f, ab = .0001f, am = 0; void set (double fs) { au = 1 - std::exp (-1.f / (float) (fs * .25)); ab = 1 - std::exp (-1.f / (float) (fs * 2.5)); }
    static float weich (float x, float T) { const float a = std::fabs (x), K = T * .62f; if (a <= K) return x; const float y = K + (T - K) * std::tanh ((a - K) / (T - K)); return x < 0 ? -y : y; }
    inline void operator() (float& L, float& R, float amt, float boden) { am += .002f * (amt - am); const float p = .5f * (L * L + R * R); q += (p > q ? au : ab) * (p - q); if (am < .002f) return; const float T = ba::mx (boden, std::sqrt (q) * db (15.f - 6.5f * am)); L = weich (L, T); R = weich (R, T); }
};
struct Druck // Dichte ohne Uebersteuern: hebt Leises und Mittleres an, die Spitze bleibt
{
    float pk = .05f, r = .9999f, am = 0; double u0[2] {}, F0[2] {}; void set (double fs) { r = std::exp (-1.f / (float) (fs * 1.2)); }
    /** Zusatz der Kennlinie und ihre Stammfunktion: der Mittelwert zwischen zwei Abtastwerten statt eines Punktes, dadurch entstehen kaum Spiegelfrequenzen */ static double zus (double u) { const double a = std::fabs (u), y = 1.55 * a * (1 - a) * (1 - .55 * a); return u < 0 ? -y : y; } static double stamm (double u) { const double a = std::fabs (u), q = a * a; return 1.55 * q * (.5 - 1.55 * a / 3 + .55 * q / 4); }
    inline void operator() (float& L, float& R, float amt) { am += .002f * (amt - am); const float p = ba::mx (std::fabs (L), std::fabs (R)); pk = p > pk ? p : ba::mx (1e-4f, pk * r); if (am < .002f) return; const float q = 1 / pk; auto f = [&] (float x, int c) { const double u = clampf (x * q, -1, 1), F = stamm (u), d = u - u0[c], z = std::fabs (d) > 1e-5 ? (F - F0[c]) / d : zus (.5 * (u + u0[c])); u0[c] = u; F0[c] = F; return pk * (float) (u + am * z); }; L = f (L, 0); R = f (R, 1); }
};
struct Dichte // wie Druck, aber glasklar: verstellt nur die Lautstaerke, nie die Wellenform. Fuer alles, was singt oder klingt
{
    float pk = .05f, r = .9999f, am = 0, h = 0, hr = .999f, e = 0, ec = .01f; void set (double fs) { r = std::exp (-1.f / (float) (fs * 1.2)); hr = std::exp (-1.f / (float) (fs * .12)); ec = 1 - std::exp (-1.f / (float) (fs * .02)); }
    inline void operator() (float& L, float& R, float amt) { am += .002f * (amt - am); const float p = ba::mx (std::fabs (L), std::fabs (R)); pk = p > pk ? p : ba::mx (1e-4f, pk * r); h = p > h ? p : h * hr; e += ec * (h - e); if (am < .002f) return; const float a = clampf (KA * e / pk, 0, 1), g = 1 + am * 1.55f * (1 - a) * (1 - a * .55f); L *= g; R *= g; }
    static constexpr float KA = .64f;
};
struct Transient // Attack-Regler: -1 weich .. +1 knackig
{
    float f = 0, l = 0, cf = .01f, cl = .001f, h = 0, hr = .999f; /** Toene: Spitze halten, sonst regelt der Regler jede einzelne Schwingung und das klirrt */ inline float ton (float p, float amt) { h = p > h ? p : h * hr; return gain (h, amt); } /** Schlaege: kurzes Halten, damit die Kick sauber bleibt und schnelle Folgen trotzdem jeden Anschlag zeigen */ float hs = .999f; inline float schlag (float p, float amt) { h = p > h ? p : h * hs; return gain (h, amt); } void set (double fs) { hr = std::exp (-1.f / (float) (fs * .10)); hs = std::exp (-1.f / (float) (fs * .016)); cf = 1 - std::exp (-1.f / (float) (fs * .0018)); cl = 1 - std::exp (-1.f / (float) (fs * .025)); }
    inline float gain (float p, float amt) { f += cf * (p - f); l += cl * (p - l); if (amt == 0.f) return 1.f; const float d = clampf (8.686f * std::log ((f + 1e-5f) / (l + 1e-5f)), 0.f, 12.f) * amt * .75f; return db (clampf (d, -7.f, 7.f)); }
};
struct DeHarsh // senkt 2,3-6 kHz nur, wenn es dort scharf wird
{
    Biquad h[2], l[2]; float eb = 0, ef = 0, ab = .01f, af = .01f, g = 1;
    void set (double fs) { for (int c = 0; c < 2; ++c) { h[c].set (Biquad::HP, fs, 2300, .6); l[c].set (Biquad::LP, fs, 6200, .6); } ab = 1 - std::exp (-1.f / (float) (fs * .009)); af = 1 - std::exp (-1.f / (float) (fs * .027)); }
    void operator() (float& L, float& R, float amt)
    {
        const float a = (float) l[0] (h[0] (L)), b = (float) l[1] (h[1] (R)); eb += ab * (.5f * (a * a + b * b) - eb); ef += af * (.5f * (L * L + R * R) - ef); if (amt <= 0) return;
        const float r = 4.343f * std::log ((eb + 1e-11f) / (ef + 1e-10f)), t = db (-clampf (r + 13.5f, 0, 14) * .75f * amt); g += .002f * (t - g); L -= a * (1 - g); R -= b * (1 - g);
    }
};
/** Betragsspektrum eines reellen Blocks (Zweierpotenz), Ergebnis in den ersten n/2 Werten */
inline void spektrumVon (std::vector<float>& x, int n)
{
    std::vector<float> im ((size_t) n, 0.f); for (int i = 1, j = 0; i < n; ++i) { int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (x[(size_t) i], x[(size_t) j]); }
    for (int l = 2; l <= n; l <<= 1) { const double a = -2 * kPi / l; const float wr = (float) std::cos (a), wi = (float) std::sin (a); for (int i = 0; i < n; i += l) { float cr = 1, ci = 0; for (int k = 0; k < l / 2; ++k) { const size_t p = (size_t) (i + k), q = p + (size_t) l / 2; const float r = x[q] * cr - im[q] * ci, m = x[q] * ci + im[q] * cr; x[q] = x[p] - r; im[q] = im[p] - m; x[p] += r; im[p] += m; const float t = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = t; } } }
    for (int i = 0; i < n / 2; ++i) x[(size_t) i] = std::sqrt (x[(size_t) i] * x[(size_t) i] + im[(size_t) i] * im[(size_t) i]);
}
} // namespace ba
