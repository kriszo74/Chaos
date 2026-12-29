---
title: 'Publish the isolated session facade'
type: feature
ticket: '1'
created: '2026-12-29'
status: done
baseline_revision: '24108d7c43741ecc5ae050c506656b40e40b8ae8'
route: full
route_source: auto
risk: high
review: thorough
review_source: pinned
lenses_ran: [blind-hunter, edge-case-hunter, verification-gap, intent-alignment, repo-rules]
review_loop_iteration: 0
followup_review_recommended: false
context:
  - '_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md'
  - '_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md'
  - 'TESTING.md'
warnings: [oversized]
deferred:
  - summary: >-
      The architecture spine and migration plan still describe pre-P2/P3 broad src exports and removed Interaction header paths.
    evidence: |-
      Both are frozen status: final context documents (inspected_revision 9bd9fac, updated 2026-12-29) outside the trusted P3 scope allowed_paths; their stale export and path claims predate P3 (P2 already changed Simulation paths/exports).
    location: >-
      _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md:82; _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md:90
    severity: low
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06; INV-1, INV-2, INV-3

**Problem:** `chaos-interaction` still exports the broad `src/` root and keeps its headers outside the approved façade root, mixing camera/gesture policy with the session API and never re-exporting the approved P2 Simulation values under Interaction names. A GUI consumer cannot read `FrameView` and startup results through a façade alone without risking access to Simulation operations or camera policy.

**Approach:** Publish the Interaction façade under `src/interaction/include/chaos/interaction/` (`session.h`, `input.h`, `values.h`), move `Camera`, `PointerEffects`, `InputEngine` and implementations under `src/interaction/internal/`, and re-export the 13 approved P2 values as `chaos::interaction` aliases while retaining only the approved Simulation value root. Update interaction tests, the named Qt test exception, guard policy/fixtures, documentation and the P3 handoff record.

## Boundaries & Constraints

**Always:** INV-1: only `Simulation` commits run state; rejected/unchanged inputs preserve state, schedule, tokens and effects. INV-2: time advances only through explicit commands or due wakes. INV-3: camera/zoom work in every phase without changing simulation revision. Preserve I1–I2 replay outcomes, stale-token handling and startup diagnostics. Re-export only the approved 13 P2 value types; keep operational declarations, internal headers and live Simulation access out of the public façade closure. Keep `EmissionClock` and `SpaceView` as the live desktop path until G1/G2.

**Never:** Do not switch the desktop writer or wire GUI production code to `Session`; do not change `src/config.toml`, Simulation value/operation behavior, `src/emission.*`, `src/space-view.*`, `src/main.cpp` or `src/run-controls.h`; do not add Step, tools, storage or Qt to pure targets; do not expose camera/gesture policy to production GUI consumers; do not edit ticket files or close either initiative; do not remove the approved Simulation value root export from `chaos-interaction`.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-01, REQ-02, REQ-05 | FACADE_READER | Consumer includes `chaos/interaction/session.h` with only public usage roots | `FrameView` and startup values compile and run using `chaos::interaction` names; closure reaches only public Interaction headers and approved Simulation value headers | Any missing public root or operation/internal header in closure fails the gate |
| REQ-02, REQ-05 | VALUE_ALIASES | All 13 approved P2 values accessed as Interaction names | Each alias names the exact approved Simulation value type; frame constants match | Unknown or non-approved Simulation type is absent |
| REQ-03 | POLICY_HIDDEN | Consumer with only public usage roots names `Camera`, `InputEngine`, `PointerEffects` or includes an internal header | Compilation fails and no policy declaration is reachable | Negative compile fixtures must fail |
| REQ-03, REQ-05 | RETAINED_COPY | Consumer retains and edits a `FrameView` copy while the session changes | Live session and subsequent views keep their own values; no path back to live state exists | Copy edits cannot mutate the session |
| REQ-04, INV-1, INV-2, INV-3 | REGRESSION | I1–I2 topic suites, S4 fixtures, Qt parity and desktop suites | Replay outcomes, wake/paint tokens, startup diagnostics, time rules and camera phase isolation remain unchanged | Any mismatch or skip fails the gate |
| REQ-06 | HANDOFF | P3 candidate passes all applicable checks | Result records full candidate revision, P2 evidence link, commands and reader/interaction/desktop results for P4 | Missing or failing evidence keeps P4 blocked |

</intent-contract>

## Code Map

