#include "MTAPlayerController.h"
#include "MTAGameMode.h"
#include "MTATypes.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Templates/Casts.h"

AMTAPlayerController::AMTAPlayerController()
{
	PrimaryActorTick.bCanEverTick = true;
	bShowMouseCursor = true;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;
}

void AMTAPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (AMTAGameMode* GM = GetWorld() ? Cast<AMTAGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
	{
		GM->ApplyInputMode();
	}
}

void AMTAPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	AMTAGameMode* GM = GetWorld() ? Cast<AMTAGameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
	if (!GM)
	{
		return;
	}

	FMTAPlayerInput In;
	float DX = 0.f, DY = 0.f;
	GetInputMouseDelta(DX, DY);

	if (GM->WantsGameplayInput())
	{
		In.LookX = DX;
		In.LookY = DY;
		const bool bW = IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::Up);
		const bool bS = IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::Down);
		const bool bD = IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right);
		const bool bA = IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Left);
		In.Forward = (bW ? 1.f : 0.f) - (bS ? 1.f : 0.f);
		In.Strafe = (bD ? 1.f : 0.f) - (bA ? 1.f : 0.f);
		In.bSprint = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
		In.bSpaceHeld = IsInputKeyDown(EKeys::SpaceBar);
		In.bMiningHeld = IsInputKeyDown(EKeys::LeftMouseButton);
		In.bJumpPressed = WasInputKeyJustPressed(EKeys::SpaceBar);
		In.bToggleFlashlight = WasInputKeyJustPressed(EKeys::F);
		In.bInteract = WasInputKeyJustPressed(EKeys::E);

		if (WasInputKeyJustPressed(EKeys::Q))
		{
			In.bCycleTool = true;
			In.CycleDir = 1;
		}
		if (WasInputKeyJustPressed(EKeys::MouseScrollUp))
		{
			In.bCycleTool = true;
			In.CycleDir = -1;
		}
		else if (WasInputKeyJustPressed(EKeys::MouseScrollDown))
		{
			In.bCycleTool = true;
			In.CycleDir = 1;
		}
		const FKey SlotKeys[6] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six };
		for (int32 I = 0; I < 6; ++I)
		{
			if (WasInputKeyJustPressed(SlotKeys[I]))
			{
				In.ToolSlot = I;
			}
		}
	}

	GM->SetFrameInput(In);

	if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::P))
	{
		GM->HandleEscape();
	}
}
