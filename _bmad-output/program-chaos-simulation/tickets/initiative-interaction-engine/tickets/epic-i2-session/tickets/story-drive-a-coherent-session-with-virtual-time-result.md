---
title: "Drive a coherent session with virtual time"
type: feature
ticket: "1"
created: "2026-12-28"
status: done
baseline_revision: "2c4eb7faa97c37277ce1df95249f5ee987742a2a"
route: full
route_source: auto
risk: high
review: thorough
review_source: pinned
lenses_ran: [blind-hunter, edge-case-hunter, verification-gap, intent-alignment, repo-rules]
review_loop_iteration: 0
followup_review_recommended: false
context:
  - "_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md"
  - "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"
  - "TESTING.md"
warnings: [oversized]
deferred: []
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06; INV-1, INV-2, INV-3

**Problem:** Simulation, camera/input and cadence rules exist separately, but no Qt-free owner combines them into one coherent facade with injected monotonic time, paint acknowledgements and stale-callback protection. The desktop Qt clock must remain the live owner until G1.

**Approach:** Add `chaos::interaction::Session` over one `Simulation`, one `FrameSchedule` and `InputEngine`, with startup open, ordered semantic dispatch, one `FrameView`, absolute timer effects, repaint effects and token-keyed wake/paint callbacks. Prove it in a virtual-time `chaos-interaction-session` suite without switching the desktop.

## Boundaries & Constraints

**Always:** INV-1: only `Simulation` writes run state; session commands are applied synchronously in receipt order and rejected/unchanged inputs leave state, schedule, tokens and effects unchanged. INV-2: time advances only through accepted simulation commands or due scheduled wakes; only Running intervals accumulate active elapsed time. INV-3: camera/zoom work in Stopped/Running/Paused/Held without changing simulation revision. Use injected `std::chrono::nanoseconds` monotonic samples; timer arms carry an absolute monotonic deadline. Slowdown requests paint at frame 0, on Resume and after each advance, and arms only after its paint acknowledgement. Invalidate stale callbacks on Pause, Stop, Held and new runs; key tokens by run, frame and scheduling generation. Pure target stays C++17 with no Qt include or link edge.

**Never:** Do not wire `SpaceView`, `EmissionClock`, `main.cpp` or `space-view-test.cpp` to the session, do not add a second live timer/writer, Step, popup layout, Qt event conversion or tools/storage work, and do not change `src/config.toml` or simulation behavior.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-01, REQ-02 | Startup and S4 trace | Startup bytes/read error; S4 start/pause/AV/N/resume/Held/Stop trace | Diagnostics/settings returned; one simulation/schedule; view snapshot, roles, camera and display match after every event | Read error and invalid config fall back with diagnostics; no partial bytes |
| REQ-01, REQ-02 | Dispatch and view coherence | Pointer/wheel/SetAv/SetResolution/Toggle/Stop in order | Synchronous outcome/revision/reason; valid commands update view; invalid AV/level rejected without effects | `invalid-av`, `invalid-resolution`; unchanged/rejected inputs untouched |
| REQ-03 | Drop and delayed paint | Wake early, due, delayed, overshoot | Early wake no advance and re-arms same deadline; due wake advances/caps at 600, requests repaint and arms next; Slowdown commits one frame and arms only after valid paint | Stale/duplicate token no-op |
| REQ-03, REQ-04 | Token lifecycle | Same-frame AV/N/camera edit; repeated/stale wake/paint after Pause, Stop, Held, restart | Pending acknowledgement survives same-frame edits; live timer is not restarted; no arm/cancel/repaint for stale tokens | Wrong-kind, prior-generation, prior-run and consumed tokens do nothing |
| INV-1, INV-3 | Camera in every phase | Orbit/wheel in Stopped/Running/Paused/Held and during pending paint | Orientation/zoom update view and request repaint; snapshot/revision unchanged; timer state unchanged | Zero/degenerate input leaves view/effects empty |
| REQ-05, REQ-06 | Isolation and live owner | Qt-free configure/build; desktop build and both DPR suites | `chaos-interaction` links simulation privately; session suite passes without Qt; desktop `SpaceView`/`EmissionClock` unchanged and suites pass | Any Qt dependency in pure target or desktop switch fails gate |

