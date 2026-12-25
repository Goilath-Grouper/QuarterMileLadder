// The menu pages about life around the racing: wagers, tournaments, dealers, town, work, home and people.
#include "SQmlUI.h"

#include "QmlKit.h"

#include <algorithm>
#include <sstream>

#include "Rendering/DrawElements.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace QmlKit;

namespace
{
	FString CarName(int32 Id) { return Str(QML::Cars[Id].n); }
	FString Hours(double H) { return Str(H, QML::RoundInt(H * 10) % 10 == 0 ? 0 : 1) + (H == 1 ? TEXT(" hour") : TEXT(" hours")); }
	FString Percent(double Share) { return FString::FromInt(QML::RoundInt(Share * 100)) + TEXT("%"); }

	// Paints whatever the shift's game asks for and hands it the pointer.
	class SQmlDuty : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SQmlDuty) : _Duty(nullptr) {}
			SLATE_ARGUMENT(QML::Duty*, Duty)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs) { Duty = InArgs._Duty; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1200.0, 552.0); }
		virtual bool ComputeVolatility() const override { return true; }
		virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			const FVector2f P = Where(Geometry, Event);
			if (Duty) { Duty->Down(P.X, P.Y); }
			return FReply::Handled().CaptureMouse(SharedThis(this));
		}
		virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			const FVector2f P = Where(Geometry, Event);
			if (Duty) { Duty->Point(P.X, P.Y); }
			return FReply::Handled();
		}
		virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			if (Duty) { Duty->Up(); }
			return FReply::Handled().ReleaseMouseCapture();
		}
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const override
		{
			if (!Duty)
			{
				return Layer;
			}
			static const FSlateRoundedBoxBrush Square(FLinearColor::White, 9.f);
			static const FSlateRoundedBoxBrush Pill(FLinearColor::White);
			const float S = Scale(Geometry);
			std::vector<QML::Duty::Mark> Marks;
			Duty->Draw(Marks);
			for (const QML::Duty::Mark& M : Marks)
			{
				const FLinearColor C = Colour(Str(M.hex), M.alpha);
				if (M.type != QML::Duty::Mark::Words)
				{
					// nothing may stick out of the playing area
					const float X0 = FMath::Clamp(M.x, 0.f, QML::Duty::Wide), Y0 = FMath::Clamp(M.y, 0.f, QML::Duty::Tall), X1 = FMath::Clamp(M.x + M.w, 0.f, QML::Duty::Wide), Y1 = FMath::Clamp(M.y + M.h, 0.f, QML::Duty::Tall);
					if (X1 - X0 > .5f && Y1 - Y0 > .5f)
					{
						FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(FVector2f((X1 - X0) * S, (Y1 - Y0) * S), FSlateLayoutTransform(FVector2f(X0 * S, Y0 * S))), M.type == QML::Duty::Mark::Round ? &Pill : &Square, ESlateDrawEffect::None, C);
					}
				}
				else if (M.y > 8.f && M.y < QML::Duty::Tall - 8.f)
				{
					const FString Words = Str(M.text);
					const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", FMath::Max(8, QML::RoundInt(M.size * S * .82f)));
					const auto Size = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Words, Font);
					const float W = static_cast<float>(Size.X), H = static_cast<float>(Size.Y);
					FSlateDrawElement::MakeText(Out, Layer, Geometry.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(FVector2f(M.x * S - W * .5f, M.y * S - H * .5f))), Words, Font, ESlateDrawEffect::None, C);
				}
				Layer++;
			}
			return Layer;
		}

	private:
		static float Scale(const FGeometry& Geometry) { return FMath::Max(.01f, static_cast<float>(Geometry.GetLocalSize().X) / QML::Duty::Wide); }
		static FVector2f Where(const FGeometry& Geometry, const FPointerEvent& Event)
		{
			const auto P = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
			const float S = Scale(Geometry);
			return FVector2f(static_cast<float>(P.X) / S, static_cast<float>(P.Y) / S);
		}
		QML::Duty* Duty = nullptr;
	};

	// The lock being picked: one bar for each pin, with the green zone to stop in.
	class SLockView : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SLockView) : _Lock(nullptr) {}
			SLATE_ARGUMENT(const QML::Lock*, Lock)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs) { Lock = InArgs._Lock; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(880.0, 390.0); }
		virtual bool ComputeVolatility() const override { return true; }
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const override
		{
			if (!Lock)
			{
				return Layer;
			}
			const auto Bar = [&](float Y, double From, double To, const FLinearColor& C, float Width) { FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), TArray<FVector2f>({ FVector2f(20.f + 840.f * static_cast<float>(From), Y), FVector2f(20.f + 840.f * static_cast<float>(To), Y) }), ESlateDrawEffect::None, C, true, Width); };
			for (int32 i = 0; i < static_cast<int32>(Lock->pins.size()); i++)
			{
				const QML::Lock::Pin& P = Lock->pins[i];
				const float Y = 34.f + 64.f * static_cast<float>(i);
				const bool bDone = i < Lock->done, bNow = i == Lock->done;
				Bar(Y, 0, 1, Colour(bNow ? TEXT("#2c2450") : TEXT("#171030")), 46.f);
				Layer++;
				Bar(Y, P.zone, P.zone + P.wide, Colour(TEXT("#3ddc84"), bNow ? .85f : bDone ? .5f : .15f), 46.f);
				Layer++;
				if (bNow || bDone)
				{
					Bar(Y, P.x - .006, P.x + .006, bDone ? Colour(TEXT("#3ddc84")) : FLinearColor::White, 56.f);
				}
				Layer++;
			}
			return Layer;
		}

	private:
		const QML::Lock* Lock = nullptr;
	};
}

/* ---- small helpers ---- */
SQmlUI::FChoice SQmlUI::Choose(const FString& Name, bool bEnabled, FAct Act, bool bOn) const
{
	FChoice C;
	C.Name = Name;
	C.bOn = bOn;
	C.bEnabled = bEnabled;
	C.Act = Act;
	return C;
}

// asks for a second tap before anything that cannot be undone
SQmlUI::FChoice SQmlUI::Sure(const FString& Key, FChoice C)
{
	if (C.bEnabled && Armed == Key)
	{
		C.Name = TEXT("Tap again\nto confirm");
	}
	else if (C.bEnabled)
	{
		C.Act = [this, Key]() { Armed = Key; };
	}
	return C;
}

void SQmlUI::Did(bool bCar)
{
	Changed(bCar);
}

TSharedRef<SWidget> SQmlUI::Vitals()
{
	TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
	bool bFirst = true;
	const auto One = [&](const TCHAR* Name, TFunction<double()> Value)
	{
		Line->AddSlot().FillWidth(1.f).Padding(bFirst ? 0.f : 8.f, 0.f, 0.f, 0.f)
		[
			Gauge(FString(Name) + TEXT(" ") + FString::FromInt(QML::RoundInt(Value())), [Value]() { return static_cast<float>(Value() / 100); }, [Value]() { const double V = Value(); return Colour(V < 25 ? TEXT("#c93048") : V < 50 ? TEXT("#b57a12") : TEXT("#2a9d60")); })
		];
		bFirst = false;
	};
	One(TEXT("Health"), [this]() { return K().S.life.hp; });
	One(TEXT("Food"), [this]() { return K().S.life.food; });
	One(TEXT("Water"), [this]() { return K().S.life.water; });
	One(TEXT("Mood"), [this]() { return K().S.life.mood; });
	return Line;
}

TSharedRef<SWidget> SQmlUI::DayBar()
{
	const FString Left = K().HoursLeft() > 0 ? Hours(QML::RoundInt(K().HoursLeft() * 10) / 10.0) + TEXT(" left") : FString(TEXT("time for bed"));
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Text(FString::Printf(TEXT("Day %d,  "), K().S.life.day) + Str(QML::ClockText(K().Hour())) + TEXT("   |   ") + Left, 15, Ink, true) ]
		+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(132.f).HeightOverride(42.f)[ Button(TEXT("Go to bed"), [this]() { K().EndDay(); Did(false); }, false, true, 13, K().HoursLeft() < 1 ? FString(TEXT("#a3147f")) : FString()) ] ];
}

void SQmlUI::Notice()
{
	if (K().notice.empty())
	{
		return;
	}
	Row(Str(K().notice), FString(), FChoice(), TEXT("#ffd98a"), -1, Choose(TEXT("OK"), true, [this]() { K().notice.clear(); }));
}

