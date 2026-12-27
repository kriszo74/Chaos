---
tracker_id: ""
type: epic
title: "Alternating existence"
parent: "initiative-chaos-simulation"
covers: ["CAP-8"]
okrs: []
invariants: ["INV-1", "INV-2", "INV-3", "INV-4", "INV-5"]
sources: ["_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/glossary.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-alternating-existence/prd-epic-alternating-existence.md"]
companions: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-alternating-existence/prd-epic-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: ["epic-resolution-increase", "epic-colors"]
status: done
refined: true
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Alternating existence

## Description

The jelenpont emits thickness-1 emission impulses that alternate between visible and imperceptible phases fixed at 1/1 simulation time units, leaving visible gaps at complementary impulses with integer shared boundaries; at resolution N each impulse is N+1 spheres and the optional complementary display renders complementary impulses beside visible ones distinguished only by CAP-10 paired complementary colors.

## Outcome

The viewer observes alternating existence through visible gaps or the complementary manifestation while the jelenpont keeps moving and every state, AV, resolution and color behavior stays preserved.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — View:** The simulation shall render the view with orthographic projection and shadows disabled.
- **INV-2 — Moving first point:** The first point shall start at the origin (0,0,0) and move along the positive x axis at AV times the léthullám expansion rate.
- **INV-3 — Distance as delay:** The simulation shall represent the distance reached by the point's existence through the sphere's radius as time advances.
- **INV-4 — Fixed run length:** A started run shall stop when t reaches 10 simulation time units, hold at t = 10 until Stop or a new run, and not reset to t = 0.
- **INV-5 — Viewer control:** The viewer shall control the camera and zoom in every phase, including stopped, running, paused, and held.

## Requirements

