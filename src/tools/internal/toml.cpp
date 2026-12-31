// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "toml.h"

#include "preset_model.h"
#include "shared.h"

#include <cerrno>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <map>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

namespace chaos::tools {
namespace {

enum class TomlKind { String, Integer, Float, Boolean };

struct TomlValue
{
    TomlKind kind = TomlKind::String;
    std::string text;
    std::int64_t integer = 0;
    double real = 0.0;
    bool boolean = false;
    bool overflow = false;
};

struct TomlEntry
{
    std::string section; // "" for top level, "settings", or an unknown table
    std::string key;
    TomlValue value;
};

struct TomlParseError
{
    std::vector<Diagnostic> diagnostics;
};

class TomlParser
{
public:
    explicit TomlParser(std::string_view input) : input_(input) {}

    bool parse(std::vector<TomlEntry> &entries, std::vector<Diagnostic> &diagnostics)
    {
        entries_ = &entries;
        diagnostics_ = &diagnostics;
        try {
            parseLines();
        } catch (const TomlParseError &error) {
            diagnostics.insert(diagnostics.end(), error.diagnostics.begin(),
                               error.diagnostics.end());
            return false;
        }
        return true;
    }

private:
    std::string_view input_;
    std::vector<TomlEntry> *entries_ = nullptr;
    std::vector<Diagnostic> *diagnostics_ = nullptr;
    std::string section_;
    bool sectionUnknown_ = false;
    std::unordered_set<std::string> seenTables_;

    [[noreturn]] void fail()
    {
        throw TomlParseError{{Diagnostic{"document", "invalid-toml"}}};
    }

    void semanticFailure(const std::string &field, const std::string &code)
    {
        diagnostics_->push_back(Diagnostic{field, code});
    }

    static bool isSpace(char character)
    {
        return character == ' ' || character == '\t';
    }

    static bool isBareKeyCharacter(char character)
    {
        return (character >= 'A' && character <= 'Z') ||
               (character >= 'a' && character <= 'z') ||
               (character >= '0' && character <= '9') || character == '_' ||
               character == '-';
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

    unsigned parseHex(std::string_view line, std::size_t &index, int digits)
    {
        unsigned value = 0;
        for (int count = 0; count < digits; ++count) {
            if (index >= line.size())
                fail();
            const char digit = line[index++];
            value <<= 4;
            if (digit >= '0' && digit <= '9')
                value |= static_cast<unsigned>(digit - '0');
            else if (digit >= 'a' && digit <= 'f')
                value |= static_cast<unsigned>(digit - 'a' + 10);
            else if (digit >= 'A' && digit <= 'F')
                value |= static_cast<unsigned>(digit - 'A' + 10);
            else
                fail();
        }
        return value;
    }

    std::string parseBasicString(std::string_view line, std::size_t &index)
    {
        if (index + 2 < line.size() && line.substr(index, 3) == "\"\"\"")
            fail();
        ++index; // opening quote
        std::string out;
        while (index < line.size()) {
            const unsigned char character =
                static_cast<unsigned char>(line[index++]);
            if (character == '"')
                return out;
            if (character == '\\') {
                if (index >= line.size())
                    fail();
                const char escape = line[index++];
                switch (escape) {
                case '"':
                    out.push_back('"');
                    break;
                case '\\':
                    out.push_back('\\');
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
                    const unsigned codePoint = parseHex(line, index, 4);
                    if (codePoint >= 0xD800 && codePoint <= 0xDFFF)
                        fail();
                    appendUtf8(out, codePoint);
                    break;
                }
                case 'U': {
                    const unsigned codePoint = parseHex(line, index, 8);
                    if (codePoint > 0x10FFFF ||
                        (codePoint >= 0xD800 && codePoint <= 0xDFFF))
                        fail();
                    appendUtf8(out, codePoint);
                    break;
                }
                default:
                    fail();
                }
                continue;
            }
            if (character < 0x20 && character != '\t')
                fail();
            out.push_back(static_cast<char>(character));
        }
        fail();
    }