- `src/interaction/include/chaos/interaction/{values.h,input.h,session.h}` -- public façade: Interaction value aliases/constants, plain pointer/wheel/quaternion input values, `Session`, `FrameView`, results, effects and tokens.
- `src/interaction/internal/{camera.h,input.h,camera.cpp,input.cpp,session.cpp}` -- private camera/gesture policy and session implementation, compiled by `chaos-interaction`.
- `src/interaction/CMakeLists.txt` -- compile internal sources; export only `src/interaction/include` and `src/simulation/values/include`; link `chaos-simulation` privately.
- `tests/interaction/{camera,input,session}-test.cpp` -- update includes and use Interaction value names; add retained-copy independence coverage; keep registrations.
- `src/space-view-test.cpp` -- include only relocated internal camera/input headers for `cameraEngineParity` under the existing named test-only exception; no desktop production switch.
- `tests/architecture/{allowlist.json,guard.py,test_guards.py,inventory.md}`, `fixtures/current/` -- remove `interaction-broad-src-export`, update named test destinations, reject provider operation headers in public re-export closures, add live façade reader/closure and negative policy fixtures, record P3 receipt.
- `tests/architecture/scopes/3-1-publish-the-isolated-session-facade.json`, `TESTING.md`, `AGENTS.md`, `bmad-maintenance.md` -- trusted P3 scope and updated boundary documentation.
- `_bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/tickets/epic-session-facade-isolation/tickets/story-publish-the-isolated-session-facade-result.md` -- this plan, review triage, verification and P3 handoff receipt.

## Tasks & Acceptance

**Execution:**
- [x] `src/interaction/include/chaos/interaction/{values.h,input.h,session.h}` -- add public façade headers with 13 approved value aliases, plain input values and session declarations using Interaction names -- REQ-01/REQ-02/REQ-03/REQ-05.
- [x] `src/interaction/internal/{camera.h,input.h,camera.cpp,input.cpp,session.cpp}` and old root files -- move policy/implementation private and update includes without changing behavior -- REQ-03/REQ-04/INV-1/INV-2/INV-3.
- [x] `src/interaction/CMakeLists.txt` -- compile internal sources and replace the broad `src` export with the façade root alongside the approved value root -- REQ-01/REQ-02/REQ-03.
- [x] `tests/interaction/{camera,input,session}-test.cpp` -- update includes and Interaction value names; add retained-copy mutation independence test -- REQ-02/REQ-04/REQ-05.
- [x] `src/space-view-test.cpp` -- update test-only interaction includes to internal policy paths without changing desktop assertions -- REQ-03/REQ-04.
- [x] `tests/architecture/{allowlist.json,guard.py,test_guards.py,inventory.md}` and `tests/architecture/fixtures/current/` -- remove completed broad-src exception, update test exception paths, enforce value-only re-export closure, add live reader/closure/negative fixtures and P3 receipt -- REQ-01/REQ-02/REQ-03/REQ-06.
- [x] `tests/architecture/scopes/3-1-publish-the-isolated-session-facade.json`, `TESTING.md`, `AGENTS.md`, `bmad-maintenance.md` -- record trusted P3 scope and update façade/root/ownership docs -- REQ-06.
- [x] `_bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/tickets/epic-session-facade-isolation/tickets/story-publish-the-isolated-session-facade-result.md` -- record implementation notes, P2 link and P3 handoff evidence for P4 -- REQ-06.

**Acceptance Criteria:**
- REQ-01: WHEN a consumer compiles against `chaos-interaction` usage requirements, the target shall export the façade root and approved Simulation value root only, not `src`.
- REQ-01: WHEN the façade headers are inspected, their resolved closure shall contain only approved public Interaction headers and approved P2 value headers, with no operational or internal header.
- REQ-02: WHEN a consumer names a GUI-visible value, all 13 approved P2 types and frame constants shall be available under `chaos::interaction` names without naming Simulation types.
- REQ-03: WHEN a production consumer with only public façade usage requirements attempts to name `Camera`, `InputEngine`, `PointerEffects` or include an internal Interaction header, compilation shall fail.
- REQ-03: WHEN the public façade is inspected, it shall expose no live Simulation instance, gesture implementation or camera policy.
- REQ-04: WHEN I1–I2 topic suites, S4 fixture replays, token tests, startup diagnostics, Qt parity and desktop suites run, their expected results shall remain unchanged and `EmissionClock`/`SpaceView` shall remain the live desktop path.
- REQ-05: WHEN a consumer includes the façade alone, it shall read `FrameView` and startup results through Interaction names, and mutating a retained copy shall not change live state.
- REQ-06: WHEN the P3 candidate passes, the result shall link the accepted P2 receipt and record the revision, commands, reader, interaction and desktop evidence for P4 without closing either initiative.
- INV-1: WHEN commands or wakes dispatch, only Simulation shall commit run state and rejected/unchanged inputs shall leave state, schedule, tokens and effects untouched.
- INV-2: WHEN virtual time is sampled early or advances, only explicit commands or due wakes shall advance simulation time.
- INV-3: WHEN camera or zoom input dispatches in Stopped, Running, Paused or Held, the view shall update without changing simulation revision.

