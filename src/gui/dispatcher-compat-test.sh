#!/usr/bin/env bash
# Runtime compatibility checks for the split desktop Qt selector dispatcher.
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
set -euo pipefail

BUILD_DIR="${1:-${PWD}}"
DISPATCHER="${BUILD_DIR}/space-view-test"
[[ -x "${DISPATCHER}" ]] || {
    echo "FAIL: missing dispatcher executable: ${DISPATCHER}" >&2
    exit 1
}

TMP_DIR="$(mktemp -d "${TMPDIR:-/tmp}/chaos-dispatcher-test.XXXXXX")"
trap 'rm -rf "${TMP_DIR}"' EXIT

fail() {
    echo "FAIL: $*" >&2
    exit 1
}

run_dispatcher() {
    QT_QPA_PLATFORM=offscreen "${DISPATCHER}" "$@"
}

topic_functions() {
    local topic="$1"
    QT_QPA_PLATFORM=offscreen "${BUILD_DIR}/gui-${topic}-test" -functions |
        sed '/^$/d' | LC_ALL=C sort
}

check_topic_roster() {
    local topic="$1"
    local expected_file="${TMP_DIR}/expected-${topic}.txt"
    local actual_file="${TMP_DIR}/actual-${topic}.txt"
    cat > "${expected_file}"
    topic_functions "${topic}" > "${actual_file}"
    if ! diff -u "${expected_file}" "${actual_file}" >/dev/null; then
        fail "${topic} selector roster differs from expected: $(diff -u "${expected_file}" "${actual_file}" || true)"
    fi
}

# Exact per-topic selector roster: retained S0 and extraction coverage stays mapped.
check_topic_roster rendering <<'EOF'
alternatingBoundariesGapsAndMotion()
complementaryDisplaySurfaceParity()
geometryDesktopHelperForwardsCore()
heldEndpointColorComposition()
jelenpontPhaseColorAndBoundary()
movingWaveForms()
paletteDefinition()
paletteRenderingAtRest()
paletteShellAndChrome()
phaseImpulseRenderingAndOmission()
previewCircleGeometry()
projectedMotion()
projectedShells()
resolutionAlternatingCadenceAndRecalculation()
resolutionChangeColorComposition()
resolutionFormsAppearanceAndPreview()
resolutionHeldCompositionAndRecalculation()
roleAdapterColorMapping()
surfaceAcrossViewportBoundary()
translucentSurfaces()
EOF

check_topic_roster input <<'EOF'
cameraEngineParity()
diagonalOrbitIgnoresEventCoalescing()
fixedPointAcrossZoomAndResize()
liveInputAndBackground()
orbitThroughVerticalAndRestart()
previewAndGestures()
resizePreservesScale()
sessionCameraPhasesTest()
sessionCoherentPresentationTest()
sessionCommandPathTest()
sessionInputRoutingTest()
wheelDirectionAndLimits()
EOF

check_topic_roster popup <<'EOF'
clampPopupKeepsControlsAccessible()
colorControlKeyboardAndDirtyAv()
complementaryDisplayRecolor()
immediateRecolorAcrossStates()
paletteFallbackAndRetention()
popupAtMinimumViewSize()
popupColorControl()
resizeKeepsSourceAndControlsAccessible()
resolutionPopupCoexistence()
resolutionPopupColorIndependence()
resolutionPopupControlsAndMinimumView()
resolutionPopupKeyboardAndDismissal()
resolutionPopupLayoutAndAccessibility()
resolutionPopupRightClickPlacement()
resolutionPopupSelectionPreservesState()
resolutionPopupSessionRetentionAndConfig()
restartDoesNotPersistAv()
restartDoesNotPersistColor()
sessionPopupAccessibilityFocusTest()
sessionPopupEffectsCoexistenceTest()
sourcePopup()
EOF

