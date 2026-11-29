#include "ExpWorldGenerator.h"

#include "Async/ParallelFor.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "ExpBoss.h"
#include "ExpCamp.h"
#include "ExpDiscoverable.h"
#include "ExpGameInstance.h"
#include "ExpMonster.h"
#include "ExpWorld.h"
#include "ExpeditionLog.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

using namespace ExpShapes;

namespace
{
	enum EGround : int32
	{
		G_Sand,
		G_ShoreGrass,
		G_ShoreCliff,
		G_ForestGrass,
		G_ForestMoss,
		G_ForestCliff,
		G_CanyonSand,
		G_CanyonRock,
		G_CanyonStripe,
		G_Snow,
		G_FrostRock,
		G_Ash,
		G_Basalt,
		G_Lava,
		G_Count
	};

	FLinearColor GroundColor(int32 G)
	{
		using namespace ExpData;
		switch (G)
		{
		case G_Sand: return Region(EExpRegion::Shore).Ground;
		case G_ShoreGrass: return Region(EExpRegion::Shore).GroundAlt;
		case G_ShoreCliff: return Region(EExpRegion::Shore).Cliff;
		case G_ForestGrass: return Region(EExpRegion::Forest).Ground;
		case G_ForestMoss: return Region(EExpRegion::Forest).GroundAlt;
		case G_ForestCliff: return Region(EExpRegion::Forest).Cliff;
		case G_CanyonSand: return Region(EExpRegion::Canyon).Ground;
		case G_CanyonRock: return Region(EExpRegion::Canyon).Cliff;
		case G_CanyonStripe: return Region(EExpRegion::Canyon).GroundAlt;
		case G_Snow: return Region(EExpRegion::Frost).Ground;
		case G_FrostRock: return Region(EExpRegion::Frost).Cliff;
		case G_Ash: return Region(EExpRegion::Caldera).Ground;
		case G_Basalt: return Region(EExpRegion::Caldera).GroundAlt;
		case G_Lava: return FLinearColor(1.f, 0.28f, 0.02f);
		}
		return FLinearColor::Gray;
	}

	FVector2D GCalderaCenter;

	int32 ClassifyGround(float X, float Y, float H, float NZ, EExpRegion R)
	{
		if (H < 120.f)
		{
			return G_Sand;
		}
		const bool bSteep = NZ < 0.78f;
		const float Patch = ExpWorld::Noise(X, Y, 9000.f, 2.7f);
		switch (R)
		{
		case EExpRegion::Shore:
			if (bSteep) return G_ShoreCliff;
			return (H < 320.f || Patch > 0.35f) ? G_Sand : G_ShoreGrass;
		case EExpRegion::Forest:
			if (bSteep) return G_ForestCliff;
			return Patch > 0.15f ? G_ForestMoss : G_ForestGrass;
		case EExpRegion::Canyon:
			if (bSteep) return (FMath::Fmod(H, 500.f) < 180.f) ? G_CanyonStripe : G_CanyonRock;
			return Patch > 0.3f ? G_CanyonStripe : G_CanyonSand;
		case EExpRegion::Frost:
			if (bSteep) return G_FrostRock;
			return (H > 5000.f || NZ > 0.9f) ? G_Snow : G_FrostRock;
		case EExpRegion::Caldera:
		{
			const float D = FVector2D::Distance(FVector2D(X, Y), GCalderaCenter);
			if (D < 32000.f) return Patch > 0.4f ? G_Lava : G_Basalt;
			if (bSteep) return G_Basalt;
			return Patch > 0.25f ? G_Basalt : G_Ash;
		}
		}
		return G_Sand;
	}

	struct FSectionData
	{
		int32 Mat = 0;
		TArray<FVector> V;
		TArray<int32> T;
		TArray<FVector> N;
		TArray<FVector2D> UV;
	};

	struct FChunkData
	{
		bool bSkip = false;
		TArray<FSectionData> Sections;
		TArray<FVector> CollisionV;
		TArray<int32> CollisionT;
	};
}

AExpWorldGenerator::AExpWorldGenerator()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 1.f;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	RootComponent = Root;
}

void AExpWorldGenerator::Generate()
{
	ChunksPerSide = FMath::Clamp(ChunksPerSide, 4, 128);
	QuadsPerChunk = FMath::Clamp(QuadsPerChunk, 8, 120);

	const double Start = FPlatformTime::Seconds();
	ExpWorld::Initialize(2.f * ExpWorld::HalfSize / (ChunksPerSide * QuadsPerChunk));
	GCalderaCenter = ExpData::Region(EExpRegion::Caldera).Center;

	BuildTerrain();
	const double TTerrain = FPlatformTime::Seconds();
	BuildWater();
	PlanPointsOfInterest();
	BuildFoliage();
	const double TFoliage = FPlatformTime::Seconds();
	SpawnBossesAndCamps();
	SpawnPointsOfInterest();
	PlanMonsters();
	for (int32 i = 0; i < MonsterSpawns.Num(); ++i)
	{
		SpawnMonster(i);
	}

	UE_LOG(LogExpedition, Log, TEXT("World generated: terrain %.2fs, foliage %.2fs, total %.2fs, %d monsters, %d discoverables"),
		TTerrain - Start, TFoliage - TTerrain, FPlatformTime::Seconds() - Start, MonsterSpawns.Num(), DiscoverablePlan.Num());
}

