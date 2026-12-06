#include "frame.h"
#include <algorithm>
namespace a11y {
void FrameStore::Begin(){std::lock_guard<std::mutex> lock(mutex_);pending_.clear();capturing_=true;}
void FrameStore::Record(NativePane pane){std::lock_guard<std::mutex> lock(mutex_);if(capturing_)pending_[pane.pointer]=std::move(pane);}
void FrameStore::Complete(std::uint64_t now,const NativeDialogReceipt& dialog){
    std::lock_guard<std::mutex> lock(mutex_);if(!capturing_)return;
    std::vector<NativePane> next;next.reserve(pending_.size());
    for(auto& entry:pending_)next.push_back(std::move(entry.second));
    std::sort(next.begin(),next.end(),[](const auto& a,const auto& b){return a.path<b.path;});
    completed_.swap(next);
    completedDialog_=dialog;
    pending_.clear();capturing_=false;completedAt_=now;
}
void FrameStore::Discard(){std::lock_guard<std::mutex> lock(mutex_);pending_.clear();capturing_=false;}
std::vector<NativePane> FrameStore::Snapshot(std::uint64_t now,std::uint64_t maxAge)const{
    std::lock_guard<std::mutex> lock(mutex_);
    // A publication may acquire this mutex after the caller sampled its clock.
    // That new frame is fresh even when its timestamp is slightly later.
    return completedAt_&&(now<completedAt_||now-completedAt_<=maxAge)?completed_:std::vector<NativePane>{};
}
NativeUiFrame FrameStore::SnapshotFrame(std::uint64_t now,std::uint64_t maxAge)const{
    std::lock_guard<std::mutex> lock(mutex_);
    return completedAt_&&(now<completedAt_||now-completedAt_<=maxAge)?NativeUiFrame{completed_,completedDialog_}:NativeUiFrame{};
}
}
