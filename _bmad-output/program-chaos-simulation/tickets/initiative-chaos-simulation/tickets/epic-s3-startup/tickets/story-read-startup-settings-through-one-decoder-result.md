---
title: "Read startup settings through one decoder"
type: refactor
ticket: 1
created: '2026-12-27'
status: done
baseline_revision: 'f76a2a721e0e94b3fbe9d782ebbdce968ed7caaa'
route: full
route_source: auto
risk: high
review: thorough
review_source: pinned
lenses_ran: ["blind-hunter", "edge-case-hunter", "verification-gap", "intent-alignment", "repo-rules"]
review_loop_iteration: 0
followup_review_recommended: false
context:
  - "_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md"
  - "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"
  - "AGENTS.md"
  - "TESTING.md"
  - "REVIEW.md"
warnings: [oversized]
deferred: []
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04; INV-2, INV-4

**Problem:** Five separate Qt/QFile readers in `src/emission.cpp` each open the startup file and duplicate the startup rules, so the app and probe cannot share one startup read and a Qt-free consumer cannot decode configuration.

**Approach:** Add one Qt-free `chaos::simulation` startup decoder returning typed settings plus diagnostics, keep the five legacy readers as wrappers over it, switch `main.cpp` (app and probe) to one file read plus the decoder, and prove the legacy matrix, read-error discard, probe wiring and both build gates.

## Boundaries & Constraints

**Always:** INV-2 motion and INV-4 held endpoint behavior stay unchanged. Preserve all seven keys, their per-setting independent fallbacks, the three-key alternation group, quoted-key comments/malformed-line tolerance, exact bare `true`, numeric durations `1`/`1.0`/`01`/`1e0`, integer strictness, duplicate fallback scope, no write-back or hot reload, and AV/palette reset on each launch. The decoder uses standard C++ only and owns no I/O or Qt types. Retain the five legacy reader signatures and behavior.

**Never:** Do not change `src/config.toml`, geometry, roles, palette, clock, popups, probe output contract, or GUI behavior. Do not implement S4 `Simulation`/snapshot/classify or tools/presets. Do not remove legacy wrappers or weaken existing desktop checks. Do not require ambient files, Qt discovery or Qt Test in the decoder suite.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-01 | Decode valid forms | Shipped bytes, comments, whitespace, bare/quoted keys, unknown keys, malformed lines without one `=`, all valid values | Defaults replaced by parsed values; shipped => Drop/4/2/true/false; unknown/malformed ignored | No error expected |
| REQ-01 | Per-key validation | Missing/invalid/duplicate values; `resolution = 02`/`2.0`/quoted; preview outside 3..5 or `03`/float/quoted; unquoted frame handling; invalid alternating enable/duration | Only that setting or alternation group falls back; an independent valid key keeps its value; duplicate affects only its setting/group | Invalid/duplicate diagnostics |
| REQ-01 | Alternation group | Any missing/duplicate/invalid of `alternating_existence`, `visible_phase_duration`, `imperceptible_phase_duration`; durations `1`, `1.0`, `01`, `1e0` vs `"1"`; independent `complementary_display = true` | Group enables only when all three are present, unique and valid; complementary stays independent of alternation | Incomplete/invalid/duplicate diagnostics |
| REQ-02 | Read failure with partial bytes | Valid or partial bytes plus read-failure state | Partial bytes discarded; all fallback values returned (Drop/4/1/false/false) | Read-error diagnostic |
| REQ-03 | One startup read and probe wiring | App/probe process with shipped, supplied `--session-probe-config`, missing, malformed; two fresh probe processes | One file read feeds the decoder; supplied config applies, invalid/missing falls back; fresh processes reset AV and palette | Process exits cleanly |
| REQ-04 | Legacy wrappers and gates | Startup matrix through five legacy readers and decoder; Qt-free, desktop, session and startup gates | Every legacy result exactly equals the decoder setting; wrappers retained; config bytes unchanged; decoder suite runs without Qt or ambient files | Any mismatch or new skip blocks |

</intent-contract>

## Code Map