</intent-contract>

## Code Map

- `src/interaction/session.h`, `src/interaction/session.cpp` -- define plain `FrameView { simulation::Snapshot snapshot; simulation::Classification roles; Quaternion orientation; double log2Zoom; int previewCount; bool complementaryDisplay; }`; `SessionOutcome { Applied, Unchanged, Rejected }`; `SessionInputKind { Pointer, Wheel, SetAv, SetResolution, Toggle, Stop }` with static factories and `SessionInput` carrying `PointerInput`/`WheelInput`/AV/level; `CallbackToken { runId, frame, generation, Kind Wake|Paint }`; `TimerAction { None, Arm, Cancel }`; `SessionEffects { requestRepaint, runStarted, phaseChanged, sourcePopupRequested, resolutionPopupRequested, timer, deadline, wakeToken, paintToken }`; `SessionDispatchResult { outcome, revision, reason, effects }`; `SessionOpenResult { optional<Session> session; diagnostics; settings; }`.
- `src/interaction/session.cpp` -- `Session::open(bytes, readFailed=false)` calls `parseStartup`, constructs one `Simulation::create(settings.simulation, 0.0)` and one `FrameSchedule(settings.frameHandling)`; `dispatch`, `wake(token, now)`, `painted(token, now)`, `view()`. `Session` owns `Simulation`, `FrameSchedule`, `StartupSettings`, `InputEngine`, accumulated/running-since nanoseconds, generation and optional pending wake/paint tokens. Arm deadline is `now + max(0, nextDeadline - activeElapsed(now))` with saturating addition. Issue a fresh generation only when creating a new pending callback, not for same-frame repaint.
- `src/interaction/CMakeLists.txt` -- add `session.cpp session.h`; link `chaos-simulation` `PRIVATE` (no Qt).
- `tests/interaction/session-test.cpp` -- virtual-time driver with a fake single-shot timer asserting at most one armed timer; consume `../simulation/fixtures.h` (`referenceInitial`, `referenceTrace`, role counts, schedule deadlines/cases) and S0 timing intents (frame deadlines, delayed rendering, early wake, pause/held, Drop/Slowdown, stale callbacks); cover every matrix row, no sleeps/Qt. Register `session-test` as `chaos-interaction-session` in `tests/interaction/CMakeLists.txt`.
- `TESTING.md`, `AGENTS.md`, `bmad-maintenance.md` -- update Qt-free roster to nine suites, session ownership/commands, S0+S4 evidence mapping and retained Qt live-owner residual checks.
- `src/emission.h`, `src/emission.cpp`, `src/space-view.cpp`, `src/main.cpp` -- read-only ownership evidence; do not edit or wire them to the session.

## Tasks & Acceptance

**Execution:**
- [x] `src/interaction/session.h`, `src/interaction/session.cpp`, `src/interaction/CMakeLists.txt` -- implement and link the Qt-free session facade with ordered dispatch, coherent view, scheduling/repaint effects and token validation -- REQ-01/REQ-02/REQ-03/REQ-04/INV-1/INV-2/INV-3.
- [x] `tests/interaction/session-test.cpp`, `tests/interaction/CMakeLists.txt` -- add virtual-time contract suite mapping S0 timing and S4 trace evidence -- REQ-01/REQ-02/REQ-03/REQ-04/REQ-06.
- [x] `TESTING.md`, `AGENTS.md`, `bmad-maintenance.md` -- document the ninth pure suite, ownership, S0/S4 mapping and unchanged Qt owner -- REQ-05/REQ-06.

