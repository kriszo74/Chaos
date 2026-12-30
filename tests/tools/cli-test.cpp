// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/tools/case.h"

#include "../simulation/fixtures.h"

#include <algorithm>
#include <charconv>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <map>
#include <poll.h>
#include <stdexcept>
#include <stdlib.h>
#include <string>
#include <string_view>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <utility>
#include <vector>

extern char **environ;

namespace {

namespace fixtures = chaos::simulation::fixtures;
namespace fs = std::filesystem;

using namespace chaos::tools;

int failures = 0;

void expect(bool condition, const std::string &message, int line)
{
    if (condition)
        return;
    ++failures;
    std::cerr << "cli-test.cpp:" << line << ": check failed: " << message << '\n';
}

void expectNear(double actual, double expected, double tolerance, const std::string &message,
                int line)
{
    if (std::isfinite(actual) && std::abs(actual - expected) <= tolerance)
        return;
    ++failures;
    std::cerr << "cli-test.cpp:" << line << ": " << message << " actual=" << actual
              << " expected=" << expected << " tolerance=" << tolerance << '\n';
}

#define EXPECT(condition) expect((condition), #condition, __LINE__)
#define EXPECT_MSG(condition, message) expect((condition), (message), __LINE__)
#define EXPECT_NEAR(actual, expected, tolerance) \
    expectNear((actual), (expected), (tolerance), #actual, __LINE__)

void require(bool condition, const std::string &message)
{
    if (!condition)
        throw std::runtime_error(message);
}

// ---------------------------------------------------------------------------
// Minimal independent JSON reader for decoding the CLI report.

struct Json
{
    enum class Type { Null, Bool, Number, String, Array, Object };

    Type type = Type::Null;
    bool boolean = false;
    std::string text;
    std::vector<Json> array;
    std::map<std::string, Json> object;

    const Json &at(const std::string &key) const
    {
        if (type != Type::Object)
            throw std::runtime_error("JSON value is not an object while reading " + key);
        const auto found = object.find(key);
        if (found == object.end())
            throw std::runtime_error("JSON object lacks field " + key);
        return found->second;
    }

    std::string asString() const
    {
        require(type == Type::String, "JSON value is not a string");
        return text;
    }

    bool asBool() const
    {
        require(type == Type::Bool, "JSON value is not a bool");
        return boolean;
    }

    double asDouble() const
    {
        require(type == Type::Number, "JSON value is not a number");
        double value = 0.0;
        const char *first = text.data();
        const char *last = first + text.size();
        const auto parsed = std::from_chars(first, last, value, std::chars_format::general);
        require(parsed.ec == std::errc{} && parsed.ptr == last, "invalid JSON number " + text);
        return value;
    }

    std::uint64_t asUint64() const
    {
        require(type == Type::Number, "JSON value is not an integer");
        std::uint64_t value = 0;
        const char *first = text.data();
        const char *last = first + text.size();
        const auto parsed = std::from_chars(first, last, value);
        require(parsed.ec == std::errc{} && parsed.ptr == last, "invalid JSON integer " + text);
        return value;
    }

    std::int64_t asInt64() const
    {
        require(type == Type::Number, "JSON value is not an integer");
        std::int64_t value = 0;
        const char *first = text.data();
        const char *last = first + text.size();
        const auto parsed = std::from_chars(first, last, value);
        require(parsed.ec == std::errc{} && parsed.ptr == last, "invalid JSON integer " + text);
        return value;
    }
};

class JsonParser
{
public:
    explicit JsonParser(const std::string &text) : text_(text) {}

    Json parseDocument()
    {
        skipWhitespace();
        Json value = parseValue();
        skipWhitespace();
        require(position_ == text_.size(), "trailing bytes after JSON document");
        return value;
    }

private:
    const std::string &text_;
    std::size_t position_ = 0;

    void skipWhitespace()
    {
        while (position_ < text_.size() &&
               (text_[position_] == ' ' || text_[position_] == '\n' ||
                text_[position_] == '\r' || text_[position_] == '\t'))
            ++position_;
    }

    char take()
    {
        require(position_ < text_.size(), "unexpected end of JSON input");
        return text_[position_++];
    }

    bool consume(char expected)
    {
        if (position_ < text_.size() && text_[position_] == expected) {
            ++position_;
            return true;
        }
        return false;
    }

    void expectLiteral(const char *literal)
    {
        const std::size_t length = std::strlen(literal);
        require(text_.compare(position_, length, literal) == 0, "invalid JSON literal");
        position_ += length;
    }

    static void appendUtf8(std::string &out, unsigned codePoint)
    {
        if (codePoint <= 0x7F) {
            out.push_back(static_cast<char>(codePoint));
        } else if (codePoint <= 0x7FF) {
            out.push_back(static_cast<char>(0xC0 | (codePoint >> 6)));
            out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xE0 | (codePoint >> 12)));
            out.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        }
    }

    unsigned parseHex4()
    {
        unsigned value = 0;
        for (int index = 0; index < 4; ++index) {
            const char digit = take();
            value <<= 4;
            if (digit >= '0' && digit <= '9')
                value |= static_cast<unsigned>(digit - '0');
            else if (digit >= 'a' && digit <= 'f')
                value |= static_cast<unsigned>(digit - 'a' + 10);
            else if (digit >= 'A' && digit <= 'F')
                value |= static_cast<unsigned>(digit - 'A' + 10);
            else
                throw std::runtime_error("invalid JSON unicode escape");
        }
        return value;
    }

