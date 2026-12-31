// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/tools/case.h"

#include "shared.h"

#include <charconv>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

namespace chaos::tools {
namespace {

std::string joinPath(const std::string &base, const std::string &key)
{
    if (base.empty())
        return key;
    return base + "." + key;
}

std::string indexPath(const std::string &base, std::size_t index)
{
    return base + "[" + std::to_string(index) + "]";
}

struct JsonValue
{
    enum class Type { Null, Bool, Number, String, Array, Object };

    Type type = Type::Null;
    bool boolean = false;
    std::string text;
    std::vector<JsonValue> array;
    std::vector<std::pair<std::string, JsonValue>> object;
};

struct ParseError
{
    Diagnostic diagnostic;
};

class JsonParser
{
public:
    static constexpr int maxNestingDepth = 64;

    bool parse(std::string_view input, JsonValue &root, std::vector<Diagnostic> &diagnostics)
    {
        text_ = input;
        position_ = 0;
        depth_ = 0;
        try {
            skipWhitespace();
            root = parseValue("");
            skipWhitespace();
            if (position_ != text_.size())
                fail("document", "invalid-json");
        } catch (const ParseError &error) {
            diagnostics.push_back(error.diagnostic);
            return false;
        }
        return true;
    }

private:
    std::string_view text_;
    std::size_t position_ = 0;
    int depth_ = 0;

    [[noreturn]] void fail(const std::string &path, const std::string &code) const
    {
        throw ParseError{Diagnostic{path.empty() ? "document" : path, code}};
    }

    void skipWhitespace()
    {
        while (position_ < text_.size()) {
            const char character = text_[position_];
            if (character == ' ' || character == '\n' || character == '\r' ||
                character == '\t')
                ++position_;
            else
                break;
        }
    }

    bool consume(char expected)
    {
        if (position_ < text_.size() && text_[position_] == expected) {
            ++position_;
            return true;
        }
        return false;
    }

    char take(const std::string &path)
    {
        if (position_ >= text_.size())
            fail(path, "invalid-json");
        return text_[position_++];
    }

    void expectLiteral(const char *literal, const std::string &path)
    {
        const std::string_view expected(literal);
        if (text_.substr(position_, expected.size()) != expected)
            fail(path, "invalid-json");
        position_ += expected.size();
    }

    static void appendUtf8(std::string &out, unsigned codePoint)
    {
        if (codePoint <= 0x7F) {
            out.push_back(static_cast<char>(codePoint));
        } else if (codePoint <= 0x7FF) {
            out.push_back(static_cast<char>(0xC0 | (codePoint >> 6)));
            out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        } else if (codePoint <= 0xFFFF) {
            out.push_back(static_cast<char>(0xE0 | (codePoint >> 12)));
            out.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (codePoint >> 18)));
            out.push_back(static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        }
    }

    unsigned parseHex4(const std::string &path)
    {
        if (position_ + 4 > text_.size())
            fail(path, "invalid-json");
        unsigned value = 0;
        for (int index = 0; index < 4; ++index) {
            const char digit = text_[position_++];
            value <<= 4;
            if (digit >= '0' && digit <= '9')
                value |= static_cast<unsigned>(digit - '0');
            else if (digit >= 'a' && digit <= 'f')
                value |= static_cast<unsigned>(digit - 'a' + 10);
            else if (digit >= 'A' && digit <= 'F')
                value |= static_cast<unsigned>(digit - 'A' + 10);
            else
                fail(path, "invalid-json");
        }
        return value;
    }

    std::string parseString(const std::string &path)
    {
        if (!consume('"'))
            fail(path, "invalid-json");
        std::string out;
        while (true) {
            if (position_ >= text_.size())
                fail(path, "invalid-json");
            const unsigned char character =
                static_cast<unsigned char>(text_[position_++]);
            if (character == '"')
                break;
            if (character == '\\') {
                if (position_ >= text_.size())
                    fail(path, "invalid-json");
                const char escape = text_[position_++];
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
                case 'u': {
                    unsigned codePoint = parseHex4(path);
                    if (codePoint >= 0xD800 && codePoint <= 0xDBFF) {
                        if (position_ + 2 > text_.size() || text_[position_] != '\\' ||
                            text_[position_ + 1] != 'u')
                            fail(path, "invalid-json");
                        position_ += 2;
                        const unsigned low = parseHex4(path);
                        if (low < 0xDC00 || low > 0xDFFF)
                            fail(path, "invalid-json");
                        codePoint = 0x10000 + ((codePoint - 0xD800) << 10) +
                                    (low - 0xDC00);
                    } else if (codePoint >= 0xDC00 && codePoint <= 0xDFFF) {
                        fail(path, "invalid-json");
                    }
                    appendUtf8(out, codePoint);
                    break;
                }
                default:
                    fail(path, "invalid-json");
                }
            } else {
                if (character < 0x20)
                    fail(path, "invalid-json");
                out.push_back(static_cast<char>(character));
            }
        }
        return out;
    }

