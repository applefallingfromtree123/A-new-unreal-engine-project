#include "SExpHUD.h"

#include "ExpBoss.h"
#include "ExpCamp.h"
#include "ExpCharacter.h"
#include "ExpEnvironment.h"
#include "ExpGameInstance.h"
#include "ExpGameMode.h"
#include "ExpPlayerController.h"
#include "SExpTouchControls.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	FSlateFontInfo Font(int32 Size, bool bBold = false)
	{
		return FCoreStyle::GetDefaultFontStyle(bBold ? TEXT("Bold") : TEXT("Regular"), Size);
	}

	FText Txt(const FString& S) { return FText::FromString(S); }

	const FLinearColor ColAccent(1.f, 0.82f, 0.45f);
	const FLinearColor ColButton(0.14f, 0.3f, 0.42f);
	const FLinearColor ColButtonGood(0.15f, 0.42f, 0.2f);
	const FLinearColor ColButtonWarn(0.55f, 0.3f, 0.08f);
	const FLinearColor ColMuted(0.7f, 0.72f, 0.75f);
}

// ------------------------------------------------------------------------------------------------
// Accessors
// ------------------------------------------------------------------------------------------------

AExpPlayerController* SExpHUD::PC() const { return Owner.Get(); }
AExpCharacter* SExpHUD::Char() const { return PC() ? PC()->GetExpCharacter() : nullptr; }
UExpGameInstance* SExpHUD::GI() const { return PC() ? UExpGameInstance::Get(PC()) : nullptr; }
AExpGameMode* SExpHUD::GM() const { return PC() ? AExpGameMode::Get(PC()) : nullptr; }
bool SExpHUD::IsScreen(EExpScreen Screen) const { return PC() && PC()->GetScreen() == Screen; }
bool SExpHUD::IsTouch() const { return PC() && PC()->IsTouchUI(); }

// ------------------------------------------------------------------------------------------------
// Construction
// ------------------------------------------------------------------------------------------------

void SExpHUD::Construct(const FArguments& InArgs)
{
	Owner = InArgs._Owner;

	auto PlayingVis = [this](bool bInteractive)
	{
		return [this, bInteractive]()
		{
			if (!IsScreen(EExpScreen::Playing))
			{
				return EVisibility::Collapsed;
			}
			return bInteractive ? EVisibility::Visible : EVisibility::HitTestInvisible;
		};
	};

	ChildSlot
	[
		SNew(SOverlay)

		// Touch joystick + camera drag layer (bottom-most so buttons above win).
		+ SOverlay::Slot()
		[
			SNew(SExpTouchControls)
			.Owner(Owner)
			.Visibility_Lambda([this]()
			{
				const AExpCharacter* C = Char();
				return (IsTouch() && IsScreen(EExpScreen::Playing) && C && !C->IsDead()) ? EVisibility::Visible : EVisibility::Collapsed;
			})
		]

		// Damage flash.
		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(&WhiteBrush)
			.Visibility(EVisibility::HitTestInvisible)
			.BorderBackgroundColor_Lambda([this]()
			{
				const AExpCharacter* C = Char();
				const float A = C ? C->GetHurtFlash() * 0.28f : 0.f;
				return FSlateColor(FLinearColor(0.8f, 0.05f, 0.02f, A));
			})
		]

		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(28.f, 22.f)
		[
			SNew(SBox).Visibility_Lambda(PlayingVis(false))[ BuildVitals() ]
		]

		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 14.f)
		[
			SNew(SBox).Visibility_Lambda(PlayingVis(false))[ BuildCompass() ]
		]

		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(24.f, 20.f)
		[
			SNew(SBox).Visibility_Lambda(PlayingVis(true))[ BuildTopButtons() ]
		]

		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 200.f, 0.f, 0.f)
		[
			BuildBossBar()
		]

		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 280.f, 0.f, 0.f)
		[
			BuildBanner()
		]

		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 70.f)
		[
			SNew(SBox).Visibility_Lambda(PlayingVis(false))[ BuildPrompt() ]
		]

		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(28.f, 0.f)
		[
			BuildToasts()
		]

		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(28.f, 0.f)
		[
			BuildDiscoveryCard()
		]

		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(30.f, 30.f)
		[
			SNew(SBox)
			.Visibility_Lambda([this]()
			{
				const AExpCharacter* C = Char();
				return (IsTouch() && IsScreen(EExpScreen::Playing) && C && !C->IsDead()) ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
			})
			[
				BuildActionButtons()
			]
		]

		// Desktop controls hint.
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(28.f, 20.f)
		[
			SNew(STextBlock)
			.Visibility_Lambda([this]() { return (!IsTouch() && IsScreen(EExpScreen::Playing)) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.Font(Font(13))
			.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.6f))
			.Text(Txt(TEXT("WASD 이동 · 마우스 시점 · 좌클릭 공격 · Ctrl 회피 · Space 점프 · Shift 달리기 · E 분석/상호작용(길게) · Q 응급키트 · J 일지")))
		]

		+ SOverlay::Slot()[ BuildDeathOverlay() ]
		+ SOverlay::Slot()[ BuildJournal() ]
		+ SOverlay::Slot()[ BuildCampMenu() ]
		+ SOverlay::Slot()[ BuildEnding() ]
		+ SOverlay::Slot()[ BuildTitle() ]
	];
}

// ------------------------------------------------------------------------------------------------
// Generic helpers
// ------------------------------------------------------------------------------------------------

