// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.

#include "TestHarness.h"

int main()
{
	int FailedTests = 0;
	for (const TestHarness::FTestCase& Test : TestHarness::Registry())
	{
		const int FailuresBefore = TestHarness::FailureCount();
		Test.Body();
		const bool bPassed = TestHarness::FailureCount() == FailuresBefore;
		std::printf("%s %s\n", bPassed ? "  ok  " : "  FAIL", Test.Name);
		FailedTests += bPassed ? 0 : 1;
	}

	const int Total = static_cast<int>(TestHarness::Registry().size());
	std::printf("\n%d of %d tests passed\n", Total - FailedTests, Total);
	return FailedTests == 0 ? 0 : 1;
}
