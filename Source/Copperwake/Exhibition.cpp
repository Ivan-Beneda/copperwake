#include "Voyage.h"
#include "CopperMode.h"
#include "HAL/PlatformMisc.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

namespace Wake
{
FString Voyage::captureId() const
{
    if (whaleTest) return FString::Printf(TEXT("CW%dWhale%02d"),take,trialFlight+1);
    return FString::Printf(TEXT("CW%d%s%s"),take,trial?TEXT("Moon"):TEXT(""),sideTrips?TEXT("Aster"):TEXT("Copper"));
}

// The rematch waits one ferry period before setting off. Each moving pad
// should then be in exactly the same place as on the recorded flight.
constexpr int RaceDelay[RunCount] {30,159,171,147};

void Voyage::guide()
{
    if (frame<0) return;
    if (whaleTest)
    {
        if (!frame) execute(Task::BeginFlight);
        if (finishFrame && frame-finishFrame>128 && trialFlight<0 && trip.flight+1<FlightCount)
        {
            finishFrame=0;
            execute(Task::NextFlight);
        }
        if (sheet!=Page::Play) return;
        const int to=navigator.target()>=0?navigator.target():trip.nextIsle();
        if (to>=0 && !trip.arranging && !trip.completed() && !ledger.settings.steady)
        {
            const Point aim=trip.platform(to)-trip.feet;
            if (aim.along()>1.63) turnBy=limit(angleDelta(scene.yaw,std::atan2(aim.y,aim.x))*.081,-.052,.052);
        }
    }
    else if (courseTest)
    {
        if (!frame) startRun(0);
        if (finishFrame && frame-finishFrame>39 && (!race || trip.course+1<RunCount))
        {
            finishFrame=0;
            execute(race?Task::NextRun:Task::Race);
        }
        if (sheet!=Page::Play) return;
        birdInput();
        // The exhibition presses the same centre-camera action on each turn.
        showTurn=frame==runFrame || (trip.pad>=0 && trip.pad==trip.checkpoint() &&
                     trip.stamped>0 && trip.pad!=trip.nextPost() && trip.motion<.57);
    }
    else if (!frame) depart(Progress{},trial);
    for (int i=0;i<4;++i)
    {
        const bool wait=courseTest && race && frame-runFrame<RaceDelay[trip.course];
        trip.tick(wait?Controls{}:navigator.drive(trip));
        if (courseTest) currentTrace.push(trip);
        events|=trip.events;
    }
}

void Voyage::checkRuns()
{
    const auto shot=[&](const FString& label)
    {
        if (stills && inWorld)
            FScreenshotRequest::RequestScreenshot(
                FString::Printf(TEXT("CW%dRun%d%s.png"),take,trip.course+1,*label),false,false);
    };
    if (frame<0)
    {
        if (frame==-12) shot(TEXT("Office"));
        return;
    }
    const int index=trip.course;
    if (index<0 || frame-runFrame>1300 || ledger.available || ledger.best.fastest || ledger.best.night)
    {
        FPlatformMisc::RequestExitWithStatus(false,31);
        return;
    }
    const int since=frame-runFrame;
    if (race)
    {
        if ((since==12 && (showBird || !controller)) || (since==18 && (!showBird || controller)))
        {
            FPlatformMisc::RequestExitWithStatus(false,33);
            return;
        }
        if (since==33) shot(TEXT("Race"));
        if ((events&Stamp) && trip.stamped==1) shot(TEXT("Split"));
    }
    else
    {
        if (since==14) shot(TEXT("Start"));
        if ((events&Stamp) && !trip.posted()) shot(FString::Printf(TEXT("Stop%02d"),trip.stamped));
        if (events&Ring) shot(TEXT("Halo"));
    }
    if (!trip.posted()) return;
    if (!finishFrame)
    {
        const auto& p=trip.save;
        const int offset=race?RaceDelay[index]*4:0;
        const bool ok=sheet==Page::Receipt && valid(p) && count(p.rings)==(index?1:0) &&
                      !p.shards && !p.rescues && ledger.book.bestRun[index]==p.ticks-offset && ledger.book.bestGrade[index]==3 &&
                      difference==offset && ledger.book.fastTrace[index].ready() && ledger.book.fastTrace[index].duration==ledger.book.bestRun[index];
        UE_LOG(LogTemp,Display,TEXT("COPPER: run %d, %d stamps in %d ticks, result %d"),
               index+1,trip.stamped,p.ticks,int(ok));
        if (!ok) { FPlatformMisc::RequestExitWithStatus(false,32); return; }
        finishFrame=frame;
    }
    if (frame-finishFrame==14) shot(race?TEXT("RaceReceipt"):TEXT("Receipt"));
    if (frame-finishFrame>39 && race && index==RunCount-1)
    {
        UE_LOG(LogTemp,Display,TEXT("COPPER: four courses and four rematches passed with separate records"));
        FPlatformMisc::RequestExit(false);
    }
}

void Voyage::checkRoute()
{
    if (trip.completed() && !finishFrame)
    {
        finishFrame=frame;
        const Progress& state=trip.save;
        const bool ok=valid(state) && state.rescues==0 && count(state.rings)==GateCount &&
                      count(state.shards)==(sideTrips?ShardCount:(trip.night?13:14));
        UE_LOG(LogTemp,Display,
               TEXT("COPPER: %s in %d ticks, %d shards, %d rings and %d rescues"),
               ok?TEXT("completed"):TEXT("invalid"),state.ticks,count(state.shards),count(state.rings),
               state.rescues);
        if (!ok) { FPlatformMisc::RequestExitWithStatus(false,11); return; }
    }
    const int after=finishFrame?frame-finishFrame:0;
    if (frame>2500) { FPlatformMisc::RequestExitWithStatus(false,12); return; }
    if (after>128)
    {
        if (film && !sound.write(captureId(),frame))
        {
            FPlatformMisc::RequestExitWithStatus(false,14);
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("COPPER: %d frames verified"),frame);
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (!inWorld) return;
    bool photo=false;
    if (stills)
    {
        photo=frame==-8 || frame==7 || frame==54 || frame==87 || frame==131 || frame==284 ||
              frame==566 || frame==914 || frame%75==0 || after==95 || after==119 ||
              (events&(Lift|Engage|Activate|Unfold)) || ((events&Pickup) && trip.pulse==14);
    }
    if (photo || (film && frame>=0))
    {
        const FString prefix=captureId();
        const FString file=frame<0 ? prefix+TEXT("Title.png") :
            FString::Printf(TEXT("%s%04d.png"),*prefix,frame);
        FScreenshotRequest::RequestScreenshot(file,false,false);
        if (photo)
            UE_LOG(LogTemp,Display,TEXT("COPPER: %s pad=%d target=%d stage=%d z=%.2f wings=%.2f"),
                *file,trip.pad,navigator.target(),trip.save.passage,trip.feet.z,trip.wing);
    }
}

void Voyage::inject()
{
    if (!ready || (!keyTest && !courseTest && !reloadTest)) return;
    const int next=frame+1;
    auto button=[&](FKey key,int start,int length=1)
    {
        if (next!=start && next!=start+length) return;
        const bool held=next==start;
        player->InputKey(FInputKeyEventArgs::CreateSimulated(key,held?IE_Pressed:IE_Released,held?1.f:0.f));
    };
    if (reloadTest)
    {
        button(EKeys::Down,208);
        button(EKeys::Gamepad_FaceButton_Top,222);
        button(EKeys::G,257);
        return;
    }
    if (courseTest)
    {
        if (race)
        {
            button(EKeys::Gamepad_FaceButton_Top,runFrame+9);
            button(EKeys::G,runFrame+15);
        }
        return;
    }
    button(EKeys::L,10);
    button(EKeys::Down,13);
    button(EKeys::Down,16);
    button(EKeys::Enter,20);
    button(EKeys::Escape,25);
    button(EKeys::Down,27);
    button(EKeys::Down,29);
    button(EKeys::Down,32);
    button(EKeys::Enter,36);
    button(EKeys::Right,41);
    button(EKeys::Down,45);
    button(EKeys::Right,48);
    button(EKeys::Escape,52);
    button(EKeys::Enter,56);
    button(EKeys::Enter,61);
    button(EKeys::W,64,26);
    button(EKeys::SpaceBar,72,8);
    button(EKeys::Escape,91);
    button(EKeys::Down,96);
    button(EKeys::Enter,99);
    button(EKeys::Escape,109);
    button(EKeys::Enter,113);
    button(EKeys::R,121);
    button(EKeys::Escape,151);
    for (int i=0;i<5;++i) button(EKeys::Down,155+3*i);
    button(EKeys::Enter,171);
    button(EKeys::Enter,177);
    button(EKeys::Right,181,9);
    button(EKeys::C,193);
    button(EKeys::Escape,200);
    button(EKeys::Escape,207);
    button(EKeys::P,211);
    button(EKeys::Right,213,6);
    button(EKeys::H,221);
    button(EKeys::H,225);
    button(EKeys::Escape,229);
    button(EKeys::Gamepad_DPad_Up,236);
    button(EKeys::Gamepad_FaceButton_Left,240);
    button(EKeys::Gamepad_FaceButton_Left,244);
    button(EKeys::Gamepad_FaceButton_Bottom,247);
    button(EKeys::Gamepad_FaceButton_Right,254);
    button(EKeys::Gamepad_Special_Right,258);
    button(EKeys::Gamepad_FaceButton_Right,262);
    button(EKeys::Gamepad_Special_Left,265);
    button(EKeys::Gamepad_Special_Left,269);
    button(EKeys::Gamepad_FaceButton_Bottom,272,12);
    button(EKeys::Tab,285);
    button(EKeys::Tab,292);
    button(EKeys::Escape,296);
    for (int i=0;i<5;++i) button(EKeys::Down,300+3*i);
    button(EKeys::Enter,316);
    button(EKeys::Up,321);
    button(EKeys::Up,324);
    button(EKeys::Enter,328);
    for (int i=0;i<3;++i) button(EKeys::Down,333+3*i);
    button(EKeys::Enter,343);
    button(EKeys::C,347);
    button(EKeys::Gamepad_Special_Left,351);
    button(EKeys::Escape,357);
    button(EKeys::Gamepad_Special_Right,361);
    for (int i=0;i<5;++i) button(EKeys::Down,366+3*i);
    button(EKeys::Enter,382);
    button(EKeys::Enter,388);
    button(EKeys::T,395);
    button(EKeys::Escape,399);
    for (int i=0;i<5;++i) button(EKeys::Down,403+3*i);
    button(EKeys::Enter,419);
    for (int i=0;i<3;++i) button(EKeys::Down,430+3*i);
    button(EKeys::Enter,440);
    button(EKeys::Gamepad_RightShoulder,446);
    button(EKeys::Gamepad_FaceButton_Bottom,451);
    button(EKeys::Gamepad_FaceButton_Bottom,456);
    button(EKeys::Gamepad_FaceButton_Bottom,461);
    button(EKeys::W,464,27);
    button(EKeys::SpaceBar,471,18);
    button(EKeys::E,480);
    button(EKeys::Tab,493);
    button(EKeys::Tab,499);
    button(EKeys::R,504);
    button(EKeys::Gamepad_Special_Right,509);
    button(EKeys::Gamepad_DPad_Up,514);
    button(EKeys::Gamepad_DPad_Up,519);
    button(EKeys::Gamepad_FaceButton_Bottom,524);
    button(EKeys::L,531);
    button(EKeys::L,537);
    button(EKeys::Enter,547);
    if (!chartFrame) return;
    button(EKeys::E,chartFrame+5);
    button(EKeys::R,chartFrame+10);
    button(EKeys::A,chartFrame+16);
    button(EKeys::Enter,chartFrame+21);
    button(EKeys::H,chartFrame+27);
    button(EKeys::Gamepad_LeftShoulder,chartFrame+33);
    button(EKeys::Gamepad_FaceButton_Top,chartFrame+39);
    button(EKeys::Gamepad_FaceButton_Bottom,chartFrame+45);
    button(EKeys::Gamepad_RightShoulder,chartFrame+51);
    button(EKeys::Escape,chartFrame+57);
    button(EKeys::Gamepad_FaceButton_Left,chartFrame+63);
    for (int i=0; i<SkyCharts[0].lines; ++i)
    {
        button(EKeys::H,chartFrame+71+i*9);
        button(EKeys::E,chartFrame+75+i*9);
    }
    // Leave the reply, cancel both confirmation letters, then let a real
    // Moon Post clock expire and check that retry preserves the day save.
    button(EKeys::Escape,chartFrame+218);
    button(EKeys::Escape,chartFrame+223);
    button(EKeys::Escape,chartFrame+228);
    button(EKeys::Escape,chartFrame+234);
    button(EKeys::Down,chartFrame+238);
    button(EKeys::Enter,chartFrame+242);
    button(EKeys::Escape,chartFrame+248);
    button(EKeys::Down,chartFrame+252);
    button(EKeys::Down,chartFrame+255);
    button(EKeys::Enter,chartFrame+259);
    button(EKeys::Enter,chartFrame+265);
    button(EKeys::Gamepad_FaceButton_Bottom,chartFrame+278);
    button(EKeys::Gamepad_Special_Right,chartFrame+286);
    for (int i=0;i<5;++i) button(EKeys::Gamepad_DPad_Down,chartFrame+290+i*4);
    button(EKeys::Gamepad_FaceButton_Bottom,chartFrame+310);
}

void Voyage::checkKeys()
{
    bool ok=true;
    if (trip.onTrail() && trip.arranging && !chartFrame) chartFrame=frame;
    if (frame>1600) { FPlatformMisc::RequestExitWithStatus(false,29); return; }
    if (chartFrame)
    {
        const int t=frame-chartFrame;
        switch (t)
        {
            case 2: ok=trip.arranging && !trip.trace.length(); break;
            case 8: ok=trip.trace.length()==1 && trip.trace.node()==1; break;
            case 13: ok=!trip.trace.length(); break;
            case 24: ok=trip.trace.node()==4; break;
            case 30: ok=trip.suggestion==-2; break;
            case 36: ok=controller && !trip.trace.length(); break;
            case 42: ok=trip.suggestion==1; break;
            case 48: ok=trip.trace.length()==1 && trip.trace.node()==1; break;
            case 54: ok=!trip.trace.length(); break;
            case 60: ok=!trip.arranging && trip.canUse(); break;
            case 67: ok=trip.arranging && controller; break;
            case 127: ok=trip.completed() && ledger.book.atlas.cleared(0); break;
            case 212:
            {
                Ledger prior;
                prior.read(false,true);
                ok=sheet==Page::WhaleResult && prior.resume() && prior.last.ticks==ledger.last.ticks &&
                   prior.last.rescues==ledger.last.rescues && prior.book.atlas.open(1) && prior.book.atlas.open(2) &&
                   prior.book.atlas.best[0]==trip.save.ticks && prior.book.atlas.lights[0]==int(trip.lanterns) &&
                   !prior.book.stopped[0].active() && !prior.bookFault && prior.settings.flightText==int(large);
                break;
            }
            case 226: ok=sheet==Page::Cover && ledger.resume() && buttons.Num()==8; break;
            case 231: ok=sheet==Page::Confirm && quitPrompt; break;
            case 245: ok=sheet==Page::Confirm && !quitPrompt; break;
            case 262: ok=sheet==Page::Night; break;
            case 267: ok=sheet==Page::Play && trip.night; break;
            case 269:
                // Advance idle controls, including every simulation tick.
                for (int i=0;i<91*Hertz && !trip.expired();++i) trip.tick(Controls{});
                if (trip.expired()) return;
                ok=false;
                break;
            case 274: ok=sheet==Page::Expired && trip.night && trip.remaining()<=0; break;
            case 282: ok=sheet==Page::Play && controller && trip.night && trip.remaining()>88*Hertz; break;
            case 314:
            {
                Ledger prior;
                prior.read(false,true);
                ok=sheet==Page::Cover && prior.resume() && ledger.resume() &&
                   prior.last.ticks==ledger.last.ticks && prior.last.rescues==ledger.last.rescues &&
                   prior.book.atlas.cleared(0) && !prior.bookFault;
                break;
            }
            case 318:
                UE_LOG(LogTemp,Display,TEXT("COPPER: controls, menus, photo, rematch, chart, confirmations, night expiry, retry and saves passed"));
                FPlatformMisc::RequestExit(false);
                return;
            default: return;
        }
    }
    else switch (frame)
    {
        case 13: ok=!sk() && sheet==Page::Cover; break;
        case 23: ok=sheet==Page::Help; break;
        case 39: ok=sheet==Page::Options; break;
        case 50: ok=ledger.settings.score==7 && sk(); break;
        case 58: ok=sheet==Page::Letter; break;
        case 85: ok=trip.pad<0 && trip.feet.x>0 && trip.feet.z>.956; break;
        case 94: ok=sheet==Page::Pause; break;
        case 104: ok=sheet==Page::Journal; break;
        case 117: ok=sheet==Page::Play; break;
        case 128: ok=trip.rescue>0; break;
        case 149: ok=trip.save.rescues==1 && trip.pad==0 && trip.feet.x<0; break;
        case 174: ok=sheet==Page::Cover && ledger.resume(); break;
        case 190: ok=sheet==Page::Play && (!inWorld || scene.yaw>.2); break;
        case 196: ok=!inWorld || std::abs(scene.yaw)<.01; break;
        case 205:
        {
            Ledger checkup;
            checkup.read(false,true);
            ok=sheet==Page::Pause && checkup.resume() && checkup.last.rescues==1 &&
               checkup.settings.slovak && checkup.settings.score==7 && !ledger.fault;
            break;
        }
        case 218: ok=sheet==Page::Photo && orbit>.12; break;
        case 223: ok=sheet==Page::Photo && blank; break;
        case 233: ok=sheet==Page::Play; break;
        case 238: ok=sheet==Page::Photo && controller && !blank; break;
        case 242: ok=sheet==Page::Photo && blank; break;
        case 252: ok=sheet==Page::Photo && !blank && savedImage.IsEmpty(); break;
        case 256: ok=sheet==Page::Play; break;
        case 260: ok=sheet==Page::Pause && controller; break;
        case 267: ok=sheet==Page::Journal && controller; break;
        case 280: ok=sheet==Page::Play && controller && trip.pad<0 && trip.feet.z>.956; break;
        case 287: ok=sheet==Page::Journal && !controller; break;
        case 318: ok=sheet==Page::Cover && ledger.resume(); break;
        case 330: ok=sheet==Page::PostOffice; break;
        case 341: ok=sheet==Page::PostOffice && selected==3; break;
        case 349: ok=sheet==Page::Play && trip.course==3 && trip.pad==15; break;
        case 354: ok=sheet==Page::Journal && controller && trip.course==3; break;
        case 365: ok=sheet==Page::Pause && trip.training(); break;
        case 385:
        {
            Ledger checkup;
            checkup.read(false,true);
            ok=sheet==Page::Cover && checkup.resume() && ledger.resume() && checkup.last.passage==0 &&
               checkup.last.rescues==1 && checkup.last.ticks==ledger.last.ticks && !checkup.best.fastest;
            break;
        }
        case 392: ok=sheet==Page::Play && !trip.training() && trip.pad==0 && trip.save.rescues==1; break;
        case 397: ok=sheet==Page::Play && !controller && sizeChosen; break;
        case 421:
            // Preview the longest possible title menu, in memory only.
            ok=sheet==Page::Cover && ledger.resume();
            ledger.best.fastest=4300;
            layout();
            break;
        case 427: ok=buttons.Num()==8; break;
        case 443: ok=sheet==Page::RoutesBook && selected==0; break;
        case 449: ok=sheet==Page::RoutesBook && selected==3; break;
        case 454: ok=sheet==Page::RoutesBook && selected==1; break;
        case 459: ok=sheet==Page::RoutesBook && selected==0; break;
        case 468: ok=trip.flight==0 && controller==false; break;
        case 484: ok=trip.canLift()==false && trip.spent && trip.gust>0; break;
        case 496: ok=sheet==Page::Journal && trip.onTrail(); break;
        case 507: ok=trip.rescue>0; break;
        case 511: ok=sheet==Page::Pause && controller; break;
        case 527: ok=sheet==Page::RoutesBook && selected==0 && ledger.resume(); break;
        case 534: ok=!sk() && sheet==Page::RoutesBook; break;
        case 540: ok=sk(); break;
        default: return;
    }
    if (!ok)
    {
        UE_LOG(LogTemp,Error,TEXT("COPPER: key frame %d failed at page %d row %d, x=%.3f z=%.3f, state=%d"),
               frame,int(sheet),selected,trip.feet.x,trip.feet.z,int(ledger.available));
        FPlatformMisc::RequestExitWithStatus(false,21);
        return;
    }
    if (stills && inWorld)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("CW%dKey%03d.png"),take,frame),false,false);
}
}
