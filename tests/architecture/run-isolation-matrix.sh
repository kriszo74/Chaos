#!/usr/bin/env bash
# Version-controlled module-isolation matrix invocation.
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
set -euo pipefail

ROOT="$(git rev-parse --show-toplevel)"
exec python3 "${ROOT}/tests/architecture/isolation_matrix.py" \
    --root "${ROOT}" \
    --config "${ROOT}/tests/architecture/isolation-matrix.json" \
    --allowlist "${ROOT}/tests/architecture/allowlist.json" "$@"
