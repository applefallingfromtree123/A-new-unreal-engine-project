#include "ExpWorld.h"

namespace ExpWorld
{
	namespace
	{
		struct FFlattenSite
		{
			FVector2D Center;
			float Radius;
			float Height;
		};

		TArray<FFlattenSite> GFlattenSites;
		FVector2D GCenters[ExpRegionCount];
		float GGridSpacing = 625.f;
		bool bGInitialized = false;

		float Fbm(float X, float Y, float Scale, int32 Octaves, float Offset)
		{
			float Sum = 0.f;
			float Amp = 1.f;
			float Norm = 0.f;
			float S = Scale;
			for (int32 i = 0; i < Octaves; ++i)
			{
				Sum += Amp * Noise(X, Y, S, Offset + i * 3.17f);
				Norm += Amp;
				Amp *= 0.5f;
				S *= 0.5f;
			}
			return Sum / Norm;
		}

		/** Ridged multifractal in [0, 1]; 1 on ridges. */
		float Ridged(float X, float Y, float Scale, int32 Octaves, float Offset)
		{
			float Sum = 0.f;
			float Amp = 1.f;
			float Norm = 0.f;
			float S = Scale;
			for (int32 i = 0; i < Octaves; ++i)
			{
				const float N = 1.f - FMath::Abs(Noise(X, Y, S, Offset + i * 5.31f));
				Sum += Amp * N * N;
				Norm += Amp;
				Amp *= 0.5f;
				S *= 0.5f;
			}
			return Sum / Norm;
		}

		float RegionHeight(int32 R, float X, float Y)
		{
			switch (R)
			{
			case 0: // Shore: low dunes and beaches
				return 380.f + 520.f * Fbm(X, Y, 45000.f, 4, 3.1f) + 120.f * Noise(X, Y, 5000.f, 9.7f);

			case 1: // Forest: rolling hills
				return 2300.f + 2100.f * Fbm(X, Y, 70000.f, 5, 5.3f);

			case 2: // Canyon: terraced mesas cut by ridged canyons
			{
				const float Base = 3200.f + 2600.f * Fbm(X, Y, 80000.f, 4, 7.7f);
				const float Step = 900.f;
				const float Tt = Base / Step;
				const float Fl = FMath::FloorToFloat(Tt);
				const float Fr = Tt - Fl;
				const float Terraced = (Fl + FMath::SmoothStep(0.4f, 0.6f, Fr)) * Step;
				const float Ridge = Ridged(X, Y, 55000.f, 3, 2.2f);
				return Terraced - 2600.f * FMath::Pow(Ridge, 5.f);
			}

			case 3: // Frost: high ridged mountains
				return 4200.f + 7500.f * Ridged(X, Y, 95000.f, 5, 13.9f) + 600.f * Fbm(X, Y, 20000.f, 3, 4.4f);

			case 4: // Caldera: volcanic ring with a gap toward the south (toward HQ)
			{
				const FVector2D C = GCenters[4];
				const float Dx = X - (float)C.X;
				const float Dy = Y - (float)C.Y;
				const float D = FMath::Sqrt(Dx * Dx + Dy * Dy);
				const float Ang = FMath::Atan2(Dy, Dx);
				const float AngDiff = FMath::FindDeltaAngleRadians(Ang, -HALF_PI);
				const float Gap = 1.f - 0.85f * FMath::Exp(-FMath::Square(AngDiff / 0.35f));
				const float Rim = 9500.f * FMath::Exp(-FMath::Square((D - 45000.f) / 20000.f)) * Gap;
				const float Crater = (D < 40000.f) ? -900.f * (1.f - D / 40000.f) : 0.f;
				return 2600.f + 1200.f * Fbm(X, Y, 40000.f, 4, 8.8f) + Rim + Crater;
			}
			}
			return 0.f;
		}

		float RawHeight(float X, float Y)
		{
			float W[ExpRegionCount];
			GetRegionWeights(X, Y, W);
			float H = 0.f;
			float WSum = 0.f;
			for (int32 i = 0; i < ExpRegionCount; ++i)
			{
				if (W[i] > 0.002f)
				{
					H += W[i] * RegionHeight(i, X, Y);
					WSum += W[i];
				}
			}
			H /= FMath::Max(WSum, KINDA_SMALL_NUMBER);

			// Island falloff into the ocean.
			const float E = FMath::Max(FMath::Abs(X), FMath::Abs(Y)) / HalfSize + 0.04f * Noise(X, Y, 30000.f, 21.f);
			const float Ft = FMath::SmoothStep(0.8f, 0.97f, E);
			return FMath::Lerp(H, -5000.f, Ft);
		}
	}

	float Noise(float X, float Y, float Scale, float Offset)
	{
		return FMath::PerlinNoise2D(FVector2D(X / Scale + Offset, Y / Scale + Offset * 0.7f));
	}

