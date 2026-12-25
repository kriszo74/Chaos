---
id: 1
type: story
title: "Configure startup resolution and render denser impulse spheres"
parent: "epic-resolution-increase"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-05", "REQ-06", "REQ-07", "REQ-08", "REQ-09", "REQ-10", "REQ-11", "REQ-12", "REQ-13", "REQ-14", "REQ-15", "REQ-16", "REQ-17", "REQ-18", "REQ-19", "REQ-20", "REQ-21", "REQ-22", "REQ-48", "REQ-49", "REQ-50"]
invariants: ["INV-1", "INV-2", "INV-3"]
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: ["epic-colors"]
refined: true
hitl: false
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Configure startup resolution and render denser impulse spheres

## Description

The viewer configures an offered resolution level in src/config.toml and starts the application; each thickness-1 impulse is divided into N parts and represented by N+1 spheres at a + j/N, with integer shared boundaries counted once. The full emitted set at t = 10 contains 10N positive-radius spheres, the forms and appearance remain consistent, and the t = 0 preview stays independent of resolution.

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
- **REQ-48 — Complementary appearance parity:** At every resolution level, the simulation shall render complementary impulse spheres with the same thin 20%-opaque translucent spherical shell appearance, geometry, expansion and diffuse lighting as visible impulse spheres, using only the CAP-10 paired complementary color as the distinction, with no outline-only or other non-color appearance difference.
- **REQ-49 — Impulse subdivision and N+1 representation:** At resolution level N, the simulation shall divide each thickness-1 kiáradási impulzus (emission impulse) spanning `[a, a + 1]` into N parts and represent it with N+1 léthullám spheres at emission times `a + j/N` (j = 0, …, N): an outer boundary sphere at `a`, N−1 interior spheres, and an inner boundary sphere at `a + 1`, so N = 2 uses three spheres at `a`, `a + 0.5` and `a + 1`.
- **REQ-50 — Shared impulse boundary spheres:** The simulation shall count each kiáradási impulzushatár (emission impulse boundary) sphere at integer simulation times 0, 1, 2, … once in the full emitted shell set and in displayed sets that include both adjacent impulses, with each boundary sphere shared by the impulse ending there and the impulse starting there.

## Invariants & Boundaries

