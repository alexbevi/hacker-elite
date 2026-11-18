---
name: development-slice
description: Implement, verify and locally commit one bounded Hacker Elite change with focused checks and current contracts.
---

# Complete one development slice

[AGENTS.md](../../../AGENTS.md) owns policy, including ownership, validation,
documentation and automatic commits. This skill is the execution sequence.

1. Inspect Git status. Work in the assigned isolated worktree, or create one:
   `git worktree add -b codex/TASK ../hacker-elite-TASK HEAD`. Each worktree uses
   its own `build/dev`; do not copy a configured build from another checkout.
2. Read [STATUS](../../../docs/STATUS.md), the relevant
   [architecture](../../../ARCHITECTURE.md) section and the owning code.
   Use [the runtime inventory](../../../docs/runtime-inventory.md) to locate
   rule owners, evidence and focused checks. Follow only the relevant contract
   in [the pack guide](../../../docs/CONTENT_PACKS.md).
3. State one observable acceptance condition. Use
   [ghidra-uplink](../ghidra-uplink/SKILL.md) before changing native behavior.
   Tooling and documentation work need their own contracts, not native recovery.
4. Select commands with [TESTING](../../../docs/TESTING.md). State the owner,
   expected result and any reason for a broader run before building. Use
   `python3 tools/check.py --list TEST_NAME` to resolve required targets, then
   `python3 tools/check.py TEST_NAME` to build/run the registered selection.
5. Implement the result, current contract and meaningful regressions. Validate
   default native behavior separately from custom replacement when applicable.
6. Run the selected local checks. Stop after they pass; repeat for new changes,
   failures or unresolved questions. Inspect the full diff and new files.
7. Update current contracts in place. Update STATUS or AUDIT only when their
   tracked scope changes. Keep per-change results in Git and the final report.
8. Stage this slice, inspect `git diff --cached --check` and the staged diff,
   then auto-commit with a short Conventional Commit subject.
9. Integrate verified commits after checking the main checkout. Follow AGENTS.md's
   cross-thread policy; integration does not require contacting other sessions.
   Report commit, checks, limits and next work. Stop unless more slices were
   requested. A relevant unresolved failure keeps the slice incomplete.
