---
name: development-slice
description: Implement, verify and locally commit one bounded Hacker Elite change with focused checks and current contracts.
---

# Complete one development slice

Read [AGENTS.md](../../../AGENTS.md), [ARCHITECTURE.md](../../../ARCHITECTURE.md)
and [STATUS.md](../../../docs/STATUS.md). Follow the user's requested scope and
state one observable acceptance condition. Choose the smallest change with an
outcome the user can review. Completed migration plans are historical context,
not a standing instruction to resume old queues.

Inspect Git status and preserve unrelated work. Retain copyright/license
notices in adapted files and compact attribution in NOTICE.

Before changing native behavior, use
[ghidra-uplink](../ghidra-uplink/SKILL.md) to establish its contract. A build-only
slice needs toolchain validation, not an unrelated Ghidra investigation.

Implement the behavior, its docs and tests that check meaningful outcomes.
Classify it using [the ownership inventory](../../../docs/script-boundary.md):
game rules/data belong in Lua, UI/UX flow and mechanisms in C++, and mixed
controllers need a split. Do not add UX Lua hosts or count a custom UI flow as
the required recurring gameplay/save/reload acceptance. When retiring an API,
update its manifest/features, runtime identity, installation, checks and
save-compatibility claims in the same slice; preserve useful C++ UI contracts.
Keep platform/library services at their actual boundaries; do not import another
engine or build a compatibility framework. Extract rule/text
ownership according to the architecture rather than adding a second English
literal or duplicate C++/script implementation.

For policy/text/pack changes, follow
[CONTENT_PACKS.md](../../../docs/CONTENT_PACKS.md) and update it with the actual
schema/API, provider and compatibility contracts delivered. Map recovered policy
to `org.hackerelite.base`; check default native behavior separately from custom
replacement. Keep gameplay save identity independent of catalog-only changes.

Select checks using [TESTING.md](../../../docs/TESTING.md). State the changed
contract, its owner, the selected commands and any reason for a broader run.
Build only their required targets. Stop after those checks pass; preserve passing
results when their inputs are unchanged. Documentation-only work uses syntax,
links and diff checks without a build or gameplay suite.

Run the selected checks and inspect the complete diff, including untracked
files. Resolve failures relevant to the slice and report remaining limitations.
Follow AGENTS.md's local-only development policy. Use native macOS checks.
Windows/Linux testing, host provisioning and CI require a new explicit user
request. Missing cross-platform results do not block slices or plan retirement.
Preserve existing build/CI configuration.

Update architecture decisions, native mappings and public contracts in place
when they change. Do not append per-slice reports, version histories or test
transcripts to these documents or NOTICE. Update STATUS.md when scope, an open
check or a reported defect changes.
For delivered capability changes, update affected AUDIT.md rows and recompute
its counts/percentage before committing, as required by AGENTS.md. Partial scope
also needs updating; unfinished acceptance cannot be counted as Done.
Keep exact per-slice checks and limitations in the commit body when needed or
the final report; do not recreate a progress diary. Record durable recovery
findings in tracked evidence; temporary output must not be their only source.

Stage only this slice and inspect `git diff --cached --check` and the staged
diff. Auto-commit locally using a short Conventional Commit subject. A body is
optional and explains only a non-obvious reason. Git identifies the checkpoint;
do not add a duplicate release ledger.

Report the commit, outcome, checks and limits, then stop unless more slices were
requested. If a relevant check still fails, leave the slice incomplete and
record the failure without committing it as finished.
