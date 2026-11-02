# Hacker Elite

A standalone C++ reimplementation of Uplink for Linux, Windows and macOS,
grounded in the original executable through Ghidra. Game rules will move into
scripts, with display text in separately localizable string tables.

This repository currently contains the architecture and migration scaffold.
There is no standalone executable or build system yet. The migration starts
from the existing ScummVM Uplink implementation, including its pending work.
Original Uplink game data is not included.

## Working documents

| Document | Purpose |
| --- | --- |
| [AGENTS.md](AGENTS.md) | Reusable working agreement, verification and automatic local commits. |
| [ARCHITECTURE.md](ARCHITECTURE.md) | Standalone libraries, layout, ownership, toolchains, scripting and localization decisions. |
| [Content packs](docs/CONTENT_PACKS.md) | Evolving default/custom pack contract, script APIs, replacement, catalogs and save compatibility. |
| [UPLINK-ARCHITECTURE.md](UPLINK-ARCHITECTURE.md) | Copied native findings and ScummVM behavior/source mappings, updated as migration lands. |
| [PLAN.md](PLAN.md) | Migration stages and acceptance conditions. |
| [PROGRESS.md](PROGRESS.md) | Current checkpoint, completed work, checks and next slice. |
| [Migration source](docs/migration-source.md) | Source revision, pending work, provenance and known gaps. |
| [Kickoff prompt](docs/migration-kickoff.md) | Ready-to-use request for the first implementation slice. |

The source reference is currently the sibling `/Users/alex/Workspace/scummvm-uplink`
checkout. Its code links and optional Ghidra workflow links need that local
workspace; the standalone build will not. The
[source manifest](docs/source-manifest.json) identifies the inspected bytes.

## Iterating

Ask for one slice at a time, or explicitly name a larger scope. Each slice
includes implementation, relevant documentation and tests where they establish
a useful contract. Successful slices are committed locally with short
Conventional Commit messages. Read `PROGRESS.md` to resume without repeating
completed work. After migration acceptance, move lasting findings into the
architecture/evidence docs and remove the temporary plan and progress files.

Repository skills are available at
[ghidra-uplink](.agents/skills/ghidra-uplink/SKILL.md) and
[migration-slice](.agents/skills/migration-slice/SKILL.md). Agents that do not
discover local skills can read those files directly through `AGENTS.md`.

## License and inputs

The project uses GPL-3.0-or-later. See [COPYING](COPYING) and [NOTICE](NOTICE).
Retain upstream notices when importing code. Retail executables, archives,
fonts, music and personal saves stay outside the repository. Ghidra supports
development and evidence gathering; it is not a runtime dependency.
