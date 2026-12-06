#pragma once
#include <array>
#include <cstdint>
#include <string>
namespace a11y {
// Before/after FE5700 application, captured before FA5210 advances the clock.
struct CoreGaugeFrame {
    float frame=-1,start=-1,end=-1;
    std::uint32_t flags=0;
    float maskOffset=-1;
};
struct CoreGaugeKey {
    float frame=-1,incoming=-1,outgoing=-1;
    std::uint8_t interpolation=0;
};
struct CoreGaugeFillTrack {
    std::uintptr_t entries=0,entry=0,curve=0,keyArray=0;
    unsigned trackCount=0,keyCount=0,target=UINT32_MAX;
    int type=-1;
    float curveEnd=-1;
    std::array<CoreGaugeKey,16> keys{};
};
struct CoreGaugeTextureStage {
    std::uintptr_t node=0,property=0,handle=0;
    std::string texture;
    unsigned shaderMode=UINT32_MAX,shaderAux=UINT32_MAX;
    std::array<float,8> uv{};
    float y=0,rotation=0,scaleX=0,scaleY=0;
};
struct CoreGaugeResources {
    int team=-1;
    unsigned stageCount=0;
    CoreGaugeFillTrack fill;
    std::array<CoreGaugeTextureStage,2> stages{};
};
bool KnownCoreGaugeResources(const CoreGaugeResources& resources);
bool SameCoreGaugeResources(const CoreGaugeResources& applied,const CoreGaugeResources& current);
int AppliedCoreHealthPercent(const CoreGaugeFrame& before,const CoreGaugeFrame& after,
    const CoreGaugeResources& applied,const CoreGaugeResources& current);
}
