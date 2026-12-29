// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/parameters.h"
#include "chaos/simulation/startup.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace {

using chaos::simulation::BooleanDomain;
using chaos::simulation::FiniteIntegerSet;
using chaos::simulation::FiniteRealSet;
using chaos::simulation::FiniteStringSet;
using chaos::simulation::FrameHandling;
using chaos::simulation::ParameterDefinition;
using chaos::simulation::ParameterType;
using chaos::simulation::parseStartup;
using chaos::simulation::StartupDiagnostic;
using chaos::simulation::StartupParseResult;
using chaos::simulation::StartupSettings;

int failures = 0;

void expect(bool condition, const char *expression, int line)
{
    if (condition)
        return;
    ++failures;
    std::cerr << "startup-test.cpp:" << line << ": check failed: " << expression << '\n';
}

#define EXPECT(condition) expect((condition), #condition, __LINE__)

struct Expected
{
    FrameHandling frameHandling = FrameHandling::Drop;
    int previewCount = 4;
    int resolution = 1;
    bool alternating = false;
    bool complementaryDisplay = false;
};

bool operator==(const StartupSettings &settings, const Expected &expected)
{
    return settings.frameHandling == expected.frameHandling &&
           settings.display.previewCount == expected.previewCount &&
           settings.simulation.resolution == expected.resolution &&
           settings.simulation.alternatingExistence == expected.alternating &&
           settings.display.complementaryDisplay == expected.complementaryDisplay;
}

const char *handlingName(FrameHandling handling)
{
    return handling == FrameHandling::Drop ? "Drop" : "Slowdown";
}

void checkSettings(const StartupParseResult &result, const Expected &expected, const char *context)
{
    if (!(result.settings == expected)) {
        std::cerr << context << ": handling=" << handlingName(result.settings.frameHandling)
                  << " p=" << result.settings.display.previewCount
                  << " N=" << result.settings.simulation.resolution
                  << " alt=" << result.settings.simulation.alternatingExistence
                  << " comp=" << result.settings.display.complementaryDisplay
                  << " expected handling=" << handlingName(expected.frameHandling)
                  << " p=" << expected.previewCount << " N=" << expected.resolution
                  << " alt=" << expected.alternating
                  << " comp=" << expected.complementaryDisplay << '\n';
    }
    EXPECT(result.settings == expected);
}

bool hasDiagnostic(const StartupParseResult &result, std::string_view field, std::string_view code)
{
    for (const StartupDiagnostic &diagnostic : result.diagnostics) {
        if (diagnostic.field == field && diagnostic.code == code)
            return true;
    }
    return false;
}

bool hasCode(const StartupParseResult &result, std::string_view code)
{
    for (const StartupDiagnostic &diagnostic : result.diagnostics) {
        if (diagnostic.code == code)
            return true;
    }
    return false;
}

bool hasFieldDiagnostic(const StartupParseResult &result, std::string_view field)
{
    for (const StartupDiagnostic &diagnostic : result.diagnostics) {
        if (diagnostic.field == field)
            return true;
    }
    return false;
}

std::string_view completeValidAlternation()
{
    return "alternating_existence = true\n"
           "visible_phase_duration = 1\n"
           "imperceptible_phase_duration = 1\n";
}

void checkDiagnosticCount(const StartupParseResult &result, std::size_t count, const char *context)
{
    if (result.diagnostics.size() != count) {
        std::cerr << context << ": diagnostic count=" << result.diagnostics.size()
                  << " expected=" << count << '\n';
        for (const auto &diagnostic : result.diagnostics)
            std::cerr << "  " << diagnostic.field << ":" << diagnostic.code << '\n';
    }
    EXPECT(result.diagnostics.size() == count);
}

const ParameterDefinition *findDefinition(const std::vector<ParameterDefinition> &definitions,
                                          std::string_view key)
{
    for (const ParameterDefinition &definition : definitions) {
        if (std::string_view(definition.key) == key)
            return &definition;
    }
    return nullptr;
}

std::string durationBytes(std::string_view field, std::string_view value)
{
    const std::string other = field == "visible_phase_duration"
                                  ? "imperceptible_phase_duration"
                                  : "visible_phase_duration";
    return "alternating_existence = true\n" + std::string(field) + " = " +
           std::string(value) + "\n" + other + " = 1\n";
}

