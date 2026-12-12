#pragma once

#include "Ledger.h"
#include "Score.h"

class APlayerController;
class UAudioComponent;
class USoundWaveProcedural;

namespace Wake
{
class Soundstage
{
public:
    void open(APlayerController* owner,bool audio,bool record);
    void close();
    void click(bool accept);
    void play(const Journey& run,uint32 events);
    void update(const Journey& run,const Settings& settings,bool menu,bool paused);
    bool write(const FString& prefix,int frameCount);
private:
    Score mixer;
    UAudioComponent* component=nullptr;
    USoundWaveProcedural* pipe=nullptr;
    TArray<int16> samples;
    TArray<uint8> recording;
    bool capture=false;
};
}
