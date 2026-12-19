#include "Voyage.h"

namespace Wake
{
FString Voyage::runTitle(int index) const
{
    switch (index)
    {
        case 0: return say(TEXT("Vtáčia skratka"),TEXT("Swallow Bend"));
        case 1: return say(TEXT("Tichý zvon"),TEXT("The silent bell"));
        case 2: return say(TEXT("Stratená minúta"),TEXT("The missing minute"));
        default: return say(TEXT("List pre hviezdu"),TEXT("A letter to a star"));
    }
}

FString Voyage::runStatus(int grade) const
{
    if (grade==3) return say(TEXT("Zlatá pečať"),TEXT("Gold seal"));
    if (grade==2) return say(TEXT("Strieborná pečať"),TEXT("Silver seal"));
    return say(TEXT("Medená pečať"),TEXT("Copper seal"));
}

// A reply replaces each commission on arrival. No part of the correspondence
// is written to the delivery ledger.
FString Voyage::runNote(int index,bool reply) const
{
    switch (index)
    {
        case 0: return reply?
            say(TEXT("Tvojou stuhou som vystlala hniezdo. Už je v ňom prvé vajíčko.   ·   Lea"),
                TEXT("The nest is ready, Pip. Your ribbon is keeping our first egg warm.   ·   Lea")):
            say(TEXT("Pip, zanes mi na bočný ostrov stuhu. Lastovičkám chýba kúsok do hniezda.   ·   Lea"),
                TEXT("Pip, take this ribbon to the little island. The swallows need it for their nest.   ·   Lea"));
        case 1: return reply?
            say(TEXT("Zvonec opäť spieva. Keď zazvoní tretí raz, prievozník vie, že môže vyraziť.   ·   Teo"),
                TEXT("The bell sings again. Three chimes tell the ferryman when to cast off.   ·   Teo")):
            say(TEXT("Vezmi cez kruh nové srdce zvona. Bez neho dnes nevypláva ani jedna loďka.   ·   Teo"),
                TEXT("Fly the new clapper through the halo. No boats can leave until the bell rings.   ·   Teo"));
        case 2: return reply?
            say(TEXT("Ručička sa pohla. Mesto dostalo späť svoju poslednú minútu pred svitaním.   ·   Ina"),
                TEXT("The hand moved. We got our missing minute back just before dawn.   ·   Ina")):
            say(TEXT("Malé koliesko patrí do vežových hodín. Nad prúdom roztiahni krídla.   ·   Ina"),
                TEXT("This little cog belongs in the clock tower. Spread your wings over the updraft.   ·   Ina"));
        default: return reply?
            say(TEXT("Videla som záblesk, Pip. To žmurkla naspäť moja hviezda.   ·   Zora"),
                TEXT("I saw a glint, Pip. My star winked back.   ·   Zora")):
            say(TEXT("Môj list patrí prvej hviezde. Na Korune slnka ho uvidí aj za dňa.   ·   Zora"),
                TEXT("My letter is for the first star. From the Sun Crown it can read it even in daylight.   ·   Zora"));
    }
}

FString Voyage::splitMessage() const
{
    if (!difference) return say(TEXT("Rovnaký čas"),TEXT("Level with the swallow"));
    const FString gap=FString::Printf(TEXT("%.2f s"),std::abs(difference)*Step);
    return FString(difference<0?say(TEXT("Náskok    "),TEXT("Ahead    ")):
                                say(TEXT("Strata    "),TEXT("Behind    ")))+
           (sk()?gap.Replace(TEXT("."),TEXT(",")):gap);
}

void Voyage::drawSeal(double x,double y,double size,int rank)
{
    using namespace Paper;
    const uint32 tint=rank==3?Gold:rank==2?0xd4e7ef:Copper;
    const uint32 wax=rank==3?0x814122:rank==2?0x244e62:0x702c29;
    for (int j=0;j<14;++j)
    {
        const double a=Circle*j/14;
        page.disc(x+size*.805*std::cos(a),y+size*.805*std::sin(a),size*.213,wax);
    }
    page.disc(x,y,size*.9,wax);
    page.ring(x,y,size*.771,1.66,tint);
    page.star(x,y,size*.529,tint);
    if (size>33)
        for (int i=0;i<rank;++i) page.disc(x+12*(i-.5*(rank-1)),y+size*.529,2.1,Ivory);
}

// The vertical displacement shows lateral turns, including the return from
// each spur. Stop numbers still tell the order when a route doubles back.
void Voyage::drawRoute(int index,int taken,double x,double y)
{
    using namespace Paper;
    const auto& route=Runs[index];
    const double pitch=542./route.length;
    const auto point=[&](int i)
    {
        const auto id=i?route.stops[i-1]:route.start;
        const double lateral=Islands[id].home.y-Islands[route.start].home.y;
        return FVector2D(x+31+i*pitch,y+limit(lateral*4.77,-29.,29.));
    };
    for (int i=1;i<=route.length;++i)
    {
        const auto a=point(i-1),b=point(i);
        const bool active=taken==i-1;
        const uint32 tone=i<=taken?Mint:active?Gold:Quiet;
        page.line(a.X,a.Y,b.X,b.Y,active?3:2,tone,active?1:.66);
        if (route.gateLeg==i-1)
        {
            const auto midway=(a+b)*.5;
            page.disc(midway.X,midway.Y,12,Night);
            page.ring(midway.X,midway.Y,9,3.8,Mint);
        }
    }
    for (int i=0;i<=route.length;++i)
    {
        const auto p=point(i);
        const bool active=taken==i-1;
        const uint32 tone=i<=taken?Mint:active?Gold:Quiet;
        page.disc(p.X,p.Y,22,Night);
        page.disc(p.X,p.Y,18,active?Gold:Deep);
        page.ring(p.X,p.Y,18,1.92,tone);
        if (i==0) page.sunrise(p.X,p.Y,12,tone);
        else if (i<=taken) page.star(p.X,p.Y,10,Mint);
        else page.print(FString::FromInt(i),p.X,p.Y-11,22,active?Night:White,Font::Book,Edge::Middle);
    }
}

void Voyage::drawPostOffice(double x,double y)
{
    using namespace Paper;
    const bool list=sheet==Page::PostOffice, receipt=sheet==Page::Receipt;
    const int index=list?FMath::Clamp(selected,0,RunCount-1):trip.course;
    const auto& route=Runs[index];
    const double size=bigger()?25.:22.;
    const FString par=FString::FromInt(route.parSeconds)+TEXT(" s");
    const FString title=list?FString(say(TEXT("Poštové trate"),TEXT("Stamp runs"))):
                         receipt?runStatus(trip.grade()):runTitle(index);
    page.print(title,x-1,y+48,55,Ivory,Font::Display,Edge::Left,1,537);
    if (list)
    {
        page.print(say(TEXT("Pristaň do kruhu pod každou obálkou."),
                       TEXT("Land inside the circle beneath each letter.")),
                   x,y+116,size,Gold,Font::Book,Edge::Left,1,602);
        page.line(x,y+391,x+604,y+391,1.44,Line);
        page.paragraph(runNote(index,false),x,y+410,600,size,Ivory,1.2);
        drawRoute(index,-2,x,y+551);
        page.print(say(TEXT("Zlato bez návratu do "),TEXT("Gold with no recalls in "))+par,
                   x,y+618,size,Gold,Font::Book,Edge::Left,1,363);
        page.print(say(TEXT("Čas ťa nezastaví."),TEXT("No time limit.")),
                   x+605,y+618,size,Quiet,Font::Book,Edge::Right,1,231);
        page.print(say(TEXT("Rekordy len do vypnutia hry"),TEXT("Best times last until you quit")),
                   x+270,y+681,size,Quiet,Font::Book,Edge::Left,1,347);
        return;
    }
    if (receipt) drawSeal(x+556,y+95,51,trip.grade());
    const FString label=receipt?runTitle(index):FString(say(TEXT("Plán trate"),TEXT("Route map")));
    page.print(FString::Printf(TEXT("0%d    ·    "),index+1)+label,x,y+120,24,Gold,Font::Book,Edge::Left,1,481);
    page.paragraph(runNote(index,receipt),x,y+178,596,size,Ivory,1.24);
    drawRoute(index,trip.stamped,x,y+310);
    page.line(x,y+368,x+604,y+368,1.55,Line);
    const FString countText=FString::Printf(TEXT("%d / %d"),trip.stamped,route.length);
    const FString captions[]{say(TEXT("PEČIATKY"),TEXT("STAMPS")),
        say(TEXT("NÁVRATY"),TEXT("RECALLS")),say(TEXT("ČAS"),TEXT("TIME")),
        say(TEXT("ZLATO"),TEXT("GOLD"))};
    const FString values[]{countText,FString::FromInt(trip.save.rescues),dialTime(trip.save.ticks),par};
    for (int i=0;i<4;++i)
    {
        const double u=x+i*155;
        page.print(captions[i],u,y+389,bigger()?20:18,Quiet,Font::Caps,Edge::Left,1,142);
        page.print(values[i],u,y+417,31,i==3?Gold:White,Font::Book,Edge::Left,1,145);
    }
    if (receipt)
    {
        const FString best=FString(say(TEXT("Najlepší čas    "),TEXT("Session best    ")))+dialTime(bestRun[index]);
        page.print(best,x,y+477,size,Mint,Font::Book,Edge::Left,1,313);
        if (race) page.print(splitMessage(),x+602,y+477,size,Gold,Font::Book,Edge::Right,1,278);
        else if (!fastTrace[index].ready())
            page.print(say(TEXT("Skús to bez návratu."),TEXT("Try without recalls.")),
                       x+602,y+477,size,Gold,Font::Book,Edge::Right,1,275);
        return;
    }
    page.paragraph(race?say(TEXT("Papierová lastovička opakuje tvoj najrýchlejší let bez návratov."),
                              TEXT("The paper swallow replays your fastest flight without recalls.")):
                       say(TEXT("Zastav sa v strede značky. Na dlhých úsekoch preleť svietiacim kruhom."),
                           TEXT("Pause at the centre of each mark. On long legs fly through the glowing halo.")),
                   x,y+480,601,size,White,1.26);
    page.key(controller?TEXT("RB"):TEXT("C"),x+22,y+579,35,Gold);
    page.print(say(TEXT("Natočiť kameru k obálke"),TEXT("Face the next letter")),x+61,y+567,size,Ivory);
    page.key(controller?TEXT("LB"):TEXT("R"),x+22,y+630,35,Gold);
    page.print(say(TEXT("Späť k poslednej pečiatke"),TEXT("Return to the last stamp")),x+61,y+618,size,Ivory);
}

void Voyage::drawRun()
{
    using namespace Paper;
    const auto& route=Runs[trip.course];
    const double x=32,y=29;
    const double small=bigger()?22:18;
    const int number=trip.stamped+1;
    const auto delta=trip.objective()-trip.feet;
    const double distance=delta.along();
    page.panel(x,y,364,97,13,Shade,.958);
    const double u=x+50,v=y+49;
    page.ring(u,v,31,2,Quiet,.658);
    if (trip.dwell>0)
        page.ring(u,v,31,5,Mint,1,-Circle*.25,Circle*trip.dwell/StampTicks);
    page.print(FString::FromInt(number),u,v-18,34,Gold,Font::Display,Edge::Middle);
    page.print(FString(say(TEXT("PEČIATKA"),TEXT("STAMP")))+
               FString::Printf(TEXT("   %d / %d"),number,route.length),x+101,y+14,small,Gold,
               Font::Caps,Edge::Left,1,245);
    page.print(runTitle(trip.course),x+100,y+44,bigger()?31:28,White,Font::Display,Edge::Left,1,246);

    const double r=page.w-298;
    page.panel(r,y,266,97,13,Shade,.961);
    const FString aim=race?FString(say(TEXT("Rekord "),TEXT("Best ")))+dialTime(fastTrace[trip.course].duration):
                      say(TEXT("Zlato do "),TEXT("Gold in "))+FString::FromInt(route.parSeconds)+TEXT(" s");
    page.print(aim,r+18,y+15,small,Gold,Font::Book,Edge::Left,1,133);
    page.print(dialTime(trip.save.ticks),r+18,y+43,31,White,Font::Book,Edge::Left,1,135);
    page.line(r+158,y+13,r+158,y+83,1.4,Line);
    page.ring(r+212,y+44,27,1.5,Line);
    const double bearing=std::atan2(delta.y,delta.x)-scene.yaw;
    const FVector2D arrow(std::sin(bearing),-std::cos(bearing));
    const FVector2D centre(r+212,y+44),tip=centre+arrow*19;
    if (distance<StampRadius && trip.pad==trip.nextPost()) page.star(centre.X,centre.Y,16,Mint);
    else for (int side : {-1,1})
    {
        const auto tail=centre-arrow*9+FVector2D(-arrow.Y,arrow.X)*side*13;
        page.line(tip.X,tip.Y,tail.X,tail.Y,4,Gold);
    }
    page.print(FString::FromInt(FMath::CeilToInt(distance))+TEXT(" m"),r+212,y+70,small,
               Mint,Font::Book,Edge::Middle);
    drawCompass();
    if (trip.rescue>0 || !ledger.settings.tips) return;
    const double base=page.h-57;
    page.panel(x,base-22,211,45,13,Shade,.958);
    page.key(controller?TEXT("View"):TEXT("Tab"),x+38,base,31,Gold);
    page.print(say(TEXT("Plán trate"),TEXT("Route map")),x+83,base-small*.5,small,Ivory,Font::Book,Edge::Left,1,117);
    if (race)
    {
        page.panel(page.w-280,base-22,248,45,13,Shade,.958);
        page.key(controller?TEXT("Y"):TEXT("G"),page.w-251,base,31,Mint);
        page.print(showBird?say(TEXT("Skryť lastovičku"),TEXT("Hide swallow")):
                            say(TEXT("Ukázať lastovičku"),TEXT("Show swallow")),
                   page.w-220,base-small*.5,small,Ivory,Font::Book,Edge::Left,1,176);
    }
    const FString face=controller?TEXT("RB"):TEXT("C");
    const FString jump=controller?TEXT("A"):say(TEXT("Medzerník"),TEXT("Space"));
    const bool far=trip.needsGate() || trip.pad==19;
    if (trip.pad==route.start && !trip.stamped && trip.motion<.31 && !far)
        drawPursuit(controller?TEXT("LS + A"):say(TEXT("W + Medzerník"),TEXT("W + Space")),
                    say(TEXT("Rozbehni sa a skoč z okraja"),TEXT("Run and jump from the edge")));
    else if (trip.pad==trip.nextPost())
        drawPursuit(controller?TEXT("LS"):TEXT("W A S D"),
                    say(TEXT("Zastav sa v strede značky"),TEXT("Stop inside the mark")),Mint);
    else if (trip.pad<0 && trip.below()==trip.nextPost())
        drawPursuit(jump,say(TEXT("Pusti a pristáň"),TEXT("Release to land")),Mint);
    else if (trip.pad>=0 && std::abs(angleDelta(scene.yaw,std::atan2(delta.y,delta.x)))>.43)
        drawPursuit(face,say(TEXT("Otoč sa k ďalšej obálke"),TEXT("Face the next letter")));
    else if (far || trip.spread || trip.boosted)
        drawPursuit(jump,trip.needsGate()?say(TEXT("Podrž a preleť kruhom"),TEXT("Hold and glide through the halo")):
                                              say(TEXT("Podrž a plachti k obálke"),TEXT("Hold to glide to the letter")),Mint);
    else if (trip.pad>=0)
        drawPursuit(jump,say(TEXT("Skoč z okraja plošiny"),TEXT("Jump from the edge")));
}
}
