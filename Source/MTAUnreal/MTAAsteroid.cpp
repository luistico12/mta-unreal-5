#include "MTAAsteroid.h"
#include "MTAUnreal.h"
#include "MTAVisuals.h"
#include "ProceduralMeshComponent.h"
#include "Math/RandomStream.h"
#include "Math/RotationMatrix.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace mta;

namespace
{
	constexpr float ChunkCellsF = float(TerrainChunkCells);

	FLinearColor ChunkColor(int32 Section)
	{
		static const uint32 Palette[] = { 0x716b62, 0x7b7266, 0x66625e, 0x857a6b, 0x615f63, 0x766f69 };
		const uint32 Base = Palette[(Section * 5 + 1) % 6];
		const float Vary = 0.86f + 0.06f * float((Section * 7) % 5);
		FLinearColor C = MTAVisuals::Hex(Base);
		C.R *= Vary;
		C.G *= Vary;
		C.B *= Vary;
		return C;
	}
}

AMTAAsteroid::AMTAAsteroid()
{
	PrimaryActorTick.bCanEverTick = false;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = SceneRoot;

	TerrainMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("TerrainMesh"));
	TerrainMesh->SetupAttachment(SceneRoot);
	TerrainMesh->bUseAsyncCooking = false;
	TerrainMesh->SetMobility(EComponentMobility::Movable);
	TerrainMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TerrainMesh->SetGenerateOverlapEvents(false);
}

UStaticMeshComponent* AMTAAsteroid::AddPart(UStaticMesh* Mesh, const FVector& Loc, const FRotator& Rot, const FVector& Scale,
	uint32 HexColor, float Roughness, bool bCastShadow)
{
	UMaterialInstanceDynamic* Mat = MTAVisuals::MakeMaterial(this, MTAVisuals::Hex(HexColor), Roughness);
	return MTAVisuals::AddShape(this, SceneRoot, Mesh, Loc, Rot, Scale, Mat, bCastShadow);
}

void AMTAAsteroid::InitializeAsteroid()
{
	if (bBuilt)
	{
		return;
	}
	bBuilt = true;

	ChunkMats.Reserve(TerrainMaxChunks);
	for (int32 I = 0; I < TerrainMaxChunks; ++I)
	{
		ChunkMats.Add(MTAVisuals::MakeMaterial(this, ChunkColor(I), 0.95f));
	}
	ChunkCreated.Init(false, TerrainMaxChunks);

	OreMats.Reserve(ItemCount);
	for (int32 I = 0; I < ItemCount; ++I)
	{
		OreMats.Add(MTAVisuals::MakeMaterial(this, MTAVisuals::Hex(Items()[I].Color), 0.5f));
	}

	// Seed the terrain once so vein markers can be created; ResetAsteroid
	// replaces the data right afterwards.
	TerrainCore.Reset(Terrain::SeedForLevel(0));

	BuildPlatform();
	BuildFxPools();
	EnsureVeinMarkers();

	Flashes.Init(FFlashState(), MaxFlashes);
	Tracers.Init(FTracerState(), MaxTracers);
}

