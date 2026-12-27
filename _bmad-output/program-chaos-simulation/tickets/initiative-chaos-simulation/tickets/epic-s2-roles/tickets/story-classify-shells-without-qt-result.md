---
title: "Classify shells without Qt"
type: refactor
ticket: 1
created: '2026-12-27'
status: done
baseline_revision: '4ec0c9e444ae56ec24d6b15e889e61ba20b85402'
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
      Update AGENTS.md "Running and verifying" to mention the Qt-free
      chaos-simulation and chaos-simulation-roles CTest suites and the
      CHAOS_BUILD_GUI gate.
    evidence: |-
      AGENTS.md:48 still says the automated suite runs only the default and DPR 2
      offscreen Qt test cases, while CTest registers chaos-simulation and
      chaos-simulation-roles as Qt-free cases and TESTING.md documents the
      Qt-free gate. The fix edits an agent-context file, so review triage defers
      it.
    location: >-
      AGENTS.md:48
    severity: low
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04; INV-2, INV-3

**Problem:** Source phase and shell visibility/color decisions are computed inline in Qt-facing `src/emission.cpp` and `SpaceView::jelenpontColor()`, so a Qt-free consumer cannot classify the source or ordered shells without duplicating the rules.

**Approach:** Add pure source and shell role classification to `chaos-simulation`, keep `impulseRendering` as the Qt role-to-color wrapper, route `jelenpontColor()` through the pure source role, and prove the role matrix and adapter mapping with independent Qt-free tests plus both build gates.

## Boundaries & Constraints

**Always:** INV-2 motion and INV-3 delay stay behaviorally unchanged. Preserve the existing palette, emitted shell set/order/geometry, palette color pairs, clamping to frames 0–600, resolution fallback below 1, and all existing public helper signatures/callers. The core uses standard C++ only; classification is a pure read and never mutates geometry.

**Never:** Do not change geometry equations, palette values, rendering, startup readers, `config.toml`, live clock, popups, or GUI behavior. Do not implement S3 startup decoding or the S4 `Simulation`/snapshot/`classify` API. Do not require Qt discovery, Qt Test, or Qt autogeneration in the pure branch. Do not remove legacy helpers or delete/weaken existing desktop checks.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-01 | Source roles | All frames 0–600 × alternating off/on; out-of-range frames | Off → Chosen. On → Chosen when `floor(clamped/60)` is even, Paired when odd. Frame 60 Paired, frame 61 Paired, frame 600 Chosen; frames <0 clamp to 0, >600 clamp to 600 | No error expected |
| REQ-02 | Shell roles | Geometry matrix frames 0–600, N 1/2/5/10, both flags independently, emitted order | Off → all Chosen. On + display on → even `floor(k/N)` Chosen, odd Paired (boundary belongs to starting impulse). On + display off → Chosen for even `floor(k/N)` or `k % N == 0`, else Hidden. Output size/order matches `geometry.waves`; geometry unchanged | No error expected |
| REQ-02 | Endpoint counts | Frame 600; N 1/2/5/10 | On/off-display chosen 10/15/30/55 (Hidden = emitted − chosen). Both on chosen/paired 5/5, 10/10, 25/25, 50/50. Alternating off: all Chosen for either display flag | No error expected |
| REQ-03 | Qt adapter | All 10 palette entries; roles from classification | Chosen → existing `Colors::chosenColor`, Paired → existing `Colors::complementaryColor`, Hidden → not rendered; source role maps to the matching chosen/paired color via `jelenpontColor()` | No error expected |
| REQ-04 | Parity gates | Fresh Qt-free build and desktop build from baseline | Pure role suite and both DPR desktop suites pass; `src/config.toml` bytes unchanged | Any failure or new skip blocks promotion |

</intent-contract>

## Code Map

