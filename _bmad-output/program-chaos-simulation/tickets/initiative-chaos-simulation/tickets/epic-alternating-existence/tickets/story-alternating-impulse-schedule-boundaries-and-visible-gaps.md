---
id: 1
type: story
title: "Alternating impulse schedule, boundaries and visible gaps"
parent: "epic-alternating-existence"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-05", "REQ-06", "REQ-07", "REQ-08", "REQ-09", "REQ-10", "REQ-11", "REQ-12", "REQ-13", "REQ-14", "REQ-15", "REQ-16", "REQ-17", "REQ-18", "REQ-22", "REQ-37", "REQ-38", "REQ-39", "REQ-46", "REQ-47", "REQ-48", "REQ-49"]
invariants: ["INV-1", "INV-2", "INV-3"]
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: ["epic-resolution-increase"]
refined: true
hitl: false
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Alternating impulse schedule, boundaries and visible gaps

## Description

The simulation reads alternating-existence settings from src/config.toml with independent fallbacks, uses fixed 1/1 visible and imperceptible phases starting visible at t = 0, and routes every CAP-9 emission by simulation time across thickness-1 impulses with integer shared boundaries. At resolution N each impulse is represented by N+1 spheres; with complementary display disabled all N+1 spheres of each visible impulse render in the chosen color while complementary interiors are omitted so visible gaps appear.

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
- **REQ-22 — Schedule independent of AV, resolution and real time:** The simulation shall determine the alternating schedule from simulation time only, independent of AV, resolution level and elapsed real time.
- **REQ-37 — Timing modes unchanged:** WHILE alternating existence is enabled, the simulation shall apply the existing frame-handling modes without changing the alternating schedule or the resolution cadence.
- **REQ-38 — Shipped defaults:** The simulation's shipped `src/config.toml` shall enable alternating existence with visible-phase and imperceptible-phase durations of 1 simulation time unit each and disable complementary display.
- **REQ-39 — Total emitted shell count:** The simulation shall emit 10N positive-radius shells by `t = 10` simulation time units at resolution level N with alternating existence enabled, counting each shared impulse boundary once across the visible and imperceptible impulse spaces.
- **REQ-46 — Independent config validation:** The simulation shall validate each `src/config.toml` setting — `frame_handling`, `preview_count`, resolution, alternating-existence enabled setting and phase durations, and complementary display — independently with that setting's own fallback.
- **REQ-47 — Emission impulse thickness and boundaries:** The simulation shall define each kiáradási impulzus (emission impulse) with thickness 1 simulation time unit and kiáradási impulzushatár (emission impulse boundaries) at integer simulation times 0, 1, 2, …, with adjacent impulses sharing each boundary sphere.
- **REQ-48 — Resolution impulse representation:** At resolution level N, the simulation shall divide each impulse into N parts and represent it with N+1 léthullám spheres at emission times `a + j/N` (j = 0, …, N): an outer boundary at `a`, N−1 interior spheres, and an inner boundary at `a + 1`, so N = 2 uses 3 spheres at `a`, `a + 0.5` and `a + 1`.
- **REQ-49 — Impulse sphere orientation and geometry:** At simulation time `t`, the simulation shall place each impulse's outer boundary sphere at its start emission time `a` with radius `t − a` and its inner boundary sphere at its end emission time `a + 1` with radius `t − (a + 1)`, ordering the interior spheres between them by emission time, so the outer boundary has the larger radius and the inner boundary the smaller radius and each sphere stays centered at the jelenpont's position at its emission time.

## Invariants & Boundaries

