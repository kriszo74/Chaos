---
title: "Chaos Simulation"
template: brief
label: "Product Brief"
version: 1.4.0
status: final
created: "2026-12-23"
updated: "2026-12-25"
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Chaos Simulation

## Executive summary

Chaos is a real-time, interactive 3D simulation of a szimulációs tér (simulation space) in which points emit their existence, drawn as expanding léthullámok (existence waves): the geometry from which a light source is visible, where distance becomes delay, the way a light source in deep space is seen only when its light arrives. What the program is today is deliberately small - one point, the jelenpont (current point, also called the forrás), which moves at AV and emits expanding léthullámok; a freely flying camera with an orthographic view without shadows and a fixed light source; a source-preview popup for setting AV; pause; and a run of 10 simulation time units that stops and holds at the endpoint. The next development round, planned and sliced into stories, adds színek (colors), felbontásnövelés (resolution increase) and váltott létezés (alternating existence). It is built as a foundation, not a one-off: the system is meant to grow very complex, with beautiful animations, several points, and a rich UI around an interaction engine.

It is a rebuild. An earlier version exceeded the author's expectations and moved very fast at first, but programming the interactions stalled for two and a half months under BMad 6: the definition of the interactions grew too large and was never split into epics and stories, and because the author did not handle git, the history was lost among thousands of files. The new foundations exist to carry the interactions and a history the author controls.

Chaos is for a small circle of 5-10 people, while presentations made with it can reach thousands - including the audiences of a YouTube channel with around 10,000 weekly views. Similar programs exist, but none has an interaction engine this advanced, and the interaction system is itself a subject of research: 20+ decisions are possible and it is not known which one is real, so success is an advancing engine rather than a finished one.

## Problem

An earlier version of this simulation already exists, and it reached a dead end.

- **The build stalled.** Programming the interactions got stuck. An AI-driven effort worked on it under BMad 6 for two and a half months without progress.
- **The work was shaped wrong.** The definition of the interactions grew too large and was never split into epics and stories, so a single oversized task could not be finished.
- **The history was lost.** The author did not handle git. After a while there was no way to tell what had changed or what anything was for, only that thousands of files had appeared.

The rebuild exists to escape both dead ends: a foundation that can carry the interactions, and a history the author controls.

This is not a failure of the idea. What was built exceeded the author's expectations, and development moved very fast at the start. The dead end is in the interaction work and the process around it, not in the simulation itself.

## Solution

Chaos is a real-time, interactive 3D simulation of a szimulációs tér in which points emit their existence.

- **Real-time and interactive.** The simulation runs live and the viewer controls it, with a camera, zoom, and a light source. The camera flies freely through the szimulációs tér.
- **Orthographic view, no shadows.** The camera uses an orthographic projection and shadows are off. Otherwise the léthullámok read as eggs instead of spheres.
- **The léthullámok.** Each point continuously emits its existence as expanding léthullámok. Each new léthullám starts from the jelenpont's current position and stays centered there; it does not follow the point. Distance and time are the same thing: an observer farther from a light source sees it later, the way a light source in deep space is seen only when its light arrives.
- **Growth.** It starts with a single point, and the system becomes very complex over time, with beautiful animations.
- **One jelenpont.** The simulation begins with a single emitting point, the jelenpont (forrás), which starts at the origin and moves along the positive x axis at AV.
- **Forrás-előnézet and pause.** The forrás is clickable and opens a popup that sets AV with a slider and a number field, previews the form at t = 0, and recalculates the state at the unchanged time while running, paused or held; a Play/Pause toggle and Stop control the run.
- **Run, hold, then stop.** The viewer starts a run; it advances for a fixed 10 simulation time units, stops and holds at t = 10 until Stop resets to t = 0 or a new run starts, and the viewer can pause it in between.

## What makes it different

Similar programs exist, but none has an interaction engine as advanced as this one will. The interaction system is itself a subject of research, so Chaos is a research tool as much as a visualization.

In practice, the alternative is not another program but static figures: lectures still show diagrams that are often decades old. Chaos is more beautiful and more colorful, more accurate, and interactive.

## Who it serves

