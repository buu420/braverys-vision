#include "beacon.h"
#include <algorithm>
#include <cmath>
namespace a11y {
void BeaconPlanner::Update(const std::optional<TargetBeaconCue>& cue,std::uint64_t now){
    if(cue){
        if(cue->owner!=lastOwner_||cue->target!=lastMarker_){restart_=true;lastCard_=0;}
        if(cue->selectedCard&&lastCard_&&cue->selectedCard!=lastCard_)restart_=true;
        lastOwner_=cue->owner;lastMarker_=cue->target;
        if(cue->selectedCard)lastCard_=cue->selectedCard;
    }
    cue_=cue;updated_=now;
}
BeaconPlan BeaconPlanner::Tick(std::uint64_t now,bool foreground){
    BeaconPlan plan;
    if(!foreground){cue_.reset();restart_=true;hasPulse_=false;} // Require a fresh accepted screen after return.
    if(!enabled_||!foreground||!cue_||now<updated_||now-updated_>160||!cue_->owner||!cue_->target||
       !std::isfinite(cue_->azimuth)||!std::isfinite(cue_->radialFraction)||cue_->radialFraction<0||cue_->radialFraction>1.1f){
        return plan;
    }
    plan.active=true;
    plan.periodMs=static_cast<std::uint32_t>(std::lround(150+1350*std::clamp(cue_->radialFraction,0.0f,1.0f)));
    plan.spatial=cue_->directionKnown&&cue_->radialFraction>0.05f;
    if(plan.spatial){plan.x=std::sin(cue_->azimuth);plan.z=-std::cos(cue_->azimuth);}
    else if(!nearNoticed_){
        // One automatic notice per game session. Manual radar help stays current.
        plan.nearNotice=true;nearNoticed_=true;
    }
    // Refreshing the drawn position cannot restart this clock. Approach changes
    // the next deadline; long stalls play one pulse, never a catch-up queue.
    plan.pulse=(!hasPulse_||restart_||now<lastPulse_||now-lastPulse_>=plan.periodMs)&&
        (!hasPulse_||now<lastPulse_||now-lastPulse_>=80);
    if(plan.pulse){lastPulse_=now;hasPulse_=true;restart_=false;}
    return plan;
}
void BeaconPlanner::SetEnabled(bool enabled){if(enabled_!=enabled)restart_=true;if(!enabled)hasPulse_=false;enabled_=enabled;}
std::vector<std::int16_t> MakeCyberSleuthBeep(){
    // CyberSleuthAccessibility callback 1800c7e10: 800 Hz, 80 ms at 44100 Hz,
    // with a linear 10 percent attack/release. Gain is applied by the host.
    std::vector<std::int16_t> pcm(3528);
    for(std::size_t i=0;i<pcm.size();++i){
        const auto t=static_cast<double>(i)/pcm.size();
        const auto envelope=std::min({1.0,t/0.1,(1.0-t)/0.1});
        pcm[i]=static_cast<std::int16_t>(std::lround(std::sin(5026.5439453125*static_cast<double>(i)/44100.0)*32000*envelope));
    }
    return pcm;
}
}