    std::string parseString()
    {
        require(consume('"'), "expected JSON string");
        std::string out;
        while (true) {
            require(position_ < text_.size(), "unterminated JSON string");
            const unsigned char character = static_cast<unsigned char>(take());
            if (character == '"')
                break;
            if (character == '\\') {
                const char escape = take();
                switch (escape) {
                case '"':
                    out.push_back('"');
                    break;
                case '\\':
                    out.push_back('\\');
                    break;
                case '/':
                    out.push_back('/');
                    break;
                case 'b':
                    out.push_back('\b');
                    break;
                case 'f':
                    out.push_back('\f');
                    break;
                case 'n':
                    out.push_back('\n');
                    break;
                case 'r':
                    out.push_back('\r');
                    break;
                case 't':
                    out.push_back('\t');
                    break;
                case 'u':
                    appendUtf8(out, parseHex4());
                    break;
                default:
                    throw std::runtime_error("invalid JSON escape");
                }
            } else {
                require(character >= 0x20, "unescaped control character in JSON string");
                out.push_back(static_cast<char>(character));
            }
        }
        return out;
    }

    Json parseNumber()
    {
        const std::size_t start = position_;
        if (position_ < text_.size() && text_[position_] == '-')
            ++position_;
        require(position_ < text_.size() && text_[position_] >= '0' &&
                    text_[position_] <= '9',
                "invalid JSON number");
        if (text_[position_] == '0') {
            ++position_;
        } else {
            while (position_ < text_.size() && text_[position_] >= '0' &&
                   text_[position_] <= '9')
                ++position_;
        }
        if (position_ < text_.size() && text_[position_] == '.') {
            ++position_;
            require(position_ < text_.size() && text_[position_] >= '0' &&
                        text_[position_] <= '9',
                    "invalid JSON fraction");
            while (position_ < text_.size() && text_[position_] >= '0' &&
                   text_[position_] <= '9')
                ++position_;
        }
        if (position_ < text_.size() &&
            (text_[position_] == 'e' || text_[position_] == 'E')) {
            ++position_;
            if (position_ < text_.size() &&
                (text_[position_] == '+' || text_[position_] == '-'))
                ++position_;
            require(position_ < text_.size() && text_[position_] >= '0' &&
                        text_[position_] <= '9',
                    "invalid JSON exponent");
            while (position_ < text_.size() && text_[position_] >= '0' &&
                   text_[position_] <= '9')
                ++position_;
        }
        Json value;
        value.type = Json::Type::Number;
        value.text = text_.substr(start, position_ - start);
        return value;
    }

    Json parseArray()
    {
        require(consume('['), "expected JSON array");
        Json value;
        value.type = Json::Type::Array;
        skipWhitespace();
        if (consume(']'))
            return value;
        while (true) {
            skipWhitespace();
            value.array.push_back(parseValue());
            skipWhitespace();
            if (consume(']'))
                break;
            require(consume(','), "expected comma in JSON array");
        }
        return value;
    }

    Json parseObject()
    {
        require(consume('{'), "expected JSON object");
        Json value;
        value.type = Json::Type::Object;
        skipWhitespace();
        if (consume('}'))
            return value;
        while (true) {
            skipWhitespace();
            const std::string key = parseString();
            skipWhitespace();
            require(consume(':'), "expected colon in JSON object");
            skipWhitespace();
            const auto inserted = value.object.emplace(key, parseValue());
            require(inserted.second, "duplicate JSON object key " + key);
            skipWhitespace();
            if (consume('}'))
                break;
            require(consume(','), "expected comma in JSON object");
        }
        return value;
    }

    Json parseValue()
    {
        skipWhitespace();
        require(position_ < text_.size(), "unexpected end of JSON value");
        const char character = text_[position_];
        if (character == '{')
            return parseObject();
        if (character == '[')
            return parseArray();
        if (character == '"') {
            Json value;
            value.type = Json::Type::String;
            value.text = parseString();
            return value;
        }
        if (character == '-' || (character >= '0' && character <= '9'))
            return parseNumber();
        if (character == 't') {
            expectLiteral("true");
            Json value;
            value.type = Json::Type::Bool;
            value.boolean = true;
            return value;
        }
        if (character == 'f') {
            expectLiteral("false");
            Json value;
            value.type = Json::Type::Bool;
            value.boolean = false;
            return value;
        }
        if (character == 'n') {
            expectLiteral("null");
            return Json();
        }
        throw std::runtime_error("invalid JSON value");
    }
};

Json parseJson(const std::string &text)
{
    return JsonParser(text).parseDocument();
}

// ---------------------------------------------------------------------------
// Independent naming oracles for report comparison.

std::string phaseName(RunPhase phase)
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

std::string sourcePhaseName(SourcePhase phase)
{
    switch (phase) {
    case SourcePhase::Visible:
        return "visible";
    case SourcePhase::Complementary:
        return "complementary";
    }
    return "visible";
}

std::string sourceRoleName(SourceRole role)
{
    return role == SourceRole::Chosen ? "chosen" : "paired";
}

std::string shellRoleName(ShellRole role)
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

std::string outcomeName(Outcome outcome)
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

ShellRole toToolsShellRole(fixtures::FixtureShellRole role)
{
    switch (role) {
    case fixtures::FixtureShellRole::Chosen:
        return ShellRole::Chosen;
    case fixtures::FixtureShellRole::Paired:
        return ShellRole::Paired;
    case fixtures::FixtureShellRole::Hidden:
        return ShellRole::Hidden;
    }
    return ShellRole::Hidden;
}

