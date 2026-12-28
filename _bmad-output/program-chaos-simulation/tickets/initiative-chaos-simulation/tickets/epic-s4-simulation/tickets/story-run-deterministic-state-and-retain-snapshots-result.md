---
title: "Run deterministic state and retain snapshots"
type: refactor
ticket: 1
created: '2026-12-28'
status: done
baseline_revision: '4ab1bbc2b7bf4956397d382f8e96bbbd64eb8f47'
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
warnings: [oversized]
deferred:
  - summary: >-
      List direct-run commands for geometry-test, roles-test and startup-test
      alongside schedule/state/snapshot in AGENTS.md.
    evidence: |-
      REVIEW.md Always check rule 4 requires AGENTS.md commands to match
      CMakeLists.txt; CMakeLists registers six Qt-free test targets, while
      AGENTS.md:48 lists direct-run commands only for schedule-test, state-test
      and snapshot-test.
    location: >-
      AGENTS.md:48
    severity: low
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06; INV-2, INV-3, INV-4

**Problem:** The simulation rules, run state and schedule still live only in Qt-facing files, so interaction and tools cannot drive deterministic runs or retain owned observations without Qt.

**Approach:** Publish a Qt-free `chaos::simulation` `Simulation`, owned `Snapshot`/`classify`, and pure `FrameSchedule` with independent fixtures, while the existing Qt clock stays the sole live desktop owner.

## Boundaries & Constraints

**Always:** INV-2: source starts at origin and moves +x at AV times expansion; INV-3: radius is elapsed minus emission time; INV-4: the run holds at t=10 (frame 600). Preserve geometry, roles, startup, palette, rendering, popup, probe and `src/config.toml` bytes. Core uses standard C++17 only, no Qt types or file/clock I/O. Reuse existing geometry/roles rules. Desktop keeps one live writer: `EmissionClock`/Qt timers own live run delivery.

**Never:** Do not wire `Simulation` or `Snapshot` into the desktop, `EmissionClock`, `RunControls` or `main.cpp` before G1. Do not add Step, a second clock/writer, schedule sleeps, palette/camera/persistence in Simulation, or tools/SQLite work. Do not remove or weaken legacy helpers/tests. Do not require Qt or ambient files in pure suites.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-01, INV-2, INV-4 | Lifecycle and edits | Create; Start; Pause at 0/near 600; Resume; advance; Stop; new run; SetAv/SetResolution in every phase | Create Stopped/0 run 0 rev 0; Start Running/0 run+1; Pause last frame; Resume same frame; advance targets `min(frame+n,600)` committing Held at 600; Stop Stopped/0 clears waves and retains AV/N; repeated Stop unchanged; edits preserve phase/frame and recompute waves; each applied mutation rev+1 (multi-frame advance once) | Reject wrong-phase/<=0 advance without changing state/runId/rev |
| REQ-02, REQ-06 | Owned snapshots and classify | Retain snapshot; mutate AV/N/frame/phase; stop/new run; destroy producer | Snapshot has owned fields `runId,revision,phase,frame,av,resolution,alternating,sourcePhase,sourceX,waves`; retained values never change; `classify(snapshot, complementaryDisplay)` returns source role plus one ordered shell role per wave using snapshot flags | No borrowed memory or restore API |
| REQ-03 | Schedule | Slots 1–600, 1 ns before and exactly at deadlines; early wake; huge elapsed; Drop/Slowdown | `slot=floor(60a/1e9)`, `deadline(s)=ceil(s*1e9/60)`; early wake returns 0 due and keeps next deadline; due slot updates next slot to `slot+1`; Drop targets `min(baseFrame+slot,600)`, Slowdown advances 1; no overflow; pause retains fractional slot when active time is frozen | No early advance; timer delivery remains Qt/session external |
| REQ-04 | Invalid inputs | NaN/±inf/negative AV; N not 2/5/10 for command (1 is config baseline only); wrong-phase Start/Pause/Resume/Stop; invalid create | `Rejected` with stable code (`invalid-av`, `invalid-resolution`, `invalid-count`, `wrong-phase`) and no state/schedule/runId/rev change; create returns field diagnostics and no simulation | Exact unchanged snapshot/schedule |
| REQ-05 | Desktop ownership | Inspect production GUI/probe and run desktop gates | `EmissionClock` remains only live owner; GUI/probe do not instantiate Simulation; existing desktop behavior and suites pass unchanged | Any second writer or regression blocks |
| REQ-06 | Published fixtures and gates | New suites plus geometry/roles/startup/desktop gates | Independent state/snapshot/schedule fixtures cover shared observations; topic tests run by topic without sleep; mapping published for downstream owners; all gates pass | Any failure, skip or dropped check blocks |

</intent-contract>

## Code Map

