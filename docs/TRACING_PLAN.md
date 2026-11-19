# Remaining tracing and access-log work

[The log contract](content/logs.md) covers live log storage and Log Deleter.
[Active-trace recovery](evidence/connection-tracing.md) and
[access-log recovery](evidence/access-log-tracing.md) cover the distinct active
cursor and passive lookup contracts.

## Remaining slices

1. **Complete caught consequences.** Extend the existing private immediate
   candidate with matching Connection disconnect/reset, company notices,
   security-code rotations, Player fine generation and independent legal
   requests. Preserve native action-bit order, actor-specific effects,
   current-ID captures and rollback. Bit 1 uses captured Connection history.
   The private non-Player disconnect stage now composes canonical target matching,
   evidence and local-host reset. Player teardown and complete publication remain.
   Bank action 9 requires the delayed gateway-ID-bound consequence. Reuse the
   existing selected legal scheduler and checked publication.
   [Caught recovery](evidence/npc-trace-publication.md),
   [legal events](evidence/caught-legal-events.md),
   [fines](evidence/fines.md).
2. **Publish passive attempts.** Wire the selected NPC choices and attempts to
   the canonical Player/population/mailbox cohort and saved world queue.
   Preserve priority, age and rating selection, factory requests, first-link
   lookup, queue-head dispatch and deadlines measured from the prior event date.
   Reject unknown required history or use the explicit selected opening policy.
   Apply terminal consequences before head removal in the same checked
   publication. Exhausted attempts still remove the head. NPC attempts call the
   consequence dispatcher directly and receive no player claim reward.
   [NPC contract](content/npc.md#npc-mission-dispatch-candidates),
   [native scheduling](evidence/access-log-tracing.md#investigator-selection-and-scheduling).
3. **Finish the remaining callers and views.** Complete ALL theft empty-pool
   target creation, the paid default/custom UI journey and ALL deletion
   generation/destruction news in the [mission plan](MISSIONS_PLAN.md).
   Captured-pool theft generation now uses checked opening/recurring publication.
   Complete type-7 bank-target investigations
   and additional-account consumers before broader banking. Recover the native
   View All Accounts behavior separately from Bank Administration and host Logs.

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
