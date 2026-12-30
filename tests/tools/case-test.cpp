// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/tools/case.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {

using namespace chaos::tools;

int failures = 0;

void expect(bool condition, const char *expression, int line)
{
    if (condition)
        return;
    ++failures;
    std::cerr << "case-test.cpp:" << line << ": check failed: " << expression << '\n';
}

void expectNear(double actual, double expected, double tolerance, const char *label, int line)
{
    if (std::isfinite(actual) && std::abs(actual - expected) <= tolerance)
        return;
    ++failures;
    std::cerr << "case-test.cpp:" << line << ": " << label << " actual=" << actual
              << " expected=" << expected << " tolerance=" << tolerance << '\n';
}

#define EXPECT(condition) expect((condition), #condition, __LINE__)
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
        if (a.emission != b.emission || a.centerX != b.centerX || a.radius != b.radius ||
            a.resolution != b.resolution || a.emissionTime != b.emissionTime)
            return false;
    }
    return true;
}

bool sameResult(const RunResult &left, const RunResult &right)
{
    if (left.formatVersion != right.formatVersion || left.caseId != right.caseId ||
        !sameObservation(left.initial, right.initial) ||
        left.steps.size() != right.steps.size() ||
        left.diagnostics.size() != right.diagnostics.size())
        return false;
    for (std::size_t index = 0; index < left.steps.size(); ++index) {
        const Step &a = left.steps[index];
        const Step &b = right.steps[index];
        if (a.ordinal != b.ordinal || a.command != b.command || a.outcome != b.outcome ||
            a.reason != b.reason || !sameObservation(a.observation, b.observation))
            return false;
    }
    for (std::size_t index = 0; index < left.diagnostics.size(); ++index) {
        if (left.diagnostics[index].field != right.diagnostics[index].field ||
            left.diagnostics[index].code != right.diagnostics[index].code)
            return false;
    }
    return true;
}

Case referenceCase()
{
    Case scenario;
    scenario.caseId = "reference";
    scenario.initialAv = 0.5;
    scenario.resolution = 2;
    scenario.alternating = true;
    scenario.complementaryDisplay = false;
    scenario.commands = {
        Command::start(), Command::advance(60), Command::advance(1), Command::pause(),
        Command::setAv(1.0), Command::setResolution(5), Command::resume(),
        Command::advance(539),
    };
    return scenario;
}

void expectDiagnostic(const RunResult &result, const std::string &field, const std::string &code,
                      int line)
{
    const bool found = std::any_of(result.diagnostics.begin(), result.diagnostics.end(),
                                   [&](const Diagnostic &diagnostic) {
                                       return diagnostic.field == field && diagnostic.code == code;
                                   });
    if (found)
        return;
    ++failures;
    std::cerr << "case-test.cpp:" << line << ": missing diagnostic " << field << "/" << code
              << " (got " << result.diagnostics.size() << ")\n";
    for (const Diagnostic &diagnostic : result.diagnostics)
        std::cerr << "  " << diagnostic.field << ": " << diagnostic.code << '\n';
}

#define EXPECT_DIAGNOSTIC(result, field, code) \
    expectDiagnostic((result), (field), (code), __LINE__)

void checkGeometry(const Observation &observation)
{
    EXPECT(observation.waves.size() == observation.shellRoles.size());
    EXPECT_NEAR(observation.sourceX, observation.av * (double(observation.frame) / 60.0), 1e-12);
    for (std::size_t index = 0; index < observation.waves.size(); ++index) {
        const WaveObservation &wave = observation.waves[index];
        EXPECT(wave.emission == static_cast<std::int64_t>(index));
        EXPECT(wave.resolution == observation.resolution);
        EXPECT(wave.radius > 0.0);
        EXPECT_NEAR(wave.emissionTime,
                    double(wave.emission) / double(observation.resolution), 1e-12);
        EXPECT_NEAR(wave.centerX, observation.av * wave.emissionTime, 1e-12);
    }
}