- `CMakeLists.txt` — adds new pure role sources to `chaos-simulation`; registers a second plain C++ test under `BUILD_TESTING`, outside the GUI branch.
- `src/simulation/roles.h`, `src/simulation/roles.cpp` — new pure module in `namespace chaos::simulation`; reuse `Frame`, `WaveGeometry`, `SimulationGeometry` from `simulation/geometry.h`.
- `src/emission.h`, `src/emission.cpp:20-36` — the existing `ImpulseRendering`/`impulseRendering` adapter currently classifies shells inline; keep signature, delegate to core role and map role→existing color.
- `src/space-view.cpp:901-908` — `SpaceView::jelenpontColor()` currently classifies source phase inline; delegate to core `sourceRole` and map to existing chosen/paired color.
- `tests/simulation/geometry-test.cpp` — pattern for plain C++ oracle/tests; do not duplicate geometry ownership.
- `tests/simulation/roles-test.cpp` — new independent Qt-free role oracle/matrix.
- `src/space-view-test.cpp` — retain existing color/surface tests; add one focused adapter color-mapping test.
- `TESTING.md`, `bmad-maintenance.md` — document the roles suite, CTest name, and ownership.

## Tasks & Acceptance

**Execution:**
- [x] `CMakeLists.txt` — add `src/simulation/roles.cpp`/`roles.h` to `chaos-simulation` and add a `roles-test` executable registered as CTest case `chaos-simulation-roles` — keeps pure gate self-contained and independent of geometry test.
- [x] `src/simulation/roles.h` — declare `SourceRole {Chosen, Paired}`, `ShellRole {Chosen, Paired, Hidden}`, `sourceRole`, `shellRole`, and ordered `shellRoles`, with contract comments — typed pure API ready for S4 `classify`.
- [x] `src/simulation/roles.cpp` — implement the architecture table with frame clamping and resolution fallback, returning roles without modifying input — one authoritative implementation.
- [x] `src/emission.h`, `src/emission.cpp` — keep `ImpulseRendering` and `impulseRendering` signature; obtain the shell role from core and map Chosen/Paired/Hidden to existing chosen/paired colors/not-rendered — leaves classification only in core.
- [x] `src/space-view.cpp` — make `jelenpontColor()` map `sourceRole(simulationFrame_, alternatingEnabled_)` to existing chosen/paired colors — removes inline source phase classification.
- [x] `tests/simulation/roles-test.cpp` — add independent predicate oracle over frames 0–600 × N 1/2/5/10 × both flags, boundaries 60/61/600, clamp/fallback, endpoint counts, ordering and no-mutation checks — primary Qt-free role owner.
- [x] `src/space-view-test.cpp` — add `roleAdapterColorMapping` covering all 10 palette pairs and source role boundaries; keep existing tests intact — verifies Qt color mapping and painted surfaces separately from role rules.
- [x] `TESTING.md`, `bmad-maintenance.md` — document `roles-test`/`chaos-simulation-roles`, its ownership, and updated suite roster.

**Acceptance Criteria:**
- REQ-01: WHEN the core classifies the source for any frame and alternation setting, it shall return the architecture's source role, clamping frames to 0–600.
- REQ-02: WHEN the core classifies shells for any matrix geometry and both display flags, it shall return one semantic role per shell in geometry order without mutating geometry, assigning shared boundaries to the starting impulse.
- REQ-02: WHEN frame 600 is classified for N 1/2/5/10, chosen/paired/hidden counts shall match the endpoint table, including all-Chosen when alternating is off.
- REQ-03: WHEN the Qt adapter receives a semantic role and any palette index, it shall map Chosen/Paired to the existing reciprocal colors, Hidden to not rendered, and the source role to the matching color without changing geometry.
- REQ-04: WHEN the Qt-free and desktop gates run on this change, the pure role suite and both DPR desktop suites shall pass and `src/config.toml` shall match the baseline revision.

## Implementation Notes

