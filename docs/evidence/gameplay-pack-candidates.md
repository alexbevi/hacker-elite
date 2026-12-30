# Declared gameplay candidates

A pack candidate owns its validated declarations and Lua source. Its per-pack digest
identifies that content. See [behavior selection](behavior-selection.md) for resolved
gameplay identity.

## Schema and ownership

[CONTENT_PACKS.md](../content/runtime.md#implemented-m5b1-behavior-candidates) defines
the `behaviors-v1` manifest extension. Owned behavior IDs, exported operations,
primitive signatures, state-schema declarations, source paths, limits and explicit
replacement targets are parsed before publication. Script-only candidates may
have empty catalogs and null default locale. Dependencies retain exact versions;
replacement targets require a direct dependency and an owned local provider.
Target existence, signature compatibility and competing-provider checks remain
M5b2, alongside actual provider resolution and bounded activation.

Every unique declared source path is retained once as owned bytes. Gameplay
entry files and reachable private modules contribute their hashes.
Source files use the existing portable spelling/containment rules, with at most
1 MiB of nonempty UTF-8 text and no NUL/binary-chunk prefix. Catalog and source
roles cannot share a path; multiple behaviors may share one declared module.
The 64 MiB candidate and 256 MiB CatalogSet input budgets now include sources.
Declared sizes are checked before hashing oversized candidates; actual reads
still enforce file/remaining-pack limits if files change during loading.
These are input limits, not process-memory bounds or filesystem transactions.

Discovery does not execute or compile Lua. Malformed Lua syntax/exports can be
inspected as candidate data; it is not approved for gameplay. M5b2 must validate
activation before making a provider live. Snapshots/digests read no files after
loading and outlive directory edits/removal when their owning data is retained.
Failed replacement loading leaves the caller's previous snapshot untouched.
Retail archive precedence and script host permissions remain separate contracts.

## Canonical local digest

SHA-256 uses [PicoSHA2](https://github.com/okdshin/PicoSHA2), v1.0.1 at commit
`161cb3fc4170fa7a3eca9e582cebd27cc4d1fe29`, pinned in
[PicoSHA2.cmake](../../cmake/PicoSHA2.cmake). The release-tag/commit identity and
archive bytes were checked; the archive SHA-256 is
`6cf473a00c98298d3ddee0aed853e3c799791f49dbc01c996ea46cb248e85802`.
Only the header is used. The MIT license installs in shared and macOS bundle
license directories. No system crypto library, extra toolchain or floor change.

The canonical record has kind `hacker-elite.pack-gameplay.v1` and includes:

- Pack ID, `script_api: 1`, Lua language `5.5` and the engine runtime-contract tag.
- Sorted gameplay requirements, excluding the three catalog-only capabilities.
- Behavior declarations: relative script path, public-to-Lua function mapping,
  exact argument/result kinds, optional-export markers, state schema and fully
  expanded limits.
- Each behavior entry's source path and SHA-256 of its exact bytes.
- Ordered direct imports on each behavior and a `behavior_modules` object
  containing the script path, ordered imports and exact source SHA-256 for
  each reachable private module. Unreachable modules are outside the digest.
- Explicit target-to-local-provider replacement declarations.

Encoding is compact UTF-8 JSON with lexically sorted object keys, no ASCII
escaping and no trailing newline. Numbers are unsigned decimal integers; no
floating values enter this record. Omitted limits normalize to ScriptProgram's
explicit defaults. Optional exports use `optional: true`; absent and false markers
normalize to omission. Source whitespace/line endings remain significant bytes. Repository Lua files
use LF through `.gitattributes`; test modules are written as exact UTF-8 bytes.
The record is hashed without rereading source files. The probe reports the
record, digest and behavior entry sizes/hashes so another implementation can reproduce it.

Catalog bytes, locales/default locale, release/title/provenance, manifest layout,
filesystem root, unlisted files and dependency release strings are excluded.
A pure catalog candidate has no gameplay record. Dependency relationships are
not resolved by this local digest: M5b2 must include gameplay dependency edges,
actual providers and their digests in the resolved selection identity, while
excluding translation-only nodes. Do not use this per-pack digest as a save gate.
Schema declarations do not implement persistence or validate serialized state.

[scriptRuntimeContract](../../src/scripts/contract.h) identifies the pinned Lua
release/patches, primitive binding semantics and exposed VM surface. Semantic
changes require a new tag; limits are shared with ScriptProgram and normalized
per behavior. This header refactor leaves the M5a runtime behavior unchanged.

## Checks

```sh
cmake --build --preset dev
ctest --preset dev -R '^gameplay-pack|^script-|^catalog-|^base-catalog'
```

The new probe test compares records and module hashes with Python hashlib across
UTF-8, block-padding boundaries and a million-byte source. It checks invariance
under translation/default-locale/release/metadata/order/relocation changes, and
sensitivity to code, signatures, state schemas and limits. Source/API/type/path/
replacement errors and aggregate input limits are rejected. Infinite Lua in a
candidate proves discovery does not execute it. The C++ lifecycle check removes
source files, destroys the candidate owner, then runs the retained Lua snapshot;
it also checks failed replacement loading and standard SHA-256 vectors.

Dev/Release/ASan checks, installed/relocated probes and affected catalog checks
are recorded in PROGRESS. GCC/MSVC/AppleClang CI is configured; Linux, Windows,
arm64 macOS and minimum toolchains remain untested. New provider selection,
gameplay fingerprints, activation/signature enforcement and default/custom UI
behavior are still M5b2/M5c work. No game/native parity is claimed here.
