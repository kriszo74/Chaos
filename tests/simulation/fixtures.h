// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

// Independent golden observations shared by the Qt-free topic suites and by
// downstream interaction/tools fixture consumers. This header is a test-only
// shared fixture at the repository-relative path tests/simulation/fixtures.h
// (tests in the same directory include it as "fixtures.h"); it is not part of
// the installed/public production include path. It calls no production helper
// and includes no production header; every value below is derived from the
// architecture spine and is expressed with plain standard C++ values.
//
// Shared observation map:
// - referenceInitial/referenceTrace -> state golden trace and virtual-time
//   driver endpoint expectations (tests/simulation/state-test.cpp,
//   schedule-test.cpp; interaction/tools deterministic drivers)
// - referenceShellSamples -> ordered classify samples
//   (tests/simulation/snapshot-test.cpp; tools report checks)
// - referenceComplementaryDisplay -> acceptance-case display setting for state
//   and snapshot/classify reference checks (state-test.cpp, snapshot-test.cpp)
// - endpointCounts -> frame 600 role counts for classify
//   (tests/simulation/snapshot-test.cpp; tools run-report checkpoints)
// - scheduleDeadlines/scheduleCases and fractional/huge values -> pure rational
//   cadence (tests/simulation/schedule-test.cpp; interaction virtual-time wakeups)
// - alternatingSourceBoundaries -> source phase and role boundaries
//   (tests/simulation/snapshot-test.cpp)
// - resolutionValidationCases, invalid-* / wrong-phase reason codes,
//   invalidAvValues, invalidCommandResolutionValues and
//   invalidAdvanceCountValues -> validation and command rejection expectations
//   (tests/simulation/state-test.cpp; interaction command validation)

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string_view>
#include <vector>

