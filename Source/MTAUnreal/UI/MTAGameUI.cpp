#include "MTAGameUI.h"
#include "MTAGameMode.h"
#include "MTAPawn.h"
#include "MTAStorage.h"
#include "MTAAudio.h"
#include "Core/MTAData.h"
#include "Core/MTASim.h"
#include "Engine/GameViewportClient.h"
#include "Brushes/SlateColorBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "Input/Reply.h"
#include "Layout/Margin.h"
#include "Layout/Visibility.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateColor.h"
#include "Types/SlateEnums.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"

namespace
{
	const FLinearColor CBg(0.012f, 0.022f, 0.045f, 0.94f);
	const FLinearColor CPanel(0.035f, 0.058f, 0.10f, 0.97f);
	const FLinearColor CCard(0.055f, 0.085f, 0.14f, 0.95f);
	const FLinearColor CDark(0.02f, 0.032f, 0.058f, 0.95f);
	const FLinearColor CText(0.86f, 0.93f, 1.0f, 1.0f);
	const FLinearColor CDim(0.56f, 0.66f, 0.79f, 1.0f);
	const FLinearColor CAccent(1.0f, 0.58f, 0.2f, 1.0f);
	const FLinearColor CCyan(0.32f, 0.84f, 1.0f, 1.0f);
	const FLinearColor CGood(0.55f, 0.95f, 0.68f, 1.0f);
	const FLinearColor CBad(1.0f, 0.43f, 0.38f, 1.0f);
	const FLinearColor CGold(1.0f, 0.82f, 0.38f, 1.0f);
	const FLinearColor CViolet(0.76f, 0.56f, 1.0f, 1.0f);
	const FLinearColor CButton(0.09f, 0.15f, 0.25f, 1.0f);
	const FLinearColor CButtonHot(0.82f, 0.40f, 0.11f, 1.0f);
	const FLinearColor CButtonDim(0.06f, 0.085f, 0.12f, 1.0f);
	const FLinearColor CButtonDanger(0.36f, 0.09f, 0.09f, 1.0f);

	FSlateFontInfo Font(float Size, bool bBold)
	{
		return FCoreStyle::GetDefaultFontStyle(bBold ? FName(TEXT("Bold")) : FName(TEXT("Regular")), Size);
	}

	TSharedRef<STextBlock> Txt(const FString& S, float Size, const FLinearColor& Col, bool bBold = false,
		ETextJustify::Type Justify = ETextJustify::Left)
	{
		return SNew(STextBlock)
			.Text(FText::FromString(S))
			.Font(Font(Size, bBold))
			.ColorAndOpacity(FSlateColor(Col))
			.Justification(Justify)
			.AutoWrapText(true);
	}
}

FMTAGameUI::FMTAGameUI()
{
}

FMTAGameUI::~FMTAGameUI()
{
}

void FMTAGameUI::Initialize(AMTAGameMode* InGM, UGameViewportClient* InViewport)
{
	GM = InGM;
	Viewport = InViewport;
	WhiteBrush = MakeShared<FSlateColorBrush>(FLinearColor::White);
	OverlayHost = SNew(SBox);
	HudLayer = BuildHud();
	ToastLayer = BuildToastLayer();
	HudLayer->SetVisibility(EVisibility::Collapsed);

	TSharedRef<SOverlay> Root = SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Fill)[ HudLayer.ToSharedRef() ]
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Fill)[ OverlayHost.ToSharedRef() ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(0.f, 14.f, 0.f, 0.f))[ ToastLayer.ToSharedRef() ];
	RootWidget = Root;
	if (UGameViewportClient* VP = Viewport.Get())
	{
		VP->AddViewportWidgetContent(Root, 10);
	}
	bOverlayPending = true;
	PendingOverlay = CurrentOverlay;
}

void FMTAGameUI::Shutdown()
{
	if (UGameViewportClient* VP = Viewport.Get())
	{
		if (RootWidget.IsValid())
		{
			VP->RemoveViewportWidgetContent(RootWidget.ToSharedRef());
		}
	}
	RootWidget.Reset();
	HudLayer.Reset();
	ToastLayer.Reset();
	OverlayHost.Reset();
	WhiteBrush.Reset();
	ToastTexts.Reset();
	HudDayText.Reset();
	HudProgressText.Reset();
	HudCreditsText.Reset();
	HudO2Text.Reset();
	HudJetText.Reset();
	HudCargoText.Reset();
	HudShipText.Reset();
	HudToolText.Reset();
	HudCoolText.Reset();
	HudAimText.Reset();
	HudPromptText.Reset();
	ContractBarFill.Reset();
	O2BarFill.Reset();
	JetBarFill.Reset();
	CargoBarFill.Reset();
	ShipBarFill.Reset();
	CoolBarFill.Reset();
	CrosshairBox.Reset();
	ModeLine1Text.Reset();
	ModeLine2Text.Reset();
	ModeBarFill.Reset();
	Toasts.Reset();
}

void FMTAGameUI::SetOverlay(EMTAOverlay NewOverlay)
{
	if (NewOverlay == CurrentOverlay && !bOverlayPending)
	{
		bRebuildPending = true;
		return;
	}
	PendingOverlay = NewOverlay;
	bOverlayPending = true;
}

void FMTAGameUI::RequestRebuild()
{
	bRebuildPending = true;
}

void FMTAGameUI::Tick(float DeltaSeconds)
{
	if (bOverlayPending)
	{
		bOverlayPending = false;
		const EMTAOverlay Next = PendingOverlay;
		if (Next != CurrentOverlay)
		{
			PendingDeleteSlot = -1;
			if (Next == EMTAOverlay::Settings)
			{
				SettingsTab = 0;
			}
		}
		CurrentOverlay = Next;
		RebuildOverlay();
		bRebuildPending = false;
	}
	else if (bRebuildPending)
	{
		bRebuildPending = false;
		RebuildOverlay();
	}

	for (int32 I = Toasts.Num() - 1; I >= 0; --I)
	{
		Toasts[I].Age += DeltaSeconds;
		if (Toasts[I].Age > 4.2f)
		{
			Toasts.RemoveAt(I);
		}
	}
}

void FMTAGameUI::AddToast(const FString& Text, const FLinearColor& Color)
{
	FMTAToast T;
	T.Text = Text;
	T.Color = Color;
	T.Age = 0.f;
	Toasts.Add(T);
	if (Toasts.Num() > 6)
	{
		Toasts.RemoveAt(0);
	}
}

// ===========================================================================
// Small builders
// ===========================================================================
TSharedRef<SWidget> FMTAGameUI::MakeButton(const FString& Label, TFunction<void()> OnClick, bool bEnabled, const FLinearColor& Tint, float MinWidth)
{
	TSharedRef<SButton> Btn = SNew(SButton)
		.ButtonColorAndOpacity(FSlateColor(Tint))
		.ContentPadding(FMargin(14.f, 8.f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.IsEnabled(bEnabled)
		.OnClicked_Lambda([OnClick]() -> FReply
		{
			if (OnClick)
			{
				OnClick();
			}
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(Font(15.f, true))
				.ColorAndOpacity(FSlateColor(bEnabled ? FLinearColor(0.94f, 0.97f, 1.0f, 1.0f) : FLinearColor(0.45f, 0.5f, 0.58f, 1.0f)))
				.Justification(ETextJustify::Center)
				.AutoWrapText(false)
		];
	if (MinWidth > 0.f)
	{
		return SNew(SBox).WidthOverride(MinWidth)[ Btn ];
	}
	return Btn;
}

TSharedRef<SWidget> FMTAGameUI::Frame(const FString& Title, const FString& Subtitle, TSharedRef<SWidget> Body, TSharedRef<SWidget> Footer, float Width, float Height)
{
	return SNew(SBorder)
		.BorderImage(WhiteBrush.Get())
		.BorderBackgroundColor(FSlateColor(CBg))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Padding(FMargin(18.f))
		[
			SNew(SBox)
				.WidthOverride(Width)
				.HeightOverride(Height)
				[
					SNew(SBorder)
						.BorderImage(WhiteBrush.Get())
						.BorderBackgroundColor(FSlateColor(CPanel))
						.Padding(FMargin(26.f, 20.f, 26.f, 18.f))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ Txt(Title, 30.f, CText, true) ]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 12.f)[ Txt(Subtitle, 14.f, CDim) ]
							+ SVerticalBox::Slot().FillHeight(1.f)[ Body ]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)[ Footer ]
						]
				]
		];
}

TSharedRef<SWidget> FMTAGameUI::WithConfirm(TSharedRef<SWidget> Base)
{
	if (PendingDeleteSlot < 0)
	{
		return Base;
	}
	const int32 Slot = PendingDeleteSlot;
	TSharedRef<SWidget> Modal = SNew(SBorder)
		.BorderImage(WhiteBrush.Get())
		.BorderBackgroundColor(FSlateColor(FLinearColor(0.f, 0.f, 0.f, 0.62f)))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
				.WidthOverride(560.f)
				[
					SNew(SBorder)
						.BorderImage(WhiteBrush.Get())
						.BorderBackgroundColor(FSlateColor(CPanel))
						.Padding(FMargin(24.f, 20.f))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ Txt(FString::Printf(TEXT("Spielstand in Slot %d loeschen?"), Slot + 1), 22.f, CText, true) ]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 16.f)[ Txt(TEXT("Dieser Vorgang kann nicht rueckgaengig gemacht werden."), 14.f, CGold) ]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 10.f, 0.f)
								[
									MakeButton(TEXT("ABBRECHEN"), [this]()
									{
										PendingDeleteSlot = -1;
										RequestRebuild();
									}, true, CButton, 150.f)
								]
								+ SHorizontalBox::Slot().AutoWidth()
								[
									MakeButton(TEXT("JA, LOESCHEN"), [this, Slot]()
									{
										if (AMTAGameMode* G = GM.Get())
										{
											G->DeleteSlot(Slot);
										}
										PendingDeleteSlot = -1;
										RequestRebuild();
									}, true, CButtonDanger, 180.f)
								]
							]
						]
				]
		];
	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Fill)[ Base ]
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Fill)[ Modal ];
}