void checkReferenceCase()
{
    const RunResult result = runCase(referenceCase());
    EXPECT(result.formatVersion == 1);
    EXPECT(result.caseId == "reference");
    EXPECT(result.diagnostics.empty());
    EXPECT(result.steps.size() == 8);

    EXPECT(result.initial.runId == 0);
    EXPECT(result.initial.revision == 0);
    EXPECT(result.initial.phase == RunPhase::Stopped);
    EXPECT(result.initial.frame == 0);
    EXPECT(result.initial.av == 0.5);
    EXPECT(result.initial.resolution == 2);
    EXPECT(result.initial.alternating);
    EXPECT(result.initial.sourcePhase == SourcePhase::Visible);
    EXPECT(result.initial.sourceX == 0.0);
    EXPECT(result.initial.waves.empty());
    EXPECT(result.initial.sourceRole == SourceRole::Chosen);
    EXPECT(result.initial.shellRoles.empty());
    checkGeometry(result.initial);

    const std::vector<std::string> expectedCommands{
        "start", "advance 60", "advance 1", "pause",
        "set-av 1", "set-resolution 5", "resume", "advance 539",
    };
    for (std::size_t index = 0; index < result.steps.size(); ++index) {
        EXPECT(result.steps[index].ordinal == index);
        EXPECT(result.steps[index].command == expectedCommands[index]);
        EXPECT(result.steps[index].outcome == Outcome::Applied);
        EXPECT(result.steps[index].reason.empty());
        checkGeometry(result.steps[index].observation);
    }

    const Observation &after60 = result.steps[1].observation;
    EXPECT(after60.runId == 1);
    EXPECT(after60.revision == 2);
    EXPECT(after60.phase == RunPhase::Running);
    EXPECT(after60.frame == 60);
    EXPECT(after60.sourcePhase == SourcePhase::Complementary);
    EXPECT(after60.sourceRole == SourceRole::Paired);
    EXPECT(after60.waves.size() == 2);
    EXPECT(after60.shellRoles == std::vector<ShellRole>({ShellRole::Chosen, ShellRole::Chosen}));
    EXPECT_NEAR(after60.sourceX, 0.5, 1e-12);

    const Observation &after61 = result.steps[2].observation;
    EXPECT(after61.revision == 3);
    EXPECT(after61.frame == 61);
    EXPECT(after61.sourcePhase == SourcePhase::Complementary);
    EXPECT(after61.sourceRole == SourceRole::Paired);
    EXPECT(after61.waves.size() == 3);
    EXPECT(after61.waves[2].emission == 2);
    EXPECT(after61.waves[2].radius > 0.0);
    EXPECT(after61.shellRoles ==
           std::vector<ShellRole>({ShellRole::Chosen, ShellRole::Chosen, ShellRole::Chosen}));
    EXPECT_NEAR(after61.sourceX, 61.0 / 120.0, 1e-12);

    const Observation &paused = result.steps[3].observation;
    EXPECT(paused.phase == RunPhase::Paused);
    EXPECT(paused.frame == 61);
    EXPECT(paused.revision == 4);

    const Observation &afterAv = result.steps[4].observation;
    EXPECT(afterAv.phase == RunPhase::Paused);
    EXPECT(afterAv.frame == 61);
    EXPECT(afterAv.revision == 5);
    EXPECT(afterAv.av == 1.0);
    EXPECT_NEAR(afterAv.sourceX, 61.0 / 60.0, 1e-12);
    EXPECT(afterAv.waves.size() == 3);
    EXPECT_NEAR(afterAv.waves[2].centerX, 1.0, 1e-12);

    const Observation &afterResolution = result.steps[5].observation;
    EXPECT(afterResolution.phase == RunPhase::Paused);
    EXPECT(afterResolution.frame == 61);
    EXPECT(afterResolution.revision == 6);
    EXPECT(afterResolution.resolution == 5);
    EXPECT(afterResolution.waves.size() == 6);
    EXPECT(afterResolution.shellRoles ==
           std::vector<ShellRole>(6, ShellRole::Chosen));

    const Observation &resumed = result.steps[6].observation;
    EXPECT(resumed.phase == RunPhase::Running);
    EXPECT(resumed.frame == 61);
    EXPECT(resumed.revision == 7);

    const Observation &held = result.steps[7].observation;
    EXPECT(held.runId == 1);
    EXPECT(held.revision == 8);
    EXPECT(held.phase == RunPhase::Held);
    EXPECT(held.frame == 600);
    EXPECT(held.av == 1.0);
    EXPECT(held.resolution == 5);
    EXPECT(held.alternating);
    EXPECT(held.sourcePhase == SourcePhase::Visible);
    EXPECT(held.sourceRole == SourceRole::Chosen);
    EXPECT_NEAR(held.sourceX, 10.0, 1e-12);
    EXPECT(held.waves.size() == 50);
    EXPECT(held.shellRoles.size() == 50);
    const std::size_t chosen =
        std::count(held.shellRoles.begin(), held.shellRoles.end(), ShellRole::Chosen);
    const std::size_t paired =
        std::count(held.shellRoles.begin(), held.shellRoles.end(), ShellRole::Paired);
    const std::size_t hidden =
        std::count(held.shellRoles.begin(), held.shellRoles.end(), ShellRole::Hidden);
    EXPECT(chosen == 30);
    EXPECT(paired == 0);
    EXPECT(hidden == 20);
}

