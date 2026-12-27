#include "Voyage.h"

namespace Wake
{
namespace Menu
{
double margin(const Folio& f) { return limit(f.w*.061,68,124); }
double top(const Folio& f) { return (f.h-810)*.5; }

void ornament(Folio& f,double x,double y,const FString& caption)
{
    using namespace Scrip;
    f.plate(Plate::Wings,x+49,y+14,115,57.5);
    f.line(x+114,y+16,x+143,y+16,1.3,Brass);
    f.print(caption,x+158,y+4,20,Sienna,Font::Caps,Edge::Left,1,377);
}

void arrow(Folio& f,double x,double y,uint32 tint,int direction=1)
{
    f.line(x-4*direction,y-6,x+2*direction,y,2.4,tint);
    f.line(x+2*direction,y,x-4*direction,y+6,2.4,tint);
}

void impression(Folio& f,Plate region,double x,double y,double side,double phase=1)
{
    const double r=side*(1+.2*(1-smooth(phase)));
    f.plate(region,x,y,r,r,-7);
    f.plate(Plate::Cancellation,x-side*.55,y+side*.13,side*1.35,side*.37,-8,.826*smooth(phase));
    f.ring(x-side*.64,y+side*.16,side*.228,1.7,Scrip::Sienna,.784*smooth(phase));
    f.ring(x-side*.64,y+side*.16,side*.174,1.1,Scrip::Sienna,.81*smooth(phase));
}

void postmark(Folio& f,double x,double y,double s,double phase)
{
    const double r=2*s*(1+.15*(1-smooth(phase)));
    f.plate(Plate::Cancellation,x-s*1.24,y+3,s*3.86,s*.89,-7,.603);
    f.plate(Plate::Wax,x,y,r,r,-9+9*smooth(phase));
}

// A flying letter orbits the etched map in the empty margin of the cover.
// All art stays outside the column used by the longest bilingual menu.
void voyage(Folio& f,double x,double y,double time)
{
    using namespace Scrip;
    const auto location=[&](double angle)
    {
        return FVector2D(x+81*std::cos(angle)+13*std::cos(3*angle),
                         y+161*std::sin(angle)-25*std::cos(2*angle));
    };
    f.plate(Plate::Sphere,x,y+23,263,263,16,.21);
    for (int i=0;i<47;++i)
    {
        const double a=i*Circle/47;
        const auto start=location(a),end=location(a+.068);
        f.line(start.X,start.Y,end.X,end.Y,1.75,Teal,.629);
    }
    const auto point=location(time*.267-1.715);
    f.plate(Plate::Letter,point.X,point.Y,48,48,-17+7*std::cos(time*.267));
    f.star(x-88,y-51,11,Sienna);
    f.star(x+26,y+176,9,Sienna);
    f.plate(Plate::Wings,x,y+21,163,81,-13);
}
}

FString Voyage::chapter(int area) const
{
    switch (area)
    {
        case 0: return say(TEXT("Ranná pošta"),TEXT("Dawn Post"));
        case 1: return say(TEXT("Záhrada zvoncov"),TEXT("Chime Garden"));
        case 2: return say(TEXT("Hviezdne hodiny"),TEXT("Star Clock"));
        default: return say(TEXT("Koruna slnka"),TEXT("Sun Crown"));
    }
}

FString Voyage::heading(int area) const
{
    if (!sk()) return chapter(area).ToUpper();
    switch (area)
    {
        case 0: return TEXT("RANNÁ POŠTA");
        case 1: return TEXT("ZÁHRADA ZVONCOV");
        case 2: return TEXT("HVIEZDNE HODINY");
        default: return TEXT("KORUNA SLNKA");
    }
}

FString Voyage::job(int area) const
{
    switch (area)
    {
        case 0: return say(TEXT("Prebuď maják"),TEXT("Wake the beacon"));
        case 1: return say(TEXT("Zahraj tri tóny"),TEXT("Play the three notes"));
        case 2: return say(TEXT("Zoraď prstence"),TEXT("Align the rings"));
        default: return say(TEXT("Doruč posledný lúč"),TEXT("Deliver the last ray"));
    }
}

void Voyage::layout()
{
    buttons.Reset();
    const double x=sheet==Page::Journal && trip.onTrail()?(page.w-1088)*.5+19:Menu::margin(page);
    const double y=Menu::top(page);
    double at=0,width=384,height=59;
    auto item=[&](Task action,const TCHAR* a,const TCHAR* b,FString value=FString{})
    {
        buttons.Add({action,say(a,b),value,x,y+at,width,height-6});
        at+=height;
    };
    switch (sheet)
    {
        case Page::Cover:
            at=ledger.resume() || ledger.best.fastest?327:351;
            width=421;
            if (ledger.resume() && ledger.best.fastest) height=43;
            else if (ledger.resume() || ledger.best.fastest) height=46;
            else height=56;
            if (ledger.resume())
            {
                item(Task::Resume,TEXT("Pokračovať"),TEXT("Continue"));
                item(Task::Fresh,TEXT("Nová cesta"),TEXT("New journey"));
            }
            else item(Task::Depart,ledger.best.fastest?TEXT("Ďalší let"):TEXT("Vydať sa na cestu"),
                     ledger.best.fastest?TEXT("Fly again"):TEXT("Begin journey"));
            if (ledger.best.fastest) item(Task::Night,TEXT("Nočná pošta"),TEXT("Moon Post"));
            item(Task::OpenBook,TEXT("Cesta veľryby"),TEXT("The Whale Trail"));
            item(Task::Help,TEXT("Letová príručka"),TEXT("Flight manual"));
            item(Task::Options,TEXT("Nastavenia"),TEXT("Options"));
            item(Task::Routes,TEXT("Poštové trate"),TEXT("Stamp runs"));
            item(Task::Exit,TEXT("Ukončiť hru"),TEXT("Quit game"));
            break;
        case Page::RoutesBook:
        {
            const double left=(page.w-1088)*.5;
            for (int i=0;i<FlightCount;++i)
                buttons.Add({Task::BeginFlight,trailName(i),FString{},left,y+142+i*43,465,40});
            buttons.Add({Task::Back,say(TEXT("Hlavné menu"),TEXT("Title screen")),FString{},left,y+676,272,46});
            break;
        }
        case Page::WhaleResult:
            at=531;
            width=469;
            height=52;
            if (finalLantern || (trip.flight==FlightCount-1 && ledger.book.atlas.reunited()))
            {
                item(Task::OpenBook,TEXT("Otvoriť atlas"),TEXT("Open the atlas"));
                item(Task::ReplayFlight,TEXT("Zopakovať let"),TEXT("Fly this route again"));
                item(Task::Home,TEXT("Hlavné menu"),TEXT("Title screen"));
                break;
            }
            if (ledger.book.atlas.cleared(FlightCount-1) && !ledger.book.atlas.reunited())
                item(Task::NextFlight,TEXT("Hľadať lampáše"),TEXT("Find missing lanterns"));
            else item(Task::NextFlight,TEXT("Ďalší let"),TEXT("Next flight"));
            item(Task::OpenBook,TEXT("Otvoriť atlas"),TEXT("Open the atlas"));
            item(Task::ReplayFlight,TEXT("Zopakovať let"),TEXT("Fly this route again"));
            break;
        case Page::PostOffice:
        {
            constexpr Task launches[RunCount] {Task::FirstRun,Task::SecondRun,Task::ThirdRun,Task::FourthRun};
            width=603;
            at=166;
            height=53;
            for (int i=0;i<RunCount;++i)
            {
                const FString name=FString::Printf(TEXT("0%d    "),i+1)+runTitle(i);
                item(launches[i],*name,*name,ledger.book.bestRun[i]?dialTime(ledger.book.bestRun[i]):TEXT(""));
            }
            at=670;
            width=248;
            item(Task::Back,TEXT("Späť"),TEXT("Back"));
            break;
        }
        case Page::Receipt:
            at=530;
            width=454;
            height=49;
            if (trip.course+1<RunCount) item(Task::NextRun,TEXT("Ďalšia trať"),TEXT("Next route"));
            if (ledger.book.fastTrace[trip.course].ready())
                item(Task::Race,TEXT("Predbehni lastovičku"),TEXT("Race the paper swallow"));
            item(Task::RetryRun,TEXT("Zopakovať trať"),TEXT("Fly this route again"));
            item(Task::Routes,TEXT("Vybrať inú trať"),TEXT("Choose a route"));
            break;
        case Page::Night:
            at=593;
            item(Task::LaunchNight,TEXT("Spustiť nočný let"),TEXT("Fly by moonlight"));
            item(Task::Back,TEXT("Späť"),TEXT("Back"));
            break;
        case Page::Expired:
            at=528;
            item(Task::Retry,TEXT("Skúsiť znova"),TEXT("Try again"));
            item(Task::Home,TEXT("Hlavné menu"),TEXT("Title screen"));
            break;
        case Page::Letter:
            at=599;
            width=388;
            item(Task::Restore,TEXT("Vziať zásielku"),TEXT("Take the letter"));
            item(Task::Back,TEXT("Späť"),TEXT("Back"));
            break;
        case Page::Pause:
            at=296;
            item(Task::Back,TEXT("Pokračovať"),TEXT("Resume"));
            if (trip.onTrail())
            {
                width=424;
                item(Task::Journal,TEXT("Mapa a ovládanie"),TEXT("Map and controls"));
                item(Task::Options,TEXT("Nastavenia"),TEXT("Options"));
                if (!trip.arranging) item(Task::Recall,TEXT("Návrat na plošinu"),TEXT("Recall to landing"));
                item(Task::ReplayFlight,TEXT("Zopakovať let"),TEXT("Fly this route again"));
                item(Task::OpenBook,TEXT("Uložiť let a otvoriť atlas"),TEXT("Save flight and open atlas"));
                item(Task::Home,TEXT("Hlavné menu"),TEXT("Title screen"));
                break;
            }
            item(Task::Journal,trip.training()?TEXT("Plán trate"):TEXT("Letový denník"),
                 trip.training()?TEXT("Route map"):TEXT("Flight log"));
            item(Task::Help,TEXT("Letová príručka"),TEXT("Flight manual"));
            item(Task::Options,TEXT("Nastavenia"),TEXT("Options"));
            item(Task::Recall,TEXT("Návrat na plošinu"),TEXT("Recall to landing"));
            item(Task::Home,TEXT("Hlavné menu"),TEXT("Title screen"));
            if (trip.training()) item(Task::RetryRun,TEXT("Zopakovať trať"),TEXT("Fly this route again"));
            break;
        case Page::Options:
        {
            const auto& p=ledger.settings;
            const auto state=[&](bool on) -> FString
            {
                return on ? say(TEXT("Zap."),TEXT("On")) : say(TEXT("Vyp."),TEXT("Off"));
            };
            at=151;
            height=47;
            width=604;
            item(Task::Language,TEXT("Jazyk"),TEXT("Language"),sk()?TEXT("Slovenčina"):TEXT("English"));
            item(Task::Score,TEXT("Hudba"),TEXT("Music"),FString::FromInt(p.score*10)+TEXT("%"));
            item(Task::Effects,TEXT("Zvuky"),TEXT("Effects"),FString::FromInt(p.effects*10)+TEXT("%"));
            item(Task::Sensitivity,TEXT("Rýchlosť kamery"),TEXT("Camera speed"),FString::FromInt(p.sensitivity));
            item(Task::Vertical,TEXT("Obrátiť zvislý pohyb"),TEXT("Invert vertical look"),state(p.invert));
            item(Task::Motion,TEXT("Menej pohybu kamery"),TEXT("Reduce camera motion"),state(p.steady));
            item(Task::Hints,TEXT("Rady počas letu"),TEXT("Flight tips"),state(p.tips));
            item(Task::Stopwatch,TEXT("Stopky"),TEXT("Stopwatch"),state(p.timer));
            item(Task::Assist,TEXT("Pomoc pri pristávaní"),TEXT("Landing assistance"),state(p.assist));
            item(Task::Large,TEXT("Väčšie písmo v hre"),TEXT("Larger flight text"),state(bigger()));
            at=679;
            width=248;
            item(Task::Back,TEXT("Hotovo"),TEXT("Done"));
            break;
        }
        case Page::Help:
        case Page::Journal:
            at=670;
            width=248;
            item(Task::Back,TEXT("Späť"),TEXT("Back"));
            break;
        case Page::Confirm:
            at=436;
            item(Task::Back,TEXT("Späť"),TEXT("Go back"));
            item(Task::Confirm,quitPrompt?TEXT("Ukončiť hru"):TEXT("Začať odznova"),
                               quitPrompt?TEXT("Quit game"):TEXT("Start over"));
            break;
        case Page::Delivered:
            at=551;
            item(Task::Retry,TEXT("Letieť znova"),TEXT("Fly again"));
            if (!trip.night) item(Task::Night,TEXT("Nočná pošta"),TEXT("Moon Post"));
            item(Task::Home,TEXT("Hlavné menu"),TEXT("Title screen"));
            break;
        default: break;
    }
}

void Voyage::drawButtons()
{
    using namespace Scrip;
    const bool options=sheet==Page::Options;
    const bool quiet=ledger.settings.steady;
    const double bob=quiet?0:std::sin(entered*4.316)*3;
    for (int i=0;i<buttons.Num();++i)
    {
        const auto& item=buttons[i];
        const bool current=i==selected;
        const double x=item.x,y=item.y,w=item.w,h=item.h;
        const double middle=y+h*.5;
        const uint32 tint=current?SealRed:Marine;
        if (sheet==Page::RoutesBook && i<FlightCount)
        {
            const bool available=ledger.book.atlas.open(i);
            if (i%3==0)
            {
                page.line(x+2,y-2,x+w,y-2,1.2,Rule,.66);
                page.lozenge(x+3,y-2,4,Brass);
            }
            if (current)
            {
                page.strike(x+39,y+h-1,w-64);
                page.plate(Plate::Quill,x+17+bob,y+h-6,43,15,-9);
            }
            page.print(FString::Printf(TEXT("%02d"),i+1),x+10,middle-11,21,
                       current?SealRed:available?Sienna:Slate);
            page.print(item.label,x+54,middle-12,bigger()?24:22,current?SealRed:available?Black:Slate,
                       Font::Book,Edge::Left,1,w-190);
            if (!available)
            {
                page.ring(x+w-30,middle-3,6,2.4,tint,1,Circle*.5,Circle*.5);
                page.rectangle(x+w-39,middle-4,18,12,tint);
                page.disc(x+w-30,middle+1,2.5,Milk);
            }
            else
            {
                if (ledger.book.stopped[i].active())
                    page.print(say(TEXT("Pokračovať"),TEXT("Resume")),x+w-34,middle-10,
                               20,Teal,Font::Book,Edge::Right,1,99);
                else if (ledger.book.atlas.cleared(i))
                {
                    if (ledger.book.atlas.clean[i] && ledger.book.atlas.clean[i]<=Flights[i].parSeconds*Hertz)
                        page.sunrise(x+w-104,middle,14,Sienna);
                    for (int k=0;k<3;++k)
                    {
                        const double dx=x+w-76+k*18;
                        if (ledger.book.atlas.lights[i]&(1<<k)) page.lozenge(dx,middle,7,Teal);
                        else page.ring(dx,middle,4.7,1.5,Slate);
                    }
                }
            }
            if (current) Menu::arrow(page,x+w-14+bob,middle,SealRed);
            continue;
        }
        const bool roster=sheet==Page::PostOffice && i<RunCount;
        const bool adjust=options && !item.value.IsEmpty();
        const double size=options?(bigger()?24:22):(bigger()?27:25);
        const double px=x+47;
        if (current)
        {
            page.plate(Plate::Letter,x+18+bob,middle+1,36,36,-9);
            page.strike(px,y+h-2,w-68);
        }
        else if (roster || adjust) page.line(px,y+h-2,x+w-25,y+h-2,1.23,Brass,.39);
        else page.lozenge(x+19,middle,4.1,Brass);
        const double maxText=w-(adjust?313:roster?259:sheet==Page::Cover?132:80);
        page.print(item.label,px,middle-size*.51,size,tint,Font::Book,Edge::Left,1,maxText);
        if (roster)
        {
            if (ledger.book.bestGrade[i]) drawSeal(x+w-180,middle,17,ledger.book.bestGrade[i]);
            const FString marks=FString::FromInt(Runs[i].length)+say(i==0?TEXT(" úseky"):TEXT(" úsekov"),TEXT(" stops"));
            page.print(item.value.IsEmpty()?marks:item.value,x+w-46,middle-11,22,current?SealRed:Teal,
                       Font::Book,Edge::Right,1,119);
            if (current) Menu::arrow(page,x+w-20+bob,middle,tint);
        }
        else if (adjust)
        {
            const auto& p=ledger.settings;
            const int setting=item.command==Task::Effects?p.effects:item.command==Task::Score?p.score:
                              item.command==Task::Sensitivity?p.sensitivity:-1;
            if (setting>=0)
            {
                const double u=x+w-279;
                page.ring(u,middle+5,13,2.4,Marine,1,-Circle*.53,Circle*.56);
                const double angle=Circle*(.47+.056*setting);
                page.line(u,middle+5,u+11*std::cos(angle),middle+5+11*std::sin(angle),2.6,SealRed);
                page.disc(u,middle+5,3,Sienna);
            }
            page.print(item.value,x+w-111,middle-size*.51,size,current?SealRed:Teal,
                       Font::Book,Edge::Middle,1,132);
            Menu::arrow(page,x+w-195,middle,tint,-1);
            Menu::arrow(page,x+w-27,middle,tint);
        }
        else if (current) Menu::arrow(page,x+w-23+bob,middle,tint);
        if (item.command==Task::OpenBook && sheet==Page::Cover)
        {
            for (int k=0;k<3;++k)
            {
                const double a=x+w-90+k*19, b=middle+(k==1?-7:4);
                if (k) page.line(a-19,middle+(k==1?4:-7),a,b,1.75,Teal);
                page.star(a,b,k==1?8:5.7,Teal);
            }
        }
        if (item.command==Task::Routes && sheet==Page::Cover)
            page.plate(Plate::Wax,x+w-67,middle,34,34);
        if (item.command==Task::Night)
        {
            page.disc(x+w-66,middle,11,Teal);
            page.disc(x+w-62,middle-3.5,9.78,Cream);
        }
    }

    // The hanging tab shares an input box with the two live language choices.
    const double ax=page.w-172;
    page.plate(Plate::Tab,ax+70,45,190,103);
    page.key(TEXT("L"),ax+23,45,28,Marine);
    page.print(TEXT("SK"),ax+45,34,21,sk()?SealRed:Slate);
    page.line(ax+78,34,ax+78,56,1.2,Brass);
    page.print(TEXT("EN"),ax+88,34,21,sk()?Slate:SealRed);
    page.strike(ax+(sk()?45:88),57,23);
    const bool atlas=sheet==Page::RoutesBook || (sheet==Page::Journal && trip.onTrail());
    const double x=atlas?(page.w-1088)*.5+7:Menu::margin(page);
    const double y=Menu::top(page)+761;
    page.key(controller?TEXT("A"):TEXT("Enter"),x+29,y,30,Teal);
    page.print(say(TEXT("Vybrať"),TEXT("Select")),x+69,y-10,20,Marine);
    page.key(controller?TEXT("B"):TEXT("Esc"),x+191,y,30,Teal);
    page.print(say(TEXT("Späť"),TEXT("Back")),x+225,y-10,20,Marine);
    if (!controller && buttons.Num()>1)
    {
        page.key(TEXT("W S"),x+(atlas?311:345),y,30,Teal);
        page.print(say(TEXT("Prechádzať"),TEXT("Navigate")),x+(atlas?348:381),y-10,20,Marine);
    }
}

void Voyage::drawCover()
{
    using namespace Scrip;
    const double x=Menu::margin(page),y=Menu::top(page);
    const double phase=ledger.settings.steady?1:limit(entered*2.7);
    page.stationery(x+723,phase);
    Menu::ornament(page,x,y+77,say(TEXT("NEBESKÁ POŠTA"),TEXT("THE SKY POST")));
    Menu::impression(page,Plate::Beacon,x+555,y+84,122,phase);
    page.print(TEXT("Copperwake"),x-5,y+151,105,Marine,Font::Display,Edge::Left,1,618);
    page.print(say(TEXT("Doruč posledný lúč rána."),TEXT("Deliver the last ray of dawn.")),
               x+3,y+269,28,Sienna,Font::Book,Edge::Left,1,558);
    Menu::voyage(page,x+530,y+462,ledger.settings.steady?0:entered);
    if (ledger.resume())
    {
        const auto& last=ledger.last;
        page.print(chapter(last.passage)+TEXT("    ·    ")+dialTime(last.ticks,false),
                   x+18,y+684,22,Teal,Font::Book,Edge::Left,1,531);
    }
    else if (ledger.best.fastest)
    {
        const bool perfect=ledger.best.allLights>0;
        const FString record=perfect?say(TEXT("Všetky svetlá"),TEXT("All lights")):
                                     say(TEXT("Najlepší čas"),TEXT("Best time"));
        page.star(x+14,y+684,14,Sienna);
        page.print(record+TEXT("    ·    ")+dialTime(perfect?ledger.best.allLights:ledger.best.fastest),
                   x+46,y+673,22,Sienna);
    }
}

void Voyage::drawMenu()
{
    using namespace Scrip;
    const double x=Menu::margin(page),y=Menu::top(page);
    const double phase=ledger.settings.steady?1:limit(entered*4.8);
    if (session && sheet!=Page::WhaleResult) page.rectangle(0,0,page.w,page.h,Paper::Shade,.227);
    page.stationery(x+723,phase);
    if (sheet==Page::Pause || sheet==Page::Confirm || sheet==Page::Expired || sheet==Page::Letter)
    {
        const double at=sheet==Page::Letter?y+669:sheet==Page::Pause?y+114:y+567;
        if (sheet==Page::Letter) Menu::postmark(page,x+539,at,61,phase);
        else if (sheet==Page::Pause) Menu::impression(page,trip.onTrail()?Plate(int(Plate::Mills)+trip.flight/3):
                                                     Plate::Beacon,x+563,y+83,104,phase);
        else page.plate(Plate::Sphere,x+518,at,157,157,0,.62);
    }
    else if (sheet==Page::Night)
    {
        page.plate(Plate::Sphere,x+535,y+132,163,163,-13,.88);
        page.disc(x+535,y+132,48,Marine);
        page.disc(x+555,y+123,39,Cream);
        page.star(x+554,y+139,12,Sienna);
    }
    else if (sheet==Page::Options || sheet==Page::Help)
        page.plate(Plate::Quill,x+503,y+91,179,52,-7);
    switch (sheet)
    {
        case Page::WhaleResult:
            drawTrailResult(x,y);
            break;
        case Page::PostOffice:
        case Page::Receipt:
            drawPostOffice(x,y);
            break;
        case Page::Pause:
            Menu::ornament(page,x,y+66,say(TEXT("LET POZASTAVENÝ"),TEXT("FLIGHT PAUSED")));
            if (trip.onTrail())
            {
                page.print(trailName(trip.flight),x,y+132,62,Marine,Font::Display,Edge::Left,1,582);
                page.print(FString(say(TEXT("Lampáše   "),TEXT("Lanterns   ")))+FString::Printf(TEXT("%d / 3"),count(trip.lanterns))+
                    TEXT("    ·    ")+dialTime(trip.save.ticks),x,y+222,24,Sienna);
                break;
            }
            page.print(trip.training()?runTitle(trip.course):chapter(trip.save.passage),x,y+132,62,Marine,Font::Display,Edge::Left,1,582);
            page.print((trip.training()?FString(say(TEXT("Pečiatky"),TEXT("Stamps")))+
                       FString::Printf(TEXT("  %d / %d"),trip.stamped,Runs[trip.course].length):job(trip.save.passage))+TEXT("    ·    ")+dialTime(trip.save.ticks),
                       x,y+222,24,Sienna,Font::Book,Edge::Left,1,551);
            break;
        case Page::Confirm:
        {
            Menu::ornament(page,x,y+135,say(TEXT("NEBESKÁ POŠTA"),TEXT("THE SKY POST")));
            const auto title=quitPrompt?say(TEXT("Ukončiť hru?"),TEXT("Quit the game?")):
                                          say(TEXT("Nová cesta?"),TEXT("New journey?"));
            page.print(title,x,y+212,63,Marine,Font::Display,Edge::Left,1,631);
            const auto note=quitPrompt?
                say(TEXT("K uloženej zásielke sa môžeš vrátiť cez hlavné menu."),
                    TEXT("You can return to a saved delivery from the title screen.")):
                say(TEXT("Keď vezmeš novú zásielku, nahradí uloženú cestu. Osobné rekordy ti zostanú."),
                    TEXT("Taking a new letter will replace your saved journey. Your personal records will stay."));
            page.paragraph(note,x,y+313,569,24,Black);
            break;
        }
        case Page::Night:
            Menu::ornament(page,x,y+76,say(TEXT("VÝZVA NA ČAS"),TEXT("TIMED CHALLENGE")));
            page.print(say(TEXT("Nočná pošta"),TEXT("Moon Post")),x,y+141,67,Marine,Font::Display);
            page.paragraph(say(TEXT("Na doručenie máš 90 sekúnd. Preleť všetkými tromi kruhmi. Ak niektorý minieš, vrátiš sa na poslednú bezpečnú plošinu."),
                               TEXT("Deliver the letter in 90 seconds. Fly through all three halos. Miss one and you return to your last safe landing.")),
                           x,y+248,575,24,Black,1.3);
            page.paragraph(say(TEXT("Plošiny sú rýchlejšie a hádanky sa zmenili. Každý ružový úlomok pridá 4 sekundy."),
                               TEXT("The ferries are faster and the puzzles have changed. Each rose shard adds 4 seconds.")),
                           x,y+389,577,23,Teal,1.33);
            if (ledger.best.night)
                page.print(FString(say(TEXT("Rekord"),TEXT("Best time")))+TEXT("    ·    ")+
                           dialTime(ledger.best.night),x,y+515,22,Sienna);
            else page.print(say(TEXT("Denná zásielka zostane uložená."),TEXT("Your daytime save stays intact.")),
                            x,y+515,22,Sienna);
            break;
        case Page::Expired:
            Menu::ornament(page,x,y+94,say(TEXT("NOČNÁ POŠTA"),TEXT("MOON POST")));
            page.print(say(TEXT("Je polnoc."),TEXT("Midnight.")),x,y+181,74,Marine,Font::Display);
            page.paragraph(say(TEXT("Čas vypršal. Pip si na ďalší pokus pribalí pár sekúnd navyše, ak cestou pozbiera ružové úlomky."),
                               TEXT("Time ran out. On your next attempt, gather rose shards to give Pip four extra seconds apiece.")),
                           x,y+292,562,26,Black,1.32);
            break;
        case Page::Letter:
            Menu::ornament(page,x,y+83,say(TEXT("LIST PRE PIPA"),TEXT("A LETTER FOR PIP")));
            page.print(say(TEXT("Dobré ráno, Pip."),TEXT("Morning, Pip.")),x,y+151,64,Marine,
                       Font::Display,Edge::Left,1,641);
            page.paragraph(say(TEXT("Slnko dnes nevyšlo. Do obálky som ukryl jeho posledný lúč. Zanes ho na Korunu slnka, nech sa dolu v údolí opäť rozvidnie."),
                               TEXT("The sun forgot to rise today. I tucked its last ray into this letter. Carry it to the Sun Crown so the valley can wake up.")),
                           x,y+256,575,26,Black,1.367);
            page.line(x,y+438,x+491,y+438,1,Sienna,.58);
            page.paragraph(say(TEXT("Začni pri majáku. Zlaté úlomky ti ukážu cestu."),
                               TEXT("Begin at the beacon. The golden shards will show you the way.")),
                           x,y+471,534,24,Sienna);
            break;
        case Page::Options:
            page.print(say(TEXT("Nastavenia"),TEXT("Options")),x,y+51,54,Marine,Font::Display);
            page.print(say(TEXT("Meníš šípkami alebo kliknutím."),TEXT("Use left and right or click to adjust.")),
                       x+2,y+112,19,Slate);
            if (buttons.IsValidIndex(selected))
            {
                const TCHAR* note=nullptr;
                switch (buttons[selected].command)
                {
                    case Task::Language:
                        note=say(TEXT("Kláves L prepne jazyk v ponuke aj v atlase."),
                                 TEXT("Press L to switch language in a menu or the atlas.")); break;
                    case Task::Score:
                        note=say(TEXT("Hudba sa dá stíšiť bez stíšenia zvoncov."),
                                 TEXT("Turn the music down and keep the chimes audible.")); break;
                    case Task::Effects:
                        note=say(TEXT("Hlasitosť zvoncov, krídel a volania veľryby."),
                                 TEXT("Adjust the chimes, wing beats and whale calls.")); break;
                    case Task::Sensitivity:
                        note=say(TEXT("Vyššie číslo znamená rýchlejšie otáčanie."),
                                 TEXT("Higher numbers turn the camera faster.")); break;
                    case Task::Vertical:
                        note=say(TEXT("Vymení pohľad nahor a nadol."),
                                 TEXT("Swap the up and down camera directions.")); break;
                    case Task::Motion:
                        note=say(TEXT("Pokojnejšia kamera a menej pohybu v atlase."),
                                 TEXT("Steadier camera and less movement in the atlas.")); break;
                    case Task::Hints:
                        note=say(TEXT("Rady ku skokom a výška nad cieľovou plošinou."),
                                 TEXT("Jump guidance and height above the landing.")); break;
                    case Task::Stopwatch:
                        note=say(TEXT("Čas uvidíš pri kompase aj počas denného letu."),
                                 TEXT("Keep a clock beside the compass even in daylight.")); break;
                    case Task::Assist:
                        note=say(TEXT("Viac času na skok a automatické zloženie krídel."),
                                 TEXT("Extra jump grace and automatic wing folding.")); break;
                    case Task::Large:
                        note=page.units<.77 && !sizeChosen?
                            say(TEXT("V malom okne sa písmo zväčší automaticky."),
                                TEXT("Small windows enlarge flight text automatically.")):
                            say(TEXT("Kláves T zmení a uloží veľkosť písma."),
                                TEXT("Press T to change and save the text size.")); break;
                    default: break;
                }
                if (note) page.print(note,x+4,y+630,21,Teal,Font::Book,Edge::Left,1,596);
            }
            break;
        case Page::Help: drawManual(); break;
        case Page::Journal:
            if (trip.training()) drawPostOffice(x,y);
            else drawJournal();
            break;
        default: break;
    }
}

void Voyage::drawManual()
{
    using namespace Scrip;
    const double x=Menu::margin(page),y=Menu::top(page);
    page.print(say(TEXT("Letová príručka"),TEXT("Flight manual")),x,y+53,52,Marine,Font::Display);
    struct Row { const TCHAR* kb; const TCHAR* pad; const TCHAR* a; const TCHAR* b; };
    const Row controls[] {
        {TEXT("W A S D"),TEXT("LS"),TEXT("Pohyb podľa smeru kamery"),TEXT("Move relative to the camera")},
        {TEXT("Myš"),TEXT("RS"),TEXT("Kamera, fungujú aj šípky"),TEXT("Look around or use arrow keys")},
        {TEXT("C"),TEXT("RB"),TEXT("Natočiť kameru v smere cesty"),TEXT("Face down the route")},
        {TEXT("Medzerník"),TEXT("A"),TEXT("Podrž počas skoku a plachti"),TEXT("Jump and hold to glide")},
        {TEXT("E"),TEXT("X"),TEXT("Maják, zvonce a prstence"),TEXT("Use beacons, notes and rings")},
        {TEXT("R"),TEXT("LB"),TEXT("Vrátiť sa na poslednú plošinu"),TEXT("Recall to the last landing")},
        {TEXT("Tab"),TEXT("View"),TEXT("Letový denník"),TEXT("Flight log")},
        {TEXT("P"),say(TEXT("D-pad hore"),TEXT("D-pad up")),TEXT("Fotorežim"),TEXT("Photo mode")},
        {TEXT("Esc"),TEXT("Menu"),TEXT("Pozastaviť hru"),TEXT("Pause the game")}
    };
    for (int i=0;i<9;++i)
    {
        const auto& row=controls[i];
        const double height=y+156+44*i;
        const TCHAR* key=controller?row.pad:row.kb;
        if (!controller && !sk() && i==1) key=TEXT("Mouse");
        if (!controller && !sk() && i==3) key=TEXT("Space");
        page.key(key,x+72,height,34,Sienna);
        page.print(say(row.a,row.b),x+163,height-11,23,Black,Font::Book,Edge::Left,1,454);
    }
    page.line(x,y+550,x+599,y+550,1,Slate,.38);
    page.paragraph(say(TEXT("Pri dlhom lete pusť tlačidlo skoku nad cieľom. Tyrkysová značka ukazuje, kam dopadneš."),
                       TEXT("Release jump above the far side. A turquoise mark shows the landing point below you.")),
                   x,y+575,588,21,Slate,1.31);
}

void Voyage::drawJournal()
{
    using namespace Scrip;
    const double x=Menu::margin(page),y=Menu::top(page);
    page.print(say(TEXT("Letový denník"),TEXT("Flight log")),x,y+57,54,Marine,Font::Display);
    page.print(dialTime(trip.save.ticks),x+604,y+78,26,Sienna,Font::Book,Edge::Right);
    for (int i=0;i<4;++i)
    {
        const bool here=trip.save.passage==i;
        const bool readyNow=trip.save.passage>=i;
        const double at=y+159+i*94;
        if (here) page.strike(x+10,at+70,582);
        else page.line(x+10,at+70,x+592,at+70,1.2,Rule,.66);
        if (here) page.plate(Plate::Letter,x+1,at+40,30,30,-5);
        page.print(FString::Printf(TEXT("0%d"),i+1),x+21,at+25,28,readyNow?Sienna:Slate,Font::Display);
        page.print(chapter(i),x+84,at+24,26,readyNow?Black:Slate,Font::Book,Edge::Left,1,219);
        int k=0;
        for (int j=0;j<ShardCount;++j)
        {
            const int pad=Shards[j].floor;
            if (Islands[pad].lock!=i) continue;
            const bool found=bool(trip.save.shards&(1u<<j));
            const bool side=pad>=21 || j==9 || j==14;
            const double mark=x+337+30*k++;
            page.lozenge(mark,at+39,10,side?0xac2547:Teal,found?1:.69);
            if (!found) page.lozenge(mark,at+39,7,Milk);
        }
        if (i)
        {
            const bool crossed=bool(trip.save.rings&(1u<<(i-1)));
            page.ring(x+564,at+39,14,3,Teal,crossed?1:.32);
            if (crossed) page.star(x+564,at+39,7,Teal);
        }
    }
    page.paragraph(say(TEXT("Ružové úlomky nájdeš mimo hlavnej cesty. Získaj všetkých 20 úlomkov a preleť 3 kruhmi počas jedného letu."),
                       TEXT("Rose shards lie off the main route. Gather all 20 shards and pass through 3 halos in a single flight.")),
                   x,y+546,597,22,Slate,1.28);
}

void Voyage::drawDelivery()
{
    using namespace Scrip;
    const double x=Menu::margin(page),y=Menu::top(page);
    const auto& p=trip.save;
    const bool full=count(p.shards)==ShardCount && count(p.rings)==GateCount;
    page.stationery(x+723,ledger.settings.steady?1:limit(entered*4.3));
    Menu::ornament(page,x,y+71,trip.night?say(TEXT("NOČNÁ POŠTA"),TEXT("MOON POST")):
                                   full?say(TEXT("VŠETKY SVETLÁ"),TEXT("ALL LIGHTS")):
                                        say(TEXT("ZÁSIELKA DORUČENÁ"),TEXT("LETTER DELIVERED")));
    page.print(trip.night?say(TEXT("Pred polnocou"),TEXT("Just in time")):
               full?say(TEXT("Strážca úsvitu"),TEXT("Keeper of dawn")):
                    say(TEXT("Slnko vyšlo."),TEXT("Daybreak.")),x-2,y+142,77,Marine,Font::Display,Edge::Left,1,614);
    page.paragraph(trip.night?
        say(TEXT("Všetky tri kruhy sa rozžiarili. Pip stihol poslednú zásielku skôr, než hodiny odbili polnoc."),
            TEXT("All three halos shone. Pip delivered the last letter before the midnight chimes.")):
        full?
        say(TEXT("Ani jediné svetlo nezostalo medzi oblakmi. Zajtra už sama obloha povedie Pipa domov."),
            TEXT("Not a single light was left behind. Tomorrow the sky itself will guide Pip home.")):
        say(TEXT("Pip rozlepil obálku. V údolí sa jedno po druhom otvorili všetky okná."),
            TEXT("Pip opened the letter. One by one, every window in the valley opened too.")),
        x,y+252,547,25,Black,1.329);
    page.line(x,y+369,x+513,y+369,1.1,Sienna,.58);
    page.star(x+16,y+411,15,Sienna);
    page.print(FString::Printf(TEXT("%d / %d"),count(p.shards),ShardCount),x+46,y+395,28,Black);
    page.ring(x+211,y+411,13,3.3,Teal);
    page.print(FString::Printf(TEXT("%d / %d"),count(p.rings),GateCount),x+242,y+395,28,Black);
    page.print(dialTime(p.ticks),x+359,y+395,28,Sienna);
    page.line(x,y+457,x+513,y+457,1.1,Sienna,.58);
    if (!full || trip.night)
        Menu::impression(page,Plate::Beacon,x+551,y+78,116,ledger.settings.steady?1:limit(entered*3.35));
    if (trip.night)
    {
        page.print(FString(say(TEXT("Nočný rekord"),TEXT("Moon Post best")))+
                   TEXT("    ·    ")+dialTime(ledger.best.night),x,y+499,22,Teal);
    }
    else if (full)
    {
        Menu::postmark(page,x+536,y+80,62,ledger.settings.steady?1:limit(entered*3.35));
        page.print(say(TEXT("Najlepší úplný let"),TEXT("Fastest complete flight"))+
                   FString(TEXT("    ·    "))+dialTime(ledger.best.allLights),x,y+499,22,Teal);
    }
    else page.print(say(TEXT("Pozbieraj aj skryté úlomky a odhaľ celý úsvit."),
                         TEXT("Find the hidden shards to light the whole sky.")),x,y+499,22,Teal,
                    Font::Book,Edge::Left,1,571);
}
}
