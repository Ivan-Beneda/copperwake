#include "Voyage.h"
#include "CopperMode.h"
#include "Engine/Canvas.h"
#include "HAL/PlatformMisc.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Wake
{
bool Voyage::open(ACopperController* owner)
{
    player=owner;
    const auto* flags=FCommandLine::Get();
    int savePass=0;
    if (FParse::Value(flags,TEXT("CopperSavePass="),savePass))
    {
        FString userDir;
        const bool isolated=FParse::Param(flags,TEXT("NullRHI")) &&
                            FParse::Value(flags,TEXT("UserDir="),userDir) && !userDir.IsEmpty();
        const bool ok=isolated && checkSave(savePass);
        UE_LOG(LogTemp,Display,TEXT("COPPER: local save pass %d, result %d"),savePass,int(ok));
        FPlatformMisc::RequestExitWithStatus(false,ok?0:48);
        return true;
    }
    film=FParse::Param(flags,TEXT("CopperFilm"));
    stills=FParse::Param(flags,TEXT("CopperFrames"));
    postcards=FParse::Param(flags,TEXT("CopperPostcards")) && !film;
    cinema=FParse::Param(flags,TEXT("CopperClean")) || postcards;
    sideTrips=FParse::Param(flags,TEXT("CopperAll"));
    keyTest=FParse::Param(flags,TEXT("CopperKeys"));
    courseTest=FParse::Param(flags,TEXT("CopperCourses")) && !keyTest && !film && !postcards;
    whaleTest=FParse::Param(flags,TEXT("CopperWhale")) && !courseTest && !keyTest && !postcards;
    testing=FParse::Param(flags,TEXT("CopperCheck")) || stills || film || keyTest || postcards || courseTest || whaleTest;
    if (whaleTest && FParse::Value(flags,TEXT("CopperFlight="),trialFlight))
        trialFlight=FMath::Clamp(trialFlight-1,0,FlightCount-1);
    if (whaleTest && film && trialFlight<0) trialFlight=0;
    excerpts=whaleTest && film && sideTrips && FParse::Param(flags,TEXT("CopperExcerpts"));
    large=FParse::Param(flags,TEXT("CopperLarge"));
    inWorld=!FParse::Param(flags,TEXT("nullrhi"));
    hidden=testing || !inWorld || FParse::Param(flags,TEXT("RenderOffscreen"));
    FParse::Value(flags,TEXT("CopperTake="),take);
    trial=testing && !keyTest && !courseTest && !whaleTest && FParse::Param(flags,TEXT("CopperNight"));
    navigator=Wayfinder(sideTrips);
    if (testing && !keyTest) frame=-71;
    FString inputDir;
    reloadTest=stills && inWorld && !film && !keyTest && !courseTest && !whaleTest &&
               FParse::Param(flags,TEXT("CopperReload")) &&
               FParse::Value(flags,TEXT("UserDir="),inputDir) && !inputDir.IsEmpty();
    ledger.read(testing,keyTest || reloadTest);
    if (keyTest)
    {
        ledger.settings=Settings{};
        ledger.available=false;
        ledger.best=Record{};
        ledger.book=FlightBook{};
    }
    else if (!large && ledger.settings.flightText>=0)
    {
        large=ledger.settings.flightText>0;
        sizeChosen=true;
    }
    if (!keyTest && FParse::Param(flags,TEXT("CopperEN"))) ledger.settings.slovak=false;
    if (FParse::Param(flags,TEXT("CopperSK"))) ledger.settings.slovak=true;
    if (inWorld)
    {
        if (!page.open() || !scene.build(owner)) return false;
        UE_LOG(LogTemp,Display,TEXT("COPPER: opened world with %d triangles in %d batches"),
               scene.stats().triangles,scene.stats().batches);
        scene.show(trip,0,0,true,false,0,0,false);
    }
    const bool audio=inWorld && !FParse::Param(flags,TEXT("nosound"));
    sound.open(owner,audio,film);
    ready=true;
    bookFocus=ledger.book.focus();
    if (reloadTest) { change(Page::RoutesBook); selected=bookFocus; }
    else if (whaleTest) prepareBook();
    else change(courseTest?Page::PostOffice:trial?Page::Night:Page::Cover);
    return true;
}

void Voyage::close()
{
    if (ready && !testing && session && !trip.training() && !trip.completed() && !trip.night) remember();
    ready=false;
    sound.close();
    if (inWorld) { scene.close(); page.close(); }
}

void Voyage::remember()
{
    if (trip.training()) return;
    if (trip.onTrail())
    {
        if ((!testing || keyTest) && ledger.book.mark(trip)) ledger.writeBook();
        return;
    }
    if (trip.night)
    {
        if (trip.completed()) ledger.finishNight(trip.save);
    }
    else if (!testing || keyTest) ledger.remember(trip.save);
}

void Voyage::signal(const FString& text,uint32 tint,double duration)
{
    banner=text;
    bannerColor=tint;
    promptTime=duration;
}

void Voyage::handle(double dt)
{
    const bool autoPause=sheet==Page::Play && !hidden && !FApp::HasFocus();
    if (autoPause)
    {
        remember();
        change(Page::Pause);
        return;
    }
    // Switch the on-screen controls on the same frame as the first press.
    if (pressed(EKeys::Gamepad_DPad_Up) || pressed(EKeys::Gamepad_DPad_Down) ||
        pressed(EKeys::Gamepad_DPad_Left) || pressed(EKeys::Gamepad_DPad_Right) ||
        pressed(EKeys::Gamepad_Special_Left) || pressed(EKeys::Gamepad_Special_Right) ||
        pressed(EKeys::Gamepad_FaceButton_Bottom) || pressed(EKeys::Gamepad_FaceButton_Right) ||
        pressed(EKeys::Gamepad_FaceButton_Top) || pressed(EKeys::Gamepad_FaceButton_Left) ||
        pressed(EKeys::Gamepad_LeftShoulder) || pressed(EKeys::Gamepad_RightShoulder))
        controller=true;
    else if (pressed(EKeys::LeftMouseButton) || pressed(EKeys::Up) || pressed(EKeys::Down) ||
             pressed(EKeys::Left) || pressed(EKeys::Right) || pressed(EKeys::Enter) ||
             pressed(EKeys::Escape) || pressed(EKeys::L) || pressed(EKeys::Tab) ||
             pressed(EKeys::P) || pressed(EKeys::R) || pressed(EKeys::H) || pressed(EKeys::C) ||
             pressed(EKeys::W) || pressed(EKeys::A) || pressed(EKeys::S) || pressed(EKeys::D) ||
             pressed(EKeys::G) || pressed(EKeys::E) || pressed(EKeys::SpaceBar))
        controller=false;
    if (pressed(EKeys::T) && sheet!=Page::Photo)
    {
        execute(Task::Large);
        controller=false;
        sound.click(false);
    }
    if (sheet==Page::Photo)
    {
        photoInput(dt);
        return;
    }
    if (sheet!=Page::Play)
    {
        menuInput();
        return;
    }
    liveInput(dt);
    if (sheet!=Page::Play) return;
    remainder+=dt;
    while (remainder>=Step)
    {
        trip.relaxed=ledger.settings.assist;
        // The key check flies up to the chart with ordinary pilot inputs,
        // then hands the controls back to the controller's key stream.
        if (keyTest && frame>=547 && trip.onTrail() && !trip.arranging && !chartFrame)
            trip.tick(navigator.drive(trip));
        else trip.tick(queued);
        if (trip.training()) currentTrace.push(trip);
        events|=trip.events;
        const Point move=queued.movement;
        const bool glide=queued.hold;
        queued=Controls{};
        queued.movement=move;
        queued.hold=glide;
        remainder-=Step;
    }
}

void Voyage::beforeRender(double dt)
{
    promptTime=towards(promptTime,0,dt);
    received=towards(received,0,dt);
    flash=towards(flash,0,dt);
    if (events&(Pickup|Ring|Stamp)) received=.48;
    if (events&Stamp)
    {
        promptTime=0;
        if (race)
        {
            difference=trip.stampTick-ledger.book.fastTrace[trip.course].splits[trip.stamped-1];
            if (!trip.posted()) signal(splitMessage(),difference<=0?Paper::Mint:Paper::Gold,.87);
        }
        if (trip.posted())
        {
            if (ledger.book.stamp(trip,currentTrace)) ledger.writeBook();
            change(Page::Receipt);
        }
    }
    if (trip.onTrail()) trailEvents();
    if (!trip.onTrail() && (events&Miss))
    {
        signal(trip.save.notes?say(TEXT("Pokračuj druhým tónom"),TEXT("Continue with the second note")):
                   say(TEXT("Skús melódiu od začiatku"),TEXT("Try the melody from the start")),
               Paper::Coral,1.3);
    }
    if (events&Activate)
    {
        flash=ledger.settings.steady?0:.481;
        if (!trip.completed()) signal(chapter(trip.save.passage),Paper::Gold,1.997);
    }
    else if (events&Ring)
        signal(say(TEXT("Letový kruh"),TEXT("Flight halo")),Paper::Mint,1.023);
    else if (!trip.onTrail() && (events&Pickup) && trip.pulse>=0)
    {
        const int stop=Shards[trip.pulse].floor;
        if (stop>=21 || trip.pulse==9 || trip.pulse==14)
            signal(trip.night?say(TEXT("Tajný úlomok    +4 s"),TEXT("Hidden shard    +4 s")):
                       say(TEXT("Tajný úlomok"),TEXT("Hidden shard")),0xffb6c4,1.224);
    }
    if (events&GateMiss) missed=true;
    if (events&Recover) promptTime=0;
    if (events&Reappear)
    {
        signal(say(TEXT("Späť na bezpečnej plošine"),TEXT("Back at the last landing")),Paper::Mint,1.37);
        scene.resetCamera();
        if (missed)
        {
            signal(say(TEXT("Preleť stredom kruhu"),TEXT("Fly through the halo")),Paper::Coral,2.38);
            missed=false;
        }
        else if (trip.save.rescues==2 && !ledger.settings.assist)
            signal(say(TEXT("V nastaveniach si môžeš uľahčiť pristátia"),
                       TEXT("Options include softer landings")),Paper::Mint,3.8);
    }
    if (!(events&Finish) && events&(Saved|Chime|Rotate|Ring|Reappear|Pickup)) remember();
    if (events&Finish)
    {
        if (testing && !keyTest && !trip.night && !trip.onTrail()) ledger.remember(trip.save);
        remember();
        promptTime=0;
    }
    if (trip.expired() && sheet==Page::Play) change(Page::Expired);
    if (trip.completed() && trip.finishTime>(trip.onTrail()?2.813:1.615) && sheet==Page::Play)
        change(trip.onTrail()?Page::WhaleResult:Page::Delivered);
    sound.play(trip,events);
}

void Voyage::update(double dt)
{
    if (!ready) return;
    ++frame;
    dt=testing ? 1./30 : limit(dt,0.,.086);
    turnBy=tiltBy=0;
    showTurn=false;
    events=0;
    if (reloadTest) driveReload();
    else if (testing && !keyTest) guide();
    else handle(dt);
    const bool paused=session && sheet!=Page::Play && sheet!=Page::Delivered && sheet!=Page::WhaleResult;
    const double playTime=paused ? 0 : dt;
    seconds+=playTime;
    entered+=dt;
    if (!paused) beforeRender(dt);
    if (inWorld && !paused)
    {
        const auto* rival=trip.training() && race && showBird && !trip.posted()?&ledger.book.fastTrace[trip.course]:nullptr;
        scene.bird(rival,trip,ledger.settings.steady);
        scene.show(trip,seconds,playTime,!session,ledger.settings.steady,turnBy,tiltBy,showTurn,sheet==Page::Night);
    }
    sound.update(trip,ledger.settings,!session,paused);
    if (postcards && inWorld) postcard();
    if (reloadTest) checkReload();
    else if (keyTest) checkKeys();
    else if (courseTest) checkRuns();
    else if (whaleTest) checkWhale();
    else if (testing) checkRoute();
}

void Voyage::draw(ACopperCanvas& hud,UCanvas& surface)
{
    if (!ready || cinema || !inWorld) return;
    page.begin(hud,surface);
    layout();
    if (sheet==Page::Photo) { drawPhoto(); return; }
    if (sheet==Page::Play)
    {
        if (!trip.completed())
        {
            if (trip.arranging && trip.onTrail()) drawChart();
            else if (trip.onTrail()) { drawTrail(); drawLift(); }
            else if (trip.arranging) drawLock();
            else drawFlight();
        }
        if (!trip.arranging) drawBanner();
    }
    else
    {
        if (sheet==Page::Cover) drawCover();
        else if (sheet==Page::RoutesBook) drawAtlas();
        else if (sheet==Page::Journal && trip.onTrail()) drawTrailJournal();
        else if (sheet==Page::Delivered) drawDelivery();
        else drawMenu();
        drawButtons();
    }
    drawNotice();
}
}
