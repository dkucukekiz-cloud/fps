// Procedural Manhattan-style city layout generator. See NPCityLayout.h.

#include "Sim/NPCityLayout.h"
#include "Sim/NPRandom.h"

namespace NPCityPrivate
{
	/** Per-district building statistics. Lengths in cm. */
	struct FDistrictParams
	{
		double MinLotWidth;
		double MaxLotWidth;
		double MinHeight;
		double MaxHeight;
		double TallChance;
		double TallMinHeight;
		double TallMaxHeight;
		double AlleyChance;
		double MaxSetback;
		int32 StyleCount;
	};

	FDistrictParams GetDistrictParams(ENPDistrictType District)
	{
		switch (District)
		{
		case ENPDistrictType::Financial:
			return { 3000.0, 7000.0, 12000.0, 32000.0, 0.25, 30000.0, 42000.0, 0.10, 200.0, 6 };
		case ENPDistrictType::Midtown:
			return { 2500.0, 6000.0, 8000.0, 24000.0, 0.18, 24000.0, 34000.0, 0.12, 200.0, 6 };
		case ENPDistrictType::Commercial:
			return { 2200.0, 5000.0, 4000.0, 14000.0, 0.10, 14000.0, 20000.0, 0.15, 250.0, 5 };
		case ENPDistrictType::Entertainment:
			return { 2000.0, 4500.0, 3000.0, 11000.0, 0.08, 11000.0, 16000.0, 0.15, 300.0, 4 };
		case ENPDistrictType::Civic:
			return { 4000.0, 12000.0, 2000.0, 6000.0, 0.05, 6000.0, 9000.0, 0.25, 600.0, 4 };
		case ENPDistrictType::Residential:
			return { 1800.0, 4000.0, 1500.0, 6500.0, 0.06, 6500.0, 12000.0, 0.18, 350.0, 6 };
		case ENPDistrictType::Industrial:
			return { 4000.0, 10000.0, 1000.0, 3000.0, 0.02, 3000.0, 4500.0, 0.30, 400.0, 4 };
		case ENPDistrictType::Waterfront:
			return { 2500.0, 7000.0, 1000.0, 4000.0, 0.04, 4000.0, 7000.0, 0.25, 500.0, 4 };
		default:
			return { 2000.0, 5000.0, 2000.0, 8000.0, 0.05, 8000.0, 12000.0, 0.15, 300.0, 4 };
		}
	}

	uint32 Hash2D(int32 X, int32 Y, uint32 Seed)
	{
		uint32 Hash = static_cast<uint32>(X) * 374761393u + static_cast<uint32>(Y) * 668265263u + Seed * 2246822519u;
		Hash = (Hash ^ (Hash >> 13)) * 1274126177u;
		Hash ^= (Hash >> 16);
		return Hash;
	}

	double HashToUnit(int32 X, int32 Y, uint32 Seed)
	{
		return static_cast<double>(Hash2D(X, Y, Seed) & 0x00FFFFFFu) / static_cast<double>(0x01000000u);
	}

	/** Smooth 2D value noise in [0,1]. */
	double ValueNoise(double X, double Y, uint32 Seed)
	{
		const int32 X0 = FMath::FloorToInt(X);
		const int32 Y0 = FMath::FloorToInt(Y);
		const double FracX = X - static_cast<double>(X0);
		const double FracY = Y - static_cast<double>(Y0);
		const double SmoothX = FracX * FracX * (3.0 - 2.0 * FracX);
		const double SmoothY = FracY * FracY * (3.0 - 2.0 * FracY);

		const double N00 = HashToUnit(X0, Y0, Seed);
		const double N10 = HashToUnit(X0 + 1, Y0, Seed);
		const double N01 = HashToUnit(X0, Y0 + 1, Seed);
		const double N11 = HashToUnit(X0 + 1, Y0 + 1, Seed);

		const double Lower = N00 + (N10 - N00) * SmoothX;
		const double Upper = N01 + (N11 - N01) * SmoothX;
		return Lower + (Upper - Lower) * SmoothY;
	}

	/** Hand placed landmark slots. U/V are normalised world coordinates. */
	struct FLandmarkSpec
	{
		double U;
		double V;
		int32 Type;
		double Height;
		double FootprintFraction;
		ENPDistrictType RequiredDistrict;
	};