## Implementation Notes

### P3 implementation (2026-12-29)

- Baseline: `24108d7c43741ecc5ae050c506656b40e40b8ae8` (story ticket opened for P3). P2 evidence: `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-shared-migration-verification/tickets/story-isolate-approved-simulation-values-result.md` records the accepted P2 value isolation receipt (candidate `c871582d8b825ec383caff80c427fdf74eea8c0a`, accepted at `9f6fbfff09079c5098d65160fc63a9b71cf303da` per the P3 story Notes).
- Public façade: added `src/interaction/include/chaos/interaction/values.h`, `input.h` and `session.h`. `values.h` re-exports exactly the 13 approved P2 types as `chaos::interaction` aliases (`Frame`, `WaveGeometry`, `SourceRole`, `ShellRole`, `RunPhase`, `SourcePhase`, `Snapshot`, `Classification`, `FrameHandling`, `SimulationConfig`, `DisplaySettings`, `StartupSettings`, `StartupDiagnostic`) plus `framesPerSecond`/`finalFrame`. `input.h` owns `Quaternion`, `WheelInput` and plain pointer values (`PointerAction`, `PointerButton` operators, `HitTarget`, `PointerInput`). `session.h` owns `Session`, `FrameView`, `SessionOutcome`, `SessionInput`, `CallbackToken`, `TimerAction`, `SessionEffects`, `SessionDispatchResult` and `SessionOpenResult` using only Interaction names.
- Hidden policy and implementation: moved `Camera`/`PointerEffects`/`InputEngine` and all implementations to `src/interaction/internal/{camera.h,input.h,camera.cpp,input.cpp,session.cpp}`; removed the old root headers/sources. `session.cpp` keeps `FrameSchedule`, `Simulation`, `parseStartup` and `classify` private and still holds the single live `Simulation` behind `Session::Impl`.
- Build boundary: `src/interaction/CMakeLists.txt` compiles the internal sources, exports only `src/interaction/include` and `src/simulation/values/include`, and keeps `chaos-simulation` linked PRIVATE. `interaction-broad-src-export` was removed from `tests/architecture/allowlist.json` only together with this replacement boundary.
- Tests: `camera-test.cpp` includes the public input values and module-internal camera header; `input-test.cpp` includes public input/values headers, module-internal input header and its existing test-only Simulation operation/fixture access, using Interaction value names; `session-test.cpp` includes only the public façade and shared fixtures, uses Interaction value names, and adds `checkRetainedViewCopyIndependence` (retained and edited `FrameView` copies cannot change live views or subsequent session changes; startup settings copies remain independent). Registrations are unchanged.
- Qt boundary: `src/space-view-test.cpp` includes only `interaction/internal/{camera,input}.h` for `cameraEngineParity` under the updated named test-only exception; no desktop production file, writer, `src/config.toml`, `src/emission.*`, `src/main.cpp` or `src/run-controls.h` changed.
- Guards and fixtures: `tests/architecture/guard.py` reports `provider-operation-header-in-public-closure` only when a public header closure reaches another module's header outside that provider's declared `value_header_roots` (a provider with no value root stays reachable; proved by a positive fixture), and includes `provider` on `forbidden-internal-include` events for named test exceptions. The live façade reader is a linked CMake consumer built against the staged repository targets, includes only `chaos/interaction/session.h` plus standard headers, exercises the full public session surface, `Session::open`, startup diagnostics/settings, `FrameView` dispatch/wake and retained-copy independence, and asserts its exact approved `-MM` closure (three façade headers plus four Simulation value headers); the negative policy readers cover `Camera`, `InputEngine`, `PointerEffects`, both internal headers, the legacy `src` root and every Simulation operation header plus the operation name; `test_guards.py` also has the provider-without-value-roots positive fixture (112 fixtures total). `inventory.md` records the P3 exception cleanup and receipt; `TESTING.md`, `AGENTS.md` and `bmad-maintenance.md` update the façade/root/ownership rules.
- Review patches (revision `6763157ed66c93d52fe6e0965fc9462b84f264b5`): the linked CMake reader, exact closure, provider-without-value-root fixture, operation-header/name negative readers, legacy-root fixture path correction, synthetic legal fixture P3 aliases, listed public CMake sources and documentation/scope wording updates above were applied after the thorough review pass.
- Follow-up review patches (2026-12-29): corrected internal-header negative reader paths to real private-root includes, asserted the exact 13 approved `values.h` aliases, made `value_header_roots` a required allowlist field with a schema-rejection fixture, hardened `-MM` dependency parsing/outside-repository errors and repo-relative fixture lookup, completed full-wave `sameSnapshot` and retained-copy wave/shell rechecks, added linked-reader failure diagnostics, and documented the explicit provider exemption in `TESTING.md`, `bmad-maintenance.md` and `inventory.md`.
- Scope: `tests/architecture/scopes/3-1-publish-the-isolated-session-facade.json` records the trusted P3 scope from baseline `24108d7c43741ecc5ae050c506656b40e40b8ae8` with approver `Interaction module owner (2026-12-29)`; neither initiative nor any ticket file was changed.

