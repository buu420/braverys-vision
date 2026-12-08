#include "reader.h"
#include "text.h"
#include <algorithm>
#include <unordered_set>
namespace a11y {
static void AppendSentence(std::wstring& output,const std::wstring& text) {
    if(text.empty())return;
    if(!output.empty()) {
        const auto last=output.back();output+=(last==L'.'||last==L'?'||last==L'!')?L" ":L". ";
    }
    output+=text;
}
static std::wstring Focus(const ScreenSnapshot& snapshot) {
    for(const auto& item:snapshot.items)if(item.visible&&item.focused) {
        auto clean=CleanText(item.text);if(!clean.empty())return clean;
    }
    return {};
}
static std::uintptr_t FocusId(const ScreenSnapshot& snapshot) {
    for(const auto& item:snapshot.items)if(item.visible&&item.focused&&!CleanText(item.text).empty())return item.id;
    return 0;
}
static bool SameScreen(const ScreenSnapshot& a,const ScreenSnapshot& b) {
    if(a.id!=b.id||a.title!=b.title||a.modal!=b.modal||a.changingHelp!=b.changingHelp||
        (!a.changingHelp&&a.help!=b.help)||a.items.size()!=b.items.size()||a.initialSettleMs!=b.initialSettleMs||a.briefingCapture!=b.briefingCapture)return false;
    for(size_t i=0;i<a.items.size();++i) {
        const auto& x=a.items[i];const auto& y=b.items[i];
        if(x.id!=y.id||x.visible!=y.visible||x.focused!=y.focused||x.announceChanges!=y.announceChanges||x.changingValue!=y.changingValue||x.onRequestOnly!=y.onRequestOnly||
            (x.text!=y.text&&(!x.changingValue||x.focused)))return false;
    }
    return true;
}
std::wstring Reader::Observe(const ScreenSnapshot& snapshot,std::uint64_t now) {
    auto clean=snapshot;clean.title=CleanText(clean.title);clean.help=CleanText(clean.help);
    for(auto& item:clean.items)item.text=CleanText(item.text);
    CaptureBriefing(clean);
    if(!hasCandidate_||!SameScreen(clean,candidate_)) {
        if(!hasCandidate_||clean.id!=candidate_.id||clean.title!=candidate_.title||clean.modal!=candidate_.modal)
            candidateEntrySince_=now;
        candidate_=std::move(clean);candidateSince_=now;hasCandidate_=true;
    } else candidate_=std::move(clean); // Keep read commands current for changing HUD values.
    // Native panels acquire rows, cursors and captions over several frames.
    // Brief partial frames should not interrupt the complete announcement.
    const bool entering=current_.id!=candidate_.id||current_.title!=candidate_.title||current_.modal!=candidate_.modal;
    // An exact, short-lived native notification can opt out of entry settling.
    const auto settle=entering?std::min(candidate_.initialSettleMs,5000u):160u;
    // Busy shared captions must not postpone entry forever. At the deadline,
    // announce the latest actual contents; subsequent cards still use deltas.
    if(now-candidateSince_<settle&&(!entering||now-candidateEntrySince_<10000))return {};
    return Update(candidate_);
}
static std::wstring ReadSnapshot(const ScreenSnapshot& snapshot,bool automatic=false,bool entry=false) {
    std::wstring output=CleanText(snapshot.title);
    std::unordered_set<std::wstring> spoken;
    if(!output.empty())spoken.insert(output);
    for(const auto& item:snapshot.items)if(item.visible&&(!entry||!item.onRequestOnly)&&(!automatic||!item.changingValue||item.focused||item.announceChanges)) {
        auto clean=CleanText(item.text);if(clean.empty()||!spoken.insert(clean).second)continue;
        AppendSentence(output,clean);
    }
    return output;
}
std::wstring Reader::ReadScreen() const {return ReadSnapshot(hasCandidate_?candidate_:current_);}
std::wstring Reader::Repeat() const {
    const auto& shown=hasCandidate_?candidate_:current_;
    auto focus=Focus(shown);
    if(focus.empty()&&!lastFocus_.empty())for(const auto& item:shown.items)if(item.visible&&item.id==lastFocusId_&&CleanText(item.text)==lastFocus_)return lastFocus_;
    return focus.empty()?ReadSnapshot(shown):focus;
}
std::wstring Reader::ReadHelp() const {return CleanText((hasCandidate_?candidate_:current_).help);}
void Reader::CaptureBriefing(const ScreenSnapshot& snapshot) {
    if(snapshot.briefingCapture==1)lastBriefing_={};
    else if(snapshot.briefingCapture==2&&snapshot.id&&!snapshot.modal&&snapshot.title==L"Briefing")lastBriefing_=snapshot;
}
std::wstring Reader::ReadLastBriefing() const {
    if(!lastBriefing_.id)return {};
    auto history=lastBriefing_;history.title=L"Last visible Briefing";return ReadSnapshot(history);
}
std::wstring Reader::Update(const ScreenSnapshot& snapshot) {
    CaptureBriefing(snapshot);
    const auto focus=Focus(snapshot);
    const auto focusId=FocusId(snapshot);
    std::wstring updates,modalUpdates;
    std::unordered_set<std::wstring> modalWords;
    for(const auto& item:snapshot.items)if(item.visible) {
        bool unchanged=false;
        for(const auto& old:current_.items)if(old.id==item.id&&old.visible&&CleanText(old.text)==CleanText(item.text)) {unchanged=true;break;}
        const auto text=CleanText(item.text);
        if(!unchanged&&(!item.focused||text!=focus)) {
            if(item.announceChanges&&!item.onRequestOnly)AppendSentence(updates,text);
            // Captions, help and late fields can change inside one popup.
            // Read only their new words, rather than restarting every option.
            if(snapshot.modal&&!item.onRequestOnly&&(!item.changingValue||item.announceChanges)&&modalWords.insert(text).second)
                AppendSentence(modalUpdates,text);
        }
    }
    bool changed=snapshot.id!=current_.id||snapshot.title!=current_.title||snapshot.modal!=current_.modal;
    current_=snapshot;
    if(hasCandidate_ && &snapshot!=&candidate_)candidate_=snapshot;
    auto screen=ReadSnapshot(current_,snapshot.modal,true);
    std::wstring output;
    if(changed) {
        output=snapshot.modal||focus.empty()?screen:CleanText(snapshot.title);
        if(!snapshot.modal&&!focus.empty())AppendSentence(output,focus);
        if(snapshot.modal&&!focus.empty())AppendSentence(output,L"Selected "+focus);
    } else if(!focus.empty()&&(focus!=lastFocus_||focusId!=lastFocusId_)) {
        output=focus;
        // Selection and an important field (such as its reward) can change
        // together. The focus announcement must not swallow that field.
        AppendSentence(output,updates);
    } else if(snapshot.modal&&!modalUpdates.empty()) {
        output=std::move(modalUpdates);
    } else if(!updates.empty()) {
        output=std::move(updates);
    }
    if(changed||!focus.empty()){lastFocus_=focus;lastFocusId_=focusId;}
    return output;
}
}
