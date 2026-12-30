// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/tools/case.h"

#include "chaos/simulation/simulation.h"
#include "chaos/simulation/snapshot.h"

#include <charconv>
#include <cmath>
#include <string>
#include <utility>

namespace chaos::tools {
namespace {

std::string formatDouble(double value)
{
    char buffer[64];
    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value);
    if (result.ec == std::errc{})
        return std::string(buffer, result.ptr);
    return std::string();
}

template <typename Integer>
std::string formatInteger(Integer value)
{
    return std::to_string(value);
}

std::string commandText(const Command &command)
{
    switch (command.kind) {
    case CommandKind::Start:
        return "start";
    case CommandKind::Pause:
        return "pause";
    case CommandKind::Resume:
        return "resume";
    case CommandKind::Stop:
        return "stop";
    case CommandKind::SetAv:
        return "set-av " + formatDouble(command.value);
    case CommandKind::SetResolution:
        return "set-resolution " + formatInteger(command.resolution);
    case CommandKind::Advance:
        return "advance " + formatInteger(command.frames);
    }
    return "unknown";
}

Diagnostic diagnosticFor(const std::string &field, const std::string &code)
{
    return Diagnostic{field, code};
}

std::string commandField(std::size_t index, const char *suffix = "")
{
    return "commands[" + std::to_string(index) + "]" + suffix;
}

bool validSetResolution(int resolution)
{
    return resolution == 2 || resolution == 5 || resolution == 10;
}

bool representableAv(double av)
{
    if (!std::isfinite(av) || av < 0.0)
        return false;
    const double finalTime =
        double(simulation::finalFrame) / double(simulation::framesPerSecond);
    return std::isfinite(av * finalTime);
}

bool validUtf8(const std::string &text)
{
    const unsigned char *bytes = reinterpret_cast<const unsigned char *>(text.data());
    const std::size_t size = text.size();
    std::size_t index = 0;
    while (index < size) {
        const unsigned char lead = bytes[index];
        if (lead < 0x80) {
            ++index;
            continue;
        }
        std::size_t extra = 0;
        unsigned char minSecond = 0x80;
        unsigned char maxSecond = 0xBF;
        if (lead >= 0xC2 && lead <= 0xDF) {
            extra = 1;
        } else if (lead >= 0xE0 && lead <= 0xEF) {
            extra = 2;
            if (lead == 0xE0)
                minSecond = 0xA0;
            else if (lead == 0xED)
                maxSecond = 0x9F;
        } else if (lead >= 0xF0 && lead <= 0xF4) {
            extra = 3;
            if (lead == 0xF0)
                minSecond = 0x90;
            else if (lead == 0xF4)
                maxSecond = 0x8F;
        } else {
            return false;
        }
        if (index + extra >= size)
            return false;
        if (bytes[index + 1] < minSecond || bytes[index + 1] > maxSecond)
            return false;
        for (std::size_t offset = 2; offset <= extra; ++offset) {
            if (bytes[index + offset] < 0x80 || bytes[index + offset] > 0xBF)
                return false;
        }
        index += extra + 1;
    }
    return true;
}

std::vector<Diagnostic> validateCase(const Case &scenario, simulation::SimulationConfig &config)
{
    std::vector<Diagnostic> diagnostics;
    if (!validUtf8(scenario.caseId))
        diagnostics.push_back(diagnosticFor("caseId", "invalid-utf8"));
    config = simulation::SimulationConfig{};
    config.resolution = scenario.resolution;
    config.alternatingExistence = scenario.alternating;

    for (const simulation::SimulationDiagnostic &diagnostic :
         simulation::validate(config, scenario.initialAv)) {
        diagnostics.push_back(
            diagnosticFor("initial." + diagnostic.field, diagnostic.code));
    }
    if (std::isfinite(scenario.initialAv) && scenario.initialAv >= 0.0 &&
        !representableAv(scenario.initialAv)) {
        diagnostics.push_back(diagnosticFor("initial.av", "invalid-av"));
    }

    for (std::size_t index = 0; index < scenario.commands.size(); ++index) {
        const Command &command = scenario.commands[index];
        switch (command.kind) {
        case CommandKind::Start:
        case CommandKind::Pause:
        case CommandKind::Resume:
        case CommandKind::Stop:
            break;
        case CommandKind::SetAv:
            if (!representableAv(command.value))
                diagnostics.push_back(
                    diagnosticFor(commandField(index, ".value"), "invalid-av"));
            break;
        case CommandKind::SetResolution:
            if (!validSetResolution(command.resolution))
                diagnostics.push_back(diagnosticFor(
                    commandField(index, ".resolution"), "invalid-resolution"));
            break;
        case CommandKind::Advance:
            if (command.frames <= 0)
                diagnostics.push_back(
                    diagnosticFor(commandField(index, ".frames"), "invalid-count"));
            break;
        default:
            diagnostics.push_back(diagnosticFor(commandField(index), "invalid-command"));
            break;
        }
    }
    return diagnostics;
}

RunPhase mapPhase(simulation::RunPhase phase)
{
    switch (phase) {
    case simulation::RunPhase::Stopped:
        return RunPhase::Stopped;
    case simulation::RunPhase::Running:
        return RunPhase::Running;
    case simulation::RunPhase::Paused:
        return RunPhase::Paused;
    case simulation::RunPhase::Held:
        return RunPhase::Held;
    }
    return RunPhase::Stopped;
}

SourcePhase mapSourcePhase(simulation::SourcePhase phase)
{
    switch (phase) {
    case simulation::SourcePhase::Visible:
        return SourcePhase::Visible;
    case simulation::SourcePhase::Complementary:
        return SourcePhase::Complementary;
    }
    return SourcePhase::Visible;
}

SourceRole mapSourceRole(simulation::SourceRole role)
{
    switch (role) {
    case simulation::SourceRole::Chosen:
        return SourceRole::Chosen;
    case simulation::SourceRole::Paired:
        return SourceRole::Paired;
    }
    return SourceRole::Chosen;
}

ShellRole mapShellRole(simulation::ShellRole role)
{
    switch (role) {
    case simulation::ShellRole::Chosen:
        return ShellRole::Chosen;
    case simulation::ShellRole::Paired:
        return ShellRole::Paired;
    case simulation::ShellRole::Hidden:
        return ShellRole::Hidden;
    }
    return ShellRole::Hidden;
}

Outcome mapOutcome(simulation::Outcome outcome)
{
    switch (outcome) {
    case simulation::Outcome::Applied:
        return Outcome::Applied;
    case simulation::Outcome::Unchanged:
        return Outcome::Unchanged;
    case simulation::Outcome::Rejected:
        return Outcome::Rejected;
    }
    return Outcome::Rejected;
}

Observation observe(const simulation::Snapshot &snapshot, bool complementaryDisplay)
{
    const simulation::Classification classification =
        simulation::classify(snapshot, complementaryDisplay);

    Observation observation;
    observation.runId = snapshot.runId;
    observation.revision = snapshot.revision;
    observation.phase = mapPhase(snapshot.phase);
    observation.frame = snapshot.frame;
    observation.av = snapshot.av;
    observation.resolution = snapshot.resolution;
    observation.alternating = snapshot.alternating;
    observation.sourcePhase = mapSourcePhase(snapshot.sourcePhase);
    observation.sourceX = snapshot.sourceX;
    observation.waves.reserve(snapshot.waves.size());
    for (const simulation::WaveGeometry &wave : snapshot.waves) {
        observation.waves.push_back(WaveObservation{
            wave.emission,
            wave.centerX,
            wave.radius,
            wave.resolution,
            wave.emissionTime,
        });
    }
    observation.sourceRole = mapSourceRole(classification.source);
    observation.shellRoles.reserve(classification.shells.size());
    for (simulation::ShellRole role : classification.shells)
        observation.shellRoles.push_back(mapShellRole(role));
    return observation;
}

simulation::Command toSimulationCommand(const Command &command)
{
    switch (command.kind) {
    case CommandKind::Start:
        return simulation::Command::start();
    case CommandKind::Pause:
        return simulation::Command::pause();
    case CommandKind::Resume:
        return simulation::Command::resume();
    case CommandKind::Stop:
        return simulation::Command::stop();
    case CommandKind::SetAv:
        return simulation::Command::setAv(command.value);
    case CommandKind::SetResolution:
        return simulation::Command::setResolution(command.resolution);
    case CommandKind::Advance:
        break;
    }
    return simulation::Command::start();
}

} // namespace

