#include "ExpBoss.h"

#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "ExpCharacter.h"
#include "ExpGameInstance.h"
#include "ExpHazards.h"
#include "ExpPlayerController.h"
#include "ExpShapes.h"
#include "ExpWorld.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"

using namespace ExpShapes;

AExpBoss::AExpBoss()
{
	GetCharacterMovement()->RotationRate = FRotator(0.f, 200.f, 0.f);
	GetCharacterMovement()->MaxStepHeight = 120.f;
}

void AExpBoss::InitBoss(const FExpBossDef& InDef, AExpWorldGenerator* InGenerator)
{
	Def = InDef;

	FExpMonsterDef M;
	M.Name = Def.Name;
	M.Color = Def.Color;
	M.EyeColor = Def.Glow;
	M.Scale = Def.Scale;
	M.Health = Def.Health;
	M.Damage = Def.Damage;
	M.Speed = Def.Speed;
	M.Aggro = 3800.f;
	M.AttackRange = 300.f;
	M.Cooldown = 2.f;
	M.Style = 10 + Def.Style; // Bosses build their own visuals.
	M.bRanged = false;
	InitMonster(M, Def.Region, INDEX_NONE, InGenerator);

	bFloating = (Def.Style == 5);
	ArenaCenter = FVector(Def.Location.X, Def.Location.Y, ExpWorld::GetMeshHeight(Def.Location.X, Def.Location.Y));
	RefreshSeal();
}

FVector AExpBoss::GroundAt(const FVector& P) const
{
	return FVector(P.X, P.Y, ExpWorld::GetMeshHeight(P.X, P.Y) + 5.f);
}

