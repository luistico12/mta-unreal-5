// Space backdrop: sun + fill lights, an instanced star field, the sun disc and
// a stylised Earth built from basic shapes that slowly approaches during the
// first asteroid (day 1 .. impact day).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MTASpaceBackdrop.generated.h"

class UDirectionalLightComponent;
class UInstancedStaticMeshComponent;
class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class AMTASpaceBackdrop : public AActor
{
	GENERATED_BODY()

public:
	AMTASpaceBackdrop();

	void InitializeBackdrop();
	void UpdateEarth(float DeltaSeconds, int32 Day, bool bImpactEarth, int32 DeadlineDays);

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> SunLight;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> FillLight;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> StarField;

	UPROPERTY()
	TObjectPtr<USceneComponent> EarthRoot;

	bool bBuilt = false;
	float EarthY = 58000.f;
};
