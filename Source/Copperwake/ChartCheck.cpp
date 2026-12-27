#include "Voyage.h"
#include "HAL/PlatformMisc.h"
#include "UnrealClient.h"

namespace Wake
{
void Voyage::prepareBook()
{
    // A single-shot take must display the same atlas as an uninterrupted
    // run. Use the actual pilot for every preceding flight, with no writes.
    const int first=trialFlight<0 ? 0 : trialFlight;
    for (int i=0; i<first; ++i)
    {
        Journey leg;
        Wayfinder pilot(sideTrips);
        leg.beginFlight(i);
        for (int tick=0; tick<22000 && !leg.completed(); ++tick)
            leg.tick(pilot.drive(leg));
        if (!leg.completed() || leg.save.rescues || !ledger.book.atlas.record(i,leg.save.ticks,leg.lanterns,0))
        {
            FPlatformMisc::RequestExitWithStatus(false,41);
            return;
        }
    }
    bookFocus=first;
    execute(Task::OpenBook);
}

void Voyage::checkWhale()
{
    const auto shot=[&](const TCHAR* label)
    {
        if (stills && inWorld && !film)
            FScreenshotRequest::RequestScreenshot(
                FString::Printf(TEXT("CW%dTrail%02d%s.png"),take,trip.flight+1,label),false,false);
    };
    if (frame<0)
    {
        if (frame==-18) shot(TEXT("Atlas"));
        return;
    }
    if (!trip.onTrail() || frame-runFrame>3200 || trip.save.rescues || ledger.available || ledger.best.fastest ||
        ledger.best.night || trip.night || trip.training() || trip.save.shards || trip.save.rings || trip.save.passage)
    {
        UE_LOG(LogTemp,Error,TEXT("COPPER: failed at trail %d, pad %d, ticks %d"),trip.flight+1,trip.pad,trip.save.ticks);
        FPlatformMisc::RequestExitWithStatus(false,42);
        return;
    }
    if (trip.completed() && !finishFrame)
    {
        finishFrame=frame;
        const int id=trip.flight;
        if (!ledger.book.atlas.cleared(id) || ledger.book.atlas.best[id]!=trip.save.ticks || !valid(trip.save) ||
            (sideTrips && (trip.lanterns!=7 || trip.save.ticks>trip.trail().parSeconds*Hertz)) ||
            (id==FlightCount-1 && ledger.book.atlas.reunited()!=sideTrips))
        {
            FPlatformMisc::RequestExitWithStatus(false,43);
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("COPPER: trail %02d finished in %d ticks, %d lights, %d lines, %d recalls"),
               id+1,trip.save.ticks,count(trip.lanterns),trip.trace.length(),trip.save.rescues);
    }
    const int after=finishFrame?frame-finishFrame:0;
    if (after>128)
    {
        if (sheet!=Page::WhaleResult || (film && !sound.write(captureId(),frame)))
        {
            FPlatformMisc::RequestExitWithStatus(false,44);
            return;
        }
        if (trialFlight<0 && (ledger.book.atlas.chartCount()!=FlightCount ||
            (sideTrips && (ledger.book.atlas.comets()!=FlightCount || ledger.book.atlas.lightCount()!=FlightCount*LightCount))))
        {
            FPlatformMisc::RequestExitWithStatus(false,45);
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("COPPER: Whale Trail passed. %d charts, %d lanterns, %d comets"),
               ledger.book.atlas.chartCount(),ledger.book.atlas.lightCount(),ledger.book.atlas.comets());
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (!inWorld) return;
    if (film)
    {
        // Keep the frame numbers and full PCM timeline, but skip PNG
        // writes outside the four-province edit in Scripts/WhaleFilm.ps1.
        if (excerpts)
        {
            const bool keep=(trialFlight==0 && frame<180) ||
                (trialFlight==3 && frame>=180 && frame<405) ||
                (trialFlight==6 && frame>=405 && frame<720) ||
                (trialFlight==11 && ((frame>=720 && frame<855) || (frame>=1575 && frame<1856)));
            if (!keep) return;
        }
        const FString file=FString::Printf(TEXT("%s%04d.png"),*captureId(),frame);
        FScreenshotRequest::RequestScreenshot(file,false,false);
        return;
    }
    const int since=frame-runFrame;
    if (since==14) shot(TEXT("Pier"));
    if (since==76) shot(TEXT("Leap"));
    if (since==158) shot(TEXT("Wind"));
    if (since==245) shot(TEXT("Sky"));
    if (events&Engage) shot(TEXT("Stars"));
    if ((events&Rotate) && trip.trace.length()==trip.trace.chart().lines/2) shot(TEXT("Stroke"));
    if (after==72) shot(TEXT("Light"));
    if (after==108) shot(TEXT("Reply"));
}
}