- Binding invariants: `INV-1` (View), `INV-2` (Moving first point), `INV-3` (Distance as delay).
- Must not change: The source preview stays the continuous configured circle set independent of alternating impulses and resolution; complementary waves are excluded.
- Must not change: Resolution cadence, AV motion and forms, camera/zoom/light and the held t = 10 endpoint remain unchanged when alternating existence is disabled.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01 | Startup configuration scenario at the public app seam | The simulation shall read the alternating-existence enabled setting, the visible-phase duration, the imperceptible-phase duration, and the complementary-display setting from the program's `src/config.toml` at application startup. | Automated test; native or offscreen visual check |
| REQ-02 | Configuration takes effect at startup scenario at the public app seam | The simulation shall apply changes to the alternating-existence settings only at application startup. | Automated test; native or offscreen visual check |
| REQ-03 | Disabled on missing or invalid enable setting scenario at the public app seam | IF the alternating-existence setting is missing or is not a valid true-or-false value, THEN the simulation shall disable alternating existence. | Automated test; native or offscreen visual check |
| REQ-04 | Disabled on missing or invalid duration scenario at the public app seam | IF alternating existence is enabled and either phase duration is missing, non-numeric, non-positive, not finite, or not equal to 1 simulation time unit, THEN the simulation shall disable alternating existence. | Automated test; native or offscreen visual check |
| REQ-05 | Complementary disabled by default scenario at the public app seam | IF the complementary-display setting is missing or is not a valid true-or-false value, THEN the simulation shall disable complementary display. | Automated test; native or offscreen visual check |
| REQ-06 | Complementary requires alternating existence scenario at the public app seam | IF alternating existence is disabled, THEN the simulation shall render no complementary impulse spheres regardless of the complementary-display setting. | Automated test; native or offscreen visual check |
| REQ-07 | Alternating schedule scenario at the public app seam | WHILE alternating existence is enabled, the simulation shall alternate in simulation time a visible phase of 1 simulation time unit and an imperceptible phase of 1 simulation time unit, starting with a visible phase at simulation time 0 ... | Automated test; native or offscreen visual check |
| REQ-08 | Impulse boundary membership scenario at the public app seam | WHEN an emission time equals an integer emission impulse boundary shared by two adjacent impulses, the simulation shall treat the boundary sphere as belonging to both adjacent impulses. | Automated test; native or offscreen visual check |
| REQ-09 | Alternating routing of resolution cadence scenario at the public app seam | WHILE alternating existence is enabled, the simulation shall apply the alternating schedule and visible-or-complementary impulse assignment to every emission at the CAP-9 resolution cadence during both phases without changing that cadence. | Automated test; native or offscreen visual check |
| REQ-10 | Visible impulse destination scenario at the public app seam | WHEN the simulation produces a visible impulse, the simulation shall emit the impulse into the visible szimulációs tér. | Automated test; native or offscreen visual check |
| REQ-11 | Complementary impulse destination scenario at the public app seam | WHEN the simulation produces a complementary impulse, the simulation shall emit the impulse into the imperceptible simulation space. | Automated test; native or offscreen visual check |
| REQ-12 | Jelenpont visible and clickable scenario at the public app seam | WHILE alternating existence is enabled, the simulation shall keep the jelenpont visible and clickable in the visible szimulációs tér during both visible and imperceptible phases. | Automated test; native or offscreen visual check |
| REQ-13 | Jelenpont motion in both phases scenario at the public app seam | WHILE alternating existence is enabled, the simulation shall move the jelenpont along the positive x axis at AV times the léthullám expansion rate during both visible and imperceptible phases. | Automated test; native or offscreen visual check |
| REQ-14 | Visible impulse display scenario at the public app seam | WHILE alternating existence is enabled and complementary display is disabled, the simulation shall render in the visible szimulációs tér all N+1 spheres of every visible impulse at the current resolution level — its outer boundary, inter... | Automated test; native or offscreen visual check |
| REQ-15 | Visible gaps scenario at the public app seam | WHILE alternating existence is enabled and complementary display is disabled, the simulation shall omit every interior sphere of each complementary impulse and render no complementary impulse spheres except the shared boundary spheres sh... | Automated test; native or offscreen visual check |
| REQ-16 | Continuous expansion of rendered waves scenario at the public app seam | WHILE alternating existence is enabled, the simulation shall continue expanding every rendered léthullám sphere at the léthullám expansion rate during both visible and imperceptible phases. | Automated test; native or offscreen visual check |
| REQ-17 | Wave center and radius scenario at the public app seam | WHEN the simulation emits a léthullám sphere, the simulation shall center the sphere at the jelenpont's position at its emission time and give it radius equal to the current simulation time minus its emission time. | Automated test; native or offscreen visual check |
| REQ-18 | Disabled behavior unchanged scenario at the public app seam | WHILE alternating existence is disabled, the simulation shall render every emitted léthullám in the visible szimulációs tér as the existing foundation specifies at the current CAP-9 resolution level. | Automated test; native or offscreen visual check |
| REQ-22 | Schedule independent of AV, resolution and real time scenario at the public app seam | The simulation shall determine the alternating schedule from simulation time only, independent of AV, resolution level and elapsed real time. | Automated test; native or offscreen visual check |
| REQ-37 | Timing modes unchanged scenario at the public app seam | WHILE alternating existence is enabled, the simulation shall apply the existing frame-handling modes without changing the alternating schedule or the resolution cadence. | Automated test; native or offscreen visual check |
| REQ-38 | Shipped defaults scenario at the public app seam | The simulation's shipped `src/config.toml` shall enable alternating existence with visible-phase and imperceptible-phase durations of 1 simulation time unit each and disable complementary display. | Automated test; native or offscreen visual check |
| REQ-39 | Total emitted shell count scenario at the public app seam | The simulation shall emit 10N positive-radius shells by `t = 10` simulation time units at resolution level N with alternating existence enabled, counting each shared impulse boundary once across the visible and imperceptible impulse spaces. | Automated test; native or offscreen visual check |
| REQ-46 | Independent config validation scenario at the public app seam | The simulation shall validate each `src/config.toml` setting — `frame_handling`, `preview_count`, resolution, alternating-existence enabled setting and phase durations, and complementary display — independently with that setting's own fa... | Automated test; native or offscreen visual check |
| REQ-47 | Emission impulse thickness and boundaries scenario at the public app seam | The simulation shall define each kiáradási impulzus (emission impulse) with thickness 1 simulation time unit and kiáradási impulzushatár (emission impulse boundaries) at integer simulation times 0, 1, 2, …, with adjacent impulses sharing... | Automated test; native or offscreen visual check |
| REQ-48 | Resolution impulse representation scenario at the public app seam | At resolution level N, the simulation shall divide each impulse into N parts and represent it with N+1 léthullám spheres at emission times `a + j/N` (j = 0, …, N): an outer boundary at `a`, N−1 interior spheres, and an inner boundary at ... | Automated test; native or offscreen visual check |
| REQ-49 | Impulse sphere orientation and geometry scenario at the public app seam | At simulation time `t`, the simulation shall place each impulse's outer boundary sphere at its start emission time `a` with radius `t − a` and its inner boundary sphere at its end emission time `a + 1` with radius `t − (a + 1)`, ordering... | Automated test; native or offscreen visual check |

Verify: Start with shipped and invalid alternating configs, run with N = 2/5/10 and verify impulse boundaries, N+1 spheres per impulse, visible gaps, shared-boundary counting, jelenpont motion/visibility, unchanged disabled behavior and both timing modes.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-alternating-existence/epic-alternating-existence.md`, Requirements
- prd — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-alternating-existence/prd-epic-alternating-existence.md`, Requirements
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md`
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence-states.svg`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`
- architecture — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md`

## Notes

- Scope source: final Alternating existence epic PRD v1.3.0, aligned UX companions and accepted architecture v1.3.0, adopted by the 2026-12-25 fresh replan.
- Risk: medium — Start with shipped and invalid alternating configs, run with N = 2/5/10 and verify impulse boundaries, N+1 spheres per impulse, visible gaps, shared-boundary counting, jelenpont motion/visibility, unchanged disabled behavior and both timing modes.
