// Shuffle im Schlagzeug: alle anderen schwingen mit, keiner spielt gerade Achtel dagegen. Ohne Shuffle bleibt jedes Raster, wie es ist
#include "../Source/core/Engine.h"
#include <cstdio>
#include <cstring>
using namespace ba;
static int nr (int I, const char* n) { int k = 0; for (auto& p : patterns()) if (p.inst == I) { if (! std::strcmp (p.name, n)) return k; ++k; } printf ("fehlt %s\n", n); return 0; }
int main()
{
    int fehl = 0; std::vector<Chord> C; for (int r = 0; r < 4; ++r) for (auto* t : { "Am7", "Dm7", "G7", "C" }) { Chord c; parseChord (t, c); C.push_back (c); C.push_back (c); }
    for (int fall = 0; fall < 4; ++fall)
    {
        Settings S; S.bpm = 110; S.parts = { { 0, 8, aStrophe }, { 8, 16, aRefrain } }; auto slot = [&] (int I, std::vector<std::array<int, 3>> Z) { Slot s; s.inst = I; s.vol = .7f; for (auto& z : Z) { Clip c; c.a = z[0]; c.b = z[1]; c.pat = z[2]; c.lv = .6f; s.clips.push_back (c); } S.band.push_back (s); }; const int sh = nr (iDrums, "Shuffle"), ge = nr (iDrums, "Rock-Beat");
        slot (iDrums, fall == 0 ? std::vector<std::array<int, 3>> { { 0, 8, ge }, { 8, 16, ge } } : fall == 1 ? std::vector<std::array<int, 3>> { { 0, 8, sh }, { 8, 16, ge } } : fall == 2 ? std::vector<std::array<int, 3>> { { 0, 2, sh }, { 2, 16, ge } } : std::vector<std::array<int, 3>> { { 0, 16, sh } });
        slot (iBass, { { 0, 16, nr (iBass, "Achtel mit Quinten") } }); slot (iAco, { { 0, 16, nr (iAco, "Country Boom-Chick") } }); slot (iPiano, { { 0, 16, nr (iPiano, "Synkopen") } }); slot (iEP, { { 0, 16, nr (iEP, "Triolen-Welle") } });
        std::vector<Settings> SS { S }; Planner pl; auto P = pl.alle (SS, C, 1)[0];
        for (int I : { iDrums, iBass, iAco, iPiano, iEP }) for (int teil = 0; teil < 2; ++teil) { int g = 0, t = 0; double vor = -1; for (auto& e : P->ev[I]) { if (e.t < vor - 1e-9 || e.d <= 0) ++fehl; vor = e.t; const int b = (int) (e.t / 4 + 1e-6); if ((b >= (fall == 2 ? 2 : 8)) != (teil == 1)) continue; const double u = e.t - std::floor (e.t + 1e-4); g += std::fabs (u - .5) < .02; t += std::fabs (u - 2. / 3) < .02; }
            const bool soll = fall == 1 || fall == 3 || (fall == 2 && teil == 0) || I == iEP; if (soll ? g > t / 3 : t > g / 3) { ++fehl; printf ("FEHL "); } printf ("Fall %d %s Teil %d: gerade %d, triolisch %d\n", fall, instId (I), teil, g, t); }
    }
    printf ("Fehler %d\n", fehl); return fehl;
}