// a newer version is out: offered at the top of every page until it is installed or put off
void SQmlUI::UpdateBar()
{
#if WITH_EDITOR
	const TCHAR* const Promise = TEXT("\nUnreal closes, the game is rebuilt and opens again. Your career is kept.");
#else
	const TCHAR* const Promise = TEXT("\nThe game closes for the update and opens again. Your career is kept.");
#endif
	QmlUpdate::FState& U = QmlUpdate::Get();
	if (U.bStarted)
	{
		Row(TEXT("Updating"), U.Says, FChoice(), Cyan);
	}
	else if (!U.Next.IsEmpty() && !U.bLater)
	{
		Row(TEXT("Version ") + U.Next + TEXT(" is out"), U.Notes + Promise, Choose(TEXT("Update"), true, [this]() { D->wantSave = true; QmlUpdate::Install(); }, true), Cyan, -1, Choose(TEXT("Later"), true, []() { QmlUpdate::Get().bLater = true; QmlUpdate::Get().Changes++; }));
	}
}

// Starts a drag race if the day, the driver and the car are up to it.
void SQmlUI::StartLadder(int32 Tier_, int32 i)
{
	const bool bSeries = K().SeriesOn() && Tier_ == K().S.bossTier && i == QML::LadderRaces - 1;
	if (bSeries)
	{
		K().S.car = K().S.bossCar;
	}
	if ((!bSeries && K().CupLock()) || !K().MayRace(QML::RaceHours[Tier_] * QML::Distances[K().RaceDist()].hours, K().Car()))
	{
		return;
	}
	K().notice.clear();
	D->StartRace(Tier_, i);
}

/* ---- racing ---- */
void SQmlUI::Wagers()
{
	Note(TEXT("Bet cash against the local sharks, or race for pink slips. If you lose more than you have, their crew comes for you or your car."));
	Condition();
	DistancePick();
	Head(TEXT("Track"), Cyan, FString(UTF8_TO_TCHAR(QML::Venues[K().S.venue].note)));
	TArray<FChoice> Tracks;
	for (int32 i = 0; i < 4; i++)
	{
		Tracks.Add({ FString(UTF8_TO_TCHAR(QML::Venues[i].name)), K().S.venue == i, true, [this, i]() { K().S.venue = i; Changed(false); } });
	}
	Options(Tracks, 236.f, 54.f);
	const auto Start = [this](bool bReady, const QML::Wager& W) { if (bReady) { K().notice.clear(); D->StartRace(W); } };
	const double Share[] = { .5, 1, 2, 4 };
	for (int32 T = 0; T < 5; T++)
	{
		if (!K().TierFree(T))
		{
			continue;
		}
		Head(TEXT("Class ") + Tier(T), TierHex(T), FString(TEXT("Against ")) + Str(std::string(QML::Sharks[T])) + TEXT(", ") + Hours(QML::RaceHours[T]));
		TArray<FChoice> Bets;
		for (int32 i = 0; i < 4; i++)
		{
			const double Stake = QML::Prize(T, 0) * Share[i] * QML::Venues[K().S.venue].purse * QML::Distances[K().S.dist].purse;
			const bool bShort = K().S.cash < Stake;
			FChoice C = Choose(Cash(Stake) + (bShort ? TEXT("\nyou can't cover it") : TEXT("\ncash bet")), true, [this, T, i, Start]() { QML::Wager W; const bool bOk = K().Bet(T, i, W); Start(bOk, W); });
			Bets.Add(bShort ? Sure(FString::Printf(TEXT("bet%d-%d"), T, i), C) : C);
		}
		Options(Bets, 236.f, 72.f);
	}
	Head(TEXT("Pink slips"), Hot, TEXT("Winner takes the other car"));
	if (K().S.own.size() < 2)
	{
		Note(TEXT("You need a second car before anyone will race you for pink slips."));
		return;
	}
	bool bAny = false;
	for (int32 T = 0; T < 5; T++)
	{
		if (!K().TierFree(T))
		{
			continue;
		}
		for (const int Car : K().PinkCars(T))
		{
			bAny = true;
			Row(Tier(T) + TEXT("   ") + CarName(Car), FString(TEXT("Your ")) + CarName(K().Car().id) + TEXT(" against theirs."), Sure(TEXT("pink") + FString::FromInt(Car), Choose(TEXT("Race for\npink slips"), true, [this, T, Car, Start]() { QML::Wager W; const bool bOk = K().BetPink(T, Car, W); Start(bOk, W); })), TierHex(T), -1, Choose(TEXT("View"), true, [this, Car]() { Look(Car); }));
		}
	}
	if (!bAny)
	{
		Note(TEXT("Nobody around has a car you don't already own."));
	}
}

void SQmlUI::Look(int32 Car)
{
	QML::CarState Show;
	Show.id = Car;
	Show.paint = QML::Paints[Car % 8];
	const QML::CarState* Mine = K().Owned(Car);
	D->Preview(Mine ? *Mine : Show);
}

void SQmlUI::Tournaments()
{
	const QML::Cup& C = K().S.life.cup;
	if (!C.on)
	{
		Note(TEXT("Eight drivers, three rounds, one winner. Once you enter you are locked in with the car you are driving until you win, lose or drop out."));
		Condition();
		for (int32 T = 0; T < 5; T++)
		{
			if (!K().TierFree(T))
			{
				continue;
			}
			const int32 Fee = K().CupFee(T), Car = K().CupCar(T);
			const bool bPay = K().S.cash >= Fee;
			Head(TEXT("Class ") + Tier(T), TierHex(T), FString(TEXT("Entry ")) + Cash(Fee) + TEXT(", ") + Hours(QML::RaceHours[T]) + TEXT(" a round"));
			Row(TEXT("Cash cup"), TEXT("Winner takes ") + Cash(K().Earn(K().CupCash(T))), Choose(bPay ? TEXT("Enter") : TEXT("Enter\n") + Cash(Fee), bPay, [this, T]() { K().EnterCup(false, T); Did(false); }), Good);
			if (Car >= 0)
			{
				Row(TEXT("Car cup"), TEXT("Winner takes a ") + CarName(Car), Choose(bPay ? TEXT("Enter") : TEXT("Enter\n") + Cash(Fee), bPay, [this, T]() { K().EnterCup(true, T); Did(false); }), Amber, -1, Choose(TEXT("View"), true, [this, Car]() { Look(Car); }));
			}
		}
		return;
	}
	Head(Str(std::string(QML::Rounds[C.round])), TierHex(C.tier), C.car && C.prize >= 0 ? TEXT("Prize: ") + CarName(C.prize) : TEXT("Prize: ") + Cash(K().Earn(K().CupCash(C.tier))));
	Condition();
	for (size_t i = 0; i + 1 < C.names.size(); i += 2)
	{
		const bool bYou = i == 0;
		Row(Str(C.names[i]) + TEXT("   vs   ") + Str(C.names[i + 1]), bYou ? FString(TEXT("Your race")) : FString(), bYou ? Choose(TEXT("Race"), true, [this]()
		{
			QML::Wager W;
			if (K().CupRace(W))
			{
				K().notice.clear();
				D->StartRace(W);
			}
			else
			{
				Did(true);
			}
		}, true) : FChoice(), bYou ? Cyan : Ink);
	}
	Row(TEXT("Drop out"), TEXT("You lose the entry fee and some pride."), Sure(TEXT("drop"), Choose(TEXT("Drop out"), true, [this]() { K().DropCup(); Did(false); })));
}

/* ---- dealers ---- */
void SQmlUI::UsedLot()
{
	const TCHAR* const Lines[] = { TEXT("She only smokes when she's running."), TEXT("That's not rust, that's character."), TEXT("The odometer? Went round once. Maybe twice."), TEXT("Test drive? Sure, if it starts.") };
	Note(FString(TEXT("Honest Earl: \"")) + Lines[Quote % UE_ARRAY_COUNT(Lines)] + TEXT("\""), Amber);
	Note(TEXT("Cheap, tired and sold as seen. High miles cost power for good. The lot changes every day."));
	for (const QML::Career::Junk& J : K().UsedStock())
	{
		const QML::CarDef& Def = QML::Cars[J.car];
		const bool bOwn = K().Owned(J.car) != nullptr;
		const int32 Car = J.car;
		FChoice View = Choose(TEXT("View"), true, [this, J]()
		{
			QML::CarState Show;
			Show.id = J.car;
			Show.paint = "#8a5a3c";
			Show.rim = "#5c606e";
			Show.body = { .4, .2, .4, .3 };
			D->Preview(Show);
		});
		Row(Tier(Def.tier) + TEXT("   ") + Str(Def.n), FString::Printf(TEXT("%d miles   |   %d%% less power\nEngine %d%%   Gearbox %d%%   Tires %d%%"), J.odo, QML::RoundInt(J.tired * 100), 100 - J.engine, 100 - J.trans, 100 - J.tires), Choose(bOwn ? FString(TEXT("Owned")) : Cash(J.price), !bOwn && K().S.cash >= J.price, [this, Car]() { Did(K().BuyUsed(Car)); }), TierHex(Def.tier), -1, View);
	}
}