// ===========================================================================
// HUD + toasts
// ===========================================================================
TSharedRef<SWidget> FMTAGameUI::BuildHud()
{
	auto MakeBar = [this](const FString& Label, const FLinearColor& FillColor, TSharedPtr<STextBlock>& OutValue, TSharedPtr<SBox>& OutFill) -> TSharedRef<SWidget>
	{
		TSharedRef<SBox> Fill = SNew(SBox)
			.WidthOverride(0.f)
			.HeightOverride(11.f)
			[
				SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(FillColor))
			];
		OutFill = Fill;
		TSharedRef<STextBlock> Val = SNew(STextBlock)
			.Text(FText::GetEmpty())
			.Font(Font(12.f, true))
			.ColorAndOpacity(FSlateColor(CText));
		OutValue = Val;
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Txt(Label, 12.f, CDim, true) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Val ]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(250.f).HeightOverride(11.f)
				[
					SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(FLinearColor(0.02f, 0.03f, 0.055f, 0.95f)))
					[
						SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Fill)[ Fill ]
					]
				]
			];
	};

	TSharedRef<SOverlay> Hud = SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible);

	// Top-left: day, deadline, progress
	Hud->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(22.f, 18.f, 0.f, 0.f)
	[
		SNew(SBox).WidthOverride(430.f)
		[
			SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(FLinearColor(0.012f, 0.024f, 0.048f, 0.8f))).Padding(FMargin(16.f, 12.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SAssignNew(HudDayText, STextBlock).Text(FText::GetEmpty()).Font(Font(17.f, true)).ColorAndOpacity(FSlateColor(CAccent)).AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 6.f)
				[
					SAssignNew(HudProgressText, STextBlock).Text(FText::GetEmpty()).Font(Font(13.f, false)).ColorAndOpacity(FSlateColor(CText)).AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 2.f)[ Txt(TEXT("FORTSCHRITT"), 11.f, CDim, true) ]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).WidthOverride(390.f).HeightOverride(11.f)
					[
						SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(FLinearColor(0.02f, 0.03f, 0.055f, 0.95f)))
						[
							SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Fill)
							[
								SAssignNew(ContractBarFill, SBox).WidthOverride(0.f).HeightOverride(11.f)
								[
									SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CAccent))
								]
							]
						]
					]
				]
			]
		]
	];

	// Top-right: credits
	Hud->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 18.f, 22.f, 0.f)
	[
		SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(FLinearColor(0.012f, 0.024f, 0.048f, 0.8f))).Padding(FMargin(18.f, 12.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[ Txt(TEXT("CREDITS"), 11.f, CDim, true, ETextJustify::Right) ]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SAssignNew(HudCreditsText, STextBlock).Text(FText::GetEmpty()).Font(Font(26.f, true)).ColorAndOpacity(FSlateColor(CGold)).Justification(ETextJustify::Right)
			]
		]
	];

	// Bottom-left: vitals
	Hud->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(22.f, 0.f, 0.f, 20.f)
	[
		SNew(SBox).WidthOverride(300.f)
		[
			SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(FLinearColor(0.012f, 0.024f, 0.048f, 0.8f))).Padding(FMargin(16.f, 12.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[ MakeBar(TEXT("SAUERSTOFF"), CCyan, HudO2Text, O2BarFill) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[ MakeBar(TEXT("JETPACK"), CGold, HudJetText, JetBarFill) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[ MakeBar(TEXT("FRACHTRAUM"), CAccent, HudCargoText, CargoBarFill) ]
				+ SVerticalBox::Slot().AutoHeight()[ MakeBar(TEXT("SCHIFFSLAGER"), CGood, HudShipText, ShipBarFill) ]
			]
		]
	];

	// Bottom-center: prompt, aim info, crosshair
	Hud->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 28.f)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 4.f)
		[
			SAssignNew(HudPromptText, STextBlock)
				.Text(FText::GetEmpty())
				.Font(Font(16.f, true))
				.ColorAndOpacity(FSlateColor(CGold))
				.Justification(ETextJustify::Center)
				.ShadowOffset(FVector2D(1.5f, 1.5f))
				.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f))
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 8.f)
		[
			SAssignNew(HudAimText, STextBlock)
				.Text(FText::GetEmpty())
				.Font(Font(13.f, false))
				.ColorAndOpacity(FSlateColor(CCyan))
				.Justification(ETextJustify::Center)
				.ShadowOffset(FVector2D(1.f, 1.f))
				.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f))
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SAssignNew(CrosshairBox, SBox)
				.WidthOverride(5.f)
				.HeightOverride(5.f)
				[
					SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(FLinearColor(0.95f, 0.98f, 1.f, 0.9f)))
				]
		]
	];

	// Bottom-right: tool, cooldown, key hints
	Hud->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 22.f, 20.f)
	[
		SNew(SBox).WidthOverride(380.f)
		[
			SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(FLinearColor(0.012f, 0.024f, 0.048f, 0.8f))).Padding(FMargin(16.f, 12.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SAssignNew(HudToolText, STextBlock).Text(FText::GetEmpty()).Font(Font(15.f, true)).ColorAndOpacity(FSlateColor(CText)).AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 4.f)
				[
					SAssignNew(HudCoolText, STextBlock).Text(FText::GetEmpty()).Font(Font(12.f, false)).ColorAndOpacity(FSlateColor(CDim))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
				[
					SNew(SBox).WidthOverride(348.f).HeightOverride(6.f)
					[
						SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(FLinearColor(0.02f, 0.03f, 0.055f, 0.95f)))
						[
							SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Fill)
							[
								SAssignNew(CoolBarFill, SBox).WidthOverride(0.f).HeightOverride(6.f)
								[
									SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CCyan))
								]
							]
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight()[ Txt(TEXT("LMB abbauen - Q/Mausrad Werkzeug - 1-6 direkt - F Lampe - E nutzen - Esc/P Pause"), 11.f, CDim) ]
			]
		]
	];

	return Hud;
}

TSharedRef<SWidget> FMTAGameUI::BuildToastLayer()
{
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	ToastTexts.SetNum(4);
	for (int32 K = 0; K < 4; ++K)
	{
		Box->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 3.f)
		[
			SAssignNew(ToastTexts[K], STextBlock)
				.Text(FText::GetEmpty())
				.Font(Font(16.f, true))
				.ColorAndOpacity(FSlateColor(CText))
				.Justification(ETextJustify::Center)
				.ShadowOffset(FVector2D(1.5f, 1.5f))
				.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.85f))
				.Visibility(EVisibility::Collapsed)
		];
	}
	return SNew(SBox).WidthOverride(900.f)[ Box ];
}

