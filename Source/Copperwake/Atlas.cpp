#include "Voyage.h"

namespace Wake
{
namespace Almanac
{
using namespace Scrip;

// Each province has its own stamp, cut from one of four original plates.
void stamp(Folio& f,int id,double x,double y,double size,double t)
{
    const double s=size*(1+.147*(1-smooth(t)));
    f.plate(Plate(int(Plate::Mills)+id/3),x,y,s,s,-8);
    f.plate(Plate::Cancellation,x-s*.57,y+s*.12,s*1.38,s*.38,-8,.69*smooth(t));
}

void coast(Folio& f,double x,double y,double w,double h)
{
    // Plane coordinates are lateral offsets. Fine graticules avoid hiding
    // ferry motion, branching spurs and the active landing marker.
    f.plate(Plate::Sphere,x+w*.5,y+h*.5,h-2,h-2,-15,.134);
    for (int i=1;i<=11;++i)
    {
        const double a=x+i*w/12;
        f.line(a,y+9,a,y+h-9,1.04,0xd7bb8d,.51);
    }
    for (int i=0;i<6;++i)
    {
        const double b=y+14+i*(h-28)/5;
        f.line(x+12,b,x+w-12,b,1.2,i%5?0xd7bb8d:Rule,i%5?.51:.638);
        f.lozenge(x+12,b,i%5?2.3:4.2,Rule);
        f.lozenge(x+w-12,b,i%5?2.3:4.2,Rule);
    }
}

void lanterns(Folio& f,double x,double y,unsigned found)
{
    for (int i=0; i<LightCount; ++i)
    {
        const auto dx=x+41*i;
        const bool lit=!!(found&(1u<<i));
        f.lantern(dx,y,lit);
    }
}

void indexMark(Folio& f,double x,double y,const FString& label,int index)
{
    f.line(x+44,y+15,x+91,y+15,1.52,Sienna,.783);
    f.print(FString::Printf(TEXT("%02d"),index+1),x,y+3,25,Sienna);
    f.print(label,x+111,y+4,23,Sienna);
}
}

void Voyage::drawSkyMap(int id,double x,double y,double w,double h,bool lit)
{
    using namespace Scrip;
    const auto& pattern=SkyCharts[id];
    const auto px=[&](int i){return x+pattern.sky[i].x*w/10;};
    const auto py=[&](int i){return y+pattern.sky[i].y*h/6;};
    for (int i=0; i<pattern.lines; ++i)
    {
        const int a=pattern.stroke[i],b=pattern.stroke[i+1];
        page.line(px(a),py(a),px(b),py(b),1.67,lit?Teal:Slate,lit?.96:.63);
    }
    for (int i=0; i<pattern.stars; ++i)
    {
        if (lit) page.halo(px(i),py(i),17,Sienna,.261);
        page.disc(px(i),py(i),6.1,Cream);
        page.star(px(i),py(i),lit?9.6:6.5,lit?Sienna:Slate);
    }
}

void Voyage::drawAtlas()
{
    using namespace Scrip;
    const double x=(page.w-1088)*.5,y=(page.h-810)*.5;
    const auto& atlas=ledger.book.atlas;
    const int id=selected<FlightCount?selected:bookFocus;
    const bool lit=atlas.cleared(id), active=atlas.open(id);
    const double speed=ledger.settings.steady?0:entered;
    const double phase=ledger.settings.steady?1:limit(entered*3.4);
    page.spread(x-57,y+2,1202,806,x+488);
    page.print(say(TEXT("Cesta veľryby"),TEXT("The Whale Trail")),x,y+37,55,Marine,Font::Display,Edge::Left,1,451);
    const double bx=x+514;
    page.print(say(TEXT("Súhvezdia"),TEXT("Charts")),bx,y+52,19,Slate);
    page.print(FString::Printf(TEXT("%d / 12"),atlas.chartCount()),bx,y+79,26,Sienna);
    page.print(say(TEXT("Lampáše"),TEXT("Lanterns")),bx+145,y+52,19,Slate);
    page.print(FString::Printf(TEXT("%d / 36"),atlas.lightCount()),bx+145,y+79,26,Sienna);
    page.print(say(TEXT("Kométy"),TEXT("Comets")),bx+290,y+52,19,Slate);
    page.print(FString::Printf(TEXT("%d / 12"),atlas.comets()),bx+290,y+79,26,Sienna);
    page.strike(x+4,y+119,460);
    page.line(bx,y+123,x+1085,y+123,1.5,Rule,.81);
    Almanac::stamp(page,id,bx+490,y+188,142,phase);
    const auto& title=trailRegion(id);
    Almanac::indexMark(page,bx+14,y+157,title,id);
    page.print(trailName(id),bx+13,y+207,45,Marine,Font::Display,Edge::Left,1,379);
    page.paragraph(active?trailStory(id,lit):trailAdvice(id),bx+16,y+277,521,bigger()?23:21.5,Black,1.232);
    const double centre=bx+450;
    page.plate(Plate::Sphere,centre,y+481,179,179,speed*1.6,.68);
    drawSkyMap(id,centre-62,y+445,124,72,lit);
    page.print(chartName(id),centre,y+571,20,lit?Sienna:Slate,Font::Book,Edge::Middle,1,182);
    page.line(bx+17,y+414,bx+310,y+414,1.42,Rule);
    const auto& mark=ledger.book.stopped[id];
    if (mark.active())
    {
        page.print(say(TEXT("Pokračovať v lete"),TEXT("Resume flight")),bx+17,y+431,22,Teal);
        const auto label=mark.strokes?say(TEXT("Čiary"),TEXT("Lines")):say(TEXT("Plošiny"),TEXT("Decks"));
        const int progress=mark.strokes?mark.strokes:mark.deck;
        const int total=mark.strokes?SkyCharts[id].lines:Flights[id].dock;
        page.print(FString::Printf(TEXT("%s   %d / %d"),label,progress,total),bx+17,y+468,23,Black);
        Almanac::lanterns(page,bx+32,y+523,unsigned(mark.lanterns));
        page.print(dialTime(mark.ticks),bx+17,y+561,22,Slate);
    }
    else if (lit)
    {
        page.print(say(TEXT("Najlepší čas"),TEXT("Best time")),bx+17,y+430,21,Slate);
        page.print(dialTime(atlas.best[id]),bx+17,y+463,32,Black);
        Almanac::lanterns(page,bx+32,y+532,atlas.lights[id]);
        page.print(say(TEXT("Získané lampáše"),TEXT("Lanterns found")),bx+17,y+565,20,Slate);
    }
    else if (active)
    {
        const TCHAR* actions[] {
            say(TEXT("Pohyb"),TEXT("Move")),
            say(TEXT("Skok a plachtenie"),TEXT("Jump and glide")),
            say(TEXT("Zdvih a hviezdy"),TEXT("Lift or chart"))
        };
        const FString keys[]{controller?TEXT("LS"):TEXT("WASD"),trailControls(false),trailControls(true)};
        for (int k=0; k<3; ++k)
        {
            const double at=y+455+k*43;
            page.key(keys[k],bx+67,at,32,k==2?Teal:Sienna);
            page.print(actions[k],bx+132,at-11,21,Black,Font::Book,Edge::Left,1,188);
        }
    }
    else
    {
        page.print(say(TEXT("Zatiaľ zamknuté"),TEXT("Locked")),bx+17,y+467,25,SealRed);
        page.print(say(TEXT("Prejsť na potrebný let"),TEXT("Find the required flight")),
                   bx+17,y+511,20,Slate,Font::Book,Edge::Left,1,279);
    }
    page.line(bx+18,y+606,bx+553,y+606,1.42,Rule);
    const auto goal=FString::Printf(TEXT("  %d s"),Flights[id].parSeconds);
    page.sunrise(bx+58,y+632,16,Sienna);
    page.print(FString(say(TEXT("Kométa"),TEXT("Comet")))+goal+
               say(TEXT("    ·    3 lampáše    ·    bez pádu"),TEXT("    ·    3 lanterns    ·    no recalls")),
               bx+88,y+621,21,Sienna,Font::Book,Edge::Left,1,455);
    page.print(active?say(TEXT("Čas sa pri spájaní hviezd zastaví."),TEXT("The clock stops while you trace the stars.")):
                        say(TEXT("Výber ťa presunie na odomknutú cestu."),TEXT("Select to jump to an open route.")),
               bx+17,y+660,19,Slate,Font::Book,Edge::Left,1,503);
    page.print(say(TEXT("Atlas sa ukladá v počítači."),TEXT("Atlas progress saves locally.")),
               bx+556,y+751,19,Slate,Font::Book,Edge::Right,1,356);
    // Leave room for the Slovak W/S prompt when the canvas is only 1152 units wide.
    const double regionKey=FMath::Max(626.,bx+39.);
    page.key(controller?TEXT("LB  RB"):TEXT("A  D"),regionKey,y+761,30,Slate);
    page.print(say(TEXT("Oblasť"),TEXT("Region")),regionKey+53,y+751,19,Slate);
}

void Voyage::drawTrailResult(double x,double y)
{
    using namespace Scrip;
    const int id=trip.flight;
    const auto& atlas=ledger.book.atlas;
    const bool together=finalLantern || (id==FlightCount-1 && atlas.reunited());
    const bool comet=trip.lanterns==7 && !trip.save.rescues && trip.save.ticks<=trip.trail().parSeconds*Hertz;
    const double phase=ledger.settings.steady?1:limit(entered*3.7);
    Almanac::stamp(page,id,x+559,y+86,124,phase);
    Almanac::indexMark(page,x,y+62,trailRegion(id),id);
    page.print(together?say(TEXT("Znova spolu"),TEXT("Together again")):chartName(id),
               x,y+116,59,Marine,Font::Display,Edge::Left,1,473);
    page.paragraph(trailStory(id,true),x,y+213,521,bigger()?25:23,Black,1.254);
    page.line(x,y+358,x+506,y+358,1.32,Sienna,.528);
    page.print(dialTime(trip.save.ticks),x,y+383,34,Sienna);
    Almanac::lanterns(page,x+192,y+398,trip.lanterns);
    const FString total=FString::Printf(TEXT("%d / 36"),atlas.lightCount());
    page.print(total,x+372,y+385,28,Marine);
    const auto* stamp=comet?say(TEXT("Kométa za čistý let"),TEXT("Comet for a clean flight")):
                      personalBest?say(TEXT("Nový osobný rekord"),TEXT("Personal best")):
                      say(TEXT("Súhvezdie svieti"),TEXT("Constellation lit"));
    page.print(stamp,x,y+439,23,Teal);
    if (comet) page.plate(Plate::Wax,x+317,y+455,52,52,-7+10*phase);
    else if (trip.save.rescues>0)
        page.print(FString(say(TEXT("Návraty   "),TEXT("Recalls   ")))+FString::FromInt(trip.save.rescues),
                   x+331,y+439,21,Slate,Font::Book,Edge::Left,1,164);
    const FString onward=together?FString(say(TEXT("Všetkých dvanásť súhvezdí žiari."),TEXT("All twelve constellations are alight."))):
        FString(say(TEXT("Ďalej    ·    "),TEXT("Next    ·    ")))+trailName(atlas.next(id));
    page.print(onward,x,y+482,21,Slate,Font::Book,Edge::Left,1,516);
}

void Voyage::drawTrailJournal()
{
    using namespace Scrip;
    const double x=(page.w-1088)*.5,y=(page.h-810)*.5;
    page.spread(x-57,y+2,1202,806,x+650);
    Almanac::indexMark(page,x+18,y+51,trailRegion(trip.flight),trip.flight);
    page.print(trailName(trip.flight),x+17,y+98,46,Marine,Font::Display,Edge::Left,1,439);
    Almanac::coast(page,x,y+179,626,322);
    Almanac::stamp(page,trip.flight,x+554,y+92,111,1);
    const auto& plan=trip.trail();
    double lo=0, hi=0;
    for (int i=0; i<PadCount; ++i)
    {
        if (!trip.present(i)) continue;
        lo=FMath::Min(lo,trip.platform(i).y);
        hi=FMath::Max(hi,trip.platform(i).y);
    }
    const auto px=[&](int i) {return x+54+517*trip.platform(i).x/trip.platform(plan.dock).x;};
    const auto py=[&](int i) {return y+334+(trip.platform(i).y-(lo+hi)*.5)*214/FMath::Max(hi-lo,22.);};
    for (int i=1; i<PadCount; ++i)
    {
        if (!trip.present(i)) continue;
        const bool bank=i>plan.dock;
        const int from=bank?plan.returns[i-plan.dock-1]:i-1;
        page.line(px(from),py(from),px(i),py(i),bank?1.87:3.34,bank?Sienna:(i<=trip.waypoint?Teal:Rule));
    }
    for (int i=0; i<PadCount; ++i)
    {
        if (!trip.present(i)) continue;
        const bool there=i==(trip.pad<0?trip.departed:trip.pad);
        page.disc(px(i),py(i),there?11:8,Cream);
        page.disc(px(i),py(i),there?7:5,there?0xffbd36:i<=trip.waypoint?Teal:Slate);
        if (there)
        {
            page.ring(px(i),py(i),15,2.6,Sienna);
            page.plate(Plate::Letter,px(i),py(i)+31,31,31);
        }
        if (i==trip.nextIsle()) page.ring(px(i),py(i),13,1.99,Black);
        for (int j=0; j<3; ++j)
            if (plan.lanterns[j]==i && !(trip.lanterns & (1u<<j)))
                page.star(px(i),py(i)-19,10,Sienna);
    }
    page.print(say(TEXT("Obálka označuje tvoju polohu, hviezdy označujú lampáše."),
                   TEXT("The letter marks your position. Stars mark unlit lanterns.")),
               x+14,y+519,19,Slate,Font::Book,Edge::Left,1,595);
    page.paragraph(trailAdvice(trip.flight),x+14,y+559,591,22,Black,1.27);
    const double col=x+686;
    page.print(say(TEXT("Ovládanie"),TEXT("Controls")),col,y+115,32,Sienna);
    const FString keys[]{controller?TEXT("LS"):TEXT("WASD"),trailControls(false),trailControls(true),
        controller?TEXT("RB"):TEXT("C"),controller?TEXT("LB"):TEXT("R"),
        controller?TEXT("RS"):say(TEXT("Myš"),TEXT("Mouse")),controller?TEXT("Y"):TEXT("H")};
    const TCHAR* actions[]{say(TEXT("Pohyb"),TEXT("Move")),
        say(TEXT("Drž skok a plachti"),TEXT("Hold jump to glide")),
        say(TEXT("Zdvih alebo súhvezdie"),TEXT("Lift or chart")),
        say(TEXT("Pohľad na ďalší ostrov"),TEXT("Face next island")),
        say(TEXT("Návrat na plošinu"),TEXT("Recall to landing")),
        say(TEXT("Otáčanie kamery"),TEXT("Look around")),
        say(TEXT("Rada pri súhvezdí"),TEXT("Chart hint"))};
    for (int i=0; i<7; ++i)
    {
        const double at=y+198+52*i;
        page.key(keys[i],col+47,at,32,Sienna);
        page.print(actions[i],col+111,at-12,bigger()?24:22,Black,Font::Book,Edge::Left,1,268);
    }
    page.line(col,y+551,col+373,y+551,1.34,Rule);
    page.paragraph(say(TEXT("Po pristátí môžeš opäť použiť zdvih. Pri majáku spoj každú čiaru iba raz."),
                       TEXT("Landing restores your lift. At the lighthouse, trace every line exactly once.")),
                   col,y+578,381,21,Teal,1.27);
}
}
