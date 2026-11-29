#include "ExpCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "ExpBoss.h"
#include "ExpCamp.h"
#include "ExpDiscoverable.h"
#include "ExpEnvironment.h"
#include "ExpGameInstance.h"
#include "ExpGameMode.h"
#include "ExpMonster.h"
#include "ExpPlayerController.h"
#include "ExpShapes.h"
#include "ExpWorld.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"

using namespace ExpShapes;

namespace
{
	FText Txt(const FString& S) { return FText::FromString(S); }
}

AExpCharacter::AExpCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(35.f, 90.f);

	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 640.f, 0.f);
	Move->MaxWalkSpeed = 520.f;
	Move->JumpZVelocity = 650.f;
	Move->AirControl = 0.35f;
	Move->SetWalkableFloorAngle(52.f);
	Move->MaxStepHeight = 60.f;
	Move->BrakingDecelerationWalking = 1800.f;
	Move->GravityScale = 1.4f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 520.f;
	CameraBoom->SocketOffset = FVector(0.f, 55.f, 70.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.f;
	CameraBoom->ProbeSize = 15.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->SetFieldOfView(80.f);

	GetMesh()->SetVisibility(false);
	GetMesh()->SetComponentTickEnabled(false);
}

void AExpCharacter::BeginPlay()
{
	Super::BeginPlay();
	BuildVisual();
	RefreshStats(true);
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	bGrounded = false;
}

void AExpCharacter::BuildVisual()
{
	const FLinearColor Jacket(0.45f, 0.38f, 0.22f);
	const FLinearColor Pants(0.25f, 0.27f, 0.3f);
	const FLinearColor Skin(0.85f, 0.64f, 0.5f);
	const FLinearColor Leather(0.32f, 0.2f, 0.1f);
	const FLinearColor Pack(0.18f, 0.28f, 0.16f);
	const FLinearColor Steel(0.7f, 0.72f, 0.75f);
	const FLinearColor ScreenGlow(0.3f, 0.9f, 1.f);

	VisualRoot = AddPivot(this, GetCapsuleComponent(), FVector(0.f, 0.f, -90.f));
	USceneComponent* V = VisualRoot;

	AddPart(this, V, EShape::Cylinder, Jacket, FVector(0, 0, 118), FVector(0.42f, 0.32f, 0.55f));
	AddPart(this, V, EShape::Cylinder, Leather, FVector(0, 0, 92), FVector(0.44f, 0.34f, 0.06f));
	AddPart(this, V, EShape::Cube, Jacket * 0.8f, FVector(15, 0, 135), FVector(0.1f, 0.3f, 0.25f));
	AddPart(this, V, EShape::Sphere, Skin, FVector(0, 0, 165), FVector(0.3f));
	AddPart(this, V, EShape::Cylinder, Leather, FVector(0, 0, 180), FVector(0.52f, 0.52f, 0.03f));
	AddPart(this, V, EShape::Cylinder, Leather, FVector(0, 0, 189), FVector(0.3f, 0.3f, 0.16f));
	AddPart(this, V, EShape::Cube, Pack, FVector(-25, 0, 122), FVector(0.3f, 0.4f, 0.48f));
	AddPart(this, V, EShape::Cylinder, FLinearColor(0.5f, 0.15f, 0.1f), FVector(-28, 0, 152), FVector(0.12f, 0.12f, 0.45f), FRotator(0, 0, 90));

	LeftLeg = AddPivot(this, V, FVector(0, -11, 88));
	RightLeg = AddPivot(this, V, FVector(0, 11, 88));
	for (USceneComponent* Leg : { LeftLeg.Get(), RightLeg.Get() })
	{
		AddPart(this, Leg, EShape::Cylinder, Pants, FVector(0, 0, -40), FVector(0.15f, 0.15f, 0.8f));
		AddPart(this, Leg, EShape::Cube, Leather, FVector(6, 0, -84), FVector(0.28f, 0.14f, 0.12f));
	}

	LeftArm = AddPivot(this, V, FVector(0, -26, 140));
	RightArm = AddPivot(this, V, FVector(0, 26, 140));
	for (USceneComponent* Arm : { LeftArm.Get(), RightArm.Get() })
	{
		AddPart(this, Arm, EShape::Cylinder, Jacket, FVector(0, 0, -27), FVector(0.11f, 0.11f, 0.55f));
		AddPart(this, Arm, EShape::Sphere, Skin, FVector(0, 0, -56), FVector(0.12f));
	}
	// Machete in the right hand.
	AddPart(this, RightArm, EShape::Cube, Leather, FVector(6, 0, -58), FVector(0.16f, 0.05f, 0.05f));
	AddPart(this, RightArm, EShape::Cube, Steel, FVector(45, 0, -58), FVector(0.65f, 0.025f, 0.1f));
	// Analyser in the left hand.
	AddPart(this, LeftArm, EShape::Cube, FLinearColor(0.15f, 0.15f, 0.17f), FVector(8, 0, -60), FVector(0.16f, 0.1f, 0.08f));
	AddPart(this, LeftArm, EShape::Cube, ScreenGlow, FVector(8, 0, -55), FVector(0.12f, 0.07f, 0.02f));

	SlashFx = AddPart(this, V, EShape::Sphere, FLinearColor(0.9f, 0.95f, 1.f), FVector(110, 0, 120), FVector(2.4f, 2.4f, 0.03f), FRotator(0, 0, 10));
	SlashFx->SetVisibility(false);
	SlashFx->SetCastShadow(false);

	ScannerBeam = AddPart(this, V, EShape::Cylinder, ScreenGlow, FVector::ZeroVector, FVector(0.03f, 0.03f, 1.f));
	ScannerBeam->SetVisibility(false);
	ScannerBeam->SetCastShadow(false);
	ScannerBeam->SetUsingAbsoluteLocation(true);
	ScannerBeam->SetUsingAbsoluteRotation(true);
	ScannerBeam->SetUsingAbsoluteScale(true);

	Lantern = AddLight(this, V, FVector(-20, 22, 125), FLinearColor(1.f, 0.75f, 0.45f), 0.f, 1800.f, true);
}

void AExpCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AExpCharacter::OnMoveForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AExpCharacter::OnMoveRight);
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AExpCharacter::OnTurn);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AExpCharacter::OnLookUp);
	PlayerInputComponent->BindAxis(TEXT("TurnRate"), this, &AExpCharacter::OnTurnRate);
	PlayerInputComponent->BindAxis(TEXT("LookUpRate"), this, &AExpCharacter::OnLookUpRate);

	PlayerInputComponent->BindAction(TEXT("Attack"), IE_Pressed, this, &AExpCharacter::Attack);
	PlayerInputComponent->BindAction(TEXT("Dodge"), IE_Pressed, this, &AExpCharacter::Dodge);
	PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &AExpCharacter::DoJump);
	PlayerInputComponent->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &AExpCharacter::StartSprint);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &AExpCharacter::StopSprint);
	PlayerInputComponent->BindAction(TEXT("Action"), IE_Pressed, this, &AExpCharacter::ActionPressed);
	PlayerInputComponent->BindAction(TEXT("Action"), IE_Released, this, &AExpCharacter::ActionReleased);
	PlayerInputComponent->BindAction(TEXT("Medkit"), IE_Pressed, this, &AExpCharacter::UseMedkit);
}

AExpPlayerController* AExpCharacter::GetExpController() const
{
	return Cast<AExpPlayerController>(GetController());
}

bool AExpCharacter::IsGameplayBlocked() const
{
	const AExpPlayerController* PC = GetExpController();
	return !PC || PC->IsGameplayBlocked();
}

void AExpCharacter::OnTurn(float Value)
{
	if (!IsGameplayBlocked() && Value != 0.f)
	{
		AddControllerYawInput(Value);
	}
}

void AExpCharacter::OnLookUp(float Value)
{
	if (!IsGameplayBlocked() && Value != 0.f)
	{
		AddControllerPitchInput(Value);
	}
}

void AExpCharacter::OnTurnRate(float Value)
{
	OnTurn(Value * 140.f * GetWorld()->GetDeltaSeconds());
}

void AExpCharacter::OnLookUpRate(float Value)
{
	OnLookUp(Value * 100.f * GetWorld()->GetDeltaSeconds());
}

