#include "Processor.h"
using juce::String; using juce::var;
static String chordAusMidi (uint16_t pcs, int bass)
{
    static const char* NN[12] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }; struct T { const char* n; std::vector<int> iv; }; static const T TY[] = { { "", { 0, 4, 7 } }, { "m", { 0, 3, 7 } }, { "7", { 0, 4, 7, 10 } }, { "m7", { 0, 3, 7, 10 } }, { "maj7", { 0, 4, 7, 11 } }, { "sus4", { 0, 5, 7 } }, { "sus2", { 0, 2, 7 } }, { "add9", { 0, 2, 4, 7 } }, { "madd9", { 0, 2, 3, 7 } }, { "dim", { 0, 3, 6 } }, { "aug", { 0, 4, 8 } }, { "6", { 0, 4, 7, 9 } }, { "5", { 0, 7 } } };
    float best = -99; String r; for (int k = 0; k < 12; ++k) for (auto& t : TY) { float s = 0; uint16_t m = 0; for (int i : t.iv) m |= (uint16_t) (1 << ((k + i) % 12)); for (int i = 0; i < 12; ++i) { const bool a = pcs >> i & 1, b = m >> i & 1; s += a && b ? 1.f : a ? -.9f : b ? -1.f : 0; } if (bass % 12 == k) s += .45f; s -= .04f * (float) (&t - TY); if (s > best) { best = s; r = String (NN[k]) + t.n + (bass % 12 != k ? String ("/") + NN[bass % 12] : String()); } } return r;
}
static String tonart (const std::vector<ba::Chord>& C)
{
    static const char* D[12] = { "C-Dur", "Des-Dur", "D-Dur", "Es-Dur", "E-Dur", "F-Dur", "Fis-Dur", "G-Dur", "As-Dur", "A-Dur", "B-Dur", "H-Dur" }; static const char* M[12] = { "c-Moll", "cis-Moll", "d-Moll", "es-Moll", "e-Moll", "f-Moll", "fis-Moll", "g-Moll", "gis-Moll", "a-Moll", "b-Moll", "h-Moll" }; if (C.empty()) return "-"; auto S = ba::scaleOf (C); int k = 0; for (int i = 0; i < 12; ++i) { bool ok = true; for (int m : { 0, 2, 4, 5, 7, 9, 11 }) ok &= S[(size_t) ((i + m) % 12)]; if (ok) k = i; }
    float du = 0, mo = 0; for (size_t i = 0; i < C.size(); ++i) { const float w = i == 0 ? 3.f : i + 1 == C.size() ? 1.5f : 1.f; if (C[i].root == k && ! C[i].moll) du += w; if (C[i].root == (k + 9) % 12 && C[i].moll) mo += w; } return mo > du ? M[(k + 9) % 12] : D[k];
}
#if JUCE_WINDOWS
 #include <windows.h>
#endif
static var obj (std::initializer_list<std::pair<const char*, var>> l) { auto* o = new juce::DynamicObject(); for (auto& p : l) o->setProperty (p.first, p.second); return var (o); }

