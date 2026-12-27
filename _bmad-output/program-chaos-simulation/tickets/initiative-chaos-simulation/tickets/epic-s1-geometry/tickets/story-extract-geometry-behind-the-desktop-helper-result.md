---
title: "Extract geometry behind the desktop helper"
type: refactor
ticket: 1
created: '2026-12-27'
status: built
baseline_revision: '3d21b574e5b1a01d9d3d28e3b36a515e09cabb05'
route: full
route_source: auto
risk: high
review: thorough
review_source: pinned
lenses_ran: ["blind-hunter", "edge-case-hunter", "verification-gap", "intent-alignment", "repo-rules"]
review_loop_iteration: 0
followup_review_recommended: false
context:
  - "_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md"
  - "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"
  - "AGENTS.md"
  - "TESTING.md"
warnings: []
deferred:
  - summary: >-
      Update AGENTS.md "Running and verifying" after this story to mention the
      Qt-free chaos-simulation suite, the CHAOS_BUILD_GUI gate and the new
      geometry test executable.
    evidence: |-
      AGENTS.md:48 still says the automated suite runs only the default and DPR 2
      offscreen Qt cases, while CTest now registers chaos-simulation as a third
      case and TESTING.md documents the Qt-free gate. The fix edits an
      agent-context file, so review triage defers it.
    location: >-
      AGENTS.md:48
    severity: low
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04; INV-2, INV-3

**Problem:** Emission geometry is implemented in Qt-facing `src/emission.cpp`, so an independent consumer cannot calculate the source and shells without Qt.

**Approach:** Add a Qt-free `chaos-simulation` core with geometry types and calculation, keep the legacy desktop helper as a forwarding compatibility adapter, and prove the same equations with a Qt-free matrix suite and both build gates.

## Boundaries & Constraints

**Always:** INV-2: source starts at the origin and follows +x at AV × expansion rate. INV-3: radius is elapsed simulation time distance. Preserve clamping to frames 0–600, resolution below 1 falling back to 1, exact shell order/count, and positive-radius shells only. The core target uses standard C++ only, with module value types in a namespace and a signed 64-bit frame type.

**Never:** Do not change display roles/classification, startup readers, the live `EmissionClock`, GUI behavior, camera/projection, or `src/config.toml`; do not remove legacy helpers or callers; do not require Qt discovery, Qt Test or Qt autogeneration in the core branch; do not delete or weaken existing desktop checks.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-01, INV-2, INV-3 | Geometry matrix | Frames 0–600 × AV {0, 0.5, 1, 2, 7.25} × N {1, 2, 5, 10} | `sourceX=AV·frame/60`; count `ceil(N·frame/60)`; ordered `k=0…count−1` with `emission=k`, `resolution=N`, `emissionTime=k/N`, `centerX=AV·k/N`, `radius=frame/60−k/N>0`; doubles within `1e-9` | No error expected |
| REQ-01, REQ-02 | Adapter and boundaries | Global desktop `simulationGeometry`; frame outside 0–600; N<1; frame 0; frame 60 | Adapter matches core across matrix; clamps/defaults as before; frame 0 empty; frame 60 excludes zero-radius `e=1` | No error expected |
| REQ-03 | Qt-free gate | `CHAOS_BUILD_GUI=OFF`, `BUILD_TESTING=ON`, `CMAKE_DISABLE_FIND_PACKAGE_Qt6=ON` | Configure, build and CTest pass genuinely without Qt includes or links | Configuration/build must fail the gate if Qt is still required |
| REQ-04 | Desktop gate | Clean desktop configure/build, both DPR suites, baseline config bytes | Compile/build succeed, both registered suites pass, config unchanged | Any failed/newly skipped gate blocks promotion |

</intent-contract>

## Code Map

- `CMakeLists.txt` — currently unconditional Qt discovery/setup and one mixed `space-view` library; split pure targets from GUI branch.
- `src/emission.h`, `src/emission.cpp:14-31` — current `WaveGeometry`, `SimulationGeometry`, constants and geometry implementation; keep public names as compatibility aliases/forwarder.
- `src/space-view.cpp`, `src/space-view-test.cpp` — existing consumers/callers of the global helper; preserve them.
- `src/simulation/geometry.h`, `src/simulation/geometry.cpp` — new pure module location and implementation.
- `tests/simulation/geometry-test.cpp` — new plain C++ Qt-free test executable.
- `TESTING.md` — document the new pure suite and gate.

## Tasks & Acceptance

