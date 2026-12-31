// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/tools/case.h"

#include "shared.h"

#include "chaos/simulation/schedule.h"
#include "chaos/simulation/simulation.h"
#include "chaos/simulation/snapshot.h"

#include <chrono>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace chaos::tools {
namespace detail {

bool validDriveMode(DriveMode mode)
{
    switch (mode) {
    case DriveMode::Explicit:
    case DriveMode::VirtualElapsed:
        return true;
    }
    return false;
}

bool validFrameHandling(FrameHandling handling)
{
    switch (handling) {
    case FrameHandling::Drop:
    case FrameHandling::Slowdown:
        return true;
    }
    return false;
}

std::string operationField(std::size_t index)
{
    return "operations[" + std::to_string(index) + "]";
}

std::vector<Diagnostic> validateOneScenario(const Scenario &scenario)
{
    std::vector<Diagnostic> diagnostics;
    if (!validUtf8(scenario.caseId))
        diagnostics.push_back(diagnosticFor("caseId", "invalid-utf8"));
    if (!validDriveMode(scenario.drive))
        diagnostics.push_back(diagnosticFor("drive", "invalid-drive"));
    if (!validFrameHandling(scenario.frameHandling))
        diagnostics.push_back(diagnosticFor("frameHandling", "invalid-frame-handling"));

    const std::vector<Diagnostic> initialDiagnostics =
        validateInitialSettings(scenario.initialAv, scenario.resolution,
                                scenario.alternating, "initial.");
    diagnostics.insert(diagnostics.end(), initialDiagnostics.begin(),
                       initialDiagnostics.end());

    if (scenario.operations.size() > maxCaseOperations) {
        diagnostics.push_back(
            diagnosticFor("operations", "too-many-operations"));
        return diagnostics;
    }
    for (std::size_t index = 0; index < scenario.operations.size(); ++index) {
        const Operation &operation = scenario.operations[index];
        const std::string field = operationField(index);
        switch (operation.kind) {
        case OperationKind::Command:
            validateCommand(operation.command, field, diagnostics);
            if (scenario.drive == DriveMode::VirtualElapsed &&
                operation.command.kind == CommandKind::Advance) {
                diagnostics.push_back(diagnosticFor(field + ".command", "invalid-drive"));
            }
            break;
        case OperationKind::ElapsedSample:
            if (operation.elapsedNanoseconds < 0)
                diagnostics.push_back(
                    diagnosticFor(field + ".elapsedNanoseconds", "invalid-elapsed"));
            if (scenario.drive == DriveMode::Explicit)
                diagnostics.push_back(
                    diagnosticFor(field + ".elapsedNanoseconds", "invalid-drive"));
            break;
        case OperationKind::Checkpoint:
            validateExpectedObservation(operation.expectation,
                                        field + ".checkpoint.expect.", diagnostics);
            break;
        default:
            diagnostics.push_back(diagnosticFor(field, "invalid-operation"));
            break;
        }
    }
    return diagnostics;
}

std::string prefixedField(const std::string &prefix, const std::string &field)
{
    if (field.empty())
        return prefix;
    if (prefix.empty())
        return field;
    return prefix + "." + field;
}

ScenarioResult executeScenario(const Scenario &scenario)
{
    ScenarioResult result;
    result.caseId = scenario.caseId;
    result.drive = scenario.drive;
    result.frameHandling = scenario.frameHandling;

    simulation::SimulationConfig config;
    config.resolution = scenario.resolution;
    config.alternatingExistence = scenario.alternating;
    simulation::SimulationCreateResult created =
        simulation::Simulation::create(config, scenario.initialAv);
    if (!created.simulation) {
        for (const simulation::SimulationDiagnostic &diagnostic : created.diagnostics) {
            result.diagnostics.push_back(
                diagnosticFor("initial." + diagnostic.field, diagnostic.code));
        }
        result.passed = false;
        return result;
    }

    simulation::Simulation &simulation = *created.simulation;
    result.initial = observe(simulation.snapshot(), scenario.complementaryDisplay);
    simulation::FrameSchedule schedule(
        toSimulationFrameHandling(scenario.frameHandling));

    std::size_t checkpointIndex = 0;
    for (std::size_t index = 0; index < scenario.operations.size(); ++index) {
        const Operation &operation = scenario.operations[index];
        OperationResult operationResult;
        operationResult.ordinal = index;
        operationResult.kind = operation.kind;

        if (operation.kind == OperationKind::Command) {
            const simulation::Frame previousFrame = simulation.snapshot().frame;
            simulation::ApplyResult applied;
            if (operation.command.kind == CommandKind::Advance)
                applied = simulation.advance(operation.command.frames);
            else
                applied = simulation.apply(toSimulationCommand(operation.command));
            if (operation.command.kind == CommandKind::Start &&
                applied.outcome == simulation::Outcome::Applied) {
                schedule = simulation::FrameSchedule(
                    toSimulationFrameHandling(scenario.frameHandling));
            }
            operationResult.command = commandText(operation.command);
            operationResult.outcome = mapOutcome(applied.outcome);
            operationResult.reason = applied.reason;
            operationResult.observation =
                observe(simulation.snapshot(), scenario.complementaryDisplay);
            if (operation.command.kind == CommandKind::Advance &&
                applied.outcome == simulation::Outcome::Applied) {
                operationResult.framesAdvanced =
                    operationResult.observation.frame - previousFrame;
            }
        } else if (operation.kind == OperationKind::ElapsedSample) {
            operationResult.elapsedNanoseconds = operation.elapsedNanoseconds;
            operationResult.outcome = Outcome::Unchanged;
            const simulation::Snapshot before = simulation.snapshot();
            if (before.phase == simulation::RunPhase::Running) {
                const simulation::Frame dueFrames = schedule.due(
                    before.frame,
                    std::chrono::nanoseconds{operation.elapsedNanoseconds});
                if (dueFrames > 0) {
                    const simulation::ApplyResult applied =
                        simulation.advance(dueFrames);
                    operationResult.outcome = mapOutcome(applied.outcome);
                    operationResult.reason = applied.reason;
                    if (applied.outcome == simulation::Outcome::Applied)
                        operationResult.framesAdvanced = dueFrames;
                }
            }
            operationResult.observation =
                observe(simulation.snapshot(), scenario.complementaryDisplay);
        } else if (operation.kind == OperationKind::Checkpoint) {
            const Observation actual =
                observe(simulation.snapshot(), scenario.complementaryDisplay);
            CompareResult compared = compare(operation.expectation, actual);
            if (!compared.diagnostics.empty()) {
                for (const Diagnostic &diagnostic : compared.diagnostics) {
                    result.diagnostics.push_back(diagnosticFor(
                        prefixedField(operationField(index) + ".checkpoint",
                                      diagnostic.field),
                        diagnostic.code));
                }
                result.passed = false;
                result.executedOperations = index;
                return result;
            }
            CheckpointResult checkpoint;
            checkpoint.ordinal = index;
            checkpoint.checkpointIndex = checkpointIndex;
            checkpoint.expected = operation.expectation;
            checkpoint.actual = actual;
            checkpoint.passed = compared.matched;
            if (!compared.matched) {
                checkpoint.divergence = compared.divergence;
                checkpoint.divergence.caseId = scenario.caseId;
                checkpoint.divergence.field = prefixedField(
                    "checkpoint[" + std::to_string(checkpointIndex) + "]",
                    compared.divergence.field);
            }
            operationResult.observation = actual;
            operationResult.outcome =
                compared.matched ? Outcome::Applied : Outcome::Rejected;
            operationResult.checkpoint = checkpoint;
            result.operations.push_back(operationResult);
            ++checkpointIndex;
            if (!compared.matched) {
                result.passed = false;
                result.firstDivergence = checkpoint.divergence;
                result.executedOperations = result.operations.size();
                return result;
            }
            continue;
        } else {
            continue;
        }

        result.operations.push_back(std::move(operationResult));
    }

    result.executedOperations = result.operations.size();
    result.passed = true;
    return result;
}

std::vector<Diagnostic> validateScenario(const Scenario &scenario)
{
    return validateOneScenario(scenario);
}

std::vector<Diagnostic> validateBatch(const Batch &batch)
{
    std::vector<Diagnostic> diagnostics;
    if (batch.cases.size() > maxBatchCases) {
        diagnostics.push_back(diagnosticFor("cases", "too-many-cases"));
        return diagnostics;
    }
    for (std::size_t index = 0; index < batch.cases.size(); ++index) {
        const std::vector<Diagnostic> caseDiagnostics =
            validateOneScenario(batch.cases[index]);
        const std::string prefix = "cases[" + std::to_string(index) + "]";
        for (const Diagnostic &diagnostic : caseDiagnostics) {
            diagnostics.push_back(diagnosticFor(prefixedField(prefix, diagnostic.field),
                                                diagnostic.code));
        }
    }
    return diagnostics;
}

} // namespace detail

