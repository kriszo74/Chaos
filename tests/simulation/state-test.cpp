// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/parameters.h"
#include "chaos/simulation/simulation.h"
#include "fixtures.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace {

using chaos::simulation::ApplyResult;
using chaos::simulation::BooleanDomain;
using chaos::simulation::Command;
using chaos::simulation::FiniteIntegerSet;
using chaos::simulation::FiniteRealSet;
using chaos::simulation::FiniteStringSet;
using chaos::simulation::Frame;
using chaos::simulation::NonNegativeFiniteReal;
using chaos::simulation::Outcome;
using chaos::simulation::ParameterDefinition;
using chaos::simulation::ParameterDomain;
using chaos::simulation::ParameterScope;
using chaos::simulation::ParameterType;
using chaos::simulation::ParameterValue;
using chaos::simulation::RunPhase;
using chaos::simulation::Simulation;
using chaos::simulation::SimulationConfig;
using chaos::simulation::SimulationDiagnostic;
using chaos::simulation::Snapshot;
using chaos::simulation::SourcePhase;
using chaos::simulation::SourceRole;
using chaos::simulation::ShellRole;
using chaos::simulation::WaveGeometry;

namespace fixtures = chaos::simulation::fixtures;

constexpr double tolerance = 1e-9;

int failures = 0;

void expect(bool condition, const char *expression, int line)
{
    if (condition)
        return;
    ++failures;
    std::cerr << "state-test.cpp:" << line << ": check failed: " << expression << '\n';
}

#define EXPECT(condition) expect((condition), #condition, __LINE__)

bool near(double actual, double expected)
{
    return std::abs(actual - expected) <= tolerance;
}

bool sameText(const std::string &actual, std::string_view expected)
{
    return std::string_view(actual) == expected;
}

Outcome toOutcome(fixtures::FixtureOutcome outcome)
{
    switch (outcome) {
    case fixtures::FixtureOutcome::Applied:
        return Outcome::Applied;
    case fixtures::FixtureOutcome::Unchanged:
        return Outcome::Unchanged;
    case fixtures::FixtureOutcome::Rejected:
        break;
    }
    return Outcome::Rejected;
}

SourceRole toSourceRole(fixtures::FixtureSourceRole role)
{
    return role == fixtures::FixtureSourceRole::Chosen ? SourceRole::Chosen
                                                       : SourceRole::Paired;
}

struct ExpectedState
{
    std::uint64_t runId = 0;
    std::uint64_t revision = 0;
    RunPhase phase = RunPhase::Stopped;
    Frame frame = 0;
    double av = 0.0;
    int resolution = 1;
    bool alternating = false;
};

SourcePhase oracleSourcePhase(Frame frame, bool alternating)
{
    if (!alternating)
        return SourcePhase::Visible;
    // Walk the one-second intervals independently of the floor formula.
    for (Frame impulse = 0; impulse <= 10; ++impulse) {
        const Frame start = impulse * 60;
        const Frame end = start + 60;
        if (frame >= start && frame < end)
            return impulse % 2 == 0 ? SourcePhase::Visible : SourcePhase::Complementary;
    }
    return SourcePhase::Visible;
}

SourceRole oracleSourceRole(Frame frame, bool alternating)
{
    if (!alternating)
        return SourceRole::Chosen;
    return oracleSourcePhase(frame, true) == SourcePhase::Complementary
               ? SourceRole::Paired
               : SourceRole::Chosen;
}

ShellRole oracleShellRole(Frame emission, int resolution, bool alternating,
                          bool complementaryDisplay)
{
    if (!alternating)
        return ShellRole::Chosen;
    const int level = resolution >= 1 ? resolution : 1;
    Frame impulse = 0;
    while (Frame(level) * (impulse + 1) <= emission)
        ++impulse;
    const bool evenImpulse = impulse % 2 == 0;
    if (complementaryDisplay)
        return evenImpulse ? ShellRole::Chosen : ShellRole::Paired;
    const bool sharedBoundary = emission == Frame(level) * impulse;
    return (evenImpulse || sharedBoundary) ? ShellRole::Chosen : ShellRole::Hidden;
}

bool checkSnapshot(const Snapshot &snapshot, const ExpectedState &expected, const char *context)
{
    bool ok = true;
    const auto fail = [&](const char *message) {
        std::cerr << context << ": " << message << '\n';
        ok = false;
    };
    if (snapshot.runId != expected.runId)
        fail("runId mismatch");
    if (snapshot.revision != expected.revision)
        fail("revision mismatch");
    if (snapshot.phase != expected.phase)
        fail("phase mismatch");
    if (snapshot.frame != expected.frame)
        fail("frame mismatch");
    if (snapshot.av != expected.av)
        fail("av mismatch");
    if (snapshot.resolution != expected.resolution)
        fail("resolution mismatch");
    if (snapshot.alternating != expected.alternating)
        fail("alternating mismatch");
    if (snapshot.frame < 0 || snapshot.frame > 600)
        fail("frame outside 0..600");
    if (snapshot.sourcePhase != oracleSourcePhase(snapshot.frame, expected.alternating))
        fail("sourcePhase mismatch");

    const double time = double(snapshot.frame) / 60.0;
    if (!near(snapshot.sourceX, expected.av * time))
        fail("sourceX mismatch");

    const int level = expected.resolution;
    Frame count = 0;
    while (60 * count < Frame(level) * snapshot.frame)
        ++count;
    if (snapshot.waves.size() != static_cast<std::size_t>(count)) {
        std::cerr << context << ": wave count=" << snapshot.waves.size()
                  << " expected=" << count << '\n';
        ok = false;
    }
    for (std::size_t index = 0; index < snapshot.waves.size(); ++index) {
        const WaveGeometry &wave = snapshot.waves[index];
        const Frame k = static_cast<Frame>(index);
        const double emissionTime = double(k) / double(level);
        const double radius = time - emissionTime;
        if (wave.emission != k || wave.resolution != level)
            ok = false;
        if (!near(wave.emissionTime, emissionTime) ||
            !near(wave.centerX, expected.av * emissionTime) ||
            !near(wave.radius, radius) || !(wave.radius > 0.0))
            ok = false;
        if (expected.av >= 0.0 && wave.centerX < 0.0)
            ok = false;
    }
    if (!ok)
        std::cerr << context << ": snapshot invariant check failed\n";
    return ok;
}

void expectState(const Snapshot &snapshot, const ExpectedState &expected, const char *context)
{
    EXPECT(checkSnapshot(snapshot, expected, context));
}

