#pragma once
#include "memory.h"
#include "pane.h"
#include "cue_options.h"
#include <vector>
namespace a11y {
bool InstallEngineHooks();
HWND ForegroundGameWindow();
NativeUiFrame VisibleFrame();
bool TutorialIllustrationOverrideObserved();
NativePresentation CurrentPresentation();
void DumpScreen(const NativeUiFrame& frame);
CueOptionsFrame TakeCueOptionsFrame();
}
