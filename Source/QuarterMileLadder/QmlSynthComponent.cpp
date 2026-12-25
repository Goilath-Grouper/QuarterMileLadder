#include "QmlSynthComponent.h"

UQmlSynthComponent::UQmlSynthComponent(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	NumChannels = 1;
	bAllowSpatialization = false;
}

bool UQmlSynthComponent::Init(int32& SampleRate)
{
	NumChannels = 1;
	Rate = static_cast<float>(SampleRate);
	return true;
}

int32 UQmlSynthComponent::OnGenerateAudio(float* OutAudio, int32 NumSamples)
{
	Mixer.Render(OutAudio, NumSamples, Rate);
	return NumSamples;
}