static const juce::String KOMPLETT ("BandArchitect_Komplett.bapack");
BandProcessor::BandProcessor() : AudioProcessor (BusesProperties().withOutput ("Band", juce::AudioChannelSet::stereo(), true))
{
    eng.pk = &pack; eng.pk2 = &pack2; eng.pk3 = &pack3; eng.pk4 = &pack4; eng.pk5 = &pack5; auto doc = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("KieseMusic").getChildFile ("Band Architect"), all = juce::File::getSpecialLocation (juce::File::commonApplicationDataDirectory).getChildFile ("KieseMusic").getChildFile ("Band Architect"), nah = juce::File::getSpecialLocation (juce::File::currentApplicationFile); juce::Array<juce::File> K; auto merkF = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("KieseMusic").getChildFile ("BandArchitect_Paket.txt"); if (merkF.existsAsFile()) K.add (juce::File (merkF.loadFileAsString().trim()));
    for (auto& d : { doc, all, nah, nah.getParentDirectory(), juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads") }) K.add (d.getChildFile ("BandArchitect.bapack")); if (auto* e = std::getenv ("BAPACK")) K.insert (0, juce::File (String::fromUTF8 (e))); notiere ("Plugin geladen"); { const auto pj = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("KieseMusic").getChildFile ("BandArchitect.json"); pcCache = juce::JSON::parse (pj); } ladePaket (K); imHintergrund ([this] { scanne (true); eigenerListenlauf(); }); startTimerHz (50);
}
BandProcessor::~BandProcessor() { stopTimer(); schluss = true; for (int i = 0; i < 1500 && dateiFaden.getNumJobs() > 0; ++i) juce::Thread::sleep (10); dateiFaden.removeAllJobs (true, 60000); *lebt = false; reaper.schleifeAus(); if (druckT) druckT->stopThread (20000); if (warmT) warmT->stopThread (20000); }
/** kurzes Start-Protokoll: zeigt, welcher Schritt wie lange gedauert hat */
void BandProcessor::notiere (const String& t)
{
    if (++notizen > 120) return; const String z = String ((juce::Time::getMillisecondCounterHiRes() - t0) / 1000., 2).paddedLeft (' ', 8) + " s  " + t; const bool erste = notizen == 1; imHintergrund ([z, erste] { auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("KieseMusic").getChildFile ("BandArchitect_Start.txt"); f.getParentDirectory().createDirectory(); if (erste && f.getSize() > 60000) f.deleteFile(); f.appendText ((erste ? "\n---- " + juce::Time::getCurrentTime().toString (true, true) + ", Band Architect 0.9\n" : String()) + z + "\n"); });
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
            for (int k = 1; k < 5; ++k) { if (o->f.getFileName() == KOMPLETT && auf (o->p[k], o->f, k == 4 ? 5 : k)) { notiere ("Paket " + String (k + 1) + " offen"); continue; } const String n = "BandArchitect_" + String (k + 1) + ".bapack"; for (auto& d : { o->f.getSiblingFile (n), g (juce::File::userDocumentsDirectory).getChildFile ("KieseMusic/Band Architect").getChildFile (n), g (juce::File::commonApplicationDataDirectory).getChildFile ("KieseMusic/Band Architect").getChildFile (n), g (juce::File::userHomeDirectory).getChildFile ("Downloads").getChildFile (n) }) { if (schluss) return; if (d.existsAsFile() && auf (o->p[k], d)) { notiere ("Paket " + String (k + 1) + " offen"); break; } } }
            auto m = g (juce::File::userApplicationDataDirectory).getChildFile ("KieseMusic").getChildFile ("BandArchitect_Paket.txt"); m.getParentDirectory().createDirectory(); if (m.loadFileAsString() != o->f.getFullPathName()) m.replaceWithText (o->f.getFullPathName());
        }
        else notiere ("kein Paket gefunden"); ladeAvatar (o->ok ? o->f : K.isEmpty() ? juce::File() : K[0]); { const juce::ScopedLock l (fertigL); fertig = std::move (o); } juce::MessageManager::callAsync ([this, w = lebt] { if (*w) uebernimmPaket(); });
    });
}
void BandProcessor::uebernimmPaket()
{
    std::unique_ptr<Offen> o; { const juce::ScopedLock l (fertigL); o = std::move (fertig); } if (! o) return; laedt = false;
    if (! o->ok && ! pack.ok() && paketWunsch != juce::File()) { const auto f = paketWunsch; paketWunsch = juce::File(); ladePaket ({ f }); return; }
    if (! o->ok && (pack.ok() || o->nutzer)) { if (anUI) anUI ("hinweis", String (juce::CharPointer_UTF8 ("Dieses Paket lie\xc3\x9f sich nicht \xc3\xb6" "ffnen. Ist der Download vollst\xc3\xa4ndig?"))); return; }
    if (warmT) warmT->stopThread (20000); suspendProcessing (true); bereit = false; eng.stopp(); eng.setPlan ({}); ba::Pack* Z[5] = { &pack, &pack2, &pack3, &pack4, &pack5 }; for (int k = 0; k < 5; ++k) Z[k]->tausche (o->p[k]); paketDatei = o->ok ? o->f : juce::File();
    eng.prepare (sr, juce::jmax (64, mxBlk)); eng.setSettings (S); bereit = o->ok; schmutz = true; suspendProcessing (false); if (o->ok) warm(); notiere (o->ok ? "Samples bereit" : "ohne Samples"); if (anUI) anUI ("pack", obj ({ { "pack", paketText() }, { "keinPack", ! o->ok }, { "pack2", pack2.ok() }, { "pack3", pack3.ok() }, { "pack4", pack4.ok() }, { "pack5", pack5.ok() } }));
}
void BandProcessor::warteAufPaket() { while (dateiFaden.getNumJobs() > 0) juce::Thread::sleep (2); uebernimmPaket(); }
String BandProcessor::paketText() const { return pack.ok() ? "Samples: " + paketDatei.getFullPathName() + (pack2.ok() ? " + 2" : "") + (pack3.ok() ? " + 3" : "") + (pack4.ok() ? " + 4" : "") + (pack5.ok() ? " + 5" : "") : laedt ? String (juce::CharPointer_UTF8 ("Samples werden ge\xc3\xb6" "ffnet")) : "Samples: " + String (pack.fehler.empty() ? "noch kein Paket" : pack.fehler); }
/** Samples der spielenden Instrumente vorab in den Speichercache holen, damit nichts ruckelt */
void BandProcessor::warm()
{
    struct W : juce::Thread { ba::Pack &p, &p2, &p3, &p4, &p5; std::set<int> s; std::map<int, std::vector<const char*>> extra; W (ba::Pack& q, ba::Pack& q2, ba::Pack& q3, ba::Pack& q4, ba::Pack& q5, const std::vector<ba::Settings>& z) : Thread ("BA Samples"), p (q), p2 (q2), p3 (q3), p4 (q4), p5 (q5) { for (auto& a : z) for (auto& b : a.band) if (b.inst >= 0) { s.insert (b.inst); if (ba::istNatur (b.inst)) { auto& k = ba::naturKlang (b.inst, a.klang[b.inst]); for (auto* n : k.lang) if (n) extra[b.inst].push_back (n); for (auto* n : k.kurz) if (n) extra[b.inst].push_back (n); if (b.inst == ba::iKirche) extra[b.inst].push_back ("KOp"); } } } void run() override { static const std::vector<const char*> N[ba::iCount] = { { "g1", "g2", "m1", "m2" }, { "pi" }, { "ak" }, { "bf", "bp", "bg" }, { "dp", "dn", "dx", "dk", "ds", "dr", "de" }, { "Svs", "Sas", "Scs", "Skb", "Kvs", "Kas", "Kcs", "Kkb", "Pvs", "Pas", "Pcs", "Pkb", "Tvs", "Tas", "Tcs" }, { "Sv1", "Kv1" }, { "Ssa", "Ksa" }, { "Svc", "Scs", "Ksc", "Kgc" }, { "Skb", "Kkb", "Pkb" }, {}, {}, {}, {}, {}, {}, { "CSa", "CAa", "CTa", "CBa", "CSo", "CAo", "CTo", "CBo", "CSu", "CAu", "CTu", "CBu", "CSe", "CAe", "CTe", "CBe" }, { "XBO", "XDO", "XDH", "XLA", "XOO", "XLO", "XMH", "XOS", "XOP" } }; volatile int sum = 0; juce::int64 gel = 0;
       #if JUCE_WINDOWS
        SetThreadPriority (GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);
       #endif
        for (int r = 0; r < 2; ++r) for (int in : s) for (auto* n : ba::istNatur (in) ? extra[in] : N[in]) for (auto& x : (! p.get (n).empty() ? p : ! p2.get (n).empty() ? p2 : ! p3.get (n).empty() ? p3 : ! p4.get (n).empty() ? p4 : p5).get (n)) { const int e = r ? x.n * x.ch : juce::jmin (x.n * x.ch, 24000); for (int i = r ? 24000 : 0; i < e; i += 2048) { if (threadShouldExit()) return; sum = sum + x.d[i]; if ((gel += 4096) > 8000000) { gel = 0; sleep (4); } } } } }; if (warmT) warmT->stopThread (20000); warmT = std::make_unique<W> (pack, pack2, pack3, pack4, pack5, S); warmT->startThread (juce::Thread::Priority::low);
}
void BandProcessor::prepareToPlay (double r, int n) { sr = r; mxBlk = n; eng.prepare (r, juce::jmin (4096, juce::jmax (64, n))); eng.setSettings (S); schmutz = true; }
void BandProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& mm)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); b.clear(); umgangen = false; puls.fetch_add (1, std::memory_order_relaxed); double ppq = 0, bpm = hostBpm; bool sp = false; if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) { sp = p->getIsPlaying(); if (auto x = p->getBpm()) bpm = *x; if (auto x = p->getPpqPosition()) ppq = *x; hostZeit = p->getTimeInSeconds().orFallback (0); double a = 0, z = 0; if (p->getIsLooping()) if (auto l = p->getLoopPoints()) { a = l->ppqStart; z = l->ppqEnd; } hostA = a; hostB = z; } hostBpm = bpm; if (n > 0) tempoBekannt = true; hostSpielt = sp; if (sp) hostPpq = ppq;
    for (const auto m : mm) { const auto q = m.getMessage(); if (q.isNoteOnOrOff()) { an[(size_t) q.getNoteNumber()] = q.isNoteOn(); seitWechsel = 0; } else if (q.isAllNotesOff() || q.isAllSoundOff()) an.fill (false); }
    if (seitWechsel >= 0 && sp) { seitWechsel += n; if (seitWechsel > sr * .045) { uint16_t pc = 0; int bs = -1; for (int i = 0; i < 128; ++i) if (an[(size_t) i]) { pc |= (uint16_t) (1 << (i % 12)); if (bs < 0) bs = i; } if (bs >= 0) { int a, c, d, e; mf.prepareToWrite (1, a, c, d, e); if (c) { mbuf[(size_t) a] = { ppq - seitWechsel / sr * bpm / 60., pc, (int8_t) bs }; mf.finishedWrite (1); } } seitWechsel = -1; } }
    if (! bereit && laedt && isNonRealtime()) for (int i = 0; i < 3000 && ! bereit && laedt; ++i) juce::Thread::sleep (10);
    if (! bereit || n == 0) return; const bool v = vor && ! sp; double p = sp ? ppq - versatz : vorPpq.load(); auto* L = b.getWritePointer (0); auto* R = b.getNumChannels() > 1 ? b.getWritePointer (1) : L; const double d = bpm / 60. / sr;
    for (int i = 0; i < n;) { int m = juce::jmin (n - i, 1024, juce::jmin (4096, juce::jmax (64, mxBlk))); if (v) { const double lb = loopB > loopA ? loopB.load() : ende.load(), la = loopB > loopA ? loopA.load() : 0.; if (p >= lb - 1e-9 || p < la - 1e-6) p = la; m = juce::jmax (1, juce::jmin (m, (int) std::ceil ((lb - p) / d))); } const double qa = sp ? hostA - versatz : loopB > loopA ? loopA.load() : 0., qb = sp ? hostB - versatz : loopB > loopA ? loopB.load() : ende.load(); eng.process (L + i, R + i, m, p, bpm, sp || v, qa, qb); { const float z = eng.spitze.load(); if (z > spitze.load()) spitze = z; } merkeMund (p); if (sp || v) p += m * d; i += m; } if (v) vorPpq = p; pos = p;
}
// ------------------------------------------------------------------ Oberflaeche -> Engine
void BandProcessor::vonUI (const String& t, const var& d)
{
    if (t == "hallo") { if (anUI) { const double a = juce::Time::getMillisecondCounterHiRes(); anUI ("start", startDaten()); anUI ("akk", akkordDaten()); notiere ("Oberflaeche meldet sich, Antwort in " + String (juce::Time::getMillisecondCounterHiRes() - a, 0) + " ms"); } }
    else if (t == "konfig") { if (! (bool) d["probe"]) konfig = d; lesen (d); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); } else if (t == "merk") merk = d;
    else if (t == "vor") spiel ((bool) d ? 1 : 0);
    else if (t == "leer") { if (vor) spiel (0); else if (reaper.da()) reaper.startStopp(); else spiel (1); } // Leertaste: Reaper, sonst eigenes Vorhoeren
    else if (t == "loop") { loopA = (double) d[0] * 4; loopB = (double) d[1] * 4; if (vor && loopB > loopA && (vorPpq < loopA || vorPpq >= loopB)) vorPpq = loopA.load(); }
    else if (t == "teil") // Songteil in Schleife: in Reaper laeuft die Schleife im Projekt mit, sonst im eigenen Vorhoeren
    {
        if (! d.isArray()) { const bool war = schlB > schlA; schlA = schlB = 0; loopA = loopB = 0; if (reaper.da()) reaper.schleifeAus(); juce::ignoreUnused (war); return; }
        schlA = (double) d[0] * 4; schlB = (double) d[1] * 4; if (reaper.da()) { vor = false; reaper.schleife (schlA + versatz, schlB + versatz); reaper.setzeCursor (schlA + versatz); if (! (reaper.zustand() & 1)) reaper.spiele(); } else { loopA = schlA; loopB = schlB; if (vorPpq < schlA || vorPpq >= schlB || ! vor) vorPpq = schlA; vor = true; }
    }
    else if (t == "sprung") { vorPpq = juce::jmax (0., (double) d * 4); if (reaper.da()) reaper.setzeCursor ((double) d * 4 + versatz); if (! hostSpielt) pos = vorPpq.load(); }
    else if (t == "druck") drucken ((double) d[0], (double) d[1]); else if (t == "akkNeu") { anker.leeren(); tlZeit = juce::Time(); sucheAkkorde(); } else if (t == "midiLeer") { midiZellen.clear(); schmutz = true; }
    else if (t == "midiholen") { juce::Array<var> N; juce::String name; if (! reaper.holMidi (N, name)) { if (anUI) anUI ("hinweis", String (juce::CharPointer_UTF8 ("Markier in Reaper zuerst das MIDI-Item."))); } else if (anUI) anUI ("midirein", obj ({ { "n", N }, { "name", name } })); }
    else if (t == "schlag") { const int l = juce::jlimit (0, juce::jmax (0, eng.anzahl() - 1), (int) d["lay"]); int w = (int) d["wahl"]; if (w < 0 && (size_t) l < S.size()) { const int pc = (int) d["pc"] == 1; auto x = eigenerSchlag (pc ? "Snares" : "Kicks", d["datei"].toString()); if (! x) return; S[(size_t) l].eig[pc] = x; eng.setSettings (S); } if (eng.anzahl()) eng.e[(size_t) l]->schlag ((int) d["pc"], w, .92f); }
    else if (t == "noten") noten (d); else if (t == "spek") { spekU.clear(); if (auto* a = d.getArray()) for (auto& x : *a) spekU.add (x.toString()); }
    else if (t == "dateien") imHintergrund ([this] { scanne (true); }); else if (t == "steht") notiere ("Oberflaeche steht: " + d.toString()); else if (t == "datei") dateiSchreiben (d);
    else if (t == "komplett") packeKomplett();
    else if (t == "sammeln") imHintergrund ([this] // alle Stories als ZIP neben den Story-Ordner legen und zeigen
    {
        auto o = ordner().getChildFile ("Stories"); auto z = ordner().getChildFile ("Meine Stories.zip"); juce::ZipFile::Builder b; int n = 0; for (auto& f : o.findChildFiles (juce::File::findFiles, true, "*.bastory")) { b.addFile (f, 9, f.getRelativePathFrom (o).replaceCharacter ('\\', '/')); ++n; } const auto pats = pcCache.getProperty ("pats", var()); if (pats.isObject()) b.addEntry (new juce::MemoryInputStream (juce::JSON::toString (pats).toRawUTF8(), std::strlen (juce::JSON::toString (pats).toRawUTF8()), true), 9, "Meine Patterns.json", juce::Time::getCurrentTime()); juce::TemporaryFile tmp (z); bool ok = false; { juce::FileOutputStream s (tmp.getFile()); ok = n > 0 && s.openedOk() && b.writeToStream (s, nullptr); } ok = ok && tmp.overwriteTargetFileWithTemporary();
        juce::MessageManager::callAsync ([this, ok, n, z, pats, w = lebt] { if (! *w) return; if (ok && std::getenv ("BAORDNER") == nullptr) z.revealToUser(); if (anUI) anUI ("hinweis", ok ? String (n) + " Stories liegen in \"Meine Stories.zip\"" + (pats.isObject() ? String (juce::CharPointer_UTF8 (", deine Pattern-Änderungen auch.")) : String (".")) : String (juce::CharPointer_UTF8 ("Das Packen hat nicht geklappt. Ist der Ordner Dokumente freigegeben?"))); });
    });
    else if (t == "ordner") { auto o = ordner().getChildFile (d.toString() == "drums" ? "Eigene Drums" : "Stories"); if (d.toString() == "drums") { o.getChildFile ("Kicks").createDirectory(); o.getChildFile ("Snares").createDirectory(); } o.createDirectory(); auto f = o.getChildFile (d.toString()); if (d.toString() != "drums" && d.toString().isNotEmpty() && f.existsAsFile()) f.revealToUser(); else o.startAsProcess(); }
    else if (t == "pc") { auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("KieseMusic").getChildFile ("BandArchitect.json"); pcCache = d; imHintergrund ([f, x = juce::JSON::toString (d)] { f.getParentDirectory().createDirectory(); f.replaceWithText (x); }); }
    else if (t == "marken") { juce::Array<var> A; for (auto& m : reaper.marken()) A.add (juce::Array<var> { m.region, m.a, m.b, m.n }); if (anUI) anUI ("marken", A); }
    else if (t == "eigeneDrums") { imHintergrund ([this] { eigenerListenlauf(); }); }
}
void BandProcessor::spiel (int an) { if (an && hostSpielt && reaper.da()) reaper.stopp(); vor = an != 0; if (vor && loopB <= loopA && vorPpq >= ende - .01) vorPpq = 0; if (vor && loopB > loopA && (vorPpq < loopA || vorPpq >= loopB)) vorPpq = loopA.load(); }
juce::File BandProcessor::ordner() { if (auto* e = std::getenv ("BAORDNER")) return juce::File (String::fromUTF8 (e)); return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("KieseMusic").getChildFile ("Band Architect"); }
// ---- Stories als Dateien: Stories/Genre/Name.bastory
/** nur im Hintergrund: listet den Ordner einmal auf und liest allein die Dateien, die neu oder geaendert sind */
bool BandProcessor::scanne (bool immer)
{
    const double a = juce::Time::getMillisecondCounterHiRes(); auto o = ordner().getChildFile ("Stories"); juce::Array<var> A; juce::int64 st = 1; int neu = 0; std::map<String, Gelesen> G;
    if (o.isDirectory()) for (const auto& e : juce::RangedDirectoryIterator (o, true, "*.bastory", juce::File::findFiles)) { if (schluss) return false; const auto f = e.getFile(); const auto p = f.getFullPathName(); const auto z = e.getModificationTime().toMilliseconds(); const auto gr = e.getFileSize(); if (gr > 2000000) continue; st += z % 100000007 + p.hashCode64() % 1000003 + gr; auto i = gelesen.find (p); auto& q = G[p]; if (i != gelesen.end() && i->second.zeit == z && i->second.gr == gr) q = std::move (i->second); else { q.zeit = z; q.gr = gr; q.text = f.loadFileAsString(); ++neu; } A.add (juce::Array<var> { f.getRelativePathFrom (o).replaceCharacter ('\\', '/'), q.text }); }
    gelesen = std::move (G); const bool anders = st != dStand; dStand = st; const double d = juce::Time::getMillisecondCounterHiRes() - a; if (neu || d > 500) notiere (String (A.size()) + " Stories, davon " + String (neu) + " gelesen in " + String (juce::roundToInt (d)) + " ms"); if (! anders && ! immer) return false;
    const var v = obj ({ { "l", A }, { "ort", o.getFullPathName() } }); { const juce::ScopedLock l (cacheL); dCache = v; } juce::MessageManager::callAsync ([this, v, w = lebt] { if (*w && anUI) anUI ("dateien", v); }); return true;
}
void BandProcessor::dateiSchreiben (const var& d)
{
    imHintergrund ([this, d]
    {
        auto o = ordner().getChildFile ("Stories"); auto pfad = [&] (const String& p) { juce::StringArray t; t.addTokens (p, "/", ""); auto f = o; for (int i = 0; i < juce::jmin (2, t.size()); ++i) { auto n = juce::File::createLegalFileName (t[i]).trim(); while (n.startsWithChar ('.')) n = n.substring (1); if (n.isEmpty()) n = "Ohne Namen"; f = f.getChildFile (n); } return f; };
        bool ok = true; if (auto* a = d["schreib"].getArray()) for (auto& x : *a) { auto f = pfad (x[0].toString()); ok &= f.getParentDirectory().createDirectory().wasOk() && f.replaceWithText (x[1].toString()); gelesen.erase (f.getFullPathName()); }
        if (auto* a = d["weg"].getArray()) for (auto& x : *a) { auto f = pfad (x.toString()); if (f.existsAsFile() && f.hasFileExtension ("bastory")) { if (! f.moveToTrash()) f.deleteFile(); if (f.getParentDirectory() != o && f.getParentDirectory().getNumberOfChildFiles (juce::File::findFilesAndDirectories) == 0) f.getParentDirectory().deleteFile(); } }
        if (! ok) juce::MessageManager::callAsync ([this, w = lebt] { if (*w && anUI) anUI ("hinweis", String (juce::CharPointer_UTF8 ("Die Datei lie\xc3\x9f sich nicht schreiben. Ist der Ordner Dokumente freigegeben?"))); }); scanne (true);
    });
}
void BandProcessor::storyImport (const juce::Array<juce::File>& L)
{
    imHintergrund ([this, L]
    {
        auto o = ordner().getChildFile ("Stories"); int n = 0; for (auto& f : L) { auto v = juce::JSON::parse (f); if (! v.isObject() || v["art"].toString() != "Story") continue; auto g = juce::File::createLegalFileName (v["g"].toString()).trim(); auto z = o.getChildFile (g.isEmpty() ? String ("Eigene") : g); z.createDirectory(); auto ziel = z.getChildFile (f.getFileNameWithoutExtension() + ".bastory"); if (ziel != f && f.copyFileTo (ziel)) ++n; else if (ziel == f) ++n; }
        scanne (true); juce::MessageManager::callAsync ([this, n, w = lebt] { if (*w && anUI) anUI ("hinweis", n == 0 ? String (juce::CharPointer_UTF8 ("Das war keine Story-Datei von Band Architect.")) : n == 1 ? String ("Story importiert.") : String (n) + " Stories importiert."); });
    });
}
void BandProcessor::eigenerListenlauf() { const var v = eigeneListe(); { const juce::ScopedLock l (cacheL); eCache = v; } juce::MessageManager::callAsync ([this, v, w = lebt] { if (*w && anUI) anUI ("eigeneDrums", v); }); }
// ---- eigene Kick- und Snare-Aufnahmen
var BandProcessor::eigeneListe() { auto o = ordner().getChildFile ("Eigene Drums"); juce::Array<var> r; for (auto* n : { "Kicks", "Snares" }) { juce::Array<var> a; for (auto& f : o.getChildFile (n).findChildFiles (juce::File::findFiles, false, "*.wav;*.aif;*.aiff;*.flac")) a.add (f.getFileName()); r.add (a); } return r; }
std::shared_ptr<const ba::Eigen> BandProcessor::eigenerSchlag (const String& ord, const String& name)
{
    if (name.isEmpty()) return {}; auto f = ordner().getChildFile ("Eigene Drums").getChildFile (ord).getChildFile (juce::File::createLegalFileName (name)); if (! f.existsAsFile()) return {}; auto& c = eigenC[f.getFullPathName()]; if (c.second && c.first == f.getLastModificationTime()) return c.second;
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
    if (i == ba::iGtr) { N.gtrDbl = (int) g ("gtrDbl", 1); N.cab = (int) g ("cab", 2); N.mic = g ("mic", .35); } if (i == ba::iAco) N.dbl = (int) g ("dbl", 1); if (i == ba::iBass) { N.bassArt = (int) g ("bassArt", 0); N.bassAmp = juce::jlimit (0, 3, (int) g ("bassAmp", 0)); N.cabB = (int) z ("cab", 2); N.micB = z ("mic", .35); }
    if (i == ba::iDrums) { N.kit = juce::jlimit (0, 2, (int) g ("kit", 0)); N.ekit = juce::jlimit (0, 9, (int) g ("ekit", 0)); N.metal = juce::jlimit (0.f, 1.f, g ("metal", .5)); feld ("dPeg", N.dPeg, 8); feld ("dAtt", N.dAtt, 8); feld ("dSus", N.dSus, 8); feld ("dTon", N.dTon, 8); int j = 0; for (auto* n : { "kick", "snare" }) { N.wahl[j] = juce::jlimit (-1, 119, (int) z (n, 0)); if (N.wahl[j] < 0) { N.eig[j] = eigenerSchlag (j ? "Snares" : "Kicks", o[J (j ? "snareF" : "kickF")].toString()); if (! N.eig[j]) N.wahl[j] = 0; } ++j; } if (auto* w = o[J ("dSet")].getArray()) for (int q = 2; q < juce::jmin (8, w->size()); ++q) N.wahl[q] = juce::jlimit (0, 119, (int) (*w)[q]); }
    if (i == ba::iEns) { feld ("sPeg", N.sPeg, 5); feld ("sPan", N.sPan, 5); } if (i == ba::iChor) { feld ("cPeg", N.cPeg, 4); N.vokal = juce::jlimit (-1, 3, (int) z ("vokal", -1)); } if (i == ba::iKiese) { feld ("kPeg", N.kPeg, 4); N.kVokal = juce::jlimit (-1, 5, (int) z ("vokal", -1)); } if (i == ba::iPulse) { N.pTon = juce::jlimit (0, 2, (int) z ("pTon", 0)); N.pWurf = juce::jlimit (1, 9999, (int) z ("pWurf", 1)); }
}
static std::vector<ba::Clip> clipsLesen (const var& l, int inst)
{
    std::vector<ba::Clip> R; if (auto* o = l.getArray()) for (auto& c : *o) { if (c.size() < 7) continue; ba::Clip q; q.a = c[0]; q.b = c[1]; q.lv = juce::jlimit (0.f, 1.f, (float) (double) c[2]); q.pat = juce::jlimit (0, juce::jmax (0, ba::patCount (inst) - 1), (int) c[3]); q.seed = (int) c[4]; q.tempo = juce::jlimit (-1, 1, (int) c[5]); q.up = juce::jlimit (-12, 12, (int) c[6]); if (auto* e = c.size() > 7 ? c[7].getArray() : nullptr) for (auto& x : *e) { if (x.size() < 7) continue; ba::Edit y; y.b = juce::jlimit (0, 3, (int) x[0]); y.p = juce::jlimit (0.f, 3.99f, (float) (double) x[1]); y.d = juce::jlimit (.05f, 16.f, (float) (double) x[2]); y.v = juce::jlimit (.05f, 1.f, (float) (double) x[3]); y.neu = (bool) x[4]; y.k = juce::jlimit (-99, 111, (int) x[5]); if (y.k == ba::kLeer) y.neu = false; else y.k = juce::jmax (-8, y.k); y.ref = juce::jlimit (0, 120, (int) x[6]); q.ed.push_back (y); } if (q.b > q.a && q.a >= 0) R.push_back (q); } return R;
}
void BandProcessor::lesen (const var& k)
{
    using J = juce::Identifier; ba::Settings G; auto f = [&] (const var& o, const char* n, double a) { const auto v = o[J (n)]; return v.isVoid() ? a : (double) v; }; auto z = [&] (const var& o, const char* n, double a) { return (float) f (o, n, a); }; const bool neuV = (int) k["kv"] >= 3;
    if (auto* p = k["parts"].getArray()) for (auto& x : *p) { ba::Part q; q.a = x[0]; q.b = x[1]; q.art = juce::jlimit (0, 8, (int) x[2]); if (q.b > q.a) G.parts.push_back (q); }
    if (auto* p = k["ueb"].getArray()) for (auto& x : *p) if (x.size() > 1) { ba::Weg w; w.a = juce::jmax (0., (double) x[0]); w.b = (double) x[1]; if (w.b >= w.a) G.wege.push_back (w); }
    G.kino = z (k, "kino", .4); G.master = z (k, "master", .82); G.deharsh = z (k, "deharsh", .6); float su[5] { 0, 0, 0, .35f, 0 }; if (auto* l = k["sum"].getArray()) for (int i = 0; i < juce::jmin (5, l->size()); ++i) su[i] = (float) (double) (*l)[i]; G.sumTief = su[0]; G.sumMitte = su[1]; G.sumAir = su[2]; G.sumGlue = su[3]; G.sumDruck = su[4]; G.bpm = S[0].bpm;
    std::vector<ba::Settings> N { G }; std::vector<Spur> SP; if (auto* b = k["tracks"].getArray()) for (auto& m : *b)
    {
        ba::Slot s; s.inst = ba::instOf (m["id"].toString().toStdString()); if (s.inst < 0) continue; int lay = 0; while (lay < (int) N.size()) { bool da = false; for (auto& x : N[(size_t) lay].band) da |= x.inst == s.inst; if (! da) break; ++lay; } if (! m["lay"].isVoid()) { const int w = juce::jlimit (0, ba::Buehne::MAX - 1, (int) m["lay"]); bool da = false; if (w < (int) N.size()) for (auto& x : N[(size_t) w].band) da |= x.inst == s.inst; if (! da) lay = w; } if (lay >= ba::Buehne::MAX) continue; while ((int) N.size() <= lay) { N.push_back (G); N.back().lay = (int) N.size() - 1; } auto& T = N[(size_t) lay];
        s.vol = z (m, "vol", .78); s.pan = juce::jlimit (-1.f, 1.f, z (m, "pan", 0)); s.mute = m["mute"]; s.solo = m["solo"]; s.uA = juce::jlimit (0.f, 1.f, z (m, "ua", .35)); s.uT = juce::jlimit (0.f, 1.f, z (m, "ut", .7)); s.virt = z (m, "virt", .5); s.human = z (m, "human", .7) * 1.15f; T.human[s.inst] = s.human; if (neuV) if (auto* o = m["kurve"].getArray()) for (auto& x : *o) s.kurve.push_back (juce::jlimit (0.f, 1.f, (float) (double) x));
        if (auto* o = m["tm"].getArray()) for (auto& x : *o) if (x.size() > 7) { ba::TeilMix t; t.a = x[0]; t.b = x[1]; t.vol = juce::jlimit (0.f, 3.f, (float) (double) x[2]); for (int q = 0; q < 5; ++q) t.d[q] = juce::jlimit (-1.f, 1.f, (float) (double) x[3 + q]) * (q == 4 ? .7f : 1.f); T.tm[s.inst].push_back (t); } s.clips = clipsLesen (m["clips"], s.inst); klangLesen (T, s.inst, m["snd"].isObject() ? m["snd"] : k["snd"][J (ba::instId (s.inst))], k); String u = m["u"].toString(); if (u.isEmpty()) u = m["id"].toString(); SP.push_back ({ u, m["name"].toString(), lay, s.inst }); T.band.push_back (std::move (s));
    }
    src = (int) f (k, "src", 0); start = juce::jmax (1, (int) f (k, "start", 1)); wurf = (uint64_t) juce::jmax (1, (int) f (k, "wurf", 1)); takte = juce::jlimit (1, 900, (int) f (k, "takte", 32)); schleife = k["schleife"].isVoid() || (bool) k["schleife"]; probe = k["probe"];
    eigene.clear(); if (auto* c = k["cells"].getArray()) for (auto& x : *c) { ba::Chord q; q.leer = true; q.name = "-"; const auto t = x.toString(); if (t.isNotEmpty() && t != "-") ba::parseChord (t.toStdString(), q); eigene.push_back (q); } demo.clear(); if (auto* c = k["demo"].getArray()) for (auto& x : *c) { ba::Chord q; if (ba::parseChord (x.toString().toStdString(), q)) demo.push_back (q); } korr.clear(); if (auto* c = k["korr"].getDynamicObject()) for (auto& p : c->getProperties()) korr[p.name.toString().substring (1).getIntValue()] = p.value.toString();
    std::set<int> A, B; for (auto& x : S) for (auto& b : x.band) A.insert (b.inst); for (auto& x : N) for (auto& b : x.band) B.insert (b.inst); S = std::move (N); spuren = std::move (SP); eng.setSettings (S); schmutz = true; if (A != B && pack.ok()) warm();
}
/** Noten eines Musters ueber vier Takte, so wie sie an dieser Stelle im Song klingen: fuer den Noten-Editor und die Bilder der Variationen */
void BandProcessor::noten (const var& d)
{
    if (! anUI) return; const int inst = ba::instOf (d["id"].toString().toStdString()); if (inst < 0) return; const int a = juce::jmax (0, (int) d["a"]); std::vector<ba::Chord> K; for (int i = 0; i < 8; ++i) { ba::Chord c; c.leer = true; const size_t q = (size_t) (a * 2 + i); if (q < C.size()) c = C[q]; if (c.leer) { for (size_t j = juce::jmin (q, C.size()); j-- > 0 && c.leer;) c = C[j]; } if (c.leer && ! demo.empty()) c = demo[q % demo.size()]; if (c.leer) ba::parseChord ("C", c); K.push_back (c); }
    std::vector<ba::Settings> V; int ziel = 0; for (auto& x : S) for (auto& b : x.band) if (b.inst == ba::iGtr && inst != ba::iGtr) { ba::Settings g = x; g.band = { b }; g.band[0].clips.clear(); for (auto c : b.clips) { c.a -= a; c.b -= a; if (c.b <= 0 || c.a >= 4) continue; c.a = juce::jmax (0., c.a); g.band[0].clips.push_back (c); } g.band[0].kurve.clear(); g.parts.clear(); g.lay = (int) V.size(); V.push_back (g); break; }
    ba::Settings T = S[0]; T.band.clear(); T.parts = { { 0, 4, juce::jlimit (0, 8, (int) d["teil"]) } }; klangLesen (T, inst, d["snd"], konfig); ba::Slot s; s.inst = inst; s.uA = d["ua"].isVoid() ? .35f : (float) (double) d["ua"]; s.uT = .3f; juce::Array<var> c { 0, 4, d["lv"].isVoid() ? var (.7) : d["lv"], d["pat"], d["seed"], 0, d["up"], d["ed"] }; juce::Array<var> cl; cl.add (var (c)); s.clips = clipsLesen (var (cl), inst); T.band.push_back (s); for (auto& q : s.clips) for (auto& y : q.ed) if (y.k == ba::kLeer) { T.wege = { { 4, 4 } }; break; } ziel = (int) V.size(); T.lay = 0; V.push_back (T); auto P = planerN.alle (V, K, wurf);
    juce::Array<var> N; std::set<std::pair<int, int>> da; for (auto& e : P[(size_t) ziel]->ev[inst]) { if (e.t >= 16 - 1e-6 || N.size() > 700) continue; const int tk = juce::roundToInt (e.t * 48); if (! da.insert ({ tk, e.note }).second) continue; int n = e.note; double t0 = e.t, len = e.d; juce::ignoreUnused (t0); N.add (juce::Array<var> { juce::roundToInt (e.t * 1000) / 1000., juce::roundToInt (juce::jmin (16 - e.t, len) * 1000) / 1000., n, juce::roundToInt (e.vel * 100) / 100. }); }
    juce::Array<var> ch, pc, sk; auto L0 = ba::scaleOf (K); for (auto& c2 : K) { ch.add (String (c2.name)); juce::Array<var> p, q; for (int i : c2.iv) p.add ((c2.root + i) % 12); auto L = ba::localScale (L0, c2); int n = c2.root + 60; for (int i = 0; i < 7; ++i) { q.add (n % 12); n = ba::step (n, 1, L); } pc.add (p); sk.add (q); } anUI ("noten", obj ({ { "nr", d["nr"] }, { "n", N }, { "ch", ch }, { "pc", pc }, { "sk", sk } }));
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
    versatz = src == 0 ? (start - 1) * 4. : 0.; planBpm = (float) hostBpm.load(); for (auto& x : S) x.bpm = planBpm; ende = C.empty() ? takte * 4. : juce::jmin (takte * 4., (double) C.size() * 2); if (C.empty()) eng.setPlan ({}); else eng.setPlan (planer.alle (S, C, wurf)); if (anUI) { const auto m = C; C = echt; anUI ("akk", akkordDaten()); C = m; }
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
        S T[6] = { start }; for (int k = 1; k < 6; ++k) { const String n = k != 4 ? "BandArchitect_" + String (k == 5 ? 5 : k + 1) + ".bapack" : String ("BandArchitect_Kiese.km"); for (auto& d : { start.getSiblingFile (n), S::getSpecialLocation (S::userDocumentsDirectory).getChildFile ("KieseMusic/Band Architect").getChildFile (n), S::getSpecialLocation (S::commonApplicationDataDirectory).getChildFile ("KieseMusic/Band Architect").getChildFile (n), S::getSpecialLocation (S::userHomeDirectory).getChildFile ("Downloads").getChildFile (n) }) if (T[k] == S() && d.existsAsFile()) T[k] = d; }
        juce::int64 summe = 0; int zahl = 0; for (auto& f : T) if (f != S()) { summe += f.getSize(); ++zahl; } const auto ziel = start.getSiblingFile (KOMPLETT), tmp = start.getSiblingFile ("BandArchitect_Komplett.teil"); if (start.getBytesFreeOnVolume() < summe + 50000000) { sag (U ("Dafür ist nicht genug Platz: Es braucht ") + String ((double) summe / 1e9, 1).replaceCharacter ('.', ',') + " GB."); packt = false; return; }
        bool ok = true; tmp.deleteFile(); { juce::FileOutputStream o (tmp); juce::HeapBlock<char> b (4 << 20); std::vector<char> kopf (4096, 0); std::memcpy (kopf.data(), "BAKOMPL1", 8); const uint32_t n5 = 6; std::memcpy (kopf.data() + 8, &n5, 4); ok = o.openedOk() && o.write (kopf.data(), kopf.size()); juce::int64 pos = 4096, fertigB = 0; int anteil = -1;
            for (int k = 0; k < 6 && ok; ++k) { if (T[k] == S()) continue; juce::FileInputStream i (T[k]); const juce::int64 l = T[k].getSize(); const uint64_t a = (uint64_t) pos, g = (uint64_t) l; std::memcpy (kopf.data() + 16 + 16 * k, &a, 8); std::memcpy (kopf.data() + 24 + 16 * k, &g, 8); juce::int64 m = 0; ok = i.openedOk(); while (ok && m < l) { if (schluss) { ok = false; break; } const int q = i.read (b, 4 << 20); if (q <= 0) { ok = false; break; } ok = o.write (b, (size_t) q); m += q; fertigB += q; const int p = (int) (fertigB * 10 / juce::jmax<juce::int64> (1, summe)); if (p != anteil) { anteil = p; if (p < 10) sag (U ("Packe eine große Datei: ") + String (p * 10) + " %"); } } pos += l; const int rest = (int) ((4096 - pos % 4096) % 4096); if (ok && rest) { std::vector<char> z ((size_t) rest, 0); ok = o.write (z.data(), z.size()); pos += rest; } }
            if (ok) { o.flush(); ok = o.setPosition (0) && o.write (kopf.data(), kopf.size()); o.flush(); ok = ok && ! o.getStatus().failed(); } }
        for (int k = 0; k < 6 && ok; ++k) if (k != 4 && T[k] != S()) { ba::Pack p;
           #if JUCE_WINDOWS
            ok = p.open (std::wstring (tmp.getFullPathName().toWideCharPointer()), k);
           #else
            ok = p.open (tmp.getFullPathName().toStdString(), k);
           #endif
        }
        if (ok) { ziel.deleteFile(); ok = tmp.moveFileTo (ziel); } if (! ok) tmp.deleteFile(); packt = false; notiere (ok ? "Komplettdatei geschrieben" : "Komplettdatei fehlgeschlagen"); if (schluss) return;
        if (ok) sag (U ("Fertig. Alles steckt jetzt in BandArchitect_Komplett.bapack, die ") + String (zahl) + U (" einzelnen Dateien kannst du löschen."), true, ziel); else sag (U ("Das Packen hat nicht geklappt. Deine Dateien sind unverändert."));
    });
}
/** laeuft im Hintergrund */
void BandProcessor::ladeAvatar (const juce::File& neben)
{
    using S = juce::File; static juce::CriticalSection cl; static std::weak_ptr<const std::vector<std::byte>> alle; const juce::ScopedLock sl (cl); auto d = alle.lock(); const String n = "BandArchitect_Kiese.km";
    if (const auto g = neben.getSiblingFile (KOMPLETT); ! d && g.existsAsFile()) { juce::FileInputStream i (g); uint8_t k[96] {}; if (i.openedOk() && i.read (k, 96) == 96 && std::memcmp (k, "BAKOMPL1", 8) == 0) { uint64_t o = 0, l = 0; std::memcpy (&o, k + 16 + 64, 8); std::memcpy (&l, k + 24 + 64, 8); if (l > 1000 && l < 200000000 && o + l <= (uint64_t) g.getSize()) { std::vector<std::byte> v ((size_t) l); if (i.setPosition ((juce::int64) o) && i.read (v.data(), (int) l) == (int) l && std::memcmp (v.data(), "KMAV", 4) == 0) { d = std::make_shared<const std::vector<std::byte>> (std::move (v)); alle = d; notiere ("Kiese-Figur geladen"); } } } }
    if (! d) for (auto& f : { neben.getSiblingFile (n), S::getSpecialLocation (S::userDocumentsDirectory).getChildFile ("KieseMusic/Band Architect").getChildFile (n), S::getSpecialLocation (S::commonApplicationDataDirectory).getChildFile ("KieseMusic/Band Architect").getChildFile (n), S::getSpecialLocation (S::userHomeDirectory).getChildFile ("Downloads").getChildFile (n) }) { if (schluss) return; if (! f.existsAsFile() || f.getSize() < 1000 || f.getSize() > 200000000) continue; juce::FileInputStream i (f); std::vector<std::byte> v ((size_t) f.getSize()); if (! i.openedOk() || i.read (v.data(), (int) v.size()) != (int) v.size() || std::memcmp (v.data(), "KMAV", 4) != 0) continue; d = std::make_shared<const std::vector<std::byte>> (std::move (v)); alle = d; notiere ("Kiese-Figur geladen"); break; }
    if (! d) return; { const juce::ScopedLock l (avL); avatar = d; } juce::MessageManager::callAsync ([this, w = lebt] { if (*w && anUI) anUI ("avatar", true); });
}
void BandProcessor::processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) { umgangen = true; puls.fetch_add (1, std::memory_order_relaxed); juce::ignoreUnused (m); b.clear(); }
void BandProcessor::timerCallback()
{
    if (anUI) { const var m = mundDaten(); const uint64_t k = m.isArray() ? 2 : 0; if (k || mundZuletzt) anUI ("mund", m); mundZuletzt = k; } if ((halb ^= 1) != 0) return; // Lippen 50 mal je Sekunde, alles andere 25 mal
    { const uint32_t p = puls.load(); pulsStill = p == pulsAlt ? pulsStill + 1 : 0; pulsAlt = p; }
    ++tick; if (reaper.da() && ! hostSpielt && ! vor) { const double c = reaper.cursorPpq(); if (std::abs (c - rCur) > 1e-4) { rCur = c; vorPpq = juce::jmax (0., c - versatz); } } if (tick % 12 == 0 && src == 1) sucheAkkorde(); if (mf.getNumReady()) sichereMidi(); if (std::abs (planBpm - (float) hostBpm.load()) > .3f && tick % 6 == 0) schmutz = true; if (schmutz && tick % 2 == 0) planen(); if (tick % 125 == 0 && anUI && ! scannt.exchange (true)) imHintergrund ([this] { scanne (false); scannt = false; }); if (anUI) anUI ("live", liveDaten());
}
void BandProcessor::sucheAkkorde()
{
    const bool bekannt = tempoBekannt; const auto z = kmchord::linkFile().getLastModificationTime(); if (z == tlZeit && ! (anker.vorlaeufig && bekannt)) return; kmchord::Timeline t; if (! kmchord::read (t)) return; tlZeit = z; if (hostSpielt) tlPpq0 = hostPpq - hostZeit * hostBpm / 60.; if (std::abs (tlPpq0) < .05) tlPpq0 = 0;
    info = t.state == 0 ? String() : t.state == 1 ? String (L"Der Chord Detector h\u00f6rt gerade zu: ") + String (juce::roundToInt (t.progress * 100)) + " %" : String (L"Akkorde vom Chord Detector: ") + String ((int) t.segs.size()) + " Abschnitte" + (t.trackName.isNotEmpty() ? ", Spur " + t.trackName : String());
    if (t.state == 1 && t.segs.empty() && ! anker.segs.empty()) { if (anUI) anUI ("akk", akkordDaten()); return; } // er hoert neu zu: bis das Ergebnis da ist, gelten die bisherigen Akkorde
    const bool karte = reaper.kannZeit(); const double b = hostBpm / 60., v = tlPpq0; const bool neu = anker.lies (t, [this, karte, b, v] (double s) { return karte ? reaper.qnVon (s) : s * b + v; }, ! karte && ! bekannt); if (neu) schmutz = true; else if (anUI) anUI ("akk", akkordDaten());
}
void BandProcessor::sichereMidi()
{
    int a, b, c, d; const int n = mf.getNumReady(); mf.prepareToRead (n, a, b, c, d); bool neu = false; auto eins = [&] (const MidiWechsel& w) { if (w.ppq < -.2 || juce::BigInteger ((int) w.pcs).countNumberOfSetBits() < 2) return; const int z = juce::jmax (0, (int) std::floor ((w.ppq + .35) / 2.)); const String k = chordAusMidi (w.pcs, w.bass); if (midiZellen[z] != k) { midiZellen[z] = k; neu = true; } }; for (int i = 0; i < b; ++i) eins (mbuf[(size_t) (a + i)]); for (int i = 0; i < d; ++i) eins (mbuf[(size_t) (c + i)]); mf.finishedRead (b + d); if (neu && src == 2) schmutz = true;
}
var BandProcessor::startDaten() { var e, f; { const juce::ScopedLock l (cacheL); e = eCache; f = dCache; } if (! e.isArray()) e = juce::Array<var> { juce::Array<var>(), juce::Array<var>() }; juce::Array<var> P, K; for (auto& p : ba::patterns()) P.add (juce::Array<var> { ba::instId (p.inst), String::fromUTF8 (p.cat), String::fromUTF8 (p.name) }); for (int i = ba::iPad; i <= ba::iPulse; ++i) for (auto& k : ba::klaenge (i)) K.add (juce::Array<var> { ba::instId (i), String::fromUTF8 (k.kat), String::fromUTF8 (k.name) }); for (int i = ba::iBrass; i < ba::iCount; ++i) for (auto& k : ba::naturKlaenge (i)) K.add (juce::Array<var> { ba::instId (i), String::fromUTF8 (k.kat), String::fromUTF8 (k.name) }); return obj ({ { "pat", P }, { "klang", K }, { "merk", merk }, { "pack", paketText() }, { "keinPack", ! pack.ok() && ! laedt }, { "pack2", pack2.ok() }, { "pack3", pack3.ok() }, { "pack4", pack4.ok() }, { "pack5", pack5.ok() }, { "pc", pcCache }, { "avatar", avatarDaten() != nullptr }, { "laedt", laedt.load() }, { "eigeneDrums", e }, { "dateien", f }, { "reaper", reaper.da() }, { "test", std::getenv ("BA_PROTOKOLL") != nullptr } }); }
var BandProcessor::liveDaten()
{
    auto r = [] (float x) { return juce::roundToInt (x * 1000) / 1000.0; }; auto* m = new juce::DynamicObject(); auto* t = new juce::DynamicObject(); for (auto& s : spuren) if (s.lay < eng.anzahl()) { auto& e = *eng.e[(size_t) s.lay]; m->setProperty (juce::Identifier (s.u), juce::Array<var> { r (e.meter[s.inst * 2].load()), r (e.meter[s.inst * 2 + 1].load()), r (e.gr[s.inst].load()) }); if (s.inst == ba::iDrums) { juce::Array<var> q; for (auto& x : e.trom) q.add (r (x.exchange (0))); t->setProperty (juce::Identifier (s.u), q); } }
    const bool h = hostSpielt; auto o = obj ({ { "takt", hoerbar() / 4. }, { "sp0", r (spitze.exchange (0)) }, { "byp", umgangen.load() || (pulsStill > 14 && reaper.da() && (reaper.zustand() & 1) != 0) }, { "bpm", hostBpm.load() }, { "host", h }, { "vor", vor.load() && ! h }, { "m", var (m) }, { "g", r (eng.gr.load()) }, { "t", var (t) }, { "s", juce::Array<var> { r (eng.meter[0].load()), r (eng.meter[1].load()) } } }); if (spekU.size()) o.getDynamicObject()->setProperty ("sp", spektrum()); return o;
}
var BandProcessor::akkordDaten() { juce::Array<var> a; for (auto& c : C) a.add (c.leer ? String ("-") : String (c.name)); String inf = src == 1 ? info : src == 2 && ! midiZellen.empty() ? String (L"Gelernt: ") + String ((int) midiZellen.size()) + " Akkordwechsel aus der MIDI-Spur" : String(); return obj ({ { "z", a }, { "src", src }, { "demo", istDemo }, { "info", inf }, { "ton", tonart (C) } }); }
// ------------------------------------------------------------------ Drucken: jede Spur einzeln als WAV
void BandProcessor::drucken (double a, double b)
{
    if (! pack.ok() || (druckT && druckT->isThreadRunning()) || C.empty()) return; auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("KieseMusic").getChildFile ("Band Architect").getChildFile ("Drucke").getChildFile (juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S")); auto plan = planer.alle (S, C, wurf); b = juce::jmin (b, plan[0]->laenge / 4.);
    struct D : juce::Thread { BandProcessor& p; std::vector<ba::Settings> s; std::vector<std::shared_ptr<ba::Plan>> pl; std::vector<Spur> sp; double a, b, r, bpm; juce::File dir; D (BandProcessor& q, std::vector<ba::Settings> z, std::vector<std::shared_ptr<ba::Plan>> k, double x, double y, juce::File f) : Thread ("BA Druck"), p (q), s (z), pl (k), sp (q.spuren), a (x), b (y), r (q.sr), bpm (q.hostBpm), dir (f) {}
        void run() override
        {
            auto e = std::make_unique<ba::Buehne>(); e->pk = &p.pack; e->pk2 = &p.pack2; e->pk3 = &p.pack3; e->pk4 = &p.pack4; e->pk5 = &p.pack5; e->prepare (r, 512); for (auto& q : s) for (auto& x : q.band) { x.mute = false; x.solo = false; } e->setSettings (s); e->setPlan (pl); if (! dir.createDirectory()) { melde ("Ordner konnte nicht angelegt werden"); return; } juce::WavAudioFormat wf; std::vector<std::unique_ptr<juce::AudioFormatWriter>> W; std::vector<std::pair<int, int>> I; juce::Array<juce::File> F; for (auto& x : sp) { auto n = juce::File::createLegalFileName (x.name.isEmpty() ? String (ba::instId (x.inst)) : x.name); auto f = dir.getChildFile (n + ".wav"); for (int q = 2; F.contains (f); ++q) f = dir.getChildFile (n + " " + String (q) + ".wav"); auto* o = new juce::FileOutputStream (f); if (auto* w = wf.createWriterFor (o, r, 2, 32, {}, 0)) { W.emplace_back (w); I.push_back ({ x.lay, x.inst }); F.add (f); } else delete o; }
            const size_t NL = (size_t) e->anzahl(); std::vector<std::vector<float>> t (NL * ba::iCount * 2, std::vector<float> (512)); std::vector<std::vector<float*>> pt (NL); std::vector<float**> pp; for (size_t y = 0; y < NL; ++y) for (int i = 0; i < ba::iCount * 2; ++i) pt[y].push_back (t[y * ba::iCount * 2 + (size_t) i].data()); for (auto& x : pt) pp.push_back (x.data()); std::vector<float> l (512), q (512); double ppq = a * 4; const double z = b * 4, d = bpm / 60. / r; const juce::int64 tot = (juce::int64) ((z - ppq) / d + 3.0 * r); juce::int64 k = 0; int lp = -1; while (k < tot && ! threadShouldExit()) { const int n = 512; e->process (l.data(), q.data(), n, ppq, bpm, ppq < z, 0, 0, pp.data()); if (ppq < z) ppq += n * d; for (size_t i = 0; i < W.size(); ++i) { const float* c[2] = { pt[(size_t) I[i].first][(size_t) I[i].second * 2], pt[(size_t) I[i].first][(size_t) I[i].second * 2 + 1] }; W[i]->writeFromFloatArrays (c, 2, n); } k += n; const int pc = (int) (100 * k / tot); if (pc != lp) { lp = pc; melde ("Drucke " + String (pc) + " %"); } } W.clear(); melde (String (F.size()) + " Spuren fertig, unten in Reaper ziehen"); juce::MessageManager::callAsync ([pp2 = &p, F, lebt = lebend] { if (*lebt) { pp2->letzterDruck = F; if (pp2->gedruckt) pp2->gedruckt (F); } });
        }
        std::shared_ptr<bool> lebend = std::make_shared<bool> (true); ~D() override { *lebend = false; } void melde (const String& m) { juce::MessageManager::callAsync ([pp = &p, m, l = lebend] { if (*l && pp->anUI) pp->anUI ("druck", m); }); } }; druckT = std::make_unique<D> (*this, S, plan, a, b, dir); druckT->startThread();
}
void BandProcessor::getStateInformation (juce::MemoryBlock& mb) { auto o = obj ({ { "v", 2 }, { "merk", merk }, { "konfig", konfig }, { "paket", paketDatei.getFullPathName() }, { "anker", anker.alsVar() } }); auto* m = new juce::DynamicObject(); for (auto& z : midiZellen) m->setProperty (juce::Identifier ("z" + String (z.first)), z.second); o.getDynamicObject()->setProperty ("midi", var (m)); const auto s = juce::JSON::toString (o, true); mb.replaceAll (s.toRawUTF8(), s.getNumBytesAsUTF8()); }
void BandProcessor::setStateInformation (const void* d, int n) { const auto o = juce::JSON::parse (String::fromUTF8 ((const char*) d, n)); if (! o.isObject()) return; merk = (int) o["v"] >= 2 ? o["merk"] : var(); konfig = (int) o["v"] >= 2 ? o["konfig"] : var(); anker.ausVar (o["anker"]); tlZeit = juce::Time(); midiZellen.clear(); if (auto* m = o["midi"].getDynamicObject()) for (auto& p : m->getProperties()) midiZellen[p.name.toString().substring (1).getIntValue()] = p.value.toString(); if (! pack.ok()) { juce::File f (o["paket"].toString()); if (o["paket"].toString().isNotEmpty()) { if (laedt) paketWunsch = f; else ladePaket ({ f }); } } if (konfig.isObject()) lesen (konfig); if (anUI) anUI ("start", startDaten()); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BandProcessor(); }
