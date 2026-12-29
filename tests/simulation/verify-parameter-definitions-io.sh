#!/usr/bin/env bash
# Verifies the D1 parameterDefinitions() query is isolated from I/O:
# - the parameterDefinitions object has no undefined file/network I/O symbols
# - an isolated Qt-free public reader calls the query under strace and makes no
#   query-time file/network syscall between explicit query markers
set -euo pipefail

ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD_DIR="${1:-$ROOT/build/chaos-core}"
if [[ "$BUILD_DIR" != /* ]]; then
    BUILD_DIR="$ROOT/$BUILD_DIR"
fi

if [[ ! -d "$BUILD_DIR" ]]; then
    echo "verify-parameter-definitions-io: build directory not found: $BUILD_DIR" >&2
    echo "Build chaos-simulation first (for example build/chaos-core or build/space-view)." >&2
    exit 2
fi

for tool in nm strace python3 "${CXX:-c++}"; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "verify-parameter-definitions-io: required tool not found: $tool" >&2
        exit 2
    fi
done

OBJECT="$(find "$BUILD_DIR" -type f -path '*/CMakeFiles/chaos-simulation.dir/internal/parameters.cpp.o' -print -quit)"
ARCHIVE="$(find "$BUILD_DIR" -type f -name 'libchaos-simulation.a' -print -quit)"
if [[ -z "$OBJECT" || -z "$ARCHIVE" ]]; then
    echo "verify-parameter-definitions-io: build chaos-simulation in $BUILD_DIR first" >&2
    exit 2
fi

io_symbol_regex='^(open|open64|openat|openat64|creat|fopen|fopen64|freopen|fdopen|read|readv|pread|pread64|write|writev|pwrite|pwrite64|close|close_range|fclose|fflush|fread|fwrite|fgetc|fputc|fgets|fputs|puts|printf|fprintf|dprintf|vprintf|vfprintf|scanf|sscanf|socket|socketpair|connect|accept|accept4|bind|listen|send|sendto|sendmsg|recv|recvfrom|recvmsg|getaddrinfo|gethostbyname|stat|lstat|fstat|statx|access|faccessat|opendir|readdir|scandir|unlink|rename|mkdir|rmdir|chdir|getcwd|system|popen|fork|vfork|execve|execv|execl|posix_spawn|syscall)(@.*)?$|^_ZSt4(cout|cerr|clog|wcout|wcerr|wclog)$|basic_filebuf|basic_ifstream|basic_ofstream|basic_fstream'
NM_OUTPUT="$(nm -u "$OBJECT")"
IO_SYMBOLS="$(printf '%s\n' "$NM_OUTPUT" | awk '{print $NF}' | grep -E "$io_symbol_regex" || true)"
if [[ -n "$IO_SYMBOLS" ]]; then
    echo "FAIL: parameterDefinitions object references I/O symbols:" >&2
    echo "$IO_SYMBOLS" >&2
    exit 1
fi
echo "PASS: parameterDefinitions object has no I/O symbols"

TMP_DIR="$(mktemp -d "${TMPDIR:-/tmp}/chaos-parameter-io.XXXXXX")"
trap 'rm -rf "$TMP_DIR"' EXIT
READER_SRC="$TMP_DIR/reader.cpp"
READER_BIN="$TMP_DIR/reader"
TRACE="$TMP_DIR/strace.log"

cat > "$READER_SRC" <<'EOF'
#include "chaos/simulation/parameters.h"

#include <cstddef>
#include <unistd.h>

namespace {

void marker(const char *text)
{
    std::size_t remaining = 0;
    while (text[remaining] != '\0')
        ++remaining;
    const char *cursor = text;
    while (remaining > 0) {
        const ssize_t written = ::write(STDERR_FILENO, cursor, remaining);
        if (written <= 0)
            return;
        cursor += written;
        remaining -= static_cast<std::size_t>(written);
    }
}

} // namespace

int main()
{
    marker("CHAOS_PARAMETER_QUERY_BEGIN\n");
    const auto definitions = chaos::simulation::parameterDefinitions();
    marker("CHAOS_PARAMETER_QUERY_END\n");
    return definitions.size() == 7 ? 0 : 1;
}
EOF

"${CXX:-c++}" -std=c++17 \
    -I "$ROOT/src/simulation/include" \
    -I "$ROOT/src/simulation/values/include" \
    "$READER_SRC" "$ARCHIVE" -o "$READER_BIN"

strace -f -s 256 \
    -e trace=%file,%network,%process,read,readv,pread64,write,writev,pwrite64,close,close_range,fcntl,ioctl \
    -o "$TRACE" \
    "$READER_BIN" 2>/dev/null

python3 - "$TRACE" <<'PY'
import sys

trace_path = sys.argv[1]
with open(trace_path, encoding="utf-8", errors="replace") as trace_file:
    lines = trace_file.read().splitlines()

begin_token = "CHAOS_PARAMETER_QUERY_BEGIN"
end_token = "CHAOS_PARAMETER_QUERY_END"
begins = [index for index, line in enumerate(lines) if begin_token in line]
ends = [index for index, line in enumerate(lines) if end_token in line]
if len(begins) != 1 or len(ends) != 1 or ends[0] <= begins[0]:
    print(
        "FAIL: query markers not found exactly once in strace log "
        f"(begin={len(begins)}, end={len(ends)})",
        file=sys.stderr,
    )
    sys.exit(1)

window = lines[begins[0] + 1 : ends[0]]
if window:
    print("FAIL: query-time syscall(s) detected between markers:", file=sys.stderr)
    for line in window:
        print(f"  {line}", file=sys.stderr)
    sys.exit(1)
print("PASS: no query-time file/network I/O attempts")
PY

echo "Parameter definitions I/O isolation verification passed"