// ------------------------------------------------------------------------------------------------
// Stats / state
// ------------------------------------------------------------------------------------------------

void AExpCharacter::RefreshStats(bool bRefill)
{
	if (const UExpGameInstance* GI = UExpGameInstance::Get(this))
	{
		MaxHealth = GI->GetMaxHealth();
		MaxStamina = GI->GetMaxStamina();
		AttackDamage = GI->GetDamage();
		ScanSpeed = GI->GetScanSpeed();
	}
	if (bRefill)
	{
		Health = MaxHealth;
		Stamina = MaxStamina;
	}
	Health = FMath::Min(Health, MaxHealth);
	Stamina = FMath::Min(Stamina, MaxStamina);
}

void AExpCharacter::RestoreFull()
{
	RefreshStats(true);
	HurtFlash = 0.f;
}

void AExpCharacter::TeleportToGround(const FVector2D& XY, float Yaw)
{
	const float Z = ExpWorld::IsInitialized() ? ExpWorld::GetMeshHeight(XY.X, XY.Y) + 200.f : 5000.f;
	const FVector Loc(XY.X, XY.Y, Z);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	SetActorLocationAndRotation(Loc, FRotator(0.f, Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
	if (AController* C = GetController())
	{
		C->SetControlRotation(FRotator(-12.f, Yaw, 0.f));
	}
	LastSafeLocation = Loc;
	bGrounded = false;
	bActionHeld = false;
	ScanProgress = 0.f;
}

void AExpCharacter::Revive(const FVector2D& XY)
{
	bDead = false;
	DeathTimer = 0.f;
	ActiveBoss = nullptr;
	if (VisualRoot)
	{
		VisualRoot->SetRelativeRotation(FRotator::ZeroRotator);
	}
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	RestoreFull();
	InvulnerableTime = 2.f;
	TeleportToGround(XY, GetActorRotation().Yaw);
}

bool AExpCharacter::TryGround()
{
	const FVector Loc = GetActorLocation();
	if (!ExpWorld::IsInitialized())
	{
		return false;
	}
	const float GroundZ = ExpWorld::GetMeshHeight(Loc.X, Loc.Y);
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ExpPlayerGround), false, this);
	const FVector Start(Loc.X, Loc.Y, GroundZ + 3000.f);
	const FVector End(Loc.X, Loc.Y, GroundZ - 3000.f);
	if (GetWorld()->LineTraceSingleByObjectType(Hit, Start, End, FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		SetActorLocation(Hit.Location + FVector(0.f, 0.f, Half + 5.f), false, nullptr, ETeleportType::TeleportPhysics);
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		LastSafeLocation = GetActorLocation();
		bGrounded = true;
		return true;
	}
	return false;
}

// ------------------------------------------------------------------------------------------------
// Tick
// ------------------------------------------------------------------------------------------------

void AExpCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AttackCooldown = FMath::Max(0.f, AttackCooldown - DeltaSeconds);
	AttackAnim = FMath::Max(0.f, AttackAnim - DeltaSeconds);
	InvulnerableTime = FMath::Max(0.f, InvulnerableTime - DeltaSeconds);
	DodgeTime = FMath::Max(0.f, DodgeTime - DeltaSeconds);
	StaminaRegenDelay = FMath::Max(0.f, StaminaRegenDelay - DeltaSeconds);
	HurtFlash = FMath::Max(0.f, HurtFlash - DeltaSeconds * 1.5f);

	if (!bGrounded && !TryGround())
	{
		return;
	}

	if (bDead)
	{
		DeathTimer += DeltaSeconds;
		if (VisualRoot)
		{
			VisualRoot->SetRelativeRotation(FRotator(0.f, 0.f, FMath::Min(DeathTimer * 200.f, 85.f)));
		}
		if (DeathTimer > 3.5f)
		{
			if (AExpPlayerController* PC = GetExpController())
			{
				PC->RespawnPlayer();
			}
		}
		return;
	}

	UpdateMovement(DeltaSeconds);
	UpdateStamina(DeltaSeconds);

	ProximityTimer -= DeltaSeconds;
	if (ProximityTimer <= 0.f)
	{
		ProximityTimer = 0.15f;
		UpdateProximity();
		UpdateRegion();
	}

	UpdateScanning(DeltaSeconds);
	UpdateSafety(DeltaSeconds);
	AnimateBody(DeltaSeconds);

	if (Lantern)
	{
		const AExpGameMode* GM = AExpGameMode::Get(this);
		const AExpEnvironment* Env = GM ? GM->GetEnvironment() : nullptr;
		const float Target = (Env && Env->IsNight()) ? 900.f : 0.f;
		Lantern->SetIntensity(FMath::FInterpTo(Lantern->Intensity, Target, DeltaSeconds, 2.f));
	}
}

