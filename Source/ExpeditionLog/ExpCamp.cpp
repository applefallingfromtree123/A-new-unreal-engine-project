#include "ExpCamp.h"

#include "Components/PointLightComponent.h"
#include "ExpGameMode.h"
#include "ExpShapes.h"

using namespace ExpShapes;

AExpCamp::AExpCamp()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.05f;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	RootComponent = Root;
}

void AExpCamp::Init(const FExpCampDef& InDef)
{
	Def = InDef;
	BuildVisual();
}

void AExpCamp::BeginPlay()
{
	Super::BeginPlay();
	if (AExpGameMode* GM = AExpGameMode::Get(this))
	{
		GM->RegisterCamp(this);
	}
}

void AExpCamp::EndPlay(const EEndPlayReason::Type Reason)
{
	if (AExpGameMode* GM = AExpGameMode::Get(this))
	{
		GM->UnregisterCamp(this);
	}
	Super::EndPlay(Reason);
}

FVector AExpCamp::GetRestLocation() const
{
	return GetActorLocation() + GetActorRotation().RotateVector(FVector(0.f, Def.bMain ? -700.f : -380.f, 0.f));
}

void AExpCamp::BuildTent(const FVector& Location, float Yaw, const FLinearColor& Color)
{
	USceneComponent* Tent = AddPivot(this, Root, Location, FRotator(0.f, Yaw, 0.f));
	// A tent is a 4 sided pyramid: a rotated cube squashed into a prism.
	AddPart(this, Tent, EShape::Cube, Color, FVector(0, 0, 70), FVector(2.4f, 1.3f, 1.3f), FRotator(0, 0, 45), true);
	AddPart(this, Tent, EShape::Cube, Color * 0.4f, FVector(121, 0, 50), FVector(0.02f, 0.6f, 0.9f));
	AddPart(this, Tent, EShape::Cylinder, FLinearColor(0.3f, 0.2f, 0.1f), FVector(125, 0, 80), FVector(0.05f, 0.05f, 1.6f));
}

