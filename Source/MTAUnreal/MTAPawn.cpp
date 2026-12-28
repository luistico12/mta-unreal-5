#include "MTAPawn.h"
#include "MTAGameMode.h"
#include "MTAAsteroid.h"
#include "MTAVisuals.h"
#include "MTAAudio.h"
#include "Math/Quat.h"
#include "Math/RotationMatrix.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include <cstring>

using namespace mta;

namespace
{
	constexpr double EyeHeightCm = 162.0;
	constexpr float FlashlightIntensity = 42000.f;

	struct FToolCfg
	{
		int32 HeadMesh; // 0 Cube, 1 Sphere, 2 Cylinder, 3 Cone
		FVector HeadLoc;
		FRotator HeadRot;
		FVector HeadScale;
		FVector AccLoc;
		FVector AccScale;
		uint32 HandleCol;
		uint32 HeadCol;
		uint32 AccCol;
	};

	const FToolCfg GToolCfg[ToolCount] = {
		// Pickaxe
		{ 3, FVector(6, 4, 27), FRotator(0, 0, -78), FVector(0.14f, 0.14f, 0.55f), FVector(12, 12, 31), FVector(0.16f, 0.07f, 0.05f), 0x7a5a3e, 0xc9d1d9, 0xf08a3c },
		// Sledgehammer
		{ 0, FVector(8, 0, 28), FRotator(0, 0, 8), FVector(0.16f, 0.36f, 0.17f), FVector(8, 0, 28), FVector(0.175f, 0.10f, 0.185f), 0x6f5a48, 0x9aa4b0, 0xf08a3c },
		// Drill
		{ 2, FVector(16, 0, 22), FRotator(0, 88, 0), FVector(0.15f, 0.15f, 0.42f), FVector(38, 0, 22), FVector(0.08f, 0.10f, 0.10f), 0x56606c, 0x8fa3b5, 0xf0b13c },
		// Laser cutter
		{ 2, FVector(16, 0, 22), FRotator(0, 88, 0), FVector(0.16f, 0.16f, 0.44f), FVector(40, 0, 22), FVector(0.05f, 0.11f, 0.11f), 0x3d4756, 0x4e5b6b, 0x7fe3ff },
		// Plasma cutter
		{ 2, FVector(16, 0, 22), FRotator(0, 88, 0), FVector(0.18f, 0.18f, 0.40f), FVector(38, 0, 22), FVector(0.07f, 0.16f, 0.16f), 0x4a3d5c, 0x5c4a73, 0xff6ac8 },
		// Swarm launcher
		{ 0, FVector(10, 0, 22), FRotator(0, 0, 0), FVector(0.26f, 0.30f, 0.25f), FVector(27, 0, 22), FVector(0.09f, 0.18f, 0.18f), 0x4d5560, 0xf08a3c, 0x7fe3ff }
	};

	bool KindIs(const FToolDef& Def, const char* Kind)
	{
		return std::strcmp(Def.Kind, Kind) == 0;
	}
}

AMTAPawn::AMTAPawn()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = SceneRoot;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SceneRoot);
	Camera->bUsePawnControlRotation = false;
	Camera->SetFieldOfView(85.f);

	ToolRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ToolRoot"));
	ToolRoot->SetupAttachment(Camera);
	ToolRoot->SetRelativeLocation(FVector(52.f, 20.f, -21.f));

	ToolHandle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ToolHandle"));
	ToolHandle->SetupAttachment(ToolRoot);
	ToolHandle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ToolHandle->SetGenerateOverlapEvents(false);
	ToolHandle->SetCastShadow(false);

	ToolHead = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ToolHead"));
	ToolHead->SetupAttachment(ToolRoot);
	ToolHead->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ToolHead->SetGenerateOverlapEvents(false);
	ToolHead->SetCastShadow(false);

	ToolAccent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ToolAccent"));
	ToolAccent->SetupAttachment(ToolRoot);
	ToolAccent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ToolAccent->SetGenerateOverlapEvents(false);
	ToolAccent->SetCastShadow(false);

	Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
	Flashlight->SetupAttachment(Camera);
	Flashlight->SetMobility(EComponentMobility::Movable);
	Flashlight->SetRelativeLocation(FVector(12.f, 0.f, -10.f));
	Flashlight->SetRelativeRotation(FRotator(-2.f, 0.f, 0.f));
	Flashlight->SetIntensity(0.f);
	Flashlight->SetAttenuationRadius(3400.f);
	Flashlight->SetInnerConeAngle(17.f);
	Flashlight->SetOuterConeAngle(33.f);
	Flashlight->SetLightColor(FLinearColor(1.f, 0.95f, 0.84f));
	Flashlight->SetCastShadows(true);

	SuitLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("SuitLight"));
	SuitLight->SetupAttachment(Camera);
	SuitLight->SetMobility(EComponentMobility::Movable);
	SuitLight->SetRelativeLocation(FVector(0.f, 0.f, 12.f));
	SuitLight->SetIntensity(0.f);
	SuitLight->SetAttenuationRadius(950.f);
	SuitLight->SetLightColor(FLinearColor(0.72f, 0.85f, 1.f));
	SuitLight->SetCastShadows(false);
}

