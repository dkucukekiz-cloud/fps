// Minimal host-side test framework shared by all test_*.cpp files.
// Tests register themselves at static initialisation time; test_main.cpp runs them.

#pragma once

#include "CoreMinimal.h" // host shim, not the Unreal header

#include <cmath>
#include <cstdio>
#include <vector>

#include "Sim/NPCityLayout.h"
#include "Sim/NPSwingSolver.h"

namespace NPTest
{
	struct FTestCase
	{
		const char* Name;
		void (*Function)();
	};

	std::vector<FTestCase>& GetRegistry();

	struct FTestRegistrar
	{
		FTestRegistrar(const char* Name, void (*Function)())
		{
			GetRegistry().push_back({ Name, Function });
		}
	};

	extern int32 GTotalChecks;
	extern int32 GFailedChecks;

	/** Swing tuning without air drag (defined in test_main.cpp). */
	FNPSwingTuning MakeNoDragTuning();

	/** The default generated city, built once (defined in test_main.cpp). */
	const FNPCityLayout& GetDefaultCity();
}

#define NP_TEST(TestName) \
	static void TestName(); \
	static NPTest::FTestRegistrar TestName##Registrar(#TestName, &TestName); \
	static void TestName()

#define CHECK(Condition) \
	do { \
		++NPTest::GTotalChecks; \
		if (!(Condition)) { \
			++NPTest::GFailedChecks; \
			std::printf("    FAIL %s:%d  %s\n", __FILE__, __LINE__, #Condition); \
		} \
	} while (0)

#define CHECK_NEAR(Actual, Expected, Tolerance) \
	do { \
		++NPTest::GTotalChecks; \
		const double NpActual = static_cast<double>(Actual); \
		const double NpExpected = static_cast<double>(Expected); \
		const double NpTolerance = static_cast<double>(Tolerance); \
		if (!(std::fabs(NpActual - NpExpected) <= NpTolerance)) { \
			++NPTest::GFailedChecks; \
			std::printf("    FAIL %s:%d  %s = %.6f, expected %.6f (tolerance %.6f)\n", __FILE__, __LINE__, #Actual, NpActual, NpExpected, NpTolerance); \
		} \
	} while (0)