    std::string parseLiteralString(std::string_view line, std::size_t &index)
    {
        if (index + 2 < line.size() && line.substr(index, 3) == "'''")
            fail();
        ++index; // opening quote
        std::string out;
        while (index < line.size()) {
            const unsigned char character =
                static_cast<unsigned char>(line[index++]);
            if (character == '\'')
                return out;
            if (character < 0x20 && character != '\t')
                fail();
            out.push_back(static_cast<char>(character));
        }
        fail();
    }

    std::string parseKey(std::string_view line, std::size_t &index)
    {
        while (index < line.size() && isSpace(line[index]))
            ++index;
        if (index >= line.size())
            fail();
        std::string key;
        if (line[index] == '"') {
            key = parseBasicString(line, index);
        } else if (line[index] == '\'') {
            key = parseLiteralString(line, index);
        } else {
            const std::size_t start = index;
            while (index < line.size() && isBareKeyCharacter(line[index]))
                ++index;
            if (index == start)
                fail();
            key = std::string(line.substr(start, index - start));
        }
        if (key.empty())
            fail();
        return key;
    }

    void skipComment(std::string_view line, std::size_t &index)
    {
        if (index < line.size() && line[index] == '#') {
            ++index;
            while (index < line.size()) {
                const unsigned char character =
                    static_cast<unsigned char>(line[index++]);
                if ((character < 0x20 && character != '\t') || character == 0x7F)
                    fail();
            }
        }
    }

    TomlValue parseValue(std::string_view line, std::size_t &index)
    {
        while (index < line.size() && isSpace(line[index]))
            ++index;
        if (index >= line.size())
            fail();
        TomlValue value;
        const char first = line[index];
        if (first == '"') {
            value.kind = TomlKind::String;
            value.text = parseBasicString(line, index);
        } else if (first == '\'') {
            value.kind = TomlKind::String;
            value.text = parseLiteralString(line, index);
        } else {
            const std::size_t start = index;
            while (index < line.size() && !isSpace(line[index]) && line[index] != '#')
                ++index;
            if (index == start)
                fail();
            const std::string token(line.substr(start, index - start));
            if (token == "true" || token == "false") {
                value.kind = TomlKind::Boolean;
                value.boolean = token == "true";
            } else if (token == "nan" || token == "+nan" || token == "-nan") {
                value.kind = TomlKind::Float;
                value.real = std::numeric_limits<double>::quiet_NaN();
            } else if (token == "inf" || token == "+inf") {
                value.kind = TomlKind::Float;
                value.real = std::numeric_limits<double>::infinity();
            } else if (token == "-inf") {
                value.kind = TomlKind::Float;
                value.real = -std::numeric_limits<double>::infinity();
            } else {
                value = parseNumber(token);
            }
        }
        while (index < line.size() && isSpace(line[index]))
            ++index;
        if (index < line.size() && line[index] == '#')
            skipComment(line, index);
        if (index != line.size())
            fail();
        return value;
    }

    static bool validIntegerBody(const std::string &body)
    {
        if (body.empty())
            return false;
        if (body == "0")
            return true;
        if (body[0] < '1' || body[0] > '9')
            return false;
        for (const char character : body) {
            if (character < '0' || character > '9')
                return false;
        }
        return true;
    }

    static bool validFloatBody(const std::string &body, bool &hasDot, bool &hasExponent)
    {
        if (body.empty())
            return false;
        std::size_t index = 0;
        if (body[index] == '0') {
            ++index;
            if (index < body.size() && body[index] >= '0' && body[index] <= '9')
                return false;
        } else if (body[index] >= '1' && body[index] <= '9') {
            while (index < body.size() && body[index] >= '0' &&
                   body[index] <= '9')
                ++index;
        } else {
            return false;
        }
        if (index < body.size() && body[index] == '.') {
            hasDot = true;
            ++index;
            const std::size_t start = index;
            while (index < body.size() && body[index] >= '0' &&
                   body[index] <= '9')
                ++index;
            if (index == start)
                return false;
        }
        if (index < body.size() &&
            (body[index] == 'e' || body[index] == 'E')) {
            hasExponent = true;
            ++index;
            if (index < body.size() &&
                (body[index] == '+' || body[index] == '-'))
                ++index;
            const std::size_t start = index;
            while (index < body.size() && body[index] >= '0' &&
                   body[index] <= '9')
                ++index;
            if (index == start)
                return false;
        }
        return index == body.size() && (hasDot || hasExponent);
    }