- `src/simulation/snapshot.h` — new pure observable values: move `RunPhase`, add `SourcePhase`, `Snapshot`, `Classification`, `classify(const Snapshot&, bool complementaryDisplay)`; include `geometry.h`/`roles.h`.
- `src/simulation/schedule.h`, `src/simulation/schedule.cpp` — new pure `FrameSchedule(FrameHandling)`; `due(Frame authoritativeFrame, std::chrono::nanoseconds activeElapsed) -> Frame`, `nextDeadline() -> std::chrono::nanoseconds`; rational quotient/remainder arithmetic, no overflow.
- `src/simulation/simulation.h`, `src/simulation/simulation.cpp` — new pure `CommandType`/`Command`, `Outcome` (`Applied/Unchanged/Rejected`), `ApplyResult {outcome, revision, reason}`, `SimulationDiagnostic`, `validate(const SimulationConfig&, double initialAv) -> vector<SimulationDiagnostic>`, `SimulationCreateResult {optional<Simulation> simulation; vector<SimulationDiagnostic> diagnostics}`, `Simulation` with `create`, `apply`, `advance`, `snapshot`; reuse `SimulationConfig` from `startup.h`, `simulationGeometry` and roles.
- `src/emission.h`, `src/emission.cpp` — alias `chaos::simulation::RunPhase`; convert global `FrameSchedule` to a thin adapter over core schedule keeping `frame()/nextDeadline()/advance()`; leave `EmissionClock` and all run ownership untouched.
- `CMakeLists.txt` — add new sources to `chaos-simulation`; add pure tests `schedule-test` (`chaos-simulation-schedule`), `state-test` (`chaos-simulation-state`), `snapshot-test` (`chaos-simulation-snapshot`) under `BUILD_TESTING` outside GUI branch.
- `tests/simulation/fixtures.h` — independent published golden traces/expectations for state transitions, snapshots/classification and schedule; no production calls; consumed by new tests and documented mapping for interaction/tools.
- `tests/simulation/schedule-test.cpp` — independent rational oracle: slots 1–600 early/exact, rearm, Drop/Slowdown, overshoot/clamp and extreme elapsed.
- `tests/simulation/state-test.cpp` — independent state/identity/transition oracle, acceptance case, wrong-phase/invalid immutability including schedule untouched.
- `tests/simulation/snapshot-test.cpp` — owned snapshot survival after mutation/new run/Stop/destruction, full geometry/roles/classify matrix, source phase boundaries.
- `src/space-view-test.cpp` — retain existing schedule/lifecycle/timing checks unchanged as desktop adapter and ownership checks.
- `TESTING.md`, `AGENTS.md`, `bmad-maintenance.md` — suite roster, commands, fixture mapping and ownership notes.

## Tasks & Acceptance

**Execution:**
- [x] `src/simulation/snapshot.h` — declare core `RunPhase`, `SourcePhase`, owned `Snapshot`, `Classification` and `classify` — observable value boundary with no Qt.
- [x] `src/simulation/schedule.h`, `src/simulation/schedule.cpp` — implement pure rational deadline/due policy with next-slot state and overflow-safe saturated arithmetic — REQ-03.
- [x] `src/simulation/simulation.h`, `src/simulation/simulation.cpp` — implement validation, creation, command outcomes, identity counters, advance saturation/Held, snapshots and classification — REQ-01/02/04 and INV-2–4.
- [x] `src/emission.h`, `src/emission.cpp` — alias core `RunPhase` and back legacy `FrameSchedule` with the core implementation without changing live clock ownership — REQ-05.
- [x] `CMakeLists.txt` — register new core sources and three Qt-free topic suites — REQ-06 and Qt-free gate.
- [x] `tests/simulation/fixtures.h` — publish independent run/snapshot/schedule fixtures and the shared-observation mapping consumed by tests — REQ-06.
- [x] `tests/simulation/schedule-test.cpp` — cover the full deadline/due matrix, early rearm, Drop/Slowdown, huge elapsed and schedule immutability after rejected commands — REQ-03/04.
- [x] `tests/simulation/state-test.cpp` — cover create/validate, transitions, edits, run/revision identity, Stop/new-run retention, acceptance case and rejected immutability — REQ-01/02/04/INV-2–4.
- [x] `tests/simulation/snapshot-test.cpp` — cover copied ownership/lifetime, post-mutation stability, classify source/shell roles across frames/seeds, source phase boundaries and resolution edits — REQ-02/06.
- [x] `TESTING.md`, `AGENTS.md`, `bmad-maintenance.md` — document new suites, commands, fixture mapping and AD-18 ownership — REQ-06.

**Acceptance Criteria:**
- REQ-01: WHEN accepted lifecycle/AV/N commands and advances are applied, the simulation shall follow the architecture transition table and increment revision once per applied mutation and runId on Start.
- REQ-02: WHEN a snapshot is retained and the producer mutates or is destroyed, the retained snapshot shall remain unchanged and classify shall return the source plus ordered shell roles from snapshot values.
- REQ-03: WHEN the pure schedule is queried 1 ns before and at each slot deadline, it shall not advance early, shall return the Drop/Slowdown due count, and shall expose exact rational next deadlines without overflow.
- REQ-04: WHEN an invalid AV/N, invalid advance count or wrong-phase lifecycle command is issued, the simulation shall reject it without changing state, schedule, runId or revision.
- REQ-05: WHEN the existing desktop app, probe and suites run, the Qt clock shall remain the only live owner and observable behavior shall match the baseline.
- REQ-06: WHEN the topic suites, independent fixture mapping and Qt-free/desktop gates run, all shall pass without sleeps, skips or dropped checks.
- INV-2, INV-3, INV-4: WHEN snapshots are observed through the run including frame 600, the source/radius equations and Held/600 endpoint shall match the architecture.

