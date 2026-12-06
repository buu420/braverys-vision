#include "dialog.h"
#include "text.h"
#include <algorithm>
namespace a11y {
void DialogTracker::Observe(const NativeDialogState& update){
    const bool identity=update.pointer&&update.owner&&update.pointer==latest_.pointer&&update.owner==latest_.owner;
    if(update.state==0||!update.pointer||!update.owner)epoch_=0;
    else if(update.state>=1&&update.state<=3&&(!identity||!epoch_||
        (update.state==1&&latest_.state!=1)))epoch_=++nextEpoch_;
    latest_=update;++serial_;
}
NativeDialogReceipt DialogTracker::Bind(const NativeDialogState& current,bool submitted,std::uint64_t now){
    const bool advanced=serial_>lastBoundSerial_;lastBoundSerial_=serial_;
    NativeDialogReceipt result;
    if(!submitted||!current.pointer||!current.owner||current.state<1||current.state>3)return result;
    static_cast<NativeDialogState&>(result)=current;result.submitted=true;
    const bool identity=current.pointer==latest_.pointer&&current.owner==latest_.owner;
    if(identity)result.epoch=epoch_;
    const bool fields=identity&&current.state==latest_.state&&current.kind==latest_.kind&&
        current.phase==latest_.phase&&current.selection==latest_.selection&&current.timed==latest_.timed&&
        current.body==latest_.body&&current.bodyLength==latest_.bodyLength&&current.digits==latest_.digits;
    result.fresh=advanced&&fields&&epoch_&&latest_.lastSeen&&
        (now<latest_.lastSeen||now-latest_.lastSeen<=200);
    return result;
}
void DialogTracker::Finish(NativeDialogReceipt& receipt,bool bodySeen){
    if(!receipt.submitted||!DialogInputReady(receipt)){
        missing_=0;missingOwner_=0;missingEpoch_=0;receipt.missingBodyBuilds=0;return;
    }
    if(missingOwner_!=receipt.owner||missingEpoch_!=receipt.epoch){missing_=0;missingOwner_=receipt.owner;missingEpoch_=receipt.epoch;}
    if(receipt.fresh&&bodySeen)missing_=0;else missing_=std::min(missing_+1,2u);
    receipt.missingBodyBuilds=missing_;
}
bool DialogInputReady(const NativeDialogState& d){
    if(d.state!=2)return false;
    switch(d.kind){
    case 0:case 3:case 4:return d.phase==0xC||d.phase==0xD;
    case 1:return d.phase==3;
    case 2:return d.phase==8;
    case 5:return d.phase==0xF;
    case 6:return d.phase==0x11;
    case 7:return d.phase==0x14;
    case 8:return d.phase==0x19;
    default:return false;
    }
}
std::string DialogBodyPath(const NativeDialogState& d){
    switch(d.kind){
    case 0:case 4:
        return d.timed==1?"all/Txt_time/TextBox_9line_time":d.timed==0?"all/Txt_only/TextBox_9line":"";
    case 1:
        if(d.bodyLength<0||d.bodyLength>512)return {};
        return d.bodyLength<21?"all/win_01/TextBox":"all/win_01_3line/TextBox_3line";
    case 2:case 6:case 7:case 8:return "all/choice/TextBox_4line";
    case 3:return "all/win_01_caution/TextBox_caution";
    case 5:return "all/Txt_only/TextBox_9line";
    default:return {};
    }
}
static bool OpaqueOwned(const NativePane& p,std::uintptr_t owner){
    return owner&&p.pointer&&p.owner==owner&&p.alpha==255&&p.opaqueAncestors&&!(p.flags&0x40);
}
bool DialogBodyMatches(const NativePane& p,const NativeDialogReceipt& d){
    const auto path=DialogBodyPath(d);bool unresolved=false;const auto words=CleanText(p.text,&unresolved);
    return d.submitted&&d.fresh&&d.epoch&&DialogInputReady(d)&&d.body&&p.pointer==d.body&&
        OpaqueOwned(p,d.owner)&&p.textPane&&!path.empty()&&p.path==path&&!words.empty()&&!unresolved;
}
void DialogBodyCapture::Record(const NativePane& p,const NativeDialogReceipt& d){
    if(p.pointer==d.body)bound_=DialogBodyMatches(p,d);
    const auto path=DialogBodyPath(d);
    if(!path.empty()&&p.path==path&&OpaqueOwned(p,d.owner)){
        if(pathPointer_&&pathPointer_!=p.pointer)ambiguous_=true;
        pathPointer_=p.pointer;
    }
}
static const NativePane* UniquePane(const std::vector<NativePane>& panes,std::uintptr_t owner,const std::string& path){
    const NativePane* found=nullptr;
    for(const auto& p:panes)if(OpaqueOwned(p,owner)&&p.path==path){if(found)return nullptr;found=&p;}
    return found;
}
static void Append(std::wstring& words,const std::wstring& more){
    if(more.empty())return;
    if(!words.empty())words+=(words.back()==L'.'||words.back()==L'?'||words.back()==L'!')?L" ":L". ";
    words+=more;
}
ScreenSnapshot CommonDialogScreen(const std::vector<NativePane>& panes,const NativeDialogReceipt& d){
    ScreenSnapshot result;
    if(!d.submitted||!d.pointer||!d.owner||d.state<1||d.state>3)return result;
    result.id=d.owner^static_cast<std::uintptr_t>(d.epoch*0x9E3779B97F4A7C15ULL);
    if(!result.id)result.id=d.owner;result.modal=true;result.initialSettleMs=600;
    // A positive submission keeps priority even if its update was lost.
    // Opening/closing and transitional phases cannot authorize old words.
    if(!DialogInputReady(d))return result;
    const auto body=UniquePane(panes,d.owner,DialogBodyPath(d));
    bool unresolvedBody=false;const auto bodyWords=body?CleanText(body->text,&unresolvedBody):std::wstring{};
    if(!body||!DialogBodyMatches(*body,d)||unresolvedBody||bodyWords.empty()){
        if(d.missingBodyBuilds>=2){result.title=L"Message";result.help=L"Message text unavailable";result.items.push_back({result.id,result.help,true,false});}
        return result;
    }
    result.title=L"Message";result.items.push_back({body->pointer,bodyWords,true,false,true});result.help=bodyWords;
    const int choices=d.kind==2||d.kind==6?2:d.kind==7||d.kind==8?3:0;
    for(int i=0;i<choices;++i){
        const auto suffix=std::string("0")+std::to_string(i+1);
        const auto choice=UniquePane(panes,d.owner,"all/btn_choice_"+suffix+"/TextBox_choice_"+suffix);
        bool unresolvedChoice=false;const auto choiceWords=choice&&choice->textPane?CleanText(choice->text,&unresolvedChoice):std::wstring{};
        const auto words=!choiceWords.empty()&&!unresolvedChoice?choiceWords:L"Choice "+std::to_wstring(i+1)+L" unavailable";
        result.items.push_back({choice?choice->pointer:result.id+1+i,words,true,d.selection==i});Append(result.help,words);
    }
    if(choices&&(d.selection<0||d.selection>=choices))result.items.push_back({result.id+4,L"Selection unavailable",true,true});
    if(d.kind==1||choices){
        const auto footer=UniquePane(panes,d.owner,"Null_caption_all/Null_caption_01/TextBox_01");
        if(footer&&footer->textPane){bool unresolved=false;auto words=CleanText(footer->text,&unresolved);if(words.empty()||unresolved)words=L"Controls unavailable";
            result.items.push_back({footer->pointer,words,true,false});Append(result.help,words);}
    }
    if(d.kind==4)for(const auto& p:panes){
        const std::string prefix="all/Null_wait_icon/wait_icon_";
        if(!p.pointer||p.textPane||p.owner!=d.owner||!p.alpha||!p.opaqueAncestors||(p.flags&0x40)||p.texture!="common_wait_icon"||
            p.path.size()!=prefix.size()+3||p.path.rfind(prefix,0)!=0)continue;
        const auto suffix=p.path.substr(prefix.size());
        if(suffix[0]=='0'&&suffix[1]>='0'&&suffix[1]<='1'&&suffix[2]>='0'&&suffix[2]<='9'&&
            (suffix[1]=='0'||suffix[2]<='1')){result.items.push_back({result.id+5,L"Loading",true,false});break;}
    }
    if(d.timed==1){
        std::array<const NativePane*,3> digits{};bool shown=false,valid=true;
        for(int k=0;k<3;++k){
            const auto path="time/time_pos/num_time/num_time_0"+std::to_string(k);
            bool drawn=false;for(const auto& p:panes)if(OpaqueOwned(p,d.owner)&&p.path==path){shown=true;drawn=true;}
            digits[k]=UniquePane(panes,d.owner,path);
            if(drawn&&!digits[k])valid=false;
            if(digits[k]&&(digits[k]->pointer!=d.digits[k]||digits[k]->textPane||digits[k]->texture!="num_time"||
                digits[k]->valueSourceTexture!="num_time"||digits[k]->displayedValue<0||digits[k]->displayedValue>9))valid=false;
        }
        if(shown){
            valid=valid&&digits[0]&&(!digits[2]||digits[1]);
            int value=0;for(int k=2;k>=0;--k)value=value*10+(digits[k]?digits[k]->displayedValue:0);
            result.items.push_back({result.id+6,valid?L"Time remaining "+std::to_wstring(value)+(value==1?L" second":L" seconds"):L"Time remaining unavailable",true,false,false,true});
        }
    }
    return result;
}
}