bool sameSnapshot(const Snapshot &left, const Snapshot &right)
{
    if (left.runId != right.runId || left.revision != right.revision ||
        left.phase != right.phase || left.frame != right.frame || left.av != right.av ||
        left.resolution != right.resolution || left.alternating != right.alternating ||
        left.sourcePhase != right.sourcePhase || left.sourceX != right.sourceX ||
        left.waves.size() != right.waves.size())
        return false;
    for (std::size_t index = 0; index < left.waves.size(); ++index) {
        const WaveGeometry &a = left.waves[index];
        const WaveGeometry &b = right.waves[index];
        if (a.emission != b.emission || a.centerX != b.centerX ||
            a.radius != b.radius || a.resolution != b.resolution ||
            a.emissionTime != b.emissionTime)
            return false;
    }
    return true;
}

bool hasDiagnostic(const std::vector<SimulationDiagnostic> &diagnostics,
                   std::string_view field, std::string_view code)
{
    for (const auto &diagnostic : diagnostics) {
        if (std::string_view(diagnostic.field) == field &&
            std::string_view(diagnostic.code) == code)
            return true;
    }
    return false;
}

const ParameterDefinition *findDefinition(const std::vector<ParameterDefinition> &definitions,
                                          std::string_view key)
{
    for (const ParameterDefinition &definition : definitions) {
        if (std::string_view(definition.key) == key)
            return &definition;
    }
    return nullptr;
}

void checkCreateAndValidation()
{
    for (const auto &c : fixtures::resolutionValidationCases) {
        SimulationConfig config{c.resolution, true};
        const auto diagnostics = chaos::simulation::validate(config, 0.5);
        const auto created = Simulation::create(config, 0.5);
        if (c.valid) {
            EXPECT(diagnostics.empty());
            EXPECT(created.simulation.has_value());
            EXPECT(created.diagnostics.empty());
            if (created.simulation) {
                const ExpectedState expected{0, 0, RunPhase::Stopped, 0, 0.5, c.resolution, true};
                expectState(created.simulation->snapshot(), expected, "valid create");
            }
        } else {
            EXPECT(diagnostics.size() == 1);
            EXPECT(hasDiagnostic(diagnostics, "resolution", fixtures::invalidResolutionCode));
            EXPECT(!created.simulation.has_value());
            EXPECT(created.diagnostics.size() == 1);
            EXPECT(hasDiagnostic(created.diagnostics, "resolution",
                                 fixtures::invalidResolutionCode));
        }
    }

    for (double av : fixtures::invalidAvValues) {
        const SimulationConfig config{2, false};
        const auto diagnostics = chaos::simulation::validate(config, av);
        EXPECT(diagnostics.size() == 1);
        EXPECT(hasDiagnostic(diagnostics, "av", fixtures::invalidAvCode));
        const auto created = Simulation::create(config, av);
        EXPECT(!created.simulation.has_value());
        EXPECT(created.diagnostics.size() == 1);
        EXPECT(hasDiagnostic(created.diagnostics, "av", fixtures::invalidAvCode));
    }

    const SimulationConfig badBoth{3, true};
    const auto both = Simulation::create(badBoth, -2.0);
    EXPECT(!both.simulation.has_value());
    EXPECT(both.diagnostics.size() == 2);
    EXPECT(hasDiagnostic(both.diagnostics, "resolution", fixtures::invalidResolutionCode));
    EXPECT(hasDiagnostic(both.diagnostics, "av", fixtures::invalidAvCode));

    for (double av : {0.0, 0.5, 1.0, 7.25}) {
        for (int resolution : {1, 2, 5, 10}) {
            for (bool alternating : {false, true}) {
                const auto created =
                    Simulation::create(SimulationConfig{resolution, alternating}, av);
                EXPECT(created.simulation.has_value());
                EXPECT(created.diagnostics.empty());
                if (!created.simulation)
                    continue;
                const ExpectedState expected{
                    0, 0, RunPhase::Stopped, 0, av, resolution, alternating};
                expectState(created.simulation->snapshot(), expected, "initial create");
                const auto classification =
                    chaos::simulation::classify(created.simulation->snapshot(), true);
                EXPECT(classification.source == SourceRole::Chosen);
                EXPECT(classification.shells.empty());
            }
        }
    }
}

