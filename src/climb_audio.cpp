#include "climb_audio.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <string>
#include <stdexcept>
namespace a11y {
namespace {
void Check(MMRESULT result,const char* operation){if(result!=MMSYSERR_NOERROR)throw std::runtime_error(std::string("Climb audio ")+operation+" failed (Windows code "+std::to_string(result)+")");}
}
struct ClimbAudio::Impl {
    HWAVEOUT device=nullptr;
    WAVEHDR header{};
    PcmWave pcm;
    std::vector<std::int16_t> output;
    bool prepared=false,submitted=false;

    void SetGain(int volume){
        const auto gain=std::clamp(volume,0,100);
        std::transform(pcm.samples.begin(),pcm.samples.end(),output.begin(),[gain](std::int16_t sample){
            return static_cast<std::int16_t>(static_cast<int>(sample)*gain/100);
        });
    }
    void Initialize(const std::filesystem::path& wave,int volume){
        pcm=ReadClimbWave(wave);
        output.resize(pcm.samples.size());
        SetGain(volume);
        WAVEFORMATEX format{};format.wFormatTag=WAVE_FORMAT_PCM;format.nChannels=pcm.channels;
        format.nSamplesPerSec=pcm.rate;format.wBitsPerSample=16;format.nBlockAlign=pcm.channels*2;
        format.nAvgBytesPerSec=pcm.rate*format.nBlockAlign;
        Check(waveOutOpen(&device,WAVE_MAPPER,&format,0,0,CALLBACK_NULL),"opening the default output");
        header.lpData=reinterpret_cast<char*>(output.data());header.dwBufferLength=static_cast<DWORD>(output.size()*sizeof(output[0]));
        Check(waveOutPrepareHeader(device,&header,sizeof(header)),"preparing the supplied sound");prepared=true;
    }
    ~Impl(){
        if(device){waveOutReset(device);if(prepared)waveOutUnprepareHeader(device,&header,sizeof(header));waveOutClose(device);}
    }
};
ClimbAudio::ClimbAudio(const std::filesystem::path& wave,int volume):impl_(std::make_unique<Impl>()){impl_->Initialize(wave,volume);}
ClimbAudio::~ClimbAudio()=default;
void ClimbAudio::SetVolume(int volume){
    // The prepared buffer must be returned by waveOut before scaling it.
    Stop();
    impl_->SetGain(volume);
}
void ClimbAudio::Apply(const ClimbPlan& plan){
    if(!plan.active){Stop();return;}
    if(plan.play){Stop();Check(waveOutWrite(impl_->device,&impl_->header,sizeof(impl_->header)),"playing the supplied sound");impl_->submitted=true;}
}
void ClimbAudio::Stop(){
    if(impl_->submitted){Check(waveOutReset(impl_->device),"stopping the cue");impl_->submitted=false;}
}
bool ClimbAudio::Playing()const{return impl_->submitted&&(impl_->header.dwFlags&WHDR_DONE)==0;}
}
