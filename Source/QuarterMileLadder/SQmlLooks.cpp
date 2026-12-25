// Pages about how things look and sound: body parts, paint, wheels, vinyls, photo mode, sound, keys, and the display while driving around town.
#include "SQmlUI.h"

#include "QmlKit.h"
#include "QmlWidgets.h"

#include <algorithm>

#include "HAL/PlatformProcess.h"
#include "Misc/DateTime.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "UnrealClient.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace QmlKit;

namespace
{
	// Rule-of-thirds lines for lining up a picture.
	class SThirds : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SThirds) {}
			SLATE_ARGUMENT(TSharedPtr<QML::Director>, Director)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs) { D = InArgs._Director; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(10.0, 10.0); }
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const override
		{
			if (!D || !D->photo.grid)
			{
				return Layer;
			}
			const float X = static_cast<float>(Geometry.GetLocalSize().X), Y = static_cast<float>(Geometry.GetLocalSize().Y);
			const auto Line = [&](const FVector2f& A, const FVector2f& B) { FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), TArray<FVector2f>({ A, B }), ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, .45f), true, 1.5f); };
			for (int32 i = 1; i < 3; i++)
			{
				const float Share = static_cast<float>(i) / 3.f;
				Line(FVector2f(X * Share, 0.f), FVector2f(X * Share, Y));
				Line(FVector2f(0.f, Y * Share), FVector2f(X, Y * Share));
			}
			return Layer;
		}

	private:
		TSharedPtr<QML::Director> D;
	};

	// Street plan with every shop, the one you are heading for, and you. North on it is ahead on the town map.
	class STownPlan : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(STownPlan) {}
			SLATE_ARGUMENT(TSharedPtr<QML::Director>, Director)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs) { D = InArgs._Director; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(480.0, 300.0); }
		virtual bool ComputeVolatility() const override { return true; }
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const override
		{
			if (!D || !D->roam)
			{
				return Layer;
			}
			const QML::World& W = QML::TheWorld();
			const float X0 = W.rows.front(), X1 = W.rows.back(), Y0 = W.cols.front(), Y1 = W.cols.back(), Scale = .315f;
			const auto Spot = [&](float X, float Y) { return FVector2f(282.f + Y * Scale, 137.f - X * Scale); };
			const auto Line = [&](const FVector2f& A, const FVector2f& B, const FLinearColor& C, float Width) { FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), TArray<FVector2f>({ A, B }), ESlateDrawEffect::None, C, true, Width); };
			Line(FVector2f(0.f, 150.f), FVector2f(480.f, 150.f), Colour(TEXT("#0d3a58"), .9f), 300.f);
			Layer++;
			for (int32 i = -24; i < 23; i++) // the island, in strips
			{
				const float Up = (static_cast<float>(i) + .5f) * 20.5f;
				float From = 0.f;
				bool bLand = false;
				for (float Y = -930.f; Y <= 540.f; Y += 14.f)
				{
					const bool bNow = Y < 526.f && QML::Inland(Up, Y) > 0.f;
					if (bNow && !bLand) { From = Y; }
					if (!bNow && bLand) { Line(Spot(Up, From), Spot(Up, Y), Colour(TEXT("#2c5a3c")), 20.5f * Scale + 1.f); }
					bLand = bNow;
				}
			}
			Layer++;
			for (const QML::Loop& End : W.loops) // the streets run out to a loop round a palm
			{
				const FVector2f Middle = Spot(End.at.x, End.at.y);
				Line(Spot(End.at.x - End.out.x * QML::LoopOut, End.at.y - End.out.y * QML::LoopOut), Middle, Colour(TEXT("#5a4f8c")), 4.f);
				Line(Middle - FVector2f(4.f, 0.f), Middle + FVector2f(4.f, 0.f), Colour(TEXT("#5a4f8c")), 8.f);
				Line(Middle - FVector2f(1.5f, 0.f), Middle + FVector2f(1.5f, 0.f), Colour(TEXT("#6fd06a")), 3.f);
			}
			{ // the speedway, the airport and the park
				TArray<FVector2f> Ring;
				for (int32 i = 0; i <= 40; i++) { const QML::V3 P = QML::OvalAt(QML::OvalLap * static_cast<float>(i) / 40.f, 0.f); Ring.Add(Spot(P.x, P.y)); }
				FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Ring, ESlateDrawEffect::None, Colour(Amber), true, 5.f);
				Line(Spot(X0, W.cols[3]), Spot(QML::OvalX + QML::OvalR, W.cols[3]), Colour(TEXT("#5a4f8c")), 4.f);
				for (const float X : { QML::WestRoad, QML::AirRoad }) { Line(Spot(X, Y0), Spot(X, QML::AirY0 - 30.f), Colour(TEXT("#5a4f8c")), 4.f); }
				Line(Spot(QML::EastRoad, QML::DragFrom), Spot(QML::EastRoad, QML::AirY0 - 30.f), Colour(TEXT("#5a4f8c")), 4.f);
				Line(Spot(X1, QML::CrossRoad), Spot(QML::EastRoad, QML::CrossRoad), Colour(TEXT("#5a4f8c")), 4.f);
				Line(Spot(192.f, -515.f), Spot(192.f, -690.f), Colour(TEXT("#7c7a86")), 200.f * Scale);
				Line(Spot(QML::AirX0, QML::RunwayY), Spot(QML::AirX1, QML::RunwayY), FLinearColor::White, 12.f);
				Line(Spot(27.5f, QML::ParkLand.y0), Spot(27.5f, QML::ParkLand.y1), Colour(TEXT("#4fae4a")), 112.f * Scale);
				Line(Spot(27.5f, 195.f), Spot(27.5f, 265.f), Colour(TEXT("#3f9fc0")), 40.f * Scale);
			}
			for (const float Y : { W.cols[1], W.cols[5] }) { Line(Spot(X1, Y), Spot(QML::DragX, Y), Colour(TEXT("#5a4f8c")), 4.f); }
			Line(Spot(QML::DragX, QML::DragFrom), Spot(QML::DragX, QML::DragTo), Colour(Amber), 5.f); // the drag strip
			for (size_t i = 0; i < W.docks.size(); i++) // a pier and a ferry at each end
			{
				const QML::Dock& Pier = W.docks[i];
				Line(Spot(Pier.x, Pier.street), Spot(Pier.x, Pier.end), Colour(TEXT("#5a4f8c")), 5.f);
				const float Boat = Pier.Berth().y + Pier.out * D->roam->atSea[i];
				Line(Spot(Pier.x, Boat - 26.f), Spot(Pier.x, Boat + 26.f), FLinearColor::White, 8.f);
			}
			Layer++;
			for (const float X : W.rows) { Line(Spot(X, Y0), Spot(X, Y1), Colour(TEXT("#5a4f8c")), 5.f); }
			for (const float Y : W.cols) { Line(Spot(X0, Y), Spot(X1, Y), Colour(TEXT("#5a4f8c")), 5.f); }
			Layer++;
			const auto Dot = [&](const FVector2f& P, float Size, const FLinearColor& C) { Line(P - FVector2f(Size, 0.f), P + FVector2f(Size, 0.f), C, Size * 2.f); };
			for (const QML::Stop& S : W.stops)
			{
				const QML::PlaceDef* Def = QML::Find(QML::Places, S.id);
				if (S.id == D->roam->target)
				{
					Dot(Spot(S.park.x, S.park.y), 9.f, FLinearColor::White);
					Layer++;
				}
				Dot(Spot(S.park.x, S.park.y), 5.f, Colour(Def ? Str(std::string(Def->hex)) : FString(Cyan)));
			}
			Layer++;
			const QML::Roam& R = *D->roam;
			const FVector2f Me = Spot(R.pos.x, R.pos.y), Nose(FMath::Sin(R.yaw), -FMath::Cos(R.yaw)), Side(-Nose.Y, Nose.X);
			for (const float Width : { 7.f, 3.5f })
			{
				const FLinearColor C = Width > 5.f ? Colour(Night) : Colour(Hot);
				Line(Me + Nose * 11.f, Me - Nose * 7.f + Side * 7.f, C, Width);
				Line(Me + Nose * 11.f, Me - Nose * 7.f - Side * 7.f, C, Width);
				Line(Me - Nose * 7.f + Side * 7.f, Me - Nose * 7.f - Side * 7.f, C, Width);
				Layer++;
			}
			return Layer;
		}

	private:
		TSharedPtr<QML::Director> D;
	};
}