// ------------------------------------------------------------------------------------------------
// Terrain
// ------------------------------------------------------------------------------------------------

void AExpWorldGenerator::BuildTerrain()
{
	const int32 N = ChunksPerSide;
	const int32 Q = QuadsPerChunk;
	const int32 G = Q + 3;     // height grid with a one sample border for normals
	const int32 VN = Q + 1;    // vertices per chunk side
	const float ChunkSize = 2.f * ExpWorld::HalfSize / N;
	const float Step = ChunkSize / Q;

	TArray<FChunkData> Chunks;
	Chunks.SetNum(N * N);

	ParallelFor(N * N, [&](int32 Index)
	{
		const int32 CX = Index % N;
		const int32 CY = Index / N;
		const float OX = -ExpWorld::HalfSize + CX * ChunkSize;
		const float OY = -ExpWorld::HalfSize + CY * ChunkSize;
		FChunkData& Chunk = Chunks[Index];

		TArray<float> H;
		H.SetNumUninitialized(G * G);
		float MaxH = -1.0e9f;
		for (int32 j = 0; j < G; ++j)
		{
			for (int32 i = 0; i < G; ++i)
			{
				const float Hh = ExpWorld::GetHeight(OX + (i - 1) * Step, OY + (j - 1) * Step);
				H[j * G + i] = Hh;
				MaxH = FMath::Max(MaxH, Hh);
			}
		}
		if (MaxH < -1200.f)
		{
			Chunk.bSkip = true;
			return;
		}

		TArray<FVector> Pos;
		TArray<FVector> Nor;
		Pos.SetNumUninitialized(VN * VN);
		Nor.SetNumUninitialized(VN * VN);
		for (int32 j = 0; j < VN; ++j)
		{
			for (int32 i = 0; i < VN; ++i)
			{
				const int32 GI = i + 1;
				const int32 GJ = j + 1;
				const float Hc = H[GJ * G + GI];
				const float Dx = (H[GJ * G + GI + 1] - H[GJ * G + GI - 1]) / (2.f * Step);
				const float Dy = (H[(GJ + 1) * G + GI] - H[(GJ - 1) * G + GI]) / (2.f * Step);
				Pos[j * VN + i] = FVector(OX + i * Step, OY + j * Step, Hc);
				Nor[j * VN + i] = FVector(-Dx, -Dy, 1.f).GetSafeNormal();
			}
		}

		Chunk.CollisionV = Pos;
		Chunk.CollisionT.Reserve(Q * Q * 6);

		int32 MatToSection[G_Count];
		for (int32 m = 0; m < G_Count; ++m)
		{
			MatToSection[m] = INDEX_NONE;
		}
		TArray<TArray<int32>> Remaps;

		auto Emit = [&](int32 A, int32 B, int32 C)
		{
			Chunk.CollisionT.Add(A);
			Chunk.CollisionT.Add(B);
			Chunk.CollisionT.Add(C);

			const FVector& PA = Pos[A];
			const FVector& PB = Pos[B];
			const FVector& PC = Pos[C];
			const FVector Center = (PA + PB + PC) / 3.f;
			// Same winding convention the engine uses for tangent generation: (C-B) x (C-A) faces outward.
			const FVector FaceN = FVector::CrossProduct(PC - PB, PC - PA).GetSafeNormal();
			const EExpRegion R = ExpWorld::GetRegion((float)Center.X, (float)Center.Y);
			const int32 Mat = ClassifyGround((float)Center.X, (float)Center.Y, (float)Center.Z, (float)FaceN.Z, R);

			if (MatToSection[Mat] == INDEX_NONE)
			{
				MatToSection[Mat] = Chunk.Sections.Num();
				FSectionData& NewSection = Chunk.Sections.AddDefaulted_GetRef();
				NewSection.Mat = Mat;
				TArray<int32>& Map = Remaps.AddDefaulted_GetRef();
				Map.Init(INDEX_NONE, VN * VN);
			}
			const int32 SectionIndex = MatToSection[Mat];
			FSectionData& Section = Chunk.Sections[SectionIndex];
			TArray<int32>& Map = Remaps[SectionIndex];

			const int32 Corners[3] = { A, B, C };
			for (int32 k = 0; k < 3; ++k)
			{
				const int32 Vtx = Corners[k];
				if (Map[Vtx] == INDEX_NONE)
				{
					Map[Vtx] = Section.V.Num();
					Section.V.Add(Pos[Vtx]);
					Section.N.Add(Nor[Vtx]);
					Section.UV.Add(FVector2D(Pos[Vtx].X / 1000.0, Pos[Vtx].Y / 1000.0));
				}
				Section.T.Add(Map[Vtx]);
			}
		};

		for (int32 j = 0; j < Q; ++j)
		{
			for (int32 i = 0; i < Q; ++i)
			{
				const int32 V00 = j * VN + i;
				const int32 V10 = V00 + 1;
				const int32 V01 = V00 + VN;
				const int32 V11 = V01 + 1;
				Emit(V00, V01, V10);
				Emit(V10, V01, V11);
			}
		}
	});

	UMaterialInterface* Parent = nullptr;
	if (TerrainMaterialOverride.IsValid())
	{
		Parent = Cast<UMaterialInterface>(TerrainMaterialOverride.TryLoad());
	}

	const TArray<FLinearColor> NoColors;
	const TArray<FProcMeshTangent> NoTangents;
	const TArray<FVector> NoNormals;
	const TArray<FVector2D> NoUVs;

	for (int32 Index = 0; Index < Chunks.Num(); ++Index)
	{
		FChunkData& Chunk = Chunks[Index];
		if (Chunk.bSkip)
		{
			continue;
		}

		UProceduralMeshComponent* PMC = NewObject<UProceduralMeshComponent>(this);
		PMC->bUseAsyncCooking = true;
		PMC->SetMobility(EComponentMobility::Movable);
		PMC->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		PMC->SetCanEverAffectNavigation(false);
		PMC->SetupAttachment(Root);
		PMC->RegisterComponent();
		AddInstanceComponent(PMC);

		int32 SectionIndex = 0;
		for (FSectionData& Section : Chunk.Sections)
		{
			PMC->CreateMeshSection_LinearColor(SectionIndex, Section.V, Section.T, Section.N, Section.UV, NoColors, NoTangents, false);
			PMC->SetMaterial(SectionIndex, Material(GroundColor(Section.Mat), Parent));
			++SectionIndex;
		}

		// One invisible section carries the whole chunk's collision so it is cooked only once.
		PMC->CreateMeshSection_LinearColor(SectionIndex, Chunk.CollisionV, Chunk.CollisionT, NoNormals, NoUVs, NoColors, NoTangents, true);
		PMC->SetMeshSectionVisible(SectionIndex, false);

		TerrainChunks.Add(PMC);
	}

	// A few glowing lava pools inside the crater.
	FRandomStream Rand(777);
	int32 Lights = 0;
	for (int32 Try = 0; Try < 400 && Lights < 10; ++Try)
	{
		const FVector2D P = GCalderaCenter + FVector2D(Rand.FRandRange(-30000.f, 30000.f), Rand.FRandRange(-30000.f, 30000.f));
		const float H = ExpWorld::GetMeshHeight(P.X, P.Y);
		if (ClassifyGround(P.X, P.Y, H, 1.f, EExpRegion::Caldera) == G_Lava && ExpWorld::GetRegion(P.X, P.Y) == EExpRegion::Caldera)
		{
			AddLight(this, Root, FVector(P.X, P.Y, H + 200.f), FLinearColor(1.f, 0.35f, 0.05f), 8000.f, 5000.f);
			++Lights;
		}
	}
}

