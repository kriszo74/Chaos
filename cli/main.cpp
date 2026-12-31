// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/tools/case.h"

#include <charconv>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace {

using chaos::tools::BatchResult;
using chaos::tools::Case;
using chaos::tools::CheckpointResult;
using chaos::tools::Command;
using chaos::tools::ContinuousExpectation;
using chaos::tools::Diagnostic;
using chaos::tools::Divergence;
using chaos::tools::DriveMode;
using chaos::tools::ExpectedObservation;
using chaos::tools::ExpectedWave;
using chaos::tools::FrameHandling;
using chaos::tools::Observation;
using chaos::tools::OperationKind;
using chaos::tools::OperationResult;
using chaos::tools::Outcome;
using chaos::tools::RunPhase;
using chaos::tools::RunResult;
using chaos::tools::ScenarioResult;
using chaos::tools::ShellRole;
using chaos::tools::SourcePhase;
using chaos::tools::SourceRole;
using chaos::tools::Step;
using chaos::tools::WaveObservation;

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

std::string formatDouble(double value)
{
    char buffer[64];
    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value);
    if (result.ec == std::errc{})
        return std::string(buffer, result.ptr);
    return "null";
}

std::string quote(const std::string &text)
{
    std::string out;
    out.reserve(text.size() + 2);
    out.push_back('"');
    for (const unsigned char character : text) {
        switch (character) {
        case '"':
            out += "\\\"";
            break;
        case '\\':
            out += "\\\\";
            break;
        case '\b':
            out += "\\b";
            break;
        case '\f':
            out += "\\f";
            break;
        case '\n':
            out += "\\n";
            break;
        case '\r':
            out += "\\r";
            break;
        case '\t':
            out += "\\t";
            break;
        default:
            if (character < 0x20) {
                static const char hex[] = "0123456789abcdef";
                out += "\\u00";
                out.push_back(hex[(character >> 4) & 0xF]);
                out.push_back(hex[character & 0xF]);
            } else {
                out.push_back(static_cast<char>(character));
            }
            break;
        }
    }
    out.push_back('"');
    return out;
}

void appendObservation(std::string &out, const Observation &observation)
{
    out += "{\"runId\":";
    out += std::to_string(observation.runId);
    out += ",\"revision\":";
    out += std::to_string(observation.revision);
    out += ",\"phase\":";
    out += quote(phaseText(observation.phase));
    out += ",\"frame\":";
    out += std::to_string(observation.frame);
    out += ",\"av\":";
    out += formatDouble(observation.av);
    out += ",\"resolution\":";
    out += std::to_string(observation.resolution);
    out += ",\"alternating\":";
    out += observation.alternating ? "true" : "false";
    out += ",\"sourcePhase\":";
    out += quote(sourcePhaseText(observation.sourcePhase));
    out += ",\"sourceX\":";
    out += formatDouble(observation.sourceX);
    out += ",\"waves\":[";
    for (std::size_t index = 0; index < observation.waves.size(); ++index) {
        const WaveObservation &wave = observation.waves[index];
        if (index)
            out.push_back(',');
        out += "{\"emission\":";
        out += std::to_string(wave.emission);
        out += ",\"centerX\":";
        out += formatDouble(wave.centerX);
        out += ",\"radius\":";
        out += formatDouble(wave.radius);
        out += ",\"resolution\":";
        out += std::to_string(wave.resolution);
        out += ",\"emissionTime\":";
        out += formatDouble(wave.emissionTime);
        out.push_back('}');
    }
    out += "],\"sourceRole\":";
    out += quote(sourceRoleText(observation.sourceRole));
    out += ",\"shellRoles\":[";
    for (std::size_t index = 0; index < observation.shellRoles.size(); ++index) {
        if (index)
            out.push_back(',');
        out += quote(shellRoleText(observation.shellRoles[index]));
    }
    out += "]}";
}

