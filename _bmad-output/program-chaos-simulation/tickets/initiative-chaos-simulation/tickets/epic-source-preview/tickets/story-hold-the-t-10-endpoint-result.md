---
title: "Hold the t = 10 endpoint"
ticket: 4
status: done
interactive: true
review: medium
baseline_revision: "50c5238cfb450e434bf5ed7683de509351cca492"
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

## Implementation

- `src/emission.h:32` adds `RunPhase::Held`. `EmissionClock` exposes `isHeld()`, emits `runStarted()` and owns the held phase (`src/emission.h:57`, `src/emission.h:65`).
- `src/emission.cpp:108` keeps the timer-driven schedule, sets the simulation frame, and at `finalFrame = 600` enters `hold()` (`src/emission.cpp:193`) instead of `reset()`. `hold()` stops the timer, invalidates elapsed time, sets `Held`, emits `phaseChanged(Held)`, and the timer callback repaints frame 600. Drop mode clamps an elapsed-time overshoot to frame 600 and displays it; Slowdown paints frame 600 and does not schedule a later frame.
- `src/emission.cpp:152` routes toggle from `Held` through `start()` (`src/emission.cpp:158`), which creates a fresh frame-0 run with retained AV and view, emits `runStarted()`, and closes the popup through the connection at `src/emission.cpp:123`. `reset()` (`src/emission.cpp:208`) still returns Stopped/Frames 0 from every phase including `Held`.
- `src/run-controls.cpp:107` outlines the toggle only while `Running` or `Paused` and outlines Stop while `Stopped` or `Held`. At `Held` the toggle shows the play icon, accessible name `Play`, and no outline; Stop is outlined.
- `src/space-view.cpp:163` keeps the popup open on the automatic `Held` transition and closes it on other phase changes through `closeSourcePopup()` (`src/space-view.cpp:173`); control clicks also close it as outside clicks in the event filter (`src/space-view.cpp:259`). The preview remains limited to `Stopped` at frame 0 (`src/space-view.cpp:367`), so it stays hidden while held and after held AV changes. Source projection, hit testing, popup opening, and clamping use the recomputed `(frame, AV)` geometry (`src/space-view.cpp:185`).
- Tests: `heldEndpointSceneAndPopup` (`src/space-view-test.cpp:1235`) covers held geometry, rendering, popup position, AV recalculation, and preview hiding; `newRunFromHeld` (`src/space-view-test.cpp:1323`) covers retained AV/view, review of held camera controls, popup lifecycle, and new-run/Stop transitions; `runControls` (`src/space-view-test.cpp:941`) covers both timing modes, Drop overshoot, held freeze, held AV changes, camera/zoom, and Stop from held; `pauseNearEndpointResumeHeld` (`src/space-view-test.cpp:1553`) pauses after frame 540 in both timing modes, verifies the frozen frame and popup, resumes, and verifies entry into `Held` at frame 600 with retained AV and preview matching the held reference.

## Verification

- `cmake --build build/space-view --parallel 3`: passed.
- `./src/compile.sh`: passed.
- `ctest --test-dir build/space-view --output-on-failure`: 2/2 targets passed (`space-view` 73.86 s; `space-view-dpr2` 84.27 s), total 158.13 s, including `pauseNearEndpointResumeHeld` at default and DPR 2 scales.
- `pauseNearEndpointResumeHeld` alone: `./build/space-view/space-view-test pauseNearEndpointResumeHeld -platform offscreen` passed 3/3 in 21.50 s.
- Native UI check: `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh` driven by `/tmp/opencode/held_native_check.py`: passed. With AV 0.25 at rest, a run reached the held endpoint with the popup open; the frozen scene changed 0 pixels outside the popup over 450 ms; the open popup stayed at its fixed position at the endpoint, through a source click, after AV 0.5 recalculation (source at expected x = 630 then 780 logical pixels), and through wheel zoom; the new-run toggle closed the popup and moved the source from the origin; Stop restored 337 preview-ring pixels; the application log stayed empty.

## Verification & AC Proof