- `CMakeLists.txt` — adds startup sources to `chaos-simulation` and a plain C++ `startup-test` registered as `chaos-simulation-startup` under `BUILD_TESTING`, outside the GUI branch.
- `src/simulation/startup.h`, `src/simulation/startup.cpp` — new pure module in `namespace chaos::simulation`: move `FrameHandling`, add `SimulationConfig`, `DisplaySettings`, `StartupSettings`, `StartupDiagnostic`, `StartupParseResult` and `parseStartup(bytes, readFailed)`. No Qt, no file I/O.
- `src/emission.h`, `src/emission.cpp:35-188` — alias core `FrameHandling` and rewrite the five `read*` wrappers to open/read once, detect read error, call `parseStartup`, and return the matching legacy setting with unchanged signatures.
- `src/main.cpp:12-34` — read `configPath` once with `QFile`, pass bytes and read-error state to `parseStartup`, apply returned settings to `SpaceView` and `EmissionClock`; preserve probe argument parsing and output.
- `tests/simulation/startup-test.cpp` — new independent Qt-free decoder contract suite: legacy matrix, per-key/group independence, read-error discard, diagnostics, no file access.
- `src/space-view-test.cpp` — retain all existing configuration/probe tests; add focused legacy-reader-vs-decoder parity over the startup matrix and probe file-lookup/fallback wiring; existing two-process reset tests stay green.
- `TESTING.md`, `bmad-maintenance.md`, `AGENTS.md` — update suite roster, commands and decoder ownership to match `CMakeLists.txt`.

## Tasks & Acceptance

**Execution:**
- [x] `src/simulation/startup.h`, `src/simulation/startup.cpp` — implement one stateless decoder for the seven-key rule table, returning typed settings and field diagnostics; read failure short-circuits to all fallbacks before parsing bytes — single authoritative Qt-free owner.
- [x] `src/emission.h`, `src/emission.cpp` — move `FrameHandling` to the core with a compatibility alias; back the five legacy readers with one file read and the decoder, preserving exact legacy return types and edges — REQ-04 compatibility.
- [x] `src/main.cpp` — replace the five reader calls and repeated file opens with one read plus decoder application to view and clock for both app and probe — REQ-03 single read.
- [x] `CMakeLists.txt` — register startup sources/tests in the Qt-free target branch without changing GUI targets or test names.
- [x] `tests/simulation/startup-test.cpp` — add independent oracle/cases covering the I/O matrix, exact fallback combinations, read-error discard, diagnostics and absence of file I/O — primary decoder rule owner (AD-18).
- [x] `src/space-view-test.cpp` — add `startupDecoderLegacyParity` mapping the S0 startup cases through all five wrappers and decoder, and `startupDecoderProbeWiring` for probe file lookup/fallback; keep every existing test — adapter and startup-wiring ownership.
- [x] `TESTING.md`, `bmad-maintenance.md`, `AGENTS.md` — document `chaos-simulation-startup`, its ownership and updated suite roster.

**Acceptance Criteria:**
- REQ-01: WHEN `parseStartup` decodes valid startup bytes, the system shall return the architecture's pacing, preview, effective resolution, validated alternation enable and complementary settings.
- REQ-01: WHEN a key is missing, invalid or duplicated, the system shall fall back only that setting or the alternation group and preserve unrelated valid settings.
- REQ-01: WHEN phase durations use `1`, `1.0`, `01` or `1e0` with quoted keys and comments, the system shall accept them and reject quoted durations or `resolution = 02`.
- REQ-02: IF the input read fails, THEN the system shall discard any partial bytes and return every fallback value with a read-error diagnostic.
- REQ-03: WHEN the app or probe starts, the system shall read the configured file once and apply the same decoded settings to startup state.
- REQ-03: WHEN two fresh probe processes run, the system shall reset AV and palette while applying the supplied configuration.
- REQ-04: WHILE legacy wrappers remain, each wrapper shall return exactly the decoder's matching setting on the startup matrix, and the five results shall agree.
- REQ-04: WHEN the Qt-free, startup, session and desktop gates run, the system shall pass all registered suites without skipping checks, run decoder tests without Qt or ambient files, and leave `src/config.toml` byte-identical.
- INV-2, INV-4: WHEN the full desktop suites and startup gates run after the switch, the source motion and held endpoint behavior shall match the recorded baseline.

## Implementation Notes

