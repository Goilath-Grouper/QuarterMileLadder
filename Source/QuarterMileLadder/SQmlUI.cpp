#include "SQmlUI.h"

#include "QmlGraphics.h"
#include "QmlKit.h"
#include "QmlWidgets.h"

#include <algorithm>

#include "Brushes/SlateRoundedBoxBrush.h"
#include "HAL/PlatformMisc.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace QmlKit;

namespace
{
	const TCHAR* const Pitch[] = { TEXT("Welcome! I can smell that prize money from here."), TEXT("For you? A special price. Special for me, that is."), TEXT("No refunds, no returns, no eye contact with the mechanic."), TEXT("Low miles! Some of them were even forwards.") };
	const TCHAR* const Rant[] = { TEXT("MORE BOOST! Wait, where did I put my other eyebrow?"), TEXT("I torqued that bolt to \"yes\". Very precise."), TEXT("I had hair before I met your gearbox."), TEXT("Extra parts left over? That is free weight reduction!") };

	// what the rev counter needs, for either kind of race
	struct FQmlEngine { float Rpm = 0.f, Lo = 0.f, Hi = 0.f; int32 Limit = 8000, Top = 9; bool bGreen = false; };

	FQmlEngine ReadEngine(const QML::Director& D)
	{
		FQmlEngine E;
		if (D.street)
		{
			E.Rpm = static_cast<float>(QML::StreetRevs(D.street->r[0]));
			E.Limit = QML::Revs[D.street->car->rev].rpm;
		}
		else if (D.roam)
		{
			E.Rpm = static_cast<float>(D.roam->Revs());
			E.Limit = QML::Revs[D.career.S.own.empty() ? 1 : D.career.Lead().rev].rpm;
		}
		else if (D.race)
		{
			const QML::Runner& Me = D.race->me;
			E.Rpm = static_cast<float>(Me.rpm);
			E.Limit = Me.s.rev;
			if (!D.race->Warming())
			{
				const bool bLaunch = D.race->clock <= 0;
				E.bGreen = bLaunch || (!Me.s.autoBox && Me.g < Me.s.Top());
				E.Lo = static_cast<float>(bLaunch ? Me.s.launch0 : Me.s.lo);
				E.Hi = bLaunch ? static_cast<float>(Me.s.launch1) : .95f;
			}
		}
		E.Top = FMath::CeilToInt(static_cast<float>(E.Limit) / 960.f);
		return E;
	}

	// The dyno sheet: two curves for the car as it is, faint ones for the factory car, and a marker while a pull runs.
	class SDyno : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SDyno) : _Top(1.f) {}
			SLATE_ARGUMENT(FDynoLine, Mine)
			SLATE_ARGUMENT(FDynoLine, Base)
			SLATE_ARGUMENT(FDynoLine, Nos)
			SLATE_ARGUMENT(float, Top)
			SLATE_ARGUMENT(const float*, At)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs) { Mine = InArgs._Mine; Base = InArgs._Base; Nos = InArgs._Nos; Top = InArgs._Top; At = InArgs._At; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(500.0, 300.0); }
		virtual bool ComputeVolatility() const override { return true; }
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const override
		{
			const auto Area = Geometry.GetLocalSize();
			const float W = static_cast<float>(Area.X), H = static_cast<float>(Area.Y);
			const auto Line = [&](const TArray<FVector2f>& P, const FString& Hex, float Alpha, float Width) { FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), P, ESlateDrawEffect::None, Colour(Hex, Alpha), true, Width); };
			for (int32 i = 0; i <= 4; i++)
			{
				const float Y = 4.f + (H - 8.f) * static_cast<float>(i) / 4.f, X = 4.f + (W - 8.f) * static_cast<float>(i) / 4.f;
				Line({ FVector2f(4.f, Y), FVector2f(W - 4.f, Y) }, Edge, 1.f, 1.f);
				Line({ FVector2f(X, 4.f), FVector2f(X, H - 4.f) }, Edge, 1.f, 1.f);
			}
			Layer++;
			const auto Plot = [&](const TArray<float>& V, const FString& Hex, float Alpha, float Width)
			{
				TArray<FVector2f> P;
				for (int32 i = 0; i < V.Num(); i++)
				{
					P.Add(FVector2f(4.f + (W - 8.f) * static_cast<float>(i) / static_cast<float>(V.Num() - 1), H - 4.f - (H - 8.f) * V[i] / Top));
				}
				if (P.Num() > 1)
				{
					Line(P, Hex, Alpha, Width);
				}
			};
			Plot(Base.Hp, Hot, .35f, 2.f);
			Plot(Base.Torque, Cyan, .35f, 2.f);
			Plot(Nos.Hp, Amber, .8f, 2.f);
			Plot(Mine.Torque, Cyan, 1.f, 3.5f);
			Plot(Mine.Hp, Hot, 1.f, 3.5f);
			if (At && *At >= 0.f)
			{
				Layer++;
				const float X = 4.f + (W - 8.f) * *At;
				Line({ FVector2f(X, 4.f), FVector2f(X, H - 4.f) }, TEXT("#ffffff"), .9f, 2.f);
			}
			return Layer;
		}

	private:
		FDynoLine Mine, Base, Nos;
		float Top = 1.f;
		const float* At = nullptr;
	};

	// Rev counter drawn like the real thing: chrome ring, printed dial, red line, tapered needle and a shift light.
	class STacho : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(STacho) {}
			SLATE_ARGUMENT(TSharedPtr<QML::Director>, Director)
		SLATE_END_ARGS()

		static FVector2f At(float Share, float Radius)
		{
			const float A = FMath::DegreesToRadians(145.f + 250.f * Share);
			return FVector2f(150.f, 150.f) + FVector2f(FMath::Cos(A), FMath::Sin(A)) * Radius;
		}

		void Construct(const FArguments& InArgs) { D = InArgs._Director; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(300.0, 300.0); }
		virtual bool ComputeVolatility() const override { return true; }
		virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override
		{
			SLeafWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
			if (D)
			{
				Needle += (ReadEngine(*D).Rpm - Needle) * FMath::Min(1.f, InDeltaTime * 32.f);
			}
		}
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const override
		{
			if (!D || !D->Out())
			{
				return Layer;
			}
			const FQmlEngine E = ReadEngine(*D);
			const FVector2f Mid(150.f, 150.f);
			const float PerRev = static_cast<float>(E.Limit) / (960.f * static_cast<float>(E.Top)); // the limiter cuts in at .96
			const auto Line = [&](const TArray<FVector2f>& Points, const FLinearColor& C, float Width) { FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, C, true, Width); };
			const auto Disc = [&](const FVector2f& Where, float Radius, const FLinearColor& C) { for (float Y = -Radius + 1.f; Y < Radius; Y += 3.f) { const float Half = FMath::Sqrt(FMath::Max(1.f, Radius * Radius - Y * Y)); Line({ Where + FVector2f(-Half, Y), Where + FVector2f(Half, Y) }, C, 4.5f); } };
			const auto Ring = [&](float Radius, const FLinearColor& C, float Width) { TArray<FVector2f> P; for (int32 i = 0; i <= 72; i++) { const float A = 6.28319f * static_cast<float>(i) / 72.f; P.Add(Mid + FVector2f(FMath::Cos(A), FMath::Sin(A)) * Radius); } Line(P, C, Width); };
			const auto Band = [&](float From, float To, float Radius, const FLinearColor& C, float Width) { TArray<FVector2f> P; for (int32 i = 0; i <= 24; i++) { P.Add(At(From + (To - From) * static_cast<float>(i) / 24.f, Radius)); } Line(P, C, Width); };

			Disc(Mid, 136.f, Colour(TEXT("#0b0c11")));
			Layer++;
			Disc(Mid, 88.f, Colour(TEXT("#12141c")));
			// chrome catches the light at the top left and bottom right
			for (int32 i = 0; i < 48; i++)
			{
				const float A = 6.28319f * static_cast<float>(i) / 48.f, B = A + .15f, Shine = .16f + .75f * FMath::Square(FMath::Square(FMath::Cos(A - .8f))) + .12f * FMath::Square(FMath::Sin(A * 3.f));
				Line({ Mid + FVector2f(FMath::Cos(A), FMath::Sin(A)) * 141.f, Mid + FVector2f(FMath::Cos(B), FMath::Sin(B)) * 141.f }, FLinearColor(Shine, Shine, Shine * 1.06f), 13.f);
			}
			Layer++;
			Ring(147.f, Colour(TEXT("#2a2c34")), 2.f);
			Ring(133.5f, Colour(TEXT("#050508")), 4.f);
			Band(.95f * PerRev, 1.f, 126.f, Colour(TEXT("#d4142a")), 9.f);
			if (E.bGreen)
			{
				Band(E.Lo * PerRev, E.Hi * PerRev, 126.f, Colour(Good), 9.f);
			}
			Layer++;
			for (int32 i = 0; i <= E.Top * 5; i++)
			{
				const float Share = static_cast<float>(i) / static_cast<float>(E.Top * 5);
				const bool bMajor = i % 5 == 0;
				Line({ At(Share, bMajor ? 114.f : 122.f), At(Share, 131.f) }, FLinearColor(.9f, .92f, .95f), bMajor ? 3.5f : 1.5f);
			}
			// speed window
			Line({ FVector2f(103.f, 219.f), FVector2f(197.f, 219.f) }, Colour(TEXT("#3a3d48")), 44.f);
			Layer++;
			Line({ FVector2f(105.f, 219.f), FVector2f(195.f, 219.f) }, Colour(TEXT("#030406")), 40.f);
			// shift light
			const bool bRed = E.Rpm >= .955f, bGo = E.bGreen && E.Rpm >= E.Lo && E.Rpm <= E.Hi;
			const FVector2f Lamp(150.f, 72.f);
			Disc(Lamp, 11.f, Colour(TEXT("#555a68")));
			Layer++;
			if (bRed || bGo)
			{
				Disc(Lamp, 17.f, Colour(bRed ? Bad : Good, .25f));
			}
			Disc(Lamp, 8.f, Colour(bRed ? TEXT("#ff3b4e") : bGo ? TEXT("#4dffa0") : TEXT("#2a0b10")));
			Layer++;
			// needle, with its shadow on the dial
			const float Share = FMath::Clamp(Needle * PerRev, 0.f, 1.f);
			const FVector2f Drop(3.f, 5.f);
			Line({ At(Share, -24.f) + Drop, At(Share, 118.f) + Drop }, FLinearColor(0.f, 0.f, 0.f, .45f), 6.f);
			Layer++;
			const FLinearColor Orange = Colour(TEXT("#ff4a1f"));
			Line({ At(Share, -26.f), At(Share, 40.f) }, Orange, 8.f);
			Line({ At(Share, 38.f), At(Share, 84.f) }, Orange, 5.5f);
			Line({ At(Share, 82.f), At(Share, 122.f) }, Orange, 3.2f);
			Layer++;
			Disc(Mid, 18.f, Colour(TEXT("#50545f")));
			Layer++;
			Disc(Mid, 15.f, Colour(TEXT("#15161c")));
			Layer++;
			Disc(Mid + FVector2f(-3.f, -4.f), 5.f, Colour(TEXT("#5d626f")));
			Band(.22f, .52f, 104.f, FLinearColor(1.f, 1.f, 1.f, .035f), 46.f); // reflection in the glass
			return Layer;
		}

	private:
		TSharedPtr<QML::Director> D;
		float Needle = .15f;
	};

	// Tire heat during the burnout: stop in the green.
	class STireHeat : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(STireHeat) {}
			SLATE_ARGUMENT(TSharedPtr<QML::Director>, Director)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs) { D = InArgs._Director; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(560.0, 64.0); }
		virtual bool ComputeVolatility() const override { return true; }
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const override
		{
			if (!D || !D->Burning())
			{
				return Layer;
			}
			const auto X = [](double Share) { return 10.f + 540.f * static_cast<float>(Share); };
			const auto Bar = [&](double From, double To, const FLinearColor& C, float Width) { FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), TArray<FVector2f>({ FVector2f(X(From), 32.f), FVector2f(X(To), 32.f) }), ESlateDrawEffect::None, C, true, Width); };
			using QML::RaceSim;
			const double Heat = D->race->tire;
			Bar(-.012, 1.012, Colour(Night, .9f), 46.f);
			Layer++;
			Bar(0, RaceSim::BurnLo, Colour(TEXT("#1d3a6e")), 32.f);
			Bar(RaceSim::BurnLo, RaceSim::BurnHi, Colour(TEXT("#1f8a50")), 32.f);
			Bar(RaceSim::BurnHi, 1, Colour(TEXT("#8a1c2c")), 32.f);
			Layer++;
			Bar(RaceSim::BurnBest0, RaceSim::BurnBest1, Colour(Good), 32.f);
			Layer++;
			Bar(0, Heat, FLinearColor(1.f, 1.f, 1.f, .35f), 12.f);
			Layer++;
			Bar(Heat - .006, Heat + .006, FLinearColor::White, 58.f);
			return Layer;
		}

	private:
		TSharedPtr<QML::Director> D;
	};

	// A small line drawing for each main tab.
	class STabIcon : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(STabIcon) : _Which(0), _bOn(false) {}
			SLATE_ARGUMENT(int32, Which)
			SLATE_ARGUMENT(bool, bOn)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs) { Which = InArgs._Which; bOn = InArgs._bOn; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(28.0, 28.0); }
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const override
		{
			const auto Line = [&](const TArray<FVector2f>& P, float Width = 2.4f) { FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), P, ESlateDrawEffect::None, Colour(bOn ? Night : Cyan), true, Width); };
			const auto Ring = [&](float X, float Y, float R, float From = 0.f, float To = 6.2832f) { TArray<FVector2f> P; for (int32 i = 0; i <= 18; i++) { const float A = From + (To - From) * static_cast<float>(i) / 18.f; P.Add(FVector2f(X + R * FMath::Cos(A), Y + R * FMath::Sin(A))); } Line(P); };
			using V = FVector2f;
			switch (Which)
			{
			case 0: Line({ V(5, 26), V(5, 3) }); Line({ V(5, 4), V(24, 4), V(24, 16), V(5, 16) }); Line({ V(5, 7), V(11.5f, 7) }, 6.f); Line({ V(18, 7), V(24, 7) }, 6.f); Line({ V(11.5f, 13), V(18, 13) }, 6.f); break;
			case 1: Line({ V(5, 23), V(16, 12) }, 5.f); Ring(19, 9, 6, .1f, 4.7f); break;
			case 2: Line({ V(2, 19), V(2, 14), V(7, 13), V(10, 7), V(19, 7), V(22, 13), V(26, 14), V(26, 19), V(2, 19) }); Ring(8, 20, 3); Ring(20, 20, 3); break;
			case 3: Ring(14, 10, 7, 2.6f, 6.82f); Line({ V(8, 13.6f), V(14, 26), V(20, 13.6f) }); Ring(14, 10, 2.4f); break;
			case 4: Line({ V(3, 9), V(25, 9), V(25, 24), V(3, 24), V(3, 9) }); Line({ V(10, 9), V(10, 4), V(18, 4), V(18, 9) }); Line({ V(3, 16), V(25, 16) }); break;
			case 5: Line({ V(2, 14), V(14, 3), V(26, 14) }); Line({ V(6, 12), V(6, 25), V(22, 25), V(22, 12) }); Line({ V(12, 25), V(12, 18), V(16, 18), V(16, 25) }); break;
			case 6: Line({ V(3, 9), V(9, 9), V(11, 5), V(18, 5), V(20, 9), V(25, 9), V(25, 23), V(3, 23), V(3, 9) }); Ring(14, 15.5f, 4.6f); break;
			case 7: Line({ V(6, 25), V(6, 15) }, 5.f); Line({ V(14, 25), V(14, 5) }, 5.f); Line({ V(22, 25), V(22, 11) }, 5.f); break;
			case 8: { TArray<FVector2f> P; for (int32 k = 0; k <= 10; k++) { const float A = -1.5708f + static_cast<float>(k) * .62832f, R = k % 2 ? 5.f : 12.f; P.Add(FVector2f(14.f + R * FMath::Cos(A), 15.f + R * FMath::Sin(A))); } Line(P); break; }
			default: for (int32 i = 0; i < 3; i++) { const float Y = 6.f + 8.f * static_cast<float>(i), X = i == 1 ? 9.f : 18.f; Line({ V(3, Y), V(25, Y) }); Line({ V(X, Y - 3.5f), V(X, Y + 3.5f) }, 5.f); } break;
			}
			return Layer;
		}

	private:
		int32 Which = 0;
		bool bOn = false;
	};

	// Small plan of the circuit with a dot for each car.
	class STrackMap : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(STrackMap) {}
			SLATE_ARGUMENT(TSharedPtr<QML::Director>, Director)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs) { D = InArgs._Director; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(300.0, 200.0); }
		virtual bool ComputeVolatility() const override { return true; }
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const override
		{
			if (!D || !D->street)
			{
				return Layer;
			}
			const QML::CircuitSim& S = *D->street;
			const auto Spot = [](double X, double Y) { return FVector2f(static_cast<float>(X) * .125f, static_cast<float>(Y) * .125f); };
			const auto Line = [&](const TArray<FVector2f>& Points, const FString& Hex, float Alpha, float Width) { FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Colour(Hex, Alpha), true, Width); };
			TArray<FVector2f> Road;
			for (int32 i = 0; i <= S.track.Size() + 1; i += 2)
			{
				Road.Add(Spot(S.track.At(i).first, S.track.At(i).second));
			}
			Line(Road, Night, .9f, 20.f);
			Line(Road, TEXT("#6a5ca8"), 1.f, 8.f);
			Layer++;
			for (int32 i = QML::Grid - 1; i >= 0; i--)
			{
				const QML::Racer& Q = S.r[i];
				const float Size = i ? 5.f : 8.f;
				const FVector2f P = Spot(Q.x, Q.y);
				Line({ P - FVector2f(Size, 0.f), P + FVector2f(Size, 0.f) }, i == 0 ? FString(Ink) : Q.wrecked ? FString(Dim) : Str(Q.paint), 1.f, Size * 2.f);
			}
			return Layer;
		}

	private:
		TSharedPtr<QML::Director> D;
	};

	enum class EControl { Gas, Brake, Nitrous, Shifter, Wheel };

	FVector2D ControlSize(EControl Kind) { return Kind == EControl::Gas ? FVector2D(180.0, 250.0) : Kind == EControl::Brake ? FVector2D(170.0, 250.0) : Kind == EControl::Nitrous ? FVector2D(180.0, 180.0) : Kind == EControl::Shifter ? FVector2D(250.0, 250.0) : FVector2D(290.0, 290.0); }

	// A drawn car control that follows what the car is doing, whether that came from the keyboard, the mouse or a finger.
	class SControl : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SControl) : _Kind(EControl::Gas) {}
			SLATE_ARGUMENT(TSharedPtr<QML::Director>, Director)
			SLATE_ARGUMENT(EControl, Kind)
		SLATE_END_ARGS()

		// where a gear sits in the shift gate; gear 0 is first, -1 is neutral
		static FVector2f Slot(int32 Gear, int32 Gears)
		{
			const int32 Columns = FMath::Max(2, (Gears + 1) / 2);
			return Gear < 0 ? FVector2f(125.f, 125.f) : FVector2f(45.f + 160.f * static_cast<float>(Gear / 2) / static_cast<float>(Columns - 1), Gear % 2 ? 188.f : 62.f);
		}

		void Construct(const FArguments& InArgs) { D = InArgs._Director; Kind = InArgs._Kind; }
		virtual FVector2D ComputeDesiredSize(float) const override { return ControlSize(Kind); }
		virtual bool ComputeVolatility() const override { return true; }

		virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override
		{
			SLeafWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
			if (!D || !D->Out())
			{
				return;
			}
			float Want = 0.f;
			if (Kind == EControl::Gas) { Want = (D->street || D->roam ? D->wheel.gas : D->race->clock > 0 ? D->race->me.done <= 0 && D->race->me.cut <= 0 : D->gasHeld) ? 1.f : 0.f; }
			else if (Kind == EControl::Brake) { Want = D->wheel.brake ? 1.f : 0.f; }
			else if (Kind == EControl::Nitrous) { Want = (D->roam ? D->roam->nosOn : D->street ? D->street->r[0].nosOn : D->race->me.nosOn) ? 1.f : 0.f; }
			else if (Kind == EControl::Wheel) { Want = D->roam ? D->roam->steer : static_cast<float>(D->street ? D->street->r[0].steer : D->race->steer); }
			Amount += (Want - Amount) * FMath::Min(1.f, InDeltaTime * 20.f);
			if (Kind == EControl::Shifter && D->race)
			{
				// through the gate: out to neutral, across, then into the slot
				const QML::Runner& Me = D->race->me;
				const bool bMoving = D->race->clock > 0;
				const FVector2f Goal = Me.s.autoBox ? FVector2f(125.f, bMoving ? 206.f : 152.f) : Slot(bMoving ? Me.g : -1, Me.s.Top() + 1);
				float Step = InDeltaTime * 1500.f;
				const auto Move = [&Step](float& From, float To) { const float Go = FMath::Clamp(To - From, -Step, Step); From += Go; Step -= FMath::Abs(Go); };
				if (FMath::Abs(Knob.X - Goal.X) > .5f)
				{
					Move(Knob.Y, 125.f);
					Move(Knob.X, Goal.X);
				}
				if (FMath::Abs(Knob.X - Goal.X) <= .5f)
				{
					Move(Knob.Y, Goal.Y);
				}
			}
		}

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const override
		{
			const auto Line = [&](const TArray<FVector2f>& Points, const FLinearColor& C, float Width) { FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, C, true, Width); };
			const auto Bar = [&](float Y, float Middle, float Half, const FLinearColor& C, float Width) { Line({ FVector2f(Middle - Half, Y), FVector2f(Middle + Half, Y) }, C, Width); };
			const auto Disc = [&](const FVector2f& Mid, float Radius, const FLinearColor& C) { for (float Y = -Radius + 1.f; Y < Radius; Y += 3.f) { Bar(Mid.Y + Y, Mid.X, FMath::Sqrt(FMath::Max(1.f, Radius * Radius - Y * Y)), C, 4.5f); } };
			const auto Arc = [&](const FVector2f& Mid, float Radius, float From, float To, const FLinearColor& C, float Width) { TArray<FVector2f> P; for (int32 i = 0; i <= 40; i++) { const float A = From + (To - From) * static_cast<float>(i) / 40.f; P.Add(Mid + FVector2f(FMath::Cos(A), FMath::Sin(A)) * Radius); } Line(P, C, Width); };
			const FLinearColor Steel = Colour(TEXT("#c4cad8")), Shade = Colour(TEXT("#5b6072")), Rubber = Colour(TEXT("#1b1b23")), Black = Colour(TEXT("#07060c"));

			if (Kind == EControl::Gas || Kind == EControl::Brake)
			{
				// hinged at the floor: pressing tips the top away, so it drops and narrows
				const bool bGas = Kind == EControl::Gas;
				const float Middle = bGas ? 90.f : 85.f, Foot = bGas ? 226.f : 196.f, Head = (bGas ? 22.f : 74.f) + 62.f * Amount, Low = bGas ? 50.f : 64.f, High = (bGas ? 58.f : 66.f) - 16.f * Amount;
				const auto Half = [&](float Y) { return High + (Low - High) * (Y - Head) / (Foot - Head); };
				Bar(236.f, Middle, 60.f, Shade, 8.f);
				Line({ FVector2f(Middle, Foot - 30.f), FVector2f(Middle, 236.f) }, Shade, 18.f);
				for (float Y = Head; Y <= Foot + 9.f; Y += 3.f) { Bar(Y + 6.f * (1.f - Amount), Middle, Half(FMath::Min(Y, Foot)) + 1.f, Black, 4.5f); }
				Layer++;
				for (float Y = Head; Y <= Foot; Y += 3.f) { Bar(Y, Middle, Half(Y), Steel, 4.5f); }
				Layer++;
				for (float Y = Head + 7.f; Y <= Foot - 7.f; Y += 3.f) { Bar(Y, Middle, Half(Y) - 7.f, Rubber, 4.5f); }
				Layer++;
				const int32 Ribs = bGas ? 8 : 5;
				const FLinearColor Lit = FMath::Lerp(Shade, Colour(bGas ? Good : Bad), Amount);
				for (int32 i = 1; i < Ribs; i++)
				{
					const float Y = Head + (Foot - Head) * static_cast<float>(i) / static_cast<float>(Ribs);
					Bar(Y, Middle, Half(Y) - 16.f, Lit, 8.f - 2.f * Amount);
				}
			}
			else if (Kind == EControl::Nitrous)
			{
				const FVector2f Mid(90.f, 90.f);
				float Left = 0.f;
				if (D && D->roam && D->roam->h.nitro > 0) { Left = D->roam->nos / static_cast<float>(D->roam->h.nitro); }
				else if (D && D->street && D->street->r[0].h.nitro > 0) { Left = static_cast<float>(D->street->r[0].nos / D->street->r[0].h.nitro); }
				else if (D && D->race && D->race->me.s.nitro > 0) { Left = static_cast<float>(D->race->me.nos / D->race->me.s.nitro); }
				Disc(Mid, 84.f, Steel);
				Layer++;
				Disc(Mid, 78.f, Black);
				Layer++;
				if (Left > .01f) { Arc(Mid, 70.f, -1.5708f, -1.5708f + 6.2832f * FMath::Min(1.f, Left), Colour(Cyan), 9.f); }
				Disc(Mid + FVector2f(0.f, 5.f), 56.f, Colour(TEXT("#5c0f22")));
				Layer++;
				const FVector2f Top = Mid + FVector2f(0.f, -6.f + 10.f * Amount);
				Disc(Top, 55.f, FMath::Lerp(Colour(Left >= .499f || Amount > .5f ? TEXT("#d81f3c") : TEXT("#6a4450")), Colour(TEXT("#ff7a5c")), Amount));
				Layer++;
				Arc(Top, 45.f, -2.5f, -.65f, FLinearColor(1.f, 1.f, 1.f, .35f), 5.f);
			}
			else if (Kind == EControl::Shifter)
			{
				const bool bAuto = D && D->race && D->race->me.s.autoBox;
				const int32 Gears = D && D->race ? D->race->me.s.Top() + 1 : 5;
				for (int32 Pass = 0; Pass < 2; Pass++)
				{
					const FLinearColor C = Pass ? Black : Shade;
					const float Width = Pass ? 13.f : 20.f, More = Pass ? 0.f : 3.f;
					if (bAuto)
					{
						Line({ FVector2f(125.f, 44.f - More), FVector2f(125.f, 206.f + More) }, C, Width);
					}
					else
					{
						Line({ FVector2f(45.f - Width / 2.f, 125.f), FVector2f(205.f + Width / 2.f, 125.f) }, C, Width);
						for (int32 i = 0; i < Gears; i++)
						{
							const FVector2f To = Slot(i, Gears);
							Line({ FVector2f(To.X, 125.f), To + FVector2f(0.f, i % 2 ? More : -More) }, C, Width);
						}
					}
					Layer++;
				}
				Line({ FVector2f(125.f, 125.f) + (Knob - FVector2f(125.f, 125.f)) * .7f, Knob }, Steel, 13.f); // the lever leans the way it is pushed
				Disc(Knob + FVector2f(3.f, 7.f), 30.f, FLinearColor(0.f, 0.f, 0.f, 1.f));
				Layer++;
				Disc(Knob, 30.f, Steel);
				Layer++;
				Disc(Knob, 25.f, Colour(Hot));
				Layer++;
				Arc(Knob, 17.f, -2.6f, -.9f, FLinearColor(1.f, 1.f, 1.f, .6f), 5.f);
			}
			else
			{
				const FVector2f Mid(145.f, 145.f);
				const float Turn = Amount * 1.35f;
				const auto At = [&](float Angle, float Radius) { return Mid + FVector2f(FMath::Sin(Angle + Turn), -FMath::Cos(Angle + Turn)) * Radius; };
				Arc(Mid, 122.f, 0.f, 6.2832f, Shade, 30.f);
				for (const float Angle : { 1.6f, 3.1416f, 4.6832f }) { Line({ Mid, At(Angle, 114.f) }, Steel, 20.f); }
				Layer++;
				Arc(Mid, 122.f, 0.f, 6.2832f, Rubber, 24.f);
				Disc(Mid, 40.f, Rubber);
				Layer++;
				Arc(Mid, 40.f, 0.f, 6.2832f, Steel, 4.f);
				Line({ At(-.1f, 122.f), At(.1f, 122.f) }, Colour(Bad), 24.f);
				Disc(Mid, 12.f, Colour(Hot));
			}
			return Layer;
		}

	private:
		TSharedPtr<QML::Director> D;
		EControl Kind = EControl::Gas;
		float Amount = 0.f;
		FVector2f Knob = FVector2f(125.f, 125.f);
	};
}

