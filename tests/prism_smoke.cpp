#include "prism.h"
#include <objbase.h>
#include <iostream>
int wmain(int argc,wchar_t** argv) {
    try {
        if(argc!=2)throw std::runtime_error("Supply the absolute x64 Prism DLL path");
        CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        { a11y::PrismSession speech(argv[1]);std::wcout<<L"Prism backend: "<<speech.Name()<<L'\n';speech.Output(L"Dissidia accessibility. Prism speech test.",true);Sleep(4000); }
        CoUninitialize();std::cout<<"Prism initialization, Unicode output, and disposal passed\n";
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
