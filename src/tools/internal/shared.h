// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include "chaos/tools/case.h"

#include "chaos/simulation/simulation.h"
#include "chaos/simulation/snapshot.h"

#include <cstdint>
#include <string>
#include <vector>

namespace chaos::tools::detail {

std::string formatDouble(double value);
std::string formatInteger(std::int64_t value);
const char *phaseText(RunPhase phase);
const char *sourcePhaseText(SourcePhase phase);
const char *sourceRoleText(SourceRole role);
const char *shellRoleText(ShellRole role);
const char *outcomeText(Outcome outcome);
const char *driveModeText(DriveMode mode);
const char *frameHandlingText(FrameHandling handling);
std::string commandText(const Command &command);

Diagnostic diagnosticFor(const std::string &field, const std::string &code);
bool validUtf8(const std::string &text);
bool validSetResolution(int resolution);
bool representableAv(double av);

std::vector<Diagnostic> validateInitialSettings(double initialAv, int resolution,
                                                bool alternating,
                                                const std::string &prefix);
void validateCommand(const Command &command, const std::string &prefix,
                     std::vector<Diagnostic> &diagnostics);
void validateExpectedObservation(const ExpectedObservation &expected,
                                 const std::string &prefix,
                                 std::vector<Diagnostic> &diagnostics);

std::vector<Diagnostic> validateScenario(const Scenario &scenario);
std::vector<Diagnostic> validateBatch(const Batch &batch);

// Parses the explicit command string syntax used by the scenario-batch
// document (for example "advance 60"), matching the CLI command syntax while
// the CLI keeps its own argv-token parser with split-operand support. On
// failure `diagnostic` carries the stable field suffix (relative to the
// caller's operation) and code.
bool parseCommandText(const std::string &text, Command &command, Diagnostic &diagnostic);

Observation observe(const simulation::Snapshot &snapshot, bool complementaryDisplay);
simulation::Command toSimulationCommand(const Command &command);
simulation::FrameHandling toSimulationFrameHandling(FrameHandling handling);
Outcome mapOutcome(simulation::Outcome outcome);
RunPhase mapPhase(simulation::RunPhase phase);
SourcePhase mapSourcePhase(simulation::SourcePhase phase);
SourceRole mapSourceRole(simulation::SourceRole role);
ShellRole mapShellRole(simulation::ShellRole role);

} // namespace chaos::tools::detail