void AExpCharacter::UpdateMovement(float DeltaSeconds)
{
	FVector2D In = KeyboardMove + VirtualMove;
	if (In.SizeSquared() > 1.f)
	{
		In.Normalize();
	}
	if (IsGameplayBlocked() || !Controller)
	{
		In = FVector2D::ZeroVector;
	}

	if (Controller && !In.IsNearlyZero())
	{
		const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
		const FVector Fwd = FRotationMatrix(Yaw).GetUnitAxis(EAxis::X);
		const FVector Right = FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y);
		AddMovementInput(Fwd, In.Y);
		AddMovementInput(Right, In.X);
	}

	float Speed = bSprinting ? 900.f : 520.f;
	if (IsScanning())
	{
		Speed *= 0.4f;
	}
	GetCharacterMovement()->MaxWalkSpeed = Speed;
}

void AExpCharacter::UpdateStamina(float DeltaSeconds)
{
	const bool bMoving = GetVelocity().Size2D() > 50.f;
	if (bSprinting && bMoving)
	{
		Stamina -= 14.f * DeltaSeconds;
		StaminaRegenDelay = 0.5f;
		if (Stamina <= 0.f)
		{
			Stamina = 0.f;
			bSprinting = false;
		}
	}
	else if (StaminaRegenDelay <= 0.f)
	{
		Stamina = FMath::Min(MaxStamina, Stamina + 28.f * DeltaSeconds);
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastDamageTime > 8.f && Health < MaxHealth)
	{
		Health = FMath::Min(MaxHealth, Health + 1.5f * DeltaSeconds);
	}
}

// ------------------------------------------------------------------------------------------------
// Exploration
// ------------------------------------------------------------------------------------------------

