#include "Engine.h"
#include <array>
#include <atomic>
#include <cmath>
#include <mutex>
#include <thread>
// Elektronische Sets ab Nummer 10: komplett berechnet, ohne Sample-Paket. Techno, Rave und Hardstyle mit viel Tiefbass, dazu zwei ruhige fuer Lo-Fi
// Teile wie bei den anderen elektronischen Sets: 0 Kick, 1 Snare, 2 Clap, 3 Hi-Hat zu, 4 halb offen, 5 offen, 6 Tick, 7 bis 9 Toms, 10 und 11 Becken, 12 Ride, 13 und 14 Percussion
namespace ba {
namespace {
using V = std::vector<double>; constexpr double SR = 48000, PI = 3.14159265358979323846;
struct Rau { uint32_t s; double u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s / 4294967296.; } double n() { return u() + u() + u() + u() - 2; } };
struct Bi { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0; double operator() (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    static Bi mach (int art, double f, double q, double db = 0, double sr = SR) { const double w = 2 * PI * std::min (f, sr * .47) / sr, c = std::cos (w), a = std::sin (w) / (2 * q); Bi r; double a0 = 1 + a; if (art == 0) { r.b0 = (1 - c) / 2; r.b1 = 1 - c; r.b2 = r.b0; } else if (art == 1) { r.b0 = (1 + c) / 2; r.b1 = -1 - c; r.b2 = r.b0; } else if (art == 2) { r.b0 = a; r.b1 = 0; r.b2 = -a; } else { const double A = std::pow (10., db / 40); r.b0 = 1 + a * A; r.b1 = -2 * c; r.b2 = 1 - a * A; a0 = 1 + a / A; r.a1 = -2 * c / a0; r.a2 = (1 - a / A) / a0; r.b0 /= a0; r.b1 /= a0; r.b2 /= a0; return r; } r.b0 /= a0; r.b1 /= a0; r.b2 /= a0; r.a1 = -2 * c / a0; r.a2 = (1 - a) / a0; return r; } };
void filt (V& x, int art, double f, double q = .707, double db = 0) { Bi b = Bi::mach (art, f, q, db); for (double& s : x) s = b (s); }
double spitze (const V& x) { double p = 1e-9; for (double s : x) p = std::max (p, std::fabs (s)); return p; }
void norm (V& x, double z = 1) { const double g = z / spitze (x); for (double& s : x) s *= g; }
/** Kick: Sinus faellt auf den Grundton, wird verzerrt und gefiltert, darunter laeuft derselbe Sinus sauber mit. So bleibt der Tiefbass voll, auch wenn oben alles zerrt */
struct Ki { double f0, f1, tp, f2, tc, halt, dec, L, drive, falt, asym, lpA, lpE, lpD, sub, klick, mitte, mitteF; };
V kick (const Ki& k, Rau r)
{
    const int O = 4, n = (int) (k.L * SR); const double sr = SR * O; V y ((size_t) n); double ph = 0; Bi t1, t2, h1 = Bi::mach (1, 25, .7, 0, sr), m = Bi::mach (3, k.mitteF, 1.1, k.mitte, sr), d1 = Bi::mach (0, 19000, .54, 0, sr), d2 = Bi::mach (0, 19000, 1.31, 0, sr), kh = Bi::mach (1, 1800, .7, 0, sr);
    for (int i = 0; i < n * O; ++i)
    {
        const double t = i / sr, f = k.f0 + (k.f1 - k.f0) * std::exp (-t / k.tp) + k.f2 * std::exp (-t / k.tc); ph += 2 * PI * f / sr; const double s = std::sin (ph), e = std::min (1., t / .0004) * (t < k.halt ? 1. : std::exp (-(t - k.halt) / k.dec)), aus = std::min (1., (k.L - t) / .03);
        double x = s * e * k.drive; x = std::tanh (x + k.asym * (x * x * .22)); if (k.falt > 0) x = std::sin (x * (1 + k.falt * 1.9)); if (i % 16 == 0) { const double c = k.lpE + (k.lpA - k.lpE) * std::exp (-t / k.lpD); const Bi a = Bi::mach (0, c, .6, 0, sr), b = Bi::mach (0, c, .9, 0, sr); auto nimm = [] (Bi& z, const Bi& q) { z.b0 = q.b0; z.b1 = q.b1; z.b2 = q.b2; z.a1 = q.a1; z.a2 = q.a2; }; nimm (t1, a); nimm (t2, b); }
        x = t2 (t1 (m (x))); x = h1 (x) * std::pow (e, .8) + k.sub * s * e; x += k.klick * (kh (r.n()) * std::exp (-t / .0016) + .5 * std::sin (2 * PI * 3100 * t) * std::exp (-t / .0011)); x = d2 (d1 (x * aus)); if (i % O == O - 1) { y[(size_t) (i / O)] = x; }
    }
    filt (y, 1, 22, .7); norm (y, k.drive > 2 ? 2.1 : 1.2); for (double& s : y) s = std::tanh (s); norm (y, .985); return y;
}
V rausch (double L, Rau& r) { V x ((size_t) (L * SR)); for (double& s : x) s = r.n(); return x; }
V klatsch (double dec, double lo, double hi, double drive, Rau r, double L = .42)
{
    V x = rausch (L, r); filt (x, 1, lo, .8); filt (x, 0, hi, .8); filt (x, 3, 1350, 1.2, 6); norm (x); const double D[4] = { 0, .0098, .0197, .0302 }; for (size_t i = 0; i < x.size(); ++i) { const double t = i / SR; double e = 0; for (int k = 0; k < 3; ++k) if (t >= D[k]) e += std::exp (-(t - D[k]) / .0052) * (.75 + .1 * k); if (t >= D[3]) e += std::exp (-(t - D[3]) / dec); x[i] = std::tanh (x[i] * e * drive); } norm (x, .97); return x;
}
V snare (double f, double ton, double dec, double lo, double hi, double drive, Rau r, double L = .4)
{
    V x = rausch (L, r); filt (x, 1, lo, .7); filt (x, 0, hi, .7); norm (x); double p = 0; for (size_t i = 0; i < x.size(); ++i) { const double t = i / SR; p += 2 * PI * f * (1 + 1.3 * std::exp (-t / .009)) / SR; x[i] = std::tanh (drive * (x[i] * (std::exp (-t / dec) + .7 * std::exp (-t / .006)) + ton * (std::sin (p) + .45 * std::sin (p * 1.83)) * std::exp (-t / (dec * .5)))) * std::min (1., t / .0003); } norm (x, .97); return x;
}
/** Metall aus sechs Rechtecken wie in den alten Drumcomputern, dazu Rauschen */
V hat (double dec, double hp, double lp, double metall, double drive, double stimm, Rau r, double L = 0)
{
    if (L <= 0) L = std::min (1.6, dec * 6.5 + .04); V x = rausch (L, r), m (x.size()); const double F[6] = { 205.3, 304.4, 369.6, 522.7, 540., 800. }; double ph[6]; for (double& p : ph) p = r.u(); for (size_t i = 0; i < x.size(); ++i) { double s = 0; for (int k = 0; k < 6; ++k) { ph[k] += F[k] * stimm / SR; s += std::fmod (ph[k], 1.) < .5 ? 1 : -1; } m[i] = s / 6; }
    filt (m, 1, hp, .9); filt (m, 1, hp, .7); filt (x, 1, hp, .8); norm (m); norm (x); for (size_t i = 0; i < x.size(); ++i) { const double t = i / SR; x[i] = std::tanh (drive * (metall * m[i] + (1 - metall) * x[i]) * std::exp (-t / dec)) * std::min (1., t / .0003); } filt (x, 0, lp, .6); norm (x, .97); return x;
}
V tom (double f, double dec, double drive, Rau r) { V x ((size_t) (.7 * SR)); double p = 0; for (size_t i = 0; i < x.size(); ++i) { const double t = i / SR; p += 2 * PI * f * (1 + .7 * std::exp (-t / .03)) / SR; x[i] = std::tanh (drive * (std::sin (p) * std::exp (-t / dec) + .08 * r.n() * std::exp (-t / .012))); } filt (x, 0, 5000); norm (x, .97); return x; }
V blech (double dec, double hp, double lp, Rau r) { V x = hat (dec, hp, 16000, .45, 1.2, 3.1, r, 2.6), y = rausch (2.6, r); filt (y, 1, hp * .8); norm (y); for (size_t i = 0; i < x.size(); ++i) x[i] = x[i] * .8 + y[i] * .5 * (std::exp (-(i / SR) / dec) + .5 * std::exp (-(i / SR) / .04)); filt (x, 0, lp, .6); norm (x, .95); return x; }
V glocke (double f, double rat, double fm, double dec, double drive, Rau) { V x ((size_t) (.45 * SR)); for (size_t i = 0; i < x.size(); ++i) { const double t = i / SR; x[i] = std::tanh (drive * std::sin (2 * PI * f * t + fm * std::sin (2 * PI * f * rat * t) * std::exp (-t / (dec * .6))) * std::exp (-t / dec)); } norm (x, .97); return x; }
/** kurzer dunkler Raum, damit die ruhigen Sets nicht trocken wirken */
V raum (V x, double anteil, double t60, double lp, Rau r) { const size_t n = x.size(), m = n + (size_t) (t60 * SR); V o (m, 0.); x.resize (m, 0.); const int D[6] = { 1123, 1489, 1877, 2239, 2683, 3109 }; for (int k = 0; k < 6; ++k) { V d ((size_t) D[k], 0.); const double g = std::pow (10., -3. * D[k] / SR / t60); size_t w = 0; double l = 0; for (size_t i = 0; i < m; ++i) { l += .25 * (d[w] - l); o[i] += (k % 2 ? -1 : 1) * d[w]; d[w] = x[i] + l * g; w = (w + 1) % d.size(); } } filt (o, 0, lp); filt (o, 1, 260); norm (o); (void) r; const double p = spitze (x); for (size_t i = 0; i < m; ++i) x[i] += o[i] * anteil * p * std::min (1., (m - i) / 2400.); norm (x, .97); return x; }
struct Satz { std::vector<Smp> S; std::vector<std::vector<int16_t>> D; };
Satz* bau()
{
    std::array<Satz, 7> T; auto eins = [&] (int st) { auto* Z = &T[(size_t) st]; auto rein = [&] (int st, int pc, int dyn, int rr, V x, double leise) { size_t n = x.size(); while (n > 600 && std::fabs (x[n - 1]) < .0006) --n; x.resize (n); for (size_t i = 0; i < 480 && i < n; ++i) x[n - 1 - i] *= i / 480.; std::vector<int16_t> d (n); for (size_t i = 0; i < n; ++i) d[i] = (int16_t) std::lround (std::max (-1., std::min (1., x[i] * leise)) * 32000); Z->D.push_back (std::move (d)); Smp s; s.st = st; s.note = pc; s.dyn = dyn; s.rr = rr; s.ch = 1; s.n = (int) n; s.an = 0; s.g = 1.f / 32000.f; s.rms = .3f; Z->S.push_back (s); };
    //        f0   f1   tp    f2   tc     halt  dec  L    drive falt asym lpA    lpE  lpD  sub  klick mitte F
    const Ki KK[7] = {
        { 46.2, 235, .021, 1500, .0036, .070, .070, .40, 5.0, 0,   .40, 11000, 620, .050, 1.2, .85, 3, 150 },  // Techno-Hammer
        { 49.0, 260, .019, 1300, .0032, .055, .065, .36, 3.4, 0,   .25, 10000, 900, .045, 1.3, 1.1, 2, 190 },   // Rave 909
        { 46.2, 290, .022, 2100, .0040, .095, .060, .42, 12., .30, .55, 13000, 1300, .080, 1.15, .95, 4, 230 }, // Hard Techno
        { 49.0, 380, .026, 2600, .0046, .190, .055, .46, 18., .50, .60, 14000, 2200, .140, 1.45, .80, 5, 320 }, // Hardstyle
        { 41.2, 165, .025, 600, .0034, .095, .100, .50, 2.6, 0,   .20, 5200, 320, .040, 1.2, .45, 1, 125 },     // Warehouse
        { 51.9, 105, .028, 120, .0030, .040, .150, .42, 1.1, 0,   .10, 900, 320, .050, .80, .015, -2, 260 },  // Sanft
        { 55.0, 120, .024, 180, .0026, .030, .115, .36, 1.5, 0,   .20, 1500, 480, .040, .65, .03, 1, 210 } };  // Staubig
    for (int dyn = 0; dyn < 2; ++dyn) for (int j = 0; j < 2; ++j)
    {
        Rau r { (uint32_t) (7919 * (st + 1) + 131 * dyn + 17 * j + 5) }; const double w = 1 + .012 * j, l = dyn ? 1. : .62; auto K = [&] (int pc, V x, double leise = 1) { if (! dyn && pc > 0) filt (x, 0, 5200, .6); rein (10 + st, pc, dyn, j + 1, std::move (x), leise * l); };
        Ki k = KK[st]; k.f1 *= w; if (! dyn) { k.lpA *= .5; k.klick *= .4; k.drive *= .75; } K (0, kick (k, r));
        switch (st)
        {
            case 0: K (1, snare (188 * w, .7, .085, 900, 9500, 2.2, r)); K (2, klatsch (.115, 700, 9000, 2.2, r)); K (3, hat (.024, 7600, 15000, .55, 1.6, 1.62 * w, r)); K (4, hat (.060, 7200, 15000, .55, 1.6, 1.62 * w, r)); K (5, hat (.190, 6900, 15000, .5, 1.9, 1.62 * w, r)); K (6, hat (.010, 9000, 16000, .3, 1, 2.1, r)); K (7, tom (150, .15, 2, r)); K (8, tom (112, .18, 2, r)); K (9, tom (78, .24, 2.2, r)); K (10, blech (.9, 3800, 14000, r)); K (11, blech (1.2, 3400, 14000, r)); K (12, hat (.26, 5200, 14000, .85, 1.7, 2.3 * w, r)); K (13, glocke (620 * w, 1.41, 2.6, .075, 2, r)); K (14, glocke (1480 * w, 2.76, 1.8, .035, 1.6, r)); break;
            case 1: K (1, snare (205 * w, .85, .110, 1100, 11000, 2.6, r)); K (2, klatsch (.160, 850, 11000, 2.6, r)); K (3, hat (.030, 7200, 16000, .35, 1.4, 1.6 * w, r)); K (4, hat (.080, 6900, 16000, .35, 1.4, 1.6 * w, r)); K (5, hat (.270, 6500, 16000, .3, 1.8, 1.6 * w, r)); K (6, hat (.014, 8800, 16000, .2, 1, 2.0, r)); K (7, tom (175, .19, 1.7, r)); K (8, tom (130, .22, 1.7, r)); K (9, tom (94, .28, 1.8, r)); K (10, blech (1.2, 3600, 15500, r)); K (11, blech (1.6, 3200, 15500, r)); K (12, hat (.34, 4800, 15000, .7, 1.4, 2.1 * w, r)); K (13, glocke (800 * w, 1.48, 1.1, .11, 1.8, r)); K (14, glocke (2500 * w, 1.5, 1.2, .03, 1.4, r)); break;
            case 2: K (1, snare (172 * w, .9, .120, 700, 9000, 5, r)); K (2, klatsch (.130, 550, 8000, 5.5, r)); K (3, hat (.026, 5600, 13500, .85, 4, 1.7 * w, r)); K (4, hat (.070, 5200, 13500, .85, 4, 1.7 * w, r)); K (5, hat (.200, 5000, 13500, .75, 4.5, 1.7 * w, r)); K (6, hat (.012, 8000, 15000, .6, 2, 2.4, r)); K (7, tom (140, .17, 5, r)); K (8, tom (100, .20, 5, r)); K (9, tom (70, .26, 5, r)); K (10, blech (1.0, 3000, 13000, r)); K (11, blech (1.4, 2600, 13000, r)); K (12, hat (.30, 4200, 12500, 1, 4, 2.6 * w, r)); K (13, glocke (420 * w, 3.14, 4.5, .13, 4, r)); K (14, glocke (960 * w, 2.33, 5, .06, 4, r)); break;
            case 3: K (1, snare (198 * w, 1.1, .150, 900, 10500, 4, r)); K (2, klatsch (.190, 700, 10500, 4, r)); K (3, hat (.028, 7000, 16000, .45, 2, 1.65 * w, r)); K (4, hat (.070, 6600, 16000, .45, 2, 1.65 * w, r)); K (5, hat (.240, 6200, 16000, .4, 2.4, 1.65 * w, r)); K (6, hat (.012, 8600, 16000, .3, 1, 2.2, r)); K (7, tom (165, .2, 4, r)); K (8, tom (122, .24, 4, r)); K (9, tom (86, .3, 4, r)); K (10, blech (1.4, 3400, 15500, r)); K (11, blech (1.8, 3000, 15500, r)); K (12, hat (.32, 4700, 15000, .8, 2, 2.2 * w, r)); K (13, glocke (700 * w, 1.5, 2, .1, 3, r)); K (14, glocke (1900 * w, 2.1, 2, .04, 2, r)); break;
            case 4: K (1, glocke (330 * w, 1.62, 1.6, .05, 1.8, r)); K (2, klatsch (.085, 800, 6500, 1.5, r)); K (3, hat (.018, 8200, 14000, .3, 1.1, 1.8 * w, r)); K (4, hat (.045, 7800, 14000, .3, 1.1, 1.8 * w, r)); K (5, hat (.150, 7400, 13500, .35, 1.3, 1.8 * w, r)); K (6, hat (.007, 9500, 15000, .2, 1, 2.4, r)); K (7, tom (135, .16, 1.3, r)); K (8, tom (98, .2, 1.3, r)); K (9, tom (68, .28, 1.4, r)); K (10, blech (1.0, 4200, 11000, r)); K (11, blech (1.4, 3800, 11000, r)); K (12, hat (.22, 5600, 12000, .8, 1.2, 2.5 * w, r)); K (13, glocke (520 * w, 2.4, 1.4, .06, 1.4, r)); K (14, glocke (240 * w, 1.33, 2, .09, 1.5, r)); break;
            case 5: K (1, raum (snare (182 * w, .5, .070, 700, 4200, 1.1, r), .22, .5, 3200, r), .8); K (2, raum (klatsch (.07, 700, 3600, 1.1, r), .25, .55, 3000, r), .7); K (3, hat (.020, 6200, 7800, .12, 1, 1.5 * w, r), .95); K (4, hat (.050, 5800, 7600, .12, 1, 1.5 * w, r), .95); K (5, hat (.140, 5400, 7400, .12, 1, 1.5 * w, r), .9); K (6, hat (.010, 5000, 7000, .1, 1, 1.9, r), .5); K (7, raum (tom (160, .14, 1, r), .2, .5, 2500, r)); K (8, raum (tom (120, .16, 1, r), .2, .5, 2500, r)); K (9, raum (tom (88, .2, 1, r), .2, .5, 2500, r)); K (10, blech (.9, 3600, 7000, r), .5); K (11, blech (1.2, 3200, 6500, r), .45); K (12, hat (.24, 4600, 7000, .5, 1, 2.0 * w, r), .5); K (13, raum (glocke (780 * w, 1.5, .8, .05, 1, r), .3, .6, 3500, r), .6); K (14, raum (glocke (1250 * w, 2.0, .7, .03, 1, r), .3, .6, 3500, r), .5); break;
            default: K (1, raum (snare (210 * w, .7, .060, 600, 5200, 1.7, r), .12, .35, 3600, r), .85); K (2, raum (glocke (1650 * w, 1.52, 1.1, .016, 1.6, r), .18, .4, 4000, r), .8); K (3, hat (.022, 4800, 8200, .2, 1.5, 1.4 * w, r), .95); K (4, hat (.055, 4500, 8000, .2, 1.5, 1.4 * w, r), .95); K (5, hat (.15, 4200, 7600, .2, 1.5, 1.4 * w, r), .9); K (6, hat (.011, 3900, 7000, .1, 1.2, 1.7, r), .6); K (7, tom (170, .13, 1.6, r)); K (8, tom (126, .15, 1.6, r)); K (9, tom (92, .18, 1.6, r)); K (10, blech (.8, 3000, 6500, r), .55); K (11, blech (1.1, 2800, 6000, r), .5); K (12, hat (.22, 4000, 7200, .55, 1.3, 1.9 * w, r), .55); K (13, glocke (560 * w, 1.5, .9, .07, 1.4, r), .7); K (14, glocke (340 * w, 2.0, 1.0, .09, 1.4, r), .7); break;
        }
    }
    };
    std::vector<std::thread> F; for (int st = 0; st < 7; ++st) F.emplace_back (eins, st); for (auto& f : F) f.join(); auto* Z = new Satz; for (auto& t : T) for (size_t i = 0; i < t.S.size(); ++i) { Z->S.push_back (t.S[i]); Z->D.push_back (std::move (t.D[i])); } for (size_t i = 0; i < Z->S.size(); ++i) { Z->S[i].d = Z->D[i].data(); Z->S[i].id = 9000 + (int) i; } return Z;
}
std::atomic<Satz*> fertig { nullptr }; std::once_flag einmal;
}
void elektroBau() { std::call_once (einmal, [] { fertig.store (bau(), std::memory_order_release); }); }
const std::vector<Smp>& elektro() { static const std::vector<Smp> leer; auto* z = fertig.load (std::memory_order_acquire); return z ? z->S : leer; }
}
