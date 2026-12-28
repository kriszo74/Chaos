#!/usr/bin/env bash
# Version-controlled local worktree verification for the shared migration prerequisites.
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
set -euo pipefail

ROOT="$(git rev-parse --show-toplevel)"
SCOPE="${1:-}"
if [[ -z "${SCOPE}" ]]; then
    echo "usage: $0 <trusted-task-scope.json>" >&2
    exit 2
fi
if [[ "${SCOPE}" != /* ]]; then
    SCOPE="${ROOT}/${SCOPE}"
fi

python3 "${ROOT}/tests/architecture/guard.py" check \
    --root "${ROOT}" \
    --allowlist "${ROOT}/tests/architecture/allowlist.json"
python3 "${ROOT}/tests/architecture/test_guards.py" --root "${ROOT}"
python3 "${ROOT}/tests/architecture/guard.py" scope \
    --root "${ROOT}" \
    --scope "${SCOPE}"

echo "LOCAL VERIFICATION PASSED"
