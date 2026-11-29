#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ExpGameInstance.h"
#include "ExpTypes.h"
#include "ExpPlayerController.generated.h"

class SExpHUD;
class AExpCamp;
class AExpCharacter;

UENUM()
enum class EExpScreen : uint8
{
	Title,
	Loading,
	Playing,
	Journal,
	Camp,
	Ending
};

struct FExpToast
{
	FText Text;
	FLinearColor Color = FLinearColor::White;
	float TimeLeft = 0.f;
};

/** Owns the Slate HUD, routes touch input and drives menus / notifications. */
UCLASS()
class EXPEDITIONLOG_API AExpPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AExpPlayerController();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	EExpScreen GetScreen() const { return Screen; }
	bool IsGameplayBlocked() const { return Screen != EExpScreen::Playing; }
	bool IsTouchUI() const;
	AExpCharacter* GetExpCharacter() const;

	// --- Title / ending ---
	bool HasSave() const;
	void UI_StartNew();
	void UI_Continue();
	void UI_ContinueAfterEnding();

	// --- Menus ---
	void ToggleJournal();
	void CloseMenus();
	void OpenCampMenu(AExpCamp* Camp);
	AExpCamp* GetActiveCamp() const { return ActiveCamp.Get(); }
	void UI_SubmitReport();
	void UI_Upgrade(EExpUpgrade Upgrade);
	void UI_FastTravel(FName CampId);
	void UI_FinalReport();
	void UI_Save();

	// --- Touch input ---
	void SetTouchMove(const FVector2D& Move);
	void AddTouchLook(const FVector2D& DeltaPixels);

	// --- Notifications ---
	void ShowToast(const FText& Text, const FLinearColor& Color = FLinearColor::White, float Duration = 4.f);
	void ShowBanner(const FText& Title, const FText& Subtitle);
	void NotifyDiscovery(const FExpJournalDef& Def);
	void OnBossDefeated(const FExpBossDef& Def);
	void OnWorldReady(bool bNewGame);
	void OnPlayerDied();
	void RespawnPlayer();

	// HUD readable state
	TArray<FExpToast> Toasts;
	FText BannerTitle;
	FText BannerSubtitle;
	float BannerTime = 0.f;
	FText DiscoveryTitle;
	FText DiscoveryCategory;
	FText DiscoveryBody;
	float DiscoveryTime = 0.f;

private:
	void SetScreen(EExpScreen NewScreen);
	void ApplyInputMode();

	EExpScreen Screen = EExpScreen::Title;
	TWeakObjectPtr<AExpCamp> ActiveCamp;
	TSharedPtr<SExpHUD> HUDWidget;
	bool bForceTouchUI = false;
};
