#include "combat_hud.h"
#include <algorithm>
#include <map>
#include <set>
#include <cmath>
namespace a11y {
namespace {
struct PortraitName {const char* key;const wchar_t* name;};
constexpr PortraitName portraits[]={
#include "portrait_names.inc"
};
struct Card {const NativePane* portrait=nullptr;int number=-1;bool blue=false;std::wstring identity,details,status;};
bool Shown(const NativePane& p,std::uint8_t alpha=255){return p.alpha==alpha&&p.opaqueAncestors&&!(p.flags&0x40);}
std::string Prefix(bool blue){return blue?"Null_Blue_ALL2/Null_Blue_ALL/":"Null_Red_ALL2/Null_Red_ALL/";}
const NativePane* Unique(const std::vector<NativePane>& panes,const NativePane& card,const std::string& path,bool* ambiguous=nullptr) {
    if(ambiguous)*ambiguous=false;
    const NativePane* result=nullptr;
    for(const auto& p:panes)if(p.path==path&&p.owner==card.owner&&p.root==card.root&&p.context==card.context&&Shown(p)) {
        if(result&&result->pointer!=p.pointer){if(ambiguous)*ambiguous=true;return nullptr;}result=&p;
    }
    return result;
}
bool Label(const std::vector<NativePane>& panes,const NativePane& card,const std::string& prefix,const char* texture) {
    return std::any_of(panes.begin(),panes.end(),[&](const auto& p){return p.owner==card.owner&&p.root==card.root&&
        p.context==card.context&&Shown(p)&&p.path.rfind(prefix,0)==0&&p.texture==texture;});
}
std::wstring Digits(const std::vector<NativePane>& panes,const NativePane& card,const std::vector<std::string>& paths,const char* texture,const char* alternative=nullptr) {
    std::wstring text;
    for(const auto& path:paths) {
        bool ambiguous=false;const auto* p=Unique(panes,card,path,&ambiguous);
        if(ambiguous)return L"unavailable";
        if(!p){if(text.empty())continue;return L"unavailable";}
        if((p->texture!=texture&&(!alternative||p->texture!=alternative))||p->valueSourceTexture!=p->texture||p->displayedValue<0||p->displayedValue>9)return L"unavailable";
        text+=static_cast<wchar_t>(L'0'+p->displayedValue);
    }
    return text.empty()?L"unavailable":text;
}
std::wstring Name(const std::string& key) {
    for(const auto& p:portraits)if(key==p.key)return p.name;
    return L"Character name unavailable";
}
std::wstring Status(const std::vector<NativePane>& panes,const NativePane& p,bool blue) {
    std::wstring text;const auto root=Prefix(blue);
    auto add=[&](const wchar_t* words){if(!text.empty())text+=L". ";text+=words;};
    const bool down=p.battleHpPercent==0&&(p.battleHpState==4||p.battleHpState==5||p.battleHpState==7||p.battleHpState==8);
    if(down)add(L"Incapacitated");
    if(!down&&(p.battleBrokenState==1||p.battleBrokenState==2)&&Label(panes,p,root,"txt_break"))add(L"Broken");
    if(!down&&(p.battleSummoningState==1||p.battleSummoningState==2)&&Label(panes,p,root,"txt_summon_spell"))add(L"Summoning");
    if(!down&&(p.battleLowHpState==1||p.battleLowHpState==2))add(L"Low HP");
    return text;
}
std::wstring RadarDirection(const std::vector<NativePane>& panes,const NativePane& hud,std::optional<TargetBeaconCue>& cue) {
    cue.reset();
    const NativePane* own=nullptr;const NativePane* target=nullptr;
    const auto unavailable=L"Radar target direction unavailable";
    for(const auto& p:panes)if(p.context==hud.context&&p.owner&&p.root&&p.battleRadar&&p.battleRadarReady&&Shown(p)) {
        if(p.path=="MAP_ALL/Null_myposition/icon_myposition"&&p.texture=="minimap_parts_01") {
            if(own)return unavailable;own=&p;
        }
        if(p.path=="MAP_ALL/Null_icon/icon_lockon"&&p.texture=="minimap_parts_02") {
            if(target)return unavailable;target=&p;
        }
    }
    if(!own||own->radarOwnMarker!=own->pointer||!own->radarTargetMarker)return unavailable;
    for(float value:{own->radarX,own->radarY})if(!std::isfinite(value)||std::fabs(value)>8192)return unavailable;
    for(float value:{own->radarRadiusX,own->radarRadiusY})if(!std::isfinite(value)||value<=0||value>8192)return unavailable;
    if(!target) {
        const bool partial=std::any_of(panes.begin(),panes.end(),[&](const auto& p){return p.context==own->context&&
            p.path=="MAP_ALL/Null_icon/icon_lockon";});
        return own->radarTargetHidden&&!partial?L"No lock-on marker on the radar":unavailable;
    }
    if(own->radarTargetHidden||target->radarTargetHidden||own->owner!=target->owner||own->root!=target->root||own->battleRadar!=target->battleRadar||
        target->radarOwnMarker!=own->pointer||own->radarTargetMarker!=target->pointer||target->radarTargetMarker!=target->pointer||
        own->radarRadiusX!=target->radarRadiusX||own->radarRadiusY!=target->radarRadiusY)return unavailable;
    for(float value:{own->radarX,own->radarY,target->radarX,target->radarY})
        if(!std::isfinite(value)||std::fabs(value)>8192)return unavailable;
    const auto dx=target->radarX-own->radarX,dy=target->radarY-own->radarY;
    const auto radial=std::hypot(dx/own->radarRadiusX,dy/own->radarRadiusY);
    if(!std::isfinite(radial))return unavailable;
    // context joins this frame only; NT rotates its draw buffers each frame.
    if(radial<=1.1f)cue=TargetBeaconCue{own->owner,target->pointer,
        std::atan2(dx/own->radarRadiusX,dy/own->radarRadiusY),radial,radial>0.05f};
    if(radial<=0.05f)return L"Radar target near the centre";
    // Native pane Y is positive upward. Radar up is camera forward;
    // it displays horizontal positions only, with far points clamped.
    constexpr const wchar_t* directions[]={L"ahead",L"ahead-right",L"right",L"behind-right",L"behind",L"behind-left",L"left",L"ahead-left"};
    const auto sector=(static_cast<int>(std::floor(std::atan2(dx/own->radarRadiusX,dy/own->radarRadiusY)*4/3.14159265358979323846+0.5))+8)%8;
    auto text=std::wstring(L"Radar target ")+directions[sector]+L" relative to the camera";
    if(radial>=0.97f)return text+L". Marker at the radar edge";
    const auto percent=static_cast<int>(std::floor(radial*20+0.5))*5;
    return text+L". Marker about "+std::to_wstring(percent)+L" percent of the way to the radar edge";
}
}
void AddCombatHud(ScreenSnapshot& screen,const std::vector<NativePane>& panes,const NativePane& own) {
    // Climb availability belongs to the own-player marker, even when there
    // is no highlighted enemy. A duplicated or foreign marker is ambiguous.
    const NativePane* ownMarker=nullptr;bool ambiguousOwn=false;
    for(const auto& p:panes)if(p.context==own.context&&p.path=="MAP_ALL/Null_myposition/icon_myposition"&&
        p.texture=="minimap_parts_01"&&p.owner&&p.root&&p.battleRadar&&p.battleRadarReady&&Shown(p)&&p.radarOwnMarker==p.pointer){
        if(ownMarker)ambiguousOwn=true;else ownMarker=&p;
    }
    if(ownMarker&&!ambiguousOwn)screen.wallRun=ownMarker->wallRun;
    std::map<std::uintptr_t,std::vector<const NativePane*>> candidates;
    const auto blueIcon=Prefix(true)+"Null_gauge_icon/icon_base/chr_icon_dummy";
    const auto redIcon=Prefix(false)+"Null_gauge_icon_000/icon_base_000/chr_icon_dummy_000";
    // Native edge portraits are normally drawn with alpha 191 (75 percent).
    // All ancestors must still be opaque; this does not admit whole-card fades.
    for(const auto& p:panes)if((p.path==blueIcon||p.path==redIcon)&&p.context==own.context&&p.owner&&p.battleCard&&p.battleCardReady&&p.battleCardRoot&&p.root==p.battleCardRoot&&(Shown(p)||Shown(p,191)))candidates[p.owner].push_back(&p);
    std::vector<Card> cards;
    for(const auto& entry:candidates) {
        if(entry.second.size()!=1)continue;
        const auto& p=*entry.second[0];Card c;c.portrait=&p;c.blue=p.path==blueIcon;
        const auto root=Prefix(c.blue),icon=root+(c.blue?"Null_gauge_icon/icon_base/":"Null_gauge_icon_000/icon_base_000/");
        const auto* badge=Unique(panes,p,icon+(c.blue?"num_player_no":"num_player_no_000"));
        if(badge&&badge->texture=="num_player_no"&&badge->valueSourceTexture==badge->texture&&badge->displayedValue>=1&&badge->displayedValue<=6)c.number=badge->displayedValue;
        c.identity=std::wstring(c.blue?L"Ally":L"Enemy")+(c.number>0?L" "+std::to_wstring(c.number):L". Player number unavailable")+L". "+Name(p.texture);
        const auto hp=root+(c.blue?"Null_gauge_icon/my_base_02/Null_num_hp/":"Null_gauge_icon_000/my_base_02_000/Null_num_hp_000/");
        std::vector<std::string> hpPaths;for(int i=7;i>=4;--i)hpPaths.push_back(hp+"num_hp_"+std::to_string(i)+(c.blue?"":"_000"));
        const auto brave=root+(c.blue?"Null_num_brv_B01":"Null_num_brv_R01");
        std::vector<std::string> bravePaths;
        for(const std::string suffix:{"1000","100","10",""})bravePaths.push_back(brave+suffix+"/"+(c.blue?"num_brv_w":"num_brv_w_RED")+suffix);
        c.details=c.identity+L". HP "+Digits(panes,p,hpPaths,c.blue?"num_hp_b":"num_hp_r")+L". Bravery "+Digits(panes,p,bravePaths,"common_num_brv_w","common_num_brv_p");
        c.status=Status(panes,p,c.blue);if(!c.status.empty())c.details+=L". "+c.status;
        cards.push_back(std::move(c));
    }
    std::sort(cards.begin(),cards.end(),[](const auto& a,const auto& b){return a.number!=b.number?a.number<b.number:a.portrait->pointer<b.portrait->pointer;});
    std::set<int> duplicateNumbers;for(size_t i=1;i<cards.size();++i)if(cards[i].number>0&&cards[i-1].number==cards[i].number)duplicateNumbers.insert(cards[i].number);
    cards.erase(std::remove_if(cards.begin(),cards.end(),[&](const auto& c){return duplicateNumbers.count(c.number)>0;}),cards.end());
    const Card* target=nullptr;size_t selected=0;
    for(const auto& c:cards)if(c.portrait->battleTargetState==1||c.portrait->battleTargetState==2){target=&c;++selected;}
    const auto targetText=selected==1?L"Target. "+target->identity:L"Target unavailable";
    screen.items.insert(screen.items.begin(),{own.pointer+1,targetText,true,false,true});
    screen.help=selected==1?L"Target. "+target->details:L"Target details unavailable";
    const auto radar=RadarDirection(panes,own,screen.beacon);
    if(screen.beacon&&selected==1)screen.beacon->selectedCard=target->portrait->pointer;
    screen.help+=L". "+radar;
    screen.items.push_back({own.pointer+2,radar,true,false,false,true,true});
    // Target numbers change continuously; target identity and public state
    // items still settle normally, while manual help follows current values.
    screen.changingHelp=true;
    for(const auto& c:cards) {
        screen.items.push_back({c.portrait->pointer,c.details,true,false,false,true,true});
        screen.items.push_back({c.portrait->pointer+1,c.status.empty()?L"":c.identity+L". "+c.status,true,false,true});
    }
}
}
