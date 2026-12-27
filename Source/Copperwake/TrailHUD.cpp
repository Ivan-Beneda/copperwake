#include "Voyage.h"

namespace Wake
{
void Voyage::startFlight(int id,bool restart)
{
    if (!ledger.book.atlas.open(id)) return;
    if (restart && ledger.book.clear(id)) ledger.writeBook();
    const bool resumed=ledger.book.stopped[id].restore(trip,id);
    if (!resumed && !trip.beginFlight(id)) return;
    if (inWorld) scene.resetCamera();
    session=true;
    missed=race=personalBest=finalLantern=false;
    flash=received=promptTime=remainder=0;
    trip.relaxed=ledger.settings.assist;
    trip.reunited=ledger.book.atlas.reunited();
    navigator=Wayfinder(sideTrips);
    runFrame=frame;
    bookFocus=id;
    change(Page::Play);
    if (resumed)
    {
        showTurn=true;
        signal(say(TEXT("Pokračuješ od uloženej plošiny."),TEXT("Resuming from your last landing.")),Paper::Mint);
    }
}

void Voyage::trailEvents()
{
    if (events&(Engage|Cancel|Finish))
    {
        if (sheet==Page::Play) change(Page::Play); // switch pointer capture with the chart
        promptTime=0;
    }
    if (events&Rotate) promptTime=0;
    if (events&Miss)
        signal(say(TEXT("Vyber voľnú čiaru od dvojitého kruhu."),TEXT("Pick an unused line from the double ring.")),Paper::Coral,1.53);
    if (events&Pickup)
        signal(FString(say(TEXT("Lampáš    "),TEXT("Lantern    ")))+
               FString::Printf(TEXT("%d / 3"),count(trip.lanterns)),Paper::Gold,1.37);
    if (events&Finish)
    {
        const int id=trip.flight;
        auto& atlas=ledger.book.atlas;
        const bool prior=atlas.reunited();
        personalBest=atlas.cleared(id) && trip.save.ticks<atlas.best[id];
        if (atlas.record(id,trip.save.ticks,trip.lanterns,trip.save.rescues))
        {
            ledger.book.clear(id);
            if (!testing || keyTest || reloadTest) ledger.writeBook();
        }
        trip.reunited=atlas.reunited();
        finalLantern=!prior && trip.reunited;
        bookFocus=atlas.next(id);
    }
}

void Voyage::drawTrail()
{
    using namespace Paper;
    const auto& route=trip.trail();
    drawDial();
    if (trip.rescue>0) return;
    drawMarker();
    if (trip.canUse())
    {
        drawPursuit(trailControls(true),say(TEXT("Otvoriť súhvezdie"),TEXT("Open the star chart")),Gold);
        return;
    }
    if (!ledger.settings.tips) return;
    const int here=trip.pad;
    if (here<0)
    {
        if (trip.below()>=0 && trip.below()!=trip.departed && trip.velocity.z<0)
        {
            if (trip.spread && !trip.relaxed)
                drawPursuit(trailControls(false),say(TEXT("Pusti a pristaň"),TEXT("Release to land")));
        }
        else if (trip.canLift() && trip.air>.21)
            drawPursuit(trailControls(true),say(TEXT("Vo vzduchu sa môžeš zdvihnúť"),TEXT("Lift once before landing")),Mint);
        return;
    }
    if (here==0 && trip.waypoint==0)
    {
        if (trip.motion<.09 && trip.elapsed<3.83)
            drawPursuit(controller?TEXT("LS"):TEXT("WASD"),say(TEXT("Dostaň sa k majáku"),TEXT("Reach the lighthouse")));
        else drawPursuit(trailControls(false),say(TEXT("Skoč z okraja a drž skok"),TEXT("Jump from the edge and hold")));
        return;
    }
    if (here>route.dock)
        drawPursuit(controller?TEXT("RB"):TEXT("C"),say(TEXT("Otoč sa späť na trasu"),TEXT("Face the way back")));
    else if (trip.sideTrip()>=0)
    {
        const Point branch=trip.platform(trip.sideTrip())-trip.feet;
        const double a=angleDelta(scene.yaw,std::atan2(branch.y,branch.x));
        const auto* label=a<0?say(TEXT("Lampáš je vľavo"),TEXT("Lantern to the left")):
                               say(TEXT("Lampáš je vpravo"),TEXT("Lantern to the right"));
        drawPursuit(controller?TEXT("RS"):say(TEXT("Myš"),TEXT("Mouse")),
                    std::abs(a)<.46?say(TEXT("Odbočka k lampášu"),TEXT("Lantern detour")):label);
    }
    else if (trip.isle(here).kind==Surface::Spring)
        drawPursuit(trailControls(false),say(TEXT("Vyskoč z mecha a drž skok"),TEXT("Jump from the bellows and hold")),Mint);
    else if ((trip.objective()-trip.feet).along()>9.4)
        drawPursuit(trailControls(true),say(TEXT("Zdvihni sa na vrchole skoku"),TEXT("Lift at the top of your jump")),Mint);
}
}
