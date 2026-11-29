#include "SExpTouchControls.h"

#include "ExpPlayerController.h"
#include "InputCoreTypes.h"
#include "Rendering/DrawElements.h"

void SExpTouchControls::Construct(const FArguments& InArgs)
{
	Owner = InArgs._Owner;
}

bool SExpTouchControls::PointerDown(const FGeometry& Geometry, int32 Pointer, const FVector2D& ScreenPos)
{
	const FVector2D Local = Geometry.AbsoluteToLocal(ScreenPos);
	const FVector2D Size = Geometry.GetLocalSize();

	if (MovePointer == INDEX_NONE && Local.X < Size.X * 0.42f)
	{
		MovePointer = Pointer;
		MoveOrigin = Local;
		MoveCurrent = Local;
		return true;
	}
	if (LookPointer == INDEX_NONE)
	{
		LookPointer = Pointer;
		LookLast = Local;
		return true;
	}
	return false;
}

void SExpTouchControls::PointerMove(const FGeometry& Geometry, int32 Pointer, const FVector2D& ScreenPos)
{
	const FVector2D Local = Geometry.AbsoluteToLocal(ScreenPos);
	AExpPlayerController* PC = Owner.Get();

	if (Pointer == MovePointer)
	{
		MoveCurrent = Local;
		FVector2D Delta = MoveCurrent - MoveOrigin;
		const float Len = Delta.Size();
		if (Len > StickRadius * 1.6f)
		{
			// Let the stick follow the finger so the player never runs out of travel.
			MoveOrigin = MoveCurrent - Delta / Len * StickRadius * 1.6f;
			Delta = MoveCurrent - MoveOrigin;
		}
		FVector2D Move = Delta / StickRadius;
		if (Move.Size() > 1.f)
		{
			Move.Normalize();
		}
		if (PC)
		{
			// Screen up = forward.
			PC->SetTouchMove(FVector2D(Move.X, -Move.Y));
		}
	}
	else if (Pointer == LookPointer)
	{
		const FVector2D Delta = Local - LookLast;
		LookLast = Local;
		if (PC)
		{
			PC->AddTouchLook(Delta);
		}
	}
}

bool SExpTouchControls::PointerUp(int32 Pointer)
{
	bool bHandled = false;
	if (Pointer == MovePointer)
	{
		MovePointer = INDEX_NONE;
		if (AExpPlayerController* PC = Owner.Get())
		{
			PC->SetTouchMove(FVector2D::ZeroVector);
		}
		bHandled = true;
	}
	if (Pointer == LookPointer)
	{
		LookPointer = INDEX_NONE;
		bHandled = true;
	}
	return bHandled;
}

void SExpTouchControls::ResetAll()
{
	MovePointer = INDEX_NONE;
	LookPointer = INDEX_NONE;
	if (AExpPlayerController* PC = Owner.Get())
	{
		PC->SetTouchMove(FVector2D::ZeroVector);
	}
}

FReply SExpTouchControls::OnTouchStarted(const FGeometry& MyGeometry, const FPointerEvent& InTouchEvent)
{
	if (PointerDown(MyGeometry, (int32)InTouchEvent.GetPointerIndex(), InTouchEvent.GetScreenSpacePosition()))
	{
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}
	return FReply::Unhandled();
}

FReply SExpTouchControls::OnTouchMoved(const FGeometry& MyGeometry, const FPointerEvent& InTouchEvent)
{
	PointerMove(MyGeometry, (int32)InTouchEvent.GetPointerIndex(), InTouchEvent.GetScreenSpacePosition());
	return FReply::Handled();
}

FReply SExpTouchControls::OnTouchEnded(const FGeometry& MyGeometry, const FPointerEvent& InTouchEvent)
{
	if (PointerUp((int32)InTouchEvent.GetPointerIndex()))
	{
		return FReply::Handled().ReleaseMouseCapture();
	}
	return FReply::Unhandled();
}

FReply SExpTouchControls::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton &&
		PointerDown(MyGeometry, (int32)MouseEvent.GetPointerIndex(), MouseEvent.GetScreenSpacePosition()))
	{
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}
	return FReply::Unhandled();
}

FReply SExpTouchControls::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (HasMouseCapture())
	{
		PointerMove(MyGeometry, (int32)MouseEvent.GetPointerIndex(), MouseEvent.GetScreenSpacePosition());
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

FReply SExpTouchControls::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (PointerUp((int32)MouseEvent.GetPointerIndex()))
	{
		return FReply::Handled().ReleaseMouseCapture();
	}
	return FReply::Unhandled();
}

void SExpTouchControls::OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent)
{
	ResetAll();
}

int32 SExpTouchControls::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const bool bActive = MovePointer != INDEX_NONE;
	const FVector2D Center = bActive ? MoveOrigin : FVector2D(Size.X * 0.13f, Size.Y * 0.74f);

	FVector2D Knob = Center;
	if (bActive)
	{
		FVector2D Delta = MoveCurrent - MoveOrigin;
		if (Delta.Size() > StickRadius)
		{
			Delta = Delta.GetSafeNormal() * StickRadius;
		}
		Knob = Center + Delta;
	}

	auto DrawCircle = [&](const FVector2D& C, float Radius, const FLinearColor& Color, int32 Layer)
	{
		const FVector2D Diameter(Radius * 2.f, Radius * 2.f);
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			Layer,
			AllottedGeometry.ToPaintGeometry(Diameter, FSlateLayoutTransform(C - FVector2D(Radius, Radius))),
			&CircleBrush,
			ESlateDrawEffect::None,
			Color);
	};

	DrawCircle(Center, StickRadius, FLinearColor(1.f, 1.f, 1.f, bActive ? 0.16f : 0.07f), LayerId);
	DrawCircle(Knob, StickRadius * 0.42f, FLinearColor(1.f, 1.f, 1.f, bActive ? 0.55f : 0.18f), LayerId + 1);
	return LayerId + 1;
}