void checkFreshness()
{
    const RunResult first = runCase(referenceCase());
    const RunResult second = runCase(referenceCase());
    EXPECT(sameResult(first, second));
    EXPECT(first.initial.runId == 0);
    EXPECT(first.initial.revision == 0);

    Case other;
    other.caseId = "other";
    other.initialAv = 0.75;
    other.resolution = 10;
    other.alternating = false;
    other.commands = {Command::setAv(1.5), Command::start(), Command::advance(1)};
    const RunResult otherResult = runCase(other);
    EXPECT(otherResult.diagnostics.empty());
    EXPECT(otherResult.initial.runId == 0);
    EXPECT(otherResult.initial.revision == 0);
    EXPECT(otherResult.steps.size() == 3);
    EXPECT(otherResult.steps[0].observation.runId == 0);
    EXPECT(otherResult.steps[0].observation.revision == 1);
    EXPECT(otherResult.steps[0].outcome == Outcome::Applied);
    EXPECT(otherResult.steps[1].observation.runId == 1);
    EXPECT(otherResult.steps[1].observation.revision == 2);
    EXPECT(otherResult.steps[2].observation.revision == 3);

    // A later call must not inherit runId/revision from an earlier run.
    const RunResult third = runCase(referenceCase());
    EXPECT(sameResult(first, third));
}

