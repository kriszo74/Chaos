#!/usr/bin/env bash
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
# Push the current worktree's portable launcher, binary and eligible config to a target.
set -euo pipefail

if [[ $# -lt 1 || -z ${1:-} ]]; then
    echo "Usage: $0 <target-ssh-host-alias>" >&2
    exit 2
fi
target=$1

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
WORKTREE="$(cd -- "$SCRIPT_DIR/.." && pwd -P)"
PORTABLE_LAUNCHER="$SCRIPT_DIR/run-portable.sh"
CONFIG_HELPER="$SCRIPT_DIR/portable-config.sh"
CHAOS_BIN="$WORKTREE/build/space-view/chaos"
CONFIG_FILE="$SCRIPT_DIR/config.toml"
BINARY_PATH_FILE=/tmp/chaos-binary-path

printf '%s\n' "$CHAOS_BIN" > "$BINARY_PATH_FILE"

for required in "$PORTABLE_LAUNCHER" "$CONFIG_HELPER" "$CHAOS_BIN" "$CONFIG_FILE"; do
    if [[ ! -f $required ]]; then
        echo "Handoff prerequisite not found: $required" >&2
        exit 1
    fi
done
if [[ ! -x $CHAOS_BIN ]]; then
    echo "Chaos binary is not executable: $CHAOS_BIN" >&2
    exit 1
fi

. "$CONFIG_HELPER"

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

if ! target_config_state=$(ssh "${ssh_opts[@]}" "$target" \
    'if [ -f "$HOME/chaos-portable/config.toml" ]; then printf "present\n"; else printf "missing\n"; fi'); then
    echo "Handoff failed: could not inspect the target config on $target." >&2
    exit 1
fi

copy_config=1
config_status=missing
if [[ $target_config_state == present ]]; then
    if ! scp "${scp_opts[@]}" "$target:chaos-portable/config.toml" "$tmpdir/existing-config.toml"; then
        echo "Handoff failed: could not read the target config from $target." >&2
        exit 1
    fi
    if config_key_sets_equal "$CONFIG_FILE" "$tmpdir/existing-config.toml"; then
        copy_config=0
        config_status=kept
    else
        config_status=different
    fi
fi

transfer_files=("$tmpdir/run.sh" "$CONFIG_HELPER" "$CHAOS_BIN")
if [[ $copy_config -eq 1 ]]; then
    transfer_files+=("$CONFIG_FILE")
fi
if ! scp "${scp_opts[@]}" "${transfer_files[@]}" "$target:chaos-portable/"; then
    echo "Handoff failed: could not copy the files to $target:~/chaos-portable/." >&2
    exit 1
fi
if ! ssh "${ssh_opts[@]}" "$target" 'chmod +x ~/chaos-portable/run.sh ~/chaos-portable/chaos'; then
    echo "Handoff failed: could not mark the copied files executable on $target." >&2
    exit 1
fi

case $config_status in
    kept)
        echo "Config kept: target config.toml has the same assignment key set."
        ;;
    different)
        echo "Config replaced: target config.toml has a different assignment key set."
        ;;
    *)
        echo "Config replaced: target config.toml was missing and was installed."
        ;;
esac

printf 'Handoff complete: %s\n' "$target"
printf 'Target run command: ~/chaos-portable/run.sh\n'
printf 'Binary path record: /tmp/chaos-binary-path -> %s\n' "$CHAOS_BIN"
