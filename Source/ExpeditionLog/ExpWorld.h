#pragma once

#include "CoreMinimal.h"
#include "ExpTypes.h"

/**
 * Analytic description of the island terrain. Everything (mesh, foliage, spawns) is derived
 * from these pure functions so the world is identical every time the game starts.
 * All units are centimeters (Unreal units).
 */
namespace ExpWorld
{
	/** Half of the island edge length: the playable world is 8 km x 8 km. */
	constexpr float HalfSize = 400000.f;
	constexpr float SeaLevel = 0.f;

	/** Must be called once on the game thread before any other function. */
	void Initialize(float InGridSpacing);
	bool IsInitialized();

	/** Raw analytic height (before snapping to the mesh grid). Thread safe after Initialize(). */
	float GetHeight(float X, float Y);

	/** Height exactly matching the rendered/collision triangle mesh. Thread safe after Initialize(). */
	float GetMeshHeight(float X, float Y);

	/** Approximate up component of the surface normal (1 = flat). */
	float GetNormalZ(float X, float Y);

	void GetRegionWeights(float X, float Y, float OutWeights[ExpRegionCount]);
	EExpRegion GetRegion(float X, float Y);

	inline EExpRegion GetRegion(const FVector& P) { return GetRegion((float)P.X, (float)P.Y); }
	inline FVector GroundPoint(float X, float Y, float ZOffset = 0.f) { return FVector(X, Y, GetMeshHeight(X, Y) + ZOffset); }

	float GetGridSpacing();
	float Noise(float X, float Y, float Scale, float Offset = 0.f);
}
