# Tracing and access-log acceptance

[The log contract](content/logs.md) covers live log storage and Log Deleter.
[Active-trace recovery](evidence/connection-tracing.md) and
[access-log recovery](evidence/access-log-tracing.md) cover the distinct active
cursor and passive lookup contracts.

## Diagnostic acceptance

The [combined Desktop journey](evidence/access-log-tracing.md#combined-diagnostic-journey)
now covers default/custom recovery and version-1/version-4 deletion through live
bounces, breach admission, NPC assignment and scheduled investigation. Separate
processes resume after the first sweep and after assignment. Complete stored
state, RNG, schedule/event order and warning UI agree with uninterrupted play
and with tracing disabled/enabled. Native execution, physical input and retail
visual/audio parity remain separate from these synthetic controller checks.

Report the committed matched log, recovered evidence, next hop and stop reason
at the levels in [DEBUG_LOGGING](DEBUG_LOGGING.md). Use stable IDs and counts.
Visible deletion can retain original evidence. Passive progress comes from the
published attempt, independently of the active route cursor.