- Added `chaos::simulation::sourceRole`, `shellRole`, and `shellRoles` in `src/simulation/roles.h`/`roles.cpp`, included in the Qt-free `chaos-simulation` target. `shellRole` applies the resolution fallback below 1 and shared-boundary rule; `sourceRole` clamps frames to 0–600. Classification is a pure read and does not mutate geometry.
- `impulseRendering` in `src/emission.cpp` keeps its existing signature and now maps the core `ShellRole` to `Colors::chosenColor`, `Colors::complementaryColor`, or not rendered. `SpaceView::jelenpontColor()` maps `sourceRole(simulationFrame_, alternatingEnabled_)` to the existing chosen/paired colors. No palette, geometry or rendering changes.
- Added independent Qt-free `roles-test` (`tests/simulation/roles-test.cpp`, CTest name `chaos-simulation-roles`) with an interval-walking source oracle and group-walking shell oracle over frames 0–600 × N 1/2/5/10 × both flags, source boundaries/clamping, resolution fallback, endpoint counts and N=2 golden prefixes, ordering and no-mutation checks.
- Ownership mapping: `tests/simulation/roles-test.cpp` is primary owner for REQ-01/REQ-02 classification rules; `tests/simulation/geometry-test.cpp` remains primary owner for geometry; existing desktop classification/surface assertions (`jelenpontPhaseColorAndBoundary`, `alternatingBoundariesGapsAndMotion`, `complementaryDisplayImpulseRendering`) remain as adapter/rendering checks, and new `roleAdapterColorMapping` covers all 10 palette pairs plus source role boundaries in `src/space-view-test.cpp`.
- Documentation updated: `TESTING.md` documents `roles-test`/`chaos-simulation-roles`, the four-suite desktop roster and role/geometry test ownership; `bmad-maintenance.md` lists the updated CTest roster and suite ownership.

Verification completed (post-patch, final):
- Pure configure (`build/chaos-core`, GUI OFF, Qt6 disabled): succeeded; fresh isolated configure 0.33 s and build 1.75 s (`--parallel 3`) in a temporary build directory.
- Pure build: built `chaos-simulation`, `geometry-test`, `roles-test`.
- Pure CTest: 2/2 passed (`chaos-simulation` 0.09 s, `chaos-simulation-roles` 0.47 s; total 0.57 s).
- `./src/compile.sh`: desktop configure/build succeeded; fresh isolated desktop configure 1.19 s and all-target build 32.51 s (`--parallel 3`, Debug).
- `cmake --build build/space-view --parallel 3`: all desktop targets built.
- `ctest --test-dir build/space-view -N`: `chaos-simulation`, `chaos-simulation-roles`, `space-view`, `space-view-dpr2` registered.
- Full sequential desktop CTest: 4/4 passed in 504.20 s wall (`chaos-simulation` 0.06 s, `chaos-simulation-roles` 0.31 s, `space-view` 227.73 s, `space-view-dpr2` 276.10 s), 0 failures and 0 skips.
- Focused adapter/surface command: 6 passed, 0 failed, 0 skipped (1.86 s).
- `git diff --exit-code 4ec0c9e444ae56ec24d6b15e889e61ba20b85402 -- src/config.toml`: clean.
- Qt-free linkage: `ldd build/space-view/roles-test` lists only standard C/C++/math loader libraries; no Qt includes under `src/simulation/` or `tests/simulation/`.

### Extended test inventory (after S0/S1)

