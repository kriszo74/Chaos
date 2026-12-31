#!/usr/bin/env bash
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
# Automated shell checks for src/compile.sh, src/run-portable.sh, src/handoff.sh
# and the shared src/portable-config.sh helper.
set -euo pipefail

TEST_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
REPO="$(cd -- "$TEST_DIR/../.." && pwd -P)"
BASE="$(mktemp -d "${TMPDIR:-/tmp}/chaos-portable-scripts-test.XXXXXX")"

if [[ -f /tmp/chaos-binary-path ]]; then
    cp -p /tmp/chaos-binary-path "$BASE/saved-chaos-binary-path"
fi
cleanup() {
    if [[ -f "$BASE/saved-chaos-binary-path" ]]; then
        cp -p "$BASE/saved-chaos-binary-path" /tmp/chaos-binary-path
    else
        rm -f /tmp/chaos-binary-path
    fi
    rm -rf -- "$BASE"
}
trap cleanup EXIT

. "$REPO/src/portable-config.sh"

fail() {
    echo "FAIL: $*" >&2
    exit 1
}
assert_file_content() {
    [[ -f $1 ]] || fail "missing file $1"
    [[ $(cat "$1") == "$2" ]] || fail "unexpected content in $1: $(cat "$1")"
}
assert_grep() {
    grep -q -- "$1" "$2" || fail "missing '$1' in $2"
}
assert_not_grep() {
    ! grep -q -- "$1" "$2" || fail "unexpected '$1' in $2"
}

# --- Shared config key-set helper fixture matrix ---
mkdir -p "$BASE/config"
cat > "$BASE/config/left.toml" <<'EOF'
# comment line
frame_handling = "drop"

  preview_count   = 4
EOF
cat > "$BASE/config/equal_values.toml" <<'EOF'
frame_handling="slowdown" # inline comment
preview_count = 5
EOF
cat > "$BASE/config/added_key.toml" <<'EOF'
frame_handling = "drop"
preview_count = 4
resolution = 2
EOF
cat > "$BASE/config/removed_key.toml" <<'EOF'
frame_handling = "drop"
EOF
cat > "$BASE/config/quoted_key.toml" <<'EOF'
"frame_handling" = "drop"
'preview_count' = 5
EOF
config_key_sets_equal "$BASE/config/left.toml" "$BASE/config/equal_values.toml" ||
    fail "equal key sets should match"
config_key_sets_equal "$BASE/config/left.toml" "$BASE/config/quoted_key.toml" ||
    fail "quoted key sets should match"
config_key_sets_equal "$BASE/config/left.toml" "$BASE/config/added_key.toml" &&
    fail "added key should differ"
config_key_sets_equal "$BASE/config/left.toml" "$BASE/config/removed_key.toml" &&
    fail "removed key should differ"
config_key_sets_equal "$BASE/config/left.toml" "$BASE/config/missing.toml" &&
    fail "missing destination should differ"

# --- src/compile.sh successful-build commit record ---
mkdir -p "$BASE/cmakebin" "$BASE/compile-worktree"
cat > "$BASE/cmakebin/cmake" <<'EOF'
#!/usr/bin/env bash
mkdir -p build/space-view
if [[ " $* " == *" --build "* && ${FAKE_CMAKE_FAIL:-0} == 1 ]]; then
    exit 1
fi
exit 0
EOF
chmod +x "$BASE/cmakebin/cmake"
git init -q -b main "$BASE/compile-worktree"
git -C "$BASE/compile-worktree" config user.email test@example.com
git -C "$BASE/compile-worktree" config user.name Test
mkdir -p "$BASE/compile-worktree/src"
cp "$REPO/src/compile.sh" "$BASE/compile-worktree/src/compile.sh"
chmod +x "$BASE/compile-worktree/src/compile.sh"
git -C "$BASE/compile-worktree" add src/compile.sh
git -C "$BASE/compile-worktree" commit -qm initial
first_head=$(git -C "$BASE/compile-worktree" rev-parse HEAD)
PATH="$BASE/cmakebin:$PATH" "$BASE/compile-worktree/src/compile.sh" ||
    fail "compile.sh success path failed"
assert_file_content "$BASE/compile-worktree/build/space-view/chaos.build-commit" "$first_head"
printf 'second\n' > "$BASE/compile-worktree/second.txt"
git -C "$BASE/compile-worktree" add second.txt
git -C "$BASE/compile-worktree" commit -qm second
second_head=$(git -C "$BASE/compile-worktree" rev-parse HEAD)
if PATH="$BASE/cmakebin:$PATH" FAKE_CMAKE_FAIL=1 "$BASE/compile-worktree/src/compile.sh" >/dev/null 2>&1; then
    fail "compile.sh failure path should exit non-zero"