- Added `src/simulation/startup.h`/`startup.cpp` as the single Qt-free seven-key decoder with typed `StartupSettings` and stable diagnostics; duration parsing and ASCII whitespace trimming are locale-independent. Read failure short-circuits before byte parsing and line endings handle `\n`, `\r\n` and lone `\r`.
- Moved `chaos::simulation::FrameHandling` into the core module and kept the alias in `emission.h`; the five legacy `read*` functions in `emission.cpp` now share one `QFile` read and `parseStartup` while preserving signatures and fallback behavior.
- `main.cpp` now reads the startup file once for both app and probe, passes bytes plus read-error state to the decoder, and applies returned settings to `SpaceView` and `EmissionClock`; existing probe flags/output are unchanged, and opt-in `--session-probe-startup` reports the applied settings (`frame_handling` via `EmissionClock::handling()`, `preview_count`, `resolution`, `alternating`, `complementary`) for tests.
- Added `startup-test` (`chaos-simulation-startup`) with embedded shipped bytes, no file access and strict diagnostic code/count assertions, plus `startupDecoderLegacyParity` and `startupDecoderProbeWiring` desktop tests; existing config/probe/reset checks are retained.
- Updated `TESTING.md`, `bmad-maintenance.md` and `AGENTS.md` suite rosters/ownership.
- Review patch pass (thorough): added the probe startup report and `EmissionClock::handling()` accessor, tightened diagnostics assertions (exact count/exclusivity and duplicate-invalid scope), replaced locale-dependent `std::isspace` with explicit ASCII whitespace, and added line-ending, duration and integer-boundary tests.
- Separate high-risk reviewer check: decoder diagnostics audit found stable codes emitted exclusively and matching the architecture table; suggested stricter count/exclusivity tests were applied. Rollback rehearsal at baseline `f76a2a721e0e94b3fbe9d782ebbdce968ed7caaa` (detached worktree) configured in 1.15 s, built in 31.93 s and passed 10/0/0 focused legacy startup/probe/reset tests in 0.83 s; worktree removed.
- Final verification: Qt-free configure/build/CTest passed 3/3 (`chaos-simulation`, `chaos-simulation-roles`, `chaos-simulation-startup`) in 0.39 s; desktop compile/build passed; CTest registered 5 suites; serial full desktop CTest passed 5/5 in 487.87 s with no skips; `src/config.toml` unchanged.
- Follow-up review patch pass (thorough): added a CRLF-without-final-newline wrapper parity case (lone CR remains covered by the pure decoder suite because `QFile::Text` normalizes line endings before decoding), added the accepted `1E0`/`1e+0`/`1.`/`1.e0` duration forms to the decoder suite, replaced the dead `expected` parameter in `isNumericDuration` with `isOneDuration`, replaced the magic preview-index expectation, made both new `writeConfig` test lambdas return `bool` checked with `QVERIFY`, added the compiled shipped-config probe startup report asserting all five settings, added `<cstddef>` to the decoder suite, and moved `startupDecoderProbeWiring` to the process-test category in `TESTING.md`.

### Extended test inventory (after S0/S2)

