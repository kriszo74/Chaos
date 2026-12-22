# BMad maintenance notes

Notes that do not belong in the README.

## Updating

- From inside the agent: `bmad update`
- From the CLI: `npx bmad-method update` (or `npx skills update` directly)

After an update, run `bmad status` to confirm that `skills-lock.json` and
`_bmad/config.toml` are still consistent.

## Next steps

- `bmad-project-context` – set up or optimize this repository's `AGENTS.md`.
- Once the project has a real stack, `bmad-tea-framework` sets up the testing
  framework and CI.