void SQmlUI::BlackMarket()
{
	Note(TEXT("The Broker: \"No names. No receipts. No refunds.\""), Bad);
	Note(TEXT("Rare cars you can't get anywhere else. Every deal can end in a fine or a cell, and the risk grows each time you buy."));
	for (int32 i = QML::HotCars; i < static_cast<int32>(QML::Cars.size()); i++)
	{
		const QML::CarDef& Def = QML::Cars[i];
		if (Def.brand != "black")
		{
			continue;
		}
		const bool bOwn = K().Owned(i) != nullptr, bOn = K().Car().id == i;
		const bool bLevel = K().Lv() >= Def.lv;
		FChoice Buy = Choose(bOn ? FString(TEXT("Driving")) : bOwn ? FString(TEXT("Drive")) : !bLevel ? FString::Printf(TEXT("Level %d"), Def.lv) : Cash(Def.price), !bOn && (bOwn || (bLevel && K().S.cash >= Def.price)), [this, i, bOwn]() { Did(bOwn ? K().TakeCar(i) : K().BuyHot(i)); }, bOn);
		if (!bOwn)
		{
			Buy = Sure(TEXT("hot") + FString::FromInt(i), Buy);
		}
		Row(Tier(Def.tier) + TEXT("   ") + Str(Def.n), FString::Printf(TEXT("%d hp   |   %d kg   |   "), Def.hp, QML::RoundInt(Def.kg)) + (bOwn ? FString(TEXT("yours")) : TEXT("police risk ") + Percent(K().HotRisk(i))), Buy, TierHex(Def.tier), -1, Choose(TEXT("View"), true, [this, i]() { Look(i); }));
	}
	Head(TEXT("Tools"));
	const bool bLv = K().Lv() >= QML::ClonerLevel;
	Row(TEXT("Key cloner"), TEXT("Opens class A and S cars when you steal. 10% risk of a sting."), Choose(K().S.life.cloner ? FString(TEXT("Owned")) : !bLv ? FString::Printf(TEXT("Level %d"), QML::ClonerLevel) : Cash(QML::ClonerCost), !K().S.life.cloner && bLv && K().S.cash >= QML::ClonerCost, [this]() { K().BuyCloner(); Did(false); }, K().S.life.cloner));
	Head(TEXT("Sell stolen cars"), Cyan, TEXT("10% risk that the buyer is a cop"));
	Stash(true);
}

void SQmlUI::Stash(bool bSell)
{
	const std::vector<QML::CarState>& Hot_ = K().S.life.stolen;
	if (Hot_.empty())
	{
		Note(TEXT("Your stash is empty. Steal cars under Jobs, Car theft."));
	}
	for (int32 i = 0; i < static_cast<int32>(Hot_.size()); i++)
	{
		const QML::CarState& C = Hot_[i];
		const int32 Cls = QML::ClassOf(C);
		FChoice Sell;
		if (bSell)
		{
			Sell = Sure(TEXT("fence") + FString::FromInt(i), Choose(TEXT("Sell\n") + Cash(K().FencePrice(i)), true, [this, i]() { K().Fence(i); Did(true); }));
		}
		Row(Tier(Cls) + TEXT("   ") + CarName(C.id), FString::Printf(TEXT("Stolen   |   Engine %d%%   Gearbox %d%%   Tires %d%%"), QML::RoundInt(100 - C.dEngine), QML::RoundInt(100 - C.dTrans), QML::RoundInt(100 - C.dTires)), Sell, TierHex(Cls), -1, Choose(TEXT("View"), true, [this, i]() { D->Preview(K().S.life.stolen[i]); }));
	}
}

void SQmlUI::CarsPage()
{
	Note(TEXT("Everything you own. Pick what to drive, or sell one: Vinny pays about half of what a car costs, plus something for the upgrades. Worn cars fetch less."));
	for (const QML::CarState& C : K().S.own)
	{
		const int32 Id = C.id, Cls = QML::ClassOf(C);
		const bool bOn = K().Car().id == Id;
		const QML::Spec Now = QML::Worn(C);
		const FString About = FString::Printf(TEXT("%d hp   |   %d races, %d wins   |   condition %d%%"), Now.hp, C.races, C.wins, QML::RoundInt(100 - FMath::Max3(C.dEngine, C.dTrans, C.dTires)));
		Row(Tier(Cls) + TEXT("   ") + CarName(Id), About,
			Choose(bOn ? FString(TEXT("Driving")) : FString(TEXT("Drive")), !bOn, [this, Id]() { Changed(K().TakeCar(Id)); }, bOn),
			TEXT("#ffffff"), -1,
			Sure(TEXT("sell") + FString::FromInt(Id), Choose(TEXT("Sell\n") + Cash(K().SellValue(Id)), K().S.own.size() > 1, [this, Id]() { K().Sell(Id); Did(true); })));
	}
	if (K().S.own.size() < 2)
	{
		Note(TEXT("You can't sell your only car. Buy more under Dealer."));
	}
}

/* ---- town ---- */
TSharedRef<SWidget> SQmlUI::TownLabels()
{
	TSharedRef<SOverlay> All = SNew(SOverlay);
	for (size_t i = 0; i < QML::Places.size(); i++)
	{
		const QML::PlaceDef& P = QML::Places[i];
		const std::string Id = P.id;
		const bool bHere = K().S.life.place == Id;
		All->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top)
			.Padding(TAttribute<FMargin>::CreateLambda([this, i]()
			{
				const QML::V3 At = D->TownTag(i, static_cast<float>(Screen.X), static_cast<float>(Screen.Y), 108.f, 35.f);
				return FMargin(FMath::Clamp(At.x, 0.f, static_cast<float>(Screen.X) * 1.5f), FMath::Clamp(At.y, 0.f, static_cast<float>(Screen.Y) * 1.5f), 0.f, 0.f);
			}))
			[ SNew(SBox).WidthOverride(108.f).HeightOverride(35.f)[ Button(Str(std::string(P.n)), [this, Id]() { Spot = Id; }, Spot == Id, true, 8, bHere && Spot != Id ? FString(TEXT("#1f8a50")) : FString()) ] ];
	}
	return All;
}