Outcome toToolsOutcome(fixtures::FixtureOutcome outcome)
{
    switch (outcome) {
    case fixtures::FixtureOutcome::Applied:
        return Outcome::Applied;
    case fixtures::FixtureOutcome::Unchanged:
        return Outcome::Unchanged;
    case fixtures::FixtureOutcome::Rejected:
        return Outcome::Rejected;
    }
    return Outcome::Rejected;
}

// Independent geometry and role oracles from the architecture spine formulas.
void checkObservationFormulas(const Observation &observation, bool alternating,
                              bool complementaryDisplay)
{
    const std::int64_t frame = std::max<std::int64_t>(0, std::min<std::int64_t>(600, observation.frame));
    const std::int64_t expectedWaves =
        (static_cast<std::int64_t>(observation.resolution) * frame + 59) / 60;
    EXPECT_MSG(observation.waves.size() == static_cast<std::size_t>(expectedWaves),
               "wave count matches ceil(N*frame/60)");
    EXPECT_NEAR(observation.sourceX,
                observation.av * (double(frame) / 60.0), 1e-12);
    EXPECT(observation.waves.size() == observation.shellRoles.size());

    for (std::size_t index = 0; index < observation.waves.size(); ++index) {
        const WaveObservation &wave = observation.waves[index];
        const double emissionTime =
            double(wave.emission) / double(std::max(1, wave.resolution));
        const double radius = double(frame) / 60.0 - emissionTime;
        EXPECT(wave.emission == static_cast<std::int64_t>(index));
        EXPECT(wave.resolution == observation.resolution);
        EXPECT(wave.resolution >= 1);
        EXPECT(radius > 0.0);
        EXPECT_NEAR(wave.emissionTime, emissionTime, 1e-12);
        EXPECT_NEAR(wave.radius, radius, 1e-12);
        EXPECT_NEAR(wave.centerX, observation.av * emissionTime, 1e-12);

        ShellRole expectedRole = ShellRole::Chosen;
        if (alternating) {
            const std::int64_t impulse = wave.emission / std::max(1, wave.resolution);
            if (complementaryDisplay) {
                expectedRole = impulse % 2 == 0 ? ShellRole::Chosen : ShellRole::Paired;
            } else {
                const bool sharedBoundary =
                    wave.emission % std::max(1, wave.resolution) == 0;
                expectedRole = (impulse % 2 == 0 || sharedBoundary) ? ShellRole::Chosen
                                                                    : ShellRole::Hidden;
            }
        }
        EXPECT(observation.shellRoles[index] == expectedRole);
    }

    SourceRole expectedSource = SourceRole::Chosen;
    if (alternating) {
        const std::int64_t bounded = std::max<std::int64_t>(0, std::min<std::int64_t>(600, observation.frame));
        expectedSource = ((bounded / 60) % 2 == 0) ? SourceRole::Chosen : SourceRole::Paired;
    }
    EXPECT(observation.sourceRole == expectedSource);
    const SourcePhase expectedPhase =
        (alternating && ((std::max<std::int64_t>(0, std::min<std::int64_t>(600, observation.frame)) / 60) % 2 != 0))
            ? SourcePhase::Complementary
            : SourcePhase::Visible;
    EXPECT(observation.sourcePhase == expectedPhase);
}

void expectObservationAgainstFixture(const Observation &observation,
                                     const fixtures::SnapshotExpectation &expected,
                                     const std::string &label, int line)
{
    expect(observation.runId == expected.runId, label + ".runId", line);
    expect(observation.revision == expected.revision, label + ".revision", line);
    expect(observation.phase == toToolsPhase(expected.phase), label + ".phase", line);
    expect(observation.frame == expected.frame, label + ".frame", line);
    expectNear(observation.av, expected.av, 1e-12, label + ".av", line);
    expect(observation.resolution == expected.resolution, label + ".resolution", line);
    expect(observation.alternating == expected.alternating, label + ".alternating", line);
    expect(observation.sourcePhase == toToolsSourcePhase(expected.sourcePhase),
           label + ".sourcePhase", line);
    expectNear(observation.sourceX, expected.sourceX, 1e-12, label + ".sourceX", line);
    expect(observation.waves.size() == expected.waveCount, label + ".waveCount", line);
}

void expectRoleCount(const std::vector<ShellRole> &roles, const fixtures::RoleCount &expected,
                     const char *label, int line)
{
    const std::size_t chosen =
        std::count(roles.begin(), roles.end(), ShellRole::Chosen);
    const std::size_t paired =
        std::count(roles.begin(), roles.end(), ShellRole::Paired);
    const std::size_t hidden =
        std::count(roles.begin(), roles.end(), ShellRole::Hidden);
    expect(chosen == expected.chosen, std::string(label) + ".chosen", line);
    expect(paired == expected.paired, std::string(label) + ".paired", line);
    expect(hidden == expected.hidden, std::string(label) + ".hidden", line);
}

void expectShellRoles(const Observation &observation,
                      const std::vector<fixtures::FixtureShellRole> &expected,
                      const char *label, int line)
{
    expect(observation.shellRoles.size() == expected.size(), std::string(label) + ".size", line);
    const std::size_t limit = std::min(observation.shellRoles.size(), expected.size());
    for (std::size_t index = 0; index < limit; ++index) {
        expect(observation.shellRoles[index] == toToolsShellRole(expected[index]),
               std::string(label) + "[" + std::to_string(index) + "]", line);
    }
}

