#include "ExpPlayerController.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "ExpCamp.h"
#include "ExpCharacter.h"
#include "ExpEnvironment.h"
#include "ExpGameMode.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UI/SExpHUD.h"

namespace
{
	FText Txt(const FString& S) { return FText::FromString(S); }
}

AExpPlayerController::AExpPlayerController()
{
	bShowMouseCursor = false;
	bEnableClickEvents = false;
	bEnableTouchEvents = false;
}

bool AExpPlayerController::IsTouchUI() const
{
#if PLATFORM_IOS || PLATFORM_ANDROID
	return true;
#else
	return bForceTouchUI;
#endif
}

AExpCharacter* AExpPlayerController::GetExpCharacter() const
{
	return Cast<AExpCharacter>(GetPawn());
}

void AExpPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
	{
		return;
	}

	bForceTouchUI = FParse::Param(FCommandLine::Get(), TEXT("touchui"));

	// The game draws its own touch controls; make sure the engine joystick is not shown.
	ActivateTouchInterface(nullptr);

	if (PlayerCameraManager)
	{
		PlayerCameraManager->ViewPitchMin = -65.f;
		PlayerCameraManager->ViewPitchMax = 35.f;
	}

	if (GEngine && GEngine->GameViewport)
	{
		SAssignNew(HUDWidget, SExpHUD).Owner(this);
		GEngine->GameViewport->AddViewportWidgetContent(HUDWidget.ToSharedRef(), 10);
	}

	// Title screen backdrop: look over the island from above HQ.
	if (APawn* P = GetPawn())
	{
		const FExpCampDef& HQ = ExpData::MainBase();
		P->SetActorLocation(FVector(HQ.Location.X, HQ.Location.Y - 6000.f, 6000.f));
		SetControlRotation(FRotator(-8.f, 90.f, 0.f));
	}

	SetScreen(EExpScreen::Title);
}

void AExpPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (HUDWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(HUDWidget.ToSharedRef());
	}
	HUDWidget.Reset();
	Super::EndPlay(Reason);
}

void AExpPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	FInputActionBinding& Journal = InputComponent->BindAction(TEXT("Journal"), IE_Pressed, this, &AExpPlayerController::ToggleJournal);
	Journal.bExecuteWhenPaused = true;
	FInputActionBinding& Close = InputComponent->BindAction(TEXT("CloseMenu"), IE_Pressed, this, &AExpPlayerController::CloseMenus);
	Close.bExecuteWhenPaused = true;
}

void AExpPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	for (int32 i = Toasts.Num() - 1; i >= 0; --i)
	{
		Toasts[i].TimeLeft -= DeltaTime;
		if (Toasts[i].TimeLeft <= 0.f)
		{
			Toasts.RemoveAt(i);
		}
	}
	BannerTime = FMath::Max(0.f, BannerTime - DeltaTime);
	DiscoveryTime = FMath::Max(0.f, DiscoveryTime - DeltaTime);
}

void AExpPlayerController::SetScreen(EExpScreen NewScreen)
{
	Screen = NewScreen;
	const bool bPause = (Screen == EExpScreen::Journal || Screen == EExpScreen::Camp || Screen == EExpScreen::Ending);
	SetPause(bPause);
	if (AExpCharacter* C = GetExpCharacter())
	{
		C->SetVirtualMove(FVector2D::ZeroVector);
	}
	ApplyInputMode();
}

void AExpPlayerController::ApplyInputMode()
{
	if (IsTouchUI())
	{
		bShowMouseCursor = Screen != EExpScreen::Playing;
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		SetInputMode(Mode);
		return;
	}

	if (Screen == EExpScreen::Playing)
	{
		bShowMouseCursor = false;
		SetInputMode(FInputModeGameOnly());
	}
	else
	{
		bShowMouseCursor = true;
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(Mode);
	}
}

// ------------------------------------------------------------------------------------------------
// Title / ending
// ------------------------------------------------------------------------------------------------

bool AExpPlayerController::HasSave() const
{
	const UExpGameInstance* GI = UExpGameInstance::Get(this);
	return GI && GI->HasSave();
}

void AExpPlayerController::UI_StartNew()
{
	UExpGameInstance* GI = UExpGameInstance::Get(this);
	AExpGameMode* GM = AExpGameMode::Get(this);
	if (!GI || !GM || Screen != EExpScreen::Title)
	{
		return;
	}
	GI->ResetProgress();
	SetScreen(EExpScreen::Loading);
	GM->BeginExpedition(false);
}