/* ---- building blocks ---- */
const FSlateBrush* SQmlUI::Brush(const FString& Hex, float Alpha, float Radius)
{
	const FString Key = FString::Printf(TEXT("%s/%.2f/%.0f"), *Hex, Alpha, Radius);
	TSharedPtr<FSlateBrush>& B = Brushes.FindOrAdd(Key);
	if (!B)
	{
		B = MakeShared<FSlateRoundedBoxBrush>(Colour(Hex, Alpha), Radius);
	}
	return B.Get();
}

const FButtonStyle* SQmlUI::Style(const FString& Hex)
{
	TSharedPtr<FButtonStyle>& S = Styles.FindOrAdd(Hex);
	if (!S)
	{
		const FLinearColor C = Colour(Hex);
		S = MakeShared<FButtonStyle>();
		S->SetNormal(FSlateRoundedBoxBrush(C, 12.f)).SetHovered(FSlateRoundedBoxBrush(FMath::Lerp(C, FLinearColor::White, .12f), 12.f)).SetPressed(FSlateRoundedBoxBrush(FMath::Lerp(C, FLinearColor::Black, .25f), 12.f)).SetDisabled(FSlateRoundedBoxBrush(C, 12.f));
		S->SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f, 2.f, 0.f, 0.f));
	}
	return S.Get();
}

TSharedRef<SWidget> SQmlUI::Text(const FString& S, int32 Size, const FString& Hex, bool bBold, ETextJustify::Type Align, bool bWrap)
{
	return SNew(STextBlock)
		.Text(FText::FromString(S))
		.Font(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size))
		.ColorAndOpacity(Colour(Hex))
		.Justification(Align)
		.AutoWrapText(bWrap);
}

TSharedRef<SWidget> SQmlUI::Button(const FString& S, FAct Act, bool bOn, bool bEnabled, int32 Size, const FString& Hex)
{
	const FString Fill = !Hex.IsEmpty() ? Hex : FString(bOn ? Cyan : Edge);
	return SNew(SButton)
		.ButtonStyle(Style(Fill))
		.IsEnabled(bEnabled)
		.IsFocusable(false)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.ContentPadding(FMargin(8.f, 4.f))
		.OnClicked_Lambda([this, Act]()
		{
			D->sounds.push_back(QML::Sound::Click);
			const FString Was = Armed;
			Act();
			if (Armed == Was)
			{
				Armed = FString(); // any other tap calls off a pending confirmation
			}
			bDirty = true;
			return FReply::Handled();
		})
		[
			Text(S, Size, bOn ? Night : Ink, true, ETextJustify::Center, true)
		];
}

TSharedRef<SWidget> SQmlUI::Panel(const FString& Hex, float Alpha, const FMargin& Pad, const TSharedRef<SWidget>& Inside)
{
	return SNew(SBorder).BorderImage(Brush(Hex, Alpha)).Padding(Pad)[ Inside ];
}

TSharedRef<SWidget> SQmlUI::Gauge(const FString& Name, TFunction<float()> Value, TFunction<FLinearColor()> Fill)
{
	return SNew(SBox).HeightOverride(30.f)
	[
		SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SBorder).BorderImage(Brush(Night, .85f, 8.f)) ]
		+ SOverlay::Slot()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(TAttribute<float>::CreateLambda([Value]() { return FMath::Clamp(Value(), .001f, 1.f); }))
			[
				SNew(SBorder).BorderImage(Brush(Ink, 1.f, 8.f)).BorderBackgroundColor_Lambda([Fill]() { return FSlateColor(Fill()); })
			]
			+ SHorizontalBox::Slot().FillWidth(TAttribute<float>::CreateLambda([Value]() { return 1.f - FMath::Clamp(Value(), 0.f, .999f); }))[ SNew(SBox) ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[ Text(Name, 12, Ink, true) ]
	];
}

TSharedRef<SWidget> SQmlUI::Press(const FString& Name, const TSharedRef<SWidget>& Picture, FAct Down, FAct Up)
{
	const bool bNamed = !Name.IsEmpty();
	return SNew(SButton)
		.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
		.IsFocusable(false)
		.ClickMethod(EButtonClickMethod::DownAndUp)
		.TouchMethod(EButtonTouchMethod::DownAndUp)
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		.ContentPadding(FMargin(0.f))
		.OnPressed_Lambda([Down]() { Down(); })
		.OnReleased_Lambda([Up]() { Up(); })
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f).HAlign(HAlign_Center)[ SNew(SBox).Visibility_Lambda([bNamed]() { return bNamed ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[ Text(Name, 14, Ink, true) ] ]
			+ SVerticalBox::Slot().FillHeight(1.f)[ Picture ]
		];
}

// Part: 0 gas, 1 brake, 2 nitrous, 3 shifter
TSharedRef<SWidget> SQmlUI::Control(const FString& Name, int32 Part, FAct Down, FAct Up)
{
	const EControl Kind = static_cast<EControl>(Part);
	const FVector2D Size = ControlSize(Kind);
	TSharedRef<SOverlay> Picture = SNew(SOverlay);
	Picture->AddSlot()[ SNew(SControl).Director(D).Kind(Kind) ];
	if (Kind == EControl::Shifter && D->race)
	{
		const auto Mark = [&](const FString& S, float X, float Y) { Picture->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(X, Y, 0.f, 0.f)[ Text(S, 13, Ink, true) ]; };
		if (D->race->me.s.autoBox)
		{
			const TCHAR* const Marks[] = { TEXT("P"), TEXT("R"), TEXT("N"), TEXT("D") };
			for (int32 i = 0; i < 4; i++)
			{
				Mark(Marks[i], 62.f, 34.f + 54.f * static_cast<float>(i));
			}
		}
		else
		{
			const int32 Gears = D->race->me.s.Top() + 1;
			for (int32 i = 0; i < Gears; i++)
			{
				const FVector2f At = SControl::Slot(i, Gears);
				Mark(FString::FromInt(i + 1), At.X - 5.f, i % 2 ? 222.f : 6.f);
			}
		}
	}
	return SNew(SBox).WidthOverride(static_cast<float>(Size.X)).HeightOverride(static_cast<float>(Size.Y) + 28.f)[ Press(Name, Panel(Night, Kind == EControl::Shifter ? .8f : .0f, FMargin(0.f), Picture), Down, Up) ];
}

