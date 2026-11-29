#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "Widgets/SCompoundWidget.h"
#include "ExpTypes.h"

class AExpPlayerController;
class AExpCharacter;
class AExpGameMode;
class UExpGameInstance;
class SScrollBox;
class SVerticalBox;
enum class EExpScreen : uint8;

/**
 * Entire game UI built in Slate (no editor assets needed):
 * HUD, touch buttons, journal, camp menu, title and ending screens.
 */
class SExpHUD : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SExpHUD) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AExpPlayerController>, Owner)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void RefreshJournal();
	void RefreshCampMenu();

private:
	AExpPlayerController* PC() const;
	AExpCharacter* Char() const;
	UExpGameInstance* GI() const;
	AExpGameMode* GM() const;
	bool IsScreen(EExpScreen Screen) const;
	bool IsTouch() const;

	TSharedRef<SWidget> BuildVitals();
	TSharedRef<SWidget> BuildCompass();
	TSharedRef<SWidget> BuildBossBar();
	TSharedRef<SWidget> BuildPrompt();
	TSharedRef<SWidget> BuildBanner();
	TSharedRef<SWidget> BuildDiscoveryCard();
	TSharedRef<SWidget> BuildToasts();
	TSharedRef<SWidget> BuildActionButtons();
	TSharedRef<SWidget> BuildTopButtons();
	TSharedRef<SWidget> BuildJournal();
	TSharedRef<SWidget> BuildCampMenu();
	TSharedRef<SWidget> BuildTitle();
	TSharedRef<SWidget> BuildEnding();
	TSharedRef<SWidget> BuildDeathOverlay();

	TSharedRef<SWidget> MakeButton(const TAttribute<FText>& Label, TFunction<void()> OnClick, const TAttribute<FSlateColor>& Color,
		float MinWidth = 0.f, int32 FontSize = 18);
	TSharedRef<SWidget> MakeTouchButton(const TAttribute<FText>& Label, TFunction<void()> OnPress, TFunction<void()> OnRelease,
		const FLinearColor& Color, float Size);
	TSharedRef<SWidget> MakeBar(TFunction<float()> Percent, TFunction<FText()> Label, const FLinearColor& Fill, float Width, float Height);
	TSharedRef<SWidget> MakePanel(const TSharedRef<SWidget>& Content, float Opacity = 0.82f, const FMargin& Padding = FMargin(24.f));

	FText GetCompassText() const;
	FText GetSignalText() const;
	FText GetClockText() const;
	FText GetEntryLabel(const FExpJournalDef& Def) const;

	TWeakObjectPtr<AExpPlayerController> Owner;
	EExpRegion JournalRegion = EExpRegion::Shore;
	FName SelectedEntry;
	TSharedPtr<SScrollBox> JournalList;
	TSharedPtr<SVerticalBox> TravelList;

	FSlateColorBrush WhiteBrush = FSlateColorBrush(FLinearColor::White);
};
