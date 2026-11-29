#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ExpHazards.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;

/** Telegraphed ground area attack: a growing disc that deals damage when it fills up. */
UCLASS()
class EXPEDITIONLOG_API AExpHazard : public AActor
{
	GENERATED_BODY()

public:
	AExpHazard();

	static AExpHazard* Spawn(UWorld* World, const FVector& GroundLocation, float Radius, float Delay, float Damage,
		const FLinearColor& Color, AActor* Source);

	virtual void Tick(float DeltaSeconds) override;

protected:
	void Init(float InRadius, float InDelay, float InDamage, const FLinearColor& Color, AActor* Source);

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Outer;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Inner;
	UPROPERTY() TObjectPtr<UPointLightComponent> Light;

	TWeakObjectPtr<AActor> SourceActor;
	float Radius = 500.f;
	float Delay = 1.f;
	float Damage = 20.f;
	float Elapsed = 0.f;
	bool bTriggered = false;
};

/** Simple glowing projectile that damages the player on contact. */
UCLASS()
class EXPEDITIONLOG_API AExpProjectile : public AActor
{
	GENERATED_BODY()

public:
	AExpProjectile();

	static AExpProjectile* Spawn(UWorld* World, const FVector& Location, const FVector& Velocity, float Damage,
		const FLinearColor& Color, AActor* Source, float Size = 1.f, bool bGravity = false);

	virtual void Tick(float DeltaSeconds) override;

protected:
	void Init(const FVector& InVelocity, float InDamage, const FLinearColor& Color, AActor* Source, float Size, bool bGravity);

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UPointLightComponent> Light;

	TWeakObjectPtr<AActor> SourceActor;
	FVector Velocity = FVector::ZeroVector;
	float Damage = 10.f;
	float Life = 6.f;
	float HitRadius = 90.f;
	bool bUseGravity = false;
};
