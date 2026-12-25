---
title: "Forrás-előnézet (source preview)"
template: prd-epic
label: "Epic PRD"
version: 1.2.1
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
status: final
created: "2026-12-24"
updated: "2026-12-25"
sources:
  - "_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/glossary.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-source-preview/epic-source-preview.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/epic-point-emission.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/epic-run-control.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md"
  - "src/config.toml"
  - "src/emission.cpp"
  - "src/run-controls.cpp"
  - "src/main.cpp"
---

# Forrás-előnézet (source preview)

## Table of Contents

- [Context](#context) — purpose, scope, inherited constraints
- [Invariants](#invariants) — binding rules
- [Journeys and flows](#journeys-and-flows) — previewing, moving the forrás, pausing and recalculating
- [Requirements](#requirements) — testable behavior
- [Rules, edge cases and failure modes](#rules-edge-cases-and-failure-modes) — state edges, invalid input and held endpoint
- [Instrumentation](#instrumentation) — verification
- [Seams](#seams) — point emission, run control and space view
- [Changes to the parent](#changes-to-the-parent) — superseded rules and replan input
- [Chunky story slice map](#chunky-story-slice-map) — proposed slices and coverage
- [Open questions](#open-questions) — resolved notes

## Context

This epic delivers **forrás-előnézet** (source preview): the viewer sets the jelenpont's AV (absolut velocity) from a popup opened by clicking the forrás, previews the resulting form while stopped at t = 0, pauses the run, and sees AV changes recalculated retroactively at an unchanged simulation time. It promotes the brief's Vision entries for **Moving source and AV**, **Forrás-előnézet**, and **Pillanatállj** into current scope. At the run endpoint `t = 10` simulation time units, the simulation stops and remains at `t = 10` with the jelenpont and emitted léthullámok frozen there; it does not reset to the initial state at `t = 0`.

The epic belongs to the [Chaos Simulation initiative](../initiative-chaos-simulation.md) and uses its [glossary](../glossary.md). The jelenpont (also called the forrás) is the single emitting point. AV is the dimensionless ratio of the jelenpont's speed to the expansion of a léthullám, whose expansion rate is taken as 1. At AV = 0 the jelenpont stays at the origin and the form is symmetric; at AV = 0.5 the léthullámok become denser in the direction of motion and the múlttérsűrűség (past-space density) grows; at AV = 1 the jelenpont moves together with the eseményhorizont (event horizon); above 1 a conical form develops. AV defaults to 0 and is not persisted across application restarts.

Emanáció (emanation) is the fundamental measure of simulation time: `t` is measured in simulation time units, and the léthullám emitted at `t = 0` has radius `t` simulation distance units from its own emission center. Thus at `t = 10` its radius is 10, independently of AV and elapsed real time. The run endpoint is `t = 10`: by default this corresponds to 10 seconds of real time, but performance problems may extend elapsed real time and future acceleration or slowdown may change it. Geometry retains its proportions regardless of timing mode; implementing future acceleration or slowdown is not part of this epic. At `t = 10` the run enters a **held endpoint state**: simulation time stays at 10, the jelenpont stays at its `t = 10` position, and every emitted léthullám stays centered at its emission position with its `t = 10` radius (the wave emitted at `t = 0` has radius 10). AV and camera and zoom settings are retained. The held state lasts until the viewer presses Stop to return to `t = 0` or starts a new run.

The initiative has no target OKRs. This epic owns the forrás-előnézet capability; the initiative replan adds its capability and epic entry. It inherits [fixed run length (INV-4)](../initiative-chaos-simulation.md#invariants) and [viewer control (INV-5)](../initiative-chaos-simulation.md#invariants), and it replaces the fixed-origin rule of [fixed first point (INV-2)](../initiative-chaos-simulation.md#invariants) as recorded under [Changes to the parent](#changes-to-the-parent). Outside this epic: presets and AV persistence, several points, pulsation and rotation, light control, changing the `t = 10` endpoint, future acceleration or slowdown, the full UI shell, log viewer and settings, and direct viewer movement of the jelenpont apart from AV.

## Invariants

Inherit [distance as delay (INV-3)](../initiative-chaos-simulation.md#invariants), [fixed run length (INV-4)](../initiative-chaos-simulation.md#invariants), and [viewer control (INV-5)](../initiative-chaos-simulation.md#invariants). For INV-4, the fixed endpoint is `t = 10` simulation time units; reaching it holds the simulation at `t = 10` until Stop or a new run and does not reset it to `t = 0`; it is not a guarantee of 10 elapsed real seconds. The initiative, epic ticket, and accepted architecture have been reconciled with the time-unit terminology; they still need alignment with the held-endpoint rule as recorded under [Changes to the parent](#changes-to-the-parent). This epic adds no local invariant; it replaces [fixed first point (INV-2)](../initiative-chaos-simulation.md#invariants) with the moving jelenpont proposed in [Changes to the parent](#changes-to-the-parent).

## Journeys and flows

**UJ-1 — Set AV and preview the form at rest:** The viewer opens the application at t = 0. The jelenpont sits at the origin with no emitted léthullámok, AV is 0, and the configured number of small circles previews the symmetric form on the point (default 4; 3 to 5 allowed) (REQ-01, REQ-04, REQ-06, REQ-32, REQ-48, REQ-49). The viewer clicks the forrás; a source-preview popup opens near it with a close control, keeps its screen position except for resize clamping or the minimum movement needed to keep the source hit target and run controls accessible, and remains fully inside the view even near a view edge or after resize (REQ-17, REQ-19, REQ-20, REQ-21, REQ-51). The AV slider spans 0 to 5 in 0.05 steps and applies immediately when dragged; the number field beside it shows the applied AV (REQ-25, REQ-26, REQ-27, REQ-31). The viewer enters 7.25 in the number field and presses Enter: AV becomes 7.25, the field shows 7.25, the slider sits at 5, and the preview circles change to the miniature wave-family form for that AV (REQ-28, REQ-29, REQ-31, REQ-33, REQ-50). Entering a negative value or non-numeric text is rejected and restores the current AV in the field (REQ-03, REQ-30). The viewer closes the popup with the close control, Escape, or a click outside it; AV stays set for the session, and a repeated click on the forrás while the popup is open keeps the popup at its current position (REQ-02, REQ-22, REQ-23, REQ-47, REQ-52, REQ-53). Value moment: the viewer sees the developing form for any non-negative AV before starting a run.

**UJ-2 — Run with AV and watch the moving forrás:** With AV set, the viewer starts a run. If the popup is open, it closes; the preview circles disappear immediately when the run starts, even if simulation time is still 0 (REQ-24, REQ-34). The jelenpont moves along the positive x axis at AV times the léthullám expansion rate; each new léthullám starts at the jelenpont's current position and stays centered at that emission position (REQ-05, REQ-07, REQ-08). At AV = 0 the jelenpont stays at the origin with a symmetric form; at AV = 0.5 the léthullámok are denser ahead and the múlttérsűrűség grows; at AV = 1 the jelenpont rides the eseményhorizont; above 1 a conical form develops (REQ-06, REQ-09, REQ-10, REQ-11). The viewer presses Stop mid-run: the simulation returns to t = 0 with the jelenpont at the origin and no emitted léthullámok, keeps the set AV, keeps the camera and zoom settings, and shows the preview again (REQ-12, REQ-14, REQ-16, REQ-32). If the run reaches `t = 10` instead, the simulation stops and holds at `t = 10`: the jelenpont and every emitted léthullám stay frozen at their `t = 10` positions and radii, AV and camera and zoom are retained, the popup stays open if it was open, and the preview stays hidden (REQ-13, REQ-15, REQ-16, REQ-22, REQ-32, REQ-34). At the held endpoint the viewer presses Stop to return to `t = 0` with the preview restored, or activates the Play/Pause toggle to start a new run from `t = 0` with the retained AV and view (REQ-12, REQ-41, REQ-46). Value moment: the viewer compares the forms across AV regimes while the run stays bounded at `t = 10` and the endpoint remains inspectable at `t = 10`.

**UJ-3 — Pause and inspect the frozen state:** While the simulation runs, the control bar shows a Play/Pause toggle with the pause icon and a separate Stop button (REQ-39, REQ-40). The viewer presses the toggle: simulation time freezes at its current value, the jelenpont and all léthullámok stop, and the toggle changes to the play icon (REQ-41, REQ-42, REQ-43). The viewer moves the camera and changes zoom while the simulation stays paused (REQ-44). Pressing the toggle again resumes from the same frozen simulation time without a reset, and the pause icon returns (REQ-40, REQ-45). The Stop button remains separate and resets the simulation from any phase, including while paused or held at `t = 10` (REQ-39, REQ-12). If the popup is open, clicking Stop, pause or resume closes it as a click outside both the popup and the forrás (REQ-22, REQ-53). At the held `t = 10` endpoint, the jelenpont and waves are already frozen, the toggle shows the play icon, camera and zoom remain usable, and activating the toggle starts a new run from `t = 0` (REQ-13, REQ-41, REQ-44, REQ-46). Value moment: the viewer studies a chosen simulation instant from any angle without losing the run.

**UJ-4 — Change AV retroactively while running, paused or held:** While the simulation runs, is paused, or is held at the `t = 10` endpoint, the viewer clicks the jelenpont; the popup opens near its current position and keeps its screen position except for resize clamping or the minimum movement needed to keep the source hit target and run controls accessible, instead of following the jelenpont (REQ-17, REQ-18, REQ-19, REQ-21). The viewer drags the slider or enters a value with Enter. The simulation recomputes the jelenpont position and all emitted léthullámok at the unchanged simulation time using the new AV from t = 0, displays the recalculated state immediately, and does not restart or reset the time; the preview circles stay hidden while running, paused, or held, including at simulation time 0 while running or paused and at the held endpoint (REQ-26, REQ-29, REQ-34, REQ-35, REQ-36, REQ-37, REQ-38). A repeated click on the forrás does not move or close the popup; Stop, pause and resume button clicks close it as outside clicks, while the automatic `t = 10` endpoint hold alone does not close it (REQ-22, REQ-47, REQ-53). At the held endpoint an accepted AV change recomputes the displayed state at `t = 10` and the simulation stays held at `t = 10` (REQ-13, REQ-35, REQ-36, REQ-37, REQ-38). After Stop, the jelenpont is back at the origin with no waves, the new AV is retained, and the preview shows the new form at t = 0 (REQ-12, REQ-14, REQ-32). Value moment: the viewer tunes the interaction in place without losing the current simulation instant.

## Requirements

- **REQ-01 — Default AV:** WHEN the application starts, the simulation shall set AV to 0.
- **REQ-02 — AV not persisted:** The simulation shall not store AV across application restarts.
- **REQ-03 — Non-negative AV:** The simulation shall accept only AV values of 0 or greater.
- **REQ-04 — Origin at t = 0:** WHEN the simulation is at simulation time 0, the simulation shall position the jelenpont at the origin (0,0,0).
- **REQ-05 — AV motion:** WHILE the simulation advances, the simulation shall move the jelenpont along the positive x axis at AV times the léthullám expansion rate.
- **REQ-06 — Symmetric at AV 0:** WHILE AV is 0, the simulation shall keep the jelenpont at the origin and the emitted form symmetric around the origin.
- **REQ-07 — Emission position:** WHEN the simulation emits a new léthullám, the simulation shall start the léthullám at the jelenpont's current position.
- **REQ-08 — Fixed wave center:** The simulation shall keep each emitted léthullám centered at its emission position. The léthullám emitted at `t = 0` shall have radius `t` simulation distance units from that center, independently of AV and elapsed real time.
- **REQ-09 — Growing past-space density:** WHILE AV is greater than 0 and less than 1, the simulation shall increase the density of léthullámok in the positive x direction and increase the múlttérsűrűség.
- **REQ-10 — Event horizon at AV 1:** WHILE AV is 1, the simulation shall move the jelenpont together with the eseményhorizont, without visual distortion separating the jelenpont from the horizon.
- **REQ-11 — Conical form above AV 1:** WHILE AV is greater than 1, the simulation shall form a conical shape from the emitted léthullámok.
- **REQ-12 — Stop reset from any phase:** WHEN the viewer presses Stop in any phase — stopped at t = 0, running, paused, or held at the `t = 10` endpoint — the simulation shall enter the initial simulation state at simulation time 0, with the jelenpont at the origin and no emitted léthullámok.
- **REQ-13 — Endpoint hold:** WHEN the simulation reaches `t = 10` simulation time units, the simulation shall stop advancing and remain at `t = 10`, with the jelenpont and every emitted léthullám frozen at their `t = 10` positions, centers and radii, and shall not reset to simulation time 0.
- **REQ-14 — Stop retains AV:** WHEN the viewer presses Stop, the simulation shall retain the set AV.
- **REQ-15 — Endpoint retains AV:** WHEN the simulation reaches `t = 10` simulation time units and holds there, the simulation shall retain the set AV.
- **REQ-16 — Stop and endpoint preserve view:** WHEN the viewer presses Stop or the simulation reaches and holds at `t = 10` simulation time units, the simulation shall preserve the camera and zoom settings.
- **REQ-17 — Clickable while stopped or held:** WHILE the simulation is stopped at t = 0 or held at the `t = 10` endpoint, the simulation shall accept a click on the jelenpont.
- **REQ-18 — Clickable while running or paused:** WHILE the simulation is running or paused, the simulation shall accept a click on the jelenpont.
- **REQ-19 — Popup opens:** WHEN the viewer clicks the jelenpont, the simulation shall open the source-preview popup near the jelenpont.
- **REQ-20 — Popup close control:** The source-preview popup shall include a close control.
- **REQ-21 — Fixed popup position:** WHILE the source-preview popup is open, the simulation shall keep its screen position without following the jelenpont, except for resize clamping and the minimum additional movement needed to keep the source hit target and run controls accessible.
- **REQ-22 — Popup lifetime:** The simulation shall keep the source-preview popup open until the viewer activates its close control, presses Escape, clicks outside both the popup and the jelenpont, or starts a new run. Stop, pause and resume button clicks close it as outside clicks; reaching and holding at the automatic `t = 10` endpoint alone shall not close it.
- **REQ-23 — Close control action:** WHEN the viewer activates the popup's close control, the simulation shall close the source-preview popup.
- **REQ-24 — Close on run start:** WHEN the viewer starts a new run, the simulation shall close the source-preview popup.
- **REQ-25 — AV slider range:** The source-preview popup shall contain an AV slider with a range from 0 to 5 and a step of 0.05.
- **REQ-26 — Slider applies immediately:** WHEN the viewer moves the AV slider, the simulation shall apply the selected AV immediately.
- **REQ-27 — Number field:** The source-preview popup shall contain a number field beside the AV slider.
- **REQ-28 — Number field range:** The number field shall accept any AV value of 0 or greater, including values greater than 5.
- **REQ-29 — Enter applies value:** WHEN the viewer enters an AV value in the number field and presses Enter, the simulation shall apply the entered AV.
- **REQ-30 — Invalid entry:** IF the number-field entry is negative or is not a number, THEN the simulation shall keep the current AV and restore the number field to the current AV.
- **REQ-31 — Control display:** WHEN the source-preview popup opens or the simulation applies an AV, the simulation shall display the current AV in the number field and set the AV slider to the current AV capped at 5.
- **REQ-32 — Preview at t = 0:** WHILE the simulation is stopped in the initial state at simulation time 0 (not running, paused, or held at the `t = 10` endpoint), the simulation shall display the configured number of small circles on the jelenpont as a miniature wave-family preview of the form that develops for the current AV.
- **REQ-33 — Preview update at t = 0:** WHEN the simulation applies an AV while stopped in the initial state at simulation time 0, the simulation shall update the preview circles immediately to show the form for the new AV.
- **REQ-34 — Preview hidden after start:** WHEN a run starts, the simulation shall immediately hide the preview circles; WHILE running, paused, or held at the `t = 10` endpoint, it shall not display them, even while simulation time is 0 during a run or pause.
- **REQ-35 — Retroactive recalculation:** WHEN the viewer changes AV, the simulation shall recompute the jelenpont position and all emitted léthullámok at the current simulation time using the new AV from simulation time 0.
- **REQ-36 — Immediate recalculation display:** WHEN the simulation recomputes the state for a new AV, the simulation shall display the recomputed state immediately.
- **REQ-37 — Unchanged simulation time:** WHEN the viewer changes AV, the simulation shall keep the current simulation time unchanged.
- **REQ-38 — Recalculation in run, pause and held endpoint:** WHILE the simulation is running, paused, or held at the `t = 10` endpoint, the simulation shall apply AV changes to the displayed state at the current simulation time while keeping simulation time and phase unchanged.
- **REQ-39 — Control bar contents:** The control bar shall contain a Play/Pause toggle and a separate Stop button.
- **REQ-40 — Running toggle icon:** WHILE the simulation runs, the Play/Pause toggle shall display the pause icon.
- **REQ-41 — Stopped, paused or held toggle icon:** WHILE the simulation is stopped, paused, or held at the `t = 10` endpoint, the Play/Pause toggle shall display the play icon.
- **REQ-42 — Pause action:** WHEN the viewer activates the Play/Pause toggle while the simulation runs, the simulation shall pause at the current simulation time.
- **REQ-43 — Paused state:** WHILE the simulation is paused, the simulation shall keep simulation time, the jelenpont, and the léthullámok frozen.
- **REQ-44 — Camera while paused or held:** WHILE the simulation is paused or held at the `t = 10` endpoint, the simulation shall allow the viewer to control the camera and zoom.
- **REQ-45 — Resume:** WHEN the viewer activates the Play/Pause toggle while the simulation is paused, the simulation shall resume from the frozen simulation time.
- **REQ-46 — Start from stopped or held endpoint:** WHEN the viewer activates the Play/Pause toggle while the simulation is stopped at simulation time 0 or held at the `t = 10` endpoint, the simulation shall start a new run from the initial simulation state at simulation time 0 with the retained AV and view.
- **REQ-47 — Repeated source click:** WHEN the viewer clicks the jelenpont while the source-preview popup is open, the simulation shall keep the popup open at its current screen position.
- **REQ-48 — Configurable preview count:** The simulation shall read the preview circle count from the program's `src/config.toml` at startup.
- **REQ-49 — Preview count fallback:** IF `src/config.toml` is missing or its preview circle count is not an integer from 3 to 5, THEN the simulation shall use 4 preview circles.
- **REQ-50 — Preview wave-family arrangement:** The simulation shall draw the preview circles as a miniature wave family: concentric around the jelenpont at AV 0, denser toward the positive x axis as AV increases, tangent at the jelenpont at AV 1, and spread into a cone above AV 1.
- **REQ-51 — Popup stays inside view:** WHEN the source-preview popup opens near a view edge or the view is resized while the popup is open, the simulation shall position the popup fully inside the view.
- **REQ-52 — Escape closes popup:** WHEN the source-preview popup is open and the viewer presses Escape, the simulation shall close the source-preview popup.
- **REQ-53 — Outside click closes popup:** WHEN the source-preview popup is open and the viewer clicks outside the popup and outside the jelenpont, the simulation shall close the source-preview popup.

## Rules, edge cases and failure modes

| Case | Expected behavior |
| --- | --- |
| Application startup | Simulation time is 0, the jelenpont is at the origin, no léthullámok exist, AV is 0, the preview circles are visible, and the popup is closed. AV from a prior session is not restored (REQ-01, REQ-02, REQ-04, REQ-32). |
| Preview count setting | `src/config.toml` supplies the preview circle count at startup; a valid integer 3 to 5 is used; changes take effect at the next start; the preview count and frame-handling settings validate independently (REQ-48). |
| Missing config or invalid preview count | If `src/config.toml` is missing, or the preview count is missing, non-numeric, fractional, or outside 3 to 5, the preview uses 4 circles (REQ-49). |
| Preview arrangement | At AV 0 the circles are concentric around the jelenpont; as AV increases they shift toward +x and become denser in the direction of motion; at AV 1 they are tangent at the jelenpont; above AV 1 they spread into a cone (REQ-50). |
| AV = 0 | The jelenpont stays at the origin and the emitted form is symmetric; the preview at t = 0 is symmetric (REQ-06, REQ-32). |
| AV = 0.5 | Léthullámok are denser in the positive x direction and the múlttérsűrűség grows relative to AV = 0 (REQ-09). |
| AV = 1 | The jelenpont moves together with the eseményhorizont; the display preserves their coincidence without distortion (REQ-10). |
| AV > 1 | The emitted léthullámok form a conical shape; values above 5 are reachable through the number field (REQ-11, REQ-28). |
| Negative or non-numeric number-field entry confirmed with Enter | The current AV stays unchanged and the number field is restored to the current AV (REQ-03, REQ-30). |
| AV > 5 entered in the number field | Enter applies the value immediately; the number field shows the applied value and the slider sits at its maximum 5 (REQ-29, REQ-31). |
| Slider moved while AV > 5 | The slider value in 0.05 steps applies immediately and the number field shows the new value (REQ-25, REQ-26, REQ-31). |
| AV changed while stopped at t = 0 | The preview circles update immediately for the new AV; the jelenpont stays at the origin and no léthullámok appear (REQ-32, REQ-33). |
| AV changed while running | The jelenpont and every emitted léthullám are recomputed for the unchanged simulation time from t = 0 with the new AV; the result appears immediately; t is not reset; preview circles stay hidden (REQ-34, REQ-35, REQ-36, REQ-37, REQ-38). |
| AV changed while paused | The same recalculation appears immediately at the frozen simulation time; the simulation stays paused; resuming continues from that time with the new AV; preview circles stay hidden (REQ-34, REQ-35, REQ-36, REQ-38, REQ-43, REQ-45). |
| AV changed while held at the t = 10 endpoint | The jelenpont and every emitted léthullám are recomputed at `t = 10` with the new AV from t = 0; the result appears immediately; simulation time stays 10 and the run stays held at `t = 10`; preview circles stay hidden (REQ-13, REQ-34, REQ-35, REQ-36, REQ-37, REQ-38). |
| Several AV changes in quick succession | Each slider move or Enter applies immediately and the final displayed state matches the last applied AV at the unchanged time (REQ-26, REQ-29, REQ-35, REQ-36). |
| Run starts at t = 0, or is paused before time advances | The preview disappears immediately on start and remains hidden while running or paused, even if simulation time is still 0; AV changes in either state do not show it (REQ-32, REQ-34). |
| Popup open while stopped, then Play starts a run | The popup closes, the preview circles disappear, and the new run starts at t = 0 with the current AV (REQ-24, REQ-34, REQ-46). |
| Popup open while running or paused; source moves or camera moves | The popup keeps its screen position except for resize clamping or the minimum movement needed to keep the source hit target and run controls accessible; it does not follow the jelenpont; it closes on the specified close actions or a new run (REQ-21, REQ-22). |
| Popup near a view edge or view resized while open | The popup stays fully inside the view; on resize it moves only as needed for that and to keep the source hit target and run controls accessible. It never follows the jelenpont (REQ-21, REQ-51). |
| Click on the jelenpont while the popup is open | The popup stays open at its current screen position (REQ-47). |
| Escape or click outside the popup while it is open | Escape closes the popup; a click outside both the popup and the jelenpont also closes the popup (REQ-52, REQ-53). |
| Stop while the popup is open | The Stop button click closes the popup as an outside click and resets the simulation from any phase to `t = 0` (REQ-12, REQ-22, REQ-53). |
| Endpoint reached while the popup is open | The run stops and holds at `t = 10` with the jelenpont and emitted léthullámok frozen at their `t = 10` positions, centers and radii, AV and view retained; the popup stays open and no preview is shown (REQ-13, REQ-15, REQ-16, REQ-22, REQ-32, REQ-34). |
| Endpoint reached while the popup is closed | The run stops and holds at `t = 10`; the popup stays closed; clicking the frozen jelenpont opens it near its `t = 10` position (REQ-13, REQ-17, REQ-19). |
| Held endpoint with popup open or opened | The frozen jelenpont remains clickable; the popup stays at its current screen position or opens near the jelenpont; AV changes apply at unchanged `t = 10`; the held state remains until Stop or a new run (REQ-17, REQ-21, REQ-35, REQ-37, REQ-38, REQ-47). |
| Play/Pause toggle at the held endpoint | The toggle shows the play icon; activating it starts a new run from `t = 0` with the retained AV and view, closes the popup, and hides the preview immediately (REQ-24, REQ-34, REQ-41, REQ-46). |
| Pause during a run | Simulation time, the jelenpont, and all léthullámok freeze; camera and zoom still work; the toggle shows the play icon; the pause button click closes the popup if open as an outside click (REQ-22, REQ-40, REQ-41, REQ-42, REQ-43, REQ-44, REQ-53). |
| Resume while the popup is open | The resume button click closes the popup as an outside click; the simulation resumes from the frozen time (REQ-22, REQ-45, REQ-53). |
| Pause near the endpoint | Paused time does not advance; resuming continues toward `t = 10` simulation time units; reaching it stops and holds the run at `t = 10` as specified, without resetting to 0 (REQ-13, REQ-43, REQ-45, INV-4). |
| Stop while paused | Stop resets to t = 0 with the jelenpont at the origin, no léthullámok, AV retained, and camera and zoom preserved (REQ-12, REQ-14, REQ-16). |
| Stop while held at the t = 10 endpoint | Stop returns to the initial state at t = 0 with the jelenpont at the origin, no emitted léthullámok, AV retained, camera and zoom preserved, the popup closed if open, and the preview visible again (REQ-12, REQ-14, REQ-16, REQ-22, REQ-32, REQ-53). |
| Stop while stopped at t = 0 | The initial state stays at t = 0 with the jelenpont at the origin and no emitted léthullámok; AV and view are retained, and an open popup closes as an outside click (REQ-12, REQ-14, REQ-16, REQ-22, REQ-53). |
| Frame dropping or slowdown mode | Both existing frame-handling modes remain unchanged; pause freezes simulation time in both modes, and reaching `t = 10` displays the exact `t = 10` state even if frame dropping would skip the final frame, holding it until Stop or a new run (REQ-13, INV-4; see [Seams](#seams)). |

## Instrumentation

No target OKRs or production telemetry are specified. Verify the AV default, non-persistence across restart, origin at t = 0, source motion and wave centers, the forms at AV 0, 0.5, 1 and above 1, and the Stop and `t = 10` behavior with retained AV and preserved camera and zoom through repeatable tests and visual checks. Verify that at `t = 10` the simulation stops and remains at `t = 10` with the jelenpont and every emitted léthullám frozen at their `t = 10` positions and radii, that the t = 0 wave has radius 10 there, that AV and camera and zoom are retained, and that no reset to t = 0 occurs. Verify that Stop in each phase — stopped at t = 0, running, paused, and held at `t = 10` — returns to the initial state at t = 0 with the origin, no waves, retained AV and view, and that Stop closes an open popup. Verify slider range and 0.05 steps, immediate slider application, number-field values above 5, Enter application, negative and non-numeric rejection, and control display sync. Verify popup opening near the forrás, screen position retained except for resize clamping or the minimum movement needed to keep the source hit target and run controls accessible, staying fully inside the view on edge opening and resize, repeated-click behavior, close control, Escape and outside-click closing, including Stop, pause and resume button clicks, closing on a new run, and remaining open when the automatic `t = 10` endpoint hold occurs without a close action. Verify preview circles only while stopped in the initial state at t = 0, their update on AV changes in that state, their immediate disappearance on start, and their absence during running, pause, and the held `t = 10` endpoint, including at t = 0 while running or paused and during AV adjustments. Verify that Stop restores the preview with the retained AV and that the held endpoint never shows it. Verify the preview count source in `src/config.toml`, default 4 on missing or invalid configuration, and the miniature wave-family arrangement across AV regimes. Verify retroactive recalculation at unchanged simulation time while running, paused, and held at `t = 10`, including that AV changes at the held endpoint recompute the `t = 10` display without changing time or resuming the run, and the Play/Pause icon states, pause freeze, camera and zoom in pause and at the held endpoint, resume from the frozen time, and the separate Stop button. Verify that at the held endpoint the Play/Pause toggle starts a new run from t = 0 with the retained AV and view, closes any open popup, and hides the preview.

On resize, verify the popup remains within the inset and moves no more than needed to keep the source hit target and run controls accessible; include resizing from a larger view to the 272 × 264 minimum. If both cannot stay clear at that minimum size, the run controls stay unobstructed and the source may pass behind the popup.

Verify the radius of the wave emitted at `t = 0` against simulation time and its own center, including radius 10 at the `t = 10` boundary while held, across AV values and timing modes. Verify that at AV 1 the source and horizon remain coincident without visual distortion. Verify the default real-time correspondence and that delayed real time does not alter the endpoint or geometry. Verify that the exact `t = 10` state is displayed and held in both frame-handling modes, including when frame dropping would skip the final frame.

## Seams

| Other capability | Contract | Ownership and availability |
| --- | --- | --- |
| [Point emission](../tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md) | Supplies the single point, the one-léthullám-per-simulation-time-unit emission interval, shell expansion rate (reference 1), translucent appearance and lighting, both frame-handling modes, and the program's `src/config.toml` settings pattern. This epic changes the emission origin from the fixed origin to the jelenpont's current position, keeps each shell centered at that emission position, and adds a preview circle count setting to `src/config.toml` whose validation is independent of frame handling. | Point emission owns appearance, propagation, timing and config loading; this epic owns AV motion, emission position, fixed centers, and the preview circle count. The completed point-emission requirement for a fixed origin is superseded here; unavailable emission blocks AV geometry and preview verification. |
| [Run control](../tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md) | Supplies the control bar, the fixed run endpoint `t = 10`, the run lifecycle, camera and zoom preservation, the fixed light, and the frame-handling modes. This epic replaces the Play/Stop button set and its outline indicators with a Play/Pause toggle plus separate Stop, adds pause and resume, and changes the automatic endpoint from a reset to a held `t = 10` state with the jelenpont and waves frozen there; the existing final-frame display at the endpoint applies to that held state, and AV changes at the held endpoint recompute the held display (REQ-13, REQ-35–REQ-38). | Run control owns the run lifecycle baseline and fixed light; this epic owns pause, recalculation in time, the held endpoint, and the Stop reset from any phase including the held endpoint. Completed run-control requirements that conflict are listed under [Changes to the parent](#changes-to-the-parent). |
| [Space view](../tickets/epic-space-view/epic-space-view.md) | Supplies the orthographic view, camera orientation, zoom controls, and the fixed light. Camera and zoom stay usable while stopped, running, paused, and held at the `t = 10` endpoint. | Space view owns the view and view controls; this epic does not change projection, lighting, or camera behavior. |

## Changes to the parent

The completed epic PRDs, tickets, and plans remain historical records and are not rewritten by this PRD. The replan propagates the following deltas to the initiative and records the supersessions for the affected epics.

- **Initiative capability:** add a capability for forrás-előnézet, for example `CAP-7 — Forrás-előnézet: the viewer sets AV in a source popup, previews the form while stopped at t = 0, pauses the run, observes the held t = 10 endpoint, and sees retroactive recalculation of the moving jelenpont`, owned by the new epic `epic-source-preview` (suggested slug).
- **Invariant INV-4:** the fixed endpoint is clarified as `t = 10` simulation time units; reaching it stops and holds the simulation at `t = 10` (with the jelenpont and emitted léthullámok frozen there) until Stop or a new run, without resetting to `t = 0`. The default real-time correspondence and emanation-based geometry described above apply. The initiative, epic ticket, and accepted architecture have been reconciled with the time-unit terminology; they still need alignment with the held-endpoint rule.
- **Invariant INV-2:** replace **Fixed first point** with **Moving first point:** `The first point shall start at the origin (0,0,0) and move along the positive x axis at AV times the léthullám expansion rate.`
- **Boundaries non-goal:** remove the non-goal "moving the first point away from the origin"; add a non-goal for persisting AV (presets come later). Changing the `t = 10` endpoint remains a non-goal.
- **Done when:** update the first criterion, which currently requires one point fixed at the origin, to include setting AV, previewing the form while stopped at t = 0, the moving jelenpont, pause, retroactive recalculation, the held `t = 10` endpoint with AV and view retained, and the Stop reset from any phase including the held endpoint.
- **Initiative map:** add the new epic after the existing foundation epics in `tickets.toml` and the initiative breakdown; the replan assigns its final `id` and ordering.
- **Alignment still needed outside this PRD:** the initiative, the [UX companion](../ux-source-preview.md), the [accepted architecture](../arch-epic-source-preview/arch-epic-source-preview.md), the source-preview epic ticket and its stories still describe the superseded endpoint reset to `t = 0`. This PRD does not edit ticket files or completed plans; their owners need to align them with the held-endpoint rules below.

The following existing rules conflict with these requirements and are superseded as listed:

| Existing rule | Location | Replaced by |
| --- | --- | --- |
| Fixed first point (INV-2) | [Initiative](../initiative-chaos-simulation.md#invariants) | The amended INV-2 above; REQ-04 and REQ-05 |
| Non-goal: moving the first point away from the origin | [Initiative boundaries](../initiative-chaos-simulation.md#boundaries) | Removed; AV motion belongs to this epic (REQ-05) |
| Brief lines 42 and 65 (committed revision): one fixed point at the origin | [Brief](../../../../brief-chaos-simulation/brief-chaos-simulation.md) | Moving jelenpont rules; REQ-04 and REQ-05. The working-tree brief already carries the updated Vision entries for moving source and AV, forrás-előnézet, and pillanatállj. |
| REQ-01 — Fixed point: position the point at the origin (0,0,0) | [Point-emission PRD](../tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md#requirements) and [epic ticket](../tickets/epic-point-emission/epic-point-emission.md#requirements) | REQ-04 (origin at t = 0) and REQ-05 (motion). Point-emission REQ-02 (the viewer cannot move the point) remains for direct manipulation; AV moves the point. |
| REQ-15 — Control buttons: only Play and Stop buttons | [Run-control PRD](../tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md#requirements) and [epic ticket](../tickets/epic-run-control/epic-run-control.md#requirements) | REQ-39: Play/Pause toggle plus a separate Stop button |
| REQ-16 — Running indicator: outline around Play | Run-control PRD and epic ticket | REQ-40: pause icon on the Play/Pause toggle while running |
| REQ-17 — Stopped indicator: outline around Stop | Run-control PRD and epic ticket | REQ-41: play icon on the toggle when stopped, paused, or held at the endpoint |
| REQ-04 — Play during a run continues the run unchanged | Run-control PRD and epic ticket | REQ-42: activating the Play/Pause toggle during a run pauses it; the running-state control is Pause |
| Non-goal: pausing or changing the run length | [Run-control boundaries](../tickets/epic-run-control/epic-run-control.md#boundaries) | Pausing is in scope (REQ-42–REQ-45); the fixed endpoint is `t = 10` simulation time units (INV-4) |
| REQ-07 — Final image; REQ-08 — Skipped final frame; epic Description/Outcome: automatic completion retains the final image (supersession withdrawn 2026-12-25) | Run-control PRD and [epic ticket](../tickets/epic-run-control/epic-run-control.md) | The earlier source-preview supersession of these rules is withdrawn: the held `t = 10` endpoint now aligns with final-frame retention at `t = 10` (REQ-13). Run-control REQ-06 retains the fixed endpoint, clarified as `t = 10` simulation time units; REQ-07/REQ-08 final-frame display applies at that held endpoint, and AV changes while held recompute the `t = 10` display (REQ-35–REQ-38). |

**Superseded source-preview wording (2026-12-25):** the author decided that reaching `t = 10` stops the run at `t = 10` and keeps it there, with no reset to `t = 0`. The following older wording in this PRD is superseded as recorded:

| Location | Superseded wording | Revised rule |
| --- | --- | --- |
| REQ-13 — Endpoint reset | "WHEN the simulation reaches `t = 10` simulation time units, the simulation shall end the run in the initial simulation state at simulation time 0, with the jelenpont at the origin and no emitted léthullámok." | REQ-13 — Endpoint hold: the simulation stops and remains at `t = 10` with the jelenpont and emitted léthullámok frozen at their `t = 10` positions, centers and radii; it does not reset to `t = 0`. |
| REQ-15 — Endpoint retains AV | "WHEN the simulation reaches `t = 10` simulation time units, the simulation shall retain the set AV." (read with the reset rule) | REQ-15: AV is retained while the run reaches and holds at `t = 10`. |
| REQ-16 — Reset preserves view | "WHEN the viewer presses Stop or the simulation reaches `t = 10` simulation time units, the simulation shall preserve the camera and zoom settings." (title tied to reset) | REQ-16 — Stop and endpoint preserve view: camera and zoom are preserved for Stop from any phase and for the held `t = 10` endpoint. |
| REQ-22 — Popup lifetime | "Stop, pause and resume button clicks close it as outside clicks; the automatic `t = 10` endpoint alone shall not close it." | Kept for the held endpoint: reaching and holding at `t = 10` alone does not close an open popup; a new run and the specified close actions do. |
| UJ-2 | "The viewer presses Stop mid-run, or the run reaches `t = 10`: the simulation returns to t = 0 with the jelenpont at the origin and no emitted léthullámok ... and shows the preview again." | Stop mid-run still resets to `t = 0` and shows the preview; reaching `t = 10` holds at `t = 10` with frozen source and waves, retained AV and view, popup preserved, and preview hidden. |
| Rules — Endpoint while the popup is open | "The run ends at t = 0 with the jelenpont at the origin, no léthullámok, and AV retained; the popup stays open and the preview shows the retained AV." | The run holds at `t = 10` with frozen source and waves, retained AV and view, popup stays open, and no preview is shown. |
| Rules — Pause near the endpoint | "Paused time does not advance; resuming continues toward `t = 10` simulation time units; reaching it ends the run and resets it as specified (REQ-13, REQ-43, REQ-45, INV-4)." | Reaching `t = 10` stops and holds the run at `t = 10` without resetting to 0; pause and resume otherwise behave as before. |
| Instrumentation | "Verify that Stop and endpoint reset restore the preview." | Stop restores the preview; the held endpoint keeps it hidden. |
| Seams — Run control | "replaces the former endpoint final-image retention with a reset to the initial state." | Replaces the former endpoint behavior with a held `t = 10` state; final-frame display applies to that held state, and AV changes while held recompute the held display. |
| Chunky story slice map — story 2 | "resets on Stop and at `t = 10` to the origin with no waves while retaining AV and camera and zoom." | Stop resets to the origin with no waves; reaching `t = 10` holds the frozen source and waves while retaining AV and camera and zoom. |
| Changes to the parent — run-control final-image row | The row said run-control REQ-07/REQ-08 and final-image retention were superseded by a reset at `t = 10`. | That supersession is withdrawn; the held endpoint aligns with final-frame retention (REQ-13). |

The existing point-emission requirements for the emission interval, expansion rate, appearance, lighting, viewport behavior, frame-rate target, configuration, and frame-handling modes remain applicable. The existing run-control requirements for startup waiting, control bar placement, camera and zoom control, view preservation across Stop and restart, the fixed endpoint, and the fixed light remain applicable except where listed above.

## Chunky story slice map

1. **Set AV and preview the form:** The viewer sets AV at rest through the popup's slider and number field, sees the configured number of preview circles (3 to 5, default 4, from `src/config.toml`) update while stopped at t = 0 for 0 to above 5 as a miniature wave family, and gets the specified validation, control display, popup position inside the view, close behavior, and session-only AV default. Delivers UJ-1.
2. **The jelenpont moves with AV:** Starting a run moves the jelenpont along +x by AV, emits each léthullám from its current position and keeps it centered there, displays the forms for AV 0, 0.5, 1 and above 1, hides the preview during a run, closes the popup on a new run, resets on Stop from any phase to the origin with no waves while retaining AV and camera and zoom, and on reaching `t = 10` stops and holds the frozen jelenpont and waves at `t = 10` with AV and view retained and the preview hidden instead of resetting. Delivers UJ-2.
3. **Pause and recalculate AV:** The control bar's Play/Pause toggle and separate Stop implement pause, icon states, frozen time, camera and zoom during pause and at the held endpoint, and resume; the forrás stays clickable while running, paused, and held at `t = 10`, the popup keeps its screen position except for resize clamping or the minimum movement needed to keep the source hit target and run controls accessible, until a specified close action or a new run, and AV changes recompute the displayed state at unchanged t while running, paused, and held at `t = 10` without showing the preview. Stop, pause and resume button clicks close the popup as outside clicks; the automatic endpoint hold alone does not. The held endpoint keeps the toggle on the play icon and starts a new run from t = 0 when activated. Delivers UJ-3 and UJ-4.

### 100% REQ Coverage Matrix

| Requirements and invariant | Owning story |
| --- | --- |
| REQ-01–REQ-03, REQ-17, REQ-19–REQ-23, REQ-25–REQ-33, REQ-47–REQ-53 | Set AV and preview the form |
| REQ-04–REQ-16, REQ-24, REQ-34 | The jelenpont moves with AV |
| REQ-18, REQ-35–REQ-46 | Pause and recalculate AV |
| INV-2 (amended) — Moving first point, INV-3 — Distance as delay, INV-4 — Fixed run length | The jelenpont moves with AV (pause preserves INV-4 in Pause and recalculate AV) |
| INV-5 — Viewer control | Pause and recalculate AV (camera and zoom remain controllable while paused and at the held endpoint) |

## Open questions

No open questions remain.

Resolved:

- OQ-1 resolved on 2026-12-24: the preview is a miniature wave family of 3 to 5 circles whose count is read from `src/config.toml` (default 4 on missing or invalid configuration).
- OQ-2 resolved on 2026-12-24: the popup is positioned fully inside the view on opening near an edge and on resize; on resize it moves the minimum additional distance needed to keep the source hit target and run controls accessible; the close control, a new run, Escape, and a click outside the popup and the jelenpont close it; Stop, pause and resume button clicks are outside clicks, while the automatic endpoint alone does not close it. A click on the jelenpont keeps it open at its current screen position.
- OQ-3 resolved on 2026-12-25: at the held `t = 10` endpoint, activating the Play/Pause toggle starts a new run from `t = 0` with the retained AV and view, closes the popup, and hides the preview immediately.
- OQ-4 resolved on 2026-12-25: while held at the `t = 10` endpoint, AV changes are accepted; the jelenpont and emitted léthullámok are recomputed at the unchanged `t = 10` without resuming time, the held state and time stay unchanged, and the preview stays hidden.
