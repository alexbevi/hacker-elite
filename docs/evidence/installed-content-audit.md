# Installed content and notices

## Checkpoint, 2026-11-13

M14b6 checks the current Linux and Intel macOS install trees, default/example
selection, runtime dependencies and notice provenance. It changes no build,
engine, content, API or save contract. Runtime code remains 0559bcc, base
0.124.0/runtime v123/body 9. [Metadata](installed-content-audit.json) records
counts, executable hashes, selections and private report hashes.

The default gameplay digest remains
0e54ea5804bab651882b16fc48d32f77250f4d9a10504e1134d25bc835d56de6.
The installed applications retain the previously checked hashes:

| Platform | Application SHA-256 |
| --- | --- |
| Linux x86_64 | f169bd732eed7cb3435f0c2dbebae255feaa4638653259447269834ace7c9b94 |
| Intel macOS | ccefa4f867745edbda7cb03be9a1ecb196dab7c7f2761c8826e6eab7e710edac |

## Fresh install and file provenance

Run the existing Dev install recipe into an empty temporary prefix:

```sh
cmake --install build/dev --prefix "$audit_prefix"
```

All 224 fresh macOS files match out/dev by size and SHA-256. Normalized paths in
the previous install manifest match that existing tree exactly. Every fresh
file also matches its current configured source or build artifact, including
directory copies and renamed notices. This repeats installation from existing
Dev artifacts; it is not a fresh-download build or a byte-reproducible compiler
claim. The original out/dev tree is untouched, and the previous generated
install manifest is restored after the alternate-prefix check.

| Installed content | Linux | Intel macOS |
| --- | --- | --- |
| Total files | 202 | 224 |
| Application and diagnostic executables | 18 ELF | 18 Mach-O |
| ICU data packages | 1 | 1 |
| Other files, valid UTF-8 text | 183 | 205 |
| Shared project/dependency notices | 22 | 21 |
| Additional app-bundle notices | None | 22 |
| Base/example pack license files | 3 | 3 |

All 183 common shared files match between platforms. Linux adds the shared SDL
notice and its application under bin; macOS instead has the app bundle and its
SDL notice. The complete platform-specific path sets match these install rules.
There are no symlinks, empty installed files, game-data directories or saves.

The base contributes 110 files, including eighteen Lua modules, two catalogs,
86 provenance records and two license files. The fifteen example packs contribute
51 files. Project notices, adapted-code notices, pinned dependency licenses and
the ICU data all match their configured inputs. This verifies notice transport
and bytes, not redistribution rights for recovered game wording.

## Runtime and selection checks

Both installed applications pass --smoke-test from /tmp with dummy video,
software rendering and dummy audio, exiting zero with empty stdout/stderr.
The macOS run uses the fresh prefix. Linux uses the separate source-free runtime
container's /opt/hacker-elite-current prefix. No retail data is needed for these
shell checks.

Using the installed ICU data and pack probe, resolve default content and then
each example separately:

```sh
hacker-elite-pack-probe --selection "$base_pack" --icu "$icu_data"
hacker-elite-pack-probe --selection "$base_pack" "$example_pack" --icu "$icu_data"
```

All fifteen examples resolve on both platforms with identical selected digests.
Fourteen change their one declared base game-rule target; the remaining base
bindings stay fixed. The catalog-only Help example preserves the default gameplay
digest. This checks installed selection, not execution of every rule export.
The [installed custom mission](installed-custom-gameplay.md) and
[recurring interest](recurring-interest.md) provide separate gameplay/restart proof.

otool -L reports only system libraries/frameworks for all eighteen macOS
executables. ldd resolves all eighteen Linux executable dependency lists without
a missing library or source-workspace path. Optional dynamically loaded SDL
backends are not exhaustively covered by these loader listings. The earlier
installed X11 and scoped Cocoa runs retain their own evidence.

## Retail exclusion and remaining gates

Git's only eight binary inputs are the documented original synthetic fonts;
their hashes match [the fixture record](../../tests/fixtures/README.md). They
are not installed. Both install trees contain only platform executables, the
pinned ICU data and UTF-8 content/notices. No installed file matches an original
retail archive hash. Original source HEAD/status/153 input hashes and sixteen
retail archive sizes/hashes remain unchanged. Private manifests and reports stay
outside Git; no captured artwork, audio or agent data is added.

Recovered strings remain covered by NOTICE's explicit provenance/publication
boundary. This local audit does not publish a build, certify a complete release
package, test Windows/MSVC or establish signing/notarization. Fresh source
acquisition, other architectures and minimum-version combinations are not rerun.
The [acceptance ledger](../tutorial-acceptance.md) still requires usable Cocoa
input/walkthrough, physical/IME checks, listening/intro, the supplied missing-row
investigation and actual Windows/MSVC/hosted results. Keep both plans active.
