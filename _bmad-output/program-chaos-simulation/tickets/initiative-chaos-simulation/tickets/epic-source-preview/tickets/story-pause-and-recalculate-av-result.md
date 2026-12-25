---
title: "Pause and recalculate AV"
ticket: 3
status: built
interactive: true
review: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
baseline_revision: "0ce69441c2ff9636ac1f2c014322727df6a78032"
---

## Implementation

- `src/emission.h:32` adds `RunPhase { Stopped, Running, Paused }`. `EmissionClock` owns the phase, exposes `toggle()` and `stop()`, and emits `phaseChanged`.
- `src/emission.cpp:135` accumulates running simulation elapsed only while `Running`. `start()` (`src/emission.cpp:155`) starts frame 0 with a fresh schedule; `pause()` (`src/emission.cpp:168`) stops the timer, accumulates elapsed time, and freezes the frame; `resume()` (`src/emission.cpp:178`) restarts elapsed time with the existing deadline; `reset()` (`src/emission.cpp:194`) returns Stop and the `t = 10` endpoint to stopped frame 0 with AV and view retained. Slowdown scheduling still waits for `framePainted` only in `Running` (`src/emission.cpp:127`).
- `src/run-controls.cpp:53` draws the pause icon as two 4 × 16 outlined bars at x = 13 and x = 21. `RunControls::updateState` (`src/run-controls.cpp:107`) selects the pause icon while running, the play icon while stopped or paused, outlines the toggle for an active session and Stop for stopped, and sets accessible names Play, Pause, Resume and Stop. Toggle connects to `EmissionClock::toggle` and Stop to `EmissionClock::stop` (`src/run-controls.cpp:86`).
- `src/space-view.cpp:163` adds `setPhase`: entering `Running` or `Paused` hides the popup, while `Running -> Stopped` from the automatic endpoint does not. `src/space-view.cpp:155` keeps AV changes on the pure `(frame, AV)` derivation without touching frame or phase; `src/space-view.cpp:362` shows preview circles only when `Stopped` at frame 0. Existing source hit testing (`src/space-view.cpp:188`, `src/space-view.cpp:425`) and outside-click closing (`src/space-view.cpp:254`) work in all phases. `src/main.cpp:17` connects `phaseChanged` to `SpaceView::setPhase`.
- `src/space-view-test.cpp:898` updates control-bar tests for the toggle and icon states. New tests cover pause/resume in both timing modes (`src/space-view-test.cpp:1102`), AV recalculation while running and paused (`src/space-view-test.cpp:1234`), and preview hiding at t = 0 while running or paused (`src/space-view-test.cpp:1365`).

## Verification

- `cmake --build build/space-view --parallel 3`: passed.
- `ctest --test-dir build/space-view --output-on-failure`: 2/2 targets passed (`space-view` 29.55 s; `space-view-dpr2` 31.71 s). Both targets include the new pause, recalculation and zero-time preview tests.
- Native X11 UI check with `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh`: started the real app and drove X11 input. Opened the popup at stopped origin, entered AV 0.5, started the run, and observed the opaque source at (528.5, 319.3); paused and saw zero pixel change over 350 ms; reopened the popup at the frozen source and entered AV 1.5; measured displacement factor 2.986 at the same frozen frame; orbited and zoomed while paused with zero pixel change over 350 ms; resumed with a 13.0 px first movement from the paused source followed by 121.6 px movement on the same path without reset; pressed Stop and observed the source return to (479.7, 319.5) with 333 preview-ring pixels. The app log stayed empty.
- NOT VERIFIED: pausing near `t = 10` and resuming through the natural endpoint reset. Existing `runControls` covers the natural endpoint reset in both timing modes without pause; `pauseAndResumeControls` covers pause, resume and Stop reset separately.

## Verification & AC Proof