void AExpWorldGenerator::BuildWater()
{
	Water = NewObject<UStaticMeshComponent>(this);
	Water->SetMobility(EComponentMobility::Static);
	Water->SetStaticMesh(Mesh(EShape::Plane));
	Water->SetMaterial(0, Material(FLinearColor(0.015f, 0.09f, 0.13f)));
	Water->SetRelativeLocation(FVector(0.f, 0.f, ExpWorld::SeaLevel));
	Water->SetRelativeScale3D(FVector(20000.f, 20000.f, 1.f));
	Water->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Water->SetCastShadow(false);
	Water->SetupAttachment(Root);
	Water->RegisterComponent();
	AddInstanceComponent(Water);
}

// ------------------------------------------------------------------------------------------------
// Points of interest
// ------------------------------------------------------------------------------------------------

bool AExpWorldGenerator::IsExcluded(const FVector2D& P) const
{
	for (const FExpExclusion& E : Exclusions)
	{
		if (FVector2D::DistSquared(P, E.Center) < E.RadiusSq)
		{
			return true;
		}
	}
	return false;
}

void AExpWorldGenerator::PlanPointsOfInterest()
{
	Exclusions.Reset();
	for (const FExpCampDef& Camp : ExpData::Camps())
	{
		const float R = Camp.bMain ? 7000.f : 3200.f;
		Exclusions.Add({ Camp.Location, R * R });
	}
	for (const FExpBossDef& Boss : ExpData::Bosses())
	{
		Exclusions.Add({ Boss.Location, 8000.f * 8000.f });
	}

	DiscoverablePlan.Reset();
	const TArray<FExpJournalDef>& Journal = ExpData::Journal();
	for (int32 Index = 0; Index < Journal.Num(); ++Index)
	{
		const FExpJournalDef& Def = Journal[Index];
		if (Def.Category == EExpCategory::Boss)
		{
			continue;
		}

		const FVector2D Center = ExpData::Region(Def.Region).Center;
		FRandomStream Rand((int32)FCrc::StrCrc32(*Def.Id.ToString()));
		FVector2D Found = Center;
		bool bFound = false;

		for (int32 Try = 0; Try < 600 && !bFound; ++Try)
		{
			const float MaxR = Try < 300 ? 150000.f : 210000.f;
			const float Rad = MaxR * FMath::Sqrt(Rand.FRand());
			const float Ang = Rand.FRand() * 2.f * PI;
			const FVector2D P = Center + FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * Rad;
			if (FMath::Abs(P.X) > ExpWorld::HalfSize * 0.78f || FMath::Abs(P.Y) > ExpWorld::HalfSize * 0.78f)
			{
				continue;
			}
			if (ExpWorld::GetRegion(P.X, P.Y) != Def.Region)
			{
				continue;
			}
			if (ExpWorld::GetMeshHeight(P.X, P.Y) < 160.f || ExpWorld::GetNormalZ(P.X, P.Y) < 0.82f)
			{
				continue;
			}
			if (IsExcluded(P))
			{
				continue;
			}
			bool bTooClose = false;
			for (const TPair<int32, FVector>& Other : DiscoverablePlan)
			{
				if (FVector2D::DistSquared(FVector2D(Other.Value.X, Other.Value.Y), P) < 5000.f * 5000.f)
				{
					bTooClose = true;
					break;
				}
			}
			if (bTooClose)
			{
				continue;
			}
			Found = P;
			bFound = true;
		}

		DiscoverablePlan.Add(TPair<int32, FVector>(Index, ExpWorld::GroundPoint(Found.X, Found.Y, -5.f)));

		const float R = Def.Category == EExpCategory::Landmark ? 1600.f : (Def.Category == EExpCategory::Ruin ? 900.f : 600.f);
		Exclusions.Add({ Found, R * R });
	}
}