    JsonValue parseNumber(const std::string &path)
    {
        const std::size_t start = position_;
        if (position_ < text_.size() && text_[position_] == '-')
            ++position_;
        if (position_ >= text_.size() || text_[position_] < '0' ||
            text_[position_] > '9')
            fail(path, "invalid-json");
        if (text_[position_] == '0') {
            ++position_;
        } else {
            while (position_ < text_.size() && text_[position_] >= '0' &&
                   text_[position_] <= '9')
                ++position_;
        }
        if (position_ < text_.size() && text_[position_] == '.') {
            ++position_;
            if (position_ >= text_.size() || text_[position_] < '0' ||
                text_[position_] > '9')
                fail(path, "invalid-json");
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
            if (position_ >= text_.size() || text_[position_] < '0' ||
                text_[position_] > '9')
                fail(path, "invalid-json");
            while (position_ < text_.size() && text_[position_] >= '0' &&
                   text_[position_] <= '9')
                ++position_;
        }
        JsonValue value;
        value.type = JsonValue::Type::Number;
        value.text = std::string(text_.substr(start, position_ - start));
        return value;
    }

    JsonValue parseArray(const std::string &path)
    {
        if (!consume('['))
            fail(path, "invalid-json");
        if (depth_ >= maxNestingDepth)
            fail(path, "invalid-json");
        ++depth_;
        JsonValue value;
        value.type = JsonValue::Type::Array;
        skipWhitespace();
        if (consume(']')) {
            --depth_;
            return value;
        }
        std::size_t index = 0;
        while (true) {
            skipWhitespace();
            value.array.push_back(parseValue(indexPath(path, index)));
            ++index;
            skipWhitespace();
            if (consume(']'))
                break;
            if (!consume(','))
                fail(path, "invalid-json");
        }
        --depth_;
        return value;
    }

    JsonValue parseObject(const std::string &path)
    {
        if (!consume('{'))
            fail(path, "invalid-json");
        if (depth_ >= maxNestingDepth)
            fail(path, "invalid-json");
        ++depth_;
        JsonValue value;
        value.type = JsonValue::Type::Object;
        skipWhitespace();
        if (consume('}')) {
            --depth_;
            return value;
        }
        std::unordered_set<std::string> seenKeys;
        while (true) {
            skipWhitespace();
            if (position_ >= text_.size() || text_[position_] != '"')
                fail(path, "invalid-json");
            const std::string key = parseString(path);
            const std::string childPath = joinPath(path, key);
            if (!seenKeys.insert(key).second)
                fail(childPath, "duplicate-key");
            skipWhitespace();
            if (!consume(':'))
                fail(path, "invalid-json");
            skipWhitespace();
            JsonValue child = parseValue(childPath);
            value.object.emplace_back(key, std::move(child));
            skipWhitespace();
            if (consume('}'))
                break;
            if (!consume(','))
                fail(path, "invalid-json");
        }
        --depth_;
        return value;
    }

    JsonValue parseValue(const std::string &path)
    {
        skipWhitespace();
        if (position_ >= text_.size())
            fail(path, "invalid-json");
        const char character = text_[position_];
        if (character == '{')
            return parseObject(path);
        if (character == '[')
            return parseArray(path);
        if (character == '"') {
            JsonValue value;
            value.type = JsonValue::Type::String;
            value.text = parseString(path);
            return value;
        }
        if (character == '-' || (character >= '0' && character <= '9'))
            return parseNumber(path);
        if (character == 't') {
            expectLiteral("true", path);
            JsonValue value;
            value.type = JsonValue::Type::Bool;
            value.boolean = true;
            return value;
        }
        if (character == 'f') {
            expectLiteral("false", path);
            JsonValue value;
            value.type = JsonValue::Type::Bool;
            value.boolean = false;
            return value;
        }
        if (character == 'n') {
            expectLiteral("null", path);
            return JsonValue{};
        }
        fail(path, "invalid-json");
    }
};

