// Host-side tests: time of day, weather and the traffic graph.

#include "CoreMinimal.h" // host shim

#include <set>
#include <vector>

#include "Sim/NPCityLayout.h"
#include "Sim/NPRandom.h"
#include "Sim/NPTimeWeather.h"
#include "Sim/NPTrafficGraph.h"

#include "test_framework.h"

namespace NPWorldTest
{
	const FNPTrafficGraph& GetDefaultGraph()
	{
		static FNPTrafficGraph Graph;
		static bool bBuilt = false;
		if (!bBuilt)
		{
			FNPTrafficConfig Config;
			FNPTrafficGraph::Build(NPTest::GetDefaultCity(), Config, Graph);
			bBuilt = true;
		}
		return Graph;
	}
}

NP_TEST(Sky_NoonIsHighAndMidnightIsBelowHorizon)
{
	const double Latitude = 40.7;
	const int32 Day = 172; // summer solstice

	const double Noon = FNPSkyModel::ComputeSunElevationDegrees(12.0, Latitude, Day);
	const double Midnight = FNPSkyModel::ComputeSunElevationDegrees(0.0, Latitude, Day);
	CHECK(Noon > 60.0);
	CHECK(Noon <= 90.0);
	CHECK(Midnight < -20.0);
	CHECK(FNPSkyModel::IsSunBelowHorizon(Midnight));
	CHECK(!FNPSkyModel::IsSunBelowHorizon(Noon));

	// At the equator on the equinox the sun is overhead at noon.
	CHECK_NEAR(FNPSkyModel::ComputeSunElevationDegrees(12.0, 0.0, 81), 90.0, 0.5);
	// Winter noon in the northern hemisphere is much lower than summer noon.
	CHECK(FNPSkyModel::ComputeSunElevationDegrees(12.0, Latitude, 355) < Noon - 40.0);
}

NP_TEST(Sky_SunriseAndSunsetAreSymmetric)
{
	for (double Hour : { 1.0, 6.0, 9.0, 15.0, 18.0, 23.0 })
	{
		const double Morning = FNPSkyModel::ComputeSunElevationDegrees(Hour, 40.7, 172);
		const double Evening = FNPSkyModel::ComputeSunElevationDegrees(24.0 - Hour, 40.7, 172);
		CHECK_NEAR(Morning, Evening, 1.0e-6);
	}
}

NP_TEST(Sky_NightFactorBounds)
{
	CHECK_NEAR(FNPSkyModel::ComputeNightFactor(30.0), 0.0, 1.0e-9);
	CHECK_NEAR(FNPSkyModel::ComputeNightFactor(6.0), 0.0, 1.0e-9);
	CHECK_NEAR(FNPSkyModel::ComputeNightFactor(0.0), 0.5, 1.0e-9);
	CHECK_NEAR(FNPSkyModel::ComputeNightFactor(-6.0), 1.0, 1.0e-9);
	CHECK_NEAR(FNPSkyModel::ComputeNightFactor(-40.0), 1.0, 1.0e-9);

	// Monotonic: lower sun means more night.
	double Previous = 0.0;
	for (double Elevation = 30.0; Elevation >= -30.0; Elevation -= 1.0)
	{
		const double Night = FNPSkyModel::ComputeNightFactor(Elevation);
		CHECK(Night >= Previous - 1.0e-12);
		Previous = Night;
	}
}

NP_TEST(Clock_AdvancesAndWrapsDays)
{
	FNPClockConfig Config;
	Config.GameMinutesPerRealSecond = 1.0;
	Config.StartHour = 23.5;
	FNPClockState State = FNPClock::MakeState(Config);
	CHECK_NEAR(State.Hour, 23.5, 1.0e-9);
	CHECK(State.Day == 1);

	// 30 real seconds = 30 game minutes.
	FNPClock::Tick(State, Config, 30.0);
	CHECK_NEAR(State.Hour, 0.0, 1.0e-9);
	CHECK(State.Day == 2);

	FNPClock::Tick(State, Config, 1440.0); // a full day
	CHECK(State.Day == 3);
	CHECK_NEAR(State.Hour, 0.0, 1.0e-6);

	// Zero and negative time do nothing.
	FNPClock::Tick(State, Config, 0.0);
	FNPClock::Tick(State, Config, -5.0);
	CHECK(State.Day == 3);

	// A faster clock: 60 game minutes per real second.
	Config.GameMinutesPerRealSecond = 60.0;
	FNPClock::Tick(State, Config, 2.0);
	CHECK_NEAR(State.Hour, 2.0, 1.0e-9);
}

