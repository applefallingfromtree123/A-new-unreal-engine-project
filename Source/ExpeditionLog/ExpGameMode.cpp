#include "ExpGameMode.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "ExpCamp.h"
#include "ExpCharacter.h"
#include "ExpEnvironment.h"
#include "ExpGameInstance.h"
#include "ExpPlayerController.h"
#include "ExpWorld.h"
#include "ExpWorldGenerator.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AExpGameMode::AExpGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.5f;

	DefaultPawnClass = AExpCharacter::StaticClass();
	PlayerControllerClass = AExpPlayerController::StaticClass();
}

AExpGameMode* AExpGameMode::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? Cast<AExpGameMode>(World->GetAuthGameMode()) : nullptr;
}

void AExpGameMode::ApplyGraphicsSettings()
{
	if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		Settings->SetOverallScalabilityLevel(FMath::Clamp(ScalabilityLevel, 0, 4));
		Settings->ApplySettings(false);
	}
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
	{
		CVar->Set(FMath::Clamp(ScreenPercentage, 50.f, 100.f), ECVF_SetByCode);
	}
}

void AExpGameMode::StartPlay()
{
	Super::StartPlay();
	ApplyGraphicsSettings();

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Environment = GetWorld()->SpawnActor<AExpEnvironment>(AExpEnvironment::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
}

void AExpGameMode::BeginExpedition(bool bContinue)
{
	if (bGenerating)
	{
		return;
	}
	bContinueGame = bContinue;

	if (bWorldReady)
	{
		FinishGeneration();
		return;
	}

	bGenerating = true;
	// Wait a moment so the "generating" screen gets rendered before the heavy work starts.
	GetWorldTimerManager().SetTimer(GenerateTimer, [this]()
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Generator = GetWorld()->SpawnActor<AExpWorldGenerator>(AExpWorldGenerator::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
		if (Generator)
		{
			Generator->Generate();
		}
		bGenerating = false;
		bWorldReady = true;
		FinishGeneration();
	}, 0.25f, false);
}

void AExpGameMode::FinishGeneration()
{
	UExpGameInstance* GI = UExpGameInstance::Get(this);
	AExpPlayerController* PC = Cast<AExpPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	AExpCharacter* Player = PC ? Cast<AExpCharacter>(PC->GetPawn()) : nullptr;
	if (!GI || !PC)
	{
		return;
	}

	if (Environment)
	{
		Environment->SetTimeOfDay(GI->Progress.TimeOfDay);
		Environment->SetDay(GI->Progress.Day);
	}

	if (Player)
	{
		Player->RefreshStats(true);
		if (bContinueGame && GI->Progress.bHasLocation)
		{
			Player->TeleportToGround(FVector2D(GI->Progress.PlayerLocation.X, GI->Progress.PlayerLocation.Y), GI->Progress.PlayerYaw);
		}
		else
		{
			const FExpCampDef& HQ = ExpData::MainBase();
			Player->TeleportToGround(HQ.Location + FVector2D(0.f, -900.f), 90.f);
		}
	}

	PC->OnWorldReady(!bContinueGame);
	if (!bContinueGame)
	{
		SaveNow();
	}
}

AExpCamp* AExpGameMode::FindCamp(FName Id) const
{
	for (const TWeakObjectPtr<AExpCamp>& Weak : Camps)
	{
		if (AExpCamp* C = Weak.Get())
		{
			if (C->GetCampId() == Id)
			{
				return C;
			}
		}
	}
	return nullptr;
}

bool AExpGameMode::CanScan(const FExpJournalDef& Def, const UObject* WorldContext, FText& OutReason)
{
	const AExpGameMode* GM = Get(WorldContext);
	const UExpGameInstance* GI = UExpGameInstance::Get(WorldContext);
	const AExpEnvironment* Env = GM ? GM->GetEnvironment() : nullptr;
	bool bOk = true;

	switch (Def.Condition)
	{
	case EExpScanCondition::NightOnly:
		bOk = Env && Env->IsNight();
		break;
	case EExpScanCondition::DayOnly:
		bOk = Env && Env->IsMidday();
		break;
	case EExpScanCondition::ScannerMk2:
		bOk = GI && GI->Progress.ScannerLevel >= 2;
		break;
	case EExpScanCondition::AfterRegionBoss:
		bOk = GI && GI->IsRegionBossDefeated(Def.Region);
		break;
	default:
		break;
	}

	OutReason = bOk ? FText::GetEmpty() : FText::FromString(TEXT("분석 불가: ") + ExpData::ConditionName(Def.Condition).ToString());
	return bOk;
}

FText AExpGameMode::GetObjectiveText() const
{
	const UExpGameInstance* GI = UExpGameInstance::Get(this);
	if (!GI)
	{
		return FText::GetEmpty();
	}

	if (GI->Progress.bCompleted)
	{
		return FText::FromString(TEXT("탐험 완료 — 자유롭게 섬을 둘러보세요"));
	}
	if (GI->IsFinalBossDefeated())
	{
		return FText::FromString(TEXT("본부로 귀환해 최종 보고서를 제출하세요"));
	}
	if (GI->IsFinalBossUnlocked())
	{
		return FText::FromString(TEXT("칼데라 중심의 고대 감시자를 물리치세요"));
	}

	FString Text;
	for (int32 R = 0; R < ExpRegionCount; ++R)
	{
		const EExpRegion Region = (EExpRegion)R;
		if (GI->IsRegionBossDefeated(Region))
		{
			continue;
		}
		const FExpRegionDef& Def = ExpData::Region(Region);
		const FExpBossDef* Boss = ExpData::RegionBoss(Region);
		if (GI->IsRegionBossUnlocked(Region) && Boss)
		{
			Text = FString::Printf(TEXT("%s의 수호자 '%s'를 물리치세요"), *Def.Name.ToString(), *Boss->Name.ToString());
		}
		else
		{
			Text = FString::Printf(TEXT("%s 조사: 일지 %d/%d 기록"), *Def.Name.ToString(), GI->CountDiscovered(Region, false), Def.BossUnlockCount);
		}
		break;
	}

	const int32 Pending = GI->PendingReportCount();
	if (Pending >= 8)
	{
		Text += FString::Printf(TEXT("\n미제출 기록 %d건 — 야영지에서 보고서를 제출하세요"), Pending);
	}
	return FText::FromString(Text);
}

bool AExpGameMode::GetObjectiveLocation(FVector& OutLocation) const
{
	const UExpGameInstance* GI = UExpGameInstance::Get(this);
	if (!GI || GI->Progress.bCompleted || !ExpWorld::IsInitialized())
	{
		return false;
	}

	FVector2D Target;
	if (GI->IsFinalBossDefeated())
	{
		Target = ExpData::MainBase().Location;
	}
	else if (GI->IsFinalBossUnlocked())
	{
		Target = ExpData::FinalBoss()->Location;
	}
	else
	{
		bool bFound = false;
		for (int32 R = 0; R < ExpRegionCount && !bFound; ++R)
		{
			const EExpRegion Region = (EExpRegion)R;
			if (GI->IsRegionBossDefeated(Region))
			{
				continue;
			}
			const FExpBossDef* Boss = ExpData::RegionBoss(Region);
			Target = (GI->IsRegionBossUnlocked(Region) && Boss) ? Boss->Location : ExpData::Region(Region).Center;
			bFound = true;
		}
		if (!bFound)
		{
			return false;
		}
	}
	OutLocation = ExpWorld::GroundPoint(Target.X, Target.Y, 0.f);
	return true;
}

void AExpGameMode::SaveNow()
{
	UExpGameInstance* GI = UExpGameInstance::Get(this);
	if (!GI || !bWorldReady)
	{
		return;
	}
	if (const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		const AExpCharacter* Char = Cast<AExpCharacter>(Pawn);
		if (Char && !Char->IsDead() && Char->IsReady())
		{
			GI->Progress.PlayerLocation = Pawn->GetActorLocation();
			GI->Progress.PlayerYaw = Pawn->GetActorRotation().Yaw;
			GI->Progress.bHasLocation = true;
		}
	}
	if (Environment)
	{
		GI->Progress.TimeOfDay = Environment->GetTimeOfDay();
		GI->Progress.Day = Environment->GetDay();
	}
	GI->SaveProgress();
}

void AExpGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bWorldReady)
	{
		return;
	}
	if (UExpGameInstance* GI = UExpGameInstance::Get(this))
	{
		GI->Progress.PlayTime += DeltaSeconds;
	}
	AutoSaveTimer += DeltaSeconds;
	if (AutoSaveTimer > 120.f)
	{
		AutoSaveTimer = 0.f;
		SaveNow();
	}
}
