#include "ExpMonster.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "ExpCharacter.h"
#include "ExpEnvironment.h"
#include "ExpGameMode.h"
#include "ExpHazards.h"
#include "ExpShapes.h"
#include "ExpWorld.h"
#include "ExpWorldGenerator.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"

using namespace ExpShapes;

AExpMonster::AExpMonster()
{
	PrimaryActorTick.bCanEverTick = true;

	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	GetCapsuleComponent()->InitCapsuleSize(45.f, 60.f);
	GetCapsuleComponent()->SetCanEverAffectNavigation(false);

	GetMesh()->SetComponentTickEnabled(false);
	GetMesh()->SetVisibility(false);

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 420.f, 0.f);
	Move->MaxWalkSpeed = 420.f;
	Move->SetWalkableFloorAngle(55.f);
	Move->GravityScale = 1.5f;
	Move->MaxStepHeight = 60.f;
}

void AExpMonster::InitMonster(const FExpMonsterDef& Def, EExpRegion InRegion, int32 InSpawnIndex, AExpWorldGenerator* InGenerator)
{
	DisplayName = Def.Name;
	BodyColor = Def.Color;
	EyeColor = Def.EyeColor;
	MaxHealth = Def.Health;
	Health = Def.Health;
	AttackDamage = Def.Damage;
	MoveSpeed = Def.Speed;
	AggroRadius = Def.Aggro;
	AttackRange = Def.AttackRange;
	AttackCooldown = Def.Cooldown;
	VisualScale = Def.Scale;
	Style = Def.Style;
	bRanged = Def.bRanged;
	bFloating = (Style == 2);
	Region = InRegion;
	SpawnIndex = InSpawnIndex;
	Generator = InGenerator;

	const float S = VisualScale;
	GetCapsuleComponent()->SetCapsuleSize(45.f * S, 60.f * S);
	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed;

	VisualRoot = AddPivot(this, GetCapsuleComponent(), FVector(0.f, 0.f, -60.f * S));
	BuildVisual();

	HomeLocation = GetActorLocation();
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	bGrounded = false;
	SetState(EExpMonsterState::Idle);
	ThinkTimer = FMath::FRand() * 0.25f;
}