void SQmlUI::Town()
{
	const QML::LifeState& P = K().S.life;
	const QML::PlaceDef* Def = QML::Find(QML::Places, Spot);
	if (!Def)
	{
		Def = QML::Find(QML::Places, P.place);
	}
	const std::string Id = Def->id, Kind = Def->kind, List = Def->list;
	const bool bHere = P.place == Id;
	Head(Str(std::string(Def->n)), Str(std::string(Def->hex)));
	Options({ Choose(bHere ? TEXT("Drive around") : TEXT("Drive there"), true, [this, Id, bHere]() { D->StartRoam(bHere ? std::string() : Id); }, true) }, 260.f, 62.f);
	Note(TEXT("The town is on an island. The day's first drive comes over by ferry, and you can sail between the West and East docks: stop on a ferry's deck and press the use button. Police patrol the streets. Speed past them or hit something and they come after you. Wrecks cost a tow, and getting caught costs a fine or jail."));
	if (!bHere)
	{
		const bool bLate = K().HoursLeft() < QML::TripHours && Id != "home";
		Row(bLate ? TEXT("Too late for a quick trip") : TEXT("Quick travel"), Id == "home" ? TEXT("Going home takes no time.") : TEXT("Skips the drive and takes half an hour."), Choose(TEXT("Go"), !bLate, [this, Id]() { K().GoTo(Id); Did(false); }));
		Note(TEXT("Driving takes no time off your day. Follow the tall blue light to the shop and stop in the ring outside."));
		Note(TEXT("Green on the map is where you are now."));
		return;
	}
	const auto Buy = [this](bool bOwned, bool bOn, int32 Cost) { return bOn ? FString(TEXT("Wearing")) : bOwned ? FString(TEXT("Wear")) : Cost ? Cash(Cost) : FString(TEXT("Free")); };
	if (Kind == "go")
	{
		Row(TEXT("You are here"), FString(), Choose(TEXT("Go in"), true, [this, Id]() { OpenPlace(Id); }, true));
	}
	else if (Kind == "food")
	{
		std::istringstream In(List);
		for (std::string Food; In >> Food;)
		{
			const QML::FoodDef* F = QML::Find(QML::Foods, Food);
			const int32 Cost = K().FoodPrice(Food);
			TArray<FString> Does;
			if (F->food > 0) { Does.Add(TEXT("+") + Str(F->food, 0) + TEXT(" food")); }
			if (F->water > 0) { Does.Add(TEXT("+") + Str(F->water, 0) + TEXT(" water")); }
			if (F->kg > 0) { Does.Add(TEXT("+") + Str(F->kg, 1) + TEXT(" kg")); }
			Row(Str(std::string(F->n)), FString::Join(Does, TEXT(", ")), Choose(Cash(Cost), K().S.cash >= Cost, [this, Food]() { K().Eat(Food); Did(false); }));
		}
		Note(TEXT("Eating more than you need puts on weight, and your weight rides in the car."));
	}
	else if (Kind == "clothes")
	{
		Note(FString::Printf(TEXT("Your style: %d"), K().Style()));
		for (const QML::WearDef& W : QML::Clothes)
		{
			const std::string Part = W.slot, What = W.id;
			if (List.find(Part) == std::string::npos)
			{
				continue;
			}
			const std::string& Now = Part == "top" ? P.top : Part == "pants" ? P.pants : Part == "shoes" ? P.shoes : P.hat;
			const bool bOn = Now == What, bOwned = K().HasWear(Part, What);
			Row(Str(std::string(W.n)), FString::Printf(TEXT("Style +%d"), W.style), Choose(Buy(bOwned, bOn, W.cost), !bOn && (bOwned || K().S.cash >= W.cost), [this, Part, What]() { K().Dress(Part, What); Did(false); }, bOn));
		}
	}
	else if (Kind == "salon")
	{
		for (const QML::HairDef& H : QML::Hairs)
		{
			const std::string What = H.id;
			const bool bOn = P.hair == What;
			Row(Str(std::string(H.n)), FString(), Choose(bOn ? FString(TEXT("Yours")) : H.cost ? Cash(H.cost) : FString(TEXT("Free")), !bOn && K().S.cash >= H.cost, [this, What]() { K().Cut(What); Did(false); }, bOn));
		}
		Head(TEXT("Color"));
		TArray<FChoice> Dyes_;
		for (int32 i = 0; i < static_cast<int32>(QML::Dyes.size()); i++)
		{
			Dyes_.Add(Choose(Str(std::string(QML::Dyes[i].n)) + TEXT("\n") + (QML::Dyes[i].cost ? Cash(QML::Dyes[i].cost) : FString(TEXT("Free"))), P.dye != i && K().S.cash >= QML::Dyes[i].cost, [this, i]() { K().Dye(i); Did(false); }, P.dye == i));
		}
		Options(Dyes_, 180.f, 64.f);
		if (!P.fem)
		{
			Head(TEXT("Facial hair"), Cyan, TEXT("$15"));
			const int Now = P.body.size() == QML::TraitCount ? P.body[QML::FacialHair] : 1;
			TArray<FChoice> Beards;
			for (int32 i = 0; i < QML::Traits[QML::FacialHair].count; i++)
			{
				Beards.Add(Choose(Str(std::string(QML::BeardNames[i])), Now != i && K().S.cash >= 15, [this, i]() { K().Shave(i); Did(false); }, Now == i));
			}
			Options(Beards, 180.f, 52.f);
		}
	}
	else if (Kind == "gifts")
	{
		if (P.loves.empty())
		{
			Note(TEXT("Gifts are for someone you are dating. Try the bars."));
		}
		for (const QML::Love& L : P.loves)
		{
			GiftList(L);
		}
	}
	else if (Kind == "bar")
	{
		const TCHAR* const Drinks[] = { TEXT("Beer\n$8"), TEXT("Whiskey\n$18"), TEXT("Soda water\n$5") };
		const int32 Prices[] = { 8, 18, 5 };
		TArray<FChoice> Menu_;
		for (int32 i = 0; i < 3; i++)
		{
			Menu_.Add(Choose(Drinks[i], K().S.cash >= Prices[i] && (i == 2 || P.drinks < 3), [this, i]() { K().Drink(i); Did(false); }));
		}
		Options(Menu_, 180.f, 64.f);
		Note(TEXT("Drinks lift your mood, but you can't drive, race or work until you have slept."));
		Head(TEXT("Who's here"));
		for (const QML::GirlDef& G : QML::Girls)
		{
			if (G.man != P.fem) { continue; }
			if (Id != G.bar)
			{
				continue;
			}
			const std::string Who = G.id;
			const FString Why = Str(K().AskBlock(Who));
			Row(Str(std::string(G.n)) + FString::Printf(TEXT(", %d"), G.age), Str(std::string(G.line)), Choose(Why.IsEmpty() ? FString(G.man ? TEXT("Ask him out\n1 hour") : TEXT("Ask her out\n1 hour")) : Why, Why.IsEmpty(), [this, Who]() { K().Ask(Who); Partner = Who; Did(false); }), Str(std::string(G.top)));
		}
	}
	else if (Kind == "hall")
	{
		Note(TEXT("Your name on file:"));
		Head(Str(K().Driver()), Cyan, TEXT("Changing it costs ") + Cash(QML::NameFee) + TEXT("."));
		NameBox();
		Options({ Choose(TEXT("Change name\n") + Cash(QML::NameFee), K().S.cash >= QML::NameFee, [this]() { if (K().Rename(std::string(TCHAR_TO_UTF8(*NameDraft)))) { NameDraft.Empty(); } Did(false); }, true) }, 220.f, 58.f);
		Note(TEXT("Letters, numbers, spaces and - ' . only, up to 18 characters."));
	}
	else if (Kind == "hospital")
	{
		Note(FString::Printf(TEXT("Health %d   |   Weight %d kg (race weight is 75)"), QML::RoundInt(P.hp), QML::RoundInt(P.kg)));
		for (int32 i = 0; i < static_cast<int32>(QML::Care.size()); i++)
		{
			const QML::CareDef& C = QML::Care[i];
			if (i == 0) { Head(TEXT("Emergency room")); }
			else if (C.kind == 1 && QML::Care[i - 1].kind != 1) { Head(TEXT("Weight loss surgery")); }
			else if (C.kind == 2 && QML::Care[i - 1].kind != 2) { Head(TEXT("Cosmetic surgery"), Cyan, TEXT("You see the new look before you pay.")); }
			const FString Why = Str(K().CareBlock(i));
			const FString Price = Cash(K().CarePrice(i));
			Row(Str(std::string(C.n)), Str(std::string(C.note)), Choose(Why.IsEmpty() ? (C.kind == 2 ? TEXT("Consult\n") : TEXT("Book\n")) + Price : Why + TEXT("\n") + Price, Why.IsEmpty(), [this, i]()
			{
				if (QML::Care[i].kind == 2) { OpenSurgery(i); }
				else { K().Treat(i); Did(false); }
			}));
		}
	}
	else if (Kind == "park")
	{
		const bool bDone = P.walked == P.day;
		Row(TEXT("Take a walk"), TEXT("Mood +6, 1 hour. Once a day."), Choose(bDone ? TEXT("Done today") : TEXT("Walk"), !bDone && K().HoursLeft() >= 1, [this]() { K().Walk(); Did(false); }));
	}
	else
	{
		Note(FString::Printf(TEXT("The desk sergeant looks you over. Black market deals on your record: %d."), P.hot));
		Note(TEXT("Street races, wagers, black market deals and illegal jobs can all land you here."));
	}
}

/* ---- jobs ---- */
void SQmlUI::Work(bool bBad)
{
	const QML::LifeState& P = K().S.life;
	Note(bBad ? TEXT("Pays more, but every shift can end in a fine or jail, and getting caught sets your career back. Every shift is a small game that fits the job: a clean one pays more and lowers the risk.") : TEXT("Honest pay. Every shift is a small game that fits the job. Do it well for up to 20% more pay, and a poor one won't count toward a promotion. Each career gives one shift a day."));
	Note(FString::Printf(TEXT("Your style: %d"), K().Style()));
	const auto Needs = [](int32 Lv, int32 Style_, bool bDrive) { FString S; if (Lv > 1) { S = S + FString::Printf(TEXT("   |   level %d"), Lv); } if (Style_) { S = S + FString::Printf(TEXT("   |   style %d"), Style_); } if (bDrive) { S = S + TEXT("   |   uses your car"); } return S; };
	Head(TEXT("Careers"));
	for (const QML::JobDef& J : QML::Jobs)
	{
		if (J.bad != bBad)
		{
			continue;
		}
		const std::string Id = J.id;
		int32 Shifts = 0, Last = 0;
		for (const QML::JobLog& L : P.jobs)
		{
			if (L.id == Id)
			{
				Shifts = L.n;
				Last = L.last;
			}
		}
		const int32 Rank = QML::RankOf(Shifts);
		const FString Why = Last == P.day ? FString(TEXT("Done today")) : Str(K().WorkBlock(J.hours, J.lv, J.style, J.drive));
		const FString Next = Rank < 4 ? Str(std::string(J.rank[Rank + 1].n)) + FString::Printf(TEXT(" in %d shifts"), QML::Promotions[Rank + 1] - Shifts) : FString(TEXT("Top of the ladder"));
		Row(Str(std::string(J.n)), FString::Printf(TEXT("Rank %d of 5: "), Rank + 1) + Str(std::string(J.rank[Rank].n)) + TEXT("   |   ") + Hours(J.hours) + (J.rank[Rank].risk > 0 ? TEXT("   |   risk ") + Percent(J.rank[Rank].risk) : FString()) + Needs(J.lv, J.style, J.drive) + TEXT("\n") + Next, Choose(Why.IsEmpty() ? TEXT("Work\n") + Cash(K().Earn(J.rank[Rank].pay)) : Why, Why.IsEmpty(), [this, Id, Rank]() { K().notice.clear(); if (Duty.Start(Id, Rank, static_cast<unsigned>(FMath::RandRange(1, 1000000)))) { bOnDuty = false; } else { K().Work(Id); } Did(false); }));
	}
	Head(TEXT("One-time jobs"));
	for (const QML::GigDef& G : QML::Gigs)
	{
		if (G.bad != bBad)
		{
			continue;
		}
		const std::string Id = G.id;
		const bool bDone = std::find(P.gigs.begin(), P.gigs.end(), Id) != P.gigs.end();
		const FString Why = bDone ? FString(TEXT("Done")) : Str(K().WorkBlock(G.hours, G.lv, G.style, G.drive));
		Row(Str(std::string(G.n)), Str(std::string(G.note)) + TEXT("\n") + Hours(G.hours) + (G.risk > 0 ? TEXT("   |   risk ") + Percent(G.risk) : FString()) + Needs(G.lv, G.style, G.drive), Choose(Why.IsEmpty() ? TEXT("Take it\n") + Cash(K().Earn(G.pay)) : Why, Why.IsEmpty(), [this, Id]() { K().Gig(Id); Did(false); }, bDone), bDone ? Dim : Ink);
	}
}

