// Road graph for traffic and navigation. See NPTrafficGraph.h.

#include "Sim/NPTrafficGraph.h"

#include <algorithm>
#include <limits>

int32 FNPTrafficGraph::AddNode(const FVector& Position, bool bIsIntersection, bool bIsBoundary)
{
	FNPTrafficNode Node;
	Node.Id = static_cast<int32>(Nodes.size());
	Node.Position = Position;
	Node.bIsIntersection = bIsIntersection;
	Node.bIsBoundary = bIsBoundary;
	Nodes.push_back(Node);
	return Node.Id;
}

int32 FNPTrafficGraph::AddEdge(int32 NodeA, int32 NodeB, bool bIsAvenue, double Width, double SpeedLimit)
{
	FNPTrafficEdge Edge;
	Edge.Id = static_cast<int32>(Edges.size());
	Edge.NodeA = NodeA;
	Edge.NodeB = NodeB;
	Edge.bIsAvenue = bIsAvenue;
	Edge.Width = Width;
	Edge.SpeedLimit = SpeedLimit;
	Edge.Length = (Nodes[static_cast<size_t>(NodeA)].Position - Nodes[static_cast<size_t>(NodeB)].Position).Size();
	Edges.push_back(Edge);
	Nodes[static_cast<size_t>(NodeA)].EdgeIds.push_back(Edge.Id);
	Nodes[static_cast<size_t>(NodeB)].EdgeIds.push_back(Edge.Id);
	return Edge.Id;
}

int32 FNPTrafficGraph::FindEdgeBetween(int32 NodeA, int32 NodeB) const
{
	if (NodeA < 0 || NodeA >= static_cast<int32>(Nodes.size()))
	{
		return -1;
	}
	for (int32 EdgeId : Nodes[static_cast<size_t>(NodeA)].EdgeIds)
	{
		const FNPTrafficEdge& Edge = Edges[static_cast<size_t>(EdgeId)];
		if ((Edge.NodeA == NodeA && Edge.NodeB == NodeB) || (Edge.NodeA == NodeB && Edge.NodeB == NodeA))
		{
			return EdgeId;
		}
	}
	return -1;
}

void FNPTrafficGraph::Build(const FNPCityLayout& Layout, const FNPTrafficConfig& Config, FNPTrafficGraph& OutGraph)
{
	OutGraph = FNPTrafficGraph();
	OutGraph.Config = Config;
	OutGraph.NumAvenues = Layout.NumAvenues;
	OutGraph.NumStreets = Layout.NumStreets;
	OutGraph.Nodes.clear();
	OutGraph.Edges.clear();
	OutGraph.AvenueX.clear();
	OutGraph.StreetY.clear();

	const int32 NumAvenues = Layout.NumAvenues;
	const int32 NumStreets = Layout.NumStreets;
	if (NumAvenues < 2 || NumStreets < 2)
	{
		return;
	}

	// Road centre lines, taken from the layout's own road strips so that the graph always matches it.
	double AvenueWidth = 0.0;
	double StreetWidth = 0.0;
	for (const FNPCityRoad& Road : Layout.Roads)
	{
		if (Road.bIsAvenue)
		{
			OutGraph.AvenueX.push_back(Road.Bounds.CenterX());
			AvenueWidth = Road.Bounds.Width();
		}
		else
		{
			OutGraph.StreetY.push_back(Road.Bounds.CenterY());
			StreetWidth = Road.Bounds.Height();
		}
	}
	std::sort(OutGraph.AvenueX.begin(), OutGraph.AvenueX.end());
	std::sort(OutGraph.StreetY.begin(), OutGraph.StreetY.end());
	if (static_cast<int32>(OutGraph.AvenueX.size()) != NumAvenues || static_cast<int32>(OutGraph.StreetY.size()) != NumStreets)
	{
		// The layout is not the grid this builder understands.
		OutGraph.Nodes.clear();
		OutGraph.AvenueX.clear();
		OutGraph.StreetY.clear();
		OutGraph.NumAvenues = 0;
		OutGraph.NumStreets = 0;
		return;
	}

	const double GroundZ = 0.0;

	// Intersections: id = AvenueIndex * NumStreets + StreetIndex.
	for (int32 AvenueIndex = 0; AvenueIndex < NumAvenues; ++AvenueIndex)
	{
		for (int32 StreetIndex = 0; StreetIndex < NumStreets; ++StreetIndex)
		{
			const FVector Position(OutGraph.AvenueX[static_cast<size_t>(AvenueIndex)], OutGraph.StreetY[static_cast<size_t>(StreetIndex)], GroundZ);
			OutGraph.AddNode(Position, true, false);
		}
	}

	// Segments along the avenues (north-south).
	for (int32 AvenueIndex = 0; AvenueIndex < NumAvenues; ++AvenueIndex)
	{
		for (int32 StreetIndex = 0; StreetIndex + 1 < NumStreets; ++StreetIndex)
		{
			OutGraph.AddEdge(
				OutGraph.GetIntersectionNode(AvenueIndex, StreetIndex),
				OutGraph.GetIntersectionNode(AvenueIndex, StreetIndex + 1),
				true, AvenueWidth, Config.AvenueSpeedLimit);
		}
	}
	// Segments along the streets (east-west).
	for (int32 StreetIndex = 0; StreetIndex < NumStreets; ++StreetIndex)
	{
		for (int32 AvenueIndex = 0; AvenueIndex + 1 < NumAvenues; ++AvenueIndex)
		{
			OutGraph.AddEdge(
				OutGraph.GetIntersectionNode(AvenueIndex, StreetIndex),
				OutGraph.GetIntersectionNode(AvenueIndex + 1, StreetIndex),
				false, StreetWidth, Config.StreetSpeedLimit);
		}
	}

	// Stubs from the outermost intersections to the map border (where vehicles spawn and despawn).
	for (int32 AvenueIndex = 0; AvenueIndex < NumAvenues; ++AvenueIndex)
	{
		const double X = OutGraph.AvenueX[static_cast<size_t>(AvenueIndex)];
		const int32 South = OutGraph.AddNode(FVector(X, Layout.WorldMinY, GroundZ), false, true);
		const int32 North = OutGraph.AddNode(FVector(X, Layout.WorldMaxY, GroundZ), false, true);
		OutGraph.AddEdge(South, OutGraph.GetIntersectionNode(AvenueIndex, 0), true, AvenueWidth, Config.AvenueSpeedLimit);
		OutGraph.AddEdge(OutGraph.GetIntersectionNode(AvenueIndex, NumStreets - 1), North, true, AvenueWidth, Config.AvenueSpeedLimit);
	}
	for (int32 StreetIndex = 0; StreetIndex < NumStreets; ++StreetIndex)
	{
		const double Y = OutGraph.StreetY[static_cast<size_t>(StreetIndex)];
		const int32 West = OutGraph.AddNode(FVector(Layout.WorldMinX, Y, GroundZ), false, true);
		const int32 East = OutGraph.AddNode(FVector(Layout.WorldMaxX, Y, GroundZ), false, true);
		OutGraph.AddEdge(West, OutGraph.GetIntersectionNode(0, StreetIndex), false, StreetWidth, Config.StreetSpeedLimit);
		OutGraph.AddEdge(OutGraph.GetIntersectionNode(NumAvenues - 1, StreetIndex), East, false, StreetWidth, Config.StreetSpeedLimit);
	}
}