	const FLandmarkSpec LandmarkSpecs[] =
	{
		{ 0.02, -0.80, static_cast<int32>(ENPLandmarkType::SupertallTower), 54100.0, 0.45, ENPDistrictType::Financial },
		{ -0.10, -0.25, static_cast<int32>(ENPLandmarkType::SpireTower), 44300.0, 0.50, ENPDistrictType::Midtown },
		{ 0.30, -0.05, static_cast<int32>(ENPLandmarkType::DecoTower), 38100.0, 0.50, ENPDistrictType::Midtown },
		{ 0.38, -0.32, static_cast<int32>(ENPLandmarkType::NeonTower), 15000.0, 0.55, ENPDistrictType::Entertainment },
		{ -0.45, 0.55, static_cast<int32>(ENPLandmarkType::ClockTower), 12000.0, 0.35, ENPDistrictType::Residential },
		{ -0.55, -0.30, static_cast<int32>(ENPLandmarkType::Courthouse), 6000.0, 0.60, ENPDistrictType::Civic },
		{ 0.70, -0.45, static_cast<int32>(ENPLandmarkType::Stadium), 4500.0, 0.85, ENPDistrictType::Industrial }
	};

	void AddBuilding(const FNPCityBlock& Block, const FNPGridRect& Footprint, double Height, int32 Floors, int32 StyleIndex, int32 Seed, int32 LandmarkType, double GroundZ, FNPCityLayout& Layout)
	{
		FNPCityBuilding Building;
		Building.Id = static_cast<int32>(Layout.Buildings.size());
		Building.BlockId = Block.Id;
		Building.District = Block.District;
		Building.Footprint = Footprint;
		Building.BaseZ = GroundZ;
		Building.Height = Height;
		Building.Floors = Floors;
		Building.StyleIndex = StyleIndex;
		Building.Seed = Seed;
		Building.LandmarkType = LandmarkType;
		Layout.Buildings.push_back(Building);
	}

	void PopulateBlock(const FNPCityBlock& Block, const FNPCityConfig& Config, FNPRandom& Random, FNPCityLayout& Layout)
	{
		if (Block.bIsPark)
		{
			return;
		}

		if (Block.LandmarkType != 0)
		{
			// One landmark building centred in the block; the rest of the block becomes plaza.
			const double InsetX = Block.Bounds.Width() * (1.0 - Block.LandmarkFootprintFraction) * 0.5;
			const double InsetY = Block.Bounds.Height() * (1.0 - Block.LandmarkFootprintFraction) * 0.5;
			const FNPGridRect Footprint(
				Block.Bounds.MinX + InsetX, Block.Bounds.MinY + InsetY,
				Block.Bounds.MaxX - InsetX, Block.Bounds.MaxY - InsetY);
			const int32 Floors = FMath::Max(1, FMath::RoundToInt(Block.LandmarkHeight / Config.FloorHeight));
			AddBuilding(Block, Footprint, static_cast<double>(Floors) * Config.FloorHeight, Floors, 0, static_cast<int32>(Random.Next()), Block.LandmarkType, Config.GroundZ, Layout);
			return;
		}

		const FDistrictParams Params = GetDistrictParams(Block.District);
		const double MaxWidth = FMath::Min(Params.MaxLotWidth, Block.Bounds.Width());
		const double MinWidth = FMath::Min(Params.MinLotWidth, MaxWidth);

		double CursorX = Block.Bounds.MinX;
		for (;;)
		{
			const double Remaining = Block.Bounds.MaxX - CursorX;
			if (Remaining < MinWidth * 0.6)
			{
				break;
			}

			double LotWidth = Random.Range(MinWidth, MaxWidth);
			if (Remaining - LotWidth < MinWidth)
			{
				LotWidth = Remaining; // absorb the tail into the last lot
			}

			const double Setback = Random.Range(0.0, Params.MaxSetback);
			const FNPGridRect Footprint(
				CursorX + Setback, Block.Bounds.MinY + Setback,
				CursorX + LotWidth - Setback, Block.Bounds.MaxY - Setback);

			double Height = Random.Range(Params.MinHeight, Params.MaxHeight);
			if (Random.Chance(Params.TallChance))
			{
				Height = Random.Range(Params.TallMinHeight, Params.TallMaxHeight);
			}
			const int32 Floors = FMath::Max(1, FMath::RoundToInt(Height / Config.FloorHeight));
			Height = static_cast<double>(Floors) * Config.FloorHeight;

			const int32 StyleIndex = Random.RangeInt(0, Params.StyleCount - 1);
			AddBuilding(Block, Footprint, Height, Floors, StyleIndex, static_cast<int32>(Random.Next()), 0, Config.GroundZ, Layout);

			CursorX += LotWidth;
			if (CursorX >= Block.Bounds.MaxX - 1.0)
			{
				break;
			}
			if (Random.Chance(Params.AlleyChance))
			{
				CursorX += Config.AlleyWidth;
				if (Block.Bounds.MaxX - CursorX < MinWidth)
				{
					break;
				}
			}
		}
	}

