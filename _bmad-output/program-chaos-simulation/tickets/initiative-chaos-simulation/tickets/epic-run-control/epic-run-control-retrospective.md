---
epic: epic-run-control
date: 2026-12-24
verdict: accepted-with-open-items
criteria: declared
headless: false
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Run Control Retrospective

## Epic summary

- The [epic](epic-run-control.md) contains one [story](tickets/story-the-viewer-runs-the-simulation.md), with a [plan](tickets/story-the-viewer-runs-the-simulation-plan.md). At the initial assessment, the story was `built` and in `review`; following the user's approval, the story and epic were marked done. No ticket remains unfinished.
- The epic declares 17 requirements, two invariants, and no OKRs. `tickets.py trace` reports all requirements covered, both invariants mapped, the plan and context present, and no dangling references or unmapped OKRs. Traceability alone does not establish correct behavior.
- The plan's baseline is `a8ae09eb177352475edb99659515d62cdbee477a`. The inferred committed range `a8ae09eb177352475edb99659515d62cdbee477a..944c263451ec5468b7cf9398137b2c63e1e92913` contains only an unrelated launcher change. The feature and its plan are uncommitted. The review therefore covers the current tracked working-tree changes and the untracked `src/run-controls.cpp` and `src/run-controls.h`; this is not a permanent commit range and must be reconciled after committing.
- Evidence available: epic, story, plan, [PRD](prd-epic-run-control/prd-epic-run-control.md), [prior retrospective](../epic-point-emission/epic-point-emission-retrospective.md), source, tests, and current working-tree diff. The PRD is the only run document. Full build-session logs were not established; process reconstruction is limited to the recorded plan and retrospective. No independent session-log analysis was performed.

## Findings

### Aggregate views