void AMTAAsteroid::BuildPlatform()
{
	UStaticMesh* CubeMesh = MTAVisuals::Cube();
	UStaticMesh* CylMesh = MTAVisuals::Cylinder();
	UStaticMesh* SphereMesh = MTAVisuals::Sphere();
	UStaticMesh* ConeMesh = MTAVisuals::Cone();

	const uint32 Steel = 0x3b4552, DarkSteel = 0x252c35, LightHull = 0xd9d3c6, Orange = 0xf08a3c;
	const uint32 Glass = 0x5cc9ea, PadDark = 0x1d2530;

	// Landing deck (top at 59.5 m -> local 5950 cm) and structural frame.
	AddPart(CubeMesh, FVector(0, 0, 5900), FRotator::ZeroRotator, FVector(7.2f, 7.2f, 1.0f), Steel, 0.7f);
	AddPart(CubeMesh, FVector(0, 0, 5830), FRotator::ZeroRotator, FVector(5.6f, 5.6f, 0.4f), DarkSteel, 0.8f);
	AddPart(CubeMesh, FVector(0, 356, 5952), FRotator::ZeroRotator, FVector(7.0f, 0.08f, 0.04f), Orange, 0.6f);
	AddPart(CubeMesh, FVector(0, -356, 5952), FRotator::ZeroRotator, FVector(7.0f, 0.08f, 0.04f), Orange, 0.6f);
	AddPart(CubeMesh, FVector(356, 0, 5952), FRotator::ZeroRotator, FVector(0.08f, 7.0f, 0.04f), Orange, 0.6f);
	AddPart(CubeMesh, FVector(-356, 0, 5952), FRotator::ZeroRotator, FVector(0.08f, 7.0f, 0.04f), Orange, 0.6f);

	// Corner legs with feet reaching down to the rock.
	for (int32 SX = -1; SX <= 1; SX += 2)
	{
		for (int32 SY = -1; SY <= 1; SY += 2)
		{
			const FVector Corner(float(SX) * 300.f, float(SY) * 300.f, 0.f);
			AddPart(CylMesh, Corner + FVector(0, 0, 5600), FRotator(6.f * SX, 0.f, -6.f * SY), FVector(0.36f, 0.36f, 1.7f), DarkSteel, 0.8f);
			AddPart(CylMesh, Corner + FVector(0, 0, 5745), FRotator::ZeroRotator, FVector(0.95f, 0.95f, 0.14f), PadDark, 0.85f);
			AddPart(ConeMesh, Corner + FVector(0, 0, 5762), FRotator(180.f, 0.f, 0.f), FVector(0.48f, 0.48f, 0.55f), DarkSteel, 0.6f);
		}
	}

	// Landing pads for the four airlocks (visible cyan markers on the deck).
	AddPart(CubeMesh, FVector(145, 0, 5953), FRotator::ZeroRotator, FVector(0.62f, 0.62f, 0.06f), Glass, 0.35f);
	AddPart(CubeMesh, FVector(-145, 0, 5953), FRotator::ZeroRotator, FVector(0.62f, 0.62f, 0.06f), Glass, 0.35f);
	AddPart(CubeMesh, FVector(0, 145, 5953), FRotator::ZeroRotator, FVector(0.62f, 0.62f, 0.06f), Glass, 0.35f);
	AddPart(CubeMesh, FVector(0, -145, 5953), FRotator::ZeroRotator, FVector(0.62f, 0.62f, 0.06f), Glass, 0.35f);

	// Lander NA-1: hull, heat shield, orange ring, cockpit, nose cone, legs.
	AddPart(CylMesh, FVector(0, 0, 6000), FRotator::ZeroRotator, FVector(2.55f, 2.55f, 0.42f), DarkSteel, 0.7f);
	AddPart(CylMesh, FVector(0, 0, 6130), FRotator::ZeroRotator, FVector(2.28f, 2.28f, 2.2f), LightHull, 0.45f);
	AddPart(CylMesh, FVector(0, 0, 6105), FRotator::ZeroRotator, FVector(2.33f, 2.33f, 0.26f), Orange, 0.5f);
	AddPart(ConeMesh, FVector(0, 0, 6390), FRotator::ZeroRotator, FVector(1.9f, 1.9f, 1.25f), LightHull, 0.45f);
	AddPart(CubeMesh, FVector(0, 112, 6215), FRotator(0.f, 0.f, 0.f), FVector(1.05f, 0.14f, 0.5f), Glass, 0.25f);
	AddPart(CubeMesh, FVector(60, 110, 6215), FRotator::ZeroRotator, FVector(0.14f, 0.16f, 0.54f), DarkSteel, 0.6f);
	AddPart(CylMesh, FVector(-34, -110, 6135), FRotator::ZeroRotator, FVector(0.55f, 0.55f, 0.18f), DarkSteel, 0.6f);
	AddPart(CylMesh, FVector(34, -110, 6135), FRotator::ZeroRotator, FVector(0.55f, 0.55f, 0.18f), DarkSteel, 0.6f);
	for (int32 SX = -1; SX <= 1; SX += 2)
	{
		for (int32 SY = -1; SY <= 1; SY += 2)
		{
			AddPart(CylMesh, FVector(float(SX) * 135.f, float(SY) * 135.f, 5985.f), FRotator(float(SX) * 10.f, 0.f, float(SY) * -10.f),
				FVector(0.15f, 0.15f, 1.5f), DarkSteel, 0.7f);
			AddPart(CylMesh, FVector(float(SX) * 165.f, float(SY) * 165.f, 5958.f), FRotator::ZeroRotator,
				FVector(0.62f, 0.62f, 0.12f), Steel, 0.8f);
		}
	}
	AddPart(CylMesh, FVector(0, 0, 6310), FRotator::ZeroRotator, FVector(0.09f, 0.09f, 1.2f), Steel, 0.6f);
	AddPart(SphereMesh, FVector(0, 0, 6372), FRotator::ZeroRotator, FVector(0.22f, 0.22f, 0.22f), Orange, 0.5f);

	// Glowing thruster nozzles under the deck corners + one shared point light.
	PlatformGlowMat = MTAVisuals::MakeMaterial(this, FLinearColor(0.25f, 0.8f, 1.0f), 0.3f);
	for (int32 SX = -1; SX <= 1; SX += 2)
	{
		for (int32 SY = -1; SY <= 1; SY += 2)
		{
			MTAVisuals::AddShape(this, SceneRoot, SphereMesh, FVector(float(SX) * 300.f, float(SY) * 300.f, 5772.f),
				FRotator::ZeroRotator, FVector(0.42f, 0.42f, 0.6f), PlatformGlowMat, false);
		}
	}

	PlatformLight = NewObject<UPointLightComponent>(this);
	PlatformLight->SetMobility(EComponentMobility::Movable);
	PlatformLight->SetupAttachment(SceneRoot);
	PlatformLight->SetRelativeLocation(FVector(0, 0, 6050));
	PlatformLight->SetIntensity(3600.f);
	PlatformLight->SetAttenuationRadius(1800.f);
	PlatformLight->SetLightColor(FLinearColor(0.5f, 0.86f, 1.0f));
	PlatformLight->SetCastShadows(false);
	AddInstanceComponent(PlatformLight);
	PlatformLight->RegisterComponent();
}

