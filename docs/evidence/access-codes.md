# Remembered access codes

T8a3a supplies the storage prerequisite for Password Breaker completion. Lua
already decides completion through tasks.password-breaker. C++ owns protocol
parsing, bounded storage and save validation. Live task/target/RNG publication
remains T8a3b; this record does not claim a runnable tool.

## Native reference

Read-only inspection on 2026-11-11 verifies project `/Users/alex/Uplink.gpr`,
program `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000,
6,710 functions, analyzed true and SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Revision remains `1792877132011:770c9b27:3`, unsaved false. No annotation or
retail execution occurred. Manager 12.2 identifies ready Uplink PID 9614; doctor
retains its known basename/exact-program-path mismatch while exact MCP reads
succeed. These are Linux findings, not other-binary parity.

| Anchor | Recovered contract |
| --- | --- |
| Agent::ParseAccessCode, 0x08100f20 | Copy at most 255 bytes, count apostrophes. Two quotes return the one quoted value as both key and code. Four return first and second quoted values. Other counts fail. Labels and separators are not interpreted. Empty fields parse. |
| Agent::GiveCode, 0x08101540 | Visit matching-host entries. An identical full value returns unchanged. If both values parse and their first fields match, remove the old entry and insert the new one. Otherwise add another entry for that host. No authentication grant. |
| Computer::GenerateAccessCode, 0x08109bd0/0x08109c70 | Generate NAME:'name', CODE:'code' or CODE:'code', without escaping. GiveCode asserts on more than 127 bytes before copying into its 128-byte allocation. |
| BTree<char*>::PutData, 0x0805a090 | Equal host keys descend left; duplicate keys are supported. |
| ConvertIndexToDArray/ConvertToDArray, 0x08059a60/0x08059b30 | Both call their matching recursive traversal. |
| RecursiveConvertIndexToDArray/RecursiveConvertToDArray, 0x080599e0/0x08059ab0 | Visit current node, then left subtree, then right subtree. Host and value arrays retain matching indices. |
| BTree<char*>::RemoveData, 0x081023e0 | Locate the exact host/value pointer, promote a child/subtree or clear the node, then allow reinsertion. |

For a host's equal-key path, insertion follows existing entries. Replacing a
parsed key removes that entry and reinserts it after the other codes for that
host. The standalone vector preserves that per-host order by erase/append.
Its global order remains the existing standalone insertion order; it does not
serialize the native pointer tree. Current UserID consumers filter by host.

A password-only CODE:'rosebud' has storage key rosebud, not admin. The separate
UserID prefill convention supplies admin for its Name field. Consequently a
two-quote value and a four-quote value can replace one another when their first
quoted fields match. Do not introduce a key based on protocol labels or kind.

## Standalone contract

[access_codes.cpp](../../src/game/access_codes.cpp) implements the native quote
parser with borrowed string views, plus bounded UserID protocol construction.
Initialization reuses that constructor. It preserves valid UTF-8 bytes and does
not invent escaping. Apostrophes inside
fields can make the native quote grammar unparseable; such opaque values can
still be remembered. Construction/storage reject oversize or invalid UTF-8
input without truncation,
credential diagnostics or mutations.

[SessionState::rememberCode](../../src/game/session_state.h) is a storage
mechanism for a prepared world candidate. It requires a known host and new
values up to 127 bytes, ignores exact duplicates, replaces the first matching
parsed key, and otherwise appends. It stages allocation/removal/insertion before
publishing the vector. At the existing 256-entry limit, duplicates and
replacements remain valid; a new entry fails. No RNG, grant, clock or file write
occurs. The later task/session owner must validate when and where to publish.

Current state validation permits multiple values per host, rejects exact
duplicates and rejects colliding parsed keys in the player's code bank. Message
bundles can carry different updates to one parsed key; delivery remains a later
game rule. Both collections retain the existing 256-entry and UTF-8/NUL-free
128-byte persisted-value bounds. The latter preserves previously accepted data;
new native-style insertion/construction uses 127 bytes.

HESESS01 body version 5 keeps the address/value representation and records the
expanded collection contract. Versions 1–4 still enforce their original
one-code-per-host rule during decoding. Pure read/open never rewrites them;
normal save writes version 5. The runtime identity becomes v106 because the
expanded output validity also applies to initialized code banks. No Lua host,
signature, script source, provider count or state schema is added.

The existing C++ UserID controller reuses the parser. Four quotes supply the
captured name/code; two supply admin plus the one value. Captions remain catalog
output and cannot become credential authority. Rows preserve their individual
raw values. The existing 29-row viewport bound remains; this slice adds no
scrolling or general account database.

## Checks and limits

The focused contract checks parsing, native cross-kind key collisions,
erase/append order, duplicate/full-bank behavior, failure atomicity, UTF-8,
version-4 conversion and version-5 player/message round-trips. UserID integration
checks save/reopen with two accounts at the same host, independent prefill and
no grant before Proceed. [historical slice log](../STATUS.md#historical-checks) records executed commands and results.
No native runtime, full tutorial, audible or other-platform parity is claimed.
