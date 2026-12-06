#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
namespace a11y {
// A speech output device. The runtime adapter wraps PrismSession behind this
// interface; failures are reported by throwing from Output or Stop.
class SpeechBackend {
public:
    virtual ~SpeechBackend()=default;
    virtual void Output(const std::wstring& text,bool interrupt=true)=0;
    virtual void Stop()=0;
    virtual std::wstring Name() const=0;
};
// Keeps speech alive across transient backend failures. Not thread-safe: the
// runtime loop owns the controller and calls every method from one thread.
class SpeechController {
public:
    using Factory=std::function<std::unique_ptr<SpeechBackend>()>;
    using Reporter=std::function<void(const std::string&)>;
    static constexpr std::uint64_t RetryDelayMs=1000;
    // Creates the initial backend. Throws if it cannot be created, so a missing
    // speech dependency at startup stays an explicit failure.
    explicit SpeechController(Factory factory,Reporter reporter={});
    // Speaks now, or keeps only this latest request while the backend recovers.
    void Output(const std::wstring& text,std::uint64_t now,bool interrupt=true);
    // Recreates a failed backend once the retry delay has passed, then speaks
    // the latest pending request once.
    void Tick(std::uint64_t now);
    // Silences current speech and discards any pending request.
    void Stop();
    // Name of the active backend; empty while recovering.
    std::wstring Name() const;
    bool Available() const {return backend_!=nullptr;}
private:
    void Report(const std::string& message) const noexcept;
    void Fail(const std::string& operation,const std::string& error,std::uint64_t now);
    bool Deliver(const std::wstring& text,std::uint64_t now,bool interrupt=true);
    Factory factory_;
    Reporter reporter_;
    std::unique_ptr<SpeechBackend> backend_;
    std::wstring name_;
    std::wstring pending_;
    bool pendingInterrupt_=true;
    std::uint64_t retryAt_=0;
    std::uint64_t lastNow_=0; // latest time seen; Stop() has no clock argument
};
}
