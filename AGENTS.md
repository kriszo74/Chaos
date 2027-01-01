---
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash); GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

<!-- Verified 2026-12-31 against 52cc640. -->

## Communication

- Reply to the user in Hungarian; write documentation in English.
- Ask one question at a time and wait for the answer before asking the next.
- Use English kebab-case for generated file and folder names, and English for artifact metadata (headers, frontmatter); conversational content stays in the working language.

## Project

Chaos is a C++17/Qt 6 Widgets simulation built with CMake. Planning artifacts and tickets live in `_bmad-output/`.

## Policy

- Feature branches never edit `AGENTS.md`, `TESTING.md`, `REVIEW.md` or `_bmad/custom/rules.toml`; record proposed changes in the story result or deferred-work ledger and leave adjudication and edits to `main`.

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
- Never write generated agent output into the repository root or into `_bmad/`; root policy documents are edited only on `main` by their owning flow. `_bmad/` is managed by the BMad setup flow.
- Reviewing code before finalizing: follow `REVIEW.md`.

## Useful commands

- `uv run _bmad/scripts/knowledge.py --digest` – list installed modules, agents and capabilities.
- For installation status, updates or setup, ask the `bmad` skill instead of running the scripts by hand.

## Tooling

- Python helpers under `_bmad/scripts/` use inline PEP 723 metadata and expect Python >= 3.11. Run them with `uv run <script>`, not a bare `python`.

## Running and verifying

- Configure `build/space-view` and build the app: `./src/compile.sh`; build all targets with `cmake --build build/space-view --parallel 3`.
- While iterating, run the Qt-free selector `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` (the sixteen Qt-free tests, about 1 minute) and focused desktop selectors as needed. On the final code state the full desktop suite runs once: `ctest --test-dir build/space-view --output-on-failure` (25 tests, about 10–13 minutes; 600000 ms timeout, background continuation). In a `bmad-loop` story the orchestrator's `[verify]` owns that single run after the dev session; dev sessions do not run the full desktop suite separately and the result receipt cites the orchestrator verify log/journal. When an epic or story requires per-case or skip evidence, the orchestrator must run the tracked `tests/architecture/verify-full-desktop.sh` and the result receipt must cite the executed verify log and its JUnit/`LastTest.log`/revision artifacts (25 CTest cases and eight QTest suites with zero skips); a configured local policy edit or prose claim is not evidence, and missing or unexecuted evidence blocks acceptance. For manual work outside the loop, run it once before handoff and expect the 600000 ms foreground cap to hand it to background continuation; wait for the harness notification instead of polling. Do not rerun the full suite or integration for receipt-only or documentation-only commits.
- Build options (`CHAOS_BUILD_GUI`, `CHAOS_BUILD_TOOLS`), module boundaries, suite roster, gates and clean-candidate sequence: follow `TESTING.md`; Tools public API and format details: follow `tests/tools/TESTING.md`.
- Architecture/task-scope policy, exceptions and receipts: follow `tests/architecture/allowlist.json` and `tests/architecture/inventory.md`; run `python3 tests/architecture/test_guards.py --root .` for the guard fixture suite.
- A ticket's trusted scope record must list every bookkeeping or policy path the story may touch up front (`_bmad-output/**/deferred-work.md`, the story result file and `.bmad-loop/operator/<ticket>.json`); record any proposed root-doc or rules change in the story result, never in the target document. Adding paths later is rejected as `untrusted-scope-rewrite` and blocks the scope gate.
- Run one test function: `./build/space-view/space-view-test <function> -platform offscreen`; prefix `QT_SCALE_FACTOR=2` for DPR 2.
- Native GUI checks: `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh`; run the app and native GUI tests sequentially on `DISPLAY=:0`, never concurrently (a competing app window made native widget tests fail).
- For `hitl` stories or gates requiring a person, do not mark the story done while the human check is pending: record the sign-off or an explicit owner waiver in the result or deferred work first. An interactive `hitl` story left `built`/`review` must be closed or explicitly accepted before dependent stories resume.
- For an `awaiting-operator` story, perform each `operator_actions` item and record its outcome with evidence (commit, verification result or waiver) under the story's Operator Confirmation before running `bmad-loop confirm`; the tool's boilerplate confirmation line alone is not the record.
- An epic's automatic retrospective may start on its feature branch; after merging, switch to `main` and finish it before the next story starts. Its accepted `AGENTS.md`, `TESTING.md`, `REVIEW.md` or `_bmad/custom/rules.toml` edits apply directly on `main`.
- Use the repo's own scripts rather than guessed invocations.

## Running the application

- Use `./src/run.sh` to launch Chaos locally or over SSH.

## Human testing handoff

- When asking a person to test a change, first run `src/handoff.sh <target-ssh-host-alias>` from the tested worktree with the target SSH host alias (for example `src/handoff.sh developer-laptop`).
- In the human-testing request, include the target run command `~/chaos-portable/run.sh` and the `/tmp/chaos-binary-path` path (the source worktree's recorded `build/space-view/chaos` path).
