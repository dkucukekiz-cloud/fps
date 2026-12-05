// City builder. See NPCityBuilder.h.

#include "NPCityBuilder.h"
#include "NPWorldSubsystem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "NightPatrol.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 NumDistricts = 9; // ENPDistrictType has nine entries
	constexpr double CubeSize = 100.0; // the engine cube is 100 x 100 x 100 cm
}

ANPCityBuilder::ANPCityBuilder()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		BuildingMesh = CubeFinder.Object;
		GroundMesh = CubeFinder.Object;
	}

	for (int32 Index = 0; Index < NumDistricts; ++Index)
	{
		const FName ComponentName(*FString::Printf(TEXT("Buildings_%d"), Index));
		UInstancedStaticMeshComponent* Component = CreateDefaultSubobject<UInstancedStaticMeshComponent>(ComponentName);
		Component->SetupAttachment(SceneRoot);
		Component->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Component->SetMobility(EComponentMobility::Static);
		DistrictComponents.Add(Component);
	}

	GroundComponent = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Ground"));
	GroundComponent->SetupAttachment(SceneRoot);
	GroundComponent->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	GroundComponent->SetMobility(EComponentMobility::Static);

	RoadComponent = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Roads"));
	RoadComponent->SetupAttachment(SceneRoot);
	RoadComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RoadComponent->SetMobility(EComponentMobility::Static);
}

void ANPCityBuilder::BeginPlay()
{
	Super::BeginPlay();
	if (bBuildOnBeginPlay)
	{
		BuildCity();
	}
}

UInstancedStaticMeshComponent* ANPCityBuilder::GetDistrictComponent(int32 DistrictIndex) const
{
	return DistrictComponents.IsValidIndex(DistrictIndex) ? DistrictComponents[DistrictIndex].Get() : nullptr;
}

void ANPCityBuilder::ApplyMaterials()
{
	for (int32 Index = 0; Index < DistrictComponents.Num(); ++Index)
	{
		if (UInstancedStaticMeshComponent* Component = DistrictComponents[Index])
		{
			if (BuildingMesh != nullptr)
			{
				Component->SetStaticMesh(BuildingMesh);
			}
			if (DistrictMaterials.IsValidIndex(Index) && DistrictMaterials[Index] != nullptr)
			{
				Component->SetMaterial(0, DistrictMaterials[Index]);
			}
		}
	}
	if (GroundComponent != nullptr)
	{
		if (GroundMesh != nullptr)
		{
			GroundComponent->SetStaticMesh(GroundMesh);
		}
		if (GroundMaterial != nullptr)
		{
			GroundComponent->SetMaterial(0, GroundMaterial);
		}
	}
	if (RoadComponent != nullptr)
	{
		if (GroundMesh != nullptr)
		{
			RoadComponent->SetStaticMesh(GroundMesh);
		}
		if (RoadMaterial != nullptr)
		{
			RoadComponent->SetMaterial(0, RoadMaterial);
		}
	}
}

void ANPCityBuilder::ClearCity()
{
	for (UInstancedStaticMeshComponent* Component : DistrictComponents)
	{
		if (Component != nullptr)
		{
			Component->ClearInstances();
		}
	}
	if (GroundComponent != nullptr)
	{
		GroundComponent->ClearInstances();
	}
	if (RoadComponent != nullptr)
	{
		RoadComponent->ClearInstances();
	}
	BuildingCount = 0;
}

void ANPCityBuilder::BuildCity()
{
	ClearCity();
	ApplyMaterials();

	const UNPWorldSubsystem* WorldSubsystem = UNPWorldSubsystem::Get(this);
	if (WorldSubsystem == nullptr)
	{
		UE_LOG(LogNightPatrol, Warning, TEXT("City builder: no world subsystem, nothing to build."));
		return;
	}
	const FNPCityLayout& Layout = WorldSubsystem->GetCityLayout();

	// Buildings: one cube instance per building, scaled to its footprint and height.
	for (const FNPCityBuilding& Building : Layout.Buildings)
	{
		UInstancedStaticMeshComponent* Component = GetDistrictComponent(static_cast<int32>(Building.District));
		if (Component == nullptr || !Building.Footprint.IsValid() || Building.Height <= 0.0)
		{
			continue;
		}
		const FVector Location(Building.Footprint.CenterX(), Building.Footprint.CenterY(), Building.BaseZ + Building.Height * 0.5);
		const FVector Scale(Building.Footprint.Width() / CubeSize, Building.Footprint.Height() / CubeSize, Building.Height / CubeSize);
		Component->AddInstance(FTransform(FRotator::ZeroRotator, Location, Scale), true);
		++BuildingCount;
	}

	// Ground: one slab under the whole world.
	if (bSpawnGround && GroundComponent != nullptr)
	{
		const double Width = Layout.WorldMaxX - Layout.WorldMinX;
		const double Depth = Layout.WorldMaxY - Layout.WorldMinY;
		const double Thickness = 200.0;
		const FVector Location((Layout.WorldMinX + Layout.WorldMaxX) * 0.5, (Layout.WorldMinY + Layout.WorldMaxY) * 0.5, -Thickness * 0.5);
		GroundComponent->AddInstance(FTransform(FRotator::ZeroRotator, Location, FVector(Width / CubeSize, Depth / CubeSize, Thickness / CubeSize)), true);
	}

	// Roads: thin slabs on top of the ground. No collision (the ground below has it).
	if (RoadComponent != nullptr && RoadThickness > 0.0f)
	{
		for (const FNPCityRoad& Road : Layout.Roads)
		{
			if (!Road.Bounds.IsValid())
			{
				continue;
			}
			const FVector Location(Road.Bounds.CenterX(), Road.Bounds.CenterY(), static_cast<double>(RoadThickness) * 0.5);
			const FVector Scale(Road.Bounds.Width() / CubeSize, Road.Bounds.Height() / CubeSize, static_cast<double>(RoadThickness) / CubeSize);
			RoadComponent->AddInstance(FTransform(FRotator::ZeroRotator, Location, Scale), true);
		}
	}

	UE_LOG(LogNightPatrol, Log, TEXT("City builder: %d buildings, %d roads."), BuildingCount, static_cast<int32>(Layout.Roads.size()));
}