std::string serializeReport(const RunResult &result)
{
    std::string out;
    out += "{\"formatVersion\":";
    out += std::to_string(result.formatVersion);
    out += ",\"caseId\":";
    out += quote(result.caseId);
    out += ",\"initial\":";
    appendObservation(out, result.initial);
    out += ",\"commands\":[";
    for (std::size_t index = 0; index < result.steps.size(); ++index) {
        const Step &step = result.steps[index];
        if (index)
            out.push_back(',');
        out += "{\"ordinal\":";
        out += std::to_string(step.ordinal);
        out += ",\"command\":";
        out += quote(step.command);
        out += ",\"outcome\":";
        out += quote(outcomeText(step.outcome));
        out += ",\"reason\":";
        out += quote(step.reason);
        out += ",\"observation\":";
        appendObservation(out, step.observation);
        out.push_back('}');
    }
    out += "]}\n";
    return out;
}

const char *driveModeText(DriveMode mode)
{
    return mode == DriveMode::Explicit ? "explicit" : "virtual-elapsed";
}

const char *frameHandlingText(FrameHandling handling)
{
    return handling == FrameHandling::Drop ? "drop" : "slowdown";
}

const char *operationKindText(OperationKind kind)
{
    switch (kind) {
    case OperationKind::Command:
        return "command";
    case OperationKind::ElapsedSample:
        return "elapsed";
    case OperationKind::Checkpoint:
        return "checkpoint";
    }
    return "command";
}

void appendContinuous(std::string &out, const ContinuousExpectation &value)
{
    out += "{\"value\":";
    out += formatDouble(value.value);
    out += ",\"absoluteTolerance\":";
    out += formatDouble(value.absoluteTolerance);
    out.push_back('}');
}

void appendExpectedWave(std::string &out, const ExpectedWave &wave)
{
    out.push_back('{');
    bool first = true;
    const auto separate = [&]() {
        if (!first)
            out.push_back(',');
        first = false;
    };
    if (wave.emission) {
        separate();
        out += "\"emission\":";
        out += std::to_string(*wave.emission);
    }
    if (wave.centerX) {
        separate();
        out += "\"centerX\":";
        appendContinuous(out, *wave.centerX);
    }
    if (wave.radius) {
        separate();
        out += "\"radius\":";
        appendContinuous(out, *wave.radius);
    }
    if (wave.resolution) {
        separate();
        out += "\"resolution\":";
        out += std::to_string(*wave.resolution);
    }
    if (wave.emissionTime) {
        separate();
        out += "\"emissionTime\":";
        appendContinuous(out, *wave.emissionTime);
    }
    out.push_back('}');
}

void appendExpectedObservation(std::string &out, const ExpectedObservation &expected)
{
    out.push_back('{');
    bool first = true;
    const auto separate = [&]() {
        if (!first)
            out.push_back(',');
        first = false;
    };
    if (expected.runId) {
        separate();
        out += "\"runId\":";
        out += std::to_string(*expected.runId);
    }
    if (expected.revision) {
        separate();
        out += "\"revision\":";
        out += std::to_string(*expected.revision);
    }
    if (expected.phase) {
        separate();
        out += "\"phase\":";
        out += quote(phaseText(*expected.phase));
    }
    if (expected.frame) {
        separate();
        out += "\"frame\":";
        out += std::to_string(*expected.frame);
    }
    if (expected.av) {
        separate();
        out += "\"av\":";
        appendContinuous(out, *expected.av);
    }
    if (expected.resolution) {
        separate();
        out += "\"resolution\":";
        out += std::to_string(*expected.resolution);
    }
    if (expected.alternating) {
        separate();
        out += "\"alternating\":";
        out += *expected.alternating ? "true" : "false";
    }
    if (expected.sourcePhase) {
        separate();
        out += "\"sourcePhase\":";
        out += quote(sourcePhaseText(*expected.sourcePhase));
    }
    if (expected.sourceX) {
        separate();
        out += "\"sourceX\":";
        appendContinuous(out, *expected.sourceX);
    }
    if (expected.waveCount) {
        separate();
        out += "\"waveCount\":";
        out += std::to_string(*expected.waveCount);
    }
    if (expected.waves) {
        separate();
        out += "\"waves\":[";
        for (std::size_t index = 0; index < expected.waves->size(); ++index) {
            if (index)
                out.push_back(',');
            appendExpectedWave(out, (*expected.waves)[index]);
        }
        out.push_back(']');
    }
    if (expected.sourceRole) {
        separate();
        out += "\"sourceRole\":";
        out += quote(sourceRoleText(*expected.sourceRole));
    }
    if (expected.shellRoles) {
        separate();
        out += "\"shellRoles\":[";
        for (std::size_t index = 0; index < expected.shellRoles->size(); ++index) {
            if (index)
                out.push_back(',');
            out += quote(shellRoleText((*expected.shellRoles)[index]));
        }
        out.push_back(']');
    }
    out.push_back('}');
}

