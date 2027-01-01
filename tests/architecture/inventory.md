---
title: "Architecture guard policy and violation inventory"
owner: integration
status: active
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash); GPT-6.1 Terra (openai/gpt-6.1-terra)"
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
  `tests/architecture/run-integration-check.sh <scope.json> [<revision>]` runs
  the local verification and the complete isolation matrix; with `<revision>`
  it creates and cleans a temporary detached worktree at that committed
  candidate, and the matrix resolves the Qt prefix from the current root or
  the main-worktree fallback.
- Isolation matrix: `tests/architecture/run-isolation-matrix.sh` stages each
  module row with only its declared dependency closure, checks product-only
  builds with `BUILD_TESTING=OFF`, and runs its registered suites with testing
  on. The `source-interaction-qt-free` and `tools-qt-free` rows are active.
- CTest fixture suite: `chaos-architecture-guards` runs
  `tests/architecture/test_guards.py` in every Qt-free and desktop build.

## Policy schema and guard commands

`allowlist.json` requires `schema: 1`, `owner`, `modules`, `allowed_edges`,
`approved_exports`, `approved_private_include_roots`,
`approved_compile_definitions`, `approved_compile_features`,
`approved_compile_options`, `required_test_suites` and `exceptions`. Each
module declares `path`, `production_targets`, `test_targets`, `source_paths`,
`pure`, `planned` and `value_header_roots`, plus optional `public_header_roots`,
`internal_paths` and `test_source_paths` lists of non-empty strings. An
explicit empty `value_header_roots` list exempts that provider's public headers
from cross-module closure rejection; omitting the field is a schema error. Header
root globs need a non-empty literal path prefix. Target names and module source
ownership globs must be unique/non-overlapping across modules; approved export
keys must name declared targets. Exceptions carry `id`, `kind`, `owner`,
`approved_by`, `expires_on`, `removal_trigger`, `rule` and a `match` object
whose keys are limited to verification fields (`rule`, `target`, `source`,
`destination`, `path`, `provider`, `symbol`, `module`). `kind` is
`temporary-production-exception` or `test-only-exception`. Match values are
exact strings or lists of exact strings: no wildcards are accepted. Every rule
named by `rule` must appear in `match.rule`. A `test-only-exception` must name
a declared test target in `match.target` or a test source (`tests/**` or a
module `test_source_paths` match) in `match.source`, and every named
target/source must be test-only; paths are normalized before classification and
absolute or escaping paths are rejected. At matching time
`test-only-exception` entries apply only to test consumers and
`temporary-production-exception` entries only to production consumers; a source
shared by production and test targets resolves to its production consumer.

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
`untrusted-scope-rewrite`. A follow-up record may narrow trusted
`allowed_paths` but never widen them: an entry is accepted only when it is
identical to a trusted pattern, is a literal path matched by a trusted pattern,
or is a glob whose literal prefix lies under a trusted trailing `/**` root. Any
other entry is rejected as `untrusted-scope-rewrite`, and the guard falls back
to the trusted record. The P1 introduction commit remains the reviewed
bootstrap record.

## Current violation inventory (P1 baseline `69d0ffcef355d585fede8fb15e40b37c601aed2c`)

Historical entries dated before M1 (2026-12-31) record the pre-relocation `src/` paths; the current desktop sources live in `src/gui/`.

Every item below is a current violation or named test-only access with an
owner and a removal/review trigger. Production exceptions live in the allowlist
and are rejected when unapproved, expired or unused. P1 does not broaden
permissions and does not switch the live desktop writer.

### Existing production bridges

| Exception / item | Current violation | Owner | Assigned correction and removal trigger |
| --- | --- | --- | --- |
| `gui-simulation-bridge-link` | Removed by the G3 candidate: `space-view` no longer links `chaos-simulation`; only `chaos-interaction` remains as the GUI production dependency. | GUI | G3 removed the direct Simulation link after G1/G2 routed state and presentation through Interaction. |
| `gui-simulation-bridge-include-emission-h` | Removed by the G3 candidate: `src/emission.h` includes only the Interaction value facade and declares the session-backed clock adapter. | GUI | G3 retired the legacy emission includes and aliases; no production Simulation bridge remains. |
| `gui-simulation-bridge-ref-emission-h` | Removed by the G3 candidate: `src/emission.h` no longer names Simulation frame, schedule or value symbols. | GUI | G3 retired the legacy emission aliases and kept only Interaction facade types plus the clock adapter. |
| `gui-simulation-bridge-include-emission-cpp` | Removed by the G3 candidate: `src/emission.cpp` no longer includes Simulation role or startup headers. | GUI | G3 retired the legacy emission role and startup adapters. |
| `gui-simulation-bridge-ref-emission-cpp` | Removed by the G3 candidate: `src/emission.cpp` no longer calls Simulation geometry, role, source-role or startup helpers; `EmissionClock` is only the `open`/`SessionDriver` adapter. | GUI | G3 retired the legacy emission helpers and the legacy clock path. |
| `gui-simulation-bridge-include-main` | Removed by the G1 candidate: `src/main.cpp` no longer includes Simulation startup operations. | GUI / Integration | The app and probe open the session through the GUI adapter; candidate guard verification is recorded in the G1 result. |
| `gui-simulation-bridge-ref-main` | Removed by the G1 candidate: `src/main.cpp` no longer calls `chaos::simulation::parseStartup`. | GUI / Integration | The app and probe open the session through the GUI adapter; candidate guard verification is recorded in the G1 result. |
| `gui-simulation-bridge-include-space-view` | Removed by the G2 candidate: `src/space-view.cpp` no longer includes `chaos/simulation/roles.h`; source roles come from the Interaction `FrameView`, with the legacy color adapter kept in `src/emission.cpp`. | GUI | G2 routed source roles through the Interaction `FrameView`; candidate verification is recorded in the G2 result. |
| `gui-simulation-bridge-ref-space-view` | Removed by the G2 candidate: `src/space-view.cpp` no longer names Simulation frame, source-role or source-role helper symbols. | GUI | G2 routed source roles through the Interaction `FrameView`; candidate verification is recorded in the G2 result. |
| `gui-simulation-bridge-ref-run-controls` | Removed by the G2 candidate: `src/run-controls.h` uses the Interaction facade `RunPhase` alias. | GUI | G1/G2 replaced the Simulation declaration with the Interaction facade value; candidate verification is recorded in the G2 result. |
| `gui-simulation-bridge-forward-run-controls` | Removed by the G2 candidate: `src/run-controls.h` no longer forward-declares a Simulation `RunPhase`. | GUI | G1/G2 replaced the forward declaration with the Interaction facade value; candidate verification is recorded in the G2 result. |

P2 completed `simulation-broad-src-export`: `chaos-simulation` now exports only
`src/simulation/include` and `src/simulation/values/include`; implementation
lives privately under `src/simulation/internal/`, and the allowlist exception
was removed.

P3 completed `interaction-broad-src-export`: `chaos-interaction` now exports
only the public façade root `src/interaction/include` and the approved
Simulation value root `src/simulation/values/include`; the allowlist exception
was removed. The façade headers are
`src/interaction/include/chaos/interaction/{values,input,session}.h`:
`values.h` re-exports exactly the 13 approved P2 values under
`chaos::interaction` names plus `framesPerSecond`/`finalFrame`; `input.h` owns
`Quaternion`, `WheelInput` and pointer values; `session.h` owns
`Session`, `FrameView`, outcomes, inputs, tokens and effects using Interaction
names. `Camera`, `PointerEffects`, `InputEngine` and implementations moved
privately to `src/interaction/internal/`, and `session.cpp` keeps Simulation
operations private. The live façade reader
`tests/architecture/fixtures/current/legal_frame_view_reader.cpp` compiles,
runs and has its `-MM` closure inspected with only the two exported roots; the
negative policy readers under
`tests/architecture/fixtures/current/negative/` prove `Camera`, `InputEngine`,
`PointerEffects`, the internal headers, the legacy root path and Simulation
operation headers are unreachable. The guard now rejects a public header
closure reaching another module's header outside that provider's declared
`value_header_roots` (`provider-operation-header-in-public-closure`). Every
module must declare `value_header_roots`; an explicit empty list keeps that
provider's public headers reachable, proved by the provider-without-value-roots
positive fixture.

### Completed interface boundary (P1 → P3)

P2 changed the Interaction headers to include only data-only value headers and
confined operations (`FrameSchedule`, `Simulation`, `parseStartup`,
`classify`) to the implementation. P3 published the façade under
`src/interaction/include/chaos/interaction/`, re-exported only approved value
types under Interaction names, removed the broad `src` export and kept
operations, camera/gesture policy and internal headers hidden. The public
closure guard and negative policy readers keep that boundary enforced.

### Simulation helper boundary (16.2)

