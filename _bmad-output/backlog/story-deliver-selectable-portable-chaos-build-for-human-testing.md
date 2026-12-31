---
id: 1
type: story
title: "Deliver a selectable portable Chaos build for human testing"
parent: ""
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-05", "REQ-06", "REQ-07", "REQ-08", "REQ-09", "REQ-10", "REQ-11", "REQ-12", "REQ-13", "REQ-14", "REQ-15", "REQ-16"]
refined: true
hitl: true
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Deliver a selectable portable Chaos build for human testing

## Description

The owner can test any current Chaos branch on `developer-laptop` without building there. A portable launcher on the target machine asks `ai-laptop` over SSH which worktrees have a built desktop binary, shows `main` and the feature branches with their binary build time, and pulls the chosen binary with its `config.toml`; choosing `main` compiles it on `ai-laptop` first. The agent can also push its current worktree's launcher, binary and config to the target and record the binary path for an offline target, and the project agent instructions direct the agent to do this whenever it asks for human testing. To make the pulled config effective, the desktop executable reads `config.toml` from its own directory before falling back to the compiled path.

## Requirements

- **REQ-01 — Config beside executable:** WHEN the Chaos desktop executable starts, the application shall resolve `config.toml` from the directory containing the executable when that file exists.
- **REQ-02 — Config fallback:** IF no `config.toml` exists in the executable's directory, THEN the application shall resolve `config.toml` from the compile-time `CHAOS_CONFIG_PATH`.
- **REQ-03 — Existing startup diagnostics:** WHEN the resolved config file is missing, unreadable or invalid, the application shall keep the existing startup diagnostics and default settings.
- **REQ-04 — Portable launch environment:** WHEN the portable launcher starts Chaos, it shall launch the local `chaos` with the bundled `lib`, `runtime` and `plugins` paths and with `DISPLAY=:0` when no display variable is set.
- **REQ-05 — Branch menu:** WHEN the portable launcher starts interactively, it shall query the Chaos worktrees on `ai-laptop` over SSH and list numbered choices for `main` and every named feature branch with a built `build/space-view/chaos`, showing the branch name and the binary build time.
- **REQ-06 — Main selection compiles:** WHEN the user selects `main`, the portable launcher shall run the main worktree's `src/compile.sh` on `ai-laptop` before transferring the main worktree's `chaos` and `config.toml` to `~/chaos-portable/`.
- **REQ-07 — Feature selection copies:** WHEN the user selects a feature branch, the portable launcher shall transfer that worktree's existing `chaos` and `config.toml` to `~/chaos-portable/` without compiling.
- **REQ-08 — Verified atomic transfer:** WHEN the portable launcher transfers `chaos` or `config.toml`, it shall verify the source and destination SHA-256 checksum and atomically replace the local file.
- **REQ-09 — Launcher is not self-updated:** The portable launcher shall not replace its own `run.sh` during a pull.
- **REQ-10 — Offline ai-laptop fallback:** IF the SSH query or transfer to `ai-laptop` fails, THEN the portable launcher shall start the existing local `chaos` after the connection timeout without waiting for the unreachable host.
- **REQ-11 — Agent handoff push:** WHEN the handoff script is invoked with a target SSH host alias from a worktree, it shall copy that worktree's `src/run-portable.sh` as `run.sh`, its `build/space-view/chaos`, and its `src/config.toml` into `~/chaos-portable/` on the target host.
- **REQ-12 — Binary path record:** WHEN the handoff script runs, it shall write the source worktree's absolute `build/space-view/chaos` path to `/tmp/chaos-binary-path` on `ai-laptop` before attempting the SSH transfer.
- **REQ-13 — Fast handoff failure:** IF the handoff target host is unreachable, THEN the handoff script shall exit non-zero with a clear error within the connection timeout.
- **REQ-14 — Agent human-test trigger:** WHEN an agent requests human testing, `AGENTS.md` shall direct the agent to run `src/handoff.sh` from the tested worktree with the target SSH host alias.
- **REQ-15 — Handoff output:** WHEN the handoff script finishes, it shall print the target run command and the `/tmp/chaos-binary-path` path.
- **REQ-16 — Handoff details in the request:** WHEN an agent requests human testing, `AGENTS.md` shall direct the agent to include the target run command and the `/tmp/chaos-binary-path` path in the request.

## Invariants & Boundaries