void appendDivergence(std::string &out, const Divergence &divergence)
{
    out += "{\"caseId\":";
    out += quote(divergence.caseId);
    out += ",\"field\":";
    out += quote(divergence.field);
    out += ",\"expected\":";
    out += quote(divergence.expected);
    out += ",\"actual\":";
    out += quote(divergence.actual);
    out += ",\"tolerance\":";
    if (divergence.hasTolerance)
        out += formatDouble(divergence.tolerance);
    else
        out += "null";
    out.push_back('}');
}

void appendCheckpoint(std::string &out, const CheckpointResult &checkpoint)
{
    out += "{\"ordinal\":";
    out += std::to_string(checkpoint.ordinal);
    out += ",\"checkpointIndex\":";
    out += std::to_string(checkpoint.checkpointIndex);
    out += ",\"passed\":";
    out += checkpoint.passed ? "true" : "false";
    out += ",\"expected\":";
    appendExpectedObservation(out, checkpoint.expected);
    out += ",\"actual\":";
    appendObservation(out, checkpoint.actual);
    out += ",\"divergence\":";
    if (checkpoint.passed)
        out += "null";
    else
        appendDivergence(out, checkpoint.divergence);
    out.push_back('}');
}

void appendOperationResult(std::string &out, const OperationResult &operation)
{
    out += "{\"ordinal\":";
    out += std::to_string(operation.ordinal);
    out += ",\"kind\":";
    out += quote(operationKindText(operation.kind));
    if (operation.kind == OperationKind::Command) {
        out += ",\"command\":";
        out += quote(operation.command);
        out += ",\"outcome\":";
        out += quote(outcomeText(operation.outcome));
        out += ",\"reason\":";
        out += quote(operation.reason);
        out += ",\"framesAdvanced\":";
        out += std::to_string(operation.framesAdvanced);
    } else if (operation.kind == OperationKind::ElapsedSample) {
        out += ",\"elapsedNanoseconds\":";
        out += std::to_string(operation.elapsedNanoseconds);
        out += ",\"outcome\":";
        out += quote(outcomeText(operation.outcome));
        out += ",\"reason\":";
        out += quote(operation.reason);
        out += ",\"framesAdvanced\":";
        out += std::to_string(operation.framesAdvanced);
    } else if (operation.kind == OperationKind::Checkpoint) {
        out += ",\"checkpoint\":";
        if (operation.checkpoint)
            appendCheckpoint(out, *operation.checkpoint);
        else
            out += "null";
    }
    out += ",\"observation\":";
    appendObservation(out, operation.observation);
    out.push_back('}');
}

void appendScenarioResult(std::string &out, const ScenarioResult &scenario)
{
    out += "{\"caseId\":";
    out += quote(scenario.caseId);
    out += ",\"drive\":";
    out += quote(driveModeText(scenario.drive));
    out += ",\"frameHandling\":";
    out += quote(frameHandlingText(scenario.frameHandling));
    out += ",\"passed\":";
    out += scenario.passed ? "true" : "false";
    out += ",\"executedOperations\":";
    out += std::to_string(scenario.executedOperations);
    out += ",\"initial\":";
    appendObservation(out, scenario.initial);
    out += ",\"operations\":[";
    for (std::size_t index = 0; index < scenario.operations.size(); ++index) {
        if (index)
            out.push_back(',');
        appendOperationResult(out, scenario.operations[index]);
    }
    out += "],\"firstDivergence\":";
    if (scenario.firstDivergence)
        appendDivergence(out, *scenario.firstDivergence);
    else
        out += "null";
    out.push_back('}');
}

