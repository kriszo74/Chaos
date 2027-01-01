#!/usr/bin/env bash
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
# Run the full desktop suite and preserve fail-closed per-case CTest and QTest
# skip evidence for the final candidate. Build the tree first.
set -uo pipefail

ROOT="$(git rev-parse --show-toplevel)"
BUILD_DIR="${CHAOS_DESKTOP_BUILD_DIR:-${ROOT}/build/space-view}"
VALIDATE_ONLY=0
while [[ $# -gt 0 ]]; do
    case "$1" in
        --validate-only)
            VALIDATE_ONLY=1
            shift
            ;;
        -h|--help)
            echo "usage: $0 [--validate-only] [build-dir]"
            exit 0
            ;;
        *)
            BUILD_DIR="$1"
            shift
            ;;
    esac
done
case "${BUILD_DIR}" in
    /*) ;;
    *) BUILD_DIR="${ROOT}/${BUILD_DIR}" ;;
esac

TESTING_DIR="${BUILD_DIR}/Testing"
JUNIT="${TESTING_DIR}/full-desktop-junit.xml"
LASTTEST="${TESTING_DIR}/full-desktop-lasttest.log"
REVISION="${TESTING_DIR}/full-desktop-revision.txt"
ctest_rc=0

if [[ "${VALIDATE_ONLY}" -eq 0 ]]; then
    mkdir -p "${TESTING_DIR}"
    rm -f "${JUNIT}" "${LASTTEST}" "${REVISION}"
    ctest --test-dir "${BUILD_DIR}" --output-on-failure \
        --output-junit "${JUNIT}" \
        --test-output-size-passed 10485760 \
        --test-output-size-failed 10485760
    ctest_rc=$?

    if [[ -f "${TESTING_DIR}/Temporary/LastTest.log" ]]; then
        cp "${TESTING_DIR}/Temporary/LastTest.log" "${LASTTEST}"
    fi
    {
        git -C "${ROOT}" rev-parse HEAD
        echo 'working-tree-status:'
        git -C "${ROOT}" status --porcelain=v1
        echo 'worktree-diff-sha256:'
        git -C "${ROOT}" diff | sha256sum
    } > "${REVISION}"
fi

python3 - "${TESTING_DIR}" <<'PY'
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

testing = Path(sys.argv[1])
junit = testing / "full-desktop-junit.xml"
lasttest = testing / "full-desktop-lasttest.log"
revision = testing / "full-desktop-revision.txt"
errors = []
expected_cases = 25
qt_cases = [
    "space-view-rendering",
    "space-view-rendering-dpr2",
    "space-view-input",
    "space-view-input-dpr2",
    "space-view-popup",
    "space-view-popup-dpr2",
    "space-view-run-lifecycle",
    "space-view-run-lifecycle-dpr2",
]

cases_by_name = {}
if not junit.is_file():
    errors.append(f"missing JUnit evidence file: {junit}")
else:
    try:
        root = ET.parse(junit).getroot()
        cases = list(root.iter("testcase"))
        names = {}
        for case in cases:
            name = case.get("name") or ""
            names.setdefault(name, []).append(case)
        if len(cases) != expected_cases:
            errors.append(f"expected {expected_cases} CTest cases, found {len(cases)}")
        for name, entries in sorted(names.items()):
            if len(entries) != 1:
                errors.append(f"duplicate CTest outcome for {name}")
                continue
            case = entries[0]
            cases_by_name[name] = case
            status = case.get("status")
            child_tags = {child.tag for child in list(case)}
            if status != "run" or child_tags & {"failure", "error", "skipped"}:
                errors.append(
                    f"CTest case {name} has non-passing outcome "
                    f"status={status!r} children={sorted(child_tags)}"
                )
    except Exception as exc:
        errors.append(f"invalid JUnit evidence: {exc}")

if not lasttest.is_file():
    errors.append(f"missing LastTest.log evidence file: {lasttest}")
if not revision.is_file():
    errors.append(f"missing revision evidence file: {revision}")

qt_summary = []
for name in qt_cases:
    case = cases_by_name.get(name)
    if case is None:
        errors.append(f"missing JUnit outcome for QTest suite {name}")
        continue
    output = case.findtext("system-out") or ""
    totals = re.findall(
        r"^Totals:\s*(\d+)\s+passed,\s*(\d+)\s+failed,\s*(\d+)\s+skipped,\s*(\d+)\s+blacklisted",
        output,
        re.M,
    )
    if len(totals) != 1:
        errors.append(f"QTest suite {name} has {len(totals)} Totals lines, expected 1")
        continue
    passed, failed, skipped, blacklisted = map(int, totals[0])
    if failed or skipped or blacklisted or passed <= 0:
        errors.append(
            f"QTest suite {name} non-passing totals: "
            f"passed={passed} failed={failed} skipped={skipped} blacklisted={blacklisted}"
        )
    qt_summary.append(f"{name}={passed} passed/{skipped} skipped")

if not errors:
    print(
        "full-desktop evidence: 25 CTest cases passed/0 skipped; "
        "8 QTest suites 0 skipped (" + "; ".join(qt_summary) + ")"
    )

if errors:
    for error in errors:
        print(f"full-desktop evidence error: {error}", file=sys.stderr)
    sys.exit(1)
PY
validate_rc=$?

if [[ ${ctest_rc} -ne 0 ]]; then
    exit "${ctest_rc}"
fi
exit "${validate_rc}"
