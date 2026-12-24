---
epic: epic-point-emission
date: 2026-12-23
verdict: accepted-with-open-items
criteria: declared
headless: false
model: 'GPT-6.1 Terra (openai/gpt-6.1-terra)'
---

# Epic Point Emission Retrospective

## Epic summary

- All three stories are done: [fixed point](tickets/story-visible-fixed-point.md), [expanding existence](tickets/story-expanding-existence.md), and [translucent surfaces](tickets/story-visible-translucent-sphere-surfaces.md). None remain built or unfinished. The [epic](epic-point-emission.md#notes) is done with the user's approval.
- [Epic requirements and done criteria](epic-point-emission.md#requirements), [PRD](prd-epic-point-emission/prd-epic-point-emission.md), ticket entries, all three stories and plans, and the previous epic's [retrospective](../epic-space-view/epic-space-view-retrospective.md) are available. The PRD is the only companion/run document. No full session logs were found; process reconstruction is limited to the plans and `.memlog.md`.
- The current trace reports all 22 requirements covered, both declared invariants mapped, all plan references present, no dangling covers or unmapped OKRs, and no declared OKRs. The [surface plan](tickets/story-visible-translucent-sphere-surfaces-plan.md#implementation-notes) records the later trace reconciliation.
- Ordered plan ranges: [fixed point plan](tickets/story-visible-fixed-point-plan.md): `18c6eff..3c2918f` (also contains unrelated preceding epic closure); [expansion plan](tickets/story-expanding-existence-plan.md): `3c2918f..8d8f1aa`; [surface plan](tickets/story-visible-translucent-sphere-surfaces-plan.md): `8d8f1aa..6d043f3` (HEAD, inferred). No merges or unmeasurable binary revisions were reported. The actual feature commits are `3fb706c`, `8d8f1aa`, and `6d043f3`.

## Findings

- **Surface visibility — fixed in follow-up:** At `6d043f3`, the [surface plan](tickets/story-visible-translucent-sphere-surfaces-plan.md#implementation-notes) retained an outline-based cutoff. The user requested removal of artificial visibility limits. The [renderer](../../../../../../src/space-view.cpp#L95-L122) now paints a covering shell across the viewport with the same shaded brush. No camera-distance rule replaces the old cutoff. Natural attenuation still applies. Prevention: check interior pixels when a silhouette leaves the viewport.
- **Verification gap — fixed in follow-up:** The baseline expected identical images at frames 600 and 720. [Surface regression tests](../../../../../../src/space-view-test.cpp#L300-L406) now verify the crossing, shared pixels after resize, overlap, continued expansion and zoom recovery.
- **Traceability — resolved:** The original surface plan omitted references to the lighting requirements. The [plan's implementation notes](tickets/story-visible-translucent-sphere-surfaces-plan.md#implementation-notes) now reconcile REQ-19–REQ-22 without altering the frozen intent. The current trace is clean. Prevention: rerun trace after approved requirement changes.
- **Desktop validation — mostly verified; perceived latency remains unmeasured:** The user reported that the running program looked satisfactory, zoom worked, and dragging changed the lighting. The [epic closure decision](epic-point-emission.md#notes) records the inspection. A later native X11 run passed the projection, camera-input and repaint tests. These automated events do not measure perceived input-to-display latency. The original [deferred-work record](../../deferred-work.md) remains unchanged. Prevention: distinguish functional response from perceived latency in the acceptance record.
- **Architecture and size — accept:** The feature adds [emission scheduling and age calculation](../../../../../../src/emission.h), used by the [view](../../../../../../src/space-view.cpp) and [application](../../../../../../src/main.cpp); no dependency cycle was found in the changed source's include graph. The view and tests had 174 and 514 lines respectively at `6d043f3`; size alone does not establish a god class. Code changes across the original range total 626 additions and 10 deletions, including tests and build files.
- **Duplication and conventions — narrowed:** Inline inspection of the changed emission, view and test files found no substantiated cross-story duplication or convention violation. This is not a full-repository clone analysis.
- **Review scope:** `bmad-review` adversarial, edge-case and verification-gap lenses were applied inline to the staged code diff, with emphasis on cross-story rendering and timing. Independent reviewers were not delegated, so the review is narrower than parallel independent review. Other speculative paths without evidence were dropped.

## Behavior verification

At `6d043f3`, the build and offscreen tests passed at 1× and 2×, including the old image-equality check. Three revised checks failed on that renderer. After the [follow-up fix](../../plan-remove-shell-visibility-cutoff.md#implementation-notes), all 17 Qt checks passed at 1×, 1.3×, 1.5×, 2× and 4×. In 960 × 640 Qt minimal captures, pixel (8,8) returned to the background after the first rim left the view on the baseline. It retained the translucent surface after the fix. The user later inspected the running program, confirmed zoom worked, and observed lighting rotate during left-button dragging; see the [closure decision](epic-point-emission.md#notes).

On 2026-12-24 the server's native X11 display became available. The application launched on it and remained running until the test timeout. The `space-view-test` executable ran on X11 with `liveInputAndBackground`, `resizePreservesScale`, `diagonalOrbitIgnoresEventCoalescing`, `orbitThroughVerticalAndRestart`, `projectedShells`, `surfaceAcrossViewportBoundary`, and `wheelDirectionAndLimits`: all passed, with no failures or skips. The [tests](../../../../../../src/space-view-test.cpp#L73-L90) check orthographic projection and functional camera response; they do not measure human-perceived latency. No screenshot or separate visual inspection was performed during this native run.

## Previous-retro follow-through

- **Developer — interactive desktop orbit, zoom, responsiveness, projection and lighting:** partially completed. The user inspected the program, zoom and orbit, as the [closure decision](epic-point-emission.md#notes) records. Native X11 tests subsequently checked projection and functional response; perceived latency was not measured. The original item remains in [deferred work](../../deferred-work.md#L5-L7).
- **Developer — consider exact zoom ratio, light position and background color assertions:** partially covered. [Projected shells](../../../../../../src/space-view-test.cpp#L347-L365) verifies doubling after eight wheel steps. [Light and background checks](../../../../../../src/space-view-test.cpp#L408-L450) still compare against current state. The values are present in [view state](../../../../../../src/space-view.h#L13-L20). This was a proposed improvement.

## Action items

1. **Owner: product owner / developer; resolved in the working tree.** The user requested removal of the artificial cutoff. The [follow-up fix](../../plan-remove-shell-visibility-cutoff.md) covers rendering and tests.
2. **Owner: product owner / developer; resolved.** Added the missing references to the [surface plan](tickets/story-visible-translucent-sphere-surfaces-plan.md#implementation-notes); the current trace passes.
3. **Owner: developer; partially completed, remainder deferred.** The user inspected the application, zoom and orbit. Native X11 tests verified projection and functional response. Perceived latency remains unmeasured; the original [deferred-work record](../../deferred-work.md) remains unchanged.
4. **Owner: developer; proposed preventive test improvement.** Consider exact assertions for the fixed light position and background color.

## Decision records

No decision met all three ADR tests of hard-to-reverse, surprising without context, and documented trade-off. The [surface plan](tickets/story-visible-translucent-sphere-surfaces-plan.md#review-triage-log) records the user's natural-attenuation choice and rendering performance trade-off; no new ADR was approved or written.

## Acceptance verdict

**accepted-with-open-items** against declared criteria. The initial assessment at `6d043f3` was rejected for the visibility issue; the follow-up resolves that blocker. All stories are done, the trace is clean, and the user approved [epic closure](epic-point-emission.md#notes). Tests cover the fixed point, expansion, surfaces, orbit and timing modes. The user inspected the running program, zoom and orbit; native X11 tests later checked projection and functional response. Perceived latency was not measured and the original desktop check remains in [deferred work](../../deferred-work.md); exact-value test improvements remain proposed. No OKRs are declared.

## Open questions

- Is a separate measurement or subjective check of input-to-display latency needed? Functional response passed native X11 tests, but perceived latency was not measured.
