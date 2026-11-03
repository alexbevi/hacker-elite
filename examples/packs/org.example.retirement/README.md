# Retirement dry run

This original GPL-3.0-or-later example replaces
`org.hackerelite.base:login.retire-agent`. It asks for confirmation with its own
English/French text. Yes closes that box, reads the current Name and shows a
message instead of retiring anything. This deliberately changes default policy.

Append `--pack DIRECTORY` to live `--login`. Use `--locale fr` and explicit
fallback fonts where needed. This example needs no storage selections; it never
requests file work or roster refresh. The default rule needs both `--profiles`
and `--retired-profiles` to offer actual retirement.

The manifest pins base `0.11.0`, requires `login-retirement-v1` and declares
`activate(string) -> nil` and `confirm(string) -> nil`. Formatted bodies take the
named string argument `agent`; titles are plain. No Code or path is exposed.
The engine stages requests until successful explicit nil return and never falls
back after failure. No and title dismissal do no work.

Copy/share the manifest, scripts, catalogs and license/provenance notices as a
directory; enable with `--pack` and restart to load edits. Installation includes
project COPYING under `licenses/`. There are no retail assets, saved state,
hot reload or online/ZIP distribution in this example.
