// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/tools/case.h"
#include "chaos/tools/preset.h"

#include "../../src/tools/internal/sqlite_api.h"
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
#include <sstream>
#include <stdexcept>
#include <stdlib.h>
#include <string>
#include <string_view>
#include <sys/stat.h>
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
// Checked-in report contract validation.

[[noreturn]] void schemaFailure(const std::string &path, const std::string &message)
{
    throw std::runtime_error("at " + path + ": " + message);
}

bool isPrimitiveSchema(const std::string &name)
{
    return name == "string" || name == "integer" || name == "number" ||
           name == "boolean" || name == "null";
}

void validateSchemaPrimitive(const Json &value, const std::string &type,
                             const std::string &path)
{
    if (type == "string") {
        if (value.type != Json::Type::String)
            schemaFailure(path, "expected string");
    } else if (type == "integer") {
        if (value.type != Json::Type::Number)
            schemaFailure(path, "expected integer");
        try {
            (void)value.asInt64();
        } catch (const std::exception &) {
            schemaFailure(path, "expected integer");
        }
    } else if (type == "number") {
        if (value.type != Json::Type::Number)
            schemaFailure(path, "expected number");
        try {
            (void)value.asDouble();
        } catch (const std::exception &) {
            schemaFailure(path, "expected number");
        }
    } else if (type == "boolean") {
        if (value.type != Json::Type::Bool)
            schemaFailure(path, "expected boolean");
    } else if (type == "null") {
        if (value.type != Json::Type::Null)
            schemaFailure(path, "expected null");
    } else {
        schemaFailure("$schema", "unknown primitive " + type);
    }
}

void validateSchemaValue(const Json &value, const Json &schema, const Json &root,
                         const std::string &path);

void validateSchemaObject(const Json &value, const Json &schema, const Json &root,
                          const std::string &path)
{
    if (schema.type != Json::Type::Object)
        schemaFailure("$schema", "schema node is not an object");
    if (schema.object.find("required") == schema.object.end() ||
        schema.object.find("fields") == schema.object.end())
        schemaFailure("$schema", "object schema needs required and fields");

    if (value.type != Json::Type::Object)
        schemaFailure(path, "expected object");

    const Json &fields = schema.at("fields");
    const Json &requiredJson = schema.at("required");
    if (fields.type != Json::Type::Object || requiredJson.type != Json::Type::Array)
        schemaFailure("$schema", "invalid object schema");

    std::map<std::string, Json> allowed = fields.object;
    std::vector<std::string> required;
    for (const Json &entry : requiredJson.array) {
        if (entry.type != Json::Type::String)
            schemaFailure("$schema", "required name is not a string");
        required.push_back(entry.text);
    }

    const auto variants = schema.object.find("variants");
    if (variants != schema.object.end()) {
        const Json &variantsJson = variants->second;
        if (variantsJson.type != Json::Type::Object ||
            variantsJson.object.find("discriminator") == variantsJson.object.end() ||
            variantsJson.object.find("cases") == variantsJson.object.end())
            schemaFailure("$schema", "invalid variants schema");
        const std::string discriminator = variantsJson.at("discriminator").asString();
        const auto discriminatorValue = value.object.find(discriminator);
        if (discriminatorValue == value.object.end() ||
            discriminatorValue->second.type != Json::Type::String ||
            discriminatorValue->second.text.empty())
            schemaFailure(path + "." + discriminator, "missing string discriminator");
        const Json &cases = variantsJson.at("cases");
        if (cases.type != Json::Type::Object)
            schemaFailure("$schema", "variant cases are not an object");
        const auto variant = cases.object.find(discriminatorValue->second.text);
        if (variant == cases.object.end())
            schemaFailure(path + "." + discriminator,
                          "unknown variant " + discriminatorValue->second.text);
        const Json &variantSchema = variant->second;
        if (variantSchema.type != Json::Type::Object ||
            variantSchema.object.find("required") == variantSchema.object.end() ||
            variantSchema.object.find("fields") == variantSchema.object.end())
            schemaFailure("$schema", "invalid variant schema");
        for (const Json &entry : variantSchema.at("required").array) {
            if (entry.type != Json::Type::String)
                schemaFailure("$schema", "variant required name is not a string");
            required.push_back(entry.text);
        }
        for (const auto &entry : variantSchema.at("fields").object) {
            if (!allowed.emplace(entry.first, entry.second).second)
                schemaFailure("$schema", "duplicate field in variant schema " + entry.first);
        }
    }

    for (const std::string &name : required) {
        if (value.object.find(name) == value.object.end())
            schemaFailure(path, "missing required field " + name);
    }
    for (const auto &entry : value.object) {
        const auto field = allowed.find(entry.first);
        if (field == allowed.end())
            schemaFailure(path, "unknown field " + entry.first);
        validateSchemaValue(entry.second, field->second, root,
                            path + "." + entry.first);
    }
}

void validateSchemaValue(const Json &value, const Json &schema, const Json &root,
                         const std::string &path)
{
    if (schema.type == Json::Type::String) {
        if (isPrimitiveSchema(schema.text)) {
            validateSchemaPrimitive(value, schema.text, path);
            return;
        }
        const Json &definitions = root.at("definitions");
        if (definitions.type != Json::Type::Object)
            schemaFailure("$schema", "definitions is not an object");
        const auto definition = definitions.object.find(schema.text);
        if (definition == definitions.object.end())
            schemaFailure("$schema", "unknown definition " + schema.text);
        validateSchemaValue(value, definition->second, root, path);
        return;
    }
    if (schema.type != Json::Type::Object)
        schemaFailure("$schema", "schema node is neither a string nor an object");
    const auto nullable = schema.object.find("nullable");
    if (nullable != schema.object.end()) {
        if (value.type == Json::Type::Null)
            return;
        validateSchemaValue(value, nullable->second, root, path);
        return;
    }
    const auto array = schema.object.find("array");
    if (array != schema.object.end()) {
        if (value.type != Json::Type::Array)
            schemaFailure(path, "expected array");
        for (std::size_t index = 0; index < value.array.size(); ++index)
            validateSchemaValue(value.array[index], array->second, root,
                                path + "[" + std::to_string(index) + "]");
        return;
    }
    validateSchemaObject(value, schema, root, path);
}

const Json &reportSchema()
{
    static const Json schema = [] {
        const fs::path schemaPath =
            fs::path(__FILE__).parent_path() / "report-schema.json";
        std::ifstream input(schemaPath, std::ios::binary);
        require(static_cast<bool>(input),
                "could not read report schema " + schemaPath.string());
        const std::string bytes((std::istreambuf_iterator<char>(input)),
                                std::istreambuf_iterator<char>());
        const Json root = parseJson(bytes);
        require(root.at("schemaVersion").asInt64() == 1,
                "unsupported report schema version");
        return root;
    }();
    return schema;
}

void validateReportContract(const Json &report, const std::string &reportKind, int line)
{
    try {
        const Json &root = reportSchema();
        const Json &reports = root.at("reports");
        if (reports.type != Json::Type::Object)
            schemaFailure("$schema", "reports is not an object");
        const auto reportDefinition = reports.object.find(reportKind);
        if (reportDefinition == reports.object.end() ||
            reportDefinition->second.type != Json::Type::String)
            schemaFailure("$schema", "unknown report kind " + reportKind);
        const Json &definitions = root.at("definitions");
        const auto definition =
            definitions.object.find(reportDefinition->second.text);
        if (definition == definitions.object.end())
            schemaFailure("$schema",
                          "unknown report definition " + reportDefinition->second.text);
        validateSchemaValue(report, definition->second, root, "$");
    } catch (const std::exception &error) {
        ++failures;
        std::cerr << "cli-test.cpp:" << line << ": " << reportKind
                  << " report schema violation " << error.what() << '\n';
    }
}

