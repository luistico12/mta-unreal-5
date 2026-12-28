#include "MTASpaceBackdrop.h"
#include "MTAVisuals.h"
#include "Math/RandomStream.h"
#include "Math/RotationMatrix.h"
#include "Math/Transform.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

AMTASpaceBackdrop::AMTASpaceBackdrop()
{
	PrimaryActorTick.bCanEverTick = false;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = SceneRoot;

	SunLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("SunLight"));
	SunLight->SetupAttachment(SceneRoot);
	SunLight->SetMobility(EComponentMobility::Movable);
	SunLight->SetRelativeRotation(FRotator(-38.f, 28.f, 0.f));
	SunLight->SetIntensity(7.0f);
	SunLight->SetLightColor(FLinearColor(1.0f, 0.94f, 0.84f));

	FillLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("FillLight"));
	FillLight->SetupAttachment(SceneRoot);
	FillLight->SetMobility(EComponentMobility::Movable);
	FillLight->SetRelativeRotation(FRotator(-24.f, 208.f, 0.f));
	FillLight->SetIntensity(1.5f);
	FillLight->SetLightColor(FLinearColor(0.45f, 0.62f, 1.0f));
	FillLight->SetCastShadows(false);
}

void AMTASpaceBackdrop::InitializeBackdrop()
{
	if (bBuilt)
	{
		return;
	}
	bBuilt = true;

	// ------------------------------------------------------------------ Stars
	StarField = NewObject<UInstancedStaticMeshComponent>(this, TEXT("StarField"));
	StarField->SetMobility(EComponentMobility::Movable);
	StarField->SetupAttachment(SceneRoot);
	StarField->SetStaticMesh(MTAVisuals::Sphere());
	UMaterialInstanceDynamic* StarMat = MTAVisuals::MakeMaterial(this, FLinearColor(3.2f, 3.7f, 4.4f), 0.4f);
	StarField->SetMaterial(0, StarMat);
	StarField->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StarField->SetGenerateOverlapEvents(false);
	StarField->SetCastShadow(false);
	AddInstanceComponent(StarField);
	StarField->RegisterComponent();

	FRandomStream Rng(4242);
	for (int32 I = 0; I < 460; ++I)
	{
		const float Z = Rng.FRandRange(-1.f, 1.f);
		const float Phi = Rng.FRandRange(0.f, 2.f * PI);
		const float S = FMath::Sqrt(FMath::Max(0.f, 1.f - Z * Z));
		const FVector Dir(S * FMath::Cos(Phi), S * FMath::Sin(Phi), Z);
		const float Dist = Rng.FRandRange(210000.f, 280000.f);
		const float Size = Rng.FRandRange(2.5f, 7.5f) * (Rng.FRand() < 0.12f ? 2.2f : 1.f);
		StarField->AddInstance(FTransform(FRotator::ZeroRotator, Dir * Dist, FVector(Size)));
	}

	// Sun disc roughly opposite to the sun light direction.
	UMaterialInstanceDynamic* SunMat = MTAVisuals::MakeMaterial(this, FLinearColor(8.0f, 6.2f, 3.0f), 0.3f);
	MTAVisuals::AddShape(this, SceneRoot, MTAVisuals::Sphere(), FVector(-178000.f, -94500.f, 161000.f), FRotator::ZeroRotator,
		FVector(52.f), SunMat, false);

	// ------------------------------------------------------------------ Earth
	EarthRoot = NewObject<USceneComponent>(this, TEXT("EarthRoot"));
	EarthRoot->SetMobility(EComponentMobility::Movable);
	EarthRoot->SetupAttachment(SceneRoot);
	AddInstanceComponent(EarthRoot);
	EarthRoot->RegisterComponent();
	EarthRoot->SetRelativeRotation(FRotator(0.f, 0.f, 18.f));
	EarthY = 58000.f;
	EarthRoot->SetRelativeLocation(FVector(2500.f, EarthY, 24500.f));

	UStaticMesh* SphereMesh = MTAVisuals::Sphere();
	UMaterialInstanceDynamic* OceanMat = MTAVisuals::MakeMaterial(this, MTAVisuals::Hex(0x1b5cae), 0.55f);
	MTAVisuals::AddShape(this, EarthRoot, SphereMesh, FVector::ZeroVector, FRotator::ZeroRotator, FVector(56.f), OceanMat, false);

	// The player always looks from the asteroid towards +Y, so decorate the
	// hemisphere that faces the origin.
	const float R = 2800.f;
	const FVector ToOrigin = FVector(-2500.f, -46000.f, -24500.f).GetSafeNormal();
	const FVector U = FVector::CrossProduct(ToOrigin, FVector::UpVector).GetSafeNormal();
	const FVector V = FVector::CrossProduct(ToOrigin, U).GetSafeNormal();

	struct FPatch { float A; float B; float Size; float Flat; uint32 Color; float Radius; };
	const FPatch Patches[] = {
		{ 0.02f, 0.06f, 15.f, 0.30f, 0x3f8f52, R - 40.f },
		{ 0.30f, 0.34f, 8.5f, 0.34f, 0x9c8d5c, R - 20.f },
		{ -0.24f, 0.30f, 7.5f, 0.34f, 0x3a8548, R - 20.f },
		{ 0.16f, -0.34f, 7.0f, 0.34f, 0x4a9558, R - 20.f },
		{ -0.36f, -0.20f, 5.5f, 0.34f, 0xa19260, R - 20.f },
		{ 0.44f, -0.10f, 4.5f, 0.34f, 0x3c8a4e, R - 10.f },
		{ -0.10f, 0.52f, 5.0f, 0.36f, 0xe6edf5, R - 30.f },
		{ -0.46f, 0.12f, 5.0f, 0.34f, 0x3f8f52, R - 20.f },
		{ 0.34f, 0.06f, 4.2f, 0.36f, 0xebf1f7, R + 55.f },
		{ -0.06f, -0.52f, 5.5f, 0.36f, 0xedf2f8, R + 65.f },
		{ 0.50f, 0.42f, 6.5f, 0.32f, 0x9c8d5c, R - 20.f },
		{ -0.14f, 0.14f, 9.0f, 0.22f, 0xf0f4f9, R + 80.f }
	};
	for (const FPatch& P : Patches)
	{
		const FVector Dir = (ToOrigin + U * P.A + V * P.B).GetSafeNormal();
		const FVector Pos = Dir * P.Radius;
		const FRotator Rot = FRotationMatrix::MakeFromZ(Dir).Rotator();
		UMaterialInstanceDynamic* Mat = MTAVisuals::MakeMaterial(this, MTAVisuals::Hex(P.Color), 0.75f);
		MTAVisuals::AddShape(this, EarthRoot, SphereMesh, Pos, Rot, FVector(P.Size, P.Size, P.Size * P.Flat), Mat, false);
	}

	// Polar cap.
	const FVector North = (ToOrigin + V * 0.95f - U * 0.1f).GetSafeNormal();
	UMaterialInstanceDynamic* IceMat = MTAVisuals::MakeMaterial(this, MTAVisuals::Hex(0xeef4fa), 0.7f);
	MTAVisuals::AddShape(this, EarthRoot, SphereMesh, North * (R - 30.f), FRotationMatrix::MakeFromZ(North).Rotator(),
		FVector(14.f, 14.f, 3.5f), IceMat, false);
}

void AMTASpaceBackdrop::UpdateEarth(float DeltaSeconds, int32 Day, bool bImpactEarth, int32 DeadlineDays)
{
	if (!EarthRoot)
	{
		return;
	}
	const float T = FMath::Clamp(float(Day - 1) / float(FMath::Max(1, DeadlineDays - 1)), 0.f, 1.f);
	const float TargetY = (bImpactEarth && Day >= 1) ? FMath::Lerp(56000.f, 39000.f, T) : 46000.f;
	EarthY = FMath::FInterpTo(EarthY, TargetY, DeltaSeconds, 0.9f);
	EarthRoot->SetRelativeLocation(FVector(2500.f, EarthY, 24500.f));
}