void checkParameterDefinitions(std::string_view shipped)
{
    const std::vector<ParameterDefinition> definitions =
        chaos::simulation::parameterDefinitions();
    EXPECT(definitions.size() == 7);
    EXPECT(findDefinition(definitions, "preview_count") == nullptr);

    const StartupParseResult shippedResult = parseStartup(shipped);
    const StartupParseResult fallbackResult = parseStartup("");

    {
        const ParameterDefinition *definition = findDefinition(definitions, "resolution");
        EXPECT(definition != nullptr);
        if (definition) {
            EXPECT(definition->type == ParameterType::Integer);
            const FiniteIntegerSet *domain =
                std::get_if<FiniteIntegerSet>(&definition->domain);
            const int *shippedValue = std::get_if<int>(&definition->shippedValue);
            const int *fallbackValue = std::get_if<int>(&definition->fallbackValue);
            EXPECT(domain != nullptr);
            EXPECT(shippedValue != nullptr);
            EXPECT(fallbackValue != nullptr);
            if (domain && shippedValue && fallbackValue) {
                EXPECT(domain->values == std::vector<int>({2, 5, 10}));
                EXPECT(*shippedValue == 2);
                EXPECT(*fallbackValue == 1);
                EXPECT(shippedResult.settings.simulation.resolution == *shippedValue);
                EXPECT(fallbackResult.settings.simulation.resolution == *fallbackValue);
                const auto inDomain = [&](int value) {
                    return std::find(domain->values.begin(), domain->values.end(), value) !=
                           domain->values.end();
                };
                EXPECT(inDomain(*shippedValue));
                EXPECT(!inDomain(*fallbackValue));
                for (int level : domain->values) {
                    const StartupParseResult accepted = parseStartup(
                        "resolution = " + std::to_string(level) + "\n" +
                        std::string(completeValidAlternation()));
                    EXPECT(accepted.settings.simulation.resolution == level);
                    checkDiagnosticCount(accepted, 0, "D1 resolution accepted");
                }
                for (const char *text : {
                         "resolution = 0", "resolution = 1", "resolution = 3",
                         "resolution = 20", "resolution = \"2\"",
                     }) {
                    const StartupParseResult result = parseStartup(
                        std::string(text) + "\n" + std::string(completeValidAlternation()));
                    EXPECT(result.settings.simulation.resolution == *fallbackValue);
                    checkDiagnosticCount(result, 1, "D1 resolution fallback");
                    EXPECT(hasDiagnostic(result, "resolution", "invalid-value"));
                }
            }
        }
    }

    {
        const ParameterDefinition *definition = findDefinition(definitions, "frame_handling");
        EXPECT(definition != nullptr);
        if (definition) {
            EXPECT(definition->type == ParameterType::Choice);
            const FiniteStringSet *domain =
                std::get_if<FiniteStringSet>(&definition->domain);
            const std::string *shippedValue =
                std::get_if<std::string>(&definition->shippedValue);
            const std::string *fallbackValue =
                std::get_if<std::string>(&definition->fallbackValue);
            EXPECT(domain != nullptr);
            EXPECT(shippedValue != nullptr);
            EXPECT(fallbackValue != nullptr);
            if (domain && shippedValue && fallbackValue) {
                EXPECT(domain->values ==
                       std::vector<std::string>({std::string("drop"),
                                                 std::string("slowdown")}));
                EXPECT(*shippedValue == "drop");
                EXPECT(*fallbackValue == "drop");
                const auto handlingOf = [](const std::string &value) {
                    return value == "drop" ? FrameHandling::Drop : FrameHandling::Slowdown;
                };
                EXPECT(shippedResult.settings.frameHandling == handlingOf(*shippedValue));
                EXPECT(fallbackResult.settings.frameHandling == handlingOf(*fallbackValue));
                for (const std::string &choice : domain->values) {
                    const StartupParseResult accepted = parseStartup(
                        "frame_handling = \"" + choice + "\"\n" +
                        std::string(completeValidAlternation()));
                    EXPECT(accepted.settings.frameHandling == handlingOf(choice));
                    checkDiagnosticCount(accepted, 0, "D1 frame handling accepted");
                }
                const StartupParseResult invalid = parseStartup(
                    "frame_handling = \"unknown\"\n" +
                    std::string(completeValidAlternation()));
                EXPECT(invalid.settings.frameHandling == handlingOf(*fallbackValue));
                checkDiagnosticCount(invalid, 1, "D1 frame handling fallback");
                EXPECT(hasDiagnostic(invalid, "frame_handling", "invalid-value"));
            }
        }
    }

    {
        const ParameterDefinition *definition =
            findDefinition(definitions, "alternating_existence");
        EXPECT(definition != nullptr);
        if (definition) {
            EXPECT(definition->type == ParameterType::Boolean);
            EXPECT(std::holds_alternative<BooleanDomain>(definition->domain));
            const bool *shippedValue = std::get_if<bool>(&definition->shippedValue);
            const bool *fallbackValue = std::get_if<bool>(&definition->fallbackValue);
            EXPECT(shippedValue != nullptr);
            EXPECT(fallbackValue != nullptr);
            if (shippedValue && fallbackValue) {
                EXPECT(*shippedValue == true);
                EXPECT(*fallbackValue == false);
                EXPECT(shippedResult.settings.simulation.alternatingExistence ==
                       *shippedValue);
                EXPECT(fallbackResult.settings.simulation.alternatingExistence ==
                       *fallbackValue);
                const StartupParseResult enabled = parseStartup(
                    "alternating_existence = true\n"
                    "visible_phase_duration = 1\n"
                    "imperceptible_phase_duration = 1\n");
                EXPECT(enabled.settings.simulation.alternatingExistence == true);
                checkDiagnosticCount(enabled, 0, "D1 alternating enabled");
                const StartupParseResult disabled = parseStartup(
                    "alternating_existence = false\n"
                    "visible_phase_duration = 1\n"
                    "imperceptible_phase_duration = 1\n");
                EXPECT(disabled.settings.simulation.alternatingExistence == false);
                checkDiagnosticCount(disabled, 0, "D1 alternating disabled");
                const StartupParseResult invalid = parseStartup(
                    "alternating_existence = \"true\"\n"
                    "visible_phase_duration = 1\n"
                    "imperceptible_phase_duration = 1\n");
                EXPECT(invalid.settings.simulation.alternatingExistence == *fallbackValue);
                checkDiagnosticCount(invalid, 1, "D1 alternating fallback");
                EXPECT(hasDiagnostic(invalid, "alternating_existence", "invalid-value"));
            }
        }
    }

    {
        const ParameterDefinition *definition =
            findDefinition(definitions, "complementary_display");
        EXPECT(definition != nullptr);
        if (definition) {
            EXPECT(definition->type == ParameterType::Boolean);
            EXPECT(std::holds_alternative<BooleanDomain>(definition->domain));
            const bool *shippedValue = std::get_if<bool>(&definition->shippedValue);
            const bool *fallbackValue = std::get_if<bool>(&definition->fallbackValue);
            EXPECT(shippedValue != nullptr);
            EXPECT(fallbackValue != nullptr);
            if (shippedValue && fallbackValue) {
                EXPECT(*shippedValue == false);
                EXPECT(*fallbackValue == false);
                EXPECT(shippedResult.settings.display.complementaryDisplay ==
                       *shippedValue);
                EXPECT(fallbackResult.settings.display.complementaryDisplay ==
                       *fallbackValue);
                const StartupParseResult enabled = parseStartup(
                    "complementary_display = true\n" +
                    std::string(completeValidAlternation()));
                EXPECT(enabled.settings.display.complementaryDisplay == true);
                checkDiagnosticCount(enabled, 0, "D1 complementary enabled");
                const StartupParseResult disabled = parseStartup(
                    "complementary_display = false\n" +
                    std::string(completeValidAlternation()));
                EXPECT(disabled.settings.display.complementaryDisplay == false);
                checkDiagnosticCount(disabled, 0, "D1 complementary disabled");
                const StartupParseResult invalid = parseStartup(
                    "complementary_display = yes\n" +
                    std::string(completeValidAlternation()));
                EXPECT(invalid.settings.display.complementaryDisplay == *fallbackValue);
                checkDiagnosticCount(invalid, 1, "D1 complementary fallback");
                EXPECT(hasDiagnostic(invalid, "complementary_display", "invalid-value"));
                const StartupParseResult independent = parseStartup(
                    "alternating_existence = true\n"
                    "complementary_display = true\n");
                EXPECT(independent.settings.simulation.alternatingExistence == false);
                EXPECT(independent.settings.display.complementaryDisplay == true);
                checkDiagnosticCount(independent, 2, "D1 complementary independent");
            }
        }
    }

    for (const char *key : {"visible_phase_duration", "imperceptible_phase_duration"}) {
        const ParameterDefinition *definition = findDefinition(definitions, key);
        EXPECT(definition != nullptr);
        if (!definition)
            continue;
        EXPECT(definition->type == ParameterType::Real);
        const FiniteRealSet *domain = std::get_if<FiniteRealSet>(&definition->domain);
        const double *shippedValue = std::get_if<double>(&definition->shippedValue);
        const double *fallbackValue = std::get_if<double>(&definition->fallbackValue);
        EXPECT(domain != nullptr);
        EXPECT(shippedValue != nullptr);
        EXPECT(fallbackValue != nullptr);
        if (!domain || !shippedValue || !fallbackValue)
            continue;
        EXPECT(domain->values == std::vector<double>({1.0}));
        EXPECT(*shippedValue == 1.0);
        EXPECT(*fallbackValue == 1.0);
        EXPECT(shippedResult.settings.simulation.alternatingExistence == true);
        for (const char *valid : {"1", "1.0", "01", "1e0"}) {
            const StartupParseResult accepted = parseStartup(durationBytes(key, valid));
            EXPECT(accepted.settings.simulation.alternatingExistence == true);
            checkDiagnosticCount(accepted, 0, "D1 duration accepted");
        }
        for (const char *invalid : {"0", "2", "0.5", "\"1\""}) {
            const StartupParseResult result = parseStartup(durationBytes(key, invalid));
            EXPECT(result.settings.simulation.alternatingExistence ==
                   fallbackResult.settings.simulation.alternatingExistence);
            EXPECT(result.settings.simulation.alternatingExistence == false);
            checkDiagnosticCount(result, 1, "D1 duration disables alternation");
            EXPECT(hasDiagnostic(result, key, "invalid-value"));
        }
        const std::string missing =
            std::string(key) == "visible_phase_duration"
                ? "alternating_existence = true\nimperceptible_phase_duration = 1\n"
                : "alternating_existence = true\nvisible_phase_duration = 1\n";
        const StartupParseResult missingResult = parseStartup(missing);
        EXPECT(missingResult.settings.simulation.alternatingExistence == false);
        checkDiagnosticCount(missingResult, 1, "D1 missing duration disables alternation");
        EXPECT(hasDiagnostic(missingResult, key, "incomplete-group"));
    }
}

} // namespace