void AExpMonster::BuildVisual()
{
	const float S = VisualScale;
	const FLinearColor Dark = BodyColor * 0.55f;
	USceneComponent* V = VisualRoot;

	switch (Style)
	{
	case 0: // Beast: four legged predator
	{
		AddPart(this, V, EShape::Sphere, BodyColor, FVector(0, 0, 80) * S, FVector(1.3f, 0.7f, 0.65f) * S);
		AddPart(this, V, EShape::Sphere, BodyColor, FVector(62, 0, 104) * S, FVector(0.55f, 0.48f, 0.48f) * S);
		AddPart(this, V, EShape::Cube, Dark, FVector(90, 0, 96) * S, FVector(0.35f, 0.25f, 0.2f) * S);
		AddPart(this, V, EShape::Cone, Dark, FVector(58, 16, 136) * S, FVector(0.12f, 0.12f, 0.35f) * S, FRotator(-20, 0, 20));
		AddPart(this, V, EShape::Cone, Dark, FVector(58, -16, 136) * S, FVector(0.12f, 0.12f, 0.35f) * S, FRotator(-20, 0, -20));
		AddPart(this, V, EShape::Sphere, EyeColor, FVector(84, 13, 112) * S, FVector(0.09f) * S);
		AddPart(this, V, EShape::Sphere, EyeColor, FVector(84, -13, 112) * S, FVector(0.09f) * S);
		AddPart(this, V, EShape::Cone, Dark, FVector(-75, 0, 92) * S, FVector(0.18f, 0.18f, 0.6f) * S, FRotator(-110, 0, 0));
		for (int32 i = 0; i < 4; ++i)
		{
			const float X = (i < 2 ? 40.f : -40.f) * S;
			const float Y = (i % 2 == 0 ? 22.f : -22.f) * S;
			USceneComponent* Pivot = AddPivot(this, V, FVector(X, Y, 60.f * S));
			AddPart(this, Pivot, EShape::Cylinder, Dark, FVector(0, 0, -30) * S, FVector(0.16f, 0.16f, 0.6f) * S);
			LegPivots.Add(Pivot);
		}
		EyeLight = AddLight(this, V, FVector(95, 0, 112) * S, EyeColor, 120.f, 400.f * S);
		break;
	}
	case 1: // Crawler: wide armored bug with spikes
	{
		AddPart(this, V, EShape::Sphere, BodyColor, FVector(0, 0, 45) * S, FVector(1.5f, 1.15f, 0.55f) * S);
		AddPart(this, V, EShape::Sphere, Dark, FVector(55, 0, 45) * S, FVector(0.6f, 0.7f, 0.4f) * S);
		for (int32 i = 0; i < 5; ++i)
		{
			AddPart(this, V, EShape::Cone, Dark, FVector(-40.f + i * 18.f, (i % 2 ? 18.f : -18.f), 72.f) * S,
				FVector(0.14f, 0.14f, 0.4f) * S, FRotator(0, 0, i % 2 ? 15.f : -15.f));
		}
		AddPart(this, V, EShape::Cube, Dark, FVector(85, 38, 40) * S, FVector(0.45f, 0.18f, 0.18f) * S, FRotator(0, 25, 0));
		AddPart(this, V, EShape::Cube, Dark, FVector(85, -38, 40) * S, FVector(0.45f, 0.18f, 0.18f) * S, FRotator(0, -25, 0));
		AddPart(this, V, EShape::Sphere, EyeColor, FVector(80, 12, 58) * S, FVector(0.08f) * S);
		AddPart(this, V, EShape::Sphere, EyeColor, FVector(80, -12, 58) * S, FVector(0.08f) * S);
		for (int32 i = 0; i < 6; ++i)
		{
			const float X = (-35.f + (i / 2) * 35.f) * S;
			const float Y = (i % 2 == 0 ? 50.f : -50.f) * S;
			USceneComponent* Pivot = AddPivot(this, V, FVector(X, Y, 40.f * S), FRotator(0, 0, i % 2 == 0 ? 35.f : -35.f));
			AddPart(this, Pivot, EShape::Cylinder, Dark, FVector(0, 0, -22) * S, FVector(0.08f, 0.08f, 0.5f) * S);
			LegPivots.Add(Pivot);
		}
		EyeLight = AddLight(this, V, FVector(90, 0, 58) * S, EyeColor, 100.f, 350.f * S);
		break;
	}
	case 2: // Wisp: floating glowing orb (ranged)
	{
		AddPart(this, V, EShape::Sphere, BodyColor, FVector(0, 0, 160) * S, FVector(0.75f) * S);
		AddPart(this, V, EShape::Sphere, EyeColor, FVector(30, 0, 165) * S, FVector(0.3f) * S);
		USceneComponent* Orbit = AddPivot(this, V, FVector(0, 0, 160) * S);
		AddPart(this, Orbit, EShape::Sphere, BodyColor * 1.2f, FVector(70, 0, 0) * S, FVector(0.18f) * S);
		AddPart(this, Orbit, EShape::Sphere, BodyColor * 1.2f, FVector(-70, 0, 0) * S, FVector(0.18f) * S);
		AddPart(this, Orbit, EShape::Sphere, BodyColor * 1.2f, FVector(0, 70, 0) * S, FVector(0.14f) * S);
		LegPivots.Add(Orbit);
		AddPart(this, V, EShape::Cone, BodyColor * 0.7f, FVector(0, 0, 95) * S, FVector(0.4f, 0.4f, 0.7f) * S, FRotator(180, 0, 0));
		EyeLight = AddLight(this, V, FVector(0, 0, 160) * S, EyeColor, 900.f, 900.f * S);
		break;
	}
	default: // Golem: heavy stone brute
	{
		AddPart(this, V, EShape::Cube, BodyColor, FVector(0, 0, 135) * S, FVector(0.9f, 0.75f, 0.85f) * S, FRotator(0, 0, 0));
		AddPart(this, V, EShape::Cube, Dark, FVector(10, 0, 205) * S, FVector(0.45f, 0.45f, 0.4f) * S, FRotator(0, 10, 0));
		AddPart(this, V, EShape::Sphere, EyeColor, FVector(33, 10, 210) * S, FVector(0.09f) * S);
		AddPart(this, V, EShape::Sphere, EyeColor, FVector(33, -10, 210) * S, FVector(0.09f) * S);
		AddPart(this, V, EShape::Cube, Dark, FVector(0, 62, 125) * S, FVector(0.35f, 0.35f, 0.95f) * S, FRotator(10, 0, 8));
		AddPart(this, V, EShape::Cube, Dark, FVector(0, -62, 125) * S, FVector(0.35f, 0.35f, 0.95f) * S, FRotator(10, 0, -8));
		AddPart(this, V, EShape::Cone, EyeColor * 0.7f, FVector(-20, 30, 190) * S, FVector(0.18f, 0.18f, 0.4f) * S, FRotator(0, 0, 30));
		AddPart(this, V, EShape::Cone, EyeColor * 0.7f, FVector(-20, -30, 190) * S, FVector(0.18f, 0.18f, 0.4f) * S, FRotator(0, 0, -30));
		for (int32 i = 0; i < 2; ++i)
		{
			USceneComponent* Pivot = AddPivot(this, V, FVector(0, (i == 0 ? 25.f : -25.f) * S, 90.f * S));
			AddPart(this, Pivot, EShape::Cube, Dark, FVector(0, 0, -45) * S, FVector(0.35f, 0.35f, 0.9f) * S);
			LegPivots.Add(Pivot);
		}
		EyeLight = AddLight(this, V, FVector(40, 0, 210) * S, EyeColor, 200.f, 500.f * S);
		break;
	}
	}
}

