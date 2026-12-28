#include "MTAStation.h"
#include "MTAVisuals.h"
#include "MTAUnreal.h"
#include "Math/RotationMatrix.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace mta;

AMTAStation::AMTAStation()
{
	PrimaryActorTick.bCanEverTick = false;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = SceneRoot;
}

UStaticMeshComponent* AMTAStation::AddPart(UStaticMesh* Mesh, const FVector& Loc, const FRotator& Rot, const FVector& Scale,
	uint32 HexColor, float Roughness, bool bCastShadow)
{
	UMaterialInstanceDynamic* Mat = MTAVisuals::MakeMaterial(this, MTAVisuals::Hex(HexColor), Roughness);
	return MTAVisuals::AddShape(this, SceneRoot, Mesh, Loc, Rot, Scale, Mat, bCastShadow);
}

void AMTAStation::InitializeStation()
{
	if (bBuilt)
	{
		return;
	}
	bBuilt = true;
	BuildHull();
	BuildGuns();
	BuildRocket();
}

void AMTAStation::BuildHull()
{
	UStaticMesh* CubeMesh = MTAVisuals::Cube();
	UStaticMesh* SphereMesh = MTAVisuals::Sphere();
	UStaticMesh* CylMesh = MTAVisuals::Cylinder();
	UStaticMesh* ConeMesh = MTAVisuals::Cone();

	const uint32 Hull = 0xd7d1c4, HullBlue = 0x8fa7bc, HullDark = 0x4a5563, Orange = 0xf08a3c;
	const uint32 Steel = 0x39424e, Glass = 0x5cc9ea, Panel = 0x1d3f8a, PanelLine = 0x8a99b5;

	// Local frame: +X points towards the asteroid and every gun muzzle.
	AddPart(SphereMesh, FVector(0, 0, 0), FRotator::ZeroRotator, FVector(7.6f, 7.6f, 6.6f), Hull, 0.5f);
	AddPart(CylMesh, FVector(0, 0, 0), FRotator(90.f, 0.f, 0.f), FVector(2.55f, 2.55f, 9.0f), HullBlue, 0.5f);
	AddPart(CylMesh, FVector(330, 0, 0), FRotator(90.f, 0.f, 0.f), FVector(2.68f, 2.68f, 0.3f), Orange, 0.5f);
	AddPart(CylMesh, FVector(-330, 0, 0), FRotator(90.f, 0.f, 0.f), FVector(2.68f, 2.68f, 0.3f), Orange, 0.5f);
	AddPart(CylMesh, FVector(470, 0, 0), FRotator(90.f, 0.f, 0.f), FVector(2.1f, 2.1f, 1.3f), HullDark, 0.6f);
	AddPart(CylMesh, FVector(555, 0, 0), FRotator(90.f, 0.f, 0.f), FVector(1.45f, 1.45f, 0.5f), Steel, 0.5f);
	AddPart(SphereMesh, FVector(600, 0, 0), FRotator::ZeroRotator, FVector(1.5f, 1.5f, 1.5f), Orange, 0.4f);

	// Habitat module across the hull.
	AddPart(CylMesh, FVector(-110, 0, 0), FRotator(0.f, 0.f, 90.f), FVector(1.95f, 1.95f, 6.6f), Hull, 0.5f);
	AddPart(CylMesh, FVector(-110, 245, 0), FRotator(0.f, 0.f, 90.f), FVector(2.04f, 2.04f, 0.22f), Orange, 0.5f);
	AddPart(CylMesh, FVector(-110, -245, 0), FRotator(0.f, 0.f, 90.f), FVector(2.04f, 2.04f, 0.22f), Orange, 0.5f);
	AddPart(SphereMesh, FVector(-110, 350, 0), FRotator::ZeroRotator, FVector(2.1f, 2.1f, 2.1f), HullBlue, 0.45f);
	AddPart(SphereMesh, FVector(-110, -350, 0), FRotator::ZeroRotator, FVector(2.1f, 2.1f, 2.1f), HullBlue, 0.45f);

	// Cyan cabin windows.
	for (int32 I = 0; I < 6; ++I)
	{
		const float Ang = float(I) * (2.f * PI / 6.f);
		const FVector Loc(215.f, FMath::Cos(Ang) * 253.f, FMath::Sin(Ang) * 253.f);
		AddPart(CubeMesh, Loc, FRotator(0.f, 0.f, FMath::RadiansToDegrees(Ang)), FVector(0.34f, 0.1f, 0.16f), Glass, 0.25f, false);
	}

	// Solar wings (three panels per side).
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		for (int32 I = 0; I < 3; ++I)
		{
			const float Y = float(Side) * (420.f + float(I) * 225.f);
			AddPart(CubeMesh, FVector(-140, Y, 0), FRotator::ZeroRotator, FVector(3.8f, 2.05f, 0.08f), Panel, 0.28f, false);
			AddPart(CubeMesh, FVector(-140, Y - float(Side) * 105.f, 0), FRotator::ZeroRotator, FVector(3.9f, 0.05f, 0.12f), PanelLine, 0.4f, false);
		}
		AddPart(CubeMesh, FVector(-140, float(Side) * 300.f, 0), FRotator::ZeroRotator, FVector(0.7f, 0.5f, 0.22f), Steel, 0.5f);
	}

	// Docking arm and antenna mast.
	AddPart(CubeMesh, FVector(-140, 0, 250), FRotator(0.f, 0.f, -18.f * 1.f), FVector(0.32f, 0.32f, 3.4f), Steel, 0.5f);
	AddPart(SphereMesh, FVector(-140, 0, 425), FRotator::ZeroRotator, FVector(1.15f, 1.15f, 0.55f), Orange, 0.45f);
	AddPart(CylMesh, FVector(120, -420, 0), FRotator(0.f, 0.f, 0.f), FVector(0.09f, 0.09f, 5.5f), Steel, 0.5f);
	AddPart(ConeMesh, FVector(120, -420, 275), FRotator::ZeroRotator, FVector(0.42f, 0.42f, 0.5f), Orange, 0.45f);
}

