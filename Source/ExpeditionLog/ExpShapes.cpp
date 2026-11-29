#include "ExpShapes.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/Package.h"

namespace ExpShapes
{
	UStaticMesh* Mesh(EShape Shape)
	{
		static TWeakObjectPtr<UStaticMesh> Cache[5];
		static const TCHAR* Paths[5] =
		{
			TEXT("/Engine/BasicShapes/Cube.Cube"),
			TEXT("/Engine/BasicShapes/Sphere.Sphere"),
			TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),
			TEXT("/Engine/BasicShapes/Cone.Cone"),
			TEXT("/Engine/BasicShapes/Plane.Plane")
		};
		const int32 Index = FMath::Clamp((int32)Shape, 0, 4);
		if (!Cache[Index].IsValid())
		{
			Cache[Index] = LoadObject<UStaticMesh>(nullptr, Paths[Index]);
		}
		return Cache[Index].Get();
	}

	UMaterialInterface* BaseMaterial()
	{
		static TWeakObjectPtr<UMaterialInterface> Cache;
		if (!Cache.IsValid())
		{
			Cache = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		}
		return Cache.Get();
	}

	UMaterialInstanceDynamic* Material(const FLinearColor& Color, UMaterialInterface* Parent)
	{
		static TMap<uint64, TWeakObjectPtr<UMaterialInstanceDynamic>> Cache;

		UMaterialInterface* UseParent = Parent ? Parent : BaseMaterial();
		const FColor Quantized = Color.ToFColor(true);
		const uint64 Key = ((uint64)Quantized.DWColor() << 32) ^ (uint64)GetTypeHash(UseParent);

		if (TWeakObjectPtr<UMaterialInstanceDynamic>* Found = Cache.Find(Key))
		{
			if (Found->IsValid())
			{
				return Found->Get();
			}
		}

		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(UseParent, GetTransientPackage());
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			MID->SetVectorParameterValue(TEXT("BaseColor"), Color);
			Cache.Add(Key, MID);
		}
		return MID;
	}

	UStaticMeshComponent* AddPart(AActor* Owner, USceneComponent* Parent, EShape Shape, const FLinearColor& Color,
		const FVector& Location, const FVector& Scale, const FRotator& Rotation, bool bCollision)
	{
		if (!Owner)
		{
			return nullptr;
		}
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Mesh(Shape));
		C->SetMaterial(0, Material(Color));
		C->SetRelativeLocationAndRotation(Location, Rotation);
		C->SetRelativeScale3D(Scale);
		C->SetCanEverAffectNavigation(false);
		C->SetGenerateOverlapEvents(false);
		if (bCollision)
		{
			C->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		}
		else
		{
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		C->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
		C->RegisterComponent();
		Owner->AddInstanceComponent(C);
		return C;
	}

	USceneComponent* AddPivot(AActor* Owner, USceneComponent* Parent, const FVector& Location, const FRotator& Rotation)
	{
		if (!Owner)
		{
			return nullptr;
		}
		USceneComponent* C = NewObject<USceneComponent>(Owner);
		C->SetMobility(EComponentMobility::Movable);
		C->SetRelativeLocationAndRotation(Location, Rotation);
		C->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
		C->RegisterComponent();
		Owner->AddInstanceComponent(C);
		return C;
	}

	UPointLightComponent* AddLight(AActor* Owner, USceneComponent* Parent, const FVector& Location,
		const FLinearColor& Color, float Intensity, float Radius, bool bShadows)
	{
		if (!Owner)
		{
			return nullptr;
		}
		UPointLightComponent* L = NewObject<UPointLightComponent>(Owner);
		L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(Intensity);
		L->SetLightColor(Color);
		L->SetAttenuationRadius(Radius);
		L->SetCastShadows(bShadows);
		L->SetRelativeLocation(Location);
		L->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
		L->RegisterComponent();
		Owner->AddInstanceComponent(L);
		return L;
	}
}
