#include <cstdio>
#include <vector>
#include <array>
#include <chrono>
#include <functional>
#include <string>
#include <cmath>
#include "../Source/core/Dsp.h"
using namespace ba; const double fs = 48000;
// Anteil neben den Obertoenen (Aliasing). f liegt genau auf einem Raster
static void alias (const char* n, double f0, float amp, std::function<float (float)> f) { const int N = 32768; const int bin = (int) std::lround (f0 * N / fs) | 1; std::vector<double> x; for (int i = 0; i < N * 2; ++i) { const float y = f (amp * (float) sin (2 * kPi * bin * i / N)); if (i >= N) x.push_back (y); }
 std::vector<double> re (N), im (N); for (int i = 0; i < N; ++i) { double w = .35875 - .48829 * cos (2 * kPi * i / N) + .14128 * cos (4 * kPi * i / N) - .01168 * cos (6 * kPi * i / N); re[i] = x[i] * w; }
 for (int i = 1, j = 0; i < N; ++i) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (re[i], re[j]); } for (int l = 2; l <= N; l <<= 1) for (int i = 0; i < N; i += l) for (int k = 0; k < l / 2; ++k) { double a = -2 * kPi * k / l, c = cos (a), s = sin (a), u = re[i + k + l / 2] * c - im[i + k + l / 2] * s, v = re[i + k + l / 2] * s + im[i + k + l / 2] * c; re[i + k + l / 2] = re[i + k] - u; im[i + k + l / 2] = im[i + k] - v; re[i + k] += u; im[i + k] += v; }
 double h = 0, r = 0; for (int k = 20; k < N * 18000 / 48000; ++k) { const double p = re[k] * re[k] + im[k] * im[k]; const int m = k % bin; (std::min (m, bin - m) < 6 ? h : r) += p; } printf ("%-26s %5.0f Hz  Aliasing %.1f dB  Pegel %.2f\n", n, f0, 10 * log10 (r / h + 1e-14), 10 * log10 (h) - 80); }
int main()
{
 std::array<double, 12> met { 61.8, 185, 13.3, 3.66, -11.8, 3.71, -2.77, 6.14, -64.5, 3, 1306, 86.6 };
 for (double f : { 220., 1000., 3000., 5000. }) { Amp a; a.set (fs, met); alias ("Metal-Amp", f, .02f, [&] (float x) { return a (x); }); }
 for (double f : { 200., 1000., 3000., 6000. }) { Druck d; d.set (fs); alias ("Fatness .5", f, .5f, [&] (float x) { float l = x, r = x; d (l, r, .5f); return l; }); }
 Amp a; a.set (fs, met); auto t = std::chrono::steady_clock::now(); float s = 0; for (int i = 0; i < 480000; ++i) s += a (.02f * sinf (i * .03f)); printf ("Amp CPU %.2f %% (%g)\n", std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count() * 10, s);
}
