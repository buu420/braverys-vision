#pragma once

#include "reader.h"
#include <array>

namespace a11y {
enum class OptionsBoundary { Neither, First, Last };

struct CueOptionsKeys {
    bool previousTab=false, nextTab=false, back=false;
    bool up=false, down=false, left=false, right=false;
};

struct CueVolumeChange {
    int row=0;
    int amount=0;
};

struct CueOptionsFrame {
    std::uintptr_t owner=0;
    int row=0;
    std::vector<CueVolumeChange> changes;
};

class CueOptionsMenu {
public:
    // True means input belongs to the mod's Accessibility tab.
    bool Handle(std::uintptr_t owner,OptionsBoundary boundary,const CueOptionsKeys& keys);
    void Close() {owner_=0;}
    std::uintptr_t Owner()const {return owner_;}
    CueOptionsFrame TakeFrame();
private:
    std::uintptr_t owner_=0;
    bool openedFromFirst_=false;
    int row_=0;
    std::vector<CueVolumeChange> changes_;
};

inline constexpr const wchar_t* CueVolumeLabels[]={L"Target Beacon Volume",L"Wall-Run Cue Volume"};
inline constexpr auto CueOptionsHelp=L"Up or Down selects a cue. Left or Right adjusts the volume. Use Back to return to Options.";
ScreenSnapshot CueOptionsScreen(const CueOptionsFrame& frame,const std::array<int,2>& volume);
}
