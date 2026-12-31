// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
// Minimal stable SQLite 3 C API declarations used only by Tools internals.
// The host may provide only the versioned runtime library (libsqlite3.so.0)
// without development headers; this file mirrors the documented stable C ABI
// subset used by the preset store. Never include sqlite3.h from public Tools
// headers.
#pragma once

#include <cstdint>

extern "C" {

typedef struct sqlite3 sqlite3;
typedef struct sqlite3_stmt sqlite3_stmt;
typedef struct sqlite3_backup sqlite3_backup;
typedef long long sqlite3_int64;
typedef void (*sqlite3_destructor_type)(void *);

inline constexpr int SQLITE_OK = 0;
inline constexpr int SQLITE_ERROR = 1;
inline constexpr int SQLITE_BUSY = 5;
inline constexpr int SQLITE_LOCKED = 6;
inline constexpr int SQLITE_READONLY = 8;
inline constexpr int SQLITE_CONSTRAINT = 19;
inline constexpr int SQLITE_ROW = 100;
inline constexpr int SQLITE_DONE = 101;

inline constexpr int SQLITE_OPEN_READONLY = 0x00000001;
inline constexpr int SQLITE_OPEN_READWRITE = 0x00000002;
inline constexpr int SQLITE_OPEN_CREATE = 0x00000004;

inline constexpr int SQLITE_INTEGER = 1;
inline constexpr int SQLITE_FLOAT = 2;
inline constexpr int SQLITE_TEXT = 3;
inline constexpr int SQLITE_BLOB = 4;
inline constexpr int SQLITE_NULL = 5;

int sqlite3_open_v2(const char *filename, sqlite3 **ppDb, int flags,
                    const char *zVfs);
int sqlite3_close_v2(sqlite3 *db);
const char *sqlite3_errmsg(sqlite3 *db);
int sqlite3_busy_timeout(sqlite3 *db, int milliseconds);
int sqlite3_exec(sqlite3 *db, const char *sql,
                 int (*callback)(void *, int, char **, char **), void *arg,
                 char **errmsg);
void sqlite3_free(void *pointer);

int sqlite3_prepare_v2(sqlite3 *db, const char *sql, int bytes,
                       sqlite3_stmt **statement, const char **tail);
int sqlite3_step(sqlite3_stmt *statement);
int sqlite3_finalize(sqlite3_stmt *statement);
int sqlite3_reset(sqlite3_stmt *statement);
int sqlite3_clear_bindings(sqlite3_stmt *statement);
int sqlite3_changes(sqlite3 *db);

int sqlite3_bind_text(sqlite3_stmt *statement, int index, const char *text,
                      int bytes, sqlite3_destructor_type destructor);
int sqlite3_bind_int(sqlite3_stmt *statement, int index, int value);
int sqlite3_bind_int64(sqlite3_stmt *statement, int index, sqlite3_int64 value);

int sqlite3_column_count(sqlite3_stmt *statement);
int sqlite3_column_type(sqlite3_stmt *statement, int column);
int sqlite3_column_int(sqlite3_stmt *statement, int column);
sqlite3_int64 sqlite3_column_int64(sqlite3_stmt *statement, int column);
const unsigned char *sqlite3_column_text(sqlite3_stmt *statement, int column);
int sqlite3_column_bytes(sqlite3_stmt *statement, int column);

sqlite3_backup *sqlite3_backup_init(sqlite3 *destination, const char *destinationName,
                                    sqlite3 *source, const char *sourceName);
int sqlite3_backup_step(sqlite3_backup *backup, int pages);
int sqlite3_backup_finish(sqlite3_backup *backup);

} // extern "C"
