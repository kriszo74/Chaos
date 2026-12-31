// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include "chaos/tools/case.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace chaos::tools {

// Version of the versioned preset interchange document (`format_version`) and
// of the deterministic preset operation reports.
inline constexpr int presetFormatVersion = 1;
inline constexpr int presetReportFormatVersion = 1;

// Hard bounds for exchange documents and identities.
inline constexpr std::size_t maxPresetDocumentBytes = 64u * 1024u;
inline constexpr std::size_t maxPresetIdBytes = 128;
inline constexpr std::size_t maxPresetNameBytes = 256;

enum class ParameterType { Real, Integer, Boolean, Choice };
enum class ParameterScope { Simulation, Pacing, Observation };

struct FiniteRealSet
{
    std::vector<double> values;
};

struct NonNegativeFiniteReal
{
};

struct FiniteIntegerSet
{
    std::vector<int> values;
};

struct BooleanDomain
{
};

struct FiniteStringSet
{
    std::vector<std::string> values;
};

using ParameterValue = std::variant<double, int, bool, std::string>;
using ParameterDomain = std::variant<FiniteRealSet, NonNegativeFiniteReal, FiniteIntegerSet,
                                     BooleanDomain, FiniteStringSet>;

// Tools-owned typed catalogue record derived from accepted Simulation D1
// parameterDefinitions(). Values are typed and the declared type matches the
// active domain alternative.
struct ParameterDefinition
{
    std::string key;
    ParameterType type = ParameterType::Real;
    std::string unit;
    ParameterDomain domain;
    ParameterScope scope = ParameterScope::Simulation;
    std::string catalogueVersion;
    ParameterValue shippedValue;
    ParameterValue fallbackValue;
};

// Returns the seven preset-eligible parameter definitions in stable order:
// av, resolution, alternating_existence, visible_phase_duration,
// imperceptible_phase_duration, frame_handling, complementary_display.
std::vector<ParameterDefinition> presetCatalogue();

// Returns the authoritative catalogue version supported by this Tools build.
std::string presetCatalogueVersion();

// Complete effective setting values of one immutable preset revision. The
// explicit baseline resolution 1 is representable alongside the offered
// catalogue domain {2,5,10}; preview, palette, camera, frame and widget state
// are intentionally excluded.
struct PresetSettings
{
    double av = 0.0;
    int resolution = 1;
    bool alternatingExistence = false;
    double visiblePhaseDuration = 1.0;
    double imperceptiblePhaseDuration = 1.0;
    FrameHandling frameHandling = FrameHandling::Drop;
    bool complementaryDisplay = false;
};

bool operator==(const PresetSettings &left, const PresetSettings &right);
bool operator!=(const PresetSettings &left, const PresetSettings &right);

// One complete immutable preset revision. `revision` must be positive.
struct PresetRevision
{
    int formatVersion = presetFormatVersion;
    std::string catalogueVersion;
    std::string presetId;
    std::int64_t revision = 0;
    std::string name;
    PresetSettings settings;
};

bool operator==(const PresetRevision &left, const PresetRevision &right);
bool operator!=(const PresetRevision &left, const PresetRevision &right);

// Validates the complete record (identity, versions and effective settings).
// Empty diagnostics means valid.
std::vector<Diagnostic> validatePreset(const PresetRevision &preset);

struct PresetDocumentResult
{
    PresetRevision preset;
    std::vector<Diagnostic> diagnostics;
};

// Strictly decodes a bounded versioned TOML preset document. All required
// fields must be present with the exact TOML type; comments and key order do
// not affect the decoded content. The preset is empty whenever diagnostics are
// non-empty.
PresetDocumentResult decodePresetToml(std::string_view bytes);

// Serializes a canonical versioned TOML document (fixed key order and trailing
// newline). Returns an empty string if the record does not validate.
std::string exportPresetToml(const PresetRevision &preset);

struct PresetSaveResult
{
    bool inserted = false;
    bool idempotent = false;
    PresetRevision preset;
    std::vector<Diagnostic> diagnostics;
};

struct PresetExportResult
{
    std::string toml;
    std::vector<Diagnostic> diagnostics;
};