| ID | Implementation (file:line) | Executed Test / Command | Observed Result |
| --- | --- | --- | --- |
| REQ-18 | `src/space-view.cpp:188`, `src/space-view.cpp:425` | `pauseAndResumeControls`, `recalculateAvWhileRunningAndPaused`; native running and paused source clicks | Source clicks open the popup while running and while paused; repeated clicks keep its position. |
| REQ-22 | `src/space-view.cpp:163`, `src/space-view.cpp:254` | `pauseAndResumeControls`, `runControls`; native pause/resume | Pause and Resume clicks close the popup; the automatic endpoint leaves an open popup in place. |
| REQ-34 | `src/space-view.cpp:362` | `previewHiddenWhileRunningAndPausedAtZero`, `pauseAndResumeControls` | Preview is hidden at running t = 0, paused t = 0, and after AV changes in both states. |
| REQ-35 | `src/emission.cpp:13`, `src/space-view.cpp:155` | `recalculateAvWhileRunningAndPaused` in both modes; native frozen AV 0.5 → 1.5 | Source X equals AV × t at unchanged t; full scene equals a reference at the new AV; native displacement factor is 2.986 for a 3× AV ratio. |
| REQ-36 | `src/space-view.cpp:155`, `src/space-view.cpp:276` | `recalculateAvWhileRunningAndPaused`; native paused AV change | Image changes immediately after Enter or slider input while running and paused. |
| REQ-37 | `src/emission.cpp:168`, `src/space-view.cpp:155` | `recalculateAvWhileRunningAndPaused`, `previewHiddenWhileRunningAndPausedAtZero` | Frame stays identical across each AV change while paused and during immediate running-image capture. |
| REQ-38 | `src/space-view.cpp:155` | `recalculateAvWhileRunningAndPaused` in Drop and Slowdown; native running/paused AV changes | Recomputed source and waves apply at unchanged frame and phase in running and paused states. |
| REQ-39 | `src/run-controls.cpp:76`, `src/emission.h:60` | `runControls`, `pauseAndResumeControls` | Bar has exactly two buttons: the Play/Pause/Resume toggle and separate Stop. |
| REQ-40 | `src/run-controls.cpp:53`, `src/run-controls.cpp:107` | `pauseAndResumeControls` at DPR 1 and 2 | Running toggle shows pause bars, accessible name Pause, and active outline. |
| REQ-41 | `src/run-controls.cpp:107` | `pauseAndResumeControls`; native stopped/paused states | Stopped and paused toggles show the play triangle; stopped name Play, paused name Resume. |
| REQ-42 | `src/emission.cpp:140`, `src/emission.cpp:168` | `pauseAndResumeControls` in both modes; native pause | Toggle during a run pauses at the current frame; scene and image stay frozen. |
| REQ-43 | `src/emission.cpp:168`, `src/space-view.cpp:362` | `pauseAndResumeControls`, `previewHiddenWhileRunningAndPausedAtZero`; native 350 ms paused wait | Frame, source, waves and image stay unchanged while paused; preview stays hidden. |
| REQ-44 | `src/emission.cpp:127`, `src/emission.cpp:168` | `pauseAndResumeControls`; native paused orbit and zoom | Paused orbit and wheel zoom change view at unchanged frame; no timer reschedule while paused. |
| REQ-45 | `src/emission.cpp:178` | `pauseAndResumeControls`, `recalculateAvWhileRunningAndPaused`; native resume | Resume continues from the frozen frame and view; native source advances 13.0 px then 121.6 px without jumping to origin. |
| REQ-46 | `src/emission.cpp:155` | `pauseAndResumeControls`, `runControls`; native start | Toggle from stopped starts at frame 0, closes popup and hides preview immediately. |
| REQ-53 | `src/space-view.cpp:254` | `pauseAndResumeControls`, `stopResetsAndRetainsState`; native controls | Pause, Resume and Stop control clicks close an open popup as outside clicks and still perform their action. |
| INV-4 | `src/emission.cpp:113`, `src/emission.cpp:194` | `runControls` full run in Drop and Slowdown; paused frame tests | Endpoint remains frame 600 / t = 10 and resets to stopped frame 0. Pause near the endpoint is NOT VERIFIED separately. |
| INV-5 | `src/emission.cpp:168`, `src/space-view.cpp:392` | `pauseAndResumeControls`; native paused orbit/zoom | Camera and zoom remain controllable while paused; worldToView/projection change and are preserved through resume and Stop. |

## Review

- Executed `medium` independent two-pass review with a fresh default host subagent on the session model (no reviewer target configured; default host fallback). Covered all changed source, tests, calling wiring, ticket/PRD/UX/architecture context, `AGENTS.md`, `REVIEW.md` and `README.md`.
- Verdict: clean; no verified findings and no rejected findings. No source fix pass was needed.
- Coverage gap: no automated pause near `t = 10` followed by resume through the natural endpoint reset; recorded as NOT VERIFIED above.
