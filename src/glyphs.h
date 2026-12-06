#pragma once
#include <cstdint>
#include <string>
namespace a11y {
struct GlyphRect {std::uint32_t left,top,right,bottom;};
std::wstring RenderedGlyphName(const std::string& layout,const std::string& texture,const GlyphRect& rect);
std::wstring TextureTagName(const std::wstring& body);
std::wstring BindingGlyphName(int code,int type,int variant);
}
