---
title: "Deliver a selectable portable Chaos build for human testing"
ticket: 1
status: done
interactive: true
review: medium
review_model: "default host subagents (general)"
baseline_revision: "6ba8de7ad02ce1b63aa988a065997a23a8ea6c4f"
created: "2026-12-31"
updated: "2026-12-31"
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Deliver a selectable portable Chaos build for human testing

Implemented the executable-adjacent `config.toml` lookup, the tracked portable launcher (`src/run-portable.sh`, copied as `run.sh`), the shared key-set helper (`src/portable-config.sh`), the agent handoff script (`src/handoff.sh`), the build-commit record in `src/compile.sh`, the human-testing rule in `AGENTS.md`, the startup-seam test in `src/space-view-test.cpp`, and the automated shell checks in `tests/gui/portable-scripts-test.sh`. Updated for the reworked story: `main` compiles only without a matching build record, config replacement depends on assignment key-set equality, and status lines report skip/keep/replace outcomes. Owner signed off on 2026-12-31: `main` works on `developer-laptop` and the story is closed; feature branches still require the operator's merge/rebuild, and future changes go to a new story.

## Verification & AC Proof

| ID | Implementation (file:line) | Executed Test / Command | Observed Result |
| --- | --- | --- | --- |
| REQ-01 | `src/main.cpp:19-22` | `./build/space-view/space-view-test startupBesideExecutableConfig startupDecoderProbeWiring -platform offscreen`; same focused test with `QT_SCALE_FACTOR=2` | Beside-executable `config.toml` values took effect (`slowdown`, preview 5, resolution 10, alternating/complementary true); focused test passed at both DPRs. |
| REQ-02 | `src/main.cpp:18-22` | same focused tests; full suite `ctest --test-dir build/space-view --output-on-failure` | With no beside file, the probe loaded the compiled `CHAOS_CONFIG_PATH` shipped values; full suite 16/16 passed. |
| REQ-03 | `src/main.cpp:26-44`, unchanged config read and parser paths | focused `startupBesideExecutableConfig`; `chaos-simulation-startup`, `chaos-interaction-session` in selector/full suite | Invalid beside file produced parser defaults, not compiled-path values; partial read-error probe produced defaults; existing startup suites passed. |
| REQ-04 | `src/run-portable.sh:18-31` | `bash tests/gui/portable-scripts-test.sh` non-interactive launch case | Observed `DISPLAY=:0` with no display set, `LD_LIBRARY_PATH=$HERE/lib:$HERE/runtime:...`, `QT_PLUGIN_PATH=$HERE/plugins`, `QT_QPA_PLATFORM_PLUGIN_PATH=$HERE/plugins/platforms`; manual target launch NOT VERIFIED (HITL pending). |
| REQ-05 | `src/run-portable.sh:39-71, 139-176` | tracked shell test against real temp git worktrees; real SSH query from `developer-laptop` to `ai-laptop` | Menu showed numbered `main` and `feature/demo` with formatted build time `[built 2026-12-30 12:34:56]`, omitted binary-less feature and detached worktrees; no commit data shown. Manual interactive menu on target NOT VERIFIED. |
| REQ-06 | `src/run-portable.sh:74-88, 200-214` | tracked shell test main-skip and fresh-commit cases; real `src/handoff.sh developer-laptop` transfer | Matching build record skipped compile and printed status; a fresh commit ran main compile and transferred the rebuilt binary/config; manual target compile check NOT VERIFIED. |
| REQ-07 | `src/run-portable.sh:200-222` | tracked shell test feature selection | Feature selection transferred `chaos` and eligible `config.toml` without compiling; manual target feature-selection check NOT VERIFIED. |
| REQ-08 | `src/run-portable.sh:90-138` | tracked shell test checksum/corrupt transfer; real handoff target `sha256sum` comparison | Source and staged destination SHA-256 matched before atomic `mv`; corrupt transfer reported checksum mismatch and left local files unchanged; real handoff target hashes matched source. |
| REQ-09 | `src/run-portable.sh:127-138` | tracked shell test hash comparison of `run.sh` after pulls | Launcher `run.sh` was unchanged after feature and main pulls. |
| REQ-10 | `src/run-portable.sh:6-11, 177-180, 215-220` | tracked shell test `FAKE_SSH_FAIL=1` query, checksum mismatch, offline cases | Query failure printed `Cannot reach ai-laptop; starting the existing local Chaos.` and launched existing local binary; SSH options include `ConnectTimeout=5` and `BatchMode=yes`; real unreachable-target timing NOT VERIFIED. |
| REQ-11 | `src/handoff.sh:15-79, 96-97` | tracked shell test equal/different/missing target config cases; real `src/handoff.sh developer-laptop` | Copied `run.sh`, `portable-config.sh`, `chaos`; kept equal-key target config, replaced different-key config, installed missing config; real target hashes matched source and equal-key config mtime/SHA-256 stayed unchanged. |
| REQ-12 | `src/handoff.sh:18-20` | real `src/handoff.sh developer-laptop`; tracked shell test unreachable path | `/tmp/chaos-binary-path` contained `/home/kriszo/workspaces/Chaos/build/space-view/chaos`; written before SSH transfer and retained on failure. |
| REQ-13 | `src/handoff.sh:28-46` | tracked shell test `FAKE_SSH_FAIL=1 src/handoff.sh unreachable-host` | Exited non-zero with `target unreachable-host is unreachable.`; `/tmp/chaos-binary-path` still held source binary path; invocation included `ConnectTimeout=5`. |
| REQ-14 | `AGENTS.md:62-65` | document inspection | `AGENTS.md` directs running `src/handoff.sh <target-ssh-host-alias>` from the tested worktree with the target alias before human testing. |
| REQ-15 | `src/handoff.sh:95-97` | real `src/handoff.sh developer-laptop`; tracked shell test output assertions | Printed `Target run command: ~/chaos-portable/run.sh` and `Binary path record: /tmp/chaos-binary-path -> <source binary path>`. |
| REQ-16 | `AGENTS.md:65` | document inspection | `AGENTS.md` directs including the target run command `~/chaos-portable/run.sh` and the `/tmp/chaos-binary-path` path in the request. |
| REQ-17 | `src/portable-config.sh:5-39`; `src/run-portable.sh:90-138`; `src/handoff.sh:49-75` | `bash tests/gui/portable-scripts-test.sh` config fixture matrix and pull/handoff kept/replaced/installed cases | Equal assignment key sets (different values/comments/spacing/quotes) left destination untouched; added/removed keys and missing destination installed incoming file whole; comments, blank lines and spaces around keys were ignored. |
| REQ-18 | `src/compile.sh:13-17` | tracked shell test compile success then failed build with fake `cmake`; real `./src/compile.sh` | Successful build recorded `git rev-parse HEAD` in `build/space-view/chaos.build-commit`; failed build left prior record unchanged; real compile recorded `bdd6be0fde6e507e991608e390bc667682d3df0a`. |
| REQ-19 | `src/run-portable.sh:132-137, 205-206` | tracked shell test capturing stdout/stderr for main-skip, config-keep and config-replace paths | Printed `Main compile skipped: build record matches HEAD.`, `Config kept: ...same assignment key set.`, and `Config replaced: ...` status lines for each path. |
| Must not change | `src/config.toml`, `src/run.sh`, `src/gui/CMakeLists.txt`, `src/emission.{h,cpp}`, `src/interaction`, `src/simulation`, `src/tools`, `src/source-interaction` | `git diff --exit-code 6ba8de7ad02ce1b63aa988a065997a23a8ea6c4f -- src/config.toml src/run.sh src/gui/CMakeLists.txt src/emission.cpp src/emission.h src/interaction src/simulation src/tools src/source-interaction` | Clean (exit 0): compile path, probe contract, startup parser, development launcher and target bundle contract untouched. |
| Human step (HITL) | target `~/chaos-portable/` bundle on `developer-laptop` prepared by real handoff, including helper | owner run of `~/chaos-portable/run.sh` from `main`; owner confirmation on 2026-12-31 | `PASSED` for `main`: owner confirmed the program works well from `main` and closed the story. Feature-branch selection remains pending the operator's merge/rebuild, which is outside this story. |