void FMTAGameUI::UpdateHud()
{
	AMTAGameMode* G = GM.Get();
	if (!G)
	{
		return;
	}

	// --- toasts ------------------------------------------------------------
	for (int32 K = 0; K < ToastTexts.Num(); ++K)
	{
		const int32 Idx = Toasts.Num() - 1 - K;
		if (Idx < 0 || !ToastTexts[K].IsValid())
		{
			if (ToastTexts[K].IsValid())
			{
				ToastTexts[K]->SetVisibility(EVisibility::Collapsed);
			}
			continue;
		}
		const FMTAToast& T = Toasts[Idx];
		const float Fade = FMath::Clamp((4.2f - T.Age) / 0.8f, 0.f, 1.f);
		FLinearColor Col = T.Color;
		Col.A = Fade;
		ToastTexts[K]->SetText(FText::FromString(T.Text));
		ToastTexts[K]->SetColorAndOpacity(FSlateColor(Col));
		ToastTexts[K]->SetVisibility(EVisibility::HitTestInvisible);
	}

	// --- timed full screen overlays ----------------------------------------
	if (ModeLine1Text.IsValid() && ModeLine2Text.IsValid() && ModeBarFill.IsValid())
	{
		const EMTAMode M = G->GetMode();
		const float P = G->GetModeProgress();
		ModeBarFill->SetWidthOverride(FOptionalSize(FMath::Clamp(P, 0.f, 1.f) * 520.f));
		if (M == EMTAMode::Sleeping)
		{
			ModeLine1Text->SetText(FText::FromString(FString::Printf(TEXT("Tag %d  ->  Tag %d"), G->GetSleepFromDay(), G->GetSleepToDay())));
			ModeLine1Text->SetColorAndOpacity(FSlateColor(CCyan));
			ModeLine2Text->SetText(FText::FromString(TEXT("Der Miner ruht sich aus - Luft und Jetpack werden aufgefuellt.")));
		}
		else if (M == EMTAMode::Respawning)
		{
			ModeLine1Text->SetText(FText::FromString(P < 0.41f ? TEXT("Sauerstoff leer - der Anzug startet neu...") : TEXT("Aufwachen an der Lander-Luke...")));
			ModeLine1Text->SetColorAndOpacity(FSlateColor(CBad));
			const double LostKg = G->GetRespawnLostKg();
			if (LostKg > 0.001)
			{
				const int32 Pct = FMath::RoundToInt(G->GetRespawnFrac() * 100.0);
				ModeLine2Text->SetText(FText::FromString(FString::Printf(TEXT("-%d %% Fracht verloren - %s kg"), Pct, *MTAFmt::Kg(LostKg))));
			}
			else
			{
				ModeLine2Text->SetText(FText::FromString(TEXT("Keine Fracht verloren.")));
			}
		}
		else if (M == EMTAMode::Wormhole)
		{
			const int32 Level = G->GetStateRef().AsteroidLevel;
			if (P < 0.5f)
			{
				ModeLine1Text->SetText(FText::FromString(FString::Printf(TEXT("Sprung zu Asteroid %d wird vorbereitet..."), Level + 2)));
			}
			else
			{
				ModeLine1Text->SetText(FText::FromString(FString::Printf(TEXT("Ankunft auf Asteroid %d..."), Level + 1)));
			}
			ModeLine1Text->SetColorAndOpacity(FSlateColor(CViolet));
			ModeLine2Text->SetText(FText::FromString(TEXT("Credits, Upgrades und Waren werden zurueckgesetzt - der Geld-Multiplikator bleibt.")));
		}
	}

	// --- HUD ---------------------------------------------------------------
	if (!HudLayer.IsValid())
	{
		return;
	}
	const bool bShow = G->ShouldShowHud();
	HudLayer->SetVisibility(bShow ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
	if (!bShow)
	{
		return;
	}
	const mta::FState& St = G->GetStateRef();
	const mta::FLevelStats Stats = G->GetStatsNow();
	const FClock Clk = G->GetClockNow();
	const int32 Total = FMath::Max(1, G->GetTotalNow());
	const double ProgressFrac = FMath::Clamp(St.Progress / double(Total), 0.0, 1.0);

	FString Head;
	if (Clk.ImpactIn)
	{
		Head = FString::Printf(TEXT("%s IN %d TAGEN"), mta::RunIsImpact(St) ? TEXT("EINSCHLAG") : TEXT("VERTRAG"), *Clk.ImpactIn);
	}
	else
	{
		Head = TEXT("OHNE DEADLINE");
	}
	if (HudDayText.IsValid())
	{
		HudDayText->SetText(FText::FromString(FString::Printf(TEXT("TAG %d  -  %s"), Clk.Day, *Head)));
	}
	if (HudProgressText.IsValid())
	{
		HudProgressText->SetText(FText::FromString(FString::Printf(TEXT("%s / %s m3  -  %d %% abgebaut"),
			*MTAFmt::Int(St.Progress), *MTAFmt::Int(double(Total)), FMath::RoundToInt(ProgressFrac * 100.0))));
	}
	if (ContractBarFill.IsValid())
	{
		ContractBarFill->SetWidthOverride(FOptionalSize(float(ProgressFrac) * 390.f));
	}
	if (HudCreditsText.IsValid())
	{
		HudCreditsText->SetText(FText::FromString(FString::Printf(TEXT("%s cr"), *MTAFmt::Int(St.Credits))));
	}

	AMTAPawn* Pawn = G->GetMTAPawn();
	const float O2 = Pawn ? Pawn->GetOxygen() : 0.f;
	const float Jet = Pawn ? Pawn->GetJetFuel() : 0.f;
	const double O2Max = FMath::Max(1.0, Stats.O2Max);
	const double JetMax = FMath::Max(1.0, Stats.JetFuelMax);
	const double CargoKg = mta::CargoWeight(St, false);
	const double CargoMax = FMath::Max(1.0, mta::CargoMaxFor(Stats, St.ToolIndex));
	const double ShipKg = mta::ShipCargoKg(St);
	const double ShipMax = FMath::Max(1.0, Stats.ShipHoldKg);

	if (HudO2Text.IsValid())
	{
		HudO2Text->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), FMath::RoundToInt(O2), FMath::RoundToInt(double(Stats.O2Max)))));
	}
	if (O2BarFill.IsValid())
	{
		O2BarFill->SetWidthOverride(FOptionalSize(FMath::Clamp(O2 / float(O2Max), 0.f, 1.f) * 250.f));
	}
	if (HudJetText.IsValid())
	{
		HudJetText->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), FMath::RoundToInt(Jet), FMath::RoundToInt(Stats.JetFuelMax))));
	}
	if (JetBarFill.IsValid())
	{
		JetBarFill->SetWidthOverride(FOptionalSize(FMath::Clamp(Jet / float(JetMax), 0.f, 1.f) * 250.f));
	}
	if (HudCargoText.IsValid())
	{
		HudCargoText->SetText(FText::FromString(FString::Printf(TEXT("%s / %s kg"), *MTAFmt::Kg(CargoKg), *MTAFmt::Kg(CargoMax))));
	}
	if (CargoBarFill.IsValid())
	{
		CargoBarFill->SetWidthOverride(FOptionalSize(float(FMath::Clamp(CargoKg / CargoMax, 0.0, 1.0)) * 250.f));
	}
	if (HudShipText.IsValid())
	{
		HudShipText->SetText(FText::FromString(FString::Printf(TEXT("%s / %s kg"), *MTAFmt::Kg(ShipKg), *MTAFmt::Kg(ShipMax))));
	}
	if (ShipBarFill.IsValid())
	{
		ShipBarFill->SetWidthOverride(FOptionalSize(float(FMath::Clamp(ShipKg / ShipMax, 0.0, 1.0)) * 250.f));
	}

	const int32 ToolIdx = FMath::Clamp(St.ToolIndex, 0, mta::ToolCount - 1);
	if (HudToolText.IsValid())
	{
		HudToolText->SetText(FText::FromString(FString::Printf(TEXT("WERKZEUG %d  -  %s"), ToolIdx + 1, UTF8_TO_TCHAR(mta::Tools()[ToolIdx].Name))));
	}
	if (HudCoolText.IsValid())
	{
		const bool bCool = Pawn && Pawn->IsCoolActive();
		HudCoolText->SetText(FText::FromString(bCool ? FString(TEXT("Werkzeug kuehlt ab...")) : FString(TEXT("Werkzeug bereit"))));
	}
	if (CoolBarFill.IsValid())
	{
		const double Cool = Pawn ? Pawn->GetCoolFrac() : 0.0;
		CoolBarFill->SetWidthOverride(FOptionalSize(float(FMath::Clamp(Cool, 0.0, 1.0)) * 348.f));
	}
	const bool bInside = G->IsInsideNow();
	if (HudPromptText.IsValid())
	{
		HudPromptText->SetText(FText::FromString(G->GetPromptText()));
	}
	if (HudAimText.IsValid())
	{
		const FString Aim = (!bInside && Pawn && Pawn->HasAimInfo()) ? Pawn->GetAimText() : FString();
		HudAimText->SetText(FText::FromString(Aim));
	}
	if (CrosshairBox.IsValid())
	{
		CrosshairBox->SetVisibility(bInside ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
	}
}

// ===========================================================================
// Menus
// ===========================================================================
TSharedRef<SWidget> FMTAGameUI::BuildMainMenu()
{
	AMTAGameMode* G = GM.Get();
	if (!G)
	{
		return SNew(SSpacer);
	}
	FMTASlotInfo LastInfo;
	const int32 Last = G->GetLastSlot();
	const bool bHasLast = Last >= 0 && G->GetSlotInfo(Last, LastInfo) && LastInfo.bValid;

	TSharedRef<SVerticalBox> Col = SNew(SVerticalBox);
	if (bHasLast)
	{
		Col->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
		[
			MakeButton(TEXT("SPIEL FORTSETZEN"), [this]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->MenuContinue();
			}, true, CButtonHot, 420.f)
		];
		Col->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CCard)).Padding(FMargin(12.f, 8.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Txt(FString::Printf(TEXT("SLOT %d  -  %s"), Last + 1, *G->FormatSlotLine(LastInfo, false)), 13.f, CText, true) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)[ Txt(FString::Printf(TEXT("%s  -  %s"), *G->FormatSlotLine(LastInfo, true), *MTAFmt::Date(LastInfo.SavedAt)), 12.f, CDim) ]
			]
		];
		Col->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 0.f, 0.f, 16.f)
		[
			MakeButton(TEXT("Spielstand loeschen"), [this, Last]()
			{
				PendingDeleteSlot = Last;
				RequestRebuild();
			}, true, CButtonDanger, 260.f)
		];
	}
	Col->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
	[
		MakeButton(TEXT("NEUES SPIEL"), [this]()
		{
			if (AMTAGameMode* G2 = GM.Get()) G2->MenuOpenNewGame();
		}, true, CButton, 420.f)
	];
	Col->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
	[
		MakeButton(TEXT("SPIELSTAENDE"), [this]()
		{
			if (AMTAGameMode* G2 = GM.Get()) G2->MenuOpenSlots();
		}, true, CButton, 420.f)
	];
	Col->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
	[
		MakeButton(TEXT("CREDITS"), [this]()
		{
			if (AMTAGameMode* G2 = GM.Get()) G2->MenuOpenCredits();
		}, true, CButton, 420.f)
	];
	Col->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
	[
		MakeButton(TEXT("EINSTELLUNGEN"), [this]()
		{
			if (AMTAGameMode* G2 = GM.Get()) G2->MenuOpenSettings();
		}, true, CButton, 420.f)
	];
	Col->AddSlot().AutoHeight()
	[
		MakeButton(TEXT("BEENDEN"), [this]()
		{
			if (AMTAGameMode* G2 = GM.Get()) G2->MenuQuit();
		}, true, CButtonDim, 420.f)
	];

	TSharedRef<SWidget> Base = SNew(SBorder)
		.BorderImage(WhiteBrush.Get())
		.BorderBackgroundColor(FSlateColor(FLinearColor(0.008f, 0.016f, 0.035f, 0.42f)))
		[
			SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(64.f, 52.f, 0.f, 0.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Txt(TEXT("MINE THE ASTEROIDS"), 50.f, CAccent, true) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 6.f)[ Txt(TEXT("UNREAL ENGINE 5 PORTIERUNG"), 16.f, CCyan, true) ]
				+ SVerticalBox::Slot().AutoHeight()[ Txt(TEXT("Asteroid 2037 XK  -  Raumstation NA-1  -  LMC Studio"), 13.f, CDim) ]
			]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(64.f, 40.f, 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(420.f)[ Col ]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(30.f, 0.f, 30.f, 26.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Txt(TEXT("WASD laufen - Maus umsehen - LMB abbauen - E interagieren - Q Werkzeug - 1-6 Werkzeug waehlen"), 12.f, CDim, false, ETextJustify::Center) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 2.f, 0.f, 0.f)[ Txt(TEXT("Shift sprinten - Leertaste springen/Jetpack - F Helmlampe - Esc/P Pause"), 12.f, CDim, false, ETextJustify::Center) ]
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 26.f, 24.f)
			[
				Txt(TEXT("v1.0  -  Port des Browser-Originals"), 11.f, CDim, false, ETextJustify::Right)
			]
		];
	return WithConfirm(Base);
}

