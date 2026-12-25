#include "QmlStage.h"

#include "QmlSynthComponent.h"
#include "Async/ParallelFor.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/World.h"
#include "KismetProceduralMeshLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Rendering/MotionVectorSimulation.h"

#include <algorithm>

static FLinearColor HexColour(const char* Hex)
{
	return FLinearColor::FromSRGBColor(FColor::FromHex(FString(UTF8_TO_TCHAR(Hex))));
}

AQmlStage::AQmlStage()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Moon = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moon"));
	Moon->SetupAttachment(RootComponent);
	Moon->SetMobility(EComponentMobility::Movable);
	Moon->SetIntensity(1.6f);
	Moon->SetLightColor(HexColour("#b9c6ff"));
	Moon->SetRelativeRotation(FRotator(-52.f, 28.f, 0.f));
	Moon->DynamicShadowDistanceMovableLight = 45000.f;
	Moon->DynamicShadowCascades = 4;

	Sky = CreateDefaultSubobject<USkyLightComponent>(TEXT("Sky"));
	Sky->SetupAttachment(RootComponent);
	Sky->SetMobility(EComponentMobility::Movable);
	Sky->SetRelativeLocation(FVector(1000.f, 0.f, 600.f));
	Sky->SetIntensity(5.f);

	Look = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Look"));
	Look->SetupAttachment(RootComponent);
	Look->bUnbound = true;
	FPostProcessSettings& P = Look->Settings;
	P.bOverride_DynamicGlobalIlluminationMethod = true;
	P.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::Lumen;
	P.bOverride_ReflectionMethod = true;
	P.ReflectionMethod = EReflectionMethod::Lumen;
	P.bOverride_AutoExposureMethod = true;
	P.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
	P.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	P.AutoExposureApplyPhysicalCameraExposure = false;
	P.bOverride_AutoExposureBias = true;
	P.AutoExposureBias = 0.f;
	P.bOverride_BloomIntensity = true;
	P.BloomIntensity = .8f;
	P.bOverride_VignetteIntensity = true;
	P.VignetteIntensity = .4f;
	P.bOverride_MotionBlurAmount = true;
	P.MotionBlurAmount = .35f;

	Sound = CreateDefaultSubobject<UQmlSynthComponent>(TEXT("Sound"));
	Sound->SetupAttachment(RootComponent);
}

