#include "beacon_audio.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <AL/al.h>
#include <AL/alc.h>
#include <AL/alext.h>
#include <algorithm>
#include <stdexcept>
namespace a11y {
struct BeaconAudio::Impl {
    HMODULE module=nullptr;
    ALCdevice* device=nullptr;ALCcontext* context=nullptr;ALCcontext* previous=nullptr;
    ALuint buffer=0,source=0;
    bool loopback=false,active=false,hrtf=false,disconnectSupported=false;
    ULONGLONG connectionChecked=0;
    int spatial=-1;
    std::string description;
#define BEACON_API(name) decltype(&::name) name=nullptr
    BEACON_API(alcOpenDevice);BEACON_API(alcCloseDevice);BEACON_API(alcCreateContext);BEACON_API(alcDestroyContext);
    BEACON_API(alcIsExtensionPresent);BEACON_API(alcGetIntegerv);BEACON_API(alcGetString);BEACON_API(alcGetError);
    BEACON_API(alGenBuffers);BEACON_API(alDeleteBuffers);BEACON_API(alBufferData);BEACON_API(alGenSources);BEACON_API(alDeleteSources);
    BEACON_API(alSourcei);BEACON_API(alSourcef);BEACON_API(alSource3f);BEACON_API(alSourcePlay);BEACON_API(alSourceStop);
    BEACON_API(alListener3f);BEACON_API(alListenerfv);BEACON_API(alDistanceModel);BEACON_API(alDopplerFactor);
    BEACON_API(alGetError);BEACON_API(alIsExtensionPresent);
#undef BEACON_API
    PFNALCSETTHREADCONTEXTPROC setThread=nullptr;PFNALCGETTHREADCONTEXTPROC getThread=nullptr;
    LPALCLOOPBACKOPENDEVICESOFT openLoopback=nullptr;LPALCRENDERSAMPLESSOFT renderSamples=nullptr;
    template<class T>void Load(T& function,const char* name){
        function=reinterpret_cast<T>(GetProcAddress(module,name));
        if(!function)throw std::runtime_error(std::string("OpenAL Soft is missing ")+name);
    }
    void Check(){if(alGetError()!=AL_NO_ERROR)throw std::runtime_error("OpenAL beacon source operation failed");}
    void Current(){if(!setThread(context))throw std::runtime_error("OpenAL beacon thread context failed");}
    void Initialize(const std::filesystem::path& library,int volume,bool offline){
        if(!library.is_absolute())throw std::runtime_error("OpenAL beacon library needs an absolute path");
        module=LoadLibraryExW(library.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        if(!module)throw std::runtime_error("The game-local OpenAL Soft library could not load");
#define LOAD_BEACON(name) Load(name,#name)
        LOAD_BEACON(alcOpenDevice);LOAD_BEACON(alcCloseDevice);LOAD_BEACON(alcCreateContext);LOAD_BEACON(alcDestroyContext);
        LOAD_BEACON(alcIsExtensionPresent);LOAD_BEACON(alcGetIntegerv);LOAD_BEACON(alcGetString);LOAD_BEACON(alcGetError);
        LOAD_BEACON(alGenBuffers);LOAD_BEACON(alDeleteBuffers);LOAD_BEACON(alBufferData);LOAD_BEACON(alGenSources);LOAD_BEACON(alDeleteSources);
        LOAD_BEACON(alSourcei);LOAD_BEACON(alSourcef);LOAD_BEACON(alSource3f);LOAD_BEACON(alSourcePlay);LOAD_BEACON(alSourceStop);
        LOAD_BEACON(alListener3f);LOAD_BEACON(alListenerfv);LOAD_BEACON(alDistanceModel);LOAD_BEACON(alDopplerFactor);
        LOAD_BEACON(alGetError);LOAD_BEACON(alIsExtensionPresent);
#undef LOAD_BEACON
        Load(setThread,"alcSetThreadContext");Load(getThread,"alcGetThreadContext");
        loopback=offline;
        if(offline){Load(openLoopback,"alcLoopbackOpenDeviceSOFT");Load(renderSamples,"alcRenderSamplesSOFT");device=openLoopback(nullptr);}
        else device=alcOpenDevice(nullptr);
        if(!device)throw std::runtime_error("OpenAL Soft could not open an audio output device");
        if(!alcIsExtensionPresent(device,"ALC_SOFT_HRTF")||!alcIsExtensionPresent(device,"ALC_SOFT_output_mode")||
           !alcIsExtensionPresent(device,"ALC_EXT_thread_local_context"))throw std::runtime_error("Required OpenAL HRTF extensions are unavailable");
        std::vector<ALCint> attrs={ALC_FREQUENCY,44100,ALC_HRTF_SOFT,ALC_TRUE,ALC_OUTPUT_MODE_SOFT,ALC_STEREO_HRTF_SOFT};
        if(offline){attrs.insert(attrs.end(),{ALC_FORMAT_CHANNELS_SOFT,ALC_STEREO_SOFT,ALC_FORMAT_TYPE_SOFT,ALC_SHORT_SOFT});}
        attrs.push_back(0);context=alcCreateContext(device,attrs.data());
        if(!context)throw std::runtime_error("OpenAL Soft could not create the stereo HRTF context");
        previous=getThread();Current();
        ALCint enabled=0,mode=0,status=0;alcGetIntegerv(device,ALC_HRTF_SOFT,1,&enabled);alcGetIntegerv(device,ALC_OUTPUT_MODE_SOFT,1,&mode);
        alcGetIntegerv(device,ALC_HRTF_STATUS_SOFT,1,&status);
        hrtf=enabled==ALC_TRUE&&mode==ALC_STEREO_HRTF_SOFT&&
            (status==ALC_HRTF_ENABLED_SOFT||status==ALC_HRTF_REQUIRED_SOFT||status==ALC_HRTF_HEADPHONES_DETECTED_SOFT);
        if(!hrtf||alcGetError(device)!=ALC_NO_ERROR)throw std::runtime_error("OpenAL Soft did not activate HRTF; beacon remains silent");
        if(!alIsExtensionPresent("AL_SOFT_source_spatialize"))throw std::runtime_error("OpenAL Soft cannot separate uncertain proximity from direction");
        const auto* name=alcGetString(device,ALC_DEVICE_SPECIFIER);const auto* filter=alcGetString(device,ALC_HRTF_SPECIFIER_SOFT);
        description=std::string("HRTF_ACTIVE device=")+(name?name:"unknown")+" filter="+(filter?filter:"unknown")+" status="+std::to_string(status);
        disconnectSupported=alcIsExtensionPresent(device,"ALC_EXT_disconnect")==ALC_TRUE;
        alDistanceModel(AL_NONE);alDopplerFactor(0);
        alListener3f(AL_POSITION,0,0,0);const ALfloat orientation[]={0,0,-1,0,1,0};alListenerfv(AL_ORIENTATION,orientation);
        const auto pcm=MakeCyberSleuthBeep();alGenBuffers(1,&buffer);
        alBufferData(buffer,AL_FORMAT_MONO16,pcm.data(),static_cast<ALsizei>(pcm.size()*sizeof(pcm[0])),44100);
        alGenSources(1,&source);alSourcei(source,AL_BUFFER,static_cast<ALint>(buffer));alSourcei(source,AL_SOURCE_RELATIVE,AL_TRUE);
        alSourcei(source,AL_LOOPING,AL_FALSE);alSourcef(source,AL_GAIN,std::clamp(volume,0,100)/100.0f);Check();
    }
    ~Impl(){
        if(context){
            if(setThread&&setThread(context)){if(source&&alDeleteSources)alDeleteSources(1,&source);if(buffer&&alDeleteBuffers)alDeleteBuffers(1,&buffer);setThread(previous);}
            if(alcDestroyContext)alcDestroyContext(context);
        }
        if(device&&alcCloseDevice)alcCloseDevice(device);
        if(module)FreeLibrary(module);
    }
};
BeaconAudio::BeaconAudio(const std::filesystem::path& library,int volume,bool loopback):impl_(std::make_unique<Impl>()){
    impl_->Initialize(library,volume,loopback);
}
BeaconAudio::~BeaconAudio()=default;
bool BeaconAudio::HrtfActive()const{return impl_->hrtf;}
std::string BeaconAudio::Description()const{return impl_->description;}
void BeaconAudio::SetVolume(int volume){
    impl_->Current();
    impl_->alSourcef(impl_->source,AL_GAIN,std::clamp(volume,0,100)/100.0f);
    impl_->Check();
}
void BeaconAudio::Apply(const BeaconPlan& plan){
    if(!plan.active){Stop();return;}impl_->Current();
    const auto now=GetTickCount64();
    if(impl_->disconnectSupported&&now-impl_->connectionChecked>=1000){
        ALCint connected=ALC_FALSE;impl_->alcGetIntegerv(impl_->device,ALC_CONNECTED,1,&connected);impl_->connectionChecked=now;
        if(connected!=ALC_TRUE||impl_->alcGetError(impl_->device)!=ALC_NO_ERROR)throw std::runtime_error("The target beacon audio device was disconnected. Toggle the beacon to retry the current output device");
    }
    const auto spatial=plan.spatial?AL_TRUE:AL_FALSE;
    if(impl_->spatial!=spatial){impl_->alSourcei(impl_->source,AL_SOURCE_SPATIALIZE_SOFT,spatial);impl_->spatial=spatial;}
    impl_->alSource3f(impl_->source,AL_POSITION,plan.x,0,plan.z);
    if(plan.pulse)impl_->alSourcePlay(impl_->source);impl_->Check();impl_->active=true;
}
void BeaconAudio::Stop(){
    if(!impl_->active)return;impl_->Current();impl_->alSourceStop(impl_->source);impl_->Check();impl_->active=false;
}
std::vector<std::int16_t> BeaconAudio::Render(std::uint32_t frames){
    if(!impl_->loopback||frames>441000)throw std::runtime_error("Beacon offline rendering is unavailable or too large");
    impl_->Current();std::vector<std::int16_t> pcm(static_cast<std::size_t>(frames)*2);impl_->renderSamples(impl_->device,pcm.data(),static_cast<ALCsizei>(frames));
    if(impl_->alcGetError(impl_->device)!=ALC_NO_ERROR)throw std::runtime_error("OpenAL beacon loopback render failed");return pcm;
}
}