### P3 handoff receipt for P4 (2026-12-29)

- Final reviewed implementation candidate: `6763157ed66c93d52fe6e0965fc9462b84f264b5`, verified on clean record candidate `e5c298325548d19982ed3983faadb77f0c21cd06` (base `24108d7c43741ecc5ae050c506656b40e40b8ae8`; initial P3 `20ae14cc65503917e02ebfb2deca18aa9762c463`, guard refinement `47c82633c79917d68621f73764742721ab32e8d4`, review-patched reader/fixtures/docs `6763157ed66c93d52fe6e0965fc9462b84f264b5`; later commits only record evidence).
- P2 evidence linked above; accepted P2 value root retained unchanged under `src/simulation/values/include/`.
- Reader evidence: linked CMake façade reader build/run with exact `-MM` closure and negative policy readers from `python3 tests/architecture/test_guards.py --root .` (112/112 fixtures).
- Interaction evidence: `chaos-interaction-camera` (`camera-test`), `chaos-interaction-input` (`input-test`) and `chaos-interaction-session` (`session-test`) pass in both the Qt-free core gate and desktop CTest.
- Desktop evidence: desktop targets build and full desktop CTest passes both DPR suites plus all pure suites; `EmissionClock` and `SpaceView` remain the live desktop path.
- Status handoff: P3 evidence is recorded for P4; neither the Interaction nor Simulation initiative is closed by this story.

## Plan Change Log

## Review Triage Log