- Binding invariants: `INV-1` (View), `INV-2` (Moving first point), `INV-3` (Distance as delay).
- Must not change: The t = 0 preview count and wave-family arrangement, AV motion/forms, projection, camera, zoom and fixed light.
- Must not change: Independent validation of every src/config.toml key and the baseline N = 1 fallback.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01 | Resolution level definition scenario at the public app seam | The simulation shall define each resolution level as an integer number N of léthullám spheres emitted per simulation time unit, where baseline level 1 is the existing-behavior baseline and the missing/invalid-value fallback, not an offer... | Automated test; native or offscreen visual check |
| REQ-02 | Offered levels scenario at the public app seam | The simulation shall offer exactly the resolution levels 2, 5 and 10 (maximum 10), excluding baseline level 1 from selection. | Automated test; native or offscreen visual check |
| REQ-03 | Startup source and default scenario at the public app seam | The simulation shall read the initial resolution level from the program's `src/config.toml` at startup, with shipped default 2. | Automated test; native or offscreen visual check |
| REQ-04 | Config change takes next start scenario at the public app seam | Changes to the resolution setting in `src/config.toml` shall take effect at the next application start. | Automated test; native or offscreen visual check |
| REQ-05 | Missing or invalid fallback scenario at the public app seam | IF `src/config.toml` is missing or the resolution setting is missing, not 2, 5 or 10, not an integer, or otherwise invalid, THEN the simulation shall use baseline level 1. | Automated test; native or offscreen visual check |
| REQ-06 | Independent validation scenario at the public app seam | The simulation shall validate each `src/config.toml` key — `frame_handling`, `preview_count`, resolution, and the CAP-8 alternating-existence enabled setting, phase durations, and complementary-display setting — independently with that s... | Automated test; native or offscreen visual check |
| REQ-07 | Emission cadence scenario at the public app seam | WHILE the simulation advances at resolution level N, the simulation shall emit a new léthullám sphere every 1/N simulation time units at emission times `k/N` (k = 0, 1, ...), including at simulation time 0. | Automated test; native or offscreen visual check |
| REQ-08 | Emission position scenario at the public app seam | WHEN the simulation emits a new léthullám sphere at emission time e, the simulation shall start the sphere at the jelenpont's position at e. | Automated test; native or offscreen visual check |
| REQ-09 | Fixed center, radius and impulse orientation scenario at the public app seam | The simulation shall keep each emitted léthullám sphere centered at its emission position with radius t − e at simulation time t, expanding at 1 simulation distance unit per simulation time unit independently of N, AV, alternating phase ... | Automated test; native or offscreen visual check |
| REQ-10 | Event horizon unchanged scenario at the public app seam | The simulation shall keep the sphere emitted at t = 0 as the eseményhorizont with radius t at simulation time t at every resolution level. | Automated test; native or offscreen visual check |
| REQ-11 | Baseline equivalence scenario at the public app seam | WHEN the resolution level is 1, the simulation shall emit and display the same shells at the same centers and radii as the existing one-shell-per-simulation-time-unit behavior, with each impulse represented by its two boundary spheres an... | Automated test; native or offscreen visual check |
| REQ-12 | Integer-time impulse-boundary subset scenario at the public app seam | At any resolution level N, the simulation shall include the shells emitted at each integer simulation time as kiáradási impulzushatár (emission impulse boundary) spheres shared by adjacent impulses, present as a subset of the full emitte... | Automated test; native or offscreen visual check |
| REQ-13 | Zero-radius shell and full emitted count scenario at the public app seam | The simulation shall not display a léthullám sphere whose radius is 0; at t = 0 no emitted sphere is visible, and at t = 10 the full emitted shell set contains exactly 10N positive-radius spheres counting each shared impulse boundary onc... | Automated test; native or offscreen visual check |
| REQ-14 | Shared shell appearance scenario at the public app seam | The simulation shall render every emitted visible-space and complementary impulse sphere at every resolution level as a thin, 20%-opaque translucent spherical surface across its projected interior, not as an outline only, with color gove... | Automated test; native or offscreen visual check |
| REQ-15 | Lighting consistency scenario at the public app seam | The simulation shall illuminate every emitted visible-space and complementary impulse sphere at every resolution level with diffuse shading from the fixed scene light derived from that sphere's own center, update shading as the camera or... | Automated test; native or offscreen visual check |
| REQ-16 | Natural opacity accumulation scenario at the public app seam | The simulation shall combine overlapping visible-space and complementary impulse spheres from denser emission with the existing opacity compositing, without reducing per-sphere opacity, adding fill or hiding a sphere that would contribut... | Automated test; native or offscreen visual check |
| REQ-17 | Viewport persistence scenario at the public app seam | The simulation shall preserve each emitted visible-space and complementary impulse sphere's projected surface visibility when its outline leaves the viewport and its expansion for later zoom at every resolution level. | Automated test; native or offscreen visual check |
| REQ-18 | Preview unchanged scenario at the public app seam | The simulation shall keep the t = 0 forrás-előnézet governed by the existing 3–5 circle count and wave-family arrangement, without adding or removing preview circles for resolution level N, with preview color governed by CAP-10. | Automated test; native or offscreen visual check |
| REQ-19 | AV independent of resolution scenario at the public app seam | The simulation shall keep the jelenpont's motion and the dimensionless AV relationship unchanged at every resolution level, with jelenpont position `(AV * t, 0, 0)`. | Automated test; native or offscreen visual check |
| REQ-20 | AV forms preserved scenario at the public app seam | The simulation shall display the symmetric form at AV 0, denser +x past-space density at 0 < AV < 1, jelenpont and eseményhorizont coincidence at AV 1, and a conical form above AV 1 for the displayed impulse sphere set at every resolutio... | Automated test; native or offscreen visual check |
| REQ-21 | Projection consistency scenario at the public app seam | The simulation shall project all impulse spheres, their centers and the jelenpont with the same world-to-view mapping and zoom scaling, preserving their proportions across zoom changes and at device pixel ratios 1 and 2. | Automated test; native or offscreen visual check |
| REQ-22 | View and light unchanged scenario at the public app seam | The simulation shall retain the orthographic view, disabled shadows, zoom behavior and fixed light at every resolution level. | Automated test; native or offscreen visual check |
| REQ-48 | Complementary appearance parity scenario at the public app seam | At every resolution level, the simulation shall render complementary impulse spheres with the same thin 20%-opaque translucent spherical shell appearance, geometry, expansion and diffuse lighting as visible impulse spheres, using only th... | Automated test; native or offscreen visual check |
| REQ-49 | Impulse subdivision and N+1 representation scenario at the public app seam | At resolution level N, the simulation shall divide each thickness-1 kiáradási impulzus (emission impulse) spanning `[a, a + 1]` into N parts and represent it with N+1 léthullám spheres at emission times `a + j/N` (j = 0, …, N): an outer ... | Automated test; native or offscreen visual check |
| REQ-50 | Shared impulse boundary spheres scenario at the public app seam | The simulation shall count each kiáradási impulzushatár (emission impulse boundary) sphere at integer simulation times 0, 1, 2, … once in the full emitted shell set and in displayed sets that include both adjacent impulses, with each bou... | Automated test; native or offscreen visual check |

Verify: Start with levels 2, 5, 10 and invalid/missing values; verify N+1 geometry, shared-boundary counting, 10N emitted count at t = 10, forms at AV 0/0.5/1/>1, appearance/lighting, preview independence and baseline fallback.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-resolution-increase/epic-resolution-increase.md`, Requirements
- prd — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-resolution-increase/prd-epic-resolution-increase.md`, Requirements
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md`
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`
- architecture — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md`

## Notes

- Scope source: final Resolution increase epic PRD v1.3.0, aligned UX companions and accepted architecture v1.3.0, adopted by the 2026-12-25 fresh replan.
- Risk: medium — Start with levels 2, 5, 10 and invalid/missing values; verify N+1 geometry, shared-boundary counting, 10N emitted count at t = 10, forms at AV 0/0.5/1/>1, appearance/lighting, preview independence and baseline fallback.
