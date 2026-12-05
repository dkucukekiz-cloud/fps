// Deterministic pseudo random number generator (PCG32).
// Used by every procedural system so that the same seed produces the same world on every machine.

#pragma once

#include "CoreMinimal.h"

/** Small, fast, deterministic PRNG. Not thread safe - create one instance per generation job. */
struct FNPRandom
{
	uint64 State = 0x853c49e6748fea9bULL;
	uint64 Inc = 0xda3e39cb94b95bdbULL;

	FNPRandom() = default;

	explicit FNPRandom(uint64 InSeed)
	{
		State = 0ULL;
		Inc = (InSeed << 1u) | 1u;
		Next();
		State += InSeed;
		Next();
	}

	/** Returns the next 32 bit value. */
	uint32 Next()
	{
		const uint64 OldState = State;
		State = OldState * 6364136223846793005ULL + Inc;
		const uint32 Xorshifted = static_cast<uint32>(((OldState >> 18u) ^ OldState) >> 27u);
		const uint32 Rot = static_cast<uint32>(OldState >> 59u);
		return (Xorshifted >> Rot) | (Xorshifted << ((32u - Rot) & 31u));
	}

	/** Uniform value in [0, 1). */
	double NextDouble()
	{
		return static_cast<double>(Next() >> 8u) * (1.0 / 16777216.0);
	}

	/** Uniform value in [Min, Max). */
	double Range(double Min, double Max)
	{
		return Min + (Max - Min) * NextDouble();
	}

	/** Uniform integer in [Min, Max] (inclusive). Requires Max >= Min. */
	int32 RangeInt(int32 Min, int32 Max)
	{
		if (Max <= Min)
		{
			return Min;
		}
		const uint32 Span = static_cast<uint32>(Max - Min) + 1u;
		return Min + static_cast<int32>(Next() % Span);
	}

	/** True with probability P. */
	bool Chance(double P)
	{
		return NextDouble() < P;
	}
};