AExpCharacter* AExpMonster::GetPlayer() const
{
	return Cast<AExpCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
}

bool AExpMonster::IsNightTime() const
{
	const AExpGameMode* GM = AExpGameMode::Get(this);
	const AExpEnvironment* Env = GM ? GM->GetEnvironment() : nullptr;
	return Env && Env->IsNight();
}

void AExpMonster::SetState(EExpMonsterState NewState)
{
	State = NewState;
	StateTime = 0.f;
}

bool AExpMonster::TryGround()
{
	const FVector Loc = GetActorLocation();
	const float GroundZ = ExpWorld::GetMeshHeight(Loc.X, Loc.Y);
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ExpMonsterGround), false, this);
	const FVector Start(Loc.X, Loc.Y, GroundZ + 3000.f);
	const FVector End(Loc.X, Loc.Y, GroundZ - 3000.f);
	if (GetWorld()->LineTraceSingleByObjectType(Hit, Start, End, FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		SetActorLocation(Hit.Location + FVector(0, 0, Half + 5.f), false, nullptr, ETeleportType::TeleportPhysics);
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		HomeLocation = GetActorLocation();
		bGrounded = true;
		return true;
	}
	return false;
}

void AExpMonster::UpdateDormancy(float Distance)
{
	const bool bShouldSleep = Distance > GetActivationDistance();
	if (bShouldSleep != bDormant)
	{
		bDormant = bShouldSleep;
		GetCharacterMovement()->SetComponentTickEnabled(!bDormant);
		SetActorTickInterval(bDormant ? 0.5f : 0.f);
		if (bDormant && !bDead)
		{
			GetCharacterMovement()->StopMovementImmediately();
			GetCharacterMovement()->SetMovementMode(MOVE_None);
			SetActorLocation(HomeLocation, false, nullptr, ETeleportType::TeleportPhysics);
			Health = MaxHealth;
			bGrounded = false;
			SetState(EExpMonsterState::Idle);
		}
	}
	SetActorHiddenInGame(Distance > 30000.f);
}

void AExpMonster::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bDead)
	{
		DeathTimer += DeltaSeconds;
		if (VisualRoot)
		{
			const float Sc = FMath::Max(0.01f, 1.f - DeathTimer / 0.9f);
			VisualRoot->SetRelativeScale3D(FVector(1.f + (1.f - Sc) * 0.3f, 1.f + (1.f - Sc) * 0.3f, Sc));
		}
		if (DeathTimer > 1.f)
		{
			Destroy();
		}
		return;
	}

	AExpCharacter* Player = GetPlayer();
	const float Distance = Player ? FVector::Dist(Player->GetActorLocation(), GetActorLocation()) : 1.0e7f;

	ThinkTimer -= DeltaSeconds;
	if (ThinkTimer <= 0.f)
	{
		ThinkTimer = 0.25f;
		UpdateDormancy(Distance);
	}
	if (bDormant)
	{
		return;
	}
	if (!bGrounded && !TryGround())
	{
		return;
	}

	CachedDistance = Distance;
	CooldownLeft -= DeltaSeconds;
	StateTime += DeltaSeconds;
	HitFlash = FMath::Max(0.f, HitFlash - DeltaSeconds * 4.f);

	TickAI(DeltaSeconds, Player, Distance);
	AnimateVisual(DeltaSeconds);
}

void AExpMonster::MoveTowards(const FVector& Target, float SpeedScale)
{
	const FVector Dir = (Target - GetActorLocation()).GetSafeNormal2D();
	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed * SpeedScale;
	AddMovementInput(Dir, 1.f);
}

