// Interior of space station NA-1: hangar room with lander bay, panorama
// window, terminals (trade, warehouse, workshop, suit), crew cabin with bed
// and the holographic shipyard table. Placed far above the asteroid so it can
// never be seen from outside.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MTATypes.h"
#include "MTAStationInterior.generated.h"

class UStaticMeshComponent;
class USceneComponent;
class UTextRenderComponent;
class UPointLightComponent;

UCLASS()
class AMTAStationInterior : public AActor
{
	GENERATED_BODY()

public:
	AMTAStationInterior();

	virtual void Tick(float DeltaSeconds) override;
	void InitializeInterior();
	void UpdateBoard(const FString& Text);

	bool GetNearestSpot(const FVector& PlayerFeetWorld, EMTASpot& OutSpot, FString& OutPrompt, float& OutDistance) const;
	FVector GetSpotStandWorld(EMTASpot Spot) const;
	FVector GetSpawnWorld() const;
	FVector GetBedWorld() const { return GetSpotStandWorld(EMTASpot::Bed); }

	static FVector RoomHalfExtents() { return FVector(1160.f, 760.f, 0.f); }

private:
	struct FSpot
	{
		EMTASpot Id = EMTASpot::None;
		FVector StandLocal = FVector::ZeroVector;
		float Radius = 150.f;
		FString Prompt;
	};

	UStaticMeshComponent* AddPart(UStaticMesh* Mesh, const FVector& Loc, const FRotator& Rot, const FVector& Scale,
		uint32 HexColor, float Roughness = 0.7f, bool bCastShadow = true);
	UStaticMeshComponent* AddPartLinear(UStaticMesh* Mesh, USceneComponent* Parent, const FVector& Loc, const FRotator& Rot,
		const FVector& Scale, const FLinearColor& Color, float Roughness = 0.5f, bool bCastShadow = false);
	UPointLightComponent* AddLight(const FVector& Loc, float Intensity, float Radius, uint32 ColorHex, bool bCastShadow = false);
	void BuildShell();
	void BuildVista();
	void BuildBaysAndFurniture();
	void BuildTerminals();
	void BuildBedCabin();
	void BuildHoloTable();
	void BuildLights();
	void RegisterSpot(EMTASpot Id, const FVector& Stand, float Radius, const FString& Prompt);
	void BuildTerminal(bool bLeft, float Y, const FString& Label, uint32 Accent, float LabelSize);
	UStaticMeshComponent* MakeHoloPart(UStaticMesh* Mesh, const FVector& Loc, const FRotator& Rot, const FVector& Scale,
		uint32 HexColor);
	UStaticMeshComponent* MakeVistaPart(UStaticMesh* Mesh, const FVector& Loc, const FRotator& Rot, const FVector& Scale,
		uint32 HexColor);

	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TObjectPtr<USceneComponent> HoloRoot;

	UPROPERTY()
	TObjectPtr<USceneComponent> VistaRoot;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> BoardText;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> BedSign;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> HoloParts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> VistaParts;

	TArray<FSpot> Spots;
	float VisualTime = 0.f;
	bool bBuilt = false;
};
