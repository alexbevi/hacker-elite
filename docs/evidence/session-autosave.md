# Native autosave cadence

## Native and source evidence

Read-only recovery used `/Linux/uplink.bin.x86` (x86:LE:32, gcc, base
`0x08048000`), SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The saved Ghidra revision was `1792877132011:770c9b27:3`. See the [reference identity](../../UPLINK-ARCHITECTURE.md#binary-and-resource-identities).

| Native anchor | Proven contract |
| --- | --- |
| Game::Update, 0x0805ab80 | World/View/Interface run only at positive speed. Autosave is outside that gate. time() must be strictly greater than last+60; save once and read time() again after the attempt. |
| App::SaveGame, 0x0804d880 | Skip NEWAGENT. Open temporary output, serialize, close/encrypt and copy to the profile. Open/copy failures return; Game::Update still advances its boundary. This unchecked native world format is excluded. |

## Additional native disassembly

Game::Update 0x0805ab80 gates simulation with JLE at 0x0805ab8f, then reaches
the independent autosave check at 0x0805abc1. ADD 60/CMP/signed JLE at
0x0805abd0/0x0805abd3/0x0805abd5 excludes equality. After SaveGame, the calls/store
at 0x0805abf8/0x0805ac04/0x0805ac09 resample time and refresh the boundary even
after a failed attempt. Pause does not skip autosave; there is no catch-up loop.

## Standalone adaptation

Use the [background autosave contract](../content/sessions.md#background-autosave)
for the current owner, monotonic clock and checked storage behavior. The
[session-autosave check](../../tests/session_autosave.py) covers the standalone
mechanism. Native timing above comes from disassembly.
