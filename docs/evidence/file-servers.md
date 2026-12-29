# Empty file-server creation

## Reference and boundary

Read-only recovery uses `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The verified connection returns revision `1792877132011:770c9b27:4`, unsaved false.
Evidence is reachable decompiled control flow, constructors and field setters.
No native executable ran and no database mutation was made.

Fresh read-only recovery of the constructor and all three setters confirms the
visibility mapping below. It corrects the former conflation of the zeroed +0x60
field with the displayed byte at +0x65. Existing captured visibility is preserved
on reuse and restore; this default-rule correction does not migrate saved hosts.

| Function | Address | Contract |
| --- | --- | --- |
| WorldGenerator::GenerateEmptyFileServer | 0x081572e0 | Exact raw-name reuse, or unlisted type-0 birth with empty 100-GQ bank and UserID/File Server screens. |
| NameGenerator::GenerateFileServerName | 0x0813f760 | Composes `%s File Server` without RNG. |
| WorldGenerator::GenerateLocation / GenerateValidMapPos | 0x081564c0 / 0x08155fd0 | Land/retry placement, then four right-to-left R(1000) address components. |
| Computer::Computer / Security::Security | 0x0810b920 / 0x0811e730 | Empty records/logs/systems, running/open flags set; zeroed counters. |
| Computer::SetIsTargetable | 0x08109a10 | Writes the targetability byte at +0xb4. |
| Computer::SetName | 0x0810b400 | Asserts raw name length below 64 before copying its 64-byte field. |
| VLocation::VLocation / SetListed / SetDisplayed / SetColorDisplayed | 0x08170000 / 0x0816f670 / 0x0816f680 / 0x0816f690 | Independent listed, displayed and colour flags at +0x64/+0x65/+0x66 start true/true/false. |
| UserIDScreen::UserIDScreen / SetNextPage / SetDifficulty | 0x081118b0 / 0x081115e0 / 0x08111600 | Constructor difficulty is 1 at +200; next page is independent at +0xc4. |
| MissionGenerator::Generate_StealAllFiles | 0x0813dc10 | Calls this factory before creating a temporary security-3 account and source files. |

## Native behavior

GenerateEmptyFileServer first composes the employer's raw File Server name and
asks World::GetComputer for that exact name. A hit returns the existing pointer
without examining its kind, clearing its files/accounts, sampling a location or
creating screens. The raw lookup is independent of displayed text.

On a miss, GenerateLocation first chooses a valid map point. Each point samples
R(593), R(314), repeating until the mask's red channel is nonzero. An occupied
point lies within the inclusive one-pixel square of an existing location. The
33rd land point is accepted even when occupied. Four R(1000) calls follow; the
last draw supplies the leftmost printed address component. The new location is
explicitly unlisted. The factory never clears the constructor's displayed flag
or sets its colour flag. The standalone display value is therefore 1,
independently of listed=false. The zeroed +0x60 field is not the displayed flag.

The new Computer is type 0, with the generated name/company/address, trace speed
0, action 1 and targetable false. Constructor running/open flags remain true,
with empty account/security/log banks and zero recent counters. Its file bank is
resized to 100. UserID page 0 has company main title, File Server subtitle and
next page 1. Its constructor's difficulty 1 is not changed. Page 1 is a Generic
screen of kind 6 with the same titles. Native world registration occurs after
those objects have been prepared.

The ALL-theft caller later adds a temporary account, captures its access code,
generates files on the victim and enlarges the delivery bank if needed. These
are caller responsibilities, not empty-server defaults. Generate_StealFile's ALL
branch samples GetRandomComputer(0x46) and skips a same-company target without
rerolling. [Selected caller preparation](all-file-theft.md#selected-generation-candidates)
now covers account/file/offer composition and independent numeric/order vectors.
The later [parent selection/publication](all-file-theft.md#live-generation-selection-and-publication)
now composes that child for supported captured worlds.

### Retail factory comparison

The Windows x86 factory at `0x004dbc90`, Linux x86-64 factory at
`0x004f0930` and macOS factory at `0x100139b70` compose the same
File Server name and return a found site before generating a
location. The Windows lookup at `0x004dbd11` branches to the
return path at `0x004dbe82` on a hit. The Linux x86-64 lookup at
`0x004f0981` and macOS lookup at `0x100139bd0` also return on a hit
without checking the running flag. The offline reuse paths can
therefore keep the existing layout, accounts and file bank.

Windows `0x004da9b0` and Linux x86-64 `0x004efc90` choose a
map point before four bound-1,000 draws. The fourth draw supplies
the leftmost address component. The Windows map routine at
`0x004d4e50` rejects water before the occupied-point counter,
and accepts the 33rd land point after 32 occupied rejections.
Linux x86-64 does the same at `0x004ef810`.

On a miss, the factories keep the location unlisted and begin
with a 100 Gq bank. Page 0 is UserID with successor 1. Page 1 is
Generic subtype 6 with its return ID left at −1. The Windows
Generic constructor at `0x004411c0`, Linux x86-64 constructor at
`0x004af760` and macOS constructor at `0x1000dd210` set that
default. The factory registers the new computer after creating
both pages. Account creation belongs to the caller.

A Lua host replay checked a name hit with zero draws and no map
read, a fresh birth on the first sample, a water retry followed
by an occupied point, and an occupied 33rd land point. Each birth
declared the expected address and one empty bank. The Windows and
Linux x86-64 findings come from static disassembly. Live account
grants and offline reuse are covered by the [campaign issuance
probes](ordinary-missions.md#offline-campaign-file-servers).

## Standalone mapping and adaptations

world.file-server/create is a selected stateless command. Its default function
shares company_world.lua's existing location policy. Lua owns the raw name,
reuse decision, placement/RNG and declared server fields. C++ owns captured
lookups, red-channel image reads, bounded/scoped computer and bank declarations,
paired empty log storage and complete candidate validation. The canonical
[authoring contract](../content/world.md#selected-empty-file-servers) defines the
new API explicitly; it is not inferred as a native modding interface.

The common world-creation owner returns its state/address by value. Existing
company, population, record and person-factory callers still consume the same
state result. A file-server invocation cannot reset an existing domain, mutate
an old computer or add people/accounts/systems. Exact-name reuse preserves even
unknown existing bank/log fields and consumes no default RNG or map read.
Creation returns one matching new computer/host plus its staged RNG, with all
other domains intact. Display recipes use semantic English IDs; raw names stay
independent. Native overlength assertions and unsupported address collisions
become bounded failures without truncation, retry or partial publication.

The portable RNG differs from native libc rand. Independent vectors check draw
order/ranges, mask rejection, occupied retries including the 33rd point, address
component order and resulting portable state. Other checks cover raw-name reuse
without a map, case-sensitive misses, native field defaults, custom fields/text/
capacity/RNG, scope/result/capacity failures, budget/heap/cancellation and late
rollback. Positive candidates round-trip through existing storage; tracing off/on
agrees. Shared company/population/person/financial checks cover the common owner.
These checks do not establish live host publication, type-0 login/transfer UI,
default ALL generation, physical input/audio or native runtime parity. No success
trace or credential grant is emitted by this private factory.

## Live dedicated file servers

Fresh exact-program recovery at revision 1792877132011:770c9b27:4 follows the
factory through GenericScreen::GenericScreen 0x0810ea70,
UserIDScreenInterface::ProceedClick 0x080b75b0, RemoteInterface::RunScreen
0x080ae120, FileServerScreenInterface::Create 0x0809aa30,
IsVisible 0x08099ea0, CloseClick 0x0809b360 and AccessLog::SetProperties
0x0811aef0. This is read-only control flow, not native execution.

UserID validates the actual record, sets its security, logs login, starts a trace
only for exact admin and follows next page 1. RunScreen maps Generic subtype 6
directly to FileServerScreenInterface; there is no menu or additional permission
threshold. Create's virtual early-return check only tests whether its title button
already exists. Temporary-account security 3 does not imply a file-list cutoff.
The page uses the raw company title and File Server subtitle.

The Generic constructor sets next page -1 and the empty-server factory never
changes it. Create still registers Close with that value. CloseClick resolves
the current computer but calls RunScreen only when next page differs from -1;
Escape delegates to Close. Both therefore leave this dedicated page active.

File-server Create appends Accessed fileserver after UserID's login entry, with
current date, connection ghost and owner PLAYER. SetProperties assigns its final
argument 1 to type and preceding argument 0 to suspicion. It is a type-1 paired
log with suspicion 0. The earlier file-page evidence had reversed those argument
names; that statement is corrected in place. No credential is added to this entry.

The standalone captures the C++ layout on a new file-server birth. Body 52 saves
it without consulting names, type 0, file contents or missions. Reuse leaves old
layouts alone. Unknown older type-0 computers stay unsupported. The permission
rule receives the semantic file-server role. Desktop preflights the
[Lua view](../content/security.md#authorized-remote-file-server) before
publishing the grant and bank together.
The access-logs-v4 file_server event runs after login in that same private
candidate, with typed failure propagation and count-only committed diagnostics.
The [canonical contract](../content/authentication.md#dedicated-file-server-interface)
defines authoring and scope.

The focused check covers native titles, wrong credentials/known-code fill,
security 3 and 99, direct entry without a menu, Close/Escape no-op, custom denial
and log metadata, writer/view/missing-bank rollback, stale layout, bidirectional
File Copier work and saved layout/data with retired authority/tasks. Tracing
off/on agrees. Wire/slot checks preserve known/unknown layout and reject invalid
values or pre-52 keys without activating the factory. Existing company/test page,
authentication and log checks cover shared consumers. These checks do not prove
default ALL target selection, checked generation publication, other file-page
and row-access log producers, physical input/audio or native runtime parity.

The later [parent integration](all-file-theft.md#live-generation-selection-and-publication)
adds default ALL target selection and checked generation publication. Its checks
remain distinct from this factory and interface evidence.

### File Server entry from a menu

In `/Linux/uplink.bin.x86` at revision `1792877132011:57ded7a6:28`,
`RemoteInterface::RunScreen` at `0x080ae120` selects the same File Server
interface for a Generic subtype 6 page reached from a menu. The title button
serves as the duplicate-creation guard. For a new page, `Create` at
`0x0809aa30` appends the entry to the computer's LogBank before registering
the buttons.

A windowed macOS 1.6.9 LLDB run opened the assigned page of a staged LAN
kind-7 node with Connect at `0x1000314b0`. This added one visible/original pair
to the physical LAN computer before row activation. Both entries contained
`Accessed fileserver`, type 1, suspicion 0 and owner `PLAYER`. The assignment
was staged through the [existing LAN probe](ordinary-missions.md#macos-file-server-controls-after-reload).

In Hacker Elite, `Desktop::installFiles` calls `GameSession::recordFileServerEntry`
after page preflight for menu entry, including from a LAN main server.
`world.access-logs` reuses `file_server` and
`org.hackerelite.base:access-log.file-server`. The dedicated UserID path keeps
the entry in its authentication candidate.

### Uplink Internal Services administrator File Server

In `/Linux/uplink.bin.x86` at Ghidra revision `1792877132011:0c9fe5fc:41`,
`WorldGenerator::GenerateUplinkInternalServicesSystem` (`0x0815f5e0`)
gives administrator menu 2 a File Server row at security threshold 1.
It routes to page 14, a GenericScreen subtype 6 with next page 2.
`FileServerScreenInterface::CloseClick` (`0x0809b360`) uses the current
computer and configured next page. Escape (`0x0809b450`) invokes Close.
Opening and selecting rows use the same File Server callbacks as other hosts.

The constructor gives the computer a 100-slot bank and places the Agent
Directory reader before nine encrypted data parts. It skips part 4.
The [selected opening provider](../../packs/hacker-elite/src/game/session/initialize.lua)
already prepares these records. This was a static check of the configured route,
shared callbacks and initial bank.

### File row access

Linux `FileServerScreenInterface::FileClick` at `0x0809af70` and macOS
`0x100057da0` add the scroll offset to the activated row and resolve the
physical computer from the open screen. The running-Firewall check comes
before the row lookup. A missing row with memory index −1 produces no log.
An occupied row appends its access log before tool dispatch. A free-space
row dispatches the bank and memory start first, then logs the absolute row
index. Both paths use the connection ghost, owner `PLAYER`, type 1 and
suspicion 0. Ghidra revisions `1792877132011:57ded7a6:28` and
`1792887617858:2b0e7620:81`.

A windowed macOS 1.6.9 probe reopened the [staged kind-7 Files page](ordinary-missions.md#macos-file-server-controls-after-reload).
The debugger cleared task selection and clicked the free-space row. The
recorded row index was 6 and the memory start was 33. Both log copies
appeared on the LAN computer with the row index, no file was placed and
the page stayed at Guest level 10.

The [selected writer](../content/logs.md#file-server-row-access) publishes
the reconstructed event beside any prepared tool change. The standalone
File Server contract covers occupied and scrolled free rows, Firewall
denial, and rollback after a replacement writer appends and fails.