Story 16.2 completed the Simulation helper boundary approved by the Simulation
provider and the affected Interaction and Tools consumer owners (human owner
approval recorded 2027-01-01 in the interactive session; trusted scope
`tests/architecture/scopes/16-2-keep-simulation-helpers-internal.json`):
`geometry.h` and `roles.h` moved from `src/simulation/include/chaos/simulation/`
to `src/simulation/internal/`, `snapshot.h` now declares only `classify` over
the approved value types, and the `classify` definition lives in
`src/simulation/internal/snapshot.cpp`. `chaos-simulation` keeps the same
exported roots and Interaction (`session.cpp`) and Tools (`case.cpp`) continue
to call `classify` without source changes or behavior differences.

Eight negative direct-consumer probes under
`tests/architecture/fixtures/current/direct-consumer-negative/` compile with
the approved Simulation and consumer include roots and prove that
`simulationGeometry`, `sourceRole`, `shellRole` and `shellRoles` stay
unreachable through `simulation.h` and through their former direct headers.
The positive `tests/architecture/fixtures/current/simulation_classify_consumer.cpp`
includes only `chaos/simulation/simulation.h`, builds as a staged CMake
consumer linked to `chaos-simulation`, and verifies the source role and ordered
shell roles with complementary display off and on. `test_guards.py` runs both
sets alongside the existing negative policy readers; the guarded fixture suite
now reports 136 passed, 0 failed.

### SQLite and required-suite guards (16.3)

Story 16.3 closes audit findings 3 and 4 under trusted scope
`tests/architecture/scopes/16-3-guard-sqlite-and-required-suites.json`
(base `b94cb3ba65751799794c271144e2c4e4b4ddcaa2`):

- `guard.py` adds the structured `forbidden-sqlite-link` rule for direct
  `target.links` entries owned by modules other than `tools`. SQLite identity
  covers package targets (`SQLite::SQLite3`, `SQLite3::SQLite3`),
  runtime/imported aliases (`sqlite3-runtime`, `sqlite3_runtime`), modeled
  imported-target `IMPORTED_LOCATION`/`IMPORTED_LOCATION_*` and
  `IMPORTED_IMPLIB`/`IMPORTED_IMPLIB_*` locations (including multi-target
  `set_property` and `set_target_properties` forms), imported interface
  `INTERFACE_LINK_LIBRARIES` forwarding through `set_property`,
  `set_target_properties` and `target_link_libraries`, and alias chains
  resolving to those, direct library names (`sqlite3`, `sqlite3.lib`,
  `libsqlite3`, `libsqlite3.lib`, versioned `libsqlite3.so*`/`.a`, `.dylib`,
  `.dll`, `.dll.a` and `-lsqlite3`) and direct library paths. Unresolved CMake
  variables or generator expressions in imported locations or interface links
  fail closed for non-Tools modules. Only `target.links` entries are inspected;
  the transitive static-library link closure is not walked, so a non-Tools
  target that links a static library closing over SQLite remains accepted.
  Tools keeps its approved SQLite package, runtime, alias, imported, interface
  and direct links, and no policy exception was added.
- `allowlist.json` requires `chaos-simulation-parameter-definitions-io` in
  `required_test_suites`, so a missing or renamed registration reports
  `missing-required-suite`.
- `test_guards.py` adds negative fixtures for every SQLite link form, alias
  chains, arbitrarily named imported targets (location, multi-target
  `set_property`, `IMPORTED_IMPLIB`, unresolved-location and alias forms),
  imported interface wrappers (`set_target_properties` and
  `target_link_libraries`) and non-Tools test targets; positive Tools SQLite
  and transitive static-closure fixtures; renamed and removed parameter-I/O
  suite fixtures; and live plus
  drift fixtures comparing policy-required Qt-free suites (excluding
  `chaos-architecture-guards` from the policy side) with the union of active
  Qt-free isolation-row suites (`planned == false`, `qt == false`), reporting
  both directions by name and ignoring planned or Qt rows, including an
  explicit planned-row fixture with an unmatched suite.
- `.bmad-loop/policy.toml` (gitignored local orchestrator config) configures
  the single full-desktop verify command to write a JUnit result, preserve
  `LastTest.log` as `build/space-view/Testing/full-desktop-lasttest.log`,
  record candidate revision/status/diff evidence, and fail closed unless all
  25 CTest cases and all eight QTest suites report zero skips. The full desktop
  run remains orchestration-owned and was not run by the development session.
- Initial implementation candidate
  `6416907431fac18356a016de38a69f56a61cef2f` passed 154 fixtures; the
  review-fix candidate
  `1a3a6c8250817e82a6011490953b909ebd6d8e53` adds imported-target location
  modeling and the expanded SQLite-form/planned-row fixtures. Final dev-session
  receipts at `1a3a6c8250817e82a6011490953b909ebd6d8e53`:
  - Review follow-up patch verification on the final candidate:
    `python3 tests/architecture/test_guards.py --root .` passed 171/171
    fixtures, `run-local-verification.sh` printed `LOCAL VERIFICATION PASSED`
    (guards, 171/171 fixtures and trusted 16.3 scope), the Qt-free selector
    passed 16/16 after rebuilding `build/space-view`, and
    `tests/architecture/run-isolation-matrix.sh` printed
    `Isolation matrix PASSED` at `21d4ce15453d1667714cf41650dbaf06d6248fdc`
    with all five rows and 7 + 3 + 4 + 1 + 9 = 24 verified cases (guard-only
    review patches leave the staged production state unchanged). Tools-off
    build artifacts in `build/chaos-tools-off-16-3` and
    `build/chaos-gui-tools-off-16-3` remain free of SQLite cache entries,
    `DT_NEEDED` entries and SQLite symbols.
  - `python3 tests/architecture/test_guards.py --root .`: 164 passed,
    0 failed (pre-follow-up candidate).
  - `tests/architecture/run-local-verification.sh tests/architecture/scopes/16-3-guard-sqlite-and-required-suites.json`
    printed `LOCAL VERIFICATION PASSED` (guards, 164/164 fixtures and trusted
    16.3 scope).
  - `tests/architecture/run-isolation-matrix.sh` printed
    `Isolation matrix PASSED`: all five rows built product-only clean with
    verified per-case counts 7 + 3 + 4 + 1 + 9 = 24 (`simulation-qt-free` 7,
    `interaction-qt-free` 3, `tools-qt-free` 4,
    `source-interaction-qt-free` 1, `gui-without-tools` 9) at
    `1a3a6c8250817e82a6011490953b909ebd6d8e53`.
  - Fresh Tools-off Qt-free configure/build in `build/chaos-tools-off-16-3`
    (`-DCHAOS_BUILD_TOOLS=OFF -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON
    -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`): built and passed 12/12 CTest
    suites; `CMakeCache.txt` contains no SQLite entry, no Tools/CLI artifacts
    exist, and built archives/executables have no SQLite symbols or
    `DT_NEEDED` entries.
  - Fresh Tools-off desktop product configure/build in
    `build/chaos-gui-tools-off-16-3` (`-DCHAOS_BUILD_TOOLS=OFF
    -DCHAOS_BUILD_GUI=ON -DBUILD_TESTING=OFF` with the repository Qt prefix):
    `chaos`, `space-view`, `chaos-simulation`, `chaos-interaction` and
    `chaos-source-interaction` built; `ctest -N` reports 0 tests, no Tools/CLI
    artifacts exist, `CMakeCache.txt` contains no SQLite entry, and `chaos` plus
    all archives have no SQLite `DT_NEEDED` or symbols.
  - `cmake --build build/space-view --parallel 3` and
    `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure`: 16/16
    Qt-free suites passed.
  - The single full-desktop run remains orchestration-owned and was not run by
    this development session; the story result records the orchestrator verify
    evidence status.

### Active Source Interaction boundary (L1)

The `source-interaction` module is active (`planned: false`) with production
target `chaos-source-interaction` and test target `source-interaction-test`.
The pure static C++17 target exports only `src/source-interaction/include`
(`chaos/source_interaction/boundary.h`, a namespace-only boundary with no
model, law, registry, plugin loader or payload), keeps its private unit under
`src/source-interaction/internal/`, and has no Chaos or Qt links. The
allowlist keeps no outgoing edge from `source-interaction` and an explicit
empty `value_header_roots: []`; the only approved incoming production edge is
the approved private `simulation -> source-interaction` permission, which L2
activated in story 15.1 (`6ae572f`, isolation closure fix `6c01287`) via a
private link and the namespace-only boundary include. Required suite
`chaos-source-interaction` is registered under `BUILD_TESTING` and the
`source-interaction-qt-free` isolation row is active.

