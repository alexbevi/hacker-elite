# Roster selection reminder

This original GPL-3.0-or-later example replaces
`org.hackerelite.base:login.select-agent`. The first row selection shows its own
English/French message. Dismiss it and select a row again to animate Name and a
CUSTOM Code at 30 ms per grapheme. The Lua flag lasts for this window only.
It changes the default policy deliberately; no profile is opened or modified.

Append `--profiles ACTIVE_DIRECTORY --pack DIRECTORY` to live `--login`.
Use `--locale fr` and explicit fallback fonts when needed. The example installs
under `share/hacker-elite/examples/packs/org.example.roster`, with project
COPYING in `licenses/`. It depends exactly on base `0.13.0` and requires
`login-roster-v1`. It contains no retail assets or recovered text.

Keep its manifest, script, catalogs and license/provenance notices when copying
or sharing the directory. Restart the window to load edits. Each call must
return one explicit nil and may stage at most one field or message request.
Failure never invokes the default provider. There is no hot reload, ZIP/online
packaging, persistent example state or mission API in this example.
