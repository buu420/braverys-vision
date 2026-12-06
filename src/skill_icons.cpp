#include "skill_icons.h"
namespace a11y {
void DisplayedSkillIcons::Forget(std::uintptr_t pane) {receipts_.erase(pane);}
void DisplayedSkillIcons::Reset(std::uintptr_t panel,std::uintptr_t owner) {
    for(auto it=receipts_.begin();it!=receipts_.end();) {
        if(it->second.panel==panel||it->second.owner==owner)it=receipts_.erase(it);else ++it;
    }
}
void DisplayedSkillIcons::Set(std::uintptr_t panel,std::uintptr_t owner,std::uintptr_t pane,
    std::uintptr_t handle,int id,std::string icon) {
    if(!panel||!owner||!pane||!handle||id<=0||icon.empty())return;
    if(receipts_.size()>96)receipts_.clear();
    receipts_[pane]={panel,owner,handle,id,std::move(icon)};
}
int DisplayedSkillIcons::Get(std::uintptr_t panel,std::uintptr_t owner,std::uintptr_t pane,
    std::uintptr_t handle,const std::string& icon)const {
    const auto it=receipts_.find(pane);
    if(it==receipts_.end())return -1;
    const auto& receipt=it->second;
    return receipt.panel==panel&&receipt.owner==owner&&receipt.handle==handle&&receipt.icon==icon?receipt.id:-1;
}
}
