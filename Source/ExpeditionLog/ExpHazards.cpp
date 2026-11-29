#include "ExpHazards.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "ExpCharacter.h"
#include "ExpShapes.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"

using namespace ExpShapes;

namespace
{
	AExpCharacter* GetPlayerChar(const UObject* Ctx)
	{
		return Cast<AExpCharacter>(UGameplayStatics::GetPlayerCharacter(Ctx, 0));
	}
}

// ------------------------------------------------------------------------------------------------
// AExpHazard
// ------------------------------------------------------------------------------------------------

AExpHazard::AExpHazard()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	RootComponent = Root;
}

AExpHazard* AExpHazard::Spawn(UWorld* World, const FVector& GroundLocation, float Radius, float Delay, float Damage,
	const FLinearColor& Color, AActor* Source)
{
	if (!World)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AExpHazard* Hazard = World->SpawnActor<AExpHazard>(AExpHazard::StaticClass(), GroundLocation, FRotator::ZeroRotator, Params);
	if (Hazard)
	{
		Hazard->Init(Radius, Delay, Damage, Color, Source);
	}
	return Hazard;
}

void AExpHazard::Init(float InRadius, float InDelay, float InDamage, const FLinearColor& Color, AActor* Source)
{
	Radius = InRadius;
	Delay = FMath::Max(0.1f, InDelay);
	Damage = InDamage;
	SourceActor = Source;

	const float D = Radius * 2.f / 100.f;
	Outer = AddPart(this, Root, EShape::Cylinder, Color * 0.35f, FVector(0, 0, 4), FVector(D, D, 0.04f));
	Inner = AddPart(this, Root, EShape::Cylinder, Color, FVector(0, 0, 8), FVector(0.01f, 0.01f, 0.05f));
	Light = AddLight(this, Root, FVector(0, 0, 150), Color, 400.f, Radius * 2.5f);
}

void AExpHazard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Elapsed += DeltaSeconds;

	if (!bTriggered)
	{
		const float Alpha = FMath::Clamp(Elapsed / Delay, 0.f, 1.f);
		const float D = FMath::Max(0.01f, Radius * 2.f / 100.f * Alpha);
		if (Inner)
		{
			Inner->SetRelativeScale3D(FVector(D, D, 0.05f));
		}
		if (Light)
		{
			Light->SetIntensity(400.f + 3000.f * Alpha * Alpha);
		}

		if (Elapsed >= Delay)
		{
			bTriggered = true;
			if (Light)
			{
				Light->SetIntensity(60000.f);
			}
			if (AExpCharacter* Player = GetPlayerChar(this))
			{
				const FVector Delta = Player->GetActorLocation() - GetActorLocation();
				if (Delta.Size2D() <= Radius + 40.f && FMath::Abs(Delta.Z) < 450.f)
				{
					UGameplayStatics::ApplyDamage(Player, Damage, nullptr, SourceActor.Get(), UDamageType::StaticClass());
				}
			}
		}
	}
	else
	{
		const float T = Elapsed - Delay;
		if (Light)
		{
			Light->SetIntensity(FMath::Max(0.f, 60000.f * (1.f - T / 0.3f)));
		}
		if (Inner)
		{
			const float D = Radius * 2.f / 100.f;
			Inner->SetRelativeScale3D(FVector(D, D, 0.05f + T * 6.f));
		}
		if (T > 0.3f)
		{
			Destroy();
		}
	}
}

// ------------------------------------------------------------------------------------------------
// AExpProjectile
// ------------------------------------------------------------------------------------------------

AExpProjectile::AExpProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	RootComponent = Root;
}

AExpProjectile* AExpProjectile::Spawn(UWorld* World, const FVector& Location, const FVector& Velocity, float Damage,
	const FLinearColor& Color, AActor* Source, float Size, bool bGravity)
{
	if (!World)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AExpProjectile* P = World->SpawnActor<AExpProjectile>(AExpProjectile::StaticClass(), Location, Velocity.Rotation(), Params);
	if (P)
	{
		P->Init(Velocity, Damage, Color, Source, Size, bGravity);
	}
	return P;
}

void AExpProjectile::Init(const FVector& InVelocity, float InDamage, const FLinearColor& Color, AActor* Source, float Size, bool bGravity)
{
	Velocity = InVelocity;
	Damage = InDamage;
	SourceActor = Source;
	bUseGravity = bGravity;
	HitRadius = 70.f + 30.f * Size;

	AddPart(this, Root, EShape::Sphere, Color, FVector::ZeroVector, FVector(0.5f * Size));
	AddPart(this, Root, EShape::Sphere, Color * 0.6f, FVector(-45.f * Size, 0, 0), FVector(0.3f * Size));
	Light = AddLight(this, Root, FVector::ZeroVector, Color, 800.f, 900.f);
}

void AExpProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Life -= DeltaSeconds;
	if (Life <= 0.f)
	{
		Destroy();
		return;
	}

	if (bUseGravity)
	{
		Velocity.Z -= 980.f * DeltaSeconds;
	}

	const FVector Start = GetActorLocation();
	const FVector End = Start + Velocity * DeltaSeconds;

	// Player hit test (distance from the player to the travelled segment).
	if (AExpCharacter* Player = GetPlayerChar(this))
	{
		const FVector Closest = FMath::ClosestPointOnSegment(Player->GetActorLocation(), Start, End);
		if (FVector::Dist(Closest, Player->GetActorLocation()) < HitRadius)
		{
			UGameplayStatics::ApplyDamage(Player, Damage, nullptr, SourceActor.Get(), UDamageType::StaticClass());
			Destroy();
			return;
		}
	}

	// World hit test.
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ExpProjectile), false, this);
	if (SourceActor.IsValid())
	{
		Params.AddIgnoredActor(SourceActor.Get());
	}
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic, Params))
	{
		Destroy();
		return;
	}

	SetActorLocationAndRotation(End, Velocity.Rotation());
}