TSharedRef<SWidget> SExpHUD::MakeButton(const TAttribute<FText>& Label, TFunction<void()> OnClick, const TAttribute<FSlateColor>& Color,
	float MinWidth, int32 FontSize)
{
	return SNew(SBox)
		.MinDesiredWidth(MinWidth)
		[
			SNew(SButton)
			.ButtonColorAndOpacity(Color)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.ContentPadding(FMargin(18.f, 12.f))
			.OnClicked_Lambda([OnClick]()
			{
				if (OnClick)
				{
					OnClick();
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(Label)
				.Font(Font(FontSize, true))
				.ColorAndOpacity(FLinearColor::White)
				.Justification(ETextJustify::Center)
			]
		];
}

TSharedRef<SWidget> SExpHUD::MakeTouchButton(const TAttribute<FText>& Label, TFunction<void()> OnPress, TFunction<void()> OnRelease,
	const FLinearColor& Color, float Size)
{
	return SNew(SBox)
		.WidthOverride(Size)
		.HeightOverride(Size)
		.Padding(6.f)
		[
			SNew(SButton)
			.ButtonColorAndOpacity(Color)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.OnPressed_Lambda([OnPress]()
			{
				if (OnPress)
				{
					OnPress();
				}
			})
			.OnReleased_Lambda([OnRelease]()
			{
				if (OnRelease)
				{
					OnRelease();
				}
			})
			[
				SNew(STextBlock)
				.Text(Label)
				.Font(Font(Size > 120.f ? 22 : 17, true))
				.ColorAndOpacity(FLinearColor::White)
				.Justification(ETextJustify::Center)
			]
		];
}

TSharedRef<SWidget> SExpHUD::MakeBar(TFunction<float()> Percent, TFunction<FText()> Label, const FLinearColor& Fill, float Width, float Height)
{
	return SNew(SBox)
		.WidthOverride(Width)
		.HeightOverride(Height)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SProgressBar)
				.FillColorAndOpacity(Fill)
				.Percent_Lambda([Percent]() -> TOptional<float> { return Percent ? Percent() : 0.f; })
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Font(Font(12, true))
				.ColorAndOpacity(FLinearColor::White)
				.ShadowOffset(FVector2D(1.f, 1.f))
				.Text_Lambda([Label]() { return Label ? Label() : FText::GetEmpty(); })
			]
		];
}

TSharedRef<SWidget> SExpHUD::MakePanel(const TSharedRef<SWidget>& Content, float Opacity, const FMargin& Padding)
{
	return SNew(SBorder)
		.BorderImage(&WhiteBrush)
		.BorderBackgroundColor(FLinearColor(0.02f, 0.03f, 0.045f, Opacity))
		.Padding(Padding)
		[
			Content
		];
}

// ------------------------------------------------------------------------------------------------
// HUD pieces
// ------------------------------------------------------------------------------------------------

FText SExpHUD::GetClockText() const
{
	const AExpGameMode* G = GM();
	const AExpEnvironment* Env = G ? G->GetEnvironment() : nullptr;
	if (!Env)
	{
		return FText::GetEmpty();
	}
	const float T = Env->GetTimeOfDay();
	const int32 H = FMath::FloorToInt(T);
	const int32 M = FMath::FloorToInt((T - H) * 60.f);
	return Txt(FString::Printf(TEXT("%d일차  %02d:%02d  %s"), Env->GetDay(), H, M, Env->IsNight() ? TEXT("밤") : TEXT("낮")));
}

TSharedRef<SWidget> SExpHUD::BuildVitals()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
		[
			MakeBar(
				[this]() { const AExpCharacter* C = Char(); return C ? C->GetHealth() / FMath::Max(1.f, C->GetMaxHealth()) : 0.f; },
				[this]() { const AExpCharacter* C = Char(); return C ? Txt(FString::Printf(TEXT("체력 %d / %d"), FMath::CeilToInt(C->GetHealth()), FMath::RoundToInt(C->GetMaxHealth()))) : FText::GetEmpty(); },
				FLinearColor(0.85f, 0.15f, 0.12f), 360.f, 22.f)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
		[
			MakeBar(
				[this]() { const AExpCharacter* C = Char(); return C ? C->GetStamina() / FMath::Max(1.f, C->GetMaxStamina()) : 0.f; },
				[this]() { return Txt(TEXT("기력")); },
				FLinearColor(0.95f, 0.75f, 0.15f), 300.f, 14.f)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock)
			.Font(Font(15, true))
			.ColorAndOpacity(FLinearColor::White)
			.ShadowOffset(FVector2D(1.f, 1.f))
			.Text_Lambda([this]() { return GetClockText(); })
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock)
			.Font(Font(14))
			.ColorAndOpacity(FLinearColor(0.9f, 0.9f, 0.9f))
			.ShadowOffset(FVector2D(1.f, 1.f))
			.Text_Lambda([this]()
			{
				const UExpGameInstance* G = GI();
				if (!G)
				{
					return FText::GetEmpty();
				}
				return Txt(FString::Printf(TEXT("응급 키트 %d · 기록 %d/%d · 미제출 %d · 연구 포인트 %d"),
					G->Progress.Medkits, G->TotalDiscovered(), ExpData::TotalEntryCount(), G->PendingReportCount(), G->Progress.ResearchPoints));
			})
		];
}

