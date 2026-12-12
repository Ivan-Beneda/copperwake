#include "CopperMode.h"
#include "Voyage.h"
#include "HAL/PlatformMisc.h"

ACopperMode::ACopperMode()
{
    DefaultPawnClass = nullptr;
    PlayerControllerClass = ACopperController::StaticClass();
    HUDClass = ACopperCanvas::StaticClass();
}

void ACopperController::BeginPlay()
{
    Super::BeginPlay();
    bAutoManageActiveCameraTarget = false;
    Game=MakeShared<Wake::Voyage>();
    if (!Game->open(this))
    {
        UE_LOG(LogTemp,Error,TEXT("COPPER: could not initialize scene"));
        FPlatformMisc::RequestExitWithStatus(false,10);
    }
}

void ACopperController::EndPlay(const EEndPlayReason::Type reason)
{
    if (Game) Game->close();
    Game.Reset();
    Super::EndPlay(reason);
}

void ACopperController::PlayerTick(float dt)
{
    if (Game) Game->inject();
    Super::PlayerTick(dt);
    if (Game) Game->update(dt);
}

void ACopperCanvas::DrawHUD()
{
    Super::DrawHUD();
    auto* owner=Cast<ACopperController>(PlayerOwner);
    if (owner && owner->Game && Canvas) owner->Game->draw(*this,*Canvas);
}
