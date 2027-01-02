#include "Processor.h"
using juce::String; using juce::var;
static String chordAusMidi (uint16_t pcs, int bass)
{
    static const char* NN[12] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }; struct T { const char* n; std::vector<int> iv; }; static const T TY[] = { { "", { 0, 4, 7 } }, { "m", { 0, 3, 7 } }, { "7", { 0, 4, 7, 10 } }, { "m7", { 0, 3, 7, 10 } }, { "maj7", { 0, 4, 7, 11 } }, { "sus4", { 0, 5, 7 } }, { "sus2", { 0, 2, 7 } }, { "add9", { 0, 2, 4, 7 } }, { "madd9", { 0, 2, 3, 7 } }, { "dim", { 0, 3, 6 } }, { "aug", { 0, 4, 8 } }, { "6", { 0, 4, 7, 9 } }, { "5", { 0, 7 } } };
    float best = -99; String r; for (int k = 0; k < 12; ++k) for (auto& t : TY) { float s = 0; uint16_t m = 0; for (int i : t.iv) m |= (uint16_t) (1 << ((k + i) % 12)); for (int i = 0; i < 12; ++i) { const bool a = pcs >> i & 1, b = m >> i & 1; s += a && b ? 1.f : a ? -.9f : b ? -1.f : 0; } if (bass % 12 == k) s += .45f; s -= .04f * (float) (&t - TY); if (s > best) { best = s; r = String (NN[k]) + t.n + (bass % 12 != k ? String ("/") + NN[bass % 12] : String()); } } return r;
}
static String tonName (const ba::Tonart& t)
{
    static const char* D[12] = { "C-Dur", "Des-Dur", "D-Dur", "Es-Dur", "E-Dur", "F-Dur", "Fis-Dur", "G-Dur", "As-Dur", "A-Dur", "B-Dur", "H-Dur" }; static const char* M[12] = { "c-Moll", "cis-Moll", "d-Moll", "es-Moll", "e-Moll", "f-Moll", "fis-Moll", "g-Moll", "gis-Moll", "a-Moll", "b-Moll", "h-Moll" }; return (t.moll ? M : D)[t.root];
}
static ba::Tonart tonAus (const std::vector<ba::Chord>& C) { std::vector<ba::Chord> K; for (auto& c : C) if (! c.leer) K.push_back (c); return ba::tonartVon (K); }
static String tonart (const std::vector<ba::Chord>& C) { return C.empty() ? String ("-") : tonName (ba::tonartVon (C)); }
#if JUCE_WINDOWS
 #include <windows.h>
#endif
static var obj (std::initializer_list<std::pair<const char*, var>> l) { auto* o = new juce::DynamicObject(); for (auto& p : l) o->setProperty (p.first, p.second); return var (o); }

