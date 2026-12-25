# BMad maintenance notes

Notes that do not belong in the README.

## Updating

- From inside the agent: ask the BMad Agent to update (for example
  `bmad update`). This is not a shell command; the agent runs
  `npx skills update -p -y` and reconciles `_bmad/`.
- From the CLI: `npx bmad-method update` (the v7 wrapper; keeps pinned refs and
  prints any migrations).
- Or run `npx skills update` directly, then ask the BMad Agent to run
  `bmad setup` so `_bmad/` is reconciled with the updated skills.

After an update, run `bmad status` (CLI: `npx bmad-method status`) to confirm
that `skills-lock.json` and `_bmad/config.toml` are still consistent.

## Automation customizations

- `_bmad/custom/rules.toml`: added `[[rules]]` with
  `id = "facilitate-document-lifecycle"` and `match = "bmad-facilitate"`.
- `opencode.jsonc`: added the project-level `agents.bmad-specialist` subagent
  profile (`mode: "subagent"`).

## Next steps

- `bmad-project-context` – set up or optimize this repository's `AGENTS.md`.
- Once the project has a real stack, `bmad-tea-framework` sets up the testing
  framework and CI.