std::string serializeBatchReport(const BatchResult &result)
{
    std::string out;
    out += "{\"formatVersion\":";
    out += std::to_string(result.formatVersion);
    out += ",\"passed\":";
    out += result.passed ? "true" : "false";
    out += ",\"executedCases\":";
    out += std::to_string(result.executedCases);
    out += ",\"executedOperations\":";
    out += std::to_string(result.executedOperations);
    out += ",\"cases\":[";
    for (std::size_t index = 0; index < result.cases.size(); ++index) {
        if (index)
            out.push_back(',');
        appendScenarioResult(out, result.cases[index]);
    }
    out += "],\"firstDivergence\":";
    if (result.firstDivergence)
        appendDivergence(out, *result.firstDivergence);
    else
        out += "null";
    out += "}\n";
    return out;
}

bool startsWithOption(const std::string &text)
{
    return text.size() >= 2 && text[0] == '-' && text[1] == '-';
}

bool parseDouble(const std::string &text, double &value)
{
    if (text.empty())
        return false;
    const char *first = text.data();
    const char *last = first + text.size();
    const auto result = std::from_chars(first, last, value, std::chars_format::general);
    return result.ec == std::errc{} && result.ptr == last;
}

bool parseInt64(const std::string &text, std::int64_t &value)
{
    if (text.empty())
        return false;
    const char *first = text.data();
    const char *last = first + text.size();
    const auto result = std::from_chars(first, last, value);
    return result.ec == std::errc{} && result.ptr == last;
}

bool parseInt(const std::string &text, int &value)
{
    std::int64_t wide = 0;
    if (!parseInt64(text, wide))
        return false;
    if (wide < std::numeric_limits<int>::min() || wide > std::numeric_limits<int>::max())
        return false;
    value = static_cast<int>(wide);
    return true;
}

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

bool parseOnOff(const std::string &text, bool &value)
{
    if (text == "on") {
        value = true;
        return true;
    }
    if (text == "off") {
        value = false;
        return true;
    }
    return false;
}

void printDiagnostic(const Diagnostic &diagnostic)
{
    std::cerr << diagnostic.field << ": " << diagnostic.code << '\n';
}

int usageError(const std::string &field, const std::string &code)
{
    printDiagnostic(Diagnostic{field, code});
    return 2;
}

int parseFailure(const std::string &field, const std::string &code)
{
    return usageError(field, code);
}

constexpr std::size_t maxScenarioFileBytes = 8u * 1024u * 1024u;

enum class ScenarioReadStatus { Ok, ReadError, TooLarge };

ScenarioReadStatus readScenarioFile(const std::string &path, std::string &bytes)
{
    std::ifstream input(path, std::ios::binary);
    if (!input)
        return ScenarioReadStatus::ReadError;
    std::string content;
    char buffer[4096];
    while (input) {
        input.read(buffer, sizeof(buffer));
        const std::streamsize count = input.gcount();
        if (count > 0) {
            if (content.size() >
                maxScenarioFileBytes - static_cast<std::size_t>(count))
                return ScenarioReadStatus::TooLarge;
            content.append(buffer, static_cast<std::size_t>(count));
        }
    }
    if (!input.eof())
        return ScenarioReadStatus::ReadError;
    bytes = std::move(content);
    return ScenarioReadStatus::Ok;
}