/** die Start-Animation laeuft einmal je Start der DAW, nicht bei jedem Oeffnen des Fensters */
static std::atomic<bool> begruesst { false };
static const juce::String KOMPLETT ("BandArchitect_Komplett.bapack");
/** Wo Sample-Dateien liegen duerfen: neuer Ordner, der alte aus der Zeit als Band Architect, Downloads. Die Dateien selbst heissen weiter BandArchitect */
static juce::Array<juce::File> suchOrte() { using S = juce::File; juce::Array<S> A; for (auto o : { S::userDocumentsDirectory, S::commonApplicationDataDirectory }) for (auto* n : { "Session Director", "Band Architect" }) A.add (S::getSpecialLocation (o).getChildFile ("KieseMusic").getChildFile (n)); A.add (S::getSpecialLocation (S::userHomeDirectory).getChildFile ("Downloads")); return A; }
/** Paket 7 (Solostimmen) liegt im Plugin selbst, unter Contents/Resources. So muss niemand eine Datei dazulegen */
static juce::Array<juce::File> imPlugin() { juce::Array<juce::File> A; auto f = juce::File::getSpecialLocation (juce::File::currentApplicationFile); for (int i = 0; i < 4; ++i) { A.add (f.getChildFile ("Contents").getChildFile ("Resources")); A.add (f.getChildFile ("Resources")); f = f.getParentDirectory(); } return A; }
/** Einstellungsdatei in AppData. Gibt es sie unter dem neuen Namen noch nicht, wird die alte einmal kopiert */
static juce::File einstellung (const juce::String& ende) { auto o = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("KieseMusic"); auto f = o.getChildFile ("SessionDirector" + ende), alt = o.getChildFile ("BandArchitect" + ende); if (! f.exists() && alt.existsAsFile()) alt.copyFileTo (f); return f; }
BandProcessor::BandProcessor() : AudioProcessor (BusesProperties().withOutput ("Band", juce::AudioChannelSet::stereo(), true))
{
    eng.pk = &pack; eng.pk2 = &pack2; eng.pk3 = &pack3; eng.pk4 = &pack4; eng.pk5 = &pack5; eng.pk6 = &pack6; eng.pk7 = &pack7; const auto nah = juce::File::getSpecialLocation (juce::File::currentApplicationFile); juce::Array<juce::File> K; auto merkF = einstellung ("_Paket.txt"); if (merkF.existsAsFile()) K.add (juce::File (merkF.loadFileAsString().trim()));
    auto orte = suchOrte(); orte.add (nah); orte.add (nah.getParentDirectory()); for (auto& d : orte) K.add (d.getChildFile ("BandArchitect.bapack")); if (auto* e = std::getenv ("BAPACK")) K.insert (0, juce::File (String::fromUTF8 (e))); notiere ("Plugin geladen"); pcCache = juce::JSON::parse (einstellung (".json")); ladePaket (K); umzug(); /* einmalig und sofort: sonst koennte das DEV-Fenster vorher einen leeren Ordner anlegen */ imHintergrund ([this] { scanne (true); eigenerListenlauf(); }); startTimerHz (50);
}
BandProcessor::~BandProcessor() { stopTimer(); schluss = true; for (int i = 0; i < 1500 && dateiFaden.getNumJobs() > 0; ++i) juce::Thread::sleep (10); dateiFaden.removeAllJobs (true, 60000); *lebt = false; reaper.schleifeAus(); if (druckT) druckT->stopThread (20000); if (warmT) warmT->stopThread (20000); }
/** kurzes Start-Protokoll: zeigt, welcher Schritt wie lange gedauert hat */
void BandProcessor::notiere (const String& t)
{
    if (++notizen > 120) return; const String z = String ((juce::Time::getMillisecondCounterHiRes() - t0) / 1000., 2).paddedLeft (' ', 8) + " s  " + t; const bool erste = notizen == 1; imHintergrund ([z, erste] { auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("KieseMusic").getChildFile ("SessionDirector_Start.txt"); f.getParentDirectory().createDirectory(); if (erste && f.getSize() > 60000) f.deleteFile(); f.appendText ((erste ? "\n---- " + juce::Time::getCurrentTime().toString (true, true) + ", Session Director 0.9\n" : String()) + z + "\n"); });
}
void BandProcessor::ladePaket (const juce::Array<juce::File>& K, bool nutzer)
{
    laedt = true; imHintergrund ([this, K, nutzer]
    {
        auto o = std::make_unique<Offen>(); o->nutzer = nutzer; auto auf = [] (ba::Pack& p, const juce::File& f, int nr = 0)
        {
           #if JUCE_WINDOWS
            return p.open (std::wstring (f.getFullPathName().toWideCharPointer()), nr);
           #else
            return p.open (f.getFullPathName().toStdString(), nr);
           #endif
        };
        for (auto& f : K) { if (schluss) return; for (auto& x : { f.getSiblingFile (KOMPLETT), f }) if (! o->ok && x.existsAsFile() && auf (o->p[0], x)) { o->f = x; o->ok = true; } if (o->ok) break; }
        if (o->ok)
        {
            notiere ("Paket 1 offen"); const auto g = [] (juce::File::SpecialLocationType t) { return juce::File::getSpecialLocation (t); };
            for (int k = 1; k < 7; ++k) { if (o->f.getFileName() == KOMPLETT && auf (o->p[k], o->f, k >= 4 ? k + 1 : k)) { notiere ("Paket " + String (k + 1) + " offen"); continue; } const String n = "BandArchitect_" + String (k + 1) + ".bapack"; auto wo = suchOrte(); wo.insert (0, o->f.getParentDirectory()); for (auto& x : imPlugin()) wo.add (x); for (auto& w : wo) { const auto d = w.getChildFile (n); if (schluss) return; if (d.existsAsFile() && auf (o->p[k], d)) { notiere ("Paket " + String (k + 1) + " offen"); break; } } }
            auto m = einstellung ("_Paket.txt"); m.getParentDirectory().createDirectory(); if (m.loadFileAsString() != o->f.getFullPathName()) m.replaceWithText (o->f.getFullPathName());
        }
        else notiere ("kein Paket gefunden"); ladeAvatar (o->ok ? o->f : K.isEmpty() ? juce::File() : K[0]); { const juce::ScopedLock l (fertigL); fertig = std::move (o); } juce::MessageManager::callAsync ([this, w = lebt] { if (*w) uebernimmPaket(); });
        ba::elektroBau(); // berechnete Schlagzeug-Sets, einmal je Programm, erst wenn alles andere laeuft
    });
}
void BandProcessor::uebernimmPaket()
{
    std::unique_ptr<Offen> o; { const juce::ScopedLock l (fertigL); o = std::move (fertig); } if (! o) return; laedt = false;
    if (! o->ok && ! pack.ok() && paketWunsch != juce::File()) { const auto f = paketWunsch; paketWunsch = juce::File(); ladePaket ({ f }); return; }
    if (! o->ok && (pack.ok() || o->nutzer)) { if (anUI) anUI ("hinweis", String (juce::CharPointer_UTF8 ("Dieses Paket lie\xc3\x9f sich nicht \xc3\xb6" "ffnen. Ist der Download vollst\xc3\xa4ndig?"))); return; }
    if (warmT) warmT->stopThread (20000); suspendProcessing (true); bereit = false; eng.stopp(); eng.setPlan ({}); ba::Pack* Z[7] = { &pack, &pack2, &pack3, &pack4, &pack5, &pack6, &pack7 }; for (int k = 0; k < 7; ++k) Z[k]->tausche (o->p[k]); paketDatei = o->ok ? o->f : juce::File();
    eng.prepare (sr, juce::jmax (64, mxBlk)); eng.setSettings (S); bereit = o->ok; schmutz = true; suspendProcessing (false); if (o->ok) warm(); notiere (o->ok ? "Samples bereit" : "ohne Samples"); if (anUI) anUI ("pack", obj ({ { "pack", paketText() }, { "keinPack", ! o->ok }, { "pack2", pack2.ok() }, { "pack3", pack3.ok() }, { "pack4", pack4.ok() }, { "pack5", pack5.ok() }, { "pack6", pack6.ok() }, { "pack7", pack7.ok() } }));
}
void BandProcessor::warteAufPaket() { while (dateiFaden.getNumJobs() > 0) juce::Thread::sleep (2); uebernimmPaket(); }
String BandProcessor::paketText() const { return pack.ok() ? "Samples: " + paketDatei.getFullPathName() + (pack2.ok() ? " + 2" : "") + (pack3.ok() ? " + 3" : "") + (pack4.ok() ? " + 4" : "") + (pack5.ok() ? " + 5" : "") + (pack6.ok() ? " + 6" : "") + (pack7.ok() ? " + 7" : "") : laedt ? String (juce::CharPointer_UTF8 ("Samples werden ge\xc3\xb6" "ffnet")) : "Samples: " + String (pack.fehler.empty() ? "noch kein Paket" : pack.fehler); }
/** Samples der spielenden Instrumente vorab in den Speichercache holen, damit nichts ruckelt */
void BandProcessor::warm()
{
    struct W : juce::Thread { ba::Pack &p, &p2, &p3, &p4, &p5, &p6, &p7; std::set<int> s, beats; float bpm = 120; std::map<int, std::vector<const char*>> extra; W (ba::Pack& q, ba::Pack& q2, ba::Pack& q3, ba::Pack& q4, ba::Pack& q5, ba::Pack& q6, ba::Pack& q7, const std::vector<ba::Settings>& z) : Thread ("BA Samples"), p (q), p2 (q2), p3 (q3), p4 (q4), p5 (q5), p6 (q6), p7 (q7) { for (auto& a : z) for (auto& b : a.band) if (b.inst >= 0) { s.insert (b.inst); bpm = a.bpm; if (b.inst == ba::iBeat) for (auto& c : b.clips) beats.insert (c.pat); if (ba::istNatur (b.inst)) { auto& k = ba::naturKlang (b.inst, a.klang[b.inst]); for (auto* n : k.lang) if (n) extra[b.inst].push_back (n); for (auto* n : k.kurz) if (n) extra[b.inst].push_back (n); if (b.inst == ba::iKirche) extra[b.inst].push_back ("KOp"); } } } void run() override { static const std::vector<const char*> N[ba::iCount] = { { "g1", "g2", "m1", "m2" }, { "pi" }, { "ak" }, { "bf", "bp", "bg" }, { "dp", "dn", "dx", "dk", "ds", "dr", "de" }, { "Svs", "Sas", "Scs", "Skb", "Kvs", "Kas", "Kcs", "Kkb", "Pvs", "Pas", "Pcs", "Pkb", "Tvs", "Tas", "Tcs" }, { "Sv1", "Kv1" }, { "Ssa", "Ksa" }, { "Svc", "Scs", "Ksc", "Kgc" }, { "Skb", "Kkb", "Pkb" }, {}, {}, {}, {}, {}, {}, { "CSa", "CAa", "CTa", "CBa", "CSo", "CAo", "CTo", "CBo", "CSu", "CAu", "CTu", "CBu", "CSe", "CAe", "CTe", "CBe" }, { "XBO", "XDO", "XDH", "XLA", "XOO", "XLO", "XMH", "XOS", "XOP" } }; volatile int sum = 0; juce::int64 gel = 0;
       #if JUCE_WINDOWS
        SetThreadPriority (GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);
       #endif
        for (int r = 0; r < 2; ++r) for (int in : s) for (auto* n : ba::istNatur (in) ? extra[in] : N[in]) for (auto& x : (! p.get (n).empty() ? p : ! p2.get (n).empty() ? p2 : ! p3.get (n).empty() ? p3 : ! p4.get (n).empty() ? p4 : ! p5.get (n).empty() ? p5 : ! p6.get (n).empty() ? p6 : p7).get (n)) { if (in == ba::iBeat) { /* nur die Beats im Song und nur im passenden Tempo */ static const float T[6] = { 84, 100, 118, 140, 166, 197 }; if (! beats.count (x.st) || std::fabs (std::log (T[ba::mn (5, x.note / 16)] / bpm)) > .13f) continue; } const int e = r ? x.n * x.ch : juce::jmin (x.n * x.ch, 24000); for (int i = r ? 24000 : 0; i < e; i += 2048) { if (threadShouldExit()) return; sum = sum + x.d[i]; if ((gel += 4096) > 8000000) { gel = 0; sleep (4); } } } } }; if (warmT) warmT->stopThread (20000); warmT = std::make_unique<W> (pack, pack2, pack3, pack4, pack5, pack6, pack7, S); warmT->startThread (juce::Thread::Priority::low);
}
void BandProcessor::prepareToPlay (double r, int n) { sr = r; mxBlk = n; eng.prepare (r, juce::jmin (4096, juce::jmax (64, n))); eng.setSettings (S); schmutz = true; }
void BandProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& mm)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); b.clear(); umgangen = false; puls.fetch_add (1, std::memory_order_relaxed); double ppq = 0, bpm = hostBpm; bool sp = false; if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) { sp = p->getIsPlaying(); if (auto x = p->getBpm()) bpm = *x; if (auto x = p->getPpqPosition()) ppq = *x; hostZeit = p->getTimeInSeconds().orFallback (0); double a = 0, z = 0; if (p->getIsLooping()) if (auto l = p->getLoopPoints()) { a = l->ppqStart; z = l->ppqEnd; } hostA = a; hostB = z; } hostBpm = bpm; if (n > 0) tempoBekannt = true; hostSpielt = sp; if (sp) hostPpq = ppq;
    const bool live = liveInst >= 0; if (! live) for (const auto m : mm) { const auto q = m.getMessage(); if (q.isNoteOnOrOff()) { an[(size_t) q.getNoteNumber()] = q.isNoteOn(); seitWechsel = 0; } else if (q.isAllNotesOff() || q.isAllSoundOff()) an.fill (false); }
    if (seitWechsel >= 0 && sp) { seitWechsel += n; if (seitWechsel > sr * .045) { uint16_t pc = 0; int bs = -1; for (int i = 0; i < 128; ++i) if (an[(size_t) i]) { pc |= (uint16_t) (1 << (i % 12)); if (bs < 0) bs = i; } if (bs >= 0) { int a, c, d, e; mf.prepareToWrite (1, a, c, d, e); if (c) { mbuf[(size_t) a] = { ppq - seitWechsel / sr * bpm / 60., pc, (int8_t) bs }; mf.finishedWrite (1); } } seitWechsel = -1; } }
    if (! bereit && laedt && isNonRealtime()) for (int i = 0; i < 3000 && ! bereit && laedt; ++i) juce::Thread::sleep (10);
    if (! bereit || n == 0) return; const bool v = vor && ! sp; double p = sp ? ppq - versatz : vorPpq.load(); auto* L = b.getWritePointer (0); auto* R = b.getNumChannels() > 1 ? b.getWritePointer (1) : L; const double d = bpm / 60. / sr;
    for (int i = 0; i < n;) { int m = juce::jmin (n - i, 1024, juce::jmin (4096, juce::jmax (64, mxBlk))); if (live) { if (liveStill.exchange (false) && liveLay < eng.anzahl()) eng.e[(size_t) liveLay.load()]->live (5, liveInst, 0, 0, 0, 0); for (const auto mz : mm) if (mz.samplePosition >= i && mz.samplePosition < i + m) liveEin (mz.getMessage(), mz.samplePosition - i, bpm); } if (v) { const double lb = loopB > loopA ? loopB.load() : ende.load(), la = loopB > loopA ? loopA.load() : 0.; if (p >= lb - 1e-9 || p < la - 1e-6) p = la; m = juce::jmax (1, juce::jmin (m, (int) std::ceil ((lb - p) / d))); } const double qa = sp ? hostA - versatz : loopB > loopA ? loopA.load() : 0., qb = sp ? hostB - versatz : loopB > loopA ? loopB.load() : ende.load(); eng.process (L + i, R + i, m, p, bpm, sp || v, qa, qb); { const float z = eng.spitze.load(); if (z > spitze.load()) spitze = z; } merkeMund (p); if (recAn) { double r = recPos; const double z = recTakte * 4. * recRunden; for (int k = 0; k < m; ++k) { const double r1 = r + d; if (std::floor (r1 + 1e-9) != std::floor (r + 1e-9) || (r == -4. && k == 0)) { if (klickAn || r < -.001) { klickN = (int) (sr * .045); klickP = 0; klickHoch = ((int) std::lround (r == -4. ? r : r1) % 4) == 0; } } r = r1; if (klickN > 0) { --klickN; klickP += (klickHoch ? 1760. : 1175.) / sr; const float x = (float) std::sin (6.283185307 * klickP) * .28f * std::pow ((float) klickN / (float) (sr * .045), 2.2f); L[i + k] += x; if (R != L) R[i + k] += x; } } recPos = r; if (r >= z) recAn = 0; } if (sp || v) p += m * d; i += m; } if (v) vorPpq = p; pos = p;
    { const float z = ausZiel.load (std::memory_order_relaxed), a = ausIst; if (z != a || z != 1.f) { const float e = a + (z - a) * (1.f - std::exp ((float) (-n / (sr * .02)))), w = std::abs (z - e) < 1e-4f ? z : e; for (int c = 0; c < b.getNumChannels(); ++c) b.applyGainRamp (c, 0, n, a, w); ausIst = w; } }
}
/** Taste vom Keyboard: sofort spielen, und waehrend der Aufnahme mitschreiben. Kontakt-Belegung fuer Drums */
void BandProcessor::liveEin (const juce::MidiMessage& q, int off, double bpm)
{
    static const std::array<int8_t, 128> GM = [] { std::array<int8_t, 128> g; g.fill (-1); static const int T[][2] = { { 35, 0 }, { 36, 0 }, { 37, 2 }, { 38, 1 }, { 39, 2 }, { 40, 1 }, { 41, 15 }, { 42, 3 }, { 43, 15 }, { 44, 6 }, { 45, 9 }, { 46, 5 }, { 47, 8 }, { 48, 8 }, { 49, 10 }, { 50, 7 }, { 51, 12 }, { 52, 14 }, { 53, 13 }, { 55, 17 }, { 57, 11 }, { 59, 12 }, { 26, 4 }, { 22, 3 } }; for (auto& t : T) g[(size_t) t[0]] = (int8_t) t[1]; return g; }();
    const int i = liveInst, l = liveLay; if (i < 0 || l >= eng.anzahl()) return; auto& e = *eng.e[(size_t) l]; int typ = -1, a = 0; float v = 0;
    if (q.isNoteOn()) { typ = 1; a = q.getNoteNumber(); v = q.getFloatVelocity(); } else if (q.isNoteOff()) { typ = 0; a = q.getNoteNumber(); } else if (q.isController()) { const int c = q.getControllerNumber(); v = (float) q.getControllerValue() / 127.f; if (c == 64) typ = 2; else if (c == 1) typ = 3; else if (c == 123 || c == 120) typ = 5; } else if (q.isPitchWheel()) { typ = 4; v = (float) (q.getPitchWheelValue() - 8192) / 8192.f * 2.f; } if (typ < 0) return;
    int art = liveArt; if (ba::istSchlag (i) && typ <= 1) { art = i == ba::iDrums ? GM[(size_t) a] : i == ba::iBeat ? -1 : i == ba::iKino ? (a >= 60 && a < 60 + ba::kKinoTeile ? a - 60 : -1) : i == ba::iFx ? (a >= 60 && a < 108 ? a - 60 : -1) : a >= 60 && a < 83 ? a - 60 : -1; if (art < 0) return; } e.live (typ, i, a, v, art, off); int s1, b1, s2, b2; lf.prepareToWrite (1, s1, b1, s2, b2); if (b1) { lbuf[(size_t) s1] = { recAn ? recPos + off / sr * bpm / 60. : -1e9, (uint8_t) typ, (uint8_t) (ba::istSchlag (i) && typ <= 1 ? art : a), v }; lf.finishedWrite (1); }
}
var BandProcessor::aufnDaten()
{
    int a, b, c, d; const int n = lf.getNumReady(); juce::Array<var> A; lf.prepareToRead (n, a, b, c, d); auto eins = [&] (const LiveNote& w) { A.add (juce::Array<var> { w.t > -100 ? var (juce::roundToInt (w.t * 1000) / 1000.) : var(), (int) w.typ, (int) w.a, juce::roundToInt (w.v * 1000) / 1000. }); }; for (int i = 0; i < b; ++i) eins (lbuf[(size_t) (a + i)]); for (int i = 0; i < d; ++i) eins (lbuf[(size_t) (c + i)]); lf.finishedRead (b + d); const bool an = recAn != 0; if (! an && n == 0 && ! recWar) return {}; recWar = an; return obj ({ { "an", an }, { "pos", recPos.load() }, { "ev", A } });
}
// ------------------------------------------------------------------ Oberflaeche -> Engine
void BandProcessor::vonUI (const String& t, const var& d)
{
    if (t == "hallo") { if (anUI) { const double a = juce::Time::getMillisecondCounterHiRes(); anUI ("start", startDaten()); stromAlt.clear(); schmutz = true; anUI ("akk", akkordDaten()); anUI ("text", songtext); if (schlB > schlA) anUI ("schl", juce::Array<var> { schlA / 4., schlB / 4. }); else loopA = loopB = 0; notiere ("Oberflaeche meldet sich, Antwort in " + String (juce::Time::getMillisecondCounterHiRes() - a, 0) + " ms"); } }
    else if (t == "konfig") { if (! (bool) d["probe"]) konfig = d; lesen (d); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); } else if (t == "merk") merk = d;
    else if (t == "vor") spiel ((bool) d ? 1 : 0);
    else if (t == "leer") { if (vor) spiel (0); else if (reaper.da()) reaper.startStopp(); else spiel (1); } // Leertaste: Reaper, sonst eigenes Vorhoeren
    else if (t == "loop") { loopA = (double) d[0] * 4; loopB = (double) d[1] * 4; if (vor && loopB > loopA && (vorPpq < loopA || vorPpq >= loopB)) vorPpq = loopA.load(); }
    else if (t == "schlNeu") // der Part in der Schleife wurde verschoben oder verlaengert: die Schleife zieht mit, auch in Reaper
    {
        if (schlB > schlA && d.isArray()) { schlA = (double) d[0] * 4; schlB = (double) d[1] * 4; loopA = schlA; loopB = schlB; if (reaper.da()) { loopA = loopB = 0; reaper.schleife (schlA + versatz, schlB + versatz); } }
    }
    else if (t == "teil") // Songteil in Schleife: in Reaper laeuft die Schleife im Projekt mit, sonst im eigenen Vorhoeren
    {
        if (! d.isArray()) { schlA = schlB = 0; schlDev = false; loopA = loopB = 0; if (reaper.da()) reaper.schleifeAus(); return; } schlDev = d.size() > 2;
        schlA = (double) d[0] * 4; schlB = (double) d[1] * 4; if (reaper.da()) { vor = false; reaper.schleife (schlA + versatz, schlB + versatz); reaper.setzeCursor (schlA + versatz); if (! (reaper.zustand() & 1)) reaper.spiele(); } else { loopA = schlA; loopB = schlB; if (vorPpq < schlA || vorPpq >= schlB || ! vor) vorPpq = schlA; vor = true; }
    }
    else if (t == "sprung") { vorPpq = juce::jmax (0., (double) d * 4); if (reaper.da()) reaper.setzeCursor ((double) d * 4 + versatz); if (! hostSpielt) pos = vorPpq.load(); }
    else if (t == "druck") drucken ((double) d[0], (double) d[1]); else if (t == "akkNeu") { anker.leeren(); tlZeit = juce::Time(); sucheAkkorde(); } else if (t == "midiLeer") { midiZellen.clear(); schmutz = true; }
    else if (t == "midiholen") { juce::Array<var> N; juce::String name; if (! reaper.holMidi (N, name)) { if (anUI) anUI ("hinweis", String (juce::CharPointer_UTF8 ("Markier in Reaper zuerst das MIDI-Item."))); } else if (anUI) anUI ("midirein", obj ({ { "n", N }, { "name", name } })); }
    else if (t == "spielen") // DEV: dieses Instrument reagiert auf das Keyboard
    {
        const String u = d["u"].toString(); int i = -1, l = 0; for (auto& s : spuren) if (s.u == u) { i = s.inst; l = s.lay; } if (liveInst >= 0 && (i != liveInst || l != liveLay)) liveStill = true; liveArt = d["art"].isVoid() ? 0 : (int) d["art"]; liveLay = l; liveInst = i; if (i < 0) recAn = 0;
    }
    else if (t == "aufnahme") { if (! (bool) d["an"]) { recAn = 0; return; } vor = false; int a, b, c, e; lf.prepareToRead (lf.getNumReady(), a, b, c, e); lf.finishedRead (b + e); recTakte = juce::jlimit (1, 8, (int) d["takte"]); recRunden = juce::jlimit (1, 8, (int) d["runden"]); klickAn = (bool) d["klick"]; recPos = -4.; recAn = 1; }
    else if (t == "taste") { const int i = liveInst; if (i >= 0 && liveLay < eng.anzahl()) { const juce::ScopedLock sl (getCallbackLock()); const auto m = (int) d["v"] > 0 ? juce::MidiMessage::noteOn (1, (int) d["n"], (juce::uint8) (int) d["v"]) : juce::MidiMessage::noteOff (1, (int) d["n"]); liveEin (m, 0, hostBpm); } }
    else if (t == "schlag") { const int l = juce::jlimit (0, juce::jmax (0, eng.anzahl() - 1), (int) d["lay"]); int w = (int) d["wahl"]; if (w < 0 && (size_t) l < S.size()) { const int pc = (int) d["pc"] == 1; auto x = eigenerSchlag (pc ? "Snares" : "Kicks", d["datei"].toString()); if (! x) return; S[(size_t) l].eig[pc] = x; eng.setSettings (S); } if (eng.anzahl()) eng.e[(size_t) l]->schlag ((int) d["pc"], w, .92f); }
    else if (t == "noten") noten (d); else if (t == "spek") { spekU.clear(); if (auto* a = d.getArray()) for (auto& x : *a) spekU.add (x.toString()); }
    else if (t == "dateien") imHintergrund ([this] { scanne (true); }); else if (t == "steht") notiere ("Oberflaeche steht: " + d.toString()); else if (t == "datei") dateiSchreiben (d);
    else if (t == "komplett") packeKomplett(); else if (t == "teileWeg") teileWeg();
    else if (t == "sitzung") { const juce::ScopedLock l (sitzL); const String x = juce::JSON::toString (d, true); if (x != sitzText) { sitzText = x; sitzNr = ++sitzGen; } } // Kieses Zustand gilt fuer alle Instanzen im selben Prozess, bis die DAW schliesst
    // DEV: Status, Entwuerfe und fruehere Staende liegen als kleine Dateien neben den Sessions
    else if (t == "devdatei") imHintergrund ([this, d]
    {
        auto o = daten().getChildFile ("DEV"); o.createDirectory(); auto f = [&] (const var& n) { return o.getChildFile (juce::File::createLegalFileName (n.toString()).trimCharactersAtStart (". ")); }; bool ok = true;
        if (auto* a = d["schreib"].getArray()) for (auto& x : *a) ok &= f (x[0]).hasFileExtension ("json") && f (x[0]).replaceWithText (x[1].toString());
        if (auto* a = d["weg"].getArray()) for (auto& x : *a) if (f (x).hasFileExtension ("json")) f (x).deleteFile();
        if ((bool) d["lies"]) devLesen();
        if (! ok) juce::MessageManager::callAsync ([this, w = lebt] { if (*w && anUI) anUI ("hinweis", String (juce::CharPointer_UTF8 ("Der DEV-Entwurf lie\xc3\x9f sich nicht schreiben. Ist der Ordner Dokumente freigegeben?"))); });
    });
    else if (t == "devstand") imHintergrund ([d] // die letzten zehn gespeicherten Staende je Session
    {
        auto o = daten().getChildFile ("DEV").getChildFile ("Frueher").getChildFile (juce::File::createLegalFileName (d["key"].toString()).trimCharactersAtStart (". ")); if (d["key"].toString().isEmpty() || ! o.createDirectory().wasOk()) return; auto L = o.findChildFiles (juce::File::findFiles, false, "*.session"); L.sort(); if (L.size() > 0 && L.getLast().loadFileAsString() == d["text"].toString()) return;
        const auto jetzt = juce::Time::getCurrentTime(); juce::File z; int ms = jetzt.getMilliseconds(); do z = o.getChildFile (jetzt.formatted ("%Y-%m-%d %H-%M-%S") + "-" + String (ms++).paddedLeft ('0', 4) + ".session"); while (z.exists()); z.replaceWithText (d["text"].toString(), false, false, "\n"); L = o.findChildFiles (juce::File::findFiles, false, "*.session"); L.sort(); for (int i = 0; i < L.size() - 10; ++i) L[i].deleteFile();
    });
    else if (t == "devstaende") imHintergrund ([this, d]
    {
        auto o = daten().getChildFile ("DEV").getChildFile ("Frueher").getChildFile (juce::File::createLegalFileName (d.toString()).trimCharactersAtStart (". ")); juce::Array<var> A; if (d.toString().isNotEmpty()) { auto L = o.findChildFiles (juce::File::findFiles, false, "*.session"); L.sort(); for (int i = L.size(); --i >= 0;) A.add (juce::Array<var> { L[i].getFileNameWithoutExtension(), L[i].loadFileAsString() }); }
        auto* r = new juce::DynamicObject(); r->setProperty ("key", d); r->setProperty ("l", A); juce::MessageManager::callAsync ([this, v = var (r), w = lebt] { if (*w && anUI) anUI ("devstaende", v); });
    });
    else if (t == "uebergabe") imHintergrund ([this, d] // alles mit Status DONE in eine ZIP-Datei
    {
        auto z = ordner().getChildFile ("Uebergabe.zip"); juce::ZipFile::Builder b; int n = 0; auto rein = [&] (const String& name, const String& text) { b.addEntry (new juce::MemoryInputStream (text.toRawUTF8(), text.getNumBytesAsUTF8(), true), 9, name, juce::Time::getCurrentTime()); };
        if (auto* a = d["stories"].getArray()) for (auto& x : *a) { rein ("Sessions/" + x[0].toString().replaceCharacter ('\\', '/'), x[1].toString()); ++n; } rein ("DEV.json", d["info"].toString()); ordner().createDirectory(); juce::TemporaryFile tmp (z); bool ok = false; { juce::FileOutputStream s (tmp.getFile()); ok = s.openedOk() && b.writeToStream (s, nullptr); } ok = ok && tmp.overwriteTargetFileWithTemporary();
        juce::MessageManager::callAsync ([this, ok, n, z, w = lebt] { if (! *w) return; if (ok && std::getenv ("BAORDNER") == nullptr) z.revealToUser(); if (anUI) anUI ("hinweis", ok ? String (juce::CharPointer_UTF8 ("\"Uebergabe.zip\" ist fertig, mit ")) + String (n) + (n == 1 ? " Session" : " Sessions") + String (juce::CharPointer_UTF8 (". Schick mir die Datei einfach im Chat.")) : String (juce::CharPointer_UTF8 ("Das Packen hat nicht geklappt. Ist der Ordner Dokumente freigegeben?"))); });
    });
    else if (t == "sammeln") imHintergrund ([this] // alle Sessions als ZIP neben den Session-Ordner legen und zeigen
    {
        auto o = daten().getChildFile ("Sessions"); auto z = ordner().getChildFile ("Meine Sessions.zip"); juce::ZipFile::Builder b; int n = 0; for (auto& f : o.findChildFiles (juce::File::findFiles, true, "*.session")) { b.addFile (f, 9, f.getRelativePathFrom (o).replaceCharacter ('\\', '/')); ++n; } const auto pats = pcCache.getProperty ("pats", var()); if (pats.isObject()) b.addEntry (new juce::MemoryInputStream (juce::JSON::toString (pats).toRawUTF8(), std::strlen (juce::JSON::toString (pats).toRawUTF8()), true), 9, "Meine Patterns.json", juce::Time::getCurrentTime()); juce::TemporaryFile tmp (z); bool ok = false; { juce::FileOutputStream s (tmp.getFile()); ok = n > 0 && s.openedOk() && b.writeToStream (s, nullptr); } ok = ok && tmp.overwriteTargetFileWithTemporary();
        juce::MessageManager::callAsync ([this, ok, n, z, pats, w = lebt] { if (! *w) return; if (ok && std::getenv ("BAORDNER") == nullptr) z.revealToUser(); if (anUI) anUI ("hinweis", ok ? String (n) + " Sessions liegen in \"Meine Sessions.zip\"" + (pats.isObject() ? String (juce::CharPointer_UTF8 (", deine Pattern-Änderungen auch.")) : String (".")) : String (juce::CharPointer_UTF8 ("Das Packen hat nicht geklappt. Ist der Ordner Dokumente freigegeben?"))); });
    });
    else if (t == "sync") imHintergrund ([this, d] { if (d.toString().isEmpty()) trenne(); else verbinde (juce::File (d.toString())); });
    else if (t == "syncSicher") imHintergrund ([d] { auto o = ordner().getChildFile ("Sicherung"); o.createDirectory(); o.getChildFile ("Patterns und Sounds " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S") + ".json").replaceWithText (juce::JSON::toString (d)); });
    else if (t == "syncOrdner") { auto f = daten(); if (std::getenv ("BAORDNER") == nullptr) f.startAsProcess(); }
    else if (t == "geteilt") imHintergrund ([this, x = d.toString()] { if (syncDa()) { auto f = geteiltDatei(); const juce::ScopedLock l (cacheL); if (f.loadFileAsString() != x && f.replaceWithText (x)) { gtText = x; gtNeu = false; } } });
    else if (t == "intro") begruesst = true;
    else if (t == "ordner") { auto o = daten().getChildFile (d.toString() == "drums" ? "Eigene Drums" : "Sessions"); if (d.toString() == "drums") { o.getChildFile ("Kicks").createDirectory(); o.getChildFile ("Snares").createDirectory(); } o.createDirectory(); auto f = o.getChildFile (d.toString()); if (d.toString() != "drums" && d.toString().isNotEmpty() && f.existsAsFile()) f.revealToUser(); else o.startAsProcess(); }
    else if (t == "pc") { auto f = einstellung (".json"); pcCache = d; imHintergrund ([f, x = juce::JSON::toString (d)] { f.getParentDirectory().createDirectory(); f.replaceWithText (x); }); }
    else if (t == "marken") { juce::Array<var> A; for (auto& m : reaper.marken()) A.add (juce::Array<var> { m.region, m.a, m.b, m.n }); if (anUI) anUI ("marken", A); }
    else if (t == "eigeneDrums") { imHintergrund ([this] { eigenerListenlauf(); }); }
}
void BandProcessor::spiel (int an) { if (an && hostSpielt && reaper.da()) reaper.stopp(); vor = an != 0; if (vor && loopB <= loopA && vorPpq >= ende - .01) vorPpq = 0; if (vor && loopB > loopA && (vorPpq < loopA || vorPpq >= loopB)) vorPpq = loopA.load(); }
/** Einmaliger Umzug aus "Band Architect": Stories, DEV und eigene Drums werden kopiert, die alten Dateien bleiben unberuehrt */
void BandProcessor::umzug() { if (std::getenv ("BAORDNER") == nullptr) umzug (ordner().getSiblingFile ("Band Architect"), ordner()); }
void BandProcessor::umzug (const juce::File& alt, const juce::File& neu)
{
    if (! alt.isDirectory()) return;
    static juce::CriticalSection cl; const juce::ScopedLock sl (cl); int n = 0;
    for (auto& p : { std::pair<const char*, const char*> { "Stories", "Sessions" }, { "DEV", "DEV" }, { "Eigene Drums", "Eigene Drums" } })
    {
        const auto a = alt.getChildFile (p.first), z = neu.getChildFile (p.second); if (! a.isDirectory() || z.exists()) continue;
        const auto tmp = neu.getChildFile (String (p.second) + ".umzug"); tmp.deleteRecursively(); bool ok = tmp.createDirectory().wasOk();
        for (const auto& e : juce::RangedDirectoryIterator (a, true, "*", juce::File::findFiles)) { if (schluss) { tmp.deleteRecursively(); return; } auto f = tmp.getChildFile (e.getFile().getRelativePathFrom (a)); if (f.hasFileExtension ("bastory")) f = f.withFileExtension ("session"); f.getParentDirectory().createDirectory(); ok = e.getFile().copyFileTo (f) && ok; ++n; }
        if (ok) tmp.moveFileTo (z); else tmp.deleteRecursively(); // halb kopiert zaehlt nicht: beim naechsten Start noch einmal
    }
    if (n) notiere (String (n) + " Dateien aus Band Architect uebernommen");
}
juce::File BandProcessor::ordner() { if (auto* e = std::getenv ("BAORDNER")) return juce::File (String::fromUTF8 (e)); return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("KieseMusic").getChildFile ("Session Director"); }
// ---- Abgleich zwischen mehreren PCs: Sessions, DEV und eigene Drums liegen dann in einem Ordner, den Dropbox abgleicht. Eigene Patterns und Sounds stehen dort in einer Datei
static const char* geteilt_[] = { "pats", "klg", "klog", "weg" };
static juce::CriticalSection syncL; static String syncPfad; static bool syncGelesen = false;
static juce::File syncOrt() { const juce::ScopedLock l (syncL); if (! syncGelesen) { syncGelesen = true; syncPfad = einstellung ("_Sync.txt").loadFileAsString().trim(); } return syncPfad.isEmpty() ? juce::File() : juce::File (syncPfad); }
static bool konfliktKopie (const String& p) { const auto n = p.fromLastOccurrenceOf (juce::File::getSeparatorString(), false, false); return n.containsIgnoreCase ("conflicted copy") || (n.containsIgnoreCase ("konflikt") && n.containsIgnoreCase ("kopie")); }
bool BandProcessor::syncDa() { const auto f = syncOrt(); return f != juce::File() && f.isDirectory(); }
juce::File BandProcessor::daten() { return syncDa() ? syncOrt() : ordner(); }
juce::File BandProcessor::geteiltDatei() { return syncOrt().getChildFile ("Patterns und Sounds.json"); }
/** Wo liegt Dropbox auf diesem PC? Steht in einer kleinen Datei, die Dropbox dafuer anlegt */
static juce::File dropbox()
{
   #if JUCE_WINDOWS
    for (auto* e : { "LOCALAPPDATA", "APPDATA" }) { const auto v = juce::JSON::parse (juce::File (juce::SystemStats::getEnvironmentVariable (e, "C:\\")).getChildFile ("Dropbox").getChildFile ("info.json")); for (auto* k : { "personal", "business" }) { const String p = v[k]["path"].toString(); if (p.isNotEmpty() && juce::File (p).isDirectory()) return juce::File (p); } }
   #endif
    auto f = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Dropbox"); return f.isDirectory() ? f : juce::File();
}
juce::File BandProcessor::syncVorschlag() { const auto d = dropbox(); return d == juce::File() ? d : d.getChildFile ("KieseMusic").getChildFile ("Session Director"); }
var BandProcessor::syncStand() { const auto o = syncOrt(); const auto v = syncVorschlag(); return obj ({ { "pfad", o == juce::File() ? String() : o.getFullPathName() }, { "da", syncDa() }, { "vor", v == juce::File() ? String() : v.getFullPathName() }, { "kk", konflikte.load() } }); }
void BandProcessor::syncMelden (const String& text) { juce::MessageManager::callAsync ([this, text, w = lebt] { if (! *w || ! anUI) return; anUI ("sync", syncStand()); if (text.isNotEmpty()) anUI ("hinweis", text); }); }
var BandProcessor::pcMitGeteiltem() { const juce::ScopedLock l (cacheL); if (! syncDa() || gtText.isEmpty()) return pcCache; const auto g = juce::JSON::parse (gtText); if (! g.isObject()) return pcCache; auto v = pcCache.isObject() ? pcCache.clone() : var (new juce::DynamicObject()); for (auto* k : geteilt_) if (g.hasProperty (k)) v.getDynamicObject()->setProperty (k, g[k]); gtNeu = false; return v; }
void BandProcessor::devLesen() { juce::Array<var> A; for (auto& x : daten().getChildFile ("DEV").findChildFiles (juce::File::findFiles, false, "*.json")) if (! konfliktKopie (x.getFullPathName())) A.add (juce::Array<var> { x.getFileName(), x.loadFileAsString() }); const var v = obj ({ { "l", A } }); juce::MessageManager::callAsync ([this, v, w = lebt] { if (*w && anUI) anUI ("dev", v); }); }
/** laeuft beim regelmaessigen Nachsehen mit: was Dropbox vom anderen PC gebracht hat, kommt sofort ins Fenster */
void BandProcessor::syncPruefen()
{
    if (syncOrt() == juce::File()) return; const bool da = syncDa();
    if (da != syncWar) { if (da && syncWarSchon) { /* war weg und ist wieder da: mitnehmen, was inzwischen hier geaendert wurde */ int n = 0, k = 0; mische (ordner(), daten(), einstellung ("_Sync.txt").getLastModificationTime(), n, k); } syncWar = da; if (syncWarSchon || ! da) syncMelden(); syncWarSchon = true; devStand = 0; }
    if (! da) return;
    { auto f = geteiltDatei(); const auto z = f.getLastModificationTime().toMilliseconds() + f.getSize(); if (z != gtZeit) { const String x = f.loadFileAsString(); if (x.isEmpty() || juce::JSON::parse (x).isObject()) { const juce::ScopedLock l (cacheL); gtZeit = z; if (x.isNotEmpty() && x != gtText) { gtText = x; gtNeu = true; } } } }
    if (gtNeu) juce::MessageManager::callAsync ([this, w = lebt] { if (! *w || ! anUI) return; String x; { const juce::ScopedLock l (cacheL); if (! gtNeu.exchange (false)) return; x = gtText; } anUI ("geteilt", x); });
    juce::int64 st = 1; for (const auto& e : juce::RangedDirectoryIterator (daten().getChildFile ("DEV"), false, "*.json", juce::File::findFiles)) st += e.getModificationTime().toMilliseconds() % 100000007 + e.getFile().getFileName().hashCode64() % 1000003 + e.getFileSize();
    if (st != devStand) { const bool erst = devStand == 0; devStand = st; if (! erst) devLesen(); }
}
/** zwei Staende zusammenfuehren, a kommt nach b. Von zwei verschiedenen Fassungen gilt die bearbeitete, bei zwei bearbeiteten die neuere. Die andere kommt in den Ordner "Sicherung" auf diesem PC */
void BandProcessor::mische (const juce::File& a, const juce::File& b, juce::Time seit, int& neu, int& doppelt)
{
    const auto sich = ordner().getChildFile ("Sicherung").getChildFile (juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S")); auto weglegen = [&] (const juce::File& f, const juce::File& wurzel) { auto z = sich.getChildFile (wurzel == a ? "Dieser PC" : "Dropbox").getChildFile (f.getRelativePathFrom (wurzel)); z.getParentDirectory().createDirectory(); ++doppelt; return f.copyFileTo (z); };
    auto rein = [&] (const juce::File& f, const juce::File& z) { z.getParentDirectory().createDirectory(); if (f.copyFileTo (z)) ++neu; }; struct Fass { juce::File f; bool g; juce::Time z; String t; };
    auto liste = [&] (const juce::File& o) { std::map<String, Fass> M; auto w = o.getChildFile ("Sessions"); if (w.isDirectory()) for (const auto& e : juce::RangedDirectoryIterator (w, true, "*.session", juce::File::findFiles)) { const auto f = e.getFile(); if (konfliktKopie (f.getFullPathName())) continue; const String t = f.loadFileAsString(); const auto v = juce::JSON::parse (t); if (! v.isObject()) continue; String k = v["key"].toString(); if (k.isEmpty()) k = f.getRelativePathFrom (w); if (M.count (k)) k << "~" << f.getRelativePathFrom (w); M[k] = { f, (bool) v["geaendert"] || (bool) v["eigen"], f.getLastModificationTime(), t }; } return M; };
    juce::StringArray weg; const var gem = juce::JSON::parse (b.getChildFile ("Patterns und Sounds.json"))["weg"]; if (auto* w = gem.getArray()) for (auto& x : *w) weg.add (x.toString());
    auto A = liste (a), B = liste (b);
    for (auto& [k, x] : A)
    {
        if (schluss) return; if (x.z < seit) continue; auto i = B.find (k); auto z = b.getChildFile (x.f.getRelativePathFrom (a));
        if (i == B.end()) { if (! x.g && weg.contains (k)) continue; if (z.exists()) z = z.getNonexistentSibling(); rein (x.f, z); continue; }
        auto& y = i->second; if (x.t == y.t) continue; const bool hier = x.g != y.g ? x.g : x.z > y.z;
        if (hier) { if (y.g && ! weglegen (y.f, b)) continue; if (z != y.f && z.exists()) z = y.f; rein (x.f, z); if (z != y.f) y.f.deleteFile(); } else if (x.g) weglegen (x.f, a);
    }
    for (auto& f : a.getChildFile ("DEV").findChildFiles (juce::File::findFiles, true, "*"))
    {
        if (f.getLastModificationTime() < seit || konfliktKopie (f.getFullPathName())) continue; auto z = b.getChildFile (f.getRelativePathFrom (a)); const bool gibt = z.existsAsFile(); if (f.hasFileExtension ("session")) { if (! gibt) rein (f, z); continue; } if (! f.hasFileExtension ("json")) continue;
        const String t = f.loadFileAsString(); if (gibt && z.loadFileAsString() == t) continue; const auto v = juce::JSON::parse (t); if (! v.isObject()) continue;
        if (f.getFileName() == "status.json") { if (! gibt) { rein (f, z); continue; } auto w = juce::JSON::parse (z); const bool hier = f.getLastModificationTime() > z.getLastModificationTime(); auto o = (hier ? v : w).clone(); const auto& u = hier ? w : v; for (auto* k : { "status", "notiz", "pat" }) if (auto* q = u[k].getDynamicObject()) { if (! o[k].isObject()) o.getDynamicObject()->setProperty (k, var (new juce::DynamicObject())); for (auto& p : q->getProperties()) if (! o[k].hasProperty (p.name)) o[k].getDynamicObject()->setProperty (p.name, p.value); } weglegen (f, a); --doppelt; if (z.replaceWithText (juce::JSON::toString (o, true))) ++neu; continue; }
        /* ein Entwurf, der aelter ist als die gespeicherte Session drueben, ist ueberholt */ if (auto i = B.find (v["k"].toString()); i != B.end() && i->second.z > f.getLastModificationTime()) { weglegen (f, a); continue; }
        if (! gibt) rein (f, z); else if (f.getLastModificationTime() > z.getLastModificationTime()) { if (weglegen (z, b)) rein (f, z); } else weglegen (f, a);
    }
    for (auto& f : a.getChildFile ("Eigene Drums").findChildFiles (juce::File::findFiles, true, "*")) { auto z = b.getChildFile (f.getRelativePathFrom (a)); if (! z.exists()) rein (f, z); }
}
void BandProcessor::verbinde (juce::File z)
{
    if (z == ordner() || z.isAChildOf (ordner())) { syncMelden (String (juce::CharPointer_UTF8 ("Nimm einen Ordner in deiner Dropbox, nicht den vom Plugin."))); return; }
    if (z.getFileName() != "Session Director" && ! z.getChildFile ("Sessions").isDirectory()) z = z.getChildFile ("Session Director");
    if (! z.createDirectory().wasOk() || ! z.hasWriteAccess()) { syncMelden (String (juce::CharPointer_UTF8 ("In diesen Ordner l\xc3\xa4sst sich nicht schreiben."))); return; }
    const bool leer = ! z.getChildFile ("Sessions").isDirectory(); int neu = 0, dop = 0; mische (daten(), z, juce::Time(), neu, dop); if (schluss) return;
    if (! einstellung ("_Sync.txt").replaceWithText (z.getFullPathName())) { syncMelden (String (juce::CharPointer_UTF8 ("Die Einstellung lie\xc3\x9f sich nicht speichern."))); return; } { const juce::ScopedLock l (syncL); syncPfad = z.getFullPathName(); syncGelesen = true; }
    syncWar = syncWarSchon = true; devStand = 0; { const juce::ScopedLock l (cacheL); gtZeit = -1; gtText = geteiltDatei().loadFileAsString(); gtNeu = false; }
    const var v = obj ({ { "text", gtText } }); juce::MessageManager::callAsync ([this, v, w = lebt] { if (*w && anUI) anUI ("geteiltNeu", v); });
    dStand = 0; scanne (true); devLesen(); eigenerListenlauf(); notiere ("Abgleich verbunden: " + String (neu) + " uebernommen, " + String (dop) + " doppelt");
    syncMelden (leer ? String (juce::CharPointer_UTF8 ("Verbunden. Dein Stand liegt jetzt in der Dropbox.")) : String (juce::CharPointer_UTF8 ("Verbunden. Beide St\xc3\xa4nde sind zusammengef\xc3\xbchrt.")) + (dop ? String (" ") + String (dop) + String (juce::CharPointer_UTF8 (" \xc3\xa4ltere Fassungen liegen im Ordner Sicherung.")) : String()));
}
/** Verbindung loesen: der gemeinsame Stand bleibt auch auf diesem PC */
void BandProcessor::trenne()
{
    if (syncDa()) { const auto von = daten(); /* der alte Stand hier wird zur Sicherung, damit nichts Geloeschtes wiederkommt */ const auto s = ordner().getChildFile ("Sicherung").getChildFile (juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S") + " getrennt"); s.createDirectory(); bool ok = true; for (auto* n : { "Sessions", "DEV", "Eigene Drums" }) { auto h = ordner().getChildFile (n); auto q = von.getChildFile (n); if (! q.isDirectory()) continue; if (h.exists()) ok = h.moveFileTo (s.getChildFile (n)) && ok; if (ok) ok = q.copyDirectoryTo (h) && ok; } if (! ok) { syncMelden (String (juce::CharPointer_UTF8 ("Das Trennen hat nicht geklappt. Ist noch eine Datei offen?"))); return; } }
    einstellung ("_Sync.txt").deleteFile(); { const juce::ScopedLock l (syncL); syncPfad = {}; syncGelesen = true; } { const juce::ScopedLock l (cacheL); gtText = {}; gtNeu = false; gtZeit = -1; } konflikte = 0; syncWarSchon = syncWar = false; dStand = 0; scanne (true); devLesen(); syncMelden (String (juce::CharPointer_UTF8 ("Getrennt. Der Stand liegt jetzt nur noch auf diesem PC.")));
}
// ---- Sessions als Dateien: Sessions/Genre/Name.session
/** nur im Hintergrund: listet den Ordner einmal auf und liest allein die Dateien, die neu oder geaendert sind */
bool BandProcessor::scanne (bool immer)
{
    const double a = juce::Time::getMillisecondCounterHiRes(); auto o = daten().getChildFile ("Sessions"); juce::Array<var> A; juce::int64 st = 1; int neu = 0, kk = 0; std::map<String, Gelesen> G; syncPruefen();
    if (o.isDirectory()) for (const auto& e : juce::RangedDirectoryIterator (o, true, "*.session", juce::File::findFiles)) { if (schluss) return false; const auto f = e.getFile(); const auto p = f.getFullPathName(); const auto z = e.getModificationTime().toMilliseconds(); const auto gr = e.getFileSize(); if (gr > 2000000) continue; if (konfliktKopie (p)) { ++kk; continue; } st += z % 100000007 + p.hashCode64() % 1000003 + gr; auto i = gelesen.find (p); auto& q = G[p]; if (i != gelesen.end() && i->second.zeit == z && i->second.gr == gr) q = std::move (i->second); else { q.zeit = z; q.gr = gr; q.text = f.loadFileAsString(); ++neu; } A.add (juce::Array<var> { f.getRelativePathFrom (o).replaceCharacter ('\\', '/'), q.text }); }
    if (kk != konflikte) { konflikte = kk; syncMelden(); } gelesen = std::move (G); const bool anders = st != dStand; dStand = st; const double d = juce::Time::getMillisecondCounterHiRes() - a; if (neu || d > 500) notiere (String (A.size()) + " Sessions, davon " + String (neu) + " gelesen in " + String (juce::roundToInt (d)) + " ms"); if (! anders && ! immer) return false;
    const var v = obj ({ { "l", A }, { "ort", o.getFullPathName() } }); { const juce::ScopedLock l (cacheL); dCache = v; } juce::MessageManager::callAsync ([this, v, w = lebt] { if (*w && anUI) anUI ("dateien", v); }); return true;
}
void BandProcessor::dateiSchreiben (const var& d)
{
    imHintergrund ([this, d]
    {
        auto o = daten().getChildFile ("Sessions"); auto pfad = [&] (const String& p) { juce::StringArray t; t.addTokens (p, "/", ""); auto f = o; for (int i = 0; i < juce::jmin (2, t.size()); ++i) { auto n = juce::File::createLegalFileName (t[i]).trim(); while (n.startsWithChar ('.')) n = n.substring (1); if (n.isEmpty()) n = "Ohne Namen"; f = f.getChildFile (n); } return f; };
        bool ok = true; if (auto* a = d["schreib"].getArray()) for (auto& x : *a) { auto f = pfad (x[0].toString()); ok &= f.getParentDirectory().createDirectory().wasOk() && f.replaceWithText (x[1].toString()); gelesen.erase (f.getFullPathName()); }
        if (auto* a = d["weg"].getArray()) for (auto& x : *a) { auto f = pfad (x.toString()); if (f.existsAsFile() && f.hasFileExtension ("session")) { if (! f.moveToTrash()) f.deleteFile(); if (f.getParentDirectory() != o && f.getParentDirectory().getNumberOfChildFiles (juce::File::findFilesAndDirectories) == 0) f.getParentDirectory().deleteFile(); } }
        if (! ok) juce::MessageManager::callAsync ([this, w = lebt] { if (*w && anUI) anUI ("hinweis", String (juce::CharPointer_UTF8 ("Die Datei lie\xc3\x9f sich nicht schreiben. Ist der Ordner Dokumente freigegeben?"))); }); scanne (true);
    });
}
void BandProcessor::storyImport (const juce::Array<juce::File>& L)
{
    imHintergrund ([this, L]
    {
        auto o = daten().getChildFile ("Sessions"); int n = 0; for (auto& f : L) { auto v = juce::JSON::parse (f); if (! v.isObject() || (v["art"].toString() != "Session" && v["art"].toString() != "Story")) continue; auto g = juce::File::createLegalFileName (v["g"].toString()).trim(); auto z = o.getChildFile (g.isEmpty() ? String ("Eigene") : g); z.createDirectory(); auto ziel = z.getChildFile (f.getFileNameWithoutExtension() + ".session"); if (ziel != f && f.copyFileTo (ziel)) ++n; else if (ziel == f) ++n; }
        scanne (true); juce::MessageManager::callAsync ([this, n, w = lebt] { if (*w && anUI) anUI ("hinweis", n == 0 ? String (juce::CharPointer_UTF8 ("Das war keine Session-Datei von Session Director.")) : n == 1 ? String ("Session importiert.") : String (n) + " Sessions importiert."); });
    });
}
void BandProcessor::eigenerListenlauf() { const var v = eigeneListe(); { const juce::ScopedLock l (cacheL); eCache = v; } juce::MessageManager::callAsync ([this, v, w = lebt] { if (*w && anUI) anUI ("eigeneDrums", v); }); }
// ---- eigene Kick- und Snare-Aufnahmen
var BandProcessor::eigeneListe() { auto o = daten().getChildFile ("Eigene Drums"); juce::Array<var> r; for (auto* n : { "Kicks", "Snares" }) { juce::Array<var> a; for (auto& f : o.getChildFile (n).findChildFiles (juce::File::findFiles, false, "*.wav;*.aif;*.aiff;*.flac")) a.add (f.getFileName()); r.add (a); } return r; }
std::shared_ptr<const ba::Eigen> BandProcessor::eigenerSchlag (const String& ord, const String& name)
{
    if (name.isEmpty()) return {}; auto f = daten().getChildFile ("Eigene Drums").getChildFile (ord).getChildFile (juce::File::createLegalFileName (name)); if (! f.existsAsFile()) return {}; auto& c = eigenC[f.getFullPathName()]; if (c.second && c.first == f.getLastModificationTime()) return c.second;
    juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f)); if (! r || r->lengthInSamples < 64 || r->sampleRate < 8000) return {}; const int n = (int) juce::jmin<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 4)); juce::AudioBuffer<float> a (2, n + 8); a.clear(); r->read (&a, 0, n, 0, true, true); if (r->numChannels < 2) a.copyFrom (1, 0, a, 0, 0, n);
    const double q = r->sampleRate / 48000.; const int m = (int) (n / q); juce::AudioBuffer<float> b (2, m + 8); b.clear(); if (std::abs (q - 1) < 1e-6) for (int k = 0; k < 2; ++k) b.copyFrom (k, 0, a, k, 0, juce::jmin (n, m)); else for (int k = 0; k < 2; ++k) { juce::LagrangeInterpolator li; li.process (q, a.getReadPointer (k), b.getWritePointer (k), juce::jmax (0, m - 8)); }
    const float pk = b.getMagnitude (0, m); if (pk < 1e-4f) return {}; int an = 0; while (an < m && std::abs (b.getSample (0, an)) < .06f * pk && std::abs (b.getSample (1, an)) < .06f * pk) ++an; an = juce::jmax (0, an - 40); struct Mem { std::vector<int16_t> d; ba::Eigen v; }; auto M = std::make_shared<Mem>(); M->d.resize ((size_t) (m - an) * 2); double e = 0; for (int i = an; i < m; ++i) for (int k = 0; k < 2; ++k) { const float x = b.getSample (k, i) / pk; if (i < an + 16800) e += x * x; M->d[(size_t) (i - an) * 2 + (size_t) k] = (int16_t) juce::roundToInt (x * 32000 * juce::jmin (1.f, (float) (m - i) / 400.f)); }
    ba::Smp s; s.d = M->d.data(); s.ch = 2; s.n = m - an; s.an = 40; s.g = 1.f / 32000.f; s.rms = (float) std::sqrt (e / 33600.) ; s.rr = 1; M->v.push_back (s); c = { f.getLastModificationTime(), std::shared_ptr<const ba::Eigen> (M, &M->v) }; return c.second;
}
/** Klang einer Spur. o = Einstellungen der Spur, k = ganze Konfiguration (alte Songs hatten manches dort) */
void BandProcessor::klangLesen (ba::Settings& N, int i, const var& o, const var& k)
{
    using J = juce::Identifier; auto w = [&] (const char* n) { const auto v = o[J (n)]; return v.isVoid() ? k[J (n)] : v; }; auto z = [&] (const char* n, double a) { const auto v = o[J (n)]; return (float) (v.isVoid() ? a : (double) v); }; auto g = [&] (const char* n, double a) { const auto v = w (n); return (float) (v.isVoid() ? a : (double) v); }; auto feld = [&] (const char* n, float* q, int m) { const var v = w (n); if (auto* l = v.getArray()) for (int j = 0; j < juce::jmin (m, l->size()); ++j) q[j] = (float) (double) (*l)[j]; };
    N.drive[i] = z ("drive", .5); N.tief[i] = z ("tief", .5); N.hell[i] = z ("hell", .5); N.attack[i] = (z ("attack", .5) - .5f) * 2; N.komp[i] = z ("komp", .3); N.hall[i] = z ("hall", .3); N.hallL[i] = juce::jlimit (0.f, 1.f, z ("hallL", .5)); N.delay[i] = z ("delay", 0) * .7f; N.druck[i] = z ("druck", 0); N.klang[i] = (int) z ("klang", 0); feld ("syn", N.syn[i], 6); N.eqAn[i] = (bool) o["eqAn"]; if (auto* e = o["eq"].getArray()) for (int j = 0; j < juce::jmin (4, e->size()); ++j) N.eq[i][(size_t) j] = { (float) (double) (*e)[j][0], (float) (double) (*e)[j][1], (float) (double) (*e)[j][2] };
    if (i == ba::iGtr) { N.gtrDbl = (int) g ("gtrDbl", 1); N.gtrDblS = (int) z ("gtrDblS", 0); N.gAmp = juce::jlimit (0, 4, (int) z ("gAmp", 0)); N.cab = (int) g ("cab", 2); N.mic = g ("mic", .35); } if (i == ba::iAco) N.dbl = (int) g ("dbl", 1); if (i == ba::iBass) { N.bassArt = (int) g ("bassArt", 0); N.bassAmp = juce::jlimit (0, 3, (int) g ("bassAmp", 0)); N.cabB = (int) z ("cab", 2); N.micB = z ("mic", .35); }
    if (i == ba::iDrums) { N.kit = juce::jlimit (0, 2, (int) g ("kit", 0)); N.ekit = juce::jlimit (0, ba::kElektro - 1, (int) g ("ekit", 0)); N.metal = juce::jlimit (0.f, 1.f, g ("metal", .5)); N.kickH = juce::jlimit (0.f, 1.f, z ("kickH", 1)); N.snH = juce::jlimit (0.f, 1.f, z ("snH", 0)); N.snL = juce::jlimit (0.f, 1.f, z ("snL", .4)); feld ("dPeg", N.dPeg, 8); feld ("dAtt", N.dAtt, 8); feld ("dSus", N.dSus, 8); feld ("dTon", N.dTon, 8); int j = 0; for (auto* n : { "kick", "snare" }) { N.wahl[j] = juce::jlimit (-1, 119, (int) z (n, 0)); if (N.wahl[j] < 0) { N.eig[j] = eigenerSchlag (j ? "Snares" : "Kicks", o[J (j ? "snareF" : "kickF")].toString()); if (! N.eig[j]) N.wahl[j] = 0; } ++j; } if (auto* w = o[J ("dSet")].getArray()) for (int q = 2; q < juce::jmin (8, w->size()); ++q) N.wahl[q] = juce::jlimit (0, 119, (int) (*w)[q]); }
    if (i == ba::iEns) { feld ("sPeg", N.sPeg, 5); feld ("sPan", N.sPan, 5); } if (i == ba::iChor) { feld ("cPeg", N.cPeg, 4); N.vokal = juce::jlimit (-1, 3, (int) z ("vokal", -1)); } if (i == ba::iKiese) { feld ("kPeg", N.kPeg, 4); N.kVokal = juce::jlimit (-1, 5, (int) z ("vokal", -1)); } if (i == ba::iPulse) { N.pTon = juce::jlimit (0, 2, (int) z ("pTon", 0)); N.pWurf = juce::jlimit (1, 9999, (int) z ("pWurf", 1)); }
}
static std::vector<ba::Clip> clipsLesen (const var& l, int inst)
{
    std::vector<ba::Clip> R; if (auto* o = l.getArray()) for (auto& c : *o) { if (c.size() < 7) continue; ba::Clip q; q.a = c[0]; q.b = c[1]; q.lv = juce::jlimit (0.f, 1.f, (float) (double) c[2]); q.pat = juce::jlimit (0, juce::jmax (0, ba::patCount (inst) - 1), (int) c[3]); q.seed = (int) c[4]; q.tempo = juce::jlimit (-1, 1, (int) c[5]); q.up = juce::jlimit (-12, 12, (int) c[6]); if (auto* e = c.size() > 7 ? c[7].getArray() : nullptr) for (auto& x : *e) { if (x.size() < 7) continue; ba::Edit y; y.k = (int) x[5]; const bool lern = y.k >= ba::kNote && y.k <= ba::kTon; y.b = juce::jlimit (0, lern ? 63 : 3, (int) x[0]); y.p = juce::jlimit (0.f, 3.99f, (float) (double) x[1]); y.d = juce::jlimit (.05f, 16.f, (float) (double) x[2]); y.v = juce::jlimit (lern && y.k != ba::kNote ? -1.f : .05f, 1.f, (float) (double) x[3]); if (x.size() > 7 && ! x[7].isVoid()) y.art = juce::jlimit (-1, 9, (int) x[7]); y.neu = (bool) x[4]; if (! lern) y.k = juce::jlimit (-99, 111, (int) x[5]); if (y.k == ba::kLeer || y.k == ba::kLoch) y.neu = false; else y.k = juce::jmax (-8, y.k); y.ref = juce::jlimit (0, 120, (int) x[6]); q.ed.push_back (y); } if (c.size() > 8) q.vor = juce::jlimit (0., 128., (double) c[8]); if (c.size() > 9) q.ein = juce::jlimit (0., q.vor, (double) c[9]); if (q.b > q.a && q.a >= 0) R.push_back (q); } return R;
}
void BandProcessor::lesen (const var& k)
{
    using J = juce::Identifier; ba::Settings G; auto f = [&] (const var& o, const char* n, double a) { const auto v = o[J (n)]; return v.isVoid() ? a : (double) v; }; auto z = [&] (const var& o, const char* n, double a) { return (float) f (o, n, a); }; const bool neuV = (int) k["kv"] >= 3;
    ausZiel = (float) juce::jlimit (0., 2., f (k, "aus", 1));
    if (auto* p = k["parts"].getArray()) for (auto& x : *p) { ba::Part q; q.a = x[0]; q.b = x[1]; q.art = juce::jlimit (0, 8, (int) x[2]); if (q.b > q.a) G.parts.push_back (q); }
    if (auto* p = k["ueb"].getArray()) for (auto& x : *p) if (x.size() > 1) { ba::Weg w; w.a = juce::jmax (0., (double) x[0]); w.b = (double) x[1]; w.vorgabe = x.size() > 2 && (int) x[2] != 0; if (w.b >= w.a) G.wege.push_back (w); }
    if (auto* t = k["ton"].getArray()) if (t->size() > 1) { G.tonR = juce::jlimit (0, 11, (int) (*t)[0]); G.tonM = (int) (*t)[1] != 0; } G.kino = z (k, "kino", .4); G.master = z (k, "master", .82); G.deharsh = z (k, "deharsh", .6); float su[5] { 0, 0, 0, .35f, 0 }; if (auto* l = k["sum"].getArray()) for (int i = 0; i < juce::jmin (5, l->size()); ++i) su[i] = (float) (double) (*l)[i]; G.sumTief = su[0]; G.sumMitte = su[1]; G.sumAir = su[2]; G.sumGlue = su[3]; G.sumDruck = su[4]; G.bpm = S[0].bpm;
    std::vector<ba::Settings> N { G }; std::vector<Spur> SP; if (auto* b = k["tracks"].getArray()) for (auto& m : *b)
    {
        ba::Slot s; s.inst = ba::instOf (m["id"].toString().toStdString()); if (s.inst < 0) continue; int lay = 0; while (lay < (int) N.size()) { bool da = false; for (auto& x : N[(size_t) lay].band) da |= x.inst == s.inst; if (! da) break; ++lay; } if (! m["lay"].isVoid()) { const int w = juce::jlimit (0, ba::Buehne::MAX - 1, (int) m["lay"]); bool da = false; if (w < (int) N.size()) for (auto& x : N[(size_t) w].band) da |= x.inst == s.inst; if (! da) lay = w; } if (lay >= ba::Buehne::MAX) continue; while ((int) N.size() <= lay) { N.push_back (G); N.back().lay = (int) N.size() - 1; } auto& T = N[(size_t) lay];
        s.vol = z (m, "vol", .78); s.pan = juce::jlimit (-1.f, 1.f, z (m, "pan", 0)); s.mute = m["mute"]; s.solo = m["solo"]; s.uA = juce::jlimit (0.f, 1.f, z (m, "ua", .35)); s.uT = juce::jlimit (.1f, 1.f, z (m, "ut", .7)); s.virt = z (m, "virt", .5); s.human = z (m, "human", .7) * 1.15f; T.human[s.inst] = s.human; if (neuV) if (auto* o = m["kurve"].getArray()) for (auto& x : *o) s.kurve.push_back (juce::jlimit (0.f, 1.f, (float) (double) x));
        if (auto* o = m["tm"].getArray()) for (auto& x : *o) if (x.size() > 7) { ba::TeilMix t; t.a = x[0]; t.b = x[1]; t.vol = juce::jlimit (0.f, 3.f, (float) (double) x[2]); for (int q = 0; q < juce::jmin (8, x.size() - 3); ++q) t.d[q] = juce::jlimit (-1.f, 1.f, (float) (double) x[3 + q]) * (q == 4 ? .7f : 1.f); T.tm[s.inst].push_back (t); } s.clips = clipsLesen (m["clips"], s.inst); for (auto& c : s.clips) if (const double v = ba::vorlaufVon (s.clips, c); v > 0) T.an[s.inst].push_back ({ c.a - v, c.a, v <= 1 && (s.inst == ba::iDrums || s.inst == ba::iBass || s.inst == ba::iGtr) ? .72f : .60f, juce::jmin (v, c.ein), [&] { double luft = 1; for (auto& q : s.clips) if (q.a < c.a - 1e-6) luft = juce::jmin (luft, c.a - v - q.b); return juce::jlimit (0., .08, luft); }() }); klangLesen (T, s.inst, m["snd"].isObject() ? m["snd"] : k["snd"][J (ba::instId (s.inst))], k); if (auto* o = m["kt"].getArray()) for (auto& x : *o) if (x.size() > 2) { auto q = std::make_shared<ba::Settings>(); klangLesen (*q, s.inst, x[2], k); T.kt[s.inst].push_back ({ (double) x[0], (double) x[1], std::move (q) }); } String u = m["u"].toString(); if (u.isEmpty()) u = m["id"].toString(); SP.push_back ({ u, m["name"].toString(), lay, s.inst }); T.band.push_back (std::move (s));
    }
    src = (int) f (k, "src", 0); start = juce::jmax (1, (int) f (k, "start", 1)); wurf = (uint64_t) juce::jmax (1, (int) f (k, "wurf", 1)); takte = juce::jlimit (1, 900, (int) f (k, "takte", 32)); schleife = k["schleife"].isVoid() || (bool) k["schleife"]; probe = k["probe"];
    eigene.clear(); if (auto* c = k["cells"].getArray()) for (auto& x : *c) { ba::Chord q; q.leer = true; q.name = "-"; const auto t = x.toString(); if (t.isNotEmpty() && t != "-") ba::parseChord (t.toStdString(), q); eigene.push_back (q); } demo.clear(); if (auto* c = k["demo"].getArray()) for (auto& x : *c) { ba::Chord q; if (ba::parseChord (x.toString().toStdString(), q)) demo.push_back (q); } korr.clear(); if (auto* c = k["korr"].getDynamicObject()) for (auto& p : c->getProperties()) korr[p.name.toString().substring (1).getIntValue()] = p.value.toString();
    std::set<int> A, B; for (auto& x : S) for (auto& b : x.band) A.insert (b.inst); for (auto& x : N) for (auto& b : x.band) B.insert (b.inst); S = std::move (N); spuren = std::move (SP); eng.setSettings (S); schmutz = true; if (A != B && pack.ok()) warm();
}
/** Noten eines Musters ueber vier Takte, so wie sie an dieser Stelle im Song klingen: fuer den Noten-Editor und die Bilder der Variationen */
void BandProcessor::noten (const var& d)
{
    if (! anUI) return; const int inst = ba::instOf (d["id"].toString().toStdString()); if (inst < 0) return; const int a = juce::jmax (0, (int) d["a"]); std::vector<ba::Chord> K; for (int i = 0; i < 8; ++i) { ba::Chord c; c.leer = true; const size_t q = (size_t) (a * 2 + i); if (q < C.size()) c = C[q]; if (c.leer) { for (size_t j = juce::jmin (q, C.size()); j-- > 0 && c.leer;) c = C[j]; } if (c.leer && ! demo.empty()) c = demo[q % demo.size()]; if (c.leer) ba::parseChord ("C", c); K.push_back (c); }
    /* DEV: feste Akkorde statt der Stelle im Song, damit das Bild im Notenfenster stehen bleibt */ if (auto* f = d["ch"].getArray()) if (f->size() > 0) for (int i = 0; i < 8; ++i) { ba::Chord c; if (ba::parseChord ((*f)[i % f->size()].toString().toStdString(), c)) K[(size_t) i] = c; }
    std::vector<ba::Settings> V; int ziel = 0; for (auto& x : S) for (auto& b : x.band) if (b.inst == ba::iGtr && inst != ba::iGtr) { ba::Settings g = x; g.band = { b }; g.band[0].clips.clear(); for (auto c : b.clips) { c.a -= a; c.b -= a; if (c.b <= 0 || c.a >= 4) continue; c.a = juce::jmax (0., c.a); g.band[0].clips.push_back (c); } g.band[0].kurve.clear(); g.parts.clear(); g.lay = (int) V.size(); V.push_back (g); break; }
    ba::Settings T = S[0]; { ba::Tonart t = S[0].tonR >= 0 ? ba::Tonart { S[0].tonR, S[0].tonM } : tonAus (d["ch"].isArray() ? K : C.empty() ? K : C); if (auto* q = d["ton"].getArray()) if (q->size() > 1) t = { juce::jlimit (0, 11, (int) (*q)[0]), (int) (*q)[1] != 0 }; T.tonR = t.root; T.tonM = t.moll; } const bool fest = ba::basisNr (inst, (int) d["pat"]) >= 0; const ba::Tonart TT { T.tonR, T.tonM }; T.band.clear(); T.parts = { { 0, 4, juce::jlimit (0, 8, (int) d["teil"]) } }; klangLesen (T, inst, d["snd"], konfig); ba::Slot s; s.inst = inst; s.uA = d["ua"].isVoid() ? .35f : (float) (double) d["ua"]; s.uT = .3f; juce::Array<var> c { 0, 4, d["lv"].isVoid() ? var (.7) : d["lv"], d["pat"], d["seed"], 0, d["up"], d["ed"] }; juce::Array<var> cl; cl.add (var (c)); s.clips = clipsLesen (var (cl), inst); T.band.push_back (s); for (auto& q : s.clips) for (auto& y : q.ed) if (y.k == ba::kLeer || y.k >= ba::kNote) { T.wege = { { 4, 4 } }; break; } ziel = (int) V.size(); T.lay = 0; V.push_back (T); auto P = planerN.alle (V, K, wurf);
    juce::Array<var> N; std::set<std::pair<int, int>> da; for (auto& e : P[(size_t) ziel]->ev[inst]) { if (e.t >= 16 - 1e-6 || N.size() > 700) continue; const int tk = juce::roundToInt (e.t * 48); if (! da.insert ({ tk, e.note }).second) continue; int n = e.note; double t0 = e.t, len = e.d; juce::ignoreUnused (t0); N.add (juce::Array<var> { juce::roundToInt (e.t * 1000) / 1000., juce::roundToInt (juce::jmin (16 - e.t, len) * 1000) / 1000., n, juce::roundToInt (e.vel * 100) / 100., ba::artVon (e) }); }
    juce::Array<var> ch, pc, sk; auto L0 = ba::scaleOf (K); for (auto& c0 : K) { const ba::Chord c2 = fest ? ba::akkordVon (TT) : c0; ch.add (String (c0.name)); juce::Array<var> p, q; for (int i : c2.iv) p.add ((c2.root + i) % 12); auto L = fest ? ba::leiterVon (TT) : ba::localScale (L0, c2); int n = c2.root + 60; for (int i = 0; i < 7; ++i) { q.add (n % 12); n = ba::step (n, 1, L); } pc.add (p); sk.add (q); } anUI ("noten", obj ({ { "nr", d["nr"] }, { "n", N }, { "ch", ch }, { "pc", pc }, { "sk", sk }, { "ton", tonName (TT) } }));
}
var BandProcessor::spektrum()
{
    auto* o = new juce::DynamicObject(); static std::vector<float> fen = [] { std::vector<float> w (4096); for (size_t i = 0; i < w.size(); ++i) w[i] = (float) (.5 - .5 * std::cos (2 * ba::kPi * (double) i / 4095)); return w; }(); std::vector<float> x (8192); for (auto& u : spekU)
    {
        const ba::Ring* r = nullptr; if (u == "sum") r = &eng.ring; else for (auto& s : spuren) if (s.u == u && s.lay < eng.anzahl()) r = &eng.e[(size_t) s.lay]->ring[s.inst]; if (! r || r->d.empty()) continue; std::fill (x.begin(), x.end(), 0.f); r->lies (x.data()); for (size_t i = 0; i < 4096; ++i) x[i] *= fen[i]; ba::spektrumVon (x, 4096); juce::Array<var> A; auto& g = spekG[u]; if (g.size() != 72) g.assign (72, 0.f);
        for (int b = 0; b < 72; ++b) { const double f0 = 25 * std::pow (720., (b - .5) / 71.), f1 = 25 * std::pow (720., (b + .5) / 71.); const double i0 = f0 / sr * 4096, i1 = f1 / sr * 4096; float m = 0; if (i1 - i0 < 1.2) { const int i = (int) ((i0 + i1) / 2); const float q = (float) ((i0 + i1) / 2 - i); m = x[(size_t) i] * (1 - q) + x[(size_t) i + 1] * q; } else for (int i = (int) i0; i <= (int) i1 && i < 2047; ++i) m = juce::jmax (m, x[(size_t) i]); const float db = 20 * std::log10 (m / 1024.f + 1e-6f) + 4.5f * (float) (std::log2 ((f0 + f1) / 2 / 1000.)) * .66f; const float v = juce::jlimit (0.f, 1.f, (db + 78) / 72); g[(size_t) b] = juce::jmax (v, g[(size_t) b] - .055f); A.add (juce::roundToInt (g[(size_t) b] * 100)); }
        o->setProperty (juce::Identifier (u), A);
    }
    return var (o);
}
std::vector<ba::Chord> BandProcessor::zellen()
{
    std::vector<ba::Chord> Z; auto lies = [] (const String& s, ba::Chord& c) { return ba::parseChord (s.toStdString(), c); }; ba::Chord leer; leer.leer = true; leer.name = "-";
    if (src == 0) { if (eigene.empty()) return Z; for (int i = 0; i < takte * 2; ++i) Z.push_back ((size_t) i < eigene.size() ? eigene[(size_t) i] : schleife ? eigene[(size_t) i % eigene.size()] : leer); }
    else if (src == 1) { if (anker.segs.empty()) return Z; const double e = juce::jmin (4800., anker.ende()); for (int i = 0; i * 2 < e - .5; ++i) { ba::Chord c = leer; const int k = anker.at (i * 2 + 1.); if (k >= 0) lies (kmchord::chordName (k), c); Z.push_back (c); } }
    else { if (midiZellen.empty()) return Z; const int e = midiZellen.rbegin()->first + 2; ba::Chord l = leer; for (int i = 0; i < juce::jmin (2400, e + (e & 1)); ++i) { auto it = midiZellen.find (i); if (it != midiZellen.end()) lies (it->second, l); Z.push_back (l); } } if (src > 0) for (auto& q : korr) if (q.first >= 0 && q.first < (int) Z.size()) { if (q.second.isEmpty() || q.second == "-") Z[(size_t) q.first] = leer; else lies (q.second, Z[(size_t) q.first]); } if (Z.size() % 2) Z.push_back (Z.back()); return Z;
}
void BandProcessor::planen()
{
    schmutz = false; C = zellen(); istDemo = false; bool leer = true; for (auto& c : C) leer &= c.leer; if (leer && ! demo.empty()) { istDemo = true; C.clear(); for (int i = 0; i < takte * 2; ++i) C.push_back (demo[(size_t) i % demo.size()]); }
    const auto echt = C; if (probe && ! C.empty()) { while ((int) C.size() < takte * 2) { ba::Chord l; l.leer = true; C.push_back (l); } for (size_t i = 0; i < C.size(); ++i) if (C[i].leer) { bool da = false; for (size_t j = i; j-- > 0 && ! da;) if (! C[j].leer) { C[i] = C[j]; da = true; } for (size_t j = i + 1; j < C.size() && ! da; ++j) if (! C[j].leer) { C[i] = C[j]; da = true; } if (! da && ! demo.empty()) C[i] = demo[i % demo.size()]; } } // Vorhoeren klingt immer, auch wo der Song noch leer ist
    versatz = src == 0 ? (start - 1) * 4. : 0.; planBpm = (float) hostBpm.load(); for (auto& x : S) x.bpm = planBpm; ende = C.empty() ? takte * 4. : juce::jmin (takte * 4., (double) C.size() * 2); if (C.empty()) { eng.setPlan ({}); strom ({}); } else { const auto P = planer.alle (S, C, wurf); eng.setPlan (P); strom (P); } if (anUI) { const auto m = C; C = echt; anUI ("akk", akkordDaten()); C = m; }
}
/** Noten aller Spuren fuer den Notenstrom, je Note sieben Bytes: Anfang und Laenge in 24stel Schlaegen, Tonhoehe, Staerke. Nur Spuren, an denen sich etwas geaendert hat */
void BandProcessor::strom (const std::vector<std::shared_ptr<ba::Plan>>& P)
{
    if (! anUI) { stromAlt.clear(); return; } auto* o = new juce::DynamicObject(); const var halt (o); std::map<String, String> neu;
    for (auto& s : spuren) { if (s.lay >= (int) P.size() || ! P[(size_t) s.lay]) continue; std::vector<std::array<int, 4>> n; for (auto& e : P[(size_t) s.lay]->ev[s.inst]) n.push_back ({ juce::jlimit (0, 0xffffff, juce::roundToInt (e.t * 24)), juce::jlimit (1, 0xffff, juce::roundToInt (e.d * 24)), juce::jlimit (0, 127, (int) e.note), juce::jlimit (1, 127, juce::roundToInt (e.vel * 127)) }); std::sort (n.begin(), n.end()); juce::MemoryBlock mb; mb.setSize (n.size() * 7); auto* b = (juce::uint8*) mb.getData(); for (auto& x : n) { *b++ = (juce::uint8) (x[0] & 255); *b++ = (juce::uint8) ((x[0] >> 8) & 255); *b++ = (juce::uint8) (x[0] >> 16); *b++ = (juce::uint8) (x[1] & 255); *b++ = (juce::uint8) (x[1] >> 8); *b++ = (juce::uint8) x[2]; *b++ = (juce::uint8) x[3]; } const String t = juce::Base64::toBase64 (mb.getData(), mb.getSize()); if (const auto a = stromAlt.find (s.u); a == stromAlt.end() || a->second != t) o->setProperty (juce::Identifier (s.u), t); neu[s.u] = t; }
    for (auto& a : stromAlt) if (! neu.count (a.first)) o->setProperty (juce::Identifier (a.first), String()); stromAlt.swap (neu); if (o->getProperties().size()) anUI ("strom", halt);
}
/** im Audio-Faden: nur ein Ringpuffer aus Zahlen */
void BandProcessor::merkeMund (double q)
{
    mundZeit += 1; const uint64_t m = eng.mund(); if (std::abs (q - mundAlt) < .008 && (m & 0xffff) == (mundR[(mundW.load (std::memory_order_relaxed) - 1) & 511].m.load (std::memory_order_relaxed) & 0xffff)) return; mundAlt = q; const uint32_t w = mundW.load (std::memory_order_relaxed); mundR[w & 511].q.store (q, std::memory_order_relaxed); mundR[w & 511].m.store (m, std::memory_order_relaxed); mundW.store (w + 1, std::memory_order_release);
}
double BandProcessor::hoerbar() const { return hostSpielt && reaper.kannHoeren() ? reaper.hoerQn() - versatz : hostSpielt || vor ? pos.load() : vorPpq.load(); }
/** Aufnahme und Stelle, die man in diesem Moment hoert: ["XBO;47;0", Millisekunden, dumm] oder null */
var BandProcessor::mundDaten()
{
    if (! (hostSpielt || vor)) return {}; const double h = hoerbar(), g = hostBpm / 60.; const uint32_t w = mundW.load (std::memory_order_acquire); uint64_t m = 0; double d = 0; bool da = false; for (uint32_t k = 1; k <= 500 && k <= w; ++k) { const auto& x = mundR[(w - k) & 511]; const double q = x.q.load (std::memory_order_relaxed); if (q <= h + .01 && h - q < 1.) { m = x.m.load (std::memory_order_relaxed); d = juce::jmax (0., h - q) / g * 1000; da = true; break; } } if (! da && w) m = mundR[(w - 1) & 511].m.load (std::memory_order_relaxed); if (! (m & 1)) return {};
    static const char* A[9] = { "XLA", "XLO", "XOO", "XOP", "XMH", "XOS", "XBO", "XDO", "XDH" }; const int a = (int) (m >> 2 & 15); return juce::Array<var> { a < 9 ? String (A[a]) + ";" + String ((int) (m >> 6 & 127)) + ";" + String ((int) (m >> 13 & 7)) : String ("?"), (int) (m >> 16 & 16383) + juce::roundToInt (d), (m & 2) != 0 };
}
/** alle Pakete und die Figur auf diesem Rechner in eine Datei schreiben. Die alten bleiben liegen, bis der Nutzer sie loescht */
void BandProcessor::packeKomplett()
{
    const auto start = paketDatei; if (start == juce::File() || start.getFileName() == KOMPLETT) { if (anUI) anUI ("hinweis", String (juce::CharPointer_UTF8 ("Deine Samples liegen schon in einer großen Datei."))); return; } if (packt.exchange (true)) return;
    imHintergrund ([this, start]
    {
        using S = juce::File; const auto sag = [this] (const String& t, bool neu = false, juce::File f = {}) { juce::MessageManager::callAsync ([this, t, neu, f, w = lebt] { if (! *w) return; if (anUI) anUI ("hinweis", t); if (neu) ladePaket ({ f }); }); }; const auto U = [] (const char* t) { return String (juce::CharPointer_UTF8 (t)); };
        S T[8] = { start }; for (int k = 1; k < 8; ++k) { const String n = k != 4 ? "BandArchitect_" + String (k >= 5 ? k : k + 1) + ".bapack" : String ("BandArchitect_Kiese.km"); auto wo = suchOrte(); wo.insert (0, start.getParentDirectory()); for (auto& x : imPlugin()) wo.add (x); for (auto& w : wo) { const auto d = w.getChildFile (n); if (T[k] == S() && d.existsAsFile()) T[k] = d; } }
        juce::int64 summe = 0; int zahl = 0; for (auto& f : T) if (f != S()) { summe += f.getSize(); ++zahl; } auto heim = start.getParentDirectory(); /* Downloads ist kein Platz fuer immer */ if (heim == S::getSpecialLocation (S::userHomeDirectory).getChildFile ("Downloads") || ! heim.hasWriteAccess()) { heim = S::getSpecialLocation (S::userDocumentsDirectory).getChildFile ("KieseMusic").getChildFile ("Session Director"); heim.createDirectory(); } const auto ziel = heim.getChildFile (KOMPLETT), tmp = heim.getChildFile ("BandArchitect_Komplett.teil"); const auto lage = [this] (const String& wo, double p, int n = 0, const String& o = {}) { juce::MessageManager::callAsync ([this, wo, p, n, o, w = lebt] { if (*w && anUI) anUI ("kompl", obj ({ { "st", wo }, { "p", p }, { "n", n }, { "o", o } })); }); }; if (heim.getBytesFreeOnVolume() < summe + 50000000) { lage ("weg", 0); sag (U ("Dafür ist nicht genug Platz: Es braucht ") + String ((double) summe / 1e9, 1).replaceCharacter ('.', ',') + " GB."); packt = false; return; }
        bool ok = true; tmp.deleteFile(); { juce::FileOutputStream o (tmp); juce::HeapBlock<char> b (4 << 20); std::vector<char> kopf (4096, 0); std::memcpy (kopf.data(), "BAKOMPL1", 8); const uint32_t n5 = 8; std::memcpy (kopf.data() + 8, &n5, 4); ok = o.openedOk() && o.write (kopf.data(), kopf.size()); juce::int64 pos = 4096, fertigB = 0; int anteil = -1;
            for (int k = 0; k < 8 && ok; ++k) { if (T[k] == S()) continue; juce::FileInputStream i (T[k]); const juce::int64 l = T[k].getSize(); const uint64_t a = (uint64_t) pos, g = (uint64_t) l; std::memcpy (kopf.data() + 16 + 16 * k, &a, 8); std::memcpy (kopf.data() + 24 + 16 * k, &g, 8); juce::int64 m = 0; ok = i.openedOk(); while (ok && m < l) { if (schluss) { ok = false; break; } const int q = i.read (b, 4 << 20); if (q <= 0) { ok = false; break; } ok = o.write (b, (size_t) q); m += q; fertigB += q; const int p = (int) (fertigB * 100 / juce::jmax<juce::int64> (1, summe)); if (p != anteil) { anteil = p; lage ("packt", p); } } pos += l; const int rest = (int) ((4096 - pos % 4096) % 4096); if (ok && rest) { std::vector<char> z ((size_t) rest, 0); ok = o.write (z.data(), z.size()); pos += rest; } }
            if (ok) { o.flush(); ok = o.setPosition (0) && o.write (kopf.data(), kopf.size()); o.flush(); ok = ok && ! o.getStatus().failed(); } }
        for (int k = 0; k < 8 && ok; ++k) if (k != 4 && T[k] != S()) { ba::Pack p;
           #if JUCE_WINDOWS
            ok = p.open (std::wstring (tmp.getFullPathName().toWideCharPointer()), k);
           #else
            ok = p.open (tmp.getFullPathName().toStdString(), k);
           #endif
        }
        if (ok) { ziel.deleteFile(); ok = tmp.moveFileTo (ziel); } if (! ok) tmp.deleteFile(); packt = false; notiere (ok ? "Komplettdatei geschrieben" : "Komplettdatei fehlgeschlagen"); if (schluss) return;
        if (ok) { juce::Array<S> A; for (auto& f : T) { bool drin = f == S(); for (auto& x : imPlugin()) drin |= f.isAChildOf (x); if (! drin) A.add (f); } { const juce::ScopedLock l (teileL); einzeln = A; teileZiel = ziel; } lage ("fertig", 100, A.size(), heim.getFullPathName()); sag (U ("Fertig. Alle Samples stecken jetzt in einer Datei."), true, ziel); } else { lage ("weg", 0); sag (U ("Das Packen hat nicht geklappt. Deine Dateien sind unverändert.")); }
    });
}
/** die einzelnen Dateien nach dem Packen in den Papierkorb. Vorher wird jede Byte fuer Byte mit ihrer Stelle in der grossen Datei verglichen */
void BandProcessor::teileWeg()
{
    if (paketDatei.getFileName() != KOMPLETT || packt.exchange (true)) return;
    imHintergrund ([this]
    {
        juce::Array<juce::File> A; juce::File ziel; { const juce::ScopedLock l (teileL); A = einzeln; ziel = teileZiel; } const auto sag = [this] (const String& t) { juce::MessageManager::callAsync ([this, t, w = lebt] { if (*w && anUI) { anUI ("kompl", obj ({ { "st", "weg" }, { "p", 0 } })); anUI ("hinweis", t); } }); }; const auto U = [] (const char* t) { return String (juce::CharPointer_UTF8 (t)); }; int weg = 0, rest = 0;
        juce::FileInputStream k (ziel); char kopf[4096]; bool ok = k.openedOk() && k.read (kopf, 4096) == 4096 && std::memcmp (kopf, "BAKOMPL1", 8) == 0; uint32_t n = 0; std::memcpy (&n, kopf + 8, 4); juce::HeapBlock<char> a (4 << 20), b (4 << 20); juce::int64 summe = 1, fertigB = 0; int anteil = -1; for (auto& f : A) summe += f.getSize();
        for (auto& f : A)
        {
            bool gleich = false; for (uint32_t i = 0; ok && i < n && i < 100 && ! gleich; ++i)
            {
                uint64_t o, l; std::memcpy (&o, kopf + 16 + 16 * i, 8); std::memcpy (&l, kopf + 24 + 16 * i, 8); if (l == 0 || (juce::int64) l != f.getSize()) continue; juce::FileInputStream q (f); if (! q.openedOk() || ! k.setPosition ((juce::int64) o)) continue; uint64_t m = 0; gleich = true;
                while (gleich && m < l) { if (schluss) return; const int z = (int) juce::jmin<uint64_t> (4 << 20, l - m); gleich = q.read (a, z) == z && k.read (b, z) == z && std::memcmp (a, b, (size_t) z) == 0; m += (uint64_t) z; fertigB += z; const int p = (int) juce::jmin<juce::int64> (99, fertigB * 100 / summe); if (p != anteil) { anteil = p; juce::MessageManager::callAsync ([this, p, w = lebt] { if (*w && anUI) anUI ("kompl", obj ({ { "st", "prueft" }, { "p", p } })); }); } }
            }
            if (gleich && f != ziel && f.moveToTrash()) ++weg; else ++rest;
        }
        packt = false; notiere ("Einzelne Sample-Dateien im Papierkorb: " + String (weg) + ", geblieben: " + String (rest)); sag (rest == 0 ? U ("Aufgeräumt. Die einzelnen Dateien liegen im Papierkorb.") : String (weg) + U (" Dateien liegen im Papierkorb, ") + String (rest) + U (" sind noch in Benutzung oder unterscheiden sich und bleiben liegen."));
    });
}
/** laeuft im Hintergrund */
void BandProcessor::ladeAvatar (const juce::File& neben)
{
    using S = juce::File; static juce::CriticalSection cl; static std::weak_ptr<const std::vector<std::byte>> alle; const juce::ScopedLock sl (cl); auto d = alle.lock(); const String n = "BandArchitect_Kiese.km";
    if (const auto g = neben.getSiblingFile (KOMPLETT); ! d && g.existsAsFile()) { juce::FileInputStream i (g); uint8_t k[96] {}; if (i.openedOk() && i.read (k, 96) == 96 && std::memcmp (k, "BAKOMPL1", 8) == 0) { uint64_t o = 0, l = 0; std::memcpy (&o, k + 16 + 64, 8); std::memcpy (&l, k + 24 + 64, 8); if (l > 1000 && l < 200000000 && o + l <= (uint64_t) g.getSize()) { std::vector<std::byte> v ((size_t) l); if (i.setPosition ((juce::int64) o) && i.read (v.data(), (int) l) == (int) l && std::memcmp (v.data(), "KMAV", 4) == 0) { d = std::make_shared<const std::vector<std::byte>> (std::move (v)); alle = d; notiere ("Kiese-Figur geladen"); } } } }
    auto wo = suchOrte(); wo.insert (0, neben.getParentDirectory()); if (! d) for (auto& w : wo) { const auto f = w.getChildFile (n); if (schluss) return; if (! f.existsAsFile() || f.getSize() < 1000 || f.getSize() > 200000000) continue; juce::FileInputStream i (f); std::vector<std::byte> v ((size_t) f.getSize()); if (! i.openedOk() || i.read (v.data(), (int) v.size()) != (int) v.size() || std::memcmp (v.data(), "KMAV", 4) != 0) continue; d = std::make_shared<const std::vector<std::byte>> (std::move (v)); alle = d; notiere ("Kiese-Figur geladen"); break; }
    if (! d) return; { const juce::ScopedLock l (avL); avatar = d; } juce::MessageManager::callAsync ([this, w = lebt] { if (*w && anUI) anUI ("avatar", true); });
}
void BandProcessor::processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) { umgangen = true; puls.fetch_add (1, std::memory_order_relaxed); juce::ignoreUnused (m); b.clear(); }
/** Projekt wurde gespeichert, waehrend ein Part in Schleife lief: Reaper bringt Auswahl und Repeat mit. Einmal nach dem Laden ausschalten. Aeltere Projekte ohne Vermerk erkennt man daran, dass die Schleife genau auf einem Part liegt */
void BandProcessor::schleifenRest()
{
    if (reaper.inSchleife() || schlB > schlA) return; if (schlAlt.isArray() && reaper.raeumeAuf ((double) schlAlt[0], (double) schlAlt[1], schlAlt[2])) return;
    if (auto* P = konfig["parts"].getArray()) for (auto& x : *P) if (reaper.raeumeAuf ((double) x[0] * 4 + versatz, (double) x[1] * 4 + versatz, {})) return;
}
/** Plugin-Fenster geht zu: Schleifen aus dem Edit Mode und vom Vorhoeren enden, ein Part mit (Loop) im Arranger laeuft weiter und zeigt es beim naechsten Oeffnen */
void BandProcessor::fensterZu()
{
    if (schlB > schlA && schlDev) vonUI ("teil", {}); else if (! (schlB > schlA) && loopB > loopA) { loopA = loopB = 0; if (vor) spiel (0); }
}
void BandProcessor::timerCallback()
{
    if (raeumen > 0 && reaper.da() && --raeumen == 0) schleifenRest();
    if (anUI && sitzNr != sitzGen.load()) { var v; { const juce::ScopedLock l (sitzL); sitzNr = sitzGen.load(); v = juce::JSON::parse (sitzText); } anUI ("sitzung", v); }
    if (anUI) { const var m = mundDaten(); const uint64_t k = m.isArray() ? 2 : 0; if (k || mundZuletzt) anUI ("mund", m); mundZuletzt = k; } if ((halb ^= 1) != 0) return; // Lippen 50 mal je Sekunde, alles andere 25 mal
    { const uint32_t p = puls.load(); pulsStill = p == pulsAlt ? pulsStill + 1 : 0; pulsAlt = p; }
    ++tick; if (reaper.da() && ! hostSpielt && ! vor) { const double c = reaper.cursorPpq(); if (std::abs (c - rCur) > 1e-4) { rCur = c; vorPpq = juce::jmax (0., c - versatz); } } if (tick % 12 == 0) sucheAkkorde(); if (mf.getNumReady()) sichereMidi(); if (std::abs (planBpm - (float) hostBpm.load()) > .3f && tick % 6 == 0) schmutz = true; if (schmutz && tick % 2 == 0) planen(); if (tick % 125 == 0 && anUI && ! scannt.exchange (true)) imHintergrund ([this] { scanne (false); scannt = false; }); if (anUI) { anUI ("live", liveDaten()); if (liveInst >= 0) { const var x = aufnDaten(); if (x.isObject()) anUI ("aufn", x); } }
}
void BandProcessor::sucheAkkorde()
{
    const bool bekannt = tempoBekannt; const auto z = kmchord::linkFile().getLastModificationTime(); if (z == tlZeit && ! (src == 1 && (! tlAkk || (anker.vorlaeufig && bekannt)))) return; kmchord::Timeline t; if (! kmchord::read (t)) return; tlZeit = z; tlAkk = src == 1; if (hostSpielt) tlPpq0 = hostPpq - hostZeit * hostBpm / 60.; if (std::abs (tlPpq0) < .05) tlPpq0 = 0;
    const bool karte = reaper.kannZeit(); const double b = hostBpm / 60., v = tlPpq0;
    if (src != 1) { textLesen (t, [&] (double s) { return karte ? reaper.qnVon (s) : s * b + v; }); return; } // Akkorde kommen woanders her, der Songtext darf trotzdem mit
    const bool weiter = t.segs.empty() && t.state != 2 && ! anker.segs.empty(); // er hoert neu zu oder ist gerade nicht da: bis ein Ergebnis kommt, gelten die bisherigen Akkorde
    info = t.state == 0 ? (weiter ? String (L"Der Chord Detector ist gerade nicht aktiv. Die zuletzt gelesenen Akkorde gelten weiter.") : String()) : t.state == 1 ? String (L"Der Chord Detector h\u00f6rt gerade zu: ") + String (juce::roundToInt (t.progress * 100)) + " %" : String (L"Akkorde vom Chord Detector: ") + String ((int) t.segs.size()) + " Abschnitte" + (t.trackName.isNotEmpty() ? ", Spur " + t.trackName : String());
    if (t.textStand == 1) info << String (L" \u00b7 Songtext ") << juce::roundToInt (t.textFortschritt * 100) << " %";
    if (weiter) { textLesen (t, [&] (double s) { return karte ? reaper.qnVon (s) : s * b + v; }); if (anUI) anUI ("akk", akkordDaten()); return; }
    const bool neu = anker.lies (t, [this, karte, b, v] (double s) { return karte ? reaper.qnVon (s) : s * b + v; }, ! karte && ! bekannt);
    // Songteile und Songtext auf dieselben Schlaege legen wie die Akkorde darunter: so bleiben sie auch nach einem Tempowechsel auf ihren Takten
    const auto& r = t.segs; const auto& q = anker.segs; auto w = [&] (double s) { if (r.empty() || r.size() != q.size()) return karte ? reaper.qnVon (s) : s * b + v; if (s <= r.front().start) return q.front().a - (r.front().start - s) * b; if (s >= r.back().end) return q.back().b + (s - r.back().end) * b; size_t lo = 0, hi = r.size(); while (lo < hi) { const size_t m = (lo + hi) / 2; if (r[m].end < s) lo = m + 1; else hi = m; } const size_t i = juce::jmin (lo, r.size() - 1); if (s < r[i].start && i > 0) { const double u = (s - r[i - 1].end) / juce::jmax (1e-6, r[i].start - r[i - 1].end); return q[i - 1].b + u * (q[i].a - q[i - 1].b); } return q[i].a + (s - r[i].start) / juce::jmax (1e-6, r[i].end - r[i].start) * (q[i].b - q[i].a); };
    teile.clear(); for (auto& x : t.parts) teile.push_back ({ w (x.start), w (x.end), x.typ < 0 || x.typ > 8 ? -1 : x.typ, juce::jlimit (0.f, 1.f, x.sicher), x.name });
    textLesen (t, w); if (neu) schmutz = true; else if (anUI) anUI ("akk", akkordDaten());
}
/** Songtext uebernehmen. Hoert der Detector noch zu oder ist er nicht da, bleibt der bisherige Text stehen */
void BandProcessor::textLesen (const kmchord::Timeline& t, const std::function<double (double)>& zuQn)
{
    juce::Array<var> A; for (auto& w : t.worte) { const double a = zuQn (w.a), e = zuQn (w.b); juce::Array<var> W { juce::roundToInt (a * 250) / 1000., juce::roundToInt (juce::jmax (a, e) * 250) / 1000., w.t }; if (! t.stimme.empty()) { /* wie laut die Stimme in diesem Wort ist: eine Ziffer je 50 ms */ String l; for (double s = w.a; s < juce::jmax (w.a + .05, w.b) && l.length() < 200; s += .05) { const auto i = (juce::int64) ((s - t.stimmeA) / t.stimmeDt); l << (i >= 0 && i < (juce::int64) t.stimme.size() ? juce::jlimit (0, 9, t.stimme[(size_t) i] * 10 / 256) : 0); } W.add (l); } A.add (W); }
    const bool behalten = A.isEmpty() && ! (t.state == 2 && (t.textStand == 0 || t.textStand == 2)); const var alt = songtext["w"];
    auto n = obj ({ { "w", behalten && alt.isArray() ? alt : var (A) }, { "st", t.textStand }, { "pr", juce::roundToInt (t.textFortschritt * 100) }, { "sp", behalten ? songtext["sp"] : var (t.sprache) } });
    const String s = juce::JSON::toString (n, true); if (s == songtextS) return; songtextS = s; songtext = n; if (anUI) anUI ("text", songtext);
}
void BandProcessor::sichereMidi()
{
    int a, b, c, d; const int n = mf.getNumReady(); mf.prepareToRead (n, a, b, c, d); bool neu = false; auto eins = [&] (const MidiWechsel& w) { if (w.ppq < -.2 || juce::BigInteger ((int) w.pcs).countNumberOfSetBits() < 2) return; const int z = juce::jmax (0, (int) std::floor ((w.ppq + .35) / 2.)); const String k = chordAusMidi (w.pcs, w.bass); if (midiZellen[z] != k) { midiZellen[z] = k; neu = true; } }; for (int i = 0; i < b; ++i) eins (mbuf[(size_t) (a + i)]); for (int i = 0; i < d; ++i) eins (mbuf[(size_t) (c + i)]); mf.finishedRead (b + d); if (neu && src == 2) schmutz = true;
}
namespace { var sitz_() { const juce::ScopedLock l (BandProcessor::sitzL); return BandProcessor::sitzText.isEmpty() ? var() : juce::JSON::parse (BandProcessor::sitzText); } }
var BandProcessor::startDaten() { var e, f; { const juce::ScopedLock l (cacheL); e = eCache; f = dCache; } if (! e.isArray()) e = juce::Array<var> { juce::Array<var>(), juce::Array<var>() }; juce::Array<var> P, K; for (auto& p : ba::patterns()) P.add (juce::Array<var> { ba::instId (p.inst), String::fromUTF8 (p.cat), String::fromUTF8 (p.name) }); juce::Array<var> arten; for (int i = 0; i < ba::iCount; ++i) { juce::Array<var> z; for (auto& a : ba::spielarten (i)) z.add (juce::Array<var> { a.first, String::fromUTF8 (a.second) }); arten.add (juce::Array<var> { ba::instId (i), z }); } for (int i = ba::iPad; i <= ba::iPulse; ++i) for (auto& k : ba::klaenge (i)) K.add (juce::Array<var> { ba::instId (i), String::fromUTF8 (k.kat), String::fromUTF8 (k.name) }); for (int i = ba::iBrass; i < ba::iCount; ++i) for (auto& k : ba::naturKlaenge (i)) K.add (juce::Array<var> { ba::instId (i), String::fromUTF8 (k.kat), String::fromUTF8 (k.name) }); return obj ({ { "pat", P }, { "klang", K }, { "sitz", sitz_() }, { "arten", arten }, { "merk", merk }, { "pack", paketText() }, { "keinPack", ! pack.ok() && ! laedt }, { "pack2", pack2.ok() }, { "pack3", pack3.ok() }, { "pack4", pack4.ok() }, { "pack5", pack5.ok() }, { "pack6", pack6.ok() }, { "pack7", pack7.ok() }, { "pc", pcMitGeteiltem() }, { "sync", syncStand() }, { "avatar", avatarDaten() != nullptr }, { "intro", ! begruesst.load() }, { "laedt", laedt.load() }, { "eigeneDrums", e }, { "dateien", f }, { "reaper", reaper.da() }, { "test", std::getenv ("BA_PROTOKOLL") != nullptr } }); }
var BandProcessor::liveDaten()
{
    auto r = [] (float x) { return juce::roundToInt (x * 1000) / 1000.0; }; auto* m = new juce::DynamicObject(); auto* t = new juce::DynamicObject(); for (auto& s : spuren) if (s.lay < eng.anzahl()) { auto& e = *eng.e[(size_t) s.lay]; m->setProperty (juce::Identifier (s.u), juce::Array<var> { r (e.meter[s.inst * 2].load()), r (e.meter[s.inst * 2 + 1].load()), r (e.gr[s.inst].load()) }); if (s.inst == ba::iDrums) { juce::Array<var> q; for (auto& x : e.trom) q.add (r (x.exchange (0))); t->setProperty (juce::Identifier (s.u), q); } }
    const bool h = hostSpielt; auto o = obj ({ { "takt", hoerbar() / 4. }, { "sp0", r (spitze.exchange (0)) }, { "byp", umgangen.load() || (pulsStill > 14 && reaper.da() && (reaper.zustand() & 1) != 0) }, { "bpm", hostBpm.load() }, { "host", h }, { "vor", vor.load() && ! h }, { "m", var (m) }, { "g", r (eng.gr.load()) }, { "t", var (t) }, { "s", juce::Array<var> { r (eng.meter[0].load()), r (eng.meter[1].load()) } } }); if (spekU.size()) o.getDynamicObject()->setProperty ("sp", spektrum()); return o;
}
var BandProcessor::akkordDaten() { juce::Array<var> a; for (auto& c : C) a.add (c.leer ? String ("-") : String (c.name)); juce::Array<var> tl; if (src == 1) for (auto& t : teile) tl.add (juce::Array<var> { juce::roundToInt (t.a * 250) / 1000., juce::roundToInt (t.b * 250) / 1000., t.t, juce::roundToInt (t.s * 100) / 100., t.n }); String inf = src == 1 ? info : src == 2 && ! midiZellen.empty() ? String (L"Gelernt: ") + String ((int) midiZellen.size()) + " Akkordwechsel aus der MIDI-Spur" : String(); return obj ({ { "z", a }, { "src", src }, { "demo", istDemo }, { "info", inf }, { "ton", tonart (C) }, { "tonA", juce::Array<var> { tonAus (C).root, tonAus (C).moll ? 1 : 0 } }, { "teile", tl } }); }
// ------------------------------------------------------------------ Drucken: jede Spur einzeln als WAV
void BandProcessor::drucken (double a, double b)
{
    if (! pack.ok() || (druckT && druckT->isThreadRunning()) || C.empty()) return; auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("KieseMusic").getChildFile ("Session Director").getChildFile ("Drucke").getChildFile (juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S")); auto plan = planer.alle (S, C, wurf); b = juce::jmin (b, plan[0]->laenge / 4.);
    struct D : juce::Thread { BandProcessor& p; std::vector<ba::Settings> s; std::vector<std::shared_ptr<ba::Plan>> pl; std::vector<Spur> sp; double a, b, r, bpm; juce::File dir; D (BandProcessor& q, std::vector<ba::Settings> z, std::vector<std::shared_ptr<ba::Plan>> k, double x, double y, juce::File f) : Thread ("BA Druck"), p (q), s (z), pl (k), sp (q.spuren), a (x), b (y), r (q.sr), bpm (q.hostBpm), dir (f) {}
        void run() override
        {
            auto e = std::make_unique<ba::Buehne>(); e->pk = &p.pack; e->pk2 = &p.pack2; e->pk3 = &p.pack3; e->pk4 = &p.pack4; e->pk5 = &p.pack5; e->pk6 = &p.pack6; e->pk7 = &p.pack7; e->prepare (r, 512); for (auto& q : s) for (auto& x : q.band) { x.mute = false; x.solo = false; } e->setSettings (s); e->setPlan (pl); if (! dir.createDirectory()) { melde ("Ordner konnte nicht angelegt werden"); return; } juce::WavAudioFormat wf; std::vector<std::unique_ptr<juce::AudioFormatWriter>> W; std::vector<std::pair<int, int>> I; juce::Array<juce::File> F; for (auto& x : sp) { auto n = juce::File::createLegalFileName (x.name.isEmpty() ? String (ba::instId (x.inst)) : x.name); auto f = dir.getChildFile (n + ".wav"); for (int q = 2; F.contains (f); ++q) f = dir.getChildFile (n + " " + String (q) + ".wav"); auto* o = new juce::FileOutputStream (f); if (auto* w = wf.createWriterFor (o, r, 2, 32, {}, 0)) { W.emplace_back (w); I.push_back ({ x.lay, x.inst }); F.add (f); } else delete o; }
            const size_t NL = (size_t) e->anzahl(); std::vector<std::vector<float>> t (NL * ba::iCount * 2, std::vector<float> (512)); std::vector<std::vector<float*>> pt (NL); std::vector<float**> pp; for (size_t y = 0; y < NL; ++y) for (int i = 0; i < ba::iCount * 2; ++i) pt[y].push_back (t[y * ba::iCount * 2 + (size_t) i].data()); for (auto& x : pt) pp.push_back (x.data()); std::vector<float> l (512), q (512); double ppq = a * 4; const double z = b * 4, d = bpm / 60. / r; const juce::int64 tot = (juce::int64) ((z - ppq) / d + 3.0 * r); juce::int64 k = 0; int lp = -1; while (k < tot && ! threadShouldExit()) { const int n = 512; e->process (l.data(), q.data(), n, ppq, bpm, ppq < z, 0, 0, pp.data()); if (ppq < z) ppq += n * d; for (size_t i = 0; i < W.size(); ++i) { const float* c[2] = { pt[(size_t) I[i].first][(size_t) I[i].second * 2], pt[(size_t) I[i].first][(size_t) I[i].second * 2 + 1] }; W[i]->writeFromFloatArrays (c, 2, n); } k += n; const int pc = (int) (100 * k / tot); if (pc != lp) { lp = pc; melde ("Drucke " + String (pc) + " %"); } } W.clear(); melde (String (F.size()) + " Spuren fertig, unten in Reaper ziehen"); juce::MessageManager::callAsync ([pp2 = &p, F, lebt = lebend] { if (*lebt) { pp2->letzterDruck = F; if (pp2->gedruckt) pp2->gedruckt (F); } });
        }
        std::shared_ptr<bool> lebend = std::make_shared<bool> (true); ~D() override { *lebend = false; } void melde (const String& m) { juce::MessageManager::callAsync ([pp = &p, m, l = lebend] { if (*l && pp->anUI) pp->anUI ("druck", m); }); } }; druckT = std::make_unique<D> (*this, S, plan, a, b, dir); druckT->startThread();
}
void BandProcessor::getStateInformation (juce::MemoryBlock& mb) { auto o = obj ({ { "v", 2 }, { "merk", merk }, { "konfig", konfig }, { "paket", paketDatei.getFullPathName() }, { "anker", anker.alsVar() }, { "text", songtext } }); if (schlB > schlA && reaper.inSchleife()) o.getDynamicObject()->setProperty ("schl", juce::Array<var> { schlA + versatz, schlB + versatz, reaper.gemerktVar() }); auto* m = new juce::DynamicObject(); for (auto& z : midiZellen) m->setProperty (juce::Identifier ("z" + String (z.first)), z.second); o.getDynamicObject()->setProperty ("midi", var (m)); const auto s = juce::JSON::toString (o, true); mb.replaceAll (s.toRawUTF8(), s.getNumBytesAsUTF8()); }
void BandProcessor::setStateInformation (const void* d, int n) { const auto o = juce::JSON::parse (String::fromUTF8 ((const char*) d, n)); if (! o.isObject()) return; merk = (int) o["v"] >= 2 ? o["merk"] : var(); konfig = (int) o["v"] >= 2 ? o["konfig"] : var(); anker.ausVar (o["anker"]); songtext = o["text"].isObject() ? o["text"] : var(); songtextS = {}; if (! reaper.inSchleife()) { schlAlt = o["schl"]; raeumen = 40; } tlZeit = juce::Time(); midiZellen.clear(); if (auto* m = o["midi"].getDynamicObject()) for (auto& p : m->getProperties()) midiZellen[p.name.toString().substring (1).getIntValue()] = p.value.toString(); if (! pack.ok()) { juce::File f (o["paket"].toString()); if (o["paket"].toString().isNotEmpty()) { if (laedt) paketWunsch = f; else ladePaket ({ f }); } } if (konfig.isObject()) lesen (konfig); if (anUI) { anUI ("start", startDaten()); anUI ("text", songtext); } }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BandProcessor(); }