const FNPTrafficNode* FNPTrafficGraph::FindNode(int32 NodeId) const
{
	if (NodeId < 0 || NodeId >= static_cast<int32>(Nodes.size()))
	{
		return nullptr;
	}
	return &Nodes[static_cast<size_t>(NodeId)];
}

const FNPTrafficEdge* FNPTrafficGraph::FindEdge(int32 EdgeId) const
{
	if (EdgeId < 0 || EdgeId >= static_cast<int32>(Edges.size()))
	{
		return nullptr;
	}
	return &Edges[static_cast<size_t>(EdgeId)];
}

int32 FNPTrafficGraph::GetIntersectionNode(int32 AvenueIndex, int32 StreetIndex) const
{
	if (AvenueIndex < 0 || AvenueIndex >= NumAvenues || StreetIndex < 0 || StreetIndex >= NumStreets)
	{
		return -1;
	}
	return AvenueIndex * NumStreets + StreetIndex;
}

int32 FNPTrafficGraph::FindNearestNode(const FVector& Position) const
{
	int32 BestId = -1;
	double BestDistanceSq = std::numeric_limits<double>::max();
	for (const FNPTrafficNode& Node : Nodes)
	{
		const double DeltaX = Node.Position.X - Position.X;
		const double DeltaY = Node.Position.Y - Position.Y;
		const double DistanceSq = DeltaX * DeltaX + DeltaY * DeltaY;
		if (DistanceSq < BestDistanceSq)
		{
			BestDistanceSq = DistanceSq;
			BestId = Node.Id;
		}
	}
	return BestId;
}