// The drawn controls: gas, nitrous and shifter for drag races; wheel, nitrous, brake and gas for underground ones; and the drag race wheel.
static const EControl PadKinds[] = { EControl::Gas, EControl::Nitrous, EControl::Shifter, EControl::Wheel, EControl::Nitrous, EControl::Brake, EControl::Gas, EControl::Wheel };
static TArray<int32> PadItems(bool bStreet) { return bStreet ? TArray<int32>({ 3, 4, 5, 6 }) : TArray<int32>({ 0, 1, 2, 7 }); }

static constexpr float DownStrip = 46.f; // the height of the shift down strip under the shifter

FVector2f SQmlUI::PadExtent(int32 Item) const
{
	const float Scales[] = { .8f, 1.f, 1.25f };
	const FVector2D Size = ControlSize(PadKinds[Item]);
	return FVector2f(static_cast<float>(Size.X), static_cast<float>(Size.Y) + (PadKinds[Item] == EControl::Wheel ? 0.f : 28.f) + (Item == 2 ? DownStrip : 0.f)) * Scales[K().S.padSize];
}

FVector2f SQmlUI::PadCorner(int32 Item) const
{
	const FVector2f Size = PadExtent(Item);
	const float X = static_cast<float>(K().S.pads[Item * 2]) * Screen.X - Size.X * .5f, Y = static_cast<float>(K().S.pads[Item * 2 + 1]) * Screen.Y - Size.Y * .5f;
	return FVector2f(FMath::Clamp(X, 0.f, FMath::Max(0.f, Screen.X - Size.X)), FMath::Clamp(Y, 0.f, FMath::Max(0.f, Screen.Y - Size.Y)));
}

TSharedRef<SWidget> SQmlUI::Pad(int32 Item)
{
	const auto Nothing = []() {};
	switch (Item)
	{
	case 0: return Control(TEXT("GAS"), 0, [this]() { bGas = true; }, [this]() { bGas = false; });
	case 1: return Control(TEXT("NITROUS"), 2, [this]() { D->DoNitro(); }, Nothing);
	case 2:
	{
		const bool bAuto = D->race && D->race->me.s.autoBox;
		const TSharedRef<SWidget> Up = Control(bAuto ? TEXT("AUTOMATIC") : TEXT("SHIFT"), 3, [this]() { D->DoShift(); }, Nothing);
		if (bAuto)
		{
			return Up;
		}
		// the strip below goes down a gear
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ Up ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)[ SNew(SBox).HeightOverride(DownStrip - 6.f)[ Press(FString(), Panel(Edge, .95f, FMargin(0.f, 8.f), Text(TEXT("SHIFT DOWN"), 12, Ink, true, ETextJustify::Center)), [this]() { D->DoDownshift(); }, Nothing) ] ];
	}
	case 3:
	case 7: return SNew(SBox).WidthOverride(290.f).HeightOverride(290.f)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[ SNew(SControl).Director(D).Kind(EControl::Wheel) ]
			+ SOverlay::Slot()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)[ Press(TEXT("LEFT"), SNew(SBox), [this]() { Touch.steer = -1; }, [this]() { Touch.steer = 0; }) ]
				+ SHorizontalBox::Slot().FillWidth(1.f)[ Press(TEXT("RIGHT"), SNew(SBox), [this]() { Touch.steer = 1; }, [this]() { Touch.steer = 0; }) ]
			]
		];
	case 4: return Control(TEXT("NITROUS"), 2, [this]() { Touch.nos = true; }, [this]() { Touch.nos = false; });
	case 5: return Control(TEXT("BRAKE"), 1, [this]() { Touch.brake = true; }, [this]() { Touch.brake = false; });
	default: return Control(TEXT("GAS"), 0, [this]() { Touch.gas = true; }, [this]() { Touch.gas = false; });
	}
}

TSharedRef<SWidget> SQmlUI::Pads(bool bStreet, bool bMoving)
{
	const float Scales[] = { .8f, 1.f, 1.25f };
	TSharedRef<SOverlay> All = SNew(SOverlay);
	for (const int32 Item : PadItems(bStreet))
	{
		const TSharedRef<SWidget> Scaled = SNew(SDPIScaler).DPIScale(Scales[K().S.padSize])[ Pad(Item) ];
		All->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top)
			.Padding(TAttribute<FMargin>::CreateLambda([this, Item]() { const FVector2f P = PadCorner(Item); return FMargin(P.X, P.Y, 0.f, 0.f); }))
			[ bMoving ? Panel(Cyan, .3f, FMargin(0.f), Scaled) : Scaled ];
	}
	return All;
}

TSharedRef<SWidget> SQmlUI::Arrange()
{
	const auto Grab = [this](FVector2f P)
	{
		Held = -1;
		for (const int32 Item : PadItems(bArrangeStreet))
		{
			const FVector2f Corner = PadCorner(Item), Size = PadExtent(Item);
			if (P.X >= Corner.X && P.Y >= Corner.Y && P.X <= Corner.X + Size.X && P.Y <= Corner.Y + Size.Y)
			{
				Held = Item;
				Grip = Corner + Size * .5f - P;
			}
		}
	};
	const auto Move = [this](FVector2f P)
	{
		if (Held < 0)
		{
			return;
		}
		// keep the whole control on the screen
		const FVector2f Half = PadExtent(Held) * .5f;
		K().S.pads[Held * 2] = FMath::Clamp((P.X + Grip.X) / Screen.X, Half.X / Screen.X, 1.f - Half.X / Screen.X);
		K().S.pads[Held * 2 + 1] = FMath::Clamp((P.Y + Grip.Y) / Screen.Y, Half.Y / Screen.Y, 1.f - Half.Y / Screen.Y);
	};
	TSharedRef<SHorizontalBox> Tools = SNew(SHorizontalBox);
	const auto Tool = [&](const TCHAR* Name, bool bOn, float Gap, FAct Act) { Tools->AddSlot().AutoWidth().Padding(Gap, 0.f, 0.f, 0.f)[ SNew(SBox).WidthOverride(150.f).HeightOverride(58.f)[ Button(FString(Name), Act, bOn, true, 14) ] ]; };
	Tool(TEXT("Drag race"), !bArrangeStreet, 0.f, [this]() { bArrangeStreet = false; });
	Tool(TEXT("Underground"), bArrangeStreet, 8.f, [this]() { bArrangeStreet = true; });
	const TCHAR* const Sizes[] = { TEXT("Small"), TEXT("Normal"), TEXT("Large") };
	for (int32 i = 0; i < 3; i++)
	{
		Tool(Sizes[i], K().S.padSize == i, i ? 8.f : 36.f, [this, i]() { K().S.padSize = i; Changed(false); });
	}
	Tool(TEXT("Reset"), false, 36.f, [this]() { K().S.pads = QML::StockPads(); K().S.padSize = 1; Changed(false); });
	Tool(TEXT("Done"), true, 8.f, [this]() { bArrange = false; Changed(false); });
	return SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SBorder).BorderImage(Brush(Night, .8f, 0.f)) ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 22.f)
		[
			SNew(SBox).WidthOverride(460.f).HeightOverride(350.f)[ Panel(Edge, .5f, FMargin(20.f), Text(TEXT("The rev counter goes here"), 16, Dim, false, ETextJustify::Center, true)) ]
		]
		+ SOverlay::Slot()[ Pads(bArrangeStreet, true) ]
		+ SOverlay::Slot()[ SNew(SQmlDrag).Down(Grab).Drag(Move).Up([this]() { Held = -1; D->wantSave = true; }) ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 60.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Text(TEXT("Drag the controls where you want them"), 26, Ink, true) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 18.f, 0.f, 0.f)[ Tools ]
		];
}

// Rev counter with its printed numbers, speed window and gear.
TSharedRef<SWidget> SQmlUI::Tacho()
{
	TSharedRef<SOverlay> Face = SNew(SOverlay);
	Face->AddSlot()[ SNew(STacho).Director(D) ];
	const int32 Top = ReadEngine(*D).Top;
	for (int32 i = 0; i <= Top; i++)
	{
		const FVector2f P = STacho::At(static_cast<float>(i) / static_cast<float>(Top), 98.f);
		Face->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(P.X - 20.f, P.Y - 15.f, 0.f, 0.f)[ SNew(SBox).WidthOverride(40.f).HeightOverride(30.f).HAlign(HAlign_Center).VAlign(VAlign_Center)[ Text(FString::FromInt(i), 16, i * 1000 >= QML::RoundInt(ReadEngine(*D).Limit * .99) ? Bad : Ink, true) ] ];
	}
	const auto Middle = [&](float Y, const TSharedRef<SWidget>& W) { Face->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, Y, 0.f, 0.f)[ W ]; };
	Middle(94.f, Text(TEXT("x1000 RPM"), 8, Dim, true));
	Middle(171.f, SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 13)).ColorAndOpacity(Colour(Cyan)).Text_Lambda([this]()
	{
		if (D->roam)
		{
			return FText::FromString(D->roam->v < -.5f ? FString(TEXT("REVERSE")) : FString::Printf(TEXT("GEAR %d"), D->roam->Gear()));
		}
		if (D->street)
		{
			const QML::Racer& Q = D->street->r[0];
			return FText::FromString(FString::Printf(TEXT("GEAR %d"), QML::StreetGear(Q)));
		}
		return FText::FromString(!D->race || D->race->clock <= 0 ? FString(TEXT("NEUTRAL")) : FString::Printf(TEXT("GEAR %d"), D->race->me.g + 1));
	}));
	Middle(197.f, SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Black", 25)).ColorAndOpacity(Colour(TEXT("#ffd9a0"))).Text_Lambda([this]() { return FText::FromString(FString::FromInt(D->roam ? QML::RoundInt(FMath::Abs(D->roam->v) * 2.23694f) : D->street ? QML::RoundInt(D->street->r[0].v * .4) : D->race ? QML::RoundInt(D->race->me.v * 2.23694) : 0)); }));
	Middle(244.f, Text(TEXT("MPH"), 10, Dim, true));
	return SNew(SDPIScaler).DPIScale(.9f)[ SNew(SBox).WidthOverride(300.f).HeightOverride(300.f)[ Face ] ];
}

// What the announcer is saying, in words.
TSharedRef<SWidget> SQmlUI::Caption()
{
	const auto Talking = [this]() { return !D->street && !D->pa.now.empty() && K().S.vol[4] > 0; };
	return SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.f, 96.f, 0.f, 0.f))
		.Visibility_Lambda([Talking]() { return Talking() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		[
			SNew(SBox)
			.MaxDesiredWidth(1120.f)
			[
				Panel(Night, .78f, FMargin(18.f, 8.f),
					SNew(STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 17))
					.Justification(ETextJustify::Center)
					.AutoWrapText(true)
					.ColorAndOpacity(Colour(Amber))
					.Text_Lambda([this]() { return FText::FromString(Str(D->pa.now)); }))
			]
		];
}

// What just happened, newest first, fading out down the left of the screen.
TSharedRef<SWidget> SQmlUI::Feed()
{
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (size_t i = 0; i < 4; i++)
	{
		List->AddSlot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle("Black", 24))
			.ShadowOffset(FVector2D(2.0, 2.0))
			.ShadowColorAndOpacity_Lambda([this, i]() { return FLinearColor(0.f, 0.f, 0.f, i < Pops.size() ? .8f * FMath::Clamp(Pops[i].Left * 2.f, 0.f, 1.f) : 0.f); })
			.ColorAndOpacity_Lambda([this, i]() { return FSlateColor(i < Pops.size() ? Colour(Pops[i].bGood ? Good : Bad, FMath::Clamp(Pops[i].Left * 2.f, 0.f, 1.f)) : FLinearColor::White); })
			.Text_Lambda([this, i]() { return i < Pops.size() ? FText::FromString(Pops[i].Words) : FText::GetEmpty(); })
		];
	}
	return List;
}

/* ---- pieces of a menu page ---- */
void SQmlUI::Add(const TSharedRef<SWidget>& W, float Top)
{
	Page->AddSlot().AutoHeight().Padding(0.f, Top, 0.f, 0.f)[ W ];
}

void SQmlUI::Head(const FString& S, const FString& Hex, const FString& Side)
{
	Add(SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Text(S, 20, Hex, true) ]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f)[ Text(Side, 14, Dim) ], 20.f);
}

void SQmlUI::Note(const FString& S, const FString& Hex)
{
	Add(Text(S, 15, Hex, false, ETextJustify::Left, true));
}

void SQmlUI::Row(const FString& Title, const FString& Sub, const FChoice& Main, const FString& TitleHex, int32 Dots, const FChoice& Extra)
{
	TSharedRef<SHorizontalBox> Top = SNew(SHorizontalBox);
	Top->AddSlot().AutoWidth().VAlign(VAlign_Center)[ Text(Title, 17, TitleHex, true) ];
	if (Dots >= 0)
	{
		for (int32 i = 0; i < QML::MaxStage; i++)
		{
			Top->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(i ? 5.f : 16.f, 0.f, 0.f, 0.f)[ SNew(SBox).WidthOverride(20.f).HeightOverride(10.f)[ SNew(SBorder).BorderImage(Brush(i < Dots ? Cyan : Edge, 1.f, 3.f)) ] ];
		}
		Top->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f, 0.f, 0.f)[ Text(Dots ? Str(std::string(QML::Quality[Dots - 1])) : FString(TEXT("Stock")), 13, Dots ? Cyan : Dim, true) ];
	}
	TSharedRef<SVerticalBox> Words = SNew(SVerticalBox);
	Words->AddSlot().AutoHeight()[ Top ];
	if (!Sub.IsEmpty())
	{
		Words->AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)[ Text(Sub, 14, Dim, false, ETextJustify::Left, true) ];
	}
	TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
	Line->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)[ Words ];
	if (!Extra.Name.IsEmpty())
	{
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(14.f, 0.f, 0.f, 0.f)[ SNew(SBox).WidthOverride(110.f).HeightOverride(66.f)[ Button(Extra.Name, Extra.Act, Extra.bOn, Extra.bEnabled, 14) ] ];
	}
	if (!Main.Name.IsEmpty())
	{
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(14.f, 0.f, 0.f, 0.f)[ SNew(SBox).WidthOverride(210.f).HeightOverride(72.f)[ Button(Main.Name, Main.Act, Main.bOn, Main.bEnabled, 14) ] ];
	}
	Add(Panel(Card, 1.f, FMargin(20.f, 12.f), Line));
}

void SQmlUI::Options(const TArray<FChoice>& List, float Width, float Height)
{
	TSharedRef<SWrapBox> Wrap = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(10.0, 10.0));
	for (const FChoice& C : List)
	{
		Wrap->AddSlot()[ SNew(SBox).WidthOverride(Width).HeightOverride(Height)[ Button(C.Name, C.Act, C.bOn, C.bEnabled, 14) ] ];
	}
	Add(Wrap);
}

void SQmlUI::Swatches(const std::vector<std::string>& Colours, const std::string& Current, TFunction<void(const std::string&)> Pick)
{
	TSharedRef<SWrapBox> Wrap = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(10.0, 10.0));
	for (const std::string& Hex : Colours)
	{
		Wrap->AddSlot()[ SNew(SBorder).BorderImage(Brush(Hex == Current ? Cyan : Night, 1.f, 14.f)).Padding(FMargin(5.f))[ SNew(SBox).WidthOverride(58.f).HeightOverride(58.f)[ Button(FString(), [Pick, Hex]() { Pick(Hex); }, false, true, 14, Str(Hex)) ] ] ];
	}
	Add(Wrap);
}

SQmlUI::FChoice SQmlUI::Sale(bool bFitted, bool bHave, int32 Level, int32 Cost, FAct Act) const
{
	FChoice C;
	C.Name = bFitted ? FString(TEXT("Installed")) : bHave ? FString(TEXT("Install")) : K().Lv() < Level ? FString::Printf(TEXT("Level %d\n%s"), Level, *Cash(Cost)) : Cash(Cost);
	C.bOn = bFitted;
	C.bEnabled = !bFitted && (bHave || (K().Lv() >= Level && K().S.cash >= Cost));
	C.Act = Act;
	return C;
}

/* ---- frame ---- */
void SQmlUI::Construct(const FArguments& InArgs)
{
	D = InArgs._Director;
	bMissing = InArgs._MissingMaterials;
	SetVisibility(EVisibility::SelfHitTestInvisible);
}

int32 SQmlUI::Mode() const { return D->roam ? 6 : !D->Racing() ? (D->photo.on && D->photo.clean ? 7 : bArrange ? 4 : Duty.game ? 8 : Picking.pins.empty() ? 0 : 5) : D->intro > 0 ? 1 : D->done ? 3 : 2; }

