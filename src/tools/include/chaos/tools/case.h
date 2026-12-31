// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace chaos::tools {

// Version of the deterministic machine-readable run report.
inline constexpr int reportFormatVersion = 1;

// Version of the deterministic scenario replay report and scenario-batch input
// document. T2 replay uses its own version so the T1 case report stays stable.
inline constexpr int replayReportFormatVersion = 1;
inline constexpr int scenarioBatchFormatVersion = 1;

// Hard engineering limits enforced for the whole input before execution.
inline constexpr std::size_t maxBatchCases = 256;
inline constexpr std::size_t maxCaseOperations = 2048;

enum class CommandKind { Start, Pause, Resume, Stop, SetAv, SetResolution, Advance };

// One explicit case command. SetAv uses `value`, SetResolution uses
// `resolution`, and Advance uses `frames`.
struct Command
{
    CommandKind kind = CommandKind::Start;
    double value = 0.0;
    int resolution = 1;
    std::int64_t frames = 0;

    static Command start() { return Command{CommandKind::Start}; }
    static Command pause() { return Command{CommandKind::Pause}; }
    static Command resume() { return Command{CommandKind::Resume}; }
    static Command stop() { return Command{CommandKind::Stop}; }
    static Command setAv(double av) { return Command{CommandKind::SetAv, av, 1, 0}; }
    static Command setResolution(int level)
    {
        return Command{CommandKind::SetResolution, 0.0, level, 0};
    }
    static Command advance(std::int64_t count)
    {
        return Command{CommandKind::Advance, 0.0, 1, count};
    }
};

// An explicit, self-contained case. It never reads desktop configuration.
struct Case
{
    std::string caseId;
    double initialAv = 0.0;
    int resolution = 1;
    bool alternating = false;
    bool complementaryDisplay = false;
    std::vector<Command> commands;
};

// Stable field/code validation diagnostic.
struct Diagnostic
{
    std::string field;
    std::string code;
};

enum class Outcome { Applied, Unchanged, Rejected };
enum class RunPhase { Stopped, Running, Paused, Held };
enum class SourcePhase { Visible, Complementary };
enum class SourceRole { Chosen, Paired };
enum class ShellRole { Chosen, Paired, Hidden };

struct WaveObservation
{
    std::int64_t emission = 0;
    double centerX = 0.0;
    double radius = 0.0;
    int resolution = 1;
    double emissionTime = 0.0;
};

// Full owned snapshot observation plus its semantic source and ordered shell
// roles. Complementary display only affects the classified roles.
struct Observation
{
    std::uint64_t runId = 0;
    std::uint64_t revision = 0;
    RunPhase phase = RunPhase::Stopped;
    std::int64_t frame = 0;
    double av = 0.0;
    int resolution = 1;
    bool alternating = false;
    SourcePhase sourcePhase = SourcePhase::Visible;
    double sourceX = 0.0;
    std::vector<WaveObservation> waves;
    SourceRole sourceRole = SourceRole::Chosen;
    std::vector<ShellRole> shellRoles;
};

// Result of one executed command, in receipt order.
struct Step
{
    std::size_t ordinal = 0;
    std::string command;
    Outcome outcome = Outcome::Applied;
    std::string reason;
    Observation observation;
};

struct RunResult
{
    int formatVersion = reportFormatVersion;
    std::string caseId;
    Observation initial;
    std::vector<Step> steps;
    std::vector<Diagnostic> diagnostics;
};

// Validates the whole case before creating a fresh production Simulation. On
// any diagnostic, no simulation is created and no command executes.
RunResult runCase(const Case &scenario);

// ---------------------------------------------------------------------------
// T2 ordered replay, comparison and bounded batches.

enum class DriveMode { Explicit, VirtualElapsed };
enum class FrameHandling { Drop, Slowdown };

// Continuous expectation with an explicit absolute tolerance. Both values must
// be finite and the tolerance must be nonnegative. The non-finite default
// tolerance makes an omitted tolerance fail validation instead of becoming an
// implicit exact comparison; always supply both fields.
struct ContinuousExpectation
{
    double value = 0.0;
    double absoluteTolerance = std::numeric_limits<double>::quiet_NaN();
};

// Optional expected fields for one ordered wave. Continuous values carry their
// own explicit absolute tolerances.
struct ExpectedWave
{
    std::optional<std::int64_t> emission;
    std::optional<ContinuousExpectation> centerX;
    std::optional<ContinuousExpectation> radius;
    std::optional<int> resolution;
    std::optional<ContinuousExpectation> emissionTime;
};