	void ApplyLandmarks(const FNPCityConfig& Config, FNPCityLayout& Layout)
	{
		const double HalfX = Config.WorldSizeX * 0.5;
		const double HalfY = Config.WorldSizeY * 0.5;

		for (const FLandmarkSpec& Spec : LandmarkSpecs)
		{
			const double TargetX = Spec.U * HalfX;
			const double TargetY = Spec.V * HalfY;

			FNPCityBlock* BestBlock = nullptr;
			double BestDistanceSq = 0.0;
			for (FNPCityBlock& Block : Layout.Blocks)
			{
				if (Block.District != Spec.RequiredDistrict || Block.LandmarkType != 0 || Block.bIsPark)
				{
					continue;
				}
				const double DeltaX = Block.Bounds.CenterX() - TargetX;
				const double DeltaY = Block.Bounds.CenterY() - TargetY;
				const double DistanceSq = DeltaX * DeltaX + DeltaY * DeltaY;
				if (BestBlock == nullptr || DistanceSq < BestDistanceSq)
				{
					BestBlock = &Block;
					BestDistanceSq = DistanceSq;
				}
			}

			if (BestBlock != nullptr)
			{
				BestBlock->LandmarkType = Spec.Type;
				BestBlock->LandmarkHeight = Spec.Height;
				BestBlock->LandmarkFootprintFraction = Spec.FootprintFraction;
			}
		}
	}
}

ENPDistrictType FNPCityGenerator::ClassifyDistrict(double U, double V, bool bOuterRing, const FNPCityConfig& Config, uint32 Seed)
{
	const double Noise = NPCityPrivate::ValueNoise(U * 3.0 + 17.0, V * 3.0 + 29.0, Seed);
	const double Jitter = Noise - 0.5;

	if (U >= Config.ParkMinU && U <= Config.ParkMaxU && V >= Config.ParkMinV && V <= Config.ParkMaxV)
	{
		return ENPDistrictType::Park;
	}
	if (bOuterRing)
	{
		return ENPDistrictType::Waterfront;
	}
	if (V < -0.62 + Jitter * 0.12)
	{
		return ENPDistrictType::Financial;
	}

	const double EntertainmentDistance = FMath::Sqrt(FMath::Square(U - 0.38) + FMath::Square(V + 0.32));
	if (EntertainmentDistance < 0.13 + Jitter * 0.06)
	{
		return ENPDistrictType::Entertainment;
	}

	const double CivicDistance = FMath::Sqrt(FMath::Square(U + 0.55) + FMath::Square(V + 0.30));
	if (CivicDistance < 0.13 + Jitter * 0.06)
	{
		return ENPDistrictType::Civic;
	}
	if (V < 0.02 + Jitter * 0.15 && FMath::Abs(U) < 0.75)
	{
		return ENPDistrictType::Midtown;
	}
	if (FMath::Abs(U) > 0.55 && V < -0.1)
	{
		return ENPDistrictType::Industrial;
	}
	if (Noise > 0.62)
	{
		return ENPDistrictType::Commercial;
	}
	return ENPDistrictType::Residential;
}