NP_TEST(Clock_HourMinuteAndNight)
{
	FNPClockConfig Config;
	Config.StartHour = 21.0;
	FNPClockState State = FNPClock::MakeState(Config);
	CHECK(FNPClock::GetHourOfDay(State) == 21);
	CHECK(FNPClock::GetMinuteOfHour(State) == 0);

	FNPClock::Tick(State, Config, 75.0); // 75 game minutes
	CHECK(FNPClock::GetHourOfDay(State) == 22);
	CHECK(FNPClock::GetMinuteOfHour(State) == 15);

	// The story starts at night.
	CHECK(FNPClock::GetNightFactor(State, Config) > 0.9);
	CHECK(FNPClock::GetSunElevationDegrees(State, Config) < 0.0);

	// Noon is day.
	Config.StartHour = 12.0;
	const FNPClockState Noon = FNPClock::MakeState(Config);
	CHECK(FNPClock::GetNightFactor(Noon, Config) < 0.1);
}

NP_TEST(Weather_TransitionRowsSumToOne)
{
	for (int32 Type = 0; Type < 6; ++Type)
	{
		const double* Weights = FNPWeatherSystem::GetTransitionWeights(static_cast<ENPWeatherKind>(Type));
		double Sum = 0.0;
		for (int32 Index = 0; Index < 6; ++Index)
		{
			CHECK(Weights[Index] >= 0.0);
			Sum += Weights[Index];
		}
		CHECK_NEAR(Sum, 1.0, 1.0e-9);
		// The weather always changes to a different type.
		CHECK_NEAR(Weights[Type], 0.0, 1.0e-12);
	}
}

NP_TEST(Weather_PickNextTypeNeverReturnsTheSameType)
{
	FNPRandom Random(31337);
	for (int32 Type = 0; Type < 6; ++Type)
	{
		std::set<int32> Seen;
		for (int32 Sample = 0; Sample < 400; ++Sample)
		{
			const ENPWeatherKind Next = FNPWeatherSystem::PickNextType(static_cast<ENPWeatherKind>(Type), Random);
			CHECK(static_cast<int32>(Next) != Type);
			CHECK(static_cast<int32>(Next) < 6);
			Seen.insert(static_cast<int32>(Next));
		}
		// Every type that has an outgoing weight is reachable.
		const double* Weights = FNPWeatherSystem::GetTransitionWeights(static_cast<ENPWeatherKind>(Type));
		for (int32 Index = 0; Index < 6; ++Index)
		{
			if (Weights[Index] > 0.0)
			{
				CHECK(Seen.count(Index) == 1);
			}
		}
	}
}

NP_TEST(Weather_TargetsAreInRange)
{
	for (int32 Type = 0; Type < 6; ++Type)
	{
		const FNPWeatherTargets Targets = FNPWeatherSystem::GetTargets(static_cast<ENPWeatherKind>(Type));
		CHECK(Targets.Rain >= 0.0 && Targets.Rain <= 1.0);
		CHECK(Targets.Fog >= 0.0 && Targets.Fog <= 1.0);
		CHECK(Targets.Cloud >= 0.0 && Targets.Cloud <= 1.0);
		CHECK(Targets.Wind >= 0.0 && Targets.Wind <= 1.0);
		CHECK(Targets.Lightning >= 0.0 && Targets.Lightning <= 1.0);
	}
	CHECK(FNPWeatherSystem::GetTargets(ENPWeatherKind::Clear).Rain == 0.0);
	CHECK(FNPWeatherSystem::GetTargets(ENPWeatherKind::Storm).Rain > FNPWeatherSystem::GetTargets(ENPWeatherKind::Rain).Rain);
	CHECK(FNPWeatherSystem::GetTargets(ENPWeatherKind::Fog).Fog > FNPWeatherSystem::GetTargets(ENPWeatherKind::Clear).Fog);
}

