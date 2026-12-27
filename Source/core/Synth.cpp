#include "Synth.h"
namespace ba {
// ------------------------------------------------------------------ Wavetables: 10 Stufen zu 2048 Werten je Welle
struct Tafel { std::vector<float> d; Tafel() { d.assign ((size_t) wAnzahl * 10 * 2049, 0.f); for (int w = wDreieck; w < wAnzahl; ++w) for (int m = 0; m < 10; ++m) { float* t = &d[(size_t) (w * 10 + m) * 2049]; const int H = ba::mn (512, 1024 >> m); double mxx = 0; std::vector<double> x (2048, 0.); for (int h = 1; h <= H; ++h) { double a = 0, p = 0; harm (w, h, a, p); if (std::fabs (a) < 1e-5) continue; const double dw = 2 * kPi * h / 2048.; const double c = std::cos (dw), s = std::sin (dw); double re = std::sin (p), im = std::cos (p); for (int i = 0; i < 2048; ++i) { x[(size_t) i] += a * re; const double nr = re * c + im * s; im = im * c - re * s; re = nr; } } for (double v : x) mxx += v * v; const double g = .5 / std::sqrt (mxx / 2048 + 1e-12); for (int i = 0; i < 2048; ++i) t[i] = (float) (x[(size_t) i] * g); t[2048] = t[0]; } }
    static double form (double f, double c, double b) { const double z = (f - c) / b; return std::exp (-.5 * z * z); }
    static void harm (int w, int h, double& a, double& p)
    {
        Rng r ((uint64_t) (h * 97 + w * 7)); p = 0; const double f = h * 196.; switch (w) { case wDreieck: a = h % 2 ? 1. / (h * h) * ((h / 2) % 2 ? -1 : 1) : 0; break; case wSinus: a = h == 1; break; case wWeich: a = std::pow (.52, h - 1); p = h * .7; break; case wGlas: { static const double G[12] = { 1, .12, .42, .05, .30, .02, .22, .16, .03, .10, .02, .09 }; a = h <= 12 ? G[h - 1] : 0; p = h * 1.3; break; }
            case wAah: a = (form (f, 730, 160) + .62 * form (f, 1090, 170) + .34 * form (f, 2440, 260) + .16 * form (f, 3400, 380) + .30 * form (f, 220, 180)) / std::sqrt (h); p = r.u() * 6.28f; break; case wOoh: a = (form (f, 320, 120) + .42 * form (f, 800, 150) + .07 * form (f, 2240, 260) + .5 * form (f, 200, 120)) / std::sqrt (h); p = r.u() * 6.28f; break; case wHohl: a = h % 2 ? 1. / h : .06 / h; break; case wDigital: { static const int Z[10] = { 1, 2, 5, 7, 9, 12, 15, 16, 21, 27 }; for (int z : Z) if (z == h) a = 1. / std::pow (h, .55); p = r.u() * 6.28f; break; }
            case wOrgel: { a = h == 1 ? 1 : h == 2 ? .9 : h == 3 ? .75 : h == 4 ? .5 : h == 6 ? .30 : h == 8 ? .35 : h == 5 ? .16 : h == 10 ? .10 : h == 12 ? .08 : h == 16 ? .10 : 0; p = h * .9; break; } case wSaiten: a = 1. / h * (1 + .5 * form (f, 500, 200) + .8 * form (f, 1500, 500) + .5 * form (f, 3000, 700)) * (h > 40 ? 40. / h : 1); p = r.u() * 6.28f; break; case wGlocke: { a = h == 1 ? 1 : h == 3 ? .30 : h == 4 ? .55 : h == 9 ? .20 : h == 10 ? .26 : h == 17 ? .12 : 0; p = h; break; } default: a = 1. / h; }
    }
    float les (int w, int m, double ph) const { const float* t = &d[(size_t) (w * 10 + m) * 2049]; const double x = ph * 2048; const int i = (int) x; const float f = (float) (x - i); return t[i & 2047] + f * (t[(i & 2047) + 1] - t[i & 2047]); } };
static const Tafel& tafel() { static const Tafel t; return t; }
static inline float blep (double t, double dt) { if (t < dt) { const float x = (float) (t / dt); return x + x - x * x - 1; } if (t > 1 - dt) { const float x = (float) ((t - 1) / dt); return x * x + x + x + 1; } return 0; }
static inline float osz (int w, double ph, double dt, float pw, int mip, const Tafel& T) { if (w == wSaege) return .87f * ((float) (2 * ph - 1) - blep (ph, dt)); if (w == wPuls) { double q = ph + 1 - pw; if (q >= 1) q -= 1; return .5f * ((ph < pw ? 1.f : -1.f) + blep (ph, dt) - blep (q, dt)); } return T.les (w, mip, ph); }
void SynthMaschine::prepare (double fs, int) { sr = fs; V.assign (NV, {}); (void) tafel(); for (int i = iPad; i <= iPulse; ++i) (void) klaenge (i); for (auto& b : bus) { b = {}; for (auto& x : b.d) x.assign ((size_t) (fs * .06) + 64, 0.f); } for (float& l : letzte) l = 0; }
void SynthMaschine::still (int64_t uhr, bool hart, int inst) { for (auto& v : V) if (v.an && (inst < 0 || v.inst == inst)) { if (v.on >= uhr) v.an = false; else { v.aus = ba::mn (v.aus, uhr); v.stirbt = hart; } } }
void SynthMaschine::note (const Ev& e, double delay, double spb, const Settings& S, int64_t uhr)
{
    const int i = e.inst - iPad; if (i < 0 || i > 6) return; const auto& K = klaenge (e.inst); const Klang& k = K[(size_t) ba::mn ((int) K.size() - 1, ba::mx (0, S.klang[e.inst]))]; const int64_t on = uhr + (int64_t) ba::mx (0., delay + (e.dt + e.sp) * sr); float von = (float) e.note;
    if (k.mono) for (auto& v : V) if (v.an && v.inst == e.inst && v.aus > on - (int64_t) (.004 * sr)) { von = v.note; v.aus = on; v.hold = 0; v.stirbt = true; }
    SynV* w = nullptr; for (auto& v : V) if (! v.an) { w = &v; break; } if (! w) { int64_t al = INT64_MAX; for (auto& v : V) if (v.on < al) { al = v.on; w = &v; } }
    *w = SynV(); SynV& v = *w; v.an = true; v.inst = e.inst; v.note = e.note; v.k = &k; v.on = on; v.start = on; v.aus = on + (int64_t) (e.d * spb); v.vel = e.vel; v.r = Rng (e.rnd + (uint32_t) on); v.rnd = v.r.u(); v.lp = v.r.u(); v.note0 = k.gleit > 0 && (k.mono ? von != (float) e.note : letzte[i] > 0) ? (k.mono ? von : letzte[i]) : (float) e.note; letzte[i] = (float) e.note; for (auto& o : v.s.ph) for (double& p : o) p = v.r.u(); if (k.mono && e.inst == iSBass) { v.s.ph[0][0] = 0; v.subP = 0; } v.nb = e.nb; for (int q = 0; q < e.nb && q < 4; ++q) v.b[q] = e.b[q]; v.cent = v.r.n (k.drift);
}
void SynthMaschine::render (float* const* L, float* const* R, int n, double ppq, double bpm, bool play, const Settings& S, int64_t uhr, bool* da)
{
    const Tafel& T = tafel(); constexpr int BL = 16; for (int i = 0; i < 7; ++i) da[i] = false;
    for (auto& v : V)
    {
        if (! v.an || v.on >= uhr + n) continue; const Klang& k = *v.k; const int bi = v.inst - iPad; da[bi] = true; const float* mk = S.syn[v.inst]; const float farbe = (mk[0] - .5f) * 2, bew = mk[1] * 2, brt = mk[2] * 2, ein = std::pow (12.f, (mk[3] - .5f) * 2), ausk = std::pow (4.f, (mk[4] - .5f) * 2); const float A = k.a * ein, Dk = k.d * (ausk > 1 ? 1 : .5f + .5f * ausk), Rl = v.stirbt ? .012f : ba::mx (.006f, k.r * ausk);
        for (int pos = (int) ba::mx<int64_t> (0, v.on - uhr); pos < n && v.an;)
        {
            const int m = ba::mn (BL, n - pos); const int64_t t = uhr + pos; const float q = (float) ((double) (t - v.on) / sr), dt = (float) (m / sr); const bool los = t >= v.aus;
            auto hk = [&] (float& e, int& st, float a, float d, float s, float r) { if (los) { e *= std::exp (-dt / (r * .35f)); if (e < 1e-4f) e = 0; return; } if (st == 0) { e += dt / ba::mx (.0008f, a); if (e >= 1) { e = 1; st = 1; } } else e = s + (e - s) * std::exp (-dt / ba::mx (.002f, d * .4f)); };
            const float a0 = v.s.amp; hk (v.s.amp, v.s.as, A, Dk, k.s, Rl); const float a1 = v.s.amp; hk (v.s.fe, v.s.fst, k.fa * ein, k.fd, k.fs, ba::mx (.02f, Rl)); if (los && v.s.amp <= 0) { v.an = false; break; } v.s.fmE = k.fmS + (1 - k.fmS) * std::exp (-q / ba::mx (.003f, k.fmD)); 
            const float lf = std::sin (6.2831853f * (k.lr * (float) ((double) t / sr) + v.lp)), lf2 = std::sin (6.2831853f * (k.lr * .37f * (float) ((double) t / sr) + v.rnd)); float nt = (float) v.note; if (k.gleit > 0 && v.note0 != (float) v.note) nt = v.note + (v.note0 - v.note) * std::exp (-q / (k.gleit * .4f)); for (int b = 0; b < v.nb; ++b) nt += v.b[b].d * smooth ((q - v.b[b].t) / ba::mx (.002f, v.b[b].w)); const float vibr = k.vib * bew * smooth ((q - .25f) / .5f) * std::sin (6.2831853f * 5.4f * q + v.rnd * 6); if (k.pitchE != 0) nt += k.pitchE * std::exp (-q / k.pitchD);
            const float cents = v.cent + vibr + k.lp * bew * lf; const double f0 = 440. * std::pow (2., (nt - 69 + cents / 100.) / 12.); 
            float cut = k.cut * std::pow (2.f, k.key * (nt - 60) / 12.f + farbe * 2.2f + k.env * v.s.fe * (.55f + .6f * v.vel) + k.lc * bew * lf + (v.vel - .7f) * 1.2f); cut = clampf (cut, 24.f, (float) ba::mn (19000., sr * .46)); const float g = std::tan ((float) kPi * cut / (float) sr), kq = 2 - 1.92f * clampf (k.res, 0, .98f), h1 = 1 / (1 + g * (g + kq)); const float mo = clampf (.5f + .5f * (lf * .7f + lf2 * .3f) * ba::mn (1.f, bew), 0, 1) * k.lm;
            float bl[BL] {}, br[BL] {}; const double fmDt = f0 * k.fmR / sr; const float fmI = k.fm * v.s.fmE * (.4f + .8f * v.vel) * (1 + .7f * farbe);
            for (int o = 0; o < k.no; ++o)
            {
                const Osz& O = k.o[o]; const int N = O.n; const float lv = O.lev / std::sqrt ((float) N) * .5f; for (int u = 0; u < N; ++u)
                {
                    const float x = N > 1 ? 2.f * (float) u / (float) (N - 1) - 1 : 0; const float dc = O.det * brt * (x + .13f * x * x * x * ((u & 1) ? 1 : -1)); const double dp = f0 * std::pow (2., (O.semi + dc / 100.) / 12.) / sr; if (dp > .45) continue; const int mip = ba::mx (0, ba::mn (9, (int) std::ceil (std::log2 (dp * 2048.)))); const float pn = clampf (x * O.breit * brt * ((u & 1) ? 1.f : -1.f), -1, 1), gl = lv * std::sqrt (.5f * (1 - pn)) * 1.414f, gr = lv * std::sqrt (.5f * (1 + pn)) * 1.414f; double& ph = v.s.ph[o][u]; const float pw = clampf (k.pw + .22f * lf * bew * (O.w == wPuls ? k.lm + .3f : 0), .08f, .92f); double fp = v.fmP;
                    for (int i = 0; i < m; ++i) { double p = ph; if (fmI > .001f && o == 0) { p += fmI * .159f * std::sin (6.283185307 * fp); fp += fmDt; if (fp >= 1) fp -= 1; p -= std::floor (p); } float y = osz (O.w, p, dp, pw, mip, T); if (O.w2 >= 0) y += mo * (osz (O.w2, p, dp, pw, mip, T) - y); ph += dp; if (ph >= 1) ph -= 1; bl[i] += y * gl; br[i] += y * gr; }
                }
            }
            v.fmP += fmDt * m; v.fmP -= std::floor (v.fmP); if (k.sub > 0) { const double dp = f0 * .5 / sr; for (int i = 0; i < m; ++i) { const float y = k.sub * .6f * (float) std::sin (6.283185307 * v.subP); v.subP += dp * (v.inst == iSBass ? 2 : 1); if (v.subP >= 1) v.subP -= 1; bl[i] += y; br[i] += y; } } if (k.rausch > 0) for (int i = 0; i < m; ++i) { bl[i] += k.rausch * (v.r.u() - .5f); br[i] += k.rausch * (v.r.u() - .5f); }
            if (k.klick > 0 && q < .03f) for (int i = 0; i < m; ++i) { const float y = k.klick * (v.r.u() - .5f) * std::exp (-q / .004f); bl[i] += y; br[i] += y; } if (k.perc > 0 && q < 1.2f) { const double dp = f0 * 3 / sr; const float pe = k.perc * std::exp (-q / .20f); for (int i = 0; i < m; ++i) { const float y = pe * (float) std::sin (6.283185307 * v.pcP); v.pcP += dp; if (v.pcP >= 1) v.pcP -= 1; bl[i] += y; br[i] += y; } }
            const float dr = 1 + 5 * k.drive, trem = 1 - k.la * ba::mn (1.f, bew) * (.5f + .5f * lf); const float ve = .30f + .75f * v.vel; const float vz = v.inst == iOrg ? .85f : ve; const float g0 = a0 * vz * trem * k.gain, g1 = a1 * vz * trem * k.gain; auto& z = v.s.z; float* oL = L[bi] + pos; float* oR = R[bi] + pos;
            for (int i = 0; i < m; ++i)
            {
                float y[2] = { bl[i], br[i] }; for (int c = 0; c < 2; ++c) { float x = k.drive > 0 ? ftanh (y[c] * dr) / (1 + 2.2f * k.drive) : y[c]; { const float hp = (x - (kq + g) * z[c][0] - z[c][1]) * h1, bp = g * hp + z[c][0], lp = g * bp + z[c][1]; z[c][0] = g * hp + bp; z[c][1] = g * bp + lp; x = k.ft == 2 ? hp : k.ft == 3 ? bp * kq : lp; } if (k.ft == 0) { const float k2 = 1.6f, h2 = 1 / (1 + g * (g + k2)); const float hp = (x - (k2 + g) * z[c][2] - z[c][3]) * h2, bp = g * hp + z[c][2], lp = g * bp + z[c][3]; z[c][2] = g * hp + bp; z[c][3] = g * bp + lp; x = lp; } y[c] = x; }
                const float gg = g0 + (g1 - g0) * (float) i / (float) m; oL[i] += y[0] * gg; oR[i] += y[1] * gg;
            }
            pos += m;
        }
    }
    // ---------------- Effekte je Instrument: Bitreduktion, Chorus, Rotor, Pumpen im Takt
    const double sp = bpm / 60. / sr; for (int i = 0; i < 7; ++i)
    {
        auto& b = bus[i]; if (da[i]) b.ch = 1; else if ((b.ch -= (float) n / (float) sr) <= 0) continue; da[i] = true; const auto& K = klaenge (iPad + i); const Klang& k = K[(size_t) ba::mn ((int) K.size() - 1, ba::mx (0, S.klang[iPad + i]))]; float* l = L[i]; float* r = R[i]; const int N = (int) b.d[0].size(); const float cho = clampf (k.cho * S.syn[iPad + i][2] * 2, 0, 1), pump = clampf (k.pump + S.syn[iPad + i][5], 0, .95f), rot = k.rotor; b.rate += .00002f * (float) n * ((rot > 0 ? .9f + 5.8f * S.syn[iOrg][1] : .5f) - b.rate); const int cr = k.crush > 0 ? 1 + (int) (k.crush * 12 * sr / 48000) : 0;
        for (int s = 0; s < n; ++s)
        {
            float x = l[s], y = r[s]; if (cr) { if (++b.hz >= cr) { b.hz = 0; b.halt[0] = std::round (x * 96) / 96; b.halt[1] = std::round (y * 96) / 96; } x += (b.halt[0] - x) * ba::mn (1.f, k.crush * 2); y += (b.halt[1] - y) * ba::mn (1.f, k.crush * 2); }
            b.d[0][(size_t) b.w] = x; b.d[1][(size_t) b.w] = y; auto les = [&] (int c, float ms) { float p = (float) b.w - ms * .001f * (float) sr; if (p < 0) p += (float) N; const int j = (int) p; const float f = p - (float) j; const float u = b.d[c][(size_t) (j % N)]; return u + f * (b.d[c][(size_t) ((j + 1) % N)] - u); };
            if (rot > 0) { b.ph += b.rate / sr; if (b.ph >= 1) b.ph -= 1; b.rp += b.rate * .87 / sr; if (b.rp >= 1) b.rp -= 1; const float w = 6.2831853f * (float) b.ph, w2 = 6.2831853f * (float) b.rp; const float m0 = .5f * (x + y); (void) m0; b.z[0] += .09f * (m0 - b.z[0]); const float hl = les (0, 1.6f + .75f * std::sin (w)), hr = les (1, 1.6f + .75f * std::sin (w + 2.4f)); const float al = .66f + .34f * std::cos (w), ar = .66f + .34f * std::cos (w + 2.4f), bl_ = .85f + .15f * std::cos (w2); x += rot * ((hl - b.z[0]) * al + b.z[0] * bl_ - x); y += rot * ((hr - b.z[0]) * ar + b.z[0] * bl_ - y); }
            else if (cho > 0) { b.ph += .43 / sr; if (b.ph >= 1) b.ph -= 1; const float w = 6.2831853f * (float) b.ph; const float c1 = les (0, 9 + 3.2f * std::sin (w)), c2 = les (1, 11 + 3.6f * std::sin (w + 1.9f)), c3 = les (1, 15 + 2.7f * std::sin (w * 1 + 4.f)), c4 = les (0, 17 + 2.9f * std::sin (w + 5.3f)); x = x * (1 - .25f * cho) + cho * (.42f * c1 + .30f * c3); y = y * (1 - .25f * cho) + cho * (.42f * c2 + .30f * c4); }
            if (++b.w >= N) b.w = 0; if (pump > 0 && play) { const double p = ppq + s * sp; const float u = (float) (p - std::floor (p)); const float e = u < .02f ? 1 - u / .02f : smooth ((u - .02f) / .55f); const float g = 1 - pump * (1 - e); x *= g; y *= g; } l[s] = x; r[s] = y;
        }
    }
}
} // namespace ba
