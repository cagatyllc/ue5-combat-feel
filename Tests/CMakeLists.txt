# ue5-combat-feel
# Copyright (c) 2026 Çağatay Lüleci (cagatyllc)
# Licensed under the MIT License. See LICENSE in the project root.
#
# Builds the engine-free math under Source/CombatFeel/Public/CombatMath with a
# regular compiler and runs its tests. No Unreal install needed:
#
#   cmake -S Tests -B build && cmake --build build && ctest --test-dir build

cmake_minimum_required(VERSION 3.16)
project(CombatFeelMathTests CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(MATH_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../Source/CombatFeel/Public/CombatMath)

# Unreal builds with warnings as errors on most platforms, so hold the math
# to a stricter bar than it will ever meet in the engine.
if(MSVC)
  set(STRICT_FLAGS /W4 /WX /permissive- /utf-8)
else()
  set(STRICT_FLAGS -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror)
endif()

add_executable(combatfeel_tests
  TestMain.cpp
  TargetSelectionTests.cpp
  LockOnCameraTests.cpp
  HitStopTests.cpp
  CameraShakeTests.cpp
  HitDirectionTests.cpp
)
target_include_directories(combatfeel_tests PRIVATE ${MATH_DIR})
target_compile_options(combatfeel_tests PRIVATE ${STRICT_FLAGS})

# Prints the curves the README charts are drawn from (scripts/build-assets.mjs).
add_executable(combatfeel_samples Samples.cpp)
target_include_directories(combatfeel_samples PRIVATE ${MATH_DIR})
target_compile_options(combatfeel_samples PRIVATE ${STRICT_FLAGS})

enable_testing()
add_test(NAME combatfeel_tests COMMAND combatfeel_tests)
