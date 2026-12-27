#pragma once

#include "CoreMinimal.h"
#include "FlightBook.h"

namespace Wake
{
struct Settings
{
    bool slovak=true, steady=false, invert=false, tips=true, timer=false, assist=false;
    int score=6,effects=8,sensitivity=5;
    int flightText=-1; // automatic until the player chooses normal or large
};

struct Record
{
    int fastest=0,allLights=0,shards=0,rings=0,night=0;
};

// Keep the original day delivery and preferences in their compatible INI.
// Route progress occupies two independent, alternating local slots.
class Ledger
{
public:
    Progress last;
    Settings settings;
    Record best;
    FlightBook book;
    bool available=false, fault=false, bookFault=false;
    bool resume() const { return available && last.passage<4; }
    void read(bool demonstration,bool selfTest);
    bool write();
    bool writeBook();
    void remember(Progress route);
    void finishNight(Progress route);
private:
    FString path, shelf;
    int revision=0, slot=-1;
    bool protectedBook=false;
    void readBook();
    FString bookFile(int index) const;
};

FString dialTime(int ticks,bool tenths=true);
}