void AExpMonster::FaceTowards(const FVector& Target, float DeltaSeconds, float DegPerSec)
{
	FRotator Desired = (Target - GetActorLocation()).Rotation();
	Desired.Pitch = 0.f;
	Desired.Roll = 0.f;
	SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), Desired, DeltaSeconds, DegPerSec));
}

void AExpMonster::MeleeStrike(AExpCharacter* Player, float Range, float Amount)
{
	if (!Player || Player->IsDead())
	{
		return;
	}
	const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	const float Dot = FVector::DotProduct(ToPlayer.GetSafeNormal2D(), GetActorForwardVector().GetSafeNormal2D());
	if (ToPlayer.Size2D() <= Range && Dot > 0.2f && FMath::Abs(ToPlayer.Z) < 300.f * VisualScale)
	{
		UGameplayStatics::ApplyDamage(Player, Amount, GetController(), this, UDamageType::StaticClass());
		bStruck = true;
	}
}

void AExpMonster::FireAtPlayer(AExpCharacter* Player, int32 Count, float Spread, float Speed, float Amount, float Size)
{
	if (!Player)
	{
		return;
	}
	const float S = VisualScale;
	const FVector Origin = GetActorLocation() + GetActorForwardVector() * 70.f * S + FVector(0, 0, (bFloating ? 100.f : 60.f) * S);
	const float Dist = FVector::Dist(Origin, Player->GetActorLocation());
	const FVector Lead = Player->GetActorLocation() + Player->GetVelocity() * (Dist / Speed) * 0.6f;
	const FVector BaseDir = (Lead - Origin).GetSafeNormal();
	for (int32 i = 0; i < Count; ++i)
	{
		const float Offset = Count > 1 ? FMath::Lerp(-Spread, Spread, (float)i / (Count - 1)) : 0.f;
		const FVector Dir = BaseDir.RotateAngleAxis(Offset, FVector::UpVector);
		AExpProjectile::Spawn(GetWorld(), Origin, Dir * Speed, Amount, EyeColor, this, Size);
	}
}

void AExpMonster::TickAI(float DeltaSeconds, AExpCharacter* Player, float Distance)
{
	const bool bPlayerOk = Player && !Player->IsDead();
	const float Aggro = AggroRadius * (IsNightTime() ? 1.35f : 1.f);
	const float Reach = AttackRange + GetCapsuleComponent()->GetScaledCapsuleRadius();

	switch (State)
	{
	case EExpMonsterState::Idle:
		if (bPlayerOk && Distance < Aggro)
		{
			SetState(EExpMonsterState::Chase);
			break;
		}
		if (StateTime > 2.5f + (FMath::Abs(SpawnIndex) % 3))
		{
			const FVector2D R = FMath::RandPointInCircle(1500.f);
			WanderTarget = HomeLocation + FVector(R.X, R.Y, 0.f);
			SetState(EExpMonsterState::Wander);
		}
		break;

	case EExpMonsterState::Wander:
		if (bPlayerOk && Distance < Aggro)
		{
			SetState(EExpMonsterState::Chase);
			break;
		}
		MoveTowards(WanderTarget, 0.35f);
		if (FVector::Dist2D(GetActorLocation(), WanderTarget) < 150.f || StateTime > 8.f)
		{
			SetState(EExpMonsterState::Idle);
		}
		break;

	case EExpMonsterState::Chase:
	{
		if (!bPlayerOk || Distance > Aggro * 1.8f || FVector::Dist2D(GetActorLocation(), HomeLocation) > 6500.f)
		{
			SetState(EExpMonsterState::Return);
			break;
		}
		const FVector P = Player->GetActorLocation();
		if (bRanged)
		{
			FaceTowards(P, DeltaSeconds, 360.f);
			if (Distance > AttackRange * 0.9f)
			{
				MoveTowards(P, 0.8f);
			}
			else if (Distance < AttackRange * 0.45f)
			{
				MoveTowards(GetActorLocation() + (GetActorLocation() - P), 0.7f);
			}
			if (Distance < AttackRange * 1.1f && CooldownLeft <= 0.f)
			{
				SetState(EExpMonsterState::Windup);
			}
		}
		else
		{
			if (Distance > Reach * 0.8f)
			{
				MoveTowards(P, 1.f);
			}
			else
			{
				FaceTowards(P, DeltaSeconds, 540.f);
			}
			if (Distance < Reach + 40.f && CooldownLeft <= 0.f)
			{
				SetState(EExpMonsterState::Windup);
			}
		}
		break;
	}

	case EExpMonsterState::Windup:
		if (Player)
		{
			FaceTowards(Player->GetActorLocation(), DeltaSeconds, 540.f);
		}
		if (StateTime >= (bRanged ? 0.6f : 0.45f))
		{
			bStruck = false;
			if (bPlayerOk)
			{
				if (bRanged)
				{
					FireAtPlayer(Player, 1, 0.f, 1700.f, AttackDamage, 0.8f);
				}
				else
				{
					LaunchCharacter(GetActorForwardVector() * 550.f + FVector(0, 0, 120.f), true, false);
				}
			}
			CooldownLeft = AttackCooldown;
			SetState(EExpMonsterState::Recover);
		}
		break;

	case EExpMonsterState::Recover:
		if (!bRanged && !bStruck && StateTime < 0.3f)
		{
			MeleeStrike(Player, Reach + 70.f, AttackDamage);
		}
		if (StateTime > 0.6f)
		{
			SetState(EExpMonsterState::Chase);
		}
		break;

	case EExpMonsterState::Return:
		MoveTowards(HomeLocation, 0.9f);
		Health = FMath::Min(MaxHealth, Health + MaxHealth * 0.2f * DeltaSeconds);
		if (FVector::Dist2D(GetActorLocation(), HomeLocation) < 250.f || StateTime > 12.f)
		{
			SetState(EExpMonsterState::Idle);
		}
		else if (bPlayerOk && Distance < Aggro * 0.6f && StateTime > 2.f)
		{
			SetState(EExpMonsterState::Chase);
		}
		break;

	default:
		break;
	}
}

