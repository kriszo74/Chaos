---
title: 'Configure startup resolution and render denser impulse spheres'
type: feature
ticket: 1
created: '2026-12-26'
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
status: done
baseline_revision: '19763a24b4e6a441b3b44fb8f0706ded593c6d5a'
route: oneshot
route_source: auto
risk: medium
review: quick
review_source: pinned
lenses_ran: [quick]
review_loop_iteration: 0
followup_review_recommended: false
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
warnings: []
deferred:
  - summary: >-
      TESTING.md's test-navigation map is stale: it omits the new shellOpacityFactor helper and still says src/space-view-test.cpp is about 4,400 lines while it is 4,699 lines.
    evidence: |-
      TESTING.md lines 16 and 22 list the file length and shared helpers; the 6.1 test change added shellOpacityFactor at src/space-view-test.cpp:271 and 317 lines. The workflow defers fixes that edit agent-context documentation.
    location: >-
      TESTING.md:16
    severity: low
  - summary: >-
      The repo-rules thorough review lens in _bmad/custom/bmad-build-auto.toml tells reviewers to report violations of REVIEW.md Always check and Skip rules, but REVIEW.md has no Skip rules section.
    evidence: |-
      REVIEW.md defines only an "Always check" section (lines 7-11); the custom lens prompt at _bmad/custom/bmad-build-auto.toml:23 references "Always check and Skip rules". The workflow defers fixes that edit agent-context rule files.
    location: >-
      _bmad/custom/bmad-build-auto.toml:23
    severity: low
---

<intent-contract>

## Intent

**Traces:** REQ-01–REQ-22, REQ-48–REQ-50; INV-1, INV-2, INV-3.

**Problem:** Resolution cadence, N+1-sphere geometry, startup `src/config.toml` validation and dense-shell rendering already exist in `src/emission.cpp`, `src/space-view.cpp`, `src/main.cpp` and `src/config.toml` from earlier epics, but this ticket's own acceptance at offered levels N = 2, 5 and 10 is incomplete: AV forms (0, 0.5, 1, >1), shell appearance/opacity accumulation, own-center diffuse lighting and orbit update, viewport persistence and resolution-independent preview rendering lack direct verification at N = 2/5/10.

**Approach:** Verify the existing behavior with one focused Qt test at the public `SpaceView` seam and the pure `simulationGeometry` seam for N = 1/2/5/10, covering AV forms, 20%-opaque interior shell appearance with natural opacity accumulation, diffuse lighting from each sphere's own center and orbit update, viewport persistence after the outline leaves the view, fixed light/view/shadows-disabled state, and identical preview rendering across levels. Change production code only if the test exposes a real mismatch.

**Success:** The new test and existing suites pass at DPR 1 and DPR 2, or any exposed production mismatch is fixed minimally without changing baseline, alternating-routing, color or popup behavior.

</intent-contract>

## Requirement Coverage