    TomlValue parseNumber(const std::string &token)
    {
        bool hasDot = false;
        bool hasExponent = false;
        std::size_t index = 0;
        bool negative = false;
        if (index < token.size() && (token[index] == '+' || token[index] == '-')) {
            negative = token[index] == '-';
            ++index;
        }
        if (index >= token.size())
            fail();
        const std::string body = token.substr(index);
        for (const char character : token) {
            if (character == '.')
                hasDot = true;
            if (character == 'e' || character == 'E')
                hasExponent = true;
        }
        if (hasDot || hasExponent) {
            bool dot = false;
            bool exponent = false;
            if (!validFloatBody(body, dot, exponent))
                fail();
            TomlValue value;
            value.kind = TomlKind::Float;
            const char *first = body.data();
            const char *last = first + body.size();
            double parsed = 0.0;
            const auto result = std::from_chars(first, last, parsed,
                                                std::chars_format::general);
            if (result.ec == std::errc::result_out_of_range) {
                const bool tinyExponent =
                    body.find("e-") != std::string::npos ||
                    body.find("E-") != std::string::npos;
                value.real = tinyExponent ? 0.0
                                          : (negative
                                                 ? -std::numeric_limits<double>::infinity()
                                                 : std::numeric_limits<double>::infinity());
            } else if (result.ec != std::errc{} || result.ptr != last) {
                fail();
            } else {
                value.real = negative ? -parsed : parsed;
            }
            return value;
        }
        if (!validIntegerBody(body))
            fail();
        TomlValue value;
        value.kind = TomlKind::Integer;
        const char *first = body.data();
        const char *last = first + body.size();
        std::int64_t parsed = 0;
        const auto result = std::from_chars(first, last, parsed);
        if (result.ec == std::errc::result_out_of_range) {
            value.overflow = true;
        } else if (result.ec != std::errc{} || result.ptr != last) {
            fail();
        } else {
            if (negative) {
                if (parsed == std::numeric_limits<std::int64_t>::min())
                    value.integer = parsed;
                else
                    value.integer = -parsed;
            } else {
                value.integer = parsed;
            }
        }
        return value;
    }

    void parseTableHeader(std::string_view line)
    {
        std::size_t index = 1;
        if (index < line.size() && line[index] == '[')
            fail();
        const std::size_t start = index;
        // Find matching closing bracket while respecting basic quoted table names.
        bool inBasic = false;
        bool inLiteral = false;
        bool escaped = false;
        std::size_t closing = std::string_view::npos;
        for (; index < line.size(); ++index) {
            const char character = line[index];
            if (inBasic) {
                if (escaped)
                    escaped = false;
                else if (character == '\\')
                    escaped = true;
                else if (character == '"')
                    inBasic = false;
            } else if (inLiteral) {
                if (character == '\'')
                    inLiteral = false;
            } else if (character == '"') {
                inBasic = true;
            } else if (character == '\'') {
                inLiteral = true;
            } else if (character == ']') {
                closing = index;
                break;
            }
        }
        if (closing == std::string_view::npos)
            fail();
        std::string_view inner = line.substr(start, closing - start);
        while (!inner.empty() && isSpace(inner.back()))
            inner.remove_suffix(1);
        while (!inner.empty() && isSpace(inner.front()))
            inner.remove_prefix(1);
        std::size_t keyIndex = 0;
        std::string name;
        if (!inner.empty() && (inner[0] == '"' || inner[0] == '\'')) {
            name = parseKey(inner, keyIndex);
            while (keyIndex < inner.size() && isSpace(inner[keyIndex]))
                ++keyIndex;
            if (keyIndex != inner.size())
                fail();
        } else {
            if (inner.empty())
                fail();
            for (const char character : inner) {
                if (!isBareKeyCharacter(character))
                    fail();
            }
            name = std::string(inner);
        }
        index = closing + 1;
        while (index < line.size() && isSpace(line[index]))
            ++index;
        if (index < line.size() && line[index] == '#')
            skipComment(line, index);
        if (index != line.size())
            fail();

        if (!seenTables_.insert(name).second) {
            semanticFailure(name == "settings" ? "settings" : name,
                            "duplicate-key");
            section_ = name;
            sectionUnknown_ = true;
            return;
        }
        if (name == "settings") {
            section_ = "settings";
            sectionUnknown_ = false;
        } else {
            section_ = name;
            sectionUnknown_ = true;
            semanticFailure(name, "unknown-field");
        }
    }

