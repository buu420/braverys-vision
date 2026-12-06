#include "glyphs.h"
#include <array>
namespace a11y {
namespace {
#include "binding_caps.inc"
bool FileIs(const std::string& path,const std::string& name) {
    return path==name||(path.size()>name.size()&&path.compare(path.size()-name.size(),name.size(),name)==0&&
        (path[path.size()-name.size()-1]=='/'||path[path.size()-name.size()-1]=='\\'));
}
int Cell(const GlyphRect& rect,std::uint32_t width,std::uint32_t height,int columns,int rows) {
    if(rect.right<rect.left||rect.bottom<rect.top||rect.right-rect.left!=width||rect.bottom-rect.top!=height||
        rect.left%width||rect.top%height)return -1;
    auto x=rect.left/width,y=rect.top/height;
    return x<static_cast<std::uint32_t>(columns)&&y<static_cast<std::uint32_t>(rows)?static_cast<int>(y*columns+x):-1;
}
}
std::wstring BindingGlyphName(int code,int type,int variant) {
    for(const auto& cap:bindingCaps)if(cap.code==code&&cap.type==type) {
        if(variant>=0&&variant<3)return cap.labels[variant];
        // Invariant key caps are safe even when the variant read failed.
        if(std::wstring(cap.labels[0])==cap.labels[1]&&std::wstring(cap.labels[0])==cap.labels[2])return cap.labels[0];
        return {};
    }
    return {};
}
std::wstring RenderedGlyphName(const std::string& layout,const std::string& texture,const GlyphRect& rect) {
    if(FileIs(layout,"S_D04_txttag_00.ext.kslt")) {
        // Reviewed installed image cells. Target draw size may differ for small
        // icons; these are their source rectangles, not a device default table.
        if(texture=="img_b_00") {
            constexpr const wchar_t* keys[]={
                L"Escape",L"F1",L"F2",L"F3",L"F4",L"F5",L"F6",L"F7",L"F8",L"F9",
                L"F10",L"1",L"2",L"3",L"4",L"5",L"6",L"7",L"8",L"9",
                L"0",L"Q",L"W",L"E",L"R",L"T",L"Y",L"U",L"I",L"O",
                L"P",L"A",L"S",L"D",L"F",L"G",L"H",L"J",L"K",L"L",
                L"Z",L"X",L"C",L"V",L"B",L"N",L"M",L"Semicolon",L"Comma",L"Period",
                L"Slash",L"Up arrow",L"Down arrow",L"Left arrow",L"Right arrow",L"Alt",L"Backspace",L"Insert",L"Home",L"Page Up",
                L"Delete",L"End",L"Page Down",L"Tab",L"Ampersand",L"E acute",L"Double quote",L"Apostrophe",L"Left parenthesis",L"Minus",
                L"E grave",L"Underscore",L"C cedilla",L"A grave",L"O umlaut",L"Colon",L"Exclamation mark",L"",L"",L""};
            int i=Cell(rect,36,36,10,8);if(i>=0)return keys[i];
        }
        if(texture=="img_b_01") {
            constexpr const wchar_t* keys[]={L"Shift",L"Enter",L"Control",L"Space",L"Numpad divide",L"Numpad multiply",
                L"Numpad minus",L"Numpad plus",L"Numpad decimal",L"Numpad9",L"Numpad8",L"Numpad7",
                L"Numpad6",L"Numpad5",L"Numpad4",L"Numpad3",L"Numpad2",L"Numpad1",
                L"Numpad0",L"",L"",L"",L"",L""};
            int i=Cell(rect,72,36,6,4);if(i>=0)return keys[i];
        }
        if(texture=="img_c_00") {
            constexpr const wchar_t* mouse[]={L"Right mouse button",L"Left mouse button",L"Middle mouse button",L"Mouse wheel",
                L"Mouse movement",L"Mouse wheel up",L"Mouse wheel down",L""};
            int i=Cell(rect,52,52,4,2);if(i>=0)return mouse[i];
        }
        if(texture=="img_a_00") {
            constexpr const wchar_t* xbox[]={L"Xbox button",L"A",L"B",L"X",L"Y",L"LB",L"RB",L"LT",L"RT",L"Left stick",
                L"Right stick",L"Press left stick",L"Press right stick",L"D-pad",L"D-pad right",L"D-pad left",L"D-pad down",L"D-pad up",L"Left stick right",L"Left stick left",
                L"Left stick down",L"Left stick up",L"Right stick right",L"Right stick left",L"Right stick down",L"Right stick up",L"D-pad left or right",L"D-pad up or down",L"Left stick left or right",L"Left stick up or down",
                L"Right stick left or right",L"Right stick up or down",L"View",L"Menu",L"Left",L"Right",L"",L"",L"",L""};
            int i=Cell(rect,60,60,10,4);if(i>=0)return xbox[i];
        }
        if(texture=="img_a_01") {
            constexpr const wchar_t* generic[]={L"Right face button",L"Bottom face button",L"Left face button",L"Top face button",L"Left bumper",L"Right bumper",L"Left trigger",L"Right trigger",L"Left stick",L"Right stick",
                L"Press left stick",L"Press right stick",L"D-pad",L"D-pad right",L"D-pad left",L"D-pad down",L"D-pad up",L"Left stick right",L"Left stick left",L"Left stick down",
                L"Left stick up",L"Right stick right",L"Right stick left",L"Right stick down",L"Right stick up",L"D-pad left or right",L"D-pad up or down",L"Left stick left or right",L"Left stick up or down",L"Right stick left or right",
                L"Right stick up or down",L"Left auxiliary button",L"Right auxiliary button",L"",L"",L"",L"",L"",L"",L""};
            int i=Cell(rect,60,60,10,4);if(i>=0)return generic[i];
        }
    }
    if(FileIs(layout,"SLECommonTextures.kslt")&&texture=="common_arcade_button") {
        struct PS {GlyphRect rect;const wchar_t* name;};
        constexpr PS glyphs[]={{{10,0,54,64},L"Square"},{{74,0,118,64},L"Triangle"},{{138,0,182,64},L"Circle"},
            {{202,0,246,64},L"Cross"},{{262,0,314,64},L"L2"},{{326,0,378,64},L"R2"},
            {{390,3,442,64},L"L1"},{{454,3,506,64},L"R1"},{{392,192,441,256},L"Options"},{{459,192,501,256},L"Touch pad"},
            {{7,64,57,128},L"R3"},{{10,64,54,128},L"R3"},{{74,64,118,128},L"Left stick"},{{138,64,182,128},L"Right stick"},
            {{202,64,246,128},L"D-pad"},{{266,64,310,128},L"D-pad right"},{{330,64,374,128},L"D-pad left"},
            {{394,64,438,128},L"D-pad down"},{{458,64,502,128},L"D-pad up"},
            {{10,128,60,192},L"Left stick right"},{{68,128,118,192},L"Left stick left"},{{138,128,182,192},L"Left stick down"},
            {{202,128,246,192},L"Left stick up"},{{266,128,316,192},L"Right stick right"},{{330,128,380,192},L"Right stick left"},
            {{394,128,438,192},L"Right stick down"},{{458,128,502,192},L"L3"},
            {{10,192,54,256},L"D-pad left or right"},{{74,192,118,256},L"D-pad up or down"},
            {{132,192,188,256},L"Left stick left or right"},{{202,192,246,256},L"Left stick up or down"},
            {{260,192,316,256},L"Right stick left or right"},{{330,192,374,256},L"Right stick up or down"}};
        for(const auto& glyph:glyphs)if(rect.left==glyph.rect.left&&rect.top==glyph.rect.top&&rect.right==glyph.rect.right&&rect.bottom==glyph.rect.bottom)return glyph.name;
    }
    return {};
}
std::wstring TextureTagName(const std::wstring& body) {
    constexpr wchar_t prefix[]=L"DRAW_TEXTURE,";
    if(body.compare(0,13,prefix)!=0)return {};
    auto end=body.find_first_of(L",~",13);
    auto name=body.substr(13,end==std::wstring::npos?end:end-13);
    if(name.empty()||name.size()>96)return {};
    for(auto ch:name)if(!((ch>=L'A'&&ch<=L'Z')||(ch>=L'0'&&ch<=L'9')||ch==L'_'))return {};
    return name;
}
}
