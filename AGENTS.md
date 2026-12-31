---
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

<!-- Verified 2026-12-31 against 6bed8c8. -->

## Communication

- Reply to the user in Hungarian; write documentation in English.
- Ask one question at a time and wait for the answer before asking the next.
- Use English kebab-case for generated file and folder names, and English for artifact metadata (headers, frontmatter); conversational content stays in the working language.

## Project

Chaos is a C++17/Qt 6 Widgets simulation built with CMake. Planning artifacts and tickets live in `_bmad-output/`.

## Policy

- Feature branches never edit `AGENTS.md`, `TESTING.md`, `REVIEW.md` or `_bmad/custom/rules.toml`; append proposed changes to `PROPOSALS.md` and leave adjudication and edits to `main`.

## BMad-managed repo

This repository is set up with the BMad Method. Use the `bmad` skill for setup, module management, routing, and "what should I do next" questions instead of hand-editing the installation.

- `_bmad/config.toml` is the project config; artifacts go to `_bmad-output/`.
- Personal overrides are in `_bmad/custom/` (`config.user.toml`, `bmad-state.user.toml`) and are not committed.
- Installed skills: regenerate them through the BMad setup flow (`bmad setup`); never edit the installed skill files or `skills-lock.json` by hand.

## Generated / local-only files

These are gitignored and can be regenerated. Don't edit them expecting changes to be committed:

- `.agents/skills/` - installed skills
- `_bmad/scripts/`, `_bmad/method/scripts/`, `_bmad/render/` - generated BMad runtime files
- `_bmad/custom/*.user.toml` - personal config

## Where things live

- Planning artifacts and tickets: `_bmad-output/`.
- Test artifacts (TEA): `_bmad-output/test-artifacts/`, as configured in `_bmad/config.toml` (regenerable, keep uncommitted).
- Never write generated agent output into the repository root or into `_bmad/`; the only root write is appending a proposal entry to `PROPOSALS.md`. `_bmad/` is managed by the BMad setup flow.

## Useful commands

- `uv run _bmad/scripts/knowledge.py --digest` – list installed modules, agents and capabilities.
- For installation status, updates or setup, ask the `bmad` skill instead of running the scripts by hand.

## Tooling

- Python helpers under `_bmad/scripts/` use inline PEP 723 metadata and expect Python >= 3.11. Run them with `uv run <script>`, not a bare `python`.

## Running and verifying

- Configure `build/space-view` and build the app: `./src/compile.sh`; build all targets with `cmake --build build/space-view --parallel 3`.
- While iterating, run the Qt-free selector `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` (the fifteen Qt-free tests, about 1 minute) and focused desktop selectors as needed. On the final code state the full desktop suite runs once: `ctest --test-dir build/space-view --output-on-failure` (17 tests, about 10–13 minutes; 600000 ms timeout, background continuation). In a `bmad-loop` story the orchestrator's `[verify]` owns that single run after the dev session; dev sessions do not run the full desktop suite separately and the result receipt cites the orchestrator verify log/journal. For manual work outside the loop, run it once before handoff and expect the 600000 ms foreground cap to hand it to background continuation; wait for the harness notification instead of polling. Do not rerun the full suite or integration for receipt-only or documentation-only commits.
- `CHAOS_BUILD_GUI` (default `ON`) gates Qt discovery and all GUI targets (`space-view`, `chaos`, `space-view-test`, `chaos-session-probe`). `CHAOS_BUILD_TOOLS` (default `ON`) gates the Qt-free `chaos-tools` library, `chaos-headless` CLI and Tools suites. With `-DCHAOS_BUILD_GUI=OFF`, the standard C++ `chaos-source-interaction`, `chaos-simulation` and `chaos-interaction` libraries and their non-Qt tests remain available; `-DCHAOS_BUILD_TOOLS=OFF` leaves no Tools artifacts or suites. Qt-free tools builds use `-DCHAOS_BUILD_GUI=OFF` (plus `-DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`) with testing on and off.
- `TESTING.md` is the single source for the suite roster, direct-run topic-suite commands, suite ownership, evidence mappings, the Qt-free core gate and the clean-candidate verification sequence. Architecture/task-scope policy lives in `tests/architecture/` (`allowlist.json`, `guard.py`, `test_guards.py`); inventory, exception owners/triggers and P2/P3/L1/T1/T2 receipts are in `tests/architecture/inventory.md`. Run `python3 tests/architecture/test_guards.py --root .` for the guard fixture suite.
- A ticket's trusted scope record must list every orchestrator-owned bookkeeping path up front (`_bmad-output/**/deferred-work.md`, the story result file and `.bmad-loop/operator/<ticket>.json`); adding them later is rejected as `untrusted-scope-rewrite` and blocks the scope gate.
- Module boundaries: `src/source-interaction/{include/chaos/source_interaction,internal}`, `src/simulation/{include,values/include,internal}`, `src/interaction/{include/chaos/interaction,internal}` and `src/tools/{include/chaos/tools,internal}` are the public/internal roots; `src/interaction/include/chaos/interaction/{values.h,input.h,session.h}` is the public façade; `src/source-interaction/include/chaos/source_interaction/boundary.h` is the namespace-only Source Interaction boundary; `src/tools/include/chaos/tools/case.h` is the standard-library-only Tools API (T1 case runtime plus T2 replay/compare/scenario-batch decoding) and `cli/` holds the thin `chaos-headless` executable linking only `chaos-tools`. Do not add operation declarations, policy declarations, internal headers or private includes to the public/value closure. Source Interaction is Qt-free and has no outgoing Chaos dependency.
- Run one test function: `./build/space-view/space-view-test <function> -platform offscreen`; prefix `QT_SCALE_FACTOR=2` for DPR 2.
- Native GUI checks: `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh`; run the app and native GUI tests sequentially on `DISPLAY=:0`, never concurrently (a competing app window made native widget tests fail).
- For `hitl` stories or gates requiring a person, do not mark the story done while the human check is pending: record the sign-off or an explicit owner waiver in the result or deferred work first.
- Use the repo's own scripts rather than guessed invocations.

## Running the application

- Use `./src/run.sh` to launch Chaos locally or over SSH.

## Human testing handoff

- When asking a person to test a change, first run `src/handoff.sh <target-ssh-host-alias>` from the tested worktree with the target SSH host alias (for example `src/handoff.sh developer-laptop`).
- In the human-testing request, include the target run command `~/chaos-portable/run.sh` and the `/tmp/chaos-binary-path` path (the source worktree's recorded `build/space-view/chaos` path).
