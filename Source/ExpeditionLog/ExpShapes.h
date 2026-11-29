#pragma once

#include "CoreMinimal.h"

class UStaticMesh;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class USceneComponent;
class UPointLightComponent;
class AActor;

/**
 * Helpers to build placeholder visuals from the engine's basic shapes at runtime.
 * Every visual in the game goes through here, so swapping in real art later only
 * touches the Build*Visual functions.
 */
namespace ExpShapes
{
	enum class EShape : uint8
	{
		Cube,
		Sphere,
		Cylinder,
		Cone,
		Plane
	};

	UStaticMesh* Mesh(EShape Shape);
	UMaterialInterface* BaseMaterial();

	/** Shared dynamic material instance of the basic shape material with a given color. */
	UMaterialInstanceDynamic* Material(const FLinearColor& Color, UMaterialInterface* Parent = nullptr);

	UStaticMeshComponent* AddPart(AActor* Owner, USceneComponent* Parent, EShape Shape, const FLinearColor& Color,
		const FVector& Location, const FVector& Scale, const FRotator& Rotation = FRotator::ZeroRotator, bool bCollision = false);

	USceneComponent* AddPivot(AActor* Owner, USceneComponent* Parent, const FVector& Location,
		const FRotator& Rotation = FRotator::ZeroRotator);

	UPointLightComponent* AddLight(AActor* Owner, USceneComponent* Parent, const FVector& Location,
		const FLinearColor& Color, float Intensity, float Radius, bool bShadows = false);
}