const JsonValue *findField(const JsonValue &object, const char *key)
{
    for (const auto &entry : object.object) {
        if (entry.first == key)
            return &entry.second;
    }
    return nullptr;
}

bool requireObject(const JsonValue &value, const std::string &path,
                   std::vector<Diagnostic> &diagnostics)
{
    if (value.type == JsonValue::Type::Object)
        return true;
    diagnostics.push_back(detail::diagnosticFor(path, "invalid-type"));
    return false;
}

bool requireArray(const JsonValue &value, const std::string &path,
                  std::vector<Diagnostic> &diagnostics)
{
    if (value.type == JsonValue::Type::Array)
        return true;
    diagnostics.push_back(detail::diagnosticFor(path, "invalid-type"));
    return false;
}

bool checkObjectKeys(const JsonValue &object, const std::string &path,
                     std::initializer_list<const char *> allowed,
                     std::initializer_list<const char *> required,
                     std::vector<Diagnostic> &diagnostics)
{
    bool ok = true;
    for (const auto &entry : object.object) {
        bool known = false;
        for (const char *key : allowed) {
            if (entry.first == key) {
                known = true;
                break;
            }
        }
        if (!known) {
            diagnostics.push_back(
                detail::diagnosticFor(joinPath(path, entry.first), "unknown-key"));
            ok = false;
        }
    }
    for (const char *key : required) {
        if (!findField(object, key)) {
            diagnostics.push_back(
                detail::diagnosticFor(joinPath(path, key), "missing-field"));
            ok = false;
        }
    }
    return ok;
}

bool getString(const JsonValue &value, const std::string &path, std::string &out,
               std::vector<Diagnostic> &diagnostics)
{
    if (value.type != JsonValue::Type::String) {
        diagnostics.push_back(detail::diagnosticFor(path, "invalid-type"));
        return false;
    }
    out = value.text;
    return true;
}

bool getBool(const JsonValue &value, const std::string &path, bool &out,
             std::vector<Diagnostic> &diagnostics)
{
    if (value.type != JsonValue::Type::Bool) {
        diagnostics.push_back(detail::diagnosticFor(path, "invalid-type"));
        return false;
    }
    out = value.boolean;
    return true;
}

bool integerToken(const JsonValue &value, const std::string &path,
                  std::vector<Diagnostic> &diagnostics)
{
    if (value.text.find_first_of(".eE") != std::string::npos) {
        diagnostics.push_back(detail::diagnosticFor(path, "invalid-number"));
        return false;
    }
    return true;
}

bool getInt64(const JsonValue &value, const std::string &path, std::int64_t &out,
              std::vector<Diagnostic> &diagnostics)
{
    if (value.type != JsonValue::Type::Number) {
        diagnostics.push_back(detail::diagnosticFor(path, "invalid-type"));
        return false;
    }
    if (!integerToken(value, path, diagnostics))
        return false;
    const char *first = value.text.data();
    const char *last = first + value.text.size();
    const auto parsed = std::from_chars(first, last, out);
    if (parsed.ec != std::errc{} || parsed.ptr != last) {
        diagnostics.push_back(detail::diagnosticFor(path, "invalid-number"));
        return false;
    }
    return true;
}

bool getUint64(const JsonValue &value, const std::string &path, std::uint64_t &out,
               std::vector<Diagnostic> &diagnostics)
{
    if (value.type != JsonValue::Type::Number) {
        diagnostics.push_back(detail::diagnosticFor(path, "invalid-type"));
        return false;
    }
    if (!integerToken(value, path, diagnostics))
        return false;
    if (!value.text.empty() && value.text[0] == '-') {
        diagnostics.push_back(detail::diagnosticFor(path, "invalid-number"));
        return false;
    }
    const char *first = value.text.data();
    const char *last = first + value.text.size();
    const auto parsed = std::from_chars(first, last, out);
    if (parsed.ec != std::errc{} || parsed.ptr != last) {
        diagnostics.push_back(detail::diagnosticFor(path, "invalid-number"));
        return false;
    }
    return true;
}

