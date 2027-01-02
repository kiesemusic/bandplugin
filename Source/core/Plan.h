// Der Plan: aus Akkorden, Songteilen und Einstellungen werden Noten-Ereignisse. Rein musikalisch, kein Audio.
#pragma once
#include <map>
#include <functional>
#include "Harmony.h"
#include <memory>
namespace ba {
enum Inst { iGtr, iPiano, iAco, iBass, iDrums, iEns, iViolin, iViola, iCello, iKb, iPad, iLead, iPluck, iArp, iSBass, iOrg, iPulse, iChor, iKiese, iBrass, iOBrass, iMallet, iEP, iNylon, iUke, iBanjo, iSteel, iHarm, iAkk, iWood, iPerc, iCemb, iKirche, iHarfe, iKino, iFx, iBeat, iSolo, iCount };
inline const char* instId (int i) { static const char* N[] = { "gtr", "piano", "aco", "bass", "drums", "ensemble", "violin", "viola", "cello", "kontrabass", "pad", "lead", "pluck", "arp", "synbass", "organ", "pulse", "choir", "kiese", "brass", "orchbrass", "mallets", "epiano", "nylon", "ukulele", "banjo", "steel", "harmonica", "accordion", "woodwinds", "percussion", "harpsichord", "churchorgan", "harp", "cinedrums", "soundfx", "beats", "solovoice" }; return N[i]; }
inline bool istNatur (int i) { return i >= iBrass && i < iCount; }
inline bool istSchlag (int i) { return i == iDrums || i == iPerc || (i >= iKino && i <= iBeat); }
/** Teile der Kino Drums: 13 und 14 sind Pauken auf Grundton und Quinte. Ohne Tonhoehe und ohne Noten: Sound FX und Beats */ constexpr int kKinoTeile = 15; inline bool istEffekt (int i) { return i == iFx || i == iBeat; }
inline bool istSynth (int i) { return i >= iPad && i <= iPulse; }
inline bool istStreicher (int i) { return i >= iEns && i <= iKb; }
inline int instOf (const std::string& s) { for (int i = 0; i < iCount; ++i) if (s == instId (i)) return i; return -1; }
/** Aenderung aus dem Noten-Editor, gespeichert als Funktion im Akkord. k >= 0: Akkordton Nr. k, k < 0: Leiterstufe -k-1 ueber dem Grundton; ref: Lage (bei Drums das Teil) */
/** k ab 100: Halbtoene ueber dem Grundton, fuer Toene ausserhalb der Tonleiter. kLeer: das ganze Muster ist ersetzt, es klingen nur die eigenen Noten */
constexpr int kLeer = -99, kLoch = 98; // kLoch: ab p fuer die Dauer d ist im Notenfenster nichts, also klingt dort auch nichts
/** Aufnahme ueber das Lernpattern C G Am F Ab Bb C C: kNote steht fuer eine gespielte Note (ref Tonhoehe, b = Durchgang * 8 + Takt), kRad fuer das Modulationsrad (v), kBeuge fuer Pitchbend (ref - 60 Halbtoene, v Feinwert) */
constexpr int kNote = 200, kRad = 201, kBeuge = 202, kTon = 203, kLernTakte = 8; // kTon: Tonart einer Aufnahme fuer Basic Key Patterns (ref = Grundton, +12 bei Moll; d = Laenge des Motivs in Takten)
struct Edit { int b = 0; float p = 0, d = .5f, v = .7f; bool neu = true; int k = 0, ref = 60, art = -1; }; // art: Spielart, -1 waehlt die Engine
struct Clip { double a = 0, b = 4; float lv = .7f; int pat = 0, seed = 0, tempo = 0, up = 0; std::vector<Edit> ed; double vor = 0, ein = 0; }; // vor: so viele Takte vor a kuendigt sich das Instrument schon leise an; Takte a bis b; tempo: -1 halbe Zeit, 1 doppelte; up: Umkehrungen nach oben oder unten
struct Slot { int inst = -1; float vol = .78f, pan = 0; bool mute = false, solo = false; std::vector<Clip> clips; std::vector<float> kurve; int ueb = -1; float uA = .35f, uT = .7f, virt = .5f, human = .7f; }; // kurve: Intensitaet je Takt (absolut), leer = Staerke des Blocks; uA/uT: wie aufwendig die Wege in den naechsten Akkord und in den naechsten Teil sind, ueb >= 0 legt sie fest
enum Art { aStrophe, aRefrain, aSonst, aIntro, aPre, aBridge, aSolo, aBreakdown, aOutro };
struct Part { double a = 0, b = 4; int art = aSonst; };
/** Mix nur fuer einen Songteil, immer relativ zum Mix des ganzen Songs: Faktor fuer die Lautstaerke, dazu Komp, Fatness, Hall, Hall-Laenge, Echo als Versatz */
struct TeilMix { double a = 0, b = 0; float vol = 1, d[8] {}; }; // komp, druck, hall, hallL, delay, nur Drums: Kick im Hall, Snare-Hall, Snare-Hall-Laenge
struct Weg { double a = 0, b = 0; bool vorgabe = false; /* Laenge aus der Session: wie viel passiert, entscheidet die Engine */ }; // selbst gezeichneter Uebergang: ab Takt a bereiten alle Instrumente den Teil vor, der bei b beginnt; a == b: kein Uebergang
/** Ein Instrument blendet sich vor seinem Einsatz ein: von a bis b steigt der Pegel von v auf voll */
struct Anlauf { double a = 0, b = 0; float v = .6f; double ein = 0, davor = 0; }; // ein: Fade-In am Anfang in Takten, davor: so lange vorher ist schon zu, damit zu frueh gespielte Noten nicht durchkommen
/** Laenge des Vorlaufs, der wirklich frei ist: bis zum Ende des Blocks davor */
double vorlaufVon (const std::vector<Clip>&, const Clip&);
struct Band4 { float f = 1000, g = 0, q = .8f; }; // EQ-Band im Mischpult
struct Smp;
using Eigen = std::vector<Smp>;
struct Settings;
/** Klang fuer ein Stueck einer Spur, etwa weil ein Pattern seinen eigenen EQ hat */
struct KlangTeil { double a = 0, b = 0; std::shared_ptr<const Settings> k; };
struct Settings
{
    std::vector<KlangTeil> kt[iCount];
    int lay = 0; int wahl[8] {}; std::shared_ptr<const Eigen> eig[2]; // Schicht; je Trommelgruppe: 0 wie im Set, 1.. Auswahl (nur Kick und Snare), -1 eigene Datei, 100 Pop, 101 Rock, ab 110 elektronisches Set
    int vokal = -1, kVokal = -1; float cPeg[4] { 1, 1, 1, 1 }, kPeg[4] { 1, 1, 1, 1 }, hallL[iCount];
    std::vector<Slot> band; std::vector<Part> parts; std::vector<Weg> wege; std::vector<TeilMix> tm[iCount]; std::vector<Anlauf> an[iCount]; float bpm = 120; int tonR = -1; bool tonM = false; /* Grundtonart, -1: aus den Akkorden */
    int cabB = 2; float micB = .35f; int cab = 2, bassArt = 0, bassAmp = 0, kit = 0, ekit = 0, dbl = 1, gtrDbl = 1, gtrDblS = 0 /* Doubling fuer Clean und Lead */, gAmp = 0, klang[iCount] {}; bool endlos = true;
    float hall[iCount], delay[iCount], attack[iCount], komp[iCount], hell[iCount], drive[iCount], tief[iCount], druck[iCount], human[iCount], mic = .35f, deharsh = .6f, kino = .4f, master = .82f; // Sound je Instrument
    std::array<Band4, 4> eq[iCount]; bool eqAn[iCount] {};
    float metal = .5f, dPeg[8], dAtt[8] {}, dSus[8] {}, dTon[8] {}, kickH = 1, snH = 0, snL = .4f; // Drums: Kick Snare Hat TomH TomM TomT Becken Ride; Pegel als Faktor, Anschlag/Ausklang -1..1, Stimmung in Halbtoenen
    float sPeg[5], sPan[5] {}; // Streichergruppe: Celli, Bratschen, Geigen 2, Geigen 1, Baesse
    int pTon = 0, pWurf = 1; /* Pulses: 0 gleicher Ton 1 Akkordtoene 2 auch Halbtoene; Wurf fuer Betonungen */ float syn[iCount][6]; // Synth: Farbe, Bewegung, Breite, Einschwingen, Ausklang, Pumpen; .5 = wie im Klang vorgesehen
    float sumTief = 0, sumMitte = 0, sumAir = 0, sumGlue = .35f, sumDruck = 0;
    Settings() { for (int i = 0; i < iCount; ++i) { hallL[i] = .5f; hall[i] = .35f; delay[i] = 0; attack[i] = 0; komp[i] = .3f; hell[i] = .5f; drive[i] = .5f; tief[i] = .5f; druck[i] = 0; human[i] = .7f; for (float& x : syn[i]) x = .5f; syn[i][5] = 0; eq[i] = { Band4 { 100, 0, .7f }, Band4 { 400, 0, .9f }, Band4 { 2500, 0, .9f }, Band4 { 8000, 0, .7f } }; } for (float& x : dPeg) x = 1; for (float& x : sPeg) x = 1; hall[iBass] = .04f; hall[iEns] = .55f; hall[iViolin] = hall[iViola] = hall[iCello] = .55f; hall[iKb] = .35f; hall[iAco] = .22f; hall[iPiano] = .35f; hall[iDrums] = .22f; hall[iGtr] = .12f; hall[iSBass] = .02f; hall[iPad] = .5f; hall[iOrg] = .3f; hall[iChor] = .6f; hall[iPerc] = .18f; hall[iNylon] = hall[iUke] = hall[iBanjo] = .22f; hall[iOBrass] = .5f; hall[iKirche] = .6f; }
};
/** Klang eines Instruments aus Q uebernehmen, ohne Speicher anzufassen */
inline void klangVon (Settings& Z, const Settings& Q, int i)
{
    for (auto f : { &Settings::hall, &Settings::delay, &Settings::attack, &Settings::komp, &Settings::hell, &Settings::drive, &Settings::tief, &Settings::druck }) (Z.*f)[i] = (Q.*f)[i];
    Z.hallL[i] = Q.hallL[i]; Z.klang[i] = Q.klang[i]; Z.eqAn[i] = Q.eqAn[i]; Z.eq[i] = Q.eq[i]; std::copy (Q.syn[i], Q.syn[i] + 6, Z.syn[i]);
    if (i == iGtr) { Z.cab = Q.cab; Z.mic = Q.mic; Z.gtrDbl = Q.gtrDbl; Z.gtrDblS = Q.gtrDblS; } if (i == iBass) { Z.bassAmp = Q.bassAmp; Z.bassArt = Q.bassArt; Z.cabB = Q.cabB; Z.micB = Q.micB; }
    if (i == iDrums) { Z.kit = Q.kit; Z.ekit = Q.ekit; Z.kickH = Q.kickH; Z.snH = Q.snH; Z.snL = Q.snL; Z.metal = Q.metal; for (int k = 0; k < 8; ++k) { Z.dPeg[k] = Q.dPeg[k]; Z.dAtt[k] = Q.dAtt[k]; Z.dSus[k] = Q.dSus[k]; Z.dTon[k] = Q.dTon[k]; if (Q.wahl[k] >= 0) Z.wahl[k] = Q.wahl[k]; } }
    if (i == iEns) for (int k = 0; k < 5; ++k) { Z.sPeg[k] = Q.sPeg[k]; Z.sPan[k] = Q.sPan[k]; } if (i == iChor) { std::copy (Q.cPeg, Q.cPeg + 4, Z.cPeg); Z.vokal = Q.vokal; } if (i == iKiese) { std::copy (Q.kPeg, Q.kPeg + 4, Z.kPeg); Z.kVokal = Q.kVokal; } if (i == iPulse) { Z.pTon = Q.pTon; Z.pWurf = Q.pWurf; }
}
enum Kind : uint8_t { kPluck, kBow, kChoke };
struct Bend { float t, d, w; }; // s nach Beginn, Halbtoene, Dauer
struct Ev
{
    double t = 0, d = 0; float dt = 0, vel = .7f; int16_t note = 0; uint8_t kind = kPluck, inst = 0, line = 0, art = 0, str = 0, dyn = 0; int8_t up = 0; uint8_t nb = 0, leg = 0, gest = 0; float rel = .05f, tone = 0, pan = 0, sp = 0, len = 0; Bend b[4] {}; uint32_t rnd = 0; bool frei = false; uint8_t amp = 0; int8_t seite = 0; /* E-Gitarre Clean und Lead gedoppelt: -1 links, 1 rechts */
};
struct Dyn { std::vector<std::pair<double, float>> p; float at (double t) const { if (p.empty()) return .6f; auto i = std::upper_bound (p.begin(), p.end(), t, [] (double x, const std::pair<double, float>& q) { return x < q.first; }); if (i == p.begin()) return p.front().second; if (i == p.end()) return p.back().second; auto j = i - 1; const float u = (float) ((t - j->first) / ba::mx (1e-6, i->first - j->first)); return j->second + (i->second - j->second) * smooth (u); } };
struct Riff { double t, d; int k, n; float ac; bool up; std::vector<std::pair<double, int>> l; }; // k: 0 Mute, 1 Powerchord, 2 Oktave, 3 Lauf, 4 Reibung
struct Plan { std::vector<Ev> ev[iCount]; std::map<int, Dyn> dyn; double laenge = 0; std::vector<Chord> cells; std::vector<Riff> riff; };

// Pattern-Namen: Reihenfolge ist zugleich die Nummer, die GUI liest dieselbe Liste (Muster.cpp)
struct PatInfo { int inst; const char* cat; const char* name; };
const std::vector<PatInfo>& patterns();
/** Basic Key Patterns: Nummer innerhalb dieser Gruppe oder -1 */ int basisNr (int inst, int pat); void basisPatterns (std::vector<PatInfo>&); std::vector<Edit> basisNoten (int inst, int nr, int root, bool moll, int seed); int versatzVon (int root);
inline std::string patName (int inst, int nr) { int k = 0; for (auto& p : patterns()) if (p.inst == inst && k++ == nr) return p.name; return {}; }
inline int patCount (int inst) { int k = 0; for (auto& p : patterns()) k += p.inst == inst; return k; }

/** eine einzelne Note von Hand oder vom Keyboard: alle Stimmen, die dafuer klingen. art wie spielarten() */
std::vector<Ev> stimmen (int inst, int note, float vel, double len, int art, const Settings& S, double sek);
/** E-Gitarre: Sound unabhaengig vom Pattern. 0 wie das Pattern, 1 Clean, 2 Crunch, 3 Metal, 4 Lead */ void gitarrenSound (std::vector<Ev>& E, int amp, bool doppelt, bool doppeltS);
/** Nummer der Spielart, mit der ein Ereignis klingt, wie in spielarten() */ int artVon (const Ev& e);
/** waehlbare Spielarten je Instrument: Nummer und Name */
const std::vector<std::pair<int, const char*>>& spielarten (int inst);
class Planner
{
public:
    /** cells: ein Akkord je halbem Takt */
    std::shared_ptr<Plan> build (const Settings& s, const std::vector<Chord>& cells, uint64_t wurf);
    /** alle Schichten zusammen: Bass und Drums hoeren auf die Gitarre, egal in welcher Spur sie liegt */
    static void schwinge (const std::vector<Settings>&, std::vector<std::shared_ptr<Plan>>&); std::vector<std::shared_ptr<Plan>> alle (const std::vector<Settings>& s, const std::vector<Chord>& cells, uint64_t wurf);
    /** Ton einer Bearbeitung im Akkord eines halben Taktes, und umgekehrt */
    void lerne (const Slot&, const Clip&, int a, int z, const std::function<double (int)>& von, const std::function<void (double, double, int, float, int, const std::vector<Bend>&)>& setz);
    void lerneBasis (const Slot&, const Clip&, int a, int z, const std::function<void (double, double, int, float, int, const std::vector<Bend>&)>& setz); void basis (const Slot&, std::vector<Ev>&); Tonart ton;
    static int editTon (const Edit& e, const Chord& c, const std::array<bool, 12>& leiter); static int editFunktion (int note, const Chord& c, const std::array<bool, 12>& leiter);
private:
    const std::vector<Riff>* fremd = nullptr; std::vector<int> UE; std::vector<float> UB; std::vector<Weg> WG; std::vector<std::pair<int, float>> VL; bool ohneVL = false; uint64_t wurf_ = 1; std::map<int, double> fillAb; /* Takt: Schlag, ab dem ein Wirbel in den naechsten Teil fuehrt */ std::vector<Edit> sichtbar (const Slot&, const Clip&); /* Vorlaeufer: Takt vor dem Einstieg und Schlaege */ void kuendige (const Slot&, const Plan& ohne, std::vector<Ev>&, double t0, double t1); void siebe (const Slot&, const Plan& ohne, std::vector<Ev>&, double t0, double t1, double dichteAb); /* UB: Schlaege am Taktende, die ein gezeichneter Uebergang belegt, 0 keiner, -1 die Engine entscheidet */ bool imWeg (int b) const { return b >= 0 && (size_t) b < UB.size() && UB[(size_t) b] > 0; } void wege (const Slot&); int ueAt (int b) { uE = UE.empty() ? 1 : UE[(size_t) ba::mn ((int) UE.size() - 1, ba::mx (0, b))]; return uE; }
    void variiere (const Slot&, std::vector<Ev>&); void variiereRiff (const Slot&); void bearbeite (const Slot&, std::vector<Ev>&); void chor (const Slot&); void kiese (const Slot&); void natur (const Slot&); void extra (const Slot&); Ev& kino (int bar, double p, int teil, float vel); std::vector<int> anlauf (int z, int n, int form, const std::array<bool, 12>& S, int lo) const;
    const Settings* S = nullptr; std::vector<Chord> C; Plan* P = nullptr; std::array<bool, 12> sc {}; int bars = 0; double sek = .5; std::vector<Riff> riff; std::vector<Part> PT; void stimmlage (const Slot&, std::vector<Ev>&); void spiele (const Slot&); 
    const Chord& ch (int bar, double p = 0) const { return C[(size_t) ba::mn ((int) C.size() - 1, ba::mx (0, bar * 2 + (p >= 2 - 1e-6 ? 1 : 0)))]; }
    bool halb (int bar) const { return ! (C[(size_t) bar * 2] == C[(size_t) bar * 2 + 1]); }
    std::array<bool, 12> L (int bar, double p = 0) const { return localScale (sc, ch (bar, p)); }
    struct Ctx { int inst, bar, pat; float lv; bool ref, first, last; uint64_t seed; bool vorRef; int art, up; };
    int uE = 2; float vI = .5f, hU = .7f; // Ueberleitung, Virtuositaet, Menschlichkeit des Instruments, das gerade spielt
    static const Clip* clipBei (const Slot& sl, int b) { for (auto& c : sl.clips) if (b >= c.a - 1e-9 && b < c.b - 1e-9) return &c; return nullptr; }
    template <class F> void jeTakt (const Slot& sl, F f, bool nurBasis = false)
    {
        for (int b = 0; b < bars; ++b)
        {
            const Clip* k = clipBei (sl, b); if (! k || (basisNr (sl.inst, k->pat) >= 0) != nurBasis) continue; ueAt (b); Ctx c { sl.inst, b, k->pat, k->lv, false, b == (int) k->a, b == (int) std::ceil (k->b) - 1, 0, false, aSonst, k->up };
            if ((size_t) b < sl.kurve.size()) c.lv = (.30f + c.lv) * sl.kurve[(size_t) b]; c.lv = clampf (c.lv, 0, 1); if (c.lv <= .01f) continue;
            for (size_t i = 0; i < PT.size(); ++i) if (b >= PT[i].a && b < PT[i].b) { c.art = PT[i].art; c.ref = c.art == aRefrain || c.art == aSolo; c.first |= b == (int) PT[i].a; if (b == (int) PT[i].b - 1) { c.last = true; for (auto& q : PT) if (std::fabs (q.a - PT[i].b) < .01 && q.art == aRefrain) c.vorRef = true; } }
            if (imWeg (b)) c.last = true; if (C[(size_t) b * 2].leer && C[(size_t) b * 2 + 1].leer) continue; c.seed = mix (mix (base, (uint64_t) (sl.inst * 131 + c.pat)), (uint64_t) k->seed + 7); f (c);
        }
    }
    int schieb (int note, int bar, double p, int up, int inst, bool power) const; void umkehren (const Slot&, std::vector<Ev>&);
    uint64_t base = 1;
    Ev& add (int inst, double t, double d, int note, float vel) { Ev e; e.t = t; e.d = d; e.note = (int16_t) note; e.vel = clampf (vel, .02f, 1.f); e.inst = (uint8_t) inst; e.rnd = (uint32_t) mix (base, (uint64_t) P->ev[inst].size() * 7919 + (uint64_t) inst); P->ev[inst].push_back (e); return P->ev[inst].back(); }
    void gitarreRiff (const Slot&); void gitarre (const Slot&); void piano (const Slot&); void akustik (const Slot&); void bass (const Slot&); void drums (const Slot&); void ensemble (const Slot&); void solo (const Slot&); void kontra (const Slot&); void synth (const Slot&); void orgel (const Slot&);
    void gitarreNeu (const Slot&, const Ctx&, int r0, int r1, int z); void saitenNeu (const Slot&, int g, const std::vector<Grip>& G, const std::vector<Voicing>& V); void leadNeu (const Slot&); void pianoNeu (const Slot&); void drumsNeu (const Ctx&); void fuell (const Ctx&, double stop, float v);
    void menschlich (int inst, float ms, float velsd, int gruppen = 1);
    std::vector<std::pair<double, int>> melodie (const Slot&, int lo, int hi, int mitte, std::vector<std::array<double, 3>>& out, uint64_t seed);
};
} // namespace ba
