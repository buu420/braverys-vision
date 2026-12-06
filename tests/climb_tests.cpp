#include "climb.h"
#include <cmath>
#include <functional>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace a11y;
namespace {
void Require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
WallRunState Ready(std::uint64_t now=100){
    // Live Dashing practice: before Jump, frame103563, option0/action0,
    // dash resource1375, no native restriction/cooldown. No started event.
    return {10,20,30,0,103563,0,0,1375,0,0,0,0,now};
}
}
int wmain(int argc,wchar_t** argv){
    if(argc!=2)return 2;int failed=0;
    auto test=[&](const char* name,const std::function<void()>& body){try{body();std::cout<<"PASS "<<name<<'\n';}catch(const std::exception& e){++failed;std::cerr<<"FAIL "<<name<<": "<<e.what()<<'\n';}};
    test("live pre-input walking and dash availability",[]{
        auto s=Ready();Require(WallRunAvailable(s),"walking into the tree must cue before Jump");
        s.action=32;Require(WallRunAvailable(s),"Dash-only tree contact remains an opportunity, not an already started climb");
    });
    test("one play while contact cache briefly clears",[]{
        ClimbPlanner p;Require(p.Update(Ready(),100,true).play,"first opportunity must play");
        Require(!p.Update(Ready(180),180,true).play,"held opportunity must not repeat");
        auto s=Ready(260);s.option=-1;p.Update(s,260,true);
        Require(!p.Update(Ready(340),340,true).play,"every-other-frame cache/contact jitter must not replay");
        p.Update(std::nullopt,420,true);
        Require(!p.Update(Ready(500),500,true).play,"a missing draw receipt is not proof of leaving the surface");
    });
    test("rearm only after confirmed departure or new actor",[]{
        ClimbPlanner p;p.Update(Ready(),100,true);auto s=Ready(180);s.option=-1;p.Update(s,180,true);
        s.observedAt=660;p.Update(s,660,true);Require(p.Update(Ready(740),740,true).play,"leave surface for 400 ms then return must cue again");
        s=Ready(820);s.actor=31;Require(p.Update(s,820,true).play,"a replacement local character must receive its own opportunity");
    });
    test("climb started excludes even the old available cache",[]{
        for(int action:{13,14,15,2,3,4,5,22,23,26,27,29,30,33}){
            auto s=Ready();s.action=action;Require(!WallRunAvailable(s),"climbing or uncontrolled/damage actions cannot prompt Jump");
        }
        ClimbPlanner p;p.Update(Ready(),100,true);auto s=Ready(180);s.action=13;s.actorFrame=110249;s.budget=1371;
        Require(!p.Update(s,180,true).active,"live RUNWALL must stop the cue even with option0");
    });
    test("movement cue does not guess attack guard or special cancel availability",[]{
        for(int action:{21,24,25,28,31,34,35,36,43,48,63}){
            auto s=Ready();s.action=action;Require(!WallRunAvailable(s),"an unverified action cancel must not prompt climbing");
        }
        for(int action:{0,1,19,20,32}){auto s=Ready();s.action=action;Require(WallRunAvailable(s),"native ordinary movement with a ready wall cache must remain available");}
    });
    test("native restrictions depleted gauge and malformed fields",[]{
        for(int mode=0;mode<12;++mode){auto s=Ready();
            if(mode==0)s.cooldown=1;if(mode==1)s.restriction=30;if(mode==2)s.blocked=1;
            if(mode==3)s.budget=0;if(mode==4)s.flags=1ull<<46;if(mode==5)s.localIndex=6;
            if(mode==6)s.actor=0;if(mode==7)s.option=3;if(mode==8)s.action=-1;
            if(mode==9)s.cooldown=std::numeric_limits<float>::quiet_NaN();
            if(mode==10)s.restriction=std::numeric_limits<float>::infinity();if(mode==11)s.actorFrame=-1;
            Require(!WallRunAvailable(s),"invalid/unavailable local state must remain silent");}
    });
    test("native countdown overshoot remains ready and rearms",[]{
        auto s=Ready();s.cooldown=-0.8f;s.restriction=-0.5f;
        Require(WallRunAvailable(s),"native timers at or below zero must permit the next wall run");
        ClimbPlanner p;Require(p.Update(s,100,true).play,"negative resting timers must not silence the cue");
        s.option=-1;s.budget=-1;
        for(std::uint64_t t=180;t<=660;t+=80){s.observedAt=t;p.Update(s,t,true);}
        s.option=0;s.budget=1375;s.observedAt=740;
        Require(p.Update(s,740,true).play,"depleted/overshot native resource is unavailable rather than an invalid read and must allow rearming");
    });
    test("pause menus focus and stale receipt cannot replay opportunity",[]{
        ClimbPlanner p;p.Update(Ready(),100,true);
        Require(!p.Update(Ready(180),180,false).active,"focus loss must stop audio");
        Require(!p.Update(std::nullopt,900,true).active,"menus must stop audio");
        Require(!p.Update(Ready(),1000,true).active,"expired receipt must not resume");
        Require(!p.Update(Ready(1080),1080,true).play,"return to same opportunity must not repeat");
        p.SetEnabled(false);Require(!p.Update(Ready(1160),1160,true).active,"settings disable must stop");
    });
    test("a new battle layout rearms even when actor memory is reused",[]{
        ClimbPlanner p;auto s=Ready();s.radar=500;s.layout=600;p.Update(s,100,true);
        p.Update(std::nullopt,500,true);s.observedAt=900;s.layout=601;
        Require(p.Update(s,900,true).play,"a new native battle layout must not inherit the previous surface's consumed cue");
    });
    test("supplied stereo file skips metadata and keeps actual duration",[&]{
        const auto pcm=ReadClimbWave(argv[1]);Require(pcm.rate==44100&&pcm.channels==2,"must retain supplied stereo format");
        Require(pcm.samples.size()==18432,"large RIFF metadata must not be mistaken for audio samples");
        int peak=0;for(auto v:pcm.samples)peak=std::max(peak,std::abs(static_cast<int>(v)));
        Require(peak>1000,"original supplied sound must contain audio");
    });
    test("malformed chunk lengths and compressed format are rejected",[&]{
        std::ifstream input(argv[1],std::ios::binary);
        const std::vector<char> original((std::istreambuf_iterator<char>(input)),{});
        const auto temporary=std::filesystem::current_path()/"climb-malformed-test.wav";
        for(int mode=0;mode<4;++mode){auto bytes=original;
            if(mode==0)bytes[4]=0;if(mode==1)bytes[20]=3;
            if(mode==2)for(int i=0;i<4;++i)bytes[16+i]=static_cast<char>(0xff);
            if(mode==3)bytes[40]=1; // data chunk no longer aligned to stereo frames
            {std::ofstream output(temporary,std::ios::binary);output.write(bytes.data(),bytes.size());}
            bool rejected=false;try{ReadClimbWave(temporary);}catch(const std::exception&){rejected=true;}
            std::filesystem::remove(temporary);Require(rejected,"malformed audio must not reach the playback host");
        }
    });
    return failed?1:0;
}
