---
title: "Tools testing guide"
owner: tools
status: planned
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Tools testing guide

**Owner:** Tools module owner. This guide is subordinate to the Integration-owned [central index](../../TESTING.md) and references its shared rules instead of overriding them.

## Owned behaviors and coverage boundary

Tools will own the test engine, catalogue, immutable presets, experiment validation, execution, evaluation, comparison and reports as planned by the architecture spine and migration plan. Tools excludes GUI, Qt, Interaction, live session access, duplicate physics and implicit desktop settings; its planned library and CLI are Qt-free and isolated from Interaction.

Current state: alongside this guide, `tests/tools/` contains only the placeholder `CMakeLists.txt`. No Tools test files, targets, executable names, CTest cases or suites are registered yet. Do not invent Tools suite names or commands before T1–T3 register them.

## Planned gates

- No Tools suite currently runs in the Qt-free or desktop CTest roster, so there is no Tools-specific command to run today.
- When T1–T3 land, the owning Tools implementation must follow the migration plan's Tools gate (typed library results compared with CLI/report output, fresh isolated simulations, error exits and storage checks) and update the central index, CMake registration and this guide together through an Integration decision.
- Until then, changes to this guide are documentation-only and require the parity/scope check from the central verification sequence; guard details and exception ownership stay in [tests/architecture/inventory.md](../architecture/inventory.md).

## Outside-module checks

- Root CMake, `tests/tools/CMakeLists.txt` registration, shared fixtures, central `TESTING.md`, allowlist, inventory and shared scripts are Integration-controlled or shared paths; do not change them from this guide without an Integration decision.
- Shared Simulation/Interaction API/value changes that future Tools will consume require the provider and consumer guides' suites plus an Integration decision; no Tools suite exists to run yet.
- Do not add a `tests/architecture/TESTING.md`.

## When to run

| Change type | Required suites or decision |
| --- | --- |
| Documentation-only change to this guide | No runtime suite exists or is rerun; run the documentation parity/scope check. |
| Planned module-private Tools change (boundary, library, CLI or this guide; after T1 registers tests) | Run the Tools suites registered by that story and the migration-plan Tools gate once present; until registration lands, no Tools suite exists and an Integration decision covers root CMake/test registration. |
| Shared API/value change affecting future Tools | Provider module suites plus an Integration decision; no Tools suite runs until T1–T3 register one. |
| Shared-fixture change (`tests/simulation/fixtures.h`) | No registered Tools suite consumes it yet; Simulation test owner runs the shared-fixture gate rule and Integration decides any future Tools consumption. |
| Global shared-file change (`TESTING.md`, root CMake, `AGENTS.md`, `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, shared scripts) | Do not edit here; requires an Integration decision and central gates. |
