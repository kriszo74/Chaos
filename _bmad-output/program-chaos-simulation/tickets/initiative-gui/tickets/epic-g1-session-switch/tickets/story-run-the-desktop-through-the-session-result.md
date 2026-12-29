---
title: "Run the desktop through the session"
ticket: 1
status: in-progress
baseline_revision: "95d73b12e023aafe3520e03ee21d4753401d03c7"
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

## Recovery rehearsal

- Predecessor: `95d73b12e023aafe3520e03ee21d4753401d03c7`.
- Isolated checkout: `/tmp/opencode/chaos-g1-rehearsal-95d73b1`; fresh desktop build passed with GNU 13.3.0 and the existing Qt 6.12.1 toolchain.
- Serial desktop gate: `ctest --test-dir build/space-view --output-on-failure`, 12/12 passed, including both DPRs, in 543.06 seconds.
- The user inspected a copied predecessor binary on Lubuntu and confirmed both popups, rotation and zoom, pause, AV and N edits, Held, restart, Stop and the small window size; complementary display looked correct after correcting the compiled-in configuration path.
- The user also confirmed focus after window reactivation, Escape dismissal order and both popups remaining open at natural Held.
- The user confirmed that interacting with a popup or control does not move the view behind it.
- On the isolated checkout, the six prescribed native selectors passed on `DISPLAY=:0` / `QT_QPA_PLATFORM=xcb` with Qt 6.12.1: 8 passed including setup and cleanup, 0 failed or skipped.
- `resolutionPopupLayoutAndAccessibility` checks Qt accessibility roles, names, descriptions, checked states and selected geometry; it does not demonstrate actual screen-reader announcements.
- The user declined further detailed manual testing and delegated further checks.
- Owner waiver for the **pre-switch rehearsal only**: the user authorized proceeding with actual screen-reader announcements unverified. This is a waiver, not a passing observation; it does not waive the final story's human sign-off or other native checks.
- Remaining native alignment/accessibility observations are unverified.

## Implementation preparation

- The existing live writer is `EmissionClock` in `src/emission.cpp`; `SpaceView` also stores phase, frame, AV, resolution and startup flags. `src/main.cpp` opens the same legacy path for both desktop and probe.
- Switch startup, lifecycle, AV and resolution together. Publish `Session::view()` before notifying controls; translate keyed timer and paint effects at the Qt edge with one single-shot timer. Preserve the existing Qt camera and popup handling until G2.
- The legacy Qt suite uses synthetic frame and phase setters extensively. Separate synthetic fixtures from a live session before enabling the new writer; retain the assertions and selectors.
- Update Integration-owned architecture exceptions and the trusted task scope through the prescribed integration process when the switch retires old accesses. Final native sign-off, full desktop and Qt-free gates, independent review and a clean-candidate integration check remain outstanding.

## In-progress implementation

- Added a `SessionDriver` Qt edge with a precise single-shot timer, keyed wake/paint handling and serialized reentrant commands. It was first tested separately before the desktop and probe were switched.
- Added `sessionDriverLifecycleTest` in a dedicated source. Its real Qt timer exercises Drop and Slowdown, reentrant AV/N edits and paint acknowledgement, pause and Stop retention.
- `cmake --build build/space-view --parallel 3` passed; the focused test passed at both DPRs; `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` passed 10/10; the live architecture guard passed.
- The desktop and probe now open their startup bytes through `Session::open`; the session-backed clock publishes a coherent view before phase notifications. The legacy fixture path remains for existing tests.
- Dedicated Qt lifecycle checks passed for Drop and Slowdown at both DPRs, including reentrant edits, delayed paint, repeated paint acknowledgement and partial input discarded on read error. Focused startup/probe and restart checks also passed. All targets built successfully.
- With the owner's approval, removed the unused startup exceptions `gui-simulation-bridge-include-main` and `gui-simulation-bridge-ref-main` from the Integration-owned allowlist and recorded their removal in the inventory. The architecture guard passed and its fixture suite passed 125/125.
- `sessionDriverHeldEndpointTest` exercised Drop and Slowdown through frame 600, same-frame AV/N edits and Stop. It passed at both DPRs. The user-facing central `TESTING.md` remains unchanged; the GUI-owned guide lists the added selectors.
- A fresh Qt-free build in `/tmp/opencode/chaos-g1-core` passed 10/10. Native xcb selectors passed 10/10 before the subsequent callback changes. The root `TESTING.md` and `src/config.toml` matched the baseline.

## Independent review and fixes in progress

- The independent medium review identified loss of an uncommitted AV draft during frame publication. `sessionDesktopDraftInputTest` reproduced the defect in the session-backed desktop; synchronization now occurs only when AV changes and the test passes in Drop and Slowdown.
- The review identified missing stale wake and timer-count evidence. The adapter now binds each armed timeout to its wake token; `sessionDriverStaleWakeTokenTest` injects the old token in both modes and checks the actual single Qt timer. `sessionDriverStalePaintTokenTest` checks a retained old paint token. A mutation that replaced the old paint token with the current one caused the latter test to fail (frame 1 instead of 0); the corrected implementation passed.
- The review identified missing partial-read-error probe evidence. The test-only probe can inject a read failure after partial config bytes at the actual startup handoff; `startupDecoderProbeWiring` verifies that all settings fall back. This injection does not simulate an operating-system file read failure.
- The three focused review-fix selectors passed at both DPRs and the live architecture guard passed after the fixes.
- After the callback fixes, the six prescribed native selectors plus draft-input, stale wake, stale paint and session-backed Held checks passed on `DISPLAY=:0` / xcb: 12 passed including setup and cleanup, 0 failed or skipped.
- A fresh independent medium reviewer rechecked the three findings and the updated adapter. The reviewer found no verified remaining defect; the injected partial-read test remains explicitly limited to the probe startup handoff, not an actual OS read failure.
- This remains incomplete: isolated fixture audit, final full desktop and Qt-free gates, clean-candidate integration and final human sign-off remain outstanding. Do not mark the story done.
