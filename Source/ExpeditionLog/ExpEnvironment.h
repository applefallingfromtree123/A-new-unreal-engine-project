#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ExpTypes.h"
#include "ExpEnvironment.generated.h"

class UDirectionalLightComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;
class UExponentialHeightFogComponent;
class UVolumetricCloudComponent;
class UPostProcessComponent;

/**
 * Fully dynamic sky: physical atmosphere, volumetric clouds, sun + moon, real-time sky light,
 * volumetric fog and a Lumen post process volume. Drives the day/night cycle.
 */
UCLASS()
class EXPEDITIONLOG_API AExpEnvironment : public AActor
{
	GENERATED_BODY()

public:
	AExpEnvironment();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void SetTimeOfDay(float Hours);
	float GetTimeOfDay() const { return TimeOfDay; }
	int32 GetDay() const { return Day; }
	void SetDay(int32 InDay) { Day = FMath::Max(1, InDay); }

	/** Sun elevation in [-1, 1]. */
	float GetSunElevation() const;
	bool IsNight() const;
	bool IsMidday() const;

	void SetRegionMood(EExpRegion Region);

	/** Real minutes for a full 24h cycle. */
	UPROPERTY(EditAnywhere, Category = "Environment")
	float DayLengthMinutes = 24.f;

protected:
	void ApplyTimeOfDay();

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UDirectionalLightComponent> Moon;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USkyAtmosphereComponent> Atmosphere;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USkyLightComponent> SkyLight;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UExponentialHeightFogComponent> Fog;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UVolumetricCloudComponent> Clouds;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPostProcessComponent> PostProcess;

	float TimeOfDay = 8.f;
	int32 Day = 1;

	FLinearColor TargetFogColor = FLinearColor(0.55f, 0.7f, 0.85f);
	FLinearColor CurrentFogColor = FLinearColor(0.55f, 0.7f, 0.85f);
	float TargetFogDensity = 0.012f;
	float CurrentFogDensity = 0.012f;
};
