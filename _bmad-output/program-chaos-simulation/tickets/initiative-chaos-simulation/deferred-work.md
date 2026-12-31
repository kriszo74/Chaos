# Deferred Work

### DW-1: TESTING.md's test-navigation map is stale: it omits the new shellOpacityFactor helper and still says src/space-view-test.cpp is about 4,400 lines while it is 4,699 lines.
origin: spec-deferred 4659422753e3
location: TESTING.md:16
source_spec: `tickets/epic-resolution-increase/tickets/story-configure-startup-resolution-and-render-denser-impulse-spheres-result.md`
severity: low
reason: TESTING.md lines 16 and 22 list the file length and shared helpers; the 6.1 test change added shellOpacityFactor at src/space-view-test.cpp:271 and 317 lines. The workflow defers fixes that edit agent-context documentation.
status: done 2026-12-27
resolution: helper inventory replaced with grep pointer by 10.1 retrospective

### DW-2: The repo-rules thorough review lens in _bmad/custom/bmad-build-auto.toml tells reviewers to report violations of REVIEW.md Always check and Skip rules, but REVIEW.md has no Skip rules section.
origin: spec-deferred 52bc73a8d233
location: _bmad/custom/bmad-build-auto.toml:23
source_spec: `tickets/epic-resolution-increase/tickets/story-configure-startup-resolution-and-render-denser-impulse-spheres-result.md`
severity: low
reason: REVIEW.md defines only an "Always check" section (lines 7-11); the custom lens prompt at _bmad/custom/bmad-build-auto.toml:23 references "Always check and Skip rules". The workflow defers fixes that edit agent-context rule files.
status: done 2026-12-27
resolution: repo-rules lens wording corrected by 10.1 retrospective

### DW-3: Update AGENTS.md "Running and verifying" after this story to mention the Qt-free chaos-simulation suite, the CHAOS_BUILD_GUI gate and the new geometry test executable.
origin: spec-deferred 0b715a0e5063
location: AGENTS.md:48
source_spec: `tickets/epic-s1-geometry/tickets/story-extract-geometry-behind-the-desktop-helper-result.md`
severity: low
reason: AGENTS.md:48 still says the automated suite runs only the default and DPR 2 offscreen Qt cases, while CTest now registers chaos-simulation as a third case and TESTING.md documents the Qt-free gate. The fix edits an agent-context file, so review triage defers it.
status: done 2026-12-27
resolution: resolved by 10.1 retrospective: AGENTS.md Running and verifying updated

### DW-4: Update AGENTS.md "Running and verifying" to mention the Qt-free chaos-simulation and chaos-simulation-roles CTest suites and the CHAOS_BUILD_GUI gate.
origin: spec-deferred 5e8ecb1d4521
location: AGENTS.md:48
source_spec: `tickets/epic-s2-roles/tickets/story-classify-shells-without-qt-result.md`
severity: low
reason: AGENTS.md:48 still says the automated suite runs only the default and DPR 2 offscreen Qt test cases, while CTest registers chaos-simulation and chaos-simulation-roles as Qt-free cases and TESTING.md documents the Qt-free gate. The fix edits an agent-context file, so review triage defers it.
status: done 2026-12-27
resolution: resolved by 10.1 retrospective: AGENTS.md Running and verifying updated

### DW-5: Complete or explicitly waive the S0 (8.1) human native visual inspection.
origin: retrospective 8.1
location: _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-s0-baseline/tickets/story-capture-the-green-desktop-baseline-result.md:12
source_spec: `tickets/epic-s0-baseline/tickets/story-capture-the-green-desktop-baseline-result.md`
severity: medium
reason: Story 8.1 is hitl: true and records the human visual native inspection as NOT PERFORMED; its warning still says S1 must not start pending human sign-off, yet commits b014557 and 3d21b57 marked the story and epic done and S1 proceeded. Track the human check or an explicit waiver before the next native GUI gate.
status: done 2026-12-27
resolution: owner checked the running Chaos app on 2026-12-27 and accepted it as the human native visual sign-off

### DW-6: List direct-run commands for geometry-test, roles-test and startup-test alongside schedule/state/snapshot in AGENTS.md.
origin: spec-deferred 477d313d1e3f
location: AGENTS.md:48
source_spec: `tickets/epic-s4-simulation/tickets/story-run-deterministic-state-and-retain-snapshots-result.md`
severity: low
reason: REVIEW.md Always check rule 4 requires AGENTS.md commands to match CMakeLists.txt; CMakeLists registers six Qt-free test targets, while AGENTS.md:48 lists direct-run commands only for schedule-test, state-test and snapshot-test.
status: done 2026-12-28
resolution: resolved by pointing AGENTS.md to TESTING.md as the single suite-roster and command source; removed the partial duplicate command list

### DW-7: The P2 scope record's allowed_paths are broader than the files changed (src/interaction/** and tests/architecture/**).
origin: spec-deferred 1b0665865490
location: tests/architecture/scopes/13-2-isolate-approved-simulation-values.json
source_spec: `tickets/epic-shared-migration-verification/tickets/story-isolate-approved-simulation-values-result.md`
severity: medium
reason: The trusted first commit a7886be fixed those patterns; narrowing them in a follow-up commit is rejected by the exact-pattern trusted-scope check as untrusted-scope-rewrite. The integration owner can tighten the scope policy or supersede the scope record in P4 without changing P2.
status: done 2026-12-31
resolution: resolved by sweep bundle dw-decision-dw-7
resolution-undo: ad9eb0c32b0ad8d03b4576cc951a8655596905bab5faefba8f83ae9bdaf79e26 2026-12-31 7374617475733a206f70656e
decision: 2026-12-31 Narrow the P2 scope record and add a narrowing fixture — Narrow tests/architecture/scopes/13-2-isolate-approved-simulation-values.json to the exact paths changed in a7886be, add a positive narrowing-scope fixture to tests/architecture/test_guards.py proving a subset passes while widening still fails, and record the narrowing rule in tests/architecture/inventory.md.

### DW-8: Complete the space view's interactive desktop check of orbit, zoom, responsiveness, projection and lighting when story 2.2 provides a visible shell.

origin: migrated from legacy ledger ("tickets/epic-point-emission/tickets/story-visible-fixed-point-plan.md" quick review, 2026-12-23), 2026-12-31
location: src/space-view.cpp
reason: Complete the space view's interactive desktop check of orbit, zoom, responsiveness, projection and lighting when story 2.2 provides a visible shell. The Qt minimal platform captured shading changes during drag and an unchanged six-pixel point after zoom; the camera scale changed in the automated test, but the only visible object has a fixed screen diameter, and no desktop display was available to assess live interaction.
status: done 2026-12-31
resolution: closed by human decision: Close: the 2026-12-24 user inspection of the running program (zoom, orbit and drag-reactive lighting) plus the passing native X11 space-view-test suite cover orbit, zoom, projection and lighting; perceived latency was explicitly left unmeasured and is waived.
decision: 2026-12-31 Close on recorded user inspection and native X11 checks — Close: the 2026-12-24 user inspection of the running program (zoom, orbit and drag-reactive lighting) plus the passing native X11 space-view-test suite cover orbit, zoom, projection and lighting; perceived latency was explicitly left unmeasured and is waived.
