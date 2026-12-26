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
    hol (cmd, "Main_OnCommand"); hol (stand, "GetPlayState"); hol (setCur, "SetEditCurPos2"); hol (zuZeit, "TimeMap2_QNToTime"); hol (zuQn, "TimeMap2_timeToQN"); hol (holCur, "GetCursorPosition"); r->release();
}
