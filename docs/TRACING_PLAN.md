# Tracing and access logs

Implement trace diagnostics together with the missing access-log, Log Deleter
and passive-investigation mechanics. Active tracing already runs through the
selected security rule. Registering a logger component does not implement the
remaining gameplay. [STATUS](STATUS.md) and [AUDIT](../AUDIT.md) retain current
scope; Git records completed slices.

## Ownership and evidence

Follow [the script boundary](script-boundary.md) and
[publication architecture](../ARCHITECTURE.md#state-and-publication).
Lua owns log-producing game decisions, tool work/outcomes and investigation
eligibility, scheduling and matching. C++ owns validated log storage, dispatch,
checked publication, navigation, task controls and display formatting.
Use the same ContentSet activation path for default and replacement rules.

[Active-trace recovery](evidence/connection-tracing.md) establishes the shared
route cursor and deadlines. [Access-log recovery](evidence/access-log-tracing.md)
records deletion/lookup findings and the remaining native questions.
Recover remote access-log writes, deletion versions,
log-led lookup, investigator scheduling and consequences in the pinned Ghidra
program before implementing each behavior. Keep exact anchors and deliberate
adaptations in focused evidence under docs/evidence. Help text and native symbol
names alone do not prove the rule.

## Remaining slices

1. Implement selected connection/login/disconnect log writes and missing-bank
   preparation using the shared canonical AccessLogBank owner. Finish recovery of
   write ordering and disconnect suspicion before defining the host API. Preserve
   known evidence and unknown versus prepared-empty banks on opening and restore.
   Test default/custom writes and atomic rollback through the real session before
   adding the UI. [Storage and save compatibility](CONTENT_PACKS.md#computer-access-log-storage)
   are implemented; storage alone does not create evidence.
2. Implement authenticated remote Logs access and Log Deleter. Recover target
   admission, monitor-triggered tracing, work/cancellation and version-specific
   marker/replacement/removal/compaction. C++ owns the Logs page and tool window;
   English catalogs own display text. Diagnostics distinguish rejected targeting,
   interrupted work, committed modification and retained recoverable originals.
3. Implement passive investigations from their native trigger through scheduled
   attempt, log-chain matching/recovery and terminal outcome. Save deadlines and
   investigation state needed for deterministic continuation. Report matched log,
   recovered evidence, next hop and the actual stopping/failure reason. Never
   rerun a mutating lookup for logging or derive passive progress from the active
   route. Keep unsupported legal outcomes explicit until implemented.
4. Verify the combined default/custom journey. Bounce through real hosts, leave
   logs, disconnect before an active trace completes, and let a due investigation
   follow them. Compare recoverable deletion with a broken chain. Save/reload
   across due boundaries and compare world, RNG, schedule, event order and
   existing UI consequences with uninterrupted execution.

Split these steps further when storage, rules and controllers have independently
reviewable acceptance. Each delivered mechanic updates the current pack/save
contracts, evidence, runtime inventory and affected audit rows. No public sample
pack, retail fixture, Lua UX behavior or second active rule is needed.

## Diagnostic acceptance

Use tracing v1 for lifecycle, significant outcomes and failures; v2 for committed
hops, lookup results and deletion details; v3 for supporting identifiers and
monitor/validation context. Use stable IDs, counts and game dates. Exclude
credentials, entered text, raw log contents and private error payloads.
Repeated unchanged ticks stay quiet. A deleted visible entry is not proof that
investigators cannot recover it. A missing match is not proof of deletion.

Use focused macOS checks under [TESTING](TESTING.md), including logger filters,
base/custom provider attribution, logging-off/on state and RNG equality,
publication failure, stale authority and terminal trace retention. Mechanic
slices also need native default vectors, custom replacements and persistence/UI
checks at their owning boundaries. Builds and synthetic scenarios do not prove
native visual, audible or physical-input parity.
