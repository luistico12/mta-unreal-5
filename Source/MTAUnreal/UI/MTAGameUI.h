// Slate user interface: HUD, toasts and every overlay screen (main menu, save
// slots, new game, custom run, credits, settings, pause, the five station
// terminals, win, fail, sleep, oxygen respawn and wormhole).
// All content is built in C++ - no UMG assets or blueprints are needed.
#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "Templates/SharedPointer.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "MTATypes.h"

class AMTAGameMode;
class UGameViewportClient;
class SWidget;
class SBox;
class STextBlock;
struct FSlateColorBrush;

struct FMTAToast
{
	FString Text;
	FLinearColor Color = FLinearColor::White;
	float Age = 0.f;
};

class FMTAGameUI
{
public:
	FMTAGameUI();
	~FMTAGameUI();

	void Initialize(AMTAGameMode* InGM, UGameViewportClient* InViewport);
	void Shutdown();

	// Deferred so the Slate tree is never rebuilt from inside a button click.
	void SetOverlay(EMTAOverlay NewOverlay);
	void RequestRebuild();

	void Tick(float DeltaSeconds);
	void UpdateHud();
	void AddToast(const FString& Text, const FLinearColor& Color);

private:
	void RebuildOverlay();

	TSharedRef<SWidget> BuildHud();
	TSharedRef<SWidget> BuildToastLayer();
	TSharedRef<SWidget> BuildMainMenu();
	TSharedRef<SWidget> BuildSlots();
	TSharedRef<SWidget> BuildNewGame();
	TSharedRef<SWidget> BuildCustom();
	TSharedRef<SWidget> BuildCredits();
	TSharedRef<SWidget> BuildSettings();
	TSharedRef<SWidget> BuildPause();
	TSharedRef<SWidget> BuildStation(EMTAOverlay Which);
	TSharedRef<SWidget> BuildWin();
	TSharedRef<SWidget> BuildFail();
	TSharedRef<SWidget> BuildSleep();
	TSharedRef<SWidget> BuildRespawn();
	TSharedRef<SWidget> BuildWormhole();

	TSharedRef<SWidget> Frame(const FString& Title, const FString& Subtitle, TSharedRef<SWidget> Body, TSharedRef<SWidget> Footer, float Width, float Height);
	TSharedRef<SWidget> WithConfirm(TSharedRef<SWidget> Base);
	TSharedRef<SWidget> MakeButton(const FString& Label, TFunction<void()> OnClick, bool bEnabled, const FLinearColor& Tint, float MinWidth = 0.f);
	TSharedRef<SWidget> MakeUpgradeRow(int32 UpgradeIndex);

	TWeakObjectPtr<AMTAGameMode> GM;
	TWeakObjectPtr<UGameViewportClient> Viewport;

	TSharedPtr<SWidget> RootWidget;
	TSharedPtr<SWidget> HudLayer;
	TSharedPtr<SWidget> ToastLayer;
	TSharedPtr<SBox> OverlayHost;
	TSharedPtr<FSlateColorBrush> WhiteBrush;

	// HUD widgets
	TArray<TSharedPtr<STextBlock>> ToastTexts;
	TSharedPtr<STextBlock> HudDayText;
	TSharedPtr<STextBlock> HudProgressText;
	TSharedPtr<STextBlock> HudCreditsText;
	TSharedPtr<STextBlock> HudO2Text;
	TSharedPtr<STextBlock> HudJetText;
	TSharedPtr<STextBlock> HudCargoText;
	TSharedPtr<STextBlock> HudShipText;
	TSharedPtr<STextBlock> HudToolText;
	TSharedPtr<STextBlock> HudCoolText;
	TSharedPtr<STextBlock> HudAimText;
	TSharedPtr<STextBlock> HudPromptText;
	TSharedPtr<SBox> ContractBarFill;
	TSharedPtr<SBox> O2BarFill;
	TSharedPtr<SBox> JetBarFill;
	TSharedPtr<SBox> CargoBarFill;
	TSharedPtr<SBox> ShipBarFill;
	TSharedPtr<SBox> CoolBarFill;
	TSharedPtr<SBox> CrosshairBox;

	// Dynamic texts of the timed full-screen overlays (sleep/respawn/wormhole)
	TSharedPtr<STextBlock> ModeLine1Text;
	TSharedPtr<STextBlock> ModeLine2Text;
	TSharedPtr<SBox> ModeBarFill;

	TArray<FMTAToast> Toasts;

	EMTAOverlay CurrentOverlay = EMTAOverlay::None;
	EMTAOverlay PendingOverlay = EMTAOverlay::MainMenu;
	bool bOverlayPending = false;
	bool bRebuildPending = false;
	int32 SettingsTab = 0;
	int32 PendingDeleteSlot = -1;
};
