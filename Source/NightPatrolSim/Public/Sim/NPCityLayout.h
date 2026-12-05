// Procedural Manhattan-style city layout.
// Pure algorithm: turns a configuration + seed into roads, blocks and building lots. The game
// module turns this data into meshes, instances, navigation and gameplay volumes.

#pragma once

#include "CoreMinimal.h"
#include <vector>

#include "NPCityLayout.generated.h"

/** District character. Drives building size, height distribution and later art direction. */
UENUM(BlueprintType)
enum class ENPDistrictType : uint8
{
	Financial UMETA(DisplayName = "Financial"),
	Midtown UMETA(DisplayName = "Midtown"),
	Commercial UMETA(DisplayName = "Commercial"),
	Residential UMETA(DisplayName = "Residential"),
	Industrial UMETA(DisplayName = "Industrial"),
	Civic UMETA(DisplayName = "Civic"),
	Entertainment UMETA(DisplayName = "Entertainment"),
	Park UMETA(DisplayName = "Park"),
	Waterfront UMETA(DisplayName = "Waterfront")
};

/** Landmark archetypes. Real geometry is authored in the content library; this is the slot id. */
UENUM(BlueprintType)
enum class ENPLandmarkType : uint8
{
	None UMETA(DisplayName = "None"),
	SupertallTower UMETA(DisplayName = "Supertall Tower"),
	SpireTower UMETA(DisplayName = "Spire Tower"),
	DecoTower UMETA(DisplayName = "Deco Tower"),
	NeonTower UMETA(DisplayName = "Neon Tower"),
	ClockTower UMETA(DisplayName = "Clock Tower"),
	Courthouse UMETA(DisplayName = "Courthouse"),
	Stadium UMETA(DisplayName = "Stadium")
};

/** Axis aligned rectangle on the ground plane (cm). */
USTRUCT(BlueprintType)
struct NIGHTPATROLSIM_API FNPGridRect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City")
	double MinX = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City")
	double MinY = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City")
	double MaxX = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City")
	double MaxY = 0.0;

	FNPGridRect() = default;

	FNPGridRect(double InMinX, double InMinY, double InMaxX, double InMaxY)
		: MinX(InMinX), MinY(InMinY), MaxX(InMaxX), MaxY(InMaxY)
	{
	}

	double Width() const { return MaxX - MinX; }
	double Height() const { return MaxY - MinY; }
	double CenterX() const { return (MinX + MaxX) * 0.5; }
	double CenterY() const { return (MinY + MaxY) * 0.5; }
	bool IsValid() const { return MaxX > MinX && MaxY > MinY; }

	/** True when the two rectangles overlap by more than Tolerance (cm) in both axes. */
	bool Intersects(const FNPGridRect& Other, double Tolerance = 0.0) const
	{
		return (MinX < Other.MaxX - Tolerance) && (MaxX > Other.MinX + Tolerance)
			&& (MinY < Other.MaxY - Tolerance) && (MaxY > Other.MinY + Tolerance);
	}

	/** True when Other lies completely inside this rectangle (shrunk by Tolerance). */
	bool Contains(const FNPGridRect& Other, double Tolerance = 0.0) const
	{
		return Other.MinX >= MinX + Tolerance && Other.MaxX <= MaxX - Tolerance
			&& Other.MinY >= MinY + Tolerance && Other.MaxY <= MaxY - Tolerance;
	}
};

/** Generation parameters. Defaults describe a 3.6 km x 3.6 km Manhattan-style grid. */
USTRUCT(BlueprintType)
struct NIGHTPATROLSIM_API FNPCityConfig
{
	GENERATED_BODY()

	/** World size along X (cm). 360000 = 3.6 km. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|World", meta = (ClampMin = "1000.0"))
	double WorldSizeX = 360000.0;

	/** World size along Y (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|World", meta = (ClampMin = "1000.0"))
	double WorldSizeY = 360000.0;

	/** Nominal distance between avenue centre lines (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Grid", meta = (ClampMin = "1000.0"))
	double AvenueSpacing = 28000.0;

	/** Nominal distance between street centre lines (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Grid", meta = (ClampMin = "1000.0"))
	double StreetSpacing = 8000.0;

	/** Avenue width including sidewalks (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Grid", meta = (ClampMin = "100.0"))
	double AvenueWidth = 3000.0;

	/** Street width including sidewalks (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Grid", meta = (ClampMin = "100.0"))
	double StreetWidth = 1800.0;

	/** Width of the service alleys between some buildings (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Grid", meta = (ClampMin = "0.0"))
	double AlleyWidth = 500.0;

	/** Height of one storey (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Buildings", meta = (ClampMin = "100.0"))
	double FloorHeight = 380.0;

	/** Ground elevation (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Buildings")
	double GroundZ = 0.0;

	/** Central park rectangle in normalised world coordinates (-1..1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Districts")
	double ParkMinU = -0.38;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Districts")
	double ParkMaxU = 0.12;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Districts")
	double ParkMinV = 0.08;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Districts")
	double ParkMaxV = 0.72;

	/** Deterministic seed. The same seed always produces the same city. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City")
	int32 Seed = 20261205;
};

/** One road strip (an avenue runs along Y, a street runs along X). */
USTRUCT(BlueprintType)
struct NIGHTPATROLSIM_API FNPCityRoad
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	int32 Id = -1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	FNPGridRect Bounds;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	bool bIsAvenue = false;
};

/** A city block: the buildable rectangle between roads. */
USTRUCT(BlueprintType)
struct NIGHTPATROLSIM_API FNPCityBlock
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	int32 Id = -1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	FNPGridRect Bounds;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	ENPDistrictType District = ENPDistrictType::Residential;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	bool bIsPark = false;

	/** Landmark slot (ENPLandmarkType as int). 0 = none. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	int32 LandmarkType = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	double LandmarkHeight = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	double LandmarkFootprintFraction = 0.5;
};

/** One building lot. Geometry is generated from this by the world module. */
USTRUCT(BlueprintType)
struct NIGHTPATROLSIM_API FNPCityBuilding
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	int32 Id = -1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	int32 BlockId = -1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	ENPDistrictType District = ENPDistrictType::Residential;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	FNPGridRect Footprint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	double BaseZ = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	double Height = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	int32 Floors = 0;

	/** Index into the district's building style library. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	int32 StyleIndex = 0;

	/** Per-building seed for facade variation, props and lights. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	int32 Seed = 0;

	/** ENPLandmarkType as int. 0 = ordinary building. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "City")
	int32 LandmarkType = 0;
};

/** Complete generated layout. Plain C++ container: not reflected. */
struct FNPCityLayout
{
	std::vector<FNPCityRoad> Roads;
	std::vector<FNPCityBlock> Blocks;
	std::vector<FNPCityBuilding> Buildings;

	double WorldMinX = 0.0;
	double WorldMinY = 0.0;
	double WorldMaxX = 0.0;
	double WorldMaxY = 0.0;
	int32 NumAvenues = 0;
	int32 NumStreets = 0;
};

class NIGHTPATROLSIM_API FNPCityGenerator
{
public:
	/** Generates a full layout. Deterministic for a given Config (including Seed). */
	static void Generate(const FNPCityConfig& Config, FNPCityLayout& OutLayout);

	/**
	 * District of a point given in normalised world coordinates (U,V in -1..1).
	 * bOuterRing marks blocks on the edge of the map (waterfront).
	 */
	static ENPDistrictType ClassifyDistrict(double U, double V, bool bOuterRing, const FNPCityConfig& Config, uint32 Seed);
};