NP_TEST(Weather_IntensitiesApproachTargets)
{
	FNPWeatherConfig Config;
	FNPRandom Random(1);
	FNPWeatherState State = FNPWeatherSystem::MakeState(ENPWeatherKind::Clear, Config, Random);
	const FNPWeatherTargets Storm = FNPWeatherSystem::GetTargets(ENPWeatherKind::Storm);

	// Force a storm and keep it there for a long time.
	State.Type = ENPWeatherKind::Storm;
	State.TimeUntilChange = 1.0e9;
	for (int32 Step = 0; Step < 600; ++Step)
	{
		FNPWeatherSystem::Tick(State, Config, Random, 0.1);
	}
	CHECK_NEAR(State.RainIntensity, Storm.Rain, 0.01);
	CHECK_NEAR(State.CloudCover, Storm.Cloud, 0.01);
	CHECK_NEAR(State.WindStrength, Storm.Wind, 0.01);
	CHECK_NEAR(State.Wetness, Storm.Rain, 0.02);

	// Half way through the transition the values are in between.
	FNPWeatherState Half = FNPWeatherSystem::MakeState(ENPWeatherKind::Clear, Config, Random);
	Half.Type = ENPWeatherKind::Storm;
	Half.TimeUntilChange = 1.0e9;
	for (int32 Step = 0; Step < 20; ++Step)
	{
		FNPWeatherSystem::Tick(Half, Config, Random, 0.1);
	}
	CHECK(Half.RainIntensity > 0.0 && Half.RainIntensity < Storm.Rain);

	// Zero time does nothing.
	const double Before = Half.RainIntensity;
	FNPWeatherSystem::Tick(Half, Config, Random, 0.0);
	CHECK_NEAR(Half.RainIntensity, Before, 1.0e-12);
}

NP_TEST(Weather_WetnessRisesWithRainAndDries)
{
	FNPWeatherConfig Config;
	Config.DryingSeconds = 100.0;
	FNPRandom Random(2);
	FNPWeatherState State = FNPWeatherSystem::MakeState(ENPWeatherKind::Clear, Config, Random);
	CHECK_NEAR(State.Wetness, 0.0, 1.0e-9);

	// Rain for a minute.
	State.Type = ENPWeatherKind::HeavyRain;
	State.TimeUntilChange = 1.0e9;
	for (int32 Step = 0; Step < 600; ++Step)
	{
		FNPWeatherSystem::Tick(State, Config, Random, 0.1);
	}
	const double Wet = State.Wetness;
	CHECK(Wet > 0.8);

	// Clear sky: after half the drying time the ground is about half dry.
	State.Type = ENPWeatherKind::Clear;
	State.RainIntensity = 0.0;
	State.TimeUntilChange = 1.0e9;
	for (int32 Step = 0; Step < 500; ++Step)
	{
		FNPWeatherSystem::Tick(State, Config, Random, 0.1);
	}
	CHECK_NEAR(State.Wetness, Wet - 50.0 / Config.DryingSeconds, 0.01);
	CHECK(State.Wetness < Wet);
}