void AMTAPawn::InitializePawn(AMTAGameMode* InGM)
{
	GM = InGM;
	if (bInitialized)
	{
		return;
	}
	bInitialized = true;

	ToolHandleMat = MTAVisuals::MakeMaterial(this, MTAVisuals::Hex(0x7a5a3e), 0.7f);
	ToolHeadMat = MTAVisuals::MakeMaterial(this, MTAVisuals::Hex(0xc9d1d9), 0.45f);
	ToolAccentMat = MTAVisuals::MakeMaterial(this, MTAVisuals::Hex(0xf08a3c), 0.4f);

	ToolHandle->SetStaticMesh(MTAVisuals::Cube());
	ToolHead->SetStaticMesh(MTAVisuals::Cone());
	ToolAccent->SetStaticMesh(MTAVisuals::Cube());
	ToolHandle->SetMaterial(0, ToolHandleMat);
	ToolHead->SetMaterial(0, ToolHeadMat);
	ToolAccent->SetMaterial(0, ToolAccentMat);
	ToolHandle->SetRelativeLocationAndRotation(FVector(1.f, 0.f, -4.f), FRotator(-10.f, 0.f, -8.f));
	ToolHandle->SetRelativeScale3D(FVector(0.055f, 0.055f, 0.58f));

	// Aim ring: 8 cube segments forming a 1 m radius ring in local XY (normal +Z).
	RingRoot = NewObject<USceneComponent>(this, TEXT("RingRoot"));
	RingRoot->SetMobility(EComponentMobility::Movable);
	RingRoot->SetupAttachment(SceneRoot);
	AddInstanceComponent(RingRoot);
	RingRoot->RegisterComponent();
	RingRoot->SetVisibility(false, true);
	RingMat = MTAVisuals::MakeMaterial(this, FLinearColor(2.4f, 1.15f, 0.28f), 0.4f);
	for (int32 K = 0; K < 8; ++K)
	{
		const float A = float(K) * (2.f * PI / 8.f);
		const FVector Loc(FMath::Cos(A) * 100.f, FMath::Sin(A) * 100.f, 0.f);
		const FRotator Rot(0.f, FMath::RadiansToDegrees(A) + 90.f, 0.f);
		UStaticMeshComponent* Seg = MTAVisuals::AddShape(this, RingRoot, MTAVisuals::Cube(), Loc, Rot,
			FVector(0.78f, 0.09f, 0.055f), RingMat, false);
		RingSegments.Add(Seg);
	}

	BeamMesh = MTAVisuals::AddShape(this, SceneRoot, MTAVisuals::Cube(), FVector(0, 0, 5900), FRotator::ZeroRotator,
		FVector(0.5f, 0.035f, 0.035f), nullptr, false);
	BeamMat = MTAVisuals::MakeMaterial(this, FLinearColor(0.3f, 1.2f, 1.8f), 0.3f);
	if (BeamMesh)
	{
		BeamMesh->SetMaterial(0, BeamMat);
		BeamMesh->SetVisibility(false);
	}
	ImpactMesh = MTAVisuals::AddShape(this, SceneRoot, MTAVisuals::Sphere(), FVector(0, 0, 5900), FRotator::ZeroRotator,
		FVector(0.4f), nullptr, false);
	ImpactMat = MTAVisuals::MakeMaterial(this, FLinearColor(0.4f, 1.2f, 1.8f), 0.3f);
	if (ImpactMesh)
	{
		ImpactMesh->SetMaterial(0, ImpactMat);
		ImpactMesh->SetVisibility(false);
	}

	ApplyToolVisual(0);
	ToolRoot->SetVisibility(false, true);
}

void AMTAPawn::ApplyToolVisual(int32 Index)
{
	const FToolCfg& C = GToolCfg[FMath::Clamp(Index, 0, ToolCount - 1)];
	UStaticMesh* HeadMesh = MTAVisuals::Cube();
	if (C.HeadMesh == 1) HeadMesh = MTAVisuals::Sphere();
	else if (C.HeadMesh == 2) HeadMesh = MTAVisuals::Cylinder();
	else if (C.HeadMesh == 3) HeadMesh = MTAVisuals::Cone();
	if (ToolHead)
	{
		ToolHead->SetStaticMesh(HeadMesh);
		ToolHead->SetRelativeLocationAndRotation(C.HeadLoc, C.HeadRot);
		ToolHead->SetRelativeScale3D(C.HeadScale);
	}
	if (ToolAccent)
	{
		ToolAccent->SetStaticMesh(MTAVisuals::Cube());
		ToolAccent->SetRelativeLocationAndRotation(C.AccLoc, FRotator::ZeroRotator);
		ToolAccent->SetRelativeScale3D(C.AccScale);
	}
	if (ToolHandleMat) ToolHandleMat->SetVectorParameterValue(TEXT("Color"), MTAVisuals::Hex(C.HandleCol));
	if (ToolHeadMat) ToolHeadMat->SetVectorParameterValue(TEXT("Color"), MTAVisuals::Hex(C.HeadCol));
	if (ToolAccentMat) ToolAccentMat->SetVectorParameterValue(TEXT("Color"), MTAVisuals::Hex(C.AccCol));
}

void AMTAPawn::ResetMining()
{
	bSwingActive = false;
	bSwingHitDone = false;
	SwingT = 0.0;
	SwingDur = 0.5;
	SwingHitAt = 0.5;
	SwingRest = 0.0;
	DigTimer = 0.0;
	CoolMax = 1.0;
	Hold = 0.0;
	CargoWarnTimer = 0.0;
	DrillLoopTimer = 0.0;
	AimPulse = 0.0;
	CoolFrac = 0.0;
	HeatFrac = 0.0;
	bCoolActive = false;
}

void AMTAPawn::SyncToolFromState()
{
	if (!GM)
	{
		return;
	}
	const int32 Index = FMath::Clamp(GM->GetActiveToolIndex(), 0, ToolCount - 1);
	ToolIndex = Index;
	ResetMining();
	ApplyToolVisual(ToolIndex);
}

void AMTAPawn::SetFov(float Fov)
{
	if (Camera)
	{
		Camera->SetFieldOfView(FMath::Clamp(Fov, 40.f, 120.f));
	}
}

void AMTAPawn::ApplyFlashlight()
{
	if (Flashlight)
	{
		const bool bOn = bFlashlightOn && !bInteriorMode && !bMenuMode;
		Flashlight->SetIntensity(bOn ? FlashlightIntensity : 0.f);
	}
}

void AMTAPawn::HideAimFx()
{
	if (RingRoot) RingRoot->SetVisibility(false, true);
	if (BeamMesh) BeamMesh->SetVisibility(false);
	if (ImpactMesh) ImpactMesh->SetVisibility(false);
}

void AMTAPawn::HideGameplayVisuals(bool bHideTool)
{
	HideAimFx();
	bHasAim = false;
	AimText.Reset();
	bSwingActive = false;
	bSwingHitDone = false;
	SwingRest = 0.0;
	DigTimer = 0.0;
	Hold = 0.0;
	CoolFrac = 0.0;
	HeatFrac = 0.0;
	bCoolActive = false;
	bJetActive = false;
	if (bHideTool)
	{
		bFlashlightOn = false;
		if (Flashlight) Flashlight->SetIntensity(0.f);
		if (SuitLight) SuitLight->SetIntensity(0.f);
		if (ToolRoot) ToolRoot->SetVisibility(false, true);
	}
}

void AMTAPawn::EnterMenuMode()
{
	bMenuMode = true;
	bInteriorMode = false;
	HideGameplayVisuals(true);
	if (Camera) Camera->SetFieldOfView(58.f);
}

