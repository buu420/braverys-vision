#pragma once
#include "beacon.h"
#include <filesystem>
#include <memory>
#include <string>
namespace a11y {
class BeaconAudio {
public:
    explicit BeaconAudio(const std::filesystem::path& library,int volume=40,bool loopback=false);
    ~BeaconAudio();
    BeaconAudio(const BeaconAudio&)=delete;
    BeaconAudio& operator=(const BeaconAudio&)=delete;
    bool HrtfActive()const;
    std::string Description()const;
    void SetVolume(int volume);
    void Apply(const BeaconPlan& plan);
    void Stop();
    // Offline integration testing through OpenAL's real stereo renderer.
    std::vector<std::int16_t> Render(std::uint32_t frames);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