FText SExpHUD::GetCompassText() const
{
	const AExpPlayerController* P = PC();
	const AExpCharacter* C = Char();
	if (!P || !C)
	{
		return FText::GetEmpty();
	}
	static const TCHAR* Dirs[8] = { TEXT("북"), TEXT("북동"), TEXT("동"), TEXT("남동"), TEXT("남"), TEXT("남서"), TEXT("서"), TEXT("북서") };
	static const TCHAR* Arrows[8] = { TEXT("↑"), TEXT("↗"), TEXT("→"), TEXT("↘"), TEXT("↓"), TEXT("↙"), TEXT("←"), TEXT("↖") };

	const float Yaw = P->GetControlRotation().Yaw;
	const float Bearing = FRotator::ClampAxis(Yaw - 90.f);
	const int32 DirIndex = FMath::RoundToInt(Bearing / 45.f) % 8;
	FString Out = FString::Printf(TEXT("방위 %s %03d°"), Dirs[DirIndex], FMath::RoundToInt(Bearing) % 360);

	FVector Target;
	const AExpGameMode* G = GM();
	if (G && G->GetObjectiveLocation(Target))
	{
		const FVector Delta = Target - C->GetActorLocation();
		const float TargetYaw = Delta.Rotation().Yaw;
		const float Rel = FRotator::NormalizeAxis(TargetYaw - Yaw);
		const int32 ArrowIndex = ((FMath::RoundToInt(Rel / 45.f) % 8) + 8) % 8;
		const float Dist = Delta.Size2D() / 100.f;
		const FString DistText = Dist >= 1000.f ? FString::Printf(TEXT("%.1fkm"), Dist / 1000.f) : FString::Printf(TEXT("%dm"), FMath::RoundToInt(Dist));
		Out += FString::Printf(TEXT("     목표 %s %s"), Arrows[ArrowIndex], *DistText);
	}
	return Txt(Out);
}

FText SExpHUD::GetSignalText() const
{
	const AExpCharacter* C = Char();
	if (!C)
	{
		return FText::GetEmpty();
	}
	const float D = C->GetSignalDistance();
	if (D < 0.f)
	{
		return Txt(TEXT("탐지 신호 없음"));
	}
	const int32 Strength = FMath::Clamp(5 - FMath::FloorToInt(D / 5000.f), 1, 5);
	FString Bars;
	for (int32 i = 0; i < 5; ++i)
	{
		Bars += i < Strength ? TEXT("●") : TEXT("○");
	}
	return Txt(FString::Printf(TEXT("탐지 신호 %s"), *Bars));
}

TSharedRef<SWidget> SExpHUD::BuildCompass()
{
	return MakePanel(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock)
			.Font(Font(20, true))
			.ColorAndOpacity(ColAccent)
			.Text_Lambda([this]()
			{
				const AExpCharacter* C = Char();
				return C ? ExpData::Region(C->GetCurrentRegion()).Name : FText::GetEmpty();
			})
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock)
			.Font(Font(16, true))
			.ColorAndOpacity(FLinearColor::White)
			.Text_Lambda([this]() { return GetCompassText(); })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Font(Font(15))
			.ColorAndOpacity(FLinearColor(0.92f, 0.92f, 0.85f))
			.Justification(ETextJustify::Center)
			.Text_Lambda([this]() { const AExpGameMode* G = GM(); return G ? G->GetObjectiveText() : FText::GetEmpty(); })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock)
			.Font(Font(14))
			.ColorAndOpacity(FLinearColor(0.5f, 0.95f, 1.f))
			.Text_Lambda([this]() { return GetSignalText(); })
		],
		0.45f, FMargin(22.f, 8.f));
}

TSharedRef<SWidget> SExpHUD::BuildTopButtons()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f)
		[
			MakeButton(Txt(TEXT("일지")), [this]() { if (PC()) PC()->ToggleJournal(); }, FSlateColor(ColButton), 110.f, 18)
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f)
		[
			MakeButton(Txt(TEXT("저장")), [this]() { if (PC()) PC()->UI_Save(); }, FSlateColor(FLinearColor(0.2f, 0.22f, 0.25f)), 90.f, 16)
		];
}

TSharedRef<SWidget> SExpHUD::BuildBossBar()
{
	return SNew(SBox)
		.Visibility_Lambda([this]()
		{
			const AExpCharacter* C = Char();
			const AExpBoss* B = C ? C->GetActiveBoss() : nullptr;
			return (IsScreen(EExpScreen::Playing) && B && B->IsEngaged()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
		})
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Font(Font(22, true))
				.ColorAndOpacity(FLinearColor(1.f, 0.85f, 0.7f))
				.ShadowOffset(FVector2D(2.f, 2.f))
				.Text_Lambda([this]()
				{
					const AExpCharacter* C = Char();
					const AExpBoss* B = C ? C->GetActiveBoss() : nullptr;
					if (!B)
					{
						return FText::GetEmpty();
					}
					return Txt(B->GetDisplayName().ToString() + (B->IsEnraged() ? TEXT("  [격노]") : TEXT("")));
				})
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f)
			[
				MakeBar(
					[this]() { const AExpCharacter* C = Char(); const AExpBoss* B = C ? C->GetActiveBoss() : nullptr; return B ? B->GetHealthPct() : 0.f; },
					[]() { return FText::GetEmpty(); },
					FLinearColor(0.75f, 0.1f, 0.05f), 680.f, 20.f)
			]
		];
}

