---
title: "Deliver a selectable portable Chaos build for human testing"
ticket: 1
status: built
interactive: true
review: medium
review_model: "default host subagents (general)"
baseline_revision: "6ba8de7ad02ce1b63aa988a065997a23a8ea6c4f"
created: "2026-12-31"
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Deliver a selectable portable Chaos build for human testing

Implemented the executable-adjacent `config.toml` lookup, the tracked portable launcher (`src/run-portable.sh`, copied as `run.sh`), the agent handoff script (`src/handoff.sh`), the human-testing rule in `AGENTS.md`, and the startup-seam test in `src/space-view-test.cpp`. Status stays `built`, not `done`: the manual target check is pending.

## Verification & AC Proof

| ID | Implementation (file:line) | Executed Test / Command | Observed Result |
| --- | --- | --- | --- |
| REQ-01 | `src/main.cpp:19-22` | `./build/space-view/space-view-test startupBesideExecutableConfig startupDecoderProbeWiring -platform offscreen`; same focused test with `QT_SCALE_FACTOR=2` | Beside-executable `config.toml` values took effect (`slowdown`, preview 5, resolution 10, alternating/complementary true); focused test passed at both DPRs. |
| REQ-02 | `src/main.cpp:18-22` | same focused tests; full suite `ctest --test-dir build/space-view --output-on-failure` | With no beside file, the probe loaded the compiled `CHAOS_CONFIG_PATH` shipped values; full suite 16/16 passed. |
| REQ-03 | `src/main.cpp:26-44` config read unchanged; `src/emission.cpp:45-56`, `src/interaction/internal/session.cpp:396-409` unchanged | focused `startupBesideExecutableConfig`; Qt-free `chaos-simulation-startup`, `chaos-interaction-session` in selector/full suite | Invalid beside file produced parser defaults, not the compiled path values; partial read-error probe produced defaults; existing config/startup suites passed. |
| REQ-04 | `src/run-portable.sh:14-26` | ad-hoc `/tmp/opencode/test-portable-harness.sh` with fake local `chaos` observing env/args | Observed `DISPLAY=:0` with no display set, `LD_LIBRARY_PATH=$HERE/lib:$HERE/runtime:...`, `QT_PLUGIN_PATH=$HERE/plugins`, `QT_QPA_PLATFORM_PLUGIN_PATH=$HERE/plugins/platforms`; manual target launch NOT VERIFIED (HITL pending). |
| REQ-05 | `src/run-portable.sh:35-67, 121-158` | shell harness against a real temp git repo with `main`, `feature/demo`, `feature/nobin` and a detached worktree; real SSH query from `developer-laptop` to `ai-laptop` | Menu showed numbered `main` and `feature/demo` with formatted binary build time, omitted the binary-less feature worktree and detached worktree; real remote `git worktree list --porcelain` query returned ai-laptop worktrees. Manual interactive menu on target NOT VERIFIED. |
| REQ-06 | `src/run-portable.sh:168-176` | shell harness selecting `main`; real `src/handoff.sh developer-laptop` transfer | Selecting `main` created the fake remote compile marker, transferred the recompiled binary and `config.toml`, and launched the compiled build; manual target compile check NOT VERIFIED. |
| REQ-07 | `src/run-portable.sh:168-181` | shell harness selecting `feature/demo` | Feature selection transferred `chaos` and `config.toml` byte-identically and did not run compile; manual target feature-selection check NOT VERIFIED. |
| REQ-08 | `src/run-portable.sh:70-119` | shell harness feature/main pulls and `FAKE_SCP_CORRUPT=1`; real handoff target `sha256sum` comparison | Source and staged destination SHA-256 matched before atomic `mv`; corrupt transfer reported checksum mismatch and left existing local files unchanged; real handoff target hashes matched source. |
| REQ-09 | `src/run-portable.sh:110-120` | shell harness `cmp -s "$PORTABLE/run.sh" src/run-portable.sh` after pulls | Launcher `run.sh` was unchanged after feature and main pulls. |
| REQ-10 | `src/run-portable.sh:5-10, 124-127, 177-179` | shell harness `FAKE_SSH_FAIL=1` interactive query and checksum-mismatch transfer | Query failure printed `Cannot reach ai-laptop; starting the existing local Chaos.` and launched existing local binary; SSH options include `ConnectTimeout=5` and `BatchMode=yes`; real unreachable-target timing NOT VERIFIED. |
| REQ-11 | `src/handoff.sh:17-53` | real `src/handoff.sh developer-laptop`; shell harness success path | Target `~/chaos-portable/` received `run.sh` from `src/run-portable.sh`, `chaos`, and `config.toml`; SHA-256 values on target matched source; target files executable. |
| REQ-12 | `src/handoff.sh:19` | real `src/handoff.sh developer-laptop`; harness unreachable path | `/tmp/chaos-binary-path` contained `/home/kriszo/workspaces/Chaos/build/space-view/chaos`; it was written before the SSH transfer and retained on failure. |
| REQ-13 | `src/handoff.sh:27-39` | shell harness `FAKE_SSH_FAIL=1 src/handoff.sh unreachable-host` | Exited non-zero with `target unreachable-host is unreachable.`; `/tmp/chaos-binary-path` still held the source binary path; invocation logs included `ConnectTimeout=5`. |
| REQ-14 | `AGENTS.md:62-65` | document inspection | `AGENTS.md` directs running `src/handoff.sh <target-ssh-host-alias>` from the tested worktree with the target alias before human testing. |
| REQ-15 | `src/handoff.sh:55-57` | real `src/handoff.sh developer-laptop`; harness output assertions | Printed `Target run command: ~/chaos-portable/run.sh` and `Binary path record: /tmp/chaos-binary-path -> <source binary path>`. |
| REQ-16 | `AGENTS.md:65` | document inspection | `AGENTS.md` directs including the target run command `~/chaos-portable/run.sh` and the `/tmp/chaos-binary-path` path in the request. |
| Must not change | `src/config.toml`, `src/run.sh`, `src/gui/CMakeLists.txt`, `src/emission.{h,cpp}`, `src/interaction`, `src/simulation`, `src/tools`, `src/source-interaction` | `git diff --exit-code 6ba8de7ad02ce1b63aa988a065997a23a8ea6c4f -- src/config.toml src/run.sh src/gui/CMakeLists.txt src/emission.cpp src/emission.h src/interaction src/simulation src/tools src/source-interaction` | Clean (exit 0): compile path, probe contract, startup parser, development launcher and target bundle contract untouched. |
| Human step (HITL) | target `~/chaos-portable/` bundle on `developer-laptop` prepared by real handoff | owner run of `~/chaos-portable/run.sh`, choosing `main` then a feature branch, confirming each launches with expected build time | `NOT VERIFIED` - pending owner (HITL). |

