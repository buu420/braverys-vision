#include "beacon.h"
#include "reader_commands.h"
#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace a11y;
namespace {
void Require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
TargetBeaconCue Cue(float angle=0,float radius=1){return {100,200,angle,radius,radius>0.05f};}
}
int main(){
    int failed=0;
    auto test=[&](const char* name,const std::function<void()>& body){try{body();std::cout<<"PASS "<<name<<'\n';}catch(const std::exception& e){++failed;std::cerr<<"FAIL "<<name<<": "<<e.what()<<'\n';}};
    test("full circle camera bearings retain front and rear",[]{
        const float pi=3.14159265358979323846f;
        const float cases[][3]={{0,0,-1},{pi/2,1,0},{-pi/2,-1,0},{pi,0,1}};
        for(const auto& c:cases){BeaconPlanner p;p.Update(Cue(c[0]),100);const auto a=p.Tick(100,true);
            Require(a.active&&a.pulse&&a.spatial,"a current marker must start a spatial pulse");
            Require(std::fabs(a.x-c[1])<0.001&&std::fabs(a.z-c[2])<0.001,"bearing must map to listener-relative full circle");}
    });
    test("rate follows radius and camera updates cannot postpone pulse",[]{
        BeaconPlanner p;p.Update(Cue(),100);Require(p.Tick(100,true).periodMs==1500,"radar rim has slow 1.5 second period");
        for(std::uint64_t t=180;t<1600;t+=80){p.Update(Cue(0.2f),t);Require(!p.Tick(t,true).pulse,"position refresh must not replay immediately");}
        p.Update(Cue(),1600);Require(p.Tick(1600,true).pulse,"fresh positions must not reset pulse timing");
        p.Update(Cue(0,0.25f),1680);Require(p.Tick(1680,true).periodMs==488,"quarter radius must use interpolated rate");
        p.Update(Cue(0,0.02f),1760);Require(p.Tick(1760,true).periodMs==177,"near marker must use faster rate");
        p.Update(Cue(0,0),1800);Require(p.Tick(1800,true).pulse,"approaching may shorten the existing deadline");
    });
    test("menus focus loss expiry and disabling stop immediately",[]{
        for(int mode=0;mode<4;++mode){BeaconPlanner p;p.Update(Cue(),100);p.Tick(100,true);
            if(mode==0)p.Update(std::nullopt,120);if(mode==3)p.SetEnabled(false);
            auto a=p.Tick(mode==2?261:120,mode!=1);Require(!a.active&&!a.pulse,"unsafe or disabled cue must stop");
            if(mode==1){p.Update(Cue(),140);Require(p.Tick(140,true).pulse,"fresh foreground return must resume");}
            if(mode==3){p.SetEnabled(true);Require(p.Tick(140,true).pulse,"toggle on must resume with a current cue");}}
    });
    test("new target or radar owner starts promptly without catchup bursts",[]{
        BeaconPlanner p;p.Update(Cue(),100);p.Tick(100,true);
        auto cue=Cue();cue.target=201;p.Update(cue,180);Require(p.Tick(180,true).pulse,"target switch must start immediately");
        cue.owner=101;p.Update(cue,260);Require(p.Tick(260,true).pulse,"new radar layout must start immediately");
        p.Update(cue,10000);Require(p.Tick(10000,true).pulse&&!p.Tick(10001,true).pulse,"long gaps may play one pulse only");
    });
    test("foreground return cannot replay the pre-focus-loss cue",[]{
        BeaconPlanner p;p.Update(Cue(),100);p.Tick(100,true);p.Tick(110,false);
        Require(!p.Tick(120,true).active,"focus return must wait for a fresh battle observation");
        p.Update(Cue(),140);Require(p.Tick(140,true).pulse,"fresh battle may resume promptly");
    });
    test("near centre is non directional with bounded notice",[]{
        BeaconPlanner p;p.Update(Cue(2,0.02f),100);auto a=p.Tick(100,true);
        Require(a.active&&a.pulse&&!a.spatial&&a.nearNotice,"overlap must announce uncertainty and suppress false heading");
        p.Update(Cue(-2,0.02f),180);Require(!p.Tick(180,true).nearNotice,"near marker jitter must not repeat the notice");
        p.Update(Cue(0,0.3f),260);p.Tick(260,true);p.Update(Cue(0,0.03f),340);
        Require(!p.Tick(340,true).nearNotice,"threshold oscillation must respect notice cooldown");
        p.Update(Cue(0,0.06f),5200);p.Tick(5200,true);p.Update(Cue(0,0.04f),5280);
        Require(!p.Tick(5280,true).nearNotice,"uncertainty notice must not repeat in a close fight");
    });
    test("short marker gaps and missing card selection preserve rhythm",[]{
        BeaconPlanner p;auto cue=Cue();cue.selectedCard=300;p.Update(cue,100);p.Tick(100,true);
        p.Update(std::nullopt,180);Require(!p.Tick(180,true).active,"missing marker must still stop immediately");
        p.Update(cue,260);Require(!p.Tick(260,true).pulse,"short gap must not accelerate far-target beeps");
        cue.selectedCard=0;p.Update(cue,340);Require(!p.Tick(340,true).pulse,"unreadable portrait must not change marker identity");
        cue.selectedCard=300;p.Update(cue,420);Require(!p.Tick(420,true).pulse,"returning same portrait must not replay pulse");
        cue.selectedCard=301;p.Update(cue,500);Require(p.Tick(500,true).pulse,"real portrait switch must start promptly");
    });
    test("malformed cues never reach audio",[]{
        for(int mode=0;mode<5;++mode){auto cue=Cue();if(mode==0)cue.owner=0;if(mode==1)cue.target=0;
            if(mode==2)cue.azimuth=std::numeric_limits<float>::quiet_NaN();if(mode==3)cue.radialFraction=-1;
            if(mode==4)cue.radialFraction=std::numeric_limits<float>::infinity();BeaconPlanner p;p.Update(cue,100);
            Require(!p.Tick(100,true).active,"invalid receipt geometry must remain silent");}
    });
    test("beep preserves Cyber Sleuth duration ramps and frequency",[]{
        auto pcm=MakeCyberSleuthBeep();Require(pcm.size()==3528,"beep must be 80 milliseconds at 44100 Hz");
        Require(pcm.front()==0&&std::abs(pcm.back())<100,"8 millisecond release must prevent end clicks");
        double at800=0,at600=0,peak=0;
        for(std::size_t i=0;i<pcm.size();++i){at800+=pcm[i]*std::sin(5026.5439453125*static_cast<double>(i)/44100.0);
            at600+=pcm[i]*std::sin(2*3.14159265358979323846*600*static_cast<double>(i)/44100.0);peak=std::max(peak,std::fabs(static_cast<double>(pcm[i])));}
        Require(at800>10*std::fabs(at600)&&peak>30000&&peak<=32000,"pulse must preserve native 800 Hz sine without clipping");
        Require(std::abs(pcm[50])<5000,"native linear attack must remain audible without a click");
    });
    test("beacon toggle does not occupy other reader chords",[]{
        Require(ReaderCommandForKeys(true,false,true)==5,"Alt Shift F11 must toggle beacon");
        Require(ReaderCommandForKeys(true,false,false)==0&&ReaderCommandForKeys(true,true,true)==0,"reserved Shift chords must remain free");
        Require(ReaderCommandForKeys(false,false,true)==-1&&ReaderCommandForKeys(false,true,true)==4&&ReaderCommandForKeys(true,true,false)==2,"stop history and overview must remain distinct");
    });
    return failed?1:0;
}
