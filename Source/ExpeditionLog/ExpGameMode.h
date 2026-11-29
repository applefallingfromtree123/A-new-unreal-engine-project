#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TimerManager.h"
#include "ExpTypes.h"
#include "ExpGameMode.generated.h"

class AExpEnvironment;
class AExpWorldGenerator;
class AExpDiscoverable;
class AExpCamp;

/** Owns the expedition flow: world generation, registries, objectives and autosave. */
UCLASS(Config = Game)
class EXPEDITIONLOG_API AExpGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AExpGameMode();

	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	static AExpGameMode* Get(const UObject* WorldContext);

	/** Called from the title screen. Generates the world (once) and places the player. */
	void BeginExpedition(bool bContinue);
	bool IsWorldReady() const { return bWorldReady; }
	bool IsGenerating() const { return bGenerating; }

	AExpEnvironment* GetEnvironment() const { return Environment; }
	AExpWorldGenerator* GetGenerator() const { return Generator; }

	void RegisterDiscoverable(AExpDiscoverable* D) { Discoverables.AddUnique(D); }
	void UnregisterDiscoverable(AExpDiscoverable* D) { Discoverables.Remove(D); }
	const TArray<TWeakObjectPtr<AExpDiscoverable>>& GetDiscoverables() const { return Discoverables; }

	void RegisterCamp(AExpCamp* C) { Camps.AddUnique(C); }
	void UnregisterCamp(AExpCamp* C) { Camps.Remove(C); }
	const TArray<TWeakObjectPtr<AExpCamp>>& GetCamps() const { return Camps; }
	AExpCamp* FindCamp(FName Id) const;

	/** Checks the journal entry condition (night only, scanner level, ...). */
	static bool CanScan(const FExpJournalDef& Def, const UObject* WorldContext, FText& OutReason);

	FText GetObjectiveText() const;
	bool GetObjectiveLocation(FVector& OutLocation) const;

	/** Stores player position / time of day into the progress and writes the save slot. */
	void SaveNow();

	/** Scalability preset applied at startup: 0 low .. 3 epic, 4 cinematic. */
	UPROPERTY(Config) int32 ScalabilityLevel = 3;
	/** Internal render resolution in percent; TSR upscales to native resolution. */
	UPROPERTY(Config) float ScreenPercentage = 80.f;

protected:
	void FinishGeneration();
	void ApplyGraphicsSettings();

	UPROPERTY() TObjectPtr<AExpEnvironment> Environment;
	UPROPERTY() TObjectPtr<AExpWorldGenerator> Generator;

	TArray<TWeakObjectPtr<AExpDiscoverable>> Discoverables;
	TArray<TWeakObjectPtr<AExpCamp>> Camps;

	bool bWorldReady = false;
	bool bGenerating = false;
	bool bContinueGame = false;
	float AutoSaveTimer = 0.f;
	FTimerHandle GenerateTimer;
};