### Verification commands

- `./src/compile.sh && cmake --build build/space-view --parallel 3` - passed.
- `./build/space-view/space-view-test startupBesideExecutableConfig startupDecoderProbeWiring -platform offscreen` - 4 passed, 0 failed.
- `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test startupBesideExecutableConfig -platform offscreen` - 3 passed, 0 failed.
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` - 14/14 passed (68.45 s).
- `python3 tests/architecture/test_guards.py --root .` - 128 passed, 0 failed.
- `python3 tests/architecture/guard.py check --root . --allowlist tests/architecture/allowlist.json` - passed.
- `ctest --test-dir build/space-view --output-on-failure` - 16/16 passed (706.60 s), including both desktop DPR suites.
- Ad-hoc shell harness `/tmp/opencode/test-portable-harness.sh` - `HARNESS_OK` (menu query, feature pull, main compile+pull, checksum-mismatch fallback, offline fallback, handoff success, handoff unreachable).
- Real `src/handoff.sh developer-laptop` - copied launcher, binary and config; target SHA-256 matched source; `/tmp/chaos-binary-path` written.

## Review

- **Level:** medium; two fresh independent reviewers via default host subagents (no named reviewer target configured).
- **Verdict:** clean; no confirmed defects.
- **Reviewer 1 (C++ startup seam and cross-cutting contracts):** checked `src/main.cpp`, `src/space-view-test.cpp` startup/probe/config cases, CMake/config/parser/session seams, `src/run-portable.sh`, `src/handoff.sh`, `AGENTS.md`, guides and spec. No findings.
- **Reviewer 2 (portable launcher, handoff, docs):** checked `src/run-portable.sh`, `src/handoff.sh`, `AGENTS.md`, consumed config/launcher contracts and spec. No findings.
- **Rejected false positives:** missing `main` binary entry is outside the story's missing-binary handling; per-file `mv` satisfies REQ-08 per-file atomicity; handoff copying is not required atomic; probe `--session-probe-config=` correctly overrides the beside lookup; pipe stdin detection is intentional for scripted menus.
- **Coverage gaps:** manual target interactive checks and real unreachable-host timing are `NOT VERIFIED` (HITL pending); a separate pre-existing wording drift remains in `tests/gui/TESTING.md:32` (suite count), outside this diff.

## Rulings

- **Ruling:** Interactive menu gating treats a TTY, pipe or regular-file stdin as interactive, while `/dev/null` or other non-interactive stdin starts the local binary without querying SSH - preserves non-interactive startup and enables scripted menu tests - piping unrelated stdin could trigger the menu.
- **Ruling:** Only named worktrees with a built `build/space-view/chaos` are listed, sorted with `main` first then branch name - matches the story's no missing-binary handling - a feature branch without a built binary is not selectable until built.
- **Ruling:** Pull stages both files in a temporary directory under `~/chaos-portable/`, verifies both source/destination SHA-256 values, then atomically renames each into place without touching `run.sh` - per-file atomicity per REQ-08 - a crash between the two renames can leave a mixed old/new pair.
- **Ruling:** Handoff writes `/tmp/chaos-binary-path` before validation and performs one reachability SSH call before SCP - an unreachable target fails after one connection timeout with the record present - a missing local prerequisite still overwrites the record before erroring.
