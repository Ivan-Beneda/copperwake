#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "CopperMode.generated.h"

namespace Wake { class Voyage; }

UCLASS()
class ACopperMode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    ACopperMode();
};

UCLASS()
class ACopperController final : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type reason) override;
    virtual void PlayerTick(float dt) override;
    TSharedPtr<Wake::Voyage> Game;
};

UCLASS()
class ACopperCanvas final : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