/* ---- small helpers ---- */
void SQmlUI::Slider(const FString& Name, double Low, double High, int32 Places, const FString& Unit, TFunction<double()> Get, TFunction<void(double)> Set, FAct Done)
{
	Add(SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(210.f)[ Text(Name, 15, Ink, true) ] ]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(SBox).HeightOverride(40.f)
			[
				SNew(SQmlLevel)
				.Value([Get, Low, High]() { return static_cast<float>((Get() - Low) / (High - Low)); })
				.Set([Set, Low, High](float Share) { Set(Low + (High - Low) * Share); })
				.Done(Done)
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(96.f)
			[
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)).ColorAndOpacity(Colour(Cyan)).Text_Lambda([Get, Places, Unit]() { return FText::FromString(Str(Get(), Places) + Unit); })
			]
		], 4.f);
}

/* ---- looks ---- */
void SQmlUI::Looks()
{
	if (Shelf == TEXT("Body parts")) { BodyParts(); }
	else if (Shelf == TEXT("Paint")) { PaintShop(); }
	else if (Shelf == TEXT("Wheels")) { Wheels(); }
	else { VinylShop(); }
}

void SQmlUI::BodyParts()
{
	const QML::CarState& C = K().Car();
	Note(TEXT("Bought parts stay with the car, so you can swap them back any time."));
	for (int32 Slot = 0; Slot < QML::KitSlots; Slot++)
	{
		Head(Str(std::string(QML::KitTitles[Slot])));
		if (Slot == QML::BlowerKit && !QML::KindOf(C).blown)
		{
			Note(TEXT("Needs a supercharged engine. Swap one in under Engines, or buy a boost stage under Upgrades and pick Supercharger."));
			continue;
		}
		for (int32 i = 0; i < static_cast<int32>(QML::Kits[Slot].size()); i++)
		{
			const QML::KitDef& Def = QML::Kits[Slot][i];
			const bool bHave = Def.mult <= 0 || K().HasLook("kit" + std::to_string(Slot) + ":" + std::to_string(i));
			Row(Str(std::string(Def.n)), Str(std::string(Def.note)), Sale(C.kit[Slot] == i, bHave, Def.lv, QML::MultCost(C, Def.mult), [this, Slot, i]() { Changed(K().FitKit(Slot, i)); }));
		}
	}
	Head(TEXT("Spoiler"));
	TArray<FChoice> List;
	for (int32 i = 0; i < static_cast<int32>(QML::Wings.size()); i++)
	{
		List.Add(Choose(Str(std::string(QML::Wings[i].n)), true, [this, i]() { K().Car().wing = i; Changed(true); }, C.wing == i));
	}
	Options(List);
}

