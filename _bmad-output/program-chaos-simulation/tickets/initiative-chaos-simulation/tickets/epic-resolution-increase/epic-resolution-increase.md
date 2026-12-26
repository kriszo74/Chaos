---
tracker_id: ""
type: epic
title: "Resolution increase"
parent: "initiative-chaos-simulation"
covers: ["CAP-9"]
okrs: []
invariants: ["INV-1", "INV-2", "INV-3", "INV-4", "INV-5"]
sources: ["_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/glossary.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-resolution-increase/prd-epic-resolution-increase.md"]
companions: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-resolution-increase/prd-epic-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: ["epic-colors"]
refined: true
status: done
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Resolution increase

## Description

The viewer configures a global shell resolution from src/config.toml or a right-click popup so the animated shells conveying continuous, dense léthullámok become denser at offered levels 2, 5 and 10, with baseline 1 fallback; each thickness-1 impulse is divided into N parts represented by N+1 spheres and the full emitted set stays 10N positive-radius spheres at t = 10.

## Outcome

The viewer increases the global shell resolution and sees denser impulse spheres while forms, appearance, pause, AV recalculation and the held t = 10 endpoint remain preserved.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — View:** The simulation shall render the view with orthographic projection and shadows disabled.
- **INV-2 — Moving first point:** The first point shall start at the origin (0,0,0) and move along the positive x axis at AV times the léthullám expansion rate.
- **INV-3 — Distance as delay:** The simulation shall represent the distance reached by the point's existence through the sphere's radius as time advances.
- **INV-4 — Fixed run length:** A started run shall stop when t reaches 10 simulation time units, hold at t = 10 until Stop or a new run, and not reset to t = 0.
- **INV-5 — Viewer control:** The viewer shall control the camera and zoom in every phase, including stopped, running, paused, and held.

## Requirements

