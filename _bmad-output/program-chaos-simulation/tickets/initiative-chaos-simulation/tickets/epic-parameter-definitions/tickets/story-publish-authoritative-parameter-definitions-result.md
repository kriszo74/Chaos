---
title: 'Publish authoritative parameter definitions'
type: feature
ticket: '1'
created: '2026-12-29'
status: done
baseline_revision: '95d73b12e023aafe3520e03ee21d4753401d03c7'
route: full
route_source: auto
risk: medium
review: quick
review_source: pinned
lenses_ran: [quick]
review_loop_iteration: 0
followup_review_recommended: true
context:
  - _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md
  - _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md
  - TESTING.md
  - tests/simulation/TESTING.md
  - tests/architecture/inventory.md
warnings: [oversized]
deferred: []
model: 'GPT-6.1 Terra (openai/gpt-6.1-terra)'
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, INV-2, INV-3, INV-4

**Problem:** Simulation exposes validation and startup decoding, but no queryable authoritative parameter metadata. Tools cannot build the T3 catalogue without duplicating domains, defaults and fallbacks.

**Approach:** Add a pure, Qt-free `chaos::simulation::parameterDefinitions()` operational API returning typed definitions for AV, resolution, alternation and fixed durations, pacing and complementary observation, with stable keys, catalogue version, units, domains, scopes, shipped values and fallbacks. Prove agreement with independent startup/validation/command examples; keep existing parser and validation as the single policy.

## Boundaries & Constraints

**Always:** Preserve INV-2–4 geometry and held endpoint behavior; definitions are Simulation-owned read-only metadata; query performs no I/O; domains and fallbacks agree with existing startup and validation outcomes; resolution `1` is the startup/creation fallback but is not a runtime edit; Tools owns labels and search; keep `src/config.toml` and runtime behavior unchanged.

**Never:** Do not add a second validator/parser, change startup settings or GUI exposure, expose definitions through Interaction values, include `preview_count`/palette/camera state in the preset catalogue, edit ticket files or mark the ticket done.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-01, REQ-02, REQ-03 | Enumeration | Typed public consumer calls `parameterDefinitions()` | Seven definitions in stable order with keys `av`, `resolution`, `alternating_existence`, `visible_phase_duration`, `imperceptible_phase_duration`, `frame_handling`, `complementary_display`; complete metadata and values | No error expected |
| REQ-03, REQ-04 | Resolution | Domain/fallback compared with startup, `validate` and `SetResolution` | Shipped `2`, domain `{2,5,10}`, fallback `1`; creation accepts `1`; runtime `SetResolution(1)` rejects | Rejected values stay outside domain |
| REQ-02, REQ-03, REQ-04 | AV | Finite nonnegative examples `0`, `0.53`, `7.25` vs negative/NaN/infinity | Real nonnegative-finite domain, shipped/fallback `0`; valid accepted, invalid rejected | Invalid AV rejection matches validation |
| REQ-02, REQ-03, REQ-04 | Alternation and durations | `alternating_existence=true` with durations `1`/`1` vs duration `0` | Boolean domain, alternating shipped `true` fallback `false`; each duration shipped/fallback `1`, domain exactly `{1}`; invalid duration disables alternation | Decoder diagnoses invalid duration |
| REQ-02, REQ-03, REQ-04 | Pacing and observation | `drop`/`slowdown` vs unknown handling; complementary `true`/`false` vs invalid boolean | Choice domain for handling, shipped/fallback `drop`; boolean complementary, shipped/fallback `false` | Unknown/invalid settings fall back independently |
| REQ-05 | No I/O query | Qt-free isolated process calls the query | Definitions returned with no file/network I/O attempt; object dependencies contain no I/O calls | Any I/O attempt or dependency fails the check |
| REQ-06 | Handoff | Accepted candidate and verification commands | Result records full revision, commands and evidence for T3; T1/T2/GUI unchanged | Missing receipt keeps T3 gate closed |
| INV-2, INV-3, INV-4 | Existing S4 matrix | Reference run and independent fixtures | Source motion, radii and Held/600 remain unchanged | Any changed S4 result blocks completion |

</intent-contract>

## Code Map

