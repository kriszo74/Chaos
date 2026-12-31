---
tracker_id: ""
type: program
title: "Chaos Simulation"
parent: ""
covers: []
okrs: []
sources: ["_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md", "_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: []
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
updated: "2026-12-31"
---

# Chaos Simulation

## Description

The Chaos rebuild as one portfolio: the simulation itself and every module that grows around it - the interaction engine, the views that keep a million points readable, and the UI that steers them. One program lets a module gain its own outcome and discovery cycle without leaving the project's history. It derives from the brief at `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`.

## Outcome

The author runs the whole Chaos project from one tree, and each module advances on its own without the others stalling.

The long-term development goal is to run up to four independent workstreams overnight on `ai-laptop` when dependencies permit. Progress is visible in stories that finish without human intervention and pass their required tests and reviews. Story complexity varies, so the program sets no nightly quota or fixed time limit per story. The current migration keeps its existing dependencies and acceptance criteria.

## Capabilities

| ID | Capability / Workstream | Owning Children | OKRs Moved |
| --- | --- | --- | --- |
| INIT-01 | Simulation module: preserve the historical foundation and extract its Qt-free rules and snapshot | initiative-chaos-simulation | - |
| INIT-02 | Interaction module: input, camera, scheduling orchestration and session façade | initiative-interaction-engine | - |
| INIT-03 | Tools module: headless scenarios, parameter catalogue and preset revisions | initiative-tools | - |
| INIT-04 | GUI module: existing desktop through the interaction façade | initiative-gui | - |
| INIT-05 | Source Interaction module: independent scientific-calculation boundary, consumed only by Simulation | initiative-source-interaction | - |

## Done when

- `tickets.py status` on the program reports every child's state, and no work sits outside the tree.
- Each started module names its outcome and keeps its decision record.
- Every ticket in the tree names its source.
- After L2 no-interaction parity and M1 GUI relocation, run G3 and T3 local gates on the same revision. The GUI and tools owners jointly compare the real desktop session against the CLI report at frames 60 and 61, after each paused AV/N edit and at Held/600, including phase, parameters, source, ordered shells and roles with the migration plan's tolerances. Record the shared evidence before closing the program's migration; local epic closure does not wait on the other epic.
- After that comparison, complete the [test optimization story](tickets/initiative-gui/tickets/epic-test-optimization/tickets/story-optimize-cross-module-test-coverage-and-execution.md). Verify the physical split of the desktop suite, coverage of every baseline behavior and measured runtime changes. Repeat G3, T3 and the joint comparison on the same optimized revision before closing the migration.

## Boundaries

- Non-goal: deciding a child's requirements before its own discovery or PRD.
- Non-goal: scientific interaction laws, new UI screens and Step behavior; these remain separate discovery.
- The permitted module dependencies, shared prerequisites and local closure gates follow the [five-module architecture](arch-spine-chaos-modules/arch-spine-chaos-modules.md#design-paradigm-and-boundaries) and [migration plan](migration-plan-chaos-modules/migration-plan-chaos-modules.md#initiative-order).

## References

- brief - `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`
- architecture - `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`
- migration - `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`

## Notes

- Decision (2026-12-23): the program wraps the project even with a single child; the author's call, since it is only a folder.
- Direction: the interaction engine, the dense-scene views, a separate UI initiative, and later VR headset rendering each become a child initiative when taken up.
- Decision (2026-12-25): the updated brief keeps the UI in initiative-chaos-simulation rather than a separate future initiative; its remaining pieces (log viewer, settings tab, control panel) and the new Vision directions váltott létezés, felbontásnövelés and színek belong to that initiative. This supersedes the "separate UI initiative" part of the direction above.
- Decision (2026-12-27): `initiative-chaos-simulation` remains open as simulation-module owner; its seven epics remain historical. Three sibling initiatives take over interaction, tools and GUI extraction. This supersedes the earlier UI ownership decision for future work; new screens remain deferred.
- Decision (2026-12-27): S4 gates interaction and tools independently; I2 gates GUI, not tools. The initiative `after` edges are conservative board markers: `tickets.py` waits for the entire provider initiative to be `done`, not its named epic, while child `next` can ignore the parent gate. Explicit local Unknown gates prevent premature starts. After S4 is verified, record its evidence and date, remove the simulation `after` edges from interaction/tools in both this breakdown and child frontmatter, and clear their S4 Unknown gates. After I2 is verified, do the same for GUI's I2 gate. Check program status and the named epic evidence before starting; never close an initiative prematurely to satisfy the board.
- The program's final migration acceptance requires the G3/T3 joint comparison on the same revision after both local gates pass; the GUI and tools local epics can close independently and do not gate each other's start.
- Decision (2026-12-27): The author approved one primary test owner per behavior across the 13 migration stories and one final optimization story. GUI maintains the legacy suite and coordinates the split. Record the date, revision and first passing joint result before clearing that story's entry and file gates.
- Decision (2026-12-28): The owner [accepted S4 closure](tickets/initiative-chaos-simulation/tickets/epic-s4-simulation/epic-s4-simulation.md#notes) after the [retrospective](tickets/initiative-chaos-simulation/tickets/epic-s4-simulation/epic-s4-simulation-retrospective.md#verdict) (`accepted-with-open-items`; DW-6 subsequently resolved). [Story 12.1 verification](tickets/initiative-chaos-simulation/tickets/epic-s4-simulation/tickets/story-run-deterministic-state-and-retain-snapshots-result.md#verification-performed) at `f4e6871` confirmed the simulation API and independent fixtures: Qt-free 6/6, desktop 8/8 and focused desktop 7/7 passed. Removed both simulation `after` edges and cleared the I1 and T1 Unknown gates. Interaction and tools can start independently. `initiative-chaos-simulation` remains `in-progress` as simulation-module owner.
- Decision (2026-12-28): The owner [accepted I2 closure](tickets/initiative-interaction-engine/tickets/epic-i2-session/epic-i2-session.md#notes) at `60a32ae` on `main`. [Story 2.1 verification](tickets/initiative-interaction-engine/tickets/epic-i2-session/tickets/story-drive-a-coherent-session-with-virtual-time-result.md#verification) at `19ffa4c` recorded 9/9 Qt-free and 11/11 desktop suites passing. All nine Qt-free suites passed again on `main`, including camera, input and session. The tested session and camera values satisfy the G1 prerequisite. Cleared the GUI initiative dependency and the G1 story and entry blockers. G1 still requires a recovery rehearsal and human verification of the native desktop.
- Decision (2026-12-28): The author approved the five-module migration replan. P1–P4 gate T1 and G1; D1 gates T3; L1–L2 and M1 precede the same-revision joint proof. G3 and T3 retain independent local closures. The P4 gate supersedes the earlier G1 and T1 start clearances without reinstating the accepted S4 or I2 prerequisites.
- Decision (2026-12-29): Adopt the migration plan's P4 status clarification: S4 and I2 remain accepted, but T1 and G1 stay blocked until the program owner records the P4 date, integrated revision, provider result and passing checks, then clears both the entry and story gates. This is a clarification of the 2026-12-28 decision, not a new prerequisite or permission to start P1.
- Decision (2026-12-29): Add story 13.4, Split test documentation by owner, after P4 as a documentation-only shared prerequisite. T1, G1 and L1 start only after both P4 and 13.4 are accepted and recorded; D1 waits for the full epic 13 including 13.4 because it records its test guidance in the final Simulation guide; L2 keeps its epic-13 and L1-evidence gates. Only Integration approves 13.4, and module owners inherit their guides after merge.
- Decision (2026-12-29): The program owner accepted the P3 façade isolation and reader proof at main revision `8725118` (story 3.1 commit `fdbb4db`, [result receipt](tickets/initiative-interaction-engine/tickets/epic-session-facade-isolation/tickets/story-publish-the-isolated-session-facade-result.md) and [accepted retrospective](tickets/initiative-interaction-engine/tickets/epic-session-facade-isolation/epic-session-facade-isolation-retrospective.md#verdict); final follow-up candidate `8f5b9dc` passed 113/113 guard fixtures and local/integration verification, with 10/10 Qt-free suites and 12/12 desktop suites recorded in the final verification). Cleared the 13.3 entry and story P3 Unknown gates; P4 starts.
- Decision (2026-12-29): The program owner accepted the P4 integrated proof (story 13.3 commit `ef820a9`, [result receipt](tickets/initiative-chaos-simulation/tickets/epic-shared-migration-verification/tickets/story-prove-integrated-migration-prerequisites-result.md), recorded clean candidate `3a93230199ca7e90383969f7cef8b1b361f6b0c7`: 125/125 guard fixtures, 10/10 Qt-free suites, 12/12 desktop suites, production-only build, focused selectors and integration checks) and the 13.4 test-documentation split (story commit `bb4c725`, [result receipt](tickets/initiative-chaos-simulation/tickets/epic-shared-migration-verification/tickets/story-split-test-documentation-by-owner-result.md): 126/126 pre-split units, both inbound anchors, 125/125 guard fixtures and documentation-only paths). Cleared the combined P4+13.4 Unknown gates in the T1, G1 and L1 entries and stories, marked epic 13 done and unblocked T1, G1, L1 and D1; L2 remains gated by L1 boundary evidence.
- Decision (2026-12-31): The [L1 handoff receipt and operator confirmation](tickets/initiative-source-interaction/tickets/epic-source-interaction-boundary/tickets/story-establish-an-independent-model-boundary-result.md#operator-confirmation) record the 2026-12-30 confirmation of program owner acceptance of candidate `fb562c115d07955d0cc27f81b406117d43ad18e9` and its independent boundary evidence, the Integration decision and separate reviewer inspection. Cleared the L1 evidence start gate for L2 (15.1).
- Decision (2026-12-31): The program owner accepted the Simulation D1 parameter definitions and verification in [story 14.1 result receipt](tickets/initiative-chaos-simulation/tickets/epic-parameter-definitions/tickets/story-publish-authoritative-parameter-definitions-result.md): candidate `df178c2c540f50991ea61b67f77d28f5795beffb` (operator confirmation `1ec56e2`, 2026-12-29) publishes catalogue version `1` with the seven stable keys, independent validation/startup and no-I/O evidence, 10/10 Qt-free and 12/12 desktop gates, 125/125 guard fixtures and local verification; the automated I/O suite follow-up landed in `3839e98`. Cleared the T3 D1 Unknown gate in the 3.1 entry and story; T3 may start.
- Decision (2026-12-31): The program owner accepted the integrated joint G3/T3 proof on revision `e77f252af61819f650cd461b1fbce2163a780b78` (`feature/gui`). G3 rerun: clean desktop configure/build; full desktop suite 18/18 in 666.42 s (both DPRs, 16 Qt-free suites and architecture guards); fresh Tools-free GUI product build (`CHAOS_BUILD_TOOLS=OFF`) clean with no Tools/SQLite artifacts; `guard.py check` passed; 15/15 sequential automated native xcb selectors passed (human native observations remain NOT VERIFIED under the recorded owner waiver); `src/config.toml` byte-identical to `15ce410`. T3 rerun: Qt-free testing-on gate 16/16 in 72.18 s (including all four Tools suites); testing-off Tools product build and CLI smoke passed (reference and scenario exit 0, invalid input exit 2 with empty stdout and stderr diagnostics; catalogue emits seven parameters); isolation matrix `tools-qt-free` row passed. Joint desktop/CLI proof on the same revision: a temporary Qt integration fixture drove the real desktop Interaction `Session` with injected monotonic deadlines in both `drop` and `slowdown` pacing modes (paint acknowledgements supplied), set AV from startup 0 to 0.5 before Start, captured frames 60 and 61, paused at 61, applied AV then N edits, resumed and reached Held/600, and compared `FrameView` against the `chaos-headless` explicit scenario report for the initial observation and all 9 operations across phase, frame, av, resolution, alternating, sourcePhase, sourceX, ordered waves and roles (excluding runId and revision; tolerance `1e-9`): all matched in both modes, with frame 60 running/paired/2 waves, frame 61 running/paired/3 waves, paused edits at 61, and Held/600 av 1/res 5/sourceX 10/50 waves/30 chosen/20 hidden. Cleared the 4.1 entry and story Unknown gates in `epic-test-optimization`; the optimized revision must repeat G3, T3 and the joint proof per the migration plan.