- REQ-01 — resolution level N and baseline fallback: `resolutionCadenceGeometry` checks N = 1/2/5/10 spacing and the `N < 1` fallback to baseline 1.
- REQ-02 — offered levels: `resolutionCadenceGeometry` and `resolutionFormsAppearanceAndPreview` cover offered levels 2, 5 and 10 (plus baseline 1); `startupResolutionAndAlternatingConfiguration` rejects non-offered resolution values.
- REQ-03 — startup source and shipped default: `configIndependenceForColors` reads shipped `src/config.toml` and asserts `readResolution == 2`.
- REQ-04 — config change takes effect at next start: `configIndependenceForColors` constructs fresh views from changed config readers without mutating the file.
- REQ-05 — missing/invalid fallback: `startupResolutionAndAlternatingConfiguration` covers missing, non-offered, non-integer and duplicate resolution keys falling back to baseline 1.
- REQ-06 — independent validation: `startupResolutionAndAlternatingConfiguration` and `configIndependenceForColors` exercise each config key independently.
- REQ-07 — emission cadence k/N: `resolutionCadenceGeometry` checks every emission time at N = 1/2/5/10 including t = 0.
- REQ-08 — emission position: `resolutionCadenceGeometry` checks center `(AV * e, 0, 0)` for each emitted shell.
- REQ-09 — fixed center, radius and impulse orientation: `resolutionCadenceGeometry` checks radius `t - e`, boundary ordering and interior subdivision.
- REQ-10 — event horizon unchanged: `resolutionCadenceGeometry` checks the e = 0 shell radius `t` at every level.
- REQ-11 — baseline equivalence: `resolutionCadenceGeometry` compares default/baseline shells at N = 1.
- REQ-12 — integer-time impulse-boundary subset: `resolutionCadenceGeometry` verifies integer-time boundaries match the baseline subset once.
- REQ-13 — zero-radius and full count: `resolutionCadenceGeometry` checks empty set at t = 0 and `10N` positive-radius spheres at t = 10.
- REQ-14 — shared shell appearance: `resolutionFormsAppearanceAndPreview` verifies the measured 20% opacity factor and interior surface coverage across N = 1/2/5/10, and `translucentSurfaces` covers the exact baseline RGB at N = 1.
- REQ-15 — lighting consistency: `resolutionFormsAppearanceAndPreview` verifies own-center diffuse shading, fixed world light, shadows disabled and orbit-updated shading at each level for both visible and complementary impulse spheres.
- REQ-16 — natural opacity accumulation: `resolutionFormsAppearanceAndPreview` compares the measured pixel against the source-over composite of every overlapping rendered shell at N = 1/2/5/10, including combined visible and complementary shells, without reduced opacity or hidden spheres.
- REQ-17 — viewport persistence: `resolutionFormsAppearanceAndPreview` asserts the zoomed outline radius exceeds the viewport half-diagonal, verifies its surface still covers the corner, compares the zoomed overlap composite for visible and visible+complementary shells at every level, and confirms background restoration on zoom-out.
- REQ-18 — preview unchanged: `resolutionFormsAppearanceAndPreview` verifies pixel-identical t = 0 preview across levels and unchanged preview circle count.
- REQ-19 — AV independent of resolution: `resolutionFormsAppearanceAndPreview` and `resolutionCadenceGeometry` check jelenpont/source position `(AV * t, 0, 0)` at every level.
- REQ-20 — AV forms preserved: `resolutionFormsAppearanceAndPreview` checks AV 0, 0.5, 1 and 2 form geometry at every level.
- REQ-21 — projection consistency: `resolutionFormsAppearanceAndPreview` calls `checkProjection`, and the suite runs at DPR 1 and DPR 2 with zoom/orbit checks.
- REQ-22 — view and light unchanged: `resolutionFormsAppearanceAndPreview` asserts orthographic projection, disabled shadows, fixed light and orbit/zoom behavior.
- REQ-48 — complementary appearance parity: `resolutionFormsAppearanceAndPreview` verifies complementary own-center diffuse lighting and orbit updates at every level, and `complementaryDisplaySurfaceParity` verifies color-only opacity/geometry/lighting parity including isolated complementary interiors at N = 5 and N = 10.
- REQ-49 — impulse subdivision and N+1 representation: `resolutionCadenceGeometry` verifies N+1 spheres at `a + j/N` per thickness-1 impulse.
- REQ-50 — shared impulse boundary spheres: `resolutionCadenceGeometry` verifies each integer boundary sphere is counted once.

## Implementation Notes

Why oneshot: production behavior is already present; the remaining work is a compact cross-level verification test (estimated under 100 lines in one file), with production code patched only if the test fails.

