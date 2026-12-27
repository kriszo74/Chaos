---
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Review guidelines

## Always check

- For fixed-position overlays or popups, verify clamping, occlusion, and accessibility of the source hit target and underlying controls at the window's minimum size, including resizing from a larger view to the minimum.
- For custom-painted popup/overlay controls, verify that non-interactive overlay surfaces consume mouse presses so camera controls do not receive them, that accessible group/label relationships and selection announcements are exposed while decorative widgets are not accessible clients, that keyboard focus rings survive window deactivation and reactivation, and that fixed popup geometry and painted positions match the UX spec (including 1 px centering).
- For changes to popup layout or the minimum view size, run the native X11 check in addition to the offscreen suites.
- When a change adds, renames or moves a test, CTest case, build option or target, verify that the suite roster and commands in `TESTING.md`, `bmad-maintenance.md` and `AGENTS.md` still match `CMakeLists.txt`.
