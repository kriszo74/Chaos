---
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Proposals

Feature branches never edit `AGENTS.md`, `TESTING.md`, `REVIEW.md` or `_bmad/custom/rules.toml`. Record proposed changes here; `main` adjudicates them with the owning agent and applies accepted edits only on `main`. Use the `Other` section for a new or unlisted file.

## Rules

- On a feature branch, append one entry under the matching target section; use `Other` for a new or unlisted file. Do not edit the target document.
- One entry per proposed change: state the exact change or wording, the evidence or trigger (ticket, path, observed mistake, command), and the source branch/ticket.
- Do not delete or rewrite existing entries; only `main` adjudication edits this file. Resolve merge conflicts by keeping every pending entry.
- On `main`, the owning agent below reviews each pending entry, applies accepted changes to the target document, and removes the entry in the same commit; record accepted and rejected decisions with reasons in that commit message. Unknown or conflicting proposals stay pending for the owner to settle.
- A proposal entry is not documentation: never cite `PROPOSALS.md` as the source of a suite roster, command or review rule until it is applied to the target document.

## Adjudication owners

| Target | Owner on `main` |
| --- | --- |
| `AGENTS.md` | `bmad-project-context` |
| `TESTING.md` | Integration |
| `REVIEW.md` | `bmad-retrospective` |
| `_bmad/custom/rules.toml` | `bmad-customize` |
| Other / new file | Main adjudicator chooses the owning agent for that file (for example `bmad-project-context`, `bmad-retrospective`, `bmad-customize`) |

## AGENTS.md proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

- **feature/tools / 3.1 save-and-replay-immutable-presets** — Update the Qt-free roster count from fifteen to sixteen tests and add the Tools `chaos-tools-preset` suite (`preset-test`): `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` now runs sixteen Qt-free tests; the full desktop roster is eighteen (two offscreen Qt suites plus sixteen Qt-free tests). When `CHAOS_BUILD_TOOLS=ON`, Tools builds require a system SQLite 3 library (either the `SQLite3` CMake package/development files or the runtime `libsqlite3.so.0` fallback located in `src/tools/CMakeLists.txt`); `CHAOS_BUILD_TOOLS=OFF` still configures and builds without SQLite or preset parser artifacts. Evidence: `src/tools/CMakeLists.txt`, `tests/tools/CMakeLists.txt`, `tests/tools/TESTING.md`, story 3.1 result.

## TESTING.md proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

- **feature/gui 5.1 (relocate GUI sources with native parity)** — Update the central-index GUI path references from `src/main.cpp`, `src/space-view-test.cpp`, `src/session-*.cpp` to `src/gui/main.cpp`, `src/gui/space-view-test.cpp` and `src/gui/session-*.cpp` throughout the desktop suite roster, GUI guide entry, test-file layout, ownership/hotspot map and conventions. Evidence: story 5.1 moved the nine production desktop sources and four Qt test sources into `src/gui/` with only path-only include/CMake/test-data updates; `tests/gui/TESTING.md` now documents the relocated owned paths while launcher scripts and `src/config.toml` stay in `src/`.

- **feature/tools / 3.1 save-and-replay-immutable-presets** — Update `TESTING.md` build options, suite roster and Tools guide line: the Qt-free roster is sixteen tests (nine behavior suites, `chaos-source-interaction`, `chaos-simulation-parameter-definitions-io`, `chaos-tools-case`, `chaos-tools-cli`, `chaos-tools-replay`, `chaos-tools-preset` and `chaos-architecture-guards`); the full desktop suite is eighteen tests. Add table row `preset-test` / `chaos-tools-preset` (`tests/tools/preset-test.cpp`: catalogue vs independent D1 expectations, strict TOML/record validation, typed round-trip, immutable store idempotence/conflict, mid-publication rollback trigger, reopen/read-only, backup/restore, exact-revision replay and public-only consumer compilation). Document that a Tools-enabled build requires SQLite 3 (`SQLite3` package or versioned `libsqlite3.so.0` runtime fallback) while Tools-off requires no SQLite/preset artifacts, and update the `tools-qt-free` isolation row to four Tools suites (`chaos-tools-case`, `chaos-tools-cli`, `chaos-tools-replay`, `chaos-tools-preset`). Evidence: `tests/tools/TESTING.md`, `tests/architecture/isolation-matrix.json`, `src/tools/CMakeLists.txt`, story 3.1 result.

## REVIEW.md proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

## `_bmad/custom/rules.toml` proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

## Other proposals

<!-- New or unlisted file: append pending entries here as: `- **<branch/ticket>** — <new file or unlisted target, proposed change + evidence>.` -->

- **feature/gui 5.1 (relocate GUI sources with native parity)** — `tests/simulation/TESTING.md` line 93 still names `src/space-view-test.cpp` as the location of the retained Qt legacy adapter checks (`geometryDesktopHelperForwardsCore`, `roleAdapterColorMapping`, `startupDecoderLegacyParity`, `startupDecoderProbeWiring`); update that GUI-owned path reference to `src/gui/space-view-test.cpp` on `main` (the Simulation guide is not edited from this GUI feature branch). Evidence: story 5.1 relocated `space-view-test.cpp` into `src/gui/` and updated `tests/gui/TESTING.md` and the architecture allowlist paths accordingly.
