---
model: 'GPT-6.3 Astra (openai/gpt-6.3-astra)'
---

- source_plan: `tickets/epic-point-emission/tickets/story-visible-fixed-point-plan.md`
  summary: Complete the space view's interactive desktop check of orbit, zoom, responsiveness, projection and lighting when story 2.2 provides a visible shell.
  evidence: The Qt minimal platform captured shading changes during drag and an unchanged six-pixel point after zoom. The camera scale changed in the automated test, but the only visible object has a fixed screen diameter. No desktop display was available to assess live interaction.

### DW-1: TESTING.md's test-navigation map is stale: it omits the new shellOpacityFactor helper and still says src/space-view-test.cpp is about 4,400 lines while it is 4,699 lines.
origin: spec-deferred 4659422753e3
location: TESTING.md:16
source_spec: `tickets/epic-resolution-increase/tickets/story-configure-startup-resolution-and-render-denser-impulse-spheres-result.md`
severity: low
reason: TESTING.md lines 16 and 22 list the file length and shared helpers; the 6.1 test change added shellOpacityFactor at src/space-view-test.cpp:271 and 317 lines. The workflow defers fixes that edit agent-context documentation.
status: open

### DW-2: The repo-rules thorough review lens in _bmad/custom/bmad-build-auto.toml tells reviewers to report violations of REVIEW.md Always check and Skip rules, but REVIEW.md has no Skip rules section.
origin: spec-deferred 52bc73a8d233
location: _bmad/custom/bmad-build-auto.toml:23
source_spec: `tickets/epic-resolution-increase/tickets/story-configure-startup-resolution-and-render-denser-impulse-spheres-result.md`
severity: low
reason: REVIEW.md defines only an "Always check" section (lines 7-11); the custom lens prompt at _bmad/custom/bmad-build-auto.toml:23 references "Always check and Skip rules". The workflow defers fixes that edit agent-context rule files.
status: open

### DW-3: Update AGENTS.md "Running and verifying" after this story to mention the Qt-free chaos-simulation suite, the CHAOS_BUILD_GUI gate and the new geometry test executable.
origin: spec-deferred 0b715a0e5063
location: AGENTS.md:48
source_spec: `tickets/epic-s1-geometry/tickets/story-extract-geometry-behind-the-desktop-helper-result.md`
severity: low
reason: AGENTS.md:48 still says the automated suite runs only the default and DPR 2 offscreen Qt cases, while CTest now registers chaos-simulation as a third case and TESTING.md documents the Qt-free gate. The fix edits an agent-context file, so review triage defers it.
status: open

### DW-4: Update AGENTS.md "Running and verifying" to mention the Qt-free chaos-simulation and chaos-simulation-roles CTest suites and the CHAOS_BUILD_GUI gate.
origin: spec-deferred 5e8ecb1d4521
location: AGENTS.md:48
source_spec: `tickets/epic-s2-roles/tickets/story-classify-shells-without-qt-result.md`
severity: low
reason: AGENTS.md:48 still says the automated suite runs only the default and DPR 2 offscreen Qt test cases, while CTest registers chaos-simulation and chaos-simulation-roles as Qt-free cases and TESTING.md documents the Qt-free gate. The fix edits an agent-context file, so review triage defers it.
status: open