	void Initialize(float InGridSpacing)
	{
		GGridSpacing = FMath::Max(50.f, InGridSpacing);
		if (bGInitialized)
		{
			return;
		}

		for (int32 i = 0; i < ExpRegionCount; ++i)
		{
			GCenters[i] = ExpData::Region((EExpRegion)i).Center;
		}

		// Touch the static tables on the game thread so worker threads never initialize them.
		ExpData::Journal();
		ExpData::Bosses();
		ExpData::Camps();

		GFlattenSites.Reset();
		for (const FExpCampDef& Camp : ExpData::Camps())
		{
			FFlattenSite Site;
			Site.Center = Camp.Location;
			Site.Radius = Camp.bMain ? 6000.f : 2500.f;
			Site.Height = FMath::Max(RawHeight(Camp.Location.X, Camp.Location.Y), 300.f);
			GFlattenSites.Add(Site);
		}
		for (const FExpBossDef& Boss : ExpData::Bosses())
		{
			FFlattenSite Site;
			Site.Center = Boss.Location;
			Site.Radius = 6500.f;
			Site.Height = FMath::Max(RawHeight(Boss.Location.X, Boss.Location.Y), 300.f);
			GFlattenSites.Add(Site);
		}
		bGInitialized = true;
	}

	bool IsInitialized()
	{
		return bGInitialized;
	}

	float GetGridSpacing()
	{
		return GGridSpacing;
	}

	void GetRegionWeights(float X, float Y, float OutWeights[ExpRegionCount])
	{
		const float WX = X + 25000.f * Noise(X, Y, 90000.f, 11.3f);
		const float WY = Y + 25000.f * Noise(X, Y, 90000.f, 47.1f);
		float D[ExpRegionCount];
		float DMin = TNumericLimits<float>::Max();
		for (int32 i = 0; i < ExpRegionCount; ++i)
		{
			const float Dx = WX - (float)GCenters[i].X;
			const float Dy = WY - (float)GCenters[i].Y;
			D[i] = FMath::Sqrt(Dx * Dx + Dy * Dy);
			DMin = FMath::Min(DMin, D[i]);
		}
		float Sum = 0.f;
		for (int32 i = 0; i < ExpRegionCount; ++i)
		{
			OutWeights[i] = FMath::Exp(-(D[i] - DMin) / 25000.f);
			Sum += OutWeights[i];
		}
		for (int32 i = 0; i < ExpRegionCount; ++i)
		{
			OutWeights[i] /= Sum;
		}
	}

	EExpRegion GetRegion(float X, float Y)
	{
		float W[ExpRegionCount];
		GetRegionWeights(X, Y, W);
		int32 Best = 0;
		for (int32 i = 1; i < ExpRegionCount; ++i)
		{
			if (W[i] > W[Best])
			{
				Best = i;
			}
		}
		return (EExpRegion)Best;
	}

	float GetHeight(float X, float Y)
	{
		float H = RawHeight(X, Y);
		for (const FFlattenSite& S : GFlattenSites)
		{
			const float Dx = X - (float)S.Center.X;
			const float Dy = Y - (float)S.Center.Y;
			const float Outer = S.Radius * 2.2f;
			const float D2 = Dx * Dx + Dy * Dy;
			if (D2 < Outer * Outer)
			{
				const float A = 1.f - FMath::SmoothStep(S.Radius, Outer, FMath::Sqrt(D2));
				H = FMath::Lerp(H, S.Height, A);
			}
		}
		return H;
	}

	float GetMeshHeight(float X, float Y)
	{
		// The terrain mesh is a regular grid starting at -HalfSize with spacing GGridSpacing.
		// Each quad (v00, v10, v01, v11) is split along the v10-v01 diagonal.
		const float S = GGridSpacing;
		const float GX = (X + HalfSize) / S;
		const float GY = (Y + HalfSize) / S;
		const float IX = FMath::FloorToFloat(GX);
		const float IY = FMath::FloorToFloat(GY);
		const float FX = GX - IX;
		const float FY = GY - IY;
		const float X0 = -HalfSize + IX * S;
		const float Y0 = -HalfSize + IY * S;
		const float H00 = GetHeight(X0, Y0);
		const float H10 = GetHeight(X0 + S, Y0);
		const float H01 = GetHeight(X0, Y0 + S);
		if (FX + FY <= 1.f)
		{
			return H00 + FX * (H10 - H00) + FY * (H01 - H00);
		}
		const float H11 = GetHeight(X0 + S, Y0 + S);
		return H11 + (1.f - FX) * (H01 - H11) + (1.f - FY) * (H10 - H11);
	}

	float GetNormalZ(float X, float Y)
	{
		const float D = 300.f;
		const float HX = GetHeight(X + D, Y) - GetHeight(X - D, Y);
		const float HY = GetHeight(X, Y + D) - GetHeight(X, Y - D);
		const FVector N = FVector(-HX / (2.f * D), -HY / (2.f * D), 1.f).GetSafeNormal();
		return (float)N.Z;
	}
}