void SQmlUI::PaintShop()
{
	const QML::CarState& C = K().Car();
	Head(TEXT("Color"));
	Swatches(QML::Paints, C.paint, [this](const std::string& Hex) { K().Car().paint = Hex; Changed(true); });
	Head(TEXT("Paint type"));
	for (int32 i = 0; i < static_cast<int32>(QML::Finishes.size()); i++)
	{
		const QML::KitDef& Def = QML::Finishes[i];
		Row(Str(std::string(Def.n)), Str(std::string(Def.note)), Sale(C.finish == i, Def.mult <= 0 || K().HasLook("finish:" + std::to_string(i)), Def.lv, QML::MultCost(C, Def.mult), [this, i]() { Changed(K().FitFinish(i)); }));
	}
	if (!QML::BikeKind(C.id)) { Head(TEXT("Window tint"), Cyan, TEXT("Fitted to the side and rear glass. Dark films stay at 35% on the windshield.")); }
	for (int32 i = 0; i < (QML::BikeKind(C.id) ? 0 : static_cast<int32>(QML::Tints.size())); i++)
	{
		const QML::KitDef& Def = QML::Tints[i];
		Row(Str(std::string(Def.n)), Str(std::string(Def.note)), Sale(C.tint == i, Def.mult <= 0 || K().HasLook("tint:" + std::to_string(i)), Def.lv, QML::MultCost(C, Def.mult), [this, i]() { Changed(K().FitTint(i)); }));
	}
	Head(TEXT("Stripes"));
	TArray<FChoice> List;
	for (const TCHAR* Name : { TEXT("None"), TEXT("Single"), TEXT("Double") })
	{
		const int32 i = List.Num();
		List.Add(Choose(FString(Name), true, [this, i]() { K().Car().stripe = i; Changed(true); }, C.stripe == i));
	}
	Options(List);
}

void SQmlUI::Wheels()
{
	const QML::CarState& C = K().Car();
	Head(TEXT("Color"));
	Swatches(QML::Rims, C.rim, [this](const std::string& Hex) { K().Car().rim = Hex; Changed(true); });
	Head(TEXT("Style"));
	TArray<FChoice> List;
	for (int32 i = 0; i < static_cast<int32>(QML::RimStyles.size()); i++)
	{
		const QML::KitDef& Def = QML::RimStyles[i];
		FChoice Buy = Sale(C.rimStyle == i, Def.mult <= 0 || K().HasLook("rim:" + std::to_string(i)), Def.lv, QML::MultCost(C, Def.mult), [this, i]() { Changed(K().FitRims(i)); });
		Buy.Name = Str(std::string(Def.n)) + TEXT("\n") + Buy.Name;
		List.Add(Buy);
	}
	if (!QML::BikeKind(C.id)) { Options(List, 236.f, 84.f); }
	else { Note(TEXT("This one keeps its own wheels: only the color changes.")); }
}