| ID | Implementation (file:line) | Executed Test / Command | Observed Result |
| --- | --- | --- | --- |
| REQ-12 | `src/emission.cpp:208` | `stopResetsAndRetainsState`, `pauseAndResumeControls`, `runControls`; native Stop | Stop from stopped, running, paused and held returns to frame 0 at the origin with no waves, retained AV and view, closes the popup, and restores the preview. |
| REQ-13 | `src/emission.cpp:113`, `src/emission.cpp:193` | `runControls` in Drop and Slowdown (Drop overshoot skips to the endpoint); `heldEndpointSceneAndPopup`; `newRunFromHeld`; native held check | Frame stays 600 / t = 10; source is at AV × 10; ten waves have centers AV × e and radii 10 − e; the t = 0 wave has radius 10 from the origin; no reset to 0 occurs; timer stays inactive. |
| REQ-15 | `src/emission.cpp:158`, `src/space-view.cpp:155` | `runControls` both modes; `heldEndpointSceneAndPopup`; native held AV change | AV 0.5 is retained at the endpoint; held AV changes keep the set value and recompute the display. |
| REQ-16 | `src/emission.cpp:193`, `src/emission.cpp:208` | `runControls` held view comparisons; `newRunFromHeld`; native zoom/Stop | Camera orientation and zoom projection stay equal through the endpoint and Stop. |
| REQ-17 | `src/space-view.cpp:193`, `src/space-view.cpp:427` | `heldEndpointSceneAndPopup`; `runControls` held source click; native held source click | The frozen source remains clickable; clicking it opens or keeps the fixed popup open. |
| REQ-22 | `src/space-view.cpp:163`, `src/space-view.cpp:259` | `runControls` open popup at endpoint; `stopResetsAndRetainsState`; `pauseAndResumeControls`; native endpoint check | Automatic hold keeps the popup visible at its fixed screen position; Stop, Pause and Resume clicks close it as outside clicks. |
| REQ-24 | `src/emission.cpp:123`, `src/emission.cpp:158`, `src/space-view.cpp:163` | `stopResetsAndRetainsState`; `newRunFromHeld`; native new run | New runs from stopped and from held close the popup and emit `runStarted`; the held run starts at t = 0. |
| REQ-32 | `src/space-view.cpp:367`, `src/emission.cpp:208` | `runControls` held/Stop states; `heldEndpointSceneAndPopup`; `newRunFromHeld`; native Stop | Preview stays hidden at held; Stop restores it with the retained AV (337 ring pixels natively). |
| REQ-34 | `src/space-view.cpp:367` | `newRunFromHeld` running-zero check; `previewHiddenWhileRunningAndPausedAtZero`; `runControls`; native run | Preview is hidden immediately at running frame 0 and stays hidden while running, paused and held, including after AV changes. |
| REQ-35 | `src/emission.cpp:13`, `src/space-view.cpp:155` | `heldEndpointSceneAndPopup` geometry and scene checks; `runControls` held field/slider changes; native AV 0.25 → 0.5 | Source and all ten positive-radius waves recompute from simulation time 0 with the new AV at unchanged frame 600. |
| REQ-36 | `src/space-view.cpp:155`, `src/space-view.cpp:300` | `heldEndpointSceneAndPopup` reference-scene comparisons; `runControls` held image change; native held AV diff | The held display updates immediately after an accepted AV change. |
| REQ-37 | `src/space-view.cpp:155` | `runControls` held phase/frame/timer assertions; `heldEndpointSceneAndPopup`; native held wait | AV changes keep simulation time at 10, phase `Held`, and the timer stopped. |
| REQ-38 | `src/space-view.cpp:155` | `recalculateAvWhileRunningAndPaused`; `heldEndpointSceneAndPopup`; `runControls`; native held change | AV changes recompute displayed state at the current simulation time while running, paused and held without changing time or phase. |
| REQ-41 | `src/run-controls.cpp:107` | `runControls` held control state; `pauseAndResumeControls`; `newRunFromHeld` | Toggle shows the play icon while stopped, paused and held; accessible names are `Play` when stopped/held and `Resume` when paused. At held the toggle is unoutlined and Stop is outlined. |
| REQ-44 | `src/space-view.cpp:397`, `src/space-view.cpp:448` | `runControls` held orbit/zoom; `newRunFromHeld` held wheel/orbit; native held zoom | Camera orbit and wheel zoom reproject the frozen scene while simulation time stays 10 and phase stays held; the timer stays stopped. |
| REQ-46 | `src/emission.cpp:152`, `src/emission.cpp:158`, `src/run-controls.cpp:107` | `newRunFromHeld`; native new-run check | Toggle at held starts a fresh run at frame 0 with retained AV and view, closes the popup, hides the preview, shows pause/outline with name `Pause`, and moves the source along +x. |
| INV-4 | `src/emission.cpp:113`, `src/emission.cpp:152`, `src/emission.cpp:193`, `src/emission.cpp:208` | `runControls` both timing modes; `newRunFromHeld`; `pauseNearEndpointResumeHeld`; native held wait | Endpoint remains fixed at t = 10 and held until Stop or a new run; pausing near t = 10 and resuming enters `Held` at frame 600 without reset; no timer event, repaint or wait advances or resets it. |
| INV-5 | `src/space-view.cpp:397`, `src/space-view.cpp:448` | `runControls`, `newRunFromHeld`; native zoom and Stop | Viewer camera and zoom controls remain usable in every phase including the held endpoint and are preserved across Stop and new runs. |

## Review

- Executed `medium` independent two-pass review with one fresh default host subagent on the session model (no reviewer target configured; default host fallback). Covered `src/emission.h`, `src/emission.cpp`, `src/run-controls.h`, `src/run-controls.cpp`, `src/space-view.h`, `src/space-view.cpp`, `src/space-view-test.cpp`, `src/main.cpp`, `CMakeLists.txt`, `src/config.toml`, the ticket, epic, UX companion, architecture, `AGENTS.md`, `REVIEW.md` and `README.md`. Unrelated working-tree changes (`_bmad/custom/rules.toml`, `opencode.jsonc`) were excluded.
- Verdict: clean; zero confirmed defects. Rejected/non-findings: the in-progress result stub was not a code defect; popup field text is resynchronized on every open; keyboard activation matches the baseline `NoFocus` control contract; the source may pass behind the fixed popup because the UX and architecture allow that.
- Coverage gaps: none for the selected medium depth. Native X11 behavior was verified by the executed script and not re-derived from the diff.
