#include "MTAStationInterior.h"
#include "MTAVisuals.h"
#include "Math/RotationMatrix.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

AMTAStationInterior::AMTAStationInterior()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = SceneRoot;
}

UStaticMeshComponent* AMTAStationInterior::AddPart(UStaticMesh* Mesh, const FVector& Loc, const FRotator& Rot, const FVector& Scale,
	uint32 HexColor, float Roughness, bool bCastShadow)
{
	UMaterialInstanceDynamic* Mat = MTAVisuals::MakeMaterial(this, MTAVisuals::Hex(HexColor), Roughness);
	return MTAVisuals::AddShape(this, SceneRoot, Mesh, Loc, Rot, Scale, Mat, bCastShadow);
}

UStaticMeshComponent* AMTAStationInterior::AddPartLinear(UStaticMesh* Mesh, USceneComponent* Parent, const FVector& Loc, const FRotator& Rot,
	const FVector& Scale, const FLinearColor& Color, float Roughness, bool bCastShadow)
{
	UMaterialInstanceDynamic* Mat = MTAVisuals::MakeMaterial(this, Color, Roughness);
	return MTAVisuals::AddShape(this, Parent ? Parent : SceneRoot.Get(), Mesh, Loc, Rot, Scale, Mat, bCastShadow);
}

UPointLightComponent* AMTAStationInterior::AddLight(const FVector& Loc, float Intensity, float Radius, uint32 ColorHex, bool bCastShadow)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(SceneRoot);
	Light->SetRelativeLocation(Loc);
	Light->SetIntensity(Intensity);
	Light->SetAttenuationRadius(Radius);
	Light->SetLightColor(MTAVisuals::Hex(ColorHex));
	Light->SetCastShadows(bCastShadow);
	AddInstanceComponent(Light);
	Light->RegisterComponent();
	return Light;
}

UStaticMeshComponent* AMTAStationInterior::MakeHoloPart(UStaticMesh* Mesh, const FVector& Loc, const FRotator& Rot, const FVector& Scale,
	uint32 HexColor)
{
	return AddPartLinear(Mesh, HoloRoot, Loc, Rot, Scale, MTAVisuals::Hex(HexColor, 1.f), 0.4f, false);
}

UStaticMeshComponent* AMTAStationInterior::MakeVistaPart(UStaticMesh* Mesh, const FVector& Loc, const FRotator& Rot, const FVector& Scale,
	uint32 HexColor)
{
	return AddPartLinear(Mesh, VistaRoot, Loc, Rot, Scale, MTAVisuals::Hex(HexColor), 0.9f, false);
}

void AMTAStationInterior::RegisterSpot(EMTASpot Id, const FVector& Stand, float Radius, const FString& Prompt)
{
	FSpot S;
	S.Id = Id;
	S.StandLocal = Stand;
	S.Radius = Radius;
	S.Prompt = Prompt;
	Spots.Add(S);
}

void AMTAStationInterior::InitializeInterior()
{
	if (bBuilt)
	{
		return;
	}
	bBuilt = true;

	RegisterSpot(EMTASpot::LanderExit, FVector(0.f, -480.f, 0.f), 160.f, TEXT("E - Lander besteigen: zurueck zum Asteroiden"));
	RegisterSpot(EMTASpot::Trade, FVector(-880.f, 300.f, 0.f), 150.f, TEXT("E - Handelsterminal oeffnen"));
	RegisterSpot(EMTASpot::Warehouse, FVector(-880.f, -280.f, 0.f), 150.f, TEXT("E - Lagerterminal oeffnen"));
	RegisterSpot(EMTASpot::Workshop, FVector(880.f, -280.f, 0.f), 150.f, TEXT("E - Werkstatt oeffnen"));
	RegisterSpot(EMTASpot::Suit, FVector(880.f, 300.f, 0.f), 150.f, TEXT("E - Anzug-Terminal oeffnen"));
	RegisterSpot(EMTASpot::Shipyard, FVector(-430.f, 230.f, 0.f), 150.f, TEXT("E - Holo-Tisch: Schiffsbau oeffnen"));
	RegisterSpot(EMTASpot::Bed, FVector(-855.f, 520.f, 0.f), 150.f, TEXT("E - Schlafkabine: bis zum naechsten Tag ausruhen"));

	BuildShell();
	BuildVista();
	BuildBaysAndFurniture();
	BuildTerminals();
	BuildBedCabin();
	BuildHoloTable();
	BuildLights();
	UpdateBoard(TEXT("TAG 1 - WILLKOMMEN AN BORD DER RAUMSTATION NA-1"));
}