TSharedRef<SWidget> FMTAGameUI::BuildSlots()
{
	AMTAGameMode* G = GM.Get();
	if (!G)
	{
		return SNew(SSpacer);
	}
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (int32 S = 0; S < mta::SaveSlots; ++S)
	{
		FMTASlotInfo Info;
		const bool bValid = G->GetSlotInfo(S, Info) && Info.bValid;
		TSharedRef<SVerticalBox> SlotInfo = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ Txt(FString::Printf(TEXT("SLOT %d"), S + 1), 18.f, CCyan, true) ];
		if (bValid)
		{
			SlotInfo->AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)[ Txt(G->FormatSlotLine(Info, false), 14.f, CText, true) ];
		}
		else
		{
			SlotInfo->AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)[ Txt(TEXT("Leer - kein Spielstand"), 14.f, CDim) ];
		}
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		Row->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)[ SlotInfo ];
		if (bValid)
		{
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(14.f, 0.f, 0.f, 0.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Txt(G->FormatSlotLine(Info, true), 13.f, CText) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)[ Txt(FString::Printf(TEXT("%s  -  %s%s"), *MTAFmt::Date(Info.SavedAt), *MTAFmt::Duration(Info.Playtime), Info.bCustom ? TEXT("  -  Eigenes Spiel") : TEXT("")), 12.f, CDim) ]
			];
		}
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(14.f, 0.f, 0.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
			[
				bValid
					? MakeButton(TEXT("LADEN"), [this, S]()
					{
						if (AMTAGameMode* G2 = GM.Get()) G2->SlotsPick(S);
					}, true, CButtonHot, 120.f)
					: MakeButton(TEXT("NEUES SPIEL"), [this, S]()
					{
						if (AMTAGameMode* G2 = GM.Get()) G2->SlotsPick(S);
					}, true, CButton, 150.f)
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				bValid
					? MakeButton(TEXT("LOESCHEN"), [this, S]()
					{
						PendingDeleteSlot = S;
						RequestRebuild();
					}, true, CButtonDanger, 130.f)
					: MakeButton(TEXT("-"), [this]() {}, false, CButtonDim, 130.f)
			]
		];
		List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
		[
			SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(bValid ? CCard : CDark)).Padding(FMargin(16.f, 12.f))[ Row ]
		];
	}

	TSharedRef<SWidget> Footer = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			MakeButton(TEXT("NEUES SPIEL IN FREIEM SLOT"), [this]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->SlotsNewGame();
			}, true, CButton, 280.f)
		]
		+ SHorizontalBox::Slot().FillWidth(1.f)[ SNew(SSpacer) ]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			MakeButton(TEXT("ZURUECK"), [this]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->BackToMainMenu();
			}, true, CButton, 160.f)
		];

	TSharedRef<SWidget> Base = Frame(TEXT("SPIELSTAENDE"), TEXT("Fuenf Slots - lade einen Spielstand oder starte in einem freien Slot ein neues Spiel."),
		SNew(SScrollBox) + SScrollBox::Slot()[ List ], Footer, 1120.f, 840.f);
	return WithConfirm(Base);
}

TSharedRef<SWidget> FMTAGameUI::BuildNewGame()
{
	AMTAGameMode* G = GM.Get();
	if (!G)
	{
		return SNew(SSpacer);
	}
	const int32 Selected = G->GetNewSlot();
	bool bSelectedOccupied = false;
	FMTASlotInfo SelInfo;
	if (G->GetSlotInfo(Selected, SelInfo) && SelInfo.bValid)
	{
		bSelectedOccupied = true;
	}

	TSharedRef<SHorizontalBox> SlotRow = SNew(SHorizontalBox);
	for (int32 S = 0; S < mta::SaveSlots; ++S)
	{
		FMTASlotInfo Info;
		const bool bValid = G->GetSlotInfo(S, Info) && Info.bValid;
		const bool bSel = (S == Selected);
		const FString Label = FString::Printf(TEXT("SLOT %d\n%s"), S + 1, bValid ? TEXT("BELEGT") : TEXT("FREI"));
		SlotRow->AddSlot().FillWidth(1.f).Padding(S == 0 ? 0.f : 8.f, 0.f, 0.f, 0.f)
		[
			MakeButton(Label, [this, S]()
			{
				if (AMTAGameMode* G2 = GM.Get())
				{
					G2->NewGameSelectSlot(S);
					G2->PlayUiClick();
				}
				RequestRebuild();
			}, true, bSel ? CButtonHot : CButton, 0.f)
		];
	}

	TSharedRef<SWidget> Body = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ Txt(TEXT("SPIELSTAND-SLOT"), 15.f, CCyan, true) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 4.f)[ SlotRow ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 12.f)
		[
			bSelectedOccupied
				? Txt(FString::Printf(TEXT("Achtung: Slot %d ist belegt. Ein neues Spiel ueberschreibt diesen Spielstand."), Selected + 1), 13.f, CBad, true)
				: Txt(FString::Printf(TEXT("Slot %d ist frei."), Selected + 1), 13.f, CDim)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
		[
			SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CCard)).Padding(FMargin(18.f, 14.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Txt(TEXT("STANDARDSPIEL"), 20.f, CGold, true) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 5.f, 0.f, 0.f)[ Txt(TEXT("Asteroid 2037 XK: 5.000.000 m3 Gestein. Einschlag der Erde in 90 Tagen, danach Vertragslaufzeit: 120 Tage pro Asteroid."), 14.f, CText) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 10.f)[ Txt(TEXT("Schwierigkeit Normal. Jeder weitere Asteroid hat mehr Gestein, alle 25 % Geld-Multiplikator und setzt Upgrades, Waren und Credits zurueck."), 13.f, CDim) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
				[
					MakeButton(TEXT("STANDARDSPIEL STARTEN"), [this]()
					{
						if (AMTAGameMode* G2 = GM.Get()) G2->NewGameStartStandard();
					}, true, CButtonHot, 320.f)
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CCard)).Padding(FMargin(18.f, 14.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Txt(TEXT("EIGENES SPIEL"), 20.f, CCyan, true) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 5.f, 0.f, 0.f)[ Txt(TEXT("Deadline (an/aus, 30 bis 365 Tage), Asteroidgroesse (100.000 bis 25.000.000 m3) und Schwierigkeit (Leicht, Normal, Schwer, Extrem) frei waehlen."), 14.f, CText) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 10.f)[ Txt(TEXT("Die Regeln gelten auch fuer alle folgenden Asteroiden."), 13.f, CDim) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
				[
					MakeButton(TEXT("EIGENES SPIEL KONFIGURIEREN"), [this]()
					{
						if (AMTAGameMode* G2 = GM.Get()) G2->NewGameOpenCustom();
					}, true, CButton, 320.f)
				]
			]
		];

	TSharedRef<SWidget> Footer = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f)[ SNew(SSpacer) ]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			MakeButton(TEXT("ZURUECK"), [this]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->BackToMainMenu();
			}, true, CButton, 160.f)
		];
	return Frame(TEXT("NEUES SPIEL"), TEXT("Waehle einen Spielstand-Slot und starte ein Standardspiel oder ein eigenes Spiel."), Body, Footer, 1080.f, 780.f);
}

TSharedRef<SWidget> FMTAGameUI::BuildCustom()
{
	AMTAGameMode* G = GM.Get();
	if (!G)
	{
		return SNew(SSpacer);
	}
	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	const TCHAR* Labels[4] = { TEXT("Deadline"), TEXT("Tage bis zum Ende"), TEXT("Asteroidgroesse"), TEXT("Schwierigkeit") };
	for (int32 Row = 0; Row < 4; ++Row)
	{
		const int32 R = Row;
		Rows->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
		[
			SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CCard)).Padding(FMargin(16.f, 12.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Txt(Labels[Row], 17.f, CText, true) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 10.f, 0.f)[ Txt(G->GetCustomHint(Row), 13.f, CDim) ]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f, 0.f)
				[
					SNew(SBox).WidthOverride(210.f)[ Txt(G->GetCustomValue(Row), 17.f, CGold, true, ETextJustify::Center) ]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 6.f, 0.f)
				[
					MakeButton(TEXT("<"), [this, R]()
					{
						if (AMTAGameMode* G2 = GM.Get()) G2->AdjustCustom(R, -1);
						RequestRebuild();
					}, true, CButton, 44.f)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					MakeButton(TEXT(">"), [this, R]()
					{
						if (AMTAGameMode* G2 = GM.Get()) G2->AdjustCustom(R, 1);
						RequestRebuild();
					}, true, CButton, 44.f)
				]
			]
		];
	}

	TSharedRef<SWidget> Footer = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Txt(FString::Printf(TEXT("Spielstand-Slot: %d"), G->GetNewSlot() + 1), 14.f, CDim, true) ]
		+ SHorizontalBox::Slot().FillWidth(1.f)[ SNew(SSpacer) ]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
		[
			MakeButton(TEXT("EIGENES SPIEL STARTEN"), [this]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->CustomStart();
			}, true, CButtonHot, 280.f)
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			MakeButton(TEXT("ZURUECK"), [this]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->CustomBack();
			}, true, CButton, 160.f)
		];
	return Frame(TEXT("EIGENES SPIEL"), TEXT("Deadline, Groesse und Schwierigkeit - der Rest bleibt wie im Standardspiel."),
		SNew(SScrollBox) + SScrollBox::Slot()[ Rows ], Footer, 1000.f, 760.f);
}

