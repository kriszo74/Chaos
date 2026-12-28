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

- `AGENTS.md` was verified at anchor `aba43df` (2026-12-27); its "Running and
  verifying" section covers the Qt-free CTest suites and gate.
- `REVIEW.md` holds the overlay, popup-control and native X11 check rules;
  `TESTING.md` maps the CTest suites and the `space-view-test.cpp` helpers.
- The automated suite is CTest (`chaos-simulation` Qt-free geometry suite
  owned by `tests/simulation/geometry-test.cpp`, `chaos-simulation-roles`
  Qt-free role suite owned by `tests/simulation/roles-test.cpp`,
  `chaos-simulation-startup` Qt-free startup-decoder suite owned by
  `tests/simulation/startup-test.cpp`, `chaos-simulation-schedule` pure
  cadence suite owned by `tests/simulation/schedule-test.cpp`,
  `chaos-simulation-state` lifecycle/command suite owned by
  `tests/simulation/state-test.cpp`, `chaos-simulation-snapshot` owned
  snapshot/`classify` suite owned by `tests/simulation/snapshot-test.cpp`,
  `space-view` default and `space-view-dpr2` offscreen targets); CI is not
  configured yet (no workflow file).
- AD-18 simulation ownership: geometry and roles keep their S1/S2 suites,
  startup decoding keeps its S3 suite, and S4 adds the state, snapshot and
  schedule owners. Independent shared golden observations live in
  `tests/simulation/fixtures.h` with the published mapping in `TESTING.md`;
  `src/emission.h`/`src/emission.cpp` retain the desktop `FrameSchedule`
  adapter and `EmissionClock` as the sole live run owner until G1.
