#!/usr/bin/env bash
# Created by GPT-6.3 Astra.
set -euo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."

export CMAKE_PREFIX_PATH="$PWD/build/toolchain/Qt/6.12.1/gcc_64${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}"

cmake -S . -B build/space-view
cmake --build build/space-view --target chaos --parallel 3