void AExpWorldGenerator::SpawnPointsOfInterest()
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (const TPair<int32, FVector>& Plan : DiscoverablePlan)
	{
		AExpDiscoverable* D = GetWorld()->SpawnActor<AExpDiscoverable>(AExpDiscoverable::StaticClass(), Plan.Value, FRotator::ZeroRotator, Params);
		if (D)
		{
			D->Init(Plan.Key);
		}
	}
}

void AExpWorldGenerator::SpawnBossesAndCamps()
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	for (const FExpCampDef& Def : ExpData::Camps())
	{
		const FVector Loc = ExpWorld::GroundPoint(Def.Location.X, Def.Location.Y, 0.f);
		const FVector2D ToCenter = (ExpData::Region(EExpRegion::Caldera).Center - Def.Location).GetSafeNormal();
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(ToCenter.Y, ToCenter.X));
		AExpCamp* Camp = GetWorld()->SpawnActor<AExpCamp>(AExpCamp::StaticClass(), Loc, FRotator(0.f, Yaw, 0.f), Params);
		if (Camp)
		{
			Camp->Init(Def);
		}
	}

	const UExpGameInstance* GI = UExpGameInstance::Get(this);
	for (const FExpBossDef& Def : ExpData::Bosses())
	{
		if (GI && GI->IsBossDefeated(Def.Id))
		{
			// A memorial marks the place of a defeated guardian.
			const FVector Loc = ExpWorld::GroundPoint(Def.Location.X, Def.Location.Y, 0.f);
			AddPart(this, Root, EShape::Cube, FLinearColor(0.5f, 0.48f, 0.42f), Loc + FVector(0, 0, 250), FVector(1.2f, 1.2f, 5.f), FRotator::ZeroRotator, true);
			AddPart(this, Root, EShape::Sphere, Def.Glow, Loc + FVector(0, 0, 560), FVector(0.6f));
			continue;
		}
		const FVector Loc = ExpWorld::GroundPoint(Def.Location.X, Def.Location.Y, 80.f * Def.Scale);
		AExpBoss* Boss = GetWorld()->SpawnActor<AExpBoss>(AExpBoss::StaticClass(), Loc, FRotator(0.f, -90.f, 0.f), Params);
		if (Boss)
		{
			Boss->InitBoss(Def, this);
		}
	}
}

// ------------------------------------------------------------------------------------------------
// Foliage
// ------------------------------------------------------------------------------------------------