TSharedRef<SWidget> FMTAGameUI::BuildCredits()
{
	const TCHAR* Lines[] = {
		TEXT("MINE THE ASTEROIDS - Ein Projekt von Luis D. (LMC Studio)"),
		TEXT(""),
		TEXT("LMC Studio: Luis D. (Founder) - Eliah Z. (Co-Founder) - Leander H. (Co-Founder)"),
		TEXT(""),
		TEXT("Original: Browser-Spiel mit Three.js/WebGL, MIT-Lizenz - github.com/luistico12/mine-the-asteroids"),
		TEXT(""),
		TEXT("Diese Unreal-Engine-5-Version ist eine komplette Neuumsetzung in C++. Das alte Repository bleibt unveraendert."),
		TEXT(""),
		TEXT("3D: prozedurale Asteroiden-Oberflaeche (Cube-Sphere, 96 Chunks), Lander, Raumstation NA-1 mit 27 Geschuetzmontagen, Stationsinneres, Erde und Sternenfeld - gebaut aus Engine-BasicShapes."),
		TEXT("UI: Slate, vollstaendig in C++ aufgebaut. Sound: prozedurale PCM-Synthese ohne Audiodateien."),
		TEXT("Schriften in dieser Version: Unreal-Standardschriften."),
		TEXT(""),
		TEXT("Original-Assets und Bibliotheken: Three.js (MIT), Baloo 2 und Nunito (SIL OFL 1.1), Kenney Planets / Space Kit / Rock Assets (CC0)."),
		TEXT("Die Steam-Seite zu No Asteroids diente nur als Analyse-Referenz - es wurden keine Dateien daraus uebernommen."),
		TEXT(""),
		TEXT("Ermoeglicht durch Freebuff von Codebuff - kostenlos, ohne Tracking, Open Source."),
		TEXT("Lizenz dieses Ports: MIT (siehe LICENSE)."),
		TEXT(""),
		TEXT("Danke fuers Spielen!")
	};
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	for (const TCHAR* Line : Lines)
	{
		Box->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[ Txt(Line, 14.f, CText) ];
	}
	TSharedRef<SWidget> Footer = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f)[ SNew(SSpacer) ]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			MakeButton(TEXT("ZURUECK"), [this]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->BackToMainMenu();
			}, true, CButton, 160.f)
		];
	return Frame(TEXT("CREDITS"), TEXT("Mine the Asteroids - vom Browser auf Unreal Engine 5"), SNew(SScrollBox) + SScrollBox::Slot()[ Box ], Footer, 1020.f, 800.f);
}

TSharedRef<SWidget> FMTAGameUI::BuildSettings()
{
	AMTAGameMode* G = GM.Get();
	if (!G)
	{
		return SNew(SSpacer);
	}
	const TCHAR* TabNames[4] = { TEXT("Grafik"), TEXT("Audio"), TEXT("Steuerung"), TEXT("Tastenbelegung") };
	TSharedRef<SHorizontalBox> Tabs = SNew(SHorizontalBox);
	for (int32 I = 0; I < 4; ++I)
	{
		const int32 TabIdx = I;
		Tabs->AddSlot().FillWidth(1.f).Padding(I == 0 ? 0.f : 8.f, 0.f, 0.f, 0.f)
		[
			MakeButton(TabNames[I], [this, TabIdx]()
			{
				SettingsTab = TabIdx;
				if (AMTAGameMode* G2 = GM.Get()) G2->PlayUiClick();
				RequestRebuild();
			}, true, SettingsTab == I ? CButtonHot : CButton, 0.f)
		];
	}

	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	if (SettingsTab >= 0 && SettingsTab <= 2)
	{
		const int32 RowCount = SettingsTab == 0 ? 5 : (SettingsTab == 1 ? 2 : 3);
		for (int32 Row = 0; Row < RowCount; ++Row)
		{
			const int32 Tab = SettingsTab;
			const int32 R = Row;
			Rows->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CCard)).Padding(FMargin(16.f, 11.f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Txt(G->GetSettingLabel(Tab, Row), 16.f, CText, true) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f, 0.f)
					[
						SNew(SBox).WidthOverride(190.f)[ Txt(G->GetSettingValue(Tab, Row), 15.f, CGold, true, ETextJustify::Center) ]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 6.f, 0.f)
					[
						MakeButton(TEXT("<"), [this, Tab, R]()
						{
							if (AMTAGameMode* G2 = GM.Get()) G2->ChangeSetting(Tab, R, -1);
							RequestRebuild();
						}, true, CButton, 44.f)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						MakeButton(TEXT(">"), [this, Tab, R]()
						{
							if (AMTAGameMode* G2 = GM.Get()) G2->ChangeSetting(Tab, R, 1);
							RequestRebuild();
						}, true, CButton, 44.f)
					]
				]
			];
		}
	}
	else
	{
		const TCHAR* Help[] = {
			TEXT("W / A / S / D oder Pfeiltasten  -  Laufen"),
			TEXT("Leertaste (halten)  -  Springen / Jetpack"),
			TEXT("Linke Umschalttaste  -  Sprinten"),
			TEXT("Linke Maustaste (halten)  -  Abbauen"),
			TEXT("Q oder Mausrad  -  Werkzeug wechseln"),
			TEXT("1 bis 6  -  Werkzeug direkt waehlen"),
			TEXT("E  -  Interagieren (Lander-Luke, Terminals, Bett)"),
			TEXT("F  -  Helmlampe an/aus"),
			TEXT("Esc oder P  -  Pause bzw. Menue schliessen")
		};
		for (const TCHAR* Line : Help)
		{
			Rows->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CCard)).Padding(FMargin(16.f, 9.f))[ Txt(Line, 15.f, CText, true) ]
			];
		}
		Rows->AddSlot().AutoHeight().Padding(0.f, 10.f, 0.f, 0.f)
		[
			Txt(TEXT("Die Mausempfindlichkeit stellst du unter Steuerung ein. An der Lander-Luke bringt E dich zur Raumstation NA-1 - dort verkaufst, kaufst und schlaefst du."), 13.f, CDim)
		];
	}

	TSharedRef<SWidget> Footer = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			MakeButton(TEXT("STANDARDWERTE"), [this]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->ResetSettings();
				RequestRebuild();
			}, true, CButton, 200.f)
		]
		+ SHorizontalBox::Slot().FillWidth(1.f)[ SNew(SSpacer) ]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			MakeButton(TEXT("ZURUECK"), [this]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->CloseSettings();
			}, true, CButton, 160.f)
		];

	TSharedRef<SWidget> Body = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)[ Tabs ]
		+ SVerticalBox::Slot().FillHeight(1.f)[ SNew(SScrollBox) + SScrollBox::Slot()[ Rows ] ];
	return Frame(TEXT("EINSTELLUNGEN"), TEXT("Aenderungen werden sofort uebernommen und gespeichert."), Body, Footer, 1000.f, 800.f);
}

TSharedRef<SWidget> FMTAGameUI::BuildPause()
{
	AMTAGameMode* G = GM.Get();
	if (!G)
	{
		return SNew(SSpacer);
	}
	const mta::FState& St = G->GetStateRef();
	const mta::FLevelStats Stats = G->GetStatsNow();
	const FClock Clk = G->GetClockNow();
	const int32 Total = FMath::Max(1, G->GetTotalNow());
	const int32 Pct = FMath::RoundToInt(FMath::Clamp(St.Progress / double(Total), 0.0, 1.0) * 100.0);
	FString DeadlineLine;
	if (Clk.ImpactIn)
	{
		DeadlineLine = FString::Printf(TEXT("%s in %d Tagen"), mta::RunIsImpact(St) ? TEXT("Einschlag") : TEXT("Vertragsende"), *Clk.ImpactIn);
	}
	else
	{
		DeadlineLine = TEXT("ohne Deadline");
	}
	const double CargoKg = mta::CargoWeight(St, false);
	const double CargoMax = mta::CargoMaxFor(Stats, St.ToolIndex);
	const double CargoValue = mta::CargoValueOf(St, Stats.SellMul, Clk.Day) + mta::ShipCargoValue(St, Clk.Day, Stats.ContractMul);

	TSharedRef<SVerticalBox> StatsBox = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 5.f)[ Txt(FString::Printf(TEXT("Tag %d  -  %s  -  Asteroid %d"), Clk.Day, *DeadlineLine, St.AsteroidLevel + 1), 16.f, CGold, true) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 5.f)[ Txt(FString::Printf(TEXT("Fortschritt: %s / %s m3 (%d %%)"), *MTAFmt::Int(St.Progress), *MTAFmt::Int(double(Total)), Pct), 15.f, CText) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 5.f)[ Txt(FString::Printf(TEXT("Credits: %s cr  -  Fracht: %s / %s kg  -  Frachtwert: %s cr"), *MTAFmt::Int(St.Credits), *MTAFmt::Kg(CargoKg), *MTAFmt::Kg(CargoMax), *MTAFmt::Int(CargoValue)), 15.f, CText) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 5.f)[ Txt(FString::Printf(TEXT("Schiffslager: %s / %s kg"), *MTAFmt::Kg(mta::ShipCargoKg(St)), *MTAFmt::Kg(Stats.ShipHoldKg)), 15.f, CText) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 5.f)[ Txt(FString::Printf(TEXT("Spielzeit: %s  -  Abgebaut: %s m3  -  Verkauft: %s Einheiten"), *MTAFmt::Duration(St.Stats.Playtime), *MTAFmt::Int(St.Stats.Dug), *MTAFmt::Int(St.Stats.Sold)), 15.f, CText) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 5.f)[ Txt(FString::Printf(TEXT("Tode: %d  -  Verlorene Fracht: %s kg  -  Verdient: %s cr"), St.Stats.Deaths, *MTAFmt::Kg(St.Stats.LostCargo), *MTAFmt::Int(St.Stats.Earned)), 15.f, CText) ];

	TSharedRef<SWidget> Body = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CCard)).Padding(FMargin(18.f, 14.f))[ StatsBox ]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
		[
			Txt(FString::Printf(TEXT("Speichern & Hauptmenue legt den Spielstand in Slot %d ab. Die Taste Esc setzt das Spiel fort."), St.Slot + 1), 13.f, CDim)
		];

	TSharedRef<SWidget> Footer = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f)[ SNew(SSpacer) ]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
		[
			MakeButton(TEXT("SPEICHERN & HAUPTMENUE"), [this]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->PauseSaveToMenu();
			}, true, CButton, 280.f)
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
		[
			MakeButton(TEXT("EINSTELLUNGEN"), [this]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->PauseOpenSettings();
			}, true, CButton, 190.f)
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			MakeButton(TEXT("WEITER"), [this]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->PauseResume();
			}, true, CButtonHot, 160.f)
		];
	return Frame(TEXT("PAUSE"), TEXT("Das Spiel steht still."), Body, Footer, 920.f, 660.f);
}

