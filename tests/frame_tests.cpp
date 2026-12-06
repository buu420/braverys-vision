#include "frame.h"
#include <iostream>
#include <stdexcept>
#include <thread>
#include <atomic>
using namespace a11y;
static void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
static NativePane digit(std::uintptr_t id,int value){NativePane p;p.pointer=id;p.path=std::to_string(id);p.displayedValue=value;return p;}
static int number(const std::vector<NativePane>& panes){int value=0;for(const auto& p:panes)if(p.pointer<=4)value=value*10+p.displayedValue;return value;}
int main(){try{
    {
    FrameStore paired;NativeDialogReceipt notice;notice.owner=1000;notice.epoch=1;notice.selection=0;notice.submitted=true;
    paired.Begin();paired.Record(digit(1,1));paired.Complete(100,notice);
    paired.Begin();paired.Record(digit(1,2));auto between=paired.SnapshotFrame(101);
    require(between.panes.size()==1&&between.panes[0].displayedValue==1&&between.dialog.epoch==1&&between.dialog.selection==0,
        "Dialog text and native selection must remain paired with the last completed build during a new draw");
    notice.epoch=2;notice.selection=1;paired.Complete(102,notice);auto complete=paired.SnapshotFrame(102);
    require(complete.panes[0].displayedValue==2&&complete.dialog.epoch==2&&complete.dialog.selection==1,
        "Publishing a dialog must replace its native receipt and text panes together");
    auto expired=paired.SnapshotFrame(223);require(expired.panes.empty()&&!expired.dialog.submitted,
        "A stopped renderer must expire dialog metadata together with its words");
    }
    FrameStore frames;require(frames.Snapshot(100).empty(),"An uncompleted initial frame must remain unreadable");
    frames.Begin();frames.Record(digit(1,1));frames.Record(digit(2,7));frames.Record(digit(3,0));frames.Record(digit(4,0));frames.Record(digit(5,9));frames.Complete(100);
    require(number(frames.Snapshot(100))==1700,"The first completed number must be readable");
    frames.Begin();frames.Record(digit(4,9));frames.Record(digit(3,9));
    require(number(frames.Snapshot(101))==1700,"Reading between digit draws must retain the previous completed frame, never mixed 1799");
    frames.Record(digit(2,6));frames.Record(digit(1,1));frames.Complete(102);
    require(number(frames.Snapshot(102))==1699,"Publishing must replace all digits atomically");
    require(frames.Snapshot(102).size()==4,"A pane omitted from this frame must disappear, including hidden leading digits and old cursors");
    require(number(frames.Snapshot(101))==1699,"Publication after the worker's clock sample must count as fresh");
    frames.Begin();frames.Record(digit(1,8));frames.Discard();
    require(number(frames.Snapshot(103))==1699,"An interrupted draw cannot publish partial values");
    require(frames.Snapshot(223).empty(),"A stopped renderer must expire its completed snapshot");
    std::atomic<bool> running{true},bad{false};
    std::thread worker([&](){while(running){auto snapshot=frames.Snapshot(103,100000);if(snapshot.empty())continue;auto n=number(snapshot);if(n!=1700&&n!=1699)bad=true;}});
    for(int f=0;f<500;++f){frames.Begin();frames.Record(digit(4,f%2?0:9));std::this_thread::yield();frames.Record(digit(3,f%2?0:9));frames.Record(digit(2,f%2?7:6));frames.Record(digit(1,1));frames.Complete(103);}
    running=false;worker.join();require(!bad,"Concurrent readers must only observe whole published frames");
    std::cout<<"Completed native frame publication checks passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