fi
assert_file_content "$BASE/compile-worktree/build/space-view/chaos.build-commit" "$first_head"
PATH="$BASE/cmakebin:$PATH" "$BASE/compile-worktree/src/compile.sh" ||
    fail "compile.sh second success path failed"
assert_file_content "$BASE/compile-worktree/build/space-view/chaos.build-commit" "$second_head"

# --- Fake SSH and SCP for launcher and handoff tests ---
mkdir -p "$BASE/fakebin" "$BASE/home"
export HOME="$BASE/home"
export HARNESS_LOG="$BASE/run.log"
cat > "$BASE/fakebin/ssh" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
if [[ -n ${FAKE_SSH_LOG:-} ]]; then
    printf 'ssh' >> "$FAKE_SSH_LOG"
    printf ' %q' "$@" >> "$FAKE_SSH_LOG"
    printf '\n' >> "$FAKE_SSH_LOG"
fi
while [[ $# -gt 0 ]]; do
    case $1 in
        -o) shift 2 ;;
        -*) shift ;;
        *) break ;;
    esac
done
host=$1
shift
if [[ -n ${FAKE_SSH_FAIL:-} ]]; then
    echo "ssh: connect to host $host port 22: Connection timed out" >&2
    exit 255
fi
exec bash -c "$*"
EOF
chmod +x "$BASE/fakebin/ssh"
cat > "$BASE/fakebin/scp" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
if [[ -n ${FAKE_SCP_LOG:-} ]]; then
    printf 'scp' >> "$FAKE_SCP_LOG"
    printf ' %q' "$@" >> "$FAKE_SCP_LOG"
    printf '\n' >> "$FAKE_SCP_LOG"
fi
args=()
while [[ $# -gt 0 ]]; do
    case $1 in
        -o) shift 2 ;;
        -*) shift ;;
        *) args+=("$1"); shift ;;
    esac
