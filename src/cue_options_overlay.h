#pragma once
#include <array>

struct ID3D11DeviceContext;
struct ID3D11Texture2D;

namespace a11y {
// The reader prepares the panel. Only the game render thread touches D3D.
void SetCueOverlay(int tab,int selected,const std::array<int,2>& volumes) noexcept;
void HideCueOverlay() noexcept;
bool CueOverlayVisible() noexcept;
bool DrawCueOverlay(ID3D11DeviceContext* context,ID3D11Texture2D* buffer) noexcept;
}
