#include "QmlGraphics.h"

#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include "UObject/Class.h"
#include "UObject/UObjectGlobals.h"

namespace
{
	TMap<FString, FString> Originals;

	// Empty value: go back to what it was. Settings this engine or plugin does not have are skipped.
	void SetVar(const TCHAR* Name, const FString& Value)
	{
		IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name);
		if (!Var)
		{
			return;
		}
		const FString Key(Name);
		const FString* Before = Originals.Find(Key);
		if (Value.IsEmpty() && !Before)
		{
			return;
		}
		if (!Before)
		{
			Originals.Add(Key, Var->GetString());
		}
		const FString Next = Value.IsEmpty() ? *Before : Value;
		if (Var->GetString() != Next)
		{
			Var->Set(*Next, static_cast<EConsoleVariableFlags>(static_cast<uint32>(Var->GetFlags()) & static_cast<uint32>(ECVF_SetByMask)));
		}
	}
}

bool QmlGraphics::DlssInstalled()
{
	return IConsoleManager::Get().FindConsoleVariable(TEXT("r.NGX.DLSS.Enable")) != nullptr;
}

bool QmlGraphics::DlssWorks()
{
	if (!DlssInstalled())
	{
		return false;
	}
	// ask the plugin itself, without needing it to build the game
	UClass* Library = FindObject<UClass>(nullptr, TEXT("/Script/DLSSBlueprint.DLSSLibrary"));
	UFunction* Ask = Library ? Library->FindFunctionByName(FName(TEXT("IsDLSSSupported"))) : nullptr;
	if (!Ask || Ask->ParmsSize != sizeof(bool))
	{
		return true;
	}
	bool bAnswer = false;
	Library->GetDefaultObject()->ProcessEvent(Ask, &bAnswer);
	return bAnswer;
}

void QmlGraphics::Apply(const QML::Graphics& Settings)
{
	const TCHAR* const Scales[] = { TEXT(""), TEXT("100"), TEXT("66.7"), TEXT("58.3"), TEXT("50"), TEXT("33.3") };
	const TCHAR* const Caps[] = { TEXT(""), TEXT("30"), TEXT("60"), TEXT("120") };
	const bool bDlss = Settings.upscaler == 2 && DlssWorks();
	SetVar(TEXT("r.Editor.Viewport.OverridePIEScreenPercentage"), Settings.scale ? TEXT("0") : TEXT(""));
	SetVar(TEXT("r.AntiAliasingMethod"), Settings.upscaler == 1 ? TEXT("2") : TEXT("4")); // 2 is the cheap one, 4 is TSR and also what DLSS plugs into
	SetVar(TEXT("r.NGX.DLSS.Enable"), bDlss ? TEXT("1") : TEXT("0"));
	SetVar(TEXT("r.ScreenPercentage"), Scales[Settings.scale]);
	SetVar(TEXT("r.VSync"), Settings.vsync ? TEXT("1") : TEXT(""));
	SetVar(TEXT("r.VSyncEditor"), Settings.vsync ? TEXT("1") : TEXT(""));
	SetVar(TEXT("r.MotionVectorSimulation"), TEXT("1")); // lets the stage say where things were a moment ago
	SetVar(TEXT("t.MaxFPS"), Caps[Settings.cap]);

	// how fine the shadows are: sharper maps, more samples in the soft edges, and room to keep them all
	const int32 Shade = FMath::Clamp(Settings.shadow, 0, 3);
	const TCHAR* const Far[] = { TEXT("0.5"), TEXT("0.5"), TEXT("-1.0"), TEXT("-1.5") };
	const TCHAR* const Local[] = { TEXT("1.0"), TEXT("0.5"), TEXT("0.0"), TEXT("-0.75") };
	const TCHAR* const Rays[] = { TEXT("2"), TEXT("4"), TEXT("8"), TEXT("16") };
	const TCHAR* const Steps[] = { TEXT("2"), TEXT("4"), TEXT("6"), TEXT("8") };
	const TCHAR* const Pages[] = { TEXT("2048"), TEXT("2048"), TEXT("4096"), TEXT("8192") };
	SetVar(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), Far[Shade]);
	SetVar(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving"), Far[Shade]);
	SetVar(TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"), Local[Shade]);
	SetVar(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"), Rays[Shade]);
	SetVar(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"), Steps[Shade]);
	SetVar(TEXT("r.Shadow.Virtual.SMRT.RayCountLocal"), Rays[Shade]);
	SetVar(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayLocal"), Steps[Shade]);
	SetVar(TEXT("r.Shadow.Virtual.MaxPhysicalPages"), Pages[Shade]);
}

void QmlGraphics::Restore()
{
	TArray<FString> Names;
	Originals.GetKeys(Names);
	for (const FString& Name : Names)
	{
		SetVar(*Name, FString());
	}
	Originals.Reset();
}