void AQmlStage::Setup(const QML::Director& Director)
{
	const TCHAR* const Names[] = { TEXT("Paint"), TEXT("Matte"), TEXT("Metal"), TEXT("Glass"), TEXT("Glow"), TEXT("Tarmac"), TEXT("Smoke"), TEXT("ClearGlass2"), TEXT("SatinPaint"), TEXT("Matte"), TEXT("CandyPaint2"), TEXT("PearlPaint2"), TEXT("ShiftPaint2"), TEXT("ChromePaint"), TEXT("Skin2"), TEXT("Fabric2"), TEXT("Leather2"), TEXT("Hair2"), TEXT("Eye2"), TEXT("Water"), TEXT("Street"), TEXT("Slabs"), TEXT("Lawn"), TEXT("Sand"), TEXT("Wall"), TEXT("Sky"), TEXT("Billow") };
	for (const TCHAR* Name : Names)
	{
		UMaterialInterface* Material = nullptr;
		if (Materials.Num() == QML::Paint)
		{
			Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/QML/M_CarPaint2.M_CarPaint2")); // newer projects have a better paint
		}
		if (!Material)
		{
			Material = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/QML/M_%s.M_%s"), Name, Name));
		}
		if (!Material && FString(Name).EndsWith(TEXT("2")))
		{
			const FString Older = FString(Name).LeftChop(1); // the one from before the Content folder was updated
			Material = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/QML/M_%s.M_%s"), *Older, *Older));
		}
		if (!Material && Materials.Num() == QML::Billow)
		{
			bBillows = bMaterials = false; // plain cards would look worse than no smoke at all
		}
		if (!Material && (Materials.Num() == QML::Street || Materials.Num() == QML::Dome))
		{
			Material = LoadObject<UMaterialInterface>(nullptr, Materials.Num() == QML::Street ? TEXT("/Game/QML/M_Tarmac.M_Tarmac") : TEXT("/Game/QML/M_Glow.M_Glow"));
		}
		if (!Material && Materials.Num() == QML::Clear)
		{
			Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/QML/M_Glass.M_Glass")); // see-through glass needs the updated Content folder
		}
		if (!Material && Materials.Num() == QML::Water)
		{
			Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/QML/M_Glass.M_Glass")); // a still sea until the new Content folder is in
		}
		if (!Material && Materials.Num() >= QML::Flesh)
		{
			Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/QML/M_Matte.M_Matte")); // and people
		}
		if (!Material && Materials.Num() > QML::Clear)
		{
			Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/QML/M_CarPaint.M_CarPaint")); // so do the special finishes
		}
		if (!Material)
		{
			bMaterials = false;
			Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineDebugMaterials/VertexColorMaterial.VertexColorMaterial"));
		}
		Materials.Add(Material);
	}

	// ask Unreal which way round its own box triangles go, and match that
	{
		TArray<FVector> V, N;
		TArray<int32> T;
		TArray<FVector2D> UV;
		TArray<FProcMeshTangent> Tan;
		UKismetProceduralMeshLibrary::GenerateBoxMesh(FVector(10.0), V, T, N, UV, Tan);
		if (T.Num() >= 3)
		{
			bFlip = FVector::DotProduct(FVector::CrossProduct(V[T[1]] - V[T[0]], V[T[2]] - V[T[0]]), N[T[0]]) < 0.0;
		}
	}

	for (size_t i = 0; i < Director.objs.size(); i++)
	{
		UProceduralMeshComponent* Component = NewObject<UProceduralMeshComponent>(this);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetupAttachment(RootComponent);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetVisibility(false);
		Component->RegisterComponent();
		Components.Add(Component);
	}
	Shown.resize(Director.objs.size());
	Stamps.assign(Director.objs.size(), -1);
	Waiting.assign(Director.objs.size(), 0);

	for (const QML::LampDef& Def : Director.lamps)
	{
		USpotLightComponent* Lamp = NewObject<USpotLightComponent>(this);
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->SetupAttachment(RootComponent);
		Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->SetIntensity(Def.candela);
		Lamp->SetLightColor(HexColour(Def.hex));
		Lamp->SetAttenuationRadius(Def.radius * 100.f);
		Lamp->SetInnerConeAngle(Def.cone * .4f);
		Lamp->SetOuterConeAngle(Def.cone);
		Lamp->SetCastShadows(Def.shadow);
		Lamp->SourceRadius = 8.f;
		Lamp->ContactShadowLength = Def.shadow ? .02f : 0.f;
		Lamp->RegisterComponent();
		Lamp->SetWorldLocationAndRotation(Place(Def.pos), Dir(Def.dir).Rotation());
		Lamps.Add(Lamp);
	}

	// a little haze, so the lamps have visible beams
	if (AExponentialHeightFog* Fog = GetWorld()->SpawnActor<AExponentialHeightFog>())
	{
		Haze = Fog->GetComponent();
		Haze->SetFogDensity(.006f);
		Haze->SetFogHeightFalloff(.05f);
		Haze->SetFogInscatteringColor(HexColour("#2a1c4a"));
		Haze->SetFogCutoffDistance(120000.f);
		Haze->SetVolumetricFog(true);
		Haze->SetVolumetricFogDistance(14000.f);
	}
	Sync(Director);
	Sound->Start();
}