Json parseReport(const std::string &text, const std::string &reportKind, int line)
{
    Json report = parseJson(text);
    validateReportContract(report, reportKind, line);
    return report;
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
    const Json report = parseReport(stdoutText, "case", __LINE__);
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

// ---------------------------------------------------------------------------
// Replay report comparison helpers.

std::string driveName(DriveMode mode)
{
    return mode == DriveMode::Explicit ? "explicit" : "virtual-elapsed";
}

std::string frameHandlingName(FrameHandling handling)
{
    return handling == FrameHandling::Drop ? "drop" : "slowdown";
}

std::string operationKindName(OperationKind kind)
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

void expectContinuousMatchesJson(const ContinuousExpectation &value, const Json &json)
{
    EXPECT(json.at("value").asDouble() == value.value);
    EXPECT(json.at("absoluteTolerance").asDouble() == value.absoluteTolerance);
}

void expectExpectedWaveMatchesJson(const ExpectedWave &wave, const Json &json)
{
    if (wave.emission)
        EXPECT(json.at("emission").asInt64() == *wave.emission);
    else
        EXPECT(json.object.find("emission") == json.object.end());
    if (wave.centerX)
        expectContinuousMatchesJson(*wave.centerX, json.at("centerX"));
    else
        EXPECT(json.object.find("centerX") == json.object.end());
    if (wave.radius)
        expectContinuousMatchesJson(*wave.radius, json.at("radius"));
    else
        EXPECT(json.object.find("radius") == json.object.end());
    if (wave.resolution)
        EXPECT(json.at("resolution").asInt64() == *wave.resolution);
    else
        EXPECT(json.object.find("resolution") == json.object.end());
    if (wave.emissionTime)
        expectContinuousMatchesJson(*wave.emissionTime, json.at("emissionTime"));
    else
        EXPECT(json.object.find("emissionTime") == json.object.end());
}

void expectExpectedMatchesJson(const ExpectedObservation &expected, const Json &json)
{
    require(json.type == Json::Type::Object, "expected expectation is not an object");
    if (expected.runId)
        EXPECT(json.at("runId").asUint64() == *expected.runId);
    else
        EXPECT(json.object.find("runId") == json.object.end());
    if (expected.revision)
        EXPECT(json.at("revision").asUint64() == *expected.revision);
    else
        EXPECT(json.object.find("revision") == json.object.end());
    if (expected.phase)
        EXPECT(json.at("phase").asString() == phaseName(*expected.phase));
    else
        EXPECT(json.object.find("phase") == json.object.end());
    if (expected.frame)
        EXPECT(json.at("frame").asInt64() == *expected.frame);
    else
        EXPECT(json.object.find("frame") == json.object.end());
    if (expected.av)
        expectContinuousMatchesJson(*expected.av, json.at("av"));
    else
        EXPECT(json.object.find("av") == json.object.end());
    if (expected.resolution)
        EXPECT(json.at("resolution").asInt64() == *expected.resolution);
    else
        EXPECT(json.object.find("resolution") == json.object.end());
    if (expected.alternating)
        EXPECT(json.at("alternating").asBool() == *expected.alternating);
    else
        EXPECT(json.object.find("alternating") == json.object.end());
    if (expected.sourcePhase)
        EXPECT(json.at("sourcePhase").asString() == sourcePhaseName(*expected.sourcePhase));
    else
        EXPECT(json.object.find("sourcePhase") == json.object.end());
    if (expected.sourceX)
        expectContinuousMatchesJson(*expected.sourceX, json.at("sourceX"));
    else
        EXPECT(json.object.find("sourceX") == json.object.end());
    if (expected.waveCount)
        EXPECT(json.at("waveCount").asUint64() ==
               static_cast<std::uint64_t>(*expected.waveCount));
    else
        EXPECT(json.object.find("waveCount") == json.object.end());
    if (expected.waves) {
        const Json &waves = json.at("waves");
        require(waves.type == Json::Type::Array, "expected waves is not an array");
        EXPECT(waves.array.size() == expected.waves->size());
        for (std::size_t index = 0;
             index < std::min(waves.array.size(), expected.waves->size()); ++index)
            expectExpectedWaveMatchesJson((*expected.waves)[index], waves.array[index]);
    } else {
        EXPECT(json.object.find("waves") == json.object.end());
    }
    if (expected.sourceRole)
        EXPECT(json.at("sourceRole").asString() == sourceRoleName(*expected.sourceRole));
    else
        EXPECT(json.object.find("sourceRole") == json.object.end());
    if (expected.shellRoles) {
        const Json &roles = json.at("shellRoles");
        require(roles.type == Json::Type::Array, "expected shellRoles is not an array");
        EXPECT(roles.array.size() == expected.shellRoles->size());
        for (std::size_t index = 0;
             index < std::min(roles.array.size(), expected.shellRoles->size()); ++index)
            EXPECT(roles.array[index].asString() ==
                   shellRoleName((*expected.shellRoles)[index]));
    } else {
        EXPECT(json.object.find("shellRoles") == json.object.end());
    }
}

void expectDivergenceMatchesJson(const Divergence &divergence, const Json &json)
{
    require(json.type == Json::Type::Object, "divergence is not an object");
    EXPECT(json.at("caseId").asString() == divergence.caseId);
    EXPECT(json.at("field").asString() == divergence.field);
    EXPECT(json.at("expected").asString() == divergence.expected);
    EXPECT(json.at("actual").asString() == divergence.actual);
    if (divergence.hasTolerance)
        EXPECT(json.at("tolerance").asDouble() == divergence.tolerance);
    else
        EXPECT(json.at("tolerance").type == Json::Type::Null);
}

void expectCheckpointMatchesJson(const CheckpointResult &checkpoint, const Json &json)
{
    EXPECT(json.at("ordinal").asInt64() ==
           static_cast<std::int64_t>(checkpoint.ordinal));
    EXPECT(json.at("checkpointIndex").asInt64() ==
           static_cast<std::int64_t>(checkpoint.checkpointIndex));
    EXPECT(json.at("passed").asBool() == checkpoint.passed);
    expectExpectedMatchesJson(checkpoint.expected, json.at("expected"));
    expectObservationMatchesJson(checkpoint.actual, json.at("actual"));
    if (checkpoint.passed) {
        EXPECT(json.at("divergence").type == Json::Type::Null);
    } else {
        expectDivergenceMatchesJson(checkpoint.divergence, json.at("divergence"));
    }
}

void expectOperationResultMatchesJson(const OperationResult &operation, const Json &json)
{
    EXPECT(json.at("ordinal").asInt64() ==
           static_cast<std::int64_t>(operation.ordinal));
    EXPECT(json.at("kind").asString() == operationKindName(operation.kind));
    if (operation.kind == OperationKind::Command) {
        EXPECT(json.at("command").asString() == operation.command);
        EXPECT(json.at("outcome").asString() == outcomeName(operation.outcome));
        EXPECT(json.at("reason").asString() == operation.reason);
        EXPECT(json.at("framesAdvanced").asInt64() == operation.framesAdvanced);
    } else if (operation.kind == OperationKind::ElapsedSample) {
        EXPECT(json.at("elapsedNanoseconds").asInt64() ==
               operation.elapsedNanoseconds);
        EXPECT(json.at("outcome").asString() == outcomeName(operation.outcome));
        EXPECT(json.at("reason").asString() == operation.reason);
        EXPECT(json.at("framesAdvanced").asInt64() == operation.framesAdvanced);
    } else if (operation.kind == OperationKind::Checkpoint) {
        if (operation.checkpoint)
            expectCheckpointMatchesJson(*operation.checkpoint, json.at("checkpoint"));
        else
            EXPECT(json.at("checkpoint").type == Json::Type::Null);
    }
    expectObservationMatchesJson(operation.observation, json.at("observation"));
}

void expectScenarioResultMatchesJson(const ScenarioResult &scenario, const Json &json)
{
    EXPECT(json.at("caseId").asString() == scenario.caseId);
    EXPECT(json.at("drive").asString() == driveName(scenario.drive));
    EXPECT(json.at("frameHandling").asString() == frameHandlingName(scenario.frameHandling));
    EXPECT(json.at("passed").asBool() == scenario.passed);
    EXPECT(json.at("executedOperations").asUint64() ==
           static_cast<std::uint64_t>(scenario.executedOperations));
    expectObservationMatchesJson(scenario.initial, json.at("initial"));
    const Json &operations = json.at("operations");
    require(operations.type == Json::Type::Array, "operations is not an array");
    EXPECT(operations.array.size() == scenario.operations.size());
    for (std::size_t index = 0;
         index < std::min(operations.array.size(), scenario.operations.size()); ++index)
        expectOperationResultMatchesJson(scenario.operations[index],
                                         operations.array[index]);
    if (scenario.firstDivergence)
        expectDivergenceMatchesJson(*scenario.firstDivergence,
                                    json.at("firstDivergence"));
    else
        EXPECT(json.at("firstDivergence").type == Json::Type::Null);
}

void expectBatchReportMatchesResult(const std::string &stdoutText,
                                    const BatchResult &result)
{
    const Json report = parseReport(stdoutText, "batch", __LINE__);
    EXPECT(report.at("formatVersion").asInt64() == result.formatVersion);
    EXPECT(report.at("passed").asBool() == result.passed);
    EXPECT(report.at("executedCases").asUint64() ==
           static_cast<std::uint64_t>(result.executedCases));
    EXPECT(report.at("executedOperations").asUint64() ==
           static_cast<std::uint64_t>(result.executedOperations));
    const Json &cases = report.at("cases");
    require(cases.type == Json::Type::Array, "cases is not an array");
    EXPECT(cases.array.size() == result.cases.size());
    for (std::size_t index = 0;
         index < std::min(cases.array.size(), result.cases.size()); ++index)
        expectScenarioResultMatchesJson(result.cases[index], cases.array[index]);
    if (result.firstDivergence)
        expectDivergenceMatchesJson(*result.firstDivergence,
                                    report.at("firstDivergence"));
    else
        EXPECT(report.at("firstDivergence").type == Json::Type::Null);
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

Batch referenceReplayBatch()
{
    Scenario scenario;
    scenario.caseId = "reference";
    scenario.drive = DriveMode::Explicit;
    scenario.frameHandling = FrameHandling::Drop;
    scenario.initialAv = 0.5;
    scenario.resolution = 2;
    scenario.alternating = true;
    scenario.complementaryDisplay = false;

    ExpectedObservation cp60;
    cp60.runId = 1;
    cp60.revision = 2;
    cp60.phase = RunPhase::Running;
    cp60.frame = 60;
    cp60.av = ContinuousExpectation{0.5, 1e-12};
    cp60.resolution = 2;
    cp60.alternating = true;
    cp60.sourcePhase = SourcePhase::Complementary;
    cp60.sourceX = ContinuousExpectation{0.5, 1e-12};
    cp60.waveCount = 2;
    ExpectedWave cp60Wave0;
    cp60Wave0.emission = 0;
    cp60Wave0.centerX = ContinuousExpectation{0.0, 1e-12};
    cp60Wave0.radius = ContinuousExpectation{1.0, 1e-12};
    cp60Wave0.resolution = 2;
    cp60Wave0.emissionTime = ContinuousExpectation{0.0, 1e-12};
    ExpectedWave cp60Wave1;
    cp60Wave1.emission = 1;
    cp60Wave1.centerX = ContinuousExpectation{0.25, 1e-12};
    cp60Wave1.radius = ContinuousExpectation{0.5, 1e-12};
    cp60Wave1.resolution = 2;
    cp60Wave1.emissionTime = ContinuousExpectation{0.5, 1e-12};
    cp60.waves = std::vector<ExpectedWave>({cp60Wave0, cp60Wave1});
    cp60.sourceRole = SourceRole::Paired;
    cp60.shellRoles = std::vector<ShellRole>({ShellRole::Chosen, ShellRole::Chosen});

    ExpectedObservation cp61;
    cp61.phase = RunPhase::Running;
    cp61.frame = 61;
    cp61.sourcePhase = SourcePhase::Complementary;
    cp61.sourceRole = SourceRole::Paired;
    cp61.waveCount = 3;
    cp61.shellRoles = std::vector<ShellRole>(
        {ShellRole::Chosen, ShellRole::Chosen, ShellRole::Chosen});

    ExpectedObservation held;
    held.phase = RunPhase::Held;
    held.frame = 600;
    held.av = ContinuousExpectation{1.0, 1e-12};
    held.resolution = 5;
    held.alternating = true;
    held.sourcePhase = SourcePhase::Visible;
    held.sourceX = ContinuousExpectation{10.0, 1e-12};
    held.waveCount = 50;
    held.sourceRole = SourceRole::Chosen;

    scenario.operations = {
        Operation::fromCommand(Command::start()),
        Operation::fromCommand(Command::advance(60)),
        Operation::fromCheckpoint(cp60),
        Operation::fromCommand(Command::advance(1)),
        Operation::fromCheckpoint(cp61),
        Operation::fromCommand(Command::pause()),
        Operation::fromCommand(Command::setAv(1.0)),
        Operation::fromCommand(Command::setResolution(5)),
        Operation::fromCommand(Command::resume()),
        Operation::fromCommand(Command::advance(539)),
        Operation::fromCheckpoint(held),
    };
    Batch batch;
    batch.cases.push_back(std::move(scenario));
    return batch;
}

std::string referenceReplayDocument()
{
    return R"JSON({"formatVersion":1,"cases":[{"caseId":"reference","drive":"explicit","frameHandling":"drop","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":false},"operations":[
{"command":"start"},
{"command":"advance 60"},
{"checkpoint":{"expect":{"runId":1,"revision":2,"phase":"running","frame":60,"av":{"value":0.5,"absoluteTolerance":1e-12},"resolution":2,"alternating":true,"sourcePhase":"complementary","sourceX":{"value":0.5,"absoluteTolerance":1e-12},"waveCount":2,"waves":[{"emission":0,"centerX":{"value":0,"absoluteTolerance":1e-12},"radius":{"value":1,"absoluteTolerance":1e-12},"resolution":2,"emissionTime":{"value":0,"absoluteTolerance":1e-12}},{"emission":1,"centerX":{"value":0.25,"absoluteTolerance":1e-12},"radius":{"value":0.5,"absoluteTolerance":1e-12},"resolution":2,"emissionTime":{"value":0.5,"absoluteTolerance":1e-12}}],"sourceRole":"paired","shellRoles":["chosen","chosen"]}}},
{"command":"advance 1"},
{"checkpoint":{"expect":{"phase":"running","frame":61,"waveCount":3,"sourcePhase":"complementary","sourceRole":"paired","shellRoles":["chosen","chosen","chosen"]}}},
{"command":"pause"},
{"command":"set-av 1"},
{"command":"set-resolution 5"},
{"command":"resume"},
{"command":"advance 539"},
{"checkpoint":{"expect":{"phase":"held","frame":600,"av":{"value":1,"absoluteTolerance":1e-12},"resolution":5,"alternating":true,"sourcePhase":"visible","sourceX":{"value":10,"absoluteTolerance":1e-12},"waveCount":50,"sourceRole":"chosen"}}}
]}]})JSON";
}

Batch virtualReplayBatch()
{
    Batch batch;
    Scenario drop;
    drop.caseId = "virtual-drop";
    drop.drive = DriveMode::VirtualElapsed;
    drop.frameHandling = FrameHandling::Drop;
    drop.initialAv = 0.5;
    drop.resolution = 2;
    drop.alternating = true;
    drop.complementaryDisplay = false;
    ExpectedObservation expected;
    expected.frame = 60;
    expected.sourcePhase = SourcePhase::Complementary;
    expected.sourceRole = SourceRole::Paired;
    expected.waveCount = 2;
    expected.shellRoles =
        std::vector<ShellRole>({ShellRole::Chosen, ShellRole::Chosen});
    drop.operations = {
        Operation::fromCommand(Command::start()),
        Operation::fromElapsed(1'000'000'000),
        Operation::fromCheckpoint(expected),
    };
    batch.cases.push_back(std::move(drop));

    Scenario slowdown;
    slowdown.caseId = "virtual-slowdown";
    slowdown.drive = DriveMode::VirtualElapsed;
    slowdown.frameHandling = FrameHandling::Slowdown;
    slowdown.initialAv = 0.5;
    slowdown.resolution = 2;
    slowdown.operations = {
        Operation::fromCommand(Command::start()),
        Operation::fromElapsed(16'666'667),
    };
    batch.cases.push_back(std::move(slowdown));
    return batch;
}

std::string virtualReplayDocument()
{
    return R"JSON({"formatVersion":1,"cases":[
{"caseId":"virtual-drop","drive":"virtual-elapsed","frameHandling":"drop","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":false},"operations":[
{"command":"start"},
{"elapsedNanoseconds":1000000000},
{"checkpoint":{"expect":{"frame":60,"sourcePhase":"complementary","sourceRole":"paired","waveCount":2,"shellRoles":["chosen","chosen"]}}}
]},
{"caseId":"virtual-slowdown","drive":"virtual-elapsed","frameHandling":"slowdown","initial":{"av":0.5,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[
{"command":"start"},
{"elapsedNanoseconds":16666667}
]}
]})JSON";
}

std::string shortCasesDocument(std::size_t count)
{
    std::string out = "{\"formatVersion\":1,\"cases\":[";
    for (std::size_t index = 0; index < count; ++index) {
        if (index)
            out.push_back(',');
        out += "{\"caseId\":\"short-" + std::to_string(index) +
               "\",\"drive\":\"explicit\",\"initial\":{\"av\":0.5,"
               "\"resolution\":2,\"alternating\":false,"
               "\"complementaryDisplay\":false},\"operations\":["
               "{\"command\":\"start\"},"
               "{\"checkpoint\":{\"expect\":{\"phase\":\"running\"}}}]}";
    }
    out += "]}";
    return out;
}

std::string virtualLimitDocument(std::size_t operationCount)
{
    std::string out =
        "{\"formatVersion\":1,\"cases\":[{\"caseId\":\"limit\","
        "\"drive\":\"virtual-elapsed\",\"initial\":{\"av\":0.5,"
        "\"resolution\":2,\"alternating\":false,"
        "\"complementaryDisplay\":false},\"operations\":["
        "{\"command\":\"start\"}";
    std::size_t current = 1;
    while (current + 2 <= operationCount) {
        out += ",{\"elapsedNanoseconds\":0}";
        out += ",{\"checkpoint\":{\"expect\":{\"phase\":\"running\"}}}";
        current += 2;
    }
    while (current < operationCount) {
        out += ",{\"elapsedNanoseconds\":0}";
        ++current;
    }
    out += "]}]}";
    return out;
}

void writeScenarioFile(const TempDirectory &temp, const std::string &name,
                       const std::string &bytes)
{
    writeBytes(temp.path / name, bytes);
}

ProcessResult spawnScenario(const std::string &path, const EnvSpec &env,
                            StdoutMode mode = StdoutMode::Capture)
{
    return spawnProcess({"--scenario", path}, env, mode);
}