RunResult runCase(const Case &scenario)
{
    simulation::SimulationConfig config;
    RunResult result;
    result.formatVersion = reportFormatVersion;
    result.caseId = scenario.caseId;
    result.diagnostics = validateCase(scenario, config);
    if (!result.diagnostics.empty())
        return result;

    simulation::SimulationCreateResult created =
        simulation::Simulation::create(config, scenario.initialAv);
    if (!created.simulation) {
        for (const simulation::SimulationDiagnostic &diagnostic : created.diagnostics) {
            result.diagnostics.push_back(
                diagnosticFor("initial." + diagnostic.field, diagnostic.code));
        }
        return result;
    }

    simulation::Simulation &simulation = *created.simulation;
    result.initial = observe(simulation.snapshot(), scenario.complementaryDisplay);

    result.steps.reserve(scenario.commands.size());
    for (std::size_t index = 0; index < scenario.commands.size(); ++index) {
        const Command &command = scenario.commands[index];
        simulation::ApplyResult applied;
        if (command.kind == CommandKind::Advance)
            applied = simulation.advance(command.frames);
        else
            applied = simulation.apply(toSimulationCommand(command));

        Step step;
        step.ordinal = index;
        step.command = commandText(command);
        step.outcome = mapOutcome(applied.outcome);
        step.reason = applied.reason;
        step.observation = observe(simulation.snapshot(), scenario.complementaryDisplay);
        result.steps.push_back(std::move(step));
    }
    return result;
}

} // namespace chaos::tools