// Scene settings: which lights and effects are worth their cost on this computer.
void AQmlStage::Apply(const QML::Graphics& Settings, const QML::Director& Director)
{
	const bool bLumen = Settings.light > 0;
	const float Quality = Settings.light == 3 ? 2.f : Settings.light == 1 ? .5f : 1.f;
	FPostProcessSettings& P = Look->Settings;
	P.DynamicGlobalIlluminationMethod = bLumen ? EDynamicGlobalIlluminationMethod::Lumen : EDynamicGlobalIlluminationMethod::None;
	P.ReflectionMethod = Settings.light >= 2 ? EReflectionMethod::Lumen : bLumen ? EReflectionMethod::ScreenSpace : EReflectionMethod::None;
	P.bOverride_LumenSceneLightingQuality = true;
	P.LumenSceneLightingQuality = FMath::Min(Quality, 1.f);
	P.bOverride_LumenFinalGatherQuality = true;
	P.LumenFinalGatherQuality = Quality;
	P.bOverride_LumenReflectionQuality = true;
	P.LumenReflectionQuality = Quality;
	P.BloomIntensity = Settings.effects ? .8f : .3f;
	// without bounced light nothing darkens the gap under a car, so the cheaper kind of shading does it
	P.bOverride_AmbientOcclusionIntensity = true;
	P.AmbientOcclusionIntensity = Settings.shadow > 0 ? (bLumen ? .5f : .85f) : 0.f;
	P.bOverride_AmbientOcclusionRadius = true;
	P.AmbientOcclusionRadius = 70.f;
	P.MotionBlurAmount = Settings.effects ? .35f : 0.f;
	if (Haze)
	{
		Haze->SetVolumetricFog(Settings.effects > 0);
	}
	bSoft = bLumen;
	bRays = Settings.effects > 0;
	Phase = -1; // sets the sun or moon again
	Moon->SetCastShadows(Settings.shadow >= 2);
	Shade = Settings.shadow;
	for (int32 i = 0; i < Lamps.Num(); i++)
	{
		Lamps[i]->SetCastShadows((Director.lamps[i].shadow && Settings.shadow > 0) || (Director.lamps[i].fine && Settings.shadow == 3));
	}
	MostLamps = Settings.light == 0 ? 10 : Settings.light == 1 ? 18 : 1000;
}

// Sun, dusk or moon, with matching haze. 0 is day, 1 dusk, 2 night.
void AQmlStage::Daylight(int32 Now)
{
	if (Phase == Now)
	{
		return;
	}
	Phase = Now;
	const float Strength[] = { 6.5f, 3.6f, 1.6f }, Ambient[] = { 2.1f, 2.4f, 5.f };
	const char* const Light[] = { "#fff0d8", "#ff9a5c", "#b9c6ff" };
	const char* const Mist[] = { "#a4c4e4", "#6a3444", "#2a1c4a" };
	Moon->SetIntensity(Strength[Now] + (bSoft ? 0.f : 1.4f)); // stands in for the bounced light on low settings
	Moon->SetLightColor(HexColour(Light[Now]));
	// the same place the sky draws the sun: over the water by day, low and ahead at dusk
	Moon->SetRelativeRotation(Now == 0 ? FRotator(-40.f, -110.f, 0.f) : Now == 1 ? FRotator(-12.f, -138.9f, 0.f) : FRotator(-52.f, 28.f, 0.f));
	// rays that spread from the sun past whatever stands in front of it, and beams in the haze
	const float Rays[] = { .12f, .22f, .04f }, Beams[] = { 2.2f, 3.5f, 1.f };
	Moon->bEnableLightShaftBloom = bRays;
	Moon->BloomScale = Rays[Now];
	Moon->BloomThreshold = 0.f;
	Moon->BloomMaxBrightness = 4.f;
	Moon->BloomTint = FColor::FromHex(FString(UTF8_TO_TCHAR(Light[Now])));
	Moon->bEnableLightShaftOcclusion = bRays;
	Moon->OcclusionMaskDarkness = .55f;
	Moon->VolumetricScatteringIntensity = Beams[Now];
	Moon->LightSourceAngle = Now == 2 ? 1.2f : .6f; // crisp where things stand, softer the further a shadow falls
	Moon->ContactShadowLength = Shade == 3 ? .06f : Shade == 2 ? .045f : 0.f; // small shadows where things touch the ground
	Moon->MarkRenderStateDirty();
	Sky->SetIntensity(Ambient[Now]);
	if (Haze)
	{
		Haze->SetFogInscatteringColor(HexColour(Mist[Now]));
	}
	Recapture = 3; // the ambient light is a picture of the sky, so take it again once the new sky is up
}

