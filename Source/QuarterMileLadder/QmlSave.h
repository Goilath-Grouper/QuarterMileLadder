#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "QmlSave.generated.h"

// The whole career, written as text by QML::SaveState.
UCLASS()
class UQmlSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FString Career;
};
