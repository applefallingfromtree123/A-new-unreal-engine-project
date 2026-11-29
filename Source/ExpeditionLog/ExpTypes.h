#pragma once

#include "CoreMinimal.h"
#include "ExpTypes.generated.h"

/** The five regions of the island. Order also defines the suggested progression. */
UENUM(BlueprintType)
enum class EExpRegion : uint8
{
	Shore,
	Forest,
	Canyon,
	Frost,
	Caldera
};

constexpr int32 ExpRegionCount = 5;

UENUM(BlueprintType)
enum class EExpCategory : uint8
{
	Flora,
	Fauna,
	Mineral,
	Ruin,
	Landmark,
	Phenomenon,
	Boss
};

UENUM(BlueprintType)
enum class EExpScanCondition : uint8
{
	None,
	NightOnly,
	DayOnly,
	ScannerMk2,
	AfterRegionBoss
};

/** One entry of the expedition journal. */
struct FExpJournalDef
{
	FName Id;
	EExpRegion Region = EExpRegion::Shore;
	EExpCategory Category = EExpCategory::Flora;
	FText Title;
	FText Body;
	float ScanTime = 3.f;
	EExpScanCondition Condition = EExpScanCondition::None;
	int32 ResearchPoints = 1;
};

struct FExpRegionDef
{
	FText Name;
	FText Subtitle;
	FVector2D Center = FVector2D::ZeroVector;
	FLinearColor Ground = FLinearColor::Gray;
	FLinearColor GroundAlt = FLinearColor::Gray;
	FLinearColor Cliff = FLinearColor::Gray;
	FLinearColor Foliage = FLinearColor::Green;
	FLinearColor Accent = FLinearColor::White;
	FLinearColor FogColor = FLinearColor::White;
	float FogDensity = 0.02f;
	int32 Level = 1;
	int32 BossUnlockCount = 8;
};

struct FExpMonsterDef
{
	FText Name;
	FLinearColor Color = FLinearColor::Gray;
	FLinearColor EyeColor = FLinearColor::Red;
	float Scale = 1.f;
	float Health = 60.f;
	float Damage = 8.f;
	float Speed = 420.f;
	float Aggro = 2200.f;
	float AttackRange = 170.f;
	float Cooldown = 1.6f;
	/** 0 = beast, 1 = crawler, 2 = wisp (floating, ranged), 3 = golem */
	uint8 Style = 0;
	bool bRanged = false;
};

namespace ExpPattern
{
	enum : uint8
	{
		Slam = 1 << 0,
		Charge = 1 << 1,
		Volley = 1 << 2,
		Ring = 1 << 3,
		Burrow = 1 << 4
	};
}

struct FExpBossDef
{
	FName Id;
	EExpRegion Region = EExpRegion::Shore;
	FText Name;
	FText Title;
	FLinearColor Color = FLinearColor::Gray;
	FLinearColor Glow = FLinearColor::Red;
	float Scale = 3.f;
	float Health = 1000.f;
	float Damage = 20.f;
	float Speed = 500.f;
	uint8 Patterns = ExpPattern::Slam;
	/** 0 crab, 1 stag, 2 worm, 3 ice golem, 4 colossus, 5 warden */
	uint8 Style = 0;
	bool bFinal = false;
	FVector2D Location = FVector2D::ZeroVector;
};

struct FExpCampDef
{
	FName Id;
	FText Name;
	EExpRegion Region = EExpRegion::Shore;
	FVector2D Location = FVector2D::ZeroVector;
	bool bMain = false;
};

/** Static game content: journal, regions, monsters, bosses and camps. */
namespace ExpData
{
	const TArray<FExpJournalDef>& Journal();
	const FExpJournalDef* FindEntry(FName Id);
	int32 FindEntryIndex(FName Id);
	const FExpRegionDef& Region(EExpRegion R);
	const TArray<FExpMonsterDef>& MonstersFor(EExpRegion R);
	const TArray<FExpBossDef>& Bosses();
	const FExpBossDef* FindBoss(FName Id);
	const FExpBossDef* RegionBoss(EExpRegion R);
	const FExpBossDef* FinalBoss();
	const TArray<FExpCampDef>& Camps();
	const FExpCampDef* FindCamp(FName Id);
	const FExpCampDef& MainBase();
	FText CategoryName(EExpCategory C);
	FText ConditionName(EExpScanCondition C);
	/** Number of scannable (non-boss) entries in a region. */
	int32 RegionEntryCount(EExpRegion R);
	int32 TotalEntryCount();
}
