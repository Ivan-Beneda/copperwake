#pragma once

#include "Foundry.h"
#include "Messenger.h"
#include "StarYard.h"

class ACameraActor;
class APlayerController;
class UCameraComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;

namespace Wake
{
class FlightTrace;
namespace Tint
{
inline const Paint Brass {0xe89e49,.052,.39,.39};
inline const Paint Gilt {0xffcf6d,.117,.29,.315};
inline const Paint Bronze {0x864532,.018,.37,.59};
inline const Paint Iron {0x243650,.022,.28,.451};
inline const Paint Aqua {0x248985,.044,.23,.47};
inline const Paint InkBlue {0x1b4058,.023,.20,.467};
inline const Paint Jade {0x4ab6a0,.054,.21,.418};
inline const Paint Tile {0xf6d8a1,.036,.048,.73};
inline const Paint Chalk {0xffebbd,.042,.022,.74};
inline const Paint Lamp {0xffcb6d,3.54,.21,.31};
inline const Paint Crystal {0x64fcdb,2.25,.25,.26};
inline constexpr uint32 Colors[] {0xff933f,0x33e7dd,0xcb81ff,0xffcf4e};
inline constexpr uint32 Cloth[] {0xd54433,0x147f97,0x783c92,0xba3552};
inline constexpr uint32 Leaves[] {0xe44c32,0x2aae88,0xb63b6e,0xff8745};
inline constexpr uint32 LeafTops[] {0xff9a38,0xc0e457,0xff7858,0xffc453};
}

void postalStandard(Model& m,FVector foot,int side,int area,double size);
void mailRim(Model& m,double radius);

struct PaperKite
{
    USceneComponent *body=nullptr,*wing[2]{},*tip[2]{};
    void make(Foundry& shop,int id);
    void glide(double elapsed,int id,bool quiet);
};

struct Rotor
{
    USceneComponent* part = nullptr;
    FVector axis = FVector::UpVector;
    FQuat rest = FQuat::Identity;
    double rate = 0;
};

class OrbitScene
{
public:
    bool build(APlayerController* owner);
    void close();
    void show(const Journey& run, double seconds, double dt, bool showcase,
              bool steady, double yawInput, double pitchInput, bool centre,bool nightPreview=false);
    void resetCamera();
    void bird(const FlightTrace* ghost,const Journey& run,bool steady);
    void photograph(const Journey& run,double orbit,double elevation,double range,
                    double angle,double offset,double lookHeight);
    const Foundry& stats() const { return shop; }
    FVector cameraPosition() const;
    double yaw = 0;
    double pitch = -11.9;
    ACameraActor* camera = nullptr;
    double moon = 0;

private:
    APlayerController* player = nullptr;
    UCameraComponent* lens = nullptr;
    UExponentialHeightFogComponent* atmosphere=nullptr;
    TArray<UDirectionalLightComponent*> lights;
    bool moonlit=false;
    int climate=-1;
    USceneComponent* city=nullptr;
    StarYard yard;
    Foundry shop;
    Messenger hero;
    PaperKite formation[3];
    TArray<AActor*> scenery;
    TArray<Rotor> rotors;
    TArray<FVector> towers;
    UMaterialInstanceDynamic *skyPaint = nullptr, *twilight = nullptr;
    USceneComponent *sky = nullptr, *wind = nullptr, *sparkles = nullptr;
    USceneComponent *terraces[PadCount] {}, *stars[ShardCount] {}, *loops[GateCount] {};
    USceneComponent *engines[3] {}, *pedals[3] {}, *dials[3] {}, *signals[3] {};
    USceneComponent *clockworks=nullptr,*gatehouse=nullptr,*landing=nullptr;
    USceneComponent *postmark=nullptr,*envelope=nullptr,*fins[2] {};
    USceneComponent *swallow=nullptr,*folds[2] {},*feathers[7] {};
    USceneComponent *bursts[8] {}, *traces[24] {}, *launch=nullptr;
    UMaterialInstanceDynamic *charges[3] {}, *keys[3] {};
    double turn[3] {};
    double lastTouch = 100;
    double boom = 1;
    double fireworks = 0;
    double launchTime = 1;
    int lastPad = -1;
    double align = 0;
    FVector aim = FVector::ZeroVector;
    FVector previousLocation = FVector::ZeroVector;
    FVector tipFrom[2] {};
    bool streaming = false;
    bool resetView = true;
    bool wasShowing = false;
    bool wasInDial = false;
    int32 trailNext = 0;
    double trailTime = 0;
    int savedBits = -1;
    int burstNext = 0;
    double ages[8] {};

    void lighting();
    void illuminate(bool night,int sector);
    void horizon();
    void skyline();
    static int spurGate(int id,int side);
    void plate(int id);
    void instruments();
    void postalSeal();
    void paperBird();
    void armillary(FVector centre, double scale, int area, bool final);
    void spin(USceneComponent* item, double speed, FVector axis=FVector::UpVector);
    void effects(const Journey& run, double seconds, double dt);
    void view(const Journey& s, double seconds, double dt,
              bool showcase, bool steady, double turnInput, double riseInput, bool centre);
};

void maple(Model& m, FRandomStream& dice, FVector base, double height, int area);
void floatingRock(Model& m, FRandomStream& dice, FVector centre,
                  double radius, double drop, int count=13);
void pennant(Model& m, FVector position, double size, double angle, int area);
void astrolabe(Model& m, FVector centre, FVector axis, double scale,
               int spokes, int area, bool inner=true);
}