void expectObservationMatchesJson(const Observation &observation, const Json &json)
{
    EXPECT(json.at("runId").asUint64() == observation.runId);
    EXPECT(json.at("revision").asUint64() == observation.revision);
    EXPECT(json.at("phase").asString() == phaseName(observation.phase));
    EXPECT(json.at("frame").asInt64() == observation.frame);
    EXPECT(json.at("av").asDouble() == observation.av);
    EXPECT(json.at("resolution").asInt64() == observation.resolution);
    EXPECT(json.at("alternating").asBool() == observation.alternating);
    EXPECT(json.at("sourcePhase").asString() == sourcePhaseName(observation.sourcePhase));
    EXPECT(json.at("sourceX").asDouble() == observation.sourceX);
    const Json &waves = json.at("waves");
    require(waves.type == Json::Type::Array, "waves is not an array");
    EXPECT(waves.array.size() == observation.waves.size());
    for (std::size_t index = 0;
         index < std::min(waves.array.size(), observation.waves.size()); ++index) {
        const Json &waveJson = waves.array[index];
        const WaveObservation &wave = observation.waves[index];
        EXPECT(waveJson.at("emission").asInt64() == wave.emission);
        EXPECT(waveJson.at("centerX").asDouble() == wave.centerX);
        EXPECT(waveJson.at("radius").asDouble() == wave.radius);
        EXPECT(waveJson.at("resolution").asInt64() == wave.resolution);
        EXPECT(waveJson.at("emissionTime").asDouble() == wave.emissionTime);
    }
    EXPECT(json.at("sourceRole").asString() == sourceRoleName(observation.sourceRole));
    const Json &shells = json.at("shellRoles");
    require(shells.type == Json::Type::Array, "shellRoles is not an array");
    EXPECT(shells.array.size() == observation.shellRoles.size());
    for (std::size_t index = 0;
         index < std::min(shells.array.size(), observation.shellRoles.size()); ++index) {
        EXPECT(shells.array[index].asString() == shellRoleName(observation.shellRoles[index]));
    }
}

void expectReportMatchesResult(const std::string &stdoutText, const RunResult &result)
{
    const Json report = parseJson(stdoutText);
    EXPECT(report.at("formatVersion").asInt64() == result.formatVersion);
    EXPECT(report.at("caseId").asString() == result.caseId);
    expectObservationMatchesJson(result.initial, report.at("initial"));
    const Json &commands = report.at("commands");
    require(commands.type == Json::Type::Array, "commands is not an array");
    EXPECT(commands.array.size() == result.steps.size());
    for (std::size_t index = 0;
         index < std::min(commands.array.size(), result.steps.size()); ++index) {
        const Json &stepJson = commands.array[index];
        const Step &step = result.steps[index];
        EXPECT(stepJson.at("ordinal").asInt64() == static_cast<std::int64_t>(step.ordinal));
        EXPECT(stepJson.at("command").asString() == step.command);
        EXPECT(stepJson.at("outcome").asString() == outcomeName(step.outcome));
        EXPECT(stepJson.at("reason").asString() == step.reason);
        expectObservationMatchesJson(step.observation, stepJson.at("observation"));
    }
    return;
}

void expectReferenceFixture(const RunResult &result)
{
    EXPECT(result.diagnostics.empty());
    expectObservationAgainstFixture(result.initial, fixtures::referenceInitial,
                                    "referenceInitial", __LINE__);
    EXPECT(result.initial.sourceRole == SourceRole::Chosen);
    EXPECT(result.initial.shellRoles.empty());
    checkObservationFormulas(result.initial, true, false);

    EXPECT(result.steps.size() == fixtures::referenceTrace.size());
    for (std::size_t index = 0;
         index < std::min(result.steps.size(), fixtures::referenceTrace.size()); ++index) {
        const fixtures::ReferenceStep &expected = fixtures::referenceTrace[index];
        const Step &step = result.steps[index];
        EXPECT(step.ordinal == index);
        EXPECT(step.outcome == toToolsOutcome(expected.outcome));
        EXPECT(step.reason.empty());
        expectObservationAgainstFixture(step.observation, expected.state,
                                        std::string(expected.label), __LINE__);
        EXPECT(step.observation.sourceRole == toToolsSourceRole(expected.sourceRole));
        expectRoleCount(step.observation.shellRoles, expected.displayOff,
                        expected.label.data(), __LINE__);
        checkObservationFormulas(step.observation, true, false);
    }

    // Ordered independent shell samples pin the 60/61 boundary and N=5 resample.
    const fixtures::ShellRoleSample &frame60N2 = fixtures::referenceShellSamples[0];
    expectShellRoles(result.steps[1].observation, frame60N2.displayOff,
                     "frame-60-alternating-on-n2", __LINE__);
    EXPECT(result.steps[1].observation.sourceRole == toToolsSourceRole(frame60N2.sourceRole));

    const fixtures::ShellRoleSample &frame61N2 = fixtures::referenceShellSamples[1];
    expectShellRoles(result.steps[2].observation, frame61N2.displayOff,
                     "frame-61-alternating-on-n2", __LINE__);
    EXPECT(result.steps[2].observation.sourceRole == toToolsSourceRole(frame61N2.sourceRole));
    EXPECT(result.steps[1].observation.waves.size() == 2);
    EXPECT(result.steps[2].observation.waves.size() == 3);
    EXPECT(result.steps[2].observation.waves[2].emission == 2);
    EXPECT(result.steps[2].observation.shellRoles[2] == ShellRole::Chosen);

    const fixtures::ShellRoleSample &frame61N5 = fixtures::referenceShellSamples[2];
    expectShellRoles(result.steps[5].observation, frame61N5.displayOff,
                     "frame-61-alternating-on-n5", __LINE__);
    EXPECT(result.steps[5].observation.sourceRole == toToolsSourceRole(frame61N5.sourceRole));

    const auto endpoint = std::find_if(
        fixtures::endpointCounts.begin(), fixtures::endpointCounts.end(),
        [](const fixtures::EndpointCount &entry) { return entry.resolution == 5; });
    require(endpoint != fixtures::endpointCounts.end(), "missing resolution 5 endpoint fixture");
    EXPECT(result.steps[7].observation.waves.size() == endpoint->emitted);
    expectRoleCount(result.steps[7].observation.shellRoles, endpoint->displayOff,
                    "endpoint-resolution-5", __LINE__);
    EXPECT_NEAR(result.steps[7].observation.sourceX, fixtures::finalSourceX, 1e-12);
}