check_topic_roster run-lifecycle <<'EOF'
alternatingAvPauseHeldStopAndResolutionInteractions()
alternatingConfigurationAndIndependence()
alternatingHeldLifecycleAndPreview()
alternatingTimingModes()
configIndependenceForColors()
controlsAtMinimumSize()
delayedRendering()
heldEndpointSceneAndPopup()
newRunFromHeld()
pauseAndResumeControls()
pauseNearEndpointResumeHeld()
previewHiddenWhileRunningAndPausedAtZero()
recalculateAvWhileRunningAndPaused()
resolutionFullRunLoadAndHeldLifecycle()
resolutionPauseAvAndStoppedLifecycle()
resolutionTimingModesAndLoad()
runControls()
sessionDesktopDraftInputTest()
sessionDesktopHeldEndpointTest()
sessionDesktopLifecycleTest()
sessionDriverDelayedPaintAndReadErrorTest()
sessionDriverHeldEndpointTest()
sessionDriverLifecycleTest()
sessionDriverReentrantCancellationTest()
sessionDriverStalePaintTokenTest()
sessionDriverStaleWakeTokenTest()
startupBesideExecutableConfig()
startupDecoderLegacyParity()
startupDecoderProbeWiring()
stopResetsAndRetainsState()
EOF

# Selector listing: 83 unique functions, including one per topic, with no retired duplicates.
FUNCTIONS_OUT="${TMP_DIR}/functions.txt"
run_dispatcher -functions > "${FUNCTIONS_OUT}"
FUNCTION_COUNT="$(sed '/^$/d' "${FUNCTIONS_OUT}" | wc -l | tr -d ' ')"
[[ "${FUNCTION_COUNT}" -eq 83 ]] || fail "expected 83 selectors from -functions, got ${FUNCTION_COUNT}"
if sed '/^$/d' "${FUNCTIONS_OUT}" | sort | uniq -d | grep -q .; then
    fail "-functions contains duplicate selectors: $(sed '/^$/d' "${FUNCTIONS_OUT}" | sort | uniq -d | tr '\n' ' ')"
fi
for selector in \
    geometryDesktopHelperForwardsCore \
    cameraEngineParity \
    sourcePopup \
    sessionDriverLifecycleTest; do
    grep -Fxq "${selector}()" "${FUNCTIONS_OUT}" || fail "missing ${selector}() from -functions"
done
for retired in \
    geometryDerivation \
    resolutionCadenceGeometry \
    frameDeadlines \
    configuration \
    previewConfiguration \
    startupResolutionAndAlternatingConfiguration \
    complementaryDisplayImpulseRendering; do
    if grep -Fxq "${retired}()" "${FUNCTIONS_OUT}"; then
        fail "retired selector ${retired}() is still listed"
    fi
done

# Multi-topic focused selector routing at DPR 1 and DPR 2, including config lookup and probe selectors.
FOCUSED_SELECTORS=(
    geometryDesktopHelperForwardsCore
    cameraEngineParity
    sourcePopup
    sessionDriverLifecycleTest
    startupBesideExecutableConfig
    startupDecoderProbeWiring
    -platform offscreen
)
FOCUSED_EXPECTATIONS=(
    "GuiRenderingTest geometryDesktopHelperForwardsCore"
    "GuiInputTest cameraEngineParity"
    "GuiPopupTest sourcePopup"
    "GuiRunLifecycleTest sessionDriverLifecycleTest"
    "GuiRunLifecycleTest startupBesideExecutableConfig"
    "GuiRunLifecycleTest startupDecoderProbeWiring"
)
run_dispatcher "${FOCUSED_SELECTORS[@]}" > "${TMP_DIR}/focused-dpr1.txt"
QT_SCALE_FACTOR=2 QT_QPA_PLATFORM=offscreen \
    "${DISPATCHER}" "${FOCUSED_SELECTORS[@]}" > "${TMP_DIR}/focused-dpr2.txt"
for output in "${TMP_DIR}/focused-dpr1.txt" "${TMP_DIR}/focused-dpr2.txt"; do
    for suite in GuiRenderingTest GuiInputTest GuiPopupTest GuiRunLifecycleTest; do
        grep -Fq "Start testing of ${suite}" "${output}" ||
            fail "${output##*/} did not run ${suite}"
    done
    for expectation in "${FOCUSED_EXPECTATIONS[@]}"; do
        IFS=' ' read -r suite selector <<< "${expectation}"
        grep -Fq "PASS   : ${suite}::${selector}()" "${output}" ||
            fail "${output##*/} did not pass ${suite}::${selector}()"
    done
    if grep -Fq 'PASS   : GuiPopupTest::popupColorControl()' "${output}"; then
        fail "${output##*/} ran an unrequested popup selector"
    fi
    if grep -Fq 'PASS   : GuiRunLifecycleTest::runControls()' "${output}"; then
        fail "${output##*/} ran an unrequested run-lifecycle selector"
    fi
