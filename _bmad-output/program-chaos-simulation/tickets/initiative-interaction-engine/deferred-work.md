### DW-1: The architecture spine and migration plan still describe pre-P2/P3 broad src exports and removed Interaction header paths.
origin: spec-deferred 24544f89c044
location: _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md:82; _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md:90
source_spec: `tickets/epic-session-facade-isolation/tickets/story-publish-the-isolated-session-facade-result.md`
severity: low
reason: Both are frozen status: final context documents (inspected_revision 9bd9fac, updated 2026-12-29) outside the trusted P3 scope allowed_paths; their stale export and path claims predate P3 (P2 already changed Simulation paths/exports).
status: done 2026-12-31
resolution: resolved by sweep bundle dw-decision-dw-1
resolution-undo: a8e8d712083ce0481cd4198d211de8a42933af0c51f9f7f924b3f88e93652817 2026-12-31 7374617475733a206f70656e
decision: 2026-12-31 Refresh the two frozen docs to current module layout — Update the stale export/include-root and Interaction/Simulation header-path claims in the architecture spine and migration plan to match the current post-P3 tree, and refresh their updated/inspected_revision metadata while leaving design decisions and history intact.
decision: 2026-12-31 Refresh the two frozen docs to current module layout — Update the stale export/include-root and Interaction/Simulation header-path claims in the architecture spine and migration plan to match the current post-P3 tree, and refresh their updated/inspected_revision metadata while leaving design decisions and history intact.