### 2026-12-29 — Review pass
- verdicts: 26 findings — high 0, medium 5, low 15, false 6, maybe-false 0
- findings:
  - `[low]` `[patch]` Blind hunter: handoff receipt lists earlier candidate plus later guard refinement without one unambiguous verified base — added explicit revision ladder and final reviewed candidate in the receipt.
  - `[low]` `[patch]` Blind hunter: inventory receipt omits the guard-refinement and review-patch revisions — updated inventory with the full candidate ladder and final results.
  - `[low]` `[patch]` Blind hunter: Review Triage Log and Plan Change Log empty at review time — this triage log records the pass; the guard refinement is recorded in Implementation Notes; Plan Change Log stays empty because no bad_plan loopback occurred.
  - `[false]` `[reject]` Blind hunter: Never wording forbids `src/space-view.*` and ticket files while the diff edits `src/space-view-test.cpp` and the result plan — refuted: production GUI sources are unchanged, the plan Code Map/tasks explicitly authorize the test-only include update, the story ticket file is untouched, and the result file is the required plan artifact.
  - `[low]` `[patch]` Blind hunter: static legal fixture still models pre-P3 `simulation::Snapshot` — added synthetic `chaos/interaction/values.h` alias and updated session/reader to Interaction names.
  - `[low]` `[patch]` Blind hunter: reader hardcodes `-I` roots instead of asserting policy/target roots — `_facade_include_roots` now derives and asserts the allowlist approved exports; reader is also built through CMake target usage requirements.
  - `[medium]` `[patch]` Blind hunter: `-MM` check does not assert exact closure or an unapproved alias negative — exact seven-header closure asserted and operation-name negative reader added.
  - `[low]` `[patch]` Blind hunter: only `simulation.h` covered among Simulation operation headers — added negative readers for `geometry.h`, `roles.h`, `snapshot.h`, `schedule.h`, `startup.h` and `chaos::interaction::Simulation`; shares the negative-fixture fix with the repo-rules finding.
  - `[false]` `[reject]` Blind hunter: negative reader substring check is brittle and does not prove intended rejection — refuted: the positive linked reader compiles the same façade, and each negative asserts the specific missing symbol/header token in compiler output, so an unrelated prerequisite failure cannot satisfy the expected token.
  - `[low]` `[patch]` Blind hunter: no fixture proves the provider-without-value-roots exemption — added `mut_public_closure_provider_without_value_root` as an `expect_pass` fixture; shares the fix with the verification-gap finding.
  - `[false]` `[reject]` Blind hunter: rule would reject a future provider having both value roots and public façade headers — refuted: `value_header_roots` defines that provider's approved value surface; a future provider needing public facade re-export would change policy deliberately and is not a defect in this rule.
  - `[low]` `[patch]` Blind hunter: public headers missing from `add_library` sources — listed `values.h`, `input.h` and `session.h` in the `chaos-interaction` target.
  - `[false]` `[reject]` Blind hunter: relative internal test includes and redundant public input include in `camera-test.cpp` — refuted: repository test fixtures already use relative includes (`../simulation/fixtures.h`), same-module internal relative includes are allowed by the guard, and the explicit public include documents which values the test expects from the façade.
  - `[low]` `[patch]` Blind hunter: inventory says `space-view-test` references `PointerEffects` — removed `PointerEffects` from that description; neither the source nor the named exception lists it.
  - `[low]` `[patch]` Blind hunter: façade ownership docs stale/incomplete — updated `input.h` value ownership, private policy status, plural façade headers and fixture counts in `AGENTS.md`, `TESTING.md`, `bmad-maintenance.md` and `inventory.md`.
  - `[low]` `[patch]` Blind hunter: scope `approved_by` wording embeds handoff and lacks date — set to `Interaction module owner (2026-12-29)`; handoff stays in notes/result.
  - `[low]` `[patch]` Blind hunter: short P2 revision hash — replaced `9f6fbff` with full `9f6fbfff09079c5098d65160fc63a9b71cf303da`.
  - `[low]` `[patch]` Blind hunter: reader omits part of the public `session.h` surface — linked reader now covers effects, results, outcomes, token kinds/comparisons, timer action, all input factories, `open`, `view`, `dispatch`, `wake` and `painted`.
  - `[low]` `[patch]` Verification-gap: no positive fixture covers provider without value roots — added the `expect_pass` mutation; grouped with the blind-hunter fixture finding.
  - `[medium]` `[patch]` Intent-alignment: reader uses hardcoded `-I` roots rather than declared target usage requirements/link — reader is now built and linked as a staged CMake consumer of `chaos-interaction`, with manual roots derived from approved exports.
  - `[medium]` `[patch]` Intent-alignment: reader never calls `Session::open`/`view` or proves link/static private simulation propagation — linked reader opens Drop/Slowdown/read-error/invalid sessions, reads startup results and `FrameView`, and runs the full dispatch/wake/painted path.
  - `[medium]` `[patch]` Intent-alignment: retained-copy independence tested only in-tree, not in isolated reader — linked reader also mutates retained/edited `FrameView` copies and asserts live and other-copy independence; three reader findings form one medium change group.
  - `[false]` `[reject]` Intent-alignment: negative fixtures use synthetic roots rather than production GUI target — refuted: production GUI wiring is explicitly deferred to G1/G2, and the story asks for negative consumer fixtures against public façade usage requirements; guard policy enforces production graph/exceptions.
  - `[false]` `[reject]` Intent-alignment: aliases leave Simulation names/type identity visible in closure — refuted: AD-19 mandates a single value definition via re-exported aliases to avoid conversion drift; “without requiring” does not forbid underlying identity and the value closure contains no operations.
  - `[low]` `[patch]` Intent-alignment: handoff cites multiple revisions without one tied receipt — final receipt now states the revision ladder and the final reviewed implementation candidate; grouped with the blind-hunter receipt updates.
  - `[medium]` `[patch]` Repo-rules: legacy-root negative reader includes nonexistent `interaction/session.h`, so it cannot detect broad `src` re-export — changed to existing `interaction/internal/camera.h` under `src` with matching expected token; grouped with the blind-hunter negative-fixture coverage fix.

