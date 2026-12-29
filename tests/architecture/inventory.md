---
title: "Architecture guard policy and violation inventory"
owner: integration
status: active
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Architecture guard policy and violation inventory

The integration owner controls `tests/architecture/allowlist.json`. It is the
single version-controlled policy for module source paths, production and test
targets, direct production edges, approved exports, required test suites and
temporary exceptions. The checker reports `rule`, `target`, `source`,
`destination` and detail for every failure.

## Tracked invocations

- Local worktree: `tests/architecture/run-local-verification.sh <scope.json>`
  runs the live graph/header guards with exceptions, all checker fixtures, and
  the git scope comparison for the trusted task scope.
- Integration candidate:
  `tests/architecture/run-integration-check.sh <scope.json>` runs the local
  verification and the complete isolation matrix.
- Isolation matrix: `tests/architecture/run-isolation-matrix.sh` stages each
  module row with only its declared dependency closure, checks product-only
  builds with `BUILD_TESTING=OFF`, and runs its registered suites with testing
  on. Planned rows activate when T1/T2 tools and the L1 leaf land.
- CTest fixture suite: `chaos-architecture-guards` runs
  `tests/architecture/test_guards.py` in every Qt-free and desktop build.

## Policy schema and guard commands

`allowlist.json` requires `schema: 1`, `owner`, `modules`, `allowed_edges`,
`approved_exports`, `approved_private_include_roots`,
`approved_compile_definitions`, `approved_compile_features`,
`approved_compile_options`, `required_test_suites` and `exceptions`. Each
module declares `path`, `production_targets`, `test_targets`, `source_paths`,
`pure`, `planned`, and optional `public_header_roots`, `value_header_roots`,
`internal_paths` and `test_source_paths` lists of non-empty strings. Header
root globs need a non-empty literal path prefix. Target names and module source
ownership globs must be unique/non-overlapping across modules; approved export
keys must name declared targets. Exceptions carry `id`, `kind`, `owner`,
`approved_by`, `expires_on`, `removal_trigger`, `rule` and a `match` object
whose keys are limited to verification fields (`rule`, `target`, `source`,
`destination`, `path`, `provider`, `symbol`, `module`). `kind` is
`temporary-production-exception` or `test-only-exception`. Match values are
exact strings or lists of exact strings: no wildcards are accepted. Every rule
named by `rule` must appear in `match.rule`, and a `test-only-exception` must
also narrow the operation with at least one of `destination`, `symbol`,
`target` or `path`.

`guard.py` exposes `check` (graph and header guards with exceptions), `graph`
(graph/configure only), `headers` (header/include/closure/declaration only) and
`scope` (git task-scope check). Common options are `--root` and `--allowlist`;
`--today` sets the expiry check date (ISO `YYYY-MM-DD`, default today) and
`--no-compile` skips standalone public-header compilation. The scope command
requires `--scope <scope.json>`.

The scope record must be a tracked JSON file inside the repository containing
`base`, `allowed_paths`, `approved_by` and `ticket`. The checker loads the
trusted record from the first commit in HEAD history that added the scope path
(history cannot be rewritten by a later commit), compares it with the worktree
record and rejects base or ticket changes and widened `allowed_paths` as
`untrusted-scope-rewrite`. The P1 introduction commit remains the reviewed
bootstrap record.

## Current violation inventory (P1 baseline `69d0ffcef355d585fede8fb15e40b37c601aed2c`)

Every item below is a current violation or named test-only access with an
owner and a removal/review trigger. Production exceptions live in the allowlist
and are rejected when unapproved, expired or unused. P1 does not broaden
permissions and does not switch the live desktop writer.

### Existing production bridges