// ===========================================================================
// Station terminals
// ===========================================================================
TSharedRef<SWidget> FMTAGameUI::MakeUpgradeRow(int32 UpgradeIndex)
{
	AMTAGameMode* G = GM.Get();
	FUpgradeRowView R;
	if (!G || !G->GetUpgradeRow(UpgradeIndex, R))
	{
		return SNew(SSpacer);
	}
	const bool bLocked = !R.bUnlocked;
	FString NameLine = bLocked ? FString(TEXT("???")) : R.Name;
	if (!bLocked && R.Max > 1)
	{
		NameLine += FString::Printf(TEXT("  (Stufe %d/%d)"), R.Level, R.Max);
	}

	TSharedRef<SVerticalBox> Left = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ Txt(NameLine, 16.f, bLocked ? CDim : CText, true) ];
	if (bLocked)
	{
		Left->AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)[ Txt(FString::Printf(TEXT("Gesperrt - %s"), R.Requirement.IsEmpty() ? TEXT("Voraussetzung fehlt") : *R.Requirement), 13.f, CGold) ];
	}
	else
	{
		Left->AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)[ Txt(R.Desc, 13.f, CDim) ];
		if (!R.NowText.IsEmpty())
		{
			Left->AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)[ Txt(FString::Printf(TEXT("Aktuell: %s"), *R.NowText), 12.f, CText) ];
		}
		if (R.bMaxed)
		{
			Left->AddSlot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)[ Txt(TEXT("Maximum erreicht."), 12.f, CGold, true) ];
		}
		else if (!R.NextText.IsEmpty())
		{
			Left->AddSlot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)[ Txt(FString::Printf(TEXT("Naechste Stufe: %s"), *R.NextText), 12.f, CGood) ];
		}
	}

	const FLinearColor ButtonTint = (bLocked || R.bMaxed) ? CButtonDim : (R.bAffordable ? CButtonHot : CButtonDim);
	TSharedRef<SVerticalBox> Right = SNew(SVerticalBox);
	if (!bLocked && !R.bMaxed)
	{
		Right->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 5.f)[ Txt(FString::Printf(TEXT("Kosten: %s"), *R.CostText), 13.f, CGold, true, ETextJustify::Center) ];
	}
	Right->AddSlot().AutoHeight()
	[
		MakeButton(R.ButtonText, [this, UpgradeIndex]()
		{
			if (AMTAGameMode* G2 = GM.Get())
			{
				G2->BuyUpgradeIndex(UpgradeIndex);
			}
			RequestRebuild();
		}, R.bUnlocked && !R.bMaxed && R.bAffordable, ButtonTint, 180.f)
	];

	return SNew(SBorder)
		.BorderImage(WhiteBrush.Get())
		.BorderBackgroundColor(FSlateColor(bLocked ? CDark : CCard))
		.Padding(FMargin(14.f, 10.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(0.f, 0.f, 14.f, 0.f)[ Left ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Right ]
		];
}

