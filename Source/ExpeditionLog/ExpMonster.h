#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ExpTypes.h"
#include "ExpMonster.generated.h"

class AExpCharacter;
class AExpWorldGenerator;
class UPointLightComponent;

UENUM()
enum class EExpMonsterState : uint8
{
	Dormant,
	Idle,
	Wander,
	Chase,
	Windup,
	Recover,
	Return,
	Dying
};

/** Wildlife enemy driven by a lightweight state machine (no behavior tree assets needed). */
UCLASS()
class EXPEDITIONLOG_API AExpMonster : public ACharacter
{
	GENERATED_BODY()

public:
	AExpMonster();

	void InitMonster(const FExpMonsterDef& Def, EExpRegion InRegion, int32 InSpawnIndex, AExpWorldGenerator* InGenerator);

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	bool IsDead() const { return bDead; }
	float GetHealthPct() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }
	const FText& GetDisplayName() const { return DisplayName; }
	virtual bool CanBeTargeted() const { return !bDead; }

protected:
	virtual void BuildVisual();
	virtual void TickAI(float DeltaSeconds, AExpCharacter* Player, float Distance);
	virtual void OnDeath();
	virtual float GetActivationDistance() const { return 12000.f; }
	virtual void OnHit(float Amount) {}

	void SetState(EExpMonsterState NewState);
	void MoveTowards(const FVector& Target, float SpeedScale);
	void FaceTowards(const FVector& Target, float DeltaSeconds, float DegPerSec);
	void MeleeStrike(AExpCharacter* Player, float Range, float Amount);
	void FireAtPlayer(AExpCharacter* Player, int32 Count, float Spread, float Speed, float Amount, float Size);
	bool TryGround();
	void UpdateDormancy(float Distance);
	void AnimateVisual(float DeltaSeconds);
	AExpCharacter* GetPlayer() const;
	bool IsNightTime() const;

	// Definition data
	FText DisplayName;
	FLinearColor BodyColor = FLinearColor::Gray;
	FLinearColor EyeColor = FLinearColor::Red;
	float MaxHealth = 60.f;
	float Health = 60.f;
	float AttackDamage = 8.f;
	float MoveSpeed = 420.f;
	float AggroRadius = 2200.f;
	float AttackRange = 170.f;
	float AttackCooldown = 1.6f;
	float VisualScale = 1.f;
	uint8 Style = 0;
	bool bRanged = false;
	EExpRegion Region = EExpRegion::Shore;

	// Runtime
	FVector HomeLocation = FVector::ZeroVector;
	FVector WanderTarget = FVector::ZeroVector;
	int32 SpawnIndex = INDEX_NONE;
	TWeakObjectPtr<AExpWorldGenerator> Generator;
	EExpMonsterState State = EExpMonsterState::Idle;
	float StateTime = 0.f;
	float CooldownLeft = 0.f;
	float ThinkTimer = 0.f;
	float CachedDistance = 100000.f;
	float AnimPhase = 0.f;
	float HitFlash = 0.f;
	float DeathTimer = 0.f;
	bool bDead = false;
	bool bGrounded = false;
	bool bDormant = false;
	bool bFloating = false;
	bool bStruck = false;

	UPROPERTY() TObjectPtr<USceneComponent> VisualRoot;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> LegPivots;
	UPROPERTY() TObjectPtr<UPointLightComponent> EyeLight;
};
