# Hacker Elite working agreement

Hacker Elite is a standalone C++ reimplementation of Uplink for Linux, Windows
and macOS. Preserve native behavior through Ghidra evidence while moving game
rules into scripts and display text into localizable string tables.

## Start here

- Read [ARCHITECTURE.md](ARCHITECTURE.md) for standalone decisions. Read the
  relevant sections of [UPLINK-ARCHITECTURE.md](UPLINK-ARCHITECTURE.md) for native
  contracts and source mappings. Imported implementation claims describe ScummVM
  until a standalone mapping explicitly replaces them.
- Read [docs/CONTENT_PACKS.md](docs/CONTENT_PACKS.md) before implementing rules,
  script APIs, catalogs, pack loading or persisted content state. Update it in
  the same slice that implements or changes those contracts.
- While migration is active, read `PLAN.md` and `PROGRESS.md`. Pick the next
  unfinished slice whose dependencies are complete. Inspect Git status and
  preserve unrelated work before editing.
- Use the local [Ghidra workflow](.agents/skills/ghidra-uplink/SKILL.md) for
  behavior recovery and the [slice workflow](.agents/skills/migration-slice/SKILL.md)
  to implement and finish one bounded change. Read these files directly if the
  agent does not discover repository skills automatically.
- The original checkout is a read-only reference. Follow
  [migration-source.md](docs/migration-source.md) when importing its code,
  including pending and ignored documentation. Do not change its Git state.

## Work in slices

Each slice has one observable result and includes its code, relevant docs and
useful tests. Split a milestone when it contains independently reviewable
behaviors. Fix defects exposed by the slice; keep unrelated cleanup separate.

Establish the native trigger, state changes, timing, ownership and error paths
before changing behavior. An existing ScummVM implementation is a starting point,
not evidence that every detail matches native behavior. Record uncertainty and
explicitly unsupported operations rather than inventing constants or success.

Update architecture decisions when dependencies, ownership, build contracts or
the C++/script boundary change. Update the Uplink document when native findings,
runtime order or source mappings change. Keep investigation transcripts out of
both documents; link a focused evidence record when needed.

## Map Ghidra findings to content packs

For each recovered game-logic slice:

1. Prove the native contract with the Ghidra workflow. Record binary identity,
   qualified functions/addresses, trigger, state changes, timing, strings and
   error paths in the Uplink architecture or a linked evidence record.
2. Separate policy, mechanism and text. Put recovered game rules/declarative
   content in `org.hackerelite.base`, display text in its catalogs, and platform,
   decoding and state-integrity mechanisms in C++. Explain temporary C++ policy
   and name the remaining extraction work. Do not create a second active rule.
3. Map the evidence to stable pack/behavior IDs, script entry points, host
   operations/events, qualified string IDs and persistent-state schemas. Choose
   observable behavior boundaries; do not mirror every native function in Lua.
4. Dispatch through the resolved pack provider. Defaults use the same public
   API as custom packs. Register replacements explicitly; never bypass lookup,
   patch globals or silently call a default rule after a custom-provider error.
5. Check default-pack behavior against the native contract and test custom
   replacement separately where the slice changes an extension point. Preserve
   numeric/RNG/order semantics in the default provider; label custom differences.
   Update `docs/CONTENT_PACKS.md`, evidence/source mappings and migration progress
   with what is implemented, checked and still unsupported.

Keep retail resource precedence separate from pack selection. Preserve the
gameplay content identity/state contract across saves; translation-only changes
must not invalidate gameplay. Ghidra establishes native behavior, not the meaning
of a new modding API. Define that API explicitly from the recovered use case.

## Code and content

- Follow the layout and naming of the touched module. Use C++20, standard
  containers and RAII. Prefer values and unique ownership; document borrowed
  lifetimes. Add an abstraction when a real boundary or duplicated policy needs
  it. Avoid a replacement ScummVM compatibility layer.
- Keep platform and library details out of game rules. Expose narrow script
  operations with explicit inputs and outcomes. Scripts request state changes
  through validated C++ operations and use the session clock and RNG.