### Verification commands

- `./src/compile.sh` - passed; wrote `build/space-view/chaos.build-commit`.
- `bash tests/gui/portable-scripts-test.sh` - `PORTABLE SCRIPTS TESTS PASSED` (config key-set matrix, build record success/failure, launcher menu/env/main-skip/fresh-compile/config keep-replace-install/checksum-mismatch/offline, handoff keep-replace-install/unreachable).
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` - 14/14 passed (58.63 s).
- `python3 tests/architecture/test_guards.py --root .` - 128 passed, 0 failed; `guard.py check --root . --allowlist tests/architecture/allowlist.json` - passed.
- `ctest --test-dir build/space-view --output-on-failure` - 16/16 passed (628.83 s), including both desktop DPR suites.
- Real `src/handoff.sh developer-laptop` - target config mtime/SHA-256 unchanged (equal key set), `portable-config.sh`/`run.sh`/`chaos` hashes matched source, `Config kept` and run/path outputs printed.

## Review

- **Level:** medium; two fresh independent reviewers via default host subagents (no named reviewer target configured).
- **Verdict:** no code defects; two low documentation/result traceability findings were fixed (added `tests/gui/portable-scripts-test.sh` to the GUI test guide and When-to-run table; refreshed this result for REQ-17–19 and final verification). Test also now asserts formatted build time and target script parsing.
- **Reviewer 1 (launcher/helper/compile/cross-cutting contracts):** inspected `src/run-portable.sh`, `src/portable-config.sh`, `src/compile.sh`, C++ startup/parser/session seams, `src/handoff.sh`, shell test, guides, spec and result. No confirmed code defects.
- **Reviewer 2 (handoff/tests/docs):** inspected `src/handoff.sh`, helper/launcher contracts, `AGENTS.md`, shell test, guides and spec. Only low documentation/test-roster gaps, fixed above.
- **Rejected false positives:** per-file `mv` is not pair-atomic (REQ-08 is per-file); handoff transfers not atomic (not required); pipe stdin counts as interactive (intentional for scripted menus); missing-binary worktrees omitted (out of scope); probe `--session-probe-config=` still overrides beside lookup; `config_key_sets_equal` false for missing file causes install/replace (matches REQ-17).
- **Coverage gaps:** owner signed off the `main` human check; feature-branch target selection remains pending the operator's merge/rebuild (outside story scope) and real unreachable-host timing remains `NOT VERIFIED`; shell test uses stubbed remote commands for timing/menu paths; pre-existing `tests/gui/TESTING.md:32` suite-count wording drift remains outside this change.

## Owner sign-off

- **2026-12-31:** Owner confirmed the program works well from `main`, closed the story, and directed future changes to a new story. Feature branches still need the operator's merge/rebuild.

## Rulings

- **Ruling:** Config key extraction ignores comment/blank/non-assignment lines, trims whitespace and matching quotes around keys, and compares sorted unique key sets in one shared `src/portable-config.sh` helper - matches REQ-17 and keeps one comparison implementation - quoted/escaped exotic key syntax outside the current config subset is not interpreted.
- **Ruling:** Build freshness uses the atomic `build/space-view/chaos.build-commit` record written only after `src/compile.sh` succeeds, compared with remote `git rev-parse HEAD`; menu display stays build-time-only - required by REQ-06/REQ-18 and story decision - a manual binary replacement without a record triggers one compile.
- **Ruling:** The launcher downloads and checksum-verifies both candidate files before comparing config key sets; an equal key set discards the staged config and leaves destination untouched, otherwise it atomically replaces it - satisfies REQ-08/REQ-17 with existing transfer pipeline - config still crosses SSH even when kept, without changing destination.
- **Ruling:** Handoff fetches an existing target config via SCP, compares locally with the shared helper, and always transfers launcher, helper and binary while transferring config only when missing or key-different - satisfies REQ-11/REQ-17 - requires target read access for existing config.
- **Ruling:** Interactive menu gating treats TTY, pipe or regular-file stdin as interactive; `/dev/null` or other non-interactive stdin starts local binary without querying SSH - enables scripted tests and preserves non-interactive startup.
- **Ruling:** Handoff writes `/tmp/chaos-binary-path` before validation and one reachability SSH before SCP - unreachable target fails after one connection timeout with record present - missing prerequisite still overwrites record before erroring.
