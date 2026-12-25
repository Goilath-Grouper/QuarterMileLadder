#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Game/QmlDirector.h"
#include "Game/QmlVoiceBank.h"
#include "QmlGameMode.generated.h"

class ACameraActor;
class AQmlStage;
class SQmlUI;

// Starts the game when a level opens, then passes input in and pictures out every frame.
UCLASS()
class AQmlGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AQmlGameMode();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool Begin();
	void Save() const;

	TSharedPtr<QML::Director> Director;
	TSharedPtr<SQmlUI> UI;

	UPROPERTY()
	TObjectPtr<AQmlStage> Stage;
	UPROPERTY()
	TObjectPtr<ACameraActor> Camera;

	QML::VoiceBank Voice; // the recorded announcer, loaded the first time he speaks
	bool bVoiceTried = false;
	int32 LastShot = -1, Relisten = 0, Pops = 0, Beside = -1;
	float Rev = .09f;
	QML::Graphics Shown;
	bool bWorkKey = false; // the action key during a shift
	bool bShown = false;
};
