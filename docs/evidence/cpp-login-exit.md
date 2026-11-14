# C++ login Exit

L1b1 retires `login.exit`, `login-exit-v1` and the reminder example. The existing
[LoginExit](../../src/ui/login_exit.cpp) controller now takes only ButtonManager.
Both registered controls request immediate close. No game rule, other controller,
session save policy or shared message-box mechanism moves in this slice.

## Native and reference evidence

Fresh read-only MCP calls verify project Uplink, exact `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, base 0x08048000, 6710 functions and 33 memory blocks.
Program Information reports analyzed=true and executable SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`, matching
the disk binary. PID 9614 holds `/Users/alex/Uplink.rep` database files. Manager
status/instances identify the live Uplink instance; doctor retains its known
basename/qualified-program mismatch. Exact-path MCP reads succeed.

| Re-read anchor | Contract |
| --- | --- |
| LoginInterface::Create 0x080eb6f0 | Both exitgame and exitgame_text mouse-up callbacks use ExitGameClick. |
| LoginInterface::ExitGameClick 0x080eaee0 | Calls App::Close directly, without field input, confirmation or timer. |
| App::Close 0x0804d5b0 | Guards against repeated close, marks closed before CloseGame/ECL/resource/audio teardown. |

All three reads retain saved revision 1792877132011:770c9b27:3, unsaved=false.
No annotation, repair or native execution is performed. The
[source comparison](../source-revisions/2026-11-06-cpp-login-exit.json) confirms
that the original Exit recovery inputs remain unchanged. No ScummVM code is
imported. The original inventory, source HEAD/status and 153 captured file hashes
remain intact. [Earlier evidence](login-exit.md) records the retired API history.

## C++ ownership and compatibility

LoginExit validates both control registrations before binding callbacks. Shared
state owns only close/cancel flags. Button callbacks hold weak references;
cancellation clears close and makes both callbacks inert, and destruction cannot
remove a newer owner's binding. Repeated active close rejects as before.
Missing-control preflight leaves existing callbacks intact.

Frontend consumes the request after dispatch. Main stops before polling the next
queued event; RAII releases pending captions, screen and platform owners. Window
close/OS quit and the existing checked session-save path remain independent.
LoginExit has no provider, VM, catalog scope, reminder or script-error context.
The old frontend error-report branch is removed. Other controllers keep their
shared authored action-failure strings and MessageBox contracts.

The qualified `org.hackerelite.base:login.exit.label` and `.tooltip` IDs remain.
Translations use ordinary CatalogSet resolution and cannot suppress close or add
a confirmation. Gameplay identity remains independent of catalog-only changes.

Base 0.60.0/runtime `org.hackerelite.lua-5.5.1.v60` version the removed behavior
and host surface. There are 41 remaining behaviors/modules. Old packs requiring
login-exit-v1 or replacing the absent target reject explicitly. The reminder
pack and its install-only license rule are removed; remaining example licenses
are retained. Use a fresh prefix, since CMake does not prune old installations.
v59 checkpoints/sessions reject unchanged; no converter, save-wire/schema change
or initialization fallback is introduced.

## Checks and limits

[The owner contract](../../tests/login_exit.cpp) directly checks icon/label
release, immediate close, the repeat guard, cancel/destroy lifetime, replacement
callbacks and missing-label preflight. It needs no assets, catalogs, Lua or
window. [The application driver](../../tests/login_exit.py) checks queued-release
termination, isolated empty state directories, English/pseudo/French catalogs
and retired feature/target rejection through the real app.

[historical slice log](../STATUS.md#historical-checks) records exact commands and terminal results for the
Debug build, focused login/content/session regressions, Cocoa execution, fresh
install and v59 compatibility probe. Tests use synthetic fixtures. Configured CI
checks installed absence of the module and reminder pack. Other-platform
execution, full native/retail flow, physical/audible acceptance and the recurring
custom-gameplay/save/reload requirement remain open.
