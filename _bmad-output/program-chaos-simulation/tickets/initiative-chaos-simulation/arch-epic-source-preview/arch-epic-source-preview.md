---
title: "Forrás-előnézet — technical architecture"
template: arch-epic
label: "Epic Technical Design"
version: 1.3.0
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
status: final
created: "2026-12-24"
updated: "2026-12-25"
parent: "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md"
sources:
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-source-preview/prd-epic-source-preview.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-source-preview/epic-source-preview.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-alternating-existence/prd-epic-alternating-existence.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-resolution-increase/prd-epic-resolution-increase.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-colors/prd-epic-colors.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/glossary.md"
  - "_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md"
  - "src/emission.h"
  - "src/emission.cpp"
  - "src/space-view.h"
  - "src/space-view.cpp"
  - "src/run-controls.h"
  - "src/run-controls.cpp"
  - "src/main.cpp"
  - "src/config.toml"
  - "src/space-view-test.cpp"
---

# Forrás-előnézet — technical architecture

Status: accepted by the author on 2026-12-24 and revised on 2026-12-25 for the
held `t = 10` endpoint, the settled emission-impulse model and the approved
10-color / 5-reciprocal-pair palette, aligning with the current final PRDs
(CAP-8 v1.3.0, CAP-9 v1.3.0, CAP-10 v1.2.0) and UX companions
([alternating existence](../ux-alternating-existence.md) v1.3.0,
[resolution increase](../ux-resolution-increase.md) v1.2.0,
[colors](../ux-colors.md) v1.3.0 and
[source preview](../ux-source-preview.md) v1.6.0). The PRD resolved OQ-3 and
OQ-4 on 2026-12-25: at the held endpoint the toggle starts a new run from
`t = 0` with retained AV and view, closes the popup, and hides the preview,
while accepted AV changes recompute the source and waves at unchanged `t = 10`
without resuming and keep the preview hidden. That note adds the technical
seam contracts for the
[source-preview PRD](../prd-epic-source-preview/prd-epic-source-preview.md)
and [UX companion](../ux-source-preview.md). It changes no finished plan,
ticket, or PRD. Reaching `t = 10` simulation time units stops and holds the
run at `t = 10` with the jelenpont and emitted léthullámok frozen there; it
does not reset to `t = 0`. The later popup-lifetime decision in the [epic
Notes](../tickets/epic-source-preview/epic-source-preview.md#notes) supersedes
the PRD's older wording that the popup remains open across Stop, pause, and
resume; the [UX companion](../ux-source-preview.md) reflects that decision.

Revised on 2026-12-25 (v1.2.0, refined in v1.3.0) for the author decision of
the same date that promoted **CAP-8 váltott létezés (alternating existence)**,
**CAP-9 felbontásnövelés (resolution increase)** and **CAP-10 színek (colors)**
to active development:

- PRDs: [alternating existence](../prd-epic-alternating-existence/prd-epic-alternating-existence.md)
  (v1.3.0), [resolution increase](../prd-epic-resolution-increase/prd-epic-resolution-increase.md)
  (v1.3.0), [colors](../prd-epic-colors/prd-epic-colors.md) (v1.2.0);
- UX companions: [alternating existence](../ux-alternating-existence.md)
  (v1.3.0), [resolution increase](../ux-resolution-increase.md) (v1.2.0),
  [colors](../ux-colors.md) (v1.3.0), and updated
  [source preview](../ux-source-preview.md) (v1.6.0);
- glossary: [glossary](../glossary.md) now defines **kiáradási impulzus**
  and **kiáradási impulzushatár**.

This document is the single architecture contract for the source-preview epic
and the three new capabilities because no parent architecture spine exists and
all four share the same geometry, frame clock, session state and overlay
surfaces. It records the contracts so the four epics and their stories cannot
invent conflicting cadences, schedules, colors, popups or configuration
parsing. This revision (v1.3.0) records the final 2026-12-25 author decisions
and supersedes earlier wording for:

- the one-shell-per-integer-time cadence and pre-impulse geometry
  (generalized by CAP-9's `k/N` cadence at resolution N, the thickness-1
  **kiáradási impulzus** `[a, a + 1]` with integer **kiáradási impulzushatár**
  at 0, 1, 2, … shared by adjacent impulses, the fixed 1/1 visible and
  complementary phase stretches, the N-part subdivision and N+1-sphere
  impulse representation at `a + j/N`, and the displayed counts `5(N+1)` vs
  `10N`); non-1 configured phase durations disable alternating existence
  under the fallback;
- the fixed turquoise `#40E0D0` shell/point/preview color and earlier palette
  model (CAP-10 now assigns the approved fixed 10-color / 5-reciprocal-pair
  palette: Turquoise `#40E0D0` ↔ Coral `#FF5263`, Sky blue `#17C4FE` ↔ Orange
  `#FF6C05`, Azure `#1D8DFF` ↔ Amber `#E8C122`, Violet `#BD62FE` ↔ Lime
  `#C5F716`, Rose `#F852B4` ↔ Mint `#39EF90`; `#40E0D0` remains only the
  default chosen color, paired with `#FF5263`);
- earlier displayed-subset wording that showed fewer than all N+1 spheres
  per visible impulse: with alternating existence enabled and complementary
  display disabled, all N+1 spheres of each visible impulse render in the
  chosen color (`5(N+1)` at `t = 10`); with complementary display enabled, all
  `10N` render and each shared impulse-boundary sphere renders once in the
  starting-impulse color;
- the fixed 256 × 100 px source-preview popup and 272 × 264 px minimum view
  (now 244 × 184 px with a 2 × 5 color control and 28 px swatches, minimum
  view 260 × 432 px; CAP-9 adds the separate 244 × 136 px resolution popup);
- the source-preview "right-click does nothing" note (right-click in the
  space view now opens CAP-9's separate global resolution popup).

Completed tickets, plans and historical artifacts remain historical records
and are not rewritten by this note.

## Context and inherited spine

This architecture turns the driving requirements of the
[source-preview PRD](../prd-epic-source-preview/prd-epic-source-preview.md)
into one moving jelenpont (current point, also called the forrás), a session
AV, a clickable source popup with a t = 0 preview, pause plus retroactive
recalculation, and a held `t = 10` endpoint. It inherits distance-as-delay
(`INV-3`), fixed run length (`INV-4`), viewer control (`INV-5`), and the
amended moving-first-point rule (`INV-2`). The PRD supersedes the fixed-origin
clauses of the point-emission and run-control histories and their indicator
semantics; the earlier supersession of run-control final-frame retention is
withdrawn because the held endpoint keeps the exact `t = 10` frame visible.
Those historical artifacts stay read-only.

This revision adds three capability scopes in the same initiative:

- **CAP-8 váltott létezés (alternating existence):** startup-configured
  fixed 1/1 visible and imperceptible emission phase stretches, the
  thickness-1 **kiáradási impulzus** `[a, a + 1]` with integer shared
  **kiáradási impulzushatár**, routing of every resolution-cadence emission
  by its emission time, visible gaps from omitted complementary impulse
  interiors, an optional complementary manifestation display with
  shared-boundary color precedence, retained full emitted shell set, and
  state interactions with the existing run lifecycle and source preview. It
  adds no viewer-facing controls.
- **CAP-9 felbontásnövelés (resolution increase):** a global, color-independent
  integer resolution level N (offered levels 2, 5 and 10, shipped default 2,
  baseline level 1 fallback) with emission times `k/N`, N-part subdivision
  of each thickness-1 impulse into N intervals and N+1 spheres at `a + j/N`,
  fractional geometry, `10N` positive-radius emitted shells at `t = 10`
  counting shared boundaries once, retention and recomputation of the full
  emitted set, and a right-click global resolution popup.
- **CAP-10 színek (colors):** a fixed built-in palette of 10 colors in five
  reciprocal complementary pairs, a per-point session chosen color plus paired
  complementary color, a phase-linked jelenpont color, visible-impulse and
  complementary-impulse shell colors with shared-boundary color precedence, a
  a 2 × 5 palette color control on the source-preview popup, and chosen-color
  preview circles at 65% opacity. It adds no config key and never persists
  colors.

No parent architecture spine exists. This note sets the compact model and the
`AD-1`–`AD-11` contracts below. Ownership between the capabilities is fixed:

| Concern | Owning capability | Contract summary |
| --- | --- | --- |
| Cadence `N` emissions per simulation time unit at `k/N`; N-part subdivision of each thickness-1 impulse into N intervals and N+1 spheres at `a + j/N`; fractional emission geometry; full emitted `10N` positive-radius set at `t = 10` counting shared boundaries once; retention and full recompute on AV/resolution changes; right-click global resolution popup; resolution config key | CAP-9 | Pure geometry derivation parameterized by `(frame, AV, N)`; one global session resolution; baseline 1 only as fallback; resolution is color-independent and never changes the alternating schedule/routing. |
| Thickness-1 kiáradási impulzus `[a, a + 1]` and integer shared kiáradási impulzushatár at 0, 1, 2, …; fixed 1/1 visible/complementary phase stretches (non-1 durations disable alternating existence under the fallback); visible/imperceptible impulse assignment and routing of every `k/N` emission; visible gaps; complementary display mode and shared-boundary boundary rules; rendered subset `5(N+1)` vs `10N`; alternating-existence and complementary-display config keys | CAP-8 | Pure phase function and routing/display overlay over the CAP-9 emitted set; no cadence change; no viewer UI; full emitted set retained across both destinations. |
| Fixed 10-color palette in five reciprocal pairs; paired complementary color; session-only chosen/complementary state; source-preview 2 × 5 color control; phase-linked jelenpont color; visible/complementary impulse-sphere colors and shared-boundary starting-impulse color precedence; preview-circle color | CAP-10 | Pure color-role resolver over impulse phase/category and shared-boundary precedence; palette values and pair table owned by `ux-colors.md` v1.3.0; immediate all-phase application without simulation-state change; no config key. |
| Source-preview popup, AV controls, preview visibility, control bar, held endpoint, hit target, base shell/point appearance and lighting, frame-handling modes, `frame_handling`/`preview_count` config keys | Foundation (source-preview, point-emission, run-control, space-view) | Preserved behavior; extended geometrically by CAP-9's N+1-sphere impulse representation, filtered/routed by CAP-8, colored by CAP-10, and hosted with CAP-9's separate overlay. |

## Codebase grounding

- `src/emission.h` and `src/emission.cpp` hold `simulationGeometry(frame, av)`
  with radii in simulation world units, `FrameSchedule` with the Drop and
  Slowdown policies, and `EmissionClock` owning `RunPhase { Stopped, Running,
  Paused, Held }`, accumulated running elapsed, and `phaseChanged`. The current
  geometry derives one emitted shell per integer simulation time unit
  (`emission = frame / 60`, radius `t - emission`, center `av * emission`) and
  has no resolution parameter, no fractional emission times, no thickness-1
  impulse/shared-boundary model or N+1-sphere representation, no alternating
  schedule/routing, and no color fields. `EmissionClock` already transitions
  `Running -> Held` at `finalFrame = 600` through `hold()` without the Stop
  reset path; `toggle()` starts a new run from `Stopped` or `Held`. The
  existing `readFrameHandling` and `readPreviewCount` parse `src/config.toml`
  independently with their own fallbacks; there is no resolution or
  alternating-existence parser yet.
- `src/space-view.h` and `src/space-view.cpp` host the source popup and AV
  controls, project the moving source and displaced waves with one
  `60 * 2^log2Zoom / devicePixelRatio` logical world scale, render
  every positive-radius wave at its own center, draw the preview only while
  `Stopped` at frame 0, and arbitrate source click versus orbit drag using
  Qt's drag threshold. The current popup is a 256 × 100 px `SourcePopup` with
  only the AV slider and number field; `minimumPreviewViewSize()` is
  272 × 264 px. Colors are hardcoded turquoise `#40E0D0` for shells (alpha
  0.2), the jelenpont radial gradient, and preview circles (alpha 166 ≈ 65%).
  The shell shading cache is keyed only by orientation and AV (not color), so
  it must include color in its key/invalidations once CAP-10 is added. Mouse
  press handles only the left button (right-click currently does nothing or
  falls through); the event filter handles only the single source popup's
  Escape/outside-click closure. `SpaceView::setPhase` leaves the source popup
  open on an automatic `Running -> Held` transition but closes it on other
  phase changes; a second overlay and unified overlay arbitration do not exist
  yet.
- `src/run-controls.cpp` binds the Play/Pause toggle and separate Stop,
  deriving icon, outline, and accessible name from `RunPhase`, including the
  `Held`/"Play" state. Its behavior must stay unchanged while both popups are
  open (run-control clicks close both as outside clicks without swallowing
  the action).
- `src/main.cpp` wires `SpaceView`, `EmissionClock`, and `RunControls` and
  sets the view's minimum size from `SpaceView::minimumPreviewViewSize()`.
  Startup must also load the new resolution and alternating-existence keys
  independently and own the session resolution/color state.
- `src/config.toml` currently carries only independent `frame_handling` and
  `preview_count` keys, each parsed with its own fallback. The shipped target
  adds `resolution`, `alternating_existence`, `visible_phase_duration`,
  `imperceptible_phase_duration` and `complementary_display` with the defaults
  recorded under AD-10.
- `src/space-view-test.cpp` contains tests bound to the integer emission
  cadence, the single popup geometry, and fixed turquoise rendering; those
  tests are adapted during implementation, while historical plans and tickets
  stay untouched.

## Story seam contracts

### Simulation geometry and resolution cadence (CAP-9)

Use one pure derivation from `(frame, AV, N)` instead of accumulating wave
state. Emanation is the fundamental measure of simulation time: `t` is
measured in simulation time units, with 60 frames per unit. One simulation
distance unit is one simulation-space world unit, and a wave expands by one
distance unit per simulation time unit. The contained run is
`0 <= frame <= 600`, `finalFrame = 600`, `t = frame / 60 ∈ [0, 10]`.

- **Resolution level:** the effective global level is an integer `N >= 1`.
  The offered selectable levels are exactly `N ∈ {2, 5, 10}` (maximum 10);
  shipped `src/config.toml` default is `2`. Baseline `N = 1` is the
  existing-behavior baseline and the missing/invalid-value fallback, not an
  offered selectable level. `N` is global for all sources; there is no
  per-source resolution.
- **Emission impulse and shared boundaries:** a léthullám has thickness 1
  simulation time unit. A **kiáradási impulzus** (emission impulse) is a
  1-simulation-time-unit-thick emission unit spanning `[a, a + 1]` for integer
  `a`; **kiáradási impulzushatár** (emission impulse boundaries) lie at integer
  simulation times `0, 1, 2, …` and are shared by the two adjacent impulses.
  At resolution level `N`, one impulse is divided into `N` intervals and
  represented by `N + 1` spheres at emission times `a + j / N`
  (`j = 0, …, N`): the outer boundary at `a` (earlier emission time, larger
  radius `t - a`), `N - 1` interior spheres ordered between them, and the inner
  boundary at `a + 1` (later emission time, smaller radius `t - (a + 1)`). At
  `N = 2` one impulse has three spheres at `a`, `a + 0.5`, `a + 1`; at baseline
  fallback `N = 1` it has its two boundary spheres. Each emission at `a + j/N`
  belongs to its impulse, while every integer boundary sphere is shared by the
  impulse ending there and the impulse starting there and is counted once.
- **Emission times:** at resolution level `N`, emissions occur at simulation
  times `e_k = k / N` for integer `k = 0, 1, 2, ...`. At frame `frame` the
  emitted indices are `k` with `0 <= k` and `60 * k <= N * frame`; the
  positive-radius set is the subset with `60 * k < N * frame`. Use exact
  integer/rational comparison for membership and boundary tests rather than
  approximate floating-point tolerances. The emission at the current instant
  has radius 0 and is not displayed. The impulse thickness/boundary model and
  the N+1-sphere representation are pure geometry over this same emission set
  and never change the cadence.
- **Position, centers and radii:** the source position is
  `P(t) = (AV * t, 0, 0)`. Each shell emitted at `e_k` starts at the source's
  position at that time and stays centered there: `C_k = (AV * e_k, 0, 0) =
  (AV * k / N, 0, 0)`. Its radius at simulation time `t` is
  `R_k(t) = t - e_k = t - k / N`, expanding at one distance unit per
  simulation time unit independently of `N`, AV, alternating phase and
  elapsed real time. Within impulse `[a, a + 1]`, the outer boundary at `a`
  has the larger radius `t - a`, the inner boundary at `a + 1` the smaller
  radius `t - (a + 1)`, and the interior spheres at `a + j/N` lie ordered
  between them. `C_k` and `R_k` are world-space quantities; AV never changes
  `R_k`.
- **Full emitted set at `t = 10`:** emissions satisfying `e_k < 10` are
  `k = 0 .. 10N - 1`, so the full emitted positive-radius set at the held
  endpoint contains always exactly `10N` shells counting each shared impulse
  boundary once: `C_k = (AV * k / N, 0, 0)` and `R_k = 10 - k / N` (radii from
  10 down to `1/N`). The `k = 10N` emission at `e = 10` has radius 0 and is
  outside the positive-radius set. Baseline `N = 1` gives exactly ten shells,
  matching existing behavior; offered levels 2, 5 and 10 give 20, 50 and 100
  shells.
- **Event horizon and integer-time subset:** the `k = 0` shell emitted at
  `t = 0` is the eseményhorizont with center at the origin and radius `t`
  (radius 10 at `t = 10`). For every `N`, the integer-time shells
  `k = mN` (`e_k = m`) are the shared kiáradási impulzushatár spheres and have
  the same centers `(AV * m, 0, 0)` and radii `t - m` as the existing baseline
  family, so integer-time boundary behavior is a subset at every level.
- **Retention and full recomputation:** the full emitted set at the current
  `t` and current `N` is derived purely from `(frame, AV, N)` and retained
  conceptually across the run; any AV or resolution change recomputes the
  whole set from `t = 0` at the unchanged frame and phase, including while
  `Held` at `t = 10` (full `10N` set recomputed, no new emission).
- **Displayed set:** the rendered subset is selected from the full positive-
  radius emitted set by the CAP-8 impulse routing and complementary-display
  rules below. When alternating existence is disabled, all `10N` emitted
  positive-radius shells are displayed in the chosen color (continuous
  visible-impulse emission, no complementary category). When alternating
  existence is enabled and complementary display is enabled, all `10N`
  emitted positive-radius shells are displayed: `5N` visible-category spheres
  in the chosen color plus `5N` complementary-category spheres in the paired
  complementary color, with each shared boundary sphere counted and rendered
  once in the category color of the impulse starting there. When alternating
  existence is enabled and complementary display is disabled, all `N + 1`
  spheres of each of the five visible impulses render in the chosen color
  (outer boundary, interior spheres and inner boundary, shared boundary
  spheres included as boundaries of adjacent visible impulses), complementary
  impulse interior spheres are omitted, and the displayed count at `t = 10` is
  therefore `5(N + 1)` — 15 at `N = 2`, 30 at `N = 5`, 55 at `N = 10`, and 10
  at baseline fallback `N = 1` — against the full emitted count of `10N`.
  "Kikapcsolt megjelenítés" means complementary display disabled only; there
  is no separate display case.
- **AV forms:** `P(t) = (AV * t, 0, 0)` at every level; AV 0 keeps the source
  at the origin and the displayed form symmetric; AV 0.5 compresses centers
  toward `+x`; AV 1 makes the source ride the event horizon (`P(10) = (10, 0,
  0)` coincides with every shell's forward edge at `t = 10`); above 1 the
  centers outrun expansion into a conical form. Resolution never moves the
  source or alters these ratios for the displayed subset.
- **Stopped initial state:** at frame 0 (`t = 0`), `k = 0` has radius 0 and
  no positive-radius emitted shell exists, so the stopped initial state has
  the source at the origin and no emitted waves. Only startup and Stop
  produce that state. The preview circles are a separate render-only overlay,
  never entries in the emitted set.
- **Held `t = 10` endpoint:** `frame = 600`, phase `Held`. The source is at
  `P(10) = (10 * AV, 0, 0)`, and the `10N` positive-radius shells are frozen
  at their `t = 10` centers and radii (the zero-radius boundary at `t = 10`
  is not displayed). Reaching `t = 10` stops the timer and enters `Held`
  instead of the reset path; it is not the stopped frame-0 state.
- **No automatic density reduction:** the simulation never lowers the
  effective `N`, drops a shell, or alters density automatically based on
  rendering load. Resolution changes only through startup configuration or an
  explicit viewer selection in the resolution popup.

**Pixel convention:** retain the current shell's initial size where
possible: at device pixel ratio `d`, use `S = 60 * 2^log2Zoom` physical pixels
per world unit, or `S / d` Qt logical pixels per world unit. The number 60 is
an implementation baseline, not an independent requirement. Apply this one
scale to source positions, all shell centers and all shell radii at every
resolution level. Project into logical widget coordinates for mouse hit tests,
popup placement, and widget painting; convert to physical pixels only at a
physical-pixel rendering boundary, using the current `d` exactly once. Keep
intermediate coordinates fractional until rasterization. For example, the
logical radius is `R_k * S / d` and the logical projected center comes from
the same world-to-view transform and `S / d`. The point's existing
six-physical-pixel diameter is independent of the world scale. Recompute the
mapping when the device pixel ratio, viewport, zoom or resolution changes.

At AV 1 the source and each shell's forward edge coincide in world space at
their emission-relative radius; the same projection keeps them coincident on
screen at any zoom and device pixel ratio. The scene light remains fixed in
world space. Compute each shell's diffuse light direction from its own center
toward that light and transform it to view space; a cached shading image is
reusable only when its lighting inputs and shell color match. Preserve the
existing diffuse appearance without specular highlights or artificial rim
lighting.

For the bounded run, render every routing-eligible emitted shell with
positive radius at its own projected center. At the held `t = 10` endpoint,
render the source at its projected `P(10)` position and every displayed shell
at its `t = 10` center and radius, including after AV or resolution changes
there. Do not apply the current optimization that assumes concentric shells
and discards inner layers after outer layers cover them. Keep projected
surfaces visible when their outlines leave the viewport. Consider a new
optimization only if a measured performance problem warrants one, and verify
that it preserves the image and displayed shell set.

### Alternating existence schedule and routing (CAP-8)

The alternating schedule is a pure function of simulation time only,
independent of AV, resolution level, frame rate, frame-handling mode and
elapsed real time.

- **Effective settings:** alternating existence is enabled only when the
  startup setting `alternating_existence` is a valid `true` AND both phase
  durations `visible_phase_duration` and `imperceptible_phase_duration` are
  each exactly `1` simulation time unit (the fixed 1/1 visible and
  complementary phase stretches; missing, invalid or any non-1 value disables
  alternating existence under the fallback). Otherwise alternating existence
  is disabled and every emitted positive-radius shell renders in the visible
  space at the current resolution level in the chosen color. Complementary
  display renders complementary shells only when alternating existence is
  enabled AND `complementary_display` is a valid `true`; when alternating
  existence is disabled or complementary display is disabled, no complementary
  shell renders anywhere. "Kikapcsolt megjelenítés" means complementary display
  disabled only; there is no separate display case. Both settings are read
  only at startup; there are no runtime alternating controls.
- **Impulse model and fixed 1/1 schedule:** a léthullám has thickness 1
  simulation time unit; a **kiáradási impulzus** spans `[a, a + 1]` and
  integer **kiáradási impulzushatár** lie at `0, 1, 2, …`, shared by adjacent
  impulses. Starting at `t = 0`, visible and complementary impulses alternate
  every simulation time unit: `[0,1]` visible, `[1,2]` complementary,
  `[2,3]` visible, and so on, so visible impulses are `[0,1]`, `[2,3]`,
  `[4,5]`, `[6,7]`, `[8,9]` and complementary impulses are `[1,2]`, `[3,4]`,
  `[5,6]`, `[7,8]`, `[9,10]` over the ten-unit run. At resolution `N` each
  impulse is divided into `N` intervals and represented by `N + 1` spheres at
  `a + j/N` (`j = 0, …, N`): outer boundary at `a` (earlier, larger radius),
  `N - 1` interior spheres, inner boundary at `a + 1` (later, smaller radius);
  `N = 2` gives three spheres at `a`, `a + 0.5`, `a + 1`. The impulse
  boundaries coincide with the phase boundaries.
- **Phase function:** for simulation time `t >= 0`, let `a = floor(t)` and
  `u = t - a` (`0 <= u < 1`). The phase is **visible** iff `a` is even
  (`0 <= u < 1` of the visible impulse `[a, a + 1]`), and **imperceptible**
  iff `a` is odd (of the complementary impulse `[a, a + 1]`). The first
  impulse/phase starts visible at `t = 0`. Integer phases are half-open in
  this direction so an emission time exactly on a boundary belongs to the
  impulse/phase that **starts** at that time: `t = 1` starts complementary
  impulse `[1,2]`, `t = 2` starts visible impulse `[2,3]`. Evaluate boundary
  cases deterministically (exact/rational comparison of `k/N`, or an
  equivalent consistent integer test on `a = floor(e_k)`) so both timing
  modes, device pixel ratios and zoom levels route identically.
- **Routing of every emission:** every emitted index `k` at its emission time
  `e_k = k / N` is routed by its impulse phase to the visible space (visible
  impulse) or the imperceptible space (complementary impulse). Routing applies
  at every resolution level `N` including baseline 1 and offered 2, 5, 10, and
  never changes the cadence, emission times, centers or radii. Every emission
  at `a + j/N` belongs to its impulse; a shared integer boundary sphere belongs
  to both adjacent impulses and is counted once. A phase containing no
  emission time at the current `N` still advances the schedule and neither
  adds nor removes emissions.
- **Visible gaps and displayed set:** with alternating existence enabled and
  complementary display disabled, all `N + 1` spheres of every visible
  impulse — outer boundary, interior spheres and inner boundary — render in
  the chosen color, while every complementary impulse interior sphere is
  omitted. Shared boundary spheres at complementary impulse edges render once
  in the chosen color as boundaries of adjacent visible impulses. At `t = 10`
  the five visible impulses render `5(N + 1)` positive-radius spheres (15 at
  `N = 2`, 30 at `N = 5`, 55 at `N = 10`, 10 at baseline fallback `N = 1`)
  against the full emitted set of `10N`. Already emitted visible-impulse
  spheres keep expanding at the normal rate through both phases; they do not
  fade, freeze, or lose opacity. Gaps are represented only by the absence of
  newly rendered visible-impulse shells (omitted complementary impulse
  interior spheres): no placeholder, ghost shell, gap marker, phase label,
  badge or HUD is drawn.
- **Jelenpont presence:** in both phases the jelenpont remains the inherited
  solid 6-physical-pixel sphere, visible, clickable with its 24 × 24 logical-
  pixel hit target and pointing-hand cursor, and moving at `P(t) = (AV * t,
  0, 0)` regardless of phase. Pause, hold, AV recalculation, resolution
  changes and color selections keep it visible and clickable. Its CAP-10
  phase-linked color shows the chosen color during visible impulses (or when
  alternating existence is disabled) and the paired complementary color during
  complementary impulses when alternating existence is enabled, switching
  crisply at each integer impulse/phase boundary to the color of the impulse
  starting there. No phase affordance other than that color is added.
- **Complementary manifestation display:** when alternating existence and
  complementary display are both enabled, every visible and complementary
  impulse renders beside the other, each impulse with its `N + 1` spheres at
  `a + j/N` and each shared impulse-boundary sphere rendered once in the
  category color of the impulse that **starts** at that boundary (a visible
  impulse's outer boundary chosen; its inner boundary shared with the next
  complementary impulse rendered paired complementary; a complementary
  impulse's inner boundary shared with the next visible impulse rendered
  chosen), while each interior sphere renders in its own impulse's color. At
  `t = 10` all `10N` positive-radius spheres render (`5N` visible-category
  chosen plus `5N` complementary-category paired complementary). Complementary
  impulse spheres use the same centers, radii, expansion, thin 20%-opaque
  translucent spherical shell surface and per-shell-center diffuse lighting as
  visible-impulse spheres. Only the CAP-10 paired complementary color
  distinguishes them; there is no outline-only styling, pattern, glow,
  opacity, thickness, brightness or size difference. When complementary
  display is disabled or alternating existence is disabled, no complementary
  impulse sphere renders (with complementary display disabled both boundaries
  of each visible impulse render chosen, no complementary-colored boundary
  renders, and complementary impulse interiors stay omitted), while the
  jelenpont still shows its paired complementary phase color during
  complementary impulses when alternating is enabled.
- **Impulse boundary precedence:** a shared boundary sphere at an integer
  emission time belongs to both adjacent impulses and renders once; with
  complementary display enabled its color follows the impulse that starts at
  that boundary, and with complementary display disabled it renders chosen as a
  boundary of an adjacent visible impulse. The jelenpont updates at the same
  simulation boundary to the starting impulse's category color without
  altering the emission schedule, impulse boundaries, resolution cadence,
  geometry, AV, run phase or color pairing.
- **Source preview:** the `t = 0` source preview remains the existing
  continuous configured circle set (3–5 circles, default 4; count from
  `preview_count`) drawn in the CAP-10 chosen color at 65% opacity. It is
  independent of alternating impulses and resolution level, updates immediately
  on AV changes while stopped, excludes the paired complementary color and
  complementary impulse waves even when complementary display is enabled, and
  keeps its existing visibility rules.
- **State behavior:**

| State / trigger | Alternating behavior |
| --- | --- |
| Stopped at `t = 0` (startup, after Stop) | Schedule positioned at the start of visible impulse `[0,1]`; no emitted shells; jelenpont at origin in the chosen color. |
| Running | Schedule advances with simulation time; every `k/N` emission belongs to its impulse and routes by its impulse phase; rendered subset follows the display rules (`5(N+1)` visible-impulse spheres vs all `10N`); jelenpont moves at AV and shows the current impulse-phase color. |
| Paused (`pillanatállj`) | Simulation time and current alternating impulse phase freeze; jelenpont and rendered shells keep frozen phase/category colors and frozen visible gaps; resume continues from the same time and phase (not from `t = 0` or visible start). |
| Held at `t = 10` | Frozen at `t = 10`; no new emission even after AV or resolution changes; full `10N` positive-radius emitted set retained (shared boundaries once); rendered set is all `10N` if alternating disabled or complementary enabled, else the `5(N+1)` visible-impulse spheres in the chosen color; jelenpont shows the phase color in effect at `t = 10` (with fixed 1/1 defaults the boundary `t = 10` starts visible impulse `[10,11]`, so chosen color). |
| AV change (any phase) | Simulation time, run phase and alternating emission phase stay unchanged; recompute jelenpont and full emitted set at current `N` from `t = 0`; rendered routing-eligible subset updates; phase color unchanged because the phase did not change. |
| Resolution change (any phase) | Simulation time, run phase, alternating impulse phase and integer impulse boundaries stay unchanged; same schedule and routing rules apply at the new `N`; full emitted set recomputed from `t = 0` at new `N`; routing-eligible subset displayed immediately; no new emission while held; CAP-10 colors and phase color unchanged. |
| New run from stopped or held | Restarts from `t = 0` at the start of a visible phase; clears prior emitted set; preview hides immediately; retained AV, colors, resolution and view. |
| Stop (any phase) | Resets to `t = 0`; clears the full emitted shell set across visible and imperceptible spaces; restarts the schedule with a visible phase at `t = 0`; retains AV, colors, resolution, camera and zoom; preview restored. |
| Frame-handling Drop/Slowdown | Both derive the schedule and cadence only from simulation time; the same displayed simulation time shows the same routing and geometry; the exact held `t = 10` state is displayed and held in both. |
| Config edit while running | No effect on current session; next start reads `src/config.toml` again. CAP-8 never writes the config file. |

### Color model (CAP-10)

Colors are presentation only. They are owned for the one existing point (its
forrás/jelenpont and léthullámok) and prepared for future per-point ownership
(CAP-6); this epic adds no second point or point selector.

- **Palette and pairs:** the palette is a fixed built-in table of **10**
  mutually distinguishable colors arranged as **five reciprocal
  complementary pairs** (2 × 5 pair-column ordering: top row the first
  members, bottom row the paired complementary members, each column one
  pair). Exact palette values, names, hex codes, pair mappings, default pair
  and background-contrast validation are owned by the
  [CAP-10 UX companion](../ux-colors.md#fixed-palette-and-complementary-pairs)
  (v1.3.0) and mirrored by one palette definition in code; this architecture
  adds no alternate table:

| Pair | Top-row color | Hex | Bottom-row paired complementary color | Hex | Notes |
| --- | --- | --- | --- | --- | --- |
| 1 | Turquoise | `#40E0D0` | Coral | `#FF5263` | Default chosen and default paired complementary color. |
| 2 | Sky blue | `#17C4FE` | Orange | `#FF6C05` | Vivid sky blue ↔ vivid orange. |
| 3 | Azure | `#1D8DFF` | Amber | `#E8C122` | Vivid azure blue ↔ golden yellow. |
| 4 | Violet | `#BD62FE` | Lime | `#C5F716` | Vivid violet ↔ bright lime. |
| 5 | Rose | `#F852B4` | Mint | `#39EF90` | Vivid pink-rose ↔ mint green. |

  Pairing is reciprocal: selecting either member chooses that color and
  derives its partner as the paired complementary color. The default chosen
  color is Turquoise `#40E0D0`; its paired complementary color (the default
  complementary color) is Coral `#FF5263`. The palette was checked against the
  `#03050C` background: full-solid contrast ranges from 6.1:1 (Azure) to
  16.2:1 (Lime); the 20%-opacity composite ranges from 1.24:1 to 1.57:1 at
  full diffuse light and 1.11:1 to 1.26:1 at the darkest diffuse shading
  factor (`0.64`). The minimum CIELAB ΔE76 between any two palette colors is
  43.2 at full color (Turquoise ↔ Mint) and 11.1 at the 20% composite
  (Turquoise ↔ Sky blue). Simulated protanopia, deuteranopia and tritanopia
  (Machado severity 1.0) minima are 10.1, 9.1 and 6.8 respectively. Every
  palette color and pair is distinct, approximately 180° apart in hue family,
  and visible against `#03050C` at point size and under the 20%-opaque shell
  appearance. Selection is never communicated by hue alone: the selected
  swatch uses a check badge plus white inset outline and exposes its checked
  state and color/pair names to assistive technology. Only palette entries
  are accepted; there is no custom color entry, picker, text input or palette
  editing. An invalid or missing internal selection falls back to Turquoise
  `#40E0D0` + Coral `#FF5263`.
- **Session color state:** one session-only color state holds the chosen
  palette entry for the point; the paired complementary color is derived from
  the palette pair table. It is initialized to the default pair at every
  application start, retained across popup close/reopen, Stop, pause, resume,
  the held `t = 10` endpoint, new runs and resolution changes, and never
  persisted across restarts. CAP-10 adds no `src/config.toml` key, reads no
  config key for colors and never writes `src/config.toml`.
- **Jelenpont phase color:** the jelenpont displays the chosen color during
  visible impulses or whenever alternating existence is disabled, and the
  paired complementary color during complementary impulses when alternating
  existence is enabled (even when complementary display is disabled). The
  color follows the impulse phase at simulation time `t` and switches crisply
  at integer **kiáradási impulzushatár** boundaries to the color of the
  impulse starting there — no blend, fade, flash, glow or scale animation by
  default; the optional author screenshot follow-up cannot weaken
  impulse-boundary timing, size or lighting. Paused and held states keep the
  frozen impulse phase's color. It always renders as the inherited solid
  6-physical-pixel sphere with diffuse lighting, independent of zoom, in every
  phase and state; the hit target and click behavior never depend on color or
  phase.
- **Shell colors:** every rendered visible-impulse sphere uses the chosen
  color; every rendered complementary-impulse sphere uses the paired
  complementary color. With complementary display enabled, each shared
  integer impulse-boundary sphere renders once in the category color of the
  impulse starting there and each interior sphere in its own impulse's color
  (a visible impulse's outer boundary is chosen while its inner boundary
  shared with the next complementary impulse already renders paired
  complementary; a complementary impulse's inner boundary shared with the next
  visible impulse renders chosen). With complementary display disabled, both
  boundaries of every visible impulse — including its inner boundary — render
  in the chosen color, complementary impulse interior spheres are omitted, and
  no complementary-colored boundary renders. Both categories use the identical
  thin, 20%-opaque translucent spherical shell surface, geometry, centers,
  radii, expansion and diffuse lighting from the fixed scene light computed
  from each shell's own center; color is their only distinction. Rendered
  counts at `t = 10`: `5(N + 1)` visible-impulse spheres in the chosen color
  when alternating existence is enabled and complementary display is disabled
  (15/30/55 at `N = 2/5/10`; 10 at baseline fallback `N = 1`), all `10N` when
  alternating existence is disabled or complementary display is enabled (with
  both enabled, `5N` visible-category chosen plus `5N` complementary-category
  paired complementary, shared boundaries once by starting-impulse color).
- **Preview-circle color:** while visible at `t = 0` (stopped at frame 0), the
  configured preview circles are drawn in the chosen color at 65% opacity.
  They never use the paired complementary color or show complementary impulse
  spheres, and remain independent of alternating impulse phases and resolution
  level.
- **Unchanged visual elements:** view background `#03050C`, fixed scene light,
  control bar, popup panel chrome and text, slider fill/handle, focus borders
  and other interface colors are not driven by the point's palette colors;
  `accent-turquoise` stays an interface token only.
- **Immediate application:** selecting a palette swatch on the source-preview
  popup applies the new chosen and paired complementary colors immediately in
  stopped (`t = 0`), running, paused and held (`t = 10`) states, recoloring
  the jelenpont (current impulse-phase color from the new pair), all rendered
  visible-impulse and complementary-impulse spheres by category and
  shared-boundary starting-impulse precedence, and visible preview circles. It
  changes no simulation state: simulation time, run phase, alternating
  impulse phase, integer impulse boundaries, resolution level `N`, AV,
  source/wave positions, centers, radii, camera, zoom, preview visibility, and
  which shells are rendered vs gapped stay exactly unchanged. Selecting the
  already selected color is a no-op; rapid selections settle on the last
  selected pair.
- **Resolution independence:** resolution level and resolution changes never
  alter the chosen/complementary colors or the jelenpont's current
  impulse-phase color; a resolution change immediately colors the recomputed
  rendered subset by category and shared-boundary rule under the unchanged
  colors.
- **Rendering/caching:** the renderer resolves each drawn element's color by
  role/category and shared-boundary precedence from the current session pair
  and impulse phase; the shell shading cache key includes the shell color
  (and light direction) so color changes recompute shading immediately.
  Geometry, opacity and lighting model stay identical across colors, phases
  and resolution levels.

### Run state and frame clock

`EmissionClock` is the single owner of `RunPhase { Stopped, Running, Paused,
Held }`, frame, accumulated running elapsed, and the run transition signals.
`Stopped` is the initial state at frame 0 / `t = 0`; `Held` is the endpoint
state at `finalFrame = 600` / `t = 10`. `Held` is distinct from `Paused`: it
keeps the exact frame-600 image frozen, has no resume path, and its toggle
starts a new run rather than resuming. The clock accumulates elapsed time only
while `Running`. At the default pace, `t = 10` corresponds to 10 seconds of
real time; performance limitations can extend elapsed real time, and future
acceleration or slowdown can change it. Neither elapsed real time nor timing
mode changes the endpoint or distorts the geometry; geometry, resolution
cadence and alternating phases derive from frame/simulation time, never from
accumulated real time.

- `Stopped -> Running` and `Held -> Running` both start a fresh run at frame 0
  with a fresh schedule and zero accumulated elapsed, emit `runStarted` and
  `phaseChanged(Running)`, close open popups (source-preview and resolution),
  hide the preview immediately even at frame 0, and restart the alternating
  schedule with a visible phase at `t = 0`. Stopped-start retains AV, chosen
  color pair, session resolution, camera, and zoom; a new run from Held also
  retains them. Activating the toggle at Held is this new-run path, not
  resume.
- `Running -> Paused` stops the timer, adds the current running interval to
  the accumulated elapsed, freezes frame, elapsed and the current alternating
  emission phase, and keeps the current view state and colors. A Pause control
  click closes both open popups as an outside click. Repaints from camera or
  zoom while paused must not schedule or advance frames in either timing mode.
- `Paused -> Running` resumes from the frozen frame/time, accumulated elapsed
  and frozen alternating phase using the existing next deadline in both timing
  modes; pause wall time never counts as simulation time and it does not emit
  `runStarted`. A Resume control click closes open popups as an outside click.
- When `Running` reaches `finalFrame = 600`, the clock enters `Held` instead of
  the Stop reset path: it stops the running timer, ends accumulated-elapsed
  accumulation, leaves frame at 600, sets the view to frame 600, emits
  `phaseChanged(Held)`, and does not emit `runStarted`. It retains AV, chosen
  color pair, session resolution, camera, and zoom. The exact `t = 10` frame
  is displayed and stays frozen; elapsed overshoot beyond the endpoint never
  changes geometry or time.
  - In Drop mode, a tick whose elapsed time reaches or passes 10 seconds clamps
    frame to 600 and renders frame 600; the final frame is not skipped and is
    not replaced by a reset.
  - In Slowdown mode, frames advance one at a time to 600, and frame 600 is
    painted and retained; `framePainted`-driven scheduling runs only while
    `Running`, so no frame after 600 is scheduled and no reset occurs.
  - The automatic `Running -> Held` transition is not a click and does not
    close either open popup; both stay at their current fixed screen
    positions with AV, color and resolution controls active.
- `Held` stays at frame 600 / `t = 10` until Stop or a new run. Its timer is
  inactive and accumulated elapsed does not advance. Accepted AV or resolution
  changes recompute the source and full emitted shell set at frame 600 at the
  new AV/`N` without changing frame, elapsed, run phase, schedule, routing
  rules, alternating impulse phase, impulse boundaries or colors; the
  routing-eligible displayed set updates at the new geometry/N and no new
  emission occurs, and the run never resumes. Camera orbit and zoom remain
  usable and only reproject the fixed scene. Toggle starts a new run from
  frame 0 as above (there is no separate restart control); Pause does not
  apply to `Held`; Stop resets to `Stopped` frame 0.
- Stop from `Stopped`, `Running`, `Paused`, or `Held` uses one reset path: stop
  the timer, frame 0, a fresh schedule, zero accumulated elapsed, phase
  `Stopped`, and target view frame 0 with the source at the origin and no
  emitted waves, retaining AV, chosen color pair, session resolution, camera,
  and zoom. Resetting also restarts the alternating schedule at a visible
  phase (visible impulse `[0,1]`) at `t = 0` and clears both visible-space and
  imperceptible-space emitted sets. A Stop control click closes both open
  popups as an outside click, including when already stopped, paused, or held.
  The reset path restores the stopped `t = 0` preview with the retained AV and
  chosen color.
- Changing AV, resolution or color never changes phase, frame, schedule,
  elapsed, run phase or alternating impulse phase in any state, including
  `Held`. AV and resolution changes preserve colors, impulse boundaries and
  the schedule/routing rules; color selections preserve time, phase, impulse
  boundaries, resolution, AV and geometry. Both existing Drop and Slowdown
  policies remain in force, including `framePainted` waits only while
  `Running`.

`RunControls` binds its Play/Pause toggle to the clock's toggle transition and
keeps Stop separate. The toggle shows the pause icon iff `Running`; otherwise
it shows the play icon. The active-session outline is on the toggle while
`Running` or `Paused`, and on Stop while `Stopped` or `Held`. Accessible names
are "Play" when `Stopped` or `Held`, "Pause" when `Running`, "Resume" when
`Paused`, and "Stop" always. At `Held` the play icon/name means a new run
starts from `t = 0`. The clock exposes `RunPhase` so icon, outline, and
accessible name derive from one state. Styling follows the UX companion and
PRD. Stop, Pause, and Resume control clicks are outside clicks that close open
popups without swallowing the control action.

### Session state owners and preview

One in-memory session model owns three independent, never-persisted values
with single authoritative owners; controls render from them and send requests,
and no widget owns geometry, time, emission state, config or persistence:

- **AV:** initially 0, retained across Stop, the `t = 10` endpoint,
  pause/resume, resolution changes, color changes and new runs; never
  persisted or read from config. Accepts only finite values `>= 0`. The
  popup slider maps 0–5 in 0.05 steps and applies immediately; it represents
  values above 5 at its 5 maximum. The number field accepts finite values
  `>= 0`, including above 5, and applies on Enter. Invalid input leaves AV
  unchanged and restores the field to the authoritative value.
- **Resolution:** one global effective integer `N`, initialized at startup
  from validated `src/config.toml` (offered 2/5/10, shipped default 2,
  missing/invalid baseline 1). It changes only by selecting an offered level
  in the resolution popup and applies immediately at unchanged simulation
  time, run phase, alternating impulse phase, integer impulse boundaries,
  schedule/routing and AV, recomputing the full emitted set with the new
  N+1-sphere impulse representation and displaying the routing-eligible
  subset; it preserves colors and the jelenpont's current phase color. It is
  retained across Stop, pause, resume, held endpoint and new runs, never
  written to `src/config.toml`, and reset from config only at the next
  application start. Baseline 1 is never selectable and never auto-restored.
- **Color:** one chosen palette entry (from the fixed 10-color / five-pair
  definition in the CAP-10 UX companion v1.3.0) with its paired complementary
  color derived from the pair table; initially Turquoise `#40E0D0` + Coral
  `#FF5263`. Only valid palette entries are accepted; invalid/missing internal
  selections fall back to the default pair. It changes only through the
  source-preview popup's color control, applies immediately in all phases
  without changing simulation state, is retained as described under the color
  model, and never reads or writes config.

The preview is generated from the same continuous wave-family relation used
by emitted waves at the current AV and configured `preview_count`, drawn as a
miniature at the source in the chosen color at 65% opacity. It is visible only
when the phase is `Stopped` and frame is 0: hidden during `Running` even at
frame 0, during `Paused`, and throughout `Held` including after AV, resolution
or color changes at `t = 10`; it returns only when Stop returns to `Stopped`
at frame 0. The automatic `t = 10` endpoint never shows it. Its count comes
from `src/config.toml` (`3`–`5`, default `4`), parsed independently, read once
at startup; a missing or invalid preview value falls back to 4 without
affecting any other setting. It excludes the paired complementary color and
complementary impulse spheres and is independent of alternating impulses and
the resolution level.

### Source interaction, dual popups and input arbitration

`SpaceView` separates a click from an orbit drag: a left press within the
source's 24 × 24 logical-pixel hit target records a candidate; movement
reaching Qt's `QApplication::startDragDistance()` threshold becomes orbit drag
and cancels the click. A release within the hit target before reaching that
threshold is the source click. Use Qt logical coordinates for both distance
and hit testing. This author-selected Qt threshold matches the UX companion.
The hit target stays active in `Stopped`, `Running`, `Paused`, and `Held`,
including while either popup is open and in both alternating phases, and is
centered on the source's current projected position (including after AV
recomputation or at `t = 10`). Wheel zoom is unchanged. Popups are child
overlays that consume their own mouse events, so their controls never start an
orbit drag.

**Source-preview popup (extended with CAP-10 color control):**

- Fixed 244 × 184 px panel, 12 px padding, `surface-panel` `#171D2D`, 1 px
  `border-panel` `#38425A`, 8 px radius, no pointer arrow; it never resizes
  for color, state or resolution level. Contents: header 24 px with title
  "Forrás" and 24 × 24 px close control ("Close"); color label row 16 px with
  label "Szín" and non-interactive 30 × 14 px current-pair preview (two
  14 × 14 px rounded chips, 2 px gap: chosen color chip, paired complementary
  chip); palette 2 × 5 grid of 28 × 28 px swatches with 4 px radius and 4 px
  gaps, centered in the content width at columns starting x = 44, 76, 108,
  140, 172 (x = 44..200), top row Turquoise, Sky blue, Azure, Violet, Rose and
  bottom row Coral, Orange, Amber, Lime, Mint so each column is one reciprocal
  pair (exact order, pair mapping, hex values and swatch states owned by the
  [CAP-10 UX companion](../ux-colors.md#color-control-on-the-source-preview-popup));
  AV row 28 px with "AV" label, 122 px slider (0–5, 0.05 step, `#40E0D0`
  fill/handle), 64 × 28 px number field, and "0"/"5" endpoint labels. No
  Apply/OK button: a palette swatch applies the color pair immediately, slider
  drag applies AV live, Enter commits the number field. Swatch selected state
  shows a centered 14 px `#03050C` check badge with a 2 px white check mark
  plus a 1 px white inset outline (not hue alone); hover uses a 1 px white
  inset outline; keyboard focus uses a 2 px `#40E0D0` ring offset 1 px.
  Accessible roles: palette is an exclusive radio group named "Color" (label
  "Szín") with each swatch's color name as name ("Turquoise", "Sky blue",
  "Azure", "Violet", "Rose", "Coral", "Orange", "Amber", "Lime", "Mint") and
  its paired complementary color in the description; the current pair preview
  is non-focusable and decorative with the pair information available from the
  selected swatch and group description; tab order Close → palette (roving
  focus on the selected swatch) → AV slider → number field; opening does not
  auto-focus. Palette Left/Right move to the adjacent column in the same row
  with wrap, Up/Down move between the two paired swatches in the same column,
  Home/End move to the first/last column in the current row, and every arrow
  moves selection with focus and applies immediately; Space/Enter activates;
  right-click on a swatch or inside the color section is ignored by the
  palette and never opens the resolution popup.
- Opening computes the source's logical screen point from the current
  `(frame, AV, N, ...)` projection and places the popup 12 px from the
  24 × 24 hit target, preferring above the point (horizontally centered),
  otherwise below, then clamps the whole panel inside the viewport with an
  8 px inset. Store that opening position; source motion, camera orbit, zoom,
  AV/color/resolution recomputation never move the popup. At the held endpoint
  a closed popup uses the frozen recalculated `t = 10` projection; an
  already-open popup does not re-anchor. The hit target continues to follow
  the source's recomputed projection after AV changes and after orbit/zoom,
  while the popup stays at its stored position. On view resize clamp the
  current popup rectangle inside the 8 px inset and move it the minimum
  additional distance needed to keep the source hit target and run controls
  accessible (with the resolution popup avoidance priority in the combined
  rules below). If both cannot stay clear at the minimum view size, keep the
  run controls unobstructed and allow the source hit target to pass behind the
  popup so the controls remain clickable.
- Repeated source clicks keep the popup open at its current position (it does
  not re-anchor, close or resize). A source click when closed opens it. The
  close control, Escape (when this popup is the active/focused or most
  recently interacted open popup), a primary click outside both popups and the
  source hit target, and `runStarted` close it. Stop, Pause and Resume button
  clicks are outside clicks and close it; Play from `Stopped` or `Held` starts
  a new run and closes it through `runStarted`. The automatic `Running ->
  Held` transition alone leaves it open at its fixed position with AV and
  color controls active. Selecting a swatch inside the popup never closes,
  moves or resizes it, and an uncommitted number-field edit behaves per the
  existing blur/Enter/Escape rules (a swatch activation discards the edit and
  restores the applied AV without committing it). The popup sends AV/color
  requests to the session owners and renders their authoritative values.

**Resolution popup (CAP-9):**

- Separate fixed 244 × 136 px overlay, same panel tokens and 12 px padding;
  header 24 px with title "Felbontás" and 24 × 24 px close control ("Close");
  current-level row 18 px with label "Jelenlegi szint" and right-aligned
  readout showing `2`, `5`, `10` or `1 (alapértelmezés)` when baseline 1 is
  the fallback; segmented single-choice control of three 70 × 32 px segments
  "2", "5", "10" in fixed order with 5 px gaps; 12 px baseline helper
  "1 = alapértelmezés (nem választható)". No baseline "1" segment, slider,
  field, stepper, Apply button, per-source control, phase/time readout or
  tooltip. Selected segment shows a white check mark plus white inset
  outline; at baseline 1 no segment is checked; hover uses white inset
  outline; keyboard focus uses 2 px `#40E0D0` ring offset 1 px; all segments
  remain enabled in every state. Accessible roles: exclusive radio group named
  "Resolution" with options "Resolution 2/5/10" and checked state; current
  readout exposed as "Current resolution level" with baseline value
  "1, baseline fallback, not selectable"; tab order Close → Resolution group;
  arrow/Home/End moves and applies immediately; Space/Enter activates.
  Activating the already effective level is a no-op.
- Opens on a secondary (right) mouse button press in the space view viewport
  in any phase, including over the invisible source hit target, but not on
  either popup surface or the control bar. It never starts an orbit drag or
  changes camera orientation, simulation time, run phase, alternating phase,
  AV, colors, resolution value, preview visibility, or the source-preview
  popup. Anchor placement: horizontally centered on the click point, 12 px
  above the pointer preferred, 12 px below if above does not fit; clamp the
  whole panel inside the viewport with an 8 px inset. Avoidance preference
  among candidates: (1) always-visible control bar, (2) visible source-preview
  popup, (3) 24 × 24 source hit target; then prefer above, then below, then
  the candidate closest to the click. If no candidate avoids everything at the
  minimum view, keep the run controls unobstructed and clickable, avoid
  completely covering the source hit target or the other popup's header/close
  control when possible, and choose the least-overlap candidate closest to
  the click. A candidate is never placed outside the 8 px inset. Opening
  brings the resolution popup to the front of the popup z-order and does not
  auto-focus a segment or the close control, nor steal focus from a focused
  source-preview control. If it is already open, another in-viewport
  right-click leaves it open at its fixed position and value without
  re-anchoring, moving, resizing or toggling it. Right-click on either popup
  surface or the control bar is ignored completely (no open, move, close or
  value change).
- After opening the position is fixed; the popup never follows the pointer,
  source, camera, zoom, time, phase, AV, resolution or color changes. On view
  resize clamp it inside the 8 px inset with the avoidance priorities above
  and least movement from its current position; it never moves or resizes the
  source-preview popup. It is closed at application startup and after Stop;
  it remains open in stopped, running, paused and held states. It closes on
  its close control, Escape (when active/focused or most recently interacted
  open popup), a primary click outside both popups and the source hit target
  (the click is not swallowed: viewport orbit or control-bar action still
  occurs), a run-control button click (closes without swallowing the action),
  or a new run start from stopped or held. The automatic `Running -> Held`
  transition leaves it open at its fixed position and active for resolution
  changes. Closing/dismissal never changes the effective resolution, AV,
  colors, time, phase, preview, camera, zoom or the other popup, and never
  writes `src/config.toml`. Reopening shows the current session level.

**Coexistence, hit-testing, z-order, focus and minimum view:**

- Both popups are separate, independent overlays and may be open
  simultaneously in any state. Their lifetimes, positions, values and
  keyboard state are independent: opening, closing, raising or using one
  never changes the other's open state, position, AV/color/level value or
  selected controls (except a true outside click or run-control/new-run/Stop
  event that closes both under each popup's own rule). Neither modal-blocks
  camera orbit, zoom, the source hit target, the other popup or the run
  controls.
- **Primary-click hit-test order:** topmost open popup → the other open popup
  (visible/uncovered part) → control bar → 24 × 24 source hit target → open
  space view. A primary click inside either popup (panel background, title,
  close control, readout or controls) is consumed by that popup: it is never
  an outside click for the other popup, never triggers camera orbit, and
  never triggers the source hit target. Clicking a visible uncovered part of
  the lower popup raises it without closing or changing the top popup. A
  primary click on the source hit target is the source-preview interaction
  (opens the source popup if closed or keeps it open at its fixed position)
  and is not an outside click for the resolution popup. A primary click
  outside both popups and the source hit target (empty viewport or run-control
  button) closes both popups independently under each popup's own outside-
  click rule without swallowing the click; run-control buttons perform their
  normal action. This is the only single click that closes both together.
- **Z-order:** the popup most recently interacted with (opened, clicked
  inside, or reached by keyboard focus/Tab) is on top when they overlap; the
  other stays open at its fixed position. Opening the resolution popup raises
  it; clicking the source or source-preview popup raises the source popup
  without closing or changing the resolution popup. The topmost popup
  receives clicks only within its own rectangle; uncovered parts of the lower
  popup remain visible and clickable to raise it, so neither swallows the
  other's visible controls.
- **Keyboard/focus:** opening either popup never steals focus. Each popup
  keeps its own internal tab order: source popup Close → palette → AV slider →
  number field; resolution popup Close → Resolution group. Tab/Shift+Tab
  continue between open popups in z-order instead of trapping focus in either.
  Escape closes only the active/focused popup; if neither contains focus,
  Escape closes the most recently interacted open popup first, and a second
  Escape closes the remaining one. Escape in the source popup discards
  uncommitted number-field text; Escape in the resolution popup changes no
  value. When a focused popup closes and the other remains open, focus moves
  to the other popup's close control; otherwise it returns to the space view;
  focus is never left on a hidden control.
- **Placement and resize:** the source-preview popup follows its fixed
  placement rule near the source with a 12 px gap; the resolution popup
  follows its pointer anchor with a 12 px gap; both clamp inside an 8 px
  viewport inset. The combined minimum view is **260 × 432 px** (updated from
  272 × 264 px): both fixed panels fit individually, and at that minimum
  overlap is handled by the z-order/raising rule and by the resolution
  popup's avoidance order (run controls first, then source-preview popup,
  then source hit target; fallback keeps run controls unobstructed and the
  lower popup's header/close row exposed when possible). The source-preview
  popup's own resize rule is unchanged; the resolution popup never moves or
  resizes the source-preview popup, and vice versa.
- **Right-click routing:** right-click in the space view (including over the
  source hit target) opens/keeps the resolution popup and never alters the
  source-preview popup, camera, simulation state or values; right-click on
  either popup surface or the control bar is ignored by both; right-click over
  the source hit target does not trigger the source-preview left-click action
  and never starts an orbit drag. The old "right-click does nothing" note is
  superseded.

## Invariants and decisions

### AD-1 — One pure geometry derivation at resolution cadence N

- **Binds:** Point-emission REQ-05, REQ-07–REQ-09, REQ-12; source-preview
  REQ-04–REQ-11, REQ-35–REQ-38; CAP-9 REQ-07–REQ-13, REQ-23, REQ-25, REQ-26,
  REQ-45, REQ-49–REQ-51; CAP-8 REQ-17, REQ-39, REQ-42, REQ-47–REQ-50; amended
  `INV-2`, `INV-3`.
- **Prevents:** Stored incremental wave centers, stale ages/counts after AV or
  resolution changes, or preview math diverging from emitted form; one-shell-
  per-integer cadence leaking back into geometry; a pre-impulse displayed
  subset or dropped shared impulse boundaries.
- **Rule:** The simulation derives source position `P(t) = (AV * t, 0, 0)` and
  every positive-radius emitted shell `k` from `(frame, AV, N)` from `t = 0`:
  emission time `e_k = k / N`, center `C_k = (AV * k / N, 0, 0)`, radius
  `R_k = t - k / N` for `60k < N * frame`, with `t = frame / 60`,
  `frame ∈ [0, 600]`. A léthullám has thickness 1 simulation time unit; a
  thickness-1 **kiáradási impulzus** spans `[a, a + 1]`, with integer
  **kiáradási impulzushatár** at 0, 1, 2, … shared by adjacent impulses. At
  resolution level `N` each impulse is divided into `N` intervals and
  represented by `N + 1` spheres at `a + j / N` (`j = 0, …, N`): outer
  boundary at `a` (earlier, larger radius `t - a`), `N - 1` interior spheres,
  inner boundary at `a + 1` (later, smaller radius `t - (a + 1)`); at `N = 2`
  three spheres at `a`, `a + 0.5`, `a + 1`; baseline `N = 1` two boundary
  spheres. Shared integer boundaries are counted once in the full emitted set.
  At `t = 10` the full positive-radius emitted set is exactly
  `k = 0 .. 10N - 1` (`10N` shells); the `k = 10N` radius-0 emission is not in
  it. The full emitted set is retained conceptually and recomputed in full on
  AV or resolution changes at unchanged frame/phase, including frame 600 while
  held. Routing and display filtering are separate pure overlays and never
  alter cadence, centers or radii: all `10N` render when alternating existence
  is disabled or complementary display is enabled (`5N` visible-category chosen
  + `5N` complementary-category paired complementary when both are enabled,
  each shared boundary once by starting-impulse color), and all `N + 1`
  spheres of each of the five visible impulses render in the chosen color
  (`5(N + 1)` at `t = 10`) when alternating existence is enabled and
  complementary display is disabled. Baseline `N = 1` reproduces the existing
  integer-time family; integer-time shells remain an identical shared boundary
  subset at every `N`.
- **Why:** Retroactive recalculation, resolution changes and the held endpoint
  become pure recomputations, not a restart or mutation of history.

### AD-2 — One world-unit projection

- **Binds:** Point-emission REQ-09, REQ-10; source-preview REQ-05, REQ-06;
  CAP-9 REQ-21, REQ-22.
- **Prevents:** Mixing pixel radii with world source positions, two zoom
  factors, a moving source at the wrong pixel displacement, or per-level
  projection differences.
- **Rule:** A wave expands by one world unit per simulation time unit. One
  world-to-view mapping and scale projects source positions, all shell centers
  and radii at every `N` without distorting their proportions. The chosen
  baseline is `60 * 2^log2Zoom` physical pixels per world unit, divided by the
  device pixel ratio for logical widget coordinates; 60 is not a requirement.
  Hit tests, popup anchors and overlay geometry use those same logical
  coordinates. The point's six-physical-pixel diameter is independent of the
  world scale. Recompute the mapping on DPR, viewport, zoom or resolution
  changes.

### AD-3 — Pausable frame clock with held endpoint and accumulated running time

- **Binds:** Run-control REQ-06; source-preview REQ-12–REQ-16, REQ-39–REQ-46;
  point-emission REQ-17, REQ-18; CAP-9 REQ-23–REQ-26, REQ-30–REQ-34; CAP-8
  REQ-25–REQ-33, REQ-37, REQ-43; `INV-4`, `INV-5`.
- **Prevents:** Resume jumps, wall-clock catch-up after pause, camera repaints
  advancing time, icon/state drift, a skipped or reset final frame, the
  endpoint resuming as pause, or any AV/resolution/color change altering the
  clock or alternating phase.
- **Rule:** `EmissionClock` owns `Stopped/Running/Paused/Held` and frame,
  freezes accumulated running elapsed while paused, and resumes the same
  deadline in both timing modes. Reaching `finalFrame = 600` stops the timer
  and enters `Held` at frame 600, displaying and freezing the exact `t = 10`
  state in both Drop and Slowdown modes without resetting. Only Stop uses the
  reset path to stopped frame 0 while retaining AV, color pair, session
  resolution and view settings; new runs from Stopped or Held also start at
  frame 0 with those retained. Activating the toggle at `Held` starts a new
  run from frame 0 rather than resuming. The alternating schedule and
  resolution cadence depend only on simulation time `t = frame / 60`; AV,
  resolution and color changes recompute geometry/display at the unchanged
  frame and phase, including at frame 600, without resuming or changing phase,
  schedule or elapsed.

### AD-4 — Single session state owners and derived preview overlay

- **Binds:** Source-preview REQ-01–REQ-03, REQ-25–REQ-34, REQ-48–REQ-50;
  CAP-9 REQ-03, REQ-05–REQ-06, REQ-18, REQ-27–REQ-29, REQ-35–REQ-47; CAP-10
  REQ-01–REQ-03, REQ-07–REQ-09, REQ-16, REQ-22–REQ-27, REQ-34.
- **Prevents:** Persisted or duplicated session state, validation drift
  between controls and authoritative values, preview circles leaking into
  simulation state, or resolution/color state coupling.
- **Rule:** One session model owns three independent authoritative values: AV
  (finite `>= 0`, default 0), global resolution `N` (offered `{2,5,10}`,
  shipped default 2 read from config, baseline 1 only as missing/invalid
  fallback, changed only by offered-level selection), and color (one chosen
  palette entry from the fixed 10-color / five-reciprocal-pair UX-defined
  palette with its paired complementary derived from the pair table; default
  Turquoise `#40E0D0` + Coral `#FF5263`; only palette entries accepted,
  invalid selection falls back to the default pair). All three are session-only
  and never persisted or written to config; CAP-10 adds no key. Popups/controls
  render from these owners and send requests; they do not own geometry, time,
  emission state, config or persistence. Preview circles derive from the same
  continuous wave-family relation at the current AV and configured preview
  count, use the chosen color at 65% opacity, exclude the paired complementary
  color and complementary impulse spheres, and are visible only when `Stopped`
  at frame 0 — never while `Running`, `Paused` or `Held` — independent of
  alternating impulses and resolution level.

### AD-5 — Source gesture arbitration and source-preview popup lifecycle

- **Binds:** Source-preview REQ-17–REQ-24, REQ-47, REQ-51–REQ-53;
  CAP-10 REQ-04–REQ-06; CAP-9 REQ-34, REQ-42; `INV-5`.
- **Prevents:** Orbit drags opening the popup, popup controls rotating the
  camera, a popup chasing the source, run-state transitions closing it
  inconsistently, or the color control changing popup lifetime/geometry.
- **Rule:** A source click requires press and release in the 24 × 24
  logical-pixel source hit target without reaching Qt's drag threshold; the
  hit target stays centered on the source's projected position in every
  phase, including after AV recomputation at `Held` and during either
  alternating phase. The source-preview popup is the fixed 244 × 184 px child
  overlay opened 12 px from the hit target (above preferred, else below,
  clamped to the 8 px inset), fixed at its clamped position except for resize
  clamping and the minimum additional movement needed to keep the source hit
  target and run controls accessible; when both cannot stay clear at the
  minimum view size, keep the run controls unobstructed and allow the source
  hit target to pass behind the popup. It closes only on its close control,
  Escape when active/focused (or most recently interacted open popup), a
  primary click outside both popups and the source hit target, Stop/Pause/
  Resume control clicks (outside clicks without swallowing the control
  action), or `runStarted`; the automatic `Running -> Held` transition does
  not itself close it, and right-clicks never close or move it. It contains
  the CAP-10 2 × 5 palette color control (28 × 28 px swatches in pair columns)
  and pair preview alongside the unchanged AV slider/field; swatch activation
  applies the color pair immediately and never closes, moves or resizes the
  popup; repeated source clicks keep it open at its position while an open
  popup at `Held` stays fixed with live AV and color controls even as the
  source hit target follows recomputation, orbit or zoom. Coexistence with
  CAP-9's resolution popup follows AD-11.

### AD-6 — Render displaced wave surfaces at every resolution and color category

- **Binds:** Point-emission REQ-11, REQ-19–REQ-22; source-preview REQ-07,
  REQ-08, REQ-35–REQ-38; CAP-9 REQ-14–REQ-17, REQ-30–REQ-33, REQ-48–REQ-51;
  CAP-8 REQ-14–REQ-21, REQ-45, REQ-47–REQ-50; CAP-10 REQ-11–REQ-14, REQ-20,
  REQ-21, REQ-30, REQ-31, REQ-35.
- **Prevents:** Dropping a routing-eligible surface, reusing origin-based
  lighting because shell centers are not concentric, outline-only or other
  non-color distinction of complementary shells, stale shading after color
  change, or automatic density reduction hiding contributing shells.
- **Rule:** The renderer draws every routing-eligible positive-radius shell at
  its own center, using diffuse lighting derived from that center and the
  fixed world-space light. It does not use concentric-only occlusion pruning.
  At resolution `N` each thickness-1 impulse is represented by its `N + 1`
  spheres at `a + j/N`; at the held `t = 10` endpoint the renderer draws the
  source at `P(10)` and all routing-eligible shells among the `10N`
  positive-radius set `e_k < 10`: all `10N` when alternating existence is
  disabled or complementary display is enabled, or all `N + 1` spheres of
  each of the five visible impulses (`5(N + 1)`: 15/30/55 at `N = 2/5/10`,
  10 at baseline fallback `N = 1`) when alternating existence is enabled and
  complementary display is disabled, with complementary impulse interiors
  omitted. Shared integer impulse-boundary spheres render once: in the
  starting-impulse category color when complementary display is enabled, and
  in the chosen color as boundaries of adjacent visible impulses when
  complementary display is disabled; interior spheres render in their own
  impulse's category color. Visible-impulse shells use the chosen color and
  rendered complementary-impulse shells use the paired complementary color;
  both use the same thin, 20%-opaque translucent spherical shell surface and
  per-shell-center diffuse lighting, with color as the only distinction.
  Recompute the held display after AV or resolution changes there. Shading
  caches key on light direction and color and are invalidated on color or
  orientation change; geometry/projection caches recompute on AV, resolution,
  zoom and DPR changes. Natural overlapping opacity is preserved, and projected
  surfaces remain visible when their outlines leave the viewport. Any later
  optimization requires measured performance evidence and image-equivalence
  verification and must preserve the displayed set (including at `N = 10`,
  up to 100 shells).

### AD-7 — Global resolution level, cadence and immediate change

- **Binds:** CAP-9 REQ-01–REQ-13, REQ-18–REQ-20, REQ-23–REQ-26, REQ-28,
  REQ-29, REQ-33–REQ-47; CAP-8 REQ-43–REQ-45; CAP-10 REQ-30, REQ-32, REQ-33.
- **Prevents:** Per-source resolution, automatic or load-based density
  reduction, N stored into accumulated coordinates, changes resetting time or
  phase, colors changing with N, or baseline 1 becoming selectable.
- **Rule:** One global effective resolution level `N` applies to all sources;
  offered selectable levels are exactly `{2, 5, 10}` in fixed order, shipped
  config default 2, baseline 1 only as missing/invalid startup fallback and
  never selectable. Any accepted resolution popup selection applies to the
  global level immediately at unchanged simulation time, run phase,
  alternating emission phase, integer impulse boundaries, AV, color pair,
  jelenpont phase color, camera, zoom and preview visibility: the full emitted
  set is recomputed from `t = 0` at the new `N` with the new N+1-sphere
  impulse representation (`10N` positive-radius spheres at `t = 10`, counting
  shared boundaries once) and the routing-eligible displayed set updates
  immediately to the new `5(N + 1)` or `10N` counts, with no reset, no new
  emission while held, and no resume from `Held`. At stopped `t = 0` no
  emitted shells appear and the preview stays unchanged. The session level is
  retained across Stop, pause, resume, the held endpoint and new runs until
  another offered level is selected or the application restarts; runtime
  changes never write `src/config.toml` and the next start re-reads it.
  Selecting the already effective offered level is a no-op. Resolution is
  color-independent and never changes CAP-8's schedule, impulse boundaries or
  routing rules; it never lowers density automatically under load.

### AD-8 — Alternating existence schedule, routing and complementary display

- **Binds:** CAP-8 REQ-01–REQ-24, REQ-26–REQ-50; CAP-9 REQ-44, REQ-46,
  REQ-49–REQ-51; CAP-10 REQ-10, REQ-28–REQ-30, REQ-35.
- **Prevents:** Schedule depending on AV, resolution, frame rate or elapsed
  real time; ambiguous impulse-boundary/phase assignment; routing changing
  cadence, centers or radii; complementary shells leaking into previews or
  rendered when disabled; shared boundaries dropped or double-counted;
  phase resets on AV/resolution changes; hidden or unclickable jelenpont;
  stale subset after recomputation.
- **Rule:** Alternating existence is startup-config-only (no viewer controls)
  and is effective only when `alternating_existence` is valid `true` and both
  configured phase durations are exactly `1` simulation time unit (the fixed
  1/1 visible/complementary phase stretches); any missing, invalid or non-1
  duration disables alternating existence under the fallback. A léthullám has
  thickness 1; each **kiáradási impulzus** spans `[a, a + 1]`, with integer
  **kiáradási impulzushatár** at `0, 1, 2, …` shared by adjacent impulses and
  coinciding with phase boundaries; at resolution `N` each impulse is divided
  into `N` intervals and represented by `N + 1` spheres at `a + j/N`
  (outer boundary at `a` with the larger radius, `N - 1` interior spheres,
  inner boundary at `a + 1` with the smaller radius; `N = 2` gives three
  spheres at `a`, `a + 0.5`, `a + 1`). Its schedule is the pure function of
  simulation time `t`: with `a = floor(t)`, the impulse `[a, a + 1]` is
  visible iff `a` is even and complementary iff `a` is odd, starting visible
  at `t = 0`; emission times exactly on an integer boundary belong to the
  impulse/phase that starts at that time. Every emission at `e_k = k / N`, at
  every resolution level including baseline 1, belongs to its impulse and is
  routed at `e_k` to the visible or imperceptible space without changing the
  cadence or geometry; shared integer boundary spheres belong to both adjacent
  impulses and are counted once. Rendered set: all `10N` emitted positive-
  radius spheres when alternating is disabled (all chosen) or complementary
  display is enabled (`5N` visible-category chosen + `5N` complementary-
  category paired complementary at `t = 10`, each shared boundary once in the
  starting-impulse color); all `N + 1` spheres of each of the five visible
  impulses in the chosen color (`5(N + 1)` at `t = 10`: 15/30/55 at
  `N = 2/5/10`, 10 at baseline fallback `N = 1`) when alternating is enabled
  and complementary display is disabled, with complementary impulse interiors
  omitted and shared boundaries at complementary impulse edges rendered chosen
  as boundaries of adjacent visible impulses. "Kikapcsolt megjelenítés" means
  complementary display disabled only; there is no separate display case.
  Complementary impulse spheres render only when both alternating existence
  and complementary display are enabled, beside visible-impulse spheres with
  identical centers, radii, expansion, shell appearance and diffuse lighting,
  distinguished only by the paired complementary color; with complementary
  display enabled each interior sphere renders in its impulse's color and
  each shared boundary sphere once in the starting-impulse color. Already
  rendered spheres keep expanding through both phases; gaps exist only as
  absent complementary-impulse interiors. The jelenpont stays visible,
  clickable and moving at `P(t) = (AV * t, 0, 0)` in both phases and shows
  the chosen color in visible impulses (or when alternating is disabled) and
  the paired complementary color in complementary impulses when alternating
  is enabled (even with complementary display disabled), switching crisply at
  integer impulse boundaries to the starting impulse's color. Pause freezes
  time and phase and resume continues them; `Held` keeps the frozen `t = 10`
  phase, the full `10N` emitted set, no new emission, and updates the
  displayed set after AV/resolution recomputation; Stop and new runs restart
  visible-first at `t = 0` (Stop also clears both emitted sets); AV and
  resolution changes preserve phase, impulse boundaries and schedule. The
  source preview remains the unchanged continuous chosen-color circles
  excluding complementary impulse spheres and colors. Both timing modes show
  the same state at the same simulation time.

### AD-9 — Paired palette color model, phase-linked color and color-only distinction

- **Binds:** CAP-10 REQ-01–REQ-37; CAP-8 REQ-20, REQ-45, REQ-50; CAP-9 REQ-14,
  REQ-15, REQ-45, REQ-47, REQ-48.
- **Prevents:** Hardcoded turquoise or fixed interface colors on simulation
  objects, complementary color or impulses in preview circles, phase-color lag
  or fade, persisted/color config keys, custom color entry, outline-only or
  non-color distinctions, shared-boundary color drift, color altering
  geometry/opacity/lighting, or resolution changing colors.
- **Rule:** One fixed built-in palette definition of 10 mutually
  distinguishable colors in five reciprocal complementary pairs is owned by
  the [CAP-10 UX companion](../ux-colors.md#fixed-palette-and-complementary-pairs)
  (v1.3.0) and mirrored once in code: Turquoise `#40E0D0` ↔ Coral `#FF5263`
  (defaults), Sky blue `#17C4FE` ↔ Orange `#FF6C05`, Azure `#1D8DFF` ↔ Amber
  `#E8C122`, Violet `#BD62FE` ↔ Lime `#C5F716`, Rose `#F852B4` ↔ Mint
  `#39EF90`. Each point's session state holds its chosen palette entry; its
  paired complementary color is derived through the pair table; only valid
  palette entries are accepted and invalid/missing internal selection falls
  back to the default pair. Colors are session-only (reset at every restart;
  retained across Stop, pause, resume, held endpoint, new runs, resolution
  changes and popup close/reopen), with no config key and no writes to
  `src/config.toml`. Color roles from simulation-time impulse phase and
  category: jelenpont = chosen when alternating is disabled or in a visible
  impulse, and paired complementary in a complementary impulse when
  alternating is enabled (even if complementary display is off), switching
  crisply at integer impulse boundaries to the starting impulse's color;
  rendered visible-impulse spheres = chosen; rendered complementary-impulse
  spheres = paired complementary; with complementary display enabled each
  shared impulse-boundary sphere renders once in the starting-impulse
  category color and each interior sphere in its impulse's color, while with
  complementary display disabled both boundaries of each visible impulse
  render chosen, complementary interiors are omitted and no complementary-
  colored boundary renders; preview circles = chosen at 65% opacity excluding
  paired complementary color and complementary impulse spheres; background,
  fixed light and interface chrome are not palette-driven. Jelenpont is the
  inherited solid 6-physical-pixel sphere with diffuse lighting; visible and
  complementary impulse spheres share the identical thin 20%-opaque
  translucent surface and per-shell-center diffuse lighting with the paired
  complementary color as the only distinction. A palette selection applies
  immediately in every phase without changing simulation time, run phase,
  alternating impulse phase, integer impulse boundaries, resolution, AV,
  geometry, camera, zoom, preview visibility or rendered membership;
  same-color selection is a no-op; rapid selections end on the last pair.
  Resolution changes preserve colors, shared-boundary category roles and the
  jelenpont's current phase color and recolor the recomputed rendered set
  locally. Shading caches key on color.

### AD-10 — Independent startup configuration validation

- **Binds:** Foundation config pattern (point-emission REQ-48, run-control
  `frame_handling`); CAP-8 REQ-01–REQ-06, REQ-38, REQ-46; CAP-9 REQ-03–REQ-06,
  REQ-40, REQ-41; CAP-10 REQ-07–REQ-09, REQ-34.
- **Prevents:** One invalid line aborting the whole config parse, cross-key
  fallbacks, runtime reload or persistence, or CAP-10 adding a color key.
- **Rule:** One startup loader reads `src/config.toml` once into a validated
  configuration object. Every key has its own independent parser, predicate
  and fallback; a missing file, missing key, duplicate key or malformed line
  affects only the corresponding key's fallback and never changes another
  key's value. Exact keys, accepted values and fallbacks:

| Key | Accepted value | Shipped default | Missing / invalid / duplicate fallback |
| --- | --- | --- | --- |
| `frame_handling` | string `"drop"` or `"slowdown"` | `"drop"` | `FrameHandling::Drop` |
| `preview_count` | integer 3–5 | `4` | `4` |
| `resolution` | integer exactly 2, 5 or 10 | `2` | baseline `N = 1` (not selectable) |
| `alternating_existence` | boolean `true` or `false` | `true` | disabled (`false`) |
| `visible_phase_duration` | exactly `1` simulation time unit (integer/number equal to 1) | `1` | invalid/non-1 duration; if alternating is enabled, alternating existence is disabled (no other key affected) |
| `imperceptible_phase_duration` | exactly `1` simulation time unit (integer/number equal to 1) | `1` | invalid/non-1 duration; if alternating is enabled, alternating existence is disabled (no other key affected) |
| `complementary_display` | boolean `true` or `false` | `false` | disabled (`false`); only one key affected |

  The visible and complementary phase stretches are fixed at 1 simulation time
  unit each; only the value `1` is valid for each phase duration and any
  missing, non-numeric, non-positive, non-finite or non-1 value disables
  alternating existence under the fallback. The effective alternating flag is
  `enabled = alternating_existence is true AND both durations are exactly 1`;
  complementary shells render only when `enabled AND complementary_display`
  (an invalid complementary value only disables complementary display; an
  invalid/disabled alternating setting never changes the parsed complementary
  value but renders no complementary impulse spheres, and there is no
  separate "kikapcsolt megjelenítés" display case — it means complementary
  display disabled). There are exactly these keys; CAP-10 adds no color key,
  and `resolution`/color/AV runtime selections never write or reload
  `src/config.toml`. Configuration edits take effect only at the next
  application start. Shipped `src/config.toml` target content records
  `frame_handling = "drop"`, `preview_count = 4`, `resolution = 2`,
  `alternating_existence = true`, `visible_phase_duration = 1`,
  `imperceptible_phase_duration = 1`, `complementary_display = false`.

### AD-11 — Dual independent popups, right-click resolution popup and overlay coordination

- **Binds:** CAP-9 REQ-35–REQ-43; CAP-10 REQ-04–REQ-06, REQ-22–REQ-25;
  source-preview REQ-17–REQ-24, REQ-47, REQ-51–REQ-53; `INV-5`; CAP-8 adds no
  UI.
- **Prevents:** Right-click starting orbit or changing state, one popup
  moving/closing/changing the other's value, inconsistent hit-testing or
  outside-click scoping, focus traps, baseline 1 selection, popups following
  the source/pointer, or popup interactions altering simulation state or
  writing config.
- **Rule:** The source-preview popup (244 × 184 px, AD-5, containing the
  CAP-10 2 × 5 palette of 28 × 28 px swatches and pair preview) and the
  resolution popup (244 × 136 px, AD-7/AD-11) are separate independently
  anchored child overlays that may both be open in any run state. The
  resolution popup opens on a secondary-click in the space view viewport
  (including over the source
  hit target, excluding either popup surface and the control bar), anchored
  horizontally centered on the pointer with a 12 px above-preferred/below
  gap, clamped inside the 8 px viewport inset, with avoidance priority run
  controls → source-preview popup → source hit target and the fallback
  priorities recorded in the popup contract; it brings itself to the front,
  does not auto-focus or steal focus, and if already open an in-view
  right-click leaves it fixed/open without re-anchoring or toggling.
  Right-click on either popup or the control bar is ignored; right-click
  never starts orbit or alters camera/AV/colors/resolution/time/phase/preview
  or the other popup. Primary-click hit-test order is topmost open popup →
  other open popup (visible part) → control bar → source hit target →
  viewport; clicks inside a popup never count as outside clicks for the other
  popup and never orbit or trigger the source action; clicks on the uncovered
  lower popup raise it without changing the top popup; only a primary click
  outside both popups and the source hit target closes both independently
  without swallowing the click; a source-hit-target click interacts only with
  the source popup and is not an outside click for the resolution popup. The
  most recently interacted popup is on top; topmost receives clicks only
  within its own rect while uncovered lower parts stay clickable. Each popup
  keeps its own internal tab order and Escape closes only the
  focused/most-recent open popup (second Escape closes the other), never
  turning a resolution dismissal into a value change or a source dismissal
  into an AV/color change; focus moves to the remaining popup's close control
  or back to the space view. Both popups are closed at startup and after
  Stop, close on run-control button clicks and new-run starts, stay open and
  fixed through an automatic `Running -> Held` transition, and clamp
  independently on resize without moving or resizing each other inside the
  unchanged 260 × 432 px minimum view. Neither popup owns simulation time,
  geometry, emission state, config or persistence; selections go through the
  single session owners (AD-4). Dismissal never changes any value.

## Consequences and boundaries

- Existing tests and renderer assumptions tied to one integer emission per
  simulation time unit, integer-only emission indices, pre-impulse geometry
  with no thickness-1 impulse/shared boundaries or N+1-sphere representation,
  fixed origin, concentric shells, `64 px` scale, hardcoded turquoise
  `#40E0D0` for all objects, the 256 × 100 px popup, 272 × 264 px minimum
  view, endpoint reset to frame 0, single-popup event filtering, and
  control-bar state need adaptation during implementation; historical plans
  and tickets remain unchanged. Tests expecting frame 600 to be skipped or
  reset must instead assert the visible frozen frame-600 held state in both
  timing modes, and tests using the pre-impulse rendered subset must assert
  the impulse-model counts (`5(N + 1)` vs `10N`) and shared-boundary colors.
- The shipped `src/config.toml` gains independent `resolution`,
  `alternating_existence`, `visible_phase_duration`,
  `imperceptible_phase_duration` and `complementary_display` keys, and the
  config parser becomes one startup load where each key is extracted and
  validated independently with its own fallback; malformed lines affect only
  their own key. Existing `frame_handling`/`preview_count` behavior is
  preserved.
- The renderer must handle up to `100` positive-radius emitted shells at
  `N = 10` (`10N` full emitted set; `5(N + 1)` rendered when alternating
  existence is enabled and complementary display is disabled; all `10N`
  rendered when alternating existence is disabled or complementary display is
  enabled), with two color categories and shared-boundary starting-impulse
  color precedence when complementary display is enabled, identical 20%
  opacity and per-shell-center diffuse lighting, and viewport-persistent
  surfaces without automatic density reduction. The shell shading cache must
  include color and the geometry/display path must recompute on AV,
  resolution, impulse routing, color, orbit, zoom and DPR changes. Measured
  performance decides whether any optimization is warranted; the 60 fps
  target stays but geometry/display must stay exact in both timing modes and
  at all offered resolution levels.
- The source-preview popup grows to the fixed 244 × 184 px panel with the
  CAP-10 2 × 5 palette (28 × 28 px swatches in pair columns) and pair preview,
  and the minimum view becomes 260 × 432 px (updating
  `minimumPreviewViewSize()` and resize clamping). A second fixed 244 × 136 px
  resolution overlay and a shared overlay coordinator (hit-testing, z-order,
  Escape/outside-click, focus, anchoring and resize clamping) are introduced
  in `SpaceView`; existing AV/source-popup interaction and the run-control
  states remain behavior-compatible.
- One pure alternating schedule/routing overlay over the thickness-1 impulse
  model and one impulse-phase/category color-role resolver with
  shared-boundary precedence are added as seams over the pure geometry;
  components must consume them rather than duplicating impulse-phase,
  shared-boundary or category logic. Palette values/pairs (10 colors, five
  reciprocal pairs), popup pixel anatomy, swatch states and accessibility
  details are owned by the UX companions (especially `ux-colors.md` v1.3.0,
  `ux-resolution-increase.md` v1.2.0 and `ux-alternating-existence.md`
  v1.3.0) and are mirrored once in code.
- Implementation and test follow-ups per the UX companions: update the
  popup geometry and palette widgets (244 × 184 px panel, 2 × 5 grid centered
  at x = 44..200 with 28 × 28 px swatches and 4 px gaps, pair preview), the
  session chosen/complementary color state and fallback, the 10-color /
  five-pair palette definition, `SpaceView::minimumPreviewViewSize()` from
  `272 × 264` to `260 × 432`, the thickness-1 impulse geometry with N+1
  spheres per impulse at `a + j/N`, shared-boundary color precedence and
  impulse-model counts (`5(N+1)` vs `10N`), the CAP-9 resolution popup
  (244 × 136 px) and its coexistence coordinator, accessibility names and
  states, and `src/space-view-test.cpp` (plus new coverage) for palette
  values/contrast distinctness, popup layout/swatch states, geometry and
  rendered counts, shared-boundary colors, phase/held behavior, independent
  config fallbacks and dual-popup coexistence. The optional author
  screenshots for the jelenpont chosen/complementary color pulse remain a
  non-blocking visual follow-up and must not weaken integer impulse-boundary
  timing, phase colors, the 6 px solid point, diffuse lighting or geometry.
- Presets, AV/color persistence, several points (CAP-6), pulsation, rotation,
  light control, runtime alternating-existence controls, settings tab/control
  panel (CAP-5), custom colors, per-source resolution, non-color appearance
  changes, changes to the fixed `t = 10` endpoint or the lighting/opacity
  model, and automatic density reduction stay outside these epics.

## Confirmation

**Geometry and resolution (CAP-9):** Verify pure geometry at AV 0, 0.5, 1 and
above 1 across both timing modes, at representative frames before 600 and at
the held endpoint frame 600, for baseline `N = 1` and offered `N = 2, 5, 10`:
the source is at `P(t) = (AV * t, 0, 0)`; at resolution `N` emission times
are `k/N` with centers `C_k = (AV * k / N, 0, 0)` and radii `R_k = t - k/N`;
a léthullám has thickness 1 simulation time unit; each thickness-1
**kiáradási impulzus** spans `[a, a + 1]`, its integer **kiáradási
impulzushatár** at 0, 1, 2, … are shared by adjacent impulses, and at
resolution `N` the impulse is divided into `N` intervals and represented by
`N + 1` spheres at `a + j / N` (`j = 0, …, N`): outer boundary at `a`
(earlier, larger radius `t - a`), `N - 1` interior spheres and inner boundary
at `a + 1` (later, smaller radius `t - (a + 1)`), with `N = 2` giving three
spheres at `a`, `a + 0.5`, `a + 1` and baseline `N = 1` giving its two
boundary spheres; a shell has radius 0 at its own emission instant and is not
displayed; the `k = 0` event-horizon shell has radius `t` at every frame and
radius 10 from the origin at `t = 10`; integer-time shells (`k = mN`) remain
present as shared boundary spheres with identical centers and radii at every
`N`; at `t = 10` the full emitted positive-radius set is exactly `10N` shells
(`10` for baseline 1, `20`, `50`, `100` for 2, 5, 10) counting each shared
boundary once, with radii from 10 down to `1/N` and the zero-radius
`k = 10N` emission excluded; baseline `N = 1` matches the pre-CAP-9 emission
and forms. Verify AV never changes radii; AV changes recompute the source and
every shell center at unchanged frame and phase in `Running`, `Paused` and
`Held`; at `Held` the phase stays `Held`, timer stays stopped, preview stays
hidden, and the recalculated `t = 10` display updates immediately without
resuming or resetting. Verify the default real-time correspondence and that
delayed real time changes neither geometry nor the endpoint; Drop and
Slowdown display the same geometry at the same displayed simulation time, and
a drop tick crossing 10 seconds clamps to and displays the exact frame-600
state without skipping/reset. Verify the displayed shell counts: all `10N`
when alternating existence is disabled or complementary display is enabled
(with both enabled, `5N` visible-category chosen spheres plus `5N`
complementary-category paired-complementary spheres, each shared boundary
once by starting-impulse color), and all `N + 1` spheres of each of the five
visible impulses in the chosen color when alternating existence is enabled and
complementary display is disabled, totaling `5(N + 1)` (`15`/`30`/`55` at
`N = 2/5/10`, `10` at baseline fallback `N = 1`), with complementary impulse
interiors omitted and shared boundaries at complementary impulse edges
rendered chosen as boundaries of adjacent visible impulses; including after
AV/resolution changes at `Held` with no new emission. Verify no automatic
density reduction under load at any offered level and that resolution never
moves the source.

**Alternating existence (CAP-8):** Verify shipped `src/config.toml` defaults
enable alternating existence with visible and imperceptible durations of 1
simulation time unit each and complementary display off; verify missing or
invalid enable values disable alternating existence, enabled with a missing/
non-numeric/non-positive/non-finite/non-1 duration disables alternating
existence, missing/invalid complementary display disables complementary
display only, and alternating disabled renders no complementary impulse
spheres regardless of the complementary setting. Verify the fixed 1/1
schedule: visible impulses `[0,1]`, `[2,3]`, `[4,5]`, `[6,7]`, `[8,9]`
alternate with complementary impulses `[1,2]`, `[3,4]`, `[5,6]`, `[7,8]`,
`[9,10]`, starting visible at `t = 0`, with integer boundary times belonging
to the impulse/phase starting there (with `N = 2`, `t = 1` and `t = 1.5` are
complementary, `t = 2` and `t = 2.5` visible; at `N = 1` even integer times
are visible and odd integer times complementary; with `N = 2` the visible
impulse `[0,1]` renders spheres at `0, 0.5, 1`, the complementary impulse
`[1,2]` omits its interior sphere at `1.5` when complementary display is
disabled, and visible `[2,3]` starts at `2`; at `N = 5` the complementary
impulse omits four interiors and at `N = 10` nine; at baseline `N = 1` the
two boundary spheres cover all ten positive-radius integer times `0..9`).
Verify non-1 durations (shorter, longer, unequal, zero, negative, non-finite,
missing) disable alternating existence under the fallback instead of defining
custom phase stretches. Verify every `k/N` emission at every level belongs to
its impulse and routes by its emission time without changing cadence, centers
or radii; shared integer boundary spheres belong to both adjacent impulses and
are counted once; already rendered spheres keep expanding through both
phases; jelenpont stays visible, clickable and moving at AV in both phases
with its phase color even when complementary display is disabled; visible
gaps are absence-only (omitted complementary impulse interior spheres) with no
marker, placeholder or phase HUD. Verify complementary display renders
complementary-impulse spheres beside visible-impulse spheres only when
alternating and complementary are both enabled, with identical centers,
radii, expansion, 20% opacity, translucent surface, per-shell-center diffuse
lighting and only the paired complementary color as distinction; each shared
boundary sphere renders once in the starting-impulse category color (visible
outer boundary chosen; visible inner boundary shared with the next
complementary impulse paired complementary; complementary inner boundary
shared with the next visible impulse chosen) and each interior sphere in its
impulse's color; when complementary display is disabled both boundaries of
each visible impulse — including its inner boundary — render chosen,
complementary interiors are omitted and no complementary-colored boundary
renders; when alternating is disabled no complementary impulse exists or
renders. Verify pause freezes time and phase in both phases, resume continues
from frozen time and phase, AV changes preserve time/phase/impulse
boundaries/schedule and recompute the full emitted set with updated routing
subset, resolution changes preserve time/phase/impulse boundaries/schedule/
routing and recompute at the new `N` with the N+1-sphere representation,
held `t = 10` freezes with no new emission and retains full `10N` set, new
run and Stop restart visible-first at `t = 0` (Stop clears both emitted sets),
and the `t = 0` preview stays the unchanged continuous chosen-color circle
set excluding complementary impulse spheres/colors in every phase and level.
Verify both frame-handling modes at the same simulation time show identical
routing and state.

**Colors (CAP-10):** Verify the fixed built-in palette has exactly 10
mutually distinguishable colors in five reciprocal complementary pairs per
`ux-colors.md` v1.3.0: Turquoise `#40E0D0` ↔ Coral `#FF5263` (default
chosen/default paired complementary), Sky blue `#17C4FE` ↔ Orange `#FF6C05`,
Azure `#1D8DFF` ↔ Amber `#E8C122`, Violet `#BD62FE` ↔ Lime `#C5F716`, Rose
`#F852B4` ↔ Mint `#39EF90`; selecting either member yields its reciprocal
partner as paired complementary; selection accepts palette entries only (no
custom values); every pair is distinct and visible against `#03050C` with
full-solid contrast 6.1:1–16.2:1, 20%-opacity composite 1.24:1–1.57:1 at full
diffuse light and 1.11:1–1.26:1 at darkest diffuse shading, minimum CIELAB
ΔE76 43.2 full / 11.1 at 20% composite, and CVD simulation minima 10.1/9.1/
6.8; selection is conveyed by check badge plus inset outline and accessible
state, never hue alone. Verify each session starts at the default pair,
retains the chosen/complementary pair across popup close/reopen, Stop, pause,
resume, held endpoint, new runs and resolution changes, and resets to default
on restart (no persistence, no color key in `src/config.toml`, no config
writes). Verify jelenpont color: chosen when alternating is disabled or in
visible impulses; paired complementary in complementary impulses when
alternating is enabled even with complementary display off; crisp switch at
integer impulse boundaries from simulation time to the starting impulse's
color; frozen phase color while paused/held; always visible/clickable as the
solid 6-physical-pixel diffusely lit sphere in both phases. Verify rendered
visible-impulse spheres use the chosen color and rendered complementary-
impulse spheres use the paired complementary color; with complementary
display enabled each shared impulse-boundary sphere renders once in the
starting-impulse category color and each interior sphere in its impulse's
color, while with complementary display disabled both boundaries of each
visible impulse render chosen and no complementary-colored boundary renders;
both categories share identical geometry, centers, radii, expansion, thin
20%-opaque translucent spherical shell surface, per-shell-center diffuse
lighting, natural opacity accumulation, no outline-only/pattern/glow/size/
brightness/opacity difference and no specular/rim/cast shadows. Verify
rendered counts `5(N+1)` vs `10N` at `t = 10`. Verify preview circles at
stopped `t = 0` use the chosen color at 65% opacity, exclude the paired
complementary color and complementary impulse spheres, and remain independent
of impulses and resolution. Verify selecting a palette color applies
immediately in stopped, running, paused and held states, recoloring
jelenpont, displayed shells by category and shared-boundary rule, and visible
preview circles, while simulation time, run phase, alternating impulse phase,
integer impulse boundaries, resolution level, AV, positions/centers/radii,
camera, zoom and preview visibility stay unchanged; selecting the same color
is a no-op; rapid selections settle on the last pair. Verify background
`#03050C`, fixed light and interface chrome do not follow palette colors, and
colors plus shared-boundary category roles remain unchanged across resolution
changes while the recomputed rendered subset is colored by category.

**Run lifecycle, preview and controls (preserved):** Verify run-state and
frame-clock transitions in both Drop and Slowdown modes: startup is `Stopped`
at frame 0; starting from `Stopped` or `Held` creates a fresh run at frame 0
with a fresh schedule and emits `runStarted`; pause freezes frame, elapsed and
alternating phase; resume continues from the frozen frame, deadline and phase
without a jump; camera/zoom repaints while paused schedule or advance no
frames; reaching `t = 10` stops the timer, enters `Held` with frame 600
displayed and retained, and never routes through Stop reset. Verify
accumulated elapsed no longer advances in `Held`, no timer fires there, and
frame 600 stays frozen until Stop or new run. Verify Stop from `Stopped`,
`Running`, `Paused` and `Held` uses the reset path to `Stopped` frame 0 with
source at the origin, no emitted shells (both visible and imperceptible
cleared), retained AV/colors/resolution/camera/zoom, fresh schedule restarted
visible-first, and preview restored in the chosen color when returning from
`Held`. Verify the toggle at `Held` starts a new run from frame 0 with
retained AV/colors/resolution/view, closes both popups, hides the preview, and
does not resume; verify toggle behavior in other phases and control-bar icon,
outline and accessible-name rules for all four phases. Verify preview
visibility is exactly `Stopped` at frame 0, including hidden at running frame
0, paused, and `Held`/`t = 10`, and after AV/resolution/color changes there.
Verify independent config fallbacks per key as under AD-10.

**Popups, input and coexistence:** Verify source hit testing and
source-preview popup lifecycle in every phase, including `Held`: 24 × 24
logical-pixel hit target centered on current source projection at DPR 1 and 2,
following AV recomputation, orbit or zoom while `Held`, and clickable while
either popup is open; click/drag arbitration using Qt's drag threshold at DPR
1 and 2. Verify the source-preview popup is fixed 244 × 184 px, opens 12 px
above preferred/else below near the current source projection and clamps
inside the 8 px inset, stays fixed through source motion, AV/resolution/color
changes, orbit, zoom, the automatic `Running -> Held` transition and
resolution-popup interactions; repeated source clicks keep it open; resize
clamping with the 260 × 432 px minimum keeps run controls unobstructed with
the source allowed behind the popup when both cannot be clear. Verify its
color control anatomy (color label row with 30 × 14 px current-pair preview;
2 × 5 palette grid of 28 × 28 px swatches with 4 px gaps centered at
x = 44..200 in pair columns: top row Turquoise, Sky blue, Azure, Violet,
Rose, bottom row Coral, Orange, Amber, Lime, Mint), swatch selected state
(14 px `#03050C` check badge plus white inset outline, not hue alone), hover
and focus ring states, pair preview updates, palette-only immediate
application, ignored right-clicks inside it, tab order, keyboard navigation
(Left/Right columns with wrap, Up/Down paired swatches, Home/End first/last
column, arrow movement applies immediately), accessibility names ("Color"
radio group; color names; paired complementary descriptions) and states, and
that palette activation never closes/moves/resizes the popup or commits/
discards AV per the blur rules. Verify the resolution popup
is fixed 244 × 136 px; right-click in the space view (including over the
source hit target, excluding popups and control bar) opens it at the pointer
anchor with the recorded placement/avoidance priorities, without orbiting or
changing camera/time/phase/AV/colors/resolution/preview/other popup; a second
in-view right-click leaves it fixed/open; right-click on either popup or the
control bar is ignored. Verify contents: title "Felbontás", close control,
current-level readout (`2`/`5`/`10`, or `1 (alapértelmezés)` at baseline),
segments 2/5/10 in order, baseline helper, no baseline option and no
per-source control; baseline 1 not selectable and no segment checked at
baseline; selecting an offered level applies immediately at unchanged time,
run phase, alternating phase, AV, view, preview visibility and colors,
recomputes the full emitted set and displayed routing-eligible subset
(stopped adds none and keeps preview; running continues time; paused stays
paused; held stays held at `t = 10` with `10N` retained set recomputed and no
new emission or resume); activating current level is a no-op; rapid selections
settle on the last level; popup stays open/fixed; closing by ×, Escape,
outside click, run-control click or new run never changes resolution or
writes config; session level retained across close/reopen, Stop, pause,
resume, held and new runs; next start re-reads config. Verify dual-popup
coexistence: both may be open in any state; independent positions/values/
lifetimes; primary-click scoping topmost → other visible part → control bar →
source hit target → viewport; inside either popup never closes/orbits/hits
source for the other; uncovered lower popup raises without changing top;
single outside click closes both independently without swallowing orbit or
control action; source hit target click acts only on source popup and is not
an outside click for resolution popup; run-control clicks and new-run/Stop
close both as outside clicks without swallowing action; automatic hold closes
neither; Escape closes only the focused/most-recent open popup, second Escape
closes the remaining; focus moves to remaining close control or view, never
hidden; each popup's tab order preserved and Tab moves between open popups in
z-order without trapping; opening raises resolution/does not steal focus;
minimum view is 260 × 432 px at DPR 1 and 2 with independent resize clamping,
no popup moving/resizing the other, and reachable controls/unobstructed run
controls in overlap cases. Verify right-click does not open the source popup
or trigger source actions, and cancellation/dismissal never changes values.

**Configuration (all keys):** Verify the shipped defaults
(`frame_handling = "drop"`, `preview_count = 4`, `resolution = 2`,
`alternating_existence = true`, `visible_phase_duration = 1`,
`imperceptible_phase_duration = 1`, `complementary_display = false`). Verify
each key's accepted values and fallback from the AD-10 table independently:
missing file/key, duplicate key, malformed line and invalid values (for
resolution: missing, non-integer, 0, negative, fractional, unsupported values
including 1 → baseline 1; for durations: only the exact value 1 is accepted,
while missing, non-numeric, zero, negative, non-finite, fractional or any
other non-1 value → alternating existence disabled if enabled; for booleans:
non-boolean → disabled; for preview count out of 3–5 → 4; for frame handling
invalid → Drop) affect only that key and never another key or color state.
Verify config edits apply only at next start and runtime resolution/AV/color
selections never write `src/config.toml`.

**Projection, rendering and performance:** Run repeatable checks at device
pixel ratios 1 and 2, at initial zoom and at least one zoom level above and
below it, for each offered resolution level. At a fixed frame, including held
frame 600, project the source and shells using the same view: at AV 1 the
source coincides with each shell's forward edge within raster rounding (at AV
1 and `t = 10`, every shell's forward edge equals the source at `x = 10`); at
AV 0.5 and 2 projected displacement and radius retain their world-space
ratio. Repeat after orbit, zoom and DPR change, and check the projected
source against the logical hit target and popup anchors in running, paused and
held states; verify held AV/resolution recomputation moves the hit target and
projected shells but not stored popup positions. Verify the initial shell's
physical size against the existing renderer at both DPRs. Verify displaced
overlapping shells at AV 0, 0.5, 1 and above 1 against a reference with all
routing-eligible positive-radius shells rendered (including both color
categories and shared-boundary starting-impulse precedence when complementary
display is on, and the `5(N+1)` visible-impulse set when it is off), including
after AV/resolution changes and at held `t = 10` where the full routing-eligible
displayed set per the render rules is present; check diffuse shading during
orbit, projected surfaces with outlines outside the viewport, natural opacity
accumulation and that complementary shells differ only by color. Verify the shading cache refreshes after color changes and
that resolution/color/routing changes never leave stale shell colors or
states. Measure performance before adding any optimization; verify the 60 fps
target and the configured frame-handling behavior at each offered resolution
level with no automatic density reduction.