void SQmlUI::Theft()
{
	Note(TEXT("Break in by stopping each pin in the green. Run out of picks or time and the alarm goes off. Stolen cars can only be raced underground or sold on the black market."));
	for (int32 i = 0; i < static_cast<int32>(QML::Spots.size()); i++)
	{
		const QML::SpotDef& S = QML::Spots[i];
		const int32 Car = K().SpotCar(i);
		const FString Why = Str(K().SpotBlock(i));
		const FString Sub = Car >= 0 ? TEXT("Today: ") + Tier(QML::Cars[Car].tier) + TEXT(" ") + CarName(Car) : FString(TEXT("Nothing worth taking"));
		Row(Str(std::string(S.n)), Sub + FString::Printf(TEXT("\n%d pins   |   1 hour   |   arrest risk if you fail "), S.pins) + Percent(S.risk), Choose(Why.IsEmpty() ? FString(TEXT("Break in")) : Why, Why.IsEmpty(), [this, i]() { K().notice.clear(); K().Lift(i, Picking); Did(false); }), Car >= 0 ? TierHex(QML::Cars[Car].tier) : FString(Dim));
	}
	Head(TEXT("Your stash"), Cyan, FString::Printf(TEXT("%d of %d"), static_cast<int32>(K().S.life.stolen.size()), QML::StashRoom));
	Stash(false);
}

void SQmlUI::SetPin()
{
	if (Picking.pins.empty() || Picking.over)
	{
		return;
	}
	const int32 Was = Picking.picks;
	Picking.Set();
	D->sounds.push_back(Picking.over > 0 ? QML::Sound::Win : Picking.picks < Was ? QML::Sound::Bad : QML::Sound::Shift);
}

TSharedRef<SWidget> SQmlUI::LockPage()
{
	const auto Live = [this](TFunction<FString()> F, int32 Size, const FString& Hex) { return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", Size)).ColorAndOpacity(Colour(Hex)).Text_Lambda([F]() { return FText::FromString(F()); }); };
	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(980.f)
			[
				Panel(Night, .94f, FMargin(48.f, 30.f), SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Text(TEXT("Picking the lock: ") + CarName(Picking.car), 26, Ink, true) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f)[ Live([this]() { return Str(Picking.says); }, 20, Amber) ]
					+ SVerticalBox::Slot().AutoHeight()[ SNew(SLockView).Lock(&Picking) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f)[ Live([this]() { return FString::Printf(TEXT("%d picks   |   "), Picking.picks) + Str(FMath::Max(0.0, Picking.time), 1) + TEXT("s"); }, 20, Cyan) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ SNew(SBox).WidthOverride(420.f).HeightOverride(110.f)[ Press(TEXT("Space or tap when it is in the green"), Panel(Cyan, 1.f, FMargin(10.f, 18.f), Text(TEXT("SET PIN"), 30, Night, true, ETextJustify::Center)), [this]() { SetPin(); }, []() {}) ] ])
			]
		];
}

void SQmlUI::ClockOut()
{
	const std::string Id = Duty.job;
	const double Score = Duty.Score();
	Duty = QML::Duty();
	bOnDuty = false;
	K().Work(Id, Score);
	Changed(false);
}

TSharedRef<SWidget> SQmlUI::DutyPage()
{
	const auto Live = [](TFunction<FString()> F, int32 Size, const FString& Hex) { return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", Size)).ColorAndOpacity(Colour(Hex)).Text_Lambda([F]() { return FText::FromString(F()); }); };
	const QML::JobDef* Job = QML::Find(QML::Jobs, Duty.job);
	const FString Where = Job ? Str(std::string(Job->n)) + TEXT("   |   ") + Str(std::string(Job->rank[Duty.rank].n)) : FString();
	const bool bPlay = bOnDuty && !Duty.over;
	const double Score = Duty.Score();
	const int32 Pay = Job ? K().Earn(QML::RoundInt(Job->rank[Duty.rank].pay * (.4 + .8 * Score))) : 0;
	TSharedRef<SWidget> Middle = SNew(SQmlDuty).Duty(&Duty);
	if (!bPlay)
	{
		Middle = SNew(SBox).WidthOverride(1200.f).HeightOverride(552.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().FillHeight(1.f).HAlign(HAlign_Center).VAlign(VAlign_Bottom)[ Text(Duty.over ? FString::Printf(TEXT("%d%%"), QML::RoundInt(Score * 100)) : Str(std::string(Duty.game->task)), Duty.over ? 72 : 40, Duty.over ? (Score >= .65 ? Good : Score >= .35 ? Amber : Bad) : Ink, true) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 16.f)[ Text(Duty.over ? Str(Duty.says) + TEXT("   Pay for the shift: ") + Cash(Pay) : Str(std::string(Duty.game->how)), 24, Cyan, true) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Text(Duty.over ? FString() : FString::Printf(TEXT("%d seconds.  Mouse or touch, or the arrow keys, space and the number keys."), QML::RoundInt(Duty.full)), 18, Dim) ]
			+ SVerticalBox::Slot().FillHeight(1.f).HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 30.f)[ SNew(SBox).WidthOverride(420.f).HeightOverride(90.f)[ Button(Duty.over ? TEXT("CLOCK OUT") : TEXT("START THE SHIFT"), [this]() { if (Duty.over) { ClockOut(); } else { bOnDuty = true; bDirty = true; } }, true, true, 26) ] ]
		];
	}
	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(1280.f)
			[
				Panel(Night, .95f, FMargin(40.f, 26.f), SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Text(Where, 24, Ink, true) ]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Live([this]() { return FString::Printf(TEXT("%d done   |   %d mistakes   |   "), Duty.good, Duty.bad) + Str(FMath::Max(0.0, Duty.left), 1) + TEXT("s"); }, 20, Cyan) ]
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f)[ Live([this]() { return bOnDuty && !Duty.over ? Str(Duty.says) : FString(TEXT(" ")); }, 20, Amber) ]
					+ SVerticalBox::Slot().AutoHeight()[ Middle ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 12.f, 0.f, 0.f)[ SNew(SBox).WidthOverride(220.f).HeightOverride(46.f)[ Button(!bOnDuty ? TEXT("Not today") : TEXT("Leave early"), [this]() { if (!bOnDuty) { Duty = QML::Duty(); Changed(false); } else { ClockOut(); } }, false, !Duty.over, 14) ] ])
			]
		];
}

