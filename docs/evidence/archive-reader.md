# Retail archive reader

M2a establishes single-archive reads, independent of the SDL shell and content
packs. No native behavior outside this boundary was recovered in this slice.

## Reference identity

Read-only Ghidra inspection on 2026-11-02 used project `/Users/alex/Uplink.gpr`,
program `/Linux/uplink.bin.x86`, `x86:LE:32:default`, compiler `gcc`, image base
`0x08048000`. Ghidra's imported SHA-256 and the local executable both report
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Function bundles reported saved state with no unsaved changes. No annotations,
types or program state were changed by this investigation.

| Native anchor | Observed contract |
| --- | --- |
| `RsFileOpen` `0x0817d8d0` | Opens plain files directly; encrypted files pass through the header/filter/decryption path before opening the derived file. |
| `readRsEncryptedHeader` `0x0817d460` | Compares nine-byte headers, including the terminating NUL. `REDSHRT2` has an additional checksum header; it is not the same wrapper as `REDSHIRT`. |
| `decryptBuffer` `0x0817ce00` | Adds `0x80` to each payload byte modulo 256, equivalent to XOR `0x80`. |
| `BglOpenZipFile` `0x0817e840` | Scans physical local ZIP headers. Registers entries with compression method 0 and equal compressed/uncompressed sizes. It does not use central-directory order. |
| `BglSlashify` `0x0817e520` | Replaces backslashes with slashes and folds ASCII `A` through `Z` to lowercase. It does not perform Unicode case folding or dot-segment normalization. |
| `BTree<LocalFileHeader*>::PutData` `0x0817f1e0` | Equal keys descend left and create another node. Disassembly confirms `strcmp` followed by `JLE` at `0x0817f204`. |
| `BTree<LocalFileHeader*>::LookupTree` `0x0817edd0` | Returns the first equal node encountered. Combined with insertion order, lookup selects the earliest physical entry for a normalized key. |

The Linux `Load_Data` order and loose-file-first `RsArchiveFileOpen` path were
also rechecked at `0x080fe310` and `0x0817d2a0`. They belong to the next M2
mount/lookup slice and are not implemented by this single-archive API.
[M2b](resource-mounts.md) now implements them through the `Resources` owner.

## Standalone mapping

[ResourceArchive](../../src/resources/archive.h) owns the file snapshot and
miniz reader state. Construction validates/indexes the archive; `read()` returns
caller-owned bytes that survive reader destruction. Names use the native ASCII
and slash rules. Duplicate selection compares physical local-header offsets,
including when the central-directory entries are reordered.

In single-archive mode, [the probe](../../tools/asset_probe.cpp) reads one
archive/member and reports byte count and computed CRC-32. On Windows its wide entry point preserves native
file paths, then converts member arguments to UTF-8. It does not initialize SDL,
write extracted files or select a dataset in this mode. M2b adds a separate
`--dataset` mode that composes ordered archives and loose files.

This is C++ format/I/O machinery. There is no default-pack behavior ID, script
entry, gameplay state or localizable game string for this slice. The future pack
resolver retains its separate ID, path-collision and replacement contracts.
Developer diagnostics remain outside game catalogs.

## Deliberate differences and limits

- miniz requires a complete ZIP central directory. Native BGL scans local
  records and stops at later non-local headers. Partial/local-header-only ZIPs
  and self-extracting prefixes are outside this implementation's contract.
- Reads validate CRC-32 and report malformed data instead of reproducing the
  native unchecked reads. Only selected member data is decompressed/CRC-checked;
  opening an archive is not a full integrity scan.
- Stored entries reproduce the observed native format. Deflated entries are an
  explicit compatibility extension. ZIP encryption and `REDSHRT2` are unsupported.
  Directory entries are not exposed as assets. Embedded NUL names are rejected;
  full names are read instead of using miniz's truncated stat-name field.
- The 256 MiB input and 64 MiB per-member limits are project memory policies,
  not recovered native constants. There is no streaming API yet. Member names
  remain byte identifiers with ASCII folding, without charset conversion or
  Unicode case folding.

## Verification

[Synthetic tests](../../tests/archive_probe.py) create archives with Python's
independent ZIP/deflate implementation and compare probe results with `zlib` CRC.
They cover both wrappers, stored/deflated/empty data, ASCII/slash lookup,
physical-order duplicates with reversed central-directory order, UTF-8 paths,
long names, missing/corrupt data, unsupported features and declared size limits.
Returned data is used after the temporary reader is destroyed by the probe.

Retail checks, build configurations and remaining platform limits are recorded
in [historical slice log](../STATUS.md#historical-checks). Synthetic fixtures contain no retail data.
Successful byte reads do not establish image/font decoding, resource precedence,
native executable replay, UI or gameplay parity.
