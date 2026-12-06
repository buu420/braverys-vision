#include "reader.h"
#include "text.h"
#include <iostream>
#include <stdexcept>

static void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
int main() {
    try {
        {
        a11y::Reader timer;
        a11y::ScreenSnapshot notice;notice.id=70;notice.title=L"Message";notice.modal=true;
        notice.items={{701,L"Waiting for response.",true,false},{702,L"Time remaining 12 seconds",true,false,false,true}};
        require(timer.Update(notice)==L"Message. Waiting for response.","A changing modal countdown must be available on request without adding automatic chatter");
        notice.items[1].text=L"Time remaining 11 seconds";
        require(timer.Update(notice).empty(),"A countdown tick must not repeat the entire blocking notice");
        require(timer.ReadScreen()==L"Message. Waiting for response. Time remaining 11 seconds","The full-screen command must retain the current drawn countdown");
        notice.items[0].text=L"Connection failed.";
        require(timer.Update(notice)==L"Connection failed.","A changed modal body must still announce once while its countdown remains on request");
        }
        require(a11y::CleanText(L"^00~CHANGE_COLOR,YELLOW~Warning^00~CHANGE_COLOR,RESET~\n\nHello") == L"Warning. Hello", "Engine color tags and paragraph breaks must be readable");
        require(a11y::CleanText(L"Press ^00~DRAW_TEXTURE,BUTTON_X~ to continue") == L"Press X to continue", "Visible input icons need spoken names");
        require(a11y::CleanText(L"  100%   ready  ") == L"100% ready", "Numbers and percent must remain intact");
        require(a11y::CleanText(L"Ensure that you can see both\nthe left and right images.")==L"Ensure that you can see both the left and right images.","Visual word wrapping cannot insert a sentence break");
        require(a11y::CleanText(L"Fight a series of matches with\nAI opponents.")==L"Fight a series of matches with AI opponents.","Wrapping before an acronym cannot insert a sentence break");
        a11y::SetRenderedIconName(0,L"BUTTON_DECIDE",L"Left mouse button");
        require(a11y::CleanText(L"^00~DRAW_TEXTURE,BUTTON_DECIDE~ Confirm")==L"Left mouse button Confirm","Rendered keyboard icons override logical action names");
        a11y::SetRenderedIconName(3,L"BUTTON_DECIDE",L"B");
        require(a11y::CleanText(L"^00~DRAW_TEXTURE,BUTTON_DECIDE~ Confirm")==L"B Confirm","Device changes must replace the previous rendered glyph");
        a11y::SetRenderedIconName(3,L"BUTTON_TRIANGLE",L"Y");
        a11y::SetRenderedIconName(0,L"BUTTON_DECIDE",L"Left mouse button");
        require(a11y::CleanText(L"^00~DRAW_TEXTURE,BUTTON_TRIANGLE~")!=L"Y","A newly observed device cannot retain stale icons from another device");
        a11y::Reader reader;
        a11y::ScreenSnapshot s;
        s.id = 1; s.title = L"Title menu"; s.items = {{11,L"Start",true,false},{12,L"Options",true,true},{13,L"Secret",false,false}};
        auto first = reader.Update(s);
        require(first.find(L"Options") != std::wstring::npos && first.find(L"Secret") == std::wstring::npos,"Only visible focused menu items should announce");
        require(reader.Update(s).empty(),"Unchanged screen must not repeat");
        s.items[1].focused = false;s.items[0].focused = true;
        require(reader.Update(s) == L"Start", "Native focus change should announce selected label");
        s.items[0].focused=false;
        require(reader.Update(s).empty(),"An idle cursor blink must remain silent");
        require(reader.Repeat()==L"Start","An idle cursor blink must preserve the still-present last selection for repeat");
        s.items[0].focused=true;
        require(reader.Update(s).empty(),"The same cursor returning after a blink cannot interrupt ongoing speech");
        a11y::Reader repeatedLabels;
        a11y::ScreenSnapshot topics;topics.id=60;topics.title=L"Tutorial";
        topics.items={{601,L"Question marks",true,true},{602,L"Question marks",true,false}};
        require(repeatedLabels.Update(topics)==L"Tutorial. Question marks","A displayed unknown topic must keep its literal label");
        topics.items[0].focused=false;topics.items[1].focused=true;
        require(repeatedLabels.Update(topics)==L"Question marks","Moving between distinct topics with identical visible labels must announce the new selection");
        topics.items[1].focused=false;repeatedLabels.Update(topics);topics.items[1].focused=true;
        require(repeatedLabels.Update(topics).empty(),"An identical-label selection returning after a cursor blink must remain silent");
        topics.items[1].focused=false;topics.items.pop_back();repeatedLabels.Update(topics);
        require(repeatedLabels.Repeat()==L"Tutorial. Question marks","A removed selection cannot be retained just because another unfocused row has the same text");
        s.items.clear();s.title=L"Message";s.id=2;s.modal=true;s.items={{21,L"Connection failed. Try again?",true,false},{22,L"Yes",true,false},{23,L"No",true,true}};
        auto dialog=reader.Update(s);
        require(dialog.find(L"Connection failed")!=std::wstring::npos && dialog.find(L"Yes")!=std::wstring::npos && dialog.find(L"No")!=std::wstring::npos,"Blocking modal must read body and choices");
        s.items.erase(s.items.begin()+2);
        require(reader.ReadScreen().find(L"No")!=std::wstring::npos,"Prior snapshot remains valid until update");
        reader.Update(s);
        require(reader.ReadScreen().find(L"No")==std::wstring::npos,"Destroyed or removed items cannot remain in snapshot");
        require(reader.Repeat().find(L"Connection failed")!=std::wstring::npos,"Modal can be repeated even if no focused choice");
        s.id=3;s.title.clear();s.modal=false;s.items={{31,L"Continue",true,true}};
        require(reader.Update(s)==L"Continue","An unnamed screen cannot add leading punctuation to its selected item");
        a11y::Reader settling;
        a11y::ScreenSnapshot partial;
        partial.id=4;partial.title=L"Rounds";partial.modal=true;
        partial.items={{41,L"Single Match",true,false},{42,L"Best of 3",true,false}};
        require(settling.Observe(partial,1000).empty(),"A panel still acquiring its cursor cannot announce a partial state");
        partial.items[0].focused=true;
        require(settling.Observe(partial,1080).empty(),"The initial native cursor must settle before speech");
        require(settling.Observe(partial,1160).empty(),"A single unchanged frame is insufficient to settle a panel");
        auto settled=settling.Observe(partial,1240);
        require(settled.find(L"Rounds.")==0&&settled.find(L"Selected Single Match")!=std::wstring::npos,"The settled popup must announce its complete contents and selection together");
        require(settling.Observe(partial,1320).empty(),"A settled unchanged popup must remain silent");
        partial.items[0].focused=false;partial.items[1].focused=true;
        require(settling.Observe(partial,1400).empty(),"A changing selection must settle before automatic speech");
        require(settling.Repeat()==L"Best of 3","The repeat command must immediately use the current native selection while automatic speech settles");
        require(settling.Observe(partial,1560)==L"Best of 3","A settled new selection must still announce promptly");
        require(settling.Repeat()==L"Best of 3","Settling cannot break the repeat command");
        a11y::Reader liveCards;
        a11y::ScreenSnapshot party;party.id=10;party.title=L"Briefing";
        party.items={{101,L"Participant 1. Nameless Player. Warrior of Light",true,false,true},
            {102,L"Q Details",true,false}};
        liveCards.Update(party);
        party.items.push_back({103,L"Participant 2. Terra Branford. Ready",true,false,true});
        require(liveCards.Update(party)==L"Participant 2. Terra Branford. Ready","A later arriving visible party card must announce without repeating the other cards or controls");
        party.items.push_back({104,L"Chat. It's a pleasure to meet you.",true,false,true});
        require(liveCards.Update(party)==L"Chat. It's a pleasure to meet you.","New visible Briefing chat must be announced automatically");
        party.items.back().text=L"Chat. I'm counting on you.";
        require(liveCards.Update(party)==L"Chat. I'm counting on you.","A chat pane reused for a new message cannot remain silent");
        party.items[0].text=L"Participant 1. Nameless Player. Warrior of Light. Player level 5";
        require(liveCards.Update(party)==party.items[0].text,"Changing a visible card page must announce its new contents");
        require(liveCards.Update(party).empty(),"An unchanged Briefing must remain silent");
        party.items.back().visible=false;
        require(liveCards.Update(party).empty(),"A hidden chat message cannot be announced");
        party.items[1].text=L"F Change Page";
        require(liveCards.Update(party).empty(),"Ordinary nonfocus captions cannot gain automatic update speech");
        a11y::Reader gathering;
        party.id=20;party.initialSettleMs=2000;party.items={{101,L"Participant 1. Warrior of Light",true,false,true}};
        require(gathering.Observe(party,1000).empty()&&gathering.Observe(party,2500).empty(),"The initial Briefing must wait for slowly arriving party cards before starting a long announcement");
        require(gathering.ReadScreen().find(L"Warrior of Light")!=std::wstring::npos,"F2 must read the currently displayed card while the initial automatic announcement settles");
        party.items.push_back({102,L"Participant 2. Y'shtola",true,false,true});
        gathering.Observe(party,2600);
        require(gathering.Observe(party,4599).empty(),"A newly arriving card restarts the initial Briefing settling window");
        const auto gathered=gathering.Observe(party,4600);
        require(gathered.find(L"Warrior of Light")!=std::wstring::npos&&gathered.find(L"Y'shtola")!=std::wstring::npos,"The complete initial party must be announced together");
        party.items[0].text=L"Participant 1. Warrior of Light. Player level 5";
        gathering.Observe(party,5000);
        require(gathering.Observe(party,5160)==party.items[0].text,"After entry, Briefing page changes must retain the normal prompt response");
        a11y::Reader busyEntry;
        party.id=30;
        require(busyEntry.Observe(party,1000).empty(),"A new Briefing begins its collection window");
        for(std::uint64_t now=2000;now<11000;now+=1000) {
            party.help=std::to_wstring(now); // A shared caption keeps changing.
            require(busyEntry.Observe(party,now).empty(),"Briefing collection must still allow late cards to arrive");
        }
        party.help=L"Latest help";
        require(busyEntry.Observe(party,11000).find(L"Warrior of Light")!=std::wstring::npos,"Changing captions cannot indefinitely prevent initial Briefing speech");
        a11y::Reader battleReader;
        a11y::ScreenSnapshot battle;battle.id=40;battle.title=L"Battle";
        battle.items={{401,L"HP 3700",true,false,false,true},{402,L"Bravery 1000",true,false,false,true}};
        require(battleReader.Observe(battle,1000).empty(),"Battle entry begins with the usual short collection window");
        battle.items[1].text=L"Bravery 975";battleReader.Observe(battle,1080);
        battle.items[1].text=L"Bravery 950";
        require(battleReader.Observe(battle,1160).find(L"Bravery 950")!=std::wstring::npos,"Changing HUD digits cannot suppress the initial battle announcement");
        battle.items[0].text=L"HP 3200";battle.items[1].text=L"Bravery 0";
        require(battleReader.Observe(battle,1240).empty(),"Rapid numeric HUD changes must not flood or interrupt speech");
        require(battleReader.ReadScreen().find(L"HP 3200")!=std::wstring::npos&&battleReader.Repeat().find(L"Bravery 0")!=std::wstring::npos,"Reader commands must use the latest visible HUD values even without numeric update speech");
        a11y::Reader missionRewards;
        a11y::ScreenSnapshot mission;mission.id=50;mission.title=L"Missions";mission.modal=true;
        mission.items={{501,L"Condition 1. Progress 6/8",true,true},{502,L"Condition 2. Progress 0/8",true,false},{503,L"Reward. 300 gil",true,false,true}};
        missionRewards.Update(mission);mission.items[0].focused=false;mission.items[1].focused=true;mission.items[2].text=L"Reward. Player icon";
        const auto selectionAndReward=missionRewards.Update(mission);
        require(selectionAndReward.find(L"Condition 2. Progress 0/8")!=std::wstring::npos&&selectionAndReward.find(L"Reward. Player icon")!=std::wstring::npos,"A changed reward must still announce when the condition cursor moves in the same update");
        std::cout << "Reader behavior checks passed\n";
    } catch (const std::exception& error) { std::cerr << error.what() << '\n';return 1; }
}