**Acceptance Criteria:**
- REQ-01: WHEN `Session::open` receives startup bytes or a read error, the session shall return parser diagnostics and settings and own exactly one simulation and one schedule.
- REQ-01: WHEN semantic commands are dispatched, the session shall apply them in receipt order and return Applied/Unchanged/Rejected with revision and reason.
- REQ-02: WHEN `Session::view()` is read, snapshot, source/shell roles, camera orientation/zoom, preview count and display flag shall describe one coherent state.
- REQ-03: WHEN Drop or Slowdown runs with injected monotonic time, the session shall emit absolute deadline arm/cancel and committed-frame repaint effects; Slowdown shall request paint at frame 0, Resume and each advance and arm only after valid paint acknowledgement.
- REQ-03: WHEN a Drop wake is due, the session shall advance due frames capped at 600 and repaint; WHEN a Slowdown wake is due, it shall commit one frame; WHEN a wake is early, it shall not advance and shall keep the next deadline armed.
- REQ-04: WHEN a wake or paint token is stale, repeated, wrong-kind or from an invalidated run/frame/generation, the session shall leave state, view, pending tokens and all effects unchanged.
- REQ-05: WHEN the desktop builds and suites run, `EmissionClock` and `SpaceView` shall remain the live desktop owner and both DPR suites shall pass unchanged.
- REQ-06: WHEN the Qt-free and desktop gates run, the session facade shall be consumed without Qt and the nine pure suites plus desktop suites shall pass.
- INV-1, INV-2: WHEN pointer/wheel/AV/level/Toggle/Stop inputs dispatch, only the simulation shall write run state and only accepted commands or due wakes shall move time.
- INV-3: WHEN camera or zoom inputs run in Stopped, Running, Paused and Held, the view shall update without changing simulation revision.

## Implementation Notes

- Added the Qt-free `chaos::interaction::Session` façade in `src/interaction/session.h`/`session.cpp` over one `Simulation`, one `FrameSchedule` and `InputEngine`; `chaos-interaction` links `chaos-simulation` privately and `session.h` hides `Simulation`/schedule behind a pimpl while exposing needed value headers.
- `Session::open` passes startup bytes/read-error state through `parseStartup`, creates the simulation with initial AV `0.0`, and returns fallback/validated settings plus diagnostics; read errors and invalid values still return a usable session.
- Ordered dispatch maps Toggle by phase (Stopped/Held -> Start, Running -> Pause, Paused -> Resume), Stop and AV/N edits to simulation commands, and pointer/wheel to `InputEngine`; camera-only inputs change view/repaint only and preserve simulation revision and timer state.
- Virtual time accumulates only in Running; Pause retains the fractional slot, Resume continues, Stop/Start reset, and Held freezes. Drop arms immediately at absolute `now + max(0, nextDeadline - activeElapsed(now))` with saturating addition; Slowdown requests paint at frame 0, Resume and each advance and arms only after the matching paint token. Early wakes re-arm the same absolute deadline with a fresh token; due Drop wakes advance/cap and repaint; Held repaints finally with Cancel and no arm.
- Tokens carry runId/frame/fresh generation/kind, are single-use, survive same-frame AV/N/camera/wheel edits without timer actions, and are invalidated by Pause/Stop/Held/new runs. Stale, repeated, wrong-kind, wrong-frame/run/generation tokens return empty effects without state/view/pending changes.
- Added `tests/interaction/session-test.cpp` registered as `chaos-interaction-session`, driven by a fake single-shot timer with no sleeps or Qt. It replays S0 timing cases and S4 reference traces via `tests/simulation/fixtures.h`, covers every matrix row, and verifies coherent roles against an independent role oracle.
- Updated `TESTING.md`, `AGENTS.md` and `bmad-maintenance.md` for the ninth pure suite, session ownership/commands, S0/S4 evidence mapping and unchanged Qt live-owner residuals. No desktop source, config or existing test was changed.
- Verify follow-up: same-frame Slowdown repaint effects now carry the existing pending `paintToken` so a GUI adapter cannot drop the acknowledgement while reusing the same token/generation; `runReferenceTrace` also asserts the S4 lifecycle Stop from Held retains AV/N/camera-independent view and returns Stopped/0 with empty shells.
- Review follow-up: anchored absolute deadlines to a monotonic high-water mark so backward samples cannot pull the next arm early, clamped backward Resume to the committed high-water, added negative/near-maximum/backward-Resume time tests, added phase-command coverage (Held edits, Stop from Paused, Slowdown Held->Stop), preserved-callback tests after rejected/unchanged edits, move-semantics coverage, Overlay gesture clearing, synchronous timer assertions at every trace step, and documented the session contract.