Reverse dependency evidence is covered by three fixture families: the
existing reverse link fixture (`mut_reverse_model_edge`) adds a
`chaos-source-interaction` private link to `chaos-simulation` and must fail
with `forbidden-direct-link`; the private-source reverse include fixture
(`mut_reverse_model_include`) adds a Source Interaction source including a
Simulation header and must fail with `forbidden-direct-include`; and the
exported-public-header reverse include fixture
(`mut_reverse_model_public_header_include`) puts a Simulation include inside
`src/source-interaction/include/chaos/source_interaction/boundary.h` and must
also fail with `forbidden-direct-include`. The live boundary reader
`tests/architecture/fixtures/current/source_interaction_boundary_reader.cpp`
includes only `chaos/source_interaction/boundary.h`; `test_guards.py` compiles
it with the allowlist-derived `src/source-interaction/include` root, verifies
the exact single-header `-MM` closure, and configures, builds and runs a staged
CMake consumer linking only `chaos-source-interaction` with Qt discovery
disabled.

Integration/owner acceptance for the shared root CMake registration, the new
public boundary and the central policy/documentation updates is not fabricated
here and remains an explicit operator action for the L1 handoff.

### Tools and CLI boundary (T1)

T1 activated the optional Qt-free Tools module: `chaos-tools` exports only
`src/tools/include` (`chaos/tools/case.h`, standard-library only), links
`chaos-simulation` privately and keeps its validation/execution implementation
under `src/tools/internal/`; `chaos-headless` in `cli/` links only
`chaos-tools` and contains argument translation plus versioned JSON
serialization. The allowlist now marks `tools` and `cli` unplanned, requires
`chaos-tools-case` and `chaos-tools-cli`, names the `test-tools-simulation-fixtures`
test-only exception for `tests/tools/cli-test.cpp`, and the
`tools-qt-free` isolation row is active with Qt, Interaction,
`DISPLAY`/`WAYLAND_DISPLAY` and ambient settings absent.

### Tools replay and comparison (T2)

T2 extends the same standard-library-only public API (`chaos/tools/case.h`)
with ordered scenario replay, optional expected-observation comparison
(exact discrete values/roles, explicit finite nonnegative absolute tolerances
for continuous values), first-divergence reporting, fresh per-case isolation,
explicit and virtual-elapsed drive modes via `FrameSchedule` without sleeping,
whole-batch prevalidation with 256-case and 2,048-operation limits, and the
strict versioned `decodeScenarioBatch` JSON decoder used by
`chaos-headless --scenario <path>`. Internal implementations are split across
`src/tools/internal/shared.h`, `case.cpp`, `compare.cpp`, `replay.cpp` and
`scenario_document.cpp`; the CLI remains a translator/serializer with `0`
pass, `1` assertion divergence (report on stdout, empty stderr) and `2`
invalid input/I/O/output failure (diagnostics on stderr, empty stdout, error
precedence over assertion exit `1`). T1 flags, report schema `1` and behavior
remain unchanged; T2 replay reports use `replayReportFormatVersion = 1` and
contain no wall-clock fields.

The allowlist adds `replay-test` / required suite `chaos-tools-replay` and
extends the named `test-tools-simulation-fixtures` exception source list to
`tests/tools/cli-test.cpp` and `tests/tools/replay-test.cpp` (unchanged
fixture destinations). The active `tools-qt-free` isolation row now requires
`chaos-tools-case`, `chaos-tools-cli` and `chaos-tools-replay` with Qt,
Interaction, `DISPLAY`/`WAYLAND_DISPLAY` and ambient settings absent. Trusted
scope: `tests/architecture/scopes/2-1-replay-and-compare-bounded-scenarios.json`.

### Named test-only exceptions

| Exception | Named consumer / operation | Owner | Removal or review trigger |
| --- | --- | --- | --- |
| `test-space-view-interaction-camera-parity` | `src/gui/gui-input-test.cpp` includes the relocated internal `src/interaction/internal/{camera,input}.h` headers and references the hidden `Camera`, `InputEngine` and plain interaction input values for `cameraEngineParity` and live input parity. | GUI and Interaction test owners | Final test optimization isolated `cameraEngineParity` and the internal includes in `gui-input-test.cpp`; review before expiry 2027-06-30. |
| `test-space-view-interaction-fixture` | `src/gui/gui-test-support.h` and `src/gui/gui-rendering-test.cpp` name the public Interaction session/facade values (`Session`, `SessionInput`, `SessionEffects`, `FrameView`, `SessionOpenResult`, `SessionOutcome`, roles, snapshot, startup settings, `WaveGeometry` and public input values) to build fresh-session fixtures and test-local oracles. | GUI test owner | Final test optimization isolated the fixture helpers in `gui-test-support.h`; review before expiry 2027-06-30. |
| `test-session-input-presentation-interaction` | `src/gui/session-input-presentation-test.cpp` includes the public Interaction session facade and names the public session/input/value types for seeded session-backed routing, camera, command and coherent presentation checks. | GUI and Interaction test owners | G3 and final test optimization review the session presentation fixture's public facade use; expires 2027-06-30. |
| `test-session-popup-interaction` | `src/gui/session-popup-test.cpp` includes the public Interaction session facade and names the public session/value types for session-backed popup focus, effects and coexistence checks. | GUI and Interaction test owners | G3 and final test optimization review the session popup fixture's public facade use; expires 2027-06-30. |
| `test-input-simulation-link` | `input-test` directly links `chaos-simulation` for phase isolation checks. | Interaction test owner | G3 review and final test optimization replace direct use where possible; expires 2027-06-30. |
| `test-input-simulation-access` | `tests/interaction/input-test.cpp` includes the relocated `chaos/simulation/simulation.h` operation header/shared fixture and references Simulation types/operations for phase isolation; its GUI-visible values use Interaction aliases. | Interaction test owner | G3 review and final test optimization; expires 2027-06-30. |
| `test-session-simulation-fixtures` | `tests/interaction/session-test.cpp` includes the shared Simulation fixture header and names the `chaos::simulation::fixtures` namespace for replay assertions; GUI-visible values use Interaction aliases. | Interaction test owner | G3/final optimization review; expires 2027-06-30. |
| `test-tools-simulation-fixtures` | `tests/tools/cli-test.cpp` and `tests/tools/replay-test.cpp` include the shared Simulation fixture header and name the `chaos::simulation::fixtures` namespace for independent reference trace, shell samples and endpoint counts. | Tools test owner | T3 review or final test optimization isolates Tools fixture values; expires 2027-06-30. |

The shared `tests/simulation/fixtures.h` remains test-only, outside production
include paths, and is owned by the Simulation test owner; changes to it are
assigned to that owner.

### G2 presentation switch

The G2 candidate at baseline `20d4562d0871191f161df0b6d92b9b5671b08a9c` routes
session-backed `SpaceView` pointer and wheel input, popups and run commands
through `SessionDriver`, presents one `FrameView` for projection, hit testing,
preview and paint, and leaves the legacy synthetic branch only for unattached
fixtures, with popup accessibility roles/states and keyboard focus indicators
restored consistently across both popups. The four retired bridge exceptions
above are removed from `allowlist.json`; the legacy color adapter remains in
`src/emission.cpp` until G3. New topic selectors live in `src/session-input-presentation-test.cpp` and
`src/session-popup-test.cpp` (`sessionInputRoutingTest`, `sessionCameraPhasesTest`,
`sessionCommandPathTest`, `sessionCoherentPresentationTest`,
`sessionPopupAccessibilityFocusTest`, `sessionPopupEffectsCoexistenceTest`) and
are documented in `tests/gui/TESTING.md`. Successor trusted scope:
`tests/architecture/scopes/2-1-route-input-and-paint-through-one-view-merged-follow-up.json`
(base `6ba8de7`, keeping the earlier trusted records unchanged and covering the
committed G2 follow-up and record-only paths after the merged mainline baseline).
Final candidate receipts are recorded in the story result.

### G3 legacy writer removal

The G3 candidate at baseline `078fb1d172f781a5a2c604ebbd44d9c9603ede84`
removes the legacy GUI writers and direct Simulation bridge:

- `EmissionClock` is only the `open`/`SessionDriver` signal/state adapter
  around Interaction values; `SessionDriver` owns the single `QChronoTimer`
  scheduling edge. The legacy constructor, timer, geometry, role, startup and
  schedule wrappers are gone.
- `SpaceView` keeps only GUI presentation state (palette and popup/focus) and
  derives projection, hit testing, preview, colors and paint from the attached
  Interaction `FrameView`; legacy writers and branch code are removed.
  Detaching closes both popups, clears pending popup state and publishes the
  default `FrameView{}`; detached views ignore writes and Qt input safely and
  reset the cursor on invalid pointer moves.
- `space-view` links only `chaos-interaction` and Qt Widgets; `space-view-test`
  links `space-view` and Qt Test transitively without a direct Interaction link.