**Execution:**
- [x] `CMakeLists.txt` — add `CHAOS_BUILD_GUI` default ON, define pure `chaos-simulation` library and Qt-free test always when testing is enabled, and move Qt discovery/setup/Widgets/Test/GUI executables inside the GUI branch; preserve existing target names and tests.
- [x] `src/simulation/geometry.h` — add the pure `chaos::simulation` frame constants and geometry value types/declaration.
- [x] `src/simulation/geometry.cpp` — implement the existing geometry equations with no Qt dependency.
- [x] `src/emission.h`, `src/emission.cpp` — alias the pure types/constants and forward the existing `qint64` helper to the pure implementation.
- [x] `tests/simulation/geometry-test.cpp` — add an independent plain-C++ equation oracle, full matrix and boundary checks.
- [x] `src/space-view-test.cpp` — add a focused desktop adapter-vs-core matrix check beside the geometry tests; keep existing geometry/projection tests intact.
- [x] `TESTING.md` — document the Qt-free suite command and geometry test ownership.

**Acceptance Criteria:**
- REQ-01: WHEN the core geometry is queried for any matrix frame, AV and N, it shall return the specified source and ordered positive-radius shells within `1e-9`.
- REQ-02: WHEN the legacy desktop helper is called, it shall return the same geometry through the pure implementation without changing its signature or callers.
- REQ-03: WHEN configured with GUI disabled and Qt discovery disabled, the core and its test shall configure, build and pass CTest without Qt.
- REQ-04: WHEN the desktop gate runs from the recorded baseline, the app and tests shall build, both registered DPR suites shall pass, and `src/config.toml` shall remain unchanged.

## Implementation Notes

- Added pure `chaos-simulation` core in `src/simulation/geometry.{h,cpp}` and plain C++ oracle in `tests/simulation/geometry-test.cpp`; `src/emission.h` keeps compatibility aliases/constants and `src/emission.cpp` forwards the legacy helper.
- Added `geometryDesktopHelperForwardsCore` to `src/space-view-test.cpp` and documented the Qt-free gate in `TESTING.md`; no production GUI, role, clock or startup-config behavior changed.
- Verification on the story change (`f7bae2b` on top of baseline `3d21b574e5b1a01d9d3d28e3b36a515e09cabb05`): Qt-free configure/build/CTest passed (`chaos-simulation`); desktop compile/build passed; CTest registered `chaos-simulation`, `space-view`, `space-view-dpr2` and all passed (`497.24 s`); focused geometry/adapter checks passed; `src/config.toml` unchanged.
- S0 mapping: `geometryDerivation` and `resolutionCadenceGeometry` remain desktop compatibility checks; the full frame/AV/N matrix and independent equations now belong to `chaos-simulation` (`geometry-test`), with focused adapter parity in `geometryDesktopHelperForwardsCore`.
- Review patch pass (thorough): rewrote the oracle count to the specification predicate, added default-argument/min-max/fallback coverage, guarded empty-vector boundary checks, removed duplicate adapter calls, documented the core API and build option, added the frame-width compatibility assertion, and added the evidence below.
- Rollback rehearsal: detached worktree at baseline `3d21b574e5b1a01d9d3d28e3b36a515e09cabb05`; fresh desktop configure/build and sequential baseline CTest passed (`space-view` 215.54 s, `space-view-dpr2` 260.99 s, total 476.53 s); the temporary worktree was removed. The predecessor is independently recoverable.
- Independent fixture audit: a separate read-only reviewer passed the rewritten oracle against the architecture snapshot/emission equations (full matrix, exact order/count, `1e-9`, positive radius, clamping, fallback).
- Follow-up code review (2026-12-27): 4 documentation/record patch findings applied; post-patch Qt-free gate passed 1/1 with no Qt linkage; desktop code and suites unchanged; review closed.

### Extended test inventory (after S0)

