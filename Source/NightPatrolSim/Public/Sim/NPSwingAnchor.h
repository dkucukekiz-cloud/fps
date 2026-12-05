// Web anchor selection: scores candidate anchor points found by the game (ray casts) and picks
// the best one for the current swing. Pure functions - no world access.

#pragma once

#include "CoreMinimal.h"
#include <vector>

#include "Sim/NPSwingSolver.h"

/** A surface point that a web could be attached to. Produced by ray casts in the game module. */
struct FNPSwingAnchorCandidate
{
	FVector Point = FVector::ZeroVector;
	FVector Normal = FVector::UpVector;
};

/** Hero state used to score candidates. */
struct FNPSwingAnchorQuery
{
	FVector Position = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;
	/** Forward direction used when the hero is almost stationary (e.g. camera forward). */
	FVector FallbackForward = FVector::ForwardVector;
	/** Side of the previous anchor (+1 right, -1 left, 0 unknown) so swings alternate. */
	double LastSideSign = 0.0;
};

/** Best anchor found by a query. Index is -1 when no candidate is usable. */
struct FNPSwingAnchorResult
{
	int32 Index = -1;
	double Score = -1.0e30;
	double RopeLength = 0.0;
	double SideSign = 0.0;
};

class NIGHTPATROLSIM_API FNPSwingAnchorSelector
{
public:
	/**
	 * Unit direction for an anchor search ray: relative to the hero's travel direction, rotated by
	 * AzimuthOffsetDeg around the vertical axis (positive = right) and elevated by ElevationDeg.
	 */
	static FVector ComputeSearchDirection(const FNPSwingAnchorQuery& Query, const FNPSwingTuning& Tuning, double AzimuthOffsetDeg, double ElevationDeg);

	/** Same as ComputeSearchDirection but at the tuning's preferred elevation angle. */
	static FVector ComputePreferredSearchDirection(const FNPSwingAnchorQuery& Query, const FNPSwingTuning& Tuning, double AzimuthOffsetDeg);

	/**
	 * Scores one candidate. Higher is better. Returns -1e30 for candidates that must be rejected
	 * (out of range, too low / too high, behind the hero, on the far side of a surface).
	 */
	static double ScoreCandidate(const FNPSwingAnchorCandidate& Candidate, const FNPSwingAnchorQuery& Query, const FNPSwingTuning& Tuning, double& OutRopeLength, double& OutSideSign);

	/** Picks the highest scoring candidate. */
	static FNPSwingAnchorResult SelectBest(const std::vector<FNPSwingAnchorCandidate>& Candidates, const FNPSwingAnchorQuery& Query, const FNPSwingTuning& Tuning);
};
