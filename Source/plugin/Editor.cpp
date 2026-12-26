#include "Processor.h"
#include "BinaryData.h"
using juce::String; using juce::var;
/** Leiste mit den gedruckten Spuren: anfassen und direkt in Reaper ziehen */
struct Leiste : juce::Component
{
    juce::Array<juce::File> f; std::function<void()> zu; int hv = -1; Leiste() { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    juce::Rectangle<int> feld (int i) const { const int n = f.size() + 1, w = juce::jmin (190, (getWidth() - 60) / juce::jmax (1, n)); return { 10 + i * w, 6, w - 6, getHeight() - 12 }; }
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff15100f)); g.setColour (juce::Colour (0xffffb15e)); g.fillRect (0, 0, getWidth(), 1); for (int i = 0; i <= f.size(); ++i) { auto r = feld (i).toFloat(); g.setGradientFill ({ juce::Colour (i ? 0xff3a2a22 : 0xffff9a45), r.getX(), r.getY(), juce::Colour (i ? 0xff231a18 : 0xffe8602c), r.getX(), r.getBottom(), false }); g.fillRoundedRectangle (r, 9.f); g.setColour (i ? juce::Colour (0xfff3e6da) : juce::Colour (0xff1c0d03)); g.setFont (juce::FontOptions (14.f, juce::Font::bold)); g.drawFittedText (i ? f[i - 1].getFileNameWithoutExtension() : String ("Alle Spuren ziehen"), r.toNearestInt().reduced (6, 0), juce::Justification::centred, 1); } g.setColour (juce::Colour (0xffc9bfb5)); g.setFont (juce::FontOptions (20.f)); g.drawText (String (juce::CharPointer_UTF8 ("\xc3\x97")), getWidth() - 40, 0, 34, getHeight(), juce::Justification::centred); }
    void mouseDown (const juce::MouseEvent& e) override { if (e.x > getWidth() - 44 && zu) zu(); }
    void mouseDrag (const juce::MouseEvent& e) override { if (e.getDistanceFromDragStart() < 6) return; for (int i = 0; i <= f.size(); ++i) if (feld (i).contains (e.getMouseDownPosition())) { juce::StringArray s; if (i) s.add (f[i - 1].getFullPathName()); else for (auto& x : f) s.add (x.getFullPathName()); juce::DragAndDropContainer::performExternalDragDropOfFiles (s, false, this); return; } }
};
class BandEditor : public juce::AudioProcessorEditor
{
public:
    BandEditor (BandProcessor& q) : AudioProcessorEditor (&q), p (q), zip (new juce::MemoryInputStream (BinaryData::ui_zip, BinaryData::ui_zipSize, false), true)
    {
        juce::WebBrowserComponent::Options o; o = o.withBackend (juce::WebBrowserComponent::Options::Backend::webview2).withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2().withBackgroundColour (juce::Colour (0xff03070a)).withStatusBarDisabled().withBuiltInErrorPageDisabled().withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("BandArchitectWeb"))).withNativeIntegrationEnabled().withResourceProvider ([this] (const String& u) { return hole (u); }).withEventListener ("ui", [this] (var m) { const String t = m["t"].toString(); const var d = juce::JSON::parse (m["d"].toString()); if (t == "pack") waehlen(); else p.vonUI (t, d); });
        geht = juce::WebBrowserComponent::areOptionsSupported (o); if (geht) { web = std::make_unique<juce::WebBrowserComponent> (o); addAndMakeVisible (*web); web->goToURL (juce::WebBrowserComponent::getResourceProviderRoot()); }
        p.anUI = [this] (const String& t, const var& d) { if (! web) return; auto* x = new juce::DynamicObject(); x->setProperty ("t", t); x->setProperty ("d", d); web->emitEventIfBrowserIsVisible ("ba", var (x)); }; p.gedruckt = [this] (const juce::Array<juce::File>& f) { zeige (f); }; addChildComponent (leiste); leiste.zu = [this] { leiste.setVisible (false); resized(); }; setResizable (true, true); setResizeLimits (800, 500, 2880, 1846); setSize (1280, 800);
    }
    ~BandEditor() override { p.anUI = nullptr; p.gedruckt = nullptr; web.reset(); }
    void zeige (const juce::Array<juce::File>& f) { leiste.f = f; leiste.setVisible (! f.isEmpty()); resized(); leiste.repaint(); }
    void resized() override { auto r = getLocalBounds(); if (leiste.isVisible()) leiste.setBounds (r.removeFromBottom (46)); if (web) web->setBounds (r); }
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff03070a)); if (! geht) { g.setColour (juce::Colours::white); g.setFont (juce::FontOptions (17.f)); g.drawFittedText (String (juce::CharPointer_UTF8 ("Band Architect braucht die Microsoft WebView2-Laufzeit f\xc3\xbcr die Oberfl\xc3\xa4" "che. Sie ist in Windows 11 enthalten, f\xc3\xbcr Windows 10 gibt es sie kostenlos bei Microsoft (\"WebView2 Evergreen\"). Der Klang funktioniert auch ohne.")), getLocalBounds().reduced (80), juce::Justification::centred, 6); } }
private:
    std::optional<juce::WebBrowserComponent::Resource> hole (const String& u)
    {
        const String n = u == "/" ? String ("index.html") : u.fromFirstOccurrenceOf ("/", false, false).upToFirstOccurrenceOf ("?", false, false); const juce::ScopedLock sl (zl); const int i = zip.getIndexOfFileName (n); if (i < 0) return std::nullopt; std::unique_ptr<juce::InputStream> s (zip.createStreamForEntry (i)); if (! s) return std::nullopt; juce::MemoryBlock m; s->readIntoMemoryBlock (m); std::vector<std::byte> v (m.getSize()); std::memcpy (v.data(), m.getData(), m.getSize()); const String e = n.fromLastOccurrenceOf (".", false, false).toLowerCase(); return juce::WebBrowserComponent::Resource { std::move (v), e == "html" ? "text/html" : e == "js" ? "text/javascript" : e == "webp" ? "image/webp" : e == "woff2" ? "font/woff2" : e == "png" ? "image/png" : "application/octet-stream" };
    }
    void waehlen() { fc = std::make_unique<juce::FileChooser> (String (juce::CharPointer_UTF8 ("Sample-Paket w\xc3\xa4hlen")), juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads"), "*.bapack"); fc->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { const auto f = c.getResult(); if (f.existsAsFile() && ! p.ladePaket (f) && p.anUI) p.anUI ("hinweis", String (juce::CharPointer_UTF8 ("Dieses Paket lie\xc3\x9f sich nicht \xc3\xb6" "ffnen. Ist der Download vollst\xc3\xa4ndig?"))); }); }
    BandProcessor& p; juce::ZipFile zip; juce::CriticalSection zl; std::unique_ptr<juce::WebBrowserComponent> web; bool geht = false; Leiste leiste; std::unique_ptr<juce::FileChooser> fc;
};
juce::AudioProcessorEditor* BandProcessor::createEditor() { return new BandEditor (*this); }
