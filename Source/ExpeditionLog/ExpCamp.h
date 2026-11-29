#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ExpTypes.h"
#include "ExpCamp.generated.h"

class UPointLightComponent;

/** Expedition HQ or a field camp: rest, report, upgrade and fast travel. */
UCLASS()
class EXPEDITIONLOG_API AExpCamp : public AActor
{
	GENERATED_BODY()

public:
	AExpCamp();

	void Init(const FExpCampDef& InDef);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	FName GetCampId() const { return Def.Id; }
	const FText& GetCampName() const { return Def.Name; }
	bool IsMainBase() const { return Def.bMain; }
	float GetInteractRange() const { return Def.bMain ? 1400.f : 750.f; }
	FVector GetRestLocation() const;

protected:
	void BuildVisual();
	void BuildTent(const FVector& Location, float Yaw, const FLinearColor& Color);

	FExpCampDef Def;
	float Time = 0.f;

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UPointLightComponent> FireLight;
	UPROPERTY() TObjectPtr<UPointLightComponent> BeaconLight;
};
