---
tracker_id: ""
type: epic
title: "Colors"
parent: "initiative-chaos-simulation"
covers: ["CAP-10"]
okrs: []
invariants: ["INV-1", "INV-2", "INV-3", "INV-4", "INV-5"]
sources: ["_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/glossary.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-colors/prd-epic-colors.md"]
companions: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-colors/prd-epic-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: ["epic-source-preview"]
refined: true
status: done
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Colors

## Description

The viewer selects a color for the jelenpont from the fixed 10-color palette in the source-preview popup, sees the jelenpont and its léthullámok rendered in the chosen and paired complementary colors by emission phase, and keeps the colors for the session. Colors compose with alternating existence and resolution without changing simulation state.

## Outcome

The viewer gives the point and its waves a recognizable color from a fixed palette, including the paired complementary phase color, without changing the simulated state.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — View:** The simulation shall render the view with orthographic projection and shadows disabled.
- **INV-2 — Moving first point:** The first point shall start at the origin (0,0,0) and move along the positive x axis at AV times the léthullám expansion rate.
- **INV-3 — Distance as delay:** The simulation shall represent the distance reached by the point's existence through the sphere's radius as time advances.
- **INV-4 — Fixed run length:** A started run shall stop when t reaches 10 simulation time units, hold at t = 10 until Stop or a new run, and not reset to t = 0.
- **INV-5 — Viewer control:** The viewer shall control the camera and zoom in every phase, including stopped, running, paused, and held.

## Requirements

