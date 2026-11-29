#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "ExpSaveGame.h"
#include "ExpTypes.h"
#include "ExpGameInstance.generated.h"

UENUM()
enum class EExpUpgrade : uint8
{
	Health,
	Stamina,
	Damage,
	Scanner
};

/** Owns the persistent expedition progress and its save slot. */
UCLASS()
class EXPEDITIONLOG_API UExpGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxUpgradeLevel = 5;
	static constexpr int32 MaxMedkits = 3;

	UPROPERTY() FExpProgress Progress;

	static UExpGameInstance* Get(const UObject* WorldContext);

	bool HasSave() const;
	bool LoadProgress();
	void SaveProgress();
	void ResetProgress();

	bool IsDiscovered(FName Id) const { return Progress.Discovered.Contains(Id); }
	bool IsSubmitted(FName Id) const { return Progress.Submitted.Contains(Id); }
	bool AddDiscovery(FName Id);

	int32 CountDiscovered(EExpRegion Region, bool bIncludeBoss) const;
	int32 TotalDiscovered() const { return Progress.Discovered.Num(); }
	int32 PendingReportCount() const;

	/** Moves every recorded entry to "submitted" and grants research points. Returns entries submitted. */
	int32 SubmitReport(int32& OutPoints);

	bool IsBossDefeated(FName Id) const { return Progress.DefeatedBosses.Contains(Id); }
	void MarkBossDefeated(FName Id);
	bool IsRegionBossDefeated(EExpRegion Region) const;
	bool IsRegionBossUnlocked(EExpRegion Region) const;
	int32 RegularBossesDefeated() const;
	bool IsFinalBossUnlocked() const;
	bool IsFinalBossDefeated() const;

	bool IsCampActivated(FName Id) const { return Progress.ActivatedCamps.Contains(Id); }
	void ActivateCamp(FName Id);

	int32 GetUpgradeLevel(EExpUpgrade Upgrade) const;
	int32 GetUpgradeCost(EExpUpgrade Upgrade) const;
	bool TryUpgrade(EExpUpgrade Upgrade);
	static FText UpgradeName(EExpUpgrade Upgrade);
	static FText UpgradeDescription(EExpUpgrade Upgrade);

	float GetMaxHealth() const { return 100.f + 25.f * Progress.HealthLevel; }
	float GetMaxStamina() const { return 100.f + 20.f * Progress.StaminaLevel; }
	float GetDamage() const { return 20.f * (1.f + 0.22f * Progress.DamageLevel); }
	float GetScanSpeed() const { return 1.f + 0.3f * Progress.ScannerLevel; }

private:
	static const FString SlotName;
};
