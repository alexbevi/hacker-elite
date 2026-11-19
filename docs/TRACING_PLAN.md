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
   caught effects and head removal atomically. ALL-file attempts now compose
   NPC bounce/log cleanup, source formatting and selected consequences; named
   file and stored no-op kinds preserve native head consumption. Bank-transfer
   attempts now compose selected settlement and money-transfer consequences,
   including refusal, without source prefunding or Player rewards. Complete
   computer-shutdown attempts and their consequence callers.
   Preserve current-head dispatch,
   native no-op/removal cases and operation order; exhausted attempts still
   remove the head. Apply terminal consequences before head removal in the same
   checked publication. NPC attempts call the consequence dispatcher directly
   and receive no player claim reward. Unknown required history must reject or
   use the explicit selected opening policy.
   [NPC uptake](content/npc.md#checked-npc-uptake),
   [attempt contract](content/npc.md#saved-trace-attempt-execution),
   [native scheduling](evidence/access-log-tracing.md#investigator-selection-and-scheduling).
2. **Finish the remaining callers and views.** Follow the [mission plan](MISSIONS_PLAN.md)
   for incomplete mission families and fine acceptance.
   Ordered breach checks now publish selected destruction reports, acknowledge
   pending flags and rotate credentials with logs and RNG in one publication.
   Default/custom generated ALL-deletion ordinary type-2 paid UI continuation
   and protected-source ALL-theft journeys are checked.
   ALL-theft generation, including empty-pool target creation, now uses checked
   opening/recurring publication.
   NPC type-7 consequences now create bank-target investigations, which use the
   shared computer-log walk. Complete Player type-7 claims/generation and
   additional-account consumers before broader banking. Recover the native
   View All Accounts behavior separately from Bank Administration and host Logs.
   Primary-account earned fine payment/confirmation now has default/custom saved
   UI checks. Finish additional-account payment and earned fine failure UI
   acceptance, plus the disconnected view lost-login list using the existing
   owned address captures.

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
