---
title: "Keep Simulation helpers internal"
ticket: 2
status: built
interactive: true
review: medium
baseline_revision: "6f96fe4b8766f5c5bd65efc26c36d53c568eaaac"
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Keep Simulation helpers internal — result

## Approval and Compatibility Record

- **Approval (2027-01-01):** In the interactive session the human owner approved the implementation plan for the Simulation provider and the affected Interaction and Tools consumer owners: hide `simulationGeometry`, `sourceRole`, `shellRole` and `shellRoles`, retain the public `classify` declaration with an internal implementation, preserve behavior and independent tests, and add positive and negative consumer probes. The approval is recorded in trusted scope `tests/architecture/scopes/16-2-keep-simulation-helpers-internal.json`.
- **Compatibility:** `classify` keeps its signature and returns the unchanged value types. Interaction (`src/interaction/internal/session.cpp:439`) and Tools (`src/tools/internal/case.cpp:408`) continue to call `classify` without source changes. `chaos-simulation` keeps the same exported include roots. No durable format, GUI behavior or CMake target link changes.
- **Tests:** All Simulation suites, the three Interaction suites, the four Tools suites, the parameter-definitions I/O check and the architecture guard fixture suite cover the change. Positive and negative standalone consumer probes cover the new boundary.
- **Rollback:** The change is one mechanical revert: move `geometry.h` and `roles.h` back to `src/simulation/include/chaos/simulation/`, restore the inline `classify` body in `snapshot.h`, remove `src/simulation/internal/snapshot.cpp` from the library target, restore the Simulation test includes, and remove the direct-consumer probes and guard wiring.

## Implementation Notes

- Moved `src/simulation/include/chaos/simulation/geometry.h` to `src/simulation/internal/geometry.h` and `src/simulation/include/chaos/simulation/roles.h` to `src/simulation/internal/roles.h`. The public helper headers are gone; `src/simulation/internal/simulation.cpp`, `geometry.cpp`, `roles.cpp` and `roles.h` use the internal relative includes.
- Reduced `src/simulation/include/chaos/simulation/snapshot.h:11` to the public `classify` declaration over the approved values. The definition moved verbatim to `src/simulation/internal/snapshot.cpp:8`, and `src/simulation/CMakeLists.txt:8` registers the new translation unit.
- Updated only the include paths in `tests/simulation/geometry-test.cpp` and `tests/simulation/roles-test.cpp` to reach the private helper declarations. All geometry, role, snapshot, state and classification assertions remain independent and unchanged; `snapshot-test` and `state-test` continue through public `classify`.
- Added eight negative direct-consumer probes under `tests/architecture/fixtures/current/direct-consumer-negative/` covering `simulationGeometry`, `sourceRole`, `shellRole` and `shellRoles` through both `simulation.h` and the former direct headers. Added the positive `tests/architecture/fixtures/current/simulation_classify_consumer.cpp` that includes only `chaos/simulation/simulation.h`, builds as a staged CMake consumer linked to `chaos-simulation`, and checks source role plus ordered shell roles with complementary display off and on.
- Extended `tests/architecture/test_guards.py` (`test_current_direct_consumer_simulation_boundary`, line 2721) to compile the negative probes with the approved Simulation, Interaction and Tools include roots, verify the public helper headers are absent, and build and run the positive classify consumer. The existing facade negative policy readers remain.
- Updated the Simulation module guide (`tests/simulation/TESTING.md`) and the Integration-owned boundary inventory (`tests/architecture/inventory.md`) with the new private helper boundary and probe evidence. Root policy documents and shared fixtures were not modified.

## Verification & AC Proof

