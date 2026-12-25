#pragma once

#include "CoreMinimal.h"

// Looks on GitHub for a newer version. Installing is the work of Updater\Update.ps1, which runs in its own window once Unreal has closed.
namespace QmlUpdate
{
	struct FState
	{
		FString Mine;             // this version, empty if Version.txt is missing
		FString Next;             // a newer one, empty if there is none
		FString Notes;            // what is new in it
		FString Says;             // the last thing worth telling the player
		bool bBusy = false, bLater = false, bStarted = false;
		int32 Changes = 0;        // goes up whenever the menus should be drawn again
	};
	FState& Get();
	void Check();
	bool Newer(const FString& A, const FString& B);
	void Install();
}