void SQmlUI::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	const auto Area = AllottedGeometry.GetLocalSize();
	if (Area.X > 1 && Area.Y > 1)
	{
		Screen = FVector2f(static_cast<float>(Area.X), static_cast<float>(Area.Y));
	}
	if (DynoAt >= 0.f && (DynoAt += InDeltaTime / 6.f) > 1.f)
	{
		DynoAt = -1.f;
	}
	for (FPop& P : Pops)
	{
		P.Left -= InDeltaTime;
	}
	while (!Pops.empty() && Pops.back().Left <= 0.f)
	{
		Pops.pop_back();
	}
	if (InDeltaTime > 0.f)
	{
		Fps += (1.f / InDeltaTime - Fps) * .06f;
	}
	for (const std::string& S : D->calls)
	{
		FPop P;
		P.Words = Str(S);
		P.Left = 2.2f;
		for (const TCHAR* Nice : { TEXT("PERFECT"), TEXT("GOOD"), TEXT("TIRES WARM"), TEXT("WHEELIE"), TEXT("NITROUS"), TEXT("WRECKED"), TEXT("RAMMED"), TEXT("YOU LOST THEM"), TEXT("DOWNSHIFT"), TEXT("RIVAL") })
		{
			P.bGood = P.bGood || (P.Words.StartsWith(Nice) && P.Words != TEXT("WRECKED"));
		}
		for (const TCHAR* Nice : { TEXT("ELIMINATED ") })
		{
			P.bGood = P.bGood || P.Words.StartsWith(Nice);
		}
		Pops.insert(Pops.begin(), P);
	}
	D->calls.clear();
	if (IsWorking())
	{
		Duty.Tick(FMath::Min(InDeltaTime, .05f));
		if (Duty.chime)
		{
			D->sounds.push_back(Duty.chime == QML::Duty::Nice ? QML::Sound::Shift : Duty.chime == QML::Duty::Wrong ? QML::Sound::Bad : QML::Sound::Click);
			Duty.chime = QML::Duty::Quiet;
		}
		if (Duty.over)
		{
			D->sounds.push_back(Duty.Score() >= .65 ? QML::Sound::Win : QML::Sound::Bad);
			bDirty = true;
		}
	}
	if (!Picking.pins.empty())
	{
		Picking.Tick(FMath::Min(InDeltaTime, .05f));
		if (Picking.over && (PickWait += InDeltaTime) > 1.1f)
		{
			K().EndLift(Picking);
			Picking = QML::Lock();
			Changed(false);
		}
	}
	else
	{
		PickWait = 0.f;
	}
	if (SeenUpdate != QmlUpdate::Get().Changes)
	{
		SeenUpdate = QmlUpdate::Get().Changes;
		bDirty = true;
	}
	if (bCarDirty)
	{
		bCarDirty = false;
		D->Preview(K().Car());
	}
	if (Shutter > 0 && --Shutter == 4)
	{
		Expose();
	}
	D->photo.side = D->photo.on && !D->photo.clean && Shutter == 0 ? .42f : 0.f;
	const int32 Now = Mode();
	const bool bCanFold = Now == 0 && !D->photo.on && !D->draft && K().S.life.made && !K().S.name.empty() && !K().S.life.over;
	D->bare = bFolded && bCanFold;
	if (!bDirty && Now == ShownMode)
	{
		return;
	}
	// pages are rebuilt here, never from inside a button that is still being clicked
	bDirty = false;
	if (Now != ShownMode)
	{
		bGas = false;
		Touch = QML::Controls();
		bRev = false;
		DynoAt = -1.f;
		Pops.clear();
		ShownMode = Now;
	}
	ChildSlot
	[
		SNew(SSafeZone)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[ Now == 7 ? PhotoClean() : Now == 6 ? RoamHud() : Now == 8 ? DutyPage() : Now == 5 ? LockPage() : Now == 4 ? Arrange() : Now == 0 ? Menu() : Now == 1 ? Intro() : Now == 2 ? (D->street ? StreetHud() : RaceHud()) : Result() ]
			+ SOverlay::Slot()[ Now >= 1 && Now <= 3 ? Caption() : TSharedRef<SWidget>(SNew(SOverlay)) ]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 8.f, 4.f)
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
				.ShadowOffset(FVector2D(2.0, 2.0))
				.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, .9f))
				.ColorAndOpacity(Colour(Good))
				.Text_Lambda([this]() { return K().S.gfx.fps ? FText::FromString(FString::Printf(TEXT("%d FPS"), QML::RoundInt(Fps))) : FText::GetEmpty(); })
			]
		]
	];
}

void SQmlUI::Changed(bool bOk)
{
	if (bOk)
	{
		D->Preview(K().Car());
	}
	D->wantSave = true;
	bDirty = true;
}

// main tabs and the pages under each
struct FNav { const TCHAR* Tab; TArray<FString> Pages; };
static const FNav Nav[] = {
	{ TEXT("Racing"), { TEXT("Ladder"), TEXT("Wagers"), TEXT("Underground"), TEXT("Tournaments"), TEXT("Sponsor races") } },
	{ TEXT("Garage"), { TEXT("Cars"), TEXT("Parts and swaps"), TEXT("Tuning"), TEXT("Exhaust"), TEXT("Stance"), TEXT("Dyno") } },
	{ TEXT("Dealer"), { TEXT("New cars"), TEXT("Used lot"), TEXT("Black market") } },
	{ TEXT("World"), { TEXT("Town map") } },
	{ TEXT("Jobs"), { TEXT("Legal jobs"), TEXT("Illegal jobs"), TEXT("Car theft") } },
	{ TEXT("Life"), { TEXT("Home"), TEXT("Wardrobe"), TEXT("Relationships"), TEXT("Mood") } },
	{ TEXT("Photo"), { TEXT("Photo mode") } },
	{ TEXT("Stats"), { TEXT("Stats") } },
	{ TEXT("Fame"), { TEXT("Sponsors") } },
	{ TEXT("Settings"), { TEXT("Graphics"), TEXT("Sound"), TEXT("Keys"), TEXT("Game") } } };

FString SQmlUI::SubPage() const
{
	if (const FString* Last = Subs.Find(Tab))
	{
		return *Last;
	}
	for (const FNav& N : Nav)
	{
		if (Tab == N.Tab)
		{
			return N.Pages[0];
		}
	}
	return FString();
}

void SQmlUI::Open(const FString& NewTab, const FString& Page_)
{
	Tab = NewTab;
	if (!Page_.IsEmpty())
	{
		Subs.Add(Tab, Page_);
	}
	Quote++;
	Armed = FString();
	K().ride = -1;
	Binding = -1;
	if (Tab != TEXT("Photo"))
	{
		D->EndPhoto();
	}
	D->Preview(K().Car());
	bDirty = true;
}

// builds the page and puts the matching place behind it
void SQmlUI::BuildPage()
{
	using QML::Set;
	const FString P = SubPage();
	Set Where = Set::Showroom;
	std::string With;
	if (K().Locked())
	{
		D->EndPhoto();
	}
	if (K().S.life.over) { OverPage(); }
	else if (K().S.life.jail) { Notice(); JailPage(); Where = Set::Jail; }
	else
	{
		UpdateBar();
		Notice();
		if (P == TEXT("Ladder")) { Ladder(); Where = Set::Meet; }
		else if (P == TEXT("Wagers")) { Wagers(); Where = Set::Bookie; }
		else if (P == TEXT("Underground")) { Underground(); Where = Set::Under; }
		else if (P == TEXT("Sponsor races")) { SponsorRaces(); Where = Set::Gala; }
		else if (P == TEXT("Tournaments")) { Tournaments(); Where = Set::Arena; }
		else if (P == TEXT("Cars")) { CarsPage(); }
		else if (P == TEXT("Parts and swaps")) { Garage(); }
		else if (P == TEXT("Exhaust")) { ExhaustPage(); }
		else if (P == TEXT("Stance")) { StancePage(); }
		else if (P == TEXT("Dyno")) { DynoPage(); }
		else if (P == TEXT("Tuning")) { Tuning(); Where = Set::Shop; }
		else if (P == TEXT("New cars")) { Dealer(); Where = Set::Dealer; With = Lot; }
		else if (P == TEXT("Used lot")) { UsedLot(); Where = Set::UsedLot; }
		else if (P == TEXT("Black market")) { BlackMarket(); Where = Set::Alley; }
		else if (P == TEXT("Town map")) { Town(); Where = K().S.life.place == "hospital" && (Spot.empty() || Spot == "hospital") ? Set::Hospital : Set::Town; }
		else if (P == TEXT("Legal jobs")) { Work(false); Where = Set::JobOffice; }
		else if (P == TEXT("Illegal jobs")) { Work(true); Where = Set::Cartel; }
		else if (P == TEXT("Car theft")) { Theft(); Where = Set::Alley; }
		else if (P == TEXT("Home")) { Home(); Where = Set::Home; }
		else if (P == TEXT("Wardrobe")) { Wardrobe(); Where = Set::Wardrobe; }
		else if (P == TEXT("Relationships")) { Relationships(); Where = Set::Date; }
		else if (P == TEXT("Mood")) { MoodPage(); Where = Set::Mood; }
		else if (P == TEXT("Stats")) { Stats(); }
		else if (P == TEXT("Sponsors")) { FamePage(); }
		else if (P == TEXT("Photo mode")) { PhotoPage(); return; }
		else if (P == TEXT("Sound")) { SoundSettings(); }
		else if (P == TEXT("Keys")) { KeySettings(); }
		else if (P == TEXT("Game")) { GameSettings(); }
		else { Settings(); }
	}
	D->Visit(Where, Where == Set::Date ? Partner : With);
}

TSharedRef<SWidget> SQmlUI::Menu()
{
	if (K().S.name.empty())
	{
		return NameScreen();
	}
	if (!K().S.life.over && (D->draft || !K().S.life.made))
	{
		return CreatorScreen();
	}
	if (bFolded && !D->photo.on && !K().S.life.over)
	{
		return SNew(SOverlay) + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 22.f, 24.f, 0.f)[ Fold(TEXT("Show menu")) ];
	}
	// standing in the hospital shows the ward instead of the town map
	const bool bWard = K().S.life.place == "hospital" && (Spot.empty() || Spot == "hospital");
	const bool bLocked = K().Locked(), bTown = !bLocked && Tab == TEXT("World") && !bWard;
	const FString Here = Tab + SubPage() + Shelf + Str(Lot) + Str(Group) + Str(Partner) + Str(Spot);
	const float Offset = Scroll && Here == LastPage ? Scroll->GetScrollOffset() : 0.f;
	LastPage = Here;
	int Into = 0, Need = 1;
	const int32 Lv = QML::Level(K().S.xp, &Into, &Need);

	SAssignNew(Page, SVerticalBox);
	TSharedRef<SVerticalBox> Tabs = SNew(SVerticalBox);
	if (!bLocked)
	{
		TSharedRef<SHorizontalBox> Main = SNew(SHorizontalBox);
		int32 i = 0;
		for (const FNav& N : Nav)
		{
			const FString T(N.Tab);
			const bool bOn = Tab == T;
			Main->AddSlot().FillWidth(1.f).Padding(i ? 6.f : 0.f, 0.f, 0.f, 0.f)
			[
				SNew(SBox).HeightOverride(66.f)
				[
					SNew(SButton).ButtonStyle(Style(bOn ? Cyan : Edge)).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(0.f, 3.f))
					.OnClicked_Lambda([this, T]() { D->sounds.push_back(QML::Sound::Click); K().notice.clear(); Open(T); return FReply::Handled(); })
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ SNew(SBox).WidthOverride(28.f).HeightOverride(28.f)[ SNew(STabIcon).Which(i).bOn(bOn) ] ]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 3.f, 0.f, 0.f)[ Text(T, D->photo.on ? 10 : 11, bOn ? Night : Ink, true, ETextJustify::Center) ]
					]
				]
			];
			i++;
		}
		Tabs->AddSlot().AutoHeight()[ Main ];
		for (const FNav& N : Nav)
		{
			if (Tab != N.Tab || N.Pages.Num() < 2)
			{
				continue;
			}
			TSharedRef<SHorizontalBox> Row_ = SNew(SHorizontalBox);
			bool bFirst = true;
			for (const FString& P : N.Pages)
			{
				Row_->AddSlot().FillWidth(1.f).Padding(bFirst ? 0.f : 6.f, 0.f, 0.f, 0.f)[ SNew(SBox).HeightOverride(46.f)[ Button(P, [this, P]() { K().notice.clear(); Open(Tab, P); }, SubPage() == P, true, N.Pages.Num() > 4 ? 11 : 13) ] ];
				bFirst = false;
			}
			Tabs->AddSlot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)[ Row_ ];
		}
	}
	if (bMissing)
	{
		Note(TEXT("The game's materials are missing, so everything looks flat. Stop, close and reopen the project, then press Play again."), Amber);
	}
	BuildPage();

	const float Progress = static_cast<float>(Into) / Need;
	const QML::Set Place = D->Place();
	const bool bCar = Place == QML::Set::Showroom || Place == QML::Set::Dealer || Place == QML::Set::Shop || Place == QML::Set::UsedLot || Place == QML::Set::Alley;
	TSharedRef<SWidget> Whole = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(D->photo.on ? .42f : .56f)
		[
			SNew(SBorder).BorderImage(Brush(Night, .93f, 0.f)).Padding(FMargin(28.f, 18.f, 20.f, 14.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Text(TEXT("QUARTER MILE LADDER"), 27, Hot, true) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Text(Cash(K().S.cash), 25, Good, true) ]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)[ Text(Str(K().Driver()) + FString::Printf(TEXT("   |   Level %d"), Lv), 14, Ink, true) ]
					+ SHorizontalBox::Slot().AutoWidth()[ Text(FString::Printf(TEXT("%d / %d XP"), Into, Need), 14, Dim) ]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).HeightOverride(10.f)
					[
						SNew(SBorder).BorderImage(Brush(Edge, 1.f, 5.f)).Padding(FMargin(0.f))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(FMath::Max(.001f, Progress))[ SNew(SBorder).BorderImage(Brush(Hot, 1.f, 5.f)) ]
							+ SHorizontalBox::Slot().FillWidth(FMath::Max(.001f, 1.f - Progress))[ SNew(SBox) ]
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)[ FameBar(8.f) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[ bLocked ? TSharedRef<SWidget>(SNew(SOverlay)) : DayBar() ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)[ Vitals() ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f, 0.f, 4.f)[ Tabs ]
				+ SVerticalBox::Slot().FillHeight(1.f)
				[
					SAssignNew(Scroll, SScrollBox)
					+ SScrollBox::Slot().Padding(FMargin(0.f, 0.f, 14.f, 24.f))[ Page.ToSharedRef() ]
				]
			]
		]
		+ SHorizontalBox::Slot().FillWidth(D->photo.on ? .58f : .44f).VAlign(D->photo.on ? VAlign_Fill : VAlign_Bottom).Padding(D->photo.on ? 0.f : 32.f)[ D->photo.on ? PhotoStage() : bCar ? CarCard() : TSharedRef<SWidget>(SNew(SOverlay)) ];
	Scroll->SetScrollOffset(Offset);
	if (D->photo.on || K().S.life.over)
	{
		return Whole; // photo mode has its own button for this
	}
	return SNew(SOverlay)
		+ SOverlay::Slot()[ Whole ]
		+ SOverlay::Slot()[ bTown ? TownLabels() : TSharedRef<SWidget>(SNew(SOverlay)) ]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 22.f, 24.f, 0.f)[ Fold(TEXT("Hide menu")) ];
}

// Folds the menu away to show the whole place behind it, and brings it back.
TSharedRef<SWidget> SQmlUI::Fold(const FString& Name)
{
	return SNew(SBox).WidthOverride(170.f).HeightOverride(50.f)[ Button(Name, [this]() { bFolded = !bFolded; }, false, true, 14) ];
}

TSharedRef<SWidget> SQmlUI::CarCard()
{
	const QML::CarState& C = K().Car();
	const QML::Spec S = K().MySpec(C);
	const int32 Cls = QML::ClassOf(C);
	const FString Lines = FString::Printf(TEXT("%d hp   |   %d kg   |   %sL %s\n%s %s   |   grip %sg   |   nitrous %ss"), S.hp, QML::RoundInt(S.kg), *Str(QML::Litres(C), 1), *Str(QML::EngineName(C)), *Str(QML::FindDrive(QML::DriveOf(C)).n), C.autoBox ? TEXT("automatic") : TEXT("manual"), *Str(S.grip, 2), *Str(S.nitro, 1));
	return Panel(Night, .85f, FMargin(24.f, 16.f), SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Text(Str(QML::Cars[C.id].n), 22, Ink, true) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f)[ Text(TEXT("Class ") + Tier(Cls), 18, TierHex(Cls), true) ]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[ Text(Lines, 15, Dim, false, ETextJustify::Left, true) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)[ SNew(SBox).HeightOverride(50.f)[ Button(TEXT("Doors"), [this]() { D->openDoors = !D->openDoors; }, D->openDoors, !QML::BikeKind(C.id), 14) ] ]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(8.f, 0.f)[ SNew(SBox).HeightOverride(50.f)[ Button(TEXT("Hood"), [this]() { D->openHood = !D->openHood; }, D->openHood, !QML::BikeKind(C.id), 14) ] ]
			+ SHorizontalBox::Slot().FillWidth(1.f)[ SNew(SBox).HeightOverride(50.f)[ Button(D->HasBed() ? TEXT("Tailgate") : TEXT("Trunk"), [this]() { D->openTrunk = !D->openTrunk; }, D->openTrunk, !QML::BikeKind(C.id), 14) ] ]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(8.f, 0.f, 0.f, 0.f)
			[
				SNew(SBox).HeightOverride(50.f)
				[
					SNew(SButton).ButtonStyle(Style(Edge)).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(4.f)).ClickMethod(EButtonClickMethod::DownAndUp).TouchMethod(EButtonTouchMethod::DownAndUp)
					.OnPressed_Lambda([this]() { bRev = true; })
					.OnReleased_Lambda([this]() { bRev = false; })
					[ Text(TEXT("Rev it"), 14, Ink, true, ETextJustify::Center) ]
				]
			]
		]);
}

