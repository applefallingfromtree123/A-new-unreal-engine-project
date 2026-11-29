#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ExpTypes.h"
#include "ExpDiscoverable.generated.h"

class UPointLightComponent;

/** Something in the world that can be analysed and recorded in the expedition journal. */
UCLASS()
class EXPEDITIONLOG_API AExpDiscoverable : public AActor
{
	GENERATED_BODY()

public:
	AExpDiscoverable();

	void Init(int32 InEntryIndex);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	const FExpJournalDef& GetDef() const;
	FName GetEntryId() const { return GetDef().Id; }
	float GetScanRange() const;
	bool IsDiscovered() const;
	void OnRecorded();

protected:
	void BuildVisual();
	void UpdateLook();

	int32 EntryIndex = 0;
	float Time = 0.f;
	bool bWasDiscovered = false;

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<USceneComponent> AnimRoot;
	UPROPERTY() TObjectPtr<UPointLightComponent> Glow;
	UPROPERTY() TObjectPtr<USceneComponent> Marker;
};