- Give player-visible text stable semantic IDs and named arguments. Keep
  resource paths, protocol values, save keys and button identities independent
  of translations. Preserve legacy bytes at external format boundaries; use
  UTF-8 for new text. Never advance a caption through partial UTF-8 bytes.
- Comments explain a non-obvious constraint or reason. Do not narrate code or
  paste reverse-engineering sessions into source. Use plain, concise prose in
  docs and commit messages. Keep diagnostics disabled by default and focused on
  failures or meaningful state changes. Avoid per-frame and entered-text logs.
- Preserve license notices and record copied-code provenance. Keep retail
  executables, archives, captures and personal saves outside tracked files.

## Verification

Run the smallest checks that establish the changed contract. Useful tests cover
parsing, archive precedence, state transitions, callback lifetime, script
outcomes, save/load failure handling and localization formatting. Do not test
trivial accessors or add tests that only repeat the implementation or prose.
Documentation-only slices need link, provenance and diff checks, not a dummy
test suite. Use synthetic fixtures in public tests; keep retail checks optional
and report them separately.

Inspect the complete diff, including new files. Address Aislop output in the
same slice. Report exact checks and their limits: a build does not prove visual,
audible or gameplay parity; a CI configuration does not prove another OS passed.
An unresolved relevant failure keeps the slice incomplete.

## Finish and commit

The user authorizes local automatic commits for completed narrow slices. After
verification, stage only the slice's files, check the staged diff and commit.
Include the corresponding `PROGRESS.md` update while it exists. Stop at that
checkpoint unless the user requested further slices. Do not commit failing or
unfinished work just to reach a checkpoint. Do not amend unrelated history.

Use Conventional Commits for Git messages, for example
`feat(resources): mount REDSHIRT archives` or
`fix(ui): cancel callbacks when a screen closes`. Prefer one short subject.
Add a body only when it explains a reason or constraint the diff cannot show.
Code comments remain ordinary technical prose. Auto-commit authorization
does not include pushing or publishing.

These instructions adapt the ScummVM checkout's Uplink guidance. Its Engine,
Common, human-only commit and upstream PR conventions do not apply here.

<!-- aislop:begin v1 hash=sha256:efce85d4041a350671ae701e144c1977 -->
# aislop — agent instructions

[aislop](https://github.com/scanaislop/aislop) is your guardrail for shipping clean, maintainable, production-grade code. It catches the patterns AI coding tools leave behind: dead imports, redundant code, duplicate logic, unsafe any-typed casts, narrative comments, swallowed errors, hidden fallbacks, oversized functions, risky security constructs — and grades the project out of 100 so regressions are visible. Treat its findings as blocking, not advisory: the goal is code a human maintainer would happily inherit.

## On every edit

A PostToolUse hook runs `aislop hook claude` after every Edit, Write, or MultiEdit. It scans the touched files and returns findings as JSON `additionalContext` shaped like `AislopFeedback` (schema `aislop.hook.v2` — score, baseline, delta, regressed, counts, findings, newSinceBaseline, suggestedActions). Act on them the same turn; the `suggestedActions` field tells you exactly what to run next.

## Severity ladder

- `error` — MUST fix this turn.
- `warning` + `fixable: true` — MUST fix this turn.
- `warning` + `fixable: false` — fix if trivially mechanical, otherwise surface in your reply.

## Rules

- `.aislop/config.yaml` — thresholds and engine toggles. Treat as authoritative; don't edit without user consent.
- `.aislop/rules.yaml` — project-specific architecture rules (may be absent). When a finding cites `architecture/*`, open this file and follow it.
- Custom rules can change between sessions. Trust what the scan returns, not a cached understanding of what the rules are.

## Principles

- Do not disable rules to pass the scan. Fix the underlying issue.
- If a finding is a false positive, leave it and explain in your reply — do not delete the rule config.
- The findings payload includes `nextSteps[]` — treat those as your plan for the turn.
<!-- aislop:end v1 -->

When an editor does not emit hook feedback, run `aislop scan --json .` manually
before the slice's commit. No Aislop configuration exists at bootstrap; do not
create or weaken thresholds to manufacture a passing score.
