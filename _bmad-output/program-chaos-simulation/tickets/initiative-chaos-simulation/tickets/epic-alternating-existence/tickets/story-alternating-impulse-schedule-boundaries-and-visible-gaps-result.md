---
title: 'Alternating impulse schedule, boundaries and visible gaps'
type: feature
ticket: 1
created: '2026-12-26'
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
status: done
baseline_revision: '2954d000747bb61f4d409f37bcc18ef0afe240a7'
route: full
route_source: auto
risk: medium
review: quick
review_source: pinned
lenses_ran: [quick]
review_loop_iteration: 0
followup_review_recommended: false
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
warnings: [oversized]
deferred: []
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, REQ-07, REQ-08, REQ-09, REQ-10, REQ-11, REQ-12, REQ-13, REQ-14, REQ-15, REQ-16, REQ-17, REQ-18, REQ-22, REQ-37, REQ-38, REQ-39, REQ-46, REQ-47, REQ-48, REQ-49; INV-1, INV-2, INV-3

**Problem:** Earlier CAP-9/CAP-10 work already introduced config readers, impulse routing, geometry and phase colors, but ticket 7.1's startup configuration, fixed 1/1 schedule, shared-boundary membership, visible gaps, continuous expansion, timing-mode independence and end-to-end materialization of the N+1-sphere impulse model lack direct verification at the ticket's acceptance surface.

**Approach:** Add focused automated coverage at the public config, `simulationGeometry`/`impulseRendering`, `SpaceView` and clock seams for N = 1/2/5/10, AV and phase variations, both frame-handling modes, startup/config independence and shipped defaults; patch production only if a real mismatch appears.

## Boundaries & Constraints

**Always:** INV-1 (orthographic view, shadows disabled), INV-2 (jelenpont starts at origin and moves at AV along +x), INV-3 (sphere radius equals elapsed simulation time since emission); preserve existing resolution cadence, CAP-10 colors, source preview, run lifecycle and timing modes.

**Never:** Change CAP-9 cadence/geometry or CAP-10 palette/color roles; add runtime alternating/complementary controls or config keys; add complementary-display/color customization beyond ticket 7.1; modify tickets or config from tests; duplicate impulse logic instead of using existing production seams.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-01 | Startup read | Shipped/custom config | Alternating enabled/durations/complementary read at startup | Missing file defaults disabled/false |
| REQ-02 | Startup-only | Edit config after view creation | Existing session unchanged; fresh start uses new file | No runtime reload/error |
| REQ-03 | Invalid enable | Missing/`yes`/`1`/quoted/duplicate enable | Alternating disabled; other keys independent | Fallback false |
| REQ-04 | Invalid duration | Missing/non-numeric/non-positive/non-finite/non-1 or duplicate duration | Alternating disabled when enabled; other keys independent | Fallback disabled |
| REQ-05 | Complementary default | Missing/invalid/duplicate/false setting | Complementary display disabled | Fallback false |
| REQ-06 | Complementary gated | Alternating disabled + valid complementary true | No complementary spheres render; all chosen | None |
| REQ-07 | Schedule | Alternating on, t = 0..10, all N | Visible [0,1], [2,3]…; complementary [1,2], [3,4]… | None |
| REQ-08 | Shared boundary | Emission time equals integer boundary | Boundary belongs to both adjacent impulses; rendered once as chosen when complementary display off | None |
| REQ-09 | Cadence routing | Every k/N emission in both phases | Same emission times/centers/radii; visible vs complementary routing applied | None |
| REQ-10 | Visible destination | Visible impulse emission | Rendered in visible space in chosen color | None |
| REQ-11 | Complementary destination | Complementary impulse emission | Full set retained; no visible rendering when complementary display off | None |
| REQ-12 | Jelenpont presence | Alternating on, both phases, AV ≥ 0 | Jelenpont visible, hit-testable and clickable in visible space | None |
| REQ-13 | Jelenpont motion | Both phases, any AV | Position = (AV × t, 0, 0) during both phases | Invalid AV ignored as existing |
| REQ-14 | Visible impulse display | Alternating on, complementary off | All N+1 spheres of each visible impulse render chosen | None |
| REQ-15 | Visible gaps | Complementary interiors with display off | Interior spheres omitted; only adjacent visible/ shared boundaries remain | None |
| REQ-16 | Continuous expansion | Rendered waves crossing phase boundaries | Radii keep increasing at expansion rate in both phases | None |
| REQ-17 | Wave geometry | Emission at e | Center = jelenpont position at e; radius = t − e | None |
| REQ-18 | Disabled behavior | Alternating off, any complementary setting | Continuous 10N chosen spheres, no gaps or complementary color | None |
| REQ-22 | Independence | Same t across AV, N and wall-clock modes | Identical alternating schedule/routing from simulation time only | None |
| REQ-37 | Timing modes | Drop and Slowdown while alternating on | Existing frame handling works; schedule/cadence unchanged at same simulation time | None |
| REQ-38 | Shipped defaults | `src/config.toml` | Alternating true, durations 1/1, complementary false | None |
| REQ-39 | Emitted count | t = 10, N = 1/2/5/10 | Exactly 10N positive-radius shells; shared boundaries once | None |
| REQ-46 | Independent validation | Mixed valid/invalid keys/malformed lines | Each key falls back independently without affecting others | No cross-key fallback |
| REQ-47 | Impulse model | Any integer impulse [a, a+1] | Thickness 1; boundaries at integers shared by adjacent impulses | None |
| REQ-48 | Representation | Resolution N impulse | N+1 spheres at a + j/N (outer, N−1 interiors, inner) | None |
| REQ-49 | Geometry order | Time t for impulse [a, a+1] | Outer radius t−a > interiors > inner t−(a+1); each centered at emission position | None |