done

# Multi-selector same-topic filtering runs both requested cases and nothing else.
TWO_POPUP_OUT="${TMP_DIR}/two-popup.txt"
run_dispatcher sourcePopup restartDoesNotPersistColor -platform offscreen > "${TWO_POPUP_OUT}"
grep -Fq 'PASS   : GuiPopupTest::sourcePopup()' "${TWO_POPUP_OUT}" ||
    fail "two-selector popup run did not execute sourcePopup"
grep -Fq 'PASS   : GuiPopupTest::restartDoesNotPersistColor()' "${TWO_POPUP_OUT}" ||
    fail "two-selector popup run did not execute restartDoesNotPersistColor"
if grep -Fq 'PASS   : GuiPopupTest::popupColorControl()' "${TWO_POPUP_OUT}"; then
    fail "two-selector popup run executed an unrequested selector"
fi

# Direct focused topic binary invocation preserves its own selector filtering.
DIRECT_OUT="${TMP_DIR}/direct-topic.txt"
QT_QPA_PLATFORM=offscreen "${BUILD_DIR}/gui-popup-test" sourcePopup -platform offscreen > "${DIRECT_OUT}"
grep -Fq 'PASS   : GuiPopupTest::sourcePopup()' "${DIRECT_OUT}" ||
    fail "direct gui-popup-test focused run did not pass sourcePopup"
if grep -Fq 'PASS   : GuiPopupTest::popupColorControl()' "${DIRECT_OUT}"; then
    fail "direct gui-popup-test focused run executed an unrequested selector"
fi

# Parenthesized selectors listed by -functions are normalized before forwarding.
PAREN_OUT="${TMP_DIR}/parenthesized.txt"
run_dispatcher 'sourcePopup()' -platform offscreen > "${PAREN_OUT}"
grep -Fq 'PASS   : GuiPopupTest::sourcePopup()' "${PAREN_OUT}" ||
    fail "sourcePopup() did not run the popup selector"
if grep -Fq 'PASS   : GuiPopupTest::popupColorControl()' "${PAREN_OUT}"; then
    fail "sourcePopup() ran an unrequested popup selector"
fi
PAREN_PASS_COUNT="$(grep -c '^PASS' "${PAREN_OUT}")"
[[ "${PAREN_PASS_COUNT}" -eq 3 ]] ||
    fail "sourcePopup() expected 3 PASS lines (init, sourcePopup, cleanup), got ${PAREN_PASS_COUNT}"

# Unknown selectors fail non-zero.
if run_dispatcher noSuchSelector -platform offscreen >/dev/null 2>&1; then
    fail "unknown selector unexpectedly succeeded"
fi

# A single output file cannot represent more than one topic; reject before creating it.
for output_option in -o -output; do
    MULTI_OUT="${TMP_DIR}/multi-topic-${output_option#-}.txt"
    if run_dispatcher geometryDesktopHelperForwardsCore cameraEngineParity \
        "${output_option}" "${MULTI_OUT},txt" -platform offscreen >/dev/null 2>&1; then
        fail "multi-topic ${output_option} unexpectedly succeeded"
    fi
    [[ ! -e "${MULTI_OUT}" ]] || fail "multi-topic ${output_option} created ${MULTI_OUT}"
done

# Single-topic output forwarding still writes the QtTest report.
SINGLE_OUT="${TMP_DIR}/single-topic.txt"
run_dispatcher sourcePopup -o "${SINGLE_OUT},txt" -platform offscreen >/dev/null
[[ -s "${SINGLE_OUT}" ]] || fail "single-topic -o did not write ${SINGLE_OUT}"
grep -q 'sourcePopup' "${SINGLE_OUT}" || fail "single-topic report lacks sourcePopup"

# Synthetic sibling binaries cover dispatcher-only parsing, fan-out and exit-code paths.
FAKE_DIR="${TMP_DIR}/fake-bin"
FAKE_LOG="${TMP_DIR}/fake-calls.log"
export FAKE_LOG
mkdir -p "${FAKE_DIR}"
cp "${DISPATCHER}" "${FAKE_DIR}/space-view-test"
: > "${FAKE_LOG}"
cat > "${FAKE_DIR}/fake-topic" <<'SH'
#!/usr/bin/env bash
set -euo pipefail
topic="$(basename "$0")"
if [[ "${1:-}" == "-functions" ]]; then
    case "${topic}" in
        gui-rendering-test) printf '%s\n' 'fakeRendering()' 'fakeFail()' 'fakeCrash()' ;;
        gui-input-test) printf '%s\n' 'fakeInput()' ;;
        gui-popup-test) printf '%s\n' 'fakePopup()' ;;
        gui-run-lifecycle-test) printf '%s\n' 'fakeRun()' ;;
    esac
    exit 0
