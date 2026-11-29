#include "ExpDiscoverable.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ExpGameInstance.h"
#include "ExpGameMode.h"
#include "ExpShapes.h"
#include "Kismet/GameplayStatics.h"

using namespace ExpShapes;

AExpDiscoverable::AExpDiscoverable()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.033f;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	RootComponent = Root;
}

const FExpJournalDef& AExpDiscoverable::GetDef() const
{
	const TArray<FExpJournalDef>& J = ExpData::Journal();
	return J[FMath::Clamp(EntryIndex, 0, J.Num() - 1)];
}

float AExpDiscoverable::GetScanRange() const
{
	switch (GetDef().Category)
	{
	case EExpCategory::Landmark: return 2200.f;
	case EExpCategory::Phenomenon: return 1200.f;
	case EExpCategory::Ruin: return 900.f;
	default: return 650.f;
	}
}

bool AExpDiscoverable::IsDiscovered() const
{
	const UExpGameInstance* GI = UExpGameInstance::Get(this);
	return GI && GI->IsDiscovered(GetEntryId());
}

void AExpDiscoverable::Init(int32 InEntryIndex)
{
	EntryIndex = InEntryIndex;
	SetActorRotation(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f));
	BuildVisual();
	bWasDiscovered = IsDiscovered();
	UpdateLook();
}

void AExpDiscoverable::BeginPlay()
{
	Super::BeginPlay();
	if (AExpGameMode* GM = AExpGameMode::Get(this))
	{
		GM->RegisterDiscoverable(this);
	}
}

void AExpDiscoverable::EndPlay(const EEndPlayReason::Type Reason)
{
	if (AExpGameMode* GM = AExpGameMode::Get(this))
	{
		GM->UnregisterDiscoverable(this);
	}
	Super::EndPlay(Reason);
}

void AExpDiscoverable::BuildVisual()
{
	const FExpJournalDef& D = GetDef();
	const FExpRegionDef& R = ExpData::Region(D.Region);
	const FLinearColor A = R.Accent;
	const FLinearColor Stone(0.55f, 0.52f, 0.45f);
	const FLinearColor DarkStone(0.3f, 0.29f, 0.26f);

	AnimRoot = AddPivot(this, Root, FVector::ZeroVector);
	USceneComponent* V = AnimRoot;
	float LightHeight = 120.f;
	float LightRadius = 900.f;

	switch (D.Category)
	{
	case EExpCategory::Flora:
		for (int32 i = 0; i < 7; ++i)
		{
			const float Ang = i * 51.f;
			const FVector Off(FMath::Cos(FMath::DegreesToRadians(Ang)) * 45.f, FMath::Sin(FMath::DegreesToRadians(Ang)) * 45.f, 0.f);
			AddPart(this, V, EShape::Cone, R.Foliage * 1.4f, Off + FVector(0, 0, 60), FVector(0.12f, 0.12f, 1.2f), FRotator(FMath::Sin(Ang) * 15.f, 0, FMath::Cos(Ang) * 15.f));
			AddPart(this, V, EShape::Sphere, A, Off * 1.1f + FVector(0, 0, 125 + i * 4.f), FVector(0.16f));
		}
		AddPart(this, V, EShape::Sphere, A, FVector(0, 0, 150), FVector(0.28f));
		break;

	case EExpCategory::Fauna:
		// A resting creature with a nest.
		AddPart(this, V, EShape::Cylinder, R.Cliff, FVector(0, 0, 10), FVector(1.6f, 1.6f, 0.2f));
		AddPart(this, V, EShape::Sphere, R.GroundAlt * 1.2f, FVector(0, 0, 55), FVector(0.9f, 0.6f, 0.55f));
		AddPart(this, V, EShape::Sphere, R.GroundAlt * 1.2f, FVector(45, 0, 85), FVector(0.4f, 0.35f, 0.35f));
		AddPart(this, V, EShape::Sphere, A, FVector(62, 10, 92), FVector(0.07f));
		AddPart(this, V, EShape::Sphere, A, FVector(62, -10, 92), FVector(0.07f));
		AddPart(this, V, EShape::Cone, R.Cliff, FVector(-50, 0, 70), FVector(0.15f, 0.15f, 0.5f), FRotator(-100, 0, 0));
		LightHeight = 100.f;
		break;

	case EExpCategory::Mineral:
		for (int32 i = 0; i < 6; ++i)
		{
			const float Ang = i * 60.f + 15.f;
			const FVector Off(FMath::Cos(FMath::DegreesToRadians(Ang)) * 50.f, FMath::Sin(FMath::DegreesToRadians(Ang)) * 50.f, 0.f);
			AddPart(this, V, EShape::Cone, A, Off + FVector(0, 0, 70), FVector(0.3f, 0.3f, 1.4f + (i % 3) * 0.4f),
				FRotator(FMath::Sin(Ang) * 25.f, 0, FMath::Cos(Ang) * 25.f));
		}
		AddPart(this, V, EShape::Cone, A, FVector(0, 0, 110), FVector(0.45f, 0.45f, 2.2f));
		AddPart(this, V, EShape::Sphere, DarkStone, FVector(0, 0, 10), FVector(1.8f, 1.8f, 0.5f));
		break;

	case EExpCategory::Ruin:
		AddPart(this, V, EShape::Cube, DarkStone, FVector(0, 0, 15), FVector(5.f, 4.f, 0.3f), FRotator::ZeroRotator, true);
		for (int32 i = 0; i < 4; ++i)
		{
			const float X = (i < 2 ? 180.f : -180.f);
			const float Y = (i % 2 == 0 ? 140.f : -140.f);
			const float H = (i == 3) ? 1.4f : 3.6f;
			AddPart(this, V, EShape::Cylinder, Stone, FVector(X, Y, 30 + H * 50.f), FVector(0.55f, 0.55f, H), FRotator(0, 0, i == 2 ? 6.f : 0.f), true);
		}
		AddPart(this, V, EShape::Cube, Stone, FVector(180, 0, 400), FVector(0.8f, 3.6f, 0.4f), FRotator(0, 0, 2), true);
		AddPart(this, V, EShape::Cube, Stone, FVector(-60, -60, 60), FVector(1.f, 0.7f, 0.6f), FRotator(10, 30, 0), true);
		AddPart(this, V, EShape::Cube, A, FVector(0, 0, 60), FVector(0.8f, 0.8f, 0.08f));
		AddPart(this, V, EShape::Sphere, A, FVector(0, 0, 120), FVector(0.25f));
		LightHeight = 160.f;
		LightRadius = 1400.f;
		break;

	case EExpCategory::Landmark:
		AddPart(this, V, EShape::Cube, DarkStone, FVector(0, 0, 50), FVector(6.f, 6.f, 1.f), FRotator::ZeroRotator, true);
		AddPart(this, V, EShape::Cube, Stone, FVector(0, 0, 700), FVector(2.2f, 1.2f, 13.f), FRotator(0, 0, 3), true);
		AddPart(this, V, EShape::Cone, Stone, FVector(0, 0, 1420), FVector(2.2f, 2.2f, 2.f), FRotator(0, 0, 3));
		AddPart(this, V, EShape::Sphere, A, FVector(0, 0, 1600), FVector(0.8f));
		for (int32 i = 0; i < 6; ++i)
		{
			AddPart(this, V, EShape::Cube, A, FVector(112, -40.f + i * 16.f, 300.f + i * 150.f), FVector(0.05f, 0.3f, 0.6f));
		}
		LightHeight = 1600.f;
		LightRadius = 6000.f;
		break;

	case EExpCategory::Phenomenon:
	default:
		AddPart(this, V, EShape::Cylinder, DarkStone, FVector(0, 0, 10), FVector(3.f, 3.f, 0.2f));
		Marker = AddPivot(this, V, FVector(0, 0, 220));
		for (int32 i = 0; i < 5; ++i)
		{
			const float Ang = FMath::DegreesToRadians(i * 72.f);
			AddPart(this, Marker, EShape::Sphere, A, FVector(FMath::Cos(Ang) * 120.f, FMath::Sin(Ang) * 120.f, (i % 2) * 40.f), FVector(0.25f));
		}
		AddPart(this, V, EShape::Sphere, A * 0.8f, FVector(0, 0, 220), FVector(0.45f));
		LightHeight = 220.f;
		LightRadius = 1600.f;
		break;
	}

	Glow = AddLight(this, Root, FVector(0, 0, LightHeight), A, 600.f, LightRadius);
}

