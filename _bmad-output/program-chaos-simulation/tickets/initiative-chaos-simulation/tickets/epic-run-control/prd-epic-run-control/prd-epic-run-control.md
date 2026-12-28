---
title: "The viewer runs the simulation"
template: prd-epic
label: "Epic PRD"
version: 1.2.0
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
status: final
created: "2026-12-24"
updated: "2026-12-28"
sources:
  - "../epic-run-control.md"
  - "../../../prd-epic-source-preview/prd-epic-source-preview.md"
  - "../../../initiative-chaos-simulation.md"
  - "../../../../../../brief-chaos-simulation/brief-chaos-simulation.md"
  - "../../epic-point-emission/epic-point-emission.md"
  - "../../epic-space-view/epic-space-view.md"
  - "../../../../../../../src/main.cpp"
  - "../../../../../../../src/emission.cpp"
---

# The viewer runs the simulation

## Table of Contents

- [Context](#context)
- [Journeys and flows](#journeys-and-flows)
- [Requirements](#requirements)
- [Rules, edge cases and failure modes](#rules-edge-cases-and-failure-modes)
- [Instrumentation](#instrumentation)
- [Seams](#seams)
- [Changes to the parent](#changes-to-the-parent)
- [Chunky story slice map](#chunky-story-slice-map)
- [Open questions](#open-questions)

## Context

**Historical status and later decisions (2026-12-28 alignment):** This PRD preserves the completed run-control specification as a historical record. The author’s [2026-12-25 initiative replan](../../../initiative-chaos-simulation.md#notes) adopted the later [source-preview PRD](../../../prd-epic-source-preview/prd-epic-source-preview.md#requirements), which supersedes the pause non-goal, REQ-04 and REQ-15–REQ-17 and their journey, edge-case and story descriptions: the current bar has a Play/Pause toggle and separate Stop, and a running toggle pauses rather than ignoring Play. The historical “10 seconds of simulation time” wording is superseded by `t = 10` simulation time units; by default this corresponds to 10 seconds of real time but elapsed real time may differ. The exact final frame requirement remains valid: the endpoint is held at `t = 10`, with the final image retained until Stop or a new run, including when frame dropping would skip it. The original wording and coverage below are retained for history, not as the current control contract.

The viewer starts and stops a bounded run of the point-emission simulation. This epic owns [run control (CAP-3)](../../../initiative-chaos-simulation.md#capabilities) and inherits [fixed run length (INV-4)](../../../initiative-chaos-simulation.md#invariants). The initiative identifies no target OKR.

The [epic ticket](../epic-run-control.md) excludes a full UI shell, pausing, and changing the run length. The bottom-centered control bar is the minimal run-control surface. Settings, a log viewer, a separate view-reset button, and light control belong to later work and are not displayed. The existing light remains fixed.

## Journeys and flows

- **UJ-1 — Run and replay:** The viewer opens the application and sees the point without emitted spheres; the simulation waits for Play (REQ-01, REQ-02). An always-visible bottom-centered bar contains Play and Stop, with an outline around Stop (REQ-14, REQ-15, REQ-17). The viewer presses Play, starting a run with the current view settings; Play gains the outline (REQ-03, REQ-10, REQ-16). At 10 seconds of simulation time, the run stops and the final image remains visible, including when frame dropping would skip the endpoint (REQ-06, REQ-07, REQ-08, REQ-17). Play starts another run from the initial simulation state without resetting the view (REQ-03, REQ-10).
- **UJ-2 — Stop and explore:** During or after a run, the viewer presses Stop. The simulation returns to the point without emitted spheres, retaining camera and zoom settings (REQ-05, REQ-09). The viewer can still control camera and zoom while stopped; the light remains fixed (REQ-11–REQ-13). Pressing Play during a run leaves it unchanged (REQ-04).

## Requirements

- **REQ-01 — Initial simulation state:** WHEN the application starts, the simulation shall display the point without emitted spheres.
- **REQ-02 — Wait for Play:** WHEN the application starts, the simulation shall wait for the viewer to press Play.
- **REQ-03 — Play:** WHEN the viewer presses Play while the simulation is stopped, the simulation shall start a new run from its initial state.
- **REQ-04 — Play during a run:** IF the viewer presses Play during a run, THEN the simulation shall continue the current run unchanged.
- **REQ-05 — Stop:** WHEN the viewer presses Stop, the simulation shall return to its initial simulation state.
- **REQ-06 — Fixed endpoint:** WHEN the simulation reaches 10 seconds of simulation time, the simulation shall stop advancing.
- **REQ-07 — Final image:** WHEN the simulation reaches 10 seconds of simulation time, the simulation shall display the corresponding final frame.
- **REQ-08 — Skipped final frame:** IF frame dropping would skip the final frame, THEN the simulation shall display the final frame.
- **REQ-09 — Preserve view on Stop:** WHEN the viewer presses Stop, the simulation shall preserve the camera and zoom settings.
- **REQ-10 — Preserve view on restart:** WHEN the viewer starts a new run, the simulation shall preserve the camera and zoom settings.
- **REQ-11 — Camera when stopped:** WHILE the simulation is stopped, the simulation shall allow the viewer to control the camera.
- **REQ-12 — Zoom when stopped:** WHILE the simulation is stopped, the simulation shall allow the viewer to control zoom.
- **REQ-13 — Fixed light:** The simulation shall retain the existing fixed light during a run, after automatic completion, and after Stop or restart.
- **REQ-14 — Control bar:** The simulation shall display an always-visible control bar at the bottom center of the view.
- **REQ-15 — Control buttons:** The control bar shall contain only Play and Stop buttons.
- **REQ-16 — Running indicator:** WHILE the simulation runs, the control bar shall display an outline around Play.
- **REQ-17 — Stopped indicator:** WHILE the simulation is stopped, the control bar shall display an outline around Stop.

The outline and bar follow the supplied [VLC-style visual reference](../toolbar-example.jpg): a simple white outline around the active state, not a filled selection background.

## Rules, edge cases and failure modes

| Case | Expected behavior |
| --- | --- |
| Play during a run | Continue the current run unchanged. |
| Stop during or after a run | Return to the initial simulation state without changing the viewer's camera or zoom; the light remains fixed. |
| Automatic completion | Keep the 10-second simulation state visible; view controls remain usable. |
| Frame dropping skips the endpoint | Display the exact final frame. |
| Slowdown mode | The run may exceed 10 seconds of wall-clock time. |

## Instrumentation

No target OKRs or production telemetry are specified. Verify the endpoint, frame-drop edge, slowdown behavior, controls, and view preservation with repeatable tests and a visual check.

## Seams

| Other capability | Contract | Ownership and availability |
| --- | --- | --- |
| [Point emission](../../epic-point-emission/epic-point-emission.md#requirements) | Run control starts and stops the existing emission; both existing frame-handling modes remain supported. Play replaces automatic emission on startup. | Point emission owns appearance and propagation; run control owns run state. An unavailable emission capability blocks this epic's end-to-end verification. |
| [Space view](../../epic-space-view/epic-space-view.md) | Camera and zoom controls remain available without being reset by run controls. The existing light stays fixed; light control is deferred. | Space view owns the existing view controls and fixed light; unavailable controls cannot be verified by this epic. |

## Changes to the parent

The author approved clarifying [fixed run length (INV-4)](../../../initiative-chaos-simulation.md#invariants) as 10 seconds of simulation time. The initiative ticket was updated. The completed point-emission ticket retains its original requirement and notes that this epic supersedes automatic startup emission.

The author deferred light control; this epic and the [run-control epic ticket](../epic-run-control.md) retain the existing fixed light. The initiative was updated: [viewer control invariant (INV-5)](../../../initiative-chaos-simulation.md#invariants) covers camera and zoom, and its boundaries exclude viewer light control from the current foundation.

## Chunky story slice map

**Proposed story — The viewer runs the simulation:** Deliver both journeys end to end: the always-visible Play/Stop bar, bounded run and exact final frame, restart and reset behavior, and preservation of view controls. The final split remains Sofia's ticket-refinement decision.

### 100% REQ Coverage Matrix

| Requirements and invariant | Owning story |
| --- | --- |
| REQ-01–REQ-17 | The viewer runs the simulation |
| INV-4 — Fixed run length | The viewer runs the simulation |

## Open questions

A separate reset control for view settings is deferred to later work; the author will decide its scope when that work is taken up.
