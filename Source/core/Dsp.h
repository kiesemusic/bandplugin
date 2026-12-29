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
    inline double operator() (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0; }
};
/** Filter fuer alles, was man waehrend des Spielens verstellt: neue Werte werden Abtastwert fuer Abtastwert eingeblendet (20 ms). Ein Sprung der Beiwerte wuerde knistern. Zwischenwerte zweier stabiler Filter sind immer stabil */
struct WeichQ
{
    Biquad q, z; double d[5] {}; int n = 0; bool da = false, neutral = true; double alt[5] { -1, 0, 0, 0, 0 };
    void set (Biquad::T t, double fs, double f, double gu, double g = 0)
    {
        const double k[5] = { (double) t, fs, f, gu, g }; bool gleich = da; for (int i = 0; i < 5; ++i) { gleich &= k[i] == alt[i]; alt[i] = k[i]; } if (gleich) return;
        z.set (t, fs, f, gu, g); if (g == 0 && t >= Biquad::PK) { if (neutral && da) return; z.b0 = 1; z.b1 = z.a1; z.b2 = z.a2; }
        const bool war = neutral; neutral = false; if (! da) { da = true; const double a = q.z1, b = q.z2; q = z; q.z1 = a; q.z2 = b; n = 0; neutral = g == 0 && t >= Biquad::PK; return; }
        if (war) { q = z; q.b0 = 1; q.b1 = q.a1; q.b2 = q.a2; q.z1 = q.z2 = 0; } n = ba::mx (1, (int) (fs * .02)); d[0] = (z.b0 - q.b0) / n; d[1] = (z.b1 - q.b1) / n; d[2] = (z.b2 - q.b2) / n; d[3] = (z.a1 - q.a1) / n; d[4] = (z.a2 - q.a2) / n;
    }
    inline double operator() (double x)
    {
        if (neutral) return x; if (n > 0) { q.b0 += d[0]; q.b1 += d[1]; q.b2 += d[2]; q.a1 += d[3]; q.a2 += d[4]; if (--n == 0) { q.b0 = z.b0; q.b1 = z.b1; q.b2 = z.b2; q.a1 = z.a1; q.a2 = z.a2; } }
        const double y = q (x); if (n == 0 && alt[4] == 0 && alt[0] >= Biquad::PK && std::fabs (q.z1) + std::fabs (q.z2) < 1e-7) { neutral = true; q.reset(); return x; } return y;
    }
    void reset() { q.reset(); } /** dieselbe Einstellung wie ein anderer */ void wie (const WeichQ& o) { if (o.da) set ((Biquad::T) (int) o.alt[0], o.alt[1], o.alt[2], o.alt[3], o.alt[4]); }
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
struct Amp
{
    double g = 1, ms = 1, th = 0, env = 0, gt = 0, sag = 0; int st = 2, OS = 4; double t12 = std::tanh (.12), t30 = std::tanh (.30), t18 = std::tanh (.18);
    Biquad hp, hp2, pre, plp, u1, u2, d1, d2, ba, mi, tr, ps, rs, v1, v2, w1, w2; Pole k1, k2, k3, l1, l2, l3;
    void set (double fs, const std::array<double, 12>& p)
    {
        OS = fs > 80000 ? 2 : 4; const double F = fs * OS; u1.set (Biquad::LP, F, fs * .44, .541); u2.set (Biquad::LP, F, fs * .44, 1.307); d1 = v1 = w1 = u1; d2 = v2 = w2 = u2;
        hp.set (Biquad::HP, fs, p[1], .707); hp2.set (Biquad::HP, fs, p[1] * .8, .9); pre.set (Biquad::PK, fs, p[10], .55, p[2]); plp.set (Biquad::LP, fs, 7200, .707);
        k1.set (F, 38); k2.set (F, p[11]); k3.set (F, p[11] * .65); l1.set (F, 14000); l2.set (F, 9500); l3.set (F, 8500);
        ba.set (Biquad::LS, fs, 130, .7, p[3]); mi.set (Biquad::PK, fs, 620, .75, p[4]); tr.set (Biquad::HS, fs, 2600, .7, p[5]); ps.set (Biquad::HS, F, 3800, .7, p[6]); rs.set (Biquad::PK, F, 105, .9, p[6] * .4);
        g = std::pow (10, p[0] / 20); ms = std::pow (10, p[7] / 20); th = std::pow (10, p[8] / 20); st = (int) p[9];
    }
    inline float operator() (float in)
    {
        double x = in, a = std::fabs (x); env += (a > env ? .02 : .0006) * (a - env); const double t = env > th ? 1 : (env < th * .5 ? 0 : (env - th * .5) / (th * .5)); gt += (t > gt ? .01 : .0009) * (t - gt);
        x = plp (pre (hp2 (hp (x)))) * gt; double y = 0, o = 0;
        for (int k = 0; k < OS; ++k)
        {
            double v = u2 (u1 (k ? 0 : x * OS)); v = ftanh (v * g * .9 + .12) - t12; v -= k1.lp ((float) v); v = l1.lp ((float) v);
            if (st > 2) { v = t30 - ftanh (v * 3.6 + .30); v -= k2.lp ((float) v); v = l2.lp ((float) v); }
            if (st > 3) { v = ftanh (v * 3.2 + .18) - t18; v -= k3.lp ((float) v); v = l3.lp ((float) v); }
            y = d2 (d1 (v)); if (k == 0) o = y;
        }
        o = tr (mi (ba (o))); double r = 0;
        for (int k = 0; k < OS; ++k) { double v = v2 (v1 (k ? 0 : o * OS)); v = rs (ps (v)); sag += 2e-6 * (std::fabs (v) - sag); v = ftanh (v * ms / (1 + .35 * sag * ms)) * .9; y = w2 (w1 (v)); if (k == 0) r = y; }
        return (float) r;
    }
};

struct Comp // weich, stereo gekoppelt
{
    float e = 0, thr = .1f, sl = .5f, a = .01f, r = .001f, mk = 1;
    void set (double fs, float schwelle, float ratio, float att, float rel, float make = 1.f) { thr = schwelle; sl = 1.f / ratio - 1.f; a = 1 - std::exp (-1.f / (float) (fs * att)); r = 1 - std::exp (-1.f / (float) (fs * rel)); mk = make; gc = 1 - std::exp (-1.f / (float) (fs * .008)); }
    float red = 1; inline float gain (float p) { e += (p > e ? a : r) * (p - e); const float g = e > thr ? std::pow (e / thr, sl) : 1.f; if (g < red) red = g; return g * mk; }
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
struct Druck // Dichte ohne Uebersteuern: hebt Leises und Mittleres an, die Spitze bleibt
{
    float pk = .05f, r = .9999f, am = 0; void set (double fs) { r = std::exp (-1.f / (float) (fs * 1.2)); }
    inline void operator() (float& L, float& R, float amt) { am += .002f * (amt - am); const float p = ba::mx (std::fabs (L), std::fabs (R)); pk = p > pk ? p : ba::mx (1e-4f, pk * r); if (am < .002f) return; const float q = 1 / pk; auto f = [&] (float x) { const float u = clampf (x * q, -1, 1), a = std::fabs (u); const float y = a * (1 + 1.55f * (1 - a) * (1 - a * .55f)); return pk * (u + am * ((u < 0 ? -y : y) - u)); }; L = f (L); R = f (R); }
};
struct Dichte // wie Druck, aber glasklar: verstellt nur die Lautstaerke, nie die Wellenform. Fuer alles, was singt oder klingt
{
    float pk = .05f, r = .9999f, am = 0, h = 0, hr = .999f, e = 0, ec = .01f; void set (double fs) { r = std::exp (-1.f / (float) (fs * 1.2)); hr = std::exp (-1.f / (float) (fs * .12)); ec = 1 - std::exp (-1.f / (float) (fs * .02)); }
    inline void operator() (float& L, float& R, float amt) { am += .002f * (amt - am); const float p = ba::mx (std::fabs (L), std::fabs (R)); pk = p > pk ? p : ba::mx (1e-4f, pk * r); h = p > h ? p : h * hr; e += ec * (h - e); if (am < .002f) return; const float a = clampf (KA * e / pk, 0, 1), g = 1 + am * 1.55f * (1 - a) * (1 - a * .55f); L *= g; R *= g; }
    static constexpr float KA = .64f;
};
struct Transient // Attack-Regler: -1 weich .. +1 knackig
{
    float f = 0, l = 0, cf = .01f, cl = .001f, h = 0, hr = .999f; /** Toene: Spitze halten, sonst regelt der Regler jede einzelne Schwingung und das klirrt */ inline float ton (float p, float amt) { h = p > h ? p : h * hr; return gain (h, amt); } void set (double fs) { hr = std::exp (-1.f / (float) (fs * .10)); cf = 1 - std::exp (-1.f / (float) (fs * .0018)); cl = 1 - std::exp (-1.f / (float) (fs * .025)); }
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
struct Reverb // FDN mit acht Linien, moduliert
{
    std::vector<float> d[8], pd; int n[8] {}, w[8] {}, pw = 0, pn = 1; float fb[8] {}, z[8] {}, lc[2] {}; double ph = 0, inc = 0; float dampC = .3f; Biquad in1, in2;
    void set (double fs, double t60, double pre, double lo, double hi, double size, int seed)
    {
        fsz = fs; t6 = t60; static const double T[8] = { .0297, .0371, .0411, .0437, .0533, .0617, .0683, .0797 }; Rng r ((uint64_t) seed);
        for (int k = 0; k < 8; ++k) { n[k] = (int) (T[k] * size * fs * r.u (.97f, 1.03f)); d[k].assign ((size_t) n[k] + 64, 0.f); w[k] = 0; fb[k] = (float) std::pow (10, -3.0 * n[k] / (t60 * fs)); z[k] = 0; }
        pn = ba::mx (1, (int) (pre * fs)); pd.assign ((size_t) pn, 0.f); pw = 0; inc = 2 * kPi * .35 / fs; dampC = (float) std::exp (-2 * kPi * hi / fs); in1.set (Biquad::HP, fs, lo, .707); in2.set (Biquad::LP, fs, ba::mn (hi * 1.6, 15000.0), .707);
    }
    inline void operator() (float L, float R, float& oL, float& oR)
    {
        float x = (float) in2 (in1 (.5f * (L + R))); std::swap (x, pd[(size_t) pw]); if (++pw >= pn) pw = 0; ph += inc; float o[8], s = 0; const float md = (float) std::sin (ph);
        for (int k = 0; k < 8; ++k) { const int len = n[k] + 32; const float off = 14.f + 12.f * ((k & 1) ? md : -md); float rp = (float) w[k] - (float) n[k] - off + (float) len * 2; int i = (int) rp; const float f = rp - (float) i; i %= len; const int j = (i + 1) % len; const float v = d[k][(size_t) i] * (1 - f) + d[k][(size_t) j] * f; z[k] = v + dampC * (z[k] - v); o[k] = z[k] * fb[k]; s += o[k]; }
        s *= .25f; const float sd = (L - R) * .25f;
        for (int k = 0; k < 8; ++k) { const int len = n[k] + 32; d[k][(size_t) w[k]] = o[k] - s + x * .35f + ((k & 1) ? sd : -sd) * .35f + 1e-20f; if (++w[k] >= len) w[k] = 0; }
        oL = .5f * (o[0] - o[2] + o[4] - o[6]); oR = .5f * (o[1] - o[3] + o[5] - o[7]);
    }
    /** Nachhallzeit im laufenden Betrieb aendern */ double fsz = 48000, t6 = 0; void zeit (double t) { if (std::fabs (t - t6) < .004) return; t6 = t; for (int k = 0; k < 8; ++k) fb[k] = (float) std::pow (10, -3.0 * n[k] / (t * fsz)); }
    void reset() { for (auto& q : d) std::fill (q.begin(), q.end(), 0.f); std::fill (pd.begin(), pd.end(), 0.f); for (float& q : z) q = 0; }
};
struct Echo // Ping-Pong, ducken uebernimmt der Kanal
{
    std::vector<float> a, b; int w = 0; Pole la, lb; float fb = .36f; int len = 1;
    void set (double fs) { a.assign ((size_t) (fs * 2.2), 0.f); b = a; la.set (fs, 3600); lb.set (fs, 3600); w = 0; }
    void time (double fs, double s) { len = ba::mx (1, ba::mn ((int) a.size() - 2, (int) (fs * s))); }
    inline void operator() (float x, float& L, float& R) { const int n = (int) a.size(), r = (w - len + n) % n; L = la.lp (a[(size_t) r]); R = lb.lp (b[(size_t) r]); a[(size_t) w] = x + R * fb; b[(size_t) w] = L; if (++w >= n) w = 0; }
    void reset() { std::fill (a.begin(), a.end(), 0.f); std::fill (b.begin(), b.end(), 0.f); }
};
/** Betragsspektrum eines reellen Blocks (Zweierpotenz), Ergebnis in den ersten n/2 Werten */
inline void spektrumVon (std::vector<float>& x, int n)
{
    std::vector<float> im ((size_t) n, 0.f); for (int i = 1, j = 0; i < n; ++i) { int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (x[(size_t) i], x[(size_t) j]); }
    for (int l = 2; l <= n; l <<= 1) { const double a = -2 * kPi / l; const float wr = (float) std::cos (a), wi = (float) std::sin (a); for (int i = 0; i < n; i += l) { float cr = 1, ci = 0; for (int k = 0; k < l / 2; ++k) { const size_t p = (size_t) (i + k), q = p + (size_t) l / 2; const float r = x[q] * cr - im[q] * ci, m = x[q] * ci + im[q] * cr; x[q] = x[p] - r; im[q] = im[p] - m; x[p] += r; im[p] += m; const float t = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = t; } } }
    for (int i = 0; i < n / 2; ++i) x[(size_t) i] = std::sqrt (x[(size_t) i] * x[(size_t) i] + im[(size_t) i] * im[(size_t) i]);
}
} // namespace ba