namespace chaos::simulation::fixtures {

inline constexpr double referenceAv = 0.5;
inline constexpr int referenceResolution = 2;
inline constexpr bool referenceAlternating = true;
inline constexpr bool referenceComplementaryDisplay = false;
inline constexpr double finalSourceX = 10.0;

inline constexpr std::string_view invalidAvCode = "invalid-av";
inline constexpr std::string_view invalidResolutionCode = "invalid-resolution";
inline constexpr std::string_view invalidCountCode = "invalid-count";
inline constexpr std::string_view wrongPhaseCode = "wrong-phase";

inline const std::vector<double> invalidAvValues{
    std::numeric_limits<double>::quiet_NaN(),
    std::numeric_limits<double>::infinity(),
    -std::numeric_limits<double>::infinity(),
    -1.0,
    -1e-12,
    -std::numeric_limits<double>::max(),
};

inline constexpr std::array<int, 9> invalidCommandResolutionValues{{
    0, 1, 3, 4, 6, 7, 11, -2, 100,
}};

inline constexpr std::array<std::int64_t, 3> invalidAdvanceCountValues{{0, -1, -1000}};

enum class FixtureRunPhase { Stopped, Running, Paused, Held };
enum class FixtureSourcePhase { Visible, Complementary };
enum class FixtureSourceRole { Chosen, Paired };
enum class FixtureShellRole { Chosen, Paired, Hidden };
enum class FixtureOutcome { Applied, Unchanged, Rejected };

struct RoleCount
{
    std::size_t chosen = 0;
    std::size_t paired = 0;
    std::size_t hidden = 0;
};

struct SnapshotExpectation
{
    std::uint64_t runId = 0;
    std::uint64_t revision = 0;
    FixtureRunPhase phase = FixtureRunPhase::Stopped;
    std::int64_t frame = 0;
    double av = 0.0;
    int resolution = 1;
    bool alternating = false;
    FixtureSourcePhase sourcePhase = FixtureSourcePhase::Visible;
    double sourceX = 0.0;
    std::size_t waveCount = 0;
};

struct ReferenceStep
{
    std::string_view label;
    FixtureOutcome outcome = FixtureOutcome::Applied;
    SnapshotExpectation state;
    FixtureSourceRole sourceRole = FixtureSourceRole::Chosen;
    RoleCount displayOff;
    RoleCount displayOn;
};

// Acceptance trace: AV=0.5, N=2, alternation on, complementary display off
// unless a SetResolution/SetAv edit changes it. Revisions count each applied
// command; Start also increments runId.
inline constexpr SnapshotExpectation referenceInitial{
    0, 0, FixtureRunPhase::Stopped, 0, referenceAv, referenceResolution,
    referenceAlternating, FixtureSourcePhase::Visible, 0.0, 0};

inline constexpr std::array<ReferenceStep, 8> referenceTrace{{
    {"Start",
     FixtureOutcome::Applied,
     {1, 1, FixtureRunPhase::Running, 0, referenceAv, referenceResolution,
      referenceAlternating, FixtureSourcePhase::Visible, 0.0, 0},
     FixtureSourceRole::Chosen,
     {0, 0, 0},
     {0, 0, 0}},
    {"Advance(60)",
     FixtureOutcome::Applied,
     {1, 2, FixtureRunPhase::Running, 60, referenceAv, referenceResolution,
      referenceAlternating, FixtureSourcePhase::Complementary, 0.5, 2},
     FixtureSourceRole::Paired,
     {2, 0, 0},
     {2, 0, 0}},
    {"Advance(1)",
     FixtureOutcome::Applied,
     {1, 3, FixtureRunPhase::Running, 61, referenceAv, referenceResolution,
      referenceAlternating, FixtureSourcePhase::Complementary, 61.0 / 120.0, 3},
     FixtureSourceRole::Paired,
     {3, 0, 0},
     {2, 1, 0}},
    {"Pause",
     FixtureOutcome::Applied,
     {1, 4, FixtureRunPhase::Paused, 61, referenceAv, referenceResolution,
      referenceAlternating, FixtureSourcePhase::Complementary, 61.0 / 120.0, 3},
     FixtureSourceRole::Paired,
     {3, 0, 0},
     {2, 1, 0}},
    {"SetAv(1)",
     FixtureOutcome::Applied,
     {1, 5, FixtureRunPhase::Paused, 61, 1.0, referenceResolution,
      referenceAlternating, FixtureSourcePhase::Complementary, 61.0 / 60.0, 3},
     FixtureSourceRole::Paired,
     {3, 0, 0},
     {2, 1, 0}},
    {"SetResolution(5)",
     FixtureOutcome::Applied,
     {1, 6, FixtureRunPhase::Paused, 61, 1.0, 5,
      referenceAlternating, FixtureSourcePhase::Complementary, 61.0 / 60.0, 6},
     FixtureSourceRole::Paired,
     {6, 0, 0},
     {5, 1, 0}},
    {"Resume",
     FixtureOutcome::Applied,
     {1, 7, FixtureRunPhase::Running, 61, 1.0, 5,
      referenceAlternating, FixtureSourcePhase::Complementary, 61.0 / 60.0, 6},
     FixtureSourceRole::Paired,
     {6, 0, 0},
     {5, 1, 0}},
    {"Advance(539)",
     FixtureOutcome::Applied,
     {1, 8, FixtureRunPhase::Held, 600, 1.0, 5,
      referenceAlternating, FixtureSourcePhase::Visible, finalSourceX, 50},
     FixtureSourceRole::Chosen,
     {30, 0, 20},
     {25, 25, 0}},
}};

struct EndpointCount
{
    int resolution = 1;
    std::size_t emitted = 0;
    RoleCount displayOff;
    RoleCount displayOn;
};

inline constexpr std::array<EndpointCount, 4> endpointCounts{{
    {1, 10, {10, 0, 0}, {5, 5, 0}},
    {2, 20, {15, 0, 5}, {10, 10, 0}},
    {5, 50, {30, 0, 20}, {25, 25, 0}},
    {10, 100, {55, 0, 45}, {50, 50, 0}},
}};

// Ordered golden shell roles for reference observations. The first rows pin
// the frame 60/61 boundary and the N=5 resampling; the endpoint counts table
// above covers frame 600 for every resolution.
struct ShellRoleSample
{
    std::string_view label;
    std::int64_t frame = 0;
    double av = 0.0;
    int resolution = 1;
    FixtureSourceRole sourceRole = FixtureSourceRole::Chosen;
    std::vector<FixtureShellRole> displayOff;
    std::vector<FixtureShellRole> displayOn;
};

inline const std::array<ShellRoleSample, 3> referenceShellSamples{{
    {"frame-60-alternating-on-n2",
     60,
     0.5,
     2,
     FixtureSourceRole::Paired,
     {FixtureShellRole::Chosen, FixtureShellRole::Chosen},
     {FixtureShellRole::Chosen, FixtureShellRole::Chosen}},
    {"frame-61-alternating-on-n2",
     61,
     0.5,
     2,
     FixtureSourceRole::Paired,
     {FixtureShellRole::Chosen, FixtureShellRole::Chosen, FixtureShellRole::Chosen},
     {FixtureShellRole::Chosen, FixtureShellRole::Chosen, FixtureShellRole::Paired}},
    {"frame-61-alternating-on-n5",
     61,
     1.0,
     5,
     FixtureSourceRole::Paired,
     {FixtureShellRole::Chosen, FixtureShellRole::Chosen, FixtureShellRole::Chosen,
      FixtureShellRole::Chosen, FixtureShellRole::Chosen, FixtureShellRole::Chosen},
     {FixtureShellRole::Chosen, FixtureShellRole::Chosen, FixtureShellRole::Chosen,
      FixtureShellRole::Chosen, FixtureShellRole::Chosen, FixtureShellRole::Paired}},
}};

struct DeadlineExpectation
{
    std::int64_t slot = 0;
    std::int64_t deadlineNanoseconds = 0;
};

inline constexpr std::array<DeadlineExpectation, 7> scheduleDeadlines{{
    {1, 16'666'667},
    {2, 33'333'334},
    {60, 1'000'000'000},
    {61, 1'016'666'667},
    {600, 10'000'000'000},
    {601, 10'016'666'667},
    {751, 12'516'666'667},
}};

inline constexpr std::int64_t maxNanoseconds = 9'223'372'036'854'775'807LL;
// 755 ms is strictly inside slot 45 (slot 45 spans 750 ms .. 766,666,666 ns).
inline constexpr std::int64_t fractionalSlotElapsedNanoseconds = 755'000'000;
inline constexpr std::int64_t fractionalSlotNextDeadlineNanoseconds = 766'666'667;
inline constexpr std::int64_t overshootElapsedNanoseconds = 12'500'000'000;

struct ScheduleCase
{
    std::string_view label;
    bool drop = true;
    std::int64_t authoritativeFrame = 0;
    std::int64_t activeElapsedNanoseconds = 0;
    std::int64_t expectedDue = 0;
    std::int64_t expectedNextDeadlineNanoseconds = 0;
};

inline constexpr std::array<ScheduleCase, 13> scheduleCases{{
    {"early-slot1-drop", true, 0, 16'666'666, 0, 16'666'667},
    {"early-slot1-slowdown", false, 0, 16'666'666, 0, 16'666'667},
    {"due-slot1-drop", true, 0, 16'666'667, 1, 33'333'334},
    {"due-slot1-slowdown", false, 0, 16'666'667, 1, 33'333'334},
    {"due-slot60-drop", true, 0, 1'000'000'000, 60, 1'016'666'667},
    {"due-slot60-slowdown", false, 0, 1'000'000'000, 1, 1'016'666'667},
    {"due-slot60-from-frame59-drop", true, 59, 1'000'000'000, 1, 1'016'666'667},
    {"fractional-slot45-drop", true, 0, fractionalSlotElapsedNanoseconds, 45,
     fractionalSlotNextDeadlineNanoseconds},
    {"drop-authoritative-ahead", true, 100, 1'000'000'000, 0, 1'016'666'667},
    {"overshoot-drop", true, 0, overshootElapsedNanoseconds, 600, 12'516'666'667},
    {"overshoot-slowdown", false, 0, overshootElapsedNanoseconds, 1, 12'516'666'667},
    {"huge-elapsed-drop", true, 0, maxNanoseconds, 600, maxNanoseconds},
    {"huge-elapsed-slowdown", false, 0, maxNanoseconds, 1, maxNanoseconds},
}};

struct SourceBoundaryExpectation
{
    std::int64_t frame = 0;
    FixtureSourcePhase phase = FixtureSourcePhase::Visible;
    FixtureSourceRole role = FixtureSourceRole::Chosen;
};

inline constexpr std::array<SourceBoundaryExpectation, 12> alternatingSourceBoundaries{{
    {0, FixtureSourcePhase::Visible, FixtureSourceRole::Chosen},
    {59, FixtureSourcePhase::Visible, FixtureSourceRole::Chosen},
    {60, FixtureSourcePhase::Complementary, FixtureSourceRole::Paired},
    {61, FixtureSourcePhase::Complementary, FixtureSourceRole::Paired},
    {119, FixtureSourcePhase::Complementary, FixtureSourceRole::Paired},
    {120, FixtureSourcePhase::Visible, FixtureSourceRole::Chosen},
    {179, FixtureSourcePhase::Visible, FixtureSourceRole::Chosen},
    {180, FixtureSourcePhase::Complementary, FixtureSourceRole::Paired},
    {539, FixtureSourcePhase::Visible, FixtureSourceRole::Chosen},
    {540, FixtureSourcePhase::Complementary, FixtureSourceRole::Paired},
    {599, FixtureSourcePhase::Complementary, FixtureSourceRole::Paired},
    {600, FixtureSourcePhase::Visible, FixtureSourceRole::Chosen},
}};

struct ResolutionValidationCase
{
    int resolution = 0;
    bool valid = false;
};

inline constexpr std::array<ResolutionValidationCase, 10> resolutionValidationCases{{
    {-1, false},
    {0, false},
    {1, true},
    {2, true},
    {3, false},
    {4, false},
    {5, true},
    {10, true},
    {11, false},
    {100, false},
}};

} // namespace chaos::simulation::fixtures
