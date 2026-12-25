#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/QmlDirector.h"
#include "QmlStage.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPostProcessComponent;
class UProceduralMeshComponent;
class UQmlSynthComponent;
class USkyLightComponent;
class USpotLightComponent;

// Shows what the director describes: one mesh component per object, plus the lights, sky and sound.
UCLASS()
class AQmlStage : public AActor
{
	GENERATED_BODY()

public:
	AQmlStage();

	void Setup(const QML::Director& Director);
	void Apply(const QML::Graphics& Settings, const QML::Director& Director);
	void Sync(const QML::Director& Director);
	bool HasMaterials() const { return bMaterials; }

	static FVector Place(const QML::V3& V) { return FVector(V.x, V.y, V.z) * 100.0; }
	static FVector Dir(const QML::V3& V) { return FVector(V.x, V.y, V.z); }

	UPROPERTY()
	TObjectPtr<UQmlSynthComponent> Sound;

private:
	void Develop(const QML::Director& Director);
	bool bPhoto = false;
	void Fill(UProceduralMeshComponent* Component, const QML::Mesh& Mesh) const;
	void Flex(UProceduralMeshComponent* Component, const QML::Mesh& Mesh, const QML::Live& Live) const;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> Materials;
	UPROPERTY()
	TArray<TObjectPtr<UProceduralMeshComponent>> Components;
	UPROPERTY()
	TMap<int32, TObjectPtr<UMaterialInstanceDynamic>> Clouds; // each puff of smoke has its own age and colour
	UPROPERTY()
	TArray<TObjectPtr<USpotLightComponent>> Lamps;
	UPROPERTY()
	TObjectPtr<USkyLightComponent> Sky;
	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Moon;
	UPROPERTY()
	TObjectPtr<UPostProcessComponent> Look;
	UPROPERTY()
	TObjectPtr<UExponentialHeightFogComponent> Haze;

	std::vector<QML::MeshPtr> Shown;
	std::vector<int> Stamps; // the last movement shown of each mesh that bends
	std::vector<char> Waiting; // out of sight below the ground, but ready
	bool bMaterials = true;
	bool bFlip = true;
	int32 Phase = -1, Recapture = 0;
	bool bSoft = true, bRays = true, bBillows = true;
	int32 Shade = 2;
	void Daylight(int32 Now);
	int32 Frames = 0, MostLamps = 1000;
};
