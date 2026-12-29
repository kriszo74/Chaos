// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/startup.h"

#include <array>
#include <cstddef>
#include <limits>
#include <string>
#include <utility>

namespace chaos::simulation {
namespace {

enum KeyIndex {
    FrameHandlingKey = 0,
    PreviewCountKey,
    ResolutionKey,
    AlternatingExistenceKey,
    VisiblePhaseDurationKey,
    ImperceptiblePhaseDurationKey,
    ComplementaryDisplayKey,
    KeyCount,
};

constexpr std::array<const char *, KeyCount> keyNames{
    "frame_handling",
    "preview_count",
    "resolution",
    "alternating_existence",
    "visible_phase_duration",
    "imperceptible_phase_duration",
    "complementary_display",
};

struct RawValues
{
    std::array<std::string, KeyCount> first;
    std::array<int, KeyCount> occurrences{};

    void add(KeyIndex key, std::string value)
    {
        if (occurrences[key] == 0)
            first[key] = std::move(value);
        ++occurrences[key];
    }
};

std::string_view trim(std::string_view text)
{
    const auto isAsciiSpace = [](char c) {
        return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
    };
    while (!text.empty() && isAsciiSpace(text.front()))
        text.remove_prefix(1);
    while (!text.empty() && isAsciiSpace(text.back()))
        text.remove_suffix(1);
    return text;
}

int keyIndexFor(std::string_view key)
{
    if (key.size() >= 2 &&
        ((key.front() == '"' && key.back() == '"') ||
         (key.front() == '\'' && key.back() == '\''))) {
        key.remove_prefix(1);
        key.remove_suffix(1);
    }
    for (int i = 0; i < KeyCount; ++i) {
        if (key == keyNames[static_cast<std::size_t>(i)])
            return i;
    }
    return -1;
}

void collectRawValues(std::string_view bytes, RawValues &raw)
{
    while (!bytes.empty()) {
        const std::size_t lineEnd = bytes.find_first_of("\r\n");
        std::string_view line =
            lineEnd == std::string_view::npos ? bytes : bytes.substr(0, lineEnd);
        if (lineEnd == std::string_view::npos) {
            bytes = std::string_view{};
        } else if (bytes[lineEnd] == '\r' && lineEnd + 1 < bytes.size() &&
                   bytes[lineEnd + 1] == '\n') {
            bytes.remove_prefix(lineEnd + 2);
        } else {
            bytes.remove_prefix(lineEnd + 1);
        }

        const std::size_t comment = line.find('#');
        if (comment != std::string_view::npos)
            line = line.substr(0, comment);
        line = trim(line);
        if (line.empty())
            continue;

        const std::size_t equals = line.find('=');
        if (equals == std::string_view::npos || line.find('=', equals + 1) != std::string_view::npos)
            continue;

        const int index = keyIndexFor(trim(line.substr(0, equals)));
        if (index < 0)
            continue;
        raw.add(static_cast<KeyIndex>(index),
                std::string(trim(line.substr(equals + 1))));
    }
}

bool parseStrictInt(std::string_view text, int &value)
{
    if (text.empty())
        return false;
    bool negative = false;
    if (text.front() == '+' || text.front() == '-') {
        negative = text.front() == '-';
        text.remove_prefix(1);
    }
    if (text.empty())
        return false;

    if (text.front() == '0') {
        if (text.size() != 1)
            return false;
    } else if (text.front() >= '1' && text.front() <= '9') {
        for (char c : text) {
            if (c < '0' || c > '9')
                return false;
        }
    } else {
        return false;
    }

    long long result = 0;
    const long long limit = negative ? -(static_cast<long long>(std::numeric_limits<int>::min()))
                                     : static_cast<long long>(std::numeric_limits<int>::max());
    for (char c : text) {
        const int digit = c - '0';
        if (result > (limit - digit) / 10)
            return false;
        result = result * 10 + digit;
    }
    value = negative ? static_cast<int>(-result) : static_cast<int>(result);
    return true;
}

// Locale-independent decimal parser: accepts the numeric grammar with optional
// sign, decimal point and exponent, and checks the exact decimal value equals 1
// without relying on the process locale used by strtod.
bool isOneDuration(std::string_view text)
{
    if (text.empty())
        return false;
    std::size_t i = 0;
    if (text[i] == '+' || text[i] == '-') {
        if (text[i] == '-')
            return false;
        ++i;
    }

    std::size_t digits = 0;
    bool seenNonZero = false;
    bool onlyOneNonZeroDigit = false;
    std::size_t zerosAfterOne = 0;
    const auto consumeDigit = [&](char c) {
        ++digits;
        if (!seenNonZero) {
            if (c != '0') {
                seenNonZero = true;
                onlyOneNonZeroDigit = c == '1';
            }
        } else if (onlyOneNonZeroDigit) {
            if (c == '0')
                ++zerosAfterOne;
            else
                onlyOneNonZeroDigit = false;
        }
    };

    while (i < text.size() && text[i] >= '0' && text[i] <= '9')
        consumeDigit(text[i++]);
    std::size_t fractionalDigits = 0;
    if (i < text.size() && text[i] == '.') {
        ++i;
        while (i < text.size() && text[i] >= '0' && text[i] <= '9') {
            consumeDigit(text[i++]);
            ++fractionalDigits;
        }
    }
    if (digits == 0)
        return false;

    long long exponent = 0;
    if (i < text.size() && (text[i] == 'e' || text[i] == 'E')) {
        ++i;
        bool negativeExponent = false;
        if (i < text.size() && (text[i] == '+' || text[i] == '-')) {
            negativeExponent = text[i] == '-';
            ++i;
        }
        std::size_t exponentDigits = 0;
        long long value = 0;
        while (i < text.size() && text[i] >= '0' && text[i] <= '9') {
            ++exponentDigits;
            if (value < 1'000'000'000LL)
                value = value * 10 + (text[i] - '0');
            ++i;
        }
        if (exponentDigits == 0)
            return false;
        exponent = negativeExponent ? -value : value;
    }
    if (i != text.size())
        return false;
    if (!seenNonZero || !onlyOneNonZeroDigit)
        return false;

    const long long trailingZeros = static_cast<long long>(zerosAfterOne);
    const long long fraction = static_cast<long long>(fractionalDigits);
    return trailingZeros - fraction + exponent == 0;
}

bool isQuotedString(std::string_view text, std::string_view expected)
{
    if (text.size() < 2)
        return false;
    const char quote = text.front();
    if ((quote != '"' && quote != '\'') || text.back() != quote)
        return false;
    return text.substr(1, text.size() - 2) == expected;
}

bool parseBoolean(std::string_view text, bool &value)
{
    if (text == "true") {
        value = true;
        return true;
    }
    if (text == "false") {
        value = false;
        return true;
    }
    return false;
}

void addDiagnostic(StartupParseResult &result, int key, const char *code)
{
    result.diagnostics.push_back({keyNames[static_cast<std::size_t>(key)], code});
}

bool hasUniqueValue(const RawValues &raw, int key)
{
    return raw.occurrences[key] == 1;
}

} // namespace

StartupParseResult parseStartup(std::string_view bytes, bool readFailed)
{
    StartupParseResult result;
    if (readFailed) {
        result.diagnostics.push_back({"startup", "read-error"});
        return result;
    }

    RawValues raw;
    collectRawValues(bytes, raw);

    // frame_handling: quoted "drop" or "slowdown".
    if (raw.occurrences[FrameHandlingKey] > 1) {
        addDiagnostic(result, FrameHandlingKey, "duplicate-key");
    } else if (hasUniqueValue(raw, FrameHandlingKey)) {
        const std::string_view value = raw.first[FrameHandlingKey];
        if (isQuotedString(value, "drop"))
            result.settings.frameHandling = FrameHandling::Drop;
        else if (isQuotedString(value, "slowdown"))
            result.settings.frameHandling = FrameHandling::Slowdown;
        else
            addDiagnostic(result, FrameHandlingKey, "invalid-value");
    }

    // preview_count: integer 3..5.
    if (raw.occurrences[PreviewCountKey] > 1) {
        addDiagnostic(result, PreviewCountKey, "duplicate-key");
    } else if (hasUniqueValue(raw, PreviewCountKey)) {
        int count = 4;
        if (parseStrictInt(raw.first[PreviewCountKey], count) && count >= 3 && count <= 5)
            result.settings.display.previewCount = count;
        else
            addDiagnostic(result, PreviewCountKey, "invalid-value");
    }

    // resolution: integer 2, 5 or 10; fallback is baseline 1.
    if (raw.occurrences[ResolutionKey] > 1) {
        addDiagnostic(result, ResolutionKey, "duplicate-key");
    } else if (hasUniqueValue(raw, ResolutionKey)) {
        int resolution = 1;
        if (parseStrictInt(raw.first[ResolutionKey], resolution) &&
            (resolution == 2 || resolution == 5 || resolution == 10))
            result.settings.simulation.resolution = resolution;
        else
            addDiagnostic(result, ResolutionKey, "invalid-value");
    }

    // Three-key alternation group: all present, unique and valid; alternating
    // enables only when the boolean is true and both durations equal 1.
    bool alternationComplete = true;
    bool alternatingValue = false;
    if (raw.occurrences[AlternatingExistenceKey] == 0) {
        alternationComplete = false;
        addDiagnostic(result, AlternatingExistenceKey, "incomplete-group");
    } else if (raw.occurrences[AlternatingExistenceKey] > 1) {
        alternationComplete = false;
        addDiagnostic(result, AlternatingExistenceKey, "duplicate-key");
    } else if (!parseBoolean(raw.first[AlternatingExistenceKey], alternatingValue)) {
        alternationComplete = false;
        addDiagnostic(result, AlternatingExistenceKey, "invalid-value");
    }

    bool durationsValid = true;
    for (int key : {VisiblePhaseDurationKey, ImperceptiblePhaseDurationKey}) {
        if (raw.occurrences[key] == 0) {
            alternationComplete = false;
            durationsValid = false;
            addDiagnostic(result, key, "incomplete-group");
        } else if (raw.occurrences[key] > 1) {
            alternationComplete = false;
            durationsValid = false;
            addDiagnostic(result, key, "duplicate-key");
        } else if (!isOneDuration(raw.first[key])) {
            alternationComplete = false;
            durationsValid = false;
            addDiagnostic(result, key, "invalid-value");
        }
    }

    result.settings.simulation.alternatingExistence =
        alternationComplete && durationsValid && alternatingValue;

    // complementary_display: independent boolean, exact bare true/false.
    if (raw.occurrences[ComplementaryDisplayKey] > 1) {
        addDiagnostic(result, ComplementaryDisplayKey, "duplicate-key");
    } else if (hasUniqueValue(raw, ComplementaryDisplayKey)) {
        bool enabled = false;
        if (parseBoolean(raw.first[ComplementaryDisplayKey], enabled))
            result.settings.display.complementaryDisplay = enabled;
        else
            addDiagnostic(result, ComplementaryDisplayKey, "invalid-value");
    }

    return result;
}

} // namespace chaos::simulation
