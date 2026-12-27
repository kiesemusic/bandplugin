// Instrumente aus einzelnen Aufnahmen: Blaeser, Mallets, E-Pianos, Zupfinstrumente, Orgeln, Percussion, Pedal Steel. Alles steht in Tabellen
#pragma once
#include "Muster.h"
namespace ba {
/** Klang: je Stimme (0 tief bis 3 hoch) eine Aufnahmenreihe fuer lange und fuer kurze Toene. lo/hi/mi: Lage der Akkorde, g gleicht die Lautstaerke an */
struct NKlang { const char* name; const char* kat; const char* lang[4]; const char* kurz[4]; int lo, hi, mi; float g; };
const std::vector<NKlang>& naturKlaenge (int inst); inline const NKlang& naturKlang (int inst, int k) { auto& L = naturKlaenge (inst); return L[(size_t) ba::mn ((int) L.size() - 1, ba::mx (0, k))]; }
inline bool istSatz (int i) { return i == iBrass || i == iOBrass || i == iWood; } // echte Stimmen mit Basslinie
/** typ 0 nur Zeichen, 1 liegende Akkorde, 2 Melodie, 3 Melodie ueber Akkorden, 4 Gegenlinie, 5 Choral in Halben, 6 Percussion, 7 gleitende Akkorde (Pedal Steel), 8 Arpeggio frei ausklingend
 *  Zeichen: C c Akkord betont/leise, S von unten hinein, F faellt am Ende ab, U alle auf dem Grundton, 1 bis 9 Akkordtoene aufwaerts, H obere zwei, B b Bass Grundton/Quinte, W Lauf in den naechsten Schlag, G g Glissando auf/ab, T Wirbel, K k Anschlag ab/auf, x gedaempft, . halten, - Pause */
struct NMuster { int inst; const char* kat; const char* name; int typ; const char* q[4]; float lang = .9f; int okt = 0; float schwell = 0; std::vector<Spur> s {}; };
const std::vector<NMuster>& naturMuster(); const NMuster& naturMuster (int inst, int pat);
}