bool getInt(const JsonValue &value, const std::string &path, int &out,
            std::vector<Diagnostic> &diagnostics)
{
    std::int64_t wide = 0;
    if (!getInt64(value, path, wide, diagnostics))
        return false;
    if (wide < std::numeric_limits<int>::min() ||
        wide > std::numeric_limits<int>::max()) {
        diagnostics.push_back(detail::diagnosticFor(path, "invalid-number"));
        return false;
    }
    out = static_cast<int>(wide);
    return true;
}

bool getDouble(const JsonValue &value, const std::string &path, double &out,
               std::vector<Diagnostic> &diagnostics)
{
    if (value.type != JsonValue::Type::Number) {
        diagnostics.push_back(detail::diagnosticFor(path, "invalid-type"));
        return false;
    }
    const char *first = value.text.data();
    const char *last = first + value.text.size();
    double parsedValue = 0.0;
    const auto parsed =
        std::from_chars(first, last, parsedValue, std::chars_format::general);
    if (parsed.ec == std::errc::result_out_of_range ||
        (parsed.ec == std::errc{} && !std::isfinite(parsedValue))) {
        diagnostics.push_back(detail::diagnosticFor(path, "non-finite"));
        return false;
    }
    if (parsed.ec != std::errc{} || parsed.ptr != last) {
        diagnostics.push_back(detail::diagnosticFor(path, "invalid-number"));
        return false;
    }
    out = parsedValue;
    return true;
}

bool decodeDrive(const JsonValue &value, const std::string &path, DriveMode &out,
                 std::vector<Diagnostic> &diagnostics)
{
    std::string text;
    if (!getString(value, path, text, diagnostics))
        return false;
    if (text == "explicit") {
        out = DriveMode::Explicit;
        return true;
    }
    if (text == "virtual-elapsed") {
        out = DriveMode::VirtualElapsed;
        return true;
    }
    diagnostics.push_back(detail::diagnosticFor(path, "invalid-drive"));
    return false;
}

bool decodeFrameHandling(const JsonValue &value, const std::string &path,
                         FrameHandling &out,
                         std::vector<Diagnostic> &diagnostics)
{
    std::string text;
    if (!getString(value, path, text, diagnostics))
        return false;
    if (text == "drop") {
        out = FrameHandling::Drop;
        return true;
    }
    if (text == "slowdown") {
        out = FrameHandling::Slowdown;
        return true;
    }
    diagnostics.push_back(detail::diagnosticFor(path, "invalid-frame-handling"));
    return false;
}

bool decodePhase(const JsonValue &value, const std::string &path, RunPhase &out,
                 std::vector<Diagnostic> &diagnostics)
{
    std::string text;
    if (!getString(value, path, text, diagnostics))
        return false;
    if (text == "stopped")
        out = RunPhase::Stopped;
    else if (text == "running")
        out = RunPhase::Running;
    else if (text == "paused")
        out = RunPhase::Paused;
    else if (text == "held")
        out = RunPhase::Held;
    else {
        diagnostics.push_back(detail::diagnosticFor(path, "invalid-phase"));
        return false;
    }
    return true;
}

bool decodeSourcePhase(const JsonValue &value, const std::string &path,
                       SourcePhase &out,
                       std::vector<Diagnostic> &diagnostics)
{
    std::string text;
    if (!getString(value, path, text, diagnostics))
        return false;
    if (text == "visible") {
        out = SourcePhase::Visible;
        return true;
    }
    if (text == "complementary") {
        out = SourcePhase::Complementary;
        return true;
    }
    diagnostics.push_back(detail::diagnosticFor(path, "invalid-source-phase"));
    return false;
}

bool decodeSourceRole(const JsonValue &value, const std::string &path,
                      SourceRole &out, std::vector<Diagnostic> &diagnostics)
{
    std::string text;
    if (!getString(value, path, text, diagnostics))
        return false;
    if (text == "chosen") {
        out = SourceRole::Chosen;
        return true;
    }
    if (text == "paired") {
        out = SourceRole::Paired;
        return true;
    }
    diagnostics.push_back(detail::diagnosticFor(path, "invalid-source-role"));
    return false;
}