void checkLifecycleAndIdentity()
{
    auto created = Simulation::create(SimulationConfig{2, true}, 0.5);
    EXPECT(created.simulation.has_value());
    if (!created.simulation)
        return;
    Simulation simulation = std::move(*created.simulation);

    auto expected = ExpectedState{0, 0, RunPhase::Stopped, 0, 0.5, 2, true};
    expectState(simulation.snapshot(), expected, "lifecycle create");

    auto applyApplied = [&](const Command &command, std::uint64_t revision, RunPhase phase,
                            Frame frame, const char *context) {
        const ApplyResult result = simulation.apply(command);
        EXPECT(result.outcome == Outcome::Applied);
        EXPECT(result.reason.empty());
        EXPECT(result.revision == revision);
        expected.revision = revision;
        expected.phase = phase;
        expected.frame = frame;
        expectState(simulation.snapshot(), expected, context);
    };
    auto reject = [&](const ApplyResult &result, std::string_view reason,
                      const char *context) {
        EXPECT(result.outcome == Outcome::Rejected);
        EXPECT(sameText(result.reason, reason));
        EXPECT(result.revision == expected.revision);
        expectState(simulation.snapshot(), expected, context);
    };

    expected.runId = 1;
    applyApplied(Command::start(), 1, RunPhase::Running, 0, "start");

    reject(simulation.apply(Command::start()), fixtures::wrongPhaseCode, "start while running");
    applyApplied(Command::pause(), 2, RunPhase::Paused, 0, "pause at 0");
    reject(simulation.apply(Command::pause()), fixtures::wrongPhaseCode, "pause while paused");
    applyApplied(Command::resume(), 3, RunPhase::Running, 0, "resume at 0");
    reject(simulation.apply(Command::resume()), fixtures::wrongPhaseCode,
           "resume while running");
    for (Frame count : fixtures::invalidAdvanceCountValues)
        reject(simulation.advance(count), fixtures::invalidCountCode, "advance invalid count");

    auto advanceApplied = [&](Frame frames, std::uint64_t revision, RunPhase phase,
                              Frame frame, const char *context) {
        const ApplyResult result = simulation.advance(frames);
        EXPECT(result.outcome == Outcome::Applied);
        EXPECT(result.reason.empty());
        EXPECT(result.revision == revision);
        expected.revision = revision;
        expected.phase = phase;
        expected.frame = frame;
        expectState(simulation.snapshot(), expected, context);
    };

    advanceApplied(10, 4, RunPhase::Running, 10, "advance 10");

    {
        const ApplyResult result = simulation.apply(Command::setAv(0.5));
        EXPECT(result.outcome == Outcome::Unchanged);
        EXPECT(result.reason.empty());
        EXPECT(result.revision == 4);
        expectState(simulation.snapshot(), expected, "same AV unchanged");
    }
    {
        const ApplyResult result = simulation.apply(Command::setAv(1.0));
        EXPECT(result.outcome == Outcome::Applied);
        EXPECT(result.revision == 5);
        expected.revision = 5;
        expected.av = 1.0;
        expectState(simulation.snapshot(), expected, "set AV edit");
    }
    {
        const ApplyResult result = simulation.apply(Command::setResolution(2));
        EXPECT(result.outcome == Outcome::Unchanged);
        EXPECT(result.revision == 5);
        expectState(simulation.snapshot(), expected, "same resolution unchanged");
    }
    {
        const ApplyResult result = simulation.apply(Command::setResolution(5));
        EXPECT(result.outcome == Outcome::Applied);
        EXPECT(result.revision == 6);
        expected.revision = 6;
        expected.resolution = 5;
        expectState(simulation.snapshot(), expected, "set resolution edit");
    }

    applyApplied(Command::pause(), 7, RunPhase::Paused, 10, "pause at 10");
    {
        const ApplyResult result = simulation.apply(Command::setAv(0.0));
        EXPECT(result.outcome == Outcome::Applied);
        EXPECT(result.revision == 8);
        expected.revision = 8;
        expected.av = 0.0;
        expectState(simulation.snapshot(), expected, "set AV zero while paused");
    }
    {
        const ApplyResult result = simulation.apply(Command::setResolution(2));
        EXPECT(result.outcome == Outcome::Applied);
        EXPECT(result.revision == 9);
        expected.revision = 9;
        expected.resolution = 2;
        expectState(simulation.snapshot(), expected, "set resolution while paused");
    }
    applyApplied(Command::resume(), 10, RunPhase::Running, 10, "resume at 10");
    applyApplied(Command::stop(), 11, RunPhase::Stopped, 0, "stop from running");
    {
        const ApplyResult result = simulation.apply(Command::stop());
        EXPECT(result.outcome == Outcome::Unchanged);
        EXPECT(result.reason.empty());
        EXPECT(result.revision == 11);
        expectState(simulation.snapshot(), expected, "repeated stop unchanged");
    }

    expected.runId = 2;
    applyApplied(Command::start(), 12, RunPhase::Running, 0, "new run after stop");

    advanceApplied(600, 13, RunPhase::Held, 600, "advance to held");
    reject(simulation.advance(1), fixtures::wrongPhaseCode, "advance while held");
    reject(simulation.apply(Command::pause()), fixtures::wrongPhaseCode, "pause while held");
    reject(simulation.apply(Command::resume()), fixtures::wrongPhaseCode, "resume while held");

    {
        const ApplyResult result = simulation.apply(Command::setAv(2.0));
        EXPECT(result.outcome == Outcome::Applied);
        EXPECT(result.revision == 14);
        expected.revision = 14;
        expected.av = 2.0;
        expectState(simulation.snapshot(), expected, "AV edit at held");
    }
    {
        const ApplyResult result = simulation.apply(Command::setResolution(10));
        EXPECT(result.outcome == Outcome::Applied);
        EXPECT(result.revision == 15);
        expected.revision = 15;
        expected.resolution = 10;
        expectState(simulation.snapshot(), expected, "resolution edit at held");
    }

    expected.runId = 3;
    applyApplied(Command::start(), 16, RunPhase::Running, 0, "start from held");
    applyApplied(Command::pause(), 17, RunPhase::Paused, 0, "pause at 0 after restart");
    applyApplied(Command::stop(), 18, RunPhase::Stopped, 0, "stop from paused");
    expected.runId = 4;
    applyApplied(Command::start(), 19, RunPhase::Running, 0, "run 4 start");
    advanceApplied(std::numeric_limits<Frame>::max(), 20, RunPhase::Held, 600,
                   "saturated advance to held");
    expected.runId = 5;
    applyApplied(Command::start(), 21, RunPhase::Running, 0, "run 5 start");
    advanceApplied(599, 22, RunPhase::Running, 599, "advance to 599");
    advanceApplied(2, 23, RunPhase::Held, 600, "overshoot clamps to 600");
}

void checkStoppedEdits()
{
    auto created = Simulation::create(SimulationConfig{2, true}, 0.5);
    EXPECT(created.simulation.has_value());
    if (!created.simulation)
        return;
    Simulation simulation = std::move(*created.simulation);
    auto expected = ExpectedState{0, 0, RunPhase::Stopped, 0, 0.5, 2, true};
    expectState(simulation.snapshot(), expected, "stopped edits initial");

    const Snapshot stoppedBefore = simulation.snapshot();
    auto expectStoppedRejected = [&](const ApplyResult &result, const char *context) {
        EXPECT(result.outcome == Outcome::Rejected);
        EXPECT(sameText(result.reason, fixtures::wrongPhaseCode));
        EXPECT(result.revision == 0);
        EXPECT(sameSnapshot(simulation.snapshot(), stoppedBefore));
        if (result.outcome != Outcome::Rejected ||
            !sameText(result.reason, fixtures::wrongPhaseCode))
            std::cerr << context << ": unexpected rejection " << result.reason << '\n';
    };
    expectStoppedRejected(simulation.apply(Command::pause()), "pause while stopped");
    expectStoppedRejected(simulation.apply(Command::resume()), "resume while stopped");
    expectStoppedRejected(simulation.advance(1), "advance while stopped");

    const ApplyResult avResult = simulation.apply(Command::setAv(1.25));
    EXPECT(avResult.outcome == Outcome::Applied);
    EXPECT(avResult.reason.empty());
    EXPECT(avResult.revision == 1);
    expected.revision = 1;
    expected.av = 1.25;
    expectState(simulation.snapshot(), expected, "set AV while stopped");

    const ApplyResult resolutionResult = simulation.apply(Command::setResolution(5));
    EXPECT(resolutionResult.outcome == Outcome::Applied);
    EXPECT(resolutionResult.reason.empty());
    EXPECT(resolutionResult.revision == 2);
    expected.revision = 2;
    expected.resolution = 5;
    expectState(simulation.snapshot(), expected, "set resolution while stopped");

    const ApplyResult sameAv = simulation.apply(Command::setAv(1.25));
    EXPECT(sameAv.outcome == Outcome::Unchanged);
    EXPECT(sameAv.revision == 2);
    const ApplyResult sameResolution = simulation.apply(Command::setResolution(5));
    EXPECT(sameResolution.outcome == Outcome::Unchanged);
    EXPECT(sameResolution.revision == 2);
    expectState(simulation.snapshot(), expected, "stopped edits unchanged");
}

