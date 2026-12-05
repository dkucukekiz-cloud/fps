#!/usr/bin/env bash
# Compiles and runs the host-side unit tests for the engine-independent NightPatrolSim module.
#
# These tests build the real simulation sources (Source/NightPatrolSim/Private/Sim/*.cpp) with a
# host C++ compiler, using the small API shim in Tests/HostSim/Shim instead of the Unreal Engine.
# They verify swing physics, anchor selection, the city layout generator, missions, progression,
# combat rules, AI rules, time/weather and the traffic graph on any machine with a C++20 compiler.
# They do not require Unreal Engine and they do not test anything that needs it.
#
# Usage:   bash Tests/HostSim/run_host_tests.sh [name-filter]
#          bash Tests/HostSim/run_host_tests.sh --stats     (prints city layout statistics only)
# Env:     CXX   compiler to use (default: g++)
# Exit:    0 = all tests passed, non-zero = build failure or failed test.
# Log:     Tests/HostSim/build/host_sim_tests.log

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
LOG_FILE="${BUILD_DIR}/host_sim_tests.log"
CXX_BIN="${CXX:-g++}"

mkdir -p "${BUILD_DIR}"
: > "${LOG_FILE}"

{
	echo "NightPatrol host simulation tests"
	echo "Repository: ${REPO_ROOT}"
	echo "Compiler:   $("${CXX_BIN}" --version | head -n 1)"
	echo "---"
} | tee -a "${LOG_FILE}"

# Every simulation source is compiled: a new file in Private/Sim is picked up automatically.
SIM_SOURCES=("${REPO_ROOT}"/Source/NightPatrolSim/Private/Sim/*.cpp)
TEST_SOURCES=("${SCRIPT_DIR}"/test_*.cpp)

"${CXX_BIN}" -std=c++20 -O2 -Wall -Wextra -Wpedantic -Wshadow \
	-I "${SCRIPT_DIR}/Shim" \
	-I "${REPO_ROOT}/Source/NightPatrolSim/Public" \
	"${SIM_SOURCES[@]}" \
	"${TEST_SOURCES[@]}" \
	-o "${BUILD_DIR}/host_sim_tests" 2>&1 | tee -a "${LOG_FILE}"

if [[ "${1:-}" == "--stats" ]]; then
	"${CXX_BIN}" -std=c++20 -O2 -Wall -Wextra \
		-I "${SCRIPT_DIR}/Shim" \
		-I "${REPO_ROOT}/Source/NightPatrolSim/Public" \
		"${REPO_ROOT}/Source/NightPatrolSim/Private/Sim/NPCityLayout.cpp" \
		"${SCRIPT_DIR}/city_stats.cpp" \
		-o "${BUILD_DIR}/city_stats" 2>&1 | tee -a "${LOG_FILE}"
	"${BUILD_DIR}/city_stats" 2>&1 | tee -a "${LOG_FILE}"
	exit 0
fi

"${BUILD_DIR}/host_sim_tests" "$@" 2>&1 | tee -a "${LOG_FILE}"
