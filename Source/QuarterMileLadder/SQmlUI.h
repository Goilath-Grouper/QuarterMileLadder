#pragma once

#include "CoreMinimal.h"
#include "Game/QmlDirector.h"
#include "Game/QmlShift.h"
#include "Game/QmlStyle.h"
#include "Game/QmlSynth.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class SScrollBox;
class SVerticalBox;

struct FQmlChoice
{
	FString Name;
	bool bOn = false;
	bool bEnabled = true;
	TFunction<void()> Act;
};

// Every menu and the race display, written in Slate and laid out for a 1920 x 1080 screen.
// one car's curves on the dyno sheet
struct FDynoLine
{
	TArray<float> Hp, Torque;
	double PeakHp = 0, PeakTorque = 0, HpAt = 0, TorqueAt = 0, Redline = 1;
};

class SQmlUI : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SQmlUI) : _MissingMaterials(false) {}
		SLATE_ARGUMENT(TSharedPtr<QML::Director>, Director)
		SLATE_ARGUMENT(bool, MissingMaterials)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	bool IsGasHeld() const { return bGas; }
	const QML::Controls& Wheel() const { return Touch; }
	bool IsPicking() const { return !Picking.pins.empty(); }
	void SetPin();
	bool IsWorking() const { return Duty.game != nullptr && bOnDuty && !Duty.over; }
	QML::Duty& Work_() { return Duty; }
	bool IsBinding() const { return Binding >= 0; }
	void Bind(const FString& Key);
	bool IsRevving() const { return bRev || DynoAt >= 0.f; }
	float Pull() const { return DynoAt; } // how far through a dyno pull, or below zero
	void EnterShop();
	QML::Song Tune() const;

