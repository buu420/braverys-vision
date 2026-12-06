#include "memory.h"
#include <bcrypt.h>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <vector>
#include <cstring>
namespace a11y {
bool IsExecutableCode(std::uintptr_t address)noexcept {
    MEMORY_BASIC_INFORMATION info{};
    return VirtualQuery(reinterpret_cast<void*>(address),&info,sizeof(info))==sizeof(info)&&info.State==MEM_COMMIT&&
        !(info.Protect&PAGE_GUARD)&&(info.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY));
}
bool SafeCopy(std::uintptr_t address,void* result,size_t size)noexcept {
    if(address<0x10000||size>0x100000||address>UINTPTR_MAX-size)return false;
    __try {memcpy(result,reinterpret_cast<const void*>(address),size);return true;}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
std::string ReadName(std::uintptr_t address,size_t limit) {
    std::string value;value.reserve(limit);
    for(size_t i=0;i<limit;++i){char ch=0;if(!SafeCopy(address+i,&ch,1))return {};if(!ch)return value;if(static_cast<unsigned char>(ch)<32||static_cast<unsigned char>(ch)>126)return {};value+=ch;}
    return {};
}
std::wstring ReadWide(std::uintptr_t address,size_t limit) {
    std::wstring value;value.reserve(256);
    for(size_t i=0;i<limit;++i){wchar_t ch=0;if(!SafeCopy(address+2*i,&ch,2))return {};if(!ch)return value;value+=ch;}
    return {};
}
bool ExecutableMatches(const std::filesystem::path& executable,const std::string& expected) {
    BCRYPT_ALG_HANDLE algorithm=nullptr;BCRYPT_HASH_HANDLE hash=nullptr;
    if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return false;
    DWORD objectSize=0,got=0;
    if(BCryptGetProperty(algorithm,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&objectSize),sizeof(objectSize),&got,0)<0){BCryptCloseAlgorithmProvider(algorithm,0);return false;}
    std::vector<unsigned char> object(objectSize),buffer(65536);unsigned char digest[32]{};
    bool valid=BCryptCreateHash(algorithm,&hash,object.data(),objectSize,nullptr,0,0)>=0;
    std::ifstream file(executable,std::ios::binary);if(!file)valid=false;
    while(valid&&file){file.read(reinterpret_cast<char*>(buffer.data()),buffer.size());auto n=file.gcount();if(n>0&&BCryptHashData(hash,buffer.data(),static_cast<ULONG>(n),0)<0)valid=false;}
    if(file.bad())valid=false;
    if(valid&&BCryptFinishHash(hash,digest,sizeof(digest),0)<0)valid=false;
    if(hash)BCryptDestroyHash(hash);BCryptCloseAlgorithmProvider(algorithm,0);
    if(!valid)return false;
    std::ostringstream actual;actual<<std::hex<<std::setfill('0');for(auto byte:digest)actual<<std::setw(2)<<static_cast<int>(byte);
    return actual.str()==expected;
}
}
