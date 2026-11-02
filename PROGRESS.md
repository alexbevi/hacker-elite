# Migration progress

## Current checkpoint

M0 is complete. M1 is next and has not started. This is a documentation-only
repository with no standalone executable, CMake project or runtime dependencies.
Use [the kickoff prompt](docs/migration-kickoff.md) to begin the application shell.

| Stage | Status |
| --- | --- |
| M0 documentation and source baseline | Complete |
| M1 application shell | Next |
| M2 resource loading | Not started |
| M3 images, theme and fonts | Not started |
| M4 catalogs and Unicode text | Not started |
| M5 first scripted flow | Not started |
| M6 interactive login | Not started |
| M7 roster and profiles | Not started |
| M8 onboarding | Not started |
| M9 session, saves and boot | Not started |
| M10 effects and music | Not started |
| M11 desktop navigation | Not started |
| M12 inspection panes | Not started |
| M13 pending mail work | Not started |
| M14 acceptance and retirement | Not started |

## M0, 2026-11-01

Created the independent Git repository and copied the native/ScummVM reference
as `UPLINK-ARCHITECTURE.md`. Added the standalone architecture, adapted agent
guidance, local Ghidra/slice skills, migration plan and reusable kickoff prompt.
The source checkout remains unchanged.

Reference import commit: `56c1c01`.
Architecture/workflow commit: `5323a88`.
This progress record and the plan are committed together in the M0 planning
slice. Use `git log --oneline` for that commit's identity.

Verification performed:

- Matched 153 source/guidance file hashes and the source Git status against
  `docs/source-manifest.json`. Excluded ignored build artifacts. Source HEAD is
  `156591e135ce2a5c840f91b4398f46c16b8bbb80`; the 20 pending paths are recorded.
- Compared the imported architecture body with the original, allowing only the
  provenance preface and rebasing of 142 source links. Verified those targets
  exist and the copied GPL text matches the source `COPYING` byte for byte.
- Checked local Markdown targets, in-document anchors, new heading uniqueness,
  Markdown table widths, JSON parsing and staged whitespace. The sibling-source
  and optional sibling-Ghidra links are local workspace references.
- Ran the skill creator's `quick_validate.py` on both local skills through
  `uv run --no-project --with pyyaml python`; both passed. The system Python
  lacked PyYAML, so validation used an isolated dependency environment.
- Ran `aislop scan --json .`: zero findings, zero supported source files,
  `scoreable: false`. There is no code quality score for this documentation
  scaffold. No Aislop configuration or thresholds were changed.

No source build/tests, live Ghidra identity check, native execution or gameplay
comparison was performed. Historical test counts in the imported architecture
are not fresh results. Pending mail work has incomplete source documentation
and needs new validation when adopted.

## Recording subsequent slices

Update the stage table and add a short entry with the slice's observable result,
source/native evidence, exact checks, limits and next action. Commit that update
with the slice. Mark a stage complete only when its acceptance conditions in
[PLAN.md](PLAN.md) are covered. Put durable native findings and decisions in the
architecture/evidence documents, so this file can be deleted after migration.
