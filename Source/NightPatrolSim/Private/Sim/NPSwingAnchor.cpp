// Web anchor selection. See NPSwingAnchor.h.

#include "Sim/NPSwingAnchor.h"

namespace NPAnchorPrivate
{
	static constexpr double RejectedScore = -1.0e30;
	static constexpr double MinPlanarSpeed = 100.0; // cm/s, below this the fallback direction is used
}

FVector FNPSwingAnchorSelector::ComputeSearchDirection(const FNPSwingAnchorQuery& Query, const FNPSwingTuning& Tuning, double AzimuthOffsetDeg, double ElevationDeg)
{
	(void)Tuning; // elevation and azimuth are explicit here; see ComputePreferredSearchDirection

	const FVector PlanarVelocity(Query.Velocity.X, Query.Velocity.Y, 0.0);
	FVector Forward = PlanarVelocity.SizeSquared() > FMath::Square(NPAnchorPrivate::MinPlanarSpeed)
		? PlanarVelocity.GetSafeNormal()
		: Query.FallbackForward.GetSafeNormal2D();
	if (Forward.IsNearlyZero())
	{
		Forward = FVector::ForwardVector;
	}
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward);

	const double Azimuth = FMath::DegreesToRadians(AzimuthOffsetDeg);
	const double Elevation = FMath::DegreesToRadians(ElevationDeg);
	const double CosElevation = FMath::Cos(Elevation);

	const FVector Direction = Forward * (CosElevation * FMath::Cos(Azimuth))
		+ Right * (CosElevation * FMath::Sin(Azimuth))
		+ FVector::UpVector * FMath::Sin(Elevation);
	return Direction.GetSafeNormal();
}

FVector FNPSwingAnchorSelector::ComputePreferredSearchDirection(const FNPSwingAnchorQuery& Query, const FNPSwingTuning& Tuning, double AzimuthOffsetDeg)
{
	return ComputeSearchDirection(Query, Tuning, AzimuthOffsetDeg, Tuning.PreferredElevationDeg);
}

double FNPSwingAnchorSelector::ScoreCandidate(const FNPSwingAnchorCandidate& Candidate, const FNPSwingAnchorQuery& Query, const FNPSwingTuning& Tuning, double& OutRopeLength, double& OutSideSign)
{
	OutRopeLength = 0.0;
	OutSideSign = 0.0;

	const FVector ToAnchor = Candidate.Point - Query.Position;
	const double Distance = ToAnchor.Size();
	OutRopeLength = Distance;

	if (Distance < Tuning.MinRopeLength || Distance > Tuning.MaxRopeLength)
	{
		return NPAnchorPrivate::RejectedScore;
	}

	const double HeightAbove = ToAnchor.Z;
	if (HeightAbove < Tuning.MinAnchorHeightAbove || HeightAbove > Tuning.MaxAnchorHeightAbove)
	{
		return NPAnchorPrivate::RejectedScore;
	}

	// Planar geometry relative to the travel direction.
	const FVector PlanarVelocity(Query.Velocity.X, Query.Velocity.Y, 0.0);
	FVector Forward = PlanarVelocity.SizeSquared() > FMath::Square(NPAnchorPrivate::MinPlanarSpeed)
		? PlanarVelocity.GetSafeNormal()
		: Query.FallbackForward.GetSafeNormal2D();
	if (Forward.IsNearlyZero())
	{
		Forward = FVector::ForwardVector;
	}
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward);
	const FVector PlanarToAnchor(ToAnchor.X, ToAnchor.Y, 0.0);
	const double PlanarDistance = PlanarToAnchor.Size();
	const FVector PlanarDirection = PlanarToAnchor.GetSafeNormal();

	const double ForwardDot = FVector::DotProduct(PlanarDirection, Forward);
	const double RightDot = FVector::DotProduct(PlanarDirection, Right);
	OutSideSign = (RightDot >= 0.0) ? 1.0 : -1.0;

	// Anchors well behind the hero would reverse the momentum.
	if (ForwardDot < -0.35)
	{
		return NPAnchorPrivate::RejectedScore;
	}

	// The surface must face the hero: a hit on the far side of a wall is not attachable.
	const double Facing = FVector::DotProduct(Candidate.Normal, -ToAnchor.GetSafeNormal());
	if (Facing < -0.2)
	{
		return NPAnchorPrivate::RejectedScore;
	}

	double Score = 0.0;

	// Ahead is better.
	Score += 2.0 * FMath::Clamp(ForwardDot, -1.0, 1.0);

	// A moderate lateral offset gives a readable arc; anchors straight ahead or far to the side are worse.
	const double AbsRight = FMath::Abs(RightDot);
	Score += 0.6 * FMath::Clamp(AbsRight / 0.5, 0.0, 1.0);
	Score -= 0.4 * FMath::Clamp((AbsRight - 0.7) / 0.3, 0.0, 1.0);

	// Alternate sides between swings.
	if (Query.LastSideSign != 0.0)
	{
		Score += (OutSideSign != Query.LastSideSign) ? 0.5 : -0.25;
	}

	// Prefer the ideal rope height.
	const double HeightError = (HeightAbove - Tuning.IdealAnchorHeightAbove) / FMath::Max(Tuning.IdealAnchorHeightAbove, 1.0);
	Score -= 1.2 * HeightError * HeightError;

	// Prefer the ideal rope elevation angle.
	const double ElevationDeg = FMath::RadiansToDegrees(FMath::Atan2(HeightAbove, FMath::Max(PlanarDistance, 1.0)));
	const double ElevationError = (ElevationDeg - Tuning.PreferredElevationDeg) / 30.0;
	Score -= 0.8 * ElevationError * ElevationError;

	// Prefer surfaces that face the hero directly.
	Score += 0.5 * FMath::Clamp(Facing, -1.0, 1.0);

	return Score;
}

FNPSwingAnchorResult FNPSwingAnchorSelector::SelectBest(const std::vector<FNPSwingAnchorCandidate>& Candidates, const FNPSwingAnchorQuery& Query, const FNPSwingTuning& Tuning)
{
	FNPSwingAnchorResult Best;
	for (int32 Index = 0; Index < static_cast<int32>(Candidates.size()); ++Index)
	{
		double RopeLength = 0.0;
		double SideSign = 0.0;
		const double Score = ScoreCandidate(Candidates[static_cast<size_t>(Index)], Query, Tuning, RopeLength, SideSign);
		if (Score > Best.Score)
		{
			Best.Index = Index;
			Best.Score = Score;
			Best.RopeLength = RopeLength;
			Best.SideSign = SideSign;
		}
	}
	return Best;
}
