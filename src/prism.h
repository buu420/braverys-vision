#pragma once
#include "diagnostics.h"
namespace a11y {
class PrismSession {
public:
    explicit PrismSession(const std::filesystem::path& library);
    ~PrismSession();
    PrismSession(const PrismSession&)=delete;PrismSession& operator=(const PrismSession&)=delete;
    void Output(const std::wstring& text,bool interrupt=true);
    void Stop();
    const std::wstring& Name()const{return name_;}
private:
    HMODULE dll_=nullptr;void* context_=nullptr;void* backend_=nullptr;
    void* (*init_)(const void*)=nullptr;
    void* (*best_)(void*)=nullptr;
    int (*output_)(void*,const char*,int)=nullptr;
    int (*stop_)(void*)=nullptr;
    void (*free_)(void*)=nullptr;
    void (*shutdown_)(void*)=nullptr;
    const char* (*nameFn_)(void*)=nullptr;
    const char* (*error_)(int)=nullptr;
    std::wstring name_;
    void Cleanup()noexcept;
};
}