fi
printf '%s args=%s scale=%s\n' "${topic}" "$*" "${QT_SCALE_FACTOR:-unset}" >> "${FAKE_LOG}"
if [[ "${FAKE_FAIL_INPUT:-}" == "1" && "${topic}" == "gui-input-test" ]]; then
    exit 1
fi
case " $* " in
    *" fakeFail "*) exit 1 ;;
    *" fakeCrash "*) kill -KILL $$ ;;
esac
exit 0
SH
for name in gui-rendering-test gui-input-test gui-popup-test gui-run-lifecycle-test; do
    cp "${FAKE_DIR}/fake-topic" "${FAKE_DIR}/${name}"
    chmod +x "${FAKE_DIR}/${name}"
done
rm "${FAKE_DIR}/fake-topic"

# Selectorless invocation fans out to all four topics.
: > "${FAKE_LOG}"
QT_QPA_PLATFORM=offscreen "${FAKE_DIR}/space-view-test" -platform offscreen >/dev/null
[[ "$(grep -c '^gui-' "${FAKE_LOG}")" -eq 4 ]] ||
    fail "selectorless run did not execute all four topic binaries"
for topic in rendering input popup run-lifecycle; do
    grep -q "^gui-${topic}-test " "${FAKE_LOG}" ||
        fail "selectorless run skipped gui-${topic}-test"
done

# Selectorless invocation aggregates a failing child after running every topic.
: > "${FAKE_LOG}"
if FAKE_FAIL_INPUT=1 QT_QPA_PLATFORM=offscreen "${FAKE_DIR}/space-view-test" -platform offscreen >/dev/null 2>&1; then
    fail "selectorless run with a failing child unexpectedly succeeded"
fi
[[ "$(grep -c '^gui-' "${FAKE_LOG}")" -eq 4 ]] ||
    fail "selectorless failing run stopped before running all four topics"

# Selectorless output option is rejected before spawning children.
: > "${FAKE_LOG}"
if QT_QPA_PLATFORM=offscreen "${FAKE_DIR}/space-view-test" \
    -o "${TMP_DIR}/selectorless.txt" -platform offscreen >/dev/null 2>&1; then
    fail "selectorless -o unexpectedly succeeded"
fi
[[ ! -s "${FAKE_LOG}" ]] || fail "selectorless -o spawned topic children"
[[ ! -e "${TMP_DIR}/selectorless.txt" ]] || fail "selectorless -o created an output file"

# A failing or crashing child topic propagates as a non-zero dispatcher exit.
for selector in fakeFail fakeCrash; do
    : > "${FAKE_LOG}"
    if QT_QPA_PLATFORM=offscreen "${FAKE_DIR}/space-view-test" "${selector}" -platform offscreen >/dev/null 2>&1; then
        fail "${selector} child failure unexpectedly succeeded through dispatcher"
    fi
    grep -q '^gui-rendering-test ' "${FAKE_LOG}" ||
        fail "${selector} did not reach the rendering topic child"
done

# Qt/QtTest value-taking options are forwarded intact, not parsed as selectors.
: > "${FAKE_LOG}"
QT_QPA_PLATFORM=offscreen "${FAKE_DIR}/space-view-test" \
    -repeat 2 -perfcounter ticks -median 1 -minimumtotal 1 -minimumvalue 1 \
    -style fusion -session test-session \
    fakeRendering -platform offscreen >/dev/null
for token in \
    "-repeat 2" \
    "-perfcounter ticks" \
    "-median 1" \
    "-minimumtotal 1" \
    "-minimumvalue 1" \
    "-style fusion" \
    "-session test-session" \
    "fakeRendering"; do
    grep -Fq -- "${token}" "${FAKE_LOG}" ||
        fail "value-taking option or selector not forwarded: ${token}"
done

# The process environment, including the DPR scale factor, reaches topic children.
: > "${FAKE_LOG}"
QT_SCALE_FACTOR=2 QT_QPA_PLATFORM=offscreen "${FAKE_DIR}/space-view-test" \
    fakeRendering -platform offscreen >/dev/null