int runScenarioMode(int argc, char **argv)
{
    std::string path;
    bool havePath = false;
    for (int index = 1; index < argc; ++index) {
        const std::string option = argv[index];
        if (option != "--scenario")
            return usageError(option, "invalid-option");
        if (havePath)
            return usageError("--scenario", "duplicate-option");
        if (index + 1 >= argc || startsWithOption(argv[index + 1]))
            return usageError("scenario", "missing-argument");
        path = argv[++index];
        havePath = true;
    }
    if (!havePath)
        return usageError("scenario", "missing-argument");

    std::string bytes;
    const ScenarioReadStatus readStatus = readScenarioFile(path, bytes);
    if (readStatus == ScenarioReadStatus::TooLarge)
        return usageError("scenario", "file-too-large");
    if (readStatus != ScenarioReadStatus::Ok)
        return usageError("scenario", "read-error");

    const chaos::tools::ScenarioDocumentResult decoded =
        chaos::tools::decodeScenarioBatch(bytes);
    if (!decoded.diagnostics.empty()) {
        for (const Diagnostic &diagnostic : decoded.diagnostics)
            printDiagnostic(diagnostic);
        return 2;
    }

    const BatchResult result = chaos::tools::runBatch(decoded.batch);
    if (!result.diagnostics.empty()) {
        for (const Diagnostic &diagnostic : result.diagnostics)
            printDiagnostic(diagnostic);
        return 2;
    }

    std::cout << serializeBatchReport(result);
    std::cout.flush();
    if (!std::cout) {
        printDiagnostic(Diagnostic{"output", "write-error"});
        return 2;
    }
    return result.passed ? 0 : 1;
}

std::string commandPath(std::size_t index, const char *suffix = "")
{
    return "commands[" + std::to_string(index) + "]" + suffix;
}

enum class ParseStatus { Ok, Invalid };

struct CommandParse
{
    ParseStatus status = ParseStatus::Ok;
    Command command;
    std::string field;
    std::string code;
};

CommandParse parseCommandTokens(const std::string &spec, int &index, int argc, char **argv,
                                std::size_t commandIndex)
{
    CommandParse parsed;
    std::vector<std::string> tokens = splitTokens(spec);
    const auto fail = [&](const std::string &field, const std::string &code) {
        parsed.status = ParseStatus::Invalid;
        parsed.field = field;
        parsed.code = code;
        return parsed;
    };
    if (tokens.empty())
        return fail(commandPath(commandIndex), "invalid-command");

    const std::string &action = tokens[0];
    if (action == "start" || action == "pause" || action == "resume" || action == "stop") {
        if (tokens.size() != 1)
            return fail(commandPath(commandIndex), "invalid-command");
        if (action == "start")
            parsed.command = Command::start();
        else if (action == "pause")
            parsed.command = Command::pause();
        else if (action == "resume")
            parsed.command = Command::resume();
        else
            parsed.command = Command::stop();
        return parsed;
    }

    const bool needsOperand =
        action == "set-av" || action == "set-resolution" || action == "advance";
    if (!needsOperand)
        return fail(commandPath(commandIndex), "invalid-command");

    std::string operand;
    if (tokens.size() == 2) {
        operand = tokens[1];
    } else if (tokens.size() == 1) {
        if (index + 1 >= argc || startsWithOption(argv[index + 1]))
            return fail(commandPath(commandIndex), "invalid-command");
        ++index;
        operand = argv[index];
    } else {
        return fail(commandPath(commandIndex), "invalid-command");
    }

    if (action == "set-av") {
        double value = 0.0;
        if (!parseDouble(operand, value))
            return fail(commandPath(commandIndex, ".value"), "invalid-av");
        parsed.command = Command::setAv(value);
        return parsed;
    }
    if (action == "set-resolution") {
        int value = 0;
        if (!parseInt(operand, value))
            return fail(commandPath(commandIndex, ".resolution"), "invalid-resolution");
        parsed.command = Command::setResolution(value);
        return parsed;
    }
    std::int64_t value = 0;
    if (!parseInt64(operand, value))
        return fail(commandPath(commandIndex, ".frames"), "invalid-count");
    parsed.command = Command::advance(value);
    return parsed;
}