void AMTAAsteroid::BuildFxPools()
{
	UStaticMesh* SphereMesh = MTAVisuals::Sphere();
	UStaticMesh* CubeMesh = MTAVisuals::Cube();
	FlashMeshes.Reserve(MaxFlashes);
	FlashMats.Reserve(MaxFlashes);
	for (int32 I = 0; I < MaxFlashes; ++I)
	{
		UMaterialInstanceDynamic* Mat = MTAVisuals::MakeMaterial(this, FLinearColor::White, 0.4f);
		UStaticMeshComponent* C = MTAVisuals::AddShape(this, SceneRoot, SphereMesh, FVector(0, 0, 5900), FRotator::ZeroRotator,
			FVector(0.2f), Mat, false);
		C->SetVisibility(false);
		FlashMeshes.Add(C);
		FlashMats.Add(Mat);
	}
	TracerMeshes.Reserve(MaxTracers);
	TracerMats.Reserve(MaxTracers);
	for (int32 I = 0; I < MaxTracers; ++I)
	{
		UMaterialInstanceDynamic* Mat = MTAVisuals::MakeMaterial(this, FLinearColor::White, 0.3f);
		UStaticMeshComponent* C = MTAVisuals::AddShape(this, SceneRoot, CubeMesh, FVector(0, 0, 5900), FRotator::ZeroRotator,
			FVector(0.1f), Mat, false);
		C->SetVisibility(false);
		TracerMeshes.Add(C);
		TracerMats.Add(Mat);
	}
}

