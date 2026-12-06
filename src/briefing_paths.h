#pragma once
#include <string>
namespace a11y {
inline std::string BriefingCardFront(int slot) {
    const auto suffix="00"+std::to_string(slot);
    return "member_front_"+suffix+"/member_frt_"+suffix+"/";
}
inline bool BriefingBadgePath(const std::string& path) {
    for(int slot=0;slot<6;++slot) {
        const auto suffix="00"+std::to_string(slot);
        const auto badge=BriefingCardFront(slot)+"member_frt_chg_"+suffix+"/plyr_num_"+suffix;
        if(path==badge||path=="Null_position/"+badge)return true;
    }
    return false;
}
inline bool TutorialBriefingCardPath(const std::string& path) {
    for(int slot=0;slot<6;++slot) {
        const auto root="member_front_00"+std::to_string(slot)+"/";
        if(path.compare(0,root.size(),root)==0)return true;
    }
    return false;
}
inline bool BriefingDetailsPath(const std::string& path) {
    // Capture only the six demonstrated resource roots. Exact child bindings
    // and the current opaque owner/group are checked by the screen mapper.
    for(const auto* side:{"TL","TC","TR","BL","BC","BR"}) {
        const auto root=std::string("Null_all")+side+"/";
        if(path.compare(0,root.size(),root)==0)return true;
    }
    return false;
}
}
