// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/tools/preset.h"

#include "preset_model.h"
#include "shared.h"
#include "sqlite_api.h"
#include "toml.h"

#include <charconv>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace chaos::tools {
namespace {

sqlite3_destructor_type transientDestructor()
{
    return reinterpret_cast<sqlite3_destructor_type>(
        static_cast<std::intptr_t>(-1));
}

Diagnostic storeDiagnostic(const char *code)
{
    return Diagnostic{"store", code};
}

bool isReadOnlyCode(int code)
{
    return (code & 0xFF) == SQLITE_READONLY;
}

Diagnostic mapSqliteError(int code)
{
    if (isReadOnlyCode(code))
        return storeDiagnostic("read-only");
    return storeDiagnostic("io-error");
}

bool executeSql(sqlite3 *db, const char *sql, int &code)
{
    char *message = nullptr;
    code = sqlite3_exec(db, sql, nullptr, nullptr, &message);
    if (message)
        sqlite3_free(message);
    return code == SQLITE_OK;
}

bool createPresetSchema(sqlite3 *db, int &code)
{
    if (!executeSql(db, "BEGIN IMMEDIATE", code))
        return false;
    const char *schema =
        "CREATE TABLE preset_revisions ("
        "preset_id TEXT NOT NULL,"
        "revision INTEGER NOT NULL,"
        "format_version INTEGER NOT NULL,"
        "catalogue_version TEXT NOT NULL,"
        "name TEXT NOT NULL,"
        "PRIMARY KEY (preset_id, revision));"
        "CREATE TABLE preset_values ("
        "preset_id TEXT NOT NULL,"
        "revision INTEGER NOT NULL,"
        "key TEXT NOT NULL,"
        "value_type TEXT NOT NULL,"
        "value_text TEXT NOT NULL,"
        "PRIMARY KEY (preset_id, revision, key),"
        "FOREIGN KEY (preset_id, revision) "
        "REFERENCES preset_revisions (preset_id, revision));";
    const auto rollback = [&]() {
        int ignored = SQLITE_OK;
        executeSql(db, "ROLLBACK", ignored);
    };
    if (!executeSql(db, schema, code)) {
        rollback();
        return false;
    }
    if (!executeSql(db, "COMMIT", code)) {
        rollback();
        return false;
    }
    return true;
}

struct Statement
{
    sqlite3_stmt *statement = nullptr;

    ~Statement()
    {
        if (statement)
            sqlite3_finalize(statement);
    }

    Statement() = default;
    Statement(const Statement &) = delete;
    Statement &operator=(const Statement &) = delete;

