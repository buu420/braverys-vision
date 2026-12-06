#include "illustration.h"
#include "pane.h"
namespace a11y {
void WithholdTutorialIllustrations(std::vector<NativePane>& panes,bool overrideSeen) {
    if(overrideSeen)for(auto& pane:panes)pane.tutorialIllustrationTexture.clear();
}
bool WholeTutorialImage(const TutorialImageGeometry& geometry) {
    // Complete pictures compared in the native 1216x688 and 405x229 panes.
    // Pane size follows the presentation; it is not the source PNG size.
    const bool comparedSize=(geometry.width==1216&&geometry.height==688)||
        (geometry.width==405&&geometry.height==229);
    if(!geometry.propertiesVerified||!geometry.opaqueHierarchy||geometry.samplerOverrideSeen||geometry.stageCount!=2||
        !comparedSize)return false;
    const std::array<float,8> maskUV={0,0,2,0,0,1,2,1},imageUV={0,0,1,0,0,1,1,1};
    if(geometry.stages[0].uv!=maskUV||geometry.stages[1].uv!=imageUV)return false;
    for(const auto& stage:geometry.stages) {
        if(stage.x!=0||stage.y!=0||stage.rotation!=0||stage.sx!=1||stage.sy!=1)return false;
        // DE6150 maps address codes 0/1/2/3 to WRAP/CLAMP/MIRROR/BORDER.
        // The actual key is on the resolved texture, not the shader bytes.
        // The mask spans U0..2, so BORDER U can remove the right half.
        if(!stage.textureVerified||stage.samplerKey==UINT64_MAX||
            (stage.samplerKey&3)==3||((stage.samplerKey>>2)&3)==3)return false;
    }
    return geometry.stages[0].shaderParameterA==0&&geometry.stages[0].shaderParameterB==0&&
        geometry.stages[1].shaderParameterA==2&&geometry.stages[1].shaderParameterB==1;
}
std::wstring DescribeTutorialIllustration(const std::string& boundTexture,int tutorialKind) {
    if(tutorialKind==0) {
        // These actual stage-1 keys were independently compared on Core's
        // four visible pages. Select no image from a private lesson/page ID.
        if(boundTexture=="img_ingame_cs_STEAM_18_01"||boundTexture=="img_ingame_cs_STEAM_18_04")
            return L"Illustration. An armored knight with a horned helmet and white cape leaps to strike a large glowing red crystal. A bright curved slash crosses the crystal, with red fragments and sparks around it.";
        if(boundTexture=="img_ingame_cs_STEAM_18_03")
            return L"Illustration. An armored knight strikes the large red crystal. A glowing faceted barrier surrounds the crystal, inside a red dome with a hexagonal pattern. A second figure stands to the left, with orange projectiles nearby.";
        return {};
    }
    if(tutorialKind!=1)return {};
    // Literal descriptions of the two public images independently compared
    // with the live page and its current stage-1 texture. No hidden topic IDs.
    if(boundTexture=="img_outgame_CS_STEAM_00_00")
        return L"Illustration. Story Mode map with connected hexagonal panels. The cutscene panel reads Before the Dawn: The world is thrown into conflict once more. The lower-left memoria counter shows 1. The pictured footer shows Confirm, Return and Display Map.";
    if(boundTexture=="img_outgame_CS_STEAM_00_01")
        return L"Illustration. Dimmed Story Mode map. A magenta outline marks the lower-left memoria counter. An arrow points to an enlarged copy of the counter, showing a glowing icon and 1. The cutscene panel reads Before the Dawn: The world is thrown into conflict once more.";
    return {};
}
}
