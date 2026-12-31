---
id: 1
type: story
title: "Deliver a selectable portable Chaos build for human testing"
parent: ""
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-05", "REQ-06", "REQ-07", "REQ-08", "REQ-09", "REQ-10", "REQ-11", "REQ-12", "REQ-13", "REQ-14", "REQ-15", "REQ-16", "REQ-17", "REQ-18", "REQ-19"]
refined: true
hitl: true
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Deliver a selectable portable Chaos build for human testing

## Description

The owner can test any current Chaos branch on `developer-laptop` without building there. A portable launcher on the target machine asks `ai-laptop` over SSH which worktrees have a built desktop binary, shows `main` and the feature branches with their binary build time, and pulls the chosen binary with its `config.toml`; choosing `main` compiles it on `ai-laptop` first only when `main`'s HEAD commit differs from the commit of the last successful build, and the config is replaced only when the incoming template's key set differs from the existing config's key set. The agent can also push its current worktree's launcher (with the shared config helper it sources), binary and config to the target and record the binary path for an offline target, and the project agent instructions direct the agent to do this whenever it asks for human testing. To make the pulled config effective, the desktop executable reads `config.toml` from its own directory before falling back to the compiled path.

## Requirements

- **REQ-01 — Config beside executable:** WHEN the Chaos desktop executable starts, the application shall resolve `config.toml` from the directory containing the executable when that file exists.
- **REQ-02 — Config fallback:** IF no `config.toml` exists in the executable's directory, THEN the application shall resolve `config.toml` from the compile-time `CHAOS_CONFIG_PATH`.
- **REQ-03 — Existing startup diagnostics:** WHEN the resolved config file is missing, unreadable or invalid, the application shall keep the existing startup diagnostics and default settings.
- **REQ-04 — Portable launch environment:** WHEN the portable launcher starts Chaos, it shall launch the local `chaos` with the bundled `lib`, `runtime` and `plugins` paths and with `DISPLAY=:0` when no display variable is set.
- **REQ-05 — Branch menu:** WHEN the portable launcher starts interactively, it shall query the Chaos worktrees on `ai-laptop` over SSH and list numbered choices for `main` and every named feature branch with a built `build/space-view/chaos`, showing the branch name and the binary build time.
- **REQ-06 — Main selection compiles only on a fresh commit:** WHEN the user selects `main`, the portable launcher shall run the main worktree's `src/compile.sh` on `ai-laptop` only when the main worktree has no successful build record for its current HEAD commit, and then transfer the main worktree's `chaos` and its eligible `config.toml` to `~/chaos-portable/`.
- **REQ-07 — Feature selection copies:** WHEN the user selects a feature branch, the portable launcher shall transfer that worktree's existing `chaos` and its eligible `config.toml` to `~/chaos-portable/` without compiling.
- **REQ-08 — Verified atomic transfer:** WHEN the portable launcher transfers `chaos` or replaces `config.toml`, it shall verify the source and destination SHA-256 checksum and atomically replace the local file.
- **REQ-09 — Launcher is not self-updated:** The portable launcher shall not replace its own `run.sh` during a pull.
- **REQ-10 — Offline ai-laptop fallback:** IF the SSH query or transfer to `ai-laptop` fails, THEN the portable launcher shall start the existing local `chaos` after the connection timeout without waiting for the unreachable host.
- **REQ-11 — Agent handoff push:** WHEN the handoff script is invoked with a target SSH host alias from a worktree, it shall copy that worktree's `src/run-portable.sh` as `run.sh`, its `build/space-view/chaos`, any tracked config-comparison helper `run.sh` sources, and its `src/config.toml` only when the target's config is missing or its key set differs, into `~/chaos-portable/` on the target host.
- **REQ-12 — Binary path record:** WHEN the handoff script runs, it shall write the source worktree's absolute `build/space-view/chaos` path to `/tmp/chaos-binary-path` on `ai-laptop` before attempting the SSH transfer.
- **REQ-13 — Fast handoff failure:** IF the handoff target host is unreachable, THEN the handoff script shall exit non-zero with a clear error within the connection timeout.
- **REQ-14 — Agent human-test trigger:** WHEN an agent requests human testing, `AGENTS.md` shall direct the agent to run `src/handoff.sh` from the tested worktree with the target SSH host alias.
- **REQ-15 — Handoff output:** WHEN the handoff script finishes, it shall print the target run command and the `/tmp/chaos-binary-path` path.
- **REQ-16 — Handoff details in the request:** WHEN an agent requests human testing, `AGENTS.md` shall direct the agent to include the target run command and the `/tmp/chaos-binary-path` path in the request.
- **REQ-17 — Config structural replacement:** WHEN the portable launcher or handoff script considers placing a `config.toml` beside an existing destination `config.toml`, it shall compare the two files' assignment key sets (the keys before `=`, ignoring comments, blank lines and values); IF the key sets are equal, THEN it shall leave the destination `config.toml` untouched; IF the key sets differ or the destination file is missing, THEN it shall replace or install the incoming `config.toml`.
- **REQ-18 — Successful build commit record:** WHEN `src/compile.sh` finishes a desktop build successfully, it shall record the worktree's `git rev-parse HEAD` as the commit of that build beside the built binary; IF the build fails, THEN the previous record shall remain unchanged.
- **REQ-19 — Portable status feedback:** WHEN the portable launcher keeps the existing config, replaces the config, or skips compiling `main` because the build record matches HEAD, it shall print a clear status line stating which of these occurred.

