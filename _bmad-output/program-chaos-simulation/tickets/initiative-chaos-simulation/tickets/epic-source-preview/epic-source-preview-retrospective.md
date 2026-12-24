---
epic: epic-source-preview
date: 2026-12-24
verdict: rejected
criteria: declared
headless: false
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Source Preview Retrospective

## Epic summary

- The [epic](epic-source-preview.md) contains three stories in [tickets.toml](tickets/tickets.toml): `4.1` [Set AV and preview the form](tickets/story-set-av-and-preview-the-form.md) is `built` and in `review`; `4.2` [The jelenpont moves with AV](tickets/story-the-jelenpont-moves-with-av.md) and `4.3` [Pause and recalculate AV](tickets/story-pause-and-recalculate-av.md) are `backlog`. Pending tickets: 4.2 and 4.3; the epic is not done.
- `tickets.py trace` is clean: all 53 requirements covered, four declared invariants mapped, no dangling references, no OKRs. Traceability alone does not establish correct behavior.
- Sources checked: epic, story, [result](tickets/story-set-av-and-preview-the-form-result.md), [PRD](../../prd-epic-source-preview/prd-epic-source-preview.md), [UX](../../ux-source-preview.md), [architecture](../../arch-epic-source-preview/arch-epic-source-preview.md), epic [memlog](.memlog.md), [deferred work](../../deferred-work.md), the previous [run-control retrospective](../epic-run-control/epic-run-control-retrospective.md) and [point-emission retrospective](../epic-point-emission/epic-point-emission-retrospective.md), [AGENTS.md](../../../../../../AGENTS.md), [REVIEW.md](../../../../../../REVIEW.md), [CMakeLists.txt](../../../../../../CMakeLists.txt), `src/`, and the working-tree diff.
- Baseline HEAD `96eefb7`; the feature changes and most companion updates are uncommitted in the working tree.

## Environment improvements

1. **Applied — `AGENTS.md` stale build/test state replaced by verified commands.** `AGENTS.md` claimed no application code, build system, or tests existed; `CMakeLists.txt`, `src/compile.sh`, and `src/space-view-test.cpp` now exist, and the [result](tickets/story-set-av-and-preview-the-form-result.md) records working invocations (`cmake --build build/space-view --parallel 3`, `ctest --test-dir build/space-view --output-on-failure`, `QT_SCALE_FACTOR=2 ...`, `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh`). Refreshed through `bmad-project-context`: added a `## Running and verifying` section with the offscreen and DPR 2 commands plus the sequential native-GUI caveat; removed the legacy `bmad:context` markers; provenance is now `2026-12-24` against `96eefb7`. This also addresses the earlier retrospectives' repeated command reconstruction.
2. **Applied — DPR 2 offscreen pass wired into CTest.** `CMakeLists.txt` had one `add_test` at default scale (`space-view-test -platform offscreen`) while DPR 2 was run by hand ([result](tickets/story-set-av-and-preview-the-form-result.md) lines 22, 25). Added `space-view-dpr2` with `QT_SCALE_FACTOR=2`; verified `ctest` passes 2/2.
3. **Applied — author decision recorded in the epic memlog.** The [result review](tickets/story-set-av-and-preview-the-form-result.md) records that the author approved a 272 × 264 minimum view size and the resize-position exception (resizing moves the popup the minimum additional distance needed to keep the source hit target and run controls accessible); the story, epic, PRD, UX, and architecture diffs contain the REQ-21/REQ-47 wording changes, but the epic [.memlog.md](.memlog.md) ended at story approval. Appended the decision to `.memlog.md`.
4. **Applied — misleading UX companion wording corrected.** The working-tree UX diff replaces the old preview rule ("Use a uniform scale to fit the miniature in a compact screen-sized footprint…"), which an implementer could read as an AV-dependent fit; the [result](tickets/story-set-av-and-preview-the-form-result.md) line 26 records the preview geometry correction (fixed radii, centers shifted by `AV × radius`). The rewritten rules ([UX](../../ux-source-preview.md) lines 133, 135, 141) require one fixed uniform scale independent of AV for both radii and center offsets, `radius_i` proportional to `tau_i`, and center shift `-AV × radius_i`; "increasing AV never shrinks the circles". This retrospective also tightened the remaining vague "uniformly scaled wave-family model" line to state the fixed, AV-independent scale. Prevention: implement against the explicit geometry formulas and verify rendered radii stay constant as AV changes; see the exact-geometry follow-up below.
5. **Applied — 272 × 264 minimum and the resize exception propagated through all restatements.** After the author approved the 272 × 264 minimum and the resize-move exception (see item 3), grep found stale restatements of the old `272 × 116` value and the original/opening-position rule outside the requirement text. Updated the [PRD](../../prd-epic-source-preview/prd-epic-source-preview.md) journeys, behavior table, instrumentation, story-slice map, and OQ-2; the [UX](../../ux-source-preview.md) state table, click result, and edge cases; the [UX state-board caption](../../ux-source-preview-states.svg) line 74; and the [architecture](../../arch-epic-source-preview/arch-epic-source-preview.md) rule and verification. This was manual sweep work caused by duplicated rule prose; prevention candidate below.
6. **Declined — `AGENTS.md` pitfall for rule-restatement drift.** When a requirement or UX rule changes, all restatements (journeys, state tables, SVG captions, architecture verification) must be updated, not only the requirement text; grep for the old value and wording. Observed in this pass: item 5 required a manual sweep across four documents plus the SVG after the decision changed. The user declined adding it to `AGENTS.md`: the retrospective is the mechanism meant to surface this drift, so no instruction file was changed.
7. **Applied — `REVIEW.md` UI-overlay review rule.** The minimum-size overlap was found by independent review after refinement and led to the REQ-21/REQ-47 amendment and the new minimum/resize tests (`src/space-view-test.cpp:339-395`). Created [REVIEW.md](../../../../../../REVIEW.md) with an `Always check` rule for fixed overlays/popups: verify clamping, occlusion, and accessibility of the source hit target and underlying controls at the window's minimum size, including resizing from a larger view to the minimum. BMad review workflows load `REVIEW.md` as a rule file (`bmad-code-review/scripts/stage_review.py`, `bmad-agent-dev` review references), so the rule is available during reviews without bloating `AGENTS.md`.
8. **Proposed — preview geometry exactness.** The [result](tickets/story-set-av-and-preview-the-form-result.md) line 57 says exhaustive geometry is NOT VERIFIED, and line 26 records the geometry correction that followed the UX wording fix (fixed radii, centers shifted by `AV × radius`). `previewAndGestures` (`src/space-view-test.cpp:285-337`) samples representative AV values with images. Proposed: assert fixed radii and `AV × radius` center offsets across counts 3–5 and AV thresholds, which would catch an AV-dependent shrink regression directly.