- `src/simulation/include/chaos/simulation/parameters.h` -- new operational public header: catalogue version, `ParameterType`, `ParameterScope`, typed value/domain variants and `ParameterDefinition`; declares `parameterDefinitions()`.
- `src/simulation/internal/parameters.cpp` -- new pure implementation returning the seven metadata records; no parsing, validation or I/O.
- `src/simulation/CMakeLists.txt` -- add `internal/parameters.cpp` to `chaos-simulation`.
- `src/simulation/internal/startup.cpp`, `src/simulation/internal/simulation.cpp` -- read-only existing authorities for startup fallbacks, `validate` and `SetResolution`; do not modify behavior.
- `tests/simulation/state-test.cpp` -- typed consumer and validation/command domain comparison for all definitions, AV and resolution fallback/edit behavior.
- `tests/simulation/startup-test.cpp` -- independent startup contract comparison for shipped/fallback values, durations, pacing and complementary booleans.
- `tests/simulation/TESTING.md` -- record D1 coverage in existing state/startup suites and commands; no new suite.
- `tests/architecture/scopes/14-1-publish-authoritative-parameter-definitions.json` -- trusted task scope for Simulation source/tests/guide/result.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-parameter-definitions/tickets/story-publish-authoritative-parameter-definitions-result.md` -- plan, evidence and T3 handoff; parent workflow only.

## Tasks & Acceptance

**Execution:**
- [x] `src/simulation/include/chaos/simulation/parameters.h` -- define typed definitions API with stable key/type/unit/domain/scope/catalogue-version/shipped/fallback fields and catalogue version `1`; include no Qt, I/O or validation helpers -- REQ-01/REQ-02/REQ-05.
- [x] `src/simulation/internal/parameters.cpp` -- return the seven authoritative records with domains/values matching the contract -- REQ-02/REQ-03/REQ-04.
- [x] `src/simulation/CMakeLists.txt` -- compile `internal/parameters.cpp` into `chaos-simulation` -- REQ-01.
- [x] `tests/simulation/state-test.cpp` and `tests/simulation/startup-test.cpp` -- add typed public-consumer checks comparing metadata with independent validation/command/decoder examples, including resolution fallback `1`, AV finite nonnegative, fixed durations, pacing and complementary booleans -- REQ-01..REQ-05.
- [x] `tests/simulation/TESTING.md` -- document the D1 checks in existing suites and their direct/focused commands -- REQ-06.
- [x] `tests/architecture/scopes/14-1-publish-authoritative-parameter-definitions.json` -- create trusted scope for the allowed Simulation paths, guide, scope record and result -- REQ-06.
- [x] Result file -- parent records implementation, full revision, verification/handoff evidence and review triage -- REQ-06.

**Acceptance Criteria:**
- REQ-01: WHEN an approved Qt-free consumer calls `parameterDefinitions()`, the API shall return the complete ordered definition sequence without I/O.
- REQ-02: WHEN each definition is inspected, it shall provide a unique stable key, type, unit, structured domain, scope and catalogue version.
- REQ-03: WHEN shipped and fallback defaults are inspected, each definition shall identify its shipped value and applicable fallback.
- REQ-04: WHEN definitions are compared with independent decoder, validation and command examples, their domains and fallbacks shall agree without adding a second policy.
- REQ-05: WHEN the query runs in an isolated Qt-free process, no file or network I/O shall occur and its dependencies shall contain no I/O calls.
- REQ-06: WHEN the accepted candidate is recorded, the result shall contain the full revision, commands, results and T3 handoff receipt.
- INV-2, INV-3, INV-4: WHEN the existing S4 reference matrix runs, source motion, shell geometry and Held/600 behavior shall remain unchanged.

## Implementation Notes

### Implementation (2026-12-29, candidate revision `df178c2c540f50991ea61b67f77d28f5795beffb`)

- Added `src/simulation/include/chaos/simulation/parameters.h` and `src/simulation/internal/parameters.cpp` with catalogue version `"1"` and seven ordered typed definitions (`av`, `resolution`, `alternating_existence`, `visible_phase_duration`, `imperceptible_phase_duration`, `frame_handling`, `complementary_display`).
- Extended `tests/simulation/state-test.cpp` and `tests/simulation/startup-test.cpp` as typed public consumers comparing metadata with independent validation/command/startup examples; documented D1 coverage in `tests/simulation/TESTING.md`.
- Added `tests/simulation/verify-parameter-definitions-io.sh` for reproducible Qt-free isolated query/no-I/O verification using `nm -u` and marker-bounded `strace`.
- Recorded trusted scope `tests/architecture/scopes/14-1-publish-authoritative-parameter-definitions.json`; shared API Integration decision remains pending operator confirmation and is not claimed as approved.
- Review patches corrected the resolution comment/plan wording, added the reproducible I/O script, and marked the pending Integration decision honestly; no ticket/plan file was edited by the implementation subagent.

## Plan Change Log

## Review Triage Log

### 2026-12-29 — Review pass
- verdicts: 3 findings — high 0, medium 2, low 1, false 0, maybe-false 0
- findings:
  - `[low]` `[patch]` (quick) `parameters.h` claimed explicit resolution `1` was accepted by startup decoding, while `parseStartup` rejects it with `invalid-value` and uses `1` only as fallback — corrected the header comment and plan design note; creation validation accepts `1` and runtime edit rejects it.
  - `[medium]` `[patch]` (quick) REQ-05 had no reproducible isolated-process I/O instrumentation in the diff — added `tests/simulation/verify-parameter-definitions-io.sh`, documented its command in the Simulation guide, and verified both symbol and marker-bounded query-time checks pass.
  - `[medium]` `[patch]` (quick) shared public API change lacked the required Integration decision — scope now records the pending Integration decision without fabricating approval, and result/operator_actions record the owed operator decision under `awaiting-operator`.

## Design Notes

- Typed values use `std::variant<double, int, bool, std::string>` and domains use typed alternatives: finite real set (`1`), nonnegative finite real (AV), finite integer set (`2,5,10`), boolean, and finite string set (`drop`, `slowdown`). Each definition's declared type matches its domain alternative.
- `preview_count` is GUI-owned display configuration and excluded from the preset catalogue; palette, camera and run state are also excluded. Labels/search remain Tools-owned.
- Catalogue version is `"1"`. Keys use `av` plus the exact startup keys; order is deterministic and documented. Units: dimensionless for AV/booleans, `spheres per simulation time unit` for resolution, `simulation time units` for durations, `mode` for pacing.
- Resolution domain is the offered/editable set `{2,5,10}`; startup decoding rejects explicit `1` and falls back to `1`, creation validation accepts `1`, and runtime `SetResolution(1)` rejects it. Duration invalid fallback disables alternation through the existing decoder; definition fallback remains `1` while the alternation flag falls back to `false`.
- Definitions are metadata only; existing `parseStartup` and `validate` remain the sole decoding/validation policy.

## Verification

**Commands:**
- `./src/compile.sh && cmake --build build/space-view --parallel 3` -- expected: desktop configure/build succeeds including `chaos-simulation` and tests.
- `./build/space-view/state-test && ./build/space-view/startup-test` -- expected: both focused suites pass with D1 checks.
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` -- expected: all ten Qt-free suites pass.
- `cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-core --parallel 3 && ctest --test-dir build/chaos-core --output-on-failure --no-tests=error` -- expected: Qt-free core gate passes all required suites.
- `python3 tests/architecture/test_guards.py --root .` and `tests/architecture/run-local-verification.sh tests/architecture/scopes/14-1-publish-authoritative-parameter-definitions.json` -- expected: guards, fixtures and trusted scope pass on committed candidate.
- `./tests/simulation/verify-parameter-definitions-io.sh build/chaos-core` -- expected: `nm -u` finds no I/O symbols and marker-bounded `strace` finds no query-time file/network I/O attempt.
- `ctest --test-dir build/space-view --output-on-failure` -- expected: final 12-suite desktop gate passes with no skips (run sequentially once on final code state).