NP_TEST(Weather_LightningOnlyInStorm)
{
	FNPWeatherConfig Config;
	FNPRandom Random(3);

	FNPWeatherState Clear = FNPWeatherSystem::MakeState(ENPWeatherKind::Clear, Config, Random);
	Clear.TimeUntilChange = 1.0e9;
	int32 Strikes = 0;
	for (int32 Step = 0; Step < 2000; ++Step)
	{
		bool bStrike = false;
		FNPWeatherSystem::Tick(Clear, Config, Random, 0.1, &bStrike);
		if (bStrike)
		{
			++Strikes;
		}
	}
	CHECK(Strikes == 0);
	CHECK_NEAR(Clear.LightningInterval, 0.0, 1.0e-9);

	FNPWeatherState Storm = FNPWeatherSystem::MakeState(ENPWeatherKind::Storm, Config, Random);
	Storm.TimeUntilChange = 1.0e9;
	Strikes = 0;
	for (int32 Step = 0; Step < 2000; ++Step)
	{
		bool bStrike = false;
		FNPWeatherSystem::Tick(Storm, Config, Random, 0.1, &bStrike);
		if (bStrike)
		{
			++Strikes;
		}
	}
	// 200 seconds of storm with a strike every 8 seconds.
	CHECK(Strikes >= 23 && Strikes <= 27);
}

NP_TEST(Weather_ChangesTypeOverTime)
{
	FNPWeatherConfig Config;
	Config.MinDurationSeconds = 30.0;
	Config.MaxDurationSeconds = 60.0;
	FNPRandom Random(4);
	FNPWeatherState State = FNPWeatherSystem::MakeState(ENPWeatherKind::Clear, Config, Random);

	int32 Changes = 0;
	ENPWeatherKind Previous = State.Type;
	for (int32 Step = 0; Step < 6000; ++Step)
	{
		FNPWeatherSystem::Tick(State, Config, Random, 0.1);
		if (State.Type != Previous)
		{
			++Changes;
			Previous = State.Type;
		}
	}
	// 600 seconds with 30..60 seconds per type: roughly 10..20 changes.
	CHECK(Changes >= 8 && Changes <= 24);
}

NP_TEST(Weather_Deterministic)
{
	auto Run = [](uint64 Seed) -> int32
	{
		FNPWeatherConfig Config;
		FNPRandom Random(Seed);
		FNPWeatherState State = FNPWeatherSystem::MakeState(ENPWeatherKind::Clear, Config, Random);
		uint32 Hash = 0;
		// 1200 seconds: long enough for several weather changes.
		for (int32 Step = 0; Step < 12000; ++Step)
		{
			FNPWeatherSystem::Tick(State, Config, Random, 0.1);
			Hash = Hash * 31u + static_cast<uint32>(State.Type) + static_cast<uint32>(State.RainIntensity * 1000.0);
		}
		return Hash;
	};
	CHECK(Run(99) == Run(99));
	CHECK(Run(99) != Run(100));
}

NP_TEST(Conditions_VisibilityHearingGripWind)
{
	FNPWeatherConfig Config;
	const FNPWorldConditions Day = FNPWeatherSystem::ComputeConditions(FNPWeatherState(), 0.0, Config);
	CHECK_NEAR(Day.VisibilityScale, 1.0, 1.0e-9);
	CHECK_NEAR(Day.HearingScale, 1.0, 1.0e-9);
	CHECK_NEAR(Day.GripScale, 1.0, 1.0e-9);
	CHECK_NEAR(Day.WindAcceleration, 0.0, 1.0e-9);
	CHECK(!Day.bNight);

	FNPWeatherState Storm;
	Storm.RainIntensity = 1.0;
	Storm.FogDensity = 1.0;
	Storm.WindStrength = 1.0;
	Storm.Wetness = 1.0;
	const FNPWorldConditions Night = FNPWeatherSystem::ComputeConditions(Storm, 1.0, Config);
	CHECK(Night.VisibilityScale < Day.VisibilityScale);
	CHECK(Night.VisibilityScale >= 0.25);
	CHECK_NEAR(Night.HearingScale, 0.5, 1.0e-9);
	CHECK_NEAR(Night.GripScale, 0.8, 1.0e-9);
	CHECK_NEAR(Night.WindAcceleration, Config.MaxWindAcceleration, 1.0e-9);
	CHECK(Night.bNight);

	// Clamps hold for extreme inputs.
	FNPWeatherState Extreme = Storm;
	Extreme.RainIntensity = 5.0;
	Extreme.FogDensity = 5.0;
	const FNPWorldConditions Clamped = FNPWeatherSystem::ComputeConditions(Extreme, 5.0, Config);
	CHECK_NEAR(Clamped.VisibilityScale, 0.25, 1.0e-9);
	CHECK_NEAR(Clamped.HearingScale, 0.4, 1.0e-9);
	CHECK_NEAR(Clamped.GripScale, 0.8, 1.0e-9);
}