void AQmlStage::Fill(UProceduralMeshComponent* Component, const QML::Mesh& Mesh) const
{
	Component->ClearAllMeshSections();
	int32 Section = 0;
	for (int32 Kind = 0; Kind < QML::SurfaceCount; Kind++)
	{
		const QML::Part& Part = Mesh.part[Kind];
		if (Part.t.empty())
		{
			continue;
		}
		TArray<FVector> Vertices, Normals;
		TArray<FColor> Colours;
		TArray<FVector2D> Grain;
		TArray<int32> Triangles;
		Vertices.Reserve(static_cast<int32>(Part.v.size()));
		Normals.Reserve(static_cast<int32>(Part.v.size()));
		Colours.Reserve(static_cast<int32>(Part.v.size()));
		Triangles.Reserve(static_cast<int32>(Part.t.size()));
		for (size_t i = 0; i < Part.v.size(); i++)
		{
			Vertices.Add(Place(Part.v[i]));
			Normals.Add(Dir(Part.n[i]));
			Colours.Add(FColor(Part.c[i].r, Part.c[i].g, Part.c[i].b, Part.c[i].a));
		}
		if (Part.grain.size() == Part.v.size())
		{
			Grain.Reserve(static_cast<int32>(Part.v.size()));
			for (const QML::V3& At : Part.grain)
			{
				Grain.Add(FVector2D(At.x + At.y, At.z)); // cloth and skin texture stays put on a moving figure
			}
		}
		// the core's front faces turn one way; swap two corners if Unreal's turn the other
		for (size_t i = 0; i + 2 < Part.t.size(); i += 3)
		{
			Triangles.Add(Part.t[i]);
			Triangles.Add(Part.t[i + (bFlip ? 2 : 1)]);
			Triangles.Add(Part.t[i + (bFlip ? 1 : 2)]);
		}
		Component->CreateMeshSection(Section, Vertices, Triangles, Normals, Grain, Colours, TArray<FProcMeshTangent>(), false);
		Component->SetMaterial(Section, Materials[Kind]);
		Section++;
	}
	Component->SetCastShadow(Mesh.part[QML::Smoke].t.empty() && Mesh.part[QML::Billow].t.empty());
}

// New places for the points of a mesh that bends. Colours, textures and triangles stay as they are.
void AQmlStage::Flex(UProceduralMeshComponent* Component, const QML::Mesh& Mesh, const QML::Live& Live) const
{
	int32 Section = 0;
	for (int32 Kind = 0; Kind < QML::SurfaceCount; Kind++)
	{
		if (Mesh.part[Kind].t.empty())
		{
			continue;
		}
		const std::vector<QML::V3>& From = Live.v[Kind];
		const std::vector<QML::V3>& Out = Live.n[Kind];
		const int32 Count = static_cast<int32>(From.size());
		TArray<FVector> Vertices, Normals;
		Vertices.SetNumUninitialized(Count);
		Normals.SetNumUninitialized(Count);
		const int32 Share = 4096;
		ParallelFor((Count + Share - 1) / Share, [&](int32 Job)
		{
			for (int32 i = Job * Share; i < FMath::Min(Count, (Job + 1) * Share); i++)
			{
				Vertices[i] = Place(From[i]);
				Normals[i] = Dir(Out[i]);
			}
		});
		Component->UpdateMeshSection(Section, Vertices, Normals, TArray<FVector2D>(), TArray<FColor>(), TArray<FProcMeshTangent>());
		Section++;
	}
}