void SQmlUI::VinylShop()
{
	const std::vector<QML::Decal>& All = K().Car().decals;
	const int32 Count = static_cast<int32>(All.size());
	Sticker = FMath::Clamp(Sticker, 0, FMath::Max(0, Count - 1));
	Head(TEXT("On this car"), Cyan, FString::Printf(TEXT("%d of %d"), Count, QML::MostDecals));
	if (Count == 0)
	{
		Note(TEXT("Nothing yet. Pick a design below, then place it, size it, turn it and color it."));
	}
	TArray<FChoice> List;
	for (int32 i = 0; i < Count; i++)
	{
		List.Add(Choose(FString::Printf(TEXT("%d  "), i + 1) + Str(std::string(QML::Vinyls[All[i].art].n)), true, [this, i]() { Sticker = i; }, Sticker == i));
	}
	if (Count > 0)
	{
		Options(List, 188.f, 54.f);
		const QML::Decal& Now = All[Sticker];
		const auto Edit = [this](TFunction<void(QML::Decal&)> Do) { std::vector<QML::Decal>& L = K().Car().decals; if (Sticker < static_cast<int32>(L.size())) { Do(L[Sticker]); bCarDirty = true; } };
		const auto Read = [this](double QML::Decal::* Field) { return [this, Field]() { const std::vector<QML::Decal>& L = K().Car().decals; return Sticker < static_cast<int32>(L.size()) ? L[Sticker].*Field : 0.0; }; };
		const auto Save = [this]() { D->wantSave = true; };
		TArray<FChoice> Spots;
		for (int32 i = 0; i < 6; i++)
		{
			Spots.Add(Choose(FString(UTF8_TO_TCHAR(QML::VinylPlaces[i])), true, [this, i, Edit]() { Edit([i](QML::Decal& X) { X.place = i; }); Changed(false); }, Now.place == i));
		}
		Head(TEXT("Where"));
		Options(Spots, 150.f, 50.f);
		const auto Bar = [&](const TCHAR* Name, double Low, double High, int32 Places, const TCHAR* Unit, double QML::Decal::* Field) { Slider(FString(Name), Low, High, Places, FString(Unit), Read(Field), [Edit, Field](double V) { Edit([Field, V](QML::Decal& X) { X.*Field = V; }); }, Save); };
		Bar(TEXT("Forward"), -1, 1, 2, TEXT(""), &QML::Decal::x);
		Bar(TEXT("Up"), -1, 1, 2, TEXT(""), &QML::Decal::y);
		Bar(TEXT("Size"), .1, 1.5, 2, TEXT(""), &QML::Decal::size);
		Bar(TEXT("Turn"), -180, 180, 0, TEXT(" deg"), &QML::Decal::turn);
		if (QML::Vinyls[Now.art].number)
		{
			Slider(TEXT("Number"), 0, 99, 0, FString(), [this]() { const std::vector<QML::Decal>& L = K().Car().decals; return Sticker < static_cast<int32>(L.size()) ? static_cast<double>(L[Sticker].num) : 0.0; }, [Edit](double V) { Edit([V](QML::Decal& X) { X.num = QML::RoundInt(V); }); }, Save);
		}
		Swatches(QML::Paints, Now.hex, [this, Edit](const std::string& Hex) { Edit([Hex](QML::Decal& X) { X.hex = Hex; }); Changed(false); });
		const auto Swap = [this](int32 By) { return [this, By]() { std::vector<QML::Decal>& L = K().Car().decals; const int32 To = Sticker + By; if (To >= 0 && To < static_cast<int32>(L.size())) { std::swap(L[Sticker], L[To]); Sticker = To; Changed(true); } }; };
		Options({ Choose(TEXT("Bring forward"), Sticker < Count - 1, Swap(1)), Choose(TEXT("Send back"), Sticker > 0, Swap(-1)), Choose(TEXT("Peel off"), true, [this]() { K().DropDecal(Sticker); Changed(true); }) }, 200.f, 54.f);
	}
	Head(TEXT("Add a design"), Cyan, Count >= QML::MostDecals ? FString(TEXT("This car is full. Peel one off first.")) : Cash(QML::DecalCost) + TEXT(" each"));
	TArray<FChoice> Shop;
	for (int32 i = 0; i < static_cast<int32>(QML::Vinyls.size()); i++)
	{
		Shop.Add(Choose(Str(std::string(QML::Vinyls[i].n)), Count < QML::MostDecals && K().S.cash >= QML::DecalCost, [this, i]() { if (K().AddDecal(i)) { Sticker = static_cast<int32>(K().Car().decals.size()) - 1; Changed(true); } }));
	}
	Options(Shop, 188.f, 54.f);
}