| Exception / item | Current violation | Owner | Assigned correction and removal trigger |
| --- | --- | --- | --- |
| `interaction-broad-src-export` | `chaos-interaction` exports `src/` as a PUBLIC include root, exposing all module headers; P2 adds the approved `src/simulation/values/include` value root, which is retained through P3. | Interaction | P3 removes the legacy broad `src` export and publishes `src/interaction/include` with approved value re-exports; expires 2027-06-30. |
| `gui-simulation-bridge-link` | `space-view` PUBLIC-links `chaos-simulation`. | GUI | G3 removes the direct Simulation link after G1/G2 route state/presentation through Interaction; expires 2027-06-30. |
| `gui-simulation-bridge-include-emission-h` | `src/emission.h` includes relocated Simulation geometry, schedule and value headers (`src/simulation/include/chaos/simulation/{geometry,schedule}.h`, `src/simulation/values/include/chaos/simulation/values/{snapshot,startup}.h`). | GUI | G3 retires the legacy emission adapter after G1/G2; expires 2027-06-30. |
| `gui-simulation-bridge-ref-emission-h` | `src/emission.h` aliases/uses Simulation frame, schedule and value symbols. | GUI | G3 retires the legacy emission aliases; expires 2027-06-30. |
| `gui-simulation-bridge-include-emission-cpp` | `src/emission.cpp` includes relocated `chaos/simulation/roles.h` and `chaos/simulation/startup.h`. | GUI | G3 retires the legacy emission role adapter; expires 2027-06-30. |
| `gui-simulation-bridge-ref-emission-cpp` | `src/emission.cpp` calls Simulation geometry, roles and startup helpers. | GUI | G3 retires the legacy emission helpers after G1/G2; expires 2027-06-30. |
| `gui-simulation-bridge-include-main` | `src/main.cpp` includes relocated `chaos/simulation/startup.h`. | GUI | G1 moves app/probe startup to `Session::open` through the Interaction facade; expires 2027-06-30. |
| `gui-simulation-bridge-ref-main` | `src/main.cpp` calls `chaos::simulation::parseStartup`. | GUI | G1 moves startup decoding to the Interaction facade; expires 2027-06-30. |
| `gui-simulation-bridge-include-space-view` | `src/space-view.cpp` includes relocated `chaos/simulation/roles.h`. | GUI | G2 routes source roles through the Interaction `FrameView`; expires 2027-06-30. |
| `gui-simulation-bridge-ref-space-view` | `src/space-view.cpp` calls Simulation source role helpers. | GUI | G2 routes source roles through the Interaction `FrameView`; expires 2027-06-30. |
| `gui-simulation-bridge-ref-run-controls` | `src/run-controls.h` names `chaos::simulation::RunPhase`. | GUI | G1/G2 replace the declaration with the Interaction facade value; expires 2027-06-30. |
| `gui-simulation-bridge-forward-run-controls` | `src/run-controls.h` forward-declares `RunPhase` in `namespace chaos::simulation`. | GUI | G1/G2 replace the forward declaration with the Interaction facade value; expires 2027-06-30. |

P2 completed `simulation-broad-src-export`: `chaos-simulation` now exports only
`src/simulation/include` and `src/simulation/values/include`; implementation
lives privately under `src/simulation/internal/`, and the allowlist exception
was removed.

### Remaining interface boundary observed by P1 (assigned to P3)

P2 changed `src/interaction/session.h` to include only the data-only value
headers `chaos/simulation/values/snapshot.h` and
`chaos/simulation/values/startup.h`; operations (`FrameSchedule`, `Simulation`,
`parseStartup`, `classify`) are used only in `src/interaction/session.cpp` and
are no longer in the header closure. The remaining P1-observed leak is that the
Interaction header still lives outside an approved public façade root and
`chaos-interaction` still exports the broad `src` root. Owner: Interaction.
Assigned correction: P3 publishes a façade under
`src/interaction/include/chaos/interaction/` that re-exports only approved
value types, removes the broad `src` export and keeps operations/internal
headers hidden. P1 records the policy; the public/value header closure checks
reject the same pattern on live public roots, and the dedicated negative
fixtures prove the closure guard.

### Named test-only exceptions

| Exception | Named consumer / operation | Owner | Removal or review trigger |
| --- | --- | --- | --- |
| `test-space-view-simulation-access` | `src/space-view-test.cpp` legacy Simulation imports/references including `geometryDesktopHelperForwardsCore`, `roleAdapterColorMapping`, `startupDecoderLegacyParity`. | GUI test owner | G3 and final test optimization isolate those cases in explicit test support while preserving assertions; expires 2027-06-30. |
| `test-space-view-interaction-camera-parity` | `src/space-view-test.cpp` imports/references Interaction camera/input values for `cameraEngineParity` and live input parity. | GUI and Interaction test owners | G2 switches SpaceView to Interaction input/camera and optimization isolates `cameraEngineParity`; expires 2027-06-30. |
| `test-space-view-interaction-link` | `space-view-test` directly links `chaos-interaction`. | GUI and Interaction test owners | G2 desktop wiring moves to Interaction; review at G3/optimization; expires 2027-06-30. |
| `test-input-simulation-link` | `input-test` directly links `chaos-simulation` for phase isolation checks. | Interaction test owner | G3 review and final test optimization replace direct use where possible; expires 2027-06-30. |
| `test-input-simulation-access` | `tests/interaction/input-test.cpp` includes the relocated `chaos/simulation/simulation.h` header/shared fixture and references Simulation types/operations for phase isolation. | Interaction test owner | G3 review and final test optimization; expires 2027-06-30. |
| `test-session-simulation-fixtures` | `tests/interaction/session-test.cpp` includes the shared Simulation fixture header and names Simulation value types for replay assertions. | Interaction test owner | P3 facade public values and G3/final optimization review; expires 2027-06-30. |

The shared `tests/simulation/fixtures.h` remains test-only, outside production
include paths, and is owned by the Simulation test owner; changes to it are
assigned to that owner.

## Verification record

- Baseline: `69d0ffcef355d585fede8fb15e40b37c601aed2c`.
- Local worktree run (2026-12-28, candidate `69d0ffc` + P1 working tree):
  `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json`
  passed: live graph/header guards with approved exceptions, all 104 positive
  and negative fixtures, and the scope check. `LOCAL VERIFICATION PASSED`.