int run(int argc, char **argv)
{
    for (int index = 1; index < argc; ++index) {
        if (std::string_view(argv[index]) == "--scenario")
            return runScenarioMode(argc, argv);
    }

    Case scenario;
    bool haveCaseId = false;
    bool haveInitialAv = false;
    bool haveResolution = false;
    bool haveAlternating = false;
    bool haveComplementary = false;

    auto takeValue = [&](int &index, std::string &value) -> bool {
        if (index + 1 >= argc || startsWithOption(argv[index + 1]))
            return false;
        ++index;
        value = argv[index];
        return true;
    };

    for (int index = 1; index < argc; ++index) {
        const std::string option = argv[index];
        if (option == "--case-id") {
            if (haveCaseId)
                return usageError(option, "duplicate-option");
            std::string value;
            if (!takeValue(index, value))
                return usageError("caseId", "missing-argument");
            scenario.caseId = value;
            haveCaseId = true;
        } else if (option == "--initial-av") {
            if (haveInitialAv)
                return usageError(option, "duplicate-option");
            std::string value;
            if (!takeValue(index, value))
                return usageError("initial.av", "missing-argument");
            if (!parseDouble(value, scenario.initialAv))
                return parseFailure("initial.av", "invalid-av");
            haveInitialAv = true;
        } else if (option == "--resolution") {
            if (haveResolution)
                return usageError(option, "duplicate-option");
            std::string value;
            if (!takeValue(index, value))
                return usageError("initial.resolution", "missing-argument");
            if (!parseInt(value, scenario.resolution))
                return parseFailure("initial.resolution", "invalid-resolution");
            haveResolution = true;
        } else if (option == "--alternating") {
            if (haveAlternating)
                return usageError(option, "duplicate-option");
            std::string value;
            if (!takeValue(index, value))
                return usageError("initial.alternating", "missing-argument");
            if (!parseOnOff(value, scenario.alternating))
                return usageError("initial.alternating", "invalid-option");
            haveAlternating = true;
        } else if (option == "--complementary-display") {
            if (haveComplementary)
                return usageError(option, "duplicate-option");
            std::string value;
            if (!takeValue(index, value))
                return usageError("initial.complementaryDisplay", "missing-argument");
            if (!parseOnOff(value, scenario.complementaryDisplay))
                return usageError("initial.complementaryDisplay", "invalid-option");
            haveComplementary = true;
        } else if (option == "--command") {
            if (index + 1 >= argc)
                return parseFailure(commandPath(scenario.commands.size()), "invalid-command");
            ++index;
            const std::size_t commandIndex = scenario.commands.size();
            const CommandParse parsed =
                parseCommandTokens(argv[index], index, argc, argv, commandIndex);
            if (parsed.status == ParseStatus::Invalid)
                return parseFailure(parsed.field, parsed.code);
            scenario.commands.push_back(parsed.command);
        } else {
            return usageError(option, "invalid-option");
        }
    }

    const std::vector<Diagnostic> missing = [&]() {
        std::vector<Diagnostic> diagnostics;
        if (!haveCaseId)
            diagnostics.push_back({"caseId", "missing-argument"});
        if (!haveInitialAv)
            diagnostics.push_back({"initial.av", "missing-argument"});
        if (!haveResolution)
            diagnostics.push_back({"initial.resolution", "missing-argument"});
        if (!haveAlternating)
            diagnostics.push_back({"initial.alternating", "missing-argument"});
        if (!haveComplementary)
            diagnostics.push_back({"initial.complementaryDisplay", "missing-argument"});
        return diagnostics;
    }();
    if (!missing.empty()) {
        for (const Diagnostic &diagnostic : missing)
            printDiagnostic(diagnostic);
        return 2;
    }

    const RunResult result = chaos::tools::runCase(scenario);
    if (!result.diagnostics.empty()) {
        for (const Diagnostic &diagnostic : result.diagnostics)
            printDiagnostic(diagnostic);
        return 2;
    }
    std::cout << serializeReport(result);
    std::cout.flush();
    if (!std::cout)
        return 2;
    return 0;
}

} // namespace

int main(int argc, char **argv)
{
#ifdef SIGPIPE
    std::signal(SIGPIPE, SIG_IGN);
#endif
    return run(argc, argv);
}
