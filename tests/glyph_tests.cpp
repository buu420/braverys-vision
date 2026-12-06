#include "glyphs.h"
#include "rendered_cell.h"
#include <limits>
#include <iostream>
#include <stdexcept>
using namespace a11y;
static void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
int main(){try {
    // The Briefing badge pixels show 0..4 on the first row and 5..9 on
    // the second. These UVs were read on the live badges 1, 2 and 3.
    require(DecodeGridCell({.2f,0,.4f,0,.2f,.5f,.4f,.5f},5,2)==1,"A 5 by 2 native UV sheet must decode the actually rendered participant number");
    require(DecodeGridCell({.4f,0,.6f,0,.4f,.5f,.6f,.5f},5,2)==2,"The second participant badge cannot inherit the first badge's number");
    require(DecodeGridCell({.6f,.5f,.8f,.5f,.6f,1,.8f,1},5,2)==8,"The second row must contribute to the rendered digit");
    require(DecodeGridCell({.21f,0,.41f,0,.21f,.5f,.41f,.5f},5,2)==-1,"An animated or partial cell cannot be rounded into a guessed digit");
    require(DecodeGridCell({.2f,0,.4f,0,.25f,.5f,.4f,.5f},5,2)==-1,"Every UV corner must identify the same complete cell");
    require(DecodeGridCell({.2f,0,.4f,0,.2f,.5f,.4f,.5f},0,2)==-1,"An invalid grid must be rejected");
    require(DecodeGridCell({std::numeric_limits<float>::quiet_NaN(),0,.4f,0,.2f,.5f,.4f,.5f},5,2)==-1,"Nonfinite UVs must never turn into a digit");
    const std::string sheet="screenlayout/S_D04_txttag_00/S_D04_txttag_00.ext.kslt";
    // Source rectangles from the installed ECB tables; spoken labels reviewed
    // against the decoded image cells and the real menu captions.
    require(RenderedGlyphName(sheet,"img_a_00",{120,0,180,60})==L"B","The rendered Xbox confirm glyph is B in this configuration");
    require(RenderedGlyphName(sheet,"img_a_00",{60,0,120,60})==L"A","The rendered Xbox return glyph is A in this configuration");
    require(RenderedGlyphName(sheet,"img_a_00",{180,0,240,60})==L"X","The rendered proceed-to-match glyph is X");
    require(RenderedGlyphName(sheet,"img_b_00",{144,72,180,108})==L"R","The current PC customize glyph displays the letter R");
    require(RenderedGlyphName(sheet,"img_b_01",{72,0,144,36})==L"Enter","Wide keyboard glyphs use their real source rectangles");
    require(RenderedGlyphName(sheet,"img_c_00",{0,0,52,52})==L"Right mouse button","The first reviewed cell highlights the right half of the mouse");
    require(RenderedGlyphName(sheet,"img_c_00",{52,0,104,52})==L"Left mouse button","The second reviewed cell highlights the left half of the mouse");
    require(RenderedGlyphName("SLECommonTextures.kslt","common_arcade_button",{138,0,182,64})==L"Circle","The actual PS glyph is a circle");
    require(RenderedGlyphName("SLECommonTextures.kslt","common_arcade_button",{202,64,246,128})==L"D-pad","The Controls chat glyph must name the displayed D-pad, not its internal DB tag");
    require(RenderedGlyphName("SLECommonTextures.kslt","common_arcade_button",{458,64,502,128})==L"D-pad up","A highlighted D-pad direction must retain its visible meaning");
    require(RenderedGlyphName("SLECommonTextures.kslt","common_arcade_button",{74,64,118,128})==L"Left stick","The PlayStation L glyph identifies the left stick");
    require(RenderedGlyphName(sheet,"img_a_01",{0,0,60,60})==L"Right face button","Generic controller dots identify a position, not an invented printed letter");
    require(RenderedGlyphName(sheet,"img_a_01",{60,180,120,240})==L"Left auxiliary button","The generic pad depicts the left auxiliary position without a printed button name");
    require(RenderedGlyphName(sheet,"img_a_01",{120,180,180,240})==L"Right auxiliary button","The generic pad depicts the right auxiliary position without a printed button name");
    require(RenderedGlyphName("unrelated.kslt","img_a_00",{120,0,180,60}).empty(),"An unrelated atlas cannot inherit a button label");
    require(RenderedGlyphName(sheet,"img_a_00",{121,0,180,60}).empty(),"An unreviewed rectangle cannot inherit a nearby label");
    require(TextureTagName(L"DRAW_TEXTURE,BUTTON_DECIDE,1")==L"BUTTON_DECIDE","The native UTF16 tag body supplies the logical source name");
    require(TextureTagName(L"DRAW_TEXTURE,BUTTON_CIRCLE_S~tail")==L"BUTTON_CIRCLE_S","Small glyph tags retain their actual source names");
    require(TextureTagName(L"CHANGE_COLOR,RESET").empty(),"Other formatting operations cannot acquire glyph names");
    require(TextureTagName(L"DRAW_TEXTURE,BUTTON_X/unknown").empty(),"Malformed tag identifiers are rejected");
    require(BindingGlyphName(0x29,1,-1)==L"Escape","The live Cancel HID binding has the reviewed Escape key cap independently of keyboard variant");
    require(BindingGlyphName(0x1e,1,0)==L"1"&&BindingGlyphName(0x1e,1,2)==L"Ampersand","Binding guidance must follow the game's variant-specific public key cap");
    require(BindingGlyphName(0x1e,1,-1).empty(),"An unknown keyboard variant must not guess a variant-dependent binding");
    require(BindingGlyphName(1,3,0)==L"Right mouse button"&&BindingGlyphName(0,4,0)==L"Mouse wheel up","Mouse and wheel binding codes are distinct public control families");
    require(BindingGlyphName(2,2,0)==L"Alt","A modifier binding must use the reviewed modifier cap");
    require(BindingGlyphName(-1,-1,0).empty()&&BindingGlyphName(0x12345,1,0).empty(),"Unknown or unbound Cancel inputs must not acquire default labels");
    std::cout<<"Rendered glyph mapping checks passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
