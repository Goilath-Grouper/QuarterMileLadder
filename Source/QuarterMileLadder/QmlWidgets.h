#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "QmlKit.h"
#include "Rendering/DrawElements.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"

// Reports where the pointer drags across it: used to move the on-screen controls and to aim the photo camera.
class SQmlDrag : public SLeafWidget
{
public:
	using FPoint = TFunction<void(FVector2f)>;
	SLATE_BEGIN_ARGS(SQmlDrag) {}
		SLATE_ARGUMENT(FPoint, Down)
		SLATE_ARGUMENT(FPoint, Drag)
		SLATE_ARGUMENT(FPoint, Slide)
		SLATE_ARGUMENT(TFunction<void()>, Up)
		SLATE_ARGUMENT(TFunction<void(float)>, Roll)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs) { Down = InArgs._Down; Drag = InArgs._Drag; Slide = InArgs._Slide; Up = InArgs._Up; Roll = InArgs._Roll; }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(10.0, 10.0); }
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		bOther = Event.GetEffectingButton() == EKeys::RightMouseButton;
		Last = Where(Geometry, Event);
		if (Down) { Down(Last); }
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (!HasMouseCapture())
		{
			return FReply::Unhandled();
		}
		const FVector2f Now = Where(Geometry, Event), By = Now - Last;
		Last = Now;
		if (Slide && bOther) { Slide(By); }
		else if (Drag) { Drag(Slide ? By : Now); } // with a second button the caller wants steps, not places
		return FReply::Handled();
	}
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (Up) { Up(); }
		return FReply::Handled().ReleaseMouseCapture();
	}
	virtual FReply OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (!Roll)
		{
			return FReply::Unhandled();
		}
		Roll(Event.GetWheelDelta());
		return FReply::Handled();
	}
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const override { return Layer; }

private:
	static FVector2f Where(const FGeometry& Geometry, const FPointerEvent& Event)
	{
		const auto P = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
		return FVector2f(static_cast<float>(P.X), static_cast<float>(P.Y));
	}
	FPoint Down, Drag, Slide;
	TFunction<void()> Up;
	TFunction<void(float)> Roll;
	FVector2f Last = FVector2f(0.f, 0.f);
	bool bOther = false;
};

// A slider. Value and Set use 0 to 1.
class SQmlLevel : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SQmlLevel) {}
		SLATE_ARGUMENT(TFunction<float()>, Value)
		SLATE_ARGUMENT(TFunction<void(float)>, Set)
		SLATE_ARGUMENT(TFunction<void()>, Done)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs) { Value = InArgs._Value; Set = InArgs._Set; Done = InArgs._Done; }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(420.0, 40.0); }
	virtual bool ComputeVolatility() const override { return true; }
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		Move(Geometry, Event);
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (!HasMouseCapture())
		{
			return FReply::Unhandled();
		}
		Move(Geometry, Event);
		return FReply::Handled();
	}
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (Done) { Done(); }
		return FReply::Handled().ReleaseMouseCapture();
	}
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const override
	{
		const float Wide = static_cast<float>(Geometry.GetLocalSize().X), Mid = static_cast<float>(Geometry.GetLocalSize().Y) * .5f, X = 12.f + (Wide - 24.f) * FMath::Clamp(Value(), 0.f, 1.f);
		const auto Bar = [&](float From, float To, const TCHAR* Hex, float Thick) { FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), TArray<FVector2f>({ FVector2f(From, Mid), FVector2f(To, Mid) }), ESlateDrawEffect::None, QmlKit::Colour(FString(Hex)), true, Thick); };
		Bar(10.f, Wide - 10.f, QmlKit::Edge, 10.f);
		Layer++;
		Bar(10.f, FMath::Max(11.f, X), QmlKit::Cyan, 10.f);
		Layer++;
		Bar(X - 8.f, X + 8.f, QmlKit::Ink, 30.f);
		return Layer;
	}

private:
	void Move(const FGeometry& Geometry, const FPointerEvent& Event)
	{
		const auto P = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
		const float Wide = static_cast<float>(Geometry.GetLocalSize().X);
		Set(FMath::Clamp((static_cast<float>(P.X) - 12.f) / FMath::Max(1.f, Wide - 24.f), 0.f, 1.f));
	}
	TFunction<float()> Value;
	TFunction<void(float)> Set;
	TFunction<void()> Done;
};
