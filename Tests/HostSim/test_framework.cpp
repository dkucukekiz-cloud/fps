// Definitions of the host-side test framework state (see test_framework.h).

#include "test_framework.h"

namespace NPTest
{
	std::vector<FTestCase>& GetRegistry()
	{
		static std::vector<FTestCase> Registry;
		return Registry;
	}

	int32 GTotalChecks = 0;
	int32 GFailedChecks = 0;
}
