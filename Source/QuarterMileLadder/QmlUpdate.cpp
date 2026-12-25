#include "QmlUpdate.h"

#include "HAL/PlatformProcess.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	FString Folder() { return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()); }

	FString ReadLine(const TCHAR* File)
	{
		FString S;
		FFileHelper::LoadFileToString(S, *FPaths::Combine(Folder(), FString(File)));
		return S.TrimStartAndEnd();
	}

	// one text value out of the small, flat latest.json
	FString Value(const FString& Json, const TCHAR* Key)
	{
		const FString Name = FString(TEXT("\"")) + Key + TEXT("\"");
		int32 At = Json.Find(Name);
		if (At == INDEX_NONE)
		{
			return FString();
		}
		At += Name.Len();
		while (At < Json.Len() && Json[At] != TEXT('"'))
		{
			At++;
		}
		FString Out;
		for (At++; At < Json.Len() && Json[At] != TEXT('"'); At++)
		{
			if (Json[At] == TEXT('\\') && At + 1 < Json.Len())
			{
				At++;
				Out.AppendChar(Json[At] == TEXT('n') ? TEXT('\n') : Json[At]);
			}
			else
			{
				Out.AppendChar(Json[At]);
			}
		}
		return Out;
	}

	void Tell(const FString& Words)
	{
		QmlUpdate::FState& S = QmlUpdate::Get();
		S.Says = Words;
		S.bBusy = false;
		S.Changes++;
	}
}

QmlUpdate::FState& QmlUpdate::Get()
{
	static FState S;
	return S;
}

bool QmlUpdate::Newer(const FString& A, const FString& B)
{
	TArray<FString> X, Y;
	A.ParseIntoArray(X, TEXT("."));
	B.ParseIntoArray(Y, TEXT("."));
	for (int32 i = 0; i < 3; i++)
	{
		const int32 P = i < X.Num() ? FCString::Atoi(*X[i]) : 0, Q = i < Y.Num() ? FCString::Atoi(*Y[i]) : 0;
		if (P != Q)
		{
			return P > Q;
		}
	}
	return false;
}

void QmlUpdate::Check()
{
	FState& S = Get();
	if (S.bBusy)
	{
		return;
	}
	S.Mine = ReadLine(TEXT("Version.txt"));
	const FString Page = ReadLine(TEXT("Updater/repo.txt"));
	if (S.Mine.IsEmpty() || !Page.StartsWith(TEXT("https://github.com/")))
	{
		Tell(TEXT("The updater's files are missing from the project folder."));
		return;
	}
	S.bBusy = true;
	S.Changes++;
	const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Ask = FHttpModule::Get().CreateRequest();
	Ask->SetVerb(TEXT("GET"));
	Ask->SetURL(Page + TEXT("/releases/latest/download/latest.json"));
	Ask->SetTimeout(20.f);
	Ask->OnProcessRequestComplete().BindLambda([](FHttpRequestPtr Request, FHttpResponsePtr Answer, bool bWorked)
	{
		FState& Now = Get();
		const int32 Code = bWorked && Answer.IsValid() ? Answer->GetResponseCode() : 0;
		if (Code != 200)
		{
			Tell(Code == 404 ? TEXT("No updates have been posted yet.") : TEXT("Couldn't reach the update page."));
			return;
		}
		const FString Json = Answer->GetContentAsString(), Version = Value(Json, TEXT("version"));
		if (Newer(Version, Now.Mine))
		{
			Now.Next = Version;
			Now.Notes = Value(Json, TEXT("notes"));
			Tell(FString(TEXT("Version ")) + Version + TEXT(" is ready to install."));
		}
		else
		{
			Tell(TEXT("You have the newest version."));
		}
	});
	Ask->ProcessRequest();
}

void QmlUpdate::Install()
{
#if WITH_EDITOR
	const TCHAR* const Going = TEXT("Updating in the other window. Unreal closes by itself when the download is ready, and opens again after the rebuild.");
	const TCHAR* const Stuck = TEXT("The updater didn't start. Run Update Game in the project folder instead.");
#else
	const TCHAR* const Going = TEXT("Updating in the other window. The game closes by itself when the download is ready, and opens again.");
	const TCHAR* const Stuck = TEXT("The updater didn't start. You can also download the new version from the game's page.");
#endif
	FState& S = Get();
#if PLATFORM_WINDOWS
	const FString Script = FPaths::Combine(Folder(), FString(TEXT("Updater/Update.ps1"))).Replace(TEXT("/"), TEXT("\\"));
	FString Engine = FPaths::ConvertRelativePathToFull(FPaths::EngineDir()).Replace(TEXT("/"), TEXT("\\"));
	Engine.RemoveFromEnd(TEXT("\\")); // a closing backslash would swallow the quote after it
	// "start" gives the updater a window of its own that outlives Unreal
	const FString Line = FString(TEXT("/c start \"Quarter Mile Ladder update\" powershell.exe -NoProfile -ExecutionPolicy Bypass -File \"")) + Script + TEXT("\" -FromGame -Engine \"") + Engine + TEXT("\"");
	FProcHandle Started = FPlatformProcess::CreateProc(TEXT("cmd.exe"), *Line, false, true, true, nullptr, 0, nullptr, nullptr);
	S.bStarted = Started.IsValid();
	FPlatformProcess::CloseProc(Started);
#endif
	Tell(S.bStarted ? Going : Stuck);
}
