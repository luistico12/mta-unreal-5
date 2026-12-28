// Game mode of Mine the Asteroids UE5. It owns the whole game flow: menu and
// save slots, the run state (ported 1:1 from the browser game), station
// terminals, ship guns, sleep/day cycle, oxygen respawn, win/fail overlays and
// the wormhole jump to the next asteroid.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/MTAData.h"
#include "Core/MTASim.h"
#include "MTATypes.h"
#include "MTAAudio.h"
#include "MTAGameMode.generated.h"

class AMTAPawn;
class AMTAAsteroid;
class AMTASpaceBackdrop;
class AMTAStation;
class AMTAStationInterior;
class AMTAPlayerController;
class FMTAGameUI;
class USoundWaveProcedural;
struct FMTASlotInfo;

struct FMTACustomSetup
{
	bool bDeadlineOn = true;
	int32 DaysIdx = 3;  // 120 days
	int32 SizeIdx = 5;  // 5,000,000 m3
	int32 DiffIdx = 1;  // Normal
};

UCLASS()
class AMTAGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMTAGameMode();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;

	// ------------------------------------------------------------------ input
	void ApplyInputMode();
	bool WantsGameplayInput() const;
	bool WantsCursor() const;
	bool ShouldShowHud() const;
	void SetFrameInput(const FMTAPlayerInput& In) { FrameInput = In; }
	void HandleEscape();

	// ---------------------------------------------------------------- queries
	EMTAMode GetMode() const { return Mode; }
	const mta::FState& GetStateRef() const { return State; }
	const mta::FSettings& GetSettingsRef() const { return Settings; }
	mta::FLevelStats GetStatsNow() const { return mta::GetStats(State); }
	FClock GetClockNow() const { return mta::RunClock(State); }
	int32 GetDayNow() const { return mta::RunClock(State).Day; }
	int32 GetTotalNow() const { return mta::RunTotal(State); }
	FVector GetAsteroidCenterWorld() const { return FVector(0.f, 0.f, -5800.f); }
	FVector GetInteriorLocation() const { return FVector(0.f, 0.f, 20000.f); }
	FVector GetInteriorSpawnWorld() const;
	float GetTargetFov() const { return FMath::Clamp(float(Settings.Fov), 60.f, 110.f); }
	int32 GetActiveToolIndex() const { return State.ToolIndex; }
	const FString& GetPromptText() const { return PromptText; }
	bool IsInsideNow() const { return Mode == EMTAMode::Inside; }
	float GetModeProgress() const;
	int32 GetSleepFromDay() const { return SleepFromDay; }
	int32 GetSleepToDay() const { return SleepToDay; }
	double GetRespawnLostKg() const { return RespawnLostKg; }
	double GetRespawnFrac() const { return RespawnFrac; }
	AMTAPawn* GetMTAPawn() const { return Pawn; }
	AMTAAsteroid* GetAsteroidActor() const { return AsteroidActor; }
	mta::Terrain* GetTerrainMutable();
	FString BuildBoardText() const;
	FString FormatSlotLine(const FMTASlotInfo& Info, bool bSecondLine) const;

	// ------------------------------------------------------------------- pawn
	bool CanMine(int32 ToolIndex) const;
	void OnCargoFull();
	void OnOxygenEmpty();
	void OnPlayerDug(const mta::FDigResult& Result, int32 ToolIndex, const FVector& HitWorld);
	mta::FDigResult DigTerrain(const mta::Vec3& Point, double RadiusM, double DepthM);
	bool SelectTool(int32 Index);
	void OnToolDenied(int32 Index);
	void PlaySfx(MTAAudio::ESfx Sound, float Pitch = 1.f);
	void PlayUiClick();
	void PlayUiOpen();
	void PlayUiClose();
	void PlayUiDeny();
	void AddToast(const FString& Text, const FLinearColor& Color);

	// ------------------------------------------------------------------- menu
	int32 GetLastSlot() const { return LastSlot; }
	bool HasLastSave() const;
	void MenuContinue();
	void MenuOpenSlots();
	void MenuOpenNewGame();
	void MenuOpenCredits();
	void MenuOpenSettings();
	void MenuQuit();
	void BackToMainMenu();
	bool GetSlotInfo(int32 Slot, FMTASlotInfo& OutInfo) const;
	void SlotsPick(int32 Slot);
	void OpenNewGameForSlot(int32 Slot);
	void SlotsNewGame();
	void DeleteSlot(int32 Slot);

	// -------------------------------------------------------------- new game
	int32 GetNewSlot() const { return NewSlot; }
	void NewGameSelectSlot(int32 Slot);
	void NewGameStartStandard();
	void NewGameOpenCustom();

	// ----------------------------------------------------------------- custom
	const FMTACustomSetup& GetCustomSetup() const { return CustomSetup; }
	void AdjustCustom(int32 Row, int32 Dir);
	FString GetCustomValue(int32 Row) const;
	FString GetCustomHint(int32 Row) const;
	void CustomStart();
	void CustomBack();

	// --------------------------------------------------------------- settings
	void CloseSettings();
	FString GetSettingLabel(int32 Tab, int32 Row) const;
	FString GetSettingValue(int32 Tab, int32 Row) const;
	void ChangeSetting(int32 Tab, int32 Row, int32 Dir);
	void ResetSettings();

	// ------------------------------------------------------------------ pause
	void PauseResume();
	void PauseOpenSettings();
	void PauseSaveToMenu();

	// --------------------------------------------------------------- station
	void SwitchStation(EMTAOverlay NewOverlay);
	void CloseStation();
	void GetVisibleUpgradeIndices(mta::EUpgradeCategory Category, TArray<int32>& Out) const;
	bool GetUpgradeRow(int32 UpgradeIndex, FUpgradeRowView& Out) const;
	void BuyUpgradeIndex(int32 UpgradeIndex);
	void SellAll();
	void SellShipLot(int32 ItemIndex);

	// ------------------------------------------------------------- win / fail
	void WinNext();
	void WinToMenu();
	void FailRetry();
	void FailToMenu();
	bool CanFailRetry() const;

