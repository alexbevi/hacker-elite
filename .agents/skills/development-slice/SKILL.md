---
name: development-slice
description: Implement, verify, commit and push one bounded Hacker Elite change with focused checks and current contracts.
---

# Complete one development slice

[AGENTS.md](../../../AGENTS.md) owns project policy and mission-specific
delegation rules. When delegation is explicitly authorized within one slice,
workers may edit disjoint files in the assigned task worktree. The coordinator
owns the build and test queue, reviews the combined diff and commits. Independent
coding tasks use separate worktrees.

1. **Resume from evidence.** Check the worktree path, Git status, HEAD and diff.
   Identify the observable change, the invariant to preserve and its owner.
   Start with the open rows in [STATUS](../../../docs/STATUS.md), then follow the
   relevant [inventory](../../../docs/runtime-inventory.md) entry to its contract,
   source and checks. Within a continuing task, reread changed sections and new
   dependencies. For native behavior, use the existing evidence and close gaps
   with [ghidra-uplink](../ghidra-uplink/SKILL.md).
2. **Get the first result early.** Name the contract, commands and what they
   prove. Reuse this worktree's configured build. Start a necessary cold
   configure while inspecting fixtures. Reconfigure after registration changes.
   Use `python3 tools/check.py --list --json TEST_NAME` for an unfamiliar check.
   Batch ready checks so they share one build. For a selectable scenario use
   `python3 tools/check.py TEST_NAME --case CASE`. Run its registered group
   once for acceptance after the relevant edits settle. Start extended checks
   once their inputs settle. Use the
   [played-save benchmark](../../../docs/TESTING.md#played-save-benchmark)
   for session performance comparisons.

   For long campaign journeys prefer an existing Release build with
   `--build-dir build/release`. Check the [recipe](../../../docs/testing/recipes.md)
   for cases. Keep Debug for assertion-sensitive work. Before starting a long
   [replay](../../../docs/TESTING.md#background-mission-replays), inspect the
   previous job's request, result and trace. Recover a missing job ID with
   `python3 tools/replay_job.py find --checkpoint INPUT`. Reuse passing results only when
   the command and relevant inputs still match. Wait on a running job. Keep
   its checkpoint, sources, pack and fixtures stable while reviewing independent
   evidence. A changed input invalidates the result even if CTest passed.
3. **Implement and verify.** Update the owning code and current contract. Run
   the smallest check likely to expose a defect first. Use fixtures that prepare
   only the state the check needs. When diagnosing a failed journey, rerun its
   failing scenario or start from the nearest saved checkpoint before the failure.
   For direct driver runs, preserve CTest's environment and working directory.
   Check fixture assumptions and setup cost before broadening a failing run.
   Once the focused check passes, run the affected registered checks, including
   integration or custom-provider coverage where relevant. Apply the [documentation rules](../../../AGENTS.md#keep-documentation-focused).
   Review added prose for repeated results and superseded instructions. Keep
   test-only changes in the tests unless the documented contract or coverage
   changes.
4. **Check coverage when a capability changes.** Update the affected
   [audit rows](../../../AUDIT.md) and reassess playable credit against the
   evidence even when a row stays Partial. Rewrite the affected summary using
   the [documentation rules](../../../AGENTS.md#keep-documentation-focused).
   Keep each Partial row in exactly one credit group. Run
   `python3 tools/audit_coverage.py --write` to validate the groups and refresh
   strict completion and estimated playable coverage. Review the resulting
   audit diff before staging.
5. **Integrate and push.** Stage only this slice, inspect the staged diff, run
   `git diff --cached --check`, and commit verified work with a short Conventional
   Commit subject. Check the main checkout before integrating. After a fix or
   rebase, rerun checks whose source, linked dependencies, content or fixtures
   changed, plus any failed check the change addresses. Follow the
   [push policy](../../../AGENTS.md#finish-and-commit) after integration. Report
   the commit, verified remote branch, checks and limits, then stop unless more
   slices were requested.

For the first three mission slices after adopting the replay workflow, include
elapsed time to the first decisive result and to verified integration in the
normal handoff. Report any worker answer that needed rework. Compare those
three slices before changing the worker count or reasoning effort.
