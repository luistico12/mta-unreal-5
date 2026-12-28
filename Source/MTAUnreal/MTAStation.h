// Space station NA-1: procedural hull, orbiting around the asteroid, 27 gun
// mounts (9 families x 3) that appear with the bought levels, and the trade
// rocket that launches towards Earth.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MTAData.h"
#include "MTAStation.generated.h"

class UStaticMeshComponent;
class USceneComponent;

UCLASS()
class AMTAStation : public AActor
{
	GENERATED_BODY()

public:
	AMTAStation();

	void InitializeStation();
	void UpdateOrbit(float TimeSeconds, float DeltaSeconds);
	void SetGunLevels(const mta::FLevelStats& Stats);
	FVector GetMuzzleWorld(int32 GunIndex, int32 Mount) const;
	FVector GetStationWorld() const { return GetActorLocation(); }
	void LaunchTradeRocket();
	void ResetOrbit();

private:
	UStaticMeshComponent* AddPart(UStaticMesh* Mesh, const FVector& Loc, const FRotator& Rot, const FVector& Scale,
		uint32 HexColor, float Roughness = 0.7f, bool bCastShadow = true);
	void BuildHull();
	void BuildGuns();
	void BuildRocket();

	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> GunMountMeshes;

	UPROPERTY()
	TObjectPtr<USceneComponent> RocketRoot;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> RocketParts;

	TArray<FVector> GunHardpoints;

	FVector CenterWorld = FVector(0.f, 0.f, -5800.f);
	FVector AxisU = FVector(1.f, 0.f, 0.f);
	FVector AxisV = FVector(0.f, 0.342f, 0.9397f);
	float OrbitRadiusCm = 8800.f;
	float OrbitClock = 0.f;
	bool bOrbitInitialized = false;

	bool bRocketActive = false;
	float RocketTime = 0.f;
	FVector RocketStartWorld = FVector::ZeroVector;
	FVector RocketDir = FVector::ForwardVector;

	bool bBuilt = false;
};