void AMTAPawn::UpdateMenuCamera(float TimeSeconds)
{
	if (!Camera)
	{
		return;
	}
	bMenuMode = true;
	const FVector Center(0.f, 0.f, -5800.f);
	const float A = 0.8f + TimeSeconds * 0.055f;
	const float R = 13800.f;
	const FVector Offset(FMath::Cos(A) * R, FMath::Sin(A) * R, 4900.f + 1100.f * FMath::Sin(TimeSeconds * 0.11f));
	const FVector CamPos = Center + Offset;
	const FVector Target = Center + FVector(0.f, 0.f, 1000.f);
	Camera->SetWorldLocationAndRotation(CamPos, (Target - CamPos).Rotation());
	Camera->SetFieldOfView(58.f);
}

void AMTAPawn::UpdateCameraAsteroid(bool bApplyFov, float Fov, const mta::FSettings* SettingsForBob)
{
	if (!Camera)
	{
		return;
	}
	const FVector CamFwd = (AstFwd * FMath::Cos(Pitch) + AstUp * FMath::Sin(Pitch)).GetSafeNormal();
	const FVector CamRight = FVector::CrossProduct(CamFwd, AstUp).GetSafeNormal();
	const FVector CamUp = FVector::CrossProduct(CamRight, CamFwd).GetSafeNormal();
	const bool bBob = SettingsForBob ? SettingsForBob->bBob : false;
	const bool bShakeOn = SettingsForBob ? SettingsForBob->bShake : false;
	const double BobY = bBob ? FMath::Sin(BobPhase * 2.0) * 3.2 * BobAmp : 0.0;
	const double BobX = bBob ? FMath::Cos(BobPhase) * 2.2 * BobAmp : 0.0;
	const float ShX = bShakeOn ? (FMath::FRand() - 0.5f) * float(Shake) * 30.f : 0.f;
	const float ShY = bShakeOn ? (FMath::FRand() - 0.5f) * float(Shake) * 26.f : 0.f;
	const FVector CamLoc = AstPos + AstUp * (EyeHeightCm + BobY - LandDip * 100.0 - (bBob ? HitDip * 100.0 : 0.0) + ShY)
		+ AstRight * (BobX * 0.4 + ShX);
	Camera->SetWorldLocationAndRotation(CamLoc, FRotationMatrix::MakeFromXZ(CamFwd, CamUp).Rotator());
	if (bApplyFov)
	{
		Camera->SetFieldOfView(FMath::Clamp(Fov, 50.f, 120.f));
	}
}

void AMTAPawn::RespawnOnAsteroid(bool bFullReset)
{
	if (!GM)
	{
		return;
	}
	bMenuMode = false;
	bInteriorMode = false;
	const FVector Center = GM->GetAsteroidCenterWorld();
	AstPos = Center + FVector(0.0, -290.0, PlatformDeckTop * 100.0);
	AstVel = FVector::ZeroVector;
	AstUp = FVector(0.f, 0.f, 1.f);
	AstFwd = FVector(0.f, 1.f, 0.f);
	AstRight = FVector(1.f, 0.f, 0.f);
	Pitch = -0.035;
	bOnGround = true;
	bStandingOnDeck = true;
	bJetActive = false;
	bSprinting = false;
	AirTime = 0.0;
	BobPhase = 0.0;
	BobAmp = 0.0;
	LandDip = 0.0;
	HitDip = 0.0;
	Shake = 0.0;
	ToolKick = 0.0;
	ToolSwayX = 0.0;
	ToolSwayY = 0.0;
	StepDist = 0.f;
	if (bFullReset)
	{
		bFlashlightOn = false;
	}
	ResetMining();
	HideAimFx();
	bHasAim = false;
	AimText.Reset();
	if (ToolRoot)
	{
		ToolRoot->SetVisibility(true, true);
	}
	ApplyFlashlight();
	UpdateCameraAsteroid(true, GM->GetTargetFov(), nullptr);
	UpdateToolPose();
}

void AMTAPawn::EnterInterior()
{
	if (!GM)
	{
		return;
	}
	bInteriorMode = true;
	bMenuMode = false;
	HideGameplayVisuals(true);
	bFlashlightOn = false;
	if (SuitLight) SuitLight->SetIntensity(0.f);
	InteriorPos = GM->GetInteriorSpawnWorld();
	InteriorVel = FVector::ZeroVector;
	InteriorYaw = 0.f;
	InteriorPitch = -0.02f;
	InteriorBob = 0.f;
	if (Camera)
	{
		Camera->SetWorldLocationAndRotation(InteriorPos + FVector(0.f, 0.f, 168.f), FRotator(0.f, 90.f, 0.f));
		Camera->SetFieldOfView(FMath::Clamp(GM->GetTargetFov(), 60.f, 110.f));
	}
}

void AMTAPawn::ExitInterior()
{
	if (!GM)
	{
		return;
	}
	bInteriorMode = false;
	if (ToolRoot) ToolRoot->SetVisibility(true, true);
	UpdateCameraAsteroid(true, GM->GetTargetFov(), nullptr);
	UpdateToolPose();
}

void AMTAPawn::ShowAsteroidView(bool bShowTool, float Fov)
{
	bInteriorMode = false;
	bMenuMode = false;
	HideGameplayVisuals(!bShowTool);
	if (ToolRoot) ToolRoot->SetVisibility(bShowTool, true);
	UpdateCameraAsteroid(true, Fov, nullptr);
	if (bShowTool) UpdateToolPose();
}

void AMTAPawn::UpdateToolPose()
{
	if (!ToolRoot)
	{
		return;
	}
	double SwingAng = 0.0;
	double Forward = 0.0;
	if (bSwingActive && SwingDur > 1e-4)
	{
		const double S = FMath::Clamp(SwingT / SwingDur, 0.0, 1.0);
		SwingAng = FMath::Sin(S * PI);
		Forward = -SwingAng * 11.0;
	}
	const float Kick = float(ToolKick);
	const FRotator Rot(-12.f - float(SwingAng) * 62.f + float(ToolSwayY) * 220.f + Kick * 25.f,
		float(ToolSwayX) * 180.f, -8.f + float(SwingAng) * 32.f);
	ToolRoot->SetRelativeLocation(FVector(52.f + float(Forward) - Kick * 9.f, 20.f + float(ToolSwayX) * 130.f,
		-20.f + float(ToolSwayY) * 180.f - Kick * 2.5f));
	ToolRoot->SetRelativeRotation(Rot);
}

