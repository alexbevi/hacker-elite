# Empty file-server creation

## Reference and boundary

Read-only recovery uses `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The verified connection returns revision `1792877132011:770c9b27:4`, unsaved false.
Evidence is reachable decompiled control flow, constructors and field setters.
No native executable ran and no database mutation was made.

| Function | Address | Contract |
| --- | --- | --- |
| WorldGenerator::GenerateEmptyFileServer | 0x081572e0 | Exact raw-name reuse, or unlisted type-0 birth with empty 100-GQ bank and UserID/File Server screens. |
| NameGenerator::GenerateFileServerName | 0x0813f760 | Composes `%s File Server` without RNG. |
| WorldGenerator::GenerateLocation / GenerateValidMapPos | 0x081564c0 / 0x08155fd0 | Land/retry placement, then four right-to-left R(1000) address components. |
| Computer::Computer / Security::Security | 0x0810b920 / 0x0811e730 | Empty records/logs/systems, running/open flags set; zeroed counters. |
| Computer::SetIsTargetable | 0x08109a10 | Writes the targetability byte at +0xb4. |
| Computer::SetName | 0x0810b400 | Asserts raw name length below 64 before copying its 64-byte field. |
| VLocation::VLocation | 0x08170000 | New locations have display zero; listed is initially true. |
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
explicitly unlisted; its constructor leaves display zero.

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
rerolling. Full caller recovery still needs independent numeric/order vectors,
source placement, account/text/objective composition and checked publication.
The empty-server helper alone does not establish that branch.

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
