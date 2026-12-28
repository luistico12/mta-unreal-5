// Plain shared types between gameplay, controller, storage and Slate UI.
#pragma once

#include "CoreMinimal.h"
#include "Core/MTAData.h"

enum class EMTAMode : uint8
{
	Menu,
	Playing,
	Inside,
	Respawning,
	Sleeping,
	Wormhole,
	Won,
	Failed
};

enum class EMTASpot : uint8
{
	None,
	LanderExit,
	Trade,
	Warehouse,
	Workshop,
	Suit,
	Shipyard,
	Bed
};

enum class EMTAOverlay : uint8
{
	None,
	MainMenu,
	Slots,
	NewGame,
	Custom,
	Credits,
	Settings,
	Pause,
	Trade,
	Warehouse,
	Workshop,
	Suit,
	Shipyard,
	Win,
	Fail,
	Sleep,
	Respawn,
	Wormhole
};

// Input snapshot for one frame, filled by AMTAPlayerController::PlayerTick and
// consumed by AMTAGameMode::Tick / AMTAPawn::TickPawn.
struct FMTAPlayerInput
{
	float Forward = 0.f;
	float Strafe = 0.f;
	float LookX = 0.f;
	float LookY = 0.f;
	bool bSprint = false;
	bool bJumpPressed = false;
	bool bSpaceHeld = false;
	bool bMiningHeld = false;
	bool bToggleFlashlight = false;
	bool bCycleTool = false;
	int32 CycleDir = 0;
	int32 ToolSlot = -1;
	bool bInteract = false;
};

// View model of one upgrade row for the Slate terminals.
struct FUpgradeRowView
{
	FString Name;
	FString Desc;
	FString NowText;
	FString NextText;
	FString CostText;
	FString Requirement;
	FString ButtonText;
	int32 Level = 0;
	int32 Max = 0;
	bool bVisible = false;
	bool bUnlocked = false;
	bool bMaxed = false;
	bool bAffordable = false;
};