/* ---- life ---- */
void SQmlUI::Home()
{
	const QML::LifeState& P = K().S.life;
	const int32 Lv = K().Lv();
	Row(FString::Printf(TEXT("Comfort %d"), K().Comfort()), FString::Printf(TEXT("Your day has %d hours. Comfort 25, 45, 65 and 85 each add one more, up to 16. You sleep better too."), K().MaxHours()), FChoice(), Cyan);
	Row(TEXT("Weight ") + Str(P.kg, 1) + TEXT(" kg"), K().ExtraKg() > 0 ? TEXT("Your car carries an extra ") + Str(K().ExtraKg(), 1) + TEXT(" kg.") : FString(TEXT("Race weight. No extra load in the car.")), FChoice(), K().ExtraKg() > 10 ? Amber : Ink);
	const bool bTread = K().Owns("tread");
	const auto Can = [&](double H, double Water) { return K().HoursLeft() >= H && P.kg > 75 && P.food >= 20 && P.water >= Water; };
	Head(TEXT("At home"), Cyan, TEXT("Meals are sold around town. Open the World tab."));
	Row(P.home.empty() ? TEXT("Gas station fountain") : TEXT("Tap water"), P.home.empty() ? TEXT("+15 water") : TEXT("+30 water"), Choose(TEXT("Drink\nfree"), P.water < 100, [this]() { K().Tap(); Did(false); }));
	if (K().S.cash < 20)
	{
		Row(TEXT("Community soup kitchen"), TEXT("+30 food"), Choose(TEXT("Eat\nfree"), P.food < 70, [this]() { K().Soup(); Did(false); }));
	}
	Row(TEXT("Go for a jog"), TEXT("-0.8 kg   |   1 hour   |   uses 8 food and 15 water"), Choose(TEXT("Jog"), Can(1, 20), [this]() { K().Train(false); Did(false); }));
	Row(bTread ? TEXT("Treadmill workout") : TEXT("Gym session"), TEXT("-2 kg   |   1.5 hours   |   uses 15 food and 25 water"), Choose(bTread ? TEXT("Work out") : TEXT("Work out\n$40"), Can(1.5, 30) && (bTread || K().S.cash >= 40), [this]() { K().Train(true); Did(false); }));
	Head(TEXT("Houses"));
	for (const QML::HomeDef& H : QML::Homes)
	{
		const std::string Id = H.id;
		const bool bOn = P.home == Id, bOwn = std::find(P.homes.begin(), P.homes.end(), Id) != P.homes.end();
		Row(Str(std::string(H.n)), FString::Printf(TEXT("Comfort %d   |   room for %d %s"), H.comfort, H.room, H.room == 1 ? TEXT("kid") : TEXT("kids")), Choose(bOn ? FString(TEXT("Living here")) : bOwn ? FString(TEXT("Move in")) : Lv < H.lv ? FString::Printf(TEXT("Level %d\n"), H.lv) + Cash(H.cost) : Cash(H.cost), !bOn && (bOwn || (Lv >= H.lv && K().S.cash >= H.cost)), [this, Id]() { K().TakeHome(Id); Did(false); }, bOn));
	}
	Head(TEXT("Furniture"), Cyan, P.home.empty() ? TEXT("Buy a house first") : TEXT("Moves with you"));
	for (const QML::FurnDef& F : QML::Furns)
	{
		const std::string Id = F.id;
		const bool bOwn = std::find(P.furn.begin(), P.furn.end(), Id) != P.furn.end();
		Row(Str(std::string(F.n)), Str(std::string(F.note)) + (F.comfort ? FString::Printf(TEXT("   |   comfort +%d"), F.comfort) : FString()), Choose(bOwn ? FString(TEXT("Owned")) : Cash(F.cost), !bOwn && !P.home.empty() && K().S.cash >= F.cost, [this, Id]() { K().BuyFurn(Id); Did(false); }, bOwn));
	}
}

void SQmlUI::Wardrobe()
{
	const QML::LifeState& P = K().S.life;
	Row(FString::Printf(TEXT("Style %d"), K().Style()), TEXT("Some people and jobs only notice you with enough style. Buy clothes at Thread Garage and Lid and Shade Co., and get your hair cut at Chop Shop Salon."), Choose(TEXT("Open\nthe map"), true, [this]() { Spot = "threads"; Open(TEXT("World"), TEXT("Town map")); }), Cyan);
	Head(TEXT("Skin tone"));
	Swatches({ QML::Skins[0], QML::Skins[1], QML::Skins[2], QML::Skins[3], QML::Skins[4] }, QML::Skins[P.skin], [this](const std::string& Hex)
	{
		for (int32 i = 0; i < 5; i++)
		{
			if (Hex == QML::Skins[i])
			{
				K().S.life.skin = i;
			}
		}
		Did(false);
	});
	for (const char* Kind_ : { "top", "pants", "shoes", "hat" })
	{
		const std::string S = Kind_;
		Head(S == "top" ? TEXT("Tops") : S == "pants" ? TEXT("Pants") : S == "shoes" ? TEXT("Shoes") : TEXT("Hats"));
		TArray<FChoice> List;
		for (const QML::WearDef& W : QML::Clothes)
		{
			const std::string Id = W.id;
			if (S != W.slot || !K().HasWear(S, Id))
			{
				continue;
			}
			const std::string& Now = S == "top" ? P.top : S == "pants" ? P.pants : S == "shoes" ? P.shoes : P.hat;
			List.Add(Choose(Str(std::string(W.n)), Now != Id, [this, S, Id]() { K().Dress(S, Id); Did(false); }, Now == Id));
		}
		Options(List, 230.f, 58.f);
	}
}

void SQmlUI::GiftList(const QML::Love& L)
{
	const std::string Who = L.who;
	const QML::GirlDef* G = QML::Find(QML::Girls, Who);
	const bool bDone = L.gift == K().S.life.day;
	Head(TEXT("Gifts for ") + Str(std::string(G->n)), Str(std::string(G->top)), bDone ? TEXT("One gift a day. Come back tomorrow.") : TEXT("One a day"));
	TArray<FChoice> List;
	for (const QML::GiftDef& Def : QML::Gifts)
	{
		const std::string What = Def.id;
		List.Add(Choose(Str(std::string(Def.n)) + (What == G->gift ? TEXT(" (loves)\n") : TEXT("\n")) + Cash(Def.cost), !bDone && K().S.cash >= Def.cost, [this, Who, What]() { K().Gift(Who, What); Did(false); }));
	}
	Options(List, 230.f, 66.f);
}

void SQmlUI::Relationships()
{
	const QML::LifeState& P = K().S.life;
	TArray<FChoice> Who_;
	for (const QML::GirlDef& G : QML::Girls)
	{
		if (G.man != P.fem) { continue; }
		const std::string Id = G.id;
		const QML::Love* L = K().With(Id);
		Who_.Add(Choose(Str(std::string(G.n)) + (L ? L->wed ? TEXT("\nmarried") : TEXT("\ndating") : TEXT("\nsingle")), true, [this, Id]() { Partner = Id; }, Partner == Id));
	}
	Options(Who_, 236.f, 64.f);
	const QML::GirlDef* G = QML::Find(QML::Girls, Partner);
	if (!G || (G->man != P.fem && !K().With(Partner)))
	{
		Partner = P.loves.empty() ? std::string(P.fem ? "ryder" : "roxy") : P.loves[0].who;
		G = QML::Find(QML::Girls, Partner);
	}
	const std::string Id = G->id;
	const QML::Love* L = K().With(Id);
	const FString Name = Str(std::string(G->n)), Hex = Str(std::string(G->top));
	if (!L)
	{
		const std::string Bar = G->bar;
		Row(Name + FString::Printf(TEXT(", %d"), G->age), Str(std::string(G->line)) + (G->man ? TEXT("\nMeet him at ") : TEXT("\nMeet her at ")) + Str(std::string(QML::Find(QML::Places, Bar)->n)) + (G->need ? FString::Printf(TEXT(". Needs style %d, yours is %d."), G->need, K().Style()) : FString(TEXT("."))), Choose(TEXT("Open\nthe map"), true, [this, Bar]() { Spot = Bar; Open(TEXT("World"), TEXT("Town map")); }), Hex);
	}
	else
	{
		Row(Name + TEXT("'s mood: ") + Str(std::string(QML::MoodName(L->mood))) + FString::Printf(TEXT(", %d"), QML::RoundInt(L->mood)), FString::Printf(TEXT("%d dates so far. %s mood drops every night, faster if you date more than one person or stay away. At zero %s leaves."), L->dates, G->man ? TEXT("His") : TEXT("Her"), G->man ? TEXT("he") : TEXT("she")) + (L->due ? FString::Printf(TEXT("\nThe baby arrives on day %d."), L->due) : FString()), FChoice(), Hex);
		Head(TEXT("Dates"), Hex, L->dated == P.day ? TEXT("One date a day. Come back tomorrow.") : TEXT("One a day"));
		TArray<FChoice> Dates_;
		for (const QML::DateDef& Def : QML::Dates)
		{
			const std::string What = Def.id;
			const FString Why = Str(K().DateBlock(Id, What));
			Dates_.Add(Choose(Str(std::string(Def.n)) + (What == G->date ? TEXT(" (loves)") : TEXT("")) + TEXT("\n") + (Why.IsEmpty() ? (Def.cost ? Cash(Def.cost) : FString(TEXT("Free"))) + TEXT(", ") + Hours(Def.hours) : Why), Why.IsEmpty(), [this, Id, What]() { K().Date(Id, What); Did(false); }));
		}
		Options(Dates_, 316.f, 66.f);
		GiftList(*L);
		if (K().S.own.size() > 1)
		{
			Head(G->man ? TEXT("Give him a car") : TEXT("Give her a car"), Hex);
			for (const QML::CarState& C : K().S.own)
			{
				const int32 Car = C.id;
				if (Car == K().S.car)
				{
					continue;
				}
				Row(CarName(Car), FString::Printf(TEXT("%s mood +%d. You won't get it back."), G->man ? TEXT("His") : TEXT("Her"), K().CarJoy(Car)), Sure(TEXT("give") + FString::FromInt(Car), Choose(TEXT("Give"), true, [this, Id, Car]() { K().GiveCar(Id, Car); Did(true); })));
			}
		}
		Head(TEXT("The future"), Hex);
		if (!L->wed)
		{
			const FString Why = Str(K().WedBlock(Id));
			TArray<FChoice> Ways;
			for (const QML::WeddingDef& Def : QML::Weddings)
			{
				const std::string How = Def.id;
				Ways.Add(Sure(TEXT("wed") + Str(How), Choose(Str(std::string(Def.n)) + TEXT("\n") + (Why.IsEmpty() ? Cash(Def.cost) : Why), Why.IsEmpty() && K().S.cash >= Def.cost, [this, Id, How]() { K().Wed(Id, How); Did(false); })));
			}
			Options(Ways, 316.f, 70.f);
			Note(G->man ? TEXT("Marriage makes your home more comfortable and his mood steadier. Other relationships end.") : TEXT("Marriage makes your home more comfortable and her mood steadier. Other relationships end."));
		}
		const FString NoBaby = Str(K().BabyBlock(Id));
		Row(TEXT("Have a baby"), TEXT("Nine days later you are a parent. Each kid costs ") + Cash(QML::KidCost) + TEXT(" a day."), Sure(TEXT("baby"), Choose(NoBaby.IsEmpty() ? Cash(QML::BabyCost) : NoBaby, NoBaby.IsEmpty(), [this, Id]() { K().Baby(Id); Did(false); })));
		Row(L->wed ? TEXT("Divorce") : TEXT("Break up"), L->due ? FString(TEXT("Not while a baby is on the way.")) : L->wed ? G->man ? TEXT("He takes 30% of your cash.") : TEXT("She takes 30% of your cash.") : TEXT("Mood -10."), Sure(TEXT("leave"), Choose(L->wed ? TEXT("Divorce") : TEXT("Break up"), !L->due, [this, Id]() { K().Leave(Id); Did(false); })));
	}
	if (!P.kids.empty())
	{
		Head(TEXT("Your kids"), Good);
		for (const QML::Kid& Q : P.kids)
		{
			Row(Str(Q.n), FString::Printf(TEXT("%d days old, with "), P.day - Q.born) + Str(std::string(QML::Find(QML::Girls, Q.of)->n)) + (P.day - Q.last > 3 ? TEXT(". Misses you.") : TEXT("")), FChoice());
		}
		const bool bDone = P.famDay == P.day;
		Row(TEXT("Family time"), TEXT("Mood +8, 2 hours. Once a day."), Choose(bDone ? TEXT("Done today") : TEXT("Spend time"), !bDone && K().HoursLeft() >= 2, [this]() { K().FamilyTime(); Did(false); }));
	}
}