## Implementation Notes

- Added pure `chaos::simulation` owned `Snapshot`/`classify` (`src/simulation/snapshot.h`), rational `FrameSchedule` (`src/simulation/schedule.h/.cpp`) and `Simulation`/`validate`/commands (`src/simulation/simulation.h/.cpp`). Reused `SimulationConfig` from `startup.h`, `simulationGeometry` and role rules; `RunPhase` moved to core with desktop aliases in `emission.h`/`run-controls.h`; legacy desktop `FrameSchedule` delegates to the core while `EmissionClock` remains the sole live desktop run owner.
- Added test-only repo-relative independent fixtures (`tests/simulation/fixtures.h`) and pure suites `schedule-test`, `state-test`, `snapshot-test` registered as `chaos-simulation-schedule`, `chaos-simulation-state`, `chaos-simulation-snapshot`; documented suite roster, ownership, fixtures and commands in `TESTING.md`, `AGENTS.md`, `bmad-maintenance.md`. `src/config.toml` bytes unchanged.
- Review patch pass (2026-12-28): added Stopped-phase valid AV/N edits, frame-599 pause/resume to Held/600, authoritative-ahead Drop case, fixture-driven outcome/sourceRole/validation/reason expectations, truly fractional 755 ms pause case, guarded shell indexing, saved-copy retention check, and a deterministic virtual-time driver trace composing caller-owned `FrameSchedule` with `Simulation`; removed vacuous schedule-coupling assertions/claims, clarified base-frame-0 schedule contract comments, and clarified test-only fixture access path. Did not edit agent-context files further; AGENTS direct-run command item is deferred.
- Follow-up review patch pass (2026-12-28): added Stopped wrong-phase Pause/Resume/advance immutability checks and independent post-mutation retained-snapshot revalidation; guarded failure-path vector indexing in state/snapshot tests; consumed and mapped `referenceComplementaryDisplay` and `resolutionValidationCases`; corrected fixture ownership mapping and TESTING snapshot coverage; removed unused `<limits>` includes.
- High-risk checks: rejected-command immutability is covered by `state-test` invalid-immutability assertions (state, runId and revision unchanged; the caller-owned schedule is structurally unreachable by `Simulation`) and reviewed separately; the single live desktop owner is verified by static ownership grep, unchanged `EmissionClock` wiring and unchanged desktop suites. No second live writer or Step was added.

### Extended test inventory (after S0/S4)

| Module / topic | Current selector / executable | Primary fault covered | Inputs / expectations / tolerance | Environment / overlap |
| --- | --- | --- | --- | --- |
| Simulation / rational schedule | `chaos-simulation-schedule` (`schedule-test`, `tests/simulation/schedule-test.cpp`) | Wrong slot/deadline rounding, early advance, Drop/Slowdown mismatch, overshoot/huge-elapsed overflow, authoritative-ahead negative due, fractional pause retention or schedule/driver composition drift. | Slots 1–600 one ns before and at each deadline; fresh/armed Drop and Slowdown; 755 ms fractional case; 12.5 s overshoot; `nanoseconds::max()` saturation; deterministic virtual-time driver through Held/600 and new-run reset; exact ns/frame equality. | Qt-free plain C++, no display/Qt timers/sleeps; primary schedule and composition owner. |
| Simulation / state and commands | `chaos-simulation-state` (`state-test`, `tests/simulation/state-test.cpp`) | Wrong validation/lifecycle/identity, phase guard or edit retention, wrong Held saturation or rejected-command mutation. | Create/validate matrix; Start/Pause/Resume/Stop/new run; Stopped/Running/Paused/Held AV/N edits; pause/resume at 0/10/61/599 to Held/600; oversized frame saturation; invalid AV/N/count/wrong-phase immutability; shared reference trace; exact fields/counters, geometry doubles `1e-9`. | Qt-free plain C++, independent oracles and `fixtures.h`; primary state/validation owner. |
| Simulation / owned snapshots and classify | `chaos-simulation-snapshot` (`snapshot-test`, `tests/simulation/snapshot-test.cpp`) | Borrowed snapshot lifetime, post-mutation/Stop/new-run retention loss, wrong source phase or shell role/count, resolution edit drift. | Retained/copied snapshots after mutation and producer destruction; full frames 0–600 × AV `{0,0.5,1,2,7.25}` × N `{1,2,5,10}` × alternation; both display flags; source boundaries; endpoint counts with same-frame AV edits; exact enums/counts, doubles `1e-9`. | Qt-free plain C++, independent interval/group oracles and `fixtures.h`; primary snapshot/classify owner. |
| Retained pure geometry/roles/startup | `chaos-simulation`, `chaos-simulation-roles`, `chaos-simulation-startup` | Regressions in existing geometry/roles/startup rules after S4 additions. | Existing independent oracles and matrices unchanged; exact counts/enums and geometry `1e-9`. | Qt-free; all passed unchanged in Qt-free and desktop builds. |
| Retained desktop adapters/timers/ownership | `space-view` and `space-view-dpr2` offscreen suites, including `frameDeadlines`, `alternatingTimingModes`, `pauseNearEndpointResumeHeld`, `newRunFromHeld`, `stopResetsAndRetainsState` | Legacy `FrameSchedule` adapter drift, real timer/clock ownership or GUI lifecycle regression. | Existing assertions unchanged; focused selectors pass default and full serial run passes both DPRs. | Qt offscreen real timers/paint, retained ownership/ adapter overlap as before. |

