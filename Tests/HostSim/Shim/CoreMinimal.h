// Host-side stand-in for Unreal's CoreMinimal.h.
//
// PURPOSE: Tests/HostSim compiles the engine-independent NightPatrolSim sources with a plain host
// compiler. This file provides just enough of the Unreal core API (FVector, FMath, reflection
// macros) for those sources to build. It is NOT part of the Unreal build and is never included by
// the game. It intentionally implements only what NightPatrolSim uses.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

// --- Reflection macros: no-ops on the host -------------------------------------------------------
#define USTRUCT(...)
#define UENUM(...)
#define UMETA(...)
#define UPROPERTY(...)
#define UFUNCTION(...)
#define GENERATED_BODY()

// --- Module export macro ---------------------------------------------------------------------------
#define NIGHTPATROLSIM_API

// --- Logging (discarded) ---------------------------------------------------------------------------
#define UE_LOG(Category, Verbosity, Format, ...) do { } while (0)

// --- Primitive aliases -----------------------------------------------------------------------------
using int8 = std::int8_t;
using uint8 = std::uint8_t;
using int32 = std::int32_t;
using uint32 = std::uint32_t;
using int64 = std::int64_t;
using uint64 = std::uint64_t;

inline constexpr double UE_SMALL_NUMBER = 1.0e-8;
inline constexpr double KINDA_SMALL_NUMBER = 1.0e-4;

/** Minimal double precision vector with the subset of the Unreal FVector API used by NightPatrolSim. */
struct FVector
{
	double X = 0.0;
	double Y = 0.0;
	double Z = 0.0;

	FVector() = default;
	FVector(double InX, double InY, double InZ) : X(InX), Y(InY), Z(InZ) {}
	explicit FVector(double Value) : X(Value), Y(Value), Z(Value) {}

	FVector operator+(const FVector& Other) const { return FVector(X + Other.X, Y + Other.Y, Z + Other.Z); }
	FVector operator-(const FVector& Other) const { return FVector(X - Other.X, Y - Other.Y, Z - Other.Z); }
	FVector operator*(double Scale) const { return FVector(X * Scale, Y * Scale, Z * Scale); }
	FVector operator/(double Scale) const { return FVector(X / Scale, Y / Scale, Z / Scale); }
	FVector operator-() const { return FVector(-X, -Y, -Z); }

	FVector& operator+=(const FVector& Other) { X += Other.X; Y += Other.Y; Z += Other.Z; return *this; }
	FVector& operator-=(const FVector& Other) { X -= Other.X; Y -= Other.Y; Z -= Other.Z; return *this; }
	FVector& operator*=(double Scale) { X *= Scale; Y *= Scale; Z *= Scale; return *this; }

	bool operator==(const FVector& Other) const { return X == Other.X && Y == Other.Y && Z == Other.Z; }
	bool operator!=(const FVector& Other) const { return !(*this == Other); }

	double SizeSquared() const { return X * X + Y * Y + Z * Z; }
	double Size() const { return std::sqrt(SizeSquared()); }

	FVector GetSafeNormal(double Tolerance = UE_SMALL_NUMBER) const
	{
		const double SquareSum = SizeSquared();
		if (SquareSum < Tolerance)
		{
			return FVector::ZeroVector;
		}
		const double Scale = 1.0 / std::sqrt(SquareSum);
		return FVector(X * Scale, Y * Scale, Z * Scale);
	}

	FVector GetSafeNormal2D(double Tolerance = UE_SMALL_NUMBER) const
	{
		const double SquareSum = X * X + Y * Y;
		if (SquareSum < Tolerance)
		{
			return FVector::ZeroVector;
		}
		const double Scale = 1.0 / std::sqrt(SquareSum);
		return FVector(X * Scale, Y * Scale, 0.0);
	}

	bool IsNearlyZero(double Tolerance = UE_SMALL_NUMBER) const
	{
		return std::fabs(X) <= Tolerance && std::fabs(Y) <= Tolerance && std::fabs(Z) <= Tolerance;
	}

	static double DotProduct(const FVector& A, const FVector& B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }

	static FVector CrossProduct(const FVector& A, const FVector& B)
	{
		return FVector(
			A.Y * B.Z - A.Z * B.Y,
			A.Z * B.X - A.X * B.Z,
			A.X * B.Y - A.Y * B.X);
	}

	static const FVector ZeroVector;
	static const FVector OneVector;
	static const FVector UpVector;
	static const FVector ForwardVector;
	static const FVector RightVector;
};

inline const FVector FVector::ZeroVector(0.0, 0.0, 0.0);
inline const FVector FVector::OneVector(1.0, 1.0, 1.0);
inline const FVector FVector::UpVector(0.0, 0.0, 1.0);
inline const FVector FVector::ForwardVector(1.0, 0.0, 0.0);
inline const FVector FVector::RightVector(0.0, 1.0, 0.0);

inline FVector operator*(double Scale, const FVector& Vector) { return Vector * Scale; }

/** Minimal math helpers matching the Unreal FMath signatures used by NightPatrolSim. */
struct FMath
{
	static double Sqrt(double Value) { return std::sqrt(Value); }
	static double Abs(double Value) { return std::fabs(Value); }
	static double Square(double Value) { return Value * Value; }
	static double Sin(double Value) { return std::sin(Value); }
	static double Cos(double Value) { return std::cos(Value); }
	static double Atan2(double Y, double X) { return std::atan2(Y, X); }
	static double Pow(double Base, double Exponent) { return std::pow(Base, Exponent); }
	static double DegreesToRadians(double Degrees) { return Degrees * (3.14159265358979323846 / 180.0); }
	static double RadiansToDegrees(double Radians) { return Radians * (180.0 / 3.14159265358979323846); }

	template <typename T> static T Max(T A, T B) { return (A >= B) ? A : B; }
	template <typename T> static T Min(T A, T B) { return (A <= B) ? A : B; }
	template <typename T> static T Clamp(T Value, T Low, T High) { return (Value < Low) ? Low : ((Value > High) ? High : Value); }

	static int32 CeilToInt(double Value) { return static_cast<int32>(std::ceil(Value)); }
	static int32 FloorToInt(double Value) { return static_cast<int32>(std::floor(Value)); }
	static int32 RoundToInt(double Value) { return static_cast<int32>(std::floor(Value + 0.5)); }

	static bool IsNearlyEqual(double A, double B, double Tolerance = UE_SMALL_NUMBER) { return std::fabs(A - B) <= Tolerance; }
	static bool IsNearlyZero(double Value, double Tolerance = UE_SMALL_NUMBER) { return std::fabs(Value) <= Tolerance; }
};