    bool prepare(sqlite3 *db, const char *sql, int &code)
    {
        code = sqlite3_prepare_v2(db, sql, -1, &statement, nullptr);
        return code == SQLITE_OK;
    }
};

bool bindText(sqlite3_stmt *statement, int index, const std::string &value)
{
    return sqlite3_bind_text(statement, index, value.data(),
                             static_cast<int>(value.size()),
                             transientDestructor()) == SQLITE_OK;
}

bool bindInt64(sqlite3_stmt *statement, int index, std::int64_t value)
{
    return sqlite3_bind_int64(statement, index,
                              static_cast<sqlite3_int64>(value)) == SQLITE_OK;
}

std::string columnText(sqlite3_stmt *statement, int column)
{
    const unsigned char *text = sqlite3_column_text(statement, column);
    const int bytes = sqlite3_column_bytes(statement, column);
    if (!text || bytes <= 0)
        return std::string();
    return std::string(reinterpret_cast<const char *>(text),
                       static_cast<std::size_t>(bytes));
}

bool encodeSettingValue(const PresetSettings &settings, std::size_t index,
                        std::string &type, std::string &text)
{
    const std::string key = detail::presetSettingKey(index);
    if (key == "av") {
        type = "real";
        return detail::formatPresetReal(settings.av, text);
    }
    if (key == "resolution") {
        type = "integer";
        text = std::to_string(settings.resolution);
        return true;
    }
    if (key == "alternating_existence") {
        type = "boolean";
        text = settings.alternatingExistence ? "true" : "false";
        return true;
    }
    if (key == "visible_phase_duration") {
        type = "real";
        return detail::formatPresetReal(settings.visiblePhaseDuration, text);
    }
    if (key == "imperceptible_phase_duration") {
        type = "real";
        return detail::formatPresetReal(settings.imperceptiblePhaseDuration, text);
    }
    if (key == "frame_handling") {
        type = "string";
        text = settings.frameHandling == FrameHandling::Drop ? "drop" : "slowdown";
        return true;
    }
    if (key == "complementary_display") {
        type = "boolean";
        text = settings.complementaryDisplay ? "true" : "false";
        return true;
    }
    return false;
}

bool decodeSettingValue(const std::string &key, const std::string &type,
                        const std::string &text, PresetSettings &settings)
{
    if (key == "av") {
        if (type != "real")
            return false;
        return detail::parsePresetReal(text, settings.av);
    }
    if (key == "resolution") {
        if (type != "integer")
            return false;
        std::int64_t value = 0;
        const char *first = text.data();
        const char *last = first + text.size();
        const auto parsed = std::from_chars(first, last, value);
        if (parsed.ec != std::errc{} || parsed.ptr != last || value < -2147483648LL ||
            value > 2147483647LL)
            return false;
        settings.resolution = static_cast<int>(value);
        return true;
    }
    if (key == "alternating_existence") {
        if (type != "boolean")
            return false;
        if (text == "true")
            settings.alternatingExistence = true;
        else if (text == "false")
            settings.alternatingExistence = false;
        else
            return false;
        return true;
    }
    if (key == "visible_phase_duration") {
        if (type != "real")
            return false;
        return detail::parsePresetReal(text, settings.visiblePhaseDuration);
    }
    if (key == "imperceptible_phase_duration") {
        if (type != "real")
            return false;
        return detail::parsePresetReal(text, settings.imperceptiblePhaseDuration);
    }
    if (key == "frame_handling") {
        if (type != "string")
            return false;
        if (text == "drop")
            settings.frameHandling = FrameHandling::Drop;
        else if (text == "slowdown")
            settings.frameHandling = FrameHandling::Slowdown;
        else
            return false;
        return true;
    }
    if (key == "complementary_display") {
        if (type != "boolean")
            return false;
        if (text == "true")
            settings.complementaryDisplay = true;
        else if (text == "false")
            settings.complementaryDisplay = false;
        else
            return false;
        return true;
    }
    return false;
}

enum class LoadStatus { Ok, Missing, Error };

LoadStatus loadRevision(sqlite3 *db, const std::string &presetId,
                        std::int64_t revision, PresetRevision &out,
                        Diagnostic &diagnostic)
{
    if (!db) {
        diagnostic = storeDiagnostic("io-error");
        return LoadStatus::Error;
    }
    int code = SQLITE_OK;
    Statement header;
    if (!header.prepare(db,
                        "SELECT format_version, catalogue_version, name "
                        "FROM preset_revisions WHERE preset_id = ?1 AND revision = ?2",
                        code)) {
        diagnostic = mapSqliteError(code);
        return LoadStatus::Error;
    }
    if (!bindText(header.statement, 1, presetId) ||
        !bindInt64(header.statement, 2, revision)) {
        diagnostic = storeDiagnostic("io-error");
        return LoadStatus::Error;
    }
    code = sqlite3_step(header.statement);
    if (code == SQLITE_DONE) {
        diagnostic = Diagnostic{"revision", "missing-revision"};
        return LoadStatus::Missing;
    }
    if (code != SQLITE_ROW) {
        diagnostic = mapSqliteError(code);
        return LoadStatus::Error;
    }
    if (sqlite3_column_type(header.statement, 0) != SQLITE_INTEGER ||
        sqlite3_column_type(header.statement, 1) != SQLITE_TEXT ||
        sqlite3_column_type(header.statement, 2) != SQLITE_TEXT) {
        diagnostic = storeDiagnostic("io-error");
        return LoadStatus::Error;
    }
    PresetRevision loaded;
    loaded.formatVersion = static_cast<int>(sqlite3_column_int(header.statement, 0));
    loaded.catalogueVersion = columnText(header.statement, 1);
    loaded.name = columnText(header.statement, 2);
    loaded.presetId = presetId;
    loaded.revision = revision;
    sqlite3_finalize(header.statement);
    header.statement = nullptr;

    Statement values;
    if (!values.prepare(db,
                        "SELECT key, value_type, value_text FROM preset_values "
                        "WHERE preset_id = ?1 AND revision = ?2",
                        code)) {
        diagnostic = mapSqliteError(code);
        return LoadStatus::Error;
    }
    if (!bindText(values.statement, 1, presetId) ||
        !bindInt64(values.statement, 2, revision)) {
        diagnostic = storeDiagnostic("io-error");
        return LoadStatus::Error;
    }
    std::size_t valueCount = 0;
    while (true) {
        code = sqlite3_step(values.statement);
        if (code == SQLITE_DONE)
            break;
        if (code != SQLITE_ROW) {
            diagnostic = mapSqliteError(code);
            return LoadStatus::Error;
        }
        if (sqlite3_column_type(values.statement, 0) != SQLITE_TEXT ||
            sqlite3_column_type(values.statement, 1) != SQLITE_TEXT ||
            sqlite3_column_type(values.statement, 2) != SQLITE_TEXT) {
            diagnostic = storeDiagnostic("io-error");
            return LoadStatus::Error;
        }
        const std::string key = columnText(values.statement, 0);
        const std::string type = columnText(values.statement, 1);
        const std::string text = columnText(values.statement, 2);
        if (!decodeSettingValue(key, type, text, loaded.settings)) {
            diagnostic = storeDiagnostic("io-error");
            return LoadStatus::Error;
        }
        ++valueCount;
    }
    if (valueCount != detail::presetSettingKeyCount ||
        !detail::validatePresetRevision(loaded).empty()) {
        diagnostic = storeDiagnostic("io-error");
        return LoadStatus::Error;
    }
    out = std::move(loaded);
    return LoadStatus::Ok;
}

bool insertRevision(sqlite3 *db, const PresetRevision &preset, int &code)
{
    code = SQLITE_OK;
    Statement header;
    if (!header.prepare(db,
                        "INSERT INTO preset_revisions "
                        "(preset_id, revision, format_version, catalogue_version, name) "
                        "VALUES (?1, ?2, ?3, ?4, ?5)",
                        code))
        return false;
    if (!bindText(header.statement, 1, preset.presetId) ||
        !bindInt64(header.statement, 2, preset.revision) ||
        sqlite3_bind_int(header.statement, 3, preset.formatVersion) != SQLITE_OK ||
        !bindText(header.statement, 4, preset.catalogueVersion) ||
        !bindText(header.statement, 5, preset.name)) {
        code = SQLITE_ERROR;
        return false;
    }
    code = sqlite3_step(header.statement);
    if (code != SQLITE_DONE)
        return false;

    Statement value;
    if (!value.prepare(db,
                       "INSERT INTO preset_values "
                       "(preset_id, revision, key, value_type, value_text) "
                       "VALUES (?1, ?2, ?3, ?4, ?5)",
                       code))
        return false;
    for (std::size_t index = 0; index < detail::presetSettingKeyCount; ++index) {
        std::string type;
        std::string text;
        if (!encodeSettingValue(preset.settings, index, type, text)) {
            code = SQLITE_ERROR;
            return false;
        }
        if (!bindText(value.statement, 1, preset.presetId) ||
            !bindInt64(value.statement, 2, preset.revision) ||
            !bindText(value.statement, 3, detail::presetSettingKey(index)) ||
            !bindText(value.statement, 4, type) ||
            !bindText(value.statement, 5, text)) {
            code = SQLITE_ERROR;
            return false;
        }
        code = sqlite3_step(value.statement);
        if (code != SQLITE_DONE)
            return false;
        sqlite3_reset(value.statement);
        sqlite3_clear_bindings(value.statement);
    }
    return true;
}

} // namespace

