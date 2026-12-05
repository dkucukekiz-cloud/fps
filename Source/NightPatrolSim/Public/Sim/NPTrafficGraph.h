// Road graph for traffic and navigation.
// Turns the road strips of a generated city layout into a graph: one node per intersection, one
// node at each road end at the map border, one edge per road segment between neighbouring nodes.
// Vehicles drive on the right; lane positions are computed from the edge direction.

#pragma once

#include "CoreMinimal.h"
#include <vector>

#include "Sim/NPCityLayout.h"

#include "NPTrafficGraph.generated.h"

USTRUCT(BlueprintType)
struct NIGHTPATROLSIM_API FNPTrafficConfig
{
	GENERATED_BODY()

	/** Sidewalk width on each side of a road (cm). The remaining width is carriageway. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic", meta = (ClampMin = "0.0"))
	double SidewalkWidth = 300.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic", meta = (ClampMin = "1"))
	int32 LanesPerDirection = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic", meta = (ClampMin = "1.0"))
	double AvenueSpeedLimit = 1400.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic", meta = (ClampMin = "1.0"))
	double StreetSpeedLimit = 900.0;
};

struct FNPTrafficNode
{
	int32 Id = 0;
	FVector Position = FVector::ZeroVector;
	bool bIsIntersection = true;
	bool bIsBoundary = false;
	/** Indices into FNPTrafficGraph::Edges. */
	std::vector<int32> EdgeIds;
};

struct FNPTrafficEdge
{
	int32 Id = 0;
	int32 NodeA = 0;
	int32 NodeB = 0;
	bool bIsAvenue = false;
	double Length = 0.0;
	double Width = 0.0;
	double SpeedLimit = 0.0;
};

class NIGHTPATROLSIM_API FNPTrafficGraph
{
public:
	/** Builds the graph from a generated layout. Deterministic. */
	static void Build(const FNPCityLayout& Layout, const FNPTrafficConfig& Config, FNPTrafficGraph& OutGraph);

	const std::vector<FNPTrafficNode>& GetNodes() const { return Nodes; }
	const std::vector<FNPTrafficEdge>& GetEdges() const { return Edges; }
	const FNPTrafficNode* FindNode(int32 NodeId) const;
	const FNPTrafficEdge* FindEdge(int32 EdgeId) const;

	/** Intersection node at avenue index AvenueIndex and street index StreetIndex. */
	int32 GetIntersectionNode(int32 AvenueIndex, int32 StreetIndex) const;

	/** Node closest to a world position (2D distance). Returns -1 for an empty graph. */
	int32 FindNearestNode(const FVector& Position) const;

	/**
	 * Shortest route between two nodes (A* with the Manhattan heuristic, which is exact on a grid).
	 * OutNodes contains the node ids from start to goal inclusive. Returns false when unreachable.
	 */
	bool FindPath(int32 StartNode, int32 GoalNode, std::vector<int32>& OutNodes, double* OutLength = nullptr) const;

	/**
	 * World position of a point on an edge.
	 * @param bFromAToB      Travel direction along the edge.
	 * @param DistanceAlong  Distance from the start node of the travel direction (clamped to the edge).
	 * @param LaneIndex      0 = innermost lane next to the centre line.
	 */
	FVector GetLanePosition(int32 EdgeId, bool bFromAToB, double DistanceAlong, int32 LaneIndex) const;

	/** Lane index that keeps a lateral offset on the right-hand side of the travel direction. */
	int32 GetLaneIndexForOffset(int32 EdgeId, double LateralOffset) const;

	const FNPTrafficConfig& GetConfig() const { return Config; }
	int32 GetNumAvenues() const { return NumAvenues; }
	int32 GetNumStreets() const { return NumStreets; }

private:
	int32 AddNode(const FVector& Position, bool bIsIntersection, bool bIsBoundary);
	int32 AddEdge(int32 NodeA, int32 NodeB, bool bIsAvenue, double Width, double SpeedLimit);
	int32 FindEdgeBetween(int32 NodeA, int32 NodeB) const;

	FNPTrafficConfig Config;
	int32 NumAvenues = 0;
	int32 NumStreets = 0;
	std::vector<FNPTrafficNode> Nodes;
	std::vector<FNPTrafficEdge> Edges;
	std::vector<double> AvenueX;
	std::vector<double> StreetY;
};