### 2026-12-29 — Follow-up review pass
- verdicts: 16 findings — high 0, medium 0, low 14, false 2, maybe-false 0
- findings:
  - `[low]` `[patch]` Blind hunter: internal-header negative readers include nonexistent `chaos/interaction/internal/*` paths and would keep passing if `src/interaction` became reachable — changed includes to real private-root `internal/camera.h` and `internal/input.h` paths with matching expected tokens.
  - `[low]` `[patch]` Blind hunter: façade re-export surface is not proven exact — added a `values.h` alias-set assertion in `test_current_legal_reader` requiring exactly the 13 approved `using chaos::simulation::...` aliases; operation headers stay covered by exact closure and negative readers.
  - `[low]` `[patch]` Blind hunter: omitting `value_header_roots` would silently disable provider operation-header rejection — made `value_header_roots` a required allowlist module field in `guard.py` (explicit empty list still grants the façade exemption), added `mut_missing_module_value_root_decl` rejection fixture, and documented the requirement in `inventory.md`, `TESTING.md` and `bmad-maintenance.md`.
  - `[false]` `[reject]` Blind hunter: `-MM` closure check uses allowlist-derived roots rather than staged CMake target usage requirements — refuted: `_facade_include_roots` asserts the approved exports equal the two roots, guard rejects any extra PUBLIC/INTERFACE include root as `unapproved-include-root`, and the staged linked CMake consumer builds and runs with the actual target usage requirements, so a mismatch cannot pass the gate.
  - `[low]` `[reject]` Blind hunter: negative policy readers are only compiled with manual roots, not as CMake consumers — rejected: exported roots are pinned by allowlist/guard and the positive linked CMake consumer exercises the target; wrapping each negative compile in a CMake project adds complexity without a reachable policy leak.
  - `[false]` `[reject]` Blind hunter: negative reader substring assertions can match unrelated diagnostics — carried: prior pass refuted this because the positive linked reader compiles the same façade and each negative asserts the specific missing symbol/header token; code still matches that row.
  - `[low]` `[patch]` Blind hunter: linked reader prints no failure message and test assertion omits return code — wrapped linked reader main to print its failing check code to stderr and added `run_proc.returncode` to the staged-reader assertion message.
  - `[low]` `[patch]` Blind hunter: reader `sameSnapshot` compares only `waves[0]` — replaced with a full loop over every wave and field; grouped with the edge-case finding below.
  - `[low]` `[patch]` Blind hunter: `session-test` retained-copy mutations omit waves/shells and never recheck `edited` — extended `checkRetainedViewCopyIndependence` with retained snapshot-wave and shell-role mutations plus post-mutation `edited` frame/waves/shells/zoom assertions.
  - `[low]` `[defer]` Blind hunter: architecture spine and migration plan still describe removed paths and broad `src/` exports — deferred in plan frontmatter: frozen context documents outside the trusted P3 scope whose stale export/path claims predate P3.
  - `[low]` `[reject]` Blind hunter: static legal fixture no longer models the P3 input.h/internal layout — rejected: synthetic guard fixture intentionally stays minimal and still proves the legal alias/include shape; the live staged CMake reader models the full P3 façade and internal layout, so reshaping the fixture fixes no defect.
  - `[low]` `[patch]` Blind hunter: reader tests load fixtures through module-global `FIXTURES` regardless of `--root` — changed current reader, negative-reader and data-only reader tests to resolve fixtures under `repo/tests/architecture/fixtures`.
  - `[low]` `[patch]` Blind hunter: `TESTING.md` and `bmad-maintenance.md` omit the provider-without-value-roots exemption fixture/policy — documented the required explicit `value_header_roots` field, empty-list exemption and positive fixture in `TESTING.md`, `bmad-maintenance.md` and `inventory.md`.
  - `[low]` `[patch]` Edge-case hunter: `sameView` misses multi-wave differences after wave 0 — same root cause as the blind-hunter `sameSnapshot` finding; full-wave loop now compares every wave.
  - `[low]` `[patch]` Edge-case hunter: `-MM` dependency list split on whitespace breaks for paths containing spaces — switched dependency parsing to `shlex.split` so escaped-space paths parse correctly.
  - `[low]` `[patch]` Edge-case hunter: dependency resolving outside the repository raises uncaught `ValueError`, masking the closure assertion — wrapped `relative_to` in try/except and raise an explicit assertion naming the outside-repository dependency.

## Design Notes

- Façade split: `values.h` re-exports exactly `Frame`, `WaveGeometry`, `SourceRole`, `ShellRole`, `RunPhase`, `SourcePhase`, `Snapshot`, `Classification`, `FrameHandling`, `SimulationConfig`, `DisplaySettings`, `StartupSettings` and `StartupDiagnostic` as `chaos::interaction` aliases (plus `framesPerSecond`/`finalFrame`); `input.h` owns `Quaternion`, `WheelInput`, pointer values; `session.h` owns `Session`, `FrameView`, outcomes, inputs, tokens and effects.
- Hidden policy: `Camera`, `PointerEffects` and `InputEngine` move to `src/interaction/internal/`; production GUI code reaches only `Session` and plain input/observation values. `FrameView` copies remain owned values because the snapshot/classification are copied out of `Session::Impl`.
- Guard rule: a public header closure may reach another module's headers only through that provider's `value_header_roots` when the provider declares a value root. The live reader compiles and runs with only the two exported roots and inspects its `-MM` closure; negative reader fixtures prove policy/internal paths and namespaces are unreachable.
- Implemented layout: public headers use only `chaos::interaction` names; `values.h` includes the four approved Simulation value headers; internal `camera.h`/`input.h` include the public input values and are visible only to module tests and the named `space-view-test` exception. `session-test`'s retained-copy test mutates snapshot content, waves, roles, orientation, zoom and display fields on both a retained copy and a second edited copy without changing `Session::view()`.

## Verification