- Binding invariants: none (standalone backlog story).
- Must not change: the `CHAOS_CONFIG_PATH` compile-time path and probe-only `CHAOS_SESSION_PROBE=1` argument/output contract; existing startup parsing, diagnostics and defaults; the development `src/run.sh`; the target `~/chaos-portable/{lib,plugins,runtime}` bundle.
- Out of scope: changing the binary for Qt relocatability or adding a version flag; commit inspection in the branch menu; compiling feature branches; special error handling for a feature worktree without a built binary; host alias and SSH key setup; merging `main` into feature branches.
- Hosts: `developer-laptop` exists now; `developer-desktop` follows later. The operator maintains the SSH aliases and keeps feature branches merged with `main`.
- Human step: the owner runs the interactive menu on the target machine and confirms the selected build launches.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-02, REQ-03 | Place a config with changed startup values beside the executable; then remove it; then place an invalid file there | Beside-file values take effect; without it the compiled `CHAOS_CONFIG_PATH` values take effect; missing or invalid input reports the existing read-error diagnostics and defaults | Automated startup-seam test and existing config tests |
| REQ-04 | Launch `~/chaos-portable/run.sh` on the target with no display variable | Chaos starts using the bundled Qt libraries and plugins, with `DISPLAY=:0` | Manual target check |
| REQ-05 | Run `run.sh` interactively on `developer-laptop` while the worktrees exist | The menu lists numbered `main` and feature-branch choices with branch names and binary build times; no commit data is shown | Manual target check |
| REQ-06 | Choose `main` in the menu | `src/compile.sh` runs in the main worktree on `ai-laptop`; the updated `chaos` and `config.toml` arrive in `~/chaos-portable/` | Manual target check plus destination checksum comparison |
| REQ-07, REQ-08, REQ-09 | Choose a feature branch; compare checksums; check `run.sh` mtime | The feature worktree's existing `chaos` and `config.toml` arrive byte-identical; no compile runs; `run.sh` is unchanged | Manual target check plus checksum and mtime inspection |
| REQ-10 | Make `ai-laptop` unreachable and run `run.sh` | The existing local `chaos` starts within the connection timeout | Manual target check |
| REQ-11, REQ-12 | Run the handoff script from a feature worktree with `developer-laptop` reachable | `run.sh`, `chaos` and `config.toml` arrive in `~/chaos-portable/`; `/tmp/chaos-binary-path` contains the source worktree's absolute binary path | Automated shell test or manual target check |
| REQ-13 | Run the handoff script with an unreachable target alias | Non-zero exit with a clear error within the connection timeout; `/tmp/chaos-binary-path` still contains the source binary path | Automated shell test or manual check |
| REQ-14 | Read `AGENTS.md` and issue a human-testing request from a worktree | `AGENTS.md` directs the agent to run `src/handoff.sh` with the target alias before sending the request | Document inspection and agent dry run |
| REQ-15 | Run the handoff script against a reachable target | Output shows the target run command and `/tmp/chaos-binary-path` | Automated shell test or manual check |
| REQ-16 | Read `AGENTS.md` and issue a human-testing request after handoff | `AGENTS.md` directs the agent to include the target run command and `/tmp/chaos-binary-path` in the request | Document inspection and agent dry run |

Verify: run `./src/compile.sh`, the Qt-free selector `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure`, and `python3 tests/architecture/test_guards.py --root .`; on `developer-laptop`, run `~/chaos-portable/run.sh`, choose `main` and then a feature branch, and confirm each launches with the expected build time; run `src/handoff.sh developer-laptop` from a worktree and confirm the three files and `/tmp/chaos-binary-path`.

## References

- source — `src/main.cpp`, startup config read
- source — `src/gui/CMakeLists.txt`, `CHAOS_CONFIG_PATH` compile definition
- source — `src/compile.sh`, desktop build entry
- source — `src/run.sh`, development launcher
- source — `src/config.toml`, shipped startup configuration
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, desktop launcher and startup file stability
- testing — `TESTING.md`, suites and commands
- instructions — `AGENTS.md`, Running and verifying / human-testing handoff rule

## Notes

- Decision (2026-12-31): The binary is not changed for Qt relocatability or build version; only the config lookup in `src/main.cpp` changes.
- Decision (2026-12-31): Agent push goes through `src/handoff.sh`; user-initiated runs use the portable launcher; both share `src/run-portable.sh`.
- Decision (2026-12-31): `main` is merge/release-only, so selecting `main` compiles on `ai-laptop` via `src/compile.sh`; feature selections copy existing binaries without compiling.
- Decision (2026-12-31): The branch menu uses build time only and needs no commit inspection or missing-binary handling.
- Decision (2026-12-31): The operator merges `main` into the feature branches and rebuilds them so their binaries read the adjacent `config.toml`.
- Decision (2026-12-31): `/tmp/chaos-binary-path` is a pointer file in `ai-laptop`'s `/tmp`; the binary itself is sent over SSH from the worktree's `build/space-view/chaos`.
- Decision (2026-12-31): `AGENTS.md` gains a human-testing handoff rule naming `src/handoff.sh`, the target SSH alias, the target run command, and `/tmp/chaos-binary-path`.