void AMTAStationInterior::BuildShell()
{
	UStaticMesh* CubeMesh = MTAVisuals::Cube();
	const uint32 Wall = 0xd6d0c3, WallCool = 0x8fa3b5, Floor = 0x1d2b39, Ceiling = 0xd9dde1;
	const uint32 Dark = 0x2b3541, Orange = 0xf08a3c, Rug = 0x26475b, RugLight = 0x3b6076;

	BoardText = MTAVisuals::AddText(this, SceneRoot, FString(TEXT("TAG 1 - WILLKOMMEN AN BORD DER RAUMSTATION NA-1")),
		FVector(0.f, 794.f, 363.f), FRotator(0.f, -90.f, 0.f), 16.f, FColor(150, 220, 250));

	// Floor (top at z = 0) and ceiling.
	AddPart(CubeMesh, FVector(0, 0, -8), FRotator::ZeroRotator, FVector(26.f, 16.6f, 0.16f), Floor, 0.55f);
	AddPart(CubeMesh, FVector(0, 0, 398), FRotator::ZeroRotator, FVector(26.f, 16.6f, 0.16f), Ceiling, 0.8f);

	// Side walls, back wall.
	AddPart(CubeMesh, FVector(-1210, 0, 200), FRotator::ZeroRotator, FVector(0.2f, 16.6f, 4.0f), Wall, 0.85f);
	AddPart(CubeMesh, FVector(1210, 0, 200), FRotator::ZeroRotator, FVector(0.2f, 16.6f, 4.0f), Wall, 0.85f);
	AddPart(CubeMesh, FVector(0, -820, 200), FRotator::ZeroRotator, FVector(26.f, 0.2f, 4.0f), Wall, 0.85f);

	// Window wall (y = +810): opening X [-600, 600], Z [90, 330].
	AddPart(CubeMesh, FVector(0, 810, 45), FRotator::ZeroRotator, FVector(26.f, 0.2f, 0.9f), Wall, 0.85f);
	AddPart(CubeMesh, FVector(0, 810, 365), FRotator::ZeroRotator, FVector(26.f, 0.2f, 0.7f), Wall, 0.85f);
	AddPart(CubeMesh, FVector(-950, 810, 210), FRotator::ZeroRotator, FVector(7.f, 0.2f, 2.4f), Wall, 0.85f);
	AddPart(CubeMesh, FVector(950, 810, 210), FRotator::ZeroRotator, FVector(7.f, 0.2f, 2.4f), Wall, 0.85f);
	AddPart(CubeMesh, FVector(0, 810, 88), FRotator::ZeroRotator, FVector(12.2f, 0.3f, 0.08f), Dark, 0.6f);
	AddPart(CubeMesh, FVector(0, 810, 332), FRotator::ZeroRotator, FVector(12.2f, 0.3f, 0.08f), Dark, 0.6f);
	for (int32 I = 0; I < 4; ++I)
	{
		const float X = -360.f + float(I) * 240.f;
		AddPart(CubeMesh, FVector(X, 812, 210), FRotator::ZeroRotator, FVector(0.18f, 0.26f, 2.4f), WallCool, 0.6f);
	}

	// Baseboards and orange accent bands.
	AddPart(CubeMesh, FVector(-1195, 0, 9), FRotator::ZeroRotator, FVector(0.08f, 16.2f, 0.18f), Dark, 0.6f);
	AddPart(CubeMesh, FVector(1195, 0, 9), FRotator::ZeroRotator, FVector(0.08f, 16.2f, 0.18f), Dark, 0.6f);
	AddPart(CubeMesh, FVector(0, -806, 9), FRotator::ZeroRotator, FVector(23.8f, 0.08f, 0.18f), Dark, 0.6f);
	AddPart(CubeMesh, FVector(-1197, 0, 310), FRotator::ZeroRotator, FVector(0.06f, 15.9f, 0.16f), Orange, 0.6f);
	AddPart(CubeMesh, FVector(1197, 0, 310), FRotator::ZeroRotator, FVector(0.06f, 15.9f, 0.16f), Orange, 0.6f);
	AddPart(CubeMesh, FVector(0, -807, 310), FRotator::ZeroRotator, FVector(23.6f, 0.06f, 0.16f), Orange, 0.6f);

	// Centre aisle rug and seating rug.
	AddPart(CubeMesh, FVector(60, -40, 1.5f), FRotator::ZeroRotator, FVector(9.0f, 3.0f, 0.05f), Rug, 0.9f, false);
	AddPart(CubeMesh, FVector(60, 110, 1.6f), FRotator::ZeroRotator, FVector(8.0f, 0.12f, 0.06f), Orange, 0.8f, false);
	AddPart(CubeMesh, FVector(60, -190, 1.6f), FRotator::ZeroRotator, FVector(8.0f, 0.12f, 0.06f), Orange, 0.8f, false);
	AddPart(CubeMesh, FVector(690, 560, 1.5f), FRotator::ZeroRotator, FVector(6.2f, 4.6f, 0.05f), RugLight, 0.9f, false);

	// Ceiling light strips (bright basic material, no real light source).
	for (int32 IX = -1; IX <= 1; ++IX)
	{
		for (int32 IY = -1; IY <= 1; IY += 2)
		{
			AddPartLinear(CubeMesh, SceneRoot, FVector(float(IX) * 650.f, float(IY) * 300.f, 387.f), FRotator::ZeroRotator,
				FVector(2.4f, 1.3f, 0.05f), FLinearColor(3.2f, 2.9f, 2.4f), 0.5f, false);
		}
	}
}

