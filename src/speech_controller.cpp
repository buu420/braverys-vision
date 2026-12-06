#include "speech_controller.h"
#include <stdexcept>
#include <utility>
namespace a11y {
namespace {
// Backend names are short identifiers; keep report text ASCII so any log sink accepts it.
std::string Ascii(const std::wstring& text) {
    std::string result;result.reserve(text.size());
    for(auto ch:text)result+=(ch>=0x20&&ch<0x7F)?static_cast<char>(ch):'?';
    return result;
}
}
SpeechController::SpeechController(Factory factory,Reporter reporter)
    :factory_(std::move(factory)),reporter_(std::move(reporter)) {
    if(!factory_)throw std::invalid_argument("A speech backend factory is required");
    // Startup failures propagate: a missing speech dependency must stay explicit.
    backend_=factory_();
    if(!backend_)throw std::runtime_error("The speech backend factory returned no backend");
    name_=backend_->Name();
    Report("SPEECH_READY backend="+Ascii(name_));
}
void SpeechController::Report(const std::string& message) const noexcept {
    // A failing log sink must never stop speech recovery.
    try {if(reporter_)reporter_(message);}catch(...){}
}
void SpeechController::Fail(const std::string& operation,const std::string& error,std::uint64_t now) {
    backend_.reset();name_.clear();retryAt_=now+RetryDelayMs;
    Report("SPEECH_ERROR: "+operation+" failed: "+error+"; backend released, retrying in "+
        std::to_string(RetryDelayMs)+" ms"+(pending_.empty()?"":" with the latest request pending"));
}
bool SpeechController::Deliver(const std::wstring& text,std::uint64_t now,bool interrupt) {
    try {backend_->Output(text,interrupt);return true;}
    catch(const std::exception& error){pending_=text;pendingInterrupt_=interrupt;Fail("output",error.what(),now);}
    catch(...){pending_=text;pendingInterrupt_=interrupt;Fail("output","unknown error",now);}
    return false;
}
void SpeechController::Output(const std::wstring& text,std::uint64_t now,bool interrupt) {
    lastNow_=now;
    if(text.empty())return;
    // While recovering, only the latest request matters; older selections are stale.
    if(!backend_){if(interrupt||pending_.empty()){pending_=text;pendingInterrupt_=interrupt;}return;}
    Deliver(text,now,interrupt);
}
void SpeechController::Tick(std::uint64_t now) {
    lastNow_=now;
    if(backend_||now<retryAt_)return;
    std::unique_ptr<SpeechBackend> candidate;std::wstring name;
    try {
        candidate=factory_();
        if(!candidate)throw std::runtime_error("The speech backend factory returned no backend");
        name=candidate->Name();
    }catch(const std::exception& error) {
        retryAt_=now+RetryDelayMs;
        Report(std::string("SPEECH_RETRY_FAILED: ")+error.what()+"; next attempt in "+std::to_string(RetryDelayMs)+" ms");
        return;
    }catch(...) {
        retryAt_=now+RetryDelayMs;
        Report("SPEECH_RETRY_FAILED: unknown error; next attempt in "+std::to_string(RetryDelayMs)+" ms");
        return;
    }
    backend_=std::move(candidate);name_=std::move(name);
    Report("SPEECH_RECONNECTED backend="+Ascii(name_));
    if(pending_.empty())return;
    auto text=std::move(pending_);pending_.clear();
    if(Deliver(text,now,pendingInterrupt_))Report("SPEECH_PENDING_DELIVERED: latest request spoken after reconnect");
}
void SpeechController::Stop() {
    pending_.clear();
    if(!backend_)return;
    try {backend_->Stop();}
    catch(const std::exception& error){Fail("stop",error.what(),lastNow_);}
    catch(...){Fail("stop","unknown error",lastNow_);}
}
std::wstring SpeechController::Name() const {return name_;}
}