// Photo mode's lens and film. Everything goes back to normal when it closes.
void AQmlStage::Develop(const QML::Director& Director)
{
	const QML::Photo& Q = Director.photo;
	FPostProcessSettings& P = Look->Settings;
	P.AutoExposureBias = Director.career.S.bright * .5f + (Q.on ? Q.bright : 0.f);
	if (!Q.on && !bPhoto)
	{
		return;
	}
	bPhoto = Q.on;
	struct FFilm { float Colour, Contrast, Warm, Grain, Edge; const char* Tint; };
	const FFilm Films[] = { { 1.f, 1.f, 6500.f, 0.f, 0.f, "#ffffff" }, { 1.05f, 1.f, 8200.f, 0.f, 0.f, "#fff4e4" }, { 1.f, 1.f, 5000.f, 0.f, 0.f, "#eaf3ff" }, { 1.45f, 1.1f, 6500.f, 0.f, 0.f, "#ffffff" }, { .65f, .84f, 7000.f, .1f, 0.f, "#fff2ea" }, { 0.f, 1.05f, 6500.f, 0.f, 0.f, "#ffffff" }, { 0.f, 1.35f, 6500.f, .5f, .5f, "#ffffff" }, { .45f, 1.05f, 8600.f, .7f, .4f, "#ffe6bc" }, { 1.4f, 1.15f, 5400.f, 0.f, .2f, "#f2d8ff" } };
	const FFilm& Film = Films[Q.on ? Q.filter : 0];
	const float Colourful = Q.on ? Film.Colour * Q.colour : 1.f, Punch = Q.on ? Film.Contrast * Q.contrast : 1.f;
	P.bOverride_ColorSaturation = P.bOverride_ColorContrast = P.bOverride_WhiteTemp = P.bOverride_FilmGrainIntensity = P.bOverride_SceneColorTint = Q.on;
	P.ColorSaturation = FVector4(1.0, 1.0, 1.0, Colourful);
	P.ColorContrast = FVector4(1.0, 1.0, 1.0, Punch);
	P.WhiteTemp = Film.Warm;
	P.FilmGrainIntensity = Film.Grain;
	P.SceneColorTint = HexColour(Film.Tint);
	const bool bBlur = Q.on && Q.blur > .01f;
	P.bOverride_DepthOfFieldFocalDistance = P.bOverride_DepthOfFieldFstop = P.bOverride_DepthOfFieldSensorWidth = bBlur;
	P.DepthOfFieldFocalDistance = bBlur ? FMath::Max(.3f, Q.dist + Q.focus) * 100.f : 0.f;
	P.DepthOfFieldFstop = 1.4f;
	P.DepthOfFieldSensorWidth = 24.f + 150.f * Q.blur;
	P.BloomIntensity = Q.on ? Q.bloom : Director.career.S.gfx.effects ? .8f : .3f;
	P.VignetteIntensity = Q.on ? Q.edge + Film.Edge : .4f;
	P.MotionBlurAmount = !Q.on && Director.career.S.gfx.effects ? .35f : 0.f;
}