void AMTAStation::BuildGuns()
{
	UStaticMesh* CylMesh = MTAVisuals::Cylinder();
	UStaticMesh* CubeMesh = MTAVisuals::Cube();
	GunMountMeshes.Reserve(GunCount * 3);
	GunHardpoints.Reserve(GunCount * 3);

	UMaterialInstanceDynamic* HousingMat = MTAVisuals::MakeMaterial(this, MTAVisuals::Hex(0x39424e), 0.6f);
	for (int32 K = 0; K < GunCount; ++K)
	{
		const uint32 GunColor = Guns()[K].Color;
		UMaterialInstanceDynamic* BarrelMat = MTAVisuals::MakeMaterial(this, MTAVisuals::Hex(GunColor), 0.4f);
		for (int32 M = 0; M < 3; ++M)
		{
			// Three rings around the hull axis at different X positions; each
			// gun family sits at its own angle on every ring.
			const float Ang = FMath::DegreesToRadians(float(K) * 40.f + float(M) * 25.f);
			const float Radius = 235.f + float(K % 3) * 22.f; // cm around the hull axis
			const float X = 405.f + float(M) * 75.f + float(K % 3) * 18.f;
			const FVector Loc(X, FMath::Cos(Ang) * Radius, FMath::Sin(Ang) * Radius);

			MTAVisuals::AddShape(this, SceneRoot, CubeMesh, Loc, FRotator(0.f, FMath::RadiansToDegrees(Ang), 0.f),
				FVector(0.52f, 0.62f, 0.62f), HousingMat, true);

			UStaticMeshComponent* Barrel = MTAVisuals::AddShape(this, SceneRoot, CylMesh, Loc + FVector(112.f, 0.f, 0.f),
				FRotator(90.f, 0.f, 0.f), FVector(0.26f, 0.26f, 1.75f), BarrelMat, true);
			if (Barrel)
			{
				Barrel->SetVisibility(false);
			}
			GunMountMeshes.Add(Barrel);
			GunHardpoints.Add(Loc + FVector(214.f, 0.f, 0.f));
		}
	}
}

