#!/usr/bin/env bash
# Required integration check for an integrated candidate revision.
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
set -euo pipefail

ROOT="$(git rev-parse --show-toplevel)"
SCOPE="${1:-}"
REVISION="${2:-}"
if [[ -z "${SCOPE}" || $# -gt 2 ]]; then
    echo "usage: $0 <trusted-task-scope.json> [<revision>]" >&2
    exit 2
fi
if [[ "${SCOPE}" != /* ]]; then
    SCOPE="${ROOT}/${SCOPE}"
fi

CANDIDATE=""
TMP_ROOT=""
cleanup() {
    if [[ -n "${CANDIDATE}" ]]; then
        git -C "${ROOT}" worktree remove --force "${CANDIDATE}" >/dev/null 2>&1 || true
    fi
    if [[ -n "${TMP_ROOT}" ]]; then
        rm -rf "${TMP_ROOT}"
    fi
}
trap cleanup EXIT

if [[ -n "${REVISION}" ]]; then
    if [[ "${SCOPE}" != "${ROOT}/"* ]]; then
        echo "revision mode requires the scope path inside the repository" >&2
        exit 2
    fi
    CANDIDATE_REVISION="$(git -C "${ROOT}" rev-parse --verify "${REVISION}^{commit}")"
    SCOPE_REL="${SCOPE#"${ROOT}/"}"
    TMP_ROOT="$(mktemp -d "${TMPDIR:-/tmp}/chaos-integration-XXXXXX")"
    CANDIDATE="${TMP_ROOT}/worktree"
    git -C "${ROOT}" worktree add --detach "${CANDIDATE}" "${CANDIDATE_REVISION}" >/dev/null
    echo "Integration candidate revision: ${CANDIDATE_REVISION}"
    (cd "${CANDIDATE}" && "${CANDIDATE}/tests/architecture/run-local-verification.sh" "${SCOPE_REL}")
    (cd "${CANDIDATE}" && "${CANDIDATE}/tests/architecture/run-isolation-matrix.sh")
else
    if [[ -n "$(git -C "${ROOT}" status --porcelain --untracked-files=all)" ]]; then
        echo "integration check requires a clean working tree at the candidate revision" >&2
        git -C "${ROOT}" status --short >&2
        exit 2
    fi
    echo "Integration candidate revision: $(git -C "${ROOT}" rev-parse HEAD)"
    "${ROOT}/tests/architecture/run-local-verification.sh" "${SCOPE}"
    "${ROOT}/tests/architecture/run-isolation-matrix.sh" --root "${ROOT}"
fi

echo "INTEGRATION CHECK PASSED"
