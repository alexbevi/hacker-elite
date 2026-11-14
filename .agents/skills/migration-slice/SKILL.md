---
name: migration-slice
description: Implement and locally commit one Hacker Elite migration slice with source provenance, focused checks and an updated progress checkpoint.
---

# Complete one migration slice

Read [AGENTS.md](../../../AGENTS.md), [ARCHITECTURE.md](../../../ARCHITECTURE.md)
and the active `PLAN.md`/`PROGRESS.md` at repository root. State one observable
acceptance condition. A milestone may need several slices; choose the smallest
one with an outcome the user can review.

Inspect Git status here and in the source checkout. Use
[migration-source.md](../../../docs/migration-source.md) and its manifest to
detect source drift. Read pending source files as well as committed code. Keep
the original checkout unchanged and preserve copied-file notices/provenance.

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
Replace ScummVM services at their actual boundaries; do not build a general
Common compatibility layer or import unrelated subsystems. Extract rule/text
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

Update `PROGRESS.md` with status, result, exact checks, evidence location, limits
and the next slice. Update architecture decisions or native mappings when they
changed. Record durable findings in tracked docs; temporary debugger output can
stay local, but must not be the only explanation of the behavior.

Stage only this slice and inspect `git diff --cached --check` and the staged
diff. Auto-commit locally using a short Conventional Commit subject. A body is
optional and explains only a non-obvious reason. Do not include a commit's own
hash in its progress entry; the Git history identifies that checkpoint.

Report the commit, outcome, checks and limits, then stop unless more slices were
requested. If a relevant check still fails, leave the slice incomplete and
record the failure without committing it as finished.
