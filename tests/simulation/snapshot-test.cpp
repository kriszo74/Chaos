// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/simulation.h"
#include "chaos/simulation/snapshot.h"
#include "fixtures.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <utility>
#include <vector>

namespace {

using chaos::simulation::Command;
using chaos::simulation::Frame;
using chaos::simulation::Outcome;
using chaos::simulation::RunPhase;
using chaos::simulation::ShellRole;
using chaos::simulation::Simulation;
using chaos::simulation::SimulationConfig;
using chaos::simulation::Snapshot;
using chaos::simulation::SourcePhase;
using chaos::simulation::SourceRole;
using chaos::simulation::WaveGeometry;

namespace fixtures = chaos::simulation::fixtures;

constexpr double tolerance = 1e-9;

int failures = 0;

void expect(bool condition, const char *expression, int line)
{
    if (condition)
        return;
    ++failures;
    std::cerr << "snapshot-test.cpp:" << line << ": check failed: " << expression << '\n';
}

#define EXPECT(condition) expect((condition), #condition, __LINE__)

bool near(double actual, double expected)
{
    return std::abs(actual - expected) <= tolerance;
}

SourcePhase oracleSourcePhase(Frame frame, bool alternating)
{
    if (!alternating)
        return SourcePhase::Visible;
    for (Frame impulse = 0; impulse <= 10; ++impulse) {
        if (frame >= impulse * 60 && frame < impulse * 60 + 60)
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

bool sameWave(const WaveGeometry &left, const WaveGeometry &right)
{
    return left.emission == right.emission && left.centerX == right.centerX &&
           left.radius == right.radius && left.resolution == right.resolution &&
           left.emissionTime == right.emissionTime;
}

bool sameSnapshot(const Snapshot &left, const Snapshot &right)
{
    if (left.runId != right.runId || left.revision != right.revision ||
        left.phase != right.phase || left.frame != right.frame || left.av != right.av ||
        left.resolution != right.resolution || left.alternating != right.alternating ||
        left.sourcePhase != right.sourcePhase || left.sourceX != right.sourceX ||
        left.waves.size() != right.waves.size())
        return false;
    for (std::size_t i = 0; i < left.waves.size(); ++i) {
        if (!sameWave(left.waves[i], right.waves[i]))
            return false;
    }
    return true;
}

fixtures::RoleCount countRoles(const std::vector<ShellRole> &roles)
{
    fixtures::RoleCount counts;
    for (ShellRole role : roles) {
        switch (role) {
        case ShellRole::Chosen:
            ++counts.chosen;
            break;
        case ShellRole::Paired:
            ++counts.paired;
            break;
        case ShellRole::Hidden:
            ++counts.hidden;
            break;
        }
    }
    return counts;
}

bool sameCounts(const fixtures::RoleCount &actual, const fixtures::RoleCount &expected)
{
    return actual.chosen == expected.chosen && actual.paired == expected.paired &&
           actual.hidden == expected.hidden;
}

void checkSnapshotSpec(const Snapshot &snapshot, std::uint64_t expectedRunId,
                       std::uint64_t expectedRevision, RunPhase expectedPhase,
                       Frame expectedFrame, double expectedAv, int expectedResolution,
                       bool expectedAlternating, const char *context)
{
    const auto fail = [&](const char *message) {
        std::cerr << context << ": " << message << '\n';
        expect(false, message, __LINE__);
    };
    if (snapshot.runId != expectedRunId)
        fail("runId mismatch");
    if (snapshot.revision != expectedRevision)
        fail("revision mismatch");
    if (snapshot.phase != expectedPhase)
        fail("phase mismatch");
    if (snapshot.frame != expectedFrame)
        fail("frame mismatch");
    if (snapshot.av != expectedAv)
        fail("av mismatch");
    if (snapshot.resolution != expectedResolution)
        fail("resolution mismatch");
    if (snapshot.alternating != expectedAlternating)
        fail("alternating mismatch");
    if (snapshot.sourcePhase != oracleSourcePhase(expectedFrame, expectedAlternating))
        fail("sourcePhase mismatch");
    const double time = double(expectedFrame) / 60.0;
    if (!near(snapshot.sourceX, expectedAv * time))
        fail("sourceX mismatch");

    Frame count = 0;
    while (60 * count < Frame(expectedResolution) * expectedFrame)
        ++count;
    if (snapshot.waves.size() != static_cast<std::size_t>(count))
        fail("wave count mismatch");
    for (std::size_t index = 0; index < snapshot.waves.size(); ++index) {
        const WaveGeometry &wave = snapshot.waves[index];
        const Frame k = static_cast<Frame>(index);
        const double emissionTime = double(k) / double(expectedResolution);
        const double radius = time - emissionTime;
        if (wave.emission != k || wave.resolution != expectedResolution)
            fail("wave identity mismatch");
        if (!near(wave.emissionTime, emissionTime))
            fail("wave emissionTime mismatch");
        if (!near(wave.centerX, expectedAv * emissionTime))
            fail("wave centerX mismatch");
        if (!near(wave.radius, radius) || !(wave.radius > 0.0))
            fail("wave radius mismatch");
    }

    for (bool complementary : {false, true}) {
        const auto classification = chaos::simulation::classify(snapshot, complementary);
        if (classification.source != oracleSourceRole(expectedFrame, expectedAlternating))
            fail("classify source mismatch");
        if (classification.shells.size() != snapshot.waves.size())
            fail("classify shell count mismatch");
        for (std::size_t index = 0;
             index < classification.shells.size() && index < snapshot.waves.size(); ++index) {
            if (classification.shells[index] !=
                oracleShellRole(snapshot.waves[index].emission, expectedResolution,
                                expectedAlternating, complementary))
                fail("classify shell role mismatch");
        }
    }
}

void checkOwnedSurvival()
{
    Snapshot retained;
    Snapshot copied;
    {
        auto created = Simulation::create(SimulationConfig{2, true}, 0.5);
        EXPECT(created.simulation.has_value());
        if (!created.simulation)
            return;
        Simulation simulation = std::move(*created.simulation);
        EXPECT(simulation.apply(Command::start()).outcome == Outcome::Applied);
        EXPECT(simulation.advance(60).outcome == Outcome::Applied);
        retained = simulation.snapshot();
        copied = retained;
        checkSnapshotSpec(retained, 1, 2, RunPhase::Running, 60, 0.5, 2, true,
                          "retained frame 60");

        // Mutate every observable dimension of the producer.
        EXPECT(simulation.apply(Command::setAv(1.5)).outcome == Outcome::Applied);
        EXPECT(simulation.apply(Command::setResolution(5)).outcome == Outcome::Applied);
        EXPECT(simulation.apply(Command::pause()).outcome == Outcome::Applied);
        EXPECT(simulation.apply(Command::resume()).outcome == Outcome::Applied);
        EXPECT(simulation.advance(20).outcome == Outcome::Applied);
        EXPECT(simulation.apply(Command::stop()).outcome == Outcome::Applied);
        EXPECT(simulation.apply(Command::start()).outcome == Outcome::Applied);
        const Snapshot newRun = simulation.snapshot();
        checkSnapshotSpec(newRun, 2, 9, RunPhase::Running, 0, 1.5, 5, true,
                          "new run snapshot");
        EXPECT(sameSnapshot(retained, copied));
        checkSnapshotSpec(retained, 1, 2, RunPhase::Running, 60, 0.5, 2, true,
                          "retained after mutations");
    }
    // Producer destroyed: retained and copied snapshots still own their values.
    EXPECT(sameSnapshot(retained, copied));
    checkSnapshotSpec(retained, 1, 2, RunPhase::Running, 60, 0.5, 2, true,
                      "retained after producer destroyed");
    checkSnapshotSpec(copied, 1, 2, RunPhase::Running, 60, 0.5, 2, true,
                      "copied after producer destroyed");

    // Retained snapshot survives Stop and a new run; each snapshot carries its
    // own runId/revision/phase and uses only its own flags for classification.
    auto created = Simulation::create(SimulationConfig{2, true}, 0.5);
    EXPECT(created.simulation.has_value());
    if (!created.simulation)
        return;
    Simulation simulation = std::move(*created.simulation);
    EXPECT(simulation.apply(Command::start()).outcome == Outcome::Applied);
    EXPECT(simulation.advance(61).outcome == Outcome::Applied);
    EXPECT(simulation.apply(Command::pause()).outcome == Outcome::Applied);
    const Snapshot paused = simulation.snapshot();
    const Snapshot pausedCopy = paused;
    const auto pausedOff = chaos::simulation::classify(paused, false);
    const auto pausedOn = chaos::simulation::classify(paused, true);
    EXPECT(paused.phase == RunPhase::Paused);
    EXPECT(paused.frame == 61);
    EXPECT(paused.waves.size() == 3);
    EXPECT(pausedOff.source == SourceRole::Paired);
    EXPECT(pausedOn.source == SourceRole::Paired);
    EXPECT(pausedOff.shells.size() == 3);
    EXPECT(pausedOn.shells.size() == 3);
    if (pausedOn.shells.size() > 2)
        EXPECT(pausedOn.shells[2] == ShellRole::Paired);
    if (pausedOff.shells.size() > 2)
        EXPECT(pausedOff.shells[2] == ShellRole::Chosen);

    EXPECT(simulation.apply(Command::stop()).outcome == Outcome::Applied);
    const Snapshot stopped = simulation.snapshot();
    EXPECT(stopped.phase == RunPhase::Stopped);
    EXPECT(stopped.frame == 0);
    EXPECT(stopped.runId == 1);
    EXPECT(stopped.revision == 4);
    EXPECT(stopped.waves.empty());
    EXPECT(sameSnapshot(paused, pausedCopy));
    checkSnapshotSpec(paused, 1, 3, RunPhase::Paused, 61, 0.5, 2, true,
                      "paused retained after stop");

    EXPECT(simulation.apply(Command::start()).outcome == Outcome::Applied);
    const Snapshot newRun = simulation.snapshot();
    EXPECT(newRun.runId == 2);
    EXPECT(newRun.revision == 5);
    EXPECT(newRun.phase == RunPhase::Running);
    EXPECT(newRun.frame == 0);
    checkSnapshotSpec(paused, 1, 3, RunPhase::Paused, 61, 0.5, 2, true,
                      "paused retained after new run");
    EXPECT(sameSnapshot(paused, pausedCopy));
}

void checkResolutionEditRetention()
{
    auto created = Simulation::create(SimulationConfig{2, true}, 0.5);
    EXPECT(created.simulation.has_value());
    if (!created.simulation)
        return;
    Simulation simulation = std::move(*created.simulation);
    EXPECT(simulation.apply(Command::start()).outcome == Outcome::Applied);
    EXPECT(simulation.advance(61).outcome == Outcome::Applied);
    EXPECT(simulation.apply(Command::pause()).outcome == Outcome::Applied);
    const Snapshot before = simulation.snapshot();
    const auto beforeOff = chaos::simulation::classify(before, false);
    EXPECT(before.resolution == 2);
    EXPECT(before.waves.size() == 3);
    EXPECT(beforeOff.shells.size() == 3);

    EXPECT(simulation.apply(Command::setResolution(5)).outcome == Outcome::Applied);
    const Snapshot after = simulation.snapshot();
    const auto afterOff = chaos::simulation::classify(after, false);
    EXPECT(after.phase == RunPhase::Paused);
    EXPECT(after.frame == 61);
    EXPECT(after.av == before.av);
    EXPECT(after.resolution == 5);
    EXPECT(after.waves.size() == 6);
    EXPECT(afterOff.shells.size() == 6);
    // Old snapshot still classifies with its own N=2 wave resolutions.
    EXPECT(before.waves.size() == 3);
    for (const WaveGeometry &wave : before.waves)
        EXPECT(wave.resolution == 2);
    checkSnapshotSpec(before, 1, 3, RunPhase::Paused, 61, 0.5, 2, true,
                      "snapshot before resolution edit");
    checkSnapshotSpec(after, 1, 4, RunPhase::Paused, 61, 0.5, 5, true,
                      "snapshot after resolution edit");
    EXPECT(beforeOff.shells.size() == 3);
    EXPECT(afterOff.shells.size() == 6);
}

void checkSourcePhaseBoundaries()
{
    auto created = Simulation::create(SimulationConfig{2, true}, 0.5);
    EXPECT(created.simulation.has_value());
    if (!created.simulation)
        return;
    Simulation simulation = std::move(*created.simulation);
    EXPECT(simulation.apply(Command::start()).outcome == Outcome::Applied);
    Frame current = 0;
    for (const auto &boundary : fixtures::alternatingSourceBoundaries) {
        const Frame delta = boundary.frame - current;
        if (delta > 0) {
            const auto result = simulation.advance(delta);
            EXPECT(result.outcome == Outcome::Applied);
        }
        current = boundary.frame;
        const Snapshot snapshot = simulation.snapshot();
        const SourcePhase expectedPhase =
            boundary.phase == fixtures::FixtureSourcePhase::Visible
                ? SourcePhase::Visible
                : SourcePhase::Complementary;
        const SourceRole expectedRole =
            boundary.role == fixtures::FixtureSourceRole::Chosen ? SourceRole::Chosen
                                                                  : SourceRole::Paired;
        EXPECT(snapshot.frame == boundary.frame);
        EXPECT(snapshot.sourcePhase == expectedPhase);
        for (bool complementary : {false, true}) {
            const auto classification =
                chaos::simulation::classify(snapshot, complementary);
            EXPECT(classification.source == expectedRole);
            EXPECT(classification.source ==
                   oracleSourceRole(boundary.frame, true));
        }
    }

    // Alternation off: source is always Visible/Chosen.
    auto continuous = Simulation::create(SimulationConfig{1, false}, 0.0);
    EXPECT(continuous.simulation.has_value());
    if (!continuous.simulation)
        return;
    Simulation plain = std::move(*continuous.simulation);
    EXPECT(plain.apply(Command::start()).outcome == Outcome::Applied);
    Frame plainFrame = 0;
    for (Frame target : {Frame(0), Frame(59), Frame(60), Frame(61), Frame(119),
                         Frame(120), Frame(599), Frame(600)}) {
        if (target > plainFrame) {
            EXPECT(plain.advance(target - plainFrame).outcome == Outcome::Applied);
            plainFrame = target;
        }
        const Snapshot snapshot = plain.snapshot();
        EXPECT(snapshot.sourcePhase == SourcePhase::Visible);
        for (bool complementary : {false, true}) {
            const auto classification =
                chaos::simulation::classify(snapshot, complementary);
            EXPECT(classification.source == SourceRole::Chosen);
            for (ShellRole role : classification.shells)
                EXPECT(role == ShellRole::Chosen);
        }
    }
}

void checkFullMatrix()
{
    const std::vector<double> avValues{0.0, 0.5, 1.0, 2.0, 7.25};
    for (int resolution : {1, 2, 5, 10}) {
        for (bool alternating : {false, true}) {
            for (double av : avValues) {
                auto created = Simulation::create(SimulationConfig{resolution, alternating}, av);
                EXPECT(created.simulation.has_value());
                if (!created.simulation)
                    continue;
                Simulation simulation = std::move(*created.simulation);
                EXPECT(simulation.apply(Command::start()).outcome == Outcome::Applied);

                for (Frame frame = 0; frame <= 600; ++frame) {
                    const Snapshot snapshot = simulation.snapshot();
                    const RunPhase expectedPhase =
                        frame == 600 ? RunPhase::Held : RunPhase::Running;
                    const std::uint64_t expectedRevision = 1 + static_cast<std::uint64_t>(frame);
                    checkSnapshotSpec(snapshot, 1, expectedRevision, expectedPhase, frame, av,
                                      resolution, alternating, "full matrix");
                    if (frame < 600) {
                        const auto result = simulation.advance(1);
                        EXPECT(result.outcome == Outcome::Applied);
                        EXPECT(result.revision == expectedRevision + 1);
                    }
                }
                EXPECT(simulation.snapshot().phase == RunPhase::Held);
            }
        }
    }
}

void checkReferenceShellSamples()
{
    for (const auto &sample : fixtures::referenceShellSamples) {
        auto created = Simulation::create(
            SimulationConfig{sample.resolution, true}, sample.av);
        EXPECT(created.simulation.has_value());
        if (!created.simulation)
            continue;
        Simulation simulation = std::move(*created.simulation);
        EXPECT(simulation.apply(Command::start()).outcome == Outcome::Applied);
        EXPECT(simulation.advance(sample.frame).outcome == Outcome::Applied);
        const Snapshot snapshot = simulation.snapshot();
        const auto toProductionRole = [](fixtures::FixtureShellRole role) {
            switch (role) {
            case fixtures::FixtureShellRole::Chosen:
                return ShellRole::Chosen;
            case fixtures::FixtureShellRole::Paired:
                return ShellRole::Paired;
            case fixtures::FixtureShellRole::Hidden:
                break;
            }
            return ShellRole::Hidden;
        };
        const SourceRole expectedSourceRole =
            sample.sourceRole == fixtures::FixtureSourceRole::Chosen ? SourceRole::Chosen
                                                                     : SourceRole::Paired;
        const auto expectSource = [&](bool complementary) {
            const auto classification = chaos::simulation::classify(snapshot, complementary);
            EXPECT(classification.source == expectedSourceRole);
            EXPECT(classification.source ==
                   oracleSourceRole(snapshot.frame, snapshot.alternating));
            const auto &expected = complementary ? sample.displayOn : sample.displayOff;
            EXPECT(classification.shells.size() == expected.size());
            for (std::size_t index = 0;
                 index < classification.shells.size() && index < expected.size(); ++index) {
                EXPECT(classification.shells[index] == toProductionRole(expected[index]));
            }
        };
        expectSource(fixtures::referenceComplementaryDisplay);
        expectSource(!fixtures::referenceComplementaryDisplay);
    }
}

void checkEndpointCountsAndEdits()
{
    for (const auto &endpoint : fixtures::endpointCounts) {
        for (double av : {0.0, 0.5, 1.0, 2.0, 7.25}) {
            auto created =
                Simulation::create(SimulationConfig{endpoint.resolution, true}, av);
            EXPECT(created.simulation.has_value());
            if (!created.simulation)
                continue;
            Simulation simulation = std::move(*created.simulation);
            EXPECT(simulation.apply(Command::start()).outcome == Outcome::Applied);
            EXPECT(simulation.advance(600).outcome == Outcome::Applied);

            const Snapshot held = simulation.snapshot();
            EXPECT(held.phase == RunPhase::Held);
            EXPECT(held.frame == 600);
            EXPECT(held.sourcePhase == SourcePhase::Visible);
            EXPECT(near(held.sourceX, av * 10.0));
            EXPECT(held.waves.size() == endpoint.emitted);

            const auto off = chaos::simulation::classify(held, false);
            const auto on = chaos::simulation::classify(held, true);
            EXPECT(off.source == SourceRole::Chosen);
            EXPECT(on.source == SourceRole::Chosen);
            EXPECT(sameCounts(countRoles(off.shells), endpoint.displayOff));
            EXPECT(sameCounts(countRoles(on.shells), endpoint.displayOn));

            const Snapshot beforeEdit = held;
            const double newAv = 2.5;
            const auto edit = simulation.apply(Command::setAv(newAv));
            EXPECT(edit.outcome == Outcome::Applied);
            const Snapshot edited = simulation.snapshot();
            EXPECT(edited.phase == RunPhase::Held);
            EXPECT(edited.frame == 600);
            EXPECT(edited.resolution == endpoint.resolution);
            EXPECT(edited.waves.size() == endpoint.emitted);
            EXPECT(near(edited.sourceX, newAv * 10.0));
            EXPECT(sameCounts(countRoles(chaos::simulation::classify(edited, false).shells),
                              endpoint.displayOff));
            EXPECT(sameCounts(countRoles(chaos::simulation::classify(edited, true).shells),
                              endpoint.displayOn));
            for (std::size_t index = 0;
                 index < edited.waves.size() && index < beforeEdit.waves.size(); ++index) {
                EXPECT(edited.waves[index].emission == beforeEdit.waves[index].emission);
                EXPECT(near(edited.waves[index].radius, beforeEdit.waves[index].radius));
                const double emissionTime = double(beforeEdit.waves[index].emission) /
                                            double(endpoint.resolution);
                EXPECT(near(edited.waves[index].centerX, newAv * emissionTime));
                EXPECT(near(beforeEdit.waves[index].centerX, av * emissionTime));
            }
            // Same-frame AV edit leaves the retained snapshot untouched.
            EXPECT(sameSnapshot(beforeEdit, held));
            EXPECT(near(held.sourceX, av * 10.0));
            EXPECT(sameCounts(countRoles(chaos::simulation::classify(held, false).shells),
                              endpoint.displayOff));
            checkSnapshotSpec(beforeEdit, 1, 2, RunPhase::Held, 600, av, endpoint.resolution,
                              true, "retained before AV edit");
        }
    }
}

} // namespace

int main()
{
    checkOwnedSurvival();
    checkResolutionEditRetention();
    checkSourcePhaseBoundaries();
    checkReferenceShellSamples();
    checkFullMatrix();
    checkEndpointCountsAndEdits();

    if (failures != 0) {
        std::cerr << failures << " snapshot check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "snapshot-test: all checks passed\n";
    return EXIT_SUCCESS;
}