private:
	void EnsureWorld(APlayerController* PC);
	void RefreshLastSlot();
	void SaveSettingsFile();
	bool SaveGame(bool bForce);
	void ResetRunTransient(bool bResetTimers);
	void BeginRun(bool bHasSavedTerrain, const FString& TerrainData);
	bool LoadSlot(int32 Slot);
	void StartNewRun(int32 Slot, bool bCustom);
	void GoToMenu(bool bSave);
	void EnterMainMenu();
	void ApplySettings();
	void OpenPause();
	void EnterStation();
	void LeaveStation();
	void OpenStation(EMTASpot Spot);
	void HandleInteract();
	void UpdateInteraction();
	void ActionSleep();
	void WakeUp();
	void OnAsteroidComplete();
	void ApplyNextAsteroidMid();
	void ContractFailed();
	void UpdateShipGuns(float DeltaSeconds);
	void TickToastTimers(float DeltaSeconds);

	UPROPERTY()
	TObjectPtr<AMTAPawn> Pawn;

	UPROPERTY()
	TObjectPtr<AMTAAsteroid> AsteroidActor;

	UPROPERTY()
	TObjectPtr<AMTASpaceBackdrop> BackdropActor;

	UPROPERTY()
	TObjectPtr<AMTAStation> StationActor;

	UPROPERTY()
	TObjectPtr<AMTAStationInterior> InteriorActor;

	UPROPERTY()
	TArray<TObjectPtr<USoundWaveProcedural>> SoundPool;

	mta::FState State;
	mta::FSettings Settings;
	mta::FSimRuntime SimRuntime;
	FMTAPlayerInput FrameInput;

	EMTAMode Mode = EMTAMode::Menu;
	EMTAOverlay Overlay = EMTAOverlay::MainMenu;
	EMTAOverlay SettingsReturn = EMTAOverlay::MainMenu;
	EMTASpot CurrentSpot = EMTASpot::None;
	FMTACustomSetup CustomSetup;
	FString PromptText;
	FString LastBoardText;

	int32 LastSlot = -1;
	int32 ActiveSlot = 0;
	int32 NewSlot = 0;
	bool bWorldBuilt = false;

	float WorldTime = 0.f;
	float AutosaveTimer = 0.f;
	float ModeTimer = 0.f;
	float ModeDuration = 3.4f;
	bool bRespawnDone = false;
	bool bWormholeMid = false;

	double RespawnLostKg = 0.0;
	double RespawnFrac = 0.5;
	int32 SleepFromDay = 1;
	int32 SleepToDay = 2;

	float ShipTimers[mta::GunCount] = {};
	int32 ShipMount[mta::GunCount] = {};
	int32 GunAttempt = 0;
	float CargoFullCooldown = 0.f;
	int32 PendingOre[mta::ItemCount] = {};
	float OreToastTimer = 0.f;
	int32 PendingShip[mta::ItemCount] = {};
	float ShipToastTimer = 0.f;

	FMTAGameUI* UI = nullptr;
};
