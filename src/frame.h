#pragma once
#include "pane.h"
#include <mutex>
#include <unordered_map>
namespace a11y {
// One writer captures a UI draw pass. Readers may run between any two draws.
class FrameStore {
public:
    void Begin();
    void Record(NativePane pane);
    void Complete(std::uint64_t now,const NativeDialogReceipt& dialog={});
    void Discard();
    std::vector<NativePane> Snapshot(std::uint64_t now,std::uint64_t maxAge=120)const;
    NativeUiFrame SnapshotFrame(std::uint64_t now,std::uint64_t maxAge=120)const;
private:
    mutable std::mutex mutex_;
    std::unordered_map<std::uintptr_t,NativePane> pending_;
    std::vector<NativePane> completed_;
    NativeDialogReceipt completedDialog_;
    std::uint64_t completedAt_=0;
    bool capturing_=false;
};
}