TSharedRef<SWidget> SExpHUD::BuildPrompt()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SBox)
			.Visibility_Lambda([this]() { const AExpCharacter* C = Char(); return (C && !C->GetContextPrompt().IsEmpty()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[
				MakePanel(
					SNew(STextBlock)
					.Font(Font(17, true))
					.ColorAndOpacity(FLinearColor::White)
					.Justification(ETextJustify::Center)
					.Text_Lambda([this]() { const AExpCharacter* C = Char(); return C ? C->GetContextPrompt() : FText::GetEmpty(); }),
					0.55f, FMargin(18.f, 8.f))
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 8.f)
		[
			SNew(SBox)
			.Visibility_Lambda([this]() { const AExpCharacter* C = Char(); return (C && C->IsScanning()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[
				MakeBar(
					[this]() { const AExpCharacter* C = Char(); return C ? C->GetScanProgress() : 0.f; },
					[this]() { const AExpCharacter* C = Char(); return Txt(FString::Printf(TEXT("분석 중... %d%%"), C ? FMath::RoundToInt(C->GetScanProgress() * 100.f) : 0)); },
					FLinearColor(0.2f, 0.85f, 1.f), 460.f, 24.f)
			]
		];
}

TSharedRef<SWidget> SExpHUD::BuildBanner()
{
	auto Alpha = [this]()
	{
		const AExpPlayerController* P = PC();
		if (!P)
		{
			return 0.f;
		}
		const float T = P->BannerTime;
		return FMath::Clamp(FMath::Min(T, 4.5f - T) / 0.6f, 0.f, 1.f);
	};
	return SNew(SVerticalBox)
		.Visibility_Lambda([this]() { const AExpPlayerController* P = PC(); return (P && P->BannerTime > 0.f && !IsScreen(EExpScreen::Title)) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock)
			.Font(Font(44, true))
			.ShadowOffset(FVector2D(2.f, 2.f))
			.ColorAndOpacity_Lambda([Alpha]() { return FSlateColor(FLinearColor(1.f, 0.92f, 0.75f, Alpha())); })
			.Text_Lambda([this]() { return PC() ? PC()->BannerTitle : FText::GetEmpty(); })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock)
			.Font(Font(22))
			.ShadowOffset(FVector2D(1.f, 1.f))
			.ColorAndOpacity_Lambda([Alpha]() { return FSlateColor(FLinearColor(1.f, 1.f, 1.f, Alpha())); })
			.Text_Lambda([this]() { return PC() ? PC()->BannerSubtitle : FText::GetEmpty(); })
		];
}

TSharedRef<SWidget> SExpHUD::BuildDiscoveryCard()
{
	return SNew(SBox)
		.WidthOverride(430.f)
		.Visibility_Lambda([this]() { const AExpPlayerController* P = PC(); return (P && P->DiscoveryTime > 0.f && IsScreen(EExpScreen::Playing)) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		[
			MakePanel(
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Font(Font(14, true))
					.ColorAndOpacity(FLinearColor(0.5f, 1.f, 0.65f))
					.Text_Lambda([this]() { return PC() ? Txt(TEXT("새 일지 기록 · ") + PC()->DiscoveryCategory.ToString()) : FText::GetEmpty(); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
				[
					SNew(STextBlock)
					.Font(Font(24, true))
					.ColorAndOpacity(ColAccent)
					.Text_Lambda([this]() { return PC() ? PC()->DiscoveryTitle : FText::GetEmpty(); })
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Font(Font(15))
					.AutoWrapText(true)
					.ColorAndOpacity(FLinearColor(0.92f, 0.92f, 0.92f))
					.Text_Lambda([this]() { return PC() ? PC()->DiscoveryBody : FText::GetEmpty(); })
				],
				0.7f, FMargin(20.f, 16.f))
		];
}

TSharedRef<SWidget> SExpHUD::BuildToasts()
{
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox).Visibility(EVisibility::HitTestInvisible);
	for (int32 i = 0; i < 5; ++i)
	{
		Box->AddSlot().AutoHeight().Padding(0.f, 3.f)
		[
			SNew(SBox)
			.MaxDesiredWidth(560.f)
			.Visibility_Lambda([this, i]()
			{
				const AExpPlayerController* P = PC();
				return (P && P->Toasts.IsValidIndex(i) && !IsScreen(EExpScreen::Title)) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
			})
			[
				MakePanel(
					SNew(STextBlock)
					.Font(Font(15, true))
					.AutoWrapText(true)
					.ColorAndOpacity_Lambda([this, i]()
					{
						const AExpPlayerController* P = PC();
						if (!P || !P->Toasts.IsValidIndex(i))
						{
							return FSlateColor(FLinearColor::White);
						}
						FLinearColor Col = P->Toasts[i].Color;
						Col.A = FMath::Clamp(P->Toasts[i].TimeLeft / 0.5f, 0.f, 1.f);
						return FSlateColor(Col);
					})
					.Text_Lambda([this, i]()
					{
						const AExpPlayerController* P = PC();
						return (P && P->Toasts.IsValidIndex(i)) ? P->Toasts[i].Text : FText::GetEmpty();
					}),
					0.5f, FMargin(14.f, 6.f))
			]
		];
	}
	return Box;
}

TSharedRef<SWidget> SExpHUD::BuildActionButtons()
{
	const FLinearColor Attack(0.6f, 0.12f, 0.08f, 0.85f);
	const FLinearColor Dodge(0.15f, 0.35f, 0.6f, 0.8f);
	const FLinearColor Action(0.1f, 0.5f, 0.55f, 0.85f);
	const FLinearColor Misc(0.22f, 0.24f, 0.28f, 0.8f);

	TAttribute<FText> ActionLabel = TAttribute<FText>::CreateLambda([this]()
	{
		const AExpCharacter* C = Char();
		if (C && !C->GetScanTarget() && C->GetNearbyCamp())
		{
			return Txt(TEXT("야영지"));
		}
		return Txt(TEXT("분석\n(길게)"));
	});
	TAttribute<FText> SprintLabel = TAttribute<FText>::CreateLambda([this]()
	{
		const AExpCharacter* C = Char();
		return Txt(C && C->IsSprinting() ? TEXT("달리기\nON") : TEXT("달리기"));
	});

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeTouchButton(Txt(TEXT("응급")), [this]() { if (Char()) Char()->UseMedkit(); }, nullptr, Misc, 96.f)
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeTouchButton(Txt(TEXT("점프")), [this]() { if (Char()) Char()->DoJump(); }, [this]() { if (Char()) Char()->StopJumping(); }, Misc, 110.f)
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)
			[
				MakeTouchButton(Txt(TEXT("회피")), [this]() { if (Char()) Char()->Dodge(); }, nullptr, Dodge, 120.f)
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeTouchButton(Txt(TEXT("공격")), [this]() { if (Char()) Char()->Attack(); }, nullptr, Attack, 160.f)
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeTouchButton(ActionLabel, [this]() { if (Char()) Char()->ActionPressed(); }, [this]() { if (Char()) Char()->ActionReleased(); }, Action, 130.f)
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeTouchButton(SprintLabel, [this]() { if (Char()) Char()->ToggleSprint(); }, nullptr, Misc, 110.f)
			]
		];
}

TSharedRef<SWidget> SExpHUD::BuildDeathOverlay()
{
	return SNew(SBorder)
		.BorderImage(&WhiteBrush)
		.BorderBackgroundColor(FLinearColor(0.15f, 0.f, 0.f, 0.55f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Visibility_Lambda([this]() { const AExpCharacter* C = Char(); return (C && C->IsDead() && IsScreen(EExpScreen::Playing)) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		[
			SNew(STextBlock)
			.Font(Font(40, true))
			.ColorAndOpacity(FLinearColor(1.f, 0.8f, 0.75f))
			.Text(Txt(TEXT("쓰러졌습니다...")))
		];
}

// ------------------------------------------------------------------------------------------------
// Journal
// ------------------------------------------------------------------------------------------------

FText SExpHUD::GetEntryLabel(const FExpJournalDef& Def) const
{
	const UExpGameInstance* G = GI();
	const bool bFound = G && G->IsDiscovered(Def.Id);
	const bool bSubmitted = G && G->IsSubmitted(Def.Id);
	if (!bFound)
	{
		return Txt(FString::Printf(TEXT("???   (미확인 %s)"), *ExpData::CategoryName(Def.Category).ToString()));
	}
	return Txt(FString::Printf(TEXT("%s %s   [%s]"), bSubmitted ? TEXT("✔") : TEXT("✎"), *Def.Title.ToString(), *ExpData::CategoryName(Def.Category).ToString()));
}

void SExpHUD::RefreshJournal()
{
	if (!JournalList.IsValid())
	{
		return;
	}
	JournalList->ClearChildren();
	const UExpGameInstance* G = GI();

	for (const FExpJournalDef& Def : ExpData::Journal())
	{
		if (Def.Region != JournalRegion)
		{
			continue;
		}
		const bool bFound = G && G->IsDiscovered(Def.Id);
		const FName Id = Def.Id;
		JournalList->AddSlot().Padding(0.f, 3.f)
		[
			SNew(SButton)
			.ButtonColorAndOpacity_Lambda([this, Id, bFound]()
			{
				if (SelectedEntry == Id)
				{
					return FSlateColor(FLinearColor(0.35f, 0.3f, 0.12f));
				}
				return FSlateColor(bFound ? FLinearColor(0.12f, 0.2f, 0.16f) : FLinearColor(0.1f, 0.1f, 0.12f));
			})
			.ContentPadding(FMargin(14.f, 10.f))
			.OnClicked_Lambda([this, Id]() { SelectedEntry = Id; return FReply::Handled(); })
			[
				SNew(STextBlock)
				.Font(Font(16, bFound))
				.ColorAndOpacity(bFound ? FLinearColor::White : ColMuted)
				.Text(GetEntryLabel(Def))
			]
		];
	}
}

TSharedRef<SWidget> SExpHUD::BuildJournal()
{
	TSharedRef<SHorizontalBox> Tabs = SNew(SHorizontalBox);
	for (int32 R = 0; R < ExpRegionCount; ++R)
	{
		const EExpRegion Region = (EExpRegion)R;
		Tabs->AddSlot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
		[
			MakeButton(
				TAttribute<FText>::CreateLambda([this, Region]()
				{
					const UExpGameInstance* G = GI();
					const int32 Count = G ? G->CountDiscovered(Region, true) : 0;
					int32 Total = 0;
					for (const FExpJournalDef& D : ExpData::Journal())
					{
						Total += D.Region == Region ? 1 : 0;
					}
					return Txt(FString::Printf(TEXT("%s  %d/%d"), *ExpData::Region(Region).Name.ToString(), Count, Total));
				}),
				[this, Region]()
				{
					JournalRegion = Region;
					SelectedEntry = NAME_None;
					RefreshJournal();
				},
				TAttribute<FSlateColor>::CreateLambda([this, Region]()
				{
					return FSlateColor(JournalRegion == Region ? FLinearColor(0.5f, 0.38f, 0.12f) : FLinearColor(0.16f, 0.18f, 0.22f));
				}),
				0.f, 16)
		];
	}

	auto Selected = [this]() -> const FExpJournalDef* { return ExpData::FindEntry(SelectedEntry); };

	return SNew(SBorder)
		.BorderImage(&WhiteBrush)
		.BorderBackgroundColor(FLinearColor(0.02f, 0.025f, 0.035f, 0.94f))
		.Padding(FMargin(48.f, 36.f))
		.Visibility_Lambda([this]() { return IsScreen(EExpScreen::Journal) ? EVisibility::Visible : EVisibility::Collapsed; })
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(STextBlock).Font(Font(36, true)).ColorAndOpacity(ColAccent).Text(Txt(TEXT("탐험 일지")))
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(24.f, 0.f)
				[
					SNew(STextBlock)
					.Font(Font(16))
					.ColorAndOpacity(ColMuted)
					.Text_Lambda([this]()
					{
						const UExpGameInstance* G = GI();
						if (!G)
						{
							return FText::GetEmpty();
						}
						return Txt(FString::Printf(TEXT("전체 기록 %d/%d · 보고 완료 %d · 수호자 격파 %d/6 · 연구 포인트 %d"),
							G->TotalDiscovered(), ExpData::TotalEntryCount(), G->Progress.Submitted.Num(), G->Progress.DefeatedBosses.Num(), G->Progress.ResearchPoints));
					})
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					MakeButton(Txt(TEXT("닫기")), [this]() { if (PC()) PC()->CloseMenus(); }, FSlateColor(ColButtonWarn), 120.f)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 18.f, 0.f, 8.f)
			[
				SNew(SScrollBox).Orientation(Orient_Horizontal)
				+ SScrollBox::Slot()[ Tabs ]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
			[
				SNew(STextBlock)
				.Font(Font(15))
				.ColorAndOpacity(FLinearColor(0.85f, 0.85f, 0.8f))
				.Text_Lambda([this]()
				{
					const UExpGameInstance* G = GI();
					if (!G)
					{
						return FText::GetEmpty();
					}
					const FExpRegionDef& R = ExpData::Region(JournalRegion);
					const FExpBossDef* Boss = ExpData::RegionBoss(JournalRegion);
					FString BossState = TEXT("봉인됨");
					if (G->IsRegionBossDefeated(JournalRegion))
					{
						BossState = TEXT("격파");
					}
					else if (G->IsRegionBossUnlocked(JournalRegion))
					{
						BossState = TEXT("깨어남");
					}
					return Txt(FString::Printf(TEXT("%s — %s   ·   수호자 '%s': %s (기록 %d/%d 필요)"),
						*R.Name.ToString(), *R.Subtitle.ToString(), Boss ? *Boss->Name.ToString() : TEXT("-"), *BossState,
						G->CountDiscovered(JournalRegion, false), R.BossUnlockCount));
				})
			]
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.45f).Padding(0.f, 0.f, 20.f, 0.f)
				[
					SAssignNew(JournalList, SScrollBox)
				]
				+ SHorizontalBox::Slot().FillWidth(0.55f)
				[
					MakePanel(
						SNew(SScrollBox)
						+ SScrollBox::Slot()
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock)
								.Font(Font(14, true))
								.ColorAndOpacity(FLinearColor(0.5f, 0.9f, 1.f))
								.Text_Lambda([this, Selected]()
								{
									const FExpJournalDef* D = Selected();
									return D ? ExpData::CategoryName(D->Category) : FText::GetEmpty();
								})
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 12.f)
							[
								SNew(STextBlock)
								.Font(Font(28, true))
								.ColorAndOpacity(ColAccent)
								.AutoWrapText(true)
								.Text_Lambda([this, Selected]()
								{
									const FExpJournalDef* D = Selected();
									if (!D)
									{
										return Txt(TEXT("항목을 선택하세요"));
									}
									const UExpGameInstance* G = GI();
									return (G && G->IsDiscovered(D->Id)) ? D->Title : Txt(TEXT("미확인 대상"));
								})
							]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock)
								.Font(Font(18))
								.ColorAndOpacity(FLinearColor(0.93f, 0.93f, 0.9f))
								.AutoWrapText(true)
								.Text_Lambda([this, Selected]()
								{
									const FExpJournalDef* D = Selected();
									if (!D)
									{
										return Txt(TEXT("왼쪽 목록에서 기록을 선택하면 상세 내용이 표시됩니다.\n\n✎ = 기록됨 (보고 전),  ✔ = 본부에 보고 완료"));
									}
									const UExpGameInstance* G = GI();
									if (G && G->IsDiscovered(D->Id))
									{
										return D->Body;
									}
									if (D->Category == EExpCategory::Boss)
									{
										return Txt(TEXT("이 지역의 수호자를 쓰러뜨리면 기록됩니다."));
									}
									return Txt(TEXT("아직 발견하지 못했다. 이 지역 어딘가에서 빛나는 흔적을 찾아 분석하자."));
								})
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 16.f, 0.f, 0.f)
							[
								SNew(STextBlock)
								.Font(Font(15, true))
								.ColorAndOpacity(FLinearColor(1.f, 0.7f, 0.4f))
								.AutoWrapText(true)
								.Text_Lambda([this, Selected]()
								{
									const FExpJournalDef* D = Selected();
									if (!D)
									{
										return FText::GetEmpty();
									}
									FString Info;
									if (D->Condition != EExpScanCondition::None)
									{
										Info += TEXT("관찰 조건: ") + ExpData::ConditionName(D->Condition).ToString() + TEXT("\n");
									}
									Info += FString::Printf(TEXT("연구 가치: %d 포인트"), D->ResearchPoints);
									const UExpGameInstance* G = GI();
									if (G && G->IsDiscovered(D->Id))
									{
										Info += G->IsSubmitted(D->Id) ? TEXT(" · 본부 보고 완료") : TEXT(" · 미보고 (야영지에서 제출)");
									}
									return Txt(Info);
								})
							]
						],
						0.6f, FMargin(28.f))
				]
			]
		];
}

// ------------------------------------------------------------------------------------------------
// Camp menu
// ------------------------------------------------------------------------------------------------

void SExpHUD::RefreshCampMenu()
{
	if (!TravelList.IsValid())
	{
		return;
	}
	TravelList->ClearChildren();
	const UExpGameInstance* G = GI();
	const AExpCamp* Current = PC() ? PC()->GetActiveCamp() : nullptr;
	if (!G)
	{
		return;
	}
	int32 Added = 0;
	for (const FExpCampDef& Def : ExpData::Camps())
	{
		if (!G->IsCampActivated(Def.Id) || (Current && Current->GetCampId() == Def.Id))
		{
			continue;
		}
		const FName Id = Def.Id;
		TravelList->AddSlot().AutoHeight().Padding(0.f, 4.f)
		[
			MakeButton(Txt(FString::Printf(TEXT("%s  (%s)"), *Def.Name.ToString(), *ExpData::Region(Def.Region).Name.ToString())),
				[this, Id]() { if (PC()) PC()->UI_FastTravel(Id); }, FSlateColor(ColButton), 360.f, 16)
		];
		++Added;
	}
	if (Added == 0)
	{
		TravelList->AddSlot().AutoHeight()
		[
			SNew(STextBlock).Font(Font(15)).ColorAndOpacity(ColMuted).AutoWrapText(true)
			.Text(Txt(TEXT("다른 야영지를 발견하면 이곳에서 빠르게 이동할 수 있습니다.")))
		];
	}
}

TSharedRef<SWidget> SExpHUD::BuildCampMenu()
{
	TSharedRef<SVerticalBox> Upgrades = SNew(SVerticalBox);
	const EExpUpgrade AllUpgrades[4] = { EExpUpgrade::Health, EExpUpgrade::Stamina, EExpUpgrade::Damage, EExpUpgrade::Scanner };
	for (EExpUpgrade U : AllUpgrades)
	{
		Upgrades->AddSlot().AutoHeight().Padding(0.f, 5.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Font(Font(17, true)).ColorAndOpacity(FLinearColor::White)
					.Text_Lambda([this, U]()
					{
						const UExpGameInstance* G = GI();
						return Txt(FString::Printf(TEXT("%s  Lv.%d/%d"), *UExpGameInstance::UpgradeName(U).ToString(),
							G ? G->GetUpgradeLevel(U) : 0, UExpGameInstance::MaxUpgradeLevel));
					})
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Font(Font(14)).ColorAndOpacity(ColMuted).Text(UExpGameInstance::UpgradeDescription(U))
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				MakeButton(
					TAttribute<FText>::CreateLambda([this, U]()
					{
						const UExpGameInstance* G = GI();
						if (G && G->GetUpgradeLevel(U) >= UExpGameInstance::MaxUpgradeLevel)
						{
							return Txt(TEXT("최대"));
						}
						return Txt(FString::Printf(TEXT("강화 (%d)"), G ? G->GetUpgradeCost(U) : 0));
					}),
					[this, U]() { if (PC()) PC()->UI_Upgrade(U); },
					TAttribute<FSlateColor>::CreateLambda([this, U]()
					{
						const UExpGameInstance* G = GI();
						const bool bCan = G && G->GetUpgradeLevel(U) < UExpGameInstance::MaxUpgradeLevel && G->Progress.ResearchPoints >= G->GetUpgradeCost(U);
						return FSlateColor(bCan ? ColButtonGood : FLinearColor(0.2f, 0.2f, 0.22f));
					}),
					150.f, 16)
			]
		];
	}

	TSharedRef<SWidget> LeftColumn =
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Font(Font(20, true)).ColorAndOpacity(ColAccent).Text(Txt(TEXT("본부 보고")))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f)
		[
			SNew(STextBlock).Font(Font(16)).ColorAndOpacity(FLinearColor::White).AutoWrapText(true)
			.Text_Lambda([this]()
			{
				const UExpGameInstance* G = GI();
				return G ? Txt(FString::Printf(TEXT("미제출 기록 %d건 · 보유 연구 포인트 %d"), G->PendingReportCount(), G->Progress.ResearchPoints)) : FText::GetEmpty();
			})
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 18.f)
		[
			MakeButton(Txt(TEXT("무전으로 보고서 제출")), [this]() { if (PC()) PC()->UI_SubmitReport(); }, FSlateColor(ColButtonGood), 360.f)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Font(Font(20, true)).ColorAndOpacity(ColAccent).Text(Txt(TEXT("장비 강화")))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			Upgrades
		];

	TSharedRef<SWidget> RightColumn =
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Font(Font(20, true)).ColorAndOpacity(ColAccent).Text(Txt(TEXT("빠른 이동")))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 18.f)
		[
			SAssignNew(TravelList, SVerticalBox)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
		[
			SNew(SBox)
			.Visibility_Lambda([this]()
			{
				const UExpGameInstance* G = GI();
				const AExpCamp* Camp = PC() ? PC()->GetActiveCamp() : nullptr;
				return (G && Camp && Camp->IsMainBase() && G->IsFinalBossDefeated()) ? EVisibility::Visible : EVisibility::Collapsed;
			})
			[
				MakeButton(Txt(TEXT("최종 보고서 제출 — 귀환")), [this]() { if (PC()) PC()->UI_FinalReport(); }, FSlateColor(FLinearColor(0.6f, 0.45f, 0.1f)), 360.f, 20)
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeButton(Txt(TEXT("출발하기")), [this]() { if (PC()) PC()->CloseMenus(); }, FSlateColor(ColButtonWarn), 360.f, 20)
		];

	return SNew(SBorder)
		.BorderImage(&WhiteBrush)
		.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.45f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Visibility_Lambda([this]() { return IsScreen(EExpScreen::Camp) ? EVisibility::Visible : EVisibility::Collapsed; })
		[
			SNew(SBox)
			.WidthOverride(1080.f)
			.MaxDesiredHeight(860.f)
			[
				MakePanel(
					SNew(SScrollBox)
					+ SScrollBox::Slot()
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Font(Font(34, true)).ColorAndOpacity(FLinearColor::White)
							.Text_Lambda([this]()
							{
								const AExpCamp* Camp = PC() ? PC()->GetActiveCamp() : nullptr;
								return Camp ? Camp->GetCampName() : FText::GetEmpty();
							})
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 22.f)
						[
							SNew(STextBlock).Font(Font(16)).ColorAndOpacity(ColMuted)
							.Text(Txt(TEXT("모닥불 곁에서 휴식했다. 체력과 응급 키트가 모두 회복되었고 진행 상황이 저장되었다.")))
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(0.55f).Padding(0.f, 0.f, 30.f, 0.f)[ LeftColumn ]
							+ SHorizontalBox::Slot().FillWidth(0.45f)[ RightColumn ]
						]
					],
					0.92f, FMargin(40.f, 32.f))
			]
		];
}