| Module / topic | Current selector / executable | Primary fault covered | Inputs / expectations / tolerance | Environment / overlap |
| --- | --- | --- | --- | --- |
| Simulation / startup decoding | `chaos-simulation-startup` (`startup-test`, `tests/simulation/startup-test.cpp`) | Wrong seven-key parse, per-key/group fallback, duplicate scope, quoted keys/comments/malformed lines, integer/duration grammar, line endings, read-error discard, diagnostic codes/counts. | Embedded shipped bytes and startup matrix: valid/invalid/duplicate/quoted keys, `1`/`1.0`/`01`/`1e0`/`+1`/`1.00`/`.1e1`/`0.1e1`/`10e-1`/`1e-0`, `resolution = 02`, readFailed partial bytes, CRLF/CR/EOF; exact settings and exact diagnostic code/count; no tolerance. | Qt-free plain C++, no file access or display, run from an empty CWD; primary decoder owner (AD-18). |
| Simulation / legacy wrapper adapters | `startupDecoderLegacyParity` plus retained S0 `configuration`, `previewConfiguration`, `startupResolutionAndAlternatingConfiguration`, `configIndependenceForColors` in `src/space-view-test.cpp` | Legacy reader drift, read-failure fallback plumbing, config write-back, cross-key contamination, shipped config drift. | Startup matrix through all five `read*` wrappers vs decoder on shipped/missing/directory/malformed/duplicate/quoted/invalid-plus-valid bytes; config bytes unchanged; exact enum/int/bool equality. | Qt offscreen harness default + DPR 2; wrappers retained per REQ-04; overlaps pure decoder rules with distinct adapter/file-I/O fault. |
| GUI / probe startup wiring and reset | `startupDecoderProbeWiring` plus retained `alternatingConfigurationAndIndependence`, `resolutionPopupSessionRetentionAndConfig`, `restartDoesNotPersistAv`, `restartDoesNotPersistColor` | Wrong `main.cpp` startup application for any of the five settings, config file lookup, probe output contract, process reset or persisted AV/palette. | Real `chaos-session-probe` processes with shipped/supplied/missing/malformed config, opt-in `--session-probe-startup` report asserting `frame_handling`/`preview_count`/`resolution`/`alternating`/`complementary`, supplied invalid per-key fallbacks, two fresh processes resetting AV/palette; exact stdout/exit codes, 5 s start/15 s finish timeouts. | Qt offscreen real processes default + DPR 2; combined supplied-config + reset fault distinct from retained default reset tests. |
| Simulation / startup session/clock behavior | Retained S0 `alternatingConfigurationAndIndependence` live clock/no-reload block and startup config use in `resolutionPopupSessionRetentionAndConfig` | Runtime reload, persistence across launch, wrong startup values in the live session/clock. | Unchanged S0 assertions with real `EmissionClock` and temp config edits. | Qt offscreen real timers default + DPR 2; retained unchanged. |

S0 startup selectors `configuration`, `previewConfiguration`, `startupResolutionAndAlternatingConfiguration`, `configIndependenceForColors`, `alternatingConfigurationAndIndependence`, `resolutionPopupSessionRetentionAndConfig`, `restartDoesNotPersistAv` and `restartDoesNotPersistColor` are all retained; the standalone decoder suite owns byte rules, while desktop tests own wrapper parity, file lookup, probe wiring and process reset. No existing check was dropped or weakened; added one Qt-free CTest suite and two desktop test functions.

### Comparable verification evidence

- Host / toolchain: Linux `7.0.0-56-generic` x86_64, Intel Core i3-5005U (4 logical CPUs), `g++ 13.3.0`, CMake/CTest 3.28.3, Qt 6.12.1, `CMAKE_BUILD_TYPE=Debug`; date 2026-12-27.
- Revision: baseline `f76a2a721e0e94b3fbe9d782ebbdce968ed7caaa` with the S3 story changes and review patches on top; all numbers are final post-patch runs.
- Qt-free gate: fresh `rm -rf build/chaos-core && cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON` configured in 0.3 s; build succeeded; `ctest --test-dir build/chaos-core --output-on-failure --no-tests=error` passed 3/3 in 0.39 s (`chaos-simulation` 0.06 s, `chaos-simulation-roles` 0.32 s, `chaos-simulation-startup` 0.00 s); direct `startup-test` from an empty CWD passed; `ldd` shows only libstdc++/libgcc/libc/libm and loader, no Qt.
- Desktop gate: `./src/compile.sh` and `cmake --build build/space-view --parallel 3` succeeded; `ctest --test-dir build/space-view -N` registered 5 tests (`chaos-simulation`, `chaos-simulation-roles`, `chaos-simulation-startup`, `space-view`, `space-view-dpr2`); serial `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` passed 5/5 in 487.87 s (`chaos-simulation` 0.06 s, `chaos-simulation-roles` 0.31 s, `chaos-simulation-startup` 0.00 s, `space-view` 225.14 s, `space-view-dpr2` 262.35 s), 0 failures and no skips.
- Focused desktop checks: `./build/space-view/space-view-test startupDecoderLegacyParity startupDecoderProbeWiring -platform offscreen` passed 4/4 harness entries (2 test functions + init/cleanup), 0 skipped.
- Startup bytes: `git diff --exit-code f76a2a721e0e94b3fbe9d782ebbdce968ed7caaa -- src/config.toml` clean.
- Coverage/skips: 0 skips; all six I/O & Edge-Case Matrix rows are covered and passed (decoder suite, wrapper parity, probe wiring, both gates); no legacy test removed or disabled.

## Plan Change Log

## Review Triage Log