- **REQ-01 — Resolution level definition:** The simulation shall define each resolution level as an integer number N of léthullám spheres emitted per simulation time unit, where baseline level 1 is the existing-behavior baseline and the missing/invalid-value fallback, not an offered selectable level.
- **REQ-02 — Offered levels:** The simulation shall offer exactly the resolution levels 2, 5 and 10 (maximum 10), excluding baseline level 1 from selection.
- **REQ-03 — Startup source and default:** The simulation shall read the initial resolution level from the program's `src/config.toml` at startup, with shipped default 2.
- **REQ-04 — Config change takes next start:** Changes to the resolution setting in `src/config.toml` shall take effect at the next application start.
- **REQ-05 — Missing or invalid fallback:** IF `src/config.toml` is missing or the resolution setting is missing, not 2, 5 or 10, not an integer, or otherwise invalid, THEN the simulation shall use baseline level 1.
- **REQ-06 — Independent validation:** The simulation shall validate each `src/config.toml` key — `frame_handling`, `preview_count`, resolution, and the CAP-8 alternating-existence enabled setting, phase durations, and complementary-display setting — independently with that setting's own fallback.
- **REQ-07 — Emission cadence:** WHILE the simulation advances at resolution level N, the simulation shall emit a new léthullám sphere every 1/N simulation time units at emission times `k/N` (k = 0, 1, ...), including at simulation time 0.
- **REQ-08 — Emission position:** WHEN the simulation emits a new léthullám sphere at emission time e, the simulation shall start the sphere at the jelenpont's position at e.
- **REQ-09 — Fixed center, radius and impulse orientation:** The simulation shall keep each emitted léthullám sphere centered at its emission position with radius t − e at simulation time t, expanding at 1 simulation distance unit per simulation time unit independently of N, AV, alternating phase and elapsed real time; within each thickness-1 impulse `[a, a + 1]` the outer boundary sphere at `e = a` has the larger radius t − a, the inner boundary sphere at `e = a + 1` has the smaller radius t − (a + 1), and the interior spheres at `e = a + j/N` lie ordered between them.
- **REQ-10 — Event horizon unchanged:** The simulation shall keep the sphere emitted at t = 0 as the eseményhorizont with radius t at simulation time t at every resolution level.
- **REQ-11 — Baseline equivalence:** WHEN the resolution level is 1, the simulation shall emit and display the same shells at the same centers and radii as the existing one-shell-per-simulation-time-unit behavior, with each impulse represented by its two boundary spheres and shared boundaries counted once.
- **REQ-12 — Integer-time impulse-boundary subset:** At any resolution level N, the simulation shall include the shells emitted at each integer simulation time as kiáradási impulzushatár (emission impulse boundary) spheres shared by adjacent impulses, present as a subset of the full emitted shell set with identical centers and radii.
- **REQ-13 — Zero-radius shell and full emitted count:** The simulation shall not display a léthullám sphere whose radius is 0; at t = 0 no emitted sphere is visible, and at t = 10 the full emitted shell set contains exactly 10N positive-radius spheres counting each shared impulse boundary once (N = 2: 20; N = 5: 50; N = 10: 100; baseline N = 1: 10).
- **REQ-14 — Shared shell appearance:** The simulation shall render every emitted visible-space and complementary impulse sphere at every resolution level as a thin, 20%-opaque translucent spherical surface across its projected interior, not as an outline only, with color governed solely by CAP-10.
- **REQ-15 — Lighting consistency:** The simulation shall illuminate every emitted visible-space and complementary impulse sphere at every resolution level with diffuse shading from the fixed scene light derived from that sphere's own center, update shading as the camera orbits, and render without specular highlights, artificial rim lighting or cast shadows, using the CAP-10 color.
- **REQ-16 — Natural opacity accumulation:** The simulation shall combine overlapping visible-space and complementary impulse spheres from denser emission with the existing opacity compositing, without reducing per-sphere opacity, adding fill or hiding a sphere that would contribute to the image solely because of resolution level.
- **REQ-17 — Viewport persistence:** The simulation shall preserve each emitted visible-space and complementary impulse sphere's projected surface visibility when its outline leaves the viewport and its expansion for later zoom at every resolution level.
- **REQ-18 — Preview unchanged:** The simulation shall keep the t = 0 forrás-előnézet governed by the existing 3–5 circle count and wave-family arrangement, without adding or removing preview circles for resolution level N, with preview color governed by CAP-10.
- **REQ-19 — AV independent of resolution:** The simulation shall keep the jelenpont's motion and the dimensionless AV relationship unchanged at every resolution level, with jelenpont position `(AV * t, 0, 0)`.
- **REQ-20 — AV forms preserved:** The simulation shall display the symmetric form at AV 0, denser +x past-space density at 0 < AV < 1, jelenpont and eseményhorizont coincidence at AV 1, and a conical form above AV 1 for the displayed impulse sphere set at every resolution level.
- **REQ-21 — Projection consistency:** The simulation shall project all impulse spheres, their centers and the jelenpont with the same world-to-view mapping and zoom scaling, preserving their proportions across zoom changes and at device pixel ratios 1 and 2.
- **REQ-22 — View and light unchanged:** The simulation shall retain the orthographic view, disabled shadows, zoom behavior and fixed light at every resolution level.
- **REQ-23 — AV recalculation:** WHEN the viewer applies an AV change in any phase, the simulation shall recompute the jelenpont and the full emitted shell set with the N+1-sphere impulse representation at the current global resolution, counting shared boundaries once, from t = 0 at the unchanged simulation time, run phase and alternating emission phase, and display the routing-eligible subset immediately.
- **REQ-24 — Pause freezes dense field:** WHILE paused at resolution level N, the simulation shall freeze simulation time, the current alternating emission phase, the jelenpont and the full emitted shell set, allow camera and zoom control, and resume from the frozen time and alternating emission phase.
- **REQ-25 — Held endpoint:** WHEN the simulation reaches t = 10 at the current global resolution level N, the simulation shall stop and hold at t = 10 with the jelenpont and the full emitted set of 10N positive-radius spheres retained and frozen at their t = 10 centers and radii, counting shared boundaries once, without resetting to t = 0.
- **REQ-26 — Held AV change:** WHILE held at t = 10, WHEN the viewer applies a valid AV change, the simulation shall recompute the jelenpont and the full emitted set of 10N spheres with the N+1-sphere impulse representation at unchanged t = 10 with unchanged radii, counting shared boundaries once, keep the held state, frozen time, alternating emission phase and CAP-10 colors unchanged, display the routing-eligible subset, and keep the preview hidden.
- **REQ-27 — Preview visibility unchanged:** The simulation shall preserve existing preview visibility at every resolution level: visible only while stopped at t = 0, and hidden while running, paused or held.
- **REQ-28 — Stop reset:** WHEN the viewer presses Stop in any phase at the current resolution level N, the simulation shall return to t = 0 with the jelenpont at the origin and clear the full emitted impulse sphere set across the visible and imperceptible spaces, retaining AV, the current session resolution, CAP-10 colors and camera and zoom settings, and restoring the preview with the retained AV.
- **REQ-29 — New run:** WHEN the viewer starts a new run from stopped or held at the current resolution level N, the simulation shall start from t = 0 at the same resolution level with the same N+1-sphere impulse representation, retaining AV, view settings and CAP-10 colors.
- **REQ-30 — Frame-rate target:** The simulation shall continue targeting 60 displayed frames per second at every resolution level, including baseline level 1 and offered levels 2, 5 and 10.
- **REQ-31 — Timing modes:** The simulation shall apply the existing frame-handling drop and slowdown modes unchanged at every resolution level without changing the alternating schedule or resolution cadence: drop maintains real-time advance by skipping late frames, and slowdown displays every simulation frame even when elapsed real time exceeds 10 seconds.
- **REQ-32 — Exact endpoint under timing modes:** Reaching t = 10 at any resolution level shall display and hold the exact t = 10 state in both timing modes with the full emitted set of 10N positive-radius spheres retained counting shared boundaries once and the displayed impulse sphere set following the CAP-8 boundary rules and the displayed counts in REQ-46/REQ-51, including when frame dropping would skip the final frame or slowdown extends elapsed real time.
- **REQ-33 — No automatic density change:** The simulation shall not automatically lower the effective resolution level, drop shells or alter shell density based on rendering load; resolution changes only through startup configuration or an explicit viewer selection.
- **REQ-34 — Run lifecycle and source popup unchanged:** The simulation shall preserve the existing stopped, running, paused and held transitions, control-bar icon and outline behavior, and source-preview popup lifetime at every resolution level.
- **REQ-35 — Resolution popup opens on right click:** WHEN the viewer right-clicks in the space view in any phase, the simulation shall open a new resolution popup without changing camera orientation or simulation state.
- **REQ-36 — Global for all sources:** The resolution popup shall control one global resolution applicable to all sources, not per-source resolution.
- **REQ-37 — Popup levels and current level:** The resolution popup shall present the offered levels 2, 5 and 10 and display the current effective resolution level, including baseline level 1 when it is the fallback; baseline level 1 is not selectable.
- **REQ-38 — Immediate resolution application:** WHEN the viewer selects an offered resolution level in the resolution popup, the simulation shall apply the new global resolution immediately and recompute the jelenpont and the full emitted shell set from t = 0 at the current simulation time with the new resolution's N+1-sphere impulse representation, counting shared boundaries once, displaying the routing-eligible subset immediately.
- **REQ-39 — Resolution change preserves phases and boundaries:** WHEN the global resolution changes, the simulation shall keep simulation time, run phase, alternating emission phase and integer impulse boundaries unchanged with no reset; apply the same CAP-8 alternating schedule, impulse assignment and routing at the new resolution's N+1-sphere representation; keep CAP-10 colors and the jelenpont's current phase color unchanged; and preserve state as follows: at stopped t = 0 no emitted spheres appear and the preview stays unchanged; while running time continues from the same value and the preview stays hidden; while paused the simulation stays paused and the preview stays hidden; and while held at t = 10 it stays held at t = 10 with the full emitted set of 10N positive-radius spheres retained and frozen counting shared boundaries once, no new emission, the routing-eligible displayed set updated to the new N counts, and the preview hidden.
- **REQ-40 — Session retention:** The selected resolution level shall persist as session state across Stop, pause, the held endpoint and new runs until the viewer selects another offered level or the application restarts.
- **REQ-41 — Next start reads config:** The next application start shall read the resolution setting from `src/config.toml` again, and runtime resolution changes shall not alter that file.
- **REQ-42 — Popup independence:** The resolution popup shall remain separate from the forrás-előnézet popup without changing AV, simulation time, run phase, alternating emission phase, CAP-10 colors, preview circles, camera, zoom or the source-preview popup state when opened, closed or used.
- **REQ-43 — Resolution popup dismissal:** The viewer shall be able to dismiss the resolution popup without changing the global resolution.
- **REQ-44 — Cadence and representation preserved under alternating existence:** WHILE alternating existence (CAP-8) is enabled, the simulation shall keep the resolution cadence of N spheres per simulation time unit and the N-part subdivision with N+1 spheres per thickness-1 impulse at `a + j/N` unchanged, leaving the alternating schedule, visible-complementary impulse assignment, routing and display boundary rules to CAP-8.
- **REQ-45 — Full emitted set retained and recomputed:** The simulation shall retain the full emitted impulse sphere set at the current resolution level across the visible and imperceptible spaces, counting each shared impulse boundary once, and recompute it with the current N+1-sphere representation on AV and resolution changes, including while held at t = 10 without emitting new output.
- **REQ-46 — Displayed shell set under alternating existence:** At every simulation time at resolution level N, the simulation shall display the CAP-8 routing-eligible impulse spheres: all 10N emitted spheres, counting shared boundaries once, when alternating existence is disabled or complementary display is enabled, and all N+1 spheres of each visible thickness-1 impulse — outer boundary, interior spheres and inner boundary — when alternating existence is enabled and complementary display is disabled, omitting complementary impulse interior spheres and rendering each shared boundary sphere as a boundary of its adjacent visible impulse.
- **REQ-47 — Color independence from resolution:** The simulation shall keep all jelenpont and visible, complementary and shared-boundary impulse sphere colors governed only by the CAP-10 color rules, independent of resolution level and resolution changes, preserving the chosen and paired complementary colors and the jelenpont's current phase color across a resolution change.
- **REQ-48 — Complementary appearance parity:** At every resolution level, the simulation shall render complementary impulse spheres with the same thin 20%-opaque translucent spherical shell appearance, geometry, expansion and diffuse lighting as visible impulse spheres, using only the CAP-10 paired complementary color as the distinction, with no outline-only or other non-color appearance difference.
- **REQ-49 — Impulse subdivision and N+1 representation:** At resolution level N, the simulation shall divide each thickness-1 kiáradási impulzus (emission impulse) spanning `[a, a + 1]` into N parts and represent it with N+1 léthullám spheres at emission times `a + j/N` (j = 0, …, N): an outer boundary sphere at `a`, N−1 interior spheres, and an inner boundary sphere at `a + 1`, so N = 2 uses three spheres at `a`, `a + 0.5` and `a + 1`.
- **REQ-50 — Shared impulse boundary spheres:** The simulation shall count each kiáradási impulzushatár (emission impulse boundary) sphere at integer simulation times 0, 1, 2, … once in the full emitted shell set and in displayed sets that include both adjacent impulses, with each boundary sphere shared by the impulse ending there and the impulse starting there.
- **REQ-51 — Displayed impulse counts at the held endpoint:** At the held t = 10 endpoint at resolution level N, the simulation shall display 5(N+1) positive-radius spheres when alternating existence is enabled and complementary display is disabled (15 at N = 2, 30 at N = 5, 55 at N = 10; 10 at baseline fallback N = 1), and all 10N positive-radius spheres when alternating existence is disabled or complementary display is enabled (20, 50 and 100 at offered levels; 10 at baseline fallback), composed of 5N visible-category and 5N complementary-category spheres when complementary display is enabled (N = 2: 10 and 10).

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Configure startup resolution and render denser impulse spheres | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, REQ-07, REQ-08, REQ-09, REQ-10, REQ-11, REQ-12, REQ-13, REQ-14, REQ-15, REQ-16, REQ-17, REQ-18, REQ-19, REQ-20, REQ-21, REQ-22, REQ-48, REQ-49, REQ-50 | INV-1, INV-2, INV-3 | — |
| Set global resolution from the right-click popup | REQ-35, REQ-36, REQ-37, REQ-38, REQ-39, REQ-40, REQ-41, REQ-42, REQ-43, REQ-47 | — | — |
| Denser impulse spheres through pause, AV changes, the held endpoint, alternating existence and load | REQ-23, REQ-24, REQ-25, REQ-26, REQ-27, REQ-28, REQ-29, REQ-30, REQ-31, REQ-32, REQ-33, REQ-34, REQ-44, REQ-45, REQ-46, REQ-51 | INV-3, INV-4, INV-5 | — |

