---
tracker_id: ""
type: initiative
title: "Chaos Simulation"
parent: "program-chaos-simulation"
covers: ["INIT-01"]
okrs: []
sources: ["_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md", "_bmad-output/program-chaos-simulation/program-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-source-preview/prd-epic-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-alternating-existence/prd-epic-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-resolution-increase/prd-epic-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-colors/prd-epic-colors.md", "_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md", "_bmad-output/program-chaos-simulation/architecture-audit-8b0b0ba.md"]
companions: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-source-preview/prd-epic-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-alternating-existence/prd-epic-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-resolution-increase/prd-epic-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-colors/prd-epic-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: []
status: in-progress
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
updated: "2026-12-29"
---

# Chaos Simulation

## Description

Chaos is a real-time, interactive 3D simulation of a space in which points emit their existence, drawn as expanding spheres. This initiative is the rebuild: a foundation that can carry the interaction work and a git history the author controls. It derives from the product brief at `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`.

## Outcome

The author and a small circle of 5-10 people run a real-time, interactive 3D simulation whose interaction engine advances round after round, and presentations made with it reach thousands of viewers.

## OKRs

The author assesses progress qualitatively. The following indicators can overlap and do not change the current migration's acceptance criteria.

| Horizon | Evidence of progress |
| --- | --- |
| Current development | The author can demonstrate a phenomenon from their existing model that Chaos could not previously simulate, or verify a correction that brings the simulation closer to that model. |
| Medium-term illustration | The author can use figures and animations from Chaos in articles and presentations. |
| Long-term research | A simulation helps the author identify a new relationship, test a hypothesis or correct the theory. Such insights can also arise during development. |

## Capabilities