### Comparable verification evidence

- Host / toolchain: Linux x86_64 host as recorded in prior S4 predecessor evidence, `g++ 13.3.0`, CMake/CTest 3.28.3, Qt 6.12.1; date 2026-12-28; Debug configure.
- Revision: baseline `4ab1bbc2b7bf4956397d382f8e96bbbd64eb8f47` with this story and review patches on top; all numbers below are post-patch final runs.
- Qt-free gate: fresh `rm -rf build/chaos-core && cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON` configured in 0.3 s; build succeeded; CTest 6/6 passed in 0.67 s (`chaos-simulation` 0.06 s, `-roles` 0.31 s, `-startup` 0.00 s, `-schedule` 0.01 s, `-state` 0.00 s, `-snapshot` 0.27 s); direct `schedule-test`, `state-test`, `snapshot-test` passed; `ldd build/chaos-core/schedule-test` shows no Qt linkage; no Qt includes under `src/simulation` or `tests/simulation`.
- Desktop gate: `./src/compile.sh` and `cmake --build build/space-view --parallel 3` succeeded; `ctest --test-dir build/space-view -N` registered 8 tests (6 pure, `space-view`, `space-view-dpr2`); serial `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` passed 8/8 in 490.70 s (`space-view` 226.63 s, `space-view-dpr2` 263.38 s), 0 failures and 0 skips.
- Focused desktop command `./build/space-view/space-view-test frameDeadlines alternatingTimingModes pauseNearEndpointResumeHeld newRunFromHeld stopResetsAndRetainsState -platform offscreen`: 7 passed, 0 failed, 0 skipped (45.226 s).
- Ownership/static checks: no `simulation/simulation.h` or `chaos::simulation::Simulation` references in desktop production files; `git diff --exit-code 4ab1bbc2b7bf4956397d382f8e96bbbd64eb8f47 -- src/config.toml` clean.
- Matrix audit: all six I/O matrix rows are covered by registered suites/checks that ran and passed (state, snapshot, schedule, Qt-free and desktop gates), with no skipped checks.

## Plan Change Log

## Review Triage Log

