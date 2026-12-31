#include <pluginterfaces/base/ftypes.h>
#include <pluginterfaces/base/funknown.h>
#include <pluginterfaces/vst/ivsthostapplication.h>
#include "Reaper.h"
namespace reaper
{
    using namespace Steinberg;
    class IReaperHostApplication : public FUnknown
    {
    public:
        virtual void* PLUGIN_API getReaperApi (FIDString) = 0; virtual void* PLUGIN_API getReaperParent (uint32) = 0; virtual void* PLUGIN_API reaperExtended (uint32, void*, void*, void*) = 0; static const FUID iid;
    };
    DECLARE_CLASS_IID (IReaperHostApplication, 0x79655E36, 0x77EE4267, 0xA573FEF7, 0x4912C27C)
    DEF_CLASS_IID (IReaperHostApplication)
}
void ReaperBruecke::setIHostApplication (Steinberg::FUnknown* h)
{
    if (h == nullptr) return; reaper::IReaperHostApplication* r = nullptr; if (h->queryInterface (reaper::IReaperHostApplication::iid, (void**) &r) != Steinberg::kResultOk || r == nullptr) return; auto hol = [&] (auto& f, const char* n) { f = reinterpret_cast<std::remove_reference_t<decltype (f)>> (r->getReaperApi (n)); };
    hol (cmd, "Main_OnCommand"); hol (stand, "GetPlayState"); hol (setCur, "SetEditCurPos2"); hol (zuZeit, "TimeMap2_QNToTime"); hol (zuQn, "TimeMap2_timeToQN"); hol (holCur, "GetCursorPosition"); hol (hoer, "GetPlayPosition"); hol (bereich, "GetSet_LoopTimeRange2"); hol (rep, "GetSetRepeat"); hol (marke, "EnumProjectMarkers"); hol (einf, "InsertMedia"); hol (selItem, "GetSelectedMediaItem"); hol (aktTake, "GetActiveTake"); hol (istMidi, "TakeIsMIDI"); hol (zahlEv, "MIDI_CountEvts"); hol (holNote, "MIDI_GetNote"); hol (ppqQn, "MIDI_GetProjQNFromPPQPos"); hol (itemWert, "GetMediaItemInfo_Value"); hol (takeName, "GetTakeName"); r->release();
}
void ReaperBruecke::schleife (double a, double b)
{
    if (! bereich || ! zuZeit) return; if (! gemerkt && halter && halter != this && halter->gemerkt) { for (int i = 0; i < 4; ++i) alt[i] = halter->alt[i]; altRep = halter->altRep; halter->gemerkt = false; gemerkt = true; /* eine andere Instanz hatte die Schleife: deren Bereich ist nicht die Auswahl des Nutzers */ } halter = this; if (! gemerkt) { bereich (nullptr, false, true, alt, alt + 1, false); bereich (nullptr, false, false, alt + 2, alt + 3, false); altRep = rep ? rep (-1) : 0; gemerkt = true; }
    double x = zuZeit (nullptr, a), y = zuZeit (nullptr, b); bereich (nullptr, true, true, &x, &y, false); x = zuZeit (nullptr, a); y = zuZeit (nullptr, b); bereich (nullptr, true, false, &x, &y, false); if (rep) rep (1);
}
// Repeat geht dabei immer aus: stuende es noch, liefe der Part ohne sichtbaren Grund weiter im Kreis
void ReaperBruecke::schleifeAus() { if (! gemerkt || ! bereich) return; gemerkt = false; bereich (nullptr, true, true, alt, alt + 1, false); bereich (nullptr, true, false, alt + 2, alt + 3, false); if (rep) rep (0); }
juce::var ReaperBruecke::gemerktVar() const { if (! gemerkt) return {}; return juce::Array<juce::var> { alt[0], alt[1], alt[2], alt[3] }; }
bool ReaperBruecke::raeumeAuf (double a, double b, const juce::var& v)
{
    if (gemerkt || (halter && halter->gemerkt) || ! bereich || ! rep || ! zuQn || rep (-1) != 1) return false; double x = 0, y = 0; bereich (nullptr, false, true, &x, &y, false); if (y <= x || std::abs (zuQn (nullptr, x) - a) > .05 || std::abs (zuQn (nullptr, y) - b) > .05) return false;
    double z[4] {}; if (v.isArray() && v.size() == 4) for (int i = 0; i < 4; ++i) z[i] = (double) v[i]; bereich (nullptr, true, true, z, z + 1, false); bereich (nullptr, true, false, z + 2, z + 3, false); rep (0); return true;
}
std::vector<ReaperBruecke::Marke> ReaperBruecke::marken() const
{
    std::vector<Marke> M; if (! marke || ! zuQn) return M; for (int i = 0; i < 400; ++i) { bool r = false; double a = 0, b = 0; const char* n = nullptr; int nr = 0; if (! marke (i, &r, &a, &b, &n, &nr)) break; M.push_back ({ r, zuQn (nullptr, a) / 4., r ? zuQn (nullptr, b) / 4. : 0., juce::String::fromUTF8 (n ? n : "") }); } return M;
}
bool ReaperBruecke::holMidi (juce::Array<juce::var>& N, juce::String& name) const
{
    if (! selItem || ! aktTake || ! istMidi || ! zahlEv || ! holNote || ! ppqQn || ! itemWert || ! zuQn) return false; void* it = selItem (nullptr, 0); void* tk = it ? aktTake (it) : nullptr; if (! tk || ! istMidi (tk)) return false; const double p0 = itemWert (it, "D_POSITION"), q0 = zuQn (nullptr, p0), q1 = zuQn (nullptr, p0 + itemWert (it, "D_LENGTH")); int n = 0, cc = 0, tx = 0; zahlEv (tk, &n, &cc, &tx); if (takeName) if (auto* s = takeName (tk)) name = juce::String::fromUTF8 (s);
    for (int i = 0; i < n && N.size() < 2000; ++i) { bool sel = false, stumm = false; double a = 0, b = 0; int ch = 0, ton = 0, vel = 0; if (! holNote (tk, i, &sel, &stumm, &a, &b, &ch, &ton, &vel) || stumm) continue; const double t = ppqQn (tk, a) - q0, e = juce::jmin (ppqQn (tk, b), q1) - q0; if (t < -.02 || t >= q1 - q0 - 1e-6 || e <= t) continue; N.add (juce::Array<juce::var> { juce::jmax (0., t), e - t, ton, vel / 127. }); } return true;
}