bool FNPTrafficGraph::FindPath(int32 StartNode, int32 GoalNode, std::vector<int32>& OutNodes, double* OutLength) const
{
	OutNodes.clear();
	if (OutLength != nullptr)
	{
		*OutLength = 0.0;
	}
	const FNPTrafficNode* Start = FindNode(StartNode);
	const FNPTrafficNode* Goal = FindNode(GoalNode);
	if (Start == nullptr || Goal == nullptr)
	{
		return false;
	}
	if (StartNode == GoalNode)
	{
		OutNodes.push_back(StartNode);
		return true;
	}

	const size_t NumNodes = Nodes.size();
	const double Infinity = std::numeric_limits<double>::max();
	std::vector<double> GScore(NumNodes, Infinity);
	std::vector<double> FScore(NumNodes, Infinity);
	std::vector<int32> CameFrom(NumNodes, -1);
	std::vector<bool> Closed(NumNodes, false);
	std::vector<bool> InOpen(NumNodes, false);
	std::vector<int32> Open;

	auto Heuristic = [Goal](const FVector& Position) -> double
	{
		return FMath::Abs(Position.X - Goal->Position.X) + FMath::Abs(Position.Y - Goal->Position.Y);
	};

	GScore[static_cast<size_t>(StartNode)] = 0.0;
	FScore[static_cast<size_t>(StartNode)] = Heuristic(Start->Position);
	Open.push_back(StartNode);
	InOpen[static_cast<size_t>(StartNode)] = true;

	while (!Open.empty())
	{
		// Small graph (a few hundred nodes): a linear scan of the open list is fine.
		size_t BestIndex = 0;
		for (size_t Index = 1; Index < Open.size(); ++Index)
		{
			if (FScore[static_cast<size_t>(Open[Index])] < FScore[static_cast<size_t>(Open[BestIndex])])
			{
				BestIndex = Index;
			}
		}
		const int32 Current = Open[BestIndex];
		Open.erase(Open.begin() + static_cast<std::ptrdiff_t>(BestIndex));
		InOpen[static_cast<size_t>(Current)] = false;

		if (Current == GoalNode)
		{
			double Length = 0.0;
			int32 Walk = GoalNode;
			while (Walk != -1)
			{
				OutNodes.push_back(Walk);
				const int32 Previous = CameFrom[static_cast<size_t>(Walk)];
				if (Previous != -1)
				{
					const int32 EdgeId = FindEdgeBetween(Previous, Walk);
					if (EdgeId != -1)
					{
						Length += Edges[static_cast<size_t>(EdgeId)].Length;
					}
				}
				Walk = Previous;
			}
			std::reverse(OutNodes.begin(), OutNodes.end());
			if (OutLength != nullptr)
			{
				*OutLength = Length;
			}
			return true;
		}

		Closed[static_cast<size_t>(Current)] = true;
		for (int32 EdgeId : Nodes[static_cast<size_t>(Current)].EdgeIds)
		{
			const FNPTrafficEdge& Edge = Edges[static_cast<size_t>(EdgeId)];
			const int32 Neighbour = (Edge.NodeA == Current) ? Edge.NodeB : Edge.NodeA;
			if (Closed[static_cast<size_t>(Neighbour)])
			{
				continue;
			}
			const double Tentative = GScore[static_cast<size_t>(Current)] + Edge.Length;
			if (Tentative < GScore[static_cast<size_t>(Neighbour)])
			{
				CameFrom[static_cast<size_t>(Neighbour)] = Current;
				GScore[static_cast<size_t>(Neighbour)] = Tentative;
				FScore[static_cast<size_t>(Neighbour)] = Tentative + Heuristic(Nodes[static_cast<size_t>(Neighbour)].Position);
				if (!InOpen[static_cast<size_t>(Neighbour)])
				{
					Open.push_back(Neighbour);
					InOpen[static_cast<size_t>(Neighbour)] = true;
				}
			}
		}
	}
	return false;
}

FVector FNPTrafficGraph::GetLanePosition(int32 EdgeId, bool bFromAToB, double DistanceAlong, int32 LaneIndex) const
{
	const FNPTrafficEdge* Edge = FindEdge(EdgeId);
	if (Edge == nullptr)
	{
		return FVector::ZeroVector;
	}
	const FVector Start = Nodes[static_cast<size_t>(bFromAToB ? Edge->NodeA : Edge->NodeB)].Position;
	const FVector End = Nodes[static_cast<size_t>(bFromAToB ? Edge->NodeB : Edge->NodeA)].Position;
	const FVector Direction = (End - Start).GetSafeNormal();
	const double Clamped = FMath::Clamp(DistanceAlong, 0.0, Edge->Length);

	// Unreal is left handed with X forward and Y right: the right vector of a direction is (-Y, X).
	const FVector Right(-Direction.Y, Direction.X, 0.0);

	const double Carriageway = FMath::Max(0.0, Edge->Width - 2.0 * Config.SidewalkWidth);
	const int32 Lanes = FMath::Max(1, Config.LanesPerDirection);
	const double LaneWidth = Carriageway / (2.0 * static_cast<double>(Lanes));
	const int32 ClampedLane = FMath::Clamp(LaneIndex, 0, Lanes - 1);
	const double Offset = (static_cast<double>(ClampedLane) + 0.5) * LaneWidth;

	return Start + Direction * Clamped + Right * Offset;
}

int32 FNPTrafficGraph::GetLaneIndexForOffset(int32 EdgeId, double LateralOffset) const
{
	const FNPTrafficEdge* Edge = FindEdge(EdgeId);
	if (Edge == nullptr)
	{
		return 0;
	}
	const double Carriageway = FMath::Max(0.0, Edge->Width - 2.0 * Config.SidewalkWidth);
	const int32 Lanes = FMath::Max(1, Config.LanesPerDirection);
	const double LaneWidth = Carriageway / (2.0 * static_cast<double>(Lanes));
	if (LaneWidth <= 0.0)
	{
		return 0;
	}
	return FMath::Clamp(FMath::FloorToInt(FMath::Abs(LateralOffset) / LaneWidth), 0, Lanes - 1);
}
