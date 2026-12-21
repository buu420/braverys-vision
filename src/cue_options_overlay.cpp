#define NOMINMAX
#include "cue_options_overlay.h"
#include "cue_options.h"
#include "diagnostics.h"
#include <d3d11.h>
#include <algorithm>
#include <memory>
#include <vector>

namespace a11y {
namespace {
constexpr auto Background=RGB(20,26,39);
constexpr auto Text=RGB(239,243,250);
constexpr auto Accent=RGB(133,214,247);

void Fill(HDC dc,RECT area,COLORREF color) {
    HBRUSH brush=CreateSolidBrush(color);
    if(brush){FillRect(dc,&area,brush);DeleteObject(brush);}
}

void DrawLabel(HDC dc,RECT area,const std::wstring& text,COLORREF color,UINT alignment) {
    SetTextColor(dc,color);
    DrawTextW(dc,text.c_str(),-1,&area,alignment|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
}

void Paint(HDC dc,const RECT& area,int selected,const std::array<int,2>& volumes,const wchar_t* hint) {
    Fill(dc,area,Background);
    SetBkMode(dc,TRANSPARENT);
    const int width=area.right,height=area.bottom;
    HFONT font=CreateFontW(-std::max(13,std::min(20,width/23)),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    HGDIOBJ previous=font?SelectObject(dc,font):nullptr;
    if(selected<0) {
        DrawLabel(dc,{10,0,width-10,height},hint,Text,DT_CENTER);
    }else{
        DrawLabel(dc,{20,4,width-20,40},L"Accessibility",Text,DT_LEFT);
        const int rowHeight=(height-64)/2;
        for(int row=0;row<2;++row){
            const int y=40+row*rowHeight;
            const bool focused=row==selected;
            Fill(dc,{10,y,width-10,y+rowHeight-6},focused?RGB(39,57,78):RGB(27,36,53));
            if(focused)Fill(dc,{10,y,14,y+rowHeight-6},Accent);
            DrawLabel(dc,{24,y,width-78,y+rowHeight/2},CueVolumeLabels[row],Text,DT_LEFT);
            DrawLabel(dc,{width-78,y,width-24,y+rowHeight/2},std::to_wstring(volumes[row])+L"%",Text,DT_RIGHT);
            const int trackY=y+rowHeight*2/3;
            const int trackLength=width-48;
            Fill(dc,{24,trackY,width-24,trackY+5},RGB(91,106,123));
            const int handle=24+trackLength*volumes[row]/100;
            Fill(dc,{24,trackY,handle,trackY+5},Accent);
            Fill(dc,{handle-3,trackY-4,handle+3,trackY+9},Text);
        }
        DrawLabel(dc,{16,height-24,width-16,height-2},L"Up / Down    Left / Right    Back",Text,DT_CENTER);
    }
    if(font){SelectObject(dc,previous);DeleteObject(font);}
}

// Never create, activate, hide or reposition an HWND for the Options UI.
// A top-down DIB lets us keep the labels and tracks in the game's own frame.
struct Canvas {
    HDC dc=CreateCompatibleDC(nullptr);
    HBITMAP bitmap=nullptr;
    HGDIOBJ previous=nullptr;
    ~Canvas() {
        if(previous)SelectObject(dc,previous);
        if(bitmap)DeleteObject(bitmap);
        if(dc)DeleteDC(dc);
    }
};

struct Panel {
    int tab,selected;
    std::array<int,2> volumes;
    UINT width,height;
    std::vector<UINT> bgra,rgba;
};
std::shared_ptr<const Panel> current;

bool Rasterize(Panel& panel) {
    Canvas canvas;
    if(!canvas.dc)return false;
    BITMAPINFO info{};
    info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=static_cast<LONG>(panel.width);
    info.bmiHeader.biHeight=-static_cast<LONG>(panel.height);
    info.bmiHeader.biPlanes=1;
    info.bmiHeader.biBitCount=32;
    info.bmiHeader.biCompression=BI_RGB;
    void* data=nullptr;
    canvas.bitmap=CreateDIBSection(canvas.dc,&info,DIB_RGB_COLORS,&data,nullptr,0);
    if(!canvas.bitmap||!data)return false;
    canvas.previous=SelectObject(canvas.dc,canvas.bitmap);
    if(!canvas.previous)return false;
    const RECT area{0,0,static_cast<LONG>(panel.width),static_cast<LONG>(panel.height)};
    Paint(canvas.dc,area,panel.selected,panel.volumes,
          panel.tab==0?L"Previous tab opens Accessibility":L"Next tab opens Accessibility");
    GdiFlush();
    const auto pixels=static_cast<const UINT*>(data);
    const auto count=panel.width*panel.height;
    panel.bgra.resize(count);
    panel.rgba.resize(count);
    for(UINT i=0;i<count;++i) {
        const auto color=pixels[i]|0xff000000u;
        panel.bgra[i]=color;
        panel.rgba[i]=(color&0xff00ff00u)|((color&0xffu)<<16)|((color>>16)&0xffu);
    }
    return true;
}
}

void HideCueOverlay() noexcept {
    if(std::atomic_load(&current))std::atomic_store(&current,std::shared_ptr<const Panel>{});
}

void SetCueOverlay(int tab,int selected,const std::array<int,2>& volumes) noexcept {
    if((tab!=0&&tab!=9)||selected < -1||selected>1){HideCueOverlay();return;}
    const auto last=std::atomic_load(&current);
    if(last&&last->tab==tab&&last->selected==selected&&last->volumes==volumes)return;
    try {
        auto panel=std::make_shared<Panel>();
        panel->tab=tab;
        panel->selected=selected;
        panel->volumes=volumes;
        panel->width=selected<0?292:540;
        panel->height=selected<0?36:248;
        if(Rasterize(*panel)) {
            std::atomic_store(&current,std::shared_ptr<const Panel>(std::move(panel)));
            return;
        }
    }catch(...){}
    HideCueOverlay();
}

bool CueOverlayVisible() noexcept {return static_cast<bool>(std::atomic_load(&current));}

bool DrawCueOverlay(ID3D11DeviceContext* context,ID3D11Texture2D* buffer) noexcept {
    const auto panel=std::atomic_load(&current);
    if(!panel||!context||!buffer)return false;
    D3D11_TEXTURE2D_DESC desc{};
    buffer->GetDesc(&desc);
    if(desc.Width<panel->width+32||desc.Height<panel->height+24||
       desc.SampleDesc.Count!=1||desc.Usage!=D3D11_USAGE_DEFAULT)return false;
    const UINT* pixels=nullptr;
    switch(desc.Format) {
        case DXGI_FORMAT_R8G8B8A8_UNORM:
        case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:pixels=panel->rgba.data();break;
        case DXGI_FORMAT_B8G8R8A8_UNORM:
        case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
        case DXGI_FORMAT_B8G8R8X8_UNORM:pixels=panel->bgra.data();break;
        default:return false;
    }
    const bool hint=panel->selected<0;
    const UINT left=hint?desc.Width-panel->width-16:(desc.Width-panel->width)/2;
    const UINT top=hint?12:(desc.Height-panel->height)/2;
    const D3D11_BOX box{left,top,0,left+panel->width,top+panel->height,1};
    // A bounded upload leaves all of the game's shaders, bindings and viewport alone.
    context->UpdateSubresource(buffer,0,&box,pixels,panel->width*4,0);
    return true;
}
}
