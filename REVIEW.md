---
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Review guidelines

## Always check

- For fixed-position overlays or popups, verify clamping, occlusion, and accessibility of the source hit target and underlying controls at the window's minimum size, including resizing from a larger view to the minimum.
- For custom-painted popup/overlay controls, verify that non-interactive overlay surfaces consume mouse presses so camera controls do not receive them, that accessible group/label relationships and selection announcements are exposed while decorative widgets are not accessible clients, that keyboard focus rings survive window deactivation and reactivation, and that fixed popup geometry and painted positions match the UX spec (including 1 px centering).
- For changes to popup layout or the minimum view size, run the native X11 check in addition to the offscreen suites.
- Feature branches do not modify `AGENTS.md`, `TESTING.md`, `REVIEW.md` or `_bmad/custom/rules.toml`; proposed changes are recorded in the story result or deferred-work ledger for `main` adjudication.
- When a change adds, renames or moves a test, CTest case, build option or target, verify that any needed `TESTING.md` or `AGENTS.md` suite roster/command update is recorded as a proposed change in the story result.
- For CLI/JSON adapters, verify every typed report field is serialized and covered by the report contract fixture, untrusted input is validated and bounded before use (string bytes, finite numeric values, depth/bytes/array limits, linear duplicate-key checks), and stdout write/flush failures produce the documented stderr diagnostic and exit code.
- Tests must assert production behavior against literal expected values or independently derived formulas, never against the same production helper, getter or parser under test; test fixtures must not replace or steal a session driver attached by production code, and invalid or cancelled input must reset gesture, cursor and popup state.
- For storage or parser adapters, verify that read and query paths never create files or schema and never modify existing files, that new-store schema creation is atomic, and that backup or export destinations aliasing the source are rejected before any write.
- When a change adds or extends a CMake parsing or modelling guard rule, verify positive and negative fixtures cover imported targets, alias chains, multi-target `set_property`/`set_target_properties`, unresolved variables or generator expressions, and interface-link propagation before approval.
- Dated historical receipts in `tests/architecture/inventory.md` keep the paths of their date; do not flag them as path drift when a current-layout note covers them.