struct PresetGetResult
{
    PresetRevision preset;
    std::vector<Diagnostic> diagnostics;
};

struct PresetListResult
{
    std::vector<PresetRevision> revisions;
    std::vector<Diagnostic> diagnostics;
};

struct PresetBackupResult
{
    bool ok = false;
    std::size_t revisions = 0;
    std::vector<Diagnostic> diagnostics;
};

struct PresetStoreOpenResult;
struct PresetReplayResult;

// Opaque move-only owner of an explicit local SQLite preset store. Storage and
// parser internals are never exposed through this handle.
class PresetStore
{
public:
    PresetStore();
    ~PresetStore();
    PresetStore(PresetStore &&other) noexcept;
    PresetStore &operator=(PresetStore &&other) noexcept;
    PresetStore(const PresetStore &) = delete;
    PresetStore &operator=(const PresetStore &) = delete;

    bool isOpen() const;

private:
    struct Impl;
    explicit PresetStore(std::unique_ptr<Impl> impl);
    std::unique_ptr<Impl> impl_;

    friend PresetSaveResult saveRevision(PresetStore &store, const PresetRevision &preset);
    friend PresetSaveResult importRevision(PresetStore &store, std::string_view bytes);
    friend PresetExportResult exportRevision(const PresetStore &store,
                                             const std::string &presetId,
                                             std::int64_t revision);
    friend PresetGetResult getRevision(const PresetStore &store,
                                       const std::string &presetId,
                                       std::int64_t revision);
    friend PresetListResult listRevisions(const PresetStore &store,
                                          const std::string &presetId);
    friend PresetBackupResult backupStore(const PresetStore &store,
                                          const std::string &destinationPath);
    friend PresetReplayResult replayRevision(const PresetStore &store,
                                             const std::string &presetId,
                                             std::int64_t revision,
                                             const Scenario &scenario);
    friend PresetStoreOpenResult openPresetStore(const std::string &path);
};

struct PresetStoreOpenResult
{
    std::optional<PresetStore> store;
    std::vector<Diagnostic> diagnostics;
};

// Opens or creates an explicit SQLite store at `path`. Opening an existing
// read-only store succeeds for reads; write operations then report read-only.
PresetStoreOpenResult openPresetStore(const std::string &path);

// Validates the full record before any database write, then publishes the
// revision atomically in one transaction. Re-saving identical decoded content
// under the same (presetId, revision) is idempotent; different content is a
// conflict and never overwrites the stored revision.
PresetSaveResult saveRevision(PresetStore &store, const PresetRevision &preset);

// Strictly decodes and validates a versioned TOML document before any database
// write, then performs the same atomic immutable publication as saveRevision.
PresetSaveResult importRevision(PresetStore &store, std::string_view bytes);

// Returns canonical TOML for an exact stored revision, or a diagnostic when it
// is missing.
PresetExportResult exportRevision(const PresetStore &store,
                                  const std::string &presetId,
                                  std::int64_t revision);

// Returns one exact stored revision, or a diagnostic when it is missing.
PresetGetResult getRevision(const PresetStore &store,
                            const std::string &presetId,
                            std::int64_t revision);

// Lists stored revisions ordered by preset id then revision. An empty
// `presetId` lists every stored identity.
PresetListResult listRevisions(const PresetStore &store,
                               const std::string &presetId = std::string());

// Makes a consistent SQLite backup copy at an explicit destination path and
// verifies that the destination opens as a store.
PresetBackupResult backupStore(const PresetStore &store,
                               const std::string &destinationPath);

// Result of replaying one explicit scenario against an exact stored revision.
// The revision supplies effective initial settings and frame handling; the
// scenario supplies case id, drive mode and ordered operations.
struct PresetReplayResult
{
    PresetRevision preset;
    ScenarioResult scenario;
    std::vector<Diagnostic> diagnostics;
};

// Replays the exact stored revision on fresh simulation state. Missing
// revisions and invalid scenarios return diagnostics instead of a report.
PresetReplayResult replayRevision(const PresetStore &store,
                                  const std::string &presetId,
                                  std::int64_t revision,
                                  const Scenario &scenario);

} // namespace chaos::tools