/* ---- pages ---- */
void SQmlUI::Condition()
{
	const QML::CarState& C = K().Car();
	const int32 Cost = QML::RepairCost(C);
	const bool bBroken = QML::Broken(C);
	const auto Left = [](double V) { return QML::RoundInt(100 - V); };
	const int32 Worst = FMath::Min3(Left(C.dEngine), Left(C.dTrans), Left(C.dTires));
	FChoice Fix;
	Fix.Name = Cost == 0 ? FString(TEXT("Like new")) : K().S.cash < Cost ? TEXT("Repair\n(pay ") + Cash(K().S.cash) + TEXT(")") : TEXT("Repair\n") + Cash(Cost);
	Fix.bEnabled = Cost > 0 && !K().SeriesOn();
	if (K().SeriesOn())
	{
		Fix.Name = TEXT("Locked until the\nboss series ends");
	}
	Fix.Act = [this]() { K().Repair(); Changed(true); };
	const int32 Off = K().S.dents ? QML::LostParts(C.body) : 0;
	const bool bWheel = QML::LostWheels(Off) > 0;
	Row(bBroken ? TEXT("Broken down: repair before racing") : bWheel ? TEXT("Missing a wheel: repair before racing") : Off ? TEXT("Car condition: parts missing") : TEXT("Car condition"), FString::Printf(TEXT("Engine %d%%     Gearbox %d%%     Tires %d%%"), Left(C.dEngine), Left(C.dTrans), Left(C.dTires)), Fix, bBroken || bWheel || Worst <= 30 ? Bad : Worst <= 60 ? Amber : Ink);
}

void SQmlUI::Ladder()
{
	Condition();
	const bool bReady = !QML::Broken(K().Car());
	if (K().S.beat[4] >= QML::LadderRaces)
	{
		Note(TEXT("S-Tier Champion! You cleared the ladder. Replay any race for cash."), Amber);
	}
	if (K().SeriesOn())
	{
		Row(TEXT("Boss series against ") + Str(QML::Rivals[K().S.bossTier][QML::LadderRaces - 1]), FString::Printf(TEXT("%d of %d won. Same car, same distance, no repairs. One loss starts it over."), K().S.bossWins, QML::SeriesWins), Sure(TEXT("series"), Choose(TEXT("Give up"), true, [this]() { K().DropSeries(); Did(false); })), Amber);
	}
	DistancePick();
	for (int32 T = 4; T >= 0; T--)
	{
		const bool bOpen = K().TierOpen(T);
		Head(TEXT("Tier ") + Tier(T), TierHex(T), bOpen ? FString::Printf(TEXT("%d of %d beaten   |   "), K().S.beat[T], QML::LadderRaces) + Str(QML::RaceHours[T], 1) + TEXT(" hours each") : TEXT("Locked: beat the ") + Tier(T - 1) + TEXT(" boss"));
		if (!bOpen)
		{
			continue;
		}
		TArray<FChoice> List;
		for (int32 i = 0; i < QML::LadderRaces; i++)
		{
			FChoice C;
			C.Name = (i == QML::LadderRaces - 1 ? TEXT("Boss: ") : TEXT("")) + Str(QML::Rivals[T][i]) + (i < K().S.beat[T] ? TEXT(" (beaten)\n") : i == QML::LadderRaces - 1 ? TEXT(" (3 in a row)\n") : TEXT("\n")) + Cash(K().Reward(T, i));
			C.bEnabled = bReady && i <= K().S.beat[T] && (!K().SeriesOn() || (T == K().S.bossTier && i == QML::LadderRaces - 1));
			C.Act = [this, T, i]() { StartLadder(T, i); };
			List.Add(C);
		}
		Options(List, 236.f, 84.f);
	}
	Note(TEXT("First, hold GAS for a burnout and let go in the green. Then hold GAS in the countdown and keep the needle in the green, then shift in the green. Crossing the center line is a DNF. Sitting on the redline overheats the engine, and it blows if you stay there. Bad shifts and wheelspin wear the car."));
	Note(TEXT("Keys: ") + KeyName(QML::KeyGas) + TEXT(" is gas, ") + KeyName(QML::KeyShift) + TEXT(" shifts up, ") + KeyName(QML::KeyDown) + TEXT(" shifts down, ") + KeyName(QML::KeyNitro) + TEXT(" is nitrous, ") + KeyName(QML::KeyLeft) + TEXT(" and ") + KeyName(QML::KeyRight) + TEXT(" steer, ") + KeyName(QML::KeyCamera) + TEXT(" changes the camera. Change them under Settings, Keys."));
}

TSharedRef<SWidget> SQmlUI::FameBar(float Height)
{
	const float Share = static_cast<float>(K().S.fame / 100.0);
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)[ Text(FString::Printf(TEXT("Fame %d"), QML::RoundInt(K().S.fame)), 12, Amber, true) ]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(SBox).HeightOverride(Height)
			[
				SNew(SBorder).BorderImage(Brush(Edge, 1.f, Height / 2)).Padding(FMargin(0.f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(FMath::Max(.001f, Share))[ SNew(SBorder).BorderImage(Brush(Amber, 1.f, Height / 2)) ]
					+ SHorizontalBox::Slot().FillWidth(FMath::Max(.001f, 1.f - Share))[ SNew(SBox) ]
				]
			]
		];
}

// against the clock on the sponsors' own tracks
void SQmlUI::SponsorRaces()
{
	const QML::SaveState& S = K().S;
	const bool bIn = S.fame >= QML::ShowFame;
	Head(TEXT("By invitation only"), Amber, FString::Printf(TEXT("Fame %d of %d needed"), QML::RoundInt(S.fame), QML::RoundInt(QML::ShowFame)));
	Page->AddSlot().AutoHeight().Padding(0.f, 4.f)[ FameBar(22.f) ];
	Note(bIn ? FString(TEXT("Beat the clock on tracks the sponsors built for themselves. Drag strips and circuits take turns, and a medal opens the next event. The other drivers are company: only your time counts.")) : FString(TEXT("Only the richest and most famous drivers race here. Win races, tournaments and boss series to get noticed.")), bIn ? Dim : Amber);
	Condition();
	for (int32 i = 0; i < static_cast<int32>(QML::Shows.size()); i++)
	{
		const QML::ShowDef& E = QML::Shows[i];
		const int32 Medal = i < static_cast<int32>(S.medals.size()) ? S.medals[i] : 0;
		const double Best = i < static_cast<int32>(S.showBest.size()) ? S.showBest[i] : 0;
		const FString Why = Str(K().ShowLock(i));
		const FString Won = Medal == 3 ? FString(TEXT("   |   GOLD")) : Medal == 2 ? FString(TEXT("   |   SILVER")) : Medal == 1 ? FString(TEXT("   |   BRONZE")) : FString();
		Row(Str(std::string(E.n)) + Won, FString(E.drag ? TEXT("Drag, ") : TEXT("Circuit, ")) + (E.drag ? FString(UTF8_TO_TCHAR(QML::Distances[E.place].name)) : FString::Printf(TEXT("%d laps"), QML::Circuits[E.place].laps)) + TEXT("   |   ") + Str(std::string(E.note)) + TEXT("\nGold ") + Str(E.time[0], 1) + TEXT("s   Silver ") + Str(E.time[1], 1) + TEXT("s   Bronze ") + Str(E.time[2], 1) + TEXT("s   |   Gold pays ") + Cash(K().Earn(E.purse)) + (Best > 0 ? TEXT("   |   Your best ") + Str(Best, 2) + TEXT("s") : FString()),
			Choose(Why.IsEmpty() ? TEXT("Race\nEntry ") + Cash(E.fee) : Why, Why.IsEmpty(), [this, i]() { K().notice.clear(); D->StartShow(i); if (!D->Racing()) { Changed(false); } }), Str(std::string(E.hex)));
	}
}

void SQmlUI::FamePage()
{
	Head(TEXT("Fame"), Amber, TEXT("Win races to get noticed. Losing and not finishing cost a little."));
	Page->AddSlot().AutoHeight().Padding(0.f, 4.f)[ FameBar(22.f) ];
	const QML::SaveState& S = K().S;
	if (K().DealOn())
	{
		const QML::SponsorDef& D_ = QML::Sponsors[S.deal];
		Head(TEXT("Your contract"), Str(std::string(D_.hex)));
		Row(Str(std::string(D_.name)) + TEXT("   |   ") + Str(QML::Cars[S.dealCar].n), FString::Printf(TEXT("%d races left. Race prizes x%.2f in that car."), S.dealLeft, D_.pay),
			Sure(TEXT("tear"), Choose(TEXT("Tear it up\nfame -15"), true, [this]() { K().TearUp(); Did(true); })), Str(std::string(D_.hex)));
	}
	Head(TEXT("Sponsors"), Cyan, TEXT("One contract at a time, on the car you are driving. Wagers pay what you bet."));
	for (int32 i = 0; i < 7; i++)
	{
		const QML::SponsorDef& D_ = QML::Sponsors[i];
		FString Terms = FString::Printf(TEXT("Prizes x%.2f for %d races."), D_.pay, D_.races);
		Terms = Terms + (D_.sticker[0] ? TEXT(" Their sticker goes on your doors.") : TEXT(" No sticker."));
		const int32 Part = QML::PartIndex(D_.part);
		if (Part >= 0)
		{
			Terms = Terms + TEXT("\nFree upgrade: ") + Str(std::string(QML::Parts[Part].n)) + TEXT(" +1 stage, which you can't change until the contract ends.");
		}
		const FString Why = Str(K().SponsorBlock(i));
		Row(Str(std::string(D_.name)), Terms, Choose(Why.IsEmpty() ? FString(TEXT("Sign")) : Why, Why.IsEmpty(), [this, i]() { K().Sign(i); Did(true); }, K().DealOn() && S.deal == i), Str(std::string(D_.hex)));
	}
}

void SQmlUI::DistancePick()
{
	const int32 Now = K().RaceDist();
	Head(TEXT("Distance"), Cyan, Now == 0 ? TEXT("The classic sprint.") : Now == 1 ? TEXT("Takes longer out of your day, pays 1.5x.") : TEXT("Twice the time out of your day, pays 2.2x."));
	TArray<FChoice> List;
	for (int32 i = 0; i < 3; i++)
	{
		List.Add({ FString(UTF8_TO_TCHAR(QML::Distances[i].name)), Now == i, !K().SeriesOn(), [this, i]() { K().S.dist = i; Changed(false); } });
	}
	Options(List, 154.f, 54.f);
}

void SQmlUI::Underground()
{
	Note(TEXT("Race through the city against three street racers. Ram them off the pace, but watch your own car: a battered car is slower, and a wrecked one earns nothing."));
	if (!K().S.life.stolen.empty())
	{
		TArray<FChoice> Rides;
		const auto Take = [this](int32 i) { return [this, i]() { K().ride = i; D->Preview(K().Ride()); }; };
		Rides.Add(Choose(TEXT("Your ") + Str(QML::Cars[K().Car().id].n), true, Take(-1), K().ride < 0));
		for (int32 i = 0; i < static_cast<int32>(K().S.life.stolen.size()); i++)
		{
			Rides.Add(Choose(TEXT("Stolen ") + Str(QML::Cars[K().S.life.stolen[i].id].n), true, Take(i), K().ride == i));
		}
		Options(Rides, 236.f, 60.f);
	}
	if (K().ride < 0)
	{
		Condition();
	}
	else
	{
		Note(TEXT("Hot car: more heat from the police, and they may impound it."), Amber);
	}
	const int32 Cls = QML::ClassOf(K().Ride());
	struct FKind { QML::Meet Meet; const TCHAR* Name; const TCHAR* Rule; };
	for (const FKind& Kind : { FKind{ QML::Meet::Circuit, TEXT("Circuits"), TEXT("First across the line after the last lap") }, FKind{ QML::Meet::Elimination, TEXT("Elimination"), TEXT("Whoever is last at the end of each lap is out") }, FKind{ QML::Meet::Takedown, TEXT("Takedown"), TEXT("Wreck every rival within two and a half minutes") } })
	{
	Head(Kind.Name, Kind.Meet == QML::Meet::Takedown ? Bad : Kind.Meet == QML::Meet::Elimination ? Amber : Cyan, Kind.Rule);
	for (int32 i = 0; i < static_cast<int32>(QML::Circuits.size()); i++)
	{
		if (QML::Circuits[i].meet != Kind.Meet) { continue; }
		const FString Why = Str(K().CircuitLock(i));
		FChoice Enter;
		Enter.Name = Why.IsEmpty() ? TEXT("Race\nEntry ") + Cash(QML::CircuitFee(i, Cls)) : Why;
		Enter.bEnabled = Why.IsEmpty();
		Enter.Act = [this, i]()
		{
			if (!K().CupLock() && K().MayRace(QML::CircuitHours, K().Ride()))
			{
				K().notice.clear();
				D->StartStreet(i);
			}
		};
		Row(Str(QML::Circuits[i].n) + (Kind.Meet == QML::Meet::Takedown ? FString() : FString::Printf(TEXT(", %d laps"), QML::Circuits[i].laps)), TEXT("1st ") + Cash(K().Earn(QML::CircuitPrize(i, Cls, 0))) + TEXT("   |   2nd ") + Cash(K().Earn(QML::CircuitPrize(i, Cls, 1))) + TEXT("   |   3rd ") + Cash(K().Earn(QML::CircuitPrize(i, Cls, 2))), Enter, Str(std::string(QML::Circuits[i].neon)));
	}
	}
	Note(TEXT("Each rival you wreck pays ") + Cash(QML::RoundInt(QML::Prize(Cls, 0) * .4)) + TEXT(" and 15 XP. Damage to your car is added to its wear, so budget for repairs. Rivals and prizes match your car's class."));
	Note(TEXT("Keys: ") + KeyName(QML::KeyDriveGas) + TEXT(" is gas, ") + KeyName(QML::KeyBrake) + TEXT(" brakes, ") + KeyName(QML::KeyLeft) + TEXT(" and ") + KeyName(QML::KeyRight) + TEXT(" steer, ") + KeyName(QML::KeyDriveNitro) + TEXT(" is nitrous, ") + KeyName(QML::KeyCamera) + TEXT(" changes the camera. Nitrous refills, but it heats the engine, so watch the gauge."));
}

static FString Effects(double Pow, double Kg, double Wear, double Heat)
{
	TArray<FString> L;
	if (Pow > 1) { L.Add(TEXT("+") + Str((Pow - 1) * 100, 1) + TEXT("% power")); }
	if (Kg != 0) { L.Add((Kg > 0 ? TEXT("+") : TEXT("")) + Str(Kg, 0) + TEXT(" kg")); }
	if (Wear != 1) { L.Add((Wear > 1 ? TEXT("+") : TEXT("")) + Str((Wear - 1) * 100, 0) + TEXT("% wear")); }
	if (Heat != 1) { L.Add((Heat > 1 ? TEXT("+") : TEXT("")) + Str((Heat - 1) * 100, 0) + TEXT("% heat")); }
	return L.Num() ? FString::Join(L, TEXT(", ")) : FString(TEXT("Stock"));
}

