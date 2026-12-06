#include "beacon_audio.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace a11y;
namespace {
void Require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
std::vector<std::int16_t> Sound(const std::filesystem::path& library,float x,float z,bool spatial=true){
    BeaconAudio audio(library,40,true);Require(audio.HrtfActive(),"real OpenAL loopback must enable HRTF");
    std::cout<<audio.Description()<<'\n';BeaconPlan p;p.active=true;p.pulse=true;p.spatial=spatial;p.x=x;p.z=z;
    audio.Apply(p);auto pcm=audio.Render(8820);
    Require(pcm.size()==17640,"loopback must render 200 milliseconds of stereo");
    return pcm;
}
double Energy(const std::vector<std::int16_t>& pcm,int channel){double e=0;for(std::size_t i=channel;i<pcm.size();i+=2)e+=static_cast<double>(pcm[i])*pcm[i];return e;}
std::size_t Onset(const std::vector<std::int16_t>& pcm,int channel){for(std::size_t i=channel;i<pcm.size();i+=2)if(std::abs(pcm[i])>50)return i/2;return pcm.size();}
}
int wmain(int argc,wchar_t** argv){
    if(argc!=2)return 2;
    try{
        const auto front=Sound(argv[1],0,-1),left=Sound(argv[1],-1,0),right=Sound(argv[1],1,0),rear=Sound(argv[1],0,1),near=Sound(argv[1],0,-1,false);
        Require(Energy(front,0)>1000000&&Energy(front,1)>1000000,"front must contain audible rendered pulse");
        Require(Energy(left,0)>1.05*Energy(left,1)&&Energy(right,1)>1.05*Energy(right,0),"left and right bearings must match the corresponding ear");
        Require(Onset(left,0)<Onset(left,1)&&Onset(right,1)<Onset(right,0),"HRTF must preserve interaural delays beyond simple panning");
        double diff=0;for(std::size_t i=0;i<front.size();++i){auto d=static_cast<double>(front[i])-rear[i];diff+=d*d;}
        Require(diff>0.01*(Energy(front,0)+Energy(front,1)),"front and rear must have different HRTF filters");
        Require(std::fabs(Energy(near,0)-Energy(near,1))<0.01*Energy(near,0),"uncertain near cue must not invent a left or right bearing");
        BeaconAudio stopped(argv[1],40,true);BeaconPlan p;p.active=true;p.pulse=true;p.spatial=true;stopped.Apply(p);stopped.Render(441);stopped.Stop();
        auto silent=stopped.Render(8820);double tail=0;for(std::size_t i=4410;i<silent.size();++i)tail+=static_cast<double>(silent[i])*silent[i];
        int peak=0;for(std::size_t i=4410;i<silent.size();++i)peak=std::max(peak,std::abs(static_cast<int>(silent[i])));
        std::cout<<"Stopped tail energy="<<tail<<" peak="<<peak<<'\n';
        // OpenAL's default PCM16 output has one-bit dither, including silence.
        Require(peak<=1,"menu or focus stop must leave only quantization dither, without queued beeps");
        stopped.SetVolume(0);
        stopped.Apply(p);
        const auto muted=stopped.Render(8820);
        Require(Energy(muted,0)<8820,"zero gain must mute a new beacon pulse");
        stopped.SetVolume(80);
        stopped.Apply(p);
        const auto restored=stopped.Render(8820);
        Require(Energy(restored,0)>Energy(front,0)*3.5,"raising volume must restore and amplify the next pulse");
        std::cout<<"PASS real HRTF front/rear, ear energy/delay, near uncertainty and stop\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