void AExpMonster::AnimateVisual(float DeltaSeconds)
{
	const float Speed = GetVelocity().Size2D();
	AnimPhase += DeltaSeconds * (2.f + Speed / 55.f);
	const float Swing = FMath::Min(Speed / 300.f, 1.f) * 32.f;

	for (int32 i = 0; i < LegPivots.Num(); ++i)
	{
		if (!LegPivots[i])
		{
			continue;
		}
		if (Style == 2)
		{
			LegPivots[i]->SetRelativeRotation(FRotator(0.f, AnimPhase * 60.f, 0.f));
		}
		else
		{
			const FRotator Base = LegPivots[i]->GetRelativeRotation();
			LegPivots[i]->SetRelativeRotation(FRotator(FMath::Sin(AnimPhase + i * PI) * Swing, Base.Yaw, Base.Roll));
		}
	}

	if (VisualRoot)
	{
		const float Windup = (State == EExpMonsterState::Windup) ? FMath::Min(StateTime * 3.f, 1.f) * 0.12f : 0.f;
		const float Pop = 1.f + HitFlash * 0.18f + Windup;
		VisualRoot->SetRelativeScale3D(FVector(Pop, Pop, 1.f + HitFlash * 0.1f - Windup * 0.5f));
		const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const float Bob = bFloating ? FMath::Sin(AnimPhase * 0.7f) * 25.f * VisualScale : 0.f;
		VisualRoot->SetRelativeLocation(FVector(0.f, 0.f, -Half + Bob));
	}
	if (EyeLight)
	{
		EyeLight->SetIntensity((bFloating ? 900.f : 150.f) * (1.f + HitFlash * 3.f));
	}
}

float AExpMonster::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead || DamageAmount <= 0.f)
	{
		return 0.f;
	}

	Health -= DamageAmount;
	HitFlash = 1.f;
	OnHit(DamageAmount);

	if (State == EExpMonsterState::Idle || State == EExpMonsterState::Wander || State == EExpMonsterState::Return)
	{
		SetState(EExpMonsterState::Chase);
	}

	if (DamageCauser && VisualScale < 2.5f)
	{
		const FVector Away = (GetActorLocation() - DamageCauser->GetActorLocation()).GetSafeNormal2D();
		LaunchCharacter(Away * 350.f / VisualScale + FVector(0, 0, 80.f), true, false);
	}

	if (Health <= 0.f)
	{
		Health = 0.f;
		bDead = true;
		SetState(EExpMonsterState::Dying);
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GetCharacterMovement()->DisableMovement();
		OnDeath();
	}
	return DamageAmount;
}

void AExpMonster::OnDeath()
{
	if (AExpWorldGenerator* Gen = Generator.Get())
	{
		Gen->OnMonsterKilled(SpawnIndex);
	}
}
