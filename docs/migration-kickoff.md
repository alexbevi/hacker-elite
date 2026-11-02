# Migration kickoff prompt

Use this prompt in the Hacker Elite workspace:

```text
Work in /Users/alex/Workspace/hacker-elite. Read AGENTS.md, ARCHITECTURE.md,
PLAN.md, PROGRESS.md, docs/CONTENT_PACKS.md and docs/migration-source.md.
Use the repository's migration-slice skill; read its SKILL.md directly if it is
not auto-discovered.

Implement only the first M1 slice: a standalone C++20 application that opens
an SDL3 window, handles close events and shuts down cleanly, without retail
assets. Add a reproducible CMake build/install path, shared developer presets
and initial Linux/GCC, Windows/MSVC and macOS/AppleClang CI jobs. Confirm current
official SDL build guidance and pin the selected dependency. Record minimum
toolchain versions, setup instructions and the decisions you validate.

Leave /Users/alex/Workspace/scummvm-uplink unchanged. Do not migrate engine
subsystems or the pack loader yet. Run local build/install/lifecycle checks, address
Aislop findings, and distinguish configured CI from platforms actually tested.
Add tests only for meaningful contracts. Update ARCHITECTURE.md, README.md and
PROGRESS.md, inspect the staged diff and auto-commit the completed slice using
a short Conventional Commit message. Report the commit, checks, limitations
and next slice, then stop.
```

For later sessions, ask to read the same working documents and implement the
next unfinished slice named in `PROGRESS.md`. Specify a broader scope explicitly
when you want several checkpoints completed in one session.
