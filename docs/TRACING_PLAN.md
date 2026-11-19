# Remaining tracing and access-log work

[The log contract](content/logs.md) covers live log storage and Log Deleter.
[Active-trace recovery](evidence/connection-tracing.md) and
[access-log recovery](evidence/access-log-tracing.md) cover the distinct active
cursor and passive lookup contracts.

## Remaining slices

1. **Complete remaining NPC attempts.** Checked uptake now selects from the
   canonical actor cohort, composes requested investigator births, transfers one
   offer with selected advances/grants and schedules named attempts plus the
   next notification. Saved type-6 attempts publish recovery, attribution,
   caught effects and head removal atomically. Recover and wire the other native
   attempt mechanisms and consequence callers. Preserve current-head dispatch,
   native no-op/removal cases and operation order; exhausted attempts still
   remove the head. Apply terminal consequences before head removal in the same
   checked publication. NPC attempts call the consequence dispatcher directly
   and receive no player claim reward. Unknown required history must reject or
   use the explicit selected opening policy.
   [NPC uptake](content/npc.md#checked-npc-uptake),
   [attempt contract](content/npc.md#saved-trace-attempt-execution),
   [native scheduling](evidence/access-log-tracing.md#investigator-selection-and-scheduling).
2. **Finish the remaining callers and views.** Complete protected-source
   ALL-theft UI journeys and ALL deletion generation/destruction news in the
   [mission plan](MISSIONS_PLAN.md).
   ALL-theft generation, including empty-pool target creation, now uses checked
   opening/recurring publication.
   Complete type-7 bank-target investigations
   and additional-account consumers before broader banking. Recover the native
   View All Accounts behavior separately from Bank Administration and host Logs.
   Finish fine payment/failure UI acceptance and the disconnected view
   lost-login list, using the existing owned address captures.

## Diagnostic acceptance

Run a default and custom journey through the real game controllers. Bounce
through hosts, leave logs and disconnect before active tracing finishes. Let the
due investigation follow recoverable evidence, then compare a broken chain. Save
and reload across due boundaries. Compare world, RNG, schedule, event order and
UI outcomes with uninterrupted play. Check that logging leaves those results
unchanged.

Report the committed matched log, recovered evidence, next hop and stop reason
at the levels in [DEBUG_LOGGING](DEBUG_LOGGING.md). Use stable IDs and counts.
Visible deletion can retain original evidence. Passive progress comes from the
published attempt, independently of the active route cursor.