void AMTAStationInterior::BuildVista()
{
	VistaRoot = NewObject<USceneComponent>(this, TEXT("VistaRoot"));
	VistaRoot->SetMobility(EComponentMobility::Movable);
	VistaRoot->SetupAttachment(SceneRoot);
	AddInstanceComponent(VistaRoot);
	VistaRoot->RegisterComponent();
	VistaRoot->SetRelativeLocation(FVector(0.f, 9400.f, -4500.f));
	VistaRoot->SetRelativeRotation(FRotator(20.f, 0.f, 0.f));

	UStaticMesh* SphereMesh = MTAVisuals::Sphere();
	UStaticMesh* ConeMesh = MTAVisuals::Cone();
	VistaParts.Reset();
	VistaParts.Add(MakeVistaPart(SphereMesh, FVector::ZeroVector, FRotator::ZeroRotator, FVector(56.f), 0x6f6a62));

	struct FOreSpeck { float X; float Y; float Z; float Size; bool bCone; uint32 Color; };
	const FOreSpeck Specks[] = {
		{ 0.25f, 0.55f, 0.78f, 5.2f, false, 0xffc24a },
		{ -0.38f, 0.35f, 0.86f, 4.4f, true, 0x8fe3ff },
		{ 0.52f, -0.30f, 0.80f, 4.2f, false, 0xd08a4a },
		{ -0.25f, -0.55f, 0.80f, 4.6f, true, 0x54e09a },
		{ 0.05f, 0.14f, 0.99f, 4.8f, false, 0xc792ff },
		{ 0.40f, 0.62f, 0.67f, 3.8f, true, 0x7fd8ff }
	};
	for (const FOreSpeck& S : Specks)
	{
		const FVector Dir = FVector(S.X, S.Y, S.Z).GetSafeNormal();
		const FVector Pos = Dir * 2790.f;
		const FRotator Rot = FRotationMatrix::MakeFromZ(Dir).Rotator();
		VistaParts.Add(MakeVistaPart(S.bCone ? ConeMesh : SphereMesh, Pos, Rot,
			S.bCone ? FVector(S.Size, S.Size, S.Size * 2.0f) : FVector(S.Size), S.Color));
	}
}

