---
title: "Source Interaction testing guide"
owner: source-interaction
status: planned
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Source Interaction testing guide

**Owner:** Source Interaction module owner. This guide is subordinate to the Integration-owned [central index](../../TESTING.md) and references its shared rules instead of overriding them.

## Owned behaviors and coverage boundary

Source Interaction is the planned Qt-free leaf that will own scientific calculations on supplied values and replaceable model implementations when specified. It excludes dependencies on other Chaos modules, Qt, run state, time advancement, persistence and presentation; Simulation is its only eventual production consumer.

Current state: the module target and source tree do not exist yet (L1 will add `src/source-interaction/` and its minimal public boundary). No Source Interaction test files, targets, executable names, CTest cases or suites are registered yet. Do not invent Source Interaction suite names or commands before L1 registers them.

## Planned gates

- No Source Interaction suite currently runs in the Qt-free or desktop CTest roster, so there is no module-specific command to run today.
- When L1 lands, it must add the independent Qt-free boundary and module-local test, build the target and compile its public surface without any other Chaos module, run its own test, and reject reverse includes or links; Integration reserves root CMake registration. Update the central index, CMake registration and this guide together through an Integration decision.
- Until then, changes to this guide are documentation-only and require the parity/scope check from the central verification sequence; guard details and exception ownership stay in [tests/architecture/inventory.md](../architecture/inventory.md).

## Outside-module checks

- Root CMake, shared fixtures, central `TESTING.md`, allowlist, inventory and shared scripts are Integration-controlled or shared paths; do not change them from this guide without an Integration decision.
- Source Interaction must not import Simulation or any other module type; shared API/value or fixture changes affect its boundary only through an Integration decision and the future L1 proof.
- Do not add a `tests/architecture/TESTING.md`.

## When to run

| Change type | Required suites or decision |
| --- | --- |
| Documentation-only change to this guide | No runtime suite exists or is rerun; run the documentation parity/scope check. |
| Planned module-private Source Interaction change (boundary, target or this guide; after L1 registers the module and test) | Run the module-local Source Interaction test with no other Chaos module on its dependency closure; Integration reserves root registration and decides the central gate update. Until L1 lands, no suite exists. |
| Shared API/value change affecting the planned leaf | Provider and consumer module suites plus an Integration decision; Source Interaction must not acquire a reverse dependency, and no Source Interaction suite runs until L1 lands. |
| Shared-fixture change (`tests/simulation/fixtures.h`) | Source Interaction must not import Simulation types or fixtures; Simulation test owner runs the shared-fixture gate rule and Integration decides any future boundary impact; no Source Interaction suite exists yet. |
| Global shared-file change (`TESTING.md`, root CMake, `AGENTS.md`, `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, shared scripts) | Do not edit here; requires an Integration decision and central gates. |