- No production code changed. Existing `simulationGeometry`, `impulseRendering`, `SpaceView` paint path, config readers and `main.cpp` startup wiring already satisfy every ticket requirement; only the stated cross-level coverage gaps remained.
- `src/space-view-test.cpp`: added `resolutionFormsAppearanceAndPreview` covering AV forms at AV 0/0.5/1/>1 and N = 1/2/5/10; single-shell 20%-opaque interior appearance, brighter light-facing vs shaded hemisphere, increasing opacity accumulation across denser overlap at N = 2/5/10, fixed light/shadows-disabled/orthographic projection, orbit-changing shading while the light stays fixed, viewport coverage after the outline leaves the view and returns on zoom-out, and identical stopped preview images across levels. Also asserted `fresh.resolution()` after applying `readResolution` in `configIndependenceForColors`.
- Verification: `./src/compile.sh` passed; `cmake --build build/space-view --parallel 3` passed; `resolutionFormsAppearanceAndPreview` + `configIndependenceForColors` passed 4/4 at DPR 1 and 4/4 at DPR 2; `ctest --test-dir build/space-view --output-on-failure` passed 2/2 (default 86.61 s, DPR 2 96.18 s).
- Review patches: strengthened the new test for own-center lighting using an isolated second shell at `x = 8` (`AV = 8*N`, frame `round(114/N)`) comparing its measured opacity factor against the light direction from its own center; moved orbit-update shading assertions inside that per-level loop with the same measured check; asserted background restoration after zoom-out in the viewport persistence check; extended `complementaryDisplaySurfaceParity` with isolated complementary interior spheres at N = 5 and N = 10 compared color-only against the chosen-color scene.
- Re-verification after patches: `./src/compile.sh` passed; `cmake --build build/space-view --parallel 3` passed; `resolutionFormsAppearanceAndPreview complementaryDisplaySurfaceParity configIndependenceForColors -platform offscreen` passed 5/5 at DPR 1 and 5/5 at DPR 2; `ctest --test-dir build/space-view --output-on-failure` passed 2/2 (default 88.31 s, DPR 2 94.56 s).
- Deterministic verification repair: `tickets.py trace` failed because the receipt's `**Traces:** REQ-01–REQ-22, REQ-48–REQ-50` range notation did not list literal REQ IDs; added a `## Requirement Coverage` section listing every covered REQ-01–REQ-22 and REQ-48–REQ-50 with its covering test, leaving the frozen `<intent-contract>` untouched. Trace now reports `clean: true`; build and test verification rerun after the repair.
- Second review patches: added `shellOpacityFactor` and exact 20%-factor checks plus source-over composite checks for overlapping visible and visible+complementary shells at N = 1/2/5/10; extended the lighting loop with an isolated complementary impulse sphere per level verifying complementary coloring, own-center shading and orbit updates; moved the viewport-persistence check to t = 1 and asserted the zoomed radius exceeds the viewport half-diagonal; aligned Requirement Coverage wording. Re-verification: `./src/compile.sh` passed; `cmake --build build/space-view --parallel 3` passed; `resolutionFormsAppearanceAndPreview` passed at DPR 1 and DPR 2; trace `clean: true`; `ctest --test-dir build/space-view --output-on-failure` passed 2/2 (default 53 tests, 87.43 s; DPR 2 53 tests, 95.84 s).
- Second review patch pass: tightened `resolutionFormsAppearanceAndPreview` to assert the exact 20% single-shell opacity factor against own-center lighting at every level, compare pixels against the expected source-over composite across overlapping visible shells and combined visible/complementary shells, test complementary own-center lighting and orbit updates at each level, and verify the zoomed viewport outline leaves the view by asserting its radius exceeds the half-diagonal; aligned `## Requirement Coverage` with the implemented evidence. Re-verification: `./src/compile.sh`, `cmake --build build/space-view --parallel 3`, focused test at DPR 1 and DPR 2, trace gate, and `ctest --test-dir build/space-view --output-on-failure` all passed (2/2 suites, 53 tests each).
- Follow-up review patch pass: tightened `resolutionFormsAppearanceAndPreview` so the source-over composite model matches production premultiplied-alpha rounding and samples at the actual pixel center with an error bound of 2 channel units (down from 6); added an inner-shell composite sample at frame 60 inside every shell but outside the jelenpont marker; tightened the single-shell and isolated-lighting 20% opacity-factor tolerance from ±0.025 to ±0.006 using the strongest color channel; added zoomed composite checks for visible-only and visible+complementary sets so inner partial-coverage shells are verified; moved the own-center lighting probe to nx = -0.5 at the sampled pixel center and reset orientation between orbit checks to keep the probed shell isolated.
- Follow-up re-verification: `./src/compile.sh` passed; `cmake --build build/space-view --parallel 3` passed; `resolutionFormsAppearanceAndPreview` passed at DPR 1 and DPR 2; trace reported `clean: true`; `ctest --test-dir build/space-view --output-on-failure` passed 2/2 (default 87.73 s, DPR 2 97.31 s).

