#pragma once
#include "climb.h"
#include <memory>
namespace a11y {
// An independent, nonspatial, one-shot Windows output for the supplied WAV.
class ClimbAudio {
public:
    explicit ClimbAudio(const std::filesystem::path& wave,int volume=40);
    ~ClimbAudio();
    ClimbAudio(const ClimbAudio&)=delete;
    ClimbAudio& operator=(const ClimbAudio&)=delete;
    void SetVolume(int volume);
    void Apply(const ClimbPlan& plan);
    void Stop();
    bool Playing()const;
private:
    struct Impl;std::unique_ptr<Impl> impl_;
};
}
