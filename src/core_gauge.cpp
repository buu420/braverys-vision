#include "core_gauge.h"
#include <cmath>
namespace a11y {
bool KnownCoreGaugeResources(const CoreGaugeResources& r) {
    const auto& t=r.fill;
    if(r.team<0||r.team>1||r.stageCount!=2||!t.entries||!t.entry||!t.curve||!t.keyArray||
        t.trackCount!=8||(t.keyCount!=9&&t.keyCount!=10)||t.target!=0||t.type!=0x24||t.curveEnd!=1960||
        t.entry<t.entries||(t.entry-t.entries)%16||(t.entry-t.entries)/16>=t.trackCount)return false;
    for(unsigned i=0;i<t.keyCount;++i) {
        const auto& key=t.keys[i];
        if(!std::isfinite(key.frame)||!std::isfinite(key.incoming)||!std::isfinite(key.outgoing)||
            (i&&key.frame<=t.keys[i-1].frame))return false;
    }
    const auto& start=t.keys[t.keyCount-2];const auto& end=t.keys[t.keyCount-1];
    // FC2A50 mode2 interpolates linearly. A nonempty track alone cannot prove
    // that the sought frame corresponds to this displayed mask translation.
    if(start.frame!=1500||start.incoming!=0||start.outgoing!=0||start.interpolation!=2||
        end.frame!=1960||end.incoming!=1||end.outgoing!=1)return false;
    for(unsigned i=0;i<2;++i) {
        const auto& s=r.stages[i];const float low=i?(r.team?.4f:.2f):0,high=i?(r.team?.6f:.4f):1;
        const std::array<float,8> uv{0,low,1,low,0,high,1,high};
        if(!s.node||!s.property||!s.handle||s.texture!=(i?"tp_gauge_01":"tp_gauge_mask")||
            s.shaderMode!=(i?259u:0u)||s.shaderAux!=0||s.uv!=uv||s.y!=(i?.4f:0)||
            s.rotation!=0||s.scaleX!=1||s.scaleY!=1)return false;
    }
    return true;
}
bool SameCoreGaugeResources(const CoreGaugeResources& a,const CoreGaugeResources& b) {
    if(!KnownCoreGaugeResources(a)||!KnownCoreGaugeResources(b)||a.team!=b.team||a.stageCount!=b.stageCount)return false;
    const auto& x=a.fill;const auto& y=b.fill;
    if(x.entries!=y.entries||x.entry!=y.entry||x.curve!=y.curve||x.keyArray!=y.keyArray||
        x.trackCount!=y.trackCount||x.keyCount!=y.keyCount||x.target!=y.target||x.type!=y.type||x.curveEnd!=y.curveEnd)return false;
    for(unsigned i=0;i<x.keyCount;++i) {
        const auto& p=x.keys[i];const auto& q=y.keys[i];
        if(p.frame!=q.frame||p.incoming!=q.incoming||p.outgoing!=q.outgoing||p.interpolation!=q.interpolation)return false;
    }
    for(unsigned i=0;i<2;++i) {
        const auto& p=a.stages[i];const auto& q=b.stages[i];
        if(p.node!=q.node||p.property!=q.property||p.handle!=q.handle||p.texture!=q.texture||
            p.shaderMode!=q.shaderMode||p.shaderAux!=q.shaderAux||p.uv!=q.uv||p.y!=q.y||
            p.rotation!=q.rotation||p.scaleX!=q.scaleX||p.scaleY!=q.scaleY)return false;
    }
    return true;
}
int AppliedCoreHealthPercent(const CoreGaugeFrame& before,const CoreGaugeFrame& after,
    const CoreGaugeResources& applied,const CoreGaugeResources& current) {
    // The writer seeks whole frames in this researched Core-fill animation.
    // Pending advancement lacks bit20; it must not authorize a seek receipt.
    if(!SameCoreGaugeResources(applied,current)||(before.flags&0x428)!=0x428||(after.flags&0x428)!=0x400||
        before.start!=1500||before.end!=1960||after.start!=before.start||after.end!=before.end||
        !std::isfinite(before.frame)||after.frame!=before.frame||std::floor(before.frame)!=before.frame||
        before.frame<before.start||before.frame>before.end||!std::isfinite(after.maskOffset)||
        std::fabs(after.maskOffset-(before.frame-before.start)/(before.end-before.start))>.00001f)return -1;
    return static_cast<int>(std::lround(100.0*(before.end-before.frame)/(before.end-before.start)));
}
}
