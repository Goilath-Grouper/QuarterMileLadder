#include "QmlGameMode.h"

#include "Async/ParallelFor.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#include "QmlGraphics.h"
#include "QmlSave.h"
#include "QmlStage.h"
#include "QmlSynthComponent.h"
#include "QmlUpdate.h"
#include "SQmlUI.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

static const TCHAR* const SaveSlot = TEXT("QuarterMileLadder");

namespace
{
	// The save lives in Documents\Quarter Mile Ladder. Earlier versions kept it in the project's Saved folder.
	FString DocumentsSave()
	{
		return FPaths::Combine(FString(FPlatformProcess::UserDir()), TEXT("Quarter Mile Ladder"), TEXT("Career.sav"));
	}

	FString OldSave()
	{
		return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("SaveGames"), FString(SaveSlot) + TEXT(".sav"));
	}

	bool ReadCareer(const FString& Text, QML::SaveState& State)
	{
		return QML::SaveState::Read(std::string(TCHAR_TO_UTF8(*Text)), State);
	}

	// The newest career there is: normally the one in Documents. An old one wins only if it has never been moved,
	// or if Documents could not be written and the game had to fall back on it.
	bool LoadCareer(QML::SaveState& State)
	{
		IFileManager& Files = IFileManager::Get();
		const FString Path = DocumentsSave();
		const bool bNew = Files.FileExists(*Path);
		if (Files.FileExists(*OldSave()) && (!bNew || Files.GetTimeStamp(*OldSave()) > Files.GetTimeStamp(*Path)))
		{
			if (const UQmlSave* Saved = Cast<UQmlSave>(UGameplayStatics::LoadGameFromSlot(SaveSlot, 0)))
			{
				if (ReadCareer(Saved->Career, State))
				{
					return true;
				}
			}
		}
		if (bNew)
		{
			FString Text;
			if (FFileHelper::LoadFileToString(Text, *Path) && ReadCareer(Text, State))
			{
				return true;
			}
			Files.Move(*(Path + TEXT(".unreadable")), *Path); // keep it: a fresh career must not be written over it
		}
		return false;
	}
}

AQmlGameMode::AQmlGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = nullptr;
}

bool AQmlGameMode::Begin()
{
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (!Player || !Viewport)
	{
		return false;
	}
	Director = MakeShared<QML::Director>();
	Director->crew = [](int Jobs, const std::function<void(int)>& Job) { ParallelFor(Jobs, [&Job](int32 i) { Job(i); }); };
	QML::SaveState State;
	if (LoadCareer(State))
	{
		Director->career.S = State;
		Director->career.SettleAbandoned(); // quitting in the middle of a wager loses it
		Director->Menu();
		Director->wantSave = true;
	}
	if (Director->career.S.updates)
	{
		QmlUpdate::Check();
	}
	Stage = GetWorld()->SpawnActor<AQmlStage>();
	Stage->Setup(*Director);
	Camera = GetWorld()->SpawnActor<ACameraActor>();
	Camera->GetCameraComponent()->bConstrainAspectRatio = false;
	Player->SetViewTarget(Camera);

	SAssignNew(UI, SQmlUI).Director(Director).MissingMaterials(!Stage->HasMaterials());
	Viewport->AddViewportWidgetContent(UI.ToSharedRef());
	Player->SetShowMouseCursor(true);
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	Player->SetInputMode(Mode);
	return true;
}

void AQmlGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Director && !Begin())
	{
		return;
	}
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!Player)
	{
		return;
	}
	QML::Director& D = *Director;
	if (UI->IsBinding())
	{
		// the next key pressed goes to the action picked on the Keys page
		TArray<FKey> All;
		EKeys::GetAllKeys(All);
		for (const FKey& Key : All)
		{
			if (Key != EKeys::AnyKey && Key != EKeys::Escape && !Key.IsMouseButton() && !Key.IsTouch() && !Key.IsAxis1D() && !Key.IsAxis2D() && !Key.IsAxis3D() && Player->WasInputKeyJustPressed(Key))
			{
				UI->Bind(Key.GetFName().ToString());
				break;
			}
		}
	}
	else
	{
		const std::vector<std::string>& Keys = D.career.S.keys;
		const auto Ask = [&](int32 Action, bool bHeld)
		{
			for (int32 i = Action * 2; i < Action * 2 + 2; i++)
			{
				if (Keys[i] == "-")
				{
					continue;
				}
				const FKey Key{ FName(UTF8_TO_TCHAR(Keys[i].c_str())) };
				if (bHeld ? Player->IsInputKeyDown(Key) : Player->WasInputKeyJustPressed(Key))
				{
					return true;
				}
			}
			return false;
		};
		const auto Tapped = [&](int32 Action) { return Ask(Action, false); };
		const auto Held = [&](int32 Action) { return Ask(Action, true); };
		if (Tapped(QML::KeySkip))
		{
			D.SkipIntro();
		}
		if (UI->IsPicking() && (Tapped(QML::KeyGas) || Tapped(QML::KeySkip)))
		{
			UI->SetPin();
		}
		if (UI->IsWorking())
		{
			QML::Duty& Job = UI->Work_();
			Job.Lean((Held(QML::KeyRight) ? 1.f : 0.f) - (Held(QML::KeyLeft) ? 1.f : 0.f));
			const bool bPress = Held(QML::KeyGas) || Held(QML::KeySkip);
			if (bPress != bWorkKey)
			{
				Job.Hit(bPress);
			}
			bWorkKey = bPress;
			const FKey Numbers[8] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight };
			for (int32 i = 0; i < 8; i++)
			{
				if (Player->WasInputKeyJustPressed(Numbers[i]))
				{
					Job.Choice(i);
				}
			}
		}
		if (!D.street && Tapped(QML::KeyShift))
		{
			D.DoShift();
		}
		if (!D.street && Tapped(QML::KeyDown))
		{
			D.DoDownshift();
		}
		if (Tapped(QML::KeyChute))
		{
			D.PullChute();
		}
		if (D.race && Tapped(QML::KeyNitro))
		{
			D.DoNitro();
		}
		D.gasHeld = UI->IsGasHeld() || Held(QML::KeyGas);
		if (D.Out())
		{
			const QML::Controls Pressed = UI->Wheel();
			D.wheel.steer = FMath::Clamp(Pressed.steer + (Held(QML::KeyRight) ? 1.0 : 0.0) - (Held(QML::KeyLeft) ? 1.0 : 0.0), -1.0, 1.0);
			D.wheel.gas = Pressed.gas || Held(QML::KeyDriveGas);
			D.wheel.brake = Pressed.brake || Held(QML::KeyBrake);
			D.wheel.nos = Pressed.nos || Held(QML::KeyDriveNitro);
			if (Tapped(QML::KeyCamera))
			{
				D.NextView();
			}
			if (D.roam && Tapped(QML::KeyUse))
			{
				UI->EnterShop();
			}
		}
	}
	D.Update(FMath::Min(DeltaSeconds, .05f));
	if (!bShown || !(Shown == D.career.S.gfx))
	{
		bShown = true;
		Shown = D.career.S.gfx;
		QmlGraphics::Apply(Shown);
		Stage->Apply(Shown, D);
		D.Crowd();
	}
	Stage->Sync(D);

	if (Player->GetViewTarget() != Camera.Get())
	{
		Player->SetViewTarget(Camera);
	}
	const FVector From = AQmlStage::Place(D.cam.pos);
	FRotator Aim = (AQmlStage::Place(D.cam.aim) - From).Rotation();
	Aim.Roll = D.cam.roll;
	Camera->SetActorLocationAndRotation(From, Aim);
	Camera->GetCameraComponent()->SetFieldOfView(D.cam.fov);
	const int32 Shot = D.roam ? 20 + D.view : D.photo.on ? 30 + D.photo.place : !D.Racing() ? 0 : D.intro > 0 ? 1 + D.introCar : D.done ? 5 : D.Burning() ? 8 : 10 + D.view;
	if (Shot != LastShot)
	{
		LastShot = Shot; // no motion blur across a cut
		if (Player->PlayerCameraManager)
		{
			Player->PlayerCameraManager->SetGameCameraCutThisFrame();
		}
	}

	QML::Synth& Synth = Stage->Sound->Mixer;
	const QML::SaveState& S = D.career.S;
	const bool bRacing = D.Racing() && D.intro <= 0 && !D.done;
	Synth.volume = S.mute ? 0.f : S.vol[0] * .1f;
	Synth.engines = S.vol[1] * .1f;
	Synth.music = S.vol[2] * .1f;
	Synth.effects = S.vol[3] * .1f;
	Synth.announcer = S.vol[4] * .1f;
	for (const QML::Announcer::Line& Line : D.pa.spoken)
	{
		if (Line.cut)
		{
			Synth.Hush();
		}
		if (!Line.text.empty() && S.vol[4] > 0 && !S.mute)
		{
			if (!bVoiceTried)
			{
				bVoiceTried = true;
				TArray<uint8> File;
				if (FFileHelper::LoadFileToArray(File, *(FPaths::ProjectContentDir() / TEXT("Voice/Announcer.bin"))))
				{
					Voice.Load(std::vector<uint8_t>(File.GetData(), File.GetData() + File.Num()));
				}
			}
			std::vector<float> Words;
			float WordRate = 0.f;
			if (Voice.Speak(Line.clips, Words, WordRate)) // no voice file just leaves the captions
			{
				D.pa.left = FMath::Max(D.pa.left, static_cast<float>(Words.size()) / WordRate + .7f); // the caption stays until he has finished
				Synth.Speak(MoveTemp(Words), WordRate);
			}
		}
	}
	D.pa.spoken.clear();
	Synth.song = static_cast<int>(D.Racing() ? (D.done ? QML::Song::None : QML::Song::Race) : D.roam ? QML::Song::Town : UI->Tune());
	if (UI->Pull() >= 0.f && !D.Out())
	{
		Rev = .2f + .8f * UI->Pull(); // the dyno pull sweeps the whole range
	}
	else
	Rev += ((UI->IsRevving() && !D.Out() ? .82f : .09f) - Rev) * FMath::Min(1.f, DeltaSeconds * (UI->IsRevving() ? 5.f : 2.2f));
	const bool bRev = !D.Out() && Rev > .12f; // held Rev it on the car card
	Synth.racing = bRacing || bRev || D.roam.has_value();
	Synth.skid = D.roam ? (FMath::Abs(D.roam->steer) > .8f && FMath::Abs(D.roam->v) > 19.f ? .3f : 0.f) : !bRacing ? 0.f : D.street ? (FMath::Abs(static_cast<float>(D.street->r[0].steer)) > .8f && D.street->r[0].v > 220 ? .35f : 0.f) : D.Burning() && D.race->burn > 0 && D.gasHeld ? .8f : 0.f;
	Synth.crowd = !bRacing || S.gfx.crowd == 0 ? 0.f : D.street ? .4f : 1.f;
	float Siren = 0.f;
	if (D.roam)
	{
		for (const QML::Mover& M : D.roam->cars)
		{
			if (M.chasing && M.hp > 0.f)
			{
				const QML::V3 Off = M.p - D.roam->pos;
				Siren = FMath::Max(Siren, 1.f / (1.f + FMath::Sqrt(QML::Dot(Off, Off)) * .045f));
			}
		}
	}
	Synth.siren = Siren;
	const int32 Bangs = Synth.Mine().bangs.load();
	if (Bangs != Pops)
	{
		D.Backfire(Bangs - Pops);
		Pops = Bangs;
	}
	if (--Relisten <= 0)
	{
		Relisten = 20; // what is fitted to the car decides how it sounds
		QML::Voice(D.race ? *D.race->car : D.street ? *D.street->car : D.career.Car(), Synth.Mine());
		if (D.race)
		{
			QML::CarState Them;
			Them.id = D.race->rivalCar;
			QML::Voice(Them, Synth.Theirs());
		}
	}
	if (bRev || D.roam)
	{
		Synth.rpm = D.roam ? static_cast<float>(D.roam->Revs()) : Rev;
		Synth.load = D.roam ? (D.wheel.gas ? 1.f : .15f) : UI->IsRevving() ? .8f : .1f;
		Synth.rival = 0.f;
		Synth.gap = 100000.f;
	}
	if (bRacing && D.street)
	{
		const QML::V3 Me = D.CarAt(0).p;
		double Near = 1e9;
		int32 Who = 1;
		Synth.load = D.wheel.gas ? 1.f : .15f;
		for (int32 i = 1; i < QML::Grid; i++)
		{
			const QML::V3 Off = D.CarAt(i).p - Me;
			const double Away = FMath::Sqrt(static_cast<double>(QML::Dot(Off, Off)));
			if (Away < Near)
			{
				Near = Away;
				Who = i;
			}
		}
		Synth.rpm = static_cast<float>(QML::StreetRevs(D.street->r[0]));
		Synth.rival = static_cast<float>(QML::StreetRevs(D.street->r[Who]));
		Synth.gap = static_cast<float>(Near);
		if (Who != Beside)
		{
			Beside = Who;
			QML::CarState Them;
			Them.id = D.street->r[Who].car;
			QML::Voice(Them, Synth.Theirs());
		}
	}
	else if (bRacing)
	{
		Beside = -1;
		Synth.load = D.race->me.cut > 0 ? .1f : D.race->clock > 0 || D.gasHeld ? 1.f : .2f;
		Synth.rpm = static_cast<float>(D.race->me.rpm);
		Synth.rival = static_cast<float>(D.race->them.rpm);
		Synth.gap = static_cast<float>(FMath::Abs(D.race->me.x - D.race->them.x));
	}
	for (const QML::Sound Heard : D.sounds)
	{
		Synth.Play(Heard);
	}
	D.sounds.clear();
	if (D.wantSave)
	{
		D.wantSave = false;
		Save();
	}
}