NP_TEST(Traffic_NodeAndEdgeCounts)
{
	const FNPCityLayout& City = NPTest::GetDefaultCity();
	const FNPTrafficGraph& Graph = NPWorldTest::GetDefaultGraph();
	const int32 A = City.NumAvenues;
	const int32 S = City.NumStreets;
	CHECK(A >= 2 && S >= 2);
	CHECK(Graph.GetNumAvenues() == A);
	CHECK(Graph.GetNumStreets() == S);

	const size_t ExpectedNodes = static_cast<size_t>(A * S + 2 * A + 2 * S);
	const size_t ExpectedEdges = static_cast<size_t>(A * (S - 1) + S * (A - 1) + 2 * A + 2 * S);
	CHECK(Graph.GetNodes().size() == ExpectedNodes);
	CHECK(Graph.GetEdges().size() == ExpectedEdges);

	int32 Intersections = 0;
	int32 Boundary = 0;
	for (const FNPTrafficNode& Node : Graph.GetNodes())
	{
		CHECK(!Node.EdgeIds.empty());
		if (Node.bIsBoundary)
		{
			++Boundary;
			CHECK(!Node.bIsIntersection);
		}
		else
		{
			++Intersections;
			CHECK(Node.bIsIntersection);
			CHECK(Node.EdgeIds.size() == 4); // four-way crossings
		}
	}
	CHECK(Intersections == A * S);
	CHECK(Boundary == 2 * A + 2 * S);
	CHECK(Graph.GetIntersectionNode(-1, 0) == -1);
	CHECK(Graph.GetIntersectionNode(0, S) == -1);
	CHECK(Graph.FindNode(-1) == nullptr);
	CHECK(Graph.FindEdge(999999) == nullptr);
}

NP_TEST(Traffic_GraphIsConnected)
{
	const FNPTrafficGraph& Graph = NPWorldTest::GetDefaultGraph();
	const size_t NumNodes = Graph.GetNodes().size();
	std::vector<bool> Visited(NumNodes, false);
	std::vector<int32> Stack;
	Stack.push_back(0);
	Visited[0] = true;
	int32 Reached = 0;
	while (!Stack.empty())
	{
		const int32 Current = Stack.back();
		Stack.pop_back();
		++Reached;
		for (int32 EdgeId : Graph.GetNodes()[static_cast<size_t>(Current)].EdgeIds)
		{
			const FNPTrafficEdge& Edge = Graph.GetEdges()[static_cast<size_t>(EdgeId)];
			const int32 Other = (Edge.NodeA == Current) ? Edge.NodeB : Edge.NodeA;
			if (!Visited[static_cast<size_t>(Other)])
			{
				Visited[static_cast<size_t>(Other)] = true;
				Stack.push_back(Other);
			}
		}
	}
	CHECK(Reached == static_cast<int32>(NumNodes));
}