- **REQ-01 — Fixed palette:** The simulation shall offer only the fixed built-in palette of 10 colors arranged as five reciprocal complementary pairs — Turquoise `#40E0D0` ↔ Coral `#FF5263`, Sky blue `#17C4FE` ↔ Orange `#FF6C05`, Azure `#1D8DFF` ↔ Amber `#E8C122`, Violet `#BD62FE` ↔ Lime `#C5F716`, Rose `#F852B4` ↔ Mint `#39EF90` — and no custom color values.
- **REQ-02 — Complementary pairing and contrast:** The simulation shall pair each palette color reciprocally with its partner and keep every palette color and pair distinct, approximately opposite in hue family, and visible against the `#03050C` view background for solid point size and 20%-opaque diffuse-lit shells.
- **REQ-03 — One chosen color per point:** The simulation shall let the viewer choose one palette color for the jelenpont together with its léthullámok; the reciprocal paired complementary color follows from the chosen color.
- **REQ-04 — Color control location:** The source-preview popup shall contain the color control for the jelenpont's chosen palette color.
- **REQ-05 — Color control display:** WHEN the source-preview popup opens, the simulation shall display the currently selected palette color in the color control.
- **REQ-06 — Existing popup behavior preserved:** The color control shall not change the source-preview popup's open, close, placement, or AV control behavior.
- **REQ-07 — Default color pair:** The simulation shall start each application session with Turquoise `#40E0D0` as the chosen color and Coral `#FF5263` as its paired complementary color.
- **REQ-08 — Session-only persistence:** The simulation shall not persist the chosen color across application restarts.
- **REQ-09 — Session retention:** The simulation shall retain the chosen color across Stop, pause, resume, the held `t = 10` endpoint, new runs and resolution changes during the application session.
- **REQ-10 — Jelenpont phase color:** The simulation shall display the jelenpont in the color of the current emission impulse phase: the chosen color during visible impulses or when alternating existence is disabled, and the paired complementary color during complementary (imperceptible) impulses when alternating existence is enabled.
- **REQ-11 — Visible impulse color with complementary display disabled:** WHILE alternating existence is enabled and complementary display is disabled, the simulation shall render all N+1 spheres of each visible impulse — outer boundary, interior spheres and inner boundary — in the chosen color.
- **REQ-12 — Complementary impulse interior color:** WHILE alternating existence is enabled and complementary display is enabled, the simulation shall render every interior sphere of each complementary impulse in the paired complementary color.
- **REQ-13 — Complementary display disabled:** WHILE alternating existence is enabled and complementary display is disabled, the simulation shall render no complementary impulse interior sphere and no shared impulse boundary sphere in the paired complementary color.
- **REQ-14 — Complementary display enabled:** WHILE alternating existence is enabled and complementary display is enabled, the simulation shall render the spheres of both visible and complementary impulses at the current resolution level, with each shared impulse boundary sphere rendered once.
- **REQ-15 — Jelenpont always visible:** The simulation shall keep the jelenpont visible and clickable in every impulse phase, including complementary phases with complementary display disabled.
- **REQ-16 — Preview circle color:** WHILE the preview circles are visible at `t = 0`, the simulation shall draw them in the chosen color at 65% opacity, excluding the paired complementary color and complementary impulse spheres and independent of alternating impulses and resolution level.
- **REQ-17 — Colored elements:** The simulation shall apply colors only to the jelenpont, its emitted léthullám impulse spheres, and its preview circles.
- **REQ-18 — Unchanged elements:** The simulation shall keep the view background, the fixed scene light, and the existing interface colors unchanged when colors change.
- **REQ-19 — Jelenpont appearance:** The simulation shall render the jelenpont as the inherited solid 6-physical-pixel sphere in its current phase color regardless of zoom.
- **REQ-20 — Shell appearance:** The simulation shall render every rendered visible or complementary impulse sphere as the inherited thin, 20%-opaque translucent spherical surface in its rendered color.
- **REQ-21 — Lighting preserved:** The simulation shall apply the inherited diffuse lighting from the fixed scene light to the jelenpont and each rendered impulse sphere using its rendered color, without specular highlights, cast shadows, or artificial rim lighting.
- **REQ-22 — Immediate application:** WHEN the viewer selects a palette color in the source-preview popup, the simulation shall apply the chosen color and its paired complementary color immediately to the jelenpont, every rendered impulse sphere by category and shared-boundary rule, and the visible preview circles.
- **REQ-23 — Simulation state unchanged:** WHEN the viewer selects a palette color, the simulation shall keep simulation time, resolution level, run phase, alternating emission phase, impulse boundaries, AV, positions, centers, radii, camera, and zoom unchanged.
- **REQ-24 — All-phase application:** The simulation shall apply color selections while stopped at `t = 0`, running, paused, and held at the `t = 10` endpoint.
- **REQ-25 — Preview visibility unchanged:** Color selections shall not make the preview circles visible while the simulation is running, paused, or held at the `t = 10` endpoint.
- **REQ-26 — Default fallback:** IF no valid palette color is selected, THEN the simulation shall use Turquoise `#40E0D0` and its paired complementary Coral `#FF5263`.
- **REQ-27 — Background visibility:** The simulation shall keep the jelenpont and its léthullám impulse spheres distinguishable from the `#03050C` view background for every palette color and paired complementary color.
- **REQ-28 — Impulse boundary jelenpont color update:** WHEN an alternating impulse boundary starts a new emission phase, the simulation shall update the displayed jelenpont color to the color of the impulse that starts at that boundary without altering the emission schedule, impulse boundaries, geometry, resolution cadence, or color pairing.
- **REQ-29 — Resolution-cadence and impulse color application:** The simulation shall apply the phase-linked jelenpont color and chosen/complementary impulse-sphere colors to every emitted sphere at the CAP-9 resolution cadence (N spheres per simulation time unit at emission times `k/N`; each thickness-1 kiáradási impulzus represented by N+1 spheres at `a + j/N`, N = 2 using three spheres at `a`, `a + 0.5`, `a + 1`; offered levels 2, 5 and 10; shipped default 2; baseline 1 fallback) without changing the cadence or impulse representation.
- **REQ-30 — Rendered-set color rule:** The simulation shall color exactly the rendered impulse sphere set at the current CAP-9 resolution level: visible impulse spheres in the chosen color, complementary impulse interior spheres in the paired complementary color, and each shared impulse boundary sphere in the color of the impulse that starts at that boundary when complementary display is enabled or in the chosen color as a boundary of an adjacent visible impulse when complementary display is disabled.
- **REQ-31 — Complementary appearance parity:** The simulation shall render complementary impulse spheres with the same thin, 20%-opaque translucent shell surface, geometry, expansion and diffuse lighting as visible impulse spheres, using only the paired complementary color as the distinction with no outline-only or other non-color appearance difference.
- **REQ-32 — Resolution-independent colors:** The simulation shall keep the chosen color, paired complementary color, jelenpont current-phase color, and shared-boundary category roles independent of CAP-9 resolution level and unchanged across resolution changes.
- **REQ-33 — Resolution change rendered colors:** WHEN the global resolution level changes, the simulation shall color the recomputed routing-eligible rendered impulse sphere set at the new resolution level immediately without changing run phase, simulation time, alternating emission phase, integer impulse boundaries, or the chosen and paired complementary colors, including while held at `t = 10` without new emission.
- **REQ-34 — Config-independent colors:** The simulation shall keep colors independent of `src/config.toml`, adding no color configuration key and depending on none of the independently validated `frame_handling`, `preview_count`, resolution, alternating-existence enabled setting, phase duration settings (only value 1 simulation time unit each is valid), or complementary-display settings.
- **REQ-35 — Shared impulse boundary color precedence:** WHILE alternating existence and complementary display are enabled, the simulation shall color each shared impulse boundary sphere once in the category color of the impulse that starts at that boundary and each interior impulse sphere in its own impulse's category color, so a visible impulse's outer boundary is chosen while its inner boundary is already paired complementary.
- **REQ-36 — Alternating-disabled color:** WHILE alternating existence is disabled, the simulation shall render every emitted léthullám sphere — all `10N` continuous positive-radius emitted spheres at the held `t = 10` endpoint — in the chosen color.
- **REQ-37 — Held endpoint displayed colors and counts:** WHILE the simulation is held at the `t = 10` endpoint, the simulation shall render and color all `10N` positive-radius spheres in the chosen color when alternating existence is disabled, all `10N` positive-radius spheres as `5N` visible-category chosen and `5N` complementary-category paired complementary (each shared boundary once by starting-impulse color) when alternating existence and complementary display are enabled, or the `5(N+1)` positive-radius spheres of the five visible impulses in the chosen color (15 at N = 2, 30 at N = 5, 55 at N = 10, 10 at baseline N = 1) when alternating existence is enabled and complementary display is disabled.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Choose a palette color and see it at rest | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, REQ-07, REQ-08, REQ-09, REQ-16, REQ-17, REQ-18, REQ-19, REQ-20, REQ-21, REQ-26, REQ-27 | — | — |
| Color the run by impulse phase and recolor in every phase | REQ-10, REQ-11, REQ-13, REQ-15, REQ-22, REQ-23, REQ-24, REQ-25, REQ-28, REQ-29, REQ-36 | INV-1, INV-2, INV-3, INV-4, INV-5 | — |
| Display the complementary manifestation in its paired color | REQ-12, REQ-14, REQ-31, REQ-35 | — | — |
| Compose colors with impulse counts, resolution cadence and config | REQ-30, REQ-32, REQ-33, REQ-34, REQ-37 | — | — |

