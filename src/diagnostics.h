#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <filesystem>
#include <string>
namespace a11y {
std::wstring Utf8ToWide(const std::string& text);
std::string WideToUtf8(const std::wstring& text);
std::filesystem::path GameDirectory();
void OpenLog();
void Log(const std::wstring& text);
void QueueLog(const std::wstring& text) noexcept;
void FlushQueuedLogs();
void StartupError(const std::wstring& message);
}