## Plan Change Log

## Review Triage Log

### 2026-12-28 — Review pass

- verdicts: 20 findings — high 0, medium 6, low 13, false 1, maybe-false 0
- findings:
  - `[medium]` `[patch]` Blind hunter: `oracleSourceRole`/`oracleShellRole` in `session-test` repeat the production role formulas, violating the independent-oracle convention — verified against `src/simulation/roles.cpp`; replaced with interval-walking source and group-walking shell oracles, and re-ran the session suite.
  - `[low]` `[patch]` Blind hunter: `FakeTimer` only records `armWhileArmed` and one flow asserts it — verified; `FakeTimer::apply` now immediately fails on an `Arm` while already armed, so every flow enforces at most one live timer.
  - `[low]` `[patch]` Blind hunter: `SessionEffects`/outcome/`open` field semantics undocumented — verified; documented in `session.h` that `deadline`/`wakeToken` apply only to `Arm`, same-frame repaint echoes the pending `paintToken`, popup-only effects need no repaint, and `open` omits a session only if simulation creation unexpectedly fails.
  - `[low]` `[patch]` Blind hunter: `Session::open` header promise conflicts with the unreachable create-failure branch — verified parser settings always validate; documented the defensive no-session case in `session.h`.
  - `[medium]` `[patch]` Blind hunter: `commitElapsed` rewinds `runningSince` on a backward monotonic sample, double-counting later elapsed time — verified in `session.cpp`; guarded advancement with `now > runningSince` and added the 10 ms early/1 ns backward/16,666,666 ns wake regression test.
  - `[medium]` `[patch]` Blind hunter: applied `Start`/`Stop` leave `InputEngine` gesture state across runs — verified; added `clearGesture()` Cancel dispatch on applied Start/Stop and source-click/active-drag reset tests.
  - `[low]` `[patch]` Blind hunter: gesture-only pointer press returns `Unchanged` while updating hidden gesture tracking, undocumented — verified as intended session outcome; documented outcome semantics in `session.h`.
  - `[low]` `[patch]` Blind hunter: rejected/unchanged AV/N only tested while Stopped — added Running cases with armed timer asserting unchanged revision, view, effects and wake token/deadline.
  - `[low]` `[patch]` Blind hunter: only 7 of 13 `scheduleCases` used and docs overclaim mapping — verified session-reachable facade cases; now uses fixture Slowdown early/due cases, marks missing `deadlineForSlot` slots as failures, and narrows documentation to session-reachable schedule fixtures (authoritative-ahead remains pure `schedule-test`).
  - `[low]` `[patch]` Blind hunter: Slowdown paint acknowledgement after the next deadline untested — added frame-1 paint at 40 ms after slot-2 33,333,334 ns deadline, asserting zero-delay arm at now and next wake to frame 2.
  - `[low]` `[patch]` Blind hunter: token invalidation missing Slowdown Held/restart and Stop-from-Held — added stale paint/wake rejection after Slowdown Held, fresh runId/paintToken after Held restart, and Drop Held->Stop stale wake/paint coverage.
  - `[low]` `[patch]` Blind hunter: session-level degenerate camera/wheel and popup coverage missing — added horizontal/NaN wheel no-ops, +/-12 zoom clamps, non-finite pointer no-op, and source/resolution popup requests in all phases and pending paint with unchanged snapshot/revision/timer.
  - `[low]` `[patch]` Blind hunter: `deadlineForSlot` silently returns zero on missing fixture — now records an explicit test failure; fixture lookups fail loudly.
  - `[low]` `[patch]` Blind hunter: `runReferenceTrace` lacks effect assertions on Start/advances/Pause/edits/Resume — added complete runStarted/phaseChanged/repaint/timer/token assertions at every trace step.
  - `[low]` `[patch]` Blind hunter: `bmad-maintenance.md` I1 ownership wording and missing AV0.5-to-0 SetAv/+1 revision mapping in `TESTING.md` — verified; clarified I1 introduced the target and I2 adds Session, and documented the S4 trace offset/SetAv precondition.
  - `[medium]` `[patch]` Edge-case hunter: backward monotonic sample rewinds anchor and double-counts elapsed (same root cause as the blind-hunter item) — fixed in `commitElapsed` with the guarded advance and regression test.
  - `[low]` `[patch]` Edge-case hunter: optional `paintToken` dereferenced without guards in overshoot/huge blocks — verified; guarded all optional dereferences before use.
  - `[medium]` `[patch]` Verification-gap reviewer: Held restart never asserts reset deadline or first wake, masking a missing Start reset — verified; added deadline and wake assertions proving Running/frame 1/revision 4/slot-2 deadline rather than Held/600.
  - `[false]` `[reject]` Intent-alignment auditor: live-owner/handoff surface observed only through unchanged desktop, docs and gates, with no non-test consumer seam — refuted: REQ-05 and migration I2 explicitly forbid a desktop switch before G1; publication in `chaos-interaction` plus the exercising `session-test` is the I2 handoff surface, and the semantics align with the R1 standalone-facade reading.
  - `[medium]` `[patch]` Repo-rules reviewer: role oracles repeat production formulas, violating `TESTING.md` independent-oracle rule — verified against `roles.cpp` and fixed with the independent interval/group-walking oracles (same fix as the blind-hunter role-oracle item).

