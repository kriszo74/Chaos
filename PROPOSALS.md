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
- **feature/gui story 4.1** — In `## Where things live` / `## Running and verifying`, replace the single desktop Qt executable wording with the split roster: four separately compiled QTest executables `gui-rendering-test`, `gui-input-test`, `gui-popup-test` and `gui-run-lifecycle-test` built from `src/gui/gui-{rendering,input,popup,run-lifecycle}-test.cpp` plus shared test-only `src/gui/gui-test-support.h`; the `space-view-test` target is a thin selector dispatcher that preserves `./build/space-view/space-view-test <function> -platform offscreen`, `-functions`, `QT_SCALE_FACTOR=2` and config/probe behavior; CTest registers `space-view-{rendering,input,popup,run-lifecycle}{,-dpr2}` (8 topic cases) plus `space-view-dispatcher` (1 dispatcher compatibility case) with `desktop-display` locks and an added `clock` lock on run-lifecycle only, so the full desktop suite has 25 registrations (8 topic + 1 dispatcher + 16 Qt-free) instead of 18, and `ctest --test-dir build/space-view -R '^chaos-'` remains 16/16. Evidence: story plan 4.1 `_bmad-output/program-chaos-simulation/tickets/initiative-gui/tickets/epic-test-optimization/tickets/story-optimize-cross-module-test-coverage-and-execution.md`; focused DPR1/DPR2 selector, topic `-functions` and selector-preservation checks; `tests/gui/TESTING.md`. Do not state a new full-suite runtime until the orchestrator verify measures it.

## TESTING.md proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->
- **feature/gui story 4.1** — Update the desktop GUI roster and commands in `## Build options`, `## Suites and commands`, `## Test file layout`, `## Ownership and hotspot map` and `## Conventions`: replace `space-view-test` as the registered desktop QTest executable (`space-view`/`space-view-dpr2`) with four topic executables and eight topic CTest cases `space-view-{rendering,input,popup,run-lifecycle}{,-dpr2}` at both DPRs plus `space-view-dispatcher`; all nine GUI cases lock `desktop-display` and only run-lifecycle adds `clock`; retain `space-view-test` only as the compatibility dispatcher over `gui-{rendering,input,popup,run-lifecycle}-test`; document shared test-only `src/gui/gui-test-support.h` (anonymous-namespace helpers, no test bodies, no internal Interaction headers), `src/gui/gui-rendering-test.cpp`, `src/gui/gui-input-test.cpp` (only internal camera/input include and `cameraEngineParity`), `src/gui/gui-popup-test.cpp`, `src/gui/gui-run-lifecycle-test.cpp`, `src/gui/space-view-test-dispatch.cpp` and `src/gui/dispatcher-compat-test.sh`; update the GUI guide file list and ownership row from `src/gui/space-view-test.cpp` to the four topic sources; record the seven retired duplicate selectors (`geometryDerivation`, `resolutionCadenceGeometry`, `frameDeadlines`, `configuration`, `previewConfiguration`, `startupResolutionAndAlternatingConfiguration`, `complementaryDisplayImpulseRendering`) with their passing Qt-free/retained replacements (`geometry-test`, `schedule-test` plus retained real-timer checks, `startup-test`, `roles-test`, `geometryDesktopHelperForwardsCore`, `phaseImpulseRenderingAndOmission`); keep the 16 Qt-free registrations once per configuration and the full desktop suite (now 25 registrations: 8 topic + 1 dispatcher + 16 Qt-free) orchestrator-owned on the final state. Evidence: story 4.1 plan; `src/gui/CMakeLists.txt`; `tests/architecture/isolation-matrix.json` GUI row; `tests/gui/TESTING.md`.

## REVIEW.md proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

## `_bmad/custom/rules.toml` proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

## Other proposals

<!-- New or unlisted file: append pending entries here as: `- **<branch/ticket>** — <new file or unlisted target, proposed change + evidence>.` -->
- **feature/gui story 4.1** — `tests/simulation/TESTING.md` (Simulation-owned), stale line 93: `Retained Qt legacy adapter/render checks (geometryDesktopHelperForwardsCore, roleAdapterColorMapping, startupDecoderLegacyParity, startupDecoderProbeWiring) stay in src/gui/space-view-test.cpp under the GUI guide.` Update to: `Retained Qt legacy adapter/render checks geometryDesktopHelperForwardsCore and roleAdapterColorMapping live in src/gui/gui-rendering-test.cpp (gui-rendering-test); startupDecoderLegacyParity and startupDecoderProbeWiring live in src/gui/gui-run-lifecycle-test.cpp (gui-run-lifecycle-test), under the GUI guide; src/gui/space-view-test.cpp is retired and space-view-test is only the compatibility dispatcher.` Evidence: story 4.1 split; `tests/gui/TESTING.md`.
- **feature/gui story 4.1** — `tests/interaction/TESTING.md` (Interaction-owned), stale Qt-residual references: line 51 `space-view-test` popup checks -> `gui-popup-test` and `gui-run-lifecycle-test` topic checks (with `space-view-test` only as compatibility dispatcher); line 59 `Real timer deadlines and delayed rendering remain in space-view-test (frameDeadlines, delayedRendering, timing-mode checks)` -> `Pure schedule deadlines are owned by schedule-test (chaos-simulation-schedule); retained real timer deadlines and delayed rendering remain in gui-run-lifecycle-test (delayedRendering, timing-mode checks), with frameDeadlines retired`; lines 61-64 `space-view-test` -> split topic executables (`gui-run-lifecycle-test` for timers/lifecycle/startup, `gui-input-test` for live gestures and `cameraEngineParity`, `gui-popup-test` for popups, dispatcher only for selector compatibility); line 71 `space-view-test` -> the split desktop topic suites under the GUI guide. Evidence: story 4.1 split and retired-selector replacements; `tests/gui/TESTING.md`.