</intent-contract>

## Code Map

- `src/emission.h`, `src/emission.cpp` — `simulationGeometry(frame, av, resolution)`, `impulseRendering(...)`, config readers (`readFrameHandling`, `readPreviewCount`, `readResolution`, `readAlternatingSettings`, `readComplementaryDisplay`), `FrameSchedule`, `EmissionClock`.
- `src/space-view.h`, `src/space-view.cpp` — `SpaceView` session state (`alternatingEnabled_`, `complementaryDisplayEnabled_`, `resolution_`, `av_`, `chosenColorIndex_`, frame/phase), `jelenpontColor`, `setSimulationFrame`, source projection/hit testing, `paintEvent`.
- `src/main.cpp` — startup wiring from config readers into `SpaceView` and `EmissionClock`; `chaos-session-probe` test seam.
- `src/config.toml` — shipped defaults: alternating true, visible/imperceptible durations 1/1, complementary false.
- `src/space-view-test.cpp` — existing test suite/helpers (`checkGeometryAtFrame`, `checkRenderedImpulses`, `referenceScene`, `sceneRegion`, `projectLogical`, `colorAtLogical`); extend with ticket 7.1 coverage.

## Tasks & Acceptance

**Execution:**
- [x] `src/space-view-test.cpp` — add `alternatingConfigurationAndIndependence`, `alternatingBoundariesGapsAndMotion` and `alternatingTimingModes` covering startup config/read independence/shipped defaults, fixed schedule and boundary membership, N+1 representation and wave geometry, visible gaps/omitted complementary interiors, continuous expansion, jelenpont motion/clickability in both phases, disabled behavior, schedule independence from AV/resolution/wall time, total 10N emitted count, and both timing modes; reuse existing helpers and account for DPR 1/2.
- [x] If and only if a new assertion exposes a production mismatch, patch the minimal owning seam in `src/emission.cpp` or `src/space-view.cpp` without changing unrelated behavior and record it in Implementation Notes.

