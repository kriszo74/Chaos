### DW-1: Session-backed accessibility tests do not capture QAccessibleAnnouncementEvent selection announcements or assert decorative accessible-client exclusion beyond the painted pair-preview check.
origin: spec-deferred 3e6e8e103809
location: src/session-popup-test.cpp
source_spec: `tickets/epic-g2-presentation/tickets/story-route-input-and-paint-through-one-view-result.md`
severity: medium
reason: The palette group/swatch roles/states and close/slider/field accessible names and states are covered, and the painted pair preview has no widget. Qt 6.12.1 in this build exposes no installable update handler for capturing announcement events in offscreen tests; real accessibility-bridge announcements remain a native human observation covered by the owner waiver.
status: open

### DW-2: Allowlist/inventory shared-file changes were executed from pre-recorded G2 removal triggers without a fresh Integration-owner sign-off in the unattended run.
origin: spec-deferred 38a5248f3b0a
location: tests/architecture/allowlist.json
source_spec: `tickets/epic-g2-presentation/tickets/story-route-input-and-paint-through-one-view-result.md`
severity: medium
reason: The Integration-owned inventory already records G2 removal triggers for the four retired bridge exceptions and the scope records the authorized paths, but no separate Integration decision receipt was obtained during unattended execution.
status: open

### DW-3: Integration-owned central TESTING.md still describes SpaceView and EmissionClock as the live desktop path until G1/G2 and its GUI test-file layout omits the two new G2 topic test sources.
origin: spec-deferred e1d2479e4207
location: TESTING.md
source_spec: `tickets/epic-g2-presentation/tickets/story-route-input-and-paint-through-one-view-result.md`
severity: medium
reason: tests/gui/TESTING.md documents the new selectors and G2 switch, but root TESTING.md (Integration-owned) still carries the pre-G2 wording in its desktop suite description and conventions and lists only src/space-view-test.cpp in the GUI test-file layout. The module guide forbids editing the central index; the fix needs an Integration-owned documentation update.
status: open

### DW-4: The orchestrator-added deferred-work.md is outside the trusted task scope, so the local verification scope check reports an out-of-scope path that build-auto cannot fix without touching the
origin: spec-deferred 0068cd1a7c99
location: tests/architecture/scopes/2-1-route-input-and-paint-through-one-view.json
source_spec: `tickets/epic-g2-presentation/tickets/story-route-input-and-paint-through-one-view-result.md`
severity: medium
reason: Commit ff15935 added _bmad-output/program-chaos-simulation/tickets/initiative-gui/deferred-work.md after the scope record was introduced. The trusted scope does not allow that path, and guard.py rejects widening allowed_paths relative to the introduction commit (untrusted-scope-rewrite). The existing deferred-work ledger entries are orchestrator-owned and must not be modified; an Integration/orchestrator decision is required before the scope gate can pass.
status: open

### DW-5: Integration-owner approval for the G3 shared allowlist, inventory and trusted scope changes is not recorded in this unattended run.
origin: spec-deferred d5daea353e9c
location: tests/architecture/allowlist.json
source_spec: `tickets/epic-g3-cleanup/tickets/story-remove-legacy-writers-after-parity-result.md`
severity: medium
reason: tests/architecture/allowlist.json, tests/architecture/inventory.md and tests/architecture/scopes/3-1-remove-legacy-writers-after-parity.json are Integration-owned shared policy paths; TESTING.md requires an Integration decision. The scope records GUI module-owner approval and the new test-only exception records GUI test-owner approval, but no human Integration decision was available; the check remains an operator action.
status: open

### DW-6: tests/architecture/isolation_matrix.py still carries the legacy GUI root-source copy branch and comment that predate the M1 relocation.
origin: spec-deferred 41f58cf91c6d
location: tests/architecture/isolation_matrix.py
source_spec: `tickets/epic-gui-source-relocation/tickets/story-relocate-gui-sources-with-native-parity-result.md`
severity: low
reason: stage_project() still copies src/*.cpp, src/*.h and src/*.toml for GUI rows with the comment "Legacy desktop sources stay directly under src/ until the GUI file move." After M1 only src/config.toml matches that loop; the loop remains functionally required for src/config.toml and no behavior defect is observed. The file is outside the 5.1 trusted task scope, so the comment/dead-filter cleanup is deferred to a future architecture-script change.
status: open