### 2026-12-28 — Review pass
- verdicts: 26 findings — high 0, medium 0, low 22, false 4, maybe-false 0
- findings:
  - `[low]` `[patch]` Blind hunter: schedule-immutability tests are not coupled to simulation and cannot detect a schedule mutation — reframed tests/docs to the architecture's caller-owned standalone schedule; removed vacuous coupling assertions and added deterministic virtual-time driver composition coverage.
  - `[low]` `[patch]` Blind hunter: Stopped-phase valid AV/N edits are untested — added Stopped edit assertions with applied revision and unchanged phase/frame/runId.
  - `[low]` `[patch]` Blind hunter: pure suites omit pausing near frame 600 and resuming to Held — added frame-599 pause/resume to Held/600 test.
  - `[low]` `[patch]` Blind hunter: `ReferenceStep::outcome`/`sourceRole` fixture fields are never asserted — mapped and asserted fixture outcome and source roles in state/snapshot tests.
  - `[low]` `[patch]` Blind hunter: published rejection-code constants are not consumed as expectations — state/schedule assertions now use fixture reason-code constants.
  - `[low]` `[patch]` Blind hunter: only resolution validation fixtures are published; invalid AV/count lists are duplicated — added shared invalid-AV/command-resolution/advance-count fixture lists and consumed them.
  - `[low]` `[patch]` Blind hunter: Drop/base-frame contract is ambiguous and authoritative-ahead is untested — clarified base-frame-0 contract comments and added `drop-authoritative-ahead` case.
  - `[low]` `[patch]` Blind hunter: state-test shell indexing can run past a short classification result — guarded loop by both shell and wave sizes.
  - `[low]` `[patch]` Blind hunter: tautological `sameSnapshot(beforeEdit, beforeEdit)` and duplicate radius check — replaced tautology with saved-copy comparison after edit and removed duplicate check.
  - `[low]` `[patch]` Blind hunter: 750 ms fractional fixture is exactly slot 45 — changed to 755 ms strictly inside slot 45 with unchanged next deadline.
  - `[low]` `[patch]` Blind hunter: fixtures are test-local without an exposed access path — documented the repo-relative test-only include path in header and `TESTING.md`.
  - `[false]` `[reject]` Blind hunter: result file leaves notes/triage/Auto Run Result empty and tasks unticked — finalize step writes these and ticks completed tasks; plan-only workflow state, no code defect.
  - `[false]` `[reject]` Edge case: finite AV near `DBL_MAX` can overflow geometry doubles — architecture explicitly accepts finite nonnegative AV; no finite bound is specified and rejecting contract-valid finite values would violate the contract; extreme double overflow is inherent in the double geometry domain.
  - `[false]` `[reject]` Edge case: `run-controls.h` removed a complete `RunPhase` definition — baseline header only forward-declared `enum class RunPhase;`; the diff adds the core namespace forward declaration and alias, so completeness and include behavior are unchanged.
  - `[low]` `[patch]` Verification gap: valid Stopped AV/N edits are unverified — same root cause as Stopped edits; patched with explicit Stopped-edit test.
  - `[low]` `[patch]` Verification gap: Drop branch for authoritative frame ahead of target is untested — added authoritative-ahead Drop case asserting due 0 and next-deadline advance.
  - `[low]` `[patch]` Verification gap: fixture `sourceRole` fields are never asserted — added mapped source-role assertions in reference loops.
  - `[low]` `[patch]` Verification gap: tautological pre-edit snapshot comparison — saved pre-edit copy before mutation and compared retained snapshot after edit.
  - `[low]` `[patch]` Intent alignment: schedule lifecycle/rejection immutability tests sit at a vacuously separate surface and no virtual-time composition exists — architecture keeps schedule caller-owned; removed vacuous assertions, documented separation, and added deterministic virtual-time driver trace.
  - `[false]` `[reject]` Intent alignment: desktop adapter boundary differs from strict no-change reading — architecture/migration S4 explicitly permits switching compatible rule helpers while keeping `EmissionClock` live and forbidding `Simulation`/`Snapshot` wiring, which is what the diff does.
  - `[low]` `[patch]` Intent alignment: fixture publication is test-local rather than exported — documented test-only repo-relative access path for downstream interaction/tools tests; no production surface was requested.
  - `[low]` `[patch]` Intent alignment: test surface lacks Stopped edits, virtual-time composition and executable ownership assertion — added Stopped/virtual-time coverage and recorded ownership inspection evidence in finalize.
  - `[low]` `[defer]` Repo rules: `AGENTS.md:48` direct-run commands omit geometry/roles/startup tests — real roster mismatch under REVIEW.md rule 4; deferred because the fix edits an agent-context file.
  - `[low]` `[patch]` Repo rules: `TESTING.md` claims every-phase edits but Stopped was untested — updated wording and added Stopped tests.
  - `[low]` `[patch]` Repo rules: `TESTING.md` claims fixture reason-code consumption but tests hardcoded literals — tests now consume fixture constants and documentation matches.
  - `[low]` `[patch]` Repo rules: `TESTING.md` claims schedule immutability after rejected commands but test was vacuous — removed claim and reframed schedule/driver documentation and tests.

