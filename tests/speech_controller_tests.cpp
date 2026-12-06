#include "speech_controller.h"
#include <iostream>
#include <stdexcept>
#include <vector>

static void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }

// Scripted fake: each created backend gets an id; failures are injected per call.
struct Script {
    int created=0,factoryCalls=0,stops=0;
    int failNextFactory=0;   // number of upcoming factory calls that throw
    int failNextOutput=0;    // number of upcoming Output calls that throw
    bool failStop=false;
    std::vector<std::wstring> spoken; // "<backend id>:<text>"
    std::vector<bool> interruptions;
    std::vector<std::string> reports;
};
class FakeBackend:public a11y::SpeechBackend {
public:
    FakeBackend(Script& script,int id):script_(script),id_(id){}
    void Output(const std::wstring& text,bool interrupt=true) override {
        if(script_.failNextOutput>0){--script_.failNextOutput;throw std::runtime_error("Prism output failed: backend busy");}
        script_.spoken.push_back(std::to_wstring(id_)+L":"+text);
        script_.interruptions.push_back(interrupt);
    }
    void Stop() override {++script_.stops;if(script_.failStop)throw std::runtime_error("Prism stop failed");}
    std::wstring Name() const override {return L"Fake"+std::to_wstring(id_);}
private:
    Script& script_;int id_;
};
static a11y::SpeechController::Factory MakeFactory(Script& script) {
    return [&script]()->std::unique_ptr<a11y::SpeechBackend> {
        ++script.factoryCalls;
        if(script.failNextFactory>0){--script.failNextFactory;throw std::runtime_error("Prism found no available speech backend");}
        return std::make_unique<FakeBackend>(script,++script.created);
    };
}
static a11y::SpeechController::Reporter MakeReporter(Script& script) {
    return [&script](const std::string& message){script.reports.push_back(message);};
}
static bool Reported(const Script& script,const char* fragment) {
    for(const auto& line:script.reports)if(line.find(fragment)!=std::string::npos)return true;
    return false;
}