TArray<FExpFoliageType> AExpWorldGenerator::MakeFoliageTypes() const
{
	TArray<FExpFoliageType> Types;
	auto AddType = [&Types](EExpRegion R, float Density, float MinS, float MaxS, float MinNZ, float MinH, int32 Cull) -> FExpFoliageType&
	{
		FExpFoliageType& T = Types.AddDefaulted_GetRef();
		T.Region = R;
		T.DensityPerKm2 = Density;
		T.MinScale = MinS;
		T.MaxScale = MaxS;
		T.MinNormalZ = MinNZ;
		T.MinHeight = MinH;
		T.CullDistance = Cull;
		return T;
	};
	auto Part = [](EShape S, const FLinearColor& C, const FVector& O, const FVector& Sc, bool bCol = false, const FRotator& Rot = FRotator::ZeroRotator)
	{
		FExpFoliagePart P;
		P.Shape = S;
		P.Color = C;
		P.Offset = O;
		P.Scale = Sc;
		P.Rotation = Rot;
		P.bCollision = bCol;
		return P;
	};

	const FLinearColor Bark(0.26f, 0.18f, 0.1f);
	const FLinearColor Rock(0.42f, 0.4f, 0.37f);

	// Shore
	{
		const FLinearColor F = ExpData::Region(EExpRegion::Shore).Foliage;
		FExpFoliageType& Palm = AddType(EExpRegion::Shore, 70.f, 0.8f, 1.3f, 0.85f, 150.f, 60000);
		Palm.Parts.Add(Part(EShape::Cylinder, FLinearColor(0.42f, 0.32f, 0.2f), FVector(0, 0, 300), FVector(0.3f, 0.3f, 6.f), true));
		Palm.Parts.Add(Part(EShape::Sphere, F, FVector(0, 0, 610), FVector(4.f, 4.f, 0.7f)));
		Palm.Parts.Add(Part(EShape::Sphere, F * 1.25f, FVector(0, 0, 650), FVector(2.4f, 2.4f, 0.9f)));

		FExpFoliageType& Stones = AddType(EExpRegion::Shore, 60.f, 0.6f, 1.8f, 0.6f, -200.f, 50000);
		Stones.Parts.Add(Part(EShape::Sphere, Rock, FVector(0, 0, 30), FVector(2.5f, 2.f, 1.3f), true));

		FExpFoliageType& Grass = AddType(EExpRegion::Shore, 2600.f, 0.7f, 1.3f, 0.8f, 220.f, 7000);
		Grass.Parts.Add(Part(EShape::Cone, FLinearColor(0.42f, 0.5f, 0.2f), FVector(0, 0, 30), FVector(0.35f, 0.35f, 0.7f)));
	}

	// Forest
	{
		const FLinearColor F = ExpData::Region(EExpRegion::Forest).Foliage;
		FExpFoliageType& Pine = AddType(EExpRegion::Forest, 520.f, 0.8f, 1.5f, 0.75f, 150.f, 80000);
		Pine.Parts.Add(Part(EShape::Cylinder, Bark, FVector(0, 0, 250), FVector(0.5f, 0.5f, 5.f), true));
		Pine.Parts.Add(Part(EShape::Cone, F, FVector(0, 0, 850), FVector(5.f, 5.f, 8.f)));
		Pine.Parts.Add(Part(EShape::Cone, F * 1.25f, FVector(0, 0, 1250), FVector(3.6f, 3.6f, 6.f)));

		FExpFoliageType& Broad = AddType(EExpRegion::Forest, 180.f, 0.9f, 1.6f, 0.8f, 150.f, 80000);
		Broad.Parts.Add(Part(EShape::Cylinder, Bark, FVector(0, 0, 300), FVector(0.7f, 0.7f, 6.f), true));
		Broad.Parts.Add(Part(EShape::Sphere, F * 1.7f, FVector(0, 0, 820), FVector(7.f, 7.f, 5.5f)));
		Broad.Parts.Add(Part(EShape::Sphere, F * 1.35f, FVector(150, 100, 1000), FVector(4.5f, 4.5f, 4.f)));

		FExpFoliageType& Fern = AddType(EExpRegion::Forest, 2800.f, 0.7f, 1.4f, 0.7f, 150.f, 7000);
		Fern.Parts.Add(Part(EShape::Cone, FLinearColor(0.12f, 0.36f, 0.08f), FVector(0, 0, 25), FVector(1.1f, 1.1f, 0.55f)));

		FExpFoliageType& Moss = AddType(EExpRegion::Forest, 90.f, 0.7f, 1.6f, 0.6f, 100.f, 50000);
		Moss.Parts.Add(Part(EShape::Sphere, FLinearColor(0.28f, 0.32f, 0.22f), FVector(0, 0, 40), FVector(3.f, 2.5f, 1.6f), true));

		FExpFoliageType& Shroom = AddType(EExpRegion::Forest, 150.f, 0.6f, 1.8f, 0.8f, 150.f, 12000);
		Shroom.Parts.Add(Part(EShape::Cylinder, FLinearColor(0.85f, 0.85f, 0.8f), FVector(0, 0, 20), FVector(0.12f, 0.12f, 0.4f)));
		Shroom.Parts.Add(Part(EShape::Sphere, FLinearColor(0.4f, 1.f, 0.6f), FVector(0, 0, 45), FVector(0.5f, 0.5f, 0.25f)));
	}

	// Canyon
	{
		const FLinearColor F = ExpData::Region(EExpRegion::Canyon).Foliage;
		FExpFoliageType& Cactus = AddType(EExpRegion::Canyon, 130.f, 0.7f, 1.5f, 0.8f, 200.f, 40000);
		Cactus.Parts.Add(Part(EShape::Cylinder, FLinearColor(0.22f, 0.38f, 0.14f), FVector(0, 0, 175), FVector(0.5f, 0.5f, 3.5f), true));
		Cactus.Parts.Add(Part(EShape::Cylinder, FLinearColor(0.22f, 0.38f, 0.14f), FVector(40, 0, 200), FVector(0.25f, 0.25f, 0.8f), false, FRotator(90, 0, 0)));
		Cactus.Parts.Add(Part(EShape::Cylinder, FLinearColor(0.22f, 0.38f, 0.14f), FVector(75, 0, 255), FVector(0.25f, 0.25f, 1.2f)));

		FExpFoliageType& Boulder = AddType(EExpRegion::Canyon, 140.f, 0.6f, 1.8f, 0.6f, 100.f, 60000);
		Boulder.Parts.Add(Part(EShape::Sphere, FLinearColor(0.5f, 0.22f, 0.12f), FVector(0, 0, 60), FVector(5.f, 4.f, 3.f), true));

		FExpFoliageType& Shrub = AddType(EExpRegion::Canyon, 500.f, 0.6f, 1.4f, 0.75f, 150.f, 9000);
		Shrub.Parts.Add(Part(EShape::Sphere, F, FVector(0, 0, 25), FVector(1.2f, 1.2f, 0.7f)));

		FExpFoliageType& Hoodoo = AddType(EExpRegion::Canyon, 6.f, 1.f, 2.5f, 0.8f, 300.f, 150000);
		Hoodoo.Parts.Add(Part(EShape::Cylinder, FLinearColor(0.55f, 0.25f, 0.12f), FVector(0, 0, 900), FVector(8.f, 8.f, 20.f), true));
		Hoodoo.Parts.Add(Part(EShape::Cylinder, FLinearColor(0.66f, 0.42f, 0.25f), FVector(0, 0, 1900), FVector(8.6f, 8.6f, 1.f), true));
	}

	// Frost
	{
		const FLinearColor F = ExpData::Region(EExpRegion::Frost).Foliage;
		FExpFoliageType& Pine = AddType(EExpRegion::Frost, 220.f, 0.8f, 1.5f, 0.75f, 300.f, 80000);
		Pine.Parts.Add(Part(EShape::Cylinder, Bark, FVector(0, 0, 250), FVector(0.45f, 0.45f, 5.f), true));
		Pine.Parts.Add(Part(EShape::Cone, F, FVector(0, 0, 750), FVector(4.5f, 4.5f, 7.f)));
		Pine.Parts.Add(Part(EShape::Cone, FLinearColor(0.85f, 0.9f, 0.95f), FVector(0, 0, 1150), FVector(3.2f, 3.2f, 4.f)));

		FExpFoliageType& Ice = AddType(EExpRegion::Frost, 80.f, 0.6f, 1.6f, 0.6f, 300.f, 60000);
		Ice.Parts.Add(Part(EShape::Cone, FLinearColor(0.6f, 0.85f, 1.f), FVector(0, 0, 250), FVector(1.4f, 1.4f, 5.5f), true));

		FExpFoliageType& Stones = AddType(EExpRegion::Frost, 110.f, 0.6f, 1.8f, 0.6f, 300.f, 50000);
		Stones.Parts.Add(Part(EShape::Sphere, FLinearColor(0.35f, 0.37f, 0.42f), FVector(0, 0, 40), FVector(3.f, 2.5f, 1.8f), true));
	}

	// Caldera
	{
		FExpFoliageType& Spike = AddType(EExpRegion::Caldera, 130.f, 0.6f, 1.8f, 0.6f, 200.f, 60000);
		Spike.Parts.Add(Part(EShape::Cone, FLinearColor(0.04f, 0.03f, 0.05f), FVector(0, 0, 330), FVector(2.f, 2.f, 7.f), true));

		FExpFoliageType& Dead = AddType(EExpRegion::Caldera, 70.f, 0.8f, 1.4f, 0.75f, 200.f, 60000);
		Dead.Parts.Add(Part(EShape::Cylinder, FLinearColor(0.12f, 0.1f, 0.09f), FVector(0, 0, 300), FVector(0.45f, 0.45f, 6.f), true));
		Dead.Parts.Add(Part(EShape::Cylinder, FLinearColor(0.12f, 0.1f, 0.09f), FVector(0, 60, 480), FVector(0.25f, 0.25f, 2.5f), false, FRotator(0, 0, 40)));

		FExpFoliageType& Ash = AddType(EExpRegion::Caldera, 120.f, 0.6f, 1.8f, 0.6f, 200.f, 50000);
		Ash.Parts.Add(Part(EShape::Sphere, FLinearColor(0.2f, 0.18f, 0.17f), FVector(0, 0, 40), FVector(3.f, 2.6f, 1.6f), true));

		FExpFoliageType& Vent = AddType(EExpRegion::Caldera, 10.f, 0.8f, 1.5f, 0.8f, 200.f, 60000);
		Vent.Parts.Add(Part(EShape::Cone, FLinearColor(0.1f, 0.08f, 0.08f), FVector(0, 0, 60), FVector(3.f, 3.f, 1.5f), true));
		Vent.Parts.Add(Part(EShape::Sphere, FLinearColor(1.f, 0.35f, 0.05f), FVector(0, 0, 130), FVector(1.2f, 1.2f, 0.4f)));
	}

	return Types;
}

