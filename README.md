# Chaos

Chaos is a real-time, interactive 3D simulation written in C++. A point fixed
at the origin continuously emits its existence, drawn as expanding spheres: the
geometry from which the source is visible, where distance becomes delay, the way
a light source in deep space is seen only when its light arrives. The camera
flies freely through the space in an orthographic view without shadows, and a
run lasts ten seconds. It is meant to grow into a very complex system with
beautiful animations, several points and an interaction engine that is itself a
subject of research.

## Repository layout

```
_bmad/                BMad project configuration and runtime scripts
_bmad-output/         planning artifacts, tickets and generated test artifacts
.agents/skills/       installed BMad skills (gitignored, restored from skills-lock.json)
skills-lock.json      pins the installed skills to their upstream repos and commits
AGENTS.md             agent-facing rules and conventions for this repository
bmad-maintenance.md   maintenance notes that do not belong in the README
```

## Installation steps

This repository is set up with the [BMad Method](https://github.com/bmad-code-org).

### Prerequisites

- `git`
- Node.js with `npx` – used to install and update the BMad tooling
- Python ≥ 3.11 and [`uv`](https://docs.astral.sh/uv/) – for the helper scripts (see [Using BMad](#using-bmad))

1. Clone the repository and enter it:

   ```bash
   git clone https://github.com/kriszo74/Chaos.git
   cd Chaos
   ```

2. Restore the pinned skills. `skills-lock.json` records the exact skills and
   commits this repository was built with, so a fresh clone restores them
   instead of picking modules by hand:

   ```bash
   npx skills install
   ```

3. Open the project in your coding agent (for example OpenCode, optionally over
   VS Code Remote-SSH) and run:

   ```
   bmad setup
   ```

4. Verify the installation: `.agents/skills/` exists and `bmad status` reports
   the installed modules.

### Install Qt 6.12.1 (Ubuntu 24.04, x86-64)

From the repository root, use `uvx` (included with `uv`) to install Qt Widgets,
OpenGL and Wayland support locally. Keep `build/toolchain/` when cleaning builds.

```bash
mkdir -p build/toolchain/runtime
cd build/toolchain
uvx --from aqtinstall==3.3.0 aqt install-qt linux desktop 6.12.1 linux_gcc_64 \
  --base https://ftp.fau.de/qtproject/ --timeout 30 \
  --archives qtbase icu qtwayland -O "$PWD/Qt"
apt download libxcb-cursor0
dpkg-deb -x libxcb-cursor0_*_amd64.deb runtime
cd ../..
```

In each new shell, run these commands from the repository root so CMake finds
Qt and the XCB plugin can load the local cursor library:

```bash
export CMAKE_PREFIX_PATH="$PWD/build/toolchain/Qt/6.12.1/gcc_64${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}"
export LD_LIBRARY_PATH="$PWD/build/toolchain/runtime/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
build/toolchain/Qt/6.12.1/gcc_64/bin/qmake -query QT_VERSION  # Expected: 6.12.1
```

## Troubleshooting

- Stale or missing `_bmad/` scripts: run `bmad setup` in the agent to refresh
  them from the installed skills.
- Fresh clone: `npx skills install` restores the locked skills, then run
  `bmad setup`. `.agents/skills/` and the other generated files are gitignored
  and come back this way.
- Skills look out of date: `bmad update` (or `npx skills update`).

## Installed modules

| Module | What it brings |
| --- | --- |
| BMad Method (`method`) | Mary, John, Sofia, Sally, Winston and Amelia – agents and skills covering the whole SDLC |
| Core Tools (`core-tools`) | The BMad Agent itself, plus facilitation, review and customization skills |
| Test Architecture Enterprise (`tea`) | Murat and the TEA testing skills |
| Creative (`creative`) | Clio, the Creative Director |
| Toolsmith (`toolsmith`) | Smithy (skill/module authoring) and `bmad-eval` |
| BMAD Loop (`bmad-loop`) | The unattended implementation loop – `bmad-loop` orchestrator skills |

The exact installed versions, and the modules available to add, come from the
agent: run `bmad status`, or
`uv run _bmad/scripts/knowledge.py --digest` for the full capability digest.
Modules are added or removed with the `bmad` skill (`bmad setup <code>`), not by
hand.

## Configuration

- `_bmad/config.toml` – project configuration (team-wide settings).
- `_bmad/custom/*.user.toml` – personal overrides, not committed.
- `_bmad-output/` – planning artifacts and tickets live here and are worth
  committing; generated test artifacts under `test-artifacts/` are regenerable
  and should stay uncommitted.

See [AGENTS.md](AGENTS.md) for the full repository layout and the conventions
agents follow here.

## Using BMad

Once the modules are installed, BMad is just a set of skills your coding agent
loads from your request – there is no separate "start" command:

- **Ask the BMad Agent** for routing or setup: "bmad, what should I do next?",
  "bmad, add a module", "bmad, update".
- **Call a specialist by name** to get their persona: Mary (analyst), John (PM),
  Sofia (product owner), Sally (UX), Winston (architect), Amelia (developer),
  Murat (test architect), Clio (creative director), Smithy (toolsmith).
- **Name a skill directly** when you want one specific workflow, e.g. "use
  `bmad-review` on this diff" or "run `bmad-tea-test-design`".

In OpenCode the agent picks the matching skill from what you ask for; naming it
explicitly forces that one.

For the Python helpers under `_bmad/scripts/`: they use inline
[PEP 723](https://peps.python.org/pep-0723/) metadata and require Python ≥ 3.11,
so run them with `uv run <script>`, not a bare `python`.

## License

MIT – see [LICENSE](LICENSE).
