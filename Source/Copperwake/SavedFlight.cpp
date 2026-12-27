#include "Voyage.h"
#include "HAL/PlatformMisc.h"
#include "UnrealClient.h"

namespace Wake
{
// All passes address the same dedicated input-test filenames. Win64.ps1
// starts a fresh process for each pass and uses separate test directories
// for the interrupted, incompatible and pre-1.2 fixtures.
bool Voyage::checkSave(int pass)
{
    ledger.read(false,true);
    auto& prefs=ledger.settings;
    auto& book=ledger.book;
    if (pass==1)
    {
        if (ledger.fault || ledger.available || ledger.bookFault || book.atlas.chartCount()) return false;
        prefs.slovak=true;
        prefs.score=4;
        prefs.effects=3;
        prefs.sensitivity=7;
        prefs.steady=prefs.invert=prefs.timer=prefs.assist=true;
        prefs.flightText=1;
        Progress morning;
        morning.ticks=1719;
        morning.rescues=3;
        ledger.remember(morning);
        if (!ledger.resume() || ledger.fault) return false;
        for (int id=0; id<RunCount; ++id)
        {
            Wayfinder pilot;
            Journey flight;
            FlightTrace bird;
            flight.beginRun(id);
            bird.begin(flight);
            for (int i=0; i<12000 && !flight.posted(); ++i)
            {
                flight.tick(pilot.drive(flight));
                bird.push(flight);
            }
            if (!book.stamp(flight,bird) || !bird.ready()) return false;
        }
        for (int id=0; id<4; ++id)
        {
            Wayfinder pilot(true);
            Journey flight;
            flight.beginFlight(id);
            for (int i=0; i<22000 && !flight.completed(); ++i) flight.tick(pilot.drive(flight));
            if (!flight.completed() || !book.atlas.record(id,flight.save.ticks,flight.lanterns,flight.save.rescues))
                return false;
        }
        if (!ledger.writeBook()) return false;
        Journey paused;
        Wayfinder pilot(true);
        paused.beginFlight(4);
        for (int i=0; i<22000 && paused.trace.length()<3; ++i) paused.tick(pilot.drive(paused));
        return paused.arranging && paused.trace.length()==3 && book.mark(paused) && ledger.writeBook();
    }
    if (!ledger.resume() || ledger.last.ticks!=1719 || ledger.last.rescues!=3 || ledger.fault) return false;
    if (pass==6)
        return prefs.flightText==-1 && !prefs.slovak && prefs.score==5 && !book.atlas.chartCount() && !ledger.bookFault;
    if (!prefs.slovak || prefs.score!=4 || prefs.effects!=3 || prefs.sensitivity!=7 ||
        !prefs.invert || !prefs.steady || !prefs.assist || !prefs.timer || prefs.flightText!=1) return false;
    if (pass==4) return ledger.bookFault && !book.atlas.chartCount() && !ledger.writeBook();
    for (int i=0; i<RunCount; ++i)
    {
        const auto& bird=book.fastTrace[i];
        if (!bird.ready() || bird.duration!=book.bestRun[i] || book.bestGrade[i]!=3 ||
            bird.splits[Runs[i].length-1]!=bird.duration) return false;
    }
    const int completed=pass==8?5:4;
    if (book.atlas.chartCount()!=completed || book.atlas.lightCount()!=completed*3 ||
        book.atlas.comets()!=completed) return false;
    if (pass==5) return ledger.bookFault && !ledger.writeBook() && !book.stopped[4].active();
    if (ledger.bookFault) return false;
    if (pass==3 || pass==8) return !book.stopped[4].active() && book.focus()==completed;
    if (pass!=2 || book.focus()!=4) return false;
    Journey resumed;
    return book.stopped[4].restore(resumed,4) && resumed.trace.length()==3 &&
           resumed.canUse() && resumed.lanterns==7 && !resumed.save.rescues;
}

void Voyage::driveReload()
{
    if (frame<0) return;
    if (frame==205 || frame==248) { execute(Task::Routes); return; }
    if (frame>205) { handle(1./30); return; }
    if (!frame) execute(Task::BeginFlight);
    if (sheet!=Page::Play) return;
    for (int tick=0; tick<4; ++tick)
    {
        Controls input;
        if (frame==15 && !tick) input.use=true;
        if (frame>=45 && (frame-45)%5==0 && !tick && trip.arranging)
            input.target=trip.trace.hint();
        trip.tick(input);
        events|=trip.events;
    }
}

void Voyage::checkReload()
{
    const auto& book=ledger.book;
    const auto shot=[&](const TCHAR* label)
    {
        FScreenshotRequest::RequestScreenshot(
            FString::Printf(TEXT("CW%dResume%s.png"),take,label),false,false);
    };
    bool ok=true;
    switch (frame)
    {
        case -20:
            ok=selected==4 && sheet==Page::RoutesBook && book.stopped[4].strokes==3 &&
               ledger.resume() && large && sizeChosen;
            shot(TEXT("Atlas"));
            break;
        case 11:
            ok=trip.flight==4 && trip.waypoint==Flights[4].dock && trip.canUse() &&
               trip.trace.length()==3 && trip.lanterns==7 && trip.save.ticks==book.stopped[4].ticks+48;
            shot(TEXT("Pier"));
            break;
        case 32:
            ok=trip.arranging && trip.trace.length()==3;
            shot(TEXT("Chart"));
            break;
        case 202:
            ok=sheet==Page::WhaleResult && !book.stopped[4].active() && book.atlas.cleared(4) &&
               ledger.last.ticks==1719 && ledger.last.rescues==3 && !ledger.bookFault;
            shot(TEXT("Reply"));
            break;
        case 216:
            ok=sheet==Page::PostOffice && selected==1 && book.fastTrace[1].ready();
            shot(TEXT("Desk"));
            break;
        case 240:
            ok=sheet==Page::Play && trip.course==1 && controller && race && showBird;
            shot(TEXT("Race"));
            break;
        case 268:
            ok=sheet==Page::Play && trip.course==1 && !controller && race && showBird;
            break;
        case 275:
            UE_LOG(LogTemp,Display,TEXT("COPPER: restored chart, local records and both replay shortcuts after restart"));
            FPlatformMisc::RequestExit(false);
            break;
        default: break;
    }
    if (!ok)
    {
        UE_LOG(LogTemp,Error,TEXT("COPPER: resume failed at %d, flight %d, page %d"),frame,trip.flight,int(sheet));
        FPlatformMisc::RequestExitWithStatus(false,49);
    }
}
}
