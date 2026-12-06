#include "climb_audio.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <iostream>
#include <stdexcept>
using namespace a11y;
void Require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int wmain(int argc,wchar_t** argv){
    if(argc!=2)return 2;
    try{
        // Use the real default Windows output at zero gain for an unobtrusive
        // host smoke test. Live listening is a separate deployment check.
        ClimbAudio audio(argv[1],0);
        audio.Apply({true,true});Require(audio.Playing(),"the one-shot buffer must enter playback");
        audio.Apply({true,false});Require(audio.Playing(),"no new opportunity must not restart or stop playback");
        audio.Stop();Require(!audio.Playing(),"Pause/menu/focus stop must flush the buffer");
        audio.SetVolume(85);
        audio.SetVolume(0);
        audio.Apply({true,true});Sleep(600);
        Require(!audio.Playing(),"the supplied 209 ms WAV must finish without looping");
        audio.Apply({true,true});audio.Apply({false,false});Require(!audio.Playing(),"inactive plan must stop immediately");
        std::cout<<"PASS independent real Windows one-shot output and stop\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