| ID | Implementation (file:line) | Executed Test / Command | Observed Result |
| --- | --- | --- | --- |
| REQ-05 (Geometry) | `src/simulation/internal/geometry.h:23`; no public `chaos/simulation/geometry.h`; `tests/architecture/fixtures/current/direct-consumer-negative/geometry-through-simulation-header.cpp` and `geometry-through-direct-header.cpp` | `python3 tests/architecture/test_guards.py --root .` | 136 passed, 0 failed; both negative probes fail with the helper/header unavailable while `simulation.h` remains usable for `classify`. |
| REQ-05 (Roles) | `src/simulation/internal/roles.h:15`, `:27`, `:33`; no public `chaos/simulation/roles.h`; six role probes in `direct-consumer-negative/` | `python3 tests/architecture/test_guards.py --root .` | 136 passed, 0 failed; `sourceRole`, `shellRole` and `shellRoles` fail through `simulation.h` and direct headers. |
| REQ-06 (Classification) | `src/simulation/include/chaos/simulation/snapshot.h:11`; `src/simulation/internal/snapshot.cpp:8`; callers `src/interaction/internal/session.cpp:439`, `src/tools/internal/case.cpp:408`; `tests/architecture/fixtures/current/simulation_classify_consumer.cpp` | `python3 tests/architecture/test_guards.py --root .`; `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` | Positive consumer compiles, links and returns Paired source with ordered `[Chosen, Hidden]` / `[Chosen, Paired]` shells; 16/16 Qt-free suites pass. |
| REQ-07 (Behavior) | `tests/simulation/geometry-test.cpp`, `roles-test.cpp`, `snapshot-test.cpp`, `state-test.cpp`; `src/interaction/internal/session.cpp`; `src/tools/internal/case.cpp` | `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure`; `tests/architecture/run-integration-check.sh tests/architecture/scopes/16-2-keep-simulation-helpers-internal.json ab0dd01` | 16/16 Qt-free suites pass; integration passes with 24 verified isolated suites across all five rows. Existing independent expectations were not weakened or removed. |
| REQ-12 (Regression) | Eight negative probes in `tests/architecture/fixtures/current/direct-consumer-negative/`; positive consumer in `tests/architecture/fixtures/current/simulation_classify_consumer.cpp`; `tests/architecture/test_guards.py:2681`, `:2721` | `python3 tests/architecture/test_guards.py --root .` | 136 passed, 0 failed; every hidden helper has a rejected consumer probe and the approved `classify` consumer succeeds. |
| INV-1 (View) | No view, projection or shadow logic changed | `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure`; integration matrix | Qt-free suites 16/16 pass; isolated `gui-without-tools` row (9 suites) passes; full desktop suite is orchestration-owned and not run in this dev session (`NOT VERIFIED` here). |
| INV-2 (Moving first point) | Geometry calculation moved unchanged to `src/simulation/internal/geometry.h/.cpp` | `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` | `chaos-simulation` and `chaos-interaction-*` suites pass; full desktop `NOT VERIFIED` here (orchestration-owned). |
| INV-3 (Distance as delay) | Snapshot and shell geometry paths unchanged | `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` | `chaos-simulation-snapshot`, `chaos-simulation-state`, `chaos-tools-*` suites pass; full desktop `NOT VERIFIED` here. |
| INV-4 (Fixed run length) | No run-phase or schedule logic changed | `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure`; integration matrix | `chaos-simulation-state`, `chaos-simulation-schedule` and `chaos-interaction-session` pass; 24 isolated suites verified; full desktop `NOT VERIFIED` here. |
| INV-5 (Viewer control) | No camera or input logic changed | `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure`; `chaos-interaction-*` suites | Interaction camera/input/session suites pass; isolated `interaction-qt-free` and `gui-without-tools` rows pass; full desktop `NOT VERIFIED` here. |

## Review

- **Executed level:** medium (scaled fresh two-pass review by one independent subagent; default host subagent on the session model was used because no named reviewer target was configured).
- **Verdict:** no defects found — 0 findings.
- **Coverage:** `src/simulation/CMakeLists.txt`, `src/simulation/include/chaos/simulation/snapshot.h`, `src/simulation/internal/{geometry.h,geometry.cpp,roles.h,roles.cpp,snapshot.cpp,simulation.cpp}`, approved value headers, Interaction and Tools callers, Simulation tests and guide, `tests/architecture/test_guards.py`, `guard.py`, `allowlist.json`, `inventory.md`, all direct-consumer probes, the trusted scope record, `AGENTS.md`, `REVIEW.md`, `TESTING.md` and the story ticket.
- **Rejected findings:** none.

## Verification

- `cmake --build build/space-view --parallel 3` — succeeded.
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` — 16/16 passed in 82.00 s.
- `ctest --test-dir build/chaos-core --output-on-failure --no-tests=error` — 16/16 passed in 81.18 s.
- `python3 tests/architecture/test_guards.py --root .` — 136 passed, 0 failed.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/16-2-keep-simulation-helpers-internal.json` — `LOCAL VERIFICATION PASSED` (guards, 136 fixtures, trusted scope check).
- `tests/architecture/run-integration-check.sh tests/architecture/scopes/16-2-keep-simulation-helpers-internal.json ab0dd01` — `INTEGRATION CHECK PASSED` at candidate `ab0dd015b04de085c5915fd2ca1adfb0d89d9305`: local verification passed and all five isolation rows reported product-only build clean with 24 verified suites (`simulation-qt-free` 7, `interaction-qt-free` 3, `tools-qt-free` 4, `source-interaction-qt-free` 1, `gui-without-tools` 9).
- Full desktop suite (`ctest --test-dir build/space-view --output-on-failure`) is orchestration-owned for this `bmad-loop` story and was not run separately by the dev session; the orchestrator verify log/journal owns that single run.

## Auto Run Result

Status: built

- Summary: Implemented story 16.2 under recorded Simulation provider and Interaction/Tools consumer owner approval. Moved the geometry and role helper declarations to the private Simulation internal boundary, kept `classify` public with an internal definition, preserved all independent tests, added eight negative direct-consumer probes and one linked positive classify consumer, and recorded the boundary in the inventory. Medium review found no defects; local, guard-fixture and integration checks passed at candidate `ab0dd015b04de085c5915fd2ca1adfb0d89d9305`.
- Files changed: see the code commit `ab0dd01` plus record-only `inventory.md` and this result file.
- Review findings breakdown: 0 findings — 0 patches, 0 deferred, 0 rejected.
- Verification performed: Qt-free selector 16/16, guard fixture suite 136/136, local verification passed, integration check passed with all five isolation rows (24 verified suites). Full desktop suite remains orchestration-owned and not run by this dev session.
- Residual risks: full desktop gate remains for orchestrator verification; no other known residual risks.