void SQmlUI::Garage()
{
	TArray<FChoice> Shelves;
	for (const TCHAR* Name : { TEXT("Upgrades"), TEXT("Engines"), TEXT("Drivetrain"), TEXT("Fuel"), TEXT("Cooling"), TEXT("Materials"), TEXT("Body parts"), TEXT("Paint"), TEXT("Wheels"), TEXT("Vinyls") })
	{
		const FString N(Name);
		if (QML::BikeKind(K().Car().id) && (N == TEXT("Engines") || N == TEXT("Drivetrain") || N == TEXT("Body parts") || N == TEXT("Vinyls"))) // no room for these on a bike
		{
			if (Shelf == N) { Shelf = TEXT("Upgrades"); }
			continue;
		}
		Shelves.Add({ N, Shelf == N, true, [this, N]() { Shelf = N; } });
	}
	Options(Shelves, 126.f, 56.f);
	QML::CarState& C = K().Car();
	const auto Pick = [this](int32 Now, TFunction<void(int32)> Set, std::initializer_list<const TCHAR*> Names)
	{
		TArray<FChoice> List;
		for (const TCHAR* Name : Names)
		{
			const int32 i = List.Num();
			List.Add({ FString(Name), Now == i, true, [this, Set, i]() { Set(i); Changed(true); } });
		}
		Options(List);
	};

	if (Shelf == TEXT("Upgrades"))
	{
		Condition();
		for (int32 P = 0; P < static_cast<int32>(QML::Parts.size()); P++)
		{
			const int32 N = C.up[P];
			const bool bMax = N >= QML::MaxStage;
			const int32 Cost = bMax ? 0 : QML::StageCost(C, N + 1), Lv = bMax ? 0 : QML::StageLevel(P, N + 1);
			FChoice Buy;
			Buy.Name = bMax ? FString(TEXT("Maxed")) : Str(std::string(QML::Quality[N])) + TEXT("\n") + (K().Lv() < Lv ? FString::Printf(TEXT("Level %d"), Lv) : Cash(Cost));
			Buy.bEnabled = !bMax && K().Lv() >= Lv && K().S.cash >= Cost;
			Buy.Act = [this, P]() { Changed(K().BuyStage(P)); };
			const bool bBoost = QML::Parts[P].id == "turbo";
			Row(Str(QML::Parts[P].n), Str(QML::Parts[P].note) + (bBoost ? TEXT("") : TEXT(" per stage")), Buy, Ink, N);
			if (bBoost)
			{
				Pick(C.super ? 1 : 0, [this](int32 i) { if (!K().Held(QML::PartIndex("turbo"))) { K().Car().super = i == 1; } }, { TEXT("Turbo"), TEXT("Supercharger") });
				Note(TEXT("Turbo: more power, but weaker at low revs. Supercharger: less power, no lag. Swap any time."));
			}
		}
		const int32 Cost = QML::MultCost(C, 3);
		FChoice Bar = Sale(false, C.hasBar, 4, Cost, [this]() { Changed(K().ToggleBar()); });
		if (C.bar)
		{
			Bar.Name = TEXT("Remove");
			Bar.bEnabled = true;
		}
		Row(TEXT("Wheelie bars"), TEXT("Catch the nose so big launches stay fast and land softly. +9 kg."), Bar);
		Head(TEXT("Parachute"), Cyan, TEXT("Opens past the finish line in drag races. In the open world, ") + KeyName(QML::KeyChute) + TEXT(" throws it out at speed. +6 kg each."));
		TArray<FChoice> Silks;
		Silks.Add({ TEXT("None"), C.chute == 0, true, [this]() { Changed(K().FitChute(0)); } });
		for (int32 i = 1; i < 3; i++)
		{
			const FString Name = i > 1 ? TEXT("Twin") : TEXT("Single");
			FChoice Silk = Sale(C.chute == i, C.chutes >= i, i > 1 ? 6 : 3, QML::MultCost(C, i > 1 ? 3.5 : 2), [this, i]() { Changed(K().FitChute(i)); });
			Silk.Name = Name + TEXT("\n") + Silk.Name;
			Silks.Add(Silk);
		}
		Options(Silks, 190.f, 62.f);
		Head(TEXT("Nitrous tanks"), Cyan, C.up[QML::PartIndex("nitro")] > 0 ? TEXT("More bottles, longer shots. The button works again once they are half full. Pressure, warmer and jets are under Tuning.") : TEXT("Fit the Nitrous upgrade first."));
		for (int32 i = 0; i < static_cast<int32>(QML::Tanks.size()); i++)
		{
			const QML::TankDef& Def = QML::Tanks[i];
			FChoice Tank = Sale(C.tank == i, Def.mult <= 0 || K().HasLook("tank:" + std::to_string(i)), Def.lv, QML::MultCost(C, Def.mult), [this, i]() { Changed(K().FitTank(i)); });
			Tank.bEnabled = Tank.bEnabled && C.up[QML::PartIndex("nitro")] > 0;
			Row(Str(std::string(Def.n)), Str(std::string(Def.note)), Tank);
		}
	}
	else if (Shelf == TEXT("Engines"))
	{
		const int32 Cls = QML::ClassOf(C), Next = QML::NextClassAt(Cls);
		Note(TEXT("Horsepower and litres set your class. ") + (Next > 0 ? FString::Printf(TEXT("%d more rating points reaches class %s. "), Next - QML::Rating(C), *Tier(Cls + 1)) : FString()) + TEXT("Races below your class pay less, and races above it pay more."));
		TArray<FChoice> Groups;
		for (const QML::NamePair& G : QML::Groups)
		{
			Groups.Add({ Str(G.n), Group == G.id, true, [this, G]() { Group = G.id; } });
		}
		Options(Groups, 186.f, 56.f);
		const QML::CarDef& Def = QML::Cars[C.id];
		{ // what is in the car now
			FString Fitted;
			for (size_t i = 0; i < QML::Parts.size(); i++)
			{
				const std::string& Id = QML::Parts[i].id;
				if (C.up[i] > 0 && (Id == "engine" || Id == "cam" || Id == "turbo" || Id == "crank" || Id == "rods" || Id == "pistons" || Id == "block" || Id == "fuel")) { Fitted = Fitted + (Fitted.IsEmpty() ? FString(TEXT("")) : FString(TEXT(", "))) + Str(QML::Parts[i].n) + TEXT(" ") + FString::FromInt(C.up[i]); }
			}
			Row(TEXT("In the car: ") + Str(QML::Litres(C), 1) + TEXT("L ") + Str(QML::EngineName(C)), Fitted.IsEmpty() ? FString(TEXT("No engine upgrades yet. When you swap it out, its upgrades go with it.")) : TEXT("Goes with it when you swap: ") + Fitted, FChoice(), Cyan);
		}
		Head(TEXT("Engine room"), Cyan, FString::Printf(TEXT("%d of %d stands in use. Any engine here fits any of your cars."), static_cast<int32>(K().S.motors.size()), QML::MostMotors));
		if (K().S.motors.empty()) { Note(TEXT("Empty. Swap an engine and the old one waits here with all its upgrades.")); }
		for (int32 i = 0; i < static_cast<int32>(K().S.motors.size()); i++)
		{
			const QML::CarState& M = K().S.motors[i];
			int32 Stages = 0;
			for (int U : M.up) { Stages += U; }
			const QML::EngineDef* E = QML::FindEngine(M.eng.empty() ? "stock:" + std::to_string(M.id) : M.eng);
			const FString From = M.eng.empty() ? TEXT("Out of the ") + Str(QML::Cars[M.id].n) : FString(TEXT("Crate engine"));
			Row(Str(QML::Litres(M), 1) + TEXT("L ") + Str(QML::EngineName(M)), From + FString::Printf(TEXT("   |   %d hp bare   |   %d upgrade stages   |   wear %d%%"), E ? QML::RoundInt(E->hp) : 0, Stages, QML::RoundInt(M.dEngine)), { TEXT("Fit"), false, true, [this, i]() { Changed(K().FitMotor(i)); } }, Ink, -1, { TEXT("Sell\n") + Cash(K().MotorValue(M)), false, true, [this, i]() { Changed(K().SellMotor(i)); } });
		}
		Head(TEXT("Buy an engine"), Cyan, TEXT("A new one arrives bare. The one you take out goes to the engine room."));
		{
			const QML::EngineDef* Own = QML::FindEngine("stock:" + std::to_string(C.id));
			const bool bWaiting = K().OwnMotor() >= 0;
			Row(TEXT("Stock ") + Str(Def.engL, 1) + TEXT("L ") + Str(Def.engName), FString::Printf(TEXT("%d hp   |   %d kg"), Def.hp, QML::RoundInt(Def.engKg)), Sale(C.eng.empty(), bWaiting, 1, Own ? Own->price : 0, [this]() { Changed(K().FitEngine("")); }));
		}
		std::vector<const QML::EngineDef*> List;
		for (const QML::EngineDef& E : QML::Engines)
		{
			if (E.group == Group)
			{
				List.push_back(&E);
			}
		}
		std::sort(List.begin(), List.end(), [](const QML::EngineDef* A, const QML::EngineDef* B) { return A->l != B->l ? A->l < B->l : A->hp < B->hp; });
		for (const QML::EngineDef* E : List)
		{
			Row(Str(E->l, 1) + TEXT("L ") + Str(E->n), FString::Printf(TEXT("%d hp   |   %d kg%s"), QML::RoundInt(E->hp), QML::RoundInt(E->kg), E->id.compare(0, 5, "boxer") == 0 ? TEXT("   |   +4% grip") : TEXT("")), Sale(C.eng == E->id, false, E->lv, E->price, [this, E]() { Changed(K().FitEngine(E->id)); }));
		}
	}
	else if (Shelf == TEXT("Drivetrain"))
	{
		const std::string Stock = QML::Cars[C.id].dt;
		for (const QML::DriveDef& V : QML::Drives)
		{
			const bool bHave = V.id == Stock || std::find(C.dts.begin(), C.dts.end(), V.id) != C.dts.end();
			Row(Str(V.n) + (V.id == Stock ? TEXT(" (stock)") : TEXT("")), Str(V.note), Sale(QML::DriveOf(C) == V.id, bHave, V.lv, QML::MultCost(C, V.mult), [this, &V]() { Changed(K().FitDrive(V.id)); }));
		}
		Head(TEXT("Transmission"));
		Row(TEXT("Manual (stock)"), TEXT("You shift. Perfect shifts give a boost and XP."), Sale(!C.autoBox, true, 1, 0, [this]() { Changed(K().FitAuto(false)); }));
		Row(TEXT("Automatic"), TEXT("Shifts itself and widens the launch zone. No shift boost or shift XP, and a little less power."), Sale(C.autoBox, C.hasAuto, 3, QML::MultCost(C, 4), [this]() { Changed(K().FitAuto(true)); }));
	}
	else if (Shelf == TEXT("Fuel"))
	{
		Note(TEXT("Fuel injection runs cooler. Carburettors hit harder and run hotter."));
		for (int32 i = 0; i < static_cast<int32>(QML::Fuels.size()); i++)
		{
			const QML::FuelDef& F = QML::Fuels[i];
			const bool bHave = i == 0 || std::find(C.fuels.begin(), C.fuels.end(), i) != C.fuels.end();
			Row(Str(F.n), Effects(F.pow, 0, 1, F.heat) + (F.low > 1.01 ? TEXT(", punchy low end") : TEXT("")) + (F.high > 1.01 ? TEXT(", strong top end") : TEXT("")) + (F.zone > 0 ? TEXT(", wider shift zone") : F.zone < 0 ? TEXT(", narrower shift zone") : TEXT("")), Sale(C.fuel == i, bHave, F.lv, QML::MultCost(C, F.mult), [this, i]() { Changed(K().FitFuel(i)); }));
		}
	}
	else if (Shelf == TEXT("Cooling"))
	{
		Note(TEXT("Hard launches, high rpm and nitrous heat the engine. At the red end of the gauge you lose power, and after a few seconds the engine blows. More cooling means longer pulls and more nitrous."));
		const auto Percent = [](double V) { return (V >= 0 ? TEXT("+") : TEXT("")) + FString::FromInt(QML::RoundInt(V * 100)) + TEXT("%"); };
		const auto Weight = [](double V) { return V == 0 ? FString() : (V > 0 ? TEXT(", +") : TEXT(", ")) + Str(V, 0) + TEXT(" kg"); };
		Head(TEXT("Radiator"));
		for (int32 i = 0; i < static_cast<int32>(QML::Radiators.size()); i++)
		{
			const QML::RadiatorDef& Def = QML::Radiators[i];
			const bool bHave = i == 0 || std::find(C.rads.begin(), C.rads.end(), i) != C.rads.end();
			Row(Str(std::string(Def.n)), Str(std::string(Def.note)) + (i ? TEXT("\nCooling ") + Percent(Def.cool - 1) + Weight(Def.kg) : FString()), Sale(C.rad == i, bHave, Def.lv, QML::MultCost(C, Def.mult), [this, i]() { Changed(K().FitRadiator(i)); }));
		}
		Head(TEXT("Fan"));
		for (int32 i = 0; i < static_cast<int32>(QML::Fans.size()); i++)
		{
			const QML::FanDef& Def = QML::Fans[i];
			const bool bHave = i == 0 || std::find(C.fans.begin(), C.fans.end(), i) != C.fans.end();
			const FString Air = TEXT("\nAirflow ") + Percent(Def.cool - 1) + (Def.revs > 0 ? TEXT(", up to ") + Percent(Def.cool + Def.revs - 1) + TEXT(" at high rpm") : FString()) + (Def.hot > 0 ? TEXT(", ") + Percent(Def.hot) + TEXT(" more when warm") : FString());
			const FString Power = Def.pow == 1 ? FString() : (Def.pow > 1 ? TEXT(", +") : TEXT(", ")) + Str((Def.pow - 1) * 100, 1) + TEXT("% power");
			Row(Str(std::string(Def.n)), Str(std::string(Def.note)) + (i ? Air + Power + Weight(Def.kg) : FString()), Sale(C.fan == i, bHave, Def.lv, QML::MultCost(C, Def.mult), [this, i]() { Changed(K().FitFan(i)); }));
		}
	}
	else if (Shelf == TEXT("Materials"))
	{
		for (int32 P = 0; P < static_cast<int32>(QML::MatKeys.size()); P++)
		{
			const int32 Part = QML::PartIndex(QML::MatKeys[P]);
			Head(Str(QML::Parts[Part].n));
			if (QML::MatKeys[P] == "cam" && C.up[Part] == 0)
			{
				Note(TEXT("Install camshaft stage 1 to choose a material."));
				continue;
			}
			for (int32 i = 0; i < static_cast<int32>(QML::Mats[P].size()); i++)
			{
				const QML::MatDef& M = QML::Mats[P][i];
				Row(Str(M.n), Effects(M.pow, M.kg, M.wear, M.heat), Sale(C.mat[P] == i, K().HasMat(P, i), M.lv, QML::MultCost(C, M.mult), [this, P, i]() { Changed(K().FitMat(P, i)); }));
			}
		}
	}
	else
	{
		Looks();
	}
}

void SQmlUI::Tuning()
{
	QML::CarState& C = K().Car();
	Note(FString(TEXT("Wrench-Eye Walt: \"")) + Rant[Quote % UE_ARRAY_COUNT(Rant)] + TEXT("\""), Cyan);
	Row(TEXT("Best-case quarter mile: ") + Str(QML::BestTime(QML::Build(C)), 2) + TEXT("s"), TEXT("With a perfect launch, perfect shifts and nitrous from 3rd gear. Tuning is free and saved per car."), { TEXT("Restore\nstock tune"), false, true, [this]() { QML::CarState& X = K().Car(); X.gears = 5; X.rev = X.shift = 1; X.tune = QML::StockTune(); Changed(true); } });
	const auto Dial = [this](const FString& Title, const FString& Hint, const TArray<FString>& Names, int32 Now, TFunction<void(int32)> Set)
	{
		Head(Title);
		Note(Hint);
		TArray<FChoice> List;
		for (int32 i = 0; i < Names.Num(); i++)
		{
			List.Add({ Names[i], Now == i, true, [this, Set, i]() { Set(i); Changed(true); } });
		}
		Options(List, 178.f, 58.f);
	};
	Dial(TEXT("Gears"), TEXT("More gears keep the engine pulling, but mean more shifts to hit."), { TEXT("4-speed"), TEXT("5-speed"), TEXT("6-speed"), TEXT("7-speed") }, C.gears - 4, [this](int32 i) { K().Car().gears = i + 4; });
	TArray<FString> Names;
	for (const QML::RevDef& R : QML::Revs) { Names.Add(FString::FromInt(R.rpm)); }
	Dial(TEXT("Rev limit"), TEXT("Higher adds power and narrows the green shift zone."), Names, C.rev, [this](int32 i) { K().Car().rev = i; });
	Names.Reset();
	for (const QML::ShiftDef& S : QML::Shifts) { Names.Add(Str(S.n)); }
	Dial(TEXT("Shift speed"), TEXT("Faster shifts cost a little power and wear the gearbox more."), Names, C.shift, [this](int32 i) { K().Car().shift = i; });
	for (int32 T = 0; T < static_cast<int32>(QML::Tunes.size()); T++)
	{
		const QML::TuneDef& Def = QML::Tunes[T];
		const bool bBar = Def.part == "bar";
		if (!Def.part.empty() && !(bBar ? C.bar : C.up[QML::PartIndex(Def.part)] > 0))
		{
			Head(Str(Def.title));
			Note(TEXT("Install ") + (bBar ? FString(TEXT("wheelie bars")) : Str(QML::Parts[QML::PartIndex(Def.part)].n).ToLower() + TEXT(" stage 1")) + TEXT(" in the Garage to tune this."));
			continue;
		}
		Names.Reset();
		for (const QML::TuneOpt& O : Def.opts) { Names.Add(Str(O.n)); }
		Dial(Str(Def.title), Str(Def.note), Names, C.tune[T], [this, T](int32 i) { K().Car().tune[T] = i; });
	}
}

TSharedRef<SWidget> SQmlUI::MakeDyno(const FDynoLine& Mine, const FDynoLine& Base, const FDynoLine& Nos, float Top)
{
	return SNew(SDyno).Mine(Mine).Base(Base).Nos(Nos).Top(Top).At(&DynoAt);
}

void SQmlUI::ExhaustPage()
{
	Note(TEXT("Exhaust tuning changes how your car sounds. It is free and saved per car. Hold Rev it on the car card to listen."));
	for (int32 D_ = 0; D_ < static_cast<int32>(QML::PipeDials.size()); D_++)
	{
		const QML::PipeDial& Def = QML::PipeDials[D_];
		Head(Str(std::string(Def.title)));
		Note(Str(std::string(Def.note)));
		TArray<FChoice> List;
		for (int32 i = 0; i < static_cast<int32>(Def.names.size()); i++)
		{
			List.Add({ FString(UTF8_TO_TCHAR(Def.names[i])), K().Car().pipes[D_] == i, true, [this, D_, i]() { K().Car().pipes[D_] = i; Changed(true); } });
		}
		Options(List, 178.f, 54.f);
	}
}

