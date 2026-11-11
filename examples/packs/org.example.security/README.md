# Practice security

Replace `org.hackerelite.base:world.security` through the public world-security-v4
API. This example supports the test machine only. It waits 90 game seconds per
hop, including the first, consumes no RNG and omits periodic monitor scans.
On catching the player it increments recent/current-period counters by two and
disconnects. Those are deliberate gameplay differences from the native default.

The file_target_allowed export always permits targeting, including through an
active firewall. The engine still validates authorization and target identity.

The idle export advances the disconnected sweep cursor with the default strict
two-second cadence. Live dispatch uses the same rule as the headless checks.
This example describes only the test machine; connecting to another target
reports unavailable rather than falling back. Purchase tools before selecting
this pack on restore. Trace Tracker observes this same rule; recurring-rule/save
acceptance remains separate work.
It contains no retail assets or translated UI flow.
