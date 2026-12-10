---
name: development-slice
description: Implement, verify and locally commit one bounded Hacker Elite change with focused checks and current contracts.
---

# Complete one development slice

[AGENTS.md](../../../AGENTS.md) owns project policy.

1. **Scope.** Check Git status and reuse the assigned worktree and its build.
   Create a task worktree when starting in the shared checkout. When resuming,
   verify the worktree path, HEAD and working diff against the last verified
   checkpoint. Carry forward passing checks whose inputs match that checkpoint.
   State one observable outcome and the invariant it must preserve. Read
   [STATUS](../../../docs/STATUS.md) and use the [runtime inventory](../../../docs/runtime-inventory.md)
   to find the owning code and relevant [architecture](../../../ARCHITECTURE.md)
   or [pack contract](../../../docs/CONTENT_PACKS.md). For native behavior, link
   the evidence covering the changed path and use [ghidra-uplink](../ghidra-uplink/SKILL.md)
   to close any gaps before editing. For internal work, name the existing contract.
2. **Smallest proof.** Identify what each selected check proves. When local
   verification needs an unconfigured build, start the cold configure while
   reading code or fixtures if the build inputs are settled. If CMake test or
   target registrations changed, reconfigure before looking up checks. For a
   configured build with unchanged registrations, run
   `python3 tools/check.py TEST_NAME` directly. Batch ready checks in one
   invocation so the helper builds their target union once. For a
   `case-selectable` check, use
   `python3 tools/check.py TEST_NAME --case CASE` during iteration and omit
   `--case` for group acceptance. Use `--list --json` to inspect the registered targets
   and command. Follow [test selection](../../../docs/TESTING.md) and the
   [domain recipes](../../../docs/testing/recipes.md) for details.
3. **Implement and verify.** Update the owning code and current contract. Run
   the smallest check likely to expose a defect first. Use fixtures that prepare
   only the state the check needs. When diagnosing a failed journey, rerun its
   failing scenario or start from the nearest saved checkpoint before the failure.
   For direct driver runs, preserve CTest's environment and working directory.
   Check fixture assumptions and setup cost before broadening a failing run.
   Once the focused check passes, run the affected registered checks, including
   integration or custom-provider coverage where relevant. Update STATUS and
   AUDIT when their tracked scope changes and remove completed plan rows. At
   diff review, identify any updated contract and check for superseded prose.
   A new doc needs a durable question and a link from the active index. Keep
   current verification in the handoff and completed work in Git.
4. **Integrate.** Stage only this slice, inspect the staged diff, run
   `git diff --cached --check`, and commit verified work with a short Conventional
   Commit subject. Check the main checkout before integrating. After a fix or
   rebase, rerun checks whose source, linked dependencies, content or fixtures
   changed, plus any failed check the change addresses. Report the commit,
   checked revisions and limits, then stop unless more slices were requested.

For the first three mission slices after adopting the replay workflow, include
elapsed time to the first decisive result and to verified integration in the
normal handoff. Report any worker answer that needed rework. Compare those
three slices before changing the worker count or reasoning effort.