struct PresetStore::Impl
{
    sqlite3 *db = nullptr;
    bool readOnly = false;
    std::string path;

    ~Impl()
    {
        if (db)
            sqlite3_close_v2(db);
    }
};

PresetStore::PresetStore() = default;
PresetStore::PresetStore(std::unique_ptr<Impl> impl) : impl_(std::move(impl)) {}
PresetStore::~PresetStore() = default;
PresetStore::PresetStore(PresetStore &&other) noexcept = default;
PresetStore &PresetStore::operator=(PresetStore &&other) noexcept = default;

bool PresetStore::isOpen() const
{
    return impl_ && impl_->db != nullptr;
}

PresetStoreOpenResult openPresetStore(const std::string &path)
{
    PresetStoreOpenResult result;
    if (path.empty()) {
        result.diagnostics.push_back(storeDiagnostic("io-error"));
        return result;
    }

    std::error_code fileError;
    const bool existed = std::filesystem::exists(path, fileError);
    if (fileError) {
        result.diagnostics.push_back(storeDiagnostic("io-error"));
        return result;
    }

    sqlite3 *db = nullptr;
    bool readOnly = false;
    int code = SQLITE_OK;
    if (existed) {
        code = sqlite3_open_v2(path.c_str(), &db, SQLITE_OPEN_READWRITE, nullptr);
        if (code != SQLITE_OK) {
            if (db) {
                sqlite3_close_v2(db);
                db = nullptr;
            }
            code = sqlite3_open_v2(path.c_str(), &db, SQLITE_OPEN_READONLY, nullptr);
            if (code != SQLITE_OK) {
                if (db)
                    sqlite3_close_v2(db);
                result.diagnostics.push_back(storeDiagnostic("io-error"));
                return result;
            }
            readOnly = true;
        }
    } else {
        code = sqlite3_open_v2(path.c_str(), &db,
                               SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
        if (code != SQLITE_OK) {
            if (db)
                sqlite3_close_v2(db);
            result.diagnostics.push_back(storeDiagnostic("io-error"));
            return result;
        }
    }
    sqlite3_busy_timeout(db, 5000);
    code = SQLITE_OK;
    if (!executeSql(db, "PRAGMA foreign_keys = ON", code)) {
        const Diagnostic diagnostic = mapSqliteError(code);
        sqlite3_close_v2(db);
        result.diagnostics.push_back(diagnostic);
        return result;
    }
    if (!existed) {
        if (!createPresetSchema(db, code)) {
            const Diagnostic diagnostic = mapSqliteError(code);
            sqlite3_close_v2(db);
            std::remove(path.c_str());
            std::remove((path + "-journal").c_str());
            result.diagnostics.push_back(diagnostic);
            return result;
        }
    } else {
        // Existing paths are never mutated with DDL; verify the required
        // tables exist so an empty/non-store file stays byte-identical.
        Statement revisions;
        Statement values;
        if (!revisions.prepare(db, "SELECT 1 FROM preset_revisions LIMIT 1", code) ||
            !values.prepare(db, "SELECT 1 FROM preset_values LIMIT 1", code)) {
            const Diagnostic diagnostic = mapSqliteError(code);
            sqlite3_close_v2(db);
            result.diagnostics.push_back(diagnostic);
            return result;
        }
    }

    auto impl = std::unique_ptr<PresetStore::Impl>(new PresetStore::Impl());
    impl->db = db;
    impl->readOnly = readOnly;
    impl->path = path;
    result.store.emplace(PresetStore(std::move(impl)));
    return result;
}

PresetSaveResult saveRevision(PresetStore &store, const PresetRevision &preset)
{
    PresetSaveResult result;
    result.preset = preset;
    result.diagnostics = detail::validatePresetRevision(preset);
    if (!result.diagnostics.empty())
        return result;
    if (!store.impl_ || !store.impl_->db) {
        result.diagnostics.push_back(storeDiagnostic("io-error"));
        return result;
    }
    PresetStore::Impl &impl = *store.impl_;
    if (impl.readOnly) {
        result.diagnostics.push_back(storeDiagnostic("read-only"));
        return result;
    }

    int code = SQLITE_OK;
    if (!executeSql(impl.db, "BEGIN IMMEDIATE", code)) {
        result.diagnostics.push_back(mapSqliteError(code));
        return result;
    }
    const auto rollback = [&]() {
        int ignored = SQLITE_OK;
        executeSql(impl.db, "ROLLBACK", ignored);
    };

    PresetRevision existing;
    Diagnostic loadDiagnostic;
    const LoadStatus status =
        loadRevision(impl.db, preset.presetId, preset.revision, existing, loadDiagnostic);
    if (status == LoadStatus::Error) {
        rollback();
        result.diagnostics.push_back(loadDiagnostic);
        return result;
    }
    if (status == LoadStatus::Ok) {
        rollback();
        if (detail::equalPresetRevision(existing, preset)) {
            result.idempotent = true;
            result.preset = existing;
            return result;
        }
        result.diagnostics.push_back(Diagnostic{"revision", "conflict"});
        return result;
    }

    if (!insertRevision(impl.db, preset, code)) {
        rollback();
        result.diagnostics.push_back(mapSqliteError(code));
        return result;
    }
    if (!executeSql(impl.db, "COMMIT", code)) {
        rollback();
        result.diagnostics.push_back(mapSqliteError(code));
        return result;
    }
    result.inserted = true;
    return result;
}

PresetSaveResult importRevision(PresetStore &store, std::string_view bytes)
{
    const PresetDocumentResult document = detail::decodeTomlPreset(bytes);
    if (!document.diagnostics.empty()) {
        PresetSaveResult result;
        result.preset = document.preset;
        result.diagnostics = document.diagnostics;
        return result;
    }
    return saveRevision(store, document.preset);
}

PresetGetResult getRevision(const PresetStore &store, const std::string &presetId,
                            std::int64_t revision)
{
    PresetGetResult result;
    if (!store.impl_ || !store.impl_->db) {
        result.diagnostics.push_back(storeDiagnostic("io-error"));
        return result;
    }
    const std::string idError =
        detail::presetIdentityErrorCode(presetId, maxPresetIdBytes);
    if (!idError.empty()) {
        result.diagnostics.push_back(Diagnostic{"preset_id", idError});
        return result;
    }
    if (revision <= 0) {
        result.diagnostics.push_back(Diagnostic{"revision", "invalid-value"});
        return result;
    }
    Diagnostic diagnostic;
    const LoadStatus status =
        loadRevision(store.impl_->db, presetId, revision, result.preset, diagnostic);
    if (status != LoadStatus::Ok)
        result.diagnostics.push_back(diagnostic);
    return result;
}

PresetExportResult exportRevision(const PresetStore &store, const std::string &presetId,
                                  std::int64_t revision)
{
    PresetExportResult result;
    const PresetGetResult found = getRevision(store, presetId, revision);
    result.diagnostics = found.diagnostics;
    if (!result.diagnostics.empty())
        return result;
    result.toml = detail::encodeTomlPreset(found.preset);
    if (result.toml.empty())
        result.diagnostics.push_back(storeDiagnostic("io-error"));
    return result;
}

PresetListResult listRevisions(const PresetStore &store, const std::string &presetId)
{
    PresetListResult result;
    if (!store.impl_ || !store.impl_->db) {
        result.diagnostics.push_back(storeDiagnostic("io-error"));
        return result;
    }
    if (!presetId.empty()) {
        const std::string idError =
            detail::presetIdentityErrorCode(presetId, maxPresetIdBytes);
        if (!idError.empty()) {
            result.diagnostics.push_back(Diagnostic{"preset_id", idError});
            return result;
        }
    }
    sqlite3 *db = store.impl_->db;
    int code = SQLITE_OK;
    Statement query;
    const char *sql = presetId.empty()
                          ? "SELECT preset_id, revision FROM preset_revisions "
                            "ORDER BY preset_id ASC, revision ASC"
                          : "SELECT preset_id, revision FROM preset_revisions "
                            "WHERE preset_id = ?1 ORDER BY revision ASC";
    if (!query.prepare(db, sql, code)) {
        result.diagnostics.push_back(mapSqliteError(code));
        return result;
    }
    if (!presetId.empty() && !bindText(query.statement, 1, presetId)) {
        result.diagnostics.push_back(storeDiagnostic("io-error"));
        return result;
    }
    std::vector<std::pair<std::string, std::int64_t>> keys;
    while (true) {
        code = sqlite3_step(query.statement);
        if (code == SQLITE_DONE)
            break;
        if (code != SQLITE_ROW) {
            result.diagnostics.push_back(mapSqliteError(code));
            return result;
        }
        if (sqlite3_column_type(query.statement, 0) != SQLITE_TEXT ||
            sqlite3_column_type(query.statement, 1) != SQLITE_INTEGER) {
            result.diagnostics.push_back(storeDiagnostic("io-error"));
            return result;
        }
        keys.emplace_back(columnText(query.statement, 0),
                          sqlite3_column_int64(query.statement, 1));
    }
    for (const auto &key : keys) {
        PresetRevision revision;
        Diagnostic diagnostic;
        const LoadStatus status =
            loadRevision(db, key.first, key.second, revision, diagnostic);
        if (status != LoadStatus::Ok) {
            result.diagnostics.push_back(
                diagnostic.field == "store" ? diagnostic : storeDiagnostic("io-error"));
            return result;
        }
        result.revisions.push_back(std::move(revision));
    }
    return result;
}

PresetBackupResult backupStore(const PresetStore &store,
                               const std::string &destinationPath)
{
    PresetBackupResult result;
    if (!store.impl_ || !store.impl_->db) {
        result.diagnostics.push_back(storeDiagnostic("io-error"));
        return result;
    }
    if (destinationPath.empty() || destinationPath == store.impl_->path) {
        result.diagnostics.push_back(storeDiagnostic("io-error"));
        return result;
    }
    {
        const std::filesystem::path sourcePath(store.impl_->path);
        const std::filesystem::path destination(destinationPath);
        std::error_code canonicalError;
        const std::filesystem::path sourceCanonical =
            std::filesystem::weakly_canonical(sourcePath, canonicalError);
        const bool sourceCanonicalOk = !canonicalError;
        canonicalError.clear();
        const std::filesystem::path destinationCanonical =
            std::filesystem::weakly_canonical(destination, canonicalError);
        if (sourceCanonicalOk && !canonicalError &&
            sourceCanonical == destinationCanonical) {
            result.diagnostics.push_back(storeDiagnostic("io-error"));
            return result;
        }
        std::error_code existsError;
        const bool destinationExists =
            std::filesystem::exists(destination, existsError);
        if (!existsError && destinationExists) {
            std::error_code equivalentError;
            const bool equivalent =
                std::filesystem::equivalent(sourcePath, destination, equivalentError);
            if (!equivalentError && equivalent) {
                result.diagnostics.push_back(storeDiagnostic("io-error"));
                return result;
            }
        }
    }
    std::error_code fileError;
    std::string temporaryPath;
    for (int attempt = 0; attempt < 1024; ++attempt) {
        temporaryPath = destinationPath + ".backup-tmp";
        if (attempt > 0)
            temporaryPath += "." + std::to_string(attempt);
        if (!std::filesystem::exists(temporaryPath, fileError))
            break;
        temporaryPath.clear();
    }
    if (temporaryPath.empty()) {
        result.diagnostics.push_back(storeDiagnostic("io-error"));
        return result;
    }
    const auto discardTemporary = [&]() {
        std::remove(temporaryPath.c_str());
    };

    sqlite3 *destination = nullptr;
    int code = sqlite3_open_v2(temporaryPath.c_str(), &destination,
                               SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
    if (code != SQLITE_OK) {
        if (destination)
            sqlite3_close_v2(destination);
        discardTemporary();
        result.diagnostics.push_back(storeDiagnostic("io-error"));
        return result;
    }
    sqlite3_backup *backup =
        sqlite3_backup_init(destination, "main", store.impl_->db, "main");
    if (!backup) {
        sqlite3_close_v2(destination);
        discardTemporary();
        result.diagnostics.push_back(storeDiagnostic("io-error"));
        return result;
    }
    const int stepCode = sqlite3_backup_step(backup, -1);
    const int finishCode = sqlite3_backup_finish(backup);
    const int closeCode = sqlite3_close_v2(destination);
    if (stepCode != SQLITE_DONE || finishCode != SQLITE_OK ||
        closeCode != SQLITE_OK) {
        discardTemporary();
        result.diagnostics.push_back(storeDiagnostic("io-error"));
        return result;
    }

    // Verify the temporary copy opens as a store and matches every source
    // revision before atomically replacing the explicit destination.
    PresetStoreOpenResult opened = openPresetStore(temporaryPath);
    if (!opened.store || !opened.diagnostics.empty()) {
        opened.store.reset();
        discardTemporary();
        result.diagnostics.push_back(storeDiagnostic("io-error"));
        return result;
    }
    const PresetListResult sourceList = listRevisions(store);
    const PresetListResult destinationList = listRevisions(*opened.store);
    bool matches = sourceList.diagnostics.empty() &&
                   destinationList.diagnostics.empty() &&
                   sourceList.revisions.size() == destinationList.revisions.size();
    if (matches) {
        for (std::size_t index = 0; index < sourceList.revisions.size(); ++index) {
            if (!detail::equalPresetRevision(sourceList.revisions[index],
                                             destinationList.revisions[index])) {
                matches = false;
                break;
            }
        }
    }
    opened.store.reset();
    if (!matches) {
        discardTemporary();
        result.diagnostics.push_back(storeDiagnostic("io-error"));
        return result;
    }
    std::filesystem::rename(temporaryPath, destinationPath, fileError);
    if (fileError) {
        discardTemporary();
        result.diagnostics.push_back(storeDiagnostic("io-error"));
        return result;
    }
    result.ok = true;
    result.revisions = destinationList.revisions.size();
    return result;
}

} // namespace chaos::tools
