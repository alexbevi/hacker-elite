# Native evidence

Keep the reasoning needed to recover or correct behavior: the reference binary,
qualified functions/addresses, proven rules, deliberate differences and unresolved
questions. Add a focused record here when the Uplink architecture needs more
space. Update an existing contract instead of adding a record for each slice.

[content-origins.json](content-origins.json) consolidates retained native addresses,
text use sites and adaptation notes from the former pack-side records. Its shared
reference identifies the binary once. It omits repeated API declarations, release
versions, retired-API histories, per-string hashes and copies of current catalog
text. These are recovery notes, not a second runtime contract or parity claim.

The [pack guide](../CONTENT_PACKS.md) owns public APIs; the
[runtime inventory](../runtime-inventory.md) identifies their current owners.
Git retains the removed migration bookkeeping. Source imports remain documented
in [migration-source.md](../migration-source.md) and its dated comparisons.
Historical next-slice and acceptance statements apply to their recorded revision;
[STATUS](../STATUS.md) owns the current open checks. Links to the historical slice
log explain how to retrieve its exact commands and results from Git.

Independent text expectations used by tests remain in
[login-strings.json](login-strings.json) and the
[gateway-boot fixture](../../tests/fixtures/gateway-boot-strings.json).
Credits and license notices remain in the pack manifest and project NOTICE.
