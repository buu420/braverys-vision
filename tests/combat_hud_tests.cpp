#include "pane.h"
#include "reader.h"
#include <iostream>
#include <stdexcept>
#include <functional>
#include <limits>
using namespace a11y;
namespace {
NativePane Pane(std::uintptr_t id,std::uintptr_t owner,const std::string& path,const std::string& texture) {
    NativePane p;p.pointer=id;p.owner=owner;p.root=owner+1;p.context=9000;
    p.path=path;p.texture=texture;p.valueSourceTexture=texture;p.alpha=255;
    p.opaqueAncestors=true;p.lastSeen=100;return p;
}
std::vector<NativePane> Hud() {
    auto hp=Pane(10,100,"Null_ALL/my_base_02/Null_num_hp/num_hp_4","num_hp_b");hp.displayedValue=0;
    auto timer=Pane(11,200,"Null_Battle_00/Null_time/clock_mugen","clock_mugen");
    return {hp,timer};
}
void Radar(std::vector<NativePane>& panes,float dx=-9,float dy=12) {
    auto own=Pane(8010,8000,"MAP_ALL/Null_myposition/icon_myposition","minimap_parts_01");
    auto target=Pane(8020,8000,"MAP_ALL/Null_icon/icon_lockon","minimap_parts_02");
    for(auto* p:{&own,&target}){p->battleRadar=8050;p->radarOwnMarker=own.pointer;p->radarTargetMarker=target.pointer;p->battleRadarReady=true;}
    // Native rim160, root0.85 and current1280/1920 display factor.
    for(auto* p:{&own,&target}){p->radarRadiusX=90.66667f;p->radarRadiusY=90.66667f;}
    own.radarX=523;own.radarY=173;target.radarX=523+dx;target.radarY=173+dy;
    panes.push_back(own);panes.push_back(target);
}
void Card(std::vector<NativePane>& panes,int number,const std::string& portrait,bool target=false,bool blue=false) {
    const auto owner=static_cast<std::uintptr_t>(1000+number*100);
    const std::string root=blue?"Null_Blue_ALL2/Null_Blue_ALL/":"Null_Red_ALL2/Null_Red_ALL/";
    const std::string icon=root+(blue?"Null_gauge_icon/icon_base/":"Null_gauge_icon_000/icon_base_000/");
    auto picture=Pane(owner+10,owner,icon+(blue?"chr_icon_dummy":"chr_icon_dummy_000"),portrait);
    picture.battleCard=owner+50;picture.battleCardRoot=picture.root;picture.battleCardReady=true;picture.battleTargetState=target?2:0;
    picture.battleBrokenState=0;picture.battleSummoningState=0;picture.battleHpState=0;picture.battleHpPercent=100;
    picture.battleLowHpState=0;panes.push_back(picture);
    auto badge=Pane(owner+11,owner,icon+(blue?"num_player_no":"num_player_no_000"),"num_player_no");
    badge.displayedValue=number;panes.push_back(badge);
    const std::string hp=root+(blue?"Null_gauge_icon/my_base_02/Null_num_hp/":"Null_gauge_icon_000/my_base_02_000/Null_num_hp_000/");
    for(int i=4;i<=7;++i) {auto digit=Pane(owner+20+i,owner,hp+"num_hp_"+std::to_string(i)+(blue?"":"_000"),blue?"num_hp_b":"num_hp_r");digit.displayedValue=i==7?3:0;panes.push_back(digit);}
    const std::string brave=root+(blue?"Null_num_brv_B01":"Null_num_brv_R01");
    for(int i=0;i<4;++i) {
        const std::string suffix=i==0?"":i==1?"10":i==2?"100":"1000";
        auto digit=Pane(owner+30+i,owner,brave+(i==0?"":suffix)+"/"+(blue?"num_brv_w":"num_brv_w_RED")+suffix,"common_num_brv_w");
        digit.displayedValue=i==3?1:0;panes.push_back(digit);
    }
}
void Require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
bool Has(const std::wstring& text,const wchar_t* words){return text.find(words)!=std::wstring::npos;}
}
int main() {
    int failed=0;
    auto test=[&](const char* name,const std::function<void()>& body){try{body();std::cout<<"PASS "<<name<<'\n';}catch(const std::exception& e){++failed;std::cerr<<"FAIL "<<name<<": "<<e.what()<<'\n';}};
    test("beacon gets validated camera radar geometry without speech churn",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);Radar(p,-9,12);auto s=BuildScreen(p);
        Require(s.beacon.has_value(),"drawn lock-on geometry must reach beacon");
        Require(std::fabs(s.beacon->azimuth-std::atan2(-9.0f,12.0f))<0.001f&&std::fabs(s.beacon->radialFraction-15/90.66667f)<0.001f,"beacon must preserve drawn angle and normalized distance");
        Reader r;r.Update(s);p.back().radarX+=5;s=BuildScreen(p);
        Require(r.Update(s).empty(),"audio movement must not repeat combat speech");
    });
    test("rotating native draw buffers cannot restart the beacon rhythm",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);Radar(p,0,22.66667f);
        BeaconPlanner planner;
        for(std::uint64_t t=100;t<=1510;t+=94){
            // Live NT uses eight draw contexts for the same radar layout.
            for(auto& x:p)x.context=0x1fe1fde1180ULL+((t-100)/94%8)*0x29a640ULL;
            planner.Update(BuildScreen(p).beacon,t);
            const auto plan=planner.Tick(t,true);
            Require(plan.active&&plan.periodMs==488,"each fresh frame must retain the same quarter-radius cue");
            Require(plan.pulse==(t==100||t==664||t==1228),"rotating draw buffers must not accelerate a steady beacon");
        }
    });
    test("a replaced radar layout starts the beacon promptly",[]{
        auto p=Hud();Radar(p,0,22.66667f);BeaconPlanner planner;
        planner.Update(BuildScreen(p).beacon,100);Require(planner.Tick(100,true).pulse,"initial radar must start");
        for(auto& x:p)if(x.battleRadar){x.owner=8100;x.root=8101;x.battleRadar=8150;}
        planner.Update(BuildScreen(p).beacon,194);
        Require(planner.Tick(194,true).pulse,"new radar owner must start independently of its reused draw buffer");
    });
    test("beacon respects nonuniform display scale and centre uncertainty",[]{
        auto p=Hud();Radar(p,40,20);for(auto& x:p)if(x.battleRadar){x.radarRadiusX=160;x.radarRadiusY=80;}
        auto s=BuildScreen(p);Require(s.beacon&&std::fabs(s.beacon->azimuth-0.78539816f)<0.001f,"display stretch must not rotate audio bearing");
        p.back().radarX=p[p.size()-2].radarX+1;p.back().radarY=p[p.size()-2].radarY+1;
        s=BuildScreen(p);Require(s.beacon&&!s.beacon->directionKnown,"near overlap must retain rate but revoke direction");
        p.back().radarX=p[p.size()-2].radarX+15;p.back().radarY=p[p.size()-2].radarY+20;
        s=BuildScreen(p);Require(Has(s.help,L"Radar target ahead relative")&&!Has(s.help,L"ahead-right"),"spoken camera bearing must also correct display stretch");
    });
    test("beacon rejects partial hidden duplicate and foreign radar markers",[]{
        for(int mode=0;mode<7;++mode){auto p=Hud();Radar(p);
            if(mode==0)p.back().alpha=100;if(mode==1)p.back().radarTargetHidden=true;if(mode==2)p.back().owner=9999;
            if(mode==3)p.back().battleRadarReady=false;if(mode==4)p.back().radarRadiusY=0;
            if(mode==5){auto duplicate=p.back();duplicate.pointer+=1;p.push_back(duplicate);}if(mode==6)p.pop_back();
            Require(!BuildScreen(p).beacon,"unreadable current marker must not supply a beacon");}
        Require(!BuildScreen({}).beacon,"absent battle must stop beacon");
    });
    test("pause and native dialogs mute a still-drawn battle radar",[]{
        auto p=Hud();Radar(p);Require(BuildScreen(p).beacon.has_value(),"underlying battle must have a valid beacon");
        auto pause=Pane(600,6000,"Null_continue/Null_title/txt_title","txt_title_pause");p.push_back(pause);
        Require(!BuildScreen(p).beacon,"visible Pause must revoke the battle beacon even if rows are unreadable");p.pop_back();
        auto body=Pane(30,3000,"all/choice/TextBox_4line","");body.text=L"Quit?";body.textPane=true;
        auto yes=Pane(31,3000,"all/btn_choice_01/TextBox_choice_01","");yes.text=L"Yes";yes.textPane=true;
        auto no=Pane(32,3000,"all/btn_choice_02/TextBox_choice_02","");no.text=L"No";no.textPane=true;
        p.insert(p.end(),{body,yes,no});NativeDialogReceipt receipt;receipt.pointer=2900;receipt.owner=3000;receipt.body=30;
        receipt.state=2;receipt.kind=2;receipt.phase=8;receipt.selection=1;receipt.epoch=1;receipt.submitted=true;receipt.fresh=true;
        const auto s=BuildScreen(p,{},receipt);Require(s.modal&&!s.beacon,"native modal must revoke beacon despite the drawn radar behind it");
    });
    test("target switch announces only newly selected identity",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);Card(p,5,"L_icon_p_one100");
        Reader r;r.Update(BuildScreen(p));
        for(auto& x:p)if(x.battleCardReady)x.battleTargetState=x.owner==1500?2:3;
        const auto speech=r.Update(BuildScreen(p));
        Require(Has(speech,L"Target. Enemy 5. Warrior of Light"),"new current portrait and badge must identify the target");
        Require(!Has(speech,L"Garland")&&!Has(speech,L"Time")&&!Has(speech,L"HP"),"target switch must not replay HUD or other fighters");
        Require(r.Update(BuildScreen(p)).empty(),"idle target must remain silent");
    });
    test("own HP changes announce the new visible value",[]{
        auto p=Hud();Reader r;r.Update(BuildScreen(p));p[0].displayedValue=5;
        Require(r.Update(BuildScreen(p))==L"HP 5","own HP update must speak without replaying bravery and clock");
    });
    test("target help retains displayed HP and bravery",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);Reader r;r.Update(BuildScreen(p));
        Require(Has(r.ReadHelp(),L"Garland")&&Has(r.ReadHelp(),L"HP 3000")&&Has(r.ReadHelp(),L"Bravery 1000"),"target details must come from current card digits");
    });
    test("numeric changes do not repeat target identity",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);Reader r;r.Update(BuildScreen(p));
        for(auto& x:p)if(x.pointer==1427)x.displayedValue=2;
        Require(r.Update(BuildScreen(p)).empty(),"target HP alone must not interrupt selection speech");
        Require(Has(r.ReadHelp(),L"HP 2000"),"manual target detail must stay current");
    });
    test("changing target numbers do not postpone target-switch speech",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);Card(p,5,"L_icon_p_one100");Reader r;
        r.Observe(BuildScreen(p),100);r.Observe(BuildScreen(p),280);
        for(auto& x:p)if(x.battleCardReady)x.battleTargetState=x.owner==1500?2:3;
        std::wstring heard;
        for(int i=0;i<5;++i) {
            for(auto& x:p)if(x.pointer==1524)x.displayedValue=i;
            heard+=r.Observe(BuildScreen(p),300+i*80);
        }
        Require(Has(heard,L"Enemy 5. Warrior of Light"),"rapid current HP updates must not keep resetting selection settling");
    });
    test("same character targets remain distinguishable",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);Card(p,5,"L_icon_p_one200");Reader r;r.Update(BuildScreen(p));
        for(auto& x:p)if(x.battleCardReady)x.battleTargetState=x.owner==1500?1:3;
        Require(Has(r.Update(BuildScreen(p)),L"Enemy 5. Garland"),"identical portraits must retain visible player numbers");
    });
    test("full fighter details are available without automatic roster replay",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);Card(p,5,"L_icon_p_one100");Reader r;
        const auto entry=r.Update(BuildScreen(p));
        Require(!Has(entry,L"Warrior of Light"),"battle entry must not read every other fighter's details");
        Require(Has(r.ReadScreen(),L"Enemy 5. Warrior of Light")&&Has(r.ReadScreen(),L"HP 3000"),"explicit HUD overview must retain the visible roster");
    });
    test("out cursor cannot remain selected",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);p[2].battleTargetState=3;Reader r;r.Update(BuildScreen(p));
        Require(!Has(r.ReadScreen(),L"Target. Enemy 4. Garland"),"cursor-out is not the selected target");
    });
    test("two current markers report unavailable",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);Card(p,5,"L_icon_p_one100",true);Reader r;r.Update(BuildScreen(p));
        Require(Has(r.ReadScreen(),L"Target unavailable"),"ambiguous markers must not use recency or card order");
    });
    test("unknown portrait never retains previous name",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);Reader r;r.Update(BuildScreen(p));p[2].texture="L_icon_unknown";
        const auto speech=r.Update(BuildScreen(p));Require(!Has(speech,L"Garland")&&Has(speech,L"Character name unavailable"),"unknown portrait must be explicit");
    });
    test("missing native receipt cannot identify target",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);p[2].battleCardReady=false;Reader r;r.Update(BuildScreen(p));
        Require(!Has(r.ReadScreen(),L"Garland"),"unlinked portrait must not supply a name");
    });
    test("foreign draw context cannot join battle",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);for(auto& x:p)if(x.owner==1400)x.context=9999;Reader r;r.Update(BuildScreen(p));
        Require(!Has(r.ReadScreen(),L"Garland"),"other draw context must not join this HUD");
    });
    test("foreign native card root cannot supply target",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);p[2].battleCardRoot=99999;Reader r;r.Update(BuildScreen(p));
        Require(!Has(r.ReadScreen(),L"Garland"),"the current portrait must descend from the exact root linked by the completed card update");
    });
    test("faded portrait cannot supply selected identity",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);p[2].opaqueAncestors=false;Reader r;r.Update(BuildScreen(p));
        Require(!Has(r.ReadScreen(),L"Garland"),"hidden or fading card is not a readable target");
    });
    test("native translucent portrait retains target and stats",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);p[2].alpha=191;
        Reader r;r.Update(BuildScreen(p));
        Require(Has(r.ReadHelp(),L"Target. Enemy 4. Garland. HP 3000. Bravery 1000"),"the normal 75 percent portrait alpha must remain readable with opaque ancestors");
    });
    test("translucent portrait with fading ancestors remains unavailable",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);p[2].alpha=191;p[2].opaqueAncestors=false;
        Reader r;r.Update(BuildScreen(p));
        Require(Has(r.ReadScreen(),L"Target unavailable")&&!Has(r.ReadHelp(),L"Garland"),"normal portrait translucency does not permit a fading whole card");
    });
    test("duplicate card portraits cannot win by recency",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);auto duplicate=p[2];duplicate.pointer+=1;duplicate.texture="L_icon_p_one100";duplicate.lastSeen=200;p.push_back(duplicate);Reader r;r.Update(BuildScreen(p));
        Require(Has(r.ReadScreen(),L"Target unavailable"),"two identities in one card must be rejected");
    });
    test("foreign player badge cannot identify card",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);p[3].owner=1600;Reader r;r.Update(BuildScreen(p));
        Require(!Has(r.ReadScreen(),L"Enemy 4. Garland"),"badge must belong to the same layout and root");
    });
    test("visible broken state announces without full screen",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);Reader r;r.Update(BuildScreen(p));p[2].battleBrokenState=2;
        auto broken=Pane(1450,1400,"Null_Red_ALL2/Null_Red_ALL/Null_num_brv_R01/txt_break_RED","txt_break");p.push_back(broken);
        const auto speech=r.Update(BuildScreen(p));Require(Has(speech,L"Enemy 4. Garland. Broken"),"current displayed broken state must speak");
        Require(!Has(speech,L"Time")&&!Has(speech,L"HP"),"status change must remain concise");
    });
    test("inactive summoning image remains silent",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);auto label=Pane(1451,1400,"Null_Red_ALL2/Null_Red_ALL/Null_summon_RED/fnt_summon_spell_RED","txt_summon_spell");p.push_back(label);Reader r;r.Update(BuildScreen(p));
        Require(!Has(r.ReadHelp(),L"Summoning"),"preloaded summoning image without active animation must remain silent");
    });
    test("incapacitated state does not invent missing bravery",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);p[2].battleHpPercent=0;p[2].battleHpState=5;
        for(auto& x:p)if(x.path.find("num_brv_w_RED")!=std::string::npos)x.alpha=0;
        Reader r;r.Update(BuildScreen(p));Require(Has(r.ReadHelp(),L"Incapacitated")&&!Has(r.ReadHelp(),L"Bravery 1000"),"hidden KO bravery is not available");
    });
    test("steady incapacitated loop remains readable",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);p[2].battleHpPercent=0;p[2].battleHpState=8;
        Reader r;r.Update(BuildScreen(p));Require(Has(r.ReadHelp(),L"Incapacitated"),"the displayed shibou loop must retain incapacitated status");
    });
    test("ambiguous leading digits report unavailable",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);
        for(const auto& x:std::vector<NativePane>(p))if(x.pointer==1427||x.pointer==1433){auto duplicate=x;duplicate.pointer+=10000;duplicate.displayedValue=2;p.push_back(duplicate);}
        Reader r;r.Update(BuildScreen(p));Require(Has(r.ReadHelp(),L"HP unavailable")&&Has(r.ReadHelp(),L"Bravery unavailable"),"ambiguous leading digits must not be discarded as absent zeroes");
    });
    test("missing player badge preserves reliable target name",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);p[3].owner=1600;
        Reader r;r.Update(BuildScreen(p));Require(Has(r.ReadHelp(),L"Enemy. Player number unavailable. Garland"),"missing badge must not discard the reliable current target portrait");
        Require(!Has(r.ReadHelp(),L"Enemy 4"),"an unreadable badge must not reuse the native private player index");
    });
    test("current radar target direction is available on demand",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);Radar(p);Reader r;
        Require(!Has(r.Update(BuildScreen(p)),L"Radar"),"radar direction must not replay automatically on entry");
        Require(Has(r.ReadHelp(),L"Radar target ahead-left")&&Has(r.ReadScreen(),L"Radar target ahead-left"),"manual help and overview must retain the highlighted radar marker");
    });
    test("radar compass follows displayed positive-up coordinates",[]{
        const float positions[][2]={{0,20},{20,20},{20,0},{20,-20},{0,-20},{-20,-20},{-20,0},{-20,20}};
        const wchar_t* names[]={L"ahead",L"ahead-right",L"right",L"behind-right",L"behind",L"behind-left",L"left",L"ahead-left"};
        for(int i=0;i<8;++i){auto p=Hud();Radar(p,positions[i][0],positions[i][1]);Reader r;r.Update(BuildScreen(p));
            Require(Has(r.ReadHelp(),(std::wstring(L"Radar target ")+names[i]).c_str()),"displayed horizontal bearing has the wrong sign or sector");}
    });
    test("radar centre does not invent distance or height",[]{
        auto p=Hud();Radar(p,0.3f,-0.4f);Reader r;r.Update(BuildScreen(p));
        Require(Has(r.ReadHelp(),L"Radar target near the centre"),"overlapping marker centres need a bounded display description");
        Require(!Has(r.ReadHelp(),L"metres")&&!Has(r.ReadHelp(),L"above"),"the radar supplies neither real distance nor height");
    });
    test("small radial offsets cannot invent an unstable direction",[]{
        const float positions[][2]={{0,2},{4,0},{-3,1},{0,-4}};
        for(const auto& xy:positions){auto p=Hud();Radar(p,xy[0],xy[1]);Reader r;r.Update(BuildScreen(p));
            Require(Has(r.ReadHelp(),L"Radar target near the centre"),"a tiny drawn offset must not suggest turning to a compass sector");
            Require(!Has(r.ReadHelp(),L"relative to the camera"),"near-centre uncertainty must suppress a confident direction");}
    });
    test("radial position remains available in display terms",[]{
        auto p=Hud();Radar(p,0,68);Reader r;r.Update(BuildScreen(p));
        Require(Has(r.ReadHelp(),L"Radar target ahead")&&Has(r.ReadHelp(),L"75 percent of the way to the radar edge"),"the drawn radius must not be discarded");
        Require(!Has(r.ReadHelp(),L"metres")&&!Has(r.ReadHelp(),L"height"),"a radar percentage must not become world distance or height");
    });
    test("rim clamping has an explicit display description",[]{
        auto p=Hud();Radar(p,90.66667f,0);Reader r;r.Update(BuildScreen(p));
        Require(Has(r.ReadHelp(),L"Radar target right")&&Has(r.ReadHelp(),L"at the radar edge"),"a clamped marker needs its visible edge position");
    });
    test("radial bands scale with the current display",[]{
        auto p=Hud();Radar(p,0,34);for(auto& x:p)if(x.battleRadar){x.radarRadiusX=45.333335f;x.radarRadiusY=45.333335f;}
        Reader r;r.Update(BuildScreen(p));Require(Has(r.ReadHelp(),L"75 percent of the way to the radar edge"),"resizing must preserve the same displayed radial fraction");
    });
    test("missing invalid or mixed radar radii cannot supply position",[]{
        for(int mode=0;mode<4;++mode){auto p=Hud();Radar(p);auto& target=p.back();
            if(mode==0)target.radarRadiusX=0;else if(mode==1)target.radarRadiusY=std::numeric_limits<float>::quiet_NaN();
            else if(mode==2)target.radarRadiusX=99999;else target.radarRadiusY=80;
            Reader r;r.Update(BuildScreen(p));Require(Has(r.ReadHelp(),L"Radar target direction unavailable"),"unproved or mixed display scale cannot produce radial claims");}
    });
    test("hidden lock-on absence differs from unreadable radar",[]{
        auto p=Hud();Radar(p);p.erase(p.end()-1);p.back().radarTargetHidden=true;Reader r;
        Require(!Has(r.Update(BuildScreen(p)),L"radar"),"absence must remain on demand");
        Require(Has(r.ReadHelp(),L"No lock-on marker on the radar"),"a current native hidden flag and drawn own marker prove absence");
        p.back().radarTargetHidden=false;r.Update(BuildScreen(p));Require(Has(r.ReadHelp(),L"Radar target direction unavailable"),"a missing draw without a hidden receipt is unreadable");
    });
    test("hidden receipt needs a unique opaque own marker",[]{
        for(int mode=0;mode<4;++mode){auto p=Hud();Radar(p);p.pop_back();p.back().radarTargetHidden=true;
            if(mode==0)p.back().battleRadarReady=false;else if(mode==1)p.back().opaqueAncestors=false;
            else if(mode==2)p.back().radarOwnMarker=9999;else{auto duplicate=p.back();duplicate.pointer+=1;p.push_back(duplicate);}
            Reader r;r.Update(BuildScreen(p));Require(Has(r.ReadHelp(),L"Radar target direction unavailable")&&!Has(r.ReadHelp(),L"No lock-on marker"),"missing or ambiguous own evidence cannot prove target absence");}
    });
    test("incomplete drawn target cannot be described as absent",[]{
        auto p=Hud();Radar(p);p[p.size()-2].radarTargetHidden=true;p.back().alpha=100;Reader r;r.Update(BuildScreen(p));
        Require(Has(r.ReadHelp(),L"Radar target direction unavailable")&&!Has(r.ReadHelp(),L"No lock-on marker"),"a partial drawn marker conflicts with the hidden receipt");
    });
    test("mixed hidden receipts cannot provide a bearing",[]{
        auto p=Hud();Radar(p);p[p.size()-2].radarTargetHidden=true;Reader r;r.Update(BuildScreen(p));
        Require(Has(r.ReadHelp(),L"Radar target direction unavailable"),"a drawn target cannot join a receipt that says it is hidden");
    });
    test("radar remains useful without an identified fighter card",[]{
        auto p=Hud();Radar(p,-50,50);Reader r;r.Update(BuildScreen(p));
        Require(Has(r.ReadHelp(),L"Target details unavailable")&&Has(r.ReadHelp(),L"Radar target ahead-left"),"visible lock-on geometry must not depend on guessing a non-fighter icon name");
    });
    test("camera and radar changes stay silent without delaying targets",[]{
        auto p=Hud();Card(p,4,"L_icon_p_one200",true);Card(p,5,"L_icon_p_one100");Radar(p);Reader r;
        r.Observe(BuildScreen(p),100);r.Observe(BuildScreen(p),280);
        for(auto& x:p)if(x.battleCardReady)x.battleTargetState=x.owner==1500?2:3;
        std::wstring speech;
        for(int i=0;i<5;++i){p.back().radarX=523+i*10;p.back().radarY=173-i*10;speech+=r.Observe(BuildScreen(p),300+i*80);}
        Require(Has(speech,L"Target. Enemy 5. Warrior of Light"),"moving marker must not postpone a real target switch");
        Require(!Has(speech,L"Radar"),"camera motion must not generate automatic compass chatter");
    });
    test("missing radar reports unavailable explicitly",[]{
        Reader r;r.Update(BuildScreen(Hud()));Require(Has(r.ReadHelp(),L"Radar target direction unavailable"),"missing visible direction must not be silent");
    });
    test("radar requires a current bound native receipt",[]{
        auto p=Hud();Radar(p);p.back().battleRadarReady=false;Reader r;r.Update(BuildScreen(p));
        Require(Has(r.ReadHelp(),L"Radar target direction unavailable"),"an unlinked marker must not provide direction");
    });
    test("radar requires matching marker bindings",[]{
        auto p=Hud();Radar(p);p.back().radarOwnMarker=8011;Reader r;r.Update(BuildScreen(p));
        Require(Has(r.ReadHelp(),L"Radar target direction unavailable"),"marker coordinates from another binding cannot join");
    });
    test("foreign radar contexts roots and owners cannot join",[]{
        for(int mode=0;mode<3;++mode){auto p=Hud();Radar(p);auto& target=p.back();
            if(mode==0)target.context=9001;else if(mode==1)target.root=8002;else target.owner=8001;
            Reader r;r.Update(BuildScreen(p));Require(Has(r.ReadHelp(),L"Radar target direction unavailable"),"foreign radar evidence must be rejected");}
    });
    test("hidden fading and replaced marker art cannot join",[]{
        for(int mode=0;mode<4;++mode){auto p=Hud();Radar(p);auto& target=p.back();
            if(mode==0)target.flags|=0x40;else if(mode==1)target.alpha=0;else if(mode==2)target.opaqueAncestors=false;else target.texture="unknown_radar";
            Reader r;r.Update(BuildScreen(p));Require(Has(r.ReadHelp(),L"Radar target direction unavailable"),"invisible or replaced art must not retain old direction");}
    });
    test("ambiguous radar markers cannot win by recency",[]{
        auto p=Hud();Radar(p);auto duplicate=p.back();duplicate.pointer+=1;duplicate.radarTargetMarker=duplicate.pointer;duplicate.lastSeen=200;p.push_back(duplicate);
        Reader r;r.Update(BuildScreen(p));Require(Has(r.ReadHelp(),L"Radar target direction unavailable"),"duplicate highlighted markers are ambiguous");
    });
    test("unreadable radar geometry never invents a bearing",[]{
        for(float value:{std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity(),99999.0f}){auto p=Hud();Radar(p);p.back().radarX=value;
            Reader r;r.Update(BuildScreen(p));Require(Has(r.ReadHelp(),L"Radar target direction unavailable"),"invalid UI transforms must be explicit");}
    });
    std::cout<<"Combat HUD: "<<failed<<" failed\n";return failed?1:0;
}
