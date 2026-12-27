#include "Voyage.h"
#include "CopperMode.h"
#include "HAL/PlatformMisc.h"

namespace Wake
{
bool Voyage::pressed(FKey key) const { return player->WasInputKeyJustPressed(key); }
bool Voyage::down(FKey key) const { return player->IsInputKeyDown(key); }
double Voyage::axis(FKey key) const
{
    const double value=player->GetInputAnalogKeyState(key);
    const double amount=limit((std::abs(value)-.18)/.82);
    return value<0?-amount:amount;
}

void Voyage::change(Page next)
{
    sheet=next;
    queued=Controls{};
    selected=0;
    entered=0;
    layout();
    if (hidden) return;
    if ((sheet==Page::Play && !(trip.onTrail() && trip.arranging)) || sheet==Page::Photo)
    {
        player->bShowMouseCursor=false;
        FInputModeGameOnly mode;
        mode.SetConsumeCaptureMouseDown(true);
        player->SetInputMode(mode);
    }
    else
    {
        player->bShowMouseCursor=true;
        FInputModeGameAndUI mode;
        mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        mode.SetHideCursorDuringCapture(false);
        player->SetInputMode(mode);
    }
}

void Voyage::depart(Progress progress,bool night)
{
    trip.begin(progress,night);
    missed=false;
    if (inWorld) scene.resetCamera();
    session=true;
    flash=received=promptTime=remainder=0;
    trip.relaxed=ledger.settings.assist;
    change(Page::Play);
    remember();
}

void Voyage::startRun(int index,bool raceBest)
{
    if (!trip.beginRun(index)) return;
    currentTrace.begin(trip);
    race=raceBest && ledger.book.fastTrace[index].ready();
    difference=0;
    showBird=true;
    if (inWorld) scene.resetCamera();
    session=true;
    missed=false;
    flash=received=promptTime=remainder=0;
    trip.relaxed=ledger.settings.assist;
    navigator=Wayfinder{};
    runFrame=frame;
    change(Page::Play);
}

void Voyage::leave()
{
    if (session) remember();
    session=false;
    trip.begin(Progress{});
    if (inWorld) scene.resetCamera();
    change(Page::Cover);
}

void Voyage::execute(Task action,int sign)
{
    auto& prefs=ledger.settings;
    const auto adjust=[&](int& value,int low=0)
    {
        const int next=value+sign;
        value=next<low?10:next>10?low:next;
    };
    bool save=false;
    switch (action)
    {
        case Task::Large:
            large=!bigger();
            sizeChosen=true;
            prefs.flightText=large?1:0;
            save=true;
            break;
        case Task::OpenBook:
        {
            if (trip.onTrail()) bookFocus=trip.flight;
            if (session) leave();
            change(Page::RoutesBook);
            selected=bookFocus;
            break;
        }
        case Task::BeginFlight:
            if (ledger.book.atlas.open(selected)) startFlight(selected);
            else if (selected>=0 && selected<FlightCount)
                selected=selected==FlightCount-1?selected-1:selected%3?selected-selected%3:selected-2;
            break;
        case Task::ReplayFlight: startFlight(trip.flight,true); break;
        case Task::NextFlight: startFlight(ledger.book.atlas.next(trip.flight)); break;
        case Task::Routes:
        {
            const int focus=trip.course;
            if (session) leave();
            change(Page::PostOffice);
            if (focus>=0) selected=focus;
            break;
        }
        case Task::FirstRun:  startRun(0); break;
        case Task::SecondRun: startRun(1); break;
        case Task::ThirdRun:  startRun(2); break;
        case Task::FourthRun: startRun(3); break;
        case Task::NextRun: startRun((trip.course+1)%RunCount); break;
        case Task::Race: startRun(trip.course,true); break;
        case Task::RetryRun: startRun(trip.course,race && sheet==Page::Pause); break;
        case Task::Language: prefs.slovak=!prefs.slovak; save=true; break;
        case Task::Score: adjust(prefs.score); save=true; break;
        case Task::Effects: adjust(prefs.effects); save=true; break;
        case Task::Sensitivity: adjust(prefs.sensitivity,1); save=true; break;
        case Task::Vertical: prefs.invert=!prefs.invert; save=true; break;
        case Task::Motion: prefs.steady=!prefs.steady; save=true; break;
        case Task::Hints: prefs.tips=!prefs.tips; save=true; break;
        case Task::Stopwatch: prefs.timer=!prefs.timer; save=true; break;
        case Task::Assist: prefs.assist=!prefs.assist; save=true; break;
        case Task::Depart: change(Page::Letter); break;
        case Task::Night:
            if (ledger.best.fastest) { previous=sheet; change(Page::Night); }
            break;
        case Task::LaunchNight: depart(Progress{},true); break;
        case Task::Resume: depart(ledger.last); break;
        case Task::Fresh: previous=sheet; quitPrompt=false; change(Page::Confirm); break;
        case Task::Restore: depart(Progress{}); break;
        case Task::Help: previous=sheet; change(Page::Help); break;
        case Task::Journal: previous=sheet; change(Page::Journal); break;
        case Task::Options: previous=sheet; change(Page::Options); break;
        case Task::Pause: remember(); change(Page::Pause); break;
        case Task::Recall:
            change(Page::Play);
            queued.recall=true;
            break;
        case Task::Exit: previous=sheet; quitPrompt=true; change(Page::Confirm); break;
        case Task::Leave:
            if (session) remember();
            FPlatformMisc::RequestExit(false);
            break;
        case Task::Back:
            if (sheet==Page::Letter || sheet==Page::PostOffice || sheet==Page::RoutesBook) change(Page::Cover);
            else if (sheet==Page::WhaleResult) execute(Task::OpenBook);
            else if (sheet==Page::Receipt) execute(Task::Routes);
            else if (sheet==Page::Pause) change(Page::Play);
            else change(previous);
            break;
        case Task::Home: leave(); break;
        case Task::Retry: depart(Progress{},trip.night); break;
        case Task::Confirm:
            if (quitPrompt) execute(Task::Leave);
            else change(Page::Letter);
            break;
    }
    if (save)
    {
        ledger.write();
        layout();
    }
}

void Voyage::menuInput()
{
    if (buttons.IsEmpty()) layout();
    if (pressed(EKeys::L))
    {
        execute(Task::Language);
        sound.click(false);
        return;
    }
    if (pressed(EKeys::Escape) || pressed(EKeys::Gamepad_FaceButton_Right) ||
        (sheet==Page::Pause && pressed(EKeys::Gamepad_Special_Right)) ||
        (sheet==Page::Journal && (pressed(EKeys::Tab)||pressed(EKeys::Gamepad_Special_Left))))
    {
        sound.click(false);
        if (sheet==Page::Cover) execute(Task::Exit);
        else if (sheet==Page::Delivered || sheet==Page::Expired) execute(Task::Home);
        else execute(Task::Back);
        return;
    }
    if (sheet==Page::PostOffice && selected>=0 && selected<RunCount &&
        ledger.book.fastTrace[selected].ready() &&
        (pressed(EKeys::G) || pressed(EKeys::Gamepad_FaceButton_Top)))
    {
        sound.click(true);
        startRun(selected,true);
        return;
    }
    const bool advance=pressed(EKeys::Down)||pressed(EKeys::S)||pressed(EKeys::Gamepad_DPad_Down);
    const bool retreat=pressed(EKeys::Up)||pressed(EKeys::W)||pressed(EKeys::Gamepad_DPad_Up);
    const bool less=pressed(EKeys::Left)||pressed(EKeys::A)||pressed(EKeys::Gamepad_DPad_Left)||
                    (sheet==Page::RoutesBook && pressed(EKeys::Gamepad_LeftShoulder));
    const bool more=pressed(EKeys::Right)||pressed(EKeys::D)||pressed(EKeys::Gamepad_DPad_Right)||
                    (sheet==Page::RoutesBook && pressed(EKeys::Gamepad_RightShoulder));
    const bool accept=pressed(EKeys::Enter)||pressed(EKeys::SpaceBar)||pressed(EKeys::Gamepad_FaceButton_Bottom);
    if (sheet==Page::RoutesBook && (less || more))
    {
        const int focus=selected<FlightCount?selected:0;
        selected=(focus+FlightCount+(more?3:-3))%FlightCount;
        sound.click(false);
    }
    else if (advance || retreat)
    {
        const int n=buttons.Num();
        if (n>0) selected=(selected+(advance?1:n-1))%n;
        sound.click(false);
    }

    bool clicked=false;
    int sign=1;
    double mx=-1,my=-1;
    if (!hidden && player->GetMousePosition(mx,my))
    {
        mx/=page.units;
        my/=page.units;
        const bool click=pressed(EKeys::LeftMouseButton);
        const bool moved=mouseX>=0 && std::abs(mx-mouseX)+std::abs(my-mouseY)>1.1;
        mouseX=mx;
        mouseY=my;
        if (click && mx>page.w-184 && mx<page.w-28 && my>24 && my<87)
        {
            const double local=mx-(page.w-172);
            if (local<42 || ((local<78)!=sk()))
            {
                sound.click(false);
                execute(Task::Language);
            }
            return;
        }
        if (click || moved)
        {
            for (int i=0;i<buttons.Num();++i)
            {
                const auto& item=buttons[i];
                if (!item.contains(mx,my)) continue;
                if (selected!=i) sound.click(false);
                selected=i;
                clicked=click;
                if (sheet==Page::Options && mx>item.x+item.w-217 && mx<item.x+item.w-102) sign=-1;
                break;
            }
        }
    }
    if (!buttons.IsValidIndex(selected)) return;
    const Task chosen=buttons[selected].command;
    if (accept || clicked)
    {
        sound.click(true);
        execute(chosen,sign);
    }
    else if (sheet==Page::Options && (less||more) && chosen!=Task::Back)
    {
        execute(chosen,less?-1:1);
        sound.click(false);
    }
}

void Voyage::birdInput()
{
    if (!trip.training() || !race) return;
    if (pressed(EKeys::G) || pressed(EKeys::Gamepad_FaceButton_Top))
    {
        showBird=!showBird;
        controller=pressed(EKeys::Gamepad_FaceButton_Top);
    }
}

void Voyage::liveInput(double dt)
{
    if (trip.completed()) return;
    const bool back=pressed(EKeys::Escape)||pressed(EKeys::Gamepad_FaceButton_Right);
    if (pressed(EKeys::Gamepad_Special_Right) || (back && !trip.arranging))
    {
        sound.click(true);
        execute(Task::Pause);
        return;
    }
    if (!trip.arranging && (pressed(EKeys::P)||pressed(EKeys::Gamepad_DPad_Up)))
    {
        startPhoto();
        return;
    }
    if (!trip.arranging && (pressed(EKeys::Tab)||pressed(EKeys::Gamepad_Special_Left)))
    {
        remember();
        previous=Page::Play;
        change(Page::Journal);
        return;
    }
    birdInput();
    const bool jump=pressed(EKeys::SpaceBar)||pressed(EKeys::Gamepad_FaceButton_Bottom);
    const bool glide=down(EKeys::SpaceBar)||down(EKeys::Gamepad_FaceButton_Bottom);
    const bool use=pressed(EKeys::E)||pressed(EKeys::Enter)||pressed(EKeys::Gamepad_FaceButton_Left);
    const bool recall=pressed(EKeys::R)||pressed(EKeys::Gamepad_LeftShoulder);
    const bool left=pressed(EKeys::A)||pressed(EKeys::Left)||pressed(EKeys::Up)||
                    pressed(EKeys::Gamepad_DPad_Left)||pressed(EKeys::Gamepad_DPad_Up);
    const bool right=pressed(EKeys::D)||pressed(EKeys::Right)||pressed(EKeys::Down)||
                     pressed(EKeys::Gamepad_DPad_Right)||pressed(EKeys::Gamepad_DPad_Down);
    queued.use|=use;
    queued.press|=jump;
    queued.hold=glide;
    const double x=axis(EKeys::Gamepad_LeftY);
    const double y=axis(EKeys::Gamepad_LeftX);
    if (std::abs(x)+std::abs(y)>.05 || down(EKeys::Gamepad_FaceButton_Bottom) ||
        pressed(EKeys::Gamepad_FaceButton_Left)) controller=true;
    if (down(EKeys::W)||down(EKeys::A)||down(EKeys::S)||down(EKeys::D)||
        down(EKeys::SpaceBar)||down(EKeys::E)) controller=false;
    if (trip.arranging)
    {
        if (left||right) queued.select=right?1:-1;
        queued.leave|=back;
        if (trip.onTrail())
        {
            queued.recall|=recall;
            queued.reset|=pressed(EKeys::G)||pressed(EKeys::Gamepad_RightShoulder);
            chartMouse();
        }
        else queued.reset|=recall;
        queued.clue|=pressed(EKeys::H)||pressed(EKeys::Gamepad_FaceButton_Top);
        queued.movement={};
        return;
    }
    const double forward=x+int(down(EKeys::W))-int(down(EKeys::S));
    const double side=y+int(down(EKeys::D))-int(down(EKeys::A));
    const auto yaw=scene.yaw;
    queued.movement={forward*std::cos(yaw)-side*std::sin(yaw),
                     side*std::cos(yaw)+forward*std::sin(yaw),0};
    queued.recall|=recall;
    double dx=0,dy=0;
    if (!hidden) player->GetInputMouseDelta(dx,dy);
    const auto& prefs=ledger.settings;
    const double k=.47+.106*prefs.sensitivity;
    const double pan=axis(EKeys::Gamepad_RightX)+int(down(EKeys::Right))-int(down(EKeys::Left));
    const double rise=axis(EKeys::Gamepad_RightY)+int(down(EKeys::Up))-int(down(EKeys::Down));
    turnBy=(dx*.00291+pan*dt*2.381)*k;
    tiltBy=(dy*.164+rise*dt*89.2)*k*(prefs.invert?-1:1);
    showTurn=pressed(EKeys::C)||pressed(EKeys::Gamepad_RightShoulder);
}
}