/* ---- photo mode ---- */
void SQmlUI::PhotoPage()
{
	D->StartPhoto();
	QML::Photo& P = D->photo;
	Options({ Choose(TEXT("Save picture"), true, [this]() { SavePicture(); }, true), Choose(TEXT("Hide menus"), true, [this]() { D->photo.clean = true; }), Choose(TEXT("Pictures folder"), true, []() { FPlatformProcess::ExploreFolder(*FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir())); }), Choose(TEXT("Reset camera"), true, [this]() { QML::Photo Fresh; Fresh.on = true; Fresh.place = D->photo.place; Fresh.light = D->photo.light; Fresh.hero = D->photo.hero; Fresh.pose = D->photo.pose; D->photo = Fresh; D->SetPhoto(); }) }, 236.f, 60.f);
	Note(TEXT("Drag the picture to look around, drag with the right button to slide, and use the wheel to zoom."));
	const auto Pick = [this](const TCHAR* Title, const TArray<FString>& Names, int32 Now, int QML::Photo::* Field, bool bScene, float Width)
	{
		Head(FString(Title));
		TArray<FChoice> List;
		for (int32 i = 0; i < Names.Num(); i++)
		{
			List.Add(Choose(Names[i], true, [this, Field, i, bScene]() { D->photo.*Field = i; if (bScene) { D->SetPhoto(); } }, Now == i));
		}
		Options(List, Width, 50.f);
	};
	const auto Names = [](const char* const* From, int32 Count) { TArray<FString> L; for (int32 i = 0; i < Count; i++) { L.Add(FString(UTF8_TO_TCHAR(From[i]))); } return L; };
	const auto Bar = [this](const TCHAR* Name, double Low, double High, int32 Places, const TCHAR* Unit, float QML::Photo::* Field) { Slider(FString(Name), Low, High, Places, FString(Unit), [this, Field]() { return static_cast<double>(D->photo.*Field); }, [this, Field](double V) { D->photo.*Field = static_cast<float>(V); }); };
	Pick(TEXT("Place"), Names(QML::PhotoPlaces, 9), P.place, &QML::Photo::place, true, 188.f);
	if (P.place != 0 && P.place != 8)
	{
		Pick(TEXT("Time of day"), { TEXT("Day"), TEXT("Dusk"), TEXT("Night") }, P.light, &QML::Photo::light, true, 188.f);
	}
	Head(TEXT("Camera"));
	Bar(TEXT("Around"), 0, 360, 0, TEXT(" deg"), &QML::Photo::yaw);
	Bar(TEXT("Height"), -5, 85, 0, TEXT(" deg"), &QML::Photo::pitch);
	Bar(TEXT("Distance"), 1, 25, 1, TEXT(" m"), &QML::Photo::dist);
	Bar(TEXT("Zoom (lens)"), 10, 110, 0, TEXT(" deg"), &QML::Photo::fov);
	Bar(TEXT("Tilt"), -45, 45, 0, TEXT(" deg"), &QML::Photo::roll);
	Bar(TEXT("Aim forward"), -6, 6, 1, TEXT(" m"), &QML::Photo::x);
	Bar(TEXT("Aim sideways"), -6, 6, 1, TEXT(" m"), &QML::Photo::y);
	Bar(TEXT("Aim up"), 0, 5, 1, TEXT(" m"), &QML::Photo::z);
	Head(TEXT("Car and driver"));
	const auto Toggle = [this](const TCHAR* Name, bool bOn, FAct Act) { return Choose(FString(Name), true, Act, bOn); };
	Options({ Toggle(TEXT("Doors"), D->openDoors, [this]() { D->openDoors = !D->openDoors; }), Toggle(TEXT("Hood"), D->openHood, [this]() { D->openHood = !D->openHood; }), Toggle(TEXT("Trunk"), D->openTrunk, [this]() { D->openTrunk = !D->openTrunk; }), Toggle(TEXT("Turntable"), P.spin, [this]() { D->photo.spin = !D->photo.spin; }), Toggle(TEXT("Me in the shot"), P.hero, [this]() { D->photo.hero = !D->photo.hero; D->SetPhoto(); }) }, 180.f, 50.f);
	Bar(TEXT("Turn the car"), 0, 360, 0, TEXT(" deg"), &QML::Photo::turn);
	Bar(TEXT("Front wheels"), -1, 1, 2, TEXT(""), &QML::Photo::wheels);
	if (P.hero)
	{
		Pick(TEXT("Pose"), Names(QML::PhotoPoses, 4), P.pose, &QML::Photo::pose, true, 188.f);
	}
	Pick(TEXT("Filter"), Names(QML::PhotoFilters, 9), P.filter, &QML::Photo::filter, false, 188.f);
	Head(TEXT("Picture"));
	Bar(TEXT("Background blur"), 0, 1, 2, TEXT(""), &QML::Photo::blur);
	Bar(TEXT("Focus"), -5, 15, 1, TEXT(" m"), &QML::Photo::focus);
	Bar(TEXT("Brightness"), -3, 3, 1, TEXT(""), &QML::Photo::bright);
	Bar(TEXT("Contrast"), .5, 1.6, 2, TEXT(""), &QML::Photo::contrast);
	Bar(TEXT("Color"), 0, 2, 2, TEXT(""), &QML::Photo::colour);
	Bar(TEXT("Glow"), 0, 3, 1, TEXT(""), &QML::Photo::bloom);
	Bar(TEXT("Dark edges"), 0, 1.5, 2, TEXT(""), &QML::Photo::edge);
	Options({ Toggle(TEXT("Grid lines"), P.grid, [this]() { D->photo.grid = !D->photo.grid; }) }, 188.f, 50.f);
}