### 2026-12-28 — Review pass
- verdicts: 28 findings — high 0, medium 0, low 26, false 2, maybe-false 0
- findings:
  - `[low]` `[defer]` Blind hunter: `AGENTS.md:48` direct-run commands omit geometry/roles/startup tests — carried: prior pass found the roster mismatch and deferred it as DW-6 because the fix edits an agent-context file; no new action.
  - `[low]` `[reject]` Blind hunter: plan still claims schedule-coupling coverage in Code Map and execution checklist — stale plan wording only; no code defect or deviation, so rejected under the plan-file triage rule.
  - `[low]` `[reject]` Blind hunter: triage log says schedule assertions consume reason-code constants — plan-only wording inaccuracy; schedule tests intentionally have no command surface and no code defect is present.
  - `[low]` `[patch]` Blind hunter: fixture map omits `resolutionValidationCases` — added it to the `tests/simulation/fixtures.h` shared observation map and the `TESTING.md` mapping.
  - `[low]` `[patch]` Blind hunter: `referenceComplementaryDisplay` is unused and unmapped — consumed it in state acceptance and snapshot shell-sample checks and documented it in both fixture maps.
  - `[low]` `[patch]` Blind hunter: fixture map omits schedule-test's `referenceTrace.back().state` dependency — documented the state/schedule/snapshot split in `fixtures.h` and `TESTING.md`.
  - `[low]` `[patch]` Blind hunter: retained snapshot checks compared pre-mutation copies without independent revalidation — added post-mutation `expectState`/`checkSnapshotSpec` assertions against the old frame/AV/resolution.
  - `[low]` `[patch]` Blind hunter: Stopped-phase Pause/Resume/advance rejections untested — added rejection and snapshot-immutability assertions in `state-test.cpp` `checkStoppedEdits`.
  - `[low]` `[reject]` Blind hunter: advance precedence between wrong-phase and invalid-count is undocumented/untested — both invalid combinations reject without mutation; the architecture specifies no precedence, and combined invalid input is not an everyday caller path.
  - `[low]` `[reject]` Blind hunter: virtual-time driver covers only Drop and partial reset assertions — Slowdown and reset retention are already exercised directly in `schedule-test` and `state-test`; duplicating composition coverage adds bulk without a current defect.
  - `[low]` `[reject]` Blind hunter: `ReferenceStep` label-keyed dispatch is brittle — mismatch fails via `EXPECT(false)` and never silently passes; restructuring fixtures to structured commands is more than a direct correction.
  - `[low]` `[reject]` Blind hunter: `classify` ignores stored `sourcePhase` on mutated snapshots — snapshots are immutable owned observations by contract; `sourcePhase` is derived from frame/alternation and inconsistent manual mutation is outside the valid snapshot domain.
  - `[low]` `[patch]` Blind hunter: REQ-05 ownership has no registered guard — carried: prior pass recorded manual ownership inspection evidence; architecture's REQ-05 check method is inspect ownership plus desktop gates, not a new test surface.
  - `[low]` `[reject]` Blind hunter: result says high-risk checks were reviewed separately without reviewer record — plan-only bookkeeping wording; no code defect or deviation.
  - `[low]` `[reject]` Blind hunter: state/snapshot suites duplicate independent helper code — no current defect; keeping topic oracles independent is intentional and consolidating helpers is larger than a direct correction.
  - `[low]` `[patch]` Blind hunter: `TESTING.md` snapshot bullet lacked a coverage summary — added the missing coverage summary matching the test-layout section.
  - `[low]` `[patch]` Blind hunter: unused `<limits>` includes in `schedule.cpp` and `snapshot-test.cpp` — removed both includes.
  - `[false]` `[reject]` Edge case: negative authoritative frame differs between Drop and Slowdown — authoritative frame is the simulation's frame, always 0..600 with no negative path; negative input is outside the `FrameSchedule::due` contract and not a valid-input defect.
  - `[low]` `[patch]` Edge case: `snapshot-test.cpp` indexes shells after non-fatal size checks — guarded `pausedOff` and `pausedOn` indexing by their sizes.
  - `[low]` `[patch]` Edge case: `snapshot-test.cpp` indexes `beforeEdit.waves` up to `edited.waves.size()` — bounded the loop by both wave sizes.
  - `[low]` `[patch]` Edge case: `state-test.cpp` indexes `beforeEdit.waves` up to `afterEdit.waves.size()` — bounded the loop by both wave sizes.
  - `[low]` `[reject]` Edge case: schedule-test does not cover schedule immutability after rejected commands — same stale plan-only claim as the blind finding; no code defect.
  - `[low]` `[patch]` Verification gap: Stopped-phase Pause/Resume/advance rejections unverified — grouped with the blind finding; added Stopped rejection and immutability checks in `state-test.cpp`.
  - `[low]` `[patch]` Intent alignment: schedule lifecycle/REQ-04 immutability lives off the Simulation API — carried: architecture keeps the schedule caller-owned; prior pass removed vacuous coupling assertions and added a deterministic virtual-time driver trace.
  - `[low]` `[patch]` Intent alignment: `baseFrame` missing from `due` signature — carried: architecture fixes start base frame 0 and next slot 1; prior pass documented the base-frame-0 contract and authoritative-ahead Drop case.
  - `[low]` `[patch]` Intent alignment: fixtures are test-only, not an exported artifact — carried: prior pass documented the repo-relative test-only access path for downstream tests; no production artifact was requested.
  - `[false]` `[reject]` Intent alignment: desktop adapter delegation diverges from strict no-change reading — carried: architecture/migration S4 permits compatible helper delegation while preserving `EmissionClock` as sole live owner and forbidding Simulation/Snapshot wiring.
  - `[low]` `[defer]` Repo rules: `AGENTS.md:48` direct-run commands omit geometry/roles/startup — carried: same roster mismatch already deferred as DW-6 because fixing agent-context files is deferred.

## Design Notes

