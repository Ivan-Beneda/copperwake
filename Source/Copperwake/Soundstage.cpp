#include "Soundstage.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

namespace Wake
{
void Soundstage::open(APlayerController* owner,bool audio,bool record)
{
    capture=record;
    if (!audio || capture) return;
    component=NewObject<UAudioComponent>(owner);
    component->bAutoDestroy=false;
    component->bAutoActivate=false;
    component->bAllowSpatialization=false;
    component->bIsUISound=true;
    component->RegisterComponent();
    pipe=NewObject<USoundWaveProcedural>(component);
    pipe->NumChannels=2;
    pipe->SetSampleRate(Score::Rate);
    pipe->bLooping=false;
    pipe->Duration=INDEFINITELY_LOOPING_DURATION;
    component->SetSound(pipe);
}

void Soundstage::close()
{
    if (IsValid(component))
    {
        component->Stop();
        component->DestroyComponent();
    }
    component=nullptr;
    pipe=nullptr;
    recording.Reset();
}

void Soundstage::click(bool accept)
{
    if (pipe || capture) mixer.click(accept);
}

void Soundstage::play(const Journey& run,uint32 events)
{
    if ((pipe || capture) && events) mixer.play(run,events);
}

void Soundstage::update(const Journey& run,const Settings& settings,bool menu,bool paused)
{
    if (!pipe && !capture) return;
    if (menu && capture) return;
    constexpr int stride=2*sizeof(int16);
    const int available=pipe?pipe->GetAvailableAudioByteCount()/stride:0;
    const int frames=capture?Score::Rate/30:Score::Rate/11-available;
    if (frames<64) return;
    samples.SetNumUninitialized(frames*2);
    mixer.mix(samples.GetData(),frames,settings.score*.1,settings.effects*.1,
              run.onTrail()?run.flight/3:run.save.passage,paused?0:run.wing,menu||paused,
              run.night || (run.onTrail() && run.flight>=9));
    const auto* pcm=reinterpret_cast<const uint8*>(samples.GetData());
    if (capture) recording.Append(pcm,frames*stride);
    if (pipe)
    {
        pipe->QueueAudio(pcm,frames*stride);
        if (!component->IsPlaying()) component->Play();
    }
}

bool Soundstage::write(const FString& prefix,int frameCount)
{
    if (!capture) return true;
    const int bytes=frameCount*(Score::Rate/30)*4;
    if (recording.Num()<bytes) return false;
    const auto file=FPaths::ScreenShotDir()/(prefix+TEXT(".pcm"));
    return FFileHelper::SaveArrayToFile(MakeArrayView(recording.GetData(),bytes),*file);
}
}
