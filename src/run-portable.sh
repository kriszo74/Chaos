#!/usr/bin/env bash
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
# Portable Chaos launcher: starts the local portable build and, when run
# interactively, offers the built Chaos worktrees from ai-laptop over SSH.
set -euo pipefail

HERE="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
REMOTE_HOST="${CHAOS_REMOTE_HOST:-${CHAOS_REMOTE:-ai-laptop}}"
REMOTE_DIR="${CHAOS_REMOTE_DIR:-/home/kriszo/workspaces/Chaos}"
SSH_CONNECT_TIMEOUT="${CHAOS_SSH_CONNECT_TIMEOUT:-5}"
ssh_opts=(-o BatchMode=yes -o ConnectTimeout="$SSH_CONNECT_TIMEOUT" -o StrictHostKeyChecking=accept-new)
scp_opts=(-q -o BatchMode=yes -o ConnectTimeout="$SSH_CONNECT_TIMEOUT" -o StrictHostKeyChecking=accept-new)

if [[ -f "$HERE/portable-config.sh" ]]; then
    . "$HERE/portable-config.sh"
fi

launch_local() {
    if [[ ! -x "$HERE/chaos" ]]; then
        echo "Chaos executable not found: $HERE/chaos" >&2
        exit 1
    fi
    export LD_LIBRARY_PATH="$HERE/lib:$HERE/runtime${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
    export QT_PLUGIN_PATH="$HERE/plugins${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH}"
    export QT_QPA_PLATFORM_PLUGIN_PATH="$HERE/plugins/platforms${QT_QPA_PLATFORM_PLUGIN_PATH:+:$QT_QPA_PLATFORM_PLUGIN_PATH}"
    if [[ -z ${DISPLAY:-} && -z ${WAYLAND_DISPLAY:-} ]]; then
        export DISPLAY=:0
    fi
    exec "$HERE/chaos" "$@"
}

is_interactive() {
    [[ -t 0 ]] && return 0
    [[ -p /dev/stdin ]] && return 0
    [[ -f /dev/stdin ]] && return 0
    return 1
}

query_worktrees() {
    ssh "${ssh_opts[@]}" "$REMOTE_HOST" "bash -s -- $(printf '%q' "$REMOTE_DIR")" <<'REMOTE'
set -euo pipefail
repo=$1
emit_entry() {
    local branch=$1 path=$2 bin mtime
    bin="$path/build/space-view/chaos"
    if [[ -f $bin ]]; then
        mtime=$(stat -c '%Y' -- "$bin")
        printf '%s\t%s\t%s\n' "$branch" "$path" "$mtime"
    fi
}
worktrees=$(git -C "$repo" worktree list --porcelain)
current_path=""
current_branch=""
while IFS= read -r line || [[ -n $line ]]; do
    if [[ -z $line ]]; then
        if [[ -n $current_branch && -n $current_path ]]; then
            emit_entry "$current_branch" "$current_path"
        fi
        current_path=""
        current_branch=""
        continue
    fi
    case $line in
        "worktree "*) current_path=${line#worktree } ;;
        "branch refs/heads/"*) current_branch=${line#branch refs/heads/} ;;
    esac
done <<< "$worktrees"
if [[ -n $current_branch && -n $current_path ]]; then
    emit_entry "$current_branch" "$current_path"
fi
REMOTE
}

main_build_state() {
    local worktree=$1
    ssh "${ssh_opts[@]}" "$REMOTE_HOST" "bash -s -- $(printf '%q' "$worktree")" <<'REMOTE'
set -euo pipefail
worktree=$1
head=$(git -C "$worktree" rev-parse HEAD)
record="$worktree/build/space-view/chaos.build-commit"
binary="$worktree/build/space-view/chaos"
if [[ -f $record && -x $binary && $(<"$record") == "$head" ]]; then
    printf 'match\n'
else
    printf 'stale\n'
fi
REMOTE
}