void SQmlUI::StancePage()
{
	if (QML::BikeKind(K().Car().id))
	{
		Note(TEXT("Stance is for cars. Bikes and four wheelers keep their factory setup."));
		return;
	}
	const QML::CarState& C = K().Car();
	const QML::Spec Now = QML::Build(C);
	Note(TEXT("Wheels, tires, alignment and suspension height change the look and the way the car runs. All of it is free and saved per car. Drag strips use launch grip. City races and the open world use cornering."));
	Row(TEXT("Best-case quarter mile: ") + Str(QML::BestTime(Now), 2) + TEXT("s"), FString::Printf(TEXT("Launch grip %.2f g   |   Cornering %.2f g   |   %d kg"), Now.grip, Now.grip * Now.turn, QML::RoundInt(Now.kg)), { TEXT("Reset\nstance"), false, true, [this]()
	{
		QML::CarState& Car = K().Car();
		const QML::CarState Stock;
		Car.wheels = Stock.wheels;
		Car.fronts = Stock.fronts;
		Car.ride = Stock.ride;
		for (int32 i = 0; i < 2; i++)
		{
			Car.wall[i] = Stock.wall[i];
			Car.camber[i] = Car.toe[i] = Car.offset[i] = 0;
		}
		Changed(true);
	} }, Cyan);
	const TCHAR* const Ends[] = { TEXT("Rear"), TEXT("Front") };
	for (const int32 Axle : { 1, 0 })
	{
		const FString End(Ends[Axle]);
		Head(End + TEXT(" wheel size"), Cyan, Axle ? FString() : FString(TEXT("Small wheels leave harder. Big ones look the part but add weight and lengthen the gearing.")));
		TArray<FChoice> Wheels;
		for (int32 i = 0; i < static_cast<int32>(QML::WheelSizes.size()); i++)
		{
			Wheels.Add({ FString(UTF8_TO_TCHAR(QML::WheelSizes[i].name)), C.Size(Axle) == i, true, [this, i, Axle]()
			{
				QML::CarState& Car = K().Car();
				Car.fronts = Axle ? i : Car.Size(1);
				Car.wheels = Axle ? Car.wheels : i;
				Changed(true);
			} });
		}
		Options(Wheels, 154.f, 54.f);
	}
	for (const int32 Axle : { 1, 0 })
	{
		Head(FString(Ends[Axle]) + TEXT(" tire-to-rim ratio"), Cyan, Axle ? FString() : FString(TEXT("More tire and less rim grips harder off the line. Less tire and more rim corners better.")));
		TArray<FChoice> Walls;
		for (int32 i = 0; i < static_cast<int32>(QML::TireWalls.size()); i++)
		{
			Walls.Add({ FString(UTF8_TO_TCHAR(QML::TireWalls[i].name)), C.wall[Axle] == i, true, [this, i, Axle]() { K().Car().wall[Axle] = i; Changed(true); } });
		}
		Options(Walls, 154.f, 58.f);
	}
	const auto Dial = [this](const TCHAR* Name, double Low, double High, const TCHAR* Unit, TFunction<double&()> At)
	{
		Slider(FString(Name), Low, High, 1, FString(Unit), [At]() { return At(); }, [this, At](double V)
		{
			At() = QML::RoundInt(V * 10.0) / 10.0;
			bCarDirty = true;
		}, [this]() { Changed(true); });
	};
	Head(TEXT("Wheel offset"), Cyan, TEXT("Plus pushes the wheels out past the body, minus tucks them in. A wider stance corners a little better and drags a little more."));
	Dial(TEXT("Front"), -5.0, 12.0, TEXT(" cm"), [this]() -> double& { return K().Car().offset[1]; });
	Dial(TEXT("Rear"), -5.0, 12.0, TEXT(" cm"), [this]() -> double& { return K().Car().offset[0]; });
	Head(TEXT("Camber"), Cyan, TEXT("Minus leans the tops in. About -2.5 at the front corners best. Too much costs launch grip and eats tires."));
	Dial(TEXT("Front"), -12.0, 4.0, TEXT(" deg"), [this]() -> double& { return K().Car().camber[1]; });
	Dial(TEXT("Rear"), -12.0, 4.0, TEXT(" deg"), [this]() -> double& { return K().Car().camber[0]; });
	Head(TEXT("Toe"), Cyan, TEXT("Plus points the wheels in, minus points them out. A little out at the front turns in quicker. Any toe scrubs off speed and wears tires."));
	Dial(TEXT("Front"), -3.0, 3.0, TEXT(" deg"), [this]() -> double& { return K().Car().toe[1]; });
	Dial(TEXT("Rear"), -3.0, 3.0, TEXT(" deg"), [this]() -> double& { return K().Car().toe[0]; });
	Head(TEXT("Suspension height"), Cyan, TEXT("Low cuts drag but squats less onto the rear tires. High looks tough and catches more air."));
	TArray<FChoice> Heights;
	for (int32 i = 0; i < static_cast<int32>(QML::RideHeights.size()); i++)
	{
		Heights.Add({ FString(UTF8_TO_TCHAR(QML::RideHeights[i].name)), C.ride == i, true, [this, i]() { K().Car().ride = i; Changed(true); } });
	}
	Options(Heights, 154.f, 54.f);
}

void SQmlUI::DynoPage()
{
	const QML::CarState& C = K().Car();
	QML::CarState Factory;
	Factory.id = C.id;
	const QML::Spec Now = QML::Worn(C), Stock = QML::Build(Factory);
	const bool bDiesel = QML::KindOf(C).diesel;
	const auto Curve = [](const QML::Spec& S, double Boost, bool bOil)
	{
		FDynoLine L;
		const double Redline = S.rev * (bOil ? .62 : 1.0);
		for (int32 i = 0; i <= 40; i++)
		{
			const double Share = .2 + .8 * i / 40.0, Rpm = Redline * Share, Hp = QML::EngineHp(S, Share) * Boost, Torque = Hp * 5252.0 / Rpm;
			L.Hp.Add(static_cast<float>(Hp));
			L.Torque.Add(static_cast<float>(Torque));
			if (Hp > L.PeakHp) { L.PeakHp = Hp; L.HpAt = Rpm; }
			if (Torque > L.PeakTorque) { L.PeakTorque = Torque; L.TorqueAt = Rpm; }
		}
		L.Redline = Redline;
		return L;
	};
	const FDynoLine Mine = Curve(Now, 1.0, bDiesel), Base = Curve(Stock, 1.0, QML::KindOf(Factory).diesel);
	const bool bNos = Now.nitro > 0;
	const FDynoLine Nos = bNos ? Curve(Now, Now.nosPow, bDiesel) : FDynoLine();
	float Top = 1.f;
	for (const FDynoLine* L : { &Mine, &Base, &Nos })
	{
		for (const float V : L->Hp) { Top = FMath::Max(Top, V); }
		for (const float V : L->Torque) { Top = FMath::Max(Top, V); }
	}
	Head(TEXT("Dyno"), Cyan, TEXT("Horsepower in pink, torque in blue. Faint lines are the car as it left the factory."));
	Page->AddSlot().AutoHeight()[ Text(QML::RoundInt(Top) > 0 ? FString::Printf(TEXT("Top of the graph: %d"), QML::RoundInt(Top)) : FString(), 12, Dim) ];
	Page->AddSlot().AutoHeight().Padding(0.f, 4.f)[ SNew(SBox).HeightOverride(300.f)[ MakeDyno(Mine, Base, Nos, Top) ] ];
	Page->AddSlot().AutoHeight()[ Text(FString::Printf(TEXT("%d rpm   to   %d rpm"), QML::RoundInt(Mine.Redline * .2), QML::RoundInt(Mine.Redline)), 12, Dim) ];
	Options({ Choose(TEXT("Run a pull"), true, [this]() { DynoAt = 0.f; }, true) }, 220.f, 54.f);
	const auto Peaks = [](const FDynoLine& L) { return FString::Printf(TEXT("%d hp at %d rpm   |   %d lb-ft at %d rpm"), QML::RoundInt(L.PeakHp), QML::RoundInt(L.HpAt), QML::RoundInt(L.PeakTorque), QML::RoundInt(L.TorqueAt)); };
	Row(TEXT("Your car now"), Peaks(Mine), FChoice(), Hot);
	Row(TEXT("Factory"), Peaks(Base), FChoice(), Dim);
	if (bNos)
	{
		Row(TEXT("On the bottle"), Peaks(Nos), FChoice(), Amber);
	}
}

void SQmlUI::Dealer()
{
	Note(FString(TEXT("Slick Vinny: \"")) + Pitch[Quote % UE_ARRAY_COUNT(Pitch)] + TEXT("\""), TEXT("#ffcf40"));
	TArray<FChoice> Lots;
	for (const QML::BrandDef& B : QML::Brands)
	{
		const std::string Id = B.id;
		Lots.Add({ Str(std::string(B.n)), Lot == Id, true, [this, Id]() { Lot = Id; } });
	}
	Options(Lots, 236.f, 58.f);
	for (const QML::BrandDef& B : QML::Brands)
	{
		if (Lot == B.id)
		{
			Head(Str(std::string(B.n)), Str(std::string(B.hex)), Str(std::string(B.line)));
		}
	}
	for (int32 i = 0; i < static_cast<int32>(QML::Cars.size()); i++)
	{
		const QML::CarDef& Def = QML::Cars[i];
		if (Def.brand != Lot)
		{
			continue;
		}
		const bool bOwn = K().Owned(i) != nullptr, bOn = K().Car().id == i;
		const FString Why = Str(K().CarLock(i));
		FChoice Buy;
		Buy.Name = bOn ? FString(TEXT("Driving")) : bOwn ? FString(TEXT("Drive")) : !Why.IsEmpty() ? Why : Cash(Def.price);
		Buy.bOn = bOn;
		Buy.bEnabled = !bOn && (bOwn || (Why.IsEmpty() && K().S.cash >= Def.price));
		Buy.Act = [this, i]() { Changed(K().TakeCar(i)); };
		FChoice View;
		View.Name = TEXT("View");
		View.Act = [this, i]()
		{
			QML::CarState Show;
			Show.id = i;
			Show.paint = QML::Paints[i % 8];
			const QML::CarState* Mine = K().Owned(i);
			D->Preview(Mine ? *Mine : Show);
		};
		Row(Tier(Def.tier) + TEXT("   ") + Str(Def.n), FString::Printf(TEXT("%d hp   |   %d kg   |   %s"), Def.hp, QML::RoundInt(Def.kg), *Cash(Def.price)), Buy, TierHex(Def.tier), -1, View);
	}
}

void SQmlUI::Stats()
{
	int32 Races = 0, Wins = 0, Perfect = 0;
	double Metres = 0, Won = 0, Fixes = 0;
	for (const QML::CarState& C : K().S.own)
	{
		Races += C.races;
		Wins += C.wins;
		Perfect += C.shifts;
		Metres += C.meters;
		Won += C.earned;
		Fixes += C.repairs;
	}
	Row(TEXT("Career"), FString::Printf(TEXT("Races %d   |   Wins %d   |   %s miles\nPerfect shifts %d   |   Winnings %s   |   Repairs %s"), Races, Wins, *Str(Metres / 1609.344, 2), Perfect, *Cash(Won), *Cash(Fixes)), FChoice());
	for (const QML::CarState& C : K().S.own)
	{
		Row(Str(QML::Cars[C.id].n), FString::Printf(TEXT("Races %d   |   Wins %d   |   %s miles   |   Best %s\nPerfect shifts %d   |   Overheats %d   |   Winnings %s"), C.races, C.wins, *Str(C.meters / 1609.344, 2), C.best > 0 ? *(Str(C.best, 2) + TEXT("s")) : TEXT("none yet"), C.shifts, C.overheats, *Cash(C.earned)), FChoice());
	}
}

