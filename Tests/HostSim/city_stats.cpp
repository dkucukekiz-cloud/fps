// Prints statistics of the generated city layout. Used to fill the design documentation with
// measured numbers instead of guesses. Build and run through Tests/HostSim/run_host_tests.sh --stats.

#include "CoreMinimal.h" // host shim

#include <cstdio>
#include <map>

#include "Sim/NPCityLayout.h"

int main()
{
	FNPCityConfig Config;
	FNPCityLayout Layout;
	FNPCityGenerator::Generate(Config, Layout);

	const char* DistrictNames[] = { "Financial", "Midtown", "Commercial", "Residential", "Industrial", "Civic", "Entertainment", "Park", "Waterfront" };

	std::printf("World: %.0f m x %.0f m\n", (Layout.WorldMaxX - Layout.WorldMinX) / 100.0, (Layout.WorldMaxY - Layout.WorldMinY) / 100.0);
	std::printf("Avenues: %d, streets: %d, roads: %zu, blocks: %zu, buildings: %zu\n",
		Layout.NumAvenues, Layout.NumStreets, Layout.Roads.size(), Layout.Blocks.size(), Layout.Buildings.size());

	std::map<int, int> BlockCount;
	std::map<int, int> BuildingCount;
	std::map<int, double> HeightSum;
	std::map<int, double> HeightMax;
	std::map<int, double> HeightMin;
	std::map<int, double> FootprintSum;
	for (const FNPCityBlock& Block : Layout.Blocks)
	{
		BlockCount[static_cast<int>(Block.District)]++;
	}
	for (const FNPCityBuilding& Building : Layout.Buildings)
	{
		const int Key = static_cast<int>(Building.District);
		BuildingCount[Key]++;
		HeightSum[Key] += Building.Height;
		HeightMax[Key] = FMath::Max(HeightMax[Key], Building.Height);
		HeightMin[Key] = (HeightMin.count(Key) == 0) ? Building.Height : FMath::Min(HeightMin[Key], Building.Height);
		FootprintSum[Key] += Building.Footprint.Width() * Building.Footprint.Height();
	}

	std::printf("\n%-14s %8s %10s %10s %10s %10s %12s\n", "District", "Blocks", "Buildings", "MinH(m)", "AvgH(m)", "MaxH(m)", "Footpr.(ha)");
	for (int Index = 0; Index < 9; ++Index)
	{
		const int Count = BuildingCount.count(Index) ? BuildingCount[Index] : 0;
		const double Avg = Count > 0 ? HeightSum[Index] / Count : 0.0;
		std::printf("%-14s %8d %10d %10.1f %10.1f %10.1f %12.2f\n",
			DistrictNames[Index], BlockCount[Index], Count,
			Count > 0 ? HeightMin[Index] / 100.0 : 0.0, Avg / 100.0, HeightMax[Index] / 100.0, FootprintSum[Index] / 1.0e8);
	}

	int Landmarks = 0;
	double Tallest = 0.0;
	for (const FNPCityBuilding& Building : Layout.Buildings)
	{
		if (Building.LandmarkType != 0) { ++Landmarks; }
		Tallest = FMath::Max(Tallest, Building.Height);
	}
	std::printf("\nLandmarks: %d, tallest building: %.1f m\n", Landmarks, Tallest / 100.0);
	return 0;
}
