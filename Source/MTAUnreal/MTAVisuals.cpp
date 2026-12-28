#include "MTAVisuals.h"
#include "MTAUnreal.h"
#include "Math/Transform.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"

namespace MTAVisuals
{
	UStaticMesh* Cube()
	{
		return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	}

	UStaticMesh* Sphere()
	{
		return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	}

	UStaticMesh* Cylinder()
	{
		return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	}

	UStaticMesh* Cone()
	{
		return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
	}

	UStaticMesh* Plane()
	{
		return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	}

	UMaterialInterface* BaseMaterial()
	{
		return LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}

	FLinearColor Hex(uint32 RGB, float Alpha)
	{
		FLinearColor C = FLinearColor::FromSRGBColor(FColor((RGB >> 16) & 0xFF, (RGB >> 8) & 0xFF, RGB & 0xFF, 255));
		C.A = Alpha;
		return C;
	}

	UMaterialInstanceDynamic* MakeMaterial(UObject* Outer, const FLinearColor& Color, float Roughness)
	{
		UMaterialInterface* Base = BaseMaterial();
		if (!Base)
		{
			UE_LOG(LogMTA, Warning, TEXT("BasicShapeMaterial could not be loaded."));
			return nullptr;
		}
		UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, Outer);
		if (Mat)
		{
			Mat->SetVectorParameterValue(TEXT("Color"), Color);
			Mat->SetScalarParameterValue(TEXT("Roughness"), Roughness);
		}
		return Mat;
	}

	UStaticMeshComponent* AddShape(AActor* Owner, USceneComponent* Parent, UStaticMesh* Mesh, const FVector& Loc,
		const FRotator& Rot, const FVector& Scale, UMaterialInterface* Mat, bool bCastShadow)
	{
		if (!Owner)
		{
			return nullptr;
		}
		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(Owner);
		Comp->SetMobility(EComponentMobility::Movable);
		if (Parent)
		{
			Comp->SetupAttachment(Parent);
		}
		Comp->SetRelativeTransform(FTransform(Rot, Loc, Scale));
		Comp->SetStaticMesh(Mesh);
		if (Mat)
		{
			Comp->SetMaterial(0, Mat);
		}
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetGenerateOverlapEvents(false);
		Comp->SetCastShadow(bCastShadow);
		Owner->AddInstanceComponent(Comp);
		Comp->RegisterComponent();
		return Comp;
	}

	UTextRenderComponent* AddText(AActor* Owner, USceneComponent* Parent, const FString& Text, const FVector& Loc,
		const FRotator& Rot, float WorldSize, const FColor& Color)
	{
		if (!Owner)
		{
			return nullptr;
		}
		UTextRenderComponent* T = NewObject<UTextRenderComponent>(Owner);
		T->SetMobility(EComponentMobility::Movable);
		if (Parent)
		{
			T->SetupAttachment(Parent);
		}
		T->SetRelativeLocationAndRotation(Loc, Rot);
		T->SetText(FText::FromString(Text));
		T->SetTextRenderColor(Color);
		T->SetWorldSize(WorldSize);
		T->SetHorizontalAlignment(EHTA_Center);
		T->SetVerticalAlignment(EVRTA_TextCenter);
		T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		T->SetCastShadow(false);
		Owner->AddInstanceComponent(T);
		T->RegisterComponent();
		return T;
	}
}