void AMTAStation::BuildRocket()
{
	RocketRoot = NewObject<USceneComponent>(this, TEXT("TradeRocket"));
	RocketRoot->SetMobility(EComponentMobility::Movable);
	RocketRoot->SetupAttachment(SceneRoot);
	AddInstanceComponent(RocketRoot);
	RocketRoot->RegisterComponent();

	UStaticMesh* CubeMesh = MTAVisuals::Cube();
	UStaticMesh* SphereMesh = MTAVisuals::Sphere();
	UStaticMesh* CylMesh = MTAVisuals::Cylinder();
	UStaticMesh* ConeMesh = MTAVisuals::Cone();

	UMaterialInstanceDynamic* HullMat = MTAVisuals::MakeMaterial(this, MTAVisuals::Hex(0xded8cc), 0.45f);
	UMaterialInstanceDynamic* OrangeMat = MTAVisuals::MakeMaterial(this, MTAVisuals::Hex(0xf08a3c), 0.5f);
	UMaterialInstanceDynamic* DarkMat = MTAVisuals::MakeMaterial(this, MTAVisuals::Hex(0x2b323a), 0.6f);
	UMaterialInstanceDynamic* GlowMat = MTAVisuals::MakeMaterial(this, FLinearColor(0.3f, 0.85f, 1.0f), 0.3f);

	RocketParts.Reset();
	RocketParts.Add(MTAVisuals::AddShape(this, RocketRoot, CylMesh, FVector(0, 0, 0), FRotator(90.f, 0.f, 0.f), FVector(1.15f, 1.15f, 3.6f), HullMat, false));
	RocketParts.Add(MTAVisuals::AddShape(this, RocketRoot, ConeMesh, FVector(245, 0, 0), FRotator(-90.f, 0.f, 0.f), FVector(1.1f, 1.1f, 1.7f), OrangeMat, false));
	RocketParts.Add(MTAVisuals::AddShape(this, RocketRoot, CylMesh, FVector(-155, 0, 0), FRotator(90.f, 0.f, 0.f), FVector(1.2f, 1.2f, 0.22f), OrangeMat, false));
	RocketParts.Add(MTAVisuals::AddShape(this, RocketRoot, CylMesh, FVector(-195, 0, 0), FRotator(90.f, 0.f, 0.f), FVector(0.82f, 0.82f, 0.45f), DarkMat, false));
	RocketParts.Add(MTAVisuals::AddShape(this, RocketRoot, SphereMesh, FVector(-228, 0, 0), FRotator::ZeroRotator, FVector(0.7f, 0.7f, 0.7f), GlowMat, false));
	for (int32 I = 0; I < 4; ++I)
	{
		const float Ang = float(I) * (PI * 0.5f) + PI * 0.25f;
		const FVector Offset(-150.f, FMath::Cos(Ang) * 92.f, FMath::Sin(Ang) * 92.f);
		RocketParts.Add(MTAVisuals::AddShape(this, RocketRoot, CubeMesh, Offset, FRotator(0.f, 0.f, FMath::RadiansToDegrees(Ang)),
			FVector(9.0f, 0.28f, 1.0f), OrangeMat, false));
	}
	RocketRoot->SetVisibility(false, true);
	// Keep the parts referenced so they stay in memory across visibility changes.
	for (UStaticMeshComponent* P : RocketParts)
	{
		if (P)
		{
			P->SetVisibility(false);
		}
	}
	RocketParts.Reset();
}

void AMTAStation::SetGunLevels(const FLevelStats& Stats)
{
	for (int32 K = 0; K < GunCount; ++K)
	{
		const int32 Level = Stats.Ship[K].Level;
		for (int32 M = 0; M < 3; ++M)
		{
			const int32 Index = K * 3 + M;
			if (GunMountMeshes.IsValidIndex(Index) && GunMountMeshes[Index])
			{
				GunMountMeshes[Index]->SetVisibility(Level > M);
			}
		}
	}
}

FVector AMTAStation::GetMuzzleWorld(int32 GunIndex, int32 Mount) const
{
	const int32 Index = GunIndex * 3 + FMath::Clamp(Mount, 0, 2);
	if (!GunHardpoints.IsValidIndex(Index))
	{
		return GetActorLocation();
	}
	return GetActorTransform().TransformPositionNoScale(GunHardpoints[Index]);
}

void AMTAStation::ResetOrbit()
{
	bOrbitInitialized = false;
	OrbitClock = 0.f;
}

void AMTAStation::UpdateOrbit(float TimeSeconds, float DeltaSeconds)
{
	if (!bOrbitInitialized)
	{
		bOrbitInitialized = true;
		const float Angle = 0.65f + TimeSeconds * (2.f * PI / 90.f);
		const FVector Pos = CenterWorld + (AxisU * FMath::Cos(Angle) + AxisV * FMath::Sin(Angle)) * OrbitRadiusCm;
		SetActorLocationAndRotation(Pos, FRotationMatrix::MakeFromX((CenterWorld - Pos).GetSafeNormal()).Rotator());
	}
	const float Angle = 0.65f + TimeSeconds * (2.f * PI / 90.f);
	const FVector Pos = CenterWorld + (AxisU * FMath::Cos(Angle) + AxisV * FMath::Sin(Angle)) * OrbitRadiusCm;
	const FVector ToCenter = (CenterWorld - Pos).GetSafeNormal();
	SetActorLocationAndRotation(Pos, FRotationMatrix::MakeFromX(ToCenter).Rotator());

	if (bRocketActive && RocketRoot)
	{
		RocketTime += DeltaSeconds;
		const float Travel = RocketTime * 30000.f + RocketTime * RocketTime * 5200.f;
		const FVector P = RocketStartWorld + RocketDir * Travel;
		RocketRoot->SetWorldLocationAndRotation(P, FRotationMatrix::MakeFromX(RocketDir).Rotator());
		if (RocketTime > 8.5f)
		{
			bRocketActive = false;
			RocketRoot->SetVisibility(false, true);
		}
	}
}

void AMTAStation::LaunchTradeRocket()
{
	if (!RocketRoot)
	{
		return;
	}
	RocketStartWorld = GetActorTransform().TransformPositionNoScale(FVector(-700.f, 0.f, -260.f));
	RocketDir = FVector(0.06f, 0.94f, 0.32f).GetSafeNormal();
	RocketTime = 0.f;
	bRocketActive = true;
	RocketRoot->SetWorldLocationAndRotation(RocketStartWorld, FRotationMatrix::MakeFromX(RocketDir).Rotator());
	RocketRoot->SetVisibility(true, true);
}