- **Primary: a small circle, 5-10 people.** The direct users of Chaos: the author and a handful of others who work with the interaction system.
- **Secondary: presentation audiences, thousands of people.** Work made with Chaos is presented live, and anyone at those lectures can speak and present. A YouTube channel (not the author's) that records them has around 10,000 weekly views, so the visualizations can reach far beyond the people who run them.

## Success criteria

- **A round of work completes.** The AI reports that the work is finished, and the next round can start.
- **The interaction engine advances.** There is no final done: the engine is itself a research subject. In the interactions, 20+ decisions are possible, and which one is real is not known.

## Scope

What the program is today:

- One point, the jelenpont (forrás), in the szimulációs tér: it starts at the origin and moves along the positive x axis at AV (absolut velocity), the ratio of its speed to the léthullám expansion rate (default 0). At AV = 0 the form is symmetric; at 0.5 the léthullámok become denser in the direction of motion and the múlttérsűrűség grows; at 1 the jelenpont moves with the eseményhorizont; above 1 a conical form develops.
- Its existence shown as expanding léthullámok; each new léthullám starts from the jelenpont's current position and stays centered there.
- A real-time 3D view: the camera flies freely through the szimulációs tér, orthographic projection, no shadows, a light source; camera and zoom stay controllable while stopped, running, paused or held.
- A 10-simulation-time-unit run that the viewer starts and can pause. Reaching t = 10 stops and holds the jelenpont and léthullámok at t = 10 until Stop resets to t = 0 or a new run starts.
- Forrás-előnézet: the forrás is clickable and opens a popup with an AV slider (0 to 5 in 0.05 steps) and a number field; at t = 0 the point shows 3–5 preview circles of the form that develops, and AV changes recalculate the state at the unchanged t while stopped, running, paused or held.
- The first UI pieces built as part of the foundation: the Play/Pause and Stop control bar and the source-preview popup.

In active development (planned and sliced into stories):

- **Színek (colors).** The viewer chooses one color for the jelenpont and its léthullámok from a fixed built-in palette of 10 colors in five reciprocal complementary pairs (default chosen Turquoise, paired complementary Coral). The control sits in the source-preview popup; the paired color follows automatically, marks the complementary phases and spheres, and the t = 0 preview circles use the chosen color. Colors are session-only and independent of resolution and configuration.
- **Felbontásnövelés (resolution increase).** The global resolution level (offered 2, 5 and 10; default 2; baseline fallback 1) sets how many shells are emitted per simulation time unit: at level N each 1-unit kiáradási impulzus (emission impulse) is represented by N+1 spheres at a + j/N, and the full emitted set holds 10N positive-radius spheres at t = 10. The level is read from `src/config.toml` at startup and changed immediately from a right-click popup in the space view while stopped, running, paused or held, without changing t, phase, AV or colors.
- **Váltott létezés (alternating existence).** The jelenpont's emission alternates every 1 simulation time unit between a visible phase and an imperceptible phase emitted into a simulation space we cannot perceive, so the visible form shows gaps. The optional complementary display (komplementer megnyílvánulás, also called komplementer létezés) renders the other side too, distinguished only by the paired complementary color; alternating existence, phase durations and complementary display are startup `src/config.toml` settings, with complementary display off by default. AV, pause, the held t = 10 endpoint, resolution changes and colors compose with it.

Outside this scope: persisting AV and presets, several points, rotation, viewer light control, changing the t = 10 endpoint, the interaction engine, and the remaining UI (log viewer, settings tab, control panel). Also outside the current work: custom palette colors, palette editing or color persistence, runtime alternating-existence or complementary-display controls, per-source resolution, and automatic or adaptive quality reduction.

## Vision

Where Chaos can grow:

- Rotation of the jelenpont.
- Interactions, and an interaction engine that becomes the center of the research.
- **UI built incrementally with the foundation.** The UI continues in the chaos-simulation initiative rather than as a separate future initiative; the remaining pieces are a log viewer, a settings tab (interaction parameters, colors, time speed) and a control panel that adds a point and sets its AV, direction, rotation and color.
- Several points, and adding new ones.
