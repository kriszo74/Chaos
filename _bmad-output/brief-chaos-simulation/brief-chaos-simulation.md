---
title: "Chaos Simulation"
template: brief
label: "Product Brief"
version: 1.4.0
model: "DeepSeek V4.1 Flash 1214 Free (opencode/deepseek-v4.1-flash-free)"
status: final
created: "2026-12-23"
updated: "2026-12-24"
---

# Chaos Simulation

## Executive summary

Chaos is a real-time, interactive 3D simulation of a szimulációs tér (simulation space) in which points emit their existence, drawn as expanding léthullámok (existence waves): the geometry from which a light source is visible, where distance becomes delay, the way a light source in deep space is seen only when its light arrives. What the program is today is deliberately small - one point, the jelenpont (current point, also called the forrás), a freely flying camera, an orthographic view without shadows, a light source, and a 10 second run that the user starts. It is built as a foundation, not a one-off: the system is meant to grow very complex, with beautiful animations, several points, and a rich UI around an interaction engine.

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
- **One jelenpont.** The simulation begins with a single emitting point, the jelenpont (forrás).
- **Run, then stop.** The simulation can be started; it runs for a fixed 10 seconds and then stops.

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

What the program is:

- One point, the jelenpont (forrás), in the szimulációs tér.
- Its existence shown as expanding léthullámok.
- A real-time 3D view: the camera flies freely through the szimulációs tér, orthographic projection, no shadows, a light source.
- A 10 second run that the user starts, and then it stops.

## Vision

Where Chaos can grow:

- Pulsation and rotation of the jelenpont.
- **Moving source and AV.** The jelenpont starts at the origin and moves along the positive x axis of the szimulációs tér; its speed is AV (absolut velocity), a dimensionless ratio relative to the expansion of a léthullám, which is taken as 1. At AV = 0 the jelenpont stays at the center and the system is symmetric; at 0.5 the léthullámok become denser in the direction of motion and the múlttérsűrűség (past-space density) grows; at 1 the jelenpont moves together with the eseményhorizont (event horizon); above 1 a conical form develops. Negative AV does not exist. The default is 0 (subject to change), and AV is not persisted yet; presets come later.
- **Forrás-előnézet (source preview).** The forrás is clickable both while stopped and while running. Clicking opens a popup near it that stays where it was opened (it does not follow the jelenpont) and remains open until closed or until the simulation starts. The popup contains an AV slider from 0 to 5 in 0.05 steps, applied immediately on drag, and beside it a number field that accepts values above 5 and applies on Enter. The set AV is shown at t = 0 (before the run and after Stop) on the point as 3–5 small circles previewing the form that will develop; the preview is not shown during a run or after later adjustments. Changing AV is a recalculation, not a restart: the state is recomputed with the new AV at the unchanged t and shown immediately, both while running and while paused; t is not reset.
- **Pillanatállj (pause).** The running simulation's time t freezes: the forrás and the léthullámok stop, while the camera stays movable. The Play button is a Play/Pause toggle whose icon switches to pause while running; pressing it again continues from the frozen t, and Stop stays a separate button. Stop and the end of the 10-second run return the jelenpont to the origin, make the léthullámok disappear, and keep the set AV.
- Interactions, and an interaction engine that becomes the center of the research.
- A fairly complex UI: start, pause and stop, a log viewer, a settings tab (interaction parameters, colors, time speed), a control panel that adds a point and sets its AV, direction, rotation and color, and other rendering settings.
- Several points, and adding new ones.
