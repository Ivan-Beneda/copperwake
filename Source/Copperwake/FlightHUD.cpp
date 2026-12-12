#include "Voyage.h"
#include "CopperMode.h"

namespace Wake
{
namespace Flight
{
using namespace Paper;
constexpr uint32 Notes[] {0xffac63,0x80f6d2,0xe3a0ff};
constexpr auto Numeral(int index)
{
    return index==2?TEXT("III"):index==1?TEXT("II"):TEXT("I");
}

void frame(Folio& f,double x,double y,double w,double h,double r=13.)
{
    f.panel(x,y+3.1,w,h,r,Shade,.413);
    f.panel(x,y,w,h,r,Shade,.949);
}

void note(Folio& f,int index,double x,double y,bool played,bool active)
{
    f.disc(x,y,21,played?Notes[index]:Shade);
    f.ring(x,y,18.43,active?2.54:1.55,Notes[index],active||played?1:.681);
    f.print(Numeral(index),x,y-9.78,19,played?Paper::Ink:Notes[index],Font::Book,Edge::Middle);
}
}

void Voyage::drawFieldBar()
{
    using namespace Paper;
    const auto& p=trip.save;
    const auto area=p.passage;
    const double x=34,y=31;
    const double wide=FMath::Max(291.,FMath::Max(page.widthOf(job(area),28,Font::Display)+114,
         page.widthOf(heading(area),14,Font::Caps)+148));
    Flight::frame(page,x,y,wide,83);
    page.sunrise(x+42,y+42,22,Gold);
    page.print(FString::Printf(TEXT("0%d    "),area+1)+heading(area),x+81,y+14,14,
               Gold,Font::Caps);
    page.print(job(area),x+80,y+36,28,Ivory,Font::Display);
    const double u=page.w-267;
    Flight::frame(page,u,y,233,54,24);
    if (received>0 && !ledger.settings.steady)
        page.halo(u+32,y+27,43,Gold,received*.652);
    page.star(u+30,y+27,12,Gold);
    page.print(FString::Printf(TEXT("%02d"),count(p.shards)),u+52,y+13,26,White);
    page.print(TEXT("/ 20"),u+85,y+19,17,Quiet);
    page.line(u+135,y+14,u+135,y+40,1.3,Quiet,.43);
    page.ring(u+159,y+27,10.7,2.81,Mint);
    page.print(FString::FromInt(count(p.rings)),u+180,y+13,26,White);
    page.print(TEXT("/ 3"),u+200,y+19,17,Quiet);
    if (ledger.settings.timer || trip.night)
    {
        Flight::frame(page,page.w-174,y+67,140,41,20);
        const auto tone=trip.night?(trip.remaining()<15*Hertz?Coral:Mint):Ivory;
        page.print(dialTime(trip.night?trip.remaining():p.ticks),page.w-105,y+76,21,tone,
                   Font::Book,Edge::Middle);
    }
    const double v=page.h-62;
    if (ledger.settings.tips)
    {
        Flight::frame(page,x,v-7,controller?260:238,43,17);
        const double k=controller?x+36:x+29;
        page.key(controller?TEXT("View"):TEXT("Tab"),k,v+14,24,Quiet);
        page.print(say(TEXT("Denník"),TEXT("Log")),k+31,v+5,18,Ivory);
        page.key(controller?TEXT("Menu"):TEXT("Esc"),x+(controller?166:144),v+14,24,Quiet);
        page.print(say(TEXT("Pauza"),TEXT("Pause")),x+(controller?198:172),v+5,18,Ivory);
    }
}

void Voyage::drawCompass()
{
    using namespace Paper;
    const int stage=trip.save.passage;
    if (trip.rescue>0 || trip.canUse() || stage>=4) return;
    if (stage==1 && trip.pad==10) return;
    Point target=trip.objective();
    const double distance=(target-trip.feet).along();
    if (distance<1.46) return;
    target.z+=stage==2 ? 4.091 : stage==1?1.724:2.174;
    FVector2D loc=FVector2D::ZeroVector;
    const bool visible=player->ProjectWorldLocationToScreen(cm(target),loc,true);
    const bool moving=!ledger.settings.steady;
    const double rise=moving?std::sin(seconds*2.7)*3.1:0;
    double x=loc.X/page.units,y=loc.Y/page.units;
    const bool side=(!visible || x<34 || x>page.w-34);
    if (side)
    {
        const Point to=target-trip.feet;
        const double diff=angleDelta(scene.yaw,std::atan2(to.y,to.x));
        x=diff<0?43:page.w-43;
        y=.48*page.h;
        page.disc(x,y,22,Shade,.92);
        const int sign=diff<0?-1:1;
        page.line(x-sign*6,y-9,x+sign*5,y,3,Gold);
        page.line(x+sign*5,y,x-sign*6,y+9,3,Gold);
        return;
    }
    if (y<28 || y>page.h-117 || (y<138 && (x<435 || x>page.w-297))) return;
    y+=rise;
    const double r=limit(11.1+distance*.124,11,15);
    page.lozenge(x,y,r+3.7,Shade,.969);
    page.lozenge(x,y,r,Gold);
    page.lozenge(x,y,r*.669,Paper::Ink);
    page.disc(x,y,r*.268,Ivory);
    page.line(x-4.9,y+r+8,x,y+r+13,2.3,Gold);
    page.line(x,y+r+13,x+4.9,y+r+8,2.3,Gold);
}

void Voyage::drawPursuit(const FString& key,const FString& text,uint32 tint)
{
    using namespace Paper;
    const double cap=page.w*.5;
    const double y=page.h-84;
    const double keyW=FMath::Max(34.,page.widthOf(key,19.)+18.);
    const double textW=page.widthOf(text,22);
    const double width=limit(textW+keyW+64,179,page.w-434);
    const double x=cap-width*.5;
    Flight::frame(page,x,y,width,58,21);
    page.key(key,x+18+keyW*.5,y+29,34,tint);
    page.print(text,x+keyW+34,y+18,22,White,Font::Book,Edge::Left,1,width-keyW-51);
}

void Voyage::drawPiano()
{
    const double cx=page.w*.5;
    const double y=52;
    const double width=241;
    Flight::frame(page,cx-width*.5,y-19,width,65,21);
    for (int j=0;j<3;++j)
    {
        const int i=trip.tune(j);
        const double offset=(j-1)*76;
        Flight::note(page,i,cx+offset,y+13,j<trip.save.notes,j==trip.save.notes);
        if (j<2) page.line(cx+offset+27,y+13,cx+offset+48,y+13,1.41,Paper::Gold,.822);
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
            Flight::note(page,i,x,v,played,ledger.settings.assist && i==trip.tune(trip.save.notes));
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
        const double x=page.w*.5,y=page.h-84;
        const double width=sk()?529:474;
        Flight::frame(page,x-width*.5,y,width,58,20);
        page.key(controller?TEXT("LS"):TEXT("W A S D"),x-width*.5+74,y+29,32,Gold);
        page.print(say(TEXT("Pohyb"),TEXT("Move")),x-width*.5+143,y+18,22,White);
        page.line(x-11,y+15,x-11,y+43,1,Quiet,.542);
        page.key(jump,x+76,y+29,32,Gold);
        page.print(say(TEXT("Skok"),TEXT("Jump")),x+151,y+18,22,White);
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
    drawFieldBar();
    drawCompass();
    drawGuidance();
}

void Voyage::drawLock()
{
    using namespace Paper;
    const double x=66,y=(page.h-810)*.5;
    const double panelW=FMath::Min(534.,page.w*.419);
    page.rectangle(0,0,x+panelW,page.h,Shade,.941);
    page.shade(x+panelW,0,limit(page.w*.18-138,68,124),page.h,Shade,.86);
    page.print(say(TEXT("03    HVIEZDNE HODINY"),TEXT("03    STAR CLOCK")),x,y+72,17,Gold,Font::Caps);
    page.print(say(TEXT("Zoraď prstence"),TEXT("Align the rings")),x-4,y+115,51,Ivory,
                Font::Display,Edge::Left,1,panelW-50);
    page.paragraph(say(TEXT("Otoč všetky tri značky nahor. Každý prstenec pohne aj nasledujúcim. Vnútorný otáča vonkajší."),
                       TEXT("Bring all three marks to the top. Each ring turns the next one too. The inner ring turns the outer ring.")),
                   x,y+201,panelW-51,22,White,1.286);
    const TCHAR* names[] {say(TEXT("Vonkajší"),TEXT("Outer ring")),
                          say(TEXT("Stredný"),TEXT("Middle ring")),
                          say(TEXT("Vnútorný"),TEXT("Inner ring"))};
    for (int i=0;i<3;++i)
    {
        const bool current=trip.highlighted==i;
        const uint32 tint=current?Paper::Ink:Ivory;
        const double y0=y+327+56*i;
        page.panel(x,y0,panelW-56,49,7,current?Gold:Deep);
        page.disc(x+31,y0+24,14,Night);
        page.ring(x+31,y0+24,9.24,2.33,Flight::Notes[i]);
        const double a=quarter(trip.save.bands,i)*Circle*.25;
        page.lozenge(x+31-9.24*std::sin(a),y0+24-9.24*std::cos(a),4.6,Flight::Notes[i]);
        page.print(names[i],x+62,y0+12,23,tint);
        if (trip.suggestion==i)
            page.print(say(TEXT("RADA"),TEXT("HINT")),x+panelW-75,y0+15,16,tint,Font::Caps,Edge::Right);
        else if (!quarter(trip.save.bands,i))
            page.star(x+panelW-86,y0+24,10.4,current?Paper::Ink:Mint);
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
        page.key(acts[i].key,mx,my,32,Gold);
        page.print(acts[i].title,mx+51,my-11,21,Ivory);
    }
}

void Voyage::drawBanner()
{
    using namespace Paper;
    if (flash>0) page.rectangle(0,0,page.w,page.h,Gold,flash*.249);
    if (trip.rescue>0)
    {
        const double k=smooth(std::sin(trip.rescue/.778*Circle*.5));
        page.rectangle(0,0,page.w,page.h,Shade,.929*k);
        page.sunrise(page.w*.5,page.h*.5,46,Gold,k);
        if (missed) page.print(say(TEXT("Minul si kruh"),TEXT("Missed halo")),page.w*.5,
                              page.h*.5+80,26,Ivory,Font::Book,Edge::Middle,k);
        return;
    }
    if (promptTime<=0 || banner.IsEmpty()) return;
    const double width=limit(page.widthOf(banner,21)+76,214,page.w*.45);
    const bool piano=trip.save.passage==1 && (trip.feet-Islands[10].home).along()<5.21;
    const bool narrow=sheet==Page::Play && page.w-width<884;
    const double y=piano||narrow?148:68;
    const double x=page.w*.5-width*.5;
    const double opacity=limit(promptTime*6.684);
    page.panel(x,y-22,width,45,19,Shade,.94*opacity);
    page.star(x+25,y,9,bannerColor,opacity);
    page.print(banner,x+46,y-10,21,bannerColor,Font::Book,Edge::Left,opacity,width-65);
}

void Voyage::drawNotice()
{
    if (!ledger.fault) return;
    page.panel(page.w-398,page.h-76,363,43,11,Paper::Shade,.967);
    page.print(say(TEXT("Postup sa nepodarilo uložiť."),TEXT("Could not save your progress.")),
               page.w-217,page.h-65,20,Paper::Coral,Font::Book,Edge::Middle);
}
}