| Module / topic | Current selector / executable | Primary fault covered | Inputs / expectations / tolerance | Environment / overlap |
| --- | --- | --- | --- | --- |
| Simulation / source and shell roles (REQ-01, REQ-02) | `chaos-simulation-roles` (`roles-test`, `tests/simulation/roles-test.cpp`) | Wrong source parity/no-clamp, wrong shell impulse parity/boundary ownership, hidden-vs-paired classification, resolution fallback, AV-dependent roles, ordering loss or input mutation. | Frames 0–600 × AV `{0, 0.5, 1, 2, 7.25}` × N `{1, 2, 5, 10}` × alternating/display flags independently; independent interval-walking/group-walking oracle; AV-independent role vectors; source boundaries 60/61/600, negative odd-quotient clamps `-60`/`-180`, min/max frame; N `<1` fallback `{0, -1, -25}`; frame-600 endpoint counts for all N with and without same-frame AV edit `0.5 → 7.25`; mixed `Chosen`/`Paired`/`Hidden` fixture preserves indexed order and leaves waves/geometry unchanged. Exact enum/vector/count equality. | Qt-free plain C++ (no Qt headers/links, no display/DPR/timers); primary full-matrix role owner; does not duplicate geometry ownership (`geometry-test` remains geometry owner). |
| Simulation / Qt role adapter (REQ-03) | `roleAdapterColorMapping` (`src/space-view-test.cpp`) | Wrong role-to-color mapping, incomplete palette-pair coverage, source color/clamp adapter drift, adapter changing a wave. | `static_assert(Colors::paletteSize == 10)`; all 10 palette pairs; `impulseRendering` maps `Chosen → Colors::chosenColor`, `Paired → Colors::complementaryColor`, `Hidden → not rendered`; source boundaries `0/59/60/61/119/120/179/180/599/600/601` plus negative clamps `-10/-60/-180` and `700` exercise `jelenpontColor()`; alternating-off rows chosen; wave fields unchanged. Exact color/boolean equality. | Qt offscreen harness, runs in default and DPR 2 desktop suites; distinct adapter fault from pure role oracle. |
| Simulation / legacy classification, routing and geometry checks | Retained S0 selectors `complementaryDisplayImpulseRendering`, `resolutionCadenceGeometry` (routing block), `alternatingBoundariesGapsAndMotion` (pure schedule/routing/growth block), `geometryDerivation`, plus `geometryDesktopHelperForwardsCore` | Legacy desktop helper/rendering compatibility and geometry regression after role extraction. | Unchanged S0/S1 assertions and matrices; geometry equations remain owned by `chaos-simulation` (`geometry-test`, `tests/simulation/geometry-test.cpp`); exact role matrix now owned by `chaos-simulation-roles`. | Retained unchanged; both desktop DPR runs pass; no legacy check deleted or weakened. |
| GUI / rendered phase color, omission, gaps and surface parity | Retained S0 selectors `jelenpontPhaseColorAndBoundary`, `phaseImpulseRenderingAndOmission`, `complementaryDisplaySurfaceParity`, `complementaryDisplayImpulseRendering` (rendered/color assertions), and other S0 rendering selectors | Rendered center color/hit-test, omitted interior pixels, paired-vs-chosen shading/parity, held endpoint composition. | Unchanged S0 pixel/geometry/opacity assertions at default and DPR 2; source/shell role rules are owned by `chaos-simulation-roles`, role-to-color mapping by `roleAdapterColorMapping`, and painted-surface fault coverage stays in these Qt tests. | Qt offscreen default + DPR 2; retained as adapter/rendering checks; no tests removed, disabled or weakened. |

S0 had 69 Qt selectors; S1 added `geometryDesktopHelperForwardsCore`, and S2 adds `roleAdapterColorMapping` without removing or changing existing checks. Legacy classification assertions remain in the desktop suite as adapter/rendering checks per the design note; the pure role suite is the primary rule owner.

### Comparable verification evidence

