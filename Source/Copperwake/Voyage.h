#pragma once

#include "OrbitScene.h"
#include "Wayfinder.h"
#include "Folio.h"
#include "Soundstage.h"
#include "InputCoreTypes.h"

class ACopperCanvas;
class ACopperController;
class UCanvas;

namespace Wake
{
enum class Page : uint8
{
    Cover, Letter, Help, Options, Journal, Pause, Night, Expired, Confirm, Play, Delivered, Photo
};

enum class Task : uint8
{
    Depart, Resume, Fresh, Help, Options, Journal, Pause, Restore, Recall,
    Confirm, Leave, Exit, Back, Home, Retry, Language,
    Score, Effects, Sensitivity, Vertical, Motion, Hints, Stopwatch, Assist, Night, LaunchNight
};

struct Item
{
    Task command;
    FString label, value;
    double x,y,w,h;
    bool contains(double mx,double my) const { return mx>=x && mx<x+w && my>=y && my<y+h; }
};

class Voyage
{
public:
    bool open(ACopperController* owner);
    void close();
    void update(double dt);
    void inject();
    void draw(ACopperCanvas& hud,UCanvas& surface);

private:
    ACopperController* player = nullptr;
    OrbitScene scene;
    Folio page;
    Journey trip;
    Wayfinder navigator;
    Ledger ledger;
    Soundstage sound;
    Controls queued;
    Page sheet=Page::Cover, previous=Page::Cover;
    TArray<Item> buttons;
    int selected=0;
    bool inWorld=false,ready=false,session=false,controller=false,hidden=false;
    bool testing=false,sideTrips=false,stills=false,film=false,keyTest=false,cinema=false;
    bool quitPrompt=false,showTurn=false,trial=false,missed=false;
    int frame=0,finishFrame=0,take=0;
    double seconds=0,remainder=0,turnBy=0,tiltBy=0,mouseX=-1,mouseY=-1;
    double entered=0,promptTime=0,flash=0,received=0;
    uint32 events=0;
    bool postcards=false,blank=false;
    double orbit=0,photoPitch=0,photoRange=0,waitImage=0;
    FString banner,savedImage;
    uint32 bannerColor=Paper::Mint;
    bool sk() const { return ledger.settings.slovak; }
    const TCHAR* say(const TCHAR* a,const TCHAR* b) const { return sk()?a:b; }
    FString chapter(int area) const;
    FString heading(int area) const;
    FString job(int area) const;
    void change(Page next);
    void leave();
    void depart(Progress progress,bool night=false);
    void execute(Task action,int sign=1);
    void menuInput();
    void liveInput(double dt);
    void handle(double dt);
    void layout();
    void guide();
    void checkRoute();
    void checkKeys();
    void remember();
    void signal(const FString& text,uint32 tint=Paper::Mint,double duration=1.77);
    void beforeRender(double dt);
    void startPhoto();
    void photoInput(double dt);
    void postcard();
    void drawPhoto();
    void drawCover();
    void drawButtons();
    void drawMenu();
    void drawJournal();
    void drawManual();
    void drawDelivery();
    void drawGuidance();
    void drawCompass();
    void drawFlight();
    void drawLock();
    void drawNotice();
    void drawBanner();
    void drawFieldBar();
    void drawPiano();
    void drawPursuit(const FString& key,const FString& text,uint32 tint=Paper::Gold);
    bool pressed(FKey key) const;
    bool down(FKey key) const;
    double axis(FKey key) const;
    FString captureId() const;
};
}
