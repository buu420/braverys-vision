#include "engine.h"
#include "prism.h"
#include "speech_controller.h"
#include "reader_commands.h"
#include "beacon_audio.h"
#include "climb_audio.h"
#include "cue_options_overlay.h"
#include <algorithm>
#include <objbase.h>
namespace a11y {
class PrismBackend final:public SpeechBackend {
public:
    explicit PrismBackend(const std::filesystem::path& path):session_(path){}
    void Output(const std::wstring& text,bool interrupt=true)override {session_.Output(text,interrupt);}
    void Stop()override {session_.Stop();}
    std::wstring Name()const override {return session_.Name();}
private:
    PrismSession session_;
};
DWORD WINAPI RuntimeMain(void*) {
    bool com=false;
    try {
        wchar_t imagePath[32768]{};GetModuleFileNameW(nullptr,imagePath,_countof(imagePath));
        if(_wcsicmp(std::filesystem::path(imagePath).filename().c_str(),L"dffnt.exe")!=0)return 0;
        auto dir=GameDirectory();OpenLog();
        Log(L"Bravery's Vision 0.1.2 Beta startup; process="+std::to_wstring(GetCurrentProcessId()));
        if(!ExecutableMatches(dir/L"dffnt.exe","22a01b595b550e54cc04566f28e2e616a32d26e4590335bda039bb3342cd02f4"))throw std::runtime_error("Unsupported game executable. Hooks were not installed.");
        if(!ExecutableMatches(dir/L"Accessibility/prism.dll","3b02d1d9b2d44066604be1a6acf751c8c3c7f109c19035646aab21542083b02f"))throw std::runtime_error("The expected x64 Prism DLL is missing or differs from the supplied version.");
        com=SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
        SpeechController speech([dir](){return std::make_unique<PrismBackend>(dir/L"Accessibility/prism.dll");},
            [](const auto& message){QueueLog(Utf8ToWide(message));});
        Log(L"PRISM_READY backend="+speech.Name());
        if(!InstallEngineHooks())throw std::runtime_error("Required game UI hooks could not initialize.");
        std::wstring startup=L"Bravery's Vision loaded. F11 repeats. Control Shift F11 reads the screen. Control F11 reads help. Control Alt F11 reads the last visible Briefing. Alt F11 stops speech. Alt Shift F11 toggles the target beacon.";
        Log(L"READY: Prism and native UI hooks verified");
        const auto beaconSettings=dir/L"Accessibility/beacon.ini";
        BeaconPlanner beacon;
        beacon.SetEnabled(GetPrivateProfileIntW(L"TargetBeacon",L"Enabled",1,beaconSettings.c_str())!=0);
        const auto climbSettings=dir/L"Accessibility/climb.ini";
        std::array<int,2> volumes{
            std::clamp(static_cast<int>(GetPrivateProfileIntW(L"TargetBeacon",L"Volume",40,beaconSettings.c_str())),0,100),
            std::clamp(static_cast<int>(GetPrivateProfileIntW(L"ClimbCue",L"Volume",40,climbSettings.c_str())),0,100)};
        std::unique_ptr<BeaconAudio> beaconAudio;
        std::wstring beaconFailure;
        auto initializeBeacon=[&]()->bool{
            try{
                if(!ExecutableMatches(dir/L"Accessibility/soft_oal.dll","3963b06e319180700be0bcc0d027336664bb3a4975876b4a5442f10746fab5b4"))throw std::runtime_error("The expected x64 OpenAL Soft library is missing or different");
                beaconAudio=std::make_unique<BeaconAudio>(dir/L"Accessibility/soft_oal.dll",volumes[0]);
                Log(L"BEACON_READY "+Utf8ToWide(beaconAudio->Description())+L" volume="+std::to_wstring(volumes[0]));
                beaconFailure.clear();
                return true;
            }catch(const std::exception& error){
                beaconAudio.reset();beacon.SetEnabled(false);Log(L"BEACON_ERROR "+Utf8ToWide(error.what()));
                beaconFailure=L"Target beacon unavailable. "+Utf8ToWide(error.what())+L". The speech reader remains available.";
                return false;
            }
        };
        if(beacon.Enabled())initializeBeacon();
        if(!beaconFailure.empty())startup+=L" "+beaconFailure;
        ClimbPlanner climb;
        climb.SetEnabled(GetPrivateProfileIntW(L"ClimbCue",L"Enabled",1,climbSettings.c_str())!=0);
        std::unique_ptr<ClimbAudio> climbAudio;
        bool climbErrorPending=false;bool climbWasAvailable=false;
        if(GetPrivateProfileIntW(L"ClimbCue",L"Enabled",1,climbSettings.c_str())!=0){
            try{
                const auto wave=dir/L"Accessibility/Sounds/el_interface_beep_09_hpx.wav";
                if(!ExecutableMatches(wave,"82db6e0d543b67edb67469fb21221ff8ee96a424a8a85876d3f5e576608212fe"))throw std::runtime_error("The supplied climb sound is missing or different");
                climbAudio=std::make_unique<ClimbAudio>(wave,volumes[1]);
                Log(L"CLIMB_READY native local wall-run eligibility; independent stereo WAV volume="+std::to_wstring(volumes[1]));
            }catch(const std::exception& error){
                climb.SetEnabled(false);Log(L"CLIMB_ERROR "+Utf8ToWide(error.what()));
                startup+=L" Climb cue unavailable. "+Utf8ToWide(error.what())+L". The speech reader remains available.";
            }
        }
        speech.Output(startup,GetTickCount64());
        bool beaconWasActive=false;
        bool beaconErrorPending=false;
        auto applyBeacon=[&](ULONGLONG now,bool foreground){
            if(!beaconAudio)return;
            try{
                const auto plan=beacon.Tick(now,foreground);beaconAudio->Apply(plan);
                if(plan.active!=beaconWasActive){Log(plan.active?L"BEACON_ACTIVE":L"BEACON_SILENT");beaconWasActive=plan.active;}
                if(plan.pulse)Log(L"BEACON_PULSE spatial="+std::to_wstring(plan.spatial)+L" x="+std::to_wstring(plan.x)+L" z="+std::to_wstring(plan.z)+L" period="+std::to_wstring(plan.periodMs));
                if(plan.nearNotice){
                    const auto message=L"Target near the radar centre. Beacon direction uncertain.";
                    Log(L"BEACON_NOTICE "+std::wstring(message));speech.Output(message,now,false);
                }
            }catch(const std::exception& error){
                beaconAudio.reset();beacon.SetEnabled(false);beaconWasActive=false;Log(L"BEACON_ERROR "+Utf8ToWide(error.what()));
                if(foreground)speech.Output(L"Target beacon stopped. "+Utf8ToWide(error.what())+L". The speech reader remains available.",now,false);
                else beaconErrorPending=true;
            }
        };
        auto applyClimb=[&](const std::optional<WallRunState>& state,ULONGLONG now,bool foreground){
            if(!climbAudio)return;
            try{
                const auto plan=climb.Update(state,now,foreground);climbAudio->Apply(plan);
                const bool available=state&&foreground&&WallRunAvailable(*state);
                if(available!=climbWasAvailable){
                    if(state)Log(L"CLIMB_STATE available="+std::to_wstring(available)+L" action="+std::to_wstring(state->action)+
                        L" option="+std::to_wstring(state->option)+L" actor="+std::to_wstring(state->actor)+L" frame="+std::to_wstring(state->actorFrame)+
                        L" cooldown="+std::to_wstring(state->cooldown)+L" restriction="+std::to_wstring(state->restriction)+
                        L" budget="+std::to_wstring(state->budget)+L" blocked="+std::to_wstring(state->blocked)+L" controlBlocked="+std::to_wstring(bool(state->flags&(1ull<<46))));
                    else Log(L"CLIMB_SILENT no current battle receipt");
                    climbWasAvailable=available;
                }
                if(plan.play)Log(L"CLIMB_PLAY one shot; action="+std::to_wstring(state->action)+L" frame="+std::to_wstring(state->actorFrame));
            }catch(const std::exception& error){
                climbAudio.reset();climb.SetEnabled(false);Log(L"CLIMB_ERROR "+Utf8ToWide(error.what()));
                if(foreground)speech.Output(L"Climb cue stopped after an audio error. The speech reader remains available.",now,false);
                else climbErrorPending=true;
            }
        };
        auto changeVolume=[&](const CueVolumeChange& change,std::wstring& notice) {
            const int row=change.row;
            const int next=std::clamp(volumes[row]+change.amount,0,100);
            if(next==volumes[row])return;
            const auto& path=row==0?beaconSettings:climbSettings;
            const auto section=row==0?L"TargetBeacon":L"ClimbCue";
            const auto value=std::to_wstring(next);
            if(!WritePrivateProfileStringW(section,L"Volume",value.c_str(),path.c_str())) {
                notice=std::wstring(CueVolumeLabels[row])+L" could not be saved.";
                Log(L"CUE_VOLUME_SAVE_ERROR "+notice);
                return;
            }
            volumes[row]=next;
            Log(L"CUE_VOLUME "+std::wstring(section)+L"="+value);
            try {
                if(row==0&&beaconAudio)beaconAudio->SetVolume(next);
                if(row==1&&climbAudio)climbAudio->SetVolume(next);
            }catch(const std::exception& error) {
                if(row==0){beaconAudio.reset();beacon.SetEnabled(false);}
                else{climbAudio.reset();climb.SetEnabled(false);}
                notice=std::wstring(CueVolumeLabels[row])+L" saved. The cue stopped after an output error.";
                Log(L"CUE_VOLUME_OUTPUT_ERROR "+Utf8ToWide(error.what()));
            }
        };
        Reader reader;BriefingHpHistory briefingHp;bool oldReaderKey=false;ULONGLONG lastDump=0,lastRead=0;std::uintptr_t lastScreen=0;
        HWND optionsGame=nullptr;
        bool optionsAway=false;
        bool illustrationOverrideHandled=false;
        auto revokePendingIllustrationSpeech=[&](){
            if(!illustrationOverrideHandled&&TutorialIllustrationOverrideObserved()) {
                speech.Stop();illustrationOverrideHandled=true;lastRead=0;
            }
        };
        for(;;) {
            Sleep(10);
            MSG message{};
            for(int pending=0;pending<16&&PeekMessageW(&message,nullptr,0,0,PM_REMOVE);++pending)
                DispatchMessageW(&message);
            FlushQueuedLogs();
            const auto foregroundWindow=ForegroundGameWindow();
            if(!foregroundWindow){
                HideCueOverlay();
                if(optionsGame&&!optionsAway){
                    Log(IsIconic(optionsGame)?L"OPTIONS_WINDOW minimized":L"OPTIONS_WINDOW lost focus");
                    optionsAway=true;
                }
                const auto now=GetTickCount64();applyBeacon(now,false);applyClimb(std::nullopt,now,false);oldReaderKey=false;lastRead=0;continue;
            }
            if(optionsAway){Log(L"OPTIONS_WINDOW focus restored");optionsAway=false;}
            auto now=GetTickCount64();
            auto cueFrame=TakeCueOptionsFrame();
            std::wstring volumeNotice;
            for(const auto& change:cueFrame.changes)changeVolume(change,volumeNotice);
            auto readScreen=[&](const NativeUiFrame& frame) {
                auto screen=BuildScreen(frame.panes,CurrentPresentation(),frame.dialog,&briefingHp);
                optionsGame=screen.optionsTab>=0?foregroundWindow:nullptr;
                const bool cueOptions=(screen.optionsTab==0||screen.optionsTab==9)&&cueFrame.owner&&cueFrame.owner==screen.id;
                SetCueOverlay(screen.optionsTab,cueOptions?cueFrame.row:-1,volumes);
                if(cueOptions)return CueOptionsScreen(cueFrame,volumes);
                return screen;
            };
            if(beaconErrorPending){speech.Output(L"Target beacon stopped after an audio error. The speech reader remains available.",now,false);beaconErrorPending=false;}
            if(climbErrorPending){speech.Output(L"Climb cue stopped after an audio error. The speech reader remains available.",now,false);climbErrorPending=false;}
            revokePendingIllustrationSpeech();
            if(now-lastRead>=80) {
                auto frame=VisibleFrame();auto screen=readScreen(frame);
                beacon.Update(screen.beacon,now);
                applyClimb(screen.wallRun,GetTickCount64(),true);
                if(screen.id!=lastScreen||now-lastDump>10000){DumpScreen(frame);lastDump=now;lastScreen=screen.id;}
                auto announcement=reader.Observe(screen,now);
                if(!announcement.empty()){Log(L"SPEAK: "+announcement);speech.Output(announcement,now);}
                lastRead=now;
            }
            if(!volumeNotice.empty())speech.Output(volumeNotice,now);
            // Ghidra DBF4F0 / D7E220 and the original binding table establish
            // that F11 has no game action and cannot be assigned in key config.
            // F1-F4 are battle chat even with modifiers; leave them to the game.
            const bool down=(GetAsyncKeyState(VK_F11)&0x8000)!=0;
            if(down&&!oldReaderKey) {
                const bool shift=(GetAsyncKeyState(VK_SHIFT)&0x8000)!=0,control=(GetAsyncKeyState(VK_CONTROL)&0x8000)!=0,
                    alt=(GetAsyncKeyState(VK_MENU)&0x8000)!=0;
                // Shift+F11 belongs to NVDA's speech-history add-on. Use the
                // unobstructed Control+Shift chord for the reader's full screen.
                const int command=ReaderCommandForKeys(shift,control,alt);
                if(command) {
                    if(command<0){speech.Stop();Log(L"COMMAND stop");}
                    else if(command==5){
                        const bool requested=!beacon.Enabled();beacon.SetEnabled(requested);
                        const bool failed=beacon.Enabled()&&!beaconAudio&&!initializeBeacon();
                        const auto enabled=beacon.Enabled();
                        auto message=enabled?L"Target beacon on.":L"Target beacon off.";
                        Log(L"COMMAND beacon "+std::wstring(enabled?L"on":L"off"));speech.Output(failed?beaconFailure:message,now);
                        if(!WritePrivateProfileStringW(L"TargetBeacon",L"Enabled",requested?L"1":L"0",beaconSettings.c_str()))Log(L"BEACON_SETTINGS could not save Enabled");
                    }
                    else {
                        revokePendingIllustrationSpeech();
                        if(TutorialIllustrationOverrideObserved()){
                            auto frame=VisibleFrame();reader.Observe(readScreen(frame),now);
                        }
                        auto text=command==4?reader.ReadLastBriefing():command==2?reader.ReadScreen():command==3?reader.ReadHelp():reader.Repeat();
                        if(text.empty())text=command==4?L"No visible Briefing has been captured in this game session.":command==3?L"No help text is currently displayed.":L"No readable UI text is currently displayed.";
                        Log(L"COMMAND "+std::to_wstring(command)+L": "+text);speech.Output(text,now);}
                }
            }
            oldReaderKey=down;
            applyBeacon(now,true);
            // Recovery may send a pending request, so it shares the same
            // foreground gate as automatic speech and reader hotkeys.
            revokePendingIllustrationSpeech();speech.Tick(now);
        }
    }catch(const std::exception& error){StartupError(Utf8ToWide(error.what()));}
    catch(...){StartupError(L"Unexpected accessibility startup failure.");}
    if(com)CoUninitialize();return 1;
}
}