- `src/space-view-test.cpp` builds fresh Interaction sessions through virtual
  monotonic wake deadlines. The fixture observes the actually attached
  `SessionDriver`, records semantic camera gesture/wheel history against it and
  replays that history across fixture-only rebuilds; fixture config setters do
  not replace an externally attached `EmissionClock` driver, and camera input
  during an externally driven session stays on that driver. `geometryDesktopHelperForwardsCore`
  compares production `Session::view().snapshot` geometry against an independent
  test-local oracle at every frame/AV/resolution, checks invalid startup config
  `resolution = 0/-1` fallback through `Session::open`, and verifies early-wake
  frame-0 and late-wake Held-600 clamp boundaries through virtual session wakes.
  `roleAdapterColorMapping` checks production `Session::view().roles` against
  literal Chosen/Paired/Hidden cases across alternating/complementary
  configurations plus production source-role palette mapping; `startupDecoderLegacyParity`
  checks both `Session::open` settings and test-local `read*` file readers
  against literal expected case values and read-failure fallbacks.
- The five GUI→Simulation production exceptions and the obsolete GUI test-only
  Simulation/link exceptions are retired. The architecture guards report zero
  production callers, and the new
  `test-space-view-interaction-fixture` exception names only the Interaction
  facade symbols used by the fresh-session fixture.
- Trusted scope:
  `tests/architecture/scopes/3-1-remove-legacy-writers-after-parity.json`
  (base `078fb1d172f781a5a2c604ebbd44d9c9603ede84`) covers only the G3 code,
  tests, guides, guard records and orchestrator-owned bookkeeping paths.
- Fresh-session fixture and recovery/gate evidence is recorded in the story
  result; the pre-existing 16-test roster, both DPR registrations, config/probe
  lookup, popup accessibility/focus geometry and rendered assertions remain.

### Desktop GUI suite split (4.1)

The monolithic `src/gui/space-view-test.cpp` is retired and replaced by four
separately compiled Qt topic sources with shared test-only support:

- `src/gui/gui-test-support.h` — anonymous-namespace constants, fixture views,
  config/session helpers, geometry/role/impulse oracles and pixel/render
  helpers; no test bodies and no internal Interaction headers.
- `src/gui/gui-rendering-test.cpp` (`gui-rendering-test`), `src/gui/gui-input-test.cpp`
  (`gui-input-test`, the only source including `src/interaction/internal/{camera,input}.h`
  for `cameraEngineParity`), `src/gui/gui-popup-test.cpp` (`gui-popup-test`)
  and `src/gui/gui-run-lifecycle-test.cpp` (`gui-run-lifecycle-test`), with the
  existing `session-input-presentation-test.cpp`, `session-popup-test.cpp` and
  `session-driver-test.cpp` translation units linked only into their owning
  topic targets.
- `src/gui/space-view-test-dispatch.cpp` — thin `space-view-test` dispatcher
  (no test bodies) routing focused selectors, options and `-functions` to the
  sibling topic executables with the offscreen query environment and a
  non-zero exit for unknown selectors.
- `src/gui/dispatcher-compat-test.sh` — test-only dispatcher compatibility
  script covering selector listing/normalization, multi-topic DPR1/DPR2
  routing, unknown selectors, `-o`/`-output` single-topic restriction, and
  CTest lock/DPR metadata.
- `src/gui/CMakeLists.txt` — four topic executables, `space-view-test` with a
  dependency on all four topics, `chaos-session-probe` (the popup and
  run-lifecycle topics also depend on it), and nine GUI CTest cases: the
  eight topic cases `space-view-{rendering,input,popup,run-lifecycle}{,-dpr2}`
  at both DPRs plus `space-view-dispatcher`. All eight topic cases lock
  `desktop-display`; only the run-lifecycle cases also lock `clock`; the
  dispatcher compatibility case locks `desktop-display` only. Together with
  the 16 Qt-free cases the full desktop roster has 25 registrations.
- Seven pure/oracle duplicates are retired with passing replacements:
  `geometryDerivation` and `resolutionCadenceGeometry` → `chaos-simulation`
  (`geometry-test`) and `geometryDesktopHelperForwardsCore`;
  `frameDeadlines` → `chaos-simulation-schedule` plus retained real-timer
  checks; `configuration`, `previewConfiguration` and
  `startupResolutionAndAlternatingConfiguration` → `chaos-simulation-startup`
  (`startup-test`) and `startupDecoderLegacyParity`;
  `complementaryDisplayImpulseRendering` → `chaos-simulation-roles` and
  `phaseImpulseRenderingAndOmission`.
- Allowlist updates: `gui.test_targets` adds the four topic targets;
  `gui.test_source_paths` replaces the monolith with `gui-test-support.h`,
  the four topic sources, `space-view-test-dispatch.cpp` and
  `dispatcher-compat-test.sh` (session test sources stay listed). The named
  `test-space-view-interaction-camera-parity` exception names
  `src/gui/gui-input-test.cpp`; `test-space-view-interaction-fixture` names
  `src/gui/gui-test-support.h` and `src/gui/gui-rendering-test.cpp` and lists
  the public input values used by the shared fixture. The isolation matrix
  `gui-without-tools` row requires all eight topic suites, the dispatcher
  compatibility case and the topic/dispatcher targets.
  Trusted scope:
  `tests/architecture/scopes/4-1-optimize-cross-module-test-coverage-and-execution.json`.
  `tests/architecture/test_guards.py` checks the split layout, no test-body
  aggregation, owned selector locations, retired-selector absence, the
  dispatcher compatibility script and its CMake registration/lock text.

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
- P3 Interaction facade isolation (2026-12-29, baseline
  `24108d7c43741ecc5ae050c506656b40e40b8ae8`): published the public facade
  under `src/interaction/include/chaos/interaction/{values,input,session}.h`,
  moved `Camera`/`PointerEffects`/`InputEngine` and implementations privately
  to `src/interaction/internal/`, retained only the facade and approved
  Simulation value roots on `chaos-interaction`, and removed the completed
  `interaction-broad-src-export` exception. Updated Interaction test includes
  and Interaction value names, added retained `FrameView` copy independence,
  and pointed `src/space-view-test.cpp` at the relocated internal camera/input
  headers under its named test-only exception. Added the live linked CMake
  facade reader (staged repository targets, full public session surface,
  exact seven-header `-MM` closure), negative policy readers for camera/input
  policy, internal headers, legacy `src` root and all Simulation operation
  headers/name, provider operation-header closure rejection with a
  provider-without-value-roots positive fixture, P3 scope and boundary docs.
  Revision ladder: initial P3 `20ae14cc65503917e02ebfb2deca18aa9762c463`,
  guard refinement `47c82633c79917d68621f73764742721ab32e8d4`, final reviewed
  implementation candidate `6763157ed66c93d52fe6e0965fc9462b84f264b5`.
  Pre-review verification at `20ae14c`: `test_guards.py` 111/111, Qt-free core
  gate 10/10 (43.83 s), desktop build and CTest 12/12 (498.61 s, both DPRs,
  no skips), protected files clean. Guard refinement at `47c8263`:
  `test_guards.py` 111/111, core 10/10 (43.54 s), desktop 12/12 (498.13 s),
  local and integration verification passed. Review-patched candidate
  `6763157`: `test_guards.py` 112/112 (including linked reader build/run and
  exact closure), core 10/10 (48.61 s), desktop 12/12 (504.74 s, both DPRs, no
  skips), protected files clean.
- P3 post-commit verification receipts (2026-12-29):
  `tests/architecture/run-local-verification.sh tests/architecture/scopes/3-1-publish-the-isolated-session-facade.json`
  and `tests/architecture/run-integration-check.sh
  tests/architecture/scopes/3-1-publish-the-isolated-session-facade.json`
  passed at `20ae14c` (111 fixtures) and `47c8263` (111 fixtures). Final clean
  record candidate `e5c298325548d19982ed3983faadb77f0c21cd06` (code identical
  to review-patched `6763157` plus plan/inventory receipts) passed both:
  `LOCAL VERIFICATION PASSED` (112/112 fixtures) and `INTEGRATION CHECK
  PASSED` (isolation rows `simulation-qt-free` 6 suites,
  `interaction-qt-free` 3 suites, `gui-without-tools` 2 suites; planned
  `tools-qt-free` and `source-interaction-qt-free` rows skipped). P3 receipt
  and P4 handoff evidence are recorded in the story result.
- P3 follow-up review pass (2026-12-29): review-patched candidate
  `8f5b9dc68fca9abb61664e6e164e6b230af167bf` passed `test_guards.py` 113/113
  fixtures (including the missing `value_header_roots` schema-rejection
  fixture), Qt-free core gate 10/10 (51.51 s), desktop build and CTest 12/12
  (508.03 s, both DPRs, no skips), and protected files stayed clean. At the
  clean candidate both `run-local-verification.sh` (`LOCAL VERIFICATION
  PASSED`, 113/113 fixtures, trusted P3 scope) and
  `run-integration-check.sh` (`INTEGRATION CHECK PASSED`; isolation rows
  `simulation-qt-free` 6 suites, `interaction-qt-free` 3 suites,
  `gui-without-tools` 2 suites; planned rows skipped) passed.
