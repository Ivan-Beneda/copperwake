#include "Voyage.h"

namespace Wake
{
namespace Menu
{
double margin(const Folio& f) { return limit(f.w*.061,68,124); }
double top(const Folio& f) { return (f.h-810)*.5; }

void backdrop(Folio& f,double width,double strength=1.)
{
    f.rectangle(0,0,f.w,f.h,Paper::Night,.086*strength);
    f.shade(0,0,width,f.h,Paper::Shade,1.);
    f.shade(0,0,width*.876,f.h,Paper::Night,.947*strength);
    f.shade(0,0,width*.675,f.h,Paper::Shade,.412*strength);
}

void ornament(Folio& f,double x,double y,const FString& caption)
{
    using namespace Paper;
    f.sunrise(x+21,y+15,23,Gold);
    f.line(x+64,y+15,x+99,y+15,1.3,Gold,.684);
    f.print(caption,x+116,y+5,19,Gold,Font::Caps);
}

void arrow(Folio& f,double x,double y,uint32 tint,int direction=1)
{
    f.line(x-4*direction,y-6,x+2*direction,y,2.4,tint);
    f.line(x+2*direction,y,x-4*direction,y+6,2.4,tint);
}

void crest(Folio& f,double x,double y,double r)
{
    using namespace Paper;
    f.ring(x,y,r,1.1,Gold,.48);
    f.ring(x,y,r*.92,1.1,Gold,.27);
    for (int i=0;i<32;++i)
    {
        const double a=i*Circle/32;
        const double u=r*std::cos(a),v=r*std::sin(a);
        const double d=i%4==0?.843:.893;
        f.line(x+u*d,y+v*d,x+u*.958,y+v*.958,i%4==0?1.9:1.,Gold,.586);
    }
    f.sunrise(x,y,r*.563,Gold);
    f.lozenge(x+r,y,5.66,Gold);
    f.lozenge(x-r,y,5.66,Gold);
    f.lozenge(x,y+r,5.66,Gold);
    f.lozenge(x,y-r,5.66,Gold);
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
    const double x=Menu::margin(page), y=Menu::top(page);
    double at=0,width=384,height=59;
    auto item=[&](Task action,const TCHAR* a,const TCHAR* b,FString value=FString{})
    {
        buttons.Add({action,say(a,b),value,x,y+at,width,height-6});
        at+=height;
    };
    switch (sheet)
    {
        case Page::Cover:
            at=ledger.resume() || ledger.best.fastest?337:359;
            if (ledger.resume() && ledger.best.fastest) height=47;
            else if (ledger.resume() || ledger.best.fastest) height=51;
            if (ledger.resume())
            {
                item(Task::Resume,TEXT("Pokračovať"),TEXT("Continue"));
                item(Task::Fresh,TEXT("Nová cesta"),TEXT("New journey"));
            }
            else item(Task::Depart,ledger.best.fastest?TEXT("Ďalší let"):TEXT("Vydať sa na cestu"),
                     ledger.best.fastest?TEXT("Fly again"):TEXT("Begin journey"));
            if (ledger.best.fastest) item(Task::Night,TEXT("Nočná pošta"),TEXT("Moon Post"));
            item(Task::Help,TEXT("Letová príručka"),TEXT("Flight manual"));
            item(Task::Options,TEXT("Nastavenia"),TEXT("Options"));
            item(Task::Routes,TEXT("Poštové trate"),TEXT("Stamp runs"));
            item(Task::Exit,TEXT("Ukončiť hru"),TEXT("Quit game"));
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
                item(launches[i],*name,*name,bestRun[i]?dialTime(bestRun[i]):TEXT(""));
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
            if (fastTrace[trip.course].ready())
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
    using namespace Paper;
    const bool options=sheet==Page::Options;
    for (int i=0;i<buttons.Num();++i)
    {
        const auto& item=buttons[i];
        const bool current=i==selected;
        const double x=item.x,y=item.y,w=item.w,h=item.h;
        const double middle=y+h*.5;
        const uint32 tint=current?Paper::Ink:Ivory;
        if (current)
        {
            page.panel(x,y+3.1,w,h,7,Shade,.672);
            page.panel(x,y,w,h,7,Gold);
            page.line(x+8,y+2.7,x+w-8,y+2.7,1.34,Ivory,.697);
            page.star(x+22,middle,7.44,Paper::Ink);
        }
        else if (options && !item.value.IsEmpty())
        {
            page.panel(x,y,w,h,6,Deep,.71);
        }
        const double px=x+(current?42:options?20:19);
        const bool roster=sheet==Page::PostOffice && i<RunCount;
        const double size=options?(bigger()?23:21):(bigger()?26:24);
        if (!current && !options)
            page.lozenge(x+4,middle,3.8,Gold,.849);
        page.print(item.label,px,middle-size*.48,size,tint,Font::Book,Edge::Left,1,w-(options?252:roster?217:88));
        if (roster)
        {
            if (bestGrade[i]) drawSeal(x+w-180,middle,16,bestGrade[i]);
            const FString marks=FString::FromInt(Runs[i].length)+say(i==0?TEXT(" úseky"):TEXT(" úsekov"),TEXT(" stops"));
            page.print(item.value.IsEmpty()?marks:item.value,x+w-53,middle-10,21,current?Paper::Ink:Gold,
                       Font::Book,Edge::Right,1,112);
            if (current) Menu::arrow(page,x+w-26,middle,tint);
        }
        else if (!item.value.IsEmpty())
        {
            page.print(item.value,x+w-111,middle-size*.48,size,current?Paper::Ink:Gold,
                       Font::Book,Edge::Middle,1,122);
            Menu::arrow(page,x+w-195,middle,tint,-1);
            Menu::arrow(page,x+w-27,middle,tint);
        }
        else if (current) Menu::arrow(page,x+w-26,middle,tint);
        if (item.command==Task::Routes && sheet==Page::Cover)
        {
            page.rectangle(x+w-72,middle-9,28,18,current?Paper::Ink:Gold);
            for (int side : {-1,1})
                page.line(x+w-58+side*14,middle-9,x+w-58,middle+2,2,current?Gold:Night);
            page.disc(x+w-58,middle+2,3.8,Coral);
        }
        if (item.command==Task::Night)
        {
            page.disc(x+w-56,middle,12,current?Paper::Ink:Mint);
            page.disc(x+w-52,middle-3.5,9.78,current?Gold:Night);
        }
    }
    const double ax=page.w-172;
    page.panel(ax,35,135,43,21,Night,.914);
    page.key(TEXT("L"),ax+23,56.5,26,Gold);
    page.print(TEXT("SK"),ax+45,47,19,sk()?Gold:Quiet);
    page.line(ax+78,47,ax+78,66,1.1,Quiet,.47);
    page.print(TEXT("EN"),ax+88,47,19,sk()?Quiet:Gold);
    const double x=Menu::margin(page);
    const double y=page.h-44;
    page.key(controller?TEXT("A"):TEXT("Enter"),x+29,y,26,Quiet);
    page.print(say(TEXT("Vybrať"),TEXT("Select")),x+69,y-10,19,Quiet);
    page.key(controller?TEXT("B"):TEXT("Esc"),x+191,y,26,Quiet);
    page.print(say(TEXT("Späť"),TEXT("Back")),x+225,y-10,19,Quiet);
    if (!controller)
    {
        page.key(TEXT("W S"),x+345,y,26,Quiet);
        page.print(say(TEXT("Prechádzať"),TEXT("Navigate")),x+381,y-10,19,Quiet);
    }
}

void Voyage::drawCover()
{
    using namespace Paper;
    const double x=Menu::margin(page),y=Menu::top(page);
    const double width=limit(page.w*.838,980,1511);
    Menu::backdrop(page,width);
    Menu::ornament(page,x,y+87,say(TEXT("NEBESKÁ POŠTA"),TEXT("THE SKY POST")));
    page.print(TEXT("Copperwake"),x-5,y+151,112,Ivory,Font::Display,Edge::Left,1,
               FMath::Min(697.,page.w*.523));
    page.print(say(TEXT("Doruč posledný lúč rána."),TEXT("Deliver the last ray of dawn.")),
               x+3,y+282,29,White,Font::Book,Edge::Left,1,525);
    if (ledger.resume())
    {
        const auto& last=ledger.last;
        page.print(chapter(last.passage)+TEXT("    ·    ")+dialTime(last.ticks,false),
                   x+18,y+684,21,Gold,Font::Book,Edge::Left,1,531);
    }
    else if (ledger.best.fastest)
    {
        const bool perfect=ledger.best.allLights>0;
        const FString record=perfect?say(TEXT("Všetky svetlá"),TEXT("All lights")):
                                     say(TEXT("Najlepší čas"),TEXT("Best time"));
        page.star(x+14,y+664,14,Gold);
        page.print(record+TEXT("    ·    ")+dialTime(perfect?ledger.best.allLights:ledger.best.fastest),
                   x+46,y+654,21,Gold);
    }
}

void Voyage::drawMenu()
{
    using namespace Paper;
    const double x=Menu::margin(page),y=Menu::top(page);
    const bool dense=sheet==Page::Options || sheet==Page::Help || sheet==Page::Journal ||
                     sheet==Page::PostOffice || sheet==Page::Receipt;
    if (session) page.rectangle(0,0,page.w,page.h,Shade,.391);
    if (dense)
    {
        page.rectangle(0,0,x+685,page.h,Night,.956);
        page.shade(x+685,0,124,page.h,Shade,.424);
        page.line(x+683,0,x+683,page.h,1.7,Gold,.652);
        page.star(x+683,page.h*.5,12,Gold);
    }
    else Menu::backdrop(page,limit(page.w*.899,1158,1492));
    switch (sheet)
    {
        case Page::PostOffice:
        case Page::Receipt:
            drawPostOffice(x,y);
            break;
        case Page::Pause:
            Menu::ornament(page,x,y+66,say(TEXT("LET POZASTAVENÝ"),TEXT("FLIGHT PAUSED")));
            page.print(trip.training()?runTitle(trip.course):chapter(trip.save.passage),x,y+132,62,Ivory,Font::Display,Edge::Left,1,582);
            page.print((trip.training()?FString(say(TEXT("Pečiatky"),TEXT("Stamps")))+
                       FString::Printf(TEXT("  %d / %d"),trip.stamped,Runs[trip.course].length):job(trip.save.passage))+TEXT("    ·    ")+dialTime(trip.save.ticks),
                       x,y+222,24,Gold,Font::Book,Edge::Left,1,551);
            break;
        case Page::Confirm:
        {
            Menu::ornament(page,x,y+135,say(TEXT("NEBESKÁ POŠTA"),TEXT("THE SKY POST")));
            const auto title=quitPrompt?say(TEXT("Ukončiť hru?"),TEXT("Quit the game?")):
                                          say(TEXT("Nová cesta?"),TEXT("New journey?"));
            page.print(title,x,y+212,63,Ivory,Font::Display,Edge::Left,1,631);
            const auto note=quitPrompt?
                say(TEXT("K uloženej zásielke sa môžeš vrátiť cez hlavné menu."),
                    TEXT("You can return to a saved delivery from the title screen.")):
                say(TEXT("Keď vezmeš novú zásielku, nahradí uloženú cestu. Osobné rekordy ti zostanú."),
                    TEXT("Taking a new letter will replace your saved journey. Your personal records will stay."));
            page.paragraph(note,x,y+313,569,24,White);
            break;
        }
        case Page::Night:
            Menu::ornament(page,x,y+76,say(TEXT("VÝZVA NA ČAS"),TEXT("TIMED CHALLENGE")));
            page.print(say(TEXT("Nočná pošta"),TEXT("Moon Post")),x,y+141,67,Ivory,Font::Display);
            page.paragraph(say(TEXT("Na doručenie máš 90 sekúnd. Preleť všetkými tromi kruhmi. Ak niektorý minieš, vrátiš sa na poslednú bezpečnú plošinu."),
                               TEXT("Deliver the letter in 90 seconds. Fly through all three halos. Miss one and you return to your last safe landing.")),
                           x,y+248,575,24,White,1.3);
            page.paragraph(say(TEXT("Plošiny sú rýchlejšie a hádanky sa zmenili. Každý ružový úlomok pridá 4 sekundy."),
                               TEXT("The ferries are faster and the puzzles have changed. Each rose shard adds 4 seconds.")),
                           x,y+389,577,23,Mint,1.33);
            if (ledger.best.night)
                page.print(FString(say(TEXT("Rekord"),TEXT("Best time")))+TEXT("    ·    ")+
                           dialTime(ledger.best.night),x,y+515,22,Gold);
            else page.print(say(TEXT("Denná zásielka zostane uložená."),TEXT("Your daytime save stays intact.")),
                            x,y+515,22,Gold);
            break;
        case Page::Expired:
            Menu::ornament(page,x,y+94,say(TEXT("NOČNÁ POŠTA"),TEXT("MOON POST")));
            page.print(say(TEXT("Je polnoc."),TEXT("Midnight.")),x,y+181,74,Ivory,Font::Display);
            page.paragraph(say(TEXT("Čas vypršal. Pip si na ďalší pokus pribalí pár sekúnd navyše, ak cestou pozbiera ružové úlomky."),
                               TEXT("Time ran out. On your next attempt, gather rose shards to give Pip four extra seconds apiece.")),
                           x,y+292,562,26,White,1.32);
            break;
        case Page::Letter:
            Menu::ornament(page,x,y+83,say(TEXT("LIST PRE PIPA"),TEXT("A LETTER FOR PIP")));
            page.print(say(TEXT("Dobré ráno, Pip."),TEXT("Morning, Pip.")),x,y+151,64,Ivory,
                       Font::Display,Edge::Left,1,641);
            page.paragraph(say(TEXT("Slnko dnes nevyšlo. Do obálky som ukryl jeho posledný lúč. Zanes ho na Korunu slnka, nech sa dolu v údolí opäť rozvidnie."),
                               TEXT("The sun forgot to rise today. I tucked its last ray into this letter. Carry it to the Sun Crown so the valley can wake up.")),
                           x,y+256,575,26,White,1.367);
            page.line(x,y+438,x+491,y+438,1,Gold,.58);
            page.paragraph(say(TEXT("Začni pri majáku. Zlaté úlomky ti ukážu cestu."),
                               TEXT("Begin at the beacon. The golden shards will show you the way.")),
                           x,y+471,534,24,Gold);
            break;
        case Page::Options:
            page.print(say(TEXT("Nastavenia"),TEXT("Options")),x,y+51,54,Ivory,Font::Display);
            page.print(say(TEXT("Meníš šípkami alebo kliknutím."),TEXT("Use left and right or click to adjust.")),
                       x+2,y+112,19,Quiet);
            if (buttons.IsValidIndex(selected) && buttons[selected].command==Task::Assist)
                page.print(say(TEXT("Viac času na skok a automatické zloženie krídel."),
                               TEXT("Extra jump grace and automatic wing folding.")),
                           x+4,y+630,20,Mint,Font::Book,Edge::Left,1,596);
            if (buttons.IsValidIndex(selected) && buttons[selected].command==Task::Large)
                page.print(page.units<.77 && !sizeChosen?say(TEXT("V malom okne sa písmo zväčší automaticky."),
                                                TEXT("Small windows enlarge flight text automatically.")):
                           say(TEXT("T prepne veľkosť písma do vypnutia hry."),
                               TEXT("T changes the flight text size for this session.")),
                           x+4,y+630,20,Mint,Font::Book,Edge::Left,1,596);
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
    using namespace Paper;
    const double x=Menu::margin(page),y=Menu::top(page);
    page.print(say(TEXT("Letová príručka"),TEXT("Flight manual")),x,y+53,52,Ivory,Font::Display);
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
        page.key(key,x+72,height,34,Gold);
        page.print(say(row.a,row.b),x+163,height-11,23,White,Font::Book,Edge::Left,1,454);
    }
    page.line(x,y+550,x+599,y+550,1,Quiet,.38);
    page.paragraph(say(TEXT("Pri dlhom lete pusť tlačidlo skoku nad cieľom. Tyrkysová značka ukazuje, kam dopadneš."),
                       TEXT("Release jump above the far side. A turquoise mark shows the landing point below you.")),
                   x,y+575,588,21,Quiet,1.31);
}

void Voyage::drawJournal()
{
    using namespace Paper;
    const double x=Menu::margin(page),y=Menu::top(page);
    page.print(say(TEXT("Letový denník"),TEXT("Flight log")),x,y+57,54,Ivory,Font::Display);
    page.print(dialTime(trip.save.ticks),x+604,y+78,26,Gold,Font::Book,Edge::Right);
    for (int i=0;i<4;++i)
    {
        const bool here=trip.save.passage==i;
        const bool readyNow=trip.save.passage>=i;
        const double at=y+159+i*94;
        page.panel(x,at,604,79,9,here?0x2d4863:Deep);
        if (here) page.rectangle(x,at+9,4,61,Gold);
        page.print(FString::Printf(TEXT("0%d"),i+1),x+21,at+25,28,readyNow?Gold:Quiet,Font::Display);
        page.print(chapter(i),x+84,at+24,26,readyNow?White:Quiet,Font::Book,Edge::Left,1,219);
        int k=0;
        for (int j=0;j<ShardCount;++j)
        {
            const int pad=Shards[j].floor;
            if (Islands[pad].lock!=i) continue;
            const bool found=bool(trip.save.shards&(1u<<j));
            const bool side=pad>=21 || j==9 || j==14;
            const double mark=x+337+30*k++;
            page.lozenge(mark,at+39,10,side?0xffa4ac:Gold,found?1:.443);
            if (!found) page.lozenge(mark,at+39,7,Deep);
        }
        if (i)
        {
            const bool crossed=bool(trip.save.rings&(1u<<(i-1)));
            page.ring(x+564,at+39,14,3,Mint,crossed?1:.32);
            if (crossed) page.star(x+564,at+39,7,Mint);
        }
    }
    page.paragraph(say(TEXT("Ružové úlomky nájdeš mimo hlavnej cesty. Získaj všetkých 20 úlomkov a preleť 3 kruhmi počas jedného letu."),
                       TEXT("Rose shards lie off the main route. Gather all 20 shards and pass through 3 halos in a single flight.")),
                   x,y+546,597,22,Quiet,1.28);
}

void Voyage::drawDelivery()
{
    using namespace Paper;
    const double x=Menu::margin(page),y=Menu::top(page);
    const auto& p=trip.save;
    const bool full=count(p.shards)==ShardCount && count(p.rings)==GateCount;
    Menu::backdrop(page,limit(page.w*.849,1091,1421));
    Menu::ornament(page,x,y+71,trip.night?say(TEXT("NOČNÁ POŠTA"),TEXT("MOON POST")):
                                   full?say(TEXT("VŠETKY SVETLÁ"),TEXT("ALL LIGHTS")):
                                        say(TEXT("ZÁSIELKA DORUČENÁ"),TEXT("LETTER DELIVERED")));
    page.print(trip.night?say(TEXT("Pred polnocou"),TEXT("Just in time")):
               full?say(TEXT("Strážca úsvitu"),TEXT("Keeper of dawn")):
                    say(TEXT("Slnko vyšlo."),TEXT("Daybreak.")),x-2,y+142,77,Ivory,Font::Display,Edge::Left,1,614);
    page.paragraph(trip.night?
        say(TEXT("Všetky tri kruhy sa rozžiarili. Pip stihol poslednú zásielku skôr, než hodiny odbili polnoc."),
            TEXT("All three halos shone. Pip delivered the last letter before the midnight chimes.")):
        full?
        say(TEXT("Ani jediné svetlo nezostalo medzi oblakmi. Zajtra už sama obloha povedie Pipa domov."),
            TEXT("Not a single light was left behind. Tomorrow the sky itself will guide Pip home.")):
        say(TEXT("Pip rozlepil obálku. V údolí sa jedno po druhom otvorili všetky okná."),
            TEXT("Pip opened the letter. One by one, every window in the valley opened too.")),
        x,y+252,547,25,White,1.329);
    page.line(x,y+369,x+513,y+369,1.1,Gold,.58);
    page.star(x+16,y+411,15,Gold);
    page.print(FString::Printf(TEXT("%d / %d"),count(p.shards),ShardCount),x+46,y+395,28,White);
    page.ring(x+211,y+411,13,3.3,Mint);
    page.print(FString::Printf(TEXT("%d / %d"),count(p.rings),GateCount),x+242,y+395,28,White);
    page.print(dialTime(p.ticks),x+359,y+395,28,Gold);
    page.line(x,y+457,x+513,y+457,1.1,Gold,.58);
    if (trip.night)
    {
        page.print(FString(say(TEXT("Nočný rekord"),TEXT("Moon Post best")))+
                   TEXT("    ·    ")+dialTime(ledger.best.night),x,y+499,22,Mint);
    }
    else if (full)
    {
        Menu::crest(page,x+514,y+83,42);
        page.print(say(TEXT("Najlepší úplný let"),TEXT("Fastest complete flight"))+
                   FString(TEXT("    ·    "))+dialTime(ledger.best.allLights),x,y+499,22,Mint);
    }
    else page.print(say(TEXT("Pozbieraj aj skryté úlomky a odhaľ celý úsvit."),
                         TEXT("Find the hidden shards to light the whole sky.")),x,y+499,22,Mint,
                    Font::Book,Edge::Left,1,571);
}
}