- Host / toolchain: recorded S0/S1 environment `Linux 7.0.0-56-generic x86_64`, Intel Core i3-5005U (4 logical CPUs), `c++ (Ubuntu 13.3.0-6ubuntu2~24.04.2) 13.3.0`, CMake/CTest 3.28.3, Qt 6.12.1 from `build/toolchain/Qt/6.12.1/gcc_64`, `CMAKE_BUILD_TYPE=Debug`; date 2026-12-27.
- Revision: baseline `4ec0c9e444ae56ec24d6b15e889e61ba20b85402` with the S2 story changes and review patches on top. All numbers below are post-patch final runs.
- Commands and timings:
  - Qt-free configure/build: `rm -rf build/chaos-core && cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON` → passed; fresh isolated configure 0.33 s and build 1.75 s (`--parallel 3`) built `chaos-simulation`, `geometry-test`, `roles-test`.
  - Qt-free test: `ctest --test-dir build/chaos-core --output-on-failure --no-tests=error` → 2/2 passed, 0 failed, 0.57 s total (`chaos-simulation` 0.09 s, `chaos-simulation-roles` 0.47 s).
  - Desktop build: `./src/compile.sh` → passed; `cmake --build build/space-view --parallel 3` → all targets built; fresh isolated desktop configure 1.19 s and all-target build 32.51 s (`--parallel 3`, Debug) in a temporary build directory.
  - Desktop registration/test: `ctest --test-dir build/space-view -N` → 4 tests (`chaos-simulation`, `chaos-simulation-roles`, `space-view`, `space-view-dpr2`); `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` → 4/4 passed, 0 failed, no skips reported, 504.20 s total (`chaos-simulation` 0.06 s, `chaos-simulation-roles` 0.31 s, `space-view` 227.73 s, `space-view-dpr2` 276.10 s).
  - Focused checks: `./build/space-view/space-view-test roleAdapterColorMapping jelenpontPhaseColorAndBoundary alternatingBoundariesGapsAndMotion complementaryDisplayImpulseRendering -platform offscreen` → 6 passed, 0 failed, 0 skipped, 1.86 s; `./build/space-view/roles-test` → all checks passed.
  - Startup bytes: `git diff --exit-code 4ec0c9e444ae56ec24d6b15e889e61ba20b85402 -- src/config.toml` → clean (exit 0).
- Coverage and skips: pure suite 2/2, desktop suite 4/4 with both DPR suites, 0 failures and no skipped cases; post-patch role coverage includes the full AV matrix, endpoint AV/same-frame-edit cases, mixed-role ordering/no-mutation, and negative clamps.
- Qt-free linkage proof: `chaos-simulation` compiles only `src/simulation/geometry.{h,cpp}` and `src/simulation/roles.{h,cpp}` with standard C++ headers; no Qt includes/types exist under `src/simulation/` or `tests/simulation/`; Qt discovery/autogeneration/Qt Test stay inside `if(CHAOS_BUILD_GUI)`; pure configure succeeds with `CMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`. `ldd build/space-view/roles-test` shows only `libstdc++`, `libgcc_s`, `libc`, `libm` and the loader (no Qt libraries); the S1 `geometry-test` linkage check likewise showed no Qt.

## Plan Change Log

## Review Triage Log