- P4 integrated migration prerequisites (2026-12-29, baseline
  `bdc7e222b0335d5ada1da6da359c604e1b623d8b`): `guard.py` now applies
  `test-only-exception` entries only to violations whose target is a declared
  test target or whose source is a test source (`tests/**` or a module
  `test_source_paths` match), and `temporary-production-exception` entries only
  to production consumers. A source shared by production and probe/test
  targets keeps its production consumer classification. Existing live
  exceptions, named test selectors and the shared test fixture remain
  unchanged. `test_guards.py` adds positive named test-consumer suppression,
  production-matching test-exception rejection, test-matching
  production-exception rejection, test-only exception named-consumer schema
  validation, shared-source runtime kind rejection, untargeted test-source
  acceptance, undeclared-target consumer classification and live test-only
  consumer/selector/fixture consumption coverage (122 fixtures; 125 after the
  follow-up review additions). Trusted scope:
  `tests/architecture/scopes/13-3-prove-integrated-migration-prerequisites.json`
  (base `bdc7e222b0335d5ada1da6da359c604e1b623d8b`, `tests/architecture/**`
  and the story result only). P3 receipt retained at
  `_bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/tickets/epic-session-facade-isolation/tickets/story-publish-the-isolated-session-facade-result.md`
  (final candidate `8f5b9dc68fca9abb61664e6e164e6b230af167bf`).
- P4 clean-candidate verification (2026-12-29, candidate
  `7ef5bfbbff279561e2e30dd666bde76584bdb569`; 117 fixtures at that revision
  before the review-hardening additions brought the roster to 122):
  - Local verification in a clean detached worktree:
    `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-3-prove-integrated-migration-prerequisites.json`
    passed (`LOCAL VERIFICATION PASSED`, 117/117 fixtures, trusted P4 scope).
  - Fresh Qt-free core gate in a fresh `<temp>/chaos-p4-core` build directory
    (`-DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON
    -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`): 10/10 required suites passed in
    52.08 s.
  - Fresh production-only desktop configure/build in a fresh
    `<temp>/chaos-p4-desktop-off` build directory (`-DCHAOS_BUILD_GUI=ON
    -DBUILD_TESTING=OFF`): `chaos`, `space-view`, `chaos-simulation` and
    `chaos-interaction` built; `ctest -N` registered 0 tests and no
    `space-view-test`, `chaos-session-probe` or test artifact was produced.
  - Desktop configure/build (`./src/compile.sh`, `cmake --build
    build/space-view --parallel 3`) and `ctest -N` listed the 12 required
    suites. Focused `space-view-test` selectors
    `geometryDesktopHelperForwardsCore`, `roleAdapterColorMapping`,
    `startupDecoderLegacyParity` and `cameraEngineParity` each passed at
    default DPR and `QT_SCALE_FACTOR=2` (3 passed per run).
  - Complete desktop gate (`CTEST_PARALLEL_LEVEL=1 ctest --test-dir
    build/space-view --output-on-failure`) passed 12/12 suites in 511.74 s,
    including `space-view` (212.80 s), `space-view-dpr2` (243.54 s) and
    `chaos-architecture-guards` (54.62 s), with no skips.
  - Integration check in the clean detached candidate worktree with the
    repository Qt prefix explicitly supplied
    (`CHAOS_QT_PREFIX=<repo>/build/toolchain/Qt/6.12.1/gcc_64
    tests/architecture/run-integration-check.sh
    tests/architecture/scopes/13-3-prove-integrated-migration-prerequisites.json`)
    passed (`INTEGRATION CHECK PASSED`): local verification (117/117 fixtures,
    trusted P4 scope) and isolation matrix rows `simulation-qt-free` (product-
    only build clean, 6 suites), `interaction-qt-free` (product-only build
    clean, 3 suites), `gui-without-tools` (product-only build clean, 2 suites);
    planned `tools-qt-free` and `source-interaction-qt-free` rows skipped.
  - Failure simulations in isolated candidate worktrees at that initial
    candidate: changing the live `gui-simulation-bridge-link` exception to
    `test-only-exception` (production consumer) made
    `run-local-verification.sh` exit 1 with the unsuppressed
    `forbidden-direct-link` plus `unused-exception` (the later schema hardening
    turns that rejection into `unapproved-exception`, as recorded for the
    follow-up candidate below); blanking its
    `approved_by` made the same command exit 1 with `unapproved-exception` and
    the unsuppressed production link. Running the integration sequence in an
    isolated candidate where the required Qt gate was unavailable (no
    `CHAOS_QT_PREFIX`/`build/toolchain` inside the detached worktree) exited 1
    at `gui-without-tools` (`Isolation matrix FAILED`) and did not advance to
    acceptance.
  - Read-only gate inspection (2026-12-29): the T1 entry
    `_bmad-output/program-chaos-simulation/tickets/initiative-tools/tickets/epic-t1-headless/tickets/tickets.toml`
    field `unknown` = "P4 integrated shared-prerequisite proof and the 13.4
    test-documentation split must be recorded before T1 starts." and story
    `_bmad-output/program-chaos-simulation/tickets/initiative-tools/tickets/epic-t1-headless/tickets/story-run-one-explicit-headless-case.md`
    line 56 `Unknown:`; the G1 entry
    `_bmad-output/program-chaos-simulation/tickets/initiative-gui/tickets/epic-g1-session-switch/tickets/tickets.toml`
    field `unknown` = "P4 integrated shared-prerequisite proof and the 13.4
    test-documentation split must be recorded before G1 starts." and story
    `_bmad-output/program-chaos-simulation/tickets/initiative-gui/tickets/epic-g1-session-switch/tickets/story-run-the-desktop-through-the-session.md`
    line 65 `Unknown:`; the L1 entry
    `_bmad-output/program-chaos-simulation/tickets/initiative-source-interaction/tickets/epic-source-interaction-boundary/tickets/tickets.toml`
    field `unknown` = "The program owner must record P4 integrated
    shared-prerequisite proof and the 13.4 test-documentation split before L1
    starts." and story
    `_bmad-output/program-chaos-simulation/tickets/initiative-source-interaction/tickets/epic-source-interaction-boundary/tickets/story-establish-an-independent-model-boundary.md`
    line 64 `Unknown:`. Inspected with `grep -n "unknown"` on the three
    `tickets.toml` records and `grep -n "Unknown"` on the story files; all
    values remained unchanged and blocked by the combined P4+13.4 condition.
    No production
    source, test source, `src/config.toml` or ticket/plan file changed in the
    candidate commit; `git diff --exit-code bdc7e222b0335d5ada1da6da359c604e1b623d8b
    7ef5bfbbff279561e2e30dd666bde76584bdb569 -- src tests/simulation
    tests/interaction TESTING.md AGENTS.md bmad-maintenance.md
    _bmad-output` was clean, and the passing trusted P4 scope check proves
    ticket and plan paths unchanged in committed, staged, unstaged and
    untracked state because the scope allows only `tests/architecture/**` and
    this story result.
- P4 final review-patched candidate (2026-12-29, candidate
  `40f3a1f1ad6e0d9188d8662c9040ea4124d3ad99`, 122 fixtures):
  - Local verification: `LOCAL VERIFICATION PASSED` with 122/122 fixtures and
    the trusted P4 scope guard.
  - Fresh Qt-free core gate in a fresh `<temp>/chaos-p4-core` build directory:
    10/10 suites passed in 52.38 s.
  - Fresh production-only desktop build in a fresh
    `<temp>/chaos-p4-desktop-off` build directory (`BUILD_TESTING=OFF`): product
    targets built, `ctest -N` reported 0 tests, and no `space-view-test` or
    `chaos-session-probe` artifact was produced.
  - Focused selectors `geometryDesktopHelperForwardsCore`,
    `roleAdapterColorMapping`, `startupDecoderLegacyParity` and
    `cameraEngineParity` each reported 3 passed at default DPR and at
    `QT_SCALE_FACTOR=2`.
  - Complete desktop gate (`CTEST_PARALLEL_LEVEL=1 ctest --test-dir
    build/space-view --output-on-failure`): 12/12 suites passed in 510.21 s,
    including `space-view` 213.53 s, `space-view-dpr2` 244.42 s and
    `chaos-architecture-guards` 51.54 s, with no skips.
  - Clean detached worktree integration check at
    `40f3a1f1ad6e0d9188d8662c9040ea4124d3ad99` with the repository Qt prefix:
    `INTEGRATION CHECK PASSED`; isolation rows
    `simulation-qt-free` 6 suites, `interaction-qt-free` 3 suites and
    `gui-without-tools` 2 suites passed, planned rows skipped.
  - The T1, G1 and L1 entry `unknown` fields and story `Unknown` gates remain
    blocked pending both P4 acceptance and the 13.4 documentation split; P4's
    evidence portion is recorded here and in the story result.