TSharedRef<SWidget> SQmlUI::PhotoStage()
{
	const auto Orbit = [this](FVector2f By)
	{
		QML::Photo& P = D->photo;
		P.yaw += By.X * .25f;
		P.yaw += P.yaw < 0.f ? 360.f : P.yaw >= 360.f ? -360.f : 0.f;
		P.pitch = FMath::Clamp(P.pitch + By.Y * .2f, -5.f, 85.f);
	};
	const auto Pan = [this](FVector2f By)
	{
		QML::Photo& P = D->photo;
		const float A = FMath::DegreesToRadians(P.yaw), Pace = P.dist * .0013f;
		P.x = FMath::Clamp(P.x - FMath::Sin(A) * By.X * Pace, -6.f, 6.f);
		P.y = FMath::Clamp(P.y + FMath::Cos(A) * By.X * Pace, -6.f, 6.f);
		P.z = FMath::Clamp(P.z + By.Y * Pace, 0.f, 5.f);
	};
	return SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SThirds).Director(D) ]
		+ SOverlay::Slot()[ SNew(SQmlDrag).Drag(Orbit).Slide(Pan).Roll([this](float Notches) { D->photo.dist = FMath::Clamp(D->photo.dist * (1.f - Notches * .08f), 1.f, 25.f); }) ];
}

TSharedRef<SWidget> SQmlUI::PhotoClean()
{
	return SNew(SOverlay)
		+ SOverlay::Slot()[ PhotoStage() ]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 24.f, 40.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(180.f).HeightOverride(56.f)[ Button(TEXT("Save picture"), [this]() { SavePicture(); }, true, true, 14) ] ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(10.f, 0.f, 0.f, 0.f)[ SNew(SBox).WidthOverride(180.f).HeightOverride(56.f)[ Button(TEXT("Show menus"), [this]() { D->photo.clean = false; }, false, true, 14) ] ]
		];
}

// The view centers itself for a moment first. Unreal leaves the menus out of the picture.
void SQmlUI::SavePicture()
{
	Shutter = 14;
}

void SQmlUI::Expose()
{
	const FString Name = TEXT("Quarter Mile ") + FDateTime::Now().ToString(TEXT("%Y-%m-%d %H%M%S")) + TEXT(".png");
	FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ScreenShotDir(), Name), false, false);
	if (!D->photo.clean)
	{
		K().notice = "Picture saved. Pictures folder opens the place it went.";
		bDirty = true;
	}
}

/* ---- settings ---- */
void SQmlUI::SoundSettings()
{
	Row(TEXT("Sound"), FString(), Choose(K().S.mute ? TEXT("Off") : TEXT("On"), true, [this]() { K().S.mute = !K().S.mute; Changed(false); }, !K().S.mute));
	const TCHAR* const Names[] = { TEXT("Everything"), TEXT("Engines"), TEXT("Music"), TEXT("Effects and crowd"), TEXT("Track announcer") };
	Head(TEXT("Volume"));
	for (int32 i = 0; i < 5; i++)
	{
		Slider(Names[i], 0, 10, 0, FString(), [this, i]() { return static_cast<double>(K().S.vol[i]); }, [this, i](double V) { K().S.vol[i] = QML::RoundInt(V); }, [this]() { D->wantSave = true; });
	}
	Note(TEXT("Engines sound like what is in them: size, cylinders, camshaft, exhaust stage, turbo or supercharger. Hold Rev it on the car card to hear yours."));
	Note(TEXT("The announcer talks over the loudspeakers at the drag strip. Set him to 0 to turn off his voice and captions."));
	Note(TEXT("The garage, your home, the town and each dealer have their own music."));
}

FString SQmlUI::KeyName(int32 Action) const
{
	for (int32 i = 0; i < 2; i++)
	{
		const std::string& Name = K().S.keys[Action * 2 + i];
		if (Name != "-")
		{
			return FKey(FName(*Str(Name))).GetDisplayName().ToString();
		}
	}
	return TEXT("(no key)");
}

