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
