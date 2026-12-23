---
epic: epic-space-view
date: 2026-12-23
verdict: accepted-with-open-items
criteria: declared
headless: false
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Space view retrospective

## Epic summary

- The sole story, [The viewer explores the lit space](tickets/story-the-viewer-explores-the-lit-space.md), is done. No tickets remain unfinished or at built.
- Its [plan](tickets/story-the-viewer-explores-the-lit-space-plan.md) names baseline `ecacfd2c1fcfdcd26c1a7e0fad16b6bce42f35a5`. The inferred range ends at `f61eda4928c3db227157e0ee61fb445c63662fc6`, before later point-emission work.
- `tickets.py trace epic-space-view` reports all four declared requirements covered, both declared invariants mapped, no missing plan links, and no declared OKRs.
- The epic, ticket, plan, entry and commit diff are available. No companion runs or prior epic retrospective exist. Session logs have not been located; process-lesson analysis is therefore limited.

## Findings

- **Spec reconciliation — defer:** The approved [plan](tickets/story-the-viewer-explores-the-lit-space-plan.md#intent) substitutes programmatic checks for visible inspection of the initially empty scene. [Later evidence](../epic-point-emission/tickets/story-visible-fixed-point-plan.md#review-triage-log) records partial image inspection, but desktop confirmation of live response and visible scale remains deferred and is tracked in the initiative's [deferred work](../../deferred-work.md). The prevention lesson is to preserve the check in an explicit downstream acceptance contract.
- **Architecture:** `f61eda4` introduced a Qt Widgets view, app and offscreen test target; it drew only the background. The subsequent fixed point belongs to story 2.1, not the epic's original diff. Source: `f61eda4:src/space-view.cpp`, `f61eda4:CMakeLists.txt`.
- **Scope — accept:** Light control is explicitly parked by the [epic](epic-space-view.md#boundaries); the fixed light is in scope. Free flight is explicitly out of scope despite the implementation commit's subject.
- **Edge-case lens:** No findings reported for the original code diff.
- **Adversarial lens — defer:** The original frame stored a light position but `f61eda4:src/space-view.cpp` painted only the background, so the original fixed-light state checks could not prove visible lighting. This is the same deferred visual check recorded above. The later [point plan](../epic-point-emission/tickets/story-visible-fixed-point-plan.md#review-triage-log) records partial image evidence.
- **Verification-gap lens — accept as a proposed test improvement:** The [story notes](tickets/story-the-viewer-explores-the-lit-space.md#notes) record eight wheel steps per doubling, light at `(4, 6, 8)`, and background `#03050c`. [Current tests](../../../../../../src/space-view-test.cpp) check wheel direction, light stability and a dark blue background but do not assert these exact values. Their implementations are visible in [space-view.cpp](../../../../../../src/space-view.cpp) and [space-view.h](../../../../../../src/space-view.h). A change to a precise value could go unnoticed. The proposed action below is not a recorded defect in current behavior.
- **Aggregate scope:** Architecture and requirement reconciliation were examined against the epic diff and current files. Duplication and pattern divergence are limited to one story; no cross-story pattern can be inferred. The original source change added 80 lines to `src/space-view.cpp`, 39 to its header and 195 to the test, with no merge commits; no god-class finding follows from that volume.

## Behavior verification

The current application built successfully with `cmake --build build/space-view --parallel 3`. The current Qt offscreen test suite passed after the build: 8 QtTest checks, zero failures or skips. This includes later story 2.1 changes and is not an isolated replay of the epic commit. The current application launched with `-platform offscreen` and stayed running until a two-second timeout. No desktop display was available: interactive visual behavior was not exercised end to end.

## Previous-retro follow-through

This is the first epic; there is no previous epic retrospective to follow through on.

## Action items

1. **Owner: developer, existing deferred work.** Perform the interactive desktop check of orbit, zoom, responsiveness, projection and lighting when story 2.2 provides a visible shell. Tracked in [deferred work](../../deferred-work.md); not performed by this retrospective.
2. **Owner: developer, proposed test improvement.** Consider assertions for the agreed zoom ratio, light position and background color in [space-view-test.cpp](../../../../../../src/space-view-test.cpp). This is a proposed preventive improvement, not applied or scheduled here.

## Decision records

No decision met all three ADR tests: hard to reverse, surprising without context, and a documented real trade-off. The approved empty scene and deferred visual check are already recorded in the [story plan](tickets/story-the-viewer-explores-the-lit-space-plan.md#intent). No ADR was written.

## Acceptance verdict

**accepted-with-open-items**, against declared criteria. The single story is done; the trace covers the declared requirements and invariants; the approved plan substitutes programmatic checks while the empty scene prevents visual inspection. Build and offscreen checks pass on the current code, and later image inspection gives partial lighting evidence. The user accepted story 1.1 with the visual check deferred. Desktop confirmation remains open and tracked; this verdict is conditional on that explicit deferral and is not a claim that the desktop check passed. The test-specificity improvement is proposed, not scheduled.

## Open questions

- Will the deferred desktop check pass once the shell exists? No desktop display or shell was available for this retrospective.
