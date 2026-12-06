#pragma once
#include <cstdint>
#include <filesystem>
#include <optional>
#include <vector>
namespace a11y {
// Local player's native wall-run eligibility, captured with the battle UI.
// No world coordinates, opposing actors, or unobserved obstacle information.
struct WallRunState {
    std::uintptr_t battle=0,player=0,actor=0;
    int localIndex=-1,actorFrame=-1,option=-1,action=-1,budget=-1;
    float cooldown=-1,restriction=-1;
    std::int16_t blocked=-1;
    std::uint64_t flags=0,observedAt=0;
    std::uintptr_t radar=0,layout=0;
};
bool WallRunAvailable(const WallRunState& state);
struct ClimbPlan {bool active=false,play=false;};
class ClimbPlanner {
public:
    void SetEnabled(bool enabled){enabled_=enabled;}
    ClimbPlan Update(const std::optional<WallRunState>& state,std::uint64_t now,bool foreground);
private:
    bool enabled_=true,consumed_=false;
    std::uintptr_t battle_=0,actor_=0,radar_=0,layout_=0;
    std::uint64_t unavailableSince_=0;
};
struct PcmWave {std::uint32_t rate=0;std::uint16_t channels=0;std::vector<std::int16_t> samples;};
PcmWave ReadClimbWave(const std::filesystem::path& path);
}