- Integration candidate run (2026-12-28, same candidate content):
  `tests/architecture/run-integration-check.sh tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json`
  passed: local verification plus isolation matrix rows `simulation-qt-free`
  (product-only build clean, 6 suites), `interaction-qt-free` (product-only
  build clean, 3 suites) and `gui-without-tools` (product-only build clean,
  2 suites); planned rows `tools-qt-free` and `source-interaction-qt-free`
  report `SKIP` until T1/L1 land. `INTEGRATION CHECK PASSED`.
- Qt-free core gate (2026-12-28): configure with `-DCHAOS_BUILD_GUI=OFF
  -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`, build and
  `ctest --test-dir build/chaos-core --output-on-failure --no-tests=error`
  passed 10/10 suites, including `chaos-architecture-guards`.
- Desktop registration gate (2026-12-28): `./src/compile.sh`,
  `cmake --build build/space-view --parallel 3`, `ctest -N` listed 12 suites
  including `chaos-architecture-guards`, and
  `ctest --test-dir build/space-view -R '^chaos-architecture-guards$' --output-on-failure`
  passed 1/1. The full desktop Qt suites also passed in the isolated GUI row
  above.
- Review-patch verification (2026-12-28): after applying the thorough-review patches, `run-local-verification.sh`, the Qt-free `chaos-architecture-guards` CTest run, and `run-integration-check.sh` were rerun; the fixture roster is now 104/104 (including data-only value-closure, exception mismatch, pure Qt include, macro/comment/alias, trusted-scope, active isolation-row, schema, subcommand, and CMake fail-closed fixtures) and all commands passed.
- Failure gate check (2026-12-28): both parallel start entries retain their P4
  proof gate in their ticket records: T1 (`epic-t1-headless` story 1) keeps
  `unknown = P4 integrated shared-prerequisite proof must be recorded before T1 starts.`
  and G1 (`epic-g1-session-switch` story 1) keeps
  `unknown = P4 integrated shared-prerequisite proof must be recorded before G1 starts.`
  A failed required guard/fixture or an unapproved, expired or unused exception
  exits non-zero from local/integration verification and keeps both starts
  blocked.
- Resumed review verification (2026-12-29, candidate
  `9daf2950b5426f68f6e98a36433a033c24d1875d`): commit `9daf295` records
  human-confirmed module-owner approval for every temporary production and
  test-only exception in `tests/architecture/allowlist.json`, resolving the
  prior blocked approval condition. Re-ran
  `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json`
  (aggregate guards, 104/104 fixtures, scope check),
  `tests/architecture/run-integration-check.sh tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json`
  in a clean detached worktree at the candidate revision (local verification,
  active isolation rows `simulation-qt-free` 6 suites, `interaction-qt-free`
  3 suites and `gui-without-tools` 2 suites; planned rows skipped), and
  `ctest --test-dir build/chaos-core -R '^chaos-architecture-guards$' --output-on-failure`
  (1/1 passed); all passed at `9daf295`.
- P2 Simulation value isolation (2026-12-29, baseline
  `2273ab7bc69d69ea6bca015dd8fa3c8d76e66f51`): moved the 13 approved values to
  the data-only root `src/simulation/values/include/chaos/simulation/values/`,
  operations to `src/simulation/include/chaos/simulation/` (including inline
  `classify` in operation `snapshot.h`) and implementations to
  `src/simulation/internal/`; `chaos-simulation` now exports only the two
  public roots and the completed `simulation-broad-src-export` exception was
  removed. `chaos-interaction` keeps its legacy `src` export and adds the
  approved value root, which it retains through P3; P3 removes only the broad
  `src` root. It uses values only in `session.h` with operations in
  `session.cpp`. Updated consumer/test includes and relocated exception
  destinations; added live value-only reader
  `tests/architecture/fixtures/current/data_only_value_reader.cpp`.
  Pre-commit verification: live `guard.py check` passed; `test_guards.py`
  passed 105/105 including the live value-only compile; Qt-free core gate
  passed 10/10 suites; desktop build passed and desktop CTest passed 12/12
  suites (500.54 s, both DPRs); `src/config.toml` diff against baseline was
  clean. Rollback rehearsal in an isolated copy restored prior definitions,
  includes, CMake exports, allowlist and guard fixtures together: Qt-free
  10/10 suites passed, desktop targets built and focused
  `space-view-test geometryDerivation -platform offscreen` passed. P2 receipt
  and affected P3 consumers are recorded in the story result.
- P2 post-commit verification (2026-12-29, revision
  `a7886bebb108e139b41f7cccc111eab0f08962c7`):
  `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-2-isolate-approved-simulation-values.json`
  passed (`LOCAL VERIFICATION PASSED`: guards, 105/105 fixtures, scope check);
  `tests/architecture/run-integration-check.sh tests/architecture/scopes/13-2-isolate-approved-simulation-values.json`
  passed (`INTEGRATION CHECK PASSED` at clean candidate: local verification,
  active isolation rows `simulation-qt-free` 6 suites,
  `interaction-qt-free` 3 suites, `gui-without-tools` 2 suites; planned rows
  skipped).