void SQmlUI::MoodPage()
{
	const QML::LifeState& P = K().S.life;
	Row(FString(TEXT("Mood: ")) + Str(std::string(QML::MoodName(P.mood))) + FString::Printf(TEXT(", %d"), QML::RoundInt(P.mood)), P.mood >= 75 ? TEXT("Fired up: 10% more XP from every race.") : P.mood < 30 ? TEXT("Miserable: 25% less XP, and your timing suffers.") : TEXT("Get to 75 for bonus XP. Below 30 you race worse."), FChoice(), P.mood >= 55 ? Good : P.mood >= 30 ? Amber : Bad);
	if (P.low > 0)
	{
		Row(FString::Printf(TEXT("%d of 10 days below 10"), P.low), TEXT("After ten days in a row this low, you walk away from racing for good."), FChoice(), Bad);
	}
	Note(TEXT("Wins, comfort, dates, drinks, walks and family lift it. Losses, fines, jail and rough nights drag it down."));
	Head(TEXT("Lately"));
	for (const std::string& Line : P.log)
	{
		Note(Str(Line), Line.find("(+") != std::string::npos ? Good : Bad);
	}
	if (P.log.empty())
	{
		Note(TEXT("Nothing yet."));
	}
}

/* ---- locked pages ---- */
void SQmlUI::JailPage()
{
	const QML::LifeState& P = K().S.life;
	const int32 Bail = K().Bail();
	Head(TEXT("You are in jail"), Bad, FString::Printf(TEXT("%d %s left"), P.jail, P.jail == 1 ? TEXT("day") : TEXT("days")));
	Note(TEXT("Three meals and a hard bed. Everything outside goes on without you."));
	Row(TEXT("Serve a day"), TEXT("Costs mood, and any partner's patience."), Choose(TEXT("Serve\n1 day"), true, [this]() { K().ServeDay(); Did(false); }));
	Row(TEXT("Post bail"), K().S.cash < Bail ? TEXT("You have ") + Cash(K().S.cash) : FString(TEXT("Walk out right now.")), Choose(Cash(Bail), K().S.cash >= Bail, [this]() { K().PayBail(); Did(false); }));
}

// a text box that keeps what has been typed when the page is rebuilt
TSharedRef<SWidget> SQmlUI::NameField()
{
	return SNew(SBox).WidthOverride(320.f).HeightOverride(40.f)
		[
			SNew(SEditableTextBox)
			.Text(FText::FromString(NameDraft))
			.HintText(FText::FromString(TEXT("Type a name")))
			.OnTextChanged_Lambda([this](const FText& T) { NameDraft = T.ToString(); })
		];
}

void SQmlUI::NameBox()
{
	Page->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 4.f)[ NameField() ];
}

// shown before anything else until the driver has a name
/* ---- the character creator ---- */
void SQmlUI::Redraft()
{
	CreatorOffset = CreatorScroll ? CreatorScroll->GetScrollOffset() : 0.f;
	D->Visit(QML::Set::Wardrobe);
	bDirty = true;
}

void SQmlUI::OpenSurgery(int32 Care)
{
	D->draft = K().S.life;
	if (D->draft->body.size() != QML::TraitCount) { D->draft->body = QML::StockBody(); }
	CreatorCare = Care;
	CreatorOffset = 0.f;
	CreatorScroll.Reset();
	D->viewYaw = .15f;
	D->faceCam = QML::Care[Care].amount == 0;
	D->Visit(QML::Set::Wardrobe);
	bDirty = true;
}

void SQmlUI::CloseCreator()
{
	D->draft.reset();
	D->faceCam = false;
	CreatorCare = -1;
	CreatorTab = 0;
	CreatorScroll.Reset();
	CreatorOffset = 0.f;
}

