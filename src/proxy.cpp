#define DIRECTINPUT_VERSION 0x0800
#include "diagnostics.h"
#include <dinput.h>
namespace a11y { DWORD WINAPI RuntimeMain(void*); }
static HMODULE g_self=nullptr;
static INIT_ONCE g_systemOnce=INIT_ONCE_STATIC_INIT;
static HMODULE g_system=nullptr;
static BOOL CALLBACK LoadSystem(PINIT_ONCE,PVOID,PVOID*) {
    wchar_t directory[32768]{};UINT n=GetSystemDirectoryW(directory,_countof(directory));
    if(!n||n>=_countof(directory))return FALSE;
    std::filesystem::path path=std::filesystem::path(directory)/L"dinput8.dll";
    g_system=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    return g_system&&g_system!=g_self;
}
static FARPROC Forward(const char* name) {
    if(!InitOnceExecuteOnce(&g_systemOnce,LoadSystem,nullptr,nullptr))return nullptr;
    return GetProcAddress(g_system,name);
}
extern "C" HRESULT WINAPI ProxyDirectInput8Create(HINSTANCE h,DWORD version,REFIID iid,LPVOID* result,LPUNKNOWN outer) {
    using Fn=HRESULT(WINAPI*)(HINSTANCE,DWORD,REFIID,LPVOID*,LPUNKNOWN);
    auto fn=reinterpret_cast<Fn>(Forward("DirectInput8Create"));return fn?fn(h,version,iid,result,outer):E_FAIL;
}
extern "C" HRESULT WINAPI ProxyDllCanUnloadNow(){using Fn=HRESULT(WINAPI*)();auto fn=reinterpret_cast<Fn>(Forward("DllCanUnloadNow"));return fn?fn():S_FALSE;}
extern "C" HRESULT WINAPI ProxyDllGetClassObject(REFCLSID cls,REFIID iid,void** result){using Fn=HRESULT(WINAPI*)(REFCLSID,REFIID,void**);auto fn=reinterpret_cast<Fn>(Forward("DllGetClassObject"));return fn?fn(cls,iid,result):E_FAIL;}
extern "C" HRESULT WINAPI ProxyDllRegisterServer(){using Fn=HRESULT(WINAPI*)();auto fn=reinterpret_cast<Fn>(Forward("DllRegisterServer"));return fn?fn():E_FAIL;}
extern "C" HRESULT WINAPI ProxyDllUnregisterServer(){using Fn=HRESULT(WINAPI*)();auto fn=reinterpret_cast<Fn>(Forward("DllUnregisterServer"));return fn?fn():E_FAIL;}
extern "C" const DIDATAFORMAT* WINAPI ProxyGetdfDIJoystick(){using Fn=const DIDATAFORMAT*(WINAPI*)();auto fn=reinterpret_cast<Fn>(Forward("GetdfDIJoystick"));return fn?fn():nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH) {
        g_self=module;
        HANDLE thread=CreateThread(nullptr,0,a11y::RuntimeMain,module,0,nullptr);
        if(!thread)return FALSE;CloseHandle(thread);
    }
    return TRUE;
}
