---
title: "Replay pointer input and camera motion"
type: feature
ticket: "1"
created: "2026-12-28"
status: done
baseline_revision: "06351d55788d7bb053a00a3a032229549f173972"
route: full
route_source: auto
risk: high
review: thorough
review_source: pinned
lenses_ran: [blind-hunter, edge-case-hunter, verification-gap, intent-alignment, repo-rules]
review_loop_iteration: 0
followup_review_recommended: false
context:
  - "_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md"
  - "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"
  - "TESTING.md"
warnings: [oversized]
deferred: []
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05; INV-1, INV-3

**Problem:** Pointer gestures and camera motion live only in the Qt `SpaceView` handler, so the interaction engine cannot replay or test them without Qt. The desktop must keep its live Qt path while a Qt-free plain-value API reproduces its gesture, camera and wheel policy.

**Approach:** Add Qt-free `chaos-interaction` values `Camera`/`Quaternion`/`WheelInput` and `InputEngine`, independent `camera-test` and `input-test` suites, and a Qt parity check against the unchanged live `SpaceView` path.

## Boundaries & Constraints

**Always:** INV-1: only `Simulation` writes run state; gestures and camera never mutate or advance it. INV-3: camera and zoom respond in Stopped, Running, Paused and Held without changing simulation state. Orbit about the origin: axis `(dy, dx, 0)`, angle `0.5° · length(delta)`, premultiply and normalize. Wheel: vertical angle then pixel-Y fallback, ignore zero/horizontal, 960 units per doubling, clamp `log2Zoom` to `[-12, 12]`. GUI resolves the 24×24 source box and consumes overlay presses: background left drag orbits immediately; source left press plus below-threshold source release requests the source popup; source drag at/above the supplied Manhattan threshold orbits instead and suppresses popup; cancel discards pending click; right press on scene including source requests resolution. Pure code is C++17 with no Qt headers or link edge.

**Never:** No I2 session/scheduling/presentation, popup layout, Qt hit testing/event conversion, Step, scientific interactions, or tools/database work. Do not wire `SpaceView` to interaction or change `src/config.toml`, simulation behavior, or existing tests. No second simulation writer or time advance.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-01, REQ-02 | Background drag | Left press scene, held-left moves | Immediate orbit delta per move; no popup | Moves without active left press/mask ignored |
| REQ-02 | Source click/threshold | Source press and below-threshold source release; off-source release; press off source | Source popup only when press and release hit source below threshold, no orbit | At/above threshold or off-target release suppresses popup |
| REQ-02, REQ-03 | Source drag anchor | Source press, moves below then at/above threshold | Below: no orbit; crossing orbits full press-to-current delta, clears click; later moves incremental | Release after drag emits no popup |
| REQ-02 | Cancellation | Pending click or active drag + cancel | Discard pending click and drag; later move/release emits no orbit or popup | Cancel with no gesture is a no-op |
| REQ-02 | Right press and overlay | Right press on scene/source/overlay; pointer on overlay | Scene/source right press requests resolution popup; overlay/right release emit nothing | Overlay ignored; camera and simulation unchanged |
| REQ-03 | Orbit matrix | Coalesced/split diagonal, different-axis order, vertical crossing/reversal, zero delta | Matches S0 golden values and independent Rodrigues oracle within 1e-5; reversal restores identity; unit quaternion | Zero/degenerate delta no-op |
| REQ-03 | Wheel/zoom | Vertical angle, pixel fallback, horizontal/zero, non-default zoom, both clamps | Vertical angle first else pixel-Y; zero/horizontal ignored; clamp `[-12, 12]` | Zero/horizontal at any zoom leaves state exact |
| REQ-01, REQ-03, INV-3 | Phase isolation | S4 fixture simulation in Stopped/Running/Paused/Held with gesture/camera/wheel input | Camera/input respond in every phase; snapshot and revision unchanged; no advance | Zero input leaves state exact |
| REQ-04, REQ-05 | Isolation and live path | GUI-off configure/build and desktop build; Qt parity check | Eight pure suites pass without Qt; desktop keeps Qt handler; parity within 1e-5 | Any Qt include/link in pure target or GUI switch fails gate |

</intent-contract>

## Code Map