void AMTAStationInterior::BuildBaysAndFurniture()
{
	UStaticMesh* CubeMesh = MTAVisuals::Cube();
	UStaticMesh* CylMesh = MTAVisuals::Cylinder();
	UStaticMesh* ConeMesh = MTAVisuals::Cone();

	const uint32 Steel = 0x39424e, Dark = 0x252d37, Hull = 0xd9d3c6, Orange = 0xf08a3c, Glass = 0x5cc9ea;
	const uint32 Sofa = 0x2c6878, SofaBack = 0x357a8b, Cushion = 0xe7dfd0, Wood = 0x7a5a3e;

	// ------------------------------------------------------------ Lander bay
	AddPart(CubeMesh, FVector(0, -670, 6), FRotator::ZeroRotator, FVector(5.8f, 3.6f, 0.12f), Dark, 0.7f);
	AddPart(CubeMesh, FVector(0, -862, 8), FRotator::ZeroRotator, FVector(5.2f, 0.12f, 0.1f), Orange, 0.6f, false);
	AddPart(CubeMesh, FVector(-282, -670, 8), FRotator::ZeroRotator, FVector(0.12f, 3.5f, 0.1f), Orange, 0.6f, false);
	AddPart(CubeMesh, FVector(282, -670, 8), FRotator::ZeroRotator, FVector(0.12f, 3.5f, 0.1f), Orange, 0.6f, false);
	AddPart(CylMesh, FVector(0, -700, 136), FRotator::ZeroRotator, FVector(2.0f, 2.0f, 2.2f), Hull, 0.45f);
	AddPart(CylMesh, FVector(0, -700, 112), FRotator::ZeroRotator, FVector(2.06f, 2.06f, 0.24f), Orange, 0.5f);
	AddPart(ConeMesh, FVector(0, -700, 338), FRotator::ZeroRotator, FVector(1.65f, 1.65f, 1.0f), Hull, 0.45f);
	AddPart(CubeMesh, FVector(0, -590, 196), FRotator::ZeroRotator, FVector(1.05f, 0.12f, 0.5f), Glass, 0.25f);
	AddPart(CubeMesh, FVector(0, -770, 132), FRotator::ZeroRotator, FVector(1.1f, 0.1f, 1.5f), Dark, 0.6f);
	for (int32 SX = -1; SX <= 1; SX += 2)
	{
		for (int32 SY = -1; SY <= 1; SY += 2)
		{
			AddPart(CylMesh, FVector(float(SX) * 135.f, -700.f + float(SY) * 135.f, 24.f), FRotator(float(SX) * 10.f, 0.f, float(SY) * -10.f),
				FVector(0.15f, 0.15f, 1.4f), Steel, 0.7f);
		}
	}
	// Glowing landing strips around the pad.
	AddPartLinear(CubeMesh, SceneRoot, FVector(-250.f, -520.f, 13.f), FRotator::ZeroRotator, FVector(0.16f, 0.9f, 0.05f), FLinearColor(0.3f, 0.95f, 1.4f), 0.4f, false);
	AddPartLinear(CubeMesh, SceneRoot, FVector(250.f, -520.f, 13.f), FRotator::ZeroRotator, FVector(0.16f, 0.9f, 0.05f), FLinearColor(0.3f, 0.95f, 1.4f), 0.4f, false);

	// --------------------------------------------------------- Seating corner
	AddPart(CubeMesh, FVector(690, 648, 30), FRotator::ZeroRotator, FVector(4.4f, 1.3f, 0.45f), Sofa, 0.85f);
	AddPart(CubeMesh, FVector(690, 706, 92), FRotator::ZeroRotator, FVector(4.4f, 0.3f, 1.05f), SofaBack, 0.85f);
	AddPart(CubeMesh, FVector(690, 648, 68), FRotator::ZeroRotator, FVector(1.3f, 1.0f, 0.16f), Cushion, 0.9f);
	AddPart(CubeMesh, FVector(498, 648, 70), FRotator::ZeroRotator, FVector(0.3f, 1.3f, 0.8f), SofaBack, 0.85f);
	AddPart(CubeMesh, FVector(882, 648, 70), FRotator::ZeroRotator, FVector(0.3f, 1.3f, 0.8f), SofaBack, 0.85f);
	AddPart(CubeMesh, FVector(920, 648, 62), FRotator::ZeroRotator, FVector(0.55f, 1.2f, 0.5f), Orange, 0.85f);

	// Coffee table.
	AddPart(CubeMesh, FVector(640, 440, 58), FRotator::ZeroRotator, FVector(2.6f, 1.3f, 0.1f), Steel, 0.55f);
	AddPart(CubeMesh, FVector(640, 440, 28), FRotator::ZeroRotator, FVector(2.2f, 1.0f, 0.5f), Dark, 0.7f);
	AddPart(CylMesh, FVector(585, 420, 68), FRotator::ZeroRotator, FVector(0.16f, 0.16f, 0.2f), Orange, 0.5f, false);
	AddPart(CylMesh, FVector(660, 470, 68), FRotator::ZeroRotator, FVector(0.16f, 0.16f, 0.2f), Glass, 0.5f, false);
	AddPart(CubeMesh, FVector(720, 445, 64), FRotator::ZeroRotator, FVector(0.55f, 0.7f, 0.05f), Cushion, 0.7f, false);

	// Plant in the corner next to the window.
	AddPart(CylMesh, FVector(1060, 650, 38), FRotator::ZeroRotator, FVector(0.85f, 0.85f, 0.75f), Wood, 0.8f);
	AddPart(ConeMesh, FVector(1060, 650, 150), FRotator::ZeroRotator, FVector(1.7f, 1.7f, 2.2f), 0x3f8f52, 0.85f);
	AddPart(ConeMesh, FVector(1060, 700, 230), FRotator(12.f, 0.f, 14.f), FVector(1.1f, 1.1f, 1.8f), 0x357a45, 0.85f);

	// Supply crates near the lander bay.
	AddPart(CubeMesh, FVector(380, -600, 45), FRotator(0.f, 12.f, 0.f), FVector(1.4f, 1.4f, 0.9f), Wood, 0.8f);
	AddPart(CubeMesh, FVector(380, -600, 95), FRotator(0.f, 12.f, 0.f), FVector(1.45f, 1.45f, 0.1f), Orange, 0.7f);
	AddPart(CubeMesh, FVector(500, -680, 35), FRotator(0.f, -8.f, 0.f), FVector(1.1f, 1.1f, 0.7f), Steel, 0.7f);
	AddPart(CubeMesh, FVector(-380, -600, 45), FRotator(0.f, -10.f, 0.f), FVector(1.4f, 1.4f, 0.9f), Steel, 0.7f);
	AddPart(CubeMesh, FVector(-380, -600, 92), FRotator(0.f, -10.f, 0.f), FVector(1.2f, 1.2f, 0.06f), Glass, 0.4f, false);

	// Posters on the back wall.
	AddPart(CubeMesh, FVector(-480, -805, 255), FRotator::ZeroRotator, FVector(2.3f, 0.06f, 1.5f), 0x1d3f8a, 0.6f, false);
	AddPart(CubeMesh, FVector(-480, -800, 270), FRotator::ZeroRotator, FVector(1.2f, 0.05f, 0.4f), Orange, 0.6f, false);
	AddPart(CubeMesh, FVector(-480, -800, 235), FRotator::ZeroRotator, FVector(1.7f, 0.05f, 0.22f), 0xd9d3c6, 0.6f, false);
	AddPart(CubeMesh, FVector(430, -805, 255), FRotator::ZeroRotator, FVector(2.0f, 0.06f, 1.4f), 0x2c6878, 0.6f, false);
	AddPart(CubeMesh, FVector(430, -800, 275), FRotator::ZeroRotator, FVector(1.1f, 0.05f, 0.26f), Glass, 0.6f, false);
	AddPart(CubeMesh, FVector(430, -800, 240), FRotator::ZeroRotator, FVector(1.3f, 0.05f, 0.22f), 0xd9d3c6, 0.6f, false);
}