pull_files() {
    local remote_chaos=$1 remote_config=$2
    local remote_sums remote_chaos_sha remote_config_sha tmpdir local_chaos_sha local_config_sha

    if ! declare -F config_key_sets_equal >/dev/null 2>&1; then
        echo "Portable config helper not found: $HERE/portable-config.sh" >&2
        return 1
    fi

    if ! remote_sums=$(ssh "${ssh_opts[@]}" "$REMOTE_HOST" \
        "sha256sum -- $(printf '%q' "$remote_chaos") $(printf '%q' "$remote_config")"); then
        echo "Could not read source checksums from $REMOTE_HOST." >&2
        return 1
    fi
    remote_chaos_sha=$(printf '%s\n' "$remote_sums" | awk 'NR == 1 { print $1 }')
    remote_config_sha=$(printf '%s\n' "$remote_sums" | awk 'NR == 2 { print $1 }')
    if [[ ! $remote_chaos_sha =~ ^[0-9a-f]{64}$ || ! $remote_config_sha =~ ^[0-9a-f]{64}$ ]]; then
        echo "Invalid checksum response from $REMOTE_HOST." >&2
        return 1
    fi

    tmpdir=$(mktemp -d "$HERE/.chaos-pull.XXXXXX")
    if ! scp "${scp_opts[@]}" "$REMOTE_HOST:$remote_chaos" "$REMOTE_HOST:$remote_config" "$tmpdir/"; then
        rm -rf -- "$tmpdir"
        echo "Could not download the selected build from $REMOTE_HOST." >&2
        return 1
    fi
    if ! local_chaos_sha=$(sha256sum -- "$tmpdir/chaos" | awk '{ print $1 }') ||
        ! local_config_sha=$(sha256sum -- "$tmpdir/config.toml" | awk '{ print $1 }'); then
        rm -rf -- "$tmpdir"
        echo "Could not read downloaded checksums." >&2
        return 1
    fi
    if [[ $local_chaos_sha != "$remote_chaos_sha" || $local_config_sha != "$remote_config_sha" ]]; then
        rm -rf -- "$tmpdir"
        echo "Checksum mismatch for the downloaded build from $REMOTE_HOST." >&2
        return 1
    fi
    chmod +x -- "$tmpdir/chaos"
    mv -f -- "$tmpdir/chaos" "$HERE/chaos"
    if [[ ! -f "$HERE/config.toml" ]]; then
        mv -f -- "$tmpdir/config.toml" "$HERE/config.toml"
        echo "Config replaced: installed config.toml because the destination file was missing."
    elif config_key_sets_equal "$tmpdir/config.toml" "$HERE/config.toml"; then
        echo "Config kept: existing config.toml has the same assignment key set."
    else
        mv -f -- "$tmpdir/config.toml" "$HERE/config.toml"
        echo "Config replaced: incoming config.toml has a different assignment key set."
    fi
    rm -rf -- "$tmpdir"
}

if ! is_interactive; then
    launch_local "$@"
fi

if ! query_output=$(query_worktrees); then
    echo "Cannot reach $REMOTE_HOST; starting the existing local Chaos." >&2
    launch_local "$@"
fi

mapfile -t sorted_entries < <(printf '%s\n' "$query_output" | awk -F '\t' 'NF == 3' | sort -t $'\t' -k1,1)
branches=()
paths=()
times=()
for pass in 1 2; do
    for entry in "${sorted_entries[@]}"; do
        [[ -n $entry ]] || continue
        IFS=$'\t' read -r branch path mtime <<< "$entry"
        if [[ $pass == 1 && $branch != main ]]; then
            continue
        fi
        if [[ $pass == 2 && $branch == main ]]; then
            continue
        fi
        branches+=("$branch")
        paths+=("$path")
        times+=("$mtime")
    done
done

if [[ ${#branches[@]} -eq 0 ]]; then
    echo "No built Chaos worktrees found on $REMOTE_HOST; starting the existing local Chaos." >&2
    launch_local "$@"
fi

printf 'Available Chaos builds on %s:\n' "$REMOTE_HOST"
for index in "${!branches[@]}"; do
    build_time=$(date -d "@${times[$index]}" '+%Y-%m-%d %H:%M:%S')
    printf '  %d) %s [built %s]\n' "$((index + 1))" "${branches[$index]}" "$build_time"
done

while true; do
    printf 'Select build [1-%d]: ' "${#branches[@]}"
    if ! IFS= read -r choice; then
        echo >&2
        launch_local "$@"
    fi
    if [[ $choice =~ ^[0-9]+$ ]] && (( choice >= 1 && choice <= ${#branches[@]} )); then
        selected=$((choice - 1))
        break
    fi
    echo "Invalid selection." >&2
done

selected_branch="${branches[$selected]}"
selected_path="${paths[$selected]}"
remote_chaos="$selected_path/build/space-view/chaos"
remote_config="$selected_path/src/config.toml"

if [[ $selected_branch == main ]]; then
    if ! build_state=$(main_build_state "$selected_path"); then
        echo "Could not check the main build record on $REMOTE_HOST; starting the existing local Chaos." >&2
        launch_local "$@"
    fi
    if [[ $build_state == match ]]; then
        echo "Main compile skipped: build record matches HEAD."
    else
        echo "Compiling main on $REMOTE_HOST..."
        if ! ssh "${ssh_opts[@]}" "$REMOTE_HOST" "cd $(printf '%q' "$selected_path") && ./src/compile.sh"; then
            echo "Compiling main failed; starting the existing local Chaos." >&2
            launch_local "$@"
        fi
    fi
fi

if ! pull_files "$remote_chaos" "$remote_config"; then
    echo "Transfer failed; starting the existing local Chaos." >&2
    launch_local "$@"
fi

echo "Starting $selected_branch from $REMOTE_HOST."
launch_local "$@"