- `src/interaction/CMakeLists.txt` -- define `chaos-interaction` static library (`camera.cpp/.h`, `input.cpp/.h`), `cxx_std_17`, PUBLIC include `${PROJECT_SOURCE_DIR}/src`; no Qt. Link `chaos-simulation` only to `input-test` until I2 needs a session edge.
- `src/interaction/camera.h`, `src/interaction/camera.cpp` -- plain `chaos::interaction::Quaternion {w,x,y,z}`, `WheelInput {angleX,angleY,pixelX,pixelY}`, `Camera {orientation, log2Zoom, orbit(dx,dy), applyWheel(WheelInput)}`. Match `src/space-view.cpp:1635-1646` orbit and `1676-1687` wheel; leave desktop untouched.
- `src/interaction/input.h`, `src/interaction/input.cpp` -- `PointerAction`, bitmask `PointerButton {None,Left,Right}`, `HitTarget {Scene,Source,Overlay}`, `PointerInput {action, changedButton, heldMask, x, y, target, dragThreshold}`, `PointerEffects`, and `InputEngine` owning `Camera` with pointer/wheel dispatch and const camera view. Mirror `src/space-view.cpp:1612-1674`; keep drag anchor at press until source threshold crossing.
- `tests/interaction/CMakeLists.txt` -- register `camera-test` as `chaos-interaction-camera` and `input-test` as `chaos-interaction-input`; link `chaos-interaction`, plus `chaos-simulation` for `input-test`.
- `tests/interaction/camera-test.cpp` -- independent Rodrigues/quaternion and wheel oracle plus S0 golden values from `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-s0-baseline/tickets/story-capture-the-green-desktop-baseline-fixtures.json` (`input_expectations.camera`, `wheel_zoom`); cover all orbit/wheel matrix rows.
- `tests/interaction/input-test.cpp` -- scripted S0 pointer replay and S4 fixture simulation phase/isolation checks via `../simulation/fixtures.h` and `simulation/simulation.h`.
- `src/space-view-test.cpp`, `src/gui/CMakeLists.txt` -- add `cameraEngineParity` exercising live Qt orbit/wheel/source-threshold paths against `Camera` within 1e-5; link `chaos-interaction` only to `space-view-test`.

## Tasks & Acceptance

**Execution:**
- [x] `src/interaction/camera.h`, `src/interaction/camera.cpp` -- implement plain quaternion camera and wheel policy -- REQ-01/REQ-03.
- [x] `src/interaction/input.h`, `src/interaction/input.cpp` -- implement plain pointer gesture arbitration with camera -- REQ-01/REQ-02/REQ-03.
- [x] `src/interaction/CMakeLists.txt` -- define Qt-free interaction library -- REQ-04.
- [x] `tests/interaction/CMakeLists.txt`, `tests/interaction/camera-test.cpp` -- register and prove camera matrix -- REQ-03/REQ-04.
- [x] `tests/interaction/input-test.cpp` -- register and prove S0 gesture replay and S4 phase isolation -- REQ-01/REQ-02/INV-1/INV-3.
- [x] `src/space-view-test.cpp`, `src/gui/CMakeLists.txt` -- add live-path parity without switching desktop -- REQ-05.
- [x] `TESTING.md`, `AGENTS.md`, `bmad-maintenance.md` -- record suites, commands, ownership and Qt-only residual checks -- REQ-04/REQ-05.

**Acceptance Criteria:**
- REQ-01: WHEN pointer input with changed button, held mask, coordinates, hit target and drag threshold is dispatched, the engine shall consume plain values and compile without Qt types/headers.
- REQ-02: WHEN left/right presses, source moves, releases, threshold crossings, cancellations or overlay inputs replay, the engine shall produce the source click, immediate background orbit, source drag orbit, cancellation discard and resolution popup intents in the matrix.
- REQ-03: WHEN orbit and wheel inputs replay, the camera shall match existing quaternion orbit and clamped log2 zoom rules within 1e-5 with unit orientation.
- REQ-04: WHEN configured with `CHAOS_BUILD_GUI=OFF`, Qt discovery disabled and testing enabled, the eight pure suites including camera and input shall build and pass without Qt headers or linkage.
- REQ-05: WHEN the desktop builds and suites run, `SpaceView` shall remain on its live Qt path and Qt parity shall agree with pure camera within 1e-5.
- INV-1, INV-3: WHEN gestures or camera/wheel inputs run in any Stopped, Running, Paused or Held phase, simulation snapshot and revision shall remain unchanged and no frame shall advance.

## Implementation Notes

