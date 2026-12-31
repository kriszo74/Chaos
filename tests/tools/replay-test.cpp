// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/tools/case.h"

#include "../simulation/fixtures.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

namespace fixtures = chaos::simulation::fixtures;
using namespace chaos::tools;

constexpr std::int64_t finalFrame = 600;

int failures = 0;

void expect(bool condition, const std::string &message, int line)
{
    if (condition)
        return;
    ++failures;
    std::cerr << "replay-test.cpp:" << line << ": check failed: " << message << '\n';
}

void expectNear(double actual, double expected, double tolerance,
                const std::string &message, int line)
{
    if (std::isfinite(actual) && std::abs(actual - expected) <= tolerance)
        return;
    ++failures;
    std::cerr << "replay-test.cpp:" << line << ": " << message
              << " actual=" << actual << " expected=" << expected
              << " tolerance=" << tolerance << '\n';
}

#define EXPECT(condition) expect((condition), #condition, __LINE__)
#define EXPECT_MSG(condition, message) expect((condition), (message), __LINE__)
#define EXPECT_NEAR(actual, expected, tolerance) \
    expectNear((actual), (expected), (tolerance), #actual, __LINE__)

bool sameObservation(const Observation &left, const Observation &right)
{
    if (left.runId != right.runId || left.revision != right.revision ||
        left.phase != right.phase || left.frame != right.frame || left.av != right.av ||
        left.resolution != right.resolution || left.alternating != right.alternating ||
        left.sourcePhase != right.sourcePhase || left.sourceX != right.sourceX ||
        left.sourceRole != right.sourceRole || left.waves.size() != right.waves.size() ||
        left.shellRoles != right.shellRoles)
        return false;
    for (std::size_t index = 0; index < left.waves.size(); ++index) {
        const WaveObservation &a = left.waves[index];
        const WaveObservation &b = right.waves[index];
        if (a.emission != b.emission || a.centerX != b.centerX ||
            a.radius != b.radius || a.resolution != b.resolution ||
            a.emissionTime != b.emissionTime)
            return false;
    }
    return true;
}

bool sameContinuous(const std::optional<ContinuousExpectation> &left,
                    const std::optional<ContinuousExpectation> &right)
{
    if (left.has_value() != right.has_value())
        return false;
    if (!left)
        return true;
    return left->value == right->value &&
           left->absoluteTolerance == right->absoluteTolerance;
}

bool sameExpectedWave(const ExpectedWave &left, const ExpectedWave &right)
{
    return left.emission == right.emission && sameContinuous(left.centerX, right.centerX) &&
           sameContinuous(left.radius, right.radius) &&
           left.resolution == right.resolution &&
           sameContinuous(left.emissionTime, right.emissionTime);
}

bool sameExpectedObservation(const ExpectedObservation &left,
                             const ExpectedObservation &right)
{
    if (left.runId != right.runId || left.revision != right.revision ||
        left.phase != right.phase || left.frame != right.frame ||
        !sameContinuous(left.av, right.av) || left.resolution != right.resolution ||
        left.alternating != right.alternating || left.sourcePhase != right.sourcePhase ||
        !sameContinuous(left.sourceX, right.sourceX) ||
        left.waveCount != right.waveCount || left.sourceRole != right.sourceRole ||
        left.shellRoles != right.shellRoles)
        return false;
    if (left.waves.has_value() != right.waves.has_value())
        return false;
    if (!left.waves)
        return true;
    if (left.waves->size() != right.waves->size())
        return false;
    for (std::size_t index = 0; index < left.waves->size(); ++index) {
        if (!sameExpectedWave((*left.waves)[index], (*right.waves)[index]))
            return false;
    }
    return true;
}

bool sameDivergence(const Divergence &left, const Divergence &right)
{
    return left.caseId == right.caseId && left.field == right.field &&
           left.expected == right.expected && left.actual == right.actual &&
           left.hasTolerance == right.hasTolerance && left.tolerance == right.tolerance;
}

bool sameOptionalDivergence(const std::optional<Divergence> &left,
                            const std::optional<Divergence> &right)
{
    if (left.has_value() != right.has_value())
        return false;
    return !left || sameDivergence(*left, *right);
}

bool sameCheckpoint(const CheckpointResult &left, const CheckpointResult &right)
{
    return left.ordinal == right.ordinal &&
           left.checkpointIndex == right.checkpointIndex &&
           sameExpectedObservation(left.expected, right.expected) &&
           sameObservation(left.actual, right.actual) && left.passed == right.passed &&
           sameDivergence(left.divergence, right.divergence);
}

bool sameOperation(const OperationResult &left, const OperationResult &right)
{
    if (left.ordinal != right.ordinal || left.kind != right.kind ||
        left.command != right.command || left.outcome != right.outcome ||
        left.reason != right.reason ||
        left.elapsedNanoseconds != right.elapsedNanoseconds ||
        left.framesAdvanced != right.framesAdvanced ||
        !sameObservation(left.observation, right.observation) ||
        left.checkpoint.has_value() != right.checkpoint.has_value())
        return false;
    return !left.checkpoint || sameCheckpoint(*left.checkpoint, *right.checkpoint);
}

bool sameDiagnostics(const std::vector<Diagnostic> &left,
                     const std::vector<Diagnostic> &right)
{
    if (left.size() != right.size())
        return false;
    for (std::size_t index = 0; index < left.size(); ++index) {
        if (left[index].field != right[index].field ||
            left[index].code != right[index].code)
            return false;
    }
    return true;
}

bool sameScenarioResult(const ScenarioResult &left, const ScenarioResult &right)
{
    if (left.caseId != right.caseId || left.drive != right.drive ||
        left.frameHandling != right.frameHandling || left.passed != right.passed ||
        !sameObservation(left.initial, right.initial) ||
        left.executedOperations != right.executedOperations ||
        left.operations.size() != right.operations.size() ||
        !sameOptionalDivergence(left.firstDivergence, right.firstDivergence) ||
        !sameDiagnostics(left.diagnostics, right.diagnostics))
        return false;
    for (std::size_t index = 0; index < left.operations.size(); ++index) {
        if (!sameOperation(left.operations[index], right.operations[index]))
            return false;
    }
    return true;
}

bool sameBatchResult(const BatchResult &left, const BatchResult &right)
{
    if (left.formatVersion != right.formatVersion || left.passed != right.passed ||
        left.executedCases != right.executedCases ||
        left.executedOperations != right.executedOperations ||
        !sameOptionalDivergence(left.firstDivergence, right.firstDivergence) ||
        !sameDiagnostics(left.diagnostics, right.diagnostics) ||
        left.cases.size() != right.cases.size())
        return false;
    for (std::size_t index = 0; index < left.cases.size(); ++index) {
        if (!sameScenarioResult(left.cases[index], right.cases[index]))
            return false;
    }
    return true;
}

bool hasDiagnostic(const std::vector<Diagnostic> &diagnostics, const std::string &fieldPart,
                   const std::string &code)
{
    return std::any_of(diagnostics.begin(), diagnostics.end(),
                       [&](const Diagnostic &diagnostic) {
                           return diagnostic.code == code &&
                                  diagnostic.field.find(fieldPart) != std::string::npos;
                       });
}

void expectDiagnostic(const std::vector<Diagnostic> &diagnostics,
                      const std::string &fieldPart, const std::string &code, int line)
{
    if (hasDiagnostic(diagnostics, fieldPart, code))
        return;
    ++failures;
    std::cerr << "replay-test.cpp:" << line << ": missing diagnostic field~"
              << fieldPart << " code=" << code << " (got " << diagnostics.size()
              << ")\n";
    for (const Diagnostic &diagnostic : diagnostics)
        std::cerr << "  " << diagnostic.field << ": " << diagnostic.code << '\n';
}

#define EXPECT_DIAGNOSTIC(diagnostics, fieldPart, code) \
    expectDiagnostic((diagnostics), (fieldPart), (code), __LINE__)

// Independent specification formulas used as the primary oracle.
std::size_t formulaWaveCount(int resolution, std::int64_t frame)
{
    const std::int64_t bounded = std::max<std::int64_t>(0, std::min<std::int64_t>(600, frame));
    const std::int64_t level = std::max(1, resolution);
    // Count emissions directly from the specification predicate
    // 60 * k < level * bounded instead of repeating the implementation formula.
    std::size_t count = 0;
    while (60 * static_cast<std::int64_t>(count) < level * bounded)
        ++count;
    return count;
}

std::vector<ShellRole> formulaShellRoles(int resolution, std::int64_t frame,
                                         bool alternating, bool complementaryDisplay)
{
    const std::size_t count = formulaWaveCount(resolution, frame);
    const std::int64_t level = std::max(1, resolution);
    std::vector<ShellRole> roles;
    roles.reserve(count);
    for (std::size_t index = 0; index < count; ++index) {
        if (!alternating) {
            roles.push_back(ShellRole::Chosen);
            continue;
        }
        // Walk complete impulse sample groups to locate the impulse instead of
        // repeating the production floor-division/remainder expressions.
        const std::int64_t emission = static_cast<std::int64_t>(index);
        std::int64_t impulse = 0;
        while (level * (impulse + 1) <= emission)
            ++impulse;
        const bool evenImpulse = impulse % 2 == 0;
        if (complementaryDisplay) {
            roles.push_back(evenImpulse ? ShellRole::Chosen : ShellRole::Paired);
        } else {
            const bool sharedBoundary = emission == level * impulse;
            roles.push_back((evenImpulse || sharedBoundary) ? ShellRole::Chosen
                                                            : ShellRole::Hidden);
        }
    }
    return roles;
}

RunPhase toToolsPhase(fixtures::FixtureRunPhase phase)
{
    switch (phase) {
    case fixtures::FixtureRunPhase::Stopped:
        return RunPhase::Stopped;
    case fixtures::FixtureRunPhase::Running:
        return RunPhase::Running;
    case fixtures::FixtureRunPhase::Paused:
        return RunPhase::Paused;
    case fixtures::FixtureRunPhase::Held:
        return RunPhase::Held;
    }
    return RunPhase::Stopped;
}

SourcePhase toToolsSourcePhase(fixtures::FixtureSourcePhase phase)
{
    return phase == fixtures::FixtureSourcePhase::Visible ? SourcePhase::Visible
                                                           : SourcePhase::Complementary;
}

SourceRole toToolsSourceRole(fixtures::FixtureSourceRole role)
{
    return role == fixtures::FixtureSourceRole::Chosen ? SourceRole::Chosen
                                                        : SourceRole::Paired;
}

void expectObservationMatchesFixture(const Observation &actual,
                                     const fixtures::SnapshotExpectation &expected,
                                     const std::string &label, int line)
{
    expect(actual.runId == expected.runId, label + ".runId", line);
    expect(actual.revision == expected.revision, label + ".revision", line);
    expect(actual.phase == toToolsPhase(expected.phase), label + ".phase", line);
    expect(actual.frame == expected.frame, label + ".frame", line);
    expectNear(actual.av, expected.av, 1e-12, label + ".av", line);
    expect(actual.resolution == expected.resolution, label + ".resolution", line);
    expect(actual.alternating == expected.alternating,
           label + ".alternating", line);
    expect(actual.sourcePhase == toToolsSourcePhase(expected.sourcePhase),
           label + ".sourcePhase", line);
    expectNear(actual.sourceX, expected.sourceX, 1e-12, label + ".sourceX", line);
    expect(actual.waves.size() == expected.waveCount, label + ".waveCount", line);
}

ExpectedObservation expectedFromState(const fixtures::SnapshotExpectation &state,
                                      bool alternating, bool complementaryDisplay,
                                      bool includeRoles)
{
    ExpectedObservation expected;
    expected.runId = state.runId;
    expected.revision = state.revision;
    expected.phase = toToolsPhase(state.phase);
    expected.frame = state.frame;
    expected.av = ContinuousExpectation{state.av, 1e-12};
    expected.resolution = state.resolution;
    expected.alternating = alternating;
    expected.sourcePhase = toToolsSourcePhase(state.sourcePhase);
    expected.sourceX = ContinuousExpectation{state.sourceX, 1e-12};
    expected.waveCount = state.waveCount;
    if (includeRoles) {
        expected.shellRoles = formulaShellRoles(state.resolution, state.frame,
                                                alternating, complementaryDisplay);
    }
    return expected;
}

Scenario referenceScenario(bool includeExpected = true)
{
    Scenario scenario;
    scenario.caseId = "reference";
    scenario.drive = DriveMode::Explicit;
    scenario.initialAv = fixtures::referenceAv;
    scenario.resolution = fixtures::referenceResolution;
    scenario.alternating = fixtures::referenceAlternating;
    scenario.complementaryDisplay = fixtures::referenceComplementaryDisplay;

    scenario.operations.push_back(
        Operation::fromCommand(Command::start()));
    scenario.operations.push_back(
        Operation::fromCommand(Command::advance(60)));
    scenario.operations.push_back(
        Operation::fromCommand(Command::advance(1)));
    scenario.operations.push_back(
        Operation::fromCommand(Command::pause()));
    scenario.operations.push_back(
        Operation::fromCommand(Command::setAv(1.0)));
    scenario.operations.push_back(
        Operation::fromCommand(Command::setResolution(5)));
    scenario.operations.push_back(
        Operation::fromCommand(Command::resume()));
    scenario.operations.push_back(
        Operation::fromCommand(Command::advance(539)));

    if (includeExpected) {
        std::vector<Operation> interleaved;
        for (std::size_t index = 0; index < scenario.operations.size(); ++index) {
            interleaved.push_back(scenario.operations[index]);
            const fixtures::ReferenceStep &step = fixtures::referenceTrace[index];
            ExpectedObservation expected = expectedFromState(
                step.state, true, false, true);
            expected.sourceRole = toToolsSourceRole(step.sourceRole);
            interleaved.push_back(Operation::fromCheckpoint(expected));
        }
        scenario.operations = std::move(interleaved);
    }
    return scenario;
}

Scenario simpleScenario(const std::string &caseId, std::int64_t advanceFrames)
{
    Scenario scenario;
    scenario.caseId = caseId;
    scenario.drive = DriveMode::Explicit;
    scenario.initialAv = 0.5;
    scenario.resolution = 2;
    scenario.alternating = false;
    scenario.complementaryDisplay = false;
    scenario.operations.push_back(Operation::fromCommand(Command::start()));
    scenario.operations.push_back(
        Operation::fromCommand(Command::advance(advanceFrames)));
    ExpectedObservation expected;
    expected.phase = RunPhase::Running;
    expected.frame = advanceFrames;
    expected.waveCount = formulaWaveCount(2, advanceFrames);
    scenario.operations.push_back(Operation::fromCheckpoint(expected));
    return scenario;
}

void checkReferenceTraceAndDeterminism()
{
    const Scenario scenario = referenceScenario();
    const ScenarioResult first = runScenario(scenario);
    const ScenarioResult second = runScenario(scenario);
    EXPECT(first.diagnostics.empty());
    EXPECT(first.passed);
    EXPECT(first.caseId == "reference");
    EXPECT(first.drive == DriveMode::Explicit);
    EXPECT(first.initial.runId == 0);
    EXPECT(first.initial.revision == 0);
    EXPECT(first.executedOperations == scenario.operations.size());
    EXPECT(first.operations.size() == scenario.operations.size());
    EXPECT(!first.firstDivergence);
    EXPECT(sameScenarioResult(first, second));
    for (std::size_t index = 0; index < first.operations.size(); ++index)
        EXPECT(first.operations[index].ordinal == index);

    std::size_t checkpointCount = 0;
    for (std::size_t index = 0; index < scenario.operations.size(); ++index) {
        if (scenario.operations[index].kind != OperationKind::Checkpoint)
            continue;
        const OperationResult &result = first.operations[index];
        EXPECT(result.kind == OperationKind::Checkpoint);
        EXPECT(result.outcome == Outcome::Applied);
        EXPECT(result.checkpoint.has_value());
        if (result.checkpoint) {
            EXPECT(result.checkpoint->ordinal == index);
            EXPECT(result.checkpoint->checkpointIndex == checkpointCount);
            EXPECT(result.checkpoint->passed);
        }
        ++checkpointCount;
    }
    EXPECT(checkpointCount == fixtures::referenceTrace.size());

    // Independent fixtures also pin boundary observations and endpoint counts.
    const OperationResult &frame60 = first.operations[3]; // Start, cp, Advance 60, cp
    EXPECT(frame60.observation.frame == 60);
    EXPECT(frame60.observation.sourcePhase == SourcePhase::Complementary);
    EXPECT(frame60.observation.sourceRole == SourceRole::Paired);
    EXPECT(frame60.observation.shellRoles ==
           std::vector<ShellRole>({ShellRole::Chosen, ShellRole::Chosen}));
    const OperationResult &frame61 = first.operations[5];
    EXPECT(frame61.observation.frame == 61);
    EXPECT(frame61.observation.waves.size() == 3);
    EXPECT(frame61.observation.waves[2].emission == 2);
    EXPECT(frame61.observation.waves[2].radius > 0.0);
    EXPECT(frame61.observation.shellRoles ==
           std::vector<ShellRole>({ShellRole::Chosen, ShellRole::Chosen,
                                   ShellRole::Chosen}));
    const OperationResult &held = first.operations.back();
    EXPECT(held.observation.phase == RunPhase::Held);
    EXPECT(held.observation.frame == 600);
    EXPECT_NEAR(held.observation.sourceX, fixtures::finalSourceX, 1e-12);
    EXPECT(held.observation.waves.size() == 50);
    const std::size_t chosen = static_cast<std::size_t>(
        std::count(held.observation.shellRoles.begin(),
                   held.observation.shellRoles.end(), ShellRole::Chosen));
    EXPECT(chosen == 30);
}

void checkOperationMetadata()
{
    Scenario scenario;
    scenario.caseId = "operation-metadata";
    scenario.initialAv = 0.5;
    scenario.resolution = 2;
    scenario.operations = {
        Operation::fromCommand(Command::start()),
        Operation::fromCommand(Command::start()),
        Operation::fromCommand(Command::setAv(1.0)),
        Operation::fromCommand(Command::advance(60)),
        Operation::fromCommand(Command::pause()),
        Operation::fromCommand(Command::pause()),
        Operation::fromCommand(Command::stop()),
        Operation::fromCommand(Command::stop()),
    };
    const ScenarioResult result = runScenario(scenario);
    EXPECT(result.diagnostics.empty());
    EXPECT(result.passed);
    EXPECT(result.operations.size() == 8);
    if (result.operations.size() != 8)
        return;
    for (std::size_t index = 0; index < result.operations.size(); ++index)
        EXPECT(result.operations[index].ordinal == index);

    const OperationResult &start = result.operations[0];
    EXPECT(start.kind == OperationKind::Command);
    EXPECT(start.command == "start");
    EXPECT(start.outcome == Outcome::Applied);
    EXPECT(start.reason.empty());
    EXPECT(start.framesAdvanced == 0);
    EXPECT(start.observation.phase == RunPhase::Running);
    EXPECT(start.observation.runId == 1);
    EXPECT(start.observation.revision == 1);

    const OperationResult &rejectedStart = result.operations[1];
    EXPECT(rejectedStart.kind == OperationKind::Command);
    EXPECT(rejectedStart.command == "start");
    EXPECT(rejectedStart.outcome == Outcome::Rejected);
    EXPECT(rejectedStart.reason == "wrong-phase");
    EXPECT(rejectedStart.framesAdvanced == 0);
    EXPECT(sameObservation(rejectedStart.observation, start.observation));

    const OperationResult &setAv = result.operations[2];
    EXPECT(setAv.command == "set-av 1");
    EXPECT(setAv.outcome == Outcome::Applied);
    EXPECT(setAv.reason.empty());
    EXPECT(setAv.framesAdvanced == 0);
    EXPECT(setAv.observation.av == 1.0);
    EXPECT(setAv.observation.revision == 2);

    const OperationResult &advance = result.operations[3];
    EXPECT(advance.command == "advance 60");
    EXPECT(advance.outcome == Outcome::Applied);
    EXPECT(advance.reason.empty());
    EXPECT(advance.framesAdvanced == 60);
    EXPECT(advance.observation.frame == 60);
    EXPECT(advance.observation.revision == 3);

    const OperationResult &pause = result.operations[4];
    EXPECT(pause.command == "pause");
    EXPECT(pause.outcome == Outcome::Applied);
    EXPECT(pause.reason.empty());
    EXPECT(pause.framesAdvanced == 0);
    EXPECT(pause.observation.phase == RunPhase::Paused);

    const OperationResult &rejectedPause = result.operations[5];
    EXPECT(rejectedPause.command == "pause");
    EXPECT(rejectedPause.outcome == Outcome::Rejected);
    EXPECT(rejectedPause.reason == "wrong-phase");
    EXPECT(sameObservation(rejectedPause.observation, pause.observation));

    const OperationResult &stop = result.operations[6];
    EXPECT(stop.command == "stop");
    EXPECT(stop.outcome == Outcome::Applied);
    EXPECT(stop.reason.empty());
    EXPECT(stop.observation.phase == RunPhase::Stopped);
    EXPECT(stop.observation.frame == 0);

    const OperationResult &unchangedStop = result.operations[7];
    EXPECT(unchangedStop.command == "stop");
    EXPECT(unchangedStop.outcome == Outcome::Unchanged);
    EXPECT(unchangedStop.reason.empty());
    EXPECT(sameObservation(unchangedStop.observation, stop.observation));
}

void checkEndpointMatrix()
{
    Batch batch;
    for (const fixtures::EndpointCount &endpoint : fixtures::endpointCounts) {
        for (bool complementaryDisplay : {false, true}) {
            Scenario scenario;
            scenario.caseId = "endpoint-n" + std::to_string(endpoint.resolution) +
                              (complementaryDisplay ? "-display-on" : "-display-off");
            scenario.drive = DriveMode::Explicit;
            scenario.initialAv = 1.0;
            scenario.resolution = endpoint.resolution;
            scenario.alternating = true;
            scenario.complementaryDisplay = complementaryDisplay;
            scenario.operations.push_back(Operation::fromCommand(Command::start()));
            scenario.operations.push_back(
                Operation::fromCommand(Command::advance(finalFrame)));

            const std::vector<ShellRole> roles = formulaShellRoles(
                endpoint.resolution, finalFrame, true, complementaryDisplay);
            const fixtures::RoleCount &expectedCount =
                complementaryDisplay ? endpoint.displayOn : endpoint.displayOff;
            const std::size_t chosen = static_cast<std::size_t>(
                std::count(roles.begin(), roles.end(), ShellRole::Chosen));
            const std::size_t paired = static_cast<std::size_t>(
                std::count(roles.begin(), roles.end(), ShellRole::Paired));
            const std::size_t hidden = static_cast<std::size_t>(
                std::count(roles.begin(), roles.end(), ShellRole::Hidden));
            EXPECT(roles.size() == endpoint.emitted);
            EXPECT(chosen == expectedCount.chosen);
            EXPECT(paired == expectedCount.paired);
            EXPECT(hidden == expectedCount.hidden);

            ExpectedObservation expected;
            expected.phase = RunPhase::Held;
            expected.frame = finalFrame;
            expected.av = ContinuousExpectation{1.0, 1e-12};
            expected.resolution = endpoint.resolution;
            expected.alternating = true;
            expected.sourcePhase = SourcePhase::Visible;
            expected.sourceX = ContinuousExpectation{fixtures::finalSourceX, 1e-12};
            expected.waveCount = endpoint.emitted;
            expected.waves = std::vector<ExpectedWave>();
            for (std::size_t index = 0; index < endpoint.emitted; ++index) {
                ExpectedWave wave;
                wave.emission = static_cast<std::int64_t>(index);
                const double emissionTime =
                    double(index) / double(endpoint.resolution);
                wave.centerX = ContinuousExpectation{1.0 * emissionTime, 1e-12};
                wave.radius = ContinuousExpectation{
                    double(finalFrame) / 60.0 - emissionTime, 1e-12};
                wave.resolution = endpoint.resolution;
                wave.emissionTime = ContinuousExpectation{emissionTime, 1e-12};
                expected.waves->push_back(wave);
            }
            expected.sourceRole = SourceRole::Chosen;
            expected.shellRoles = roles;
            scenario.operations.push_back(Operation::fromCheckpoint(expected));
            batch.cases.push_back(std::move(scenario));
        }
    }
    const BatchResult result = runBatch(batch);
    EXPECT(result.diagnostics.empty());
    EXPECT(result.passed);
    EXPECT(result.executedCases == batch.cases.size());
    EXPECT(result.executedOperations == batch.cases.size() * 3);
    EXPECT(result.cases.size() == batch.cases.size());
    for (const ScenarioResult &caseResult : result.cases)
        EXPECT(caseResult.passed);
}

void checkCompareAndFirstDivergence()
{
    Observation actual;
    actual.runId = 2;
    actual.revision = 5;
    actual.phase = RunPhase::Running;
    actual.frame = 60;
    actual.av = 0.5;
    actual.resolution = 2;
    actual.alternating = true;
    actual.sourcePhase = SourcePhase::Complementary;
    actual.sourceX = 0.5;
    actual.waves = {
        WaveObservation{0, 0.0, 1.0, 2, 0.0},
        WaveObservation{1, 0.25, 0.5, 2, 0.5},
    };
    actual.sourceRole = SourceRole::Paired;
    actual.shellRoles = {ShellRole::Chosen, ShellRole::Chosen};

    ExpectedObservation matching;
    matching.runId = 2;
    matching.revision = 5;
    matching.phase = RunPhase::Running;
    matching.frame = 60;
    matching.av = ContinuousExpectation{0.5, 1e-12};
    matching.resolution = 2;
    matching.alternating = true;
    matching.sourcePhase = SourcePhase::Complementary;
    matching.sourceX = ContinuousExpectation{0.5, 1e-12};
    matching.waveCount = 2;
    ExpectedWave wave0;
    wave0.emission = 0;
    wave0.centerX = ContinuousExpectation{0.0, 1e-12};
    wave0.radius = ContinuousExpectation{1.0, 1e-12};
    wave0.resolution = 2;
    wave0.emissionTime = ContinuousExpectation{0.0, 1e-12};
    ExpectedWave wave1;
    wave1.emission = 1;
    wave1.centerX = ContinuousExpectation{0.25, 1e-12};
    wave1.radius = ContinuousExpectation{0.5, 1e-12};
    wave1.resolution = 2;
    wave1.emissionTime = ContinuousExpectation{0.5, 1e-12};
    matching.waves = std::vector<ExpectedWave>({wave0, wave1});
    matching.sourceRole = SourceRole::Paired;
    matching.shellRoles = std::vector<ShellRole>({ShellRole::Chosen, ShellRole::Chosen});
    const CompareResult matched = compare(matching, actual);
    EXPECT(matched.matched);
    EXPECT(matched.diagnostics.empty());

    // Tolerance is inclusive and must be explicit.
    ExpectedObservation edge = matching;
    edge.sourceX = ContinuousExpectation{0.5 + 1e-9, 1e-9};
    EXPECT(compare(edge, actual).matched);
    edge.sourceX = ContinuousExpectation{0.51, 0.005};
    const CompareResult failedTolerance = compare(edge, actual);
    EXPECT(!failedTolerance.matched);
    EXPECT(failedTolerance.diagnostics.empty());
    EXPECT(failedTolerance.divergence.field == "sourceX");
    EXPECT(failedTolerance.divergence.expected == "0.51");
    EXPECT(failedTolerance.divergence.actual == "0.5");
    EXPECT(failedTolerance.divergence.hasTolerance);
    EXPECT(failedTolerance.divergence.tolerance == 0.005);

    // Fixed field order: revision precedes frame, frame precedes later fields.
    ExpectedObservation ordered = matching;
    ordered.revision = 9;
    ordered.frame = 61;
    ordered.shellRoles = std::vector<ShellRole>({ShellRole::Chosen, ShellRole::Paired});
    const CompareResult revisionFirst = compare(ordered, actual);
    EXPECT(!revisionFirst.matched);
    EXPECT(revisionFirst.divergence.field == "revision");
    ordered.revision = 5;
    const CompareResult frameFirst = compare(ordered, actual);
    EXPECT(!frameFirst.matched);
    EXPECT(frameFirst.divergence.field == "frame");
    ordered.frame = 60;
    const CompareResult roleDivergence = compare(ordered, actual);
    EXPECT(!roleDivergence.matched);
    EXPECT(roleDivergence.divergence.field == "shellRoles[1]");
    EXPECT(roleDivergence.divergence.expected == "paired");
    EXPECT(roleDivergence.divergence.actual == "chosen");
    EXPECT(!roleDivergence.divergence.hasTolerance);

    ExpectedObservation waveMismatch = matching;
    ExpectedWave badRadius = wave1;
    badRadius.radius = ContinuousExpectation{0.75, 0.1};
    (*waveMismatch.waves)[1] = badRadius;
    const CompareResult radiusDivergence = compare(waveMismatch, actual);
    EXPECT(!radiusDivergence.matched);
    EXPECT(radiusDivergence.divergence.field == "waves[1].radius");
    EXPECT(radiusDivergence.divergence.hasTolerance);
    EXPECT(radiusDivergence.divergence.tolerance == 0.1);

    ExpectedObservation countMismatch = matching;
    countMismatch.waveCount = 3;
    const CompareResult countDivergence = compare(countMismatch, actual);
    EXPECT(!countDivergence.matched);
    EXPECT(countDivergence.divergence.field == "waveCount");

    // Non-finite observations and expectations are rejected as diagnostics.
    Observation nanActual = actual;
    nanActual.sourceX = std::numeric_limits<double>::quiet_NaN();
    const CompareResult nanActualResult = compare(matching, nanActual);
    EXPECT(!nanActualResult.matched);
    EXPECT_DIAGNOSTIC(nanActualResult.diagnostics, "actual.sourceX", "non-finite");

    Observation infWave = actual;
    infWave.waves[0].radius = std::numeric_limits<double>::infinity();
    EXPECT_DIAGNOSTIC(compare(matching, infWave).diagnostics,
                      "actual.waves[0].radius", "non-finite");

    ExpectedObservation nanExpected = matching;
    nanExpected.av = ContinuousExpectation{
        std::numeric_limits<double>::quiet_NaN(), 0.1};
    EXPECT_DIAGNOSTIC(compare(nanExpected, actual).diagnostics, "av.value",
                      "non-finite");

    ExpectedObservation badTolerance = matching;
    badTolerance.sourceX = ContinuousExpectation{0.5, -1.0};
    EXPECT_DIAGNOSTIC(compare(badTolerance, actual).diagnostics,
                      "sourceX.absoluteTolerance", "invalid-tolerance");
    badTolerance.sourceX = ContinuousExpectation{
        0.5, std::numeric_limits<double>::infinity()};
    EXPECT_DIAGNOSTIC(compare(badTolerance, actual).diagnostics,
                      "sourceX.absoluteTolerance", "invalid-tolerance");

    // Omitting a continuous tolerance is guarded instead of becoming implicit
    // exact comparison.
    ExpectedObservation omittedTolerance;
    omittedTolerance.av = ContinuousExpectation{0.5};
    const CompareResult omittedToleranceResult =
        compare(omittedTolerance, actual);
    EXPECT(!omittedToleranceResult.matched);
    EXPECT_DIAGNOSTIC(omittedToleranceResult.diagnostics,
                      "av.absoluteTolerance", "invalid-tolerance");

    // An explicit zero tolerance still produces a continuous divergence with
    // tolerance presence and a zero value.
    ExpectedObservation zeroTolerance = matching;
    zeroTolerance.sourceX = ContinuousExpectation{0.75, 0.0};
    const CompareResult zeroToleranceResult = compare(zeroTolerance, actual);
    EXPECT(!zeroToleranceResult.matched);
    EXPECT(zeroToleranceResult.diagnostics.empty());
    EXPECT(zeroToleranceResult.divergence.field == "sourceX");
    EXPECT(zeroToleranceResult.divergence.hasTolerance);
    EXPECT(zeroToleranceResult.divergence.tolerance == 0.0);

    // Non-finite actual av and remaining wave fields are rejected too.
    Observation infAv = actual;
    infAv.av = std::numeric_limits<double>::infinity();
    EXPECT_DIAGNOSTIC(compare(matching, infAv).diagnostics, "actual.av",
                      "non-finite");
    const std::pair<const char *, double WaveObservation::*> actualWaveFields[] = {
        {"centerX", &WaveObservation::centerX},
        {"radius", &WaveObservation::radius},
        {"emissionTime", &WaveObservation::emissionTime},
    };
    for (const auto &field : actualWaveFields) {
        Observation candidate = actual;
        (candidate.waves[0].*field.second) =
            std::numeric_limits<double>::quiet_NaN();
        EXPECT_DIAGNOSTIC(compare(matching, candidate).diagnostics,
                          std::string("actual.waves[0].") + field.first,
                          "non-finite");
    }

    // Expected wave continuous fields validate value and tolerance domains.
    const std::pair<const char *,
                    std::optional<ContinuousExpectation> ExpectedWave::*>
        expectedWaveFields[] = {
            {"centerX", &ExpectedWave::centerX},
            {"radius", &ExpectedWave::radius},
            {"emissionTime", &ExpectedWave::emissionTime},
        };
    for (const auto &field : expectedWaveFields) {
        ExpectedObservation candidate = matching;
        ((*candidate.waves)[0].*field.second) =
            ContinuousExpectation{1.0, -1.0};
        EXPECT_DIAGNOSTIC(compare(candidate, actual).diagnostics,
                          std::string("waves[0].") + field.first +
                              ".absoluteTolerance",
                          "invalid-tolerance");
        candidate = matching;
        ((*candidate.waves)[0].*field.second) =
            ContinuousExpectation{1.0, std::numeric_limits<double>::infinity()};
        EXPECT_DIAGNOSTIC(compare(candidate, actual).diagnostics,
                          std::string("waves[0].") + field.first +
                              ".absoluteTolerance",
                          "invalid-tolerance");
        candidate = matching;
        ((*candidate.waves)[0].*field.second) =
            ContinuousExpectation{std::numeric_limits<double>::quiet_NaN(), 0.1};
        EXPECT_DIAGNOSTIC(compare(candidate, actual).diagnostics,
                          std::string("waves[0].") + field.first + ".value",
                          "non-finite");
    }

    // Typed invalid enum domains are rejected for both expected and actual.
    ExpectedObservation badExpectedPhase = matching;
    badExpectedPhase.phase = static_cast<RunPhase>(99);
    EXPECT_DIAGNOSTIC(compare(badExpectedPhase, actual).diagnostics,
                      "phase", "invalid-domain");
    ExpectedObservation badExpectedSourcePhase = matching;
    badExpectedSourcePhase.sourcePhase = static_cast<SourcePhase>(99);
    EXPECT_DIAGNOSTIC(compare(badExpectedSourcePhase, actual).diagnostics,
                      "sourcePhase", "invalid-domain");
    ExpectedObservation badExpectedSourceRole = matching;
    badExpectedSourceRole.sourceRole = static_cast<SourceRole>(99);
    EXPECT_DIAGNOSTIC(compare(badExpectedSourceRole, actual).diagnostics,
                      "sourceRole", "invalid-domain");
    ExpectedObservation badExpectedShellRole = matching;
    (*badExpectedShellRole.shellRoles)[0] = static_cast<ShellRole>(99);
    EXPECT_DIAGNOSTIC(compare(badExpectedShellRole, actual).diagnostics,
                      "shellRoles[0]", "invalid-domain");

    Observation badActualPhase = actual;
    badActualPhase.phase = static_cast<RunPhase>(99);
    EXPECT_DIAGNOSTIC(compare(matching, badActualPhase).diagnostics,
                      "actual.phase", "invalid-domain");
    Observation badActualSourcePhase = actual;
    badActualSourcePhase.sourcePhase = static_cast<SourcePhase>(99);
    EXPECT_DIAGNOSTIC(compare(matching, badActualSourcePhase).diagnostics,
                      "actual.sourcePhase", "invalid-domain");
    Observation badActualSourceRole = actual;
    badActualSourceRole.sourceRole = static_cast<SourceRole>(99);
    EXPECT_DIAGNOSTIC(compare(matching, badActualSourceRole).diagnostics,
                      "actual.sourceRole", "invalid-domain");
    Observation badActualShellRole = actual;
    badActualShellRole.shellRoles[0] = static_cast<ShellRole>(99);
    EXPECT_DIAGNOSTIC(compare(matching, badActualShellRole).diagnostics,
                      "actual.shellRoles[0]", "invalid-domain");
}

void checkComparisonFieldTable()
{
    Observation actual;
    actual.runId = 7;
    actual.revision = 11;
    actual.phase = RunPhase::Running;
    actual.frame = 60;
    actual.av = 0.5;
    actual.resolution = 2;
    actual.alternating = true;
    actual.sourcePhase = SourcePhase::Complementary;
    actual.sourceX = 0.5;
    actual.waves = {
        WaveObservation{0, 0.0, 1.0, 2, 0.0},
        WaveObservation{1, 0.25, 0.5, 2, 0.5},
    };
    actual.sourceRole = SourceRole::Paired;
    actual.shellRoles = {ShellRole::Chosen, ShellRole::Chosen};

    ExpectedObservation matching;
    matching.runId = 7;
    matching.revision = 11;
    matching.phase = RunPhase::Running;
    matching.frame = 60;
    matching.av = ContinuousExpectation{0.5, 1e-12};
    matching.resolution = 2;
    matching.alternating = true;
    matching.sourcePhase = SourcePhase::Complementary;
    matching.sourceX = ContinuousExpectation{0.5, 1e-12};
    matching.waveCount = 2;
    ExpectedWave wave0;
    wave0.emission = 0;
    wave0.centerX = ContinuousExpectation{0.0, 1e-12};
    wave0.radius = ContinuousExpectation{1.0, 1e-12};
    wave0.resolution = 2;
    wave0.emissionTime = ContinuousExpectation{0.0, 1e-12};
    ExpectedWave wave1;
    wave1.emission = 1;
    wave1.centerX = ContinuousExpectation{0.25, 1e-12};
    wave1.radius = ContinuousExpectation{0.5, 1e-12};
    wave1.resolution = 2;
    wave1.emissionTime = ContinuousExpectation{0.5, 1e-12};
    matching.waves = std::vector<ExpectedWave>({wave0, wave1});
    matching.sourceRole = SourceRole::Paired;
    matching.shellRoles = std::vector<ShellRole>({ShellRole::Chosen, ShellRole::Chosen});

    const CompareResult base = compare(matching, actual);
    EXPECT(base.matched);
    EXPECT(base.diagnostics.empty());

    const auto expectField = [&](const char *label, auto mutate,
                                 const char *field, const char *expectedText,
                                 const char *actualText, bool hasTolerance,
                                 double tolerance) {
        ExpectedObservation candidate = matching;
        mutate(candidate);
        const CompareResult result = compare(candidate, actual);
        EXPECT_MSG(!result.matched, std::string(label) + " should diverge");
        EXPECT_MSG(result.diagnostics.empty(),
                   std::string(label) + " should not produce diagnostics");
        EXPECT_MSG(result.divergence.field == field,
                   std::string(label) + " field was " + result.divergence.field);
        EXPECT_MSG(result.divergence.expected == expectedText,
                   std::string(label) + " expected text was " +
                       result.divergence.expected);
        EXPECT_MSG(result.divergence.actual == actualText,
                   std::string(label) + " actual text was " +
                       result.divergence.actual);
        EXPECT_MSG(result.divergence.hasTolerance == hasTolerance,
                   std::string(label) + " tolerance presence mismatch");
        EXPECT_MSG(result.divergence.tolerance == tolerance,
                   std::string(label) + " tolerance value mismatch");
    };

    expectField("runId", [](ExpectedObservation &e) { e.runId = 8; },
                "runId", "8", "7", false, 0.0);
    expectField("revision", [](ExpectedObservation &e) { e.revision = 12; },
                "revision", "12", "11", false, 0.0);
    expectField("phase", [](ExpectedObservation &e) { e.phase = RunPhase::Held; },
                "phase", "held", "running", false, 0.0);
    expectField("frame", [](ExpectedObservation &e) { e.frame = 61; },
                "frame", "61", "60", false, 0.0);
    expectField("av",
                [](ExpectedObservation &e) {
                    e.av = ContinuousExpectation{0.75, 0.1};
                },
                "av", "0.75", "0.5", true, 0.1);
    expectField("resolution", [](ExpectedObservation &e) { e.resolution = 5; },
                "resolution", "5", "2", false, 0.0);
    expectField("alternating", [](ExpectedObservation &e) { e.alternating = false; },
                "alternating", "false", "true", false, 0.0);
    expectField("sourcePhase",
                [](ExpectedObservation &e) { e.sourcePhase = SourcePhase::Visible; },
                "sourcePhase", "visible", "complementary", false, 0.0);
    expectField("sourceX",
                [](ExpectedObservation &e) {
                    e.sourceX = ContinuousExpectation{0.75, 0.1};
                },
                "sourceX", "0.75", "0.5", true, 0.1);
    expectField("waveCount", [](ExpectedObservation &e) { e.waveCount = 3; },
                "waveCount", "3", "2", false, 0.0);
    expectField("waves[0].emission",
                [](ExpectedObservation &e) { (*e.waves)[0].emission = 1; },
                "waves[0].emission", "1", "0", false, 0.0);
    expectField("waves[0].centerX",
                [](ExpectedObservation &e) {
                    (*e.waves)[0].centerX = ContinuousExpectation{0.25, 0.1};
                },
                "waves[0].centerX", "0.25", "0", true, 0.1);
    expectField("waves[0].radius",
                [](ExpectedObservation &e) {
                    (*e.waves)[0].radius = ContinuousExpectation{1.25, 0.1};
                },
                "waves[0].radius", "1.25", "1", true, 0.1);
    expectField("waves[0].resolution",
                [](ExpectedObservation &e) { (*e.waves)[0].resolution = 5; },
                "waves[0].resolution", "5", "2", false, 0.0);
    expectField("waves[0].emissionTime",
                [](ExpectedObservation &e) {
                    (*e.waves)[0].emissionTime = ContinuousExpectation{0.25, 0.1};
                },
                "waves[0].emissionTime", "0.25", "0", true, 0.1);
    expectField("sourceRole",
                [](ExpectedObservation &e) { e.sourceRole = SourceRole::Chosen; },
                "sourceRole", "chosen", "paired", false, 0.0);
    expectField("shellRoles[1]",
                [](ExpectedObservation &e) {
                    (*e.shellRoles)[1] = ShellRole::Paired;
                },
                "shellRoles[1]", "paired", "chosen", false, 0.0);

    // Every field wrong at once, then fixed in the documented order; each
    // comparison must report the earliest remaining mismatch.
    ExpectedObservation allWrong = matching;
    allWrong.runId = 99;
    allWrong.revision = 99;
    allWrong.phase = RunPhase::Held;
    allWrong.frame = 99;
    allWrong.av = ContinuousExpectation{0.9, 0.001};
    allWrong.resolution = 5;
    allWrong.alternating = false;
    allWrong.sourcePhase = SourcePhase::Visible;
    allWrong.sourceX = ContinuousExpectation{0.9, 0.001};
    allWrong.waveCount = 99;
    (*allWrong.waves)[0].emission = 9;
    (*allWrong.waves)[0].centerX = ContinuousExpectation{0.9, 0.001};
    (*allWrong.waves)[0].radius = ContinuousExpectation{0.9, 0.001};
    (*allWrong.waves)[0].resolution = 5;
    (*allWrong.waves)[0].emissionTime = ContinuousExpectation{0.9, 0.001};
    (*allWrong.waves)[1].emission = 9;
    (*allWrong.waves)[1].centerX = ContinuousExpectation{0.9, 0.001};
    (*allWrong.waves)[1].radius = ContinuousExpectation{0.9, 0.001};
    (*allWrong.waves)[1].resolution = 5;
    (*allWrong.waves)[1].emissionTime = ContinuousExpectation{0.9, 0.001};
    allWrong.sourceRole = SourceRole::Chosen;
    (*allWrong.shellRoles)[1] = ShellRole::Paired;

    const auto expectNextAndFix = [&](const char *field, auto fix) {
        const CompareResult result = compare(allWrong, actual);
        EXPECT_MSG(!result.matched, std::string("order ") + field + " must fail");
        EXPECT_MSG(result.divergence.field == field,
                   std::string("order expected ") + field + " got " +
                       result.divergence.field);
        fix(allWrong);
    };
    expectNextAndFix("runId", [&](ExpectedObservation &e) { e.runId = matching.runId; });
    expectNextAndFix("revision", [&](ExpectedObservation &e) { e.revision = matching.revision; });
    expectNextAndFix("phase", [&](ExpectedObservation &e) { e.phase = matching.phase; });
    expectNextAndFix("frame", [&](ExpectedObservation &e) { e.frame = matching.frame; });
    expectNextAndFix("av", [&](ExpectedObservation &e) { e.av = matching.av; });
    expectNextAndFix("resolution", [&](ExpectedObservation &e) { e.resolution = matching.resolution; });
    expectNextAndFix("alternating", [&](ExpectedObservation &e) { e.alternating = matching.alternating; });
    expectNextAndFix("sourcePhase", [&](ExpectedObservation &e) { e.sourcePhase = matching.sourcePhase; });
    expectNextAndFix("sourceX", [&](ExpectedObservation &e) { e.sourceX = matching.sourceX; });
    expectNextAndFix("waveCount", [&](ExpectedObservation &e) { e.waveCount = matching.waveCount; });
    expectNextAndFix("waves[0].emission", [&](ExpectedObservation &e) { (*e.waves)[0].emission = (*matching.waves)[0].emission; });
    expectNextAndFix("waves[0].centerX", [&](ExpectedObservation &e) { (*e.waves)[0].centerX = (*matching.waves)[0].centerX; });
    expectNextAndFix("waves[0].radius", [&](ExpectedObservation &e) { (*e.waves)[0].radius = (*matching.waves)[0].radius; });
    expectNextAndFix("waves[0].resolution", [&](ExpectedObservation &e) { (*e.waves)[0].resolution = (*matching.waves)[0].resolution; });
    expectNextAndFix("waves[0].emissionTime", [&](ExpectedObservation &e) { (*e.waves)[0].emissionTime = (*matching.waves)[0].emissionTime; });
    expectNextAndFix("waves[1].emission", [&](ExpectedObservation &e) { (*e.waves)[1].emission = (*matching.waves)[1].emission; });
    expectNextAndFix("waves[1].centerX", [&](ExpectedObservation &e) { (*e.waves)[1].centerX = (*matching.waves)[1].centerX; });
    expectNextAndFix("waves[1].radius", [&](ExpectedObservation &e) { (*e.waves)[1].radius = (*matching.waves)[1].radius; });
    expectNextAndFix("waves[1].resolution", [&](ExpectedObservation &e) { (*e.waves)[1].resolution = (*matching.waves)[1].resolution; });
    expectNextAndFix("waves[1].emissionTime", [&](ExpectedObservation &e) { (*e.waves)[1].emissionTime = (*matching.waves)[1].emissionTime; });
    expectNextAndFix("sourceRole", [&](ExpectedObservation &e) { e.sourceRole = matching.sourceRole; });
    expectNextAndFix("shellRoles[1]", [&](ExpectedObservation &e) { (*e.shellRoles)[1] = (*matching.shellRoles)[1]; });
    EXPECT(compare(allWrong, actual).matched);

    // Cardinality mismatches report counts without reading past actual data.
    ExpectedObservation shorterWaves = matching;
    shorterWaves.waves->resize(1);
    const CompareResult shorterWavesResult = compare(shorterWaves, actual);
    EXPECT(!shorterWavesResult.matched);
    EXPECT(shorterWavesResult.divergence.field == "waves");
    EXPECT(shorterWavesResult.divergence.expected == "1");
    EXPECT(shorterWavesResult.divergence.actual == "2");
    EXPECT(!shorterWavesResult.divergence.hasTolerance);

    ExpectedObservation longerWaves = matching;
    longerWaves.waves->push_back(wave1);
    const CompareResult longerWavesResult = compare(longerWaves, actual);
    EXPECT(!longerWavesResult.matched);
    EXPECT(longerWavesResult.divergence.field == "waves");
    EXPECT(longerWavesResult.divergence.expected == "3");
    EXPECT(longerWavesResult.divergence.actual == "2");

    Observation shorterActual = actual;
    shorterActual.waves.resize(1);
    ExpectedObservation withoutWaveCount = matching;
    withoutWaveCount.waveCount.reset();
    const CompareResult shorterActualWavesResult =
        compare(withoutWaveCount, shorterActual);
    EXPECT(!shorterActualWavesResult.matched);
    EXPECT(shorterActualWavesResult.divergence.field == "waves");
    EXPECT(shorterActualWavesResult.divergence.expected == "2");
    EXPECT(shorterActualWavesResult.divergence.actual == "1");

    ExpectedObservation shorterRoles = matching;
    shorterRoles.shellRoles->resize(1);
    const CompareResult shorterRolesResult = compare(shorterRoles, actual);
    EXPECT(!shorterRolesResult.matched);
    EXPECT(shorterRolesResult.divergence.field == "shellRoles");
    EXPECT(shorterRolesResult.divergence.expected == "1");
    EXPECT(shorterRolesResult.divergence.actual == "2");

    ExpectedObservation longerRoles = matching;
    longerRoles.shellRoles->push_back(ShellRole::Chosen);
    const CompareResult longerRolesResult = compare(longerRoles, actual);
    EXPECT(!longerRolesResult.matched);
    EXPECT(longerRolesResult.divergence.field == "shellRoles");
    EXPECT(longerRolesResult.divergence.expected == "3");
    EXPECT(longerRolesResult.divergence.actual == "2");

    Observation shorterActualRoles = actual;
    shorterActualRoles.shellRoles.resize(1);
    const CompareResult shorterActualRolesResult =
        compare(matching, shorterActualRoles);
    EXPECT(!shorterActualRolesResult.matched);
    EXPECT(shorterActualRolesResult.divergence.field == "shellRoles");
    EXPECT(shorterActualRolesResult.divergence.expected == "2");
    EXPECT(shorterActualRolesResult.divergence.actual == "1");
}

void checkWrongExpectationsAndPathOrdering()
{
    // Deliberately wrong checkpoint count names the first divergence and stops
    // the failing case at that checkpoint.
    Scenario wrong = simpleScenario("wrong-count", 60);
    wrong.operations[2].expectation.waveCount = 3;
    wrong.operations.push_back(Operation::fromCommand(Command::advance(1)));
    const ScenarioResult wrongResult = runScenario(wrong);
    EXPECT(wrongResult.diagnostics.empty());
    EXPECT(!wrongResult.passed);
    EXPECT(wrongResult.executedOperations == 3);
    EXPECT(wrongResult.operations.size() == 3);
    EXPECT(wrongResult.firstDivergence.has_value());
    if (wrongResult.firstDivergence) {
        EXPECT(wrongResult.firstDivergence->caseId == "wrong-count");
        EXPECT(wrongResult.firstDivergence->field == "checkpoint[0].waveCount");
        EXPECT(wrongResult.firstDivergence->expected == "3");
        EXPECT(wrongResult.firstDivergence->actual == "2");
        EXPECT(!wrongResult.firstDivergence->hasTolerance);
    }
    const OperationResult &failedCheckpoint = wrongResult.operations[2];
    EXPECT(failedCheckpoint.ordinal == 2);
    EXPECT(failedCheckpoint.kind == OperationKind::Checkpoint);
    EXPECT(failedCheckpoint.outcome == Outcome::Rejected);
    EXPECT(failedCheckpoint.checkpoint.has_value());
    if (failedCheckpoint.checkpoint) {
        EXPECT(!failedCheckpoint.checkpoint->passed);
        EXPECT(failedCheckpoint.checkpoint->divergence.field ==
               "checkpoint[0].waveCount");
        EXPECT(failedCheckpoint.checkpoint->divergence.caseId == "wrong-count");
        if (wrongResult.firstDivergence)
            EXPECT(sameDivergence(*wrongResult.firstDivergence,
                                  failedCheckpoint.checkpoint->divergence));
    }

    // Checkpoint/field ordering and path numbering.
    Scenario ordered;
    ordered.caseId = "ordered";
    ordered.initialAv = 0.5;
    ordered.resolution = 2;
    ordered.alternating = true;
    ordered.operations = {
        Operation::fromCommand(Command::start()),
        Operation::fromCommand(Command::advance(60)),
    };
    ExpectedObservation passFrame;
    passFrame.frame = 60;
    ordered.operations.push_back(Operation::fromCheckpoint(passFrame));
    ExpectedObservation passCount;
    passCount.waveCount = 2;
    ordered.operations.push_back(Operation::fromCheckpoint(passCount));
    ExpectedObservation wrongRoles;
    wrongRoles.shellRoles = std::vector<ShellRole>({ShellRole::Chosen, ShellRole::Paired});
    ordered.operations.push_back(Operation::fromCheckpoint(wrongRoles));
    const ScenarioResult orderedResult = runScenario(ordered);
    EXPECT(!orderedResult.passed);
    EXPECT(orderedResult.firstDivergence.has_value());
    if (orderedResult.firstDivergence) {
        EXPECT(orderedResult.firstDivergence->field ==
               "checkpoint[2].shellRoles[1]");
        EXPECT(orderedResult.firstDivergence->expected == "paired");
        EXPECT(orderedResult.firstDivergence->actual == "chosen");
    }

    // Multi-field checkpoint reports the earliest field in declaration order.
    Scenario multi;
    multi.caseId = "multi-field";
    multi.initialAv = 0.5;
    multi.resolution = 2;
    multi.alternating = false;
    multi.operations = {
        Operation::fromCommand(Command::start()),
    };
    ExpectedObservation multiExpected;
    multiExpected.runId = 1;
    multiExpected.revision = 1;
    multiExpected.phase = RunPhase::Running;
    multiExpected.frame = 5;
    multiExpected.sourceX = ContinuousExpectation{1.0, 0.0};
    multiExpected.waveCount = 1;
    multi.operations.push_back(Operation::fromCheckpoint(multiExpected));
    const ScenarioResult multiResult = runScenario(multi);
    EXPECT(!multiResult.passed);
    EXPECT(multiResult.firstDivergence.has_value());
    if (multiResult.firstDivergence)
        EXPECT(multiResult.firstDivergence->field == "checkpoint[0].frame");

    // Non-finite expectation is rejected as invalid input, not an assertion.
    Scenario invalidExpectation;
    invalidExpectation.caseId = "non-finite-expectation";
    invalidExpectation.initialAv = 0.5;
    invalidExpectation.resolution = 2;
    invalidExpectation.operations = {
        Operation::fromCommand(Command::start()),
        Operation::fromCheckpoint(ExpectedObservation{
            std::nullopt, std::nullopt, std::nullopt, std::nullopt,
            ContinuousExpectation{std::numeric_limits<double>::quiet_NaN(), 0.1},
            std::nullopt, std::nullopt, std::nullopt, std::nullopt, std::nullopt,
            std::nullopt, std::nullopt, std::nullopt}),
    };
    const ScenarioResult invalidResult = runScenario(invalidExpectation);
    EXPECT(!invalidResult.passed);
    EXPECT(invalidResult.executedOperations == 0);
    EXPECT(invalidResult.operations.empty());
    EXPECT_DIAGNOSTIC(invalidResult.diagnostics, "operations[1].checkpoint.expect.av.value",
                      "non-finite");
}

void checkFreshBatchIsolationAndContinuation()
{
    Scenario failing = simpleScenario("failing", 60);
    failing.operations[2].expectation.waveCount = 99;
    const Scenario good = referenceScenario();
    Batch batch;
    batch.cases.push_back(failing);
    batch.cases.push_back(good);
    batch.cases.push_back(good);
    const BatchResult first = runBatch(batch);
    const BatchResult second = runBatch(batch);
    EXPECT(first.diagnostics.empty());
    EXPECT(!first.passed);
    EXPECT(first.executedCases == 3);
    EXPECT(first.cases.size() == 3);
    EXPECT(first.cases[0].passed == false);
    EXPECT(first.cases[0].firstDivergence.has_value());
    if (first.cases[0].firstDivergence)
        EXPECT(first.cases[0].firstDivergence->field == "checkpoint[0].waveCount");
    EXPECT(first.cases[1].passed);
    EXPECT(first.cases[2].passed);
    EXPECT(first.cases[1].initial.runId == 0);
    EXPECT(first.cases[1].initial.revision == 0);
    EXPECT(first.cases[1].operations[0].observation.runId == 1);
    EXPECT(first.cases[1].operations[0].observation.revision == 1);
    EXPECT(first.cases[2].initial.runId == 0);
    EXPECT(first.cases[2].initial.revision == 0);
    EXPECT(first.executedOperations ==
           first.cases[0].executedOperations + first.cases[1].executedOperations +
               first.cases[2].executedOperations);
    EXPECT(first.firstDivergence.has_value());
    if (first.firstDivergence)
        EXPECT(first.firstDivergence->caseId == "failing");
    EXPECT(sameBatchResult(first, second));

    const ScenarioResult standalone = runScenario(good);
    EXPECT(standalone.passed);
    EXPECT(sameScenarioResult(standalone, first.cases[1]));
    EXPECT(sameScenarioResult(first.cases[1], first.cases[2]));

    // Two failing cases keep separate divergences and counters; top-level
    // firstDivergence comes from the earliest failing case.
    Scenario failingRoles = simpleScenario("failing-roles", 60);
    failingRoles.operations[2].expectation.shellRoles =
        std::vector<ShellRole>({ShellRole::Chosen, ShellRole::Paired});
    Batch multiFail;
    multiFail.cases.push_back(failing);
    multiFail.cases.push_back(failingRoles);
    const BatchResult multiFailResult = runBatch(multiFail);
    EXPECT(multiFailResult.diagnostics.empty());
    EXPECT(!multiFailResult.passed);
    EXPECT(multiFailResult.executedCases == 2);
    EXPECT(multiFailResult.executedOperations == 6);
    EXPECT(multiFailResult.cases.size() == 2);
    if (multiFailResult.cases.size() == 2) {
        EXPECT(multiFailResult.cases[0].executedOperations == 3);
        EXPECT(multiFailResult.cases[1].executedOperations == 3);
        EXPECT(multiFailResult.cases[0].firstDivergence.has_value());
        EXPECT(multiFailResult.cases[1].firstDivergence.has_value());
        if (multiFailResult.cases[0].firstDivergence)
            EXPECT(multiFailResult.cases[0].firstDivergence->field ==
                   "checkpoint[0].waveCount");
        if (multiFailResult.cases[1].firstDivergence)
            EXPECT(multiFailResult.cases[1].firstDivergence->field ==
                   "checkpoint[0].shellRoles[1]");
        EXPECT(multiFailResult.firstDivergence.has_value());
        if (multiFailResult.firstDivergence &&
            multiFailResult.cases[0].firstDivergence)
            EXPECT(sameDivergence(*multiFailResult.firstDivergence,
                                  *multiFailResult.cases[0].firstDivergence));
    }

    // A passing case before a failing case still exposes the later failure as
    // the batch's first divergence.
    Batch passingThenFailing;
    passingThenFailing.cases.push_back(good);
    passingThenFailing.cases.push_back(failing);
    const BatchResult passingThenFailingResult = runBatch(passingThenFailing);
    EXPECT(passingThenFailingResult.diagnostics.empty());
    EXPECT(!passingThenFailingResult.passed);
    EXPECT(passingThenFailingResult.executedCases == 2);
    EXPECT(passingThenFailingResult.cases.size() == 2);
    if (passingThenFailingResult.cases.size() == 2) {
        EXPECT(passingThenFailingResult.cases[0].passed);
        EXPECT(!passingThenFailingResult.cases[1].passed);
    }
    EXPECT(passingThenFailingResult.firstDivergence.has_value());
    if (passingThenFailingResult.firstDivergence)
        EXPECT(passingThenFailingResult.firstDivergence->caseId == "failing");

    // An assertion failure plus a separate input error rejects the entire batch
    // before any case executes; error precedence wins.
    Batch mixed;
    mixed.cases.push_back(good);
    Scenario invalid = simpleScenario("invalid", 1);
    invalid.initialAv = -1.0;
    mixed.cases.push_back(invalid);
    const BatchResult mixedResult = runBatch(mixed);
    EXPECT(!mixedResult.passed);
    EXPECT(mixedResult.executedCases == 0);
    EXPECT(mixedResult.executedOperations == 0);
    EXPECT(mixedResult.cases.empty());
    EXPECT_DIAGNOSTIC(mixedResult.diagnostics, "cases[1].initial.av", "invalid-av");
}

void checkLimitsAndOperationCounting()
{
    // 256 short cases are accepted in order; 257 are rejected before execution.
    Batch maxBatch;
    for (std::size_t index = 0; index < maxBatchCases; ++index) {
        Scenario scenario;
        scenario.caseId = "short-" + std::to_string(index);
        scenario.initialAv = 0.5;
        scenario.resolution = 2;
        scenario.operations = {
            Operation::fromCommand(Command::start()),
            Operation::fromCheckpoint(ExpectedObservation{
                std::nullopt, std::nullopt, RunPhase::Running, std::nullopt,
                std::nullopt, std::nullopt, std::nullopt, std::nullopt, std::nullopt,
                std::nullopt, std::nullopt, std::nullopt, std::nullopt}),
        };
        maxBatch.cases.push_back(std::move(scenario));
    }
    const BatchResult accepted = runBatch(maxBatch);
    EXPECT(accepted.diagnostics.empty());
    EXPECT(accepted.passed);
    EXPECT(accepted.executedCases == maxBatchCases);
    EXPECT(accepted.executedOperations == maxBatchCases * 2);
    EXPECT(accepted.cases.size() == maxBatchCases);
    for (std::size_t index = 0; index < accepted.cases.size(); ++index) {
        EXPECT(accepted.cases[index].caseId ==
               "short-" + std::to_string(index));
        EXPECT(accepted.cases[index].passed);
    }

    Batch tooMany = maxBatch;
    Scenario extra;
    extra.caseId = "short-256";
    extra.initialAv = 0.5;
    extra.resolution = 2;
    extra.operations = {Operation::fromCommand(Command::start())};
    tooMany.cases.push_back(std::move(extra));
    const BatchResult rejectedBatch = runBatch(tooMany);
    EXPECT(!rejectedBatch.passed);
    EXPECT(rejectedBatch.executedCases == 0);
    EXPECT(rejectedBatch.executedOperations == 0);
    EXPECT(rejectedBatch.cases.empty());
    EXPECT_DIAGNOSTIC(rejectedBatch.diagnostics, "cases", "too-many-cases");

    // 2,048 operations include a multi-frame advance and a multi-field
    // checkpoint, each counted once; 2,049 is rejected before execution.
    Scenario limitScenario;
    limitScenario.caseId = "explicit-limit";
    limitScenario.initialAv = 1.0;
    limitScenario.resolution = 2;
    limitScenario.operations.push_back(Operation::fromCommand(Command::start()));
    limitScenario.operations.push_back(Operation::fromCommand(Command::advance(600)));
    ExpectedObservation multiField;
    multiField.phase = RunPhase::Held;
    multiField.frame = 600;
    multiField.av = ContinuousExpectation{1.0, 1e-12};
    multiField.resolution = 2;
    multiField.alternating = false;
    multiField.sourcePhase = SourcePhase::Visible;
    multiField.sourceX = ContinuousExpectation{10.0, 1e-12};
    multiField.waveCount = 20;
    multiField.sourceRole = SourceRole::Chosen;
    limitScenario.operations.push_back(Operation::fromCheckpoint(multiField));
    ExpectedObservation heldPhase;
    heldPhase.phase = RunPhase::Held;
    while (limitScenario.operations.size() < maxCaseOperations)
        limitScenario.operations.push_back(Operation::fromCheckpoint(heldPhase));
    EXPECT(limitScenario.operations.size() == maxCaseOperations);
    const ScenarioResult exact = runScenario(limitScenario);
    EXPECT(exact.diagnostics.empty());
    EXPECT(exact.passed);
    EXPECT(exact.executedOperations == maxCaseOperations);
    EXPECT(exact.operations.size() == maxCaseOperations);
    EXPECT(exact.operations[2].checkpoint.has_value());
    EXPECT(exact.operations[2].checkpoint->passed);

    Batch exactBatch;
    exactBatch.cases.push_back(limitScenario);
    const BatchResult exactBatchResult = runBatch(exactBatch);
    EXPECT(exactBatchResult.diagnostics.empty());
    EXPECT(exactBatchResult.passed);
    EXPECT(exactBatchResult.executedCases == 1);
    EXPECT(exactBatchResult.executedOperations == maxCaseOperations);

    Scenario over = limitScenario;
    over.operations.push_back(Operation::fromCheckpoint(heldPhase));
    EXPECT(over.operations.size() == maxCaseOperations + 1);
    const ScenarioResult overResult = runScenario(over);
    EXPECT(!overResult.passed);
    EXPECT(overResult.executedOperations == 0);
    EXPECT(overResult.operations.empty());
    EXPECT_DIAGNOSTIC(overResult.diagnostics, "operations", "too-many-operations");

    // The operation limit short-circuits before per-operation validation.
    Scenario overInvalid = over;
    overInvalid.operations.back().kind = static_cast<OperationKind>(99);
    const ScenarioResult overInvalidResult = runScenario(overInvalid);
    EXPECT(!overInvalidResult.passed);
    EXPECT(overInvalidResult.executedOperations == 0);
    EXPECT(overInvalidResult.diagnostics.size() == 1);
    EXPECT_DIAGNOSTIC(overInvalidResult.diagnostics, "operations",
                      "too-many-operations");

    // Virtual mode mixes commands, virtual time samples and checkpoints; each
    // counts once and the exact limit is accepted.
    Scenario virtualLimit;
    virtualLimit.caseId = "virtual-limit";
    virtualLimit.drive = DriveMode::VirtualElapsed;
    virtualLimit.initialAv = 0.5;
    virtualLimit.resolution = 2;
    virtualLimit.operations.push_back(Operation::fromCommand(Command::start()));
    ExpectedObservation runningPhase;
    runningPhase.phase = RunPhase::Running;
    while (virtualLimit.operations.size() + 2 <= maxCaseOperations) {
        virtualLimit.operations.push_back(Operation::fromElapsed(0));
        virtualLimit.operations.push_back(Operation::fromCheckpoint(runningPhase));
    }
    while (virtualLimit.operations.size() < maxCaseOperations)
        virtualLimit.operations.push_back(Operation::fromElapsed(0));
    EXPECT(virtualLimit.operations.size() == maxCaseOperations);
    const ScenarioResult virtualExact = runScenario(virtualLimit);
    EXPECT(virtualExact.diagnostics.empty());
    EXPECT(virtualExact.passed);
    EXPECT(virtualExact.executedOperations == maxCaseOperations);

    Batch batchOver;
    batchOver.cases.push_back(limitScenario);
    batchOver.cases.push_back(over);
    const BatchResult batchOverResult = runBatch(batchOver);
    EXPECT(!batchOverResult.passed);
    EXPECT(batchOverResult.executedCases == 0);
    EXPECT(batchOverResult.executedOperations == 0);
    EXPECT(batchOverResult.cases.empty());
    EXPECT_DIAGNOSTIC(batchOverResult.diagnostics, "cases[1].operations",
                      "too-many-operations");
}

void checkTypedValidationEdges()
{
    Scenario invalidKind = simpleScenario("invalid-operation", 1);
    invalidKind.operations[0].kind = static_cast<OperationKind>(99);
    const ScenarioResult invalidKindResult = runScenario(invalidKind);
    EXPECT(!invalidKindResult.passed);
    EXPECT(invalidKindResult.executedOperations == 0);
    EXPECT(invalidKindResult.operations.empty());
    EXPECT_DIAGNOSTIC(invalidKindResult.diagnostics, "operations[0]",
                      "invalid-operation");

    Batch invalidKindBatch;
    invalidKindBatch.cases.push_back(invalidKind);
    const BatchResult invalidKindBatchResult = runBatch(invalidKindBatch);
    EXPECT(!invalidKindBatchResult.passed);
    EXPECT(invalidKindBatchResult.executedCases == 0);
    EXPECT(invalidKindBatchResult.executedOperations == 0);
    EXPECT_DIAGNOSTIC(invalidKindBatchResult.diagnostics,
                      "cases[0].operations[0]", "invalid-operation");

    Scenario invalidUtf8 = simpleScenario(std::string("bad\xff", 4), 1);
    const ScenarioResult invalidUtf8Result = runScenario(invalidUtf8);
    EXPECT(!invalidUtf8Result.passed);
    EXPECT(invalidUtf8Result.executedOperations == 0);
    EXPECT_DIAGNOSTIC(invalidUtf8Result.diagnostics, "caseId", "invalid-utf8");

    Batch invalidUtf8Batch;
    invalidUtf8Batch.cases.push_back(invalidUtf8);
    const BatchResult invalidUtf8BatchResult = runBatch(invalidUtf8Batch);
    EXPECT(!invalidUtf8BatchResult.passed);
    EXPECT(invalidUtf8BatchResult.executedCases == 0);
    EXPECT(invalidUtf8BatchResult.executedOperations == 0);
    EXPECT_DIAGNOSTIC(invalidUtf8BatchResult.diagnostics,
                      "cases[0].caseId", "invalid-utf8");

    Scenario hugeAv = simpleScenario("huge-av", 1);
    hugeAv.initialAv = 1e308;
    const ScenarioResult hugeAvResult = runScenario(hugeAv);
    EXPECT(!hugeAvResult.passed);
    EXPECT(hugeAvResult.executedOperations == 0);
    EXPECT(hugeAvResult.operations.empty());
    EXPECT_DIAGNOSTIC(hugeAvResult.diagnostics, "initial.av", "invalid-av");

    Batch hugeAvBatch;
    hugeAvBatch.cases.push_back(hugeAv);
    const BatchResult hugeAvBatchResult = runBatch(hugeAvBatch);
    EXPECT(!hugeAvBatchResult.passed);
    EXPECT(hugeAvBatchResult.executedCases == 0);
    EXPECT(hugeAvBatchResult.executedOperations == 0);
    EXPECT_DIAGNOSTIC(hugeAvBatchResult.diagnostics,
                      "cases[0].initial.av", "invalid-av");

    Scenario invalidWaveTolerance = simpleScenario("bad-wave-tolerance", 1);
    ExpectedObservation expectation;
    ExpectedWave wave;
    wave.radius = ContinuousExpectation{0.5, -1.0};
    expectation.waves = std::vector<ExpectedWave>({wave});
    invalidWaveTolerance.operations.push_back(
        Operation::fromCheckpoint(expectation));
    const ScenarioResult invalidWaveToleranceResult =
        runScenario(invalidWaveTolerance);
    EXPECT(!invalidWaveToleranceResult.passed);
    EXPECT(invalidWaveToleranceResult.executedOperations == 0);
    EXPECT_DIAGNOSTIC(invalidWaveToleranceResult.diagnostics,
                      "operations[3].checkpoint.expect.waves[0].radius.absoluteTolerance",
                      "invalid-tolerance");
}

void checkDriveModes()
{
    // Virtual Drop reproduces the independent reference trace without sleeping.
    Scenario virtualDrop;
    virtualDrop.caseId = "virtual-drop";
    virtualDrop.drive = DriveMode::VirtualElapsed;
    virtualDrop.frameHandling = FrameHandling::Drop;
    virtualDrop.initialAv = fixtures::referenceAv;
    virtualDrop.resolution = fixtures::referenceResolution;
    virtualDrop.alternating = fixtures::referenceAlternating;
    virtualDrop.complementaryDisplay = false;
    virtualDrop.operations = {
        Operation::fromCommand(Command::start()),
        Operation::fromElapsed(1'000'000'000),
    };
    ExpectedObservation frame60Expected =
        expectedFromState(fixtures::referenceTrace[1].state, true, false, true);
    frame60Expected.sourceRole = SourceRole::Paired;
    virtualDrop.operations.push_back(Operation::fromCheckpoint(frame60Expected));
    virtualDrop.operations.push_back(Operation::fromElapsed(1'016'666'667));
    ExpectedObservation frame61Expected =
        expectedFromState(fixtures::referenceTrace[2].state, true, false, true);
    frame61Expected.sourceRole = SourceRole::Paired;
    virtualDrop.operations.push_back(Operation::fromCheckpoint(frame61Expected));
    virtualDrop.operations.push_back(Operation::fromCommand(Command::pause()));
    virtualDrop.operations.push_back(Operation::fromCommand(Command::setAv(1.0)));
    virtualDrop.operations.push_back(Operation::fromCommand(Command::setResolution(5)));
    virtualDrop.operations.push_back(Operation::fromCommand(Command::resume()));
    virtualDrop.operations.push_back(Operation::fromElapsed(10'000'000'000));
    ExpectedObservation heldExpected =
        expectedFromState(fixtures::referenceTrace[7].state, true, false, true);
    heldExpected.sourceRole = SourceRole::Chosen;
    virtualDrop.operations.push_back(Operation::fromCheckpoint(heldExpected));

    const ScenarioResult dropResult = runScenario(virtualDrop);
    EXPECT(dropResult.diagnostics.empty());
    EXPECT(dropResult.passed);
    EXPECT(dropResult.drive == DriveMode::VirtualElapsed);
    EXPECT(dropResult.frameHandling == FrameHandling::Drop);
    EXPECT(dropResult.executedOperations == virtualDrop.operations.size());
    EXPECT(dropResult.operations[1].ordinal == 1);
    EXPECT(dropResult.operations[1].kind == OperationKind::ElapsedSample);
    EXPECT(dropResult.operations[1].framesAdvanced == 60);
    EXPECT(dropResult.operations[1].observation.frame == 60);
    EXPECT(dropResult.operations[3].framesAdvanced == 1);
    EXPECT(dropResult.operations[3].observation.frame == 61);
    EXPECT(dropResult.operations[9].framesAdvanced == 539);
    EXPECT(dropResult.operations[9].observation.phase == RunPhase::Held);
    EXPECT(dropResult.operations[9].observation.frame == 600);
    EXPECT(dropResult.operations[9].outcome == Outcome::Applied);
    expectObservationMatchesFixture(dropResult.operations[1].observation,
                                    fixtures::referenceTrace[1].state,
                                    "virtual-drop-frame60", __LINE__);
    expectObservationMatchesFixture(dropResult.operations[9].observation,
                                    fixtures::referenceTrace[7].state,
                                    "virtual-drop-held", __LINE__);
    EXPECT(dropResult.operations[1].observation.sourceRole ==
           toToolsSourceRole(fixtures::referenceTrace[1].sourceRole));
    EXPECT(dropResult.operations[9].observation.sourceRole ==
           toToolsSourceRole(fixtures::referenceTrace[7].sourceRole));
    EXPECT(dropResult.operations[1].observation.shellRoles ==
           formulaShellRoles(2, 60, true, false));
    EXPECT(dropResult.operations[9].observation.shellRoles ==
           formulaShellRoles(5, 600, true, false));

    // Virtual Slowdown advances one frame per due sample even after skipping
    // slots; early samples return zero due frames and still count as one op.
    Scenario slow;
    slow.caseId = "virtual-slowdown";
    slow.drive = DriveMode::VirtualElapsed;
    slow.frameHandling = FrameHandling::Slowdown;
    slow.initialAv = 0.5;
    slow.resolution = 2;
    slow.operations = {
        Operation::fromCommand(Command::start()),
        Operation::fromElapsed(16'666'666),
        Operation::fromElapsed(16'666'667),
    };
    ExpectedObservation frame1;
    frame1.phase = RunPhase::Running;
    frame1.frame = 1;
    frame1.waveCount = 1;
    slow.operations.push_back(Operation::fromCheckpoint(frame1));
    slow.operations.push_back(Operation::fromElapsed(1'000'000'000));
    ExpectedObservation frame2;
    frame2.phase = RunPhase::Running;
    frame2.frame = 2;
    frame2.waveCount = 1;
    slow.operations.push_back(Operation::fromCheckpoint(frame2));
    slow.operations.push_back(Operation::fromElapsed(10'000'000'000));
    ExpectedObservation frame3;
    frame3.phase = RunPhase::Running;
    frame3.frame = 3;
    frame3.waveCount = 1;
    slow.operations.push_back(Operation::fromCheckpoint(frame3));
    slow.operations.push_back(Operation::fromElapsed(10'000'000'000));

    const ScenarioResult slowResult = runScenario(slow);
    EXPECT(slowResult.diagnostics.empty());
    EXPECT(slowResult.passed);
    EXPECT(slowResult.drive == DriveMode::VirtualElapsed);
    EXPECT(slowResult.frameHandling == FrameHandling::Slowdown);
    EXPECT(slowResult.executedOperations == slow.operations.size());
    EXPECT(slowResult.operations[1].ordinal == 1);
    EXPECT(slowResult.operations[1].framesAdvanced == 0);
    EXPECT(slowResult.operations[1].outcome == Outcome::Unchanged);
    EXPECT(slowResult.operations[1].observation.frame == 0);
    EXPECT(slowResult.operations[2].framesAdvanced == 1);
    EXPECT(slowResult.operations[2].observation.frame == 1);
    EXPECT(slowResult.operations[4].framesAdvanced == 1);
    EXPECT(slowResult.operations[4].observation.frame == 2);
    EXPECT(slowResult.operations[6].framesAdvanced == 1);
    EXPECT(slowResult.operations[6].observation.frame == 3);
    EXPECT(slowResult.operations[8].framesAdvanced == 0);
    EXPECT(slowResult.operations[8].observation.frame == 3);

    // Invalid mode/operation combinations are rejected before execution.
    Scenario explicitWithElapsed = simpleScenario("explicit-elapsed", 1);
    explicitWithElapsed.operations.push_back(Operation::fromElapsed(1'000'000));
    const ScenarioResult explicitElapsedResult = runScenario(explicitWithElapsed);
    EXPECT(!explicitElapsedResult.passed);
    EXPECT(explicitElapsedResult.executedOperations == 0);
    EXPECT_DIAGNOSTIC(explicitElapsedResult.diagnostics, "elapsedNanoseconds",
                      "invalid-drive");

    Scenario virtualWithAdvance = virtualDrop;
    virtualWithAdvance.caseId = "virtual-advance";
    virtualWithAdvance.operations.push_back(
        Operation::fromCommand(Command::advance(1)));
    const ScenarioResult virtualAdvanceResult = runScenario(virtualWithAdvance);
    EXPECT(!virtualAdvanceResult.passed);
    EXPECT(virtualAdvanceResult.executedOperations == 0);
    EXPECT_DIAGNOSTIC(virtualAdvanceResult.diagnostics, "operations[11].command",
                      "invalid-drive");

    Scenario invalidDrive = simpleScenario("invalid-drive", 1);
    invalidDrive.drive = static_cast<DriveMode>(99);
    const ScenarioResult invalidDriveResult = runScenario(invalidDrive);
    EXPECT(!invalidDriveResult.passed);
    EXPECT_DIAGNOSTIC(invalidDriveResult.diagnostics, "drive", "invalid-drive");

    Scenario invalidHandling = simpleScenario("invalid-handling", 1);
    invalidHandling.frameHandling = static_cast<FrameHandling>(99);
    const ScenarioResult invalidHandlingResult = runScenario(invalidHandling);
    EXPECT(!invalidHandlingResult.passed);
    EXPECT_DIAGNOSTIC(invalidHandlingResult.diagnostics, "frameHandling",
                      "invalid-frame-handling");

    Scenario negativeElapsed;
    negativeElapsed.caseId = "negative-elapsed";
    negativeElapsed.drive = DriveMode::VirtualElapsed;
    negativeElapsed.initialAv = 0.5;
    negativeElapsed.resolution = 2;
    negativeElapsed.operations = {Operation::fromElapsed(-1)};
    const ScenarioResult negativeElapsedResult = runScenario(negativeElapsed);
    EXPECT(!negativeElapsedResult.passed);
    EXPECT_DIAGNOSTIC(negativeElapsedResult.diagnostics, "elapsedNanoseconds",
                      "invalid-elapsed");
}

void checkVirtualPhaseGatingAndRestart()
{
    Scenario gating;
    gating.caseId = "virtual-gating";
    gating.drive = DriveMode::VirtualElapsed;
    gating.frameHandling = FrameHandling::Drop;
    gating.initialAv = 0.5;
    gating.resolution = 2;
    gating.alternating = true;
    gating.operations = {
        Operation::fromElapsed(1'000'000'000), // before Start/while Stopped
        Operation::fromCommand(Command::start()),
        Operation::fromElapsed(1'000'000'000), // slot 60 -> frame 60
        Operation::fromCommand(Command::pause()),
        Operation::fromElapsed(10'000'000'000), // while Paused: no advance
        Operation::fromCommand(Command::resume()),
        Operation::fromElapsed(10'000'000'000), // slot 600 -> Held/600
        Operation::fromCommand(Command::stop()),
        Operation::fromElapsed(1'000'000'000), // after Stop: no advance
    };
    const ScenarioResult gatingResult = runScenario(gating);
    EXPECT(gatingResult.diagnostics.empty());
    EXPECT(gatingResult.passed);
    EXPECT(gatingResult.executedOperations == gating.operations.size());
    EXPECT(gatingResult.operations.size() == gating.operations.size());

    const OperationResult &beforeStart = gatingResult.operations[0];
    EXPECT(beforeStart.kind == OperationKind::ElapsedSample);
    EXPECT(beforeStart.outcome == Outcome::Unchanged);
    EXPECT(beforeStart.framesAdvanced == 0);
    EXPECT(beforeStart.observation.phase == RunPhase::Stopped);
    EXPECT(beforeStart.observation.frame == 0);
    EXPECT(beforeStart.observation.runId == 0);
    EXPECT(beforeStart.observation.revision == 0);
    EXPECT(sameObservation(beforeStart.observation, gatingResult.initial));

    const OperationResult &firstRun = gatingResult.operations[2];
    EXPECT(firstRun.outcome == Outcome::Applied);
    EXPECT(firstRun.framesAdvanced == 60);
    EXPECT(firstRun.observation.frame == 60);
    expectObservationMatchesFixture(firstRun.observation,
                                    fixtures::referenceTrace[1].state,
                                    "gated-frame60", __LINE__);

    const OperationResult &paused = gatingResult.operations[3];
    const OperationResult &whilePaused = gatingResult.operations[4];
    EXPECT(paused.observation.phase == RunPhase::Paused);
    EXPECT(whilePaused.outcome == Outcome::Unchanged);
    EXPECT(whilePaused.framesAdvanced == 0);
    EXPECT(sameObservation(whilePaused.observation, paused.observation));

    const OperationResult &resumed = gatingResult.operations[6];
    EXPECT(resumed.outcome == Outcome::Applied);
    EXPECT(resumed.framesAdvanced == 540);
    EXPECT(resumed.observation.phase == RunPhase::Held);
    EXPECT(resumed.observation.frame == 600);
    EXPECT(resumed.observation.runId == 1);
    EXPECT(resumed.observation.revision == 5);
    EXPECT_NEAR(resumed.observation.sourceX, 5.0, 1e-12);

    const OperationResult &stopped = gatingResult.operations[7];
    const OperationResult &afterStop = gatingResult.operations[8];
    EXPECT(stopped.outcome == Outcome::Applied);
    EXPECT(stopped.observation.phase == RunPhase::Stopped);
    EXPECT(stopped.observation.frame == 0);
    EXPECT(afterStop.outcome == Outcome::Unchanged);
    EXPECT(afterStop.framesAdvanced == 0);
    EXPECT(sameObservation(afterStop.observation, stopped.observation));

    // Stop followed by Start must replace the old schedule slot state.
    Scenario restart;
    restart.caseId = "virtual-restart";
    restart.drive = DriveMode::VirtualElapsed;
    restart.frameHandling = FrameHandling::Drop;
    restart.initialAv = 0.5;
    restart.resolution = 2;
    restart.operations = {
        Operation::fromCommand(Command::start()),
        Operation::fromElapsed(10'000'000'000), // slot 600 -> Held/600
        Operation::fromCommand(Command::stop()),
        Operation::fromCommand(Command::start()),
        Operation::fromElapsed(1'000'000'000), // fresh slot 1..60 -> frame 60
    };
    const ScenarioResult restartResult = runScenario(restart);
    EXPECT(restartResult.diagnostics.empty());
    EXPECT(restartResult.passed);
    EXPECT(restartResult.operations[1].framesAdvanced == 600);
    EXPECT(restartResult.operations[1].observation.phase == RunPhase::Held);
    EXPECT(restartResult.operations[1].observation.frame == 600);
    EXPECT(restartResult.operations[2].observation.phase == RunPhase::Stopped);
    EXPECT(restartResult.operations[2].observation.frame == 0);
    EXPECT(restartResult.operations[3].outcome == Outcome::Applied);
    EXPECT(restartResult.operations[3].observation.phase == RunPhase::Running);
    EXPECT(restartResult.operations[3].observation.frame == 0);
    EXPECT(restartResult.operations[3].observation.runId == 2);
    EXPECT(restartResult.operations[4].outcome == Outcome::Applied);
    EXPECT(restartResult.operations[4].framesAdvanced == 60);
    EXPECT(restartResult.operations[4].observation.frame == 60);
    EXPECT(restartResult.operations[4].observation.runId == 2);
}

const char *validReferenceDocument()
{
    return R"JSON({
  "formatVersion": 1,
  "cases": [
    {
      "caseId": "decoded-explicit",
      "drive": "explicit",
      "frameHandling": "drop",
      "initial": {"av": 0.5, "resolution": 2, "alternating": true, "complementaryDisplay": false},
      "operations": [
        {"command": "start"},
        {"command": "advance 60"},
        {"checkpoint": {"expect": {
          "runId": 1,
          "revision": 2,
          "phase": "running",
          "frame": 60,
          "av": {"value": 0.5, "absoluteTolerance": 1e-12},
          "resolution": 2,
          "alternating": true,
          "sourcePhase": "complementary",
          "sourceX": {"value": 0.5, "tolerance": 1e-6},
          "waveCount": 2,
          "waves": [
            {"emission": 0, "centerX": {"value": 0.0, "absoluteTolerance": 1e-12}, "radius": {"value": 1.0, "absoluteTolerance": 1e-12}, "resolution": 2, "emissionTime": {"value": 0.0, "absoluteTolerance": 1e-12}},
            {"emission": 1, "centerX": {"value": 0.25, "absoluteTolerance": 1e-12}, "radius": {"value": 0.5, "absoluteTolerance": 1e-12}, "resolution": 2, "emissionTime": {"value": 0.5, "absoluteTolerance": 1e-12}}
          ],
          "sourceRole": "paired",
          "shellRoles": ["chosen", "chosen"]
        }}}
      ]
    },
    {
      "caseId": "decoded-virtual",
      "drive": "virtual-elapsed",
      "frameHandling": "slowdown",
      "initial": {"av": 0.5, "resolution": 2, "alternating": false, "complementaryDisplay": false},
      "operations": [
        {"command": "start"},
        {"elapsedNanoseconds": 16666667}
      ]
    }
  ]
})JSON";
}

void testDecodeRejects(const std::string &json, const std::string &fieldPart,
                       const std::string &code, int line)
{
    const ScenarioDocumentResult decoded = decodeScenarioBatch(json);
    if (!decoded.diagnostics.empty() &&
        hasDiagnostic(decoded.diagnostics, fieldPart, code)) {
        EXPECT(decoded.batch.cases.empty());
        return;
    }
    ++failures;
    std::cerr << "replay-test.cpp:" << line << ": decode expected rejection field~"
              << fieldPart << " code=" << code << " (got "
              << decoded.diagnostics.size() << " diagnostics)\n";
    for (const Diagnostic &diagnostic : decoded.diagnostics)
        std::cerr << "  " << diagnostic.field << ": " << diagnostic.code << '\n';
}

#define EXPECT_DECODE_REJECTS(json, fieldPart, code) \
    testDecodeRejects((json), (fieldPart), (code), __LINE__)

void checkScenarioDocumentDecoder()
{
    const ScenarioDocumentResult decoded = decodeScenarioBatch(validReferenceDocument());
    EXPECT(decoded.diagnostics.empty());
    EXPECT(decoded.batch.cases.size() == 2);
    if (decoded.batch.cases.size() == 2) {
        const Scenario &first = decoded.batch.cases[0];
        EXPECT(first.caseId == "decoded-explicit");
        EXPECT(first.drive == DriveMode::Explicit);
        EXPECT(first.frameHandling == FrameHandling::Drop);
        EXPECT(first.initialAv == 0.5);
        EXPECT(first.resolution == 2);
        EXPECT(first.alternating);
        EXPECT(!first.complementaryDisplay);
        EXPECT(first.operations.size() == 3);
        EXPECT(first.operations[0].kind == OperationKind::Command);
        EXPECT(first.operations[0].command.kind == CommandKind::Start);
        EXPECT(first.operations[1].command.kind == CommandKind::Advance);
        EXPECT(first.operations[1].command.frames == 60);
        const Operation &checkpoint = first.operations[2];
        EXPECT(checkpoint.kind == OperationKind::Checkpoint);
        EXPECT(checkpoint.expectation.runId.has_value() &&
               *checkpoint.expectation.runId == 1);
        EXPECT(checkpoint.expectation.revision.has_value() &&
               *checkpoint.expectation.revision == 2);
        EXPECT(checkpoint.expectation.phase.has_value() &&
               *checkpoint.expectation.phase == RunPhase::Running);
        EXPECT(checkpoint.expectation.frame.has_value() &&
               *checkpoint.expectation.frame == 60);
        EXPECT(checkpoint.expectation.av.has_value());
        if (checkpoint.expectation.av) {
            EXPECT(checkpoint.expectation.av->value == 0.5);
            EXPECT(checkpoint.expectation.av->absoluteTolerance == 1e-12);
        }
        EXPECT(checkpoint.expectation.sourceX.has_value());
        if (checkpoint.expectation.sourceX) {
            EXPECT(checkpoint.expectation.sourceX->value == 0.5);
            EXPECT(checkpoint.expectation.sourceX->absoluteTolerance == 1e-6);
        }
        EXPECT(checkpoint.expectation.waveCount.has_value() &&
               *checkpoint.expectation.waveCount == 2);
        EXPECT(checkpoint.expectation.waves.has_value() &&
               checkpoint.expectation.waves->size() == 2);
        if (checkpoint.expectation.waves &&
            checkpoint.expectation.waves->size() == 2) {
            const ExpectedWave &wave = (*checkpoint.expectation.waves)[1];
            EXPECT(wave.emission.has_value() && *wave.emission == 1);
            EXPECT(wave.centerX.has_value() &&
                   wave.centerX->value == 0.25);
            EXPECT(wave.radius.has_value() && wave.radius->value == 0.5);
            EXPECT(wave.resolution.has_value() && *wave.resolution == 2);
            EXPECT(wave.emissionTime.has_value() &&
                   wave.emissionTime->value == 0.5);
        }
        EXPECT(checkpoint.expectation.sourceRole.has_value() &&
               *checkpoint.expectation.sourceRole == SourceRole::Paired);
        EXPECT(checkpoint.expectation.shellRoles.has_value() &&
               *checkpoint.expectation.shellRoles ==
                   std::vector<ShellRole>({ShellRole::Chosen, ShellRole::Chosen}));

        const Scenario &second = decoded.batch.cases[1];
        EXPECT(second.caseId == "decoded-virtual");
        EXPECT(second.drive == DriveMode::VirtualElapsed);
        EXPECT(second.frameHandling == FrameHandling::Slowdown);
        EXPECT(second.operations.size() == 2);
        EXPECT(second.operations[1].kind == OperationKind::ElapsedSample);
        EXPECT(second.operations[1].elapsedNanoseconds == 16666667);
    }
    const BatchResult run = runBatch(decoded.batch);
    EXPECT(run.diagnostics.empty());
    EXPECT(run.passed);
    EXPECT(run.executedCases == 2);

    // Omitting frameHandling defaults to Drop and still drives virtual time.
    const ScenarioDocumentResult defaultHandling = decodeScenarioBatch(
        R"({"formatVersion":1,"cases":[{"caseId":"default-drop","drive":"virtual-elapsed","initial":{"av":0.5,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[{"command":"start"},{"elapsedNanoseconds":1000000000}]}]})");
    EXPECT(defaultHandling.diagnostics.empty());
    EXPECT(defaultHandling.batch.cases.size() == 1);
    if (defaultHandling.batch.cases.size() == 1) {
        EXPECT(defaultHandling.batch.cases[0].frameHandling == FrameHandling::Drop);
        const BatchResult defaultRun = runBatch(defaultHandling.batch);
        EXPECT(defaultRun.diagnostics.empty());
        EXPECT(defaultRun.passed);
        if (defaultRun.cases.size() == 1 &&
            defaultRun.cases[0].operations.size() == 2) {
            EXPECT(defaultRun.cases[0].operations[1].framesAdvanced == 60);
            EXPECT(defaultRun.cases[0].operations[1].observation.frame == 60);
        } else {
            EXPECT(false);
        }
    }

    // complementaryDisplay:true reaches the runner and classifies paired roles.
    const ScenarioDocumentResult displayOn = decodeScenarioBatch(
        R"({"formatVersion":1,"cases":[{"caseId":"display-on","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":true},"operations":[{"command":"start"},{"command":"advance 61"},{"checkpoint":{"expect":{"phase":"running","frame":61,"sourcePhase":"complementary","sourceRole":"paired","waveCount":3,"shellRoles":["chosen","chosen","paired"]}}}]}]})");
    EXPECT(displayOn.diagnostics.empty());
    EXPECT(displayOn.batch.cases.size() == 1);
    if (displayOn.batch.cases.size() == 1) {
        EXPECT(displayOn.batch.cases[0].complementaryDisplay);
        const BatchResult displayRun = runBatch(displayOn.batch);
        EXPECT(displayRun.diagnostics.empty());
        EXPECT(displayRun.passed);
        EXPECT(displayRun.cases.size() == 1);
        if (displayRun.cases.size() == 1)
            EXPECT(displayRun.cases[0].passed);
    }

    // Escaped UTF-8 and surrogate pairs decode to valid UTF-8 case IDs.
    const ScenarioDocumentResult unicode = decodeScenarioBatch(
        R"({"formatVersion":1,"cases":[{"caseId":"caf\u00e9-\ud83d\ude00","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[]}]})");
    EXPECT(unicode.diagnostics.empty());
    EXPECT(unicode.batch.cases.size() == 1);
    if (!unicode.batch.cases.empty())
        EXPECT(unicode.batch.cases[0].caseId == "caf\xc3\xa9-\xf0\x9f\x98\x80");

    // Strict malformed JSON and schema checks.
    EXPECT_DECODE_REJECTS("{", "document", "invalid-json");
    EXPECT_DECODE_REJECTS("{\"formatVersion\":1,\"cases\":[]", "document",
                          "invalid-json");
    EXPECT_DECODE_REJECTS("{\"formatVersion\":1,\"cases\":[]} trailing",
                          "document", "invalid-json");
    EXPECT_DECODE_REJECTS("{\"formatVersion\":01,\"cases\":[]}", "document",
                          "invalid-json");
    EXPECT_DECODE_REJECTS("{\"formatVersion\":1,\"cases\":[],}", "document",
                          "invalid-json");
    EXPECT_DECODE_REJECTS("[]", "document", "invalid-type");
    EXPECT_DECODE_REJECTS("{\"formatVersion\":1}", "cases", "missing-field");
    EXPECT_DECODE_REJECTS("{\"cases\":[]}", "formatVersion", "missing-field");
    EXPECT_DECODE_REJECTS("{\"formatVersion\":1,\"cases\":[],\"extra\":1}",
                          "extra", "unknown-key");
    EXPECT_DECODE_REJECTS(
        "{\"formatVersion\":1,\"formatVersion\":1,\"cases\":[]}",
        "formatVersion", "duplicate-key");
    EXPECT_DECODE_REJECTS("{\"formatVersion\":2,\"cases\":[]}",
                          "formatVersion", "unsupported-version");
    EXPECT_DECODE_REJECTS("{\"formatVersion\":\"1\",\"cases\":[]}",
                          "formatVersion", "invalid-type");
    EXPECT_DECODE_REJECTS("{\"formatVersion\":1,\"cases\":{}}", "cases",
                          "invalid-type");

    const std::string prefix =
        "{\"formatVersion\":1,\"cases\":[{\"caseId\":\"c\",\"drive\":\"explicit\","
        "\"initial\":{\"av\":0.5,\"resolution\":2,\"alternating\":false,"
        "\"complementaryDisplay\":false},\"operations\":[";
    const std::string suffix = "]}]}";
    EXPECT_DECODE_REJECTS(
        R"({"formatVersion":1,"cases":[{"caseId":"c","drive":"warp","initial":{"av":0.5,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[]}]})",
        "cases[0].drive", "invalid-drive");
    EXPECT_DECODE_REJECTS(
        R"({"formatVersion":1,"cases":[{"caseId":"c","drive":"explicit","frameHandling":"warp","initial":{"av":0.5,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[]}]})",
        "cases[0].frameHandling", "invalid-frame-handling");
    EXPECT_DECODE_REJECTS(
        R"({"formatVersion":1,"cases":[{"caseId":"c","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":false,"complementaryDisplay":false,"extra":1},"operations":[]}]})",
        "cases[0].initial.extra", "unknown-key");
    EXPECT_DECODE_REJECTS(
        R"({"formatVersion":1,"cases":[{"caseId":"c","drive":"explicit","initial":{"av":1e999,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[]}]})",
        "cases[0].initial.av", "non-finite");
    EXPECT_DECODE_REJECTS(
        R"({"formatVersion":1,"cases":[{"caseId":"c","drive":"explicit","initial":{"av":-1,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[]}]})",
        "cases[0].initial.av", "invalid-av");
    EXPECT_DECODE_REJECTS(
        R"({"formatVersion":1,"cases":[{"caseId":"c","drive":"explicit","initial":{"av":0.5,"resolution":3,"alternating":false,"complementaryDisplay":false},"operations":[]}]})",
        "cases[0].initial.resolution", "invalid-resolution");
    EXPECT_DECODE_REJECTS(
        R"({"formatVersion":1,"cases":[{"caseId":"bad)"
        "\xff"
        R"(","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[]}]})",
        "cases[0].caseId", "invalid-utf8");
    EXPECT_DECODE_REJECTS(
        prefix + R"({"frobnicate":"start"})" + suffix,
        "cases[0].operations[0].frobnicate", "unknown-key");
    EXPECT_DECODE_REJECTS(prefix + "{}" + suffix,
                          "cases[0].operations[0]", "invalid-operation");
    EXPECT_DECODE_REJECTS(
        prefix + R"({"command":"start","elapsedNanoseconds":1})" + suffix,
        "cases[0].operations[0]", "invalid-operation");
    EXPECT_DECODE_REJECTS(prefix + R"({"command":"frobnicate"})" + suffix,
                          "cases[0].operations[0]", "invalid-command");
    EXPECT_DECODE_REJECTS(prefix + R"({"command":"advance nope"})" + suffix,
                          "cases[0].operations[0].frames", "invalid-count");
    EXPECT_DECODE_REJECTS(prefix + R"({"command":"set-av 1e999"})" + suffix,
                          "cases[0].operations[0].value", "invalid-av");
    EXPECT_DECODE_REJECTS(prefix + R"({"elapsedNanoseconds":-5})" + suffix,
                          "cases[0].operations[0].elapsedNanoseconds",
                          "invalid-elapsed");
    EXPECT_DECODE_REJECTS(prefix + R"({"elapsedNanoseconds":5})" + suffix,
                          "cases[0].operations[0].elapsedNanoseconds",
                          "invalid-drive");
    EXPECT_DECODE_REJECTS(
        prefix + R"({"command":"set-av -1"})" + suffix,
        "cases[0].operations[0].value", "invalid-av");
    EXPECT_DECODE_REJECTS(
        prefix +
            R"({"checkpoint":{"expect":{"phase":"warp"}}})" + suffix,
        "cases[0].operations[0].checkpoint.expect.phase", "invalid-phase");
    EXPECT_DECODE_REJECTS(
        prefix +
            R"({"checkpoint":{"expect":{"sourcePhase":"warp"}}})" + suffix,
        "cases[0].operations[0].checkpoint.expect.sourcePhase",
        "invalid-source-phase");
    EXPECT_DECODE_REJECTS(
        prefix +
            R"({"checkpoint":{"expect":{"sourceRole":"warp"}}})" + suffix,
        "cases[0].operations[0].checkpoint.expect.sourceRole",
        "invalid-source-role");
    EXPECT_DECODE_REJECTS(
        prefix +
            R"({"checkpoint":{"expect":{"shellRoles":["chosen","warp"]}}})" +
            suffix,
        "cases[0].operations[0].checkpoint.expect.shellRoles[1]",
        "invalid-shell-role");
    EXPECT_DECODE_REJECTS(
        prefix + R"({"checkpoint":{"expect":{"extra":1}}})" + suffix,
        "cases[0].operations[0].checkpoint.expect.extra", "unknown-key");
    EXPECT_DECODE_REJECTS(
        prefix +
            R"({"checkpoint":{"expect":{"av":{"value":0.5,"absoluteTolerance":-1}}}})" +
            suffix,
        "cases[0].operations[0].checkpoint.expect.av.absoluteTolerance",
        "invalid-tolerance");
    EXPECT_DECODE_REJECTS(
        prefix +
            R"({"checkpoint":{"expect":{"waves":[{"radius":{"value":0.5,"absoluteTolerance":-1}}]}}})" +
            suffix,
        "cases[0].operations[0].checkpoint.expect.waves[0].radius.absoluteTolerance",
        "invalid-tolerance");
    EXPECT_DECODE_REJECTS(
        R"({"formatVersion":1,"cases":[{"caseId":"c","drive":"explicit","initial":{"av":1e308,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[]}]})",
        "cases[0].initial.av", "invalid-av");
    EXPECT_DECODE_REJECTS(prefix + R"({"command":""})" + suffix,
                          "cases[0].operations[0]", "invalid-command");
    EXPECT_DECODE_REJECTS(prefix + R"({"command":"start extra"})" + suffix,
                          "cases[0].operations[0]", "invalid-command");
    EXPECT_DECODE_REJECTS(prefix + R"({"command":"set-av"})" + suffix,
                          "cases[0].operations[0]", "invalid-command");
    EXPECT_DECODE_REJECTS(prefix + R"({"command":"advance 60 extra"})" + suffix,
                          "cases[0].operations[0]", "invalid-command");
    EXPECT_DECODE_REJECTS(
        prefix +
            R"({"checkpoint":{"expect":{"av":{"value":0.5}}}})" + suffix,
        "cases[0].operations[0].checkpoint.expect.av.absoluteTolerance",
        "missing-field");
    EXPECT_DECODE_REJECTS(
        prefix +
            R"({"checkpoint":{"expect":{"av":{"value":0.5,"tolerance":1,"absoluteTolerance":1}}}})" +
            suffix,
        "cases[0].operations[0].checkpoint.expect.av.tolerance",
        "duplicate-field");
    EXPECT_DECODE_REJECTS(
        prefix +
            R"({"checkpoint":{"expect":{"waves":[{"radius":{"value":1e999,"absoluteTolerance":0.1}}]}}})" +
            suffix,
        "cases[0].operations[0].checkpoint.expect.waves[0].radius.value",
        "non-finite");
    EXPECT_DECODE_REJECTS(
        prefix + R"({"checkpoint":{}})" + suffix,
        "cases[0].operations[0].checkpoint.expect", "missing-field");

    // Explicit mode rejects elapsed samples; virtual mode rejects advances.
    EXPECT_DECODE_REJECTS(
        prefix + R"({"elapsedNanoseconds":1})" + suffix,
        "cases[0].operations[0].elapsedNanoseconds", "invalid-drive");
    EXPECT_DECODE_REJECTS(
        R"({"formatVersion":1,"cases":[{"caseId":"c","drive":"virtual-elapsed","initial":{"av":0.5,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[{"command":"advance 1"}]}]})",
        "cases[0].operations[0].command", "invalid-drive");

    // Limits reject in the decoder too.
    std::string tooManyCases =
        "{\"formatVersion\":1,\"cases\":[";
    for (std::size_t index = 0; index < maxBatchCases + 1; ++index) {
        if (index)
            tooManyCases.push_back(',');
        tooManyCases +=
            "{\"caseId\":\"c" + std::to_string(index) +
            "\",\"drive\":\"explicit\",\"initial\":{\"av\":0.5,"
            "\"resolution\":2,\"alternating\":false,"
            "\"complementaryDisplay\":false},\"operations\":[]}";
    }
    tooManyCases += "]}";
    EXPECT_DECODE_REJECTS(tooManyCases, "cases", "too-many-cases");

    std::string tooManyOperations = prefix + "{\"command\":\"start\"}";
    for (std::size_t index = 0; index < maxCaseOperations; ++index) {
        tooManyOperations +=
            ",{\"checkpoint\":{\"expect\":{\"phase\":\"running\"}}}";
    }
    tooManyOperations += suffix;
    EXPECT_DECODE_REJECTS(tooManyOperations, "cases[0].operations",
                          "too-many-operations");

    // The stop command string decodes and runs to Stopped.
    const ScenarioDocumentResult stopDecoded = decodeScenarioBatch(
        R"({"formatVersion":1,"cases":[{"caseId":"stop","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[{"command":"start"},{"command":"stop"}]}]})");
    EXPECT(stopDecoded.diagnostics.empty());
    EXPECT(stopDecoded.batch.cases.size() == 1);
    if (stopDecoded.batch.cases.size() == 1) {
        const Scenario &stopScenario = stopDecoded.batch.cases[0];
        EXPECT(stopScenario.operations.size() == 2);
        if (stopScenario.operations.size() == 2) {
            EXPECT(stopScenario.operations[1].kind == OperationKind::Command);
            EXPECT(stopScenario.operations[1].command.kind == CommandKind::Stop);
        }
        const BatchResult stopRun = runBatch(stopDecoded.batch);
        EXPECT(stopRun.diagnostics.empty());
        EXPECT(stopRun.passed);
        EXPECT(stopRun.cases.size() == 1);
        if (stopRun.cases.size() == 1 &&
            stopRun.cases[0].operations.size() == 2) {
            const OperationResult &stopped = stopRun.cases[0].operations[1];
            EXPECT(stopped.command == "stop");
            EXPECT(stopped.outcome == Outcome::Applied);
            EXPECT(stopped.observation.phase == RunPhase::Stopped);
            EXPECT(stopped.observation.frame == 0);
        }
    }

    // Nesting depth, oversize case arrays and oversize operation arrays are
    // rejected early without decoding oversized elements.
    EXPECT_DECODE_REJECTS(std::string(65, '[') + std::string(65, ']'),
                          "", "invalid-json");
    const ScenarioDocumentResult depth64 =
        decodeScenarioBatch(std::string(64, '[') + std::string(64, ']'));
    EXPECT(depth64.batch.cases.empty());
    EXPECT(depth64.diagnostics.size() == 1);
    if (depth64.diagnostics.size() == 1) {
        EXPECT(depth64.diagnostics[0].field == "document");
        EXPECT(depth64.diagnostics[0].code == "invalid-type");
    }
    std::string deepObject;
    for (int depth = 0; depth < 65; ++depth)
        deepObject += "{\"a\":";
    deepObject += "0";
    deepObject += std::string(65, '}');
    EXPECT_DECODE_REJECTS(deepObject, "", "invalid-json");

    std::string invalidOversizeCases = "{\"formatVersion\":1,\"cases\":[";
    for (std::size_t index = 0; index < maxBatchCases + 1; ++index) {
        if (index)
            invalidOversizeCases.push_back(',');
        invalidOversizeCases += "{\"unexpected\":true}";
    }
    invalidOversizeCases += "]}";
    const ScenarioDocumentResult oversizeCasesResult =
        decodeScenarioBatch(invalidOversizeCases);
    EXPECT(oversizeCasesResult.batch.cases.empty());
    EXPECT(oversizeCasesResult.diagnostics.size() == 1);
    EXPECT_DIAGNOSTIC(oversizeCasesResult.diagnostics, "cases", "too-many-cases");

    std::string invalidOversizeOperations = prefix;
    for (std::size_t index = 0; index < maxCaseOperations + 1; ++index) {
        if (index)
            invalidOversizeOperations.push_back(',');
        invalidOversizeOperations += "{}";
    }
    invalidOversizeOperations += suffix;
    const ScenarioDocumentResult oversizeOperationsResult =
        decodeScenarioBatch(invalidOversizeOperations);
    EXPECT(oversizeOperationsResult.batch.cases.empty());
    EXPECT(oversizeOperationsResult.diagnostics.size() == 1);
    EXPECT_DIAGNOSTIC(oversizeOperationsResult.diagnostics, "cases[0].operations",
                      "too-many-operations");

    // Native JSON tokens from the standard library are not part of the format.
    EXPECT_DECODE_REJECTS(
        R"({"formatVersion":1,"cases":[{"caseId":"c","drive":"explicit","initial":{"av":NaN,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[]}]})",
        "cases[0].initial.av", "invalid-json");
}

} // namespace

int main()
{
    checkReferenceTraceAndDeterminism();
    checkOperationMetadata();
    checkEndpointMatrix();
    checkCompareAndFirstDivergence();
    checkComparisonFieldTable();
    checkWrongExpectationsAndPathOrdering();
    checkFreshBatchIsolationAndContinuation();
    checkLimitsAndOperationCounting();
    checkTypedValidationEdges();
    checkDriveModes();
    checkVirtualPhaseGatingAndRestart();
    checkScenarioDocumentDecoder();

    if (failures != 0) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "replay-test: all checks passed\n";
    return 0;
}
