#pragma once
// Hall, Echo, Federhall und saubere Ueberabtastung. Wird von Dsp.h eingebunden (braucht Rng, Biquad, Pole)
namespace ba
{
/** Halbband-Filter aus zwei Allpass-Ketten: verdoppelt oder halbiert die Abtastrate mit ueber 90 dB Sperrdaempfung. n = Zahl der Beiwerte, ueb = Breite des Uebergangs (Anteil der hoeheren Rate) */
template <int NC> struct Halb
{
    double c[NC] {}, x[NC] {}, y[NC] {};
    void set (double ueb)
    {
        double k = std::tan ((1 - ueb * 2) * kPi / 4); k *= k; const double kk = std::pow (1 - k * k, .25), e = .5 * (1 - kk) / (1 + kk), e4 = e * e * e * e, q = e * (1 + e4 * (2 + e4 * (15 + 150 * e4))); const int ord = NC * 2 + 1;
        for (int i = 0; i < NC; ++i)
        {
            const double w = (i + 1) * kPi / ord; double z = 0, n = .5; for (int j = 0; j < 12; ++j) z += (j & 1 ? -1 : 1) * std::pow (q, j * (j + 1)) * std::sin ((2 * j + 1) * w); for (int j = 1; j < 12; ++j) n += (j & 1 ? -1 : 1) * std::pow (q, j * j) * std::cos (2 * j * w);
            const double ww = z * std::pow (q, .25) / n, s = ww * ww, v = std::sqrt ((1 - s * k) * (1 - s / k)) / (1 + s); c[i] = (1 - v) / (1 + v);
        }
        reset();
    }
    void reset() { for (int i = 0; i < NC; ++i) x[i] = y[i] = 0; }
    inline void ketten (double& a, double& b) { for (int i = 0; i < NC; ++i) { double& s = i & 1 ? b : a; const double o = c[i] * (s - y[i]) + x[i]; x[i] = s; y[i] = o; s = o; } }
    inline void hoch (double in, double& o0, double& o1) { double a = in, b = in; ketten (a, b); o0 = a; o1 = b; }
    inline double runter (double i0, double i1) { double a = i1, b = i0; ketten (a, b); return .5 * (a + b); }
};
/** 2-, 4- oder 8-fach rauf, Kennlinie, wieder runter */
struct Mehrfach
{
    Halb<8> a1, b1; Halb<4> a2, b2; Halb<3> a3, b3; int st = 2;
    void set (int faktor) { st = faktor >= 8 ? 3 : faktor >= 4 ? 2 : 1; a1.set (.042); b1.set (.042); a2.set (.17); b2.set (.17); a3.set (.30); b3.set (.30); }
    int faktor() const { return 1 << st; }
    template <typename F> inline double eins (double x, F&& f) { double u, v; a1.hoch (x, u, v); if (st == 1) { u = f (u); v = f (v); } else { u = zwei (u, f); v = zwei (v, f); } return b1.runter (u, v); }
private:
    template <typename F> inline double zwei (double x, F&& f) { double u, v; a2.hoch (x, u, v); if (st == 2) { u = f (u); v = f (v); } else { u = drei (u, f); v = drei (v, f); } return b2.runter (u, v); }
    template <typename F> inline double drei (double x, F&& f) { double u, v; a3.hoch (x, u, v); u = f (u); v = f (v); return b3.runter (u, v); }
};
/** Verzoegerung mit weicher Zwischenlage (Hermite) */
struct Leitung
{
    std::vector<float> d; int m = 0, w = 0; void set (int n) { int z = 64; while (z < n + 8) z *= 2; d.assign ((size_t) z, 0.f); m = z - 1; w = 0; } void reset() { std::fill (d.begin(), d.end(), 0.f); }
    inline void rein (float x) { d[(size_t) w] = x; w = (w + 1) & m; }
    inline float ganz (int n) const { return d[(size_t) ((w - n) & m)]; }
    inline float lies (float n) const { const int i = (int) n; const float f = n - (float) i, a = ganz (i - 1), b = ganz (i), c = ganz (i + 1), e = ganz (i + 2); return b + .5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - e + f * (3 * (b - c) + e - a))); }
};
/** Raum: Vorverzoegerung, fruehe Reflexionen, Verwischer und 16 verschraenkte Leitungen mit eigenem Abfall fuer Tiefen, Mitten und Hoehen */
struct Hall
{
    struct Art { double t60, pre, lo, hi, gr, tief, hoch, frueh, pegel, mod; int keim; }; // Sekunden, Sekunden, Hz, Hz, Groesse, Abfall der Tiefen und Hoehen gegen die Mitten, Anteil frueher Reflexionen, Pegel, Bewegung
    static constexpr int N = 16; Leitung l[N], v, vr, df[2][4]; int n[N] {}, dn[2][4] {}, er[2][9] {}; float eg[2][9] {}, gT[N] {}, gH[N] {}, gM[N] {}, zt[N] {}, zh[N] {}, ct = 0, ch = 0, md = 6, tz = 0, fr = .3f, pg = 1; double ph[4] {}, in[4] {}; float lf[N] {}, ls[N] {}; int uhr = 0, still = 0, nachlauf = 0; Biquad h[2], t[2], er_[2]; double fs = 48000, t6 = 0; Art A {}; int vn = 1;
    void set (double r, const Art& q)
    {
        fs = r; A = q; Rng z ((uint64_t) q.keim); static const double T[N] = { .0293, .0331, .0367, .0401, .0439, .0473, .0509, .0547, .0583, .0619, .0661, .0697, .0743, .0787, .0829, .0877 };
        for (int k = 0; k < N; ++k) { n[k] = (int) (T[k] * q.gr * fs * z.u (.985f, 1.015f)) | 1; l[k].set (n[k] + 64); zt[k] = zh[k] = lf[k] = ls[k] = 0; }
        static const double D[2][4] = { { .00477, .00359, .01273, .00931 }, { .00511, .00331, .01207, .00987 } }; const double dg = std::min (1.7, .55 + .85 * q.gr); for (int c = 0; c < 2; ++c) for (int k = 0; k < 4; ++k) { dn[c][k] = (int) (D[c][k] * dg * fs); df[c][k].set (dn[c][k] + 32); }
        for (int c = 0; c < 2; ++c) for (int k = 0; k < 9; ++k) { const double s = (.0043 + .0072 * k + .0011 * k * k * .35) * q.gr * z.u (.86f, 1.14f); er[c][k] = (int) (s * fs) + 1; eg[c][k] = (z.p (.5f) ? 1.f : -1.f) * (float) (std::exp (-s / (.028 * q.gr)) * .55); }
        vn = std::max (1, (int) (q.pre * fs)); v.set (vn + (int) (fs * .16 * q.gr) + 64); vr.set (vn + (int) (fs * .16 * q.gr) + 64);
        for (int c = 0; c < 2; ++c) { h[c].set (Biquad::HP, fs, q.lo, .707); t[c].set (Biquad::LP, fs, std::min (q.hi, 18000.), .6); er_[c].set (Biquad::LP, fs, std::min (q.hi * .9, 16000.), .6); h[c].reset(); t[c].reset(); er_[c].reset(); }
        ct = (float) (1 - std::exp (-2 * kPi * 230 / fs)); ch = (float) (1 - std::exp (-2 * kPi * 4200 / fs)); md = (float) (q.mod * fs / 48000); fr = (float) q.frueh; pg = (float) q.pegel; static const double F[4] = { .31, .47, .71, .23 }; for (int k = 0; k < 4; ++k) { in[k] = 2 * kPi * F[k] * 32 / fs; ph[k] = z.u() * 6.28; }
        t6 = 0; zeit (q.t60); uhr = 0; still = 0; nachlauf = 0;
    }
    /** Nachhallzeit, auch im laufenden Betrieb */
    void zeit (double s) { if (std::fabs (s - t6) < .004) return; t6 = s; const double ga = std::pow (s, -.42); tz = (float) ga; for (int k = 0; k < N; ++k) { auto g = [&] (double x) { return (float) std::pow (10, -3. * n[k] / (std::max (.05, x) * fs)); }; gM[k] = g (s); gT[k] = g (s * A.tief); gH[k] = g (s * A.hoch); } }
    inline void operator() (float L, float R, float& oL, float& oR)
    {
        if (std::fabs (L) + std::fabs (R) > 1e-7f) still = (int) (fs * std::max (1., t6 * 1.6)); else if (still > 0) --still; if (still <= 0) { oL = oR = 0; return; }
        if ((uhr++ & 31) == 0) { float s[8]; for (int k = 0; k < 4; ++k) { ph[k] += in[k]; if (ph[k] > 6.283185307) ph[k] -= 6.283185307; s[k] = (float) std::sin (ph[k]); s[k + 4] = (float) std::cos (ph[k]); } for (int k = 0; k < N; ++k) ls[k] = (md * s[k & 7] * (k & 8 ? -1.f : 1.f) - lf[k]) / 32; }
        v.rein ((float) h[0] (L)); vr.rein ((float) h[1] (R)); float e0 = 0, e1 = 0; for (int k = 0; k < 9; ++k) { e0 += eg[0][k] * (k & 1 ? vr : v).ganz (vn + er[0][k]); e1 += eg[1][k] * (k & 1 ? v : vr).ganz (vn + er[1][k]); } e0 = (float) er_[0] (e0); e1 = (float) er_[1] (e1);
        float x[2] = { (float) t[0] (v.ganz (vn)), (float) t[1] (vr.ganz (vn)) }; for (int c = 0; c < 2; ++c) for (int k = 0; k < 4; ++k) { const float g = k < 2 ? .70f : .58f, d = df[c][k].lies ((float) dn[c][k] + (k > 1 ? .35f * lf[(c * 5 + k) & 15] + 6 : 6)), u = x[c] - g * d; df[c][k].rein (u); x[c] = d + g * u; }
        float a[N]; for (int k = 0; k < N; ++k) { lf[k] += ls[k]; const float y = l[k].lies ((float) n[k] + 16 + lf[k]); /* drei Baender mit eigenem Abfall */ zt[k] += ct * (y - zt[k]); zh[k] += ch * (y - zh[k]); a[k] = gT[k] * zt[k] + gM[k] * (zh[k] - zt[k]) + gH[k] * (y - zh[k]); }
        const float w0 = a[0] - a[3] + a[4] - a[7] + a[9] - a[10] + a[13] - a[14], w1 = a[1] - a[2] + a[5] - a[6] + a[8] - a[11] + a[12] - a[15];
        for (int s = 8; s; s >>= 1) for (int i = 0; i < N; i += s * 2) for (int j = i; j < i + s; ++j) { const float p = a[j], q = a[j + s]; a[j] = p + q; a[j + s] = p - q; }
        for (int k = 0; k < N; ++k) l[k].rein (.25f * a[k] + (k & 1 ? x[1] : x[0]) * ((k & 2) ? -.25f : .25f) + 1e-20f);
        oL = pg * (tz * w0 * .5f + fr * e0); oR = pg * (tz * w1 * .5f + fr * e1);
    }
    void reset() { for (auto& q : l) q.reset(); v.reset(); vr.reset(); for (auto& a : df) for (auto& q : a) q.reset(); for (int k = 0; k < N; ++k) zt[k] = zh[k] = 0; for (int c = 0; c < 2; ++c) { h[c].reset(); t[c].reset(); er_[c].reset(); } still = 0; }
};
/** Bandecho im Wechsel links und rechts: jede Wiederholung wird etwas dunkler, duenner und weicher. Zeitwechsel blenden ueber, statt zu leiern */
struct BandEcho
{
    Leitung a, b, dl, dr; Biquad h[2], t[2]; double fs = 48000; int ziel = 1, n0 = 1, n1 = 1; float bl = 1, fb = .38f; double p = 0, q = 1.3; int dn[2] {}; int still = 0;
    void set (double r) { fs = r; a.set ((int) (r * 2.3)); b.set ((int) (r * 2.3)); dn[0] = (int) (r * .0067); dn[1] = (int) (r * .0083); dl.set (dn[0] + 8); dr.set (dn[1] + 8); for (int c = 0; c < 2; ++c) { h[c].set (Biquad::HP, r, 170, .707); t[c].set (Biquad::LP, r, 4300, .62); h[c].reset(); t[c].reset(); } ziel = n0 = n1 = 1; bl = 1; still = 0; }
    void time (double r, double s) { const int n = std::max (1, std::min ((int) (r * 2.2), (int) (r * s))); if (std::abs (n - ziel) < 3) return; ziel = n; if (n1 == 1) { n0 = n1 = n; bl = 1; } }
    inline void operator() (float x, float& L, float& R)
    {
        if (std::fabs (x) > 1e-7f) still = (int) (fs * 14); else if (still > 0) --still; if (still <= 0) { L = R = 0; return; }
        if (bl >= 1 && ziel != n1) { n0 = n1; n1 = ziel; bl = 0; } p += 6.283185307 * .43 / fs; q += 6.283185307 * 1.9 / fs; if (p > 6.283185307) p -= 6.283185307; if (q > 6.283185307) q -= 6.283185307; const float wo = (float) ((std::sin (p) * 9 + std::sin (q) * 1.6) * fs / 48000) + 14;
        float y0 = a.lies ((float) n1 + wo), y1 = b.lies ((float) n1 + wo); if (bl < 1) { const float u = smooth (bl); y0 = y0 * u + (1 - u) * a.lies ((float) n0 + wo); y1 = y1 * u + (1 - u) * b.lies ((float) n0 + wo); bl += (float) (1 / (fs * .12)); }
        y0 = band ((float) t[0] (h[0] (y0))); y1 = band ((float) t[1] (h[1] (y1)));
        /* leichte Verwischung im Rueckweg, damit spaete Wiederholungen im Raum verschwinden */ const float d0 = dl.ganz (dn[0]), u0 = y1 - .45f * d0; dl.rein (u0); const float d1 = dr.ganz (dn[1]), u1 = y0 - .45f * d1; dr.rein (u1);
        a.rein (x + (d0 + .45f * u0) * fb + 1e-20f); b.rein (d1 + .45f * u1); L = y0 * .96f + y1 * .16f; R = y1 * .96f + y0 * .16f;
    }
    static inline float band (float x) { return (float) (ftanh (x * 1.3) / 1.3); }
    void reset() { a.reset(); b.reset(); dl.reset(); dr.reset(); for (int c = 0; c < 2; ++c) { h[c].reset(); t[c].reset(); } still = 0; }
};
/** Federhall: zwei Federn mit echter Dispersion. Tiefes kommt frueher an als Hohes, daher das typische "Tschuip" */
struct FederHall
{
    static constexpr int M = 72; std::vector<float> ap[2]; Leitung d[2]; Biquad lp[2][2], hp[2], tp[2]; int k = 5, w = 0; double fs = 48000, ph = 0;
    void set (double r) { fs = r; k = std::max (2, (int) std::lround (r / 2 / 4400)); for (int c = 0; c < 2; ++c) { ap[c].assign ((size_t) (M * k), 0.f); d[c].set ((int) (r * .08)); lp[c][0].set (Biquad::LP, r, 4100, .54); lp[c][1].set (Biquad::LP, r, 4100, 1.31); hp[c].set (Biquad::HP, r, 130, .707); tp[c].set (Biquad::PK, r, 1500, .6, 2.5); for (auto& x : lp[c]) x.reset(); hp[c].reset(); tp[c].reset(); } w = 0; }
    void operator() (float x, float& l, float& r)
    {
        static const float T[2] = { .0463f, .0389f }, G[2] = { .60f, .64f }; float o[2]; ph += 6.283185307 * .7 / fs; if (ph > 6.283185307) ph -= 6.283185307; for (int c = 0; c < 2; ++c)
        {
            const float zk = d[c].lies (T[c] * (float) fs + (float) std::sin (ph + c * 1.7) * 3 + 8); float q = (float) hp[c] (x + 1e-18f) - .64f * zk + 1e-18f; float* a = ap[c].data() + w * M; const float g = G[c]; for (int i = 0; i < M; ++i) { const float v = a[i] + g * q; a[i] = q - g * v; q = v; }
            q = (float) lp[c][1] (lp[c][0] (q)); if (! endlich (q)) { q = 0; std::fill (ap[c].begin(), ap[c].end(), 0.f); d[c].reset(); for (auto& f : lp[c]) f.reset(); } d[c].rein (q); o[c] = (float) tp[c] (zk);
        }
        if (++w >= k) w = 0; l = o[0] * .82f + o[1] * .28f; r = o[1] * .82f + o[0] * .28f;
    }
};
}