void checkValidation()
{
    const std::vector<std::string> invalidCaseIds{
        std::string("bad\xff", 4),
        std::string("\xc0\xaf", 2),
        std::string("\xed\xa0\x80", 3),
        std::string("\xf4\x90\x80\x80", 4),
    };
    for (const std::string &caseId : invalidCaseIds) {
        Case scenario = referenceCase();
        scenario.caseId = caseId;
        const RunResult result = runCase(scenario);
        EXPECT(result.steps.empty());
        EXPECT(result.diagnostics.size() == 1);
        EXPECT_DIAGNOSTIC(result, "caseId", "invalid-utf8");
    }
    for (const char *caseId : {"caf\xc3\xa9", "\xf0\x9f\x98\x80"}) {
        Case scenario = referenceCase();
        scenario.caseId = caseId;
        const RunResult result = runCase(scenario);
        EXPECT(result.diagnostics.empty());
    }

    const std::vector<double> invalidAv{
        std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity(),
        -std::numeric_limits<double>::infinity(),
        -1.0,
        -1e-12,
        -std::numeric_limits<double>::max(),
        std::numeric_limits<double>::max(),
    };
    for (double av : invalidAv) {
        Case scenario;
        scenario.caseId = "invalid-initial-av";
        scenario.initialAv = av;
        scenario.resolution = 2;
        scenario.alternating = true;
        scenario.commands = {Command::start(), Command::advance(60)};
        const RunResult result = runCase(scenario);
        EXPECT(result.formatVersion == 1);
        EXPECT(result.caseId == "invalid-initial-av");
        EXPECT(result.steps.empty());
        EXPECT(result.diagnostics.size() == 1);
        EXPECT_DIAGNOSTIC(result, "initial.av", "invalid-av");
        EXPECT(result.initial.runId == 0);
        EXPECT(result.initial.revision == 0);
        EXPECT(result.initial.phase == RunPhase::Stopped);
    }

    const std::vector<int> invalidInitialResolution{0, 3, 4, 6, 7, 11, -2, 100};
    for (int resolution : invalidInitialResolution) {
        Case scenario;
        scenario.initialAv = 0.5;
        scenario.resolution = resolution;
        scenario.commands = {Command::start()};
        const RunResult result = runCase(scenario);
        EXPECT(result.steps.empty());
        EXPECT(result.diagnostics.size() == 1);
        EXPECT_DIAGNOSTIC(result, "initial.resolution", "invalid-resolution");
    }

    for (int resolution : {1, 2, 5, 10}) {
        Case scenario;
        scenario.initialAv = 0.5;
        scenario.resolution = resolution;
        scenario.alternating = false;
        const RunResult result = runCase(scenario);
        EXPECT(result.diagnostics.empty());
        EXPECT(result.initial.resolution == resolution);
    }

    for (double av : {0.0, 0.5, 7.25}) {
        Case scenario;
        scenario.initialAv = av;
        scenario.resolution = 2;
        scenario.alternating = false;
        const RunResult result = runCase(scenario);
        EXPECT(result.diagnostics.empty());
        EXPECT(result.initial.av == av);
    }

    // Valid commands before an invalid one must not execute.
    {
        Case scenario = referenceCase();
        scenario.commands = {Command::start(), Command::advance(60), Command::setAv(-2.0)};
        const RunResult result = runCase(scenario);
        EXPECT(result.steps.empty());
        EXPECT(result.diagnostics.size() == 1);
        EXPECT_DIAGNOSTIC(result, "commands[2].value", "invalid-av");
    }
    {
        Case scenario = referenceCase();
        scenario.commands = {Command::start(),
                             Command::setAv(std::numeric_limits<double>::max())};
        const RunResult result = runCase(scenario);
        EXPECT(result.steps.empty());
        EXPECT(result.diagnostics.size() == 1);
        EXPECT_DIAGNOSTIC(result, "commands[1].value", "invalid-av");
    }

    const std::vector<int> invalidCommandResolution{0, 1, 3, 4, 6, 7, 11, -2, 100};
    for (int resolution : invalidCommandResolution) {
        Case scenario;
        scenario.initialAv = 0.5;
        scenario.resolution = 2;
        scenario.commands = {Command::start(), Command::setResolution(resolution)};
        const RunResult result = runCase(scenario);
        EXPECT(result.steps.empty());
        EXPECT(result.diagnostics.size() == 1);
        EXPECT_DIAGNOSTIC(result, "commands[1].resolution", "invalid-resolution");
    }

    for (int resolution : {2, 5, 10}) {
        Case scenario;
        scenario.initialAv = 0.5;
        scenario.resolution = 2;
        scenario.commands = {Command::setResolution(resolution)};
        const RunResult result = runCase(scenario);
        EXPECT(result.diagnostics.empty());
    }

    const std::vector<std::int64_t> invalidCounts{0, -1, -1000};
    for (std::int64_t count : invalidCounts) {
        Case scenario;
        scenario.initialAv = 0.5;
        scenario.resolution = 2;
        scenario.commands = {Command::start(), Command::advance(60), Command::advance(count)};
        const RunResult result = runCase(scenario);
        EXPECT(result.steps.empty());
        EXPECT(result.diagnostics.size() == 1);
        EXPECT_DIAGNOSTIC(result, "commands[2].frames", "invalid-count");
    }

    {
        Case scenario = referenceCase();
        scenario.commands = {
            Command::start(),
            Command{static_cast<CommandKind>(99), 0.0, 1, 0},
        };
        const RunResult result = runCase(scenario);
        EXPECT(result.steps.empty());
        EXPECT(result.diagnostics.size() == 1);
        EXPECT_DIAGNOSTIC(result, "commands[1]", "invalid-command");
    }

    // Whole-case validation reports both initial and command diagnostics in order.
    {
        Case scenario;
        scenario.caseId = "multiple";
        scenario.initialAv = -1.0;
        scenario.resolution = 3;
        scenario.commands = {
            Command::setAv(-2.0),
            Command::setResolution(1),
            Command::advance(0),
        };
        const RunResult result = runCase(scenario);
        EXPECT(result.steps.empty());
        EXPECT(result.diagnostics.size() == 5);
        EXPECT_DIAGNOSTIC(result, "initial.resolution", "invalid-resolution");
        EXPECT_DIAGNOSTIC(result, "initial.av", "invalid-av");
        EXPECT_DIAGNOSTIC(result, "commands[0].value", "invalid-av");
        EXPECT_DIAGNOSTIC(result, "commands[1].resolution", "invalid-resolution");
        EXPECT_DIAGNOSTIC(result, "commands[2].frames", "invalid-count");
    }
}