void AMTAStationInterior::BuildTerminal(bool bLeft, float Y, const FString& Label, uint32 Accent, float LabelSize)
{
	UStaticMesh* CubeMesh = MTAVisuals::Cube();
	const float Side = bLeft ? -1.f : 1.f;
	const float WallX = 1200.f * Side;
	const float InX = -Side; // direction into the room
	const uint32 Panel = 0x263746, Dark = 0x1d2530, Steel = 0x39424e;
	FRotator Face = bLeft ? FRotator::ZeroRotator : FRotator(0.f, 180.f, 0.f);

	// Back panel, screen bezel, bright screen.
	AddPart(CubeMesh, FVector(WallX + InX * 8.f, Y, 215.f), FRotator::ZeroRotator, FVector(0.16f, 3.2f, 2.7f), Panel, 0.7f);
	AddPart(CubeMesh, FVector(WallX + InX * 20.f, Y, 240.f), FRotator::ZeroRotator, FVector(0.12f, 2.7f, 1.55f), Dark, 0.5f);
	AddPartLinear(CubeMesh, SceneRoot, FVector(WallX + InX * 28.f, Y, 240.f), FRotator::ZeroRotator, FVector(0.06f, 2.4f, 1.25f),
		MTAVisuals::Hex(Accent) * 1.35f, 0.25f, false);
	AddPartLinear(CubeMesh, SceneRoot, FVector(WallX + InX * 33.f, Y, 240.f), FRotator::ZeroRotator, FVector(0.04f, 1.9f, 0.16f),
		FLinearColor(1.8f, 2.0f, 2.2f), 0.3f, false);
	AddPartLinear(CubeMesh, SceneRoot, FVector(WallX + InX * 33.f, Y, 205.f), FRotator::ZeroRotator, FVector(0.04f, 1.3f, 0.1f),
		FLinearColor(0.5f, 0.6f, 0.7f), 0.3f, false);

	// Counter with keyboard.
	AddPart(CubeMesh, FVector(WallX + InX * 175.f, Y, 96.f), FRotator::ZeroRotator, FVector(1.6f, 3.3f, 0.12f), Steel, 0.55f);
	AddPart(CubeMesh, FVector(WallX + InX * 185.f, Y, 48.f), FRotator::ZeroRotator, FVector(1.15f, 3.0f, 0.88f), Panel, 0.7f);
	AddPart(CubeMesh, FVector(WallX + InX * 175.f, Y, 104.f), FRotator::ZeroRotator, FVector(0.75f, 1.5f, 0.05f), Dark, 0.5f);
	AddPart(CubeMesh, FVector(WallX + InX * 185.f, Y, 62.f), FRotator::ZeroRotator, FVector(0.06f, 2.6f, 0.08f), Accent, 0.5f, false);

	// Side pillars of the booth (thin tall boxes).
	AddPart(CubeMesh, FVector(WallX + InX * 26.f, Y - 166.f, 170.f), FRotator::ZeroRotator, FVector(0.3f, 0.16f, 3.4f), Steel, 0.6f);
	AddPart(CubeMesh, FVector(WallX + InX * 26.f, Y + 166.f, 170.f), FRotator::ZeroRotator, FVector(0.3f, 0.16f, 3.4f), Steel, 0.6f);

	// Label above the booth, facing into the room.
	const FVector LabelLoc(WallX + InX * 55.f, Y, 372.f);
	UTextRenderComponent* LabelComp = MTAVisuals::AddText(this, SceneRoot, Label, LabelLoc, Face, LabelSize, FColor(235, 244, 252));
	if (LabelComp)
	{
		LabelComp->SetTextRenderColor(FLinearColor(0.75f, 0.93f, 1.0f).ToFColor(true));
	}
}