## Plan Change Log

## Review Triage Log

### 2026-12-26 — Review pass
- verdicts: 4 findings — high 0, medium 3, low 1, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` `resolutionFormsAppearanceAndPreview` used AV = 0, where every sphere center coincides with the origin and the source position at stopped preview, so the test could not distinguish lighting derived from each sphere's own center from origin/point-derived lighting (REQ-15) — added an isolated-shell check at AV `8*N` around world x = 8 comparing the measured opacity factor against the own-center light calculation; passes at DPR 1 and 2.
  - `[medium]` `[patch]` Orbit shading was checked only once after the level loop (therefore only at N = 10) and only by image inequality — moved an orbit step and a post-orbit own-center shading assertion into each N = 1/2/5/10 iteration, retaining fixed world light and shadows-disabled checks.
  - `[medium]` `[patch]` Complementary impulse sphere appearance parity was not directly verified at N = 5 or N = 10 — added isolated complementary interior shells at N = 5 (frame 78) and N = 10 (frame 72) to `complementaryDisplaySurfaceParity`, asserting color-only opacity/geometry/lighting parity against the chosen-colored render; passes at DPR 1 and 2.
  - `[low]` `[patch]` The viewport persistence test zoomed back out without asserting the corner returned to background, and the Implementation Notes overclaimed zoom-out coverage — added the zoom-out background assertion and aligned the notes with the implemented check.

### 2026-12-26 — Review pass (repair verification)
- verdicts: 4 findings — high 0, medium 3, low 1, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` `resolutionFormsAppearanceAndPreview` accepted any opacity factor in `0.05..0.25` and checked only a monotonic pixel, so lowered per-sphere opacity or hidden shells at N > 1 could pass, and complementary overlap accumulation was not exercised — now asserts the exact 20% opacity factor against own-center lighting per level and compares pixels against the expected source-over composite for visible and combined visible/complementary shells at N = 1/2/5/10.
  - `[medium]` `[patch]` Own-center lighting and orbit-update checks only rendered chosen-colored spheres; complementary lighting parity was not checked against own-center light or orbit — extended the lighting loop to enable alternating/complementary display, isolate a complementary impulse sphere at x = 8 at each level, verify its color category, and assert own-center shading before and after orbit while the world light and disabled shadows stay fixed.
  - `[medium]` `[patch]` The viewport persistence check at DPR 2 zoomed only enough to leave the outline intersecting the corner, so the outline-left-viewport path was not exercised — changed the sampled frame to t = 1 and asserted the zoomed outline radius exceeds the viewport half-diagonal before checking corner coverage and zoom-out restoration.
  - `[low]` `[patch]` `## Requirement Coverage` overstated complementary parity/lighting and exact accumulation evidence — aligned the REQ-14/15/16/17/48 rows with the implemented assertions.

## Verification