- P4 follow-up review candidate (2026-12-29, candidate
  `3a93230199ca7e90383969f7cef8b1b361f6b0c7`, 125 fixtures):
  - Hardened `is_test_source_path` to normalize paths with `norm_rel` and reject
    absolute or escaping paths; added undeclared-target, traversal-source and
    mandatory-allowlist-argument fixtures; the shared-source fixture now also
    compiles its source into declared test target `gui-test`; the independent
    live oracle uses normalized spec glob semantics (`*` does not cross `/`,
    `**` does); the live selector/fixture check strips C++ comments and string
    literals; policy schema docs, canonical revision strings, parameterized
    build paths, gate inspection details and failure-case mapping were updated.
  - Local verification in the clean detached candidate worktree and main
    worktree: `LOCAL VERIFICATION PASSED` (125/125 fixtures, trusted P4 scope).
  - Fresh Qt-free core gate in `<temp>/chaos-p4-core-followup`
    (`-DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON
    -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`): 10/10 suites passed in 53.50 s.
  - Fresh production-only desktop build in
    `<temp>/chaos-p4-desktop-off-followup` (`-DCHAOS_BUILD_GUI=ON
    -DBUILD_TESTING=OFF`): `chaos`, `libspace-view.a`, `libchaos-simulation.a`
    and `libchaos-interaction.a` built; `ctest -N` reported `Total Tests: 0` and
    no `space-view-test` or `chaos-session-probe` artifact was produced.
  - Focused selectors `geometryDesktopHelperForwardsCore`,
    `roleAdapterColorMapping`, `startupDecoderLegacyParity` and
    `cameraEngineParity` each reported 3 passed at default DPR and at
    `QT_SCALE_FACTOR=2`; complete desktop gate
    (`CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view
    --output-on-failure`) passed 12/12 suites in 511.41 s (`space-view`
    213.77 s, `space-view-dpr2` 244.01 s, `chaos-architecture-guards` 52.91 s)
    with no skips.
  - Clean detached worktree integration check at
    `3a93230199ca7e90383969f7cef8b1b361f6b0c7` with
    `CHAOS_QT_PREFIX=<repo>/build/toolchain/Qt/6.12.1/gcc_64`:
    `INTEGRATION CHECK PASSED`; isolation rows `simulation-qt-free`
    (6 suites), `interaction-qt-free` (3 suites) and `gui-without-tools`
    (2 suites) passed, planned rows skipped.
  - Failure simulations at `3a93230199ca7e90383969f7cef8b1b361f6b0c7`: changing
    `gui-simulation-bridge-link` to `test-only-exception` exited 1 with
    `unapproved-exception target=gui-simulation-bridge-link ... non-test
    target space-view` plus the unsuppressed `forbidden-direct-link
    target=space-view source=src/gui/CMakeLists.txt
    destination=chaos-simulation`; blanking its `approved_by` exited 1 with
    `unapproved-exception ... missing or empty: approved_by` plus the
    unsuppressed link; running the integration sequence in a detached candidate
    without `CHAOS_QT_PREFIX` exited 1 at `gui-without-tools`
    (`BUILD_TESTING=OFF build failed`, `Isolation matrix FAILED`).
  - T1/G1/L1 entry `unknown` fields and story `Unknown` gates re-inspected on
    2026-12-29 and remained blocked; trusted P4 scope passed and protected paths
    stayed unchanged.
- L1 Source Interaction boundary (2026-12-29, initial candidate
  `1a7bd7d94cbf825d04e43282b0b954e24d73a8e8`, final review-patched candidate
  `fb562c115d07955d0cc27f81b406117d43ad18e9`):
  - `tests/architecture/run-local-verification.sh tests/architecture/scopes/1-1-establish-an-independent-model-boundary.json`
    passed at the final candidate (`LOCAL VERIFICATION PASSED`, 128/128 guard
    fixtures, trusted L1 scope). The new fixtures cover private-source and
    exported-public-header reverse model include rejection (`headers: reverse
    model include rejected`, `headers: reverse model public header include
    rejected`) and the live linked source-interaction boundary reader
    compile/run; the live policy check asserts the active module, export root,
    empty value roots, test target and required suite.
  - Fresh Qt-free core gate with `-DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON
    -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`: 12/12 suites passed, including
    `chaos-source-interaction` and `chaos-architecture-guards`.
  - Desktop configure/build (`./src/compile.sh`, then
    `cmake --build build/space-view --parallel 3`) passed; `ctest -N` listed 14
    tests and the iteration selector
    `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` passed
    12/12.
  - Complete desktop gate at `fb562c1`
    (`CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure`)
    passed 14/14 suites in 675.17 s (`space-view` 271.29 s, `space-view-dpr2`
    312.26 s, `chaos-architecture-guards` 89.66 s), with no skips.
  - Clean-candidate integration check at `fb562c1` with
    `CHAOS_QT_PREFIX=<repo>/build/toolchain/Qt/6.12.1/gcc_64`:
    `INTEGRATION CHECK PASSED`; local verification plus isolation rows
    `simulation-qt-free` (7 suites), `interaction-qt-free` (3 suites),
    `source-interaction-qt-free` (1 suite) and `gui-without-tools` (2 suites)
    passed, planned `tools-qt-free` skipped.
  - Protected Simulation/Interaction/GUI sources and tests, `src/config.toml`,
    ticket plans and other ticket artifacts remained unchanged. This record is
    the L1 handoff receipt for L2; the Operator Confirmation recorded in the L1
    result receipt (`story-establish-an-independent-model-boundary-result.md#operator-confirmation`)
    and `70fd64d` accepted the shared root registration, the new public boundary
    and the policy/documentation updates, and the program decision of
    2026-12-31 cleared the L2 start gate. The stale `tests/gui/TESTING.md` count
    was fixed by the G2 retrospective on main (`0b510f4`); no source or test
    defect results from it.

- T1 explicit headless case (2026-12-29, baseline `3c296735ab8a0f81576c610ebedd01143f386a60`):
  - Added optional `CHAOS_BUILD_TOOLS` (default `ON`), the `chaos-tools`
    library (`src/tools/include/chaos/tools/case.h`, `src/tools/internal/case.cpp`),
    the `chaos-headless` CLI (`cli/main.cpp`), `case-test`/`cli-test` suites
    (`chaos-tools-case`, `chaos-tools-cli`), the active `tools-qt-free`
    isolation row, architecture policy updates, the named
    `test-tools-simulation-fixtures` exception and the trusted scope
    `tests/architecture/scopes/1-1-run-one-explicit-headless-case.json`.
  - Qt-free testing-on gate in `build/chaos-headless` (`-DCHAOS_BUILD_GUI=OFF
    -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=ON
    -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`): 13/13 suites passed in 114.47 s,
    including `chaos-tools-case`, `chaos-tools-cli`,
    `chaos-simulation-parameter-definitions-io` and
    `chaos-architecture-guards`.
  - Testing-off gate in `build/chaos-headless-notests` (`-DBUILD_TESTING=OFF`):
    product targets built, `ctest -N` registered 0 tests and no test executable
    was produced; `env -u DISPLAY -u WAYLAND_DISPLAY` reference run exited 0 and
    invalid input exited 2 with empty stdout and `initial.av: invalid-av` on
    stderr.
  - Build matrix checks: GUI-off/Tools-off configured and built 11 suites with
    no Tools artifacts; GUI-on/Tools-off built `chaos` with no Tools artifacts;
    GUI-on/Tools-on built `chaos` and `chaos-headless`.
  - Architecture guard check passed and `test_guards.py` passed 125/125
    fixtures; `isolation_matrix.py --root . --row tools-qt-free` passed
    (product-only build clean, both Tools suites passed).
  - Clean detached worktree snapshot of the T1 working tree: `run-local-verification.sh
    tests/architecture/scopes/1-1-run-one-explicit-headless-case.json` passed
    (`LOCAL VERIFICATION PASSED`; guards, 125/125 fixtures, trusted T1 scope).
  - Final review-patched code candidate `a9236915fb2e025e8fda9a5f1516925855ffed08`
    (after quick-review patch `fix(tools): reject non-finite case observations and refresh receipts`):
    `run-local-verification.sh tests/architecture/scopes/1-1-run-one-explicit-headless-case.json`
    passed (`LOCAL VERIFICATION PASSED`; 125/125 fixtures and trusted T1 scope);
    `run-integration-check.sh` passed (`INTEGRATION CHECK PASSED`; isolation
    rows `simulation-qt-free` 7 suites, `interaction-qt-free` 3 suites,
    `tools-qt-free` 2 suites and `gui-without-tools` 2 suites); desktop gate
    passed 15/15 suites including both DPR variants (677.02 s); Qt-free Tools
    testing-on gate passed 13/13 suites in `build/chaos-headless` (80.59 s);
    testing-off product build and reference/invalid CLI smoke passed, including
    huge finite AV rejection with exit 2; build matrix checks passed. The
    earlier candidate `991a10ddd24b368a1844df05ec4bb8bea4f6fe10` had also passed
    the same full gates before the non-finite-observation patch.
  - Follow-up quick review candidate `9da7b5fc69b66baadc0fc527ff95cd99ddd3801a`
    (patches: CLI output I/O failures exit 2; non-UTF-8 `caseId` rejected with
    `caseId: invalid-utf8`): `run-local-verification.sh
    tests/architecture/scopes/1-1-run-one-explicit-headless-case.json` passed
    (`LOCAL VERIFICATION PASSED`; 125/125 fixtures and trusted T1 scope);
    `run-integration-check.sh` passed (`INTEGRATION CHECK PASSED`; isolation
    rows `simulation-qt-free` 7 suites, `interaction-qt-free` 3 suites,
    `tools-qt-free` 2 suites and `gui-without-tools` 2 suites); desktop gate
    passed 15/15 suites including both DPR variants (682.61 s); Qt-free Tools
    testing-on gate passed 13/13 suites in `build/chaos-headless` (60.16 s);
    testing-off product build and reference/invalid CLI smoke passed, including
    huge finite AV and invalid UTF-8 rejection with exit 2; build matrix checks
    passed.