grep -Fq 'scale=2' "${FAKE_LOG}" ||
    fail "QT_SCALE_FACTOR=2 did not reach the child topic"

# CTest registration, DPR, and shared-resource lock metadata.
CTEST_JSON="${TMP_DIR}/ctest.json"
ctest --test-dir "${BUILD_DIR}" --show-only=json-v1 > "${CTEST_JSON}"
python3 - "${CTEST_JSON}" "${BUILD_DIR}" <<'PY'
import json
import os
import sys

with open(sys.argv[1], encoding="utf-8") as handle:
    data = json.load(handle)
tests = {test["name"]: test for test in data.get("tests", [])}
build_dir = os.path.realpath(sys.argv[2])
topics = ("rendering", "input", "popup", "run-lifecycle")


def properties(test):
    return {entry["name"]: entry.get("value") for entry in test.get("properties", [])}


def as_list(value):
    if value is None:
        return []
    return value if isinstance(value, list) else [value]


expected_topic_cases = [
    f"space-view-{topic}{suffix}" for topic in topics for suffix in ("", "-dpr2")
]
expected_gui_cases = set(expected_topic_cases) | {"space-view-dispatcher"}
for name in sorted(expected_gui_cases):
    assert name in tests, f"missing CTest registration {name}"
actual_gui_cases = {name for name in tests if name.startswith("space-view")}
assert actual_gui_cases == expected_gui_cases, (
    f"GUI suite registrations differ from expected: {sorted(actual_gui_cases)}"
)

for name in expected_gui_cases:
    locks = as_list(properties(tests[name]).get("RESOURCE_LOCK"))
    assert "desktop-display" in locks, f"{name} lacks desktop-display lock: {locks}"

for name in expected_topic_cases:
    topic = next(topic for topic in topics if name.startswith(f"space-view-{topic}"))
    command = tests[name].get("command", [])
    assert command and os.path.basename(command[0]) == f"gui-{topic}-test", (
        f"{name} runs the wrong command: {command}"
    )
    assert command[1:] == ["-platform", "offscreen"], (
        f"{name} lacks the offscreen platform arguments: {command}"
    )
    working_directory = properties(tests[name]).get("WORKING_DIRECTORY")
    assert working_directory and os.path.realpath(working_directory) == build_dir, (
        f"{name} runs from {working_directory!r}, expected {build_dir!r}"
    )
    locks = as_list(properties(tests[name]).get("RESOURCE_LOCK"))
    if "run-lifecycle" in name:
        assert "clock" in locks, f"{name} lacks clock lock: {locks}"
    else:
        assert "clock" not in locks, f"{name} unexpectedly locks clock: {locks}"
    environment = as_list(properties(tests[name]).get("ENVIRONMENT"))
    scale_entries = [entry for entry in environment if entry.startswith("QT_SCALE_FACTOR=")]
    if name.endswith("-dpr2"):
        assert "QT_SCALE_FACTOR=2" in scale_entries, (
            f"{name} lacks QT_SCALE_FACTOR=2: {environment}"
        )
    else:
        assert not scale_entries, f"{name} unexpectedly sets a DPR scale: {environment}"

dispatcher_command = tests["space-view-dispatcher"].get("command", [])
assert dispatcher_command and os.path.basename(dispatcher_command[1]) == "dispatcher-compat-test.sh", (
    f"space-view-dispatcher runs the wrong script: {dispatcher_command}"
)
dispatcher_working_directory = properties(tests["space-view-dispatcher"]).get("WORKING_DIRECTORY")
assert dispatcher_working_directory and os.path.realpath(dispatcher_working_directory) == build_dir, (
    f"space-view-dispatcher runs from {dispatcher_working_directory!r}, expected {build_dir!r}"
)
dispatcher_locks = as_list(properties(tests["space-view-dispatcher"]).get("RESOURCE_LOCK"))
assert "clock" not in dispatcher_locks, (
    f"space-view-dispatcher must not add the clock lock: {dispatcher_locks}"
)

for name, test in tests.items():
    if name in expected_gui_cases:
        continue
    locks = as_list(properties(test).get("RESOURCE_LOCK"))
    assert not locks, f"non-GUI test {name} unexpectedly locks resources: {locks}"
PY

echo "dispatcher compatibility checks passed"