void AExpPlayerController::UI_Continue()
{
	UExpGameInstance* GI = UExpGameInstance::Get(this);
	AExpGameMode* GM = AExpGameMode::Get(this);
	if (!GI || !GM || Screen != EExpScreen::Title)
	{
		return;
	}
	if (!GI->LoadProgress())
	{
		GI->ResetProgress();
	}
	SetScreen(EExpScreen::Loading);
	GM->BeginExpedition(true);
}

void AExpPlayerController::OnWorldReady(bool bNewGame)
{
	SetScreen(EExpScreen::Playing);
	const UExpGameInstance* GI = UExpGameInstance::Get(this);
	if (bNewGame)
	{
		const FExpRegionDef& Shore = ExpData::Region(EExpRegion::Shore);
		ShowBanner(Shore.Name, Shore.Subtitle);
		ShowToast(Txt(TEXT("임무: 섬을 탐험하며 발견한 것을 일지에 기록하고, 본부로 돌아와 보고하라.")), FLinearColor(1.f, 0.9f, 0.6f), 9.f);
		ShowToast(Txt(TEXT("화면 위쪽의 탐지 신호를 따라 빛나는 대상을 찾아 [분석] 버튼을 길게 누르세요.")), FLinearColor::White, 9.f);
	}
	else
	{
		ShowToast(Txt(FString::Printf(TEXT("탐험을 이어갑니다 — 기록 %d/%d"), GI ? GI->TotalDiscovered() : 0, ExpData::TotalEntryCount())), FLinearColor(1.f, 0.9f, 0.6f));
	}
}

void AExpPlayerController::UI_ContinueAfterEnding()
{
	SetScreen(EExpScreen::Playing);
}

// ------------------------------------------------------------------------------------------------
// Menus
// ------------------------------------------------------------------------------------------------

void AExpPlayerController::ToggleJournal()
{
	if (Screen == EExpScreen::Playing)
	{
		SetScreen(EExpScreen::Journal);
		if (HUDWidget.IsValid())
		{
			HUDWidget->RefreshJournal();
		}
	}
	else if (Screen == EExpScreen::Journal)
	{
		SetScreen(EExpScreen::Playing);
	}
}

void AExpPlayerController::CloseMenus()
{
	if (Screen == EExpScreen::Journal || Screen == EExpScreen::Camp)
	{
		ActiveCamp = nullptr;
		SetScreen(EExpScreen::Playing);
	}
}

void AExpPlayerController::OpenCampMenu(AExpCamp* Camp)
{
	UExpGameInstance* GI = UExpGameInstance::Get(this);
	if (!Camp || !GI || Screen != EExpScreen::Playing)
	{
		return;
	}
	ActiveCamp = Camp;
	GI->ActivateCamp(Camp->GetCampId());
	GI->Progress.LastCamp = Camp->GetCampId();
	GI->Progress.Medkits = UExpGameInstance::MaxMedkits;
	if (AExpCharacter* C = GetExpCharacter())
	{
		C->RestoreFull();
	}
	if (AExpGameMode* GM = AExpGameMode::Get(this))
	{
		GM->SaveNow();
	}
	SetScreen(EExpScreen::Camp);
	if (HUDWidget.IsValid())
	{
		HUDWidget->RefreshCampMenu();
	}
}

void AExpPlayerController::UI_SubmitReport()
{
	UExpGameInstance* GI = UExpGameInstance::Get(this);
	if (!GI)
	{
		return;
	}
	int32 Points = 0;
	const int32 Count = GI->SubmitReport(Points);
	if (Count > 0)
	{
		ShowToast(Txt(FString::Printf(TEXT("보고서 %d건을 본부에 전송했습니다. 연구 포인트 +%d"), Count, Points)), FLinearColor(0.6f, 1.f, 0.6f));
	}
	else
	{
		ShowToast(Txt(TEXT("제출할 새 기록이 없습니다.")), FLinearColor(0.8f, 0.8f, 0.8f));
	}
	if (AExpGameMode* GM = AExpGameMode::Get(this))
	{
		GM->SaveNow();
	}
	if (HUDWidget.IsValid())
	{
		HUDWidget->RefreshCampMenu();
	}
}

