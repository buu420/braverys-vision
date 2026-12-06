#define NOMINMAX
#include "cue_options_window.h"
#include <algorithm>

namespace a11y {
namespace {
constexpr auto WindowClass=L"DissidiaPrismCueOptions";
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
}

CueOptionsWindow::~CueOptionsWindow() {
    if(window_)DestroyWindow(window_);
}

void CueOptionsWindow::Hide() {
    if(window_)ShowWindow(window_,SW_HIDE);
}

void CueOptionsWindow::Update(HWND game,int selected,const std::array<int,2>& volumes,const wchar_t* hint) {
    if(!game||IsIconic(game)||(selected<0&&!hint)){Hide();return;}
    RECT bounds{};
    POINT origin{};
    if(!GetClientRect(game,&bounds)||!ClientToScreen(game,&origin)||bounds.right<280||bounds.bottom<180){
        Hide();return;
    }
    if(window_&&game!=owner_)DestroyWindow(window_);
    if(!window_) {
        WNDCLASSW descriptor{};
        descriptor.lpfnWndProc=WindowProc;
        descriptor.hInstance=GetModuleHandleW(nullptr);
        descriptor.lpszClassName=WindowClass;
        if(!RegisterClassW(&descriptor)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return;
        window_=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,WindowClass,L"Options - Accessibility",
            WS_POPUP,0,0,0,0,game,nullptr,descriptor.hInstance,this);
        if(!window_)return;
        owner_=game;
    }
    const std::wstring nextHint=hint?hint:L"";
    const bool repaint=selected_!=selected||volumes_!=volumes||hint_!=nextHint;
    selected_=selected;
    volumes_=volumes;
    hint_=nextHint;
    const int width=std::min(selected>=0?540:292,static_cast<int>(bounds.right)-32);
    const int height=selected>=0?std::min(248,static_cast<int>(bounds.bottom)-32):36;
    const int left=origin.x+(selected>=0?(bounds.right-width)/2:bounds.right-width-16);
    const int top=origin.y+(selected>=0?(bounds.bottom-height)/2:12);
    const RECT next{left,top,left+width,top+height};
    if(!EqualRect(&position_,&next)||!IsWindowVisible(window_)) {
        SetWindowPos(window_,HWND_TOP,left,top,width,height,SWP_NOACTIVATE|SWP_SHOWWINDOW);
        position_=next;
    }
    if(repaint)InvalidateRect(window_,nullptr,FALSE);
}

void CueOptionsWindow::Paint(HDC dc,const RECT& area)const {
    Fill(dc,area,Background);
    SetBkMode(dc,TRANSPARENT);
    const int width=area.right,height=area.bottom;
    HFONT font=CreateFontW(-std::max(13,std::min(20,width/23)),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    HGDIOBJ previous=font?SelectObject(dc,font):nullptr;
    if(selected_<0) {
        DrawLabel(dc,{10,0,width-10,height},hint_,Text,DT_CENTER);
    }else{
        DrawLabel(dc,{20,4,width-20,40},L"Accessibility",Text,DT_LEFT);
        const int rowHeight=(height-64)/2;
        for(int row=0;row<2;++row){
            const int y=40+row*rowHeight;
            const bool focused=row==selected_;
            Fill(dc,{10,y,width-10,y+rowHeight-6},focused?RGB(39,57,78):RGB(27,36,53));
            if(focused)Fill(dc,{10,y,14,y+rowHeight-6},Accent);
            DrawLabel(dc,{24,y,width-78,y+rowHeight/2},CueVolumeLabels[row],Text,DT_LEFT);
            DrawLabel(dc,{width-78,y,width-24,y+rowHeight/2},std::to_wstring(volumes_[row])+L"%",Text,DT_RIGHT);
            const int trackY=y+rowHeight*2/3;
            const int trackLength=width-48;
            Fill(dc,{24,trackY,width-24,trackY+5},RGB(91,106,123));
            const int handle=24+trackLength*volumes_[row]/100;
            Fill(dc,{24,trackY,handle,trackY+5},Accent);
            Fill(dc,{handle-3,trackY-4,handle+3,trackY+9},Text);
        }
        DrawLabel(dc,{16,height-24,width-16,height-2},L"Up / Down    Left / Right    Back",Text,DT_CENTER);
    }
    if(font){SelectObject(dc,previous);DeleteObject(font);}
}

LRESULT CALLBACK CueOptionsWindow::WindowProc(HWND window,UINT message,WPARAM wparam,LPARAM lparam) {
    if(message==WM_NCCREATE) {
        const auto* create=reinterpret_cast<const CREATESTRUCTW*>(lparam);
        SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    }
    const auto self=reinterpret_cast<CueOptionsWindow*>(GetWindowLongPtrW(window,GWLP_USERDATA));
    switch(message) {
        case WM_PAINT: {
            PAINTSTRUCT paint{};
            const HDC dc=BeginPaint(window,&paint);
            RECT area{};
            if(self&&GetClientRect(window,&area))self->Paint(dc,area);
            EndPaint(window,&paint);
            return 0;
        }
        case WM_NCHITTEST:return HTTRANSPARENT;
        case WM_PRINTCLIENT: {
            RECT area{};
            if(self&&GetClientRect(window,&area))self->Paint(reinterpret_cast<HDC>(wparam),area);
            return 0;
        }
        case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
        case WM_NCDESTROY:if(self)self->window_=nullptr;break;
    }
    return DefWindowProcW(window,message,wparam,lparam);
}
}
