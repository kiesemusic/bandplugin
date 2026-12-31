// Pattern-Tabellen: neue Muster stehen als Text da, 16 Zeichen je Takt (12 = Triolen). Mehrere Takte wechseln sich ab.
#pragma once
#include "Plan.h"
namespace ba {
struct MGtr { char art; const char* q[4]; };                         // ab Pattern 11
struct MPiano { const char* l[4]; const char* r[4]; float v; bool kurz; }; // ab 8
struct MAco { char art; const char* q[4]; };                         // ab 9; S Schlag, P Zupfen
struct MBass { const char* q[4]; bool tief; };                       // ab 9
struct Spur { int pc; float v; const char* q[4]; };
struct MDrum { std::vector<Spur> s; float fill; };                   // ab 15; fill: 0 kein Fill
struct MEns { int pad; const char* q[4]; int art, arp; float schwell; }; // ab 8; pad wie die Grundmuster oder -1; art 2 kurz, 3 gezupft
struct MSolo { int lang; const char* q[4]; int art; };               // Violine/Viola ab 4, Cello ab 5
struct MChor { int typ; const char* q[4]; int stimmen, vokal; float schwell; }; // typ 0 Akkorde, 1 bewegt, 2 Melodie ueber Flaeche, 3 Unisono, 4 Frage/Antwort, 5 frei, 6 Choral in Halben, 7 nur Sopran, 8 Alt und Tenor wandern, 9 Vorhalte, 10 Maenner zuerst, Frauen eine Halbe spaeter; vokal -1 = nach Staerke
// Kiese. lang: 0 nicht mehr benutzt 1 Ooh zweistimmig 2 Ooh 3 Oper 4 Mmh 5 weiches Uh, -1 keine langen Toene; typ: 0 Akkorde, 1 bewegt, 2 Melodie ueber Flaeche, 3 nur Melodie, 4 Ooh geht auf, 5 Stimmen steigen nacheinander ein, 6 Rhythmus aus lq, 7 Frage und Antwort
// art: Laut fuer Bass, Akkord, Melodie: B Bom, D Dou, H dumm, w wechselnd Bom/Dou, q wechselnd Dou/dumm
// bass: R Grundton, 5 Quinte, 3 Terz, W geht zum naechsten Akkord; akk: X alle, x leise, f nur zwei; mel: 1 bis 6 Akkordtoene aufwaerts
struct MKiese { int lang, typ; const char* lq[4]; const char* art; const char* bass[4]; const char* akk[4]; const char* mel[4]; float schwell; };
struct MSyn { int typ; const char* q[4]; int okt; float lang; };     // typ 0 Akkorde, 1 Akkordtoene, 2 Melodie, 3 Bass, 4 Arpeggio
extern const std::vector<MChor> kChor; extern const std::vector<MKiese> kKiese; extern const std::vector<MGtr> kGtr; extern const std::vector<MPiano> kPiano; extern const std::vector<MAco> kAco; extern const std::vector<MBass> kBass; extern const std::vector<MDrum> kDrum; extern const std::vector<MEns> kEns; extern const std::vector<MSolo> kSolo, kCello;
const MSyn& musterSyn (int inst, int pat); const std::vector<PatInfo>& spaeter(); int tafelNr (int inst, int pat);
template <class T> inline const char* takt (const T& q, int b) { int n = 0; while (n < 4 && q[n]) ++n; return n ? q[b % n] : ""; }
}