void AExpPlayerController::UI_Upgrade(EExpUpgrade Upgrade)
{
	UExpGameInstance* GI = UExpGameInstance::Get(this);
	if (!GI)
	{
		return;
	}
	if (GI->TryUpgrade(Upgrade))
	{
		ShowToast(Txt(FString::Printf(TEXT("%s 완료 (Lv.%d)"), *UExpGameInstance::UpgradeName(Upgrade).ToString(), GI->GetUpgradeLevel(Upgrade))), FLinearColor(0.6f, 0.9f, 1.f));
		if (AExpCharacter* C = GetExpCharacter())
		{
			C->RefreshStats(true);
		}
		if (AExpGameMode* GM = AExpGameMode::Get(this))
		{
			GM->SaveNow();
		}
	}
	else if (GI->GetUpgradeLevel(Upgrade) >= UExpGameInstance::MaxUpgradeLevel)
	{
		ShowToast(Txt(TEXT("이미 최대 단계입니다.")));
	}
	else
	{
		ShowToast(Txt(TEXT("연구 포인트가 부족합니다. 일지를 기록하고 보고서를 제출하세요.")), FLinearColor(1.f, 0.6f, 0.4f));
	}
	if (HUDWidget.IsValid())
	{
		HUDWidget->RefreshCampMenu();
	}
}

void AExpPlayerController::UI_FastTravel(FName CampId)
{
	AExpGameMode* GM = AExpGameMode::Get(this);
	UExpGameInstance* GI = UExpGameInstance::Get(this);
	AExpCamp* Camp = GM ? GM->FindCamp(CampId) : nullptr;
	AExpCharacter* C = GetExpCharacter();
	if (!Camp || !GI || !C)
	{
		return;
	}
	ActiveCamp = nullptr;
	SetScreen(EExpScreen::Playing);
	const FVector Rest = Camp->GetRestLocation();
	const FVector ToCamp = Camp->GetActorLocation() - Rest;
	C->TeleportToGround(FVector2D(Rest.X, Rest.Y), ToCamp.Rotation().Yaw);
	GI->Progress.LastCamp = CampId;
	if (AExpEnvironment* Env = GM->GetEnvironment())
	{
		Env->SetTimeOfDay(Env->GetTimeOfDay() + 1.f);
	}
	ShowBanner(Camp->GetCampName(), Txt(TEXT("이동 완료 — 한 시간이 지났다")));
}

void AExpPlayerController::UI_FinalReport()
{
	UExpGameInstance* GI = UExpGameInstance::Get(this);
	AExpCamp* Camp = ActiveCamp.Get();
	if (!GI || !Camp || !Camp->IsMainBase() || !GI->IsFinalBossDefeated())
	{
		return;
	}
	int32 Points = 0;
	GI->SubmitReport(Points);
	GI->Progress.bCompleted = true;
	if (AExpGameMode* GM = AExpGameMode::Get(this))
	{
		GM->SaveNow();
	}
	ActiveCamp = nullptr;
	SetScreen(EExpScreen::Ending);
}

void AExpPlayerController::UI_Save()
{
	if (AExpGameMode* GM = AExpGameMode::Get(this))
	{
		GM->SaveNow();
		ShowToast(Txt(TEXT("저장했습니다.")), FLinearColor(0.7f, 0.9f, 1.f), 2.f);
	}
}

// ------------------------------------------------------------------------------------------------
// Touch
// ------------------------------------------------------------------------------------------------

void AExpPlayerController::SetTouchMove(const FVector2D& Move)
{
	if (AExpCharacter* C = GetExpCharacter())
	{
		C->SetVirtualMove(IsGameplayBlocked() ? FVector2D::ZeroVector : Move);
	}
}

void AExpPlayerController::AddTouchLook(const FVector2D& DeltaPixels)
{
	if (IsGameplayBlocked())
	{
		return;
	}
	FRotator R = GetControlRotation();
	R.Yaw += DeltaPixels.X * 0.22f;
	const float Pitch = FRotator::NormalizeAxis(R.Pitch) - DeltaPixels.Y * 0.16f;
	R.Pitch = FMath::Clamp(Pitch, -65.f, 35.f);
	SetControlRotation(R);
}

// ------------------------------------------------------------------------------------------------
// Notifications
// ------------------------------------------------------------------------------------------------

