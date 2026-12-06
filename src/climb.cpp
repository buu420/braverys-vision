#include "climb.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>
#include <stdexcept>
namespace a11y {
namespace {
bool Valid(const WallRunState& s){
    return s.battle&&s.player&&s.actor&&s.localIndex>=0&&s.localIndex<6&&s.actorFrame>=0&&
        (s.option==-1||s.option==0||s.option==3)&&s.action>=0&&s.action<64&&
        std::isfinite(s.cooldown)&&std::isfinite(s.restriction);
}
bool Controllable(const WallRunState& s){
    if(s.blocked||s.restriction>0||(s.flags&(1ull<<46)))return false;
    switch(s.action){
        case 0:case 1:case 19:case 20:case 32:return true; // idle/walk, jump, air idle/dash, ground dash
        // The cache is computed before button dispatch. Do not infer Jump
        // cancellation from an attack, guard, flinch, or special-action name.
        default:return false;
    }
}
}
bool WallRunAvailable(const WallRunState& s){return Valid(s)&&Controllable(s)&&s.option==0&&s.cooldown<=0&&s.budget>0;}
ClimbPlan ClimbPlanner::Update(const std::optional<WallRunState>& state,std::uint64_t now,bool foreground){
    // Missing UI, Pause, or focus loss cannot prove that the player left a
    // surface. Preserve the consumed opportunity and require fresh evidence.
    if(!enabled_||!foreground||!state||!Valid(*state)||!state->observedAt||now<state->observedAt||now-state->observedAt>120){
        unavailableSince_=0;return {};
    }
    const auto& s=*state;
    if(battle_!=s.battle||actor_!=s.actor||radar_!=s.radar||layout_!=s.layout){
        battle_=s.battle;actor_=s.actor;radar_=s.radar;layout_=s.layout;consumed_=false;unavailableSince_=0;
    }
    if(!WallRunAvailable(s)){
        if(!unavailableSince_)unavailableSince_=now;
        if(now>=unavailableSince_&&now-unavailableSince_>=400)consumed_=false;
        // A short native cache gap must not chop the 209 ms sound. Starting
        // a climb or losing control stops it immediately instead.
        return {Controllable(s),false};
    }
    unavailableSince_=0;
    if(consumed_)return {true,false};
    consumed_=true;return {true,true};
}
PcmWave ReadClimbWave(const std::filesystem::path& path){
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    const auto size=file.tellg();
    if(!file||size<44||size>2*1024*1024)throw std::runtime_error("Climb WAV is missing or has an invalid size");
    std::vector<unsigned char> bytes(static_cast<std::size_t>(size));file.seekg(0);
    if(!file.read(reinterpret_cast<char*>(bytes.data()),size))throw std::runtime_error("Climb WAV could not be read");
    auto word=[&](std::size_t i){return static_cast<std::uint16_t>(bytes[i]|(bytes[i+1]<<8));};
    auto dword=[&](std::size_t i){return static_cast<std::uint32_t>(word(i))|(static_cast<std::uint32_t>(word(i+2))<<16);};
    auto tag=[&](std::size_t i,const char* value){return std::equal(bytes.begin()+i,bytes.begin()+i+4,value);};
    if(!tag(0,"RIFF")||!tag(8,"WAVE")||static_cast<std::uint64_t>(dword(4))+8!=bytes.size())throw std::runtime_error("Climb WAV has an invalid RIFF header");
    PcmWave pcm;bool format=false,data=false;std::size_t dataAt=0,dataSize=0;
    for(std::size_t at=12;at<bytes.size();){
        if(bytes.size()-at<8)throw std::runtime_error("Climb WAV has a truncated chunk header");
        const auto count=static_cast<std::size_t>(dword(at+4));
        if(count>bytes.size()-at-8)throw std::runtime_error("Climb WAV has a truncated chunk");
        if(tag(at,"fmt ")){
            if(format||count<16||word(at+8)!=1||word(at+22)!=16)throw std::runtime_error("Climb WAV must contain one PCM16 format");
            pcm.channels=word(at+10);pcm.rate=dword(at+12);
            if(pcm.channels<1||pcm.channels>2||pcm.rate<8000||pcm.rate>96000||word(at+20)!=pcm.channels*2||
                dword(at+16)!=pcm.rate*pcm.channels*2)throw std::runtime_error("Climb WAV has an unsupported PCM format");
            format=true;
        }else if(tag(at,"data")){
            if(data||!count)throw std::runtime_error("Climb WAV must contain one nonempty data chunk");
            data=true;dataAt=at+8;dataSize=count;
        }
        const auto next=at+8+count+(count&1);
        if(next>bytes.size())throw std::runtime_error("Climb WAV is missing chunk padding");
        at=next;
    }
    if(!format||!data||dataSize%(pcm.channels*2)||dataSize>pcm.rate*pcm.channels*2*4)throw std::runtime_error("Climb WAV has invalid audio data");
    pcm.samples.reserve(dataSize/2);
    for(std::size_t i=0;i<dataSize;i+=2)pcm.samples.push_back(static_cast<std::int16_t>(word(dataAt+i)));
    return pcm;
}
}
