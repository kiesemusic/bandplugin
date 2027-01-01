#pragma once
// Verbindung "Chord Detector (KieseMusic)" -> "KieseMusic Vocal Push"
// Der Chord Detector legt die erkannte Akkord-Folge (in Projektzeit, Sekunden) als kleine Datei ab,
// das große Plugin liest sie im BEAT-Modus und berechnet damit die Harmonien über ARA im Hintergrund.
#include <JuceHeader.h>
#include <vector>
#include <cmath>

namespace kmchord
{
    struct Segment { double start = 0, end = 0; int chord = -1; bool manual = false; uint8_t quality = 0; };   // chord = root*2 + moll · manual: vom Nutzer korrigiert (nicht gespeichert) · quality: Akkordart (km::chords::full::Quality, 0/1 = Dreiklang)

    /** Erkannter Songteil in Projektsekunden. typ: 0 Strophe, 1 Refrain, 2 Zwischenspiel, 3 Intro, 4 Pre-Chorus, 5 Bridge, 6 Solo, 7 Breakdown, 8 Outro, -1 unbekannt */
    struct Part { double start = 0, end = 0; int typ = -1; float sicher = 1.f; juce::String name; };

    struct Timeline
    {
        juce::int64 stamp = 0;              // ändert sich bei jeder neuen Version
        int state = 0;                      // 0 = keine Spur, 1 = analysiert gerade, 2 = fertig
        float progress = 0;
        juce::String trackName;
        std::vector<Segment> segs;
        /** Songtext (Projektsekunden), ab Chord Detector mit Texterkennung. textStand: 0 aus oder nichts da, 1 hoert zu, 2 fertig, 3 Sprachmodell fehlt, 4 Fehler */
        struct Wort { double a = 0, b = 0; juce::String t; }; std::vector<Wort> worte; int textStand = 0; float textFortschritt = 0; juce::String sprache; /** Lautstaerke der Stimme, damit Kiese mitsingt */ double stimmeA = 0, stimmeDt = .05; std::vector<uint8_t> stimme;
        std::vector<Part> parts;            // Songteile, gehören nicht zu contentHash: neue Teile rechnen keine Harmonien neu

        int at (double t) const
        {
            // binäre Suche (Segmente sind sortiert und überlappen nicht)
            size_t lo = 0, hi = segs.size();
            while (lo < hi) { const size_t mid = (lo + hi) / 2; if (segs[mid].end <= t) lo = mid + 1; else hi = mid; }
            return lo < segs.size() && segs[lo].start <= t ? segs[lo].chord : -1;
        }
        bool empty() const { return segs.empty(); }
        uint64_t contentHash() const
        {
            juce::String k; k << "seg" << (int) segs.size();
            for (auto& s : segs) k << "|" << juce::roundToInt (s.start * 100.0) << ":" << juce::roundToInt (s.end * 100.0) << ":" << s.chord;
            return (uint64_t) k.hashCode64();
        }
    };

    /** Art eines Songteils aus dem Text des Chord Detectors, -1 = unbekannt */
    inline int typAus (const juce::String& a)
    {
        static const std::pair<const char*, int> T[] = { { "Verse", 0 }, { "Chorus", 1 }, { "Post-Chorus", 1 }, { "Interlude", 2 }, { "Intro", 3 }, { "Pre-Chorus", 4 }, { "Bridge", 5 }, { "Solo", 6 }, { "Breakdown", 7 }, { "Outro", 8 } };
        for (auto& x : T) if (a.equalsIgnoreCase (x.first)) return x.second;
        return -1;
    }