void AMTAStationInterior::BuildTerminals()
{
	BuildTerminal(true, 300.f, TEXT("HANDEL"), 0x2aa7c4, 27.f);
	BuildTerminal(true, -280.f, TEXT("LAGER"), 0x58c796, 27.f);
	BuildTerminal(false, -280.f, TEXT("WERKSTATT"), 0xf08a3c, 24.f);
	BuildTerminal(false, 300.f, TEXT("ANZUG"), 0xb184f2, 27.f);
}

void AMTAStationInterior::BuildBedCabin()
{
	UStaticMesh* CubeMesh = MTAVisuals::Cube();
	UStaticMesh* SphereMesh = MTAVisuals::Sphere();
	const uint32 Steel = 0x39424e, Sheet = 0xe9e4d8, Blanket = 0x2aa7c4, Wood = 0x7a5a3e;
	const uint32 Wall = 0xc9c3b6, Orange = 0xf08a3c;

	// Partition wall with a doorway gap at the south side.
	AddPart(CubeMesh, FVector(-765, 575, 150), FRotator::ZeroRotator, FVector(0.16f, 4.5f, 3.0f), Wall, 0.85f);
	AddPart(CubeMesh, FVector(-765, 356, 150), FRotator::ZeroRotator, FVector(0.28f, 0.22f, 3.0f), Steel, 0.6f);
	AddPart(CubeMesh, FVector(-765, 575, 304), FRotator::ZeroRotator, FVector(0.22f, 4.6f, 0.22f), Steel, 0.6f);
	AddPart(CubeMesh, FVector(-765, 575, 160), FRotator::ZeroRotator, FVector(0.04f, 4.3f, 0.14f), Orange, 0.6f, false);
	AddPart(CubeMesh, FVector(-990, 660, 2.f), FRotator::ZeroRotator, FVector(4.2f, 3.2f, 0.05f), 0x3b4a55, 0.9f, false);

	// Bed: frame, mattress, pillow, blanket, headboard.
	AddPart(CubeMesh, FVector(-1060, 610, 22), FRotator::ZeroRotator, FVector(1.95f, 3.15f, 0.22f), Steel, 0.7f);
	AddPart(CubeMesh, FVector(-1060, 610, 50), FRotator::ZeroRotator, FVector(1.78f, 2.95f, 0.26f), Sheet, 0.9f);
	AddPart(CubeMesh, FVector(-1060, 706, 72), FRotator::ZeroRotator, FVector(1.3f, 0.55f, 0.16f), 0xf4f1ea, 0.9f);
	AddPart(CubeMesh, FVector(-1060, 548, 68), FRotator::ZeroRotator, FVector(1.82f, 1.7f, 0.12f), Blanket, 0.85f);
	AddPart(CubeMesh, FVector(-1060, 640, 68), FRotator::ZeroRotator, FVector(1.83f, 0.16f, 0.13f), Orange, 0.85f, false);
	AddPart(CubeMesh, FVector(-1060, 784, 100), FRotator::ZeroRotator, FVector(2.0f, 0.12f, 1.35f), Steel, 0.65f);

	// Locker with orange handle.
	AddPart(CubeMesh, FVector(-845, 745, 95), FRotator::ZeroRotator, FVector(1.05f, 1.15f, 1.9f), Wood, 0.8f);
	AddPart(CubeMesh, FVector(-845, 686, 110), FRotator::ZeroRotator, FVector(0.1f, 0.06f, 0.4f), Orange, 0.5f, false);
	AddPart(CubeMesh, FVector(-845, 745, 192), FRotator::ZeroRotator, FVector(1.08f, 1.18f, 0.06f), Steel, 0.6f, false);

	// Warm reading lamp (glow ball, small shelf).
	AddPart(CubeMesh, FVector(-1000, 770, 222), FRotator::ZeroRotator, FVector(0.9f, 0.5f, 0.08f), Steel, 0.6f, false);
	AddPartLinear(SphereMesh, SceneRoot, FVector(-1000.f, 764.f, 244.f), FRotator::ZeroRotator, FVector(0.5f, 0.5f, 0.5f),
		FLinearColor(3.0f, 2.2f, 1.1f), 0.4f, false);

	// Small data pad on the shelf and a folded blanket on the foot end.
	AddPart(CubeMesh, FVector(-930, 690, 14), FRotator(0.f, 18.f, 0.f), FVector(0.9f, 0.9f, 0.2f), 0x3b4a55, 0.8f);
	BedSign = MTAVisuals::AddText(this, SceneRoot, FString(TEXT("SCHLAFKABINE")), FVector(-640.f, 560.f, 322.f), FRotator(0.f, 0.f, 0.f), 18.f, FColor(255, 190, 110));
}