int main() {
    try {
        {   // Optional beacon notices cannot preempt current UI speech.
            Script s;a11y::SpeechController c(MakeFactory(s),MakeReporter(s));
            c.Output(L"Target name",100);c.Output(L"Direction uncertain",180,false);
            require(s.interruptions.size()==2&&s.interruptions[0]&&!s.interruptions[1],"Beacon notices must queue without interrupting native reader speech");
            s.failNextOutput=1;c.Output(L"Audio error",200,false);c.Tick(1200);
            require(!s.interruptions.back(),"Recovery must retain the noninterrupting request flag");
            s.failNextOutput=1;c.Output(L"New target",1300);c.Output(L"Optional proximity notice",1380,false);c.Tick(2300);
            require(s.spoken.back()==L"3:New target"&&s.interruptions.back(),"An optional beacon notice cannot replace a pending native selection during recovery");
        }
        {   // Initial dependency failure stays explicit.
            Script s;s.failNextFactory=1;bool threw=false;
            try{a11y::SpeechController c(MakeFactory(s),MakeReporter(s));}catch(const std::exception&){threw=true;}
            require(threw,"Initial backend creation failure must throw");
            Script n;bool nullThrew=false;
            try{a11y::SpeechController c([]{return std::unique_ptr<a11y::SpeechBackend>();});}catch(const std::exception&){nullThrew=true;}
            require(nullThrew,"A factory returning no backend at startup must throw");
        }
        {   // One transient output failure recovers without a process restart.
            Script s;a11y::SpeechController c(MakeFactory(s),MakeReporter(s));
            require(c.Name()==L"Fake1","Initial backend name is exposed");
            c.Output(L"Start",0);
            require(s.spoken.size()==1&&s.spoken[0]==L"1:Start","Healthy output is delivered immediately");
            s.failNextOutput=1;
            c.Output(L"Options",100); // must not throw
            require(!c.Available()&&c.Name().empty(),"A failed backend is torn down");
            require(Reported(s,"Prism output failed: backend busy"),"The concrete output error is reported");
            c.Tick(1099);
            require(s.factoryCalls==1,"No reconnect before the retry delay");
            c.Tick(1100);
            require(s.factoryCalls==2&&c.Available()&&c.Name()==L"Fake2","Reconnect after the retry delay");
            require(s.spoken.size()==2&&s.spoken[1]==L"2:Options","Pending request is delivered once on reconnect");
            require(Reported(s,"Fake2"),"The new backend is reported");
            c.Tick(5000);
            require(s.spoken.size()==2,"Pending request is not replayed again");
        }
        {   // Repeated initialization failures obey the delay.
            Script s;a11y::SpeechController c(MakeFactory(s),MakeReporter(s));
            s.failNextOutput=1;c.Output(L"A",0);
            s.failNextFactory=2;
            c.Tick(1000);require(s.factoryCalls==2&&!c.Available(),"First retry attempt at the delay fails");
            c.Tick(1500);require(s.factoryCalls==2,"No retry before another full delay");
            c.Tick(2000);require(s.factoryCalls==3&&!c.Available(),"Second retry attempt fails");
            require(Reported(s,"Prism found no available speech backend"),"Retry failures are reported");
            c.Tick(2999);require(s.factoryCalls==3,"Delay restarts after each failed attempt");
            c.Tick(3000);require(s.factoryCalls==4&&c.Available(),"Third attempt succeeds");
            require(s.spoken.size()==1&&s.spoken[0]==L"2:A","Latest pending request is spoken after recovery");
        }
        {   // Latest selection replaces stale ones while recovering.
            Script s;a11y::SpeechController c(MakeFactory(s),MakeReporter(s));
            s.failNextOutput=1;c.Output(L"Online Modes",0);
            c.Output(L"Offline Modes",200);c.Output(L"Story Mode",300);
            c.Tick(1000);
            require(s.spoken.size()==1&&s.spoken[0]==L"2:Story Mode","Only the latest request is spoken after reconnect");
        }
        {   // A failed delivery on reconnect keeps only the latest request and waits again.
            Script s;a11y::SpeechController c(MakeFactory(s),MakeReporter(s));
            s.failNextOutput=2;c.Output(L"First",0);
            c.Tick(1000);require(!c.Available()&&s.factoryCalls==2,"Delivery failure after reconnect tears the new backend down");
            c.Output(L"Second",1200);
            c.Tick(1999);require(s.factoryCalls==2,"Delay restarts after a delivery failure");
            c.Tick(2000);require(s.spoken.size()==1&&s.spoken[0]==L"3:Second","Latest request wins after repeated failure");
        }
        {   // Stop clears pending speech; reconnect stays silent.
            Script s;a11y::SpeechController c(MakeFactory(s),MakeReporter(s));
            s.failNextOutput=1;c.Output(L"Stale",0);
            c.Stop();
            c.Tick(1000);
            require(c.Available()&&s.spoken.empty(),"Reconnect after Stop must not emit stale speech");
            c.Stop();require(s.stops==1,"Stop reaches a healthy backend");
            s.failStop=true;c.Stop();
            require(!c.Available()&&Reported(s,"Prism stop failed"),"A failing Stop is contained, reported and recovered later");
            c.Tick(1000);require(!c.Available(),"Stop failure also waits for the retry delay");
        }
        {   // Reporter failures cannot break recovery.
            Script s;
            a11y::SpeechController c(MakeFactory(s),[](const std::string&){throw std::runtime_error("log sink failed");});
            s.failNextOutput=1;c.Output(L"Hello",0);
            c.Tick(1000);
            require(c.Available()&&s.spoken.size()==1&&s.spoken[0]==L"2:Hello","Recovery continues when the reporter throws");
        }
        {   // Empty requests neither speak nor replace pending speech.
            Script s;a11y::SpeechController c(MakeFactory(s),MakeReporter(s));
            s.failNextOutput=1;c.Output(L"Keep",0);c.Output(L"",10);c.Tick(1000);
            require(s.spoken.size()==1&&s.spoken[0]==L"2:Keep","Empty text is ignored");
        }
        std::cout << "Speech controller checks passed\n";
    } catch (const std::exception& error) { std::cerr << error.what() << '\n';return 1; }
}
