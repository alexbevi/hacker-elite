# Practice security

Replace `org.hackerelite.base:world.security` through the public world-security-v2
API. This example supports the test machine only. It waits 90 game seconds per
hop, including the first, consumes no RNG and omits periodic monitor scans.
On catching the player it increments recent/current-period counters by two and
disconnects. Those are deliberate gameplay differences from the native default.

T8b2a/b check this provider through the evaluator and session commands, including
saved counters and restore. Live dispatch/presentation and the C++ tracker are
still pending. Selecting the pack
does not yet enable tracing in the game or prove recurring-rule/save acceptance.
It contains no retail assets or translated UI flow.