void AQmlStage::Sync(const QML::Director& Director)
{
	Daylight(Director.phase);
	if (!Director.photo.on)
	{
		Look->Settings.MotionBlurAmount = Director.Out() ? .2f * static_cast<float>(Director.career.S.gfx.blur) : 0.f; // never in the menus, where it smeared faces
	}
	for (int32 i = 0; i < Components.Num(); i++)
	{
		const QML::Obj& Obj = Director.objs[i];
		UProceduralMeshComponent* Component = Components[i];
		if (Obj.mesh && Shown[i] != Obj.mesh)
		{
			Shown[i] = Obj.mesh;
			Fill(Component, *Obj.mesh);
			Stamps[i] = -1;
		}
		if (Obj.on && Obj.live && Obj.mesh && Stamps[i] != Obj.live->stamp)
		{
			Stamps[i] = Obj.live->stamp;
			Flex(Component, *Obj.mesh, *Obj.live);
		}
		// Hiding and showing a mesh makes Unreal build it again on the graphics card, which is slow for things that come
		// and go many times a second. Those stay visible and wait far below the ground instead.
		const bool bShow = Obj.on && (bBillows || Obj.cloud[0] < 0.f);
		const bool bWaits = !bShow && Obj.keep && Obj.mesh;
		const bool bFresh = bShow && (!Component->IsVisible() || Waiting[i]);
		Component->SetVisibility(bShow || bWaits);
		if (bWaits && !Waiting[i])
		{
			const FTransform Below(FVector(1.0, 0.0, 0.0), FVector(0.0, 1.0, 0.0), FVector(0.0, 0.0, 1.0), FVector(0.0, 0.0, -3000000.0));
			FMotionVectorSimulation::Get().SetPreviousTransform(Component, Below);
			Component->SetWorldTransform(Below);
		}
		Waiting[i] = bWaits;
		if (bShow)
		{
			if (Obj.cloud[0] >= 0.f)
			{
				TObjectPtr<UMaterialInstanceDynamic>& Own = Clouds.FindOrAdd(i);
				if (!Own)
				{
					Own = UMaterialInstanceDynamic::Create(Materials[QML::Billow], this);
					Component->SetMaterial(0, Own);
				}
				Own->SetScalarParameterValue(FName(TEXT("Age")), Obj.cloud[0]);
				Own->SetScalarParameterValue(FName(TEXT("Dense")), Obj.cloud[1]);
				Own->SetScalarParameterValue(FName(TEXT("Seed")), Obj.cloud[2]);
				Own->SetVectorParameterValue(FName(TEXT("Tint")), FLinearColor(Obj.cloud[3], Obj.cloud[4], Obj.cloud[5]));
			}
			FTransform Where(Dir(Obj.at.x), Dir(Obj.at.y), Dir(Obj.at.z), Place(Obj.at.p));
			Where.SetScale3D(Where.GetScale3D() * Obj.scale); // springs and links are stretched to fit, so their own scale counts
			// Sharpening the picture and motion blur both rely on where each thing was a moment ago. Something that has
			// just appeared, or was put somewhere else, did not travel there.
			if (Obj.hop)
			{
				FTransform Before(Dir(Obj.from.x), Dir(Obj.from.y), Dir(Obj.from.z), Place(Obj.from.p));
				Before.SetScale3D(FVector(Obj.scale));
				FMotionVectorSimulation::Get().SetPreviousTransform(Component, Before);
			}
			else if (bFresh || FVector::DistSquared(Component->GetComponentLocation(), Where.GetLocation()) > 640000.0)
			{
				FMotionVectorSimulation::Get().SetPreviousTransform(Component, Where);
			}
			Component->SetWorldTransform(Where);
		}
	}
	// on lower settings only the street lights nearest the action are lit
	const auto Away = [&Director](const QML::LampDef& Def) { const QML::V3 Off = Def.pos - Director.cam.aim; return QML::Dot(Off, Off); };
	float Reach = 1e12f;
	std::vector<float> Distances;
	for (const QML::LampDef& Def : Director.lamps)
	{
		if (Def.car < 0 && Director.LampOn(Def))
		{
			Distances.push_back(Away(Def));
		}
	}
	if (static_cast<int32>(Distances.size()) > MostLamps)
	{
		std::nth_element(Distances.begin(), Distances.begin() + (MostLamps - 1), Distances.end());
		Reach = Distances[MostLamps - 1];
	}
	for (int32 i = 0; i < Lamps.Num(); i++)
	{
		const QML::LampDef& Def = Director.lamps[i];
		const bool bOn = Director.LampOn(Def) && (Def.car >= 0 || Away(Def) <= Reach);
		Lamps[i]->SetVisibility(bOn);
		if (bOn && Def.scene != QML::Scene::Room)
		{
			const QML::Xf At = Director.LampAt(Def);
			Lamps[i]->SetWorldLocationAndRotation(Place(At.p), Dir(At.x).Rotation());
		}
	}
	Develop(Director);

	// refresh the ambient light once the materials have had time to compile
	Frames++;
	if ((Recapture > 0 && --Recapture == 0) || Frames == 5 || Frames == 120 || Frames == 600)
	{
		Sky->RecaptureSky();
	}
}