void AExpCharacter::UpdateProximity()
{
	AExpGameMode* GM = AExpGameMode::Get(this);
	UExpGameInstance* GI = UExpGameInstance::Get(this);
	AExpPlayerController* PC = GetExpController();
	if (!GM || !GI)
	{
		return;
	}
	const FVector Loc = GetActorLocation();

	// Scan target and signal.
	AExpDiscoverable* Best = nullptr;
	float BestDist = TNumericLimits<float>::Max();
	float NearestSignal = TNumericLimits<float>::Max();
	for (const TWeakObjectPtr<AExpDiscoverable>& Weak : GM->GetDiscoverables())
	{
		AExpDiscoverable* D = Weak.Get();
		if (!D || D->IsDiscovered())
		{
			continue;
		}
		const float Dist = FVector::Dist(Loc, D->GetActorLocation());
		NearestSignal = FMath::Min(NearestSignal, Dist);
		if (Dist < D->GetScanRange() && Dist < BestDist)
		{
			Best = D;
			BestDist = Dist;
		}
	}
	if (ScanTarget.Get() != Best)
	{
		ScanProgress = 0.f;
	}
	ScanTarget = Best;
	SignalDistance = NearestSignal < 25000.f ? NearestSignal : -1.f;

	// Camps.
	AExpCamp* Camp = nullptr;
	for (const TWeakObjectPtr<AExpCamp>& Weak : GM->GetCamps())
	{
		AExpCamp* C = Weak.Get();
		if (C && FVector::Dist2D(Loc, C->GetActorLocation()) < C->GetInteractRange())
		{
			Camp = C;
			break;
		}
	}
	NearbyCamp = Camp;
	if (Camp && !GI->IsCampActivated(Camp->GetCampId()))
	{
		GI->ActivateCamp(Camp->GetCampId());
		GI->Progress.LastCamp = Camp->GetCampId();
		if (PC)
		{
			PC->ShowToast(Txt(FString::Printf(TEXT("야영지 발견: %s  (휴식 · 보고 · 빠른 이동 가능)"), *Camp->GetCampName().ToString())), FLinearColor(1.f, 0.85f, 0.4f));
		}
		GM->SaveNow();
	}

	// Sealed bosses nearby.
	FText BossMessage;
	for (TActorIterator<AExpBoss> It(GetWorld()); It; ++It)
	{
		AExpBoss* Boss = *It;
		if (Boss && Boss->IsSealed() && FVector::Dist2D(Loc, Boss->GetActorLocation()) < 4000.f)
		{
			BossMessage = FText::FromString(Boss->GetDisplayName().ToString() + TEXT(" — ") + Boss->GetSealMessage().ToString());
			break;
		}
	}

	// Context prompt shown above the action buttons.
	if (Best)
	{
		const FExpJournalDef& Def = Best->GetDef();
		FString Prompt = FString::Printf(TEXT("미확인 %s 발견 — [분석] 버튼을 길게 눌러 기록"), *ExpData::CategoryName(Def.Category).ToString());
		FText Reason;
		if (!AExpGameMode::CanScan(Def, this, Reason))
		{
			Prompt += TEXT("\n") + Reason.ToString();
		}
		ContextPrompt = Txt(Prompt);
	}
	else if (Camp)
	{
		ContextPrompt = Txt(FString::Printf(TEXT("%s — [분석] 버튼: 휴식 · 보고서 제출 · 강화 · 이동"), *Camp->GetCampName().ToString()));
	}
	else if (!BossMessage.IsEmpty())
	{
		ContextPrompt = BossMessage;
	}
	else
	{
		ContextPrompt = FText::GetEmpty();
	}
}

void AExpCharacter::UpdateRegion()
{
	if (!ExpWorld::IsInitialized())
	{
		return;
	}
	const FVector Loc = GetActorLocation();
	float W[ExpRegionCount];
	ExpWorld::GetRegionWeights(Loc.X, Loc.Y, W);
	int32 BestIndex = 0;
	for (int32 i = 1; i < ExpRegionCount; ++i)
	{
		if (W[i] > W[BestIndex])
		{
			BestIndex = i;
		}
	}
	const EExpRegion NewRegion = (EExpRegion)BestIndex;
	if (bRegionKnown && (NewRegion == CurrentRegion || W[BestIndex] < 0.62f))
	{
		return;
	}

	const bool bAnnounce = bRegionKnown;
	CurrentRegion = NewRegion;
	bRegionKnown = true;

	AExpGameMode* GM = AExpGameMode::Get(this);
	if (AExpEnvironment* Env = GM ? GM->GetEnvironment() : nullptr)
	{
		Env->SetRegionMood(NewRegion);
	}
	if (bAnnounce)
	{
		if (AExpPlayerController* PC = GetExpController())
		{
			const FExpRegionDef& R = ExpData::Region(NewRegion);
			PC->ShowBanner(R.Name, R.Subtitle);
		}
	}
}

