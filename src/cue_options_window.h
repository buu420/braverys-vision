#pragma once
#include "diagnostics.h"
#include "cue_options.h"

namespace a11y {
class CueOptionsWindow {
public:
    ~CueOptionsWindow();
    void Update(HWND game,int selected,const std::array<int,2>& volumes,const wchar_t* hint);
    void Hide();
private:
    static LRESULT CALLBACK WindowProc(HWND window,UINT message,WPARAM wparam,LPARAM lparam);
    void Paint(HDC dc,const RECT& bounds)const;

    HWND window_=nullptr,owner_=nullptr;
    RECT position_{};
    int selected_=-1;
    std::array<int,2> volumes_{};
    std::wstring hint_;
};
}