void AExpPlayerController::ShowToast(const FText& Text, const FLinearColor& Color, float Duration)
{
	// Avoid stacking the exact same message.
	for (FExpToast& T : Toasts)
	{
		if (T.Text.EqualTo(Text))
		{
			T.TimeLeft = Duration;
			return;
		}
	}
	FExpToast T;
	T.Text = Text;
	T.Color = Color;
	T.TimeLeft = Duration;
	Toasts.Add(T);
	while (Toasts.Num() > 5)
	{
		Toasts.RemoveAt(0);
	}
}

void AExpPlayerController::ShowBanner(const FText& Title, const FText& Subtitle)
{
	BannerTitle = Title;
	BannerSubtitle = Subtitle;
	BannerTime = 4.5f;
}

void AExpPlayerController::NotifyDiscovery(const FExpJournalDef& Def)
{
	DiscoveryTitle = Def.Title;
	DiscoveryCategory = ExpData::CategoryName(Def.Category);
	DiscoveryBody = Def.Body;
	DiscoveryTime = 8.f;

	ShowToast(Txt(FString::Printf(TEXT("일지 기록: %s  (보고 시 연구 포인트 +%d)"), *Def.Title.ToString(), Def.ResearchPoints)), FLinearColor(0.6f, 1.f, 0.7f));

	const UExpGameInstance* GI = UExpGameInstance::Get(this);
	if (GI && Def.Category != EExpCategory::Boss)
	{
		const FExpRegionDef& R = ExpData::Region(Def.Region);
		if (GI->CountDiscovered(Def.Region, false) == R.BossUnlockCount && !GI->IsRegionBossDefeated(Def.Region))
		{
			if (const FExpBossDef* Boss = ExpData::RegionBoss(Def.Region))
			{
				ShowBanner(Txt(TEXT("봉인 해제")), Txt(FString::Printf(TEXT("%s의 수호자 '%s'가 깨어났다"), *R.Name.ToString(), *Boss->Name.ToString())));
			}
		}
	}
	if (AExpGameMode* GM = AExpGameMode::Get(this))
	{
		GM->SaveNow();
	}
}

void AExpPlayerController::OnBossDefeated(const FExpBossDef& Def)
{
	const UExpGameInstance* GI = UExpGameInstance::Get(this);
	if (Def.bFinal)
	{
		ShowBanner(Txt(TEXT("고대의 감시자 격파")), Txt(TEXT("본부로 귀환해 최종 보고서를 제출하세요")));
		ShowToast(Txt(TEXT("섬의 기억이 일지에 담겼다. 이제 집으로 돌아갈 시간이다.")), FLinearColor(1.f, 0.85f, 0.4f), 10.f);
	}
	else
	{
		ShowBanner(Txt(TEXT("수호자 격파")), Def.Name);
		ShowToast(Txt(FString::Printf(TEXT("일지 기록: %s (보고 시 연구 포인트 +6)"), *Def.Name.ToString())), FLinearColor(1.f, 0.85f, 0.4f), 6.f);
		if (GI && GI->IsFinalBossUnlocked())
		{
			ShowToast(Txt(TEXT("다섯 수호자가 모두 쓰러졌다. 칼데라 중심의 봉인이 풀렸다.")), FLinearColor(1.f, 0.6f, 0.3f), 10.f);
		}
	}
	if (AExpGameMode* GM = AExpGameMode::Get(this))
	{
		GM->SaveNow();
	}
}

void AExpPlayerController::OnPlayerDied()
{
	ShowBanner(Txt(TEXT("쓰러졌습니다")), Txt(TEXT("마지막으로 들른 야영지로 이송됩니다")));
}

void AExpPlayerController::RespawnPlayer()
{
	AExpCharacter* C = GetExpCharacter();
	UExpGameInstance* GI = UExpGameInstance::Get(this);
	AExpGameMode* GM = AExpGameMode::Get(this);
	if (!C || !GI)
	{
		return;
	}
	FVector2D Target = ExpData::MainBase().Location + FVector2D(0.f, -900.f);
	if (AExpCamp* Camp = GM ? GM->FindCamp(GI->Progress.LastCamp) : nullptr)
	{
		const FVector Rest = Camp->GetRestLocation();
		Target = FVector2D(Rest.X, Rest.Y);
	}
	C->Revive(Target);
	ShowToast(Txt(TEXT("야영지에서 정신을 차렸다. 장비를 정비하고 다시 출발하자.")), FLinearColor(1.f, 0.8f, 0.6f));
}
