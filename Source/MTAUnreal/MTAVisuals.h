// Small helpers that build the whole world from engine basic shapes and
// dynamic material instances. No imported assets are required.
#pragma once

#include "CoreMinimal.h"

class AActor;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class USceneComponent;

namespace MTAVisuals
{
	UStaticMesh* Cube();
	UStaticMesh* Sphere();
	UStaticMesh* Cylinder();
	UStaticMesh* Cone();
	UStaticMesh* Plane();
	UMaterialInterface* BaseMaterial();

	// sRGB hex (0xRRGGBB) to a linear colour.
	FLinearColor Hex(uint32 RGB, float Alpha = 1.f);

	UMaterialInstanceDynamic* MakeMaterial(UObject* Outer, const FLinearColor& Color, float Roughness = 0.82f);

	UStaticMeshComponent* AddShape(AActor* Owner, USceneComponent* Parent, UStaticMesh* Mesh, const FVector& Loc,
		const FRotator& Rot, const FVector& Scale, UMaterialInterface* Mat, bool bCastShadow = true);

	UTextRenderComponent* AddText(AActor* Owner, USceneComponent* Parent, const FString& Text, const FVector& Loc,
		const FRotator& Rot, float WorldSize, const FColor& Color);
}