done
dest="${args[-1]}"
unset 'args[-1]'
dest_path="${dest#*:}"
if [[ $dest_path != /* ]]; then
    dest_path="$HOME/$dest_path"
fi
copy_source() {
    local src=$1 target=$2
    if [[ $src == *:* ]]; then
        src="${src#*:}"
        if [[ $src != /* ]]; then
            src="$HOME/$src"
        fi
    fi
    if [[ -n ${FAKE_SCP_CORRUPT:-} ]]; then
        printf 'corrupt' > "$target"
    else
        cp -p -- "$src" "$target"
    fi
}
if [[ ${#args[@]} -eq 1 && ! -d $dest_path ]]; then
    copy_source "${args[0]}" "$dest_path"
else
    if [[ ! -d $dest_path ]]; then
        echo "scp: destination is not a directory: $dest_path" >&2
        exit 1
    fi
    for src in "${args[@]}"; do
        copy_source "$src" "$dest_path/$(basename -- "${src#*:}")"
    done
fi
EOF
chmod +x "$BASE/fakebin/scp"
export PATH="$BASE/fakebin:$PATH"
export FAKE_SSH_LOG="$BASE/ssh.log"
export FAKE_SCP_LOG="$BASE/scp.log"

# --- Real temp git repo with main and feature worktrees ---
mkdir -p "$BASE/source"
git init -q -b main "$BASE/source/Chaos"
git -C "$BASE/source/Chaos" config user.email harness@example.com
git -C "$BASE/source/Chaos" config user.name Harness
mkdir -p "$BASE/source/Chaos/src" "$BASE/source/Chaos/build/space-view"
cat > "$BASE/source/Chaos/src/config.toml" <<'EOF'
frame_handling = "drop"
preview_count = 4
EOF
cat > "$BASE/source/Chaos/src/compile.sh" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
printf 'compiled\n' > compiled-marker
cat > build/space-view/chaos <<'BIN'
#!/usr/bin/env bash
printf 'main-compiled\n' > "$HARNESS_LOG"
printf 'ARG=%s\n' "$*" >> "$HARNESS_LOG"
BIN
chmod +x build/space-view/chaos
git rev-parse HEAD > build/space-view/chaos.build-commit
EOF
chmod +x "$BASE/source/Chaos/src/compile.sh"
cat > "$BASE/source/Chaos/build/space-view/chaos" <<'EOF'
#!/usr/bin/env bash
printf 'main-existing\n' > "$HARNESS_LOG"
printf 'ARG=%s\n' "$*" >> "$HARNESS_LOG"
EOF
chmod +x "$BASE/source/Chaos/build/space-view/chaos"
git -C "$BASE/source/Chaos" add src
git -C "$BASE/source/Chaos" commit -qm main
MAIN="$BASE/source/Chaos"
git -C "$MAIN" rev-parse HEAD > "$MAIN/build/space-view/chaos.build-commit"

git -C "$MAIN" worktree add -q -b feature/demo "$BASE/source/feature-demo"
mkdir -p "$BASE/source/feature-demo/src" "$BASE/source/feature-demo/build/space-view"
cat > "$BASE/source/feature-demo/src/config.toml" <<'EOF'
# feature values
frame_handling = "slowdown"
preview_count = 5
EOF
cat > "$BASE/source/feature-demo/build/space-view/chaos" <<'EOF'
#!/usr/bin/env bash
printf 'feature-demo\n' > "$HARNESS_LOG"
printf 'DISPLAY=%s\n' "${DISPLAY-<unset>}" >> "$HARNESS_LOG"
printf 'LD_LIBRARY_PATH=%s\n' "$LD_LIBRARY_PATH" >> "$HARNESS_LOG"
printf 'QT_PLUGIN_PATH=%s\n' "$QT_PLUGIN_PATH" >> "$HARNESS_LOG"
printf 'QT_QPA_PLATFORM_PLUGIN_PATH=%s\n' "$QT_QPA_PLATFORM_PLUGIN_PATH" >> "$HARNESS_LOG"
printf 'ARG=%s\n' "$*" >> "$HARNESS_LOG"
EOF
chmod +x "$BASE/source/feature-demo/build/space-view/chaos"
touch -d '2026-12-30 12:34:56' "$BASE/source/feature-demo/build/space-view/chaos"
git -C "$MAIN" worktree add -q -b feature/nobin "$BASE/source/feature-nobin"
git -C "$MAIN" worktree add -q --detach "$BASE/source/detached" main
touch -d '2026-12-28 01:02:03' "$MAIN/build/space-view/chaos"

PORTABLE="$HOME/chaos-portable"
mkdir -p "$PORTABLE/lib" "$PORTABLE/runtime" "$PORTABLE/plugins/platforms"
cp "$REPO/src/run-portable.sh" "$PORTABLE/run.sh"
cp "$REPO/src/portable-config.sh" "$PORTABLE/portable-config.sh"
chmod +x "$PORTABLE/run.sh"
cat > "$PORTABLE/chaos" <<'EOF'
#!/usr/bin/env bash
printf 'local-existing\n' > "$HARNESS_LOG"
printf 'DISPLAY=%s\n' "${DISPLAY-<unset>}" >> "$HARNESS_LOG"
printf 'ARG=%s\n' "$*" >> "$HARNESS_LOG"
EOF
chmod +x "$PORTABLE/chaos"
printf 'frame_handling = "drop"\npreview_count = 4\n' > "$PORTABLE/config.toml"
export CHAOS_REMOTE_DIR="$MAIN"

# --- REQ-04: non-interactive local launch environment ---
: > "$HARNESS_LOG"
: > "$FAKE_SSH_LOG"
env -u DISPLAY -u WAYLAND_DISPLAY "$PORTABLE/run.sh" -platform offscreen </dev/null
assert_grep '^local-existing$' "$HARNESS_LOG"
[[ $(sed -n '1p' "$HARNESS_LOG") == 'local-existing' ]] || fail "local launch failed"
assert_grep 'DISPLAY=:0' "$HARNESS_LOG"
assert_grep 'ARG=-platform offscreen' "$HARNESS_LOG"
[[ ! -s $FAKE_SSH_LOG ]] || fail "non-interactive launch should not query SSH"

# --- REQ-05/07/17/19: feature selection keeps equal-key config and replaces binary ---
before_run_hash=$(sha256sum "$PORTABLE/run.sh" | awk '{ print $1 }')
before_config=$(cat "$PORTABLE/config.toml")
printf '2\n' | env -u DISPLAY -u WAYLAND_DISPLAY "$PORTABLE/run.sh" --foo > "$BASE/menu-feature-kept.out"
cat "$BASE/menu-feature-kept.out"
assert_grep '1) main ' "$BASE/menu-feature-kept.out"
assert_grep '2) feature/demo \[built 2026-12-30 12:34:56\]' "$BASE/menu-feature-kept.out"
assert_not_grep 'feature/nobin' "$BASE/menu-feature-kept.out"
assert_not_grep 'detached' "$BASE/menu-feature-kept.out"
assert_grep 'Config kept' "$BASE/menu-feature-kept.out"
assert_grep '^feature-demo$' "$HARNESS_LOG"
assert_grep 'DISPLAY=:0' "$HARNESS_LOG"
assert_grep "^LD_LIBRARY_PATH=$PORTABLE/lib:$PORTABLE/runtime" "$HARNESS_LOG"
assert_grep "^QT_PLUGIN_PATH=$PORTABLE/plugins" "$HARNESS_LOG"
assert_grep "^QT_QPA_PLATFORM_PLUGIN_PATH=$PORTABLE/plugins/platforms" "$HARNESS_LOG"
assert_grep '^ARG=--foo' "$HARNESS_LOG"
[[ "$(cat "$PORTABLE/chaos")" == "$(cat "$BASE/source/feature-demo/build/space-view/chaos")" ]] ||
    fail "feature binary was not transferred"
[[ $(cat "$PORTABLE/config.toml") == "$before_config" ]] ||
    fail "equal-key config should remain untouched"
[[ $(sha256sum "$PORTABLE/run.sh" | awk '{ print $1 }') == "$before_run_hash" ]] ||
    fail "run.sh should not change on pull"

# --- REQ-07/08/17/19: different-key config is replaced atomically ---
printf 'only_this_key = "value"\n' > "$PORTABLE/config.toml"
printf '2\n' | env -u DISPLAY -u WAYLAND_DISPLAY "$PORTABLE/run.sh" > "$BASE/menu-feature-replaced.out"
assert_grep 'Config replaced' "$BASE/menu-feature-replaced.out"
[[ "$(cat "$PORTABLE/config.toml")" == "$(cat "$BASE/source/feature-demo/src/config.toml")" ]] ||
    fail "different-key config was not replaced"
# Missing destination config is installed and reports replacement.
rm -f "$PORTABLE/config.toml"
printf '2\n' | env -u DISPLAY -u WAYLAND_DISPLAY "$PORTABLE/run.sh" > "$BASE/menu-feature-install.out"
assert_grep 'Config replaced' "$BASE/menu-feature-install.out"
[[ "$(cat "$PORTABLE/config.toml")" == "$(cat "$BASE/source/feature-demo/src/config.toml")" ]] ||
    fail "missing config was not installed"

# --- REQ-06/18/19: main selection skips compile with matching record; fresh commit compiles ---
rm -f "$MAIN/compiled-marker"
printf '1\n' | env -u DISPLAY -u WAYLAND_DISPLAY "$PORTABLE/run.sh" --bar > "$BASE/menu-main-skip.out"
cat "$BASE/menu-main-skip.out"
assert_grep 'Main compile skipped' "$BASE/menu-main-skip.out"
[[ ! -e "$MAIN/compiled-marker" ]] || fail "main selection should skip compile with matching record"
assert_grep '^main-existing$' "$HARNESS_LOG"
assert_grep '^ARG=--bar' "$HARNESS_LOG"

printf 'fresh\n' > "$MAIN/fresh.txt"
git -C "$MAIN" add fresh.txt
git -C "$MAIN" commit -qm fresh
printf '1\n' | env -u DISPLAY -u WAYLAND_DISPLAY "$PORTABLE/run.sh" --baz > "$BASE/menu-main-compile.out"
cat "$BASE/menu-main-compile.out"
assert_not_grep 'Main compile skipped' "$BASE/menu-main-compile.out"
[[ -e "$MAIN/compiled-marker" ]] || fail "fresh main HEAD should compile"
assert_grep '^main-compiled$' "$HARNESS_LOG"
assert_grep '^ARG=--baz' "$HARNESS_LOG"

# --- REQ-08/10: checksum mismatch and offline fallback keep the existing local binary/config ---
cp "$PORTABLE/chaos" "$BASE/before-corrupt-chaos"
cp "$PORTABLE/config.toml" "$BASE/before-corrupt-config"
: > "$HARNESS_LOG"
set +e
printf '2\n' | FAKE_SCP_CORRUPT=1 env -u DISPLAY -u WAYLAND_DISPLAY "$PORTABLE/run.sh" > "$BASE/corrupt.out" 2> "$BASE/corrupt.err"
rc=$?
set -e
[[ $rc -eq 0 ]] || fail "checksum mismatch should fall back to existing local binary"
assert_grep 'Checksum mismatch' "$BASE/corrupt.err"
cmp -s "$PORTABLE/chaos" "$BASE/before-corrupt-chaos" || fail "chaos changed on checksum mismatch"
cmp -s "$PORTABLE/config.toml" "$BASE/before-corrupt-config" || fail "config changed on checksum mismatch"

: > "$HARNESS_LOG"
set +e
printf '' | FAKE_SSH_FAIL=1 env -u DISPLAY -u WAYLAND_DISPLAY "$PORTABLE/run.sh" --offline > "$BASE/offline.out" 2> "$BASE/offline.err"
rc=$?
set -e
[[ $rc -eq 0 ]] || fail "offline query should fall back to local binary"
assert_grep 'Cannot reach ai-laptop' "$BASE/offline.err"
assert_grep '^ARG=--offline' "$HARNESS_LOG"
assert_grep 'ConnectTimeout=5' "$FAKE_SSH_LOG"

# --- REQ-11/12/15/17: handoff transfers helper and keeps/replaces/installs config ---
HANDOFF_DIR="$HOME/chaos-portable"
# Run the real tracked handoff script from the real worktree; target is the fake HOME.
sed 's/frame_handling = "drop"/frame_handling = "slowdown"/' "$REPO/src/config.toml" > "$HANDOFF_DIR/config.toml"
printf '# local target comment\n' >> "$HANDOFF_DIR/config.toml"
before_target_config=$(cat "$HANDOFF_DIR/config.toml")
rm -f /tmp/chaos-binary-path
"$REPO/src/handoff.sh" developer-laptop > "$BASE/handoff-kept.out" 2> "$BASE/handoff-kept.err"
cat "$BASE/handoff-kept.out"
assert_grep 'Config kept' "$BASE/handoff-kept.out"
assert_grep '~/chaos-portable/run.sh' "$BASE/handoff-kept.out"
assert_grep '/tmp/chaos-binary-path' "$BASE/handoff-kept.out"
assert_file_content /tmp/chaos-binary-path "$REPO/build/space-view/chaos"
[[ $(cat "$HANDOFF_DIR/config.toml") == "$before_target_config" ]] ||
    fail "handoff should keep equal-key target config"
cmp -s "$HANDOFF_DIR/run.sh" "$REPO/src/run-portable.sh" || fail "handoff did not copy run.sh"
cmp -s "$HANDOFF_DIR/portable-config.sh" "$REPO/src/portable-config.sh" || fail "handoff did not copy helper"
(cd "$HANDOFF_DIR" && bash -n run.sh portable-config.sh) || fail "handoff target scripts should parse"
cmp -s "$HANDOFF_DIR/chaos" "$REPO/build/space-view/chaos" || fail "handoff did not copy chaos"

printf 'frame_handling = "drop"\n' > "$HANDOFF_DIR/config.toml"
"$REPO/src/handoff.sh" developer-laptop > "$BASE/handoff-replaced.out"
assert_grep 'Config replaced' "$BASE/handoff-replaced.out"
cmp -s "$HANDOFF_DIR/config.toml" "$REPO/src/config.toml" || fail "handoff did not replace different-key config"

rm -f "$HANDOFF_DIR/config.toml"
"$REPO/src/handoff.sh" developer-laptop > "$BASE/handoff-install.out"
assert_grep 'Config replaced' "$BASE/handoff-install.out"
cmp -s "$HANDOFF_DIR/config.toml" "$REPO/src/config.toml" || fail "handoff did not install missing config"

# --- REQ-13: unreachable handoff fails fast and keeps the path record ---
rm -f /tmp/chaos-binary-path
set +e
FAKE_SSH_FAIL=1 "$REPO/src/handoff.sh" unreachable-host > "$BASE/handoff-fail.out" 2> "$BASE/handoff-fail.err"
rc=$?
set -e
[[ $rc -ne 0 ]] || fail "unreachable handoff should exit non-zero"
assert_grep 'unreachable' "$BASE/handoff-fail.err"
assert_file_content /tmp/chaos-binary-path "$REPO/build/space-view/chaos"
assert_grep 'ConnectTimeout=5' "$FAKE_SSH_LOG"

echo "PORTABLE SCRIPTS TESTS PASSED"
