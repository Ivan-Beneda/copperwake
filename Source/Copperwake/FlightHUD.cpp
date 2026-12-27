#include "Voyage.h"
#include "CopperMode.h"

namespace Wake
{
namespace Flight
{
using namespace Paper;
using namespace Scrip;
constexpr uint32 Notes[] {0xffac63,0x80f6d2,0xe3a0ff};
constexpr uint32 NoteInks[] {0x903114,0x075954,0x633876};
constexpr auto Numeral(int index)
{
    return index==2?TEXT("III"):index==1?TEXT("II"):TEXT("I");
}

void note(Folio& f,int index,double x,double y,bool played,bool active,bool large)
{
    const double r=large?25:22;
    const auto ink=NoteInks[index];
    f.disc(x,y,r+3,Milk);
    f.disc(x,y,r,played?ink:Milk);
    f.ring(x,y,r,active?3.5:2,ink);
    f.ring(x,y,r-4,1.3,played?Milk:ink,.68);
    if (active) f.plate(Plate::Letter,x,y-r-15,32,32);
    if (played) f.star(x+r*.76,y+r*.73,9,Milk);
    const double size=large?24:21;
    f.print(Numeral(index),x,y-size*.5,size,played?Milk:ink,Font::Book,Edge::Middle);
}
}

// The compass and the envelope share one objective. The red needle is a
// bearing in camera space. The graduations around it follow the flight log.
void Voyage::drawDial()
{
    using namespace Scrip;
    const auto& p=trip.save;
    const bool run=trip.training(),trail=trip.onTrail(),big=bigger();
    const auto to=trip.objective()-trip.feet;
    const double dist=to.along();
    const double bearing=angleDelta(scene.yaw,std::atan2(to.y,to.x))*360/Circle;
    const double cx=112,cy=page.h-115;
    const double tx=cx+88;
    const double r=big?79:74;
    const int tally=trail?trip.waypoint:run?trip.stamped:p.passage;
    const int total=trail?trip.trail().dock:run?Runs[trip.course].length:4;
    const bool clock=trip.night || run || ledger.settings.timer;
    const double size=big?24:21;
    const double label=big?34:30;
    const bool tips=ledger.settings.tips;
    const bool wide=clock || (run && race) || (trail && page.widthOf(trailName(trip.flight),label,Font::Display)>263);
    page.mist(tx+(wide?113:58),cy+1,wide?913:733,304,.95);
    page.mist(cx,cy+42,362,243,.639);
    page.plate(Plate::Compass,cx,cy,2*r,2*r);
    page.plate(Plate::Needle,cx,cy,2*r,2*r,bearing);
    for (int i=0;i<total;++i)
    {
        const double a=Circle*(.596+.308*i/FMath::Max(total-1,1));
        const double x=cx+std::cos(a)*(r+6),y=cy+std::sin(a)*(r+6);
        page.disc(x,y,total>14?5.1:6,Marine);
        page.disc(x,y,total>14?3.5:4.3,i<tally?Sienna:Milk);
        if (i==tally) page.lozenge(x,y,8,Teal);
    }
    const bool close=run && trip.pad==trip.nextPost() && dist<StampRadius;
    if (close || trip.canUse())
    {
        page.plate(Plate::Wax,cx,cy,65,65);
        if (run && trip.dwell>0)
            page.ring(cx,cy,39,5,Paper::Gold,1,-Circle*.25,Circle*trip.dwell/StampTicks);
    }
    const int pad=trip.pad<0 && trip.rescue<=0 && trip.velocity.z<0?trip.below():-1;
    const bool landing=tips && pad>=0 && pad!=trip.departed;
    const double dz=landing?FMath::Max(0.,trip.feet.z-trip.platform(pad).z):0;
    const auto distance=FString::Printf(TEXT("%d m"),int32(FMath::CeilToInt(dist)));
    const auto measure=FString::Printf(TEXT("%.1f m"),dz);
    const auto fall=sk()?measure.Replace(TEXT("."),TEXT(",")):measure;
    page.print(landing?fall:distance,cx+(landing?10:0),page.h-47,size,landing?Teal:Marine,
               Font::Book,Edge::Middle,1,93);
    if (landing)
    {
        const double left=cx-FMath::Min(46.5,page.widthOf(fall,size)*.5)-7;
        page.line(left-6,page.h-40,left,page.h-34,2,Teal);
        page.line(left,page.h-34,left+6,page.h-40,2,Teal);
        page.line(left-8,page.h-29,left+8,page.h-29,2.1,Teal);
    }

    const FString header=trail?FString::Printf(TEXT("%02d    "),trip.flight+1)+trailRegion(trip.flight):
                         run?FString(say(TEXT("PEČIATKA"),TEXT("STAMP")))+
                             FString::Printf(TEXT("    %d / %d"),trip.stamped+1,total):
                         FString::Printf(TEXT("0%d    "),p.passage+1)+heading(p.passage);
    const FString task=trail?trailName(trip.flight):run?runTitle(trip.course):job(p.passage);
    const double row=cy-(tips?71:58);
    page.print(header,tx+1,row,big?20:17.5,Sienna,trail?Font::Book:Font::Caps,Edge::Left,1,332);
    page.print(task,tx-1,row+23,label,Black,Font::Display,Edge::Left,1,353);
    const double at=row+85;
    if (trail)
    {
        for (int i=0;i<LightCount;++i)
        {
            const bool lit=!!(trip.lanterns&(1u<<i));
            const double x=tx+14+i*36;
            const double k=(received>0 && i==trip.pulse && !ledger.settings.steady)?received*2:0;
            if (k>0) page.halo(x,at,40,Paper::Gold,k);
            page.plate(lit?Plate::Lit:Plate::Lantern,x,at-2*k,24+4*k,44+8*k);
        }
        page.print(FString::Printf(TEXT("%d / %d"),tally,total),tx+125,at-size*.5,size,Marine);
    }
    else if (run)
    {
        const FString target=race?FString(say(TEXT("Rekord  "),TEXT("Best  ")))+dialTime(ledger.book.fastTrace[trip.course].duration):
            FString(say(TEXT("Zlato do "),TEXT("Gold in ")))+FString::FromInt(Runs[trip.course].parSeconds)+TEXT(" s");
        page.print(target,tx,at-size*.5,size,Teal,Font::Book,Edge::Left,1,180);
    }
    else
    {
        if (received>0 && !ledger.settings.steady) page.halo(tx+12,at,44,Paper::Gold,received*1.67);
        page.star(tx+11,at,13,Sienna);
        page.print(FString::Printf(TEXT("%d / 20"),count(p.shards)),tx+31,at-size*.5,size,Marine);
        page.ring(tx+126,at,10,3.8,Teal);
        page.print(FString::Printf(TEXT("%d / 3"),count(p.rings)),tx+146,at-size*.5,size,Marine);
    }
    if (clock)
    {
        const bool alarm=trip.night && trip.remaining()<15*Hertz;
        page.line(tx+224,at-11,tx+224,at+11,1.4,Rule);
        page.print(dialTime(trip.night?trip.remaining():p.ticks),tx+239,at-size*.57,size+2,
                   alarm?SealRed:Marine,Font::Book,Edge::Left,1,118);
        if (alarm) page.strike(tx+237,at+16,107);
    }
    if (tips && trip.rescue<=0)
    {
        const auto* map=trail?say(TEXT("Mapa"),TEXT("Map")):run?say(TEXT("Plán trate"),TEXT("Route map")):
                        say(TEXT("Denník"),TEXT("Log"));
        const double y=page.h-40;
        page.key(controller?TEXT("View"):TEXT("Tab"),tx+24,y,31,Marine);
        page.print(map,tx+59,y-size*.5,size,Slate,Font::Book,Edge::Left,1,113);
        const auto* key=run && race?(controller?TEXT("Y"):TEXT("G")):trail || run?(controller?TEXT("RB"):TEXT("C")):
                        controller?TEXT("Menu"):TEXT("Esc");
        const auto* sub=run && race?(showBird?say(TEXT("Skryť lastovičku"),TEXT("Hide swallow")):
                                say(TEXT("Ukázať lastovičku"),TEXT("Show swallow"))):
                        trail || run?say(TEXT("Smer"),TEXT("Aim")):say(TEXT("Pauza"),TEXT("Pause"));
        const double ux=tx+(run?190:165);
        page.key(key,ux,y,31,Marine);
        page.print(sub,ux+35,y-size*.5,size,Slate,Font::Book,Edge::Left,1,168);
    }
}

void Voyage::drawLift()
{
    using namespace Scrip;
    if (trip.rescue>0) return;
    const double x=page.w-66,y=page.h-51;
    const double size=bigger()?24:21;
    const FString label=trip.spent?say(TEXT("Bez zdvihu"),TEXT("Lift spent")):say(TEXT("Zdvih"),TEXT("Lift ready"));
    const double extent=FMath::Min(137.,page.widthOf(label,size));
    page.mist(x-95,y,429,113,.965);
    page.plate(trip.spent?Plate::Folded:Plate::Lift,x,y,49,54);
    page.print(label,x-36,y-size*.5,size,trip.spent?Slate:Teal,Font::Book,Edge::Right,1,137);
    if (ledger.settings.tips) page.key(trailControls(true),x-61-extent,y,31,trip.spent?Slate:Teal);
}

void Voyage::drawMarker()
{
    using namespace Scrip;
    const int stage=trip.save.passage;
    if (trip.rescue>0 || trip.canUse() || stage>=4) return;
    if (!trip.training() && stage==1 && trip.pad==10) return;
    Point target=trip.objective();
    const double distance=(target-trip.feet).along();
    if (distance<1.46) return;
    const bool trail=trip.onTrail();
    target.z+=trail?1.39:trip.training()?2.44:stage==2?4.091:stage==1?1.724:2.174;
    FVector2D loc=FVector2D::ZeroVector;
    const bool visible=player->ProjectWorldLocationToScreen(cm(target),loc,true);
    const bool moving=!ledger.settings.steady;
    const double rise=moving?std::sin(seconds*2.7)*3.1:0;
    double x=loc.X/page.units,y=loc.Y/page.units;
    if (!visible || x<34 || x>page.w-34)
    {
        const Point to=target-trip.feet;
        const double diff=angleDelta(scene.yaw,std::atan2(to.y,to.x));
        page.plate(Plate::Letter,diff<0?42:page.w-42,page.h*.48,44,44,diff<0?90:-90);
        return;
    }
    // Stamp runs already carry a full 3D winged envelope at this very stop.
    // Keep only the off-screen cue in that mode.
    if (trip.training()) return;
    // Never hide Pip's head, a bell, or a distant contact shadow.
    if (y<28 || y>page.h-158 || (promptTime>0 && y<167 && std::abs(x-page.w*.5)<page.w*.24)) return;
    if (std::abs(x-page.w*.5)<88 && y>page.h*.5-131 && y<page.h*.5+147)
        y=page.h*.5-131;
    y+=rise;
    const double side=limit(37+distance*.27,41,49);
    page.halo(x,y+3,side,Paper::Ivory,.73);
    page.plate(Plate::Letter,x,y,side,side);
}

void Voyage::drawPursuit(const FString& key,const FString& text,uint32 tint)
{
    using namespace Scrip;
    // A handwritten margin note, kept clear of the landing silhouette.
    const double edge=page.w-49;
    const double by=page.h-(trip.onTrail()?130:80);
    const double size=bigger()?28:25;
    const double cap=bigger()?42:38;
    const uint32 ink=tint==Paper::Mint?Teal:tint==Flight::Notes[2]?Flight::NoteInks[2]:Sienna;
    const double keyW=FMath::Max(cap,page.widthOf(key,cap*.59)+cap*.57);
    const double maxText=FMath::Min(528.,page.w-683-keyW);
    const double width=FMath::Min(page.widthOf(text,size),maxText);
    const double offset=width+keyW+20;
    page.mist(edge-offset*.5,by+4,offset*1.46+159,148,.958);
    page.key(key,edge-offset+keyW*.5,by,cap,ink);
    page.print(text,edge,by-size*.52,size,Marine,Font::Book,Edge::Right,1,maxText);
    const double span=FMath::Min(width*.78,131.);
    page.plate(Plate::Quill,edge-span*.54,by+size*.83,span,span*.21,-1);
}

void Voyage::drawPiano()
{
    const double cx=page.w*.5;
    const double y=65;
    page.mist(cx,y+11,467,206,.93);
    for (int j=0;j<3;++j)
    {
        const int i=trip.tune(j);
        const double offset=(j-1)*76;
        Flight::note(page,i,cx+offset,y+13,j<trip.save.notes,j==trip.save.notes,bigger());
        if (j<2) page.line(cx+offset+27,y+13,cx+offset+48,y+13,1.41,Scrip::Sienna,.822);
    }
    for (int i=0;i<3;++i)
    {
        Point marker=Pedals[i];
        marker.z+=.67;
        FVector2D pos;
        if (!player->ProjectWorldLocationToScreen(cm(marker),pos,true)) continue;
        const double x=pos.X/page.units,v=pos.Y/page.units;
        if (v<144 || v>page.h-123 || x<39 || x>page.w-39) continue;
        bool played=false;
        for (int k=0;k<trip.save.notes;++k) if (trip.tune(k)==i) played=true;
        if (trip.nearbyNote()!=i)
            Flight::note(page,i,x,v,played,ledger.settings.assist && i==trip.tune(trip.save.notes),bigger());
    }
}

void Voyage::drawGuidance()
{
    using namespace Paper;
    const auto& p=trip.save;
    const bool tips=ledger.settings.tips;
    const FString jump=controller?TEXT("A"):say(TEXT("Medzerník"),TEXT("Space"));
    const FString use=controller?TEXT("X"):TEXT("E");
    const bool nearGarden=p.passage==1 && (trip.feet-Islands[10].home).along()<5.21;
    if (nearGarden) drawPiano();
    if (trip.canUse())
    {
        const int note=trip.nearbyNote();
        if (note>=0)
            drawPursuit(use,FString(say(TEXT("Zahrať tón "),TEXT("Play note ")))+
                        Flight::Numeral(note),Flight::Notes[note]);
        else if (p.passage==0) drawPursuit(use,say(TEXT("Rozsvietiť maják"),TEXT("Light the beacon")));
        else if (p.passage==2) drawPursuit(use,say(TEXT("Nastaviť hodiny"),TEXT("Set the clock")));
        else drawPursuit(use,say(TEXT("Doručiť zásielku"),TEXT("Deliver the letter")));
        return;
    }
    if (nearGarden)
    {
        drawPursuit(use,say(TEXT("Postav sa na zvonček podľa vzoru hore"),
                            TEXT("Stand on a note and follow the pattern above")));
        return;
    }
    if (!tips || trip.rescue>0) return;
    const int pad=trip.pad;
    if (pad<0)
    {
        const int below=trip.below();
        if (trip.spread && below>=0 && below!=trip.departed && !trip.relaxed)
            drawPursuit(jump,say(TEXT("Pusti a pristáň"),TEXT("Release to land")),Mint);
        else if (trip.spread || trip.boosted || trip.departed==7 || trip.departed==17)
            drawPursuit(jump,say(TEXT("Drž a plachti až k plošine"),TEXT("Hold to glide to the far side")),Mint);
        return;
    }
    if (pad==0)
    {
        const bool start=trip.motion<.11 && trip.elapsed<3.25;
        if (start) drawPursuit(controller?TEXT("LS"):TEXT("WASD"),say(TEXT("Vykroč k majáku"),TEXT("Move toward the beacon")));
        else drawPursuit(jump,say(TEXT("Odraz sa z okraja"),TEXT("Jump from the edge")));
    }
    else if (pad==1 || pad==2)
        drawPursuit(jump,say(TEXT("Na krátky skok stačí ťuknúť"),TEXT("Tap for a short jump")));
    else if (pad==7 || pad==17)
        drawPursuit(jump,say(TEXT("Skoč z okraja a drž, kým plachtíš"),
                            TEXT("Jump from the edge and hold to glide")),Mint);
    else if (Islands[pad].kind==Surface::Spring)
        drawPursuit(jump,say(TEXT("Skoč do prúdu vzduchu a drž"),TEXT("Jump into the updraft and hold")),Mint);
    else if (pad==8 && p.passage==1 && trip.feet.x<47.9)
        drawPursuit(controller?TEXT("RS"):say(TEXT("Myš"),TEXT("Mouse")),
                    controller?say(TEXT("Rozhliadni sa. RB vráti kameru."),TEXT("Look around. RB centres the camera.")):
                               say(TEXT("Rozhliadni sa. C vráti kameru."),TEXT("Look around. C centres the camera.")));
    else if (pad==12 && p.passage==2)
        drawPursuit(controller?TEXT("LS"):TEXT("A D"),
                    say(TEXT("Vo vzduchu môžeš zmeniť smer"),TEXT("Steer in the air")));
    else if ((pad==3 && !p.passage) || (pad==15 && p.passage==2) || (pad==20 && p.passage==3))
        drawPursuit(controller?TEXT("LS"):TEXT("W A S D"),
                    say(TEXT("Priblíž sa k značke"),TEXT("Move closer to the marker")));
}

void Voyage::drawFlight()
{
    if (trip.training()) { drawRun(); return; }
    drawDial();
    drawMarker();
    drawGuidance();
}

void Voyage::drawLock()
{
    using namespace Scrip;
    const double x=66,y=(page.h-810)*.5;
    const double panelW=FMath::Min(534.,page.w*.419);
    page.stationery(x+panelW+22);
    page.plate(Plate::Sphere,x+panelW-121,y+411,413,413,0,.112);
    page.print(say(TEXT("03    HVIEZDNE HODINY"),TEXT("03    STAR CLOCK")),x,y+72,bigger()?21:17,Sienna,Font::Caps);
    page.print(say(TEXT("Zoraď prstence"),TEXT("Align the rings")),x-4,y+115,51,Marine,
                Font::Display,Edge::Left,1,panelW-50);
    page.paragraph(say(TEXT("Otoč všetky tri značky nahor. Každý prstenec pohne aj nasledujúcim. Vnútorný otáča vonkajší."),
                       TEXT("Bring all three marks to the top. Each ring turns the next one too. The inner ring turns the outer ring.")),
                   x,y+187,panelW-51,bigger()?24:22,Black,1.25);
    const TCHAR* names[] {say(TEXT("Vonkajší"),TEXT("Outer ring")),
                          say(TEXT("Stredný"),TEXT("Middle ring")),
                          say(TEXT("Vnútorný"),TEXT("Inner ring"))};
    for (int i=0;i<3;++i)
    {
        const bool current=trip.highlighted==i;
        const uint32 tint=current?Sienna:Marine;
        const double y0=y+327+56*i;
        if (current)
        {
            page.strike(x+51,y0+46,panelW-123,.934);
            page.plate(Plate::Quill,x+17,y0+44,46,16,-14);
        }
        else page.line(x+47,y0+46,x+panelW-77,y0+46,1,Brass,.46);
        page.disc(x+31,y0+24,15,Marine);
        page.ring(x+31,y0+24,9.24,2.33,Flight::Notes[i]);
        const double a=quarter(trip.save.bands,i)*Circle*.25;
        page.lozenge(x+31-9.24*std::sin(a),y0+24-9.24*std::cos(a),4.6,Flight::Notes[i]);
        page.print(names[i],x+62,y0+(bigger()?10:12),bigger()?26:23,tint);
        if (trip.suggestion==i)
            page.print(say(TEXT("RADA"),TEXT("HINT")),x+panelW-75,y0+15,bigger()?20:16,tint,Font::Caps,Edge::Right);
        else if (!quarter(trip.save.bands,i))
            page.star(x+panelW-86,y0+24,10.4,current?Sienna:Teal);
    }
    const bool gamepad=controller;
    struct Action { const TCHAR* key; const TCHAR* title; };
    const Action acts[] {{gamepad?TEXT("D-pad"):TEXT("A D"),say(TEXT("Výber"),TEXT("Select"))},
        {gamepad?TEXT("X"):TEXT("E"),say(TEXT("Otočiť"),TEXT("Turn"))},
        {gamepad?TEXT("Y"):TEXT("H"),say(TEXT("Rada"),TEXT("Hint"))},
        {gamepad?TEXT("LB"):TEXT("R"),say(TEXT("Odznova"),TEXT("Reset"))},
        {gamepad?TEXT("B"):TEXT("Esc"),say(TEXT("Odísť"),TEXT("Leave"))}};
    for (int i=0;i<5;++i)
    {
        const double mx=x+37+(i%2)*(panelW-36)*.5;
        const double my=y+556+(i/2)*61;
        page.key(acts[i].key,mx,my,bigger()?37:32,Sienna);
        page.print(acts[i].title,mx+51,my-(bigger()?12:11),bigger()?24:21,Marine);
    }
}

void Voyage::drawBanner()
{
    using namespace Scrip;
    const double cx=page.w*.5;
    if (flash>0 && !ledger.settings.steady) page.rectangle(0,0,page.w,page.h,Paper::Gold,flash*.17);
    if (trip.rescue>0)
    {
        const double k=smooth(std::sin(trip.rescue/.778*Circle*.5));
        const double y=page.h*.5;
        page.rectangle(0,0,page.w,page.h,Cream,.898*k);
        page.plate(Plate::Wings,cx,y,265,132,0,k);
        page.print(missed?say(TEXT("Minul si kruh"),TEXT("Missed halo")):
                          say(TEXT("Návrat na plošinu"),TEXT("Returning to the dock")),
                   cx,y+87,31,Marine,Font::Display,Edge::Middle,k);
        return;
    }
    if (promptTime<=0 || banner.IsEmpty()) return;
    const double size=bigger()?29:26;
    const double width=FMath::Min(page.widthOf(banner,size,Font::Display),page.w*.49);
    const bool piano=trip.save.passage==1 && (trip.feet-Islands[10].home).along()<5.21;
    const double opacity=limit(promptTime*6.684);
    const double y=(piano?158:65)-(ledger.settings.steady?0:8*(1-opacity));
    const auto ink=bannerColor==Paper::Coral?SealRed:bannerColor==Paper::Mint?Teal:Marine;
    const double side=width*.5+36;
    page.mist(cx,y,width*1.63+253,177,opacity*.962);
    page.print(banner,cx,y-size*.5,size,ink,Font::Display,Edge::Middle,opacity,page.w*.49);
    for (int i : {-1,1})
    {
        const double x=cx+i*side;
        page.star(x,y,10,Sienna,opacity);
        page.line(x+i*18,y,x+i*49,y,1.8,Sienna,.837*opacity);
        page.disc(x+i*54,y,2.4,Marine,opacity);
    }
}

void Voyage::drawNotice()
{
    if (!ledger.fault && !ledger.bookFault) return;
    const double cx=page.w*.5;
    page.mist(cx,209,683,121,1);
    page.print(say(TEXT("Postup sa nepodarilo uložiť."),TEXT("Could not save your progress.")),
               cx,197,24,Scrip::SealRed,Font::Book,Edge::Middle);
}
}