// ---------------------------------------------------------------------------
// Process execution with an isolated environment.

struct EnvSpec
{
    std::vector<std::string> unset;
    std::map<std::string, std::string> set;
};

struct ProcessResult
{
    int exitCode = -1;
    std::string out;
    std::string err;
};

enum class StdoutMode { Capture, DevFull, ClosedPipe };

std::string cliExecutable;

ProcessResult spawnProcess(const std::vector<std::string> &args, const EnvSpec &envSpec,
                           StdoutMode stdoutMode = StdoutMode::Capture)
{
    require(!cliExecutable.empty(), "chaos-headless executable path is unknown");
    std::vector<std::string> argvStorage;
    argvStorage.push_back(cliExecutable);
    argvStorage.insert(argvStorage.end(), args.begin(), args.end());
    std::vector<char *> argv;
    argv.reserve(argvStorage.size() + 1);
    for (std::string &entry : argvStorage)
        argv.push_back(entry.data());
    argv.push_back(nullptr);

    std::vector<std::string> envStorage;
    for (char **entry = environ; entry && *entry; ++entry) {
        const std::string text = *entry;
        const std::size_t equals = text.find('=');
        const std::string key = equals == std::string::npos ? text : text.substr(0, equals);
        if (std::find(envSpec.unset.begin(), envSpec.unset.end(), key) != envSpec.unset.end())
            continue;
        if (envSpec.set.find(key) != envSpec.set.end())
            continue;
        envStorage.push_back(text);
    }
    for (const auto &entry : envSpec.set)
        envStorage.push_back(entry.first + "=" + entry.second);
    std::vector<char *> envp;
    envp.reserve(envStorage.size() + 1);
    for (std::string &entry : envStorage)
        envp.push_back(entry.data());
    envp.push_back(nullptr);

    int stdoutPipe[2] = {-1, -1};
    if (stdoutMode == StdoutMode::Capture || stdoutMode == StdoutMode::ClosedPipe) {
        require(pipe(stdoutPipe) == 0, "pipe failed");
        if (stdoutMode == StdoutMode::ClosedPipe) {
            close(stdoutPipe[0]);
            stdoutPipe[0] = -1;
        }
    }
    int stderrPipe[2];
    require(pipe(stderrPipe) == 0, "pipe failed");
    const pid_t pid = fork();
    require(pid >= 0, "fork failed");
    if (pid == 0) {
        if (stdoutPipe[0] >= 0)
            close(stdoutPipe[0]);
        if (stdoutPipe[1] >= 0) {
            dup2(stdoutPipe[1], STDOUT_FILENO);
            close(stdoutPipe[1]);
        } else if (stdoutMode == StdoutMode::DevFull) {
            const int full = open("/dev/full", O_WRONLY);
            if (full < 0)
                _exit(127);
            dup2(full, STDOUT_FILENO);
            close(full);
        }
        close(stderrPipe[0]);
        dup2(stderrPipe[1], STDERR_FILENO);
        close(stderrPipe[1]);
        execve(cliExecutable.c_str(), argv.data(), envp.data());
        _exit(127);
    }
    if (stdoutPipe[1] >= 0)
        close(stdoutPipe[1]);
    close(stderrPipe[1]);

    ProcessResult result;
    struct pollfd descriptors[2] = {
        {stdoutPipe[0], POLLIN, 0},
        {stderrPipe[0], POLLIN, 0},
    };
    bool open[2] = {stdoutPipe[0] >= 0, true};
    while (open[0] || open[1]) {
        const int ready = poll(descriptors, 2, -1);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            throw std::runtime_error("poll failed");
        }
        for (int index = 0; index < 2; ++index) {
            if (!open[index] || !(descriptors[index].revents & (POLLIN | POLLHUP | POLLERR)))
                continue;
            char buffer[4096];
            const ssize_t count = read(descriptors[index].fd, buffer, sizeof(buffer));
            if (count > 0) {
                (index == 0 ? result.out : result.err).append(buffer,
                                                              static_cast<std::size_t>(count));
            } else if (count == 0 ||
                       (count < 0 && errno != EINTR && errno != EAGAIN)) {
                close(descriptors[index].fd);
                open[index] = false;
            }
        }
    }

    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR)
            throw std::runtime_error("waitpid failed");
    }
    if (WIFEXITED(status))
        result.exitCode = WEXITSTATUS(status);
    else
        result.exitCode = -1;
    return result;
}

