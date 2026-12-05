// Builds the city geometry from the generated layout (FNPCityLayout) with instanced meshes.
// This is placeholder geometry made of engine cubes: real building meshes, facades and props are
// authored later in Content/. The layout itself (roads, blocks, buildings) is the same data the
// host tests verify.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Sim/NPCityLayout.h"

#include "NPCityBuilder.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;

UCLASS()
class NIGHTPATROLWORLD_API ANPCityBuilder : public AActor
{
	GENERATED_BODY()

public:
	ANPCityBuilder();

	virtual void BeginPlay() override;

	/** Mesh used for every building. The engine cube (100 cm) is the default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|City")
	TObjectPtr<UStaticMesh> BuildingMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|City")
	TObjectPtr<UStaticMesh> GroundMesh;

	/** Optional materials, indexed by ENPDistrictType (9 entries). Empty entries keep the mesh default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|City")
	TArray<TObjectPtr<UMaterialInterface>> DistrictMaterials;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|City")
	TObjectPtr<UMaterialInterface> GroundMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|City")
	TObjectPtr<UMaterialInterface> RoadMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|City")
	bool bBuildOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|City")
	bool bSpawnGround = true;

	/** Thickness of the road slabs above the ground (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|City", meta = (ClampMin = "0.0"))
	float RoadThickness = 4.0f;

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|City")
	void BuildCity();

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|City")
	void ClearCity();

	UFUNCTION(BlueprintPure, Category = "NightPatrol|City")
	int32 GetBuildingCount() const { return BuildingCount; }

protected:
	UInstancedStaticMeshComponent* GetDistrictComponent(int32 DistrictIndex) const;
	void ApplyMaterials();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightPatrol|City")
	TObjectPtr<USceneComponent> SceneRoot;

	/** One instanced mesh component per district so that each can have its own material. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightPatrol|City")
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> DistrictComponents;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightPatrol|City")
	TObjectPtr<UInstancedStaticMeshComponent> GroundComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NightPatrol|City")
	TObjectPtr<UInstancedStaticMeshComponent> RoadComponent;

private:
	int32 BuildingCount = 0;
};