// ------------------------------------------------------------------------------------------------
// Title & ending
// ------------------------------------------------------------------------------------------------

TSharedRef<SWidget> SExpHUD::BuildTitle()
{
	return SNew(SBorder)
		.BorderImage(&WhiteBrush)
		.BorderBackgroundColor(FLinearColor(0.01f, 0.015f, 0.025f, 0.55f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Visibility_Lambda([this]() { return (IsScreen(EExpScreen::Title) || IsScreen(EExpScreen::Loading)) ? EVisibility::Visible : EVisibility::Collapsed; })
		[
			SNew(SBox)
			.WidthOverride(900.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock).Font(Font(80, true)).ColorAndOpacity(ColAccent).ShadowOffset(FVector2D(3.f, 3.f))
					.Text(Txt(TEXT("탐험 일지")))
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 26.f)
				[
					SNew(STextBlock).Font(Font(22, true)).ColorAndOpacity(FLinearColor(0.85f, 0.85f, 0.8f))
					.Text(Txt(TEXT("E X P E D I T I O N   L O G")))
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 36.f)
				[
					SNew(STextBlock).Font(Font(18)).ColorAndOpacity(FLinearColor::White).AutoWrapText(true).Justification(ETextJustify::Center)
					.Text(Txt(TEXT("20년 전, 지도에 없는 섬으로 떠난 1차 원정대는 돌아오지 못했다.\n당신은 2차 원정대의 기록관이다. 섬의 생물과 유적, 그리고 섬을 지키는 수호자들에 대해\n알아낸 모든 것을 일지에 기록하라. 그리고 반드시 살아서 본부로 돌아와 보고하라.")))
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(SHorizontalBox)
					.Visibility_Lambda([this]() { return IsScreen(EExpScreen::Title) ? EVisibility::Visible : EVisibility::Collapsed; })
					+ SHorizontalBox::Slot().AutoWidth().Padding(10.f, 0.f)
					[
						MakeButton(Txt(TEXT("새 탐험 시작")), [this]() { if (PC()) PC()->UI_StartNew(); }, FSlateColor(ColButtonGood), 280.f, 24)
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(10.f, 0.f)
					[
						SNew(SBox)
						.Visibility_Lambda([this]() { return (PC() && PC()->HasSave()) ? EVisibility::Visible : EVisibility::Collapsed; })
						[
							MakeButton(Txt(TEXT("이어하기")), [this]() { if (PC()) PC()->UI_Continue(); }, FSlateColor(ColButton), 280.f, 24)
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock)
					.Visibility_Lambda([this]() { return IsScreen(EExpScreen::Loading) ? EVisibility::Visible : EVisibility::Collapsed; })
					.Font(Font(24, true))
					.ColorAndOpacity(FLinearColor(0.6f, 0.9f, 1.f))
					.Text(Txt(TEXT("섬을 생성하는 중입니다... 잠시만 기다려 주세요")))
				]
			]
		];
}

TSharedRef<SWidget> SExpHUD::BuildEnding()
{
	return SNew(SBorder)
		.BorderImage(&WhiteBrush)
		.BorderBackgroundColor(FLinearColor(0.01f, 0.01f, 0.02f, 0.88f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Visibility_Lambda([this]() { return IsScreen(EExpScreen::Ending) ? EVisibility::Visible : EVisibility::Collapsed; })
		[
			SNew(SBox)
			.WidthOverride(900.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock).Font(Font(64, true)).ColorAndOpacity(ColAccent).Text(Txt(TEXT("탐험 완료")))
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f, 0.f, 30.f)
				[
					SNew(STextBlock).Font(Font(20)).ColorAndOpacity(FLinearColor::White).AutoWrapText(true).Justification(ETextJustify::Center)
					.Text(Txt(TEXT("귀환선의 갑판에서 마지막 페이지를 덮는다.\n1차 원정대가 끝내 전하지 못한 기록과 함께, 섬의 기억은 이제 본부에 남았다.")))
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock).Font(Font(22, true)).ColorAndOpacity(FLinearColor(0.9f, 0.95f, 1.f)).Justification(ETextJustify::Center)
					.Text_Lambda([this]()
					{
						const UExpGameInstance* G = GI();
						if (!G)
						{
							return FText::GetEmpty();
						}
						const int32 Found = G->TotalDiscovered();
						const int32 Total = ExpData::TotalEntryCount();
						const float Pct = Total > 0 ? 100.f * Found / Total : 0.f;
						const int32 Minutes = FMath::FloorToInt(G->Progress.PlayTime / 60.f);
						const TCHAR* Grade = Pct >= 99.f ? TEXT("전설의 기록관") : (Pct >= 80.f ? TEXT("베테랑 탐험가") : (Pct >= 60.f ? TEXT("숙련 탐험가") : TEXT("신참 탐험가")));
						return Txt(FString::Printf(TEXT("일지 완성도 %d/%d (%.0f%%)\n수호자 격파 %d/6\n탐험 시간 %d시간 %d분 · 쓰러진 횟수 %d\n\n칭호: %s"),
							Found, Total, Pct, G->Progress.DefeatedBosses.Num(), Minutes / 60, Minutes % 60, G->Progress.Deaths, Grade));
					})
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 36.f, 0.f, 0.f)
				[
					MakeButton(Txt(TEXT("계속 탐험하기")), [this]() { if (PC()) PC()->UI_ContinueAfterEnding(); }, FSlateColor(ColButton), 300.f, 22)
				]
			]
		];
}