- `./src/compile.sh` — expected: configure/build succeeds.
- `cmake --build build/space-view --parallel 3` — expected: app, tests and session probe build cleanly.
- `./build/space-view/space-view-test resolutionFormsAppearanceAndPreview -platform offscreen` — expected: new test passes.
- `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test resolutionFormsAppearanceAndPreview -platform offscreen` — expected: new test passes at DPR 2.
- `uv run _bmad/method/scripts/tickets.py --project-root . trace _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation | python3 -c 'import json,sys; d=json.load(sys.stdin); sys.exit(0 if d["clean"] else 1)'` — expected: `clean: true`.
- `ctest --test-dir build/space-view --output-on-failure` — expected: default and DPR 2 offscreen suites both pass.

### 2026-12-26 — Review pass (follow-up)
- verdicts: 4 findings — high 0, medium 2, low 2, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` `resolutionFormsAppearanceAndPreview` composite and opacity tolerances still allowed a hidden innermost shell or reduced per-sphere opacity to pass — replaced the additive double composite with production-matching premultiplied rounding and pixel-center sampling, tightened `checkComposite` to 2 channel units, added an inner-shell sample at frame 60 outside the jelenpont marker, and tightened the 20% opacity-factor tolerance to ±0.006 on the strongest channel; no production changes.
  - `[medium]` `[patch]` Viewport persistence only checked the corner covered by outer full-cover shells, not partial inner shells at N = 2/5/10 — added zoomed composite checks for all shells in both visible-only and visible+complementary sets at a point inside every shell, alongside the corner and zoom-out restoration checks.
  - `[low]` `[defer]` `TESTING.md` test-navigation map omits `shellOpacityFactor` and gives a stale line count (about 4,400 versus 4,699) — deferred because the fix edits agent-context test documentation; recorded in `deferred`.
  - `[low]` `[defer]` The custom `repo-rules` lens prompt in `_bmad/custom/bmad-build-auto.toml` refers to `REVIEW.md` Skip rules, but `REVIEW.md` has only an Always check section — deferred because the fix edits agent-context review-lens rules; recorded in `deferred`.

## Auto Run Result

Status: built

Summary of implemented change: the follow-up review pass tightened the cross-resolution verification test for opacity, natural source-over accumulation, own-center diffuse lighting, viewport persistence of inner/partial and complementary shells, and overlap accumulation; no production code changed.

Files changed:
- `src/space-view-test.cpp` — production-matching premultiplied composite model and pixel-center sampling with 2-channel tolerance, inner-shell accumulation sample, ±0.006 opacity-factor checks, zoomed visible/complementary persistence checks, isolated own-center lighting probe aligned to sampled pixels, and orientation reset between orbit checks.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-resolution-increase/tickets/story-configure-startup-resolution-and-render-denser-impulse-spheres-result.md` — recorded the patched evidence, deferred items, triage log and this result.

Review findings breakdown: 4 findings — 2 patched (medium 2, low 0), 2 deferred (low 2), 0 rejected. Deferred items: stale `TESTING.md` helper map/line count; nonexistent `REVIEW.md` Skip rules reference in the custom thorough-lens prompt.

Follow-up review recommendation: false (follow-up pass; no high finding was patched; patched counts: high 0, medium 2, low 0).

Verification performed:
- `./src/compile.sh` — passed.
- `cmake --build build/space-view --parallel 3` — passed.
- `./build/space-view/space-view-test resolutionFormsAppearanceAndPreview -platform offscreen` — passed.
- `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test resolutionFormsAppearanceAndPreview -platform offscreen` — passed.
- `tickets.py trace` on `initiative-chaos-simulation` — `clean: true`.
- `ctest --test-dir build/space-view --output-on-failure` — passed 2/2 (default 87.73 s, DPR 2 97.31 s).

Residual risks: the two low-severity agent-context/documentation items remain deferred; rendered pixel assertions are necessarily bounded by integer channel quantization (2-channel composite tolerance, ±0.006 opacity-factor tolerance).

