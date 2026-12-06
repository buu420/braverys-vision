#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
namespace a11y {
// Receipts from the own HUD's actual icon setter. Callers serialize access.
class DisplayedSkillIcons {
public:
    void Reset(std::uintptr_t panel,std::uintptr_t owner);
    void Forget(std::uintptr_t pane);
    void Set(std::uintptr_t panel,std::uintptr_t owner,std::uintptr_t pane,
        std::uintptr_t handle,int id,std::string icon);
    int Get(std::uintptr_t panel,std::uintptr_t owner,std::uintptr_t pane,
        std::uintptr_t handle,const std::string& icon)const;
private:
    struct Receipt {std::uintptr_t panel,owner,handle;int id;std::string icon;};
    std::unordered_map<std::uintptr_t,Receipt> receipts_;
};
}