- Added the Qt-free `chaos-interaction` static library with plain-value `Camera`/`Quaternion`/`WheelInput` and `InputEngine`/`PointerInput`/`PointerEffects`; no Qt includes or links in `src/interaction` or `tests/interaction`.
- Gesture policy mirrors the unchanged live `SpaceView` path, including source press anchor until the Manhattan threshold crosses, immediate background orbit, pending-click cancellation and overlay handling; a left release over an overlay now also clears the left gesture so stale state cannot leak into later events.
- Registered pure suites `chaos-interaction-camera` (`camera-test`) and `chaos-interaction-input` (`input-test`), linked `chaos-simulation` only to `input-test`, and linked `chaos-interaction` only to `space-view-test` for `cameraEngineParity`.
- `camera-test` uses S0 golden values, S0 axis values, negative-delta/inverse checks and an independent Rodrigues basis oracle; `input-test` covers S0 gesture matrix, custom thresholds 50/4, diagonal Manhattan thresholding, combined masks, cancellation, overlay release clearing and S4 phase isolation in all four phases.
- Updated `TESTING.md`, `AGENTS.md` and `bmad-maintenance.md` with the eight-suite Qt-free roster, AD-18 interaction ownership, Qt-only residual checks and an I1 S0-intent replay mapping.

## Plan Change Log

- None: the `intent-contract` and plan tasks were not amended during implementation or review.

## Review Triage Log

### 2026-12-28 — Review pass

- verdicts: 32 findings — high 0, medium 9, low 13, false 10, maybe-false 0
- findings:
  - `[low]` `[patch]` `TESTING.md` overclaimed clamped-zoom zero/horizontal coverage — verified true; fixed by adding zero/horizontal no-op checks at both `±12` clamp edges in `camera-test`.
  - `[low]` `[patch]` `TESTING.md` overclaimed an independent wheel oracle — verified true; fixed by describing wheel coverage as S0 golden values plus property/clamp/no-op checks.
  - `[false]` `[reject]` Non-finite `angleY` prevents `pixelY` fallback — spec defines fallback only for zero vertical delta; safely ignoring non-finite input avoids NaN zoom, and production `InputEngine` cannot reach corruption.
  - `[low]` `[reject]` Public `Camera` fields can hold invalid state (`log2Zoom` NaN makes `applyWheel` return true) — verified in code, but no production path writes invalid zoom; fixing it adds a guard for unreachable invalid state, so rejected as low.
  - `[low]` `[patch]` `Camera::orbit` returned true for underflowing tiny deltas — verified true; fixed by returning whether components actually changed and added denorm-min tests.
  - `[false]` `[reject]` `Camera::orbit` rejects huge finite deltas whose `hypot` overflows — verified; rejecting an unrepresentable rotation length is safe degenerate-input handling, not a defect.
  - `[false]` `[reject]` Hardcoded `960` does not couple to Qt default delta — spec fixes 960 units per doubling and `cameraEngineParity` guards live divergence.
  - `[false]` `[reject]` `dispatchWheel` has no overlay target — `WheelInput` is a plain delta value by plan; overlay ignore applies to pointer input, and wheel remains global.
  - `[low]` `[reject]` Overlay move during active drag leaves drag anchor — verified; cumulative motion from the last delivered scene point matches live implicit-grab behavior and no requirement defines a different overlay-drag outcome.
  - `[false]` `[reject]` Move without Left leaves pending state so later source release pops up — verified; press+release source below threshold is the required click and matches live `SpaceView` release logic; the intervening no-left move is ignored.
  - `[low]` `[reject]` Non-finite press coordinates poison anchors — verified; state remains memory-safe, orbit/popup are suppressed, and the next finite move recovers; guarding invalid coordinates adds a branch for unreachable production input.
  - `[medium]` `[patch]` PointerButton bitmask operators and combined held masks were untested — verified true; fixed with operator assertions and a `Left | Right` held-mask orbit test.
  - `[medium]` `[patch]` `camera-test` repeated production quaternion math and lacked negative-delta checks — verified true; fixed by removing the duplicated quaternion oracle/comparison, retaining the independent Rodrigues basis oracle and adding negative/inverse checks.
  - `[low]` `[patch]` `camera-test` missed wheel orientation-invariance and non-finite `pixelY` cases — verified true; fixed with `applyWheelSameOrientation` assertions across wheel cases and non-finite `pixelY` tests.
  - `[low]` `[patch]` `input-test` source-box comment overclaimed 24×24 hit testing — verified; fixed by clarifying that Qt owns the hit box and these cases exercise supplied `HitTarget` values.
  - `[false]` `[reject]` Parity test leaves orbit/wheel views hidden and omits cancellation/right-press parity — hidden `QTest` events work (existing tests use them), plan only requires camera parity, and cancellation/right/overlay stay covered by pure and retained Qt tests.
  - `[false]` `[reject]` Plan tasks/notes incomplete during review — administrative plan state only, no code defect or deviation; finalized below.
  - `[medium]` `[patch]` Overlay left release left the left gesture active — verified true; fixed in `src/interaction/input.cpp` and added overlay release tests proving no stale orbit/popup.
  - `[low]` `[reject]` Left press with NaN/infinite coordinates stores non-finite anchors — verified safe suppression and recovery as above; low rejected for unreachable input and added guard complexity.
  - `[low]` `[reject]` Negative/NaN `dragThreshold` makes comparisons false — invalid supplied threshold is outside the contract; sanitizing would add a branch for malformed callers.
  - `[low]` `[reject]` `Camera` `log2Zoom` NaN makes `applyWheel` return true — same unreachable invalid-state guard as above; rejected low.
  - `[medium]` `[patch]` Non-default `dragThreshold` values were never dispatched — pre-verified gap; fixed with threshold 50 and 4 below/at click-versus-drag tests.
  - `[medium]` `[patch]` Diagonal source drags did not pin Manhattan metric — pre-verified gap; fixed with `(5,4)` below and `(6,4)` at-threshold diagonal tests.
  - `[low]` `[patch]` Combined held-button masks were never tested — pre-verified gap; fixed with bitmask operator and `Left | Right` move coverage.
  - `[medium]` `[patch]` Other finding: overlay release did not clear gesture state — verified and fixed together with the overlay-release patch and tests.
  - `[medium]` `[patch]` Story verification lacked per-S0-intent replay mapping — verified true in `TESTING.md`; fixed by adding the I1 S0-intent replay and Qt-only residual mapping table.
  - `[false]` `[reject]` Tests embed golden constants instead of reading S0 JSON at runtime — plan asks S0 golden values and scripted replay; embedded S0 constants cover those intents without test-time artifact parsing.
  - `[false]` `[reject]` Parity covers subset of Qt behavior — plan requires live orbit/wheel/source-threshold parity only; hit testing, events, overlay routing remain retained Qt checks and are documented.
  - `[false]` `[reject]` Simulation isolation is structural and tested alongside engine — I1 intentionally leaves `SpaceView` live and pure target unlinked to simulation; S4 phase-isolation test satisfies INV-1/INV-3.
  - `[medium]` `[patch]` `camera-test` oracle repeated production expressions — verified against `TESTING.md` conventions; fixed with the independent Rodrigues basis oracle and S0 golden values.
  - `[medium]` `[patch]` `input-test` `rotationAboutY` repeated production orbit math — verified; fixed by replacing it with S0 golden axis values and an independent basis comparison.
  - `[low]` `[patch]` `TESTING.md` suite claims mismatched wheel tests — verified; fixed by aligning suite descriptions with actual wheel/no-op/clamp tests.