**Acceptance Criteria:**
- REQ-01: WHEN the application starts, it shall load alternating enable, both phase durations and complementary display from `src/config.toml` at startup.
- REQ-02: WHILE a session is running, config edits shall not change its alternating settings; only a fresh startup shall apply them.
- REQ-03: IF alternating enable is missing or not a valid true/false value, THEN alternating existence shall be disabled.
- REQ-04: IF alternating is enabled and either duration is missing, non-numeric, non-positive, non-finite or not exactly 1, THEN alternating existence shall be disabled.
- REQ-05: IF complementary display is missing or invalid, THEN complementary display shall default to disabled.
- REQ-06: IF alternating existence is disabled, THEN no complementary impulse spheres shall render regardless of the complementary setting.
- REQ-07: WHILE alternating is enabled, simulation time shall alternate 1-unit visible and 1-unit imperceptible phases starting visible at t = 0 at every resolution level.
- REQ-08: WHEN an emission occurs at an integer impulse boundary, the boundary sphere shall belong to both adjacent impulses and render once in the chosen color when complementary display is off.
- REQ-09: WHILE alternating is enabled, every k/N emission shall keep CAP-9 cadence and geometry and be routed visible or complementary according to its phase.
- REQ-10: WHEN a visible impulse is emitted, its spheres shall render in the visible space in the chosen color.
- REQ-11: WHEN a complementary impulse is emitted, its spheres shall enter the imperceptible space and, with complementary display off, not render visibly.
- REQ-12: WHILE alternating is enabled, the jelenpont shall remain visible and clickable in both phases.
- REQ-13: WHILE alternating is enabled, the jelenpont shall move along +x at AV × expansion rate during both phases.
- REQ-14: WHILE alternating is enabled with complementary display off, all N+1 spheres of every visible impulse shall render in chosen color.
- REQ-15: WHILE alternating is enabled with complementary display off, complementary impulse interiors shall be omitted so visible gaps appear while shared/visible boundaries remain.
- REQ-16: WHILE alternating is enabled, already rendered spheres shall keep expanding at the normal rate during both phases.
- REQ-17: WHEN a sphere is emitted at e, it shall be centered at the jelenpont's emission-time position with radius t − e.
- REQ-18: WHILE alternating is disabled, all positive-radius shells shall render visibly in chosen color with no gaps or complementary color.
- REQ-22: The alternating schedule and routing shall depend only on simulation time, not AV, resolution or elapsed real time.
- REQ-37: WHILE alternating is enabled, Drop and Slowdown shall keep their existing timing behavior without changing schedule or cadence.
- REQ-38: The shipped `src/config.toml` shall enable alternating existence with durations 1/1 and disable complementary display.
- REQ-39: At t = 10 at resolution N, the simulation shall have emitted exactly 10N positive-radius shells counting each shared boundary once.
- REQ-46: Each `src/config.toml` key shall validate independently with its own fallback, unaffected by invalid or malformed other keys.
- REQ-47: Each emission impulse shall have thickness 1 with integer boundaries shared by adjacent impulses.
- REQ-48: At resolution N, each impulse shall be represented by N+1 spheres at emission times a + j/N.
- REQ-49: At time t, the outer boundary shall have radius t−a, interiors ordered between, and inner boundary radius t−(a+1), all centered at emission positions.

## Implementation Notes