void AExpCharacter::UpdateScanning(float DeltaSeconds)
{
	AExpDiscoverable* Target = ScanTarget.Get();
	const bool bActive = bActionHeld && Target && !IsGameplayBlocked();

	if (!bActive)
	{
		ScanProgress = FMath::Max(0.f, ScanProgress - DeltaSeconds * 2.f);
		if (ScannerBeam)
		{
			ScannerBeam->SetVisibility(false);
		}
		return;
	}

	AExpPlayerController* PC = GetExpController();
	const FExpJournalDef& Def = Target->GetDef();
	FText Reason;
	if (Target->IsDiscovered() || !AExpGameMode::CanScan(Def, this, Reason))
	{
		if (!Reason.IsEmpty() && PC)
		{
			PC->ShowToast(Reason, FLinearColor(1.f, 0.6f, 0.3f));
		}
		bActionHeld = false;
		ScanProgress = 0.f;
		return;
	}

	// Face the target while analysing.
	FRotator Face = (Target->GetActorLocation() - GetActorLocation()).Rotation();
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.f, Face.Yaw, 0.f), DeltaSeconds, 8.f));

	ScanProgress += DeltaSeconds * ScanSpeed / FMath::Max(0.5f, Def.ScanTime);

	if (ScannerBeam)
	{
		const FVector From = GetActorLocation() + GetActorForwardVector() * 25.f + FVector(0.f, 0.f, 40.f);
		const FVector To = Target->GetActorLocation() + FVector(0.f, 0.f, 80.f);
		const FVector Dir = (To - From);
		const float Len = Dir.Size();
		ScannerBeam->SetVisibility(true);
		ScannerBeam->SetWorldLocationAndRotation((From + To) * 0.5f, FRotationMatrix::MakeFromZ(Dir.GetSafeNormal()).Rotator());
		const float Pulse = 0.025f + 0.01f * FMath::Sin(GetWorld()->GetTimeSeconds() * 20.f);
		ScannerBeam->SetWorldScale3D(FVector(Pulse, Pulse, Len / 100.f));
	}

	if (ScanProgress >= 1.f)
	{
		ScanProgress = 0.f;
		bActionHeld = false;
		if (ScannerBeam)
		{
			ScannerBeam->SetVisibility(false);
		}
		UExpGameInstance* GI = UExpGameInstance::Get(this);
		if (GI && GI->AddDiscovery(Def.Id))
		{
			Target->OnRecorded();
			if (PC)
			{
				PC->NotifyDiscovery(Def);
			}
		}
	}
}

void AExpCharacter::UpdateSafety(float DeltaSeconds)
{
	const FVector Loc = GetActorLocation();
	const bool bOnGround = GetCharacterMovement()->IsMovingOnGround();

	if (bOnGround && Loc.Z > ExpWorld::SeaLevel + 150.f)
	{
		SafeTimer += DeltaSeconds;
		if (SafeTimer > 1.f)
		{
			SafeTimer = 0.f;
			LastSafeLocation = Loc;
		}
	}

	const bool bTooDeep = Loc.Z < ExpWorld::SeaLevel - 60.f;
	const bool bOutside = FMath::Abs(Loc.X) > ExpWorld::HalfSize * 0.93f || FMath::Abs(Loc.Y) > ExpWorld::HalfSize * 0.93f;
	if (bTooDeep || bOutside)
	{
		GetCharacterMovement()->StopMovementImmediately();
		SetActorLocation(LastSafeLocation + FVector(0.f, 0.f, 50.f), false, nullptr, ETeleportType::TeleportPhysics);
		if (AExpPlayerController* PC = GetExpController())
		{
			PC->ShowToast(Txt(TEXT("물살이 너무 거셉니다. 안전한 곳으로 돌아왔습니다.")), FLinearColor(0.6f, 0.8f, 1.f));
		}
	}
}

// ------------------------------------------------------------------------------------------------
// Actions
// ------------------------------------------------------------------------------------------------

