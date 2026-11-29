#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ExpShapes.h"
#include "ExpTypes.h"
#include "ExpWorldGenerator.generated.h"

class UProceduralMeshComponent;
class UHierarchicalInstancedStaticMeshComponent;
class UStaticMeshComponent;
class AExpMonster;

/** One mesh part of a foliage type (e.g. trunk or crown). */
struct FExpFoliagePart
{
	ExpShapes::EShape Shape = ExpShapes::EShape::Cube;
	FLinearColor Color = FLinearColor::White;
	FVector Offset = FVector::ZeroVector;
	FVector Scale = FVector::OneVector;
	FRotator Rotation = FRotator::ZeroRotator;
	bool bCollision = false;
};

struct FExpFoliageType
{
	EExpRegion Region = EExpRegion::Shore;
	float DensityPerKm2 = 0.f;
	float MinScale = 1.f;
	float MaxScale = 1.f;
	float MinNormalZ = 0.8f;
	float MinHeight = 0.f;
	int32 CullDistance = 50000;
	TArray<FExpFoliagePart> Parts;
};

struct FExpMonsterSpawn
{
	FVector Location = FVector::ZeroVector;
	EExpRegion Region = EExpRegion::Shore;
	int32 DefIndex = 0;
	float RespawnAt = -1.f;
	TWeakObjectPtr<AExpMonster> Actor;
};

struct FExpExclusion
{
	FVector2D Center = FVector2D::ZeroVector;
	float RadiusSq = 0.f;
};

/**
 * Builds the whole island at runtime: terrain mesh, ocean, foliage, points of interest,
 * camps, bosses and wildlife. Settings live in Config/DefaultGame.ini.
 */
UCLASS(Config = Game)
class EXPEDITIONLOG_API AExpWorldGenerator : public AActor
{
	GENERATED_BODY()

public:
	AExpWorldGenerator();

	void Generate();
	void OnMonsterKilled(int32 SpawnIndex);

	virtual void Tick(float DeltaSeconds) override;

	/** Terrain chunks per side. Total terrain = ChunksPerSide^2 chunks. */
	UPROPERTY(Config) int32 ChunksPerSide = 32;
	/** Quads per chunk side. Grid spacing = 8 km / (ChunksPerSide * QuadsPerChunk). */
	UPROPERTY(Config) int32 QuadsPerChunk = 40;
	UPROPERTY(Config) float FoliageDensityScale = 1.f;
	UPROPERTY(Config) float MonsterDensityScale = 1.f;
	UPROPERTY(Config) float MonsterRespawnSeconds = 240.f;
	/** Optional material used for the terrain instead of the basic shape material (must have a "Color" vector parameter). */
	UPROPERTY(Config) FSoftObjectPath TerrainMaterialOverride;

protected:
	void BuildTerrain();
	void BuildWater();
	void PlanPointsOfInterest();
	void BuildFoliage();
	void SpawnPointsOfInterest();
	void SpawnBossesAndCamps();
	void PlanMonsters();
	void SpawnMonster(int32 Index);

	TArray<FExpFoliageType> MakeFoliageTypes() const;
	bool IsExcluded(const FVector2D& P) const;
	UHierarchicalInstancedStaticMeshComponent* MakeHISM(const FExpFoliagePart& Part, int32 CullDistance);

	TArray<FExpExclusion> Exclusions;
	TArray<TPair<int32, FVector>> DiscoverablePlan;
	TArray<FExpMonsterSpawn> MonsterSpawns;
	float RespawnCheckTimer = 0.f;

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> TerrainChunks;
	UPROPERTY() TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> FoliageComponents;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Water;
};