| Module / topic | Current selector / executable | Primary fault covered | Inputs / expectations / tolerance | Environment / overlap |
| --- | --- | --- | --- | --- |
| Simulation / geometry | `chaos-simulation` (`geometry-test`, `tests/simulation/geometry-test.cpp`) | Wrong source/shell equations, count/order, zero-radius boundary, clamp/fallback/default N | Frames 0–600 × AV 0/0.5/1/2/7.25 × N 1/2/5/10; predicate count `k>=0 && 60k<N·frame`; exact indices/count/resolution; doubles absolute error `<=1e-9`; radius `>0`; min/max frame clamp; N<1 and omitted N fallback to 1 | Qt-free plain C++, no display/DPR/timers; primary full-matrix owner; removes no S0 test |
| Simulation / desktop adapter | `geometryDesktopHelperForwardsCore` (`src/space-view-test.cpp`) | Legacy helper fails to forward, cast or preserve fields | Frames -1..601 × same AV/N matrix plus N 0/-1 at frames 60/600; adapter equals core with exact fields and `1e-9` doubles | Qt offscreen harness, runs at default DPR and DPR 2; distinct adapter fault, not duplicate oracle |
| Simulation / retained legacy geometry | `geometryDerivation`, `resolutionCadenceGeometry` (`src/space-view-test.cpp`) | Existing desktop caller/helper compatibility and legacy edge cases | Unchanged S0 cases and independent geometry assertions | Retained unchanged; both desktop DPR runs pass |
| GUI / projection-render | Retained S0 rendering/projection selectors (`resolutionFormsAppearanceAndPreview`, `surfaceAcrossViewportBoundary`, `phaseImpulseRenderingAndOmission`, etc.) | Projection/rendering regression through the forwarded helper | Unchanged S0 assertions | Retained unchanged; both desktop DPR runs pass |

### Comparable verification evidence

- Host/toolchain: Linux `7.0.0-56-generic x86_64`, `c++` GCC 13.3.0, CMake 3.28.3, Qt 6.12.1, Debug configure; date 2026-12-27.
- Fresh desktop configure/build timing in a separate build directory: configure 1.17 s, all-target build 30.34 s (`--parallel 3`). Full test wall timing is reported separately below.
- Qt-free gate: clean `build/chaos-core` configure with `CHAOS_BUILD_GUI=OFF`, `BUILD_TESTING=ON`, `CMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`; build succeeded; `ctest --test-dir build/chaos-core --output-on-failure --no-tests=error` passed 1/1 (`chaos-simulation`, 0.06 s). No Qt include in `src/simulation` or `tests/simulation`; `ldd build/chaos-core/geometry-test` has no Qt linkage.
- Desktop gate: `./src/compile.sh` and `cmake --build build/space-view --parallel 3` succeeded; `ctest --test-dir build/space-view -N` registered 3 tests; serial `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` passed 3/3 with 0 skips (`chaos-simulation` 0.06 s, `space-view` 226.74 s, `space-view-dpr2` 270.43 s; total 497.24 s). `space-view-test -functions` lists 70 functions after adding the adapter check.
- Focused command: `./build/space-view/space-view-test geometryDerivation resolutionCadenceGeometry geometryDesktopHelperForwardsCore -platform offscreen` passed 5/5 harness entries (3 selectors plus init/cleanup).
- Startup bytes: `git diff --exit-code 3d21b574e5b1a01d9d3d28e3b36a515e09cabb05 -- src/config.toml` clean.

## Plan Change Log

## Review Triage Log

### 2026-12-27 — Review pass
- verdicts: 17 findings — high 0, medium 5, low 10, false 2, maybe-false 0
- findings:
  - `[low]` `[defer]` AGENTS.md does not mention the new Qt-free gate or third CTest case — `AGENTS.md:48` still lists only the two Qt suites; deferred because the fix edits an agent-context file, recorded under `deferred`.
  - `[low]` `[patch]` TESTING.md uses `CHAOS_BUILD_GUI` without documenting its default, semantics or `BUILD_TESTING` independence — added a Build options section and clarified the gate.
  - `[low]` `[patch]` TESTING.md build/iteration guidance omits `geometry-test`/`chaos-simulation` — added direct Qt-free test commands and updated build guidance.
  - `[low]` `[patch]` `geometry.h` public API lacks contract documentation — documented clamping, fallback, ordering, positive radius, formulas and default N.
  - `[medium]` `[patch]` geometry-test oracle count duplicates the implementation's ceiling expression — rewrote `oracleCount` to count from `k >= 0 && 60*k < N*frame`.
  - `[low]` `[patch]` pure suite does not cover the omitted default resolution argument — added full default-vs-N=1 checks for every matrix frame/AV.
  - `[low]` `[patch]` extreme frame and fallback coverage is thin — added `Frame::min()/max()` clamping and N<1 fallback at clamped/out-of-range frames.
  - `[low]` `[patch]` redundant adapter parity calls in `space-view-test.cpp` — removed the two duplicate `verifyParity` calls.
  - `[medium]` `[patch]` story result lacks the extended test inventory — added the extended module/topic mapping table in Implementation Notes.
  - `[medium]` `[patch]` verification notes lack comparable-run and linkage evidence — recorded host/toolchain, separate build and suite timings, registrations, skips, linkage check and config diff.
  - `[medium]` `[patch]` high-risk extra audit/rollback evidence is absent and logs were empty — completed the independent fixture audit, full baseline rollback rehearsal in a detached worktree, and populated this triage log.
  - `[low]` `[patch]` compatibility alias changes `WaveGeometry::emission` from `qint64` to `std::int64_t` without documenting or checking width — added compatibility comment and same-width `static_assert`.
  - `[false]` `[reject]` intent requires a direct desktop full-matrix oracle and extended projection matrix — the story verification table assigns the full matrix to the pure suite and desktop checks to adapter/projection; AD-18 forbids duplicate primary coverage, and retained desktop tests exercise projection.
  - `[medium]` `[patch]` oracle count duplicates the implementation formula (intent-alignment observation) — same root cause as the earlier count finding; fixed by the predicate-based oracle.
  - `[false]` `[reject]` oracle does not use the S0 fixture — independent expectations require separate derivation, not consumption of a recorded fixture; the rewritten predicate/equations are independent of production code.
  - `[low]` `[patch]` `WaveGeometry::emission` type alias compatibility concern (intent-alignment observation) — same root cause as the compatibility-alias finding; documented and width-checked.
  - `[low]` `[patch]` boundary checks call `.front()`/`.back()` after a failed size check and can invoke undefined behavior on an empty regression result — guarded all boundary field checks on the expected non-empty size.

