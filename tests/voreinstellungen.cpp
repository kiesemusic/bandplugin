// Voreinstellungen mit echten Samples: wie viel lauter oder leiser macht der EQ jeder Voreinstellung (K-bewertet)?
#include "../Source/core/Engine.h"
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace ba;
int main (int, char** v)
{
    static Pack p[6]; const char* n[] = { "", "_2", "_3", "_4", "_5", "_6" }; for (int i = 0; i < 6; ++i) printf ("%d ", p[i].open (std::string (v[1]) + "/BandArchitect" + n[i] + ".bapack")); puts ("");
    std::ifstream F (v[2]); std::string z; int schlecht = 0;
    while (std::getline (F, z))
    {
        std::vector<std::string> T; std::stringstream q (z); std::string t; while (std::getline (q, t, '\t')) T.push_back (t); int I = -1; for (int i = 0; i < iCount; ++i) if (T[0] == instId (i)) I = i; if (I < 0) continue; if (T[12] == "0") continue;
        double L[2]; for (int an = 0; an < 2; ++an)
        {
            Buehne e; e.pk = p; e.pk2 = p + 1; e.pk3 = p + 2; e.pk4 = p + 3; e.pk5 = p + 4; e.pk6 = p + 5; Settings S; S.bpm = 120; auto f = [&] (int k) { return (float) atof (T[(size_t) k].c_str()); };
            S.tief[I] = f (3); S.hell[I] = f (4); S.attack[I] = (f (5) - .5f) * 2; S.komp[I] = f (6); S.hall[I] = f (7); S.hallL[I] = f (8); S.delay[I] = f (9) * .7f; S.druck[I] = f (10); S.drive[I] = f (11); S.eqAn[I] = an; for (int j = 0; j < 4; ++j) S.eq[I][(size_t) j] = { f (13 + j * 3), f (14 + j * 3), f (15 + j * 3) };
            S.parts = { { 0, 4, aStrophe } }; Slot s; s.inst = I; Clip c; c.a = 0; c.b = 4; c.pat = atoi (T[2].c_str()); c.lv = .7f; s.clips.push_back (c); S.band.push_back (s); std::vector<Chord> C; for (int i = 0; i < 8; ++i) { Chord k; parseChord (i % 4 < 2 ? "Am" : "F", k); C.push_back (k); }
            Planner P; auto pl = P.alle ({ S }, C, 1); e.prepare (48000, 512); e.setSettings ({ S }); e.setPlan (pl); std::vector<float> l (512), r (512); Biquad h, k; h.set (Biquad::HS, 48000, 1680, .7f, 4); k.set (Biquad::HP, 48000, 38, .5f, 0); double qn = 0, en = 0; for (int i = 0; i < 780; ++i) { e.process (l.data(), r.data(), 512, qn, 120, true); qn += 512. / 24000; for (float x : l) { const float y = k (h (x)); en += y * y; } } L[an] = 10 * std::log10 (en / (780 * 512) + 1e-12);
        }
        const double d = L[1] - L[0]; const bool b = std::fabs (d) > 1.2; schlecht += b; printf ("%-14s %-20s %6.1f  EQ %+.2f dB%s\n", T[0].c_str(), T[1].c_str(), L[0], d, b ? "  <<" : "");
    }
    printf ("ueber 1,2 dB: %d\n", schlecht);
}