void AExpCamp::BuildVisual()
{
	const FLinearColor Canvas(0.55f, 0.45f, 0.28f);
	const FLinearColor Wood(0.3f, 0.2f, 0.11f);
	const FLinearColor Metal(0.35f, 0.37f, 0.4f);
	const FLinearColor Flag(0.85f, 0.2f, 0.1f);

	// Campfire
	for (int32 i = 0; i < 8; ++i)
	{
		const float A = FMath::DegreesToRadians(i * 45.f);
		AddPart(this, Root, EShape::Sphere, FLinearColor(0.3f, 0.3f, 0.3f), FVector(FMath::Cos(A) * 70.f, FMath::Sin(A) * 70.f, 8.f), FVector(0.3f, 0.3f, 0.2f));
	}
	AddPart(this, Root, EShape::Cylinder, Wood, FVector(0, 0, 18), FVector(0.12f, 0.12f, 0.9f), FRotator(70, 0, 0));
	AddPart(this, Root, EShape::Cylinder, Wood, FVector(0, 0, 18), FVector(0.12f, 0.12f, 0.9f), FRotator(70, 90, 0));
	AddPart(this, Root, EShape::Cone, FLinearColor(1.f, 0.5f, 0.05f), FVector(0, 0, 40), FVector(0.4f, 0.4f, 0.6f));
	AddPart(this, Root, EShape::Cone, FLinearColor(1.f, 0.85f, 0.2f), FVector(0, 0, 35), FVector(0.22f, 0.22f, 0.4f));
	FireLight = AddLight(this, Root, FVector(0, 0, 90), FLinearColor(1.f, 0.55f, 0.2f), 2500.f, 2500.f, true);

	// Seats and crates
	AddPart(this, Root, EShape::Cylinder, Wood, FVector(180, 0, 22), FVector(0.4f, 1.6f, 0.4f), FRotator(0, 0, 90), true);
	AddPart(this, Root, EShape::Cube, Wood, FVector(-160, 160, 40), FVector(0.8f, 0.8f, 0.8f), FRotator(0, 20, 0), true);
	AddPart(this, Root, EShape::Cube, Wood, FVector(-160, 160, 110), FVector(0.6f, 0.6f, 0.6f), FRotator(0, 40, 0), true);

	BuildTent(FVector(-350, -150, 0), 30.f, Canvas);
	BuildTent(FVector(250, 320, 0), -60.f, Canvas * 0.9f);

	// Flag pole with expedition flag
	AddPart(this, Root, EShape::Cylinder, Metal, FVector(350, -300, 400), FVector(0.1f, 0.1f, 8.f), FRotator::ZeroRotator, true);
	AddPart(this, Root, EShape::Cube, Flag, FVector(350, -240, 730), FVector(0.02f, 1.2f, 0.7f));

	if (Def.bMain)
	{
		// HQ: prefab buildings, radio mast with a beacon, landing pad.
		AddPart(this, Root, EShape::Cube, FLinearColor(0.75f, 0.75f, 0.72f), FVector(-900, 600, 200), FVector(8.f, 5.f, 4.f), FRotator(0, 10, 0), true);
		AddPart(this, Root, EShape::Cube, FLinearColor(0.2f, 0.35f, 0.5f), FVector(-900, 600, 420), FVector(8.4f, 5.4f, 0.4f), FRotator(0, 10, 0), true);
		AddPart(this, Root, EShape::Cube, FLinearColor(0.7f, 0.68f, 0.6f), FVector(900, 500, 160), FVector(6.f, 4.f, 3.2f), FRotator(0, -15, 0), true);
		AddPart(this, Root, EShape::Cube, FLinearColor(0.85f, 0.45f, 0.1f), FVector(900, 500, 340), FVector(6.4f, 4.4f, 0.3f), FRotator(0, -15, 0), true);
		AddPart(this, Root, EShape::Cylinder, Metal, FVector(-1300, -500, 1500), FVector(0.3f, 0.3f, 30.f), FRotator::ZeroRotator, true);
		for (int32 i = 0; i < 3; ++i)
		{
			AddPart(this, Root, EShape::Cylinder, Metal, FVector(-1300, -500, 600.f + i * 800.f), FVector(1.2f - i * 0.3f, 1.2f - i * 0.3f, 0.06f));
		}
		AddPart(this, Root, EShape::Sphere, FLinearColor(1.f, 0.1f, 0.05f), FVector(-1300, -500, 3020), FVector(0.5f));
		BeaconLight = AddLight(this, Root, FVector(-1300, -500, 3050), FLinearColor(1.f, 0.15f, 0.05f), 20000.f, 8000.f);
		AddPart(this, Root, EShape::Cylinder, FLinearColor(0.25f, 0.25f, 0.27f), FVector(0, -1200, 5), FVector(12.f, 12.f, 0.1f), FRotator::ZeroRotator, true);
		AddPart(this, Root, EShape::Cylinder, FLinearColor(0.9f, 0.85f, 0.2f), FVector(0, -1200, 12), FVector(8.f, 8.f, 0.04f));
		AddPart(this, Root, EShape::Cylinder, FLinearColor(0.25f, 0.25f, 0.27f), FVector(0, -1200, 16), FVector(6.f, 6.f, 0.04f));
		AddLight(this, Root, FVector(-900, 600, 550), FLinearColor(1.f, 0.9f, 0.75f), 3000.f, 3000.f);
		AddLight(this, Root, FVector(900, 500, 450), FLinearColor(1.f, 0.9f, 0.75f), 3000.f, 3000.f);
	}
}

void AExpCamp::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	if (FireLight)
	{
		const float Flicker = 0.8f + 0.12f * FMath::Sin(Time * 13.f) + 0.08f * FMath::Sin(Time * 29.f + 1.3f);
		FireLight->SetIntensity(2500.f * Flicker);
	}
	if (BeaconLight)
	{
		BeaconLight->SetIntensity(FMath::Frac(Time * 0.5f) < 0.5f ? 20000.f : 500.f);
	}
}
