---
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Testing

## Build options

- `CHAOS_BUILD_GUI` (default `ON`) gates Qt discovery (`find_package(Qt6 ...)` / `qt_standard_project_setup()`) and all GUI targets (`space-view`, `chaos`, `space-view-test`, `chaos-session-probe`). With `-DCHAOS_BUILD_GUI=OFF`, only the standard C++ `chaos-simulation` library and its non-Qt tests are available.
- `BUILD_TESTING` (CTest default `ON`) is independent of `CHAOS_BUILD_GUI`. It controls test registration: `chaos-simulation`, `chaos-simulation-roles` and `chaos-simulation-startup` are built and registered in Qt-free builds, while `space-view` and `space-view-dpr2` require both `BUILD_TESTING=ON` and `CHAOS_BUILD_GUI=ON`.

## Suites and commands

- `ctest --test-dir build/space-view --output-on-failure` runs the default offscreen suite, the DPR 2 offscreen suite (`QT_SCALE_FACTOR=2`) and the Qt-free `chaos-simulation`, `chaos-simulation-roles` and `chaos-simulation-startup` suites; all must pass before a story is done.
- The full desktop suite takes about 8–9 minutes (the two offscreen Qt suites dominate); use a long shell timeout (for example 1000 s), run it sequentially, and use focused test functions while iterating.
- Qt-free core configure, build and test gate:
  `cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-core --parallel 3 && ctest --test-dir build/chaos-core --output-on-failure --no-tests=error`.
  It must succeed without Qt discovery; the pure `chaos-simulation` target and its tests use standard C++ only, and CTest requires `chaos-simulation`, `chaos-simulation-roles` and `chaos-simulation-startup` to pass.
- The Qt-free geometry test builds as `geometry-test`, registered in CTest as `chaos-simulation`. Run it directly with `./build/chaos-core/geometry-test` (or `./build/space-view/geometry-test` in the desktop build), or via `ctest --test-dir build/chaos-core -R '^chaos-simulation$' --output-on-failure`.
- The Qt-free roles test builds as `roles-test`, registered in CTest as `chaos-simulation-roles`. Run it directly with `./build/chaos-core/roles-test` (or `./build/space-view/roles-test` in the desktop build), or via `ctest --test-dir build/chaos-core -R '^chaos-simulation-roles$' --output-on-failure`.
- The Qt-free startup decoder test builds as `startup-test`, registered in CTest as `chaos-simulation-startup`. Run it directly with `./build/chaos-core/startup-test` (or `./build/space-view/startup-test` in the desktop build), or via `ctest --test-dir build/chaos-core -R '^chaos-simulation-startup$' --output-on-failure`. It needs no Qt, display or ambient files.
- Run one desktop test function while iterating: `./build/space-view/space-view-test <function> [-platform offscreen]`; prefix `QT_SCALE_FACTOR=2` for DPR 2.
- `cmake --build build/space-view --parallel 3` builds all targets, including the tests and `chaos-session-probe` (a test-only two-process probe compiled from `src/main.cpp` with `CHAOS_SESSION_PROBE=1`).
- Native GUI checks use `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh`; run native GUI tests sequentially on `DISPLAY=:0`, never concurrently with another app window.

## Test file layout

- `tests/simulation/geometry-test.cpp` is the primary Qt-free owner of the emission geometry matrix, boundaries and clamping (`chaos::simulation::simulationGeometry`). It defines its own oracle constants and formulas and builds as the `geometry-test` executable registered as the `chaos-simulation` CTest case.
- `tests/simulation/roles-test.cpp` is the primary Qt-free owner of source and shell role classification (`chaos::simulation::sourceRole`, `shellRole`, `shellRoles`): frame clamping, resolution fallback, independent display flags, shared boundaries, ordering and endpoint counts. It uses independent interval-walking source and group-walking shell oracles and builds as the `roles-test` executable registered as the `chaos-simulation-roles` CTest case.
- `tests/simulation/startup-test.cpp` is the primary Qt-free owner of startup configuration decoding (`chaos::simulation::parseStartup`): the seven-key rule table, per-key and alternation-group fallbacks, numeric duration forms, diagnostics, read-error discard and absence of file I/O. It embeds the shipped `src/config.toml` bytes and builds as the `startup-test` executable registered as the `chaos-simulation-startup` CTest case.
- `src/space-view-test.cpp` is a single large `QTest` suite. It loads topics in order; find a test with `grep` instead of reading the whole file:

  - geometry, config and pure rule tests: `geometryDerivation` through `configIndependenceForColors`, plus `startupDecoderLegacyParity`; `geometryDesktopHelperForwardsCore` checks only that the global desktop helper forwards to the core across the matrix, and `roleAdapterColorMapping` checks the Qt role-to-color adapter for all ten palette pairs and source boundaries;
  - color tests: `paletteDefinition` through `resolutionChangeColorComposition`;
  - popup, preview, motion, run-control and held-endpoint tests: `sourcePopup` through the end of the class; `startupDecoderProbeWiring` launches real `chaos-session-probe` processes for config lookup, startup wiring and fresh-process reset.

Shared helpers are defined at the top of the file; list them with `grep` instead of maintaining this list by hand.

## Conventions

- Test oracles derive expected values from the specification formulas or predicates, not by repeating production expressions or calling production helpers; use production helpers only for explicit adapter-parity and legacy regression checks.
- Geometry formulas, clamping, resolution fallback and shell ordering are owned by the integer/double oracle in `tests/simulation/geometry-test.cpp`; Qt tests retain the legacy geometry checks and adapter parity (`geometryDesktopHelperForwardsCore`). Exact geometry counts are asserted against the production `simulationGeometry` helper at `N = 1/2/5/10`; source and shell role rules are owned by `tests/simulation/roles-test.cpp` as below, and rendered-surface expectations are asserted by sampling a `SpaceView` image with the helpers above, comparing against a reference scene rendered by the same public API.
- Source and shell role rules are owned by the independent interval- and group-walking oracles in `tests/simulation/roles-test.cpp`; `src/space-view-test.cpp` retains legacy classification and rendered-surface checks as adapter/rendering checks and verifies role-to-color mapping for all ten palette pairs with `roleAdapterColorMapping`.
- Startup decoding rules are owned by `tests/simulation/startup-test.cpp`; `src/emission.cpp` keeps the five legacy `read*` wrappers as thin adapters over `chaos::simulation::parseStartup`, and `src/space-view-test.cpp` retains the legacy config checks plus `startupDecoderLegacyParity` (wrapper-vs-decoder matrix) and `startupDecoderProbeWiring` (probe file lookup, fallback and fresh-process reset).
- Add new tests next to their topic group in `src/space-view-test.cpp` and keep existing tests green; when a UI layout or minimum view size changes, update the geometry expectations in the same change.
- For popup, overlay or minimum-size changes, follow `REVIEW.md` and also run the native X11 check, not only the offscreen suites.