### 2026-12-28 — Follow-up review pass (thorough)

- verdicts: 26 findings — high 0, medium 5, low 14, false 7, maybe-false 0
- findings:
  - `[medium]` `[patch]` Blind hunter: backward monotonic sample re-arms an early absolute deadline using the backward sample instead of the monotonic high-water anchor — verified in `session.cpp` `armWake`; anchored deadlines to `lastNow` high-water and asserted the backward re-arm deadline in the regression test.
  - `[low]` `[patch]` Blind hunter: `TESTING.md` overclaims `scheduleDeadlines`/`scheduleCases` coverage — verified only slots 1/2/61 read from fixture and 9 of 13 cases used; narrowed the mapping to exact fixture usage and noted the remaining pure schedule cases.
  - `[low]` `[patch]` Blind hunter: `runReferenceTrace` never asserts exact camera orientation/zoom — verified `expectCoherentView` only checks unit length/finite zoom; added identity orientation and zero zoom assertions at every trace step and the stopped view.
  - `[low]` `[patch]` Blind hunter: `session.h` Rejected doc claims wrong-phase command which public inputs cannot produce — verified Toggle maps legal phase commands and Stop is Unchanged when Stopped; removed the unreachable wrong-phase claim.
  - `[false]` `[reject]` Blind hunter: Unchanged pointer gesture tracking contradicts INV-1 and is unrecorded — refuted: `session.h` documents the gesture-only exception and Design Notes scope Unchanged to session snapshot, schedule, pending tokens and effects, which stay untouched.
  - `[low]` `[patch]` Blind hunter: move construction/assignment untested and moved-from Session dereferences null impl — verified; documented the moved-from precondition in `session.h` and added a move-construction/assignment behavior test covering configuration, view and subsequent dispatch.
  - `[low]` `[patch]` Blind hunter: saturation and negative monotonic arithmetic branches untested — verified `addNonNegativeSaturating` overflow and `nonNegativeDelta` negative branches unexercised; added negative-origin, early/due/cross-zero, near-max Drop/Slowdown saturation and backward Resume tests.
  - `[false]` `[reject]` Blind hunter: `wake` silently loses frames if `simulation.advance` rejects — refuted: `wake` verifies Running phase and token, and `schedule.due` returns a positive count no greater than remaining frames, so `advance` returns Applied on every reachable path.
  - `[low]` `[reject]` Blind hunter: empty startup bytes and incomplete alternation-group session cases missing — rejected low: these are parser fallback rules owned and covered by `chaos-simulation-startup`; `Session::open` forwards parser settings and already covers valid, read-error and invalid-config paths.
  - `[low]` `[patch]` Blind hunter: phase coverage gaps for Held AV/N edits, Stop from Paused and Slowdown Held->Stop — verified and added `checkPhaseCommandEdges` covering Held SetAv/SetResolution, Stop from Paused and Slowdown 600-frame Held->Stop.
  - `[low]` `[patch]` Blind hunter: Start/Stop `clearGesture` behavior undocumented — verified absent from session header/docs/plan notes; documented it in `session.h`, `TESTING.md`, `bmad-maintenance.md` and Design/Implementation Notes.
  - `[low]` `[patch]` Blind hunter: `session.h` consumer contract missing Toggle mapping, phase/revision/time rules and `SessionOpenResult` field semantics — verified; documented these contracts in header comments.
  - `[low]` `[reject]` Blind hunter: `__LINE__` inside helper lambdas reports definition line rather than call site — rejected low: diagnostic-location cosmetic issue only, and fixing it requires threading call-site lines through several helpers for no behavioral gain.
  - `[low]` `[patch]` Blind hunter: session-level Overlay gesture clearing untested — verified only Scene/Source targets covered; added source-press -> Overlay Left release -> Source release assertions in `checkDegenerateCameraWheelAndPopups`.
  - `[false]` `[reject]` Blind hunter: implicit `chaos-interaction` CMake dependency on simulation headers and claimed redundant `input-test` link — refuted: `input-test.cpp` directly uses `Simulation` and fixtures so its `chaos-simulation` link is required, and `session.h`'s types resolve through the public `src` include directory with unchanged static link propagation; no failing configuration shown.
  - `[medium]` `[patch]` Edge-case hunter: backward sample wake re-arms deadline early (same root cause as the blind-hunter backward-deadline row) — fixed by anchoring arm deadlines to monotonic high-water in `armWake` and covering with `checkTimeArithmeticEdges` and the backward assertions.
  - `[medium]` `[patch]` Edge-case hunter: Resume with monotonic sample earlier than Pause can double-count active elapsed and arm in the past — verified; Resume now anchors `runningSince` to monotonic high-water and added a backward Pause/Resume deadline/frame regression test.
  - `[low]` `[patch]` Edge-case hunter: public methods on moved-from Session dereference null `impl_` — low developer footgun; documented the moved-from precondition and added a move semantics test (same fix as the blind-hunter move row).
  - `[low]` `[patch]` Edge-case hunter: backward-sample regression test never asserts re-armed deadline — added deadline assertions for the effect and `FakeTimer` after the backward sample.
  - `[medium]` `[patch]` Verification-gap reviewer: Slowdown Held restart never asserts reset deadline or first wake — verified; added restart deadline, first wake frame/revision/paint and post-paint next deadline assertions in `checkSlowdownFullRunAndResume`.
  - `[medium]` `[patch]` Verification-gap reviewer: rejected/unchanged AV/resolution commands never prove a pending wake/paint survives — verified; added `checkNonAppliedEditsPreservePendingCallbacks` firing the preserved Drop wake and acknowledging the preserved Slowdown paint after four rejected/unchanged commands.
  - `[low]` `[patch]` Verification-gap reviewer: negative monotonic samples and positive-delay saturation unexercised — verified; added negative-origin/cross-zero, early negative and near-max positive-delay saturation cases in `checkTimeArithmeticEdges`.
  - `[false]` `[reject]` Intent-alignment auditor: handoff/publication only through a test consumer with no non-test consumer seam — carried: prior pass refuted under the R1 standalone-facade reading; REQ-05 and migration I2 forbid a desktop switch before G1, and publication in `chaos-interaction` plus `session-test` is the I2 handoff surface.
  - `[false]` `[reject]` Intent-alignment auditor: live-owner evidence only absence of desktop edits, docs and gates with no added ownership assertion — carried: prior pass refuted; unchanged desktop files and passing desktop gates are the ticket's stated ownership inspection, and no desktop wiring is in scope until G1.
  - `[false]` `[reject]` Intent-alignment auditor: S4 trace replay uses a `SetAv(0.5)` precondition and +1 revision offset rather than literal event transcript, with Stop-from-Held hand-asserted — refuted: the fixture starts at AV 0.5 while the contract starts at AV 0.0; the precondition and offset are documented, every trace state/role/effect is checked, and Stop outside the 8-step fixture is asserted explicitly per the verification table.
  - `[false]` `[reject]` Intent-alignment auditor: gate/audit evidence lives only in result text with no recovery-plan artifact — refuted: gate commands/outcomes are recorded, and the required separate callback-token audit happened through the review lenses with token-lifecycle tests; the intent requires no extra artifact.

