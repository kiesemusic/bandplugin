// Haelt die Akkorde des Chord Detectors auf ihren Schlaegen fest.
// Der Detector liefert Projektsekunden. Aendert sich das Songtempo, stimmen diese Sekunden nicht mehr, die Schlaege aber schon:
// deshalb werden die Sekunden genau einmal umgerechnet, mit dem Tempo, das beim Einlesen galt.
#pragma once
#include "KMChordLink.h"
#include <functional>
struct AkkAnker
{
    struct Seg { double a, b; int chord; }; std::vector<Seg> segs; double dauer = 0; /** Laenge der Folge in Schlaegen beim Tempo des Einlesens */ double stempel = 0; uint64_t hash = 0; bool vorlaeufig = false;
    int at (double q) const { size_t lo = 0, hi = segs.size(); while (lo < hi) { const size_t m = (lo + hi) / 2; if (segs[m].b <= q) lo = m + 1; else hi = m; } return lo < segs.size() && segs[lo].a <= q ? segs[lo].chord : -1; }
    double ende() const { return segs.empty() ? 0 : segs.back().b; }
    void leeren() { *this = {}; }
    /** neue Zeiten uebernehmen. zuQn rechnet Sekunden in Schlaege beim jetzigen Tempo um. vorl = das Tempo ist noch nicht bekannt. Rueckgabe: es hat sich etwas geaendert */
    bool lies (const kmchord::Timeline& t, const std::function<double (double)>& zuQn, bool vorl)
    {
        const uint64_t h = t.contentHash(); const double st = zuQn (100.) - zuQn (0.); if (h == hash && ! segs.empty() && ! vorlaeufig) return false;
        const auto alt = segs; const bool tempoNeu = stempel > 0 && std::abs (st / stempel - 1) > .0015 && ! vorlaeufig; std::vector<Seg> n; for (auto& s : t.segs) n.push_back ({ zuQn (s.start), zuQn (s.end), s.chord });
        if (tempoNeu && alt.size() > 1 && n.size() > 1 && n.size() < 4000 && alt.size() < 4000)
        {
            // laengste gemeinsame Akkordfolge: wo sie uebereinstimmt, bleiben die alten Schlaege stehen
            const size_t A = alt.size(), B = n.size(); std::vector<uint16_t> L ((A + 1) * (B + 1), 0); auto l = [&] (size_t i, size_t j) -> uint16_t& { return L[i * (B + 1) + j]; };
            for (size_t i = A; i-- > 0;) for (size_t j = B; j-- > 0;) l (i, j) = alt[i].chord == n[j].chord ? (uint16_t) (l (i + 1, j + 1) + 1) : std::max (l (i + 1, j), l (i, j + 1));
            if (l (0, 0) * 10 >= std::max (A, B) * 6)
            {
                std::vector<std::pair<double, double>> P; auto dazu = [&] (double x, double y) { if (P.empty() || (x > P.back().first + 1e-6 && y > P.back().second + 1e-6)) P.push_back ({ x, y }); };
                for (size_t i = 0, j = 0; i < A && j < B;) { if (alt[i].chord == n[j].chord) { dazu (n[j].a, alt[i].a); dazu (n[j].b, alt[i].b); ++i; ++j; } else if (l (i + 1, j) >= l (i, j + 1)) ++i; else ++j; }
                if (P.size() > 1) { const double m = (P.back().second - P[0].second) / (P.back().first - P[0].first); auto w = [&] (double x) { if (x <= P[0].first) return P[0].second + (x - P[0].first) * m; if (x >= P.back().first) return P.back().second + (x - P.back().first) * m; size_t k = 1; while (P[k].first < x) ++k; const double u = (x - P[k - 1].first) / (P[k].first - P[k - 1].first); return P[k - 1].second + u * (P[k].second - P[k - 1].second); }; for (auto& s : n) { s.a = w (s.a); s.b = w (s.b); } hash = h; const bool neu = anders (alt, n); segs = std::move (n); return neu; } // der Stempel bleibt: die Sekunden gehoeren weiter zum alten Tempo
            }
        }
        segs = std::move (n); hash = h; stempel = st; vorlaeufig = vorl; return anders (alt, segs);
    }
    static bool anders (const std::vector<Seg>& a, const std::vector<Seg>& b) { if (a.size() != b.size()) return true; for (size_t i = 0; i < a.size(); ++i) if (a[i].chord != b[i].chord || std::abs (a[i].a - b[i].a) > .02 || std::abs (a[i].b - b[i].b) > .02) return true; return false; }
    juce::var alsVar() const { auto* o = new juce::DynamicObject(); juce::Array<juce::var> A; for (auto& s : segs) A.add (juce::Array<juce::var> { juce::roundToInt (s.a * 1000), juce::roundToInt (s.b * 1000), s.chord }); o->setProperty ("s", A); o->setProperty ("t", stempel); o->setProperty ("h", juce::String (hash)); return juce::var (o); }
    void ausVar (const juce::var& v) { leeren(); if (auto* a = v["s"].getArray()) for (auto& x : *a) segs.push_back ({ (double) x[0] / 1000., (double) x[1] / 1000., (int) x[2] }); stempel = v["t"]; hash = (uint64_t) v["h"].toString().getLargeIntValue(); if (segs.empty() || stempel <= 0) leeren(); }
};
