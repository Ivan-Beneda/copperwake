#pragma once

#include "CoreMinimal.h"
#include "Journey.h"

namespace Wake
{
struct Settings
{
    bool slovak=true, steady=false, invert=false, tips=true, timer=false, assist=false;
    int score=6,effects=8,sensitivity=5;
};

struct Record
{
    int fastest=0,allLights=0,shards=0,rings=0,night=0;
};

// One local save in this game's Saved/SaveGames folder. Only the last safe
// floor and puzzle state are restored. Replaying keeps the personal records.
class Ledger
{
public:
    Progress last;
    Settings settings;
    Record best;
    bool available=false, fault=false;
    bool resume() const { return available && last.passage<4; }
    void read(bool demonstration,bool selfTest);
    bool write();
    void remember(Progress route);
    void finishNight(Progress route);
private:
    FString path;
};

FString dialTime(int ticks,bool tenths=true);
}
