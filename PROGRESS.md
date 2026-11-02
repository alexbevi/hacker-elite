# Migration progress

## Current checkpoint

M0 is complete. M1 is next and has not started. This is a documentation-only
repository with no standalone executable, CMake project or runtime dependencies.
Use [the kickoff prompt](docs/migration-kickoff.md) to begin the application shell.
The content-pack contract is now selected and documented in
[docs/CONTENT_PACKS.md](docs/CONTENT_PACKS.md); its runtime implementation remains
scheduled for M4/M5 and persistence for M9.

| Stage | Status |
| --- | --- |
| M0 documentation and source baseline | Complete |
| M1 application shell | Next |
| M2 resource loading | Not started |
| M3 images, theme and fonts | Not started |
| M4 pack-owned catalogs and Unicode text | Not started |
| M5 scripted flow and custom replacement | Not started |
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

No source build/tests, live Ghidra identity check, native execution or gameplay
comparison was performed. Historical test counts in the imported architecture
are not fresh results. Pending mail work has incomplete source documentation
and needs new validation when adopted.

## Content-pack design, 2026-11-02

Defined a common default/custom pack contract, namespaced behavior/text IDs,
explicit replacements/conflict handling, host API boundaries, pack-owned locale
fallback and saved gameplay compatibility independent of translations. Added
`docs/CONTENT_PACKS.md` as the maintained authoring/implementation guide.

Updated AGENTS and both repository skills to map Ghidra evidence into default
pack policy, C++ mechanisms, qualified strings, host operations and saved state.
M4/M5 now include pack-owned catalogs and a custom help-flow replacement; M9
records gameplay providers/fingerprints. Mission APIs grow when mechanics exist.
M1 remains next; no runtime stage was marked complete.

Checks for this documentation slice cover local links/anchors, new heading
uniqueness, Markdown tables, skill validation, preserved reference-import
integrity and the staged diff. No runtime tests or Ghidra sessions were run, and
no executable behavior or pack compatibility has been established.

## Working-guide cleanup, 2026-11-02

Removed external scoring instructions and historical reports from the working
guides, kickoff prompt and imported reference. Preserved native contracts,
runtime evidence locations and the original import fingerprint; updated the
working-copy fingerprint and provenance. Documentation/skill checks and staged
diff review remain the validation for this slice. M1 is still next.

## Recording subsequent slices

Update the stage table and add a short entry with the slice's observable result,
source/native evidence, exact checks, limits and next action. Commit that update
with the slice. Mark a stage complete only when its acceptance conditions in
[PLAN.md](PLAN.md) are covered. Put durable native findings and decisions in the
architecture/evidence documents, so this file can be deleted after migration.