NP_TEST(Traffic_PathLengthEqualsManhattanDistance)
{
	const FNPTrafficGraph& Graph = NPWorldTest::GetDefaultGraph();
	const int32 A = Graph.GetNumAvenues();
	const int32 S = Graph.GetNumStreets();

	const int32 Start = Graph.GetIntersectionNode(0, 0);
	const int32 Goal = Graph.GetIntersectionNode(A - 1, S - 1);
	std::vector<int32> Path;
	double Length = 0.0;
	CHECK(Graph.FindPath(Start, Goal, Path, &Length));

	const FVector StartPos = Graph.GetNodes()[static_cast<size_t>(Start)].Position;
	const FVector GoalPos = Graph.GetNodes()[static_cast<size_t>(Goal)].Position;
	const double Manhattan = FMath::Abs(GoalPos.X - StartPos.X) + FMath::Abs(GoalPos.Y - StartPos.Y);
	CHECK_NEAR(Length, Manhattan, 1.0);
	CHECK(Path.front() == Start);
	CHECK(Path.back() == Goal);
	CHECK(Path.size() == static_cast<size_t>((A - 1) + (S - 1) + 1));

	// The path is contiguous: every step is one edge.
	double Walked = 0.0;
	for (size_t Index = 0; Index + 1 < Path.size(); ++Index)
	{
		const FVector From = Graph.GetNodes()[static_cast<size_t>(Path[Index])].Position;
		const FVector To = Graph.GetNodes()[static_cast<size_t>(Path[Index + 1])].Position;
		const double Step = (To - From).Size();
		CHECK(Step > 0.0);
		Walked += Step;
	}
	CHECK_NEAR(Walked, Length, 1.0);

	// The path is symmetric in length.
	std::vector<int32> Reverse;
	double ReverseLength = 0.0;
	CHECK(Graph.FindPath(Goal, Start, Reverse, &ReverseLength));
	CHECK_NEAR(ReverseLength, Length, 1.0);
}

NP_TEST(Traffic_PathEdgeCases)
{
	const FNPTrafficGraph& Graph = NPWorldTest::GetDefaultGraph();
	std::vector<int32> Path;
	double Length = -1.0;

	// Same node.
	CHECK(Graph.FindPath(5, 5, Path, &Length));
	CHECK(Path.size() == 1);
	CHECK_NEAR(Length, 0.0, 1.0e-9);

	// Invalid nodes.
	CHECK(!Graph.FindPath(-1, 5, Path));
	CHECK(!Graph.FindPath(5, 999999, Path));
	CHECK(Path.empty());

	// Boundary nodes are part of the graph.
	const FNPTrafficNode& Last = Graph.GetNodes().back();
	CHECK(Last.bIsBoundary);
	CHECK(Graph.FindPath(0, Last.Id, Path, &Length));
	CHECK(!Path.empty());
}

NP_TEST(Traffic_BoundaryNodesSitOnTheWorldEdge)
{
	const FNPCityLayout& City = NPTest::GetDefaultCity();
	const FNPTrafficGraph& Graph = NPWorldTest::GetDefaultGraph();
	for (const FNPTrafficNode& Node : Graph.GetNodes())
	{
		if (!Node.bIsBoundary)
		{
			continue;
		}
		const bool bOnXEdge = FMath::Abs(FMath::Abs(Node.Position.X) - City.WorldMaxX) < 1.0;
		const bool bOnYEdge = FMath::Abs(FMath::Abs(Node.Position.Y) - City.WorldMaxY) < 1.0;
		CHECK(bOnXEdge || bOnYEdge);
	}
}