bool decodeShellRole(const JsonValue &value, const std::string &path, ShellRole &out,
                     std::vector<Diagnostic> &diagnostics)
{
    std::string text;
    if (!getString(value, path, text, diagnostics))
        return false;
    if (text == "chosen")
        out = ShellRole::Chosen;
    else if (text == "paired")
        out = ShellRole::Paired;
    else if (text == "hidden")
        out = ShellRole::Hidden;
    else {
        diagnostics.push_back(detail::diagnosticFor(path, "invalid-shell-role"));
        return false;
    }
    return true;
}

bool decodeContinuous(const JsonValue &value, const std::string &path,
                      ContinuousExpectation &out,
                      std::vector<Diagnostic> &diagnostics)
{
    if (!requireObject(value, path, diagnostics))
        return false;
    bool ok = true;
    bool haveValue = false;
    const JsonValue *tolerance = nullptr;
    bool haveAbsolute = false;
    bool haveShort = false;
    for (const auto &entry : value.object) {
        if (entry.first == "value") {
            haveValue = true;
        } else if (entry.first == "absoluteTolerance") {
            haveAbsolute = true;
            tolerance = &entry.second;
        } else if (entry.first == "tolerance") {
            haveShort = true;
            if (!tolerance)
                tolerance = &entry.second;
        } else {
            diagnostics.push_back(detail::diagnosticFor(
                joinPath(path, entry.first), "unknown-key"));
            ok = false;
        }
    }
    if (!haveValue) {
        diagnostics.push_back(
            detail::diagnosticFor(joinPath(path, "value"), "missing-field"));
        ok = false;
    }
    if (haveAbsolute && haveShort) {
        diagnostics.push_back(
            detail::diagnosticFor(joinPath(path, "tolerance"), "duplicate-field"));
        ok = false;
    }
    if (!haveAbsolute && !haveShort) {
        diagnostics.push_back(detail::diagnosticFor(
            joinPath(path, "absoluteTolerance"), "missing-field"));
        ok = false;
    }
    if (!ok)
        return false;
    const JsonValue *valueField = findField(value, "value");
    const std::string toleranceKey = haveAbsolute ? "absoluteTolerance" : "tolerance";
    return getDouble(*valueField, joinPath(path, "value"), out.value, diagnostics) &&
           getDouble(*tolerance, joinPath(path, toleranceKey), out.absoluteTolerance,
                     diagnostics);
}

bool decodeExpectedWave(const JsonValue &value, const std::string &path,
                        ExpectedWave &out, std::vector<Diagnostic> &diagnostics)
{
    if (!requireObject(value, path, diagnostics))
        return false;
    if (!checkObjectKeys(value, path,
                         {"emission", "centerX", "radius", "resolution", "emissionTime"},
                         {}, diagnostics))
        return false;
    bool ok = true;
    if (const JsonValue *field = findField(value, "emission")) {
        std::int64_t parsed = 0;
        if (getInt64(*field, joinPath(path, "emission"), parsed, diagnostics))
            out.emission = parsed;
        else
            ok = false;
    }
    if (const JsonValue *field = findField(value, "centerX")) {
        ContinuousExpectation parsed;
        if (decodeContinuous(*field, joinPath(path, "centerX"), parsed, diagnostics))
            out.centerX = parsed;
        else
            ok = false;
    }
    if (const JsonValue *field = findField(value, "radius")) {
        ContinuousExpectation parsed;
        if (decodeContinuous(*field, joinPath(path, "radius"), parsed, diagnostics))
            out.radius = parsed;
        else
            ok = false;
    }
    if (const JsonValue *field = findField(value, "resolution")) {
        int parsed = 0;
        if (getInt(*field, joinPath(path, "resolution"), parsed, diagnostics))
            out.resolution = parsed;
        else
            ok = false;
    }
    if (const JsonValue *field = findField(value, "emissionTime")) {
        ContinuousExpectation parsed;
        if (decodeContinuous(*field, joinPath(path, "emissionTime"), parsed,
                             diagnostics))
            out.emissionTime = parsed;
        else
            ok = false;
    }
    return ok;
}

