#include "dialog.h"
#include "reader.h"
#include "text.h"
#include <iostream>
#include <stdexcept>
using namespace a11y;
static int failures=0;
static void check(bool ok,const char* message){if(!ok){++failures;std::cerr<<message<<'\n';}}
static NativeDialogState state(){NativeDialogState d;d.pointer=100;d.owner=1000;d.body=10;d.state=2;d.kind=2;d.phase=8;d.selection=1;d.timed=0;d.bodyLength=20;d.lastSeen=100;return d;}
static NativePane text(std::uintptr_t id,const char* path,const wchar_t* words){NativePane p;p.pointer=id;p.owner=1000;p.path=path;p.textPane=true;p.text=words;p.alpha=255;p.opaqueAncestors=true;return p;}
static NativeDialogReceipt receipt(){NativeDialogReceipt d;static_cast<NativeDialogState&>(d)=state();d.epoch=1;d.submitted=true;d.fresh=true;return d;}
int main(){
    {
    DialogTracker tracker;auto d=state();tracker.Observe(d);auto r=tracker.Bind(d,true,100);
    check(r.submitted&&r.fresh&&r.epoch,"A submitted current post-update must authorize the current dialog");
    tracker.Finish(r,false);check(r.missingBodyBuilds==1,"One completed missing-body build must be counted without prematurely announcing");
    tracker.Observe(d);auto missing=tracker.Bind(d,true,101);tracker.Finish(missing,false);
    check(missing.missingBodyBuilds==2,"Two consecutive missing completed bodies must become explicitly unavailable");
    tracker.Observe(d);auto restored=tracker.Bind(d,true,102);tracker.Finish(restored,true);
    check(restored.missingBodyBuilds==0,"A current body draw must clear the missing-body count");
    auto stale=tracker.Bind(d,true,103);check(stale.submitted&&!stale.fresh,"A repeated build without a new update must quarantine without reusing words");
    d.selection=0;tracker.Observe(d);auto changed=tracker.Bind(d,true,104);
    check(changed.fresh&&changed.selection==0&&changed.epoch==r.epoch,"Native selection changes must remain in the same opening");
    tracker.Observe(d);d.selection=1;auto mismatched=tracker.Bind(d,true,105);
    check(mismatched.submitted&&!mismatched.fresh,"State changed after capture must revoke words while retaining positive submission");
    tracker.Observe(d);auto old=tracker.Bind(d,true,301);
    check(old.submitted&&!old.fresh,"Expired post-updates must not authorize retained text");
    tracker.Observe(d);check(!tracker.Bind(d,false,101).submitted,"Updated but unsubmitted boot/resource-gated dialogs must leave the underlay readable");
    d.state=0;tracker.Observe(d);check(!tracker.Bind(d,true,101).submitted,"The latest teardown update must end a dialog immediately");
    d.state=1;tracker.Observe(d);auto next=tracker.Bind(d,true,102);
    check(next.epoch&&next.epoch!=r.epoch,"A reused layout needs a new opening identity");
    d.state=2;tracker.Observe(d);auto same=tracker.Bind(d,true,103);
    check(same.epoch==next.epoch,"Opening-to-ready transition must keep its occurrence");
    d.owner=2000;tracker.Observe(d);auto relinked=tracker.Bind(d,true,104);
    check(relinked.epoch&&relinked.epoch!=same.epoch,"A relinked native owner must not inherit the previous dialog opening");
    }
    auto d=receipt();auto body=text(10,"all/choice/TextBox_4line",L"Reset these settings?");
    auto yes=text(11,"all/btn_choice_01/TextBox_choice_01",L"Yes"),no=text(12,"all/btn_choice_02/TextBox_choice_02",L"No");
    auto footer=text(13,"Null_caption_all/Null_caption_01/TextBox_01",L"B Confirm");
    std::vector<NativePane> panes={body,yes,no,footer};Reader reader;
    {
    DialogTracker duplicateTracker;auto duplicateBody=body;duplicateBody.pointer=99;duplicateBody.text=L"Unbound duplicate body";
    NativeDialogReceipt duplicateReceipt;
    for(int frame=0;frame<2;++frame){auto current=state();current.lastSeen=100+frame;duplicateTracker.Observe(current);
        duplicateReceipt=duplicateTracker.Bind(current,true,100+frame);
        DialogBodyCapture capture;capture.Record(body,duplicateReceipt);capture.Record(duplicateBody,duplicateReceipt);
        duplicateTracker.Finish(duplicateReceipt,capture.Ready());}
    Reader duplicateReader;duplicateReader.Update(CommonDialogScreen({body,duplicateBody,yes,no},duplicateReceipt));
    check(duplicateReader.ReadScreen()==L"Message. Message text unavailable",
        "Two completed ambiguous bodies must report unavailable instead of silently resetting the missing-body counter");
    }
    auto model=CommonDialogScreen(panes,d);auto words=reader.Update(model);
    check(model.modal&&words.find(L"Reset these settings?")!=std::wstring::npos&&words.find(L"Selected No")!=std::wstring::npos,"Ready two-choice dialog must read the actual body and native selection");
    check(reader.ReadHelp().find(L"B Confirm")!=std::wstring::npos,"Dialog help must retain the drawn device-resolved footer");
    {
    auto unresolvedPanes=panes;unresolvedPanes[3].text=L"^00~DRAW_TEXTURE,BUTTON_DECIDE~ Confirm";
    Reader controlsReader;controlsReader.Update(CommonDialogScreen(unresolvedPanes,d));
    check(controlsReader.ReadHelp().find(L"Controls unavailable")!=std::wstring::npos&&controlsReader.ReadScreen().find(L"DECIDE")==std::wstring::npos,
        "An unresolved dialog footer glyph must report unavailable instead of the logical action name");
    SetRenderedIconName(7,L"BUTTON_DECIDE",L"B");controlsReader.Update(CommonDialogScreen(unresolvedPanes,d));
    check(controlsReader.ReadHelp().find(L"B Confirm")!=std::wstring::npos,"Resolving the actual dialog footer glyph must restore its visible button label");
    unresolvedPanes[0].text=L"Press ^00~DRAW_TEXTURE,987654~ to proceed.";auto missingGlyph=d;missingGlyph.missingBodyBuilds=2;
    controlsReader.Update(CommonDialogScreen(unresolvedPanes,missingGlyph));
    check(controlsReader.ReadScreen()==L"Message. Message text unavailable","An unresolved body glyph must withhold invented texture words while retaining modal priority");
    unresolvedPanes=panes;unresolvedPanes[2].text=L"^00~DRAW_TEXTURE,BUTTON_DIALOG_UNKNOWN~ Confirm";controlsReader.Update(CommonDialogScreen(unresolvedPanes,d));
    check(controlsReader.Repeat()==L"Choice 2 unavailable","An unresolved choice glyph cannot become a guessed native selection label");
    }
    d.selection=0;check(reader.Update(CommonDialogScreen(panes,d))==L"Yes","Native selection changes must speak the new choice without rereading the notice");
    d.selection=9;reader.Update(CommonDialogScreen(panes,d));check(reader.Repeat()==L"Selection unavailable","Out-of-range native focus must be explicitly unavailable");
    d.selection=1;panes[2].owner=2000;reader.Update(CommonDialogScreen(panes,d));check(reader.Repeat()==L"Choice 2 unavailable","A foreign choice cannot supply the selected words");panes[2].owner=1000;
    auto duplicate=no;duplicate.pointer=99;duplicate.text=L"Foreign duplicate";panes.push_back(duplicate);reader.Update(CommonDialogScreen(panes,d));check(reader.Repeat()==L"Choice 2 unavailable","Duplicate current-owner paths cannot win by recency");panes.pop_back();
    for(auto variant:{1,3}){d.state=variant;model=CommonDialogScreen(panes,d);check(model.modal&&model.items.empty()&&model.title.empty(),"Opening and closing submitted dialogs must quarantine silently");}d.state=2;
    d.phase=7;check(CommonDialogScreen(panes,d).items.empty(),"Choice transition phases must not disclose retained text or focus");d.phase=8;
    for(int mutation=0;mutation<5;++mutation){auto bad=panes;if(mutation==0)bad[0].pointer=88;if(mutation==1)bad[0].owner=2000;if(mutation==2)bad[0].path="Null_window/TextBox";if(mutation==3)bad[0].opaqueAncestors=false;if(mutation==4)bad[0].text=L" ";auto missing=d;missing.missingBodyBuilds=2;Reader missingReader;missingReader.Update(CommonDialogScreen(bad,missing));check(missingReader.ReadScreen()==L"Message. Message text unavailable","Unbound, foreign, wrong-path, translucent-parent and blank bodies must report unavailable after settling");}
    auto stale=d;stale.fresh=false;stale.missingBodyBuilds=2;Reader staleReader;staleReader.Update(CommonDialogScreen(panes,stale));check(staleReader.ReadScreen()==L"Message. Message text unavailable","A positively submitted stale controller must withhold old body and underlay");
    d.submitted=false;check(!CommonDialogScreen(panes,d).modal,"An unsubmitted dialog must not mask visible underlying menus");d.submitted=true;
    const struct {int kind,phase;const char* path;} cases[]={{0,12,"all/Txt_only/TextBox_9line"},{1,3,"all/win_01/TextBox"},{3,13,"all/win_01_caution/TextBox_caution"},{4,12,"all/Txt_only/TextBox_9line"},{5,15,"all/Txt_only/TextBox_9line"},{6,17,"all/choice/TextBox_4line"},{7,20,"all/choice/TextBox_4line"},{8,25,"all/choice/TextBox_4line"}};
    for(const auto& c:cases){auto v=d;v.kind=c.kind;v.phase=c.phase;auto b=body;b.path=c.path;auto p=panes;p[0]=b;if(v.kind==7||v.kind==8)p.push_back(text(14,"all/btn_choice_03/TextBox_choice_03",L"Cancel"));Reader kindReader;kindReader.Update(CommonDialogScreen(p,v));check(kindReader.ReadScreen().find(body.text)!=std::wstring::npos,"Every researched ready kind must read only its exact body variant");}
    auto longNotice=d;longNotice.kind=1;longNotice.phase=3;longNotice.bodyLength=21;auto longBody=body;longBody.path="all/win_01_3line/TextBox_3line";Reader longReader;longReader.Update(CommonDialogScreen({longBody,footer},longNotice));check(longReader.ReadScreen().find(body.text)!=std::wstring::npos,"Kind-1 length boundary must bind the three-line drawn body");
    auto loading=d;loading.kind=4;loading.phase=12;auto loadingBody=body;loadingBody.path="all/Txt_only/TextBox_9line";loadingBody.text=L"Connecting...";auto bar=text(15,"all/Null_wait_icon/wait_icon_000",L"");bar.textPane=false;bar.texture="common_wait_icon";bar.alpha=250;
    Reader loadingReader;loadingReader.Update(CommonDialogScreen({loadingBody,bar},loading));check(loadingReader.ReadScreen()==L"Message. Connecting... Loading","A drawn loading bar with opaque ancestors must expose the visible spinner");
    bar.alpha=248;auto dimSpinner=CommonDialogScreen({loadingBody,bar},loading);
    check(loadingReader.Update(dimSpinner).empty()&&loadingReader.ReadScreen()==L"Message. Connecting... Loading",
        "Intentional loading-bar dimming must preserve Loading without repeating the blocking notice");
    bar.alpha=64;check(loadingReader.Update(CommonDialogScreen({loadingBody,bar},loading)).empty()&&loadingReader.ReadScreen().find(L"Loading")!=std::wstring::npos,
        "The spinner's reviewed lowest leaf opacity remains visible with opaque ancestors");
    bar.opaqueAncestors=false;loadingReader.Update(CommonDialogScreen({loadingBody,bar},loading));check(loadingReader.ReadScreen()==L"Message. Connecting...","A hidden loading parent cannot produce a loading label");
    loadingBody.text=L"Checking connection...";check(loadingReader.Update(CommonDialogScreen({loadingBody},loading)).find(loadingBody.text)!=std::wstring::npos,"A rewritten current kind-4 body must be announced within the same opening");
    auto timed=loading;timed.timed=1;timed.digits={20,21,22};auto timedBody=loadingBody;timedBody.path="all/Txt_time/TextBox_9line_time";std::vector<NativePane> timerPanes={timedBody};
    for(int k=0;k<3;++k){auto p=text(20+k,("time/time_pos/num_time/num_time_0"+std::to_string(k)).c_str(),L"");p.textPane=false;p.texture="num_time";p.valueSourceTexture="num_time";p.displayedValue=k==0?7:k==1?2:1;timerPanes.push_back(p);}Reader timerReader;timerReader.Update(CommonDialogScreen(timerPanes,timed));
    check(timerReader.ReadScreen().find(L"Time remaining 127 seconds")!=std::wstring::npos,"Timer must assemble the actual displayed ones/tens/hundreds in the researched order");
    timerPanes[1].pointer=90;timerReader.Update(CommonDialogScreen(timerPanes,timed));check(timerReader.ReadScreen().find(L"Time remaining unavailable")!=std::wstring::npos,"A digit at the right path but outside the current controller binding cannot supply time");
    timerPanes[1].pointer=20;timerPanes.pop_back();auto duplicateTens=timerPanes[2];duplicateTens.pointer=91;timerPanes.push_back(duplicateTens);
    timerReader.Update(CommonDialogScreen(timerPanes,timed));
    check(timerReader.ReadScreen().find(L"Time remaining unavailable")!=std::wstring::npos,"Ambiguous tens without a hundreds pane cannot silently disappear into an incorrect smaller time");
    std::cout<<"Common dialog checks: "<<failures<<" failures\n";return failures?1:0;
}