UHierarchicalInstancedStaticMeshComponent* AExpWorldGenerator::MakeHISM(const FExpFoliagePart& Part, int32 CullDistance)
{
	UHierarchicalInstancedStaticMeshComponent* H = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
	H->SetMobility(EComponentMobility::Static);
	H->SetStaticMesh(Mesh(Part.Shape));
	H->SetMaterial(0, Material(Part.Color));
	H->SetCullDistances(0, CullDistance);
	H->SetCanEverAffectNavigation(false);
	if (Part.bCollision)
	{
		H->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	}
	else
	{
		H->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	H->SetupAttachment(Root);
	H->RegisterComponent();
	AddInstanceComponent(H);
	FoliageComponents.Add(H);
	return H;
}

void AExpWorldGenerator::BuildFoliage()
{
	const TArray<FExpFoliageType> Types = MakeFoliageTypes();

	for (int32 TypeIndex = 0; TypeIndex < Types.Num(); ++TypeIndex)
	{
		const FExpFoliageType& Type = Types[TypeIndex];
		const float Density = Type.DensityPerKm2 * FoliageDensityScale;
		if (Density <= 0.f || Type.Parts.Num() == 0)
		{
			continue;
		}

		const float Step = FMath::Sqrt(1.0e10f / Density);
		const FVector2D Center = ExpData::Region(Type.Region).Center;
		const float Extent = 250000.f;
		const float MinX = FMath::Max(-ExpWorld::HalfSize, (float)Center.X - Extent);
		const float MaxX = FMath::Min(ExpWorld::HalfSize, (float)Center.X + Extent);
		const float MinY = FMath::Max(-ExpWorld::HalfSize, (float)Center.Y - Extent);
		const float MaxY = FMath::Min(ExpWorld::HalfSize, (float)Center.Y + Extent);
		const int32 NX = FMath::Max(1, FMath::FloorToInt((MaxX - MinX) / Step));
		const int32 NY = FMath::Max(1, FMath::FloorToInt((MaxY - MinY) / Step));

		TArray<TArray<FTransform>> Rows;
		Rows.SetNum(NY);

		ParallelFor(NY, [&](int32 Row)
		{
			FRandomStream Rand(TypeIndex * 7919 + Row * 104729 + 17);
			for (int32 Col = 0; Col < NX; ++Col)
			{
				const float X = MinX + (Col + Rand.FRand()) * Step;
				const float Y = MinY + (Row + Rand.FRand()) * Step;
				const float Yaw = Rand.FRandRange(0.f, 360.f);
				const float Sc = Rand.FRandRange(Type.MinScale, Type.MaxScale);
				const float TiltA = Rand.FRandRange(-4.f, 4.f);
				const float TiltB = Rand.FRandRange(-4.f, 4.f);

				if (ExpWorld::GetRegion(X, Y) != Type.Region)
				{
					continue;
				}
				if (IsExcluded(FVector2D(X, Y)))
				{
					continue;
				}
				const float H = ExpWorld::GetMeshHeight(X, Y);
				if (H < Type.MinHeight)
				{
					continue;
				}
				if (ExpWorld::GetNormalZ(X, Y) < Type.MinNormalZ)
				{
					continue;
				}
				Rows[Row].Add(FTransform(FRotator(TiltA, Yaw, TiltB), FVector(X, Y, H - 15.f), FVector(Sc)));
			}
		});

		TArray<FTransform> All;
		for (const TArray<FTransform>& Row : Rows)
		{
			All.Append(Row);
		}
		if (All.Num() == 0)
		{
			continue;
		}

		for (const FExpFoliagePart& P : Type.Parts)
		{
			UHierarchicalInstancedStaticMeshComponent* H = MakeHISM(P, Type.CullDistance);
			const FTransform Local(P.Rotation, P.Offset, P.Scale);
			TArray<FTransform> PartTransforms;
			PartTransforms.Reserve(All.Num());
			for (const FTransform& Base : All)
			{
				PartTransforms.Add(Local * Base);
			}
			H->AddInstances(PartTransforms, false, true);
		}
	}
}

// ------------------------------------------------------------------------------------------------
// Monsters
// ------------------------------------------------------------------------------------------------

void AExpWorldGenerator::PlanMonsters()
{
	MonsterSpawns.Reset();
	FRandomStream Rand(424242);
	const FVector2D HQ = ExpData::MainBase().Location;

	for (int32 R = 0; R < ExpRegionCount; ++R)
	{
		const EExpRegion Region = (EExpRegion)R;
		const TArray<FExpMonsterDef>& Defs = ExpData::MonstersFor(Region);
		if (Defs.Num() == 0)
		{
			continue;
		}
		const FVector2D Center = ExpData::Region(Region).Center;
		const int32 Packs = FMath::Max(0, FMath::RoundToInt(10.f * MonsterDensityScale));
		int32 Placed = 0;

		for (int32 Try = 0; Try < 800 && Placed < Packs; ++Try)
		{
			const float Rad = 190000.f * FMath::Sqrt(Rand.FRand());
			const float Ang = Rand.FRand() * 2.f * PI;
			const FVector2D P = Center + FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * Rad;
			if (FMath::Abs(P.X) > ExpWorld::HalfSize * 0.78f || FMath::Abs(P.Y) > ExpWorld::HalfSize * 0.78f)
			{
				continue;
			}
			if (ExpWorld::GetRegion(P.X, P.Y) != Region || FVector2D::Distance(P, HQ) < 15000.f)
			{
				continue;
			}
			if (ExpWorld::GetMeshHeight(P.X, P.Y) < 160.f || ExpWorld::GetNormalZ(P.X, P.Y) < 0.8f)
			{
				continue;
			}
			bool bBlocked = false;
			for (const FExpCampDef& Camp : ExpData::Camps())
			{
				bBlocked |= FVector2D::Distance(P, Camp.Location) < 9000.f;
			}
			for (const FExpBossDef& Boss : ExpData::Bosses())
			{
				bBlocked |= FVector2D::Distance(P, Boss.Location) < 10000.f;
			}
			if (bBlocked)
			{
				continue;
			}

			const float Roll = Rand.FRand();
			const int32 DefIndex = Roll < 0.45f ? 0 : (Roll < 0.8f ? 1 : 2);
			const int32 Count = (Defs[DefIndex].Style == 3) ? 1 : Rand.RandRange(2, 3);
			for (int32 k = 0; k < Count; ++k)
			{
				const FVector2D Off(Rand.FRandRange(-600.f, 600.f), Rand.FRandRange(-600.f, 600.f));
				FExpMonsterSpawn Spawn;
				Spawn.Location = ExpWorld::GroundPoint(P.X + Off.X, P.Y + Off.Y, 0.f);
				Spawn.Region = Region;
				Spawn.DefIndex = DefIndex;
				MonsterSpawns.Add(Spawn);
			}
			++Placed;
		}
	}
}

void AExpWorldGenerator::SpawnMonster(int32 Index)
{
	if (!MonsterSpawns.IsValidIndex(Index))
	{
		return;
	}
	FExpMonsterSpawn& Spawn = MonsterSpawns[Index];
	const TArray<FExpMonsterDef>& Defs = ExpData::MonstersFor(Spawn.Region);
	if (!Defs.IsValidIndex(Spawn.DefIndex))
	{
		return;
	}
	const FExpMonsterDef& Def = Defs[Spawn.DefIndex];

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Loc = Spawn.Location + FVector(0.f, 0.f, 80.f * Def.Scale);
	AExpMonster* Monster = GetWorld()->SpawnActor<AExpMonster>(AExpMonster::StaticClass(), Loc, FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), Params);
	if (Monster)
	{
		Monster->InitMonster(Def, Spawn.Region, Index, this);
		Spawn.Actor = Monster;
		Spawn.RespawnAt = -1.f;
	}
}

void AExpWorldGenerator::OnMonsterKilled(int32 SpawnIndex)
{
	if (MonsterSpawns.IsValidIndex(SpawnIndex))
	{
		MonsterSpawns[SpawnIndex].Actor = nullptr;
		MonsterSpawns[SpawnIndex].RespawnAt = GetWorld()->GetTimeSeconds() + MonsterRespawnSeconds;
	}
}

void AExpWorldGenerator::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		return;
	}
	const float Now = GetWorld()->GetTimeSeconds();
	for (int32 i = 0; i < MonsterSpawns.Num(); ++i)
	{
		const FExpMonsterSpawn& Spawn = MonsterSpawns[i];
		if (Spawn.RespawnAt > 0.f && Now >= Spawn.RespawnAt && FVector::Dist(Player->GetActorLocation(), Spawn.Location) > 9000.f)
		{
			SpawnMonster(i);
		}
	}
}