bool decodeExpectedObservation(const JsonValue &value, const std::string &path,
                               ExpectedObservation &out,
                               std::vector<Diagnostic> &diagnostics)
{
    if (!requireObject(value, path, diagnostics))
        return false;
    if (!checkObjectKeys(value, path,
                         {"runId", "revision", "phase", "frame", "av", "resolution",
                          "alternating", "sourcePhase", "sourceX", "waveCount",
                          "waves", "sourceRole", "shellRoles"},
                         {}, diagnostics))
        return false;
    bool ok = true;
    if (const JsonValue *field = findField(value, "runId")) {
        std::uint64_t parsed = 0;
        if (getUint64(*field, joinPath(path, "runId"), parsed, diagnostics))
            out.runId = parsed;
        else
            ok = false;
    }
    if (const JsonValue *field = findField(value, "revision")) {
        std::uint64_t parsed = 0;
        if (getUint64(*field, joinPath(path, "revision"), parsed, diagnostics))
            out.revision = parsed;
        else
            ok = false;
    }
    if (const JsonValue *field = findField(value, "phase")) {
        RunPhase parsed = RunPhase::Stopped;
        if (decodePhase(*field, joinPath(path, "phase"), parsed, diagnostics))
            out.phase = parsed;
        else
            ok = false;
    }
    if (const JsonValue *field = findField(value, "frame")) {
        std::int64_t parsed = 0;
        if (getInt64(*field, joinPath(path, "frame"), parsed, diagnostics))
            out.frame = parsed;
        else
            ok = false;
    }
    if (const JsonValue *field = findField(value, "av")) {
        ContinuousExpectation parsed;
        if (decodeContinuous(*field, joinPath(path, "av"), parsed, diagnostics))
            out.av = parsed;
        else
            ok = false;
    }
    if (const JsonValue *field = findField(value, "resolution")) {
        int parsed = 0;
        if (getInt(*field, joinPath(path, "resolution"), parsed, diagnostics))
            out.resolution = parsed;
        else
            ok = false;
    }
    if (const JsonValue *field = findField(value, "alternating")) {
        bool parsed = false;
        if (getBool(*field, joinPath(path, "alternating"), parsed, diagnostics))
            out.alternating = parsed;
        else
            ok = false;
    }
    if (const JsonValue *field = findField(value, "sourcePhase")) {
        SourcePhase parsed = SourcePhase::Visible;
        if (decodeSourcePhase(*field, joinPath(path, "sourcePhase"), parsed, diagnostics))
            out.sourcePhase = parsed;
        else
            ok = false;
    }
    if (const JsonValue *field = findField(value, "sourceX")) {
        ContinuousExpectation parsed;
        if (decodeContinuous(*field, joinPath(path, "sourceX"), parsed, diagnostics))
            out.sourceX = parsed;
        else
            ok = false;
    }
    if (const JsonValue *field = findField(value, "waveCount")) {
        std::uint64_t parsed = 0;
        if (getUint64(*field, joinPath(path, "waveCount"), parsed, diagnostics)) {
            if (parsed > std::numeric_limits<std::size_t>::max()) {
                diagnostics.push_back(
                    detail::diagnosticFor(joinPath(path, "waveCount"), "invalid-number"));
                ok = false;
            } else {
                out.waveCount = static_cast<std::size_t>(parsed);
            }
        } else {
            ok = false;
        }
    }
    if (const JsonValue *field = findField(value, "waves")) {
        const std::string wavesPath = joinPath(path, "waves");
        if (!requireArray(*field, wavesPath, diagnostics)) {
            ok = false;
        } else {
            std::vector<ExpectedWave> waves;
            bool wavesOk = true;
            for (std::size_t index = 0; index < field->array.size(); ++index) {
                ExpectedWave parsed;
                if (decodeExpectedWave(field->array[index],
                                       indexPath(wavesPath, index), parsed, diagnostics))
                    waves.push_back(parsed);
                else
                    wavesOk = false;
            }
            if (wavesOk)
                out.waves = std::move(waves);
            else
                ok = false;
        }
    }
    if (const JsonValue *field = findField(value, "sourceRole")) {
        SourceRole parsed = SourceRole::Chosen;
        if (decodeSourceRole(*field, joinPath(path, "sourceRole"), parsed, diagnostics))
            out.sourceRole = parsed;
        else
            ok = false;
    }
    if (const JsonValue *field = findField(value, "shellRoles")) {
        const std::string rolesPath = joinPath(path, "shellRoles");
        if (!requireArray(*field, rolesPath, diagnostics)) {
            ok = false;
        } else {
            std::vector<ShellRole> roles;
            bool rolesOk = true;
            for (std::size_t index = 0; index < field->array.size(); ++index) {
                ShellRole parsed = ShellRole::Chosen;
                if (decodeShellRole(field->array[index], indexPath(rolesPath, index),
                                    parsed, diagnostics))
                    roles.push_back(parsed);
                else
                    rolesOk = false;
            }
            if (rolesOk)
                out.shellRoles = std::move(roles);
            else
                ok = false;
        }
    }
    return ok;
}

