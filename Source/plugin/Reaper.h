// Verbindung zu Reaper: Transport und Playcursor direkt aus dem Plugin-Fenster. In anderen Hosts passiert einfach nichts.
#pragma once
#include <JuceHeader.h>
class ReaperBruecke : public juce::VST3ClientExtensions
{
public:
    void setIHostApplication (Steinberg::FUnknown*) override; bool da() const { return cmd != nullptr; }
    void startStopp() const { if (cmd) cmd (40044, 0); } void stopp() const { if (cmd) cmd (1016, 0); } int zustand() const { return stand ? stand() : 0; } double cursorPpq() const { return holCur && zuQn ? zuQn (nullptr, holCur()) : 0; }
    bool kannZeit() const { return zuQn != nullptr; } double qnVon (double s) const { return zuQn (nullptr, s); }
    /** Stelle, die gerade aus den Lautsprechern kommt. Reaper rechnet Plugins oft weit voraus */ bool kannHoeren() const { return hoer && zuQn; } double hoerQn() const { return zuQn (nullptr, hoer()); }
    void setzeCursor (double ppq) const { if (setCur && zuZeit) setCur (nullptr, zuZeit (nullptr, juce::jmax (0., ppq)), true, true); }
    /** Schleife ueber einen Songteil: vorherige Auswahl wird gemerkt und beim Loslassen zurueckgegeben */
    void schleife (double a, double b); void schleifeAus(); bool inSchleife() const { return gemerkt; } ~ReaperBruecke() override { if (halter == this) halter = nullptr; }
    /** Auswahl des Nutzers vor der Schleife, fuers Projekt: wird es mit laufender Schleife gespeichert, raeumt das Plugin nach dem Laden auf */ juce::var gemerktVar() const;
    /** steht in Reaper noch eine Schleife von a bis b (Schlaege), die von hier stammt? Dann aus. alt: Auswahl des Nutzers davor */ bool raeumeAuf (double a, double b, const juce::var& alt); void spiele() const { if (cmd) cmd (1007, 0); }
    struct Marke { bool region; double a, b; juce::String n; }; std::vector<Marke> marken() const;
    /** Noten des markierten MIDI-Items: Schlag ab Item-Anfang, Laenge in Schlaegen, Ton, Staerke */ bool holMidi (juce::Array<juce::var>& N, juce::String& name) const;
    /** legt eine MIDI-Datei als Item auf eine neue Spur an den Cursor */ bool legeEin (const juce::File& f) const { return einf && einf (f.getFullPathName().toRawUTF8(), 1) != 0; } bool kannEinlegen() const { return einf != nullptr; }
private:
    int (*einf) (const char*, int) = nullptr; void* (*selItem) (void*, int) = nullptr; void* (*aktTake) (void*) = nullptr; bool (*istMidi) (void*) = nullptr; int (*zahlEv) (void*, int*, int*, int*) = nullptr; bool (*holNote) (void*, int, bool*, bool*, double*, double*, int*, int*, int*) = nullptr; double (*ppqQn) (void*, double) = nullptr; double (*itemWert) (void*, const char*) = nullptr; const char* (*takeName) (void*) = nullptr;
    inline static ReaperBruecke* halter = nullptr; bool gemerkt = false; double alt[4] {}; int altRep = 0; void (*bereich) (void*, bool, bool, double*, double*, bool) = nullptr; int (*rep) (int) = nullptr; int (*marke) (int, bool*, double*, double*, const char**, int*) = nullptr;
    void (*cmd) (int, int) = nullptr; int (*stand)() = nullptr; void (*setCur) (void*, double, bool, bool) = nullptr; double (*zuZeit) (void*, double) = nullptr; double (*zuQn) (void*, double) = nullptr; double (*holCur)() = nullptr; double (*hoer)() = nullptr;
};