void checkPauseResumeNearEndpoint()
{
    auto created = Simulation::create(SimulationConfig{2, true}, 0.5);
    EXPECT(created.simulation.has_value());
    if (!created.simulation)
        return;
    Simulation simulation = std::move(*created.simulation);
    auto expected = ExpectedState{0, 0, RunPhase::Stopped, 0, 0.5, 2, true};

    EXPECT(simulation.apply(Command::start()).outcome == Outcome::Applied);
    expected.runId = 1;
    expected.revision = 1;
    expected.phase = RunPhase::Running;
    expectState(simulation.snapshot(), expected, "endpoint start");

    EXPECT(simulation.advance(599).outcome == Outcome::Applied);
    expected.revision = 2;
    expected.frame = 599;
    expectState(simulation.snapshot(), expected, "endpoint frame 599");
    EXPECT(simulation.snapshot().sourcePhase == SourcePhase::Complementary);

    const ApplyResult paused = simulation.apply(Command::pause());
    EXPECT(paused.outcome == Outcome::Applied);
    EXPECT(paused.revision == 3);
    expected.revision = 3;
    expected.phase = RunPhase::Paused;
    expectState(simulation.snapshot(), expected, "paused at 599");
    EXPECT(chaos::simulation::classify(simulation.snapshot(), false).source ==
           SourceRole::Paired);

    const ApplyResult resumed = simulation.apply(Command::resume());
    EXPECT(resumed.outcome == Outcome::Applied);
    EXPECT(resumed.revision == 4);
    expected.revision = 4;
    expected.phase = RunPhase::Running;
    expectState(simulation.snapshot(), expected, "resumed at 599");

    const ApplyResult heldResult = simulation.advance(1);
    EXPECT(heldResult.outcome == Outcome::Applied);
    EXPECT(heldResult.revision == 5);
    expected.revision = 5;
    expected.phase = RunPhase::Held;
    expected.frame = 600;
    expectState(simulation.snapshot(), expected, "held after resume at 599");
    EXPECT(simulation.snapshot().sourcePhase == SourcePhase::Visible);
    EXPECT(chaos::simulation::classify(simulation.snapshot(), false).source ==
           SourceRole::Chosen);
}

void checkAcceptanceTrace()
{
    auto created = Simulation::create(
        SimulationConfig{fixtures::referenceResolution, fixtures::referenceAlternating},
        fixtures::referenceAv);
    EXPECT(created.simulation.has_value());
    if (!created.simulation)
        return;
    Simulation simulation = std::move(*created.simulation);

    const auto &initial = fixtures::referenceInitial;
    ExpectedState expected{initial.runId, initial.revision, RunPhase::Stopped, initial.frame,
                           initial.av, initial.resolution, initial.alternating};
    expectState(simulation.snapshot(), expected, "reference initial");

    for (const auto &step : fixtures::referenceTrace) {
        ApplyResult result;
        if (step.label == "Start")
            result = simulation.apply(Command::start());
        else if (step.label == "Advance(60)")
            result = simulation.advance(60);
        else if (step.label == "Advance(1)")
            result = simulation.advance(1);
        else if (step.label == "Pause")
            result = simulation.apply(Command::pause());
        else if (step.label == "SetAv(1)")
            result = simulation.apply(Command::setAv(1.0));
        else if (step.label == "SetResolution(5)")
            result = simulation.apply(Command::setResolution(5));
        else if (step.label == "Resume")
            result = simulation.apply(Command::resume());
        else if (step.label == "Advance(539)")
            result = simulation.advance(539);
        else
            EXPECT(false);

        EXPECT(result.outcome == toOutcome(step.outcome));
        EXPECT(result.reason.empty());
        EXPECT(result.revision == step.state.revision);

        expected = ExpectedState{step.state.runId, step.state.revision,
                                 step.state.phase == fixtures::FixtureRunPhase::Stopped
                                     ? RunPhase::Stopped
                                     : step.state.phase == fixtures::FixtureRunPhase::Running
                                           ? RunPhase::Running
                                           : step.state.phase == fixtures::FixtureRunPhase::Paused
                                                 ? RunPhase::Paused
                                                 : RunPhase::Held,
                                 step.state.frame, step.state.av, step.state.resolution,
                                 step.state.alternating};
        const Snapshot snapshot = simulation.snapshot();
        expectState(snapshot, expected, step.label.data());
        EXPECT(snapshot.sourcePhase ==
               (step.state.sourcePhase == fixtures::FixtureSourcePhase::Visible
                    ? SourcePhase::Visible
                    : SourcePhase::Complementary));
        EXPECT(near(snapshot.sourceX, step.state.sourceX));
        EXPECT(snapshot.waves.size() == step.state.waveCount);

        for (bool complementary :
             {fixtures::referenceComplementaryDisplay, !fixtures::referenceComplementaryDisplay}) {
            const auto classification = chaos::simulation::classify(snapshot, complementary);
            const auto &expectedCounts = complementary ? step.displayOn : step.displayOff;
            std::size_t chosen = 0;
            std::size_t paired = 0;
            std::size_t hidden = 0;
            for (ShellRole role : classification.shells) {
                switch (role) {
                case ShellRole::Chosen:
                    ++chosen;
                    break;
                case ShellRole::Paired:
                    ++paired;
                    break;
                case ShellRole::Hidden:
                    ++hidden;
                    break;
                }
            }
            EXPECT(chosen == expectedCounts.chosen);
            EXPECT(paired == expectedCounts.paired);
            EXPECT(hidden == expectedCounts.hidden);
            const SourceRole expectedSourceRole = toSourceRole(step.sourceRole);
            EXPECT(classification.source == expectedSourceRole);
            EXPECT(classification.source ==
                   oracleSourceRole(snapshot.frame, snapshot.alternating));
            EXPECT(classification.shells.size() == snapshot.waves.size());
            for (std::size_t index = 0;
                 index < snapshot.waves.size() && index < classification.shells.size();
                 ++index) {
                const WaveGeometry &wave = snapshot.waves[index];
                EXPECT(classification.shells[index] ==
                       oracleShellRole(wave.emission, wave.resolution, snapshot.alternating,
                                       complementary));
            }
        }
    }

    const Snapshot held = simulation.snapshot();
    const Snapshot heldCopy = held;
    EXPECT(held.phase == RunPhase::Held);
    EXPECT(held.frame == 600);
    EXPECT(near(held.sourceX, fixtures::finalSourceX));
    EXPECT(held.sourcePhase == SourcePhase::Visible);
    EXPECT(held.waves.size() == 50);

    // Retained snapshot survives Stop and a new run unchanged.
    const ApplyResult stopped = simulation.apply(Command::stop());
    EXPECT(stopped.outcome == Outcome::Applied);
    expectState(simulation.snapshot(),
                ExpectedState{1, 9, RunPhase::Stopped, 0, 1.0, 5, true}, "stop after held");
    const ApplyResult restarted = simulation.apply(Command::start());
    EXPECT(restarted.outcome == Outcome::Applied);
    expectState(simulation.snapshot(),
                ExpectedState{2, 10, RunPhase::Running, 0, 1.0, 5, true},
                "new run after held");
    EXPECT(sameSnapshot(held, heldCopy));
    EXPECT(held.runId == 1);
    EXPECT(held.revision == 8);
    EXPECT(held.phase == RunPhase::Held);
    EXPECT(held.frame == 600);
    EXPECT(held.waves.size() == 50);
}

