#include "ExpEnvironment.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"

AExpEnvironment::AExpEnvironment()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.f;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	RootComponent = Root;

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(Root);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetIntensity(10.f);
	Sun->SetLightColor(FLinearColor(1.f, 0.96f, 0.9f));
	Sun->SetAtmosphereSunLight(true);
	Sun->SetAtmosphereSunLightIndex(0);
	Sun->SetCastShadows(true);
	Sun->SetDynamicShadowCascades(4);

	Moon = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moon"));
	Moon->SetupAttachment(Root);
	Moon->SetMobility(EComponentMobility::Movable);
	Moon->SetIntensity(0.3f);
	Moon->SetLightColor(FLinearColor(0.55f, 0.65f, 1.f));
	Moon->SetAtmosphereSunLight(true);
	Moon->SetAtmosphereSunLightIndex(1);
	Moon->SetCastShadows(true);

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(Root);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(Root);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;
	SkyLight->SourceType = ESkyLightSourceType::SLS_CapturedScene;
	SkyLight->SetIntensity(1.f);

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(Root);
	Fog->SetFogDensity(0.012f);
	Fog->SetFogHeightFalloff(0.08f);
	Fog->SetVolumetricFog(true);
	Fog->SetVolumetricFogExtinctionScale(1.2f);
	Fog->SetVolumetricFogDistance(12000.f);

	Clouds = CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("Clouds"));
	Clouds->SetupAttachment(Root);
	Clouds->SetLayerBottomAltitude(5.f);
	Clouds->SetLayerHeight(8.f);

	PostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("PostProcess"));
	PostProcess->SetupAttachment(Root);
	PostProcess->bUnbound = true;
	PostProcess->Priority = 0.f;

	FPostProcessSettings& S = PostProcess->Settings;
	S.bOverride_DynamicGlobalIlluminationMethod = true;
	S.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::Lumen;
	S.bOverride_ReflectionMethod = true;
	S.ReflectionMethod = EReflectionMethod::Lumen;
	S.bOverride_LumenSceneLightingQuality = true;
	S.LumenSceneLightingQuality = 2.f;
	S.bOverride_LumenFinalGatherQuality = true;
	S.LumenFinalGatherQuality = 2.f;
	S.bOverride_LumenReflectionQuality = true;
	S.LumenReflectionQuality = 1.5f;
	S.bOverride_LumenSceneDetail = true;
	S.LumenSceneDetail = 1.5f;
	S.bOverride_LumenSceneViewDistance = true;
	S.LumenSceneViewDistance = 40000.f;

	S.bOverride_AutoExposureMinBrightness = true;
	S.AutoExposureMinBrightness = -1.5f;
	S.bOverride_AutoExposureMaxBrightness = true;
	S.AutoExposureMaxBrightness = 12.f;
	S.bOverride_AutoExposureSpeedUp = true;
	S.AutoExposureSpeedUp = 2.f;
	S.bOverride_AutoExposureSpeedDown = true;
	S.AutoExposureSpeedDown = 1.f;

	S.bOverride_BloomIntensity = true;
	S.BloomIntensity = 0.8f;
	S.bOverride_VignetteIntensity = true;
	S.VignetteIntensity = 0.35f;
	S.bOverride_MotionBlurAmount = true;
	S.MotionBlurAmount = 0.25f;
	S.bOverride_AmbientOcclusionIntensity = true;
	S.AmbientOcclusionIntensity = 0.6f;
	S.bOverride_SceneFringeIntensity = true;
	S.SceneFringeIntensity = 0.15f;
}

void AExpEnvironment::BeginPlay()
{
	Super::BeginPlay();
	ApplyTimeOfDay();
}

void AExpEnvironment::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float HoursPerSecond = 24.f / FMath::Max(1.f, DayLengthMinutes * 60.f);
	TimeOfDay += DeltaSeconds * HoursPerSecond;
	if (TimeOfDay >= 24.f)
	{
		TimeOfDay -= 24.f;
		++Day;
	}

	const float Blend = FMath::Clamp(DeltaSeconds * 0.4f, 0.f, 1.f);
	CurrentFogColor = FMath::Lerp(CurrentFogColor, TargetFogColor, Blend);
	CurrentFogDensity = FMath::Lerp(CurrentFogDensity, TargetFogDensity, Blend);

	ApplyTimeOfDay();
}

void AExpEnvironment::SetTimeOfDay(float Hours)
{
	TimeOfDay = FMath::Fmod(FMath::Max(0.f, Hours), 24.f);
	ApplyTimeOfDay();
}

float AExpEnvironment::GetSunElevation() const
{
	return FMath::Sin((TimeOfDay - 6.f) / 12.f * PI);
}

bool AExpEnvironment::IsNight() const
{
	return GetSunElevation() < -0.05f;
}

bool AExpEnvironment::IsMidday() const
{
	return TimeOfDay >= 10.f && TimeOfDay <= 15.f;
}

void AExpEnvironment::SetRegionMood(EExpRegion Region)
{
	const FExpRegionDef& Def = ExpData::Region(Region);
	TargetFogColor = Def.FogColor;
	TargetFogDensity = Def.FogDensity;
}

void AExpEnvironment::ApplyTimeOfDay()
{
	const float SunPitch = -(TimeOfDay - 6.f) / 12.f * 180.f;
	const float Elevation = GetSunElevation();

	Sun->SetWorldRotation(FRotator(SunPitch, 35.f, 0.f));
	Moon->SetWorldRotation(FRotator(SunPitch + 180.f, 35.f, 0.f));

	const float DayFactor = FMath::SmoothStep(-0.06f, 0.2f, Elevation);
	const float NightFactor = FMath::SmoothStep(-0.06f, 0.2f, -Elevation);

	// Warmer light near the horizon.
	const FLinearColor Noon(1.f, 0.96f, 0.9f);
	const FLinearColor Dusk(1.f, 0.55f, 0.3f);
	Sun->SetLightColor(FMath::Lerp(Dusk, Noon, FMath::SmoothStep(0.f, 0.45f, Elevation)));
	Sun->SetIntensity(10.f * DayFactor + 0.001f);
	Moon->SetIntensity(0.35f * NightFactor + 0.001f);

	SkyLight->SetIntensity(FMath::Lerp(0.35f, 1.f, DayFactor));

	const FLinearColor NightFog(0.04f, 0.05f, 0.09f);
	Fog->SetFogInscatteringColor(FMath::Lerp(NightFog, CurrentFogColor, FMath::Max(DayFactor, 0.05f)));
	Fog->SetFogDensity(CurrentFogDensity);
}