### 2026-12-27 — Review pass
- verdicts: 26 findings — high 0, medium 5, low 13, false 8, maybe-false 0
- findings:
  - `[medium]` `[patch]` Blind hunter: result lacks the migration-plan Extended test inventory and S0 selector mapping — appended the inventory mapping S0 startup selectors to the decoder, wrapper-parity and probe-wiring paths.
  - `[medium]` `[patch]` Blind hunter: result lacks Comparable verification evidence (host, toolchain, revision, suite/DPR timings, skips, coverage) — appended the measured evidence and linkage proof.
  - `[medium]` `[patch]` Blind hunter: high-risk story Notes require a separate diagnostics audit and rollback rehearsal — completed both with a separate reviewer (diagnostics contract clean; baseline worktree rollback passed 10/0/0 focused tests) and recorded them.
  - `[low]` `[reject]` Blind hunter: result task checkboxes still `[ ]` at `in-review` — plan-only bookkeeping; all tasks are ticked at Finalize, no code defect.
  - `[false]` `[reject]` Blind hunter: `main.cpp` discards `startup.diagnostics` — no user-facing diagnostic output is required by the intent or architecture; diagnostics are tested directly and GUI owns later presentation.
  - `[low]` `[reject]` Blind hunter: `main.cpp` and `emission.cpp` duplicate QFile open/read/error logic — extracting a shared Qt helper adds production surface; both paths are identical and read-failure/parity tested; not worth the complexity.
  - `[low]` `[patch]` Blind hunter: `trim()` used locale-dependent `std::isspace` — replaced with an explicit ASCII whitespace set in `startup.cpp`.
  - `[low]` `[patch]` Blind hunter: startup-test lacks final-line-without-newline, CRLF and lone-CR cases — added all three line-ending tests and aligned line splitting.
  - `[low]` `[patch]` Blind hunter: startup-test lacks complex duration branches — added `+1`, `1.00`, `.1e1`, `0.1e1`, `10e-1`, `1e-0` and malformed/overflow exponent tests.
  - `[low]` `[patch]` Blind hunter: startup-test lacks strict-integer boundary/overflow cases — added `INT_MIN`, `INT_MAX`, just-outside values and `+0`/`-0` tests.
  - `[medium]` `[patch]` Blind hunter: probe startup wiring test only observes alternating/complementary, leaving `frame_handling`/`preview_count`/`resolution` unverified through `main.cpp` — added opt-in `--session-probe-startup` report (existing flags/output unchanged), `EmissionClock::handling()` accessor and assertions for supplied and fallback settings.
  - `[false]` `[reject]` Blind hunter: embedded shipped bytes are not tied to `src/config.toml` — intentional to run the decoder suite without ambient files; actual shipped values are pinned by existing desktop shipped-config tests.
  - `[low]` `[patch]` Blind hunter: "absence of file I/O" claim unverified — ran `startup-test` from an empty CWD and recorded the no-file/no-Qt source and linkage check.
  - `[low]` `[reject]` Blind hunter: Code Map line numbers are stale after the refactor — plan-only planning anchors; no code defect.
  - `[low]` `[reject]` Blind hunter: `AGENTS.md` verification anchor still names `aba43df` — date is current; an anchor naturally names the prior verified revision and cannot cite its own future commit.
  - `[false]` `[reject]` Blind hunter: seven repeated key blocks instead of a declarative table — explicit blocks keep the three-key group semantics clear and are fully tested; no named harm.
  - `[low]` `[reject]` Blind hunter: new probe helper duplicates reset checks — the combined supplied-config-plus-reset fault is distinct from existing default reset tests; no weakening and no refactor needed.
  - `[low]` `[reject]` Edge case: exact decimal duration check rejects values that round to 1.0 in double (e.g. `0.99999999999999999`) while legacy `toDouble` accepted them — architecture says numeric value exactly 1; the 17-digit rounding edge is not a realistic config and fixing it would reintroduce locale-sensitive double parsing.
  - `[medium]` `[patch]` Verification gap: startup `frame_handling`/`preview_count`/`resolution` application through the real startup path is unverified — same root cause as the blind-hunter probe finding; fixed with the opt-in probe startup report asserting `EmissionClock::handling()` and view state across supplied/fallback configs.
  - `[low]` `[reject]` Verification gap: partial-bytes read failure is tested only through the decoder contract, not through `QFile` wrappers — REQ-02 verification assigns partial-byte read error to the decoder contract test (passes), wrappers/main pass `readFailed` directly, and missing/unreadable paths are parity-tested; forcing a mid-file QFile error needs an intrusive seam.
  - `[low]` `[patch]` Verification gap: duplicate `frame_handling` diagnostic code is not pinned — split invalid/duplicate cases and assert exact `invalid-value`/`duplicate-key` code and count 1.
  - `[false]` `[reject]` Intent alignment: read-error surface is a precomputed flag rather than decoder-observed I/O — architecture contract is `parseStartup(bytes or read error)` and decoder owns no I/O; the verification table assigns the read-error contract test to the decoder.
  - `[false]` `[reject]` Intent alignment: pure suite embeds shipped bytes instead of reading the file — Qt-free suite must run without ambient files; desktop suites pin the actual file and wrapper parity.
  - `[false]` `[reject]` Intent alignment: diagnostics add a contract beyond the intent — the architecture explicitly requires field diagnostics and stable reason codes; tests pin the chosen documented codes.
  - `[false]` `[reject]` Intent alignment: app startup is not separately observed, only probe — both share the same `main.cpp` startup path; the probe is the test seam and now reports every applied startup setting.
  - `[false]` `[reject]` Intent alignment: S0 mapping splits byte rules and wrapper/shipped checks across surfaces — deliberate AD-18 ownership (decoder rules vs adapters/file/wiring), and both paths are documented and exercised.