void checkI2ReplayWithRevisionOffset()
{
    // I2 opens at startup AV 0 and reaches the S4 reference AV 0.5 through one
    // applied SetAv mutation, so every reference trace revision shifts by one.
    constexpr std::uint64_t traceRevisionOffset = 1;
    auto created = Simulation::create(
        SimulationConfig{fixtures::referenceResolution, fixtures::referenceAlternating}, 0.0);
    EXPECT(created.simulation.has_value());
    if (!created.simulation)
        return;
    Simulation simulation = std::move(*created.simulation);

    expectState(simulation.snapshot(),
                ExpectedState{0, 0, RunPhase::Stopped, 0, 0.0,
                              fixtures::referenceResolution,
                              fixtures::referenceAlternating},
                "I2 replay startup AV 0");

    const ApplyResult initialAv = simulation.apply(Command::setAv(fixtures::referenceAv));
    EXPECT(initialAv.outcome == Outcome::Applied);
    EXPECT(initialAv.reason.empty());
    EXPECT(initialAv.revision == traceRevisionOffset);
    expectState(simulation.snapshot(),
                ExpectedState{0, traceRevisionOffset, RunPhase::Stopped, 0,
                              fixtures::referenceAv, fixtures::referenceResolution,
                              fixtures::referenceAlternating},
                "I2 replay initial SetAv(0.5)");

    for (const auto &step : fixtures::referenceTrace) {
        ApplyResult result;
        if (step.label == "Start")
            result = simulation.apply(Command::start());
        else if (step.label == "Advance(60)")
            result = simulation.advance(60);
        else if (step.label == "Advance(1)")
            result = simulation.advance(1);
        else if (step.label == "Pause")
            result = simulation.apply(Command::pause());
        else if (step.label == "SetAv(1)")
            result = simulation.apply(Command::setAv(1.0));
        else if (step.label == "SetResolution(5)")
            result = simulation.apply(Command::setResolution(5));
        else if (step.label == "Resume")
            result = simulation.apply(Command::resume());
        else if (step.label == "Advance(539)")
            result = simulation.advance(539);
        else
            EXPECT(false);

        EXPECT(result.outcome == toOutcome(step.outcome));
        EXPECT(result.reason.empty());
        EXPECT(result.revision == step.state.revision + traceRevisionOffset);

        const ExpectedState expected{
            step.state.runId, step.state.revision + traceRevisionOffset,
            step.state.phase == fixtures::FixtureRunPhase::Stopped
                ? RunPhase::Stopped
                : step.state.phase == fixtures::FixtureRunPhase::Running
                      ? RunPhase::Running
                      : step.state.phase == fixtures::FixtureRunPhase::Paused
                            ? RunPhase::Paused
                            : RunPhase::Held,
            step.state.frame, step.state.av, step.state.resolution,
            step.state.alternating};
        const Snapshot snapshot = simulation.snapshot();
        expectState(snapshot, expected, step.label.data());
        EXPECT(snapshot.sourcePhase ==
               (step.state.sourcePhase == fixtures::FixtureSourcePhase::Visible
                    ? SourcePhase::Visible
                    : SourcePhase::Complementary));
        EXPECT(near(snapshot.sourceX, step.state.sourceX));
        EXPECT(snapshot.waves.size() == step.state.waveCount);

        for (bool complementary :
             {fixtures::referenceComplementaryDisplay, !fixtures::referenceComplementaryDisplay}) {
            const auto classification = chaos::simulation::classify(snapshot, complementary);
            const auto &expectedCounts = complementary ? step.displayOn : step.displayOff;
            std::size_t chosen = 0;
            std::size_t paired = 0;
            std::size_t hidden = 0;
            for (ShellRole role : classification.shells) {
                switch (role) {
                case ShellRole::Chosen:
                    ++chosen;
                    break;
                case ShellRole::Paired:
                    ++paired;
                    break;
                case ShellRole::Hidden:
                    ++hidden;
                    break;
                }
            }
            EXPECT(chosen == expectedCounts.chosen);
            EXPECT(paired == expectedCounts.paired);
            EXPECT(hidden == expectedCounts.hidden);
            const SourceRole expectedSourceRole = toSourceRole(step.sourceRole);
            EXPECT(classification.source == expectedSourceRole);
            EXPECT(classification.source ==
                   oracleSourceRole(snapshot.frame, snapshot.alternating));
            EXPECT(classification.shells.size() == snapshot.waves.size());
            for (std::size_t index = 0;
                 index < snapshot.waves.size() && index < classification.shells.size();
                 ++index) {
                const WaveGeometry &wave = snapshot.waves[index];
                EXPECT(classification.shells[index] ==
                       oracleShellRole(wave.emission, wave.resolution, snapshot.alternating,
                                       complementary));
            }
        }
    }

    const Snapshot held = simulation.snapshot();
    EXPECT(held.runId == 1);
    EXPECT(held.revision == fixtures::referenceTrace.back().state.revision + traceRevisionOffset);
    EXPECT(held.phase == RunPhase::Held);
    EXPECT(held.frame == 600);
    EXPECT(near(held.sourceX, fixtures::finalSourceX));
    EXPECT(held.sourcePhase == SourcePhase::Visible);
    EXPECT(held.waves.size() == 50);

    const auto heldOff = chaos::simulation::classify(held, false);
    const auto heldOn = chaos::simulation::classify(held, true);
    auto countRoles = [](const std::vector<ShellRole> &roles) {
        std::array<std::size_t, 3> counts{0, 0, 0};
        for (ShellRole role : roles) {
            switch (role) {
            case ShellRole::Chosen:
                ++counts[0];
                break;
            case ShellRole::Paired:
                ++counts[1];
                break;
            case ShellRole::Hidden:
                ++counts[2];
                break;
            }
        }
        return counts;
    };
    const auto offCounts = countRoles(heldOff.shells);
    const auto onCounts = countRoles(heldOn.shells);
    EXPECT(heldOff.source == SourceRole::Chosen);
    EXPECT(offCounts[0] == 30 && offCounts[1] == 0 && offCounts[2] == 20);
    EXPECT(heldOn.source == SourceRole::Chosen);
    EXPECT(onCounts[0] == 25 && onCounts[1] == 25 && onCounts[2] == 0);

    // A same-frame AV edit at Held recomputes centers and keeps radii.
    const Snapshot heldCopy = held;
    const ApplyResult heldEdit = simulation.apply(Command::setAv(2.0));
    EXPECT(heldEdit.outcome == Outcome::Applied);
    EXPECT(heldEdit.reason.empty());
    EXPECT(heldEdit.revision == held.revision + 1);
    const Snapshot edited = simulation.snapshot();
    expectState(edited,
                ExpectedState{1, held.revision + 1, RunPhase::Held, 600, 2.0, 5, true},
                "I2 replay held AV edit");
    EXPECT(edited.waves.size() == heldCopy.waves.size());
    for (std::size_t index = 0;
         index < edited.waves.size() && index < heldCopy.waves.size(); ++index) {
        EXPECT(edited.waves[index].emission == heldCopy.waves[index].emission);
        EXPECT(near(edited.waves[index].radius, heldCopy.waves[index].radius));
        EXPECT(near(edited.waves[index].centerX, heldCopy.waves[index].centerX * 2.0));
    }

    // Stop and a new run retain AV and N while the held snapshot stays unchanged.
    const ApplyResult stopped = simulation.apply(Command::stop());
    EXPECT(stopped.outcome == Outcome::Applied);
    EXPECT(stopped.reason.empty());
    EXPECT(stopped.revision == heldEdit.revision + 1);
    expectState(simulation.snapshot(),
                ExpectedState{1, stopped.revision, RunPhase::Stopped, 0, 2.0, 5, true},
                "I2 replay stop after held");
    const ApplyResult restarted = simulation.apply(Command::start());
    EXPECT(restarted.outcome == Outcome::Applied);
    EXPECT(restarted.reason.empty());
    EXPECT(restarted.revision == stopped.revision + 1);
    expectState(simulation.snapshot(),
                ExpectedState{2, restarted.revision, RunPhase::Running, 0, 2.0, 5, true},
                "I2 replay new run");
    EXPECT(sameSnapshot(held, heldCopy));
}

