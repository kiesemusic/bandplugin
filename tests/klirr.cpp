#include "../Source/core/Dsp.h"
#include <cstdio>
#include <vector>
#include <functional>
using namespace ba;
// Dreiklang C3 G3 E4, Rest nach Abzug der Eingangstoene
static double rest (std::vector<float> x, double fs) { size_t N = x.size() / 2, o = x.size() - N; double F[3] = { 130.8, 196.0, 329.6 }; std::vector<double> y (x.begin() + (long) o, x.end()); double ges = 0; for (double v : y) ges += v * v; for (int r = 0; r < 6; ++r) for (double f : F) { double a = 0, b = 0; for (size_t i = 0; i < N; ++i) { double w = 2 * kPi * f * i / fs; a += y[i] * cos (w); b += y[i] * sin (w); } a *= 2. / N; b *= 2. / N; for (size_t i = 0; i < N; ++i) { double w = 2 * kPi * f * i / fs; y[i] -= a * cos (w) + b * sin (w); } } double s = 0; for (double v : y) s += v * v; return 10 * log10 (s / ges + 1e-12); }
int main() { const double fs = 48000; auto t = [&] (const char* n, std::function<float (float)> f) { std::vector<float> y; for (int i = 0; i < 192000; ++i) { double w = 2 * kPi * i / fs; y.push_back (f (.15f * (float) (sin (w * 130.8) + sin (w * 196.0) + .8 * sin (w * 329.6)))); } printf ("%-22s Klirr %.1f dB\n", n, rest (y, fs)); };
 for (float q : { .26f, .5f, 1.f }) { Comp c; c.set (fs, .16f * std::pow (.25f, q), 1 + 4 * q, .008f, .14f, 1); char b[40]; sprintf (b, "Komp %.2f", q); t (b, [&] (float x) { return x * c.gain (std::fabs (x)); }); }
 { Comp m; m.set (fs, .5f * std::pow (.28f, .35f), 1 + 2.4f * .35f, .014f, .15f, 1); t ("Glue .35", [&] (float x) { return x * m.gain (std::fabs (x)); }); }
 for (float d : { .1f, .3f, .6f, 1.f }) { Druck D; D.set (fs); char b[40]; sprintf (b, "Fatness %.1f", d); t (b, [&] (float x) { float l = x, r = x; D (l, r, d); return l; }); }
 for (float a : { -.5f, .5f }) { Transient T; T.set (fs); t (a < 0 ? "Attack -.5" : "Attack +.5", [&] (float x) { return x * T.gain (std::fabs (x), a); }); }  printf ("NEU\n"); { for (float q : { .26f, 1.f }) { Comp c; c.set (fs, .16f * std::pow (.25f, q), 1 + 4 * q, .008f, .14f, 1); t ("Komp", [&] (float x) { return x * c.ton (std::fabs (x)); }); } }
 for (float d : { .3f, 1.f }) { Dichte D; D.set (fs); t ("Fatness", [&] (float x) { float l = x, r = x; D (l, r, d); return l; }); }
 for (float a : { -.5f, .5f }) { Transient T; T.set (fs); t ("Attack", [&] (float x) { return x * T.ton (std::fabs (x), a); }); }
 for (float a : { -15.f }) { WeichQ Q; Q.set (Biquad::HS, fs, 3000, .7, a); t ("EQ", [&] (float x) { return (float) Q (x); }); }
}