private:
	using FAct = TFunction<void()>;
	using FChoice = FQmlChoice;

	// building blocks
	const FSlateBrush* Brush(const FString& Hex, float Alpha = 1.f, float Radius = 12.f);
	const FButtonStyle* Style(const FString& Hex);
	TSharedRef<SWidget> Text(const FString& S, int32 Size, const FString& Hex, bool bBold = false, ETextJustify::Type Align = ETextJustify::Left, bool bWrap = false);
	TSharedRef<SWidget> Button(const FString& S, FAct Act, bool bOn = false, bool bEnabled = true, int32 Size = 16, const FString& Hex = FString());
	TSharedRef<SWidget> Panel(const FString& Hex, float Alpha, const FMargin& Pad, const TSharedRef<SWidget>& Inside);
	TSharedRef<SWidget> Gauge(const FString& Name, TFunction<float()> Value, TFunction<FLinearColor()> Fill);
	TSharedRef<SWidget> Press(const FString& Name, const TSharedRef<SWidget>& Picture, FAct Down, FAct Up);
	TSharedRef<SWidget> Control(const FString& Name, int32 Part, FAct Down, FAct Up);
	FVector2f PadExtent(int32 Item) const;
	FVector2f PadCorner(int32 Item) const;
	TSharedRef<SWidget> Pad(int32 Item);
	TSharedRef<SWidget> Pads(bool bStreet, bool bMoving);
	TSharedRef<SWidget> Arrange();
	TSharedRef<SWidget> Tacho();
	TSharedRef<SWidget> Feed();
	TSharedRef<SWidget> Caption();

	// pieces of a menu page
	void Add(const TSharedRef<SWidget>& W, float Top = 10.f);
	void Head(const FString& S, const FString& Hex = TEXT("#22e5ff"), const FString& Note = FString());
	void Note(const FString& S, const FString& Hex = TEXT("#b0a5d0"));
	void Row(const FString& Title, const FString& Sub, const FChoice& Main, const FString& TitleHex = TEXT("#ffffff"), int32 Dots = -1, const FChoice& Extra = FChoice());
	void Options(const TArray<FChoice>& List, float Width = 220.f, float Height = 64.f);
	void Swatches(const std::vector<std::string>& Colours, const std::string& Current, TFunction<void(const std::string&)> Pick);
	FChoice Sale(bool bFitted, bool bHave, int32 Level, int32 Cost, FAct Act) const;

	TSharedRef<SWidget> Menu();
	TSharedRef<SWidget> CarCard();
	TSharedRef<SWidget> Intro();
	TSharedRef<SWidget> RaceHud();
	TSharedRef<SWidget> StreetHud();
	TSharedRef<SWidget> Result();
	TSharedRef<SWidget> Vitals();
	TSharedRef<SWidget> DayBar();
	TSharedRef<SWidget> LockPage();
	TSharedRef<SWidget> DutyPage();
	void ClockOut();
	QML::Duty Duty;          // the shift being worked
	bool bOnDuty = false;    // false while the instructions are up
	TSharedRef<SWidget> TownLabels();
	TSharedRef<SWidget> Fold(const FString& Name);
	TSharedRef<SWidget> NameField();
	TSharedRef<SWidget> NameScreen();
	void NameBox();
	void DistancePick();
	TSharedRef<SWidget> FameBar(float Height);
	void FamePage();
	void CarsPage();
	void ExhaustPage();
	void StancePage();
	void DynoPage();
	TSharedRef<SWidget> MakeDyno(const FDynoLine& Mine, const FDynoLine& Base, const FDynoLine& Nos, float Top);
	float DynoAt = -1.f;
	FString NameDraft;
	FString SubPage() const;
	void Open(const FString& NewTab, const FString& Page_ = FString());
	void BuildPage();
	FChoice Choose(const FString& Name, bool bEnabled, FAct Act, bool bOn = false) const;
	FChoice Sure(const FString& Key, FChoice C);
	void Did(bool bCar);
	void Notice();
	void StartLadder(int32 Tier_, int32 i);
	void Look(int32 Car);
	void Wagers();
	void Tournaments();
	void SponsorRaces();
	void UpdateBar();
	int32 SeenUpdate = 0; // which news from the updater the menu shows
	void UsedLot();
	void BlackMarket();
	void Stash(bool bSell);
	
	void Town();
	void Work(bool bBad);
	void Theft();
	void Home();
	void Wardrobe();
	// the character creator: free on the first start, afterwards an operation at the hospital
	TSharedRef<SWidget> CreatorScreen();
	void OpenSurgery(int32 Care);
	void CloseCreator();
	void Redraft();
	int32 CreatorCare = -1, CreatorTab = 0;
	TSharedPtr<SScrollBox> CreatorScroll;
	float CreatorOffset = 0.f;
	void GiftList(const QML::Love& L);
	void Relationships();
	void MoodPage();
	void JailPage();
	void OverPage();
	void Condition();
	void Ladder();
	void Underground();
	void Garage();
	void Tuning();
	void Dealer();
	void Stats();
	void Settings();
	void Looks();
	void BodyParts();
	void PaintShop();
	void Wheels();
	void VinylShop();
	void PhotoPage();
	TSharedRef<SWidget> PhotoStage();
	TSharedRef<SWidget> PhotoClean();
	void SavePicture();
	void Expose();
	void SoundSettings();
	void KeySettings();
	void GameSettings();
	void Slider(const FString& Name, double Low, double High, int32 Places, const FString& Unit, TFunction<double()> Get, TFunction<void(double)> Set, FAct Done = nullptr);
	FString KeyName(int32 Action) const;
	TSharedRef<SWidget> RoamHud();
	void OpenPlace(const std::string& Id);
	void Changed(bool bOk);

	int32 Mode() const;
	QML::Career& K() const { return D->career; }

	TSharedPtr<QML::Director> D;
	TSharedPtr<SScrollBox> Scroll;
	TSharedPtr<SVerticalBox> Page;
	TMap<FString, TSharedPtr<FSlateBrush>> Brushes;
	TMap<FString, TSharedPtr<FButtonStyle>> Styles;
	TMap<FString, FString> Subs;
	std::string Spot = "home", Partner;
	FString Armed;
	QML::Lock Picking;
	float PickWait = 0.f;
	FString Tab = TEXT("Racing"), Shelf = TEXT("Upgrades"), LastPage;
	std::string Lot = "original", Group = "u";
	QML::Controls Touch;
	struct FPop { FString Words; float Left = 0.f; bool bGood = false; };
	std::vector<FPop> Pops;
	FVector2f Screen = FVector2f(1920.f, 1080.f), Grip = FVector2f(0.f, 0.f);
	int32 Held = -1;
	bool bArrange = false, bArrangeStreet = false;
	float Fps = 60.f;
	int32 ShownMode = -1, Quote = 0;
	bool bDirty = true, bGas = false, bResetArmed = false, bMissing = false, bRev = false, bCarDirty = false, bFolded = false;
	int32 Binding = -1, Sticker = 0, Shutter = 0;
};