void AExpBoss::BuildVisual()
{
	const float S = VisualScale;
	const FLinearColor C = Def.Color;
	const FLinearColor Dark = Def.Color * 0.5f;
	const FLinearColor G = Def.Glow;
	USceneComponent* V = VisualRoot;

	switch (Def.Style)
	{
	case 0: // Tidewarden: giant crab
	{
		AddPart(this, V, EShape::Sphere, C, FVector(0, 0, 70) * S, FVector(1.6f, 1.3f, 0.65f) * S);
		AddPart(this, V, EShape::Sphere, Dark, FVector(-8, 0, 92) * S, FVector(1.25f, 1.05f, 0.45f) * S);
		for (int32 i = 0; i < 4; ++i)
		{
			AddPart(this, V, EShape::Cube, G, FVector(-30.f + i * 18.f, 0, 112) * S, FVector(0.12f, 0.5f, 0.05f) * S, FRotator(0, i * 20.f, 0));
		}
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			AddPart(this, V, EShape::Cylinder, Dark, FVector(55, 14.f * Side, 105) * S, FVector(0.07f, 0.07f, 0.4f) * S);
			AddPart(this, V, EShape::Sphere, G, FVector(55, 14.f * Side, 125) * S, FVector(0.14f) * S);
			USceneComponent* Claw = AddPivot(this, V, FVector(55, 58.f * Side, 70) * S, FRotator(0, 30.f * Side, 0));
			AddPart(this, Claw, EShape::Cylinder, C, FVector(20, 0, 0) * S, FVector(0.18f, 0.18f, 0.5f) * S, FRotator(90, 0, 0));
			AddPart(this, Claw, EShape::Cube, C, FVector(55, 0, 8) * S, FVector(0.55f, 0.35f, 0.25f) * S);
			AddPart(this, Claw, EShape::Cube, Dark, FVector(55, 0, -14) * S, FVector(0.45f, 0.25f, 0.12f) * S);
			for (int32 i = 0; i < 3; ++i)
			{
				USceneComponent* Leg = AddPivot(this, V, FVector(-35.f + i * 30.f, 60.f * Side, 60.f) * S, FRotator(0, 0, 40.f * Side));
				AddPart(this, Leg, EShape::Cylinder, Dark, FVector(0, 0, -35) * S, FVector(0.1f, 0.1f, 0.75f) * S);
				LegPivots.Add(Leg);
			}
		}
		break;
	}
	case 1: // Elderhorn: colossal stag with glowing antlers
	{
		AddPart(this, V, EShape::Sphere, C, FVector(0, 0, 115) * S, FVector(1.7f, 0.75f, 0.75f) * S);
		AddPart(this, V, EShape::Sphere, FLinearColor(0.1f, 0.35f, 0.08f), FVector(-10, 0, 145) * S, FVector(1.1f, 0.5f, 0.25f) * S);
		AddPart(this, V, EShape::Cylinder, C, FVector(62, 0, 150) * S, FVector(0.3f, 0.3f, 0.7f) * S, FRotator(-40, 0, 0));
		AddPart(this, V, EShape::Sphere, C, FVector(85, 0, 180) * S, FVector(0.55f, 0.4f, 0.42f) * S);
		AddPart(this, V, EShape::Sphere, G, FVector(103, 12, 186) * S, FVector(0.08f) * S);
		AddPart(this, V, EShape::Sphere, G, FVector(103, -12, 186) * S, FVector(0.08f) * S);
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			AddPart(this, V, EShape::Cone, Dark, FVector(80, 18.f * Side, 225) * S, FVector(0.1f, 0.1f, 0.8f) * S, FRotator(0, 0, 25.f * Side));
			AddPart(this, V, EShape::Cone, Dark, FVector(72, 40.f * Side, 255) * S, FVector(0.08f, 0.08f, 0.6f) * S, FRotator(-20, 0, 55.f * Side));
			AddPart(this, V, EShape::Cone, Dark, FVector(95, 30.f * Side, 250) * S, FVector(0.07f, 0.07f, 0.5f) * S, FRotator(30, 0, 20.f * Side));
			AddPart(this, V, EShape::Sphere, G, FVector(66, 58.f * Side, 275) * S, FVector(0.12f) * S);
			AddPart(this, V, EShape::Sphere, G, FVector(104, 36.f * Side, 274) * S, FVector(0.1f) * S);
		}
		for (int32 i = 0; i < 4; ++i)
		{
			const float X = (i < 2 ? 50.f : -50.f) * S;
			const float Y = (i % 2 == 0 ? 24.f : -24.f) * S;
			USceneComponent* Leg = AddPivot(this, V, FVector(X, Y, 95.f * S));
			AddPart(this, Leg, EShape::Cylinder, Dark, FVector(0, 0, -47) * S, FVector(0.17f, 0.17f, 0.95f) * S);
			LegPivots.Add(Leg);
		}
		break;
	}
	case 2: // Crimson Burrower: segmented sand worm
	{
		for (int32 i = 0; i < 7; ++i)
		{
			const float T = (float)i / 6.f;
			const float Sz = FMath::Lerp(0.6f, 1.15f, T);
			AddPart(this, V, EShape::Sphere, (i % 2) ? C : Dark, FVector(-140.f + i * 32.f, 0, 40.f + FMath::Sin(T * PI) * 70.f) * S, FVector(Sz) * S);
		}
		USceneComponent* Mouth = AddPivot(this, V, FVector(70, 0, 75) * S);
		for (int32 i = 0; i < 6; ++i)
		{
			const float A = i * 60.f;
			const FVector Off(0.f, FMath::Cos(FMath::DegreesToRadians(A)) * 40.f, FMath::Sin(FMath::DegreesToRadians(A)) * 40.f);
			AddPart(this, Mouth, EShape::Cone, FLinearColor(0.9f, 0.85f, 0.7f), Off * S + FVector(25, 0, 0) * S, FVector(0.12f, 0.12f, 0.45f) * S, FRotator(-90, 0, 0));
		}
		AddPart(this, Mouth, EShape::Sphere, G, FVector(5, 0, 0) * S, FVector(0.45f) * S);
		SpinRoot = Mouth;
		break;
	}
	case 3: // Rimeking: ice giant
	case 4: // Ember Colossus: basalt giant with molten core
	{
		const bool bIce = (Def.Style == 3);
		AddPart(this, V, EShape::Cube, C, FVector(0, 0, 150) * S, FVector(1.1f, 0.85f, 1.0f) * S, FRotator(0, 0, 3));
		AddPart(this, V, EShape::Cube, Dark, FVector(8, 0, 228) * S, FVector(0.5f, 0.5f, 0.42f) * S, FRotator(0, 8, 0));
		AddPart(this, V, EShape::Sphere, G, FVector(34, 10, 234) * S, FVector(0.09f) * S);
		AddPart(this, V, EShape::Sphere, G, FVector(34, -10, 234) * S, FVector(0.09f) * S);
		AddPart(this, V, EShape::Sphere, G, FVector(45, 0, 160) * S, FVector(0.35f) * S);
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			AddPart(this, V, EShape::Cube, Dark, FVector(0, 75.f * Side, 140) * S, FVector(0.42f, 0.42f, 1.1f) * S, FRotator(10, 0, 10.f * Side));
			AddPart(this, V, EShape::Cube, C, FVector(5, 82.f * Side, 82) * S, FVector(0.5f, 0.5f, 0.4f) * S);
			AddPart(this, V, EShape::Cone, bIce ? G : Dark, FVector(-5, 52.f * Side, 225) * S, FVector(0.25f, 0.25f, 0.8f) * S, FRotator(0, 0, 35.f * Side));
			AddPart(this, V, EShape::Cone, G, FVector(-25, 35.f * Side, 205) * S, FVector(0.15f, 0.15f, 0.5f) * S, FRotator(-25, 0, 20.f * Side));
			USceneComponent* Leg = AddPivot(this, V, FVector(0, 32.f * Side, 100.f) * S);
			AddPart(this, Leg, EShape::Cube, Dark, FVector(0, 0, -50) * S, FVector(0.42f, 0.42f, 1.0f) * S);
			LegPivots.Add(Leg);
		}
		if (!bIce)
		{
			for (int32 i = 0; i < 5; ++i)
			{
				AddPart(this, V, EShape::Cube, G, FVector(50, -30.f + i * 15.f, 120.f + (i % 2) * 40.f) * S, FVector(0.03f, 0.04f, 0.5f) * S, FRotator(0, 0, -30.f + i * 15.f));
			}
		}
		break;
	}
	default: // The Warden: floating ancient construct with rotating rings
	{
		AddPart(this, V, EShape::Sphere, C, FVector(0, 0, 130) * S, FVector(1.05f) * S);
		AddPart(this, V, EShape::Sphere, G, FVector(48, 0, 130) * S, FVector(0.32f) * S);
		AddPart(this, V, EShape::Cone, Dark, FVector(0, 0, 200) * S, FVector(0.6f, 0.6f, 0.7f) * S);
		AddPart(this, V, EShape::Cone, Dark, FVector(0, 0, 60) * S, FVector(0.6f, 0.6f, 0.7f) * S, FRotator(180, 0, 0));
		SpinRoot = AddPivot(this, V, FVector(0, 0, 130) * S);
		for (int32 i = 0; i < 10; ++i)
		{
			const float A = FMath::DegreesToRadians(i * 36.f);
			AddPart(this, SpinRoot, EShape::Cube, (i % 2) ? C : G, FVector(FMath::Cos(A) * 95.f, FMath::Sin(A) * 95.f, 0.f) * S,
				FVector(0.22f, 0.22f, 0.22f) * S, FRotator(45, i * 36.f, 45));
		}
		USceneComponent* Ring2 = AddPivot(this, SpinRoot, FVector::ZeroVector, FRotator(70, 0, 0));
		for (int32 i = 0; i < 8; ++i)
		{
			const float A = FMath::DegreesToRadians(i * 45.f);
			AddPart(this, Ring2, EShape::Sphere, G, FVector(FMath::Cos(A) * 120.f, FMath::Sin(A) * 120.f, 0.f) * S, FVector(0.12f) * S);
		}
		break;
	}
	}

	CoreLight = AddLight(this, V, FVector(60, 0, 150) * S, G, 2500.f, 900.f * S, false);

	// Seal: a ring of glowing pillars that stays up until the boss is unlocked.
	for (int32 i = 0; i < 6; ++i)
	{
		const float A = FMath::DegreesToRadians(i * 60.f);
		const FVector P(FMath::Cos(A) * 150.f * S, FMath::Sin(A) * 150.f * S, 0.f);
		UStaticMeshComponent* Pillar = AddPart(this, V, EShape::Cylinder, FLinearColor(0.85f, 0.8f, 0.6f), P + FVector(0, 0, 150.f), FVector(0.4f, 0.4f, 3.f));
		UStaticMeshComponent* Gem = AddPart(this, V, EShape::Sphere, FLinearColor(0.6f, 0.9f, 1.f), P + FVector(0, 0, 320.f), FVector(0.45f));
		SealParts.Add(Pillar);
		SealParts.Add(Gem);
	}
	SealParts.Add(AddLight(this, V, FVector(0, 0, 400), FLinearColor(0.6f, 0.9f, 1.f), 4000.f, 3000.f));
}