int main()
{
    // The shipped src/config.toml bytes, embedded so the decoder suite reads no
    // ambient files and works from any working directory.
    const std::string_view shipped =
        "# Created by GPT-6.3 Astra.\n"
        "# Read once at startup. Choose \"drop\" to keep real time, skipping late frames,\n"
        "# or \"slowdown\" to display every frame even when rendering takes longer.\n"
        "# Missing or invalid settings default to \"drop\".\n"
        "frame_handling = \"drop\"\n"
        "# Number of miniature preview circles (3–5; default 4).\n"
        "preview_count = 4\n"
        "# Global resolution level: number of impulse spheres emitted per simulation time\n"
        "# unit (offered levels 2, 5 or 10; missing/invalid defaults to baseline 1).\n"
        "resolution = 2\n"
        "# Alternating existence uses fixed 1/1 visible and imperceptible phase durations.\n"
        "# Missing/invalid enabled or non-1 durations disable alternating existence.\n"
        "alternating_existence = true\n"
        "visible_phase_duration = 1\n"
        "imperceptible_phase_duration = 1\n"
        "# Complementary manifestation display: paired-color complementary impulse\n"
        "# spheres beside visible impulses (only when alternating existence is enabled).\n"
        "# Missing/invalid or duplicate values disable complementary display.\n"
        "complementary_display = false\n";

    {
        const StartupParseResult result = chaos::simulation::parseStartup(shipped);
        checkSettings(result, Expected{FrameHandling::Drop, 4, 2, true, false}, "shipped");
        checkDiagnosticCount(result, 0, "shipped");
    }

    // Valid forms: whitespace, comments, quoted keys, unknown keys, malformed
    // lines without exactly one '=' and non-default values.
    {
        const std::string_view bytes =
            "# comment line\n"
            "  frame_handling = \"slowdown\"   # trailing comment\n"
            "\"preview_count\" = 5\n"
            "'resolution' = 10\n"
            "alternating_existence = true # on\n"
            "\"visible_phase_duration\" = 1\n"
            "'imperceptible_phase_duration' = 1\n"
            "complementary_display = true\n"
            "unknown_key = 42\n"
            "malformed line without equals\n"
            "another = a = b\n"
            "broken_key = value = extra\n";
        const StartupParseResult result = chaos::simulation::parseStartup(bytes);
        checkSettings(result, Expected{FrameHandling::Slowdown, 5, 10, true, true},
                      "valid forms");
        checkDiagnosticCount(result, 0, "valid forms");
    }
    {
        const StartupParseResult result = chaos::simulation::parseStartup(
            "frame_handling = 'slowdown'\n"
            "preview_count = +3\n"
            "resolution = 5\n"
            "alternating_existence = true\n"
            "visible_phase_duration = 01\n"
            "imperceptible_phase_duration = 1.0\n"
            "complementary_display = true\n");
        checkSettings(result, Expected{FrameHandling::Slowdown, 3, 5, true, true},
                      "single quotes and signed integer");
        checkDiagnosticCount(result, 0, "single quotes and signed integer");
    }

    // Per-key validation and independent fallbacks.
    {
        const char *invalidResolutions[] = {
            "resolution = 1", "resolution = 0", "resolution = 3", "resolution = 20",
            "resolution = -2", "resolution = 2.0", "resolution = 02", "resolution = \"2\"",
            "resolution = 2x", "resolution = 999999999999999999999",
            "resolution = 2\nresolution = 5",
        };
        for (const char *text : invalidResolutions) {
            const std::string bytes = std::string(text) +
                                      "\npreview_count = 5\n"
                                      "frame_handling = \"slowdown\"\n" +
                                      std::string(completeValidAlternation()) +
                                      "complementary_display = true\n";
            const StartupParseResult result = chaos::simulation::parseStartup(bytes);
            checkSettings(result, Expected{FrameHandling::Slowdown, 5, 1, true, true}, text);
            checkDiagnosticCount(result, 1, text);
            if (std::string_view(text).find('\n') != std::string_view::npos) {
                EXPECT(hasDiagnostic(result, "resolution", "duplicate-key"));
                EXPECT(!hasDiagnostic(result, "resolution", "invalid-value"));
            } else {
                EXPECT(hasDiagnostic(result, "resolution", "invalid-value"));
                EXPECT(!hasDiagnostic(result, "resolution", "duplicate-key"));
            }
        }
    }
    {
        const char *invalidPreviews[] = {
            "preview_count = 2", "preview_count = 6", "preview_count = 3.0",
            "preview_count = 03", "preview_count = \"3\"", "preview_count = 03x",
            "preview_count = -3", "preview_count = 3 extra",
            "preview_count = 3\npreview_count = 4",
        };
        for (const char *text : invalidPreviews) {
            const std::string bytes = std::string(text) +
                                      "\nresolution = 10\n"
                                      "frame_handling = \"slowdown\"\n" +
                                      std::string(completeValidAlternation()) +
                                      "complementary_display = true\n";
            const StartupParseResult result = chaos::simulation::parseStartup(bytes);
            checkSettings(result, Expected{FrameHandling::Slowdown, 4, 10, true, true}, text);
            checkDiagnosticCount(result, 1, text);
            if (std::string_view(text).find('\n') != std::string_view::npos) {
                EXPECT(hasDiagnostic(result, "preview_count", "duplicate-key"));
                EXPECT(!hasDiagnostic(result, "preview_count", "invalid-value"));
            } else {
                EXPECT(hasDiagnostic(result, "preview_count", "invalid-value"));
                EXPECT(!hasDiagnostic(result, "preview_count", "duplicate-key"));
            }
        }
        const char *previewTexts[] = {
            "preview_count = 3", "preview_count = 4", "preview_count = 5",
        };
        const int previewValues[] = {3, 4, 5};
        for (std::size_t i = 0; i < 3; ++i) {
            const StartupParseResult result = chaos::simulation::parseStartup(
                std::string(previewTexts[i]) + "\n" + std::string(completeValidAlternation()));
            checkSettings(result, Expected{FrameHandling::Drop,
                                           previewValues[i], 1, true, false},
                          "valid preview count");
            checkDiagnosticCount(result, 0, "valid preview count");
        }
    }
    {
        const StartupParseResult missing = chaos::simulation::parseStartup(
            "preview_count = 4\nresolution = 2\n" + std::string(completeValidAlternation()));
        checkSettings(missing, Expected{FrameHandling::Drop, 4, 2, true, false},
                      "missing frame handling and complementary");
        checkDiagnosticCount(missing, 0, "missing independent keys produce no diagnostic");

        const char *invalidHandling[] = {
            "frame_handling = \"unknown\"", "frame_handling = slowdown",
            "frame_handling = \"slowdown\" trailing", "frame_handling = \"drop\" trailing",
        };
        for (const char *text : invalidHandling) {
            const StartupParseResult result = chaos::simulation::parseStartup(
                std::string(text) + "\nresolution = 5\npreview_count = 3\n" +
                std::string(completeValidAlternation()));
            checkSettings(result, Expected{FrameHandling::Drop, 3, 5, true, false}, text);
            checkDiagnosticCount(result, 1, text);
            EXPECT(hasDiagnostic(result, "frame_handling", "invalid-value"));
            EXPECT(!hasDiagnostic(result, "frame_handling", "duplicate-key"));
        }
        const char *duplicateHandling[] = {
            "frame_handling = \"slowdown\"\nframe_handling = \"slowdown\"",
            "frame_handling = \"drop\"\nframe_handling = \"slowdown\"",
        };
        for (const char *text : duplicateHandling) {
            const StartupParseResult result = chaos::simulation::parseStartup(
                std::string(text) + "\nresolution = 5\npreview_count = 3\n" +
                std::string(completeValidAlternation()));
            checkSettings(result, Expected{FrameHandling::Drop, 3, 5, true, false}, text);
            checkDiagnosticCount(result, 1, text);
            EXPECT(hasDiagnostic(result, "frame_handling", "duplicate-key"));
            EXPECT(!hasDiagnostic(result, "frame_handling", "invalid-value"));
        }
    }

    // Strict integer boundaries and overflow branches.
    {
        const std::string minValue = std::to_string(std::numeric_limits<int>::min());
        const std::string maxValue = std::to_string(std::numeric_limits<int>::max());
        const std::string belowMin =
            std::to_string(static_cast<long long>(std::numeric_limits<int>::min()) - 1);
        const std::string aboveMax =
            std::to_string(static_cast<long long>(std::numeric_limits<int>::max()) + 1);
        const std::string values[] = {minValue, belowMin, maxValue, aboveMax, "+0", "-0"};
        for (const char *key : {"preview_count", "resolution"}) {
            for (const std::string &value : values) {
                const std::string bytes = std::string(key) + " = " + value + "\n" +
                                          std::string(completeValidAlternation());
                const StartupParseResult result = chaos::simulation::parseStartup(bytes);
                checkSettings(result, Expected{FrameHandling::Drop, 4, 1, true, false}, bytes.c_str());
                checkDiagnosticCount(result, 1, bytes.c_str());
                EXPECT(hasDiagnostic(result, key, "invalid-value"));
            }
        }
    }

    // Alternation group: all three must be present, unique and valid.
    {
        const char *validDurations[] = {
            "1", "1.0", "01", "1e0", "1E0", "1e+0", "+1", "1.00", "1.", "1.e0",
            ".1e1", "0.1e1", "10e-1", "1e-0",
        };
        for (const char *duration : validDurations) {
            const std::string bytes =
                "alternating_existence = true\n"
                "visible_phase_duration = " + std::string(duration) + "\n"
                "imperceptible_phase_duration = 1\n"
                "complementary_display = true\n";
            const StartupParseResult result = chaos::simulation::parseStartup(bytes);
            checkSettings(result, Expected{FrameHandling::Drop, 4, 1, true, true}, duration);
            checkDiagnosticCount(result, 0, duration);

            const std::string secondDuration =
                "alternating_existence = true\n"
                "visible_phase_duration = 1\n"
                "imperceptible_phase_duration = " + std::string(duration) + "\n";
            const StartupParseResult second =
                chaos::simulation::parseStartup(secondDuration);
            checkSettings(second, Expected{FrameHandling::Drop, 4, 1, true, false}, duration);
            checkDiagnosticCount(second, 0, duration);
        }

        // Explicit false is a valid boolean and keeps the group off without an
        // error, while complementary stays independent.
        {
            const StartupParseResult result = chaos::simulation::parseStartup(
                "alternating_existence = false\n"
                "visible_phase_duration = 1\n"
                "imperceptible_phase_duration = 1\n"
                "complementary_display = true\n");
            checkSettings(result, Expected{FrameHandling::Drop, 4, 1, false, true},
                          "alternating false");
            checkDiagnosticCount(result, 0, "alternating false");
        }

        const char *invalidDurations[] = {
            "0", "-1", "2", "0.5", "abc", "\"1\"", "nan", "inf", "1 extra",
            "1e", "1e+", "1e-", "1e2", "1e-2", "1ee0", "1e1.0", "1e0 extra",
            "1e999999999999999999999", "1e-999999999999999999999",
            "1e+999999999999999999999",
        };
        for (const char *duration : invalidDurations) {
            const std::string bytes =
                "alternating_existence = true\n"
                "visible_phase_duration = " + std::string(duration) + "\n"
                "imperceptible_phase_duration = 1\n"
                "complementary_display = true\n";
            const StartupParseResult result = chaos::simulation::parseStartup(bytes);
            checkSettings(result, Expected{FrameHandling::Drop, 4, 1, false, true}, duration);
            checkDiagnosticCount(result, 1, duration);
            EXPECT(hasDiagnostic(result, "visible_phase_duration", "invalid-value"));
            EXPECT(!hasDiagnostic(result, "visible_phase_duration", "duplicate-key"));

            const std::string secondBytes =
                "alternating_existence = true\n"
                "visible_phase_duration = 1\n"
                "imperceptible_phase_duration = " + std::string(duration) + "\n"
                "complementary_display = true\n";
            const StartupParseResult second = chaos::simulation::parseStartup(secondBytes);
            checkSettings(second, Expected{FrameHandling::Drop, 4, 1, false, true}, duration);
            checkDiagnosticCount(second, 1, duration);
            EXPECT(hasDiagnostic(second, "imperceptible_phase_duration", "invalid-value"));
            EXPECT(!hasDiagnostic(second, "imperceptible_phase_duration", "duplicate-key"));
        }

        const char *invalidAlternatingBool[] = {
            "alternating_existence = \"true\"",
            "alternating_existence = 'true'",
            "alternating_existence = True",
            "alternating_existence = 1",
            "alternating_existence = yes",
            "alternating_existence = true trailing",
        };
        for (const char *text : invalidAlternatingBool) {
            const StartupParseResult result = chaos::simulation::parseStartup(
                std::string(text) +
                "\nvisible_phase_duration = 1\n"
                "imperceptible_phase_duration = 1\n"
                "complementary_display = true\n");
            checkSettings(result, Expected{FrameHandling::Drop, 4, 1, false, true}, text);
            checkDiagnosticCount(result, 1, text);
            EXPECT(hasDiagnostic(result, "alternating_existence", "invalid-value"));
            EXPECT(!hasDiagnostic(result, "alternating_existence", "duplicate-key"));
        }

        // Missing or duplicate group keys disable only the group.
        const char *missingCases[] = {
            "visible_phase_duration = 1\nimperceptible_phase_duration = 1\n",
            "alternating_existence = true\nimperceptible_phase_duration = 1\n",
            "alternating_existence = true\nvisible_phase_duration = 1\n",
        };
        const char *missingFields[] = {
            "alternating_existence", "visible_phase_duration", "imperceptible_phase_duration",
        };
        for (std::size_t i = 0; i < 3; ++i) {
            const StartupParseResult result = chaos::simulation::parseStartup(
                std::string(missingCases[i]) + "complementary_display = true\n");
            checkSettings(result, Expected{FrameHandling::Drop, 4, 1, false, true},
                          missingFields[i]);
            checkDiagnosticCount(result, 1, missingFields[i]);
            EXPECT(hasDiagnostic(result, missingFields[i], "incomplete-group"));
            for (const char *other : missingFields) {
                if (std::string_view(other) != missingFields[i])
                    EXPECT(!hasFieldDiagnostic(result, other));
            }
        }

        const char *duplicateCases[] = {
            "alternating_existence = true\nalternating_existence = true\n"
            "visible_phase_duration = 1\nimperceptible_phase_duration = 1\n",
            "alternating_existence = true\nvisible_phase_duration = 1\n"
            "visible_phase_duration = 1\nimperceptible_phase_duration = 1\n",
            "alternating_existence = true\nvisible_phase_duration = 1\n"
            "imperceptible_phase_duration = 1\nimperceptible_phase_duration = 1\n",
        };
        for (std::size_t i = 0; i < 3; ++i) {
            const StartupParseResult result = chaos::simulation::parseStartup(
                std::string(duplicateCases[i]) + "complementary_display = true\n");
            checkSettings(result, Expected{FrameHandling::Drop, 4, 1, false, true},
                          duplicateCases[i]);
            checkDiagnosticCount(result, 1, duplicateCases[i]);
            EXPECT(hasDiagnostic(result, missingFields[i], "duplicate-key"));
            EXPECT(!hasDiagnostic(result, missingFields[i], "invalid-value"));
        }
    }

    // Per-key independence: invalid resolution plus valid preview; incomplete
    // alternation plus complementary true; invalid display keys untouched.
    {
        const StartupParseResult result = chaos::simulation::parseStartup(
            "resolution = 02\n"
            "preview_count = 5\n"
            "alternating_existence = true\n"
            "complementary_display = true\n");
        checkSettings(result, Expected{FrameHandling::Drop, 5, 1, false, true},
                      "resolution 02 with preview 5");
        checkDiagnosticCount(result, 3, "resolution 02 with preview 5");
        EXPECT(hasDiagnostic(result, "resolution", "invalid-value"));
        EXPECT(!hasFieldDiagnostic(result, "preview_count"));
        EXPECT(hasDiagnostic(result, "visible_phase_duration", "incomplete-group"));
        EXPECT(hasDiagnostic(result, "imperceptible_phase_duration", "incomplete-group"));
        EXPECT(!hasFieldDiagnostic(result, "complementary_display"));
    }
    {
        const StartupParseResult result = chaos::simulation::parseStartup(
            "resolution = 02\nresolution = 02\n");
        checkSettings(result, Expected{FrameHandling::Drop, 4, 1, false, false},
                      "duplicate invalid resolution");
        checkDiagnosticCount(result, 4, "duplicate invalid resolution");
        EXPECT(hasDiagnostic(result, "resolution", "duplicate-key"));
        EXPECT(!hasDiagnostic(result, "resolution", "invalid-value"));
    }

    // Complementary display is independent and accepts only bare booleans.
    {
        const char *invalidComplementary[] = {
            "complementary_display = True",
            "complementary_display = \"true\"",
            "complementary_display = 1",
            "complementary_display = yes",
            "complementary_display = true trailing",
            "complementary_display = true\ncomplementary_display = false",
        };
        for (const char *text : invalidComplementary) {
            const StartupParseResult result = chaos::simulation::parseStartup(
                std::string(text) + "\n" + std::string(completeValidAlternation()));
            checkSettings(result, Expected{FrameHandling::Drop, 4, 1, true, false}, text);
            checkDiagnosticCount(result, 1, text);
            if (std::string_view(text).find('\n') != std::string_view::npos) {
                EXPECT(hasDiagnostic(result, "complementary_display", "duplicate-key"));
                EXPECT(!hasDiagnostic(result, "complementary_display", "invalid-value"));
            } else {
                EXPECT(hasDiagnostic(result, "complementary_display", "invalid-value"));
                EXPECT(!hasDiagnostic(result, "complementary_display", "duplicate-key"));
            }
        }
        for (const char *text : {
                 "complementary_display = true\n",
                 "  complementary_display = true # on\n",
                 "\"complementary_display\" = true\n",
                 "'complementary_display' = true\n",
                 "complementary_display = false\n",
             }) {
            const StartupParseResult result = chaos::simulation::parseStartup(
                std::string(text) + std::string(completeValidAlternation()));
            const bool enabled = std::string_view(text).find("true") != std::string_view::npos;
            checkSettings(result, Expected{FrameHandling::Drop, 4, 1, true, enabled}, text);
            checkDiagnosticCount(result, 0, text);
        }
    }

    // Read failure discards valid or partial bytes and bypasses parsing.
    {
        const std::string_view bytes =
            "frame_handling = \"slowdown\"\n"
            "preview_count = 5\n"
            "resolution = 10\n"
            "alternating_existence = true\n"
            "visible_phase_duration = 1\n"
            "imperceptible_phase_duration = 1\n"
            "complementary_display = true\n"
            "resolution = 02\n";
        const StartupParseResult result = chaos::simulation::parseStartup(bytes, true);
        checkSettings(result, Expected{FrameHandling::Drop, 4, 1, false, false}, "read error");
        checkDiagnosticCount(result, 1, "read error");
        EXPECT(hasDiagnostic(result, "startup", "read-error"));
    }
    {
        const StartupParseResult result = chaos::simulation::parseStartup("resolution = 5", true);
        checkSettings(result, Expected{FrameHandling::Drop, 4, 1, false, false},
                      "read error partial bytes");
        checkDiagnosticCount(result, 1, "read error partial bytes");
        EXPECT(hasDiagnostic(result, "startup", "read-error"));
    }

    // Missing independent keys emit no diagnostic; an absent alternation group
    // reports incomplete-group for each missing group key.
    {
        const StartupParseResult result = chaos::simulation::parseStartup(
            std::string(completeValidAlternation()));
        checkSettings(result, Expected{FrameHandling::Drop, 4, 1, true, false},
                      "only alternation keys");
        checkDiagnosticCount(result, 0, "only alternation keys");
    }
    {
        const StartupParseResult result = chaos::simulation::parseStartup("");
        checkSettings(result, Expected{FrameHandling::Drop, 4, 1, false, false}, "empty");
        checkDiagnosticCount(result, 3, "empty");
        EXPECT(hasDiagnostic(result, "alternating_existence", "incomplete-group"));
        EXPECT(hasDiagnostic(result, "visible_phase_duration", "incomplete-group"));
        EXPECT(hasDiagnostic(result, "imperceptible_phase_duration", "incomplete-group"));
        EXPECT(!hasFieldDiagnostic(result, "frame_handling"));
        EXPECT(!hasFieldDiagnostic(result, "preview_count"));
        EXPECT(!hasFieldDiagnostic(result, "resolution"));
        EXPECT(!hasFieldDiagnostic(result, "complementary_display"));
    }

    // Line endings: CRLF, lone CR and a final line without a trailing newline.
    {
        const char *lineEndings[] = {"\r\n", "\r"};
        for (const char *ending : lineEndings) {
            const std::string bytes =
                std::string("resolution = 5 # level") + ending +
                "preview_count = 3" + ending +
                "frame_handling = \"slowdown\"" + ending +
                "alternating_existence = true" + ending +
                "visible_phase_duration = 1" + ending +
                "imperceptible_phase_duration = 1" + ending +
                "complementary_display = true" + ending;
            const StartupParseResult result = chaos::simulation::parseStartup(bytes);
            checkSettings(result, Expected{FrameHandling::Slowdown, 3, 5, true, true},
                          ending);
            checkDiagnosticCount(result, 0, ending);
        }
        const StartupParseResult finalWithoutNewline = chaos::simulation::parseStartup(
            "resolution = 5\n"
            "preview_count = 3\n"
            "frame_handling = \"slowdown\"\n"
            "alternating_existence = true\n"
            "visible_phase_duration = 1\n"
            "imperceptible_phase_duration = 1\n"
            "complementary_display = true");
        checkSettings(finalWithoutNewline,
                      Expected{FrameHandling::Slowdown, 3, 5, true, true},
                      "final line without newline");
        checkDiagnosticCount(finalWithoutNewline, 0, "final line without newline");
    }

    // Malformed lines and unknown keys never produce diagnostics, even when
    // embedded among valid settings.
    {
        const StartupParseResult result = chaos::simulation::parseStartup(
            "broken line without equals\n"
            "unknown = 7\n"
            "another = a = b\n"
            "resolution = 5\n"
            "frame_handling = \"slowdown\"\n"
            "preview_count = 3\n" +
            std::string(completeValidAlternation()) +
            "complementary_display = true\n");
        checkSettings(result, Expected{FrameHandling::Slowdown, 3, 5, true, true},
                      "malformed tolerance");
        checkDiagnosticCount(result, 0, "malformed tolerance");
        EXPECT(!hasCode(result, "invalid-value"));
        EXPECT(!hasCode(result, "duplicate-key"));
        EXPECT(!hasCode(result, "incomplete-group"));
    }

    checkParameterDefinitions(shipped);

    if (failures != 0) {
        std::cerr << failures << " startup check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "startup-test: all checks passed\n";
    return EXIT_SUCCESS;
}