ScenarioResult runScenario(const Scenario &scenario)
{
    ScenarioResult result;
    result.caseId = scenario.caseId;
    result.drive = scenario.drive;
    result.frameHandling = scenario.frameHandling;
    result.diagnostics = detail::validateScenario(scenario);
    if (!result.diagnostics.empty()) {
        result.passed = false;
        return result;
    }
    return detail::executeScenario(scenario);
}

BatchResult runBatch(const Batch &batch)
{
    BatchResult result;
    result.formatVersion = replayReportFormatVersion;
    result.diagnostics = detail::validateBatch(batch);
    if (!result.diagnostics.empty()) {
        result.passed = false;
        return result;
    }

    for (std::size_t index = 0; index < batch.cases.size(); ++index) {
        ScenarioResult caseResult = detail::executeScenario(batch.cases[index]);
        if (!caseResult.diagnostics.empty()) {
            const std::string prefix = "cases[" + std::to_string(index) + "]";
            for (const Diagnostic &diagnostic : caseResult.diagnostics) {
                result.diagnostics.push_back(detail::diagnosticFor(
                    detail::prefixedField(prefix, diagnostic.field),
                    diagnostic.code));
            }
            result.passed = false;
            return result;
        }
        ++result.executedCases;
        result.executedOperations += caseResult.executedOperations;
        if (!caseResult.passed) {
            result.passed = false;
            if (!result.firstDivergence && caseResult.firstDivergence)
                result.firstDivergence = caseResult.firstDivergence;
        }
        result.cases.push_back(std::move(caseResult));
    }
    return result;
}

} // namespace chaos::tools