## Design Notes

- Status mapping: `Toggle` maps Stopped/Held -> Start, Running -> Pause, Paused -> Resume. Applied phase changes emit `phaseChanged`; Start also emits `runStarted`; view changes request repaint. Unchanged/rejected commands emit no effects.
- Token rule: wake tokens are single-use; early wake arms a new token for the same deadline. `painted` accepts only the current Slowdown paint token while Running, clears it and arms the next wake. Same-frame AV/N/camera/wheel edits keep the pending paint token and emit no timer action; stale or repeated tokens return empty effects.
- Time rule: `activeElapsed` accumulates only Running intervals; Pause retains fractional slot, Resume continues, Stop/Start reset schedule and elapsed, Held freezes. Delay is `max(0, nextDeadline - activeElapsed(now))`; arm deadline is absolute `monotonicBase + delay` (saturating at `nanoseconds::max()`), where `monotonicBase` is the high-water mark of injected monotonic samples so a backward sample cannot pull an armed deadline early; Resume also anchors to that high-water mark. Held emits final-frame repaint and Cancel without arming.
- Implementation note: pointer/wheel dispatch reports `Applied` only when the view or popup effect changes; gesture tracking with empty effects reports `Unchanged` while leaving session snapshot, schedule, pending tokens and effects untouched, and applied Start/Stop clear the in-flight pointer gesture through Cancel dispatch. Slowdown held entry emits the final-frame repaint and Cancel directly without issuing a paint token.
- Fixture note: `Session::open` starts AV at `0.0` per the contract, while the S4 `referenceTrace` golden trace starts at AV `0.5`; `session-test` reaches the trace start with one explicit `SetAv(0.5)` before `Start` and asserts the trace states with the resulting +1 revision offset while checking every other snapshot/role field exactly.

