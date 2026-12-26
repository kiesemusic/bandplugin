// Verbindung zu Reaper: Transport und Playcursor direkt aus dem Plugin-Fenster. In anderen Hosts passiert einfach nichts.
#pragma once
#include <JuceHeader.h>
class ReaperBruecke : public juce::VST3ClientExtensions
{
public:
    void setIHostApplication (Steinberg::FUnknown*) override; bool da() const { return cmd != nullptr; }
    void startStopp() const { if (cmd) cmd (40044, 0); } void stopp() const { if (cmd) cmd (1016, 0); } int zustand() const { return stand ? stand() : 0; } double cursorPpq() const { return holCur && zuQn ? zuQn (nullptr, holCur()) : 0; }
    void setzeCursor (double ppq) const { if (setCur && zuZeit) setCur (nullptr, zuZeit (nullptr, juce::jmax (0., ppq)), true, true); }
private:
    void (*cmd) (int, int) = nullptr; int (*stand)() = nullptr; void (*setCur) (void*, double, bool, bool) = nullptr; double (*zuZeit) (void*, double) = nullptr; double (*zuQn) (void*, double) = nullptr; double (*holCur)() = nullptr;
};