| ID | Capability / Workstream | Owning Children | OKRs Moved |
| --- | --- | --- | --- |
| CAP-1 | Real-time 3D view: a freely flying camera, orthographic projection, no shadows, one light source | epic-space-view | - |
| CAP-2 | Point appearance: each point emits its existence as expanding spheres, radius shows propagation over time, and a point can pulsate and rotate | epic-point-emission | - |
| CAP-3 | Run control: the viewer starts the simulation and it stops at t = 10 simulation time units | epic-run-control | - |
| CAP-4 | Interactions between sources: test combinations of independently switchable behaviors for [time-loop formation](#time-loop-research) | parked | - |
| CAP-5 | Remaining UI: log viewer, settings tab (interaction parameters, colors, time speed), and control panel that adds a point and sets its AV, direction, rotation, and color; the Play/Pause and Stop control bar and source-preview popup are built in the foundation | parked | - |
| CAP-6 | Multiple points: several points, each with direction, speed, rotation, and color | parked | - |
| CAP-7 | Forrás-előnézet: the viewer sets AV in a source popup, previews the form at t = 0, pauses the run, observes the held t = 10 endpoint, and sees the moving jelenpont recalculated retroactively at unchanged time | epic-source-preview | - |
| CAP-8 | Váltott létezés (alternating existence): fixed 1/1 visible and imperceptible phases with thickness-1 emission impulses and shared integer boundaries; resolution N represents each impulse as N+1 spheres, visible impulses render all N+1 spheres when complementary display is disabled, complementary display renders shared boundaries in the starting-impulse color, and AV, pause, held endpoint, preview and colors compose | epic-alternating-existence | - |
| CAP-9 | Felbontásnövelés (resolution increase): global resolution levels 2, 5 and 10 (default 2, baseline 1 fallback), N+1 spheres per impulse at a + j/N, 10N emitted positive-radius spheres at t = 10, 5(N+1) or 10N displayed by the impulse-boundary rules, and the right-click resolution popup applying immediately at unchanged time, phase and colors | epic-resolution-increase | - |
| CAP-10 | Színek (colors): fixed 10-color / 5-reciprocal-pair palette, source-preview popup color control, chosen and paired complementary colors, phase-linked jelenpont color, visible/complementary/shared-boundary sphere colors, chosen-color preview circles and session-only retention | epic-colors | - |
| CAP-11 | S0: capture a green desktop and native baseline and independent fixtures | epic-s0-baseline | - |
| CAP-12 | S1: Qt-free geometry with a compatible desktop helper | epic-s1-geometry | - |
| CAP-13 | S2: pure source and shell roles with a compatible color adapter | epic-s2-roles | - |
| CAP-14 | S3: one startup decoder with independent fallbacks | epic-s3-startup | - |
| CAP-15 | S4: Qt-free state machine, schedule and owned snapshots | epic-s4-simulation | - |
| CAP-16 | Shared verification: guards, isolated Simulation values, integrated prerequisite proof and owner-split test documentation | epic-shared-migration-verification | - |
| CAP-17 | Simulation parameter definitions for the Tools catalogue | epic-parameter-definitions | - |
| CAP-18 | Disabled-interaction reference parity | epic-disabled-interaction-parity | - |
| CAP-19 | Harden audited module boundaries and make isolation and architecture guard evidence reliable | epic-architecture-hardening | - |

## Invariants

- **INV-1 - View:** The simulation shall render the view with orthographic projection and shadows disabled.
- **INV-2 - Moving first point:** The first point shall start at the origin (0,0,0) and move along the positive x axis at AV times the léthullám expansion rate.
- **INV-3 - Distance as delay:** The simulation shall represent the distance reached by the point's existence through the sphere's radius as time advances.
- **INV-4 - Fixed run length:** A started run shall stop when t reaches 10 simulation time units, hold at t = 10 until Stop or a new run, and not reset to t = 0.
- **INV-5 - Viewer control:** The viewer shall control the camera and zoom in every phase, including stopped, running, paused, and held.

## Done when

- A viewer sets AV in the source-preview popup, previews the form while stopped at t = 0, and starts a run in which the jelenpont moves along the positive x axis while each new léthullám starts at its current position; pausing freezes time, changing AV recalculates the state at the unchanged time while running, paused or held at t = 10, and at t = 10 the simulation stops and holds the frozen jelenpont and léthullámok at t = 10 with AV, camera and zoom retained and the preview hidden until Stop resets to t = 0 with the origin and no léthullámok or the toggle starts a new run from t = 0 (`INV-2`, `INV-4`).
- The view stays orthographic with shadows off and one fixed light source while the camera flies freely and the viewer controls camera and zoom while stopped, running, paused, and held (`INV-1`, `INV-5`).
- The expanding sphere's radius shows how far the point's existence has propagated over time (`INV-3`); the viewer observes the event externally without camera visibility delay.
- Alternating existence follows startup `src/config.toml` settings with shipped 1/1 phases and independent fallbacks, emits thickness-1 impulses with integer shared boundaries and N+1 spheres per impulse at resolution N; with complementary display disabled visible impulses show all N+1 spheres and leave gaps at complementary impulses (5(N+1) displayed at t = 10 counting shared boundaries once), while enabling complementary display renders all 10N spheres with shared boundaries colored by the starting impulse and complementary spheres distinguished only by the paired complementary color; AV, pause, held endpoint, Stop, unchanged preview and resolution changes preserve the schedule, emitted set and colors.
- The global resolution level (offered 2, 5 and 10, default 2, baseline 1 fallback) is read from `src/config.toml` and can be changed immediately from the independent right-click resolution popup; each impulse is divided into N parts represented by N+1 spheres at a + j/N, the full emitted set contains 10N positive-radius spheres at t = 10, displayed counts follow the impulse-boundary rules, and pause, AV recalculation, held endpoint, Stop/new runs, preview, forms and both timing modes stay preserved.
- The fixed 10-color palette in five reciprocal pairs (default Turquoise `#40E0D0` ↔ Coral `#FF5263`) is selectable in the source-preview popup, colors the jelenpont by its current emission phase and the rendered impulse spheres by category and shared-boundary rule, uses the chosen color at 65% opacity for preview circles, applies immediately in every state without changing simulation state, is session-only and stays independent of resolution and every `src/config.toml` key.
- Every ticket in the tree names its source, and the author's git history shows what changed and why.
- S4 provides a tested Qt-free API and owned snapshots while the existing Qt clock remains the live owner until GUI G1; the S0–S4 migration gates pass.
- The audited module boundaries and architecture verification gaps are corrected with passing regression evidence.
- The shared P1–P4 prerequisites and the 13.4 test-documentation split pass before T1, G1 and L1 start; D1 definitions pass after the full shared-verification epic and before T3 starts; L2 no-interaction parity passes before the joint migration proof.

## Boundaries

- Non-goal: shadows and perspective projection in the view; they make the spheres read as eggs.
- Non-goal: persisting AV; presets come later.
- Non-goal: a finished interaction engine; it stays a research subject.
- Non-goal: changing the fixed t = 10 simulation-time endpoint.
- Non-goal for the current foundation: viewer control of the light; the existing light remains fixed.
- Non-goal: several points, pulsation and rotation, and the remaining UI (log viewer, settings tab, control panel); CAP-5 and CAP-6 are parked.
- Non-goal: runtime alternating-existence or complementary-display controls and settings UI; alternating existence is startup-config only.
- Non-goal: per-source resolution or automatic/adaptive quality reduction.
- Non-goal: custom palette colors, palette editing, color persistence or presets; colors use the fixed palette and session-only state.
- Touch point: interaction and tools consume the S4 API; owners: `initiative-interaction-engine` and `initiative-tools`. The GUI consumes interaction, owner: `initiative-gui`.

## References

- brief - `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`
- parent - `_bmad-output/program-chaos-simulation/program-chaos-simulation.md`, section Capabilities
- audit - `_bmad-output/program-chaos-simulation/architecture-audit-8b0b0ba.md`, Findings
- epic PRD - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md`, section Changes to the parent
- source-preview PRD - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-source-preview/prd-epic-source-preview.md`
- source-preview UX - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`
- source-preview architecture - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md`
- alternating-existence PRD - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-alternating-existence/prd-epic-alternating-existence.md`
- alternating-existence UX - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md`
- resolution-increase PRD - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-resolution-increase/prd-epic-resolution-increase.md`
- resolution-increase UX - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md`
- colors PRD - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-colors/prd-epic-colors.md`
- colors UX - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md`

## Notes

- Assumption: the brief's remaining Vision items beyond the promoted CAP-8–CAP-10 (remaining UI, several points, pulsation and rotation) are later capabilities in the same initiative, and UI is not a separate initiative.
- Decision: This initiative keeps the simulation tickets and their supporting documents. Chaos also serves as a research tool. Finishing the current development work takes priority. The [proposed research knowledge base](#research-knowledge-base-future-option) adds no delivery requirements.
- Decision: Assess progress on interactions between points using the [simulation indicators](#okrs). Track unattended development separately in the [program outcome](../../program-chaos-simulation.md#outcome).
- Decision: Prioritize [time-loop research](#time-loop-research) when investigating interactions between sources. The brief's “20+” was an estimate. The number of behaviors and the correct combination remain unknown.
- Decision (2026-12-23): the brief gets an initiative container beside it, on the bmad router's suggestion for a scientific project.
- Decision (2026-12-23): nested under `program-chaos-simulation`; the interaction engine splits into its own initiative when its work starts.
- Decision (2026-12-23): this round slices only the foundation epics (space view, point emission, run control); the other capabilities stay parked.
- Decision (2026-12-24): fixed run length means 10 seconds of simulation time; slowdown mode can take longer in wall-clock time.
- Decision (2026-12-24): the author defers viewer light control to later work; the current light stays fixed, and camera and zoom remain viewer-controlled. This supersedes the brief's present-tense light-control wording for the current foundation.
- Parked: CAP-4 — Scientific interactions between sources need a separate research cycle. The current [interaction module](../initiative-interaction-engine/initiative-interaction-engine.md#boundaries) covers user input and session control. Migration can proceed without selecting a scientific model.
- Parked: CAP-5 - the remaining UI is not in this round; it needs UX discovery when taken up.
- Parked: CAP-6 - multiple points are not in this round.
- Parked: viewer light control remains a later goal; its scope and ownership will be decided when taken up.
- Decision: the forrás-előnézet replan adopts the source-preview PRD, adds CAP-7 and epic-source-preview after epic-run-control, replaces INV-2 with the moving first point, removes the non-goal moving the first point away from the origin, adds the non-goal persisting AV, and updates Done when.
- Decision: t is measured in simulation time units; the fixed endpoint is t = 10. By default this corresponds to 10 seconds of real time, which may increase with performance limitations or change with future acceleration or slowdown. This clarifies the earlier simulation-second wording.
- Decision: epic-source-preview supersedes epic-point-emission REQ-01 and epic-run-control REQ-04, REQ-07, REQ-08, REQ-15–REQ-17, its final-image retention wording and its pausing non-goal; completed epic files and plans stay historical.
- Decision (2026-12-25): the held-endpoint replan adopts the final source-preview PRD v1.2, UX v1.1.1 and accepted architecture v1.1.1; reaching `t = 10` stops and holds the simulation at `t = 10` with the jelenpont and léthullámok frozen instead of resetting to `t = 0`; `INV-4`, `CAP-7` and `Done when` now state the held endpoint, Stop resets from any phase including held, the held toggle starts a new run from `t = 0` with retained AV and view, and AV changes at held recompute at unchanged `t = 10`. This supersedes the earlier endpoint-reset wording.
- Decision (2026-12-28): clarify the 2026-12-25 source-preview decision: the source-preview PRD withdrew the earlier designation of run-control REQ-07, REQ-08 and final-image retention as superseded. Holding the final state at `t = 10` is consistent with retaining the final image; the historical decision above remains recorded.
- Decision (2026-12-25): the updated brief moves the built moving source and AV, forrás-előnézet, pause and held t = 10 endpoint into Scope and adds the Vision directions váltott létezés, felbontásnövelés and színek; this replan adopts parked CAP-8–CAP-10, updates CAP-5 to the remaining UI, widens INV-5 to camera and zoom control in every phase, and updates the Vision Assumption and Boundaries. No epic, story or drop changes; completed epics and plans stay historical records.
- Decision (2026-12-25): the updated brief leaves two upstream companion citations stale: the source-preview PRD and UX companion still call moving source/AV, forrás-előnézet and pause brief Vision entries, while the 2026-12-25 brief now states them in Solution and Scope. Handoffs launch in order: John (`bmad-agent-pm`) updates the source-preview PRD, then Sally (`bmad-agent-ux-designer`) updates the source-preview UX companion; the architecture companion needs no change. This supersedes the earlier "no companion changes" wording; the replan stops until the handoffs land and the author starts a fresh REPLAN pass.
- Decision (2026-12-25): the author promotes CAP-8 váltott létezés, CAP-9 felbontásnövelés, and CAP-10 színek from parked Vision directions to active development; their product rules are open, so ordered handoffs to John (`bmad-agent-pm`) create the epic PRDs before the next REPLAN adds epics and stories. This supersedes the earlier Parked entries and the non-goal for CAP-8–CAP-10.
- Decision (2026-12-25): the fresh replan adopts CAP-8 PRD v1.3.0, CAP-9 PRD v1.3.0, CAP-10 PRD v1.2.0, UX companions (ux-alternating-existence v1.3.0, ux-resolution-increase v1.2.0, ux-colors v1.3.0, ux-source-preview v1.6.0) and architecture v1.3.0; it adds epic-colors (CAP-10), epic-resolution-increase (CAP-9) and epic-alternating-existence (CAP-8) in that build order after epic-source-preview, updates CAP-8–CAP-10, Done when, Boundaries and References, and slices the PRD story maps. The emission-impulse model and 10-color/5-pair palette supersede the earlier 16-color and integer-per-unit wording; completed epics, PRDs and plans stay historical records.
- Decision (2026-12-25): build order is epic-colors -> epic-resolution-increase -> epic-alternating-existence because CAP-8 consumes CAP-10 paired complementary colors and CAP-9 N+1 impulse geometry, and all three share emission/view code so they form one ordered lane; each of the three is refined with its final PRD requirements and its story breakdown is taken from the PRD slice map.
- Decision (2026-12-27): the author confirms that the full positive-radius emitted set contains 10N shells at t = 10 only; earlier frames contain only already-emitted positive-radius shells. This supersedes the every-time 10N wording of resolution-increase PRD REQ-46 for future migration work.
- Decision (2026-12-27): the author confirms that preview circles appear only when stopped at t = 0; the source AV/color popup remains available in all run phases, and the resolution popup operates independently of it as specified in the later popup-coexistence UX.
- Decision (2026-12-27): this initiative remains the simulation-module owner, with its seven epics preserved as the historical baseline. The three new sibling initiatives own the interaction, GUI and tools extraction; this supersedes the earlier assumption that future UI work remains here. Scientific interaction research and new screens remain deferred.
- Decision (2026-12-27): the author explicitly requests S0–S4 as separate epics, overriding the normal prohibition on phase epics; their ordered expand–contract gates retain one active writer and a working desktop.
- Model assignment: Astra 6.3 for architecture and decisive review; Terra 6.1 for medium-risk implementation and review; DeepSeek V4.1 Flash for bounded bulk implementation and tests. Sol is excluded, including fallback.
- Decision (2026-12-28): The author approved the five-module replan. P1, P2 and P4 belong to the shared verification epic; P3 is owned by Interaction. P4 waits for the P3 receipt, not closure of the Interaction initiative. D1 gates only T3; L2 gates joint acceptance, not T1 or G1.
- Decision (2026-12-29): Add 13.4 after P4 as a documentation-only split of `TESTING.md` into an Integration-owned central index and five module-owned guides under `tests/<module>/TESTING.md`. T1, G1 and L1 require both P4 and 13.4; D1 waits for the full shared-verification epic including 13.4; L2 keeps its epic and L1-evidence gates. Only Integration approves 13.4; module owners inherit their guides after merge.
- Decision (2026-12-31): Add CAP-19 and one architecture-hardening epic from the audit. Keep the existing completed migration records historical; the separate optimized-revision G3/T3, joint, native and performance proofs remain required.

### Time-loop research

The research goal is to find combinations of interaction rules and initial conditions under which a time loop (*időhurok*) forms spontaneously. The author will be able to switch each behavior on or off independently in future experiments.

- **Initial conditions:** In the author's model, two original sources (*originális források*) travel toward each other. Their relative positions, individual absolute velocities (AV) and rotations (*csavarodás*) matter.
- **Motion:** A source cannot turn on its own. Interactions determine its three-dimensional trajectory. The experiment prescribes no path or circular motion.
- **Loop formation:** When a source reaches its own event horizon, it encounters an earlier state of itself as a virtual source (*képzetes forrás*). The model treats original and virtual sources as equivalent. Each virtual source can encounter its own earlier state in turn. A time loop forms when this chain closes on itself.

### Research knowledge base (future option)

The author may later add `research/` beside `tickets/` in `program-chaos-simulation/` to support research and publication with AI assistance. The original principles have led to several interpretations. Keeping sources and corrections traceable would help readers distinguish those interpretations from the assumptions used in a particular simulation.

```text
research/
├── foundations/     # Shared principles and alternative interpretations
├── definitions/     # Terms and notation
├── mathematics/     # Derivations, assumptions and corrections
├── hypotheses/      # Claims to test
├── experiments/     # Reproducible setups and results
├── observations/    # Findings, including insights during development
├── open-questions/  # Unresolved research questions
├── literature/      # Books, articles and source references
└── publications/    # Drafts and published work
```