## Invariants & Boundaries

- Binding invariants: none (standalone backlog story).
- Must not change: the `CHAOS_CONFIG_PATH` compile-time path and probe-only `CHAOS_SESSION_PROBE=1` argument/output contract; existing startup parsing, diagnostics and defaults; the development `src/run.sh`; the target `~/chaos-portable/{lib,plugins,runtime}` bundle.
- Out of scope: changing the binary for Qt relocatability or adding a version flag; showing commit data in the branch menu (the menu keeps showing build time only); compiling feature branches; special error handling for a feature worktree without a built binary; host alias and SSH key setup; merging `main` into feature branches; preserving existing config values when the key set changes (the whole file is replaced); schema sidecar files; parsing config values or merging keys in shell.
- Hosts: `developer-laptop` exists now; `developer-desktop` follows later. The operator maintains the SSH aliases and keeps feature branches merged with `main`.
- Human step: the owner runs the interactive menu on the target machine, confirms the selected build launches, that a `main` selection without a new commit skips compiling, and that a config with an unchanged key set survives a pull.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-02, REQ-03 | Place a config with changed startup values beside the executable; then remove it; then place an invalid file there | Beside-file values take effect; without it the compiled `CHAOS_CONFIG_PATH` values take effect; missing or invalid input reports the existing read-error diagnostics and defaults | Automated startup-seam test and existing config tests |
| REQ-04 | Launch `~/chaos-portable/run.sh` on the target with no display variable | Chaos starts using the bundled Qt libraries and plugins, with `DISPLAY=:0` | Manual target check |
| REQ-05 | Run `run.sh` interactively on `developer-laptop` while the worktrees exist | The menu lists numbered `main` and feature-branch choices with branch names and binary build times; no commit data is shown | Manual target check |
| REQ-06 | Choose `main` with a successful build record matching HEAD, then after a fresh commit | First selection skips `src/compile.sh` and reports no new commit; after a fresh commit `src/compile.sh` runs and the updated `chaos` arrives | Automated shell test with stub remote commands plus manual target check |
| REQ-07, REQ-08, REQ-09 | Choose a feature branch with equal and with different config key sets; compare checksums; check `run.sh` mtime | The feature worktree's existing `chaos` arrives byte-identical; an equal-key-set config stays untouched, a different-key-set config arrives atomically after checksum verification; no compile runs; `run.sh` is unchanged | Automated shell test plus manual target check and checksum/mtime inspection |
| REQ-10 | Make `ai-laptop` unreachable and run `run.sh` | The existing local `chaos` starts within the connection timeout | Manual target check |
| REQ-11, REQ-12 | Run the handoff script from a feature worktree with `developer-laptop` reachable, once with equal and once with different target config keys, and once with no target config | `run.sh`, the config helper it sources, and `chaos` arrive in `~/chaos-portable/`; existing config is kept when its key set matches and replaced when it differs or is missing; `/tmp/chaos-binary-path` contains the source worktree's absolute binary path | Automated shell test or manual target check |
| REQ-13 | Run the handoff script with an unreachable target alias | Non-zero exit with a clear error within the connection timeout; `/tmp/chaos-binary-path` still contains the source binary path | Automated shell test or manual check |
| REQ-14 | Read `AGENTS.md` and issue a human-testing request from a worktree | `AGENTS.md` directs the agent to run `src/handoff.sh` with the target alias before sending the request | Document inspection and agent dry run |
| REQ-15 | Run the handoff script against a reachable target | Output shows the target run command and `/tmp/chaos-binary-path` | Automated shell test or manual check |
| REQ-16 | Read `AGENTS.md` and issue a human-testing request after handoff | `AGENTS.md` directs the agent to include the target run command and `/tmp/chaos-binary-path` in the request | Document inspection and agent dry run |
| REQ-17 | Run pull and handoff with config differing only in values/comments, then with an added key, then with a missing destination | Equal key sets leave the destination file untouched; differing key sets or a missing file install the incoming file whole; key extraction ignores comments, blank lines and spaces around keys | Automated shell test fixture matrix |
| REQ-18 | Run `src/compile.sh` successfully, then induce a failed build; inspect the record | The successful build records `git rev-parse HEAD`; the failed build leaves the previous record unchanged | Automated shell test with stubbed compiler or fault injection plus inspection |
| REQ-19 | Run the launcher through the main-skip, config-keep and config-replace paths | Each path prints a status line naming whether the config was kept, replaced, or the `main` build was skipped | Automated shell test capturing stdout/stderr plus manual target check |

