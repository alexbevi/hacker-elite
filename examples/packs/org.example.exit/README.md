# Exit reminder

This original GPL-3.0-or-later example replaces `org.hackerelite.base:login.exit`.
The first Exit click shows a reminder from this pack's catalog. Close the box,
then click Exit again to leave. The local Lua flag lasts for the current window;
it is not saved. English and French text are included, with no retail assets or
recovered wording.

Append `--pack DIRECTORY` to a live `--login` command. Add `--locale fr` for French
and explicit fallback fonts when needed. The directory installs under
`share/hacker-elite/examples/packs/org.example.exit`, with `licenses/COPYING`.
It depends exactly on base pack `0.13.0` and requires `login-exit-v1`.

`activate` must return one explicit `nil`. It may request close, show one scoped
catalog message, or return without a request to suppress Exit. A failed call
discards its requests, disables the context and shows engine feedback while
keeping login open. It never invokes the default rule. Each call may make at
most one request. Window-close/OS quit remains an application lifecycle path.

Edit the Lua/catalog files and start a new window to load them. Copy the complete
directory and keep its provenance/license notices when sharing it. ZIP/online
packaging and mission APIs remain later work.
