---
epic: epic-g1-session-switch
date: 2026-12-29
verdict: accepted-with-open-items
criteria: declared
headless: false
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# G1 retrospective

## Epic summary

- The only story, `1.1 — Run the desktop through the session`, is `done`; there are no built-only or pending tickets.
- Sources checked: [epic requirements and Done when](epic-g1-session-switch.md), [story and verification](tickets/story-run-the-desktop-through-the-session.md), [result and independent review](tickets/story-run-the-desktop-through-the-session-result.md), ticket status, and commits `4b2320b`, `4da86ff`, `35ee92c` and `8a4e36d`.
- The result records session-backed desktop and probe startup, lifecycle and presentation; one actual Qt timer; both timing modes; isolated fixtures; and an isolated previous-green recovery rehearsal. The final candidate passed desktop 12/12, fresh Qt-free 10/10, automated native selectors and integration. See the result's Verification & AC Proof for requirement-level evidence.
- The owner waived the separate human native inspection of the switched build and accepted automated evidence for closure. Native visual and screen-reader observations on that build remain **not verified**; the waiver is not a passing observation. An actual OS partial-read error was also not induced.

## Environment improvements

1. **Applied — GUI test guidance:** [tests/gui/TESTING.md](../../../../../../tests/gui/TESTING.md) notes the approximately ten-minute full desktop run and defers to the central timeout rule. The result records a terminated first run and a 594.92-second complete rerun; commit `8a4e36d` added the guidance.
2. **Proposed, not applied — review guidance:** The independent review found that frame publication discarded an uncommitted AV draft; the regression is now covered by `sessionDesktopDraftInputTest`. Consider a review prompt for preserving in-progress edits across background updates. Source: result, Independent review and fixes.
3. **Proposed, not applied — Integration-owned index:** The GUI guide names `src/session-driver-test.cpp`; the central test index can be reconciled by Integration separately. Source: `tests/gui/TESTING.md`, Current GUI test files and entry points.

## Optional code follow-ups

- None identified by this retrospective; the independent re-review reported no verified unresolved defect.

## Verdict

Accepted with open items: the declared automated evidence and the owner's explicit waiver support closure, without treating waived human observations as passed. No story scope was dropped. Later G2/G3 work and program-level joint verification remain outside this epic.
