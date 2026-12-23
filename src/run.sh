#!/usr/bin/env bash
# Created by GPT-6.3 Astra.
set -euo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."

if [[ ! -x ./build/space-view/chaos ]]; then
    echo "Chaos executable not found. Run ./src/compile.sh from the project root first." >&2
    exit 1
fi

export LD_LIBRARY_PATH="$PWD/build/toolchain/runtime/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

# Respect explicit Qt platform selections, including offscreen test runs.
platform=${QT_QPA_PLATFORM:-}
if [[ ${1:-} == -platform ]]; then
    platform=${2:-}
fi

# SSH sets DISPLAY when X11 forwarding is active. Prefer it over a remote desktop.
if [[ -n ${SSH_CONNECTION:-} && -n ${DISPLAY:-} && -z $platform ]]; then
    export QT_QPA_PLATFORM=xcb
fi

if [[ -z ${DISPLAY:-} && ( $platform == xcb || ( -z $platform && -z ${WAYLAND_DISPLAY:-} ) ) ]]; then
    if [[ -n ${SSH_CONNECTION:-} ]]; then
        echo "No X11 display in this SSH session. Start an X server on your local machine and reconnect with ssh -X user@host." >&2
    else
        echo "No display available. Run Chaos from a graphical desktop session." >&2
    fi
    exit 1
fi

exec ./build/space-view/chaos "$@"