## Design Notes

Use `namespace chaos::simulation` with `using Frame = std::int64_t`, `framesPerSecond = 60`, `finalFrame = 600`. The desktop header keeps global `WaveGeometry`, `SimulationGeometry`, `framesPerSecond` and `finalFrame` compatibility names through aliases/constants; `simulationGeometry(qint64, double, int)` casts the frame and forwards. The pure test defines its own 60/600 constants and formulas so it cannot agree with implementation errors by construction; exact checks cover order, counts, resolution, emission indices and positivity, while doubles use absolute `1e-9` tolerance. Keep the existing desktop geometry tests and add only an adapter parity check, avoiding duplicate full-matrix ownership in Qt. Do not extract roles or startup/schedule logic in this story.

## Verification

**Commands:**
- `rm -rf build/chaos-core && cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON` — expected: pure configuration succeeds without Qt.
- `cmake --build build/chaos-core --parallel 3` — expected: pure library and test build.
- `ctest --test-dir build/chaos-core --output-on-failure --no-tests=error` — expected: `chaos-simulation` passes.
- `./src/compile.sh` — expected: desktop configure/build succeeds.
- `cmake --build build/space-view --parallel 3` — expected: all desktop targets build.
- `ctest --test-dir build/space-view -N` — expected: `chaos-simulation`, `space-view` and `space-view-dpr2` registered.
- `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` — expected: all three suites pass.
- `./build/space-view/space-view-test geometryDerivation resolutionCadenceGeometry geometryDesktopHelperForwardsCore -platform offscreen` — expected: focused adapter/geometry checks pass.
- `git diff --exit-code 3d21b574e5b1a01d9d3d28e3b36a515e09cabb05 -- src/config.toml` — expected: no startup-file change.

## Auto Run Result

Status: built

### Summary

Extracted the emission geometry calculation and value types into a Qt-free `chaos-simulation` core library under `chaos::simulation`. The legacy desktop `simulationGeometry(qint64, double, int)` helper remains compatible and now forwards to the core. Added a plain C++ independent-matrix test registered as `chaos-simulation`, kept the existing Qt geometry and projection checks, added a focused desktop adapter parity check, and split CMake Qt discovery and GUI targets behind `CHAOS_BUILD_GUI` (default `ON`) while keeping `BUILD_TESTING` orthogonal.

### Files changed