- Added three ticket 7.1 tests in `src/space-view-test.cpp` (856 lines, no production code changed): `alternatingConfigurationAndIndependence` (shipped defaults, temp-file startup read, no runtime reload, invalid enable/duration/complementary fallback classes, independent key validation, malformed lines, config read-only preservation), `alternatingBoundariesGapsAndMotion` (1/1 schedule across t = 0..10 for N = 1/2/5/10, boundary membership, N+1 impulse representation and geometry ordering, 10N emitted count/5(N+1) visible subset, visible gaps and omitted interiors, continuous expansion, jelenpont motion/visibility/clickability and invalid AV handling in both phases, disabled behavior, schedule independence from AV and resolution), and `alternatingTimingModes` (Drop/Slowdown FrameSchedule behavior, identical routing/cadence at same simulation time, and bounded real-clock phase/pause/resume/Stop scenarios with alternating enabled).
- Existing production seams (`simulationGeometry`, `impulseRendering`, config readers, `SpaceView` rendering/state and `EmissionClock`) satisfied every new assertion; no `src/emission.cpp` or `src/space-view.cpp` changes were needed.
- Matrix test audit: every I/O matrix row REQ-01..REQ-18, REQ-22, REQ-37..REQ-39 and REQ-46..REQ-49 is covered by the new tests plus existing `resolutionCadenceGeometry`/`resolutionAlternatingCadenceAndRecalculation`/`jelenpontPhaseColorAndBoundary` coverage, and all focused and full-suite tests ran and passed at DPR 1 and DPR 2.
- Verification performed: `./src/compile.sh` passed; `cmake --build build/space-view --parallel 3` passed; focused three-test command passed at DPR 1 and DPR 2; `tickets.py trace` reported `clean: true`; `ctest --test-dir build/space-view --output-on-failure` passed 2/2 (157.62 s + 185.51 s).
- Review patch pass: extended the `CHAOS_SESSION_PROBE` path in `src/main.cpp` with `--session-probe-alternating` to report startup alternating/complementary state, asserted it from `alternatingConfigurationAndIndependence` through `chaos-session-probe`, and changed the config-edit check to run against a live `EmissionClock` session before Stop. In `src/space-view-test.cpp`, replaced duplicated routing arithmetic with `checkRenderedImpulses`/the view's effective resolution, added sampled rendered-shell pixel assertions for alternating-disabled chosen-color output, and added stopped `t = 0` preview assertions across complementary-display settings against the alternating-disabled chosen-color reference.
- Re-verification after review patches: `./src/compile.sh` and `cmake --build build/space-view --parallel 3` passed; focused three-test command passed at DPR 1 (4.398 s) and DPR 2 (4.933 s); `tickets.py trace` reported `clean: true`; `ctest --test-dir build/space-view --output-on-failure` passed 2/2 (159.91 s + 184.33 s).
- Follow-up review patch pass: updated `readAlternatingSettings` to accept numeric phase durations equal to 1 (including `1.0`) while rejecting non-numeric, non-finite or non-1 values per AD-10; extended the test-only `CHAOS_SESSION_PROBE` path with `--session-probe-config` so custom and edited startup files run through the real `main.cpp` wiring; replaced the antialias-sensitive preview color assertion with coverage-independent chosen-color matching. Re-verification passed: `./src/compile.sh`, full build, focused tests at DPR 1/2, trace `clean: true`, and `ctest` 2/2.

## Plan Change Log

## Review Triage Log

### 2026-12-26 — Review pass
- verdicts: 4 findings — high 0, medium 2, low 2, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` `alternatingConfigurationAndIndependence` did not exercise the actual application startup path and edited config only while stopped — extended `src/main.cpp`'s `CHAOS_SESSION_PROBE` with `--session-probe-alternating`, asserted the shipped startup state via `chaos-session-probe`, and changed the config-edit scenario to run under a live `EmissionClock` session.
  - `[medium]` `[patch]` Stopped `t = 0` source preview was not checked under alternating existence with complementary display enabled — added preview circle/rendered-scene assertions across alternating and complementary-display combinations against the alternating-disabled chosen-color reference, confirming chosen-color continuous preview independence.
  - `[low]` `[patch]` Disabled-mode rendered behavior block only compared two same-renderer images and pure helpers — added sampled rendered-shell pixel assertions at representative levels/frames proving non-background chosen-color output with no gaps under both complementary-display settings.
  - `[low]` `[patch]` New tests reimplemented impulse/boundary routing and hardcoded level 2 in the timing-mode loop — replaced duplicated routing expectations with `checkRenderedImpulses` and the view's effective resolution, retaining only explicit shared-boundary checks.

### 2026-12-26 — Review pass
- verdicts: 3 findings — high 0, medium 2, low 1, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` Duration validation treated `1.0` as invalid despite REQ-04 and AD-10 accepting numeric 1, and the new invalid table codified that rejection — updated `readAlternatingSettings` to compare parsed numeric durations with `1.0`, aligned both existing and new tests, and added valid `1.0` coverage.
  - `[medium]` `[patch]` Custom and freshly edited startup configuration was exercised only through the duplicate `applyStartup` test lambda, while `chaos-session-probe` ran shipped defaults whose `complementary=false` matches the view default — added test-only `--session-probe-config` handling in `src/main.cpp` and asserted custom enabled and edited disabled startup state through `chaos-session-probe`.
  - `[low]` `[patch]` The preview color assertion compared a 1-logical-pixel antialiased curve pixel with a full-alpha composite, sitting on the raster rounding threshold — replaced it with coverage-independent `shellColorMatches` chosen-color validation plus a non-background distance check.