    inline juce::File linkFile()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("KieseMusic").getChildFile ("VocalPush_Akkorde.bin");
    }

    inline bool write (const Timeline& tl)
    {
        auto f = linkFile();
        f.getParentDirectory().createDirectory();
        juce::MemoryOutputStream mo;
        mo.writeInt (0x4B4D4348);           // "KMCH"
        mo.writeInt (1);
        mo.writeInt64 (tl.stamp);
        mo.writeInt (tl.state);
        mo.writeFloat (tl.progress);
        mo.writeString (tl.trackName);
        mo.writeInt ((int) tl.segs.size());
        for (auto& s : tl.segs) { mo.writeDouble (s.start); mo.writeDouble (s.end); mo.writeShort ((short) s.chord); }
        mo.writeInt (0x4B4D5131);           // "KMQ1": Akkordarten (ältere Leser ignorieren den Rest der Datei)
        for (auto& s : tl.segs) mo.writeByte ((char) s.quality);
        mo.writeInt (0x4B4D5054);           // "KMPT": Songteile, immer NACH den Akkordarten (ältere Leser ignorieren den Rest der Datei)
        mo.writeInt (1);
        mo.writeInt ((int) tl.parts.size());
        for (auto& p : tl.parts) { mo.writeDouble (p.start); mo.writeDouble (p.end); mo.writeShort ((short) p.typ); mo.writeFloat (p.sicher); mo.writeString (p.name); }
        auto tmp = f.getSiblingFile (f.getFileName() + ".tmp");
        if (! tmp.replaceWithData (mo.getData(), mo.getDataSize())) return false;
        return tmp.moveFileTo (f);
    }

    inline bool read (Timeline& tl)
    {
        juce::MemoryBlock mb;
        if (! linkFile().loadFileAsData (mb) || mb.getSize() < 24) return false;
        juce::MemoryInputStream in (mb, false);
        if (in.readInt() != 0x4B4D4348 || in.readInt() != 1) return false;
        Timeline t;
        t.stamp = in.readInt64(); t.state = in.readInt(); t.progress = in.readFloat(); t.trackName = in.readString();
        const int n = in.readInt();
        if (n < 0 || n > 200000) return false;
        t.segs.resize ((size_t) n);
        for (auto& s : t.segs) { s.start = in.readDouble(); s.end = in.readDouble(); s.chord = in.readShort(); }
        if (in.getNumBytesRemaining() >= 4 + n && in.readInt() == 0x4B4D5131)
            for (auto& s : t.segs) s.quality = (uint8_t) in.readByte();
        const int block = in.getNumBytesRemaining() >= 8 ? in.readInt() : 0;
        auto dazu = [&] (const Part& p) { if (std::isfinite (p.start) && std::isfinite (p.end) && p.end > p.start) t.parts.push_back (p); };
        if (block == 0x4B4D5031)            // "KMP1": so schreibt der Chord Detector ab v20.12 (Name, Art und Familie als Text)
        {
            const int m = in.readInt();
            if (m >= 0 && m <= 10000) for (int i = 0; i < m && in.getNumBytesRemaining() >= 23; ++i) { Part p; p.start = in.readDouble(); p.end = in.readDouble(); const auto name = in.readString(), art = in.readString(), fam = in.readString(); p.sicher = in.readFloat(); p.typ = typAus (art); if (name.isEmpty()) p.sicher = juce::jmin (p.sicher, .4f); if (art == "Post-Chorus") p.name = art; else if (p.typ < 0) p.name = fam.isNotEmpty() ? "Teil " + fam : name; dazu (p); }
            if (in.getNumBytesRemaining() >= 17 && in.readInt() == 0x4B4D5431)      // "KMT1": Songtext
            {
                t.textStand = in.readInt(); t.textFortschritt = in.readFloat(); t.sprache = in.readString(); const int w = in.readInt();
                if (w >= 0 && w < 100000) for (int i = 0; i < w && in.getNumBytesRemaining() >= 17; ++i) { Timeline::Wort x; x.a = in.readDouble(); x.b = in.readDouble(); x.t = in.readString(); if (std::isfinite (x.a) && std::isfinite (x.b) && x.t.isNotEmpty()) t.worte.push_back (x); }
                if (in.getNumBytesRemaining() >= 24 && in.readInt() == 0x4B4D5631) { t.stimmeA = in.readDouble(); t.stimmeDt = in.readDouble(); const int v = in.readInt(); if (v > 0 && v < 2000000 && v <= in.getNumBytesRemaining() && t.stimmeDt > .001) { t.stimme.resize ((size_t) v); in.read (t.stimme.data(), v); } }
            }
        }
        else if (block == 0x4B4D5054 && in.readInt() == 1)
        {
            const int m = in.readInt();
            if (m >= 0 && m <= 500) for (int i = 0; i < m && in.getNumBytesRemaining() >= 22; ++i) { Part p; p.start = in.readDouble(); p.end = in.readDouble(); p.typ = in.readShort(); p.sicher = in.readFloat(); p.name = in.readString(); dazu (p); }
        }
        tl = std::move (t);
        return true;
    }

    // mit Akkordart (Anzeige): z. B. "C7", "Am7", "G5", "Dsus4"
    inline juce::String chordName (int c, int quality)
    {
        static const char* suf[] = { "", "m", "5", "sus2", "sus4", "dim", "aug", "7", "maj7", "m7" };
        if (c < 0) return "-";
        static const char* nn[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        const int q = quality >= 2 && quality <= 9 ? quality : ((c & 1) ? 1 : 0);
        return juce::String (nn[(c / 2) % 12]) + suf[q];
    }

    inline juce::String chordName (int c)
    {
        if (c < 0) return "-";
        static const char* nn[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        return juce::String (nn[(c / 2) % 12]) + ((c & 1) ? "m" : "");
    }
}