void checkInvariants()
{
    auto created = Simulation::create(SimulationConfig{2, false}, 1.5);
    EXPECT(created.simulation.has_value());
    if (!created.simulation)
        return;
    Simulation simulation = std::move(*created.simulation);

    EXPECT(simulation.apply(Command::start()).outcome == Outcome::Applied);
    auto snapshot = simulation.snapshot();
    EXPECT(snapshot.frame == 0);
    EXPECT(near(snapshot.sourceX, 0.0));
    EXPECT(snapshot.waves.empty());

    EXPECT(simulation.advance(60).outcome == Outcome::Applied);
    snapshot = simulation.snapshot();
    EXPECT(near(snapshot.sourceX, 1.5));
    EXPECT(snapshot.waves.size() == 2);
    for (const WaveGeometry &wave : snapshot.waves) {
        const double emissionTime = double(wave.emission) / 2.0;
        EXPECT(near(wave.radius, 1.0 - emissionTime));
        EXPECT(near(wave.centerX, 1.5 * emissionTime));
        EXPECT(wave.radius > 0.0);
    }

    EXPECT(simulation.advance(60).outcome == Outcome::Applied);
    const Snapshot beforeEdit = simulation.snapshot();
    const Snapshot beforeEditCopy = beforeEdit;
    EXPECT(beforeEdit.frame == 120);
    EXPECT(near(beforeEdit.sourceX, 3.0));
    EXPECT(simulation.apply(Command::setAv(0.75)).outcome == Outcome::Applied);
    const Snapshot afterEdit = simulation.snapshot();
    EXPECT(afterEdit.frame == beforeEdit.frame);
    EXPECT(near(afterEdit.sourceX, 1.5));
    EXPECT(afterEdit.waves.size() == beforeEdit.waves.size());
    for (std::size_t i = 0;
         i < afterEdit.waves.size() && i < beforeEdit.waves.size(); ++i) {
        EXPECT(afterEdit.waves[i].emission == beforeEdit.waves[i].emission);
        EXPECT(near(afterEdit.waves[i].radius, beforeEdit.waves[i].radius));
        EXPECT(near(afterEdit.waves[i].centerX, beforeEdit.waves[i].centerX * 0.5));
    }
    EXPECT(sameSnapshot(beforeEdit, beforeEditCopy));
    expectState(beforeEdit,
                ExpectedState{1, 3, RunPhase::Running, 120, 1.5, 2, false},
                "retained before AV edit");

    // Held endpoint at t = 10, frame 600 with INV-2/INV-3 preserved.
    EXPECT(simulation.advance(10000).outcome == Outcome::Applied);
    const Snapshot held = simulation.snapshot();
    EXPECT(held.phase == RunPhase::Held);
    EXPECT(held.frame == 600);
    EXPECT(near(held.sourceX, 0.75 * 10.0));
    EXPECT(held.waves.size() == 20);
    for (const WaveGeometry &wave : held.waves) {
        const double emissionTime = double(wave.emission) / 2.0;
        EXPECT(near(wave.radius, 10.0 - emissionTime));
        EXPECT(near(wave.centerX, 0.75 * emissionTime));
        EXPECT(wave.radius > 0.0);
    }
}