void AMTAAsteroid::EnsureVeinMarkers()
{
	const std::vector<FVein>& Veins = TerrainCore.Veins();
	if (VeinMeshes.Num() == int32(Veins.size()))
	{
		return;
	}
	for (UStaticMeshComponent* Old : VeinMeshes)
	{
		if (Old)
		{
			Old->DestroyComponent();
		}
	}
	VeinMeshes.Reset();
	VeinBaseScale.Reset();
	VeinMeshes.Reserve(int32(Veins.size()));
	VeinBaseScale.Reserve(int32(Veins.size()));

	for (int32 I = 0; I < int32(Veins.size()); ++I)
	{
		const FVein& V = Veins[I];
		const bool bCrystal = V.Item == ItemIce || V.Item == ItemAmethyst || V.Item == ItemCrystal
			|| V.Item == ItemEmerald || V.Item == ItemRuby || V.Item == ItemPlasmit;
		UStaticMesh* Mesh = bCrystal ? MTAVisuals::Cone() : MTAVisuals::Sphere();
		const float R = FMath::Max(0.5f, float(V.Radius));
		FRandomStream Rng(I * 7919 + 13);
		const FVector Scale = bCrystal
			? FVector(1.55f * R * Rng.FRandRange(0.85f, 1.15f), 1.55f * R * Rng.FRandRange(0.85f, 1.15f), 2.7f * R * Rng.FRandRange(0.8f, 1.2f))
			: FVector(1.9f * R * Rng.FRandRange(0.85f, 1.1f), 2.0f * R * Rng.FRandRange(0.85f, 1.1f), 1.7f * R * Rng.FRandRange(0.85f, 1.1f));
		const FRotator Rot = bCrystal
			? FRotator(Rng.FRandRange(-32.f, 32.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-32.f, 32.f))
			: FRotator(Rng.FRandRange(-25.f, 25.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-25.f, 25.f));
		UStaticMeshComponent* C = MTAVisuals::AddShape(this, SceneRoot, Mesh, FVector(V.Center.X, V.Center.Y, V.Center.Z) * 100.0,
			Rot, Scale, OreMats.IsValidIndex(V.Item) ? OreMats[V.Item].Get() : nullptr, true);
		VeinMeshes.Add(C);
		VeinBaseScale.Add(Scale);
	}
}

void AMTAAsteroid::UpdateVeinMarkers()
{
	const std::vector<FVein>& Veins = TerrainCore.Veins();
	for (int32 I = 0; I < VeinMeshes.Num() && I < int32(Veins.size()); ++I)
	{
		UStaticMeshComponent* C = VeinMeshes[I];
		if (!C)
		{
			continue;
		}
		const FVein& V = Veins[I];
		if (V.Remaining <= 1e-4 || V.Total <= 1e-9)
		{
			C->SetVisibility(false);
			continue;
		}
		const float Frac = FMath::Clamp(float(V.Remaining / V.Total), 0.f, 1.f);
		const float Shrink = FMath::Pow(Frac, 0.34f);
		C->SetVisibility(true);
		// Keep the base scale and only vary the size through the relative scale.
		const FVector S = VeinBaseScale[I] * FMath::Max(0.25f, Shrink);
		const FVector Loc(V.Center.X * 100.0, V.Center.Y * 100.0, V.Center.Z * 100.0);
		C->SetRelativeLocation(Loc);
		C->SetRelativeScale3D(S);
	}
}