## Design Notes

- Production seams from earlier CAP-9/CAP-10 work already implement most 7.1 behavior (`simulationGeometry`, `impulseRendering`, config readers, `SpaceView` state/color). Do not duplicate routing or refactor geometry; add verification at the public seams and patch only on a demonstrated mismatch.
- Keep runtime bounded: use pure geometry/routing loops and lightweight frame/state rendering checks; reuse one real clock scenario per timing mode only if needed, and avoid extra full 10-second runs beyond existing suite coverage.
- Config tests should create temp files and assert startup read, no runtime reload, key independence, shipped defaults and exact fallback classes (missing, duplicate, malformed line, wrong type/value, non-1/non-finite durations).

## Verification

**Commands:**
- `./src/compile.sh` — expected: configure/build succeeds.
- `cmake --build build/space-view --parallel 3` — expected: all targets build including tests.
- `./build/space-view/space-view-test alternatingConfigurationAndIndependence alternatingBoundariesGapsAndMotion alternatingTimingModes -platform offscreen` — expected: pass at DPR 1.
- `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test alternatingConfigurationAndIndependence alternatingBoundariesGapsAndMotion alternatingTimingModes -platform offscreen` — expected: pass at DPR 2.
- `uv run _bmad/method/scripts/tickets.py --project-root . trace _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation` — expected: `clean: true`.
- `ctest --test-dir build/space-view --output-on-failure` — expected: default and DPR 2 offscreen suites pass.

## Auto Run Result

Status: built

Summary of implemented change: ticket 7.1 verifies startup configuration, the fixed 1/1 alternating schedule, shared impulse boundaries, N+1 impulse geometry, visible gaps, jelenpont motion and clickability, continuous expansion, disabled behavior, `10N` emitted counts and both timing modes. The follow-up review pass fixed numeric `1.0` phase-duration acceptance, exercised custom and freshly edited startup configuration through the actual application startup wiring, and hardened the preview color assertion.

Files changed:
- `src/emission.cpp` — accept numeric phase durations equal to 1 (including `1.0`) in `readAlternatingSettings` while rejecting non-numeric, non-finite and non-1 values.
- `src/main.cpp` — extend the test-only `CHAOS_SESSION_PROBE` startup path with `--session-probe-config=<path>` so real startup reads can target custom config files.
- `src/space-view-test.cpp` — add the three ticket 7.1 tests plus follow-up coverage for `1.0`, real custom/edited startup probe runs, robust preview color matching, and aligned prior duration expectations.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-alternating-existence/tickets/story-alternating-impulse-schedule-boundaries-and-visible-gaps-result.md` — ticket 7.1 plan and result record.

Review findings breakdown: 3 findings this pass — 3 patched (medium 2, low 1), 0 deferred, 0 rejected. Patched findings: numeric-1 duration handling and test alignment; real custom/edited startup probe coverage; antialias-independent preview color assertion.

Follow-up review recommendation: false — this follow-up pass patched no high findings; patched counts by verdict are medium 2 and low 1, and the small changes were fully re-verified.

Verification performed:
- `./src/compile.sh` — passed.
- `cmake --build build/space-view --parallel 3` — passed (all targets).
- `./build/space-view/space-view-test alternatingConfigurationAndIndependence alternatingBoundariesGapsAndMotion alternatingTimingModes -platform offscreen` — passed (DPR 1, 4.605 s).
- `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test alternatingConfigurationAndIndependence alternatingBoundariesGapsAndMotion alternatingTimingModes -platform offscreen` — passed (DPR 2, 5.024 s).
- `uv run _bmad/method/scripts/tickets.py --project-root . trace _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation` — `clean: true`.
- `ctest --test-dir build/space-view --output-on-failure` — passed 2/2 (159.33 s + 184.45 s).

Residual risks: none known beyond ordinary offscreen coverage; the startup config-path override is compiled only into the test probe (`CHAOS_SESSION_PROBE`) and production startup reads remain unchanged.
