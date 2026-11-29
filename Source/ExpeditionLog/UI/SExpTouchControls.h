#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Widgets/SLeafWidget.h"

class AExpPlayerController;

/**
 * Full screen touch layer: a floating virtual joystick on the left part of the screen and
 * drag-to-look camera control everywhere else. Buttons drawn above it take priority.
 * Mouse dragging is supported too, for testing on desktop with -touchui.
 */
class SExpTouchControls : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SExpTouchControls) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AExpPlayerController>, Owner)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override { return FVector2D(100.f, 100.f); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	virtual FReply OnTouchStarted(const FGeometry& MyGeometry, const FPointerEvent& InTouchEvent) override;
	virtual FReply OnTouchMoved(const FGeometry& MyGeometry, const FPointerEvent& InTouchEvent) override;
	virtual FReply OnTouchEnded(const FGeometry& MyGeometry, const FPointerEvent& InTouchEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;

private:
	bool PointerDown(const FGeometry& Geometry, int32 Pointer, const FVector2D& ScreenPos);
	void PointerMove(const FGeometry& Geometry, int32 Pointer, const FVector2D& ScreenPos);
	bool PointerUp(int32 Pointer);
	void ResetAll();

	TWeakObjectPtr<AExpPlayerController> Owner;
	int32 MovePointer = INDEX_NONE;
	int32 LookPointer = INDEX_NONE;
	FVector2D MoveOrigin = FVector2D::ZeroVector;
	FVector2D MoveCurrent = FVector2D::ZeroVector;
	FVector2D LookLast = FVector2D::ZeroVector;
	float StickRadius = 110.f;

	FSlateRoundedBoxBrush CircleBrush = FSlateRoundedBoxBrush(FLinearColor::White, 400.f);
};
