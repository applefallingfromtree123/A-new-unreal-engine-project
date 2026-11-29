#pragma once

#include "CoreMinimal.h"
#include "ExpMonster.h"
#include "ExpBoss.generated.h"

class UPointLightComponent;

UENUM()
enum class EExpBossAttack : uint8
{
	None,
	Slam,
	Charge,
	Volley,
	Ring,
	Burrow
};

/**
 * Region guardian. Sealed until enough of its region is recorded in the journal,
 * then fights in an arena with telegraphed pattern attacks and an enraged second phase.
 */
UCLASS()
class EXPEDITIONLOG_API AExpBoss : public AExpMonster
{
	GENERATED_BODY()

public:
	AExpBoss();

	void InitBoss(const FExpBossDef& InDef, AExpWorldGenerator* InGenerator);

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual bool CanBeTargeted() const override { return !bDead && !bSealed && !bBurrowed; }

	bool IsEngaged() const { return bEngaged && !bDead; }
	bool IsSealed() const { return bSealed; }
	bool IsEnraged() const { return bEnraged; }
	FName GetBossId() const { return Def.Id; }
	const FExpBossDef& GetDef() const { return Def; }
	FText GetSealMessage() const;

protected:
	virtual void BuildVisual() override;
	virtual void TickAI(float DeltaSeconds, AExpCharacter* Player, float Distance) override;
	virtual void OnDeath() override;
	virtual float GetActivationDistance() const override { return 16000.f; }

	void RefreshSeal();
	void Engage(AExpCharacter* Player);
	void ResetFight();
	void ChooseAttack(AExpCharacter* Player, float Distance);
	void TickAttack(float DeltaSeconds, AExpCharacter* Player);
	void SetBurrowed(bool bInBurrowed);
	FVector GroundAt(const FVector& P) const;

	FExpBossDef Def;
	FVector ArenaCenter = FVector::ZeroVector;
	float ArenaRadius = 7000.f;

	EExpBossAttack CurrentAttack = EExpBossAttack::None;
	EExpBossAttack LastAttack = EExpBossAttack::None;
	float AttackTime = 0.f;
	int32 AttackStep = 0;
	float NextAttackIn = 2.f;
	float SealCheckTimer = 0.f;
	FVector ChargeDir = FVector::ForwardVector;
	FVector BurrowTarget = FVector::ZeroVector;

	bool bSealed = true;
	bool bEngaged = false;
	bool bEnraged = false;
	bool bBurrowed = false;
	bool bChargeHit = false;
	float SpinAngle = 0.f;

	UPROPERTY() TArray<TObjectPtr<USceneComponent>> SealParts;
	UPROPERTY() TObjectPtr<USceneComponent> SpinRoot;
	UPROPERTY() TObjectPtr<UPointLightComponent> CoreLight;
};