- Public contract in `chaos::simulation`: `Snapshot` owns by value `RunPhase phase` (`Stopped/Running/Paused/Held`), `SourcePhase sourcePhase` (`Visible` when alternation is off or `floor(frame/60)` even, else `Complementary`), frames 0–600, effective AV/N/alternation, `sourceX` and `waves`; `classify` returns `{SourceRole source; vector<ShellRole> shells}`. Reject reason codes and validation diagnostics are `invalid-av`, `invalid-resolution`, `invalid-count`, `wrong-phase` with field `av`/`resolution`; config accepts baseline N=1, command SetResolution accepts only 2/5/10. Same-value SetAv/SetResolution and Stop at Stopped are `Unchanged` (no revision bump); rejected/wrong-phase preserve both counters.
- Schedule golden examples: slot 1 deadline `16,666,667 ns`, slot 2 `33,333,334 ns`, slot 60 `1,000,000,000 ns`. At `deadline(1)-1ns` due is 0 and nextDeadline stays slot 1; at slot 60 due is 60 for Drop and 1 for Slowdown, next slot 61. Use quotient/remainder deadline/slot arithmetic so `nanoseconds::max()` cannot overflow.
- Reference shared fixture (`AV=0.5, N=2, alternating on, complementary off`): Start -> Running/0; advance 60 -> frame 60 SourceRole Paired, first two shells; advance 1 -> frame 61, emission index 2 first appears as Chosen; Pause, SetAv(1), SetResolution(5) -> Paused/61 with 6 shells; Resume, advance 539 -> Held/600, sourceX=10, 50 emitted shells, 30 Chosen. Keep legacy `FrameSchedule` adapter delegating so existing `EmissionClock` remains the only desktop run owner.
- Publish fixture mapping in `TESTING.md`: geometry -> `chaos-simulation`; roles -> `chaos-simulation-roles`; startup -> `chaos-simulation-startup`; state/snapshot -> `chaos-simulation-state`/`chaos-simulation-snapshot`; schedule -> `chaos-simulation-schedule`; all with `tests/simulation/fixtures.h` symbols for shared observations.

## Verification

**Commands:**
- `rm -rf build/chaos-core && cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON` — expected: Qt-free configure succeeds.
- `cmake --build build/chaos-core --parallel 3` — expected: pure library and all six topic tests build.
- `ctest --test-dir build/chaos-core --output-on-failure --no-tests=error` — expected: geometry, roles, startup, schedule, state and snapshot suites pass.
- `./build/chaos-core/schedule-test && ./build/chaos-core/state-test && ./build/chaos-core/snapshot-test` — expected: direct topic suites pass without Qt/display/sleep.
- `! grep -R -E '#include [<"]Q' src/simulation tests/simulation` — expected: no Qt includes in pure module sources or tests.
- `! grep -R -E 'simulation/simulation\.h|chaos::simulation::Simulation([^A-Za-z_]|$)' src/emission.h src/emission.cpp src/main.cpp src/space-view.h src/space-view.cpp src/run-controls.h src/run-controls.cpp src/colors.cpp` — expected: desktop app/probe do not instantiate Simulation before G1.
- `./src/compile.sh` — expected: desktop configure/build succeeds.
- `cmake --build build/space-view --parallel 3` — expected: all desktop targets build.
- `ctest --test-dir build/space-view -N` — expected: eight suites registered (six pure, `space-view`, `space-view-dpr2`).
- `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` — expected: all eight suites pass at both DPRs, no skips.
- `./build/space-view/space-view-test frameDeadlines alternatingTimingModes pauseNearEndpointResumeHeld newRunFromHeld stopResetsAndRetainsState -platform offscreen` — expected: desktop schedule/lifecycle checks pass.
- `git diff --exit-code 4ab1bbc2b7bf4956397d382f8e96bbbd64eb8f47 -- src/config.toml` — expected: startup bytes unchanged.

## Auto Run Result

Status: built

### Summary

Published the Qt-free `chaos::simulation` simulation API: owned `Snapshot`/`classify`, pure rational `FrameSchedule`, and deterministic `Simulation` with lifecycle/AV/N commands, identity counters, Held/600 saturation, stable rejection codes and validation diagnostics. Added independent shared fixtures and three Qt-free topic suites plus a deterministic virtual-time driver trace, while the desktop `FrameSchedule` adapter delegates to the core and `EmissionClock` remains the sole live desktop owner. The follow-up thorough review patched coverage and documentation gaps without changing the published behavior.

### Files changed

