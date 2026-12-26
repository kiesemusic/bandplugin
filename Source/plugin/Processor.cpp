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
static var obj (std::initializer_list<std::pair<const char*, var>> l) { auto* o = new juce::DynamicObject(); for (auto& p : l) o->setProperty (p.first, p.second); return var (o); }

BandProcessor::BandProcessor() : AudioProcessor (BusesProperties().withOutput ("Band", juce::AudioChannelSet::stereo(), true))
{
    eng.pk = &pack; eng.pk2 = &pack2; auto doc = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("KieseMusic").getChildFile ("Band Architect"), all = juce::File::getSpecialLocation (juce::File::commonApplicationDataDirectory).getChildFile ("KieseMusic").getChildFile ("Band Architect"), nah = juce::File::getSpecialLocation (juce::File::currentApplicationFile); juce::Array<juce::File> K; auto merkF = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("KieseMusic").getChildFile ("BandArchitect_Paket.txt"); if (merkF.existsAsFile()) K.add (juce::File (merkF.loadFileAsString().trim()));
    for (auto& d : { doc, all, nah, nah.getParentDirectory(), juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads") }) K.add (d.getChildFile ("BandArchitect.bapack")); if (auto* e = std::getenv ("BAPACK")) K.insert (0, juce::File (String::fromUTF8 (e))); for (auto& f : K) if (f.existsAsFile() && ladePaket (f)) break; startTimerHz (25);
}
BandProcessor::~BandProcessor() { stopTimer(); if (druckT) druckT->stopThread (20000); if (warmT) warmT->stopThread (20000); }
bool BandProcessor::ladePaket (const juce::File& f)
{
    if (warmT) warmT->stopThread (20000); suspendProcessing (true); bereit = false; eng.stopp(); eng.setPlan (nullptr);
   #if JUCE_WINDOWS
    const bool ok = pack.open (std::wstring (f.getFullPathName().toWideCharPointer()));
   #else
    const bool ok = pack.open (f.getFullPathName().toStdString());
   #endif
    paketDatei = ok ? f : juce::File(); if (ok) { oeffne2 (f); auto m = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("KieseMusic").getChildFile ("BandArchitect_Paket.txt"); m.getParentDirectory().createDirectory(); m.replaceWithText (f.getFullPathName()); } eng.prepare (sr, juce::jmax (64, mxBlk)); eng.setSettings (S); bereit = ok; schmutz = true; suspendProcessing (false); if (ok) warm(); if (anUI) anUI ("pack", obj ({ { "pack", paketText() }, { "keinPack", ! ok }, { "pack2", pack2.ok() } })); return ok;
}
void BandProcessor::oeffne2 (const juce::File& f)
{
    const String n = "BandArchitect_2.bapack"; for (auto& d : { f.getSiblingFile (n), juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("KieseMusic").getChildFile ("Band Architect").getChildFile (n), juce::File::getSpecialLocation (juce::File::commonApplicationDataDirectory).getChildFile ("KieseMusic").getChildFile ("Band Architect").getChildFile (n), juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads").getChildFile (n) }) if (d.existsAsFile())
    {
       #if JUCE_WINDOWS
        if (pack2.open (std::wstring (d.getFullPathName().toWideCharPointer()))) return;
       #else
        if (pack2.open (d.getFullPathName().toStdString())) return;
       #endif
    }
}
String BandProcessor::paketText() const { return pack.ok() ? "Samples: " + paketDatei.getFullPathName() + (pack2.ok() ? " + BandArchitect_2" : "") : "Samples: " + String (pack.fehler.empty() ? "noch kein Paket" : pack.fehler); }
/** Samples der spielenden Instrumente vorab in den Speichercache holen, damit nichts ruckelt */
void BandProcessor::warm()
{
    struct W : juce::Thread { ba::Pack &p, &p2; ba::Settings s; W (ba::Pack& q, ba::Pack& q2, const ba::Settings& z) : Thread ("BA Samples"), p (q), p2 (q2), s (z) {} void run() override { static const std::vector<const char*> N[ba::iCount] = { { "g1", "g2", "m1", "m2" }, { "pi" }, { "ak" }, { "bf", "bp", "bg" }, { "dp", "dn", "dx", "dr", "de" }, { "Svs", "Sas", "Scs", "Skb", "Kvs", "Kas", "Kcs", "Kkb", "Pvs", "Pas", "Pcs", "Pkb", "Tvs", "Tas", "Tcs" }, { "Sv1", "Kv1" }, { "Ssa", "Ksa" }, { "Svc", "Scs", "Ksc", "Kgc" }, { "Skb", "Kkb", "Pkb" } }; volatile int sum = 0; for (int r = 0; r < 2; ++r) for (auto& b : s.band) if (b.inst >= 0) for (auto* n : N[b.inst]) for (auto& x : (p.get (n).empty() ? p2 : p).get (n)) { const int e = r ? x.n * x.ch : juce::jmin (x.n * x.ch, 24000); for (int i = r ? 24000 : 0; i < e; i += 2048) { if (threadShouldExit()) return; sum = sum + x.d[i]; } } } }; if (warmT) warmT->stopThread (20000); warmT = std::make_unique<W> (pack, pack2, S); warmT->startThread (juce::Thread::Priority::low);
}
void BandProcessor::prepareToPlay (double r, int n) { sr = r; mxBlk = n; eng.prepare (r, juce::jmin (4096, juce::jmax (64, n))); eng.setSettings (S); schmutz = true; }
void BandProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& mm)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); b.clear(); double ppq = 0, bpm = hostBpm; bool sp = false; if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) { sp = p->getIsPlaying(); if (auto x = p->getBpm()) bpm = *x; if (auto x = p->getPpqPosition()) ppq = *x; hostZeit = p->getTimeInSeconds().orFallback (0); } hostBpm = bpm; hostSpielt = sp; if (sp) hostPpq = ppq;
    for (const auto m : mm) { const auto q = m.getMessage(); if (q.isNoteOnOrOff()) { an[(size_t) q.getNoteNumber()] = q.isNoteOn(); seitWechsel = 0; } else if (q.isAllNotesOff() || q.isAllSoundOff()) an.fill (false); }
    if (seitWechsel >= 0 && sp) { seitWechsel += n; if (seitWechsel > sr * .045) { uint16_t pc = 0; int bs = -1; for (int i = 0; i < 128; ++i) if (an[(size_t) i]) { pc |= (uint16_t) (1 << (i % 12)); if (bs < 0) bs = i; } if (bs >= 0) { int a, c, d, e; mf.prepareToWrite (1, a, c, d, e); if (c) { mbuf[(size_t) a] = { ppq - seitWechsel / sr * bpm / 60., pc, (int8_t) bs }; mf.finishedWrite (1); } } seitWechsel = -1; } }
    if (! bereit || n == 0) return; const bool v = vor && ! sp; double p = sp ? ppq - versatz : vorPpq.load(); auto* L = b.getWritePointer (0); auto* R = b.getNumChannels() > 1 ? b.getWritePointer (1) : L; const double d = bpm / 60. / sr;
    for (int i = 0; i < n;) { int m = juce::jmin (n - i, 1024, juce::jmin (4096, juce::jmax (64, mxBlk))); if (v) { const double lb = loopB > loopA ? loopB.load() : ende.load(), la = loopB > loopA ? loopA.load() : 0.; if (p >= lb - 1e-9 || p < la - 1e-6) p = la; m = juce::jmax (1, juce::jmin (m, (int) std::ceil ((lb - p) / d))); } eng.process (L + i, R + i, m, p, bpm, sp || v); if (sp || v) p += m * d; i += m; } if (v) vorPpq = p; pos = p;
}
// ------------------------------------------------------------------ Oberflaeche -> Engine
void BandProcessor::vonUI (const String& t, const var& d)
{
    if (t == "hallo") { if (anUI) { anUI ("start", startDaten()); anUI ("akk", akkordDaten()); } }
    else if (t == "konfig") { if (! (bool) d["probe"]) konfig = d; lesen (d); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); } else if (t == "merk") merk = d;
    else if (t == "vor") spiel ((bool) d ? 1 : 0);
    else if (t == "leer") { if (vor) spiel (0); else if (reaper.da()) reaper.startStopp(); else spiel (1); } // Leertaste: Reaper, sonst eigenes Vorhoeren
    else if (t == "loop") { loopA = (double) d[0] * 4; loopB = (double) d[1] * 4; if (vor && loopB > loopA && (vorPpq < loopA || vorPpq >= loopB)) vorPpq = loopA.load(); }
    else if (t == "sprung") { vorPpq = juce::jmax (0., (double) d * 4); if (reaper.da()) reaper.setzeCursor ((double) d * 4 + versatz); if (! hostSpielt) pos = vorPpq.load(); }
    else if (t == "druck") drucken ((double) d[0], (double) d[1]); else if (t == "midiLeer") { midiZellen.clear(); schmutz = true; }
}
void BandProcessor::spiel (int an) { if (an && hostSpielt && reaper.da()) reaper.stopp(); vor = an != 0; if (vor && loopB <= loopA && vorPpq >= ende - .01) vorPpq = 0; if (vor && loopB > loopA && (vorPpq < loopA || vorPpq >= loopB)) vorPpq = loopA.load(); }
void BandProcessor::lesen (const var& k)
{
    using J = juce::Identifier; ba::Settings N; auto f = [&] (const var& o, const char* n, double a) { const auto v = o[J (n)]; return v.isVoid() ? a : (double) v; }; auto z = [&] (const var& o, const char* n, double a) { return (float) f (o, n, a); }; auto feld = [&] (const var& o, const char* n, float* q, int m) { if (auto* l = o[J (n)].getArray()) for (int i = 0; i < juce::jmin (m, l->size()); ++i) q[i] = (float) (double) (*l)[i]; };
    if (auto* b = k["tracks"].getArray()) for (auto& m : *b)
    {
        ba::Slot s; s.inst = ba::instOf (m["id"].toString().toStdString()); if (s.inst < 0) continue; s.vol = z (m, "vol", .78); s.pan = juce::jlimit (-1.f, 1.f, z (m, "pan", 0)); s.mute = m["mute"]; s.solo = m["solo"]; s.ueb = (int) f (m, "ueb", 2); s.virt = z (m, "virt", .5); s.human = z (m, "human", .7) * 1.15f; N.human[s.inst] = s.human; if (auto* o = m["kurve"].getArray()) for (auto& x : *o) s.kurve.push_back (juce::jlimit (0.f, 1.f, (float) (double) x));
        if (auto* o = m["clips"].getArray()) for (auto& c : *o) { ba::Clip q; q.a = c[0]; q.b = c[1]; q.lv = juce::jlimit (0.f, 1.f, (float) (double) c[2]); q.pat = juce::jlimit (0, juce::jmax (0, ba::patCount (s.inst) - 1), (int) c[3]); q.seed = (int) c[4]; q.tempo = juce::jlimit (-1, 1, (int) c[5]); q.up = juce::jlimit (-12, 12, (int) c[6]); if (q.b > q.a && q.a >= 0) s.clips.push_back (q); } N.band.push_back (std::move (s));
    }
    if (auto* p = k["parts"].getArray()) for (auto& x : *p) { ba::Part q; q.a = x[0]; q.b = x[1]; q.art = juce::jlimit (0, 8, (int) x[2]); if (q.b > q.a) N.parts.push_back (q); }
    N.kino = z (k, "kino", .4); N.master = z (k, "master", .82); N.mic = z (k, "mic", .35); N.deharsh = z (k, "deharsh", .6); N.bassArt = (int) f (k, "bassArt", 0); N.bassAmp = (int) f (k, "bassAmp", 0); N.kit = (int) f (k, "kit", 0); N.ekit = (int) f (k, "ekit", 0); N.dbl = (int) f (k, "dbl", 1); N.gtrDbl = (int) f (k, "gtrDbl", 1); N.cab = (int) f (k, "cab", 2); N.metal = juce::jlimit (0.f, 1.f, z (k, "metal", .5)); feld (k, "dPeg", N.dPeg, 8); feld (k, "dAtt", N.dAtt, 8); feld (k, "dSus", N.dSus, 8); feld (k, "dTon", N.dTon, 8); feld (k, "sPeg", N.sPeg, 5); feld (k, "sPan", N.sPan, 5);
    float su[5] { 0, 0, 0, .35f, 0 }; feld (k, "sum", su, 5); N.sumTief = su[0]; N.sumMitte = su[1]; N.sumAir = su[2]; N.sumGlue = su[3]; N.sumDruck = su[4];
    for (int i = 0; i < ba::iCount; ++i) { const auto o = k["snd"][J (ba::instId (i))]; if (! o.isObject()) continue; N.drive[i] = z (o, "drive", .5); N.tief[i] = z (o, "tief", .5); N.hell[i] = z (o, "hell", .5); N.attack[i] = (z (o, "attack", .5) - .5f) * 2; N.komp[i] = z (o, "komp", .3); N.hall[i] = z (o, "hall", .3); N.delay[i] = z (o, "delay", 0) * .7f; N.druck[i] = z (o, "druck", 0); N.klang[i] = (int) f (o, "klang", 0); feld (o, "syn", N.syn[i], 6); N.eqAn[i] = (bool) o["eqAn"]; if (auto* e = o["eq"].getArray()) for (int j = 0; j < juce::jmin (4, e->size()); ++j) N.eq[i][(size_t) j] = { (float) (double) (*e)[j][0], (float) (double) (*e)[j][1], (float) (double) (*e)[j][2] }; }
    src = (int) f (k, "src", 0); start = juce::jmax (1, (int) f (k, "start", 1)); wurf = (uint64_t) juce::jmax (1, (int) f (k, "wurf", 1)); takte = juce::jlimit (1, 900, (int) f (k, "takte", 32)); schleife = k["schleife"].isVoid() || (bool) k["schleife"];
    eigene.clear(); if (auto* c = k["cells"].getArray()) for (auto& x : *c) { ba::Chord q; q.leer = true; q.name = "-"; const auto t = x.toString(); if (t.isNotEmpty() && t != "-") ba::parseChord (t.toStdString(), q); eigene.push_back (q); } demo.clear(); if (auto* c = k["demo"].getArray()) for (auto& x : *c) { ba::Chord q; if (ba::parseChord (x.toString().toStdString(), q)) demo.push_back (q); } korr.clear(); if (auto* c = k["korr"].getDynamicObject()) for (auto& p : c->getProperties()) korr[p.name.toString().substring (1).getIntValue()] = p.value.toString();
    bool neuInst = N.band.size() != S.band.size(); for (size_t i = 0; ! neuInst && i < N.band.size(); ++i) neuInst = N.band[i].inst != S.band[i].inst; N.bpm = S.bpm; S = std::move (N); eng.setSettings (S); schmutz = true; if (neuInst && pack.ok()) warm();
}
std::vector<ba::Chord> BandProcessor::zellen()
{
    std::vector<ba::Chord> Z; auto lies = [] (const String& s, ba::Chord& c) { return ba::parseChord (s.toStdString(), c); }; ba::Chord leer; leer.leer = true; leer.name = "-";
    if (src == 0) { if (eigene.empty()) return Z; for (int i = 0; i < takte * 2; ++i) Z.push_back ((size_t) i < eigene.size() ? eigene[(size_t) i] : schleife ? eigene[(size_t) i % eigene.size()] : leer); }
    else if (src == 1) { if (tl.segs.empty()) return Z; const double b = hostBpm / 60.; const double e = juce::jmin (4800., (tl.segs.back().end) * b + tlPpq0); for (int i = 0; i * 2 < e - .5; ++i) { ba::Chord c = leer; const double t = (i * 2 + 1. - tlPpq0) / b; const int k = tl.at (t); if (k >= 0) lies (kmchord::chordName (k), c); Z.push_back (c); } }
    else { if (midiZellen.empty()) return Z; const int e = midiZellen.rbegin()->first + 2; ba::Chord l = leer; for (int i = 0; i < juce::jmin (2400, e + (e & 1)); ++i) { auto it = midiZellen.find (i); if (it != midiZellen.end()) lies (it->second, l); Z.push_back (l); } } if (src > 0) for (auto& q : korr) if (q.first >= 0 && q.first < (int) Z.size()) { if (q.second.isEmpty() || q.second == "-") Z[(size_t) q.first] = leer; else lies (q.second, Z[(size_t) q.first]); } if (Z.size() % 2) Z.push_back (Z.back()); return Z;
}
void BandProcessor::planen() { schmutz = false; C = zellen(); istDemo = false; { bool leer = true; for (auto& c : C) leer &= c.leer; if (leer && ! demo.empty()) { istDemo = true; C.clear(); for (int i = 0; i < takte * 2; ++i) C.push_back (demo[(size_t) i % demo.size()]); } } versatz = src == 0 ? (start - 1) * 4. : 0.; S.bpm = planBpm = (float) hostBpm.load(); ende = C.empty() ? takte * 4. : juce::jmin (takte * 4., (double) C.size() * 2); if (C.empty()) eng.setPlan (std::make_shared<ba::Plan>()); else eng.setPlan (planer.build (S, C, wurf)); if (anUI) anUI ("akk", akkordDaten()); }
void BandProcessor::timerCallback()
{
    ++tick; if (reaper.da() && ! hostSpielt && ! vor) { const double c = reaper.cursorPpq(); if (std::abs (c - rCur) > 1e-4) { rCur = c; vorPpq = juce::jmax (0., c - versatz); } } if (tick % 12 == 0 && src == 1) sucheAkkorde(); if (mf.getNumReady()) sichereMidi(); if (std::abs (planBpm - (float) hostBpm.load()) > .3f && tick % 6 == 0) schmutz = true; if (schmutz && tick % 2 == 0) planen(); if (anUI) anUI ("live", liveDaten());
}
void BandProcessor::sucheAkkorde()
{
    const auto z = kmchord::linkFile().getLastModificationTime(); if (z == tlZeit) return; kmchord::Timeline t; if (! kmchord::read (t)) return; tlZeit = z; tlPpq0 = hostSpielt ? hostPpq - hostZeit * hostBpm / 60. : tlPpq0; if (std::abs (tlPpq0) < .05) tlPpq0 = 0; info = t.state == 0 ? String() : t.state == 1 ? String (L"Der Chord Detector h\u00f6rt gerade zu: ") + String (juce::roundToInt (t.progress * 100)) + " %" : String (L"Akkorde vom Chord Detector: ") + String ((int) t.segs.size()) + " Abschnitte" + (t.trackName.isNotEmpty() ? ", Spur " + t.trackName : String()); const bool neu = t.contentHash() != tl.contentHash(); tl = t; if (neu) schmutz = true; else if (anUI) anUI ("akk", akkordDaten());
}
void BandProcessor::sichereMidi()
{
    int a, b, c, d; const int n = mf.getNumReady(); mf.prepareToRead (n, a, b, c, d); bool neu = false; auto eins = [&] (const MidiWechsel& w) { if (w.ppq < -.2 || juce::BigInteger ((int) w.pcs).countNumberOfSetBits() < 2) return; const int z = juce::jmax (0, (int) std::floor ((w.ppq + .35) / 2.)); const String k = chordAusMidi (w.pcs, w.bass); if (midiZellen[z] != k) { midiZellen[z] = k; neu = true; } }; for (int i = 0; i < b; ++i) eins (mbuf[(size_t) (a + i)]); for (int i = 0; i < d; ++i) eins (mbuf[(size_t) (c + i)]); mf.finishedRead (b + d); if (neu && src == 2) schmutz = true;
}
var BandProcessor::startDaten() { juce::Array<var> P, K; for (auto& p : ba::patterns()) P.add (juce::Array<var> { ba::instId (p.inst), String::fromUTF8 (p.cat), String::fromUTF8 (p.name) }); for (int i = ba::iPad; i <= ba::iOrg; ++i) for (auto& k : ba::klaenge (i)) K.add (juce::Array<var> { ba::instId (i), String::fromUTF8 (k.kat), String::fromUTF8 (k.name) }); return obj ({ { "pat", P }, { "klang", K }, { "merk", merk }, { "pack", paketText() }, { "keinPack", ! pack.ok() }, { "pack2", pack2.ok() }, { "reaper", reaper.da() }, { "test", std::getenv ("BA_PROTOKOLL") != nullptr } }); }
var BandProcessor::liveDaten() { auto r = [] (float x) { return juce::roundToInt (x * 1000) / 1000.0; }; juce::Array<var> m, g, t; for (int i = 0; i < ba::iCount * 2; ++i) m.add (r (eng.meter[i].load())); for (int i = 0; i <= ba::iCount; ++i) g.add (r (eng.gr[i].load())); for (auto& x : eng.trom) t.add (r (x.exchange (0))); const bool h = hostSpielt; return obj ({ { "takt", (h || vor ? pos.load() : vorPpq.load()) / 4. }, { "bpm", hostBpm.load() }, { "host", h }, { "vor", vor.load() && ! h }, { "m", m }, { "g", g }, { "t", t }, { "s", juce::Array<var> { r (eng.meter[ba::iCount * 2].load()), r (eng.meter[ba::iCount * 2 + 1].load()) } } }); }
var BandProcessor::akkordDaten() { juce::Array<var> a; for (auto& c : C) a.add (c.leer ? String ("-") : String (c.name)); String inf = src == 1 ? info : src == 2 && ! midiZellen.empty() ? String (L"Gelernt: ") + String ((int) midiZellen.size()) + " Akkordwechsel aus der MIDI-Spur" : String(); return obj ({ { "z", a }, { "src", src }, { "demo", istDemo }, { "info", inf }, { "ton", tonart (C) } }); }
// ------------------------------------------------------------------ Drucken: jede Spur einzeln als WAV
void BandProcessor::drucken (double a, double b)
{
    if (! pack.ok() || (druckT && druckT->isThreadRunning())) return; auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("KieseMusic").getChildFile ("Band Architect").getChildFile ("Drucke").getChildFile (juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S")); auto plan = std::shared_ptr<ba::Plan> (planer.build (S, C, wurf)); if (C.empty()) return; b = juce::jmin (b, plan->laenge / 4.);
    struct D : juce::Thread { BandProcessor& p; ba::Settings s; std::shared_ptr<ba::Plan> pl; double a, b, r, bpm; juce::File dir; D (BandProcessor& q, ba::Settings z, std::shared_ptr<ba::Plan> k, double x, double y, juce::File f) : Thread ("BA Druck"), p (q), s (z), pl (k), a (x), b (y), r (q.sr), bpm (q.hostBpm), dir (f) {}
        void run() override
        {
            auto e = std::make_unique<ba::Engine>(); e->pk = &p.pack; e->pk2 = &p.pack2; e->prepare (r, 512); for (auto& x : s.band) { x.mute = false; x.solo = false; } e->setSettings (s); e->setPlan (pl); if (! dir.createDirectory()) { melde ("Ordner konnte nicht angelegt werden"); return; } static const char* N[ba::iCount] = { "E-Gitarre", "Piano", "Akustikgitarre", "Bass", "Drums", "Streicher", "Violine", "Viola", "Cello", "Kontrabass", "Pad", "Lead", "Pluck", "Arpeggio", "Synth-Bass", "Orgel" }; juce::WavAudioFormat wf; std::vector<std::unique_ptr<juce::AudioFormatWriter>> W; std::vector<int> I; juce::Array<juce::File> F; for (auto& x : s.band) { auto f = dir.getChildFile (String (N[x.inst]) + ".wav"); auto* o = new juce::FileOutputStream (f); if (auto* w = wf.createWriterFor (o, r, 2, 32, {}, 0)) { W.emplace_back (w); I.push_back (x.inst); F.add (f); } else delete o; }
            std::vector<std::vector<float>> t (ba::iCount * 2, std::vector<float> (512)); float* pt[ba::iCount * 2]; for (int i = 0; i < ba::iCount * 2; ++i) pt[i] = t[(size_t) i].data(); std::vector<float> l (512), q (512); double ppq = a * 4; const double z = b * 4, d = bpm / 60. / r; const juce::int64 tot = (juce::int64) ((z - ppq) / d + 3.0 * r); juce::int64 k = 0; int lp = -1; while (k < tot && ! threadShouldExit()) { const int n = 512; e->process (l.data(), q.data(), n, ppq, bpm, ppq < z, pt); if (ppq < z) ppq += n * d; for (size_t i = 0; i < W.size(); ++i) { const float* c[2] = { pt[I[i] * 2], pt[I[i] * 2 + 1] }; W[i]->writeFromFloatArrays (c, 2, n); } k += n; const int pc = (int) (100 * k / tot); if (pc != lp) { lp = pc; melde ("Drucke " + String (pc) + " %"); } } W.clear(); melde (String (F.size()) + " Spuren fertig, unten in Reaper ziehen"); juce::WeakReference<juce::AudioProcessor> w; juce::MessageManager::callAsync ([pp = &p, F, lebt = lebend] { if (*lebt) { pp->letzterDruck = F; if (pp->gedruckt) pp->gedruckt (F); } });
        }
        std::shared_ptr<bool> lebend = std::make_shared<bool> (true); ~D() override { *lebend = false; } void melde (const String& m) { juce::MessageManager::callAsync ([pp = &p, m, l = lebend] { if (*l && pp->anUI) pp->anUI ("druck", m); }); } }; druckT = std::make_unique<D> (*this, S, plan, a, b, dir); druckT->startThread();
}
void BandProcessor::getStateInformation (juce::MemoryBlock& mb) { auto o = obj ({ { "v", 2 }, { "merk", merk }, { "konfig", konfig }, { "paket", paketDatei.getFullPathName() } }); auto* m = new juce::DynamicObject(); for (auto& z : midiZellen) m->setProperty (juce::Identifier ("z" + String (z.first)), z.second); o.getDynamicObject()->setProperty ("midi", var (m)); const auto s = juce::JSON::toString (o, true); mb.replaceAll (s.toRawUTF8(), s.getNumBytesAsUTF8()); }
void BandProcessor::setStateInformation (const void* d, int n) { const auto o = juce::JSON::parse (String::fromUTF8 ((const char*) d, n)); if (! o.isObject()) return; merk = (int) o["v"] >= 2 ? o["merk"] : var(); konfig = (int) o["v"] >= 2 ? o["konfig"] : var(); midiZellen.clear(); if (auto* m = o["midi"].getDynamicObject()) for (auto& p : m->getProperties()) midiZellen[p.name.toString().substring (1).getIntValue()] = p.value.toString(); if (! pack.ok()) { juce::File f (o["paket"].toString()); if (f.existsAsFile()) ladePaket (f); } if (konfig.isObject()) lesen (konfig); if (anUI) anUI ("start", startDaten()); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BandProcessor(); }
