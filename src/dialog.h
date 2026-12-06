#pragma once
#include "pane.h"
namespace a11y {
// Access is serialized by the engine adapter. No native text is stored here.
class DialogTracker {
public:
    void Observe(const NativeDialogState& update);
    NativeDialogReceipt Bind(const NativeDialogState& current,bool submitted,std::uint64_t now);
    void Finish(NativeDialogReceipt& receipt,bool bodySeen);
private:
    NativeDialogState latest_;
    std::uint64_t serial_=0,lastBoundSerial_=0,epoch_=0,nextEpoch_=0,missingEpoch_=0;
    std::uintptr_t missingOwner_=0;
    std::uint32_t missing_=0;
};
bool DialogInputReady(const NativeDialogState& state);
std::string DialogBodyPath(const NativeDialogState& state);
bool DialogBodyMatches(const NativePane& pane,const NativeDialogReceipt& dialog);
class DialogBodyCapture {
public:
    void Record(const NativePane& pane,const NativeDialogReceipt& dialog);
    bool Ready()const {return bound_&&!ambiguous_;}
private:
    std::uintptr_t pathPointer_=0;
    bool bound_=false,ambiguous_=false;
};
ScreenSnapshot CommonDialogScreen(const std::vector<NativePane>& panes,const NativeDialogReceipt& dialog);
}
