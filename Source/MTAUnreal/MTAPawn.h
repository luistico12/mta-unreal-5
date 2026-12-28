// First-person miner pawn. It owns the camera, the procedural tool view
// model, flashlight/suit lamp, mining aim ring, drill/plasma beam and impact
// glow. All movement input, mining and interaction hooks are driven from
// AMTAGameMode so pause / overlays / time flow stay in one place.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Core/MTAData.h"
#include "Core/MTATerrain.h"
#include "MTATypes.h"
#include "MTAPawn.generated.h"

class UCameraComponent;
class USpotLightComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class USceneComponent;
class AMTAGameMode;

UCLASS()
class AMTAPawn : public APawn
{
	GENERATED_BODY()

public:
	AMTAPawn();

	void InitializePawn(AMTAGameMode* InGM);
	void TickPawn(float DeltaSeconds, const FMTAPlayerInput& In, const mta::FSettings& Settings);
	void UpdateMenuCamera(float TimeSeconds);

	void SetFov(float Fov);
	void EnterMenuMode();
	void RespawnOnAsteroid(bool bFullReset);
	void EnterInterior();
	void ExitInterior();
	void ShowAsteroidView(bool bShowTool, float Fov);
	void HideGameplayVisuals(bool bHideTool);

	void SyncToolFromState();
	void ApplyFlashlight();

	float GetOxygen() const { return float(Oxygen); }
	float GetJetFuel() const { return float(JetFuel); }
	void SetOxygen(float Value) { Oxygen = FMath::Max(0.f, Value); }
	void SetJetFuel(float Value) { JetFuel = FMath::Max(0.f, Value); }

	FVector GetFeetWorld() const { return AstPos; }
	FVector GetInteriorFeetWorld() const { return InteriorPos; }
	mta::Vec3 GetCoreFeet() const;
	bool IsStandingOnDeck() const { return bStandingOnDeck; }
	bool IsJetActive() const { return bJetActive; }
	bool IsInInterior() const { return bInteriorMode; }
	bool IsMenuMode() const { return bMenuMode; }
	int32 GetActiveTool() const { return ToolIndex; }
	double GetCoolFrac() const { return CoolFrac; }
	bool IsCoolActive() const { return bCoolActive; }
	double GetHeatFrac() const { return HeatFrac; }
	bool HasAimInfo() const { return bHasAim; }
	const FString& GetAimText() const { return AimText; }

private:
	void TickAsteroid(float Dt, const FMTAPlayerInput& In, const mta::FSettings& Settings);
	void TickInterior(float Dt, const FMTAPlayerInput& In, const mta::FSettings& Settings);
	void UpdateCameraAsteroid(bool bApplyFov, float Fov, const mta::FSettings* SettingsForBob);
	void UpdateToolPose();
	void ApplyToolVisual(int32 Index);
	bool SelectToolDirect(int32 Index);
	void CycleTool(int32 Dir);
	void ResetMining();
	void UpdateAimRing(const FVector& HitWorld, const FVector& Normal, double RadiusM);
	void HideAimFx();

	AMTAGameMode* GM = nullptr;

	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY()
	TObjectPtr<USceneComponent> ToolRoot;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ToolHandle;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ToolHead;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ToolAccent;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> ToolHandleMat;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> ToolHeadMat;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> ToolAccentMat;

	UPROPERTY()
	TObjectPtr<USpotLightComponent> Flashlight;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> SuitLight;

	UPROPERTY()
	TObjectPtr<USceneComponent> RingRoot;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> RingSegments;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> RingMat;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> BeamMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BeamMat;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ImpactMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> ImpactMat;

	bool bInitialized = false;
	bool bMenuMode = true;
	bool bInteriorMode = false;

	// --- Asteroid surface state (world cm) ---
	FVector AstPos = FVector::ZeroVector;
	FVector AstVel = FVector::ZeroVector;
	FVector AstUp = FVector::UpVector;
	FVector AstFwd = FVector::ForwardVector;
	FVector AstRight = FVector::RightVector;
	double Pitch = -0.035;
	double Oxygen = 100.0;
	double JetFuel = 100.0;
	bool bOnGround = true;
	bool bStandingOnDeck = false;
	bool bJetActive = false;
	bool bSprinting = false;
	bool bFlashlightOn = false;
	double AirTime = 0.0;
	double BobPhase = 0.0;
	double BobAmp = 0.0;
	double LandDip = 0.0;
	double HitDip = 0.0;
	double Shake = 0.0;
	double ToolKick = 0.0;
	double ToolSwayX = 0.0;
	double ToolSwayY = 0.0;
	float StepDist = 0.f;

	// --- Interior state (world cm) ---
	FVector InteriorPos = FVector::ZeroVector;
	FVector InteriorVel = FVector::ZeroVector;
	float InteriorYaw = 0.f; // radians; 0 = looking along +Y
	float InteriorPitch = 0.f; // radians
	float InteriorBob = 0.f;

	// --- Mining / tool state ---
	int32 ToolIndex = 0;
	bool bSwingActive = false;
	bool bSwingHitDone = false;
	double SwingT = 0.0;
	double SwingDur = 0.5;
	double SwingHitAt = 0.5;
	double SwingRest = 0.0;
	double DigTimer = 0.0;
	double CoolMax = 1.0;
	double Hold = 0.0;
	double CargoWarnTimer = 0.0;
	double DrillLoopTimer = 0.0;
	double AimPulse = 0.0;
	double CoolFrac = 0.0;
	double HeatFrac = 0.0;
	bool bCoolActive = false;
	bool bHasAim = false;
	FString AimText;
};