void AExpCharacter::Attack()
{
	if (IsGameplayBlocked() || bDead || !bGrounded || AttackCooldown > 0.f || DodgeTime > 0.f || Stamina < 6.f)
	{
		return;
	}
	Stamina -= 6.f;
	StaminaRegenDelay = 0.6f;

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now > ComboResetTime)
	{
		ComboIndex = 0;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ExpAttack), false, this);
	TArray<FOverlapResult> Overlaps;

	// Aim assist: turn toward the nearest enemy close by.
	GetWorld()->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(700.f), Params);
	AExpMonster* Nearest = nullptr;
	float NearestDist = TNumericLimits<float>::Max();
	for (const FOverlapResult& O : Overlaps)
	{
		AExpMonster* M = Cast<AExpMonster>(O.GetActor());
		if (M && M->CanBeTargeted())
		{
			const float D = FVector::Dist2D(M->GetActorLocation(), GetActorLocation());
			if (D < NearestDist)
			{
				NearestDist = D;
				Nearest = M;
			}
		}
	}
	if (Nearest)
	{
		const FRotator Face = (Nearest->GetActorLocation() - GetActorLocation()).Rotation();
		SetActorRotation(FRotator(0.f, Face.Yaw, 0.f));
	}

	// Hit everything in a sphere in front of the explorer.
	Overlaps.Reset();
	const FVector Center = GetActorLocation() + GetActorForwardVector() * 140.f;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(190.f), Params);

	const float Damage = AttackDamage * (ComboIndex == 2 ? 1.6f : 1.f);
	TSet<AActor*> Hit;
	for (const FOverlapResult& O : Overlaps)
	{
		AExpMonster* M = Cast<AExpMonster>(O.GetActor());
		if (M && M->CanBeTargeted() && !Hit.Contains(M))
		{
			Hit.Add(M);
			UGameplayStatics::ApplyDamage(M, Damage, GetController(), this, UDamageType::StaticClass());
		}
	}

	if (GetCharacterMovement()->IsMovingOnGround())
	{
		LaunchCharacter(GetActorForwardVector() * 260.f, false, false);
	}

	AttackAnim = 0.28f;
	AttackCooldown = ComboIndex == 2 ? 0.55f : 0.32f;
	if (SlashFx)
	{
		SlashFx->SetRelativeRotation(FRotator(0.f, 0.f, ComboIndex == 1 ? -15.f : (ComboIndex == 2 ? 60.f : 15.f)));
	}
	ComboIndex = (ComboIndex + 1) % 3;
	ComboResetTime = Now + 0.9f;
}

void AExpCharacter::Dodge()
{
	if (IsGameplayBlocked() || bDead || !bGrounded || DodgeTime > 0.f || Stamina < 20.f || !GetCharacterMovement()->IsMovingOnGround())
	{
		return;
	}
	Stamina -= 20.f;
	StaminaRegenDelay = 0.8f;

	FVector Dir = GetActorForwardVector();
	FVector2D In = KeyboardMove + VirtualMove;
	if (Controller && !In.IsNearlyZero())
	{
		const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
		Dir = FRotationMatrix(Yaw).GetUnitAxis(EAxis::X) * In.Y + FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y) * In.X;
		Dir = Dir.GetSafeNormal2D();
	}
	SetActorRotation(FRotator(0.f, Dir.Rotation().Yaw, 0.f));
	LaunchCharacter(Dir * 1500.f + FVector(0.f, 0.f, 120.f), true, true);
	InvulnerableTime = 0.4f;
	DodgeTime = 0.45f;
	bActionHeld = false;
}

void AExpCharacter::DoJump()
{
	if (!IsGameplayBlocked() && !bDead && bGrounded)
	{
		Jump();
	}
}

void AExpCharacter::StartSprint()
{
	if (!bDead && Stamina > 10.f)
	{
		bSprinting = true;
	}
}

void AExpCharacter::StopSprint()
{
	bSprinting = false;
}

void AExpCharacter::ToggleSprint()
{
	if (bSprinting)
	{
		StopSprint();
	}
	else
	{
		StartSprint();
	}
}

void AExpCharacter::ActionPressed()
{
	if (IsGameplayBlocked() || bDead || !bGrounded)
	{
		return;
	}
	UpdateProximity();
	AExpPlayerController* PC = GetExpController();

	if (AExpDiscoverable* Target = ScanTarget.Get())
	{
		FText Reason;
		if (!AExpGameMode::CanScan(Target->GetDef(), this, Reason))
		{
			if (PC)
			{
				PC->ShowToast(Reason, FLinearColor(1.f, 0.6f, 0.3f));
			}
			return;
		}
		bActionHeld = true;
		return;
	}
	if (AExpCamp* Camp = NearbyCamp.Get())
	{
		if (PC)
		{
			PC->OpenCampMenu(Camp);
		}
		return;
	}
	if (PC)
	{
		PC->ShowToast(Txt(TEXT("주변에 분석할 대상이 없습니다. 탐지 신호를 따라가 보세요.")), FLinearColor(0.75f, 0.75f, 0.75f), 2.f);
	}
}

void AExpCharacter::ActionReleased()
{
	bActionHeld = false;
}

