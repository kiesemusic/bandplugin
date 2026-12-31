#include "Processor.h"
#if JUCE_WINDOWS
 #include <windows.h>
 #include <shlobj.h>
 #include <shlwapi.h>
 #pragma comment (lib, "shlwapi.lib")
 #pragma comment (lib, "shell32.lib")
 #pragma comment (lib, "ole32.lib")
#else
extern "C" const unsigned char ba_ui_zip[]; extern "C" const unsigned char ba_ui_zip_ende[];
#endif
/** Oberflaeche liegt als Ressource in der Plugin-Datei */
static std::pair<const void*, size_t> uiZip()
{
   #if JUCE_WINDOWS
    auto h = (HMODULE) juce::Process::getCurrentModuleInstanceHandle(); if (auto r = FindResourceW (h, L"BAUIZIP", (LPCWSTR) RT_RCDATA)) if (auto g = LoadResource (h, r)) return { LockResource (g), (size_t) SizeofResource (h, r) }; return { "", 0 };
   #else
    return { ba_ui_zip, (size_t) (ba_ui_zip_ende - ba_ui_zip) };
   #endif
}
using juce::String; using juce::var;
/** Datei aus dem Fenster ziehen. Die Oberflaeche laeuft in einem fremden Prozess, deshalb startet Windows das Ziehen hier selbst, ausserhalb der Nachricht aus der Seite */
static void zieheDatei (const juce::File& f, juce::Component* c)
{
   #if JUCE_WINDOWS
    auto* peer = c->getPeer(); auto h = peer ? (HWND) peer->getNativeHandle() : nullptr; LPITEMIDLIST id = nullptr; IDataObject* d = nullptr;
    if (SUCCEEDED (SHParseDisplayName (f.getFullPathName().toWideCharPointer(), nullptr, &id, 0, nullptr)) && id) { IShellFolder* o = nullptr; LPCITEMIDLIST kind = nullptr; if (SUCCEEDED (SHBindToParent (id, IID_PPV_ARGS (&o), &kind))) { o->GetUIObjectOf (h, 1, &kind, IID_IDataObject, nullptr, (void**) &d); o->Release(); } if (d) { DWORD e = DROPEFFECT_NONE; SHDoDragDrop (h, d, nullptr, DROPEFFECT_COPY, &e); d->Release(); } CoTaskMemFree (id); }
   #else
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, c);
   #endif
}
/** MIDI aus der Seite kommt als Base64 */
static juce::File midiDatei (const var& d)
{
    auto o = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Session Director"); o.createDirectory(); juce::MemoryOutputStream m; if (! juce::Base64::convertFromBase64 (m, d["b64"].toString()) || m.getDataSize() < 22) return {}; auto f = o.getChildFile (juce::File::createLegalFileName (d["name"].toString()).trim() + ".mid"); return f.replaceWithData (m.getData(), m.getDataSize()) ? f : juce::File();
}
/** Leiste mit den gedruckten Spuren: anfassen und direkt in Reaper ziehen */
struct Leiste : juce::Component
{
    juce::Array<juce::File> f; std::function<void()> zu; int hv = -1; Leiste() { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    juce::Rectangle<int> feld (int i) const { const int n = f.size() + 1, w = juce::jmin (190, (getWidth() - 60) / juce::jmax (1, n)); return { 10 + i * w, 6, w - 6, getHeight() - 12 }; }
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff15100f)); g.setColour (juce::Colour (0xff8b909a)); g.fillRect (0, 0, getWidth(), 1); for (int i = 0; i <= f.size(); ++i) { auto r = feld (i).toFloat(); g.setGradientFill ({ juce::Colour (i ? 0xff3a2a22 : 0xffff9a45), r.getX(), r.getY(), juce::Colour (i ? 0xff231a18 : 0xffe8602c), r.getX(), r.getBottom(), false }); g.fillRoundedRectangle (r, 9.f); g.setColour (i ? juce::Colour (0xfff3e6da) : juce::Colour (0xff1c0d03)); g.setFont (juce::FontOptions (14.f, juce::Font::bold)); g.drawFittedText (i ? f[i - 1].getFileNameWithoutExtension() : String ("Alle Spuren ziehen"), r.toNearestInt().reduced (6, 0), juce::Justification::centred, 1); } g.setColour (juce::Colour (0xff6d727c)); g.setFont (juce::FontOptions (20.f)); g.drawText (String (juce::CharPointer_UTF8 ("\xc3\x97")), getWidth() - 40, 0, 34, getHeight(), juce::Justification::centred); }
    void mouseDown (const juce::MouseEvent& e) override { if (e.x > getWidth() - 44 && zu) zu(); }
    void mouseDrag (const juce::MouseEvent& e) override { if (e.getDistanceFromDragStart() < 6) return; for (int i = 0; i <= f.size(); ++i) if (feld (i).contains (e.getMouseDownPosition())) { juce::StringArray s; if (i) s.add (f[i - 1].getFullPathName()); else for (auto& x : f) s.add (x.getFullPathName()); juce::DragAndDropContainer::performExternalDragDropOfFiles (s, false, this); return; } }
};
/** Vollbild: ein eigenes Fenster ohne Rahmen ueber dem ganzen Bildschirm, in das die Oberflaeche umzieht. Schliessen (Alt+F4), Esc und F11 fuehren zurueck */
struct Vollbild : juce::Component
{
    std::function<void()> zu, lege; void resized() override { if (lege) lege(); } void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff111318)); } void userTriedToCloseWindow() override { if (zu) zu(); }
    bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey || k == juce::KeyPress::F11Key) { if (zu) zu(); return true; } return false; }
};
class BandEditor : public juce::AudioProcessorEditor
{
public:
    static void protokoll (const String& s) { static const char* f = std::getenv ("BA_PROTOKOLL"); if (f) juce::File (String::fromUTF8 (f)).appendText (s + "\n"); }
    BandEditor (BandProcessor& q) : AudioProcessorEditor (&q), p (q), zip (new juce::MemoryInputStream (uiZip().first, uiZip().second, false), true)
    {
        juce::WebBrowserComponent::Options o; p.notiere ("Fenster wird aufgebaut");
       #if JUCE_WINDOWS
        o = o.withBackend (juce::WebBrowserComponent::Options::Backend::webview2).withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2().withBackgroundColour (juce::Colour (0xff111318)).withStatusBarDisabled().withBuiltInErrorPageDisabled().withUserDataFolder (juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("KieseMusic").getChildFile ("SessionDirectorWeb")));
       #endif
        o = o.withKeepPageLoadedWhenBrowserIsHidden().withNativeIntegrationEnabled().withResourceProvider ([this] (const String& u) { return hole (u); }).withEventListener ("ui", [this] (var m) { const String t = m["t"].toString(); const var dl = juce::JSON::parse (m["d"].toString()); const var d = dl.isArray() && dl.size() > 0 ? dl[0] : var(); if (t != "merk" && t != "konfig") protokoll ("Seite: " + t + " " + d.toString().substring (0, 300)); if (t == "hallo" && ! seiteDa) { seiteDa = true; resized(); tastatur(); } if (t == "fehler") DBG (d.toString()); else if (t == "pack") waehlen(); else if (t == "import") importieren(); else if (t == "syncWahl") syncWahl(); else if (t == "fokus") tastatur(); else if (t == "vollbild") { const bool an = (bool) d; juce::Component::SafePointer<BandEditor> sp (this); juce::MessageManager::callAsync ([sp, an] { if (sp != nullptr) sp->vollbild (an); }); } else if (t == "midizug" || t == "midiein") midi (d, t == "midizug"); else p.vonUI (t, d); });
        geht = juce::WebBrowserComponent::areOptionsSupported (o); if (geht) { web = std::make_unique<juce::WebBrowserComponent> (o); addAndMakeVisible (*web); web->goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); }
        // grosse Nachrichten holt sich die Seite selbst: der direkte Weg kopiert den Text je Sonderzeichen einmal ganz und brauchte bei allen Sessions 8 Sekunden
        p.anUI = [this] (const String& t, const var& d) { if (! web || ! seiteDa) return; auto* x = new juce::DynamicObject(); x->setProperty ("t", t); x->setProperty ("d", d); const var xv (x); { const juce::ScopedLock sl (zl); const String j = juce::JSON::toString (xv, true); if (t == "live") live = j; else if (t == "mund") mundJ = j; else { post.push_back ({ ++folge, j }); if (post.size() > 200) post.erase (post.begin()); } } if (abholen) return; if (t == "live" || t == "mund") web->emitEventIfBrowserIsVisible ("ba", xv); else web->emitEventIfBrowserIsVisible ("ba", hinweisPost); }; p.gedruckt = [this] (const juce::Array<juce::File>& f) { zeige (f); }; addChildComponent (leiste); leiste.zu = [this] { leiste.f.clear(); leiste.setVisible (false); lege(); }; setResizable (true, true); setResizeLimits (800, 500, 2880, 1846); setSize (1280, 800); p.notiere ("Fenster steht, wartet auf die Oberflaeche");
    }
    ~BandEditor() override { p.anUI = nullptr; p.fensterZu(); p.gedruckt = nullptr; if (voll) voll->lege = nullptr; web.reset(); voll.reset(); }
    /** MIDI des Patterns nach draussen: ziehen oder in Reaper auf eine neue Spur legen */
    void midi (const var& d, bool ziehen)
    {
        const auto f = midiDatei (d); if (f == juce::File()) return; auto sag = [this] (const char* s) { if (p.anUI) p.anUI ("hinweis", String (juce::CharPointer_UTF8 (s))); };
        if (! ziehen) { sag (p.einlegen (f) ? "Liegt auf einer neuen Spur am Cursor." : "Das geht nur in Reaper. Zieh das Riff stattdessen auf eine Spur."); return; }
        juce::Component::SafePointer<BandEditor> sp (this); juce::MessageManager::callAsync ([sp, f] { if (sp == nullptr) return; protokoll ("Ziehen beginnt"); zieheDatei (f, sp.getComponent()); protokoll ("Ziehen fertig"); });
    }
    /** Tastatur zur Seite: sonst landen getippte Buchstaben in Reaper. Erst nach der laufenden Meldung, weil WebView2 dabei keinen Fokuswechsel annimmt */
    void tastatur() { juce::Component::SafePointer<BandEditor> sp (this); juce::MessageManager::callAsync ([sp] { if (sp != nullptr && sp->web && sp->web->isShowing()) { sp->web->grabKeyboardFocus(); protokoll ("Tastatur zur Seite"); } }); }
    void vollbild (bool an)
    {
        if (! web || an == (voll != nullptr)) return;
        if (an)
        {
            const auto* s = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds()); if (! s) return; auto n = std::make_unique<Vollbild>(); n->setName ("Session Director"); n->setOpaque (true); n->setWantsKeyboardFocus (true); n->setBounds (s->totalArea); n->addToDesktop (juce::ComponentPeer::windowAppearsOnTaskbar);
           #if JUCE_WINDOWS
            /* gehoert zum Fenster von Reaper: liegt immer darueber und verschwindet mit ihm */ if (auto* a = getPeer()) if (auto* b = n->getPeer()) SetWindowLongPtrW ((HWND) b->getNativeHandle(), GWLP_HWNDPARENT, (LONG_PTR) GetAncestor ((HWND) a->getNativeHandle(), GA_ROOT));
           #endif
            voll = std::move (n); voll->setVisible (true); /* erst sichtbar, dann umziehen: eine unsichtbare Browserflaeche haelt die Seite an */ voll->addAndMakeVisible (*web); voll->addChildComponent (leiste); voll->zu = [this] { juce::Component::SafePointer<BandEditor> sp (this); juce::MessageManager::callAsync ([sp] { if (sp != nullptr) sp->vollbild (false); }); }; voll->lege = [this] { lege(); }; voll->setBounds (s->totalArea); voll->toFront (true);
        }
        else { voll->lege = nullptr; addAndMakeVisible (*web); addChildComponent (leiste); voll.reset(); if (auto* t = getTopLevelComponent()) t->toFront (true); }
        leiste.setVisible (! leiste.f.isEmpty()); lege(); repaint(); web->grabKeyboardFocus(); protokoll (String ("Vollbild ") + (voll ? "an " : "aus ") + web->getBounds().toString()); if (p.anUI) p.anUI ("voll", voll != nullptr);
    }
    void mouseDown (const juce::MouseEvent&) override { if (voll) vollbild (false); }
    void zeige (const juce::Array<juce::File>& f) { leiste.f = f; leiste.setVisible (! f.isEmpty()); lege(); leiste.repaint(); }
    void resized() override { lege(); }
    void lege() { auto r = voll ? voll->getLocalBounds() : getLocalBounds(); if (leiste.isVisible()) leiste.setBounds (r.removeFromBottom (46)); if (web) web->setBounds (seiteDa ? r : r.removeFromTop (4).removeFromLeft (4)); }
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff111318)); if (voll) { g.setColour (juce::Colour (0xffc9c2ba)); g.setFont (juce::FontOptions (18.f, juce::Font::bold)); g.drawText (String (juce::CharPointer_UTF8 ("L\xc3\xa4uft im Vollbild. Klick holt es hierher zur\xc3\xbc" "ck.")), getLocalBounds(), juce::Justification::centred); return; } if (geht && ! seiteDa) { g.setColour (juce::Colour (0xff8b909a)); g.setFont (juce::FontOptions (20.f, juce::Font::bold)); g.drawText ("Session Director", getLocalBounds().withTrimmedBottom (40), juce::Justification::centred); g.setColour (juce::Colour (0xff6d727c)); g.setFont (juce::FontOptions (15.f)); g.drawText (String (juce::CharPointer_UTF8 ("Die Oberfl\xc3\xa4" "che startet \xe2\x80\xa6")), getLocalBounds().withTrimmedTop (40), juce::Justification::centred); } if (! geht) { g.setColour (juce::Colours::white); g.setFont (juce::FontOptions (17.f)); g.drawFittedText (String (juce::CharPointer_UTF8 ("Session Director braucht die Microsoft WebView2-Laufzeit f\xc3\xbcr die Oberfl\xc3\xa4" "che. Sie ist in Windows 11 enthalten, f\xc3\xbcr Windows 10 gibt es sie kostenlos bei Microsoft (\"WebView2 Evergreen\"). Der Klang funktioniert auch ohne.")), getLocalBounds().reduced (80), juce::Justification::centred, 6); } }
private:
    std::optional<juce::WebBrowserComponent::Resource> hole (const String& u)
    {
        // zweiter Weg fuer Nachrichten an die Seite: sie holt sich alles seit Nummer n selbst ab
        if (u.contains ("/api/probe") && std::getenv ("BA_PROTOKOLL")) return juce::WebBrowserComponent::Resource { std::vector<std::byte> (20000000), "application/octet-stream" }; // nur im Bauablauf
        if (u.contains ("/api/kiese")) { auto d = p.avatarDaten(); if (! d) return std::nullopt; return juce::WebBrowserComponent::Resource { *d, "application/octet-stream" }; } // liegt schon im Speicher
        if (u.contains ("/api/neu/") || u.contains ("/api/post/")) { const bool dauernd = u.contains ("/api/neu/"); if (dauernd) abholen = true; const juce::int64 n = u.fromFirstOccurrenceOf (dauernd ? "/api/neu/" : "/api/post/", false, false).getLargeIntValue(); String r = "BAnimm(["; { const juce::ScopedLock sl (zl); for (auto& q : post) if (q.first > n) r << q.second << ","; r << "{\"t\":\"nr\",\"d\":" << String (folge) << "}"; if (dauernd && live.isNotEmpty()) r << "," << live; if (dauernd && mundJ.isNotEmpty()) r << "," << mundJ; } r << "]);"; std::vector<std::byte> v (r.getNumBytesAsUTF8()); std::memcpy (v.data(), r.toRawUTF8(), v.size()); return juce::WebBrowserComponent::Resource { std::move (v), "text/javascript; charset=utf-8" }; }
        const String n = u == "/" ? String ("index.html") : u.fromFirstOccurrenceOf ("/", false, false).upToFirstOccurrenceOf ("?", false, false); const juce::ScopedLock sl (zl); int i = zip.getIndexOfFileName (n); if (i < 0) i = zip.getIndexOfFileName ("./" + n); if (i < 0) return std::nullopt; std::unique_ptr<juce::InputStream> s (zip.createStreamForEntry (i)); if (! s) return std::nullopt; juce::MemoryBlock m; s->readIntoMemoryBlock (m); std::vector<std::byte> v (m.getSize()); std::memcpy (v.data(), m.getData(), m.getSize()); const String e = n.fromLastOccurrenceOf (".", false, false).toLowerCase(); return juce::WebBrowserComponent::Resource { std::move (v), e == "html" ? "text/html; charset=utf-8" : e == "js" ? "text/javascript; charset=utf-8" : e == "webp" ? "image/webp" : e == "woff2" ? "font/woff2" : e == "png" ? "image/png" : e == "jpg" ? "image/jpeg" : "application/octet-stream" };
    }
    /* Sprache wie in der Oberflaeche */ bool englisch() const { return p.englisch(); }
    void waehlen() { fc = std::make_unique<juce::FileChooser> (englisch() ? String ("Choose sample pack") : String (juce::CharPointer_UTF8 ("Sample-Paket w\xc3\xa4hlen")), juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads"), "*.bapack"); fc->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { const auto f = c.getResult(); if (f.existsAsFile()) p.ladePaket ({ f }, true); }); }
    void syncWahl() { auto v = BandProcessor::syncVorschlag().getParentDirectory().getParentDirectory(); if (! v.isDirectory()) v = juce::File::getSpecialLocation (juce::File::userHomeDirectory); fc = std::make_unique<juce::FileChooser> (englisch() ? String ("Choose a folder in your Dropbox") : String (juce::CharPointer_UTF8 ("Ordner in deiner Dropbox w\xc3\xa4hlen")), v); fc->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& c) { const auto f = c.getResult(); if (f != juce::File()) p.vonUI ("sync", f.getFullPathName()); }); }
    void importieren() { fc = std::make_unique<juce::FileChooser> (englisch() ? "Import sessions" : "Sessions importieren", juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads"), "*.session;*.bastory;*.json"); fc->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [this] (const juce::FileChooser& c) { if (! c.getResults().isEmpty()) p.storyImport (c.getResults()); }); }
    BandProcessor& p; juce::ZipFile zip; juce::CriticalSection zl; std::unique_ptr<juce::WebBrowserComponent> web; bool geht = false; std::atomic<bool> seiteDa { false }, abholen { false }; std::vector<std::pair<juce::int64, String>> post; juce::int64 folge = 0; const var hinweisPost = juce::JSON::parse ("{\"t\":\"post\"}"); String live, mundJ; Leiste leiste; std::unique_ptr<juce::FileChooser> fc; std::unique_ptr<Vollbild> voll;
};
juce::AudioProcessorEditor* BandProcessor::createEditor() { return new BandEditor (*this); }
