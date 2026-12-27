#include "Puls.h"
namespace ba {
// osz 0 Saegen 1 Pulswellen 2 FM-Knurren 3 Vokal 4 digital; art der Verzerrung 0 warm 1 hart 2 gefaltet; obenArt 0 Tick 1 Metall 2 Funkeln
const std::vector<PKlang>& pulsKlaenge()
{
    static const std::vector<PKlang> K = {
        { "Neon-Puls",         0, 11, 3, .4f, 1, .46f, 0, 620, 3.1f, .38f, .15f, .12f, .85f, .42f, 1, .55f, .11f, .75f, 0, 1.047f },
        { "Rostpuls",          2, 14, 2, 2.6f, 1.5f, .82f, 2, 780, 2.5f, .30f, .13f, .22f, .80f, .38f, 0, .60f, .09f, .70f, .10f, 0.702f },
        { "Stahlgitter",       1, 9, 3, 1.2f, 3, .74f, 1, 900, 2.4f, .42f, .11f, .16f, .75f, .60f, 1, .75f, .17f, .85f, 0, 0.803f },
        { "Glasfaser",         4, 7, 2, 2.2f, 3.5f, .34f, 0, 1500, 1.9f, .22f, .12f, .08f, .60f, .60f, 2, .65f, .13f, 1, 0, 0.691f },
        { "Digitalregen",      4, 6, 2, 3.4f, 5, .42f, 1, 1900, 1.6f, .25f, .09f, .05f, .55f, .75f, 2, .80f, .21f, 1, .16f, 0.567f },
        { "Vocoder-Puls",      3, 12, 3, .6f, 1, .52f, 0, 1100, 2.0f, .50f, .15f, .30f, .75f, .35f, 0, .70f, .15f, .80f, 0, 0.895f },
        { "Arena-Säge",        0, 21, 7, .2f, 1, .44f, 0, 1500, 2.2f, .18f, .19f, .34f, .80f, .45f, 0, .45f, .08f, 1, 0, 0.926f },
        { "Herzmaschine",      2, 6, 1, 1.4f, .5f, .40f, 0, 300, 2.6f, .35f, .16f, .06f, 1.f, .22f, 0, .40f, .06f, .45f, 0, 1.118f },
        { "Schwarzer Motor",   2, 10, 2, 3.2f, .5f, .90f, 2, 420, 3.0f, .45f, .12f, .20f, .95f, .30f, 1, .70f, .07f, .60f, 0, 0.888f },
        { "Säure-Puls",        0, 0, 1, .3f, 1, .66f, 1, 330, 3.9f, .86f, .13f, .06f, .70f, .30f, 0, .45f, .05f, .40f, 0, 1.051f },
        { "Glitch",            4, 9, 2, 4.2f, 2.5f, .70f, 1, 1700, 1.4f, .30f, .06f, .10f, .60f, .90f, 2, .95f, .9f, .95f, .34f, 0.716f },
        { "Synthwave-Motor",   0, 7, 2, .1f, 1, .26f, 0, 560, 2.7f, .30f, .17f, .12f, .85f, .26f, 0, .40f, .07f, .65f, 0, 1.249f },
        { "Gebrochenes Herz",  3, 9, 3, 1.0f, 2, .30f, 0, 900, 1.8f, .24f, .22f, .14f, .60f, .46f, 2, .60f, .10f, 1, .05f, 1.016f },
        { "Rave-Hammer",       0, 26, 5, 1.6f, 1, .86f, 1, 1200, 2.4f, .26f, .11f, .24f, .85f, .55f, 1, .55f, .12f, .90f, 0, 0.842f } };
    return K;
}
static inline float saeg (double p, double d) { float y = (float) (2 * p - 1); if (p < d) { const float x = (float) (p / d); y -= x + x - x * x - 1; } else if (p > 1 - d) { const float x = (float) ((p - 1) / d); y -= x * x + x + x + 1; } return y; }
static inline float zerr (float x, int art, float g)
{
    x *= g; if (art == 0) return ftanh (x + .12f * x * x); if (art == 1) { const float y = ftanh (x * 1.6f); return y * (1.25f - .25f * y * y); } const float y = std::sin (1.15f * x + .25f * std::sin (2.3f * x)); return .82f * y + .18f * ftanh (x);
}
void PulsMaschine::prepare (double fs) { sr = fs; V.assign (NV, {}); for (auto& d : dl) d.assign ((size_t) (fs * .05) + 16, 0.f); for (auto& a : ap) for (float& x : a) x = 0; for (int c = 0; c < 2; ++c) { rueck[c] = 0; for (int i = 0; i < 2; ++i) dc[c][i] = hp[c][i] = 0; } env = rest = 0; dw = 0; }
void PulsMaschine::still (int64_t uhr, bool hart) { for (auto& v : V) if (v.an) { if (v.on >= uhr) v.an = false; else { v.aus = ba::mn (v.aus, uhr); v.stirbt = hart; } } }
void PulsMaschine::note (const Ev& e, double delay, double spb, const Settings& S, int64_t uhr)
{
    auto& K = pulsKlaenge(); const int64_t on = uhr + (int64_t) ba::mx (0., delay + e.dt * sr); St* w = nullptr; int64_t al = INT64_MAX; for (auto& v : V) if (! v.an) { w = &v; break; } if (! w) for (auto& v : V) if (v.on < al) { al = v.on; w = &v; }
    *w = St(); St& v = *w; v.an = true; v.on = on; v.aus = on + (int64_t) (e.d * spb * (.45 + 1.1 * S.syn[iPulse][4])); v.vel = e.vel; v.note = e.note; v.ton = e.tone; v.pan = e.pan; v.akkord = e.art == 1; v.hoch = e.art == 2 ? 0.f : 1.f; v.k = &K[(size_t) ba::mn ((int) K.size() - 1, ba::mx (0, S.klang[iPulse]))]; v.r = Rng (e.rnd + (uint32_t) (e.t * 96)); for (double& p : v.p) p = v.r.u(); v.halt = v.r.u();
}
bool PulsMaschine::render (float* L, float* R, int n, double ppq, double bpm, bool play, const Settings& S, int64_t uhr)
{
    bool da = false; for (auto& v : V) da |= v.an && v.on < uhr + n; if (! da && rest <= 0) return false; if (da) rest = .25f; else rest -= (float) n / (float) sr;
    const float* mk = S.syn[iPulse]; const float fil = (mk[0] - .5f) * 2, bew = mk[1] * 2, brt = mk[2] * 2, drk = (mk[3] - .5f) * 2; const PKlang& K = pulsKlaenge()[(size_t) ba::mn ((int) pulsKlaenge().size() - 1, ba::mx (0, S.klang[iPulse]))]; constexpr int BL = 16; static thread_local float ml[8192], mr[8192], sb[8192]; const int N = ba::mn (n, 8192); std::fill (ml, ml + N, 0.f); std::fill (mr, mr + N, 0.f); std::fill (sb, sb + N, 0.f); const float inv = (float) (1. / sr);
    for (auto& v : V)
    {
        if (! v.an || v.on >= uhr + N) continue; const PKlang& k = *v.k; const double f0 = 440. * std::pow (2., (v.note - 69) / 12.); const float dre = clampf (k.dreck + .42f * drk + .10f * v.ton, .02f, 1.25f), g = std::pow (14.f, dre) * (v.akkord ? .55f : 1.f), ak = v.vel;
        for (int pos = (int) ba::mx<int64_t> (0, v.on - uhr); pos < N && v.an;)
        {
            const int m = ba::mn (BL, N - pos); const int64_t t = uhr + pos; const float q = (float) ((double) (t - v.on) * inv), dt = (float) m * inv; const bool los = t >= v.aus; const float a0 = v.amp; if (los) { v.amp *= std::exp (-dt / (v.stirbt ? .003f : .010f)); if (v.amp < 2e-4f) { v.an = false; break; } } else if (q < .0012f) v.amp = ba::mn (1.f, v.amp + dt / .0011f); else { const float z = k.sus + (1 - k.sus) * std::exp (-q / (k.dec * (.7f + 1.f * mk[4]))); v.amp += (z - v.amp) * ba::mn (1.f, dt / .0025f); } const float a1 = v.amp;
            // Tonhoehe schlaegt am Anfang kurz von oben ein, das gibt den Punch
            const float pf = 1 + .55f * std::exp (-q / .0065f); const double fr = f0 * pf; const float fe = std::exp (-q / (k.dec * .62f)); const float cut = clampf (k.cut * std::pow (2.f, fil * 2.4f + k.env * fe * (.45f + .75f * ak) + 1.5f * v.ton + .35f * (v.note - 40) / 12.f), 60.f, (float) ba::mn (16000., sr * .42)); const float fg = std::tan ((float) kPi * cut * inv), kq = 2 - 1.86f * clampf (k.res, 0, .97f), h1 = 1 / (1 + fg * (fg + kq)), h2 = 1 / (1 + fg * (fg + 1.5f));
            const double f2 = fr * 2, dsub = fr * inv; const float fi = k.fm * (.25f + .75f * fe) * (.6f + .7f * ak) * (1 + .35f * drk); const float tz = v.hoch * k.oben * (.55f + .9f * ba::mx (0.f, v.ton + .35f)) * std::exp (-q / (k.obenArt == 0 ? .018f : k.obenArt == 1 ? .045f : .070f));
            for (int i = 0; i < m; ++i)
            {
                const int o = pos + i; const float am = a0 + (a1 - a0) * (float) i / (float) m; v.fm += f2 * k.fmR * inv; if (v.fm >= 1) v.fm -= 1; const float mo = fi * .159f * (float) std::sin (6.283185307 * v.fm); float xl = 0, xr = 0;
                for (int u = 0; u < k.n; ++u)
                {
                    const float x = k.n > 1 ? 2.f * (float) u / (float) (k.n - 1) - 1 : 0; const double d = f2 * (1 + x * k.det * .000578) * inv; double& p = v.p[u]; p += d; if (p >= 1) p -= 1; double pp = p + mo; pp -= std::floor (pp); float y; switch (k.osz) { case 0: y = saeg (pp, d); break; case 1: { double pq = pp + .5 + .2 * std::sin (6.283 * (.23 * q + v.halt)); pq -= std::floor (pq); y = .8f * (saeg (pp, d) - saeg (pq, d)); break; } case 2: y = (float) (std::sin (6.283185307 * pp) + .5 * std::sin (12.566370614 * pp + 2.2 * mo)); break; case 3: { const float s1 = saeg (pp, d); y = .55f * s1 + .6f * (float) std::sin (6.283185307 * pp * 3) + .35f * (float) std::sin (6.283185307 * pp * 5); break; } default: y = (float) (std::sin (6.283185307 * pp) + .6 * std::sin (6.283185307 * pp * 3) + .45 * std::sin (6.283185307 * pp * 7)); } xl += y * (1 - .7f * x); xr += y * (1 + .7f * x);
                }
                const float nn = 1 / std::sqrt ((float) k.n); float y[2] = { xl * nn * .6f, xr * nn * .6f };
                for (int c = 0; c < 2; ++c)
                {
                    auto& z = v.z[c]; { const float hh = (y[c] - (kq + fg) * z[0] - z[1]) * h1, bp = fg * hh + z[0], lp = fg * bp + z[1]; z[0] = fg * hh + bp; z[1] = fg * bp + lp; y[c] = lp; } { const float hh = (y[c] - (1.5f + fg) * z[2] - z[3]) * h2, bp = fg * hh + z[2], lp = fg * bp + z[3]; z[2] = fg * hh + bp; z[3] = fg * bp + lp; y[c] = lp; }
                    // vor der Verzerrung Bass raus, doppelte Rate gegen Spiegelungen
                    z[4] += .018f * (y[c] - z[4]); const float w = y[c] - .75f * z[4], h = .5f * (w + v.alt[c]); v.alt[c] = w; y[c] = .5f * (zerr (h, k.art, g) + zerr (w, k.art, g)) / (.6f + .55f * std::sqrt (dre));
                }
                float top = 0; if (tz > .003f) { if (k.obenArt == 0) top = (v.r.u() - .5f) * 2; else if (k.obenArt == 1) { v.top += f0 * 27.3 * inv; v.top -= std::floor (v.top); top = (float) std::sin (6.283185307 * v.top + 2.6 * std::sin (6.283185307 * v.top * .382)) + (v.r.u() - .5f); } else { v.top += f0 * 32 * inv; v.top -= std::floor (v.top); top = (float) std::sin (6.283185307 * v.top) * ((int) (q * 90) % 2 ? .4f : 1.f) + .5f * (v.r.u() - .5f); } v.tz[0][0] += .32f * (top - v.tz[0][0]); top = (top - v.tz[0][0]) * tz; }
                v.sub += dsub; if (v.sub >= 1) v.sub -= 1; const float s = (float) std::sin (6.283185307 * v.sub), sub = ftanh (s * 1.5f) * .85f * k.tief * (v.akkord ? 0.f : 1.f);
                const float gg = am * (.35f + .75f * ak) * k.gain, pl = 1 - ba::mx (0.f, v.pan), pr = 1 + ba::mn (0.f, v.pan); sb[o] += sub * gg * .33f; ml[o] += (y[0] * .58f * (v.akkord ? .62f : 1.f) + top * 1.05f) * gg * pl; mr[o] += (y[1] * .58f * (v.akkord ? .62f : 1.f) + top * 1.05f) * gg * pr;
            }
            pos += m;
        }
    }
    // ---- ganze Spur: wandernde Kerben, kurze Verdopplung fuer die Breite, Bass bleibt in der Mitte
    const float tiefe = clampf (K.beweg * bew, 0, 1.6f), wd = clampf (K.breit * brt, 0, 1.4f), pump = clampf (.12f + S.syn[iPulse][5], 0, .95f); const double sp = bpm / 60. / sr; const int DN = (int) dl[0].size(); const int cr = K.crush > 0 ? 1 + (int) (K.crush * 10 * sr / 48000) : 0; const float hpA = (float) (1 - std::exp (-2 * kPi * 110 / sr)), hpS = (float) (1 - std::exp (-2 * kPi * 260 / sr)), shA = (float) (1 - std::exp (-2 * kPi * 2200 / sr));
    for (int s = 0; s < N; ++s)
    {
        lf[0] += K.tempo / sr; lf[1] += K.tempo * .617 / sr; for (double& x : lf) if (x >= 1) x -= 1; float x[2] = { ml[s], mr[s] }; if (cr) { if (++hz >= cr) { hz = 0; hl[0] = std::round (x[0] * 40) / 40; hl[1] = std::round (x[1] * 40) / 40; } const float cm = ba::mn (.8f, K.crush * 2.4f); for (int c = 0; c < 2; ++c) x[c] += (hl[c] - x[c]) * cm; }
        for (int c = 0; c < 2; ++c)
        {
            const double ph = lf[0] + (c ? .22 : 0), ph2 = lf[1] + (c ? .31 : 0); const float w = .5f + .34f * (float) std::sin (6.283185307 * ph) + .16f * (float) std::sin (6.283185307 * ph2 * 2); const float a = -.94f + 1.05f * w * w; float y = x[c] + rueck[c] * .42f * ba::mn (1.f, tiefe); for (int i = 0; i < 6; ++i) { const float aa = clampf (a + .05f * (float) i, -.98f, .6f), o = aa * y + ap[c][i]; ap[c][i] = y - aa * o; y = o; } rueck[c] = y; x[c] = x[c] * (1 - .32f * ba::mn (1.f, tiefe)) + y * .62f * tiefe * .8f; hp[c][0] += hpA * (x[c] - hp[c][0]); x[c] -= hp[c][0]; hp[c][1] += hpA * (x[c] - hp[c][1]); x[c] -= hp[c][1]; dc[c][0] += shA * (x[c] - dc[c][0]); x[c] += .85f * (x[c] - dc[c][0]);
        }
        dl[0][(size_t) dw] = x[0]; dl[1][(size_t) dw] = x[1]; auto les = [&] (int c, float ms) { int p = dw - (int) (ms * .001f * (float) sr); if (p < 0) p += DN; return dl[c][(size_t) p]; }; const float a = les (1, 11.3f), b = les (0, 14.7f); if (++dw >= DN) dw = 0; const float mi = .5f * (x[0] + x[1]), si0 = .5f * (x[0] - x[1]) * (.5f + .9f * wd) + .30f * wd * (a - b); dc[0][1] += hpS * (si0 - dc[0][1]); float si1 = si0 - dc[0][1]; dc[1][1] += hpS * (si1 - dc[1][1]); const float si = si1 - dc[1][1]; float l = mi + si + sb[s], r = mi - si + sb[s];
        l = ftanh (l * 1.25f) * .92f; r = ftanh (r * 1.25f) * .92f; if (play && pump > 0) { const double p = ppq + s * sp; const float u = (float) (p - std::floor (p)); const float e = u < .015f ? 1 - u / .015f : smooth ((u - .015f) / .42f); const float g = 1 - pump * (1 - e); l *= g; r *= g; } if (! endlich (l) || ! endlich (r)) { l = r = 0; for (auto& q : ap) for (float& z : q) z = 0; rueck[0] = rueck[1] = 0; } L[s] = l; R[s] = r;
    }
    return true;
}
} // namespace ba
