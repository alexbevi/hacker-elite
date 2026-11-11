# Practice security

Replace `org.hackerelite.base:world.security` through the public world-security-v1
API. This example supports the test machine only. It waits 90 game seconds per
hop, including the first, consumes no RNG and omits periodic monitor scans.
Those are deliberate gameplay differences from the native default.

T8b2a checks this provider through the headless evaluator. Live session wiring,
saved consequences and the C++ tracker are still pending. Selecting the pack
does not yet enable tracing in the game or prove recurring-rule/save acceptance.
It contains no retail assets or translated UI flow.