void expectInvalidScenarioDocument(const std::string &document,
                                   const std::vector<std::string> &expectedTokens,
                                   int line)
{
    TempDirectory temp;
    const fs::path scenarioPath = temp.path / "scenario.json";
    writeBytes(scenarioPath, document);
    fs::path configPath;
    const EnvSpec env = ambientEnvironment(temp, "invalid-scenario", "sentinel\n",
                                           configPath);
    const std::vector<std::string> before = treeSnapshot(temp.path);
    const ProcessResult result = spawnScenario(scenarioPath.string(), env);
    if (result.exitCode != 2 || !result.out.empty()) {
        ++failures;
        std::cerr << "cli-test.cpp:" << line
                  << ": invalid scenario expected exit 2 and empty stdout, got exit="
                  << result.exitCode << " stdout-size=" << result.out.size()
                  << " stderr='" << result.err << "'\n";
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
    const Json report = parseReport(result.out, "case", __LINE__);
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
    const Json report = parseReport(result.out, "case", __LINE__);
    EXPECT(report.at("caseId").asString() == caseId);
}

void expectInvalidCli(const std::vector<std::string> &args,
                      const std::vector<std::string> &expectedTokens, int line);

void expectJsonObservationAgainstFixture(const Json &observation,
                                         const fixtures::SnapshotExpectation &expected,
                                         const std::string &label, int line)
{
    expect(observation.at("runId").asUint64() == expected.runId,
           label + ".runId", line);
    expect(observation.at("revision").asUint64() == expected.revision,
           label + ".revision", line);
    expect(observation.at("phase").asString() == phaseName(toToolsPhase(expected.phase)),
           label + ".phase", line);
    expect(observation.at("frame").asInt64() == expected.frame,
           label + ".frame", line);
    expectNear(observation.at("av").asDouble(), expected.av, 1e-12,
               label + ".av", line);
    expect(observation.at("resolution").asInt64() == expected.resolution,
           label + ".resolution", line);
    expect(observation.at("alternating").asBool() == expected.alternating,
           label + ".alternating", line);
    expect(observation.at("sourcePhase").asString() ==
               sourcePhaseName(toToolsSourcePhase(expected.sourcePhase)),
           label + ".sourcePhase", line);
    expectNear(observation.at("sourceX").asDouble(), expected.sourceX, 1e-12,
               label + ".sourceX", line);
    expect(observation.at("waves").array.size() == expected.waveCount,
           label + ".waveCount", line);
}

void checkScenarioReferenceRepeatAndIsolation()
{
    const fs::path repositoryConfig = findRepositoryConfig();
    const bool hasRepositoryConfig = !repositoryConfig.empty();
    std::string repositoryConfigBefore;
    if (hasRepositoryConfig)
        repositoryConfigBefore = readBytes(repositoryConfig);

    TempDirectory temp;
    writeScenarioFile(temp, "reference.json", referenceReplayDocument());
    const std::string scenarioPath = (temp.path / "reference.json").string();
    fs::path configPathA;
    fs::path configPathB;
    const EnvSpec envA = ambientEnvironment(temp, "scenario-ambient-a",
                                           "scenario-config-bytes-A\n", configPathA);
    const EnvSpec envB = ambientEnvironment(temp, "scenario-ambient-b",
                                           "scenario-config-bytes-B\n", configPathB);
    const std::vector<std::string> beforeA = treeSnapshot(temp.path / "scenario-ambient-a");
    const std::vector<std::string> beforeB = treeSnapshot(temp.path / "scenario-ambient-b");

    const ProcessResult first = spawnScenario(scenarioPath, envA);
    const ProcessResult second = spawnScenario(scenarioPath, envB);
    EXPECT(first.exitCode == 0);
    EXPECT(first.err.empty());
    EXPECT(!first.out.empty());
    EXPECT(second.exitCode == 0);
    EXPECT(second.err.empty());
    EXPECT(first.out == second.out);

    const ProcessResult full = spawnScenario(scenarioPath, envA, StdoutMode::DevFull);
    EXPECT(full.exitCode == 2);
    EXPECT(full.err.find("output: write-error") != std::string::npos);
    const ProcessResult broken =
        spawnScenario(scenarioPath, envA, StdoutMode::ClosedPipe);
    EXPECT(broken.exitCode == 2);
    EXPECT(broken.err.find("output: write-error") != std::string::npos);

    const BatchResult typed = runBatch(referenceReplayBatch());
    EXPECT(typed.diagnostics.empty());
    EXPECT(typed.passed);
    expectBatchReportMatchesResult(first.out, typed);
    expectBatchReportMatchesResult(second.out, typed);

    const Json report = parseReport(first.out, "batch", __LINE__);
    EXPECT(report.at("formatVersion").asInt64() == 1);
    EXPECT(report.at("passed").asBool());
    EXPECT(report.at("executedCases").asUint64() == 1);
    EXPECT(report.at("executedOperations").asUint64() == 11);
    EXPECT(report.at("firstDivergence").type == Json::Type::Null);
    const Json &cases = report.at("cases");
    require(cases.type == Json::Type::Array && cases.array.size() == 1,
            "reference replay report has wrong case count");
    const Json &caseJson = cases.array[0];
    EXPECT(caseJson.at("caseId").asString() == "reference");
    EXPECT(caseJson.at("passed").asBool());
    const Json &operations = caseJson.at("operations");
    require(operations.type == Json::Type::Array && operations.array.size() == 11,
            "reference replay report has wrong operation count");
    for (std::size_t index = 0; index < operations.array.size(); ++index)
        EXPECT(operations.array[index].at("ordinal").asInt64() ==
               static_cast<std::int64_t>(index));
    expectJsonObservationAgainstFixture(caseJson.at("initial"),
                                        fixtures::referenceInitial,
                                        "reference-initial", __LINE__);
    expectJsonObservationAgainstFixture(operations.array[1].at("observation"),
                                        fixtures::referenceTrace[1].state,
                                        "reference-frame60", __LINE__);
    expectJsonObservationAgainstFixture(operations.array[3].at("observation"),
                                        fixtures::referenceTrace[2].state,
                                        "reference-frame61", __LINE__);
    expectJsonObservationAgainstFixture(operations.array[9].at("observation"),
                                        fixtures::referenceTrace[7].state,
                                        "reference-held", __LINE__);
    EXPECT(operations.array[1].at("framesAdvanced").asInt64() == 60);
    EXPECT(operations.array[3].at("framesAdvanced").asInt64() == 1);
    EXPECT(operations.array[9].at("framesAdvanced").asInt64() == 539);
    EXPECT(operations.array[0].at("framesAdvanced").asInt64() == 0);
    const Json &reportedExpected =
        operations.array[2].at("checkpoint").at("expected");
    EXPECT(reportedExpected.at("runId").asUint64() == 1);
    EXPECT(reportedExpected.at("revision").asUint64() == 2);
    EXPECT(reportedExpected.at("waves").array.size() == 2);
    EXPECT(operations.array[1].at("observation").at("sourceRole").asString() ==
           "paired");
    EXPECT(operations.array[1].at("observation").at("shellRoles").array.size() == 2);
    EXPECT(operations.array[3].at("observation").at("shellRoles").array.size() == 3);
    const Json &heldRoles = operations.array[9].at("observation").at("shellRoles");
    EXPECT(heldRoles.array.size() == 50);
    const std::size_t chosen = static_cast<std::size_t>(
        std::count_if(heldRoles.array.begin(), heldRoles.array.end(),
                      [](const Json &role) { return role.asString() == "chosen"; }));
    const std::size_t hidden = static_cast<std::size_t>(
        std::count_if(heldRoles.array.begin(), heldRoles.array.end(),
                      [](const Json &role) { return role.asString() == "hidden"; }));
    EXPECT(chosen == 30);
    EXPECT(hidden == 20);
    EXPECT(caseJson.at("operations").array[2].at("checkpoint").at("passed").asBool());
    EXPECT(caseJson.at("operations").array[10].at("checkpoint").at("passed").asBool());

    EXPECT(readBytes(configPathA) == "scenario-config-bytes-A\n");
    EXPECT(readBytes(configPathB) == "scenario-config-bytes-B\n");
    EXPECT(treeSnapshot(temp.path / "scenario-ambient-a") == beforeA);
    EXPECT(treeSnapshot(temp.path / "scenario-ambient-b") == beforeB);
    if (hasRepositoryConfig)
        EXPECT(readBytes(repositoryConfig) == repositoryConfigBefore);
}

void checkScenarioBatchIsolationAndWrongCheckpoint()
{
    const std::string document = R"JSON({"formatVersion":1,"cases":[
{"caseId":"wrong","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":false},"operations":[
{"command":"start"},{"command":"advance 60"},
{"checkpoint":{"expect":{"waveCount":3}}},
{"command":"advance 1"}
]},
{"caseId":"good","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[
{"command":"start"},{"command":"advance 60"},
{"checkpoint":{"expect":{"frame":60,"waveCount":2}}}
]}
]})JSON";
    TempDirectory temp;
    writeScenarioFile(temp, "batch.json", document);
    const std::string path = (temp.path / "batch.json").string();
    fs::path configPath;
    const EnvSpec env = ambientEnvironment(temp, "wrong-batch", "sentinel\n", configPath);
    const ProcessResult first = spawnScenario(path, env);
    const ProcessResult second = spawnScenario(path, env);
    EXPECT(first.exitCode == 1);
    EXPECT(first.err.empty());
    EXPECT(!first.out.empty());
    EXPECT(second.exitCode == 1);
    EXPECT(second.err.empty());
    EXPECT(first.out == second.out);

    // Library parity for the same batch, including the first divergence.
    Batch typedBatch;
    Scenario wrong;
    wrong.caseId = "wrong";
    wrong.initialAv = 0.5;
    wrong.resolution = 2;
    wrong.alternating = true;
    ExpectedObservation wrongExpected;
    wrongExpected.waveCount = 3;
    wrong.operations = {
        Operation::fromCommand(Command::start()),
        Operation::fromCommand(Command::advance(60)),
        Operation::fromCheckpoint(wrongExpected),
        Operation::fromCommand(Command::advance(1)),
    };
    typedBatch.cases.push_back(wrong);
    Scenario good;
    good.caseId = "good";
    good.initialAv = 0.5;
    good.resolution = 2;
    good.alternating = false;
    ExpectedObservation goodExpected;
    goodExpected.frame = 60;
    goodExpected.waveCount = 2;
    good.operations = {
        Operation::fromCommand(Command::start()),
        Operation::fromCommand(Command::advance(60)),
        Operation::fromCheckpoint(goodExpected),
    };
    typedBatch.cases.push_back(good);
    const BatchResult typed = runBatch(typedBatch);
    expectBatchReportMatchesResult(first.out, typed);

    const Json report = parseReport(first.out, "batch", __LINE__);
    EXPECT(report.at("formatVersion").asInt64() == 1);
    EXPECT(!report.at("passed").asBool());
    EXPECT(report.at("executedCases").asUint64() == 2);
    EXPECT(report.at("executedOperations").asUint64() == 6);
    const Json &cases = report.at("cases");
    require(cases.type == Json::Type::Array && cases.array.size() == 2,
            "wrong-batch report has wrong case count");
    const Json &wrongCase = cases.array[0];
    EXPECT(!wrongCase.at("passed").asBool());
    EXPECT(wrongCase.at("executedOperations").asUint64() == 3);
    EXPECT(wrongCase.at("operations").array.size() == 3);
    const Json &divergence = wrongCase.at("firstDivergence");
    EXPECT(divergence.at("caseId").asString() == "wrong");
    EXPECT(divergence.at("field").asString() == "checkpoint[0].waveCount");
    EXPECT(divergence.at("expected").asString() == "3");
    EXPECT(divergence.at("actual").asString() == "2");
    EXPECT(divergence.at("tolerance").type == Json::Type::Null);
    const Json &goodCase = cases.array[1];
    EXPECT(goodCase.at("passed").asBool());
    EXPECT(goodCase.at("initial").at("runId").asUint64() == 0);
    EXPECT(goodCase.at("initial").at("revision").asUint64() == 0);
    EXPECT(goodCase.at("operations").array[0].at("observation").at("runId").asUint64() == 1);
    EXPECT(goodCase.at("operations").array[0].at("observation").at("revision").asUint64() == 1);
    EXPECT(report.at("firstDivergence").at("caseId").asString() == "wrong");
    EXPECT(report.at("firstDivergence").at("field").asString() ==
           "checkpoint[0].waveCount");

    // Assertion failure plus an input error exits 2 with no report.
    const std::string mixed = R"JSON({"formatVersion":1,"cases":[
{"caseId":"wrong","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":false},"operations":[
{"command":"start"},{"command":"advance 60"},{"checkpoint":{"expect":{"waveCount":3}}}
]},
{"caseId":"invalid","drive":"explicit","initial":{"av":-1,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[{"command":"start"}]}
]})JSON";
    expectInvalidScenarioDocument(mixed, {"cases[1].initial.av", "invalid-av"},
                                  __LINE__);

    // Assertion failure plus an output error exits 2 (error precedence).
    writeScenarioFile(temp, "wrong.json",
                      R"JSON({"formatVersion":1,"cases":[{"caseId":"wrong","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":false},"operations":[{"command":"start"},{"command":"advance 60"},{"checkpoint":{"expect":{"waveCount":3}}}]}]})JSON");
    const std::string wrongPath = (temp.path / "wrong.json").string();
    const ProcessResult full = spawnScenario(wrongPath, env, StdoutMode::DevFull);
    EXPECT(full.exitCode == 2);
    EXPECT(full.err.find("output: write-error") != std::string::npos);
    const ProcessResult broken =
        spawnScenario(wrongPath, env, StdoutMode::ClosedPipe);
    EXPECT(broken.exitCode == 2);
    EXPECT(broken.err.find("output: write-error") != std::string::npos);
}

void checkScenarioLimits()
{
    TempDirectory temp;
    fs::path configPath;
    const EnvSpec env = ambientEnvironment(temp, "scenario-limits", "sentinel\n",
                                           configPath);

    writeScenarioFile(temp, "cases-256.json", shortCasesDocument(256));
    const ProcessResult accepted256 =
        spawnScenario((temp.path / "cases-256.json").string(), env);
    EXPECT(accepted256.exitCode == 0);
    EXPECT(accepted256.err.empty());
    const Json report256 = parseReport(accepted256.out, "batch", __LINE__);
    EXPECT(report256.at("passed").asBool());
    EXPECT(report256.at("executedCases").asUint64() == 256);
    EXPECT(report256.at("executedOperations").asUint64() == 512);
    const Json &cases256 = report256.at("cases");
    EXPECT(cases256.type == Json::Type::Array && cases256.array.size() == 256);
    if (cases256.type == Json::Type::Array && cases256.array.size() == 256) {
        EXPECT(cases256.array.front().at("caseId").asString() == "short-0");
        EXPECT(cases256.array.back().at("caseId").asString() == "short-255");
        bool allPassed = true;
        for (const Json &entry : cases256.array)
            allPassed = allPassed && entry.at("passed").asBool();
        EXPECT(allPassed);
    }
    expectInvalidScenarioDocument(shortCasesDocument(257),
                                  {"cases", "too-many-cases"}, __LINE__);

    writeScenarioFile(temp, "limit-2048.json", virtualLimitDocument(2048));
    const ProcessResult accepted2048 =
        spawnScenario((temp.path / "limit-2048.json").string(), env);
    EXPECT(accepted2048.exitCode == 0);
    EXPECT(accepted2048.err.empty());
    const Json report2048 = parseReport(accepted2048.out, "batch", __LINE__);
    EXPECT(report2048.at("passed").asBool());
    EXPECT(report2048.at("executedCases").asUint64() == 1);
    EXPECT(report2048.at("executedOperations").asUint64() == 2048);
    EXPECT(report2048.at("cases").array[0].at("operations").array.size() == 2048);
    expectInvalidScenarioDocument(virtualLimitDocument(2049),
                                  {"cases[0].operations", "too-many-operations"},
                                  __LINE__);

    // A valid first case does not run when a later batch case exceeds the limit.
    std::string overLimitBatch =
        "{\"formatVersion\":1,\"cases\":["
        "{\"caseId\":\"short-0\",\"drive\":\"explicit\",\"initial\":{\"av\":0.5,"
        "\"resolution\":2,\"alternating\":false,\"complementaryDisplay\":false},"
        "\"operations\":[{\"command\":\"start\"}]},"
        "{\"caseId\":\"limit\",\"drive\":\"virtual-elapsed\",\"initial\":{\"av\":0.5,"
        "\"resolution\":2,\"alternating\":false,\"complementaryDisplay\":false},"
        "\"operations\":[{\"command\":\"start\"}";
    for (int count = 0; count < 1024; ++count) {
        overLimitBatch += ",{\"elapsedNanoseconds\":0}";
        overLimitBatch += ",{\"checkpoint\":{\"expect\":{\"phase\":\"running\"}}}";
    }
    overLimitBatch += "]}]}";
    expectInvalidScenarioDocument(overLimitBatch,
                                  {"cases[1].operations", "too-many-operations"},
                                  __LINE__);

    TempDirectory oversizeTemp;
    const std::string oversizeBytes(8u * 1024u * 1024u + 1u, ' ');
    writeScenarioFile(oversizeTemp, "oversized.json", oversizeBytes);
    fs::path oversizeConfigPath;
    const EnvSpec oversizeEnv = ambientEnvironment(
        oversizeTemp, "scenario-oversize", "sentinel\n", oversizeConfigPath);
    const ProcessResult oversizeResult = spawnScenario(
        (oversizeTemp.path / "oversized.json").string(), oversizeEnv);
    EXPECT(oversizeResult.exitCode == 2);
    EXPECT(oversizeResult.out.empty());
    EXPECT(oversizeResult.err.find("scenario") != std::string::npos);
    EXPECT(oversizeResult.err.find("file-too-large") != std::string::npos);
    EXPECT(readBytes(oversizeConfigPath) == "sentinel\n");

    // A file exactly at the 8 MiB cap is accepted (trailing whitespace is JSON).
    std::string exactBytes = shortCasesDocument(1);
    EXPECT(exactBytes.size() < 8u * 1024u * 1024u);
    exactBytes.resize(8u * 1024u * 1024u, ' ');
    writeScenarioFile(oversizeTemp, "exact-8mib.json", exactBytes);
    const ProcessResult exactResult = spawnScenario(
        (oversizeTemp.path / "exact-8mib.json").string(), oversizeEnv);
    EXPECT(exactResult.exitCode == 0);
    EXPECT(exactResult.err.empty());
    if (exactResult.exitCode == 0) {
        const Json exactReport = parseReport(exactResult.out, "batch", __LINE__);
        EXPECT(exactReport.at("passed").asBool());
        EXPECT(exactReport.at("executedCases").asUint64() == 1);
    }
    EXPECT(readBytes(oversizeConfigPath) == "sentinel\n");
}