- **REQ-01 — Startup configuration:** The simulation shall read the alternating-existence enabled setting, the visible-phase duration, the imperceptible-phase duration, and the complementary-display setting from the program's `src/config.toml` at application startup.
- **REQ-02 — Configuration takes effect at startup:** The simulation shall apply changes to the alternating-existence settings only at application startup.
- **REQ-03 — Disabled on missing or invalid enable setting:** IF the alternating-existence setting is missing or is not a valid true-or-false value, THEN the simulation shall disable alternating existence.
- **REQ-04 — Disabled on missing or invalid duration:** IF alternating existence is enabled and either phase duration is missing, non-numeric, non-positive, not finite, or not equal to 1 simulation time unit, THEN the simulation shall disable alternating existence.
- **REQ-05 — Complementary disabled by default:** IF the complementary-display setting is missing or is not a valid true-or-false value, THEN the simulation shall disable complementary display.
- **REQ-06 — Complementary requires alternating existence:** IF alternating existence is disabled, THEN the simulation shall render no complementary impulse spheres regardless of the complementary-display setting.
- **REQ-07 — Alternating schedule:** WHILE alternating existence is enabled, the simulation shall alternate in simulation time a visible phase of 1 simulation time unit and an imperceptible phase of 1 simulation time unit, starting with a visible phase at simulation time 0 and applying to every impulse at the current resolution level.
- **REQ-08 — Impulse boundary membership:** WHEN an emission time equals an integer emission impulse boundary shared by two adjacent impulses, the simulation shall treat the boundary sphere as belonging to both adjacent impulses.
- **REQ-09 — Alternating routing of resolution cadence:** WHILE alternating existence is enabled, the simulation shall apply the alternating schedule and visible-or-complementary impulse assignment to every emission at the CAP-9 resolution cadence during both phases without changing that cadence.
- **REQ-10 — Visible impulse destination:** WHEN the simulation produces a visible impulse, the simulation shall emit the impulse into the visible szimulációs tér.
- **REQ-11 — Complementary impulse destination:** WHEN the simulation produces a complementary impulse, the simulation shall emit the impulse into the imperceptible simulation space.
- **REQ-12 — Jelenpont visible and clickable:** WHILE alternating existence is enabled, the simulation shall keep the jelenpont visible and clickable in the visible szimulációs tér during both visible and imperceptible phases.
- **REQ-13 — Jelenpont motion in both phases:** WHILE alternating existence is enabled, the simulation shall move the jelenpont along the positive x axis at AV times the léthullám expansion rate during both visible and imperceptible phases.
- **REQ-14 — Visible impulse display:** WHILE alternating existence is enabled and complementary display is disabled, the simulation shall render in the visible szimulációs tér all N+1 spheres of every visible impulse at the current resolution level — its outer boundary, interior spheres and inner boundary — in the visible/chosen color.
- **REQ-15 — Visible gaps:** WHILE alternating existence is enabled and complementary display is disabled, the simulation shall omit every interior sphere of each complementary impulse and render no complementary impulse spheres except the shared boundary spheres shown as boundaries of adjacent visible impulses, so the visible wave family shows gaps across complementary impulses.
- **REQ-16 — Continuous expansion of rendered waves:** WHILE alternating existence is enabled, the simulation shall continue expanding every rendered léthullám sphere at the léthullám expansion rate during both visible and imperceptible phases.
- **REQ-17 — Wave center and radius:** WHEN the simulation emits a léthullám sphere, the simulation shall center the sphere at the jelenpont's position at its emission time and give it radius equal to the current simulation time minus its emission time.
- **REQ-18 — Disabled behavior unchanged:** WHILE alternating existence is disabled, the simulation shall render every emitted léthullám in the visible szimulációs tér as the existing foundation specifies at the current CAP-9 resolution level.
- **REQ-19 — Complementary display:** WHILE alternating existence is enabled and complementary display is enabled, the simulation shall render in the visible szimulációs tér the spheres of both visible and complementary impulses at the current resolution level, including all N+1 spheres per impulse with each shared impulse boundary rendered once.
- **REQ-20 — Complementary color-only distinction:** The simulation shall render each complementary impulse sphere with the same thin, 20%-opaque translucent spherical shell appearance, geometry and diffuse lighting as a visible impulse sphere, using only the paired complementary color supplied by színek (CAP-10) as the distinction.
- **REQ-21 — Complementary hidden when disabled:** WHILE alternating existence is enabled and complementary display is disabled, the simulation shall not render any complementary impulse interior sphere and shall not render any shared impulse boundary sphere in the complementary color.
- **REQ-22 — Schedule independent of AV, resolution and real time:** The simulation shall determine the alternating schedule from simulation time only, independent of AV, resolution level and elapsed real time.
- **REQ-23 — AV recalculation in alternating mode:** WHEN the viewer changes AV while alternating existence is enabled, the simulation shall recompute the jelenpont position and the full emitted shell set at the current resolution level, including every visible and complementary impulse sphere with each shared boundary once, at the unchanged simulation time using the new AV from simulation time 0 and the same alternating schedule.
- **REQ-24 — Immediate recalculation display:** WHEN the simulation recomputes the alternating state for a new AV, the simulation shall display the recomputed routing-eligible state immediately.
- **REQ-25 — Unchanged time and phase on AV change:** WHEN the viewer changes AV while alternating existence is enabled, the simulation shall keep the current simulation time, run phase and alternating emission phase unchanged.
- **REQ-26 — Pause freezes alternating schedule:** WHILE the simulation is paused, the simulation shall keep the simulation time and the current alternating phase frozen.
- **REQ-27 — Resume continues alternating schedule:** WHEN the viewer resumes from pause, the simulation shall continue the alternating schedule from the frozen simulation time and phase.
- **REQ-28 — Held endpoint:** WHEN the simulation reaches `t = 10` simulation time units, the simulation shall stop at `t = 10` and hold the jelenpont and every rendered léthullám sphere frozen at their `t = 10` positions, centers, and radii.
- **REQ-29 — No emission while held:** WHILE the simulation is held at the `t = 10` endpoint, the simulation shall emit no new léthullám spheres, including after AV or resolution changes.
- **REQ-30 — Held AV recalculation:** WHEN the viewer changes AV while held at the `t = 10` endpoint with alternating existence enabled, the simulation shall recompute the jelenpont position and the full emitted shell set at the current resolution level at unchanged `t = 10` using the new AV and the same alternating schedule without resuming simulation time.
- **REQ-31 — Held new run:** WHEN the viewer activates the Play/Pause toggle while held at the `t = 10` endpoint with alternating existence enabled, the simulation shall start a new run at simulation time 0 with the retained AV and view and restart the alternating schedule with a visible impulse at simulation time 0.
- **REQ-32 — Stop resets alternating schedule:** WHEN the viewer presses Stop in any phase, the simulation shall reset the alternating schedule to simulation time 0 starting with a visible impulse.
- **REQ-33 — Stop clears emitted shells:** WHEN the viewer presses Stop, the simulation shall clear the full emitted shell set across the visible and imperceptible impulse spaces.
- **REQ-34 — Preview unchanged by alternation:** WHILE the simulation is stopped in the initial state at simulation time 0 and alternating existence is enabled, the simulation shall draw the existing source preview of the configured number of circles as the continuous wave-family form for the current AV, independent of visible and complementary impulses and the resolution level.
- **REQ-35 — Preview AV update unchanged:** WHEN the viewer applies an AV while stopped in the initial state at simulation time 0 and alternating existence is enabled, the simulation shall update the source preview immediately for the new AV as the continuous wave-family form of the configured number of circles, independent of visible and complementary impulses and the resolution level.
- **REQ-36 — Preview excludes complementary spheres:** WHILE alternating existence is enabled, the simulation shall exclude complementary impulse spheres from the source preview regardless of the complementary-display setting.
- **REQ-37 — Timing modes unchanged:** WHILE alternating existence is enabled, the simulation shall apply the existing frame-handling modes without changing the alternating schedule or the resolution cadence.
- **REQ-38 — Shipped defaults:** The simulation's shipped `src/config.toml` shall enable alternating existence with visible-phase and imperceptible-phase durations of 1 simulation time unit each and disable complementary display.
- **REQ-39 — Total emitted shell count:** The simulation shall emit 10N positive-radius shells by `t = 10` simulation time units at resolution level N with alternating existence enabled, counting each shared impulse boundary once across the visible and imperceptible impulse spaces.
- **REQ-40 — Full display count:** WHILE alternating existence is disabled or complementary display is enabled, the simulation shall render all 10N positive-radius emitted shells at the held `t = 10` endpoint at resolution level N, counting each shared impulse boundary once.
- **REQ-41 — Visible-impulse display count:** WHILE alternating existence is enabled and complementary display is disabled, the simulation shall render all N+1 spheres of each visible impulse at the held `t = 10` endpoint, totaling 5(N+1) positive-radius shells for the five visible impulses of the fixed 1/1 schedule: 15 at N = 2, 30 at N = 5 and 55 at N = 10 (10 at baseline fallback N = 1).
- **REQ-42 — Full emitted set retained:** The simulation shall retain the full emitted shell set at the current resolution level across the visible and imperceptible impulse spaces, counting each shared impulse boundary once, through AV recalculation, resolution changes, pause, and the held `t = 10` endpoint.
- **REQ-43 — Resolution change preserves alternating state:** WHEN the viewer selects a resolution level in the CAP-9 resolution popup while alternating existence is enabled, the simulation shall keep the current run phase, simulation time, impulse boundaries and alternating emission phase unchanged and apply the same alternating schedule and routing at the new resolution level.
- **REQ-44 — Resolution change recomputes displayed state:** WHEN the global resolution level changes while alternating existence is enabled, the simulation shall recompute the full emitted shell set with the new N+1-sphere impulse representation from simulation time 0 at the unchanged simulation time and display the routing-eligible subset immediately, including while held at the `t = 10` endpoint without emitting new shells.
- **REQ-45 — Resolution independent of colors:** The simulation shall keep all impulse-sphere and jelenpont colors governed only by the CAP-10 color rules, independent of resolution level and resolution changes.
- **REQ-46 — Independent config validation:** The simulation shall validate each `src/config.toml` setting — `frame_handling`, `preview_count`, resolution, alternating-existence enabled setting and phase durations, and complementary display — independently with that setting's own fallback.
- **REQ-47 — Emission impulse thickness and boundaries:** The simulation shall define each kiáradási impulzus (emission impulse) with thickness 1 simulation time unit and kiáradási impulzushatár (emission impulse boundaries) at integer simulation times 0, 1, 2, …, with adjacent impulses sharing each boundary sphere.
- **REQ-48 — Resolution impulse representation:** At resolution level N, the simulation shall divide each impulse into N parts and represent it with N+1 léthullám spheres at emission times `a + j/N` (j = 0, …, N): an outer boundary at `a`, N−1 interior spheres, and an inner boundary at `a + 1`, so N = 2 uses 3 spheres at `a`, `a + 0.5` and `a + 1`.
- **REQ-49 — Impulse sphere orientation and geometry:** At simulation time `t`, the simulation shall place each impulse's outer boundary sphere at its start emission time `a` with radius `t − a` and its inner boundary sphere at its end emission time `a + 1` with radius `t − (a + 1)`, ordering the interior spheres between them by emission time, so the outer boundary has the larger radius and the inner boundary the smaller radius and each sphere stays centered at the jelenpont's position at its emission time.
- **REQ-50 — Shared boundary color when complementary display is enabled:** WHILE alternating existence is enabled and complementary display is enabled, the simulation shall render each shared impulse-boundary sphere once in the category color of the impulse that starts at that boundary and each interior impulse sphere in the category color of its impulse.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Alternating impulse schedule, boundaries and visible gaps | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, REQ-07, REQ-08, REQ-09, REQ-10, REQ-11, REQ-12, REQ-13, REQ-14, REQ-15, REQ-16, REQ-17, REQ-18, REQ-22, REQ-37, REQ-38, REQ-39, REQ-46, REQ-47, REQ-48, REQ-49 | INV-1, INV-2, INV-3 | — |
| AV, pause, held endpoint, Stop, preview and resolution interactions with alternating impulses | REQ-23, REQ-24, REQ-25, REQ-26, REQ-27, REQ-28, REQ-29, REQ-30, REQ-31, REQ-32, REQ-33, REQ-34, REQ-35, REQ-36, REQ-40, REQ-41, REQ-42, REQ-43, REQ-44 | INV-2, INV-4, INV-5 | — |
| Complementary manifestation display with shared-boundary colors and color-only distinction | REQ-19, REQ-20, REQ-21, REQ-45, REQ-50 | INV-3 | — |