### 2026-12-27 — Review pass
- verdicts: 17 findings — high 0, medium 1, low 9, false 7, maybe-false 0
- findings:
  - `[low]` `[patch]` `TESTING.md` `-R chaos-simulation` regex also selects `chaos-simulation-roles`, so geometry-only command does not isolate the suite — anchored both example regexes with `^...$`.
  - `[low]` `[patch]` `roles-test` full matrix only ran at `av = 0.5` — added the full AV matrix `{0, 0.5, 1, 2, 7.25}` and asserts AV-independent role vectors and oracle agreement.
  - `[low]` `[patch]` endpoint counts only checked `av = 0.5` — exercises every endpoint across all AV values plus a same-frame `0.5 → 7.25` AV edit and checks geometry unchanged.
  - `[low]` `[patch]` ordering/no-mutation fixture produced only `Chosen` roles — replaced it with a mixed `Chosen`/`Paired`/`Hidden` fixture asserting indexed order and no mutation under both flags.
  - `[low]` `[patch]` `shellRole` contract states floor division but C++ truncates negative emission — documented the `wave.emission >= 0` precondition in `src/simulation/roles.h` so the formula holds over the geometry domain.
  - `[low]` `[defer]` `AGENTS.md` still describes only the two Qt suites — pre-existing stale agent-context text; recorded under `deferred` (`AGENTS.md:48`).
  - `[medium]` `[patch]` story result lacked the required extended test inventory and comparable verification evidence — appended both sections with module/topic ownership, commands, timings, host/toolchain, skips and linkage proof.
  - `[low]` `[patch]` `roleAdapterColorMapping` did not locally pin ten palette pairs — added `static_assert(Colors::paletteSize == 10, ...)` and negative clamp color checks.
  - `[low]` `[patch]` edge-case: negative emission misclassified against the documented floor formula — same root cause and fix as the precondition documentation above; valid geometry only emits non-negative indices.
  - `[low]` `[patch]` verification-gap: negative clamp cases all had even truncated quotients, so a missing lower clamp would pass — added `-60` and `-180` to `roles-test` source cases and `roleAdapterColorMapping` clamp checks.
  - `[low]` `[patch]` intent-alignment: AV axis missing in the roles matrix — same root cause and fix as the full-AV matrix row above.
  - `[false]` `[reject]` intent-alignment: new adapter test checks API return values and no new painted-surface check was added — existing painted-surface tests (`jelenpontPhaseColorAndBoundary`, `phaseImpulseRenderingAndOmission`, surface parity, etc.) run unchanged in both DPR suites; the new test owns the distinct role-to-color adapter fault.
  - `[false]` `[reject]` intent-alignment: legacy Qt tests still compute classification inline — story verification requires mapping each mixed assertion to its owner in the result, not deleting legacy checks; ownership is recorded and retained desktop checks detect adapter/painting faults.
  - `[false]` `[reject]` intent-alignment: adapter test uses synthetic waves rather than emitted geometry — role-to-color mapping is independent of geometry; classification on emitted geometry is covered by the pure suite and existing rendered checks, while all ten palette pairs are covered on representative roles.
  - `[false]` `[reject]` intent-alignment: source role clamps beyond ticket text — clamping preserves existing `SpaceView::jelenpontColor()` behavior and the referenced architecture frame clamp; plan explicitly preserves clamping.
  - `[false]` `[reject]` intent-alignment: role oracle uses the same algebraic boundary identity — the oracle walks intervals/groups independently and never calls the production helper; both express the architecture's shared-boundary specification.
  - `[false]` `[reject]` intent-alignment: gate evidence is recorded in the result, not the diff — runtime gate results are verification records, not code artifacts; gates ran and are recorded in the result.