bool decodeOperation(const JsonValue &value, const std::string &path,
                     Operation &out, std::vector<Diagnostic> &diagnostics)
{
    if (!requireObject(value, path, diagnostics))
        return false;
    const JsonValue *commandField = findField(value, "command");
    const JsonValue *elapsedField = findField(value, "elapsedNanoseconds");
    const JsonValue *checkpointField = findField(value, "checkpoint");
    bool keysOk = true;
    for (const auto &entry : value.object) {
        if (entry.first != "command" && entry.first != "elapsedNanoseconds" &&
            entry.first != "checkpoint") {
            diagnostics.push_back(
                detail::diagnosticFor(joinPath(path, entry.first), "unknown-key"));
            keysOk = false;
        }
    }
    int present = (commandField ? 1 : 0) + (elapsedField ? 1 : 0) +
                  (checkpointField ? 1 : 0);
    if (present != 1) {
        diagnostics.push_back(detail::diagnosticFor(path, "invalid-operation"));
        keysOk = false;
    }
    if (!keysOk)
        return false;

    if (commandField) {
        std::string text;
        if (!getString(*commandField, joinPath(path, "command"), text, diagnostics))
            return false;
        Command command;
        Diagnostic parsedDiagnostic;
        if (!detail::parseCommandText(text, command, parsedDiagnostic)) {
            std::string field = path;
            if (!parsedDiagnostic.field.empty())
                field += "." + parsedDiagnostic.field;
            diagnostics.push_back(
                detail::diagnosticFor(field, parsedDiagnostic.code));
            return false;
        }
        out.kind = OperationKind::Command;
        out.command = command;
        return true;
    }
    if (elapsedField) {
        std::int64_t elapsed = 0;
        if (!getInt64(*elapsedField, joinPath(path, "elapsedNanoseconds"), elapsed,
                      diagnostics))
            return false;
        out.kind = OperationKind::ElapsedSample;
        out.elapsedNanoseconds = elapsed;
        return true;
    }
    const std::string checkpointPath = joinPath(path, "checkpoint");
    if (!requireObject(*checkpointField, checkpointPath, diagnostics))
        return false;
    if (!checkObjectKeys(*checkpointField, checkpointPath, {"expect"}, {"expect"},
                         diagnostics))
        return false;
    const JsonValue *expect = findField(*checkpointField, "expect");
    ExpectedObservation expectation;
    if (!decodeExpectedObservation(*expect, joinPath(checkpointPath, "expect"),
                                   expectation, diagnostics))
        return false;
    out.kind = OperationKind::Checkpoint;
    out.expectation = std::move(expectation);
    return true;
}