## Done when

- The offered global levels 2, 5 and 10, shipped default 2, baseline 1 fallback, independent config validation and N+1-sphere impulse representation at a + j/N satisfy REQ-01–REQ-22 and REQ-48–REQ-50.
- The right-click global resolution popup presents levels 2/5/10 with baseline 1 read-only and applies selections immediately at unchanged simulation time, run phase, alternating emission phase, impulse boundaries and colors in stopped, running, paused and held states (REQ-35–REQ-43, REQ-47).
- The held t = 10 endpoint retains the full emitted set of 10N positive-radius spheres and displays 5(N+1) or 10N spheres according to the CAP-8 boundary rules, while maintaining the 60 fps target, both timing modes, preview independence and Stop/new-run/AV behavior across all levels (REQ-23–REQ-34, REQ-44–REQ-46, REQ-51).

## Boundaries

- Non-goal: per-source resolution and automatic or adaptive quality reduction.
- Non-goal: the thickness-1 impulse and alternating schedule/routing/complementary-mode controls (CAP-8), palette colors and color control (CAP-10), several points, pulsation and rotation, changing shell color, opacity, lighting, projection, shadows or light, changing AV behavior or the fixed t = 10 endpoint, the remaining UI (CAP-5), and treating resolution as viewport pixel density or mesh tessellation.
- Touch point: point emission, propagation and config loading pattern — used by this epic; owner: epic-point-emission.
- Touch point: source-preview popup, preview count/visibility, AV recalculation, pause and held endpoint — used by this epic; owner: epic-source-preview.
- Touch point: run-control lifecycle and fixed light — used by this epic; owner: epic-run-control.
- Touch point: space view projection, camera, zoom and lighting — used by this epic; owner: epic-space-view.
- Touch point: alternating schedule/routing and impulse boundaries — used by this epic; owner: epic-alternating-existence.
- Touch point: palette and rendered sphere colors — used by this epic; owner: epic-colors.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, section Capabilities
- brief — `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`
- glossary — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/glossary.md`
- prd — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-resolution-increase/prd-epic-resolution-increase.md`, section Requirements
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`
- architecture — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md`

## Notes

- Decision (2026-12-25): the fresh replan adopts the final v1.3.0 epic PRD and its aligned UX companions and architecture v1.3.0; the epic is refined with verbatim requirements and sliced into the stories in its breakdown.
- Decision (2026-12-25): the build order places this epic after the completed foundation epics and the prior new capability in the chain epic-colors -> epic-resolution-increase -> epic-alternating-existence; the delivery order follows the shared code and seam dependencies.
- Decision (2026-12-26): the user accepted closure after the closure check found the epic clean (all 51 requirements, INV-1–INV-5, companions and `Done when` verified against implementation evidence) and the retrospective verdict is `accepted-with-open-items` (`DW-1`, `DW-2` non-blocking, plus the headless retrospective's environment proposals left for decision); all three stories and the epic are marked done.
