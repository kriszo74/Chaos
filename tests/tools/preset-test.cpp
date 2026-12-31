// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/tools/preset.h"

#include "../../src/tools/internal/sqlite_api.h"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <utility>
#include <variant>
#include <vector>

#ifndef CHAOS_TOOLS_SOURCE_DIR
#define CHAOS_TOOLS_SOURCE_DIR "."
#endif
#ifndef CHAOS_CXX_COMPILER
#define CHAOS_CXX_COMPILER "c++"
#endif

namespace {

namespace fs = std::filesystem;
using namespace chaos::tools;

int failures = 0;

void expect(bool condition, const std::string &message, int line)
{
    if (condition)
        return;
    ++failures;
    std::cerr << "preset-test.cpp:" << line << ": check failed: " << message << '\n';
}

void expectNear(double actual, double expected, double tolerance,
                const std::string &message, int line)
{
    if (std::isfinite(actual) && std::abs(actual - expected) <= tolerance)
        return;
    ++failures;
    std::cerr << "preset-test.cpp:" << line << ": " << message
              << " actual=" << actual << " expected=" << expected
              << " tolerance=" << tolerance << '\n';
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

bool hasDiagnostic(const std::vector<Diagnostic> &diagnostics,
                   const std::string &field, const std::string &code)
{
    return std::any_of(diagnostics.begin(), diagnostics.end(),
                       [&](const Diagnostic &diagnostic) {
                           return diagnostic.field == field && diagnostic.code == code;
                       });
}

void expectDiagnostic(const std::vector<Diagnostic> &diagnostics,
                      const std::string &field, const std::string &code, int line)
{
    if (hasDiagnostic(diagnostics, field, code))
        return;
    ++failures;
    std::cerr << "preset-test.cpp:" << line << ": missing diagnostic "
              << field << "/" << code << " (got " << diagnostics.size() << ")\n";
    for (const Diagnostic &diagnostic : diagnostics)
        std::cerr << "  " << diagnostic.field << ": " << diagnostic.code << '\n';
}

#define EXPECT_DIAGNOSTIC(diagnostics, field, code) \
    expectDiagnostic((diagnostics), (field), (code), __LINE__)

void expectNoDiagnostics(const std::vector<Diagnostic> &diagnostics, int line)
{
    if (diagnostics.empty())
        return;
    ++failures;
    std::cerr << "preset-test.cpp:" << line << ": expected no diagnostics, got "
              << diagnostics.size() << '\n';
    for (const Diagnostic &diagnostic : diagnostics)
        std::cerr << "  " << diagnostic.field << ": " << diagnostic.code << '\n';
}

#define EXPECT_NO_DIAGNOSTICS(diagnostics) expectNoDiagnostics((diagnostics), __LINE__)

struct TempDirectory
{
    fs::path path;

    TempDirectory()
    {
        char pattern[] = "/tmp/chaos-tools-preset-XXXXXX";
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

bool sameObservation(const Observation &left, const Observation &right)
{
    if (left.runId != right.runId || left.revision != right.revision ||
        left.phase != right.phase || left.frame != right.frame || left.av != right.av ||
        left.resolution != right.resolution || left.alternating != right.alternating ||
        left.sourcePhase != right.sourcePhase || left.sourceX != right.sourceX ||
        left.sourceRole != right.sourceRole || left.waves.size() != right.waves.size() ||
        left.shellRoles != right.shellRoles)
        return false;
    for (std::size_t index = 0; index < left.waves.size(); ++index) {
        const WaveObservation &a = left.waves[index];
        const WaveObservation &b = right.waves[index];
        if (a.emission != b.emission || a.centerX != b.centerX || a.radius != b.radius ||
            a.resolution != b.resolution || a.emissionTime != b.emissionTime)
            return false;
    }
    return true;
}

bool sameContinuous(const std::optional<ContinuousExpectation> &left,
                    const std::optional<ContinuousExpectation> &right)
{
    if (left.has_value() != right.has_value())
        return false;
    if (!left)
        return true;
    return left->value == right->value &&
           left->absoluteTolerance == right->absoluteTolerance;
}

bool sameExpectedWave(const ExpectedWave &left, const ExpectedWave &right)
{
    return left.emission == right.emission &&
           sameContinuous(left.centerX, right.centerX) &&
           sameContinuous(left.radius, right.radius) &&
           left.resolution == right.resolution &&
           sameContinuous(left.emissionTime, right.emissionTime);
}

bool sameExpectedObservation(const ExpectedObservation &left,
                             const ExpectedObservation &right)
{
    if (left.runId != right.runId || left.revision != right.revision ||
        left.phase != right.phase || left.frame != right.frame ||
        !sameContinuous(left.av, right.av) ||
        left.resolution != right.resolution ||
        left.alternating != right.alternating ||
        left.sourcePhase != right.sourcePhase ||
        !sameContinuous(left.sourceX, right.sourceX) ||
        left.waveCount != right.waveCount ||
        left.sourceRole != right.sourceRole ||
        left.shellRoles != right.shellRoles)
        return false;
    if (left.waves.has_value() != right.waves.has_value())
        return false;
    if (!left.waves)
        return true;
    if (left.waves->size() != right.waves->size())
        return false;
    for (std::size_t index = 0; index < left.waves->size(); ++index) {
        if (!sameExpectedWave((*left.waves)[index], (*right.waves)[index]))
            return false;
    }
    return true;
}

bool sameDivergence(const Divergence &left, const Divergence &right)
{
    return left.caseId == right.caseId && left.field == right.field &&
           left.expected == right.expected && left.actual == right.actual &&
           left.hasTolerance == right.hasTolerance &&
           left.tolerance == right.tolerance;
}

bool sameOptionalDivergence(const std::optional<Divergence> &left,
                            const std::optional<Divergence> &right)
{
    if (left.has_value() != right.has_value())
        return false;
    return !left || sameDivergence(*left, *right);
}

bool sameCheckpoint(const CheckpointResult &left, const CheckpointResult &right)
{
    return left.ordinal == right.ordinal &&
           left.checkpointIndex == right.checkpointIndex &&
           sameExpectedObservation(left.expected, right.expected) &&
           sameObservation(left.actual, right.actual) &&
           left.passed == right.passed &&
           sameDivergence(left.divergence, right.divergence);
}

bool sameScenarioResult(const ScenarioResult &left, const ScenarioResult &right)
{
    if (left.caseId != right.caseId || left.drive != right.drive ||
        left.frameHandling != right.frameHandling || left.passed != right.passed ||
        left.executedOperations != right.executedOperations ||
        !sameObservation(left.initial, right.initial) ||
        left.operations.size() != right.operations.size() ||
        !sameOptionalDivergence(left.firstDivergence, right.firstDivergence))
        return false;
    for (std::size_t index = 0; index < left.operations.size(); ++index) {
        const OperationResult &a = left.operations[index];
        const OperationResult &b = right.operations[index];
        if (a.ordinal != b.ordinal || a.kind != b.kind || a.command != b.command ||
            a.outcome != b.outcome || a.reason != b.reason ||
            a.elapsedNanoseconds != b.elapsedNanoseconds ||
            a.framesAdvanced != b.framesAdvanced ||
            !sameObservation(a.observation, b.observation) ||
            a.checkpoint.has_value() != b.checkpoint.has_value())
            return false;
        if (a.checkpoint && !sameCheckpoint(*a.checkpoint, *b.checkpoint))
            return false;
    }
    return true;
}

bool sameDomain(const ParameterDomain &left, const ParameterDomain &right)
{
    if (left.index() != right.index())
        return false;
    if (const auto *a = std::get_if<FiniteRealSet>(&left))
        return a->values == std::get<FiniteRealSet>(right).values;
    if (const auto *a = std::get_if<FiniteIntegerSet>(&left))
        return a->values == std::get<FiniteIntegerSet>(right).values;
    if (const auto *a = std::get_if<FiniteStringSet>(&left))
        return a->values == std::get<FiniteStringSet>(right).values;
    return true;
}

bool sameValue(const ParameterValue &left, const ParameterValue &right)
{
    return left == right;
}

bool sameDefinition(const ParameterDefinition &left, const ParameterDefinition &right)
{
    return left.key == right.key && left.type == right.type &&
           left.unit == right.unit && sameDomain(left.domain, right.domain) &&
           left.scope == right.scope &&
           left.catalogueVersion == right.catalogueVersion &&
           sameValue(left.shippedValue, right.shippedValue) &&
           sameValue(left.fallbackValue, right.fallbackValue);
}

std::string realText(double value)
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

std::string expectedCanonicalPresetToml(const std::string &presetId,
                                        std::int64_t revision,
                                        const std::string &name,
                                        const std::string &avText, int resolution,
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
        << "av = " << avText << "\n"
        << "resolution = " << resolution << "\n"
        << "alternating_existence = " << (alternating ? "true" : "false") << "\n"
        << "visible_phase_duration = 1.0\n"
        << "imperceptible_phase_duration = 1.0\n"
        << "frame_handling = \"" << handling << "\"\n"
        << "complementary_display = " << (complementary ? "true" : "false") << "\n";
    return out.str();
}

PresetRevision referencePreset(std::int64_t revision = 1)
{
    PresetRevision preset;
    preset.catalogueVersion = "1";
    preset.presetId = "reference";
    preset.revision = revision;
    preset.name = "Reference preset";
    preset.settings.av = 0.5;
    preset.settings.resolution = 2;
    preset.settings.alternatingExistence = true;
    preset.settings.visiblePhaseDuration = 1.0;
    preset.settings.imperceptiblePhaseDuration = 1.0;
    preset.settings.frameHandling = FrameHandling::Drop;
    preset.settings.complementaryDisplay = false;
    return preset;
}

std::string presetDocument(const std::string &presetId, std::int64_t revision,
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
        << "av = " << realText(av) << "\n"
        << "resolution = " << resolution << "\n"
        << "alternating_existence = " << (alternating ? "true" : "false") << "\n"
        << "visible_phase_duration = 1.0\n"
        << "imperceptible_phase_duration = 1.0\n"
        << "frame_handling = \"" << handling << "\"\n"
        << "complementary_display = " << (complementary ? "true" : "false") << "\n";
    return out.str();
}

bool executeDirectSql(const std::string &path, const std::string &sql)
{
    sqlite3 *db = nullptr;
    if (sqlite3_open_v2(path.c_str(), &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE,
                        nullptr) != SQLITE_OK) {
        if (db)
            sqlite3_close_v2(db);
        return false;
    }
    char *message = nullptr;
    const int code = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &message);
    if (message)
        sqlite3_free(message);
    sqlite3_close_v2(db);
    return code == SQLITE_OK;
}

int directCount(const std::string &path, const std::string &sql)
{
    sqlite3 *db = nullptr;
    if (sqlite3_open_v2(path.c_str(), &db, SQLITE_OPEN_READONLY, nullptr) != SQLITE_OK) {
        if (db)
            sqlite3_close_v2(db);
        return -1;
    }
    sqlite3_stmt *statement = nullptr;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &statement, nullptr) != SQLITE_OK) {
        sqlite3_close_v2(db);
        return -1;
    }
    int value = -1;
    if (sqlite3_step(statement) == SQLITE_ROW)
        value = sqlite3_column_int(statement, 0);
    sqlite3_finalize(statement);
    sqlite3_close_v2(db);
    return value;
}

// ---------------------------------------------------------------------------

void checkCatalogueIndependent()
{
    const std::vector<ParameterDefinition> catalogue = presetCatalogue();
    EXPECT(presetCatalogueVersion() == "1");
    EXPECT(catalogue.size() == 7);
    if (catalogue.size() != 7)
        return;

    const std::vector<std::string> expectedKeys{
        "av",
        "resolution",
        "alternating_existence",
        "visible_phase_duration",
        "imperceptible_phase_duration",
        "frame_handling",
        "complementary_display",
    };
    const std::vector<ParameterType> expectedTypes{
        ParameterType::Real,
        ParameterType::Integer,
        ParameterType::Boolean,
        ParameterType::Real,
        ParameterType::Real,
        ParameterType::Choice,
        ParameterType::Boolean,
    };
    const std::vector<ParameterScope> expectedScopes{
        ParameterScope::Simulation,
        ParameterScope::Simulation,
        ParameterScope::Simulation,
        ParameterScope::Simulation,
        ParameterScope::Simulation,
        ParameterScope::Pacing,
        ParameterScope::Observation,
    };
    for (std::size_t index = 0; index < catalogue.size(); ++index) {
        const ParameterDefinition &definition = catalogue[index];
        EXPECT(definition.key == expectedKeys[index]);
        EXPECT(definition.type == expectedTypes[index]);
        EXPECT(definition.scope == expectedScopes[index]);
        EXPECT(definition.catalogueVersion == "1");
        EXPECT(!definition.unit.empty());
    }

    EXPECT(catalogue[0].unit == "dimensionless");
    EXPECT(std::holds_alternative<NonNegativeFiniteReal>(catalogue[0].domain));
    EXPECT(std::holds_alternative<double>(catalogue[0].shippedValue));
    EXPECT(std::get<double>(catalogue[0].shippedValue) == 0.0);
    EXPECT(std::get<double>(catalogue[0].fallbackValue) == 0.0);

    EXPECT(catalogue[1].unit == "spheres per simulation time unit");
    EXPECT(std::holds_alternative<FiniteIntegerSet>(catalogue[1].domain));
    EXPECT(std::get<FiniteIntegerSet>(catalogue[1].domain).values ==
           std::vector<int>({2, 5, 10}));
    EXPECT(std::get<int>(catalogue[1].shippedValue) == 2);
    EXPECT(std::get<int>(catalogue[1].fallbackValue) == 1);

    EXPECT(catalogue[2].unit == "dimensionless");
    EXPECT(std::holds_alternative<BooleanDomain>(catalogue[2].domain));
    EXPECT(std::get<bool>(catalogue[2].shippedValue) == true);
    EXPECT(std::get<bool>(catalogue[2].fallbackValue) == false);

    for (const std::size_t index : {std::size_t{3}, std::size_t{4}}) {
        EXPECT(catalogue[index].unit == "simulation time units");
        EXPECT(std::holds_alternative<FiniteRealSet>(catalogue[index].domain));
        EXPECT(std::get<FiniteRealSet>(catalogue[index].domain).values ==
               std::vector<double>({1.0}));
        EXPECT(std::get<double>(catalogue[index].shippedValue) == 1.0);
        EXPECT(std::get<double>(catalogue[index].fallbackValue) == 1.0);
    }

    EXPECT(catalogue[5].unit == "mode");
    EXPECT(std::holds_alternative<FiniteStringSet>(catalogue[5].domain));
    EXPECT(std::get<FiniteStringSet>(catalogue[5].domain).values ==
           std::vector<std::string>({"drop", "slowdown"}));
    EXPECT(std::get<std::string>(catalogue[5].shippedValue) == "drop");
    EXPECT(std::get<std::string>(catalogue[5].fallbackValue) == "drop");

    EXPECT(catalogue[6].unit == "dimensionless");
    EXPECT(std::holds_alternative<BooleanDomain>(catalogue[6].domain));
    EXPECT(std::get<bool>(catalogue[6].shippedValue) == false);
    EXPECT(std::get<bool>(catalogue[6].fallbackValue) == false);

    // Repeated enumeration is deterministic across every definition field.
    const std::vector<ParameterDefinition> again = presetCatalogue();
    EXPECT(again.size() == catalogue.size());
    if (again.size() == catalogue.size()) {
        for (std::size_t index = 0; index < catalogue.size(); ++index)
            EXPECT_MSG(sameDefinition(catalogue[index], again[index]),
                       "catalogue definitions are deterministic");
    }
}

void checkTomlRoundTripAndStrictness()
{
    PresetRevision preset = referencePreset(3);
    preset.presetId = "demo-id";
    preset.name = "Demo \"quoted\" \\ test";
    preset.settings.av = 1.25;
    preset.settings.resolution = 1; // explicit baseline resolution
    preset.settings.alternatingExistence = false;
    preset.settings.frameHandling = FrameHandling::Slowdown;
    preset.settings.complementaryDisplay = true;
    EXPECT_NO_DIAGNOSTICS(validatePreset(preset));

    const std::string canonical = exportPresetToml(preset);
    EXPECT(!canonical.empty());
    EXPECT(canonical.find("format_version = 1\n") == 0);
    EXPECT(canonical.find("\n[settings]\n") != std::string::npos);
    EXPECT(!canonical.empty() && canonical.back() == '\n');
    EXPECT(canonical.find("visible_phase_duration = 1.0\n") != std::string::npos);
    EXPECT(canonical.find("av = 1.25\n") != std::string::npos);
    EXPECT(canonical.find("preset_id = \"demo-id\"\n") != std::string::npos);
    const std::size_t topSettings = canonical.find("[settings]");
    EXPECT(canonical.find("av =") > topSettings);
    EXPECT(canonical.find("complementary_display =") >
           canonical.find("frame_handling ="));

    const PresetDocumentResult decoded = decodePresetToml(canonical);
    EXPECT_NO_DIAGNOSTICS(decoded.diagnostics);
    EXPECT(decoded.preset == preset);

    // Comments, reordered keys/tables and literal strings do not change content.
    const std::string reordered =
        "# leading comment\n"
        "name = 'Reference preset'\n"
        "revision = 1\n"
        "preset_id = 'reference'\n"
        "catalogue_version = \"1\"\n"
        "format_version = 1\n"
        "\n# settings comment\n"
        "[settings]\n"
        "complementary_display = false\n"
        "frame_handling = \"drop\"\n"
        "imperceptible_phase_duration = 1e0\n"
        "visible_phase_duration = 1.0 # fixed duration\n"
        "alternating_existence = true\n"
        "resolution = 2\n"
        "av = 5e-1\n";
    const PresetDocumentResult parsed = decodePresetToml(reordered);
    EXPECT_NO_DIAGNOSTICS(parsed.diagnostics);
    EXPECT(parsed.preset == referencePreset(1));
    EXPECT(exportPresetToml(parsed.preset) ==
           expectedCanonicalPresetToml("reference", 1, "Reference preset", "0.5", 2,
                                       true, "drop", false));

    // Indented table headers and quoted keys inside settings are valid TOML.
    std::string indented = presetDocument("indented", 1, "Indented", 0.5, 2, true,
                                          "drop", false);
    indented.replace(indented.find("[settings]"), 10, "  [settings]");
    indented.replace(indented.find("resolution = 2"), 14, "\"resolution\" = 2");
    const PresetDocumentResult indentedResult = decodePresetToml(indented);
    EXPECT_NO_DIAGNOSTICS(indentedResult.diagnostics);
    EXPECT(indentedResult.preset.presetId == "indented");
    EXPECT(indentedResult.preset.settings.resolution == 2);

    // CRLF line endings are accepted.
    std::string crlf = presetDocument("crlf", 1, "CRLF", 0.5, 2, true, "drop", false);
    std::string crlfBytes;
    for (const char character : crlf) {
        if (character == '\n')
            crlfBytes += "\r\n";
        else
            crlfBytes.push_back(character);
    }
    const PresetDocumentResult crlfResult = decodePresetToml(crlfBytes);
    EXPECT_NO_DIAGNOSTICS(crlfResult.diagnostics);
    EXPECT(crlfResult.preset.presetId == "crlf");

    const auto expectInvalid = [&](const std::string &document,
                                   const std::string &field,
                                   const std::string &code) {
        const PresetDocumentResult result = decodePresetToml(document);
        EXPECT_DIAGNOSTIC(result.diagnostics, field, code);
        EXPECT(result.preset.presetId.empty());
        EXPECT(result.preset.revision == 0);
    };

    expectInvalid("format_version = 1\n", "catalogue_version", "missing-field");
    expectInvalid("format_version = 1\ncatalogue_version = \"1\"\n",
                  "preset_id", "missing-field");
    expectInvalid("format_version = 1\ncatalogue_version = \"1\"\npreset_id = \"p\"\n",
                  "revision", "missing-field");
    expectInvalid("format_version = 1\ncatalogue_version = \"1\"\npreset_id = \"p\"\n"
                  "revision = 1\n",
                  "name", "missing-field");
    expectInvalid("format_version = 1\ncatalogue_version = \"1\"\npreset_id = \"p\"\n"
                  "revision = 1\nname = \"n\"\n",
                  "settings.av", "missing-field");
    expectInvalid(presetDocument("p", 1, "n", 0.5, 2, true, "drop", false) +
                      "\n[settings]\n",
                  "settings", "duplicate-key");
    expectInvalid(presetDocument("p", 1, "n", 0.5, 2, true, "drop", false) +
                      "extra = 1\n",
                  "settings.extra", "unknown-field");
    expectInvalid(presetDocument("p", 1, "n", 0.5, 2, true, "drop", false) +
                      "\n[other]\nkey = 1\n",
                  "other", "unknown-field");
    expectInvalid("format_version = 1\ncatalogue_version = \"1\"\n"
                  "preset_id = \"p\"\nrevision = 1\nname = \"n\"\n"
                  "\"settings.av\" = 0.5\n[settings]\n",
                  "settings.av", "unknown-field");
    expectInvalid("format_version = 1\ncatalogue_version = \"1\"\n"
                  "preset_id = \"p\"\nrevision = 1\nname = \"n\"\n[settings]\n"
                  "av = 0.5\nav = 0.5\n",
                  "settings.av", "duplicate-key");
    expectInvalid("format_version = 1\nformat_version = 1\ncatalogue_version = \"1\"\n",
                  "format_version", "duplicate-key");
    expectInvalid("format_version = 2\ncatalogue_version = \"1\"\npreset_id = \"p\"\n"
                  "revision = 1\nname = \"n\"\n[settings]\n",
                  "format_version", "unsupported-format-version");
    expectInvalid("format_version = 1\ncatalogue_version = \"2\"\npreset_id = \"p\"\n"
                  "revision = 1\nname = \"n\"\n[settings]\n",
                  "catalogue_version", "unsupported-catalogue-version");

    const std::string valid = presetDocument("p", 1, "n", 0.5, 2, true, "drop", false);
    expectInvalid(valid + "broken = [1, 2]\n", "document", "invalid-toml");
    expectInvalid("format_version = 01\ncatalogue_version = \"1\"\n",
                  "document", "invalid-toml");
    expectInvalid("format_version = 1\ncatalogue_version = \"1\"\npreset_id = \"unterminated\n",
                  "document", "invalid-toml");
    expectInvalid("not a toml line\n", "document", "invalid-toml");
    expectInvalid(valid + "trailing junk\n", "document", "invalid-toml");
    expectInvalid(std::string(64u * 1024u + 1u, '#'), "document", "too-large");
    expectInvalid("# invalid utf8 \xff byte\n" + valid, "document", "invalid-toml");
    expectInvalid(valid.substr(0, valid.find("av = ")) +
                      "av = 1_000.0\n" +
                      valid.substr(valid.find("resolution = ")),
                  "document", "invalid-toml");
    expectInvalid(valid.substr(0, valid.find("resolution = ")) +
                      "resolution = 0x2\n" +
                      valid.substr(valid.find("alternating_existence = ")),
                  "document", "invalid-toml");

    // Wrong TOML types are invalid values, never coerced.
    expectInvalid("format_version = \"1\"\n" + valid.substr(valid.find("catalogue_version")),
                  "format_version", "invalid-value");
    // Replace the av line with an integer (wrong TOML type).
    {
        const std::string doc = presetDocument("p", 1, "n", 0.5, 2, true, "drop", false);
        const std::string wrong =
            doc.substr(0, doc.find("av = ")) + "av = 0\n" +
            doc.substr(doc.find("resolution = "));
        expectInvalid(wrong, "settings.av", "invalid-value");
        const std::string intDuration =
            doc.substr(0, doc.find("visible_phase_duration = ")) +
            "visible_phase_duration = 1\n" +
            doc.substr(doc.find("imperceptible_phase_duration = "));
        expectInvalid(intDuration, "settings.visible_phase_duration", "invalid-value");
        const std::string stringResolution =
            doc.substr(0, doc.find("resolution = ")) + "resolution = \"2\"\n" +
            doc.substr(doc.find("alternating_existence = "));
        expectInvalid(stringResolution, "settings.resolution", "invalid-value");
        const std::string stringBoolean =
            doc.substr(0, doc.find("alternating_existence = ")) +
            "alternating_existence = \"true\"\n" +
            doc.substr(doc.find("visible_phase_duration = "));
        expectInvalid(stringBoolean, "settings.alternating_existence", "invalid-value");
        const std::string stringHandling =
            doc.substr(0, doc.find("frame_handling = ")) + "frame_handling = true\n" +
            doc.substr(doc.find("complementary_display = "));
        expectInvalid(stringHandling, "settings.frame_handling", "invalid-value");
        const std::string floatRevision =
            doc.substr(0, doc.find("revision = ")) + "revision = 1.0\n" +
            doc.substr(doc.find("name = "));
        expectInvalid(floatRevision, "revision", "invalid-value");
        const std::string integerName =
            doc.substr(0, doc.find("name = ")) + "name = 5\n" +
            doc.substr(doc.find("\n[settings]"));
        expectInvalid(integerName, "name", "invalid-value");
        const std::string integerId =
            doc.substr(0, doc.find("preset_id = ")) + "preset_id = 5\n" +
            doc.substr(doc.find("revision = "));
        expectInvalid(integerId, "preset_id", "invalid-value");
    }

    // Domain-invalid values.
    {
        const std::string doc = presetDocument("p", 1, "n", 0.5, 2, true, "drop", false);
        expectInvalid(doc.substr(0, doc.find("av = ")) + "av = -1.0\n" +
                          doc.substr(doc.find("resolution = ")),
                      "settings.av", "invalid-value");
        expectInvalid(doc.substr(0, doc.find("av = ")) + "av = 1e999\n" +
                          doc.substr(doc.find("resolution = ")),
                      "settings.av", "invalid-value");
        expectInvalid(doc.substr(0, doc.find("av = ")) + "av = nan\n" +
                          doc.substr(doc.find("resolution = ")),
                      "settings.av", "invalid-value");
        expectInvalid(doc.substr(0, doc.find("av = ")) + "av = inf\n" +
                          doc.substr(doc.find("resolution = ")),
                      "settings.av", "invalid-value");
        expectInvalid(doc.substr(0, doc.find("resolution = ")) + "resolution = 3\n" +
                          doc.substr(doc.find("alternating_existence = ")),
                      "settings.resolution", "invalid-value");
        expectInvalid(doc.substr(0, doc.find("visible_phase_duration = ")) +
                          "visible_phase_duration = 2.0\n" +
                          doc.substr(doc.find("imperceptible_phase_duration = ")),
                      "settings.visible_phase_duration", "invalid-value");
        expectInvalid(doc.substr(0, doc.find("imperceptible_phase_duration = ")) +
                          "imperceptible_phase_duration = 0.0\n" +
                          doc.substr(doc.find("frame_handling = ")),
                      "settings.imperceptible_phase_duration", "invalid-value");
        expectInvalid(doc.substr(0, doc.find("frame_handling = ")) +
                          "frame_handling = \"warp\"\n" +
                          doc.substr(doc.find("complementary_display = ")),
                      "settings.frame_handling", "invalid-value");
        expectInvalid(doc.substr(0, doc.find("revision = ")) + "revision = 0\n" +
                          doc.substr(doc.find("name = ")),
                      "revision", "invalid-value");
        expectInvalid(doc.substr(0, doc.find("revision = ")) + "revision = -1\n" +
                          doc.substr(doc.find("name = ")),
                      "revision", "invalid-value");
        expectInvalid(doc.substr(0, doc.find("preset_id = ")) + "preset_id = \"\"\n" +
                          doc.substr(doc.find("revision = ")),
                      "preset_id", "invalid-value");
        expectInvalid(doc.substr(0, doc.find("name = ")) + "name = \"\"\n" +
                          doc.substr(doc.find("\n[settings]")),
                      "name", "invalid-value");
        expectInvalid(doc.substr(0, doc.find("preset_id = ")) +
                          "preset_id = \"" + std::string(129, 'a') +
                          "\"\n" + doc.substr(doc.find("revision = ")),
                      "preset_id", "invalid-value");
        expectInvalid(doc.substr(0, doc.find("name = ")) + "name = \"" +
                          std::string(257, 'a') + "\"\n" +
                          doc.substr(doc.find("\n[settings]")),
                      "name", "invalid-value");
        expectInvalid(doc.substr(0, doc.find("preset_id = ")) +
                          "preset_id = \"bad\\u0001id\"\n" +
                          doc.substr(doc.find("revision = ")),
                      "preset_id", "invalid-value");
        std::string invalidUtf8 = doc;
        invalidUtf8.replace(invalidUtf8.find("name = \"n\""), 10,
                            "name = \"\xff\"");
        expectInvalid(invalidUtf8, "document", "invalid-toml");
    }

    // Non-trivial real values round-trip exactly in decimal and exponent forms.
    {
        const double expected = 0.123456789012345;
        PresetRevision realPreset = referencePreset(1);
        realPreset.presetId = "real";
        realPreset.name = "Real";
        realPreset.settings.av = expected;
        EXPECT_NO_DIAGNOSTICS(validatePreset(realPreset));
        const PresetDocumentResult decodedReal =
            decodePresetToml(exportPresetToml(realPreset));
        EXPECT_NO_DIAGNOSTICS(decodedReal.diagnostics);
        EXPECT(decodedReal.preset.settings.av == expected);
        const std::string exponentDoc =
            "format_version = 1\ncatalogue_version = \"1\"\npreset_id = \"real\"\n"
            "revision = 1\nname = \"Real\"\n[settings]\nav = 1.23456789012345e-1\n"
            "resolution = 2\nalternating_existence = true\n"
            "visible_phase_duration = 1.0\nimperceptible_phase_duration = 1.0\n"
            "frame_handling = \"drop\"\ncomplementary_display = false\n";
        const PresetDocumentResult exponentResult = decodePresetToml(exponentDoc);
        EXPECT_NO_DIAGNOSTICS(exponentResult.diagnostics);
        EXPECT(exponentResult.preset.settings.av == expected);
        EXPECT(exponentResult.preset == realPreset);
    }

    // Invalid record export refuses to emit a non-canonical document.
    PresetRevision invalid = referencePreset();
    invalid.settings.resolution = 3;
    EXPECT(exportPresetToml(invalid).empty());
}

void checkValidatePresetDirect()
{
    EXPECT_NO_DIAGNOSTICS(validatePreset(referencePreset()));

    PresetRevision changed = referencePreset();
    changed.formatVersion = 2;
    changed.catalogueVersion = "2";
    changed.presetId.clear();
    changed.revision = 0;
    changed.name.clear();
    changed.settings.av = -1.0;
    changed.settings.resolution = 3;
    changed.settings.visiblePhaseDuration = 2.0;
    changed.settings.imperceptiblePhaseDuration = 0.0;
    changed.settings.frameHandling = static_cast<FrameHandling>(7);
    const std::vector<Diagnostic> diagnostics = validatePreset(changed);
    EXPECT_DIAGNOSTIC(diagnostics, "format_version", "unsupported-format-version");
    EXPECT_DIAGNOSTIC(diagnostics, "catalogue_version", "unsupported-catalogue-version");
    EXPECT_DIAGNOSTIC(diagnostics, "preset_id", "invalid-value");
    EXPECT_DIAGNOSTIC(diagnostics, "revision", "invalid-value");
    EXPECT_DIAGNOSTIC(diagnostics, "name", "invalid-value");
    EXPECT_DIAGNOSTIC(diagnostics, "settings.av", "invalid-value");
    EXPECT_DIAGNOSTIC(diagnostics, "settings.resolution", "invalid-value");
    EXPECT_DIAGNOSTIC(diagnostics, "settings.visible_phase_duration", "invalid-value");
    EXPECT_DIAGNOSTIC(diagnostics, "settings.imperceptible_phase_duration", "invalid-value");
    EXPECT_DIAGNOSTIC(diagnostics, "settings.frame_handling", "invalid-value");

    PresetRevision nonFinite = referencePreset();
    nonFinite.settings.av = std::numeric_limits<double>::quiet_NaN();
    EXPECT_DIAGNOSTIC(validatePreset(nonFinite), "settings.av", "invalid-value");
    nonFinite.settings.av = std::numeric_limits<double>::infinity();
    EXPECT_DIAGNOSTIC(validatePreset(nonFinite), "settings.av", "invalid-value");
    nonFinite.settings.av = 1e308; // finite but not representable at final time
    EXPECT_DIAGNOSTIC(validatePreset(nonFinite), "settings.av", "invalid-value");

    PresetRevision invalidUtf8 = referencePreset();
    invalidUtf8.presetId = std::string("bad\xff", 4);
    invalidUtf8.name = std::string("bad\xff", 4);
    const std::vector<Diagnostic> utf8Diagnostics = validatePreset(invalidUtf8);
    EXPECT_DIAGNOSTIC(utf8Diagnostics, "preset_id", "invalid-utf8");
    EXPECT_DIAGNOSTIC(utf8Diagnostics, "name", "invalid-utf8");

    PresetRevision controls = referencePreset();
    controls.presetId = "bad\nid";
    controls.name = "bad\tname";
    const std::vector<Diagnostic> controlDiagnostics = validatePreset(controls);
    EXPECT_DIAGNOSTIC(controlDiagnostics, "preset_id", "invalid-value");
    EXPECT_DIAGNOSTIC(controlDiagnostics, "name", "invalid-value");

    PresetRevision baseline = referencePreset();
    baseline.settings.resolution = 1;
    baseline.settings.av = 0.0;
    baseline.settings.frameHandling = FrameHandling::Slowdown;
    baseline.settings.complementaryDisplay = true;
    EXPECT_NO_DIAGNOSTICS(validatePreset(baseline));

    PresetRevision negativeRevision = referencePreset();
    negativeRevision.revision = -1;
    EXPECT_DIAGNOSTIC(validatePreset(negativeRevision), "revision", "invalid-value");
}

void checkCatalogueValidationAgreement()
{
    const std::vector<ParameterDefinition> catalogue = presetCatalogue();
    const auto definitionFor = [&](const char *key) -> const ParameterDefinition * {
        for (const ParameterDefinition &definition : catalogue) {
            if (definition.key == key)
                return &definition;
        }
        return nullptr;
    };
    const auto hasOnlyNoDiagnostics = [](const PresetRevision &preset) {
        return validatePreset(preset).empty();
    };

    const ParameterDefinition *resolution = definitionFor("resolution");
    require(resolution && std::holds_alternative<FiniteIntegerSet>(resolution->domain),
            "catalogue resolution domain is not a finite integer set");
    std::vector<int> resolutionValues =
        std::get<FiniteIntegerSet>(resolution->domain).values;
    const auto *resolutionFallback = std::get_if<int>(&resolution->fallbackValue);
    require(resolutionFallback != nullptr, "resolution fallback is not integer");
    for (int candidate = -2; candidate <= 12; ++candidate) {
        bool allowed = std::find(resolutionValues.begin(), resolutionValues.end(),
                                 candidate) != resolutionValues.end();
        allowed = allowed || candidate == *resolutionFallback;
        PresetRevision preset = referencePreset();
        preset.settings.resolution = candidate;
        EXPECT_MSG(hasOnlyNoDiagnostics(preset) == allowed,
                   "resolution validation matches catalogue domain plus fallback");
    }

    for (const char *key : {"visible_phase_duration", "imperceptible_phase_duration"}) {
        const ParameterDefinition *definition = definitionFor(key);
        require(definition && std::holds_alternative<FiniteRealSet>(definition->domain),
                "duration domain is not a finite real set");
        const std::vector<double> values =
            std::get<FiniteRealSet>(definition->domain).values;
        for (const double candidate : {-1.0, 0.0, 0.5, 1.0, 2.0}) {
            const bool allowed =
                std::find(values.begin(), values.end(), candidate) != values.end();
            PresetRevision preset = referencePreset();
            if (std::string(key) == "visible_phase_duration")
                preset.settings.visiblePhaseDuration = candidate;
            else
                preset.settings.imperceptiblePhaseDuration = candidate;
            EXPECT_MSG(hasOnlyNoDiagnostics(preset) == allowed,
                       "duration validation matches catalogue domain");
        }
    }

    const ParameterDefinition *handling = definitionFor("frame_handling");
    require(handling && std::holds_alternative<FiniteStringSet>(handling->domain),
            "frame handling domain is not a finite string set");
    const std::vector<std::string> handlingValues =
        std::get<FiniteStringSet>(handling->domain).values;
    for (const FrameHandling candidate :
         {FrameHandling::Drop, FrameHandling::Slowdown}) {
        const std::string text =
            candidate == FrameHandling::Drop ? "drop" : "slowdown";
        const bool allowed =
            std::find(handlingValues.begin(), handlingValues.end(), text) !=
            handlingValues.end();
        PresetRevision preset = referencePreset();
        preset.settings.frameHandling = candidate;
        EXPECT_MSG(hasOnlyNoDiagnostics(preset) == allowed,
                   "frame handling validation matches catalogue choice domain");
    }

    const ParameterDefinition *alternating = definitionFor("alternating_existence");
    const ParameterDefinition *complementary = definitionFor("complementary_display");
    require(alternating && std::holds_alternative<BooleanDomain>(alternating->domain),
            "alternating domain is not boolean");
    require(complementary && std::holds_alternative<BooleanDomain>(complementary->domain),
            "complementary domain is not boolean");
    for (const bool candidate : {false, true}) {
        PresetRevision preset = referencePreset();
        preset.settings.alternatingExistence = candidate;
        preset.settings.complementaryDisplay = candidate;
        EXPECT_NO_DIAGNOSTICS(validatePreset(preset));
    }

    const ParameterDefinition *av = definitionFor("av");
    require(av && std::holds_alternative<NonNegativeFiniteReal>(av->domain),
            "av domain is not nonnegative finite real");
    for (const double candidate : {0.0, 0.123456789012345, 7.25}) {
        PresetRevision preset = referencePreset();
        preset.settings.av = candidate;
        EXPECT_NO_DIAGNOSTICS(validatePreset(preset));
    }
    for (const double candidate : {-1.0, std::numeric_limits<double>::quiet_NaN(),
                                   std::numeric_limits<double>::infinity(), 1e308}) {
        PresetRevision preset = referencePreset();
        preset.settings.av = candidate;
        EXPECT_DIAGNOSTIC(validatePreset(preset), "settings.av", "invalid-value");
    }
}

void checkStoreSaveGetListExport()
{
    TempDirectory temp;
    const fs::path storePath = temp.path / "presets.db";
    PresetStoreOpenResult opened = openPresetStore(storePath.string());
    EXPECT_NO_DIAGNOSTICS(opened.diagnostics);
    EXPECT(opened.store.has_value());
    if (!opened.store)
        return;
    EXPECT(opened.store->isOpen());

    PresetRevision first = referencePreset(1);
    first.presetId = "alpha";
    first.name = "First";
    PresetRevision second = referencePreset(2);
    second.presetId = "alpha";
    second.name = "Second";
    second.settings.av = 1.0;
    second.settings.resolution = 5;
    second.settings.alternatingExistence = false;
    second.settings.frameHandling = FrameHandling::Slowdown;
    second.settings.complementaryDisplay = true;
    PresetRevision beta = referencePreset(1);
    beta.presetId = "beta";
    beta.name = "Beta";
    beta.settings.av = 0.0;
    beta.settings.resolution = 1;

    const PresetSaveResult savedFirst = saveRevision(*opened.store, first);
    EXPECT_NO_DIAGNOSTICS(savedFirst.diagnostics);
    EXPECT(savedFirst.inserted);
    EXPECT(!savedFirst.idempotent);
    EXPECT(savedFirst.preset == first);
    const PresetSaveResult savedSecond = saveRevision(*opened.store, second);
    EXPECT_NO_DIAGNOSTICS(savedSecond.diagnostics);
    EXPECT(savedSecond.inserted);
    const PresetSaveResult savedBeta = saveRevision(*opened.store, beta);
    EXPECT_NO_DIAGNOSTICS(savedBeta.diagnostics);
    EXPECT(savedBeta.inserted);

    const PresetGetResult got = getRevision(*opened.store, "alpha", 2);
    EXPECT_NO_DIAGNOSTICS(got.diagnostics);
    EXPECT(got.preset == second);

    const PresetListResult all = listRevisions(*opened.store);
    EXPECT_NO_DIAGNOSTICS(all.diagnostics);
    EXPECT(all.revisions.size() == 3);
    if (all.revisions.size() == 3) {
        EXPECT(all.revisions[0] == first);
        EXPECT(all.revisions[1] == second);
        EXPECT(all.revisions[2] == beta);
    }
    const PresetListResult filtered = listRevisions(*opened.store, "alpha");
    EXPECT_NO_DIAGNOSTICS(filtered.diagnostics);
    EXPECT(filtered.revisions.size() == 2);
    if (filtered.revisions.size() == 2) {
        EXPECT(filtered.revisions[0] == first);
        EXPECT(filtered.revisions[1] == second);
    }
    const PresetListResult missingFilter = listRevisions(*opened.store, "missing");
    EXPECT_NO_DIAGNOSTICS(missingFilter.diagnostics);
    EXPECT(missingFilter.revisions.empty());

    const PresetExportResult exported = exportRevision(*opened.store, "alpha", 2);
    EXPECT_NO_DIAGNOSTICS(exported.diagnostics);
    EXPECT(exported.toml ==
           expectedCanonicalPresetToml("alpha", 2, "Second", "1.0", 5, false,
                                       "slowdown", true));

    const PresetGetResult missing = getRevision(*opened.store, "alpha", 99);
    EXPECT_DIAGNOSTIC(missing.diagnostics, "revision", "missing-revision");
    const PresetGetResult missingId = getRevision(*opened.store, "ghost", 1);
    EXPECT_DIAGNOSTIC(missingId.diagnostics, "revision", "missing-revision");
    const PresetExportResult missingExport = exportRevision(*opened.store, "alpha", 99);
    EXPECT_DIAGNOSTIC(missingExport.diagnostics, "revision", "missing-revision");
    EXPECT(missingExport.toml.empty());
    const PresetGetResult invalidId = getRevision(*opened.store, "", 1);
    EXPECT_DIAGNOSTIC(invalidId.diagnostics, "preset_id", "invalid-value");
    const PresetGetResult invalidRevision = getRevision(*opened.store, "alpha", 0);
    EXPECT_DIAGNOSTIC(invalidRevision.diagnostics, "revision", "invalid-value");
    const PresetGetResult negativeRevision = getRevision(*opened.store, "alpha", -1);
    EXPECT_DIAGNOSTIC(negativeRevision.diagnostics, "revision", "invalid-value");

    // Identity rules apply to every read/filter entry point.
    const std::string overlongId(129, 'a');
    const std::string invalidUtf8Id = std::string("bad\xff", 4);
    const std::string controlId = "bad\x01id";
    for (const std::string &badId : {overlongId, invalidUtf8Id, controlId}) {
        const PresetGetResult badGet = getRevision(*opened.store, badId, 1);
        EXPECT_DIAGNOSTIC(badGet.diagnostics, "preset_id",
                          badId == invalidUtf8Id ? "invalid-utf8" : "invalid-value");
        const PresetExportResult badExport = exportRevision(*opened.store, badId, 1);
        EXPECT_DIAGNOSTIC(badExport.diagnostics, "preset_id",
                          badId == invalidUtf8Id ? "invalid-utf8" : "invalid-value");
        const PresetListResult badList = listRevisions(*opened.store, badId);
        EXPECT_DIAGNOSTIC(badList.diagnostics, "preset_id",
                          badId == invalidUtf8Id ? "invalid-utf8" : "invalid-value");
        EXPECT(badList.revisions.empty());
    }
    const PresetListResult emptyFilterAll = listRevisions(*opened.store, "");
    EXPECT_NO_DIAGNOSTICS(emptyFilterAll.diagnostics);
    EXPECT(emptyFilterAll.revisions.size() == 3);

    PresetRevision invalid = referencePreset(7);
    invalid.settings.resolution = 3;
    const PresetSaveResult rejected = saveRevision(*opened.store, invalid);
    EXPECT_DIAGNOSTIC(rejected.diagnostics, "settings.resolution", "invalid-value");
    EXPECT(listRevisions(*opened.store).revisions.size() == 3);

    // Reopen after commit sees complete values.
    opened.store.reset();
    opened = openPresetStore(storePath.string());
    EXPECT_NO_DIAGNOSTICS(opened.diagnostics);
    EXPECT(opened.store.has_value());
    if (!opened.store)
        return;
    const PresetListResult reopened = listRevisions(*opened.store);
    EXPECT_NO_DIAGNOSTICS(reopened.diagnostics);
    EXPECT(reopened.revisions.size() == 3);
    if (reopened.revisions.size() == 3) {
        EXPECT(reopened.revisions[0] == first);
        EXPECT(reopened.revisions[1] == second);
        EXPECT(reopened.revisions[2] == beta);
    }
    EXPECT(getRevision(*opened.store, "alpha", 1).preset == first);

    // Move-only handle maintains ownership.
    PresetStore moved = std::move(*opened.store);
    EXPECT(moved.isOpen());
    EXPECT(!opened.store->isOpen());
    EXPECT(moved.isOpen());
    const PresetStoreOpenResult emptyPath = openPresetStore("");
    EXPECT_DIAGNOSTIC(emptyPath.diagnostics, "store", "io-error");
    EXPECT(!emptyPath.store.has_value());
}

void checkIdempotentAndConflict()
{
    TempDirectory temp;
    const fs::path storePath = temp.path / "idempotent.db";
    PresetStoreOpenResult opened = openPresetStore(storePath.string());
    EXPECT_NO_DIAGNOSTICS(opened.diagnostics);
    if (!opened.store)
        return;
    PresetRevision original = referencePreset(1);
    original.presetId = "alpha";
    original.name = "Original";
    EXPECT_NO_DIAGNOSTICS(saveRevision(*opened.store, original).diagnostics);

    const PresetSaveResult repeated = saveRevision(*opened.store, original);
    EXPECT_NO_DIAGNOSTICS(repeated.diagnostics);
    EXPECT(!repeated.inserted);
    EXPECT(repeated.idempotent);
    EXPECT(repeated.preset == original);

    const std::string commented =
        "# reordered and commented copy\n"
        "name = \"Original\"\n"
        "revision = 1\n"
        "preset_id = \"alpha\"\n"
        "catalogue_version = \"1\"\n"
        "format_version = 1\n"
        "[settings]\n"
        "complementary_display = false\n"
        "frame_handling = 'drop'\n"
        "imperceptible_phase_duration = 1.0\n"
        "visible_phase_duration = 1e0\n"
        "alternating_existence = true\n"
        "resolution = 2\n"
        "av = 0.5\n";
    const PresetSaveResult imported = importRevision(*opened.store, commented);
    EXPECT_NO_DIAGNOSTICS(imported.diagnostics);
    EXPECT(!imported.inserted);
    EXPECT(imported.idempotent);
    EXPECT(imported.preset == original);

    std::string conflicting = commented;
    conflicting.replace(conflicting.find("Original"), 8, "Changed!");
    const PresetSaveResult conflict = importRevision(*opened.store, conflicting);
    EXPECT_DIAGNOSTIC(conflict.diagnostics, "revision", "conflict");
    EXPECT(!conflict.inserted);
    EXPECT(getRevision(*opened.store, "alpha", 1).preset == original);
    EXPECT(listRevisions(*opened.store).revisions.size() == 1);

    std::vector<std::pair<std::string, PresetRevision>> conflicts;
    {
        PresetRevision changed = original;
        changed.name = "Changed name";
        conflicts.emplace_back("name", changed);
    }
    {
        PresetRevision changed = original;
        changed.settings.av = 1.5;
        conflicts.emplace_back("av", changed);
    }
    {
        PresetRevision changed = original;
        changed.settings.resolution = 5;
        conflicts.emplace_back("resolution", changed);
    }
    {
        PresetRevision changed = original;
        changed.settings.alternatingExistence = false;
        conflicts.emplace_back("alternatingExistence", changed);
    }
    {
        PresetRevision changed = original;
        changed.settings.frameHandling = FrameHandling::Slowdown;
        conflicts.emplace_back("frameHandling", changed);
    }
    {
        PresetRevision changed = original;
        changed.settings.complementaryDisplay = true;
        conflicts.emplace_back("complementaryDisplay", changed);
    }
    for (const auto &entry : conflicts) {
        const PresetSaveResult typedConflict = saveRevision(*opened.store, entry.second);
        EXPECT_MSG(hasDiagnostic(typedConflict.diagnostics, "revision", "conflict"),
                   "conflict detected for " + entry.first);
        EXPECT(!typedConflict.inserted);
        EXPECT(getRevision(*opened.store, "alpha", 1).preset == original);
        EXPECT(listRevisions(*opened.store).revisions.size() == 1);
    }

    const std::string duplicateSettings = commented + "av = 0.5\n";
    const PresetSaveResult duplicateImport =
        importRevision(*opened.store, duplicateSettings);
    EXPECT_DIAGNOSTIC(duplicateImport.diagnostics, "settings.av", "duplicate-key");
    EXPECT(!duplicateImport.inserted);
    EXPECT(getRevision(*opened.store, "alpha", 1).preset == original);
    const PresetExportResult unchangedExport =
        exportRevision(*opened.store, "alpha", 1);
    EXPECT_NO_DIAGNOSTICS(unchangedExport.diagnostics);
    EXPECT(unchangedExport.toml ==
           expectedCanonicalPresetToml("alpha", 1, "Original", "0.5", 2, true,
                                       "drop", false));
    EXPECT(listRevisions(*opened.store).revisions.size() == 1);

    const std::string malformed = "format_version = 1\n[settings\n";
    const PresetSaveResult invalidImport = importRevision(*opened.store, malformed);
    EXPECT_DIAGNOSTIC(invalidImport.diagnostics, "document", "invalid-toml");
    const std::string missingField =
        "format_version = 1\ncatalogue_version = \"1\"\npreset_id = \"alpha\"\n";
    const PresetSaveResult missingImport = importRevision(*opened.store, missingField);
    EXPECT_DIAGNOSTIC(missingImport.diagnostics, "revision", "missing-field");
    EXPECT(listRevisions(*opened.store).revisions.size() == 1);
    EXPECT(getRevision(*opened.store, "alpha", 1).preset == original);
}

void checkAtomicPublicationAndReadOnly()
{
    TempDirectory temp;
    const fs::path storePath = temp.path / "atomic.db";
    PresetStoreOpenResult opened = openPresetStore(storePath.string());
    EXPECT_NO_DIAGNOSTICS(opened.diagnostics);
    if (!opened.store)
        return;
    PresetRevision first = referencePreset(1);
    first.presetId = "alpha";
    first.name = "Original";
    EXPECT_NO_DIAGNOSTICS(saveRevision(*opened.store, first).diagnostics);

    // Install a trigger that aborts mid-publication after the av row inserts.
    require(executeDirectSql(
                storePath.string(),
                "CREATE TRIGGER abort_values BEFORE INSERT ON preset_values "
                "WHEN NEW.key = 'resolution' "
                "BEGIN SELECT RAISE(ABORT, 'injected fault'); END;"),
            "could not install fault trigger");

    PresetRevision second = referencePreset(2);
    second.presetId = "alpha";
    second.name = "Interrupted";
    second.settings.av = 1.0;
    const PresetSaveResult interrupted = saveRevision(*opened.store, second);
    EXPECT_DIAGNOSTIC(interrupted.diagnostics, "store", "io-error");
    EXPECT(!interrupted.inserted);

    // Reopen after the interrupted publication before asserting history.
    opened.store.reset();
    opened = openPresetStore(storePath.string());
    EXPECT_NO_DIAGNOSTICS(opened.diagnostics);
    EXPECT(opened.store.has_value());
    if (!opened.store)
        return;
    const PresetListResult afterFault = listRevisions(*opened.store);
    EXPECT_NO_DIAGNOSTICS(afterFault.diagnostics);
    EXPECT(afterFault.revisions.size() == 1);
    if (afterFault.revisions.size() == 1)
        EXPECT(afterFault.revisions[0] == first);
    EXPECT_DIAGNOSTIC(getRevision(*opened.store, "alpha", 2).diagnostics,
                      "revision", "missing-revision");
    EXPECT(directCount(storePath.string(),
                       "SELECT COUNT(*) FROM preset_revisions WHERE revision = 2") == 0);
    EXPECT(directCount(storePath.string(),
                       "SELECT COUNT(*) FROM preset_values WHERE revision = 2") == 0);
    EXPECT(getRevision(*opened.store, "alpha", 1).preset == first);

    require(executeDirectSql(storePath.string(), "DROP TRIGGER abort_values;"),
            "could not drop fault trigger");
    const PresetSaveResult committed = saveRevision(*opened.store, second);
    EXPECT_NO_DIAGNOSTICS(committed.diagnostics);
    EXPECT(committed.inserted);
    EXPECT(directCount(storePath.string(),
                       "SELECT COUNT(*) FROM preset_values WHERE revision = 2") == 7);

    // Commit-then-reopen gives the complete revision.
    opened.store.reset();
    opened = openPresetStore(storePath.string());
    EXPECT_NO_DIAGNOSTICS(opened.diagnostics);
    EXPECT(opened.store.has_value());
    if (!opened.store)
        return;
    EXPECT(getRevision(*opened.store, "alpha", 2).preset == second);
    EXPECT(listRevisions(*opened.store).revisions.size() == 2);

    // Read-only store reports a read-only write failure and keeps history.
    opened.store.reset();
    require(chmod(storePath.c_str(), 0444) == 0, "could not make store read-only");
    PresetStoreOpenResult readOnly = openPresetStore(storePath.string());
    EXPECT_NO_DIAGNOSTICS(readOnly.diagnostics);
    EXPECT(readOnly.store.has_value());
    if (readOnly.store) {
        EXPECT(readOnly.store->isOpen());
        const PresetListResult readable = listRevisions(*readOnly.store);
        EXPECT_NO_DIAGNOSTICS(readable.diagnostics);
        EXPECT(readable.revisions.size() == 2);
        EXPECT(getRevision(*readOnly.store, "alpha", 1).preset == first);
        const PresetExportResult exported = exportRevision(*readOnly.store, "alpha", 2);
        EXPECT_NO_DIAGNOSTICS(exported.diagnostics);
        EXPECT(exported.toml ==
               expectedCanonicalPresetToml("alpha", 2, "Interrupted", "1.0", 2,
                                           true, "drop", false));
        PresetRevision third = referencePreset(3);
        third.presetId = "alpha";
        third.name = "Blocked";
        const PresetSaveResult blocked = saveRevision(*readOnly.store, third);
        EXPECT_DIAGNOSTIC(blocked.diagnostics, "store", "read-only");
        EXPECT(!blocked.inserted);
    }
    chmod(storePath.c_str(), 0644);
    opened = openPresetStore(storePath.string());
    EXPECT_NO_DIAGNOSTICS(opened.diagnostics);
    EXPECT(opened.store.has_value());
    if (opened.store) {
        const PresetListResult unchanged = listRevisions(*opened.store);
        EXPECT_NO_DIAGNOSTICS(unchanged.diagnostics);
        EXPECT(unchanged.revisions.size() == 2);
    }
}

void checkBackupAndRecovery()
{
    TempDirectory temp;
    const fs::path storePath = temp.path / "source.db";
    const fs::path backupPath = temp.path / "backup.db";
    const fs::path restoredPath = temp.path / "restored.db";
    PresetStoreOpenResult opened = openPresetStore(storePath.string());
    EXPECT_NO_DIAGNOSTICS(opened.diagnostics);
    if (!opened.store)
        return;
    PresetRevision first = referencePreset(1);
    first.presetId = "alpha";
    first.name = "First";
    EXPECT_NO_DIAGNOSTICS(saveRevision(*opened.store, first).diagnostics);

    const std::string retainedFirst = exportRevision(*opened.store, "alpha", 1).toml;
    EXPECT(retainedFirst ==
           expectedCanonicalPresetToml("alpha", 1, "First", "0.5", 2, true, "drop",
                                       false));
    Scenario scenario;
    scenario.caseId = "recovery";
    scenario.operations = {Operation::fromCommand(Command::start()),
                           Operation::fromCommand(Command::advance(60))};
    const PresetReplayResult preFailure1 =
        replayRevision(*opened.store, "alpha", 1, scenario);
    EXPECT_NO_DIAGNOSTICS(preFailure1.diagnostics);

    // Make the verified backup at revision 1, before publishing revision 2.
    const PresetBackupResult backup = backupStore(*opened.store, backupPath.string());
    EXPECT_NO_DIAGNOSTICS(backup.diagnostics);
    EXPECT(backup.ok);
    EXPECT(backup.revisions == 1);

    // Backup failure on unusable or aliased destinations leaves the source
    // intact and never replaces the live store path.
    const fs::path directoryDestination = temp.path / "not-a-file";
    fs::create_directories(directoryDestination);
    const PresetBackupResult failedBackup =
        backupStore(*opened.store, directoryDestination.string());
    EXPECT_DIAGNOSTIC(failedBackup.diagnostics, "store", "io-error");
    EXPECT(!failedBackup.ok);
    const PresetBackupResult samePath = backupStore(*opened.store, storePath.string());
    EXPECT_DIAGNOSTIC(samePath.diagnostics, "store", "io-error");
    const std::string aliasDestination =
        storePath.parent_path().string() + "/./" + storePath.filename().string();
    const PresetBackupResult aliasBackup =
        backupStore(*opened.store, aliasDestination);
    EXPECT_DIAGNOSTIC(aliasBackup.diagnostics, "store", "io-error");
    EXPECT(!aliasBackup.ok);
    EXPECT(listRevisions(*opened.store).revisions.size() == 1);
    EXPECT(getRevision(*opened.store, "alpha", 1).preset == first);

    // Publish revision 2 after the backup and retain its readable TOML.
    PresetRevision second = referencePreset(2);
    second.presetId = "alpha";
    second.name = "Second";
    second.settings.av = 1.0;
    second.settings.resolution = 5;
    second.settings.frameHandling = FrameHandling::Slowdown;
    EXPECT_NO_DIAGNOSTICS(saveRevision(*opened.store, second).diagnostics);
    const std::string retainedSecond = exportRevision(*opened.store, "alpha", 2).toml;
    EXPECT(retainedSecond ==
           expectedCanonicalPresetToml("alpha", 2, "Second", "1.0", 5, true,
                                       "slowdown", false));
    const PresetReplayResult preFailure2 =
        replayRevision(*opened.store, "alpha", 2, scenario);
    EXPECT_NO_DIAGNOSTICS(preFailure2.diagnostics);

    // Simulate loss/corruption of the main store; the backup contains only
    // revision 1, and revision 2 remains readable through retained TOML.
    opened.store.reset();
    writeBytes(storePath, "corrupted storage bytes");
    const PresetStoreOpenResult corrupted = openPresetStore(storePath.string());
    EXPECT_DIAGNOSTIC(corrupted.diagnostics, "store", "io-error");
    EXPECT(!corrupted.store.has_value());

    // Restore the verified backup to a fresh database path.
    writeBytes(restoredPath, readBytes(backupPath));
    PresetStoreOpenResult restored = openPresetStore(restoredPath.string());
    EXPECT_NO_DIAGNOSTICS(restored.diagnostics);
    EXPECT(restored.store.has_value());
    if (!restored.store)
        return;
    const PresetListResult restoredInitial = listRevisions(*restored.store);
    EXPECT_NO_DIAGNOSTICS(restoredInitial.diagnostics);
    EXPECT(restoredInitial.revisions.size() == 1);
    if (restoredInitial.revisions.size() == 1)
        EXPECT(restoredInitial.revisions[0] == first);
    EXPECT_DIAGNOSTIC(getRevision(*restored.store, "alpha", 2).diagnostics,
                      "revision", "missing-revision");
    const PresetReplayResult restoredReplay1 =
        replayRevision(*restored.store, "alpha", 1, scenario);
    EXPECT_NO_DIAGNOSTICS(restoredReplay1.diagnostics);
    EXPECT(sameScenarioResult(restoredReplay1.scenario, preFailure1.scenario));
    EXPECT(exportRevision(*restored.store, "alpha", 1).toml == retainedFirst);

    // Import the additional readable revision 2 TOML into the restored store.
    const PresetSaveResult importedSecond =
        importRevision(*restored.store, retainedSecond);
    EXPECT_NO_DIAGNOSTICS(importedSecond.diagnostics);
    EXPECT(importedSecond.inserted);
    EXPECT(importedSecond.preset == second);
    const PresetListResult restoredComplete = listRevisions(*restored.store);
    EXPECT_NO_DIAGNOSTICS(restoredComplete.diagnostics);
    EXPECT(restoredComplete.revisions.size() == 2);
    if (restoredComplete.revisions.size() == 2) {
        EXPECT(restoredComplete.revisions[0] == first);
        EXPECT(restoredComplete.revisions[1] == second);
    }
    const PresetReplayResult restoredReplay1b =
        replayRevision(*restored.store, "alpha", 1, scenario);
    const PresetReplayResult restoredReplay2 =
        replayRevision(*restored.store, "alpha", 2, scenario);
    EXPECT_NO_DIAGNOSTICS(restoredReplay1b.diagnostics);
    EXPECT_NO_DIAGNOSTICS(restoredReplay2.diagnostics);
    EXPECT(sameScenarioResult(restoredReplay1b.scenario, preFailure1.scenario));
    EXPECT(sameScenarioResult(restoredReplay2.scenario, preFailure2.scenario));
    const PresetExportResult restoredExport2 =
        exportRevision(*restored.store, "alpha", 2);
    EXPECT_NO_DIAGNOSTICS(restoredExport2.diagnostics);
    EXPECT(restoredExport2.toml == retainedSecond);

    // Resume writes only after verification; prior revisions stay intact.
    PresetRevision third = referencePreset(3);
    third.presetId = "alpha";
    third.name = "After recovery";
    const PresetSaveResult resumed = saveRevision(*restored.store, third);
    EXPECT_NO_DIAGNOSTICS(resumed.diagnostics);
    EXPECT(resumed.inserted);
    EXPECT(listRevisions(*restored.store).revisions.size() == 3);
    EXPECT(getRevision(*restored.store, "alpha", 1).preset == first);
    EXPECT(getRevision(*restored.store, "alpha", 2).preset == second);
}

void checkRealBaselineAndStoreSafety()
{
    TempDirectory temp;

    // Non-trivial real values round-trip exactly through storage, canonical
    // TOML export, fresh import and replay.
    const double nonTrivial = 0.123456789012345;
    const double exponentValue = 1.23456789012345e-7;
    for (const std::pair<std::string, double> &entry :
         {std::pair<std::string, double>{"decimal", nonTrivial},
          std::pair<std::string, double>{"exponent", exponentValue}}) {
        const fs::path storePath = temp.path / ("real-" + entry.first + ".db");
        const fs::path freshPath = temp.path / ("real-" + entry.first + "-fresh.db");
        PresetStoreOpenResult opened = openPresetStore(storePath.string());
        EXPECT_NO_DIAGNOSTICS(opened.diagnostics);
        if (!opened.store)
            return;
        PresetRevision preset = referencePreset(1);
        preset.presetId = "real";
        preset.name = entry.first;
        preset.settings.av = entry.second;
        EXPECT_NO_DIAGNOSTICS(saveRevision(*opened.store, preset).diagnostics);
        opened.store.reset();
        opened = openPresetStore(storePath.string());
        EXPECT_NO_DIAGNOSTICS(opened.diagnostics);
        if (!opened.store)
            return;
        const PresetGetResult got = getRevision(*opened.store, "real", 1);
        EXPECT_NO_DIAGNOSTICS(got.diagnostics);
        EXPECT(got.preset.settings.av == entry.second);
        const PresetExportResult exported = exportRevision(*opened.store, "real", 1);
        EXPECT_NO_DIAGNOSTICS(exported.diagnostics);
        const PresetDocumentResult decoded = decodePresetToml(exported.toml);
        EXPECT_NO_DIAGNOSTICS(decoded.diagnostics);
        EXPECT(decoded.preset.settings.av == entry.second);
        PresetStoreOpenResult fresh = openPresetStore(freshPath.string());
        EXPECT_NO_DIAGNOSTICS(fresh.diagnostics);
        if (!fresh.store)
            return;
        const PresetSaveResult imported = importRevision(*fresh.store, exported.toml);
        EXPECT_NO_DIAGNOSTICS(imported.diagnostics);
        EXPECT(imported.preset.settings.av == entry.second);
        const PresetReplayResult replay =
            replayRevision(*fresh.store, "real", 1, Scenario{});
        EXPECT_NO_DIAGNOSTICS(replay.diagnostics);
        EXPECT(replay.scenario.initial.av == entry.second);
    }

    // Explicit baseline resolution 1 saves, exports, imports and replays.
    {
        const fs::path storePath = temp.path / "baseline.db";
        const fs::path freshPath = temp.path / "baseline-fresh.db";
        PresetStoreOpenResult opened = openPresetStore(storePath.string());
        EXPECT_NO_DIAGNOSTICS(opened.diagnostics);
        if (!opened.store)
            return;
        PresetRevision baseline = referencePreset(1);
        baseline.presetId = "baseline";
        baseline.name = "Baseline";
        baseline.settings.resolution = 1;
        EXPECT_NO_DIAGNOSTICS(validatePreset(baseline));
        EXPECT_NO_DIAGNOSTICS(saveRevision(*opened.store, baseline).diagnostics);
        const PresetExportResult exported = exportRevision(*opened.store, "baseline", 1);
        EXPECT_NO_DIAGNOSTICS(exported.diagnostics);
        EXPECT(exported.toml.find("resolution = 1\n") != std::string::npos);
        PresetStoreOpenResult fresh = openPresetStore(freshPath.string());
        EXPECT_NO_DIAGNOSTICS(fresh.diagnostics);
        if (!fresh.store)
            return;
        EXPECT_NO_DIAGNOSTICS(importRevision(*fresh.store, exported.toml).diagnostics);
        EXPECT(getRevision(*fresh.store, "baseline", 1).preset.settings.resolution == 1);
        const PresetReplayResult replay =
            replayRevision(*fresh.store, "baseline", 1, Scenario{});
        EXPECT_NO_DIAGNOSTICS(replay.diagnostics);
        EXPECT(replay.scenario.initial.resolution == 1);
    }

    // Existing empty or non-store SQLite files are rejected without mutation.
    {
        const fs::path emptyPath = temp.path / "empty.db";
        writeBytes(emptyPath, std::string());
        const PresetStoreOpenResult emptyOpen = openPresetStore(emptyPath.string());
        EXPECT_DIAGNOSTIC(emptyOpen.diagnostics, "store", "io-error");
        EXPECT(!emptyOpen.store.has_value());
        EXPECT(readBytes(emptyPath).empty());

        const fs::path otherPath = temp.path / "other.db";
        require(executeDirectSql(otherPath.string(),
                                 "CREATE TABLE other (x INTEGER);"
                                 "INSERT INTO other VALUES (1);"),
                "could not create non-store sqlite file");
        const std::string before = readBytes(otherPath);
        const PresetStoreOpenResult otherOpen = openPresetStore(otherPath.string());
        EXPECT_DIAGNOSTIC(otherOpen.diagnostics, "store", "io-error");
        EXPECT(!otherOpen.store.has_value());
        EXPECT(readBytes(otherPath) == before);

        const fs::path newPath = temp.path / "new.db";
        EXPECT(!fs::exists(newPath));
        PresetStoreOpenResult fresh = openPresetStore(newPath.string());
        EXPECT_NO_DIAGNOSTICS(fresh.diagnostics);
        EXPECT(fresh.store.has_value());
        if (fresh.store) {
            PresetRevision preset = referencePreset(1);
            preset.presetId = "fresh";
            preset.name = "Fresh";
            EXPECT_NO_DIAGNOSTICS(saveRevision(*fresh.store, preset).diagnostics);
            EXPECT(listRevisions(*fresh.store).revisions.size() == 1);
        }
    }
}

void checkExactRevisionReplay()
{
    TempDirectory temp;
    const fs::path storePath = temp.path / "replay.db";
    PresetStoreOpenResult opened = openPresetStore(storePath.string());
    EXPECT_NO_DIAGNOSTICS(opened.diagnostics);
    if (!opened.store)
        return;

    PresetRevision first = referencePreset(1);
    first.presetId = "alpha";
    first.name = "Fast";
    PresetRevision second = referencePreset(2);
    second.presetId = "alpha";
    second.name = "Slow";
    second.settings.av = 1.0;
    second.settings.resolution = 5;
    second.settings.alternatingExistence = false;
    second.settings.frameHandling = FrameHandling::Slowdown;
    second.settings.complementaryDisplay = true;
    EXPECT_NO_DIAGNOSTICS(saveRevision(*opened.store, first).diagnostics);
    EXPECT_NO_DIAGNOSTICS(saveRevision(*opened.store, second).diagnostics);

    Scenario scenario;
    scenario.caseId = "reference";
    scenario.drive = DriveMode::Explicit;
    scenario.frameHandling = FrameHandling::Drop; // preset must override
    scenario.initialAv = 99.0;                     // ignored; preset supplies
    scenario.resolution = 99;
    scenario.alternating = false;
    scenario.complementaryDisplay = false;
    scenario.operations = {
        Operation::fromCommand(Command::start()),
        Operation::fromCommand(Command::advance(60)),
        Operation::fromCommand(Command::advance(1)),
    };
    const PresetReplayResult replayFirst =
        replayRevision(*opened.store, "alpha", 1, scenario);
    EXPECT_NO_DIAGNOSTICS(replayFirst.diagnostics);
    EXPECT(replayFirst.preset == first);
    EXPECT(replayFirst.scenario.frameHandling == FrameHandling::Drop);
    EXPECT(replayFirst.scenario.initial.av == 0.5);
    EXPECT(replayFirst.scenario.initial.resolution == 2);
    EXPECT(replayFirst.scenario.initial.alternating);
    EXPECT(replayFirst.scenario.operations.size() == 3);
    EXPECT(replayFirst.scenario.operations[1].observation.frame == 60);
    EXPECT(replayFirst.scenario.operations[1].observation.waves.size() == 2);
    EXPECT(replayFirst.scenario.operations[2].observation.frame == 61);
    EXPECT(replayFirst.scenario.operations[2].observation.waves.size() == 3);
    EXPECT(replayFirst.scenario.operations[2].observation.sourceRole ==
           SourceRole::Paired);
    const PresetReplayResult replayFirstAgain =
        replayRevision(*opened.store, "alpha", 1, scenario);
    EXPECT(sameScenarioResult(replayFirst.scenario, replayFirstAgain.scenario));

    const PresetReplayResult replaySecond =
        replayRevision(*opened.store, "alpha", 2, scenario);
    EXPECT_NO_DIAGNOSTICS(replaySecond.diagnostics);
    EXPECT(replaySecond.preset == second);
    EXPECT(replaySecond.scenario.frameHandling == FrameHandling::Slowdown);
    EXPECT(replaySecond.scenario.initial.av == 1.0);
    EXPECT(replaySecond.scenario.initial.resolution == 5);
    EXPECT(!replaySecond.scenario.initial.alternating);
    EXPECT(replaySecond.scenario.operations[1].observation.waves.size() == 5);
    EXPECT(replaySecond.scenario.operations[2].observation.waves.size() == 6);
    EXPECT(replaySecond.scenario.operations[2].observation.sourceRole ==
           SourceRole::Chosen);
    EXPECT(!sameObservation(replayFirst.scenario.operations[2].observation,
                            replaySecond.scenario.operations[2].observation));

    // Preset complementaryDisplay overrides the scenario value and changes the
    // reported observation.
    PresetRevision display = referencePreset(1);
    display.presetId = "display";
    display.name = "Display";
    display.settings.complementaryDisplay = true;
    EXPECT_NO_DIAGNOSTICS(saveRevision(*opened.store, display).diagnostics);
    Scenario displayScenario;
    displayScenario.caseId = "display";
    displayScenario.complementaryDisplay = false;
    displayScenario.operations = {Operation::fromCommand(Command::start()),
                                  Operation::fromCommand(Command::advance(61))};
    const PresetReplayResult plainReplay =
        replayRevision(*opened.store, "alpha", 1, displayScenario);
    const PresetReplayResult displayReplay =
        replayRevision(*opened.store, "display", 1, displayScenario);
    EXPECT_NO_DIAGNOSTICS(plainReplay.diagnostics);
    EXPECT_NO_DIAGNOSTICS(displayReplay.diagnostics);
    EXPECT(displayReplay.preset.settings.complementaryDisplay);
    EXPECT(plainReplay.scenario.operations[1].observation.shellRoles.size() == 3);
    EXPECT(displayReplay.scenario.operations[1].observation.shellRoles.size() == 3);
    if (plainReplay.scenario.operations[1].observation.shellRoles.size() == 3 &&
        displayReplay.scenario.operations[1].observation.shellRoles.size() == 3) {
        EXPECT(plainReplay.scenario.operations[1].observation.shellRoles[2] ==
               ShellRole::Chosen);
        EXPECT(displayReplay.scenario.operations[1].observation.shellRoles[2] ==
               ShellRole::Paired);
    }
    EXPECT(!sameObservation(plainReplay.scenario.operations[1].observation,
                            displayReplay.scenario.operations[1].observation));

    // Assertion checkpoints keep T2 divergence semantics and checkpoint data
    // participates in scenario result comparison.
    ExpectedObservation wrong;
    wrong.waveCount = 99;
    Scenario assertion = scenario;
    assertion.operations.push_back(Operation::fromCheckpoint(wrong));
    const PresetReplayResult failedAssertion =
        replayRevision(*opened.store, "alpha", 1, assertion);
    EXPECT_NO_DIAGNOSTICS(failedAssertion.diagnostics);
    EXPECT(!failedAssertion.scenario.passed);
    EXPECT(failedAssertion.scenario.firstDivergence.has_value());
    if (failedAssertion.scenario.firstDivergence) {
        EXPECT(failedAssertion.scenario.firstDivergence->field ==
               "checkpoint[0].waveCount");
        EXPECT(failedAssertion.scenario.firstDivergence->actual == "3");
    }
    const PresetReplayResult failedAssertionAgain =
        replayRevision(*opened.store, "alpha", 1, assertion);
    EXPECT(sameScenarioResult(failedAssertion.scenario,
                              failedAssertionAgain.scenario));

    const PresetReplayResult missing =
        replayRevision(*opened.store, "alpha", 99, scenario);
    EXPECT_DIAGNOSTIC(missing.diagnostics, "revision", "missing-revision");

    Scenario invalid;
    invalid.caseId = "invalid";
    invalid.drive = DriveMode::VirtualElapsed;
    invalid.operations = {Operation::fromCommand(Command::advance(1))};
    const PresetReplayResult invalidReplay =
        replayRevision(*opened.store, "alpha", 1, invalid);
    EXPECT(!invalidReplay.diagnostics.empty());
    EXPECT(hasDiagnostic(invalidReplay.diagnostics, "operations[0].command",
                         "invalid-drive"));
}

int runCompiler(const std::string &sourcePath, const std::string &includeRoot)
{
    const pid_t pid = fork();
    if (pid < 0)
        return -1;
    if (pid == 0) {
        const int devNull = open("/dev/null", O_WRONLY);
        if (devNull >= 0) {
            dup2(devNull, STDOUT_FILENO);
            dup2(devNull, STDERR_FILENO);
            close(devNull);
        }
        std::vector<std::string> args{
            CHAOS_CXX_COMPILER, "-std=c++17", "-fsyntax-only",
            "-I", includeRoot, sourcePath,
        };
        std::vector<char *> argv;
        for (std::string &arg : args)
            argv.push_back(arg.data());
        argv.push_back(nullptr);
        execvp(argv[0], argv.data());
        _exit(127);
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR)
            return -1;
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

void checkPublicOnlyConsumerCompilation()
{
    TempDirectory temp;
    const fs::path source = temp.path / "public-consumer.cpp";
    const std::string sourceText =
        "#include \"chaos/tools/preset.h\"\n"
        "int main() {\n"
        "    const auto catalogue = chaos::tools::presetCatalogue();\n"
        "    chaos::tools::PresetRevision preset;\n"
        "    preset.catalogueVersion = chaos::tools::presetCatalogueVersion();\n"
        "    preset.presetId = \"consumer\";\n"
        "    preset.revision = 1;\n"
        "    preset.name = \"Consumer\";\n"
        "    preset.settings.resolution = 1;\n"
        "    const auto diagnostics = chaos::tools::validatePreset(preset);\n"
        "    const auto document = chaos::tools::decodePresetToml(\n"
        "        chaos::tools::exportPresetToml(preset));\n"
        "    return (!diagnostics.empty() || document.preset.presetId != \"consumer\"\n"
        "            || catalogue.size() != 7) ? 1 : 0;\n"
        "}\n";
    writeBytes(source, sourceText);
    const std::string includeRoot =
        std::string(CHAOS_TOOLS_SOURCE_DIR) + "/src/tools/include";
    const int status = runCompiler(source.string(), includeRoot);
    EXPECT_MSG(status == 0,
               "public-only consumer compiles with only the Tools public include root");
}

} // namespace

int main()
{
    try {
        checkCatalogueIndependent();
        checkTomlRoundTripAndStrictness();
        checkValidatePresetDirect();
        checkCatalogueValidationAgreement();
        checkStoreSaveGetListExport();
        checkIdempotentAndConflict();
        checkAtomicPublicationAndReadOnly();
        checkBackupAndRecovery();
        checkRealBaselineAndStoreSafety();
        checkExactRevisionReplay();
        checkPublicOnlyConsumerCompilation();
    } catch (const std::exception &error) {
        ++failures;
        std::cerr << "preset-test.cpp: exception: " << error.what() << '\n';
    }

    if (failures != 0) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "preset-test: all checks passed\n";
    return 0;
}
