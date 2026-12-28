// Player controller that polls the keyboard and mouse directly (no input
// assets needed) and forwards one input snapshot per frame to the game mode.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MTAPlayerController.generated.h"

UCLASS()
class AMTAPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMTAPlayerController();

	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;
};