TSharedRef<SWidget> FMTAGameUI::BuildStation(EMTAOverlay Which)
{
	AMTAGameMode* G = GM.Get();
	if (!G)
	{
		return SNew(SSpacer);
	}
	const mta::FState& St = G->GetStateRef();
	const mta::FLevelStats Stats = G->GetStatsNow();
	const int32 Day = G->GetDayNow();

	FString Title;
	FString SectionTitle;
	FString SectionHint;
	mta::EUpgradeCategory Category = mta::EUpgradeCategory::Tools;
	switch (Which)
	{
	case EMTAOverlay::Trade: Title = TEXT("HANDELSTERMINAL"); break;
	case EMTAOverlay::Warehouse:
		Title = TEXT("LAGERTERMINAL");
		SectionTitle = TEXT("LADERAUM & VERDICHTER");
		SectionHint = TEXT("Mehr Platz im Schiffslager und bessere Ausbeute fuer die Bordgeschuetze.");
		Category = mta::EUpgradeCategory::Cargo;
		break;
	case EMTAOverlay::Workshop:
		Title = TEXT("WERKSTATTTERMINAL");
		SectionTitle = TEXT("WERKZEUGE & AUSRUESTUNG");
		SectionHint = TEXT("Neue Werkzeuge werden nach dem Kauf sofort ausgeruestet. Tank- und Kraft-Upgrades verbessern alle Werkzeuge.");
		Category = mta::EUpgradeCategory::Tools;
		break;
	case EMTAOverlay::Suit:
		Title = TEXT("ANZUGTERMINAL");
		SectionTitle = TEXT("ANZUG & LEBENSERHALTUNG");
		SectionHint = TEXT("Mehr Sauerstoff, laengerer Atem, mehr Jetpack-Schub und bessere Ueberlebenswerte.");
		Category = mta::EUpgradeCategory::Suit;
		break;
	case EMTAOverlay::Shipyard:
		Title = TEXT("SCHIFFSWERFT");
		SectionTitle = TEXT("SCHIFF, GESCHUETZE & CREW");
		SectionHint = TEXT("Bordgeschuetze foerdern automatisch Gestein und Erz, waehrend du auf dem Asteroiden oder an Bord bist.");
		Category = mta::EUpgradeCategory::Ship;
		break;
	default: Title = TEXT("TERMINAL"); break;
	}
	const FString Subtitle = FString::Printf(TEXT("Tag %d  -  %s cr  -  Schiffslager %s / %s kg"), Day, *MTAFmt::Int(St.Credits), *MTAFmt::Kg(mta::ShipCargoKg(St)), *MTAFmt::Kg(Stats.ShipHoldKg));

	struct FTabDef { EMTAOverlay Overlay; const TCHAR* Label; };
	const FTabDef Tabs[5] = {
		{ EMTAOverlay::Trade, TEXT("HANDEL") },
		{ EMTAOverlay::Warehouse, TEXT("LAGER") },
		{ EMTAOverlay::Workshop, TEXT("WERKSTATT") },
		{ EMTAOverlay::Suit, TEXT("ANZUG") },
		{ EMTAOverlay::Shipyard, TEXT("SCHIFFSWERFT") }
	};
	TSharedRef<SHorizontalBox> TabRow = SNew(SHorizontalBox);
	for (int32 I = 0; I < 5; ++I)
	{
		const EMTAOverlay Target = Tabs[I].Overlay;
		TabRow->AddSlot().FillWidth(1.f).Padding(I == 0 ? 0.f : 8.f, 0.f, 0.f, 0.f)
		[
			MakeButton(Tabs[I].Label, [this, Target]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->SwitchStation(Target);
			}, true, Target == Which ? CButtonHot : CButton, 0.f)
		];
	}

	TSharedRef<SWidget> Inner = SNew(SSpacer);
	if (Which == EMTAOverlay::Trade)
	{
		TSharedRef<SVerticalBox> Left = SNew(SVerticalBox);
		Left->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[ Txt(TEXT("DEIN FRACHTRAUM"), 16.f, CCyan, true) ];
		bool bAnySuit = false;
		for (int32 I = 0; I < mta::ItemCount; ++I)
		{
			const int32 N = St.Cargo[I];
			if (N <= 0) continue;
			bAnySuit = true;
			const double Price = mta::CargoSuitPrice(St, Stats, Day, I);
			const double Value = Price * double(N);
			Left->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CCard)).Padding(FMargin(12.f, 8.f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Txt(FString::Printf(TEXT("%d x %s"), N, UTF8_TO_TCHAR(mta::Items()[I].Name)), 15.f, CText, true) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Txt(FString::Printf(TEXT("Einzel %s cr  -  Wert %s cr"), *MTAFmt::Int(Price), *MTAFmt::Int(Value)), 14.f, CGold, true) ]
				]
			];
		}
		if (!bAnySuit)
		{
			Left->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)[ Txt(TEXT("Dein Frachtraum ist leer."), 14.f, CDim) ];
		}
		Left->AddSlot().AutoHeight().Padding(0.f, 10.f, 0.f, 6.f)[ Txt(TEXT("SCHIFFSLAGER"), 16.f, CCyan, true) ];
		bool bAnyShip = false;
		for (int32 I = 0; I < mta::ItemCount; ++I)
		{
			const int32 N = St.ShipCargo[I];
			if (N <= 0) continue;
			bAnyShip = true;
			const double Price = mta::ShipDayPrice(I, Day, Stats.ContractMul);
			const double Value = Price * double(N);
			Left->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CCard)).Padding(FMargin(12.f, 8.f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Txt(FString::Printf(TEXT("%d x %s"), N, UTF8_TO_TCHAR(mta::Items()[I].Name)), 15.f, CText, true) ]
						+ SVerticalBox::Slot().AutoHeight()[ Txt(FString::Printf(TEXT("Einzel %s cr  -  Wert %s cr"), *MTAFmt::Int(Price), *MTAFmt::Int(Value)), 13.f, CGold) ]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
					[
						MakeButton(TEXT("POSTEN VERKAUFEN"), [this, I]()
						{
							if (AMTAGameMode* G2 = GM.Get()) G2->SellShipLot(I);
							RequestRebuild();
						}, true, CButtonHot, 170.f)
					]
				]
			];
		}
		if (!bAnyShip)
		{
			Left->AddSlot().AutoHeight()[ Txt(TEXT("Das Schiffslager ist leer - die Bordgeschuetze foerdern automatisch hinein."), 14.f, CDim) ];
		}

		const double SuitValue = mta::CargoValueOf(St, Stats.SellMul, Day);
		const double ShipValue = mta::ShipCargoValue(St, Day, Stats.ContractMul);
		const double TotalValue = SuitValue + ShipValue;
		bool bHasGoods = false;
		for (int32 I = 0; I < mta::ItemCount; ++I)
		{
			if (St.Cargo[I] > 0 || St.ShipCargo[I] > 0)
			{
				bHasGoods = true;
				break;
			}
		}
		TSharedRef<SWidget> Summary = SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CCard)).Padding(FMargin(18.f, 16.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Txt(TEXT("VERKAUFSZUSAMMENFASSUNG"), 17.f, CCyan, true) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f, 0.f, 4.f)[ Txt(FString::Printf(TEXT("Frachtraum:  %s cr"), *MTAFmt::Int(SuitValue)), 15.f, CText) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)[ Txt(FString::Printf(TEXT("Schiffslager:  %s cr"), *MTAFmt::Int(ShipValue)), 15.f, CText) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)[ Txt(FString::Printf(TEXT("GESAMT:  %s cr"), *MTAFmt::Int(TotalValue)), 24.f, CGold, true) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
				[
					MakeButton(TEXT("ALLES VERKAUFEN"), [this]()
					{
						if (AMTAGameMode* G2 = GM.Get())
						{
							G2->SellAll();
						}
						RequestRebuild();
					}, bHasGoods, bHasGoods ? CButtonHot : CButtonDim, 0.f)
				]
				+ SVerticalBox::Slot().AutoHeight()[ Txt(TEXT("Die Handelsrakete startet Richtung Erde. Der Erloes wird sofort gutgeschrieben. Die Tagespreise aendern sich mit jedem Tag."), 13.f, CDim) ]
			];

		Inner = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.56f)[ SNew(SScrollBox) + SScrollBox::Slot()[ Left ] ]
			+ SHorizontalBox::Slot().FillWidth(0.44f).Padding(18.f, 0.f, 0.f, 0.f)[ Summary ];
	}
	else
	{
		TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
		if (Which == EMTAOverlay::Warehouse)
		{
			List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[ Txt(TEXT("SCHIFFSLAGER - POSTEN"), 16.f, CCyan, true) ];
			bool bAnyShip = false;
			for (int32 I = 0; I < mta::ItemCount; ++I)
			{
				const int32 N = St.ShipCargo[I];
				if (N <= 0) continue;
				bAnyShip = true;
				const double Price = mta::ShipDayPrice(I, Day, Stats.ContractMul);
				List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
				[
					SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CCard)).Padding(FMargin(12.f, 8.f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Txt(FString::Printf(TEXT("%d x %s  -  Wert %s cr"), N, UTF8_TO_TCHAR(mta::Items()[I].Name), *MTAFmt::Int(Price * double(N))), 15.f, CText, true) ]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							MakeButton(TEXT("POSTEN VERKAUFEN"), [this, I]()
							{
								if (AMTAGameMode* G2 = GM.Get()) G2->SellShipLot(I);
								RequestRebuild();
							}, true, CButtonHot, 170.f)
						]
					]
				];
			}
			if (!bAnyShip)
			{
				List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ Txt(TEXT("Das Schiffslager ist leer - die Bordgeschuetze foerdern automatisch hinein."), 14.f, CDim) ];
			}
			List->AddSlot().AutoHeight().Padding(0.f, 10.f, 0.f, 6.f)[ Txt(SectionTitle, 16.f, CCyan, true) ];
			List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ Txt(SectionHint, 13.f, CDim) ];
		}
		else
		{
			List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[ Txt(SectionTitle, 16.f, CCyan, true) ];
			List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ Txt(SectionHint, 13.f, CDim) ];
		}
		TArray<int32> Indices;
		G->GetVisibleUpgradeIndices(Category, Indices);
		for (int32 Idx : Indices)
		{
			List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ MakeUpgradeRow(Idx) ];
		}
		if (Indices.Num() == 0)
		{
			List->AddSlot().AutoHeight()[ Txt(TEXT("Keine Eintraege verfuegbar."), 14.f, CDim) ];
		}
		Inner = SNew(SScrollBox) + SScrollBox::Slot()[ List ];
	}

	TSharedRef<SWidget> Body = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)[ TabRow ]
		+ SVerticalBox::Slot().FillHeight(1.f)[ Inner ];

	TSharedRef<SWidget> Footer = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Txt(FString::Printf(TEXT("Credits: %s cr"), *MTAFmt::Int(St.Credits)), 15.f, CGold, true) ]
		+ SHorizontalBox::Slot().FillWidth(1.f)[ SNew(SSpacer) ]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			MakeButton(TEXT("ZURUECK ZUR STATION"), [this]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->CloseStation();
			}, true, CButton, 260.f)
		];
	return Frame(Title, Subtitle, Body, Footer, 1180.f, 850.f);
}

// ===========================================================================
// Win / fail / timed overlays
// ===========================================================================
TSharedRef<SWidget> FMTAGameUI::BuildWin()
{
	AMTAGameMode* G = GM.Get();
	if (!G)
	{
		return SNew(SSpacer);
	}
	const mta::FState& St = G->GetStateRef();
	const int32 Level = St.AsteroidLevel;
	const int32 NextLevel = Level + 1;
	const double Base = St.Custom ? double(St.Custom->SizeM3) : mta::AsteroidTotal;
	const double NextTotal = FMath::FloorToDouble(Base * (1.0 + 0.5 * double(NextLevel)) + 0.5);
	const double NextMult = mta::MoneyMultiplier(NextLevel);
	const double CargoLeft = mta::CargoWeight(St, false) + mta::ShipCargoKg(St);

	TSharedRef<SWidget> Body = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
		[
			Txt(FString::Printf(TEXT("Asteroid %d ist vollstaendig abgebaut. %s"), Level + 1, (CargoLeft > 0.001 ? TEXT("Deine restliche Fracht wird beim Sprung nicht mitgenommen.") : TEXT("Die Erde ist sicher."))), 16.f, CText)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
		[
			SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CCard)).Padding(FMargin(18.f, 14.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)[ Txt(FString::Printf(TEXT("Fortschritt: %s / %s m3 (100 %%)"), *MTAFmt::Int(St.Progress), *MTAFmt::Int(double(G->GetTotalNow()))), 15.f, CText) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)[ Txt(FString::Printf(TEXT("Credits: %s cr  -  davon verdient: %s cr"), *MTAFmt::Int(St.Credits), *MTAFmt::Int(St.Stats.Earned)), 15.f, CText) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)[ Txt(FString::Printf(TEXT("Abgebaut: %s m3 (davon durch Geschuetze: %s m3)"), *MTAFmt::Int(St.Stats.Dug), *MTAFmt::Int(St.Stats.ShipDug)), 15.f, CText) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)[ Txt(FString::Printf(TEXT("Verkauft: %s Einheiten  -  Spielzeit: %s"), *MTAFmt::Int(St.Stats.Sold), *MTAFmt::Duration(St.Stats.Playtime)), 15.f, CText) ]
				+ SVerticalBox::Slot().AutoHeight()[ Txt(FString::Printf(TEXT("Tode: %d  -  Verlorene Fracht: %s kg"), St.Stats.Deaths, *MTAFmt::Kg(St.Stats.LostCargo)), 15.f, CText) ]
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CDark)).Padding(FMargin(18.f, 14.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Txt(TEXT("NAECHSTER ASTEROID"), 18.f, CViolet, true) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)[ Txt(FString::Printf(TEXT("Asteroid %d: %s m3 Gestein  -  Geld-Multiplikator x%s"), NextLevel + 1, *MTAFmt::Int(NextTotal), *MTAFmt::Mult(NextMult)), 17.f, CGold, true) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)[ Txt(TEXT("Credits, Upgrades und Waren werden zurueckgesetzt - nur der Geld-Multiplikator bleibt. Loch graebst du wieder mit der Spitzhacke."), 14.f, CDim) ]
			]
		];

	TSharedRef<SWidget> Footer = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			MakeButton(TEXT("HAUPTMENUE"), [this]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->WinToMenu();
			}, true, CButton, 170.f)
		]
		+ SHorizontalBox::Slot().FillWidth(1.f)[ SNew(SSpacer) ]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			MakeButton(TEXT("WEITER ZUM NAECHSTEN ASTEROIDEN"), [this]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->WinNext();
			}, true, CButtonHot, 360.f)
		];
	return Frame(TEXT("ASTEROID ABGEBAUT"), TEXT("Vertrag erfuellt!"), Body, Footer, 940.f, 700.f);
}