- `CMakeLists.txt` — added `CHAOS_BUILD_GUI`, pure `chaos-simulation` library, Qt-free `geometry-test`/`chaos-simulation` CTest registration, and GUI-scoped Qt discovery/targets.
- `src/simulation/geometry.h` — new pure module API, frame constants, value types and contract documentation.
- `src/simulation/geometry.cpp` — new Qt-free geometry implementation preserving clamp, fallback, ordering and positive-radius behavior.
- `src/emission.h`, `src/emission.cpp` — compatibility aliases/constants and forwarding implementation of the legacy desktop helper.
- `tests/simulation/geometry-test.cpp` — independent plain-C++ predicate/equation oracle over the full frame/AV/N matrix plus boundaries, default argument, extreme clamping and resolution fallback.
- `src/space-view-test.cpp` — added `geometryDesktopHelperForwardsCore`; retained existing geometry, projection and rendering tests.
- `TESTING.md` — documented build options, the Qt-free gate, geometry suite ownership, direct test commands and refreshed test-navigation notes.
- `bmad-maintenance.md` — added the Qt-free `chaos-simulation` suite to the automated-suite roster during follow-up review.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-s1-geometry/tickets/story-extract-geometry-behind-the-desktop-helper-result.md` — plan, triage log, inventory, evidence and result record.

### Review findings

- Initial thorough review: 17 findings — 0 high, 5 medium, 10 low, 2 false, 0 maybe-false. Patched 14 (5 medium, 9 low), deferred 1 low (`AGENTS.md` update), rejected 2 false.
- Follow-up code review: 4 patch findings applied (verification attribution/total corrections, `bmad-maintenance.md` suite roster, `TESTING.md` navigation notes), 3 rejected, 0 deferred; review closed. `followup_review_recommended` is now `false`.

### Verification performed

- Qt-free gate: clean configure with `CHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`; build succeeded; `ctest --no-tests=error` passed 1/1 (`chaos-simulation`, 0.06 s); no Qt includes in pure sources; `ldd` on `geometry-test` showed no Qt linkage.
- Desktop gate: `./src/compile.sh` and `cmake --build build/space-view --parallel 3` succeeded; `ctest -N` registered `chaos-simulation`, `space-view`, `space-view-dpr2`; serial full run passed 3/3 with 0 skips in 497.24 s (`chaos-simulation` 0.06 s, `space-view` 226.74 s, `space-view-dpr2` 270.43 s). Fresh isolated configure/build timing: 1.17 s / 30.34 s.
- Focused geometry/adapter QTest command passed 5/5 harness entries; `space-view-test -functions` lists 70 functions.
- `git diff --exit-code 3d21b574e5b1a01d9d3d28e3b36a515e09cabb05 -- src/config.toml` remained clean.
- Rollback rehearsal: detached baseline worktree fresh build and sequential baseline CTest passed 2/2 in 476.53 s (`space-view` 215.54 s, `space-view-dpr2` 260.99 s); worktree removed.
- Independent fixture audit: separate read-only reviewer passed the oracle against the architecture equations.
- Follow-up review post-patch checks: Qt-free configure/build/CTest passed 1/1 (`chaos-simulation`), `geometry-test` has no Qt linkage, `src/config.toml` unchanged; desktop suites were not rerun because follow-up changes are documentation/plan only.

### Residual risks

- `AGENTS.md` documentation update is deferred (developer-only, low severity).
- The independent C++ oracle was audited and passed, but it was not cross-compared against an externally generated fixture; this is non-blocking after review closure.
- No native X11 manual check was run because no GUI behavior, layout or minimum-size behavior changed.

## Code Review

### 2026-12-27 — Review pass

**Code review complete.** 0 `decision-needed`, 4 `patch`, 0 `defer`, 3 rejected.

- [x] [Review][Patch] Verification record attributes change verification to baseline revision [story-extract-geometry-behind-the-desktop-helper-result.md:95]
- [x] [Review][Patch] Contradictory desktop CTest totals in verification record [story-extract-geometry-behind-the-desktop-helper-result.md:95]
- [x] [Review][Patch] bmad-maintenance.md automated-suite roster omits chaos-simulation [bmad-maintenance.md:43]
- [x] [Review][Patch] TESTING.md test-navigation map keeps stale size and omits shellOpacityFactor [TESTING.md:26]

**Rejected appendix:**
- Runtime gate claims cannot verify from diff: not defects; live Qt-free gate re-run passed 1/1 with no Qt linkage, desktop build registers 3 tests, `src/config.toml` unchanged; full desktop suites not rerun during review.
- No automated Qt-free meta-gate: unrequested scope expansion; settled intent prescribes a documented manual gate and repo has no CI.
- `--no-tests=error` needs CMake 3.25: REFUTED; added in CMake 3.17 per `/usr/share/cmake-3.28/Help/release/3.17.rst:207`, below the 3.21 minimum.

Gap sweep: no additional findings. Post-patch checks: Qt-free configure/build/CTest passed 1/1 (`chaos-simulation`), `geometry-test` has no Qt linkage, `src/config.toml` unchanged.