- G2 presentation switch (2026-12-30, final candidate
  `555b15516c0a1bf2e43ff416d5be30a39a097681`):
  - Local verification: `LOCAL VERIFICATION PASSED` with 125/125 fixtures and
    the G2 trusted scope; Qt-free core gate passed 11/11 in 83.88 s; full
    desktop gate passed 13/13 in 715.03 s.
  - Clean-candidate integration check: `INTEGRATION CHECK PASSED`; isolation
    rows `simulation-qt-free` 7 suites, `interaction-qt-free` 3 suites and
    `gui-without-tools` 2 suites passed; planned rows skipped.
  - Native xcb automated selectors: 12/12 passed sequentially in isolated
    processes; the owner waived separate human native observations for
    unattended execution and unverified human observations are recorded in the
    G2 result.
  - The four G2 production bridge exceptions were retired; the two new named
    test-only exceptions were trimmed to referenced facade headers/symbols.
  - Integration-owner approval for these shared allowlist/inventory changes
    was recorded on 2026-12-30; concurrent mainline edits to these shared files
    are to be resolved preserving both sides during integration.
  - On 2026-12-31 the operator approved the successor scope record
    `tests/architecture/scopes/2-1-route-input-and-paint-through-one-view-follow-up.json`
    covering the orchestrator-owned `deferred-work.md` ledger path while the
    original trusted scope record stayed unchanged; local verification passed
    with 125/125 fixtures and the successor scope check.
  - On 2026-12-31 the operator approved the merged-mainline successor scope
    record
    `tests/architecture/scopes/2-1-route-input-and-paint-through-one-view-merged-follow-up.json`
    based at `6ba8de7` so the merged mainline paths are outside the checked
    range and only the committed G2 follow-up and record-only paths remain;
    local verification passed with 128/128 fixtures and that scope check.

- T3 immutable presets and catalogue (2026-12-31, baseline
  `54e7e14ace72ad5973cc4dd7b8cee14a7e42454e`):
  - Added the Tools public `preset.h` catalogue/store/replay API derived from
    Simulation D1 `parameterDefinitions()`, strict bounded TOML decode and
    canonical export, typed validation/equality, the SQLite pimpl store with
    atomic immutable publication/idempotence/conflict detection, ordered
    get/list/export, consistent backup verification and exact-revision replay.
  - Added internal `preset_catalogue.cpp`, `toml.{h,cpp}`, `preset_model.{h,cpp}`,
    `sqlite_api.h`, `preset_store.cpp` and `preset_replay.cpp`; SQLite discovery
    and linkage are scoped to `chaos-tools` under `CHAOS_BUILD_TOOLS` only.
    Public Tools headers include only `case.h` and standard headers; SQLite,
    parser and runner symbols stay internal.
  - Extended the CLI with `preset` subcommands (`catalogue`, `validate`, `save`,
    `import`, `export`, `get`, `list`, `backup`, `replay`) with deterministic
    JSON reports (`presetReportFormatVersion = 1`), raw canonical TOML export,
    stderr diagnostics and `0`/`2` exits plus replay `1` assertion divergence.
  - Added `preset-test` / required suite `chaos-tools-preset` and extended the
    active `tools-qt-free` row to four Tools suites; `cli-test` covers preset
    CLI reports/schema, fresh-process replay, exit/stream separation, invalid
    documents, idempotence/conflict, read-only, backup/restore and explicit
    ambient-config isolation.
  - Trusted scope: `tests/architecture/scopes/3-1-save-and-replay-immutable-presets.json`.
    Shared allowlist/isolation/inventory and root-document proposals are
    Integration-owned changes; candidate evidence is recorded here and the
    operator/Integration approval remains an explicit handoff action rather
    than fabricated approval. Recovery rehearsal is documented in
    `tests/tools/TESTING.md` and the backup/restore procedure is exercised by
    the suite.
- T2 replay and bounded scenarios (2026-12-31, baseline
  `6ba8de7ad02ce1b63aa988a065997a23a8ea6c4f`):
  - Added the T2 standard-library-only Tools API (`DriveMode`, `FrameHandling`,
    `ContinuousExpectation`, `ExpectedWave`, `ExpectedObservation`,
    `Operation`, `Scenario`, `Batch`, comparison/divergence/operation/scenario/
    batch results, `compare`, `runScenario`, `runBatch`,
    `decodeScenarioBatch`, `replayReportFormatVersion = 1`,
    `scenarioBatchFormatVersion = 1`, limits 256 cases / 2,048 operations),
    split internals (`shared.h`, `case.cpp`, `compare.cpp`, `replay.cpp`,
    `scenario_document.cpp`) and the CLI `--scenario <path>` replay/report path
    with `0`/`1`/`2` exit mapping, deterministic report fields, output-error
    diagnostics, an 8 MiB file cap and error precedence. T1 flags, T1 report
    schema `1` and `case-test`/`cli-test` behavior stayed intact.
  - Added `replay-test` / `chaos-tools-replay`, extended the named
    `test-tools-simulation-fixtures` exception source list to
    `tests/tools/cli-test.cpp` and `tests/tools/replay-test.cpp` while
    preserving T1/T2 approval history, updated the active `tools-qt-free` row
    to three suites, added trusted scope
    `tests/architecture/scopes/2-1-replay-and-compare-bounded-scenarios.json`,
    and documented the API, formats, suites and counts in `TESTING.md`,
    `AGENTS.md` and `tests/tools/TESTING.md`.
  - Thorough review patches at `e77207f258122080ea66ab2c874d05d2c0d4dd94`
    hardened the decoder (64-container nesting limit, early oversize
    `cases`/`operations` rejection before element decoding, `waveCount`
    overflow flag, 8 MiB CLI scenario-file limit), serialized command
    `framesAdvanced`, emitted `output: write-error` on output failure, and
    replaced production-derived expectations with independent impulse-group
    formulas/fixtures while adding phase-gating/restart, full field-order/
    cardinality, metadata, multi-failure, `stop` and typed-enum coverage.
  - Qt-free testing-on gate in `build/chaos-headless` (`-DCHAOS_BUILD_GUI=OFF
    -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=ON
    -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`): 15/15 suites passed in 64.99 s,
    including `chaos-tools-case`, `chaos-tools-cli`, `chaos-tools-replay` and
    `chaos-architecture-guards`.
  - Fresh testing-off product build in `build/chaos-headless-notests-t2-parent`
    (`-DBUILD_TESTING=OFF`): product targets built, `ctest -N` registered 0
    tests; with `DISPLAY`/`WAYLAND_DISPLAY` unset, `--scenario` pass exited 0
    with report on stdout and empty stderr, wrong checkpoint exited 1 with
    report on stdout and empty stderr, and invalid input exited 2 with empty
    stdout and `cases[0].initial.av: invalid-av` on stderr. Directory read
    failures exit 2 with `scenario: read-error` and oversize files with
    `scenario: file-too-large`.
  - `python3 tests/architecture/test_guards.py --root .` passed 128/128
    fixtures. On clean candidate `e77207f258122080ea66ab2c874d05d2c0d4dd94`,
    `run-local-verification.sh
    tests/architecture/scopes/2-1-replay-and-compare-bounded-scenarios.json`
    passed (`LOCAL VERIFICATION PASSED`, trusted T2 scope) and
    `run-integration-check.sh` with `CHAOS_QT_PREFIX` passed (`INTEGRATION
    CHECK PASSED`; isolation rows `simulation-qt-free` 7 suites,
    `interaction-qt-free` 3 suites, `tools-qt-free` 3 suites,
    `source-interaction-qt-free` 1 suite and `gui-without-tools` 2 suites).
  - Desktop configure/build (`./src/compile.sh`, `cmake --build
    build/space-view --parallel 3`) passed; full serial desktop gate
    (`CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view
    --output-on-failure`) passed 17/17 suites in 606.66 s, including
    `space-view` (256.85 s), `space-view-dpr2` (289.85 s) and
    `chaos-architecture-guards` (57.18 s); `src/config.toml` diff against the
    baseline `6ba8de7ad02ce1b63aa988a065997a23a8ea6c4f` stayed clean. Final
    plan/receipt updates are documentation-only after this verified candidate
    and do not rerun the full suite or integration.

