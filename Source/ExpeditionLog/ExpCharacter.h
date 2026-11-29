#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ExpTypes.h"
#include "ExpCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class AExpDiscoverable;
class AExpCamp;
class AExpBoss;
class AExpPlayerController;

/** The explorer: third person movement, machete combat, dodge, and the journal analyser. */
UCLASS()
class EXPEDITIONLOG_API AExpCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AExpCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	// --- Actions (keyboard, gamepad and touch buttons all route here) ---
	void Attack();
	void Dodge();
	void DoJump();
	void StartSprint();
	void StopSprint();
	void ToggleSprint();
	void ActionPressed();
	void ActionReleased();
	void UseMedkit();
	void SetVirtualMove(const FVector2D& In) { VirtualMove = In; }

	// --- State management ---
	void RefreshStats(bool bRefill);
	void TeleportToGround(const FVector2D& XY, float Yaw);
	void RestoreFull();
	void Revive(const FVector2D& XY);

	// --- HUD queries ---
	float GetHealth() const { return Health; }
	float GetMaxHealth() const { return MaxHealth; }
	float GetStamina() const { return Stamina; }
	float GetMaxStamina() const { return MaxStamina; }
	float GetScanProgress() const { return ScanProgress; }
	bool IsScanning() const { return bActionHeld && ScanTarget.IsValid() && ScanProgress > 0.f; }
	AExpDiscoverable* GetScanTarget() const { return ScanTarget.Get(); }
	AExpCamp* GetNearbyCamp() const { return NearbyCamp.Get(); }
	AExpBoss* GetActiveBoss() const { return ActiveBoss.Get(); }
	void SetActiveBoss(AExpBoss* Boss) { ActiveBoss = Boss; }
	const FText& GetContextPrompt() const { return ContextPrompt; }
	float GetSignalDistance() const { return SignalDistance; }
	EExpRegion GetCurrentRegion() const { return CurrentRegion; }
	bool IsDead() const { return bDead; }
	bool IsSprinting() const { return bSprinting; }
	bool IsInvulnerable() const { return InvulnerableTime > 0.f; }
	float GetHurtFlash() const { return HurtFlash; }
	bool IsReady() const { return bGrounded; }

protected:
	void BuildVisual();
	void UpdateMovement(float DeltaSeconds);
	void UpdateStamina(float DeltaSeconds);
	void UpdateProximity();
	void UpdateScanning(float DeltaSeconds);
	void UpdateRegion();
	void UpdateSafety(float DeltaSeconds);
	void AnimateBody(float DeltaSeconds);
	bool TryGround();
	void Die();
	bool IsGameplayBlocked() const;
	AExpPlayerController* GetExpController() const;

	void OnMoveForward(float Value) { KeyboardMove.Y = Value; }
	void OnMoveRight(float Value) { KeyboardMove.X = Value; }
	void OnTurn(float Value);
	void OnLookUp(float Value);
	void OnTurnRate(float Value);
	void OnLookUpRate(float Value);

	UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> FollowCamera;
	UPROPERTY() TObjectPtr<UPointLightComponent> Lantern;
	UPROPERTY() TObjectPtr<USceneComponent> VisualRoot;
	UPROPERTY() TObjectPtr<USceneComponent> LeftLeg;
	UPROPERTY() TObjectPtr<USceneComponent> RightLeg;
	UPROPERTY() TObjectPtr<USceneComponent> LeftArm;
	UPROPERTY() TObjectPtr<USceneComponent> RightArm;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> SlashFx;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ScannerBeam;

	// Stats
	float Health = 100.f;
	float MaxHealth = 100.f;
	float Stamina = 100.f;
	float MaxStamina = 100.f;
	float AttackDamage = 20.f;
	float ScanSpeed = 1.f;

	// Input
	FVector2D KeyboardMove = FVector2D::ZeroVector;
	FVector2D VirtualMove = FVector2D::ZeroVector;
	bool bActionHeld = false;

	// Combat
	float AttackCooldown = 0.f;
	float AttackAnim = 0.f;
	int32 ComboIndex = 0;
	float ComboResetTime = 0.f;
	float InvulnerableTime = 0.f;
	float DodgeTime = 0.f;
	float StaminaRegenDelay = 0.f;
	float LastDamageTime = -100.f;
	float HurtFlash = 0.f;
	bool bSprinting = false;
	bool bDead = false;
	float DeathTimer = 0.f;

	// Exploration
	TWeakObjectPtr<AExpDiscoverable> ScanTarget;
	TWeakObjectPtr<AExpCamp> NearbyCamp;
	TWeakObjectPtr<AExpBoss> ActiveBoss;
	float ScanProgress = 0.f;
	float ProximityTimer = 0.f;
	float SignalDistance = -1.f;
	FText ContextPrompt;
	FText LastBlockedReason;
	EExpRegion CurrentRegion = EExpRegion::Shore;
	bool bRegionKnown = false;
	FVector LastSafeLocation = FVector::ZeroVector;
	float SafeTimer = 0.f;
	bool bGrounded = false;
	float AnimPhase = 0.f;
};