void AQmlGameMode::Save() const
{
	const FString Text(UTF8_TO_TCHAR(Director->career.S.Write().c_str()));
	IFileManager& Files = IFileManager::Get();
	const FString Path = DocumentsSave(), Fresh = Path + TEXT(".new");
	// written beside the old file first, so a crash halfway through can't leave half a save
	if (FFileHelper::SaveStringToFile(Text, *Fresh, FFileHelper::EEncodingOptions::ForceUTF8) && Files.Move(*Path, *Fresh))
	{
		if (Files.FileExists(*OldSave()))
		{
			Files.Move(*(OldSave() + TEXT(".backup")), *OldSave()); // moved over; kept in case
		}
		return;
	}
	// Documents can't be written (Windows' folder protection can do that), so save where it used to go
	UQmlSave* Saved = Cast<UQmlSave>(UGameplayStatics::CreateSaveGameObject(UQmlSave::StaticClass()));
	Saved->Career = Text;
	UGameplayStatics::SaveGameToSlot(Saved, SaveSlot, 0);
}

void AQmlGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	QmlGraphics::Restore();
	if (UI)
	{
		if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
		{
			Viewport->RemoveViewportWidgetContent(UI.ToSharedRef());
		}
		UI.Reset();
	}
	Super::EndPlay(EndPlayReason);
}
