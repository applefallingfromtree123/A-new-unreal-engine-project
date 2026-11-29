#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ExpSaveGame.generated.h"

/** Everything that persists between play sessions. */
USTRUCT()
struct FExpProgress
{
	GENERATED_BODY()

	/** Journal entries recorded in the field. */
	UPROPERTY() TArray<FName> Discovered;

	/** Journal entries already reported to HQ (research points granted). */
	UPROPERTY() TArray<FName> Submitted;

	UPROPERTY() TArray<FName> DefeatedBosses;
	UPROPERTY() TArray<FName> ActivatedCamps;
	UPROPERTY() FName LastCamp = TEXT("HQ");

	UPROPERTY() int32 ResearchPoints = 0;
	UPROPERTY() int32 HealthLevel = 0;
	UPROPERTY() int32 StaminaLevel = 0;
	UPROPERTY() int32 DamageLevel = 0;
	UPROPERTY() int32 ScannerLevel = 0;
	UPROPERTY() int32 Medkits = 3;

	UPROPERTY() float PlayTime = 0.f;
	UPROPERTY() float TimeOfDay = 8.f;
	UPROPERTY() int32 Day = 1;
	UPROPERTY() int32 Deaths = 0;

	UPROPERTY() FVector PlayerLocation = FVector::ZeroVector;
	UPROPERTY() float PlayerYaw = 90.f;
	UPROPERTY() bool bHasLocation = false;
	UPROPERTY() bool bCompleted = false;
};

UCLASS()
class EXPEDITIONLOG_API UExpSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 Version = 1;
	UPROPERTY() FExpProgress Progress;
};