**Commands:**
- `python3 tests/architecture/test_guards.py --root .` -- expected: all fixtures pass, including live reader closure/run and negative policy readers.
- `cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-core --parallel 3 && ctest --test-dir build/chaos-core --output-on-failure --no-tests=error` -- expected: 10/10 pure suites pass.
- `./src/compile.sh && cmake --build build/space-view --parallel 3` -- expected: desktop targets build.
- `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` -- expected: 12/12 suites pass both DPRs, no skips.
- `git diff --exit-code 24108d7c43741ecc5ae050c506656b40e40b8ae8 -- src/config.toml src/emission.h src/emission.cpp src/main.cpp src/space-view.cpp src/run-controls.h` -- expected: clean.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/3-1-publish-the-isolated-session-facade.json` -- expected: `LOCAL VERIFICATION PASSED` after commit.
- `tests/architecture/run-integration-check.sh tests/architecture/scopes/3-1-publish-the-isolated-session-facade.json` -- expected: `INTEGRATION CHECK PASSED` on clean candidate.

### Verification performed (pre-commit working tree, 2026-12-29)

- Initial implementation at `20ae14cc65503917e02ebfb2deca18aa9762c463` (recorded in `4e20849921e9f99ac78245303ef58f58f5d56a63`): `test_guards.py` 111/111; Qt-free core gate 10/10 (43.83 s); desktop build and CTest 12/12 (498.61 s, both DPRs, no skips); focused `cameraEngineParity` 3 passed; protected-file diff clean.
- Guard refinement at `47c82633c79917d68621f73764742721ab32e8d4`: `test_guards.py` 111/111; Qt-free core gate 10/10 (43.54 s); desktop build and CTest 12/12 (498.13 s, both DPRs, no skips); `run-local-verification.sh` and `run-integration-check.sh` passed at clean `47c8263` with isolation rows `simulation-qt-free` (6 suites), `interaction-qt-free` (3 suites) and `gui-without-tools` (2 suites); planned rows skipped.
- Review-patched code at `6763157ed66c93d52fe6e0965fc9462b84f264b5`:
  - `python3 tests/architecture/test_guards.py --root .` -- 112/112 fixtures passed, including the staged CMake linked façade reader build/run with exact seven-header `-MM` closure, the provider-without-value-roots positive fixture and all negative policy readers.
  - Qt-free core gate (`cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-core --parallel 3 && ctest --test-dir build/chaos-core --output-on-failure --no-tests=error`) -- 10/10 suites passed in 48.61 s.
  - Desktop gate (`./src/compile.sh && cmake --build build/space-view --parallel 3 && CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure`) -- all targets built; 12/12 suites passed in 504.74 s (both `space-view` and `space-view-dpr2`, no skips).
  - `git diff --exit-code 24108d7c43741ecc5ae050c506656b40e40b8ae8 -- src/config.toml src/emission.h src/emission.cpp src/main.cpp src/space-view.cpp src/run-controls.h` -- clean.

### Post-commit verification (historical)

- At `20ae14cc65503917e02ebfb2deca18aa9762c463`: `run-local-verification.sh` passed (111/111) and `run-integration-check.sh` passed at clean candidate with isolation rows `simulation-qt-free` (6 suites), `interaction-qt-free` (3 suites), `gui-without-tools` (2 suites); planned rows skipped.
- At `47c82633c79917d68621f73764742721ab32e8d4`: both verification scripts passed on the refined guard with the same isolation rows (after `test_guards` reached 111/111).
- At clean record candidate `e5c298325548d19982ed3983faadb77f0c21cd06` (code identical to `6763157` plus plan/inventory receipts): `tests/architecture/run-local-verification.sh tests/architecture/scopes/3-1-publish-the-isolated-session-facade.json` passed (`LOCAL VERIFICATION PASSED`, 112/112 fixtures, trusted P3 scope); `tests/architecture/run-integration-check.sh tests/architecture/scopes/3-1-publish-the-isolated-session-facade.json` passed (`INTEGRATION CHECK PASSED` at clean candidate `e5c2983`: local verification and isolation matrix rows `simulation-qt-free` 6 suites, `interaction-qt-free` 3 suites, `gui-without-tools` 2 suites; planned `tools-qt-free` and `source-interaction-qt-free` rows skipped).

### Follow-up review verification (2026-12-29)

- Pre-commit working tree with follow-up patches: `python3 tests/architecture/test_guards.py --root .` passed 113/113 fixtures; Qt-free core gate passed 10/10 suites in 51.51 s; desktop build succeeded and `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` passed 12/12 suites in 508.03 s (both DPRs, no skips); protected-file diff against `24108d7c43741ecc5ae050c506656b40e40b8ae8` was clean.
- At clean follow-up candidate `8f5b9dc68fca9abb61664e6e164e6b230af167bf`: `tests/architecture/run-local-verification.sh tests/architecture/scopes/3-1-publish-the-isolated-session-facade.json` passed (`LOCAL VERIFICATION PASSED`, 113/113 fixtures, trusted P3 scope); `tests/architecture/run-integration-check.sh tests/architecture/scopes/3-1-publish-the-isolated-session-facade.json` passed (`INTEGRATION CHECK PASSED` at candidate `8f5b9dc68fca9abb61664e6e164e6b230af167bf`: isolation rows `simulation-qt-free` 6 suites, `interaction-qt-free` 3 suites, `gui-without-tools` 2 suites; planned `tools-qt-free` and `source-interaction-qt-free` rows skipped).

## Auto Run Result

Status: built

Summary of implemented change: P3 publishes the isolated Interaction façade under `src/interaction/include/chaos/interaction/{values.h,input.h,session.h}`, re-exports exactly the 13 approved P2 value types under `chaos::interaction` names plus `framesPerSecond`/`finalFrame`, keeps `Camera`, `PointerEffects`, `InputEngine` and implementations private under `src/interaction/internal/`, replaces the broad `src` export with the façade and approved Simulation value roots, hardens the guard and live linked reader/negative fixtures, and records the P2-linked P3 receipt for P4. The follow-up review pass corrects internal-header negative-reader paths, asserts the exact 13-alias façade surface, requires explicit `value_header_roots` declarations, hardens `-MM` closure parsing and failure diagnostics, completes full-wave snapshot and retained-copy rechecks, and documents the explicit provider exemption.

Files changed:
- `src/interaction/` — public façade headers, private policy/implementation layout and CMake exports/sources.
- `tests/interaction/` and `src/space-view-test.cpp` — Interaction value-name/include updates, retained-copy test and named GUI test-only include update.
- `tests/architecture/` — guard re-export and schema rules, allowlist cleanup, linked reader/closure/negative fixtures, provider-without-value-roots fixture, inventory, P3 trust scope and receipts.
- `TESTING.md`, `AGENTS.md`, `bmad-maintenance.md` — façade, root, ownership and verification documentation.
- `story-publish-the-isolated-session-facade-result.md` — plan, implementation notes, review triage, verification and P3 handoff receipt.

Review findings breakdown: follow-up thorough pass 16 findings — high 0, medium 0, low 14, false 2, maybe-false 0; patched 11 low findings across 10 entries (`internal/*` negative-reader paths, exact 13-alias façade assertion, required `value_header_roots` schema plus rejection fixture, linked-reader failure diagnostics, full-wave snapshot comparison, retained-copy wave/shell rechecks, repo-relative fixture lookup, provider-exemption documentation, `shlex` dependency parsing, outside-repository dependency assertion); deferred 1 low (stale frozen architecture spine/migration plan context documents); rejected 2 low (manual-root negative readers because guard pins approved exports and the positive CMake consumer exercises target usage requirements, and minimal static fixture shape because the live staged reader models the full P3 façade); rejected 2 false as refuted (`-MM` allowlist-derived roots vs target usage requirements because guard and staged consumer detect any mismatch; negative-reader substring checks because the prior-pass refutation stands). Prior first thorough pass: 26 findings — high 0, medium 5, low 15, false 6; 20 findings patched across 11 entries (5 medium in 2 entries, 15 low across 9 entries), 0 deferred, 6 rejected as refuted (Never wording/intent-contract collision, negative-reader substring brittleness, future provider dual value-root/facade rule, relative internal includes/redundant include, production GUI target absent during G1/G2, strict namespace hiding vs AD-19 aliases).

Follow-up review recommendation: false — no high finding was patched in this follow-up pass; the earlier medium patch groups remain covered by the full clean gate, and this pass's patches are low-severity fixture/guard/documentation hardening.

Verification performed: pre-commit follow-up tree passed `python3 tests/architecture/test_guards.py --root .` 113/113 fixtures, Qt-free core gate 10/10 (51.51 s), desktop build and CTest 12/12 (508.03 s, both DPRs, no skips), and protected-file diff clean; clean candidate `8f5b9dc68fca9abb61664e6e164e6b230af167bf` passed `run-local-verification.sh` (`LOCAL VERIFICATION PASSED`, 113/113 fixtures, trusted P3 scope) and `run-integration-check.sh` (`INTEGRATION CHECK PASSED`; isolation rows `simulation-qt-free` 6 suites, `interaction-qt-free` 3 suites, `gui-without-tools` 2 suites; planned rows skipped).

Residual risks: production GUI wiring remains intentionally deferred to G1/G2 with `EmissionClock`/`SpaceView` as live owner; the frozen architecture spine/migration plan stale baseline documentation is recorded as deferred; no high-severity review findings remain unverified.