## Done when

- Startup configuration with shipped alternating existence enabled at 1/1, complementary display off, independent key validation and non-1 duration fallback, thickness-1 impulses with shared integer boundaries and N+1-sphere representation, visible gaps and all state transitions satisfy REQ-01–REQ-18, REQ-22, REQ-37–REQ-39 and REQ-46–REQ-49.
- AV recalculation, pause, held t = 10, Stop/new runs, unchanged source preview and resolution changes preserve the full emitted set of 10N positive-radius spheres and displayed counts `5(N+1)` when alternating is enabled with complementary display off or `10N` when alternating is off or complementary display on, without changing phase, time or colors (REQ-23–REQ-36, REQ-40–REQ-44; `INV-2`, `INV-4`, `INV-5`).
- Complementary display renders all 10N spheres with shared boundaries in the starting-impulse category color and interiors in their impulse color, with complementary spheres distinguished only by CAP-10 paired complementary color and hidden when complementary display or alternating existence is disabled (REQ-19–REQ-21, REQ-45, REQ-50).

## Boundaries

- Non-goal: viewer-facing alternating-existence or complementary-display controls and settings UI; alternating existence is startup-config only.
- Non-goal: resolution levels/geometry (CAP-9), palette colors and color control (CAP-10), several points, pulsation and rotation, persisting AV or colors, viewer light control, changing the fixed t = 10 endpoint, direct viewer movement of the jelenpont apart from AV, and the remaining UI (CAP-5).
- Touch point: point emission appearance, propagation, lighting and config pattern — used by this epic; owner: epic-point-emission.
- Touch point: source-preview popup, preview count/visibility, AV recalculation, pause and held endpoint — used by this epic; owner: epic-source-preview.
- Touch point: run-control lifecycle and fixed light — used by this epic; owner: epic-run-control.
- Touch point: space view projection, camera, zoom and fixed light — used by this epic; owner: epic-space-view.
- Touch point: resolution cadence and N+1-sphere impulse geometry — used by this epic; owner: epic-resolution-increase.
- Touch point: palette and paired complementary colors — used by this epic; owner: epic-colors.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, section Capabilities
- brief — `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`
- glossary — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/glossary.md`
- prd — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-alternating-existence/prd-epic-alternating-existence.md`, section Requirements
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence-states.svg`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`
- architecture — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md`

## Notes

- Decision (2026-12-25): the fresh replan adopts the final v1.3.0 epic PRD and its aligned UX companions and architecture v1.3.0; the epic is refined with verbatim requirements and sliced into the stories in its breakdown.
- Decision (2026-12-25): the build order places this epic after the completed foundation epics and the prior new capability in the chain epic-colors -> epic-resolution-increase -> epic-alternating-existence; the delivery order follows the shared code and seam dependencies.
- Decision (2026-12-27): close the epic with the retrospective verdict `accepted-with-open-items`. The closure check verified all three Done when clauses, REQ-01–REQ-50 and INV-1–INV-5 against the story receipts, implementation and companions; trace is clean, and all three stories are done. The receipts record full default and DPR 2 offscreen passes; the closure check additionally built the current code and passed ten targeted functions at both DPRs, but did not rerun the full suite or native GUI checks. DW-1 and DW-2 remain open, the retrospective's test and automation improvements and test-file split remain proposals, and the older deferred desktop-check note is not implicitly closed.
