// Visual + simulation host for the asteroid: procedural cube-sphere terrain
// (96 chunks through UProceduralMeshComponent), ore vein markers, lander
// platform model and pooled tracer/flash effects.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MTATerrain.h"
#include "MTAAsteroid.generated.h"

class UProceduralMeshComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USceneComponent;

UCLASS()
class AMTAAsteroid : public AActor
{
	GENERATED_BODY()

public:
	AMTAAsteroid();

	void InitializeAsteroid();

	// Restores the saved terrain when bHasSaved is true and the data is valid;
	// otherwise generates the asteroid for AsteroidLevel.
	void ResetAsteroid(int32 AsteroidLevel, const FString& SavedTerrain, bool bHasSaved);
	FString SerializeTerrain() const;

	mta::FDigResult DigAt(const mta::Vec3& Point, double RadiusM, double DepthM);
	const mta::Terrain& GetTerrain() const { return TerrainCore; }
	mta::Terrain& GetTerrainMutable() { return TerrainCore; }

	// Core space is metres relative to the asteroid centre; world is Unreal cm.
	FVector CoreToWorld(const mta::Vec3& CoreMeters) const;
	FVector CoreDirToWorld(const mta::Vec3& Dir) const;
	FVector GetAirlockWorld(int32 Index) const;

	// Pooled visual effects. Tracers fly from start to end and spawn a flash on
	// arrival; beams stay connected and flash at the target as well.
	void FireTracer(const FVector& WorldStart, const FVector& WorldEnd, const FLinearColor& Color, float RadiusMeters, bool bBeam, float Duration);
	void SpawnFlash(const FVector& WorldPos, float RadiusMeters, const FLinearColor& Color);
	void TickVisuals(float DeltaSeconds);

	static constexpr int32 MaxFlashes = 14;
	static constexpr int32 MaxTracers = 18;

private:
	void RefreshChunk(int32 Face, int32 Cx, int32 Cy, bool bCreate);
	void RefreshAllChunks();
	void UpdateVeinMarkers();
	void EnsureVeinMarkers();
	void BuildPlatform();
	void BuildFxPools();
	UStaticMeshComponent* AddPart(UStaticMesh* Mesh, const FVector& Loc, const FRotator& Rot, const FVector& Scale,
		uint32 HexColor, float Roughness = 0.75f, bool bCastShadow = true);
	void DeactivateAllFx();

	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> TerrainMesh;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> ChunkMats;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> OreMats;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> VeinMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> FlashMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> FlashMats;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> TracerMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> TracerMats;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> PlatformGlowMat;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> PlatformLight;

	mta::Terrain TerrainCore;
	TArray<bool> ChunkCreated;
	TArray<FVector> VeinBaseScale;

	struct FFlashState
	{
		bool bActive = false;
		float Time = 0.f;
		float Duration = 0.28f;
		FVector BaseScale = FVector(1.f);
	};

	struct FTracerState
	{
		bool bActive = false;
		bool bBeam = false;
		bool bFlashSpawned = false;
		float Time = 0.f;
		float Duration = 0.2f;
		FVector StartLocal = FVector::ZeroVector;
		FVector EndLocal = FVector::ZeroVector;
		FVector Dir = FVector::ForwardVector;
		float LengthCm = 10.f;
		float ThickCm = 6.f;
		float FlashRadius = 0.6f;
		FLinearColor Color = FLinearColor::White;
	};

	TArray<FFlashState> Flashes;
	TArray<FTracerState> Tracers;
	int32 NextFlash = 0;
	int32 NextTracer = 0;
	float VisualTime = 0.f;
	bool bBuilt = false;
};
