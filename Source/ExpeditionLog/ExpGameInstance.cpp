#include "ExpGameInstance.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

const FString UExpGameInstance::SlotName = TEXT("ExpeditionLog_Slot0");

UExpGameInstance* UExpGameInstance::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? Cast<UExpGameInstance>(World->GetGameInstance()) : nullptr;
}

bool UExpGameInstance::HasSave() const
{
	return UGameplayStatics::DoesSaveGameExist(SlotName, 0);
}

bool UExpGameInstance::LoadProgress()
{
	if (UExpSaveGame* Save = Cast<UExpSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0)))
	{
		Progress = Save->Progress;
		return true;
	}
	return false;
}

void UExpGameInstance::SaveProgress()
{
	UExpSaveGame* Save = Cast<UExpSaveGame>(UGameplayStatics::CreateSaveGameObject(UExpSaveGame::StaticClass()));
	if (Save)
	{
		Save->Progress = Progress;
		UGameplayStatics::SaveGameToSlot(Save, SlotName, 0);
	}
}

void UExpGameInstance::ResetProgress()
{
	Progress = FExpProgress();
	Progress.ActivatedCamps.Add(ExpData::MainBase().Id);
	Progress.LastCamp = ExpData::MainBase().Id;
}

bool UExpGameInstance::AddDiscovery(FName Id)
{
	if (Progress.Discovered.Contains(Id))
	{
		return false;
	}
	Progress.Discovered.Add(Id);
	return true;
}

int32 UExpGameInstance::CountDiscovered(EExpRegion Region, bool bIncludeBoss) const
{
	int32 Count = 0;
	for (const FName& Id : Progress.Discovered)
	{
		if (const FExpJournalDef* Def = ExpData::FindEntry(Id))
		{
			if (Def->Region == Region && (bIncludeBoss || Def->Category != EExpCategory::Boss))
			{
				++Count;
			}
		}
	}
	return Count;
}

int32 UExpGameInstance::PendingReportCount() const
{
	int32 Count = 0;
	for (const FName& Id : Progress.Discovered)
	{
		if (!Progress.Submitted.Contains(Id))
		{
			++Count;
		}
	}
	return Count;
}

int32 UExpGameInstance::SubmitReport(int32& OutPoints)
{
	OutPoints = 0;
	int32 Count = 0;
	for (const FName& Id : Progress.Discovered)
	{
		if (!Progress.Submitted.Contains(Id))
		{
			Progress.Submitted.Add(Id);
			if (const FExpJournalDef* Def = ExpData::FindEntry(Id))
			{
				OutPoints += Def->ResearchPoints;
			}
			++Count;
		}
	}
	Progress.ResearchPoints += OutPoints;
	return Count;
}

void UExpGameInstance::MarkBossDefeated(FName Id)
{
	Progress.DefeatedBosses.AddUnique(Id);
}

bool UExpGameInstance::IsRegionBossDefeated(EExpRegion Region) const
{
	const FExpBossDef* Boss = ExpData::RegionBoss(Region);
	return Boss && IsBossDefeated(Boss->Id);
}

bool UExpGameInstance::IsRegionBossUnlocked(EExpRegion Region) const
{
	return CountDiscovered(Region, false) >= ExpData::Region(Region).BossUnlockCount;
}

int32 UExpGameInstance::RegularBossesDefeated() const
{
	int32 Count = 0;
	for (const FExpBossDef& B : ExpData::Bosses())
	{
		if (!B.bFinal && IsBossDefeated(B.Id))
		{
			++Count;
		}
	}
	return Count;
}

bool UExpGameInstance::IsFinalBossUnlocked() const
{
	return RegularBossesDefeated() >= ExpRegionCount;
}

bool UExpGameInstance::IsFinalBossDefeated() const
{
	const FExpBossDef* Final = ExpData::FinalBoss();
	return Final && IsBossDefeated(Final->Id);
}

void UExpGameInstance::ActivateCamp(FName Id)
{
	Progress.ActivatedCamps.AddUnique(Id);
}

int32 UExpGameInstance::GetUpgradeLevel(EExpUpgrade Upgrade) const
{
	switch (Upgrade)
	{
	case EExpUpgrade::Health: return Progress.HealthLevel;
	case EExpUpgrade::Stamina: return Progress.StaminaLevel;
	case EExpUpgrade::Damage: return Progress.DamageLevel;
	case EExpUpgrade::Scanner: return Progress.ScannerLevel;
	}
	return 0;
}

int32 UExpGameInstance::GetUpgradeCost(EExpUpgrade Upgrade) const
{
	return 4 + 3 * GetUpgradeLevel(Upgrade);
}

bool UExpGameInstance::TryUpgrade(EExpUpgrade Upgrade)
{
	const int32 Level = GetUpgradeLevel(Upgrade);
	const int32 Cost = GetUpgradeCost(Upgrade);
	if (Level >= MaxUpgradeLevel || Progress.ResearchPoints < Cost)
	{
		return false;
	}
	Progress.ResearchPoints -= Cost;
	switch (Upgrade)
	{
	case EExpUpgrade::Health: ++Progress.HealthLevel; break;
	case EExpUpgrade::Stamina: ++Progress.StaminaLevel; break;
	case EExpUpgrade::Damage: ++Progress.DamageLevel; break;
	case EExpUpgrade::Scanner: ++Progress.ScannerLevel; break;
	}
	return true;
}

FText UExpGameInstance::UpgradeName(EExpUpgrade Upgrade)
{
	switch (Upgrade)
	{
	case EExpUpgrade::Health: return FText::FromString(TEXT("강화 방호복"));
	case EExpUpgrade::Stamina: return FText::FromString(TEXT("탐험가 체력 훈련"));
	case EExpUpgrade::Damage: return FText::FromString(TEXT("벌목도 단조"));
	case EExpUpgrade::Scanner: return FText::FromString(TEXT("분석기 개량"));
	}
	return FText::GetEmpty();
}

FText UExpGameInstance::UpgradeDescription(EExpUpgrade Upgrade)
{
	switch (Upgrade)
	{
	case EExpUpgrade::Health: return FText::FromString(TEXT("최대 체력 +25"));
	case EExpUpgrade::Stamina: return FText::FromString(TEXT("최대 기력 +20"));
	case EExpUpgrade::Damage: return FText::FromString(TEXT("공격력 +22%"));
	case EExpUpgrade::Scanner: return FText::FromString(TEXT("분석 속도 +30%, Lv.2부터 정밀 분석"));
	}
	return FText::GetEmpty();
}