## Verification

**Commands:**
- `cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-core --parallel 3 && ctest --test-dir build/chaos-core --output-on-failure --no-tests=error` -- expected: 9/9 pure suites pass including `chaos-interaction-session`.
- `./src/compile.sh && cmake --build build/space-view --parallel 3` -- expected: desktop configure and all targets build.
- `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` -- expected: 11/11 suites (2 Qt, 9 pure) pass with no skips.
- `git diff --exit-code 2c4eb7faa97c37277ce1df95249f5ee987742a2a -- src/config.toml src/emission.h src/emission.cpp src/space-view.cpp src/space-view-test.cpp` -- expected: clean.
- `grep -RInE '#include[[:space:]]*[<"]Q|Qt6::' src/interaction tests/interaction src/interaction/CMakeLists.txt tests/interaction/CMakeLists.txt` -- expected: no matches.

**Verification performed (after follow-up review patches):**
- Qt-free fresh configure/build and CTest (`build/chaos-core`, Qt discovery disabled): 9/9 passed in 0.72 s, including `chaos-interaction-session` (0.03 s).
- `./src/compile.sh && cmake --build build/space-view --parallel 3`: desktop configure succeeded and all targets built, including `space-view-test`, `chaos-session-probe` and `session-test`.
- `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure`: 11/11 passed (457.60 s) — both Qt offscreen suites, all nine pure suites, no skips.
- Desktop files and config (`src/config.toml`, `src/emission.h`, `src/emission.cpp`, `src/space-view.cpp`, `src/space-view-test.cpp`) are unchanged from baseline `2c4eb7faa97c37277ce1df95249f5ee987742a2a`; `git diff --exit-code` returned 0.
- Interaction source/tests/CMake contain no Qt includes or `Qt6::` links (`grep` returned no matches); `git diff --check` is clean.