### 2026-12-27 — Follow-up review pass
- verdicts: 24 findings — high 0, medium 0, low 14, false 10, maybe-false 0
- findings:
  - `[false]` `[reject]` Blind hunter: `main.cpp` reports `preview_count` from `previewCircles().size()`, which can be empty if size/phase/frame state differs — refuted: at the probe report the fresh view is resized to 960x640 with phase `Stopped` and frame 0, so `previewCircles()` returns `previewCount_` entries; the probe wiring test asserts `5` and `4`.
  - `[low]` `[reject]` Blind hunter: `emission.cpp` / Implementation Notes "share one QFile read" wording is imprecise — the shared `readStartupFile` helper performs one `QFile` read per wrapper call and the Code Map already says each wrapper opens/reads once; plan wording only, no code defect.
  - `[false]` `[reject]` Blind hunter: embedded shipped bytes are not tied to `src/config.toml` — carried: prior pass ruled false (the pure suite must stay file-free; desktop tests pin the actual shipped values).
  - `[false]` `[reject]` Blind hunter: duplicate-invalid diagnostic exclusivity is tested only for `resolution` — refuted: `frame_handling`, `preview_count` and `complementary_display` duplicate cases assert `duplicate-key` and not `invalid-value`, alternation duplicates assert exact count 1 (so no second diagnostic), and duplicate-invalid `resolution` asserts `duplicate-key` without `invalid-value`.
  - `[low]` `[patch]` Blind hunter: `startupDecoderLegacyParity` cases use only LF line endings — added a CRLF case with no trailing newline; lone CR stays owned by the pure decoder suite because `QFile::Text` normalizes line endings before the wrapper's decoder.
  - `[low]` `[patch]` Blind hunter: duration tests miss `1E0`, `1e+0`, `1.` and `1.e0` — added all four accepted forms to the valid duration matrix.
  - `[low]` `[patch]` Blind hunter: `isNumericDuration(expected)` has an always-1.0 dead parameter — replaced with `isOneDuration` and removed the parameter and its dead check.
  - `[low]` `[reject]` Blind hunter: diagnostic order is undocumented and untested — architecture sets no order; tests consume diagnostics by field/code membership and no consumer relies on vector order, so there is no defect.
  - `[false]` `[reject]` Blind hunter: result lacks a `## Requirement Coverage` section found in sibling results — premise false: only 1 of 18 sibling result files has one (a range-notation trace repair); this story cites literal REQ/INV IDs and the plan-only finding names no code defect.
  - `[low]` `[reject]` Blind hunter: Code Map line numbers are stale — carried: prior pass ruled low/reject (plan-only planning anchors; no code defect).
  - `[low]` `[reject]` Blind hunter: `TESTING.md` "absence of file I/O" claim lacks an automated check — carried: prior pass patched this via the empty-CWD run and source/linkage check; re-verified `ldd` shows only standard C/C++/math libraries and `startup-test` passes from an empty CWD.
  - `[low]` `[patch]` Blind hunter: expected preview count derived from `text[16] - '0'` magic index — replaced with explicit `previewTexts` / `previewValues` arrays.
  - `[low]` `[patch]` Blind hunter: `QVERIFY`/`QCOMPARE` inside `writeConfig` lambdas returns only from the lambda — both new lambdas now return `bool` and every call site asserts `QVERIFY(writeConfig(...))`.
  - `[low]` `[patch]` Blind hunter: `TESTING.md` groups `startupDecoderProbeWiring` with pure rule tests — moved it to the process-test bullet and noted that it launches real `chaos-session-probe` processes.
  - `[low]` `[patch]` Blind hunter: `startup-test.cpp` uses `std::size_t` without including `<cstddef>` — added the explicit include.
  - `[low]` `[reject]` Edge case: exact decimal duration rejects near-1 rounding edge — carried: prior pass ruled low/reject (architecture requires numeric value exactly 1; locale-independent decimal parsing is intentional).
  - `[false]` `[reject]` Intent alignment: wrapper parity uses a partial matrix while the decoder suite owns byte rules (split S0 ownership) — carried: prior pass ruled false (deliberate AD-18 ownership; decoder rules vs adapters/file/wiring).
  - `[low]` `[reject]` Intent alignment: legacy edge divergences (exact decimal vs `QString::toDouble`; ASCII trim vs `QString::trimmed`) — carried: prior pass ruled the exact-decimal edge low/reject; explicit ASCII trim is intentional and locale-independent.
  - `[false]` `[reject]` Intent alignment: read failure is a precomputed `readFailed` flag and partial-byte error is synthetic — carried: prior pass ruled false (architecture contract is `parseStartup(bytes, readFailed)` with no I/O; the verification table assigns the decoder contract test).
  - `[false]` `[reject]` Intent alignment: one-read behavior is structural only and no test counts opens — refuted as a defect: `main.cpp` opens `configPath` once for both app and probe; tests observe the applied settings for supplied and missing config, and no second read exists.
  - `[false]` `[reject]` Intent alignment: app startup is not separately observed, only the probe — carried: prior pass ruled false (both share the same `main.cpp` startup path; the probe is the test seam).
  - `[low]` `[patch]` Intent alignment: shipped config through the probe checks only alternating/complementary, not all five settings — added a default-config `--session-probe-startup` probe check asserting `drop`/`4`/`2`/`true`/`false`.
  - `[false]` `[reject]` Intent alignment: probe output contract extended by `--session-probe-startup` and `EmissionClock::handling()` — additive opt-in report leaves existing probe flags and output byte-identical (existing probe tests pass unchanged) and is the observation seam required for REQ-03.
  - `[false]` `[reject]` Intent alignment: `config.toml` byte identity is verified by a git diff verification command, not a test — the plan Verification explicitly runs `git diff --exit-code <baseline> -- src/config.toml` and it passed; no in-test assertion is needed.

