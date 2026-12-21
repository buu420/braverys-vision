#include "engine.h"
#include "rendered_cell.h"
#include "text.h"
#include "glyphs.h"
#include "frame.h"
#include "dialog.h"
#include "skill_icons.h"
#include "illustration.h"
#include "core_gauge.h"
#include "briefing_paths.h"
#include "cue_options_overlay.h"
#include <d3d11.h>
#include <intrin.h>
#include <MinHook.h>
#include <xinput.h>
#include <mutex>
#include <unordered_map>
#include <sstream>
#include <algorithm>
#include <atomic>
#include <unordered_set>
#include <limits>
#include <cmath>
namespace a11y {
using DrawFunction=bool(*)(void*,void*);
using UpdateFunction=void(*)(void*);
using TutorialUpdateFunction=void(*)(void*,void*);
using StageInfoFunction=void(*)(void*,const void*);
using TagInterpreterFunction=std::uintptr_t(*)(void*,char,const wchar_t*);
using GlyphByIdFunction=void*(*)(void*,void*,std::uint32_t);
using GlyphByNameFunction=void*(*)(void*,void*,const char*);
using SkillsInitFunction=std::uintptr_t(*)(void*);
using SkillIconFunction=const char*(*)(int);
using PaneTextureFunction=void(*)(void*,std::uintptr_t,std::uint8_t);
using SamplerOverrideFunction=void(*)(void*,int);
static DrawFunction originalTextDrawA=nullptr,originalTextDrawB=nullptr,originalPictureDraw=nullptr;
static UpdateFunction originalOpeningUpdate=nullptr;
static UpdateFunction originalUiDraw=nullptr;
static UpdateFunction originalCommonDialogUpdate=nullptr;
static UpdateFunction originalMissionsUpdate=nullptr;
static UpdateFunction originalOptionsUpdate=nullptr;
static UpdateFunction originalOptionsIdle=nullptr;
static UpdateFunction originalOptionsBindingsUpdate=nullptr;
static TutorialUpdateFunction originalTutorialUpdate=nullptr,originalTutorialSystemUpdate=nullptr,originalMoveListUpdate=nullptr;
static UpdateFunction originalTopHudUpdate=nullptr,originalOwnSkillsUpdate=nullptr,originalBattleCardUpdate=nullptr;
static UpdateFunction originalRadarUpdate=nullptr;
static UpdateFunction originalCoreGaugeApply=nullptr;
static SkillsInitFunction originalOwnSkillsInit=nullptr;
static SkillIconFunction originalSkillIcon=nullptr;
static PaneTextureFunction originalPaneTexture=nullptr;
static SamplerOverrideFunction originalSamplerOverride=nullptr;
static std::atomic<bool> samplerOverrideSeen{false};
static StageInfoFunction originalStageInfoUpdate=nullptr;
static TagInterpreterFunction originalTagInterpreter=nullptr;
static GlyphByIdFunction originalGlyphById=nullptr;
static GlyphByNameFunction originalGlyphByName=nullptr;
static std::mutex paneMutex;
static std::unordered_map<std::uintptr_t,NativePane> knownPanes;
static FrameStore completedFrames;
static std::mutex frameWriterMutex;
static thread_local bool collectingFrame=false;
static thread_local bool frameObservationFailed=false;
static std::uintptr_t image=0;
static std::mutex dialogMutex;
static DialogTracker dialogTracker;
static thread_local NativeDialogReceipt frameDialog;
static thread_local DialogBodyCapture frameDialogBody;
struct OpeningObservation {std::uintptr_t pointer=0;int step=-1;ULONGLONG lastSeen=0;};
static std::mutex openingMutex;
static OpeningObservation openingObservation;
struct StageObservation {std::string texture;std::uint8_t size=0,verticality=0;};
static std::mutex stageMutex;
static std::unordered_map<std::uintptr_t,StageObservation> stageObservations;
struct MissionObservation {
    std::uintptr_t pointer=0,categoryOwner=0;
    int state=-1,category=-1,row=-1;
    ULONGLONG lastSeen=0;
};
static std::mutex missionMutex;
static std::unordered_map<std::uintptr_t,MissionObservation> missionObservations;
struct OptionsObservation {
    std::uintptr_t pointer=0,mainOwner=0,bindingOwner=0;
    int state=-1,tab=-1,row=-1,column=-1,scroll=-1;
    std::array<int,32> valueEnabled{};
    ULONGLONG lastSeen=0;
};
static std::mutex optionsMutex;
static std::unordered_map<std::uintptr_t,OptionsObservation> optionsObservations;
static std::mutex cueOptionsMutex;
static CueOptionsMenu cueOptionsMenu;
static WORD cueDirectionsHeld=0;

CueOptionsFrame TakeCueOptionsFrame() {
    std::lock_guard<std::mutex> lock(cueOptionsMutex);
    return cueOptionsMenu.TakeFrame();
}
struct OptionsBindingsObservation {
    std::uintptr_t pointer=0,owner=0;int scroll=-1;
    std::array<std::array<DisplayedBinding,3>,14> rows{};
};
static std::unordered_map<std::uintptr_t,OptionsBindingsObservation> optionsBindingsObservations;
struct ObjectiveRowObservation {
    std::uintptr_t text=0,clearedText=0;
    int state=-1,shown=-1,pending=-1;
};
struct TutorialObservation {
    std::uintptr_t pointer=0,owner=0,windowOwner=0,windowControl=0,topMode=0,pauseOwner=0,pauseControl=0,pauseBattle=0;
    int state=-1,category=-1,row=-1,kind=0,scroll=0;
    int windowState=-1,page=-1,pageCount=-1;
    std::uint64_t windowEpoch=0;
    bool windowReady=false;
    int pauseRow=-1,pauseCount=-1;
    bool pauseReady=false;
    std::uintptr_t objectiveControl=0,objectiveHead=0,objectiveOwner=0,objectiveTop=0,objectiveBattle=0;
    std::uint64_t objectiveEpoch=0,completionEpoch=0;
    bool objectiveShown=false,objectiveReady=false,objectiveCompletionReady=false,objectivesComplete=false;
    std::array<ObjectiveRowObservation,3> objectiveRows{};
    std::uintptr_t bannerControl=0,bannerOwner=0,bannerTop=0,bannerLesson=0,bannerBattle=0;
    int bannerState=-1;
    float bannerHold=-1;
    std::uint64_t bannerEpoch=0;
    bool bannerReady=false;
    int returnCode=-1,returnType=-1,returnVariant=-1;
    std::array<int,17> itemEnabled{};
    ULONGLONG lastSeen=0;
};
static std::mutex tutorialMutex;
static std::unordered_map<std::uintptr_t,TutorialObservation> tutorialObservations;
static std::uint64_t tutorialWindowEpoch=0,tutorialObjectiveEpoch=0,tutorialCompletionEpoch=0,tutorialBannerEpoch=0;
struct CoreGaugeBinding {
    std::uintptr_t header=0,control=0,groups=0,group=0,panes=0,pane=0;
    CoreGaugeResources resources;
};
struct TopHudObservation {
    std::uintptr_t pointer=0;
    int format=-1;
    std::array<int,2> stocks{{-1,-1}},summonPercent{{-1,-1}},summonState{{-1,-1}};
    std::array<int,2> corePercent{{-1,-1}};
    std::array<CoreGaugeBinding,2> coreBindings{};
    std::array<CoreGaugeFrame,2> coreFrames{};
    ULONGLONG lastSeen=0;
};
struct OwnSkillsObservation {
    std::uintptr_t pointer=0;
    std::array<std::uintptr_t,3> icons{};
    std::array<std::string,3> iconNames{};
    std::array<int,3> ids{{-1,-1,-1}},states{{-1,-1,-1}},percent{{-1,-1,-1}};
    ULONGLONG lastSeen=0;
};
static std::mutex hudMutex;
static std::unordered_map<std::uintptr_t,TopHudObservation> topHudObservations;
static std::unordered_map<std::uintptr_t,OwnSkillsObservation> ownSkillsObservations;
struct BattleCardObservation {
    std::uintptr_t pointer=0,root=0;
    int player=-1,target=-1,broken=-1,summoning=-1,hpState=-1,hpPercent=-1,lowHp=-1;
    ULONGLONG lastSeen=0;
};
static std::unordered_map<std::uintptr_t,BattleCardObservation> battleCardObservations;
struct RadarObservation {
    std::uintptr_t pointer=0,owner=0,own=0,target=0;
    int width=0,height=0;
    bool targetHidden=false;
    std::optional<WallRunState> wallRun;
    ULONGLONG lastSeen=0;
};
static std::unordered_map<std::uintptr_t,RadarObservation> radarObservations;
static DisplayedSkillIcons displayedSkillIcons;
struct SkillIconContext {std::uintptr_t panel=0,owner=0;int id=-1;std::string icon;};
static thread_local SkillIconContext skillIconContext;
struct TextureTable {
    std::uintptr_t entries=0;
    std::uint32_t count=0;
    std::unordered_map<std::uintptr_t,std::uint32_t> handles;
    ULONGLONG lastRebuild=0;
};
static std::mutex textureMutex;
static std::unordered_map<std::uintptr_t,TextureTable> textureTables;
static std::atomic<ULONGLONG> lastObserverError{0};
struct CurrentTextureTag {std::wstring name;std::uint32_t device=UINT32_MAX;};
static thread_local CurrentTextureTag currentTextureTag;
static std::mutex unmappedGlyphMutex;
static std::unordered_set<std::wstring> unmappedGlyphs;

static void ObserverError()noexcept {
    auto now=GetTickCount64();auto previous=lastObserverError.load();
    if(now-previous>10000&&lastObserverError.compare_exchange_strong(previous,now)) {
        try {QueueLog(L"OBSERVER_ERROR: A UI observation failed; game rendering continues.");}catch(...){}
    }
}
struct TextureTagScope {
    CurrentTextureTag previous;
    TextureTagScope(const wchar_t* body)noexcept {
        previous.name.swap(currentTextureTag.name);previous.device=currentTextureTag.device;
        currentTextureTag.device=Read<std::uint32_t>(image+0x420C040,UINT32_MAX);
        try {
            // Ghidra AA7830 verifies that the interpreter's third argument is
            // UTF16, not an ANSI string or a std::string object.
            std::wstring raw;
            for(size_t i=0,commas=0;i<192;++i) {
                wchar_t ch=0;
                if(!SafeCopy(reinterpret_cast<std::uintptr_t>(body)+i*2,&ch,2)){raw.clear();break;}
                if(!ch||ch==L'~')break;
                raw+=ch;if(ch==L','&&++commas==2)break;
            }
            currentTextureTag.name=TextureTagName(raw);
        }catch(...){ObserverError();}
    }
    ~TextureTagScope()noexcept {currentTextureTag.name.swap(previous.name);currentTextureTag.device=previous.device;}
};
// A7C440 calls F9BD70 synchronously for every layout in all three UI display
// lists, then seals their draw contexts with F992F0/F99790. A worker must never
// splice per-pane observations from an unfinished pass into the last frame.
static NativeDialogState ReadCommonDialog(){
    NativeDialogState result;
    const auto pointer=Read<std::uintptr_t>(image+0x419F470);
    if(!pointer||Read<std::uintptr_t>(pointer+0x10)!=image+0x14E7E50)return result;
    const auto wrapper=Read<std::uintptr_t>(pointer+0xE8);
    const auto owner=wrapper?Read<std::uintptr_t>(wrapper+0x20):0;
    if(!owner||Read<std::uintptr_t>(owner)!=image+0x17393A0)return result;
    result.pointer=pointer;result.owner=owner;result.lastSeen=GetTickCount64();
    if(!SafeCopy(pointer+0x610,&result.state,sizeof(result.state))||
        !SafeCopy(pointer+0x614,&result.kind,sizeof(result.kind))||
        !SafeCopy(pointer+0x594,&result.phase,sizeof(result.phase))||
        !SafeCopy(pointer+0x5D8,&result.selection,sizeof(result.selection))||
        !SafeCopy(pointer+0x5E0,&result.timed,sizeof(result.timed)))return {};
    // The body pointer is retained after close. Neither it nor the private
    // copied/queued message buffer may authorize closing/idle words.
    if(result.state==1||result.state==2){
        if(!SafeCopy(pointer+0x188,&result.body,sizeof(result.body))||
            !SafeCopy(pointer+0x590,&result.bodyLength,sizeof(result.bodyLength)))return {};
        if(result.timed==1&&!SafeCopy(pointer+0x5E8,result.digits.data(),sizeof(result.digits)))return {};
    }
    return result;
}
static bool CommonDialogSubmitted(std::uintptr_t ui,std::uintptr_t owner){
    std::uintptr_t begin=0,end=0;
    if(!owner||!SafeCopy(ui+0xC0,&begin,sizeof(begin))||!SafeCopy(ui+0xC8,&end,sizeof(end))||
        !begin||end<begin||(end-begin)%16||(end-begin)/16>4096)return false;
    bool found=false;
    for(auto entry=begin;entry<end;entry+=16){
        std::uintptr_t layout=0;
        if(!SafeCopy(entry,&layout,sizeof(layout)))return false;
        if(layout==owner){if(found)return false;found=true;}
    }
    return found;
}
struct NormalPauseCapture {
    std::uintptr_t mode=0,owner=0;
    int row=-1,count=-1;
};
static thread_local NormalPauseCapture frameNormalPause;

static NormalPauseCapture ReadNormalPause() {
    const auto manager=Read<std::uintptr_t>(image+0x417BD80);
    const auto begin=Read<std::uintptr_t>(manager),end=Read<std::uintptr_t>(manager+8);
    if(!begin||end<=begin||end-begin>16*8||(end-begin)%8||
        Read<std::uint8_t>(manager+0x30,255)!=0)return {};
    const auto mode=Read<std::uintptr_t>(end-8);
    if(Read<std::uintptr_t>(mode)!=image+0x1469798||
        Read<std::uintptr_t>(mode+8)!=image+0x14696D8)return {};
    const auto battle=Read<std::uintptr_t>(image+0x415E148);
    if(!battle||Read<std::uint8_t>(battle+0x9E0)!=1)return {};
    // CPauseMode's slot 5 submits this layout. Its slot 3 updates the
    // CTouchMenu selection and help together in interactive phase 1.
    const auto owner=Read<std::uintptr_t>(Read<std::uintptr_t>(mode+0x140)+0x20);
    if(Read<std::uintptr_t>(owner)!=image+0x17393A0)return {};
    NormalPauseCapture result{mode,owner};
    if(Read<int>(mode+0xF8,-1)==1){
        const int row=Read<int>(mode+0x14,-1),count=Read<int>(mode+0x1E0,-1);
        if(row>=0&&row<count&&count<=5){result.row=row;result.count=count;}
    }
    return result;
}
static void CommonDialogUpdate(void* object){
    originalCommonDialogUpdate(object);
    try{
        if(reinterpret_cast<std::uintptr_t>(object)!=Read<std::uintptr_t>(image+0x419F470))return;
        const auto state=ReadCommonDialog();std::lock_guard<std::mutex> lock(dialogMutex);dialogTracker.Observe(state);
    }catch(...){ObserverError();}
}
struct UiFrameScope {
    bool active=false,finished=false;
    explicit UiFrameScope(std::uintptr_t ui)noexcept {
        try {
            completedFrames.Begin();frameObservationFailed=false;frameDialogBody={};frameDialog={};active=true;
            const auto state=ReadCommonDialog();const auto submitted=CommonDialogSubmitted(ui,state.owner);
            {std::lock_guard<std::mutex> lock(dialogMutex);frameDialog=dialogTracker.Bind(state,submitted,GetTickCount64());}
            const auto pause=ReadNormalPause();
            if(pause.mode&&(pause.mode!=frameNormalPause.mode||pause.row!=frameNormalPause.row||pause.count!=frameNormalPause.count))
                QueueLog(L"PAUSE_FOCUS mode="+std::to_wstring(pause.mode)+L" owner="+std::to_wstring(pause.owner)+
                    L" row="+std::to_wstring(pause.row)+L" count="+std::to_wstring(pause.count));
            frameNormalPause=pause;
            collectingFrame=true;
        }catch(...){if(active)frameObservationFailed=true;ObserverError();}
    }
    void Finish()noexcept {
        if(!active)return;collectingFrame=false;
        try {
            if(frameObservationFailed)completedFrames.Discard();else {
                {std::lock_guard<std::mutex> lock(dialogMutex);dialogTracker.Finish(frameDialog,frameDialogBody.Ready());}
                completedFrames.Complete(GetTickCount64(),frameDialog);
            }
            finished=true;
        }catch(...){ObserverError();}
    }
    ~UiFrameScope()noexcept {
        if(!active)return;collectingFrame=false;
        if(!finished){try {completedFrames.Discard();}catch(...){ObserverError();}}
    }
};
static void UiDraw(void* object) {
    const auto pointer=reinterpret_cast<std::uintptr_t>(object);
    if(collectingFrame||pointer!=Read<std::uintptr_t>(image+0x419F5C0)||Read<int>(pointer+0x140,-1)!=2) {
        originalUiDraw(object);return;
    }
    std::unique_lock<std::mutex> writer(frameWriterMutex,std::defer_lock);
    try {writer.lock();}catch(...){ObserverError();originalUiDraw(object);return;}
    UiFrameScope frame(pointer);originalUiDraw(object);frame.Finish();
}
static void ObserveGlyph(void* entry)noexcept {
    try {
        if(currentTextureTag.name.empty()||currentTextureTag.device==UINT32_MAX||
            currentTextureTag.device!=Read<std::uint32_t>(image+0x420C040,UINT32_MAX))return;
        struct GlyphEntry {std::uintptr_t texture,layout;std::uint32_t rect[6];};
        static_assert(sizeof(GlyphEntry)==40,"Native tag entry has two strings and six rectangle fields");
        GlyphEntry value{};
        if(!SafeCopy(reinterpret_cast<std::uintptr_t>(entry),&value,sizeof(value))||!value.texture||!value.layout)return;
        auto texture=ReadName(value.texture),layout=ReadName(value.layout);
        auto name=RenderedGlyphName(layout,texture,{value.rect[0],value.rect[1],value.rect[2],value.rect[3]});
        bool changed=SetRenderedIconName(currentTextureTag.device,currentTextureTag.name,name);
        if(name.empty()) {
            std::wstring key=std::to_wstring(currentTextureTag.device)+L" "+currentTextureTag.name+L" "+
                Utf8ToWide(layout)+L" "+Utf8ToWide(texture)+L" "+std::to_wstring(value.rect[0])+L" "+std::to_wstring(value.rect[1]);
            std::lock_guard<std::mutex> lock(unmappedGlyphMutex);
            if(unmappedGlyphs.size()>2048)unmappedGlyphs.clear();
            if(!unmappedGlyphs.insert(key).second)return;
        }else if(!changed)return;
        std::wostringstream line;line<<(name.empty()?L"UNMAPPED_GLYPH ":L"GLYPH ")<<L"device="<<currentTextureTag.device<<L" tag="<<currentTextureTag.name<<L" name="<<name<<
            L" layout="<<Utf8ToWide(layout)<<L" texture="<<Utf8ToWide(texture)<<L" rect="<<value.rect[0]<<L","<<value.rect[1]<<L","<<value.rect[2]<<L","<<value.rect[3];
        QueueLog(line.str());
    }catch(...){ObserverError();}
}
static std::uintptr_t TagInterpreter(void* object,char operation,const wchar_t* body) {
    TextureTagScope scope(body);
    return originalTagInterpreter(object,operation,body);
}
static void* GlyphById(void* manager,void* entry,std::uint32_t id) {
    auto result=originalGlyphById(manager,entry,id);ObserveGlyph(result);return result;
}
static void* GlyphByName(void* manager,void* entry,const char* name) {
    auto result=originalGlyphByName(manager,entry,name);ObserveGlyph(result);return result;
}
static void OpeningUpdate(void* object) {
    originalOpeningUpdate(object);
    try {
        auto pointer=reinterpret_cast<std::uintptr_t>(object);
        if(Read<std::uintptr_t>(pointer)!=image+0x14B0EE8)return;
        // The Free Edition intro is CDemoMode, dispatched by CTitleModeCS.
        // Ghidra verifies +8: state 2 is playing; state 4 finishes/skips it.
        const auto step=Read<int>(pointer+8,-1);
        std::lock_guard<std::mutex> lock(openingMutex);
        if(openingObservation.pointer!=pointer||openingObservation.step!=step)
            QueueLog(L"DEMO_STATE step="+std::to_wstring(step));
        openingObservation={pointer,step,GetTickCount64()};
    }catch(...){ObserverError();}
}

static void MissionsUpdate(void* object) {
    originalMissionsUpdate(object);
    try {
        const auto pointer=reinterpret_cast<std::uintptr_t>(object);
        if(Read<std::uintptr_t>(pointer)!=image+0x147BE10)return;
        // CLayoutMissionList embeds category/body wrappers at +10/+C8.
        // 107C90 state 3 uses the category controller at +270 (index +28C).
        // State 4 uses the body controller at +360 (visible row index +37C).
        // State 1 is an earlier menu stage; its +19C index is not a condition.
        const auto categoryOwner=Read<std::uintptr_t>(Read<std::uintptr_t>(pointer+0x28)+0x20);
        const auto bodyOwner=Read<std::uintptr_t>(Read<std::uintptr_t>(pointer+0xE0)+0x20);
        if(Read<std::uintptr_t>(categoryOwner)!=image+0x17393A0||Read<std::uintptr_t>(bodyOwner)!=image+0x17393A0)return;
        MissionObservation value{pointer,categoryOwner,Read<int>(pointer+0x450,-1),Read<int>(pointer+0x28C,-1),Read<int>(pointer+0x37C,-1),GetTickCount64()};
        std::lock_guard<std::mutex> lock(missionMutex);
        if(missionObservations.size()>32)missionObservations.clear();
        const auto prior=missionObservations.find(bodyOwner);
        if(prior==missionObservations.end()||prior->second.state!=value.state||prior->second.category!=value.category||prior->second.row!=value.row)
            QueueLog(L"MISSION_FOCUS body="+std::to_wstring(bodyOwner)+L" categories="+std::to_wstring(categoryOwner)+
                L" state="+std::to_wstring(value.state)+L" category="+std::to_wstring(value.category)+L" row="+std::to_wstring(value.row));
        missionObservations[bodyOwner]=value;
    }catch(...){ObserverError();}
}
static std::uintptr_t VectorElement(std::uintptr_t vector,size_t stride,int index,size_t limit) {
    if(index<0)return 0;
    const auto begin=Read<std::uintptr_t>(vector),end=Read<std::uintptr_t>(vector+8);
    if(!begin||end<begin||(end-begin)%stride)return 0;
    const auto count=(end-begin)/stride;
    return count<=limit&&static_cast<size_t>(index)<count?begin+static_cast<size_t>(index)*stride:0;
}
static int MenuItemId(std::uintptr_t menu) {
    if(!menu)return -1;
    // A34A00: items[absolute x][absolute y].id. Bound both native vectors
    // before reading; never call a game accessor on the speech worker.
    const auto column=VectorElement(menu+0x58,0x18,Read<int>(menu+8,-1),100);
    const auto item=column?VectorElement(column,8,Read<int>(menu+0xC,-1),100):0;
    return item?Read<int>(item,-1):-1;
}
static bool ShortPaneText(std::uintptr_t pane,std::wstring& result) {
    const auto pointer=Read<std::uintptr_t>(pane+0x168);if(!pointer)return false;
    result.clear();
    for(size_t i=0;i<256;++i) {
        wchar_t c=0;if(!SafeCopy(pointer+i*sizeof(c),&c,sizeof(c)))return false;
        if(!c)return true;result+=c;
    }
    return false;
}
static bool BindingCellIndex(const std::string& name,int& row,int& column) {
    const std::string prefix="TextBox_choice_";const auto n=prefix.size();
    if(name.size()!=n+7||name.compare(0,n,prefix)||name.compare(n,3,"000")||name[n+4]!='_'||
        name[n+3]<'0'||name[n+3]>'2'||name[n+5]<'0'||name[n+5]>'9'||name[n+6]<'0'||name[n+6]>'9')return false;
    column=name[n+3]-'0';row=(name[n+5]-'0')*10+name[n+6]-'0';return row<14;
}
static void OptionsBindingsUpdate(void* object) {
    originalOptionsBindingsUpdate(object);
    try {
        const auto pointer=reinterpret_cast<std::uintptr_t>(object);
        if(Read<std::uintptr_t>(pointer)!=image+0x14B3008)return;
        OptionsBindingsObservation value;value.pointer=pointer;
        value.owner=Read<std::uintptr_t>(Read<std::uintptr_t>(pointer+0x1C0)+0x20);
        if(Read<std::uintptr_t>(value.owner)!=image+0x17393A0)return;
        const auto menus=VectorElement(pointer+0xD8,0x18,4,10);
        const auto grid=menus?VectorElement(menus,0x98,0,64):0;
        value.scroll=grid?Read<int>(grid+0x2C,-1):-1;if(value.scroll<0||value.scroll>17)return;
        // F7D270 traverses this CLayout pane list. Read the same TextBoxes
        // after620B10 writes all42 cells, including real empty strings. This
        // avoids calling a game lookup and never reads save/binding tables.
        auto node=Read<std::uintptr_t>(value.owner+0x28);size_t known=0;
        for(size_t count=0;node&&node!=value.owner+0x48&&count<4096;++count) {
            const auto pane=Read<std::uintptr_t>(node+0x10);
            const auto name=ReadName(Read<std::uintptr_t>(pane+0xB0));int row=-1,column=-1;
            if(Read<std::uintptr_t>(pane+0xC8)==value.owner&&BindingCellIndex(name,row,column)) {
                auto& cell=value.rows[row][column];cell.pointer=pane;cell.known=ShortPaneText(pane,cell.text);if(cell.known)++known;
            }
            const auto next=Read<std::uintptr_t>(node+8);if(next==node)break;node=next;
        }
        std::lock_guard<std::mutex> lock(optionsMutex);
        if(optionsBindingsObservations.size()>16)optionsBindingsObservations.clear();
        optionsBindingsObservations[value.owner]=std::move(value);
        QueueLog(L"OPTIONS_BINDINGS owner="+std::to_wstring(Read<std::uintptr_t>(Read<std::uintptr_t>(pointer+0x1C0)+0x20))+L" known="+std::to_wstring(known));
    }catch(...){ObserverError();}
}
static std::uintptr_t ActiveOptionsLayout(std::uintptr_t mode) {
    if(Read<std::uintptr_t>(mode)!=image+0x14B3008||
        Read<int>(mode+0xA8,-1)!=4||Read<std::uint8_t>(mode+0xB69,1)!=0)return 0;
    const auto manager=Read<std::uintptr_t>(image+0x417BD80);
    const auto begin=Read<std::uintptr_t>(manager),end=Read<std::uintptr_t>(manager+8);
    if(!begin||end<=begin||end-begin>16*8||(end-begin)%8||Read<std::uintptr_t>(end-8)!=mode)return 0;
    const auto owner=Read<std::uintptr_t>(Read<std::uintptr_t>(mode+0x108)+0x20);
    return Read<std::uintptr_t>(owner)==image+0x17393A0?owner:0;
}

static WORD CueDirections() {
    WORD buttons=0;
    if(GetAsyncKeyState(VK_UP)&0x8000)buttons|=XINPUT_GAMEPAD_DPAD_UP;
    if(GetAsyncKeyState(VK_DOWN)&0x8000)buttons|=XINPUT_GAMEPAD_DPAD_DOWN;
    if(GetAsyncKeyState(VK_LEFT)&0x8000)buttons|=XINPUT_GAMEPAD_DPAD_LEFT;
    if(GetAsyncKeyState(VK_RIGHT)&0x8000)buttons|=XINPUT_GAMEPAD_DPAD_RIGHT;
    // Ordinal 2 of the game's XInput 1.3 import is XInputGetState.
    using GetState=DWORD(WINAPI*)(DWORD,XINPUT_STATE*);
    const auto state=reinterpret_cast<GetState>(Read<std::uintptr_t>(image+0x141D740));
    if(!state)return buttons;
    for(DWORD slot=0;slot<XUSER_MAX_COUNT;++slot){
        XINPUT_STATE pad{};
        if(state(slot,&pad)!=ERROR_SUCCESS)continue;
        buttons|=pad.Gamepad.wButtons&0xf;
        if(pad.Gamepad.sThumbLY>16384)buttons|=XINPUT_GAMEPAD_DPAD_UP;
        if(pad.Gamepad.sThumbLY<-16384)buttons|=XINPUT_GAMEPAD_DPAD_DOWN;
        if(pad.Gamepad.sThumbLX<-16384)buttons|=XINPUT_GAMEPAD_DPAD_LEFT;
        if(pad.Gamepad.sThumbLX>16384)buttons|=XINPUT_GAMEPAD_DPAD_RIGHT;
    }
    return buttons;
}

HWND ForegroundGameWindow() {
    const auto window=GetForegroundWindow();
    DWORD process=0;
    if(!window||!GetWindowThreadProcessId(window,&process)||process!=GetCurrentProcessId()||IsIconic(window))return nullptr;
    wchar_t name[32]{};
    return GetClassNameW(window,name,_countof(name))&&wcscmp(name,L"Decade")==0?window:nullptr;
}

static void OptionsIdle(void* object) {
    try {
        const auto mode=reinterpret_cast<std::uintptr_t>(object);
        const auto owner=ActiveOptionsLayout(mode);
        const auto tab=Read<int>(mode+0xAC,-1);
        const auto boundary=tab==0?OptionsBoundary::First:tab==9?OptionsBoundary::Last:OptionsBoundary::Neither;
        if(owner&&boundary!=OptionsBoundary::Neither&&!ForegroundGameWindow()) {
            // Leave the current row intact while away. Do not read controls or
            // change settings. The native update still closes a departing menu.
            std::lock_guard<std::mutex> lock(cueOptionsMutex);
            if(cueOptionsMenu.Owner()==owner)cueDirectionsHeld=0xffff;
        }else if(owner&&boundary!=OptionsBoundary::Neither&&
                 Read<std::uint8_t>(mode+0x296)!=0&&Read<std::uint8_t>(mode+0x29F)!=0) {
            using GetPad=std::uintptr_t(*)(unsigned);
            using PadKey=bool(*)(std::uintptr_t,int);
            const auto pad=reinterpret_cast<GetPad>(image+0xD82230)(0);
            if(pad&&Read<std::uintptr_t>(pad)) {
                const auto edge=reinterpret_cast<PadKey>(image+0xD78600);
                const auto menuEdge=reinterpret_cast<PadKey>(image+0xD78800);
                CueOptionsKeys keys;
                keys.previousTab=edge(pad,7);
                keys.nextTab=edge(pad,8);
                keys.back=menuEdge(pad,10);
                std::lock_guard<std::mutex> lock(cueOptionsMutex);
                if(cueOptionsMenu.Owner()==owner) {
                    const WORD current=CueDirections();
                    const WORD pressed=current&~cueDirectionsHeld;
                    cueDirectionsHeld=current;
                    keys.up=(pressed&XINPUT_GAMEPAD_DPAD_UP)!=0;
                    keys.down=(pressed&XINPUT_GAMEPAD_DPAD_DOWN)!=0;
                    keys.left=(pressed&XINPUT_GAMEPAD_DPAD_LEFT)!=0;
                    keys.right=(pressed&XINPUT_GAMEPAD_DPAD_RIGHT)!=0;
                }else{
                    if(edge(pad,0xF))keys.previousTab=keys.nextTab=false;
                    cueDirectionsHeld=(keys.nextTab||keys.previousTab)?CueDirections():0;
                }
                if(cueOptionsMenu.Handle(owner,boundary,keys))return;
            }
        }else{
            std::lock_guard<std::mutex> lock(cueOptionsMutex);
            cueOptionsMenu.Close();
        }
    }catch(...){ObserverError();}
    originalOptionsIdle(object);
}

static void OptionsUpdate(void* object) {
    originalOptionsUpdate(object);
    try {
        const auto pointer=reinterpret_cast<std::uintptr_t>(object);
        if(Read<std::uintptr_t>(pointer)!=image+0x14B3008)return;
        OptionsObservation value;value.pointer=pointer;value.valueEnabled.fill(-1);
        value.mainOwner=Read<std::uintptr_t>(Read<std::uintptr_t>(pointer+0x108)+0x20);
        value.bindingOwner=Read<std::uintptr_t>(Read<std::uintptr_t>(pointer+0x1C0)+0x20);
        if(Read<std::uintptr_t>(value.mainOwner)!=image+0x17393A0)return;
        if(Read<std::uintptr_t>(value.bindingOwner)!=image+0x17393A0)value.bindingOwner=0;
        value.state=Read<int>(pointer+0xA8,-1);value.tab=Read<int>(pointer+0xAC,-1);
        if(value.state!=4) {
            std::lock_guard<std::mutex> lock(cueOptionsMutex);
            if(cueOptionsMenu.Owner()==value.mainOwner)cueOptionsMenu.Close();
        }
        value.lastSeen=GetTickCount64();
        if(value.tab<0||value.tab>=10)return;
        const auto tabMenu=VectorElement(pointer+0xC0,0x98,value.tab,10);
        const auto rows=VectorElement(pointer+0xD8,0x18,value.tab,10);
        value.row=MenuItemId(tabMenu);
        for(int i=0;i<static_cast<int>(value.valueEnabled.size());++i) {
            const auto menu=rows?VectorElement(rows,0x98,i,64):0;
            if(menu){const auto move=Read<std::uint8_t>(menu+0x4F,2);if(move<=1)value.valueEnabled[i]=move;}
        }
        if(value.tab==4) {
            // Keyboard settings uses one three-column CMenu, rather than one
            // value menu per row. Its absolute row equals visible row+scroll.
            const auto grid=rows?VectorElement(rows,0x98,0,64):0;
            value.row=grid?Read<int>(grid+0xC,-1):-1;value.column=grid?Read<int>(grid+8,-1):-1;
            value.scroll=grid?Read<int>(grid+0x2C,-1):-1;
            value.valueEnabled.fill(-1);
        }
        std::lock_guard<std::mutex> lock(optionsMutex);
        if(optionsObservations.size()>32)optionsObservations.clear();
        const auto prior=optionsObservations.find(value.mainOwner);
        if(prior==optionsObservations.end()||prior->second.state!=value.state||prior->second.tab!=value.tab||
            prior->second.row!=value.row||prior->second.column!=value.column)
            QueueLog(L"OPTIONS_FOCUS owner="+std::to_wstring(value.mainOwner)+L" state="+std::to_wstring(value.state)+
                L" tab="+std::to_wstring(value.tab)+L" row="+std::to_wstring(value.row)+L" column="+std::to_wstring(value.column));
        optionsObservations[value.mainOwner]=value;
        if(value.bindingOwner)optionsObservations[value.bindingOwner]=value;
    }catch(...){ObserverError();}
}
static std::uintptr_t TutorialTopMode(std::uintptr_t parent) {
    // 642930 updates slot 3 on the top mode, then slot 4 bottom-to-top.
    // Only these two current stack configurations update the lesson's page.
    const auto manager=Read<std::uintptr_t>(image+0x417BD80);
    if(!manager||Read<std::uint8_t>(manager+0x30,255)!=0)return 0;
    const auto begin=Read<std::uintptr_t>(manager),end=Read<std::uintptr_t>(manager+8);
    if(!begin||end<=begin||(end-begin)%8||(end-begin)>16*8)return 0;
    const auto top=Read<std::uintptr_t>(end-8),vtable=Read<std::uintptr_t>(top);
    if(top==parent&&vtable==image+0x14B4018)return top;
    if(vtable==image+0x14B4068&&end-begin>=16&&Read<std::uintptr_t>(end-16)==parent)return top;
    return 0;
}
static bool CombatPauseReady(std::uintptr_t parent,std::uintptr_t top,std::uintptr_t control,std::uintptr_t battle) {
    // The active InGame mode continues updating both C03 controls while paused.
    // Require both hidden, the verified touch menu and the actual pause flag.
    return top&&Read<std::uintptr_t>(top)==image+0x14B4068&&
        Read<std::uintptr_t>(parent+0x7C8)==image+0x14696D8&&battle&&
        battle==Read<std::uintptr_t>(image+0x415E148)&&Read<std::uint8_t>(battle+0x9E0,255)==1&&
        Read<int>(top+0x407B8+0x170,-1)==3&&Read<int>(top+0x407B8+0x174,-1)==0&&
        control&&control==Read<std::uintptr_t>(image+0x4193720)&&
        Read<int>(control+0x170,-1)==3&&Read<int>(control+0x174,-1)==0&&
        Read<std::uint8_t>(control+0x17C,255)==0&&Read<std::uint8_t>(control+0x26C,255)==0&&
        Read<std::uint8_t>(control+0x26D,255)==0&&Read<std::uintptr_t>(image+0x4193720)==control&&
        Read<std::uintptr_t>(image+0x415E148)==battle;
}
static bool CombatObjectiveReady(std::uintptr_t parent,std::uintptr_t top,std::uintptr_t control,
    std::uintptr_t head,std::uintptr_t owner,std::uintptr_t battle,bool completion=false) {
    // 8511A0 updates head+E0 before 63E940. Match 9AEF20's public HUD
    // show gates; do not read its task IDs, string table or actor conditions.
    const auto hud=head+0xE0;
    const auto state=Read<int>(parent+8,-1);
    if(!head||!control||!owner||Read<std::uintptr_t>(parent)!=image+0x14B4018||
        (state!=6&&(!completion||state!=0x14))||top!=TutorialTopMode(parent)||Read<std::uintptr_t>(top)!=image+0x14B4068||
        control!=Read<std::uintptr_t>(image+0x4193720)||Read<std::uintptr_t>(control+0x270)!=head||
        Read<std::uintptr_t>(Read<std::uintptr_t>(hud+0x18)+0x20)!=owner||Read<std::uintptr_t>(owner)!=image+0x17393A0||
        Read<int>(hud+0xE0,-1)!=3||Read<std::uint8_t>(hud+0x190,0)!=1||Read<std::uint8_t>(hud+0x193,255)>1||
        !battle||battle!=Read<std::uintptr_t>(image+0x415E148)||Read<std::uint8_t>(battle+0x9BB,0)==0||
        Read<std::uint8_t>(battle+0x11,255)>(completion?1:0)||Read<std::uint8_t>(battle+0x9E0,255)!=0||
        Read<int>(control+0x170,-1)!=3||Read<int>(control+0x174,-1)!=0||Read<std::uint8_t>(control+0x17C,255)!=0||
        Read<std::uint8_t>(control+0x25D,255)!=0||Read<std::uint8_t>(control+0x26C,255)!=0||Read<std::uint8_t>(control+0x26D,255)!=0||
        Read<int>(top+0x407B8+0x170,-1)!=3||Read<int>(top+0x407B8+0x174,-1)!=0)return false;
    // Live UI-only probes show B+11 becomes 1 while COMPLETE is drawn.
    // This separate permission is consumed only by the opaque COMPLETE
    // picture with H+193 == 1, never by active or retained objective text.
    if(completion&&Read<std::uint8_t>(hud+0x193,255)!=1)return false;
    const auto overlayManager=Read<std::uintptr_t>(image+0x419F168),dialog=Read<std::uintptr_t>(image+0x419F470);
    std::uintptr_t overlay=0;
    if(!overlayManager||!dialog||Read<int>(dialog+0x610,-1)!=0||
        !SafeCopy(overlayManager+0x60,&overlay,sizeof(overlay)))return false;
    int overlayState=-1;
    // 93FA30 passes manager+60 to 958C80, which suppresses states3/4.
    if(overlay&&(!SafeCopy(overlay+0x5EC,&overlayState,sizeof(overlayState))||overlayState==3||overlayState==4))return false;
    return Read<std::uintptr_t>(image+0x419F168)==overlayManager&&Read<std::uintptr_t>(overlayManager+0x60)==overlay&&
        Read<std::uintptr_t>(image+0x419F470)==dialog&&Read<std::uintptr_t>(image+0x4193720)==control&&
        Read<std::uintptr_t>(control+0x270)==head&&Read<std::uintptr_t>(image+0x415E148)==battle;
}
static bool CombatBannerReady(std::uintptr_t parent,std::uintptr_t top,std::uintptr_t banner,
    std::uintptr_t owner,std::uintptr_t control,std::uintptr_t battle) {
    const auto state=Read<int>(parent+8,-1),bannerState=Read<int>(banner+0xC0,-1);
    if(Read<std::uintptr_t>(parent)!=image+0x14B4018||(state!=6&&state!=0x14)||
        !top||top!=TutorialTopMode(parent)||Read<std::uintptr_t>(top)!=image+0x14B4068||banner!=top+0x406C8||
        !owner||Read<std::uintptr_t>(owner)!=image+0x17393A0||
        Read<std::uintptr_t>(Read<std::uintptr_t>(banner+0x18)+0x20)!=owner||
        Read<int>(banner+0xBC,-1)!=2||(bannerState!=1&&bannerState!=2)||
        !control||control!=Read<std::uintptr_t>(image+0x4193720)||Read<int>(control+0x170,-1)!=3||
        Read<int>(control+0x174,-1)!=0||Read<std::uint8_t>(control+0x17C,255)!=0||
        Read<std::uint8_t>(control+0x25D,255)!=0||Read<std::uint8_t>(control+0x26C,255)!=0||Read<std::uint8_t>(control+0x26D,255)!=0||
        !battle||battle!=Read<std::uintptr_t>(image+0x415E148)||Read<std::uint8_t>(battle+0x9E0,255)!=0||
        Read<std::uint8_t>(battle+0x11,255)>1||Read<int>(top+0x407B8+0x170,-1)!=3||
        Read<int>(top+0x407B8+0x174,-1)!=0)return false;
    const auto manager=Read<std::uintptr_t>(image+0x419F168),dialog=Read<std::uintptr_t>(image+0x419F470);
    std::uintptr_t overlay=0;
    if(!manager||!dialog||Read<int>(dialog+0x610,-1)!=0||!SafeCopy(manager+0x60,&overlay,sizeof(overlay)))return false;
    int overlayState=-1;
    if(overlay&&(!SafeCopy(overlay+0x5EC,&overlayState,sizeof(overlayState))||overlayState==3||overlayState==4))return false;
    return manager==Read<std::uintptr_t>(image+0x419F168)&&Read<std::uintptr_t>(manager+0x60)==overlay&&
        dialog==Read<std::uintptr_t>(image+0x419F470)&&control==Read<std::uintptr_t>(image+0x4193720)&&
        battle==Read<std::uintptr_t>(image+0x415E148)&&Read<std::uintptr_t>(Read<std::uintptr_t>(banner+0x18)+0x20)==owner;
}
static void RecordTutorial(TutorialObservation value) {
    std::lock_guard<std::mutex> lock(tutorialMutex);
    if(tutorialObservations.size()>16)tutorialObservations.clear();
    const auto prior=tutorialObservations.find(value.owner);
    if(value.kind==0&&value.bannerOwner) {
        const bool same=prior!=tutorialObservations.end()&&prior->second.pointer==value.pointer&&
            prior->second.bannerControl==value.bannerControl&&prior->second.bannerOwner==value.bannerOwner&&
            prior->second.bannerLesson==value.bannerLesson&&prior->second.bannerTop==value.bannerTop;
        if(same)value.bannerEpoch=prior->second.bannerEpoch;
        if((value.bannerState==1||value.bannerState==2)&&(!same||!value.bannerEpoch||
            (value.bannerState==1&&prior->second.bannerState!=1)||
            (value.bannerHold>=0&&value.bannerHold<=60&&value.bannerHold>prior->second.bannerHold+0.0001f)))
            value.bannerEpoch=++tutorialBannerEpoch;
        if(!same||prior->second.bannerState!=value.bannerState||prior->second.bannerEpoch!=value.bannerEpoch||
            prior->second.bannerReady!=value.bannerReady)
            QueueLog(L"TUTORIAL_BANNER owner="+std::to_wstring(value.bannerOwner)+L" state="+std::to_wstring(value.bannerState)+
                L" opening="+std::to_wstring(value.bannerEpoch)+L" ready="+std::to_wstring(value.bannerReady));
    }
    if(value.kind==0&&value.objectiveOwner) {
        const bool same=prior!=tutorialObservations.end()&&prior->second.kind==0&&prior->second.pointer==value.pointer&&
            prior->second.objectiveControl==value.objectiveControl&&prior->second.objectiveHead==value.objectiveHead&&
            prior->second.objectiveOwner==value.objectiveOwner;
        if(same)value.objectiveEpoch=prior->second.objectiveEpoch;
        if(value.objectiveShown&&(!same||!value.objectiveEpoch||!prior->second.objectiveShown))value.objectiveEpoch=++tutorialObjectiveEpoch;
        if(value.objectivesComplete) {
            if(same&&prior->second.objectivesComplete)value.completionEpoch=prior->second.completionEpoch;
            if(!value.completionEpoch)value.completionEpoch=++tutorialCompletionEpoch;
        }
    }
    bool objectiveChanged=prior==tutorialObservations.end()||prior->second.objectiveOwner!=value.objectiveOwner||
        prior->second.objectiveHead!=value.objectiveHead||prior->second.objectiveEpoch!=value.objectiveEpoch||
        prior->second.objectiveShown!=value.objectiveShown||prior->second.objectiveReady!=value.objectiveReady||
        prior->second.objectiveCompletionReady!=value.objectiveCompletionReady||prior->second.completionEpoch!=value.completionEpoch||
        prior->second.objectivesComplete!=value.objectivesComplete;
    if(!objectiveChanged)for(size_t i=0;i<value.objectiveRows.size();++i) {
        const auto& a=prior->second.objectiveRows[i];const auto& b=value.objectiveRows[i];
        if(a.text!=b.text||a.clearedText!=b.clearedText||a.state!=b.state||a.shown!=b.shown||a.pending!=b.pending)objectiveChanged=true;
    }
    if(objectiveChanged&&((prior!=tutorialObservations.end()&&prior->second.objectiveOwner)||value.objectiveOwner)) {
        std::wstring rows;
        for(const auto& row:value.objectiveRows)rows+=L" "+std::to_wstring(row.state)+L"/"+std::to_wstring(row.shown)+L"/"+std::to_wstring(row.pending);
        QueueLog(L"TUTORIAL_OBJECTIVES owner="+std::to_wstring(value.objectiveOwner)+L" head="+std::to_wstring(value.objectiveHead)+
            L" opening="+std::to_wstring(value.objectiveEpoch)+L" shown="+std::to_wstring(value.objectiveShown)+
            L" ready="+std::to_wstring(value.objectiveReady)+L" completionReady="+std::to_wstring(value.objectiveCompletionReady)+
            L" completionEpoch="+std::to_wstring(value.completionEpoch)+L" complete="+std::to_wstring(value.objectivesComplete)+L" rows="+rows);
    }
    if((value.kind==0||value.kind==1)&&value.windowOwner) {
        const bool same=prior!=tutorialObservations.end()&&prior->second.kind==value.kind&&
            prior->second.pointer==value.pointer&&prior->second.windowOwner==value.windowOwner&&
            prior->second.windowControl==value.windowControl;
        if(same)value.windowEpoch=prior->second.windowEpoch;
        // A new opening can reuse the same page/count and every layout pointer.
        // Keep its generation private; no topic IDs or resource tables are read.
        if(value.windowState>=1&&value.windowState<=3&&
            (!same||!value.windowEpoch||prior->second.windowState<=0||prior->second.windowState>3))
            value.windowEpoch=++tutorialWindowEpoch;
    }
    if(prior==tutorialObservations.end()||prior->second.state!=value.state||prior->second.category!=value.category||
        prior->second.row!=value.row||prior->second.kind!=value.kind||prior->second.scroll!=value.scroll||
        prior->second.windowOwner!=value.windowOwner||prior->second.windowState!=value.windowState||
        prior->second.page!=value.page||prior->second.pageCount!=value.pageCount||prior->second.windowEpoch!=value.windowEpoch||
        prior->second.windowReady!=value.windowReady||prior->second.topMode!=value.topMode||
        prior->second.returnCode!=value.returnCode||prior->second.returnType!=value.returnType||prior->second.returnVariant!=value.returnVariant||
        prior->second.pauseOwner!=value.pauseOwner||prior->second.pauseRow!=value.pauseRow||prior->second.pauseCount!=value.pauseCount||prior->second.pauseReady!=value.pauseReady)
        QueueLog(L"TUTORIAL_FOCUS owner="+std::to_wstring(value.owner)+L" kind="+std::to_wstring(value.kind)+
            L" state="+std::to_wstring(value.state)+L" category="+std::to_wstring(value.category)+
            L" row="+std::to_wstring(value.row)+L" scroll="+std::to_wstring(value.scroll)+
            L" window="+std::to_wstring(value.windowOwner)+L" windowState="+std::to_wstring(value.windowState)+
            L" page="+std::to_wstring(value.page)+L" pages="+std::to_wstring(value.pageCount)+
            L" settled="+std::to_wstring(value.windowReady)+L" top="+std::to_wstring(value.topMode)+
            L" opening="+std::to_wstring(value.windowEpoch)+L" returnCode="+std::to_wstring(value.returnCode)+
            L" returnType="+std::to_wstring(value.returnType)+L" returnVariant="+std::to_wstring(value.returnVariant)+
            L" pauseOwner="+std::to_wstring(value.pauseOwner)+L" pauseRow="+std::to_wstring(value.pauseRow)+
            L" pauseCount="+std::to_wstring(value.pauseCount)+L" pauseReady="+std::to_wstring(value.pauseReady));
    tutorialObservations[value.owner]=value;
    if(value.windowOwner)tutorialObservations[value.windowOwner]=value;
    if(value.pauseOwner)tutorialObservations[value.pauseOwner]=value;
    if(value.objectiveOwner)tutorialObservations[value.objectiveOwner]=value;
    if(value.bannerOwner)tutorialObservations[value.bannerOwner]=value;
}
static void TutorialUpdate(void* object,void* context) {
    originalTutorialUpdate(object,context);
    try {
        const auto pointer=reinterpret_cast<std::uintptr_t>(object);
        if(Read<std::uintptr_t>(pointer)!=image+0x14B4018)return;
        TutorialObservation value;value.pointer=pointer;
        // 63DE30/63E4F0/63E350 all resolve the same wrapper at this+30.
        value.owner=Read<std::uintptr_t>(Read<std::uintptr_t>(pointer+0x48)+0x20);
        if(Read<std::uintptr_t>(value.owner)!=image+0x17393A0)return;
        value.state=Read<int>(pointer+8,-1);value.category=Read<int>(pointer+0x10,-1);
        value.lastSeen=GetTickCount64();
        // 63DAE0 writes the public pause rows into this separate layout.
        // Keep its identity even outside state8 to quarantine closing panes.
        const auto pause=Read<std::uintptr_t>(Read<std::uintptr_t>(pointer+0x1B8)+0x20);
        if(Read<std::uintptr_t>(pause)==image+0x17393A0)value.pauseOwner=pause;
        if(value.state==8&&value.pauseOwner) {
            value.pauseRow=Read<int>(pointer+0x7D4,-1);
            value.pauseCount=Read<int>(pointer+0x13AD8,-1);
            value.topMode=TutorialTopMode(pointer);
            const auto control=Read<std::uintptr_t>(image+0x4193720);
            value.pauseControl=control;
            value.pauseBattle=Read<std::uintptr_t>(image+0x415E148);
            value.pauseReady=value.topMode&&value.pauseRow>=0&&value.pauseRow<value.pauseCount&&value.pauseCount<=5&&
                CombatPauseReady(pointer,value.topMode,control,value.pauseBattle);
        }
        std::uintptr_t menu=0;
        if(value.state==0xE)menu=pointer+0x408;
        // 63A860 constructs and 63AF50 initializes exactly three child menus.
        // A fourth slot would alias the pause menu at this+7C8.
        else if(value.state==0x10&&value.category>=0&&value.category<3)menu=pointer+0x4F8+static_cast<size_t>(value.category)*0xF0;
        if(menu) {
            // Both writers address TextBox_menu_%04d by absolute row. The
            // child list's item ID can differ from that displayed row number.
            const int row=Read<int>(menu+0xC,-1),column=Read<int>(menu+8,-1);
            const auto items=VectorElement(menu+0x58,0x18,column,14);
            if(row>=0&&row<14&&items&&VectorElement(items,8,row,14))value.row=row;
        }
        if(value.state==6) {
            // 640760 -> 852850 updates the current lesson's image control.
            // 851CF0 clears this global before deletion. Read only the current
            // layout identity and public page metadata, never a topic/step ID.
            const auto control=Read<std::uintptr_t>(image+0x4193720);
            const auto window=control?Read<std::uintptr_t>(Read<std::uintptr_t>(control+0x18)+0x20):0;
            if(control&&Read<std::uintptr_t>(window)==image+0x17393A0&&
                Read<std::uintptr_t>(image+0x4193720)==control) {
                value.windowOwner=window;value.windowControl=control;
                value.topMode=TutorialTopMode(pointer);
                if(Read<int>(control+0x170,-1)==3&&Read<std::uint8_t>(control+0x17C,255)==0&&
                    Read<std::uint8_t>(control+0x26C,255)==0) {
                    value.windowState=Read<int>(control+0x174,-1);
                    value.page=Read<int>(control+0x190,-1);value.pageCount=Read<int>(control+0x194,-1);
                    value.windowReady=value.topMode&&value.windowState==2&&
                        Read<std::uint8_t>(control+0x17F,255)==0&&value.page>=0&&value.page<value.pageCount&&value.pageCount<=100;
                }
            }
            // State 6 queries D82230(0) directly for Cancel. Its public slot
            // supplies the keyboard/mouse Return binding independently of the
            // rendered controller caption. No default binding is assumed.
            const auto pad=Read<std::uintptr_t>(image+0x420C048);
            if(Read<std::uint32_t>(image+0x420C038)>0&&pad) {
                std::array<std::int32_t,2> binding{};
                if(SafeCopy(pad+0x124+0x7E0+(10*3)*8,binding.data(),sizeof(binding))) {
                    value.returnCode=binding[0];value.returnType=binding[1];
                    value.returnVariant=Read<int>(image+0x420B8F4,-1);
                }
            }
        }
        {
            const auto control=Read<std::uintptr_t>(image+0x4193720);
            const auto head=control?Read<std::uintptr_t>(control+0x270):0,hud=head?head+0xE0:0;
            const auto owner=hud?Read<std::uintptr_t>(Read<std::uintptr_t>(hud+0x18)+0x20):0;
            if(owner&&Read<std::uintptr_t>(owner)==image+0x17393A0&&
                control==Read<std::uintptr_t>(image+0x4193720)&&Read<std::uintptr_t>(control+0x270)==head) {
                value.objectiveControl=control;value.objectiveHead=head;value.objectiveOwner=owner;
                value.objectiveTop=TutorialTopMode(pointer);value.objectiveBattle=Read<std::uintptr_t>(image+0x415E148);
                value.objectiveShown=Read<std::uint8_t>(hud+0x190,0)==1;
                value.objectivesComplete=Read<std::uint8_t>(hud+0x193,255)==1;
                value.objectiveReady=CombatObjectiveReady(pointer,value.objectiveTop,control,head,owner,value.objectiveBattle);
                value.objectiveCompletionReady=CombatObjectiveReady(pointer,value.objectiveTop,control,head,owner,value.objectiveBattle,true);
                for(size_t i=0;i<value.objectiveRows.size();++i) {
                    const auto slot=hud+i*0x38;auto& row=value.objectiveRows[i];
                    row.text=Read<std::uintptr_t>(slot+0x108);row.clearedText=Read<std::uintptr_t>(slot+0x110);
                    row.state=Read<int>(slot+0xE8,-1);row.shown=Read<std::uint8_t>(slot+0x118,255);
                    row.pending=Read<std::uint8_t>(slot+0x119,255);
                }
            }
        }
        value.bannerTop=TutorialTopMode(pointer);
        if(value.bannerTop) {
            value.bannerControl=value.bannerTop+0x406C8;
            const auto owner=Read<std::uintptr_t>(Read<std::uintptr_t>(value.bannerControl+0x18)+0x20);
            if(Read<std::uintptr_t>(owner)==image+0x17393A0) {
                value.bannerOwner=owner;value.bannerLesson=Read<std::uintptr_t>(image+0x4193720);
                value.bannerBattle=Read<std::uintptr_t>(image+0x415E148);
                value.bannerState=Read<int>(value.bannerControl+0xC0,-1);value.bannerHold=Read<float>(value.bannerControl+0xCC,-1);
                value.bannerReady=CombatBannerReady(pointer,value.bannerTop,value.bannerControl,owner,value.bannerLesson,value.bannerBattle);
            }
        }
        RecordTutorial(value);
    }catch(...){ObserverError();}
}
static void TutorialSystemUpdate(void* object,void* context) {
    originalTutorialSystemUpdate(object,context);
    try {
        const auto pointer=reinterpret_cast<std::uintptr_t>(object);
        if(Read<std::uintptr_t>(pointer)!=image+0x146BFB8)return;
        TutorialObservation value;value.pointer=pointer;value.kind=1;value.scroll=-1;
        // 088A30/088EA0 use the body wrapper at this+100, resolved by A9EDE0.
        value.owner=Read<std::uintptr_t>(Read<std::uintptr_t>(pointer+0x118)+0x20);
        if(Read<std::uintptr_t>(value.owner)!=image+0x17393A0)return;
        value.state=Read<int>(pointer+8,-1);value.lastSeen=GetTickCount64();
        if(value.state==3) {
            // System recycles fourteen visible slots. Its item vector can be
            // longer; validate the absolute row without reading a hidden ID.
            const int absolute=Read<int>(pointer+0x1C,-1),visible=Read<int>(pointer+0x2C,-1),scroll=Read<int>(pointer+0x3C,-1);
            if(scroll>=0&&scroll<100)value.scroll=scroll;
            const auto items=VectorElement(pointer+0x68,0x18,Read<int>(pointer+0x18,-1),1);
            if(scroll>=0&&scroll<100&&visible>=0&&visible<14&&absolute==scroll+visible&&
                items&&VectorElement(items,8,absolute,100))value.row=visible;
        }
        // 088FA0 updates this embedded CTutorialImageControl before returning.
        // Its main layout is independent of the list. Read no topic table or ID.
        // This embedded instance is a layout wrapper, with no vtable at +0.
        const auto control=pointer+0x1B8;
        {
            const auto window=Read<std::uintptr_t>(Read<std::uintptr_t>(control+0x18)+0x20);
            if(Read<std::uintptr_t>(window)==image+0x17393A0) {
                value.windowOwner=window;value.windowControl=control;
                if(Read<int>(control+0x170,-1)==3&&Read<std::uint8_t>(control+0x17C,0)==1) {
                    value.windowState=Read<int>(control+0x174,-1);
                    value.page=Read<int>(control+0x190,-1);value.pageCount=Read<int>(control+0x194,-1);
                }
            }
        }
        // D82230(0) returns this array entry; System init0887F0 stores it in
        // CMenu's +78. D78800 reads only menu Cancel record10, sub-slot0.
        const auto pad=Read<std::uintptr_t>(image+0x420C048);
        if(Read<std::uint32_t>(image+0x420C038)>0&&pad&&Read<std::uintptr_t>(pointer+0x88)==pad) {
            std::array<std::int32_t,2> binding{};
            if(SafeCopy(pad+0x124+0x7E0+(10*3)*8,binding.data(),sizeof(binding))) {
                value.returnCode=binding[0];value.returnType=binding[1];
                value.returnVariant=Read<int>(image+0x420B8F4,-1);
            }
        }
        RecordTutorial(value);
    }catch(...){ObserverError();}
}
static void MoveListUpdate(void* object,void* context) {
    originalMoveListUpdate(object,context);
    try {
        const auto pointer=reinterpret_cast<std::uintptr_t>(object);
        if(Read<std::uintptr_t>(pointer)!=image+0x1468338)return;
        TutorialObservation value;value.pointer=pointer;value.kind=2;value.scroll=-1;value.itemEnabled.fill(-1);
        // 049B40/04A930 use the character-grid wrapper at mode+A8.
        value.owner=Read<std::uintptr_t>(Read<std::uintptr_t>(pointer+0xC0)+0x20);
        if(Read<std::uintptr_t>(value.owner)!=image+0x17393A0)return;
        value.state=Read<int>(pointer+8,-1);value.lastSeen=GetTickCount64();
        if(value.state==3||value.state==5) {
            const int absolute=Read<int>(pointer+0x1C,-1),visible=Read<int>(pointer+0x2C,-1),scroll=Read<int>(pointer+0x3C,-1);
            if(scroll>=0&&scroll<100)value.scroll=scroll;
            const auto items=VectorElement(pointer+0x68,0x18,Read<int>(pointer+0x18,-1),1);
            if(scroll>=0&&scroll<100&&visible>=0&&visible<17&&absolute==scroll+visible&&
                items&&VectorElement(items,8,absolute,100))value.row=visible;
            // A35120 returns only item+5. The writer colours disabled rows
            // FF505050. Do not read the private character ID or save record.
            if(items&&value.scroll>=0)for(int i=0;i<17;++i) {
                const auto item=VectorElement(items,8,value.scroll+i,100);
                std::uint8_t enabled=0;
                if(item&&SafeCopy(item+5,&enabled,1))value.itemEnabled[i]=enabled?1:0;
            }
        }
        // Unlike System's embedded wrapper, this object has a constructor-
        // verified CLayoutCommandList vtable (0F6DB0). This is diagnostic only.
        if(Read<std::uintptr_t>(pointer+0x160)==image+0x147B350&&Read<std::uint8_t>(pointer+0x168)==1)
            value.windowState=Read<int>(pointer+0x2F0,-1);
        // State5 Cancel uses D78800(pad,10), the same public slot0 as System.
        const auto pad=Read<std::uintptr_t>(image+0x420C048);
        if(Read<std::uint32_t>(image+0x420C038)>0&&pad&&Read<std::uintptr_t>(pointer+0x88)==pad) {
            std::array<std::int32_t,2> binding{};
            if(SafeCopy(pad+0x124+0x7E0+(10*3)*8,binding.data(),sizeof(binding))) {
                value.returnCode=binding[0];value.returnType=binding[1];
                value.returnVariant=Read<int>(image+0x420B8F4,-1);
            }
        }
        RecordTutorial(value);
    }catch(...){ObserverError();}
}
static void StageInfoUpdate(void* object,const void* record) {
    originalStageInfoUpdate(object,record);
    try {
        // A5A080 feeds these two bytes to the displayed bar animations.
        // A9EDE0 resolves its layout wrapper to the native CLayout owner.
        const auto ui=reinterpret_cast<std::uintptr_t>(object),source=reinterpret_cast<std::uintptr_t>(record);
        const auto wrapper=Read<std::uintptr_t>(ui+8);
        const auto layout=Read<std::uintptr_t>(Read<std::uintptr_t>(wrapper+0x18)+0x20);
        if(!layout||Read<std::uintptr_t>(layout)!=image+0x17393A0)return;
        StageObservation value;value.texture=ReadName(Read<std::uintptr_t>(source+0x50));
        if(value.texture.empty()||!SafeCopy(source+0x94,&value.size,1)||!SafeCopy(source+0x95,&value.verticality,1))return;
        {std::lock_guard<std::mutex> lock(stageMutex);
            if(stageObservations.size()>32)stageObservations.clear();
            stageObservations[layout]=value;
        }
        QueueLog(L"STAGE_DISPLAY owner="+std::to_wstring(layout)+L" texture="+Utf8ToWide(value.texture)+
            L" size="+std::to_wstring(value.size)+L" verticality="+std::to_wstring(value.verticality));
    }catch(...){ObserverError();}
}
static int CurrentHudFormat() {
    return Read<int>(Read<std::uintptr_t>(image+0x415E148)+0x9D8,-1);
}
static std::uintptr_t HudAnimation(std::uintptr_t wrapper,unsigned key) {
    const auto header=Read<std::uintptr_t>(wrapper+0x78);
    if(!header||Read<std::uint8_t>(header+0x19,0)!=1)return 0;
    auto node=Read<std::uintptr_t>(header+8);
    std::array<std::uintptr_t,64> seen{};
    for(size_t count=0;node&&count<seen.size();++count) {
        if(Read<std::uint8_t>(node+0x19,1)!=0||std::find(seen.begin(),seen.begin()+count,node)!=seen.begin()+count)return 0;
        seen[count]=node;const auto index=Read<unsigned>(node+0x20,UINT32_MAX);
        if(index==key)return Read<std::uintptr_t>(node+0x28);
        if(index==UINT32_MAX)return 0;
        node=Read<std::uintptr_t>(node+(index<key?0x10:0));
    }
    return 0;
}
static CoreGaugeFrame ReadCoreFrame(std::uintptr_t control) {
    return {Read<float>(control+0x2C,-1),Read<float>(control+0x34,-1),Read<float>(control+0x38,-1),Read<std::uint32_t>(control+0x28)};
}
static std::string BoundImageName(std::uintptr_t owner,std::uintptr_t handle);
static CoreGaugeResources ReadCoreResources(std::uintptr_t pane,std::uintptr_t owner,int team) {
    CoreGaugeResources value;value.team=team;
    // F75B70 iterates this pane's tracks, and type24/category4/bit400 writes
    // the stage0 mask translation through FE8040/F75890. Empty tracks do not
    // apply a property even though FE5700 still clears the pending seek bits.
    if(Read<std::uintptr_t>(pane+0x50)!=image+0x1738478||Read<unsigned>(pane+0x68)!=8||
        Read<unsigned>(image+0x17395E0+0x24*4,UINT32_MAX)!=4)return {};
    auto& fill=value.fill;fill.trackCount=8;fill.entries=Read<std::uintptr_t>(pane+0x78);
    if(!fill.entries)return {};
    for(unsigned i=0;i<fill.trackCount;++i) {
        const auto entry=fill.entries+i*16;
        if(Read<std::int16_t>(entry+12,-1)!=0x24)continue;
        if(fill.entry)return {};fill.entry=entry;fill.type=0x24;
        fill.target=Read<unsigned>(entry+8,UINT32_MAX);fill.curve=Read<std::uintptr_t>(entry);
    }
    if(!fill.curve||Read<std::uintptr_t>(fill.curve)!=image+0x173F0B0||
        Read<std::uintptr_t>(fill.curve+0x10)!=image+0x173C5D8)return {};
    fill.keyCount=Read<unsigned>(fill.curve+0x28);fill.keyArray=Read<std::uintptr_t>(fill.curve+0x38);
    fill.curveEnd=Read<float>(fill.curve+0x48,-1);
    if((fill.keyCount!=9&&fill.keyCount!=10)||!fill.keyArray||
        Read<float>(fill.curve+0x50,0)!=-std::numeric_limits<float>::infinity()||
        Read<float>(fill.curve+0x54,0)!=std::numeric_limits<float>::infinity())return {};
    for(unsigned i=0;i<fill.keyCount;++i) {
        const auto entry=fill.keyArray+i*0x24;auto& key=fill.keys[i];
        if(!SafeCopy(entry,&key.frame,4)||!SafeCopy(entry+0x14,&key.incoming,4)||
            !SafeCopy(entry+0x18,&key.outgoing,4)||!SafeCopy(entry+0x1C,&key.interpolation,1))return {};
    }
    value.stageCount=Read<std::uint8_t>(pane+0x161);if(value.stageCount!=2)return {};
    for(unsigned i=0;i<2;++i) {
        auto& stage=value.stages[i];stage.node=Read<std::uintptr_t>(pane+0x148+i*8);
        stage.property=Read<std::uintptr_t>(stage.node);stage.handle=Read<std::uintptr_t>(stage.property+0x68);
        if(!stage.node||Read<std::uintptr_t>(stage.property)!=image+0x17386E8)return {};
        stage.texture=BoundImageName(owner,stage.handle);
        if(!SafeCopy(stage.property+8,&stage.shaderMode,4)||!SafeCopy(stage.property+12,&stage.shaderAux,4)||
            !SafeCopy(stage.node+8,stage.uv.data(),sizeof(stage.uv))||!SafeCopy(stage.node+0x34,&stage.y,4)||
            !SafeCopy(stage.node+0x48,&stage.rotation,4)||!SafeCopy(stage.node+0x50,&stage.scaleX,4)||
            !SafeCopy(stage.node+0x54,&stage.scaleY,4))return {};
    }
    return KnownCoreGaugeResources(value)?value:CoreGaugeResources{};
}
static CoreGaugeBinding CurrentCoreBinding(std::uintptr_t wrapper,std::uintptr_t owner,int team) {
    CoreGaugeBinding result;
    if(!wrapper||!owner||team<0||team>1)return result;
    result.header=Read<std::uintptr_t>(wrapper+0x78);
    result.control=HudAnimation(wrapper,team?0x31:0x2D);
    if(!result.control||Read<std::uintptr_t>(result.control)!=image+0x17416F0||
        Read<std::uintptr_t>(result.control+0x10)!=owner+0x270||
        Read<float>(result.control+0x34,-1)!=1500||Read<float>(result.control+0x38,-1)!=1960)return {};
    // FE5700 uses these two native vector counts before applying each bound
    // pane's property animations. Only the demonstrated Core group is known.
    if(Read<std::uintptr_t>(result.control+0x48)!=image+0x1738918||Read<unsigned>(result.control+0x60)!=1||
        Read<unsigned>(result.control+0x68)!=1)return {};
    result.groups=Read<std::uintptr_t>(result.control+0x70);result.group=Read<std::uintptr_t>(result.groups);
    if(!result.groups||Read<std::uintptr_t>(result.group)!=image+0x17395C0||
        ReadName(Read<std::uintptr_t>(result.group+0x38))!=(team?"core_gauge_red":"core_gauge_blue")||
        Read<std::uintptr_t>(result.group+0x48)!=image+0x1738288||Read<unsigned>(result.group+0x60)!=2||
        Read<unsigned>(result.group+0x68)!=2)return {};
    result.panes=Read<std::uintptr_t>(result.group+0x70);if(!result.panes)return {};
    for(unsigned i=0;i<2;++i) {
        const auto pane=Read<std::uintptr_t>(result.panes+i*8);
        if(!pane||Read<std::uintptr_t>(pane+0xC8)!=owner)return {};
        if(ReadName(Read<std::uintptr_t>(pane+0xB0))==(team?"life_gauge_red":"life_gauge_blue")) {
            if(result.pane||Read<std::uintptr_t>(pane)!=image+0x1741B88)return {};
            result.pane=pane;
        }
    }
    if(!result.pane)return {};
    result.resources=ReadCoreResources(result.pane,owner,team);
    return KnownCoreGaugeResources(result.resources)?result:CoreGaugeBinding{};
}
static bool SameCoreBinding(const CoreGaugeBinding& a,const CoreGaugeBinding& b) {
    return a.pane&&a.header==b.header&&a.control==b.control&&a.groups==b.groups&&a.group==b.group&&a.panes==b.panes&&a.pane==b.pane&&
        SameCoreGaugeResources(a.resources,b.resources);
}
struct CoreGaugeCapture {
    std::uintptr_t wrapper=0,owner=0;
    std::array<CoreGaugeBinding,2> bindings{};
    std::array<CoreGaugeFrame,2> frames{};
    std::array<int,2> percent{{-1,-1}};
};
static thread_local CoreGaugeCapture* coreGaugeCapture=nullptr;
struct CoreGaugeScope {
    CoreGaugeCapture* previous;
    explicit CoreGaugeScope(CoreGaugeCapture* current):previous(coreGaugeCapture){coreGaugeCapture=current;}
    ~CoreGaugeScope(){coreGaugeCapture=previous;}
};
static bool CoreHudLinked(std::uintptr_t wrapper,std::uintptr_t owner) {
    return wrapper&&owner&&CurrentHudFormat()==1&&Read<int>(wrapper+0x174,-1)==3&&
        Read<std::uintptr_t>(Read<std::uintptr_t>(wrapper+0x18)+0x20)==owner&&Read<std::uintptr_t>(owner)==image+0x17393A0;
}
static void CoreGaugeApply(void* object) {
    const auto control=reinterpret_cast<std::uintptr_t>(object);
    auto* capture=coreGaugeCapture;int team=-1;CoreGaugeFrame before;
    try {
        if(capture&&CoreHudLinked(capture->wrapper,capture->owner))for(int i=0;i<2;++i)if(capture->bindings[i].control==control) {
            // A later invalid application in the same update revokes its
            // earlier value; it cannot leave a previously accepted receipt.
            capture->percent[i]=-1;
            if(SameCoreBinding(capture->bindings[i],CurrentCoreBinding(capture->wrapper,capture->owner,i))) {
                team=i;before=ReadCoreFrame(control);
            }
            break;
        }
    }catch(...){ObserverError();}
    originalCoreGaugeApply(object);
    try {
        const auto current=team>=0?CurrentCoreBinding(capture->wrapper,capture->owner,team):CoreGaugeBinding{};
        if(team>=0&&capture==coreGaugeCapture&&CoreHudLinked(capture->wrapper,capture->owner)&&
            SameCoreBinding(capture->bindings[team],current)) {
            auto after=ReadCoreFrame(control);after.maskOffset=Read<float>(current.resources.stages[0].node+0x30,-1);
            capture->percent[team]=AppliedCoreHealthPercent(before,after,capture->bindings[team].resources,
                current.resources);capture->frames[team]=after;
        }
    }catch(...){ObserverError();}
}
static bool BattleCardLinked(std::uintptr_t pointer,std::uintptr_t owner) {
    return Read<std::uintptr_t>(pointer)==image+0x14E3E60&&Read<std::uintptr_t>(owner)==image+0x17393A0&&
        Read<std::uintptr_t>(Read<std::uintptr_t>(pointer+0x20)+0x20)==owner&&
        Read<std::uint8_t>(pointer+0xC0)==1&&Read<std::uint8_t>(pointer+0xCC)==1&&Read<std::uint8_t>(pointer+0xCD,1)==0;
}
static void BattleCardUpdate(void* object) {
    // CPartyInfo calls its base writers, then the selected-target animation.
    // Capture after both, without reading or calling actor/target functions.
    originalBattleCardUpdate(object);
    try {
        const auto pointer=reinterpret_cast<std::uintptr_t>(object);
        const auto owner=Read<std::uintptr_t>(Read<std::uintptr_t>(pointer+0x20)+0x20);
        if(!BattleCardLinked(pointer,owner))return;
        BattleCardObservation value;value.pointer=pointer;value.lastSeen=GetTickCount64();
        value.root=Read<std::uintptr_t>(pointer+0x100);value.player=Read<int>(pointer+0xC8,-1);
        if(Read<std::uintptr_t>(value.root+0xC8)!=owner)return;
        value.target=Read<std::uint8_t>(pointer+0xA11,1)==0?Read<int>(pointer+0x9D0,-1):-1;
        value.broken=Read<int>(pointer+0x180,-1);value.summoning=Read<int>(pointer+0x490,-1);
        value.hpState=Read<int>(pointer+0x110,-1);value.hpPercent=Read<std::uint8_t>(pointer+0x120,255);
        value.lowHp=Read<int>(pointer+0x500,-1);
        std::lock_guard<std::mutex> lock(hudMutex);
        if(battleCardObservations.size()>32)battleCardObservations.clear();
        const auto old=battleCardObservations.find(owner);
        if(old==battleCardObservations.end()||old->second.player!=value.player||old->second.target!=value.target||
            old->second.broken!=value.broken||old->second.summoning!=value.summoning||old->second.hpState!=value.hpState||old->second.lowHp!=value.lowHp)
            QueueLog(L"BATTLE_CARD owner="+std::to_wstring(owner)+L" panel="+std::to_wstring(pointer)+L" root="+std::to_wstring(value.root)+
                L" player="+std::to_wstring(value.player)+L" target="+std::to_wstring(value.target)+L" broken="+std::to_wstring(value.broken)+
                L" summoning="+std::to_wstring(value.summoning)+L" hpState="+std::to_wstring(value.hpState)+L" hpPercent="+std::to_wstring(value.hpPercent));
        battleCardObservations[owner]=value;
    }catch(...){ObserverError();}
}
static bool RadarLinked(const RadarObservation& value) {
    std::uint32_t targetFlags=0;
    return value.pointer&&value.owner&&value.own&&value.target&&
        value.width>0&&value.width<=32768&&value.height>0&&value.height<=32768&&
        Read<int>(image+0x2822138,-1)==value.width&&Read<int>(image+0x282213C,-1)==value.height&&
        SafeCopy(value.target+0xF4,&targetFlags,sizeof(targetFlags))&&bool(targetFlags&0x40)==value.targetHidden&&
        Read<std::uintptr_t>(value.owner)==image+0x17393A0&&
        Read<std::uintptr_t>(Read<std::uintptr_t>(value.pointer+0x20)+0x20)==value.owner&&
        Read<int>(value.pointer+0x230,-1)==2&&Read<std::uintptr_t>(value.pointer+0x238)==value.own&&
        Read<std::uintptr_t>(value.pointer+0x258)==value.target&&
        Read<std::uintptr_t>(value.own+0xC8)==value.owner&&Read<std::uintptr_t>(value.target+0xC8)==value.owner;
}
static std::optional<WallRunState> CaptureLocalWallRun(std::uintptr_t radar) {
    // Ghidra pass135: 5907D0/590820 select the local player record; 7B48C0
    // evaluates the native pre-input wall-run cache every other actor frame.
    // Read only this local character. Never call game functions or inspect
    // opposing actors, world positions, contact points, or hidden obstacles.
    const auto manager=Read<std::uintptr_t>(image+0x415E1F0);
    const auto modes=Read<std::uintptr_t>(image+0x417BD80);
    const auto battle=Read<std::uintptr_t>(image+0x415E148);
    if(!manager||!modes||!battle||Read<std::uint8_t>(modes+0x30,255)!=0||Read<std::uint8_t>(battle+0x9E0,255)!=0)return {};
    const auto begin=Read<std::uintptr_t>(modes),end=Read<std::uintptr_t>(modes+8);
    if(!begin||end<=begin||(end-begin)%8||end-begin>16*8)return {};
    const auto top=Read<std::uintptr_t>(end-8);
    // Common InGame HUD/radar ownership, not a Tutorial-only mode type.
    // PID63288 Tutorial and PID46788 Sparring both bind top+23080 to this
    // radar. Sparring Pause pushes a separate mode and sets battle+9E0.
    // A retained layout cannot join a new battle's local actor.
    if(!top||radar!=top+0x23080||!IsExecutableCode(Read<std::uintptr_t>(Read<std::uintptr_t>(top))))return {};
    const auto index=Read<int>(manager+0x2C,-1);
    if(index<0||index>=6)return {};
    std::array<std::uintptr_t,8> visited{};std::uintptr_t player=0;
    auto node=Read<std::uintptr_t>(manager+0x10);
    for(size_t i=0;node&&i<visited.size();++i){
        if(std::find(visited.begin(),visited.begin()+i,node)!=visited.begin()+i)return {};
        visited[i]=node;
        if(Read<int>(node+8,-1)==index){player=node;break;}
        node=Read<std::uintptr_t>(node+0x3078);
    }
    const auto actor=Read<std::uintptr_t>(player+0x3058);
    if(!player||!actor||Read<std::uintptr_t>(actor)!=image+0x14CF7C8||Read<std::uintptr_t>(actor+0x5E8)!=player||
        Read<std::int16_t>(actor+0xE2C,-1)!=index)return {};
    WallRunState s;s.battle=battle;s.player=player;s.actor=actor;s.localIndex=index;
    s.actorFrame=Read<int>(actor+0x5C4,-1);s.option=Read<int>(actor+0x9C0,-2);
    // These native timers/resources can undershoot zero. A failed read is
    // distinct from a legitimate negative value; never use -1 as a sentinel.
    if(!SafeCopy(actor+0x9C4,&s.cooldown,sizeof(s.cooldown))||!SafeCopy(actor+0x1048,&s.restriction,sizeof(s.restriction))||
        !SafeCopy(actor+0x5B4,&s.blocked,sizeof(s.blocked))||!SafeCopy(actor+0x5D8,&s.flags,sizeof(s.flags)))return {};
    const auto action=Read<std::uintptr_t>(actor+0x608),budget=Read<std::uintptr_t>(actor+0x710);
    if(!action||!budget)return {};
    s.action=Read<int>(action+8,-1);if(!SafeCopy(budget+0x34,&s.budget,sizeof(s.budget)))return {};
    s.observedAt=GetTickCount64();
    // Reject torn reads and a mode, pause, or local-character replacement.
    if(Read<int>(actor+0x5C4,-1)!=s.actorFrame||Read<std::uintptr_t>(actor+0x608)!=action||
        Read<std::uintptr_t>(actor+0x710)!=budget||Read<std::uintptr_t>(player+0x3058)!=actor||
        Read<std::uintptr_t>(actor+0x5E8)!=player||Read<int>(manager+0x2C,-1)!=index||
        Read<std::uintptr_t>(image+0x415E1F0)!=manager||Read<std::uintptr_t>(image+0x417BD80)!=modes||
        Read<std::uintptr_t>(image+0x415E148)!=battle||Read<std::uintptr_t>(modes+8)!=end||
        Read<std::uintptr_t>(end-8)!=top||Read<std::uint8_t>(modes+0x30,255)!=0||Read<std::uint8_t>(battle+0x9E0,255)!=0)return {};
    return s;
}
static void RadarUpdate(void* object) {
    // 9AC3D0 finishes marker visibility and transforms. Its bound UI fields
    // identify the highlighted marker without consulting actor coordinates.
    originalRadarUpdate(object);
    try {
        RadarObservation value;value.pointer=reinterpret_cast<std::uintptr_t>(object);value.lastSeen=GetTickCount64();
        value.owner=Read<std::uintptr_t>(Read<std::uintptr_t>(value.pointer+0x20)+0x20);
        value.own=Read<std::uintptr_t>(value.pointer+0x238);value.target=Read<std::uintptr_t>(value.pointer+0x258);
        value.width=Read<int>(image+0x2822138,-1);value.height=Read<int>(image+0x282213C,-1);
        std::uint32_t targetFlags=0;if(!value.target||!SafeCopy(value.target+0xF4,&targetFlags,sizeof(targetFlags)))return;
        value.targetHidden=bool(targetFlags&0x40);
        if(!RadarLinked(value))return;
        value.wallRun=CaptureLocalWallRun(value.pointer);
        if(value.wallRun){value.wallRun->radar=value.pointer;value.wallRun->layout=value.owner;}
        std::lock_guard<std::mutex> lock(hudMutex);
        if(radarObservations.size()>16)radarObservations.clear();
        const auto old=radarObservations.find(value.owner);
        if(old==radarObservations.end()||old->second.pointer!=value.pointer||old->second.own!=value.own||old->second.target!=value.target)
            QueueLog(L"RADAR_BOUND owner="+std::to_wstring(value.owner)+L" panel="+std::to_wstring(value.pointer)+L" own="+std::to_wstring(value.own)+L" target="+std::to_wstring(value.target));
        radarObservations[value.owner]=value;
    }catch(...){ObserverError();}
}
static bool RadarPosition(std::uintptr_t pane,std::uintptr_t root,const RadarObservation& radar,float& x,float& y,float& radiusX,float& radiusY) {
    std::array<float,16> parent{},world{};
    const auto rootMatrix=Read<std::uintptr_t>(root+0xD0),matrix=Read<std::uintptr_t>(pane+0xD0);
    if(!rootMatrix||!matrix||!SafeCopy(rootMatrix,parent.data(),sizeof(parent))||!SafeCopy(matrix,world.data(),sizeof(world)))return false;
    for(float v:parent)if(!std::isfinite(v))return false;
    for(float v:world)if(!std::isfinite(v))return false;
    // F765A0 composes the matrix actually consumed by picture drawing.
    // Keep the verified flat, upright radar projection; its normal root
    // scale is 0.85, not 1. Icon-facing rotation does not move its centre.
    if(parent[0]<=0||parent[0]>4||parent[5]<=0||parent[5]>4||parent[10]!=1||parent[15]!=1)return false;
    for(int i:{1,2,3,4,6,7,8,9,11})if(parent[i]!=0)return false;
    if(world[3]!=0||world[7]!=0||world[11]!=0||world[15]!=1)return false;
    // 9AAA90 clamps horizontal placement at160 local units, then applies
    // DA1720/DA1700's current display factors. Describe the drawn radius.
    radiusX=parent[0]*160.0f*radar.width/1920.0f;radiusY=parent[5]*160.0f*radar.height/1080.0f;
    x=world[12];y=world[13];return std::fabs(x)<=8192&&std::fabs(y)<=8192&&
        std::isfinite(radiusX)&&std::isfinite(radiusY)&&radiusX>0&&radiusX<=8192&&radiusY>0&&radiusY<=8192;
}
static void TopHudUpdate(void* object) {
    CoreGaugeCapture capture;const auto wrapper=reinterpret_cast<std::uintptr_t>(object);
    try {
        const auto owner=Read<std::uintptr_t>(Read<std::uintptr_t>(wrapper+0x18)+0x20);
        if(CoreHudLinked(wrapper,owner)) {
            capture.wrapper=wrapper;capture.owner=owner;
            for(int i=0;i<2;++i)capture.bindings[i]=CurrentCoreBinding(wrapper,owner,i);
        }
    }catch(...){ObserverError();}
    // 9A1670 seeks Core frames, then FE5700 applies them before FA5210
    // advances their counters. Collect only applications in this update.
    {CoreGaugeScope scope(&capture);originalTopHudUpdate(object);}
    try {
        const auto pointer=reinterpret_cast<std::uintptr_t>(object);
        const auto owner=Read<std::uintptr_t>(Read<std::uintptr_t>(pointer+0x18)+0x20);
        if(Read<int>(pointer+0x174,-1)!=3||Read<std::uintptr_t>(owner)!=image+0x17393A0)return;
        TopHudObservation value;value.pointer=pointer;value.lastSeen=GetTickCount64();
        // This is the exact public battle-format selector used by 9A2170 to
        // choose the displayed resource. Core gauges leave stock IDs cached.
        value.format=CurrentHudFormat();
        if(value.format==1&&capture.wrapper==pointer&&capture.owner==owner&&CoreHudLinked(pointer,owner))for(int i=0;i<2;++i) {
            if(SameCoreBinding(capture.bindings[i],CurrentCoreBinding(pointer,owner,i))) {
                value.corePercent[i]=capture.percent[i];value.coreBindings[i]=capture.bindings[i];value.coreFrames[i]=capture.frames[i];
            }
        }
        // 9A2170's two cached animation IDs are indexed by team number. Their
        // ID ranges identify the actual blue/red bar, regardless of player team.
        for(const auto offset:{0x19C,0x1A0}) {
            const auto animation=Read<int>(pointer+offset,-1);
            if(value.format==0&&animation>=2&&animation<=5)value.stocks[0]=5-animation;
            if(value.format==0&&animation>=7&&animation<=10)value.stocks[1]=10-animation;
        }
        // 9A3BE0 caches exactly the percentage sought on the visible blue/red
        // animations. Off/reset states must not be presented as a full gauge.
        value.summonPercent={Read<int>(pointer+0x1A4,-1),Read<int>(pointer+0x1A8,-1)};
        value.summonState={Read<int>(pointer+0x184,-1),Read<int>(pointer+0x188,-1)};
        std::lock_guard<std::mutex> lock(hudMutex);
        if(topHudObservations.size()>16)topHudObservations.clear();
        const auto old=topHudObservations.find(owner);
        if(old==topHudObservations.end()||old->second.stocks!=value.stocks||old->second.summonState!=value.summonState||old->second.corePercent!=value.corePercent||old->second.format!=value.format)
            QueueLog(L"HUD_DISPLAY owner="+std::to_wstring(owner)+L" blueStock="+std::to_wstring(value.stocks[0])+L" redStock="+std::to_wstring(value.stocks[1])+
                L" blueSummonState="+std::to_wstring(value.summonState[0])+L" redSummonState="+std::to_wstring(value.summonState[1])+
                L" format="+std::to_wstring(value.format)+L" blueCore="+std::to_wstring(value.corePercent[0])+L" redCore="+std::to_wstring(value.corePercent[1])+
                L" blueAppliedFrame="+std::to_wstring(value.coreFrames[0].frame)+L" redAppliedFrame="+std::to_wstring(value.coreFrames[1].frame));
        topHudObservations[owner]=value;
    }catch(...){ObserverError();}
}
static std::string PictureTexture(std::uintptr_t pane,std::uintptr_t owner,bool authoritative=false);
static std::uintptr_t PictureHandle(std::uintptr_t pane) {
    if(Read<std::uint8_t>(pane+0x161)!=1)return 0;
    return Read<std::uintptr_t>(Read<std::uintptr_t>(Read<std::uintptr_t>(pane+0x148))+0x68);
}
struct OwnSkillScope {
    SkillIconContext previous;
    OwnSkillScope(void* object,bool initializing=false)noexcept {
        previous.panel=skillIconContext.panel;previous.owner=skillIconContext.owner;previous.id=skillIconContext.id;
        previous.icon.swap(skillIconContext.icon);skillIconContext.panel=0;skillIconContext.owner=0;skillIconContext.id=-1;
        try {
            const auto panel=reinterpret_cast<std::uintptr_t>(object);
            const auto owner=Read<std::uintptr_t>(Read<std::uintptr_t>(panel+0x20)+0x20);
            if(Read<std::uintptr_t>(panel)!=image+0x14E4480||Read<std::uintptr_t>(owner)!=image+0x17393A0)return;
            if(initializing){std::lock_guard<std::mutex> lock(hudMutex);displayedSkillIcons.Reset(panel,owner);ownSkillsObservations.erase(owner);}
            skillIconContext.panel=panel;skillIconContext.owner=owner;
        }catch(...){ObserverError();}
    }
    ~OwnSkillScope()noexcept {
        previous.icon.swap(skillIconContext.icon);skillIconContext.panel=previous.panel;
        skillIconContext.owner=previous.owner;skillIconContext.id=previous.id;
    }
};
static std::uintptr_t OwnSkillsInit(void* object) {
    // 9B25D0 resolves and sets all three icons before filling the slot fields.
    // Its scope also clears receipts if a panel/layout address is reused.
    OwnSkillScope scope(object,true);return originalOwnSkillsInit(object);
}
static const char* SkillIcon(int id) {
    auto result=originalSkillIcon(id);
    if(skillIconContext.panel)try {
        skillIconContext.id=-1;skillIconContext.icon.clear();
        auto icon=ReadName(reinterpret_cast<std::uintptr_t>(result));
        if(id>0&&!icon.empty()){skillIconContext.icon=std::move(icon);skillIconContext.id=id;}
    }catch(...){skillIconContext.id=-1;skillIconContext.icon.clear();ObserverError();}
    return result;
}
static void PaneTexture(void* object,std::uintptr_t handle,std::uint8_t stage) {
    originalPaneTexture(object,handle,stage);
    if(!skillIconContext.panel)return;
    try {
        const auto id=skillIconContext.id;skillIconContext.id=-1;
        std::string icon;icon.swap(skillIconContext.icon);
        if(stage)return;
        const auto pane=reinterpret_cast<std::uintptr_t>(object);
        if(Read<std::uintptr_t>(pane+0xC8)!=skillIconContext.owner)return;
        const auto name=ReadName(Read<std::uintptr_t>(pane+0xB0));
        if(name!="icon_skill_ex_00"&&name!="icon_skill_ex_00_000"&&name!="icon_skill_ex_00_0002")return;
        {std::lock_guard<std::mutex> lock(hudMutex);displayedSkillIcons.Forget(pane);}
        if(id<=0||icon.empty()||PictureHandle(pane)!=handle)return;
        // A setter is rare and authoritative. Do not let the draw cache's
        // missing-handle throttle permanently discard a ready icon's name.
        if(PictureTexture(pane,skillIconContext.owner,true)!=icon)return;
        std::lock_guard<std::mutex> lock(hudMutex);
        displayedSkillIcons.Set(skillIconContext.panel,skillIconContext.owner,pane,handle,id,std::move(icon));
    }catch(...){skillIconContext.id=-1;skillIconContext.icon.clear();ObserverError();}
}
static void OwnSkillsUpdate(void* object) {
    OwnSkillScope scope(object);
    originalOwnSkillsUpdate(object);
    try {
        const auto pointer=reinterpret_cast<std::uintptr_t>(object);
        const auto owner=Read<std::uintptr_t>(Read<std::uintptr_t>(pointer+0x20)+0x20);
        // These are the conditions under which 9B4200 updates the visible slots.
        if(Read<std::uintptr_t>(pointer)!=image+0x14E4480||Read<std::uintptr_t>(owner)!=image+0x17393A0||
            Read<std::uint8_t>(pointer+0xA50,1)||Read<int>(pointer+0x9D0,-1)!=1||Read<std::uint8_t>(pointer+0xA78,1))return;
        OwnSkillsObservation value;value.pointer=pointer;value.lastSeen=GetTickCount64();
        std::array<std::uintptr_t,3> handles{};
        for(int i=0;i<3;++i) {
            const auto slot=pointer+0xA80+i*0x30;
            value.icons[i]=Read<std::uintptr_t>(slot+0x18);
            handles[i]=PictureHandle(value.icons[i]);value.iconNames[i]=PictureTexture(value.icons[i],owner);
            // +10/+28 can remain the base/current ID while states 4-6 show a
            // linked icon. Use the ID that actually reached AA29B0 instead.
            value.states[i]=Read<int>(slot+8,-1);value.percent[i]=Read<int>(slot+0x24,-1);
        }
        std::lock_guard<std::mutex> lock(hudMutex);
        for(int i=0;i<3;++i)value.ids[i]=displayedSkillIcons.Get(pointer,owner,value.icons[i],handles[i],value.iconNames[i]);
        if(ownSkillsObservations.size()>16)ownSkillsObservations.clear();
        const auto old=ownSkillsObservations.find(owner);
        if(old==ownSkillsObservations.end()||old->second.ids!=value.ids||old->second.states!=value.states) {
            std::wostringstream line;line<<L"SKILL_DISPLAY owner="<<owner;
            for(int i=0;i<3;++i)line<<L" slot"<<i<<L"="<<value.ids[i]<<L","<<value.states[i]<<L","<<value.percent[i];
            QueueLog(line.str());
        }
        ownSkillsObservations[owner]=value;
    }catch(...){ObserverError();}
}
static std::string PictureTexture(std::uintptr_t pane,std::uintptr_t owner,bool authoritative) {
    // Verified CLayout table and CTextureStageProperty fields. Read the current
    // stage handle every draw, so reused digit/label panes follow texture changes.
    if(Read<std::uintptr_t>(owner)!=image+0x17393A0||!Read<std::uint8_t>(pane+0x161))return {};
    auto slot=Read<std::uintptr_t>(pane+0x148);
    auto stage=Read<std::uintptr_t>(slot);
    auto handle=Read<std::uintptr_t>(stage+0x68);
    auto entries=Read<std::uintptr_t>(owner+0xD8);
    auto count=Read<std::uint32_t>(owner+0x2A8);
    if(!handle||!entries||!count||count>8192)return {};
    std::lock_guard<std::mutex> lock(textureMutex);
    if(textureTables.size()>256)textureTables.clear();
    auto& table=textureTables[owner];
    auto rebuild=[&](){
        table.entries=entries;table.count=count;table.handles.clear();table.lastRebuild=GetTickCount64();
        for(std::uint32_t i=0;i<count;++i) {
            auto candidate=Read<std::uintptr_t>(entries+static_cast<std::uintptr_t>(i)*0x70);
            if(candidate)table.handles[candidate]=i;
        }
    };
    if(table.entries!=entries||table.count!=count)rebuild();
    auto found=table.handles.find(handle);
    if(found!=table.handles.end()&&Read<std::uintptr_t>(entries+static_cast<std::uintptr_t>(found->second)*0x70)!=handle) {
        rebuild();found=table.handles.find(handle);
    }
    // Some renderer-owned handles never occur in the layout's name table.
    // Throttle missing-handle refreshes per layout, while checking a found
    // entry immediately for address reuse. Refreshing later also allows a new
    // registration into an existing table to become readable.
    if(found==table.handles.end()&&(authoritative||GetTickCount64()-table.lastRebuild>=500)){rebuild();found=table.handles.find(handle);}
    if(found==table.handles.end())return {};
    char name[65]{};
    if(!SafeCopy(entries+static_cast<std::uintptr_t>(found->second)*0x70+0x30,name,64))return {};
    return name;
}

static bool HierarchyVisible(std::uintptr_t pane) {
    for(size_t depth=0;pane&&depth<64;++depth) {
        std::uint32_t flags=0;if(!SafeCopy(pane+0xF4,&flags,4)||(flags&0x40))return false;
        std::uintptr_t parent=Read<std::uintptr_t>(pane+0xC0);
        if(parent==pane)return false;pane=parent;
        if(!pane)return true;
    }
    return false;
}
static bool OpaqueHierarchy(std::uintptr_t pane,std::uint8_t leafAlpha=255) {
    for(size_t depth=0;pane&&depth<64;++depth) {
        std::uint32_t flags=0;std::uint8_t alpha=0;std::uintptr_t parent=0;
        if(!SafeCopy(pane+0xF4,&flags,sizeof(flags))||(flags&0x40)||
            !SafeCopy(pane+0x103,&alpha,sizeof(alpha))||alpha!=(depth?255:leafAlpha)||
            !SafeCopy(pane+0xC0,&parent,sizeof(parent))||parent==pane)return false;
        if(!parent)return true;pane=parent;
    }
    return false;
}
static int PictureDigit(std::uintptr_t pane,unsigned columns=5,unsigned rows=2) {
    // AA5E60 / FE88A0 write these corners; FE7490 applies the per-stage
    // transform. Decode only the identity transform verified on Briefing.
    if(Read<std::uint8_t>(pane+0x161)!=1)return -1;
    const auto entry=Read<std::uintptr_t>(pane+0x148);
    std::array<float,8> uv{};
    float x=0,y=0,rotation=0,sx=0,sy=0;
    if(!entry||!SafeCopy(entry+8,uv.data(),sizeof(uv))||
        !SafeCopy(entry+0x30,&x,4)||!SafeCopy(entry+0x34,&y,4)||
        !SafeCopy(entry+0x48,&rotation,4)||!SafeCopy(entry+0x50,&sx,4)||!SafeCopy(entry+0x54,&sy,4))return -1;
    if(x!=0||y!=0||rotation!=0||sx!=1||sy!=1)return -1;
    return DecodeGridCell(uv,columns,rows);
}
static bool DrawGate(std::uintptr_t pane) {
    auto flags=Read<std::uint32_t>(pane+0xF4);
    return (flags&0x4000)||((flags&0x100)&&Read<std::uint8_t>(pane+0x103)&&HierarchyVisible(pane));
}
static std::string BoundImageName(std::uintptr_t owner,std::uintptr_t handle) {
    if(Read<std::uintptr_t>(owner)!=image+0x17393A0||!handle)return {};
    const auto entries=Read<std::uintptr_t>(owner+0xD8);
    const auto count=Read<std::uint32_t>(owner+0x2A8);
    if(!entries||!count||count>8192)return {};
    std::string found;
    for(std::uint32_t i=0;i<count;++i) {
        const auto entry=entries+static_cast<std::uintptr_t>(i)*0x70;
        std::uintptr_t candidate=0;if(!SafeCopy(entry,&candidate,sizeof(candidate)))return {};
        if(candidate!=handle)continue;
        char name[64]{};
        if(!SafeCopy(entry+0x30,name,sizeof(name))||!memchr(name,0,sizeof(name))||!name[0])return {};
        // A handle aliased to different public names is not a unique receipt.
        if(!found.empty()&&found!=name)return {};
        found=name;
    }
    return found;
}
struct TutorialTextureReceipt {
    std::uintptr_t payload=0,texture=0,view=0;
    std::uint64_t samplerKey=UINT64_MAX;
    std::uint32_t type=UINT32_MAX;
    std::uint16_t viewFlags=0;
    bool operator==(const TutorialTextureReceipt& other)const {
        return payload==other.payload&&texture==other.texture&&view==other.view&&
            samplerKey==other.samplerKey&&type==other.type&&viewFlags==other.viewFlags;
    }
};
static bool ReadTutorialTexture(std::uintptr_t owner,std::uintptr_t handle,TutorialTextureReceipt& value) {
    // F7C370 resolves handles of type0/1 and requires handle+10==owner.
    // Type2 selects a sprite/subtexture; its crop is not proved by full UVs.
    std::uintptr_t handleOwner=0;
    if(!handle||!SafeCopy(handle,&value.type,sizeof(value.type))||
       !SafeCopy(handle+8,&value.payload,sizeof(value.payload))||
       !SafeCopy(handle+0x10,&handleOwner,sizeof(handleOwner))||handleOwner!=owner||!value.payload)return false;
    if(value.type==0)value.texture=value.payload;
    else if(value.type==1&&value.payload<=UINTPTR_MAX-0x10)value.texture=value.payload+0x10;
    else return false;
    // 005AA0/DFC470 use this same view and texture+38 sampler key.
    if(!SafeCopy(value.texture+0x36,&value.viewFlags,sizeof(value.viewFlags))||
       !SafeCopy(value.texture+0x38,&value.samplerKey,sizeof(value.samplerKey))||
       !SafeCopy(value.texture+((value.viewFlags&0x8000)?0x10:8),&value.view,sizeof(value.view))||!value.view)return false;
    return true;
}
static std::string TutorialImageTexture(std::uintptr_t pane,std::uintptr_t owner) {
    if(Read<std::uintptr_t>(pane)!=image+0x1741B88||Read<std::uintptr_t>(pane+0xC8)!=owner)return {};
    TutorialImageGeometry geometry;
    std::uint8_t count=0;std::array<std::uint16_t,2> size{};
    std::array<std::uint32_t,4> colors{};
    if(!SafeCopy(pane+0x161,&count,sizeof(count))||count!=2||
       !SafeCopy(pane+0xE0,size.data(),sizeof(size))||
       !SafeCopy(pane+0x110,colors.data(),sizeof(colors))||
       !std::all_of(colors.begin(),colors.end(),[](auto color){return color==0xFFFFFFFF;}))return {};
    geometry.stageCount=count;geometry.width=size[0];geometry.height=size[1];
    std::array<std::uintptr_t,2> nodes{},properties{},handles{};
    std::array<TutorialTextureReceipt,2> textures{};
    for(size_t s=0;s<2;++s) {
        // FE7F10: entries are inline in the pane; each node's first qword is
        // the property. FE8040 returns the node for UV/transform access.
        nodes[s]=Read<std::uintptr_t>(pane+0x148+s*8);
        properties[s]=Read<std::uintptr_t>(nodes[s]);
        if(!nodes[s]||Read<std::uintptr_t>(properties[s])!=image+0x17386E8)return {};
        handles[s]=Read<std::uintptr_t>(properties[s]+0x68);if(!handles[s])return {};
        auto& stage=geometry.stages[s];std::array<std::uint8_t,2> shaderParameters{};
        if(!SafeCopy(nodes[s]+8,stage.uv.data(),sizeof(stage.uv))||
           !SafeCopy(nodes[s]+0x30,&stage.x,4)||!SafeCopy(nodes[s]+0x34,&stage.y,4)||
           !SafeCopy(nodes[s]+0x48,&stage.rotation,4)||!SafeCopy(nodes[s]+0x50,&stage.sx,4)||
           !SafeCopy(nodes[s]+0x54,&stage.sy,4)||!SafeCopy(properties[s]+8,shaderParameters.data(),sizeof(shaderParameters)))return {};
        stage.shaderParameterA=shaderParameters[0];stage.shaderParameterB=shaderParameters[1];
        if(!ReadTutorialTexture(owner,handles[s],textures[s]))return {};
        stage.textureVerified=true;stage.samplerKey=textures[s].samplerKey;
    }
    geometry.propertiesVerified=true;
    auto current=pane;
    for(size_t depth=0;current&&depth<64;++depth) {
        std::uint32_t flags=0;std::uint8_t alpha=0;std::uintptr_t parent=0;
        if(!SafeCopy(current+0xF4,&flags,4)||!SafeCopy(current+0x103,&alpha,1)||
           !SafeCopy(current+0xC0,&parent,sizeof(parent))||(flags&0x40)||alpha!=255||parent==current)return {};
        current=parent;
    }
    if(current)return {};
    geometry.opaqueHierarchy=true;
    geometry.samplerOverrideSeen=samplerOverrideSeen.load();
    if(!WholeTutorialImage(geometry)||BoundImageName(owner,handles[0])!="img_mask")return {};
    const auto name=BoundImageName(owner,handles[1]);
    for(size_t s=0;s<2;++s) {
        if(Read<std::uintptr_t>(pane+0x148+s*8)!=nodes[s]||Read<std::uintptr_t>(nodes[s])!=properties[s]||
           Read<std::uintptr_t>(properties[s]+0x68)!=handles[s])return {};
        TutorialTextureReceipt currentTexture;
        if(!ReadTutorialTexture(owner,handles[s],currentTexture)||!(currentTexture==textures[s]))return {};
    }
    if(Read<std::uint8_t>(pane+0x161)!=2||Read<std::uintptr_t>(pane+0xC8)!=owner)return {};
    if(samplerOverrideSeen.load())return {};
    return name;
}
static void Observe(std::uintptr_t pane,bool textPane,void* context)noexcept {
    try {
        std::uintptr_t combatImageControl=0,combatImageParent=0,combatImageTop=0;
        NativePane value;value.pointer=pane;value.textPane=textPane;value.lastSeen=GetTickCount64();value.vtable=Read<std::uintptr_t>(pane);
        value.owner=Read<std::uintptr_t>(pane+0xC8);value.context=reinterpret_cast<std::uintptr_t>(context);
        value.flags=Read<std::uint32_t>(pane+0xF4);value.alpha=Read<std::uint8_t>(pane+0x103);
        value.name=ReadName(Read<std::uintptr_t>(pane+0xB0));
        value.root=pane;value.path=value.name;
        std::uintptr_t current=pane;
        for(size_t depth=0;depth<64;++depth) {
            auto parent=Read<std::uintptr_t>(current+0xC0);if(!parent||parent==current)break;
            auto name=ReadName(Read<std::uintptr_t>(parent+0xB0));
            if(!name.empty())value.path=name+"/"+value.path;
            value.root=parent;current=parent;
        }
        if(textPane)value.text=ReadWide(Read<std::uintptr_t>(pane+0x168));
        else value.texture=PictureTexture(pane,value.owner);
        if(collectingFrame&&!textPane&&value.alpha==255&&value.path==firstSummonStonePath&&
            value.texture=="summon_lock_none"&&OpaqueHierarchy(pane)) {
            const auto transform=Read<std::uintptr_t>(pane+0xD0);
            std::array<float,16> matrix{};
            // Use the composed picture matrix, as with the visible radar.
            if(transform&&SafeCopy(transform,matrix.data(),sizeof(matrix))&&
                matrix[3]==0&&matrix[7]==0&&matrix[11]==0&&matrix[15]==1) {
                const auto sx=std::hypot(matrix[0],matrix[1]),sy=std::hypot(matrix[4],matrix[5]);
                if(sx>0&&sx<=4&&std::abs(sx-sy)<0.01f&&std::abs(matrix[12])<=8192)
                    value.firstSummonStone=SummonStoneGeometry{matrix[12],sx};
            }
        }
        if(collectingFrame&&frameNormalPause.owner&&value.owner==frameNormalPause.owner) {
            const auto current=ReadNormalPause();
            if(current.mode==frameNormalPause.mode&&current.owner==frameNormalPause.owner) {
                value.normalPauseMode=current.mode;
                if(current.row==frameNormalPause.row&&current.count==frameNormalPause.count) {
                    value.normalPauseRow=current.row;
                    value.normalPauseCount=current.count;
                }
            }
        }
        if(collectingFrame&&frameDialog.submitted){
            if(value.owner==frameDialog.owner)value.opaqueAncestors=OpaqueHierarchy(pane,value.alpha);
            frameDialogBody.Record(value,frameDialog);
        }
        if(collectingFrame&&frameDialog.submitted&&value.owner==frameDialog.owner){
            if(!textPane&&frameDialog.timed==1&&value.texture=="num_time")for(int k=0;k<3;++k)
                if(value.pointer==frameDialog.digits[k]&&value.path=="time/time_pos/num_time/num_time_0"+std::to_string(k)){
                    value.displayedValue=PictureDigit(pane);value.valueSourceTexture=value.texture;break;
                }
        }
        if(!textPane) {
            std::lock_guard<std::mutex> lock(hudMutex);
            const auto radar=radarObservations.find(value.owner);
            if(radar!=radarObservations.end()&&(radar->second.lastSeen>=value.lastSeen||value.lastSeen-radar->second.lastSeen<200)&&
                (pane==radar->second.own||pane==radar->second.target)&&RadarLinked(radar->second)) {
                value.opaqueAncestors=OpaqueHierarchy(pane,value.alpha);
                if(pane==radar->second.own)value.wallRun=radar->second.wallRun;
                if(RadarPosition(pane,value.root,radar->second,value.radarX,value.radarY,value.radarRadiusX,value.radarRadiusY)&&RadarLinked(radar->second)) {
                    value.battleRadar=radar->second.pointer;value.radarOwnMarker=radar->second.own;
                    value.radarTargetMarker=radar->second.target;value.battleRadarReady=true;
                    value.radarTargetHidden=radar->second.targetHidden;
                }
            }
            const auto card=battleCardObservations.find(value.owner);
            if(card!=battleCardObservations.end()&&(card->second.lastSeen>=value.lastSeen||value.lastSeen-card->second.lastSeen<200)&&
                BattleCardLinked(card->second.pointer,value.owner)&&Read<int>(card->second.pointer+0xC8,-1)==card->second.player&&
                Read<std::uintptr_t>(card->second.pointer+0x100)==card->second.root&&
                Read<std::uintptr_t>(card->second.root+0xC8)==value.owner&&value.root==card->second.root) {
                const auto& receipt=card->second;
                value.opaqueAncestors=OpaqueHierarchy(pane,value.alpha);
                value.battleCard=receipt.pointer;value.battleCardRoot=receipt.root;value.battleCardReady=true;
                // +100 is the positioned layout root. The current drawn
                // portrait must descend from that root, within this owner.
                value.battleTargetState=receipt.target;value.battleBrokenState=receipt.broken;value.battleSummoningState=receipt.summoning;
                value.battleHpState=receipt.hpState;value.battleHpPercent=receipt.hpPercent;value.battleLowHpState=receipt.lowHp;
            }
            const auto top=topHudObservations.find(value.owner);
            if(top!=topHudObservations.end()&&(top->second.lastSeen>=value.lastSeen||value.lastSeen-top->second.lastSeen<200)) {
                int team=-1;bool stock=false;
                if(value.path=="Null_Battle_00/life_gauge_frame/tp_gauge_02/life_gauge_blue"){team=0;stock=true;}
                if(value.path=="Null_Battle_00/life_gauge_frame/life_gauge_base_r/life_gauge_red"){team=1;stock=true;}
                if(value.path=="Null_Battle_00/Null_summon_ALL_b/icon_summon_b")team=0;
                if(value.path=="Null_Battle_00/Null_summon_ALL_r/icon_summon_r")team=1;
                if(team>=0) {
                    value.displayedValue=stock?top->second.stocks[team]:top->second.summonPercent[team];
                    value.summonState=stock?-1:top->second.summonState[team];value.valueSourceTexture=value.texture;
                    if(stock) {
                        value.stockFormat=top->second.format;
                        if(value.stockFormat==1) {
                            value.opaqueAncestors=OpaqueHierarchy(pane,value.alpha);
                            if(value.texture=="tp_gauge_mask"&&CoreHudLinked(top->second.pointer,value.owner)&&
                                top->second.coreBindings[team].pane==pane&&
                                SameCoreBinding(top->second.coreBindings[team],CurrentCoreBinding(top->second.pointer,value.owner,team))&&
                                Read<float>(top->second.coreBindings[team].resources.stages[0].node+0x30,-1)==top->second.coreFrames[team].maskOffset)
                                value.coreHealthPercent=top->second.corePercent[team];
                        }
                    }
                }
            }
            const auto skills=ownSkillsObservations.find(value.owner);
            if(skills!=ownSkillsObservations.end()&&(skills->second.lastSeen>=value.lastSeen||value.lastSeen-skills->second.lastSeen<200)&&
                Read<std::uintptr_t>(skills->second.pointer)==image+0x14E4480) {
                for(int i=0;i<3;++i)if(skills->second.icons[i]==pane) {
                    if(value.texture==skills->second.iconNames[i])value.skillId=skills->second.ids[i];
                    value.skillState=skills->second.states[i];value.skillPercent=skills->second.percent[i];break;
                }
            }
        }
        if(value.path=="Null_mission_all/Null_mission/win_mission_list/Null_mssion_title/txt_title") {
            std::lock_guard<std::mutex> lock(missionMutex);const auto found=missionObservations.find(value.owner);
            if(found!=missionObservations.end()&&(found->second.lastSeen>=value.lastSeen||value.lastSeen-found->second.lastSeen<200)&&Read<std::uintptr_t>(found->second.pointer)==image+0x147BE10) {
                value.missionFocus=found->second.state;value.missionCategory=found->second.category;value.missionRow=found->second.row;
                value.missionCategoryOwner=found->second.categoryOwner;
            }
        }
        // Both layouts have several root groups. Their positively linked
        // COptionMode ownership, rather than an assumed root name, scopes
        // receipts for keyboard cells and every controller diagram variant.
        {
            std::lock_guard<std::mutex> lock(optionsMutex);const auto found=optionsObservations.find(value.owner);
            if(found!=optionsObservations.end()&&(found->second.lastSeen>=value.lastSeen||value.lastSeen-found->second.lastSeen<200)&&
                Read<std::uintptr_t>(found->second.pointer)==image+0x14B3008) {
                const auto& receipt=found->second;
                const auto currentMain=Read<std::uintptr_t>(Read<std::uintptr_t>(receipt.pointer+0x108)+0x20);
                auto currentBinding=Read<std::uintptr_t>(Read<std::uintptr_t>(receipt.pointer+0x1C0)+0x20);
                if(Read<std::uintptr_t>(currentBinding)!=image+0x17393A0)currentBinding=0;
                // The mode object can relink layouts without changing its
                // vtable. Validate both owner chains, including for old map
                // keys, before attaching any focus or disabled metadata.
                if(currentMain==receipt.mainOwner&&currentBinding==receipt.bindingOwner) {
                    value.optionsState=receipt.state;value.optionsTab=receipt.tab;
                    value.optionsRow=receipt.row;value.optionsColumn=receipt.column;value.optionsScroll=receipt.scroll;
                    value.optionsMainOwner=receipt.mainOwner;
                    const std::string prefix="TextBox_item_";
                    if(value.name.size()==prefix.size()+2&&value.name.rfind(prefix,0)==0) {
                        const char a=value.name[prefix.size()],b=value.name[prefix.size()+1];
                        if(a>='0'&&a<='9'&&b>='0'&&b<='9') {
                            const int row=(a-'0')*10+b-'0';
                            if(row<static_cast<int>(receipt.valueEnabled.size()))value.optionsValueEnabled=receipt.valueEnabled[row];
                            if(receipt.tab==4&&row<14) {
                                const auto bindings=optionsBindingsObservations.find(value.owner);
                                if(bindings!=optionsBindingsObservations.end()&&bindings->second.pointer==receipt.pointer&&bindings->second.scroll==receipt.scroll) {
                                    for(int c=0;c<3;++c) {
                                        const auto& cell=bindings->second.rows[row][c];std::wstring currentText;
                                        const auto name=ReadName(Read<std::uintptr_t>(cell.pointer+0xB0));int r=-1,col=-1;
                                        if(cell.known&&Read<std::uintptr_t>(cell.pointer+0xC8)==value.owner&&BindingCellIndex(name,r,col)&&r==row&&col==c&&
                                            ShortPaneText(cell.pointer,currentText)&&currentText==cell.text)value.optionsBindings[c]=cell;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        {
            std::lock_guard<std::mutex> lock(tutorialMutex);const auto found=tutorialObservations.find(value.owner);
            if(found!=tutorialObservations.end()) {
                const auto& receipt=found->second;
                const bool fresh=receipt.lastSeen>=value.lastSeen||value.lastSeen-receipt.lastSeen<200;
                const auto vtable=receipt.kind==2?0x1468338:receipt.kind==1?0x146BFB8:0x14B4018;
                const auto wrapperLink=receipt.kind==2?0xC0:receipt.kind==1?0x118:0x48;
                const auto currentOwner=Read<std::uintptr_t>(Read<std::uintptr_t>(receipt.pointer+wrapperLink)+0x20);
                if(Read<std::uintptr_t>(receipt.pointer)==image+vtable) {
                    if(value.owner==receipt.owner&&currentOwner==receipt.owner) {
                        // Positive class/owner identity survives an expired
                        // focus receipt, so clipped content stays quarantined.
                        value.tutorialOwner=receipt.owner;value.tutorialKind=receipt.kind;
                        if(fresh) {
                            value.tutorialState=receipt.state;value.tutorialCategory=receipt.category;
                            value.tutorialRow=receipt.row;value.tutorialScroll=receipt.scroll;
                        }
                        if(!textPane&&fresh&&receipt.kind==0&&receipt.state==0x10&&
                            receipt.category>=0&&receipt.category<3&&Read<int>(receipt.pointer+8,-1)==0x10&&
                            Read<int>(receipt.pointer+0x10,-1)==receipt.category&&value.texture=="txt_cleared"&&OpaqueHierarchy(pane)) {
                            // 63B580 displays the public badge through CLEAR_in.
                            // The picture's name looks like text. Read its draw,
                            // never the saved completion flag used by the game.
                            for(int i=0;i<14;++i) {
                                auto number=std::to_string(i);number=std::string(4-number.size(),'0')+number;
                                if(value.path=="Null_menu/Null_menu_anime_l/Null_menu_"+number+
                                    "/Null_clear_"+number+"/TextBox_clear_"+number)value.tutorialClearedRow=i;
                            }
                        }
                        if(receipt.kind==2&&fresh) {
                            value.tutorialWindowState=receipt.windowState;
                            value.tutorialReturnCode=receipt.returnCode;value.tutorialReturnType=receipt.returnType;
                            value.tutorialReturnVariant=receipt.returnVariant;
                            const std::string prefix="Txt_menu_chr_";
                            if(value.name.size()==prefix.size()+4&&value.name.rfind(prefix,0)==0) {
                                int row=0;
                                for(size_t i=prefix.size();i<value.name.size();++i) {
                                    if(value.name[i]<'0'||value.name[i]>'9'){row=-1;break;}
                                    row=row*10+value.name[i]-'0';
                                }
                                if(row>=0&&row<17)value.tutorialEnabled=receipt.itemEnabled[row];
                            }
                        }
                    }
                    if(receipt.kind==0&&receipt.pauseOwner&&value.owner==receipt.pauseOwner&&currentOwner==receipt.owner&&
                        Read<std::uintptr_t>(Read<std::uintptr_t>(receipt.pointer+0x1B8)+0x20)==receipt.pauseOwner) {
                        // A positively linked Pause panel cannot reveal its old
                        // menu or underlying HUD when the focus receipt expires.
                        value.tutorialKind=0;value.tutorialOwner=receipt.owner;
                        value.tutorialState=Read<int>(receipt.pointer+8,-1);value.tutorialPauseOwner=receipt.pauseOwner;
                        const auto control=receipt.pauseControl;
                        const bool pauseCurrent=fresh&&value.tutorialState==8&&receipt.state==8&&receipt.pauseReady&&
                            receipt.topMode==TutorialTopMode(receipt.pointer)&&
                            CombatPauseReady(receipt.pointer,receipt.topMode,control,receipt.pauseBattle)&&
                            Read<int>(receipt.pointer+0x7D4,-1)==receipt.pauseRow&&Read<int>(receipt.pointer+0x13AD8,-1)==receipt.pauseCount;
                        if(pauseCurrent){value.tutorialPauseReady=true;value.tutorialPauseRow=receipt.pauseRow;value.tutorialPauseCount=receipt.pauseCount;}
                    }
                    const auto objectiveControl=receipt.objectiveControl,head=receipt.objectiveHead,hud=head?head+0xE0:0;
                    if(receipt.kind==0&&receipt.bannerControl&&value.owner==receipt.bannerOwner&&currentOwner==receipt.owner&&
                        receipt.bannerControl==receipt.bannerTop+0x406C8&&
                        Read<std::uintptr_t>(Read<std::uintptr_t>(receipt.bannerControl+0x18)+0x20)==value.owner) {
                        value.tutorialKind=0;value.tutorialOwner=receipt.owner;value.tutorialState=Read<int>(receipt.pointer+8,-1);
                        value.tutorialBannerOwner=value.owner;value.tutorialBannerControl=receipt.bannerControl;
                        value.tutorialBannerState=Read<int>(receipt.bannerControl+0xC0,-1);value.tutorialBannerEpoch=receipt.bannerEpoch;
                        if(!textPane&&fresh&&receipt.bannerReady&&receipt.bannerEpoch&&value.tutorialBannerState==receipt.bannerState&&
                            CombatBannerReady(receipt.pointer,receipt.bannerTop,receipt.bannerControl,value.owner,receipt.bannerLesson,receipt.bannerBattle)&&
                            OpaqueHierarchy(pane)) {
                            // BEGIN uses the native group binding at Hb+E8.
                            // Type-5 COMPLETE and FAILED use animation visibility.
                            const bool begin=value.path=="txt_missonstart/txt_tutorial_missonstart"&&value.texture=="txt_tutorial_missionstart"&&
                                Read<std::uintptr_t>(receipt.bannerControl+0xE8)==Read<std::uintptr_t>(pane+0xC0);
                            const bool complete=value.path=="txt_tutorialclear/txt_tutorial_tutorialclear1"&&value.texture=="txt_tutorial_tutorialclear";
                            const bool failed=value.path=="txt_failed/txt_tutorial_failed"&&value.texture=="txt_tutorial_failed";
                            value.tutorialBannerReady=begin||complete||failed;
                        }
                    }
                    if(receipt.kind==0&&head&&objectiveControl&&value.owner==receipt.objectiveOwner&&currentOwner==receipt.owner&&
                        objectiveControl==Read<std::uintptr_t>(image+0x4193720)&&Read<std::uintptr_t>(objectiveControl+0x270)==head&&
                        Read<std::uintptr_t>(Read<std::uintptr_t>(hud+0x18)+0x20)==value.owner&&Read<std::uintptr_t>(value.owner)==image+0x17393A0) {
                        // Retain positive layout identity on expiry; fields come
                        // only from the current head, owner, generation and row.
                        value.tutorialKind=0;value.tutorialOwner=receipt.owner;value.tutorialState=Read<int>(receipt.pointer+8,-1);
                        value.tutorialObjectiveOwner=value.owner;value.tutorialObjectiveHead=head;
                        value.tutorialObjectiveEpoch=receipt.objectiveEpoch;
                        const bool objectiveCurrent=fresh&&receipt.state==6&&receipt.objectiveReady&&receipt.objectiveEpoch&&
                            CombatObjectiveReady(receipt.pointer,receipt.objectiveTop,objectiveControl,head,value.owner,receipt.objectiveBattle)&&
                            Read<std::uint8_t>(hud+0x193,255)==static_cast<unsigned>(receipt.objectivesComplete);
                        if(objectiveCurrent) {
                            for(size_t i=0;i<receipt.objectiveRows.size();++i) {
                                const auto& row=receipt.objectiveRows[i];const auto slot=hud+i*0x38;
                                if(row.state<1||row.state>4||row.shown!=1||row.pending!=0||Read<int>(slot+0xE8,-1)!=row.state||
                                    Read<std::uint8_t>(slot+0x118,255)!=1||Read<std::uint8_t>(slot+0x119,255)!=0)continue;
                                int role=0;
                                if(textPane&&pane==row.text&&Read<std::uintptr_t>(slot+0x108)==pane)role=1;
                                else if(textPane&&pane==row.clearedText&&Read<std::uintptr_t>(slot+0x110)==pane)role=2;
                                else if(!textPane) {
                                    const auto suffix=std::string("0")+std::to_string(i+1);
                                    if(value.path=="Null_mission_text/Null_mission_"+suffix+"/txt_clear_"+suffix+"/txt_misson_clear_"+suffix)role=3;
                                    else if(value.path=="Null_mission_text/Null_mission_"+suffix+"/icon_gem_"+suffix+"/icon_check_gem_eff_"+(i==1?"_":"")+suffix&&
                                        value.texture=="misson_check_gem_eff")role=5;
                                }
                                if((role==1&&row.state!=1)||(role>=2&&row.state<2))continue;
                                // The bound completed-text leaf is deliberately dimmed
                                // to 153. Every ancestor must still be fully opaque.
                                if(role&&OpaqueHierarchy(pane,role==2?153:255)) {value.tutorialObjectiveRole=role;value.tutorialObjectiveRow=static_cast<int>(i);
                                    value.tutorialObjectiveState=row.state;value.tutorialObjectiveReady=true;break;}
                            }
                            if(!textPane&&value.path=="Null_mission_text/Null_mission_allclear/txt_misson_allclear"&&OpaqueHierarchy(pane)) {
                                value.tutorialObjectiveRole=4;value.tutorialObjectiveReady=true;
                                value.tutorialObjectivesComplete=receipt.objectivesComplete;
                            }
                        }
                        if(!textPane&&value.path=="Null_mission_text/Null_mission_allclear/txt_misson_allclear"&&
                            value.texture=="txt_misson_allclear"&&fresh&&receipt.objectiveCompletionReady&&receipt.objectiveEpoch&&receipt.completionEpoch&&
                            CombatObjectiveReady(receipt.pointer,receipt.objectiveTop,objectiveControl,head,value.owner,receipt.objectiveBattle,true)&&
                            OpaqueHierarchy(pane)) {
                            value.tutorialObjectiveRole=4;value.tutorialCompletionReady=true;value.tutorialObjectivesComplete=true;
                            value.tutorialCompletionEpoch=receipt.completionEpoch;
                        }
                    }
                    const auto control=receipt.windowControl;
                    const bool currentControl=receipt.kind==1?control==receipt.pointer+0x1B8:
                        receipt.kind==0&&control&&control==Read<std::uintptr_t>(image+0x4193720);
                    if(currentControl&&currentOwner==receipt.owner&&value.owner==receipt.windowOwner&&
                        Read<std::uintptr_t>(Read<std::uintptr_t>(control+0x18)+0x20)==receipt.windowOwner) {
                        // Identity is independent of receipt age: an expired
                        // page cannot let the still-drawn window expose its HUD.
                        value.tutorialKind=receipt.kind;value.tutorialState=Read<int>(receipt.pointer+8,-1);
                        value.tutorialOwner=receipt.owner;value.tutorialWindowOwner=receipt.windowOwner;
                        const bool pageCurrent=fresh&&value.tutorialState==receipt.state&&
                            (receipt.kind==1||(receipt.windowReady&&receipt.topMode==TutorialTopMode(receipt.pointer)&&
                            Read<int>(control+0x170,-1)==3&&Read<std::uint8_t>(control+0x17C,255)==0&&
                            Read<std::uint8_t>(control+0x26C,255)==0&&Read<std::uint8_t>(control+0x17F,255)==0&&
                            Read<int>(control+0x174,-1)==receipt.windowState&&
                            Read<int>(control+0x190,-1)==receipt.page&&Read<int>(control+0x194,-1)==receipt.pageCount&&
                            Read<std::uintptr_t>(image+0x4193720)==control));
                        if(pageCurrent) {
                            value.tutorialWindowEpoch=receipt.windowEpoch;value.tutorialWindowState=receipt.windowState;
                            value.tutorialPage=receipt.page;value.tutorialPageCount=receipt.pageCount;
                            value.tutorialPageReady=receipt.kind==0;
                            value.tutorialReturnCode=receipt.returnCode;value.tutorialReturnType=receipt.returnType;
                            value.tutorialReturnVariant=receipt.returnVariant;
                            if(!textPane&&receipt.kind==0&&receipt.state==6&&receipt.windowState==2&&
                                value.path=="Null_window_all/temporary_image"&&Read<std::uintptr_t>(control+0x188)==pane) {
                                combatImageControl=control;combatImageParent=receipt.pointer;combatImageTop=receipt.topMode;
                            }
                        }
                    }
                }
            }
        }
        if(!textPane&&value.path=="Null_window_all/temporary_image"&&value.tutorialKind==1&&
            value.tutorialWindowOwner==value.owner&&value.tutorialState==5&&value.tutorialWindowState==2)
            value.tutorialIllustrationTexture=TutorialImageTexture(pane,value.owner);
        else if(combatImageControl) {
            // Only the actual image linked from this current W1 page can
            // provide a description. Scan outside the tutorial receipt lock.
            const auto texture=TutorialImageTexture(pane,value.owner);
            if(Read<std::uintptr_t>(image+0x4193720)==combatImageControl&&
                Read<std::uintptr_t>(combatImageControl+0x188)==pane&&
                Read<std::uintptr_t>(Read<std::uintptr_t>(combatImageControl+0x18)+0x20)==value.owner&&
                Read<int>(combatImageControl+0x170,-1)==3&&Read<int>(combatImageControl+0x174,-1)==2&&
                Read<std::uint8_t>(combatImageControl+0x17C,255)==0&&Read<std::uint8_t>(combatImageControl+0x17F,255)==0&&
                Read<std::uint8_t>(combatImageControl+0x26C,255)==0&&
                Read<int>(combatImageControl+0x190,-1)==value.tutorialPage&&
                Read<int>(combatImageControl+0x194,-1)==value.tutorialPageCount&&
                Read<std::uintptr_t>(combatImageParent)==image+0x14B4018&&Read<int>(combatImageParent+8,-1)==6&&
                Read<std::uintptr_t>(Read<std::uintptr_t>(combatImageParent+0x48)+0x20)==value.tutorialOwner&&
                TutorialTopMode(combatImageParent)==combatImageTop)
                value.tutorialIllustrationTexture=texture;
        }
        const bool badge=value.texture=="plyr_num"&&BriefingBadgePath(value.path);
        if(TutorialBriefingCardPath(value.path)||value.path=="header/hdr_txt"||
            value.path.rfind("stage/stg_stl/",0)==0||value.path.rfind("team_plate/",0)==0||
            BriefingDetailsPath(value.path))
            value.briefingOpaque=OpaqueHierarchy(pane,value.alpha);
        const bool resultScore=(value.texture=="num_y"&&value.path.rfind("DTL_all/dtl_score_rank_all/cnq_line_score/Null_num_dtl_all/num_score_",0)==0)||
            (value.texture=="num_w"&&value.path.rfind("Null_RST_timeup/RST_all/",0)==0&&value.name.rfind("num_pts_",0)==0);
        const bool hudDigit=(value.texture=="num_hp_b"&&value.path.rfind("Null_ALL/my_base_02/Null_num_hp/num_hp_",0)==0)||
            ((value.texture=="common_num_brv_w"||value.texture=="common_num_brv_p")&&
                (value.path.rfind("Null_ALL/Null_num_brv",0)==0||value.path.rfind("Null_mpbrv_prg/Null_num_BB_ALL/",0)==0))||
            ((value.texture=="clock_num_normal_01"||value.texture=="clock_num_red_01")&&value.path.rfind("Null_Battle_00/Null_time/Null_number/clock_",0)==0);
        const bool edgeDigit=value.battleCardReady&&
            ((value.texture=="num_hp_b"||value.texture=="num_hp_r"||value.texture=="common_num_brv_w"||value.texture=="common_num_brv_p")&&
             (value.path.rfind("Null_Blue_ALL2/Null_Blue_ALL/",0)==0||value.path.rfind("Null_Red_ALL2/Null_Red_ALL/",0)==0));
        if(!textPane&&(badge||resultScore||hudDigit||edgeDigit)) {
            value.displayedValue=PictureDigit(pane);value.valueSourceTexture=value.texture;
        }
        if(!textPane&&value.battleCardReady&&value.texture=="num_player_no"&&
            (value.name=="num_player_no"||value.name=="num_player_no_000")) {
            const auto cell=PictureDigit(pane,8,1);
            value.displayedValue=cell>=0&&cell<6?cell+1:-1;value.valueSourceTexture=value.texture;
        }
        if(!textPane&&value.texture=="guage_stg"&&
            (value.path=="Null_stage_info/chr_inf_plt/Null_info_guage_width/guage_stg_00"||
             value.path=="Null_stage_info/chr_inf_plt/Null_info_guage_hight/guage_stg_01")) {
            std::lock_guard<std::mutex> lock(stageMutex);
            const auto stage=stageObservations.find(value.owner);
            if(stage!=stageObservations.end()) {
                value.valueSourceTexture=stage->second.texture;
                value.displayedValue=value.name=="guage_stg_00"?stage->second.size:stage->second.verticality;
            }
        }
        std::lock_guard<std::mutex> lock(paneMutex);
        if(knownPanes.size()>16384)knownPanes.clear();
        auto it=knownPanes.find(pane);
        bool changed=it==knownPanes.end()||it->second.name!=value.name||it->second.path!=value.path||it->second.text!=value.text||it->second.texture!=value.texture||
            it->second.displayedValue!=value.displayedValue||it->second.valueSourceTexture!=value.valueSourceTexture||
            it->second.stockFormat!=value.stockFormat||it->second.coreHealthPercent!=value.coreHealthPercent||
            it->second.briefingOpaque!=value.briefingOpaque||
            it->second.tutorialIllustrationTexture!=value.tutorialIllustrationTexture;
        value.alphaStableSince=it!=knownPanes.end()&&!changed&&it->second.alpha==value.alpha?
            it->second.alphaStableSince:value.lastSeen;
        value.drawCount=it==knownPanes.end()?1:it->second.drawCount+1;
        knownPanes[pane]=value;
        if(collectingFrame&&value.alpha&&HierarchyVisible(pane))completedFrames.Record(value);
        if(changed) {
            std::wostringstream line;line<<L"PANE "<<std::hex<<pane<<L" root="<<value.root<<L" owner="<<value.owner<<L" ctx="<<value.context<<L" flags="<<value.flags<<L" alpha="<<std::dec<<static_cast<int>(value.alpha)<<L" "<<Utf8ToWide(value.path)<<L" TEXTURE="<<Utf8ToWide(value.texture)<<L" TEXT="<<CleanText(value.text);
            if(!value.valueSourceTexture.empty())line<<L" DISPLAYED="<<value.displayedValue<<L" SOURCE="<<Utf8ToWide(value.valueSourceTexture);
            if(TutorialBriefingCardPath(value.path)||value.texture=="hdr_txt_brf"||value.briefingOpaque)line<<L" BRIEFING_OPAQUE="<<value.briefingOpaque;
            if(value.stockFormat>=0)line<<L" HUD_FORMAT="<<value.stockFormat<<L" CORE_PERCENT="<<value.coreHealthPercent;
            if(!value.tutorialIllustrationTexture.empty())line<<L" TUTORIAL_IMAGE="<<Utf8ToWide(value.tutorialIllustrationTexture);
            QueueLog(line.str());
        }
    }catch(...){if(collectingFrame)frameObservationFailed=true;ObserverError();}
}
static bool TextDrawA(void* pane,void* context) {
    auto result=originalTextDrawA(pane,context);if(result)Observe(reinterpret_cast<std::uintptr_t>(pane),true,context);return result;
}
static bool TextDrawB(void* pane,void* context) {
    auto result=originalTextDrawB(pane,context);if(result)Observe(reinterpret_cast<std::uintptr_t>(pane),true,context);return result;
}
static bool PictureDraw(void* pane,void* context) {
    bool eligible=DrawGate(reinterpret_cast<std::uintptr_t>(pane));auto result=originalPictureDraw(pane,context);
    if(eligible&&result)Observe(reinterpret_cast<std::uintptr_t>(pane),false,context);
    return result;
}
static void SamplerOverrideApply(void* device,int stage) {
    // DF60D0 is the common tail for device commands5A..5F. The latch is
    // permanent: identical recording binds can retain an overridden key.
    // It observes calls only after hook installation, not earlier history.
    if(stage==4&&!samplerOverrideSeen.exchange(true)) {
        try {QueueLog(L"SAMPLER_OVERRIDE: pixel-stage sampler apply call observed; tutorial illustration descriptions withheld");}
        catch(...) { /* Logging must not prevent the original operation. */ }
    }
    originalSamplerOverride(device,stage);
}

static bool Match(std::uintptr_t rva,const char* bytes,size_t count) {
    std::vector<char> live(count);return SafeCopy(image+rva,live.data(),count)&&memcmp(live.data(),bytes,count)==0;
}
// In build 4740933 the render thread drains deferred releases here after
// waiting for the frame, immediately before the device flush and Present.
// Never hold a buffer across a frame or a change of display mode.
static UpdateFunction originalDrain=nullptr;
static void DrainBeforePresent(void* renderer) {
    originalDrain(renderer);
    if(reinterpret_cast<std::uintptr_t>(_ReturnAddress())!=image+0xDECEF3)return;
    static bool reported=false;
    if(!CueOverlayVisible()){reported=false;return;}
    const auto ctx=reinterpret_cast<std::uintptr_t>(renderer);
    if(ctx!=Read<std::uintptr_t>(image+0x42184A0)||Read<unsigned char>(ctx+0x2F20,1)!=0)return;
    const auto guard=Read<std::uintptr_t>(ctx+0x30);
    auto lock=guard?reinterpret_cast<CRITICAL_SECTION*>(guard+0x10):nullptr;
    if(lock&&!TryEnterCriticalSection(lock))return;
    auto chain=Read<IDXGISwapChain*>(ctx+0x2FB0);
    auto deviceContext=Read<ID3D11DeviceContext*>(ctx+0x10);
    ID3D11Texture2D* buffer=nullptr;
    bool drawn=false;
    if(chain&&deviceContext&&SUCCEEDED(chain->GetBuffer(0,IID_PPV_ARGS(&buffer)))&&buffer) {
        drawn=DrawCueOverlay(deviceContext,buffer);
        buffer->Release();
    }
    if(lock)LeaveCriticalSection(lock);
    if(!reported){
        QueueLog(drawn?L"OPTIONS_OVERLAY in game frame":L"OPTIONS_OVERLAY unavailable on this buffer");
        reported=true;
    }
}

static void InstallCueOverlay() {
    auto address=reinterpret_cast<void*>(image+0xDEB280);
    if(!IsExecutableCode(image+0xDEB280)||
       !Match(0xDEB280,"\x40\x57\x48\x83\xEC\x20\x48\x8B\xF9\x48\x8B\x89\x68\x30\x00\x00",16)||
       !Match(0xDECEEE,"\xE8\x8D\xE3\xFF\xFF\x48\x85\xED",8)||
       !Match(0xDECF3D,"\x48\x8B\x8F\xB0\x2F\x00\x00\x8B\x97\x8C\x2F\x00\x00\x45\x33\xC0\x48\x8B\x01\xFF\x50\x40",22)||
       MH_CreateHook(address,reinterpret_cast<void*>(DrainBeforePresent),reinterpret_cast<void**>(&originalDrain))!=MH_OK||
       MH_EnableHook(address)!=MH_OK){
        Log(L"OPTIONS_OVERLAY unavailable; spoken controls remain enabled");
    }
}

bool InstallEngineHooks() {
    image=reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const char first[]={0x48,static_cast<char>(0x89),0x5c,0x24,0x20,0x55,0x57,0x41,0x56};
    ULONGLONG until=GetTickCount64()+60000;
    auto ready=[&](){return Match(0xFAF500,first,sizeof(first))&&IsExecutableCode(image+0xFAF500)&&
        IsExecutableCode(image+0xFAED00)&&IsExecutableCode(image+0xFE86E0)&&
        IsExecutableCode(image+0xAA8FD0)&&IsExecutableCode(image+0xAA8E30)&&IsExecutableCode(image+0xAA8CF0)&&
        IsExecutableCode(image+0x5FC170)&&IsExecutableCode(image+0xA5A080)&&IsExecutableCode(image+0xA7C440)&&IsExecutableCode(image+0x107C90)&&
        IsExecutableCode(image+0x9A1670)&&IsExecutableCode(image+0x9AC3D0)&&IsExecutableCode(image+0xFE5700)&&IsExecutableCode(image+0x9B4200)&&IsExecutableCode(image+0x9B25D0)&&IsExecutableCode(image+0x9B0F70)&&
        IsExecutableCode(image+0xAA4950)&&IsExecutableCode(image+0xAA29B0)&&IsExecutableCode(image+0x627F10)&&IsExecutableCode(image+0x620B10)&&
        IsExecutableCode(image+0x63E940)&&IsExecutableCode(image+0x088FA0)&&IsExecutableCode(image+0x049B40)&&IsExecutableCode(image+0xDF60D0)&&IsExecutableCode(image+0x9D6E20);};
    while(!ready()&&GetTickCount64()<until)Sleep(10);
    if(!ready()){Log(L"Unpacked executable game code did not become ready within 60 seconds");return false;}
    Sleep(100);
    if(!ready()){Log(L"Game code changed protection during unpacking");return false;}
    if(!Match(0xFAED00,"\x40\x53\x48\x83\xEC\x20",6)||
       !Match(0xFE86E0,"\x48\x89\x5C\x24\x08\x57\x48\x83\xEC\x20",10)||
       !Match(0xAA8FD0,"\x48\x8B\xC4\x55\x53\x57\x41\x57\x48\x8D\xA8\xE8\xFB\xFF\xFF\x48",16)||
       !Match(0xAA8E30,"\x48\x89\x5C\x24\x08\x48\x89\x6C\x24\x10\x48\x89\x74\x24\x18\x48",16)||
       !Match(0xAA8CF0,"\x48\x89\x5C\x24\x08\x48\x89\x6C\x24\x10\x48\x89\x74\x24\x18\x48",16)||
       !Match(0x5FC170,"\x48\x89\x5C\x24\x18\x55\x48\x8D\x6C\x24\xA9\x48\x81\xEC\xC0\x00",16)||
       !Match(0xA5A080,"\x4C\x8B\xDC\x56\x57\x48\x81\xEC\xD8\x02\x00\x00\x48\x8B\x05\x6D",16)||
       !Match(0xA7C440,"\x4C\x8B\xDC\x41\x56\x48\x81\xEC\x80\x00\x00\x00\x4C\x8B\xF1\x8B",16)||
       !Match(0x107C90,"\x40\x56\x48\x83\xEC\x60\x48\x8B\xF1\xE8\xD2\xD1\xFF\xFF\x84\xC0",16)||
       !Match(0x9A1670,"\x4C\x8B\xDC\x55\x57\x49\x8D\xAB\x68\xFF\xFF\xFF\x48\x81\xEC\x88",16)||
       !Match(0x9AC3D0,"\x40\x55\x53\x56\x57\x41\x57\x48\x8D\xAC\x24\x20\xFE\xFF\xFF\x48",16)||
       !Match(0xFE5700,"\x41\x55\x48\x81\xEC\xC0\x00\x00\x00\x8B\x41\x28\x4C\x8B\xE9\xA8",16)||
       !Match(0x9B4200,"\x40\x53\x48\x83\xEC\x20\x80\xB9\x50\x0A\x00\x00\x00\x48\x8B\xD9",16)||
       !Match(0x9B25D0,"\x48\x8B\xC4\x55\x56\x48\x8B\xEC\x48\x83\xEC\x78\x80\xB9\x50\x0A",16)||
       !Match(0x9B0F70,"\x40\x53\x48\x83\xEC\x30\x8B\x91\xC8\x00\x00\x00\x48\x8B\xD9\x48",16)||
       !Match(0xAA4950,"\x48\x83\xEC\x28\x85\xC9\x74\x23\x8B\xD1\x48\x8B\x0D\x17\xDF\x6E",16)||
       !Match(0xAA29B0,"\x48\x85\xC9\x74\x2C\x53\x48\x83\xEC\x20\x48\x8B\x01\x48\x8B\xDA",16)||
       !Match(0x627F10,"\x4C\x8B\xDC\x55\x41\x56\x49\x8D\x6B\x98\x48\x81\xEC\x58\x01\x00",16)||
       !Match(0x62E150,"\x40\x56\x48\x81\xEC\xE0\x00\x00\x00\x80\xB9\x69\x0B\x00\x00\x00",16)||
       !Match(0xD78600,"\x48\x89\x5C\x24\x08\x57\x48\x83\xEC\x20\x48\x8B\xF9\x45\x33\xC0",16)||
       !Match(0xD78800,"\x48\x89\x5C\x24\x08\x57\x48\x83\xEC\x20\x48\x8B\xF9\x45\x33\xC0",16)||
       !Match(0xD82230,"\x3B\x0D\x02\x9E\x48\x03\x73\x0E\x8B\xC1\x48\x8D\x0D\x07\x9E\x48",16)||
       !Match(0x620B10,"\x4C\x8B\xDC\x55\x57\x49\x8D\xAB\x48\xFC\xFF\xFF\x48\x81\xEC\xA8",16)||
       !Match(0x63E940,"\x48\x89\x5C\x24\x18\x55\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57",16)||
       !Match(0x088FA0,"\x4C\x8B\xDC\x55\x53\x56\x57\x41\x55\x41\x56\x49\x8D\x6B\xC8\x48",16)||
       !Match(0x049B40,"\x4C\x8B\xDC\x55\x57\x49\x8D\xAB\xD8\xFD\xFF\xFF\x48\x81\xEC\x18",16)||
       !Match(0xDF60D0,"\x40\x55\x56\x48\x83\xEC\x28\x48\x63\xEA\x48\x8B\xF1",13)||
       !Match(0x9D6E20,"\x40\x56\x48\x83\xEC\x30\x48\x83\x79\x08\x00",11)) {
        Log(L"UI hook signatures differ from researched build");return false;
    }
    auto status=MH_Initialize();if(status!=MH_OK){Log(L"MinHook initialize failed: "+Utf8ToWide(MH_StatusToString(status)));return false;}
    struct Hook {std::uintptr_t rva;void* replacement;void** original;};
    Hook hooks[]={{0xFAF500,reinterpret_cast<void*>(TextDrawA),reinterpret_cast<void**>(&originalTextDrawA)},
        {0xFAED00,reinterpret_cast<void*>(TextDrawB),reinterpret_cast<void**>(&originalTextDrawB)},
        {0xFE86E0,reinterpret_cast<void*>(PictureDraw),reinterpret_cast<void**>(&originalPictureDraw)},
        {0xAA8FD0,reinterpret_cast<void*>(TagInterpreter),reinterpret_cast<void**>(&originalTagInterpreter)},
        {0xAA8E30,reinterpret_cast<void*>(GlyphById),reinterpret_cast<void**>(&originalGlyphById)},
        {0xAA8CF0,reinterpret_cast<void*>(GlyphByName),reinterpret_cast<void**>(&originalGlyphByName)},
        {0x5FC170,reinterpret_cast<void*>(OpeningUpdate),reinterpret_cast<void**>(&originalOpeningUpdate)},
        {0xA5A080,reinterpret_cast<void*>(StageInfoUpdate),reinterpret_cast<void**>(&originalStageInfoUpdate)},
        {0xA7C440,reinterpret_cast<void*>(UiDraw),reinterpret_cast<void**>(&originalUiDraw)},
        {0x107C90,reinterpret_cast<void*>(MissionsUpdate),reinterpret_cast<void**>(&originalMissionsUpdate)},
        {0x9A1670,reinterpret_cast<void*>(TopHudUpdate),reinterpret_cast<void**>(&originalTopHudUpdate)},
        {0x9AC3D0,reinterpret_cast<void*>(RadarUpdate),reinterpret_cast<void**>(&originalRadarUpdate)},
        {0xFE5700,reinterpret_cast<void*>(CoreGaugeApply),reinterpret_cast<void**>(&originalCoreGaugeApply)},
        {0x9B4200,reinterpret_cast<void*>(OwnSkillsUpdate),reinterpret_cast<void**>(&originalOwnSkillsUpdate)},
        {0x9B25D0,reinterpret_cast<void*>(OwnSkillsInit),reinterpret_cast<void**>(&originalOwnSkillsInit)},
        {0x9B0F70,reinterpret_cast<void*>(BattleCardUpdate),reinterpret_cast<void**>(&originalBattleCardUpdate)},
        {0xAA4950,reinterpret_cast<void*>(SkillIcon),reinterpret_cast<void**>(&originalSkillIcon)},
        {0xAA29B0,reinterpret_cast<void*>(PaneTexture),reinterpret_cast<void**>(&originalPaneTexture)},
        {0x627F10,reinterpret_cast<void*>(OptionsUpdate),reinterpret_cast<void**>(&originalOptionsUpdate)},
        {0x62E150,reinterpret_cast<void*>(OptionsIdle),reinterpret_cast<void**>(&originalOptionsIdle)},
        {0x620B10,reinterpret_cast<void*>(OptionsBindingsUpdate),reinterpret_cast<void**>(&originalOptionsBindingsUpdate)},
        {0x63E940,reinterpret_cast<void*>(TutorialUpdate),reinterpret_cast<void**>(&originalTutorialUpdate)},
        {0x088FA0,reinterpret_cast<void*>(TutorialSystemUpdate),reinterpret_cast<void**>(&originalTutorialSystemUpdate)},
        {0x049B40,reinterpret_cast<void*>(MoveListUpdate),reinterpret_cast<void**>(&originalMoveListUpdate)},
        {0xDF60D0,reinterpret_cast<void*>(SamplerOverrideApply),reinterpret_cast<void**>(&originalSamplerOverride)},
        {0x9D6E20,reinterpret_cast<void*>(CommonDialogUpdate),reinterpret_cast<void**>(&originalCommonDialogUpdate)}};
    for(const auto& hook:hooks) {
        status=MH_CreateHook(reinterpret_cast<void*>(image+hook.rva),hook.replacement,hook.original);
        if(status!=MH_OK){Log(L"UI hook creation failed RVA="+std::to_wstring(hook.rva)+L": "+Utf8ToWide(MH_StatusToString(status)));MH_Uninitialize();return false;}
    }
    status=MH_EnableHook(MH_ALL_HOOKS);
    if(status!=MH_OK){Log(L"UI hook enable failed: "+Utf8ToWide(MH_StatusToString(status)));MH_Uninitialize();return false;}
    InstallCueOverlay();
    Log(L"SAMPLER_TRACKING: override observer installed; pre-install device history is unknown");
    Log(L"ENGINE_READY: TextBox post-visibility draw, picture draw, rendered glyph, opening-mode, displayed stage-info, completed UI-frame, Missions/Options/Tutorial/common-dialog focus, displayed HUD/skill, applied Core gauge and sampler override hooks active");return true;
}
NativePresentation CurrentPresentation() {
    OpeningObservation value;
    {std::lock_guard<std::mutex> lock(openingMutex);value=openingObservation;}
    if(value.pointer&&GetTickCount64()-value.lastSeen<200&&value.step==2&&
        Read<std::uintptr_t>(value.pointer)==image+0x14B0EE8)return {value.pointer,true};
    return {};
}
NativeUiFrame VisibleFrame() {
    // The captured hierarchy/alpha belongs to the same completed frame as its
    // text and UVs. Rechecking live visibility here would race the next frame.
    auto frame=completedFrames.SnapshotFrame(GetTickCount64());
    // A device override can arrive after this frame's build capture. Revoke
    // its image metadata at consumption without changing captured UI text.
    WithholdTutorialIllustrations(frame.panes,samplerOverrideSeen.load());
    return frame;
}
bool TutorialIllustrationOverrideObserved() {return samplerOverrideSeen.load();}
void DumpScreen(const NativeUiFrame& frame) {
    const auto& panes=frame.panes;
    const auto& dialog=frame.dialog;
    if(dialog.submitted){
        std::wostringstream line;line<<L"DIALOG "<<std::hex<<dialog.pointer<<L" owner="<<dialog.owner<<L" body="<<dialog.body
            <<L" epoch="<<std::dec<<dialog.epoch<<L" state="<<dialog.state<<L" kind="<<dialog.kind<<L" phase="<<dialog.phase
            <<L" selection="<<dialog.selection<<L" timed="<<dialog.timed<<L" fresh="<<dialog.fresh<<L" missing="<<dialog.missingBodyBuilds;
        Log(line.str());
    }
    Log(L"SNAPSHOT_BEGIN count="+std::to_wstring(panes.size()));
    for(const auto& pane:panes) {
        std::wostringstream line;line<<L"VISIBLE "<<std::hex<<pane.pointer<<L" root="<<pane.root<<L" owner="<<pane.owner<<L" ctx="<<pane.context<<L" "<<Utf8ToWide(pane.path)<<L" draws="<<std::dec<<pane.drawCount<<L" TEXTURE="<<Utf8ToWide(pane.texture)<<L" TEXT="<<CleanText(pane.text);
        if(!pane.valueSourceTexture.empty())line<<L" DISPLAYED="<<pane.displayedValue<<L" SOURCE="<<Utf8ToWide(pane.valueSourceTexture);
        if(TutorialBriefingCardPath(pane.path)||pane.texture=="hdr_txt_brf"||pane.briefingOpaque)line<<L" BRIEFING_OPAQUE="<<pane.briefingOpaque;
        if(pane.summonState>=0)line<<L" SUMMON_STATE="<<pane.summonState;
        if(pane.stockFormat>=0)line<<L" HUD_FORMAT="<<pane.stockFormat<<L" CORE_PERCENT="<<pane.coreHealthPercent<<L" CORE_OPAQUE_ANCESTORS="<<pane.opaqueAncestors;
        if(dialog.submitted&&pane.owner==dialog.owner)line<<L" DIALOG_OPAQUE_ANCESTORS="<<pane.opaqueAncestors;
        if(pane.skillId>=0)line<<L" SKILL="<<pane.skillId<<L" STATE="<<pane.skillState<<L" RECHARGE="<<pane.skillPercent;
        if(pane.optionsMainOwner)line<<L" OPTIONS_STATE="<<pane.optionsState<<L" TAB="<<pane.optionsTab<<L" ROW="<<pane.optionsRow<<L" VALUE_ENABLED="<<pane.optionsValueEnabled;
        if(pane.tutorialOwner)line<<L" TUTORIAL_KIND="<<pane.tutorialKind<<L" STATE="<<pane.tutorialState<<L" CATEGORY="<<pane.tutorialCategory<<L" ROW="<<pane.tutorialRow<<L" SCROLL="<<pane.tutorialScroll;
        if(pane.tutorialWindowOwner)line<<L" TUTORIAL_WINDOW_STATE="<<pane.tutorialWindowState<<L" PAGE="<<pane.tutorialPage<<L" PAGES="<<pane.tutorialPageCount<<L" OPENING="<<pane.tutorialWindowEpoch;
        if(!pane.tutorialIllustrationTexture.empty())line<<L" TUTORIAL_IMAGE="<<Utf8ToWide(pane.tutorialIllustrationTexture);
        Log(line.str());
    }
    Log(L"SNAPSHOT_END");
}
}