void AExpBoss::RefreshSeal()
{
	const UExpGameInstance* GI = UExpGameInstance::Get(this);
	if (!GI)
	{
		return;
	}
	const bool bNowSealed = Def.bFinal ? !GI->IsFinalBossUnlocked() : !GI->IsRegionBossUnlocked(Def.Region);
	if (bNowSealed != bSealed || SealCheckTimer == 0.f)
	{
		bSealed = bNowSealed;
		for (USceneComponent* Part : SealParts)
		{
			if (Part)
			{
				Part->SetVisibility(bSealed, true);
			}
		}
	}
}

FText AExpBoss::GetSealMessage() const
{
	const UExpGameInstance* GI = UExpGameInstance::Get(this);
	if (!GI)
	{
		return FText::GetEmpty();
	}
	if (Def.bFinal)
	{
		return FText::FromString(FString::Printf(TEXT("봉인됨: 지역 수호자 %d/%d 격파 필요"), GI->RegularBossesDefeated(), ExpRegionCount));
	}
	const FExpRegionDef& R = ExpData::Region(Def.Region);
	return FText::FromString(FString::Printf(TEXT("봉인됨: %s 일지 %d/%d 기록 필요"),
		*R.Name.ToString(), GI->CountDiscovered(Def.Region, false), R.BossUnlockCount));
}

