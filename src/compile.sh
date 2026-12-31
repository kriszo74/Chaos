#!/usr/bin/env bash
# Created by GPT-6.3 Astra.
# Successful-build commit record by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
set -euo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."

export CMAKE_PREFIX_PATH="$PWD/build/toolchain/Qt/6.12.1/gcc_64${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}"

cmake -S . -B build/space-view
cmake --build build/space-view --target chaos --parallel 3

commit="$(git rev-parse HEAD)"
mkdir -p build/space-view
tmp_record="$(mktemp "build/space-view/.chaos-build-commit.XXXXXX")"
printf '%s\n' "$commit" > "$tmp_record"
mv -f -- "$tmp_record" build/space-view/chaos.build-commit
