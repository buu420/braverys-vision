#include "pane.h"
#include "briefing_paths.h"
#include "reader_commands.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>
using namespace a11y;
static void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
static NativePane pane(std::uintptr_t id,const std::string& path,std::uintptr_t owner=10000) {
    NativePane p;p.pointer=id;p.owner=owner;p.root=owner+1;p.context=40000;p.path=path;
    p.name=path.substr(path.find_last_of('/')+1);p.alpha=255;p.briefingOpaque=true;p.lastSeen=100;return p;
}
static std::vector<NativePane> shown() {
    auto header=pane(1,"header/hdr_txt",1000);header.texture="hdr_txt_brf";
    std::vector<NativePane> result={header};std::uintptr_t id=10;
    const wchar_t* names[]={L"Nameless Player",L"Nameless Lion",L"Nameless Idealist",L"Nameless Guardian",L"Nameless Girl",L"Nameless Dragoon"};
    const char* characters[]={"txt_chr_name_p_one100","txt_chr_name_p_eht100","txt_chr_name_p_two100","txt_chr_name_p_one100","txt_chr_name_p_six100","txt_chr_name_p_for110"};
    const wchar_t* hp[]={L"Shining Wave",L"Fated Circle",L"Lord of Arms",L"Shining Wave",L"Meltdown",L"Fang and Claw"};
    const wchar_t* ex1[]={L"HP Regen",L"Poisonga",L"Poisonga",L"HP Regen",L"Poisonga",L"HP Regen"};
    const wchar_t* ex2[]={L"Poisonga",L"Vacuum",L"Poisonga",L"Poisonga",L"Vacuum",L"Poisonga"};
    for(int slot=0;slot<6;++slot) {
        auto suffix="00"+std::to_string(slot);auto front="member_front_"+suffix+"/member_frt_"+suffix+"/";
        auto base=front+"member_frt_chg_"+suffix+"/",character=base+"character_"+suffix+"/";
        auto add=[&](const std::string& path,const std::string& texture={},const std::wstring& text={}) {
            auto p=pane(id++,path);p.root=30000+slot;p.texture=texture;p.text=text;result.push_back(p);
        };
        add(base+"plyr_num_"+suffix,"plyr_num");result.back().displayedValue=slot+1;result.back().valueSourceTexture="plyr_num";
        add(base+"player_"+suffix+"/plyr_dtl_plt_name_"+suffix+"/fnt_name_"+suffix,{},names[slot]);
        add(character+"chr_name_plt_"+suffix,slot<3?"chr_name_plt":"chr_name_plt_red");
        add(character+"chr_name_plt_"+suffix+"/txt_chr_name_"+suffix,characters[slot]);
        add(character+"class_"+suffix,slot==0?"O_class_011":"O_class_000");
        auto skills=character+"plyr_dtl_plt_character_"+suffix+"/";
        add(skills+"fnt_hp1_ani_"+suffix+"/fnt_hp_"+suffix,{},hp[slot]);
        add(skills+"fnt_ex1_"+suffix,{},ex1[slot]);add(skills+"fnt_ex2_"+suffix,{},ex2[slot]);
        if(slot)add(front+"com_plt_"+suffix,"com_plt");
        else add(base+"plyr_dtl_title_"+suffix+"/Text_plyr_dtl_title_"+suffix,{},L"Scrimping Saver");
    }
    auto stage=pane(id++,"stage/stg_stl/stg_name_plt/txt_stg_name",20000);stage.texture="txt_stg_name_S01_00";
    auto ally=pane(id++,"team_plate/team_blue/summon_name_base_blue/txt_smn_name_l",20000);ally.texture="txt_smn_name_b_ale";
    auto enemy=pane(id++,"team_plate/team_red/summon_name_base_red/txt_smn_name_r",20000);enemy.texture="txt_smn_name_b_ifr";
    result.insert(result.end(),{stage,ally,enemy});return result;
}
static std::wstring read(const std::vector<NativePane>& panes){Reader r;r.Update(BuildScreen(panes));return r.ReadScreen();}
static std::vector<NativePane> withDualAttacks() {
    auto result=shown();
    for(auto& p:result) {
        if(p.name=="txt_chr_name_005")p.texture="txt_chr_name_p_twe100";
        if(p.name=="fnt_hp_005")p.text=L"Red Spiral";
    }
    const auto primary=std::find_if(result.begin(),result.end(),[](const auto& p){return p.name=="fnt_hp_005";});
    auto secondary=*primary;
    secondary.pointer=9000;
    secondary.path=primary->path.substr(0,primary->path.find("fnt_hp1_ani_005"))+"fnt_hp2_ani_005/fnt_hp2_005";
    secondary.name="fnt_hp2_005";
    secondary.text=L"White Whorl";
    result.push_back(secondary);
    return result;
}
static void attackFrame(std::vector<NativePane>& panes,std::uint64_t now,std::uint8_t first,std::uint8_t second) {
    for(auto& p:panes) {
        p.lastSeen=now;
        if(p.name=="fnt_hp_005")p.alpha=first;
        if(p.name=="fnt_hp2_005")p.alpha=second;
    }
}
static std::vector<NativePane> details(bool enemy) {
    constexpr const char* sides[2][3]={{"TL","TC","TR"},{"BR","BC","BL"}};
    constexpr const wchar_t* hp[2][3]={{L"Shining Wave",L"Fated Circle",L"Lord of Arms"},{L"Shining Wave",L"Meltdown",L"Fang and Claw"}};
    constexpr const wchar_t* sentences[2][3]={{L"Emit a pulse of light from afar.",L"Cause a sudden explosion.",L"Summon an array of weapons."},
        {L"Emit a pulse of light from afar.",L"Fire a giant flaming orb at high speed.",L"Tear into foes with savage lance slashes."}};
    auto result=shown();std::uintptr_t id=2000+enemy*100;
    for(int i=0;i<3;++i) {
        const std::string side=sides[enemy][i],top="Null_all"+side+"/Null_window_all"+side+"/Null_alfa"+side+"/";
        auto add=[&](const std::string& group,const std::string& name,const std::wstring& text) {
            auto p=pane(id++,top+group+side+"/"+name+side,50000);p.root=51000+enemy*100+i;p.context=60000;p.text=text;result.push_back(p);
        };
        add("hp_name_base_01","TextBox_hp_attack_name_01",hp[enemy][i]);
        add("hp_name_base_01","TextBox_hp_attack_sentence_01",sentences[enemy][i]);
        add("Null_skill_name_base_01","TextBox_ex_skill_name_03",i==1?L"Poisonga":L"HP Regen");
        add("Null_skill_name_base_01","TextBox_ex_skill_sentence_03",i==1?L"Deal damage over time to foes in its effect radius.":L"Gradually restore the HP of nearby allies.");
        add("skill_name_base_02","TextBox_ex_skill_name_04",i==0?L"Poisonga":L"Vacuum");
        add("skill_name_base_02","TextBox_ex_skill_sentence_04",i==0?L"Deal damage over time to foes in its effect radius.":L"Lay a trap that lures in nearby foes.");
    }
    return result;
}
int main() {
    int failures=0;auto test=[&](const char* name,auto f){try{f();std::cout<<"PASS "<<name<<'\n';}catch(const std::exception& e){++failures;std::cerr<<"FAIL "<<name<<": "<<e.what()<<'\n';}};
    test("exact_badge_paths",[]{
        for(int slot=0;slot<6;++slot){auto s="00"+std::to_string(slot);auto p="member_front_"+s+"/member_frt_"+s+"/member_frt_chg_"+s+"/plyr_num_"+s;
            require(BriefingBadgePath(p)&&BriefingBadgePath("Null_position/"+p),"Both demonstrated variants need their own native badge decoding");
            require(TutorialBriefingCardPath(p)&&!TutorialBriefingCardPath("Null_position/"+p),"Rootless card detection must not reclassify ordinary Briefing");}
        require(!BriefingBadgePath("member_front_006/member_frt_006/member_frt_chg_006/plyr_num_006")&&!BriefingBadgePath("member_front_000/member_frt_000/member_frt_chg_000/plyr_num_001"),"Unknown or mismatched slots cannot become badge receipts");
        for(const auto* side:{"TL","TC","TR","BL","BC","BR"})require(BriefingDetailsPath(std::string("Null_all")+side+"/Null_window_all"+side),"All six exact Details roots must receive native opaque capture");
        require(!BriefingDetailsPath("Null_allBR_other/pane")&&!BriefingDetailsPath("Null_allXX/pane")&&!BriefingDetailsPath("foreign/Null_allBR/pane"),"Unknown or unbound Details roots must not receive capture");
    });
    test("six_current_cards",[]{auto p=shown();auto s=BuildScreen(p);auto text=read(p);
        require(s.title==L"Briefing"&&s.briefingCapture==2,"The observed rootless variant must become a complete structured Briefing");
        require(text.find(L"Ally. Participant 1. Nameless Player. Warrior of Light")!=text.npos&&text.find(L"Enemy. Participant 6. Nameless Dragoon. Kain Highwind")!=text.npos,"Allies and enemies must come from current card plate colors");
        require(text.find(L"HP Attack Fated Circle. EX 1 Poisonga. EX 2 Vacuum")!=text.npos&&text.find(L"Computer")!=text.npos&&text.find(L"Rank Silver E")!=text.npos,"HP/EX/COM/rank fields must use the actual Tutorial card paths");
        require(text.find(L"Stage Cornelia")!=text.npos&&text.find(L"Ally summon Alexander")!=text.npos&&text.find(L"Enemy summon Ifrit")!=text.npos,"Visible stage and both team summon images must be read");
    });
    test("current_second_hp_attack",[]{
        auto p=withDualAttacks();
        attackFrame(p,1000,0,255);
        const auto secondary=p.back();
        auto text=read(p);
        require(text.find(L"HP Attack 2 White Whorl")!=text.npos&&text.find(L"Red Spiral")==text.npos&&
            text.find(L"HP Attack unavailable")==text.npos,"The opaque second attack from the same current card must be read");
        for(int variant=0;variant<4;++variant) {
            p.back()=secondary;
            if(variant==0)p.back().briefingOpaque=false;
            if(variant==1)++p.back().owner;
            if(variant==2)++p.back().root;
            if(variant==3)++p.back().context;
            text=read(p);
            require(text.find(L"White Whorl")==text.npos&&text.find(L"HP Attack unavailable")!=text.npos,
                "Faded or foreign secondary attacks must stay unavailable");
        }
    });
    test("alternating_attacks_read_once",[]{
        auto p=withDualAttacks();
        BriefingHpHistory history;
        Reader reader;
        auto update=[&](std::uint64_t now,std::uint8_t first,std::uint8_t second) {
            attackFrame(p,now,first,second);
            return reader.Observe(BuildScreen(p,{}, {},&history),now);
        };
        update(1000,255,0);
        const auto entering=update(1680,255,0);
        require(entering.find(L"HP Attack Red Spiral")!=entering.npos&&entering.find(L"White Whorl")==entering.npos,
            "Entry should read the drawn first attack before a second name has appeared");
        require(update(1900,229,25).empty(),"The crossfade should keep the already observed first attack");
        update(2030,0,255);
        const auto both=update(2270,0,255);
        const std::wstring pair=L"HP Attack 1 Red Spiral. HP Attack 2 White Whorl";
        require(both.find(pair)!=both.npos,"The second opaque draw should add the other attack to the same card");
        require(update(2850,25,229).empty()&&update(3040,255,0).empty()&&update(3280,255,0).empty()&&
            update(3970,0,255).empty()&&update(4210,0,255).empty(),"Later animation cycles should stay silent");
        require(reader.ReadScreen().find(pair)!=both.npos&&reader.ReadLastBriefing().find(pair)!=both.npos,
            "The current card and Briefing history should read the observed pair on request");
    });
    test("attack_cycle_drops_unbound_names",[]{
        for(int variant=0;variant<5;++variant) {
            auto p=withDualAttacks();
            BriefingHpHistory history;
            attackFrame(p,1000,255,0);
            BuildScreen(p,{}, {},&history);
            attackFrame(p,2100,0,255);
            BuildScreen(p,{}, {},&history);
            attackFrame(p,variant==0?4601:2250,255,0);
            if(variant==1)p[0].pointer=5000;
            if(variant==2)for(auto& q:p)if(q.name=="fnt_name_005")q.text=L"Replacement player";
            if(variant==3)BuildScreen(details(true),{}, {},&history);
            if(variant==4) {
                p.back().alpha=255;
                auto duplicate=p.back();duplicate.pointer=9001;p.push_back(duplicate);
            }
            Reader reader;
            reader.Update(BuildScreen(p,{}, {},&history));
            const auto text=reader.ReadScreen();
            require(text.find(L"HP Attack Red Spiral")!=text.npos&&text.find(L"White Whorl")==text.npos,
                "Expired, replaced, obscured or ambiguous bindings cannot supply a previous attack");
        }
    });
    test("foreign_and_duplicate_fields",[]{auto p=shown();auto duplicate=p[6];duplicate.pointer=999;duplicate.text=L"Foreign skill";p.push_back(duplicate);
        auto text=read(p);require(text.find(L"Foreign skill")==text.npos&&text.find(L"HP Attack unavailable")!=text.npos,"Ambiguous fields must be unavailable instead of winning by recency");
        p=shown();auto badge=p[1];badge.pointer=998;badge.owner=12345;p.push_back(badge);auto s=BuildScreen(p);
        require(s.briefingCapture==1&&read(p).find(L"Nameless Player")==std::wstring::npos,"A second opaque party owner must quarantine all card data");
        p=shown();auto stage=p[p.size()-3];stage.pointer=997;stage.owner=22222;p.push_back(stage);
        require(read(p).find(L"Stage Cornelia")==std::wstring::npos&&read(p).find(L"metadata unavailable")!=std::wstring::npos,"Stage and summons must share one unambiguous metadata owner");
    });
    test("visibility_and_badge_replacement",[]{auto p=shown();p[1].valueSourceTexture="other";
        require(read(p).find(L"Participant number unavailable")!=std::wstring::npos&&read(p).find(L"Participant 1.")==std::wstring::npos,"A retained decoded value cannot describe a replacement badge");
        p=shown();p[1].briefingOpaque=false;require(BuildScreen(p).briefingCapture!=2&&read(p).find(L"Nameless Player")==std::wstring::npos,"A faded/covered current badge must not anchor its card");
        p=shown();p[0].alpha=0;require(read(p).find(L"Nameless")==std::wstring::npos,"A hidden Briefing header must not leak rootless text through generic fallback");
        p=shown();p[0].briefingOpaque=false;require(read(p).find(L"Nameless")==std::wstring::npos,"An unproven header hierarchy must not expose party fields");
    });
    test("page_change_and_team_unknown",[]{auto p=shown();for(auto& q:p)if(q.name=="fnt_hp_000"||q.name=="fnt_ex1_000"||q.name=="fnt_ex2_000")q.alpha=0;
        auto base=std::string("member_front_000/member_frt_000/member_frt_chg_000/plyr_page2_000/");
        auto level=pane(900,base+"plyr_dtl_plt_lev_000/fnt_lev_000");level.root=p[1].root;level.text=L"5";auto character=pane(901,base+"plyr_dtl_plt_lv_000/fnt_lv_000");character.root=p[1].root;character.text=L"1";p.insert(p.end(),{level,character});
        require(read(p).find(L"Player level 5. Character level 1")!=std::wstring::npos,"Page2 must retain only the currently drawn level fields");
        p[3].texture="unknown_team_plate";require(read(p).find(L"Team unavailable. Participant 1")!=std::wstring::npos,"Team labels cannot be inferred from slot or badge number");
    });
    test("current_level_page_all_cards",[]{auto p=shown();
        for(auto& q:p)if(q.name.rfind("fnt_hp_",0)==0||q.name.rfind("fnt_ex1_",0)==0||q.name.rfind("fnt_ex2_",0)==0)q.alpha=0;
        for(int slot=0;slot<6;++slot) {
            const auto suffix="00"+std::to_string(slot),base=BriefingCardFront(slot)+"member_frt_chg_"+suffix+"/plyr_page2_"+suffix+"/";
            auto player=pane(3000+slot*2,base+"plyr_dtl_plt_lev_"+suffix+"/fnt_lev_"+suffix);player.root=30000+slot;player.text=slot?L"-":L"5";
            auto character=pane(3001+slot*2,base+"plyr_dtl_plt_lv_"+suffix+"/fnt_lv_"+suffix);character.root=30000+slot;character.text=slot?L"-":L"1";
            p.insert(p.end(),{player,character});
        }
        auto text=read(p);auto s=BuildScreen(p);
        require(s.briefingCapture==2&&text.find(L"Player level 5. Character level 1")!=text.npos&&text.find(L"HP Attack")==text.npos,
            "The captured fnt_lev fields must replace hidden skills on the current level page");
        for(int slot=1;slot<6;++slot)require(s.items[slot].text.find(L"Player level Dash. Character level Dash")!=std::wstring::npos,
            "Visible computer dashes must remain dashes on all five current cards");
    });
    test("unavailable_current_player_level",[]{
        for(int variant=0;variant<5;++variant) {
            auto p=shown();auto base=BriefingCardFront(0)+"member_frt_chg_000/plyr_page2_000/";
            auto player=pane(3100,base+"plyr_dtl_plt_lev_000/fnt_lev_000");player.root=p[1].root;player.text=L"5";
            auto character=pane(3101,base+"plyr_dtl_plt_lv_000/fnt_lv_000");character.root=p[1].root;character.text=L"1";
            if(variant==0)player.text.clear();
            if(variant==1){auto duplicate=player;duplicate.pointer=3102;duplicate.text=L"Foreign level";p.push_back(duplicate);}
            if(variant==2){++player.root;player.text=L"Foreign level";}
            if(variant==3){++player.context;player.text=L"Foreign level";}
            if(variant!=4)p.push_back(player);p.push_back(character);auto text=read(p);
            require(text.find(L"Player level unavailable. Character level 1")!=text.npos&&text.find(L"Foreign level")==text.npos,
                "A current unreadable, duplicate, foreign or absent player level must be explicitly unavailable within its card");
        }
    });
    test("details_modal",[]{auto p=shown();auto hp=pane(902,"Null_allTL/Null_window_allTL/Null_alfaTL/hp_name_base_01TL/TextBox_hp_attack_name_01TL",50000);hp.text=L"Shining Wave";
        auto sentence=pane(903,"Null_allTL/Null_window_allTL/Null_alfaTL/hp_name_base_01TL/TextBox_hp_attack_sentence_01TL",50000);sentence.text=L"Emit a pulse of light from afar.";p.insert(p.end(),{hp,sentence});auto s=BuildScreen(p);
        require(s.modal&&read(p).find(sentence.text)!=std::wstring::npos&&read(p).find(L"Nameless Player")==std::wstring::npos,"Displayed Details must keep modal priority without guessing which background card owns each panel");
    });
    test("enemy_details_current_order",[]{auto p=details(true);auto s=BuildScreen(p);auto text=read(p);
        require(s.modal&&s.briefingCapture==0&&s.title==L"Briefing. Set details","The demonstrated BR/BC/BL Enemy Details group must have modal priority");
        const auto left=text.find(L"Left panel. HP Attack Shining Wave"),middle=text.find(L"Middle panel. HP Attack Meltdown"),right=text.find(L"Right panel. HP Attack Fang and Claw");
        require(left!=text.npos&&middle!=text.npos&&right!=text.npos&&left<middle&&middle<right,"Enemy panel order must follow observed pixels rather than BL/BR suffix spelling");
        require(text.find(L"Fire a giant flaming orb at high speed.")!=text.npos&&text.find(L"Tear into foes with savage lance slashes.")!=text.npos&&text.find(L"Nameless")==text.npos,"All current Enemy explanations must be read without the background cards");
    });
    test("details_groups_cannot_mix",[]{auto p=details(false);auto enemy=details(true);
        for(const auto& q:enemy)if(q.path.rfind("Null_all",0)==0)p.push_back(q);
        auto s=BuildScreen(p);auto text=read(p);
        require(s.modal&&s.briefingCapture==0&&text.find(L"Set details unavailable")!=text.npos&&text.find(L"Shining Wave")==text.npos,"Two opaque Details groups must be explicitly unavailable rather than choose or combine them");
    });
    test("details_panel_root_binding",[]{auto p=details(false);
        for(auto& q:p)if(q.name=="TextBox_ex_skill_name_03TL"){++q.root;q.text=L"Foreign panel skill";}
        auto text=read(p);require(text.find(L"Foreign panel skill")==text.npos&&text.find(L"EX 1 unavailable")!=text.npos,"Each skill name must stay within its current HP panel root and report an unreadable value");
    });
    test("details_duplicate_anchor_quarantine",[]{auto p=details(false);
        auto duplicate=*std::find_if(p.begin(),p.end(),[](const auto& q){return q.name=="TextBox_hp_attack_name_01TL";});
        duplicate.pointer=9999;++duplicate.root;p.push_back(duplicate);auto text=read(p);
        require(text.find(L"Set details unavailable")!=text.npos&&text.find(L"HP Regen")==text.npos,"A duplicate same-owner HP anchor must not silently substitute another field as the panel identity");
    });
    test("unbound_details_do_not_fall_back",[]{auto p=details(true);p[0].alpha=0;auto text=read(p);
        require(text.find(L"Fire a giant flaming orb") == text.npos&&text.find(L"Meltdown")==text.npos,"Without the current Briefing header, unbound Details must not leak through generic text reading");
    });
    test("details_blank_hp_anchor",[]{
        for(bool enemy:{false,true}) {
            auto p=details(enemy);const std::string side=enemy?"BR":"TL";
            for(auto& q:p)if(q.name=="TextBox_hp_attack_name_01"+side)q.text.clear();
            auto s=BuildScreen(p);auto text=read(p);
            require(s.modal&&text.find(L"Left panel. HP Attack unavailable. Emit a pulse of light from afar.")!=text.npos&&
                text.find(L"EX 1 HP Regen. Gradually restore the HP of nearby allies.")!=text.npos,
                "An unreadable HP name must retain its native panel binding and other readable explanations");
        }
    });
    test("details_all_blank_hp_anchors",[]{auto p=details(true);
        for(auto& q:p)if(q.name.rfind("TextBox_hp_attack_name_01",0)==0)q.text.clear();
        auto s=BuildScreen(p);auto text=read(p);
        require(s.modal&&s.briefingCapture==0&&text.find(L"Middle panel. HP Attack unavailable. Fire a giant flaming orb")!=text.npos&&
            text.find(L"Right panel. HP Attack unavailable. Tear into foes")!=text.npos&&text.find(L"Nameless")==text.npos,
            "Unreadable names in all three valid anchors must not fall back to background Briefing cards");
    });
    test("details_empty_duplicate_anchor",[]{auto p=details(true);
        auto duplicate=*std::find_if(p.begin(),p.end(),[](const auto& q){return q.name=="TextBox_hp_attack_name_01BR";});
        duplicate.pointer=9900;duplicate.text.clear();p.push_back(duplicate);auto text=read(p);
        require(text.find(L"Set details unavailable")!=text.npos&&text.find(L"HP Regen")==text.npos,
            "An empty duplicate anchor must still quarantine ambiguous panel identity");
    });
    test("details_missing_panel_explicit",[]{auto p=details(true);
        p.erase(std::remove_if(p.begin(),p.end(),[](const auto& q){return q.name=="TextBox_hp_attack_name_01BC";}),p.end());
        auto text=read(p);
        require(text.find(L"Middle panel unavailable")!=text.npos&&text.find(L"Left panel. HP Attack Shining Wave")!=text.npos&&
            text.find(L"Right panel. HP Attack Fang and Claw")!=text.npos&&text.find(L"Fire a giant flaming orb")==text.npos,
            "An absent anchor must explicitly mark its panel unavailable without accepting its unbound fields");
    });
    test("details_explanation_without_name",[]{
        for(int variant=0;variant<4;++variant) {
            auto p=details(true);auto name=std::find_if(p.begin(),p.end(),[](const auto& q){return q.name=="TextBox_ex_skill_name_03BR";});
            if(variant==0)name->text.clear();
            if(variant==1)++name->root;
            if(variant==2){auto duplicate=*name;duplicate.pointer=9910;duplicate.text=L"Foreign name";p.push_back(duplicate);}
            if(variant==3)++name->context;
            auto text=read(p);
            require(text.find(L"EX 1 unavailable. Gradually restore the HP of nearby allies.")!=text.npos&&text.find(L"Foreign name")==text.npos,
                "A uniquely bound current sentence must remain readable independently of an unavailable skill name");
        }
    });
    test("details_unavailable_explanation",[]{
        for(int variant=0;variant<5;++variant) {
            auto p=details(true);auto sentence=std::find_if(p.begin(),p.end(),[](const auto& q){return q.name=="TextBox_ex_skill_sentence_03BR";});
            if(variant==0)sentence->text.clear();
            if(variant==1){++sentence->root;sentence->text=L"Foreign explanation";}
            if(variant==2){auto duplicate=*sentence;duplicate.pointer=9920;duplicate.text=L"Foreign explanation";p.push_back(duplicate);}
            if(variant==3){++sentence->context;sentence->text=L"Foreign explanation";}
            if(variant==4)p.erase(sentence);
            auto text=read(p);
            require(text.find(L"EX 1 HP Regen. EX 1 explanation unavailable")!=text.npos&&text.find(L"Foreign explanation")==text.npos,
                "Empty, ambiguous, foreign or missing explanations must explicitly report their unavailable field");
        }
    });
    test("briefing_history_across_loading",[]{Reader r;require(r.ReadLastBriefing().empty(),"A new session cannot invent a previous Briefing");auto p=shown();
        r.Observe(BuildScreen(p),1000);ScreenSnapshot loading;loading.id=80000;loading.title=L"Tutorial";r.Observe(loading,1080);
        auto text=r.ReadLastBriefing();require(text.find(L"Last visible Briefing")==0&&text.find(L"Enemy. Participant 6")!=text.npos&&text.find(L"Ally summon Alexander")!=text.npos,"All complete public card information must remain readable after loading, explicitly as history");
        require(r.ReadScreen().find(L"Nameless")==std::wstring::npos,"The history command cannot contaminate the current-screen command");
    });
    test("briefing_history_replacement_and_invalidation",[]{Reader r;auto p=shown();r.Update(BuildScreen(p));p[6].text=L"New visible HP attack";r.Observe(BuildScreen(p),1000);
        require(r.ReadLastBriefing().find(L"New visible HP attack")!=std::wstring::npos,"A newer publicly drawn page must replace the historical fields before speech settles");
        p[0].alpha=100;p[0].briefingOpaque=false;r.Observe(BuildScreen(p),1080);
        require(r.ReadLastBriefing().find(L"New visible HP attack")!=std::wstring::npos,"Native fade-out must not erase the last complete explicitly historical Briefing");
        p=shown();auto foreign=p[1];foreign.pointer=999;foreign.owner=12345;p.push_back(foreign);r.Observe(BuildScreen(p),1160);
        require(r.ReadLastBriefing().empty(),"An ambiguous current Briefing must revoke its archived data");
    });
    test("duplicate_badge_current_ambiguity",[]{
        for(int variant=0;variant<3;++variant) {
            auto p=shown();auto duplicate=p[1];duplicate.pointer=999;
            if(variant==1)++duplicate.root;
            if(variant==2)++duplicate.context;
            p.push_back(duplicate);auto snapshot=BuildScreen(p);
            require(snapshot.briefingCapture==1,"Two current same-owner badges at one slot must be classified as ambiguity, not a fade");
            Reader r;r.Update(snapshot);auto text=r.ReadScreen();
            require(text.find(L"Briefing party unavailable")!=text.npos&&text.find(L"Nameless")==text.npos,"An ambiguous badge must explicitly withhold the party instead of silently omitting one card");
        }
    });
    test("duplicate_badge_archive_revocation",[]{
        Reader r;auto p=shown();r.Update(BuildScreen(p));require(!r.ReadLastBriefing().empty(),"The complete visible party must first be archived");
        auto duplicate=p[1];duplicate.pointer=999;++duplicate.root;p.push_back(duplicate);r.Observe(BuildScreen(p),1000);
        require(r.ReadLastBriefing().empty(),"Same-owner duplicate badge ambiguity must immediately revoke earlier Briefing history");
    });
    test("repeated_badge_identity",[]{
        auto p=shown();p.push_back(p[1]);auto snapshot=BuildScreen(p);
        require(snapshot.briefingCapture==2,"A repeated receipt for the same badge pointer is not a second binding");
    });
    test("reader_chord_routing",[]{
        require(ReaderCommandForKeys(false,false,false)==1&&ReaderCommandForKeys(false,true,false)==3&&ReaderCommandForKeys(true,true,false)==2,"Existing Repeat, Help and Read Screen chords must keep their commands");
        require(ReaderCommandForKeys(false,false,true)==-1&&ReaderCommandForKeys(false,true,true)==4,"Alt stops and Control+Alt reads the last visible Briefing");
        require(ReaderCommandForKeys(true,false,false)==0&&ReaderCommandForKeys(true,false,true)==5&&ReaderCommandForKeys(true,true,true)==0,"Shift alone remains reserved and Alt Shift toggles the beacon");
    });
    return failures?1:0;
}