TSharedRef<SWidget> FMTAGameUI::BuildFail()
{
	AMTAGameMode* G = GM.Get();
	if (!G)
	{
		return SNew(SSpacer);
	}
	const mta::FState& St = G->GetStateRef();
	const int32 Total = FMath::Max(1, G->GetTotalNow());
	const int32 Pct = FMath::RoundToInt(FMath::Clamp(St.Progress / double(Total), 0.0, 1.0) * 100.0);
	const bool bImpact = mta::RunIsImpact(St) && St.AsteroidLevel == 0;
	const FString Story = bImpact
		? FString(TEXT("Der Einschlag auf der Erde konnte nicht verhindert werden - der Asteroid wurde nicht rechtzeitig abgebaut."))
		: FString(TEXT("Die Vertragslaufzeit ist abgelaufen, bevor der Asteroid abgebaut war."));

	TSharedRef<SWidget> Body = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)[ Txt(Story, 16.f, CText) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
		[
			SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CCard)).Padding(FMargin(18.f, 14.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)[ Txt(FString::Printf(TEXT("Asteroid %d  -  Fortschritt: %s / %s m3 (%d %%)"), St.AsteroidLevel + 1, *MTAFmt::Int(St.Progress), *MTAFmt::Int(double(Total)), Pct), 15.f, CText) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)[ Txt(FString::Printf(TEXT("Abgebaut: %s m3  -  Credits: %s cr"), *MTAFmt::Int(St.Stats.Dug), *MTAFmt::Int(St.Credits)), 15.f, CText) ]
				+ SVerticalBox::Slot().AutoHeight()[ Txt(FString::Printf(TEXT("Spielzeit: %s  -  Tode: %d"), *MTAFmt::Duration(St.Stats.Playtime), St.Stats.Deaths), 15.f, CText) ]
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			Txt(G->CanFailRetry()
				? FString(TEXT("Dieser Ausgang wurde nicht gespeichert. Lade den letzten Spielstand oder kehre ins Hauptmenue zurueck."))
				: FString(TEXT("Dieser Ausgang wurde nicht gespeichert. Im Hauptmenue kannst du ein neues Spiel starten.")), 13.f, CDim)
		];

	TSharedRef<SHorizontalBox> FooterBox = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f)[ SNew(SSpacer) ];
	if (G->CanFailRetry())
	{
		FooterBox->AddSlot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
		[
			MakeButton(TEXT("LETZTEN SPIELSTAND LADEN"), [this]()
			{
				if (AMTAGameMode* G2 = GM.Get()) G2->FailRetry();
			}, true, CButtonHot, 300.f)
		];
	}
	FooterBox->AddSlot().AutoWidth()
	[
		MakeButton(TEXT("HAUPTMENUE"), [this]()
		{
			if (AMTAGameMode* G2 = GM.Get()) G2->FailToMenu();
		}, true, CButton, 180.f)
	];
	return Frame(TEXT("VERTRAG GESCHEITERT"), TEXT("Die Deadline ist abgelaufen."), Body, FooterBox, 880.f, 620.f);
}

TSharedRef<SWidget> FMTAGameUI::BuildSleep()
{
	return SNew(SBorder)
		.BorderImage(WhiteBrush.Get())
		.BorderBackgroundColor(FSlateColor(FLinearColor(0.008f, 0.014f, 0.035f, 0.97f)))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(820.f).HeightOverride(460.f)
			[
				SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CPanel)).Padding(FMargin(34.f, 28.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Txt(TEXT("GUTE NACHT"), 40.f, CCyan, true, ETextJustify::Center) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 8.f, 0.f, 22.f)[ Txt(TEXT("Der Miner schlaeft eine Runde. Luft und Jetpack werden aufgefuellt."), 15.f, CDim, false, ETextJustify::Center) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 16.f)
					[
						SAssignNew(ModeLine1Text, STextBlock).Text(FText::GetEmpty()).Font(Font(24.f, true)).ColorAndOpacity(FSlateColor(CCyan)).Justification(ETextJustify::Center)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 16.f)
					[
						SNew(SBox).WidthOverride(520.f).HeightOverride(14.f)
						[
							SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(FLinearColor(0.02f, 0.03f, 0.055f, 0.95f)))
							[
								SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Fill)
								[
									SAssignNew(ModeBarFill, SBox).WidthOverride(0.f).HeightOverride(14.f)
									[
										SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CCyan))
									]
								]
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SAssignNew(ModeLine2Text, STextBlock).Text(FText::GetEmpty()).Font(Font(14.f, false)).ColorAndOpacity(FSlateColor(CDim)).Justification(ETextJustify::Center)
					]
				]
			]
		];
}

TSharedRef<SWidget> FMTAGameUI::BuildRespawn()
{
	return SNew(SBorder)
		.BorderImage(WhiteBrush.Get())
		.BorderBackgroundColor(FSlateColor(FLinearColor(0.09f, 0.015f, 0.015f, 0.97f)))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(820.f).HeightOverride(440.f)
			[
				SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(FLinearColor(0.055f, 0.02f, 0.025f, 0.98f))).Padding(FMargin(34.f, 28.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Txt(TEXT("SAUERSTOFF LEER"), 44.f, CBad, true, ETextJustify::Center) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 8.f, 0.f, 22.f)[ Txt(TEXT("Der Anzug hat abgeschaltet. Du wachst an der Lander-Luke wieder auf."), 15.f, CDim, false, ETextJustify::Center) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 16.f)
					[
						SAssignNew(ModeLine1Text, STextBlock).Text(FText::GetEmpty()).Font(Font(22.f, true)).ColorAndOpacity(FSlateColor(CBad)).Justification(ETextJustify::Center)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 16.f)
					[
						SNew(SBox).WidthOverride(520.f).HeightOverride(14.f)
						[
							SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(FLinearColor(0.02f, 0.03f, 0.055f, 0.95f)))
							[
								SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Fill)
								[
									SAssignNew(ModeBarFill, SBox).WidthOverride(0.f).HeightOverride(14.f)
									[
										SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CBad))
									]
								]
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SAssignNew(ModeLine2Text, STextBlock).Text(FText::GetEmpty()).Font(Font(17.f, true)).ColorAndOpacity(FSlateColor(CGold)).Justification(ETextJustify::Center)
					]
				]
			]
		];
}

TSharedRef<SWidget> FMTAGameUI::BuildWormhole()
{
	return SNew(SBorder)
		.BorderImage(WhiteBrush.Get())
		.BorderBackgroundColor(FSlateColor(FLinearColor(0.03f, 0.01f, 0.075f, 0.98f)))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(880.f).HeightOverride(460.f)
			[
				SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(FLinearColor(0.055f, 0.035f, 0.11f, 0.98f))).Padding(FMargin(34.f, 28.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Txt(TEXT("WURMLOCHSPRUNG"), 44.f, CViolet, true, ETextJustify::Center) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 8.f, 0.f, 22.f)[ Txt(TEXT("Der Miner verlaesst den Asteroiden und springt zum naechsten."), 15.f, CDim, false, ETextJustify::Center) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 16.f)
					[
						SAssignNew(ModeLine1Text, STextBlock).Text(FText::GetEmpty()).Font(Font(24.f, true)).ColorAndOpacity(FSlateColor(CViolet)).Justification(ETextJustify::Center)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 16.f)
					[
						SNew(SBox).WidthOverride(520.f).HeightOverride(14.f)
						[
							SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(FLinearColor(0.02f, 0.02f, 0.05f, 0.95f)))
							[
								SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Fill)
								[
									SAssignNew(ModeBarFill, SBox).WidthOverride(0.f).HeightOverride(14.f)
									[
										SNew(SBorder).BorderImage(WhiteBrush.Get()).BorderBackgroundColor(FSlateColor(CViolet))
									]
								]
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SAssignNew(ModeLine2Text, STextBlock).Text(FText::GetEmpty()).Font(Font(14.f, false)).ColorAndOpacity(FSlateColor(CDim)).Justification(ETextJustify::Center)
					]
				]
			]
		];
}

// ===========================================================================
// Overlay switching
// ===========================================================================
void FMTAGameUI::RebuildOverlay()
{
	ModeLine1Text.Reset();
	ModeLine2Text.Reset();
	ModeBarFill.Reset();

	TSharedRef<SWidget> Content = SNew(SSpacer);
	switch (CurrentOverlay)
	{
	case EMTAOverlay::MainMenu: Content = BuildMainMenu(); break;
	case EMTAOverlay::Slots: Content = BuildSlots(); break;
	case EMTAOverlay::NewGame: Content = BuildNewGame(); break;
	case EMTAOverlay::Custom: Content = BuildCustom(); break;
	case EMTAOverlay::Credits: Content = BuildCredits(); break;
	case EMTAOverlay::Settings: Content = BuildSettings(); break;
	case EMTAOverlay::Pause: Content = BuildPause(); break;
	case EMTAOverlay::Trade:
	case EMTAOverlay::Warehouse:
	case EMTAOverlay::Workshop:
	case EMTAOverlay::Suit:
	case EMTAOverlay::Shipyard: Content = BuildStation(CurrentOverlay); break;
	case EMTAOverlay::Win: Content = BuildWin(); break;
	case EMTAOverlay::Fail: Content = BuildFail(); break;
	case EMTAOverlay::Sleep: Content = BuildSleep(); break;
	case EMTAOverlay::Respawn: Content = BuildRespawn(); break;
	case EMTAOverlay::Wormhole: Content = BuildWormhole(); break;
	default: break;
	}
	if (OverlayHost.IsValid())
	{
		OverlayHost->SetContent(Content);
	}
}
