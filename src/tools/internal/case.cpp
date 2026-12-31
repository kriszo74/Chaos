// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/tools/case.h"

#include "shared.h"

#include "chaos/simulation/simulation.h"
#include "chaos/simulation/snapshot.h"

#include <charconv>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace chaos::tools {
namespace detail {

std::string formatDouble(double value)
{
    char buffer[64];
    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value);
    if (result.ec == std::errc{})
        return std::string(buffer, result.ptr);
    return std::string();
}

std::string formatInteger(std::int64_t value)
{
    return std::to_string(value);
}

const char *phaseText(RunPhase phase)
{
    switch (phase) {
    case RunPhase::Stopped:
        return "stopped";
    case RunPhase::Running:
        return "running";
    case RunPhase::Paused:
        return "paused";
    case RunPhase::Held:
        return "held";
    }
    return "stopped";
}

const char *sourcePhaseText(SourcePhase phase)
{
    switch (phase) {
    case SourcePhase::Visible:
        return "visible";
    case SourcePhase::Complementary:
        return "complementary";
    }
    return "visible";
}

const char *sourceRoleText(SourceRole role)
{
    switch (role) {
    case SourceRole::Chosen:
        return "chosen";
    case SourceRole::Paired:
        return "paired";
    }
    return "chosen";
}

const char *shellRoleText(ShellRole role)
{
    switch (role) {
    case ShellRole::Chosen:
        return "chosen";
    case ShellRole::Paired:
        return "paired";
    case ShellRole::Hidden:
        return "hidden";
    }
    return "hidden";
}

const char *outcomeText(Outcome outcome)
{
    switch (outcome) {
    case Outcome::Applied:
        return "applied";
    case Outcome::Unchanged:
        return "unchanged";
    case Outcome::Rejected:
        return "rejected";
    }
    return "rejected";
}

const char *driveModeText(DriveMode mode)
{
    switch (mode) {
    case DriveMode::Explicit:
        return "explicit";
    case DriveMode::VirtualElapsed:
        return "virtual-elapsed";
    }
    return "explicit";
}

