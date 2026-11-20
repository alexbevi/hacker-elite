# Tracing and access-log acceptance

[The log contract](content/logs.md) covers live log storage and Log Deleter.
[Active-trace recovery](evidence/connection-tracing.md) and
[access-log recovery](evidence/access-log-tracing.md) cover the distinct active
cursor and passive lookup contracts.

## Scope and owning checks

The tracing scope includes the log-producing and investigation mechanics that
make the diagnostics observable during play. These boundaries preserve the
separate active cursor and passive evidence walk.

| Requirement | Current owner | Focused checks |
| --- | --- | --- |
| Active start, hop, deadline, stop and terminal caught records after publication; observer visibility has no authority over tracing. | [Logging levels and fields](DEBUG_LOGGING.md), [active contract](evidence/connection-tracing.md#active-trace-diagnostics) | session-security-contract, active-caught-contract, trace-tracker-contract |
| Canonical paired computer logs, sparse slots, unknown/empty compatibility and accepted route/login/disconnect writes. | [Log storage and writes](content/logs.md#computer-access-log-storage) | session-record-contract, session-access-logs-contract |
| Authenticated Logs, versioned Log Deleter and Log Undeleter admission, work, cancellation, edits and retained originals. | [Logs UI](content/logs.md#remote-computer-logs), [deletion](content/logs.md#live-log-tools) | remote-logs-contract, log-deleter-contract, log-deleter-task-contract, log-deleter-ui-contract, log-undeleter-contract, log-undeleter-task-contract, log-undeleter-ui-contract |
| Native breach admission, NPC uptake, saved attempts, matching/recovery, next hops and explicit terminal/unsupported outcomes. | [Passive lookup](content/logs.md#passive-log-lookup), [scheduled publication](content/npc.md#saved-trace-attempt-execution) | trace-breach-contract, trace-admission-contract, npc-mission-uptake-contract, npc-mission-attempt-contract, log-trace-contract, desktop-npc-trace-contract |
| Real bounced evidence, recoverable/deep deletion and broken-chain outcomes; complete default/custom saved world/RNG/event/UI continuation with logging off/on. | [Combined journey](evidence/access-log-tracing.md#combined-diagnostic-journey) | tracing-journey-contract |

Run listed check names with `python3 tools/check.py` on the local macOS host,
following [test selection](TESTING.md).

Logger filters, safe formatting, disabled-output laziness and Lua attribution
are covered by debug-log-contract, debug-cli-contract and script-debug-contract.
[Generated account-change continuation](evidence/account-change-missions.md#generated-paid-ui-continuation)
and [fine rule selection](evidence/fines.md#fine-expiry-and-failure-rule-selection-after-reload)
cover the supported consequence callers. Their canonical contracts retain
explicit limits; the broader game scope remains in [AUDIT](../AUDIT.md).

## Diagnostic acceptance

The [combined Desktop journey](evidence/access-log-tracing.md#combined-diagnostic-journey)
now covers default/custom recovery and version-1/version-4 deletion through live
bounces, breach admission, NPC assignment and scheduled investigation. Custom
assignment changes the actual investigator and recovery outcome; a captured
attempt survives reload under a failing dispatch producer. Separate
processes resume after the first sweep and after assignment. Complete stored
state, RNG, schedule/event order and warning UI agree with uninterrupted play
and with tracing disabled/enabled. Native execution, physical input and retail
visual/audio parity remain separate from these synthetic controller checks.

Report the committed matched log, recovered evidence, next hop and stop reason
at the levels in [DEBUG_LOGGING](DEBUG_LOGGING.md). Use stable IDs and counts.
Visible deletion can retain original evidence. Passive progress comes from the
published attempt, independently of the active route cursor.