void AMTAPawn::UpdateAimRing(const FVector& HitWorld, const FVector& Normal, double RadiusM)
{
	if (!RingRoot)
	{
		return;
	}
	const FVector N = Normal.GetSafeNormal();
	if (N.IsNearlyZero())
	{
		return;
	}
	const FVector Pos = HitWorld + N * 6.0;
	RingRoot->SetWorldLocationAndRotation(Pos, FRotationMatrix::MakeFromZ(N).Rotator());
	const float Scale = float(RadiusM * (1.0 + 0.20 * AimPulse));
	RingRoot->SetWorldScale3D(FVector(Scale, Scale, 1.f));
	RingRoot->SetVisibility(true, true);
	if (RingMat)
	{
		const float Bright = 1.0f + 1.4f * float(AimPulse);
		RingMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(2.0f, 0.95f, 0.22f) * Bright);
	}
}

bool AMTAPawn::SelectToolDirect(int32 Index)
{
	if (!GM)
	{
		return false;
	}
	Index = FMath::Clamp(Index, 0, ToolCount - 1);
	if (!GM->SelectTool(Index))
	{
		GM->OnToolDenied(Index);
		return false;
	}
	if (Index != ToolIndex)
	{
		ToolIndex = Index;
		ResetMining();
		ApplyToolVisual(ToolIndex);
		GM->PlaySfx(MTAAudio::ESfx::Click, 1.05f);
	}
	return true;
}

void AMTAPawn::CycleTool(int32 Dir)
{
	if (!GM)
	{
		return;
	}
	const int32 Step = Dir >= 0 ? 1 : -1;
	for (int32 I = 1; I <= ToolCount; ++I)
	{
		const int32 Candidate = (ToolIndex + Step * I + ToolCount * 4) % ToolCount;
		if (GM->SelectTool(Candidate))
		{
			if (Candidate != ToolIndex)
			{
				ToolIndex = Candidate;
				ResetMining();
				ApplyToolVisual(ToolIndex);
				GM->PlaySfx(MTAAudio::ESfx::Click, 1.05f);
			}
			return;
		}
	}
}

void AMTAPawn::TickInterior(float Dt, const FMTAPlayerInput& In, const mta::FSettings& Settings)
{
	if (!GM || !Camera)
	{
		return;
	}
	const float Sens = 0.0022f * float(Settings.Sensitivity);
	InteriorYaw += In.LookX * Sens;
	InteriorPitch = FMath::Clamp(InteriorPitch - In.LookY * Sens, -1.25f, 1.25f);
	// InteriorYaw/InteriorPitch are already stored in radians.
	const float YawR = InteriorYaw;
	const float PitchR = InteriorPitch;
	const FVector Fwd(FMath::Sin(YawR) * FMath::Cos(PitchR), FMath::Cos(YawR) * FMath::Cos(PitchR), FMath::Sin(PitchR));
	const FVector Right(FMath::Cos(YawR), -FMath::Sin(YawR), 0.f);
	FVector Wish = FVector(Fwd.X, Fwd.Y, 0.f) * In.Forward + Right * In.Strafe;
	if (Wish.SizeSquared() > 1.0)
	{
		Wish.Normalize();
	}
	const float Speed = 480.f;
	const double K = 1.0 - FMath::Exp(-12.0 * Dt);
	InteriorVel.X += (Wish.X * Speed - InteriorVel.X) * K;
	InteriorVel.Y += (Wish.Y * Speed - InteriorVel.Y) * K;
	InteriorVel.Z = 0.0;
	InteriorPos += InteriorVel * Dt;

	const FVector RoomOrigin = GM->GetInteriorLocation();
	FVector Local = InteriorPos - RoomOrigin;
	Local.X = FMath::Clamp(Local.X, -1160.0, 1160.0);
	Local.Y = FMath::Clamp(Local.Y, -760.0, 760.0);
	Local.Z = 0.0;
	if (FMath::Abs(Local.X) >= 1159.0 || FMath::Abs(Local.Y) >= 759.0)
	{
		InteriorVel.X = 0.0;
		InteriorVel.Y = 0.0;
	}
	InteriorPos = RoomOrigin + Local;

	const float SpeedFrac = FMath::Clamp(float(InteriorVel.Size()) / Speed, 0.f, 1.f);
	InteriorBob += Dt * (5.0f + 5.0f * SpeedFrac);
	const float BobZ = Settings.bBob ? FMath::Sin(InteriorBob * 2.f) * 3.0f * SpeedFrac : 0.f;
	const float BobX = Settings.bBob ? FMath::Cos(InteriorBob) * 2.0f * SpeedFrac : 0.f;
	const FVector CamPos = InteriorPos + FVector(0.f, 0.f, 168.f + BobZ) + Right * BobX;
	Camera->SetWorldLocationAndRotation(CamPos, FRotationMatrix::MakeFromXZ(Fwd, FVector::UpVector).Rotator());
	Camera->SetFieldOfView(FMath::Clamp(Settings.Fov, 60.f, 110.f));
	if (SuitLight) SuitLight->SetIntensity(0.f);
}

void AMTAPawn::TickPawn(float DeltaSeconds, const FMTAPlayerInput& In, const mta::FSettings& Settings)
{
	if (!GM || !bInitialized)
	{
		return;
	}
	const float Dt = FMath::Clamp(DeltaSeconds, 0.0f, 0.05f);
	if (bMenuMode)
	{
		return;
	}
	if (bInteriorMode)
	{
		TickInterior(Dt, In, Settings);
		return;
	}
	TickAsteroid(Dt, In, Settings);
}

