#include "reader.h"
#include "pane.h"
#include "dialog.h"
#include <iostream>
using namespace a11y;
static int failures=0;
static void check(bool ok,const char* message) {
    if(!ok){++failures;std::cerr<<message<<'\n';}
}
static NativePane pane(std::uintptr_t pointer,std::uintptr_t owner,const char* path,const wchar_t* text=L"") {
    NativePane p;p.pointer=pointer;p.owner=owner;p.path=path;p.text=text;
    p.textPane=*text!=0;p.alpha=255;p.opaqueAncestors=true;return p;
}
int main() {
    // The actual Missions replay differed only in device-resolved instructions
    // and footer text. Unchanged choices must not be spoken again.
    {
    Reader reader;ScreenSnapshot menu;menu.id=70;menu.title=L"Missions";menu.modal=true;
    menu.items={{701,L"A. Moving",true,true},{702,L"B. Targeting",true,false},
        {703,L"Left mouse button Confirm Right mouse button Return",true,false}};
    const auto first=reader.Update(menu);
    check(first.find(L"A. Moving")!=std::wstring::npos&&first.find(L"B. Targeting")!=std::wstring::npos,
        "Entry must retain the complete visible modal choices");
    menu.items[2].text=L"B Confirm A Return";
    check(reader.Update(menu)==L"B Confirm A Return",
        "A changed controller caption must not replay unchanged menu choices");
    menu.items[0].focused=false;menu.items[1].focused=true;
    check(reader.Update(menu)==L"B. Targeting",
        "Navigation after the initial reading must speak only the focused choice");
    check(reader.Update(menu).empty(),"An unchanged modal must stay silent");
    check(reader.ReadScreen().find(L"A. Moving")!=std::wstring::npos&&reader.ReadScreen().find(L"B Confirm A Return")!=std::wstring::npos,
        "Manual screen reading must retain every current option and control");
    menu.items.push_back({704,L"Reward. Player icon",true,false,true});
    check(reader.Update(menu)==L"Reward. Player icon",
        "A newly visible important value must be read without repeating old choices");
    reader.Update({});
    check(reader.Update(menu).find(L"A. Moving")!=std::wstring::npos,
        "A genuinely reopened modal must receive its entry reading again");
    }
    {
    Reader reader;ScreenSnapshot notice;notice.id=80;notice.title=L"Message";notice.modal=true;
    notice.items={{801,L"Waiting for response.",true,false},{802,L"Time remaining 12 seconds",true,false,false,true}};
    reader.Update(notice);notice.items[0].text=L"Connection failed.";
    check(reader.Update(notice)==L"Connection failed.",
        "A changed blocking body must speak the new body without replaying the screen heading");
    notice.items[1].text=L"Time remaining 11 seconds";
    check(reader.Update(notice).empty(),"Countdown updates must retain their existing quiet behavior");
    }
    {
    // Native dialog body changes remain essential even if selection changes in
    // the same completed frame. Static Yes/No options must not be repeated.
    NativeDialogReceipt d;d.pointer=100;d.owner=1000;d.body=10;d.state=2;d.kind=2;d.phase=8;
    d.selection=1;d.bodyLength=20;d.epoch=1;d.submitted=true;d.fresh=true;
    auto body=pane(10,1000,"all/choice/TextBox_4line",L"Quit the game?");
    auto yes=pane(11,1000,"all/btn_choice_01/TextBox_choice_01",L"Yes");
    auto no=pane(12,1000,"all/btn_choice_02/TextBox_choice_02",L"No");
    Reader reader;reader.Update(CommonDialogScreen({body,yes,no},d));
    body.text=L"Return to the title screen?";d.selection=0;
    const auto change=reader.Update(CommonDialogScreen({body,yes,no},d));
    check(change.find(L"Yes")!=std::wstring::npos&&change.find(L"Return to the title screen?")!=std::wstring::npos&&change.find(L"No")==std::wstring::npos,
        "Changed dialog body and focus must both be read without unchanged alternatives");
    }
    {
    // Live/native 107C90 identifies a category change within one Missions
    // layout, rather than entry into a new screen.
    auto header=pane(440,23000,"header/hdr_txt");header.texture="hdr_txt_mission_sele";
    auto chapter=pane(441,23000,"Null_mission_all/Null_mission/win_mission_list/Null_mssion_title/txt_title");
    chapter.texture="txt_title_000_move";chapter.missionFocus=3;chapter.missionCategory=0;
    chapter.missionRow=0;chapter.missionCategoryOwner=24000;
    auto moving=pane(442,24000,"Null_customize_menu/Null_menu_0000/Txt_menu_0000",L"A. Moving");
    auto targeting=pane(443,24000,"Null_customize_menu/Null_menu_0001/Txt_menu_0001",L"B. Targeting");
    Reader reader;reader.Update(BuildScreen({header,chapter,moving,targeting}));
    chapter.texture="txt_title_001_target";chapter.missionCategory=1;
    check(reader.Update(BuildScreen({header,chapter,moving,targeting}))==L"B. Targeting",
        "Moving to a different Missions category must not restart the full options reading");
    check(reader.ReadScreen().find(L"A. Moving")!=std::wstring::npos&&reader.Repeat()==L"B. Targeting",
        "Concise automatic navigation must retain current full-screen and Repeat information");
    chapter.texture="txt_title_000_move";chapter.missionCategory=0;
    auto completion=pane(444,23000,"Null_mission_all/Null_mission/win_mission_list/Null_mssion_title/Null_comp/TextBox_reward_comp",L"Unknown Lands (Original)");
    check(reader.Update(BuildScreen({header,chapter,moving,targeting,completion}))==L"A. Moving. Completion Reward. Unknown Lands (Original)",
        "A changed completion reward must accompany category focus without rereading other categories");
    }
    {
    auto category=pane(910,1000,"Null_window_all/window_base_00/TextBox_category",L"Player Name");
    auto title=pane(911,1000,"Null_window_all/TextBox_misson_title",L"Outline");
    auto body=pane(912,1000,"Null_window_all/TextBox_sentence_outgame",L"Displayed explanation.");
    auto number=pane(913,1000,"Null_window_all/TextBox_slash/TextBox_elements",L"1");
    auto count=pane(914,1000,"Null_window_all/TextBox_slash/TextBox_denominator",L"3");
    auto caption=pane(915,1000,"Null_window_all/TextBox_caption",L"Right mouse button Return");
    std::vector<NativePane> pages={category,title,body,number,count,caption};
    for(auto& p:pages) {
        p.tutorialOwner=2000;p.tutorialKind=1;p.tutorialState=5;p.tutorialWindowOwner=1000;
        p.tutorialWindowState=2;p.tutorialPage=0;p.tutorialPageCount=3;p.tutorialWindowEpoch=1;
        p.tutorialReturnCode=0x29;p.tutorialReturnType=1;p.tutorialReturnVariant=0;
    }
    Reader reader;auto firstPage=BuildScreen(pages);
    reader.Observe(firstPage,1000);
    check(reader.Observe(firstPage,1240).find(L"Player Name. Outline. Page 1 of 3. Displayed explanation.")!=std::wstring::npos,
        "An initial native instruction page must receive its complete entry reading");
    reader.Observe({},1300); // The closing gap is too short to commit.
    for(auto& p:pages)p.tutorialWindowEpoch=2;
    const auto reopened=BuildScreen(pages);
    check(reader.Observe(reopened,1380).empty(),"A reopened page must still respect native entry settling");
    check(reader.Observe(reopened,1620).find(L"Player Name. Outline. Page 1 of 3. Displayed explanation.")!=std::wstring::npos,
        "A same-page new opening must read once even when every pointer and word is reused");
    check(reader.Observe(reopened,1700).empty(),"That new opening must not repeat on unchanged frames");
    }
    std::cout<<"Automatic speech checks: "<<failures<<" failures\n";
    return failures?1:0;
}
