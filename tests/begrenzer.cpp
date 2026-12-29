#include "../Source/core/Dsp.h"
#include <cstdio>
#include <functional>
using namespace ba; const double fs = 48000;
static double thd (double f, std::function<float (float)> g, float a, float* mx) { std::vector<double> x; *mx = 0; for (int i = 0; i < 192000; ++i) { const float y = g (a * (float) sin (2 * kPi * f * i / fs)); if (i >= 96000) { x.push_back (y); *mx = std::max (*mx, fabsf (y)); } } auto A = [&] (double q) { double c = 0, s = 0; for (size_t i = 0; i < x.size(); ++i) { double w = 2 * kPi * q * i / fs, v = .5 - .5 * cos (2 * kPi * i / x.size()); c += v * x[i] * cos (w); s += v * x[i] * sin (w); } return c * c + s * s; }; double h = 0; for (int k = 2; k < 20; ++k) h += A (f * k); return 10 * log10 (h / A (f)); }
int main() { for (double f : { 41., 60., 110., 440. }) { Grenze g; g.prepare (fs); float m, n; double a = thd (f, [&] (float x) { float l = x, r = x; g (l, r); return l; }, 1.3f, &m), b = thd (f, [] (float x) { const float y = std::fabs (x); return y < .6f ? x : (x > 0 ? 1.f : -1.f) * (.6f + .38f * std::tanh ((y - .6f) / .38f)); }, 1.3f, &n); printf ("%4.0f Hz  Begrenzer Klirr %.1f dB (Spitze %.3f)   frueher %.1f dB (%.3f)\n", f, a, m, b, n); }
 // Impulstest: nie ueber der Grenze
 Grenze g; g.prepare (fs); Rng z (3); float m = 0; for (int i = 0; i < 480000; ++i) { float l = z.n (z.p (.001f) ? 3.f : .3f), r = l * .5f; g (l, r); m = std::max (m, fabsf (l)); } printf ("Rauschen mit Spitzen: hoechster Wert %.4f\n", m); }