void AExpBoss::Engage(AExpCharacter* Player)
{
	bEngaged = true;
	NextAttackIn = 2.5f;
	CurrentAttack = EExpBossAttack::None;
	if (Player)
	{
		Player->SetActiveBoss(this);
		if (AExpPlayerController* PC = Cast<AExpPlayerController>(Player->GetController()))
		{
			PC->ShowBanner(Def.Name, Def.Title);
		}
	}
}

void AExpBoss::ResetFight()
{
	bEngaged = false;
	bEnraged = false;
	Health = MaxHealth;
	CurrentAttack = EExpBossAttack::None;
	SetBurrowed(false);
	GetCharacterMovement()->StopMovementImmediately();
	const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	SetActorLocation(ArenaCenter + FVector(0, 0, Half + 10.f), false, nullptr, ETeleportType::TeleportPhysics);
	if (AExpCharacter* Player = GetPlayer())
	{
		if (Player->GetActiveBoss() == this)
		{
			Player->SetActiveBoss(nullptr);
		}
	}
	SetState(EExpMonsterState::Idle);
}

void AExpBoss::SetBurrowed(bool bInBurrowed)
{
	if (bBurrowed == bInBurrowed)
	{
		return;
	}
	bBurrowed = bInBurrowed;
	if (VisualRoot)
	{
		VisualRoot->SetVisibility(!bBurrowed, true);
		if (!bBurrowed)
		{
			// Keep the seal hidden when resurfacing.
			for (USceneComponent* Part : SealParts)
			{
				if (Part)
				{
					Part->SetVisibility(bSealed, true);
				}
			}
		}
	}
	GetCapsuleComponent()->SetCollisionEnabled(bBurrowed ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(bBurrowed ? MOVE_None : MOVE_Walking);
}

void AExpBoss::TickAI(float DeltaSeconds, AExpCharacter* Player, float Distance)
{
	SealCheckTimer -= DeltaSeconds;
	if (SealCheckTimer <= 0.f)
	{
		SealCheckTimer = 1.f;
		RefreshSeal();
	}

	SpinAngle += DeltaSeconds * (bEnraged ? 110.f : 50.f);
	if (SpinRoot)
	{
		const FRotator R = SpinRoot->GetRelativeRotation();
		SpinRoot->SetRelativeRotation(FRotator(R.Pitch, SpinAngle, Def.Style == 2 ? SpinAngle : R.Roll));
	}
	if (CoreLight)
	{
		const float Pulse = 0.75f + 0.25f * FMath::Sin(SpinAngle * 0.1f);
		CoreLight->SetIntensity((bSealed ? 600.f : 2500.f) * Pulse * (bEnraged ? 2.f : 1.f) * (1.f + HitFlash));
	}

	if (bSealed)
	{
		return;
	}

	const bool bPlayerOk = Player && !Player->IsDead();

	if (!bEngaged)
	{
		if (bPlayerOk && Distance < 5000.f)
		{
			FaceTowards(Player->GetActorLocation(), DeltaSeconds, 60.f);
		}
		if (bPlayerOk && Distance < 3800.f && FVector::Dist2D(Player->GetActorLocation(), ArenaCenter) < ArenaRadius)
		{
			Engage(Player);
		}
		return;
	}

	if (!bPlayerOk || FVector::Dist2D(Player->GetActorLocation(), ArenaCenter) > ArenaRadius * 1.5f)
	{
		ResetFight();
		return;
	}

	if (!bEnraged && Health < MaxHealth * 0.5f)
	{
		bEnraged = true;
		if (AExpPlayerController* PC = Cast<AExpPlayerController>(Player->GetController()))
		{
			PC->ShowBanner(Def.Name, FText::FromString(TEXT("격노했다!")));
		}
	}

	if (CurrentAttack != EExpBossAttack::None)
	{
		TickAttack(DeltaSeconds, Player);
		return;
	}

	SetState(EExpMonsterState::Chase);
	const FVector P = Player->GetActorLocation();
	const float Comfort = GetCapsuleComponent()->GetScaledCapsuleRadius() + 350.f;
	if (FVector::Dist2D(GetActorLocation(), ArenaCenter) > ArenaRadius)
	{
		MoveTowards(ArenaCenter, 1.f);
	}
	else if (Distance > Comfort)
	{
		MoveTowards(P, 0.65f);
	}
	else
	{
		FaceTowards(P, DeltaSeconds, 160.f);
	}

	NextAttackIn -= DeltaSeconds;
	if (NextAttackIn <= 0.f)
	{
		ChooseAttack(Player, Distance);
	}
}

void AExpBoss::ChooseAttack(AExpCharacter* Player, float Distance)
{
	const float Close = GetCapsuleComponent()->GetScaledCapsuleRadius() + 700.f;
	TArray<TPair<EExpBossAttack, float>> Options;
	auto Consider = [&](uint8 Flag, EExpBossAttack Attack, float Weight)
	{
		if ((Def.Patterns & Flag) && Weight > 0.f)
		{
			Options.Add(TPair<EExpBossAttack, float>(Attack, Attack == LastAttack ? Weight * 0.3f : Weight));
		}
	};
	Consider(ExpPattern::Slam, EExpBossAttack::Slam, Distance < Close ? 3.f : 0.f);
	Consider(ExpPattern::Charge, EExpBossAttack::Charge, Distance > 1200.f ? 2.5f : 0.6f);
	Consider(ExpPattern::Volley, EExpBossAttack::Volley, Distance > 900.f ? 2.f : 0.8f);
	Consider(ExpPattern::Ring, EExpBossAttack::Ring, 2.f);
	Consider(ExpPattern::Burrow, EExpBossAttack::Burrow, Distance > 1500.f ? 2.f : 1.f);

	if (Options.Num() == 0)
	{
		NextAttackIn = 0.3f;
		return;
	}

	float Total = 0.f;
	for (const TPair<EExpBossAttack, float>& O : Options)
	{
		Total += O.Value;
	}
	float Pick = FMath::FRand() * Total;
	EExpBossAttack Chosen = Options[0].Key;
	for (const TPair<EExpBossAttack, float>& O : Options)
	{
		Pick -= O.Value;
		if (Pick <= 0.f)
		{
			Chosen = O.Key;
			break;
		}
	}

	CurrentAttack = Chosen;
	LastAttack = Chosen;
	AttackTime = 0.f;
	AttackStep = 0;
	bChargeHit = false;
	SetState(EExpMonsterState::Windup);
	GetCharacterMovement()->StopMovementImmediately();
}

void AExpBoss::TickAttack(float DeltaSeconds, AExpCharacter* Player)
{
	AttackTime += DeltaSeconds;
	const float Speed = bEnraged ? 1.3f : 1.f;
	const float T = AttackTime * Speed;
	const float S = VisualScale;
	bool bDone = false;

	switch (CurrentAttack)
	{
	case EExpBossAttack::Slam:
	{
		if (AttackStep == 0)
		{
			AExpHazard::Spawn(GetWorld(), GroundAt(GetActorLocation()), 350.f + 120.f * S, 1.f / Speed, Def.Damage * 1.3f, Def.Glow, this);
			if (bEnraged)
			{
				AExpHazard::Spawn(GetWorld(), GroundAt(Player->GetActorLocation()), 450.f, 1.2f / Speed, Def.Damage, Def.Glow, this);
			}
			AttackStep = 1;
		}
		FaceTowards(Player->GetActorLocation(), DeltaSeconds, 90.f);
		bDone = T > 1.6f;
		break;
	}
	case EExpBossAttack::Charge:
	{
		if (T < 0.8f)
		{
			FaceTowards(Player->GetActorLocation(), DeltaSeconds, 300.f);
			ChargeDir = (Player->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		}
		else if (T < 2.0f)
		{
			SetState(EExpMonsterState::Chase);
			GetCharacterMovement()->MaxWalkSpeed = MoveSpeed * 3.2f;
			AddMovementInput(ChargeDir, 1.f);
			const float HitDist = GetCapsuleComponent()->GetScaledCapsuleRadius() + 140.f;
			if (!bChargeHit && FVector::Dist2D(GetActorLocation(), Player->GetActorLocation()) < HitDist)
			{
				bChargeHit = true;
				UGameplayStatics::ApplyDamage(Player, Def.Damage * 1.2f, GetController(), this, UDamageType::StaticClass());
				Player->LaunchCharacter(ChargeDir * 1200.f + FVector(0, 0, 500.f), true, true);
			}
		}
		else
		{
			bDone = T > 2.4f;
		}
		break;
	}
	case EExpBossAttack::Volley:
	{
		FaceTowards(Player->GetActorLocation(), DeltaSeconds, 240.f);
		if (AttackStep == 0 && T > 0.6f)
		{
			FireAtPlayer(Player, bEnraged ? 9 : 5, 35.f, 1900.f, Def.Damage * 0.6f, 1.8f);
			AttackStep = 1;
		}
		if (AttackStep == 1 && bEnraged && T > 1.2f)
		{
			FireAtPlayer(Player, 7, 25.f, 2200.f, Def.Damage * 0.6f, 1.8f);
			AttackStep = 2;
		}
		bDone = T > 1.8f;
		break;
	}
	case EExpBossAttack::Ring:
	{
		if (AttackStep == 0)
		{
			const int32 Count = bEnraged ? 6 : 4;
			const FVector Center = Player->GetActorLocation();
			for (int32 i = 0; i < Count; ++i)
			{
				const FVector2D Off = i == 0 ? FVector2D::ZeroVector : FMath::RandPointInCircle(800.f);
				AExpHazard::Spawn(GetWorld(), GroundAt(Center + FVector(Off.X, Off.Y, 0.f)), 380.f,
					(1.2f + 0.15f * i) / Speed, Def.Damage, Def.Glow, this);
			}
			AttackStep = 1;
		}
		bDone = T > 1.5f;
		break;
	}
	case EExpBossAttack::Burrow:
	{
		if (AttackStep == 0)
		{
			SetBurrowed(true);
			AttackStep = 1;
		}
		if (AttackStep == 1 && T > 0.5f)
		{
			BurrowTarget = GroundAt(Player->GetActorLocation());
			AExpHazard::Spawn(GetWorld(), BurrowTarget, 500.f + 50.f * S, 1.1f / Speed, Def.Damage * 1.4f, Def.Glow, this);
			AttackStep = 2;
		}
		if (AttackStep == 2 && T > 0.5f + 1.1f)
		{
			const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			SetActorLocation(BurrowTarget + FVector(0, 0, Half + 20.f), false, nullptr, ETeleportType::TeleportPhysics);
			SetBurrowed(false);
			AttackStep = 3;
		}
		bDone = AttackStep == 3 && T > 2.3f;
		break;
	}
	default:
		bDone = true;
		break;
	}

	if (bDone)
	{
		CurrentAttack = EExpBossAttack::None;
		NextAttackIn = (bEnraged ? 1.2f : 2.1f) + FMath::FRand() * 0.8f;
		SetState(EExpMonsterState::Chase);
	}
}

float AExpBoss::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bSealed || bBurrowed || bDead)
	{
		return 0.f;
	}
	if (!bEngaged)
	{
		Engage(GetPlayer());
	}
	return Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
}

void AExpBoss::OnDeath()
{
	AExpCharacter* Player = GetPlayer();
	if (Player && Player->GetActiveBoss() == this)
	{
		Player->SetActiveBoss(nullptr);
	}

	if (UExpGameInstance* GI = UExpGameInstance::Get(this))
	{
		GI->MarkBossDefeated(Def.Id);
		GI->AddDiscovery(Def.Id);
	}

	if (Player)
	{
		if (AExpPlayerController* PC = Cast<AExpPlayerController>(Player->GetController()))
		{
			PC->OnBossDefeated(Def);
		}
	}
}