void checkOutcomes()
{
    Case scenario;
    scenario.caseId = "outcomes";
    scenario.initialAv = 0.5;
    scenario.resolution = 2;
    scenario.alternating = false;
    scenario.commands = {
        Command::pause(),        // rejected wrong-phase
        Command::start(),        // applied
        Command::start(),        // rejected wrong-phase
        Command::stop(),         // applied
        Command::stop(),         // unchanged
        Command::setAv(0.5),     // unchanged
        Command::setResolution(2), // unchanged
    };
    const RunResult result = runCase(scenario);
    EXPECT(result.diagnostics.empty());
    EXPECT(result.steps.size() == 7);

    EXPECT(result.steps[0].outcome == Outcome::Rejected);
    EXPECT(result.steps[0].reason == "wrong-phase");
    EXPECT(result.steps[0].observation.revision == 0);
    EXPECT(result.steps[0].observation.phase == RunPhase::Stopped);

    EXPECT(result.steps[1].outcome == Outcome::Applied);
    EXPECT(result.steps[1].reason.empty());
    EXPECT(result.steps[1].observation.runId == 1);
    EXPECT(result.steps[1].observation.revision == 1);
    EXPECT(result.steps[1].observation.phase == RunPhase::Running);

    EXPECT(result.steps[2].outcome == Outcome::Rejected);
    EXPECT(result.steps[2].reason == "wrong-phase");
    EXPECT(result.steps[2].observation.revision == 1);

    EXPECT(result.steps[3].outcome == Outcome::Applied);
    EXPECT(result.steps[3].observation.phase == RunPhase::Stopped);
    EXPECT(result.steps[3].observation.frame == 0);
    EXPECT(result.steps[3].observation.revision == 2);

    EXPECT(result.steps[4].outcome == Outcome::Unchanged);
    EXPECT(result.steps[4].reason.empty());
    EXPECT(result.steps[4].observation.revision == 2);

    EXPECT(result.steps[5].outcome == Outcome::Unchanged);
    EXPECT(result.steps[5].observation.revision == 2);

    EXPECT(result.steps[6].outcome == Outcome::Unchanged);
    EXPECT(result.steps[6].observation.revision == 2);

    // Advance saturates at Held/600.
    Case saturation;
    saturation.initialAv = 1.0;
    saturation.resolution = 5;
    saturation.alternating = true;
    saturation.commands = {Command::start(), Command::advance(700)};
    const RunResult saturated = runCase(saturation);
    EXPECT(saturated.diagnostics.empty());
    EXPECT(saturated.steps[1].outcome == Outcome::Applied);
    EXPECT(saturated.steps[1].observation.phase == RunPhase::Held);
    EXPECT(saturated.steps[1].observation.frame == 600);
    EXPECT(saturated.steps[1].observation.waves.size() == 50);
    EXPECT(saturated.steps[1].observation.revision == 2);
}

void checkClassificationFlags()
{
    // Alternation off: every source and shell is Chosen regardless of display.
    for (bool complementary : {false, true}) {
        Case scenario;
        scenario.caseId = "alternation-off";
        scenario.initialAv = 0.5;
        scenario.resolution = 2;
        scenario.alternating = false;
        scenario.complementaryDisplay = complementary;
        scenario.commands = {Command::start(), Command::advance(61)};
        const RunResult result = runCase(scenario);
        EXPECT(result.diagnostics.empty());
        const Observation &observation = result.steps[1].observation;
        EXPECT(observation.sourcePhase == SourcePhase::Visible);
        EXPECT(observation.sourceRole == SourceRole::Chosen);
        EXPECT(observation.shellRoles ==
               std::vector<ShellRole>(observation.waves.size(), ShellRole::Chosen));
    }

    // Alternation on, complementary display on: frame 60 all Chosen; frame 61
    // index 2 belongs to the odd impulse and is Paired.
    {
        Case scenario;
        scenario.caseId = "complementary-on";
        scenario.initialAv = 0.5;
        scenario.resolution = 2;
        scenario.alternating = true;
        scenario.complementaryDisplay = true;
        scenario.commands = {Command::start(), Command::advance(60), Command::advance(1)};
        const RunResult result = runCase(scenario);
        EXPECT(result.diagnostics.empty());
        const Observation &frame60 = result.steps[1].observation;
        EXPECT(frame60.sourceRole == SourceRole::Paired);
        EXPECT(frame60.shellRoles ==
               std::vector<ShellRole>({ShellRole::Chosen, ShellRole::Chosen}));
        const Observation &frame61 = result.steps[2].observation;
        EXPECT(frame61.sourceRole == SourceRole::Paired);
        EXPECT(frame61.shellRoles ==
               std::vector<ShellRole>({ShellRole::Chosen, ShellRole::Chosen, ShellRole::Paired}));
    }

    // Alternation on, complementary display off: frame 61 index 2 is a shared
    // boundary and therefore Chosen even though its impulse is odd.
    {
        Case scenario;
        scenario.caseId = "complementary-off";
        scenario.initialAv = 0.5;
        scenario.resolution = 2;
        scenario.alternating = true;
        scenario.complementaryDisplay = false;
        scenario.commands = {Command::start(), Command::advance(61)};
        const RunResult result = runCase(scenario);
        EXPECT(result.diagnostics.empty());
        const Observation &frame61 = result.steps[1].observation;
        EXPECT(frame61.shellRoles ==
               std::vector<ShellRole>({ShellRole::Chosen, ShellRole::Chosen, ShellRole::Chosen}));
    }
}

} // namespace

int main()
{
    checkReferenceCase();
    checkFreshness();
    checkValidation();
    checkOutcomes();
    checkClassificationFlags();

    if (failures != 0) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "case-test: all checks passed\n";
    return 0;
}