// Rejection leaves simulation state/revision unchanged. A caller-owned
// FrameSchedule is a separate object unreachable from Simulation, so rejected
// commands cannot mutate it by construction; pure schedule invariants are
// owned by schedule-test.
void checkInvalidImmutability()
{
    auto created = Simulation::create(SimulationConfig{2, true}, 0.5);
    EXPECT(created.simulation.has_value());
    if (!created.simulation)
        return;
    Simulation simulation = std::move(*created.simulation);

    EXPECT(simulation.apply(Command::start()).outcome == Outcome::Applied);
    EXPECT(simulation.advance(61).outcome == Outcome::Applied);
    EXPECT(simulation.apply(Command::pause()).outcome == Outcome::Applied);
    const Snapshot pausedBefore = simulation.snapshot();
    EXPECT(pausedBefore.phase == RunPhase::Paused);
    EXPECT(pausedBefore.frame == 61);
    EXPECT(pausedBefore.revision == 3);

    auto expectRejectedUnchanged = [&](const ApplyResult &result, std::string_view reason,
                                       const char *context) {
        EXPECT(result.outcome == Outcome::Rejected);
        EXPECT(sameText(result.reason, reason));
        EXPECT(result.revision == pausedBefore.revision);
        EXPECT(sameSnapshot(simulation.snapshot(), pausedBefore));
        if (result.outcome != Outcome::Rejected || !sameText(result.reason, reason))
            std::cerr << context << ": unexpected rejection " << result.reason << '\n';
    };

    for (double av : fixtures::invalidAvValues) {
        expectRejectedUnchanged(simulation.apply(Command::setAv(av)),
                                fixtures::invalidAvCode, "bad AV");
    }

    for (int resolution : fixtures::invalidCommandResolutionValues) {
        const ApplyResult result = simulation.apply(Command::setResolution(resolution));
        expectRejectedUnchanged(result, fixtures::invalidResolutionCode, "bad resolution");
    }

    expectRejectedUnchanged(simulation.apply(Command::start()), fixtures::wrongPhaseCode,
                            "start while paused");
    expectRejectedUnchanged(simulation.apply(Command::pause()), fixtures::wrongPhaseCode,
                            "pause while paused");
    expectRejectedUnchanged(simulation.advance(1), fixtures::wrongPhaseCode,
                            "advance while paused");

    // While Running, wrong-phase and invalid-count/AV/N rejections preserve state.
    EXPECT(simulation.apply(Command::resume()).outcome == Outcome::Applied);
    const Snapshot runningBefore = simulation.snapshot();
    EXPECT(runningBefore.phase == RunPhase::Running);
    EXPECT(runningBefore.revision == 4);
    auto expectRunningRejected = [&](const ApplyResult &result, std::string_view reason) {
        EXPECT(result.outcome == Outcome::Rejected);
        EXPECT(sameText(result.reason, reason));
        EXPECT(result.revision == runningBefore.revision);
        EXPECT(sameSnapshot(simulation.snapshot(), runningBefore));
    };
    expectRunningRejected(simulation.apply(Command::start()), fixtures::wrongPhaseCode);
    expectRunningRejected(simulation.apply(Command::resume()), fixtures::wrongPhaseCode);
    expectRunningRejected(simulation.apply(Command::setAv(-0.5)), fixtures::invalidAvCode);
    expectRunningRejected(simulation.apply(Command::setResolution(1)),
                          fixtures::invalidResolutionCode);
    for (Frame count : fixtures::invalidAdvanceCountValues)
        expectRunningRejected(simulation.advance(count), fixtures::invalidCountCode);

    // Held rejects all lifecycle and advance commands except Stop/Start.
    EXPECT(simulation.advance(539).outcome == Outcome::Applied);
    const Snapshot heldBefore = simulation.snapshot();
    EXPECT(heldBefore.phase == RunPhase::Held);
    EXPECT(heldBefore.frame == 600);
    EXPECT(heldBefore.revision == 5);
    for (const Command &command : {Command::pause(), Command::resume()}) {
        const ApplyResult result = simulation.apply(command);
        EXPECT(result.outcome == Outcome::Rejected);
        EXPECT(sameText(result.reason, fixtures::wrongPhaseCode));
        EXPECT(result.revision == heldBefore.revision);
        EXPECT(sameSnapshot(simulation.snapshot(), heldBefore));
    }
    const ApplyResult heldAdvance = simulation.advance(1);
    EXPECT(heldAdvance.outcome == Outcome::Rejected);
    EXPECT(sameText(heldAdvance.reason, fixtures::wrongPhaseCode));
    EXPECT(heldAdvance.revision == heldBefore.revision);
    EXPECT(sameSnapshot(simulation.snapshot(), heldBefore));
}

void checkParameterDefinitions()
{
    struct ExpectedDefinition
    {
        std::string_view key;
        ParameterType type;
        std::string_view unit;
        ParameterScope scope;
        ParameterDomain domain;
        ParameterValue shipped;
        ParameterValue fallback;
    };

    const std::vector<ExpectedDefinition> expected{
        {"av", ParameterType::Real, "dimensionless", ParameterScope::Simulation,
         NonNegativeFiniteReal{}, 0.0, 0.0},
        {"resolution", ParameterType::Integer, "spheres per simulation time unit",
         ParameterScope::Simulation, FiniteIntegerSet{{2, 5, 10}}, 2, 1},
        {"alternating_existence", ParameterType::Boolean, "dimensionless",
         ParameterScope::Simulation, BooleanDomain{}, true, false},
        {"visible_phase_duration", ParameterType::Real, "simulation time units",
         ParameterScope::Simulation, FiniteRealSet{{1.0}}, 1.0, 1.0},
        {"imperceptible_phase_duration", ParameterType::Real, "simulation time units",
         ParameterScope::Simulation, FiniteRealSet{{1.0}}, 1.0, 1.0},
        {"frame_handling", ParameterType::Choice, "mode", ParameterScope::Pacing,
         FiniteStringSet{{std::string("drop"), std::string("slowdown")}},
         std::string("drop"), std::string("drop")},
        {"complementary_display", ParameterType::Boolean, "dimensionless",
         ParameterScope::Observation, BooleanDomain{}, false, false},
    };

    const std::vector<ParameterDefinition> definitions =
        chaos::simulation::parameterDefinitions();
    EXPECT(chaos::simulation::parameterCatalogueVersion == "1");
    EXPECT(definitions.size() == expected.size());

    for (std::size_t i = 0; i < definitions.size() && i < expected.size(); ++i) {
        const ParameterDefinition &definition = definitions[i];
        const ExpectedDefinition &wanted = expected[i];
        EXPECT(std::string_view(definition.key) == wanted.key);
        EXPECT(definition.type == wanted.type);
        EXPECT(std::string_view(definition.unit) == wanted.unit);
        EXPECT(definition.scope == wanted.scope);
        EXPECT(definition.catalogueVersion ==
               std::string(chaos::simulation::parameterCatalogueVersion));
        EXPECT(definition.domain == wanted.domain);
        EXPECT(definition.shippedValue == wanted.shipped);
        EXPECT(definition.fallbackValue == wanted.fallback);

        bool domainMatchesType = false;
        switch (definition.type) {
        case ParameterType::Real:
            domainMatchesType =
                std::holds_alternative<FiniteRealSet>(definition.domain) ||
                std::holds_alternative<NonNegativeFiniteReal>(definition.domain);
            EXPECT(std::holds_alternative<double>(definition.shippedValue));
            EXPECT(std::holds_alternative<double>(definition.fallbackValue));
            break;
        case ParameterType::Integer:
            domainMatchesType = std::holds_alternative<FiniteIntegerSet>(definition.domain);
            EXPECT(std::holds_alternative<int>(definition.shippedValue));
            EXPECT(std::holds_alternative<int>(definition.fallbackValue));
            break;
        case ParameterType::Boolean:
            domainMatchesType = std::holds_alternative<BooleanDomain>(definition.domain);
            EXPECT(std::holds_alternative<bool>(definition.shippedValue));
            EXPECT(std::holds_alternative<bool>(definition.fallbackValue));
            break;
        case ParameterType::Choice:
            domainMatchesType = std::holds_alternative<FiniteStringSet>(definition.domain);
            EXPECT(std::holds_alternative<std::string>(definition.shippedValue));
            EXPECT(std::holds_alternative<std::string>(definition.fallbackValue));
            break;
        }
        EXPECT(domainMatchesType);
    }

    for (std::size_t i = 0; i < definitions.size(); ++i) {
        for (std::size_t j = i + 1; j < definitions.size(); ++j)
            EXPECT(definitions[i].key != definitions[j].key);
    }
}

