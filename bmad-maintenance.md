---
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# BMad maintenance notes

Notes that do not belong in the README.

## Updating

- From inside the agent: ask the BMad Agent to update (for example
  `bmad update`). This is not a shell command; the agent runs
  `npx skills update -p -y` and reconciles `_bmad/`.
- From the CLI: `npx bmad-method update` (the v7 wrapper; keeps pinned refs and
  prints any migrations).
- Or run `npx skills update` directly, then ask the BMad Agent to run
  `bmad setup` so `_bmad/` is reconciled with the updated skills.

After an update, run `bmad status` (CLI: `npx bmad-method status`) to confirm
that `skills-lock.json` and `_bmad/config.toml` are still consistent.

## Automation customizations

- `_bmad/custom/rules.toml`: added `[[rules]]` with
  `id = "facilitate-document-lifecycle"` and `match = "bmad-facilitate"`.
- `opencode.jsonc`: added the project-level `agents.bmad-specialist` subagent
  profile (`mode: "subagent"`).
- `_bmad/custom/bmad-build-auto.toml`: overrides the `quick` review lens to
  read `REVIEW.md` and `TESTING.md`, and appends a `repo-rules` thorough lens
  for the same rules (the bmad-loop review runs through `bmad-build-auto`).
- `.bmad-loop/policy.toml` (local, gitignored): review trigger `always`;
  verify runs the trace gate (`tickets.py trace` on the initiative) and
  `reuse_unchanged = true`; `max_tokens_per_story = 10000000` stays
  warning-only (`session_budget_mode = "warn"`); `session_timeout_min = 240`
  and `command_timeout_min = 45`.

## Current setup

- `AGENTS.md`'s "Running and verifying" section covers the automated suite and
  the Qt-free gate (nine behavior suites plus the `chaos-architecture-guards`
  fixture suite); `TESTING.md` is the single source for the suite roster and
  per-suite commands.
- `REVIEW.md` holds the overlay, popup-control and native X11 check rules;
  `TESTING.md` maps the CTest suites and the `space-view-test.cpp` helpers.
- The automated suite is CTest (`TESTING.md` holds the authoritative suite
  roster); CI is not configured yet (no workflow file).
- AD-18 simulation ownership: geometry and roles keep their S1/S2 suites,
  startup decoding keeps its S3 suite, and S4 adds the state, snapshot and
  schedule owners. Independent shared golden observations live in
  `tests/simulation/fixtures.h` with the published mapping in `TESTING.md`;
  `src/emission.h`/`src/emission.cpp` retain the desktop `FrameSchedule`
  adapter and `EmissionClock` as the sole live run owner until G1.
- AD-18 interaction ownership: I1 introduced the Qt-free `chaos-interaction`
  target (`Camera`, `InputEngine`, plain pointer/wheel values) and its
  `chaos-interaction-camera` and `chaos-interaction-input` pure suites;
  I2 adds the `Session` facade and `chaos-interaction-session` pure suite
  (next bullet). `tests/interaction/input-test.cpp` consumes the S4 fixtures
  (including `../simulation/fixtures.h`) for all four run phases and
  simulation isolation; `SpaceView` keeps the live Qt handlers and
  `cameraEngineParity` is the only Qt parity consumer of the pure camera API.
  Qt retains the residual hit testing, event conversion, drag-threshold
  default, overlay routing/consumption and live camera parity checks.
- P1 architecture/task-scope guards: `tests/architecture/allowlist.json`
  is the integration-owned policy for module paths, targets, direct edges,
  exports, required suites and exceptions (owner/approver/expiry/removal
  trigger). `guard.py` checks graph/configure, resolved headers/closures/refs
  and git scope; `test_guards.py` proves positive/negative fixtures under the
  CTest `chaos-architecture-guards` suite; `inventory.md` records the current
  production bridges and named test-only exceptions assigned to P3/G1–G3;
  `run-local-verification.sh`, `run-integration-check.sh` and
  `run-isolation-matrix.sh` are the tracked invocations.
- P2 Simulation value isolation: approved observation values are data-only
  headers under `src/simulation/values/include/chaos/simulation/values/`
  (`geometry.h`, `roles.h`, `snapshot.h`, `startup.h`); operations remain under
  `src/simulation/include/chaos/simulation/` (`classify` lives in the operation
  `snapshot.h`) and implementation moved to `src/simulation/internal/`.
  `chaos-simulation` exports only the operation and value roots, replacing the
  completed `simulation-broad-src-export` exception. `chaos-interaction`
  includes values in `session.h`, operations only in `session.cpp`, and
  exports `src/simulation/values/include` as an approved value root now and
  retains it through P3; P3 removes only the legacy broad `src` root
  (`interaction-broad-src-export`) while publishing the Interaction façade
  with approved value re-exports. The live value-only reader
  `tests/architecture/fixtures/current/data_only_value_reader.cpp` compiles
  and runs with only the values root; P2 receipt and rollback rehearsal are
  recorded in the story result and `tests/architecture/inventory.md`.
- AD-18 session ownership: I2 adds the Qt-free `Session` facade in
  `src/interaction/session.h`/`session.cpp` (startup open, ordered dispatch,
  `FrameView`, absolute timer/repaint effects and run/frame/generation-keyed
  wake/paint tokens) with the `chaos-interaction-session` virtual-time suite.
  Applied Start/Stop clear in-flight pointer gesture state, rejected and
  unchanged edits preserve pending callbacks, and backward or near-maximum
  monotonic samples keep absolute deadlines anchored and saturated.
  `session-test` consumes the S4 fixtures and session-reachable S0 timing
  cases without sleeps or Qt; the S4 `referenceTrace` starts at AV 0.5 while
  `Session::open` starts at AV 0.0, so the test dispatches `SetAv(0.5)` before
  `Start` and asserts trace states with a +1 revision offset. `SpaceView` and
  `EmissionClock` remain the live desktop owner until G1/G2 and retained Qt
  real-timer/event/paint checks stay in `space-view-test`.