Verify: run `./src/compile.sh`, the Qt-free selector `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure`, and `python3 tests/architecture/test_guards.py --root .`; shell-test config key-set comparison and the build-record skip paths; on `developer-laptop`, run `~/chaos-portable/run.sh`, choose `main` twice around a fresh commit, choose a feature branch, and confirm launches with the expected build time and config behavior; run `src/handoff.sh developer-laptop` from a worktree and confirm the delivered files, the helper and `/tmp/chaos-binary-path`.

## References

- source — `src/main.cpp`, startup config read
- source — `src/gui/CMakeLists.txt`, `CHAOS_CONFIG_PATH` compile definition
- source — `src/compile.sh`, desktop build entry
- source — `src/run.sh`, development launcher
- source — `src/run-portable.sh`, portable launcher source
- source — `src/handoff.sh`, agent handoff push
- source — `src/config.toml`, shipped startup configuration
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, desktop launcher and startup file stability
- testing — `TESTING.md`, suites and commands
- instructions — `AGENTS.md`, Running and verifying / human-testing handoff rule

## Notes

- Decision (2026-12-31): The binary is not changed for Qt relocatability or build version; only the config lookup in `src/main.cpp` changes.
- Decision (2026-12-31): Agent push goes through `src/handoff.sh`; user-initiated runs use the portable launcher; both share `src/run-portable.sh`.
- Decision (2026-12-31): `main` is merge/release-only, so selecting `main` compiles on `ai-laptop` via `src/compile.sh` only when the current HEAD differs from the last successful build record; feature selections copy existing binaries without compiling.
- Decision (2026-12-31): The branch menu displays build time only and hides commit data; HEAD inspection is used only to decide whether `main` needs recompiling. Missing-binary handling stays unchanged.
- Decision (2026-12-31): Config replacement compares only the assignment key sets. Equal key sets keep the existing file untouched so local values survive; different key sets or a missing destination install the incoming file whole. The owner never removes keys by hand, so no schema sidecar exists.
- Decision (2026-12-31): `main` build freshness uses a commit record written by `src/compile.sh` after a successful build, compared with `git rev-parse HEAD`; no binary mtime comparison; any fresh commit runs `compile.sh` and lets CMake decide the actual relink; a missing record triggers one compile.
- Decision (2026-12-31): The config comparison lives in one shared helper used by both the portable launcher and the handoff script, and handoff transfers that helper so the target launcher can source it.
- Decision (2026-12-31): The portable launcher prints status lines for config kept/replaced and for a skipped `main` compile.
- Decision (2026-12-31): The operator merges `main` into the feature branches and rebuilds them so their binaries read the adjacent `config.toml`.
- Decision (2026-12-31): `/tmp/chaos-binary-path` is a pointer file in `ai-laptop`'s `/tmp`; the binary itself is sent over SSH from the worktree's `build/space-view/chaos`.
- Decision (2026-12-31): `AGENTS.md` gains a human-testing handoff rule naming `src/handoff.sh`, the target SSH alias, the target run command, and `/tmp/chaos-binary-path`.
