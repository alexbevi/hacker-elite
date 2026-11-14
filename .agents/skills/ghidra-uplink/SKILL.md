---
name: ghidra-uplink
description: Recover or verify a bounded Uplink behavior in Ghidra before implementing it in Hacker Elite, including native state, timing, strings and variant identity.
---

# Uplink native evidence

Read the relevant section of [UPLINK-ARCHITECTURE.md](../../../UPLINK-ARCHITECTURE.md)
and its source mapping. Use the ScummVM implementation to locate the question,
then check the actual native caller and state contract.

For game-policy recovery, read
[CONTENT_PACKS.md](../../../docs/CONTENT_PACKS.md#mapping-recovered-behavior-into-packs).
Map the native contract to a default-pack behavior, host operations, owned text
and persistent state; keep C++ mechanisms separate. Update the pack guide when
the slice implements or changes an authoring/API contract.
Apply [the ownership decision](../../../docs/script-boundary.md) first: native
UI navigation, presentation timing, animation and UI audio map to C++ controllers
and catalogs. They do not need Lua behavior IDs. Split mixed game permissions or
economic rules from the view. For recurring gameplay, prove schedule/order and
saved cursor/provider-state requirements before designing dispatch or persistence.

## Connect to the right binary

The imported reference is project `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, language `x86:LE:32:default`, compiler `gcc`, base
`0x08048000`, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
These are expected identities, not proof of the current connection.

When `ghidra-manager` is available, start with `status`, `instances --json` and
`doctor /Users/alex/Uplink.gpr --program /Linux/uplink.bin.x86 --json`. Use
`sync --dry-run` when checking version drift, not an unrequested upgrade.
Discover available MCP tools, verify the responding project and open program,
then inspect language, image base, imported-file hash and analysis state.
Pass the exact program path on every call that accepts `program`.

If the project is elsewhere, locate it through manager project discovery or
the user's configured path and prove its identity. Never silently select a
different binary because its filename matches. If tools are unavailable,
continue independent source/docs work and state which native claims remain
unverified; do not manufacture implementation details.

## Recover one contract

Start with one trigger and follow its reachable calls, state reads/writes,
resource lookup, output text, timing and failure paths. Inspect disassembly
when decompiler casts, signedness, floating-point rounding, arguments or callback
order are ambiguous. Check ownership across screen replacement and cancellation.
Separate observations from implementation choices and unresolved questions.

Record a compact evidence entry in the Uplink architecture, or under
`docs/evidence/` when it needs more space. Update the existing contract when
possible; keep origin notes repository-only. Do not mirror the API, release
history or catalog hashes in pack-side provenance files. Useful entries cover:

- Behavior/trigger and source revision.
- Exact project/program identity and qualified native functions/addresses.
- Proven branches, mutations, resource/string use and lifetime/timing rules.
- Evidence used, such as control flow plus resource bytes or an execution trace.
- Pack/behavior IDs, standalone source/script entries, host operations/events,
  qualified string IDs, state schemas and deliberate differences.
- Checks performed, their revision and remaining uncertainty. Separate default-pack
  native comparisons from custom-provider extension checks.

An address match or readable decompilation is not a parity result. Archive
identity does not establish executable parity. Keep Linux retail, demos,
Windows and macOS mappings separate; transfer names/namespaces only with a
reviewed match, and require independent evidence for signatures and layouts.
Do not expand a behavior slice into a general symbol-recovery campaign.

For strings, follow use sites and placeholders; distinguish captions from
resource paths, protocol values and internal IDs. For scripts, preserve state
ordering, native numeric conversions and RNG/time inputs. Keep addresses in
evidence records, not scattered through implementation comments.

Preserve original imported binaries. Use a separate derived import for unpacking
or repairs, and read back/re-decompile changes before relying on them. Do not
start naming/type/repair mutations merely to support a read-only question.

## Optional deeper workflows

This skill adapts the behavior-slice and evidence guidance in the local
`ghidra-manager` repository. If it is available, consult these references for
larger investigations; they are optional and not runtime/build dependencies:

- [Behavior slices](../../../../ghidra/skills/ghidra-decompile/references/behavior-slices.md)
  for structuring a native contract.
- [Evidence and naming](../../../../ghidra/skills/ghidra-decompile/references/evidence-and-naming.md)
  for confidence, types and cross-binary matches.
- [Manager operations](../../../../ghidra/skills/ghidra-manager/SKILL.md)
  for project readiness or environment diagnosis.

The standalone project owns its workflow. ScummVM handoff conventions in those
references do not override [AGENTS.md](../../../AGENTS.md).
