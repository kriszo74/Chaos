<!-- Verified 2026-12-24 against 96eefb7. -->

## Communication

- Reply to the user in Hungarian; write documentation in English.
- Ask one question at a time and wait for the answer before asking the next.
- Use English kebab-case for generated file and folder names, and English for artifact metadata (headers, frontmatter); conversational content stays in the working language.

## Project

Chaos is a C++17/Qt 6 Widgets simulation built with CMake. Planning artifacts and tickets live in `_bmad-output/`.

## Policy

- Never run git write operations (commit, push, branch, merge, …) yourself; the user reviews the changes in VS Code and commits. Read-only git commands (`status`, `diff`, `log`) are fine.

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
- Never write agent output into the repository root or into `_bmad/`: `_bmad/` is managed by the BMad setup flow.

## Useful commands

- `uv run _bmad/scripts/knowledge.py --digest` – list installed modules, agents and capabilities.
- For installation status, updates or setup, ask the `bmad` skill instead of running the scripts by hand.

## Tooling

- Python helpers under `_bmad/scripts/` use inline PEP 723 metadata and expect Python >= 3.11. Run them with `uv run <script>`, not a bare `python`.

## Running and verifying

- Configure `build/space-view` and build the app: `./src/compile.sh`.
- Build all targets, including tests: `cmake --build build/space-view --parallel 3`.
- Run the automated suite: `ctest --test-dir build/space-view --output-on-failure` (runs the default and DPR 2 offscreen Qt test cases).
- Run one test function: `./build/space-view/space-view-test <function> -platform offscreen`; prefix `QT_SCALE_FACTOR=2` for DPR 2.
- Native GUI checks: `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh`; run the app and native GUI tests sequentially on `DISPLAY=:0`, never concurrently (a competing app window made native widget tests fail).
- Use the repo's own scripts rather than guessed invocations.

## Running the application

- Use `./src/run.sh` to launch Chaos locally or over SSH.