### 2026-12-28 — Review pass (follow-up)

- verdicts: 25 findings — high 0, medium 1, low 17, false 7, maybe-false 0
- findings:
  - `[low]` `[reject]` carried: Overlay move during active drag leaves the drag anchor — prior pass verified cumulative motion from the last delivered scene point matches live implicit-grab behavior and no requirement defines non-collinear overlay-drag parity; this path is unchanged.
  - `[false]` `[reject]` Right press always requests resolution even when the live popup is visible — verified: the engine has no popup-visibility input and the contract explicitly requires scene/source right press to request resolution; popup visibility and presentation belong to the GUI layer.
  - `[low]` `[patch]` `camera.h` omitted the selected non-finite wheel rule — verified; fixed by documenting exact-zero pixel-Y fallback and non-finite selected-delta no-op.
  - `[low]` `[patch]` Camera tests lacked non-finite `angleY` with finite `pixelY` and dual non-finite cases — verified; fixed by adding rejection cases with finite `pixelY` and both components non-finite.
  - `[low]` `[patch]` Wheel orientation preservation was tested only from identity — verified; fixed by adding rotated non-default orientation wheel assertions.
  - `[low]` `[patch]` Parity source threshold hardcoded offsets 5/14 while reading `startDragDistance` — verified; fixed by deriving below/crossing offsets from the platform threshold while keeping the below point inside the source box.
  - `[low]` `[patch]` Parity wheel cases omitted angle+pixel priority and horizontal pixel-only — verified; fixed by adding three wheel parity cases.
  - `[low]` `[patch]` `PointerInput::dragThreshold` default 10.0 undocumented — verified; fixed by documenting the default as a convenience and telling Qt callers to pass `QApplication::startDragDistance()`.
  - `[low]` `[patch]` Combined `changedButton` bitmask ignored by exact equality checks — verified; fixed with `hasButton` checks for left/right press, left release and overlay release plus combined-mask tests.
  - `[low]` `[reject]` carried: Non-finite coordinate guards inconsistent across press/move/release — prior pass verified non-finite press anchors stay memory-safe, suppress orbit/popup and recover on the next finite input; guarding unreachable malformed input adds branches.
  - `[low]` `[patch]` Input tests lacked recovery after Cancel and overlay release — verified; fixed by adding fresh source click, drag and wheel assertions after reset.
  - `[low]` `[patch]` Input tests lacked state transitions (re-press, right press and wheel during drag) — verified; fixed by adding `checkGestureStateTransitions` coverage.
  - `[low]` `[reject]` Duplicated harness/helpers across the two interaction suites — verified duplication exists but causes no correctness harm; extracting a shared header would couple independently owned suites for minimal benefit and is more than a direct correction.
  - `[false]` `[reject]` `expectZoom` scale tolerance is loose at small scale — refuted: `expectZoom` first pins `log2Zoom` within 1e-9, so the scale assertion cannot hide a zoom defect; the max-scale tolerance is 1e-5 relative.
  - `[low]` `[patch]` Unused includes and unexplained exhaustive Cancel case — verified; fixed by removing unused `<vector>`/`<utility>` includes and commenting the exhaustive Cancel case.
  - `[low]` `[patch]` `TESTING.md` overclaimed non-finite wheel fallback and identity-only orientation coverage — verified; fixed by rewording to no-op guards and default/rotated orientation preservation.
  - `[false]` `[reject]` Story contract/matrix did not state overlay release gesture clearing — plan-file wording only; overlay release emits no effects and leaves camera and simulation unchanged, so no code defect or deviation exists.
  - `[false]` `[reject]` Story Verification lacked observed command results — plan-file record only; observed outcomes are recorded in this pass's Auto Run Result.
  - `[false]` `[reject]` Story triage log duplicated the overlay-release row and summary count — prior plan-file accounting only; names no code defect or deviation.
  - `[false]` `[reject]` Story lacked a residual-risk section — plan-file documentation only; Qt-only residual checks are documented in `TESTING.md` and this pass's Auto Run Result.
  - `[low]` `[patch]` Combined `changedButton` bitmask ignored (edge-case duplicate) — same defect as the blind-hunter finding; fixed with `hasButton` checks and combined-mask tests.
  - `[medium]` `[patch]` Negative and sign-mixed source drags did not pin the Manhattan absolute threshold — pre-verified gap; fixed by adding below/above negative-axis, sign-mixed and negative release-at-threshold cases to `input-test`.
  - `[low]` `[patch]` Zero-delta active drag did not assert `cameraChanged == false` — pre-verified gap; fixed by adding a same-coordinate active-drag move assertion in `input-test`.
  - `[false]` `[reject]` carried: Diff implements pure API and narrow Qt parity while GUI hit testing/overlay/right/cancel remain on the unchanged Qt path — prior pass rejected the same parity-subset claim; the layered reading is defensible, REQ-05 asks for pure camera parity within `1e-5`, and Qt-only residuals are documented.
  - `[low]` `[patch]` `TESTING.md` lines 25/40 claimed non-finite fallback that the code rejects — same documentation defect as the blind-hunter finding; fixed with the no-op guard wording.

