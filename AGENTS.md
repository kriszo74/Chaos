## Communication

- Reply to the user in Hungarian; write documentation in English.
- Ask one question at a time and wait for the answer before asking the next.
- Use English kebab-case for generated file and folder names, and English for artifact metadata (headers, frontmatter); conversational content stays in the working language.

## Project

Chaos is a C++17/Qt 6 Widgets simulation built with CMake. Planning artifacts and tickets live in `_bmad-output/`.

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
- Run the automated suite: `ctest --test-dir build/space-view --output-on-failure` (takes about 8–9 minutes). See `TESTING.md` for the suite roster, direct-run Qt-free topic-suite commands and the Qt-free core gate.
- Qt-free core gate: configure with `-DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON` and run the `chaos-core` CTest command in `TESTING.md` (requires all nine pure behavior suites: six simulation and three interaction, plus the Qt-free `chaos-architecture-guards` fixture suite).
- Architecture/task-scope guards (P1–P2): policy is `tests/architecture/allowlist.json`; run local worktree verification with `tests/architecture/run-local-verification.sh tests/architecture/scopes/<task>.json`, integration candidate with `tests/architecture/run-integration-check.sh <scope>`, and the isolation matrix with `tests/architecture/run-isolation-matrix.sh`. Fixture suite: `python3 tests/architecture/test_guards.py --root .`. Violation inventory, exception owners/triggers and P2 receipt: `tests/architecture/inventory.md`.
- Simulation value isolation (P2): the 13 approved observation values live data-only under `src/simulation/values/include/chaos/simulation/values/`; operations remain under `src/simulation/include/chaos/simulation/` and implementation is private under `src/simulation/internal/`. `chaos-simulation` exports only the operation and value roots; `chaos-interaction` exports the approved value root now and retains it through P3, while P3 removes only the legacy broad `src` root and publishes the Interaction façade with approved value re-exports. The live fixture `tests/architecture/fixtures/current/data_only_value_reader.cpp` proves the value root compiles alone. Do not add operation declarations or private includes to the value closure.
- Simulation core ownership (AD-18): state/lifecycle rules live in `chaos-simulation-state`, owned snapshots/`classify` in `chaos-simulation-snapshot`, and the pure rational schedule in `chaos-simulation-schedule`; shared independent fixtures are in `tests/simulation/fixtures.h` with the mapping documented in `TESTING.md`. The desktop `EmissionClock` remains the only live run owner until G1; the desktop `FrameSchedule` adapter delegates to the core schedule.
- Interaction ownership (AD-18): plain pointer/wheel values and camera policy live in the Qt-free `chaos-interaction` target (`chaos::interaction::Camera` and `InputEngine`), owned by `chaos-interaction-camera` (`camera-test`) and `chaos-interaction-input` (`input-test`). The Qt-free `Session` facade (`src/interaction/session.h`, `src/interaction/session.cpp`) owns startup open, ordered dispatch, coherent `FrameView`, absolute timer/repaint effects and run/frame/generation-keyed wake/paint callbacks, owned by `chaos-interaction-session` (`session-test`) with virtual time and no Qt. `SpaceView` keeps the live Qt gesture handler until G2, and `EmissionClock` remains the desktop's sole live clock/run owner until G1; `cameraEngineParity` in `space-view-test` is the only Qt test consumer of the pure camera API.
- Run one test function: `./build/space-view/space-view-test <function> -platform offscreen`; prefix `QT_SCALE_FACTOR=2` for DPR 2.
- Native GUI checks: `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh`; run the app and native GUI tests sequentially on `DISPLAY=:0`, never concurrently (a competing app window made native widget tests fail).
- For `hitl` stories or gates requiring a person, do not mark the story done while the human check is pending: record the sign-off or an explicit owner waiver in the result or deferred work first.
- Use the repo's own scripts rather than guessed invocations.

## Running the application

- Use `./src/run.sh` to launch Chaos locally or over SSH.
