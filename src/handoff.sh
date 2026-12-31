#!/usr/bin/env bash
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
# Push the current worktree's portable launcher, binary and config to a target.
set -euo pipefail

if [[ $# -lt 1 || -z ${1:-} ]]; then
    echo "Usage: $0 <target-ssh-host-alias>" >&2
    exit 2
fi
target=$1

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
WORKTREE="$(cd -- "$SCRIPT_DIR/.." && pwd -P)"
PORTABLE_LAUNCHER="$SCRIPT_DIR/run-portable.sh"
CHAOS_BIN="$WORKTREE/build/space-view/chaos"
CONFIG_FILE="$SCRIPT_DIR/config.toml"
BINARY_PATH_FILE=/tmp/chaos-binary-path

printf '%s\n' "$CHAOS_BIN" > "$BINARY_PATH_FILE"

for required in "$PORTABLE_LAUNCHER" "$CHAOS_BIN" "$CONFIG_FILE"; do
    if [[ ! -f $required ]]; then
        echo "Handoff prerequisite not found: $required" >&2
        exit 1
    fi
done
if [[ ! -x $CHAOS_BIN ]]; then
    echo "Chaos binary is not executable: $CHAOS_BIN" >&2
    exit 1
fi

SSH_CONNECT_TIMEOUT="${CHAOS_SSH_CONNECT_TIMEOUT:-5}"
ssh_opts=(-o BatchMode=yes -o ConnectTimeout="$SSH_CONNECT_TIMEOUT" -o StrictHostKeyChecking=accept-new)
scp_opts=(-q -o BatchMode=yes -o ConnectTimeout="$SSH_CONNECT_TIMEOUT" -o StrictHostKeyChecking=accept-new)

if ! ssh "${ssh_opts[@]}" "$target" 'mkdir -p ~/chaos-portable'; then
    echo "Handoff failed: target $target is unreachable." >&2
    exit 1
fi

tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/chaos-handoff.XXXXXX")
trap 'rm -rf -- "$tmpdir"' EXIT
cp -p -- "$PORTABLE_LAUNCHER" "$tmpdir/run.sh"
chmod +x -- "$tmpdir/run.sh"

if ! scp "${scp_opts[@]}" "$tmpdir/run.sh" "$CHAOS_BIN" "$CONFIG_FILE" "$target:chaos-portable/"; then
    echo "Handoff failed: could not copy the files to $target:~/chaos-portable/." >&2
    exit 1
fi
if ! ssh "${ssh_opts[@]}" "$target" 'chmod +x ~/chaos-portable/run.sh ~/chaos-portable/chaos'; then
    echo "Handoff failed: could not mark the copied files executable on $target." >&2
    exit 1
fi

printf 'Handoff complete: %s\n' "$target"
printf 'Target run command: ~/chaos-portable/run.sh\n'
printf 'Binary path record: /tmp/chaos-binary-path -> %s\n' "$CHAOS_BIN"
