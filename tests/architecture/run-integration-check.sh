#!/usr/bin/env bash
# Required integration check for an integrated candidate revision.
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

echo "Integration candidate revision: $(git -C "${ROOT}" rev-parse HEAD)"
"${ROOT}/tests/architecture/run-local-verification.sh" "${SCOPE}"
"${ROOT}/tests/architecture/run-isolation-matrix.sh" --root "${ROOT}"

echo "INTEGRATION CHECK PASSED"
