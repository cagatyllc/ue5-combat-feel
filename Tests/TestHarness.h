// ue5-combat-feel
// Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
// Licensed under the MIT License. See LICENSE in the project root.
//
// A deliberately tiny test runner. The math has no dependencies and the tests
// shouldn't need any either.

#pragma once

#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace TestHarness
{
	struct FTestCase
	{
		const char* Name;
		std::function<void()> Body;
	};

	inline std::vector<FTestCase>& Registry()
	{
		static std::vector<FTestCase> Tests;
		return Tests;
	}

	inline int& FailureCount()
	{
		static int Failures = 0;
		return Failures;
	}

	struct FRegistrar
	{
		FRegistrar(const char* Name, std::function<void()> Body)
		{
			Registry().push_back({ Name, std::move(Body) });
		}
	};

	inline void ReportFailure(const char* File, int Line, const std::string& Message)
	{
		++FailureCount();
		std::printf("    %s:%d: %s\n", File, Line, Message.c_str());
	}
}

#define CF_JOIN_INNER(A, B) A##B
#define CF_JOIN(A, B) CF_JOIN_INNER(A, B)

#define TEST_CASE(Name)                                                                     \
	static void CF_JOIN(TestBody_, __LINE__)();                                             \
	static const TestHarness::FRegistrar CF_JOIN(TestRegistrar_, __LINE__)(Name, &CF_JOIN(TestBody_, __LINE__)); \
	static void CF_JOIN(TestBody_, __LINE__)()

#define CHECK(Condition)                                                                    \
	do                                                                                      \
	{                                                                                       \
		if (!(Condition))                                                                   \
		{                                                                                   \
			TestHarness::ReportFailure(__FILE__, __LINE__, "expected " #Condition);       \
		}                                                                                   \
	} while (false)

#define CHECK_NEAR(Actual, Expected, Tolerance)                                             \
	do                                                                                      \
	{                                                                                       \
		const double CfActual = static_cast<double>(Actual);                                \
		const double CfExpected = static_cast<double>(Expected);                            \
		if (!(std::fabs(CfActual - CfExpected) <= static_cast<double>(Tolerance)))          \
		{                                                                                   \
			TestHarness::ReportFailure(__FILE__, __LINE__,                                  \
				std::string(#Actual " was ") + std::to_string(CfActual) + ", expected " + std::to_string(CfExpected)); \
		}                                                                                   \
	} while (false)