void checkResolutionDefinition()
{
    const std::vector<ParameterDefinition> definitions =
        chaos::simulation::parameterDefinitions();
    const ParameterDefinition *resolution = findDefinition(definitions, "resolution");
    EXPECT(resolution != nullptr);
    if (!resolution)
        return;

    EXPECT(resolution->type == ParameterType::Integer);
    const FiniteIntegerSet *domain = std::get_if<FiniteIntegerSet>(&resolution->domain);
    const int *shipped = std::get_if<int>(&resolution->shippedValue);
    const int *fallback = std::get_if<int>(&resolution->fallbackValue);
    EXPECT(domain != nullptr);
    EXPECT(shipped != nullptr);
    EXPECT(fallback != nullptr);
    if (!domain || !shipped || !fallback)
        return;

    EXPECT(domain->values == std::vector<int>({2, 5, 10}));
    EXPECT(*shipped == 2);
    EXPECT(*fallback == 1);
    const auto inDomain = [&](int value) {
        return std::find(domain->values.begin(), domain->values.end(), value) !=
               domain->values.end();
    };
    EXPECT(inDomain(*shipped));
    EXPECT(!inDomain(*fallback));

    for (const auto &validationCase : fixtures::resolutionValidationCases) {
        const SimulationConfig config{validationCase.resolution, false};
        const auto diagnostics = chaos::simulation::validate(config, 0.0);
        const auto created = Simulation::create(config, 0.0);
        const bool creationValid = inDomain(validationCase.resolution) ||
                                   validationCase.resolution == *fallback;
        EXPECT(creationValid == validationCase.valid);
        EXPECT(diagnostics.empty() == creationValid);
        EXPECT(created.simulation.has_value() == creationValid);
        if (creationValid) {
            EXPECT(created.diagnostics.empty());
            if (created.simulation)
                EXPECT(created.simulation->snapshot().resolution == validationCase.resolution);
        } else {
            EXPECT(diagnostics.size() == 1);
            EXPECT(hasDiagnostic(diagnostics, "resolution", fixtures::invalidResolutionCode));
            EXPECT(created.diagnostics.size() == 1);
            EXPECT(hasDiagnostic(created.diagnostics, "resolution",
                                 fixtures::invalidResolutionCode));
        }

        const auto runtimeCreated = Simulation::create(SimulationConfig{2, false}, 0.0);
        EXPECT(runtimeCreated.simulation.has_value());
        if (!runtimeCreated.simulation)
            continue;
        Simulation simulation = std::move(*runtimeCreated.simulation);
        const Snapshot before = simulation.snapshot();
        const ApplyResult result =
            simulation.apply(Command::setResolution(validationCase.resolution));
        if (!inDomain(validationCase.resolution)) {
            EXPECT(result.outcome == Outcome::Rejected);
            EXPECT(sameText(result.reason, fixtures::invalidResolutionCode));
            EXPECT(result.revision == 0);
            EXPECT(sameSnapshot(simulation.snapshot(), before));
            EXPECT(simulation.snapshot().resolution == 2);
        } else if (validationCase.resolution == 2) {
            EXPECT(result.outcome == Outcome::Unchanged);
            EXPECT(result.reason.empty());
            EXPECT(result.revision == 0);
            EXPECT(simulation.snapshot().resolution == 2);
        } else {
            EXPECT(result.outcome == Outcome::Applied);
            EXPECT(result.reason.empty());
            EXPECT(result.revision == 1);
            EXPECT(simulation.snapshot().resolution == validationCase.resolution);
        }
    }
}

void checkAvDefinition()
{
    const std::vector<ParameterDefinition> definitions =
        chaos::simulation::parameterDefinitions();
    const ParameterDefinition *av = findDefinition(definitions, "av");
    EXPECT(av != nullptr);
    if (!av)
        return;

    EXPECT(av->type == ParameterType::Real);
    EXPECT(std::holds_alternative<NonNegativeFiniteReal>(av->domain));
    const double *shipped = std::get_if<double>(&av->shippedValue);
    const double *fallback = std::get_if<double>(&av->fallbackValue);
    EXPECT(shipped != nullptr);
    EXPECT(fallback != nullptr);
    if (!shipped || !fallback)
        return;

    EXPECT(*shipped == 0.0);
    EXPECT(*fallback == 0.0);
    EXPECT(std::isfinite(*shipped) && *shipped >= 0.0);
    EXPECT(std::isfinite(*fallback) && *fallback >= 0.0);

    for (double value : {0.0, 0.53, 7.25}) {
        EXPECT(std::isfinite(value) && value >= 0.0);
        const SimulationConfig config{2, false};
        const auto diagnostics = chaos::simulation::validate(config, value);
        const auto created = Simulation::create(config, value);
        EXPECT(diagnostics.empty());
        EXPECT(created.diagnostics.empty());
        EXPECT(created.simulation.has_value());
        if (!created.simulation)
            continue;
        EXPECT(created.simulation->snapshot().av == value);

        const auto runtimeCreated = Simulation::create(config, 0.0);
        EXPECT(runtimeCreated.simulation.has_value());
        if (!runtimeCreated.simulation)
            continue;
        Simulation simulation = std::move(*runtimeCreated.simulation);
        const ApplyResult result = simulation.apply(Command::setAv(value));
        if (value == 0.0) {
            EXPECT(result.outcome == Outcome::Unchanged);
            EXPECT(result.revision == 0);
        } else {
            EXPECT(result.outcome == Outcome::Applied);
            EXPECT(result.revision == 1);
        }
        EXPECT(result.reason.empty());
        EXPECT(simulation.snapshot().av == value);
    }

    for (double value : fixtures::invalidAvValues) {
        EXPECT(!(std::isfinite(value) && value >= 0.0));
        const SimulationConfig config{2, false};
        const auto diagnostics = chaos::simulation::validate(config, value);
        EXPECT(diagnostics.size() == 1);
        EXPECT(hasDiagnostic(diagnostics, "av", fixtures::invalidAvCode));
        const auto created = Simulation::create(config, value);
        EXPECT(!created.simulation.has_value());
        EXPECT(created.diagnostics.size() == 1);
        EXPECT(hasDiagnostic(created.diagnostics, "av", fixtures::invalidAvCode));

        const auto runtimeCreated = Simulation::create(config, 0.0);
        EXPECT(runtimeCreated.simulation.has_value());
        if (!runtimeCreated.simulation)
            continue;
        Simulation simulation = std::move(*runtimeCreated.simulation);
        const Snapshot before = simulation.snapshot();
        const ApplyResult result = simulation.apply(Command::setAv(value));
        EXPECT(result.outcome == Outcome::Rejected);
        EXPECT(sameText(result.reason, fixtures::invalidAvCode));
        EXPECT(result.revision == 0);
        EXPECT(sameSnapshot(simulation.snapshot(), before));
    }
}

} // namespace

int main()
{
    checkCreateAndValidation();
    checkLifecycleAndIdentity();
    checkStoppedEdits();
    checkPauseResumeNearEndpoint();
    checkAcceptanceTrace();
    checkI2ReplayWithRevisionOffset();
    checkInvariants();
    checkInvalidImmutability();
    checkParameterDefinitions();
    checkResolutionDefinition();
    checkAvDefinition();

    if (failures != 0) {
        std::cerr << failures << " state check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "state-test: all checks passed\n";
    return EXIT_SUCCESS;
}