- **Architecture — accept as-is:** [RunControls](../../../../../../src/run-controls.cpp#L50-L73) connects the existing view and emission clock; [main](../../../../../../src/main.cpp#L10-L17) owns their lifetimes. The clock remains the running-state source. A source-level inspection of changed modules found no new include cycle. This is not a whole-repository architecture audit.
- **Size and duplication — accept as-is:** [space-view-test.cpp](../../../../../../src/space-view-test.cpp) is 825 lines; `git diff --numstat HEAD` shows 274 additions and 4 deletions in the test file. The view and clock are 179 and 118 lines respectively. Size alone does not establish a god class. Duplication and convention checks were limited to the changed modules, not a repository-wide clone scan.
- **Spec reconciliation — accept with verification gaps below:** The [clock](../../../../../../src/emission.cpp#L43-L109), [controls](../../../../../../src/run-controls.cpp#L50-L93), and [integration tests](../../../../../../src/space-view-test.cpp#L313-L504) support the declared behavior. Trace reports no uncovered requirement. The exact drop-mode overshoot and Stop-after-completion paths lack dedicated integration tests.

### Review lenses

- **Verification gap — defer:** The [schedule test](../../../../../../src/space-view-test.cpp#L169-L193) clamps a drop-mode overshoot to frame 600, and the [widget test](../../../../../../src/space-view-test.cpp#L447-L466) observes the final frame. It does not force an event-loop delay across the endpoint in the integrated clock/view path. Add that integration regression test. Prevention: test boundary conditions across the actual component seam as well as in the schedule.
- **Verification gap — defer:** The [widget test](../../../../../../src/space-view-test.cpp#L411-L419) exercises Stop during a run, and [later](../../../../../../src/space-view-test.cpp#L473-L503) replays after completion before pressing Stop. The [PRD](prd-epic-run-control/prd-epic-run-control.md#journeys-and-flows) also requires Stop directly after completion. Add that test in both modes with camera and zoom preservation. Prevention: make each distinct state transition explicit in the test matrix.
- **Accessibility — defer for product decision:** The [buttons](../../../../../../src/run-controls.cpp#L18-L22) use `Qt::NoFocus`, so keyboard navigation cannot reach them. Their running state is painted rather than exposed as a checkable state ([painting](../../../../../../src/run-controls.cpp#L24-L41), [state update](../../../../../../src/run-controls.cpp#L89-L93)). Keyboard and screen-reader access were not specified acceptance criteria; this is a real limitation, not a claim that the current epic violated them. Prevention: state accessibility requirements during refinement.
- **Review scope:** Independent adversarial, edge-case and verification-gap lenses examined the working-tree code diff, including the untracked control files. Findings were checked against current sources and consolidated. A hypothetical synchronous signal subscriber changing the run during completion was not retained as a current defect: the only application subscriber updates the indicator.

## Behavior verification

- `./src/compile.sh` and `cmake --build build/space-view --parallel 3` succeeded. After rebuilding, `ctest --test-dir build/space-view --output-on-failure` passed at normal scale and with `QT_SCALE_FACTOR=2`.
- The [widget integration test](../../../../../../src/space-view-test.cpp#L313-L504) exercised both modes, real Qt clicks and paints, startup, running, early Stop, completion, replay, view changes and fixed light. Slowdown injects paint delays and checks consecutive frames. The test-generated images were visually inspected for startup, running, completion, replay and early Stop; their bar placement and state outlines matched the recorded states.
- `QT_QPA_PLATFORM=offscreen timeout 3s ./src/run.sh` launched the actual application and remained running until timeout. A subsequent native X11 launch succeeded on `DISPLAY=:0` after clearing the inherited `SSH_CONNECTION`; the application was also launched for the viewer to inspect.
- A concurrent native X11 run of `runControls` and `controlsAtMinimumSize` initially failed `runControls` at [widgetAt](../../../../../../src/space-view-test.cpp#L357): it returned null instead of the Play button while the standalone application was open. After the application closed, the same native tests passed: 4 passed, 0 failed. This supports, but does not prove, interference from overlapping windows. No subjective responsiveness measurement is claimed.
- The user inspected the launched application and reported that it looked good. The user did not separately report results for every control transition or a latency measurement.
- The user confirmed that the native display is available for the agent to use. Running the complete `space-view-test -platform xcb` suite on `DISPLAY=:0`, without a competing application window, passed all 19 checks. This functional test does not measure input-to-display latency.

## Previous-retro follow-through

- **Product owner / developer — remove artificial visibility cutoff:** landed in commit `6017448` and the [renderer](../../../../../../src/space-view.cpp); the earlier retrospective records the follow-up.
- **Product owner / developer — add missing surface-plan references:** the [surface plan](../epic-point-emission/tickets/story-visible-translucent-sphere-surfaces-plan.md#implementation-notes) records the reconciliation; the earlier retrospective reports a clean trace.
- **Developer — desktop orbit, zoom, responsiveness, projection and lighting:** prior user inspection and native X11 functional tests are recorded in the [previous retrospective](../epic-point-emission/epic-point-emission-retrospective.md#behavior-verification). Perceived latency remains unmeasured; the original [deferred record](../../deferred-work.md) remains open. This run did not repeat the native interactive check.
- **Developer — exact light and background assertions:** no evidence found that the proposed exact-value assertions landed. The [tests](../../../../../../src/space-view-test.cpp#L691-L715) compare against the initial state, while [defaults](../../../../../../src/space-view.h#L17-L20) contain the values.

## Action items

All items are proposed or deferred; no remediation or ticket changes were made in this retrospective.

1. **Developer — deferred:** Add an integrated drop-mode overshoot test that observes the rendered final frame.
2. **Developer — deferred:** Test Stop directly after automatic completion in both modes, including view preservation.
3. **Product owner / developer — deferred:** Decide the scope of keyboard access and accessible state, then implement and test the agreed behavior.
4. **Developer — deferred:** Native widget journeys and the full native suite passed after the standalone application closed. The user reported the application looked good; perceived input-to-display latency was not measured. For unattended runs, use the agent-accessible native display and run application and GUI tests sequentially. The earlier deferred-work record remains unchanged.
5. **Developer — proposed preventive improvement:** Consider exact fixed-light and background assertions, as proposed in the previous retrospective.
6. **Developer — process:** After the user commits the feature, reconcile this retrospective's working-tree evidence with the permanent commit range.

## Decision records

The [plan](tickets/story-the-viewer-runs-the-simulation-plan.md#design-notes) records using the clock as the state source. No documented plan decision met all three ADR tests: hard to reverse, surprising without context, and supported by a documented trade-off. No ADR was proposed or written.

## Acceptance verdict

**accepted-with-open-items**, against declared criteria, based on the current working tree. The story is done, the trace is clean, and the offscreen and native widget journeys plus visual inspection of generated captures support the requirements and both invariants. The user reported that the native application looked good and approved the retrospective after closure. No OKRs are declared. The two boundary-test gaps, accessibility limitation, and unconfirmed individual user-operated native control transitions remain explicitly deferred above. The user approved closing the epic with these open items; the [epic notes](epic-run-control.md#notes) record the closure.

