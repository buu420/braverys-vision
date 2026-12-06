#pragma once
#include "diagnostics.h"
#include <cstdint>
namespace a11y {
bool SafeCopy(std::uintptr_t address,void* result,size_t size)noexcept;
template<class T>T Read(std::uintptr_t address,T fallback=T{})noexcept {T value{};return SafeCopy(address,&value,sizeof(value))?value:fallback;}
std::string ReadName(std::uintptr_t address,size_t limit=256);
std::wstring ReadWide(std::uintptr_t address,size_t limit=32768);
bool ExecutableMatches(const std::filesystem::path& executable,const std::string& sha256);
bool IsExecutableCode(std::uintptr_t address)noexcept;
}