- G3 legacy writer removal (2026-12-31, candidate
  `58d6c4903b0061e2478a2831b67e532c8939521c`):
  - Local verification:
    `tests/architecture/run-local-verification.sh tests/architecture/scopes/3-1-remove-legacy-writers-after-parity.json`
    passed (`LOCAL VERIFICATION PASSED`, 130/130 guard fixtures, trusted G3
    scope). `python3 tests/architecture/guard.py check --root .
    --allowlist tests/architecture/allowlist.json` passed with zero production
    GUI→Simulation includes, qualified references, declarations, calls or links.
  - Desktop build and registrations: `./src/compile.sh` and
    `cmake --build build/space-view --parallel 3` built all targets;
    `ctest --test-dir build/space-view -N` listed 16 tests including
    `space-view`, `space-view-dpr2` and the 14 Qt-free tests. The Qt-free
    selector `ctest --test-dir build/space-view -R '^chaos-'
    --output-on-failure` passed 14/14 in 63.43 s (including the architecture
    guard suite).
  - Focused desktop gates at DPR 1 and `QT_SCALE_FACTOR=2` DPR 2 passed for the
    migrated and preserved selectors (adapter-named geometry/role/startup
    checks, `frameDeadlines`, preview/palette/render/popup/input selectors and
    the six G2 session topic selectors). The failed first full offscreen run
    was fixed and every affected selector rerun green before the candidate
    commit; the candidate's clean-candidate integration then ran both offscreen
    desktop DPR suites.
  - Clean-candidate integration at `58d6c4903b0061e2478a2831b67e532c8939521c`:
    `run-integration-check.sh tests/architecture/scopes/3-1-remove-legacy-writers-after-parity.json <candidate>`
    passed (`INTEGRATION CHECK PASSED`) with isolation rows
    `simulation-qt-free` (7 suites), `interaction-qt-free` (3 suites),
    `tools-qt-free` (2 suites), `source-interaction-qt-free` (1 suite) and
    `gui-without-tools` (2 suites, both offscreen DPR desktop suites) clean.
  - Recovery rehearsal in a fresh detached worktree at baseline
    `078fb1d172f781a5a2c604ebbd44d9c9603ede84`: fresh configure/build passed;
    `ctest -R '^chaos-'` passed 14/14 in 59.58 s; 18 focused offscreen selectors
    passed; 12 sequential native xcb selectors passed with
    `LD_LIBRARY_PATH=/home/kriszo/workspaces/chaos-gui/build/toolchain/runtime/usr/lib/x86_64-linux-gnu`
    after the plain xcb launch failed to resolve `libxcb-cursor0` (environment
    runtime-path issue, resolved as recorded in prior native receipts).
    Rehearsal recorded `BASELINE_REHEARSAL_PASSED` and worktree removed.
  - Final candidate native xcb selectors: 15/15 passed sequentially on
    `DISPLAY=:0` with the same runtime `LD_LIBRARY_PATH` (both popups,
    layout/clamping/accessibility/displacement/color/selection, resize
    reachability and the six session topic selectors).
  - `git diff --exit-code 078fb1d172f781a5a2c604ebbd44d9c9603ede84 --
    src/config.toml` is clean. Human visual native observations remain
    unverified; the story result records the owner waiver and unverified human
    observations separately, as required.
  - Integration-owner approval for the shared `tests/architecture/allowlist.json`,
    `tests/architecture/inventory.md` and G3 trusted scope changes remains an
    explicit operator action recorded in the story result; it is not fabricated
    in this unattended run.

- M1 GUI source relocation (2026-12-31, baseline
  `15ce4105dfd45e43dac680df07e1a3631a65f78b`, candidate
  `f8ccdf0`):
  - Moved the nine production desktop sources (`colors`, `emission`,
    `run-controls`, `space-view`, `main`) and four Qt test sources
    (`space-view-test`, `session-driver-test`, `session-input-presentation-test`,
    `session-popup-test`) from `src/` into `src/gui/` with `git mv`; updated only
    `"session-driver.h"` / `"../interaction/internal/{camera,input}.h"` includes,
    `QFINDTESTDATA("../config.toml")` lookups and `src/gui/CMakeLists.txt` source
    lists/comments. `src/config.toml`, launcher/handoff scripts, target names,
    launch/probe locations, selectors, DPR registrations and behavior stayed
    unchanged.
  - Narrowed `gui.source_paths` to `src/gui/**`, updated
    `gui.test_source_paths` and every GUI test-only exception source to the
    moved `src/gui/` paths, and updated live path references in
    `tests/architecture/test_guards.py`; destinations, targets, exports, edges
    and exception triggers stay unchanged.
  - Trusted scope:
    `tests/architecture/scopes/5-1-relocate-gui-sources-with-native-parity.json`
    (base `15ce4105dfd45e43dac680df07e1a3631a65f78b`), covering both old and new
    relocated paths, architecture allowlist/inventory/test_guards/scope paths,
    `tests/gui/TESTING.md`, `PROPOSALS.md` and the parent-owned result,
    deferred-work and operator bookkeeping paths. `tests/gui/TESTING.md`
    documents the relocated owned paths and points at `src/config.toml` staying
    in `src/`; `PROPOSALS.md` carries central-index GUI path proposals.
  - Verification at candidate `f8ccdf0`: `./src/compile.sh` and
    `cmake --build build/space-view --parallel 3` built all targets at existing
    locations; `ctest --test-dir build/space-view -N` listed 17 tests including
    `space-view`, `space-view-dpr2` and 15 Qt-free tests; focused selectors
    `configIndependenceForColors startupDecoderLegacyParity startupDecoderProbeWiring startupBesideExecutableConfig geometryDesktopHelperForwardsCore` passed at DPR 1 and 2 (`7 passed` each); default and explicit-config
    `chaos-session-probe` smokes read the expected settings and left
    `src/config.toml` and the explicit copy byte-identical; offscreen
    `./src/run.sh` launched without error; Qt-free selector passed 15/15 in
    76.24 s; Tools-free fresh build in `build/chaos-gui-m1-notools` built
    `chaos` only with zero tests and no Tools artifacts; 12 sequential native
    xcb selectors passed on `DISPLAY=:0` with the recorded runtime
    `LD_LIBRARY_PATH`.
  - Local verification at clean candidate `f8ccdf0`:
    `tests/architecture/run-local-verification.sh tests/architecture/scopes/5-1-relocate-gui-sources-with-native-parity.json`
    passed (`LOCAL VERIFICATION PASSED`, 130/130 guard fixtures, trusted M1
    scope). Recovery rehearsal in a fresh detached worktree at baseline
    `15ce4105dfd45e43dac680df07e1a3631a65f78b`: fresh configure/build, Qt-free
    selector 15/15 (74.03 s), focused desktop selectors at both DPRs and probe
    smoke passed (`BASELINE_REHEARSAL_PASSED`); worktree removed. Only relocation
    and related path/architecture/documentation changes exist relative to the
    baseline. Human visual native observations remain unverified; the story
    result records the owner waiver separately. The full desktop suite remains
    orchestration-owned and was not run by this dev session; Integration-owner
    approval for shared allowlist/inventory/scope changes remains an explicit
    operator action recorded by the parent workflow.

- Story 16.2 Simulation helper boundary (2027-01-01, baseline
  `6f96fe4b8766f5c5bd65efc26c36d53c568eaaac`, candidate
  `ab0dd015b04de085c5915fd2ca1adfb0d89d9305`):
  - Human owner approval was recorded in the interactive session for the
    Simulation provider and the affected Interaction and Tools consumer owners
    in trusted scope
    `tests/architecture/scopes/16-2-keep-simulation-helpers-internal.json`.
  - Moved geometry and role helper declarations to
    `src/simulation/internal/`, kept `classify` as the public declaration with
    an internal definition in `src/simulation/internal/snapshot.cpp`, and
    preserved all independent Simulation tests and consumer call sites.
  - `python3 tests/architecture/test_guards.py --root .` reported 136 passed,
    0 failed; `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure`
    passed 16/16; `run-local-verification.sh` printed `LOCAL VERIFICATION PASSED`;
    and `run-integration-check.sh <scope> ab0dd01` printed
    `INTEGRATION CHECK PASSED` with all five isolation rows clean and 24
    verified suites (`simulation-qt-free` 7, `interaction-qt-free` 3,
    `tools-qt-free` 4, `source-interaction-qt-free` 1, `gui-without-tools` 9).
  - The full desktop suite remains orchestration-owned and was not run by this
    dev session; the independent medium review reported 0 findings.