bool decodeScenario(const JsonValue &value, const std::string &path, Scenario &out,
                    std::vector<Diagnostic> &diagnostics)
{
    if (!requireObject(value, path, diagnostics))
        return false;
    if (!checkObjectKeys(value, path,
                         {"caseId", "drive", "frameHandling", "initial", "operations"},
                         {"caseId", "drive", "initial", "operations"}, diagnostics))
        return false;
    bool ok = true;
    if (const JsonValue *field = findField(value, "caseId")) {
        if (!getString(*field, joinPath(path, "caseId"), out.caseId, diagnostics))
            ok = false;
    }
    if (const JsonValue *field = findField(value, "drive")) {
        if (!decodeDrive(*field, joinPath(path, "drive"), out.drive, diagnostics))
            ok = false;
    }
    if (const JsonValue *field = findField(value, "frameHandling")) {
        if (!decodeFrameHandling(*field, joinPath(path, "frameHandling"),
                                 out.frameHandling, diagnostics))
            ok = false;
    }
    const JsonValue *initial = findField(value, "initial");
    const std::string initialPath = joinPath(path, "initial");
    if (!requireObject(*initial, initialPath, diagnostics)) {
        ok = false;
    } else if (!checkObjectKeys(*initial, initialPath,
                                {"av", "resolution", "alternating",
                                 "complementaryDisplay"},
                                {"av", "resolution", "alternating",
                                 "complementaryDisplay"},
                                diagnostics)) {
        ok = false;
    } else {
        if (!getDouble(*findField(*initial, "av"), joinPath(initialPath, "av"),
                       out.initialAv, diagnostics))
            ok = false;
        if (!getInt(*findField(*initial, "resolution"),
                    joinPath(initialPath, "resolution"), out.resolution, diagnostics))
            ok = false;
        if (!getBool(*findField(*initial, "alternating"),
                     joinPath(initialPath, "alternating"), out.alternating,
                     diagnostics))
            ok = false;
        if (!getBool(*findField(*initial, "complementaryDisplay"),
                     joinPath(initialPath, "complementaryDisplay"),
                     out.complementaryDisplay, diagnostics))
            ok = false;
    }
    const JsonValue *operations = findField(value, "operations");
    const std::string operationsPath = joinPath(path, "operations");
    if (!requireArray(*operations, operationsPath, diagnostics)) {
        ok = false;
    } else if (operations->array.size() > maxCaseOperations) {
        diagnostics.push_back(
            detail::diagnosticFor(operationsPath, "too-many-operations"));
        ok = false;
    } else {
        std::vector<Operation> parsedOperations;
        for (std::size_t index = 0; index < operations->array.size(); ++index) {
            Operation operation;
            if (decodeOperation(operations->array[index],
                                indexPath(operationsPath, index), operation,
                                diagnostics))
                parsedOperations.push_back(operation);
            else
                ok = false;
        }
        if (ok)
            out.operations = std::move(parsedOperations);
    }
    return ok;
}

bool decodeRoot(const JsonValue &root, Batch &batch,
                std::vector<Diagnostic> &diagnostics)
{
    if (!requireObject(root, "document", diagnostics))
        return false;
    if (!checkObjectKeys(root, "", {"formatVersion", "cases"},
                         {"formatVersion", "cases"}, diagnostics))
        return false;
    int version = 0;
    if (!getInt(*findField(root, "formatVersion"), "formatVersion", version,
                diagnostics))
        return false;
    if (version != scenarioBatchFormatVersion) {
        diagnostics.push_back(
            detail::diagnosticFor("formatVersion", "unsupported-version"));
        return false;
    }
    const JsonValue *cases = findField(root, "cases");
    if (!requireArray(*cases, "cases", diagnostics))
        return false;
    if (cases->array.size() > maxBatchCases) {
        diagnostics.push_back(detail::diagnosticFor("cases", "too-many-cases"));
        return false;
    }
    bool ok = true;
    std::vector<Scenario> parsedCases;
    for (std::size_t index = 0; index < cases->array.size(); ++index) {
        Scenario scenario;
        if (decodeScenario(cases->array[index], indexPath("cases", index), scenario,
                           diagnostics))
            parsedCases.push_back(std::move(scenario));
        else
            ok = false;
    }
    if (!ok)
        return false;
    batch.cases = std::move(parsedCases);
    return true;
}

} // namespace

ScenarioDocumentResult decodeScenarioBatch(std::string_view bytes)
{
    ScenarioDocumentResult result;
    JsonValue root;
    std::vector<Diagnostic> diagnostics;
    if (!JsonParser{}.parse(bytes, root, diagnostics)) {
        result.diagnostics = std::move(diagnostics);
        return result;
    }
    Batch batch;
    if (!decodeRoot(root, batch, diagnostics)) {
        result.diagnostics = std::move(diagnostics);
        return result;
    }
    diagnostics = detail::validateBatch(batch);
    if (!diagnostics.empty()) {
        result.diagnostics = std::move(diagnostics);
        return result;
    }
    result.batch = std::move(batch);
    return result;
}

} // namespace chaos::tools
