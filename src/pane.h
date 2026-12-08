#pragma once
#include "reader.h"
#include <cstdint>
#include <array>
#include <string>
#include <vector>
namespace a11y {
struct DisplayedBinding {std::uintptr_t pointer=0;std::wstring text;bool known=false;};
struct SummonStoneGeometry {float x=0,scale=0;};
inline constexpr char firstSummonStonePath[]="Null_icon/Null_icon_01/Null_icon_smn_stone/none_stone_a";
struct NativePane {
    std::uintptr_t pointer=0,root=0,owner=0,context=0,vtable=0;
    std::string name,path,texture;
    std::wstring text;
    // Values captured from a verified display writer. The texture key prevents
    // an old stage's numbers being paired with a newly rendered stage name.
    std::string valueSourceTexture;
    std::int32_t displayedValue=-1;
    // Captured from this visible icon's UI slot, never an actor timer.
    std::int32_t skillId=-1,skillState=-1,skillPercent=-1;
    // The top HUD's summon animation state belongs to the same layout owner.
    std::int32_t summonState=-1;
    std::int32_t stockFormat=-1;
    // A separately proven, applied Core bar fill; never a retained stock ID.
    std::int32_t coreHealthPercent=-1;
    // Fixed battle-edge card receipt from CPartyInfo's completed UI update.
    // World overhead panels and actor data do not supply these fields.
    std::uintptr_t battleCard=0,battleCardRoot=0;
    std::int32_t battleTargetState=-1,battleBrokenState=-1,battleSummoningState=-1;
    std::int32_t battleHpState=-1,battleHpPercent=-1,battleLowHpState=-1;
    bool battleCardReady=false;
    // Current radar marker links and post-draw UI matrix translations.
    // Coordinates belong to the displayed minimap, never world actors.
    std::uintptr_t battleRadar=0,radarOwnMarker=0,radarTargetMarker=0;
    float radarX=0,radarY=0,radarRadiusX=0,radarRadiusY=0;
    bool battleRadarReady=false,radarTargetHidden=false;
    // Captured only on the own-player marker; independent of lock-on state.
    std::optional<WallRunState> wallRun;
    // Verified Missions UI state captured with its own body layout. Cursor
    // opacity is an animation and does not determine which menu has focus.
    std::int32_t missionFocus=-1,missionCategory=-1,missionRow=-1;
    std::uintptr_t missionCategoryOwner=0;
    // COptionMode focus is independent of the animated hand. The row's move
    // flag says whether its value can be changed; opacity alone does not.
    std::int32_t optionsState=-1,optionsTab=-1,optionsRow=-1,optionsValueEnabled=-1;
    std::int32_t optionsColumn=-1,optionsScroll=-1;
    std::uintptr_t optionsMainOwner=0;
    // Empty binding text is a real blank cell, distinct from a failed read.
    std::array<DisplayedBinding,3> optionsBindings{};
    // Combat (0), System (1) and Move Lists (2) have distinct controllers.
    // System recycles visible rows as it scrolls; its item IDs stay private.
    std::int32_t tutorialState=-1,tutorialCategory=-1,tutorialRow=-1;
    std::int32_t tutorialKind=0,tutorialScroll=0;
    // Move Lists' public item flag drives the displayed grey styling.
    std::int32_t tutorialEnabled=-1;
    std::uintptr_t tutorialOwner=0;
    // Drawn Combat lesson-list badge, bound to its visible row (0..13).
    std::int32_t tutorialClearedRow=-1;
    // Combat's pause layout and native menu belong to the same Tutorial mode.
    std::uintptr_t tutorialPauseOwner=0;
    std::int32_t tutorialPauseRow=-1,tutorialPauseCount=-1;
    bool tutorialPauseReady=false;
    std::uintptr_t normalPauseMode=0;
    std::int32_t normalPauseRow=-1,normalPauseCount=-1;
    // Current lesson HUD links and public row state, never a task/topic ID.
    std::uintptr_t tutorialObjectiveOwner=0,tutorialObjectiveHead=0;
    std::uint64_t tutorialObjectiveEpoch=0;
    // Roles: active text, dimmed completed text, CLEARED word, COMPLETE word,
    // persistent green completion-glow picture (1..5 respectively).
    std::int32_t tutorialObjectiveRow=-1,tutorialObjectiveState=-1,tutorialObjectiveRole=0;
    bool tutorialObjectiveReady=false,tutorialObjectivesComplete=false;
    // COMPLETE can remain drawn after the active battle-goal gates close.
    bool tutorialCompletionReady=false;
    std::uint64_t tutorialCompletionEpoch=0;
    // Current InGame announcement layout; labels come from drawn images.
    std::uintptr_t tutorialBannerOwner=0,tutorialBannerControl=0;
    std::uint64_t tutorialBannerEpoch=0;
    std::int32_t tutorialBannerState=-1;
    bool tutorialBannerReady=false;
    // System and Combat instruction windows have their own layout/controller.
    std::uintptr_t tutorialWindowOwner=0;
    std::int32_t tutorialWindowState=-1,tutorialPage=-1,tutorialPageCount=-1;
    // Combat's page writer and active mode must be settled for this receipt.
    bool tutorialPageReady=false;
    // Private opening generation prevents a reused layout mixing two topics.
    std::uint64_t tutorialWindowEpoch=0;
    // Current stage-1 image name, only with the verified whole-image geometry.
    // Rebuilt on each draw; an invalid replacement cannot retain an old image.
    std::string tutorialIllustrationTexture;
    // Public key-config slot used by the instruction window's native Cancel.
    std::int32_t tutorialReturnCode=-1,tutorialReturnType=-1,tutorialReturnVariant=-1;
    bool textPane=false;
    // Captured at draw time for common-dialog panes: every ancestor is
    // visible and opaque. Leaf alpha is checked separately by the mapper.
    bool opaqueAncestors=false;
    // Completed first-summon picture geometry supplies its visible highlight.
    std::optional<SummonStoneGeometry> firstSummonStone;
    // Completed draw evidence for the rootless Tutorial Briefing variant.
    bool briefingOpaque=false;
    std::uint32_t flags=0;
    std::uint8_t alpha=0;
    std::uint64_t lastSeen=0,drawCount=0,alphaStableSince=0;
};
struct NativeDialogState {
    std::uintptr_t pointer=0,owner=0,body=0;
    std::array<std::uintptr_t,3> digits{};
    std::int32_t state=-1,kind=-1,phase=-1,selection=-1,timed=-1,bodyLength=-1;
    std::uint64_t lastSeen=0;
};
struct NativeDialogReceipt:NativeDialogState {
    std::uint64_t epoch=0;
    bool submitted=false,fresh=false;
    std::uint32_t missingBodyBuilds=0;
};
struct NativeUiFrame {std::vector<NativePane> panes;NativeDialogReceipt dialog;};
struct NativePresentation {std::uintptr_t id=0;bool opening=false;};
struct BriefingHpHistory {
    struct Attack {std::wstring name;std::uint64_t seen=0;};
    struct Card {
        std::uintptr_t badge=0,owner=0,root=0;
        std::wstring identity;
        std::array<Attack,2> attacks;
    };
    std::uintptr_t header=0;
    std::array<Card,6> cards;
};
ScreenSnapshot BuildScreen(const std::vector<NativePane>& panes,NativePresentation presentation={},
    const NativeDialogReceipt& dialog={},BriefingHpHistory* briefingHp=nullptr);
}
