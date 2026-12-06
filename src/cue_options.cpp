#include "cue_options.h"

namespace a11y {
bool CueOptionsMenu::Handle(std::uintptr_t owner,OptionsBoundary boundary,const CueOptionsKeys& keys) {
    if(owner_!=owner)Close();
    if(!owner)return false;
    if(!owner_) {
        const bool afterLast=boundary==OptionsBoundary::Last&&keys.nextTab;
        const bool beforeFirst=boundary==OptionsBoundary::First&&keys.previousTab;
        if(keys.back||keys.previousTab==keys.nextTab||!(afterLast||beforeFirst))return false;
        owner_=owner;
        openedFromFirst_=beforeFirst;
        row_=0;
        return true;
    }
    if(keys.back||keys.previousTab!=keys.nextTab) {
        // Pass the wrap through only when moving beyond the intervening
        // Accessibility tab. The game then opens its existing opposite end.
        const bool wrap=!keys.back&&(openedFromFirst_?keys.previousTab:keys.nextTab);
        Close();
        return !wrap;
    }
    if(keys.up!=keys.down)row_=keys.down?1:0;
    if(keys.left!=keys.right&&changes_.size()<64)
        changes_.push_back({row_,keys.right?5:-5});
    return true;
}

CueOptionsFrame CueOptionsMenu::TakeFrame() {
    CueOptionsFrame frame{owner_,row_,{}};
    frame.changes.swap(changes_);
    return frame;
}

ScreenSnapshot CueOptionsScreen(const CueOptionsFrame& frame,const std::array<int,2>& volume) {
    ScreenSnapshot screen;
    if(!frame.owner)return screen;
    // UI layout pointers are aligned. Use a separate screen identity so
    // the reader handles entry and return like any other Options tab.
    screen.id=frame.owner+1;
    screen.title=L"Options. Accessibility";
    screen.help=CueOptionsHelp;
    screen.initialSettleMs=0;
    for(int row=0;row<2;++row){
        const auto label=std::wstring(CueVolumeLabels[row])+L". "+std::to_wstring(volume[row])+L" percent";
        screen.items.push_back({static_cast<std::uintptr_t>(row+1),label,true,row==frame.row});
    }
    return screen;
}
}