### 2026-12-27 — Review pass (follow-up)
- verdicts: 15 findings — high 0, medium 0, low 9, false 6, maybe-false 0
- findings:
  - `[low]` `[reject]` Review Triage Log header tally (17 total, false 7) disagrees with its 16 rows (1 medium, 9 low, 6 false) — prior entries are append-only; the tally is a plan-only bookkeeping discrepancy and names no code defect.
  - `[low]` `[patch]` `bmad-maintenance.md:39` claims AGENTS.md is verified and current while its suite list is stale — updated the note to record the last verification anchor and that the suite-list refresh is tracked in deferred work.
  - `[low]` `[reject]` `deferred-work.md` adds DW-4 duplicating open DW-3 at AGENTS.md:48 — the deferred-work ledger is orchestrator-owned and must not be modified or re-opened here; names no code defect.
  - `[low]` `[patch]` `TESTING.md` calls the roles-test oracle "predicate" though it walks intervals and groups — corrected both mentions to interval- and group-walking oracles.
  - `[false]` `[reject]` roles-test oracles share parity/alternation algebra with production and lack precomputed golden fixtures — refuted: hardcoded source boundary cases, endpoint counts, the N=2 golden prefix and the mixed custom fixture fail on a shared parity/alternation fault independent of both oracles.
  - `[low]` `[patch]` `roleAdapterColorMapping` never exercises `impulseRendering` with resolution below baseline — added resolution-0 fallback samples expecting Paired/Chosen across both display flags for every palette index.
  - `[low]` `[patch]` `TESTING.md:38` still says exact counts and category rules are asserted against production `simulationGeometry`/`impulseRendering`, conflicting with roles-test ownership — rewrote it to assert exact geometry counts against `simulationGeometry` and leave source/shell role rules to `roles-test`.
  - `[false]` `[reject]` story result lacks `Auto Run Result` and `Code Review` sections that S1 includes — refuted: `Auto Run Result` is written at Finalize, not while in-review, and the plan template/workflow requires no `Code Review` section.
  - `[false]` `[reject]` `review_loop_iteration: 0` and `followup_review_recommended: false` are stale relative to the triage log — refuted: `review_loop_iteration` counts bad-plan loopbacks and is reset to 0 for a follow-up dispatch, and the recommendation flag is recomputed at Finalize.
  - `[low]` `[patch]` `roles.h` comments hardcode 60 and attach the non-negative precondition to `shellRoles` size/order — changed the `sourceRole` comment to `framesPerSecond` and made the `shellRoles` comment delegate the precondition to `shellRole`.
  - `[low]` `[reject]` plan inventory implies `sourceRole` runs across the AV/N matrix — source role is input-independent of AV/N and the plan text names no code defect or deviation.
  - `[low]` `[patch]` (carried) intent-alignment: contract floor(k/N) vs integer division for negative emissions — prior pass documented the `wave.emission >= 0` precondition in `roles.h`; valid geometry only emits non-negative indices, already fixed.
  - `[false]` `[reject]` intent-alignment: REQ-03 role-input adapter surface vs wave/frame-input `impulseRendering` — refuted: the intent preserves existing helper signatures; `impulseRendering` is the Qt wrapper switching on the core `ShellRole`, and `jelenpontColor()` maps the core `SourceRole`, satisfying REQ-03 without a new public API.
  - `[false]` `[reject]` (carried) intent-alignment: legacy Qt tests still compute classification inline — prior pass recorded them as retained adapter/rendering checks per the Never constraint; `roles-test` owns the role rules.
  - `[false]` `[reject]` intent-alignment: adapter palette expectations use production Colors helpers and gate evidence is recorded only in the plan — refuted: REQ-03 requires mapping to existing `Colors::chosenColor`/`complementaryColor` (with `chosen != paired` asserted for all ten pairs), and runtime gate results are verification records, not diff artifacts.

## Design Notes

Use `sourceRole(Frame, bool alternatingEnabled)`, `shellRole(const WaveGeometry&, bool alternatingEnabled, bool complementaryDisplayEnabled)`, and `shellRoles(const SimulationGeometry&, bool alternatingEnabled, bool complementaryDisplayEnabled)`. `sourceRole` clamps the frame to [0, `finalFrame`]; effective resolution falls back to 1 when below 1, matching geometry. `shellRoles` reserves and fills the result parallel to `geometry.waves`; `shellRole` applies the same rule per shell. Golden examples: frame 0 Chosen, frame 60 Paired, frame 61 Paired, frame 600 Chosen with alternating on. At N=2, k=0..5 roles with both flags on are Chosen, Chosen, Paired, Paired, Chosen, Chosen; with display off they are Chosen, Chosen, Chosen, Hidden, Chosen, Chosen. Keep the existing desktop classification assertions as adapter/rendering checks and record the pure-suite ownership mapping in the story result; do not delete them in this story.

## Verification

**Commands:**
- `rm -rf build/chaos-core && cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON` — expected: pure configure succeeds without Qt.
- `cmake --build build/chaos-core --parallel 3` — expected: pure library and both pure tests build.
- `ctest --test-dir build/chaos-core --output-on-failure --no-tests=error` — expected: `chaos-simulation` and `chaos-simulation-roles` pass.
- `./src/compile.sh` — expected: desktop configure/build succeeds.
- `cmake --build build/space-view --parallel 3` — expected: all desktop targets build.
- `ctest --test-dir build/space-view -N` — expected: `chaos-simulation`, `chaos-simulation-roles`, `space-view`, `space-view-dpr2` registered.
- `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` — expected: all four registered suites pass with both DPR runs.
- `./build/space-view/space-view-test roleAdapterColorMapping jelenpontPhaseColorAndBoundary alternatingBoundariesGapsAndMotion complementaryDisplayImpulseRendering -platform offscreen` — expected: focused adapter and painted-surface checks pass.
- `git diff --exit-code 4ec0c9e444ae56ec24d6b15e889e61ba20b85402 -- src/config.toml` — expected: no startup-file change.