void AMTAAsteroid::RefreshChunk(int32 Face, int32 Cx, int32 Cy, bool bCreate)
{
	const int32 Section = Terrain::ChunkIndex(Face, Cx, Cy);
	const int32 N = TerrainChunkCells;
	const int32 G = N + 1;
	const int32 I0 = Cx * N;
	const int32 J0 = Cy * N;

	TArray<FVector> Verts;
	Verts.SetNumUninitialized(G * G);
	TArray<FVector> Normals;
	Normals.SetNumUninitialized(G * G);
	TArray<FVector2D> UVs;
	UVs.SetNumUninitialized(G * G);
	for (int32 LI = 0; LI < G; ++LI)
	{
		for (int32 LJ = 0; LJ < G; ++LJ)
		{
			const int32 Index = LI * G + LJ;
			const Vec3 P = TerrainCore.VertexPosition(Face, I0 + LI, J0 + LJ);
			Verts[Index] = FVector(P.X, P.Y, P.Z) * 100.0;
			const Vec3 Nrm = TerrainCore.SurfaceNormal(TerrainCore.VertexDir(Face, I0 + LI, J0 + LJ));
			Normals[Index] = FVector(Nrm.X, Nrm.Y, Nrm.Z).GetSafeNormal();
			UVs[Index] = FVector2D(float(LI) / ChunkCellsF, float(LJ) / ChunkCellsF);
		}
	}

	const FVector P00 = Verts[0];
	const FVector P10 = Verts[1 * G + 0];
	const FVector P01 = Verts[0 * G + 1];
	const FVector P11 = Verts[1 * G + 1];
	const FVector Center = (P00 + P10 + P01 + P11) * 0.25;
	// Unreal front faces are clockwise: the triangle cross product must point
	// toward the asteroid centre (against the outward normal). Flip the base
	// triangulation when its cross product points outward.
	const bool bFlip = FVector::DotProduct(FVector::CrossProduct(P10 - P00, P11 - P00), Center) > 0.0;

	TArray<int32> Tris;
	Tris.Reserve(N * N * 6);
	for (int32 LI = 0; LI < N; ++LI)
	{
		for (int32 LJ = 0; LJ < N; ++LJ)
		{
			const int32 A = LI * G + LJ;
			const int32 B = (LI + 1) * G + LJ;
			const int32 C = (LI + 1) * G + (LJ + 1);
			const int32 D = LI * G + (LJ + 1);
			if (bFlip)
			{
				Tris.Add(A); Tris.Add(C); Tris.Add(B);
				Tris.Add(A); Tris.Add(D); Tris.Add(C);
			}
			else
			{
				Tris.Add(A); Tris.Add(B); Tris.Add(C);
				Tris.Add(A); Tris.Add(C); Tris.Add(D);
			}
		}
	}

	TArray<FLinearColor> Colors;
	Colors.Init(FLinearColor(1.f, 1.f, 1.f, 1.f), G * G);
	TArray<FProcMeshTangent> Tangents;

	if (bCreate || !ChunkCreated.IsValidIndex(Section) || !ChunkCreated[Section])
	{
		TerrainMesh->CreateMeshSection_LinearColor(Section, Verts, Tris, Normals, UVs, Colors, Tangents, false);
		if (ChunkMats.IsValidIndex(Section) && ChunkMats[Section])
		{
			TerrainMesh->SetMaterial(Section, ChunkMats[Section]);
		}
		if (ChunkCreated.IsValidIndex(Section))
		{
			ChunkCreated[Section] = true;
		}
	}
	else
	{
		TerrainMesh->UpdateMeshSection_LinearColor(Section, Verts, Normals, UVs, Colors, Tangents, false);
	}
}

void AMTAAsteroid::RefreshAllChunks()
{
	for (int32 Face = 0; Face < TerrainFaces; ++Face)
	{
		for (int32 Cy = 0; Cy < TerrainChunks; ++Cy)
		{
			for (int32 Cx = 0; Cx < TerrainChunks; ++Cx)
			{
				RefreshChunk(Face, Cx, Cy, false);
			}
		}
	}
}

void AMTAAsteroid::DeactivateAllFx()
{
	for (int32 I = 0; I < FlashMeshes.Num(); ++I)
	{
		Flashes[I].bActive = false;
		if (FlashMeshes[I]) FlashMeshes[I]->SetVisibility(false);
	}
	for (int32 I = 0; I < TracerMeshes.Num(); ++I)
	{
		Tracers[I].bActive = false;
		if (TracerMeshes[I]) TracerMeshes[I]->SetVisibility(false);
	}
}

void AMTAAsteroid::ResetAsteroid(int32 AsteroidLevel, const FString& SavedTerrain, bool bHasSaved)
{
	bool bRestored = false;
	if (bHasSaved && !SavedTerrain.IsEmpty())
	{
		const std::string Utf8(TCHAR_TO_UTF8(*SavedTerrain));
		bRestored = TerrainCore.Restore(Utf8);
		if (!bRestored)
		{
			UE_LOG(LogMTA, Warning, TEXT("Saved terrain could not be restored; generating asteroid level %d instead."), AsteroidLevel);
		}
	}
	if (!bRestored)
	{
		TerrainCore.Reset(Terrain::SeedForLevel(AsteroidLevel));
	}
	EnsureVeinMarkers();
	RefreshAllChunks();
	UpdateVeinMarkers();
	DeactivateAllFx();
}

FString AMTAAsteroid::SerializeTerrain() const
{
	const std::string Data = TerrainCore.Serialize();
	return FString(UTF8_TO_TCHAR(Data.c_str()));
}