## Design Notes

- `InputEngine` owns `Camera`; pointer dispatch returns orbit/popup effects while updating the camera, so a session can observe repaint intent and camera values. `Camera` remains separately testable and matches `space-view-test` parity.
- The source drag anchor stays at press while below threshold; crossing applies the full press-to-current delta in one orbit, matching the live handler. Overlay targets are ignored so future sessions cannot orbit or open popups behind popups.
- `Camera::orbit` ignores zero/non-finite deltas and `applyWheel` ignores zero/horizontal input so degenerate input cannot corrupt unit orientation or clamped zoom.

## Verification

**Commands:**
- `cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-core --parallel 3 && ctest --test-dir build/chaos-core --output-on-failure --no-tests=error` -- expected: 8/8 pure suites pass including `chaos-interaction-camera` and `chaos-interaction-input`.
- `./src/compile.sh && cmake --build build/space-view --parallel 3` -- expected: desktop configure and all targets build.
- `./build/space-view/space-view-test cameraEngineParity diagonalOrbitIgnoresEventCoalescing orbitThroughVerticalAndRestart wheelDirectionAndLimits previewAndGestures -platform offscreen` -- expected: focused Qt parity and retained checks pass.
- `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` -- expected: 10/10 suites (2 Qt, 8 pure) pass with no skips.
- `git diff --exit-code 06351d55788d7bb053a00a3a032229549f173972 -- src/config.toml` -- expected: clean.
- `grep -RInE '#include[[:space:]]*[<"]Q|Qt6::' src/interaction tests/interaction src/interaction/CMakeLists.txt tests/interaction/CMakeLists.txt` -- expected: no matches.

