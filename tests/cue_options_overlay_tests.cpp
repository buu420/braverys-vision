#define NOMINMAX
#include "cue_options_overlay.h"
#include <d3d11.h>
#include <wrl/client.h>
#include <iostream>
#include <stdexcept>
#include <vector>

using Microsoft::WRL::ComPtr;
using namespace a11y;
namespace {
void Check(bool ok,const char* what) {if(!ok)throw std::runtime_error(what);}
void Test(ID3D11Device* device,ID3D11DeviceContext* context,DXGI_FORMAT format) {
    constexpr UINT width=1280,height=720,blank=0xff030201;
    const bool rgba=format==DXGI_FORMAT_R8G8B8A8_UNORM;
    const UINT background=rgba?0xff271a14:0xff141a27;
    const UINT highlight=rgba?0xfff7d685:0xff85d6f7;
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width=width;desc.Height=height;desc.MipLevels=1;desc.ArraySize=1;
    desc.Format=format;desc.SampleDesc.Count=1;desc.BindFlags=D3D11_BIND_RENDER_TARGET;
    ComPtr<ID3D11Texture2D> frame,readback;
    Check(SUCCEEDED(device->CreateTexture2D(&desc,nullptr,&frame)),"create render target");
    desc.BindFlags=0;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    Check(SUCCEEDED(device->CreateTexture2D(&desc,nullptr,&readback)),"create readback");
    std::vector<UINT> empty(width*height,blank);
    auto render=[&](bool visible) {
        context->UpdateSubresource(frame.Get(),0,nullptr,empty.data(),width*4,0);
        Check(CueOverlayVisible()==visible,"unexpected overlay state");
        Check(DrawCueOverlay(context,frame.Get())==visible,"unexpected draw");
        context->CopyResource(readback.Get(),frame.Get());
        D3D11_MAPPED_SUBRESOURCE mapped{};
        Check(SUCCEEDED(context->Map(readback.Get(),0,D3D11_MAP_READ,0,&mapped)),"map readback");
        std::vector<UINT> pixels(width*height);
        for(UINT y=0;y<height;++y)
            memcpy(pixels.data()+y*width,static_cast<const BYTE*>(mapped.pData)+y*mapped.RowPitch,width*4);
        context->Unmap(readback.Get(),0);
        return pixels;
    };
    HideCueOverlay();
    Check(render(false)==empty,"non-options frame modified");
    SetCueOverlay(0,-1,{40,40});
    auto hint=render(true);
    const UINT origin=12*width+width-292-16;
    Check(hint[origin]==background&&hint[origin-1]==blank&&hint[origin+292]==blank,"Display hint bounds/color");
    SetCueOverlay(9,-1,{40,40});
    Check(render(true)!=hint,"Language tab hint did not change");
    const UINT offset=((height-248)/2)*width+(width-540)/2;
    SetCueOverlay(0,0,{0,100});
    Check(!DrawCueOverlay(context,readback.Get()),"wrote to non-default texture");
    auto first=render(true);
    Check(first[offset]==background&&first[offset-1]==blank&&first[offset+540]==blank,"panel bounds");
    Check(first[offset+45*width+11]==highlight&&first[offset+137*width+11]!=highlight,"first row focus");
    Check(first[offset+101*width+270]!=highlight&&first[offset+193*width+270]==highlight,"independent track levels");
    SetCueOverlay(0,1,{100,0});
    auto second=render(true);
    Check(second[offset+45*width+11]!=highlight&&second[offset+137*width+11]==highlight,"second row focus");
    Check(second[offset+101*width+270]==highlight&&second[offset+193*width+270]!=highlight,"volume changes");
    HideCueOverlay();
    Check(render(false)==empty,"overlay remained after leaving game");
    SetCueOverlay(9,1,{5,95});
    Check(render(true)!=empty,"overlay missing on return");
    SetCueOverlay(2,-1,{5,95});
    Check(render(false)==empty,"overlay leaked to inner tab");
}
}

int main() {
    try {
        ComPtr<ID3D11Device> device;
        ComPtr<ID3D11DeviceContext> context;
        Check(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,
              D3D11_SDK_VERSION,&device,nullptr,&context)),"create WARP device");
        Test(device.Get(),context.Get(),DXGI_FORMAT_R8G8B8A8_UNORM);
        Test(device.Get(),context.Get(),DXGI_FORMAT_B8G8R8A8_UNORM);
        std::cout<<"In-frame Options hints, focus, sliders and hide/restore passed\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