## Auto Run Result

Status: built

Summary of implemented change: Qt-free `chaos::interaction::Session` facade over one simulation, one `FrameSchedule` and `InputEngine` with startup open, ordered command dispatch, coherent `FrameView`, absolute timer/repaint effects, and run/frame/generation-keyed wake and paint tokens. The follow-up review anchored timing to a monotonic high-water mark, hardened backward-sample and near-maximum time behavior, and expanded the virtual-time contract suite and documentation without touching the desktop live owner.

Files changed:
- `src/interaction/session.h` — facade types/API and documented dispatch, phase, revision, timing, moved-from and open-result contracts.
- `src/interaction/session.cpp` — session implementation with monotonic high-water deadline anchoring and backward-Resume clamping.
- `src/interaction/CMakeLists.txt` — add session sources; keep Qt-free static target linked privately to `chaos-simulation`.
- `tests/interaction/session-test.cpp` — virtual-time contract suite with S0 timing/S4 trace mapping and follow-up edge coverage.
- `tests/interaction/CMakeLists.txt` — register `session-test` as `chaos-interaction-session`.
- `TESTING.md`, `AGENTS.md`, `bmad-maintenance.md` — pure suite roster, session ownership, evidence mapping and live-owner notes.
- `story-drive-a-coherent-session-with-virtual-time-result.md` — plan result, review triage and verification record.

Review findings breakdown: 26 findings — high 0, medium 5, low 14, false 7; 17 patched (5 medium, 12 low), 0 deferred, 9 rejected (7 false, 2 low). Rejected findings: hidden gesture tracking contradiction (refuted by documented exception); unreachable wake advance-failure branch (refuted by schedule/phase bounds); missing empty/incomplete startup parser cases (parser-owned); `__LINE__` diagnostic cosmetic issue; CMake dependency/redundant link claim (refuted, input-test uses simulation directly); four intent-alignment observations (two carried refutations, documented AV0.5 trace offset, recorded gates/audits).

Follow-up review recommendation: false — no high finding was patched on this follow-up pass and the review has converged; patched counts by verdict: medium 5, low 12.

Verification performed: Qt-free core gate 9/9 passed (0.72 s); desktop configure/build succeeded; full desktop CTest 11/11 passed (457.60 s) with no skips; desktop source/config baseline diff clean; no Qt includes or `Qt6::` links in interaction sources/tests/CMake; `git diff --check` clean.

Residual risks: none known beyond the intentional G1/G2 boundaries (desktop wiring, real Qt timer/paint delivery and live gesture routing remain Qt-owned until G1/G2); moved-from `Session` is documented as valid only for destruction/assignment rather than runtime-guarded.
