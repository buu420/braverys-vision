#include "core_gauge.h"
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace a11y;
static void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
static CoreGaugeResources resources(int team=0) {
    CoreGaugeResources r;r.team=team;r.stageCount=2;
    auto& t=r.fill;t.entries=100;t.entry=164;t.curve=200;t.keyArray=300;
    t.trackCount=8;t.keyCount=10;t.target=0;t.type=0x24;t.curveEnd=1960;
    const float frames[]{0,100,135,149,185,199,235,250,1500,1960};
    const float values[]{0,0,0,.3333f,.3333f,.6666f,.6666f,1,0,1};
    for(unsigned i=0;i<t.keyCount;++i)t.keys[i]={frames[i],values[i],values[i],2};
    for(unsigned i=0;i<2;++i) {
        auto& s=r.stages[i];s.node=400+i*100;s.property=420+i*100;s.handle=440+i*100;
        s.texture=i?"tp_gauge_01":"tp_gauge_mask";s.shaderMode=i?259:0;s.shaderAux=0;
        const float low=i?(team?.4f:.2f):0,high=i?(team?.6f:.4f):1;
        s.uv={0,low,1,low,0,high,1,high};s.y=i?.4f:0;s.scaleX=s.scaleY=1;
    }
    return r;
}
static int percent(CoreGaugeFrame before,CoreGaugeFrame after) {
    after.maskOffset=(after.frame-1500)/460;
    return AppliedCoreHealthPercent(before,after,resources(),resources());
}
static void frameTests() {
    const CoreGaugeFrame full{1500,1500,1960,0x3DAD},appliedFull{1500,1500,1960,0x3D85};
    require(percent(full,appliedFull)==100,"An applied full Core bar must read 100 percent");
    auto before=full,after=appliedFull;
    before.frame=after.frame=1730;
    require(percent(before,after)==50,"An applied half Core bar must read 50 percent");
    before.frame=after.frame=1960;
    require(percent(before,after)==0,"An applied empty Core bar must read zero percent");
    before.frame=after.frame=1503;
    require(percent(before,after)==99,"A bar fraction must round to the nearest displayed-fill percentage");
    require(percent({1730,1500,1960,0x28},{1730,1500,1960,0})==-1,
        "Cleared seek flags with every property category disabled must not report a fictitious half Core bar");
    for(const auto frame:{1499.f,1961.f,1500.5f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()}) {
        before=full;after=appliedFull;before.frame=after.frame=frame;
        require(percent(before,after)==-1,"Unproven or nonfinite seek frames must remain unavailable");
    }
    for(const auto flags:{0u,8u,0x20u,0x3D8Du,0x39ADu}) {
        before=full;before.flags=flags;
        require(percent(before,appliedFull)==-1,"An advancing, inactive or fill-disabled animation is not an applied Core seek");
    }
    for(const auto flags:{8u,0x20u,0x28u}) {
        after=appliedFull;after.flags|=flags;
        require(percent(full,after)==-1,"Unapplied native seek flags cannot authorize Core fill");
    }
    for(int variant=0;variant<5;++variant) {
        before=full;after=appliedFull;
        if(variant==0)after.frame=1501;
        if(variant==1)after.start=1499;
        if(variant==2)after.end=1961;
        if(variant==3)before.start=after.start=0;
        if(variant==4)before.end=after.end=1500;
        require(percent(before,after)==-1,"Changed or unresearched frame ranges cannot supply an old Core value");
    }
    for(float offset:{-1.f,.4f,std::numeric_limits<float>::quiet_NaN()}) {
        before={1730,1500,1960,0x3DAD};after={1730,1500,1960,0x3D85,offset};
        require(AppliedCoreHealthPercent(before,after,resources(),resources())==-1,
            "The applied mask translation must agree with the sought fill rather than retain an old full or partial bar");
    }
}
static void fillTests() {
    const CoreGaugeFrame before{1730,1500,1960,0x3DAD},after{1730,1500,1960,0x3D85,.5f};
    const auto applied=resources();
    require(AppliedCoreHealthPercent(before,after,applied,applied)==50,"A proven linear fill application must report its half bar");
    for(int variant=0;variant<15;++variant) {
        auto current=applied;auto& t=current.fill;
        if(variant==0)t.keyCount=0;
        if(variant==1)t.entries=0;
        if(variant==2)t.entry=0;
        if(variant==3)t.curve=0;
        if(variant==4)t.keyArray=0;
        if(variant==5)t.type=0x25;
        if(variant==6)t.target=1;
        if(variant==7)t.keys[8].interpolation=3;
        if(variant==8)t.keys[8].frame=1499;
        if(variant==9)t.keys[9].outgoing=.8f;
        if(variant==10)t.keys[7].frame=1740;
        if(variant==11)t.curveEnd=1800;
        if(variant==12)t.keyCount=17;
        if(variant==13)t.curve=201;
        if(variant==14)t.keyArray=301;
        require(AppliedCoreHealthPercent(before,after,applied,current)==-1,
            "Missing, empty, nonlinear or replaced fill tracks must revoke the percentage even after seek flags clear");
        require(!SameCoreGaugeResources(applied,current),"A changed fill binding must also revoke an already applied value at draw");
    }
    auto empty=applied;empty.fill.keyCount=0;
    require(AppliedCoreHealthPercent(before,after,empty,empty)==-1,"An empty track captured both before and after is still a no-op");
}
static void textureTests() {
    const auto applied=resources();
    const CoreGaugeFrame before{1730,1500,1960,0x3DAD},after{1730,1500,1960,0x3D85,.5f};
    require(SameCoreGaugeResources(applied,applied),"Current unchanged two-stage Core resources must remain readable");
    const auto red=resources(1);
    require(AppliedCoreHealthPercent(before,after,red,red)==50,"The demonstrated red texture crop must support enemy Core fill");
    for(int variant=0;variant<12;++variant) {
        auto current=applied;auto& s=current.stages[1];
        if(variant==0)s.node+=1;
        if(variant==1)s.property+=1;
        if(variant==2)s.handle+=1;
        if(variant==3)s.texture="replaced_bar";
        if(variant==4)current.stageCount=1;
        if(variant==5)current.stageCount=3;
        if(variant==6)s.shaderMode=0;
        if(variant==7)s.uv[1]=.1f;
        if(variant==8)s.scaleX=.8f;
        if(variant==9)s.rotation=1;
        if(variant==10)current.team=1;
        if(variant==11)current.stages[0].handle+=1;
        require(!SameCoreGaugeResources(applied,current),
            "A secondary-only replacement or unknown stage setup must revoke the applied percentage at draw");
        require(AppliedCoreHealthPercent(before,after,applied,current)==-1,
            "A changed texture stage must not accept a fresh fill application through an unchanged primary mask");
    }
}
int main(int argc,char** argv) {
    int failures=0;
    auto run=[&](const char* name,auto test) {
        if(argc>1&&std::string(argv[1])!=name)return;
        try{test();std::cout<<name<<" Core gauge checks passed\n";}
        catch(const std::exception& e){++failures;std::cerr<<name<<": "<<e.what()<<'\n';}
    };
    run("frames",frameTests);run("fill",fillTests);run("textures",textureTests);
    return failures?1:0;
}