## Done when

- The fixed 10-color palette in five reciprocal pairs, default Turquoise `#40E0D0` ↔ Coral `#FF5263`, palette-only control in the 2 × 5 source-preview popup and session retention across Stop, pause, held endpoint, new runs and resolution changes satisfy REQ-01–REQ-09, REQ-16–REQ-21, REQ-26 and REQ-27.
- The jelenpont and rendered visible/complementary impulse spheres follow the chosen and paired complementary colors by impulse phase and shared-boundary rule in stopped, running, paused and held states, applying selections immediately without changing simulation state, and reset to defaults on restart (REQ-10–REQ-15, REQ-22–REQ-25, REQ-28–REQ-31, REQ-35–REQ-37).
- Colors stay independent of resolution and config, complementary spheres differ only by the paired complementary color, and preview circles use the chosen color at 65% opacity (REQ-16, REQ-20, REQ-21, REQ-32–REQ-34; `INV-1`–`INV-5`).

## Boundaries

- Non-goal: custom color values, palette editing, color persistence or presets.
- Non-goal: several points and per-point selectors, geometric pulsation and rotation, viewer light control, changing the fixed `t = 10` endpoint, the remaining UI (CAP-5), and changes to shell opacity, lighting model, background or interface chrome.
- Touch point: point emission appearance, propagation and lighting — used by this epic; owner: epic-point-emission.
- Touch point: source-preview popup, preview circles and held endpoint — used by this epic; owner: epic-source-preview.
- Touch point: run-control lifecycle and fixed light — used by this epic; owner: epic-run-control.
- Touch point: alternating schedule/routing/complementary mode — used by this epic; owner: epic-alternating-existence.
- Touch point: resolution cadence and geometry — used by this epic; owner: epic-resolution-increase.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, section Capabilities
- brief — `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`
- glossary — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/glossary.md`
- prd — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-colors/prd-epic-colors.md`, section Requirements
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors-states.svg`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md`
- architecture — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md`

## Notes

- Decision (2026-12-25): the fresh replan adopts the final v1.2.0 epic PRD and its aligned UX companions and architecture v1.3.0; the epic is refined with verbatim requirements and sliced into the stories in its breakdown.
- Decision (2026-12-25): the build order places this epic after the completed foundation epics and the prior new capability in the chain epic-colors -> epic-resolution-increase -> epic-alternating-existence; the delivery order follows the shared code and seam dependencies.
- Decision (2026-12-26): the user accepted closure after the closure check found the epic clean (all 37 requirements, INV-1–INV-5, companions and `Done when` verified against implementation evidence) and the retrospective verdict is `accepted`; all four stories and the epic are marked done.