FVector AMTAAsteroid::CoreToWorld(const Vec3& CoreMeters) const
{
	return GetActorLocation() + FVector(CoreMeters.X, CoreMeters.Y, CoreMeters.Z) * 100.0;
}

FVector AMTAAsteroid::CoreDirToWorld(const Vec3& Dir) const
{
	return FVector(Dir.X, Dir.Y, Dir.Z);
}

FVector AMTAAsteroid::GetAirlockWorld(int32 Index) const
{
	const double O = PlatformAirlockOffset;
	Vec3 Core(0.0, 0.0, PlatformDeckTop);
	switch (Index & 3)
	{
	case 0: Core = Vec3(O, 0.0, PlatformDeckTop); break;
	case 1: Core = Vec3(-O, 0.0, PlatformDeckTop); break;
	case 2: Core = Vec3(0.0, O, PlatformDeckTop); break;
	default: Core = Vec3(0.0, -O, PlatformDeckTop); break;
	}
	return CoreToWorld(Core);
}

FDigResult AMTAAsteroid::DigAt(const Vec3& Point, double RadiusM, double DepthM)
{
	const FDigResult Result = TerrainCore.Dig(Point, RadiusM, DepthM);
	if (Result.ChangedVertices > 0 || Result.bDug)
	{
		std::array<uint8_t, TerrainMaxChunks> Flags;
		TerrainCore.MarkAffectedChunks(Point, RadiusM, Flags);
		for (int32 Chunk = 0; Chunk < TerrainMaxChunks; ++Chunk)
		{
			if (!Flags[Chunk])
			{
				continue;
			}
			const int32 Face = Chunk / (TerrainChunks * TerrainChunks);
			const int32 Rem = Chunk % (TerrainChunks * TerrainChunks);
			const int32 Cy = Rem / TerrainChunks;
			const int32 Cx = Rem % TerrainChunks;
			RefreshChunk(Face, Cx, Cy, false);
		}
		UpdateVeinMarkers();
	}
	return Result;
}

void AMTAAsteroid::SpawnFlash(const FVector& WorldPos, float RadiusMeters, const FLinearColor& Color)
{
	if (Flashes.Num() != MaxFlashes || FlashMeshes.Num() != MaxFlashes)
	{
		return;
	}
	const int32 Slot = NextFlash++ % MaxFlashes;
	FFlashState& S = Flashes[Slot];
	S.bActive = true;
	S.Time = 0.f;
	S.Duration = 0.28f;
	const float VisualRadius = FMath::Max(0.35f, RadiusMeters * 0.5f);
	S.BaseScale = FVector(2.0f * VisualRadius);
	if (FlashMats[Slot])
	{
		FlashMats[Slot]->SetVectorParameterValue(TEXT("Color"), Color * 1.8f);
	}
	if (FlashMeshes[Slot])
	{
		FlashMeshes[Slot]->SetRelativeLocation(WorldPos - GetActorLocation());
		FlashMeshes[Slot]->SetRelativeScale3D(S.BaseScale * 0.2f);
		FlashMeshes[Slot]->SetVisibility(true);
	}
}

