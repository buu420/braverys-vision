#pragma once
#include <cstdint>
#include <optional>
#include <vector>
namespace a11y {
// Derived exclusively from current, drawn camera-relative radar markers.
struct TargetBeaconCue {
    // The layout owner persists across NT's rotating draw-command contexts.
    std::uintptr_t owner=0,target=0;
    float azimuth=0,radialFraction=0;
    bool directionKnown=false;
    std::uintptr_t selectedCard=0;
};
struct BeaconPlan {
    bool active=false,pulse=false,spatial=false,nearNotice=false;
    float x=0,z=-1;
    std::uint32_t periodMs=0;
};
class BeaconPlanner {
public:
    void Update(const std::optional<TargetBeaconCue>& cue,std::uint64_t now);
    BeaconPlan Tick(std::uint64_t now,bool foreground);
    void SetEnabled(bool enabled);
    bool Enabled()const {return enabled_;}
private:
    std::optional<TargetBeaconCue> cue_;
    std::uint64_t updated_=0,lastPulse_=0;
    std::uintptr_t lastOwner_=0,lastMarker_=0,lastCard_=0;
    bool enabled_=true,hasPulse_=false,restart_=true,nearNoticed_=false;
};
std::vector<std::int16_t> MakeCyberSleuthBeep();
}