// Optional expected fields for one observation. Absent fields are not checked.
// Discrete fields compare exactly; continuous fields compare with their
// explicit absolute tolerance. The fixed comparison order is the declaration
// order below, followed by each wave field in declaration order.
struct ExpectedObservation
{
    std::optional<std::uint64_t> runId;
    std::optional<std::uint64_t> revision;
    std::optional<RunPhase> phase;
    std::optional<std::int64_t> frame;
    std::optional<ContinuousExpectation> av;
    std::optional<int> resolution;
    std::optional<bool> alternating;
    std::optional<SourcePhase> sourcePhase;
    std::optional<ContinuousExpectation> sourceX;
    std::optional<std::size_t> waveCount;
    std::optional<std::vector<ExpectedWave>> waves;
    std::optional<SourceRole> sourceRole;
    std::optional<std::vector<ShellRole>> shellRoles;
};

enum class OperationKind { Command, ElapsedSample, Checkpoint };

// One ordered scenario operation. Each operation counts once toward the
// 2,048-operation case limit regardless of frame count or checkpoint field
// count.
struct Operation
{
    OperationKind kind = OperationKind::Command;
    Command command;
    std::int64_t elapsedNanoseconds = 0;
    ExpectedObservation expectation;

    static Operation fromCommand(Command value)
    {
        Operation operation;
        operation.kind = OperationKind::Command;
        operation.command = value;
        return operation;
    }
    static Operation fromElapsed(std::int64_t nanoseconds)
    {
        Operation operation;
        operation.kind = OperationKind::ElapsedSample;
        operation.elapsedNanoseconds = nanoseconds;
        return operation;
    }
    static Operation fromCheckpoint(ExpectedObservation value)
    {
        Operation operation;
        operation.kind = OperationKind::Checkpoint;
        operation.expectation = std::move(value);
        return operation;
    }
};

// One self-contained replay case. Explicit drive uses commands (including
// Advance); virtual-elapsed drive uses cumulative active elapsed samples and
// rejects Advance commands.
struct Scenario
{
    std::string caseId;
    DriveMode drive = DriveMode::Explicit;
    FrameHandling frameHandling = FrameHandling::Drop;
    double initialAv = 0.0;
    int resolution = 1;
    bool alternating = false;
    bool complementaryDisplay = false;
    std::vector<Operation> operations;
};

struct Batch
{
    std::vector<Scenario> cases;
};

// First mismatch in fixed field order. `field` is relative to the nearest
// checkpoint or comparison root (for example `shellRoles[1]`), and
// `hasTolerance` reports whether an explicit absolute tolerance applied.
struct Divergence
{
    std::string caseId;
    std::string field;
    std::string expected;
    std::string actual;
    bool hasTolerance = false;
    double tolerance = 0.0;
};

struct CompareResult
{
    bool matched = true;
    Divergence divergence;
    std::vector<Diagnostic> diagnostics;
};

// Validates the expected/actual observations for finiteness and compares in
// fixed field order. Non-finite values or invalid tolerances are rejected as
// diagnostics instead of mismatches.
CompareResult compare(const ExpectedObservation &expected, const Observation &actual);

struct CheckpointResult
{
    std::size_t ordinal = 0;
    std::size_t checkpointIndex = 0;
    ExpectedObservation expected;
    Observation actual;
    bool passed = true;
    Divergence divergence;
};

// Result of one executed scenario operation.
struct OperationResult
{
    std::size_t ordinal = 0;
    OperationKind kind = OperationKind::Command;
    std::string command;
    Outcome outcome = Outcome::Applied;
    std::string reason;
    std::int64_t elapsedNanoseconds = 0;
    std::int64_t framesAdvanced = 0;
    Observation observation;
    std::optional<CheckpointResult> checkpoint;
};

struct ScenarioResult
{
    std::string caseId;
    DriveMode drive = DriveMode::Explicit;
    FrameHandling frameHandling = FrameHandling::Drop;
    bool passed = true;
    Observation initial;
    std::vector<OperationResult> operations;
    std::size_t executedOperations = 0;
    std::optional<Divergence> firstDivergence;
    std::vector<Diagnostic> diagnostics;
};

struct BatchResult
{
    int formatVersion = replayReportFormatVersion;
    bool passed = true;
    std::vector<ScenarioResult> cases;
    std::vector<Diagnostic> diagnostics;
    std::optional<Divergence> firstDivergence;
    std::size_t executedCases = 0;
    std::size_t executedOperations = 0;
};

// Decoded scenario-batch document. `batch` is empty whenever `diagnostics` is
// non-empty. The decoder applies the same limits and domain validation as
// runBatch in addition to strict JSON schema checks.
struct ScenarioDocumentResult
{
    Batch batch;
    std::vector<Diagnostic> diagnostics;
};

// Validates the whole scenario before creating a Simulation. On any diagnostic
// no simulation is created and no operation executes.
ScenarioResult runScenario(const Scenario &scenario);

// Validates the whole batch (case and operation limits, every scenario domain
// and drive/operation combination) before creating any Simulation. Assertion
// failures do not stop later cases; each case runs on fresh state.
BatchResult runBatch(const Batch &batch);

// Strictly decodes a versioned scenario-batch JSON document from bytes.
ScenarioDocumentResult decodeScenarioBatch(std::string_view bytes);

} // namespace chaos::tools
