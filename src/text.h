#pragma once
#include <string>
#include <cstdint>
namespace a11y {
std::wstring CleanText(const std::wstring& text,bool* unresolvedGlyph=nullptr);
bool SetRenderedIconName(std::uint32_t device,const std::wstring& tag,const std::wstring& name);
}