struct TempDirectory
{
    fs::path path;

    TempDirectory()
    {
        char pattern[] = "/tmp/chaos-tools-cli-XXXXXX";
        const char *created = mkdtemp(pattern);
        if (!created)
            throw std::runtime_error("mkdtemp failed");
        path = created;
    }

    ~TempDirectory()
    {
        std::error_code error;
        fs::remove_all(path, error);
    }

    TempDirectory(const TempDirectory &) = delete;
    TempDirectory &operator=(const TempDirectory &) = delete;
};

std::string readBytes(const fs::path &path)
{
    std::ifstream input(path, std::ios::binary);
    require(static_cast<bool>(input), "could not read " + path.string());
    return std::string(std::istreambuf_iterator<char>(input),
                       std::istreambuf_iterator<char>());
}

void writeBytes(const fs::path &path, const std::string &bytes)
{
    std::ofstream output(path, std::ios::binary);
    require(static_cast<bool>(output), "could not write " + path.string());
    output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

std::vector<std::string> treeSnapshot(const fs::path &root)
{
    std::vector<std::string> entries;
    for (const fs::directory_entry &entry :
         fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied)) {
        const fs::path relative = fs::relative(entry.path(), root);
        if (entry.is_directory()) {
            entries.push_back(relative.generic_string() + "/");
        } else {
            entries.push_back(relative.generic_string() + "\n" + readBytes(entry.path()));
        }
    }
    std::sort(entries.begin(), entries.end());
    return entries;
}

EnvSpec ambientEnvironment(const TempDirectory &temp, const std::string &label,
                           const std::string &configBytes, fs::path &configPath)
{
    const fs::path base = temp.path / label;
    fs::create_directories(base / "home");
    fs::create_directories(base / "config");
    fs::create_directories(base / "cache");
    fs::create_directories(base / "data");
    fs::create_directories(base / "state");
    configPath = base / "desktop-config.toml";
    writeBytes(configPath, configBytes);

    EnvSpec env;
    env.unset = {"DISPLAY", "WAYLAND_DISPLAY", "CHAOS_CONFIG_PATH", "HOME",
                 "XDG_CONFIG_HOME", "XDG_CACHE_HOME", "XDG_DATA_HOME", "XDG_STATE_HOME"};
    env.set = {
        {"HOME", (base / "home").string()},
        {"XDG_CONFIG_HOME", (base / "config").string()},
        {"XDG_CACHE_HOME", (base / "cache").string()},
        {"XDG_DATA_HOME", (base / "data").string()},
        {"XDG_STATE_HOME", (base / "state").string()},
        {"CHAOS_CONFIG_PATH", configPath.string()},
    };
    return env;
}

std::vector<std::string> makeArgs(const std::string &caseId, const std::string &av,
                                  const std::string &resolution, const std::string &alternating,
                                  const std::string &complementary,
                                  const std::vector<std::string> &commands)
{
    std::vector<std::string> args = {
        "--case-id", caseId, "--initial-av", av, "--resolution", resolution,
        "--alternating", alternating, "--complementary-display", complementary,
    };
    for (const std::string &command : commands) {
        args.push_back("--command");
        args.push_back(command);
    }
    return args;
}