void AExpCharacter::UseMedkit()
{
	UExpGameInstance* GI = UExpGameInstance::Get(this);
	AExpPlayerController* PC = GetExpController();
	if (!GI || bDead || IsGameplayBlocked())
	{
		return;
	}
	if (GI->Progress.Medkits <= 0)
	{
		if (PC)
		{
			PC->ShowToast(Txt(TEXT("응급 키트가 없습니다. 야영지에서 보충하세요.")), FLinearColor(1.f, 0.5f, 0.4f));
		}
		return;
	}
	if (Health >= MaxHealth)
	{
		return;
	}
	--GI->Progress.Medkits;
	Health = FMath::Min(MaxHealth, Health + MaxHealth * 0.5f);
	if (PC)
	{
		PC->ShowToast(Txt(FString::Printf(TEXT("응급 키트 사용 (남은 수량 %d)"), GI->Progress.Medkits)), FLinearColor(0.5f, 1.f, 0.6f));
	}
}

// ------------------------------------------------------------------------------------------------
// Damage
// ------------------------------------------------------------------------------------------------

float AExpCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead || IsInvulnerable() || IsGameplayBlocked() || DamageAmount <= 0.f)
	{
		return 0.f;
	}
	Health -= DamageAmount;
	HurtFlash = 1.f;
	LastDamageTime = GetWorld()->GetTimeSeconds();
	InvulnerableTime = 0.25f;
	bActionHeld = false;
	ScanProgress = 0.f;

	if (Health <= 0.f)
	{
		Health = 0.f;
		Die();
	}
	return DamageAmount;
}

void AExpCharacter::Die()
{
	bDead = true;
	DeathTimer = 0.f;
	bSprinting = false;
	GetCharacterMovement()->StopMovementImmediately();
	if (UExpGameInstance* GI = UExpGameInstance::Get(this))
	{
		++GI->Progress.Deaths;
	}
	if (AExpPlayerController* PC = GetExpController())
	{
		PC->OnPlayerDied();
	}
}

// ------------------------------------------------------------------------------------------------
// Procedural animation
// ------------------------------------------------------------------------------------------------

void AExpCharacter::AnimateBody(float DeltaSeconds)
{
	const float Speed = GetVelocity().Size2D();
	const bool bAir = !GetCharacterMovement()->IsMovingOnGround();
	AnimPhase += DeltaSeconds * Speed / 70.f;
	const float Swing = FMath::Clamp(Speed / 500.f, 0.f, 1.2f) * 35.f;
	const float S = FMath::Sin(AnimPhase);

	if (LeftLeg && RightLeg)
	{
		const float LegA = bAir ? 25.f : S * Swing;
		const float LegB = bAir ? -10.f : -S * Swing;
		LeftLeg->SetRelativeRotation(FRotator(LegA, 0.f, 0.f));
		RightLeg->SetRelativeRotation(FRotator(LegB, 0.f, 0.f));
	}
	if (LeftArm)
	{
		const float Pitch = IsScanning() ? 75.f : -S * Swing * 0.8f;
		LeftArm->SetRelativeRotation(FRotator(Pitch, 0.f, 0.f));
	}
	if (RightArm)
	{
		if (AttackAnim > 0.f)
		{
			const float T = 1.f - AttackAnim / 0.28f;
			const int32 Swung = (ComboIndex + 2) % 3; // the combo step that was just performed
			if (Swung == 1)
			{
				RightArm->SetRelativeRotation(FRotator(90.f, FMath::Lerp(80.f, -80.f, T), 0.f));
			}
			else
			{
				RightArm->SetRelativeRotation(FRotator(FMath::Lerp(160.f, -10.f, T), 0.f, 0.f));
			}
		}
		else
		{
			RightArm->SetRelativeRotation(FRotator(S * Swing * 0.8f, 0.f, 0.f));
		}
	}
	if (SlashFx)
	{
		SlashFx->SetVisibility(AttackAnim > 0.12f);
	}
	if (VisualRoot)
	{
		const float Bob = bAir ? 0.f : FMath::Abs(S) * 3.f * FMath::Min(Speed / 300.f, 1.f);
		VisualRoot->SetRelativeLocation(FVector(0.f, 0.f, -90.f + Bob));
		const float Squash = DodgeTime > 0.f ? 0.65f : 1.f;
		VisualRoot->SetRelativeScale3D(FVector(1.f, 1.f, Squash));
	}
}
