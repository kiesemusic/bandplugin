// Der Plan: aus Akkorden, Songteilen und Einstellungen werden Noten-Ereignisse. Rein musikalisch, kein Audio.
#pragma once
#include "Harmony.h"
#include <memory>
namespace ba {
enum Inst { iGtr, iPiano, iAco, iBass, iDrums, iEns, iViolin, iViola, iCello, iKb, iCount };
inline const char* instId (int i) { static const char* N[] = { "gtr", "piano", "aco", "bass", "drums", "ensemble", "violin", "viola", "cello", "kontrabass" }; return N[i]; }
inline int instOf (const std::string& s) { for (int i = 0; i < iCount; ++i) if (s == instId (i)) return i; return -1; }
struct Slot { int inst = -1, pat = 0, seed = 0; float vol = .78f, pan = 0; bool mute = false, solo = false; std::vector<float> on; std::vector<std::pair<int, int>> ps; std::vector<int> tm; int tempo = 0; }; // on/ps je Songteil; ps = (Pattern, Wurf), -1 = Grundpattern; tm: -1 halbe Zeit, 0 normal, 1 doppelt
struct Part { double a = 0, b = 4; int art = 0; }; // art: 0 Strophe, 1 Refrain, 2 sonst
struct Settings
{
    std::vector<Slot> band; std::vector<Part> parts; float human = .7f, bpm = 120;
    int cab = 2, bassArt = 0, bassAmp = 0, ueb = 2, kit = 0, ekit = 0, dbl = 1, gtrDbl = 1; float virt = .5f; bool endlos = true;
    float hall[iCount], delay[iCount], attack[iCount], komp[iCount], hell[iCount], drive[iCount], tief[iCount], mic = .35f, deharsh = .6f, kino = .4f, master = .82f; // Sound je Instrument
    Settings() { for (int i = 0; i < iCount; ++i) { hall[i] = .35f; delay[i] = 0; attack[i] = 0; komp[i] = .3f; hell[i] = .5f; drive[i] = .5f; tief[i] = .5f; } hall[iBass] = .04f; hall[iEns] = .55f; hall[iViolin] = hall[iViola] = hall[iCello] = .55f; hall[iKb] = .35f; hall[iAco] = .22f; hall[iPiano] = .35f; hall[iDrums] = .22f; hall[iGtr] = .12f; }
};
enum Kind : uint8_t { kPluck, kBow, kChoke };
struct Bend { float t, d, w; }; // s nach Beginn, Halbtoene, Dauer
struct Ev
{
    double t = 0, d = 0; float dt = 0, vel = .7f; int16_t note = 0; uint8_t kind = kPluck, inst = 0, line = 0, art = 0, str = 0, dyn = 0; int8_t up = 0; uint8_t nb = 0, leg = 0, gest = 0; float rel = .05f, tone = 0, pan = 0, sp = 0, len = 0; Bend b[4] {}; uint32_t rnd = 0; bool frei = false;
};
struct Dyn { std::vector<std::pair<double, float>> p; float at (double t) const { if (p.empty()) return .6f; auto i = std::upper_bound (p.begin(), p.end(), t, [] (double x, const std::pair<double, float>& q) { return x < q.first; }); if (i == p.begin()) return p.front().second; if (i == p.end()) return p.back().second; auto j = i - 1; const float u = (float) ((t - j->first) / std::max (1e-6, i->first - j->first)); return j->second + (i->second - j->second) * smooth (u); } };
struct Plan { std::vector<Ev> ev[iCount]; std::map<int, Dyn> dyn; double laenge = 0; std::vector<Chord> cells; };

// Pattern-Namen: Reihenfolge ist zugleich die Nummer, die GUI liest dieselbe Liste
struct PatInfo { int inst; const char* cat; const char* name; };
inline const std::vector<PatInfo>& patterns()
{
    static const std::vector<PatInfo> P = {
        { iGtr, "Metal", "Synkopen-Chugs" }, { iGtr, "Metal", "Treibende Mutes" }, { iGtr, "Metal", "Groove mit Läufen" }, { iGtr, "Metal", "Breakdown" }, { iGtr, "Metal", "Offene Powerchords" }, { iGtr, "Crunch", "Rock-Riff" }, { iGtr, "Crunch", "Offene Akkorde" }, { iGtr, "Clean", "Gebrochene Akkorde" }, { iGtr, "Clean", "Achtel-Echo" }, { iGtr, "Lead", "Singende Melodie" }, { iGtr, "Lead", "Schnelle Läufe" },
        { iPiano, "Ballade", "Gebrochene Akkorde" }, { iPiano, "Ballade", "Liegende Akkorde" }, { iPiano, "Ballade", "Fließende Achtel" }, { iPiano, "Pop", "Pop-Achtel" }, { iPiano, "Pop", "Synkopen" }, { iPiano, "Rock", "Treibende Achtel" }, { iPiano, "Melodie", "Melodie mit Akkorden" }, { iPiano, "Melodie", "Hohes Motiv" },
        { iAco, "Strumming", "Pop-Strumming offen" }, { iAco, "Strumming", "Pop-Strumming breit" }, { iAco, "Strumming", "Sechzehntel-Strumming" }, { iAco, "Strumming", "Halbe und Auftakt" }, { iAco, "Picking", "Balladen-Picking" }, { iAco, "Picking", "Travis-Picking" }, { iAco, "Picking", "Arpeggio aufwärts" }, { iAco, "Melodie", "Kleine Melodie" }, { iAco, "Melodie", "Fills zwischen Akkorden" },
        { iBass, "Ballade", "Lange Töne" }, { iBass, "Ballade", "Singender Bass" }, { iBass, "Pop", "Pop-Groove" }, { iBass, "Pop", "Oktaven" }, { iBass, "Pop", "Soul mit Ghostnotes" }, { iBass, "Rock", "Treibende Achtel" }, { iBass, "Rock", "Rock mit Luft" }, { iBass, "Metal", "Mit der Gitarre" }, { iBass, "Metal", "Durchlaufende Sechzehntel" },
        { iDrums, "Ballade", "Ballade mit Sidestick" }, { iDrums, "Ballade", "Halbe Zeit" }, { iDrums, "Pop", "Pop-Beat" }, { iDrums, "Pop", "Four on the Floor" }, { iDrums, "Rock", "Rock-Beat" }, { iDrums, "Rock", "Punkrock" }, { iDrums, "Metal", "Double Bass" }, { iDrums, "Metal", "Breakdown" }, { iDrums, "Metal", "Mit der Gitarre" }, { iDrums, "Elektronisch", "Techno" }, { iDrums, "Elektronisch", "House" }, { iDrums, "Elektronisch", "Trap" }, { iDrums, "Elektronisch", "Lo-Fi" }, { iDrums, "Elektronisch", "Drum and Bass" }, { iDrums, "Elektronisch", "Ambient-Puls" },
        { iEns, "Flächen", "Gestrichene Akkorde" }, { iEns, "Flächen", "Bewegte Stimmen" }, { iEns, "Flächen", "Tremolo" }, { iEns, "Rhythmus", "Staccato-Achtel" }, { iEns, "Rhythmus", "Staccato-Synkopen" }, { iEns, "Rhythmus", "Treibende Sechzehntel" }, { iEns, "Rhythmus", "Pizzicato" }, { iEns, "Groß", "Hymne mit Melodie" },
        { iViolin, "Melodie", "Legato-Melodie" }, { iViolin, "Melodie", "Lange Töne" }, { iViolin, "Rhythmus", "Staccato-Motiv" }, { iViolin, "Rhythmus", "Arpeggio" },
        { iViola, "Melodie", "Legato-Melodie" }, { iViola, "Melodie", "Lange Töne" }, { iViola, "Rhythmus", "Staccato-Motiv" }, { iViola, "Rhythmus", "Arpeggio" },
        { iCello, "Melodie", "Legato-Melodie" }, { iCello, "Melodie", "Lange Töne" }, { iCello, "Rhythmus", "Motor" }, { iCello, "Rhythmus", "Synkopen mit Quinten" }, { iCello, "Rhythmus", "Arpeggio" },
        { iKb, "Fundament", "Lange Grundtöne" }, { iKb, "Fundament", "Pizzicato" }, { iKb, "Fundament", "Akzente" } };
    return P;
}
inline std::string patName (int inst, int nr) { int k = 0; for (auto& p : patterns()) if (p.inst == inst && k++ == nr) return p.name; return {}; }
inline int patCount (int inst) { int k = 0; for (auto& p : patterns()) k += p.inst == inst; return k; }

class Planner
{
public:
    /** cells: ein Akkord je halbem Takt */
    std::shared_ptr<Plan> build (const Settings& s, const std::vector<Chord>& cells, uint64_t wurf);
private:
    struct Riff { double t, d; int k, n; float ac; bool up; std::vector<std::pair<double, int>> l; }; // k: 0 Mute, 1 Powerchord, 2 Oktave, 3 Lauf, 4 Reibung
    const Settings* S = nullptr; std::vector<Chord> C; Plan* P = nullptr; std::array<bool, 12> sc {}; int bars = 0; double sek = .5; std::vector<Riff> riff; std::vector<Part> PT; void spiele (const Slot&); 
    const Chord& ch (int bar, double p = 0) const { return C[(size_t) std::min ((int) C.size() - 1, std::max (0, bar * 2 + (p >= 2 - 1e-6 ? 1 : 0)))]; }
    bool halb (int bar) const { return ! (C[(size_t) bar * 2] == C[(size_t) bar * 2 + 1]); }
    std::array<bool, 12> L (int bar, double p = 0) const { return localScale (sc, ch (bar, p)); }
    struct Ctx { int inst, bar, pat; float lv; bool ref, first, last; uint64_t seed; };
    template <class F> void jeTakt (const Slot& sl, F f)
    {
        for (int b = 0; b < bars; ++b)
        {
            Ctx c { sl.inst, b, sl.pat, .7f, false, b == 0, b == bars - 1, 0 }; int seed = sl.seed; int prt = -1; for (size_t k = 0; k < PT.size(); ++k) if (b >= PT[k].a && b < PT[k].b) prt = (int) k;
            if (! PT.empty()) { if (prt < 0) continue; c.lv = (size_t) prt < sl.on.size() ? sl.on[(size_t) prt] : .7f; if (c.lv <= .01f) continue; c.ref = PT[(size_t) prt].art == 1; if ((size_t) prt < sl.ps.size() && sl.ps[(size_t) prt].first >= 0) { c.pat = sl.ps[(size_t) prt].first; seed = sl.ps[(size_t) prt].second; } c.first = b == (int) PT[(size_t) prt].a; c.last = b == (int) PT[(size_t) prt].b - 1; }
            if (C[(size_t) b * 2].leer && C[(size_t) b * 2 + 1].leer) continue; c.seed = mix (mix (base, (uint64_t) (sl.inst * 131 + c.pat)), (uint64_t) seed + 7); f (c);
        }
    }
    uint64_t base = 1;
    Ev& add (int inst, double t, double d, int note, float vel) { Ev e; e.t = t; e.d = d; e.note = (int16_t) note; e.vel = clampf (vel, .02f, 1.f); e.inst = (uint8_t) inst; e.rnd = (uint32_t) mix (base, (uint64_t) P->ev[inst].size() * 7919 + (uint64_t) inst); P->ev[inst].push_back (e); return P->ev[inst].back(); }
    void gitarreRiff (const Slot&); void gitarre (const Slot&); void piano (const Slot&); void akustik (const Slot&); void bass (const Slot&); void drums (const Slot&); void ensemble (const Slot&); void solo (const Slot&); void kontra (const Slot&);
    void menschlich (int inst, float ms, float velsd, int gruppen = 1);
    std::vector<std::pair<double, int>> melodie (const Slot&, int lo, int hi, int mitte, std::vector<std::array<double, 3>>& out, uint64_t seed);
};
} // namespace ba