void SQmlUI::KeySettings()
{
	Note(Binding >= 0 ? TEXT("Press the key or controller button you want for this.") : TEXT("Pick a box, then press a key or a controller button. Each action can have two."), Binding >= 0 ? Amber : Dim);
	if (Binding >= 0)
	{
		Options({ Choose(TEXT("Cancel"), true, [this]() { Binding = -1; }), Choose(TEXT("Leave it empty"), true, [this]() { K().S.keys[Binding] = "-"; Binding = -1; Changed(false); }) }, 220.f, 54.f);
	}
	for (int32 i = 0; i < QML::KeyActions; i++)
	{
		if (i == QML::KeyGas) { Head(TEXT("Drag race")); }
		if (i == QML::KeyLeft) { Head(TEXT("Both")); }
		if (i == QML::KeyDriveGas) { Head(TEXT("Underground and town")); }
		if (i == QML::KeyCamera) { Head(TEXT("Other")); }
		TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
		Line->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)[ Text(FString(UTF8_TO_TCHAR(QML::KeyTitles[i])), 16, Ink, true) ];
		for (int32 k = 0; k < 2; k++)
		{
			const int32 Box = i * 2 + k;
			const std::string& Name = K().S.keys[Box];
			const FString Shown = Binding == Box ? FString(TEXT("Press a key")) : Name == "-" ? FString(TEXT("empty")) : FKey(FName(*Str(Name))).GetDisplayName().ToString();
			Line->AddSlot().AutoWidth().Padding(12.f, 0.f, 0.f, 0.f)[ SNew(SBox).WidthOverride(230.f).HeightOverride(48.f)[ Button(Shown, [this, Box]() { Binding = Box; }, Binding == Box, true, 14) ] ];
		}
		Add(Panel(Card, 1.f, FMargin(20.f, 8.f), Line), 8.f);
	}
	Row(TEXT("Standard keys"), TEXT("Puts every key back the way it came."), Choose(TEXT("Reset"), true, [this]() { K().S.keys = QML::StockKeys(); Binding = -1; Changed(false); }));
}

// one key can do different things in a drag race and on the streets, but only one thing in each
void SQmlUI::Bind(const FString& Key)
{
	const auto Used = [](int32 Action) { return Action <= QML::KeyNitro ? 1 : Action <= QML::KeyRight || Action == QML::KeyCamera || Action == QML::KeySkip ? 3 : 2; };
	const std::string Name(TCHAR_TO_UTF8(*Key));
	std::vector<std::string>& Keys = K().S.keys;
	for (int32 i = 0; i < static_cast<int32>(Keys.size()); i++)
	{
		if (Keys[i] == Name && (Used(i / 2) & Used(Binding / 2)))
		{
			Keys[i] = "-";
		}
	}
	Keys[Binding] = Name;
	Binding = -1;
	Changed(false);
}

/* ---- town ---- */
void SQmlUI::OpenPlace(const std::string& Id)
{
	const QML::PlaceDef* Def = QML::Find(QML::Places, Id);
	Spot = Id;
	const std::string List = Def && std::string(Def->kind) == "go" ? std::string(Def->list) : std::string();
	if (List.empty()) { Open(TEXT("World")); }
	else if (List == "life") { Open(TEXT("Life"), TEXT("Home")); }
	else if (List == "ladder") { Open(TEXT("Racing"), TEXT("Ladder")); }
	else if (List == "tune") { Open(TEXT("Garage"), TEXT("Tuning")); }
	else { Open(TEXT("Dealer"), List == "dealer" ? TEXT("New cars") : List == "used" ? TEXT("Used lot") : TEXT("Black market")); }
}

void SQmlUI::EnterShop()
{
	if (D->Ferry()) { return; }
	if (D->Park())
	{
		OpenPlace(K().S.life.place);
	}
}

QML::Song SQmlUI::Tune() const
{
	using QML::Song;
	const FString P = SubPage();
	if (K().S.life.over || K().S.life.jail) { return Song::None; }
	if (P == TEXT("New cars")) { return Lot == "ridgewell" ? Song::Ridgewell : Lot == "harlan" ? Song::Harlan : Lot == "brackmoor" ? Song::Brackmoor : Song::Novaro; }
	if (P == TEXT("Used lot")) { return Song::Used; }
	if (P == TEXT("Black market")) { return Song::Alley; }
	if (P == TEXT("Legal jobs")) { return Song::Office; }
	if (P == TEXT("Illegal jobs")) { return Song::Cartel; }
	if (P == TEXT("Car theft")) { return Song::Heist; }
	if (Tab == TEXT("Life")) { return Song::Home; }
	if (Tab == TEXT("World")) { return Song::Town; }
	return Song::Garage;
}

