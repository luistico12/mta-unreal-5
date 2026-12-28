#include "MTAGameMode.h"
#include "MTAPlayerController.h"
#include "MTAPawn.h"
#include "MTAAsteroid.h"
#include "MTASpaceBackdrop.h"
#include "MTAStation.h"
#include "MTAStationInterior.h"
#include "MTAVisuals.h"
#include "MTAStorage.h"
#include "MTATypes.h"
#include "Core/MTATerrain.h"
#include "UI/MTAGameUI.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"

namespace
{
	FLinearColor ColGood() { return FLinearColor(0.55f, 0.95f, 0.68f, 1.f); }
	FLinearColor ColWarn() { return FLinearColor(1.0f, 0.72f, 0.35f, 1.f); }
	FLinearColor ColInfo() { return FLinearColor(0.86f, 0.93f, 1.0f, 1.f); }

	bool IsStationOverlay(EMTAOverlay O)
	{
		return O == EMTAOverlay::Trade || O == EMTAOverlay::Warehouse || O == EMTAOverlay::Workshop
			|| O == EMTAOverlay::Suit || O == EMTAOverlay::Shipyard;
	}

	FString U8(const char* S)
	{
		return FString(UTF8_TO_TCHAR(S));
	}

	FString U8(const std::string& S)
	{
		return FString(UTF8_TO_TCHAR(S.c_str()));
	}
}

AMTAGameMode::AMTAGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PlayerControllerClass = AMTAPlayerController::StaticClass();
	DefaultPawnClass = nullptr;
	HUDClass = nullptr;
}

// ===========================================================================
// Lifecycle
// ===========================================================================
void AMTAGameMode::BeginPlay()
{
	Super::BeginPlay();

	MTASave::LoadSettings(Settings, LastSlot);
	Settings = mta::SanitizedSettings(Settings);
	RefreshLastSlot();

	State = mta::NewState();
	State.Slot = 0;

	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	EnsureWorld(PC);

	if (AsteroidActor)
	{
		AsteroidActor->ResetAsteroid(0, FString(), false);
	}
	if (StationActor)
	{
		StationActor->SetGunLevels(GetStatsNow());
	}

	ApplySettings();

	UGameViewportClient* VP = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!VP && GEngine)
	{
		VP = GEngine->GameViewport;
	}
	if (VP)
	{
		UI = new FMTAGameUI();
		UI->Initialize(this, VP);
	}

	EnterMainMenu();
}

void AMTAGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UI)
	{
		UI->Shutdown();
		delete UI;
		UI = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void AMTAGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	EnsureWorld(NewPlayer);
	if (UI)
	{
		ApplyInputMode();
	}
}