## Design Notes

Keep one parser: all five legacy readers become thin wrappers over the same bytes decoder, and `main.cpp` reads once for both app and probe. Move `FrameHandling` into `chaos::simulation` and keep `using chaos::simulation::FrameHandling;` in `emission.h` so existing callers compile unchanged. Diagnostics are `{field, code}` entries with stable codes `read-error` (field `startup`), `invalid-value`, `duplicate-key`, and `incomplete-group` (alternation group); missing keys without a group error produce no diagnostic. A read error bypasses byte parsing entirely. Example: `resolution = 02` plus `preview_count = 5` yields resolution 1, preview 5; `alternating_existence = true` with missing duration yields alternation off while `complementary_display = true` stays true.

## Verification

**Commands:**
- `rm -rf build/chaos-core && cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON` — expected: pure configure succeeds without Qt.
- `cmake --build build/chaos-core --parallel 3` — expected: `chaos-simulation`, geometry, roles and startup tests build.
- `ctest --test-dir build/chaos-core --output-on-failure --no-tests=error` — expected: `chaos-simulation`, `chaos-simulation-roles`, `chaos-simulation-startup` pass.
- `./build/chaos-core/startup-test` — expected: decoder suite passes with no files or display required.
- `./src/compile.sh` — expected: desktop configure/build succeeds.
- `cmake --build build/space-view --parallel 3` — expected: all desktop targets build.
- `ctest --test-dir build/space-view -N` — expected: pure suites plus `space-view` and `space-view-dpr2` registered.
- `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` — expected: all registered suites pass at both DPRs, no skips.
- `./build/space-view/space-view-test startupDecoderLegacyParity startupDecoderProbeWiring -platform offscreen` — expected: focused startup parity and probe wiring checks pass.
- `git diff --exit-code f76a2a721e0e94b3fbe9d782ebbdce968ed7caaa -- src/config.toml` — expected: no startup-file change.