void checkScenarioVirtualModeCli()
{
    TempDirectory temp;
    writeScenarioFile(temp, "virtual.json", virtualReplayDocument());
    fs::path configPath;
    const EnvSpec env = ambientEnvironment(temp, "scenario-virtual", "sentinel\n",
                                           configPath);
    const ProcessResult result =
        spawnScenario((temp.path / "virtual.json").string(), env);
    EXPECT(result.exitCode == 0);
    EXPECT(result.err.empty());
    const BatchResult typed = runBatch(virtualReplayBatch());
    EXPECT(typed.diagnostics.empty());
    EXPECT(typed.passed);
    expectBatchReportMatchesResult(result.out, typed);
    const Json report = parseReport(result.out, "batch", __LINE__);
    EXPECT(report.at("executedCases").asUint64() == 2);
    EXPECT(report.at("executedOperations").asUint64() == 5);
    EXPECT(typed.cases.size() == 2);
    if (typed.cases.size() == 2) {
        EXPECT(typed.cases[0].drive == DriveMode::VirtualElapsed);
        EXPECT(typed.cases[0].frameHandling == FrameHandling::Drop);
        EXPECT(typed.cases[1].drive == DriveMode::VirtualElapsed);
        EXPECT(typed.cases[1].frameHandling == FrameHandling::Slowdown);
    }
    const Json &cases = report.at("cases");
    require(cases.type == Json::Type::Array && cases.array.size() == 2,
            "virtual report has wrong case count");
    EXPECT(cases.array[0].at("drive").asString() == "virtual-elapsed");
    EXPECT(cases.array[0].at("frameHandling").asString() == "drop");
    EXPECT(cases.array[1].at("drive").asString() == "virtual-elapsed");
    EXPECT(cases.array[1].at("frameHandling").asString() == "slowdown");
    const Json &dropElapsed = cases.array[0].at("operations").array[1];
    EXPECT(dropElapsed.at("kind").asString() == "elapsed");
    EXPECT(dropElapsed.at("elapsedNanoseconds").asInt64() == 1000000000);
    EXPECT(dropElapsed.at("framesAdvanced").asInt64() == 60);
    EXPECT(dropElapsed.at("observation").at("frame").asInt64() == 60);
    const Json &slowElapsed = cases.array[1].at("operations").array[1];
    EXPECT(slowElapsed.at("framesAdvanced").asInt64() == 1);
    EXPECT(slowElapsed.at("observation").at("frame").asInt64() == 1);
}

void checkScenarioDisplayOnCli()
{
    const std::string document = R"JSON({"formatVersion":1,"cases":[{"caseId":"display-on","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":true},"operations":[{"command":"start"},{"command":"advance 61"},{"checkpoint":{"expect":{"phase":"running","frame":61,"sourcePhase":"complementary","sourceRole":"paired","waveCount":3,"shellRoles":["chosen","chosen","paired"]}}}]}]})JSON";
    TempDirectory temp;
    writeScenarioFile(temp, "display-on.json", document);
    fs::path configPath;
    const EnvSpec env = ambientEnvironment(temp, "scenario-display-on",
                                           "sentinel\n", configPath);
    const ProcessResult result =
        spawnScenario((temp.path / "display-on.json").string(), env);
    EXPECT(result.exitCode == 0);
    EXPECT(result.err.empty());
    const Json report = parseReport(result.out, "batch", __LINE__);
    EXPECT(report.at("passed").asBool());
    const Json &roles = report.at("cases").array[0].at("operations").array[2]
                            .at("observation").at("shellRoles");
    require(roles.type == Json::Type::Array && roles.array.size() == 3,
            "display-on report has wrong shell role count");
    EXPECT(roles.array[0].asString() == "chosen");
    EXPECT(roles.array[1].asString() == "chosen");
    EXPECT(roles.array[2].asString() == "paired");
}

void checkScenarioReportDetailsCli()
{
    const std::string document = R"JSON({"formatVersion":1,"cases":[
{"caseId":"continuous","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":false},"operations":[
{"command":"start"},{"command":"advance 60"},
{"checkpoint":{"expect":{"sourceX":{"value":0.6,"absoluteTolerance":0.05}}}}
]},
{"caseId":"wave-count","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":false},"operations":[
{"command":"start"},{"command":"advance 60"},
{"checkpoint":{"expect":{"waveCount":3}}}
]},
{"caseId":"wave-size","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":false},"operations":[
{"command":"start"},{"command":"advance 60"},
{"checkpoint":{"expect":{"waves":[{"emission":0}]}}}
]},
{"caseId":"role-size","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":false},"operations":[
{"command":"start"},{"command":"advance 60"},
{"checkpoint":{"expect":{"shellRoles":["chosen"]}}}
]},
{"caseId":"zero-tolerance","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":false},"operations":[
{"command":"start"},{"command":"advance 60"},
{"checkpoint":{"expect":{"sourceX":{"value":0.75,"absoluteTolerance":0}}}}
]}
]})JSON";
    TempDirectory temp;
    writeScenarioFile(temp, "details.json", document);
    fs::path configPath;
    const EnvSpec env = ambientEnvironment(temp, "scenario-details", "sentinel\n",
                                           configPath);
    const ProcessResult result =
        spawnScenario((temp.path / "details.json").string(), env);
    EXPECT(result.exitCode == 1);
    EXPECT(result.err.empty());
    EXPECT(!result.out.empty());

    const auto baseScenario = [](const std::string &caseId) {
        Scenario scenario;
        scenario.caseId = caseId;
        scenario.initialAv = 0.5;
        scenario.resolution = 2;
        scenario.alternating = true;
        scenario.complementaryDisplay = false;
        scenario.operations = {
            Operation::fromCommand(Command::start()),
            Operation::fromCommand(Command::advance(60)),
        };
        return scenario;
    };

    Batch typedBatch;
    Scenario continuous = baseScenario("continuous");
    ExpectedObservation continuousExpected;
    continuousExpected.sourceX = ContinuousExpectation{0.6, 0.05};
    continuous.operations.push_back(
        Operation::fromCheckpoint(continuousExpected));
    typedBatch.cases.push_back(continuous);

    Scenario waveCount = baseScenario("wave-count");
    ExpectedObservation waveCountExpected;
    waveCountExpected.waveCount = 3;
    waveCount.operations.push_back(Operation::fromCheckpoint(waveCountExpected));
    typedBatch.cases.push_back(waveCount);

    Scenario waveSize = baseScenario("wave-size");
    ExpectedObservation waveSizeExpected;
    ExpectedWave wave0;
    wave0.emission = 0;
    waveSizeExpected.waves = std::vector<ExpectedWave>({wave0});
    waveSize.operations.push_back(Operation::fromCheckpoint(waveSizeExpected));
    typedBatch.cases.push_back(waveSize);

    Scenario roleSize = baseScenario("role-size");
    ExpectedObservation roleSizeExpected;
    roleSizeExpected.shellRoles = std::vector<ShellRole>({ShellRole::Chosen});
    roleSize.operations.push_back(Operation::fromCheckpoint(roleSizeExpected));
    typedBatch.cases.push_back(roleSize);

    Scenario zeroTolerance = baseScenario("zero-tolerance");
    ExpectedObservation zeroToleranceExpected;
    zeroToleranceExpected.sourceX = ContinuousExpectation{0.75, 0.0};
    zeroTolerance.operations.push_back(
        Operation::fromCheckpoint(zeroToleranceExpected));
    typedBatch.cases.push_back(zeroTolerance);

    const BatchResult typed = runBatch(typedBatch);
    EXPECT(typed.diagnostics.empty());
    EXPECT(!typed.passed);
    EXPECT(typed.cases.size() == 5);
    expectBatchReportMatchesResult(result.out, typed);

    const Json report = parseReport(result.out, "batch", __LINE__);
    EXPECT(report.at("formatVersion").asInt64() == 1);
    EXPECT(!report.at("passed").asBool());
    EXPECT(report.at("executedCases").asUint64() == 5);
    EXPECT(report.at("executedOperations").asUint64() == 15);
    const Json &cases = report.at("cases");
    require(cases.type == Json::Type::Array && cases.array.size() == 5,
            "details report has wrong case count");
    for (const Json &caseJson : cases.array) {
        EXPECT(caseJson.at("passed").asBool() == false);
        EXPECT(caseJson.at("operations").array[1].at("command").asString() ==
               "advance 60");
        EXPECT(caseJson.at("operations").array[1].at("framesAdvanced").asInt64() ==
               60);
    }

    const Json &continuousDivergence = cases.array[0].at("firstDivergence");
    EXPECT(continuousDivergence.at("caseId").asString() == "continuous");
    EXPECT(continuousDivergence.at("field").asString() ==
           "checkpoint[0].sourceX");
    EXPECT(continuousDivergence.at("expected").asString() == "0.6");
    EXPECT(continuousDivergence.at("actual").asString() == "0.5");
    EXPECT(continuousDivergence.at("tolerance").asDouble() == 0.05);
    const Json &continuousCheckpoint =
        cases.array[0].at("operations").array[2].at("checkpoint");
    EXPECT(continuousCheckpoint.at("passed").asBool() == false);
    EXPECT(continuousCheckpoint.at("expected").at("sourceX").at("value").asDouble() ==
           0.6);
    EXPECT(continuousCheckpoint.at("expected").at("sourceX")
               .at("absoluteTolerance").asDouble() == 0.05);
    EXPECT(continuousCheckpoint.at("divergence").at("field").asString() ==
           "checkpoint[0].sourceX");
    EXPECT(continuousCheckpoint.at("divergence").at("tolerance").asDouble() ==
           0.05);

    const Json &waveCountDivergence = cases.array[1].at("firstDivergence");
    EXPECT(waveCountDivergence.at("field").asString() ==
           "checkpoint[0].waveCount");
    EXPECT(waveCountDivergence.at("expected").asString() == "3");
    EXPECT(waveCountDivergence.at("actual").asString() == "2");
    EXPECT(waveCountDivergence.at("tolerance").type == Json::Type::Null);

    const Json &waveSizeDivergence = cases.array[2].at("firstDivergence");
    EXPECT(waveSizeDivergence.at("field").asString() == "checkpoint[0].waves");
    EXPECT(waveSizeDivergence.at("expected").asString() == "1");
    EXPECT(waveSizeDivergence.at("actual").asString() == "2");
    EXPECT(waveSizeDivergence.at("tolerance").type == Json::Type::Null);
    EXPECT(cases.array[2].at("operations").array[2].at("checkpoint")
               .at("expected").at("waves").array.size() == 1);
    EXPECT(cases.array[2].at("operations").array[2].at("checkpoint")
               .at("actual").at("waves").array.size() == 2);

    const Json &roleSizeDivergence = cases.array[3].at("firstDivergence");
    EXPECT(roleSizeDivergence.at("field").asString() ==
           "checkpoint[0].shellRoles");
    EXPECT(roleSizeDivergence.at("expected").asString() == "1");
    EXPECT(roleSizeDivergence.at("actual").asString() == "2");
    EXPECT(roleSizeDivergence.at("tolerance").type == Json::Type::Null);
    EXPECT(cases.array[3].at("operations").array[2].at("checkpoint")
               .at("expected").at("shellRoles").array.size() == 1);
    EXPECT(cases.array[3].at("operations").array[2].at("checkpoint")
               .at("actual").at("shellRoles").array.size() == 2);

    const Json &zeroToleranceDivergence = cases.array[4].at("firstDivergence");
    EXPECT(zeroToleranceDivergence.at("field").asString() ==
           "checkpoint[0].sourceX");
    EXPECT(zeroToleranceDivergence.at("expected").asString() == "0.75");
    EXPECT(zeroToleranceDivergence.at("actual").asString() == "0.5");
    EXPECT(zeroToleranceDivergence.at("tolerance").type == Json::Type::Number);
    EXPECT(zeroToleranceDivergence.at("tolerance").asDouble() == 0.0);

    EXPECT(report.at("firstDivergence").at("caseId").asString() == "continuous");
    EXPECT(report.at("firstDivergence").at("field").asString() ==
           "checkpoint[0].sourceX");
}

