#pragma once
#include "climb.h"
#include <cstdint>
#include <string>
#include <vector>
#include "beacon.h"
namespace a11y {
struct ScreenItem { std::uintptr_t id; std::wstring text; bool visible; bool focused; bool announceChanges=false; bool changingValue=false; bool onRequestOnly=false; };
struct ScreenSnapshot { std::uintptr_t id=0; std::wstring title; bool modal=false; std::vector<ScreenItem> items; std::wstring help; std::uint32_t initialSettleMs=160; int briefingCapture=0; bool changingHelp=false; std::optional<TargetBeaconCue> beacon; std::optional<WallRunState> wallRun; int optionsTab=-1; };
class Reader {
public:
    std::wstring Observe(const ScreenSnapshot& snapshot,std::uint64_t now);
    std::wstring Update(const ScreenSnapshot& snapshot);
    std::wstring Repeat() const;
    std::wstring ReadScreen() const;
    std::wstring ReadHelp() const;
    std::wstring ReadLastBriefing() const;
private:
    void CaptureBriefing(const ScreenSnapshot& snapshot);
    ScreenSnapshot lastBriefing_;
    ScreenSnapshot current_;
    ScreenSnapshot candidate_;
    std::uint64_t candidateSince_=0;
    std::uint64_t candidateEntrySince_=0;
    bool hasCandidate_=false;
    std::wstring lastFocus_;
    std::uintptr_t lastFocusId_=0;
};
}
