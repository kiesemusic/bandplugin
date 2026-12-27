// Prueft die Lern-Engine: auf dem Lernpattern selbst kommt genau die Aufnahme heraus, auf anderen Akkorden stimmen Harmonie, Lage und Laeufe
#include "../Source/core/Plan.h"
#include <cstdio>
#include <set>
#include <map>
using namespace ba;
static std::vector<Chord> akk (std::initializer_list<const char*> L, int mal = 1) { std::vector<Chord> C; for (int k = 0; k < mal; ++k) for (auto* n : L) { Chord c; parseChord (n, c); C.push_back (c); C.push_back (c); } return C; }
int main (int argc, char**)
{
    std::vector<Edit> E; auto note = [&] (int ps, int b, double p, double d, int n, int art = -1) { Edit e; e.b = ps * 8 + b; e.p = (float) p; e.d = (float) d; e.v = .7f; e.k = kNote; e.ref = n; e.art = art; E.push_back (e); };
    static const int G[8][4] = { { 48, 64, 67, 72 }, { 43, 62, 67, 71 }, { 45, 60, 64, 69 }, { 41, 60, 65, 69 }, { 44, 60, 63, 68 }, { 46, 62, 65, 70 }, { 48, 64, 67, 72 }, { 48, 64, 67, 76 } };
    for (int b = 0; b < 8; ++b) { note (0, b, 0, 1.8, G[b][0]); for (int k = 1; k < 4; ++k) { note (0, b, 0, 1.4, G[b][k]); note (0, b, 1.5, 1, G[b][k]); } if (b % 2 == 0) { static const int R[8][4] = { { 74, 72, 71, 69 }, {}, { 71, 72, 74, 76 }, {}, { 70, 68, 67, 65 }, {}, { 71, 72, 74, 76 }, {} }; for (int k = 0; k < 4; ++k) note (0, b, 3 + k * .25, .25, R[b][k]); } }
    auto spiel = [&] (const std::vector<Chord>& C, int inst, int bars) { Settings S; S.bpm = 120; Slot s; s.inst = inst; Clip c; c.a = 0; c.b = bars; c.ed = E; s.clips = { c }; S.band = { s }; S.wege = { { (double) bars, (double) bars } }; S.parts = { { 0, (double) bars, aStrophe } }; Planner p; return p.build (S, C, 7)->ev[inst]; };
    int schlecht = 0; const auto LC = akk ({ "C", "G", "Am", "F", "Ab", "Bb", "C", "C" });
    { auto V = spiel (LC, iPiano, 8); std::multiset<std::pair<int, int>> A, B; for (auto& e : E) A.insert ({ (int) std::lround ((e.b * 4 + e.p) * 48), e.ref }); for (auto& e : V) B.insert ({ (int) std::lround (e.t * 48), e.note }); printf ("Lernpattern: %zu gespielt, %zu zurueck, %s\n", A.size(), B.size(), A == B ? "identisch" : "ANDERS"); schlecht += A != B; }
    struct F { const char* n; std::vector<Chord> C; }; for (auto& f : { F { "Am F C G", akk ({ "Am", "F", "C", "G", "Am", "F", "C", "G" }) }, F { "Ebm B Gb Db", akk ({ "Ebm", "B", "Gb", "Db" }, 2) }, F { "D A Bm G Em7 A7", akk ({ "D", "A", "Bm", "G", "Em7", "A7", "D", "D" }) } })
    {
        auto V = spiel (f.C, iPiano, 8); int fremd = 0, lang = 0, sprung = 0; std::map<int, std::vector<int>> T; for (auto& e : V) { T[(int) std::lround (e.t * 48)].push_back (e.note); if (e.d > .5) { ++lang; if (! f.C[(size_t) (e.t / 2 + 1e-6)].hat (e.note)) ++fremd; } } int vor = 0; for (auto& t : T) { std::sort (t.second.begin(), t.second.end()); if (t.second.size() >= 3) { if (vor) sprung = ba::mx (sprung, std::abs (t.second.back() - vor)); vor = t.second.back(); if (std::unique (t.second.begin(), t.second.end()) != t.second.end()) ++fremd; } }
        printf ("%-18s %zu Noten, lange Toene ausserhalb des Akkords %d/%d, groesster Sprung der Oberstimme %d\n", f.n, V.size(), fremd, lang, sprung); schlecht += fremd + (sprung > 12) + (V.size() + 6 < E.size()); if (argc > 1) for (auto& t : T) { printf ("  %5.2f:", t.first / 48.); for (int n : t.second) printf (" %d", n); printf ("%s", t.first % 192 >= 140 ? "\n" : ""); }
    }
    for (int inst : { iGtr, iBass, iAco, iEns, iCello, iChor, iBrass, iOBrass, iWood, iPad, iLead, iPulse, iKb, iViolin }) { E.clear(); const auto& SA = spielarten (inst); int k = 0; for (int b = 0; b < 8; ++b) for (int q = 0; q < 2; ++q) note (0, b, q * 2, 1.5, inst == iBass || inst == iKb ? 36 : 60, SA.empty() ? -1 : SA[(size_t) k++ % SA.size()].first); auto V = spiel (LC, inst, 8); std::set<int> art; int z = 0; for (auto& e : V) { art.insert (e.kind * 10000 + e.art * 1000 + e.gest * 100 + (e.line >= 30 ? 1 : 0)); ++z; } const size_t soll = ba::mx<size_t> (1, SA.size()); printf ("%-12s %d Spielarten, %d Ereignisse, %zu verschiedene\n", instId (inst), (int) SA.size(), z, art.size()); schlecht += art.size() < soll || z < 16; }
    printf ("Fehler %d\n", schlecht); return schlecht != 0;
}