void checkScenarioInvalidDocuments()
{
    const std::string prefix =
        "{\"formatVersion\":1,\"cases\":[{\"caseId\":\"c\",\"drive\":\"explicit\","
        "\"initial\":{\"av\":0.5,\"resolution\":2,\"alternating\":false,"
        "\"complementaryDisplay\":false},\"operations\":[";
    const std::string suffix = "]}]}";
    expectInvalidScenarioDocument("{", {"invalid-json"}, __LINE__);
    expectInvalidScenarioDocument("{\"formatVersion\":1,\"cases\":[]} trailing",
                                  {"invalid-json"}, __LINE__);
    expectInvalidScenarioDocument("{\"formatVersion\":2,\"cases\":[]}",
                                  {"formatVersion", "unsupported-version"}, __LINE__);
    expectInvalidScenarioDocument(
        "{\"formatVersion\":1,\"formatVersion\":1,\"cases\":[]}",
        {"formatVersion", "duplicate-key"}, __LINE__);
    expectInvalidScenarioDocument(
        "{\"formatVersion\":1,\"cases\":[],\"extra\":1}",
        {"extra", "unknown-key"}, __LINE__);
    expectInvalidScenarioDocument("{\"formatVersion\":1}",
                                  {"cases", "missing-field"}, __LINE__);
    expectInvalidScenarioDocument(
        R"({"formatVersion":1,"cases":[{"caseId":"c","drive":"explicit","initial":{"av":1e999,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[]}]})",
        {"cases[0].initial.av", "non-finite"}, __LINE__);
    expectInvalidScenarioDocument(
        R"({"formatVersion":1,"cases":[{"caseId":"c","drive":"explicit","initial":{"av":1e308,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[]}]})",
        {"cases[0].initial.av", "invalid-av"}, __LINE__);
    expectInvalidScenarioDocument(
        R"({"formatVersion":1,"cases":[{"caseId":"c","drive":"warp","initial":{"av":0.5,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[]}]})",
        {"cases[0].drive", "invalid-drive"}, __LINE__);
    expectInvalidScenarioDocument(
        R"({"formatVersion":1,"cases":[{"caseId":"c","drive":"explicit","frameHandling":"warp","initial":{"av":0.5,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[]}]})",
        {"cases[0].frameHandling", "invalid-frame-handling"}, __LINE__);
    expectInvalidScenarioDocument(
        prefix + R"({"checkpoint":{"expect":{"phase":"warp"}}})" + suffix,
        {"cases[0].operations[0].checkpoint.expect.phase", "invalid-phase"},
        __LINE__);
    expectInvalidScenarioDocument(
        prefix +
            R"({"checkpoint":{"expect":{"av":{"value":0.5,"absoluteTolerance":-1}}}})" +
            suffix,
        {"cases[0].operations[0].checkpoint.expect.av.absoluteTolerance",
         "invalid-tolerance"},
        __LINE__);
    expectInvalidScenarioDocument(
        prefix +
            R"({"checkpoint":{"expect":{"waves":[{"radius":{"value":0.5,"absoluteTolerance":-1}}]}}})" +
            suffix,
        {"cases[0].operations[0].checkpoint.expect.waves[0].radius.absoluteTolerance",
         "invalid-tolerance"},
        __LINE__);
    expectInvalidScenarioDocument(prefix + R"({"command":""})" + suffix,
                                  {"cases[0].operations[0]", "invalid-command"},
                                  __LINE__);
    expectInvalidScenarioDocument(prefix + R"({"command":"start extra"})" + suffix,
                                  {"cases[0].operations[0]", "invalid-command"},
                                  __LINE__);
    expectInvalidScenarioDocument(prefix + R"({"command":"advance 60 extra"})" + suffix,
                                  {"cases[0].operations[0]", "invalid-command"},
                                  __LINE__);
    expectInvalidScenarioDocument(
        R"({"formatVersion":1,"cases":[{"caseId":"c","drive":"virtual-elapsed","initial":{"av":0.5,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[{"elapsedNanoseconds":-5}]}]})",
        {"cases[0].operations[0].elapsedNanoseconds", "invalid-elapsed"}, __LINE__);
    expectInvalidScenarioDocument(prefix + R"({"command":"frobnicate"})" + suffix,
                                  {"cases[0].operations[0]", "invalid-command"},
                                  __LINE__);
    expectInvalidScenarioDocument(prefix + R"({"elapsedNanoseconds":1})" + suffix,
                                  {"cases[0].operations[0].elapsedNanoseconds",
                                   "invalid-drive"},
                                  __LINE__);
    expectInvalidScenarioDocument(
        R"({"formatVersion":1,"cases":[{"caseId":"c","drive":"virtual-elapsed","initial":{"av":0.5,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[{"command":"advance 1"}]}]})",
        {"cases[0].operations[0].command", "invalid-drive"}, __LINE__);
    expectInvalidScenarioDocument(
        "{\"formatVersion\":1,\"cases\":[{\"caseId\":\"bad\xff\",\"drive\":\"explicit\","
        "\"initial\":{\"av\":0.5,\"resolution\":2,\"alternating\":false,"
        "\"complementaryDisplay\":false},\"operations\":[]}]}",
        {"cases[0].caseId", "invalid-utf8"}, __LINE__);

    expectInvalidScenarioDocument(std::string(65, '[') + std::string(65, ']'),
                                  {"invalid-json"}, __LINE__);

    // CLI argument and I/O errors use per-test temporary paths.
    TempDirectory missingTemp;
    const std::string missingPath = (missingTemp.path / "missing.json").string();
    expectInvalidCli({"--scenario"}, {"scenario", "missing-argument"}, __LINE__);
    expectInvalidCli({"--scenario", missingPath},
                     {"scenario", "read-error"}, __LINE__);
    TempDirectory directoryTemp;
    expectInvalidCli({"--scenario", directoryTemp.path.string()},
                     {"scenario", "read-error"}, __LINE__);
    expectInvalidCli({"--scenario", missingPath,
                      "--scenario", missingPath},
                     {"--scenario", "duplicate-option"}, __LINE__);
    expectInvalidCli({"--scenario", missingPath,
                      "--case-id", "x"},
                     {"--case-id", "invalid-option"}, __LINE__);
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

// ---------------------------------------------------------------------------
// T3 preset CLI, schema, replay and isolation tests.

std::string presetRealText(double value)
{
    std::ostringstream out;
    out.precision(17);
    out << value;
    std::string text = out.str();
    if (text.find('.') == std::string::npos &&
        text.find('e') == std::string::npos &&
        text.find('E') == std::string::npos)
        text += ".0";
    return text;
}

bool createNonStoreSqlite(const fs::path &path)
{
    sqlite3 *db = nullptr;
    if (sqlite3_open_v2(path.string().c_str(), &db,
                        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE,
                        nullptr) != SQLITE_OK) {
        if (db)
            sqlite3_close_v2(db);
        return false;
    }
    char *message = nullptr;
    const int code = sqlite3_exec(
        db, "CREATE TABLE other (x INTEGER); INSERT INTO other VALUES (7);",
        nullptr, nullptr, &message);
    if (message)
        sqlite3_free(message);
    sqlite3_close_v2(db);
    return code == SQLITE_OK;
}

std::string presetTomlText(const std::string &presetId, std::int64_t revision,
                           const std::string &name, double av, int resolution,
                           bool alternating, const std::string &handling,
                           bool complementary)
{
    std::ostringstream out;
    out << "format_version = 1\n"
        << "catalogue_version = \"1\"\n"
        << "preset_id = \"" << presetId << "\"\n"
        << "revision = " << revision << "\n"
        << "name = \"" << name << "\"\n"
        << "\n[settings]\n"
        << "av = " << presetRealText(av) << "\n"
        << "resolution = " << resolution << "\n"
        << "alternating_existence = " << (alternating ? "true" : "false") << "\n"
        << "visible_phase_duration = 1.0\n"
        << "imperceptible_phase_duration = 1.0\n"
        << "frame_handling = \"" << handling << "\"\n"
        << "complementary_display = " << (complementary ? "true" : "false") << "\n";
    return out.str();
}

ProcessResult spawnPreset(const std::vector<std::string> &args, const EnvSpec &env,
                          StdoutMode mode = StdoutMode::Capture)
{
    std::vector<std::string> full{"preset"};
    full.insert(full.end(), args.begin(), args.end());
    return spawnProcess(full, env, mode);
}

void expectPresetError(const std::vector<std::string> &args, const EnvSpec &env,
                       const fs::path &configPath, const fs::path &ambientDir,
                       const std::vector<std::string> &expectedTokens, int line)
{
    const std::vector<std::string> before = treeSnapshot(ambientDir);
    const ProcessResult result = spawnPreset(args, env);
    if (result.exitCode != 2 || !result.out.empty()) {
        ++failures;
        std::cerr << "cli-test.cpp:" << line
                  << ": preset error expected exit 2 and empty stdout, got exit="
                  << result.exitCode << " stdout-size=" << result.out.size()
                  << " stderr='" << result.err << "'\n";
    } else {
        for (const std::string &token : expectedTokens) {
            if (result.err.find(token) == std::string::npos) {
                ++failures;
                std::cerr << "cli-test.cpp:" << line << ": stderr lacks '" << token
                          << "': '" << result.err << "'\n";
            }
        }
    }
    EXPECT(treeSnapshot(ambientDir) == before);
    EXPECT(readBytes(configPath) == "sentinel\n");
}

void checkPresetCatalogueAndValidateCli()
{
    const fs::path repositoryConfig = findRepositoryConfig();
    const bool hasRepositoryConfig = !repositoryConfig.empty();
    std::string repositoryConfigBefore;
    if (hasRepositoryConfig)
        repositoryConfigBefore = readBytes(repositoryConfig);

    TempDirectory temp;
    fs::path configPath;
    const EnvSpec env =
        ambientEnvironment(temp, "preset-catalogue", "sentinel\n", configPath);
    const fs::path ambientDir = temp.path / "preset-catalogue";
    const std::vector<std::string> before = treeSnapshot(ambientDir);

    const ProcessResult first = spawnPreset({"catalogue"}, env);
    EXPECT(first.exitCode == 0);
    EXPECT(first.err.empty());
    const Json catalogue = parseReport(first.out, "presetCatalogue", __LINE__);
    EXPECT(catalogue.at("formatVersion").asInt64() == 1);
    EXPECT(catalogue.at("catalogueVersion").asString() == "1");
    const Json &parameters = catalogue.at("parameters");
    require(parameters.type == Json::Type::Array && parameters.array.size() == 7,
            "preset catalogue report must contain seven parameters");
    const std::vector<std::string> keys{
        "av", "resolution", "alternating_existence", "visible_phase_duration",
        "imperceptible_phase_duration", "frame_handling", "complementary_display",
    };
    const std::vector<std::string> types{
        "real", "integer", "boolean", "real", "real", "choice", "boolean",
    };
    const std::vector<std::string> scopes{
        "simulation", "simulation", "simulation", "simulation",
        "simulation", "pacing", "observation",
    };
    for (std::size_t index = 0; index < parameters.array.size(); ++index) {
        const Json &parameter = parameters.array[index];
        EXPECT(parameter.at("key").asString() == keys[index]);
        EXPECT(parameter.at("type").asString() == types[index]);
        EXPECT(parameter.at("scope").asString() == scopes[index]);
        EXPECT(parameter.at("catalogueVersion").asString() == "1");
        EXPECT(!parameter.at("unit").asString().empty());
    }
    const Json &av = parameters.array[0];
    EXPECT(av.at("domain").at("kind").asString() == "nonnegative-finite-real");
    EXPECT(av.at("shippedValue").at("type").asString() == "real");
    EXPECT(av.at("shippedValue").at("value").asDouble() == 0.0);
    EXPECT(av.at("fallbackValue").at("value").asDouble() == 0.0);
    const Json &resolution = parameters.array[1];
    EXPECT(resolution.at("domain").at("kind").asString() == "finite-integer-set");
    const Json &resolutionValues = resolution.at("domain").at("values");
    require(resolutionValues.type == Json::Type::Array &&
                resolutionValues.array.size() == 3,
            "resolution domain must have three values");
    EXPECT(resolutionValues.array[0].asInt64() == 2);
    EXPECT(resolutionValues.array[1].asInt64() == 5);
    EXPECT(resolutionValues.array[2].asInt64() == 10);
    EXPECT(resolution.at("shippedValue").at("type").asString() == "integer");
    EXPECT(resolution.at("shippedValue").at("value").asInt64() == 2);
    EXPECT(resolution.at("fallbackValue").at("value").asInt64() == 1);
    const Json &alternating = parameters.array[2];
    EXPECT(alternating.at("domain").at("kind").asString() == "boolean");
    EXPECT(alternating.at("shippedValue").at("type").asString() == "boolean");
    EXPECT(alternating.at("shippedValue").at("value").asBool() == true);
    EXPECT(alternating.at("fallbackValue").at("value").asBool() == false);
    for (const std::size_t index : {std::size_t{3}, std::size_t{4}}) {
        const Json &duration = parameters.array[index];
        EXPECT(duration.at("domain").at("kind").asString() == "finite-real-set");
        const Json &values = duration.at("domain").at("values");
        require(values.type == Json::Type::Array && values.array.size() == 1,
                "duration domain must have one value");
        EXPECT(values.array[0].asDouble() == 1.0);
        EXPECT(duration.at("shippedValue").at("type").asString() == "real");
        EXPECT(duration.at("shippedValue").at("value").asDouble() == 1.0);
    }
    const Json &handling = parameters.array[5];
    EXPECT(handling.at("domain").at("kind").asString() == "finite-string-set");
    const Json &handlingValues = handling.at("domain").at("values");
    require(handlingValues.type == Json::Type::Array &&
                handlingValues.array.size() == 2,
            "frame handling domain must have two values");
    EXPECT(handlingValues.array[0].asString() == "drop");
    EXPECT(handlingValues.array[1].asString() == "slowdown");
    EXPECT(handling.at("shippedValue").at("type").asString() == "choice");
    EXPECT(handling.at("shippedValue").at("value").asString() == "drop");
    const Json &complementary = parameters.array[6];
    EXPECT(complementary.at("domain").at("kind").asString() == "boolean");
    EXPECT(complementary.at("fallbackValue").at("value").asBool() == false);

    const ProcessResult second = spawnPreset({"catalogue"}, env);
    EXPECT(second.exitCode == 0);
    EXPECT(second.out == first.out);

    const fs::path validPath = temp.path / "valid.toml";
    std::string validDocument =
        presetTomlText("alpha", 1, "Demo", 0.5, 2, true, "drop", false);
    const std::size_t settingsHeader = validDocument.find("\n[settings]\n");
    require(settingsHeader != std::string::npos, "missing settings header");
    validDocument.replace(settingsHeader, 12, "\n  [settings]\n");
    writeBytes(validPath, validDocument);
    const ProcessResult valid =
        spawnPreset({"validate", "--input", validPath.string()}, env);
    EXPECT(valid.exitCode == 0);
    EXPECT(valid.err.empty());
    const Json validated = parseReport(valid.out, "presetValidate", __LINE__);
    EXPECT(validated.at("formatVersion").asInt64() == 1);
    EXPECT(validated.at("valid").asBool());
    const Json &preset = validated.at("preset");
    EXPECT(preset.at("formatVersion").asInt64() == 1);
    EXPECT(preset.at("catalogueVersion").asString() == "1");
    EXPECT(preset.at("presetId").asString() == "alpha");
    EXPECT(preset.at("revision").asInt64() == 1);
    EXPECT(preset.at("name").asString() == "Demo");
    const Json &settings = preset.at("settings");
    EXPECT(settings.at("av").asDouble() == 0.5);
    EXPECT(settings.at("resolution").asInt64() == 2);
    EXPECT(settings.at("alternatingExistence").asBool());
    EXPECT(settings.at("visiblePhaseDuration").asDouble() == 1.0);
    EXPECT(settings.at("imperceptiblePhaseDuration").asDouble() == 1.0);
    EXPECT(settings.at("frameHandling").asString() == "drop");
    EXPECT(!settings.at("complementaryDisplay").asBool());

    struct InvalidPreset
    {
        std::string label;
        std::string bytes;
        std::vector<std::string> tokens;
    };
    const std::vector<InvalidPreset> invalids{
        {"malformed", "format_version = 1\n[settings\n",
         {"document", "invalid-toml"}},
        {"missing-catalogue", "format_version = 1\n",
         {"catalogue_version", "missing-field"}},
        {"format-version",
         "format_version = 2\ncatalogue_version = \"1\"\npreset_id = \"p\"\n"
         "revision = 1\nname = \"n\"\n[settings]\n",
         {"format_version", "unsupported-format-version"}},
        {"catalogue-version",
         "format_version = 1\ncatalogue_version = \"2\"\npreset_id = \"p\"\n"
         "revision = 1\nname = \"n\"\n[settings]\n",
         {"catalogue_version", "unsupported-catalogue-version"}},
        {"wrong-type",
         "format_version = 1\ncatalogue_version = \"1\"\npreset_id = \"p\"\n"
         "revision = 1\nname = \"n\"\n[settings]\nav = 1\n",
         {"settings.av", "invalid-value"}},
        {"duplicate",
         "format_version = 1\nformat_version = 1\ncatalogue_version = \"1\"\n"
         "preset_id = \"p\"\nrevision = 1\nname = \"n\"\n[settings]\n",
         {"format_version", "duplicate-key"}},
        {"unknown",
         presetTomlText("p", 1, "n", 0.5, 2, true, "drop", false) + "extra = 1\n",
         {"settings.extra", "unknown-field"}},
        {"invalid-domain",
         presetTomlText("p", 1, "n", 0.5, 3, true, "drop", false),
         {"settings.resolution", "invalid-value"}},
        {"missing-settings",
         "format_version = 1\ncatalogue_version = \"1\"\npreset_id = \"p\"\n"
         "revision = 1\nname = \"n\"\n",
         {"settings.av", "missing-field"}},
        {"duplicate-settings",
         presetTomlText("p", 1, "n", 0.5, 2, true, "drop", false) + "av = 0.5\n",
         {"settings.av", "duplicate-key"}},
        {"quoted-top-settings",
         "format_version = 1\ncatalogue_version = \"1\"\npreset_id = \"p\"\n"
         "revision = 1\nname = \"n\"\n\"settings.av\" = 0.5\n[settings]\n",
         {"settings.av", "unknown-field"}},
        {"invalid-utf8-comment",
         "# bad \xff comment\n" +
             presetTomlText("p", 1, "n", 0.5, 2, true, "drop", false),
         {"document", "invalid-toml"}},
        {"negative-revision",
         presetTomlText("p", -1, "n", 0.5, 2, true, "drop", false),
         {"revision", "invalid-value"}},
    };
    for (const InvalidPreset &entry : invalids) {
        const fs::path path = temp.path / (entry.label + ".toml");
        writeBytes(path, entry.bytes);
        expectPresetError({"validate", "--input", path.string()}, env, configPath,
                          ambientDir, entry.tokens, __LINE__);
    }
    const fs::path oversized = temp.path / "oversized.toml";
    writeBytes(oversized, std::string(64u * 1024u + 1u, '#'));
    expectPresetError({"validate", "--input", oversized.string()}, env, configPath,
                      ambientDir, {"input", "file-too-large"}, __LINE__);
    expectPresetError({"validate", "--input", (temp.path / "missing.toml").string()},
                      env, configPath, ambientDir, {"input", "read-error"}, __LINE__);
    expectPresetError({"validate", "--input", temp.path.string()}, env, configPath,
                      ambientDir, {"input", "read-error"}, __LINE__);

    expectPresetError({"bogus"}, env, configPath, ambientDir,
                      {"bogus", "invalid-option"}, __LINE__);
    expectPresetError({}, env, configPath, ambientDir,
                      {"preset", "missing-argument"}, __LINE__);
    expectPresetError({"catalogue", "--extra", "x"}, env, configPath, ambientDir,
                      {"--extra", "invalid-option"}, __LINE__);
    expectPresetError({"catalogue", "--extra", "x", "--extra", "y"}, env, configPath,
                      ambientDir, {"invalid-option"}, __LINE__);
    expectPresetError({"validate"}, env, configPath, ambientDir,
                      {"input", "missing-argument"}, __LINE__);
    expectPresetError({"validate", "--input"}, env, configPath, ambientDir,
                      {"input", "missing-argument"}, __LINE__);
    {
        const ProcessResult full =
            spawnPreset({"catalogue"}, env, StdoutMode::DevFull);
        EXPECT(full.exitCode == 2);
        EXPECT(full.err.find("output: write-error") != std::string::npos);
        const ProcessResult closed =
            spawnPreset({"catalogue"}, env, StdoutMode::ClosedPipe);
        EXPECT(closed.exitCode == 2);
        EXPECT(closed.err.find("output: write-error") != std::string::npos);
    }

    EXPECT(treeSnapshot(ambientDir) == before);
    EXPECT(readBytes(configPath) == "sentinel\n");
    if (hasRepositoryConfig)
        EXPECT(readBytes(repositoryConfig) == repositoryConfigBefore);
}

void checkPresetStoreAndReplayCli()
{
    const fs::path repositoryConfig = findRepositoryConfig();
    const bool hasRepositoryConfig = !repositoryConfig.empty();
    std::string repositoryConfigBefore;
    if (hasRepositoryConfig)
        repositoryConfigBefore = readBytes(repositoryConfig);

    TempDirectory temp;
    fs::path configPath;
    const EnvSpec env =
        ambientEnvironment(temp, "preset-flow", "sentinel\n", configPath);
    const fs::path ambientDir = temp.path / "preset-flow";
    const std::vector<std::string> before = treeSnapshot(ambientDir);

    const fs::path storePath = temp.path / "store.db";
    const fs::path freshPath = temp.path / "fresh.db";
    const fs::path backupPath = temp.path / "backup.db";
    const fs::path secondImportPath = temp.path / "second-import.db";
    const fs::path firstInput = temp.path / "first.toml";
    const fs::path secondInput = temp.path / "second.toml";
    const fs::path thirdInput = temp.path / "third.toml";
    writeBytes(firstInput,
               presetTomlText("alpha", 1, "One", 0.5, 2, true, "drop", false));
    writeBytes(secondInput,
               presetTomlText("alpha", 2, "Two", 1.0, 5, false, "slowdown", true));
    writeBytes(thirdInput,
               presetTomlText("alpha", 3, "Three", 0.0, 1, true, "drop", false));

    const ProcessResult savedFirst =
        spawnPreset({"save", "--store", storePath.string(), "--input",
                     firstInput.string()},
                    env);
    EXPECT(savedFirst.exitCode == 0);
    EXPECT(savedFirst.err.empty());
    const Json savedFirstJson = parseReport(savedFirst.out, "presetStore", __LINE__);
    EXPECT(savedFirstJson.at("inserted").asBool());
    EXPECT(!savedFirstJson.at("idempotent").asBool());
    EXPECT(savedFirstJson.at("preset").at("revision").asInt64() == 1);

    const ProcessResult savedSecond =
        spawnPreset({"save", "--store", storePath.string(), "--input",
                     secondInput.string()},
                    env);
    EXPECT(savedSecond.exitCode == 0);
    EXPECT(savedSecond.err.empty());
    const Json savedSecondJson = parseReport(savedSecond.out, "presetStore", __LINE__);
    EXPECT(savedSecondJson.at("inserted").asBool());

    const std::string expectedFirstToml =
        "format_version = 1\n"
        "catalogue_version = \"1\"\n"
        "preset_id = \"alpha\"\n"
        "revision = 1\n"
        "name = \"One\"\n"
        "\n[settings]\n"
        "av = 0.5\n"
        "resolution = 2\n"
        "alternating_existence = true\n"
        "visible_phase_duration = 1.0\n"
        "imperceptible_phase_duration = 1.0\n"
        "frame_handling = \"drop\"\n"
        "complementary_display = false\n";
    const ProcessResult exported =
        spawnPreset({"export", "--store", storePath.string(), "--preset-id", "alpha",
                     "--revision", "1"},
                    env);
    EXPECT(exported.exitCode == 0);
    EXPECT(exported.err.empty());
    EXPECT(exported.out == expectedFirstToml);

    const ProcessResult got =
        spawnPreset({"get", "--store", storePath.string(), "--preset-id", "alpha",
                     "--revision", "2"},
                    env);
    EXPECT(got.exitCode == 0);
    EXPECT(got.err.empty());
    const Json gotJson = parseReport(got.out, "presetGet", __LINE__);
    const Json &gotPreset = gotJson.at("preset");
    EXPECT(gotPreset.at("presetId").asString() == "alpha");
    EXPECT(gotPreset.at("revision").asInt64() == 2);
    EXPECT(gotPreset.at("name").asString() == "Two");
    EXPECT(gotPreset.at("settings").at("av").asDouble() == 1.0);
    EXPECT(gotPreset.at("settings").at("resolution").asInt64() == 5);
    EXPECT(!gotPreset.at("settings").at("alternatingExistence").asBool());
    EXPECT(gotPreset.at("settings").at("frameHandling").asString() == "slowdown");
    EXPECT(gotPreset.at("settings").at("complementaryDisplay").asBool());

    const ProcessResult listed =
        spawnPreset({"list", "--store", storePath.string()}, env);
    EXPECT(listed.exitCode == 0);
    EXPECT(listed.err.empty());
    const Json listedJson = parseReport(listed.out, "presetList", __LINE__);
    const Json &listedRevisions = listedJson.at("revisions");
    require(listedRevisions.type == Json::Type::Array &&
                listedRevisions.array.size() == 2,
            "preset list must contain two revisions");
    EXPECT(listedRevisions.array[0].at("revision").asInt64() == 1);
    EXPECT(listedRevisions.array[1].at("revision").asInt64() == 2);
    const ProcessResult filtered =
        spawnPreset({"list", "--store", storePath.string(), "--preset-id", "alpha"},
                    env);
    EXPECT(filtered.exitCode == 0);
    const Json filteredJson = parseReport(filtered.out, "presetList", __LINE__);
    EXPECT(filteredJson.at("revisions").array.size() == 2);
    const ProcessResult missingList =
        spawnPreset({"list", "--store", storePath.string(), "--preset-id", "ghost"},
                    env);
    EXPECT(missingList.exitCode == 0);
    EXPECT(parseReport(missingList.out, "presetList", __LINE__)
               .at("revisions").array.empty());

    // Import the earlier exported TOML into a fresh SQLite database.
    const fs::path exportedPath = temp.path / "exported.toml";
    writeBytes(exportedPath, exported.out);
    const ProcessResult imported =
        spawnPreset({"import", "--store", freshPath.string(), "--input",
                     exportedPath.string()},
                    env);
    EXPECT(imported.exitCode == 0);
    EXPECT(imported.err.empty());
    const Json importedJson = parseReport(imported.out, "presetStore", __LINE__);
    EXPECT(importedJson.at("inserted").asBool());
    EXPECT(!importedJson.at("idempotent").asBool());
    EXPECT(importedJson.at("preset").at("revision").asInt64() == 1);

    // Fresh-process replay of the exact selected revision.
    const std::vector<std::string> replayArgs{
        "replay", "--store", freshPath.string(), "--preset-id", "alpha",
        "--revision", "1",
    };
    const ProcessResult replayed = spawnPreset(replayArgs, env);
    EXPECT(replayed.exitCode == 0);
    EXPECT(replayed.err.empty());
    const Json replayJson = parseReport(replayed.out, "presetReplay", __LINE__);
    EXPECT(replayJson.at("formatVersion").asInt64() == 1);
    EXPECT(replayJson.at("preset").at("presetId").asString() == "alpha");
    EXPECT(replayJson.at("preset").at("revision").asInt64() == 1);
    EXPECT(replayJson.at("preset").at("name").asString() == "One");
    EXPECT(replayJson.at("preset").at("catalogueVersion").asString() == "1");
    EXPECT(replayJson.at("passed").asBool());
    EXPECT(replayJson.at("executedCases").asInt64() == 1);
    EXPECT(replayJson.at("executedOperations").asInt64() == 0);
    EXPECT(replayJson.at("firstDivergence").type == Json::Type::Null);
    const Json &replayCases = replayJson.at("cases");
    require(replayCases.type == Json::Type::Array && replayCases.array.size() == 1,
            "replay report must contain one case");
    const Json &replayCase = replayCases.array[0];
    EXPECT(replayCase.at("caseId").asString() == "preset");
    EXPECT(replayCase.at("frameHandling").asString() == "drop");
    EXPECT(replayCase.at("initial").at("av").asDouble() == 0.5);
    EXPECT(replayCase.at("initial").at("resolution").asInt64() == 2);
    EXPECT(replayCase.at("initial").at("alternating").asBool());
    const ProcessResult replayedAgain = spawnPreset(replayArgs, env);
    EXPECT(replayedAgain.exitCode == 0);
    EXPECT(replayedAgain.out == replayed.out);

    // The full deterministic replay report matches between the original store
    // and the fresh imported database.
    const ProcessResult replayedOriginal =
        spawnPreset({"replay", "--store", storePath.string(), "--preset-id", "alpha",
                     "--revision", "1"},
                    env);
    EXPECT(replayedOriginal.exitCode == 0);
    EXPECT(replayedOriginal.err.empty());
    EXPECT(replayedOriginal.out == replayed.out);

    const ProcessResult replayedSecond =
        spawnPreset({"replay", "--store", storePath.string(), "--preset-id", "alpha",
                     "--revision", "2"},
                    env);
    EXPECT(replayedSecond.exitCode == 0);
    const Json replaySecondJson = parseReport(replayedSecond.out, "presetReplay", __LINE__);
    EXPECT(replaySecondJson.at("preset").at("revision").asInt64() == 2);
    EXPECT(replaySecondJson.at("preset").at("name").asString() == "Two");
    EXPECT(replaySecondJson.at("cases").array[0].at("frameHandling").asString() ==
           "slowdown");
    EXPECT(replaySecondJson.at("cases").array[0].at("initial").at("av").asDouble() ==
           1.0);
    EXPECT(replaySecondJson.at("cases").array[0].at("initial").at("resolution").asInt64() ==
           5);
    EXPECT(!replaySecondJson.at("cases").array[0].at("initial").at("alternating").asBool());

    // Scenario replay uses the preset's effective settings and frame handling.
    const fs::path scenarioPath = temp.path / "replay.json";
    writeBytes(scenarioPath,
               R"JSON({"formatVersion":1,"cases":[{"caseId":"preset-scenario","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":false},"operations":[{"command":"start"},{"command":"advance 60"},{"checkpoint":{"expect":{"frame":60,"waveCount":2,"sourceRole":"paired"}}}]}]})JSON");
    const ProcessResult scenarioReplay =
        spawnPreset({"replay", "--store", freshPath.string(), "--preset-id", "alpha",
                     "--revision", "1", "--scenario", scenarioPath.string()},
                    env);
    EXPECT(scenarioReplay.exitCode == 0);
    EXPECT(scenarioReplay.err.empty());
    const Json scenarioJson = parseReport(scenarioReplay.out, "presetReplay", __LINE__);
    EXPECT(scenarioJson.at("passed").asBool());
    EXPECT(scenarioJson.at("executedCases").asInt64() == 1);
    EXPECT(scenarioJson.at("executedOperations").asInt64() == 3);
    const Json &scenarioCase = scenarioJson.at("cases").array[0];
    EXPECT(scenarioCase.at("caseId").asString() == "preset-scenario");
    EXPECT(scenarioCase.at("operations").array[2].at("checkpoint").at("passed").asBool());

    const fs::path wrongScenario = temp.path / "wrong-replay.json";
    writeBytes(wrongScenario,
               R"JSON({"formatVersion":1,"cases":[{"caseId":"preset-scenario","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":false},"operations":[{"command":"start"},{"command":"advance 60"},{"checkpoint":{"expect":{"frame":60,"waveCount":3}}}]}]})JSON");
    const ProcessResult failedReplay =
        spawnPreset({"replay", "--store", freshPath.string(), "--preset-id", "alpha",
                     "--revision", "1", "--scenario", wrongScenario.string()},
                    env);
    EXPECT(failedReplay.exitCode == 1);
    EXPECT(failedReplay.err.empty());
    const Json failedJson = parseReport(failedReplay.out, "presetReplay", __LINE__);
    EXPECT(!failedJson.at("passed").asBool());
    EXPECT(!failedJson.at("cases").array[0].at("passed").asBool());
    EXPECT(failedJson.at("firstDivergence").at("caseId").asString() ==
           "preset-scenario");
    EXPECT(failedJson.at("firstDivergence").at("field").asString() ==
           "checkpoint[0].waveCount");

    const fs::path overrideScenario = temp.path / "override-replay.json";
    writeBytes(overrideScenario,
               R"JSON({"formatVersion":1,"cases":[{"caseId":"override","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":false},"operations":[{"command":"start"},{"command":"advance 60"}]}]})JSON");
    const ProcessResult overrideReplay =
        spawnPreset({"replay", "--store", storePath.string(), "--preset-id", "alpha",
                     "--revision", "2", "--scenario", overrideScenario.string()},
                    env);
    EXPECT(overrideReplay.exitCode == 0);
    const Json overrideJson = parseReport(overrideReplay.out, "presetReplay", __LINE__);
    const Json &overrideCase = overrideJson.at("cases").array[0];
    EXPECT(overrideCase.at("frameHandling").asString() == "slowdown");
    EXPECT(overrideCase.at("initial").at("av").asDouble() == 1.0);
    EXPECT(overrideCase.at("initial").at("resolution").asInt64() == 5);
    EXPECT(!overrideCase.at("initial").at("alternating").asBool());
    EXPECT(overrideCase.at("operations").array[1].at("observation").at("waves")
               .array.size() == 5);

    // Multi-case scenario batches preserve both cases and summed counters in
    // either order, with exit 1 and the first divergence from the failing case.
    const auto checkMultiCaseReplay = [&](bool failingFirst, const std::string &label) {
        const std::string passing =
            R"({"caseId":"passing","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":false},"operations":[{"command":"start"},{"command":"advance 60"},{"checkpoint":{"expect":{"frame":60,"waveCount":2}}}]})";
        const std::string failing =
            R"({"caseId":"failing","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":false},"operations":[{"command":"start"},{"command":"advance 60"},{"checkpoint":{"expect":{"frame":60,"waveCount":3}}}]})";
        const std::string document =
            std::string("{\"formatVersion\":1,\"cases\":[") +
            (failingFirst ? failing + "," + passing : passing + "," + failing) +
            "]}";
        const fs::path path = temp.path / ("multi-" + label + ".json");
        writeBytes(path, document);
        const ProcessResult result =
            spawnPreset({"replay", "--store", freshPath.string(), "--preset-id",
                         "alpha", "--revision", "1", "--scenario", path.string()},
                        env);
        EXPECT(result.exitCode == 1);
        EXPECT(result.err.empty());
        const Json report = parseReport(result.out, "presetReplay", __LINE__);
        EXPECT(!report.at("passed").asBool());
        EXPECT(report.at("executedCases").asInt64() == 2);
        EXPECT(report.at("executedOperations").asInt64() == 6);
        const Json &cases = report.at("cases");
        require(cases.type == Json::Type::Array && cases.array.size() == 2,
                "multi-case replay must retain both cases");
        const Json &first = cases.array[0];
        const Json &second = cases.array[1];
        if (failingFirst) {
            EXPECT(first.at("caseId").asString() == "failing");
            EXPECT(second.at("caseId").asString() == "passing");
        } else {
            EXPECT(first.at("caseId").asString() == "passing");
            EXPECT(second.at("caseId").asString() == "failing");
        }
        EXPECT(first.at("passed").asBool() == !failingFirst);
        EXPECT(second.at("passed").asBool() == failingFirst);
        EXPECT(report.at("firstDivergence").at("caseId").asString() == "failing");
        EXPECT(report.at("firstDivergence").at("field").asString() ==
               "checkpoint[0].waveCount");
    };
    checkMultiCaseReplay(false, "pass-first");
    checkMultiCaseReplay(true, "fail-first");

    // Baseline resolution 1 saves, exports, imports and replays.
    {
        const fs::path baselineFile = temp.path / "baseline.toml";
        const fs::path baselineStore = temp.path / "baseline.db";
        const fs::path baselineFresh = temp.path / "baseline-fresh.db";
        writeBytes(baselineFile,
                   presetTomlText("baseline", 1, "Baseline", 0.5, 1, true, "drop",
                                  false));
        const ProcessResult saved =
            spawnPreset({"save", "--store", baselineStore.string(), "--input",
                         baselineFile.string()},
                        env);
        EXPECT(saved.exitCode == 0);
        EXPECT(saved.err.empty());
        const ProcessResult baselineExport =
            spawnPreset({"export", "--store", baselineStore.string(), "--preset-id",
                         "baseline", "--revision", "1"},
                        env);
        EXPECT(baselineExport.exitCode == 0);
        EXPECT(baselineExport.out.find("resolution = 1\n") != std::string::npos);
        const fs::path baselineExportFile = temp.path / "baseline-export.toml";
        writeBytes(baselineExportFile, baselineExport.out);
        const ProcessResult baselineImport =
            spawnPreset({"import", "--store", baselineFresh.string(), "--input",
                         baselineExportFile.string()},
                        env);
        EXPECT(baselineImport.exitCode == 0);
        const ProcessResult baselineReplay =
            spawnPreset({"replay", "--store", baselineFresh.string(), "--preset-id",
                         "baseline", "--revision", "1"},
                        env);
        EXPECT(baselineReplay.exitCode == 0);
        const Json baselineJson =
            parseReport(baselineReplay.out, "presetReplay", __LINE__);
        EXPECT(baselineJson.at("cases").array[0].at("initial").at("resolution")
                   .asInt64() == 1);
    }

    // Non-trivial real values preserve exact doubles through CLI transfer and
    // replay.
    {
        const fs::path realStore = temp.path / "real.db";
        const double expValue = 1.23456789012345e-7;
        const double decimalValue = 0.123456789012345;
        const std::pair<std::string, std::pair<double, std::string>> reals[] = {
            {"decimal", {decimalValue, presetRealText(decimalValue)}},
            {"exponent", {expValue, "1.23456789012345e-7"}},
        };
        for (const auto &entry : reals) {
            const fs::path input = temp.path / ("real-" + entry.first + ".toml");
            std::string doc =
                presetTomlText("real-" + entry.first, 1, entry.first, 0.0, 2, true,
                               "drop", false);
            const std::size_t pos = doc.find("av = ");
            doc.replace(pos, doc.find('\n', pos) - pos,
                        "av = " + entry.second.second);
            writeBytes(input, doc);
            const ProcessResult saved =
                spawnPreset({"save", "--store", realStore.string(), "--input",
                             input.string()},
                            env);
            EXPECT(saved.exitCode == 0);
            const ProcessResult exported =
                spawnPreset({"export", "--store", realStore.string(), "--preset-id",
                             "real-" + entry.first, "--revision", "1"},
                            env);
            EXPECT(exported.exitCode == 0);
            const fs::path exportFile =
                temp.path / ("real-" + entry.first + "-export.toml");
            writeBytes(exportFile, exported.out);
            const fs::path realFresh =
                temp.path / ("real-" + entry.first + "-fresh.db");
            const ProcessResult imported =
                spawnPreset({"import", "--store", realFresh.string(), "--input",
                             exportFile.string()},
                            env);
            EXPECT(imported.exitCode == 0);
            const ProcessResult replay =
                spawnPreset({"replay", "--store", realFresh.string(), "--preset-id",
                             "real-" + entry.first, "--revision", "1"},
                            env);
            EXPECT(replay.exitCode == 0);
            const Json report = parseReport(replay.out, "presetReplay", __LINE__);
            EXPECT(report.at("cases").array[0].at("initial").at("av").asDouble() ==
                   entry.second.first);
        }
    }

    // Preset complementaryDisplay overrides the scenario value and changes
    // the reported observation.
    {
        const fs::path displayStore = temp.path / "display.db";
        const fs::path displayInput = temp.path / "display.toml";
        writeBytes(displayInput,
                   presetTomlText("display", 1, "Display", 0.5, 2, true, "drop",
                                  true));
        const ProcessResult displaySaved =
            spawnPreset({"save", "--store", displayStore.string(), "--input",
                         displayInput.string()},
                        env);
        EXPECT(displaySaved.exitCode == 0);
        const fs::path displayScenario = temp.path / "display-replay.json";
        writeBytes(displayScenario,
                   R"JSON({"formatVersion":1,"cases":[{"caseId":"display","drive":"explicit","initial":{"av":0.5,"resolution":2,"alternating":true,"complementaryDisplay":false},"operations":[{"command":"start"},{"command":"advance 61"}]}]})JSON");
        const ProcessResult displayReplay =
            spawnPreset({"replay", "--store", displayStore.string(), "--preset-id",
                         "display", "--revision", "1", "--scenario",
                         displayScenario.string()},
                        env);
        EXPECT(displayReplay.exitCode == 0);
        const Json displayJson =
            parseReport(displayReplay.out, "presetReplay", __LINE__);
        EXPECT(displayJson.at("preset").at("settings").at("complementaryDisplay")
                   .asBool());
        const Json &displayRoles =
            displayJson.at("cases").array[0].at("operations").array[1]
                .at("observation").at("shellRoles");
        require(displayRoles.type == Json::Type::Array &&
                    displayRoles.array.size() == 3,
                "display replay must report three shells at frame 61");
        EXPECT(displayRoles.array[2].asString() == "paired");
    }

    const fs::path invalidScenario = temp.path / "invalid-replay.json";
    writeBytes(invalidScenario,
               R"JSON({"formatVersion":1,"cases":[{"caseId":"x","drive":"warp","initial":{"av":0.5,"resolution":2,"alternating":false,"complementaryDisplay":false},"operations":[]}]})JSON");
    expectPresetError({"replay", "--store", storePath.string(), "--preset-id", "alpha",
                       "--revision", "1", "--scenario",
                       invalidScenario.string()},
                      env, configPath, ambientDir,
                      {"cases[0].drive", "invalid-drive"}, __LINE__);

    // Missing revision/identity and CLI argument diagnostics.
    expectPresetError({"replay", "--store", freshPath.string(), "--preset-id", "alpha",
                       "--revision", "99"},
                      env, configPath, ambientDir,
                      {"revision", "missing-revision"}, __LINE__);
    expectPresetError({"get", "--store", freshPath.string(), "--preset-id", "alpha",
                       "--revision", "99"},
                      env, configPath, ambientDir,
                      {"revision", "missing-revision"}, __LINE__);
    expectPresetError({"export", "--store", freshPath.string(), "--preset-id", "ghost",
                       "--revision", "1"},
                      env, configPath, ambientDir,
                      {"revision", "missing-revision"}, __LINE__);
    expectPresetError({"get", "--store", freshPath.string(), "--preset-id", "alpha"},
                      env, configPath, ambientDir,
                      {"revision", "missing-argument"}, __LINE__);
    expectPresetError({"replay", "--store", freshPath.string(), "--revision", "1"},
                      env, configPath, ambientDir,
                      {"preset_id", "missing-argument"}, __LINE__);
    expectPresetError({"get", "--store", freshPath.string(), "--preset-id", "alpha",
                       "--revision", "0"},
                      env, configPath, ambientDir,
                      {"revision", "invalid-value"}, __LINE__);
    expectPresetError({"get", "--store", freshPath.string(), "--preset-id", "alpha",
                       "--revision", "abc"},
                      env, configPath, ambientDir,
                      {"revision", "invalid-value"}, __LINE__);
    expectPresetError({"get", "--store", freshPath.string(), "--preset-id", "alpha",
                       "--revision", "-1"},
                      env, configPath, ambientDir,
                      {"revision", "invalid-value"}, __LINE__);
    expectPresetError({"list", "--store", freshPath.string(), "--store",
                       freshPath.string()},
                      env, configPath, ambientDir,
                      {"--store", "duplicate-option"}, __LINE__);
    expectPresetError({"list", "--store", freshPath.string(), "--bogus", "x"},
                      env, configPath, ambientDir,
                      {"--bogus", "invalid-option"}, __LINE__);
    expectPresetError({"get", "--store", (temp.path / "missing.db").string(),
                       "--preset-id", "alpha", "--revision", "1"},
                      env, configPath, ambientDir,
                      {"store", "io-error"}, __LINE__);

    // Identity validation applies to every preset-id read/filter entry point;
    // an explicit empty list filter is rejected rather than meaning "all".
    const std::string overlongId(129, 'a');
    const std::string invalidUtf8Id = std::string("bad\xff", 4);
    const std::string controlId = "bad\x01id";
    for (const std::string &badId : {overlongId, invalidUtf8Id, controlId}) {
        const std::string code =
            badId == invalidUtf8Id ? "invalid-utf8" : "invalid-value";
        expectPresetError({"get", "--store", freshPath.string(), "--preset-id",
                           badId, "--revision", "1"},
                          env, configPath, ambientDir,
                          {"preset_id", code}, __LINE__);
        expectPresetError({"list", "--store", freshPath.string(), "--preset-id",
                           badId},
                          env, configPath, ambientDir,
                          {"preset_id", code}, __LINE__);
        expectPresetError({"export", "--store", freshPath.string(), "--preset-id",
                           badId, "--revision", "1"},
                          env, configPath, ambientDir,
                          {"preset_id", code}, __LINE__);
        expectPresetError({"replay", "--store", freshPath.string(), "--preset-id",
                           badId, "--revision", "1"},
                          env, configPath, ambientDir,
                          {"preset_id", code}, __LINE__);
    }
    expectPresetError({"list", "--store", freshPath.string(), "--preset-id", ""},
                      env, configPath, ambientDir,
                      {"preset_id", "invalid-value"}, __LINE__);
    expectPresetError({"get", "--store", freshPath.string(), "--preset-id", "",
                       "--revision", "1"},
                      env, configPath, ambientDir,
                      {"preset_id", "invalid-value"}, __LINE__);
    const ProcessResult allStillListed =
        spawnPreset({"list", "--store", freshPath.string()}, env);
    EXPECT(allStillListed.exitCode == 0);
    EXPECT(parseReport(allStillListed.out, "presetList", __LINE__)
               .at("revisions").array.size() == 1);

    // Idempotent reimport and conflicting content through the CLI.
    const fs::path reordered = temp.path / "reordered.toml";
    writeBytes(reordered,
               "# comment\nname = \"One\"\nrevision = 1\npreset_id = \"alpha\"\n"
               "catalogue_version = \"1\"\nformat_version = 1\n\n[settings]\n"
               "complementary_display = false\nframe_handling = 'drop'\n"
               "imperceptible_phase_duration = 1.0\nvisible_phase_duration = 1e0\n"
               "alternating_existence = true\nresolution = 2\nav = 5e-1\n");
    const ProcessResult idempotent =
        spawnPreset({"import", "--store", freshPath.string(), "--input",
                     reordered.string()},
                    env);
    EXPECT(idempotent.exitCode == 0);
    const Json idempotentJson = parseReport(idempotent.out, "presetStore", __LINE__);
    EXPECT(!idempotentJson.at("inserted").asBool());
    EXPECT(idempotentJson.at("idempotent").asBool());

    const ProcessResult freshListBefore =
        spawnPreset({"list", "--store", freshPath.string()}, env);
    EXPECT(freshListBefore.exitCode == 0);
    const std::vector<std::pair<std::string, std::string>> conflicts{
        {"name", presetTomlText("alpha", 1, "Changed", 0.5, 2, true, "drop", false)},
        {"av", presetTomlText("alpha", 1, "One", 0.6, 2, true, "drop", false)},
        {"resolution", presetTomlText("alpha", 1, "One", 0.5, 5, true, "drop", false)},
        {"alternating",
         presetTomlText("alpha", 1, "One", 0.5, 2, false, "drop", false)},
        {"frameHandling",
         presetTomlText("alpha", 1, "One", 0.5, 2, true, "slowdown", false)},
        {"complementary",
         presetTomlText("alpha", 1, "One", 0.5, 2, true, "drop", true)},
    };
    for (const auto &entry : conflicts) {
        const fs::path conflictPath =
            temp.path / ("conflict-" + entry.first + ".toml");
        writeBytes(conflictPath, entry.second);
        expectPresetError({"import", "--store", freshPath.string(), "--input",
                           conflictPath.string()},
                          env, configPath, ambientDir,
                          {"revision", "conflict"}, __LINE__);
    }
    const ProcessResult afterConflict =
        spawnPreset({"export", "--store", freshPath.string(), "--preset-id", "alpha",
                     "--revision", "1"},
                    env);
    EXPECT(afterConflict.exitCode == 0);
    EXPECT(afterConflict.out == expectedFirstToml);
    const ProcessResult freshList =
        spawnPreset({"list", "--store", freshPath.string()}, env);
    EXPECT(freshList.exitCode == 0);
    EXPECT(freshList.out == freshListBefore.out);

    // Invalid imports into an existing store leave its list and exported bytes
    // unchanged.
    const std::string duplicateSettings =
        presetTomlText("alpha", 1, "One", 0.5, 2, true, "drop", false) +
        "av = 0.5\n";
    std::string wrongType =
        presetTomlText("alpha", 1, "One", 0.5, 2, true, "drop", false);
    wrongType.replace(wrongType.find("av = 0.5"), 8, "av = 0");
    const std::vector<std::pair<std::string, std::pair<std::string, std::vector<std::string>>>> invalidImports{
        {"duplicate", {duplicateSettings, {"settings.av", "duplicate-key"}}},
        {"missing",
         {"format_version = 1\n", {"catalogue_version", "missing-field"}}},
        {"wrong-type", {wrongType, {"settings.av", "invalid-value"}}},
        {"negative", {presetTomlText("alpha", -1, "One", 0.5, 2, true, "drop", false),
                      {"revision", "invalid-value"}}},
    };
    for (const auto &entry : invalidImports) {
        const fs::path path = temp.path / ("invalid-" + entry.first + ".toml");
        writeBytes(path, entry.second.first);
        expectPresetError({"import", "--store", freshPath.string(), "--input",
                           path.string()},
                          env, configPath, ambientDir, entry.second.second, __LINE__);
    }
    const ProcessResult afterInvalidImports =
        spawnPreset({"export", "--store", freshPath.string(), "--preset-id", "alpha",
                     "--revision", "1"},
                    env);
    EXPECT(afterInvalidImports.exitCode == 0);
    EXPECT(afterInvalidImports.out == expectedFirstToml);
    const ProcessResult freshListAfterInvalid =
        spawnPreset({"list", "--store", freshPath.string()}, env);
    EXPECT(freshListAfterInvalid.exitCode == 0);
    EXPECT(freshListAfterInvalid.out == freshListBefore.out);

    // Invalid save/import against a fresh store path creates no file.
    const fs::path malformedImport = temp.path / "malformed.toml";
    writeBytes(malformedImport, "format_version = 1\n[settings\n");
    const fs::path neverCreated = temp.path / "never-created.db";
    expectPresetError({"save", "--store", neverCreated.string(), "--input",
                       malformedImport.string()},
                      env, configPath, ambientDir,
                      {"document", "invalid-toml"}, __LINE__);
    EXPECT(!fs::exists(neverCreated));
    const fs::path missingFields = temp.path / "missing-fields.toml";
    writeBytes(missingFields, "format_version = 1\n");
    expectPresetError({"import", "--store", neverCreated.string(), "--input",
                       missingFields.string()},
                      env, configPath, ambientDir,
                      {"catalogue_version", "missing-field"}, __LINE__);
    EXPECT(!fs::exists(neverCreated));
    expectPresetError({"import", "--store", freshPath.string(), "--input",
                       malformedImport.string()},
                      env, configPath, ambientDir,
                      {"document", "invalid-toml"}, __LINE__);
    const ProcessResult saveNewPath =
        spawnPreset({"save", "--store", neverCreated.string(), "--input",
                     firstInput.string()},
                    env);
    EXPECT(saveNewPath.exitCode == 0);
    EXPECT(fs::exists(neverCreated));
    const fs::path missingInput = temp.path / "missing-input.toml";
    expectPresetError({"save", "--store", freshPath.string(), "--input",
                       missingInput.string()},
                      env, configPath, ambientDir,
                      {"input", "read-error"}, __LINE__);
    const fs::path oversizedInput = temp.path / "oversized-input.toml";
    writeBytes(oversizedInput, std::string(64u * 1024u + 1u, '#'));
    expectPresetError({"save", "--store", freshPath.string(), "--input",
                       oversizedInput.string()},
                      env, configPath, ambientDir,
                      {"input", "file-too-large"}, __LINE__);
    expectPresetError({"save", "--store", temp.path.string(), "--input",
                       firstInput.string()},
                      env, configPath, ambientDir,
                      {"store", "io-error"}, __LINE__);

    // Read-only store rejects writes while reads still work.
    require(chmod(storePath.c_str(), 0444) == 0, "could not make store read-only");
    const ProcessResult readOnlyExport =
        spawnPreset({"export", "--store", storePath.string(), "--preset-id", "alpha",
                     "--revision", "1"},
                    env);
    EXPECT(readOnlyExport.exitCode == 0);
    EXPECT(readOnlyExport.out == expectedFirstToml);
    expectPresetError({"save", "--store", storePath.string(), "--input",
                       thirdInput.string()},
                      env, configPath, ambientDir,
                      {"store", "read-only"}, __LINE__);
    chmod(storePath.c_str(), 0644);
    const ProcessResult afterReadOnly =
        spawnPreset({"list", "--store", storePath.string()}, env);
    EXPECT(parseReport(afterReadOnly.out, "presetList", __LINE__)
               .at("revisions").array.size() == 2);

    // Backup, restore from backup and retained readable TOML.
    const ProcessResult backup =
        spawnPreset({"backup", "--store", storePath.string(), "--to",
                     backupPath.string()},
                    env);
    EXPECT(backup.exitCode == 0);
    EXPECT(backup.err.empty());
    const Json backupJson = parseReport(backup.out, "presetBackup", __LINE__);
    EXPECT(backupJson.at("backedUp").asBool());
    EXPECT(backupJson.at("revisions").asInt64() == 2);
    const ProcessResult backedReplay =
        spawnPreset({"replay", "--store", backupPath.string(), "--preset-id", "alpha",
                     "--revision", "1"},
                    env);
    EXPECT(backedReplay.exitCode == 0);
    EXPECT(parseReport(backedReplay.out, "presetReplay", __LINE__)
               .at("preset").at("revision").asInt64() == 1);
    const ProcessResult backedExport =
        spawnPreset({"export", "--store", backupPath.string(), "--preset-id", "alpha",
                     "--revision", "1"},
                    env);
    EXPECT(backedExport.out == expectedFirstToml);
    const ProcessResult secondImport =
        spawnPreset({"import", "--store", secondImportPath.string(), "--input",
                     exportedPath.string()},
                    env);
    EXPECT(secondImport.exitCode == 0);
    const fs::path backupDirectory = temp.path / "backup-directory";
    fs::create_directories(backupDirectory);
    expectPresetError({"backup", "--store", storePath.string(), "--to",
                       backupDirectory.string()},
                      env, configPath, ambientDir,
                      {"store", "io-error"}, __LINE__);
    const std::string aliasedBackup =
        storePath.parent_path().string() + "/./" + storePath.filename().string();
    expectPresetError({"backup", "--store", storePath.string(), "--to",
                       aliasedBackup},
                      env, configPath, ambientDir,
                      {"store", "io-error"}, __LINE__);
    const ProcessResult afterAliasedBackup =
        spawnPreset({"list", "--store", storePath.string()}, env);
    EXPECT(afterAliasedBackup.exitCode == 0);
    EXPECT(parseReport(afterAliasedBackup.out, "presetList", __LINE__)
               .at("revisions").array.size() == 2);

    // Existing empty or non-store SQLite files are rejected by every read
    // subcommand without byte changes, while saving to a new path works.
    {
        const fs::path emptyPath = temp.path / "empty-cli.db";
        writeBytes(emptyPath, std::string());
        const auto expectAllReadsRejected = [&](const fs::path &path,
                                                const std::string &label) {
            const std::string beforeBytes = readBytes(path);
            const fs::path backupDest = temp.path / (label + "-backup.db");
            expectPresetError({"get", "--store", path.string(), "--preset-id",
                               "alpha", "--revision", "1"},
                              env, configPath, ambientDir,
                              {"store", "io-error"}, __LINE__);
            expectPresetError({"list", "--store", path.string()}, env,
                              configPath, ambientDir, {"store", "io-error"},
                              __LINE__);
            expectPresetError({"export", "--store", path.string(), "--preset-id",
                               "alpha", "--revision", "1"},
                              env, configPath, ambientDir,
                              {"store", "io-error"}, __LINE__);
            expectPresetError({"backup", "--store", path.string(), "--to",
                               backupDest.string()},
                              env, configPath, ambientDir,
                              {"store", "io-error"}, __LINE__);
            EXPECT(readBytes(path) == beforeBytes);
            EXPECT(!fs::exists(backupDest));
        };
        expectAllReadsRejected(emptyPath, "empty");

        const fs::path otherPath = temp.path / "other-cli.db";
        require(createNonStoreSqlite(otherPath),
                "could not create non-store sqlite file");
        expectAllReadsRejected(otherPath, "other");

        const fs::path newPath = temp.path / "new-cli-store.db";
        EXPECT(!fs::exists(newPath));
        const ProcessResult savedNew =
            spawnPreset({"save", "--store", newPath.string(), "--input",
                         firstInput.string()},
                        env);
        EXPECT(savedNew.exitCode == 0);
        EXPECT(fs::exists(newPath));
        const ProcessResult listedNew =
            spawnPreset({"list", "--store", newPath.string()}, env);
        EXPECT(listedNew.exitCode == 0);
        EXPECT(parseReport(listedNew.out, "presetList", __LINE__)
                   .at("revisions").array.size() == 1);
    }

    {
        const ProcessResult full =
            spawnPreset({"list", "--store", storePath.string()}, env,
                        StdoutMode::DevFull);
        EXPECT(full.exitCode == 2);
        EXPECT(full.err.find("output: write-error") != std::string::npos);
        const ProcessResult closed =
            spawnPreset({"export", "--store", storePath.string(), "--preset-id",
                         "alpha", "--revision", "1"},
                        env, StdoutMode::ClosedPipe);
        EXPECT(closed.exitCode == 2);
        EXPECT(closed.err.find("output: write-error") != std::string::npos);
    }

    EXPECT(treeSnapshot(ambientDir) == before);
    EXPECT(readBytes(configPath) == "sentinel\n");
    if (hasRepositoryConfig)
        EXPECT(readBytes(repositoryConfig) == repositoryConfigBefore);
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
        checkScenarioReferenceRepeatAndIsolation();
        checkScenarioBatchIsolationAndWrongCheckpoint();
        checkScenarioLimits();
        checkScenarioVirtualModeCli();
        checkScenarioDisplayOnCli();
        checkScenarioReportDetailsCli();
        checkScenarioInvalidDocuments();
        checkPresetCatalogueAndValidateCli();
        checkPresetStoreAndReplayCli();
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