void AMTAGameMode::EnsureWorld(APlayerController* PC)
{
	UWorld* W = GetWorld();
	if (!W)
	{
		return;
	}
	if (!bWorldBuilt)
	{
		bWorldBuilt = true;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		BackdropActor = W->SpawnActor<AMTASpaceBackdrop>(AMTASpaceBackdrop::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
		AsteroidActor = W->SpawnActor<AMTAAsteroid>(AMTAAsteroid::StaticClass(), FVector(0.f, 0.f, -5800.f), FRotator::ZeroRotator, Params);
		StationActor = W->SpawnActor<AMTAStation>(AMTAStation::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
		InteriorActor = W->SpawnActor<AMTAStationInterior>(AMTAStationInterior::StaticClass(), FVector(0.f, 0.f, 20000.f), FRotator::ZeroRotator, Params);

		if (BackdropActor)
		{
			BackdropActor->InitializeBackdrop();
		}
		if (AsteroidActor)
		{
			AsteroidActor->InitializeAsteroid();
			AsteroidActor->ResetAsteroid(0, FString(), false);
		}
		if (StationActor)
		{
			StationActor->InitializeStation();
			StationActor->SetGunLevels(GetStatsNow());
		}
		if (InteriorActor)
		{
			InteriorActor->InitializeInterior();
		}

		Pawn = W->SpawnActor<AMTAPawn>(AMTAPawn::StaticClass(), FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
		if (Pawn)
		{
			Pawn->InitializePawn(this);
			Pawn->EnterMenuMode();
		}
	}

	if (PC && Pawn && PC->GetPawn() != Pawn)
	{
		PC->Possess(Pawn);
	}
}

void AMTAGameMode::EnterMainMenu()
{
	Mode = EMTAMode::Menu;
	Overlay = EMTAOverlay::MainMenu;
	ModeTimer = 0.f;
	PromptText.Reset();
	CurrentSpot = EMTASpot::None;
	if (Pawn)
	{
		Pawn->EnterMenuMode();
		Pawn->UpdateMenuCamera(WorldTime);
	}
	if (UI)
	{
		UI->SetOverlay(EMTAOverlay::MainMenu);
	}
	ApplyInputMode();
}

// ===========================================================================
// Input mode
// ===========================================================================
bool AMTAGameMode::WantsGameplayInput() const
{
	return (Mode == EMTAMode::Playing || Mode == EMTAMode::Inside) && Overlay == EMTAOverlay::None;
}

bool AMTAGameMode::WantsCursor() const
{
	if (Overlay == EMTAOverlay::None || Overlay == EMTAOverlay::Respawn || Overlay == EMTAOverlay::Sleep || Overlay == EMTAOverlay::Wormhole)
	{
		return false;
	}
	return true;
}

bool AMTAGameMode::ShouldShowHud() const
{
	return (Mode == EMTAMode::Playing || Mode == EMTAMode::Inside)
		&& (Overlay == EMTAOverlay::None || Overlay == EMTAOverlay::Pause || Overlay == EMTAOverlay::Settings);
}

void AMTAGameMode::ApplyInputMode()
{
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return;
	}
	if (WantsCursor())
	{
		PC->bShowMouseCursor = true;
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(InputMode);
	}
	else
	{
		PC->bShowMouseCursor = false;
		FInputModeGameOnly InputMode;
		PC->SetInputMode(InputMode);
	}
}

void AMTAGameMode::HandleEscape()
{
	if (Overlay == EMTAOverlay::Settings)
	{
		CloseSettings();
		return;
	}
	if (Mode == EMTAMode::Menu)
	{
		if (Overlay != EMTAOverlay::MainMenu)
		{
			PlayUiClose();
			Overlay = EMTAOverlay::MainMenu;
			if (UI) UI->SetOverlay(Overlay);
			ApplyInputMode();
		}
		return;
	}
	if (Mode == EMTAMode::Playing || Mode == EMTAMode::Inside)
	{
		if (Overlay == EMTAOverlay::None)
		{
			OpenPause();
		}
		else if (Overlay == EMTAOverlay::Pause)
		{
			PauseResume();
		}
		else if (IsStationOverlay(Overlay))
		{
			CloseStation();
		}
	}
}

// ===========================================================================
// Small helpers
// ===========================================================================
FVector AMTAGameMode::GetInteriorSpawnWorld() const
{
	if (InteriorActor)
	{
		return InteriorActor->GetSpawnWorld();
	}
	return FVector(0.f, -400.f, 20000.f);
}

mta::Terrain* AMTAGameMode::GetTerrainMutable()
{
	return AsteroidActor ? &AsteroidActor->GetTerrainMutable() : nullptr;
}

float AMTAGameMode::GetModeProgress() const
{
	if (Mode == EMTAMode::Sleeping || Mode == EMTAMode::Respawning || Mode == EMTAMode::Wormhole)
	{
		return FMath::Clamp(ModeTimer / FMath::Max(0.01f, ModeDuration), 0.f, 1.f);
	}
	return 0.f;
}

FString AMTAGameMode::BuildBoardText() const
{
	const FClock C = mta::RunClock(State);
	const int32 Total = mta::RunTotal(State);
	const double Remaining = FMath::Max(0.0, double(Total) - State.Progress);
	FString Head;
	if (C.ImpactIn)
	{
		Head = FString::Printf(TEXT("%s IN %d TAGEN"), mta::RunIsImpact(State) ? TEXT("EINSCHLAG") : TEXT("VERTRAG"), *C.ImpactIn);
	}
	else
	{
		Head = TEXT("OHNE DEADLINE");
	}
	return FString::Printf(TEXT("TAG %d  -  %s  -  REST %s m3  -  %s cr"), C.Day, *Head, *MTAFmt::Int(Remaining), *MTAFmt::Int(State.Credits));
}

FString AMTAGameMode::FormatSlotLine(const FMTASlotInfo& Info, bool bSecondLine) const
{
	if (!bSecondLine)
	{
		return FString::Printf(TEXT("Tag %d  -  Asteroid %d%s  -  %s cr  -  %d %% Fortschritt"),
			Info.Day, Info.AsteroidLevel + 1,
			Info.bImpactEarth ? TEXT(" (Einschlag)") : TEXT(""),
			*MTAFmt::Int(Info.Credits),
			FMath::Clamp(FMath::RoundToInt(Info.Total > 0.0 ? float(Info.Progress / Info.Total) * 100.f : 0.f), 0, 100));
	}
	FString Deadline;
	if (Info.ImpactIn >= 0)
	{
		Deadline = FString::Printf(TEXT("%d Tage uebrig"), Info.ImpactIn);
	}
	else
	{
		Deadline = TEXT("ohne Deadline");
	}
	return FString::Printf(TEXT("%s m3  -  %s  -  %s"), *MTAFmt::Int(Info.Progress), *Deadline, *MTAFmt::Date(Info.SavedAt));
}

void AMTAGameMode::PlaySfx(MTAAudio::ESfx Sound, float Pitch)
{
	const float Master = FMath::Clamp(Settings.Volume / 100.f, 0.f, 1.f);
	if (!Settings.bSfx || Master <= 0.f)
	{
		return;
	}
	MTAAudio::PlaySfx(this, SoundPool, Sound, Master, Pitch);
}

void AMTAGameMode::PlayUiClick() { PlaySfx(MTAAudio::ESfx::Click, 1.f); }
void AMTAGameMode::PlayUiOpen() { PlaySfx(MTAAudio::ESfx::Open, 1.f); }
void AMTAGameMode::PlayUiClose() { PlaySfx(MTAAudio::ESfx::Close, 1.f); }
void AMTAGameMode::PlayUiDeny() { PlaySfx(MTAAudio::ESfx::Deny, 1.f); }

void AMTAGameMode::AddToast(const FString& Text, const FLinearColor& Color)
{
	if (UI)
	{
		UI->AddToast(Text, Color);
	}
}

// ===========================================================================
// Save / load / settings
// ===========================================================================
void AMTAGameMode::RefreshLastSlot()
{
	int32 BestSlot = -1;
	int64 BestTime = 0;
	for (int32 S = 0; S < mta::SaveSlots; ++S)
	{
		FMTASlotInfo Info;
		if (MTASave::GetSlotInfo(S, Info) && Info.bValid)
		{
			if (BestSlot < 0 || Info.SavedAt > BestTime)
			{
				BestSlot = S;
				BestTime = Info.SavedAt;
			}
		}
	}
	LastSlot = BestSlot;
}

bool AMTAGameMode::HasLastSave() const
{
	FMTASlotInfo Info;
	if (LastSlot >= 0 && MTASave::GetSlotInfo(LastSlot, Info) && Info.bValid)
	{
		return true;
	}
	for (int32 S = 0; S < mta::SaveSlots; ++S)
	{
		if (MTASave::GetSlotInfo(S, Info) && Info.bValid)
		{
			return true;
		}
	}
	return false;
}

bool AMTAGameMode::GetSlotInfo(int32 Slot, FMTASlotInfo& OutInfo) const
{
	return MTASave::GetSlotInfo(Slot, OutInfo);
}

void AMTAGameMode::SaveSettingsFile()
{
	MTASave::SaveSettings(Settings, LastSlot);
}

bool AMTAGameMode::SaveGame(bool bForce)
{
	(void)bForce;
	if (Mode == EMTAMode::Failed || Mode == EMTAMode::Menu || Mode == EMTAMode::Won)
	{
		return false;
	}
	if (ActiveSlot < 0 || ActiveSlot >= mta::SaveSlots)
	{
		return false;
	}
	const FString Terrain = AsteroidActor ? AsteroidActor->SerializeTerrain() : FString();
	if (!MTASave::SaveRun(ActiveSlot, State, Terrain))
	{
		return false;
	}
	LastSlot = ActiveSlot;
	SaveSettingsFile();
	return true;
}

void AMTAGameMode::ResetRunTransient(bool bResetTimers)
{
	SimRuntime = mta::FSimRuntime{};
	CargoFullCooldown = 0.f;
	OreToastTimer = 0.f;
	ShipToastTimer = 0.f;
	GunAttempt = 0;
	for (int32 I = 0; I < mta::ItemCount; ++I)
	{
		PendingOre[I] = 0;
		PendingShip[I] = 0;
	}
	for (int32 G = 0; G < mta::GunCount; ++G)
	{
		ShipMount[G] = 0;
		ShipTimers[G] = bResetTimers ? (0.8f + 0.27f * float(G) + FMath::FRand() * 1.9f) : 1.0f;
	}
	AutosaveTimer = 0.f;
}

void AMTAGameMode::ApplySettings()
{
	UWorld* W = GetWorld();
	if (W && GEngine)
	{
		GEngine->Exec(W, *FString::Printf(TEXT("r.ScreenPercentage %d"), Settings.RenderScale));
		GEngine->Exec(W, *FString::Printf(TEXT("t.MaxFPS %d"), Settings.FpsLimit));
		GEngine->Exec(W, *FString::Printf(TEXT("sg.ShadowQuality %d"), Settings.Quality));
		GEngine->Exec(W, *FString::Printf(TEXT("sg.AntiAliasingQuality %d"), Settings.Quality));
		GEngine->Exec(W, *FString::Printf(TEXT("sg.PostProcessQuality %d"), Settings.Quality));
		GEngine->Exec(W, *FString::Printf(TEXT("sg.EffectsQuality %d"), Settings.Quality));
		GEngine->Exec(W, *FString::Printf(TEXT("sg.ViewDistanceQuality %d"), Settings.Quality));
	}
	if (Pawn && (Mode == EMTAMode::Playing || Mode == EMTAMode::Inside || Mode == EMTAMode::Respawning))
	{
		Pawn->SetFov(GetTargetFov());
	}
}

void AMTAGameMode::BeginRun(bool bHasSavedTerrain, const FString& TerrainData)
{
	Mode = EMTAMode::Playing;
	Overlay = EMTAOverlay::None;
	ModeTimer = 0.f;
	bRespawnDone = false;
	bWormholeMid = false;
	CurrentSpot = EMTASpot::None;
	PromptText.Reset();
	LastBoardText.Reset();
	ResetRunTransient(true);

	if (AsteroidActor)
	{
		AsteroidActor->ResetAsteroid(State.AsteroidLevel, TerrainData, bHasSavedTerrain);
		mta::Terrain& T = AsteroidActor->GetTerrainMutable();
		mta::SyncProgressFromDug(State, T.DugVolume(), T.DiggableVolume());
	}
	if (StationActor)
	{
		StationActor->SetGunLevels(GetStatsNow());
	}
	const mta::FLevelStats S = GetStatsNow();
	if (Pawn)
	{
		Pawn->RespawnOnAsteroid(true);
		Pawn->SyncToolFromState();
		Pawn->SetOxygen(float(S.O2Max));
		Pawn->SetJetFuel(float(S.JetFuelMax));
		Pawn->SetFov(GetTargetFov());
	}
	SaveSettingsFile();
	if (UI)
	{
		UI->SetOverlay(EMTAOverlay::None);
	}
	ApplyInputMode();

	const FClock Clock = mta::RunClock(State);
	const int32 Total = mta::RunTotal(State);
	if (State.Progress >= double(Total) - 0.5)
	{
		OnAsteroidComplete();
		return;
	}
	if (Clock.ImpactIn && *Clock.ImpactIn <= 0)
	{
		ContractFailed();
		return;
	}
	SaveGame(true);
	AddToast(TEXT("Willkommen auf Asteroid 2037 XK"), ColGood());
	AddToast(TEXT("Grabe Gestein und Erz ab. Mit E an der Lander-Luke fliegst du zur Raumstation NA-1."), ColInfo());
}

bool AMTAGameMode::LoadSlot(int32 Slot)
{
	mta::FState Loaded;
	FString TerrainData;
	if (!MTASave::LoadRun(Slot, Loaded, TerrainData))
	{
		return false;
	}
	State = Loaded;
	State.Slot = Slot;
	ActiveSlot = Slot;
	LastSlot = Slot;
	BeginRun(true, TerrainData);
	return true;
}

void AMTAGameMode::StartNewRun(int32 Slot, bool bCustom)
{
	State = mta::NewState();
	State.Slot = FMath::Clamp(Slot, 0, mta::SaveSlots - 1);
	if (bCustom)
	{
		const int32 DayPresets[6] = { 30, 60, 90, 120, 180, 365 };
		const int32 SizePresets[8] = { 100000, 250000, 500000, 1000000, 2500000, 5000000, 10000000, 25000000 };
		const auto& Diffs = mta::Difficulties();
		mta::FCustomRules Rules;
		Rules.bDeadlineOn = CustomSetup.bDeadlineOn;
		Rules.Days = DayPresets[FMath::Clamp(CustomSetup.DaysIdx, 0, 5)];
		Rules.SizeM3 = SizePresets[FMath::Clamp(CustomSetup.SizeIdx, 0, 7)];
		Rules.Difficulty = Diffs[FMath::Clamp(CustomSetup.DiffIdx, 0, 3)].Id;
		State.Custom = Rules;
	}
	ActiveSlot = State.Slot;
	LastSlot = ActiveSlot;
	PlayUiClick();
	BeginRun(false, FString());
}

void AMTAGameMode::GoToMenu(bool bSave)
{
	if (bSave && Mode != EMTAMode::Failed && Mode != EMTAMode::Won && Mode != EMTAMode::Menu)
	{
		SaveGame(true);
	}
	Mode = EMTAMode::Menu;
	Overlay = EMTAOverlay::MainMenu;
	ModeTimer = 0.f;
	PromptText.Reset();
	CurrentSpot = EMTASpot::None;
	RefreshLastSlot();
	SaveSettingsFile();
	if (Pawn)
	{
		Pawn->EnterMenuMode();
		Pawn->UpdateMenuCamera(WorldTime);
	}
	if (UI)
	{
		UI->SetOverlay(EMTAOverlay::MainMenu);
	}
	ApplyInputMode();
}

// ===========================================================================
// Menu flow
// ===========================================================================
void AMTAGameMode::MenuContinue()
{
	PlayUiClick();
	RefreshLastSlot();
	if (LastSlot >= 0 && LoadSlot(LastSlot))
	{
		return;
	}
	AddToast(TEXT("Kein gueltiger Spielstand gefunden - starte ein neues Spiel."), ColWarn());
	MenuOpenSlots();
}

void AMTAGameMode::MenuOpenSlots()
{
	PlayUiClick();
	Overlay = EMTAOverlay::Slots;
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

void AMTAGameMode::MenuOpenNewGame()
{
	PlayUiClick();
	NewSlot = 0;
	for (int32 S = 0; S < mta::SaveSlots; ++S)
	{
		FMTASlotInfo Info;
		if (!(MTASave::GetSlotInfo(S, Info) && Info.bValid))
		{
			NewSlot = S;
			break;
		}
		if (S == mta::SaveSlots - 1)
		{
			NewSlot = LastSlot >= 0 ? LastSlot : 0;
		}
	}
	Overlay = EMTAOverlay::NewGame;
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

void AMTAGameMode::MenuOpenCredits()
{
	PlayUiClick();
	Overlay = EMTAOverlay::Credits;
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

void AMTAGameMode::MenuOpenSettings()
{
	PlayUiClick();
	SettingsReturn = EMTAOverlay::MainMenu;
	Overlay = EMTAOverlay::Settings;
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

void AMTAGameMode::MenuQuit()
{
	PlayUiClick();
	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		PC->ConsoleCommand(TEXT("quit"));
	}
}

void AMTAGameMode::BackToMainMenu()
{
	PlayUiClose();
	Overlay = EMTAOverlay::MainMenu;
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

void AMTAGameMode::SlotsPick(int32 Slot)
{
	if (Slot < 0 || Slot >= mta::SaveSlots)
	{
		return;
	}
	FMTASlotInfo Info;
	if (MTASave::GetSlotInfo(Slot, Info) && Info.bValid)
	{
		PlayUiClick();
		if (!LoadSlot(Slot))
		{
			AddToast(TEXT("Spielstand konnte nicht geladen werden."), ColWarn());
			PlayUiDeny();
		}
	}
	else
	{
		OpenNewGameForSlot(Slot);
	}
}

void AMTAGameMode::OpenNewGameForSlot(int32 Slot)
{
	PlayUiClick();
	NewSlot = FMath::Clamp(Slot, 0, mta::SaveSlots - 1);
	Overlay = EMTAOverlay::NewGame;
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

void AMTAGameMode::SlotsNewGame()
{
	MenuOpenNewGame();
}

void AMTAGameMode::DeleteSlot(int32 Slot)
{
	if (Slot < 0 || Slot >= mta::SaveSlots)
	{
		return;
	}
	MTASave::DeleteSlot(Slot);
	RefreshLastSlot();
	SaveSettingsFile();
	PlayUiClick();
	if (UI)
	{
		UI->RequestRebuild();
	}
}

// ===========================================================================
// New game + custom rules
// ===========================================================================
void AMTAGameMode::NewGameSelectSlot(int32 Slot)
{
	NewSlot = FMath::Clamp(Slot, 0, mta::SaveSlots - 1);
}

void AMTAGameMode::NewGameStartStandard()
{
	StartNewRun(NewSlot, false);
}

void AMTAGameMode::NewGameOpenCustom()
{
	PlayUiClick();
	CustomSetup = FMTACustomSetup();
	Overlay = EMTAOverlay::Custom;
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

void AMTAGameMode::AdjustCustom(int32 Row, int32 Dir)
{
	const int32 Step = Dir >= 0 ? 1 : -1;
	switch (Row)
	{
	case 0: CustomSetup.bDeadlineOn = !CustomSetup.bDeadlineOn; break;
	case 1: CustomSetup.DaysIdx = (CustomSetup.DaysIdx + Step + 6) % 6; break;
	case 2: CustomSetup.SizeIdx = (CustomSetup.SizeIdx + Step + 8) % 8; break;
	case 3: CustomSetup.DiffIdx = (CustomSetup.DiffIdx + Step + 4) % 4; break;
	default: break;
	}
	PlayUiClick();
}

FString AMTAGameMode::GetCustomValue(int32 Row) const
{
	const int32 DayPresets[6] = { 30, 60, 90, 120, 180, 365 };
	const int32 SizePresets[8] = { 100000, 250000, 500000, 1000000, 2500000, 5000000, 10000000, 25000000 };
	const auto& Diffs = mta::Difficulties();
	switch (Row)
	{
	case 0: return CustomSetup.bDeadlineOn ? TEXT("An") : TEXT("Aus");
	case 1: return FString::Printf(TEXT("%d Tage"), DayPresets[FMath::Clamp(CustomSetup.DaysIdx, 0, 5)]);
	case 2: return FString::Printf(TEXT("%s m3"), *MTAFmt::Int(double(SizePresets[FMath::Clamp(CustomSetup.SizeIdx, 0, 7)])));
	case 3: return FString(UTF8_TO_TCHAR(Diffs[FMath::Clamp(CustomSetup.DiffIdx, 0, 3)].Name));
	default: return FString();
	}
}

FString AMTAGameMode::GetCustomHint(int32 Row) const
{
	const auto& Diffs = mta::Difficulties();
	switch (Row)
	{
	case 0:
		return CustomSetup.bDeadlineOn
			? TEXT("Einschlag bei Asteroid 1, danach Vertragslaufzeit.")
			: TEXT("Ohne Deadline - du hast alle Zeit der Welt.");
	case 1:
		return CustomSetup.bDeadlineOn
			? TEXT("Tage bis zum Einschlag bzw. Vertragsende.")
			: TEXT("Bei ausgeschalteter Deadline ohne Wirkung.");
	case 2:
		return TEXT("Menge an Gestein, die du abbauen musst.");
	case 3:
		return FString(UTF8_TO_TCHAR(Diffs[FMath::Clamp(CustomSetup.DiffIdx, 0, 3)].Desc));
	default:
		return FString();
	}
}

void AMTAGameMode::CustomStart()
{
	StartNewRun(NewSlot, true);
}

void AMTAGameMode::CustomBack()
{
	PlayUiClose();
	Overlay = EMTAOverlay::NewGame;
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

// ===========================================================================
// Settings
// ===========================================================================
FString AMTAGameMode::GetSettingLabel(int32 Tab, int32 Row) const
{
	switch (Tab)
	{
	case 0:
		switch (Row)
		{
		case 0: return TEXT("Grafikqualitaet");
		case 1: return TEXT("Renderaufloesung");
		case 2: return TEXT("Sichtfeld");
		case 3: return TEXT("FPS-Limit");
		case 4: return TEXT("Bildschirm-Erschuetterung");
		default: break;
		}
		break;
	case 1:
		switch (Row)
		{
		case 0: return TEXT("Gesamtlautstaerke");
		case 1: return TEXT("Soundeffekte");
		default: break;
		}
		break;
	case 2:
		switch (Row)
		{
		case 0: return TEXT("Mausempfindlichkeit");
		case 1: return TEXT("Kamera-Wippen beim Gehen");
		case 2: return TEXT("Automatisch speichern");
		default: break;
		}
		break;
	default:
		break;
	}
	return FString();
}

FString AMTAGameMode::GetSettingValue(int32 Tab, int32 Row) const
{
	const TCHAR* QualityNames[4] = { TEXT("Niedrig"), TEXT("Mittel"), TEXT("Hoch"), TEXT("Ultra") };
	switch (Tab)
	{
	case 0:
		switch (Row)
		{
		case 0: return FString(QualityNames[FMath::Clamp(Settings.Quality, 0, 3)]);
		case 1: return FString::Printf(TEXT("%d %%"), Settings.RenderScale);
		case 2: return FString::Printf(TEXT("%d Grad"), Settings.Fov);
		case 3: return Settings.FpsLimit <= 0 ? FString(TEXT("Unbegrenzt")) : FString::Printf(TEXT("%d"), Settings.FpsLimit);
		case 4: return Settings.bShake ? TEXT("An") : TEXT("Aus");
		default: break;
		}
		break;
	case 1:
		switch (Row)
		{
		case 0: return FString::Printf(TEXT("%d %%"), Settings.Volume);
		case 1: return Settings.bSfx ? TEXT("An") : TEXT("Aus");
		default: break;
		}
		break;
	case 2:
		switch (Row)
		{
		case 0: return FString::Printf(TEXT("%s x"), *MTAFmt::Num(Settings.Sensitivity, 1));
		case 1: return Settings.bBob ? TEXT("An") : TEXT("Aus");
		case 2: return Settings.bAutosave ? TEXT("An") : TEXT("Aus");
		default: break;
		}
		break;
	default:
		break;
	}
	return FString();
}

void AMTAGameMode::ChangeSetting(int32 Tab, int32 Row, int32 Dir)
{
	const int32 Step = Dir >= 0 ? 1 : -1;
	const int32 ScaleOptions[3] = { 50, 75, 100 };
	const int32 FpsOptions[5] = { 0, 30, 60, 120, 144 };
	bool bChanged = false;
	switch (Tab)
	{
	case 0:
		switch (Row)
		{
		case 0: Settings.Quality = (Settings.Quality + Step + 4) % 4; bChanged = true; break;
		case 1:
		{
			int32 Idx = 2;
			for (int32 I = 0; I < 3; ++I) { if (ScaleOptions[I] == Settings.RenderScale) Idx = I; }
			Settings.RenderScale = ScaleOptions[(Idx + Step + 3) % 3];
			bChanged = true;
			break;
		}
		case 2: Settings.Fov = FMath::Clamp(Settings.Fov + Step * 5, 60, 110); bChanged = true; break;
		case 3:
		{
			int32 Idx = 0;
			for (int32 I = 0; I < 5; ++I) { if (FpsOptions[I] == Settings.FpsLimit) Idx = I; }
			Settings.FpsLimit = FpsOptions[(Idx + Step + 5) % 5];
			bChanged = true;
			break;
		}
		case 4: Settings.bShake = !Settings.bShake; bChanged = true; break;
		default: break;
		}
		break;
	case 1:
		switch (Row)
		{
		case 0: Settings.Volume = FMath::Clamp(Settings.Volume + Step * 10, 0, 100); bChanged = true; break;
		case 1: Settings.bSfx = !Settings.bSfx; bChanged = true; break;
		default: break;
		}
		break;
	case 2:
		switch (Row)
		{
		case 0: Settings.Sensitivity = FMath::Clamp(FMath::RoundToDouble((Settings.Sensitivity + Step * 0.1) * 10.0) / 10.0, 0.4, 2.0); bChanged = true; break;
		case 1: Settings.bBob = !Settings.bBob; bChanged = true; break;
		case 2: Settings.bAutosave = !Settings.bAutosave; bChanged = true; break;
		default: break;
		}
		break;
	default:
		break;
	}
	if (bChanged)
	{
		Settings = mta::SanitizedSettings(Settings);
		ApplySettings();
		SaveSettingsFile();
		PlayUiClick();
	}
}

void AMTAGameMode::ResetSettings()
{
	Settings = mta::SanitizedSettings(mta::FSettings{});
	ApplySettings();
	SaveSettingsFile();
	PlayUiClick();
}

void AMTAGameMode::CloseSettings()
{
	PlayUiClose();
	SaveSettingsFile();
	Overlay = SettingsReturn;
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

// ===========================================================================
// Pause
// ===========================================================================
void AMTAGameMode::OpenPause()
{
	if (!((Mode == EMTAMode::Playing || Mode == EMTAMode::Inside) && Overlay == EMTAOverlay::None))
	{
		return;
	}
	Overlay = EMTAOverlay::Pause;
	PlayUiOpen();
	if (Pawn) Pawn->HideGameplayVisuals(false);
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

void AMTAGameMode::PauseResume()
{
	if ((Mode != EMTAMode::Playing && Mode != EMTAMode::Inside) || Overlay != EMTAOverlay::Pause)
	{
		return;
	}
	Overlay = EMTAOverlay::None;
	PlayUiClose();
	if (UI) UI->SetOverlay(EMTAOverlay::None);
	ApplyInputMode();
}

void AMTAGameMode::PauseOpenSettings()
{
	if (Overlay != EMTAOverlay::Pause)
	{
		return;
	}
	PlayUiClick();
	SettingsReturn = EMTAOverlay::Pause;
	Overlay = EMTAOverlay::Settings;
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

void AMTAGameMode::PauseSaveToMenu()
{
	if (Mode != EMTAMode::Playing && Mode != EMTAMode::Inside)
	{
		return;
	}
	PlayUiClick();
	GoToMenu(true);
}

// ===========================================================================
// Stations
// ===========================================================================
void AMTAGameMode::SwitchStation(EMTAOverlay NewOverlay)
{
	if (Mode != EMTAMode::Inside || !IsStationOverlay(NewOverlay))
	{
		return;
	}
	PlayUiClick();
	Overlay = NewOverlay;
	CurrentSpot = EMTASpot::None;
	PromptText.Reset();
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

void AMTAGameMode::CloseStation()
{
	if (Mode != EMTAMode::Inside || !IsStationOverlay(Overlay))
	{
		return;
	}
	PlayUiClose();
	Overlay = EMTAOverlay::None;
	if (UI) UI->SetOverlay(EMTAOverlay::None);
	ApplyInputMode();
	SaveGame(false);
}

void AMTAGameMode::OpenStation(EMTASpot Spot)
{
	if (Mode != EMTAMode::Inside || Overlay != EMTAOverlay::None)
	{
		return;
	}
	EMTAOverlay Next = EMTAOverlay::None;
	switch (Spot)
	{
	case EMTASpot::Trade: Next = EMTAOverlay::Trade; break;
	case EMTASpot::Warehouse: Next = EMTAOverlay::Warehouse; break;
	case EMTASpot::Workshop: Next = EMTAOverlay::Workshop; break;
	case EMTASpot::Suit: Next = EMTAOverlay::Suit; break;
	case EMTASpot::Shipyard: Next = EMTAOverlay::Shipyard; break;
	default: return;
	}
	Overlay = Next;
	CurrentSpot = EMTASpot::None;
	PromptText.Reset();
	PlayUiOpen();
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
	SaveGame(false);
}

void AMTAGameMode::GetVisibleUpgradeIndices(mta::EUpgradeCategory Category, TArray<int32>& Out) const
{
	Out.Reset();
	const auto& Defs = mta::Upgrades();
	for (int32 I = 0; I < int32(Defs.size()); ++I)
	{
		// Like the original station list, show every module of the category;
		// locked entries are rendered as "???" with their requirement.
		if (Defs[I].Category == Category)
		{
			Out.Add(I);
		}
	}
}

bool AMTAGameMode::GetUpgradeRow(int32 UpgradeIndex, FUpgradeRowView& Out) const
{
	const auto& Defs = mta::Upgrades();
	if (UpgradeIndex < 0 || UpgradeIndex >= int32(Defs.size()))
	{
		return false;
	}
	const mta::FUpgradeDef& Def = Defs[UpgradeIndex];
	Out = FUpgradeRowView();
	Out.Name = U8(Def.Name);
	Out.Desc = U8(Def.Desc);
	Out.Level = mta::UpgradeLevel(State, Def.Id);
	Out.Max = Def.Max;
	Out.bVisible = mta::IsVisible(Def, State);
	Out.bUnlocked = mta::IsUnlocked(Def, State);
	Out.bMaxed = Out.Level >= Out.Max;
	if (!Out.bUnlocked)
	{
		if (Def.bHasReq)
		{
			const mta::FUpgradeDef* Req = mta::FindUpgrade(Def.Req);
			const FString ReqName = Req ? U8(Req->Name) : FString(TEXT("?"));
			if (Def.ReqLevel > 1)
			{
				Out.Requirement = FString::Printf(TEXT("%s (Stufe %d) noetig"), *ReqName, Def.ReqLevel);
			}
			else
			{
				Out.Requirement = FString::Printf(TEXT("%s muss gekauft sein"), *ReqName);
			}
		}
		else if (Def.ReqTool >= 0 && Def.ReqTool < mta::ToolCount)
		{
			Out.Requirement = FString::Printf(TEXT("%s muss gekauft sein"), UTF8_TO_TCHAR(mta::Tools()[Def.ReqTool].Name));
		}
	}
	if (Out.bMaxed || !Out.bUnlocked)
	{
		Out.ButtonText = Out.bMaxed ? TEXT("MAX") : TEXT("GESPERRT");
		return true;
	}
	Out.NowText = U8(mta::UpgradeNowText(Def, Out.Level));
	Out.NextText = U8(mta::UpgradeNextText(Def, Out.Level));
	const double Cost = mta::UpgradeCost(Def, Out.Level);
	Out.bAffordable = State.Credits >= Cost;
	Out.CostText = FString::Printf(TEXT("%s cr"), *MTAFmt::Int(Cost));
	Out.ButtonText = Out.bAffordable ? TEXT("KAUFEN") : TEXT("ZU TEUER");
	return true;
}

void AMTAGameMode::BuyUpgradeIndex(int32 UpgradeIndex)
{
	const auto& Defs = mta::Upgrades();
	if (UpgradeIndex < 0 || UpgradeIndex >= int32(Defs.size()))
	{
		return;
	}
	const mta::FUpgradeDef& Def = Defs[UpgradeIndex];
	const mta::FBuyOutcome Result = mta::BuyUpgrade(State, Def.Id);
	if (Result.Fail != mta::EBuyFail::None)
	{
		PlaySfx(MTAAudio::ESfx::Deny, 1.f);
		if (Result.Fail == mta::EBuyFail::Credits)
		{
			AddToast(TEXT("Zu wenig Credits."), ColWarn());
		}
		return;
	}

	PlaySfx(MTAAudio::ESfx::Buy, 1.f);
	const mta::FLevelStats S = GetStatsNow();
	if (Result.bBoughtTool)
	{
		PlaySfx(MTAAudio::ESfx::Open, 1.f);
		const FString ToolName = (Result.ToolIndex >= 0 && Result.ToolIndex < mta::ToolCount) ? UTF8_TO_TCHAR(mta::Tools()[Result.ToolIndex].Name) : FString(TEXT("Werkzeug"));
		AddToast(FString::Printf(TEXT("Neues Werkzeug: %s - ausgeruestet (Taste %d)"), *ToolName, Result.ToolIndex + 1), ColGood());
		if (Pawn) Pawn->SyncToolFromState();
	}
	else
	{
		AddToast(FString::Printf(TEXT("%s: Stufe %d/%d installiert"), *U8(Def.Name), Result.NewLevel, Def.Max), ColGood());
	}

	if (Pawn)
	{
		if (Def.Id == mta::EUpgrade::Sauerstofftank)
		{
			Pawn->SetOxygen(FMath::Min(Pawn->GetOxygen() + 25.f, float(S.O2Max)));
		}
		if (Def.Id == mta::EUpgrade::Jetpack)
		{
			Pawn->SetJetFuel(FMath::Min(Pawn->GetJetFuel() + 25.f, float(S.JetFuelMax)));
		}
	}
	if (Def.bIsGun && StationActor)
	{
		StationActor->SetGunLevels(S);
	}
	SaveGame(false);
	if (UI) UI->RequestRebuild();
}

void AMTAGameMode::SellAll()
{
	if (Mode != EMTAMode::Inside || !IsStationOverlay(Overlay))
	{
		return;
	}
	int32 SuitPieces = 0;
	int32 ShipPieces = 0;
	for (int32 I = 0; I < mta::ItemCount; ++I)
	{
		SuitPieces += State.Cargo[I];
		ShipPieces += State.ShipCargo[I];
	}
	if (SuitPieces <= 0 && ShipPieces <= 0)
	{
		PlaySfx(MTAAudio::ESfx::Deny, 1.f);
		AddToast(TEXT("Frachtraum und Schiffslager sind leer - grabe zuerst Gestein oder Erz ab."), ColWarn());
		return;
	}
	const mta::FTradeResult R = mta::SellAll(State, &SimRuntime);
	if (!R.bAny)
	{
		PlaySfx(MTAAudio::ESfx::Deny, 1.f);
		return;
	}
	SimRuntime.ShipAcc.fill(0.0);
	for (int32 I = 0; I < mta::ItemCount; ++I)
	{
		PendingShip[I] = 0;
	}
	ShipToastTimer = 0.f;
	if (StationActor)
	{
		StationActor->LaunchTradeRocket();
	}
	PlaySfx(MTAAudio::ESfx::Sell, 1.f);
	PlaySfx(MTAAudio::ESfx::Launch, 0.85f);
	if (R.SuitGain > 0.0 && R.ShipGain > 0.0)
	{
		AddToast(FString::Printf(TEXT("Verkauft - Handelsrakete gestartet: +%s cr (Anzug %s, Schiff %s)"), *MTAFmt::Int(R.Total), *MTAFmt::Int(R.SuitGain), *MTAFmt::Int(R.ShipGain)), ColGood());
	}
	else if (R.ShipGain > 0.0)
	{
		AddToast(FString::Printf(TEXT("Schiffslager verkauft - Handelsrakete gestartet: +%s cr"), *MTAFmt::Int(R.Total)), ColGood());
	}
	else
	{
		AddToast(FString::Printf(TEXT("Verkauft - Handelsrakete gestartet: +%s cr"), *MTAFmt::Int(R.Total)), ColGood());
	}
	SaveGame(false);
	if (UI) UI->RequestRebuild();
}

void AMTAGameMode::SellShipLot(int32 ItemIndex)
{
	if (Mode != EMTAMode::Inside || !(Overlay == EMTAOverlay::Trade || Overlay == EMTAOverlay::Warehouse))
	{
		return;
	}
	if (ItemIndex < 0 || ItemIndex >= mta::ItemCount)
	{
		return;
	}
	const mta::FTradeResult R = mta::SellShipLot(State, ItemIndex);
	if (!R.bAny)
	{
		PlaySfx(MTAAudio::ESfx::Deny, 1.f);
		return;
	}
	PlaySfx(MTAAudio::ESfx::Sell, 1.f);
	AddToast(FString::Printf(TEXT("Schiffsposten %s verkauft: +%s cr"), UTF8_TO_TCHAR(mta::Items()[ItemIndex].Name), *MTAFmt::Int(R.Total)), ColGood());
	SaveGame(false);
	if (UI) UI->RequestRebuild();
}

// ===========================================================================
// Interaction, station entry, sleep
// ===========================================================================
void AMTAGameMode::EnterStation()
{
	if (Mode != EMTAMode::Playing || Overlay != EMTAOverlay::None)
	{
		return;
	}
	Mode = EMTAMode::Inside;
	Overlay = EMTAOverlay::None;
	CurrentSpot = EMTASpot::None;
	PromptText.Reset();
	const mta::FLevelStats S = GetStatsNow();
	if (Pawn)
	{
		Pawn->SetOxygen(float(S.O2Max));
		Pawn->SetJetFuel(float(S.JetFuelMax));
		Pawn->EnterInterior();
		Pawn->SetFov(GetTargetFov());
	}
	PlayUiOpen();
	AddToast(TEXT("An Bord von Raumstation NA-1 - Luft und Jetpack voll"), ColGood());
	SaveGame(false);
	ApplyInputMode();
	if (UI) UI->SetOverlay(EMTAOverlay::None);
}

void AMTAGameMode::LeaveStation()
{
	if (Mode != EMTAMode::Inside || Overlay != EMTAOverlay::None)
	{
		return;
	}
	Mode = EMTAMode::Playing;
	Overlay = EMTAOverlay::None;
	CurrentSpot = EMTASpot::None;
	PromptText.Reset();
	if (Pawn)
	{
		Pawn->ExitInterior();
		Pawn->SetFov(GetTargetFov());
	}
	PlayUiClose();
	AddToast(TEXT("Zurueck auf Asteroid 2037 XK"), ColInfo());
	SaveGame(false);
	ApplyInputMode();
	if (UI) UI->SetOverlay(EMTAOverlay::None);
}

void AMTAGameMode::HandleInteract()
{
	if (Overlay != EMTAOverlay::None)
	{
		return;
	}
	if (Mode == EMTAMode::Playing)
	{
		if (CurrentSpot == EMTASpot::LanderExit)
		{
			CurrentSpot = EMTASpot::None;
			EnterStation();
		}
		return;
	}
	if (Mode == EMTAMode::Inside)
	{
		const EMTASpot Spot = CurrentSpot;
		CurrentSpot = EMTASpot::None;
		switch (Spot)
		{
		case EMTASpot::LanderExit: LeaveStation(); break;
		case EMTASpot::Trade:
		case EMTASpot::Warehouse:
		case EMTASpot::Workshop:
		case EMTASpot::Suit:
		case EMTASpot::Shipyard: OpenStation(Spot); break;
		case EMTASpot::Bed: ActionSleep(); break;
		default: break;
		}
	}
}

void AMTAGameMode::UpdateInteraction()
{
	CurrentSpot = EMTASpot::None;
	PromptText.Reset();
	if (!Pawn)
	{
		return;
	}
	if (Mode == EMTAMode::Playing && Overlay == EMTAOverlay::None)
	{
		const mta::Vec3 Feet = Pawn->GetCoreFeet();
		const double O = mta::PlatformAirlockOffset;
		const double Z = mta::PlatformDeckTop;
		const mta::Vec3 Locks[4] = { mta::Vec3(O, 0.0, Z), mta::Vec3(-O, 0.0, Z), mta::Vec3(0.0, O, Z), mta::Vec3(0.0, -O, Z) };
		for (int32 I = 0; I < 4; ++I)
		{
			const double DX = Feet.X - Locks[I].X;
			const double DY = Feet.Y - Locks[I].Y;
			const double DZ = Feet.Z - Locks[I].Z;
			if (DX * DX + DY * DY + DZ * DZ < 1.3 * 1.3)
			{
				CurrentSpot = EMTASpot::LanderExit;
				PromptText = TEXT("E - Lander-Luke: zur Raumstation NA-1");
				break;
			}
		}
	}
	else if (Mode == EMTAMode::Inside && Overlay == EMTAOverlay::None && InteriorActor)
	{
		EMTASpot Spot = EMTASpot::None;
		FString Prompt;
		float Distance = 0.f;
		if (InteriorActor->GetNearestSpot(Pawn->GetInteriorFeetWorld(), Spot, Prompt, Distance))
		{
			CurrentSpot = Spot;
			PromptText = Prompt;
		}
	}
}

void AMTAGameMode::ActionSleep()
{
	if (Mode != EMTAMode::Inside || Overlay != EMTAOverlay::None)
	{
		return;
	}
	const FClock Now = mta::RunClock(State);
	const int32 Total = mta::RunTotal(State);
	if (Now.ImpactIn && *Now.ImpactIn <= 0 && State.Progress < double(Total) - 0.5)
	{
		ContractFailed();
		return;
	}
	SleepFromDay = Now.Day;
	const std::optional<int> Deadline = mta::RunDeadline(State);
	SleepToDay = Deadline ? FMath::Min(*Deadline, SleepFromDay + 1) : SleepFromDay + 1;
	Mode = EMTAMode::Sleeping;
	Overlay = EMTAOverlay::Sleep;
	ModeTimer = 0.f;
	ModeDuration = 3.4f;
	CurrentSpot = EMTASpot::None;
	PromptText.Reset();
	if (Pawn) Pawn->HideGameplayVisuals(true);
	PlaySfx(MTAAudio::ESfx::Open, 0.9f);
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

void AMTAGameMode::WakeUp()
{
	const mta::FLevelStats S = GetStatsNow();
	if (Pawn)
	{
		Pawn->SetOxygen(float(S.O2Max));
		Pawn->SetJetFuel(float(S.JetFuelMax));
	}
	const FClock Before = mta::RunClock(State);
	const int32 BeforeDay = Before.Day;
	mta::AdvanceRestDay(State);
	const FClock After = mta::RunClock(State);
	const int32 Total = mta::RunTotal(State);
	if (After.ImpactIn && *After.ImpactIn <= 0 && State.Progress < double(Total) - 0.5)
	{
		ContractFailed();
		return;
	}
	Mode = EMTAMode::Inside;
	Overlay = EMTAOverlay::None;
	ModeTimer = 0.f;
	CurrentSpot = EMTASpot::None;
	PromptText.Reset();
	if (Pawn)
	{
		Pawn->EnterInterior();
		Pawn->SetFov(GetTargetFov());
	}
	ApplyInputMode();
	if (UI) UI->SetOverlay(EMTAOverlay::None);
	SaveGame(true);
	PlaySfx(MTAAudio::ESfx::Open, 0.9f);
	if (After.Day > BeforeDay)
	{
		AddToast(FString::Printf(TEXT("Ausgeschlafen - Tag %d. Luft und Jetpack sind voll."), After.Day), ColGood());
	}
	else
	{
		AddToast(TEXT("Ausgeschlafen - Luft und Jetpack sind voll."), ColGood());
	}
}

// ===========================================================================
// Win / fail / respawn / wormhole
// ===========================================================================
void AMTAGameMode::OnAsteroidComplete()
{
	if (Mode != EMTAMode::Playing && Mode != EMTAMode::Inside)
	{
		return;
	}
	SaveGame(true);
	Mode = EMTAMode::Won;
	Overlay = EMTAOverlay::Win;
	ModeTimer = 0.f;
	CurrentSpot = EMTASpot::None;
	PromptText.Reset();
	if (Pawn)
	{
		Pawn->ShowAsteroidView(false, GetTargetFov());
	}
	PlaySfx(MTAAudio::ESfx::Win, 1.f);
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

void AMTAGameMode::WinNext()
{
	if (Mode != EMTAMode::Won)
	{
		return;
	}
	PlayUiClick();
	PlaySfx(MTAAudio::ESfx::Open, 1.f);
	PlaySfx(MTAAudio::ESfx::Wormhole, 1.f);
	Mode = EMTAMode::Wormhole;
	Overlay = EMTAOverlay::Wormhole;
	ModeTimer = 0.f;
	ModeDuration = 3.6f;
	bWormholeMid = false;
	CurrentSpot = EMTASpot::None;
	PromptText.Reset();
	if (Pawn)
	{
		Pawn->ShowAsteroidView(false, 70.f);
		Pawn->HideGameplayVisuals(true);
	}
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

void AMTAGameMode::ApplyNextAsteroidMid()
{
	mta::ResetForNextAsteroid(State);
	State.Slot = ActiveSlot;
	ResetRunTransient(true);
	LastBoardText.Reset();
	if (AsteroidActor)
	{
		AsteroidActor->ResetAsteroid(State.AsteroidLevel, FString(), false);
		mta::Terrain& T = AsteroidActor->GetTerrainMutable();
		mta::SyncProgressFromDug(State, T.DugVolume(), T.DiggableVolume());
	}
	if (StationActor)
	{
		StationActor->SetGunLevels(GetStatsNow());
	}
	const mta::FLevelStats S = GetStatsNow();
	if (Pawn)
	{
		Pawn->RespawnOnAsteroid(true);
		Pawn->SetOxygen(float(S.O2Max));
		Pawn->SetJetFuel(float(S.JetFuelMax));
		Pawn->SyncToolFromState();
	}
}

void AMTAGameMode::OnOxygenEmpty()
{
	if (Mode != EMTAMode::Playing)
	{
		return;
	}
	const mta::FLevelStats Stats = GetStatsNow();
	RespawnFrac = Stats.CargoLossFrac;
	RespawnLostKg = mta::LoseCargoOnOxygenEmpty(State, Stats);
	bRespawnDone = false;
	Mode = EMTAMode::Respawning;
	Overlay = EMTAOverlay::Respawn;
	ModeTimer = 0.f;
	ModeDuration = 2.2f;
	CurrentSpot = EMTASpot::None;
	PromptText.Reset();
	if (Pawn) Pawn->HideGameplayVisuals(true);
	PlaySfx(MTAAudio::ESfx::Respawn, 0.9f);
	PlaySfx(MTAAudio::ESfx::Alarm, 1.f);
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

void AMTAGameMode::ContractFailed()
{
	if (Mode == EMTAMode::Failed)
	{
		return;
	}
	Mode = EMTAMode::Failed;
	Overlay = EMTAOverlay::Fail;
	ModeTimer = 0.f;
	CurrentSpot = EMTASpot::None;
	PromptText.Reset();
	if (Pawn) Pawn->ShowAsteroidView(false, GetTargetFov());
	PlaySfx(MTAAudio::ESfx::Close, 1.f);
	PlaySfx(MTAAudio::ESfx::Alarm, 0.9f);
	if (UI) UI->SetOverlay(Overlay);
	ApplyInputMode();
}

void AMTAGameMode::WinToMenu()
{
	PlayUiClick();
	GoToMenu(false);
}

void AMTAGameMode::FailToMenu()
{
	PlayUiClick();
	GoToMenu(false);
}

bool AMTAGameMode::CanFailRetry() const
{
	FMTASlotInfo Info;
	return ActiveSlot >= 0 && ActiveSlot < mta::SaveSlots && MTASave::GetSlotInfo(ActiveSlot, Info) && Info.bValid;
}

void AMTAGameMode::FailRetry()
{
	if (Mode != EMTAMode::Failed)
	{
		return;
	}
	PlayUiClick();
	if (CanFailRetry() && LoadSlot(ActiveSlot))
	{
		return;
	}
	GoToMenu(false);
}

// ===========================================================================
// Mining hooks (called by the pawn)
// ===========================================================================
bool AMTAGameMode::CanMine(int32 ToolIndex) const
{
	const mta::FLevelStats S = GetStatsNow();
	const int32 Tool = (ToolIndex >= 0 && ToolIndex < mta::ToolCount) ? ToolIndex : State.ToolIndex;
	const double Weight = mta::CargoWeight(State, false);
	const double MaxKg = mta::CargoMaxFor(S, Tool);
	return Weight + mta::Items()[mta::ItemRock].Weight <= MaxKg + 0.001;
}

void AMTAGameMode::OnCargoFull()
{
	if (CargoFullCooldown > 0.f)
	{
		return;
	}
	CargoFullCooldown = 2.5f;
	AddToast(TEXT("Frachtraum voll - Erz bleibt liegen. Verkaufe an der Raumstation oder schicke die Handelsrakete los."), ColWarn());
	PlaySfx(MTAAudio::ESfx::Deny, 0.9f);
}

mta::FDigResult AMTAGameMode::DigTerrain(const mta::Vec3& Point, double RadiusM, double DepthM)
{
	if (!AsteroidActor)
	{
		return mta::FDigResult{};
	}
	return AsteroidActor->DigAt(Point, RadiusM, DepthM);
}

void AMTAGameMode::OnPlayerDug(const mta::FDigResult& Result, int32 ToolIndex, const FVector& HitWorld)
{
	(void)HitWorld;
	if (Result.ChangedVertices <= 0 || Result.DugM3 <= 0.0)
	{
		return;
	}
	mta::Terrain* Terrain = GetTerrainMutable();
	const int32 Total = mta::RunTotal(State);
	const mta::FLevelStats Stats = GetStatsNow();
	State.Stats.Dug += Result.DugM3;
	if (State.Progress < double(Total) - 0.5 && Terrain)
	{
		bool bWon = false;
		mta::AddProgress(State, Result.DugM3, Terrain->DiggableVolume(), bWon);
	}
	const int32 UseTool = (ToolIndex >= 0 && ToolIndex < mta::ToolCount) ? ToolIndex : State.ToolIndex;
	mta::FCollectSummary Summary;
	mta::CollectSuit(State, Stats, UseTool, Result.ToYield(), 1.0, SimRuntime, Summary);
	for (int32 I = 0; I < mta::ItemCount; ++I)
	{
		if (Summary.SuitAdded[I] > 0)
		{
			PendingOre[I] += Summary.SuitAdded[I];
		}
	}
	if (Summary.bSuitFull || Summary.SuitLostKg > 0.0)
	{
		OnCargoFull();
	}
	if (State.Progress >= double(Total) && (Mode == EMTAMode::Playing || Mode == EMTAMode::Inside))
	{
		OnAsteroidComplete();
	}
}

bool AMTAGameMode::SelectTool(int32 Index)
{
	if (Index < 0 || Index >= mta::ToolCount || !mta::ToolOwned(State, Index))
	{
		return false;
	}
	State.ToolIndex = Index;
	return true;
}

void AMTAGameMode::OnToolDenied(int32 Index)
{
	if (Index < 0 || Index >= mta::ToolCount)
	{
		return;
	}
	AddToast(FString::Printf(TEXT("%s ist noch gesperrt - kaufe es auf der Raumstation NA-1."), UTF8_TO_TCHAR(mta::Tools()[Index].Name)), ColWarn());
	PlaySfx(MTAAudio::ESfx::Deny, 0.9f);
}

// ===========================================================================
// Per-frame simulation helpers
// ===========================================================================
void AMTAGameMode::TickToastTimers(float DeltaSeconds)
{
	CargoFullCooldown = FMath::Max(0.f, CargoFullCooldown - DeltaSeconds);

	OreToastTimer += DeltaSeconds;
	if (OreToastTimer >= 0.8f)
	{
		OreToastTimer = 0.f;
		FString Parts;
		for (int32 I = 0; I < mta::ItemCount; ++I)
		{
			if (PendingOre[I] > 0)
			{
				if (!Parts.IsEmpty()) Parts += TEXT(", ");
				Parts += FString::Printf(TEXT("+%d %s"), PendingOre[I], UTF8_TO_TCHAR(mta::Items()[I].Short));
				PendingOre[I] = 0;
			}
		}
		if (!Parts.IsEmpty())
		{
			AddToast(Parts, ColGood());
			PlaySfx(MTAAudio::ESfx::Loot, 0.8f);
		}
	}

	ShipToastTimer += DeltaSeconds;
	if (ShipToastTimer >= 2.4f)
	{
		ShipToastTimer = 0.f;
		FString Parts;
		for (int32 I = 0; I < mta::ItemCount; ++I)
		{
			if (PendingShip[I] > 0)
			{
				if (!Parts.IsEmpty()) Parts += TEXT(", ");
				Parts += FString::Printf(TEXT("+%d %s"), PendingShip[I], UTF8_TO_TCHAR(mta::Items()[I].Short));
				PendingShip[I] = 0;
			}
		}
		if (!Parts.IsEmpty())
		{
			AddToast(FString::Printf(TEXT("Schiffslager: %s"), *Parts), ColInfo());
		}
	}
}

void AMTAGameMode::UpdateShipGuns(float DeltaSeconds)
{
	if (!AsteroidActor)
	{
		return;
	}
	mta::Terrain& T = AsteroidActor->GetTerrainMutable();
	const int32 Total = mta::RunTotal(State);
	if (State.Progress >= double(Total) - 0.5 || T.DiggableVolume() <= 1.0)
	{
		return;
	}
	const mta::FLevelStats Stats = GetStatsNow();
	for (int32 G = 0; G < mta::GunCount; ++G)
	{
		const mta::FGunRuntime& Gun = Stats.Ship[G];
		if (Gun.Level <= 0 || Gun.Interval <= 0.0)
		{
			continue;
		}
		ShipTimers[G] -= DeltaSeconds;
		if (ShipTimers[G] > 0.f)
		{
			continue;
		}
		ShipTimers[G] = float(Gun.Interval) * (0.9f + FMath::FRand() * 0.2f);
		const int32 Mount = (ShipMount[G]++) % FMath::Max(1, Gun.Level);
		FVector Muzzle = AsteroidActor->CoreToWorld(mta::Vec3(0.0, 0.0, mta::AstRadius + 14.0));
		if (StationActor)
		{
			Muzzle = StationActor->GetMuzzleWorld(G, FMath::Min(Mount, 2));
		}
		const mta::Vec3 Around = Pawn ? Pawn->GetCoreFeet() : mta::Vec3(0.0, 0.0, mta::PlatformDeckTop + 1.5);
		mta::Vec3 TargetCore;
		if (!T.PickGunTarget(Around, uint32(GunAttempt++ + G * 977), TargetCore))
		{
			continue;
		}
		const FVector TargetWorld = AsteroidActor->CoreToWorld(TargetCore);
		const mta::FDigResult R = AsteroidActor->DigAt(TargetCore, Gun.Radius, Gun.Power * 0.55);
		const bool bBeamGun = (G == mta::GunRailgun || G == mta::GunLaserbeam || G == mta::GunOrbital);
		const float DistCm = float((TargetWorld - Muzzle).Size());
		const float Duration = bBeamGun ? 0.22f : FMath::Clamp(DistCm / 9000.f, 0.14f, 0.55f);
		const FLinearColor Col = MTAVisuals::Hex(mta::Guns()[G].Color);
		AsteroidActor->FireTracer(Muzzle, TargetWorld, Col, float(Gun.Radius) * 0.8f, bBeamGun, Duration);
		PlaySfx(bBeamGun ? MTAAudio::ESfx::GunBeam : MTAAudio::ESfx::Gun, 0.62f, 0.92f + 0.06f * float(G));

		if (!R.Any())
		{
			continue;
		}
		State.Stats.Dug += R.DugM3;
		State.Stats.ShipDug += R.DugM3;
		mta::FCollectSummary Summary;
		mta::CollectShip(State, Stats, R.ToYield(), SimRuntime, Summary);
		for (int32 I = 0; I < mta::ItemCount; ++I)
		{
			if (Summary.ShipAdded[I] > 0)
			{
				PendingShip[I] += Summary.ShipAdded[I];
			}
		}
		if (State.Progress < double(Total) - 0.5)
		{
			bool bWon = false;
			mta::AddProgress(State, R.DugM3, T.DiggableVolume(), bWon);
		}
		if (State.Progress >= double(Total))
		{
			OnAsteroidComplete();
			return;
		}
	}
}

// ===========================================================================
// Tick
// ===========================================================================
void AMTAGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Real = FMath::Clamp(DeltaSeconds, 0.f, 0.1f);
	if (UI)
	{
		UI->Tick(Real);
	}
	if (!bWorldBuilt)
	{
		return;
	}

	switch (Mode)
	{
	case EMTAMode::Menu:
	{
		WorldTime += Real;
		if (Pawn) Pawn->UpdateMenuCamera(WorldTime);
		if (StationActor) StationActor->UpdateOrbit(WorldTime, Real);
		if (BackdropActor) BackdropActor->UpdateEarth(Real, 1, false, 90);
		break;
	}
	case EMTAMode::Playing:
	case EMTAMode::Inside:
	{
		const bool bFrozen = (Overlay == EMTAOverlay::Pause || Overlay == EMTAOverlay::Settings);
		if (bFrozen)
		{
			break;
		}
		const float GameDt = FMath::Min(Real, 0.05f);
		WorldTime += GameDt;
		State.Stats.Playtime += double(GameDt);

		const FClock Now = mta::RunClock(State);
		const int32 Total = mta::RunTotal(State);
		if (Now.ImpactIn && *Now.ImpactIn <= 0 && State.Progress < double(Total) - 0.5)
		{
			ContractFailed();
			break;
		}

		if (Mode == EMTAMode::Playing || (Mode == EMTAMode::Inside && Overlay == EMTAOverlay::None))
		{
			if (Pawn) Pawn->TickPawn(GameDt, FrameInput, Settings);
		}
		if (Mode != EMTAMode::Playing && Mode != EMTAMode::Inside)
		{
			break;
		}

		TickToastTimers(GameDt);
		UpdateShipGuns(GameDt);
		if (Mode != EMTAMode::Playing && Mode != EMTAMode::Inside)
		{
			break;
		}

		UpdateInteraction();
		if (Overlay == EMTAOverlay::None && FrameInput.bInteract)
		{
			HandleInteract();
		}
		if (Mode != EMTAMode::Playing && Mode != EMTAMode::Inside)
		{
			break;
		}

		if ((Mode == EMTAMode::Playing || Mode == EMTAMode::Inside) && Overlay == EMTAOverlay::None && Settings.bAutosave)
		{
			AutosaveTimer += GameDt;
			if (AutosaveTimer >= 20.f)
			{
				AutosaveTimer = 0.f;
				SaveGame(false);
			}
		}

		if (StationActor) StationActor->UpdateOrbit(WorldTime, GameDt);
		const FClock C = mta::RunClock(State);
		const bool bImpact = mta::RunIsImpact(State);
		const std::optional<int> Deadline = mta::RunDeadline(State);
		if (BackdropActor)
		{
			BackdropActor->UpdateEarth(GameDt, C.Day, bImpact, Deadline ? *Deadline : 90);
		}
		if (InteriorActor)
		{
			const FString Board = BuildBoardText();
			if (Board != LastBoardText)
			{
				LastBoardText = Board;
				InteriorActor->UpdateBoard(Board);
			}
		}
		break;
	}
	case EMTAMode::Respawning:
	{
		ModeTimer += Real;
		if (!bRespawnDone && ModeTimer >= 0.9f)
		{
			bRespawnDone = true;
			if (Pawn)
			{
				Pawn->RespawnOnAsteroid(false);
				const mta::FLevelStats S = GetStatsNow();
				Pawn->SetOxygen(float(S.O2Max));
				Pawn->SetJetFuel(float(S.JetFuelMax));
			}
			SaveGame(false);
		}
		if (ModeTimer >= 2.2f)
		{
			Mode = EMTAMode::Playing;
			Overlay = EMTAOverlay::None;
			ModeTimer = 0.f;
			CurrentSpot = EMTASpot::None;
			PromptText.Reset();
			if (Pawn)
			{
				Pawn->SetFov(GetTargetFov());
				Pawn->ApplyFlashlight();
			}
			if (UI) UI->SetOverlay(EMTAOverlay::None);
			ApplyInputMode();
			PlaySfx(MTAAudio::ESfx::Open, 0.9f);
			AddToast(TEXT("An der Lander-Luke aufgewacht - Luft und Jetpack sind voll."), ColInfo());
		}
		break;
	}
	case EMTAMode::Sleeping:
	{
		ModeTimer += Real;
		if (ModeTimer >= 3.4f)
		{
			WakeUp();
		}
		break;
	}
	case EMTAMode::Wormhole:
	{
		ModeTimer += Real;
		if (!bWormholeMid && ModeTimer >= 1.8f)
		{
			bWormholeMid = true;
			ApplyNextAsteroidMid();
		}
		if (ModeTimer >= 3.6f)
		{
			Mode = EMTAMode::Playing;
			Overlay = EMTAOverlay::None;
			ModeTimer = 0.f;
			CurrentSpot = EMTASpot::None;
			PromptText.Reset();
			if (Pawn)
			{
				Pawn->SetFov(GetTargetFov());
				Pawn->ApplyFlashlight();
			}
			ApplyInputMode();
			if (UI) UI->SetOverlay(EMTAOverlay::None);
			SaveGame(true);
			AddToast(FString::Printf(TEXT("Neuer Asteroid - %s m3 - Geld-Multiplikator x%s"), *MTAFmt::Int(double(mta::RunTotal(State))), *MTAFmt::Mult(mta::MoneyMultiplier(State.AsteroidLevel))), ColGood());
			AddToast(TEXT("Upgrades, Waren und Credits sind weg - nur der Geld-Multiplikator bleibt."), ColInfo());
			PlaySfx(MTAAudio::ESfx::Open, 1.f);
		}
		break;
	}
	default:
		break;
	}

	if (AsteroidActor)
	{
		AsteroidActor->TickVisuals(Real);
	}
	if (UI)
	{
		UI->UpdateHud();
	}
}