## Optional code follow-ups (bmad-agent-dev)

- Add an automated process-restart/no-persistence check for REQ-02: the story verification expects an automated restart test ([story](tickets/story-set-av-and-preview-the-form.md) line 59), but the [result](tickets/story-set-av-and-preview-the-form-result.md) line 37 marks process restart NOT VERIFIED; the current test creates a fresh `SpaceView` in-process (`src/space-view-test.cpp:281-282`).
- Add exact preview geometry assertions for REQ-50 across counts 3–5 and AV values instead of only representative image samples ([result](tickets/story-set-av-and-preview-the-form-result.md) line 57).
- Carry forward deferred run-control items (integrated drop-mode overshoot test, Stop directly after completion in both modes, keyboard/accessibility scope decision) and the point-emission exact fixed-light/background assertions.

## Behavior verification

- The [result](tickets/story-set-av-and-preview-the-form-result.md) records: `cmake --build build/space-view --parallel 3` passed; `ctest --test-dir build/space-view --output-on-failure` passed 1/1; a targeted `QT_SCALE_FACTOR=2` run passed 7/7; a native `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh` session confirmed popup opening, field `7.25`, slider capped at 5, cone preview, minimum-size resize, and Play; the timeout smoke run exited 124 as expected. NOT VERIFIED: automated process restart and exhaustive visual measurements for every AV/count combination.
- Retrospective verification: after wiring the DPR 2 CTest case, `./src/compile.sh`, `cmake --build build/space-view --parallel 3`, and `ctest --test-dir build/space-view --output-on-failure` passed 2/2 (`space-view`, `space-view-dpr2`), confirming the new environment check. Re-check after the documentation propagation in this pass: ticket status remains `4.1` `built`/`review` and `4.2`–`4.3` `backlog`; `tickets.py trace` remains clean; no source code changed since the passing test run.

## Previous-retro follow-through

- Run-control retro item 4 (sequential native runs): followed this round — the result records a native UI session terminated with SIGTERM rather than run alongside GUI tests (result lines 24, 27).
- Run-control retro items 1–3 (drop-mode overshoot integration, Stop after completion, accessibility scope): no evidence of landing in this working tree; deferred work unchanged.
- Point-emission retro item 4 (exact light/background assertions): still open; current comparisons remain state-relative (`src/space-view-test.cpp:662`, `:680`).
- [Deferred work](../../deferred-work.md) is unchanged; the original desktop interaction/perceived-latency record remains open.

## Decision records

No documented plan decision in this scope met all three ADR tests; no ADR was proposed. The author's minimum-size and REQ-21/REQ-47 decision is now recorded in the epic memlog.

## Acceptance verdict

**rejected** against declared criteria, because the epic is unfinished: tickets 4.2 "The jelenpont moves with AV" and 4.3 "Pause and recalculate AV" are backlog (`pending_tickets`), so `tickets.py` forces a rejected verdict. Story 4.1 is `built`/`review`, its trace is clean, and its recorded offscreen and native checks support its scope; the REQ-02 restart and REQ-50 geometry verification gaps remain explicit. Environment improvements 1–5 and 7 were applied; improvement 6 was declined (the retrospective records the drift); improvement 8 and the developer follow-ups remain proposed or deferred. The epic should be re-assessed after tickets 4.2 and 4.3 are built and reviewed.
