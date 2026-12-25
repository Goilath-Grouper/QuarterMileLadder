#pragma once

#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "Game/QmlSynth.h"
#include "QmlSynthComponent.generated.h"

// Feeds the game's own synthesizer to Unreal's audio mixer.
UCLASS()
class UQmlSynthComponent : public USynthComponent
{
	GENERATED_BODY()

public:
	UQmlSynthComponent(const FObjectInitializer& ObjectInitializer);

	QML::Synth Mixer;

protected:
	virtual bool Init(int32& SampleRate) override;
	virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;

private:
	float Rate = 48000.f;
};
