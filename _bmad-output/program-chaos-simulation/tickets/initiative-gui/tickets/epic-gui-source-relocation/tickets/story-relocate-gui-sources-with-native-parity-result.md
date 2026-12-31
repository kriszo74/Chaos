---
title: 'Relocate GUI sources with native parity'
type: feature
ticket: 1
created: '2026-12-31'
status: done
baseline_revision: '15ce4105dfd45e43dac680df07e1a3631a65f78b'
route: full
route_source: auto
risk: high
review: thorough
review_source: pinned
lenses_ran: [blind-hunter, edge-case-hunter, verification-gap, intent-alignment, repo-rules]
review_loop_iteration: 0
followup_review_recommended: false
context:
  - _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md
  - _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors-states.svg
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence-states.svg
  - tests/architecture/inventory.md
  - tests/gui/TESTING.md
  - REVIEW.md
warnings: [oversized]
deferred:
  - summary: >-
      tests/architecture/isolation_matrix.py still carries the legacy GUI root-source copy branch
      and comment that predate the M1 relocation.
    evidence: |-
      stage_project() still copies src/*.cpp, src/*.h and src/*.toml for GUI rows with the comment
      "Legacy desktop sources stay directly under src/ until the GUI file move." After M1 only
      src/config.toml matches that loop; the loop remains functionally required for src/config.toml
      and no behavior defect is observed. The file is outside the 5.1 trusted task scope, so the
      comment/dead-filter cleanup is deferred to a future architecture-script change.
    location: tests/architecture/isolation_matrix.py
    severity: low
operator_actions:
  - 'Record the Integration-owner decision approving the 5.1 shared tests/architecture/allowlist.json, tests/architecture/inventory.md, tests/architecture/test_guards.py and trusted scope changes on code candidate commit b9753668a0de86023e39bfeeb4592f4eb2a37598 in the Operator Confirmation section (or record an explicit deferral with reason).'
  - 'Record the separate human reviewer audit outcome for the 5.1 relocation-only diff (git range 15ce4105dfd45e43dac680df07e1a3631a65f78b..b9753668a0de86023e39bfeeb4592f4eb2a37598), focused selector runs at DPR 1 and DPR 2, and the baseline recovery rehearsal evidence in the Operator Confirmation section.'
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06; INV-1, INV-2, INV-3

**Problem:** Desktop C++ production and Qt test sources still live directly in `src/`, outside the GUI module directory, so the GUI module owns targets whose files sit at the repository source root.

**Approach:** Mechanically relocate the desktop C++ and Qt test sources into `src/gui/` with path-only include/CMake/test-data updates, keeping `src/config.toml`, launcher scripts, executable/probe locations, selectors, both DPR registrations, behavior and the suite container unchanged. Update architecture ownership/exception paths and the GUI guide; record recovery evidence and operator-owned approvals.

## Boundaries & Constraints

**Always:** INV-1: orthographic projection with shadows disabled and fixed light stays unchanged; INV-2: run changes still go only through the Interaction session with no direct GUI→Simulation dependency; INV-3: camera orbit/zoom stays usable in every run phase. Preserve launcher paths, `src/config.toml`, default and override startup lookup, `build/space-view/chaos` and adjacent `chaos-session-probe`, focused selectors, `QFINDTESTDATA` config lookup, both DPR registrations and the Tools-free GUI build. Source-content changes are limited to relocation paths.

**Never:** change behavior, controls, popup geometry, approved UX or test assertions; split, rename or delete test selectors/suites; modify `src/config.toml`, launcher/handoff scripts or production Simulation/Interaction/Tools/Source Interaction sources; edit protected root `AGENTS.md`, `TESTING.md`, `REVIEW.md` or `_bmad/custom/rules.toml`; update the ticket plan status outside the parent workflow.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-01, REQ-02, REQ-03 | Clean relocated build and launch | Fresh desktop configure/build and existing launcher | App and probe build at existing `build/space-view/` locations; launcher paths unchanged; startup config and override resolve as before | Any build/path failure is fixed before completion |
| REQ-03 | Default startup and explicit override | Isolated launches with default lookup and explicit config override | Each reads its intended configuration; neither writes config bytes | Read/override failure keeps existing fallback contract |
| REQ-04 | Focused selectors, config fixture, DPR registrations | `space-view-test` selectors at DPR 1 and 2, CTest listing, `QFINDTESTDATA` config lookup | Selectors run intended cases; `src/config.toml` lookup succeeds; adjacent probe and both DPR registrations remain | Missing fixture/probe or registration fails verification |
| REQ-04, REQ-05 | Full desktop suite and Tools-free graph | Both DPR suites on final code; fresh Tools-free desktop configure/build | All registered cases pass at both scale factors with no unexplained skips (full desktop gate orchestration-owned); desktop builds without Tools or direct Simulation dependency | Failed or unavailable gate blocks completion |
| REQ-05, INV-1, INV-2, INV-3 | Native and boundary checks | Uncontended `DISPLAY=:0` automatable selectors; architecture guards and guards fixtures | Applicable automated native selectors pass sequentially; zero production GUI→Simulation edges; owner-waived human visual observations recorded as unverified | Unavailable display/required automated check recorded; waiver is not a pass |
| REQ-06 | Recovery rehearsal | Fresh isolated checkout of recorded green predecessor | Baseline builds and affected checks pass; relocation-only reversal path is documented/verified | Failed rehearsal or lost unrelated work blocks completion |

</intent-contract>

## Code Map

- `src/gui/CMakeLists.txt` -- lists GUI sources with `../` prefixes; update lists to local `src/gui/` filenames, keeping targets, links, `chaos_config_path` (`src/config.toml`), test registrations and probe definitions unchanged.
- `src/colors.h`, `src/colors.cpp`, `src/emission.h`, `src/emission.cpp`, `src/run-controls.h`, `src/run-controls.cpp`, `src/space-view.h`, `src/space-view.cpp`, `src/main.cpp` -- production desktop sources; move into `src/gui/` with `git mv`; update `"gui/session-driver.h"` includes to `"session-driver.h"`.
- `src/space-view-test.cpp`, `src/session-driver-test.cpp`, `src/session-input-presentation-test.cpp`, `src/session-popup-test.cpp` -- Qt test sources; move into `src/gui/`; update `"gui/session-driver.h"` includes; in `space-view-test.cpp` update the two interaction internal includes to `"../interaction/internal/camera.h"` and `"../interaction/internal/input.h"` and the three `QFINDTESTDATA("config.toml")` calls to `QFINDTESTDATA("../config.toml")` so `src/config.toml` stays the looked-up file.
- `src/compile.sh`, `src/run.sh`, `src/run-portable.sh`, `src/handoff.sh`, `src/portable-config.sh`, `src/config.toml` -- must remain in `src/` unchanged; `tests/gui/portable-scripts-test.sh` depends on them.
- `tests/architecture/allowlist.json` -- narrow `gui.source_paths` to `src/gui/**`, update `gui.test_source_paths` and every GUI test-only exception `source` to the moved `src/gui/` paths; keep destinations (e.g. `src/interaction/internal/*.h`), targets, exports and edges unchanged.
- `tests/architecture/test_guards.py` -- live path references at the test-source classification and desktop-selector assertion checks must point at `src/gui/space-view-test.cpp` (and any moved literal in those checks); fixtures stay behaviorally equivalent.
- `tests/architecture/scopes/5-1-relocate-gui-sources-with-native-parity.json` -- new trusted task scope based at `15ce4105dfd45e43dac680df07e1a3631a65f78b`; allowed_paths must include both old `src/*.{cpp,h}` and new `src/gui/` paths for moved files, `src/gui/CMakeLists.txt`, architecture allowlist/inventory/test_guards/scope paths, `tests/gui/TESTING.md`, `PROPOSALS.md`, `_bmad-output/**/initiative-gui/deferred-work.md`, `.bmad-loop/operator/5.1.json` and this result file; record GUI module-owner approval and relocation-only notes.
- `tests/architecture/inventory.md` -- update current named test-only consumer paths to `src/gui/` and append M1 relocation receipt/scope details.
- `tests/gui/TESTING.md` -- update owned file paths to `src/gui/`, note launcher/config stays in `src/`, and keep suite/selector/native rules.
- `PROPOSALS.md` -- append a TESTING.md proposal for central-index GUI path references (`src/main.cpp`, `src/space-view-test.cpp`, `src/session-*.cpp`); optionally propose the Simulation guide's stale `src/space-view-test.cpp` path under Other (do not edit those docs here).
- `_bmad-output/program-chaos-simulation/tickets/initiative-gui/tickets/epic-gui-source-relocation/tickets/story-relocate-gui-sources-with-native-parity-result.md` -- parent-owned plan/receipt only.

## Tasks & Acceptance

**Execution:**
- [x] Move the nine production files and four Qt test sources from `src/` into `src/gui/` with `git mv`, update only include/config-fixture path strings and `src/gui/CMakeLists.txt` source lists, and keep scripts/config/targets/locations/registrations unchanged.
- [x] Update `tests/architecture/allowlist.json` and `tests/architecture/test_guards.py` paths for the relocated GUI/test sources, and create the complete trusted scope record before commit using baseline `15ce4105dfd45e43dac680df07e1a3631a65f78b`.
- [x] Update `tests/gui/TESTING.md`, `tests/architecture/inventory.md` and append protected-doc proposals to `PROPOSALS.md`; record the owner waiver and unverified human native observations in the parent result.
- [x] Verify fresh build/registrations/focused selectors at DPR 1 and 2, config/probe checks, Qt-free selector, guards/local verification, Tools-free build, sequential automated native checks, and baseline recovery rehearsal; leave the final full desktop gate to orchestration verification and keep the repository clean after committing.

**Acceptance Criteria:**
- REQ-01: WHEN relocation is complete, the desktop C++ production and Qt test sources shall reside under `src/gui/` with only relocation path edits and no behavior change.
- REQ-02: The launcher scripts shall remain at their existing `src/` paths, and the desktop/probe executables shall remain at their existing `build/space-view/` locations.
- REQ-03: WHEN the app or probe starts with default or explicit configuration, it shall read the same `src/config.toml`/override configuration without writing configuration bytes.
- REQ-04: WHEN focused selectors execute and CTest is listed, the desktop test runner shall keep focused function selection, `src/config.toml` fixture lookup, the adjacent `chaos-session-probe` contract and both `space-view`/`space-view-dpr2` registrations.
- REQ-05: WHEN fresh guards and the Tools-free build run, the GUI shall have no direct Simulation production dependency, and clean build/launch/desktop/native/graph contracts shall remain intact.
- REQ-06: IF relocation breaks a required contract, THEN the recorded green predecessor layout and matching paths shall be restorable and pass affected checks, recorded as rehearsal evidence.
- INV-1: The GUI shall retain orthographic projection with shadows disabled.
- INV-2: Every run mutation shall still dispatch through the Interaction session with no direct GUI Simulation writer.
- INV-3: The viewer shall retain camera orbit and zoom control in every run phase.

## Implementation Notes

- 2026-12-31: Moved the nine production desktop sources (`colors`, `emission`, `run-controls`, `space-view`, `main`) and four Qt test sources (`space-view-test`, `session-driver-test`, `session-input-presentation-test`, `session-popup-test`) from `src/` to `src/gui/` with `git mv`; only `"session-driver.h"` and `"../interaction/internal/{camera,input}.h"` includes, three `QFINDTESTDATA("../config.toml")` lookups and `src/gui/CMakeLists.txt` source lists/comments changed. Targets, links, `CHAOS_CONFIG_PATH`, test names, executable/probe locations, launcher scripts and `src/config.toml` stayed unchanged.
- 2026-12-31: Narrowed `gui.source_paths` to `src/gui/**`, moved `gui.test_source_paths` and the four GUI test-only exception sources to `src/gui/`, updated live path references in `tests/architecture/test_guards.py`, added the complete trusted scope `tests/architecture/scopes/5-1-relocate-gui-sources-with-native-parity.json`, updated `tests/gui/TESTING.md` and `tests/architecture/inventory.md`, and appended protected-doc proposals to `PROPOSALS.md`.
- 2026-12-31: Initial candidate commit `f8ccdf0` plus receipt commit `280aca5`; thorough review patched three low findings in `b975366` (inventory pre-M1 historical-path note, `src/gui/session-driver-test.cpp` in `gui.test_source_paths`, GUI isolation-staging guard fixture). `isolation_matrix.py` stale legacy root-copy comment/branch is deferred in frontmatter because that file is outside the trusted 5.1 scope.

## Plan Change Log

## Review Triage Log

### 2026-12-31 — Review pass
- verdicts: 7 findings — high 0, medium 0, low 7, false 0, maybe-false 0
- findings:
  - `[low]` `[patch]` `tests/architecture/inventory.md` retired-bridge table still names pre-M1 `src/emission.h`, `src/emission.cpp`, `src/main.cpp`, `src/space-view.cpp` and `src/run-controls.h` paths — added a historical-layout note at the start of the Current violation inventory stating pre-M1 entries retain pre-relocation `src/` paths while current desktop sources live in `src/gui/`.
  - `[low]` `[patch]` `tests/architecture/inventory.md` G2 section names old `src/session-input-presentation-test.cpp` and `src/session-popup-test.cpp` locations — same historical-layout note now explicitly marks dated pre-M1 entries as pre-relocation paths.
  - `[low]` `[patch]` `tests/architecture/inventory.md` G3 section names old `src/space-view-test.cpp` fixture source — same historical-layout note covers dated pre-M1 receipts.
  - `[low]` `[patch]` `tests/architecture/inventory.md` P3 receipt names old `src/space-view-test.cpp` path — same historical-layout note covers dated pre-M1 receipts.
  - `[low]` `[defer]` `tests/architecture/isolation_matrix.py` retains legacy GUI root-source copy branch/comment that predates the file move — functionally still stages required `src/config.toml` and no behavior defect is observed; file is outside the trusted 5.1 scope, so cleanup is recorded in frontmatter `deferred` for a future architecture-script change.
  - `[low]` `[patch]` `tests/architecture/allowlist.json` `gui.test_source_paths` omitted `src/gui/session-driver-test.cpp` — added the moved path to `gui.test_source_paths` in `b975366` without changing other policy entries.
  - `[low]` `[patch]` `tests/architecture/test_guards.py` isolation-matrix fixture covered only a simulation row and not post-relocation GUI staging — added `test_isolation_matrix_gui_staging_fixture` asserting `src/gui/CMakeLists.txt`, relocated GUI source and `src/config.toml` are staged without requiring root legacy `src/*.cpp`; guard fixture roster now 131 passing.

## Design Notes

- Keep a flat `src/gui/` layout beside the existing `session-driver.{h,cpp}`; moving into `include/internal` would change includes and public surface, beyond this relocation-only story.
- `QFINDTESTDATA("../config.toml")` is the minimal relocation path update because Qt Test resolves test data relative to the test source file; `src/config.toml` itself and the compiled `CHAOS_CONFIG_PATH` stay unchanged.
- Do not rename targets, test executables, CTest names, source file basenames or selectors; the monolith stays one translation unit until the later optimization story.

## Verification

**Commands:**
- `./src/compile.sh && cmake --build build/space-view --parallel 3` -- expected: `chaos`, `space-view-test` and `chaos-session-probe` build at existing locations from `src/gui/` sources.
- `ctest --test-dir build/space-view -N` -- expected: 17 registered tests including `space-view`, `space-view-dpr2` and 15 Qt-free tests.
- `./build/space-view/space-view-test configIndependenceForColors startupDecoderLegacyParity startupDecoderProbeWiring startupBesideExecutableConfig geometryDesktopHelperForwardsCore -platform offscreen` and `QT_SCALE_FACTOR=2 ...` -- expected: focused config/probe/parity selectors pass at both DPRs; `src/config.toml` diff against baseline stays empty.
- `./src/run.sh --help`/offscreen launch or probe smoke with isolated default and explicit config files -- expected: launch works; config bytes unchanged before/after.
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` -- expected: 15 Qt-free suites pass; full desktop `ctest --test-dir build/space-view --output-on-failure` remains orchestration-owned and is cited, not claimed as run by this dev session.
- `python3 tests/architecture/test_guards.py --root .`; `tests/architecture/run-local-verification.sh tests/architecture/scopes/5-1-relocate-gui-sources-with-native-parity.json` -- expected: guard fixtures, live path checks and trusted scope pass after candidate commit; `git diff --exit-code 15ce4105dfd45e43dac680df07e1a3631a65f78b -- src/config.toml` clean.
- Fresh Tools-free build (`cmake -S . -B build/chaos-gui-m1-notools -DCHAOS_BUILD_GUI=ON -DCHAOS_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF`) -- expected: desktop product targets build with no Tools artifacts or direct Simulation link.
- Sequential native selectors on `DISPLAY=:0` (`resolutionPopupLayoutAndAccessibility resolutionPopupCoexistence resolutionPopupControlsAndMinimumView resolutionPopupKeyboardAndDismissal resizeKeepsSourceAndControlsAccessible colorControlKeyboardAndDirtyAv sessionInputRoutingTest sessionCameraPhasesTest sessionCommandPathTest sessionCoherentPresentationTest sessionPopupAccessibilityFocusTest sessionPopupEffectsCoexistenceTest`) -- expected: each available automated selector passes in its own process; record owner waiver and unverified human observations.
- Recovery rehearsal in a fresh detached worktree at `15ce4105dfd45e43dac680df07e1a3631a65f78b` -- expected: configure/build, Qt-free selector and focused desktop/config/probe checks pass; record rehearsal and remove worktree; confirm only relocation and related paths are reversible.

## Auto Run Result

Status: awaiting-operator
Summary: Relocated the nine desktop production C++ sources and four Qt test sources from `src/` into `src/gui/` with relocation-only include/CMake/`QFINDTESTDATA` path updates; preserved launcher paths, `src/config.toml`, executable/probe locations, focused selectors, both DPR registrations and behavior. Updated architecture ownership/exception paths, guard live paths, GUI guide, inventory note and protected-doc proposals; recorded baseline recovery rehearsal and owner-waived unverified human native observations. This awaiting-operator park ran only the inline thorough lens pass (no separate orchestrator review session); Integration approval for shared policy paths and the story-required separate human reviewer audit remain operator actions.
Files changed:
- `src/gui/CMakeLists.txt` — uses local relocated source filenames; targets, links, config path, probe and both DPR registrations unchanged.
- `src/gui/{colors,emission,run-controls,space-view}.{h,cpp}`, `src/gui/main.cpp` — moved production desktop sources with session-driver include path update.
- `src/gui/{space-view,session-driver,session-input-presentation,session-popup}-test.cpp` — moved Qt test sources with session-driver include, `../interaction/internal/*` include and `../config.toml` fixture path updates.
- `tests/architecture/allowlist.json` — narrowed GUI source ownership to `src/gui/**`, updated test source and exception paths, added `session-driver-test.cpp` to test source paths.
- `tests/architecture/test_guards.py` — updated live GUI path references and added GUI isolation-staging fixture.
- `tests/architecture/scopes/5-1-relocate-gui-sources-with-native-parity.json` — added trusted task scope with old/new relocation and bookkeeping paths at base `15ce4105dfd45e43dac680df07e1a3631a65f78b`.
- `tests/architecture/inventory.md` — updated current exception paths, added pre-M1 historical-layout note and M1 receipt.
- `tests/gui/TESTING.md` — updated owned paths to `src/gui/` and noted launcher scripts/config stay in `src/`.
- `PROPOSALS.md` — appended central `TESTING.md` and Simulation-guide path proposals.
- `story-relocate-gui-sources-with-native-parity-result.md` — plan, triage, deferred/operator actions and result.
Review findings breakdown: This inline thorough pass evaluated 7 findings from the blind-hunter lens (other four lenses reported no defects) — high 0, medium 0, low 7, false 0, maybe-false 0. Patched 6 low findings in commit `b9753668a0de86023e39bfeeb4592f4eb2a37598` (four inventory historical-path findings via one clarifying note, missing test-source path entry, GUI staging guard fixture); deferred 1 low finding (`isolation_matrix.py` stale legacy root-copy comment/branch, outside trusted scope); rejected 0. Follow-up review recommendation: false (no high or medium findings were patched).
Verification performed:
- `./src/compile.sh && cmake --build build/space-view --parallel 3` passed; `ctest --test-dir build/space-view -N` listed 17 tests including `space-view`, `space-view-dpr2` and 15 Qt-free tests.
- Focused selectors `configIndependenceForColors startupDecoderLegacyParity startupDecoderProbeWiring startupBesideExecutableConfig geometryDesktopHelperForwardsCore` passed 7/7 at DPR 1 and with `QT_SCALE_FACTOR=2`; `git diff --exit-code 15ce410 -- src/config.toml` clean.
- Default and explicit-config `chaos-session-probe` startup smokes produced expected settings with both config files byte-unchanged; offscreen `./src/run.sh` launch stayed alive until timeout with no startup error.
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` passed 15/15 in 69.39 s. The full desktop `ctest --test-dir build/space-view --output-on-failure` gate is orchestration-owned and was not run by this dev session.
- 12 sequential native xcb selectors on `DISPLAY=:0` passed (3/3 each). Per story decision 2026-12-29, separate human native visual observations are waived by the owner and remain NOT VERIFIED, not passed.
- Fresh Tools-free build `build/chaos-gui-m1-notools` (`CHAOS_BUILD_GUI=ON`, `CHAOS_BUILD_TOOLS=OFF`, `BUILD_TESTING=OFF`) built `chaos` and `libspace-view.a` with no Tools artifacts or test targets.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/5-1-relocate-gui-sources-with-native-parity.json`: `LOCAL VERIFICATION PASSED` (130/130 fixtures initially; 131/131 after review patch, trusted scope and live guards pass).
- Recovery rehearsal in a fresh detached worktree at baseline `15ce4105dfd45e43dac680df07e1a3631a65f78b`: fresh configure/build, Qt-free 15/15 (66.82 s), focused desktop selectors 7/7 at both DPRs and probe startup passed (`BASELINE_REHEARSAL_PASSED`); worktree removed; only relocation and related policy/doc paths differ from baseline.
Residual risks: Integration-owner decision for shared architecture policy/inventory/guard/scope changes remains owed; the story-required separate human reviewer audit of the relocation-only diff, focused selector results and recovery rehearsal evidence remains owed (not satisfied by the inline automated lens pass); orchestration verification must run the single full desktop suite gate on the final code state. No unresolved functional code or test defect is known.
Operator actions:
- Record the Integration-owner decision approving the 5.1 shared tests/architecture/allowlist.json, tests/architecture/inventory.md, tests/architecture/test_guards.py and trusted scope changes on code candidate commit b9753668a0de86023e39bfeeb4592f4eb2a37598 in the Operator Confirmation section (or record an explicit deferral with reason).
- Record the separate human reviewer audit outcome for the 5.1 relocation-only diff (git range 15ce4105dfd45e43dac680df07e1a3631a65f78b..b9753668a0de86023e39bfeeb4592f4eb2a37598), focused selector runs at DPR 1 and DPR 2, and the baseline recovery rehearsal evidence in the Operator Confirmation section.

## Operator Confirmation

Confirmed 2026-12-31: the external actions this story owed were carried out.

- Record the Integration-owner decision approving the 5.1 shared tests/architecture/allowlist.json, tests/architecture/inventory.md, tests/architecture/test_guards.py and trusted scope changes on code candidate commit b9753668a0de86023e39bfeeb4592f4eb2a37598 in the Operator Confirmation section (or record an explicit deferral with reason).
- Record the separate human reviewer audit outcome for the 5.1 relocation-only diff (git range 15ce4105dfd45e43dac680df07e1a3631a65f78b..b9753668a0de86023e39bfeeb4592f4eb2a37598), focused selector runs at DPR 1 and DPR 2, and the baseline recovery rehearsal evidence in the Operator Confirmation section.

_Appended by the bmad-loop orchestrator (`bmad-loop confirm`, #335): a human confirmed these external actions out of band, and the story was advanced from `awaiting-operator` to `done`._
