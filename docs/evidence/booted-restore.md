# Completed-session restoration

Restore prepares Desktop and its first frame before replacing Login. The check opened a
compatible completed session without rewriting its saved state.

## Native and source evidence

Fresh read-only queries identify project /Users/alex/Uplink.gpr, exact program
/Linux/uplink.bin.x86, x86:LE:32:default, gcc, image base 0x08048000 and 6,710
analyzed functions. Imported and freshly hashed on-disk SHA-256:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision 1792877132011:770c9b27:3 has no unsaved changes. Manager status,
instances, metadata, Program Information and PID 9614 project handles establish
identity. Doctor retains the known basename/exact-path mismatch.

| Fresh native read | Adopted contract |
| --- | --- |
| LoginInterface::ProceedClick, 0x080eaf30 | Read Name without comparing Code; retain the next name and schedule Script91 after 1 ms. Loading animation/music remain separate. |
| App::LoadGame(char *), 0x0804de90 | Ordinary successful load restores dynamics, disconnects/resets, then RunNewLocation and RunScreen(3). Observe dead-agent/upgrade branches but do not represent them as ordinary load. |
| WorldGenerator::GenerateLocalMachine, 0x081557a0 | Page 3 Gateway/Log on complete, Welcome back to your Gateway at (170,210,270,15), OK at (300,350,50,20) leading directly to Links page 0. |

Opening reads saved state before creation and resets active connection/route.
Completed login enters the Login gateway page; a fresh boot enters Started.
Login then routes to Links. Saved world facts remain intact.

## Standalone and content mapping

[Frontend](../../src/app/frontend.cpp) retains SessionOpening while constructing
Desktop against its completed candidate. The [gateway dialog](../content/runtime.md#gateway-dialogs)
for `gateway.restore` shows Login before Links. Credentials, paths and saved
state stay outside the dialog.

First-frame drawing precedes GameSession::publish. Restored publication rechecks
its saved canonical snapshot before moving allocated owners. Failure leaves login,
Name/Code, pending candidate and files unchanged for explicit Proceed retry. Another
agent or successful New User entry releases pending preparation. There is no
per-frame retry or provider fallback. Changed storage rejects an outdated candidate
before publication. No world-generation mask, seed acquisition, boot export or
initial delivery is needed for restore.

Live state preserves supported saved fields, except the existing disconnected and
localhost active-route normalization. Saved route remains. No file or generation
changes during entry, acknowledgement, rendering or ordinary UI updates. Clock
updates preserve saved speed/date and the existing transient zero boundary, applying
one selected step without catch-up. Checked logoff later saves supported changes;
Proceed can restore that completed record again without boot/delivery.

The engine reports a failed desktop preparation through
`session.open.desktop-failed`.

## Checks and limits

The extended login-restore contract checks complete encoded state preservation,
connected-route reset with saved-route retention, changed RNG/draft/link/host values,
paused speed, repeated restart, native Login -> Links, stepped resume, checked logoff
and another Proceed. An always-failing boot provider and absent creation mask prove
that completed entry bypasses boot/generation. Missing assets retain login/fields;
explicit retry succeeds. An intervening save rejects stale publication, and changing
agents releases the cached owner. [Translated Login and failed page preparation](../../tests/login_restore.cpp)
exercise the same path without a fallback screen. Public checks use temporary
profiles and authored fonts. They do not establish retail typography or timing.