## Auto Run Result

Status: awaiting-operator

Summary: Implemented Simulation-owned authoritative parameter definitions (`parameterDefinitions()`) with typed domains, stable keys, catalogue version, units, scopes, shipped values and fallbacks for the seven preset-eligible parameters, plus independent validation/startup contract tests and a reproducible isolated no-I/O check. The code and scope are committed at `df178c2c540f50991ea61b67f77d28f5795beffb`; the human operator confirmed the Integration decision for the shared public API on 2026-12-29, and ticket status remains orchestrator-owned.

Files changed:
- `src/simulation/include/chaos/simulation/parameters.h` — typed public parameter definition API and catalogue version `1`.
- `src/simulation/internal/parameters.cpp` — pure metadata records for the seven definitions; no parsing, validation or I/O.
- `src/simulation/CMakeLists.txt` — compiles `internal/parameters.cpp` into `chaos-simulation`.
- `tests/simulation/state-test.cpp`, `tests/simulation/startup-test.cpp` — typed consumer, validation/command and startup-agreement checks.
- `tests/simulation/verify-parameter-definitions-io.sh` — isolated Qt-free query/no-I/O verification script.
- `tests/simulation/TESTING.md` — D1 coverage, focused commands and I/O check documentation.
- `tests/architecture/scopes/14-1-publish-authoritative-parameter-definitions.json` — trusted scope with pending Integration decision recorded.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-parameter-definitions/tickets/story-publish-authoritative-parameter-definitions-result.md` — plan, triage, verification and T3 handoff record.

Handoff receipt for T3: candidate revision `df178c2c540f50991ea61b67f77d28f5795beffb` publishes catalogue version `1` with keys `av`, `resolution`, `alternating_existence`, `visible_phase_duration`, `imperceptible_phase_duration`, `frame_handling`, `complementary_display`; verification evidence is recorded below. T1, T2 and GUI were not changed. The human operator confirmed the Integration decision on 2026-12-29; ticket acceptance and status remain orchestrator-owned.

Review findings breakdown: 3 findings — high 0, medium 2, low 1, false 0, maybe-false 0; 3 patched (1 low, 2 medium), 0 deferred, 0 rejected. Follow-up review recommendation: true — remaining unverified risk is the I/O script's environment dependency on `nm` and `strace`.

Verification performed on code commit `df178c2c540f50991ea61b67f77d28f5795beffb`:
- `./src/compile.sh && cmake --build build/space-view --parallel 3` — succeeded.
- `./build/space-view/state-test && ./build/space-view/startup-test` — both passed.
- `./tests/simulation/verify-parameter-definitions-io.sh build/chaos-core` — both checks passed (`nm -u` no I/O symbols; no query-time file/network I/O attempts).
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` — 10/10 passed (65.59 s; guards 64.77 s).
- Qt-free core gate (`build/chaos-core`, `CHAOS_BUILD_GUI=OFF`, `Qt6` discovery disabled) — 10/10 passed (62.85 s).
- `python3 tests/architecture/test_guards.py --root .` — 125/125 passed.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/14-1-publish-authoritative-parameter-definitions.json` — `LOCAL VERIFICATION PASSED` on committed scope.
- `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` — 12/12 passed (512.19 s, both DPRs, no skips).
- Matrix coverage: enumeration/AV/resolution/alternation-durations/pacing-observation by `state-test` and `startup-test`; no-I/O by `verify-parameter-definitions-io.sh`; INV-2–4 by existing geometry/state/snapshot suites in core/desktop gates; T3 handoff recorded above.

Residual risks: the isolated I/O check requires `nm` and `strace` on the running host. The human operator confirmed the Integration decision for the new shared public API on 2026-12-29; ticket status remains orchestrator-owned.

## Operator Confirmation

Confirmed 2026-12-29 by the human operator in session: the Integration decision approving the shared Simulation public API addition (`chaos/simulation/parameters.h` and `parameterDefinitions()`) for candidate revision `df178c2c540f50991ea61b67f77d28f5795beffb` was granted; no revision was requested.

## Operator Confirmation

Confirmed 2026-12-29: the external actions this story owed were carried out.

- Record the Integration decision approving the shared Simulation public API addition (`chaos/simulation/parameters.h` and `parameterDefinitions()`), or return candidate revision df178c2c540f50991ea61b67f77d28f5795beffb for revision.

_Appended by the bmad-loop orchestrator (`bmad-loop confirm`, #335): a human confirmed these external actions out of band, and the story was advanced from `awaiting-operator` to `done`._

## Retrospective Follow-up Verification

- Tested state: `feature/simulation` at `1ec56e2` with the uncommitted
  CTest registration and testing-documentation changes from this follow-up.
- The parameter-definition I/O check is registered as
  `chaos-simulation-parameter-definitions-io`.
- Qt-free core gate: 11/11 passed.
- Desktop gate: 13/13 passed, including both DPRs and the I/O check.
- Architecture guard fixtures: 125/125 passed.
- The tested follow-up changes have not yet been committed.
