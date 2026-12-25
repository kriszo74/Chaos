---
tracker_id: ""
type: epic
title: "Forrás-előnézet"
parent: "initiative-chaos-simulation"
covers: ["CAP-7"]
okrs: []
invariants: ["INV-2", "INV-3", "INV-4", "INV-5"]
sources: ["_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/glossary.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-source-preview/prd-epic-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md"]
companions: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-source-preview/prd-epic-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: ["epic-run-control"]
refined: true
status: done
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Forrás-előnézet

## Description

The viewer sets the jelenpont's AV from a popup opened by clicking the forrás, previews the resulting form at t = 0, pauses the run, and sees AV changes recalculated retroactively at an unchanged simulation time. It promotes the brief's Vision entries for moving source and AV, forrás-előnézet, and pillanatállj, and supersedes the fixed-origin rules of the completed foundation epics.

## Outcome

The viewer tunes how the forrás moves through the szimulációs tér and inspects the resulting léthullám forms without losing a chosen simulation instant.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-2 - Moving first point:** The first point shall start at the origin (0,0,0) and move along the positive x axis at AV times the léthullám expansion rate.
- **INV-3 - Distance as delay:** The simulation shall represent the distance reached by the point's existence through the sphere's radius as time advances.
- **INV-4 - Fixed run length:** A started run shall stop when t reaches 10 simulation time units, hold at t = 10 until Stop or a new run, and not reset to t = 0.
- **INV-5 - Viewer control:** WHILE the simulation runs in real time, the viewer shall control the camera and zoom.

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

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants |
| --- | --- | --- |
| Set AV and preview the form | REQ-01–REQ-03, REQ-17, REQ-19–REQ-23, REQ-25–REQ-33, REQ-47–REQ-53 | — |
| The jelenpont moves with AV | REQ-04–REQ-16, REQ-24, REQ-34 | INV-2, INV-3, INV-4 |
| Pause and recalculate AV | REQ-18, REQ-35–REQ-46 | INV-4, INV-5 |
| Hold the t = 10 endpoint | REQ-12, REQ-13, REQ-15–REQ-17, REQ-22, REQ-24, REQ-32, REQ-34–REQ-38, REQ-41, REQ-44, REQ-46 | INV-4, INV-5 |

## Done when

- The viewer sets AV in the source-preview popup at rest, sees 3–5 preview circles at t = 0 update immediately for 0 to above 5, and the popup, slider and number field behave as specified.
- A run moves the jelenpont along the positive x axis by AV and starts each new léthullám at its current position; the forms for AV 0, 0.5, 1 and above 1 appear, the popup closes and the preview hides on start, on reaching `t = 10` the simulation stops and holds the frozen jelenpont and léthullámok at `t = 10` with AV and view retained and the preview hidden, and Stop from any phase resets to the origin at `t = 0` with no léthullámok, retained AV and view, and the preview visible.
- The control bar has a Play/Pause toggle and a separate Stop; pause freezes time while the camera and zoom stay usable; at the held `t = 10` endpoint the toggle shows the play icon with Stop outlined, activates a new run from `t = 0` with retained AV and view, AV changes recalculate the displayed state at unchanged `t = 10` while the preview stays hidden, and camera and zoom remain usable (`INV-2`, `INV-4`, `INV-5`).

## Boundaries