void AMTAPawn::TickAsteroid(float Dt, const FMTAPlayerInput& In, const mta::FSettings& Settings)
{
	if (!GM)
	{
		return;
	}
	mta::Terrain* Terrain = GM->GetTerrainMutable();
	AMTAAsteroid* Asteroid = GM->GetAsteroidActor();
	if (!Terrain || !Asteroid)
	{
		return;
	}
	const FVector Center = GM->GetAsteroidCenterWorld();
	const mta::FLevelStats Stats = GM->GetStatsNow();

	// ------------------------------------------------------------ tool keys
	if (In.ToolSlot >= 0)
	{
		SelectToolDirect(In.ToolSlot);
	}
	if (In.bCycleTool)
	{
		CycleTool(In.CycleDir == 0 ? 1 : In.CycleDir);
	}
	if (In.bToggleFlashlight)
	{
		bFlashlightOn = !bFlashlightOn;
		GM->PlaySfx(MTAAudio::ESfx::Click, 1.0f);
	}
	ApplyFlashlight();

	// ---------------------------------------------------------------- look
	const double Sens = 0.0022 * Settings.Sensitivity;
	const double YawRight = double(In.LookX) * Sens;
	const double PitchDelta = -double(In.LookY) * Sens;
	if (FMath::Abs(YawRight) > 1e-9)
	{
		const double CS = FMath::Cos(YawRight);
		const double SN = FMath::Sin(YawRight);
		AstFwd = (AstFwd * CS + AstRight * SN).GetSafeNormal();
		AstRight = FVector::CrossProduct(AstFwd, AstUp).GetSafeNormal();
	}
	Pitch = FMath::Clamp(Pitch + PitchDelta, -1.48, 1.48);

	// ------------------------------------------------------------- movement
	const float FwdIn = FMath::Clamp(In.Forward, -1.f, 1.f);
	const float StrafeIn = FMath::Clamp(In.Strafe, -1.f, 1.f);
	FVector Wish = AstFwd * FwdIn + AstRight * StrafeIn;
	if (Wish.SizeSquared() > 1.0)
	{
		Wish.Normalize();
	}
	const bool bSprintKey = In.bSprint && FwdIn > 0.1f && !Wish.IsNearlyZero();
	bSprinting = bSprintKey;
	const float MaxSpeed = (bSprintKey ? 780.f : 520.f) * float(Stats.SpeedMul);
	const double Accel = bOnGround ? 16.0 : 5.5;
	const double MoveK = 1.0 - FMath::Exp(-Accel * double(Dt));
	AstVel += (Wish * MaxSpeed - AstVel) * MoveK;

	bJetActive = false;
	if (In.bJumpPressed && bOnGround)
	{
		AstVel += AstUp * (670.0 * Stats.JumpMul);
		bOnGround = false;
		AirTime = 0.0;
		GM->PlaySfx(MTAAudio::ESfx::Jump, 1.0f);
	}
	if (!bOnGround)
	{
		AirTime += Dt;
		const double VR = FVector::DotProduct(AstVel, AstUp);
		if (In.bSpaceHeld && AirTime > 0.18 && JetFuel > 0.01 && VR < 540.0)
		{
			AstVel += AstUp * (2700.0 * Stats.JetThrustMul * double(Dt));
			const double VR2 = FVector::DotProduct(AstVel, AstUp);
			if (VR2 > 540.0)
			{
				AstVel += AstUp * (540.0 - VR2);
			}
			JetFuel = FMath::Max(0.0, JetFuel - 26.0 * double(Dt));
			bJetActive = true;
		}
	}
	else
	{
		JetFuel = FMath::Min(Stats.JetFuelMax, JetFuel + 38.0 * double(Dt));
	}
	AstVel += AstUp * (-1750.0 * double(Dt));
	{
		const double VR0 = FVector::DotProduct(AstVel, AstUp);
		if (VR0 < -3200.0)
		{
			AstVel += AstUp * (-3200.0 - VR0);
		}
	}

	const FVector PrevPos = AstPos;
	const FVector PrevUp = AstUp;
	FVector NewPos = AstPos + AstVel * Dt;
	FVector Core = (NewPos - Center) / 100.0;
	double CX = Core.X, CY = Core.Y, CZ = Core.Z;
	const double PrevCZ = (PrevPos.Z - Center.Z) / 100.0;
	const double Half = mta::PlatformHalf;
	const bool bInsideDeck = FMath::Abs(CX) <= Half - 0.02 && FMath::Abs(CY) <= Half - 0.02;
	bool bOnDeckNow = false;
	if (bInsideDeck && PrevCZ >= mta::PlatformDeckTop - 0.02 && CZ <= mta::PlatformDeckTop + 0.001 && CZ > mta::PlatformDeckTop - 2.5)
	{
		CZ = mta::PlatformDeckTop;
		bOnDeckNow = true;
	}
	else if (CZ < mta::PlatformDeckTop && CZ > 53.0 && FMath::Abs(CX) < Half + 0.36 && FMath::Abs(CY) < Half + 0.36)
	{
		// Solid platform side: push out along the axis with the smallest penetration.
		const double MaxX = Half + 0.36;
		const double MaxY = Half + 0.36;
		const double PenX = MaxX - FMath::Abs(CX);
		const double PenY = MaxY - FMath::Abs(CY);
		if (PenX < PenY)
		{
			CX = (CX >= 0.0 ? 1.0 : -1.0) * MaxX;
			AstVel.X = 0.0;
		}
		else
		{
			CY = (CY >= 0.0 ? 1.0 : -1.0) * MaxY;
			AstVel.Y = 0.0;
		}
		bStandingOnDeck = false;
		bOnGround = false;
	}

	NewPos = Center + FVector(CX, CY, CZ) * 100.0;
	FVector NewUp = FVector::UpVector;
	if (bOnDeckNow)
	{
		if (AstVel.Z < 0.0)
		{
			AstVel.Z = 0.0;
		}
		// Lander hull cylinder: keep the feet outside a 1.32 m radius at the pole.
		const double HullR = 1.32;
		const double HD = FMath::Sqrt(CX * CX + CY * CY);
		if (HD < HullR)
		{
			const double NX = HD > 1e-4 ? CX / HD : 0.0;
			const double NY = HD > 1e-4 ? CY / HD : -1.0;
			CX = NX * HullR;
			CY = NY * HullR;
			NewPos = Center + FVector(CX, CY, mta::PlatformDeckTop) * 100.0;
			AstVel.X = 0.0;
			AstVel.Y = 0.0;
		}
		bStandingOnDeck = true;
		bOnGround = true;
		AirTime = 0.0;
		NewUp = FVector::UpVector;
	}
	else
	{
		bStandingOnDeck = false;
		FVector Radial = NewPos - Center;
		double Rad = Radial.Size();
		if (Rad < 5.0)
		{
			NewPos = Center + FVector(0.f, 0.f, 450.f);
			Radial = NewPos - Center;
			Rad = Radial.Size();
		}
		NewUp = Radial / Rad;
		{
			const mta::Vec3 Dir(NewUp.X, NewUp.Y, NewUp.Z);
			double SurfR = Terrain->SurfaceRadius(Dir) * 100.0;
			if (bOnGround)
			{
				const mta::Vec3 PrevDir(PrevUp.X, PrevUp.Y, PrevUp.Z);
				const double PrevSurfR = Terrain->SurfaceRadius(PrevDir) * 100.0;
				const FVector StepV = NewPos - PrevPos;
				const FVector StepH = StepV - NewUp * FVector::DotProduct(StepV, NewUp);
				const double StepLen = StepH.Size();
				const double Rise = SurfR - PrevSurfR;
				if (StepLen > 0.6 && Rise > StepLen * 1.20 + 2.5)
				{
					// Too steep to walk up: cancel the tangential move and slide back.
					NewPos = PrevPos;
					NewUp = PrevUp;
					Rad = (NewPos - Center).Size();
					SurfR = PrevSurfR;
					const double VN = FVector::DotProduct(AstVel, NewUp);
					AstVel = NewUp * VN + (AstVel - NewUp * VN) * 0.1;
				}
			}
			Radial = NewPos - Center;
			Rad = Radial.Size();
			NewUp = Radial / FMath::Max(1e-6, Rad);
			const double Height = Rad - SurfR;
			if (Height <= 0.5)
			{
				const double VN = FVector::DotProduct(AstVel, NewUp);
				if (!bOnGround && VN < -650.0)
				{
					const double Impact = -VN;
					LandDip = FMath::Min(0.22, Impact * 0.00012);
					if (Settings.bShake)
					{
						Shake = FMath::Max(Shake, FMath::Min(0.3, Impact * 0.00015));
					}
					GM->PlaySfx(MTAAudio::ESfx::Land, 1.0f);
				}
				NewPos = Center + NewUp * SurfR;
				if (VN < 0.0)
				{
					AstVel -= NewUp * VN;
				}
				bOnGround = true;
				AirTime = 0.0;
			}
			else if (bOnGround && Height < 38.0 && FVector::DotProduct(AstVel, NewUp) <= 5.0)
			{
				const double VN = FVector::DotProduct(AstVel, NewUp);
				if (VN < 0.0)
				{
					AstVel -= NewUp * VN;
				}
				NewPos = Center + NewUp * SurfR;
				bOnGround = true;
				AirTime = 0.0;
			}
			else if (Height >= 38.0)
			{
				bOnGround = false;
			}
		}
	}

	// Parallel transport of the walking frame to the new up direction.
	{
		const FQuat Q = FQuat::FindBetweenNormals(PrevUp, NewUp);
		FVector NewFwd = Q.RotateVector(AstFwd);
		NewFwd = (NewFwd - NewUp * FVector::DotProduct(NewFwd, NewUp)).GetSafeNormal();
		if (NewFwd.IsNearlyZero())
		{
			NewFwd = (FVector(0.f, 1.f, 0.f) - NewUp * NewUp.Y).GetSafeNormal();
			if (NewFwd.IsNearlyZero())
			{
				NewFwd = FVector(1.f, 0.f, 0.f);
			}
		}
		AstFwd = NewFwd;
		AstRight = FVector::CrossProduct(AstFwd, NewUp).GetSafeNormal();
		AstUp = NewUp;
		AstPos = NewPos;
	}

	// ------------------------------------------------------------- footsteps
	const double HSpeed = AstVel.Size();
	if (bOnGround && HSpeed > 120.0)
	{
		StepDist += float(HSpeed) * Dt;
		const float Thresh = bSprinting ? 260.f : 210.f;
		if (StepDist > Thresh)
		{
			StepDist = 0.f;
			GM->PlaySfx(MTAAudio::ESfx::Step, bSprinting ? 1.1f : 0.85f);
		}
	}

	// ---------------------------------------------------------------- oxygen
	const double Drain = (1.0 + (bSprinting ? 0.35 : 0.0)) * Stats.O2DrainMul;
	Oxygen = FMath::Max(0.0, Oxygen - Drain * double(Dt));

	// ---------------------------------------------------------- bob / decays
	const double SpeedFactor = FMath::Clamp(HSpeed / 780.0, 0.0, 1.0);
	BobAmp += ((bOnGround ? SpeedFactor : 0.0) - BobAmp) * (1.0 - FMath::Exp(-10.0 * double(Dt)));
	BobPhase += double(Dt) * (6.5 + SpeedFactor * 5.5);
	LandDip *= FMath::Exp(-11.0 * double(Dt));
	HitDip *= FMath::Exp(-15.0 * double(Dt));
	Shake = FMath::Max(0.0, Shake - double(Dt) * 1.4);
	ToolKick *= FMath::Exp(-14.0 * double(Dt));
	ToolSwayX += (FMath::Clamp(-StrafeIn * 0.03f, -0.04f, 0.04f) - ToolSwayX) * (1.0 - FMath::Exp(-8.0 * double(Dt)));
	const double SwayTargetY = bOnGround ? FMath::Sin(BobPhase * 2.0) * 0.012 * BobAmp : FMath::Clamp(-AstVel.Z * 0.004, -0.05, 0.05);
	ToolSwayY += (SwayTargetY - ToolSwayY) * (1.0 - FMath::Exp(-8.0 * double(Dt)));

	// ---------------------------------------------------------------- camera
	UpdateCameraAsteroid(false, 0.f, &Settings);
	if (Camera)
	{
		Camera->SetFieldOfView(FMath::Clamp(Settings.Fov, 60.f, 110.f));
	}
	{
		const FVector CamWorld = Camera ? Camera->GetComponentLocation() : AstPos;
		const FVector CamRel = CamWorld - Center;
		const double CamR = CamRel.Size();
		if (CamR > 1e-3 && SuitLight)
		{
			const mta::Vec3 CD(CamRel.X / CamR, CamRel.Y / CamR, CamRel.Z / CamR);
			const double Below = Terrain->BaseRadius(CD) * 100.0 - CamR;
			const float Intensity = float(FMath::Clamp((Below - 30.0) / 110.0, 0.0, 1.0)) * 5200.f;
			SuitLight->SetIntensity(Intensity);
		}
	}

	if (Oxygen <= 0.0)
	{
		HideAimFx();
		bHasAim = false;
		AimText.Reset();
		bSwingActive = false;
		GM->OnOxygenEmpty();
		return;
	}

	// --------------------------------------------------------------- mining
	if (SwingRest > 0.0) SwingRest = FMath::Max(0.0, SwingRest - double(Dt));
	if (DigTimer > 0.0) DigTimer = FMath::Max(0.0, DigTimer - double(Dt));
	AimPulse = FMath::Max(0.0, AimPulse - double(Dt) * 4.5);

	const mta::FToolDef& ToolDef = mta::Tools()[ToolIndex];
	const mta::FToolStats TS = mta::ToolStatsFor(ToolDef, Stats);
	const bool bMelee = KindIs(ToolDef, "melee");
	const bool bDrill = KindIs(ToolDef, "drill");
	const bool bBeam = KindIs(ToolDef, "beam");
	const bool bSwarm = KindIs(ToolDef, "swarm");
	const bool bSledge = ToolDef.Id == Tool_Sledge;
	const double RestMul = 1.0 - 0.4 * FMath::Min(1.0, Hold / 3.2);
	const bool bCanMine = GM->CanMine(ToolIndex);

	auto CoreRay = [&](double Range, mta::FRayHit& OutHit) -> bool
	{
		if (!Camera)
		{
			return false;
		}
		const FVector OW = Camera->GetComponentLocation();
		const FVector DW = Camera->GetForwardVector();
		const mta::Vec3 O((OW.X - Center.X) / 100.0, (OW.Y - Center.Y) / 100.0, (OW.Z - Center.Z) / 100.0);
		const mta::Vec3 D(DW.X, DW.Y, DW.Z);
		return Terrain->Raycast(O, D, Range, OutHit);
	};
	auto WorldOfCore = [&](const mta::Vec3& P) -> FVector
	{
		return Center + FVector(P.X, P.Y, P.Z) * 100.0;
	};
	auto VeinColor = [&](const mta::FRayHit& H, int32& OutItem) -> FLinearColor
	{
		OutItem = -1;
		if (H.VeinIndex >= 0 && H.VeinIndex < int32(Terrain->Veins().size()))
		{
			const mta::FVein& V = Terrain->Veins()[H.VeinIndex];
			if (V.Remaining > 1e-6)
			{
				OutItem = V.Item;
				return MTAVisuals::Hex(mta::Items()[V.Item].Color);
			}
		}
		return FLinearColor(0.92f, 0.70f, 0.44f);
	};
	auto UpdateAimInfo = [&](const mta::FRayHit& H)
	{
		bHasAim = true;
		int32 ItemIdx = -1;
		VeinColor(H, ItemIdx);
		if (ItemIdx >= 0)
		{
			const mta::FVein& V = Terrain->Veins()[H.VeinIndex];
			const int32 Pct = FMath::RoundToInt(float(FMath::Clamp(V.Remaining / FMath::Max(1e-9, V.Total), 0.0, 1.0) * 100.0));
			AimText = FString::Printf(TEXT("%s - Ader %d %%"), UTF8_TO_TCHAR(mta::Items()[ItemIdx].Name), Pct);
		}
		else
		{
			AimText = TEXT("Gestein");
		}
		if (!bCanMine)
		{
			AimText = TEXT("Frachtraum voll - verkaufe an der Raumstation");
		}
	};

	FRayHit Hit;
	const bool bHit = CoreRay(TS.Range, Hit);
	if (bHit)
	{
		const FVector HitW = WorldOfCore(Hit.Point);
		const FVector NormalW = FVector(Hit.Normal.X, Hit.Normal.Y, Hit.Normal.Z).GetSafeNormal();
		UpdateAimInfo(Hit);
		UpdateAimRing(HitW, NormalW, TS.Radius);
	}
	else
	{
		bHasAim = false;
		AimText.Reset();
		if (RingRoot) RingRoot->SetVisibility(false, true);
	}

	bool bMiningNow = false;
	bool bShowBeam = false;
	bool bShowImpact = false;
	FLinearColor FxColor(1.f, 0.6f, 0.25f);
	FVector FxHitW = FVector::ZeroVector;
	FVector FxNormalW = FVector::UpVector;

	auto PerformDig = [&](const mta::FRayHit& H)
	{
		int32 ItemIdx = -1;
		const FLinearColor Col = VeinColor(H, ItemIdx);
		const FVector HW = WorldOfCore(H.Point);
		const FVector NW = FVector(H.Normal.X, H.Normal.Y, H.Normal.Z).GetSafeNormal();
		const mta::FDigResult R = GM->DigTerrain(H.Point, TS.Radius, TS.Depth);
		GM->OnPlayerDug(R, ToolIndex, HW);
		AimPulse = 1.0;
		HitDip = FMath::Max(HitDip, bSledge && bMelee ? 0.085 : 0.02);
		ToolKick = FMath::Max(ToolKick, bBeam ? 0.05 : 0.04);
		if (Settings.bShake)
		{
			Shake = FMath::Max(Shake, bSledge ? 0.11 : (bBeam ? 0.045 : 0.035));
		}
		Asteroid->SpawnFlash(HW + NW * 8.0, float(TS.Radius) * 0.85f, Col);
	};

	if (In.bMiningHeld && bHit)
	{
		if (!bCanMine)
		{
			CargoWarnTimer -= double(Dt);
			if (CargoWarnTimer <= 0.0)
			{
				CargoWarnTimer = 2.4;
				GM->OnCargoFull();
			}
		}
		else if (bMelee)
		{
			if (!bSwingActive && SwingRest <= 0.0)
			{
				bSwingActive = true;
				SwingT = 0.0;
				SwingDur = FMath::Max(0.08, ToolDef.Swing / FMath::Max(0.05, TS.Rate));
				SwingHitAt = ToolDef.HitAt;
				bSwingHitDone = false;
				GM->PlaySfx(bSledge ? MTAAudio::ESfx::SwingHeavy : MTAAudio::ESfx::Swing, 1.0f);
			}
			bMiningNow = bSwingActive;
		}
		else if (bDrill || bBeam)
		{
			bMiningNow = true;
			FxHitW = WorldOfCore(Hit.Point);
			FxNormalW = FVector(Hit.Normal.X, Hit.Normal.Y, Hit.Normal.Z).GetSafeNormal();
			int32 ItemIdx = -1;
			FxColor = VeinColor(Hit, ItemIdx);
			(void)ItemIdx;
			const FLinearColor ToolColor = bBeam
				? (ToolDef.Id == Tool_Plasma ? FLinearColor(1.0f, 0.35f, 0.8f) : FLinearColor(0.25f, 0.85f, 1.0f))
				: FLinearColor(1.0f, 0.62f, 0.25f);
			bShowBeam = bBeam;
			bShowImpact = true;
			if (bBeam) FxColor = ToolColor;
			if (DigTimer <= 0.0)
			{
				const double Rest = (ToolDef.Round / FMath::Max(0.05, TS.Rate)) * RestMul;
				DigTimer = Rest;
				CoolMax = Rest;
				PerformDig(Hit);
			}
		}
		else if (bSwarm)
		{
			bMiningNow = true;
			FxHitW = WorldOfCore(Hit.Point);
			FxNormalW = FVector(Hit.Normal.X, Hit.Normal.Y, Hit.Normal.Z).GetSafeNormal();
			bShowImpact = true;
			FxColor = FLinearColor(1.0f, 0.56f, 0.2f);
			if (DigTimer <= 0.0)
			{
				const double Rest = (ToolDef.Interval / FMath::Max(0.05, TS.Rate)) * RestMul;
				DigTimer = Rest;
				CoolMax = Rest;
				if (Camera)
				{
					const FVector Muzzle = Camera->GetComponentLocation() + Camera->GetForwardVector() * 60.0
						+ Camera->GetRightVector() * 19.0 - Camera->GetUpVector() * 15.0;
					Asteroid->FireTracer(Muzzle, FxHitW, FLinearColor(1.0f, 0.55f, 0.2f), float(TS.Radius) * 0.9f, false, 0.2f);
				}
				GM->PlaySfx(MTAAudio::ESfx::Launch, 1.0f);
				ToolKick = FMath::Max(ToolKick, 0.14);
				const mta::FDigResult R = GM->DigTerrain(Hit.Point, TS.Radius, TS.Depth);
				GM->OnPlayerDug(R, ToolIndex, FxHitW);
				AimPulse = 1.0;
				if (Settings.bShake) Shake = FMath::Max(Shake, 0.07);
			}
		}
	}

	// Melee swing resolution continues even if the mouse button was released.
	if (bSwingActive)
	{
		SwingT += double(Dt);
		const double S = FMath::Min(1.0, SwingT / FMath::Max(0.05, SwingDur));
		if (!bSwingHitDone && S >= SwingHitAt)
		{
			bSwingHitDone = true;
			SwingRest = ToolDef.Cooldown / FMath::Max(0.05, TS.Rate);
			CoolMax = SwingRest;
			FRayHit Fresh;
			if (CoreRay(TS.Range, Fresh))
			{
				const FVector HW = WorldOfCore(Fresh.Point);
				const FVector NW = FVector(Fresh.Normal.X, Fresh.Normal.Y, Fresh.Normal.Z).GetSafeNormal();
				PerformDig(Fresh);
				bHasAim = true;
				UpdateAimInfo(Fresh);
				UpdateAimRing(HW, NW, TS.Radius);
				GM->PlaySfx(MTAAudio::ESfx::RockBreak, 1.0f);
			}
		}
		if (S >= 1.0)
		{
			bSwingActive = false;
		}
	}

	// Beam / impact visuals follow the current aim point while mining.
	if (bShowBeam && Camera)
	{
		const FVector CamLoc = Camera->GetComponentLocation();
		const FVector CamFwd = Camera->GetForwardVector();
		const FVector CamRight = Camera->GetRightVector();
		const FVector CamUp = Camera->GetUpVector();
		const FVector Muzzle = CamLoc + CamFwd * 64.0 + CamRight * 20.0 - CamUp * 16.0;
		const FVector Delta = FxHitW - Muzzle;
		const float Len = FMath::Max(30.f, float(Delta.Size()));
		const FVector DirB = Len > 1.f ? Delta / Len : FVector::ForwardVector;
		if (BeamMesh)
		{
			BeamMesh->SetWorldLocationAndRotation(Muzzle + DirB * (Len * 0.5f), FRotationMatrix::MakeFromX(DirB).Rotator());
			BeamMesh->SetWorldScale3D(FVector(Len / 100.f, 0.035f, 0.035f));
			BeamMesh->SetVisibility(true);
		}
		if (BeamMat) BeamMat->SetVectorParameterValue(TEXT("Color"), FxColor * 3.2f);
	}
	else if (BeamMesh)
	{
		BeamMesh->SetVisibility(false);
	}
	if (bShowImpact)
	{
		if (ImpactMesh)
		{
			ImpactMesh->SetWorldLocationAndRotation(FxHitW + FxNormalW * 6.0, FRotationMatrix::MakeFromZ(FxNormalW).Rotator());
			const float Sc = FMath::Max(0.25f, float(TS.Radius) * 0.85f);
			ImpactMesh->SetWorldScale3D(FVector(Sc));
			ImpactMesh->SetVisibility(true);
		}
		if (ImpactMat) ImpactMat->SetVectorParameterValue(TEXT("Color"), FxColor * 2.8f);
	}
	else if (ImpactMesh)
	{
		ImpactMesh->SetVisibility(false);
	}

	// Heat/cooldown bars and the periodic mining sound ticks.
	if (bMiningNow && !bMelee) Hold = FMath::Min(3.2, Hold + double(Dt));
	else Hold = FMath::Max(0.0, Hold - double(Dt) * 2.2);
	const double CoolRemain = bMelee ? SwingRest : DigTimer;
	const double CoolMaxV = bMelee ? FMath::Max(0.05, ToolDef.Cooldown / FMath::Max(0.05, TS.Rate)) : FMath::Max(0.05, CoolMax);
	CoolFrac = FMath::Clamp(CoolRemain / CoolMaxV, 0.0, 1.0);
	bCoolActive = bMelee ? (bSwingActive || SwingRest > 0.001) : (CoolRemain > 0.001 || bMiningNow);
	HeatFrac = FMath::Min(1.0, Hold / 3.2);
	if (bMiningNow && !bMelee)
	{
		DrillLoopTimer -= double(Dt);
		if (DrillLoopTimer <= 0.0)
		{
			DrillLoopTimer = bBeam ? 0.16 : 0.21;
			GM->PlaySfx(bBeam ? MTAAudio::ESfx::BeamTick : MTAAudio::ESfx::DrillTick, bBeam ? 1.0f : 0.9f);
		}
		ToolKick = FMath::Max(ToolKick, bBeam ? 0.03 : 0.04);
	}

	UpdateToolPose();
}

mta::Vec3 AMTAPawn::GetCoreFeet() const
{
	if (!GM)
	{
		return mta::Vec3(0.0, 0.0, mta::PlatformDeckTop);
	}
	const FVector Rel = (AstPos - GM->GetAsteroidCenterWorld()) / 100.0;
	return mta::Vec3(Rel.X, Rel.Y, Rel.Z);
}
