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
struct MChor { int typ; const char* q[4]; int stimmen, vokal; float schwell; }; // typ 0 Akkorde, 1 bewegt, 2 Melodie ueber Flaeche, 3 Unisono, 4 Frage/Antwort, 5 nur Rhythmus, 6 Choral, 7 nur Sopran; vokal -1 = nach Staerke
struct MSyn { int typ; const char* q[4]; int okt; float lang; };     // typ 0 Akkorde, 1 Akkordtoene, 2 Melodie, 3 Bass, 4 Arpeggio
extern const std::vector<MChor> kChor; extern const std::vector<MGtr> kGtr; extern const std::vector<MPiano> kPiano; extern const std::vector<MAco> kAco; extern const std::vector<MBass> kBass; extern const std::vector<MDrum> kDrum; extern const std::vector<MEns> kEns; extern const std::vector<MSolo> kSolo, kCello;
const MSyn& musterSyn (int inst, int pat);
template <class T> inline const char* takt (const T& q, int b) { int n = 0; while (n < 4 && q[n]) ++n; return n ? q[b % n] : ""; }
}