TSharedRef<SWidget> SQmlUI::CreatorScreen()
{
	if (!D->draft)
	{
		D->draft = K().S.life;
		if (D->draft->body.size() != QML::TraitCount) { D->draft->body = QML::StockBody(); }
		CreatorCare = -1;
		CreatorTab = 0;
		D->faceCam = true;
		D->viewYaw = .15f;
	}
	D->Visit(QML::Set::Wardrobe);
	const bool bFirst = CreatorCare < 0;
	const int32 TraitGroup = bFirst ? CreatorTab - 1 : QML::Care[CreatorCare].amount;
	QML::LifeState& P = *D->draft;
	SAssignNew(Page, SVerticalBox);

	// one row of buttons for each dial
	const auto Dial = [this, &P](int32 T)
	{
		const QML::TraitDef& Def = QML::Traits[T];
		TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
		const FString Ends = std::string(Def.low).empty() ? FString() : Str(std::string(Def.low)) + TEXT(" - ") + Str(std::string(Def.high));
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(130.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Text(Str(std::string(Def.n)), 15, Ink, true) ]
				+ SVerticalBox::Slot().AutoHeight()[ Text(Ends, 10, Dim) ]
			]
		];
		for (int32 v = 0; v < Def.count; v++)
		{
			const FString Name = T == QML::EyeColour ? Str(std::string(QML::EyeNames[v])) : FString::FromInt(v + 1);
			Line->AddSlot().FillWidth(1.f).Padding(6.f, 0.f, 0.f, 0.f)
			[
				SNew(SBox).HeightOverride(40.f)[ Button(Name, [this, T, v]() { D->draft->body[T] = v; Redraft(); }, P.body[T] == v, true, 13) ]
			];
		}
		Add(Line, 8.f);
	};

	if (bFirst && CreatorTab == 0)
	{
		Head(TEXT("You are"));
		Options({ Choose(TEXT("Man"), true, [this]() { D->draft->fem = false; Redraft(); }, !P.fem), Choose(TEXT("Woman"), true, [this]() { D->draft->fem = true; if (D->draft->hair == "crop") { D->draft->hair = "long"; } Redraft(); }, P.fem) }, 160.f, 48.f);
		Head(TEXT("Skin tone"));
		Swatches({ QML::Skins[0], QML::Skins[1], QML::Skins[2], QML::Skins[3], QML::Skins[4] }, QML::Skins[P.skin], [this](const std::string& Hex)
		{
			for (int32 i = 0; i < 5; i++)
			{
				if (Hex == QML::Skins[i]) { D->draft->skin = i; }
			}
			Redraft();
		});
		Head(TEXT("Hair"));
		TArray<FChoice> HairChoices;
		for (const QML::HairDef& H : QML::Hairs)
		{
			const std::string What = H.id;
			HairChoices.Add(Choose(Str(std::string(H.n)), true, [this, What]() { D->draft->hair = What; Redraft(); }, P.hair == What));
		}
		Options(HairChoices, 130.f, 44.f);
		Head(TEXT("Hair color"));
		TArray<FChoice> Colours;
		for (int32 i = 0; i < static_cast<int32>(QML::Dyes.size()); i++)
		{
			Colours.Add(Choose(Str(std::string(QML::Dyes[i].n)), true, [this, i]() { D->draft->dye = i; Redraft(); }, P.dye == i));
		}
		Options(Colours, 130.f, 44.f);
		if (!P.fem)
		{
			Head(TEXT("Facial hair"));
			TArray<FChoice> Beards;
			for (int32 i = 0; i < QML::Traits[QML::FacialHair].count; i++)
			{
				Beards.Add(Choose(Str(std::string(QML::BeardNames[i])), true, [this, i]() { D->draft->body[QML::FacialHair] = i; Redraft(); }, P.body[QML::FacialHair] == i));
			}
			Options(Beards, 130.f, 44.f);
		}
	}
	else
	{
		for (int32 T = 0; T < QML::TraitCount; T++)
		{
			if (QML::Traits[T].group == TraitGroup || (bFirst && TraitGroup == 1 && QML::Traits[T].group == 2))
			{
				if (T != QML::FacialHair) { Dial(T); }
			}
		}
	}

	TSharedRef<SVerticalBox> Left = SNew(SVerticalBox);
	Left->AddSlot().AutoHeight()[ Text(bFirst ? TEXT("CREATE YOUR DRIVER") : Str(std::string(QML::Care[CreatorCare].n)).ToUpper(), 27, Hot, true) ];
	Left->AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 10.f)[ Text(bFirst ? TEXT("Free this once. After this, changes are made at St. Piston Hospital and the salon.") : TEXT("Try it out. Nothing changes until you pay."), 13, Dim, false, ETextJustify::Left, true) ];
	if (bFirst)
	{
		const TCHAR* const Tabs_[3] = { TEXT("Basics"), TEXT("Face"), TEXT("Body") };
		TSharedRef<SHorizontalBox> Bar = SNew(SHorizontalBox);
		for (int32 i = 0; i < 3; i++)
		{
			Bar->AddSlot().FillWidth(1.f).Padding(i ? 6.f : 0.f, 0.f, 0.f, 0.f)
			[
				SNew(SBox).HeightOverride(48.f)[ Button(Tabs_[i], [this, i]() { CreatorTab = i; D->faceCam = i < 2; CreatorScroll.Reset(); CreatorOffset = 0.f; D->Visit(QML::Set::Wardrobe); bDirty = true; }, CreatorTab == i, true, 15) ]
			];
		}
		Left->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)[ Bar ];
	}
	Left->AddSlot().FillHeight(1.f)
	[
		SAssignNew(CreatorScroll, SScrollBox)
		+ SScrollBox::Slot().Padding(FMargin(0.f, 0.f, 14.f, 16.f))[ Page.ToSharedRef() ]
	];
	CreatorScroll->SetScrollOffset(CreatorOffset);

	TSharedRef<SHorizontalBox> Bottom = SNew(SHorizontalBox);
	if (bFirst)
	{
		Bottom->AddSlot().FillWidth(1.f)
		[
			SNew(SBox).HeightOverride(56.f)[ Button(TEXT("Surprise me"), [this]()
			{
				for (int32 T = 0; T < QML::TraitCount; T++) { D->draft->body[T] = FMath::RandRange(0, QML::Traits[T].count - 1); }
				D->draft->skin = FMath::RandRange(0, 4);
				D->draft->dye = FMath::RandRange(0, static_cast<int32>(QML::Dyes.size()) - 1);
				D->draft->hair = QML::Hairs[FMath::RandRange(0, static_cast<int32>(QML::Hairs.size()) - 1)].id;
				Redraft();
			}, false, true, 15) ]
		];
		Bottom->AddSlot().FillWidth(1.4f).Padding(8.f, 0.f, 0.f, 0.f)
		[
			SNew(SBox).HeightOverride(56.f)[ Button(TEXT("Done"), [this]() { if (K().Reshape(*D->draft, -1)) { CloseCreator(); Changed(false); } }, true, true, 17) ]
		];
	}
	else
	{
		const QML::CareDef& C = QML::Care[CreatorCare];
		bool bNew = false;
		for (int32 T = 0; T < QML::TraitCount; T++)
		{
			bNew = bNew || (QML::Traits[T].group == C.amount && T != QML::FacialHair && (K().S.life.body.size() == QML::TraitCount ? K().S.life.body[T] : QML::Traits[T].stock) != P.body[T]);
		}
		Bottom->AddSlot().FillWidth(1.f)
		[
			SNew(SBox).HeightOverride(56.f)[ Button(TEXT("Cancel"), [this]() { CloseCreator(); bDirty = true; }, false, true, 15) ]
		];
		Bottom->AddSlot().FillWidth(1.4f).Padding(8.f, 0.f, 0.f, 0.f)
		[
			SNew(SBox).HeightOverride(56.f)[ Button(FString::Printf(TEXT("Operate: %s, %d days"), *Cash(K().CarePrice(CreatorCare)), C.days), [this]() { if (K().Reshape(*D->draft, CreatorCare)) { CloseCreator(); Changed(false); } }, bNew, bNew && K().CareBlock(CreatorCare).empty(), 14) ]
		];
	}
	Left->AddSlot().AutoHeight().Padding(0.f, 10.f, 0.f, 0.f)[ Bottom ];

	const auto View = [this](const TCHAR* Name, TFunction<void()> Act, bool bOn)
	{
		return SNew(SBox).WidthOverride(150.f).HeightOverride(52.f)[ Button(Name, [this, Act]() { Act(); bDirty = true; }, bOn, true, 15) ];
	};
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(.44f)
		[
			SNew(SBorder).BorderImage(Brush(Night, .93f, 0.f)).Padding(FMargin(28.f, 18.f, 20.f, 18.f))[ Left ]
		]
		+ SHorizontalBox::Slot().FillWidth(.56f).VAlign(VAlign_Bottom).HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 28.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[ View(TEXT("Left"), [this]() { D->viewYaw -= .4f; }, false) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f)[ View(TEXT("Face"), [this]() { D->faceCam = true; }, D->faceCam) ]
			+ SHorizontalBox::Slot().AutoWidth()[ View(TEXT("Full body"), [this]() { D->faceCam = false; }, !D->faceCam) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f, 0.f, 0.f)[ View(TEXT("Right"), [this]() { D->viewYaw += .4f; }, false) ]
		];
}

TSharedRef<SWidget> SQmlUI::NameScreen()
{
	return SNew(SBorder).BorderImage(Brush(Night, .9f, 0.f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Text(TEXT("QUARTER MILE LADDER"), 40, Hot, true) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 14.f)[ Text(TEXT("What's your name, driver?"), 20, Ink, true) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ NameField() ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 14.f)
			[
				SNew(SBox).WidthOverride(220.f).HeightOverride(52.f)
				[
					Button(TEXT("Start racing"), [this]() { if (K().Christen(std::string(TCHAR_TO_UTF8(*NameDraft)))) { NameDraft.Empty(); Changed(false); } }, true, true, 16, FString())
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Text(TEXT("You can change it later at the Town Hall, for a fee."), 13, Dim) ]
		];
}

void SQmlUI::OverPage()
{
	int32 Races = 0, Wins = 0;
	for (const QML::CarState& C : K().S.own)
	{
		Races += C.races;
		Wins += C.wins;
	}
	Head(TEXT("Game over"), Bad);
	Note(TEXT("Ten days without a reason to smile. You hung up the keys and walked away from racing forever."), Ink);
	Row(FString::Printf(TEXT("It ended on day %d"), K().S.life.day), FString::Printf(TEXT("Level %d   |   %d races   |   %d wins"), K().Lv(), Races, Wins), Choose(TEXT("Start a\nnew career"), true, [this]() { K().Restart(); Tab = TEXT("Racing"); Did(true); }, true));
}
