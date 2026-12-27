#include "Voyage.h"
#include "CopperMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace Wake
{
void OrbitScene::photograph(const Journey& run,double orbit,double elevation,double range,
                             double angle,double offset,double lookHeight)
{
    if (!camera || !lens) return;
    const auto middle=metres(run.feet)+FVector(0,0,lookHeight);
    const auto direction=radial(orbit);
    const auto across=radial(orbit+Circle*.25);
    const double pitchRad=elevation*Circle/360;
    const auto from=middle-direction*(range*std::cos(pitchRad))-
                    FVector(0,0,range*std::sin(pitchRad));
    const auto focus=middle+across*offset;
    camera->SetActorLocationAndRotation(from*100,(focus-from).Rotation());
    lens->SetFieldOfView(float(angle));
    sky->SetRelativeLocation(from*100);
}

void Voyage::postcard()
{
    // Camera presets only. The courier, wings, scenery and collectibles are
    // sampled from the same unmodified route as the gameplay recording.
    struct Shot
    {
        int begin,end;
        double yaw,pitch,distance,fov,shift,height;
    };
    constexpr Shot shots[]{
        {-54,-38,-.382,2.1,3.407,44.7,-.443,.613},
        {-34,-14,-.214,2.1,2.312,41.8,.226,.735},
        {0,13,.341,-2.1,4.197,46.1,.671,.592},
        {39,55,1.558,.25,3.771,45.2,-.33,.599},
        {258,276,-2.309,-5.3,4.312,49.5,.341,.611},
        {535,551,2.03,-16.3,4.427,47.1,-.312,.61},
        {891,908,-.311,-12.1,4.966,54.1,.361,.583},
        {1000,1022,.14,-4.32,4.338,49.8,.418,.649},
        {1102,1127,-.419,4.3,3.394,47.6,-.582,.668},
        {1136,1166,.11,-1.34,2.533,40.1,.109,.731}
    };
    int index=0;
    for (const Shot& shot:shots)
    {
        ++index;
        if (frame<shot.begin || frame>shot.end) continue;
        scene.photograph(trip,shot.yaw,shot.pitch,shot.distance,shot.fov,shot.shift,shot.height);
        if (frame==shot.end)
        {
            const FString path=FString::Printf(TEXT("%sPlate%02d.png"),*captureId(),index);
            FScreenshotRequest::RequestScreenshot(path,false,false);
            UE_LOG(LogTemp,Display,TEXT("COPPER: photographed %s"),*path);
        }
    }
}

void Voyage::startPhoto()
{
    previous=sheet;
    orbit=scene.yaw;
    photoPitch=-7.6;
    photoRange=3.84;
    blank=false;
    savedImage.Empty();
    change(Page::Photo);
}

void Voyage::photoInput(double dt)
{
    if (pressed(EKeys::Escape)||pressed(EKeys::P)||pressed(EKeys::Gamepad_FaceButton_Right))
    {
        change(previous);
        return;
    }
    const double pan=axis(EKeys::Gamepad_RightX)+int(down(EKeys::D)||down(EKeys::Right))-
                     int(down(EKeys::A)||down(EKeys::Left));
    const double tilt=axis(EKeys::Gamepad_RightY)+int(down(EKeys::W)||down(EKeys::Up))-
                      int(down(EKeys::S)||down(EKeys::Down));
    const double closer=int(down(EKeys::E)||down(EKeys::Gamepad_RightShoulder))-
                        int(down(EKeys::Q)||down(EKeys::Gamepad_LeftShoulder));
    const int wheel=int(pressed(EKeys::MouseScrollUp))-int(pressed(EKeys::MouseScrollDown));
    double dx=0,dy=0;
    if (!hidden) player->GetInputMouseDelta(dx,dy);
    orbit=std::remainder(orbit+pan*dt*1.589+dx*.0023,Circle);
    photoPitch=limit(photoPitch+(tilt*dt*58.3+dy*.148)*(ledger.settings.invert?-1:1),-67,14.4);
    photoRange=limit(photoRange-closer*dt*3.11-wheel*.242,1.412,8.75);
    if (pressed(EKeys::R)||pressed(EKeys::Gamepad_FaceButton_Top))
    {
        orbit=scene.yaw;
        photoPitch=-7.6;
        photoRange=3.84;
    }
    if (pressed(EKeys::H)||pressed(EKeys::Gamepad_FaceButton_Left)) blank=!blank;
    if (inWorld) scene.photograph(trip,orbit,photoPitch,photoRange,46.5,0,.597);
    if (pressed(EKeys::Enter)||pressed(EKeys::Gamepad_FaceButton_Bottom))
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Copperwake.png"),false,true);
        savedImage=FScreenshotRequest::GetFilename();
        waitImage=0;
        sound.click(true);
    }
    else if (!savedImage.IsEmpty())
    {
        waitImage+=dt;
        if (FPaths::FileExists(savedImage))
        {
            savedImage.Empty();
            signal(say(TEXT("Záber uložený"),TEXT("Photo saved")),Paper::Mint,1.4);
        }
        else if (waitImage>4)
        {
            savedImage.Empty();
            signal(say(TEXT("Záber sa nepodarilo uložiť"),TEXT("Could not save photo")),Paper::Coral,2.1);
        }
    }
    promptTime=towards(promptTime,0,dt);
}

void Voyage::drawPhoto()
{
    if (!savedImage.IsEmpty() || blank) return;
    using namespace Scrip;
    const double y=page.h-62;
    struct Tool { const TCHAR* key; const TCHAR* label; };
    const Tool rows[]{
        {controller?TEXT("RS"):TEXT("WASD"),say(TEXT("Kamera"),TEXT("Orbit"))},
        {controller?TEXT("LB RB"):TEXT("Q E"),say(TEXT("Zoom"),TEXT("Zoom"))},
        {controller?TEXT("X"):TEXT("H"),say(TEXT("Skryť"),TEXT("Hide"))},
        {controller?TEXT("A"):TEXT("Enter"),say(TEXT("Uložiť"),TEXT("Save"))},
        {controller?TEXT("B"):TEXT("Esc"),say(TEXT("Späť"),TEXT("Back"))}
    };
    for (int i : {-1,1})
    for (int j : {-1,1})
    {
        const auto corner=FVector2D(page.w*(i+1)*.5-i*35,page.h*(j+1)*.5-j*34);
        page.line(corner.X,corner.Y,corner.X-i*69,corner.Y,2.4,Milk);
        page.line(corner.X,corner.Y,corner.X,corner.Y-j*62,2.4,Milk);
        page.lozenge(corner.X,corner.Y,6,Sienna);
    }
    for (int i=0;i<5;++i)
    {
        const double x=page.w*.5-366+169*i;
        page.mist(x+42,y,281,117,.978);
        page.key(rows[i].key,x,y,32,i==3?Sienna:Marine);
        page.print(rows[i].label,x+44,y-10,20,Black);
    }
    drawBanner();
}
}