- Non-goal: presets and AV persistence.
- Non-goal: several points, pulsation, rotation and light control.
- Non-goal: changing the t = 10 simulation-time endpoint.
- Non-goal: the full UI shell, log viewer and settings.
- Non-goal: direct viewer movement of the jelenpont apart from AV.
- Touch point: point emission appearance, propagation, timing and config loading — used by this epic; owner: epic-point-emission.
- Touch point: run-control lifecycle baseline, control bar placement and fixed light — used by this epic; owner: epic-run-control.
- Touch point: space view projection, camera and zoom — used by this epic; owner: epic-space-view.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, section Capabilities
- brief — `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`
- glossary — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/glossary.md`
- prd — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-source-preview/prd-epic-source-preview.md`
- ux — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`
- architecture — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md`
- point emission — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/epic-point-emission.md`
- run control — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/epic-run-control.md`
- space view — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-space-view/epic-space-view.md`

## Notes

- Decision: created as a thin epic (`refined: false`) after the forrás-előnézet replan, adopting the source-preview PRD, UX companion and technical architecture note; refinement and story slicing follow PRD approval.
- Decision: the author confirms that Escape and a click outside both the popup and the forrás close the popup, in addition to the close control and starting a new run; source-preview PRD REQ-52 and REQ-53 apply.
- Resolved source conflict: the earlier UX companion specified a fixed 3 px click/drag threshold; the updated UX and architecture specify Qt's system drag threshold.
- Decision: the author chooses the system's Qt drag threshold; this supersedes the fixed 3 px threshold in the UX companion.
- Resolved source conflict: the earlier initiative and architecture used simulation-second wording; the updated initiative, PRD, UX and architecture specify the endpoint t = 10 in simulation time units.
- Decision: t is measured in simulation time units. The run reaches t = 10 independently of elapsed real time; by default t = 10 corresponds to 10 seconds, but performance may make the elapsed time longer, and future acceleration or slowdown may change it. Geometry retains its proportions across timing modes.
- Decision: emanation is the fundamental measure of simulation time: the léthullám emitted at t = 0 has radius t in simulation distance units, measured from its emission center; at t = 10 its radius is 10 regardless of elapsed real time or source AV.
- Decision: the author accepted `arch-epic-source-preview.md`; its status is final and its time-unit terminology has been reconciled with the author's decision.
- Decision: the author approved the PRD's three-story order: Set AV and preview the form; The jelenpont moves with AV; Pause and recalculate AV. The stories share state and rendering, so each follows the preceding story.
- Resolved source conflict: the earlier PRD, UX and architecture said that the popup remains open across Stop and pause/resume, while outside clicks close it; the updated documents follow the author's decision below.
- Decision: activating Stop or the Pause/Resume control closes the popup; these control clicks count as outside clicks. This replaces the earlier companion wording that the popup remains open across these control actions. Automatic endpoint behavior is not changed by this decision.
- Decision (2026-12-25): the author settles the held endpoint replan: reaching `t = 10` stops and holds the run at `t = 10` with the jelenpont and léthullámok frozen, without resetting to `t = 0`; Stop resets from any phase including held; the held toggle starts a new run from `t = 0` with retained AV and view, shows the play icon and accessible name Play, and is unoutlined with Stop outlined; AV changes at held recompute at unchanged `t = 10` while held and preview hidden; the automatic hold leaves an open popup fixed and open. PRD v1.2, UX v1.1.1 and architecture v1.1.1 are adopted; `INV-4`, the updated requirement wording and `Done when` follow them; stories 2 and 3 remain built historical records and follow-up story 4 covers the held endpoint.
- Decision (2026-12-25): OQ-3 resolved: activating the toggle at the held `t = 10` endpoint starts a new run from `t = 0` with retained AV and view, closes the popup, and hides the preview immediately.
- Decision (2026-12-25): OQ-4 resolved: AV changes while held at `t = 10` are accepted and recompute the jelenpont and all emitted léthullámok at unchanged `t = 10` without resuming time; the held state and time stay unchanged and the preview stays hidden.
- Decision (2026-12-25): the PRD v1.2 three-story slice map cannot be adopted for stories 2 and 3 because they are built historical records; this dated Decision records the re-slice conflict: stories 2 and 3 keep their original endpoint-reset text and plans unchanged as superseded history, and follow-up story 4 is the current contract for the held `t = 10` endpoint and the source-preview PRD's held-endpoint criteria.
- Decision (2026-12-25): the user accepted closure with the open items in `epic-source-preview-retrospective.md` (`accepted-with-open-items`); all four stories and the epic are marked done. The deferred exact light/background assertions and keyboard-accessibility scope remain open, and the uncommitted story 4.4 receipt/changes still require the user's commit.