## Auto Run Result

Status: built

### Summary

The seven startup keys decode through one Qt-free `chaos::simulation::parseStartup` implementation returning typed settings and stable diagnostics. The five legacy readers remain as compatibility wrappers over the same read path, while `main.cpp` reads the startup file once for both the desktop app and `chaos-session-probe` and applies the decoded settings to `SpaceView` and `EmissionClock`. Added the standalone Qt-free decoder suite and desktop parity/probe-wiring checks; no production GUI behavior or `src/config.toml` bytes changed.

### Files changed

- `src/simulation/startup.h`, `src/simulation/startup.cpp` — new Qt-free seven-key decoder, settings types, diagnostics, read-error discard and `isOneDuration`.
- `src/emission.h`, `src/emission.cpp` — core `FrameHandling` alias, `EmissionClock::handling()` accessor and five legacy readers backed by one file read plus the decoder.
- `src/main.cpp` — single startup read and decoder application for app and probe; opt-in probe-only startup report flag.
- `tests/simulation/startup-test.cpp` — independent Qt-free decoder contract suite with no file access.
- `src/space-view-test.cpp` — `startupDecoderLegacyParity` and `startupDecoderProbeWiring` while retaining all existing config/probe/reset tests.
- `CMakeLists.txt` — startup sources in `chaos-simulation`; `startup-test` registered as `chaos-simulation-startup`.
- `TESTING.md`, `bmad-maintenance.md`, `AGENTS.md` — updated suite roster, commands and ownership.
- `_bmad-output/.../story-read-startup-settings-through-one-decoder-result.md` — plan, notes, inventory, evidence, triage logs and result.

### Review findings

- First pass: 26 findings — patched 11 (medium 5, low 6), deferred 0, rejected 15 (false 8, low 7). Rejected findings and reasons are recorded in the first Review Triage Log entry.
- Follow-up pass (thorough): 24 findings — patched 8 (high 0, medium 0, low 8), deferred 0, rejected 16 (false 10, low 6), all recorded in the follow-up triage entry. Patches: CRLF-without-final-newline wrapper parity case, extra duration forms, `isOneDuration` simplification, explicit preview expectations, bool-returning `writeConfig` lambdas, shipped-config probe startup report, `<cstddef>` include and `TESTING.md` probe-test grouping.
- Deferred: 0 new items (`deferred` remains empty); no existing deferred-ledger entry was modified.
- Follow-up review recommendation: `false` — this follow-up pass patched no high finding; all patched entries were low and the work has converged.

### Verification performed

- Qt-free gate: fresh configure/build and CTest 3/3 passed in 0.39 s (`chaos-simulation`, `chaos-simulation-roles`, `chaos-simulation-startup`); `startup-test` passed directly from an empty CWD; `ldd` shows only standard C/C++/math libraries.
- Desktop gate: `./src/compile.sh` and `cmake --build build/space-view --parallel 3` passed; CTest registered 5 suites; serial full run passed 5/5 in 490.27 s with 0 failures and 0 skips.
- Focused desktop tests: `startupDecoderLegacyParity startupDecoderProbeWiring` passed 4/4 harness entries at DPR 1 and DPR 2.
- `git diff --exit-code f76a2a721e0e94b3fbe9d782ebbdce968ed7caaa -- src/config.toml` clean.
- Rollback rehearsal and separate diagnostics audit from the first pass remain recorded in Implementation Notes.

### Residual risks

- `QFile::Text` normalizes line endings before wrapper decoding; lone-CR byte handling is owned and tested by the pure decoder suite, while wrapper parity pins LF/CRLF files.
- The pure decoder suite embeds shipped bytes to remain file-independent; shipped-config desktop parity and the probe startup check guard those values.
- Native X11 GUI check was not run because no popup, overlay, layout, minimum-size or input behavior changed.