void AMTAAsteroid::FireTracer(const FVector& WorldStart, const FVector& WorldEnd, const FLinearColor& Color, float RadiusMeters, bool bBeam, float Duration)
{
	if (Tracers.Num() != MaxTracers || TracerMeshes.Num() != MaxTracers)
	{
		return;
	}
	const int32 Slot = NextTracer++ % MaxTracers;
	FTracerState& S = Tracers[Slot];
	S.bActive = true;
	S.bBeam = bBeam;
	S.bFlashSpawned = false;
	S.Time = 0.f;
	S.Duration = FMath::Max(0.05f, Duration);
	S.StartLocal = WorldStart - GetActorLocation();
	S.EndLocal = WorldEnd - GetActorLocation();
	const FVector Delta = S.EndLocal - S.StartLocal;
	const float Dist = FMath::Max(1.f, float(Delta.Size()));
	S.Dir = Delta / Dist;
	S.FlashRadius = RadiusMeters;
	S.Color = Color;
	if (bBeam)
	{
		S.LengthCm = Dist;
		S.ThickCm = FMath::Clamp(RadiusMeters * 16.f, 5.f, 24.f);
	}
	else
	{
		S.LengthCm = FMath::Clamp(Dist * 0.08f, 24.f, 180.f);
		S.ThickCm = FMath::Clamp(RadiusMeters * 22.f, 6.f, 34.f);
	}
	if (TracerMats[Slot])
	{
		TracerMats[Slot]->SetVectorParameterValue(TEXT("Color"), Color * 2.4f);
	}
	if (TracerMeshes[Slot])
	{
		TracerMeshes[Slot]->SetRelativeLocationAndRotation(S.StartLocal, FRotationMatrix::MakeFromX(S.Dir).Rotator());
		TracerMeshes[Slot]->SetRelativeScale3D(FVector(S.LengthCm / 100.f, S.ThickCm / 100.f, S.ThickCm / 100.f));
		TracerMeshes[Slot]->SetVisibility(true);
	}
}

void AMTAAsteroid::TickVisuals(float DeltaSeconds)
{
	VisualTime += DeltaSeconds;
	if (PlatformGlowMat)
	{
		const float Pulse = 0.7f + 0.3f * FMath::Sin(VisualTime * 3.1f);
		PlatformGlowMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.2f, 0.75f, 0.95f) * Pulse);
	}
	if (PlatformLight)
	{
		PlatformLight->SetIntensity(3500.f + 600.f * FMath::Sin(VisualTime * 2.2f));
	}

	for (int32 I = 0; I < Flashes.Num(); ++I)
	{
		FFlashState& S = Flashes[I];
		if (!S.bActive || !FlashMeshes.IsValidIndex(I) || !FlashMeshes[I])
		{
			continue;
		}
		S.Time += DeltaSeconds;
		const float A = S.Time / FMath::Max(0.02f, S.Duration);
		if (A >= 1.f)
		{
			S.bActive = false;
			FlashMeshes[I]->SetVisibility(false);
			continue;
		}
		float F;
		if (A < 0.25f)
		{
			F = FMath::Lerp(0.15f, 1.f, A / 0.25f);
		}
		else
		{
			F = 1.f - (A - 0.25f) / 0.75f;
		}
		FlashMeshes[I]->SetRelativeScale3D(S.BaseScale * FMath::Max(0.05f, F));
	}

	for (int32 I = 0; I < Tracers.Num(); ++I)
	{
		FTracerState& S = Tracers[I];
		if (!S.bActive || !TracerMeshes.IsValidIndex(I) || !TracerMeshes[I])
		{
			continue;
		}
		S.Time += DeltaSeconds;
		const float A = FMath::Clamp(S.Time / FMath::Max(0.02f, S.Duration), 0.f, 1.f);
		const FVector Full = S.EndLocal - S.StartLocal;
		const float FullLen = FMath::Max(1.f, float(Full.Size()));
		FVector Pos = S.StartLocal;
		float Len = S.LengthCm;
		float ThickScale = 1.f;
		if (S.bBeam)
		{
			Pos = S.StartLocal + S.Dir * (FullLen * 0.5f);
			Len = FullLen * FMath::Min(1.f, A * 3.5f);
			ThickScale = 1.f - 0.55f * A;
		}
		else
		{
			Len = S.LengthCm;
			const float TravelLen = FMath::Max(1.f, FullLen - Len);
			Pos = S.StartLocal + S.Dir * (Len * 0.5f + TravelLen * A);
		}
		TracerMeshes[I]->SetRelativeLocationAndRotation(Pos, FRotationMatrix::MakeFromX(S.Dir).Rotator());
		TracerMeshes[I]->SetRelativeScale3D(FVector(Len / 100.f, S.ThickCm * ThickScale / 100.f, S.ThickCm * ThickScale / 100.f));
		if (A >= 1.f)
		{
			if (!S.bFlashSpawned)
			{
				S.bFlashSpawned = true;
				SpawnFlash(GetActorLocation() + S.EndLocal, S.FlashRadius, S.Color);
			}
			S.bActive = false;
			TracerMeshes[I]->SetVisibility(false);
		}
	}
}