## Auto Run Result

Status: built

### Summary

Follow-up review pass on the completed S2 role extraction. The pure `chaos-simulation` roles API (`sourceRole`, `shellRole`, `shellRoles`), the Qt role adapters (`impulseRendering`, `SpaceView::jelenpontColor()`), the independent Qt-free `roles-test` (`chaos-simulation-roles`) and the focused adapter mapping test remain in place. This pass corrected maintenance/testing documentation, tightened the `roles.h` contract comments, and added resolution-below-baseline fallback coverage for the Qt role adapter. No geometry, palette, rendering, configuration, live-clock or GUI behavior changed, and the deferred-work ledger was not modified.

### Files changed

- `CMakeLists.txt` — registers `roles.cpp`/`roles.h` in `chaos-simulation` and adds `roles-test` as `chaos-simulation-roles` under `BUILD_TESTING`.
- `src/simulation/roles.h`, `src/simulation/roles.cpp` — pure source and ordered shell role classification; contract comments tightened this pass.
- `src/emission.cpp` — keeps `impulseRendering` signature and delegates classification to `shellRole`, mapping roles to existing colors or not rendered.
- `src/space-view.cpp` — `jelenpontColor()` delegates source phase classification to `sourceRole` and maps to existing chosen/paired colors.
- `tests/simulation/roles-test.cpp` — independent Qt-free oracle and full matrix/boundary/endpoint/ordering/no-mutation suite.
- `src/space-view-test.cpp` — retains existing tests and adds `roleAdapterColorMapping`, including resolution-0 fallback samples this pass.
- `TESTING.md`, `bmad-maintenance.md` — document the Qt-free role suite and ownership; corrected oracle wording and stale conflict this pass.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-s2-roles/tickets/story-classify-shells-without-qt-result.md` — plan, notes, evidence, triage log and result.

### Review findings

- Follow-up thorough review: 15 findings — high 0, medium 0, low 9, false 6, maybe-false 0.
- Patched this pass: 5 entries — high 0, medium 0, low 5. Deferred this pass: 0 new items (existing deferred `AGENTS.md:48` item untouched). Rejected/refuted: 9 entries — 3 low plan/documentation findings rejected as plan-only, ledger-owner or non-code issues, and 6 false findings refuted by existing golden fixtures, workflow state or already-specified adapter semantics. One low finding was carried forward as already patched in the prior pass.
- Follow-up review recommended: `false` (follow-up pass patches no high entry; patch volume is not grounds).

### Verification performed

- Post-patch Qt-free gate: fresh configure 0.3 s, build of `chaos-simulation`, `geometry-test`, `roles-test`, CTest 2/2 passed in 0.38 s.
- Post-patch desktop gate: `./src/compile.sh` and `cmake --build build/space-view --parallel 3` passed; `ctest -N` lists four suites (`chaos-simulation`, `chaos-simulation-roles`, `space-view`, `space-view-dpr2`).
- Serial full desktop CTest: 4/4 passed in 488.32 s (`chaos-simulation` 0.06 s, `chaos-simulation-roles` 0.31 s, `space-view` 225.17 s, `space-view-dpr2` 262.78 s), 0 failures and 0 skips.
- Focused command `roleAdapterColorMapping jelenpontPhaseColorAndBoundary alternatingBoundariesGapsAndMotion complementaryDisplayImpulseRendering -platform offscreen`: 6 passed, 0 failed, 0 skipped (2.03 s).
- `git diff --exit-code 4ec0c9e444ae56ec24d6b15e889e61ba20b85402 -- src/config.toml`: clean.

### Residual risks

- `AGENTS.md:48` still describes only the two Qt suites; the existing deferred-work entry tracks that agent-context update and was left untouched as orchestrator-owned.
- Native X11 GUI checks remain unnecessary because no GUI layout, input, popup or minimum-size behavior changed.

