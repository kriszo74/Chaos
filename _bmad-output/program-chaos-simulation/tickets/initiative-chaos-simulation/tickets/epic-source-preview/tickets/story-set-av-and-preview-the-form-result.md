---
title: "Set AV and preview the form"
ticket: 1
status: done
baseline_revision: "96eefb778a54bd99f9d7f5383c4a697775f50003"
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
review: medium
interactive: true
---

## Implementation

- Session-only AV and an independently parsed `preview_count` setting.
- Source click/drag arbitration, fixed clamped popup and AV controls.
- Uniformly scaled miniature preview at stopped frame zero.
- Later stories own run-time movement, endpoint reset, pause and recalculation.

## Verification

- `cmake --build build/space-view --parallel 3`: passed.
- `ctest --test-dir build/space-view --output-on-failure`: 1/1 test target passed.
- `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test previewConfiguration sourcePopup previewAndGestures popupAtMinimumViewSize resizeKeepsSourceAndControlsAccessible -platform offscreen`: 7 passed, 0 failed.
- `timeout --signal=INT 3s ./src/run.sh -platform offscreen`: started without output; timeout terminated the application, exit 124.
- Native UI: `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh`; clicked the source on the X display and entered `7.25`. The popup opened, the field showed `7.25`, the slider reached 5, and the preview changed to a cone. The test process was terminated with SIGTERM after inspection.
- `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test previewAndGestures -platform offscreen`: 3 passed, 0 failed.
- Preview geometry correction: circle radii now stay fixed across AV; only their centers move left by `AV × radius`. `previewAndGestures` checks fixed-size ring positions at AV 0, 0.5 and 1 at both DPR 1 and 2.
- Native UI: opened the popup at 960 × 640, resized to 272 × 264, and clicked Play; the popup moved clear of the source and controls, closed on Play, and the run started.
- Follow-up (2026-12-25): `./build/space-view/space-view-test restartDoesNotPersistAv -platform offscreen` passed 3/3 in 104 ms; `ctest --test-dir build/space-view --output-on-failure` passed 2/2 (`space-view` 74.02 s; `space-view-dpr2` 83.70 s), including the restart test at default and DPR 2 scales.
- Follow-up (2026-12-25): `./build/space-view/space-view-test previewCircleGeometry -platform offscreen` passed 3/3 in 41 ms; `ctest --test-dir build/space-view --output-on-failure` passed 2/2 (`space-view` 73.98 s; `space-view-dpr2` 82.49 s). Exact geometry assertions cover counts 3–5, AV 0, 0.25, 0.5, 1, 1.5 and 7.25, orbit and zoom.
- NOT VERIFIED: exhaustive visual measurements for every specified AV/count combination. Exact preview geometry is asserted directly in `previewCircleGeometry`; image checks compare representative rendered combinations.

## Verification & AC Proof

The named tests below ran in the `ctest` target; the preview and interaction tests also ran at DPR 2.

| ID | Implementation | Evidence |
| --- | --- | --- |
| REQ-01 | `src/space-view.h` | `sourcePopup`: new view AV is 0. |
| REQ-02 | `src/space-view.h`, `src/main.cpp`, `CMakeLists.txt` | `restartDoesNotPersistAv` (`src/space-view-test.cpp:450`): two separate `chaos-session-probe` processes using the `main.cpp` startup path print `av=7.25` after setting AV and `av=0` in the fresh process; `sourcePopup` also shows a fresh `SpaceView` starts at 0. |
| REQ-03 | `src/space-view.cpp:155` | `sourcePopup`, `previewAndGestures`: invalid and negative values rejected. |
| REQ-17 | `src/space-view.cpp:389` | `sourcePopup` and native source click. |
| REQ-19 | `src/space-view.cpp:389` | `sourcePopup` and native source click. |
| REQ-20 | `src/space-view.cpp:42` | `previewAndGestures` uses close control. |
| REQ-21 | `src/space-view.cpp:181` | `resizeKeepsSourceAndControlsAccessible` and native resize. |
| REQ-22 | `src/space-view.cpp:219` | `sourcePopup`, `previewAndGestures`, native Play. |
| REQ-23 | `src/space-view.cpp:42` | `previewAndGestures` uses close control. |
| REQ-25 | `src/space-view.cpp:54` | `sourcePopup`: slider range and step representation. |
| REQ-26 | `src/space-view.cpp:67` | `sourcePopup`: changing slider applies 0.5. |
| REQ-27 | `src/space-view.cpp:60` | `sourcePopup`: field appears alongside slider. |
| REQ-28 | `src/space-view.cpp:71` | `sourcePopup` and native entry of 7.25. |
| REQ-29 | `src/space-view.cpp:71` | `sourcePopup` and native Enter. |
| REQ-30 | `src/space-view.cpp:71` | `sourcePopup`: invalid entries restore 7.25. |
| REQ-31 | `src/space-view.cpp:96` | `sourcePopup`: exact field, capped and rounded slider. |
| REQ-32 | `src/space-view.cpp:331` | `previewAndGestures`: stopped images differ by count. |
| REQ-33 | `src/space-view.cpp:331` | `previewAndGestures` and native AV 7.25 preview. |
| REQ-47 | `src/space-view.cpp:389` | `sourcePopup`: repeated click retains position. |
| REQ-48 | `src/main.cpp` and `src/emission.cpp` | `previewConfiguration`: valid counts 3–5. |
| REQ-49 | `src/emission.cpp` | `previewConfiguration`: missing, fractional, malformed and out-of-range values default to 4. |
| REQ-50 | `src/space-view.cpp:305`, `src/space-view.cpp:389`, `src/space-view.h:43` | `previewCircleGeometry` (`src/space-view-test.cpp:2081`): exact radius and center assertions for counts 3–5, AV 0, 0.25, 0.5, 1, 1.5 and 7.25, after orbit and zoom, and empty outside stopped frame 0; `previewAndGestures`: representative rendered images at count 3–5 and AV 0, 0.5, 1, 7.25. |
| REQ-51 | `src/space-view.cpp:181` | `resizeKeepsSourceAndControlsAccessible`, native resize. |
| REQ-52 | `src/space-view.cpp:229` | `sourcePopup`: Escape closes. |
| REQ-53 | `src/space-view.cpp:234` | `sourcePopup`: outside click closes. |

## Review

Independent medium review covered the changed source, direct callers, tests and story context. Its confirmed small-window overlap finding was fixed after the author approved a larger minimum and the resize-position exception. Verification was rerun after the fix. No other findings were reported.