void SQmlUI::Settings()
{
	const QML::Graphics& G = K().S.gfx;
	const auto Pick = [this](const FString& Title, const FString& Hint, int32 Now, int QML::Graphics::* Field, std::initializer_list<const TCHAR*> Names)
	{
		Head(Title, Cyan, Hint);
		TArray<FChoice> List;
		for (const TCHAR* Name : Names)
		{
			const int32 i = List.Num();
			List.Add({ FString(Name), Now == i, true, [this, Field, i]() { K().S.gfx.*Field = i; Changed(false); } });
		}
		Options(List, 154.f, 54.f);
	};

	Head(TEXT("Graphics preset"), Cyan, TEXT("Slow computer? Start with Low, then turn things up one at a time."));
	TArray<FChoice> Presets;
	for (const TCHAR* Name : { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Ultra") })
	{
		const int32 i = Presets.Num();
		Presets.Add({ FString(Name), G == QML::GraphicsPreset(i, G), true, [this, i]() { K().S.gfx = QML::GraphicsPreset(i, K().S.gfx); Changed(false); } });
	}
	Options(Presets, 236.f, 60.f);
	Row(TEXT("Frame rate counter"), TEXT("Shows frames per second in the corner, so you can see what each setting does."), { G.fps ? TEXT("On") : TEXT("Off"), G.fps, true, [this]() { K().S.gfx.fps = !K().S.gfx.fps; Changed(false); } });

	Pick(TEXT("Render resolution"), TEXT("Lower is much faster. The upscaler below fills the detail back in."), G.scale, &QML::Graphics::scale, { TEXT("Auto"), TEXT("Native\n100%"), TEXT("Quality\n67%"), TEXT("Balanced\n58%"), TEXT("Performance\n50%"), TEXT("Ultra perf.\n33%") });

	const bool bInstalled = QmlGraphics::DlssInstalled(), bWorks = QmlGraphics::DlssWorks();
	Head(TEXT("Upscaler"), Cyan, TEXT("Rebuilds a sharp picture from the render resolution."));
	const auto Use = [this](int32 i) { return [this, i]() { K().S.gfx.upscaler = i; Changed(false); }; };
	const bool bDlss = G.upscaler == 2 && bWorks;
	TArray<FChoice> Upscalers;
	Upscalers.Add({ TEXT("Basic\nfastest"), G.upscaler == 1, true, Use(1) });
	Upscalers.Add({ TEXT("TSR\nany card"), G.upscaler != 1 && !bDlss, true, Use(0) });
	Upscalers.Add({ TEXT("NVIDIA DLSS\nRTX cards"), bDlss, bWorks, Use(2) });
	Options(Upscalers, 236.f, 60.f);
	if (!bInstalled)
	{
#if WITH_EDITOR
		Note(TEXT("DLSS plugin not found. Put NVIDIA's DLSS and StreamlineNGXCommon folders in the project's Saved\\Plugins folder and restart Unreal. This button then lights up."));
#else
		Note(TEXT("This version of the game came without NVIDIA DLSS."));
#endif
	}
	else if (!bWorks)
	{
		Note(TEXT("The DLSS plugin is installed, but it says this graphics card or driver can't use it."), Amber);
	}

	Pick(TEXT("Lighting"), TEXT("Low turns off bounced light and dims far street lights."), G.light, &QML::Graphics::light, { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Ultra") });
	Pick(TEXT("Shadows"), TEXT("Some leaves out the sun's shadows. Ultra is the sharpest and gives more street lights shadows, but needs a strong graphics card."), G.shadow, &QML::Graphics::shadow, { TEXT("Off"), TEXT("Some"), TEXT("High"), TEXT("Ultra") });
	Pick(TEXT("Effects"), TEXT("Tire smoke, dust, engine smoke and sparks. Higher makes more of it, and it hangs around longer."), G.smoke, &QML::Graphics::smoke, { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Ultra") });
	Pick(TEXT("Draw distance"), TEXT("How far away trees, parked cars, traffic and people are drawn in the open world. Buildings and roads always are."), G.reach, &QML::Graphics::reach, { TEXT("Near"), TEXT("Medium"), TEXT("Far"), TEXT("Everything") });
	Pick(TEXT("Light effects"), TEXT("Sun rays, lamp beams in the haze and glow."), G.effects, &QML::Graphics::effects, { TEXT("Low"), TEXT("Full") });
	Pick(TEXT("Crowd"), TEXT("Fewer dancers helps an older processor."), G.crowd, &QML::Graphics::crowd, { TEXT("None"), TEXT("Half"), TEXT("Full") });
	Pick(TEXT("Camera shake"), TEXT("How much speed, nitrous and crashes rattle the view."), G.shake, &QML::Graphics::shake, { TEXT("Off"), TEXT("Light"), TEXT("Full") });
	Pick(TEXT("Motion blur"), TEXT("Smears the picture at speed. Off is sharpest."), G.blur, &QML::Graphics::blur, { TEXT("Off"), TEXT("Light"), TEXT("Full") });
	Pick(TEXT("Frame rate limit"), TEXT("A limit keeps laptops cooler and quieter."), G.cap, &QML::Graphics::cap, { TEXT("None"), TEXT("30"), TEXT("60"), TEXT("120") });
	Row(TEXT("V-Sync"), TEXT("Stops the picture tearing. Leave it off if steering feels slow to respond."), { G.vsync ? TEXT("On") : TEXT("Off"), G.vsync, true, [this]() { K().S.gfx.vsync = !K().S.gfx.vsync; Changed(false); } });

	const int32 Bright = K().S.bright;
	Row(TEXT("Brightness"), FString(TEXT("Now ")) + (Bright > 0 ? TEXT("+") : TEXT("")) + FString::FromInt(Bright) + TEXT(". Use this if the picture is too dark or too bright."), { TEXT("Brighter"), false, Bright < 8, [this]() { K().S.bright++; Changed(false); } }, Ink, -1, { TEXT("Darker"), false, Bright > -8, [this]() { K().S.bright--; Changed(false); } });
}

void SQmlUI::GameSettings()
{
#if !WITH_EDITOR
	Row(TEXT("Quit"), TEXT("Your career is already saved. Alt+Enter switches between full screen and a window."), Choose(TEXT("Quit game"), true, []() { FPlatformMisc::RequestExit(false); }));
#endif
	Row(TEXT("On-screen controls"), TEXT("Pedals, shifter, nitrous button and steering wheel. Turn them off if you use the keyboard, or move them where you like."), { K().S.buttons ? TEXT("On") : TEXT("Off"), K().S.buttons, true, [this]() { K().S.buttons = !K().S.buttons; Changed(false); } }, Ink, -1, { TEXT("Move"), false, K().S.buttons, [this]() { bArrange = true; } });
	Row(TEXT("Visible car damage"), TEXT("Crashes bend panels, break lights and tear off doors, hoods and wheels. It all stays that way until you repair the car."), { K().S.dents ? TEXT("On") : TEXT("Off"), K().S.dents, true, [this]() { K().S.dents = !K().S.dents; Changed(true); } });
	Row(TEXT("Burnouts"), TEXT("Heat the tires before each drag race for extra grip and XP."), { K().S.burnout ? TEXT("On") : TEXT("Off"), K().S.burnout, true, [this]() { K().S.burnout = !K().S.burnout; Changed(false); } });
	{
		const QmlUpdate::FState& U = QmlUpdate::Get();
		Row(FString(TEXT("Updates")) + (U.Mine.IsEmpty() ? FString() : FString(TEXT("   |   version ")) + U.Mine), U.bBusy ? FString(TEXT("Checking...")) : U.Says.IsEmpty() ? FString(TEXT("Looks for a new version when the game starts.")) : U.Says,
			{ K().S.updates ? TEXT("At start: On") : TEXT("At start: Off"), K().S.updates, true, [this]() { K().S.updates = !K().S.updates; Changed(false); } }, Ink, -1,
			U.Next.IsEmpty() ? FChoice{ TEXT("Check now"), false, !U.bBusy, []() { QmlUpdate::Check(); } } : FChoice{ TEXT("Install"), false, !U.bStarted, [this]() { D->wantSave = true; QmlUpdate::Install(); } });
	}
	Head(TEXT("Difficulty"), Cyan, FString(UTF8_TO_TCHAR(K().Level_().note)));
	TArray<FChoice> Hardness;
	for (int32 i = 0; i < 3; i++)
	{
		Hardness.Add({ FString(UTF8_TO_TCHAR(QML::Difficulties[i].name)), K().S.difficulty == i, true, [this, i]() { K().S.difficulty = i; Changed(false); } });
	}
	Options(Hardness, 154.f, 54.f);
	Head(TEXT("Steering"), Cyan, TEXT("How fast the wheel turns."));
	TArray<FChoice> Feels;
	for (const TCHAR* Name : { TEXT("Smooth"), TEXT("Normal"), TEXT("Quick") })
	{
		const int32 i = Feels.Num();
		Feels.Add({ FString(Name), K().S.steer == i, true, [this, i]() { K().S.steer = i; Changed(false); } });
	}
	Options(Feels, 154.f, 54.f);
	Row(TEXT("Start over"), TEXT("Erases every car, all cash, your home, family and all progress."), { bResetArmed ? TEXT("Tap again\nto erase") : TEXT("Start over"), false, true, [this]()
	{
		if (!bResetArmed)
		{
			bResetArmed = true;
			return;
		}
		bResetArmed = false;
		K().Restart();
		Tab = TEXT("Racing");
		Changed(true);
	} });
}

/* ---- race ---- */
TSharedRef<SWidget> SQmlUI::Intro()
{
	const auto You = [this]() { return D->introCar == 0; };
	return SNew(SButton)
		.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
		.IsFocusable(false)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Bottom)
		.ContentPadding(FMargin(64.f, 48.f))
		.OnClicked_Lambda([this]() { D->SkipIntro(); return FReply::Handled(); })
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ Text(D->street ? Str(QML::Circuits[D->street->circuit].n).ToUpper() + (QML::Circuits[D->street->circuit].meet == QML::Meet::Show ? FString(TEXT(", SPONSOR RACE")) : FString(TEXT(", UNDERGROUND"))) : D->race ? (D->race->wager.label.empty() ? TEXT("TIER ") + Tier(D->race->tier) + TEXT(" LADDER RACE") : Str(D->race->wager.label).ToUpper()) : FString(), 24, Amber, true) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)[ Text(FString::Printf(TEXT("Day %d,  "), K().S.life.day) + Str(QML::ClockText(K().Hour())), 18, Ink) ]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Black", 52))
				.Text_Lambda([this, You]() { return FText::FromString(You() || !D->Racing() ? FString(TEXT("YOU")) : Str(D->street ? D->street->r[D->introCar].name : D->race->rival).ToUpper()); })
				.ColorAndOpacity_Lambda([You]() { return FSlateColor(Colour(You() ? Good : Bad)); })
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 26))
				.Text_Lambda([this, You]()
				{
					if (D->street)
					{
						const QML::Racer& Q = D->street->r[D->introCar];
						return FText::FromString(Str(QML::Cars[Q.car].n) + FString::Printf(TEXT("   |   top speed %d mph"), QML::RoundInt(Q.h.vmax * .4)));
					}
					if (!D->race)
					{
						return FText::GetEmpty();
					}
					const QML::RaceSim& R = *D->race;
					return FText::FromString(Str(QML::Cars[You() ? R.car->id : R.rivalCar].n) + FString::Printf(TEXT("   |   %d hp"), (You() ? R.me : R.them).s.hp));
				})
				.ColorAndOpacity(FLinearColor::White)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)[ Text(TEXT("Tap or press ") + KeyName(QML::KeySkip) + TEXT(" to skip"), 17, Dim) ]
		];
}

TSharedRef<SWidget> SQmlUI::RaceHud()
{
	const auto Live = [this](TFunction<FString(const QML::RaceSim&)> F) { return [this, F]() { return D->race ? FText::FromString(F(*D->race)) : FText::GetEmpty(); }; };
	const auto Frac = [this](bool bMe) { return [this, bMe]() { return D->race ? static_cast<float>((bMe ? D->race->me.x : D->race->them.x) / D->race->me.finish) : 0.f; }; };
	const FString Rival = D->race ? Str(D->race->rival) : FString();
	const auto Big = [](int32 Size) { return FCoreStyle::GetDefaultFontStyle("Black", Size); };
	return SNew(SOverlay)
		// progress down the strip, and who is who
		+ SOverlay::Slot().VAlign(VAlign_Top).Padding(36.f, 24.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ Gauge(Rival, Frac(false), []() { return Colour(Bad); }) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f)[ Gauge(TEXT("You"), Frac(true), []() { return Colour(Good); }) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 8.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 10.f, 0.f)[ SNew(SBox).WidthOverride(144.f).HeightOverride(56.f)[ Button(TEXT("Camera"), [this]() { D->NextView(); }, false, true, 15) ] ]
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(144.f).HeightOverride(56.f)[ Button(TEXT("Forfeit"), [this]() { D->Forfeit(); }, false, true, 15) ] ]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 150.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Font(Big(110))
			.ShadowOffset(FVector2D(4.0, 4.0))
			.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, .8f))
			.ColorAndOpacity_Lambda([this]() { return FSlateColor(Colour(D->race && !D->race->dnf.empty() ? Bad : D->race && D->race->clock > 0 ? Good : Amber)); })
			.Text_Lambda(Live([](const QML::RaceSim& R) { return !R.dnf.empty() ? FString(TEXT("DNF")) : R.Warming() || R.Staging() ? FString() : R.clock < -2.4 ? FString(TEXT("REV IT")) : R.clock <= 0 ? FString::FromInt(FMath::CeilToInt(static_cast<float>(-R.clock / .8))) : R.clock < .8 ? FString(TEXT("GO!")) : FString(); }))
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(36.f, 104.f, 0.f, 0.f)[ Feed() ]
		// burnout
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 164.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ SNew(STextBlock).Font(Big(44)).ShadowOffset(FVector2D(3.0, 3.0)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, .8f)).ColorAndOpacity(Colour(Amber)).Text_Lambda(Live([](const QML::RaceSim& R) { if (R.Staging())
				{
					const bool bClock = R.stage.me != (R.stage.them || R.stage.noShow);
					return !R.dnf.empty() ? FString() : bClock ? FString::Printf(TEXT("STAGE   %.1f"), R.stage.left) : FString(TEXT("STAGE YOUR CAR"));
				}
				return R.Warming() ? FString::Printf(TEXT("BURNOUT   %dF"), QML::RoundInt(80 + 200 * R.tire)) : FString(); })) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f)[ SNew(SBox).WidthOverride(560.f).HeightOverride(64.f)[ SNew(STireHeat).Director(D) ] ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 18)).ShadowOffset(FVector2D(2.0, 2.0)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, .9f)).ColorAndOpacity(FLinearColor::White).Text_Lambda(Live([Hint = TEXT("Hold GAS (") + KeyName(QML::KeyGas) + TEXT(") to heat the tires. Let go in the green.   ") + KeyName(QML::KeySkip) + TEXT(" skips")](const QML::RaceSim& R)
				{
					if (!R.Staging() || !R.dnf.empty()) { return R.burn > 0 ? Hint : FString(); }
					const FString Other = R.stage.noShow ? TEXT("Rival: out") : R.stage.them ? TEXT("Rival: staged") : TEXT("Rival: rolling up");
					if (R.stage.me) { return TEXT("You: staged   |   ") + Other; }
					return FString::Printf(TEXT("Tap GAS to creep up, let go on the line.   %s   |   "), R.stage.back ? TEXT("Backing up") : R.me.x > QML::RaceSim::StageLo ? TEXT("ON THE LINE: LET GO") : *FString::Printf(TEXT("%.1f m to go"), -R.me.x)) + Other;
				})) ]
		]
		+ SOverlay::Slot()[ K().S.buttons ? Pads(false, false) : TSharedRef<SWidget>(SNew(SOverlay)) ]
		// dials
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 22.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				Tacho()
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(180.f)[ Gauge(TEXT("Engine temp"), [this]() { return D->race ? static_cast<float>((D->race->temp - 80) / 55) : 0.f; }, [this]() { const double T = D->race ? D->race->temp : 0; return Colour(T >= 115 ? Bad : T > 100 ? Amber : Good); }) ] ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(100.f).HAlign(HAlign_Center)[ SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 17)).ColorAndOpacity(FLinearColor::White).Text_Lambda(Live([](const QML::RaceSim& R) { return Str(FMath::Max(0.0, R.me.done > 0 ? R.me.done : R.clock), 2) + TEXT("s"); })) ] ]
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(180.f)[ Gauge(TEXT("Nitrous"), [this]() { return D->race && D->race->me.s.nitro > 0 ? static_cast<float>(D->race->me.nos / D->race->me.s.nitro) : 0.f; }, []() { return Colour(Cyan); }) ] ]
			]
		];
}

TSharedRef<SWidget> SQmlUI::StreetHud()
{
	const auto Live = [this](TFunction<FString(const QML::CircuitSim&)> F) { return [this, F]() { return D->street ? FText::FromString(F(*D->street)) : FText::GetEmpty(); }; };
	const auto Big = [](int32 Size) { return FCoreStyle::GetDefaultFontStyle("Black", Size); };
	const auto Words = [&](int32 Size, const FString& Hex, TFunction<FString(const QML::CircuitSim&)> F) { return SNew(STextBlock).Font(Big(Size)).ShadowOffset(FVector2D(3.0, 3.0)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, .8f)).ColorAndOpacity(Colour(Hex)).Text_Lambda(Live(F)); };
	const auto Health = [this](int32 Who) { return [this, Who]() { return D->street ? static_cast<float>(D->street->r[Who].hp / 100) : 0.f; }; };
	const auto HealthColour = [this](int32 Who) { return [this, Who]() { const double Hp = D->street ? D->street->r[Who].hp : 0; return Colour(Hp < 30 ? Bad : Hp < 60 ? Amber : Good); }; };

	TSharedRef<SVerticalBox> Left = SNew(SVerticalBox);
	Left->AddSlot().AutoHeight()[ Words(54, Ink, [](const QML::CircuitSim& S)
	{
		const std::array<int, QML::Grid> Order = S.Standing();
		const TCHAR* const Nth[] = { TEXT("1st"), TEXT("2nd"), TEXT("3rd"), TEXT("4th") };
		return FString(Nth[std::find(Order.begin(), Order.end(), 0) - Order.begin()]);
	}) ];
	Left->AddSlot().AutoHeight()[ Words(26, Cyan, [](const QML::CircuitSim& S)
	{
		if (S.meet == QML::Meet::Takedown)
		{
			int32 Running = 0;
			for (int32 i = 1; i < QML::Grid; i++) { Running += S.r[i].wrecked ? 0 : 1; }
			const int32 Left_ = FMath::Max(0, FMath::CeilToInt(static_cast<float>(QML::TakedownTime - S.time)));
			return FString::Printf(TEXT("%d:%02d LEFT   %d TO WRECK"), Left_ / 60, Left_ % 60, Running);
		}
		return FString::Printf(TEXT("LAP %d of %d"), S.Lap(), S.laps);
	}) ];
	Left->AddSlot().AutoHeight()[ Words(18, Amber, [](const QML::CircuitSim& S) { return S.meet == QML::Meet::Elimination && S.time > 0 ? FString(TEXT("LAST ONE ROUND EACH LAP IS OUT")) : FString(); }) ];
	Left->AddSlot().AutoHeight()[ Words(20, Ink, [](const QML::CircuitSim& S) { return Str(S.time, 1) + TEXT("s"); }) ];
	for (int32 i = 1; i < QML::Grid; i++)
	{
		const FString Name = D->street ? Str(D->street->r[i].name) : FString();
		Left->AddSlot().AutoHeight().Padding(0.f, i == 1 ? 16.f : 6.f, 0.f, 0.f)[ SNew(SBox).WidthOverride(280.f)[ Gauge(Name, Health(i), HealthColour(i)) ] ];
	}
	Left->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[ Words(18, Good, [](const QML::CircuitSim& S) { return S.takedowns ? FString::Printf(TEXT("WRECKED BY YOU: %d"), S.takedowns) : FString(); }) ];

	Left->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[ Feed() ];

	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(36.f, 20.f)[ Left ]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(36.f, 24.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ SNew(SBox).WidthOverride(300.f).HeightOverride(200.f)[ SNew(STrackMap).Director(D) ] ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(144.f).HeightOverride(56.f)[ Button(TEXT("Camera"), [this]() { D->NextView(); }, false, true, 15) ] ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(12.f, 0.f, 0.f, 0.f)[ SNew(SBox).WidthOverride(144.f).HeightOverride(56.f)[ Button(TEXT("Forfeit"), [this]() { D->Forfeit(); }, false, true, 15) ] ]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 90.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Font(Big(96))
			.ShadowOffset(FVector2D(4.0, 4.0))
			.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, .8f))
			.ColorAndOpacity_Lambda([this]() { return FSlateColor(Colour(!D->street || D->street->clock < 0 ? Amber : D->street->time < 1 ? Good : Bad)); })
			.Text_Lambda(Live([](const QML::CircuitSim& S) { return S.clock < 0 ? FString::FromInt(FMath::CeilToInt(static_cast<float>(-S.clock))) : S.time < 1 ? FString(TEXT("GO!")) : S.r[0].wrecked ? FString(S.r[0].cut ? TEXT("OUT") : TEXT("DNF")) : S.WrongWay() ? FString(TEXT("WRONG WAY")) : FString(); }))
		]
		+ SOverlay::Slot()[ K().S.buttons ? Pads(true, false) : TSharedRef<SWidget>(SNew(SOverlay)) ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 24.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Tacho() ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(170.f)[ Gauge(TEXT("Your car"), Health(0), HealthColour(0)) ] ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f, 0.f, 0.f)[ SNew(SBox).WidthOverride(170.f)[ Gauge(TEXT("Engine temp"), [this]() { return D->street ? static_cast<float>((D->street->temp - 80) / 55) : 0.f; }, [this]() { const double Heat = D->street ? D->street->temp : 0; return Colour(Heat >= 115 ? Bad : Heat > 105 ? Amber : Good); }) ] ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f, 0.f, 0.f)[ SNew(SBox).WidthOverride(170.f)[ Gauge(TEXT("Nitrous"), [this]() { return D->street && D->street->r[0].h.nitro > 0 ? static_cast<float>(D->street->r[0].nos / D->street->r[0].h.nitro) : 0.f; }, []() { return Colour(Cyan); }) ] ]
			]
		];
}

TSharedRef<SWidget> SQmlUI::Result()
{
	const QML::RaceResult& R = D->result;
	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 40.f)
		[
			SNew(SBox).WidthOverride(1000.f)
			[
				Panel(Night, .9f, FMargin(40.f, 24.f), SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Text(Str(R.title), 46, R.win ? Good : Bad, true) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f)[ Text(Str(R.text), 18, Ink, false, ETextJustify::Center, true) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f, 0.f, 0.f)[ SNew(SBox).WidthOverride(320.f).HeightOverride(76.f)[ Button(TEXT("Continue"), [this]() { D->Menu(); }, true, true, 22) ] ])
			]
		];
}
