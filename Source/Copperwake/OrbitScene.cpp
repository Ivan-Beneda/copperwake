#include "OrbitScene.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Wake
{
bool OrbitScene::build(APlayerController* owner)
{
    player=owner;
    auto* world = player->GetWorld();
    if (!world || !shop.open(world)) return false;
    camera = world->SpawnActor<ACameraActor>();
    if (!camera) return false;
    lens = camera->GetCameraComponent();
    lens->bConstrainAspectRatio=false;
    lens->bOverrideAspectRatioAxisConstraint=true;
    lens->SetAspectRatioAxisConstraint(EAspectRatioAxisConstraint::AspectRatio_MaintainYFOV);
    lens->SetFieldOfView(77.0f);
    auto& fx=lens->PostProcessSettings;
    fx.bOverride_AutoExposureMethod=true;
    fx.AutoExposureMethod=AEM_Manual;
    fx.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    fx.AutoExposureApplyPhysicalCameraExposure=false;
    fx.bOverride_AutoExposureBias=true;
    fx.AutoExposureBias=-.137f;
    fx.bOverride_BloomIntensity=true;
    fx.BloomIntensity=.381f;
    fx.bOverride_BloomThreshold=true;
    fx.BloomThreshold=1.46f;
    fx.bOverride_VignetteIntensity=true;
    fx.VignetteIntensity=.232f;
    fx.bOverride_ColorSaturation=true;
    fx.ColorSaturation=FVector4(1,1,1,1.042);
    player->bAutoManageActiveCameraTarget=false;
    player->SetViewTarget(camera);

    lighting();
    horizon();
    city=shop.pivot();
    skyline();
    for (int id=0; id<PadCount; ++id) plate(id);
    instruments();
    for (int i=0;i<3;++i) formation[i].make(shop,i);
    if (!hero.load(shop)) return false;
    resetCamera();
    return true;
}

void OrbitScene::close()
{
    for (auto* object:scenery) if (IsValid(object)) object->Destroy();
    scenery.Empty();
    if (IsValid(camera)) camera->Destroy();
    camera=nullptr;
    shop.close();
}

void OrbitScene::lighting()
{
    UWorld* world=player->GetWorld();
    auto keyLight=[&](FRotator rotation, double gain, uint32 tint, bool shadow)
    {
        ADirectionalLight* star=world->SpawnActor<ADirectionalLight>();
        scenery.Add(star);
        auto* beam=CastChecked<UDirectionalLightComponent>(star->GetLightComponent());
        lights.Add(beam);
        beam->SetMobility(EComponentMobility::Movable);
        beam->SetIntensity(float(gain));
        beam->SetLightColor(FLinearColor(rgb(tint)));
        beam->SetCastShadows(shadow);
        beam->SetDynamicShadowDistanceMovableLight(4400.f);
        star->SetActorRotation(rotation);
    };
    keyLight({-39, -147, 0},4.681,0xffd5a5,true);
    keyLight({-27, 38, 0},2.514,0xc0e1ff,false);
    keyLight({-8.8, 131, 0},1.578,0xffe6c9,false);
    auto* mist=world->SpawnActor<AExponentialHeightFog>();
    scenery.Add(mist);
    auto* fog=atmosphere=mist->GetComponent();
    fog->SetMobility(EComponentMobility::Movable);
    mist->SetActorLocation(FVector(0,0,323));
    fog->SetFogDensity(.136f);
    fog->SetFogCutoffDistance(33200.f);
    fog->SetFogHeightFalloff(.153f);
    fog->SetFogMaxOpacity(.942f);
    fog->SetStartDistance(834.f);
    fog->SetFogInscatteringColor(FLinearColor(.493f,.479f,.662f));
}

void OrbitScene::illuminate(bool night,int sector)
{
    if (moonlit==night && climate==sector) return;
    moonlit=night;
    climate=sector;
    if (sector>=0)
    {
        struct Atmosphere { uint32 tint[3]; float level[3]; float density; FLinearColor haze; float bloom,bias; };
        const Atmosphere air[] {
            {{0xffe6ba,0xb7dcff,0xffd69a},{4.25f,2.52f,1.56f},.116f,{.593f,.516f,.487f},.407f,-.161f},
            {{0xf6faff,0xace2ff,0xffdbcd},{3.47f,2.43f,1.99f},.127f,{.381f,.588f,.754f},.371f,-.232f},
            {{0xffb796,0xaec4ff,0xff9389},{3.94f,2.26f,1.87f},.123f,{.525f,.298f,.447f},.448f,-.124f},
            {{0x74d9ff,0xafabe6,0xffa976},{1.97f,1.06f,1.75f},.124f,{.059f,.132f,.237f},.627f,-.186f}
        };
        const Atmosphere& hue=air[sector];
        for (int i=0; i<lights.Num(); ++i)
        {
            lights[i]->SetIntensity(hue.level[i]);
            lights[i]->SetLightColor(FLinearColor(rgb(hue.tint[i])));
        }
        atmosphere->SetFogDensity(hue.density);
        atmosphere->SetFogInscatteringColor(hue.haze);
        lens->PostProcessSettings.BloomIntensity=hue.bloom;
        lens->PostProcessSettings.AutoExposureBias=hue.bias;
        return;
    }
    const uint32 dayColors[]{0xffd5a5,0xc0e1ff,0xffe6c9};
    const uint32 nightColors[]{0x7dcbff,0xb19eda,0xffb274};
    const float warm[]{4.681f,2.514f,1.578f};
    const float cool[]{1.381f,.618f,1.243f};
    for (int i=0;i<lights.Num();++i)
    {
        lights[i]->SetIntensity(night?cool[i]:warm[i]);
        lights[i]->SetLightColor(FLinearColor(rgb(night?nightColors[i]:dayColors[i])));
    }
    atmosphere->SetFogDensity(night?.148f:.136f);
    atmosphere->SetFogInscatteringColor(night?FLinearColor(.059f,.114f,.286f):
                                            FLinearColor(.493f,.479f,.662f));
    lens->PostProcessSettings.BloomIntensity=night?.674f:.381f;
    lens->PostProcessSettings.AutoExposureBias=night?-.298f:-.137f;
}

void OrbitScene::spin(USceneComponent* item, double speed, FVector axis)
{
    if (!item) return;
    rotors.Add({item,axis.GetSafeNormal(),item->GetRelativeRotation().Quaternion(),speed});
}

void OrbitScene::resetCamera()
{
    resetView=true;
    yaw=0;
    pitch=-11.9;
    align=0;
    boom=1;
    fireworks=0;
    streaming=false;
    lastPad=-1;
    launchTime=1;
    if (launch) launch->SetVisibility(false);
    lastTouch=100;
    savedBits=-1;
    for (double& t:ages) t=9;
    for (auto* node:bursts) if (node) node->SetVisibility(false);
    for (auto*& node:traces) if (node) node->SetVisibility(false,true);
}

FVector OrbitScene::cameraPosition() const
{
    return camera ? camera->GetActorLocation()*.01 : FVector::ZeroVector;
}

void OrbitScene::view(const Journey& s, double seconds, double dt, bool showcase, bool steady,
                      double turnInput, double riseInput, bool centre)
{
    const FVector p=metres(s.feet);
    const double bob=steady?0:std::sin(seconds*.29);
    const bool reset=resetView || showcase!=wasShowing;
    if (reset) { aim=p; previousLocation=p; }
    wasShowing=showcase;
    if (!s.onTrail() && s.arranging != wasInDial)
    {
        wasInDial=s.arranging;
        if (!s.arranging) { yaw=0; pitch=-11.9; }
    }
    if (!showcase && !s.arranging && !s.completed())
    {
        lastTouch += dt;
        if (std::abs(turnInput)+std::abs(riseInput)>.0001) lastTouch=0;
        yaw=std::remainder(yaw+turnInput,Circle);
        pitch=limit(pitch+riseInput,-63,12);
        if (centre || (reset && (s.training() || s.onTrail())))
        {
            const auto leg=s.objective()-s.feet;
            lastTouch=100;
            yaw=(s.training() || s.onTrail()) && leg.along()>.18 ? std::atan2(leg.y,leg.x) : 0.;
            pitch=s.training()?-15.7:s.onTrail()?-12.4:-11.9;
        }
        if (!s.training() && !s.onTrail() && !steady && lastTouch>2.3 && std::abs(yaw)<.52)
            yaw*=std::exp(-dt*.48);
    }

    FVector from, target;
    double fov=81;
    if (showcase)
    {
        // Leave the left-hand portion clear for type. The camera looks along
        // the first chain of islands while the messenger faces the viewer.
        from=p+FVector(-2.574,.918+.109*bob,.648+.032*bob);
        target=p+FVector(.268,-1.053,.613);
        fov=56.9;
    }
    else
    {
        const double t=steady?1:1-std::exp(-dt*12.7);
        const double follow=steady?1:1-std::exp(-dt*6.4);
        const FVector side=radial(yaw);
        const FVector left(-side.Y,side.X,0);
        const FVector lead=metres(s.velocity.ground())*(steady?.042:.065);
        target=p+lead+side*(.739+.46*s.wing)+FVector(0,0,.841);
        if (reset || (p-previousLocation).Size()>3.5) aim=target;
        aim.X+=(target.X-aim.X)*t;
        aim.Y+=(target.Y-aim.Y)*t;
        aim.Z+=(target.Z-aim.Z)*(s.velocity.z < -2 ? t : follow);
        previousLocation=p;
        const double slope=(pitch-(s.wing*6.37))*Circle/360;
        const double range=5.792+s.wing*.857;
        from=aim-side*(range*std::cos(slope))-FVector(0,0,range*std::sin(slope));
        from+=left*(steady?0:s.sway*.069);
        target=aim;
        fov+=steady?0:s.wing*4.5;
        // The telescope pillars sit outside the walkway. Pull in gently if
        // a player rotates into one from a terrace edge.
        for (const FVector& tower:towers)
        {
            if (s.onTrail()) break;
            const FVector diff=from-target;
            const double n=diff.SizeSquared2D();
            if (n<.01 || from.Z>tower.Z+12) continue;
            const double u=limit(FVector::DotProduct((tower-target)*FVector(1,1,0),diff)/n);
            if ((target+diff*u-tower).Size2D()<2.12)
                from=target+diff*limit(u-.36,.36,1.0);
        }
        // When an orbit would put a terrace garden in the foreground,
        // shorten the camera arm before a canopy can hide the courier.
        const FVector delta=from-target;
        double safe=1;
        const double sq=delta.SizeSquared2D();
        if (sq>.1)
        {
            const auto avoid=[&](FVector point,double radius,double height)
            {
                const double at=limit(FVector::DotProduct((point-target)*FVector(1,1,0),delta)/sq);
                const FVector hit=target+delta*at;
                if (hit.Z>point.Z+height || hit.Z<point.Z-.33 || at<.18) return;
                const double gap=(point-hit).SizeSquared2D();
                if (gap>=radius*radius) return;
                const double edge=at-std::sqrt((radius*radius-gap)/sq);
                safe=FMath::Min(safe,limit(edge-.023,.372,1.0));
            };
            if (s.onTrail())
            {
                const auto dock=metres(s.platform(s.trail().dock));
                avoid(dock+FVector(4.95,0,0),1.53,7.36);
            }
            else for (int id : {0,3,7,8,10,12,15,17,18,20})
            {
                if (!s.present(id)) continue;
                const auto platform=metres(s.platform(id));
                if ((platform-p).Size2D()>12) continue;
                for (int sign:{-1,1})
                {
                    if (spurGate(id,sign)>=0) continue;
                    const bool tree=(id+sign)%3!=0 || id==0;
                    if (!tree) continue;
                    const auto plant=platform+radial(sign*(Circle*.25+.124))*(Islands[id].radius+.132);
                    avoid(plant,1.162,4.42);
                }
            }
            if (s.save.passage==2 && !s.arranging)
                avoid(metres(Dial)+FVector(.67,0,1.029),1.389,2.947);
        }
        boom=safe<boom || reset ? safe : towards(boom,safe,dt*2.15);
        from=target+delta*boom;
        if (s.arranging && !s.onTrail()) align=towards(align,1,steady?1:dt*3.2);
        else align=towards(align,0,steady?1:dt*3.4);
        if (align>0)
        {
            const double a=smooth(align);
            from=FMath::Lerp(from,metres(Dial)+FVector(-5.574,-1.07,2.913),a);
            target=FMath::Lerp(target,metres(Dial)+FVector(.529,-1.05,2.321),a);
            fov=FMath::Lerp(fov,54.,a);
        }
        if (s.completed() && s.onTrail())
        {
            const double blend=smooth(s.finishTime/(steady?.41:2.55));
            const FVector pier=metres(s.platform(s.trail().dock));
            const FVector eye=pier+FVector(-9.0,-7.0,3.48);
            const FVector focus=FMath::Lerp(pier+FVector(-.59,-5.542,2.611),yard.vela(),.101);
            from=FMath::Lerp(from,eye,blend);
            target=FMath::Lerp(target,focus,blend);
            fov=FMath::Lerp(fov,74.9,blend);
        }
        else if (s.completed())
        {
            const double a=smooth(s.finishTime/(steady?.41:2.38));
            const double angle=steady ? .318 : .39+.714*smooth(s.finishTime/6.78);
            const FVector finish=(p-radial(angle)*3.517)+FVector(0,0,1.43);
            from=FMath::Lerp(from,finish,a);
            target=FMath::Lerp(target,p+FVector(.1,-.97,.731),a);
            fov=FMath::Lerp(fov,57.0,a);
        }
    }
    // At 4:3 and 16:10 keep the dial and title portrait to the right of
    // the text. Traversal keeps a constant vertical field of view.
    if (showcase || align>0 || s.completed())
    {
        int32 width=0,height=0;
        player->GetViewportSize(width,height);
        if (width>0 && height>0)
        {
            const double scale=limit((16.*height)/(9.*width),1.,1.667);
            const double blend=showcase?1.:s.completed()?smooth(s.finishTime/.61):smooth(align);
            // The letter takes a larger share of a narrow viewport. Preserve
            // both outstretched gloves in the free strip beside the paper.
            if (showcase)
            {
                const double narrow=limit((scale-1.)*3.);
                target.Y-=.474*narrow;
                fov+=4.2*narrow;
            }
            if (align>0)
            {
                const double margin=limit((scale-1.)*3.)*.352*smooth(align);
                from.Y-=margin;
                target.Y-=margin;
            }
            const double rad=fov*Circle/720.;
            fov=std::atan(std::tan(rad)*FMath::Lerp(1.,scale,blend))*720./Circle;
        }
    }
    const bool portrait=align<.912;
    if (hero.base->IsVisible()!=portrait) hero.base->SetVisibility(portrait,true);
    resetView=false;
    const FRotator angles=(target-from).Rotation();
    camera->SetActorLocationAndRotation(from*100,angles);
    lens->SetFieldOfView(float(fov));
    sky->SetRelativeLocation(from*100);
}

void OrbitScene::show(const Journey& run, double seconds, double dt, bool showcase,
                      bool steady, double turnInput, double riseInput, bool centre,bool nightPreview)
{
    const bool trail=run.onTrail();
    const int sector=trail?run.flight/3:-1;
    illuminate(run.night || nightPreview || sector==3,sector);
    if (city->IsVisible()==trail) city->SetVisibility(!trail,true);
    yard.show(shop,run,dt,steady);
    for (int i=0;i<3;++i) formation[i].glide(run.elapsed,i,steady);
    const double phase=steady && showcase ? .42 : seconds;
    const double turnTime=steady && showcase ? 0 : dt;
    const double dawn=run.completed()?smooth(run.finishTime*.307):0;
    moon=moonlit?-1.0+dawn*.223:run.save.passage*.135+dawn*.448;
    if (trail)
    {
        constexpr double skyTone[]{.464,.974,-.273,-.986};
        moon=skyTone[sector]+dawn*.151;
    }
    skyPaint->SetScalarParameterValue(TEXT("Sunrise"),float(moon));
    skyPaint->SetScalarParameterValue(TEXT("Wind"),float(phase));
    twilight->SetScalarParameterValue(TEXT("Radiance"),float((moonlit?.293:1.0)+.29*dawn));
    wind->SetRelativeLocation(FVector(120*std::sin(phase*.12),171*std::cos(phase*.132),0));
    sparkles->SetRelativeLocation(FVector(0,31*std::sin(phase*.29),48*std::sin(phase*.477)));
    for (const auto& rotor:rotors)
        rotor.part->SetRelativeRotation(FQuat(rotor.axis,phase*rotor.rate)*rotor.rest);
    for (int id=0; id<PadCount; ++id)
    {
        const bool active=!trail && run.present(id);
        if (terraces[id]->IsVisible()!=active) terraces[id]->SetVisibility(active,true);
        if (active) terraces[id]->SetRelativeLocation(cm(run.platform(id)));
    }
    for (int i=0; i<ShardCount; ++i)
    {
        // Once the letter opens the player cannot pick up more shards.
        // Leave the final camera orbit clear even on a shorter delivery.
        const bool active=!trail && !showcase && !run.training() && !run.completed() && run.present(Shards[i].floor) &&
                          !(run.save.shards & (1u<<i));
        if (stars[i]->IsVisible()!=active) stars[i]->SetVisibility(active,true);
        if (active)
        {
            const FVector d(0,0,9.3*std::sin(phase*2.813+i*1.41));
            stars[i]->SetRelativeLocationAndRotation(cm(run.shard(i))+d,FRotator(0,phase*91+i*50,0));
        }
    }
    for (int i=0; i<GateCount; ++i)
    {
        const bool active=run.training() ? run.needsGate() && run.course==i+1
                                         : run.save.passage>i && !(run.save.rings & (1u<<i));
        if (loops[i]->IsVisible()!=active) loops[i]->SetVisibility(active,true);
    }
    const auto visible=[](USceneComponent* item,bool status)
    {
        if (item->IsVisible()!=status) item->SetVisibility(status,true);
    };
    visible(postmark,!showcase && run.training() && !run.posted());
    if (postmark->IsVisible())
    {
        const auto centrePoint=run.objective();
        postmark->SetRelativeLocation(cm(centrePoint));
        const auto direction=centrePoint-run.feet;
        const double distance=direction.along();
        const double bob=steady?0:std::sin(phase*3.07);
        const double bearing=distance>.12 ? std::atan2(direction.y,direction.x) : yaw;
        const double shrink=limit((distance-.54)/1.77,.16,1);
        envelope->SetRelativeLocationAndRotation(FVector(0,0,137+10*bob),FRotator(0,bearing*360/Circle,0));
        envelope->SetRelativeScale3D(FVector(shrink*.808));
        for (int j=0;j<2;++j)
            fins[j]->SetRelativeRotation(FQuat(FVector::ForwardVector,
                 (j?1.:-1.)*(steady?.06:.06+.196*std::sin(phase*6.14))));
    }
    visible(clockworks,run.save.passage>=2);
    visible(gatehouse,run.save.passage>=3);
    const double lift=run.save.passage>3?1.:run.save.passage==3?smooth((1.11-run.turning)*1.357):.0;
    clockworks->SetRelativeLocation(FVector(0,0,427*lift));
    for (int i=0;i<3;++i)
    {
        visible(engines[i],!trail && run.save.passage>=i);
        visible(pedals[i],run.save.passage>=1);
        const bool lit=run.save.passage>i;
        const bool selected=run.arranging && run.highlighted==i;
        charges[i]->SetScalarParameterValue(TEXT("Radiance"),lit ? 1.6f : .127f);
        engines[i]->SetRelativeRotation(FRotator(0,(lit?35:7)*phase,0));
        visible(signals[i],lit && run.save.passage>=3);
        if (run.save.passage>=3)
        {
            const auto start=metres(Crown)+FVector(.346,(i-1)*1.233,1.388+(i==1?.649:0));
            const double a=i*Circle/3.+phase*.481;
            const auto end=metres(Crown)+FVector(2.94+std::sin(a)*.64,
                                                  2.834*std::cos(a),5.111+2.834*std::sin(a));
            const double t=smooth((run.finishTime-i*.176)/1.746);
            const FVector arc(0,.587*(i-1),2.42*std::sin(t*Circle*.5));
            signals[i]->SetRelativeLocation((FMath::Lerp(start,end,t)+arc*std::sin(t*Circle*.5))*100);
        }
        bool played=run.save.passage>=2;
        for (int j=0; j<run.save.notes; ++j) if (run.tune(j)==i) played=true;
        const float amount=played ? 1.77f : (.26f+.083f*float(std::sin(phase*3.35+i)));
        keys[i]->SetScalarParameterValue(TEXT("Radiance"),amount);
        pedals[i]->SetRelativeLocation(cm(Pedals[i])+FVector(0,0,played?-3.8:0));
        const double angle=quarter(run.save.bands,i)*Circle*.25;
        turn[i]+=angleDelta(turn[i],angle)*limit(turnTime*13);
        dials[i]->SetRelativeRotation(FQuat(FVector::ForwardVector,turn[i]));
        dials[i]->SetRelativeScale3D(FVector(selected ? 1.18 : 1,selected?1.034:1,selected?1.034:1));
    }
    hero.pose(run,phase,showcase,154.6+std::sin(phase*.46)*3.2);
    effects(run,phase,turnTime);
    view(run,phase,dt,showcase,steady,turnInput,riseInput,centre);
}
}
