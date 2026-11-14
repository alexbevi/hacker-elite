# Completed-session restoration

M7c3b connects compatible completed sessions to Desktop through the existing
selected login restore intent. It prepares the destination and first frame before
replacing login, preserves saved state and writes no record during restoration.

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

The [four-path source comparison](../source-revisions/2026-11-04-booted-restore.json)
records clean HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. Login snapshots Name;
MenuController chooses Gateway kLogin for completed state, while fresh boot uses
kStarted. GameSession::open reads saved state before considering creation, resets
active route/connection and preserves saved fields. Gateway nextPage goes directly
from Login to Links. Existing standalone owners are reused; no backend is copied.
No Ghidra mutation or native runtime execution was performed.

## Standalone and content mapping

[Frontend](../../src/app/frontend.cpp) retains SessionOpening while constructing
Desktop against its completed candidate. Desktop::Entry::Restored invokes the
existing selected desktop.navigation start("login"). The default provider uses
the already implemented Login page; a replacement can choose another supported
page or fail. login.load-feedback still owns opt-in/suppress/defer policy.
Credentials, file paths and raw state never enter either behavior.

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

The new engine error key session.open.desktop-failed is authored, with en/en-xa
entries. The existing native Login text and selected hosts are unchanged. Base
0.29.0/runtime v29, API 1, both wire versions and all pins remain fixed. The gameplay
SHA-256 remains `fc70797a0e4da693879726afcac2effff7800c47a1dff0c5b21bf9698bf13385`.
See the [pack contract](../CONTENT_PACKS.md#implemented-m7c3b-booted-restoration).

## Checks and limits

The extended login-restore contract checks complete encoded state preservation,
connected-route reset with saved-route retention, changed RNG/draft/link/host values,
paused speed, repeated restart, native Login -> Links, stepped resume, checked logoff
and another Proceed. An always-failing boot provider and absent creation mask prove
that completed entry bypasses boot/generation. Missing assets retain login/fields;
explicit retry succeeds. An intervening save rejects stale publication, and changing
agents releases the cached owner. Custom selected start asserts the login argument,
uses its own catalog and navigates; a staged start failure preserves login/files
without fallback. Existing custom login suppression/defer and compatibility checks
remain in the same contract.

Session-startup also checks completed restore from connection with en-xa. Its driver
now uses the existing calendar-fallback fixture font, covering the accented month
characters absent from pseudo-fallback. No font bytes or text engine changes are
needed. Both fonts are authored geometry fixtures, not native typography.

[historical slice log](../STATUS.md#historical-checks) records exact builds, tests and installed execution.
Linux/Windows CI configuration is not execution. Native world import, special native
load flags, autosave/quit-time saving, audio, persistent Lua state and native raster/
timing/gameplay parity remain outside this slice. Public tests use authored assets
and temporary profiles; retail inputs, personal profiles and source remain unchanged.