void FNPCityGenerator::Generate(const FNPCityConfig& Config, FNPCityLayout& OutLayout)
{
	OutLayout = FNPCityLayout();

	const double HalfX = Config.WorldSizeX * 0.5;
	const double HalfY = Config.WorldSizeY * 0.5;
	OutLayout.WorldMinX = -HalfX;
	OutLayout.WorldMinY = -HalfY;
	OutLayout.WorldMaxX = HalfX;
	OutLayout.WorldMaxY = HalfY;

	const uint32 Seed = static_cast<uint32>(Config.Seed);

	// --- Road grid: evenly spaced avenues (along Y) and streets (along X) ------------------------
	const int32 NumAvenues = FMath::Max(2, FMath::RoundToInt((Config.WorldSizeX - Config.AvenueWidth) / FMath::Max(Config.AvenueSpacing, 1.0)) + 1);
	const int32 NumStreets = FMath::Max(2, FMath::RoundToInt((Config.WorldSizeY - Config.StreetWidth) / FMath::Max(Config.StreetSpacing, 1.0)) + 1);
	const double AvenueStep = (Config.WorldSizeX - Config.AvenueWidth) / static_cast<double>(NumAvenues - 1);
	const double StreetStep = (Config.WorldSizeY - Config.StreetWidth) / static_cast<double>(NumStreets - 1);
	OutLayout.NumAvenues = NumAvenues;
	OutLayout.NumStreets = NumStreets;

	std::vector<double> AvenueX(static_cast<size_t>(NumAvenues));
	std::vector<double> StreetY(static_cast<size_t>(NumStreets));
	for (int32 Index = 0; Index < NumAvenues; ++Index)
	{
		AvenueX[static_cast<size_t>(Index)] = -HalfX + Config.AvenueWidth * 0.5 + static_cast<double>(Index) * AvenueStep;
	}
	for (int32 Index = 0; Index < NumStreets; ++Index)
	{
		StreetY[static_cast<size_t>(Index)] = -HalfY + Config.StreetWidth * 0.5 + static_cast<double>(Index) * StreetStep;
	}

	for (int32 Index = 0; Index < NumAvenues; ++Index)
	{
		const double Centre = AvenueX[static_cast<size_t>(Index)];
		FNPCityRoad Road;
		Road.Id = static_cast<int32>(OutLayout.Roads.size());
		Road.bIsAvenue = true;
		Road.Bounds = FNPGridRect(Centre - Config.AvenueWidth * 0.5, -HalfY, Centre + Config.AvenueWidth * 0.5, HalfY);
		OutLayout.Roads.push_back(Road);
	}
	for (int32 Index = 0; Index < NumStreets; ++Index)
	{
		const double Centre = StreetY[static_cast<size_t>(Index)];
		FNPCityRoad Road;
		Road.Id = static_cast<int32>(OutLayout.Roads.size());
		Road.bIsAvenue = false;
		Road.Bounds = FNPGridRect(-HalfX, Centre - Config.StreetWidth * 0.5, HalfX, Centre + Config.StreetWidth * 0.5);
		OutLayout.Roads.push_back(Road);
	}

	// --- Blocks between the roads ------------------------------------------------------------------
	for (int32 AvenueIndex = 0; AvenueIndex < NumAvenues - 1; ++AvenueIndex)
	{
		for (int32 StreetIndex = 0; StreetIndex < NumStreets - 1; ++StreetIndex)
		{
			FNPCityBlock Block;
			Block.Id = static_cast<int32>(OutLayout.Blocks.size());
			Block.Bounds = FNPGridRect(
				AvenueX[static_cast<size_t>(AvenueIndex)] + Config.AvenueWidth * 0.5,
				StreetY[static_cast<size_t>(StreetIndex)] + Config.StreetWidth * 0.5,
				AvenueX[static_cast<size_t>(AvenueIndex + 1)] - Config.AvenueWidth * 0.5,
				StreetY[static_cast<size_t>(StreetIndex + 1)] - Config.StreetWidth * 0.5);

			const bool bOuterRing = (AvenueIndex == 0) || (StreetIndex == 0)
				|| (AvenueIndex == NumAvenues - 2) || (StreetIndex == NumStreets - 2);
			Block.District = ClassifyDistrict(Block.Bounds.CenterX() / HalfX, Block.Bounds.CenterY() / HalfY, bOuterRing, Config, Seed);
			Block.bIsPark = (Block.District == ENPDistrictType::Park);
			OutLayout.Blocks.push_back(Block);
		}
	}

	NPCityPrivate::ApplyLandmarks(Config, OutLayout);

	// --- Buildings ---------------------------------------------------------------------------------
	FNPRandom Random(static_cast<uint64>(Seed));
	for (const FNPCityBlock& Block : OutLayout.Blocks)
	{
		NPCityPrivate::PopulateBlock(Block, Config, Random, OutLayout);
	}
}