TSharedRef<SWidget> SQmlUI::RoamHud()
{
	const auto Goal = [this]()
	{
		if (!D->roam) { return FString(); }
		const QML::Stop* S = QML::TheWorld().At(D->roam->target);
		const QML::PlaceDef* Def = S ? QML::Find(QML::Places, S->id) : nullptr;
		if (!Def) { return FString(TEXT("Free drive")); }
		const QML::V3 Off = S->park - D->roam->pos;
		return Str(std::string(Def->n)) + FString::Printf(TEXT("   %d m"), QML::RoundInt(FMath::Sqrt(QML::Dot(Off, Off))));
	};
	const auto Next = [this]()
	{
		if (!D->roam) { return; }
		const std::vector<QML::Stop>& All = QML::TheWorld().stops;
		size_t At = 0;
		while (At < All.size() && All[At].id != D->roam->target) { At++; }
		D->roam->target = At + 1 < All.size() ? All[At + 1].id : At >= All.size() ? All[0].id : std::string();
	};
	const auto Tool = [this](const TCHAR* Name, FAct Act) { return SNew(SBox).WidthOverride(127.f).HeightOverride(54.f)[ Button(FString(Name), Act, false, true, 14) ]; };
	return SNew(SOverlay)
		+ SOverlay::Slot()[ K().S.buttons ? Pads(true, false) : TSharedRef<SWidget>(SNew(SOverlay)) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(36.f, 24.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Black", 30)).ShadowOffset(FVector2D(3.0, 3.0)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, .8f)).ColorAndOpacity(FLinearColor::White).Text_Lambda([Goal]() { return FText::FromString(Goal()); }) ]
			+ SVerticalBox::Slot().AutoHeight()[ Text(FString::Printf(TEXT("Day %d,  "), K().S.life.day) + Str(QML::ClockText(K().Hour())), 18, Ink, true) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
			[
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Black", 22)).ShadowOffset(FVector2D(2.0, 2.0)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, .8f)).ColorAndOpacity(Colour(Bad))
				.Text_Lambda([this]()
				{
					if (!D->roam || !D->roam->wanted) { return FText::GetEmpty(); }
					return FText::FromString(FString::Printf(TEXT("WANTED %d of 5"), D->roam->wanted) + (D->roam->busted > .05f ? TEXT("   KEEP MOVING!") : D->roam->calm > 1.f ? TEXT("   out of sight...") : TEXT("")));
				})
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f)[ Feed() ]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(36.f, 24.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ SNew(SBox).WidthOverride(400.f).HeightOverride(230.f)[ SNew(STownPlan).Director(D) ] ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ Tool(TEXT("Next shop"), Next) ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(9.f, 0.f)[ Tool(TEXT("Camera"), [this]() { D->NextView(); }) ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 9.f, 0.f)[ K().Car().chute > 0 ? Tool(TEXT("Parachute"), [this]() { D->PullChute(); }) : TSharedRef<SWidget>(SNew(SBox)) ]
				+ SHorizontalBox::Slot().AutoWidth()[ Tool(TEXT("Menu"), [this]() { D->LeaveRoam(); }) ]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Black", 96)).ShadowOffset(FVector2D(4.0, 4.0)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, .8f)).ColorAndOpacity(Colour(Bad))
			.Text_Lambda([this]() { return D->roam && D->roam->jailed ? FText::FromString(TEXT("BUSTED")) : D->roam && D->roam->wrecked > 0.f ? FText::FromString(TEXT("WRECKED")) : FText::GetEmpty(); })
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 150.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(520.f).HeightOverride(84.f)
			.Visibility_Lambda([this]() { return !D->Offer().empty() ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				SNew(SButton).ButtonStyle(Style(Cyan)).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(8.f))
				.OnClicked_Lambda([this]() { EnterShop(); return FReply::Handled(); })
				[
					SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Black", 22)).ColorAndOpacity(Colour(Night)).Text_Lambda([this, Key = KeyName(QML::KeyUse)]()
					{
						const std::string What = D->Offer();
						return What.empty() ? FText::GetEmpty() : FText::FromString(Str(What) + TEXT("  (") + Key + TEXT(")"));
					})
				]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 24.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Tacho() ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 10.f, 0.f)[ SNew(SBox).WidthOverride(220.f)[ Gauge(TEXT("Your car"), [this]() { return D->roam ? D->roam->hp / 100.f : 0.f; }, [this]() { const float Hp = D->roam ? D->roam->hp : 0.f; return Colour(Hp < 30.f ? Bad : Hp < 60.f ? Amber : Good); }) ] ]
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(220.f)[ Gauge(TEXT("Nitrous"), [this]() { return D->roam && D->roam->h.nitro > 0 ? D->roam->nos / static_cast<float>(D->roam->h.nitro) : 0.f; }, []() { return Colour(Cyan); }) ] ]
			]
		];
}
