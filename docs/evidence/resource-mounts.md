# Retail dataset mounts

M2b adds a directory-backed `Resources` owner and a dataset mode to the asset
probe. It builds on the [single-archive reader](archive-reader.md), without UI,
script or pack loading.

## Evidence and identity

Read-only Ghidra inspection on 2026-11-02 verified project `/Users/alex/Uplink.gpr`,
program `/Linux/uplink.bin.x86`, language `x86:LE:32:default`, compiler `gcc` and
image base `0x08048000`. The imported executable SHA-256 and the current file
both match `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Function bundles report saved state with no unsaved changes. No annotations or
program state were changed. The manager's doctor still reports a basename/path
mismatch; MCP project metadata identifies the exact full program path.

| Native anchor | Observed contract |
| --- | --- |
| `Load_Data` `0x080fe310` | Loads `data.dat`, `graphics.dat`, `loading.dat`, `sounds.dat`, `music.dat`, `fonts.dat`, `patch.dat`, `patch2.dat`, `patch3.dat`, in that order. Stops on failure. `world.dat` is not loaded. |
| `TestRsLoadArchive` `0x080fe280` | Reports the failed archive and returns false when `RsLoadArchive` fails. |
| `RsLoadArchive` `0x0817d9b0` | Opens the named archive below `rsapppath`, then calls `BglOpenZipFile`. It also has a parent-of-`lib` fallback that the explicit standalone data-directory API does not reproduce. |
| `BglOpenZipFile` `0x0817e840` | Inserts normalized member names into the shared `files` tree in physical entry order. Later archives use the same tree. |
| `PutData` `0x0817f1e0` and `LookupTree` `0x0817edd0` | Insertion keeps equal keys in the left subtree; lookup stops at the first equal node. Earlier archives therefore win duplicate keys. |
| `RsFileExists` `0x0817d200` | Probes the supplied loose path with `fopen`, without archive-name folding. Native loose-file case behavior follows the host filesystem. |
| `RsArchiveFileOpen` `0x0817d2a0` | Tries the loose path first, then archive lookup/extraction. Returns failure if neither works. |
| `RsArchiveFileOpen` `0x0817d3d0` | Opens the selected path with `fopen`; it does not select a different archive after that open fails. |

Source `Resources::load` supplies the six-base-archive macOS variant, the
depth-four loose index, earlier-archive priority, and clearing mounts after
failure. `common/fs.cpp` supplies case-insensitive cached paths and the depth
boundary: files at the root and under up to three nested directories. These
are migration contracts, not fresh native macOS/Windows findings. Native Linux
evidence establishes the nine-archive order and loose-first result only.

### Separate world.dat payload

The exact Linux x86 program has two references to the `world.dat` path
format at `0x081ad118`. Both are in `VerifyLegitAndCodeCardCheck` at
`0x080fe6a0`, which reads the file as part of startup verification.

The local GOG and Humble Linux packages supply byte-identical files with
SHA-256 `0666e5dafd6fdcf9cb37b40c6f0a91a188a8c029420e40d3d963752bf997b257`.
After the nine-byte REDSHIRT header and XOR decoding, 34,455 consecutive
MPEG-1 Layer III frames account for all 14,400,783 payload bytes. macOS
`afinfo` independently identifies a single 44.1 kHz mono track at 128 kbps,
lasting about 900 seconds, with audio starting at byte zero.

## Standalone contract

[Resources](../../src/resources/resources.h) requires an explicit asset variant,
`WindowsLinux` or `MacOS`. It never infers one from the host OS. All listed
archives are required, including patch archives for `WindowsLinux`. Extra files
are not mounted as archives, so `world.dat` contributes no members.

`load()` clears the old dataset before attempting a replacement. It builds a
new loose index and archive owners privately and activates them only after all
required archives open. Any missing, malformed or unreadable required input
leaves no active dataset. A successful reload replaces both old owners and the
index. No process-global search path is changed.

Lookup checks the indexed loose file before walking the ordered archive owners.
`ResourceArchive::contains()` distinguishes absence from a selected member's
read failure. A corrupt or unsupported selected member, oversized loose file,
or indexed file that disappears reports an error; lookup does not continue to
lower-priority data. Empty loose files are valid overrides.

Resource names retain the native ASCII/slash rules. Host paths are resolved
from the selected directory, whose canonical absolute path survives working
directory changes. Only indexed paths can select loose files. Absolute and
dot-segment queries are not converted into host filesystem accesses. Archive
identifiers remain byte keys; reading them never extracts a path to disk.

The loose index is fixed until reload. Contents of indexed files are read anew;
archives are in-memory snapshots. Returned byte vectors survive reload, failed
load and owner destruction. Loose reads share the 64 MiB resource limit and
complete-read errors with the archive reader's file-I/O mechanism.

## Deliberate filesystem choices

- Loose paths and archive filenames use ASCII case folding on every host, as
  the migration source does. This extends native Linux's direct `fopen` lookup.
- Ambiguous normalized file or directory names fail loading. The source warns
  and ignores a later collision, which depends on filesystem enumeration order.
  Literal backslashes in POSIX filenames can collide with slash-separated paths
  and are checked by the same rule.
- Symbolic links and other non-regular entries below the root are skipped;
  linked directories are not traversed. The selected root itself may resolve
  through a link. A selected loose file must still be regular when read. This
  is a local data-directory policy, not a sandbox against concurrent filesystem
  mutations or a Lua access policy.
- Directory scan failures abort loading. The engine does not silently ignore an
  unreadable subtree or fall through after a selected override fails. Native
  `RsFileExists` can instead treat an unreadable loose path as absent. The
  parent-of-`lib` fallback and temporary extraction paths are intentionally absent.

## Directory discovery

In the pinned Linux x86 program, revision `1792877132011:57ded7a6:3`,
`WorldGenerator::LoadDynamics` `0x081556e0` requests `data/lans/` and the
fragment `.txt` from `ListDirectory` `0x080500d0`. `RsListArchive` `0x0817cea0`
and `BglListFiles` `0x0817e580` filter the shared archive index by prefix and
substring. `RecursiveConvertIndexToDArray` `0x0817ee50` visits the index in
parent, left, right order. The archive index is filled in mount order and
physical ZIP member order. `ListDirectory` then appends matching loose names
from the requested directory and drops later duplicate names. Each subsequent
open checks loose bytes first, even when its name came from an archive.

`Resources::Reader::list(directory, fragment)` uses the mounted file indexes:

- Archive keys below the directory prefix keep the tree traversal order from
  their first insertion. Their full resource key is tested for the fragment.
- Loose-only direct children follow in the mount's directory scan order. Their
  basename is tested for the fragment. They follow the mount's existing case
  folding, regular-file and depth rules.
- List results are owned, normalized resource keys. Open them through that same
  reader to use its normal precedence and selected-member errors. Listing uses
  the mounted key set and reads no member payloads.

`hacker-elite-probe --list --dataset VARIANT ROOT DIRECTORY FRAGMENT` reports
the keys as a JSON array. The [synthetic probe](../../tests/resources_probe.py)
checks reversed ZIP directories, tree versus insertion order, nonmatching tree
pivots, duplicate names, loose overrides and a fragment match inside a name.
The [lifecycle check](../../tests/resources_lifecycle.cpp) verifies discovery
across replacement mounts and archive removal. The mounted GOG Linux dataset
resolves one key, `data/lans/sample.txt`, and the normal read returns its 2,872
bytes. `hacker-elite-probe --lan-definitions --dataset VARIANT ROOT` passes
these members to the [LAN decoder](ordinary-missions.md#mounted-lan-definitions).

## Content ownership and checks

This is C++ resource selection and I/O. No default-pack behavior ID, Lua entry,
qualified game string or saved gameplay state is introduced. Loose-file and
archive precedence do not implement pack discovery, dependencies or explicit
behavior replacement. [CONTENT_PACKS.md](../CONTENT_PACKS.md) retains those
separate contracts.

[Dataset probe tests](../../tests/resources_probe.py) generate independent ZIP
fixtures for precedence, both manifests, required failures, names, loose depth,
corruption without fallback, memory limits and filesystem edge cases. Tests that
need case-distinct names or symlink privileges skip explicitly when unavailable.
[The C++ lifecycle test](../../tests/resources_lifecycle.cpp) checks failed and
successful reloads, discovery boundaries, current file contents, relative-root
lifetime, removed overrides and caller-owned bytes through the public API.

Actual builds, optional retail comparisons and remaining platform limits are
recorded in [historical slice log](../STATUS.md#historical-checks). These checks do not establish native
executable replay, image/font decoding, UI, audio or gameplay parity.

## Retained dataset readers

The mission reset runtime needs password resources after session opening returns.
Its existing CompanyWorldSource captures local mask/failure variables, so retaining
that callback would leave references to destroyed stack values. This is a C++
lifetime requirement; the native resource lookup contract above is unchanged.

Resources::reader now returns a copyable Reader bound to the currently loaded
mount. Shared ownership retains the archive readers, canonical root and fixed
loose index. Resources remains noncopyable and a failed load still clears its
active dataset. Existing readers survive both successful/failed replacement and
Resources destruction, including when their archive files have since disappeared.
The last reader releases the retained mount. An empty reader rejects reads.

Archive bytes are retained in memory, with earlier-archive precedence and no
fallback after a selected error. Loose contents remain on-demand: edits are read,
new paths remain absent until a new mount, and a disappeared indexed file fails.
Retaining a reader does not freeze loose bytes or change resource limits, names,
filesystem choices or pack selection. Reads use the existing synchronous resource
mechanism; this change adds no parallel-read contract.

Runtime C++ callbacks can capture a Reader by value rather than borrowing the
Resources object or a session-opening closure. There is no Lua host, game rule,
pack/runtime identity or save change here. Session binding, credential/security/
authentication publication and saved reset recurrence remain separate work.

Selected local macOS commands:

```sh
cmake --build --preset dev --target resources-lifecycle hacker-elite-probe -j4
ctest --preset dev -R '^(resources-lifecycle|resources-probe)$' --output-on-failure -j2
```

Both checks pass. The lifecycle owner uses Python's existing independent ZIP
fixture builder and checks retained archive precedence, normalized keys,
on-demand loose changes, fixed discovery, empty readers and survival after
reload/failure/owner teardown/archive removal. A copied reader remains usable
after the other copy is cleared. Existing dataset-probe cases retain required
archive/manifests, corruption/no-fallback, loose overrides, path/depth limits and
filesystem errors. A first test fixture attempted the disabled Miniz writer API;
the final fixture uses the existing Python builder without enabling writer code.
Docs/links, Python syntax and the complete diff are checked. No installed UI,
retail executable, audio, live reset/save recurrence, other-OS or CI result is claimed.
