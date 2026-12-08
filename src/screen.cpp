#include "pane.h"
#include "combat_hud.h"
#include "dialog.h"
#include "text.h"
#include "glyphs.h"
#include "illustration.h"
#include "briefing_paths.h"
#include <array>
#include <algorithm>
namespace a11y {
namespace {
#include "skill_names.inc"
struct TitleLabel {const char* path;const wchar_t* text;};
constexpr TitleLabel titleLabels[]={
    {"Null_menu_anime/Null_menu_0001/txt_start_",L"Start"},
    {"Null_menu_anime/Null_menu_0002/txt_option_",L"Options"},
    {"Null_menu_anime/Null_menu_0003/txt_store_",L"Store"},
    // The Free Edition screen visibly says QUIT. Its native node still says arcade.
    {"Null_menu_anime/Null_menu_0004/txt_arcade_",L"Quit"}
};
// Verified from the installed P_A04_Modeselect_10_EN_US.ext.kslt pixels.
constexpr const wchar_t* modeLabels[]={L"",L"Online Modes",L"Offline Modes",L"Story Mode",L"Tutorial",L"Treasure",
    L"Options",L"Special Battles",L"Customization",L"Ranked Match (Solo)",L"Ranked Match (Party)",
    L"Custom Match",L"Casual match",L"Ranking",L"CO-OP match",L"Event match",L"Gauntlet Mode",
    L"Sparring Match",L"Shop",L"",L"Combat",L"System",L"Move Lists"};
int TitleIndex(const NativePane& pane,bool& selected) {
    for(int i=0;i<4;++i) {
        const std::string prefix=titleLabels[i].path;
        if(pane.path.compare(0,prefix.size(),prefix)!=0)continue;
        auto suffix=pane.path.substr(prefix.size());
        if(suffix=="normal"||suffix=="select") {selected=suffix=="select";return i;}
    }
    return -1;
}
int NumberSuffix(const std::string& name,const std::string& prefix) {
    if(name.size()!=prefix.size()+2||name.compare(0,prefix.size(),prefix)!=0)return -1;
    char a=name[prefix.size()],b=name[prefix.size()+1];
    return a>='0'&&a<='9'&&b>='0'&&b<='9'?(a-'0')*10+b-'0':-1;
}
bool StartsWith(const std::string& value,const char* prefix) {return value.compare(0,std::char_traits<char>::length(prefix),prefix)==0;}
bool StartsWith(const std::string& value,const std::string& prefix) {return value.compare(0,prefix.size(),prefix)==0;}
void AddHelp(std::wstring& help,const std::wstring& text) {
    if(CleanText(text).empty())return;
    if(!help.empty()) {
        const auto last=help.back();
        help+=(last==L'.'||last==L'?'||last==L'!')?L" ":L". ";
    }
    help+=text;
}
ScreenSnapshot WithControls(const std::vector<NativePane>& panes,ScreenSnapshot screen,bool panelCaption=false) {
    // The footer is its own CLayout, shared by the active menus. Blocking
    // dialogs are deliberately handled separately from these menu captions.
    if(!screen.id||(screen.modal&&!panelCaption))return screen;
    if(screen.title.rfind(L"Sparring Match.",0)==0)for(const auto& pane:panes)if(pane.alpha&&
        (pane.owner?pane.owner:pane.root)==screen.id&&pane.path=="info_base_0000/TextBox_next"&&!pane.text.empty()) {
        screen.items.push_back({pane.pointer,pane.text,true,false});AddHelp(screen.help,pane.text);
    }
    for(const auto& pane:panes)if(pane.alpha&&StartsWith(pane.path,"Null_caption_all/Null_caption_")&&
        NumberSuffix(pane.name,"TextBox_")>=0&&!pane.text.empty()) {
        screen.items.push_back({pane.pointer,pane.text,true,false});AddHelp(screen.help,pane.text);
    }
    if(screen.title==L"Mode Selection")for(const auto& pane:panes)if(pane.alpha&&
        pane.path=="dlc_base/TextBox_psstore"&&!pane.text.empty()) {
        screen.items.push_back({pane.pointer,pane.text,true,false});AddHelp(screen.help,pane.text);
    }
    return screen;
}
ScreenSnapshot StartupLogo(const std::vector<NativePane>& panes) {
    const NativePane* best=nullptr;const wchar_t* label=nullptr;
    for(const auto& pane:panes)if(pane.alpha) {
        const wchar_t* candidate=nullptr;
        // The original logo images were inspected before adding spoken words.
        if(pane.path=="logo_sqex"&&pane.texture=="logo_sqex")candidate=L"Square Enix";
        if(pane.path=="logo_kt"&&pane.texture=="logo_kt_kokugai")candidate=L"Koei Tecmo Games";
        if(pane.path=="logo_tn"&&pane.texture=="logo_tn")candidate=L"Team Ninja";
        if(candidate&&(!best||pane.alpha>best->alpha||(pane.alpha==best->alpha&&pane.lastSeen>best->lastSeen))) {
            best=&pane;label=candidate;
        }
    }
    ScreenSnapshot screen;if(best){screen.id=best->pointer;screen.title=label;}return screen;
}
struct LanguageLabel {const char* texture;const wchar_t* native;const wchar_t* english;};
constexpr LanguageLabel languageLabels[]={
    {"txt_setting_gengo_10",L"日本語",L"Japanese"},{"txt_setting_gengo_11",L"English",L"English"},
    {"txt_setting_gengo_12",L"Français",L"French"},{"txt_setting_gengo_13",L"Italiano",L"Italian"},
    {"txt_setting_gengo_14",L"Deutsch",L"German"},{"txt_setting_gengo_15",L"Español",L"Spanish"},
    {"txt_setting_gengo_16",L"한국어",L"Korean"},{"txt_setting_gengo_19",L"日本語. 簡",L"Japanese. 簡"},
    {"txt_setting_gengo_20",L"繁體中文",L"Traditional Chinese"}
};
const LanguageLabel* DisplayedLanguage(const NativePane& pane) {
    for(const auto& label:languageLabels)if(pane.texture==label.texture)return &label;
    return nullptr;
}
const NativePane* FirstRunBackdrop(const std::vector<NativePane>& panes) {
    const NativePane* backdrop=nullptr;
    for(const auto& p:panes)if(p.alpha&&p.owner&&p.path=="Null_back/back_startsetting"&&p.texture=="back_startsetting") {
        if(backdrop)return nullptr;
        backdrop=&p;
    }
    return backdrop;
}
void ReadFirstRunSaveNotice(const std::vector<NativePane>& panes,const NativeDialogReceipt& dialog,ScreenSnapshot& screen) {
    // This first-run notification is timed. Its CCommonDialog stays in the
    // opening state while its own exact body becomes visible and then closes.
    if(dialog.state!=1||dialog.kind!=0||dialog.phase!=0xD||dialog.timed!=0||
        !dialog.fresh||!dialog.epoch||!dialog.body||!FirstRunBackdrop(panes))return;
    for(const auto& p:panes)if(p.pointer==dialog.body&&p.owner==dialog.owner&&p.textPane&&p.alpha&&
        p.opaqueAncestors&&!(p.flags&0x40)&&p.path=="all/Txt_only/TextBox_9line"&&p.text==L"New user data created.") {
        screen.title=L"Message";
        screen.help=p.text;
        screen.initialSettleMs=0;
        screen.items.push_back({p.pointer,p.text,true,false});
        break;
    }
}
ScreenSnapshot FirstRunSetupScreen(const std::vector<NativePane>& panes) {
    const auto* backdrop=FirstRunBackdrop(panes);
    if(!backdrop)return {};

    const NativePane* question=nullptr,*instructions=nullptr;
    for(const auto& p:panes)if(p.alpha&&p.owner==backdrop->owner&&p.context==backdrop->context&&p.root&&!p.text.empty()) {
        if(p.path=="Null_naiyou_all/Null_confirm/base_confirm_kakunin/TextBox_confirm_kakunin")question=&p;
        if(p.path=="Null_naiyou_all/TextBox_info")instructions=&p;
    }
    const auto* prompt=question?question:instructions;
    if(!prompt)return {};
    const auto find=[&](const std::string& path)->const NativePane* {
        for(const auto& p:panes)if(p.alpha&&p.owner==prompt->owner&&p.root==prompt->root&&
            p.context==prompt->context&&p.path==path)return &p;
        return nullptr;
    };

    ScreenSnapshot screen;
    screen.id=prompt->pointer;
    screen.title=prompt->text;
    screen.help=prompt->text;
    screen.modal=true;
    screen.initialSettleMs=320;
    if(question) {
        const std::string values="Null_naiyou_all/Null_confirm/Null_confirm_naiyou/";
        for(const char* setting:{"gengo","voice"}) {
            const auto* label=find(values+"TextBox_confirm_"+setting);
            if(!label||label->text.empty())continue;
            const auto* image=find(values+"txt_confirm_"+setting);
            const auto* language=image?DisplayedLanguage(*image):nullptr;
            std::wstring words=label->text;
            AddHelp(words,language?language->english:L"Language unavailable");
            screen.items.push_back({label->pointer,std::move(words),true,false});
        }
    }

    const std::string choices=question?"Null_naiyou_all/Null_confirm/Null_confirm_couror/Null_koumoku_":
        "Null_naiyou_all/Null_choise_all/Null_koumoku_";
    const auto firstChoice=screen.items.size();
    std::size_t focus=0;
    unsigned cursors=0;
    for(int i=question?8:0;i<(question?10:8);++i) {
        const auto slot="0"+std::to_string(i);
        const auto rowPath=choices+slot+"/";
        const auto* row=find(rowPath+(question?"TextBox_choise_":"txt_setting_gengo_")+slot);
        if(!row)continue;
        const auto* language=question?nullptr:DisplayedLanguage(*row);
        auto words=question?row->text:std::wstring(language?language->english:L"Language unavailable");
        if(words.empty())continue;

        // The cursor frame is drawn on the active row even while the hand animates.
        const auto cursorPath=rowPath+"Null_corsor_"+slot+"/";
        const auto* base=find(cursorPath+"base_cursor_"+slot);
        const auto* top=find(cursorPath+"cursor_top_"+slot);
        if((base&&base->texture=="base_cursor")||(top&&top->texture=="cursor_top")) {
            focus=screen.items.size();
            ++cursors;
        }
        // Read Screen can retrieve the language list in display order. The
        // automatic prompt reads the current choice and the native controls.
        screen.items.push_back({row->pointer,std::move(words),true,false,false,false,!question});
    }
    if(cursors==1)screen.items[focus].focused=true;
    else if(screen.items.size()!=firstChoice||question)
        screen.items.push_back({prompt->pointer,L"Selection unavailable",true,true});
    screen=WithControls(panes,std::move(screen),true);
    // The autosave text stays painted behind the timed save confirmation.
    if(screen.items.empty()) {screen.title.clear();screen.help.clear();}
    return screen;
}
int ModeIndex(const NativePane& pane,bool& selected) {
    bool carousel=pane.path=="Null_ALL/Null_anime/txt_mode_dummy";
    if(!carousel) {
        bool normal=StartsWith(pane.path,"Null_mode_anime/")||
            StartsWith(pane.path,"Null_mode_normal/Null_mode_anime/");
        bool focusPicture=pane.path=="Null_mode_select/Null_select/txt_mode_select";
        if(!focusPicture&&(!normal||!StartsWith(pane.name,"txt_mode_")))return -1;
    }
    for(int i=1;i<23;++i)if(*modeLabels[i]) {
        auto base=std::string("txt_mode_")+(i<10?"0":"")+std::to_string(i);
        if(pane.texture==base){selected=true;return i;}
        auto normal=base+"_normal";
        if(pane.texture==normal||pane.texture==normal.substr(0,16)){selected=false;return i;}
    }
    return -1;
}
ScreenSnapshot ModeScreen(const std::vector<NativePane>& panes) {
    ScreenSnapshot result;result.title=L"Main menu";
    std::array<const NativePane*,23> rows{};const NativePane* focus=nullptr;int focusIndex=-1;
    for(const auto& pane:panes)if(pane.alpha) {
        bool selected=false;int i=ModeIndex(pane,selected);if(i<0)continue;
        if(pane.path=="Null_ALL/Null_anime/txt_mode_dummy")result.title=L"Mode Selection";
        if(!rows[i]||pane.lastSeen>rows[i]->lastSeen)rows[i]=&pane;
        if(selected&&(!focus||pane.lastSeen>focus->lastSeen||
            (pane.lastSeen==focus->lastSeen&&pane.alpha>focus->alpha))){focus=&pane;focusIndex=i;}
        if(!result.id)result.id=pane.owner?pane.owner:pane.root;
    }
    // Normal and selected images animate independently but represent the same
    // logical choice. Keep that identity stable while the two panes swap.
    for(size_t i=1;i<rows.size();++i)if(rows[i])result.items.push_back({result.id+i,modeLabels[i],true,static_cast<int>(i)==focusIndex});
    // The visible English header was verified against the live Offline Modes
    // screen, rather than inferred from the internal "offlinebattle" name.
    if(result.title==L"Main menu")for(const auto& pane:panes)if(pane.alpha&&pane.path=="header/hdr_txt") {
        if(pane.texture=="hdr_txt_offlinebattle")result.title=L"Offline Modes";
        if(pane.texture=="hdr_txt_tutorial")result.title=L"Tutorial";
    }
    for(const auto& pane:panes)if(pane.alpha&&
        (pane.name=="TextBox_mode_info"||pane.path=="Null_ALL/Null_info/TextBox_menu_info")&&!pane.text.empty()) {
        result.help=pane.text;result.items.push_back({pane.pointer,pane.text,true,false});break;
    }
    return result;
}
int TutorialRow(const NativePane& pane) {
    const std::string prefix="TextBox_menu_";
    if(pane.name.size()!=prefix.size()+4||pane.name.compare(0,prefix.size(),prefix))return -1;
    int row=0;
    for(size_t i=prefix.size();i<pane.name.size();++i) {
        if(pane.name[i]<'0'||pane.name[i]>'9')return -1;
        row=row*10+pane.name[i]-'0';
    }
    if(row>=14)return -1;
    const auto group=std::string("Null_menu/Null_menu_anime_l/Null_menu_")+pane.name.substr(prefix.size())+"/";
    return pane.path==group+pane.name?row:-1;
}
std::wstring TutorialText(const std::wstring& text) {
    const auto clean=CleanText(text);return clean==L"???"?L"Question marks":clean;
}
int MoveListRow(const NativePane& p) {
    constexpr const char* prefix="Txt_menu_chr_";
    if(p.name.size()!=17||!StartsWith(p.name,prefix))return -1;
    int row=0;for(size_t i=13;i<p.name.size();++i) {
        if(p.name[i]<'0'||p.name[i]>'9')return -1;
        row=row*10+p.name[i]-'0';
    }
    const auto group="Null_customize_menu/Null_menu_"+p.name.substr(13)+"/";
    return row<17&&p.path==group+p.name?row:-1;
}
bool MoveListPane(const NativePane& p) {
    return p.alpha&&p.tutorialKind==2&&p.tutorialOwner&&
        (p.owner?p.owner:p.root)==p.tutorialOwner;
}
ScreenSnapshot MoveListScreen(const std::vector<NativePane>& panes) {
    const NativePane* anchor=nullptr;
    for(const auto& p:panes)if(MoveListPane(p)&&(!anchor||p.lastSeen>anchor->lastSeen))anchor=&p;
    if(!anchor)return {};
    if(anchor->tutorialState>=0&&anchor->tutorialState!=3&&anchor->tutorialState!=5)return {};
    ScreenSnapshot result;result.id=anchor->tutorialOwner;result.title=L"Move Lists";
    result.modal=anchor->tutorialState==5;
    if(anchor->tutorialState<0) {
        result.items.push_back({result.id,L"Character selection unavailable",true,true});
        result.help=L"Move list text unavailable";result.items.push_back({result.id+1,result.help,true,false});return result;
    }
    std::array<const NativePane*,17> rows{};
    for(const auto& p:panes)if(MoveListPane(p)&&p.tutorialOwner==anchor->tutorialOwner&&
        p.tutorialState==anchor->tutorialState&&p.tutorialScroll==anchor->tutorialScroll&&
        p.tutorialRow==anchor->tutorialRow) {
        const int row=MoveListRow(p);
        if(row>=0&&(!rows[row]||p.lastSeen>rows[row]->lastSeen))rows[row]=&p;
    }
    bool focused=false;
    for(int i=0;i<17;++i)if(const auto* p=rows[i];p&&(!result.modal||i==anchor->tutorialRow)) {
        auto words=TutorialText(p->text);if(words.empty())words=L"Character name unavailable";
        words=(anchor->tutorialScroll>=0&&anchor->tutorialScroll<100?std::to_wstring(anchor->tutorialScroll+i+1):
            L"Visible row "+std::to_wstring(i+1))+L". "+words;
        if(p->tutorialEnabled==0)AddHelp(words,L"Greyed out");
        else if(p->tutorialEnabled!=1)AddHelp(words,L"Availability unavailable");
        result.items.push_back({p->pointer,words,true,!result.modal&&i==anchor->tutorialRow});
        focused|=i==anchor->tutorialRow;
    }
    if(!focused)result.items.push_back({result.id,L"Character selection unavailable",true,!result.modal});
    // The per-character preview is a masked scrolling layout. Its submitted
    // text alone does not establish which command rows reach the screen.
    result.help=L"Move list text unavailable";
    result.items.push_back({result.id+1,result.help,true,false});
    if(result.modal) {
        const auto binding=BindingGlyphName(anchor->tutorialReturnCode,anchor->tutorialReturnType,anchor->tutorialReturnVariant);
        const auto guide=binding.empty()?L"Keyboard or mouse Return binding unavailable":L"Keyboard or mouse Return: "+binding;
        result.items.push_back({result.id+2,guide,true,false});AddHelp(result.help,guide);
    }
    return result;
}
bool TutorialWindowPane(const NativePane& p) {
    return p.alpha&&(p.tutorialKind==0||p.tutorialKind==1)&&p.tutorialWindowOwner&&
        (p.owner?p.owner:p.root)==p.tutorialWindowOwner&&StartsWith(p.path,"Null_window_all/");
}
int TutorialPageNumber(const NativePane* p) {
    if(!p)return -1;const auto text=CleanText(p->text);
    if(text.empty()||text.size()>3)return -1;
    int value=0;for(auto c:text){if(c<L'0'||c>L'9')return -1;value=value*10+(c-L'0');}return value;
}
ScreenSnapshot FirstRunPlayerNameScreen(const std::vector<NativePane>& panes) {
    // On first Start the mode menu itself opens a C03 Player Name window.
    // This window has no System or Combat Tutorial controller receipt.
    if(!std::any_of(panes.begin(),panes.end(),[](const auto& p) {
        return p.alpha&&p.path=="header/hdr_txt"&&p.texture=="hdr_txt_mode_sele";
    }))return {};
    const NativePane* category=nullptr;
    for(const auto& p:panes)if(p.alpha&&p.owner&&p.root&&p.path=="Null_window_all/window_base_00/TextBox_category"&&
        p.text==L"Player Name") {
        if(category)return {};
        category=&p;
    }
    if(!category)return {};
    ScreenSnapshot screen;screen.id=category->owner;screen.modal=true;screen.initialSettleMs=240;
    const auto find=[&](const char* path)->const NativePane* {
        for(const auto& p:panes)if(p.alpha==255&&p.owner==category->owner&&p.root==category->root&&
            p.context==category->context&&p.path==path)return &p;
        return nullptr;
    };
    const auto* title=find("Null_window_all/TextBox_misson_title");
    const auto* body=find("Null_window_all/TextBox_sentence_outgame");
    const auto* number=find("Null_window_all/TextBox_slash/TextBox_elements");
    const int page=TutorialPageNumber(number);
    const int count=TutorialPageNumber(find("Null_window_all/TextBox_slash/TextBox_denominator"));
    if(category->alpha!=255||!title||title->text.empty()||!body||body->text.empty()||page<1||page>count||count!=3)return screen;

    screen.id+=static_cast<std::uintptr_t>(page);
    screen.title=category->text;
    screen.items.push_back({title->pointer,title->text,true,false});
    screen.items.push_back({number->pointer,L"Page "+std::to_wstring(page)+L" of "+std::to_wstring(count),true,false});
    screen.items.push_back({body->pointer,body->text,true,false});
    screen.help=body->text;
    if(const auto* caption=find("Null_window_all/TextBox_caption");caption&&!caption->text.empty()) {
        screen.items.push_back({caption->pointer,caption->text,true,false});
        AddHelp(screen.help,caption->text);
    }
    // The native writer updates the arrows with the displayed page bounds.
    if(page>1) {screen.items.push_back({screen.id+6,L"Previous page",true,false});AddHelp(screen.help,L"Previous page");}
    if(page<count) {screen.items.push_back({screen.id+7,L"Next page",true,false});AddHelp(screen.help,L"Next page");}
    return screen;
}
ScreenSnapshot TutorialWindowScreen(const std::vector<NativePane>& panes) {
    const NativePane* anchor=nullptr;
    for(const auto& p:panes)if(TutorialWindowPane(p)&&
        ((p.tutorialKind==0&&p.tutorialState==6)||(p.tutorialKind==1&&p.tutorialState==5))&&
        (!anchor||p.lastSeen>anchor->lastSeen))anchor=&p;
    // Opening/closing frames can still contain the previous page's text.
    if(!anchor||anchor->tutorialWindowState!=2||(anchor->tutorialKind==0&&!anchor->tutorialPageReady))return {};
    ScreenSnapshot result;result.id=anchor->tutorialWindowOwner;result.title=L"Tutorial";result.modal=true;result.initialSettleMs=240;
    auto find=[&](const char* path) {
        const NativePane* found=nullptr;
        for(const auto& p:panes)if(TutorialWindowPane(p)&&p.alpha==255&&p.path==path&&
            p.tutorialOwner==anchor->tutorialOwner&&p.tutorialKind==anchor->tutorialKind&&
            p.tutorialState==anchor->tutorialState&&p.tutorialWindowOwner==anchor->tutorialWindowOwner&&
            p.tutorialWindowState==anchor->tutorialWindowState&&p.tutorialPage==anchor->tutorialPage&&
            p.tutorialPageCount==anchor->tutorialPageCount&&p.tutorialWindowEpoch&&
            p.tutorialPageReady==anchor->tutorialPageReady&&
            p.tutorialWindowEpoch==anchor->tutorialWindowEpoch&&
            (!found||p.lastSeen>found->lastSeen))found=&p;
        return found;
    };
    const auto caption=find("Null_window_all/TextBox_caption");
    bool unresolvedControl=false;
    const auto words=caption?CleanText(caption->text,&unresolvedControl):std::wstring{};
    const auto controls=words.empty()||unresolvedControl?L"Navigation instructions unavailable":words;
    const auto binding=BindingGlyphName(anchor->tutorialReturnCode,anchor->tutorialReturnType,anchor->tutorialReturnVariant);
    const auto returnGuide=binding.empty()?L"Keyboard or mouse Return binding unavailable":L"Keyboard or mouse Return: "+binding;
    const int page=TutorialPageNumber(find("Null_window_all/TextBox_slash/TextBox_elements"));
    const int count=TutorialPageNumber(find("Null_window_all/TextBox_slash/TextBox_denominator"));
    // Match the displayed counter to the post-update controller receipt before
    // pairing titles/sentences with a page. A pending write is not a new page.
    if(count<1||count>100||page<1||page>count||anchor->tutorialPage<0||anchor->tutorialPage>=100||
        page!=anchor->tutorialPage+1||count!=anchor->tutorialPageCount) {
        result.items.push_back({result.id,L"Tutorial page unavailable",true,false});
        result.items.push_back({result.id+1,controls,true,false});result.help=controls;
        result.items.push_back({result.id+9,returnGuide,true,false});AddHelp(result.help,returnGuide);return result;
    }
    // Each verified opening/page gets one entry reading, even if a brief
    // closing gap is debounced. The validated page range fits in seven bits.
    // Caption changes within that same opening/page use only text deltas.
    const auto pageOccurrence=anchor->tutorialWindowEpoch*128u+static_cast<std::uint64_t>(page-1);
    result.id^=static_cast<std::uintptr_t>(pageOccurrence*0x9E3779B97F4A7C15ULL);
    if(!result.id)result.id=anchor->tutorialWindowOwner;
    const auto category=find("Null_window_all/window_base_00/TextBox_category");
    const auto categoryTitle=find("Null_window_all/TextBox_misson_title");
    const auto pageTitle=find("Null_window_all/TextBox_txt_title");
    const auto title=categoryTitle?categoryTitle:pageTitle;
    if(categoryTitle||category) {
        const auto categoryWords=category?CleanText(category->text):std::wstring{};
        result.items.push_back({category?category->pointer:result.id+8,
            categoryWords.empty()?L"Topic title unavailable":categoryWords,true,false});
    }
    const auto titleWords=title?CleanText(title->text):std::wstring{};
    result.items.push_back({title?title->pointer:result.id+2,titleWords.empty()?L"Page title unavailable":titleWords,true,false});
    result.items.push_back({result.id+3,L"Page "+std::to_wstring(page)+L" of "+std::to_wstring(count),true,false});
    const auto body=find(anchor->tutorialKind==0?"Null_window_all/TextBox_sentence":"Null_window_all/TextBox_sentence_outgame");
    bool unresolvedSentence=false;
    const auto bodyWords=body?CleanText(body->text,&unresolvedSentence):std::wstring{};
    const auto explanation=bodyWords.empty()||unresolvedSentence?L"Explanation unavailable":bodyWords;
    result.items.push_back({body?body->pointer:result.id+4,explanation,true,false});
    const auto illustration=find("Null_window_all/temporary_image");
    // Both captures require the same proven geometry; description tables
    // remain separate so a wrong-kind binding cannot inherit another page.
    auto imageWords=illustration?DescribeTutorialIllustration(illustration->tutorialIllustrationTexture,anchor->tutorialKind):std::wstring{};
    if(imageWords.empty())imageWords=L"Illustration description unavailable";
    if(illustration)result.items.push_back({illustration->pointer,imageWords,true,false});
    result.items.push_back({caption?caption->pointer:result.id+5,controls,true,false});
    AddHelp(result.help,explanation);
    if(illustration)AddHelp(result.help,imageWords);
    AddHelp(result.help,controls);
    result.items.push_back({result.id+9,returnGuide,true,false});AddHelp(result.help,returnGuide);
    // 9D4A90 shows left/right arrows exactly from these displayed page bounds.
    // Their availability stays stable while the arrow images animate.
    if(page>1){result.items.push_back({result.id+6,L"Previous page",true,false});AddHelp(result.help,L"Previous page");}
    if(page<count){result.items.push_back({result.id+7,L"Next page",true,false});AddHelp(result.help,L"Next page");}
    return result;
}
ScreenSnapshot MissingTutorialWindow(const std::vector<NativePane>& panes) {
    // C03's exact sentence + title + displayed-counter structure identifies a
    // drawn instruction window even if its controller receipt was lost. This
    // quarantine reads none of its unvalidated page text, images or controls.
    for(const auto& body:panes)if(body.alpha&&
        (body.path=="Null_window_all/TextBox_sentence"||body.path=="Null_window_all/TextBox_sentence_outgame")) {
        const auto owner=body.owner?body.owner:body.root;if(!owner)continue;
        bool title=false,page=false,count=false;
        for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==owner) {
            title|=p.path=="Null_window_all/TextBox_misson_title"||p.path=="Null_window_all/TextBox_txt_title";
            page|=p.path=="Null_window_all/TextBox_slash/TextBox_elements";
            count|=p.path=="Null_window_all/TextBox_slash/TextBox_denominator";
        }
        if(title&&page&&count) {
            ScreenSnapshot result;result.id=owner;result.title=L"Tutorial";result.modal=true;result.initialSettleMs=240;
            result.items.push_back({owner,L"Tutorial page unavailable",true,false});
            result.help=L"Tutorial page unavailable";return result;
        }
    }
    return {};
}
ScreenSnapshot TutorialScreen(const std::vector<NativePane>& panes) {
    const NativePane* anchor=nullptr;
    auto linked=[](const NativePane& p){return p.tutorialOwner&&(p.owner?p.owner:p.root)==p.tutorialOwner&&p.tutorialState>=0;};
    for(const auto& p:panes)if(p.alpha&&TutorialRow(p)>=0&&
        (!anchor||(linked(p)&&!linked(*anchor))||(linked(p)==linked(*anchor)&&p.lastSeen>anchor->lastSeen)))anchor=&p;
    if(!anchor)return {};
    ScreenSnapshot result;result.id=anchor->owner?anchor->owner:anchor->root;result.title=L"Tutorial";
    const bool native=anchor->tutorialOwner==result.id&&anchor->tutorialState>=0;
    // Combat 63E940 accepts category input in E and lesson input in 10.
    // System 088FA0 has its own state 3 list and scrollable visible slots.
    // All other states animate/relink panes whose labels can be old.
    if(native&&((anchor->tutorialKind==0&&anchor->tutorialState!=0xE&&anchor->tutorialState!=0x10)||
        (anchor->tutorialKind==1&&anchor->tutorialState!=3)||anchor->tutorialKind<0||anchor->tutorialKind>1))return {};
    if(native&&anchor->tutorialKind==0&&anchor->tutorialState==0x10&&
        (anchor->tutorialCategory<0||anchor->tutorialCategory>=3))return {};
    const int focus=native?anchor->tutorialRow:-1;
    const int scroll=native?(anchor->tutorialKind==1?anchor->tutorialScroll:0):-1;
    std::array<const NativePane*,14> rows{};const NativePane* help=nullptr;
    for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==result.id) {
        const int row=TutorialRow(p);if(row>=0&&(!rows[row]||p.lastSeen>rows[row]->lastSeen))rows[row]=&p;
        const auto helpPath=native&&anchor->tutorialKind==0&&anchor->tutorialState==0x10?"Null_mog_info/TextBox_mog_info_2":"Null_mog_info/TextBox_mog_info_1";
        if(p.path==helpPath)help=&p;
    }
    bool selected=false;
    for(int i=0;i<14;++i)if(const auto* p=rows[i]) {
        auto words=TutorialText(p->text);if(words.empty())words=L"Topic title unavailable";
        if(native&&anchor->tutorialKind==0&&anchor->tutorialState==0x10) {
            auto number=std::to_string(i);number=std::string(4-number.size(),'0')+number;
            const auto badgePath="Null_menu/Null_menu_anime_l/Null_menu_"+number+
                "/Null_clear_"+number+"/TextBox_clear_"+number;
            int badges=0,ready=0;
            for(const auto& badge:panes)if(badge.alpha==255&&(badge.owner?badge.owner:badge.root)==result.id&&badge.path==badgePath) {
                ++badges;
                if(badge.tutorialClearedRow==i&&badge.tutorialOwner==result.id&&badge.tutorialKind==0&&
                    badge.tutorialState==0x10&&badge.tutorialCategory==anchor->tutorialCategory&&
                    badge.texture=="txt_cleared"&&!(badge.flags&0x40)&&p->tutorialOwner==result.id&&
                    p->tutorialKind==0&&p->tutorialState==0x10&&p->tutorialCategory==anchor->tutorialCategory)++ready;
            }
            if(badges)AddHelp(words,badges==1&&ready==1?L"Cleared":L"Completion status unavailable");
        }
        // ReadScreen deduplicates repeated captions. Number list rows so each
        // visible ??? entry remains distinct, with its ordinary list position.
        words=(scroll>=0&&scroll<100?std::to_wstring(scroll+i+1):L"Visible row "+std::to_wstring(i+1))+L". "+words;
        result.items.push_back({p->pointer,words,true,i==focus});selected|=i==focus;
    }
    if(!selected)result.items.push_back({result.id,L"Tutorial selection unavailable",true,true});
    result.help=help?TutorialText(help->text):L"Tutorial explanation unavailable";
    if(result.help.empty())result.help=L"Tutorial explanation unavailable";
    result.items.push_back({help?help->pointer:result.id+1,result.help,true,false});
    return result;
}
ScreenSnapshot OptionsScreen(const std::vector<NativePane>& panes) {
    ScreenSnapshot result;result.title=L"Options";
    const NativePane* anchor=nullptr;
    for(const auto& p:panes)if(p.alpha&&p.path=="Null_option/Null_tab/Null_tab_txt/TextBox_tab_01"&&
        (!anchor||p.lastSeen>anchor->lastSeen))anchor=&p;
    if(!anchor)return result;
    result.id=anchor->owner?anchor->owner:anchor->root;
    const bool native=anchor->optionsMainOwner==result.id&&anchor->optionsTab>=0&&anchor->optionsTab<10&&anchor->optionsState>=0;
    // Opening/tab-change panes may still contain the previous page's words.
    if(native&&anchor->optionsState!=4&&anchor->optionsState!=0xB)return {};
    std::array<const NativePane*,100> labels{},values{},tabs{};
    const NativePane* rowCursor=nullptr,*help=nullptr;
    int row=native?anchor->optionsRow:-1;int brightestRow=0;
    for(const auto& pane:panes)if(pane.alpha&&(pane.owner?pane.owner:pane.root)==result.id&&StartsWith(pane.path,"Null_option/")) {
        int i=NumberSuffix(pane.name,"TextBox_item_");
        if(i>=0&&!pane.text.empty()){labels[i]=&pane;brightestRow=std::max(brightestRow,static_cast<int>(pane.alpha));}
        i=NumberSuffix(pane.name,"TextBox_choise_");
        if(i<0)i=NumberSuffix(pane.name,"TextBox_num_guage_");
        if(i>=0&&!CleanText(pane.text).empty())values[i]=&pane;
        i=NumberSuffix(pane.name,"TextBox_tab_");if(i>=0&&!pane.text.empty())tabs[i]=&pane;
        i=NumberSuffix(pane.name,"hand_cursor_");
        if(i<0)i=NumberSuffix(pane.name,"base_cursor_");
        if(!native&&i>=0&&(!rowCursor||pane.lastSeen>rowCursor->lastSeen||
                (pane.lastSeen==rowCursor->lastSeen&&pane.alpha>rowCursor->alpha))) {rowCursor=&pane;row=i;}
        if(pane.name=="TextBox_info")help=&pane;
    }
    // 626E80 uses slots00/01/02 for previous/current/next, regardless of
    // which animation pane draws the tab highlight.
    if(tabs[1])result.title+=L". "+CleanText(tabs[1]->text);
    std::array<std::wstring,2> languageValues{};
    if(native&&anchor->optionsTab==9)for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==result.id) {
        const auto index=NumberSuffix(p.name,"txt_setting_gengo_");if(index<0||index>1)continue;
        // Original installed language images independently reviewed. Image19
        // literally reads Japanese plus a magenta simplified marker.
        if(const auto* l=DisplayedLanguage(p))languageValues[index]=l->native;
    }
    if(native&&anchor->optionsTab==4) {
        std::array<const NativePane*,14> actions{};std::array<const NativePane*,3> headers{};
        for(const auto& p:panes)if(p.alpha&&p.optionsMainOwner==result.id&&p.owner!=result.id) {
            int i=NumberSuffix(p.name,"TextBox_item_");
            if(i>=0&&i<14&&!CleanText(p.text).empty()&&p.optionsTab==4&&p.optionsScroll==anchor->optionsScroll)actions[i]=&p;
            for(int c=0;c<3;++c)if(p.name==std::string("TextBox_title_000")+std::to_string(c)&&!CleanText(p.text).empty())headers[c]=&p;
        }
        const bool capture=anchor->optionsState==0xB;if(capture)result.title+=L". Assign binding";
        for(int i=0;i<14;++i)if(const auto* p=actions[i])for(int c=0;c<3;++c) {
            const auto& binding=p->optionsBindings[c];
            bool unresolved=false;
            auto value=binding.known?CleanText(binding.text,&unresolved):L"Binding unavailable";
            if(binding.known&&value.empty())value=L"Unassigned";
            if(unresolved)value=L"Binding unavailable";
            const auto column=headers[c]?CleanText(headers[c]->text):L"Column "+std::to_wstring(c+1);
            auto words=CleanText(p->text)+L". "+column+L". "+value;
            const bool selected=anchor->optionsRow==anchor->optionsScroll+i&&anchor->optionsColumn==c;
            if(capture&&selected&&help)AddHelp(words,CleanText(help->text));
            result.items.push_back({binding.pointer?binding.pointer:p->pointer+c,words,true,selected});
        }
        if(result.items.empty())result.items.push_back({anchor->pointer,L"Keyboard bindings unavailable",true,false});
    } else for(size_t i=0;i<labels.size();++i)if(auto p=labels[i]) {
        auto text=CleanText(p->text);
        if(i<languageValues.size()&&!languageValues[i].empty())text+=L". "+languageValues[i];
        else text+=values[i]?L". "+CleanText(values[i]->text):L". Value unavailable";
        if(native&&p->optionsValueEnabled==0)text+=L". Disabled";
        else if(!native&&brightestRow>=250&&p->alpha<=128&&p->alphaStableSince&&
            p->lastSeen>=p->alphaStableSince&&p->lastSeen-p->alphaStableSince>=500)text+=L". Dimmed";
        result.items.push_back({p->pointer,text,true,static_cast<int>(i)==row});
    }
    if(native&&anchor->optionsTab==3) {
        std::vector<std::uintptr_t> diagramOwners;
        for(const auto& p:panes)if(p.alpha&&p.optionsMainOwner==result.id&&p.optionsTab==3&&
            std::find(diagramOwners.begin(),diagramOwners.end(),p.owner)==diagramOwners.end())diagramOwners.push_back(p.owner);
        for(auto owner:diagramOwners) {
            std::array<const NativePane*,8> buttons{},info{};const NativePane* summonLabel=nullptr,*summonButtons=nullptr,*chat=nullptr;
            for(const auto& p:panes)if(p.alpha&&p.owner==owner&&p.optionsMainOwner==result.id&&!CleanText(p.text).empty()) {
                int i=NumberSuffix(p.name,"TextBox_ctrl_btn_");if(i>=0&&i<8)buttons[i]=&p;
                i=NumberSuffix(p.name,"TextBox_ctrl_inf_");if(i>=0&&i<8)info[i]=&p;
                if(p.name=="TextBox_ctrl_smn_01")summonLabel=&p;
                if(p.name=="TextBox_ctrl_smn_02")summonButtons=&p;
                if(p.name=="TextBox_ctrl_chat_inf")chat=&p;
            }
            for(int i=0;i<8;++i)if(buttons[i]&&info[i])result.items.push_back({buttons[i]->pointer,CleanText(buttons[i]->text)+L". "+CleanText(info[i]->text),true,false});
            if(summonLabel&&summonButtons)result.items.push_back({summonButtons->pointer,CleanText(summonLabel->text)+L". "+CleanText(summonButtons->text),true,false});
            if(chat)result.items.push_back({chat->pointer,chat->text,true,false});
        }
    }
    if(help){result.help=help->text;result.items.push_back({help->pointer,help->text,true,false});}
    for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==result.id&&!p.text.empty()) {
        const wchar_t* action=nullptr;
        if(p.path=="Null_option/Null_tab/TextBox_tab_l1")action=L" Previous tab";
        if(p.path=="Null_option/Null_tab/TextBox_tab_r1")action=L" Next tab";
        if(action){const auto words=CleanText(p.text)+action;result.items.push_back({p.pointer,words,true,false});AddHelp(result.help,words);}
    }
    if(native&&anchor->optionsState==4) {
        result.optionsTab=anchor->optionsTab;
        const auto hint=result.optionsTab==0?L"Previous tab opens Accessibility.":
            result.optionsTab==9?L"Next tab opens Accessibility.":nullptr;
        if(hint){
            result.items.push_back({result.id+1,hint,true,false});
            AddHelp(result.help,hint);
        }
    }
    return result;
}
const wchar_t* RuleLabel(const std::string& texture) {
    // Image words verified on the original Sparring Match setup screen.
    if(texture=="txt_head_rules")return L"Format";
    if(texture=="txt_head_round")return L"Rounds";
    if(texture=="txt_head_time")return L"Length";
    if(texture=="txt_head_timeup")return L"Time-Up Ruling";
    return nullptr;
}
ScreenSnapshot RulesScreen(const std::vector<NativePane>& panes) {
    ScreenSnapshot result;
    if(!std::any_of(panes.begin(),panes.end(),[](const auto& pane){
        return pane.alpha&&pane.path=="header/hdr_txt"&&pane.texture=="hdr_txt_mode_freebtl";
    }))return result;
    const NativePane* title=nullptr,*cursor=nullptr;
    for(const auto& pane:panes)if(pane.alpha&&pane.path=="Null_menu/txt_title_rules"&&pane.texture=="txt_title_rules")title=&pane;
    if(!title)return result;
    const auto owner=title->owner?title->owner:title->root;
    for(const auto& pane:panes)if(pane.alpha&&(pane.owner?pane.owner:pane.root)==owner&&
        StartsWith(pane.path,"Null_menu/Null_menu_")&&StartsWith(pane.name,"hand_cursor_")&&
        (!cursor||pane.lastSeen>cursor->lastSeen||
        (pane.lastSeen==cursor->lastSeen&&pane.alpha>cursor->alpha)))cursor=&pane;
    std::vector<const NativePane*> rows;
    for(const auto& pane:panes)if(pane.alpha&&(pane.owner?pane.owner:pane.root)==owner&&
        StartsWith(pane.path,"Null_menu/Null_menu_")&&StartsWith(pane.name,"Txt_menu_")&&!pane.text.empty())rows.push_back(&pane);
    std::sort(rows.begin(),rows.end(),[](auto a,auto b){return a->path<b->path;});
    for(const auto* row:rows) {
        const auto parent=row->path.substr(0,row->path.find_last_of('/')+1);
        const wchar_t* label=nullptr;
        for(const auto& pane:panes)if(pane.alpha&&(pane.owner?pane.owner:pane.root)==owner&&
            pane.path.compare(0,parent.size(),parent)==0&&StartsWith(pane.name,"txt_head_")) {
            if(auto value=RuleLabel(pane.texture))label=value;
        }
        if(!label)continue;
        result.items.push_back({row->pointer,std::wstring(label)+L". "+CleanText(row->text),true,
            cursor&&cursor->path.compare(0,parent.size(),parent)==0});
    }
    if(result.items.empty())return {};
    result.id=owner;result.title=L"Sparring Match. Rules";
    for(const auto& pane:panes)if(pane.alpha&&pane.path=="message_window/mes_win_a/fnt_mes"&&!pane.text.empty()) {
        result.help=pane.text;result.items.push_back({pane.pointer,pane.text,true,false});break;
    }
    return result;
}
ScreenSnapshot RuleChoicesScreen(const std::vector<NativePane>& panes) {
    std::vector<const NativePane*> rows;const NativePane* cursor=nullptr;
    ScreenSnapshot result;
    for(const auto& pane:panes)if(pane.alpha&&StartsWith(pane.path,"Null_btlrule/Null_btlrule_menu/Null_menu_")&&
        StartsWith(pane.name,"Txt_rule_")&&!pane.text.empty())rows.push_back(&pane);
    if(rows.empty())return result;
    std::sort(rows.begin(),rows.end(),[](auto a,auto b){return a->path<b->path;});
    result.id=rows.front()->owner?rows.front()->owner:rows.front()->root;
    result.title=L"Rule choices";result.modal=true;
    // Identify this verified panel from its own displayed alternatives. The
    // underlying Rules hand blinks and cannot provide a stable popup title.
    const std::array<std::wstring,3> roundsChoices={L"Single Match",L"Best of 3",L"Best of 5"};
    if(rows.size()==roundsChoices.size()&&std::all_of(roundsChoices.begin(),roundsChoices.end(),[&](const auto& text){
        return std::any_of(rows.begin(),rows.end(),[&](const auto* row){
            return (row->owner?row->owner:row->root)==result.id&&CleanText(row->text)==text;
        });
    }))result.title=L"Rounds";
    for(const auto& pane:panes)if(pane.alpha&&(pane.owner?pane.owner:pane.root)==result.id&&
        StartsWith(pane.path,"Null_btlrule/Null_btlrule_menu/Null_menu_")&&StartsWith(pane.name,"hand_cursor_")&&
        (!cursor||pane.lastSeen>cursor->lastSeen||(pane.lastSeen==cursor->lastSeen&&pane.alpha>cursor->alpha)))cursor=&pane;
    for(const auto* row:rows)if((row->owner?row->owner:row->root)==result.id) {
        const auto parent=row->path.substr(0,row->path.find_last_of('/')+1);
        result.items.push_back({row->pointer,row->text,true,cursor&&cursor->path.compare(0,parent.size(),parent)==0});
    }
    for(const auto& pane:panes)if(pane.alpha&&(pane.owner?pane.owner:pane.root)==result.id&&
        pane.path=="Null_btlrule/Null_rurle_info/Txt_info"&&!pane.text.empty()) {
        result.help=pane.text;result.items.push_back({pane.pointer,pane.text,true,false});
    }
    return result;
}
const wchar_t* ParticipantLabel(const std::string& texture,int& order) {
    // Words and order verified on the actual player-card setup screen.
    constexpr const char* textures[]={"txt_head_character","txt_head_hp","txt_head_skillset","txt_head_skinset","txt_head_chat"};
    constexpr const wchar_t* labels[]={L"Character",L"HP Attack",L"EX Skills",L"Skin Set",L"Chat Messages"};
    for(int i=0;i<5;++i)if(texture==textures[i]){order=i;return labels[i];}
    return nullptr;
}
ScreenSnapshot ParticipantScreen(const std::vector<NativePane>& panes) {
    ScreenSnapshot result;
    if(!std::any_of(panes.begin(),panes.end(),[](const auto& p){return p.alpha&&p.path=="header/hdr_txt"&&p.texture=="hdr_txt_mode_freebtl";}))return result;
    const NativePane* card=nullptr;
    for(const auto& p:panes)if(p.alpha&&p.path=="Null_all/Null_window_anime_0004/Null_window_0004/txt_plate_0004")card=&p;
    if(!card)return result;
    int participant=0;for(int i=1;i<=6;++i)if(card->texture=="txt_plate_"+std::to_string(i))participant=i;
    if(!participant)return result;
    const auto owner=card->owner?card->owner:card->root;
    result.id=owner;result.title=L"Sparring Match. Participant "+std::to_wstring(participant);
    const NativePane* cursor=nullptr;
    for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==owner) {
        if(p.path=="Null_all/Null_window_anime_0004/Null_window_0004/com_plt_0004") {
            if(p.texture=="you_plt")result.title+=L". You";
            else if(p.texture=="com_plt")result.title+=L". Computer";
        }
        if(StartsWith(p.path,"Null_menu/Null_menu_")&&StartsWith(p.name,"hand_cursor_")&&
            (!cursor||p.lastSeen>cursor->lastSeen||(p.lastSeen==cursor->lastSeen&&p.alpha>cursor->alpha)))cursor=&p;
    }
    struct Row {const NativePane* pane;std::wstring text;int order;};std::vector<Row> rows;
    for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==owner&&
        StartsWith(p.path,"Null_menu/Null_menu_")&&StartsWith(p.name,"Txt_menu_")&&!p.text.empty()) {
        const auto parent=p.path.substr(0,p.path.find_last_of('/')+1);
        int order=100;const wchar_t* label=nullptr;
        for(const auto& other:panes)if(other.alpha&&(other.owner?other.owner:other.root)==owner&&
            StartsWith(other.name,"txt_head_")&&other.path.compare(0,parent.size(),parent)==0) {
            if(auto name=ParticipantLabel(other.texture,order))label=name;
        }
        std::wstring text=label?std::wstring(label)+L". ":L"";text+=CleanText(p.text);
        for(const auto& other:panes)if(other.alpha&&(other.owner?other.owner:other.root)==owner&&
            StartsWith(other.name,"TextBox_set2_")&&other.path.compare(0,parent.size(),parent)==0&&!other.text.empty())AddHelp(text,CleanText(other.text));
        rows.push_back({&p,std::move(text),order});
    }
    if(rows.empty())return {};
    std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.order==b.order?a.pane->path<b.pane->path:a.order<b.order;});
    for(const auto& row:rows) {
        const auto parent=row.pane->path.substr(0,row.pane->path.find_last_of('/')+1);
        result.items.push_back({row.pane->pointer,row.text,true,cursor&&cursor->path.compare(0,parent.size(),parent)==0});
    }
    for(const auto& p:panes)if(p.alpha&&p.path=="message_window/mes_win_a/fnt_mes"&&!p.text.empty()) {
        result.help=p.text;result.items.push_back({p.pointer,p.text,true,false});break;
    }
    return result;
}
ScreenSnapshot CharacterChoicesScreen(const std::vector<NativePane>& panes) {
    constexpr const char* prefix="Null_all/Null_position/Null_customize_menu/Null_menu_";
    std::vector<const NativePane*> rows;const NativePane* cursor=nullptr;
    for(const auto& p:panes)if(p.alpha&&StartsWith(p.path,prefix)&&StartsWith(p.name,"Txt_menu_chr_")&&!p.text.empty())rows.push_back(&p);
    if(rows.empty())return {};
    for(const auto& p:panes)if(p.alpha&&StartsWith(p.path,prefix)&&StartsWith(p.name,"hand_cursor_")&&
        std::any_of(rows.begin(),rows.end(),[&](const auto* row){
            const auto parent=row->path.substr(0,row->path.find_last_of('/')+1);
            return (row->owner?row->owner:row->root)==(p.owner?p.owner:p.root)&&p.path.compare(0,parent.size(),parent)==0;
        })&&(!cursor||p.lastSeen>cursor->lastSeen||(p.lastSeen==cursor->lastSeen&&p.alpha>cursor->alpha)))cursor=&p;
    const auto owner=cursor?(cursor->owner?cursor->owner:cursor->root):(rows.front()->owner?rows.front()->owner:rows.front()->root);
    ScreenSnapshot result;result.id=owner;result.title=L"Character";result.modal=true;
    std::sort(rows.begin(),rows.end(),[](auto a,auto b){return a->path<b->path;});
    for(const auto* row:rows)if((row->owner?row->owner:row->root)==owner) {
        const auto parent=row->path.substr(0,row->path.find_last_of('/')+1);
        auto text=CleanText(row->text);
        if(std::any_of(panes.begin(),panes.end(),[&](const auto& p){return p.alpha&&(p.owner?p.owner:p.root)==owner&&
            p.path.compare(0,parent.size(),parent)==0&&StartsWith(p.name,"icon_lock_")&&p.texture=="icon_lock";}))text+=L". Locked";
        result.items.push_back({row->pointer,text,true,cursor&&cursor->path.compare(0,parent.size(),parent)==0});
    }
    return result;
}
ScreenSnapshot StageScreen(const std::vector<NativePane>& panes) {
    if(!std::any_of(panes.begin(),panes.end(),[](const auto& p){return p.alpha&&
        p.path=="header/hdr_txt"&&p.texture=="hdr_txt_stage_sele";}))return {};
    const NativePane* name=nullptr;
    for(const auto& p:panes)if(p.alpha&&p.path=="Null_stage_info/chr_inf_plt/fnt_stg_l"&&
        (!name||p.lastSeen>name->lastSeen||(p.lastSeen==name->lastSeen&&p.alpha>name->alpha)))name=&p;
    if(!name)return {};
    // English words verified from A14_Stage_00_EN_US.ext.kslt pixels. The large
    // info label follows the actual selected stage, including grid scrolling.
    constexpr TitleLabel labels[]={
        {"fnt_stg_l_S01_00",L"Cornelia"},{"fnt_stg_l_S02_00",L"Pandaemonium"},
        {"fnt_stg_l_S03_00",L"The Floating Continent"},{"fnt_stg_l_S04_00",L"Lunar Subterrane"},
        {"fnt_stg_l_S05_00",L"Interdimensional Rift"},{"fnt_stg_l_S06_00",L"Narshe Outskirts"},
        {"fnt_stg_l_S07_00",L"Midgar"},{"fnt_stg_l_S08_00",L"The Promised Meadow"},
        {"fnt_stg_l_S09_00",L"Alexandria"},{"fnt_stg_l_S10_00",L"Besaid Island"},
        {"fnt_stg_l_S11_00",L"Stellar Fulcrum"},{"fnt_stg_l_S12_00",L"Royal City of Rabanastre"},
        {"fnt_stg_l_S13_00",L"Eden"},{"fnt_stg_l_S14_00",L"Porta Decumana"},
        {"fnt_stg_l_S15_00",L"Insomnia"},{"fnt_stg_l_S30_00",L"Akademeia Fountain Courtyard"},
        {"fnt_stg_l_S31_00",L"Orbonne Monastery"},{"fnt_stg_l_SMDIM_00",L"The Final Battlefield"},
        {"fnt_stg_l_random",L"Question marks"}
    };
    std::wstring label=L"Stage name unavailable";
    for(const auto& entry:labels)if(name->texture==entry.path){label=entry.text;break;}
    ScreenSnapshot result;result.id=name->owner?name->owner:name->root;result.title=L"Stage Selection";
    constexpr TitleLabel gauges[]={
        {"Null_stage_info/chr_inf_plt/Null_info_guage_width/guage_stg_00",L"Size"},
        {"Null_stage_info/chr_inf_plt/Null_info_guage_hight/guage_stg_01",L"Verticality"}
    };
    for(const auto& gauge:gauges)for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==result.id&&
        p.path==gauge.path&&p.texture=="guage_stg") {
        std::wstring value=gauge.text;
        if(p.valueSourceTexture==name->texture&&p.displayedValue>=0&&p.displayedValue<=5)
            value+=L" "+std::to_wstring(p.displayedValue)+L" of 5";
        else value+=L" unavailable";
        AddHelp(label,value);break;
    }
    result.items.push_back({name->pointer,label,true,true});
    for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==result.id&&
        p.path=="Null_stage_info/chr_inf_plt/TextBox_stg_dtl"&&!p.text.empty()) {
        result.items.push_back({p.pointer,p.text,true,false});AddHelp(result.help,p.text);break;
    }
    for(const auto& p:panes)if(p.alpha&&p.path=="message_window/mes_win_a/fnt_mes"&&!p.text.empty()) {
        AddHelp(result.help,p.text);break;
    }
    return result;
}
const wchar_t* CharacterImageName(const std::string& texture) {
    // D00_ICON_character_EN_US.ext.kslt: every entry checked against its pixels.
    constexpr TitleLabel labels[]={
        {"txt_chr_name_p_dlc100",L"Zenos yae Galvus"},{"txt_chr_name_p_dlc110",L"Tifa Lockhart"},
        {"txt_chr_name_p_dlc120",L"Gabranth"},{"txt_chr_name_p_dlc130",L"Ardyn Izunia"},
        {"txt_chr_name_p_eht100",L"Squall Leonhart"},{"txt_chr_name_p_eht110",L"Rinoa Heartilly"},
        {"txt_chr_name_p_eht200",L"Ultimecia"},{"txt_chr_name_p_ele100",L"Shantotto"},
        {"txt_chr_name_p_ele200",L"Kam'lanaut"},{"txt_chr_name_p_fit100",L"Noctis Lucis Caelum"},
        {"txt_chr_name_p_fiv100",L"Bartz Klauser"},{"txt_chr_name_p_fiv200",L"Exdeath"},
        {"txt_chr_name_p_for100",L"Cecil Harvey"},{"txt_chr_name_p_for110",L"Kain Highwind"},
        {"txt_chr_name_p_for200",L"Golbez"},{"txt_chr_name_p_fot100",L"Y'shtola"},
        {"txt_chr_name_p_nin100",L"Zidane Tribal"},{"txt_chr_name_p_nin200",L"Kuja"},
        {"txt_chr_name_p_omakase",L"Recommended"},{"txt_chr_name_p_one100",L"Warrior of Light"},
        {"txt_chr_name_p_one200",L"Garland"},{"txt_chr_name_p_random",L"Question marks"},
        {"txt_chr_name_p_sev100",L"Cloud Strife"},{"txt_chr_name_p_sev200",L"Sephiroth"},
        {"txt_chr_name_p_six100",L"Terra Branford"},{"txt_chr_name_p_six110",L"Locke Cole"},
        {"txt_chr_name_p_six200",L"Kefka Palazzo"},{"txt_chr_name_p_tac100",L"Ramza Beoulve"},
        {"txt_chr_name_p_ten100",L"Tidus"},{"txt_chr_name_p_ten110",L"Yuna"},
        {"txt_chr_name_p_ten200",L"Jecht"},{"txt_chr_name_p_thr100",L"Onion Knight"},
        {"txt_chr_name_p_thr200",L"Cloud of Darkness"},{"txt_chr_name_p_tht100",L"Lightning"},
        {"txt_chr_name_p_tht200",L"Snow Villiers"},{"txt_chr_name_p_twe100",L"Vaan"},
        {"txt_chr_name_p_twe200",L"Vayne Carudas Solidor"},{"txt_chr_name_p_two100",L"Firion"},
        {"txt_chr_name_p_two200",L"Emperor"},{"txt_chr_name_p_zer100",L"Ace"}
    };
    for(const auto& label:labels)if(texture==label.path)return label.text;
    return L"Character name unavailable";
}
std::wstring RankImageName(const std::string& texture) {
    // Reviewed all 54 P_D00_ICON_class_cs_EN_US rank images. The last
    // six Ultima textures continue at 076, rather than a new decade.
    if(texture.size()!=11||texture.compare(0,8,"O_class_")!=0)return L"Rank unavailable";
    int number=0;for(size_t i=8;i<11;++i) {
        if(texture[i]<'0'||texture[i]>'9')return L"Rank unavailable";
        number=number*10+texture[i]-'0';
    }
    constexpr const wchar_t* tiers[]={L"Bronze",L"Silver",L"Gold",L"Platinum",L"Mythril",L"Diamond",L"Adamant",L"Crystal",L"Ultima"};
    int tier=number/10,division=number%10;
    if(number>=76&&number<=81){tier=8;division=number-76;}
    if(tier>8||division>5||number>81)return L"Rank unavailable";
    std::wstring text=L"Rank ";text+=tiers[tier];
    if(division){text+=L" ";text+=static_cast<wchar_t>(L'F'-division);}
    return text;
}
const wchar_t* CharacterTypeImageName(const std::string& texture) {
    // A07_Charaselect_02_EN_US.ext.kslt: independently inspected type images.
    constexpr TitleLabel labels[]={
        {"txt_typ_00",L"Type: Marksman"},{"txt_typ_01",L"Type: Vanguard"},
        {"txt_typ_02",L"Type: Assassin"},{"txt_typ_03",L"Type: Specialist"}
    };
    for(const auto& label:labels)if(texture==label.path)return label.text;
    return L"Character type unavailable";
}
ScreenSnapshot CharacterSelectionScreen(const std::vector<NativePane>& panes) {
    const NativePane* header=nullptr;
    for(const auto& p:panes)if(p.alpha&&p.path=="header/hdr_txt"&&p.texture=="hdr_txt_chr_sele"&&
        (!header||p.lastSeen>header->lastSeen))header=&p;
    if(!header)return {};
    ScreenSnapshot result;result.id=header->owner?header->owner:header->root;
    result.title=L"Character Selection";result.initialSettleMs=240;
    if(header->alpha!=255)return result;
    const NativePane* name=nullptr;std::uintptr_t owner=0;bool ambiguous=false;
    for(const auto& p:panes)if(p.alpha==255&&p.path=="chara_info/chr_inf_plt/txt_chr_name") {
        const auto current=p.owner?p.owner:p.root;
        if(owner&&owner!=current)ambiguous=true;else owner=current;
        if(!name||p.lastSeen>name->lastSeen)name=&p;
    }
    if(!name||!owner||ambiguous) {
        result.items.push_back({result.id,L"Character selection unavailable",true,true});
        result.help=L"Character explanation unavailable";return result;
    }
    result.id=owner;
    auto find=[&](const char* path)->const NativePane* {
        const NativePane* found=nullptr;
        for(const auto& p:panes)if(p.alpha==255&&(p.owner?p.owner:p.root)==result.id&&p.path==path&&
            (!found||p.lastSeen>found->lastSeen))found=&p;
        return found;
    };
    std::wstring selection=CharacterImageName(name->texture);
    if(const auto* p=find("chara_info/chr_inf_plt/txt_typ"))AddHelp(selection,CharacterTypeImageName(p->texture));
    if(const auto* p=find("chara_info/chr_inf_plt/chr_lv_plt/fnt_chr_lv"))
        AddHelp(selection,L"Character level "+(CleanText(p->text).empty()?L"unavailable":CleanText(p->text)));
    if(const auto* p=find("chara_info/chr_inf_plt/chr_rnk_plt/class_00"))AddHelp(selection,RankImageName(p->texture));
    result.items.push_back({name->pointer,selection,true,true});
    if(const auto* p=find("chara_info/chr_inf_plt/fnt_chr_dtl")) {
        result.help=CleanText(p->text);
        if(!result.help.empty())result.items.push_back({p->pointer,result.help,true,false});
    }
    if(result.help.empty())result.help=L"Character explanation unavailable";
    return result;
}
ScreenSnapshot BattleSetScreen(const std::vector<NativePane>& panes) {
    const NativePane* header=nullptr;
    for(const auto& p:panes)if(p.alpha&&p.path=="header/hdr_txt"&&p.texture=="hdr_txt_btlset_sele"&&
        (!header||p.lastSeen>header->lastSeen))header=&p;
    if(!header)return {};
    ScreenSnapshot result;result.id=header->owner?header->owner:header->root;
    result.title=L"Battle Set Selection";result.initialSettleMs=240;
    if(header->alpha!=255)return result;
    const std::string prefix="Null_btlset/Null_list_all/Null_list_pos/";
    std::array<std::string,4> parents{},valuePaths{},labelPaths{};
    for(int i=0;i<4;++i) {
        const auto number="0"+std::to_string(i+1);
        parents[i]=prefix+"Null_choice/Null_choice_"+number+"/";
        valuePaths[i]=parents[i]+"Null_choice_set_"+number+"/TextBox_choice_"+number;
        labelPaths[i]=prefix+"Null_title/Null_title_"+number+"/base_koumoku_"+number+"/fnt_btlset_koumoku_"+number;
    }
    std::uintptr_t owner=0;bool ambiguous=false;
    for(const auto& p:panes)if(p.alpha==255&&std::find(valuePaths.begin(),valuePaths.end(),p.path)!=valuePaths.end()) {
        const auto current=p.owner?p.owner:p.root;
        if(owner&&owner!=current)ambiguous=true;else owner=current;
    }
    if(!owner||ambiguous) {
        result.items.push_back({result.id,L"Battle set selection unavailable",true,true});
        result.help=L"Battle set explanation unavailable";return result;
    }
    result.id=owner;
    auto find=[&](const std::string& path)->const NativePane* {
        const NativePane* found=nullptr;
        for(const auto& p:panes)if(p.alpha==255&&(p.owner?p.owner:p.root)==owner&&p.path==path&&
            (!found||p.lastSeen>found->lastSeen))found=&p;
        return found;
    };
    std::array<bool,4> cursors{};int cursorCount=0,focus=-1;
    for(int i=0;i<4;++i) {
        const auto number="0"+std::to_string(i+1),cursor=parents[i]+"Null_csr_"+number+"/";
        const auto* fill=find(cursor+"csr_choice_"+number);
        const auto* frame=find(cursor+"cursor_choice_frame_"+number);
        cursors[i]=(fill&&fill->texture=="cursor_choice")||(frame&&frame->texture=="cursor_choice_frame");
        if(cursors[i]){++cursorCount;focus=i;}
    }
    if(cursorCount!=1)focus=-1;
    // P_A29_Battleset_00_EN_US.ext.kslt labels were independently inspected.
    constexpr TitleLabel labels[]={
        {"fnt_btlset_hp",L"HP Attack"},{"fnt_btlset_ex",L"EX Skills"},
        {"fnt_btlset_skn",L"Skin Set"},{"fnt_btlset_btlchat",L"Chat Messages"}
    };
    for(int i=0;i<4;++i)if(const auto* value=find(valuePaths[i])) {
        std::wstring words=L"Battle set label unavailable";
        if(const auto* label=find(labelPaths[i]))for(const auto& known:labels)if(label->texture==known.path){words=known.text;break;}
        AddHelp(words,CleanText(value->text).empty()?L"Value unavailable":CleanText(value->text));
        if(i==1||i==2)for(int j=0;j<2;++j) {
            const auto contents=prefix+"Null_choice/Null_conents_0"+std::to_string(i-1)+
                (i==1?"/Null_skill_naiyou/TextBox_skill_0":"/Null_skin_naiyou/TextBox_skin_0")+std::to_string(j);
            if(const auto* detail=find(contents))AddHelp(words,CleanText(detail->text));
        }
        result.items.push_back({value->pointer,words,true,i==focus});
    }
    if(focus<0||!find(valuePaths[focus]))result.items.push_back({result.id,L"Battle set selection unavailable",true,true});
    std::vector<const NativePane*> help;
    for(const auto& p:panes)if(p.alpha==255&&(p.owner?p.owner:p.root)==owner&&
        StartsWith(p.path,"Null_btlset/Null_info/Null_info_pos/")&&StartsWith(p.name,"TextBox_info_")&&!CleanText(p.text).empty())help.push_back(&p);
    std::sort(help.begin(),help.end(),[](auto a,auto b){return a->path<b->path;});
    for(const auto* p:help){AddHelp(result.help,CleanText(p->text));result.items.push_back({p->pointer,p->text,true,false});}
    if(result.help.empty())result.help=L"Battle set explanation unavailable";
    return result;
}
const wchar_t* BriefingStageName(const std::string& texture) {
    // All 25 D00_ICON_stage_EN_US.ext.kslt stage-name images were reviewed.
    constexpr TitleLabel labels[]={
        {"txt_stg_name_S01_00",L"Cornelia"},{"txt_stg_name_S02_00",L"Pandaemonium"},
        {"txt_stg_name_S03_00",L"The Floating Continent"},{"txt_stg_name_S04_00",L"Lunar Subterrane"},
        {"txt_stg_name_S05_00",L"Interdimensional Rift"},{"txt_stg_name_S06_00",L"Narshe Outskirts"},
        {"txt_stg_name_S07_00",L"Midgar"},{"txt_stg_name_S08_00",L"The Promised Meadow"},
        {"txt_stg_name_S09_00",L"Alexandria"},{"txt_stg_name_S10_00",L"Besaid Island"},
        {"txt_stg_name_S11_00",L"Stellar Fulcrum"},{"txt_stg_name_S12_00",L"Royal City of Rabanastre"},
        {"txt_stg_name_S13_00",L"Eden"},{"txt_stg_name_S14_00",L"Porta Decumana"},
        {"txt_stg_name_S15_00",L"Insomnia"},{"txt_stg_name_S30_00",L"Akademeia Fountain Courtyard"},
        {"txt_stg_name_S31_00",L"Orbonne Monastery"},{"txt_stg_name_SMDIM_00",L"The Final Battlefield"},
        {"txt_stg_name_SMALE_00",L"Proving Grounds (Alexander)"},{"txt_stg_name_SMBAH_00",L"Proving Grounds (Bahamut)"},
        {"txt_stg_name_SMIFR_00",L"Proving Grounds (Ifrit)"},{"txt_stg_name_SMLEV_00",L"Proving Grounds (Leviathan)"},
        {"txt_stg_name_SMODI_00",L"Proving Grounds (Odin)"},{"txt_stg_name_SMRAM_00",L"Proving Grounds (Ramuh)"},
        {"txt_stg_name_SMSIV_00",L"Proving Grounds (Shiva)"}};
    for(const auto& label:labels)if(texture==label.path)return label.text;
    return L"name unavailable";
}
std::wstring BriefingHpText(const std::vector<NativePane>& panes,const NativePane& badge,
    const std::string& skills,const std::string& suffix,const std::wstring& card,BriefingHpHistory::Card* history) {
    const std::array paths={skills+"fnt_hp1_ani_"+suffix+"/fnt_hp_"+suffix,
        skills+"fnt_hp2_ani_"+suffix+"/fnt_hp2_"+suffix};
    std::array<std::wstring,2> drawn,attacks;
    bool unreadable=false;
    for(size_t i=0;i<paths.size();++i) {
        const NativePane* field=nullptr;
        for(const auto& p:panes)if(p.alpha&&p.owner==badge.owner&&p.root==badge.root&&p.context==badge.context&&p.path==paths[i]) {
            if(field&&field->pointer!=p.pointer){unreadable=true;field=nullptr;break;}
            field=&p;
        }
        if(!field)continue;
        drawn[i]=CleanText(field->text);
        if(drawn[i]==L"-")drawn[i]=L"Dash";
        if(field->alpha==255&&field->briefingOpaque) {
            attacks[i]=drawn[i];
            if(attacks[i].empty())unreadable=true;
        }
    }
    if(history) {
        if(unreadable)*history={};
        else {
            if(history->badge!=badge.pointer||history->owner!=badge.owner||history->root!=badge.root||history->identity!=card)
                *history={badge.pointer,badge.owner,badge.root,card,{}};
            // The two labels cycle on one card. Keep recent opaque draws
            // only while the same card is still drawing a matching HP label.
            constexpr std::uint64_t rotationMs=2500;
            for(size_t i=0;i<attacks.size();++i) {
                auto& seen=history->attacks[i];
                if(badge.lastSeen<seen.seen||badge.lastSeen-seen.seen>rotationMs)seen={};
                if(!drawn[i].empty()&&!seen.name.empty()&&drawn[i]!=seen.name)history->attacks={};
            }
            bool currentDraw=false;
            for(size_t i=0;i<attacks.size();++i) {
                auto& seen=history->attacks[i];
                if(!attacks[i].empty())seen={attacks[i],badge.lastSeen};
                if(!drawn[i].empty()&&drawn[i]==seen.name)currentDraw=true;
            }
            if(currentDraw)for(size_t i=0;i<attacks.size();++i)attacks[i]=history->attacks[i].name;
        }
    }
    std::wstring text;
    if(!attacks[0].empty())AddHelp(text,(attacks[1].empty()?L"HP Attack ":L"HP Attack 1 ")+attacks[0]);
    if(!attacks[1].empty())AddHelp(text,L"HP Attack 2 "+attacks[1]);
    return text.empty()?L"HP Attack unavailable":text;
}
ScreenSnapshot TutorialBriefingScreen(const std::vector<NativePane>& panes,BriefingHpHistory* hpHistory) {
    if(!std::any_of(panes.begin(),panes.end(),[](const auto& p){return p.alpha&&TutorialBriefingCardPath(p.path);}))return {};
    const NativePane* header=nullptr;bool headerAmbiguous=false;
    for(const auto& p:panes)if(p.alpha&&p.path=="header/hdr_txt"&&p.texture=="hdr_txt_brf") {
        if(header&&header->pointer!=p.pointer)headerAmbiguous=true;
        header=&p;
    }
    if(!header)return {};
    ScreenSnapshot result;result.id=header->pointer;result.title=L"Briefing";result.initialSettleMs=600;
    auto usable=[](const auto& p){return p.alpha==255&&p.briefingOpaque;};
    auto unavailable=[&](const wchar_t* text) {result.items.push_back({result.id,text,true,false});return result;};
    if(headerAmbiguous){result.briefingCapture=1;return unavailable(L"Briefing party unavailable");}
    if(!usable(*header))return unavailable(L"Briefing party unavailable");
    // A Details overlay is read from its own exact public fields. Its three
    // panels do not establish a native association with background cards.
    std::uintptr_t detailsOwner=0;bool detailsAmbiguous=false;int detailsGroup=-1;
    // BR/BC/BL is the observed Enemy left/middle/right order; suffix spelling
    // alone does not describe its mirrored layout.
    constexpr const char* sides[2][3]={{"TL","TC","TR"},{"BR","BC","BL"}};
    std::array<const NativePane*,3> detailAnchors{};
    for(const auto& p:panes)if(usable(p))for(int group=0;group<2;++group)for(int i=0;i<3;++i) {
        const auto* side=sides[group][i];
        const auto path=std::string("Null_all")+side+"/Null_window_all"+side+"/Null_alfa"+side+
            "/hp_name_base_01"+side+"/TextBox_hp_attack_name_01"+side;
        if(p.path==path) {
            if((detailsOwner&&detailsOwner!=p.owner)||(detailsGroup>=0&&detailsGroup!=group))detailsAmbiguous=true;
            if(const auto* prior=detailAnchors[i];prior&&(prior->pointer!=p.pointer||prior->root!=p.root||prior->context!=p.context))detailsAmbiguous=true;
            detailsOwner=p.owner;detailsGroup=group;detailAnchors[i]=&p;
        }
    }
    auto unique=[&](std::uintptr_t owner,const std::string& path,std::uintptr_t root=0,std::uintptr_t context=0)->const NativePane* {
        const NativePane* found=nullptr;
        for(const auto& p:panes)if(usable(p)&&p.owner==owner&&p.path==path&&(!root||p.root==root)&&(!context||p.context==context)) {
            if(found&&found->pointer!=p.pointer)return nullptr;
            found=&p;
        }
        return found;
    };
    if(detailsOwner) {
        result.id=detailsOwner;result.title=L"Briefing. Set details";result.modal=true;result.briefingCapture=0;
        if(detailsAmbiguous)return unavailable(L"Set details unavailable");
        struct Skill {const char* group;const char* name;const char* sentence;const wchar_t* label;};
        constexpr Skill skills[]={
            {"hp_name_base_01","TextBox_hp_attack_name_01","TextBox_hp_attack_sentence_01",L"HP Attack "},
            {"Null_skill_name_base_01","TextBox_ex_skill_name_03","TextBox_ex_skill_sentence_03",L"EX 1 "},
            {"skill_name_base_02","TextBox_ex_skill_name_04","TextBox_ex_skill_sentence_04",L"EX 2 "}};
        constexpr const wchar_t* positions[]={L"Left panel",L"Middle panel",L"Right panel"};
        for(int i=0;i<3;++i) {
            const auto* anchor=detailAnchors[i];
            if(!anchor) {
                result.items.push_back({result.id+i+1,std::wstring(positions[i])+L" unavailable",true,false});
                continue;
            }
            const std::string side=sides[detailsGroup][i],top="Null_all"+side+"/Null_window_all"+side+"/Null_alfa"+side+"/";
            std::wstring text=positions[i];
            for(const auto& skill:skills) {
                const auto parent=top+skill.group+side+"/";
                if(const auto* name=unique(detailsOwner,parent+skill.name+side,anchor->root,anchor->context);name&&!CleanText(name->text).empty()) {
                    AddHelp(text,std::wstring(skill.label)+CleanText(name->text));
                } else AddHelp(text,std::wstring(skill.label)+L"unavailable");
                if(const auto* sentence=unique(detailsOwner,parent+skill.sentence+side,anchor->root,anchor->context);sentence&&!CleanText(sentence->text).empty()) {
                    AddHelp(text,CleanText(sentence->text));
                } else AddHelp(text,std::wstring(skill.label)+L"explanation unavailable");
            }
            result.items.push_back({anchor->pointer,text,true,false});
        }
        return result;
    }
    std::uintptr_t owner=0;bool ambiguous=false;
    for(const auto& p:panes)if(usable(p)&&TutorialBriefingCardPath(p.path)&&BriefingBadgePath(p.path)) {
        if(owner&&owner!=p.owner)ambiguous=true;owner=p.owner;
    }
    if(ambiguous){result.briefingCapture=1;return unavailable(L"Briefing party unavailable");}
    if(!owner)return unavailable(L"Briefing party unavailable");
    std::array<const NativePane*,6> badges{};
    for(int slot=0;slot<6;++slot) {
        const auto suffix="00"+std::to_string(slot);
        const auto path=BriefingCardFront(slot)+"member_frt_chg_"+suffix+"/plyr_num_"+suffix;
        for(const auto& p:panes)if(usable(p)&&p.owner==owner&&p.path==path) {
            if(badges[slot]&&badges[slot]->pointer!=p.pointer) {
                result.briefingCapture=1;return unavailable(L"Briefing party unavailable");
            }
            badges[slot]=&p;
        }
    }
    const bool fullRoster=std::all_of(badges.begin(),badges.end(),[](const auto* badge){return badge!=nullptr;});
    if(!fullRoster)hpHistory=nullptr;
    if(hpHistory&&hpHistory->header!=result.id)*hpHistory={result.id,{}};
    for(int slot=0;slot<6;++slot) {
        const auto suffix="00"+std::to_string(slot),front=BriefingCardFront(slot),base=front+"member_frt_chg_"+suffix+"/";
        const auto* badge=badges[slot];
        if(!badge)continue;
        auto find=[&](const std::string& path){return unique(owner,path,badge->root,badge->context);};
        const auto character=base+"character_"+suffix+"/";
        const auto* team=find(character+"chr_name_plt_"+suffix);
        std::wstring card=team&&team->texture=="chr_name_plt"?L"Ally":team&&team->texture=="chr_name_plt_red"?L"Enemy":L"Team unavailable";
        const bool numbered=badge->texture=="plyr_num"&&badge->valueSourceTexture==badge->texture&&badge->displayedValue>=1&&badge->displayedValue<=6;
        AddHelp(card,numbered?
            L"Participant "+std::to_wstring(badge->displayedValue):L"Participant number unavailable");
        auto addText=[&](const std::string& path,const wchar_t* label=L"",bool required=false) {
            if(const auto* p=find(path);p&&!CleanText(p->text).empty()) {
                const auto text=CleanText(p->text);AddHelp(card,std::wstring(label)+(text==L"-"?L"Dash":text));
            } else if(required)AddHelp(card,std::wstring(label)+L"unavailable");
        };
        const auto playerPath=base+"player_"+suffix+"/plyr_dtl_plt_name_"+suffix+"/fnt_name_"+suffix;
        addText(playerPath,L"",true);
        const auto* name=find(character+"chr_name_plt_"+suffix+"/txt_chr_name_"+suffix);
        const std::wstring characterName=name?CharacterImageName(name->texture):L"Character name unavailable";
        AddHelp(card,characterName);
        if(const auto* com=find(front+"com_plt_"+suffix);com&&com->texture=="com_plt")AddHelp(card,L"Computer");
        if(const auto* rank=find(character+"class_"+suffix))AddHelp(card,RankImageName(rank->texture));
        addText(base+"plyr_dtl_title_"+suffix+"/Text_plyr_dtl_title_"+suffix,L"Title ");
        const auto page=base+"plyr_page2_"+suffix+"/";
        const bool levels=find(page+"plyr_dtl_plt_lev_"+suffix+"/fnt_lev_"+suffix)||find(page+"plyr_dtl_plt_lv_"+suffix+"/fnt_lv_"+suffix);
        auto* hpCard=hpHistory?&hpHistory->cards[slot]:nullptr;
        if(hpCard) {
            const auto* player=find(playerPath);
            if(levels||!numbered||!badge->root||!badge->context||!player||CleanText(player->text).empty()||
                characterName==L"Character name unavailable") {
                *hpCard={};
                hpCard=nullptr;
            }
        }
        if(levels) {
            addText(page+"plyr_dtl_plt_lev_"+suffix+"/fnt_lev_"+suffix,L"Player level ",true);
            addText(page+"plyr_dtl_plt_lv_"+suffix+"/fnt_lv_"+suffix,L"Character level ",true);
        } else {
            const auto skills=character+"plyr_dtl_plt_character_"+suffix+"/";
            AddHelp(card,BriefingHpText(panes,*badge,skills,suffix,card,hpCard));
            addText(skills+"fnt_ex1_"+suffix,L"EX 1 ",true);addText(skills+"fnt_ex2_"+suffix,L"EX 2 ",true);
        }
        result.items.push_back({badge->pointer,card,true,false,true});
    }
    if(fullRoster)result.briefingCapture=2;
    constexpr const char* stagePath="stage/stg_stl/stg_name_plt/txt_stg_name";
    constexpr const char* allyPath="team_plate/team_blue/summon_name_base_blue/txt_smn_name_l";
    constexpr const char* enemyPath="team_plate/team_red/summon_name_base_red/txt_smn_name_r";
    std::uintptr_t metadataOwner=0;bool metadataAmbiguous=false;
    for(const auto& p:panes)if(usable(p)&&(p.path==stagePath||p.path==allyPath||p.path==enemyPath)) {
        if(metadataOwner&&metadataOwner!=p.owner)metadataAmbiguous=true;metadataOwner=p.owner;
    }
    if(!metadataOwner||metadataAmbiguous)result.items.push_back({result.id+1,L"Briefing stage and summon metadata unavailable",true,false,true});
    else {
        const auto* stage=unique(metadataOwner,stagePath);
        result.items.push_back({stage?stage->pointer:result.id+1,L"Stage "+(stage?BriefingStageName(stage->texture):std::wstring(L"unavailable")),true,false,true});
        constexpr TitleLabel summons[]={
            {"txt_smn_name_b_ale",L"Alexander"},{"txt_smn_name_b_bah",L"Bahamut"},{"txt_smn_name_b_ifr",L"Ifrit"},
            {"txt_smn_name_b_lev",L"Leviathan"},{"txt_smn_name_b_odi",L"Odin"},{"txt_smn_name_b_ram",L"Ramuh"},{"txt_smn_name_b_siv",L"Shiva"}};
        for(int side=0;side<2;++side) {
            const auto* summon=unique(metadataOwner,side?enemyPath:allyPath);std::wstring name=L"unavailable";
            if(summon)for(const auto& known:summons)if(summon->texture==known.path){name=known.text;break;}
            result.items.push_back({summon?summon->pointer:result.id+2+side,std::wstring(side?L"Enemy summon ":L"Ally summon ")+name,true,false,true});
        }
    }
    return result;
}
ScreenSnapshot BriefingScreen(const std::vector<NativePane>& panes,BriefingHpHistory* hpHistory) {
    auto tutorial=TutorialBriefingScreen(panes,hpHistory);if(tutorial.id)return tutorial;
    if(!std::any_of(panes.begin(),panes.end(),[](const auto& p){return p.alpha&&p.path=="header/hdr_txt"&&p.texture=="hdr_txt_brf";}))return {};
    const NativePane* active=nullptr,*details=nullptr;
    for(const auto& p:panes)if(p.alpha) {
        if(StartsWith(p.path,"Null_position/member_front_")&&StartsWith(p.name,"plyr_num_")&&p.texture=="plyr_num"&&
            (!active||p.lastSeen>active->lastSeen))active=&p;
        if((StartsWith(p.path,"Null_allTL/")||StartsWith(p.path,"Null_allTC/")||StartsWith(p.path,"Null_allTR/"))&&
            StartsWith(p.name,"TextBox_hp_attack_name_")&&!p.text.empty()&&(!details||p.lastSeen>details->lastSeen))details=&p;
    }
    if(!active)return {};
    const auto owner=active->owner?active->owner:active->root;
    ScreenSnapshot result;result.id=owner;result.title=details?L"Briefing. Details":L"Briefing";result.modal=details!=nullptr;
    if(!details)result.initialSettleMs=2000;
    auto find=[&](const std::string& path)->const NativePane* {
        for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==owner&&p.path==path)return &p;
        return nullptr;
    };
    for(int slot=0;slot<6;++slot) {
        const auto suffix=std::string("00")+std::to_string(slot);
        const auto front="Null_position/member_front_"+suffix+"/member_frt_"+suffix+"/";
        const auto base=front+"member_frt_chg_"+suffix+"/";
        const auto badge=find(base+"plyr_num_"+suffix);
        if(!badge||badge->texture!="plyr_num")continue;
        std::wstring card=badge->displayedValue>=1&&badge->displayedValue<=6?
            L"Participant "+std::to_wstring(badge->displayedValue):L"Participant number unavailable";
        auto addText=[&](const std::string& path,const wchar_t* label=L"") {
            if(const auto* p=find(path);p&&!CleanText(p->text).empty()) {
                const auto text=CleanText(p->text);AddHelp(card,std::wstring(label)+(text==L"-"?L"Dash":text));
            }
        };
        addText(base+"player_"+suffix+"/plyr_dtl_plt_name_"+suffix+"/fnt_name_"+suffix);
        const auto character=base+"character_"+suffix+"/";
        if(const auto* p=find(character+"chr_name_plt_"+suffix+"/txt_chr_name_"+suffix))AddHelp(card,CharacterImageName(p->texture));
        if(const auto* p=find(base+"com_plt_"+suffix);p&&p->texture=="com_plt")AddHelp(card,L"Computer");
        if(const auto* p=find(front+"ready_fnt_"+suffix);p&&p->texture=="ready_fnt")AddHelp(card,L"Ready");
        if(const auto* p=find(character+"class_"+suffix))AddHelp(card,RankImageName(p->texture));
        addText(base+"plyr_dtl_title_"+suffix+"/Text_plyr_dtl_title_"+suffix,L"Title ");
        if(details&&slot<3) {
            constexpr const char* sides[]={"TL","TC","TR"};const std::string side=sides[slot];
            const auto top="Null_all"+side+"/Null_window_all"+side+"/Null_alfa"+side+"/";
            struct Skill {const char* group;const char* name;const char* sentence;const wchar_t* label;};
            constexpr Skill skills[]={
                {"hp_name_base_01","TextBox_hp_attack_name_01","TextBox_hp_attack_sentence_01",L"HP Attack "},
                {"Null_skill_name_base_01","TextBox_ex_skill_name_03","TextBox_ex_skill_sentence_03",L"EX 1 "},
                {"skill_name_base_02","TextBox_ex_skill_name_04","TextBox_ex_skill_sentence_04",L"EX 2 "}};
            for(const auto& skill:skills) {
                const auto parent=top+skill.group+side+"/";
                for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==(details->owner?details->owner:details->root)&&!p.text.empty()) {
                    if(p.path==parent+skill.name+side)AddHelp(card,std::wstring(skill.label)+CleanText(p.text));
                }
                for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==(details->owner?details->owner:details->root)&&
                    p.path==parent+skill.sentence+side&&!p.text.empty())AddHelp(card,CleanText(p.text));
            }
        } else {
            const auto skills=character+"plyr_dtl_plt_character_"+suffix+"/";
            addText(skills+"txt_hp1_ani_"+suffix+"/fnt_hp_"+suffix,L"HP Attack ");
            addText(skills+"fnt_ex1_"+suffix,L"EX 1 ");addText(skills+"fnt_ex2_"+suffix,L"EX 2 ");
            const auto page=base+"plyr_page2_"+suffix+"/";
            addText(page+"plyr_dtl_plt_lev_"+suffix+"/fnt_plyr_lev_"+suffix,L"Player level ");
            addText(page+"plyr_dtl_plt_lv_"+suffix+"/fnt_lv_"+suffix,L"Character level ");
        }
        result.items.push_back({badge->pointer,card,true,false,true});
    }
    for(const auto& p:panes)if(p.alpha&&StartsWith(p.path,"chat/chat_")&&StartsWith(p.name,"fnt_chat_")&&!p.text.empty())
        result.items.push_back({p.pointer,L"Chat. "+CleanText(p.text),true,false,true});
    for(const auto& p:panes)if(p.alpha&&p.path=="stage/stg_stl_dummy/stg_name_plt/txt_stg_name_dummy") {
        result.items.push_back({p.pointer,std::wstring(L"Stage ")+BriefingStageName(p.texture),true,false,true});break;
    }
    for(const auto& p:panes)if(p.alpha&&!p.text.empty()&&
        (p.path=="message_window/mes_win_a/fnt_mes"||p.path=="Null_command/base_command_btn/TextBox_command")) {
        result.items.push_back({p.pointer,p.text,true,false});AddHelp(result.help,p.text);
    }
    // These two captions consist of a key plus a separate reviewed icon.
    for(const auto& p:panes)if(p.alpha&&!p.text.empty()) {
        const char* icon=nullptr;const wchar_t* label=nullptr;
        if(p.path=="Null_jukebox/TextBox_jukebox"){icon="Null_jukebox/icon_jukebox";label=L"Music";}
        if(p.path=="Null_btn_R2/TextBox_caption_chat"){icon="Null_btn_R2/icon_chat_r2";label=L"Chat";}
        if(icon&&std::any_of(panes.begin(),panes.end(),[&](const auto& other){return other.alpha&&other.path==icon;})) {
            auto text=CleanText(p.text)+L" "+label;result.items.push_back({p.pointer,text,true,false});AddHelp(result.help,text);
        }
    }
    return result;
}
std::wstring SummonName(const NativePane& picture) {
    // A13_Summon_01_EN_US.ext.kslt image names.
    constexpr TitleLabel labels[]={
        {"fnt_sumn_name_L_ale",L"Alexander"},{"fnt_sumn_name_L_bah",L"Bahamut"},
        {"fnt_sumn_name_L_ifr",L"Ifrit"},{"fnt_sumn_name_L_lev",L"Leviathan"},
        {"fnt_sumn_name_L_odi",L"Odin"},{"fnt_sumn_name_L_ram",L"Ramuh"},
        {"fnt_sumn_name_L_randam",L"Question marks"},{"fnt_sumn_name_L_siv",L"Shiva"}};
    for(const auto& entry:labels)if(picture.texture==entry.path)return entry.text;
    return L"Summon name unavailable";
}
template<class FindPane>
void AddSummonEffects(ScreenSnapshot& screen,const std::string& panel,const FindPane& find) {
    struct Effect {const char* heading;const char* texture;const char* title;const char* description;const wchar_t* label;};
    constexpr Effect effects[]={
        {"kouka_head_base_01/fnt_head_before","fnt_head_before","kouka_base_b/TextBox_kouka1_a",
            "kouka_base_b/TextBox_kouka1_b",L"Pre-Summoning"},
        {"kouka_head_base_02/fnt_head_after","fnt_head_after","kouka_base_b_02/TextBox_kouka1_a_02",
            "kouka_base_b_02/TextBox_kouka1_b_02",L"Post-Summoning"}};
    for(const auto& effect:effects)if(const auto* heading=find(panel+effect.heading);heading&&heading->texture==effect.texture) {
        const auto* title=find(panel+effect.title);
        const auto* description=find(panel+effect.description);
        if((!title||CleanText(title->text).empty())&&(!description||CleanText(description->text).empty()))continue;
        std::wstring text=effect.label;
        if(title)AddHelp(text,CleanText(title->text));
        if(description)AddHelp(text,CleanText(description->text));
        screen.items.push_back({heading->pointer,text,true,false});
        AddHelp(screen.help,text);
    }
}
ScreenSnapshot FirstSummonScreen(const std::vector<NativePane>& panes) {
    const NativePane* plate=nullptr,*ring=nullptr,*header=nullptr;
    for(const auto& p:panes)if(p.alpha&&p.owner) {
        if(p.path=="Null_A13_summon/Null_info1/info_base"&&p.texture=="plate_first")plate=&p;
        if(p.path=="Null_smn_square/Null_smn_square_01/Null_ring_a_loop/summon_ring_a"&&p.texture=="ring_first_a")ring=&p;
        if(p.path=="header/hdr_txt"&&p.texture=="hdr_txt_summon_sele")header=&p;
    }
    if(!plate&&(!ring||!header||header->context!=ring->context))return {};
    const auto* anchor=plate?plate:ring;
    ScreenSnapshot screen;screen.id=anchor->owner;screen.modal=true;
    screen.title=plate?L"First summon":L"Summon Selection";
    screen.initialSettleMs=plate?1400:450;
    const auto add=[&](const NativePane& p,const std::wstring& words) {
        if(words.empty())return;
        screen.items.push_back({p.pointer,words,true,false});AddHelp(screen.help,words);
    };
    if(plate) {
        const auto find=[&](const std::string& path)->const NativePane* {
            for(const auto& p:panes)if(p.alpha==255&&p.owner==plate->owner&&p.root==plate->root&&
                p.context==plate->context&&p.path==path)return &p;
            return nullptr;
        };
        if(const auto* name=find("Null_A13_summon/text_back/TextBox_info");name&&!name->text.empty())add(*name,name->text);
        else if(const auto* picture=find("Null_A13_summon/Null_info1/info_base/fnt_sumn_name_L"))add(*picture,SummonName(*picture));
        for(const auto& p:panes)if(p.alpha&&p.context==plate->context&&p.path=="message_window/mes_win_a/fnt_mes"&&
            p.text.rfind(L"You obtained ",0)==0) {add(p,p.text);break;}
        if(const auto* description=find("Null_A13_summon/Null_info2/TextBox_summon_info"))add(*description,description->text);
        AddSummonEffects(screen,"Null_A13_summon/Null_info2/",find);
    } else {
        for(const auto& p:panes)if(p.alpha&&p.context==ring->context&&p.path=="message_window/mes_win_a/fnt_mes"&&
            p.text==L"Select a summonstone and be granted your first summon.") {add(p,p.text);break;}
        // All unopened stones share the same anonymous art. A stone's hidden
        // identity is never used to label choices before the reveal.
        std::vector<const NativePane*> stones;
        for(const auto& p:panes)if(p.alpha&&p.context==ring->context&&p.path==firstSummonStonePath&&p.texture=="summon_lock_none")
            stones.push_back(&p);
        if(!stones.empty())add(*ring,std::to_wstring(stones.size())+(stones.size()==1?L" summonstone":L" summonstones"));
        if(stones.size()==7&&std::all_of(stones.begin(),stones.end(),[](auto p) {return p->firstSummonStone.has_value();})) {
            std::sort(stones.begin(),stones.end(),[](auto a,auto b){return a->firstSummonStone->x<b->firstSummonStone->x;});
            const auto* selected=*std::max_element(stones.begin(),stones.end(),[](auto a,auto b) {
                return a->firstSummonStone->scale<b->firstSummonStone->scale;
            });
            const float full=selected->firstSummonStone->scale;
            const bool settled=std::all_of(stones.begin(),stones.end(),[&](auto p) {
                const auto scale=p->firstSummonStone->scale;
                return p==selected||(scale>=full*0.73f&&scale<=full*0.77f);
            })&&std::adjacent_find(stones.begin(),stones.end(),[](auto a,auto b) {
                return a->firstSummonStone->x==b->firstSummonStone->x;
            })==stones.end();
            if(settled) {
                for(size_t i=0;i<stones.size();++i)screen.items.push_back({stones[i]->pointer,
                    L"Summonstone "+std::to_wstring(i+1)+L" of "+std::to_wstring(stones.size()),true,stones[i]==selected,false,false,true});
                AddHelp(screen.help,L"Left or right to choose a summonstone");
            }
        }
    }
    return WithControls(panes,std::move(screen),true);
}
ScreenSnapshot SummonScreen(const std::vector<NativePane>& panes) {
    const NativePane* header=nullptr;
    for(const auto& p:panes)if(p.alpha&&p.path=="header/hdr_txt"&&
        (p.texture=="hdr_txt_summon_mine"||p.texture=="hdr_txt_summon_ribal"||p.texture=="hdr_txt_summon_sele")&&
        (!header||p.lastSeen>header->lastSeen))header=&p;
    if(!header)return {};
    ScreenSnapshot result;result.id=header->owner?header->owner:header->root;result.initialSettleMs=1000;
    result.title=header->texture=="hdr_txt_summon_ribal"?L"Rival Summon Selection":
        header->texture=="hdr_txt_summon_sele"?L"Summon Selection":L"Ally Summon Selection";
    if(header->alpha!=255)return result;
    const NativePane* name=nullptr;std::uintptr_t owner=0;bool ambiguous=false;
    for(const auto& p:panes)if(p.alpha==255&&p.path=="Null_A13_summon_01/Null_info1/info_base/fnt_sumn_name_L") {
        const auto current=p.owner?p.owner:p.root;
        if(owner&&owner!=current)ambiguous=true;else owner=current;
        if(!name||p.lastSeen>name->lastSeen)name=&p;
    }
    if(!name||!owner||ambiguous) {
        result.items.push_back({result.id,L"Summon selection unavailable",true,true});
        result.help=L"Summon explanation unavailable";return result;
    }
    result.id=owner;
    result.items.push_back({name->pointer,SummonName(*name),true,true});
    auto find=[&](const std::string& path)->const NativePane* {
        const NativePane* found=nullptr;
        for(const auto& p:panes)if(p.alpha==255&&(p.owner?p.owner:p.root)==result.id&&p.path==path&&
            (!found||p.lastSeen>found->lastSeen))found=&p;
        return found;
    };
    if(const auto* p=find("Null_A13_summon_01/Null_info1/info_base/TextBox_summon_info");p&&!p->text.empty()) {
        result.items.push_back({p->pointer,p->text,true,false});AddHelp(result.help,p->text);
    }
    AddSummonEffects(result,"Null_A13_summon_01/Null_info2/",find);
    for(const auto& p:panes)if(p.alpha&&p.path=="message_window/mes_win_a/fnt_mes"&&!p.text.empty()) {AddHelp(result.help,p.text);break;}
    return result;
}
const NativePane* OwnedPane(const std::vector<NativePane>& panes,std::uintptr_t owner,const std::string& path) {
    const NativePane* found=nullptr;
    for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==owner&&p.path==path&&(!found||p.lastSeen>found->lastSeen))found=&p;
    return found;
}
std::wstring RenderedNumber(const std::vector<NativePane>& panes,std::uintptr_t owner,
    const std::string& prefix,const std::string& suffix,const char* texture) {
    unsigned value=0;bool any=false,gap=false;
    for(unsigned place=1;place<=1000000;place*=10) {
        const auto* p=OwnedPane(panes,owner,prefix+std::to_string(place)+suffix);
        if(!p){gap=true;continue;}
        if(gap||p->texture!=texture||p->valueSourceTexture!=texture||p->displayedValue<0||p->displayedValue>9)return L"unavailable";
        any=true;value+=place*static_cast<unsigned>(p->displayedValue);
    }
    return any?std::to_wstring(value):L"unavailable";
}
std::wstring ResultPlace(const std::string& texture) {
    constexpr const char* endings[]={"1st","2nd","3rd","4th","5th","6th"};
    for(const auto* ending:endings)if(texture==std::string("fnt_rank_")+ending||texture==std::string("fnt_dtl_")+ending)return std::wstring(ending,ending+3);
    return {};
}
std::wstring ResultOutcome(const std::string& texture) {
    if(texture=="fnt_cue_lose_b"||texture=="fnt_cue_lose_r")return L"Defeated";
    if(texture=="fnt_cue_win_b"||texture=="fnt_cue_win_r")return L"Victorious";
    if(texture=="fnt_cue_draw")return L"Tied";
    return {};
}
ScreenSnapshot ResultsScreen(const std::vector<NativePane>& panes) {
    if(!std::any_of(panes.begin(),panes.end(),[](const auto& p){return p.alpha&&p.path=="header/hdr_txt"&&p.texture=="hdr_txt_buttle_result";}))return {};
    const std::string detail="DTL_all/dtl_score_rank_all/",scoreBase=detail+"cnq_line_score/Null_num_dtl_all/num_score_";
    const NativePane* active=nullptr;
    for(const auto& p:panes)if(p.alpha&&(p.path==scoreBase+"1"||p.path==detail+"txt_score_rank")&&(!active||p.lastSeen>active->lastSeen))active=&p;
    if(!active)return {};
    const auto owner=active->owner?active->owner:active->root;
    ScreenSnapshot result;result.id=owner;result.title=L"Results";result.initialSettleMs=1000;
    for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==owner&&StartsWith(p.path,"DTL_all/dtl_all/dtl_")&&
        p.path.find("/null_dtl_")!=std::string::npos&&!CleanText(p.text).empty()){result.title=L"Results. Details";break;}
    auto find=[&](const std::string& path){return OwnedPane(panes,owner,path);};
    auto addText=[&](std::wstring& text,const std::string& path,const wchar_t* label=L"") {
        if(const auto* p=find(path);p&&!CleanText(p->text).empty())AddHelp(text,std::wstring(label)+CleanText(p->text));
    };
    // The time-limit Results board is a separate native layout from own details.
    const std::string board="Null_RST_timeup/RST_all/",blue=board+"RST_BULE_all/",red=board+"RST_RED_all/";
    const NativePane* boardPane=nullptr;
    for(const auto& p:panes)if(p.alpha&&(StartsWith(p.path,blue)||StartsWith(p.path,red))&&!ResultOutcome(p.texture).empty()&&
        (!boardPane||p.lastSeen>boardPane->lastSeen))boardPane=&p;
    if(boardPane) {
        const auto boardOwner=boardPane->owner?boardPane->owner:boardPane->root;
        for(int team=0;team<2;++team) {
            const auto& teamPath=team?red:blue;
            for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==boardOwner&&StartsWith(p.path,teamPath)&&
                p.path.find('/',teamPath.size())==std::string::npos&&!ResultOutcome(p.texture).empty()) {
                result.items.push_back({p.pointer,std::wstring(team?L"Rival team":L"Your team")+L". "+ResultOutcome(p.texture),true,false});break;
            }
            for(int slot=0;slot<3;++slot) {
                const auto suffix=std::string("00")+std::to_string(slot);
                const auto card=teamPath+(team?"RED_plt_":"BLUE_plt_")+suffix+"/";
                const auto base=card+(team?"plt_rst_enm_base_":"plt_rst_my_base_")+suffix+"/";
                const auto* name=OwnedPane(panes,boardOwner,base+(team?"sfnt_name_r_":"sfnt_name_b_")+suffix);
                if(!name||CleanText(name->text).empty())continue;
                std::wstring text=CleanText(name->text);
                if(const auto* p=OwnedPane(panes,boardOwner,base+"fnt_you_"+suffix);p&&p->texture=="fnt_you")AddHelp(text,L"You");
                if(const auto* p=OwnedPane(panes,boardOwner,base+(team?"result_com_r_":"result_com_b_")+suffix);p&&
                    (p->texture=="result_com_r"||p->texture=="result_com_b"))AddHelp(text,L"Computer");
                for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==boardOwner&&StartsWith(p.path,card)&&!ResultPlace(p.texture).empty()) {
                    AddHelp(text,ResultPlace(p.texture));break;
                }
                AddHelp(text,L"Score "+RenderedNumber(panes,boardOwner,base+(team?"Null_num_enm_all_":"Null_num_my_all_")+suffix+
                    (team?"/num_pts_r_":"/num_pts_b_"),"_"+suffix,"num_w"));
                result.items.push_back({name->pointer,text,true,false});
            }
        }
    }
    auto ownScore=L"Score "+RenderedNumber(panes,owner,scoreBase,"","num_y");
    if(const auto* grade=find(detail+"txt_score_rank")) {
        constexpr TitleLabel grades[]={{"txt_rst_rank_a",L"A"},{"txt_rst_rank_b",L"B"},{"txt_rst_rank_c",L"C"},
            {"txt_rst_rank_d",L"D"},{"txt_rst_rank_e",L"E"},{"txt_rst_rank_f",L"F"},{"txt_rst_rank_sp",L"A plus"},{"txt_rst_rank_s",L"A plus plus"}};
        std::wstring label=L"unavailable";for(const auto& entry:grades)if(grade->texture==entry.path){label=entry.text;break;}
        AddHelp(ownScore,L"Grade "+label);
    }
    result.items.push_back({active->pointer,ownScore,true,false});
    for(int category=1;category<=5;++category) {
        const auto suffix=std::string("00")+std::to_string(category);
        const auto group="DTL_all/dtl_all/dtl_"+suffix+"/",valuePath=group+"plt_dtl_"+suffix+"/sfnt_dtl_"+suffix;
        const auto* heading=find(valuePath+"_head");const auto* value=find(valuePath);
        if(!heading||CleanText(heading->text).empty())continue;
        const auto cleanedValue=value?CleanText(value->text):std::wstring{};
        std::wstring text=CleanText(heading->text)+L" "+(cleanedValue.empty()?L"unavailable":cleanedValue);
        if(const auto* p=find(group+"fnt_dtl_"+suffix+"_rank");p&&!ResultPlace(p->texture).empty())AddHelp(text,ResultPlace(p->texture));
        for(int sub=0;sub<10;++sub) {
            const auto index=std::string("0")+std::to_string(sub),path=group+"null_dtl_"+suffix+"_"+index+"/sfnt_dtl_"+suffix+"_"+index;
            const auto* subHeading=find(path+"_head");const auto* subValue=find(path);
            if(subHeading&&!CleanText(subHeading->text).empty()) {
                const auto cleanedSubValue=subValue?CleanText(subValue->text):std::wstring{};
                AddHelp(text,CleanText(subHeading->text)+L" "+(cleanedSubValue.empty()?L"unavailable":cleanedSubValue));
            }
        }
        result.items.push_back({heading->pointer,text,true,false});
    }
    std::wstring player,character,rank;
    addText(player,"DTL_all/dtl_right/plt_dtl_plyr/sfnt_plyer_name",L"Player ");
    addText(player,"DTL_all/dtl_right/plt_dtl_plyr/plyr_dtl_title/Text_plyr_dtl_title",L"Title ");
    addText(player,"DTL_all/dtl_right/plt_dtl_plyr/plt_dtl_plyr_dtl01/sfnt_PLV",L"Player level ");
    addText(player,"DTL_all/dtl_right/plt_dtl_plyr/plt_dtl_plyr_gauge_frm/sfnt_PLV_gauge",L"Player gauge ");
    if(const auto* p=find("DTL_all/dtl_right/plt_dtl_chr/txt_chr_name_dummy"))AddHelp(character,CharacterImageName(p->texture));
    addText(character,"DTL_all/dtl_right/plt_dtl_chr/plt_dtl_chr_dtl01/sfnt_CLV",L"Character level ");
    addText(character,"DTL_all/dtl_right/plt_dtl_chr/plt_dtl_chr_gauge_frm/sfnt_CLV_gauge",L"Character gauge ");
    if(const auto* p=find("DTL_all/dtl_right/plt_dtl_cls/class_00")) {
        rank=RankImageName(p->texture);
        if(const auto* heading=find("DTL_all/dtl_right/plt_dtl_cls/fnt_head_class");heading&&heading->texture=="fnt_head_class_offline")rank=L"Offline. "+rank;
        addText(rank,"DTL_all/dtl_right/plt_dtl_cls/plt_dtl_gauge_cls/sfnt_class_gauge",L"Rank gauge ");
    }
    for(const auto& text:{player,character,rank})if(!text.empty())result.items.push_back({active->pointer,text,true,false});
    return result;
}
ScreenSnapshot RewardScreen(const std::vector<NativePane>& panes) {
    const NativePane* ask=nullptr,*header=nullptr;
    for(const auto& p:panes)if(p.alpha) {
        if(p.path=="right_reward_title/plt_title_ask/sfnt_title_ask"&&!CleanText(p.text).empty()&&(!ask||p.lastSeen>ask->lastSeen))ask=&p;
        if(p.path=="B07_Reward_02_all/plt_reward_title/fnt_title"&&p.texture=="txt_title_plyicon"&&(!header||p.lastSeen>header->lastSeen))header=&p;
    }
    if(!ask)return {};
    const auto owner=ask->owner?ask->owner:ask->root;
    ScreenSnapshot result;result.id=owner;result.title=header?L"Player Icon Obtained":L"Reward";result.modal=true;
    result.items.push_back({ask->pointer,ask->text,true,false});
    if(header)for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==(header->owner?header->owner:header->root)&&
        p.path=="win_all/chat_mogu/sfnt_mogu_chat"&&!CleanText(p.text).empty())result.items.push_back({p.pointer,p.text,true,false});
    if(const auto* p=OwnedPane(panes,owner,"win_all/sfnt_comment");p&&!CleanText(p->text).empty())result.items.push_back({p->pointer,p->text,true,false});
    for(const auto* option:{"yes","no"}) {
        const auto row=std::string("right_reward_title/Null_menu_")+option+"/";
        const auto* text=OwnedPane(panes,owner,row+"Txt_menu_"+option);
        if(!text||CleanText(text->text).empty())continue;
        const bool focused=std::any_of(panes.begin(),panes.end(),[&](const auto& p){return p.alpha&&(p.owner?p.owner:p.root)==owner&&
            StartsWith(p.path,row)&&StartsWith(p.name,"hand_cursor_")&&p.texture=="hand_cursor";});
        result.items.push_back({text->pointer,text->text,true,focused});
    }
    return result;
}
struct PauseFocus {
    std::uintptr_t mode=0;
    int row=-1,count=-1;
    bool normal=false;
};
PauseFocus PanePauseFocus(const NativePane& pane,std::uintptr_t owner) {
    if(pane.normalPauseMode)
        return {pane.normalPauseMode,pane.normalPauseRow,pane.normalPauseCount,true};
    if(pane.tutorialKind!=0||pane.tutorialPauseOwner!=owner||
        (pane.tutorialState!=8&&pane.tutorialState!=0x15))return {};
    const bool ready=pane.tutorialState==8&&pane.tutorialPauseReady;
    return {pane.tutorialOwner,ready?pane.tutorialPauseRow:-1,ready?pane.tutorialPauseCount:-1,false};
}
ScreenSnapshot CombatPauseScreen(const std::vector<NativePane>& panes) {
    const NativePane* title=nullptr,*identity=nullptr;bool ambiguous=false;
    std::uintptr_t identifiedOwner=0;
    constexpr const char* pausePaths[]={"Null_continue/Null_title/txt_title","Null_continue/Null_inf/TextBox_inf",
        "Null_continue/Null_cousor/Null_cousor_00/TextBox_cousor_00",
        "Null_continue/Null_cousor/Null_cousor_01/TextBox_cousor_01",
        "Null_continue/Null_cousor/Null_cousor_02/TextBox_cousor_02",
        "Null_continue/Null_cousor/Null_cousor_03/TextBox_cousor_03",
        "Null_continue/Null_cousor/Null_cousor_04/TextBox_cousor_04"};
    for(const auto& p:panes)if(p.alpha) {
        const auto paneOwner=p.owner?p.owner:p.root;
        const bool recognizedTitle=p.path==pausePaths[0]&&p.texture=="txt_title_pause";
        // The linked native owner survives expired row receipts and closing.
        // Exact visible layout panes identify a damaged title, but never validate its text.
        const bool nativeIdentity=PanePauseFocus(p,paneOwner).mode&&
            std::any_of(std::begin(pausePaths),std::end(pausePaths),[&](const auto* path){return p.path==path;});
        if(!recognizedTitle&&!nativeIdentity)continue;
        if(identifiedOwner&&paneOwner!=identifiedOwner)ambiguous=true;
        identifiedOwner=paneOwner;
        if(recognizedTitle&&(!title||p.lastSeen>title->lastSeen))title=&p;
        if(nativeIdentity&&(!identity||p.lastSeen>identity->lastSeen))identity=&p;
    }
    if(!title&&!identity)return {};
    const auto* anchor=title?title:identity;
    const auto owner=anchor->owner?anchor->owner:anchor->root;
    ScreenSnapshot result;result.id=owner;result.title=L"Pause";result.modal=true;result.initialSettleMs=600;
    auto unavailable=[&] {
        result.items.push_back({owner,L"Pause selection unavailable",true,true});
        result.help=L"Pause selection unavailable";return result;
    };
    if(!title||ambiguous||title->alpha!=255)return unavailable();
    const auto focus=PanePauseFocus(*title,owner);
    if(!focus.mode||focus.row<0||focus.row>=focus.count||focus.count>5)return unavailable();
    auto find=[&](const std::string& path) {
        const NativePane* found=nullptr;
        for(const auto& p:panes)if(p.alpha==255&&(p.owner?p.owner:p.root)==owner&&p.path==path) {
            const auto current=PanePauseFocus(p,owner);
            if(current.mode==focus.mode&&current.normal==focus.normal&&current.row==focus.row&&
                current.count==focus.count&&(!found||p.lastSeen>found->lastSeen))found=&p;
        }
        return found;
    };
    bool selected=false;
    for(int i=0;i<focus.count;++i) {
        const auto suffix=std::string("0")+std::to_string(i);
        const auto* row=find("Null_continue/Null_cousor/Null_cousor_"+suffix+"/TextBox_cousor_"+suffix);
        if(!row)continue;
        bool unresolved=false;auto words=CleanText(row->text,&unresolved);
        if(words.empty()||unresolved)words=L"Choice text unavailable";
        const bool focused=i==focus.row;selected|=focused;
        result.items.push_back({row->pointer,words,true,focused});
    }
    if(!selected)result.items.push_back({owner,L"Pause selection unavailable",true,true});
    const auto* help=find("Null_continue/Null_inf/TextBox_inf");bool unresolved=false;
    const auto helpWords=help?CleanText(help->text,&unresolved):std::wstring{};
    result.help=helpWords.empty()||unresolved?L"Pause explanation unavailable":helpWords;
    result.items.push_back({help?help->pointer:owner+1,result.help,true,false});
    return WithControls(panes,std::move(result),true);
}
ScreenSnapshot GauntletTrials(const std::vector<NativePane>& panes) {
    const NativePane* header=nullptr;
    for(const auto& pane:panes)if(pane.alpha&&pane.context&&pane.path=="header/hdr_txt"&&
        pane.texture=="hdr_txt_rushbtl_coursesele") {
        if(header&&header->context!=pane.context)return {};
        header=&pane;
    }
    if(!header)return {};
    ScreenSnapshot result;
    result.id=header->owner?header->owner:header->root;
    result.title=L"Gauntlet Mode. Trial Selection";
    result.initialSettleMs=650;
    const NativePane* cursor=nullptr;
    bool ambiguous=false;
    for(const auto& pane:panes)if(pane.alpha&&pane.context==header->context&&pane.owner&&
        pane.path=="Null_cursor/pic_cursor"&&
        (pane.texture=="pic_even_cursor"||pane.texture=="pic_odd_cursor")){
        if(cursor&&cursor->pointer!=pane.pointer)ambiguous=true;
        cursor=&pane;
    }
    const NativePane* centre=nullptr,*description=nullptr;
    if(cursor&&!ambiguous)for(const auto& pane:panes)if(pane.alpha==255&&pane.context==header->context&&pane.owner==cursor->owner) {
        if(pane.path=="Null_ODD/Null_center_odd/Null_center_pic_1/pic_dummy_1"||
           pane.path=="Null_EVEN/Null_center_even/Null_center_pic_0/pic_dummy_0") {
            if(centre)ambiguous=true;
            centre=&pane;
        }
    }
    // The active central picture and its printed course name carry the same
    // course suffix. A scrolling preview or a fading neighbour cannot set focus.
    std::string selectedTexture;
    if(centre&&!ambiguous){
        const bool odd=StartsWith(centre->path,"Null_ODD/");
        const std::string prefix=odd?"pic_odd_":"pic_even_";
        if(StartsWith(centre->texture,prefix))
            selectedTexture="txt_course_"+centre->texture.substr(prefix.size());
        const std::string path=odd?"Null_ODD/Null_center_odd/fnt_course_mes_1":
            "Null_EVEN/Null_center_even/fnt_course_mes_0";
        for(const auto& pane:panes)if(pane.alpha==255&&pane.context==header->context&&
            pane.owner==cursor->owner&&pane.path==path)description=&pane;
    }
    // Labels read directly from the English P_A31_Rushbattle_00 textures.
    constexpr TitleLabel names[]={{"txt_course_nor",L"Basic"},{"txt_course_bos",L"Summon Trial"},
        {"txt_course_sto_a",L"Story Trial I"},{"txt_course_sto_b",L"Story Trial II"},
        {"txt_course_sto_c",L"Story Trial III"},{"txt_course_sto_d",L"Story Trial IV"},
        {"txt_course_sto_e",L"Story Trial V"},{"txt_course_sur",L"Survival"}};
    unsigned claims=0;
    for(const auto& pane:panes)if(pane.alpha&&pane.context==header->context&&cursor&&pane.owner==cursor->owner&&
        StartsWith(pane.path,"Null_txt_course_ALL/")&&StartsWith(pane.name,"txt_course_dummy_")) {
        const auto found=std::find_if(std::begin(names),std::end(names),[&](const auto& name){
            return pane.texture==name.path;
        });
        const bool focused=found!=std::end(names)&&pane.texture==selectedTexture;
        claims+=focused;
        result.items.push_back({pane.pointer,found!=std::end(names)?found->text:L"Trial name unavailable",true,focused});
    }
    if(claims!=1){
        for(auto& row:result.items)row.focused=false;
        result.items.push_back({result.id,L"Trial selection unavailable",true,true});
    }
    if(claims==1&&description) {
        bool unresolved=false;
        auto words=CleanText(description->text,&unresolved);
        if(!words.empty()&&!unresolved){
            result.help=words;
            result.items.push_back({description->pointer,words,true,false});
        }
    }
    for(const auto& pane:panes)if(pane.alpha&&pane.context==header->context&&
        pane.path=="message_window/mes_win_a/fnt_mes"&&
        CleanText(pane.text)==L"Select the trial you wish to attempt.") {
        result.items.push_back({pane.pointer,pane.text,true,false});
        AddHelp(result.help,pane.text);
        break;
    }
    return result;
}
ScreenSnapshot ContinueScreen(const std::vector<NativePane>& panes) {
    const NativePane* title=nullptr;
    for(const auto& p:panes)if(p.alpha&&p.path=="Null_continue/Null_title/txt_title"&&p.texture=="txt_title"&&(!title||p.lastSeen>title->lastSeen))title=&p;
    if(!title)return {};
    const auto owner=title->owner?title->owner:title->root;
    ScreenSnapshot result;result.id=owner;result.title=L"Continue";result.modal=true;
    for(int index=0;index<16;++index) {
        const auto suffix=std::string(index<10?"0":"")+std::to_string(index),row="Null_continue/Null_cousor/Null_cousor_"+suffix+"/";
        const auto* p=OwnedPane(panes,owner,row+"TextBox_cousor_"+suffix);
        if(!p||CleanText(p->text).empty())continue;
        const auto* hand=OwnedPane(panes,owner,row+"hand_cursor_"+suffix);
        result.items.push_back({p->pointer,p->text,true,hand&&hand->texture=="hand_cursor"});
    }
    if(const auto* p=OwnedPane(panes,owner,"Null_continue/Null_inf/TextBox_inf");p&&!CleanText(p->text).empty()) {
        result.items.push_back({p->pointer,p->text,true,false});AddHelp(result.help,p->text);
    }
    return result;
}
ScreenSnapshot MissionsScreen(const std::vector<NativePane>& panes) {
    if(!std::any_of(panes.begin(),panes.end(),[](const auto& p){return p.alpha&&p.path=="header/hdr_txt"&&p.texture=="hdr_txt_mission_sele";}))return {};
    const std::string base="Null_mission_all/Null_mission/win_mission_list/";
    const NativePane* chapter=nullptr;
    for(const auto& p:panes)if(p.alpha&&p.path==base+"Null_mssion_title/txt_title"&&(!chapter||p.lastSeen>chapter->lastSeen))chapter=&p;
    if(!chapter)return {};
    // Independently reviewed F_A05_Mission_00_EN_US.ext.kslt image pixels.
    constexpr TitleLabel chapters[]={{"txt_title_000_move",L"A. Moving"},{"txt_title_001_target",L"B. Targeting"},
        {"txt_title_002_attack",L"C. Attacking"},{"txt_title_003_exskill",L"D. Using EX Skills"},
        {"txt_title_004_summon",L"E. Summoning"},{"txt_title_005_defence",L"F. Evading & Defending"},
        {"txt_title_006_cancel",L"G. Canceling"}};
    std::wstring category=L"Category unavailable";for(const auto& c:chapters)if(chapter->texture==c.path){category=c.text;break;}
    ScreenSnapshot result;result.id=chapter->owner?chapter->owner:chapter->root;result.title=L"Missions";
    result.modal=true;result.initialSettleMs=300;
    // A category is a selection inside this layout, not another screen entry.
    result.items.push_back({chapter->pointer,category,true,false});
    auto find=[&](const std::string& path){return OwnedPane(panes,result.id,path);};
    const auto* reward=find(base+"Null_clr_reward/base_txt_clrrwrd/TextBox_reward_clear");
    const auto rewardText=reward?CleanText(reward->text):std::wstring{};
    const int conditionFocus=chapter->missionFocus==4&&chapter->missionRow>=0&&chapter->missionRow<7?chapter->missionRow+1:-1;
    const auto menuOwner=chapter->missionCategoryOwner;
    for(int index=0;menuOwner&&index<7;++index) {
        const auto suffix=std::string("000")+std::to_string(index),row="Null_customize_menu/Null_menu_"+suffix+"/";
        const auto* name=OwnedPane(panes,menuOwner,row+"Txt_menu_"+suffix);if(!name||CleanText(name->text).empty())continue;
        const bool focused=chapter->missionFocus==3&&chapter->missionCategory==index;
        result.items.push_back({name->pointer,name->text,true,focused});
    }
    if(const auto* p=find(base+"Null_mssion_title/Null_comp/TextBox_reward_comp")) {
        const auto value=CleanText(p->text);
        result.items.push_back({p->pointer,L"Completion Reward. "+(value.empty()?L"unavailable":value),true,false,true});
    }
    for(int index=1;index<=7;++index) {
        const auto suffix=(index<10?std::string("0"):std::string{})+std::to_string(index),row=base+"Null_list_ALL/btn_choice_"+suffix+"/";
        const auto* name=find(row+"TextBox_mission_"+suffix);const auto* progress=find(row+"TextBox_progress_"+suffix);
        if(!name&&!progress)continue;
        std::wstring text=L"Condition";
        if(const auto* number=find(row+"TextBox_nom_mission_"+suffix);number&&!CleanText(number->text).empty())text+=L" "+CleanText(number->text);
        AddHelp(text,name&&!CleanText(name->text).empty()?CleanText(name->text):L"Name unavailable");
        const auto value=progress?CleanText(progress->text):std::wstring{};AddHelp(text,L"Progress "+(value.empty()?L"unavailable":value));
        if(const auto* complete=find(row+"icon_clear_"+suffix);complete&&complete->texture=="icon_clear")AddHelp(text,L"Complete");
        result.items.push_back({name?name->pointer:progress->pointer,text,true,index==conditionFocus});
    }
    if(reward){
        const auto text=L"Reward. "+(rewardText.empty()?L"unavailable":rewardText);
        result.items.push_back({reward->pointer,text,true,false,true});AddHelp(result.help,text);
    }
    for(const auto& path:{base+"base_info_list/hukidashi/TextBox_mogli",base+"base_info_list/TextBox_mission_info"})
        if(const auto* p=find(path);p&&!CleanText(p->text).empty()) {
            result.items.push_back({p->pointer,p->text,true,false});AddHelp(result.help,p->text);
        }
    for(const auto& p:panes)if(p.alpha&&p.path=="message_window/mes_win_a/fnt_mes"&&!CleanText(p.text).empty()) {
        result.items.push_back({p.pointer,p.text,true,false});break;
    }
    if(chapter->missionFocus<0)result.items.push_back({chapter->pointer,L"Selection unavailable",true,false});
    return result;
}
std::wstring HudDigits(const std::vector<NativePane>& panes,std::uintptr_t owner,const std::vector<std::string>& paths,
    const char* texture,const char* alternative=nullptr,bool leading=true) {
    std::wstring digits;
    for(const auto& path:paths) {
        const auto* p=OwnedPane(panes,owner,path);
        if(!p){if(leading&&digits.empty())continue;return L"unavailable";}
        if((p->texture!=texture&&(!alternative||p->texture!=alternative))||p->valueSourceTexture!=p->texture||p->displayedValue<0||p->displayedValue>9)return L"unavailable";
        digits+=static_cast<wchar_t>(L'0'+p->displayedValue);
    }
    return digits.empty()?L"unavailable":digits;
}
bool ObjectivePath(const std::string& path,int& row,int& role) {
    row=-1;role=0;
    if(path=="Null_mission_text/Null_mission_allclear/txt_misson_allclear"){role=4;return true;}
    for(int i=0;i<3;++i) {
        const auto suffix=std::string("0")+std::to_string(i+1),base="Null_mission_text/Null_mission_"+suffix+"/";
        if(path==base+"misson_base_"+suffix+"/TextBox_misson_"+suffix)role=1;
        else if(path==base+"misson_base_"+suffix+"/TextBox_misson_clear_"+suffix)role=2;
        else if(path==base+"txt_clear_"+suffix+"/txt_misson_clear_"+suffix)role=3;
        else if(path==base+"icon_gem_"+suffix+"/icon_check_gem_eff_"+(i==1?"_":"")+suffix)role=5;
        if(role){row=i;return true;}
    }
    return false;
}
ScreenSnapshot PracticeObjectives(const std::vector<NativePane>& panes);
ScreenSnapshot CombatAnnouncementScreen(const std::vector<NativePane>& panes) {
    const NativePane* anchor=nullptr;int count=0;
    auto primary=[](const NativePane& p) {
        return p.path=="txt_missonstart/txt_tutorial_missonstart"||
            p.path=="txt_tutorialclear/txt_tutorial_tutorialclear1"||p.path=="txt_failed/txt_tutorial_failed";
    };
    for(const auto& p:panes)if(p.alpha&&primary(p)) {
        if(p.tutorialBannerOwner&&(p.tutorialBannerState==0||p.tutorialBannerState==3))continue;
        if(!anchor)anchor=&p;++count;
    }
    if(!anchor)return {};
    const auto owner=anchor->owner?anchor->owner:anchor->root;
    ScreenSnapshot result;result.id=owner^static_cast<std::uintptr_t>(anchor->tutorialBannerEpoch*0x9E3779B185EBCA87ull);
    if(!result.id)result.id=owner?owner:anchor->pointer;
    // Fade-in frames quarantine the underlay quietly until the primary art
    // and every ancestor are opaque. Closing/idle copies never name a banner.
    const bool ready=anchor->alpha==255&&count==1&&anchor->tutorialKind==0&&anchor->tutorialOwner&&
        (anchor->tutorialState==6||anchor->tutorialState==0x14)&&anchor->tutorialBannerOwner==owner&&owner&&
        anchor->tutorialBannerControl&&anchor->tutorialBannerEpoch&&anchor->tutorialBannerReady&&
        (anchor->tutorialBannerState==1||anchor->tutorialBannerState==2)&&!(anchor->flags&0x40);
    std::wstring announcement;
    if(ready) {
        if(anchor->path=="txt_missonstart/txt_tutorial_missonstart"&&anchor->texture=="txt_tutorial_missionstart")announcement=L"Begin";
        if(anchor->path=="txt_tutorialclear/txt_tutorial_tutorialclear1"&&anchor->texture=="txt_tutorial_tutorialclear")announcement=L"Tutorial complete";
        if(anchor->path=="txt_failed/txt_tutorial_failed"&&anchor->texture=="txt_tutorial_failed")announcement=L"Failed";
    }
    if(announcement.empty()&&anchor->alpha==255)announcement=L"Announcement unavailable";
    result.help=announcement;
    // Keep this occurrence's title stable while it fades. An item delta reads
    // only newly opaque artwork instead of repeating an unchanged COMPLETE.
    if(!announcement.empty())result.items.push_back({anchor->pointer^static_cast<std::uintptr_t>(anchor->tutorialBannerEpoch*0x9E3779B185EBCA87ull),
        announcement,true,false,true});
    // The smaller COMPLETE image can coexist with the banner, including its
    // fade-in. Preserve that independent receipt without reviving goals/HUD.
    if(count==1&&anchor->tutorialOwner&&anchor->tutorialBannerOwner==owner&&
        anchor->tutorialBannerControl&&anchor->tutorialBannerEpoch&&
        (anchor->tutorialBannerState==1||anchor->tutorialBannerState==2)) {
        const NativePane* complete=nullptr;int completeCount=0;
        for(const auto& p:panes)if(p.alpha&&p.path=="Null_mission_text/Null_mission_allclear/txt_misson_allclear") {
            complete=&p;++completeCount;
        }
        if(completeCount==1&&complete->tutorialOwner==anchor->tutorialOwner&&complete->tutorialState==anchor->tutorialState) {
            const auto objectives=PracticeObjectives(panes);
            for(const auto& item:objectives.items)if(item.visible&&item.text==L"Objectives complete") {
                result.items.push_back(item);AddHelp(result.help,item.text);
            }
        }
    }
    return result;
}
ScreenSnapshot PracticeObjectives(const std::vector<NativePane>& panes) {
    const NativePane* anchor=nullptr;bool ambiguous=false;
    auto valid=[](const NativePane& p) {
        return p.tutorialKind==0&&p.tutorialState==6&&p.tutorialOwner&&p.tutorialObjectiveReady&&p.tutorialObjectiveOwner&&
            p.tutorialObjectiveOwner==(p.owner?p.owner:p.root)&&p.tutorialObjectiveHead&&p.tutorialObjectiveEpoch;
    };
    auto completed=[](const NativePane& p) {
        return p.alpha==255&&!(p.flags&0x40)&&p.tutorialKind==0&&(p.tutorialState==6||p.tutorialState==0x14)&&
            p.tutorialOwner&&p.tutorialObjectiveOwner==(p.owner?p.owner:p.root)&&p.tutorialObjectiveOwner&&
            p.tutorialObjectiveHead&&p.tutorialObjectiveEpoch&&p.tutorialCompletionReady&&p.tutorialCompletionEpoch&&p.tutorialObjectivesComplete&&
            p.tutorialObjectiveRole==4&&p.tutorialObjectiveRow==-1&&
            p.path=="Null_mission_text/Null_mission_allclear/txt_misson_allclear"&&p.texture=="txt_misson_allclear";
    };
    for(const auto& p:panes)if(p.alpha) {
        int row=-1,role=0;if(!ObjectivePath(p.path,row,role))continue;
        if(anchor&&(p.owner?p.owner:p.root)!=(anchor->owner?anchor->owner:anchor->root))ambiguous=true;
        if(!anchor||(!(valid(*anchor)||completed(*anchor))&&(valid(p)||completed(p))))anchor=&p;
    }
    if(!anchor)return {};
    const auto owner=anchor->owner?anchor->owner:anchor->root;
    const auto generation=static_cast<std::uintptr_t>(anchor->tutorialObjectiveEpoch*0x9E3779B185EBCA87ull);
    ScreenSnapshot result;result.id=owner^generation;result.title=L"Objectives";
    auto add=[&](std::uintptr_t pointer,const std::wstring& text) {
        result.items.push_back({pointer^generation,text,true,false,true});AddHelp(result.help,text);
    };
    auto addComplete=[&](const NativePane& p) {
        const auto id=p.pointer^static_cast<std::uintptr_t>(p.tutorialCompletionEpoch*0x9E3779B185EBCA87ull);
        result.items.push_back({id,L"Objectives complete",true,false,true});AddHelp(result.help,L"Objectives complete");
    };
    if(ambiguous) {add(owner,L"Objective unavailable");return result;}
    if(!valid(*anchor)) {
        int count=0;const NativePane* complete=nullptr;
        for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==owner&&
            p.path=="Null_mission_text/Null_mission_allclear/txt_misson_allclear"){++count;complete=&p;}
        if(count==1&&complete&&completed(*complete))addComplete(*complete);
        else add(owner,L"Objective unavailable");
        return result;
    }
    auto current=[&](const NativePane& p) {
        const bool dimmed=p.tutorialObjectiveRole==2&&p.tutorialObjectiveState>=2&&p.tutorialObjectiveState<=4;
        return p.alpha==(dimmed?153:255)&&(p.owner?p.owner:p.root)==owner&&valid(p)&&p.tutorialOwner==anchor->tutorialOwner&&
            p.tutorialObjectiveHead==anchor->tutorialObjectiveHead&&p.tutorialObjectiveEpoch==anchor->tutorialObjectiveEpoch;
    };
    for(int i=0;i<3;++i) {
        const NativePane* body=nullptr;bool visible=false,duplicate=false;
        for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==owner) {
            int row=-1,role=0;if(!ObjectivePath(p.path,row,role)||row!=i)continue;
            visible=true;
            if((role!=1&&role!=2)||!current(p)||p.tutorialObjectiveRole!=role||p.tutorialObjectiveRow!=i||
                (role==1?p.tutorialObjectiveState!=1:p.tutorialObjectiveState<2||p.tutorialObjectiveState>4))continue;
            if(body&&body->pointer!=p.pointer)duplicate=true;body=&p;
        }
        if(!visible)continue;
        const auto label=L"Objective "+std::to_wstring(i+1)+L". ";
        if(!body||duplicate){add(owner+i+1,label+L"Text unavailable");continue;}
        bool unresolved=false;const auto words=CleanText(body->text,&unresolved);
        auto text=label+(words.empty()||unresolved?L"Text unavailable":words);
        if(body->tutorialObjectiveState>=2) {
            std::array<const NativePane*,2> marks{};bool multiple=false;
            for(const auto& p:panes) {
                int row=-1,role=0;if(!ObjectivePath(p.path,row,role)||row!=i||(role!=3&&role!=5))continue;
                if(current(p)&&p.tutorialObjectiveRole==role&&p.tutorialObjectiveRow==i&&
                    p.tutorialObjectiveState==body->tutorialObjectiveState&&
                    p.texture==(role==3?"txt_misson_clear":"misson_check_gem_eff")) {
                    auto& mark=marks[role==3?0:1];
                    if(mark&&mark->pointer!=p.pointer)multiple=true;mark=&p;
                }
            }
            AddHelp(text,(marks[0]||marks[1])&&!multiple?L"Cleared":L"Completion mark unavailable");
        }
        add(body->pointer,text);
    }
    const NativePane* complete=nullptr;bool duplicateComplete=false;
    for(const auto& p:panes)if(p.alpha&&(p.owner?p.owner:p.root)==owner&&
        p.path=="Null_mission_text/Null_mission_allclear/txt_misson_allclear") {
        if(complete&&complete->pointer!=p.pointer)duplicateComplete=true;complete=&p;
    }
    if(complete) {
        if(!duplicateComplete&&current(*complete)&&complete->tutorialObjectiveRole==4&&complete->tutorialObjectiveRow==-1&&
            complete->tutorialObjectivesComplete&&complete->tutorialCompletionEpoch&&complete->texture=="txt_misson_allclear")addComplete(*complete);
        else add(complete->pointer,L"Completion mark unavailable");
    }
    if(result.items.empty())add(owner,L"Objective unavailable");
    return result;
}
ScreenSnapshot BattleScreen(const std::vector<NativePane>& panes) {
    const std::string hp="Null_ALL/my_base_02/Null_num_hp/num_hp_",clock="Null_Battle_00/Null_time/Null_number/";
    const NativePane* own=nullptr,*timer=nullptr;
    for(const auto& p:panes)if(p.alpha) {
        if(p.path==hp+"4"&&p.texture=="num_hp_b"&&(!own||p.lastSeen>own->lastSeen))own=&p;
        if((p.path==clock+"clock_normal/clock_num_nml_03"||p.path==clock+"clock_red/clock_num_red_04"||
            ((p.path==clock+"clock_mugen"||p.path=="Null_Battle_00/Null_time/clock_mugen")&&p.texture=="clock_mugen"))&&
            (!timer||p.lastSeen>timer->lastSeen))timer=&p;
    }
    if(!own)return {};
    const auto owner=own->owner?own->owner:own->root;
    ScreenSnapshot result;result.id=owner;result.title=L"Battle";
    result.items.push_back({own->pointer,L"HP "+HudDigits(panes,owner,{hp+"7",hp+"6",hp+"5",hp+"4"},"num_hp_b"),true,false,true,true});
    const std::vector<std::string> bravery={"Null_ALL/Null_num_brv1000/num_brv_w1000","Null_ALL/Null_num_brv100/num_brv_w100",
        "Null_ALL/Null_num_brv10/num_brv_w10","Null_ALL/Null_num_brv/num_brv_w"};
    result.items.push_back({own->pointer,L"Bravery "+HudDigits(panes,owner,bravery,"common_num_brv_w","common_num_brv_p"),true,false,false,true});
    if(timer) {
        const auto clockOwner=timer->owner?timer->owner:timer->root;
        std::wstring text=L"Time remaining unavailable";
        if(timer->texture=="clock_mugen")text=L"No time limit";
        else if(timer->path==clock+"clock_normal/clock_num_nml_03") {
            const auto prefix=clock+"clock_normal/clock_num_nml_";
            const auto digits=HudDigits(panes,clockOwner,{prefix+"03",prefix+"02",prefix+"01"},"clock_num_normal_01",nullptr,false);
            if(digits.size()==3&&digits[1]<=L'5')text=L"Time remaining "+std::wstring(1,digits[0])+L" minutes "+
                std::to_wstring((digits[1]-L'0')*10+digits[2]-L'0')+L" seconds";
        } else {
            const auto prefix=clock+"clock_red/clock_num_red_";
            const auto digits=HudDigits(panes,clockOwner,{prefix+"04",prefix+"03",prefix+"02",prefix+"01"},"clock_num_red_01",nullptr,false);
            if(digits.size()==4)text=L"Time remaining "+std::to_wstring((digits[0]-L'0')*10+digits[1]-L'0')+L"."+digits.substr(2)+L" seconds";
        }
        result.items.push_back({timer->pointer,text,true,false,false,true});
        if(const auto* bonus=OwnedPane(panes,clockOwner,"Null_mpbrv_prg/Null_BB_base/fnt_breakbonus");bonus&&bonus->texture=="fnt_breakbonus") {
            const std::string base="Null_mpbrv_prg/Null_num_BB_ALL/Null_num_BB_";
            const auto value=HudDigits(panes,clockOwner,{base+"04/num_mpbrv_1000",base+"03/num_mpbrv_100",base+"02/num_mpbrv_10",base+"01/num_mpbrv_1"},"common_num_brv_w");
            result.items.push_back({bonus->pointer,L"Break Bonus "+value,true,false,false,true});
        }
    } else result.items.push_back({own->pointer,L"Time remaining unavailable",true,false,false,true});
    if(timer) {
        const auto topOwner=timer->owner?timer->owner:timer->root;
        constexpr const char* stocks[]={"Null_Battle_00/life_gauge_frame/tp_gauge_02/life_gauge_blue",
            "Null_Battle_00/life_gauge_frame/life_gauge_base_r/life_gauge_red"};
        constexpr const char* summons[]={"Null_Battle_00/Null_summon_ALL_b/icon_summon_b","Null_Battle_00/Null_summon_ALL_r/icon_summon_r"};
        constexpr TitleLabel summonNames[]={{"icon_summon_ale",L"Alexander"},{"icon_summon_bah",L"Bahamut"},
            {"icon_summon_ifr",L"Ifrit"},{"icon_summon_ifrit",L"Ifrit"},{"icon_summon_lev",L"Leviathan"},
            {"icon_summon_odi",L"Odin"},{"icon_summon_ram",L"Ramuh"},{"icon_summon_siv",L"Shiva"},{"icon_summon_randam",L"???"}};
        for(int team=0;team<2;++team) {
            if(const auto* p=OwnedPane(panes,topOwner,stocks[team])) {
                if(p->stockFormat==1) {
                    const bool valid=p->alpha==255&&p->opaqueAncestors&&p->texture=="tp_gauge_mask"&&p->valueSourceTexture==p->texture&&p->coreHealthPercent>=0&&p->coreHealthPercent<=100;
                    result.items.push_back({p->pointer,std::wstring(team?L"Enemy core health ":L"Your core health ")+
                        (valid?L"about "+std::to_wstring(p->coreHealthPercent)+L" percent":L"unavailable"),true,false,true});
                } else {
                    const bool valid=p->stockFormat==0&&p->texture=="tp_gauge_mask"&&p->valueSourceTexture==p->texture&&p->displayedValue>=0&&p->displayedValue<=3;
                    result.items.push_back({p->pointer,std::wstring(team?L"Enemy team stocks ":L"Your team stocks ")+
                        (valid?std::to_wstring(p->displayedValue):L"unavailable"),true,false,true});
                }
            }
            if(const auto* p=OwnedPane(panes,topOwner,summons[team])) {
                std::wstring name=L"Name unavailable";for(const auto& s:summonNames)if(p->texture==s.path){name=s.text;break;}
                const auto label=std::wstring(team?L"Enemy summon. ":L"Your summon. ")+name;
                std::wstring state=L"Gauge unavailable";
                const bool captured=p->valueSourceTexture==p->texture;
                if(captured&&p->summonState>=2&&p->summonState<=4)state=L"Ready";
                else if(captured&&(p->summonState==5||p->summonState==6))state=L"Gauge resetting";
                else if(captured&&p->summonState==1)state=L"Charging";
                result.items.push_back({p->pointer,label+L". "+state,true,false,true});
                if(captured&&p->summonState==1)result.items.push_back({p->pointer,label+L". Gauge "+
                    (p->displayedValue>=0&&p->displayedValue<=100?std::to_wstring(p->displayedValue)+L" percent":L"unavailable"),true,false,false,true});
            }
        }
    }
    constexpr const char* skillPaths[]={"Null_ALL/Null_skill_ALL/Null_my_skill_l/icon_skill_ex_00",
        "Null_ALL/Null_skill_ALL/Null_my_skill_s/icon_skill_ex_00_000","Null_ALL/Null_skill_ALL/Null_my_skill_s2/icon_skill_ex_00_0002"};
    constexpr const wchar_t* skillSlots[]={L"EX skill",L"EX skill 1",L"EX skill 2"};
    for(int index=0;index<3;++index)if(const auto* p=OwnedPane(panes,owner,skillPaths[index])) {
        std::wstring name=L"Name unavailable";
        for(const auto& skill:skillLabels)if(skill.id==p->skillId&&p->texture==skill.icon){name=*skill.name?skill.name:L"Unnamed skill";break;}
        std::wstring state=L"State unavailable";
        switch(p->skillState) {
        case 0:state=L"Charging";break;
        case 1:state=L"Transitioning";break;
        case 2:case 3:case 5:case 6:state=L"Ready";break;
        case 4:state=L"Follow-up pending";break;
        case 7:state=L"Cooldown starting";break;
        }
        result.items.push_back({p->pointer,std::wstring(skillSlots[index])+L". "+name+L". "+state,true,false,true});
        if(p->skillState==0)result.items.push_back({p->pointer,name+L". Recharge "+
            (p->skillPercent>=0&&p->skillPercent<=100?std::to_wstring(p->skillPercent)+L" percent":L"unavailable"),true,false,false,true});
    }
    AddCombatHud(result,panes,*own);
    return result;
}
}
static ScreenSnapshot MapScreen(const std::vector<NativePane>& panes,NativePresentation presentation,
    const NativeDialogReceipt& dialog,BriefingHpHistory* briefingHp) {
    ScreenSnapshot result;
    auto commonDialog=CommonDialogScreen(panes,dialog);
    if(commonDialog.id) {
        ReadFirstRunSaveNotice(panes,dialog,commonDialog);
        return commonDialog;
    }
    auto firstRun=FirstRunSetupScreen(panes);if(firstRun.id)return firstRun;
    if(std::any_of(panes.begin(),panes.end(),TutorialWindowPane))return TutorialWindowScreen(panes);
    auto playerNameIntro=FirstRunPlayerNameScreen(panes);if(playerNameIntro.id)return playerNameIntro;
    auto missingTutorial=MissingTutorialWindow(panes);if(missingTutorial.id)return missingTutorial;
    if(std::any_of(panes.begin(),panes.end(),MoveListPane))return WithControls(panes,MoveListScreen(panes),true);
    auto missions=MissionsScreen(panes);if(missions.id)return WithControls(panes,std::move(missions),true);
    auto reward=RewardScreen(panes);if(reward.id)return reward;
    auto pause=CombatPauseScreen(panes);if(pause.id)return pause;
    auto announcement=CombatAnnouncementScreen(panes);if(announcement.id)return announcement;
    auto continuing=ContinueScreen(panes);if(continuing.id)return WithControls(panes,std::move(continuing),true);
    auto results=ResultsScreen(panes);if(results.id)return WithControls(panes,std::move(results));
    // Combat draws its Tutorial menu over the battle HUD. Menu transitions
    // also retain row pictures briefly; TutorialScreen withholds old labels.
    const bool tutorialHeader=std::any_of(panes.begin(),panes.end(),[](const auto& p){return p.alpha&&p.path=="header/hdr_txt"&&p.texture=="hdr_txt_tutorial";});
    const bool moveListHeader=std::any_of(panes.begin(),panes.end(),[](const auto& p){return p.alpha&&p.path=="header/hdr_txt"&&p.texture=="hdr_txt_comlist";});
    if(moveListHeader)for(const auto& p:panes)if(p.alpha&&MoveListRow(p)>=0) {
        // Exact Move Lists header/grid paths identify a missing-receipt screen.
        // Do not infer its selection or allow its scrolling preview to leak.
        result.id=p.owner?p.owner:p.root;result.title=L"Move Lists";
        result.items.push_back({result.id,L"Character selection unavailable",true,true});
        result.help=L"Move list text unavailable";result.items.push_back({result.id+1,result.help,true,false});
        return WithControls(panes,std::move(result),true);
    }
    if(std::any_of(panes.begin(),panes.end(),[&](const auto& p){return p.alpha&&TutorialRow(p)>=0&&
        (tutorialHeader||(p.tutorialOwner&&(p.owner?p.owner:p.root)==p.tutorialOwner&&p.tutorialState>=0));}))return WithControls(panes,TutorialScreen(panes));
    auto objectives=PracticeObjectives(panes),battle=BattleScreen(panes);
    if(battle.id) {
        if(objectives.id) {battle.items.insert(battle.items.begin(),objectives.items.begin(),objectives.items.end());AddHelp(battle.help,objectives.help);}
        return battle;
    }
    if(objectives.id)return objectives;
    auto characters=CharacterChoicesScreen(panes);if(characters.id)return WithControls(panes,std::move(characters),true);
    auto characterSelection=CharacterSelectionScreen(panes);if(characterSelection.id)return WithControls(panes,std::move(characterSelection));
    auto battleSet=BattleSetScreen(panes);if(battleSet.id)return WithControls(panes,std::move(battleSet));
    auto choices=RuleChoicesScreen(panes);if(choices.id)return WithControls(panes,std::move(choices),true);
    auto trials=GauntletTrials(panes);if(trials.id)return WithControls(panes,std::move(trials));
    auto stage=StageScreen(panes);if(stage.id)return WithControls(panes,std::move(stage));
    auto firstSummon=FirstSummonScreen(panes);if(firstSummon.id)return firstSummon;
    auto summon=SummonScreen(panes);if(summon.id)return WithControls(panes,std::move(summon));
    auto briefing=BriefingScreen(panes,briefingHp);if(briefing.id)return WithControls(panes,std::move(briefing),true);
    if(std::any_of(panes.begin(),panes.end(),[](const auto& pane){return pane.alpha&&!pane.text.empty()&&StartsWith(pane.path,"Null_option/");}))return WithControls(panes,OptionsScreen(panes));
    std::array<const NativePane*,4> titleRows{};
    const NativePane* focus=nullptr;int focusIndex=-1;
    for(const auto& pane:panes) {
        if(!pane.alpha)continue;
        bool selected=false;int index=TitleIndex(pane,selected);if(index<0)continue;
        if(!titleRows[index]||pane.lastSeen>titleRows[index]->lastSeen)titleRows[index]=&pane;
        if(selected&&(!focus||pane.lastSeen>focus->lastSeen||
            (pane.lastSeen==focus->lastSeen&&pane.alpha>focus->alpha))) {focus=&pane;focusIndex=index;}
    }
    if(std::any_of(titleRows.begin(),titleRows.end(),[](auto p){return p!=nullptr;})) {
        result.title=L"Title menu";
        for(size_t i=0;i<titleRows.size();++i)if(auto pane=titleRows[i]) {
            if(!result.id)result.id=pane->owner?pane->owner:pane->root;
            result.items.push_back({pane->pointer,titleLabels[i].text,true,static_cast<int>(i)==focusIndex});
        }
        return WithControls(panes,std::move(result));
    }
    if(std::any_of(panes.begin(),panes.end(),[](const auto& pane){bool selected=false;return pane.alpha&&ModeIndex(pane,selected)>=0;}))return WithControls(panes,ModeScreen(panes));
    auto participant=ParticipantScreen(panes);if(participant.id)return WithControls(panes,std::move(participant));
    auto rules=RulesScreen(panes);if(rules.id)return WithControls(panes,std::move(rules));
    auto logo=StartupLogo(panes);if(logo.id)return logo;
    if(presentation.id&&presentation.opening) {
        result.id=presentation.id;result.title=L"Opening sequence";return result;
    }
    bool unknownMoveText=false;
    for(const auto& pane:panes)if(pane.alpha&&!CleanText(pane.text).empty()) {
        // This resource is a scrolling command list in Tutorial and Briefing.
        // Receipt loss must never turn unverified clipped text into speech.
        if(StartsWith(pane.path,"Null_comlist_all/")){unknownMoveText=true;continue;}
        if(TutorialBriefingCardPath(pane.path)||BriefingDetailsPath(pane.path))continue;
        if(!result.id)result.id=pane.owner?pane.owner:pane.root;
        result.items.push_back({pane.pointer,pane.text,true,false});
    }
    if(unknownMoveText) {
        if(!result.id)for(const auto& p:panes)if(p.alpha&&StartsWith(p.path,"Null_comlist_all/")){result.id=p.owner?p.owner:p.root;break;}
        result.items.push_back({result.id,L"Move list text unavailable",true,false});
        AddHelp(result.help,L"Move list text unavailable");
    }
    return result;
}
ScreenSnapshot BuildScreen(const std::vector<NativePane>& panes,NativePresentation presentation,
    const NativeDialogReceipt& dialog,BriefingHpHistory* briefingHp) {
    auto screen=MapScreen(panes,presentation,dialog,briefingHp);
    if(briefingHp&&screen.briefingCapture!=2)*briefingHp={};
    return screen;
}
}