void AExpDiscoverable::UpdateLook()
{
	if (!Glow)
	{
		return;
	}
	if (bWasDiscovered)
	{
		Glow->SetLightColor(FLinearColor(0.6f, 1.f, 0.6f));
	}
	else
	{
		Glow->SetLightColor(ExpData::Region(GetDef().Region).Accent);
	}
}

void AExpDiscoverable::OnRecorded()
{
	bWasDiscovered = true;
	UpdateLook();
}

void AExpDiscoverable::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const float Dist = Player ? FVector::Dist(Player->GetActorLocation(), GetActorLocation()) : 1.0e7f;
	if (Dist > 12000.f && GetDef().Category != EExpCategory::Landmark)
	{
		SetActorTickInterval(0.5f);
		return;
	}
	SetActorTickInterval(0.033f);

	Time += DeltaSeconds;
	const bool bDiscoveredNow = IsDiscovered();
	if (bDiscoveredNow != bWasDiscovered)
	{
		bWasDiscovered = bDiscoveredNow;
		UpdateLook();
	}

	if (Glow)
	{
		const float Base = GetDef().Category == EExpCategory::Landmark ? 4000.f : 600.f;
		const float Pulse = bWasDiscovered ? 0.35f : (0.7f + 0.3f * FMath::Sin(Time * 2.5f));
		Glow->SetIntensity(Base * Pulse);
	}
	if (Marker)
	{
		Marker->SetRelativeRotation(FRotator(0.f, Time * 40.f, 0.f));
		Marker->SetRelativeLocation(FVector(0.f, 0.f, 220.f + FMath::Sin(Time * 1.3f) * 40.f));
	}
	if (AnimRoot && GetDef().Category == EExpCategory::Fauna)
	{
		const float Breath = 1.f + 0.04f * FMath::Sin(Time * 2.f);
		AnimRoot->SetRelativeScale3D(FVector(1.f, 1.f, Breath));
	}
}
