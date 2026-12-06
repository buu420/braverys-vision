#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>
namespace a11y {
struct NativePane;
struct TutorialImageStage {
    std::array<float,8> uv{};
    float x=0,y=0,rotation=0,sx=0,sy=0;
    int shaderParameterA=-1,shaderParameterB=-1;
    bool textureVerified=false;
    std::uint64_t samplerKey=UINT64_MAX;
};
struct TutorialImageGeometry {
    bool propertiesVerified=false,opaqueHierarchy=false;
    bool samplerOverrideSeen=false;
    int stageCount=-1,width=-1,height=-1;
    std::array<TutorialImageStage,2> stages{};
};
bool WholeTutorialImage(const TutorialImageGeometry& geometry);
std::wstring DescribeTutorialIllustration(const std::string& boundTexture,int tutorialKind=1);
void WithholdTutorialIllustrations(std::vector<NativePane>& panes,bool overrideSeen);
}
