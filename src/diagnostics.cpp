#include "diagnostics.h"
#include <cstdio>
#include <mutex>
#include <deque>
namespace a11y {
static std::mutex logMutex;
static HANDLE logFile=INVALID_HANDLE_VALUE;
struct LogRecord {SYSTEMTIME time{};std::wstring text;};
static std::mutex queueMutex;
static std::deque<LogRecord> pendingLogs;
static size_t omittedLogs=0;
std::wstring Utf8ToWide(const std::string& text) {
    if(text.empty())return {};
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),static_cast<int>(text.size()),nullptr,0);
    if(n<=0)return L"[Invalid text encoding]";
    std::wstring result(n,L'\0');MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),static_cast<int>(text.size()),result.data(),n);return result;
}
std::string WideToUtf8(const std::wstring& text) {
    if(text.empty())return {};
    int n=WideCharToMultiByte(CP_UTF8,0,text.data(),static_cast<int>(text.size()),nullptr,0,nullptr,nullptr);
    std::string result(n,'\0');WideCharToMultiByte(CP_UTF8,0,text.data(),static_cast<int>(text.size()),result.data(),n,nullptr,nullptr);return result;
}
std::filesystem::path GameDirectory() {
    wchar_t path[32768]{};DWORD n=GetModuleFileNameW(nullptr,path,_countof(path));
    if(!n||n>=_countof(path))throw std::runtime_error("Cannot resolve game directory");
    return std::filesystem::path(path).parent_path();
}
void OpenLog() {
    std::lock_guard<std::mutex> lock(logMutex);
    auto dir=GameDirectory()/L"Accessibility/Logs";std::filesystem::create_directories(dir);
    logFile=CreateFileW((dir/L"runtime.log").c_str(),GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(logFile==INVALID_HANDLE_VALUE)throw std::runtime_error("Cannot create accessibility runtime log");
}
static void WriteLog(const LogRecord& record) {
    std::lock_guard<std::mutex> lock(logMutex);
    OutputDebugStringW((L"Bravery's Vision: "+record.text+L"\n").c_str());
    if(logFile==INVALID_HANDLE_VALUE)return;
    const auto& now=record.time;
    auto utf8=WideToUtf8(record.text);
    char prefix[48]{};snprintf(prefix,sizeof(prefix),"%02d:%02d:%02d.%03d ",now.wHour,now.wMinute,now.wSecond,now.wMilliseconds);
    auto line=std::string(prefix)+utf8+"\r\n";DWORD written=0;WriteFile(logFile,line.data(),static_cast<DWORD>(line.size()),&written,nullptr);
}
void Log(const std::wstring& text) {LogRecord record;GetLocalTime(&record.time);record.text=text;WriteLog(record);}
void QueueLog(const std::wstring& text) noexcept {
    try {
        LogRecord record;GetLocalTime(&record.time);record.text=text;
        std::lock_guard<std::mutex> lock(queueMutex);
        // Observation and speech continue even if diagnostic production briefly
        // outruns the worker. No render hook waits on file I/O.
        if(pendingLogs.size()>=16384){++omittedLogs;return;}
        pendingLogs.push_back(std::move(record));
    }catch(...){}
}
void FlushQueuedLogs() {
    std::deque<LogRecord> batch;size_t omitted=0;
    {std::lock_guard<std::mutex> lock(queueMutex);batch.swap(pendingLogs);omitted=omittedLogs;omittedLogs=0;}
    for(const auto& record:batch)WriteLog(record);
    if(omitted)Log(L"DIAGNOSTIC_QUEUE_LIMIT: "+std::to_wstring(omitted)+L" diagnostic records omitted; UI observation and speech continued.");
}
void StartupError(const std::wstring& message) {
    Log(L"ERROR: "+message);
    std::wstring full=L"Dissidia accessibility could not start.\n\n"+message+L"\n\nDetails are in Accessibility\\Logs\\runtime.log. The game has no active accessibility reader. Close the game and repair the mod before playing.";
    MessageBoxW(nullptr,full.c_str(),L"Dissidia accessibility error",MB_OK|MB_ICONERROR|MB_SETFOREGROUND);
}
}