std::vector<std::string> referenceArgs()
{
    return makeArgs("reference", "0.5", "2", "on", "off",
                    {"start", "advance 60", "advance 1", "pause", "set-av 1",
                     "set-resolution 5", "resume", "advance 539"});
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

fs::path findRepositoryConfig()
{
    std::error_code error;
    fs::path directory = fs::absolute(fs::path("/proc/self/exe"), error);
    if (error)
        return {};
    directory = fs::read_symlink(directory, error).parent_path();
    if (error)
        return {};
    while (!directory.empty()) {
        const fs::path candidate = directory / "src" / "config.toml";
        if (fs::exists(candidate, error) && !error)
            return candidate;
        const fs::path parent = directory.parent_path();
        if (parent == directory)
            break;
        directory = parent;
    }
    return {};
}

// ---------------------------------------------------------------------------
// Tests.

void checkReferenceProcessAndIsolation()
{
    const fs::path repositoryConfig = findRepositoryConfig();
    const bool hasRepositoryConfig = !repositoryConfig.empty();
    std::string repositoryConfigBefore;
    if (hasRepositoryConfig)
        repositoryConfigBefore = readBytes(repositoryConfig);

    TempDirectory temp;
    fs::path configPathA;
    fs::path configPathB;
    const EnvSpec envA = ambientEnvironment(temp, "ambient-a",
                                           "desktop-config-bytes-A\n", configPathA);
    const EnvSpec envB = ambientEnvironment(temp, "ambient-b",
                                           "different-desktop-config-bytes-B\n", configPathB);
    const std::vector<std::string> beforeA = treeSnapshot(temp.path / "ambient-a");
    const std::vector<std::string> beforeB = treeSnapshot(temp.path / "ambient-b");

    const std::vector<std::string> args = referenceArgs();
    const ProcessResult first = spawnProcess(args, envA);
    EXPECT(first.exitCode == 0);
    EXPECT(first.err.empty());
    EXPECT(!first.out.empty());

    const ProcessResult second = spawnProcess(args, envB);
    EXPECT(second.exitCode == 0);
    EXPECT(second.err.empty());
    EXPECT(first.out == second.out);

    const RunResult direct = runCase(referenceCase());
    expectReferenceFixture(direct);
    expectReportMatchesResult(first.out, direct);
    expectReportMatchesResult(second.out, direct);

    const std::string sentinelA = "desktop-config-bytes-A\n";
    const std::string sentinelB = "different-desktop-config-bytes-B\n";
    EXPECT(readBytes(configPathA) == sentinelA);
    EXPECT(readBytes(configPathB) == sentinelB);
    EXPECT(treeSnapshot(temp.path / "ambient-a") == beforeA);
    EXPECT(treeSnapshot(temp.path / "ambient-b") == beforeB);
    if (hasRepositoryConfig)
        EXPECT(readBytes(repositoryConfig) == repositoryConfigBefore);
}

void checkCommandTokenForms()
{
    TempDirectory temp;
    fs::path configPath;
    const EnvSpec env = ambientEnvironment(temp, "tokens", "sentinel\n", configPath);

    std::vector<std::string> args = {
        "--case-id", "tokens", "--initial-av", "0.5", "--resolution", "2",
        "--alternating", "on", "--complementary-display", "off",
        "--command", "start",
        "--command", "advance", "60",
        "--command", "pause",
    };
    const ProcessResult result = spawnProcess(args, env);
    EXPECT(result.exitCode == 0);
    EXPECT(result.err.empty());
    const Json report = parseJson(result.out);
    EXPECT(report.at("formatVersion").asInt64() == 1);
    EXPECT(report.at("caseId").asString() == "tokens");
    const Json &commands = report.at("commands");
    require(commands.type == Json::Type::Array && commands.array.size() == 3,
            "token command report has wrong command count");
    EXPECT(commands.array[0].at("command").asString() == "start");
    EXPECT(commands.array[1].at("command").asString() == "advance 60");
    EXPECT(commands.array[1].at("observation").at("frame").asInt64() == 60);
    EXPECT(commands.array[2].at("command").asString() == "pause");
    EXPECT(commands.array[2].at("observation").at("phase").asString() == "paused");
}

void checkComplementaryDisplayFlag()
{
    TempDirectory temp;
    fs::path configPath;
    const EnvSpec env = ambientEnvironment(temp, "complementary", "sentinel\n", configPath);

    Case scenario;
    scenario.caseId = "complementary";
    scenario.initialAv = 0.5;
    scenario.resolution = 2;
    scenario.alternating = true;
    scenario.complementaryDisplay = true;
    scenario.commands = {Command::start(), Command::advance(60), Command::advance(1)};
    const RunResult direct = runCase(scenario);
    EXPECT(direct.diagnostics.empty());
    expectShellRoles(direct.steps[1].observation,
                     fixtures::referenceShellSamples[0].displayOn,
                     "frame-60-display-on", __LINE__);
    expectShellRoles(direct.steps[2].observation,
                     fixtures::referenceShellSamples[1].displayOn,
                     "frame-61-display-on", __LINE__);
    checkObservationFormulas(direct.steps[1].observation, true, true);
    checkObservationFormulas(direct.steps[2].observation, true, true);

    const ProcessResult cli = spawnProcess(
        makeArgs("complementary", "0.5", "2", "on", "on",
                 {"start", "advance 60", "advance 1"}),
        env);
    EXPECT(cli.exitCode == 0);
    EXPECT(cli.err.empty());
    expectReportMatchesResult(cli.out, direct);
}

void checkOutputFailureExitCodes()
{
    TempDirectory temp;
    fs::path configPath;
    const EnvSpec env = ambientEnvironment(temp, "io-failure", "sentinel\n", configPath);
    const std::vector<std::string> args =
        makeArgs("io-failure", "0.5", "2", "on", "off", {"start", "advance 1"});

    const ProcessResult full = spawnProcess(args, env, StdoutMode::DevFull);
    EXPECT(full.exitCode == 2);

    const ProcessResult broken = spawnProcess(args, env, StdoutMode::ClosedPipe);
    EXPECT(broken.exitCode == 2);
}

void checkUtf8CaseId()
{
    TempDirectory temp;
    fs::path configPath;
    const EnvSpec env = ambientEnvironment(temp, "utf8", "sentinel\n", configPath);
    const std::string caseId = "caf\xc3\xa9";
    const ProcessResult result = spawnProcess(
        makeArgs(caseId, "0.5", "2", "on", "off", {"start"}), env);
    EXPECT(result.exitCode == 0);
    EXPECT(result.err.empty());
    const Json report = parseJson(result.out);
    EXPECT(report.at("caseId").asString() == caseId);
}

void expectInvalidCli(const std::vector<std::string> &args,
                      const std::vector<std::string> &expectedTokens, int line)
{
    TempDirectory temp;
    fs::path configPath;
    const EnvSpec env = ambientEnvironment(temp, "invalid", "sentinel\n", configPath);
    const std::vector<std::string> before = treeSnapshot(temp.path);
    const ProcessResult result = spawnProcess(args, env);
    if (result.exitCode != 2 || !result.out.empty()) {
        ++failures;
        std::cerr << "cli-test.cpp:" << line << ": invalid CLI invocation expected exit 2 and "
                  << "empty stdout, got exit=" << result.exitCode << " stdout-size="
                  << result.out.size() << " stderr='" << result.err << "'\n";
        return;
    }
    for (const std::string &token : expectedTokens) {
        if (result.err.find(token) == std::string::npos) {
            ++failures;
            std::cerr << "cli-test.cpp:" << line << ": stderr lacks '" << token
                      << "': '" << result.err << "'\n";
        }
    }
    EXPECT(treeSnapshot(temp.path) == before);
    EXPECT(readBytes(configPath) == "sentinel\n");
}

void checkInvalidCliInputs()
{
    expectInvalidCli(makeArgs("bad", "-1", "2", "on", "off", {"start"}),
                     {"initial.av", "invalid-av"}, __LINE__);
    expectInvalidCli(makeArgs("bad", "nan", "2", "on", "off", {"start"}),
                     {"initial.av", "invalid-av"}, __LINE__);
    expectInvalidCli(makeArgs("bad", "1e308", "2", "on", "off", {"start"}),
                     {"initial.av", "invalid-av"}, __LINE__);
    expectInvalidCli(makeArgs("bad", "0.5", "3", "on", "off", {"start"}),
                     {"initial.resolution", "invalid-resolution"}, __LINE__);
    expectInvalidCli(makeArgs("bad", "0.5", "2", "maybe", "off", {"start"}),
                     {"initial.alternating", "invalid-option"}, __LINE__);
    expectInvalidCli(makeArgs("bad", "0.5", "2", "on", "true", {"start"}),
                     {"initial.complementaryDisplay", "invalid-option"}, __LINE__);
    expectInvalidCli(makeArgs(std::string("bad\xff", 4), "0.5", "2", "on", "off", {"start"}),
                     {"caseId", "invalid-utf8"}, __LINE__);

    // Valid commands before an invalid command must not execute or print a report.
    expectInvalidCli(makeArgs("bad", "0.5", "2", "on", "off",
                              {"start", "advance 60", "set-av -2"}),
                     {"commands[2].value", "invalid-av"}, __LINE__);
    expectInvalidCli(makeArgs("bad", "0.5", "2", "on", "off",
                              {"start", "set-av 1e308"}),
                     {"commands[1].value", "invalid-av"}, __LINE__);
    expectInvalidCli(makeArgs("bad", "0.5", "2", "on", "off",
                              {"start", "advance 60", "set-resolution 1"}),
                     {"commands[2].resolution", "invalid-resolution"}, __LINE__);
    expectInvalidCli(makeArgs("bad", "0.5", "2", "on", "off",
                              {"start", "advance 0"}),
                     {"commands[1].frames", "invalid-count"}, __LINE__);

    // Malformed command syntax and missing arguments.
    expectInvalidCli(makeArgs("bad", "0.5", "2", "on", "off",
                              {"start", "frobnicate"}),
                     {"commands[1]", "invalid-command"}, __LINE__);
    expectInvalidCli(makeArgs("bad", "0.5", "2", "on", "off", {"set-av"}),
                     {"commands[0]", "invalid-command"}, __LINE__);
    expectInvalidCli(makeArgs("bad", "0.5", "2", "on", "off", {"set-av abc"}),
                     {"commands[0].value", "invalid-av"}, __LINE__);
    expectInvalidCli(makeArgs("bad", "0.5", "2", "on", "off", {"set-resolution nope"}),
                     {"commands[0].resolution", "invalid-resolution"}, __LINE__);
    expectInvalidCli(makeArgs("bad", "0.5", "2", "on", "off", {"advance nope"}),
                     {"commands[0].frames", "invalid-count"}, __LINE__);
    expectInvalidCli(makeArgs("bad", "0.5", "2", "on", "off", {"start extra"}),
                     {"commands[0]", "invalid-command"}, __LINE__);
    {
        std::vector<std::string> args = makeArgs("bad", "0.5", "2", "on", "off", {});
        args.push_back("--command");
        expectInvalidCli(args, {"commands[0]", "invalid-command"}, __LINE__);
    }
    {
        std::vector<std::string> args = {
            "--case-id", "bad", "--resolution", "2", "--alternating", "on",
            "--complementary-display", "off", "--initial-av",
        };
        expectInvalidCli(args, {"initial.av", "missing-argument"}, __LINE__);
    }
    {
        std::vector<std::string> args = makeArgs("bad", "0.5", "2", "on", "off", {});
        args.push_back("--bogus");
        expectInvalidCli(args, {"--bogus", "invalid-option"}, __LINE__);
    }
    {
        std::vector<std::string> args = makeArgs("bad", "0.5", "2", "on", "off", {});
        args.erase(args.begin(), args.begin() + 2); // Remove --case-id and its value.
        expectInvalidCli(args, {"caseId", "missing-argument"}, __LINE__);
    }
}

} // namespace

int main(int argc, char **argv)
{
    try {
        if (argc > 1) {
            cliExecutable = fs::absolute(fs::path(argv[1])).string();
        } else {
            cliExecutable =
                (fs::absolute(fs::path(argv[0])).parent_path() / "chaos-headless").string();
        }
        require(fs::exists(cliExecutable), "chaos-headless executable not found: " + cliExecutable);

        checkReferenceProcessAndIsolation();
        checkCommandTokenForms();
        checkComplementaryDisplayFlag();
        checkOutputFailureExitCodes();
        checkUtf8CaseId();
        checkInvalidCliInputs();
    } catch (const std::exception &error) {
        ++failures;
        std::cerr << "cli-test.cpp: exception: " << error.what() << '\n';
    }

    if (failures != 0) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "cli-test: all checks passed\n";
    return 0;
}
