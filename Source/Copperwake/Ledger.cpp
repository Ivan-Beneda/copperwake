#include "Ledger.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

namespace Wake
{
namespace
{
constexpr auto routeSection=TEXT("Journey");
constexpr auto settingsSection=TEXT("Preferences");
constexpr auto bestSection=TEXT("Deliveries");
}

FString dialTime(int ticks,bool tenths)
{
    const int minutes=ticks/(60*Hertz);
    const int seconds=(ticks/Hertz)%60;
    const int fraction=ticks%(Hertz)/(Hertz/10);
    if (tenths) return FString::Printf(TEXT("%02d:%02d.%d"),minutes,seconds,fraction);
    return FString::Printf(TEXT("%02d:%02d"),minutes,seconds);
}

void Ledger::read(bool demonstration,bool selfTest)
{
    if (demonstration && !selfTest) return;
    const FString folder=FPaths::ProjectSavedDir()/TEXT("SaveGames");
    if (!IFileManager::Get().MakeDirectory(*folder,true) && !IFileManager::Get().DirectoryExists(*folder))
    {
        fault=true;
        return;
    }
    path=folder/(selfTest?TEXT("CopperwakeInputTest.ini"):TEXT("Copperwake.ini"));
    shelf=folder/(selfTest?TEXT("CopperwakeInputAtlas"):TEXT("CopperwakeAtlas"));
    readBook();
    if (!FPaths::FileExists(path)) return;
    FConfigFile record;
    record.Read(path);
    auto pref=[&](const TCHAR* key,int initial,int minimum=0,int maximum=1)
    {
        int32 value=initial;
        if (!record.GetInt(settingsSection,key,value)) return initial;
        return FMath::Clamp(value,minimum,maximum);
    };
    settings.slovak=pref(TEXT("Slovak"),1)!=0;
    settings.steady=pref(TEXT("LessMotion"),0)!=0;
    settings.invert=pref(TEXT("InvertPitch"),0)!=0;
    settings.assist=pref(TEXT("SofterLandings"),0)!=0;
    settings.tips=pref(TEXT("FieldNotes"),1)!=0;
    settings.timer=pref(TEXT("Stopwatch"),0)!=0;
    settings.sensitivity=pref(TEXT("CameraSpeed"),5,1,10);
    settings.score=pref(TEXT("Music"),6,0,10);
    settings.flightText=pref(TEXT("FlightText"),-1,-1,1);
    settings.effects=pref(TEXT("Effects"),8,0,10);
    auto award=[&](const TCHAR* key,int upper)
    {
        int32 value=0;
        if (!record.GetInt(bestSection,key,value)) return 0;
        return FMath::Clamp(value,0,upper);
    };
    best.fastest=award(TEXT("Fastest"),1000000000);
    best.night=award(TEXT("MoonPost"),1000000000);
    best.allLights=award(TEXT("AllLights"),1000000000);
    best.shards=award(TEXT("Shards"),ShardCount);
    best.rings=award(TEXT("Halos"),GateCount);
    auto journey=[&](const TCHAR* key)
    {
        int32 value=-1;
        if (!record.GetInt(routeSection,key,value)) return -1;
        return value;
    };
    Progress p;
    p.passage=journey(TEXT("Passage"));
    p.camp=journey(TEXT("Camp"));
    p.notes=journey(TEXT("Notes"));
    p.bands=journey(TEXT("Clock"));
    p.shards=uint32(journey(TEXT("Shards")));
    p.rings=uint32(journey(TEXT("Halos")));
    p.rescues=journey(TEXT("Recalls"));
    p.ticks=journey(TEXT("Time"));
    available=journey(TEXT("Active"))==1 && valid(p);
    if (available) last=p;
}

bool Ledger::write()
{
    if (path.IsEmpty()) return !fault;
    if (available && !valid(last)) return false;
    FConfigFile record;
    record.bCanSaveAllSections=true;
    auto save=[&](const TCHAR* section,const TCHAR* key,int value)
    {
        record.SetInt64(section,key,value);
    };
    save(routeSection,TEXT("Active"),available?1:0);
    save(routeSection,TEXT("Passage"),last.passage);
    save(routeSection,TEXT("Camp"),last.camp);
    save(routeSection,TEXT("Notes"),last.notes);
    save(routeSection,TEXT("Clock"),last.bands);
    save(routeSection,TEXT("Shards"),int(last.shards));
    save(routeSection,TEXT("Halos"),int(last.rings));
    save(routeSection,TEXT("Recalls"),last.rescues);
    save(routeSection,TEXT("Time"),last.ticks);
    save(settingsSection,TEXT("Slovak"),settings.slovak);
    save(settingsSection,TEXT("LessMotion"),settings.steady);
    save(settingsSection,TEXT("InvertPitch"),settings.invert);
    save(settingsSection,TEXT("SofterLandings"),settings.assist);
    save(settingsSection,TEXT("FieldNotes"),settings.tips);
    save(settingsSection,TEXT("Stopwatch"),settings.timer);
    save(settingsSection,TEXT("CameraSpeed"),settings.sensitivity);
    save(settingsSection,TEXT("Music"),settings.score);
    save(settingsSection,TEXT("FlightText"),settings.flightText);
    save(settingsSection,TEXT("Effects"),settings.effects);
    save(bestSection,TEXT("Fastest"),best.fastest);
    save(bestSection,TEXT("AllLights"),best.allLights);
    save(bestSection,TEXT("MoonPost"),best.night);
    save(bestSection,TEXT("Shards"),best.shards);
    save(bestSection,TEXT("Halos"),best.rings);
    fault=!record.Write(path,false);
    return !fault;
}

FString Ledger::bookFile(int index) const
{
    return shelf+(index?TEXT("B.sav"):TEXT("A.sav"));
}

void Ledger::readBook()
{
    bool found=false;
    for (int i=0; i<2; ++i)
    {
        const FString file=bookFile(i);
        if (!FPaths::FileExists(file)) continue;
        found=true;
        const int64 size=IFileManager::Get().FileSize(*file);
        if (size<0 || size>FlightBook::MaxBytes) { protectedBook=true; continue; }
        TArray<uint8> data;
        if (!FFileHelper::LoadFileToArray(data,*file)) { protectedBook=true; continue; }
        if (FlightBook::newerFormat(data.GetData(),data.Num())) { protectedBook=true; continue; }
        FlightBook incoming;
        int sequence=0;
        if (incoming.decode(data.GetData(),data.Num(),sequence) && sequence>revision)
        {
            book=MoveTemp(incoming);
            revision=sequence;
            slot=i;
        }
    }
    // Never replace a newer release's save or the only damaged copy.
    protectedBook|=found && slot<0;
    bookFault=protectedBook;
}

bool Ledger::writeBook()
{
    if (shelf.IsEmpty()) return !fault;
    if (protectedBook) return false;
    const auto bytes=book.encode(revision+1);
    const int next=slot==0?1:0;
    const FString file=bookFile(next);
    bookFault=true;
    if (bytes.empty()) return false;
    const auto count=static_cast<int32>(bytes.size());
    if (!FFileHelper::SaveArrayToFile(MakeArrayView(bytes.data(),count),*file)) return false;
    TArray<uint8> checkBytes;
    if (!FFileHelper::LoadFileToArray(checkBytes,*file) || checkBytes.Num()!=count ||
        FMemory::Memcmp(bytes.data(),checkBytes.GetData(),count)!=0) return false;
    slot=next;
    ++revision;
    bookFault=false;
    return true;
}

void Ledger::finishNight(Progress route)
{
    if (!valid(route) || route.passage!=4 || count(route.rings)!=GateCount) return;
    if (!best.night || route.ticks<best.night)
    {
        best.night=route.ticks;
        write();
    }
}

void Ledger::remember(Progress route)
{
    if (!valid(route)) return;
    last=route;
    available=true;
    if (route.passage==4)
    {
        const int shards=count(route.shards),rings=count(route.rings);
        if (!best.fastest || best.fastest>route.ticks) best.fastest=route.ticks;
        if (shards==ShardCount && rings==GateCount && (!best.allLights || best.allLights>route.ticks))
            best.allLights=route.ticks;
        best.shards=FMath::Max(best.shards,shards);
        best.rings=FMath::Max(best.rings,rings);
    }
    write();
}
}
