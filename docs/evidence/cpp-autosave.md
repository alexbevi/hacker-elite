# C++ autosave scheduling

L1d17 moves the fixed timer into [SessionAutosave](../../src/game/session_autosave.cpp).
It has no ContentSet or VM dependency. SessionOpening/GameSession retain unique
ownership and Frontend retains checked storage, visible-state capture and feedback.
The [three-path source comparison](../source-revisions/2026-11-09-cpp-autosave.json)
records read-only inputs; no implementation was newly imported.

## Native reference

Read-only recovery on 2026-11-09 verifies `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000 and analyzed state.
Imported and disk SHA-256 agree on
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Function responses retain saved revision 1792877132011:770c9b27:3, unsaved false.
Manager status/instances identify Ghidra 12.2, MCP 7.0.0 and ready PID 9614.
Doctor retains its known basename/qualified-program mismatch; exact-path reads
work. No native execution, Ghidra mutation or binary change occurred.

| Qualified Linux anchor | Recovered contract |
| --- | --- |
| Game::Update 0x0805ab80 | Positive speed gates World/View/Interface only. Read time outside that gate; if now > last+60, save once, read time again and store that post-attempt boundary. No catch-up loop. |
| Update 0x0805ab8f | JLE skips simulation updates to 0x0805abc1, where the independent autosave check begins. Pause does not skip autosave. |
| Update 0x0805abd0 / 0x0805abd3 / 0x0805abd5 | ADD 60, CMP current time with that boundary, signed JLE to exit. Equality does not save. |
| Update 0x0805abf8 / 0x0805ac04 / 0x0805ac09 | Call SaveGame, call time again, store the result. The timer refresh is after the attempt. |
| App::SaveGame 0x0804d880 | Skip NEWAGENT; create/open temporary output, serialize, close/encrypt, then copy to profile. Failed open/copy returns. Game::Update still refreshes its timer. Native unchecked world storage remains excluded. |

The source opens a session with current monotonic whole seconds, requires an
active state, and tests strict difference >60 without speed/boot-completion gates.
It captures Desktop state and reports checked write failures, refreshing the
boundary after successful and failed writes including I/O time. Earlier
[autosave evidence](session-autosave.md) records this storage/UI mapping; its
selected timing-provider description is historical.

## Standalone ownership and adapters

C++ keeps strict >60 whole seconds while preserving the last-attempt fractional
phase. Unsigned elapsed milliseconds support tick wrap; observations in the
backward/half-range interval are ignored. These are the existing monotonic-clock
adapters, not native wall-clock-jump or signed-overflow parity. The timer starts
only after publication. Repeated start cannot rebase it. Restore creates a fresh
transient timer; it never resumes a process-local timestamp or VM local.

Frontend services autosave after UI, independent of speed and unfinished boot.
A due update attempts one save. Both success and failure rebase after I/O, so a
late update does not catch up and a storage failure does not retry each frame.
Checked publication changes only generation; other state, live revision and
retained boot completion stay valid. Storage failure retains live state/selected
files, queues feedback around unrelated modals and permits a later interval retry.
A successful retry clears obsolete queued feedback. Reset/logoff retires the owner.

External cancellation remains a session-lifetime mechanism. Observing it stops
the timer and reports once through existing Frontend stopped feedback. Clearing
the token or calling start cannot revive that stopped owner. No default provider,
replacement lookup or VM error path remains. The visible failed/stopped wording
is unchanged; catalog context now describes scheduler cancellation.

Retire session.autosave, scripts/session_autosave.lua, session-autosave-v1 and its
single due(integer)->boolean export under base 0.91.0/runtime v91. There were no
hosts. Eight providers remain: four game rules/data, two pending C++ audio
services and two mixed cases. API 1 and saved fields/schema/wire formats remain
fixed. v90 identities reject unchanged without conversion; translation-only packs
preserve gameplay identity. Retired feature/target requests reject before startup
or writes and the installed pack omits the script. [The current pack guide](../CONTENT_PACKS.md#l1d17-c-autosave-scheduling)
records that retirement. Automatic persistence remains separate from the L3
recurring gameplay rule and its save/restart acceptance.

## Verification boundary

[Timer/frontend checks](../../tests/session_autosave.cpp) retain pre-publication,
strict 60/61-second phase, backward time, wrap, I/O-inclusive attempts, one-shot
cancellation, pause/boot, no catch-up, restart, generation/revision preservation,
retained completion, nonregular-slot/partial-write failure, modal ownership and
deferred retry. Retired custom intervals, suppression and VM failures are removed.
[App checks](../../tests/session_autosave.py) cover startup/close and rejected
feature/replacement declarations without profile/preferences writes. Installed
checks use the installed app, ICU and pack with synthetic resources.

[historical slice log](../STATUS.md#historical-checks) records exact commands and observed backends. These checks do not
prove native interactive/world-save, audible, physical-input or other-platform
parity. Native save import, required game-provider state and persistent recurring
simulation remain separate work. Original source, retail data and personal saves
remain unchanged.