## Auto Run Result

Status: built

**Summary of implemented change:** Follow-up thorough review pass on the Qt-free `chaos-interaction` camera/pointer engine, its pure suites, the Qt live-path parity test and documentation. Patches tightened wheel non-finite/orientation coverage, Manhattan threshold signs, combined `changedButton` handling, gesture state-transition/recovery coverage, threshold-derived parity offsets, wheel parity cases and wheel documentation. `SpaceView` remains on its unchanged live Qt handler; no simulation or config behavior changed.

**Files changed in this pass:**
- `src/interaction/input.cpp` — combined `changedButton` handled with `hasButton`; exhaustive Cancel case commented.
- `src/interaction/input.h` — documented caller-supplied `dragThreshold` default versus Qt's `startDragDistance()`.
- `src/interaction/camera.h` — documented exact-zero pixel-Y fallback and non-finite selected-delta no-op.
- `tests/interaction/camera-test.cpp` — added mixed non-finite wheel cases, rotated-orientation preservation checks and removed unused include.
- `tests/interaction/input-test.cpp` — added zero-delta drag, negative/sign-mixed Manhattan threshold, reset recovery, combined-mask and gesture state-transition coverage; removed unused include.
- `src/space-view-test.cpp` — derived parity source-threshold offsets from `startDragDistance()`, added wheel priority/horizontal-pixel parity cases and removed unused include.
- `TESTING.md` — aligned camera/input suite descriptions with the expanded no-op guard and test coverage.
- `_bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/tickets/epic-i1-input-camera/tickets/story-replay-pointer-input-and-camera-motion-result.md` — appended this follow-up triage log and result.

**Review findings breakdown:** 25 findings reported (0 high, 1 medium, 17 low, 7 false). 15 findings patched across 13 entries (1 medium, 12 low entries; 14 low findings plus 1 medium finding); 0 deferred; 10 rejected (7 false and 3 low). Patched items covered wheel docs and mixed non-finite/rotated-orientation tests, threshold-derived parity offsets and wheel parity cases, combined changedButton masks, input recovery/state-transition/negative-Manhattan/zero-delta tests, unused includes and `TESTING.md` wording. Rejected findings were plan-only documentation/accounting items, refuted tolerance/parity-scope claims, duplication refactor, and carried prior low rejections for unreachable non-finite coordinates and overlay-drag anchor semantics.

**Follow-up review recommendation:** false — follow-up pass patched no `high` finding, so the work has converged.

**Verification performed:**
- Qt-free core gate fresh configure/build/CTest: 8/8 passed (`chaos-interaction-camera`, `chaos-interaction-input` included).
- `./src/compile.sh && cmake --build build/space-view --parallel 3`: desktop configure and all targets built.
- Focused Qt parity/retained checks (`cameraEngineParity diagonalOrbitIgnoresEventCoalescing orbitThroughVerticalAndRestart wheelDirectionAndLimits previewAndGestures -platform offscreen`): 7 passed, 0 failed, 0 skipped.
- `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure`: 10/10 passed (456.32 s).
- `src/config.toml` unchanged from baseline; interaction source/tests/CMake contain no Qt include or Qt6 link.

**Residual risks:** Real Qt 24×24 source hit testing, `QMouseEvent`/`QWheelEvent` conversion, `QApplication::startDragDistance` default, popup/overlay routing/consumption, popup-visible right-click suppression and live Qt event delivery remain Qt-only checks on the unchanged live path until the later GUI migration.