- `src/simulation/snapshot.h` — owned `RunPhase`/`SourcePhase`/`Snapshot`/`Classification` and `classify`.
- `src/simulation/schedule.h`, `src/simulation/schedule.cpp` — pure rational schedule with overflow-safe deadlines/due and next-slot state; removed unused `<limits>` include on the follow-up pass.
- `src/simulation/simulation.h`, `src/simulation/simulation.cpp` — validation, create/apply/advance/snapshot, identity, transitions and stable diagnostics.
- `src/emission.h`, `src/emission.cpp`, `src/run-controls.h` — core `RunPhase` aliases and legacy `FrameSchedule` adapter; live clock ownership unchanged.
- `CMakeLists.txt` — core sources and six pure test registrations.
- `tests/simulation/fixtures.h` — independent test-only shared fixtures; follow-up consumed `referenceComplementaryDisplay`, and documented `resolutionValidationCases` plus the state/schedule/snapshot consumption split.
- `tests/simulation/schedule-test.cpp` — Qt-free schedule suite and deterministic virtual-time driver trace.
- `tests/simulation/state-test.cpp` — follow-up added Stopped wrong-phase Pause/Resume/advance immutability checks, independent post-mutation retained-snapshot revalidation, and bounded wave loops.
- `tests/simulation/snapshot-test.cpp` — follow-up guarded failure-path shell/wave indexing, consumed the reference display fixture, revalidated retained snapshots after AV edits, and removed unused `<limits>`.
- `TESTING.md`, `AGENTS.md`, `bmad-maintenance.md` — suite roster, commands, ownership and fixture mapping; follow-up completed the snapshot coverage summary and fixture mapping details.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-s4-simulation/tickets/story-run-deterministic-state-and-retain-snapshots-result.md` — plan, notes, inventory, evidence, triage logs and result.

### Review findings

- First pass: 26 findings — 0 high, 0 medium, 22 low, 4 false, 0 maybe-false.
  - Patched: 21 low findings (Stopped phase valid AV/N edits, endpoint pause/resume, authoritative-ahead Drop, fixture-driven expectations, fractional pause value, guarded indexing, saved-copy retention, virtual-time driver trace, removed vacuous schedule-coupling assertions, clarified schedule/fixture contracts and synced `TESTING.md`).
  - Deferred: 1 low item (`AGENTS.md:48` direct-run commands omit `geometry/roles/startup` tests; edits an agent-context file).
  - Rejected: 4 false findings — result bookkeeping at in-review (finalize handles it), finite AV double overflow against the finite-nonnegative contract, `run-controls.h` unchanged forward-declaration completeness, and architecture-permitted desktop adapter delegation.
- Follow-up pass (thorough): 28 findings — 0 high, 0 medium, 26 low, 2 false, 0 maybe-false.
  - Patched this pass: 11 new low findings — added Stopped wrong-phase rejection/immutability checks; independently revalidated retained snapshots after mutation; bounded three failure-path vector loops/indexes; consumed and mapped `referenceComplementaryDisplay`; documented `resolutionValidationCases` and the schedule-test fixture dependency; added the `TESTING.md` snapshot coverage summary; removed two unused `<limits>` includes. Four carried prior patch rows were re-recorded without new edits.
  - Deferred: 2 rows (same carried low `AGENTS.md:48` roster finding already recorded as DW-6; the existing `deferred` list item was preserved unchanged).
  - Rejected low (9): plan-only stale schedule-claims/wording and separate-review record (no code defect/deviation); `advance` wrong-phase versus invalid-count precedence (both reject without mutation; no specified precedence or everyday combined-invalid path); virtual-time driver limited to Drop/partial reset checks (Slowdown and retention already directly covered); `ReferenceStep` label dispatch (mismatch fails via `EXPECT(false)`, never silently passes; structured refactor is beyond direct correction); `classify` ignoring manually mutated `sourcePhase` (snapshots are immutable observations; inconsistent mutation is outside the valid domain); duplicated helper oracles (independent topic oracles intentional; consolidation larger than direct correction).
  - Rejected false (2): negative authoritative frame differing between Drop and Slowdown (invalid frame is outside the 0..600 simulation contract and unreachable); strict no-change desktop reading contradicted by the architecture/migration allowance for compatible helper delegation while `EmissionClock` stays sole live owner.
  - Follow-up review recommendation: `false` — no high or medium findings were found or patched in this pass; no unverified high-risk issue remains.

### Verification performed

- Qt-free gate: fresh configure succeeded; build succeeded; CTest 6/6 passed in 0.66 s (`chaos-simulation` 0.06 s, `-roles` 0.32 s, `-startup` 0.00 s, `-schedule` 0.01 s, `-state` 0.00 s, `-snapshot` 0.26 s); direct `schedule-test`, `state-test` and `snapshot-test` passed; no Qt includes under `src/simulation` or `tests/simulation`.
- Desktop gate: `./src/compile.sh` and `cmake --build build/space-view --parallel 3` succeeded; `ctest --test-dir build/space-view -N` registered 8 tests; serial `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` passed 8/8 in 490.16 s (`space-view` 226.15 s, `space-view-dpr2` 263.35 s), 0 failures and 0 skips.
- Focused desktop command `./build/space-view/space-view-test frameDeadlines alternatingTimingModes pauseNearEndpointResumeHeld newRunFromHeld stopResetsAndRetainsState -platform offscreen`: 7 passed, 0 failed, 0 skipped (45089 ms).
- Ownership/static checks: desktop app/probe do not reference `simulation/simulation.h` or instantiate `chaos::simulation::Simulation`; `git diff --exit-code 4ab1bbc2b7bf4956397d382f8e96bbbd64eb8f47 -- src/config.toml` clean; no Qt includes in pure module sources/tests; all six I/O matrix rows have passing suite or documented ownership-inspection evidence.

### Residual risks

- `AGENTS.md:48` direct-run commands still omit `geometry-test`, `roles-test` and `startup-test`; tracked in the existing `deferred` item and DW-6 for an agent-context edit.
- Shared fixtures are a test-only repo-relative header (`tests/simulation/fixtures.h`), not an exported production target; downstream owners include it by the documented path.

