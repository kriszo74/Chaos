---
epic: epic-g2-presentation
date: 2026-12-31
verdict: accepted-with-open-items
criteria: declared
headless: false
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# G2 retrospective

## Epic summary

- The only story, `2.1 — Route input and paint through one view`, is `done`; there are no built-only or pending tickets.
- Sources checked: [epic requirements and Done when](epic-g2-presentation.md), [story and verification](tickets/story-route-input-and-paint-through-one-view.md), [result and review triage](tickets/story-route-input-and-paint-through-one-view-result.md), `deferred-work.md`, ticket status, the G1 retrospective, the scope records, and commits `1a48110` through `b9d77f1`.
- The result records the session-backed `SpaceView` input/presentation switch: pointer and wheel events dispatch through `SessionDriver` to Interaction, projection/hit testing/preview/paint use one `FrameView`, and popup effects, accessibility, focus, palette, 20% diffuse shells and preview behavior keep parity. The four G2 production bridge exceptions were retired.
- Final automated evidence: full desktop 16/16 in 777.82 s; Qt-free iteration and fresh core gates 14/14; guard fixtures 128/128; 12/12 native xcb selectors sequentially in isolated processes; local verification passed with the approved successor scope. The owner waived separate human native observations for unattended execution, so human visual and screen-reader observations remain **NOT VERIFIED**; the waiver is not a passing observation.
- Review convergence took two thorough passes (36 and 38 findings) plus a replay pass; review-driven patches tightened session edge-case handling, focus/accessibility, popup placement and independent test oracles.

## Environment improvements

1. **Applied — GUI test guidance:** [tests/gui/TESTING.md](../../../../../../tests/gui/TESTING.md) drops stale hard-coded suite counts and defers the current roster and count to the central index. The guide had drifted to “eleven Qt-free suites / thirteen tests total” while the central roster was 14 Qt-free / 16 total. Source: `tests/gui/TESTING.md`, Current desktop Qt suite; `TESTING.md`, Suites and commands.
2. **Proposed — Integration-owned central index:** [TESTING.md](../../../../../../TESTING.md) still carries pre-G2 wording under Test file layout and Conventions and omits the three session topic test sources from the GUI layout. Reconcile these with `tests/gui/TESTING.md` on the Integration-owned main branch. Source: `deferred-work.md` DW-3; result deferred evidence.
3. **Proposed — implementer prompt:** `_bmad/custom/bmad-build-auto.toml` `implementation_handoff` reads the plan and its `context:` files but not `AGENTS.md`, `REVIEW.md` or `TESTING.md`; review found repeated violations of rules already written there (oracles using production getters/helpers, stale roster docs, native selection process isolation). Add a line requiring the implementer to read and apply those root rules too. Source: result review triage, 2026-12-29 and 2026-12-30 passes; `_bmad/custom/bmad-build-auto.toml`.
4. **Proposed — trusted scope pitfall:** `AGENTS.md` should tell scope authors to list orchestrator-owned bookkeeping paths (`_bmad-output/**/deferred-work.md`, the story result file and `.bmad-loop/operator/<ticket>.json`) in the trusted scope record up front. Adding them later is rejected as `untrusted-scope-rewrite`, and in 2.1 it blocked the scope gate until operator-approved successor scopes were committed. Source: result `operator_actions` and deferred evidence DW-4; commits `af19bfb`, `b004dfa` and `5d2f5c9`.
5. **Orchestrator note — stale deferred entry:** [deferred-work.md](../../deferred-work.md) DW-1 is still listed open with “no installable update handler”, but the result records DW-1 resolved on 2026-12-30 and `src/session-popup-test.cpp` installs `QAccessible::installUpdateHandler` to verify announcement events. The ledger is orchestrator-owned; close or update DW-1 there. Source: `deferred-work.md` DW-1; result Implementation Notes; `src/session-popup-test.cpp`.

## Optional code follow-ups

- None identified by this retrospective; the independent review reported no verified unresolved code defect.

## Verdict

Accepted with open items: the declared automated evidence and the owner's explicit waiver support closure without treating waived human observations as passed. The epic's done criteria are evidenced by the automated behavior, desktop, Qt-free and native matrices; the owner's native-observation waiver and the open Integration/orchestrator documentation items remain recorded.