    void parseAssignment(std::string_view line)
    {
        std::size_t index = 0;
        const std::string key = parseKey(line, index);
        while (index < line.size() && isSpace(line[index]))
            ++index;
        if (index >= line.size() || line[index] != '=')
            fail();
        ++index;
        const TomlValue value = parseValue(line, index);
        if (sectionUnknown_)
            return;
        entries_->push_back(TomlEntry{section_, key, value});
    }

    void parseLine(std::string_view line)
    {
        std::size_t index = 0;
        while (index < line.size() && isSpace(line[index]))
            ++index;
        if (index >= line.size())
            return;
        const std::string_view trimmed = line.substr(index);
        if (trimmed.front() == '#') {
            std::size_t commentIndex = 0;
            skipComment(trimmed, commentIndex);
            return;
        }
        if (trimmed.front() == '[') {
            parseTableHeader(trimmed);
            return;
        }
        parseAssignment(trimmed);
    }

    void parseLines()
    {
        std::size_t position = 0;
        while (position < input_.size()) {
            const std::size_t start = position;
            std::size_t lineEnd = position;
            while (lineEnd < input_.size() && input_[lineEnd] != '\n' &&
                   input_[lineEnd] != '\r')
                ++lineEnd;
            if (lineEnd < input_.size() && input_[lineEnd] == '\r') {
                if (lineEnd + 1 >= input_.size() || input_[lineEnd + 1] != '\n')
                    fail();
                parseLine(input_.substr(start, lineEnd - start));
                position = lineEnd + 2;
            } else if (lineEnd < input_.size()) {
                parseLine(input_.substr(start, lineEnd - start));
                position = lineEnd + 1;
            } else {
                parseLine(input_.substr(start, lineEnd - start));
                position = lineEnd;
            }
        }
    }
};

bool isKnownTopField(const std::string &key)
{
    return key == "format_version" || key == "catalogue_version" ||
           key == "preset_id" || key == "revision" || key == "name";
}

bool isKnownSettingField(const std::string &key)
{
    for (std::size_t index = 0; index < detail::presetSettingKeyCount; ++index) {
        if (key == detail::presetSettingKey(index))
            return true;
    }
    return false;
}

std::string escapeBasicString(const std::string &text)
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
            if (character < 0x20 || character == 0x7F) {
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

} // namespace

namespace detail {

PresetDocumentResult decodeTomlPreset(std::string_view bytes)
{
    PresetDocumentResult result;
    const auto fail = [&](const std::string &field, const std::string &code) {
        result.diagnostics.push_back(Diagnostic{field, code});
        return result;
    };

    if (bytes.size() > maxPresetDocumentBytes)
        return fail("document", "too-large");
    if (!validUtf8(std::string(bytes)))
        return fail("document", "invalid-toml");

    std::vector<TomlEntry> entries;
    std::vector<Diagnostic> diagnostics;
    TomlParser parser(bytes);
    if (!parser.parse(entries, diagnostics)) {
        result.diagnostics = std::move(diagnostics);
        return result;
    }

    std::map<std::string, TomlValue> top;
    std::map<std::string, TomlValue> settings;
    std::unordered_set<std::string> seenTop;
    std::unordered_set<std::string> seenSettings;

    for (const TomlEntry &entry : entries) {
        if (entry.section == "settings") {
            const std::string &key = entry.key;
            const std::string field = "settings." + key;
            if (!seenSettings.insert(key).second) {
                diagnostics.push_back(Diagnostic{field, "duplicate-key"});
                continue;
            }
            if (!isKnownSettingField(key)) {
                diagnostics.push_back(Diagnostic{field, "unknown-field"});
                continue;
            }
            settings.emplace(key, entry.value);
        } else if (entry.section.empty()) {
            const std::string &field = entry.key;
            if (!seenTop.insert(field).second) {
                diagnostics.push_back(Diagnostic{field, "duplicate-key"});
                continue;
            }
            if (!isKnownTopField(field)) {
                diagnostics.push_back(Diagnostic{field, "unknown-field"});
                continue;
            }
            top.emplace(field, entry.value);
        }
    }
    PresetRevision preset;
    std::unordered_set<std::string> handled;
    const auto markHandled = [&](const std::string &field) {
        handled.insert(field);
    };

    const auto requireTop = [&](const std::string &field, TomlKind kind,
                                const TomlValue *&out) {
        const auto found = top.find(field);
        if (found == top.end()) {
            diagnostics.push_back(Diagnostic{field, "missing-field"});
            markHandled(field);
            out = nullptr;
            return;
        }
        if (found->second.kind != kind) {
            diagnostics.push_back(Diagnostic{field, "invalid-value"});
            markHandled(field);
            out = nullptr;
            return;
        }
        out = &found->second;
    };

    const TomlValue *formatValue = nullptr;
    requireTop("format_version", TomlKind::Integer, formatValue);
    if (formatValue) {
        if (formatValue->overflow || formatValue->integer != presetFormatVersion) {
            diagnostics.push_back(
                Diagnostic{"format_version", "unsupported-format-version"});
            markHandled("format_version");
        } else {
            preset.formatVersion = static_cast<int>(formatValue->integer);
        }
    }

    const TomlValue *catalogueValue = nullptr;
    requireTop("catalogue_version", TomlKind::String, catalogueValue);
    if (catalogueValue) {
        if (catalogueValue->text != presetCatalogueVersion()) {
            diagnostics.push_back(
                Diagnostic{"catalogue_version", "unsupported-catalogue-version"});
            markHandled("catalogue_version");
        } else {
            preset.catalogueVersion = catalogueValue->text;
        }
    }

    const TomlValue *idValue = nullptr;
    requireTop("preset_id", TomlKind::String, idValue);
    if (idValue)
        preset.presetId = idValue->text;

    const TomlValue *revisionValue = nullptr;
    requireTop("revision", TomlKind::Integer, revisionValue);
    if (revisionValue) {
        if (revisionValue->overflow) {
            diagnostics.push_back(Diagnostic{"revision", "invalid-value"});
            markHandled("revision");
        } else {
            preset.revision = revisionValue->integer;
        }
    }

    const TomlValue *nameValue = nullptr;
    requireTop("name", TomlKind::String, nameValue);
    if (nameValue)
        preset.name = nameValue->text;

    const auto requireSetting = [&](const std::string &key, TomlKind kind,
                                    const TomlValue *&out) {
        const std::string field = "settings." + key;
        const auto found = settings.find(key);
        if (found == settings.end()) {
            diagnostics.push_back(Diagnostic{field, "missing-field"});
            markHandled(field);
            out = nullptr;
            return;
        }
        if (found->second.kind != kind) {
            diagnostics.push_back(Diagnostic{field, "invalid-value"});
            markHandled(field);
            out = nullptr;
            return;
        }
        out = &found->second;
    };

    const TomlValue *avValue = nullptr;
    requireSetting("av", TomlKind::Float, avValue);
    if (avValue)
        preset.settings.av = avValue->real;

    const TomlValue *resolutionValue = nullptr;
    requireSetting("resolution", TomlKind::Integer, resolutionValue);
    if (resolutionValue) {
        if (resolutionValue->overflow || resolutionValue->integer < -2147483648LL ||
            resolutionValue->integer > 2147483647LL) {
            diagnostics.push_back(Diagnostic{"settings.resolution", "invalid-value"});
            markHandled("settings.resolution");
        } else {
            preset.settings.resolution = static_cast<int>(resolutionValue->integer);
        }
    }

    const TomlValue *alternatingValue = nullptr;
    requireSetting("alternating_existence", TomlKind::Boolean, alternatingValue);
    if (alternatingValue)
        preset.settings.alternatingExistence = alternatingValue->boolean;

    const TomlValue *visibleValue = nullptr;
    requireSetting("visible_phase_duration", TomlKind::Float, visibleValue);
    if (visibleValue)
        preset.settings.visiblePhaseDuration = visibleValue->real;

    const TomlValue *imperceptibleValue = nullptr;
    requireSetting("imperceptible_phase_duration", TomlKind::Float,
                   imperceptibleValue);
    if (imperceptibleValue)
        preset.settings.imperceptiblePhaseDuration = imperceptibleValue->real;

    const TomlValue *handlingValue = nullptr;
    requireSetting("frame_handling", TomlKind::String, handlingValue);
    if (handlingValue) {
        if (handlingValue->text == "drop")
            preset.settings.frameHandling = FrameHandling::Drop;
        else if (handlingValue->text == "slowdown")
            preset.settings.frameHandling = FrameHandling::Slowdown;
        else {
            diagnostics.push_back(
                Diagnostic{"settings.frame_handling", "invalid-value"});
            markHandled("settings.frame_handling");
        }
    }

    const TomlValue *complementaryValue = nullptr;
    requireSetting("complementary_display", TomlKind::Boolean, complementaryValue);
    if (complementaryValue)
        preset.settings.complementaryDisplay = complementaryValue->boolean;

    for (const Diagnostic &diagnostic : validatePresetRevision(preset)) {
        if (handled.find(diagnostic.field) == handled.end())
            diagnostics.push_back(diagnostic);
    }

    if (!diagnostics.empty()) {
        result.preset = PresetRevision{};
        result.diagnostics = std::move(diagnostics);
        return result;
    }
    result.preset = std::move(preset);
    return result;
}

std::string encodeTomlPreset(const PresetRevision &preset)
{
    if (!validatePresetRevision(preset).empty())
        return std::string();

    std::string out;
    out += "format_version = ";
    out += std::to_string(preset.formatVersion);
    out += "\n";
    out += "catalogue_version = \"";
    out += preset.catalogueVersion; // version string is validated ASCII
    out += "\"\n";
    out += "preset_id = ";
    out += escapeBasicString(preset.presetId);
    out += "\n";
    out += "revision = ";
    out += std::to_string(preset.revision);
    out += "\n";
    out += "name = ";
    out += escapeBasicString(preset.name);
    out += "\n\n[settings]\n";

    std::string real;
    formatPresetReal(preset.settings.av, real);
    out += "av = ";
    out += real;
    out += "\n";
    out += "resolution = ";
    out += std::to_string(preset.settings.resolution);
    out += "\n";
    out += "alternating_existence = ";
    out += preset.settings.alternatingExistence ? "true" : "false";
    out += "\n";
    formatPresetReal(preset.settings.visiblePhaseDuration, real);
    out += "visible_phase_duration = ";
    out += real;
    out += "\n";
    formatPresetReal(preset.settings.imperceptiblePhaseDuration, real);
    out += "imperceptible_phase_duration = ";
    out += real;
    out += "\n";
    out += "frame_handling = ";
    out += preset.settings.frameHandling == FrameHandling::Drop ? "\"drop\""
                                                                 : "\"slowdown\"";
    out += "\n";
    out += "complementary_display = ";
    out += preset.settings.complementaryDisplay ? "true" : "false";
    out += "\n";
    return out;
}

} // namespace detail

PresetDocumentResult decodePresetToml(std::string_view bytes)
{
    return detail::decodeTomlPreset(bytes);
}

std::string exportPresetToml(const PresetRevision &preset)
{
    return detail::encodeTomlPreset(preset);
}

} // namespace chaos::tools