void AMTAStationInterior::BuildHoloTable()
{
	UStaticMesh* CubeMesh = MTAVisuals::Cube();
	UStaticMesh* SphereMesh = MTAVisuals::Sphere();
	UStaticMesh* CylMesh = MTAVisuals::Cylinder();
	const float X = -430.f, Y = 420.f;

	AddPart(CylMesh, FVector(X, Y, 55), FRotator::ZeroRotator, FVector(1.9f, 1.9f, 1.1f), 0x252d37, 0.65f);
	AddPart(CylMesh, FVector(X, Y, 114), FRotator::ZeroRotator, FVector(3.5f, 3.5f, 0.18f), 0x1f3a55, 0.5f);
	AddPartLinear(CylMesh, SceneRoot, FVector(X, Y, 125.f), FRotator::ZeroRotator, FVector(2.9f, 2.9f, 0.05f),
		FLinearColor(0.2f, 1.1f, 1.6f), 0.3f, false);
	AddPart(CubeMesh, FVector(X, Y - 190, 92), FRotator::ZeroRotator, FVector(1.3f, 0.5f, 0.07f), 0x39424e, 0.55f);
	AddPartLinear(CubeMesh, SceneRoot, FVector(X, Y - 190.f, 97.f), FRotator::ZeroRotator, FVector(1.0f, 0.32f, 0.04f),
		FLinearColor(0.3f, 1.0f, 1.5f), 0.3f, false);

	HoloRoot = NewObject<USceneComponent>(this, TEXT("HoloRoot"));
	HoloRoot->SetMobility(EComponentMobility::Movable);
	HoloRoot->SetupAttachment(SceneRoot);
	AddInstanceComponent(HoloRoot);
	HoloRoot->RegisterComponent();
	HoloRoot->SetRelativeLocation(FVector(X, Y, 265.f));
	HoloRoot->SetRelativeRotation(FRotator(0.f, 0.f, 14.f));

	HoloParts.Reset();
	const uint32 HullCyan = 0x86e4f6, HullPale = 0xd7e9f2, HoloOrange = 0xf7a14e, HoloBlue = 0x4e8dff;
	HoloParts.Add(MakeHoloPart(SphereMesh, FVector::ZeroVector, FRotator::ZeroRotator, FVector(2.3f, 2.3f, 2.0f), HullPale));
	HoloParts.Add(MakeHoloPart(CylMesh, FVector::ZeroVector, FRotator(90.f, 0.f, 0.f), FVector(0.7f, 0.7f, 3.6f), HullCyan));
	HoloParts.Add(MakeHoloPart(CylMesh, FVector(150, 0, 0), FRotator(90.f, 0.f, 0.f), FVector(0.75f, 0.75f, 0.12f), HoloOrange));
	HoloParts.Add(MakeHoloPart(CylMesh, FVector(-150, 0, 0), FRotator(90.f, 0.f, 0.f), FVector(0.75f, 0.75f, 0.12f), HoloOrange));
	HoloParts.Add(MakeHoloPart(CubeMesh, FVector(-50, 260, 0), FRotator::ZeroRotator, FVector(1.4f, 2.3f, 0.04f), HoloBlue));
	HoloParts.Add(MakeHoloPart(CubeMesh, FVector(-50, -260, 0), FRotator::ZeroRotator, FVector(1.4f, 2.3f, 0.04f), HoloBlue));
	HoloParts.Add(MakeHoloPart(SphereMesh, FVector(-50, 190, 0), FRotator::ZeroRotator, FVector(0.7f), HullPale));
	HoloParts.Add(MakeHoloPart(SphereMesh, FVector(-50, -190, 0), FRotator::ZeroRotator, FVector(0.7f), HullPale));
	HoloParts.Add(MakeHoloPart(CylMesh, FVector(-50, 0, 0), FRotator(0.f, 0.f, 90.f), FVector(0.55f, 0.55f, 2.4f), HullCyan));
	HoloParts.Add(MakeHoloPart(SphereMesh, FVector(210, 0, 0), FRotator::ZeroRotator, FVector(0.55f), HoloOrange));
}