NP_TEST(Traffic_LanePositionsAreOnTheRightSide)
{
	const FNPTrafficGraph& Graph = NPWorldTest::GetDefaultGraph();
	const FNPTrafficConfig& Config = Graph.GetConfig();

	for (const FNPTrafficEdge& Edge : Graph.GetEdges())
	{
		const FVector A = Graph.GetNodes()[static_cast<size_t>(Edge.NodeA)].Position;
		const FVector B = Graph.GetNodes()[static_cast<size_t>(Edge.NodeB)].Position;
		const FVector Direction = (B - A).GetSafeNormal();
		const FVector Right(-Direction.Y, Direction.X, 0.0);
		const double Carriageway = Edge.Width - 2.0 * Config.SidewalkWidth;
		CHECK(Carriageway > 0.0);
		const double LaneWidth = Carriageway / (2.0 * Config.LanesPerDirection);

		for (int32 Lane = 0; Lane < Config.LanesPerDirection; ++Lane)
		{
			// A -> B: right of the travel direction.
			const FVector Forward = Graph.GetLanePosition(Edge.Id, true, Edge.Length * 0.5, Lane);
			const FVector Centre = A + Direction * (Edge.Length * 0.5);
			const double Offset = FVector::DotProduct(Forward - Centre, Right);
			CHECK_NEAR(Offset, (Lane + 0.5) * LaneWidth, 0.01);
			CHECK(Offset < Carriageway * 0.5);

			// B -> A: the opposite side.
			const FVector Backward = Graph.GetLanePosition(Edge.Id, false, Edge.Length * 0.5, Lane);
			const double BackwardOffset = FVector::DotProduct(Backward - Centre, Right);
			CHECK_NEAR(BackwardOffset, -(Lane + 0.5) * LaneWidth, 0.01);

			// Lane index mapping is consistent.
			CHECK(Graph.GetLaneIndexForOffset(Edge.Id, Offset) == Lane);
			CHECK(Graph.GetLaneIndexForOffset(Edge.Id, BackwardOffset) == Lane);
		}

		// Out-of-range lane and distance are clamped.
		const FVector Clamped = Graph.GetLanePosition(Edge.Id, true, Edge.Length * 3.0, 99);
		const FVector End = Graph.GetLanePosition(Edge.Id, true, Edge.Length, Config.LanesPerDirection - 1);
		CHECK_NEAR((Clamped - End).Size(), 0.0, 0.01);
	}
	CHECK_NEAR(Graph.GetLanePosition(999999, true, 0.0, 0).Size(), 0.0, 1.0e-9);
	CHECK(Graph.GetLaneIndexForOffset(999999, 100.0) == 0);
}

NP_TEST(Traffic_NearestNode)
{
	const FNPTrafficGraph& Graph = NPWorldTest::GetDefaultGraph();
	const int32 A = Graph.GetNumAvenues();
	const int32 S = Graph.GetNumStreets();
	const int32 Node = Graph.GetIntersectionNode(A / 2, S / 2);
	const FVector Position = Graph.GetNodes()[static_cast<size_t>(Node)].Position;

	CHECK(Graph.FindNearestNode(Position) == Node);
	CHECK(Graph.FindNearestNode(Position + FVector(10.0, -10.0, 500.0)) == Node);
	// Height is ignored.
	CHECK(Graph.FindNearestNode(Position + FVector(0.0, 0.0, 100000.0)) == Node);

	FNPTrafficGraph Empty;
	CHECK(Empty.FindNearestNode(FVector::ZeroVector) == -1);
}

NP_TEST(Traffic_BuildIsDeterministicAndHandlesBadInput)
{
	FNPTrafficConfig Config;
	FNPTrafficGraph First;
	FNPTrafficGraph Second;
	FNPTrafficGraph::Build(NPTest::GetDefaultCity(), Config, First);
	FNPTrafficGraph::Build(NPTest::GetDefaultCity(), Config, Second);
	CHECK(First.GetNodes().size() == Second.GetNodes().size());
	CHECK(First.GetEdges().size() == Second.GetEdges().size());
	bool bSame = First.GetNodes().size() == Second.GetNodes().size();
	for (size_t Index = 0; bSame && Index < First.GetNodes().size(); ++Index)
	{
		bSame = First.GetNodes()[Index].Position == Second.GetNodes()[Index].Position
			&& First.GetNodes()[Index].EdgeIds == Second.GetNodes()[Index].EdgeIds;
	}
	CHECK(bSame);

	// An empty layout produces an empty graph instead of crashing.
	FNPCityLayout Empty;
	FNPTrafficGraph EmptyGraph;
	FNPTrafficGraph::Build(Empty, Config, EmptyGraph);
	CHECK(EmptyGraph.GetNodes().empty());
	CHECK(EmptyGraph.GetEdges().empty());
	CHECK(EmptyGraph.GetNumAvenues() == 0);

	// A layout whose road strips do not match its counts is rejected.
	FNPCityLayout Broken = NPTest::GetDefaultCity();
	Broken.Roads.pop_back();
	FNPTrafficGraph BrokenGraph;
	FNPTrafficGraph::Build(Broken, Config, BrokenGraph);
	CHECK(BrokenGraph.GetNodes().empty());
}
