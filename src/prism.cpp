#include "prism.h"
#include <stdexcept>
namespace a11y {
template<class T>static T Required(HMODULE module,const char* name){
    auto ptr=GetProcAddress(module,name);if(!ptr)throw std::runtime_error(std::string("Missing Prism export: ")+name);return reinterpret_cast<T>(ptr);
}
PrismSession::PrismSession(const std::filesystem::path& library) {
    try {
        dll_=LoadLibraryExW(library.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!dll_)throw std::runtime_error("Cannot load x64 Prism or its dependencies (Windows error "+std::to_string(GetLastError())+")");
        init_=Required<decltype(init_)>(dll_,"prism_init");best_=Required<decltype(best_)>(dll_,"prism_registry_create_best");
        output_=Required<decltype(output_)>(dll_,"prism_backend_output");stop_=Required<decltype(stop_)>(dll_,"prism_backend_stop");
        free_=Required<decltype(free_)>(dll_,"prism_backend_free");shutdown_=Required<decltype(shutdown_)>(dll_,"prism_shutdown");
        nameFn_=Required<decltype(nameFn_)>(dll_,"prism_backend_name");error_=Required<decltype(error_)>(dll_,"prism_error_string");
        context_=init_(nullptr);if(!context_)throw std::runtime_error("Prism context initialization failed");
        backend_=best_(context_);if(!backend_)throw std::runtime_error("Prism found no available speech backend");
        auto name=nameFn_(backend_);if(!name||!*name)throw std::runtime_error("Prism backend name is absent");name_=Utf8ToWide(name);
    }catch(...){Cleanup();throw;}
}
void PrismSession::Cleanup()noexcept {
    if(backend_&&free_)free_(backend_);backend_=nullptr;
    if(context_&&shutdown_)shutdown_(context_);context_=nullptr;
    if(dll_)FreeLibrary(dll_);dll_=nullptr;
}
PrismSession::~PrismSession(){Cleanup();}
void PrismSession::Output(const std::wstring& text,bool interrupt){
    if(text.empty())return;
    auto utf8=WideToUtf8(text);int result=output_(backend_,utf8.c_str(),interrupt?1:0);
    if(result!=0){auto description=error_(result);throw std::runtime_error("Prism output failed: "+std::string(description?description:"unknown error"));}
}
void PrismSession::Stop(){int result=stop_(backend_);if(result!=0){auto description=error_(result);throw std::runtime_error("Prism stop failed: "+std::string(description?description:"unknown error"));}}
}