void AMTAStationInterior::BuildLights()
{
	const uint32 Warm = 0xfff0d8;
	for (int32 IX = -1; IX <= 1; ++IX)
	{
		for (int32 IY = -1; IY <= 1; IY += 2)
		{
			AddLight(FVector(float(IX) * 650.f, float(IY) * 300.f, 325.f), 3800.f, 1550.f, Warm, false);
		}
	}
	AddLight(FVector(-1080.f, 300.f, 250.f), 1500.f, 520.f, 0x63c8e8, false);
	AddLight(FVector(-1080.f, -280.f, 250.f), 1500.f, 520.f, 0x6fe0aa, false);
	AddLight(FVector(1080.f, -280.f, 250.f), 1500.f, 520.f, 0xffa257, false);
	AddLight(FVector(1080.f, 300.f, 250.f), 1500.f, 520.f, 0xc79cff, false);
	AddLight(FVector(-430.f, 420.f, 330.f), 1900.f, 700.f, 0x6fd8ff, false);
	AddLight(FVector(-1000.f, 730.f, 280.f), 1500.f, 480.f, 0xffcf99, false);
}

void AMTAStationInterior::UpdateBoard(const FString& Text)
{
	if (BoardText)
	{
		BoardText->SetText(FText::FromString(Text));
	}
}

void AMTAStationInterior::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	VisualTime += FMath::Clamp(DeltaSeconds, 0.f, 0.1f);
	if (HoloRoot)
	{
		HoloRoot->SetRelativeRotation(FRotator(0.f, VisualTime * 26.f, 14.f));
	}
	if (VistaRoot)
	{
		VistaRoot->SetRelativeRotation(FRotator(20.f, VisualTime * 3.2f, 0.f));
	}
}

bool AMTAStationInterior::GetNearestSpot(const FVector& PlayerFeetWorld, EMTASpot& OutSpot, FString& OutPrompt, float& OutDistance) const
{
	OutSpot = EMTASpot::None;
	OutPrompt.Reset();
	OutDistance = 1e9f;
	const FVector Local = PlayerFeetWorld - GetActorLocation();
	if (FMath::Abs(Local.Z) > 110.f)
	{
		return false;
	}
	bool bFound = false;
	for (const FSpot& S : Spots)
	{
		const float D = float(FVector2D(Local.X - S.StandLocal.X, Local.Y - S.StandLocal.Y).Size());
		if (D <= S.Radius && D < OutDistance)
		{
			bFound = true;
			OutSpot = S.Id;
			OutPrompt = S.Prompt;
			OutDistance = D;
		}
	}
	return bFound;
}

FVector AMTAStationInterior::GetSpotStandWorld(EMTASpot Spot) const
{
	for (const FSpot& S : Spots)
	{
		if (S.Id == Spot)
		{
			return GetActorLocation() + S.StandLocal;
		}
	}
	return GetActorLocation();
}

FVector AMTAStationInterior::GetSpawnWorld() const
{
	return GetActorLocation() + FVector(0.f, -400.f, 0.f);
}