const char *frameHandlingText(FrameHandling handling)
{
    switch (handling) {
    case FrameHandling::Drop:
        return "drop";
    case FrameHandling::Slowdown:
        return "slowdown";
    }
    return "drop";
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

std::vector<Diagnostic> validateInitialSettings(double initialAv, int resolution,
                                                bool alternating, const std::string &prefix)
{
    std::vector<Diagnostic> diagnostics;
    simulation::SimulationConfig config;
    config.resolution = resolution;
    config.alternatingExistence = alternating;
    for (const simulation::SimulationDiagnostic &diagnostic :
         simulation::validate(config, initialAv)) {
        diagnostics.push_back(
            diagnosticFor(prefix + diagnostic.field, diagnostic.code));
    }
    if (std::isfinite(initialAv) && initialAv >= 0.0 && !representableAv(initialAv)) {
        diagnostics.push_back(diagnosticFor(prefix + "av", "invalid-av"));
    }
    return diagnostics;
}

void validateCommand(const Command &command, const std::string &prefix,
                     std::vector<Diagnostic> &diagnostics)
{
    switch (command.kind) {
    case CommandKind::Start:
    case CommandKind::Pause:
    case CommandKind::Resume:
    case CommandKind::Stop:
        break;
    case CommandKind::SetAv:
        if (!representableAv(command.value))
            diagnostics.push_back(diagnosticFor(prefix + ".value", "invalid-av"));
        break;
    case CommandKind::SetResolution:
        if (!validSetResolution(command.resolution))
            diagnostics.push_back(
                diagnosticFor(prefix + ".resolution", "invalid-resolution"));
        break;
    case CommandKind::Advance:
        if (command.frames <= 0)
            diagnostics.push_back(diagnosticFor(prefix + ".frames", "invalid-count"));
        break;
    default:
        diagnostics.push_back(diagnosticFor(prefix, "invalid-command"));
        break;
    }
}

namespace {

std::vector<std::string> splitTokens(const std::string &text)
{
    std::vector<std::string> tokens;
    std::size_t index = 0;
    while (index < text.size()) {
        while (index < text.size() &&
               (text[index] == ' ' || text[index] == '\t' || text[index] == '\n'))
            ++index;
        const std::size_t start = index;
        while (index < text.size() && text[index] != ' ' && text[index] != '\t' &&
               text[index] != '\n')
            ++index;
        if (index > start)
            tokens.push_back(text.substr(start, index - start));
    }
    return tokens;
}

bool parseDoubleText(const std::string &text, double &value)
{
    if (text.empty())
        return false;
    const char *first = text.data();
    const char *last = first + text.size();
    const auto result = std::from_chars(first, last, value, std::chars_format::general);
    return result.ec == std::errc{} && result.ptr == last;
}

bool parseInt64Text(const std::string &text, std::int64_t &value)
{
    if (text.empty())
        return false;
    const char *first = text.data();
    const char *last = first + text.size();
    const auto result = std::from_chars(first, last, value);
    return result.ec == std::errc{} && result.ptr == last;
}

} // namespace

bool parseCommandText(const std::string &text, Command &command, Diagnostic &diagnostic)
{
    const std::vector<std::string> tokens = splitTokens(text);
    const auto fail = [&](const std::string &field, const std::string &code) {
        diagnostic = Diagnostic{field, code};
        return false;
    };
    if (tokens.empty())
        return fail("", "invalid-command");

    const std::string &action = tokens[0];
    if (action == "start" || action == "pause" || action == "resume" || action == "stop") {
        if (tokens.size() != 1)
            return fail("", "invalid-command");
        if (action == "start")
            command = Command::start();
        else if (action == "pause")
            command = Command::pause();
        else if (action == "resume")
            command = Command::resume();
        else
            command = Command::stop();
        return true;
    }

    if (action != "set-av" && action != "set-resolution" && action != "advance")
        return fail("", "invalid-command");
    if (tokens.size() != 2)
        return fail("", "invalid-command");

    const std::string &operand = tokens[1];
    if (action == "set-av") {
        double value = 0.0;
        if (!parseDoubleText(operand, value))
            return fail("value", "invalid-av");
        command = Command::setAv(value);
        return true;
    }
    if (action == "set-resolution") {
        std::int64_t wide = 0;
        if (!parseInt64Text(operand, wide) || wide < -2147483648LL ||
            wide > 2147483647LL)
            return fail("resolution", "invalid-resolution");
        command = Command::setResolution(static_cast<int>(wide));
        return true;
    }
    std::int64_t value = 0;
    if (!parseInt64Text(operand, value))
        return fail("frames", "invalid-count");
    command = Command::advance(value);
    return true;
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

simulation::FrameHandling toSimulationFrameHandling(FrameHandling handling)
{
    switch (handling) {
    case FrameHandling::Drop:
        return simulation::FrameHandling::Drop;
    case FrameHandling::Slowdown:
        return simulation::FrameHandling::Slowdown;
    }
    return simulation::FrameHandling::Drop;
}

} // namespace detail

namespace {

std::string commandField(std::size_t index, const char *suffix = "")
{
    return "commands[" + std::to_string(index) + "]" + suffix;
}

std::vector<Diagnostic> validateCase(const Case &scenario, simulation::SimulationConfig &config)
{
    std::vector<Diagnostic> diagnostics;
    if (!detail::validUtf8(scenario.caseId))
        diagnostics.push_back(detail::diagnosticFor("caseId", "invalid-utf8"));
    config = simulation::SimulationConfig{};
    config.resolution = scenario.resolution;
    config.alternatingExistence = scenario.alternating;

    for (const simulation::SimulationDiagnostic &diagnostic :
         simulation::validate(config, scenario.initialAv)) {
        diagnostics.push_back(
            detail::diagnosticFor("initial." + diagnostic.field, diagnostic.code));
    }
    if (std::isfinite(scenario.initialAv) && scenario.initialAv >= 0.0 &&
        !detail::representableAv(scenario.initialAv)) {
        diagnostics.push_back(detail::diagnosticFor("initial.av", "invalid-av"));
    }

    for (std::size_t index = 0; index < scenario.commands.size(); ++index) {
        const Command &command = scenario.commands[index];
        detail::validateCommand(command, commandField(index), diagnostics);
    }
    return diagnostics;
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
                detail::diagnosticFor("initial." + diagnostic.field, diagnostic.code));
        }
        return result;
    }

    simulation::Simulation &simulation = *created.simulation;
    result.initial = detail::observe(simulation.snapshot(), scenario.complementaryDisplay);

    result.steps.reserve(scenario.commands.size());
    for (std::size_t index = 0; index < scenario.commands.size(); ++index) {
        const Command &command = scenario.commands[index];
        simulation::ApplyResult applied;
        if (command.kind == CommandKind::Advance)
            applied = simulation.advance(command.frames);
        else
            applied = simulation.apply(detail::toSimulationCommand(command));

        Step step;
        step.ordinal = index;
        step.command = detail::commandText(command);
        step.outcome = detail::mapOutcome(applied.outcome);
        step.reason = applied.reason;
        step.observation =
            detail::observe(simulation.snapshot(), scenario.complementaryDisplay);
        result.steps.push_back(std::move(step));
    }
    return result;
}

} // namespace chaos::tools
