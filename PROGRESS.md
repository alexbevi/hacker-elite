# Migration progress

## Current checkpoint

M0 through M3 are complete locally. The standalone C++20/SDL3 shell opens a
window, handles close/quit events and installs without retail assets. The asset
probe reads single archives or an explicitly selected retail dataset with loose
file priority. M3a adds TIFF decoding; M3b1 adds copied SDL textures and an image
preview in the real window. M3b2 adds alpha overwrite and CPU scaling. M3c adds
CPU font loading, glyph masks and a font probe. M3d1 adds SDL text drawing and
a developer text preview. M3d2 adds theme loading, a startup font set and a static
login preview with supplied text. M4a adds a plain UTF-8 catalog pack and probe.
M4b resolves explicitly enabled catalog packs and translation contributions.
M4c1 adds the typed ICU formatter; M4c2 integrates formatted catalog selections.
M4c3a adds logical grapheme editing/reveal with an independent text probe.
M4c3b1 measures explicit OpenType runs and loads masks by shaped glyph ID.
M4c3b2 resolves unwrapped paragraph bidi/scripts and preserves shaping context.
M4c3b3 adds measured wrapping, line bidi and reshaping with source byte ranges.
M4c3b4 adds explicit fallback fonts with whole-grapheme coverage and selected-face metrics.
M4c3b5 draws shaped lines through SDL and an asset-free Unicode window preview.
M4c3c checks an authored LTR pseudo-locale through formatting/reveal/layout/drawing.
M4d1 adds native-backed login/dialog catalogs and a source/string inventory.
M4d2 connects the catalog to reference English and localized static login rendering.
M5a supplies isolated bounded Lua contexts and an independent probe.
M5b1 adds behavior declarations, retained source bytes and local gameplay digests.
M5b2 resolves providers, fingerprints selections and activates typed instances.
M5c1 supplies recovered caption timing with whole-grapheme reveal.
M5c2 runs the first base/custom Lua flow: initial login help.
M5c3 supplies shared Close/YesNo boxes with localized text and safe responses.
M6a connects shared controls and SDL pointer input to live login feedback.
M6b1 adds committed Unicode field edits, focus and clipped field rendering.
M6b2 adds composition marks/candidate anchors, Name blinking and localized rejection.
M6c1 supplies shared hover tooltips with native caching and localized bar layout.
M6c2a binds selected-provider Exit with staged effects and recoverable failure feedback.
M6c2b adds selected navigation requests with explicit unavailable destinations.
M7a1 adds read-only native profile discovery and an installed filename probe.
M7a2a supplies guarded Name/Code caption animation.
M7a2b binds ordered roster rows and selected Lua fields/messages to explicit profiles.
M7b1 adds checked retirement storage.
M7b2 binds selected retirement confirmation/response, formatting and roster refresh.
M7c1 reads source-owned onboarding records and matching completion through a probe.
M7c2 validates live load requests and reports selected Lua status/stage feedback.
M8a1 gives live login one concrete screen lifetime for the upcoming replacement.
M8a2 binds selected New User entry, initial timed status and Return to fresh login.
M8a3 extends that selected rule through connection diagrams and server movement.
M8a4 adds Lua-owned dialling and acknowledgement with staged keypad presentation.
M8b1 hands acknowledgement to selected public-server About text and OK/Return controls.
M8b2 adds the animated public-server menu and selected About/membership requests.
M8b3 adds immediate membership text, Cancel and retained Continue/Enter dispatch.
M8b4a supplies the shared three-field registration input mechanism.
M8b4b adds the live form, selected validation and read-only draft acceptance.
M8b5a opens the selected gateway map and emits location intents.
M8b5b publishes identity-bearing checkpoints before committing one gateway choice.
M8b6 opens the selected gateway explanation with retained server artwork and checked retry.
M8b7a adds scripted gateway disconnect/departure/arrival through shared loading services.
M8b7b adds live gateway dialling, link restoration and acknowledgement.
M8b7c adds identity-checked companion completion and explicit save retry.
M9a1 adds checked game-calendar values, selected date/month catalogs and an installed probe.
M9a2 adds owned portable RNG and selected starting-date candidates.
M9a3 adds complete supported starting-state candidates with selected rules/text.
M9b1 adds compatible versioned session records and read-only restore inspection.
M9b2 adds generation-checked two-slot publication, recovery and preserved retry state.
M9c1 adds prepared session ownership and save-before-live-publication.
M9c2a adds the selected gateway boot screen and a completion intent.
M9c2b connects frontend session publication and real boot entry with retained retry.
M7c3a resumes compatible selected/connected checkpoints through selected Lua.
M9d adds the owned selected no-event session clock.
M11a1 adds the prepared date/location and speed/pause HUD header component.
M11a2a adds the prepared animated toolbar and selected navigation intents.
M11a2b adds prepared mail/mission notification rows with identity-checked intents.
M11a2c adds the passive CPU title/scale with localizable labels.
M11a3a adds the prepared compact map with selected timing/action intents and
publication-safe map/notification lifetime.
M11a3b adds the prepared initial Links page with selected deletion/display actions
and publication-checked quick-connect intents.
M11a3c/M9c2c compose Desktop, preserve Started/Setup/Links prompts and save boot
completion before handoff, with retained retry and checked logoff.
M7c3b restores completed sessions into selected Login/Links Desktop without writes
or replaying initialization, with retained explicit retry.
M9e1 adds selected real-time autosave, checked in-session writes, paused scheduling
and deferred storage retry with visible failures.
M9e2 adds checked F12/save-and-quit and OS/window close with retained failure/retry,
without changing the v30 gameplay identity.
M8c1 adds checked standalone first-time preference transport and an asset-free
installed probe. M8c2 connects selected startup/transition policy, application paths
and settings-only failure retry after publication. The M8/M9 requirement audit
now accepts the supported source model locally, including fresh-process frontend
restoration; audio and platform gates remain open.
The content-pack contract is now selected and documented in
[docs/CONTENT_PACKS.md](docs/CONTENT_PACKS.md); its catalog/runtime and first
replacement contracts are implemented locally. Onboarding and supported session
records can be persisted; frontend publication, boot entry and selected/connected
login restoration work. The owned clock now runs on Desktop after checked boot
completion. Supported booted login restoration is implemented through M7c3b.
Existing standalone saves now reopen across gameplay fingerprint changes.

M11 now includes selected expanded-map handoff, snapshots, route editing and
disconnection/notice acknowledgement. Live map Connect uses the selected gameplay
dialler and current route to open gateway Links or shared public-server pages.
Quick-link routing and the independent financial local pane are implemented.
The pane supplies account dial and account overview. Hardware/layout, memory,
status and software browsing are implemented locally. Adopted mail now includes
reader, retained editable draft, reply and address/file metadata pickers. Native
file indices/copied attachments, sending, world effects and platform acceptance
remain open.

| Stage | Status |
| --- | --- |
| M0 documentation and source baseline | Complete |
| M1 application shell | Complete locally; cross-platform CI configured |
| M2 resource loading | Complete locally; platform execution remains pending |
| M3 images, theme and fonts | Complete locally for static preview; original rasterizer/platform limits recorded |
| M4 pack-owned catalogs and Unicode text | Complete locally for catalog/Unicode contracts and static login; full language/input/timing and other platform execution remain unverified |
| M5 scripted flow and custom replacement | Complete locally for the first base/custom help flow and message-box mechanism; full input/actions and other platform execution remain unverified |
| M6 interactive login | Complete locally for controls, editing, animation and selected action requests; profile/retirement and destination flows remain M7/M8 |
| M7 roster and profiles | Complete locally for discovery, roster/selection, checked retirement, records, feedback and selected/connected/booted restoration; native saves reject unchanged and other platform execution remains unverified |
| M8 onboarding | Complete locally for the supported source flows, first-time policy and fresh-process checkpoint/session restoration; audio integration and other-platform acceptance remain M10/M14 |
| M9 session, saves and boot | Complete locally for the supported SessionState model and engine-created save alternative, including format, agent, schema and reference checks, publication/retry, restart, clock, boot and save consumers. Native/legacy conversion, persistent Lua state and full event simulation remain unsupported; audio/platform gates remain separate |
| M10 effects and music | M10a/b decoding, M10c SDL dummy-device ownership and M10d1 selected menu music policy/execution complete locally; M10d2 frontend music and M10d3 shared-control click configuration/playback complete locally; M10d4a initial connection and M10d4b gateway/boot cues complete locally; M10d5 saved audio settings complete locally; M10d6 notification arrival effects complete locally; remaining audible/native and platform acceptance remain pending |
| M11 desktop navigation | In progress: prepared HUD header, toolbar, notifications, CPU, compact map and initial Links complete locally; composition, Started/Setup/Links and checked logoff complete through M11a3c; M11b1a/b prepared map components, M11b1c Desktop expansion/return and M11b2a/b selected snapshots and route edit/reset/load complete locally; M11b3a disconnection/notice/acknowledgement, M11b3b1 selected gameplay dialler and M11b3b2 live map connection/public pages and M11b3c quick-link connection and M11b3d1 financial local pane complete locally; M11b3d2 account dial/bank menu complete locally; M11b3d3 account overview and M11b4a/b live Links filtering/controls complete locally; full native navigation, mission/world execution and platform acceptance remain separate |
| M12 inspection panes | Complete locally for supported read-only financial/account, hardware/layout, memory, status and software browsing. T8/T9 add selected task execution and bank placement; loan/transfer and hardware purchase remain unsupported; native/platform acceptance remains separate |
| M13 pending mail work | Complete locally for adopted reader/draft/reply/address/file metadata flows. T7a2 supplies sparse file order and owned persisted draft copies; sending, transfer and native runtime comparison remain unsupported or unverified |
| M14 acceptance and retirement | M14a inventory, M10d6 notification cues and M14b1..4 Linux/GCC, retail login, onboarding/restore and Desktop navigation checks complete locally. Localized/Cocoa full-flow, hosted CI, Windows/MSVC and physical/audible acceptance remain open; PLAN/PROGRESS stay in use |
| Lua/gameplay ownership correction | L0, L1a through L1d19 and L2a/L2b complete locally. All thirteen providers are game rules/data. L3 recurring custom-gameplay/save/reload proof and L4 updated acceptance remain open |

Default startup also opens the game without arguments, using `./game-data` and
the executable's runtime files. Missing data shows a native OK error dialog
before exiting. T5a automated chapter-one acceptance is complete locally; T5b
walkthrough/listening remains open. T6a2/T6a3 add authentication/grant publication
and the C++ Internal Services UserID/menu route. T6b adds the test-machine
welcome, UserID and native account/menu. T7a2/T7a3 supply owned gateway/remote banks and one-time older-world file
upgrades. T7b1 recovers the complete catalogue, purchase order and saved bank log.
T7b2 implements selected Lua purchases and atomic file/HUD, debit and log state.
T7b3 adds the authenticated C++ market and selected catalogue labels. T8a1 recovers
Password Breaker and adds binary32 storage. T8a2 adds the selected work rule and
shared credential query. T8a3a supplies remembered-code storage and version-5
records. T8a3b connects task/discovery publication; T8a4 adds the C++ tool and
target route. T8b2a/b add selected security candidates, session authority and
body-6 caught counters. T8b2c connects live dispatch and prepared C++ disconnect
publication. T8b3 adds the purchased C++ tracker observer. T8b4 verifies installed
direct/prescribed-route tracing and caught/save effects. T9a1 supplies native
file/free-row projection. T9a2a adds selected read-only firewall permission;
T9a2b now supplies the authorized page and checked target dispatch.
T9b1 supplies the selected File Copier phase/work rule and native recovery.
T9b2a supplies completed-target ownership in the shared C++ registry.
T9b2b connects installed File Copier task/window and remote source binding.
T9c1 adds checked bank placement and native Memory targets; T10 mail effects and
T11 committed-file tutorial observation follow.
The reported missing CPU row remains with T5b. Final-frame software/Metal checks
show the Tutorial row with both retail resource layouts and installed content;
the supplied failure is not reproduced. Physical/listening acceptance stays open.

## M0, 2026-11-01

Created the independent Git repository and copied the native/ScummVM reference
as `UPLINK-ARCHITECTURE.md`. Added the standalone architecture, adapted agent
guidance, local Ghidra/slice skills, migration plan and reusable kickoff prompt.
The source checkout remains unchanged.

Reference import commit: `56c1c01`.
Architecture/workflow commit: `5323a88`.
This progress record and the plan are committed together in the M0 planning
slice. Use `git log --oneline` for that commit's identity.

Verification performed:

- Matched 153 source/guidance file hashes and the source Git status against
  `docs/source-manifest.json`. Excluded ignored build artifacts. Source HEAD is
  `156591e135ce2a5c840f91b4398f46c16b8bbb80`; the 20 pending paths are recorded.
- Compared the imported architecture body with the original, allowing only the
  provenance preface and rebasing of 142 source links. Verified those targets
  exist and the copied GPL text matches the source `COPYING` byte for byte.
- Checked local Markdown targets, in-document anchors, new heading uniqueness,
  Markdown table widths, JSON parsing and staged whitespace. The sibling-source
  and optional sibling-Ghidra links are local workspace references.
- Ran the skill creator's `quick_validate.py` on both local skills through
  `uv run --no-project --with pyyaml python`; both passed. The system Python
  lacked PyYAML, so validation used an isolated dependency environment.

No source build/tests, live Ghidra identity check, native execution or gameplay
comparison was performed. Historical test counts in the imported architecture
are not fresh results. Pending mail work has incomplete source documentation
and needs new validation when adopted.

## Content-pack design, 2026-11-02

Defined a common default/custom pack contract, namespaced behavior/text IDs,
explicit replacements/conflict handling, host API boundaries, pack-owned locale
fallback and saved gameplay compatibility independent of translations. Added
`docs/CONTENT_PACKS.md` as the maintained authoring/implementation guide.

Updated AGENTS and both repository skills to map Ghidra evidence into default
pack policy, C++ mechanisms, qualified strings, host operations and saved state.
M4/M5 now include pack-owned catalogs and a custom help-flow replacement; M9
records gameplay providers/fingerprints. Mission APIs grow when mechanics exist.
M1 remains next; no runtime stage was marked complete.

Checks for this documentation slice cover local links/anchors, new heading
uniqueness, Markdown tables, skill validation, preserved reference-import
integrity and the staged diff. No runtime tests or Ghidra sessions were run, and
no executable behavior or pack compatibility has been established.

## Working-guide cleanup, 2026-11-02

Removed external scoring instructions and historical reports from the working
guides, kickoff prompt and imported reference. Preserved native contracts,
runtime evidence locations and the original import fingerprint; updated the
working-copy fingerprint and provenance. Documentation/skill checks and staged
diff review remain the validation for this slice. M1 is still next.

## M1 application shell, 2026-11-02

Added the standalone C++20 entry point, SDL window/renderer ownership, blocking
event loop, close/quit handling and startup/presentation error reporting.
The smoke mode presents a frame and queues a window-close request through the
same event loop. No retail resources, ScummVM code, game rules or pack loading
are involved.

CMake FetchContent pins SDL 3.4.18 by release URL and SHA-256. SDL's official
release/CMake/entry-point guidance was checked before integration. Static SDL
linkage and install rules produce an independent macOS bundle or a `bin/`
executable with project/SDL notices. Shared dev/release/asan presets and a
Visual Studio multi-config preset define the build paths. Compiler floors and
setup are documented in the README and enforced during configuration.

Local checks ran on macOS 26.7.1, x86-64, AppleClang 21.0.0, macOS SDK 26.5 and
Ninja 1.13.2. The initial Debug build used CMake 4.4.4. Subsequent checks used
CMake/CTest 3.28.4 through `uv run --no-project --with cmake==3.28.4`:

- `cmake --preset dev`, `cmake --build --preset dev --parallel 8` and
  `ctest --preset dev` passed. The application compile command uses `-std=c++20`.
- The corresponding configure/build/test commands for `release` and `asan`
  passed. Each configuration runs the one headless window-lifecycle test with
  dummy video/software rendering and a ten-second timeout. Sanitizers instrument
  the application, not downloaded SDL sources.
- A populated Debug directory reconfigured with
  `cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON`; the wrapper also used
  `uv run --offline`. No dependency update/download was needed.
- `cmake --install build/dev` passed. A copied installed bundle ran
  `--smoke-test` with native Cocoa from an unrelated temporary working directory.
  Project/SDL notices matched their source files. `plutil -lint` accepted the
  bundle metadata; `otool -L` found only system libraries/frameworks, and Mach-O
  metadata records deployment target 13.0.
- A native process without smoke mode created an on-screen Cocoa window. An
  AppKit probe addressed only that process and requested OS quit; it exited 0.
  Smoke runs separately exercised the queued window-close path. An invalid
  `SDL_VIDEO_DRIVER` produced the expected initialization error and exit 1.
- `go run github.com/rhysd/actionlint/cmd/actionlint@v1.7.7
  .github/workflows/build.yml` passed. Preset JSON, documentation links and the
  staged diff were checked.

Linux/GCC 12, Windows/MSVC and macOS 15/AppleClang CI jobs are configured to
build, test, install and run from outside the checkout. They have not executed.
Windows, Linux, arm64 macOS, minimum compiler versions and macOS 13 runtime
behavior remain unverified. These checks establish the shell lifecycle and local
installation, not visual, audio or gameplay parity. No Ghidra session was needed.

The ScummVM checkout received unrelated mission edits during this run. Its HEAD
remained unchanged, but its pending files differ from the initial read-only
snapshot. This slice made no writes or Git mutations there and did not import
that work. Recheck source drift before M2; keep the original manifest intact.

Next is the first M2 resource slice: select the ZIP dependency and build a small
asset probe around verified REDSHIRT/archive lookup contracts. Keep UI and pack
loading out of that slice unless a demonstrated dependency requires them.

## M2a archive reader and probe, 2026-11-02

Added the SDL-independent `ResourceArchive` and `hacker-elite-probe`. A read
returns owned bytes and the probe reports their size/computed CRC-32. Plain ZIP
and nine-byte REDSHIRT wrappers work with stored/deflated members. Lookup uses
ASCII/slash normalization and selects the earliest physical duplicate. Missing,
corrupt, encrypted and oversized input reports an error. No files are extracted
and neither the shell nor the pack loader consumes this API yet.

Selected miniz 3.1.2 from its official release, using the hash-pinned amalgamated
C library and MIT notice. Read-only Ghidra checks verified the exact Linux
program identity, wrapper, normalization, physical entry scan and duplicate
insertion/lookup. The duplicate-tree description in the imported architecture
was corrected. [Archive-reader evidence](docs/evidence/archive-reader.md)
records anchors, ownership, C++/pack boundaries and deliberate differences:
central-directory validation, CRC checks, deflate support and memory limits.

Local checks used the M1 host: macOS 26.7.1 x86-64, AppleClang 21.0.0, SDK 26.5,
Ninja 1.13.2, with CMake/CTest 3.28.4 through
`uv run --no-project --with cmake==3.28.4`:

- Configure/build/test passed for `dev`, `release` and `asan`. Each CTest run
  passed 2/2: the existing shell lifecycle and nine archive scenarios generated
  with Python's independent ZIP implementation. Scenarios include reversed
  central-directory duplicates, long/UTF-8 names, CRC failure without fallback,
  malformed input, unsupported features and the declared expansion limit.
  ASan/UBSan instrument the reader, probe and miniz as well as the shell.
- CMake initially selected a Python interpreter from a temporary tool environment;
  the test could not start once that environment disappeared. Reconfiguration
  with persistent `/usr/local/bin/python3` resolved it. The README documents
  `Python3_EXECUTABLE`; no machine-specific path is embedded in the project.
- `cmake --install build/dev` passed. A copied install under an unrelated path
  containing spaces and non-ASCII text passed all nine probe tests and the
  native Cocoa shell smoke run. The miniz notice matched its source; `otool -L`
  showed only system C++/system libraries for the probe.
- Optional read-only retail probes matched independent Python byte counts and
  CRCs for 28 selected members across nine Linux and six macOS archives. Queries
  used uppercase/backslashes. Before/after archive SHA-256 values matched.
  All sampled retail members were stored; deflate coverage is synthetic.
- `actionlint` 1.7.7 accepted the updated workflow. Local Markdown targets/anchors,
  tables, JSON, the working architecture fingerprint and staged whitespace/diff
  were checked before commit.

Linux/Windows/macOS CI now checks the archive suite in the build and installed
probe, but these jobs have not run. Windows wide-argument handling, Linux/GCC,
arm64 macOS and minimum toolchains remain unverified. Resource byte reads do not
prove decoded pixels, font metrics, mount precedence, UI or gameplay parity.
The manager's basename-based doctor check did not recognize the full Ghidra
program path; MCP metadata and the executable hash verified the exact program
instead. No Ghidra annotations or program state were changed.

The source checkout's HEAD remained `d3ccef7b4ad859786083f2fdb557f8ee1bc3660e`.
Its pending work changed independently during this run; ten baseline files have
new hashes. The resource sources still match the starting snapshot. This slice
made no writes or Git mutations there and imported none of the concurrent work.
The original source inventory/fingerprint remains preserved.

Next: **M2b**, ordered dataset manifests and loose-file precedence, with focused
synthetic conflict/failure tests and renewed native/source checks. Keep UI and
pack loading outside that slice. M2 is not yet complete.

## M2b dataset mounts, 2026-11-02

Added the `Resources` owner and the probe's `--dataset windows-linux|macos`
mode. The explicit asset variant selects nine or six required archives,
independent of the host OS. Indexed loose files precede every archive; earlier
archives win duplicate names. Missing/corrupt required archives leave no active
dataset, and a selected resource's read error does not fall through. Returned
byte vectors survive reload, failure and owner destruction.

[Mount evidence](docs/evidence/resource-mounts.md) records live native Linux
identity, load order, global duplicate lookup and loose-first paths. The source
resource files still match the original manifest. Its macOS manifest and
depth-four index are migration contracts, not native macOS claims. Standalone
choices reject normalized file/directory collisions, skip links below the root
and report scan/read failures. Names retain ASCII/slash rules; canonical host
paths and a fixed loose index prevent working-directory-dependent lookup.

Local checks used macOS 26.7.1 x86-64, AppleClang 21.0.0, SDK 26.5, Ninja 1.13.2
and CMake/CTest 3.28.4 through `uv run --no-project --with cmake==3.28.4`:

- Configure/build/test passed for `dev`, `release` and `asan`. Configure used
  `-DFETCHCONTENT_FULLY_DISCONNECTED=ON` and persistent
  `-DPython3_EXECUTABLE=/usr/local/bin/python3`. No new dependency was selected.
  Build logs contained no compiler warnings or errors.
- Each CTest run passed 4/4: shell lifecycle, nine single-archive scenarios,
  ten dataset scenarios and the C++ mount-lifecycle check. One dataset scenario
  skipped because this filesystem cannot store case-distinct directories.
  A separate POSIX literal-backslash test exercised a normalized file collision.
  Windows will skip that POSIX-only case; symlink tests skip without privileges.
- The C++ check exercised default unloaded state, a relative root after changing
  working directory, current loose contents, added-file discovery on reload,
  successful variant replacement, failed reload/reset, deleted overrides and
  retained bytes after owner destruction. It uses isolated generated files and
  no external test framework. Sanitizers cover this target and resource code.
- `cmake --install build/dev` passed. A copied install in an unrelated temporary
  path with spaces/non-ASCII text passed both Python probe suites and the native
  Cocoa shell smoke mode. The relocated probe links only system C++/system
  libraries, as checked with `otool -L`.
- Optional read-only dataset probes matched independent ordered Python ZIP/loose
  lookup for 28 selected retail members: 16 Windows/Linux and 12 macOS queries,
  both executed on this Mac. Uppercase/backslash queries matched byte counts and
  CRCs. Before/after hashes of all 15 archives matched. Synthetic conflicts,
  rather than these retail samples alone, prove precedence.
- `actionlint` 1.7.7 passed the workflow, which now also exercises the installed
  dataset mode. Local documentation targets/anchors, tables, JSON, the updated
  architecture fingerprint and preserved source inventory were checked. The
  complete staged diff and whitespace were reviewed before commit.

Linux/GCC, Windows/MSVC, arm64 macOS and minimum toolchains remain unexecuted;
CI is configured only. Case-distinct directory rejection still needs a suitable
filesystem. No native executable replay, decoded pixels, font metrics, UI,
audio, scripting or gameplay parity is established. The SDL shell and pack
resolver remain separate from this resource API.

The source HEAD remained `d3ccef7b4ad859786083f2fdb557f8ee1bc3660e`; its pending
work changed independently during the run. Resource source hashes stayed the
same. This slice made no writes or Git mutations in the ScummVM checkout and
did not adopt its concurrent edits. The original source inventory is preserved.

M2 is complete locally. Next is **M3a: TIFF decoding and an image probe**.
Recheck native/source image contracts, select the decoder, and verify synthetic
pixels plus optional retail references before wiring images into the window.
Keep fonts, game flows and pack loading for their own slices.

## M3a TIFF decoder and image probe, 2026-11-02

Added owned top-left RGBA8 images, bounded libtiff memory input and `--image`
probe mode for archives/datasets. Associated samples remain premultiplied.
Selected/pinned libtiff 4.7.2 after checking its official release/CMake/API docs
and the native `Image::LoadTIF` RGBA-reader path. The static build enables only
raw/LZW/PackBits and has no external codec dependencies. Toolchain floors are
unchanged. [TIFF evidence](docs/evidence/tiff-images.md) records the native/source
mapping, accepted layouts, allocation limits and error policy.

The first corpus check found eleven formats rejected by the source subset:
palette loading/Ambrosia images and the one-bit world-map mask. Both belong to
the native library's conversion contract. Added explicit support and synthetic
checks; the complete checked corpus now matches. No game rules, text catalogs,
Lua, native layouts or ScummVM services were copied into the decoder.

Local validation used macOS 26.7.1 x86-64, AppleClang 21.0.0, SDK 26.5, Ninja
1.13.2 and CMake/CTest 3.28.4 through
`uv run --no-project --with cmake==3.28.4`:

- Configure/build/test passed for `dev`, `release` and `asan`, 5/5 CTest checks
  each. Nine image groups cover byte orders, gray/RGB/RGBA, palette/bilevel,
  raw/PackBits/LZW, prediction, partial strips, malformed/unsupported input,
  limits and dataset overrides. Existing archive/mount/lifecycle tests passed.
  The case-distinct-directory scenario still skips on this filesystem.
- ASan/UBSan instrument the decoder and libtiff as well as the existing project
  targets/miniz. Build logs contained no compiler warnings/errors. A populated
  Debug tree reconfigured with `FETCHCONTENT_FULLY_DISCONNECTED=ON`.
- Installation initially failed because the rule used `COPYRIGHT` rather than
  this release's `LICENSE.md`. The corrected rule installs `libtiff-LICENSE.md`;
  install and copied-prefix checks passed. All three Python probe suites ran
  against the relocated executable in a path containing spaces/non-ASCII text.
  The native Cocoa shell smoke mode passed; `otool -L` showed system libraries
  only. The installed libtiff notice matched the pinned source byte for byte.
- The optional `tools/check_images.py` matched dimensions/RGBA byte counts/CRCs
  for all 556 TIFFs in the checked image archives: 280 Linux and 276 macOS,
  both checked on this Mac. Seven archive-file hashes stayed unchanged.
  References were tifffile 2026.10.15, imagecodecs 2026.10.10 and NumPy 2.5.4
  under Python 3.13. The README gives the pinned command; these packages are
  not build/runtime requirements.
- `actionlint` 1.7.7 passed. The workflow now checks installed image probing.
  Documentation links/anchors, tables, JSON, source-inventory preservation,
  architecture fingerprint and staged whitespace/diff were checked.

Native identity was reverified through MCP; no Ghidra annotations or state were
changed. The source checkout advanced independently from `d3ccef7` to `46fdbe8`
while its baseline file bytes, including TIFF/image sources, stayed unchanged.
This slice made no writes or Git mutations there and adopted none of its UI
work. The original manifest inventory remains intact.

Linux/Windows CI, arm64 macOS and minimum toolchains remain unexecuted. Current
checks prove CPU pixel conversion, not native OpenGL, blending, clipping,
scaling, font metrics, window rendering or gameplay parity. M3 remains in
progress. Next: **M3b image presentation**, then font metrics and theme/login
preview in separate commits.

## M3b1 image textures and preview, 2026-11-02

Added an SDL image-texture owner, opaque/source-alpha RGB draws, caller clipping
and `--preview` mode in the real application. Texture upload copies pixel data;
the CPU image is then released. Renderer/window lifetime stays explicit, with
textures destroyed first. The new UI target composes resources and SDL without
adding SDL to the resource library or console probe. The application now ships
miniz/libtiff notices inside its standalone macOS bundle.

[Presentation evidence](docs/evidence/image-presentation.md) records native
Draw/DrawBlend anchors and the source surface contracts. Native source-alpha
RGB factors are retained for associated samples. SDL destination-alpha state
and partial clipping of invalid OpenGL raster positions are explicit differences.
Preview uses a letterboxed 1024x768 logical canvas; this is not the login layout
or native CPU scaling implementation. Alpha overwrites and scaling are M3b2.

Local checks used the existing macOS x86-64/AppleClang 21 host and minimum
CMake/CTest 3.28.4 wrapper:

- Dev, Release and ASan/UBSan builds/tests passed, 7/7 CTest checks each, without
  compiler warnings/errors. Existing tests still pass; the case-distinct-directory
  fixture remains skipped on this filesystem. The new software-renderer test
  reads pixels and checks top-left order, alpha-zero opaque drawing, source-alpha
  blending, mixed modes, clip/negative bounds, invalid payload rejection and
  drawing after CPU data was overwritten and released.
- `build/dev/image-rendering --native` passed the same pixel checks through
  **Metal**. Blended RGB permits one byte of rounding difference. These results
  distinguish software contracts from a native renderer actually exercised.
- `tests/preview.py` creates its own dataset/TIFF, presents a real first frame,
  queues close through the normal loop, and checks malformed-image failure.
  It passed in every build configuration with dummy video/software rendering.
- Native Cocoa previews of `graphics/loading/bluedive.tif` loaded both Linux
  and macOS retail datasets. A process-specific AppKit probe observed each
  on-screen window and requested quit; both exited 0. Actual outer bounds were
  922x721 on this display. The old M1 probe's physical-size assumption failed;
  recording positive actual bounds avoids confusing physical window size with
  the fixed logical preview canvas.
- `cmake --install build/dev` passed. A copied standalone `.app`, outside the
  checkout in a path with spaces/non-ASCII text, passed the synthetic preview
  lifecycle and native Cocoa shell smoke mode. miniz/libtiff notices matched
  their sources. `otool -L` showed only system libraries/frameworks.
- `actionlint` 1.7.7 passed the extended installed-preview workflow. Documentation
  links/anchors, tables, JSON, preserved source inventory, architecture hash and
  the complete staged diff/whitespace were checked before commit.

The ScummVM checkout remained at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`,
with unchanged status and baseline file hashes during this slice. No files or
Git state were changed there. Ghidra inspection was read-only.

Linux/Windows CI, arm64 macOS and minimum toolchains remain unexecuted. No
full native OpenGL, destination-alpha, CPU resampling, font/layout, gameplay or
pack parity is established. M3b is still in progress. Next: **M3b2 alpha updates
and CPU scaling**, followed by fonts and theme/login preview.

## M3b2 alpha and CPU scaling, 2026-11-02

Added `Image::setAlpha(float)` and owned-result `Image::scaled()`. Preparation
validates dimensions/payloads, preserves the source on failure and runs before
copied texture upload. The probe/preview accept `--scale` and `--alpha`; preview
`--blend` makes source-alpha presentation explicit. No gameplay, catalogs,
pack loading or Lua were added.

Read-only Ghidra checks reverified native SetAlpha/Scale and saved program state.
The shipped Linux GLU filter differs from the source's ManagedSurface bilinear
path. The standalone RGBA adapter uses the public SGI/Mesa GLU algorithm with
explicit numeric intermediates, bounds and an installed SGI-B-2.0 notice. It
needs no GLU/OpenGL runtime. [Transform evidence](docs/evidence/image-transforms.md)
records exact inputs, algorithm provenance, native anchors and deliberate guards.

Verification on Intel macOS 26.7.1, AppleClang 21, SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15.0:

- Dev, Release and ASan/UBSan builds passed all eight CTest entries through
  `cmake --build --preset PRESET` and `ctest --preset PRESET`. Transform tests
  cover native-recorded pixels, periodic borders, area reduction, float
  boundaries, ownership and rejection without mutation. The TIFF probe now
  has ten groups including option order/errors; preview covers preparation too.
  No compiler or sanitizer diagnostics remained.
- `tools/check_image_transforms.py build/dev/hacker-elite-probe LINUX_DIRECTORY
  --samples 5000`, through Python 3.13, Unicorn 2.1.4 and pyelftools 0.33,
  matched all 5,008 synthetic scales and 260 alpha inputs against the identified
  Linux functions. Exact CRCs matched; native input hashes were unchanged.
  Expanded checks exposed rounding differences during implementation; regression
  fixtures and explicit wide ratio/product/weight/area operations resolve them.
  The Release probe also matched the default 258 scales and 260 alpha inputs.
- `build/dev/image-rendering --native` passed with **Metal**, including prepared
  source-alpha RGB readback after CPU pixels were freed. Software checks run
  through CTest; these do not establish destination-alpha or original GL state.
- Installed to a prefix containing Unicode/spaces, copied the `.app` away from
  it, and ran installed TIFF/preview fixtures and shell lifecycle from an unrelated
  working directory. The installed prefix and copied bundle contain the exact
  SGI notice. `otool -L` showed only system libraries/frameworks.
- Copied installed previews loaded each retail variant's logo, scaled to 425x60
  and overwrote alpha with 0.85 before blended upload. A PID-specific AppKit check
  observed each Cocoa window and requested OS quit; both exited 0. Retail files
  were read only. These runs check lifecycle, not native frame equality.

Documentation targets/anchors (305), JSON, source provenance, notices and the
complete staged diff/whitespace were checked before commit.

The ScummVM checkout stayed at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`,
with unchanged Git status and all 151 baseline source/test hashes. The original
source inventory is preserved; its architecture working hash tracks this mapping.

Linux/Windows CI, arm64 macOS, minimum toolchains, other native GLU variants and
large-image numeric extremes remain unexecuted. The generated oracle dimensions
are 1–19 pixels per axis; no claim covers every ratio or native graphics context.
M3b is complete locally. M3 still needs **M3c font loading/metrics**, followed by
M3d theme/login composition. Next: pin FreeType and recover font metric/baseline
contracts before implementing the font probe.

## M3c font loading and metrics, 2026-11-02

Added the SDL-independent `Font` owner and installed `hacker-elite-font-probe`.
It reads an explicit font or dataset, reports glyph masks/CRCs, outline bounds,
kerning and baseline-relative positions. The font owns its input/library/face
and copies cached masks before FreeType reuses its slot. Scalar lookup supports
Unicode; the explicitly named legacy layout retains the recovered unsigned-byte
and NUL contract. It is not the future catalog layout path.

Pinned FreeType 2.15.0 from the official source with SHA-256 and disabled optional
host dependencies, including Apple HVF. Selected FTL and installed its notices
plus the release's embedded third-party notices. Native Ghidra checks reverified
font sizes, load/render flags, outline bounds, unfitted kerning and width rounding.
Disassembly resolved a misleading zero-kerning decompilation. [Font evidence](docs/evidence/fonts.md)
records anchors, ownership, limits and the default-pack boundary. No source
implementation file, retail font, game rule or text catalog was imported.

Verification on Intel macOS 26.7.1, AppleClang 21, SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15.0, with default FreeType properties:

- Dev, Release and ASan/UBSan builds passed all nine CTest entries. Focused
  `ctest --preset PRESET -R font-contract` checks also passed after the final
  font changes. Four Python groups use an original generated TrueType font;
  the C++ check covers owned bytes/masks, slot/cache lifetime, scalar aliases,
  missing glyphs, outline versus advance width, fractional kerning, baseline,
  byte/NUL semantics and invalid inputs. No compiler/sanitizer diagnostics remained.
- Optional `tools/check_font_layout.py` matched 330 original FTGL BBox layouts
  per font for the synthetic fixture and each retail variant (990 total), using
  Python 3.13, Unicorn 2.1.4 and pyelftools 0.33. It runs original layout arithmetic
  with probe-supplied glyph/kerning metrics. This does not compare native FreeType
  loading/hinting/rasterization. Executable/font hashes stayed unchanged.
- Retail Dungeon inputs matched the recorded hashes: Windows/Linux 67,904 bytes,
  `d7e85a2fd061f44f1df8fa909d1a6c44ec0dde242ad5447d926c78206ba64228`;
  macOS 59,544 bytes, `db57a78f35390010241f6148d70e3014b0836ee5a4a976e1354863dbe5380d6a`.
  Source font archives were hash-checked after read-only extraction to temporary
  validation storage. Installed probes loaded both datasets at 7/8/12 points.
- Installed into a prefix with Unicode/spaces and ran four synthetic probe
  groups from an unrelated directory. Installed FreeType notices matched their
  sources; `otool -L` showed only libc++/libSystem. The GUI remains asset-independent
  and has not acquired a FreeType dependency yet.
- A fresh configure with missing FreeType and a deliberately offline cache
  failed with the pinned-source diagnostic, preventing system-library fallback.
  `actionlint` 1.7.7 passed the installed-font workflow; its three OS jobs remain
  configured rather than executed. Python formatting/lint, doc targets, source
  provenance and the full staged diff/whitespace were checked before commit.

The ScummVM checkout stayed at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`
with unchanged status and 149 C++ source/test hashes during this slice. Ghidra
inspection was read-only. The original source inventory remains intact.

M3c is complete locally. Linux/Windows, arm64 macOS and minimum toolchains remain
unexecuted. UI drawing/clipping, text wrapping, font-set reload, shaping/fallback,
full original rasterization and localized layouts remain separate work. Next is
**M3d**, starting with text drawing and baseline/clipping checks, then theme/login
preview at 1024x768. M3 remains in progress until those contracts pass.

## M3d1 SDL text drawing, 2026-11-02

Added TextRenderer with copied glyph textures, RGB tinting and native baseline
placement. Binary coverage preserves full ink RGB and leaves holes untouched.
Wide-coordinate culling and SDL clipping handle partial glyphs, moved viewports
and large offscreen baselines. Drawing preserves caller clip/draw state. The
application's `--text-preview` consumes developer-supplied legacy bytes at a
(20,40) baseline on the 1024x768 logical canvas. It adds no game-string table,
rule, pack provider or scripting API.

Read-only Ghidra checks reverified font rendering and projection. FTGL disables
blending for bitmap text; the SDL mask path therefore has no opacity parameter.
[Text evidence](docs/evidence/text-rendering.md) records native anchors, source-
style clipping differences, ownership and remaining rasterization limits.
FreeType notices now ship inside the standalone macOS application bundle.

Verification on Intel macOS 26.7.1, AppleClang 21, SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15.0:

- Dev, Release and ASan/UBSan builds passed all ten CTest entries. SDL readback
  matched exact synthetic RGB for bearings, descenders, kerning, asymmetric
  holes/bit order, cached color changes, NUL termination, clipping, empty clips,
  moved viewports, extreme baselines, draw-state preservation and 2x scaling.
  The final 1024x768 canvas case passed focused text checks too. No compiler or
  sanitizer diagnostics remained.
- `python3 tests/text_rendering.py build/dev/text-rendering --native` passed
  through **Metal**; `build/dev/image-rendering --native` passed the extended
  image-tint/default-reset checks. The 1024x768 canvas check uses software and
  verifies the preview text region; it is separate from the window renderer.
- Two application preview groups passed with generated data: image preparation
  and text upload/present/close, including invalid input/corrupt-font rejection.
  Installed previews and four font-probe groups passed from an unrelated working
  directory after copying the `.app` to a Unicode/spaces path.
- Copied installed text previews loaded each retail font variant and showed an
  owned Cocoa window; a PID-specific OS quit request exited 0 for each. Window
  capture failed with `could not create image from window`, so there is no
  screenshot/visual-comparison claim. SDL readback supplies pixel evidence.
- Installed and copied-bundle FreeType notices matched their sources. `otool -L`
  showed only system libraries/frameworks. Python formatting/lint, documentation
  links, source/architecture hashes and the complete staged diff/whitespace were
  checked before commit. Existing CI runs the new CTest and installed preview
  cases; Linux/Windows jobs remain configured rather than executed.

The ScummVM checkout remained at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`,
with unchanged Git status and 149 C++ source/test hashes. The original source
inventory is preserved; no files or Git state were changed there.

M3d and M3 remain in progress. Next: **M3d2 theme and login composition**, including
font-set startup ownership and the 1024x768 login background/text preview.
Original font rasterization/OpenGL parity, Unicode catalog layout, gameplay and
unexecuted platforms remain outside this checkpoint's evidence.

## M3d2 theme and static login preview, 2026-11-02

Added transactional theme loading, the immutable 7/8/12-point font set and static
login composition at 1024x768. `--login-preview` loads the theme/fonts and seven
normal images, then draws supplied captions, empty fields and fully revealed
help. It has no profile access, input actions, transitions, animation or audio.
The temporary nine-line developer text file has no English fallback in C++;
M4 must replace it with pack-owned catalog lookup and locale layout.

Read-only Ghidra checks reverified native metadata/color merge and missing-black
lookup, font initialization, logo/sidebar/panel/field/help/title/version geometry
and drawing. Relevant source files still match the initial inventory at current
HEAD `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`. [Login evidence](docs/evidence/login-preview.md)
records anchors, ownership, deliberate parser/preview differences and the
English raster text retained in retail panel/proceed artwork.

Checks on Intel macOS 26.7.1, AppleClang 21, SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15.0:

- Dev, Release and ASan/UBSan builds passed all twelve CTest entries. The theme
  test checks merge/rollback, headers/line endings, case, finite values, number
  locale, clamping and rounding. No compiler or sanitizer diagnostics remained.
- `python3 tests/login_rendering.py build/dev/login-rendering --native` passed
  exact full-frame 1024x768 RGB through **Metal**, using a target texture before
  window presentation. The default test uses software. Both cover anchors,
  image clips, title/small fonts, field borders, help clipping and ownership
  after resource/CPU image teardown. These are synthetic geometry checks.
- Three application preview groups passed, including login upload/present/close
  and malformed text/theme/font/image rejection. They also passed using the
  installed app copied to a Unicode/spaces path, outside the checkout. Four
  installed font-probe groups passed; bundle notices matched their sources and
  `otool -L` showed only system libraries/frameworks.
- Copied installed previews loaded both retail datasets, opened PID-owned Cocoa
  windows and exited 0 after PID-specific OS quit requests. Separate 1024x768
  software captures with the recovered Linux-reference captions were visually
  inspected for both datasets. They do not establish original-frame parity or
  macOS executable behavior. Captures and retail inputs remain outside Git.
- Python formatting/lint, documentation links, source/architecture hashes and
  the full staged diff/whitespace were checked before commit. CI automatically
  includes the new tests and installed preview group; its Linux/Windows jobs
  remain configured rather than executed.

The source checkout's HEAD/status and all 149 C++ source/test hashes remained
unchanged. No files or Git state were changed there.

M3 is complete locally for its static rendering acceptance boundary. Original
font/OpenGL frame parity, Unicode layout and unexecuted platforms remain limits
for later stages/M14. Next: **M4**, beginning with manifest/catalog validation and
a catalog probe, then replacing preview text with the base pack's strings and
checking Unicode/pseudo-locale layout before M5's Lua flow.

## M4a pack-owned plain catalogs, 2026-11-02

Added a catalog-only manifest subset, owned UTF-8 text snapshots, exact/requested
locale then owner-default fallback, qualified IDs and an installed catalog probe.
All declared catalogs validate before publication. Missing/wrong-owner keys and
unsupported fields/features/formats fail; empty translations remain distinct from
missing keys. The reader checks declared paths/case/containment, rejects duplicate
JSON keys and invalid UTF-8, and reports parse error byte/code without echoing
malformed bytes. The first tests exposed and verified that diagnostic fix.

Pinned nlohmann/json 3.12.0 by official release URL/SHA-256 and inspected its
CMake options/license. [CONTENT_PACKS.md](docs/CONTENT_PACKS.md#implemented-m4a-manifest-and-plain-catalogs)
defines the implemented format and limits. [Catalog evidence](docs/evidence/catalogs.md)
records the dependency choice, ownership and remaining contracts. JSON is private
to the implementation/probe; no compiler/CMake floor changed.

Verification on Intel macOS 26.7.1, AppleClang 21, SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15.0:

- Dev, Release and ASan/UBSan builds passed all thirteen CTest entries. Focused
  catalog checks passed after the final fixture additions. Tests cover original
  Unicode/emoji/combining text, exact/default fallback, literal braces, empty
  translations, default/custom namespace ownership, schema/content errors,
  eager validation, paths/symlinks, duplicate decoded keys and input limits.
  No compiler or sanitizer diagnostics remained.
- The catalog group has eleven test methods. The ASCII case-collision fixture
  explicitly skips on this case-insensitive filesystem; actual-spelling and
  root/below-root symlink checks passed. The C++ lifecycle check proved old
  snapshot/result ownership after fixture edits/removal and failed replacement.
- Installed/copied catalog probing ran outside the checkout from a Unicode/spaces
  path, without retail data. Its nine applicable methods passed; the case-collision
  fixture and unsupplied C++ lifecycle executable were explicit skips. The installed
  asset-free shell lifecycle passed. JSON license/header notices matched their sources;
  `otool -L` showed only system libraries for the copied probe.
- The downloaded JSON archive matched its hash. A populated-cache offline
  configure passed; a fresh offline dependency check failed with the intended
  missing-pinned-source diagnostic. Normal fetch configuration was restored.
- Ruff formatting/lint, workflow YAML/embedded-Python parsing and actionlint
  1.7.7 passed. CI now runs the installed catalog probe; Linux/Windows jobs remain
  configured rather than executed. Documentation links, source/architecture
  hashes and the complete staged diff/whitespace were checked before commit.

The ScummVM checkout's HEAD/status and all 149 C++ source/test hashes remained
unchanged. This new content mechanism recovers no native behavior or strings;
no Ghidra session, retail check or native parity claim was needed for this slice.

M4 remains in progress. The GUI still uses M3's temporary text file. Next is
**M4b**, translation contributions with declared dependencies, explicit catalog
replacement and provider conflicts. Formatting/plurals, Unicode layout and base
login-string extraction/integration follow before M4 can be complete.

## M4b translation contributions and selection, 2026-11-02

Added CatalogSet, the `translations-v1` manifest capability and the probe's
`--selection` mode. Candidate parsing retains the existing M4a fields and checks
contributed catalogs through the same path/UTF-8/schema reader. Direct exact
version dependencies determine a stable order; duplicate IDs, missing/changed
packs and cycles fail before publication. Translation-only packs own no namespace
or default locale. Mixed packs can retain their own strings while contributing
to a dependency's namespace.

The resolver validates all contributions against original owner catalogs before
applying any. Existing owner-locale entries require explicit replacement. Unknown
keys, stale replacement declarations and competing suppliers fail. Different
keys may have different providers; input order never chooses a winner. The
existing locale lookup supplies exact/requested then owner-default fallback and
reports the provider of the selected entry. There is no translator-default leak
or lazy file I/O. A failed load leaves the caller's active snapshot intact.

[The pack guide](docs/CONTENT_PACKS.md#implemented-m4b-translation-selection)
defines the feature/schema extension and full original example.
[Selection evidence](docs/evidence/catalog-selection.md) records ownership and
the resolver stages. No library/toolchain floor changed. This content API is
new design, not recovered native game behavior; no Ghidra session, retail data,
script rule or saved state was used or changed.

Verification on Intel macOS 26.7.1, AppleClang 21, SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15.0:

- Dev, Release and ASan/UBSan builds passed all fourteen CTest entries without
  compiler or sanitizer diagnostics. M4a parser/path/snapshot checks still pass;
  its case-collision fixture remains an explicit skip on this filesystem.
- The ten new selection methods cover replacement/additions, empty text, namespace
  isolation, mixed owned/contributed text, owner-default fallback, direct exact
  dependencies, missing/changed/self/cyclic dependencies, duplicate IDs, stale
  targets, all conflicting-provider input orders, disjoint providers, feature
  gates, contributed path/locale checks and unused corrupt content. The C++
  lifecycle helper checks candidate-lookup guards and frozen ownership after
  failed replacement, fixture edits/removal and selection-copy destruction.
- Installed/copied probing passed outside the checkout from a Unicode/spaces
  path. Nine selection methods passed, with the omitted C++ helper explicitly
  skipped. The installed M4a group passed nine applicable methods, with its
  case-collision/omitted-helper skips reported. The asset-free installed shell
  exited cleanly; JSON notices matched their sources and `otool -L` showed only
  system libraries for the copied probe.
- All five JSON files in the documented owner/translation example validated;
  French lookup selected the contributor for either directory order. Ruff,
  workflow YAML/embedded-Python parsing and actionlint 1.7.7 passed. CI includes
  installed selection checks; Linux/Windows remain configured, not executed.
  Documentation links, source/architecture hashes and the full staged diff/
  whitespace were checked before commit.

The ScummVM checkout's HEAD/status and 149 C++ source/test hashes remained
unchanged. No source files or Git state were changed there.

M4 remains in progress. Next is **M4c**, starting with a formatter integration
for typed named arguments and plurals, then Unicode-safe editing/reveal/layout.
Native base login-string extraction and GUI catalog integration remain M4d.
Lua behavior resolution and gameplay/save compatibility remain M5/M9 work.

## M4c1 typed formatter and plurals, 2026-11-02

Added the independent Message API and installed message probe, with typed named
arguments, select/cardinal/ordinal branches and locale-aware number formatting.
ICU validates syntax; the adapter checks every branch against the declared
signature and rejects wrong/missing/extra arguments. Strings remain literal,
strict UTF-8. Shared messages retain aligned ICU data through cleanup and
serialize formatting; copied/concurrent owners and reinitialization are checked.

Pinned ICU4C 79.1 and its included little-endian locale data. Checked official
release/API/build guidance and recorded our project-owned static CMake adapter,
source lists, data ownership/integrity and full installed notices in
[formatting evidence](docs/evidence/message-formatting.md). No compiler/CMake/
macOS floor changed. Local compilation exposed floating-point `from_chars` as
requiring macOS 26; the probe instead uses a classic-locale stream, preserving
the macOS 13 deployment floor. Actual macOS 13 execution remains untested.

Verification on Intel macOS 26.7.1, AppleClang 21, SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15.0:

- Dev, Release and ASan/UBSan builds passed all sixteen CTest entries. Sanitizers
  include ICU common/i18n and the wrapper. No compiler/sanitizer diagnostics
  remained. Existing filesystem-conditional catalog skips remain unchanged.
- Six probe groups cover named reordering, Unicode preservation, English/French/
  Russian/Arabic plurals, ordinals, offsets, nesting, locale numbers, quoting,
  argument failures and missing/corrupt data. The direct C++ contract also checks
  invalid UTF-8/NUL, unselected branches, numeric/output limits, concurrent copies,
  retained lifetime and cleanup/reinitialization.
- Installed/copied probing passed all six groups outside the checkout from a
  Unicode/spaces path. The data SHA-256 and full ICU license matched their
  sources. The installed asset-free shell passed its headless lifecycle check;
  `otool -L` showed only system libraries/frameworks for both executables.
- A populated-cache offline configure passed. A fresh offline ICU-only configure
  rejected the missing pinned source; normal fetch configuration was restored.
  Ruff and actionlint 1.7.7 passed. CI includes installed formatter/data checks;
  Linux/Windows jobs remain configured, not executed. Documentation links,
  original source inventory/architecture hash and the staged diff were checked.

The ScummVM checkout's HEAD/status and all 149 C++ source/test hashes stayed
unchanged. This new localization mechanism needed no Ghidra session or retail
assets and establishes no native/gameplay or Unicode-rendering parity.

M4c1 is complete locally. Linux, Windows, arm64 macOS and minimum toolchains remain
unexecuted, including the Windows static ICU adapter. Next is **M4c2**: formatted
catalog capability/schema, owner-default signature compatibility and selected-entry
locale/provider/fallback checks. Catalogs still accept plain text only. M4c3 owns
Unicode editing/reveal/layout; native string extraction and UI integration remain
M4d. No Lua provider or saved state changed.

## M4c2 formatted catalog selections, 2026-11-02

Added `messageformat-v1` and `icu-mf1` entries with typed named signatures.
CatalogPack compiles all formatted entries eagerly with their declared locale
and an explicit IcuData owner. Owned translations and external contributions
must match the original owner default's format and full signature before provider
application. Copies retain compiled messages/runtime ownership; failed loads do
not mutate an active snapshot.

Lookup and format share exact/requested then owner-default selection. Lookup
rejects formatted entries; format uses the selected entry's plural/number locale
and preserves provider/fallback reporting. Plain entries accept empty arguments
and retain literal text. The probe's `--format` mode takes explicit engine data
and a strict JSON argument file. Its parser is shared with the catalog reader,
including duplicate-key/depth/UTF-8 checks and safe parse-error diagnostics.
[Catalog-format evidence](docs/evidence/catalog-formatting.md) and the updated
pack guide record schema, ownership, examples and limits. No new dependency,
compiler/CMake floor, Lua behavior or saved state changed.

Verification on Intel macOS 26.7.1, AppleClang 21, SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15.0:

- `cmake --build --preset` and `ctest --preset` passed for each of `dev`, `release`
  and `asan`, using the pinned CMake/CTest 3.28.4 wrapper. Each ran all seventeen
  CTest entries. No compiler or sanitizer diagnostics remained.
- Eight new groups check French versus English fallback rules, actual providers,
  translated default-locale fallback, conflicts, named reordering/literal Unicode,
  plain/empty entries, locale numbers, owned/contributed signature mismatches,
  feature/schema gates, eager malformed/unselected patterns, unknown entry
  languages and strict argument types/JSON. The C++ helper checks candidate/
  lookup guards, failure rollback, file removal and retained snapshot/runtime
  ownership after original owners are destroyed.
- Installed/copied probing passed outside the checkout from a Unicode/spaces
  path. Seven format groups passed; the omitted C++ helper was an explicit skip.
  Existing plain/selection groups also passed with their documented case/helper
  skips. Data SHA-256 and full ICU license matched their sources. The installed
  asset-free shell passed its headless lifecycle; the copied catalog probe links
  only system libraries according to `otool -L`.
- All four JSON blocks in the new authoring example parsed; the actual probe
  produced the documented French text and English fallback. Ruff, actionlint
  1.7.7, local doc links/anchors, preserved source inventory/architecture hash and
  the full staged diff/whitespace checks passed. CI now includes installed format
  checks; Linux/Windows remain configured, not executed.

The source checkout's HEAD/status and all 149 C++ source/test hashes remained
unchanged. No retail data or Ghidra session was needed for this new mechanism.
These checks do not establish native strings, gameplay, Unicode rendering or
execution on Linux, Windows, arm64 macOS or minimum toolchains.

M4c2 is complete locally. Next is **M4c3**, beginning with Unicode-safe editing
and reveal boundaries, then measured layout and a pseudo-locale with explicit
font/shaping/language limits. Native base strings and preview integration remain
M4d; Lua providers and saved gameplay compatibility remain M5/M9.

## M4c3a Unicode grapheme text buffer, 2026-11-02

Added TextBuffer with strict UTF-8, extended grapheme boundary byte offsets,
logical caret movement, whole-cluster insert/replace/backspace/delete and reveal.
Edits build/segment the complete candidate before committing; failures preserve
state. Full resegmentation handles contextual joins. The caret moves to the first
resulting boundary at or after the inserted bytes, including after a joined
cluster if deletion removed its old boundary. Reveal clamps at a whole cluster
and returns owned text. No normalization occurs.

ICU root character BreakIterator supplies native UTF-8 offsets through UText.
Because UText replaces malformed input, strict validation precedes segmentation.
The buffer retains the shared ICU runtime; temporary views/iterators cannot
outlive their source bytes. IcuData now has its own header/source for formatting
and text callers, preserving existing pin/integrity/cleanup behavior. The installed
text probe exercises the mechanism without SDL, retail data or pack-schema/Lua
API changes.
[Unicode-text evidence](docs/evidence/unicode-text.md) records official sources,
input policy, indices, conformance data and remaining boundaries.

Verification on Intel macOS 26.7.1, AppleClang 21, SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15.0:

- Dev, Release and ASan/UBSan builds passed all nineteen CTest entries, using the
  matching build/test presets with the pinned CMake/CTest wrapper. Focused checks
  also passed after adding the final shared formatter/text lifetime case. No
  compiler or sanitizer diagnostics remained.
- All 775 non-NUL vectors in the pinned ICU source's Unicode 18 grapheme test file
  matched expected byte boundaries. Its 78 NUL vectors were rejected under the
  engine text-input policy; this is not unrestricted conformance for NUL text.
- Direct checks cover combining/emoji/flag/prepend/CRLF joins, aliasing, copied
  state, input/range/size failures, rollback, shared Message/TextBuffer ownership
  after original owners are destroyed and runtime cleanup/reinitialization.
  Three CLI groups add Hangul/Indic/keycap/variation sequences, reveals, logical
  movement, whole-cluster edits and malformed/truncated/overlong/surrogate UTF-8.
- Installed/copied probing passed all three groups from a Unicode/spaces path
  outside the checkout. The README edit/reveal example matched; data SHA-256 and
  full ICU notices matched source. The installed asset-free shell passed its
  headless lifecycle, and `otool -L` found only system libraries for the copied
  text probe.
- Ruff, actionlint 1.7.7, local doc targets/anchors, original source inventory/
  architecture hash and complete staged diff/whitespace checks passed. CI includes
  installed text probing; Linux/Windows remain configured rather than executed.

The source checkout's HEAD/status and all 149 C++ source/test hashes stayed
unchanged. No native input/timing behavior, retail string, Lua provider, saved
state or original-frame parity was established or changed. No toolchain floor
or dependency version changed.

M4c3a is complete locally. Next is **M4c3b**: measured text layout, line breaking,
shaping/direction and glyph-coverage policy, followed by pseudo-locale checks.
Visual bidi movement, IME and field-specific credential/profile/file encodings
remain later UI/native work. M4 stays in progress until layout and M4d's native
catalog/preview integration pass; unexecuted platforms remain acceptance limits.

## M4c3b1 measured shaping runs, 2026-11-02

Added Font::shapeRun for one explicitly directed script/language run, plus
glyphByIndex and an installed shape probe. Results own glyph IDs, UTF-8 byte
clusters, 26.6 pixel advances/offsets and break-safety flags. The FreeType adapter
uses the monochrome cache's load flags. Invalid UTF-8, missing glyphs, mixed
strong scripts and unresolved separators/bidi controls fail before returning a
result. Default ignorables follow the shaper's removal policy. Existing native
byte layout/drawing remains active.

Pinned HarfBuzz 15.0.0 by release URL/SHA-256. Its bundled CMake integration is
community-maintained; the upstream warning remains visible. Static core uses the
existing FreeType target, built-in Unicode properties and explicit OpenType
calls. Optional platform/rendering backends and tools are disabled. CMake policy
defaults preserve dependency options and the MSVC runtime abstraction. Toolchain
floors are unchanged. Installed licenses include HarfBuzz root and Unicode/
Microsoft shaping-data notices, including inside the app bundle.
[Run-shaping evidence](docs/evidence/run-shaping.md) records official sources,
ownership, input policy, original fixture/generator and remaining boundaries.

Verification on Intel macOS 26.7.1, AppleClang 21, SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15.0:

- Dev, Release and ASan/UBSan builds passed all twenty-one CTest entries with
  the matching presets and pinned CMake/CTest wrapper. No compiler or sanitizer
  diagnostics remained. The expected upstream CMake support warning is retained.
- The new C++ contract checks ligatures, GPOS kerning/mark attachment, Turkish
  language features, Arabic joining/RTL byte order, Greek script, hinted advance
  consistency, indexed masks, owned results and reuse after rejected input.
  Three CLI groups check actual JSON/bitmap CRCs, language features, empty/space
  advances, encoding/property errors and missing coverage. The original font
  regenerated byte-for-byte with optional fontTools 4.68.0.
- Installed/copied shape probing passed all three groups from a Unicode/spaces
  path outside the checkout. The installed legacy font probe passed four groups;
  the asset-free shell passed its headless lifecycle. Both HarfBuzz notices
  matched their sources in shared licenses and the app bundle. `otool -L` found
  only system libraries for the copied probe and installed app.
- Populated disconnected configuration passed; an unpopulated HarfBuzz check
  failed with the intended acquisition guidance. Normal acquisition was restored.
  Ruff, actionlint 1.7.7, local doc targets/anchors, preserved source inventory/
  architecture hash and full staged diff/whitespace checks passed. CI now runs
  installed shaping checks; Linux/Windows remain configured, not executed.

The source checkout's HEAD/status and all 149 C++ source/test hashes stayed
unchanged. No retail input or Ghidra session was needed for this new localization
mechanism. Synthetic rectangles check backend contracts, not readable typography,
native frames or support for a whole language. Linux, Windows, arm64 macOS and
minimum toolchains remain unexecuted. No pack schema, Lua API, native string,
gameplay rule or saved state changed.

M4c3b1 is complete locally. Next is **M4c3b2**: paragraph bidi/script itemization
with surrounding shaping context. Wrapping/line reshaping, explicit fallback
fonts, positioned drawing and pseudo-locale checks still follow. M4d integrates
native base strings/catalogs with the preview; M4 remains in progress.

## M4c3b2 paragraph runs and shaping context, 2026-11-02

Added TextParagraph with explicit forced/first-strong base-direction policies,
ICU bidi resolution and logical UTF-8 script/level runs plus visual order.
Script_Extensions, base-owned combining sequences and enclosing bracket context
drive script selection. Bracket matching respects isolates, canonical angle
brackets and unmatched closers. UTF-16 positions and borrowed ICU views stay
inside analysis; paragraphs retain owned UTF-8/results and shared runtime data.

ShapingText validates full context once. Font::shapeRange passes a selected byte
range and full surrounding text to HarfBuzz, preserving Arabic joining and
absolute clusters. TextParagraph::shape returns owned visual-order runs or an
error, using one explicit font/language. Missing required glyphs still fail.
The existing shape probe gains `--paragraph`; single-run mode remains available
without an ICU data argument. The application still uses legacy drawing.
[Paragraph evidence](docs/evidence/paragraph-runs.md) records source/API decisions,
script rules, limits and tests. No dependency pin or toolchain floor changed.

Verification on Intel macOS 26.7.1, AppleClang 21, SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15.0:

- Dev, Release and ASan/UBSan builds passed all twenty-three CTest entries with
  the matching presets and pinned CMake/CTest wrapper. No compiler/linker or
  sanitizer diagnostics remained. The existing upstream CMake support warning
  is unchanged.
- All 91,669 supported Unicode 18 BidiCharacterTest records matched paragraph
  base level and visual scalar order, omitting X9 characters as specified.
  The one tab-containing record was rejected under the block policy. Exact
  embedding-level conformance and the separate BidiTest class suite were not
  claimed; ICU documents level optimizations preserving unidirectional order.
- C++ checks cover cross-run Arabic joining, absolute clusters, supplementary
  offsets, mixed scripts/directions, Script_Extensions, base-owned marks, bracket
  context/mirroring, empty/neutral defaults, invalid ranges/input, missing coverage,
  copied paragraph/runtime ownership and cleanup/reinitialization. Three CLI
  groups check visual order, isolates, defaults, ligatures and failure output.
  The original font's two added parentheses regenerated byte-for-byte with
  fontTools 4.68.0; existing glyph IDs/expectations remain stable.
- Installed/copied probing passed the three paragraph and three run groups from
  a Unicode/spaces path outside the checkout. The README mixed-script example
  matched. ICU data SHA-256 and ICU/HarfBuzz notices matched source; the installed
  asset-free shell passed its headless lifecycle. `otool -L` found only system
  libraries for the copied probe.
- Ruff, actionlint 1.7.7, local doc targets/anchors, preserved source inventory/
  architecture hash and full staged diff/whitespace checks passed. CI includes
  installed paragraph probing. Linux/Windows jobs remain configured, not run.

The source checkout's HEAD/status and all 149 C++ source/test hashes stayed
unchanged. No retail input, Ghidra session, native strings/rules, pack schema,
Lua API or saved gameplay state changed. These are backend/order checks with
synthetic rectangles, not native-frame, readable typography or whole-language
UI acceptance. Linux, Windows, arm64 macOS and minimum toolchains remain untested.

M4c3b2 is complete locally. Next is **M4c3b3**: measured wrapping with line-specific
bidi/whitespace and reshaping from the resolved paragraph. Fallback fonts,
positioned drawing and pseudo-locales still follow; M4d integrates native base
strings and catalogs with the real preview. M4 remains in progress.

## M4c3b3 measured wrapping and line bidi, 2026-11-02

Added locale-specific line opportunities and measured wrapping to TextParagraph.
ICU opportunities are constrained to graphemes; words that cannot fit use whole
grapheme emergency breaks. Paragraph metrics forecast a candidate, then line
reshaping validates width, backs off changed kerning and refines partial ligatures.
An over-wide atomic grapheme reports overflow. Source ranges partition the input;
trailing ASCII spaces/bidi controls stay in metadata without painted width.

ICU derives each line from the full resolved paragraph, resetting trailing
whitespace while retaining the parent's embedding. Temporary child bidi objects
die before their parent/storage. Shaping context is now bounded by resolved
paragraph level runs for both plain and wrapped paragraphs; Arabic soft wraps
retain joining context within those bounds. Returned glyph clusters stay absolute.
The formatter's existing locale validator moved to a private shared header;
line breaking retries with root rules if ICU would use the process default.
The shape probe gains `--wrap`; no font/provider is selected implicitly.
[Wrapping evidence](docs/evidence/text-wrapping.md) records primary sources,
policy, source/glyph/work limits and deferred behavior. No dependency pin,
toolchain floor, pack schema, Lua API or saved state changed.

Verification on Intel macOS 26.7.1, AppleClang 21, SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15.0:

- Dev, Release and ASan/UBSan builds passed all twenty-five CTest entries using
  matching presets with the pinned CMake/CTest wrapper. Compiler/linker and
  sanitizer logs were clean. Existing ICU grapheme/bidi vectors still passed
  within their documented input/ordering scope. No full LineBreakTest or CSS
  conformance claim was added.
- New C++ checks cover source/grapheme partitions, word/space widths, ligature
  refinement, kerning backoff, combining marks, Arabic joining, line whitespace
  reset, inherited RTL embedding, context clipping/absolute clusters, CJK byte
  breaks, NBSP/SHY policy, empty/blank input, rejected widths/locales/coverage,
  reuse after failures, copied runtime lifetime and a 70,000-byte word. Three
  CLI groups check actual line/range/glyph JSON, bidi levels and error output.
- Direct large-input checks rejected a 65,537-line candidate case and a single
  70,001-byte grapheme with their intended limit diagnostics and no partial JSON.
  The original test font's NBSP/Han aliases regenerated byte-for-byte with
  fontTools 4.68.0, preserving existing glyph IDs and expectations.
- Installed/copied probing passed three groups each for wrapping, paragraphs
  and single runs from a Unicode/spaces path outside the checkout. The README
  word-wrap example matched; ICU data SHA-256 and ICU/HarfBuzz notices matched
  source. The installed asset-free shell passed its headless lifecycle, and
  `otool -L` found only system libraries for the copied probe.
- Ruff, actionlint 1.7.7, local doc targets/anchors, preserved source inventory/
  architecture hash and full staged diff/whitespace checks passed. CI includes
  installed wrapping checks; Linux/Windows remain configured, not executed.

The source checkout's HEAD/status and all 149 C++ source/test hashes stayed
unchanged. No retail input or Ghidra session was needed for this new mechanism.
Advance widths and synthetic rectangles do not prove ink clipping, readable
typography, whole-language coverage or native-frame parity. Linux, Windows,
arm64 macOS and minimum toolchains remain untested. Hard-block splitting,
discretionary hyphens, alignment, visual caret/IME and UI drawing remain separate
work; the application still uses its legacy static preview.

M4c3b3 is complete locally. Next is **M4c3b4**, explicit fallback-font selection.
Positioned drawing/pseudo-locales and M4d's native base-string/catalog preview
integration still follow. M4 remains in progress.

## M4c3b4 explicit fallback fonts, 2026-11-02

Added an owned, ordered FontCascade and TextParagraph shape/wrap overloads.
Selection keeps each grapheme in one face, coalesces adjacent choices for
ligatures/kerning and retries complete shaping clusters when substitutions expose
missing glyphs. Choices stabilize across the whole result; wrapped widths use
the selected faces. Arabic context and visual font-span order are preserved.
Typed coverage errors permit fallback; malformed fonts and other failures do not.
The shape probe accepts repeated explicit fallback files and reports font slots.

[Fallback evidence](docs/evidence/font-fallback.md) records policy, ownership,
resource bounds, primary sources and four original reproducible font profiles.
Numeric results own their data; drawing must retain the same cascade to interpret
slots/glyph IDs. No dependency/toolchain floor, pack schema, Lua API, native rule
or saved state changed. Pack font declarations remain future work.

Verification on Intel macOS 26.7.1, AppleClang 21, SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15.0:

- Dev, Release and ASan/UBSan builds and all twenty-seven CTest entries passed
  using their matching presets. Compiler/linker and sanitizer logs were clean.
  Existing Unicode grapheme/bidi vectors retained their documented coverage.
- The C++ contract checks ordered/whole-grapheme selection, owned bytes, metrics/
  masks, ligatures/kerning, Arabic context, wrapping, post-substitution repairs,
  typed ranges, failures/reuse and lifetimes. Three CLI groups check actual JSON
  and rejection output. A separate 262,145-grapheme input hit the shaping-attempt
  limit with no partial output. All five font profiles regenerated byte-for-byte
  with optional fontTools 4.68.0; the original full fixture is unchanged.
- Installed/copied probing passed three groups each for fallback, wrapping,
  paragraphs and single runs outside the checkout under a Unicode/spaces path.
  Both README examples matched. ICU data SHA-256 and ICU/HarfBuzz notices matched
  source; the installed headless shell lifecycle passed. `otool -L` reported only
  system libraries for the copied probe.
- Ruff, actionlint 1.7.7, local documentation targets/anchors, original source
  inventory/architecture hash and staged diff/whitespace checks passed. CI adds
  installed fallback probing; Linux/Windows jobs remain configured, not run.

The source checkout's HEAD/status and all 149 C++ source/test hashes stayed
unchanged. No retail input or Ghidra session was needed. Synthetic rectangle
fonts do not prove readable typography, full variation/emoji coverage or native
frames. Linux, Windows, arm64 macOS and minimum toolchains remain untested.
The application still uses its legacy static preview.

M4c3b4 is complete locally. Next is **M4c3b5**, positioned Unicode drawing from
selected font masks and shaped offsets. Pseudo-locales and M4d's native base-string/
catalog preview integration still follow. M4 remains in progress.

## M4c3b5 positioned Unicode drawing, 2026-11-02

TextRenderer now draws shaped visual runs using face-specific glyph caches,
signed fractional advances/offsets and indexed bitmap bearings. It floors final
bitmap origins, converts upward shaping Y to SDL's downward axis and retains
the existing legacy baseline policy separately. Slot/count/mask validation
precedes painting. Per-face caches prevent glyph-ID collisions between fonts;
the borrowed face list and SDL renderer outlive those textures.

Added an asset-free `--unicode-preview` mode using explicit fonts, ICU data,
base direction, language, wrap width and UTF-8 input. Layout completes before
video starts. The existing 1024x768 window loop draws wrapped lines with fallback
face metrics and clipping, presents and handles close events. The app now links
ICU and installs its full notices inside the macOS bundle as well as shared
licenses; ordinary startup still needs no files. [Drawing evidence](docs/evidence/unicode-drawing.md)
records positioning, ownership, resource bounds and remaining limits. No pin,
toolchain floor, pack schema, Lua API, native rule or saved state changed.

Verification on Intel macOS 26.7.1, AppleClang 21, SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15.0:

- Dev/Release builds passed all twenty-nine CTest entries. ASan/UBSan passed
  twenty-eight initially; catalog-format timed out while the Mac slept from
  16:43:43 to 22:11:34 EST, confirmed by the power log and CTest timestamps.
  Its isolated retry passed in 48 seconds. Subsequent pixel assertions and the
  final width-diagnostic check passed in focused tests for all three presets.
  Compiler/linker and sanitizer diagnostics were clean; the interrupted timeout
  remains recorded rather than described as an uninterrupted green suite.
- New pixel checks compare every RGB sample against original rectangle/hole
  geometry: identical glyph IDs in different faces, selected-font advances,
  combining anchors, ligatures, kerning, Arabic forms/font spans, wrapped lines,
  signed fractional offsets/Y advances, clipping/viewports, 2x scaling, cache
  colors, empty input, extreme baselines and invalid-draw rejection/reuse.
  Existing legacy/login rendering and lifecycle checks still passed.
- Pixel checks also passed through Metal. Three application test groups passed
  with Cocoa/Metal, covering real present/close, empty/marked/Arabic text and
  invalid inputs. These establish RGB geometry and lifecycle, not readable
  typography or native-frame equivalence.
- Installed and copied apps passed the three Unicode preview groups and the
  asset-free lifecycle from a Unicode/spaces path outside the checkout. The
  final README example and width diagnostic passed; ICU data SHA-256, shared/
  bundle notices and source licenses matched. `otool -L` found only system
  libraries/frameworks; no test font was installed.
- Ruff, actionlint 1.7.7, local documentation targets/anchors, preserved source
  inventory/architecture hash and staged diff/whitespace checks passed. CI adds
  installed Unicode preview checks; Linux/Windows remain configured, not run.

The source checkout's HEAD/status and all 149 C++ source/test hashes remained
unchanged. No retail input or Ghidra session was needed for this new mechanism.
Linux, Windows, arm64 macOS and minimum toolchains remain untested. Destination
alpha, native raster parity, full language/emoji/variation coverage, alignment,
hard blocks, hyphens and visual carets/IME remain outside this slice. The Unicode
preview shows the first visible lines without scrolling; catalog-driven login
text has not replaced the existing static preview.

M4c3b5 is complete locally. Next is **M4c3c**, a pseudo-locale exercising formatting,
grapheme reveal and actual layout/drawing. M4d then recovers the native base-string
inventory and integrates catalogs with the preview. M4 remains in progress.

## M4c3c pseudo-locale pipeline, 2026-11-02

Added an original `en`/`en-xa` fixture pack with expanded accents, bracket markers,
decomposed sequences and typed plural arguments. Combined C++ checks connect
catalog formatting to grapheme reveal, wrapping and exact pixels. The CLI check
passes actual catalog/text-probe output to the application's Unicode preview.
Two original test-font profiles make coverage/metrics reproducible without retail
assets. [Evidence](docs/evidence/pseudo-locale.md) records policy and scope.
No runtime C++ change was needed; the existing schemas/APIs handle the authored
pseudo catalog. No dependency/floor, Lua contract or gameplay state changed.

Verification on Intel macOS 26.7.1, AppleClang 21, SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15.0:

- Dev, Release and ASan/UBSan builds passed. The two new CTest entries passed
  with `ctest --preset PRESET -R '^pseudo-locale' --output-on-failure` for all
  three presets. Compiler/linker and sanitizer diagnostics were clean.
- Counts 0/1/2, named/literal arguments, selected locale/provider, English fallback
  and font failure were checked. Expanded text wrapped to five lines versus
  English's three at 80 pixels. Four exact RGB frames proved that a formatted
  combining argument reveals its base/acute together with the selected font.
- The pixel contract passed through Metal; the actual probe-to-window pipeline
  passed with Cocoa/Metal. Installed probes/app repeated the full CLI pipeline
  outside the checkout under a Unicode/spaces path. ICU data SHA-256 matched;
  neither test fonts nor fixture manifests were installed as game content.
- All seven font profiles regenerated byte-for-byte with optional fontTools
  4.68.0, preserving the five earlier fixtures. Ruff, actionlint 1.7.7, local doc
  targets/anchors, preserved source inventory/architecture hash and staged
  diff/whitespace checks passed. CI adds the installed pseudo pipeline.

The source checkout's HEAD/status and all 149 C++ source/test hashes stayed
unchanged. No Ghidra session or retail input was needed. Tests establish this
authored LTR fixture's mechanism contracts; they do not prove readable fonts,
whole-language/RTL coverage, native timing/frames or production translation
coverage. Linux, Windows, arm64 macOS and minimum toolchains remain untested.
Existing runtime code and earlier fixtures did not change; this slice ran the
new focused checks rather than repeating the full unrelated suite.

M4c3c is complete locally. Next is **M4d1**, the Ghidra-backed native login/help
string inventory, semantic IDs and base catalog with provenance/probe checks.
M4d2 then connects the catalog to the real preview. M4 remains in progress.

## M4d1 native login/dialog catalogs, 2026-11-02

Added the text-only `org.hackerelite.base` pack, release `0.1.0`, with 23 verified
English messages and authored `en-xa` entries. Semantic IDs separate captions/
tooltips from controls, paths, profile data and reference version values. The
initial help preserves two LF breaks; retirement formats use typed literal
`{agent}` arguments with ICU quoting that retains native apostrophes. Pack files,
the native inventory, dated source revision and project license/notices install
under the shared pack directory. The existing reader/probe handles the pack;
no runtime C++ rule, Lua provider, dependency/floor or save contract changed.

[Native evidence](docs/evidence/login-strings.md) and the [inventory](docs/evidence/login-strings.json)
record live Ghidra identity, source hashes, string addresses/references, exclusions
and the planned help-provider boundary. The preview still uses developer input.

Verification on Intel macOS 26.7.1, AppleClang 21, SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15.0:

- Ghidra project/program, language, gcc/base, analysis state and imported SHA-256
  matched the expected Linux retail reference. Current executable bytes matched
  that hash. Bounded caller/decompiler/disassembly/xref reads established text
  roles; 28 NUL-terminated literals were read back, including short literals
  omitted by string search.
  The saved program revision stayed unchanged with no unsaved changes.
- Dev, Release and ASan/UBSan builds and both new CTest entries passed with
  `ctest --preset PRESET -R '^base-catalog' --output-on-failure`. Checks compare
  every English entry with recovered text, default-locale fallback, pseudo
  selection and native `%s` outputs for names containing apostrophes, braces,
  percent sequences and non-ASCII bytes. Compiler/linker/sanitizer logs were clean.
- Optional ELF verification matched the pinned binary and 25 message/datum
  mappings in file-backed memory. A mismatched synthetic binary was rejected
  before mapping reads. Normal tests require no executable, Ghidra or ScummVM.
- Installed and relocated pack/probe checks passed outside the checkout under a
  Unicode/spaces path. The README query, ICU data hash, catalog/provenance bytes
  and project license/notices matched source. CI adds installed base-pack checks.
- Current retail panel/Proceed/logo TIFFs were inspected read-only and hashed.
  The panel's decoded RGBA CRC-32 matched `8cf5e968`. No image/capture is tracked.
- Ruff, actionlint 1.7.7, local doc links/anchors, preserved initial manifest,
  architecture hash and staged diff/whitespace checks passed. Relevant files and
  catalog outputs were checked; the unrelated full suite was not repeated.

The source checkout's HEAD/status and all 149 C++ source/test hashes stayed
unchanged during this slice. Login still matches the initial source inventory;
message_box.cpp had already gained a save-error helper/success return. Its diff
and unchanged shared wording are recorded in the [dated revision](docs/source-revisions/2026-11-02-login-strings.json).
No new save/reload policy or wording was imported. Manager doctor still confuses
the qualified program path with its basename; exact MCP identity was verified.

These checks establish text/provenance/formatting, not UI, timing, profile actions
or native-frame parity. Windows/macOS executable variants were not inferred from
the Linux build. Linux, Windows, arm64 macOS and minimum toolchains remain untested.

M4d1 is complete locally. Next is **M4d2**, catalog-driven login preview with
explicit help-line composition, English/expanded layout checks and a localization
solution for raster English in the authorization/Proceed images. M4 remains open.

## M4d2 catalog-driven login preview, 2026-11-02

The static login preview now selects pack-owned captions with explicit retail,
ICU data, base pack, locale, contributor and fallback-font inputs. The temporary
nine-line input is removed. Base release `0.1.1` adds three authorization labels
transcribed from the pinned retail image, separately from the 23 executable-backed
messages. Default base English preserves the reference renderer; pseudo/custom
text and `--localized` use measured Unicode layout with themed panel/button
regions instead of English raster labels. The logo/icons remain unchanged.

FontSet owns an explicit primary-first cascade at each existing 7/8/12pt role.
Hard-line composition preserves separators, blank/final lines and original UTF-8
cluster offsets. Region fit uses shaping, actual glyph ink and selected-face
metrics, with bounded input and no silent clipping/provider substitution.
The app retains ICU/catalog/assets/scene owners through renderer teardown.
No dependency/floor, manifest schema, Lua rule/API, timer or save contract changed.
[Evidence](docs/evidence/catalog-login-preview.md) records the native/source checks,
layout allocations, ownership, optional retail inputs and remaining boundaries.

Verification on Intel macOS 26.7.1, AppleClang 21/SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15:

- `cmake --build --preset PRESET` and `ctest --preset PRESET` ran for
  `dev`, `release` and `asan`; builds passed. ASan/UBSan passed all 35 tests.
  Dev/Release initially exposed the new fixture's
  exact-version dependency after the base release bump. That fixture was fixed;
  `ctest --preset PRESET -R '^catalog-login'` passed on each preset. The other 33 entries
  passed their full runs. Strengthened retained-art/custom-label assertions were
  included in the final focused reruns. Final compiler/sanitizer logs were clean.
- `catalog-login-rendering` checks whole-frame English RGB against the existing
  reference renderer, preserved logo/icons, themed empty fields, visible catalog
  ink, fit, original cluster/range offsets and custom English/CRLF/blank/Unicode
  hard lines. `catalog-login-preview` checks present/close, locale fallback,
  explicit pseudo fonts/custom packs and useful input/coverage/overflow failures.
  Base catalog checks now cover all 26 English/pseudo entries, with raster origin
  distinct from executable addresses.
- Real window English/`en-xa` present/close checks passed with both local retail
  resource variants and explicit developer fonts. Separately inspected software
  captures passed reference English comparison and expanded/custom layout checks.
  The two variants produced identical pseudo RGB for these inputs. These are
  resource/renderer checks, not native OpenGL, gameplay or executable parity.
- Installed shell, catalog-driven app and base probe ran outside the checkout
  under a Unicode/spaces prefix. Installed catalog/provenance/license bytes and
  ICU hash matched source. `otool -L` showed only system libraries/frameworks.
  CI configures both new tests and the installed preview; remote jobs were not run.
- Python lint/format, workflow parsing, local doc targets/anchors, preserved source
  manifest/architecture hash and staged diff/whitespace checks passed.
  Source HEAD/status and all 149 C++ source/test hashes stayed unchanged.

Captions remain fully revealed, fields empty and actions/profiles/audio absent.
Whole-language coverage, full RTL panel mirroring, input/IME, native reveal timing,
Linux/Windows execution, arm64 macOS and minimum toolchains remain untested.
Base English edited directly needs `--localized` to adapt layout/raster labels.

M4d2 and M4 are complete locally within these limits. Next is **M5a**, selecting
and pinning the bounded Lua runtime and proving its ownership/resource/host-call
contracts. Provider resolution and the real default/custom help UI follow in
M5b/M5c; the static preview introduces no competing help rule.

## M5a bounded Lua contexts, 2026-11-03

Added ScriptProgram, a per-owner isolated VM with source-only modules, raw named
exports and exact primitive host signatures. The C bridge protects initialization,
execution and conversion; C++ callbacks return after cleanup before Lua raises
errors. Heap/instruction/host-call limits, shared-flag/owner cancellation, reentry
rejection and terminal failure teardown are implemented. Host calls are disabled
during initialization; no game/IO/time/RNG command or pack provider is active.
The installed script probe exercises the same runtime without retail assets.

Lua 5.5.1 is hash-pinned and built statically as C11 with the default 64-bit
integer/double model. We reproduced and backported two official numeric fixes
(NaN loop bounds and signed-zero subtraction), with checked source/result hashes.
No interpreter executable, extra toolchain or system Lua is required. Lua MIT/
patch notices install beside the probe and within the macOS bundle. No manifest,
base-pack release, native policy, UI flow or save contract changed.
[Evidence](docs/evidence/lua-runtime.md) records official references, ownership,
source/build choices, exposed surface and precise resource-limit boundaries.

Checks on Intel macOS 26.7.1, AppleClang 21/SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15:

- Dev, Release and ASan/UBSan builds passed, including instrumentation of the Lua
  C core. `ctest --preset PRESET -R '^script-|^window-lifecycle$'` passed on all
  three presets. The new runtime/probe tests cover all primitive kinds, integer
  precision, NUL/Unicode strings, isolated globals/libraries, bytecode rejection,
  typed/arity errors, load/invoke quotas, callback destructor cleanup (including
  Lua allocation failure after return), cancellation, reentry and closed-context
  rejection. Both upstream numeric regressions pass with the pinned patches.
- Fresh/idempotent patch application and unexpected-source rejection passed.
  Official release bytes matched the published archive hash. The build uses
  neither Git/patch executables nor a system Lua to apply the reviewed edits.
- Installed probe checks and the README example passed outside the checkout
  under a Unicode/spaces prefix. Lua license/patch notices matched source and
  were present in shared and bundle paths. Dynamic dependencies were system-only.
  The installed asset-free shell still passed present/close. CI configures the
  focused tests and installed probe on GCC/MSVC/AppleClang; remote jobs were not run.
- Python lint/format, workflow parsing, doc links/anchors, original source inventory,
  architecture fingerprint and staged diff/whitespace checks passed. Source
  checkout HEAD/status and all 149 C++ source/test hashes stayed unchanged.

These are VM/interface checks, not native gameplay, full Lua compatibility or an
OS security boundary. VM instruction quotas do not preempt compilation, GC,
standard-library C work or trusted host operations; those need bounded work and
are not a hard wall-clock deadline. Lua-accounted heap excludes host C++ memory/
allocator overhead. Compound host mutations still need domain transactions.
Linux, Windows, arm64 macOS and minimum toolchains remain untested. The existing
unrelated full suite was not repeated; the app's runtime behavior is unchanged.

M5a is complete locally. Next is **M5b**, versioned behavior declarations,
immutable source snapshots, explicit provider/dependency/conflict resolution and
gameplay fingerprints including the Lua release/patch contract. M5c must then
prove native/default and custom Lua help through the real UI, including timing
and cancellation. M5 remains in progress.

## M5b1 gameplay declarations and source snapshots, 2026-11-03

ContentPack replaces the former CatalogPack name as the owner grows beyond text.
The `behaviors-v1` extension parses explicit Lua/export/primitive-signature/limits/
state-schema declarations and target-to-local-provider replacements. Declared
source paths follow the existing portable containment/role rules; exact UTF-8
bytes are retained once per module. Discovery never compiles or executes Lua.
The installed pack probe reports a canonical local SHA-256 record and module
sizes/hashes. Catalogs/locales, releases/display metadata, paths to pack roots and
dependency release strings stay outside that local record.

PicoSHA2 v1.0.1 is pinned by immutable commit/archive SHA-256 and used header-only.
Its MIT notice installs in shared and macOS bundle paths. Shared ScriptProgram
contract/limit helpers avoid parser/VM validation drift without changing M5a's
runtime behavior. Repository Lua files use LF; fixtures write exact bytes so
Windows newline translation cannot change expected digests.
[Evidence](docs/evidence/gameplay-pack-candidates.md) and the updated pack guide
record schema, encoding, ownership, budgets and explicit remaining boundaries.

Checks on Intel macOS 26.7.1, AppleClang 21/SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15:

- Dev, Release and ASan/UBSan builds and focused `gameplay-pack`, `script-`,
  catalog/selection/format/login and base-catalog tests passed. New checks compare
  exact module/canonical-record hashes with Python hashlib, including UTF-8,
  SHA block boundaries and million-byte input. They cover metadata/translation/
  order/relocation invariance and code/contract/schema/limit changes.
- The C++ lifecycle check deletes source files and destroys the candidate owner,
  then executes the retained Lua bytes. Failed replacement loading preserves the
  retained candidate. Invalid declarations/paths/source encoding and aggregate
  input limits reject; shared modules are retained once. Infinite Lua source is
  inspected without execution.
- The aggregate-budget test first exposed unnecessary hashing before rejection.
  Declared source sizes now reject oversized input before hashing, with actual
  reads still bounded. Catalog checks exceeded existing timeouts during host
  load; isolated Dev and ASan reruns passed using unchanged limits.
- Installed/relocated probes, README commands and current base-pack inspection
  passed outside the checkout under a Unicode/spaces prefix. PicoSHA2 license
  bytes matched in shared/bundle paths; dynamic dependencies were system-only.
  CI configures the new and installed checks; remote jobs were not executed.
- Python lint/format, workflow parsing, Lua Git attributes, local doc targets,
  preserved source inventory/architecture hash and staged diff/whitespace checks
  passed. Source HEAD/status and all 149 C++ source/test hashes stayed unchanged.

No behavior is selected/activated by this candidate loader. Target existence,
public-contract compatibility, competing providers, activation/signature checks
and a resolved gameplay fingerprint remain **M5b2**. A local digest is not a
session/save identity; state-schema metadata does not implement persistence.
Native/default and custom help/UI comparison remains M5c. No base Lua rule,
engine subsystem, native timing or save behavior migrated. Linux, Windows,
arm64 macOS and minimum toolchains remain untested; the unrelated full suite was
not repeated.

M5b1 is complete locally. Next is **M5b2**, resolving providers against these
immutable candidates and producing the gameplay selection identity. M5b/M5
remain in progress.

## M5b2 resolved providers and typed activation, 2026-11-03

ContentSet composes the existing catalog snapshot with a qualified behavior
registry. Known replacement targets, exact public signatures, single providers
and no replacement chains are enforced independently of enabled-directory order.
Its canonical SHA-256 record includes enabled gameplay pack digests, direct
code-to-code dependency edges and every selected provider. Catalog-only nodes/
edges, text, locales, metadata and release strings are excluded; exact-version
requirements still validate. M9 must persist/compare this record for saves.

BehaviorInstance activates retained source in an independent VM and checks all
declared Lua functions through protected raw lookups without calling an export.
Public operations enforce exact primitive arity/kinds and map to the selected
Lua names. Failed activation publishes no instance; runtime/result failures and
cancellation close that instance without default fallback. Caller preflight
errors preserve it. Instances survive selection/files; host effects still need
domain transactions. The pack probe exposes explicit selection/invoke modes.
Typed JSON parsing/output is shared with the existing script probe.
[Evidence](docs/evidence/behavior-selection.md) records ownership, encoding and
failure contracts. No dependency/toolchain floor changed.

Checks on Intel macOS 26.7.1, AppleClang 21/SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15:

- The Dev build and affected Release/ASan/UBSan targets compiled. All six CTest
  entries selected by `'^behavior-|^gameplay-pack|^script-'` passed on each preset.
  They check default/custom dispatch, input-order/hash invariance, translation/
  release separation, gameplay edges, conflicts/chains, activation and exact calls.
- Lifecycle checks activate after source removal, retain instances after selection
  destruction, isolate state/cancellation, preserve a live instance after failed
  activation, reject initializer host calls, recover from caller preflight errors
  and close after wrong results. Existing VM/candidate regressions also passed.
- Installed behavior (six cases), candidate (seven cases) and script (two cases)
  probe checks passed outside the checkout under a Unicode/spaces prefix. README
  selection/invocation commands matched; formatted base catalogs resolved with no
  gameplay providers. The installed shell passed present/close. Dynamic probe
  dependencies were system-only. CI includes these checks; remote jobs were not run.
- Python lint/format, workflow parsing, local documentation targets, original
  inventory/architecture hash and staged diff/whitespace checks passed. Source
  HEAD/status and all 149 C++ source/test hashes stayed unchanged.

M5b2 is complete locally. The unrelated full suite was not repeated. These checks
establish the pack/runtime mechanism, not native help or save compatibility.

No base Lua rule, game host operation, UI callback/timing or persisted state
migrated. The app remains a static catalog preview. Linux, Windows, arm64 macOS,
minimum toolchains and remote CI execution remain untested. M5c must recover and
prove native/default and custom help through the real UI; M5 remains in progress.

## M5c1 recovered help and caption timing, 2026-11-03

Read-only Ghidra checks established the native initial-help trigger, caption
registration/update/removal arithmetic and the separate message-box path. The
expected Linux retail identity/hash, language/compiler/base, analysis state and
saved revision were reverified. [Evidence](docs/evidence/login-help.md) records
functions/instruction ranges, source comparison and limits. Button-animation
implementation, caption tests and login input match the original inventory; the
later isAnimating helper and save-error UI are excluded.

CaptionReveal retains validated target text/ICU data and one request. Explicit
durations keep the reading-pace rule out of C++. Whole-grapheme prefixes retain
ASCII float/truncation timing. Registration preserves visible text; replacement/
cancel is silent, and completion commits text/removes work before returning true.
Zero/empty/disabled, future-start and uint32 wrap contracts are explicit. The UI
target gains an i18n dependency; no new third-party library or toolchain floor.
Adapted implementation/tests retain their GPL notices, and the upstream developer
notice installs in shared/bundle license paths.

Checks on Intel macOS 26.7.1, AppleClang 21/SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15:

- The Dev build passed, as did caption/text-buffer, window lifecycle and static
  login rendering/lifecycle checks (five CTest entries). Affected Release and
  ASan/UBSan targets built; caption/text-buffer tests passed on both presets.
  Checks cover native 51-ms/6,100-ms boundaries, float-clock rounding, grapheme/
  CRLF prefixes, zero/empty/disabled requests, replacement, silent cancellation,
  rejected-input preservation, future snapshots and wrap.
- The caption contract passed outside the checkout against installed ICU/base
  catalogs under a Unicode/spaces prefix. Installed shell present/close passed.
  The source, tracked and installed shared/bundle developer notices matched byte
  for byte. Source HEAD/status and all 149 C++ source/test hashes stayed unchanged;
  every source file in the dated provenance record also matched.
- Documentation targets/anchors, original inventory/architecture hash and staged
  diff/whitespace checks passed. CI includes the new CTest entry on the configured
  GCC/MSVC/AppleClang jobs; remote execution, Linux, Windows, arm64 macOS and
  minimum toolchains remain untested. The unrelated full suite was not repeated.

M5c1 is complete locally.

No default Lua, host operation, real-window timing or message-box implementation
migrated. The existing preview remains fully revealed. M5c2 must connect native/
default and custom help through the same provider/host path in the real UI;
M5c3 supplies message boxes and response/teardown checks before M6. M5 remains
in progress. Native executable interaction and other platform coverage remain
unverified; the recovered-contract harness is not a whole-flow parity result.

## M5c2 live base/custom Lua help, 2026-11-03

The base pack is now 0.2.0 with a stateless login.help start operation. Its Lua
module owns the help string ID and 50-ms pace. `login-help-v1` binds a scoped,
plain-text reveal request; the runtime-contract tag advances to v2. C++ stages
VM start, text, layout and caption before publishing a screen adapter. Errors
never fall back to base. Close cancels VM and reveal; the selection and callback
owner have stable lifetimes. The original English/French example installs
separately and uses the same API with its own text/pace.

`--login` services the real clock/event loop while help is pending; other controls
remain static. English completion matches the existing reference frame. Localized
prefixes reshape/wrap at a fixed complete-target font role/baseline. The preview
remains fully revealed. Live smoke waits for completion/presentation before close.
[Evidence](docs/evidence/scripted-login-help.md) and the portable pack provenance
record map the native Create/Remove trigger, text, timing and stateless behavior.
Ghidra identity/hash/analysis/revision were reverified without database mutation.
No further ScummVM source was copied; the original inventory is preserved.

Checks on Intel macOS 26.7.1, AppleClang 21/SDK 26.5, CMake 3.28.4,
Ninja 1.13.2 and Python 3.15:

- The Dev build and 13 affected CTest entries passed: behavior, gameplay-pack,
  script, caption, static/live login and base catalogs. Eight affected entries
  passed on Release and ASan/UBSan: behavior selection/lifecycle, VM/caption,
  catalog login rendering, both live-help checks and base-catalog contract.
- Final focused reruns passed after ownership/prefix review. They check native
  blank/first/full frames and completion pixels, custom text/pace, whole graphemes,
  fixed baselines, scoped lookup, retained sources, failed staged start preserving
  a live frame, silent custom rules, duration overflow and owner cancellation.
  A borrowed-prefix aliasing hazard was fixed by retaining input before replacing
  layout data; the added case passed on Dev, Release and ASan/UBSan.
- Installed native-window tests passed outside the checkout under a Unicode/spaces
  prefix using synthetic resources. The frame contract also passed on native
  Cocoa/Metal. Installed base and example English/French runs completed/presented/
  closed with Linux retail resources; final base/French and asset-free shell
  checks passed after rebuilding. These are presentation/lifecycle checks, not
  direct native-executable gameplay or visual-language parity comparisons.
- Installed base script/provenance, example files and GPL text matched source.
  Python lint/format, workflow parsing, Lua LF attributes, documentation targets,
  original inventory/architecture hash and staged diff/whitespace checks passed.
  Source HEAD/status and all 149 C++ source/test hashes remained unchanged.

M5c2 is complete locally. CI includes the new/installed checks; remote jobs,
Linux, Windows, arm64 macOS and minimum toolchains remain untested. The unrelated
full suite was not repeated. The runtime/feature change has no persisted-state
migration because M9 is still pending.

M5c3 must implement the separate message-box path and response/teardown contracts
before M6. Full login input/actions, profiles, audio, saves and missions have not
migrated here. M5 remains in progress; frame/clock checks do not establish native
interactive parity or full language support. Other platform execution remains
unverified.

## M5c3 message boxes, 2026-11-03

Added one owned Close/YesNo mechanism, ready for M6 screen dispatch. It paints
without dimming, blocks passive mouse hits, preserves inclusive release-position
routing and cancels reveal on teardown. Supplied responses replace dismissal and
may close/replace/destroy their owner; dispatch retains the callable without
accessing the owner after invocation. Labels/tooltips use existing catalog IDs.
Localized/custom text shares measured TextBox preparation with CatalogLogin,
retaining complete-target metrics while revealing whole graphemes. No artificial
help modal, Lua operation, profile rule or dependency/version change was added.

[Evidence](docs/evidence/message-boxes.md) records the live Linux reference
identity, drawing/input/removal functions and x87 truncation check. The
[source record](docs/source-revisions/2026-11-03-message-boxes.json) compares five
consulted files against the initial inventory; save-error and editing/reset
additions are excluded. The original inventory is preserved.

Checks performed on Intel macOS with AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Configured/built Dev, Release and ASan/UBSan with the shared presets and
  populated, disconnected dependencies. No compiler warnings were reported.
- Dev CTest entries passed for caption reveal, pseudo-locale, catalog login
  rendering, live help, message boxes and the base-catalog contract. Release
  and ASan/UBSan passed the four caption/static-login/live-help/message-box entries.
  Final `ctest --preset dev -R '^message-box-contract$'` reruns passed, also
  selecting `release` and `asan`, after truncation/clip review. CMake/CTest commands
  used `uv run --no-project --with cmake==3.28.4`. The unrelated full suite was not
  repeated.
- The new contract checks passive input/pixels, native geometry/gradient samples,
  first/full caption frames, state palettes, inclusive edges/no capture, hard-break
  byte loss/space wrapping, translated labels, grapheme timing, rejected opens,
  response errors, callback replacement/destruction and full/partial clipping.
  CTest uses dummy/software; final native runs also passed on Cocoa/Metal.
- Installed under `/tmp/hacker élite M5c3 install` and ran outside the checkout.
  The installed shell passed its close lifecycle check. The contract passed with
  installed ICU/base catalogs on Cocoa/Metal, using original synthetic fonts.
  Both installed native-window base/custom login-help tests passed. Final install,
  shell and installed-data message-box checks passed after rebuilding.
- Python lint/format, documentation targets, original inventory/import hash and
  staged diff/whitespace review passed. Source HEAD/status and all 149 C++/test
  hashes remained unchanged. No retail assets were added.

M5c3 and M5 are complete locally within this acceptance boundary. All 45 CTest
entries, including the new contract, are configured for CI; remote jobs, Linux,
Windows, arm64 macOS and minimum toolchains remain unexecuted. Tests call the
pointer mechanism directly and render in an SDL window; SDL input integration,
underlying keyboard/highlight handling, tooltip animation and click sound remain
later work. There is no native-executable interactive or arbitrary-language parity
claim. Retirement/profile policy, saves and missions remain unimplemented.

Next: **M6a**, general control dispatch and real SDL pointer routing, reusing this
message-box owner and retaining its response/teardown checks. Keep profile and
retirement policy in M7 and define new Lua APIs only with their recovered use case.

## M6a shared pointer controls, 2026-11-03

Live `--login` now registers the native 17 controls and routes SDL mouse events
through one ButtonManager shared with MessageBox. Native English gains independent
icon/label selection, hover/click images and field outlines. Localized controls
follow existing measured regions. Static preview still needs only normal images;
live startup reports missing/corrupt state images. Window close stops further
pointer dispatch. No keyboard editor, tooltip animation, action rule or Lua API
was added; base/custom `login.help` still uses the selected provider.

[Evidence](docs/evidence/login-pointer.md) records the verified Linux reference,
registration/hit/draw/release rules, callback ownership and SDL coordinate guidance.
Native setcallbacks/GciMainLoop prove hover still updates during dragging.
[The source record](docs/source-revisions/2026-11-03-login-pointer.json) preserves
the initial inventory and excludes later editing/reset, save-error and policy code.

Validation on Intel macOS, AppleClang 21 and CMake 3.28.4:

- Shared Dev/Release/ASan presets configured and built with populated, disconnected
  dependencies. CMake/CTest commands used `uv run --no-project --with cmake==3.28.4`.
  The six affected entries passed across these presets: `login-rendering`,
  `catalog-login-rendering`, `login-help-contract`, `login-help-window`,
  `login-pointer-contract`, `message-box-contract`. Final pointer/message reruns
  passed on all three after registration/panel-removal review. An initial panel
  assertion failed; final reruns verify that removed panels no longer paint.
- Checks cover order/overlap, duplicate IDs, inclusive/zero-size edges, passive hits,
  drag/release state, mutable callbacks, removal/replacement/owner destruction,
  rollback and stale registration teardown. Queued SDL events check resizing,
  letterboxing, negative fractions, foreign-window/right-button rejection, state
  image/field RGB pixels, shared message-box blocking and pseudo-locale hit regions.
- The final native-window pointer and message contracts passed on Cocoa/Metal.
  Opaque image readback alpha differs between Metal/software; the new image-state
  check tests RGB rather than assuming a window framebuffer alpha format.
- Installed under `/tmp/hacker élite M6a install` and executed outside the checkout.
  Installed-data native contracts, asset-free shell and all three live-help tests
  passed: base/custom/pseudo help, errors, and missing-state failure versus
  normal-image-only preview. A live installed login with Linux retail resources
  also completed/presented/closed. Final `window-lifecycle` checks passed on all
  three presets after the close-dispatch guard; the installed shell and retail
  login lifecycle passed again. No retail assets are tracked.
- Python lint/format, documentation links, original inventory/import checksum and
  staged diff/whitespace checks passed. The source checkout's clean HEAD/status
  and all 149 C++/test hashes were unchanged.

M6a is complete locally; M6 remains in progress. All 46 CTest entries are configured
for CI, but remote jobs, Linux, Windows, arm64 macOS and minimum toolchains remain
unexecuted. The unrelated full suite was not repeated. Queued window events and
installed lifecycle checks do not prove OS input injection or native interactive
parity. Keyboard/IME, tooltip presentation, game actions and profiles remain later
work. Next: **M6b**, Unicode editing/focus through SDL, with native key ordering and
explicit extensions for Unicode input.

## M6b1 committed field input, 2026-11-03

Live Name/Code fields now accept committed UTF-8 through SDL text events, with
hover/Tab focus, whole-grapheme Backspace, Escape clearing and masked Code drawing.
Return/keypad Enter uses the retained Proceed callback, which remains unbound in
the application. Edits prepare coverage/layout before publishing; rejection keeps
the old value/frame and returns a technical diagnostic without logging entered
text. Long values clip rather than acquire a pixel-width input limit. Reference
ASCII retains native wrapping/baselines; Unicode/localized fields use an unwrapped
measured line. Programmatic updates use LoginInput::replace.

[Evidence](docs/evidence/login-input.md) records the live Linux reference identity,
editable registration, keyboard ordering, field drawing and explicit Unicode
extensions. [The source record](docs/source-revisions/2026-11-03-login-input.json)
compares five consulted files with the initial inventory. Later reset/text-limit
source changes remain excluded. No Lua API, rule, runtime tag, dependency or pack
version changes were needed.

Checks on Intel macOS with AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Shared Dev/Release/ASan presets configured and built with populated, disconnected
  dependencies. CMake/CTest used `uv run --no-project --with cmake==3.28.4`.
  Eight affected CTest entries passed across these presets: `window-lifecycle`,
  `text-buffer-contract`, `catalog-login-rendering`, `login-help-contract`,
  `login-help-window`, `login-input-contract`, `login-pointer-contract` and
  `message-box-contract`. Final input/lifecycle reruns passed on all three after
  the rendering-limit/preflight review. The unrelated full suite was not repeated.
- Synthetic input checks cover registration/removal, key/text separation,
  combining commits, grapheme deletion/masks, native clipped pixels, exact rendering
  byte ceiling, rejection rollback, modal keyboard routing, focus/foreign-window
  rejection, resize coordinates and callback destruction. CTest uses dummy video
  and software rendering; the final installed-data input contract also passed on
  Cocoa/Metal outside the checkout.
- Installed under `/tmp/hacker élite M6b1 install`. Outside the checkout, all three
  native-window live-help tests passed with installed ICU/base content, including
  custom/pseudo help and failure paths. The installed asset-free shell and live
  login using Linux retail resources presented and closed successfully. Installed
  NOTICE matched its source. These are lifecycle checks, not gameplay acceptance.
- Source HEAD/status and all 149 captured C++/test hashes remained unchanged.
  Documentation links, original inventory/import checksum and staged whitespace/
  diff review passed. No retail assets were added.

M6b1 is complete locally; M6b and M6 remain in progress. All 47 CTest entries are
configured for CI, but remote jobs, Linux, Windows, arm64 macOS and minimum
toolchains remain unexecuted. Queued SDL text events do not establish OS keyboard
injection, live IME or native interactive parity. Rejection feedback is not yet
visible. Composition, caret and exact IME positioning remain **M6b2**, the next
slice before tooltip/actions, profiles or saved state.

## M6b2 composition and caret, 2026-11-03

Live login now draws staged IME preedit, cluster underlines/selection marks and a
caret without publishing the preview as a field value. Code masks preedit too.
Scalar selection offsets convert through UTF-8/grapheme and shaped-cluster
boundaries, including combining text, ligatures and RTL runs. Candidate anchors
use those same edges in window coordinates. Escape cancels composition first;
Tab/focus changes/removal also cancel. Return stays with an active IME instead
of invoking Proceed. Committed editing still appends at the logical end.

ButtonManager retains the native whole-second cursor deadline. Reference Name
uses an appended temporary underscore before wrapping; Unicode Name uses a
vertical caret, while Code does not blink. The event loop keeps redrawing while
Name is eligible. Rejections preserve the value and request a shared Close box
with two authored catalog strings, without entered values or diagnostics.
No game rule, Lua API, dependency, runtime tag, pack version or saved schema changes.

[Evidence](docs/evidence/login-composition.md) records live Linux identity,
re-decompiled Name/Code paths, signed cursor-clock disassembly and deliberate IME
extensions. The [source record](docs/source-revisions/2026-11-03-login-composition.json)
preserves the initial inventory and excludes later reset/text-limit additions.
Official SDL composition, candidate-area, cancellation and IME-UI hint guidance
was checked against the pinned 3.4.18 headers. Live login advertises composition
rendering before SDL initialization; native components own candidate lists.

Validation on Intel macOS with AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Configured/built the shared Dev/Release/ASan presets with populated, disconnected
  dependencies. CMake/CTest used `uv run --no-project --with cmake==3.28.4`.
  Ten affected entries passed on all three: window lifecycle, text buffer,
  pseudo-locale, catalog login rendering, help contract/window, input, pointer,
  message boxes and base catalog. The unrelated full suite was not repeated.
- A new pixel assertion reproduced a zero-length ligature-selection defect.
  After fixing it and retaining the preceding logical edge across invisible bidi
  runs, final input/lifecycle rebuilds and reruns passed on all three presets.
  Existing byte-limit, masked-value, focus and callback-destruction checks remain.
  New checks cover blink timing/pixels, composition commit/cancel, scalar/RTL
  positions, selection marks, masked secret preedit, candidate resize coordinates
  and English/pseudo rejection boxes with original synthetic fonts.
- Installed under `/tmp/hacker élite M6b2 install` and ran outside the checkout.
  The final input contract passed on Cocoa/Metal with installed ICU/base catalogs.
  All three native-window live-help tests passed, including custom/pseudo content
  and failure paths. The asset-free shell and a live login using Linux retail
  resources presented and closed. Installed catalogs, input provenance and NOTICE
  matched their sources. These lifecycle checks do not prove gameplay acceptance.
- Source HEAD/status and all 149 captured file hashes remained unchanged; the
  retail executable hash matched imported Ghidra metadata. Documentation targets,
  provenance/original inventory, architecture checksum and staged diff/whitespace
  checks passed. No retail resources were added.

M6b2 and M6b are complete locally within this queued-event/rendering boundary.
All 47 CTest entries remain configured for CI. Remote CI, Linux, Windows, arm64
macOS and minimum toolchains remain unexecuted. Tests do not establish OS keyboard
injection, interactive candidate selection across platform IMEs, arbitrary-language
coverage or native interactive parity. Long fields clip without scrolling;
committed selection/navigation/clipboard commands remain absent as in native.
Next: **M6c**, tooltip timing/presentation followed by selected-provider actions.
Profile/retirement policy stays in M7; no game action was bound in this slice.

## M6c1 shared tooltips, 2026-11-03

Live login and message boxes now share one lazy tooltip owned by ButtonManager.
Repeated requests retain their reveal; one space clears immediately, while empty
text preserves the visible prefix. Passive hits and Tab do not request another
tooltip. Removing a source leaves copied text alive; target removal/clear cancels
by identity. Explicit requests update the manager's reported request as well as
the bar. English retains native placement, clipping and wrapping; localized text
grows upward using measured full-target geometry and whole-grapheme reveal.

TooltipView owns textures separately and draws after the scene clear, before
foreground controls. TextBox preparation and legacy wrapping now belong to the
shared UI library. Paragraph layout remains independent of UI. No action rule,
new string, Lua feature, dependency version, runtime tag, pack version or saved
schema changes. Initial base/custom help still uses its selected provider.

[Evidence](docs/evidence/tooltips.md) records the reverified Linux reference,
tooltip/cache callback, hover/outside dispatch, default pace, background and back
stacking. The [source record](docs/source-revisions/2026-11-03-tooltips.json)
compares five inputs against the original inventory. Later reset/text-limit code
and the source's generic animation queue remain excluded.

Validation on Intel macOS with AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Shared Dev/Release/ASan presets configured/built with populated, disconnected
  dependencies. CMake/CTest used `uv run --no-project --with cmake==3.28.4`.
  Thirteen affected entries passed on all three: `window-lifecycle`,
  `text-rendering`, `login-rendering`, `unicode-rendering`, `pseudo-locale-contract`,
  `catalog-login-rendering`, `caption-reveal-contract`, `login-help-contract`,
  `login-help-window`, `tooltip-contract`, `login-input-contract`,
  `login-pointer-contract` and `message-box-contract`. The unrelated full suite
  was not repeated. Link ordering was adjusted for the UI/layout dependency;
  final build logs reported no compiler/linker warnings.
- The tooltip contract checks 50/51-ms boundaries, equal/empty/space requests,
  same-batch replacement, passive hits, Tab, source/target/stale removal, clear/
  recreation, disabled completion, native pixels, overflow and partial clip state.
  Localized cases check selected catalog text, stable full-target geometry,
  grapheme prefixes, failed replacement rollback and foreground stacking. Final
  checks also route queued SDL hover and message-box teardown through the shared
  manager. Synthetic fixtures contain no retail assets.
- After unifying explicit requests with the reported request state, final
  tooltip/input/pointer/message-box/lifecycle rebuilds and reruns passed on all
  three presets. No runtime strings or policy changes were needed for that fix.
- Installed under `/tmp/hacker élite M6c1 install` and ran outside the checkout.
  Final Cocoa/Metal tooltip checks passed with installed ICU/base catalogs, as
  did all three native-window base/custom/pseudo help tests. The installed
  asset-free shell and live login with Linux retail resources presented and
  closed. Installed NOTICE matched its source. These are lifecycle checks,
  not gameplay acceptance.
- Source HEAD/status and all 149 captured file hashes remained unchanged. The
  retail executable hash matched imported Ghidra metadata. Documentation links,
  original inventory/architecture checksum, provenance and staged diff/whitespace
  checks passed. No retail assets were added.

M6c1 is complete locally. All 48 CTest entries are configured for CI, but remote
CI, Linux, Windows, arm64 macOS and minimum toolchains remain unexecuted. These
checks do not prove OS mouse injection, native interactive parity, audio or
readable coverage for every language. M6c/M6 remain in progress. Next: **M6c2**,
selected-provider login actions and explicit host/result contracts. Profile/
retirement policy stays in M7 and New User flow in M8.

## M6c2a selected login Exit, 2026-11-03

Exit icon/label now share the selected `org.hackerelite.base:login.exit` instance.
The default Lua rule requests immediate close. C++ stages close or one scoped
catalog message until `activate` returns a single nil; no request suppresses Exit.
Callbacks hold weak state, so cancellation, failed construction and stale owner
teardown preserve replacement bindings. The event loop stops before another
queued input after accepted close, then cancels help and releases owners through
RAII. No Name/Code values enter the Exit context.

Runtime script errors discard requests, disable the context and show fixed
catalog-owned feedback while leaving login usable. Technical diagnostics log
once; they are not interpolated into UI text. Cancellation produces no error box.
Startup contract failures still fail explicitly. Live smoke mode exercises two
queued Exit releases; custom suppression/message paths later close through the
ordinary window event. Runtime failure makes smoke report status 1 after feedback.

Base `0.3.0` adds `login-exit-v1`; runtime contract advances to
`org.hackerelite.lua-5.5.1.v3` for the added host surface. Lua/numeric patches and
script API version 1 stay unchanged. Existing help example/fixtures now depend
on base `0.3.0`; external exact `0.2.0` dependencies need updating. Fingerprints
change; no saved schema is introduced. The installed English/French reminder
example replaces first-click close with its own message, then closes on a later
click after dismissal. Common action-error strings are authored standalone text.

[Evidence](docs/evidence/login-exit.md) records native Create/ExitGameClick/Close,
neighboring destination dependencies, ownership, staging and pack mappings.
[Source provenance](docs/source-revisions/2026-11-03-login-exit.json) compares three
inputs against the initial inventory. Later save-aware controller behavior is
excluded from this login-only slice. Proceed/New User/Options/retirement remain
later actions, with profile/onboarding destinations in M7/M8.

Checks on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Configured/built shared Dev/Release/ASan presets using populated, disconnected
  dependencies and `uv run --no-project --with cmake==3.28.4`. After the final
  runtime-error handling change, all 50 Dev CTest entries passed. Release and
  ASan/UBSan passed 17 affected script/pack/selection, lifecycle and login UI
  entries. Build logs reported no compiler/linker warnings.
- Final `login-exit-contract`/`login-exit-window` reruns passed on all three presets
  after adding persistent pseudo-locale failure coverage. The window driver runs
  six cases. Owner/window checks cover native icon/label routing, early dispatch
  stop, custom suppression without fallback, staged rollback, scoped strings,
  budget/cancellation, dead/stale callbacks, retained Lua state and error-dialog
  rendering/dismissal back to the original frame.
- The first focused run caught missing explicit nil returns; new rules/fixtures
  were corrected without relaxing the ABI. Review also caught runtime errors
  reaching the fatal handler; final checks verify live-screen recovery instead.
- New Python driver lint and formatting passed. Existing version-only helpers
  remain formatted; their four pre-existing import/subprocess lint findings match
  HEAD and were kept outside this behavior change.
- Installed under `/tmp/hacker élite M6c2a install` and ran outside the checkout.
  Cocoa/Metal passed the Exit owner contract and all six application cases,
  including pseudo-locale error feedback. Installed English/French reminder
  packs, asset-free shell and Linux-retail login/Exit lifecycle checks passed.
  The retail command was corrected from `linux` to the documented
  `windows-linux` variant. Installed example license, Exit provenance and NOTICE
  matched their sources. These checks establish lifecycle, not gameplay parity.
- Source HEAD/status and all 149 captured hashes remained unchanged; the retail
  executable hash matched the imported Ghidra metadata. Documentation links,
  original inventory/architecture checksum, JSON and staged diff/whitespace
  checks passed. No retail assets were added.

M6c2a is complete locally; M6c/M6 remain in progress. All 50 CTest entries are
configured for CI, but remote jobs, Linux, Windows, arm64 macOS and minimum
toolchains remain unexecuted. Tests do not establish OS input injection, native
interactive parity, gameplay save-before-exit or audio shutdown. Next: **M6c2b**,
remaining selected-provider navigation/request contracts. Profile/retirement and
onboarding policy stay in M7/M8.

## M6c2b selected login navigation, 2026-11-03

Proceed/Return, New User and Options now use independent selected Lua providers.
Proceed owns full UTF-8 Name and never exposes Code. The default rules request
their respective destinations without checking credentials or empty Name.
Custom rules may suppress a request, change requested Name or show scoped catalog
text. Invalid UTF-8/NUL requests fail rather than truncating names. Each call
publishes at most one effect after a successful nil return; failed/cancelled
calls discard staged work. New User clears the tooltip only on commit.

LoginActions initializes all modules before publishing bindings. Weak callbacks
preserve replacement owners. Runtime failure disables only that action and shows
common catalog feedback; automatic logs contain provider identity because script
diagnostics can echo Name. Pending requests own their data, replace one slot and
are consumed after dispatch. The temporary destination consumer shows authored
unavailable feedback and leaves login usable. It performs no profile I/O,
first-time mutation, scheduling or music operation.

Base `0.4.0` adds `login-navigation-v1`; runtime contract is v4. Lua release/numeric
patches and script API 1 stay unchanged. Gameplay fingerprints change, with no
saved schema. Existing examples/fixtures now pin base `0.4.0`; external exact
older pins require an update. The pack guide records the exports, host scoping,
result/staging contracts and a deliberately different custom Name rule.

[Native evidence](docs/evidence/login-navigation.md) records reverified
Create/Return/Proceed/NewGame/Options, binary identity and destination ordering.
[Source review](docs/source-revisions/2026-11-03-login-navigation.json) compares
four inputs with the original inventory. Later controller/session policies remain
excluded. M6 is complete locally for input/animation/action requests; profile,
retirement, actual destination flows and other-platform execution remain pending.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Full Dev CTest passed all 51 entries after the navigation/error contracts were
  implemented. The focused navigation check covers owned Name, ignored Code,
  request consumption/replacement, icon/label bindings, Return under a message
  box, scoped custom text, suppression and custom Name policy. Failure cases
  cover staged load/message rollback, bad result, missing feature, early/late
  module errors, wrong host, invalid UTF-8/NUL, budgets, cancellation and stale
  callbacks. A failed provider leaves other actions usable.
- Installed under `/tmp/hacker élite M6c2b install` and ran outside the checkout.
  Six Exit and three base/custom/pseudo help application cases passed on
  Cocoa/Metal, along with shell/retail login/Exit lifecycle. Installed navigation
  provenance and NOTICE matched their sources.
- Release and ASan/UBSan each passed 18 affected pack/script/behavior, login/help/
  Exit/navigation, control/message/tooltip and lifecycle entries. Shared presets
  used populated, disconnected dependencies and
  `uv run --no-project --with cmake==3.28.4`. Build logs had no compiler/linker
  warnings. No dependency release or toolchain floor changed.
- Review added queued SDL mouse/Return routing and checked missing-request
  assertions. Final `login-actions-contract` rebuilds/reruns passed Dev, Release
  and ASan/UBSan. The final contract also passed on Cocoa/Metal with installed
  ICU/base data, presenting custom and English/pseudo unavailable feedback.
  These test-only additions did not change application behavior.
- Python lint passed for the new driver and version-only Exit driver; formatting
  passed for all five touched Python files. The three older helpers retain their
  existing unrelated lint findings. Source HEAD/status and all 149 captured
  hashes remained unchanged. The native executable hash matched imported Ghidra
  metadata. Documentation links, JSON, original inventory/architecture checksum
  and staged diff/whitespace checks passed. No retail assets were added.

Next: **M7a**, profile storage/roster contracts with disposable data. Options
remains explicitly unsupported, as in the source controller. These checks do not
establish OS input injection, gameplay/native interactive parity or other-platform
execution. Remote CI, Linux, Windows, arm64 macOS and minimum toolchains remain
unexecuted.

## M7a1 read-only profile discovery, 2026-11-03

ProfileDirectory now scans an explicitly selected active directory into owned
filename/name values. It preserves host order and native first-lowercase-`.usr`
matching, including backup suffixes, duplicate/empty names and non-file entries.
Every call scans again. Errors return no partial roster. It does not create a
directory, inspect HOME, open profile contents or write data. No ScummVM target
prefix is stripped and no original data is imported.

The installed profile probe emits readable UTF-8 or null, plus complete hex bytes.
The library has no JSON/SDL/ICU/asset/script dependency; its probe adapter uses
the existing JSON pin. Filename interpretation/I/O stays in C++; the next roster
slice will expose a snapshot and checked caption operations to selected Lua.
No pack/runtime version, host feature, catalog or saved schema changes.

[Evidence](docs/evidence/profile-discovery.md) records reverified native List/
Set/CreateExistingGames/UserNameClick and deliberate error/byte boundaries.
[Source review](docs/source-revisions/2026-11-03-profile-discovery.json) compares
three inputs with the original inventory. Codecs, retirement and roster UI remain
excluded. PLAN now splits M7 discovery, roster/selection, retirement and supported
load/error contracts; M7 remains in progress.

Checks on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Shared Dev/Release/ASan presets configured/built with populated, disconnected
  dependencies using `uv run --no-project --with cmake==3.28.4`. Each passed
  `profile-directory-contract`, `profile-directory-probe` and `window-lifecycle`.
  The new isolated library does not change application or pack behavior; the
  unrelated full suite was not repeated. Final builds had no compiler/linker
  warnings. No dependency release or minimum toolchain changed.
- Directory checks cover fresh scans, owned snapshots and missing-root recovery.
  Probe cases cover exact marker/case behavior, order, duplicate/empty/Unicode
  names, opaque contents, no recursion, directories, broken links and mode-locked
  files. File hashes/mtime stayed unchanged. The first run exposed APFS refusing
  an invalid UTF-8 filename at creation. That filesystem case now skips explicitly
  here; direct invalid-byte JSON serialization passes. Four of five probe cases
  execute locally, with the raw-filename case configured for capable hosts.
- Final profile contract/probe reruns passed all three presets after adding active
  directory permission denial and explicit UTF-8 subprocess decoding. Expected
  names use fixed native examples. Python lint/format checks passed.
- Installed under `/tmp/hacker élite M7a1 install` and ran outside the checkout.
  The exact added CI profile-probe block passed locally, with usage/status checks
  and installed native-window shell lifecycle. Installed NOTICE matched source.
  Workflow YAML and embedded Python syntax passed. All 53 CTest entries and the
  installed probe checks are configured for the existing three CI platforms;
  remote jobs were not run.
- Source HEAD/status and all 149 captured hashes remained unchanged; the retail
  executable hash matched imported Ghidra metadata. Documentation links, JSON,
  original inventory/architecture checksum and staged diff/whitespace checks
  passed. No retail profiles or assets were added or changed.

Next: **M7a2**, roster rows and selected-policy caption changes. Storage mutation,
retirement, profile decoding/resume, UI rendering and concurrent-scan behavior
remain outside this slice. Linux, Windows, arm64 macOS, remote CI and minimum
toolchain execution remain unverified.

## M7a2a owned field captions, 2026-11-03

LoginInput now prepares Name/Code caption requests through CaptionReveal. A
retained unique FieldCaptions guard owns their shared state; input observes it
weakly. Replacement/cancellation/destruction and removed field identities stop
their own work without touching newer owners. Both full targets validate before
pending work changes. Scheduling leaves current values/focus intact until update.

Queued input precedes caption updates. Typing changes the live prefix without
cancelling reveal; the next update can overwrite it. Proceed snapshots that live
value. Empty targets never write, finished work stops overwriting, and Name/Code
can finish independently. Late prefix/layout rejection cancels the pair, preserves
both visible values and uses existing input feedback. New requests/prefix writes
discard affected IME preedit without forcing focus. Unicode reveal/masks use
graphemes. Pace is caller-supplied; no default Name/PASSWORD rule is added in C++.

[Evidence](docs/evidence/field-captions.md) records reverified selection,
registration, update, keyboard setter and Proceed anchors. Disassembly confirms
the caption float product and x87 truncation. The
[source record](docs/source-revisions/2026-11-03-field-captions.json) compares four
inputs with the initial inventory; no general animation queue is imported.
PLAN splits the recovered prefix dependency into M7a2a mechanism and M7a2b
roster/selected-policy binding. No Lua surface, pack/runtime version, catalog,
dependency or saved schema changes.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Configured/built shared Dev/Release/ASan presets with populated, disconnected
  dependencies and `uv run --no-project --with cmake==3.28.4`. Each passed 13
  affected entries: `window-lifecycle`, `caption-reveal-contract`,
  `catalog-login-rendering`, `login-help-contract`, `login-help-window`,
  `field-captions-contract`, `login-actions-contract`, `login-exit-contract`,
  `login-exit-window`, `tooltip-contract`, `login-input-contract`,
  `login-pointer-contract` and `message-box-contract`. The unrelated full suite
  was not repeated. Final build logs had no compiler/linker warnings.
- The new contract checks 50/51-ms prefixes, current-value/focus preservation,
  live edited Proceed requests, independent completion, zero/empty/disabled
  timing, replacement/cancellation, failed-target rollback, stale/dead owners,
  removed/recreated fields, IME clearing, grapheme masks and SDL-rendered prefixes.
  A final test-only addition rejects Code's localized layout after Name prepares,
  verifying neither value publishes and existing feedback appears. Final field
  rebuild/reruns passed all three presets.
- Installed under `/tmp/hacker élite M7a2a install`. Final field and existing
  Unicode input contracts passed on Cocoa/Metal with installed ICU/base data.
  Installed asset-free shell and retail-resource login/Exit lifecycle passed
  outside the checkout. NOTICE matched source. These remain lifecycle checks.
- Source HEAD/status and all 149 captured hashes remained unchanged. The retail
  executable hash matched imported Ghidra metadata. Documentation links, JSON,
  original inventory/architecture checksum and staged diff/whitespace checks
  passed. No retail data was added. All 54 CTest entries are configured for CI;
  remote jobs were not executed.

M7 remains in progress. Next: **M7a2b**, ordered roster rows and selected Lua
selection using this guarded mechanism. Roster triggers, profile loading/
retirement, legacy filename conversion and complete language/font coverage remain
pending. The checks use controlled clocks/queued SDL input; they do not prove OS
input injection, native interactive parity, faster-animation settings, Linux,
Windows, arm64 macOS, remote CI or minimum-toolchain execution.

## M7a2b ordered roster and selected agent rule, 2026-11-03

Live login now accepts one explicit `--profiles ACTIVE_DIRECTORY`, scans names
without opening contents and registers ordered numeric rows. Empty/duplicate
names and native geometry/wrapping remain intact. Filename identity stays separate
from displayed text. Without the option, no directory is inferred or created.
Invalid UTF-8, missing glyphs or scan failure clear rows with fixed catalog
feedback; later refresh can recover without resetting the selected VM or accepted
animation. There is no guessed legacy conversion or partial omission.

LoginRoster owns weak callback identities, its VM and accepted field guard;
destruction/cancellation removes its rows and stops its own work. The view clips
text/background/borders and restores prior clipping. Converted SDL events outside
an enabled logical canvas cannot select invisible rows in letterbox bars; release
still clears pressed state and motion clears hover/tooltips. This fixes the long
roster case found during final input review, using the pinned SDL 3.4.18 APIs and
official conversion/logical-presentation guidance.

Base `0.5.0` adds selected `login.select-agent`/`login-roster-v1`. Default Lua owns
Name/PASSWORD/50-ms choices. Custom providers use the same `select(string) -> nil`
contract and scoped `animate_fields`/`show_message` operations, with zero or one
effect staged until successful return. Failure discards new work, disables the
context and shows common feedback without fallback or entered-value logging.
Earlier accepted animation survives a later suppressed/failed invocation. The
English/French example and project license install for directory sharing. Existing
examples/fixtures now pin base `0.5.0`; runtime contract advances to v5, with
unchanged Lua/numeric patches, API 1, dependencies and toolchain floors.

[Evidence](docs/evidence/login-roster.md) records reverified Ghidra identity,
CreateExistingGames/UserNameClick/textbutton_draw anchors and the policy/mechanism/
text mapping. Manager doctor still reports its basename/path mismatch; exact-path
MCP queries verified the correct program. The
[source record](docs/source-revisions/2026-11-03-login-roster.json) compares four
inputs with the original inventory. No profile codecs or retirement are imported.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Before the boundary fix, full Dev passed 56/56 and affected Release/ASan each
  passed 23/23. After it, the focused five Dev input/roster/tooltip entries passed.
  Final Dev/Release/ASan each passed 23/23 via `ctest --preset PRESET -R PATTERN`
  after `cmake --build --preset PRESET --parallel 2`. The selection covered
  profile-directory contract/probe; behavior selection/lifecycle; gameplay-pack
  probe/contract; script probe/program; window lifecycle; catalog-login rendering;
  login help/Exit/roster contract/window; login-actions, field-captions, tooltip,
  login-input, login-pointer, message-box and base-catalog contracts. Final builds
  had no compiler/linker warnings. Unaffected Dev entries were not repeated.
- The contract checks default Lua choices, ordered/empty/duplicate rows, rendered
  text/hover/clipping, message blocking, refresh, frozen scripts, transient VM
  state, cancellation/stale owners, staging rollback and prior accepted effects.
  Scan/encoding/glyph/module/feature/scope/budget/result/field failures are explicit.
  A 20-row resized letterbox regression covers invisible rows and state clearing.
  The first localized fixture run failed for missing Arabic glyphs; supplying the
  explicit existing synthetic Arabic-capable fallback fixed the fixture while
  preserving the missing-glyph negative case. Synthetic RTL checks prove geometry
  and exact Name preservation, not readable typography.
- Installed under `/tmp/hacker élite M7a2b install`, then ran outside the checkout.
  The final roster contract passed on Cocoa/Metal using installed ICU/base data;
  seven real app cases passed there and again through the added installed CI block
  with dummy/software. Actual installed English/French example message lifecycles,
  asset-free shell and retail-resource login/Exit passed. Opaque disposable profile
  bytes/files were unchanged. Installed NOTICE, roster provenance and example
  COPYING matched source.
- Source HEAD/status and 149 captured hashes remained unchanged. The retail
  executable hash matched Ghidra metadata. All staged JSON parsed; workflow YAML
  and embedded Python parsed; the new/affected action drivers passed Ruff and
  the new driver passed its format check. All 770 documentation targets and the
  original inventory/architecture checksum passed. The complete staged diff,
  staged/working byte equality and whitespace checks passed.

M7 remains in progress. Next: **M7b**, recover retirement confirmation/current-Name
reread and raw-copy/remove ordering, then implement default/custom dispatch with
disposable storage and failure checks. No check proves profile decoding/loading,
retirement, native interactive parity, OS input injection, arbitrary legacy
encodings or complete font/language coverage. Linux, Windows, arm64 macOS, remote
CI and minimum-toolchain execution remain unverified; 56 entries are configured
in CI. No retail assets or personal profiles were added or changed.

## M7b1 checked retirement storage, 2026-11-03

ProfileRetirement owns explicit absolute active/retired directory selections and
copies opaque bytes before removal. Existing session slots copy first; optional
companion copy precedes required profile copy. Only required-copy success permits
companion/profile removal, and profile removal gates session cleanup. Structured
stage/error results contain no entered names. Existing retired files overwrite;
required-copy failure preserves active bytes. Partial destinations/earlier copies
can remain, with no multi-file rollback or crash-durability guarantee.

Names/roots/aliases validate before writes. Per-file copy/removal refuses
nonregular entries; multiply-linked destinations cannot overwrite external data.
Portable name restrictions are explicit and stricter than discovery. Source
opens precede destination truncation; size, read/write and close results are
checked through bounded standard streams. Both directories must already exist;
nested retired directories work. No HOME, assets, codec or save-backend dependency
is added. Storage must be quiescent during the synchronous operation.

[Evidence](docs/evidence/profile-retirement.md) records current Ghidra identity
and RetireAgentClick/RetireAgentMsgboxClick/RetireGame/CopyFilePlain/RemoveFile
anchors. The native companion/profile sequence is distinguished from ScummVM's
session-slot protection and standalone checked-I/O/identity guards. The
[source record](docs/source-revisions/2026-11-03-profile-retirement.json) reviews
Profiles/login and storage tests. Doctor retains the known basename/path mismatch;
exact-path MCP queries verified the correct analyzed program without mutation.

PLAN splits M7b1 storage from M7b2 selected Lua confirmation/response and roster
refresh. Fixed bundle/deletion gates belong to C++ integrity; prompt membership,
text and when to attempt/refresh remain selected policy. No active Retire callback,
Lua surface, catalog, pack/runtime version, dependency, toolchain or saved schema
changes. M7b remains incomplete until its UI/default/custom acceptance passes.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Built Dev/Release/ASan with `cmake --build --preset PRESET --parallel 2` through
  pinned CMake/uv. Each passed seven entries selected by
  `ctest --preset PRESET -R 'profile-retirement-contract|profile-directory|window-lifecycle|login-roster|field-captions-contract'`.
  Final build logs had no compiler/linker warnings. The unrelated full suite was
  not repeated; CI now configures 57 entries, with remote jobs not executed.
- The new contract driver passed all 19 real-file cases without skips locally,
  including multi-buffer/compression-like bytes, overwrite truncation, empty
  files, Unicode paths, optional/required/session failures, no creation, same-root
  and cross-role hardlinks, unrelated hardlink targets, symlinks and invalid names.
  POSIX permission/write-limit cases verified unreadable sources, deletion denial
  and buffered/bulk write failure without active-data loss. Platform/privilege
  skips are explicit in the driver. These checks do not force an independent
  close-only error or post-profile session-unlink failure.
- The Dev contract also passed from `/tmp` outside the checkout. Installed under
  `/tmp/hacker élite M7b1 install`; native Cocoa/Metal asset-free shell and
  retail-resource login/Exit lifecycles passed there. Installed NOTICE copies
  matched. These app checks are regressions; retirement is not yet bound there.
- Source HEAD/status and 149 captured hashes remained unchanged. The retail
  executable hash matched Ghidra metadata. All 783 documentation targets, original
  inventory/architecture checksum, staged JSON, new-driver Ruff/format and
  complete staged-diff/whitespace checks passed.

Next: **M7b2**, selected retirement confirmation/response, current-Name reread,
disposable storage binding and roster refresh with existing qualified catalogs.
Profile decoding/loading, interactive native parity, concurrent writers and crash
recovery remain unverified. Linux, Windows, arm64 macOS, remote CI and minimum
compiler execution were not tested. No personal profiles or retail data changed.

## M7b2 selected retirement flow, 2026-11-03

Live Retire icon/label now reach one selected Lua VM with activate/confirm exports.
Default Lua owns nonempty/fresh exact membership, a 255-byte prompt budget,
confirmation/rejection IDs, empty Yes skip and retire-before-refresh requests.
Yes closes before reading full current Name; keyboard edits/reveals remain active.
No/title do no file work. Fields/focus and accepted animation survive refresh.
Unicode prefixes preserve whole graphemes within the byte limit.

Requests stage until successful explicit nil return: one dialog, one retirement,
one refresh, or retirement then refresh. Script/type/scope/budget errors discard
staged work, disable the context and show common feedback without fallback.
Storage failures remain separate stage/code results, add no dialog and still get
default refresh. Stale/cancelled owners cannot follow replacement controls or
close another box. Only explicit callers receive technical errors that can echo
Name; automatic logs identify provider/storage stage/code without entered values.

ContentSet::format shares provider/direct-dependency scope with plain lookup.
Existing typed ICU catalogs format literal named `agent` arguments. Base `0.6.0`
adds `login.retire-agent`, `login-retirement-v1` and two authored unavailable
messages; runtime tag advances to v6. Lua/numeric patches, API 1, dependency and
toolchain pins and saved schemas are unchanged. Examples/fixtures pin base
`0.6.0`. The English/French dry-run pack replaces Yes with its own message and
preserves files; custom tests separately cover suppression, redirection and direct
retirement as deliberate changes to default policy.

Live `--retired-profiles` requires explicit `--profiles`, with neither directory
inferred/created. Missing selections get authored default unavailable feedback;
supplied unusable directories fail at the checked operation. Smoke never clicks
Retire/Yes, even with both directories selected. No profile codec/load is added.

[Evidence](docs/evidence/login-retirement.md) records current exact Ghidra identity,
prompt/response, Yes/No/title/remove and storage anchors, ownership and API details.
The [source record](docs/source-revisions/2026-11-03-login-retirement.json) compares
login, Profiles and message-box inputs with the initial inventory. Doctor retains
the known basename/path mismatch; exact-path MCP calls verified the correct
analyzed program with no mutation. M7b is complete locally; M7 overall remains
in progress until supported records/load-error work lands.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Full Dev passed 59/59 via `ctest --preset dev`; affected Release/ASan each
  passed 26/26 after `cmake --build --preset PRESET --parallel 2`, using pinned
  CMake/uv. Selection covered profile retirement/discovery, behavior/gameplay/script,
  window/catalog login, help/Exit/navigation/roster/retirement, field captions,
  tooltip/input/pointer, message-box and base-catalog contracts. A final diagnostic
  change adds provider/script identity to startup contract failures; rebuilt and
  reran both retirement entries in each preset, all passing. Final build logs had
  no compiler/linker warnings. Unaffected full-suite entries were not repeated
  after that diagnostic-only change. All 59 entries are configured for CI;
  remote jobs were not executed.
- New contract checks queued SDL releases, native text/bounds, grapheme prefixes,
  fresh/case-sensitive membership, keyboard edits while confirmed, empty Yes,
  opaque/session copies, failed-attempt refresh, retained animation, cancellation,
  stale controls and owner handover. Custom checks cover frozen scripts/transient
  VM state, scoped formatting, suppression, changed target/direct retirement,
  duplicate/reversed/mixed requests, result/budget failures and rollback/no fallback.
  Pseudo and shipped French dialogs render with explicit synthetic fallbacks;
  they establish layout/data flow, not full typography or interactive native parity.
- Installed under `/tmp/hacker élite M7b2 install`. The final contract passed on
  Cocoa/Metal using installed ICU/base and a copied installed dry-run example.
  Seven final app cases passed natively and through the added installed CI block
  with dummy/software, including unchanged profile bytes and no implicit directory
  creation. Installed asset-free and retail-resource login/Exit lifecycles passed.
  NOTICE, provenance, example files and example COPYING matched source.
- Source HEAD/status and 149 captured hashes remained unchanged; the retail
  executable hash matched imported Ghidra metadata. All 803 documentation targets,
  initial inventory/architecture checksum, staged JSON, workflow YAML/Python and
  new/affected action-driver Ruff checks passed. The new driver passed its format
  check. Complete staged-diff, staged/working byte and whitespace checks passed.

Next: **M7c**, supported profile records and explicit unsupported/corrupt load
errors, preserving Code independence and owned state. Loading/restoration,
concurrent storage/crash recovery, native interactive parity and full language/
font coverage remain unverified. Linux, Windows, arm64 macOS, remote CI and minimum
compiler execution were not tested. No retail data or personal profiles changed.

## M7c1 read-only onboarding reader, 2026-11-03

The installed profile probe adds `--read ACTIVE_DIRECTORY NAME`. It reads the
source engine-owned `UPLKONBD` v1 schema, raw or one gzip/zlib stream, into owned
registration, gateway and stage values. CRC/version/field/filename checks and
optional matching connected completion must all pass before caller output changes.
Corrupt/unsupported files remain untouched. Recognized compressed input is bounded
to 64 KiB with a 117-byte inflate buffer, using existing pinned miniz 3.1.2.
The retirement filename guard is shared unchanged; the codec adds the source's
schema restrictions. Password bytes are retained internally and omitted from
probe output. Legacy name bytes have explicit UTF-8/null and hex representations.

No gameplay identity exists in this legacy format; output reports that absence.
Parsing does not authorize restoring a session or choosing default providers.
M7c2 owns selected load errors/routing; M8/M9 must define the explicit legacy
transition, destinations and content compatibility before restoration. No writer,
GUI load consumer, Lua API, catalog, pack/runtime version or dependency/toolchain
change lands here. M7 remains incomplete.

[Evidence](docs/evidence/onboarding-reader.md) separates source-owned storage from
native Proceed/Script91/LoadGame world restoration. Exact-path read-only Ghidra
queries verified project/program/hash and saved revision; doctor retains its
known basename/path mismatch. The [source record](docs/source-revisions/2026-11-03-onboarding-reader.json)
compares adopted codec inputs and records backend/compression/string references
outside the original inventory without importing their implementations.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev/Release/ASan builds passed through pinned CMake/uv. Each passed 13 affected
  entries selected by `ctest --preset PRESET -R 'onboarding-profile|profile-retirement|profile-directory|archive-probe|resources-probe|resources-lifecycle|window-lifecycle|login-retirement|login-roster'`.
  After retaining source notices and adding a direct legacy-byte assertion,
  rebuilt each preset and reran both onboarding entries, all passing. Final build
  logs had no compiler/linker warnings. The unrelated full suite was not repeated;
  61 entries and installed reader checks are configured for CI, not run remotely.
- The probe driver passed 20 methods with one filesystem skip locally. It covers
  independent raw/gzip/zlib fixtures, optional gzip metadata, all gateway/stage/map
  values, corruption/version/fields/identity/companion errors, malformed headers,
  truncation/tails/concatenation, encoded/decoded limits, names/paths/nonregular
  and unreadable files, password omission and unchanged data. macOS rejected the
  invalid-UTF-8 filename fixture; direct C++ decoding separately checks unchanged
  legacy name/password bytes, owned output and fresh companion/failure behavior.
- Installed to `/tmp/hacker élite M7c1 install`. From `/tmp`, the installed probe
  passed the reader and existing directory drivers, the owned C++ contract and
  the exact added CI reader block. Native macOS asset-free and retail-resource
  login/Exit lifecycles passed. Installed NOTICE copies matched. These app runs
  are regressions; no reader is connected to the GUI yet.

Source HEAD/status and 149 captured source/test hashes remain unchanged. The
retail executable hash matches Ghidra metadata. Documentation targets, original
inventory/architecture checksum, staged JSON, workflow YAML/embedded Python,
new-driver Ruff/format and complete staged-diff/whitespace checks passed.

Next: **M7c2**, selected load request validation, explicit unsupported/corrupt
feedback and owned routing while preserving Code independence. World decoding,
GUI restoration, playable content compatibility, concurrent storage and native
interactive parity remain unverified. Linux, Windows, arm64 macOS, remote CI and
minimum compiler execution were not tested. No personal profiles or retail data
were changed.

## M7c2 selected load feedback, 2026-11-03

Live Proceed now consumes the selected action's owned Name through a fresh M7c1
reader. The selected `login.load-feedback` Lua instance receives status and stage
only; it never receives Name, Code, credentials, paths or file operations. Default
Lua maps missing configuration/name/I/O/format/version/corruption outcomes to
authored catalogs. Valid selected/connected records get distinct unavailable
resume feedback. Fields, files and session state are unchanged, with no fallback
to default gameplay providers or silent legacy compatibility approval.

One scoped plain message stages until explicit successful nil return. Suppression
does not bypass C++ validation. Script/type/scope/budget failures discard staged
messages, disable that VM and show common action feedback without default fallback.
Storage results remain separate. Healthy retries read current bytes and retain VM
state. Cancellation and dialog identity guards preserve other owners' boxes.
The old blanket Load consumer/body is removed; New User/Options remain pending.
The probe and feedback share stable codec error names.

Base `0.7.0` adds `login-load-feedback-v1` and `report(string, integer) -> nil`,
with null state schema. Runtime tag advances to v7; Lua/numeric fixes, API 1,
dependency and toolchain pins are unchanged. Four examples and affected fixtures
now pin base `0.7.0`. [Evidence](docs/evidence/login-loading.md) and the
[source record](docs/source-revisions/2026-11-03-login-loading.json) distinguish
source temporary decoding/error-before-restore from native Proceed/Script91/world
loading. Exact-path read-only Ghidra queries reverified identity and saved revision;
doctor retains its known basename/path mismatch. Loading presentation/1 ms timer,
restoration and an explicit legacy/content transition remain later work.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Full Dev passed 63/63. Affected Release/ASan each passed 26/26 after
  `cmake --build --preset PRESET --parallel 2` through pinned CMake/uv. Selection
  covered loading/onboarding, behavior/gameplay/script, lifecycle/catalog login,
  help/Exit/actions/roster/retirement, field captions, message boxes and base catalogs.
  Final build logs had no compiler/linker warnings. The full Release/ASan suites
  were not repeated. All 63 entries and installed loading checks are configured
  for CI; remote jobs were not executed.
- The new contract exercises queued SDL Return, owned Name/Code independence,
  both stages, unsupported/corrupt/future/malformed records, bad companions,
  missing roots/files, corrected-file retry and preserved fields/bytes. Custom
  tests cover retained source/VM state, French catalogs, suppression, forbidden
  file access, module calls, scope/results/duplicates/budgets, cancellation and
  dialog identity. Synthetic fonts reject the accented missing-glyph fixture;
  successful French wording uses supported glyphs. French/pseudo boxes render,
  without establishing whole-language typography or native interactive parity.
- Installed under `/tmp/hacker élite M7c2 install`. The contract passed outside
  the checkout on Cocoa/Metal using installed ICU/base. Three installed app cases
  and the exact added CI block passed, including startup failures and unchanged
  disposable profiles. Native asset-free and retail-resource login/Exit lifecycles
  passed. NOTICE, base scripts/catalogs/provenance and all four examples matched
  source. App smoke does not click Proceed; the contract checks its real input/
  consumer path separately.

Source HEAD/status and 149 captured source/test hashes remain unchanged; the
retail executable hash matches Ghidra metadata. Documentation targets, initial
inventory/architecture checksum, staged JSON, workflow YAML/embedded Python,
new/behavior-driver Ruff and new-driver format checks passed. The version-only
catalog-login/message-box drivers retain four pre-existing Ruff diagnostics,
verified identical to HEAD. Complete staged diff, staged/working byte and
whitespace checks passed.

M7c2 is complete locally; M7 remains open for **M7c3** restoration after M8/M9.
Next: the first **M8** New User entry/loading slice. No native world-save import,
playable restore, content migration or concurrent-storage guarantee is added.
Linux, Windows, arm64 macOS, remote CI and minimum compiler execution were not
tested. No personal profiles or retail data were changed.

## M8a1 live login screen lifetime, 2026-11-03

One concrete LoginScreen now owns live help, controls/input, selected adapters,
roster/dialog state and renderer caches. Shared ICU/content/assets/storage stay
in CatalogLoginData; the app holds one screen pointer. Teardown cancels pending
work and releases input before destroying controls. Recreating against the same
services gets fresh VMs/fields/dialogs and rereads the roster. Failed construction
unwinds its own partial state without damaging another active screen.

Draw and update order are preserved. A single supplied millisecond value now
serves each update pass; cursor drawing keeps its whole-second wall clock. The
app loop still handles events, requests, errors, Exit termination and temporary
destinations. The frontend CMake target shares this composition between app and
contract checks. No generic screen hierarchy, policy, Lua API, catalog, pack/
runtime version, dependency or toolchain change is added; base stays 0.7.0/v7.
New User remains unavailable pending M8a2.

[Evidence](docs/evidence/frontend-screen-lifetime.md) records exact native
remove/delete/create ownership and independently recovered NewGame/first-loading/
Script30/timer/drawing anchors for M8a2. Those timing/text findings are not
implemented here. The [source record](docs/source-revisions/2026-11-03-screen-lifetime.json)
reviews Interface/MainMenu/first-loading lifetimes without importing the hierarchy,
global callbacks or Common services. Exact-path read-only Ghidra checks verified
identity and saved revision. Doctor retains its known basename/path mismatch.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev/Release/ASan builds passed through pinned CMake/uv. Each passed 24 affected
  entries after `cmake --build --preset PRESET --parallel 2`, selected by
  `ctest --preset PRESET -R 'login-|window-lifecycle|message-box|field-captions|tooltip|preview'`.
  Selection includes all login actions/fields, the new owner, static/localized
  previews, tooltips and dialogs. Final logs had no compiler/linker warnings.
  Unaffected full-suite entries were not repeated. CI now configures 64 entries;
  remote jobs were not executed. The final contract explicitly leaves a request
  and tooltip animation pending at teardown; rebuilt/reran that entry in all
  three presets and natively after strengthening those assertions, all passing.
- The new contract destroys a screen with SDL input, field/help/tooltip work,
  a pending selected request and retirement confirmation. It checks cancelled
  retained field work, expired dialog controls, unchanged profiles, fresh roster/
  fields/VMs on the same window, old-row identity isolation, rejected selected-
  provider construction alongside a healthy screen and repeated draw/teardown.
  The test shares ICU's existing owner rather than initializing a second runtime.
- Installed under `/tmp/hacker élite M8a1 install`. The contract passed from
  outside the checkout on Cocoa/Metal using installed ICU/base. Ten installed app
  cases across loading and retirement drivers passed. Native asset-free and
  retail-resource login/Exit lifecycles passed, and NOTICE copies matched. These
  checks establish lifetime/regressions, not a working New User transition.
- Source HEAD/status and 149 captured source/test hashes remain unchanged; the
  retail executable hash matches Ghidra metadata. Documentation targets, original
  inventory/architecture checksum, staged JSON/Python, new-driver Ruff/format,
  complete staged diff/bytes and whitespace checks passed.

Next: **M8a2**, selected New User entry, initial blank loading/status/timing and
source-owned return-to-login, followed by connection diagrams/movement and dialling.
First-time persistence, audio, world/session generation and M7c3 restoration remain
pending. Linux, Windows, arm64 macOS, remote CI and minimum compiler execution were
not tested. No personal profiles or retail data were changed.

## M8a2 New User entry and initial loading, 2026-11-03

Selected New User now replaces login with the blank loading view. Default Lua
waits strictly more than 2000 ms, then reveals the native connection caption over
1500 ms. The completed caption stays visible until Return or window close. Return
creates fresh fields/help/roster and cancels the discarded screen's work. Candidate
initialization failures preserve login and its active input. The app and contract
checks use the same concrete Frontend controller, including Exit termination.

Base `0.8.0` adds `onboarding.initial-loading`, `initial-loading-v1`, three catalog
IDs and `start/advance() -> nil`. Typed `wait`/`reveal_status` commands stage until
successful nil return. Failed calls cancel their VM/timer/caption, preserve prior
visible state and show common feedback without default fallback. Return remains
an engine-owned control after failure. Runtime advances to v8; Lua/numeric patches,
API 1, dependencies and toolchains are unchanged. Current examples/fixtures pin
base `0.8.0`. The existing gradient cache is shared with dialogs without changing
sampling or its source notice.

[Evidence](docs/evidence/initial-loading.md) records native NewGame/Create/Script30,
strict timer and text-draw anchors, the selected pack contract and deliberate
Unicode footer extension. Exact-path read-only Ghidra checks verified identity,
saved revision and control flow; doctor retains its known basename/path mismatch.
The [source record](docs/source-revisions/2026-11-03-initial-loading.json) separates
native caption/timing from the source engine's Return label/tooltip extension.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev passed 66/66. Affected Release/ASan each passed 34/34 after builds through
  pinned CMake/uv with `--parallel 2`. Selection covered initial loading, login,
  lifecycle, dialogs, field captions, tooltips, previews, behavior/gameplay/script
  and base catalogs. Final build logs had no compiler/linker warnings. After
  strengthening the test's active-input and optional retail checks, both new
  entries were rebuilt and passed again in all three presets, 2/2 each.
- The new controller contract checks queued SDL icon/label entry, blank geometry,
  strict equality, late dispatch, intermediate/full caption, uint32 wrap, maximum
  wait, early Return, fresh state, cancellation and Exit. Custom checks cover
  retained source/VM state, French/pseudo catalogs, whole combining graphemes,
  suppression, metadata/module/host/result/budget/layout errors and rollback of a
  staged replacement. Disposable profile bytes/retirement remain unchanged. The
  app driver also checks that unused loading modules do not execute during login.
- Installed under `/tmp/hacker élite M8a2 install`. From `/tmp`, the controller
  passed with installed ICU/base on Cocoa/Metal, including custom cases. The
  retail-resource entry/caption/Return/reentry/Exit path passed with disposable
  profile storage. The installed app driver, exact added installed CI block,
  asset-free and retail-resource login/Exit lifecycles passed. Installed NOTICE,
  base scripts/catalogs/provenance and four examples matched source. CI configures
  66 entries; remote jobs were not run.
- Retail-resource blank/partial/complete captures were inspected. Return label
  pixels match across all three frames; repeated Software/Metal checks passed.
  This checks the standalone view, not original-executable raster or timing parity.
  No audible behavior or whole-language typography is established.
- Source HEAD/status and 149 captured source/test hashes remain unchanged; the
  retail executable hash matches Ghidra metadata. Documentation/provenance,
  JSON/YAML/embedded Python, new/behavior-driver Ruff and new-driver format checks
  passed. Version-only catalog-login/message-box edits retain four pre-existing
  Ruff diagnostics. Complete staged diff, byte and whitespace checks passed.

M8a2 is complete locally. Next: **M8a3**, connection diagrams and movement before
dialling/acknowledgement. No preference, profile, world or session is created;
later onboarding, audio and M7c3 restoration remain pending. Linux, Windows,
arm64 macOS, remote CI and minimum compiler execution were not tested. No personal
profiles or retail data were changed.

## M8a3 connection diagrams and movement, 2026-11-03

Selected initial-loading Lua now reveals the local computer/key/link strictly
after its caption timer, waits another 800 ms and creates the public server/lock/
link with three 500-ms movements. The view holds after movement; Return still
creates fresh login state. Lua owns geometry, order and timings. C++ owns lazy
resource decoding, controls, clipping and signed float-rate interpolation.

Base `0.9.0` adds `initial-loading-scene-v1` and staged `show_image`, `show_link`
and `move` hosts on the existing behavior. Runtime advances to v9; Lua/numeric
patches, script API 1, dependency and toolchain pins remain fixed. Current examples
and fixtures pin base `0.9.0`. Earlier v1-only replacements retain wait/caption
capabilities. There are no new catalog IDs or saved schemas. Failed exported
calls discard candidate commands, stop accepted movement at its last visible
position and preserve common feedback/Return without default fallback. Return
keeps pointer priority even under overlapping custom art.

CatalogLoginData retains the selected resource mount/variant outside screens.
The four scene images load only on request; ordinary login/preview does not need
them. Native alpha preparation and opaque RGB drawing remain distinct. The
source-derived movement/link adaptation retains its notice. Retail raster labels
remain English asset bytes; custom image packaging/localized replacements are
future work.

[Evidence](docs/evidence/loading-scene.md) records verified Script30/31, bitmap,
image drawing and animation anchors. Disassembly confirms truncation of signed
displacement before origin addition; the five-argument movement wrapper selects
type 1. Exact-path read-only Ghidra checks verified program identity and saved
revision. Doctor retains its known basename/path mismatch. The
[source record](docs/source-revisions/2026-11-03-loading-scene.json) separates
native findings from source resource variants and horizontal covered pixels.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev passed 66/66; affected Release/ASan passed 34/34 each. Builds used pinned
  CMake/uv and `--parallel 2`. Selection covered initial loading, login, lifecycle,
  dialogs, field captions, tooltips, previews, behavior/gameplay/script and base
  catalogs. Final build logs had no compiler/linker warnings. The strengthened
  resource-variant/missing/corrupt-art checks were rebuilt and both loading entries
  passed again in all three presets, 2/2 each. Full Release/ASan suites were not run.
- The expanded controller contract covers strict phase equality, arrival geometry,
  intermediate/final movement, signed fractional displacement, late/wrapped clocks,
  cancellation, Return and Exit. Custom cases check exact link pixels/clipping,
  opaque image RGB, pointer defaults, overlapping-art Return, feature/range/ID/
  duplicate/count errors and rollback after earlier accepted movement. Synthetic
  variant art proves dataset selection independently of host OS. Missing/corrupt
  resources publish no controls. Disposable profile bytes/retirement stay unchanged.
- Installed under `/tmp/hacker élite M8a3 install`. From `/tmp`, the controller
  passed with installed ICU/base on Cocoa/Metal, including strengthened synthetic
  cases and the retail-resource default entry/status/diagrams/movement/Return/Exit
  path with disposable profiles. The app driver, exact installed CI block and
  asset-free/retail login lifecycles passed. Current NOTICE copies, base/provenance
  and four examples match source. The settled retail capture was inspected.
  CI still configures 66 entries; remote jobs were not run.
- Source HEAD/status and 149 captured source/test hashes remain unchanged; the
  retail executable matches Ghidra identity. Documentation links, original source
  inventory/architecture checksum, JSON/YAML/embedded Python, affected-driver
  Ruff and new-driver format checks passed. Version-only catalog-login/message-box
  edits retain four identical pre-existing Ruff diagnostics. Complete staged diff,
  staged/working bytes and whitespace checks passed.

M8a3 is complete locally. Next: **M8a4**, phone dialling, central connection link,
acknowledgement and cancellation before public-server handoff. Audio, preferences,
world/session creation and M7c3 restoration remain pending. No native runtime
raster/timing, audible or whole-language parity is claimed. Linux, Windows, arm64
macOS, remote CI and minimum compiler execution remain untested. No personal
profiles or retail data were changed.

## M8a4 dialling and acknowledgement, 2026-11-03

Selected loading Lua now owns the public-server address, byte scanning, completion
and intervals strictly greater than 109 ms. It includes skipped zeroes/punctuation in valid
prefixes, advances once per eligible call and preserves the extra completion
pass. First eligibility remains relative to uptime zero. Completion adds the
central diagonal, reveals the native acknowledgement over 800 ms, schedules a
strict 900-ms continuation and removes the keypad. The current continuation
holds before the public-server/world destination; Return remains available.

PhoneDialler is staged presentation only, with no C++ digit scan/clock/completion
rule. Its images load lazily; pointer defaults, highlighted/pressed art, themed
panel/number and visible-redial geometry follow native/source contracts. Hide/show
recreates retained control identities. Scene/caption/timer publish before widget
removal. Rejected calls discard all candidate commands, cancel selected work and
retain accepted prefix/controls with common feedback, without default fallback.
Return during dialling destroys pending ticks with its screen owner.

Base `0.10.0` adds `initial-loading-dialler-v1`, uptime/show/set/hide/diagonal hosts
and `onboarding.loading.acknowledging`. Runtime advances to v10; Lua/numeric fixes,
script API 1, dependencies and toolchains stay fixed. Current examples/fixtures
pin base `0.10.0`. Older feature-limited providers retain their prior hosts.
There is no new saved schema. Prefixes are bounded printable ASCII protocol text;
the acknowledgement uses normal localized catalogs/Unicode layout. Raster labels
remain asset bytes. Source notices are retained.

[Evidence](docs/evidence/loading-dialler.md) records exact-path read-only Ghidra
identity/revision, PhoneDialler/Script92/32, App completion-before-unregister,
bitmap alpha preparation and 109-ms truncation/comparison disassembly. Doctor
retains its known basename/path mismatch. The
[source record](docs/source-revisions/2026-11-03-loading-dialler.json) separates
presentation/lifetime adaptation from Lua-owned recovered policy and catalog text.
No App singleton, audio service, Common UI or world loader is imported.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev passed 66/66; affected Release/ASan passed 34/34 each after pinned CMake/uv
  builds with `--parallel 2`. Selection covered initial loading, login, lifecycle,
  dialogs, field captions, tooltips, previews, behavior/gameplay/script and base
  catalogs. Final build logs had no compiler/linker warnings. Strengthened pseudo
  acknowledgement, Return-during-dialling and missing/corrupt-keypad checks were
  rebuilt and both loading entries passed again in all three presets, 2/2 each.
  Full Release/ASan suites were not repeated. CI still configures 66 entries;
  remote jobs were not run.
- The real controller checks default geometry/prefix/highlight progression,
  repeated digits, strict interval equality, extra completion pass, acknowledgement
  reveal/timer/removal and Return/Exit. Reusing the default Lua with empty/invalid
  suffix numbers checks skipped-byte completion. Wrapped-clock startup gating,
  late updates and cancellation pass. Custom tests cover staged rollback, failed
  hide retaining accepted state, invalid prefixes/digits/origins/features, duplicate
  commands, redial/hide-show identities, highlight pixels, manual release without
  editing and diagonal coverage/clipping. Existing disposable profile bytes and
  retirement stay unchanged.
- Installed under `/tmp/hacker élite M8a4 install`. From `/tmp`, the controller
  passed with installed ICU/base on Cocoa/Metal, including the strengthened
  synthetic cases and retail-resource loading/dialling/acknowledgement/Return/Exit
  path with disposable profiles. The app driver, exact installed CI block and
  asset-free/retail login lifecycles passed. NOTICE copies, current base/provenance
  and all four examples match source. Keypad and acknowledgement retail captures
  were inspected; Return label pixels are present in both.
- Source HEAD/status and 149 captured source/test hashes remain unchanged; the
  retail executable matches Ghidra identity. Documentation/provenance, staged JSON,
  Python AST/YAML/embedded Python, affected-driver Ruff and driver format checks
  passed. Version-only catalog-login/message-box edits retain four identical
  pre-existing Ruff diagnostics. Complete staged diff, byte and whitespace checks
  passed. The final connection comment was clarified without changing behavior.

M8a4 is complete locally. Next: **M8b1**, the public-server About us destination
and acknowledgement handoff, followed by remaining pages/registration. Audio,
preferences, world/session creation and M7c3 restoration remain pending. No native
interactive raster/timing, audible or whole-language parity is claimed. Unicode
network prefixes remain unsupported. Linux, Windows, arm64 macOS, remote CI and
minimum compiler execution remain untested. No personal profiles or retail data were changed.

## M8b1 public-server About page, 2026-11-03

Acknowledgement now hands off to the selected public-server About behavior after
its strict continuation timer. The page supplies the native title, subtitle,
541-byte body, 2000-ms reveal and OK geometry. The Return control creates fresh
login state. OK, Enter and keypad Enter invoke selected next-menu policy during
or after reveal. The menu remains M8b2; its current destination reports that explicitly.

Base `0.11.0` adds `initial-loading-handoff-v1`, `public-server-about-v1`, the
About behavior and six catalog IDs. Runtime advances to v11; Lua/numeric patches,
script API 1, dependencies and toolchains remain unchanged. Current examples and
fixtures pin base `0.11.0`. Exported calls stage validated effects until successful
nil return. Failed candidate initialization preserves loading; failed actions
preserve accepted text and common feedback without default fallback. The screen
owns its VM, controls, captions and dialogs. Pending input is not replayed across
handoff. No persistent schema, profile/session/world or preference write is added.

[Evidence](docs/evidence/public-server-about.md) records exact-path read-only
Ghidra identity/revision, generator text, MessageScreen/title/subtitle geometry,
keyboard navigation and control/animation lifetimes. Doctor retains its known
basename/path mismatch. The seven-path
[source record](docs/source-revisions/2026-11-03-public-server-about.json) separates
the source-owned UI destination from native Script32 world generation. Unused
source menu-image preloads are deferred to their M8b2 consumer; About has no art.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev passed 68/68; selected Release/ASan each passed 36/36 after pinned CMake/uv
  builds with `--parallel 2`. Selection covered onboarding, login, lifecycle,
  dialogs, field captions, tooltips, previews, behavior/gameplay/script and base
  catalogs. Final build logs had no compiler/linker warnings. Full Release/ASan
  suites were not repeated. CI configures 68 entries and an installed About check;
  remote jobs were not executed.
- Controller and About contracts check strict handoff, blank/intermediate/full
  captions, geometry/text, keyboard/window filtering, release-position OK, Return,
  cancellation and queued-input isolation. Custom cases cover French/pseudo
  catalogs, combining graphemes, frozen sources, retained VM state, suppression,
  late presentation, scoped messages, staged rollback and metadata/host/result/
  budget/layout/glyph/tooltip failures. Rejected handoffs deliver no destination;
  disposable profile bytes and retirement stay unchanged. The app driver confirms
  an unused About module does not execute during ordinary login.
- Installed under `/tmp/hacker élite M8b1 install`. From `/tmp`, both controller
  contract executables passed on Cocoa/Metal using installed ICU/base, including
  retail-resource loading/About/Return/reentry/Exit with disposable profiles.
  Both app drivers, exact installed CI blocks and asset-free/retail login smokes
  passed. Installed NOTICE copies, base/provenance and four examples match source.
  The retail-resource About capture was inspected; native runtime raster/timing,
  audio and whole-language typography remain unverified.
- Source HEAD/status and 149 captured source/test hashes remain unchanged; seven
  consulted source hashes and the retail executable match recorded identity.
  Documentation/provenance, JSON/YAML/embedded Python, affected-driver Ruff and
  new-driver format checks passed. Version-only catalog-login/message-box edits
  retain four pre-existing Ruff diagnostics. Complete staged diff, byte and
  whitespace checks passed.

M8b1 is complete locally. Next: **M8b2**, the public-server menu, followed by
membership and registration. Audio, world/session creation, persistence and
M7c3 restoration remain pending. Linux, Windows, arm64 macOS, remote CI and
minimum compiler execution were not tested. No personal profiles or retail data
were changed.

## M8b2 public-server menu, 2026-11-03

About now opens the public-server menu. Its two icon/label rows move concurrently
from offscreen to their native positions over 500/1000 ms. Both controls invoke
the same selected action. About navigation creates a fresh caption; menu reentry
restarts movement. Enter/keypad Enter/Escape have no menu action. Engine Return
creates fresh login state, including during movement. Membership remains the
next slice and reports that explicitly.

Base `0.12.0` adds `public-server-menu-v1`, its behavior/script, five native catalog
entries and membership feedback, removing the prior temporary menu feedback.
Runtime advances to v12; Lua/numeric patches, API 1 and dependency/toolchain pins
stay fixed. Current examples/fixtures pin base `0.12.0`. Selected Lua owns text,
durations and navigation. C++ owns fixed layout, image states, movement and scoped
lifetime. Shared RemoteText preserves About's reference/Unicode rendering. Menu
images load at presentation and upload before initial replacement; rejected
candidates preserve About. Failed calls discard effects, stop their VM/movement
and retain accepted controls with common feedback, without default fallback.

[Evidence](docs/evidence/public-server-menu.md) records read-only Ghidra identity,
revision, generator text, menu Create/draw/click and ECL movement. Disassembly
confirms duration conversion and float-rate displacement truncation. Doctor
retains its known basename/path mismatch. The six-path
[source record](docs/source-revisions/2026-11-03-public-server-menu.json) separates
native contracts from source image sharing, opaque RGB, negative-origin draw
suppression and Return. Later source field-limit/reset additions are not imported.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev passed 70/70. Selected Release/ASan passed 38/38 each after pinned CMake/uv
  builds with `--parallel 2`. Selection covered public-server/loading, login,
  lifecycle, dialogs, fields, tooltips, previews, behavior/gameplay/script and base
  catalogs. Final compiler/linker logs had no warnings. Full Release/ASan suites
  were not repeated. CI configures 70 entries and an installed menu check; remote
  jobs were not run.
- The menu contract checks strings/geometry, concurrent/wrapped movement, fractional
  truncation, keyboard suppression, icon/label routing, all bitmap-state RGB,
  cancellation, replacement/reentry and Return during movement. Custom checks cover
  French/pseudo catalogs, frozen sources, retained VM state, suppression, messages,
  start requests, staged rollback and metadata/host/result/budget/layout/glyph/
  tooltip failures. Missing/corrupt art publishes no partial page. The app driver
  proves unused menu modules/art remain lazy. Loading/About regressions reach the
  real menu. Disposable profile bytes and retirement stay unchanged.
- Installed under `/tmp/hacker élite M8b2 install`. From `/tmp`, three build-tree
  contract executables passed on Cocoa/Metal using installed ICU/base, including
  loading/menu/About reentry/Return/Exit with retail resources and disposable
  profiles. App drivers, exact installed CI blocks and asset-free/retail login
  smokes passed. NOTICE copies, current base/provenance and four examples match.
  The settled retail-resource menu capture was inspected.
- Source HEAD/status, 149 captured hashes and six consulted hashes remain unchanged;
  the retail executable matches Ghidra identity. Documentation links/provenance,
  JSON, Python AST, workflow YAML/embedded Python and affected-driver Ruff/format
  checks passed. Version-only catalog-login/message-box edits retain four identical
  pre-existing Ruff diagnostics. Complete staged diff, byte and whitespace checks
  passed.

M8b2 is complete locally. Next: **M8b3**, membership text, Cancel-to-menu and
selected Continue/Enter requests; the registration form follows as M8b4. No
world/session, preference, audio or persistence work is added. Native runtime
raster/timing, audible and whole-language parity remain unverified. Linux,
Windows, arm64 macOS, remote CI and minimum compiler execution were not tested.
No personal profiles or retail data were changed.

## M8b3 membership, 2026-11-03

Register as an Agent now opens the complete native membership description
immediately. Cancel prepares a fresh animated menu using retained CPU images;
Continue, Enter and keypad Enter request registration. The keyboard path invokes
Continue's registered mouse-up callback without pointer-down. Escape has no
action. Engine Return creates fresh login state and releases the onboarding image
bundle. The registration form remains M8b4, with explicit pending feedback.

Base `0.13.0` adds `public-server-membership-v1`, its behavior/script, six native
catalog entries and registration feedback, removing the temporary membership
feedback. Runtime advances to v13; Lua/numeric patches, API 1 and dependency/
toolchain pins remain fixed. Current examples/fixtures pin base `0.13.0`. Selected
Lua owns text/action policy; C++ owns fixed layout, validation, controls and scoped
intents. Failed candidates retain the menu and its image bundle. Failed actions
retain accepted text/controls with common feedback and no default fallback.

[Evidence](docs/evidence/public-server-membership.md) records exact-path read-only
Ghidra identity/revision, generator wording, immediate type-2 text, type-5 actions,
Return/Escape configuration and retained callback dispatch. The reconstructed
579-byte body matches native strings around the integer 3000 exactly. It describes
a loan without creating financial state. Doctor retains its known basename/path
mismatch. The seven-path
[source record](docs/source-revisions/2026-11-03-public-server-membership.json)
separates page/image lifetime and registration requests from later source autosave,
field-limit, world and storage work. No source hierarchy or Common is imported.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev passed 72/72. Selected Release/ASan passed 40/40 each after pinned CMake/uv
  builds with `--parallel 2`. Selection covered public-server/loading, login,
  lifecycle, dialogs, fields, tooltips, previews, behavior/gameplay/script and base
  catalogs. Final compiler/linker logs had no warnings. Full Release/ASan suites
  were not repeated. CI configures 72 entries and an installed membership check;
  remote jobs were not run.
- The membership contract checks immediate text/geometry/tooltips, passive body,
  release-position Cancel/Continue, keyboard/window/Escape behavior and a replaced
  Continue callback. Custom checks cover French/pseudo catalogs, frozen source/VM
  state, suppression, re-presentation, start redirects, scoped messages and staged
  rollback after metadata/host/type/result/budget/layout/glyph/tooltip failures.
  Rejected candidates retain the menu. Cancel succeeds with the graphics directory
  removed, retaining image identity while restarting controls/movement. A weak
  owner check proves Return releases the image bundle. Cancellation drops pending
  intents; disposable profiles and retirement stay unchanged. Loading regressions
  reach membership, Cancel/reentry, pending registration and Return/Exit.
- Installed under `/tmp/hacker élite M8b3 install`. From `/tmp`, four build-tree
  contract executables passed on Cocoa/Metal using installed ICU/base, including
  the retail-resource membership/Cancel/reentry/Return/Exit path with disposable
  profiles. App drivers, exact installed CI blocks and asset-free/retail login
  smokes passed. NOTICE copies, current base/provenance and four examples match.
  The retail-resource membership capture was inspected; all text/actions fit.
- Source HEAD/status, 149 captured hashes and seven consulted hashes remain
  unchanged; the retail executable matches Ghidra identity. Documentation links/
  provenance, staged JSON/Python, workflow YAML/embedded Python and affected-driver
  Ruff/format checks passed. Version-only catalog-login/message-box edits retain
  four identical pre-existing Ruff diagnostics. Complete staged diff, byte and
  whitespace checks passed.

M8b3 is complete locally. Next: **M8b4**, the registration form and selected
Done/Enter policy, followed by gateway selection/connection. No profile/session,
preference, financial or audio state is created. Native runtime raster/timing,
audible and whole-language parity remain unverified. Linux, Windows, arm64 macOS,
remote CI and minimum compiler execution were not tested. No personal profiles
or retail data were changed.

## M8b4a configured registration input, 2026-11-03

The existing Unicode/IME input owner now accepts explicit field IDs/styles and
an Enter target. Three fields retain independent values, masking, composition and
focus without duplicating the editor. Text/Password roles supply native
registration colors and full-width coverage; the legacy constructor retains
login Name/Code/Proceed behavior. The two-target caption API rejects other field
counts before indexing or replacing its work. No live registration form or
submission policy is added yet.

[Evidence](docs/evidence/configured-input.md) records read-only Ghidra identity,
saved revision, password clear/white glyph/border, small-font fallback and disabled
blending. The [source record](docs/source-revisions/2026-11-03-configured-input.json)
compares three files with the original inventory. Whole-grapheme masking retains
the existing Unicode extension to native byte counts. Doctor retains its known
basename/path mismatch. No source hierarchy or second editor is imported.

M8b4 was split because registration needs three fields and password styling beyond
the two login IDs. M8b4b still includes the native form/text, selected Done/Enter
validation, storage preflight and owned draft handoff. Base `0.13.0`, runtime v13,
catalogs, dependencies and toolchain pins remain unchanged; no script host, saved
schema, profile or financial operation is added.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev/Release/ASan each passed 25 affected UI entries after pinned CMake/uv builds
  with `--parallel 2`, selected by
  `ctest --preset PRESET -R 'configured-input|login-|field-captions|window-lifecycle|tooltip|preview|message-box'`.
  Final compiler/linker logs had no warnings. Unaffected full-suite entries were
  not repeated. CI configures 73 entries; remote jobs were not run.
- The new contract checks three independent Unicode values, Tab/wrap/removal,
  whole-grapheme deletion/masks, masked preedit and IME confirmation, a configured
  submit callback that destroys its owner, rejected construction isolation and
  the two-field animation guard. Pixel checks prove full-width Background,
  TextBorder and opaque white password glyphs/border under a contrasting theme.
  Existing input/caption/login/lifetime regressions passed.
- Installed under `/tmp/hacker élite M8b4a install`. From `/tmp`, configured input,
  login input, captions and screen-lifetime contracts passed on Cocoa/Metal using
  installed ICU/base. The manual screen check initially used the wrong fixture
  driver; rerunning with `tests/login_screen.py` passed. The installed-resource
  onboarding controller and asset-free/retail login smokes passed. NOTICE copies,
  unchanged base/provenance and four examples match source. No native executable
  raster or whole-language IME parity is established.
- Source HEAD/status, 149 captured hashes and three consulted hashes remain
  unchanged; the retail executable matches Ghidra identity. Documentation targets,
  preserved source inventory/architecture checksum, staged JSON, complete diff,
  staged/working bytes and whitespace checks passed. No Python/YAML was changed.

M8b4a is complete locally. Next: **M8b4b**, the live registration form and selected
submission policy. Membership Continue remains explicitly unavailable until that
page lands. Profile/session persistence, later onboarding and M7c3 restoration
remain pending. Linux, Windows, arm64 macOS, remote CI and minimum compiler
execution were not tested. No personal profiles or retail data were changed.

## M8b4b registration form and draft, 2026-11-03

Membership Continue/Enter now prepares the live three-field RegistrationScreen.
Default Lua selects the native form/catalogs, bounds submitted values and applies
the six native errors in order before read-only filename preflight. C++ validates
and stages one owned draft after explicit nil; Frontend retains it until Return
or shutdown. Gateway selection remains pending. No profile, world, financial,
mail, mission, preference or audio state is created.

[Evidence](docs/evidence/registration.md) records exact-path Ghidra identity,
saved revision, generator geometry/text and Script33 disassembly proving 63/32/32
usable bytes. It separates native errors from source preflight/owned acceptance
and the whole-grapheme/localized-placeholder extensions. Doctor retains its known
basename/path mismatch. The five-path
[source record](docs/source-revisions/2026-11-03-registration.json) compares the
original inventory without adopting later controller autosave/session work.

Base 0.14.0/runtime v14 add registration-v1 and the selected registration behavior.
The default uses the same public hosts and scoped catalog lookup as replacements.
Form preparation is start-only; submit stages at most one message or acceptance.
Failures preserve the form and accepted data without default fallback. C++ enforces
portable names, source record bounds, fresh preflight and one acceptance per visit,
including literal NEWAGENT. Current examples/fixtures advance their exact base
pins. Lua 5.5.1, numeric patches, API 1, dependencies and toolchains stay fixed.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Full Dev initially passed 73/74. The loading regression still dereferenced
  membership after Enter had opened registration; it now checks the live form,
  initial validation and Return. Final Dev/Release/ASan each passed all five
  affected contracts after pinned CMake/uv builds with --parallel 2:
  `ctest --preset PRESET -R '^(registration|public-server-membership|initial-loading|login-screen|configured-input)-contract$'`.
  The other 69 Dev entries were not repeated after these focused corrections;
  full Release/ASan suites were not run. Final compiler/linker logs had no
  warnings. CI configures 74 entries and installed registration validation;
  remote jobs were not run.
- Registration checks native bounds/order/reserved case, Unicode prefixes,
  explicit/missing storage and I/O feedback, case-insensitive profile/sidecar/directory
  reservations and host filesystem Unicode aliases. Custom providers check
  independent policy, French text, frozen scripts, suppression, incomplete forms,
  staged rollback, invalid data/results/budgets and the one-accept guard. Rejected
  candidates retain membership; cancellation drops pending drafts; Return drops
  Frontend ownership. Disposable profile bytes and directory entries stay intact.
- Installed under `/tmp/hacker élite M8b4b install`. From /tmp, registration and
  the retail-resource loading-to-registration/Return/Exit contract passed using
  installed ICU/base on Cocoa/Metal. Asset-free and retail login app smokes passed;
  the manual retail smoke initially used an unsupported variant name, then passed
  with windows-linux. Installed base bytes, three NOTICE copies and four examples
  match source. Visual inspection exposed a retained Return clip hiding the input
  fields; the corrected form clears it before the editor and a pixel contract
  checks the visible placeholder. The final retail-resource capture was inspected.
- Source HEAD/status, 149 captured hashes and five consulted hashes remain
  unchanged; the retail executable matches Ghidra identity. Documentation targets,
  preserved inventory/architecture checksum, JSON/Python, workflow YAML/embedded
  Python and affected-driver Ruff/format checks passed. Version-only catalog-login/
  message-box edits retain the same four pre-existing Ruff diagnostics. Complete
  staged diff, byte and whitespace checks passed.

M8b4b is complete locally. Next: **M8b5**, selected gateway location/map interaction
and its source-owned onboarding boundary. Profile writes, later onboarding and
M7c3 restoration remain pending. Native runtime raster/timing, audible and
whole-language parity remain unverified. Linux, Windows, arm64 macOS, remote CI
and minimum compiler execution were not tested. No personal profiles or retail
data were changed.

## M8b5a gateway map and location intents, 2026-11-03

Accepted registration now opens the selected gateway map. Default Lua owns both
native coordinate tables, city order, localized labels/tooltips, 2000-ms help and
marker policy. C++ supplies exact fixed-canvas projection, linear texture drawing,
validated presentation and staged location intents. Marker clicks explicitly
report pending profile publication; there is no committed choice or file write.
Return drops the map/draft and creates fresh login. A rejected map preserves the
accepted form/draft; closing feedback retries its selected destination.

[Evidence](docs/evidence/gateway-map.md) records exact-path Ghidra identity/saved
revision, both raw native tables, truncating x87 control flow, marker/frame drawing
and native GL_LINEAR sampling. It distinguishes native ClickLocation world changes
from the source's write-before-choice boundary. That storage/identity boundary and
connection handoff are M8b5b. Doctor retains the known basename/path mismatch;
manager PID open-file inspection verifies Uplink.rep. The seven-path
[source record](docs/source-revisions/2026-11-03-gateway-map.json) compares the
original inventory and excludes later autosave/session/field-limit changes.

Live --world-map defcon|original selects its resource/coordinate variant, with
DEFCON default and no preference write. ImageTexture adds explicit linear sampling
and positive scaled draw dimensions; existing callers retain nearest sampling.
Native texture-edge addressing/projection offsets remain unverified. Base
0.15.0/runtime v15 add gateway-selection-v1 through the same selected API as custom
packs. Start stages one map plus a custom subset of unique location slots, or
suppresses the page without map resources. Failed calls discard effects without
default fallback; cancellation drops caption/requests. Lua/numeric patches, API 1,
dependencies and toolchains stay fixed; current examples/fixtures advance pins.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Full Dev passed 75/75. Selected Release/ASan passed 10/10 each after pinned
  CMake/uv --parallel 2 builds, covering gateway, registration, all public-server
  pages, loading/login lifetime, configured input and image rendering/transforms.
  The final gateway contract was repeated in all three configurations after the
  native harness correction and resource-free suppression case. Full Release/ASan
  suites were not run. Final compiler/linker logs had no warnings. CI configures
  75 entries plus installed gateway checks; remote jobs were not run.
- Contracts check all 16 projected points, variant images, frame/marker RGB,
  white labels beyond marker bounds under a contrasting theme, linear-versus-
  nearest interpolation, inclusive release edges, passive/unbound keys and caption
  timing. Custom checks cover French formatting, subsets, frozen VM/source,
  suppression, staged rollback and metadata/host/type/budget/layout/glyph errors.
  Candidate failure retains registration; a restored map file succeeds on retry;
  cancellation and Return discard intents/draft. Disposable profile bytes/entries
  remain unchanged. The help clock check clears an unrelated live tooltip timer.
- Installed under `/tmp/hacker élite M8b5a install`. From /tmp, gateway contracts
  passed on Cocoa/Metal using installed ICU/base with Linux DEFCON and macOS
  original-map resources, each with disposable profiles. The native harness shares
  the existing ICU owner; its valid-option check runs after that owner releases.
  The final resource-free suppression case also passed on Cocoa/Metal. Registration,
  asset-free app and both retail login smokes passed. Captures of both maps were
  inspected. Installed asset-probe bytes/dimensions/RGBA CRCs, base snapshot, three
  NOTICE copies and four examples match the recorded inputs.
- Source HEAD/status, 149 captured hashes and seven consulted hashes remain
  unchanged; the retail executable matches Ghidra identity. Documentation targets,
  preserved inventory/architecture checksum, JSON/Python, workflow YAML/embedded
  Python and affected-driver Ruff/format checks passed. Version-only catalog-login/
  message-box edits retain the same four pre-existing Ruff diagnostics. Complete
  staged diff, working/staged bytes and whitespace checks passed.

M8b5a is complete locally. Next: **M8b5b**, checked onboarding publication and
one-time gateway choice/handoff, with the explicit content-identity/legacy-record
transition needed by M7c3/M9. Connection, session and later stages remain pending.
Native runtime raster/timing, audio and whole-language parity remain unverified.
Linux, Windows, arm64 macOS, remote CI and minimum compiler execution were not
tested. No personal profiles or retail data were changed.

## M8b5b checked gateway publication, 2026-11-03

A selected city now publishes a standalone checkpoint before committing the live
choice. Frontend freezes registration, canonical slot/map and the resolved content
identity; OnboardingProfiles rechecks reservations, writes/closes private staging
and hard-links the complete file without replacement. Failure retains the draft
and permits retry. Success locks further marker activations after request
consumption. Return clears live owners while preserving the file and fresh roster.
Connection remains explicitly pending in catalog feedback.

[Evidence](docs/evidence/gateway-publication.md) records fresh Ghidra identity and
ClickLocation control flow: native sets physical location then changes screens,
with no save here. The source adds save-before-choice and its persistent guard.
The eight-path [source record](docs/source-revisions/2026-11-03-gateway-publication.json)
compares those boundaries and tests; backend/controller autosave/session work is
excluded. Doctor retains its known basename/path mismatch; exact-path queries and
PID 9614's Uplink.rep handles establish the active project. No Ghidra mutation.

New HEONBD01 records contain bounded UTF-8 JSON plus CRC32: registration, gateway,
stage, the full canonical resolved gameplay record/SHA-256, selected provider schema
versions and diagnostic releases. Catalog-only changes remain compatible; changed
runtime/gameplay/provider/schema metadata does not. Legacy UPLKONBD remains a
byte-preserving read format with no inferred identity. The comparison helper does
not authorize restoration or serialize VM locals. M7c3/M9 must apply it before
live replacement and implement explicit legacy import/state transport. Current
Proceed only decodes and reports the pending destination.

No Lua host/export/feature, source script, runtime v15, base 0.15.0, dependency or
toolchain change. Six authored English/pseudo-locale feedback entries replace the
temporary saving-unavailable entry. C++ supplies publication/state integrity for
both default and custom selected intents; there is no default fallback.

Validation on Intel macOS, AppleClang 21, pinned CMake 3.28.4 and Ninja 1.13.2:

- `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`
  built Dev/Release/ASan. `ctest --preset dev` passed **75/75**. Selected Release/ASan passed
  **8/8** each: gateway, registration, onboarding reader/writer/probe, login loading,
  login lifetime, retirement storage and behavior selection. After extending
  custom/pseudo/restart coverage, gateway and onboarding contract/probe passed
  **3/3 in all three configurations**. Final affected builds had no compiler/linker
  warnings. The existing HarfBuzz CMake advisory remains. Full Release/ASan suites
  and remote CI were not run; CI retains 75 configured entries. CTest used the
  same pinned uv command as the builds. Selected runs used PRESET release/asan
  with `-R '^(gateway-selection-contract|registration-contract|onboarding-profile-(contract|probe)|login-loading-contract|login-screen-contract|profile-retirement-contract|behavior-selection)$'`.
  Final runs used all three presets with
  `-R '^(gateway-selection-contract|onboarding-profile-(contract|probe))$'`.
- Profile contracts cover independent Python encoding/C++ reading and C++ encoding/
  Python decoding, plus a fresh probe process after publication. They check UTF-8,
  CRC/hash/schema/type/size failures, legacy preservation, mixed completion formats,
  diagnostic-release independence, missing roots, late reservations, no replacement,
  exact-path competing publication, POSIX permissions and successful staging cleanup.
- Frontend contracts check conflict and missing-directory retry, missing storage,
  write-before-choice file/live agreement, one-time guard and Return. A custom
  provider's message-only call creates no file; its later request uses the common
  writer and retains provider/schema identity. Pseudo-locale saved feedback draws.
  Actual resolved selections distinguish catalog-only edits from changed Lua and
  a missing custom provider. The first focused run caught a stale pseudo-locale
  key after removing temporary feedback; both catalogs were corrected before passes.
- Installed under `/tmp/hacker élite M8b5b install`. From /tmp, installed ICU/base
  passed gateway publication contracts on Cocoa/Metal with both Linux DEFCON and
  macOS original-map retail resources. Registration, asset-free app and both retail
  login smokes passed. The saved-feedback capture was inspected. The installed
  profile probe read a newly published checkpoint after the writer process exited.
  Installed base bytes, four examples and all three NOTICE copies match source.
- Source HEAD/status, 149 captured hashes and eight consulted inputs remain
  unchanged; the reference executable matches Ghidra SHA-256. JSON/Python syntax,
  affected-driver Ruff/format, documentation links, immutable inventory/architecture
  checksum and staged whitespace/byte review passed.

M8b5b is complete locally. Next: **M8b6 gateway explanation**, with preparation
before replacing the published-choice map. Connection/startup, M7c3 restoration,
M9 sessions and M10 audio remain pending. Hard-link support is required; unsupported
filesystems, short writes/close errors and cleanup failures were not fault-injected.
There is no power-loss durability or multi-writer case-alias guarantee. Linux,
Windows, arm64 macOS, minimum compilers, native runtime save/raster parity and full
language support were not tested. No personal profiles or retail data were changed.

## M8b6 gateway explanation, 2026-11-03

Successful gateway publication now opens the selected explanation, with immediate
native text and the public-server image. Frontend prepares its model and uploads
requested artwork before releasing the locked map. A failed destination retains
map/checkpoint; Yes retries without a second write, No returns to fresh login.
Successful Return clears live onboarding while preserving the file. Done/Enter
requests the still-pending connection sequence and never writes completion.

[Evidence](docs/evidence/gateway-explanation.md) records fresh exact-path Ghidra
identity, generated page 5, dialog/keyboard dispatch, Script34-before-page-6 order
and retained-server removal. The native reconstructed body matches 601 bytes/
SHA-256 exactly, including descriptive rent 300. The eight-path
[source record](docs/source-revisions/2026-11-03-gateway-explanation.json) reviews
composition and handoff; newer controller autosave/session work and later connection
phases are excluded. Doctor retains the known basename/path mismatch; exact-path
queries and PID 9614's Uplink.rep handles establish identity. No Ghidra mutation.

Base 0.16.0/runtime v16 add gateway-explanation-v1 and start/activate() -> nil.
Default Lua owns five native catalog IDs, the server-art choice and connection
intent. C++ supplies fixed geometry, validated staged effects, images/controls and
ownership through the same selected API as custom providers. Custom pages can
omit artwork or suppress presentation without resources. Only requested explanation
art loads here; the source's eager full connection bundle is deferred to consumers.
Earlier public-server pages still omit the native persistent image. Two temporary
saved-choice messages are removed; authored failure/pending-connection messages
make the current boundary explicit. Current examples/fixtures pin base 0.16.0.

HEONBD01's format stays fixed. Runtime/gameplay identity changes from v15, with no
automatic checkpoint conversion or playable restoration. M7c3/M9 must validate
identity and implement supported migration/state transport. Lua 5.5.1/numeric
patches, script API 1, dependencies and toolchain pins remain unchanged.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Pinned uv/CMake --parallel 2 builds passed for Dev, Release and ASan.
  `ctest --preset dev` passed **76/76**. Selected Release/ASan passed **10/10 each**
  with `-R '^(gateway-(explanation|selection)|registration|public-server-(membership|menu|about)|initial-loading|login-screen)-contract$|^onboarding-profile-(contract|probe)$'`.
  The final explanation contract passed **1/1 in all three presets** after its
  readback assertion correction. Final compiler/linker logs had no warnings; the
  existing HarfBuzz configure advisory remains. Full Release/ASan suites were not run.
- Contracts check native text/hash/geometry, immediate/passive body, opaque server
  RGB, visible text, Done/Enter/keypad/foreign-window/Escape routing, accepted image
  retention and scoped teardown. Custom French/no-art, suppression, frozen VM/source,
  cancellation, staged rollback and type/metadata/budget/glyph/layout/scope cases pass.
  Frontend checks publication-before-page, failed candidate retention, Yes retry,
  No/Return, old-map release and no fabricated connected stage/companion.
- Installed under `/tmp/hacker élite M8b6 install`. From /tmp, installed ICU/base
  passed gateway contracts on Cocoa/Metal with Linux DEFCON and macOS original-map
  retail resources. The new synthetic explanation contract also passed Cocoa/Metal.
  Registration, asset-free app and both retail login smokes passed. Explanation
  captures were inspected; both resource routes produce identical BMP bytes.
  Installed base bytes, four examples and three NOTICE copies match source.
- The first native synthetic pixel check expected window alpha 255 universally.
  Metal returned ARGB8888/source alpha 216, while the software RGB-only target
  reports 255; RGB matched in both. Pinned SDL source and official NONE/readback
  guidance confirmed the target-format distinction. The test now checks alpha by
  format; the renderer is unchanged. The full installed run passed after correction.
- Source HEAD/status, 149 captured hashes and eight consulted hashes remain
  unchanged; the retail executable matches Ghidra SHA-256. Documentation links,
  preserved inventory/architecture checksum, JSON/Python syntax, workflow YAML/
  embedded Python, affected-driver Ruff/format and staged whitespace/byte checks
  passed. Version-only catalog-login/message-box edits retain the same four
  pre-existing Ruff diagnostics. CI now configures 76 entries plus installed
  explanation checks; remote jobs were not run.

M8b6 is complete locally. Next: **M8b7 gateway connection**, beginning with the
recovered disconnect/departure/arrival contract and existing movement/image services.
Dialling, completion persistence, startup, M7c3 restoration, M9 sessions and M10 audio
remain pending. Native runtime/raster parity, whole-language support, Linux,
Windows, arm64 macOS and minimum compilers were not tested. No personal profiles
or retail data were changed.

## M8b7a gateway disconnect and movement, 2026-11-03

Done now opens a prepared scripted gateway connection scene. It starts with blank
status, disconnects the diagonal, moves the public server away and brings the gateway
behind the lock link. Arrival reports pending dialling. The selected checkpoint is
unchanged; no completion companion, world/session or audio is created. Missing future
gateway art retains explanation and Done for an explicit retry after closing the error.
Return prepares fresh login and drops live onboarding owners while preserving the file.

[Evidence](docs/evidence/gateway-connection.md) records fresh exact-path Ghidra
identity and Script34/35, missing-status caption behavior, timer-before-movement
order, strict deadlines and previous-sample branches. Disassembly proves x<640,
x>640 and x=640's no-follow-up case. Repeated departure uses current lock x+width+200,
where the source uses fixed 682. The seven-path
[source record](docs/source-revisions/2026-11-03-gateway-connection.json) documents
that deliberate native correction and excluded later source work. Doctor retains
the known basename/path mismatch; exact queries and PID 9614's project handles
establish identity. No Ghidra mutation or native executable run.

FirstLoading is renamed LoadingSequence. Explicit Initial/Gateway kinds share its
existing scoped VM, timer, caption, staged scene, Return and failure mechanisms.
LoadingScene adds bounded cache/bounds/removal/ordering; defaults and custom providers
use the same selected API. Default startup retains and uploads all needed images,
including future gateway art, before releasing explanation. Lua owns coordinates,
delays, branches, native caption ID and terminal intent; catalogs own display text.
Base 0.17.0/runtime v17 add gateway-connection-v1. Current examples/fixtures pin that
base release. The obsolete pending-connection entry is removed. HEONBD01, Lua/numeric
patches, script API 1 and dependency/toolchain pins stay fixed. v16 identities receive
no automatic conversion or playable restoration; M7c3/M9 retain that boundary.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`
  passed for Dev, Release and ASan. The same pinned CMake wrapper ran CTest.
  Full `ctest --preset dev` passed **77/77**. Selected Release and ASan passed
  **11/11 each**, using
  `-R '^(gateway-(connection|explanation|selection)|registration|public-server-(membership|menu|about)|initial-loading|login-screen)-contract$|^onboarding-profile-(contract|probe)$'`.
  Final gateway connection/selection contracts passed **2/2 in Dev** after adding
  resource-free suppression, pseudo rendering and the optional retail captures.
  The final builds include those checks. Full Release/ASan suites were not run.
  Compiler/linker logs have no warnings; the existing HarfBuzz configure advisory remains.
- Default checks cover blank entry, native geometry, strict/equality/wrapped clocks,
  one late phase per update, departure/arrival samples, repeated dynamic offset,
  exact-640 stop, caption completion, retained future art, link layering and one
  terminal intent. Custom checks cover French/frozen source/VM state, resource-free
  suppression, ordering, remove/recreate identity, rollback, cancellation and host/
  feature/type/result/work-limit failures. Pseudo status draws with fallback fonts.
  Frontend checks missing future art, Done retry, unchanged checkpoint bytes,
  pending feedback, Return and unrelated opaque storage. The first focused run
  exposed missing custom fixture catalog keys; the fixture was corrected before passes.
- `cmake --install build/dev --prefix '/tmp/hacker élite M8b7a install'` passed with
  the pinned wrapper. From /tmp, installed ICU/base passed the connection,
  explanation and registration contracts on Cocoa/Metal. Optional gateway checks
  passed with Linux DEFCON and macOS original-map retail resources, through Done,
  disconnect/departure/arrival, complete pending feedback and Return. Captures were
  inspected. Asset-free app and both retail login smokes passed. Installed base
  bytes, four examples and all three NOTICE copies match source.
- Source HEAD/status, 149 captured hashes and seven consulted hashes remain unchanged;
  the retail executable matches Ghidra SHA-256. JSON/Python syntax, workflow YAML/
  embedded Python, affected-driver Ruff/format, documentation links, immutable source
  inventory/architecture checksum and staged whitespace/byte review passed. Version-only
  catalog-login/message-box changes retain the same four baseline Ruff diagnostics.
  CI configures 77 entries plus installed connection checks; remote jobs were not run.

M8b7a is complete locally. Next: **M8b7b gateway dialling and acknowledgement**, using
the existing phone widget and selected Lua with a pending completion intent until
its storage consumer lands. Checked completion/startup, M7c3 restoration, M9 sessions
and M10 audio remain pending. Linux, Windows, arm64 macOS, minimum compilers, native
runtime/raster parity and whole-language support were not tested. No personal
profiles, retail data or original checkout state were changed.

## M8b7b gateway dialling and acknowledgement, 2026-11-03

The selected gateway rule now dials 127.0.0.1 through the existing phone widget,
restores the diagonal link, reveals native acknowledgement over 700 ms and waits
strictly more than 3500 ms before requesting completion. That request reports
pending checked completion/startup. The selected checkpoint stays unchanged; no
completion companion, session or audio is created.

[Evidence](docs/evidence/gateway-dialling.md) records fresh exact-path Ghidra
identity, Script35's nextscene 2, PhoneDialler clock/scanning, Script93 callback
before removal and Script36's deferred connection/startup actions. Disassembly
confirms truncated elapsed >109 ms. Native acknowledgement adds no ringout/pickup
request. Doctor retains the known basename/path mismatch; exact address queries
and PID 9614's project handles establish identity. Qualified-name queries hit the
tool's address parser and were retried by address. No Ghidra mutation or native run.
The four-path [source record](docs/source-revisions/2026-11-03-gateway-dialling.json)
excludes source completion writing/retry/session and audio work.

Shared PhoneDialler gains explicit image prefetch/view preparation. Default start
retains and uploads eighteen future keypad images before releasing explanation,
so missing art keeps Done retryable. LoadingSequence shares uptime/show/set/hide
hosts with gateway providers declaring gateway-connection-dialler-v1 and adds
cache_dialler/request_completion. Lua owns digit selection, pace, geometry and
acknowledgement policy; catalogs own text. The temporary request_dialler host and
pending-dialler entry are removed. Base 0.18.0/runtime v18 version these changes;
examples/fixtures pin the new base. HEONBD01, Lua/numeric patches, API 1 and dependency/
toolchain pins stay fixed. There is no automatic v17 conversion or playable restore.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Pinned `uv run --no-project --with cmake==3.28.4` CMake builds with
  `--build --preset PRESET --parallel 2` passed for Dev, Release and ASan.
  Full `ctest --preset dev` passed **77/77**. Selected Release/ASan passed
  **11/11 each**, using
  `-R '^(gateway-(connection|explanation|selection)|registration|public-server-(membership|menu|about)|initial-loading|login-screen)-contract$|^onboarding-profile-(contract|probe)$'`.
  Final `-R '^gateway-connection-contract$'` passed **1/1 in all three presets**
  after adding pseudo acknowledgement/cancellation. Full Release/ASan suites
  were not run. Compiler/linker logs have no warnings; the existing HarfBuzz
  configure advisory remains.
- Contracts check exact prefixes/highlights, immediate/zero-uptime first digits,
  109/110-ms equality, delayed single steps, link restoration/widget removal,
  700-ms reveal, strict 3500-ms handoff and one completion intent. Custom geometry/
  prefix, French text, hide/request rollback, missing feature, retired host, invalid
  prefix/digit/types and cancellation pass. Pseudo acknowledgement draws through
  Unicode/fallback layout. The first run exposed a test expecting a zero-duration
  caption immediately; the existing one-ms clamp was preserved and the assertion fixed.
- Installed with the pinned wrapper using
  `cmake --install build/dev --prefix '/tmp/hacker élite M8b7b install'`.
  From /tmp, installed ICU/base passed gateway connection, explanation and registration
  contracts on Cocoa/Metal. Both retail resource routes passed through live dialling,
  acknowledgement, complete pending feedback and Return, using Linux DEFCON and
  macOS original-map layouts. Captures were inspected. The final synthetic connection
  contract also passed Cocoa/Metal after its pseudo check was added. Asset-free app
  and both retail login smokes passed. Base bytes, four examples and three NOTICE
  copies match source. Checkpoint bytes/stage and unrelated opaque storage are preserved.
- Source HEAD/status, 149 captured hashes and four consulted hashes remain unchanged;
  the executable matches Ghidra SHA-256. JSON/Python syntax, affected-driver Ruff/format,
  documentation links, immutable inventory/architecture checksum and staged whitespace/
  byte review passed. Version-only catalog-login/message-box edits retain the same four
  baseline Ruff diagnostics. Existing CI includes the expanded driver; remote jobs
  were not run.

M8b7b is complete locally. Next: **M8b7c checked connection completion**, with
write-before-live-commit, explicit retry and identity preservation. Recover the
startup destination before replacing the scene; split persistence/startup if needed.
M7c3 restoration, M9 sessions and M10 audio remain pending. Linux, Windows, arm64
macOS, minimum compilers, native runtime/raster/audio parity and whole-language
support were not tested. No personal profiles, retail data or original checkout
state were changed.

## M8b7c checked gateway completion and retry, 2026-11-03

The selected completion request now validates the saved agent/gameplay identity and
publishes a connected `.tmp` companion before advancing live state. `.usr` is unchanged.
Matching completion is idempotent; legacy, corrupt, nonregular or mismatching records
are preserved. Failure keeps the scene and Retry, including after Close. Enter/keypad
Enter retries storage only, without automatic phase replay or per-update writes.
Success removes scene/status/dialler/retry controls and reports pending startup with
engine Return available. No world, session, preference or audio success is fabricated.

[Evidence](docs/evidence/gateway-completion.md) separates fresh native Script93/36
control flow from the source engine's completion persistence/retry extension. The
nine-path [source record](docs/source-revisions/2026-11-03-gateway-completion.json)
reviews profile matching, companion publication, Retry/Enter and teardown, with
controller/GameSession reads limited to startup dependencies. Exact-path metadata/
options/functions and PID 9614's project handles verify identity; doctor retains
the known basename/path mismatch. No Ghidra mutation or native executable run.

The existing HEONBD01 encoder and closed-file publisher are shared by creation and
completion. No backend abstraction or record conversion is introduced. C++ owns
integrity/recovery; the same selected Lua request reaches that consumer for defaults
and custom providers. Completion requests from start are consumed before another Lua callback can run. A custom provider's state-schema identity survives completion.
Base 0.18.1 identifies the new required English/pseudo UI catalogs; examples/fixtures
pin it. Lua, host signatures, API 1, runtime v18, HEONBD01 and dependency/toolchain pins
stay fixed. Resolved selection comparison with 0.18.0 without the new catalog entries
proves unchanged gameplay identity. The old pending-completion entry is removed.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Pinned `uv run --no-project --with cmake==3.28.4` CMake builds with
  `--build --preset PRESET --parallel 2` passed for Dev, Release and ASan.
  Final `ctest --preset dev` passed **77/77**. Final Release/ASan passed **11/11 each**
  with `-R '^(gateway-(connection|explanation|selection)|registration|public-server-(membership|menu|about)|initial-loading|login-screen)-contract$|^onboarding-profile-(contract|probe)$'`.
  An earlier Dev suite also passed before the start-request ordering refinement and
  catalog patch release; the final suite covers both. Full Release/ASan suites were
  not run. Final compiler/linker logs have no warnings; the existing HarfBuzz
  configure advisory remains. A fixture variable-name collision was corrected
  before passing builds.
- Storage contracts cover independent Python/C++ encoding/decoding, matching fields,
  gameplay/schema changes, catalog-only compatibility, legacy protection, missing/
  nonregular/corrupt inputs, unprivileged POSIX write denial, concurrent matching
  publication, idempotent bytes/mtime, permissions and owned cleanup. Python checks
  the connected companion and a fresh probe process after the writer exits.
- Frontend contracts cover failure-before-live-commit, retained Retry/art, Close,
  foreign-window/keypad retry, no automatic replay/write, one successful teardown,
  unchanged primary, cancellation and Return. Custom immediate completion suppresses
  a later callback deliberately set to fail; selected schema metadata survives.
  Pseudo success and Retry render through Unicode/fallback layout.
- Installed using the pinned wrapper with
  `cmake --install build/dev --prefix '/tmp/hacker élite M8b7c install'`.
  From /tmp, installed ICU/base passed connection/explanation/registration contracts
  on Cocoa/Metal. Both Linux DEFCON and macOS original-map retail routes passed
  through completion failure/Retry and saved feedback; captures were inspected.
  The installed profile probe read a connected checkpoint in a fresh process.
  Asset-free app and both retail login smokes passed. Installed base bytes, four
  examples and all three NOTICE copies match source.
- Source HEAD/status, 149 captured hashes and nine consulted hashes remain unchanged;
  the executable matches Ghidra SHA-256. JSON/Python syntax, affected-driver Ruff/
  format, documentation links, immutable inventory/architecture checksum and staged
  whitespace/byte review passed. Version-only catalog-login/message-box edits retain
  the same four baseline Ruff diagnostics. Existing CI includes the expanded drivers;
  remote jobs were not run.

M8b7c completion/retry is complete locally. Next: **M9a owned session initialization**,
followed by compatible session persistence and prepared boot handoff. Source
GameSession::open must restore or create/persist real state before choosing boot,
so PLAN now records that prerequisite explicitly. M8 startup and M7c3 restoration
remain incomplete. There is no power-loss durability or multi-file mutation/case-alias
protocol; short-write/close and cleanup faults were not injected. Linux, Windows,
arm64 macOS, minimum compilers, native runtime/raster/audio parity and whole-language
support were not tested. No personal profiles, retail data or original checkout
state were changed.

## M9a1 game calendar and selected date text, 2026-11-03

A standalone GameDate now validates/converts Uplink's twelve 30-day months and
uint32 serial range. Full-year, one-based fields replace TimeDate. The 1970 epoch
is a source-engine convention, separate from native Date fields and original saves.
The installed date probe encodes/decodes without data files and formats through
selected short/long/month catalogs when explicit ICU/pack inputs are supplied.

[Evidence](docs/evidence/game-calendar.md) records fresh native date carry/format
functions, constructor and raw month bytes, exact project/program identity and
known doctor path mismatch. The five-path
[source record](docs/source-revisions/2026-11-03-game-calendar.json) separates the
adapted value code from reference-only GameSession reads. The source warmup uses
this calendar, so PLAN splits it as M9a's first prerequisite. No world/session,
advancing clock, RNG, save schema or boot consumer is implemented here.

C++ owns calendar representation and checked conversion. Catalogs own field order,
month forms, punctuation and padding through two exact ICU number skeletons.
Month/pattern fallback remains per key and is exposed in probe metadata. Base
0.18.2 identifies the new calendar catalogs; current examples/fixtures pin it.
API 1, runtime v18, Lua/host signatures, HEONBD01 and toolchain/dependency pins stay
fixed. A previous-HEAD base comparison proves unchanged resolved gameplay identity
and provider record, despite the new catalogs/release. No gameplay rule is duplicated.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Pinned `uv run --no-project --with cmake==3.28.4` builds using
  `cmake --build --preset PRESET --parallel 2` passed for Dev, Release and ASan.
  `ctest --preset dev` passed **79/79**. Release selected **7/7** and ASan selected
  **8/8** passed. Both select
  `^game-date-|^message-(contract|probe)$|^catalog-format$|^base-catalog-contract$|^gameplay-pack-contract$`;
  ASan also selects `^behavior-selection$`. Full Release/ASan suites were not run.
  The final Dev C++ date contract was rebuilt and passed **1/1** after improving an optional
  assertion's failure path. Final compiler/linker logs have no warnings; the existing
  HarfBuzz configure advisory remains. An initial redundant resource link was removed.
- Calendar checks cover explicit epoch/maximum/reference values, every representable
  day's endpoints, all month rollovers, February 30, rejected day 31/ranges/overflow
  and strict CLI parsing. Formatting covers all twelve English months, exact native
  reference text, pseudo text, selected reordered French patterns, missing-month
  provider/fallback metadata and locale/timezone independence. Number-style checks
  cover ungrouped years, padding without truncation, explicit Arabic digits and
  unsupported-format rejection. Initial French-grouping/bare-Arabic-digit assumptions
  were corrected in fixtures; no formatter fallback was introduced.
- Installed with the pinned wrapper using
  `cmake --install build/dev --prefix '/tmp/hacker élite M9a1 install'`.
  From /tmp, the installed date and formatter drivers passed **4/4 and 7/7 Python
  cases**, respectively. A copied probe alone converts dates without ICU data/packs;
  explicit missing formatting data fails without output. The asset-free installed
  app's native-default window smoke passed. Base bytes, four examples and all three
  NOTICE copies match source. No retail assets are needed or read by these checks.
- New date-driver Ruff and date/formatter-driver formatting checks passed. Other
  version-only driver checks passed; the same seven pre-existing diagnostics remain
  across message-probe, catalog-login and message-box drivers. JSON/Python syntax
  and CI YAML/embedded Python parse checks passed.
  Installed date checks are added to the existing Linux/GCC, Windows/MSVC and macOS/
  AppleClang jobs; remote CI was not run.
- Source HEAD/status, 149 captured hashes and five consulted hashes remain unchanged.
  Documentation links, immutable inventory/architecture checksum and complete staged
  whitespace/byte review passed.

M9a1 is complete locally. Next: recover seed/RNG semantics and build the selected
complete session candidate under M9a, then persistence and prepared boot handoff.
M8 startup and M7c3 restoration remain incomplete. Linux, Windows, arm64 macOS,
minimum compilers, live clock behavior, native runtime/raster/audio parity and
whole-language support were not tested. No personal profiles, retail files or
original checkout state were changed.

## M9a2 owned RNG and selected starting date, 2026-11-03

The new session probe invokes the selected starting-date rule with explicit input
RNG state and returns a checked date and final generator state. C++ owns checked
conversion/randomness and works on a copy; Lua owns the February-to-March warmup,
hours-before-minutes draw order and termination. Failure/cancellation cannot
advance caller state or invoke a default fallback. No session or live clock is
created, saved or activated by this boundary.

[Evidence](docs/evidence/session-start-date.md) records fresh World constructor,
NewGame, NumberGenerator, Date::SetDate/Before and exact identity queries, with
the known doctor basename mismatch. Native startup runs world/mission updates and
extra draws; the portable source subset deliberately omits them and uses Common's
integer generator. Neither native RNG sequence/distribution nor exact timestamp
parity is claimed. The five-path
[source record](docs/source-revisions/2026-11-03-session-start-date.json) separates
adopted algorithm/rule inputs from deferred SessionState/open/save work. Common
files outside the original inventory receive inspected hashes with null baselines.

SessionRandom retains the scrambled uint32 state, source xorshift/multiply/modulo
mapping and zero-seed-to-one construction. Checked inclusive int32 ranges use a
64-bit width; invalid ranges consume no draw and singleton ranges consume one.
Saved-state validation must reject invalid zero state before construction. No
Common runtime, OSystem, recorder, host time or Lua math.random is imported.
Base 0.19.0/runtime v19 identify session-start-date-v1, exactly choose() -> integer,
and checked random/date hosts. Existing examples/fixtures update exact dependencies.
API 1, Lua/numeric patches, HEONBD01 and dependency/toolchain pins stay fixed.
Gameplay identity changes; prior v18 checkpoints require explicit compatibility
work in M9b. No new display strings or persisted provider schema are introduced.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Pinned `uv run --no-project --with cmake==3.28.4` builds using
  `cmake --build --preset PRESET --parallel 2` passed for Dev, Release and ASan.
  `ctest --preset dev` passed **81/81**. Release/ASan selected **11/11 each** with
  `-R '^session-start-date-|^game-date-contract$|^behavior-(selection|lifecycle)$|^gameplay-pack-(contract|probe)$|^script-(program-contract|probe)$|^onboarding-profile-(contract|probe)$'`.
  Full Release/ASan suites were not run. Final compiler/linker logs have no warnings;
  the existing HarfBuzz configure advisory remains.
- C++ checks cover independent RNG vectors, full signed/singleton intervals,
  failed-range preservation, zero normalization, deterministic replay, pre-cancel
  and failure after a draw without caller mutation. Python compares six explicit
  seeds against an independent expected date/state, native bounds and calendar;
  custom policy accepts February 30, preserves typed arguments and rejects bad
  hosts, exports, features, results, top-level calls and runaway scripts. Catalog
  edits/host locale/timezone preserve chosen date, RNG and gameplay identity.
  Initial fixture assumptions about qualified provider IDs and existing VM error
  wording were corrected. A check issued before new binaries existed was rerun
  after the build; the completed checks use the built executables.
- Installed using the pinned wrapper with
  `cmake --install build/dev --prefix '/tmp/hacker élite M9a2 install'`.
  From /tmp, the installed session driver passed **6/6 Python cases** with installed
  ICU/base. All four installed example selections report runtime v19. Asset-free
  and both retail-layout installed login smokes passed using native SDL defaults;
  an unrelated synthetic opaque profile stayed unchanged. Base bytes, examples
  and three NOTICE copies match source. The new probe requires no retail assets.
- New/affected-driver Ruff and new-driver formatting checks passed. The same four
  baseline diagnostics remain in the version-only catalog-login/message-box edits.
  Affected JSON/Python syntax and CI YAML/embedded Python parse checks passed.
  Existing Linux/GCC, Windows/MSVC and macOS/AppleClang jobs now include the installed
  session driver; remote CI was not run.
- Source HEAD/status, 149 captured hashes and five consulted hashes remain unchanged.
  Previous v18 versus installed v19 selection comparison verifies changed identity,
  one added starting-date provider and preserved earlier provider mappings.
  Documentation links, immutable inventory/architecture checksum and complete staged
  whitespace/byte review passed.

M9a2 is complete locally. Next: **M9a3 complete candidate initialization**, including
connected gameplay identity, seed acquisition, selected mask/known hosts, gateway/
account defaults, welcome mail and test mission. Carry the same owned RNG through
all earlier draws into this selected date rule and publish only a fully valid
candidate. Live time, M9b persistence, M8 boot/startup and M7c3 restoration remain
pending. Linux, Windows, arm64 macOS, minimum compilers, native world/RNG/runtime/
raster/audio parity and whole-language support were not tested. Personal profiles,
retail files and the original checkout remain unchanged.

## M9a3 complete supported starting state, 2026-11-03

The session probe now prepares a complete validated candidate from a compatible
connected checkpoint, selected content, explicit RNG and a map mask. It owns the
supported six-host world, gateway inventory/account, links/codes, date/RNG, initial
mail/mission and draft. Caller inputs and files remain unchanged on failure.
Selected Lua owns defaults, placement/order and delivery. Each display reference
retains its producing behavior, key and typed arguments for authorized localized
rendering. The map and session share one selected coordinate rule.

[Evidence](docs/evidence/session-creation.md) records fresh Ghidra identity,
player/hardware/software, masks/coordinates, bank and delivery reads. Script33
passes cash 0 plus loan 3000, yielding final balance/loan 3000/3000. The
[twelve-path source record](docs/source-revisions/2026-11-03-session-creation.json)
separates adapted state/validation/scan contracts from reference-only inputs.
This preserves the source subset and portable RNG; full native World generation,
RNG sequence/distribution and exact startup-date parity are not claimed.

Base 0.20.0/runtime v20 add gateway-locations-v1 and session-initialize-v1.
API 1, Lua/numeric patches, HEONBD01 and dependency/toolchain pins remain fixed.
Earlier gameplay identities need explicit migration. Seed acquisition uses
std::random_device; persistence retry must retain the prepared candidate. Inspection
JSON omits passwords/access-code values and is not a save schema.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Pinned `uv run --no-project --with cmake==3.28.4` builds with
  `cmake --build --preset PRESET --parallel 2` passed for Dev, Release and ASan.
  Full Dev passed **83/83**. Release/ASan selected **11/11 each** using
  `-R '^session-(creation|start-date)-|^gateway-selection-contract$|^onboarding-profile-(contract|probe)$|^behavior-(selection|lifecycle)$|^gameplay-pack-contract$|^base-catalog-contract$'`.
  After final mission-field consistency and text-origin refinements, rebuilt all
  three and reran `-R '^session-creation-'`, **2/2 each**. Full Release/ASan suites
  were not run. Compiler/linker logs have no warnings; the existing HarfBuzz
  configure advisory remains.
- C++ checks cover all sixteen gateway slot/map choices, complete values,
  deterministic replay, cancellation/failure preservation and invalid references,
  inventory, mission arguments and text authority. Python independently encodes
  checkpoints/masks and predicts host/account/date/RNG results. It checks occupied
  placement's 33-attempt bound, excluded borders, custom policy/shared coordinates,
  locales, incompatible records, unchanged files and automatic seed acquisition.
- Installed with the pinned wrapper using
  `cmake --install build/dev --prefix '/tmp/hacker élite M9a3 install'`.
  From /tmp, final installed candidate checks passed **6/6 Python cases** with
  installed ICU/base. Disposable connected profiles exercised Linux/GOG DEFCON and
  macOS original-map retail masks; each replayed identically without changing inputs.
  Asset-free native-default SDL lifecycle and all four installed example selections
  passed. Base/example bytes and three NOTICE copies match source. These retail
  resource checks ran on macOS, not on Linux or the native game executable.
- The shared-coordinate map contract also passed with native **Cocoa/Metal** using
  installed ICU/base. This checks map presentation, not new mail/mission UI.
  New/affected Python Ruff and new-driver formatting checks passed, apart from the
  same four pre-existing diagnostics in version-only catalog-login/message-box edits.
  Affected JSON/Python syntax, CI YAML/embedded Python, documentation links,
  immutable inventory/architecture checksum and staged diff checks passed.
  CI includes installed creation checks; remote Linux/GCC, Windows/MSVC and
  macOS/AppleClang jobs were not run.
- Original source HEAD/status, 149 captured hashes and twelve consulted hashes
  remain unchanged. The on-disk native executable matches the recorded SHA-256.

M9a3 is complete locally. Next: **M9b compatible session persistence**, restoring
saved values and provider identity without rerunning initialization or delivery.
Live ownership, clock advancement, M8 boot/startup, M7c3 restoration, tutorial/tasks,
mail sending and mission execution remain pending. Linux, Windows, arm64 macOS,
minimum compilers and native runtime/raster/audio parity were not tested. Personal
profiles, retail files and the original checkout remain unchanged.

## M9b1 compatible session records, 2026-11-03

HESESS01 now encodes and restores the complete supported SessionState through a
version-1 strict UTF-8 JSON frame with CRC32 and a 4-MiB limit. It reuses HEONBD01
profile validation and retains gameplay/schema identity, diagnostic releases,
nonzero generation/RNG, typed text origins, inventory, account, routes, mail,
mission and draft. Failure returns no state and changes no inputs or files.
The installed --restore probe validates an explicit record against a connected
checkpoint and selected content, then prints redacted inspection JSON.

[Evidence](docs/evidence/session-record.md) records fresh native SaveGame and both
App::LoadGame overloads plus Game::LoadGame, exact identity and the known doctor
basename mismatch. Native encrypted world transport and time-based libc reseeding
are not adopted. The [five-path source comparison](docs/source-revisions/2026-11-03-session-record.json)
separates supported field/integrity/open contracts from the Common serializer,
UPLKSESS, source slot publication and live owner. The GPL notice remains in the
new codec. Native/ScummVM saves remain unsupported.

Restore executes no initialization/date/delivery rules and preserves saved
connection fields; later live-open policy owns disconnect/reset. Catalog-only
and diagnostic release edits preserve compatibility when keys/signatures remain
valid. Gameplay changes/missing providers fail without default substitution.
Required persistent provider state fails explicitly until its export/import API
exists. Base 0.20.0/runtime v20, API 1, Lua/numeric patches, HEONBD01 and toolchain/
dependency pins remain unchanged. Wire versioning is separate from the VM contract.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Pinned `uv run --no-project --with cmake==3.28.4` builds with
  `cmake --build --preset PRESET --parallel 2` passed for Dev, Release and ASan.
  Focused CTest passed **8/8 each** using
  `-R '^session-(record|creation|start-date)-|^onboarding-profile-(contract|probe)$'`.
  After final record-wide NUL/agent-name checks, rebuilt and reran
  `-R '^session-record-'`, **2/2 each**. Full suites were not run.
  Compiler/linker logs have no warnings; the existing HarfBuzz advisory remains.
- C++ round-trips populated state with multiple messages, binary32 software,
  signed values, fractional/integral-valued number arguments, routes, credentials
  and Unicode draft. Failed decoding preserves an earlier candidate. Python
  independently builds frames/payloads and checks numeric/type/range errors,
  duplicate keys/depth/UTF-8/NUL, checksums, foreign versions/formats, bad identity,
  catalog/release compatibility and changed/missing gameplay. Startup modules that
  all throw still restore, proving no rule execution. Initial fixture feature and
  schema metadata omissions were corrected before final verification.
- Installed with the pinned wrapper using
  `cmake --install build/dev --prefix '/tmp/hacker élite M9b1 install'`.
  Final installed restore checks passed **5/5 Python cases** from /tmp against
  installed ICU/base, including explicit UTF-8 I/O. Asset-free native-default SDL
  lifecycle passed; installed base/
  example bytes and three NOTICE copies match source. Installed gameplay identity
  matches M9a3. No retail assets are needed or newly checked in this slice.
- New-driver Ruff/formatting, affected Python/JSON syntax, CI YAML/embedded Python,
  documentation links and immutable inventory/architecture checksum checks passed.
  The driver explicitly uses UTF-8 for Windows text I/O. Existing Linux/GCC,
  Windows/MSVC and macOS/AppleClang CI now include installed record checks;
  remote CI and minimum compiler versions were not tested.
- Source HEAD/status, 149 captured hashes and five consulted hashes remain
  unchanged. Fresh on-disk native SHA-256 matches the recorded identity.
  Complete staged diff/whitespace/byte review passed.

M9b1 is complete locally for the record transport. Next: **M9b2 generation-checked two-slot storage**,
including recoverable corruption, hard compatibility errors, first-save/stale-write
checks, private publication and explicit failure/retry. Live ownership, clock,
M8 boot/startup and M7c3 restoration remain pending. Linux, Windows, arm64 macOS,
native runtime/raster/audio parity and full language support were not tested.
Personal profiles, retail files and the original checkout remain unchanged.

## M9b2 session slots and publication, 2026-11-03

SessionStorage now publishes supported HESESS01 records as NAME.state0/state1 in
an explicit existing directory. Each operation rechecks connected onboarding and
frozen content. Load selects the highest valid generation, reports recognized-frame
recovery and performs no writes. Equal generations, incompatible/foreign records,
valid-checksum semantic/text failures and filesystem errors remain explicit errors.
Only absent slots mean no state; corruption cannot trigger regeneration.

Save checks the caller's generation, encodes a copy, writes/flushes/closes a staging
file below the root, rechecks the checkpoint/slot snapshot and renames to the other
slot. It never replaces the selected record. Only success advances caller generation;
other values, including date/RNG and deliveries, remain unchanged. Cleanup warnings
do not undo publication. Retrying retains the prepared candidate. The new installed
storage probe provides explicit --create, --load and --save-current operations.

[Evidence](docs/evidence/session-storage.md) records fresh native SaveGame/LoadGame,
verified identity, the known doctor basename mismatch and official filesystem/MSVC
guidance. The [five-path source comparison](docs/source-revisions/2026-11-03-session-storage.json)
adapts slot/generation and connected-agent contracts, retaining the GPL notice.
Common storage/serialization and native/UPLKSESS import are excluded. Recovery is
stricter than source generic invalid-slot fallback to preserve pack compatibility.
Base 0.20.0/runtime v20, API 1, Lua/numeric patches, HESESS01/HEONBD01 and dependency/
toolchain pins stay fixed. No Lua filesystem capability or new game rule/text exists.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Pinned `uv run --no-project --with cmake==3.28.4` builds with
  `cmake --build --preset PRESET --parallel 2` passed for Dev, Release and ASan.
  Final focused CTest passed **11/11 each**, using
  `-R '^session-(storage|record|creation|start-date)-|^onboarding-profile-(contract|probe)$|^profile-retirement-contract$'`.
  The final portable-path driver refinement passed **2/2 Dev storage checks**
  and **8/8 installed cases** again. Full suites were not run. Compiler/linker logs
  have no warnings; the existing HarfBuzz configure advisory remains.
- C++ checks cover alternation, restart with changed fields, stale callers,
  unchanged selected bytes and failed-save retry without reseeding/redelivery.
  POSIX RLIMIT_FSIZE/SIGXFSZ injection forces real partial writes on first and later
  saves; both preserve caller and published records, remove owned staging and retry
  successfully. This injection is excluded on Windows. The shared contract also
  covers a nonregular destination failure/retry without POSIX-only APIs.
- Installed with the pinned wrapper using
  `cmake --install build/dev --prefix '/tmp/hacker élite M9b2 install'`.
  Installed driver passed **8/8 Python cases** from /tmp with installed ICU/base.
  It independently constructs frame damage, incompatible records and conflicts;
  checks generation limits, canonical names, hard links/symbolic slots, fresh
  completion, private POSIX file modes and preservation of orphan staging files.
  Custom startup scripts that throw still load/save, proving no rule execution.
- Additional installed checks saved/restarted the UTF-8 agent Élodie, preserved
  original checkpoint bytes and verified locale rejection occurs before publication.
  Asset-free native-default SDL lifecycle passed. Base/example bytes and three
  NOTICE copies match source; installed gameplay identity matches M9a3. No retail
  assets are needed or newly checked in this storage slice.
- New-driver Ruff/formatting, affected Python/JSON syntax, CI YAML/embedded Python,
  local documentation links, immutable inventory/architecture checksum and staged
  diff checks passed. Linux/GCC, Windows/MSVC and macOS/AppleClang CI include the installed storage driver; remote CI was not run.
- Original source HEAD/status, 149 captured hashes and five consulted hashes remain
  unchanged. Native disk SHA-256 and PID 9614's Uplink.rep handles were reverified.

M9b2 is complete locally for the supported storage boundary. Next: **M9c prepared live session
ownership**, then gateway boot/startup and M7c3 restoration routing. An existing
quiescent directory is required; snapshots are not multiwriter locking/CAS. POSIX
files/staging use 0600/0700; Windows inherits the directory ACL. Concurrent access,
Windows ACL enforcement, fsync/power-loss durability, Linux/Windows/arm64 macOS and
minimum compilers were not tested. Live clock, automatic saves/logoff and boot
remain pending. Personal profiles, retail files and the original checkout are
unchanged.

## M9c1 prepared session ownership, 2026-11-03

SessionOpening now owns a pending model and bound store across destination/save
failure. GameSession owns active state at a stable address. Preparation reads
compatible records before considering creation, so restore never invokes the mask,
seed source or starting rules. Only absent state calls the synchronous factory.
It prepares disconnected/localhost-route state while preserving savedRoute, boot,
date/RNG and all other saved values. No files or live state change during preparation.

Publication rechecks the original canonical restored snapshot or saves the retained
new candidate before transferring ownership. Failure preserves both old active and
pending state; success consumes preparation once. No allocation/validation follows
a successful save. Cancellation is checked before commit, not after committed storage.
The installed storage probe adds --open; its owner lives for that invocation.
Frontend boot/startup remains unavailable until the real destination is integrated.

[Evidence](docs/evidence/session-opening.md) records fresh native LoadGame,
Disconnect/Reset and exact identity, with the known doctor basename mismatch.
The [seven-path source record](docs/source-revisions/2026-11-03-session-opening.json)
separates adapted open/ownership from reference-only controller/storage checks.
The source GPL notice remains. Native reset clears active locations/adds home;
full log/security/trace side effects and world restoration are outside the source
subset. Standalone separates preparation/publication and retains failed candidates
instead of repeating source creation. Common/OSystem, clock/autosave/logoff and
GUI integration are excluded. No new rule, text, Lua host, pack/runtime, wire or
dependency/toolchain version is introduced; base 0.20.0/runtime v20 remain fixed.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Pinned `uv run --no-project --with cmake==3.28.4` builds with
  `cmake --build --preset PRESET --parallel 2` passed for Dev, Release and ASan.
  Final focused CTest passed **13/13 each**, using
  `-R '^session-(opening|storage|record|creation|start-date)-|^onboarding-profile-(contract|probe)$|^profile-retirement-contract$'`.
  Full suites were not run. Compiler/linker logs have no warnings; the existing
  HarfBuzz configure advisory remains.
- C++ checks cover abandonment, invalid factories, diagnostic-release compatibility,
  cancellation, failed first-save retry, old live state preservation, preparation
  consumption and store binding/lifetime. Newer and same-generation saved edits
  reject stale restores; successful restore writes nothing and preserves saved
  values apart from its active connection. Existing storage checks continue to
  force real POSIX partial writes. A fixture initially tried to mutate the const
  cancellation view; it now signals through its owning mutable flag.
- Installed with the pinned wrapper using
  `cmake --install build/dev --prefix '/tmp/hacker élite M9c1 install'`.
  From /tmp, installed opening checks passed **4/4 Python cases** with installed
  ICU/base. They check first save, read-only restarts with missing masks/invalid
  seeds, one initial delivery, route reset/recovery, hard errors before creation,
  locale-independent state and custom startup modules that throw without execution.
- Additional installed checks created/opened the UTF-8 agent Élodie, restored it
  without a mask/seed, preserved checkpoint bytes and rejected bad locale formatting
  before publication. Asset-free native-default SDL lifecycle passed. Base/example
  bytes and three NOTICE copies match source; gameplay identity matches M9a3.
  No retail assets are needed or newly checked in this ownership slice.
- New-driver Ruff/formatting, affected Python/JSON syntax, CI YAML/embedded Python,
  documentation links, immutable inventory/architecture checksum and staged diff
  checks passed. Existing Linux/GCC, Windows/MSVC and
  macOS/AppleClang CI include installed opening checks; remote CI was not run.
- Source HEAD/status, 149 captured hashes and seven consulted hashes remain
  unchanged. Native disk SHA-256 and PID 9614's Uplink.rep handles were reverified.

M9c1 is complete locally for the prepared owner foundation. Next: **M9c2 frontend boot/startup**,
installing a prepared destination after successful session publication, then M7c3
restoration routing. The application does not yet own this model through its live
frontend. Clock advancement, autosave/logoff and desktop remain pending. Storage
still requires quiescent access, with no Windows ACL management or power-loss
claim. Linux, Windows, arm64 macOS, minimum compilers and native runtime/raster/audio
parity were not tested. Personal profiles, retail files and the original checkout
remain unchanged.

## M9c2a selected gateway boot, 2026-11-03

GatewayBoot now runs the selected session.boot provider through a real SDL view.
The base Lua rule owns download thresholds, fourteen check captions and delays;
catalogs own all visible wording and the typed integer percent. C++ supplies
bounded presentation, strict timer-before-resize order and scoped lifetime.
Completion freezes work, retains rows and emits one intent. Failed providers
preserve the preceding frame and Return; cancellation revokes pending work.

[Evidence](docs/evidence/gateway-boot.md) records fresh native Script36/40/41/42,
timer/resize reads, exact binary identity and the known doctor basename mismatch.
The [five-path comparison](docs/source-revisions/2026-11-03-gateway-boot.json)
records source provenance; the source GPL notice is retained. This separates boot
presentation from frontend publication and completion save/retry in M9c2b. It does
not advance the session clock, change hardware/RNG/delivery or set bootComplete.

Base 0.21.0/runtime v21 add gateway-boot-v1 and its selected behavior/hosts. Existing
examples and fixtures update their exact dependency. Both wire versions, Lua/numeric
patches, script API 1 and dependency/toolchain pins remain unchanged. Gameplay identity
changes; coherent v20 checkpoints reject until explicitly migrated. Catalog-only
compatibility remains. The [pack guide](docs/CONTENT_PACKS.md#implemented-m9c2a-gateway-boot)
documents authoring and the bounded operations.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- All three builds passed with `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`, for Dev, Release and ASan. Compiler/linker logs contain no warnings; the existing HarfBuzz configure advisory remains.
- `ctest --preset dev --parallel 2 --output-on-failure` through the pinned wrapper passed **90/90**. Release and ASan passed **19/19 each** with the same wrapper and `-R '^gateway-(boot|connection|explanation|selection)-contract$|^session-(opening|storage|record|creation|start-date)-|^gameplay-pack-contract$|^behavior-lifecycle$|^script-program-contract$|^base-catalog-'`. Their full suites were not run.
- Boot checks cover equality/wrapping deadlines, prior-frame sampling, all eighteen package bands, late-frame retention, prior-row OK order, both final delays, one-time intent, custom French text/formatting, suppressed defaults, rejected hosts/contracts, script budgets, staged failure and cancellation. SDL pixel reads confirm bar/check drawing. Initial fixture errors and implicit Lua returns were corrected before the passing runs; exports explicitly return nil and percent uses the supported integer skeleton.
- Installed with `cmake --install build/dev --prefix '/tmp/hacker élite M9c2a install'` through the pinned wrapper. From /tmp, the built boot harness passed against installed base/ICU using both dummy/software and native Cocoa/Metal. No retail assets were used. Installed asset-free application lifecycle also passed.
- Installed opening rejected a coherent checkpoint made from the preceding v20 selection before reading an absent mask or parsing an invalid seed; checkpoint bytes stayed unchanged. Base/example bytes and all three NOTICE copies match source. Installed gameplay SHA-256 is `c35652edf2d5ef3d48337d59e585de143f5cc5d39e8c91fe4bcf38c37738fc86`.
- Driver Ruff/formatting, affected Python/JSON, CI YAML/embedded Python, documentation links, immutable inventory/architecture checksum and staged diff checks passed. Existing three-platform CI adds the boot harness against installed content; remote jobs were not run.
- Source HEAD/status, 149 captured file hashes and all five consulted hashes remain unchanged. The native disk hash and PID 9614's Uplink.rep handles were reverified. No Ghidra mutation or native runtime execution was performed.

M9c2a is complete locally. Next: **M9c2b frontend session/boot handoff**, retaining
SessionOpening across destination/save failure and consuming startup once, then
checked boot completion/retry and M7c3 restoration routing. The interactive login
completion path still reports pending startup. Desktop, clock/autosave/logoff,
done.wav/audio and provider-state transport remain pending. Linux, Windows,
arm64 macOS, minimum compilers and native raster/audio/gameplay parity were not
tested. Personal profiles, retail inputs and the original checkout remain unchanged.

## M9c2b frontend session startup, 2026-11-03

New User now enters real selected boot after checked connection completion and
session publication. Frontend owns GameSession independently of screens and retains
SessionOpening across destination/save failure. The backend binds the explicit
--profiles root. Only absent state reads a mask, acquires a seed and runs creation.
The selected VM/view and unpresented first frame prepare before publication; ownership
then transfers and UI clocks rebase without another Lua call or allocation.

Retry after a connected checkpoint skips its write and never replays acknowledgement.
Complete candidates survive repeated save failure; bad destination preparation never
publishes a session. Return first prepares login, then releases pending/active owners
without rewriting files. Boot completion currently consumes one intent and keeps
bootComplete=false with explicit desktop-unavailable feedback. A stored booted session
is preserved and rejected until its destination exists. M9c2c now explicitly depends
on real desktop entry; login restoration routing can proceed next.

[Evidence](docs/evidence/session-startup.md) records fresh Script36/42 and App::LoadGame,
exact native identity and the known doctor basename mismatch. The
[three-path comparison](docs/source-revisions/2026-11-03-session-startup.json) records
source lifecycle references; existing standalone owners are reused with no extra
ScummVM backend copied. Authored session.open.* and session.boot.* feedback covers
resource/content/boot preparation, storage, incompatibility and unsupported state.
Base 0.21.0/runtime v21, API 1, wire versions and dependencies/toolchains remain fixed.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed through `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`. Compiler/linker logs have no warnings; the existing HarfBuzz configure advisory remains.
- Final focused CTest passed **25/25 each** through the pinned wrapper with `ctest --preset PRESET --parallel 2 -R '^session-(startup|opening|storage|record|creation|start-date)-|^gateway-(boot|connection|explanation|selection)-contract$|^registration-contract$|^login-(screen|loading|actions|input|pointer)-contract$|^onboarding-profile-(contract|probe)$|^profile-retirement-contract$|^message-box-contract$'`. Full suites were not run in this slice.
- New frontend journeys check first save before boot, one initial delivery, missing-mask/no-storage retry, bad boot preparation/abandonment, read-only restore without a mask, preserved booted-state rejection, UTF-8 agent Élodie, custom French boot, one-time feedback and Return. POSIX checks force a real partial first write, then retry the retained candidate with the mask absent and an intervening nonregular-slot failure. Windows excludes resource-limit injection.
- The first checks exposed overlong pseudo-locale feedback and an assertion before caption reveal; messages now fit the fixed dialog and the check waits for visible text. A separate boot contract checks clock rebasing across publication. Existing connection checks now cover retained startup retry after checkpoint completion.
- Installed with the pinned wrapper using `cmake --install build/dev --prefix '/tmp/hacker élite M9c2b install'`. From /tmp, the built startup harness passed against installed base/ICU with dummy/software and native Cocoa/Metal. Installed asset-free application lifecycle also passed. No retail assets or personal saves were used.
- An installed M9c2a v21 session restored through the new install with the mask absent and seed invalid. State, record bytes and timestamps stayed unchanged. Base/example bytes and three NOTICE copies match source. Gameplay identity remains `c35652edf2d5ef3d48337d59e585de143f5cc5d39e8c91fe4bcf38c37738fc86`.
- Driver Ruff/formatting, affected JSON/Python, CI YAML/embedded Python, documentation links, immutable inventory/architecture checksum and staged diff checks passed. Existing three-platform CI includes the built startup harness against installed content; remote jobs were not run.
- Source HEAD/status, 149 captured hashes and the three consulted hashes remain unchanged. Native disk SHA-256 and PID 9614's Uplink.rep handles were reverified; no Ghidra mutation or native runtime execution was performed.

M9c2b is complete locally for session publication and boot entry. Next: **M7c3 login
restoration routing** to the available selected/connected destinations. Recover the
session clock and minimum real desktop entry before M9c2c completion save/retry.
M8/M9 remain open. Clock/autosave/logoff, full desktop/navigation, audio and provider-
state transport remain pending. Linux, Windows, arm64 macOS, minimum compilers and
native raster/audio/gameplay parity were not tested. The original checkout, retail
inputs and personal profiles remain unchanged.

## M7c3a compatible login restoration, 2026-11-03

Proceed now resumes compatible selected checkpoints into explanation and connected,
unbooted sessions into boot. Code is not authentication. Selected Lua opts into
login-restore-v1 and can defer/suppress restoration; its guarded request carries no
credentials, path or identity override. C++ checks fresh canonical gameplay/schema
identity and prepares the destination before replacing login. Legacy records,
mismatches and required saved provider state fail explicitly without rewriting files.

Frontend retains pending profile/session ownership separately from active state.
Missing assets, bad providers and publication failure keep login/fields and explicit
Proceed retry. A complete candidate survives save/destination failure without another
mask, seed or initialization. New User abandons it only after preparing its next
screen. Existing saved sessions restore without writes; booted records remain
unchanged until real desktop entry. Synchronous loading, native save import,
loading animation/music and provider-state transport remain separate work.

[Evidence](docs/evidence/login-restore.md) records fresh native Proceed/Script91/
App::LoadGame identity and ownership. The
[two-path comparison](docs/source-revisions/2026-11-03-login-restore.json) records
source Name-only and prepare-before-promotion boundaries; no extra ScummVM backend
is copied. Base 0.22.0/runtime v22 advance the host/default contract. Earlier v21
records require a matching installation or explicit migration and remain unchanged.
API 1, wire versions, Lua/numeric patches and dependency/toolchain pins stay fixed.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed through the pinned CMake wrapper.
- Full Dev CTest passed **92/92** with `uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure`. Release and ASan focused CTest passed **26/26 each**, using `ctest --preset PRESET --parallel 2 -R '^session-(startup|opening|storage|record|creation|start-date)-|^gateway-(boot|connection|explanation|selection)-contract$|^registration-contract$|^login-(restore|screen|loading|actions|input|pointer)-contract$|^onboarding-profile-(contract|probe)$|^profile-retirement-contract$|^message-box-contract$'` through the same wrapper.
- New journeys cover selected continuation/restart, UTF-8/pseudo-locale connected restore without a mask, saved state/RNG/credential preservation with unrelated entered Code, resource/provider/save failures, explicit retry, New User abandonment and unchanged booted records. POSIX partial-write injection proves retained-candidate retry; Windows excludes resource-limit injection.
- Custom French/deferred/silent providers, invalid results/effects/scope, missing feature, forced legacy/mismatch/state requests, one-shot intent, cancellation and unrelated modal ownership passed. Read-only paths preserve bytes/timestamps. Two fixture errors, invalid age and overlapping ICU owners, were corrected before passing runs.
- Installed through the pinned wrapper to `/tmp/hacker élite M7c3 install`. From /tmp, the built restoration harness passed against installed base/ICU with dummy/software and native Cocoa/Metal. Installed asset-free lifecycle passed. No retail assets or personal saves were used.
- A v21 session made by the preceding install fails v22 compatibility before missing-mask/invalid-seed work, with bytes/timestamps unchanged. Base/example bytes and three NOTICE copies match. Installed gameplay SHA-256 is `78f4a453899b4108007f429b6a13addd23b5509279fb8df1f3fc90e241b4cc10`.
- Driver Ruff/formatting, changed JSON/Python, CI YAML/embedded Python, 1,214 documentation targets, immutable inventory/architecture checksum and staged diff checks passed. Existing three-platform CI includes the built restoration harness against installed content; remote jobs were not run.
- Source HEAD/status, 149 captured hashes and both consulted source hashes remain unchanged. Native imported/on-disk identity was freshly verified; no Ghidra mutation or native runtime execution was performed.

M7c3a is complete locally for selected/connected restoration. M7 remains open for
**M7c3b booted restoration**. Next: recover the **M9 session clock**, then minimum
real **M11 desktop entry**, before M9c2c completion save/retry and booted restoration.
Clock/autosave/logoff, full desktop/navigation, audio, native save import and provider-
state transport remain pending. Linux, Windows, arm64 macOS, minimum compilers and
native raster/audio/gameplay parity were not tested. The original checkout, retail
inputs and personal profiles remain unchanged.

## M9d selected session clock, 2026-11-03

SessionOpening now prepares one selected session.clock VM before publication;
GameSession adopts it with state only after checked restore/save. Frontend updates
it before screens. Boot-incomplete state does not invoke the rule, so the ordinary
current boot journey still stops before advancing time. Default Lua preserves
strict 1000/150-ms thresholds, 1/303/3903/86583-second steps, pause/resume boundary
and one step without catch-up. C++ owns wrapping uint32 milliseconds and saturates
the serial date. Positive steps consume now even when saturated; zero retains it.

Custom clocks use the same advance(speed, elapsed) -> integer contract without
hosts. Wrong results/ranges, budget, cancellation and provider failure preserve
date and freeze that instance without fallback or automatic retry. Reset/restore
release transient clock/VM locals while retaining saved date/speed. Clock updates
never save, consume RNG or repeat delivery. M11 must add real desktop entry,
speed/pause controls and player-facing failure feedback.

[Evidence](docs/evidence/session-clock.md) records fresh Date/Game/World reads and
strict-threshold/x87 disassembly. The
[four-path comparison](docs/source-revisions/2026-11-03-session-clock.json) records
source clock/lifetime/regression references; no extra ScummVM backend is copied.
The native next-event clamping/forced-world-update branch requires a scheduler and
remains absent. Base 0.23.0/runtime v23 add the execution contract; v22 records fail
compatibility unchanged. API 1, wire versions, Lua/numeric patches and toolchain/
dependency pins remain fixed.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed through `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`. The final build logs have no compiler/linker warnings; the existing HarfBuzz configure advisory remains.
- Full Dev CTest passed **93/93** through the pinned wrapper with `ctest --preset dev --parallel 2 --output-on-failure`. Release and ASan focused CTest passed **27/27 each** with `ctest --preset PRESET --parallel 2 -R '^session-(clock|startup|opening|storage|record|creation|start-date)-|^gateway-(boot|connection|explanation|selection)-contract$|^registration-contract$|^login-(restore|screen|loading|actions|input|pointer)-contract$|^onboarding-profile-(contract|probe)$|^profile-retirement-contract$|^message-box-contract$'`. Final clock-only checks also passed after formatting the test's includes.
- Installed through the pinned wrapper to `/tmp/hacker élite M9d install`. From /tmp, the built clock harness passed against installed base/ICU. The installed asset-free application lifecycle passed. Base/example bytes and three NOTICE copies match source. A preceding v22 session fails v23 compatibility before missing-mask/invalid-seed work, with bytes/timestamps unchanged. Gameplay SHA-256 is `c42433a323b0356b77fd31b5dd752447c70794dc6023bc30ec194ef6c4d4111d`.
- Driver Ruff/formatting, affected Python/JSON and CI YAML/embedded Python parse passed. 1,230 documentation targets, immutable inventory/architecture checksum and staged diff checks passed. Existing three-platform CI adds the built clock harness against installed content; remote jobs were not run.
- Source HEAD/status, 149 captured hashes and all four consulted hashes remain unchanged. Native imported/on-disk SHA-256, exact project/program and PID 9614 project handles were reverified. No Ghidra mutation or native runtime execution was performed.

M9d is complete locally for the owned no-next-event clock. Next: **minimum M11
real desktop entry**, followed by M9c2c boot completion save/retry and M7c3b booted
restoration. M7/M8/M9 remain open. World events, full desktop/navigation, audio,
autosave/logoff, native save import and provider-state transport remain pending.
Linux, Windows, arm64 macOS, minimum compilers and native timing/gameplay/raster/
audio parity were not tested. Retail inputs, personal profiles and the original
checkout remain unchanged.

## M11a1 prepared HUD header, 2026-11-04

HudHeader now prepares native date/location, close/corner and four speed controls
against a candidate before publication. It borrows the stable session and shared
controls/dialogs; weak callbacks and identity-scoped teardown preserve unrelated
owners. All fifteen images prepare before registration. Selected desktop.header
Lua owns speed, pause/resume and logoff decisions through one staged effect per
successful nil. Failure preserves speed and disables that VM without fallback.

Both pause title and Close resume normal speed by default; Return leaves it open.
Saved speed zero creates no new dialog. Selected icons force pressed rendering
without changing pointer state. Native English keeps source centering/baseline;
UTF-8 dates use shaped clipped lines and existing calendar catalogs. Header updates
never save, consume RNG or advance the clock. Logoff is a one-shot intent only.
This component is not wired into frontend boot. Remaining HUD/map/Links/Desktop
composition must precede successful startup and booted restoration.

[Evidence](docs/evidence/hud-header.md) records fresh HUD/Game functions and the
source ownership/rendering boundary. The
[nine-path comparison](docs/source-revisions/2026-11-04-hud-header.json) retains
clean source identity and references; no full HUD/Desktop, Common, backend, map or
audio is copied. Base 0.24.0/runtime v24 add the host contract; v23 records fail
compatibility unchanged. API 1, wire versions and dependency/toolchain pins stay fixed.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed through the pinned CMake wrapper. Final compiler/linker logs have no warnings; the existing HarfBuzz configure advisory remains.
- Full Dev CTest passed **94/94** through `uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure`. Release and ASan focused CTest passed **28/28 each** through the same wrapper with `ctest --preset PRESET --parallel 2 -R '^hud-header-contract$|^session-(clock|startup|opening|storage|record|creation|start-date)-|^gateway-(boot|connection|explanation|selection)-contract$|^registration-contract$|^login-(restore|screen|loading|actions|input|pointer)-contract$|^onboarding-profile-(contract|probe)$|^profile-retirement-contract$|^message-box-contract$'`. Final header-only CTest passed on all three presets after source centering and opaque-copy corrections; the exact RGB assertion distinguishes opaque copying from blending.
- New SDL checks cover clock/date/location, selected opaque pixels, clipping, both pause responses, modal blockers, saved pause, owned logoff, cancellation, late asset failure, duplicate IDs and unchanged profile/session bytes/timestamps. Custom checks cover speed four, suppression, French pause/resume, deferred logoff and invalid/staged/budget/scope/module outcomes.
- Numeric catalog segments were corrected to named speed IDs. A new original calendar fallback covers ú/ç/í used by existing pseudo-month names. It and both existing pseudo profiles regenerate byte-for-byte with pinned fontTools 4.68.0; older fixtures are unchanged. Rectangles establish coverage/geometry, not readable letterforms.
- Installed through the pinned wrapper to `/tmp/hacker élite M11a1 install`. From /tmp, the built Release header harness passed against installed base/ICU with dummy/software and Cocoa/Metal. Installed asset-free lifecycle passed. Base/example bytes and three NOTICE copies match. A preceding v23 session fails v24 compatibility before missing-mask/invalid-seed work, with bytes/timestamps unchanged. Gameplay SHA-256 is `41776d854893a78a209e15654e112d26eae52f2b4d5f5ac6ed4c3a5ce458873a`.
- Driver Ruff/formatting, affected Python/JSON, CI YAML/embedded Python, 1,246 documentation targets, immutable inventory/architecture checksum and staged diff checks passed. Existing three-platform CI adds the built header harness against installed content; remote jobs were not run.
- Source HEAD/status, 149 captured hashes and all nine consulted hashes remain unchanged. Native imported/on-disk identity and PID 9614 project handles were reverified; no Ghidra mutation or native runtime execution was performed.

M11a1 is complete locally for this prepared header component. Next: **M11a2 remaining
HUD and entry composition**, including compact-map prerequisites and the initial
Links page, before M9c2c startup save/retry and M7c3b booted restoration. M7/M8/M9/M11
remain open. CPU/tasks, broader navigation/local panes, checked logoff, autosave,
audio, native save import and provider-state transport remain pending. Linux,
Windows, arm64 macOS, minimum compilers and native raster/timing/audio/gameplay
parity were not tested. The original checkout, retail inputs and personal profiles
remain unchanged.

## M11a2a prepared HUD toolbar, 2026-11-04

HudToolbar/HudToolbarView now prepare six native image controls in the future
shared desktop. Default selected Lua supplies staggered durations and same-button
close policy; C++ owns motion, pointer/image mechanisms and validated one-shot
intents. Selection changes only after owner acknowledgement; software remains an
independent menu request. All images/catalogs/durations validate before registration.
Weak callbacks, scoped removal, modal blocking and cancellation preserve shared
header/dialog/replacement controls. Failed custom rules discard effects without
fallback. No session/profile, clock, RNG or save operations are exposed.

[Evidence](docs/evidence/hud-toolbar.md) records fresh HUD/Ecl/Image reads and
movement disassembly. The [three-path source comparison](docs/source-revisions/2026-11-04-hud-toolbar.json)
records consulted HUD/animation references; no extra ScummVM backend is copied.
Native labels/tooltips are catalog-owned. Base 0.25.0/runtime v25 add the contract;
v24 gameplay records reject unchanged. API 1, wire formats, Lua/numeric patches,
dependency and toolchain pins remain fixed.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed through `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`. Build logs contain no compiler/linker warnings; library/toolchain pins are unchanged.
- Full Dev CTest passed **95/95** with the pinned wrapper and `ctest --preset dev --parallel 2 --output-on-failure`. Release and ASan focused CTest passed **29/29 each** with `ctest --preset PRESET --parallel 2 --output-on-failure -R '^hud-(toolbar|header)-contract$|^session-(clock|startup|opening|storage|record|creation|start-date)-|^gateway-(boot|connection|explanation|selection)-contract$|^registration-contract$|^login-(restore|screen|loading|actions|input|pointer)-contract$|^onboarding-profile-(contract|probe)$|^profile-retirement-contract$|^message-box-contract$'`. The full Dev run covers the shared runtime/pack identity change.
- Installed with the pinned wrapper to `/tmp/hacker élite M11a2a install`. From /tmp, the built toolbar harness passed against installed base/ICU with dummy/software and Cocoa/Metal. The installed asset-free application lifecycle passed. Base/example bytes and three NOTICE copies match source. A preceding v24 session rejects v25 compatibility before absent-mask/invalid-seed work with bytes/timestamps unchanged. Gameplay SHA-256 is `06f794a10964acd5923ac6ce231b2a8adc5bd2e716460c183d87f83f21d6246f`.
- Driver Ruff/formatting, affected Python/JSON, CI YAML/embedded Python and explicit C++ formatting checks passed. 1,263 documentation targets, immutable inventory/architecture checksum and staged diff checks passed. All eighteen existing fixture/example edits only update exact base dependency pins. Existing three-platform CI adds the built toolbar harness against installed content; remote jobs were not run.
- Source HEAD/status, 149 captured hashes and three consulted hashes remain unchanged. Exact native project/program, imported/on-disk SHA-256 and PID 9614 project handles were checked. No Ghidra mutation or native runtime execution was performed.

M11a2a completes this prepared toolbar component. Next: **M11a2b notification rows
with message/mission identity checks and CPU display**, then compact-map/initial
Links prerequisites and real desktop composition. M9c2c completion save/retry and
M7c3b booted restoration follow. M7/M8/M9/M11 remain open. Actual destination
panes/launcher, full navigation, audio, autosave/logoff, native save import and
provider-state transport remain pending. Linux, Windows, arm64 macOS, minimum
compilers and native raster/timing/audio/gameplay parity were not tested. Retail
inputs, personal profiles and the original checkout remain unchanged.

## M11a2b prepared HUD notifications, 2026-11-04

HudNotifications/HudNotificationsView now prepare ordered mail/mission controls
from a candidate and resolve live entries through GameSession. Default selected
Lua owns arrival/reflow durations and selected-click close policy. C++ preserves
native slot geometry, delayed mission reflow, opaque selected-image swapping and
localized hover. Callbacks and consumed requests validate kind/index/persisted ID;
compaction rebinds retained controls and missing lower slots can be recreated.
Shared ownership, modal blocking and cancellation preserve unrelated controls.
Errors discard effects without fallback. Detail panes and frontend desktop entry
remain separate work.

[Evidence](docs/evidence/hud-notifications.md) records fresh native HUD row/click/
hover and Ecl/Image reads. The [four-path source comparison](docs/source-revisions/2026-11-04-hud-notifications.json)
records consulted HUD/Desktop/movement contracts; no extra backend is copied.
Generic tooltips and the quoted ICU subject/sender pattern are catalog-owned;
persisted SessionText retains its producer's authority. Base 0.26.0/runtime v26 add
the execution contract and reject v25 gameplay records unchanged. API 1, wire
formats, Lua/numeric patches and dependency/toolchain pins remain fixed.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed through `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`. Final build logs contain no compiler/linker warnings. Library/toolchain pins are unchanged.
- Full Dev CTest passed **96/96** with the pinned wrapper and `ctest --preset dev --parallel 2 --output-on-failure`. Release and ASan focused CTest passed **12/12 each** with `ctest --preset PRESET --parallel 2 --output-on-failure -R '^hud-(notifications|toolbar|header)-contract$|^session-(clock|startup|opening|storage|record)-contract$|^behavior-(selection|lifecycle)$|^message-box-contract$|^base-catalog-contract$'`. The full run covers the shared runtime/pack identity change.
- Final review added explicit discard of an earlier queued navigation intent when a later provider call fails. After rebuilding all presets, final notification-only CTest passed on **all three** with `ctest --preset PRESET -R '^hud-notifications-contract$' --output-on-failure`. This includes a still-current mission request invalidated by failed reflow; broader suites preceded that localized fix.
- Installed with the pinned wrapper to `/tmp/hacker élite M11a2b install`. From /tmp, the final built Dev harness passed against installed base/ICU with dummy/software and Cocoa/Metal. The final installed asset-free lifecycle passed. Base/example bytes and three NOTICE copies match source. A preceding v25 session rejects v26 compatibility before absent-mask/invalid-seed work, with bytes/timestamps unchanged. Gameplay SHA-256 is `0def1e5d21696e42eee49210020eda2a83a2758d7df1066396901cfb5faa0b1e`.
- Driver Ruff/formatting, affected Python/JSON, CI YAML/embedded Python and explicit C++ formatting checks passed. 1,282 documentation targets, immutable inventory/architecture checksum and staged diff checks passed. All nineteen existing fixture/example edits only update exact dependency pins. Existing three-platform CI adds the built notification harness against installed content; remote jobs were not run.
- Original HEAD/status, 149 captured hashes and four consulted hashes remain unchanged. Exact native program/project, imported/on-disk SHA-256, analysis state and PID 9614 project handles were checked. No Ghidra mutation or native runtime execution was performed.

M11a2b completes this prepared notification component. Next: **M11a2c CPU display**,
then compact-map/initial Links prerequisites and real desktop composition before
M9c2c completion save/retry and M7c3b booted restoration. M7/M8/M9/M11 remain open.
Readers, mission detail/execution, audio, full navigation, autosave/logoff, native
save import and provider-state transport remain pending. Linux, Windows, arm64
macOS, minimum compilers and native raster/timing/audio/gameplay parity were not
tested. Retail inputs, personal profiles and the original checkout remain unchanged.

## M11a2c passive CPU display, 2026-11-04

HudCpu/HudCpuView now prepare passive mask/title/scale controls with catalog-owned
text, recovered baselines, untouched title background and a borderless fixed-blue
gradient. English glyphs remain unclipped; localized lines shape complete UTF-8,
clip horizontally and retain vertical ink. Empty captions are supported, multiline
captions reject before registration, and scoped teardown preserves unrelated or
replacement controls. The shared gradient generator keeps its existing arithmetic.
No task utilization, Lua contract, session access or persistence is added.

[Evidence](docs/evidence/hud-cpu.md) records fresh Svb create/update/draw reads and
text-draw disassembly, including the absent glBegin. The
[two-path source comparison](docs/source-revisions/2026-11-04-hud-cpu.json) records
HUD registration and CPU drawing; no extra ScummVM backend is copied. Base
0.26.0/runtime v26, gameplay identity, API 1, save schemas and dependency/toolchain
pins remain unchanged. Catalog contributions do not invalidate sessions.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed through `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`. Build logs contain no compiler/linker warnings; pins remain unchanged.
- Focused CTest passed **17/17 on each preset** with the pinned wrapper and `ctest --preset PRESET --parallel 2 --output-on-failure -R '^hud-(cpu|notifications|toolbar|header)-contract$|^login-(screen|pointer|input)-contract$|^message-box-contract$|^catalog-login-rendering$|^public-server-(about|menu|membership)-contract$|^gateway-(boot|selection|explanation)-contract$|^base-catalog-contract$|^behavior-selection$'`. This covers CPU pixels/ownership and existing shared-gradient UI consumers; the full suite was not rerun for this rendering/catalog-only change.
- Installed with the pinned wrapper to `/tmp/hacker élite M11a2c install`. From /tmp, the built Dev CPU harness passed against installed base/ICU with dummy/software and Cocoa/Metal. Installed asset-free lifecycle passed. Base/example bytes and three NOTICE copies match source.
- A session created by the preceding M11a2b install restores through the new install before absent-mask/invalid-seed work, with bytes/timestamps unchanged. Both installs report gameplay SHA-256 `0def1e5d21696e42eee49210020eda2a83a2758d7df1066396901cfb5faa0b1e`. Synthetic catalog contributions also retain canonical gameplay identity.
- Driver Ruff/formatting, affected Python/JSON, CI YAML/embedded Python and explicit C++ formatting passed. 1,298 documentation targets, immutable inventory/architecture checksum and staged diff checks passed. Existing three-platform CI adds the built CPU harness against installed content; remote jobs were not run.
- Original HEAD/status, 149 captured hashes and two consulted hashes remain unchanged. Exact native project/program, imported/on-disk SHA-256, analysis state and PID 9614 project handles were verified. No Ghidra mutation or native runtime execution was performed.

M11a2c completes the current passive CPU component. Next: **M11a3a compact map**,
then initial Links and real desktop composition before M9c2c completion save/retry
and M7c3b booted restoration. M7/M8/M9/M11 remain open. Tasks, readers, mission
execution, audio, full navigation, autosave/logoff, native save import and provider-
state transport remain pending. Linux, Windows, arm64 macOS, minimum compilers and
native runtime/raster/timing/audio/gameplay parity were not tested. Retail inputs,
personal profiles and the original checkout remain unchanged.

## M11a3a prepared compact map, 2026-11-04

CompactMap/CompactMapView now prepare the saved ordinary/DEFCON small bitmap,
three shared controls, recovered geometry/projection and connected route stippling.
Default selected Lua advances after strictly more than 100ms while unpaused and
emits expansion/disconnect intents; catalogs own captions/tooltips. Custom providers
can suppress, redirect or defer with a scoped message. Failure drops staged/pending
effects without fallback. The component does not perform expansion/disconnection
or complete frontend desktop entry.

This slice fixes a related notification lifetime defect: randomSeed is mutable RNG
state, not session identity. Map and notifications bind a transient GameSession
publication revision through start() after preflight/publication. RNG draws preserve
validity; successful publication/reset retires old requests/views even when agent,
route and item IDs match. Canceled publication preserves the binding. The revision
is independent of storage generations and is never serialized.

[Evidence](docs/evidence/compact-map.md) records fresh map/control/button reads,
x87 truncation disassembly and the stipple table. The
[three-path source comparison](docs/source-revisions/2026-11-04-compact-map.json)
records consulted world_map.* and button.cpp. Existing standalone services are
reused; a local integer line walker replaces the ScummVM primitive dependency.
Base 0.27.0/runtime v27 add desktop-compact-map-v1 and reject v26 gameplay records
unchanged. API 1, wire formats, Lua/numeric patches and dependency/toolchain pins
remain fixed. Translation-only contributions remain gameplay-compatible.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed through `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`. Final build logs contain no compiler/linker warnings.
- Full Dev CTest passed **98/98** with the pinned wrapper and `ctest --preset dev --parallel 2 --output-on-failure`. Focused Release and ASan passed **14/14 each** with `ctest --preset PRESET --parallel 2 --output-on-failure -R '^compact-map-contract$|^hud-(cpu|notifications|toolbar|header)-contract$|^session-(clock|startup|opening|storage|record)-contract$|^behavior-(selection|lifecycle)$|^message-box-contract$|^base-catalog-contract$'`. These runs follow the publication-lifetime correction and resolved inactive-strip fixture setup.
- Installed with the pinned wrapper to `/tmp/hacker élite M11a3a install`. The final built Dev map harness passed against installed base/ICU with dummy/software and Cocoa/Metal. Installed asset-free lifecycle, base/example bytes and three NOTICE copies passed. A preceding v26 session rejects v27 before absent-mask/invalid-seed work, preserving bytes/timestamps. Gameplay SHA-256 is `cf88bda22a4827cdeba81a142cbf3b23bd5aecda0f6c43ab7a75f9bc233ca607`.
- Optional Linux DEFCON and macOS ordinary retail texture checks passed with the built harness, synthetic fonts/session and temporary profiles. Ten Linux and six macOS input/profile hashes and mtimes stayed unchanged. These checks cover texture preparation/live frames and an intent, not native fonts or gameplay.
- Driver Ruff/formatting, affected Python/JSON, CI YAML/embedded Python and explicit C++ formatting checks passed. 1,319 documentation targets, immutable inventory/architecture checksum and staged whitespace checks passed. All 21 existing fixture/example edits only update exact dependency pins. Existing three-platform CI adds the built map harness against installed content; remote jobs were not run.
- Original HEAD/status, 149 captured hashes and three consulted hashes remain unchanged. Exact native project/program, imported/on-disk SHA-256, analysis state and PID 9614 project handles were verified. Doctor retains its known basename/program mismatch; no Ghidra mutation or native runtime execution was performed.

M11a3a completes this prepared compact-map component. Next: **M11a3b initial Links**,
then real desktop composition before M9c2c completion save/retry and M7c3b booted
restoration. M7/M8/M9/M11 remain open. Expanded map, actual disconnect/navigation,
trace/revelation/upgrades, tasks, readers, mission execution, audio, autosave/logoff,
native save import and provider-state transport remain pending. Linux, Windows,
arm64 macOS, minimum compilers and native runtime/raster/timing/audio/gameplay
parity were not tested. Retail inputs, personal profiles and the original checkout
remain unchanged.

## M11a3b prepared initial Links, 2026-11-04

Links/LinksView now prepare gateway type-2 headings, all native row/delete/show
slots and the initial saved addresses in session order. Selected desktop.links
Lua owns InterNIC protection, display cycling and quick-connect intents. Deletion
preserves hosts/routes/codes/flags; display changes only the clicked host. Neither
saves implicitly. The existing session schema carries explicit checked saves.
Preparation is read-only, start binds the publication revision after preflight,
and stale index/address callbacks cannot target a shifted row. Shared modals,
expanded-map blocking, cancellation and one-shot provider failures are scoped.

[Evidence](docs/evidence/links.md) records fresh page/row/click/control reads, scale
and draw-dispatch disassembly. Native EclDrawButton gives press priority and passes
highlighted=false; pressed rows omit the hover border. The
[three-path source comparison](docs/source-revisions/2026-11-04-links.json) records
links.* and remote.cpp consultation. Existing standalone resource/font/gradient/
control/session services are reused; no extra backend is copied. Headings/tooltips
are catalog-owned; names retain saved producer-scoped SessionText. Reference ASCII
keeps the native cap; localized names and UTF-8 addresses shape complete text with
horizontal clipping. Base 0.28.0/runtime v28 add desktop-links-v1 and reject v27
gameplay records unchanged. API 1, wire versions and pins remain fixed.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed through `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`. The final valid-list regression rebuilt through the same wrapper with `--target links-contract --parallel 2` on all three presets. Final build logs contain no compiler/linker warnings; pins are unchanged.
- Full Dev CTest passed **99/99** with the pinned wrapper and `ctest --preset dev --parallel 2 --output-on-failure`, before the final pressed-border correction. After that correction and the valid threshold/gradient/clipping assertions, focused CTest passed **15/15 on each preset** with `ctest --preset PRESET --parallel 2 --output-on-failure -R '^links-contract$|^compact-map-contract$|^hud-(cpu|notifications|toolbar|header)-contract$|^session-(clock|startup|opening|storage|record)-contract$|^behavior-(selection|lifecycle)$|^message-box-contract$|^base-catalog-contract$'`. The final change removes the added hover query and uses the existing native press priority; shared ButtonManager files match the preceding commit.
- Installed the final build with the pinned wrapper to `/tmp/hacker élite M11a3b install`. The final built Dev Links harness passed against installed base/ICU with dummy/software and Cocoa/Metal, using temporary working directories. From /tmp, installed asset-free lifecycle, base/example bytes and three NOTICE copies passed. A preceding v27 session rejects v28 before absent-mask/invalid-seed work, preserving bytes/timestamps. Gameplay SHA-256 is `8d67b86fcc31def6ed66dab694d21bd6e674b7029b24cd2b47fe1f84bc22f40e`.
- Driver Ruff/formatting, affected Python/JSON, CI YAML/embedded Python and explicit C++ formatting passed. 1,338 documentation targets, immutable inventory/architecture checksum and staged whitespace checks passed. All 22 existing fixture/example edits only update exact dependency pins. Existing three-platform CI adds the built Links harness against installed content; remote jobs were not run.
- Original HEAD/status, 149 captured hashes and three consulted hashes remain unchanged. Exact native project/program, imported/on-disk SHA-256, analysis state and PID 9614 project handles were verified. Doctor retains its known basename/program mismatch. No Ghidra mutation, native runtime execution or retail-font/resource rendering check was performed for this slice; public checks use synthetic assets and temporary profiles.

M11a3b completes the initial sub-threshold Links component. Lists reaching capacity
reject explicitly; filtering/scrolling, other list types/store-link pages and
expired hosts remain later navigation work. Next: **M11a3c real desktop composition**
with explicit unavailable actions, then M9c2c completion save/retry and M7c3b booted
restoration. M7/M8/M9/M11 remain open. Real connection/dialler routing, expanded map,
audio, tasks/readers/mission execution, autosave/logoff, native save import and
provider-state transport remain pending. Linux, Windows, arm64 macOS, minimum
compilers and native runtime/raster/timing/audio/gameplay parity were not tested.
Retail inputs, personal profiles and the original checkout remain unchanged.

## M11a3c Desktop and M9c2c checked completion, 2026-11-04

Boot now prepares the shared Desktop and first frame, saves bootComplete and then
transfers owners. SessionCompletion captures the original encoded state/revision;
stale or failed publication preserves the unfinished live boot and completed
candidate. Explicit Yes/No retry reuses the candidate and prepared Desktop without
repeating checks, initialization, RNG draws or delivery. Return preserves files.

Desktop composes compact map, toolbar, header, CPU, notifications and the remote
page under one control/dialog owner. Default selected desktop.navigation Lua
preserves native Started -> Setup -> Links. Tutorial and other missing destinations
report explicit unavailable feedback. Custom providers can suppress/redirect or
supply their own text; failed calls discard staged effects without default fallback.
One shared manager dispatches input once; Frontend advances the clock once before
UI. Paused UI motion finishes, positive speed wakes the SDL loop and clock errors
report once. Immediate custom boot completion also keeps handoff awake.

Logoff prepares login, saves a disconnected copy and only then retires Desktop and
the session. Failure preserves active state and offers feedback for another explicit
logoff. Saved route/date/speed and supported state remain intact. This stronger
save boundary follows supported source error handling rather than native unchecked
CloseGame. No autosave, quit-time save, tutorial task or other destination is added.

[Evidence](docs/evidence/desktop.md) records fresh Script42/43, HUD, Interface,
Game, generated-page and dialog reads. The
[seven-path comparison](docs/source-revisions/2026-11-04-desktop.json) records
read-only source consultation; existing standalone services are reused. Base
0.29.0/runtime v29 add desktop-navigation-v1. The base now declares 33 features,
so bounded manifest capacity rises to 64 while retaining unknown/duplicate/name
checks. API 1, wire formats, Lua/numeric patches and dependency/toolchain pins stay
fixed. v28 gameplay records reject unchanged; catalog-only changes remain compatible.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed through `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`. Final build logs contain no compiler/linker warnings.
- Full Dev CTest passed **100/100** with the pinned wrapper and `ctest --preset dev --output-on-failure`. Focused Dev, Release and ASan passed **17/17 each** with `ctest --preset PRESET --parallel 2 --output-on-failure -R '^desktop-contract$|^links-contract$|^compact-map-contract$|^hud-(cpu|notifications|toolbar|header)-contract$|^gateway-boot-contract$|^session-(clock|startup|opening|storage|record)-contract$|^behavior-(selection|lifecycle)$|^message-box-contract$|^base-catalog-contract$'`.
- Installed with the pinned wrapper to `/tmp/hacker élite M11a3c install`. From /tmp, `tests/desktop.py` with the final built Dev contract and installed base/ICU passed on dummy/software and Cocoa/Metal. Installed asset-free lifecycle, base/example bytes and three NOTICE copies passed. A preceding v28 session rejects v29 before absent-mask/invalid-seed work, preserving bytes/timestamps. Gameplay SHA-256 is `fc70797a0e4da693879726afcac2effff7800c47a1dff0c5b21bf9698bf13385`.
- New/affected drivers passed Ruff and formatting; affected Python/JSON, CI YAML/embedded Python, explicit new C++ formatting, local documentation targets/anchors, immutable inventory/architecture checksum and staged whitespace checks passed. All 23 existing fixture/example pin-only edits update exact base dependencies. Existing three-platform CI adds the built Desktop contract against installed content; remote jobs were not run.
- Original HEAD/status, 149 captured hashes and seven consulted hashes remain unchanged. Exact native project/program, imported/on-disk SHA-256, analysis state and PID 9614 project handles were verified. Doctor retains its known basename/program mismatch. No Ghidra mutation, native runtime execution or retail-resource/font rendering check was performed. Public journeys use authored fixtures and temporary profiles.

M11a3c and M9c2c complete this entry/completion/logoff boundary. Next: **M7c3b booted
login restoration**, preserving supported saved state without replaying boot or
initialization. M7/M8/M9/M11 remain open. Expanded map, actual connections/navigation,
filter/scroll capacity, panes/readers, world/task/mission execution, audio, autosave,
native save import and provider-state transport remain pending. Linux, Windows,
arm64 macOS, minimum compilers and native raster/timing/audio/gameplay parity were
not tested. Retail inputs, personal profiles and the original checkout remain unchanged.

## M7c3b completed-session restoration, 2026-11-04

Proceed now prepares completed saved sessions into Desktop with the existing
selected start("login") rule. Default navigation preserves native Log on complete
then Links, while fresh boot keeps Started/Setup. SessionOpening restores before
mask/seed/initialization/delivery; first-frame preparation and a saved-snapshot
recheck precede live publication. Restore changes no file or generation. Supported
state remains intact except the existing disconnected/home active-route reset.

Missing assets or failed selected start retain login, Name/Code and candidate for
explicit Proceed retry. Changed storage rejects stale publication. Another agent
or New User releases pending ownership. Restored speed/date, saved route, RNG,
draft and world fields survive, and checked logoff followed by another Proceed
re-enters without boot or initial delivery. The new engine preparation-error text
is catalog-owned; no new Lua host/export, wire field or dependency is introduced.

[Evidence](docs/evidence/booted-restore.md) records fresh native Proceed, ordinary
App::LoadGame and generated page 3 reads. The
[four-path source comparison](docs/source-revisions/2026-11-04-booted-restore.json)
records Name-only load, source booted routing, disconnected open and direct Links
acknowledgement. Existing standalone owners and selected rules are reused. Base
0.29.0/runtime v29, API/wire versions and pins stay fixed; preceding v29 sessions
remain compatible. Required provider state and native world import still reject.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed through `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`, with no compiler/linker warnings in final logs.
- Focused CTest passed **18/18 on each preset**, using the pinned wrapper and `ctest --preset PRESET --parallel 2 --output-on-failure -R '^login-restore-contract$|^desktop-contract$|^links-contract$|^compact-map-contract$|^hud-(cpu|notifications|toolbar|header)-contract$|^gateway-boot-contract$|^session-(clock|startup|opening|storage|record)-contract$|^behavior-(selection|lifecycle)$|^message-box-contract$|^base-catalog-contract$'`. These include encoded-state preservation, missing-mask/failed-boot bypass, paused restart/resume, missing-asset retry, stale snapshot rejection, selected localized navigation/start failure and logoff/Proceed. Session-startup also renders restored en-xa; the driver now selects the existing calendar-fallback font for accented month coverage. No production text/font implementation changed.
- Installed with the pinned wrapper to `/tmp/hacker élite M7c3b install`. From /tmp, the built login-restore contract with installed base/ICU passed on dummy/software and Cocoa/Metal. Installed asset-free lifecycle, base/example bytes and three NOTICE copies passed. A session created by the preceding v29 install opens read-only before absent-mask/invalid-seed work; state, generation, bytes and timestamps are unchanged. Gameplay SHA-256 remains `fc70797a0e4da693879726afcac2effff7800c47a1dff0c5b21bf9698bf13385`.
- Driver Ruff/format checks, affected Python/JSON, focused C++ formatting, documentation links/anchors, immutable inventory/architecture checksum and staged whitespace checks passed. Existing Linux/GCC, Windows/MSVC and macOS/AppleClang CI already runs the extended restore/startup drivers and their installed-content checks. Remote jobs were not run.
- Original HEAD/status, 149 captured hashes and four consulted hashes remain unchanged. Exact native project/program, imported/on-disk SHA-256, analysis state and PID 9614 project handles were verified. Doctor retains its known basename/program mismatch. No Ghidra mutation, native runtime execution or retail rendering was performed. Tests use authored assets and temporary profiles.

M7 is complete locally for the supported roster, retirement and restore contracts.
M8/M9/M11 remain open. Next: **M9e1 source autosave**, followed by manual/exit saves;
PLAN now lists these existing consumers before M9 acceptance. First-time preferences,
audio, full navigation/inspection and adopted mail remain later migration work.
Full native simulation, native saves, provider-state transport and native raster/
timing/audio/gameplay parity remain outside this result. Linux, Windows, arm64
macOS and minimum compilers were not tested. Original checkout, retail inputs and
personal profiles remain unchanged.

## M9e1 selected autosave, 2026-11-04

Published sessions now autosave through selected session.autosave Lua after strictly
more than 60 whole real-time seconds, including while paused or booting. C++ retains
whole-second phase, checked I/O and ownership. Each attempt, successful or failed,
consumes its interval including I/O time. A delayed update saves once without catch-up.
Failed writes preserve live/selected state and defer another attempt; failed rules
stop with distinct catalog feedback and no default fallback. Notices wait for an
unrelated modal, and a later successful save clears obsolete queued write feedback.

The frontend services autosave after UI. The SDL loop uses second-boundary timed
wakes for idle sessions without reporting UI animation. Successful writes advance
only generation, preserving route/connection, world fields and live publication
revision. Pending boot completion now permits that local transport change while
still checking semantic state/revision and external-storage freshness. Session
reset/replacement/logoff retires the VM, timer and notices; restore starts a fresh
transient interval. Manual/exit saves remain separate.

[Evidence](docs/evidence/session-autosave.md) records fresh native Game::Update and
App::SaveGame reads. The [three-path source comparison](docs/source-revisions/2026-11-04-session-autosave.json)
records timing, failure/rebase and post-UI ownership. Existing standalone services
are reused; no additional backend is copied. Base 0.30.0/runtime v30 add the host-free
due(integer)->boolean contract and two authored failure captions. Preceding v29
records reject unchanged. API 1, wire formats, Lua/numeric patches and pins stay
fixed. Catalog-only changes remain gameplay-compatible. Monotonic wrap handling,
pre-rebase timestamp guards and queued errors are explicit standalone conventions.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed through `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`. Final build logs contain no compiler/linker warnings.
- Full Dev CTest passed **101/101** using the pinned wrapper with `ctest --preset dev --parallel 2 --output-on-failure`. Focused Release and ASan passed **19/19 each** with `ctest --preset PRESET --parallel 2 --output-on-failure -R '^session-autosave-contract$|^login-restore-contract$|^desktop-contract$|^links-contract$|^compact-map-contract$|^hud-(cpu|notifications|toolbar|header)-contract$|^gateway-boot-contract$|^session-(clock|startup|opening|storage|record)-contract$|^behavior-(selection|lifecycle)$|^message-box-contract$|^base-catalog-contract$'`. After final review corrected obsolete queued write feedback, the rebuilt affected flows passed **4/4 on each preset** with `ctest --preset PRESET --parallel 2 --output-on-failure -R '^session-autosave-contract$|^desktop-contract$|^login-restore-contract$|^session-startup-contract$'`. The new regression keeps an unrelated modal through failure and later success, then verifies no stale error reopens.
- Installed the final Dev build through the pinned wrapper to `/tmp/hacker élite M9e1 install`. From /tmp, the final built autosave contract with installed base/ICU passed on dummy/software and Cocoa/Metal. Installed asset-free lifecycle, base/example bytes and three NOTICE copies passed. A preceding v29 install's session rejects v30 before absent-mask/invalid-seed work, preserving bytes/timestamps. Gameplay SHA-256 is `71d5434878e0da3c1ef3458ecd35220b0bd141939a97caddb60635ccda5b2ee0`.
- Driver Ruff/format, affected Python/JSON, CI YAML/embedded Python, explicit new C++ formatting, local documentation links/anchors, immutable inventory/architecture checksum and staged whitespace checks passed. All 24 existing fixture/example pin-only edits update exact base dependencies. Desktop/restore UI-only timestamps now stay below the autosave interval, while dedicated autosave tests cover the new writes. Existing three-platform CI adds the built autosave contract against installed base/ICU; remote jobs were not run.
- Original HEAD/status, 149 captured hashes and three consulted hashes remain unchanged. Exact native project/program, imported/on-disk SHA-256, analysis state and PID 9614 project handles were verified. Doctor retains its known basename/program mismatch. No Ghidra mutation, native runtime execution or retail rendering was performed. Public checks use authored resources and temporary profiles, including POSIX partial-write injection.

M9e1 completes this autosave boundary. Next: **M9e2 manual/exit saves**, preserving
active owners when a required save fails. M8/M9/M11 remain open. First-time
preferences, audio, full navigation/inspection and adopted mail remain later work.
Native world saves, required provider-state transport and full native simulation
remain outside migration scope. Linux, Windows, arm64 macOS, minimum compilers and
native raster/timing/audio/gameplay parity were not tested. Original checkout,
retail inputs and personal profiles remain unchanged.

## M9e2, 2026-11-04

F12 saves and quits; native/source evidence provides no save-only shortcut.
Frontend now shares one checked close consumer for F12, OS quit/window close and
selected login Exit. A required save succeeds before close is accepted. Failure
preserves owners/state/files, queues localized feedback behind other modals and
requires another explicit request. No active session means no storage access;
unfinished boot remains unfinished and unpublished preparations are never saved.
The accepted close blocks later queued dispatch/updates, then normal RAII tears
down the owners. Saving retains connection/route rather than applying logoff.

Read-only Ghidra specialkeyboard/App::Close/App::SaveGame and excluded end-game
paths establish the native trigger and unchecked failure distinction. The source
controller supplies the stronger checked-close boundary. See
[evidence](docs/evidence/session-exit.md), [four-path source comparison](docs/source-revisions/2026-11-04-session-exit.json)
and [content guidance](docs/CONTENT_PACKS.md#implemented-m9e2-checked-shutdown).
This is a C++ platform lifecycle/storage consumer, not a new Lua gameplay rule.
Base 0.30.0, runtime v30, API/wire schemas and gameplay SHA-256
`71d5434878e0da3c1ef3458ecd35220b0bd141939a97caddb60635ccda5b2ee0`
remain unchanged.

Checks performed on Intel macOS / AppleClang 21:

- CMake 3.28.4 full builds passed for dev, release and asan (Ninja 1.13.2).
  Each passed the same 17 focused CTests: session-exit/autosave, login-exit
  contract/window, shell lifecycle, desktop, login-restore, session startup/
  opening/storage/record/clock, gateway-boot, message-box, behavior selection/
  lifecycle and base catalog. These are focused runs, not a new full-suite run.
- `cmake --install build/dev --prefix '/tmp/hacker élite M9e2 install'` passed.
  The built session-exit contract consumed installed base/ICU content from /tmp
  using dummy/software and Cocoa/Metal. The installed asset-free app smoke passed.
- Installed probes restored a preceding v30 session unchanged before absent-mask/
  invalid-seed work; bytes/mtimes, gameplay identity, installed base/examples and
  all three NOTICE copies matched. No personal profiles or retail data were used.
- New driver lint/format, new C++ formatting, JSON/Python/CI syntax, documentation
  links/provenance, immutable source inventory and staged diff checks passed.
  The source checkout remained clean at the inspected HEAD; all 149 recorded
  non-Markdown files and four consulted path hashes remained unchanged.

Linux/GCC and Windows/MSVC CI now configure the installed close contract but were
not executed here. Apple Silicon and minimum compiler versions remain untested.
Injected SDL events and Cocoa rendering do not prove interactive OS quit traces,
native world saves, full gameplay, audio or pixel parity. Windows runs portable
blocked-path failure checks; partial-write injection was exercised on POSIX.
Provider-state blobs and native end-game save branches remain unsupported.

Next: M8c first-time preference ownership/startup routing, then the M8/M9 acceptance
audit. M10 audio and remaining M11 navigation/inspection stay separate slices.

## M8c1, 2026-11-04

Added application-owned Preferences and an asset-free installed probe. Missing
first-time is distinct from false. The bounded strict JSON record rejects unknown
formats/fields, duplicates, invalid types/UTF-8, oversized data and aliased/nonregular
files without rewriting them. An equal flag preserves bytes/timestamps. Changed
values use checked staging and rename; failed writes retain the selected record
and permit explicit retry. Single-writer scope and lack of power-loss durability
are explicit. No default directory or frontend startup consumer is installed yet.

Fresh native Options::CreateDefaultOptions/Run_MainMenu/NewGameClick/Script42 reads
establish missing-option roster bootstrap and later saved-flag behavior. Roster
fallback is native only when the option is absent; the source's additional
Return/resume clear boundaries remain distinct. See [evidence](docs/evidence/firsttime-preferences.md),
[two-path source comparison](docs/source-revisions/2026-11-04-firsttime-preferences.json)
and [content ownership](docs/CONTENT_PACKS.md#implemented-m8c1-preference-transport).
No ConfigManager/options backend is copied. No Lua/API, base 0.30.0/runtime v30,
existing save format or gameplay identity changes.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan full builds passed through
  `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`.
  Final logs contain no compiler/linker warnings. Each passed **3/3** focused tests
  through the same wrapper with `ctest --preset PRESET --parallel 2 --output-on-failure -R '^preferences-contract$|^session-exit-contract$|^window-lifecycle$'`.
  Final review added explicit rejection of empty/non-directory roots; rebuilt
  preferences-contract passed **1/1 on each preset**, and the reinstalled probe
  passed the expanded driver.
- The preference driver uses separate probe processes, a disposable non-ASCII/spaced
  directory and independent JSON/byte/timestamp checks. It covers both flag values,
  missing/read-only/no-op, malformed/unsupported rejection, blocked staging, hard
  links/symlinks, real partial writes and correction/retry with no abandoned staging.
  POSIX-only checks ran locally; Windows configures the portable subset.
- Installed Dev to `/tmp/hacker élite M8c1 install`. The installed probe passed the
  same contract. Installed asset-free app lifecycle, compatible preceding v30 record
  restoration before absent-mask/invalid-seed work, base/examples and three NOTICE
  copies passed. Gameplay SHA-256 remains
  `71d5434878e0da3c1ef3458ecd35220b0bd141939a97caddb60635ccda5b2ee0`.
- New C++ formatting, driver Ruff/format, affected Python/JSON and CI YAML/embedded
  Python checks passed, as did local documentation links, immutable source inventory,
  architecture hash and staged diff checks. Source HEAD/status, 149 recorded hashes
  and the two consulted path hashes remained unchanged.

Existing Linux/GCC, Windows/MSVC and macOS/AppleClang CI now includes the installed
probe contract; remote jobs were not executed. Windows replacement, Apple Silicon,
minimum compilers, concurrent writers and power-loss recovery were not tested.
No native runtime, retail assets or personal profiles were used. Live startup and
transition writes remain unchanged and are **M8c2**, the next bounded slice.
M8/M9 acceptance, audio and remaining desktop/mail work remain open.

## M8c2, 2026-11-04

Configured live launches now choose first-time loading or login through selected
onboarding.startup Lua. Default policy bootstraps an absent flag from the active
roster, then uses the saved flag across restarts. Successful New User sets true;
Return, resume, gateway/session handoff, boot completion and logoff clear it.
C++ selects SDL's HackerElite application directory or explicit --preferences.
--startup login bypasses automatic selection and default-path discovery for direct
login checks. Unconfigured developer login and static previews do not write settings.

The host-free choose(saved,count)->boolean and after(event)->boolean contracts use
fresh transient contexts and explicit provider replacement. Invalid contracts,
state schemas, cancellation, module/result/budget errors and attempted host access
reject without fallback. Default rules are checked separately from custom inversion.
Startup errors retain login and queue explicit retry behind existing dialogs.
Preference writes follow successful publication: failure keeps the committed
screen/world, retains its desired value and offers settings-only retry without
repeating initialization, boot or logoff. No dismisses feedback without retry;
a later transition supersedes pending intent. Preference and session files are
separate publications. Feedback-layout failure is contained without discarding
the destination or logging again every frame.

[Evidence](docs/evidence/startup-routing.md) records fresh native default-options,
startup, NewGameClick and Script42 reads, supported-version assumptions and the
source's deliberate extra return/resume clear boundaries. The
[two-path comparison](docs/source-revisions/2026-11-04-startup-routing.json) records
unchanged clean source HEAD. No native/ScummVM options backend is copied.
[Content guidance](docs/CONTENT_PACKS.md#implemented-m8c2-startup-routing) documents
the exact inputs/events, ownership, retry and compatibility. Base 0.31.0/runtime
v31 add onboarding-startup-v1; preceding v30 gameplay records reject unchanged.
Preference v1, existing checkpoint/session formats, API 1 and pins stay fixed.
Gameplay SHA-256 is `fe98c5c60eb8a365a290d4f6696eede070f6e15b518f0264aea123934529c466`.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed through
  `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`.
  Final logs contain no compiler/linker warnings.
- Full Dev CTest passed **104/104** through the pinned wrapper with
  `ctest --preset dev --parallel 2 --output-on-failure`. Focused Release and ASan
  each passed **26/26** with the same wrapper and
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^startup-routing-contract$|^preferences-contract$|^initial-loading-(contract|window)$|^session-(startup|opening|storage|record|clock|autosave|exit)-contract$|^desktop-contract$|^login-restore-contract$|^login-(actions|exit|roster|loading|retirement)-|^behavior-(selection|lifecycle)$|^base-catalog-contract$|^window-lifecycle$'`.
  After final review contained feedback-layout errors and added an unrenderable
  translation regression, rebuilt affected paths passed **4/4 on each preset**:
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^startup-routing-contract$|^desktop-contract$|^session-startup-contract$|^login-restore-contract$'`.
- Installed the final Release build through the pinned wrapper to
  `/tmp/hacker élite M8c2 install`. From /tmp, the built Release startup contract
  with installed base/ICU and installed app passed on dummy/software and Cocoa/Metal.
  The application subprocesses independently verify persisted JSON, explicit-login
  byte/timestamp preservation and untouched disposable profiles. The contract also
  renders en-xa and checks that missing feedback glyphs retain the destination.
- Installed asset-free lifecycle, base/example bytes, three NOTICE copies and
  gameplay identity passed. A preceding v30 install's session rejects before an
  absent mask or invalid seed is consulted, preserving all bytes/timestamps.
- New C++ formatting, driver Ruff/format, affected Python/JSON, CI YAML/embedded
  Python, documentation links, immutable inventory/architecture checksum and staged
  diff checks passed. Twenty-one fixture/example files only advance base pins;
  three existing CLI drivers explicitly retain direct login and avoid default
  personal settings. Original HEAD/status, 149 recorded hashes and two consulted
  path hashes remain unchanged. Public checks use authored assets and disposable
  profiles/settings; no retail inputs or personal configuration were used.

Linux/GCC and Windows/MSVC CI includes the installed startup contract, but remote
jobs were not executed. Default OS-directory lookup is compiled against the
[official SDL contract](https://wiki.libsdl.org/SDL3/SDL_GetPrefPath); local runtime
checks use explicit isolated directories. Windows, Apple Silicon and minimum
compilers remain untested. Native options/patch conversion, a cross-file preference/
session transaction, power-loss recovery, required provider state and full native
simulation are unsupported. Injected SDL input/rendering does not prove native
executable, audible, interactive OS or pixel parity.

M8/M9 remain open for their acceptance audit, now the next checkpoint. M10 audio,
remaining M11 navigation, M12 inspection, M13 mail and M14 platform acceptance
remain separate work. The overall migration goal remains active.

## M8/M9 local requirement audit, 2026-11-04

The [requirement matrix](docs/evidence/onboarding-session-audit.md) maps every M8/M9
stage requirement to current implementation and observable checks. M8/M9 are now
accepted locally for the supported source model and the plan's engine-created-save
alternative. This does not claim conversion of native/source saves or serialization
of Lua locals. Frozen provider/schema identity is stored and checked, while required
nonempty provider state rejects explicitly. Native full simulation, audio and
other-platform execution remain outside this local acceptance.

The audit added a missing frontend verification boundary. startup-routing-contract
now snapshots UI-generated selected and booted records, exits, then launches a
second executable process with new SDL/content/frontend owners. With the generation
mask absent, that process restores the selected gateway to explanation and the
completed session to Desktop, comparing its whole encoded model with the saved
expectation. C++ and Python check that profile/session bytes and timestamps remain
unchanged. Explicit Return clears selected-stage first-time settings; the completed
false flag stays byte/timestamp-identical. Fast selected handoff/connection/boot
providers shorten this fixture; existing native timing contracts remain separate.
The contract runs production Frontend but is not the installed main event loop.

The [three-path source comparison](docs/source-revisions/2026-11-04-onboarding-session-audit.json)
checks current source state fields, lifecycle and serialization at unchanged clean
HEAD. The source's Common binary/version-1 date conversion is not imported into
standalone JSON records. Existing slice evidence supplies native anchors; no fresh
Ghidra/native-execution result is claimed by this verification-only audit.
Production code/content is unchanged. Base 0.31.0/runtime v31, formats, pins and
gameplay SHA-256 `fe98c5c60eb8a365a290d4f6696eede070f6e15b518f0264aea123934529c466`
stay fixed.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed through the pinned wrapper with
  `cmake --build --preset PRESET --parallel 2`. Each passed **7/7** focused CTests
  through `uv run --no-project --with cmake==3.28.4 ctest --preset PRESET --parallel 2 --output-on-failure -R '^startup-routing-contract$|^session-record-(contract|probe)$|^session-storage-contract$|^session-opening-contract$|^onboarding-profile-contract$|^login-restore-contract$'`.
  These rerun state/compatibility/rejection/opening checks as well as the new process
  boundary. Final build logs contain no compiler/linker warnings. The preceding
  M8c2 full Dev 104/104 and final affected 4/4 checks cover unchanged production code;
  this audit does not claim another full-suite run.
- Installed Release to `/tmp/hacker élite M8-M9 audit install`. From /tmp the built
  contract, installed base/ICU and installed app passed on dummy/software and
  Cocoa/Metal. Both runs include second-process selected/booted restoration and
  the independent main startup/override subprocesses. Tests use authored assets,
  generated credentials and disposable profile/settings directories.
- Installed probes restored a preceding compatible v31 session before absent-mask/
  invalid-seed work, preserving bytes/mtimes. Installed asset-free app lifecycle,
  base/example bytes, three NOTICE copies and unchanged gameplay identity passed.
- New C++ formatting, Python Ruff/format and syntax, documentation links/anchors,
  immutable source inventory/architecture checksum and staged diff checks passed.
  Original HEAD/status, 149 recorded file hashes and the three consulted hashes
  remain unchanged. No retail inputs or personal profiles/settings were used.

Linux/GCC, Windows/MSVC and macOS/AppleClang CI already run this driver, so the
new process boundary is included without a workflow change. Remote jobs were not
executed. Windows, Apple Silicon, minimum compilers, default OS preference paths,
physical input, audible output, whole-language and native visual/executable parity
remain unverified. Audio integration remains M10 even for accepted earlier flows.

Next: **M10a UN05 decoding through pinned MikMod**, with owned input/PCM, rewind,
replacement and teardown checks before device/playlist integration. Later M11/M12/
M13/M14 work remains open, and the overall migration goal remains active.

## M10a device-free UN05 decoding, 2026-11-04

The installed music probe now converts owned UN05 input to bounded stereo s16le
PCM without retail assets or an audio device. [Decoder evidence](docs/evidence/un05-decoder.md)
records fresh Ghidra identity and SgPlayMod/SgStopMod ownership/order, the
[five-path source comparison](docs/source-revisions/2026-11-04-un05-decoder.json),
upstream release/build/UNI guidance, local fixes and remaining limits.

MikMod 3.3.16 is archive-hash-pinned and built statically as C11 with the no-sound
driver and UNI loader registered once. Hardware/file drivers, depackers, threads,
SIMD and high-quality mixing are disabled. The decoder enforces one owner,
32 MiB input, 8,000..65,535 Hz and at most 16,384 stereo frames per read. It stops
old music before replacement, including failure. Rewind recreates the module/mixer.
Two hash-checked source fixes resolve failures exposed by the authored fixtures:
noise history leaking across restart, and undefined negative sample left shift.
No sanitizer suppression is used. The ordinary app still has no audio playback.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed with
  `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`.
  Each passed **4/4** focused CTests with
  `uv run --no-project --with cmake==3.28.4 ctest --preset PRESET --parallel 2 --output-on-failure -R '^un05-contract$|^resources-(probe|lifecycle)$|^window-lifecycle$'`.
  The new contract halts on ASan/UBSan errors and checks authored valid PCM,
  exact rewind/replacement across lifetimes, partitioned reads, exclusive ownership,
  finite end/restart, invalid/truncated/oversized input and CLI output failures.
  Python independently checks portable PCM size/geometry/hash and process repeatability.
  No new full-suite run is claimed; production frontend/content is unchanged.
- Initial configuration used `cmake --preset PRESET -DFETCHCONTENT_FULLY_DISCONNECTED=OFF`
  through the pinned wrapper to fetch the new dependency. Final build logs have no
  compiler/linker warnings. Upstream CMake deprecation and HarfBuzz configuration
  notices remain. Generated configs for all three presets confirm disabled drivers,
  threads, depackers and high-quality mixing.
- Installed Release using `cmake --install build/release --prefix '/tmp/hacker élite M10a install'`.
  From /tmp, tests/un05.py passed against the installed music probe and built Release
  contract. Installed asset-free app lifecycle passed on dummy/software and Cocoa/Metal.
  Shared/bundle MikMod notice, upstream AUTHORS/COPYING.LESSER bytes and NOTICE copies
  match. No upstream headers/libraries/tools were installed. Base/runtime remains
  0.31.0/v31 with gameplay SHA-256
  `fe98c5c60eb8a365a290d4f6696eede070f6e15b518f0264aea123934529c466`.
- Optional Linux retail checks decoded two seconds of all six music.dat tracks at
  48 kHz. Geometry matches source notes and Dev PCM equals halt-on-error ASan/UBSan
  output. [Archive/member/PCM hashes](docs/evidence/un05-retail-prefixes.json) record
  the inputs/settings. The archive stayed unchanged; retail files and PCM stay in /tmp.
- Formatting/lint, CI YAML/embedded Python, documentation links, source inventory,
  architecture checksum and staged diff checks passed. Original source HEAD/status
  and 151 captured hashes, including consulted shared-backend paths, remain unchanged.

CI includes synthetic decoding and installed-probe checks on Linux/GCC,
Windows/MSVC and macOS/AppleClang; remote jobs were not executed. Windows, Apple
Silicon and minimum compiler versions remain untested. PCM checks do not prove
listening, native sample/gain parity, complete-song effects, device/callback timing
or cross-platform identical output. Byte/block limits are not a decoded-heap
budget or sandbox. No script host call, pack rule, text or saved-state schema is
added. WAV effects/voices, SDL device playback, selected playlist policy, mute/volume
and audible acceptance remain M10 work. Next is **M10b WAV/effects mechanism**;
remaining M11/M12/M13/M14 and the overall migration goal remain active.

## M10b WAV decoding and effect voices, 2026-11-04

The installed sound probe now decodes complete PCM WAVs to portable s16le without
an audio device. EffectVoices caches immutable decoded samples and provides
independent one-shot cursors in one shared 15-voice pool. Failed preparation
preserves the old cache/voices; successful replacement stops only voices using
that key's previous sample. Generational handles keep old reads/stops from
changing reused slots. The app remains silent and gain is unity.

[Effect evidence](docs/evidence/wav-effects.md) records fresh exact Ghidra identity,
native SgInitialise/SgPlaySound/SgShutdown reads, the
[three-path source comparison](docs/source-revisions/2026-11-04-wav-effects.json),
official SDL APIs and implemented limits. A bounded complete-RIFF/PCM admission
check runs before existing pinned SDL decoding/conversion. It accepts 8/16-bit
mono/stereo at 8,000..96,000 Hz and at most 8 MiB input/16 MiB PCM. Unsupported
formats reject explicitly. Cache limits are 256 keys and 64 MiB retained PCM;
reads allow at most 16,384 whole frames. Temporary decode/replacement memory is
additional. No dependency/toolchain or script API change is introduced.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed with
  `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`.
  Each passed **5/5** focused CTests with
  `uv run --no-project --with cmake==3.28.4 ctest --preset PRESET --parallel 2 --output-on-failure -R '^effect-voices-contract$|^un05-contract$|^resources-(probe|lifecycle)$|^window-lifecycle$'`.
  The new contract halts on ASan/UBSan errors. Project wrappers and MikMod are
  instrumented; SDL retains its existing normal build flags. Final build logs have
  no compiler/linker warnings. No new full-suite run is claimed.
- Public fixtures author mono unsigned-8, mono/stereo signed-16 and padded metadata.
  Independent Python checks exact PCM values, geometry and SHA-256. The C++ contract
  checks input lifetime, overlap, selective/failed replacement, cache growth,
  natural EOF/tail clearing, entry/PCM budgets, 15-voice exhaustion/reuse, stale
  handles and repeated teardown. CLI corruption/size/output-failure checks preserve
  previous data. No retail bytes or personal settings/profiles are used publicly.
- Installed Release using `cmake --install build/release --prefix '/tmp/hacker élite M10b install'`.
  From /tmp, tests/effect_voices.py passed with the installed sound probe and built
  Release contract. Installed asset-free lifecycle passed on dummy/software and
  Cocoa/Metal. Installed base bytes, three NOTICE copies and gameplay identity
  match. Base 0.31.0/runtime v31 and gameplay SHA-256
  `fe98c5c60eb8a365a290d4f6696eede070f6e15b518f0264aea123934529c466`
  remain fixed.
- Optional Linux sounds.dat comparison decoded all **48 WAVs**, including all
  eighteen source preload effects. Every full PCM output matches independent
  Python wave/raw conversion byte for byte, with equal rate/channels/frame counts.
  The evidence records archive SHA-256 and reference procedure. The archive stayed
  unchanged; extraction and PCM outputs remain outside Git. Other retail variants
  were not checked.
- C++ formatting, Python Ruff/format/syntax, CI YAML/embedded Python, documentation
  links, immutable inventory/architecture checksum and staged diff checks passed.
  Original source HEAD/status and 149 captured file hashes remain unchanged.

CI includes synthetic and installed sound-probe checks on Linux/GCC,
Windows/MSVC and macOS/AppleClang; remote jobs were not run. Windows, Apple Silicon,
minimum compilers, audible output, native device/resampler/mixer output and callback
scheduling remain unverified. Native gain/mute, readiness and game/UI requests are
not implemented by this device-free mechanism. No pack rule, host call, catalog
or persisted schema changes. Next is **M10c SDL device/mixing ownership**, followed
by selected audio policy and live integration. Remaining M10/M11/M12/M13/M14 and
the overall migration goal remain active.

## M10c SDL device and mixing ownership, 2026-11-04

AudioOutput now composes the effect cache/cursors and UN05 decoder with one owned
SDL logical device. SDL mixes/resamples bound streams; all decoding, resource
work and completion remain on the control thread. Source queues target 100 ms
with bounded fills. Independent 0..1 effect/music gain inputs include mute without
pausing cursor advancement. A decoded effect retains its slot until flushed SDL
output drains. Music completion also waits for queued output and currently plays
one pass. The frontend remains silent pending selected audio policy/live wiring.

[Output evidence](docs/evidence/audio-output.md) records fresh exact native identity,
SgInitialise/SgShutdown/SgPlayMod/SgStopMod order, the
[four-path source comparison](docs/source-revisions/2026-11-04-audio-output.json),
official SDL guidance, ownership/scheduling and limits. The output owns its SDL
subsystem reference and starts paused. It detaches observers, drops streams,
closes only its logical device and preserves external audio references/devices.
Default music rate/device preference is 22,050-Hz s16 stereo; actual device
format and physical buffer timing remain SDL's choice. No dependency/toolchain,
Lua host API, behavior, catalog or save-schema change is introduced.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed with
  `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`.
  Each passed **6/6** focused CTests with
  `uv run --no-project --with cmake==3.28.4 ctest --preset PRESET --parallel 2 --output-on-failure -R '^audio-output-contract$|^effect-voices-contract$|^un05-contract$|^resources-(probe|lifecycle)$|^window-lifecycle$'`.
  Project wrappers and MikMod are instrumented and the audio contract halts on
  ASan/UBSan errors; SDL retains normal vendor flags. Final build logs have no
  compiler/linker warnings. No new full-suite run is claimed.
- Real SDL dummy-device postmix checks use authored 11,025-Hz mono, 44,100-Hz stereo,
  a one-frame effect and a finite UN05 module. They check resampling/overlap, active
  gain/mute, channel order, music/effect coexistence, independent stops, full paused
  pool retention, natural drain, stale handles and corrupt/selective replacements.
  Invalid gains/device/backend reject explicitly. A duplicate output fails without
  disrupting live playback. Teardown stops observer counts while another logical
  device and an external audio reference remain valid; repeated create/play/destroy
  leaves no active observer or owned subsystem reference. No physical audio was used.
- Installed Release using `cmake --install build/release --prefix '/tmp/hacker élite M10c install'`.
  From /tmp, tests/audio_output.py passed with the installed audio probe and built
  Release contract. The installed probe used --silent/dummy, completed authored
  inputs and rejected an invalid backend. The probe previews at most three seconds;
  long inputs can report unfinished without a decode/device failure.
- Installed asset-free application lifecycle passed on dummy/software and Cocoa/Metal.
  Installed base bytes, three NOTICE copies and gameplay identity match. Base
  0.31.0/runtime v31 and gameplay SHA-256
  `fe98c5c60eb8a365a290d4f6696eede070f6e15b518f0264aea123934529c466`
  remain unchanged. No retail inputs or personal profiles/settings were used.
- C++ formatting, Python Ruff/format/syntax, CI YAML/embedded Python, documentation
  links, immutable source inventory/architecture checksum and staged diff checks
  passed. Original source HEAD/status and 149 captured hashes remain unchanged.

Linux/GCC, Windows/MSVC and macOS/AppleClang CI include the synthetic/installed
output contract, but remote jobs were not run. Windows, Apple Silicon, minimum
compilers, physical playback/listening, native mixing/clipping/resampler/latency,
hotplug, callback timing and underrun recovery remain unverified. Frequent
control-thread pumping is required; frontend wake integration is still pending.
Native infinite playback and selected playlist/effect/gain/enabled policy are
not implemented by this one-pass mechanism. SDL operation failures are checked,
but allocation/failure injection at every SDK call is not claimed. Next is
**M10d selected audio policy and live integration**, split into bounded provider/
execution and consumer slices as needed. Remaining M10/M11/M12/M13/M14 and the
overall migration goal remain active.

## M10d1 selected menu music, 2026-11-04

The base menu.music Lua provider now owns pending requests, enabled state, six-track
order/index and native 85/128 infinite-current-track requests. MenuMusicPolicy
activates the selected provider and stages one validated command at most. MenuMusic
executes it through Resources/AudioOutput only after a successful export. Failure
or cancellation stops owned music and makes the owner inert, without default
fallback or automatic retry. Repeat rewinds retained bytes in the same SDL stream;
one-pass C++ callers keep their existing default. The normal frontend remains
silent until M10d2.

[Music evidence](docs/evidence/menu-music.md) records fresh exact native identity,
append order, Play/NextSong/Update/Stop, enabled branches and disassembled x87
volume conversion. It separates native behavior from source pending-intent timing
and standalone failure handling. The [three-path source record](docs/source-revisions/2026-11-04-menu-music.json)
remains read-only. No ScummVM playlist manager/mixer is copied. The
[pack contract](docs/CONTENT_PACKS.md#implemented-m10d1-menu-music) documents exports,
host operations, transient state, replacement and failure semantics.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed with
  `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`.
  Dev passed **108/108** with
  `uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure`.
  Release and ASan each passed **8/8** with the same ctest command using their
  preset and `-R '^menu-music-contract$|^audio-output-contract$|^effect-voices-contract$|^un05-contract$|^behavior-selection$|^gameplay-pack-probe$|^session-record-contract$|^session-storage-contract$'`.
  Project wrappers and MikMod are instrumented; SDL retains normal vendor flags.
  Final build logs contain no compiler/linker warnings. An earlier full run was
  discarded after a Lua comment changed its content identity during execution;
  the final 108-test run used fixed content throughout.
- Synthetic default-policy checks cover order/wrap/gain, request/readiness gates,
  repeated requests/enabled sync, disable/reset/re-enable and cancellation.
  Independent replacement checks cover custom finite/muted and silent providers,
  staged-then-failed commands, invalid types/path/gain, multiple commands, module
  calls, export/schema/feature mismatch and budget exhaustion. Real SDL dummy
  postmix observes fresh nonzero PCM after the finite UN05 fixture's first pass
  while its resource file is unavailable. Selection stays bluevalley; external
  stop advances. Failed owners do not retry, and a cancelled old owner's
  destruction preserves newer playback.
- Installed Release using `cmake --install build/release --prefix '/tmp/hacker élite M10d1 install'`.
  From /tmp, tests/menu_music.py passed with the installed selected-music probe,
  installed ICU/base pack and built Release contract. The probe mutes its logical
  device independently of selected stream gain and previews for 2.4 seconds.
  Installed asset-free lifecycle passed on dummy/software and Cocoa/Metal.
  Installed base bytes and three NOTICE copies match source.
- Base **0.32.0** and runtime **org.hackerelite.lua-5.5.1.v32** add menu-music-v1.
  API 1 and save wire versions stay fixed. Resolved base gameplay SHA-256 is
  `5cc061758c16c4b3301404f4d413a13bdd7d67be92a9fefc2160103a4b381fce`.
  Actual v31 records produced by the preceding installed probes reject with
  gameplay-mismatch before resource-mask/seed processing; profile/session bytes
  and modification times remain unchanged. Existing examples/fixtures advance
  only their exact base dependency pins. No retail inputs or personal data used.
- C++ formatting, new Python Ruff/format, affected Python syntax, CI YAML/embedded
  Python, JSON, documentation links, immutable source inventory/architecture
  checksum and staged diff checks passed. Source HEAD/status and all 149 captured
  hashes remain unchanged; the three consulted paths match their recorded hashes.

CI includes synthetic and installed music checks for Linux/GCC, Windows/MSVC and
macOS/AppleClang, but remote jobs were not run. Windows, Apple Silicon, minimum
compilers, physical playback/listening and native mix/loop-seam/timing parity
remain unverified. No different-playlist fade or generic playlist registry is
added. Next is **M10d2 frontend menu music request/pump/lifetime wiring**. Effect
policy/consumers, saved audio settings and remaining M10/M11/M12/M13/M14 acceptance
remain open; the overall migration goal stays active.

## M10d2 frontend menu music, 2026-11-04

Frontend now owns one AudioOutput/MenuMusic pair across login, onboarding, boot,
Desktop and logoff. Constructor completion prepares the selected stream before
first draw and resumes the logical device. Login/loading entry and Load set
coalesced pending intent. Each frontend update services audio independently of
session speed; active providers wake at 16 ms even on idle/paused screens.
Accepted close cancels after required saving; rejected close retains music.
Initialization/runtime failures end the run and unwind without default fallback.
Shell/static previews still construct no audio owner.

[Frontend evidence](docs/evidence/frontend-music.md) records fresh native
Login/FirstTime Create, Run_MainMenu, setcallbacks, GciIdleFunc, GciMainLoop and
idle. It distinguishes native/source timing from the retained standalone clock/UI
order. The [four-path source record](docs/source-revisions/2026-11-04-frontend-music.json)
remains read-only. Base 0.32.0/runtime v32, pack bytes, API/wire versions and resolved
gameplay identity are unchanged. Effects and saved audio settings remain later work.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed with
  `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`.
  Dev passed **109/109** with
  `uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure`.
  Release and ASan each passed **8/8** using
  `uv run --no-project --with cmake==3.28.4 ctest --preset PRESET --parallel 2 --output-on-failure -R '^frontend-music-contract$|^menu-music-contract$|^audio-output-contract$|^desktop-contract$|^startup-routing-contract$|^session-autosave-contract$|^session-exit-contract$|^initial-loading-contract$'`.
  Project wrappers/MikMod are instrumented; SDL retains normal vendor flags.
  Final build logs contain no compiler/linker warnings.
- The new contract checks selected setup before drawing, idle wake/refill and
  fresh dummy postmix PCM after the finite fixture's first pass, New User/Return
  retention, custom/silent providers, constructor/runtime failure, accepted close
  and final subsystem release. The real app checks base/custom/silent startup,
  sanitized errors and invalid backend failure; shell/static preview succeed with
  that invalid backend. No retail inputs or personal profiles/settings used.
- Existing frontend fixtures now include authored bluevalley UN05 bytes, and all
  CTests select dummy audio. Broader checks exposed a simultaneous-old/new-owner
  simulated restart and manually assembled data without resources. The restart
  now destroys its old frontend; the loading fixture supplies resources. Frontend
  explicitly rejects missing resources. Paused autosave checks expect the earlier
  audio wake while retaining save-deadline/state checks.
- Installed Release with `cmake --install build/release --prefix '/tmp/hacker élite M10d2 install'`.
  From /tmp, tests/frontend_music.py passed against the installed app, ICU/base
  and built Release contract on dummy/software and Cocoa/Metal, both with dummy
  audio. Installed base bytes and three NOTICE copies match source. The installed
  pack probe confirms unchanged gameplay SHA-256
  `5cc061758c16c4b3301404f4d413a13bdd7d67be92a9fefc2160103a4b381fce`.
- New C++/changed autosave formatting, new Python Ruff/format, affected Python
  syntax, CI YAML/embedded Python, JSON, documentation links and immutable source
  inventory/architecture checksum checks passed. Source HEAD/status and all 149
  captured hashes remain unchanged; four consulted paths match their records.
  Complete staged diff and whitespace checks passed.

CI includes the synthetic/installed frontend checks but remote jobs were not run.
Windows, Linux, Apple Silicon, minimum compilers, physical playback/listening,
native sample/loop-seam/interleaving parity, hotplug and sustained event/thread
stalls remain unverified. Next is **M10d3 shared-control click effect policy and
requests**, followed by onboarding effects and saved audio settings. Remaining
M10/M11/M12/M13/M14 acceptance and the overall migration goal stay active.

## M10d3 selected shared-control click, 2026-11-04

The base ui.click Lua configuration selects mouseclick.wav at exact native quarter
gain. ClickSound stages/validates one completed choice, releases its VM and preloads
once. Zero commands mean silence; missing/corrupt samples stay Unavailable and log
once. Invalid providers reject without default fallback. Valid press feedback uses
the existing fifteen voices; per-sample gain multiplies the independent effects
master without changing other voices or music. Frontend binds the current screen's
manager before dispatch and blocks late feedback after accepted close.

[Click evidence](docs/evidence/click-sound.md) records fresh native mouse,
button_click, EclClickButton, SgPlaySound and channel/default-callback registration.
It separates source preloading and 64/255 gain approximation from native retries
and exact 32/128 volume. The [four-path source record](docs/source-revisions/2026-11-04-click-sound.json)
remains read-only. The audio-content CMake target now owns selected music/click
bridges; the audio mechanism remains separate. No dependency/toolchain change.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed with
  `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`.
  Dev passed **110/110** with
  `uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure`.
  Release and ASan each passed **9/9** using
  `uv run --no-project --with cmake==3.28.4 ctest --preset PRESET --parallel 2 --output-on-failure -R '^click-sound-contract$|^frontend-music-contract$|^menu-music-contract$|^audio-output-contract$|^login-pointer-contract$|^configured-input-contract$|^behavior-selection$|^session-record-contract$|^session-storage-contract$'`.
  Sanitizer compile flags were checked on the click bridge/audio mechanism;
  project wrappers/MikMod are instrumented and SDL retains normal vendor flags.
  Final build logs contain no compiler/linker warnings.
- Synthetic PCM postmix checks cover exact quarter output, independent voice/master
  gain products, invalid gains and shared voice exhaustion. Cached playback works
  after removing its file; unavailable configuration does not retry when the file
  appears. Invalid/staged-then-failed providers preserve an active sample. Separate
  custom/silent/unavailable, cancellation, signature/feature/schema, host/path/kind,
  budget and result checks passed. Press checks cover callback order, repeats,
  hover/release/activate suppression, stale identity, clear, passive labels,
  New User/Return and accepted-close cancellation. The login image panel correctly
  retains its default down callback; it is not treated as a passive label.
- Installed Release with `cmake --install build/release --prefix '/tmp/hacker élite M10d3 install'`.
  From /tmp, tests/click_sound.py passed against installed app/ICU/base and built
  Release contract on dummy/software and Cocoa/Metal, both with dummy audio.
  Real app startup checks cover default/custom/silent/unavailable configuration,
  one unavailable diagnostic and sanitized provider failures. Installed base bytes
  and three NOTICE copies match source. Runtime checks used synthetic resources
  and disposable storage, without personal profiles/settings.
- Base **0.33.0**/runtime **org.hackerelite.lua-5.5.1.v33** add ui-click-v1.
  API 1 and save wire versions stay fixed. Resolved base gameplay SHA-256 is
  `d3c421e0134a18d09b23db49f3c0b691391145ccabf9681a24df4d98a625dd22`.
  Actual v32 checkpoint/session files made by the preceding installed probes reject
  through the installed v33 storage probe with gameplay-mismatch before absent
  mask/invalid-seed processing; all profile/session bytes and mtimes stay fixed.
  Existing example/custom-provider fixtures advance exact base dependency pins.
  The shared login dataset adds an authored 8-bit click WAV so quiet-startup checks
  use complete inputs; unavailable-sample checks remain separate.
- New/touched audio C++ formatting, new Python Ruff/format, affected Python/JSON
  syntax and CI YAML/embedded Python checks passed. Source HEAD/status and all
  149 captured hashes remain unchanged. Documentation links, immutable source
  inventory/architecture checksum and complete staged diff/whitespace checks passed.

CI includes synthetic and installed checks but remote jobs were not run. Linux,
Windows, Apple Silicon, minimum compilers, physical playback/listening, native
sample/mix/latency parity and hotplug remain unverified. No per-press VM/state
API, onboarding sound sequence or persisted audio settings are added. Next is
**M10d4 selected onboarding effects** using the same output/voice budget. Remaining
M10/M11/M12/M13/M14 acceptance and the overall migration goal stay active.

## M10d4a initial connection sounds, 2026-11-04

The selected initial-loading rule now preloads twelve samples and requests
server-arrival, accepted-digit, ringout and pickup sounds at its existing phase
boundaries, with native quarter gain. LoadingSequence publishes bounded commands
only after a successful invocation/presentation update. Failure/cancel drops
undrained requests. Frontend drains before About handoff through EffectPlayback,
which reuses shared samples without replacing active voices. Unavailable keys
skip once; full voices do not steal. Pickup survives old-screen destruction.

[Loading sound evidence](docs/evidence/loading-sounds.md) records fresh
Script31/92/32, PhoneDialler DialNumber/UpdateSpecial/UpdateDisplay and SgPlaySound.
UpdateSpecial disassembly confirms x87 truncation and the strict >109-ms gate.
The [three-path source record](docs/source-revisions/2026-11-04-loading-sounds.json)
remains read-only. Entry-only preload and deferred world creation are distinguished
from native/source order. No dependency/toolchain or display-text change.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed with
  `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`.
  Dev passed **111/111** with
  `uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure`.
  Release and ASan each passed **9/9** using
  `uv run --no-project --with cmake==3.28.4 ctest --preset PRESET --parallel 2 --output-on-failure -R '^loading-sounds-contract$|^initial-loading-contract$|^initial-loading-window$|^click-sound-contract$|^frontend-music-contract$|^audio-output-contract$|^behavior-selection$|^session-record-contract$|^session-storage-contract$'`.
  Executor sanitizer flags were checked; project wrappers/MikMod are instrumented
  and SDL retains normal vendor flags. Final builds have no compiler/linker warnings.
- The new contract traces default preload/cue order, quarter gain, timer equality,
  accepted/repeated digits, late frames and the extra completion pass. It checks
  custom/error/budget/feature/result cases, bounded staging/pending queues and
  cancellation without leaked sound. SDL dummy postmix checks exact gain products;
  shared sample reuse preserves an active voice and playback works after file
  removal. Full pools skip without stealing or stopping music; unavailable keys
  stay disabled after a file appears and preparation keys are bounded.
- Frontend checks consume entry preloads, emit one cue per accepted phase/digit,
  keep pickup through About without creating a premature session and discard a
  queued cue on Return. The shared login fixture supplies authored initial/digit
  WAVs; cloned default-number fixtures declare the new feature explicitly.
- Installed Release with `cmake --install build/release --prefix '/tmp/hacker élite M10d4a install'`.
  From /tmp, tests/loading_sounds.py passed against installed app/ICU/base and built
  Release contract on dummy/software and Cocoa/Metal, both with dummy audio.
  Installed startup checks use real first-time preference transport and selected
  default/custom/silent/unavailable/error flows. Base bytes, three NOTICE copies
  and gameplay identity match source. Runtime inputs are synthetic resources and
  disposable storage, without personal profiles/settings.
- Base **0.34.0**/runtime **org.hackerelite.lua-5.5.1.v34** add initial-loading-sounds-v1.
  API 1 and save wire versions stay fixed. Resolved base gameplay SHA-256 is
  `04969d175a565a93e3358c92a934b69624575a8c71018c5b0cbf097efc4d6c7e`.
  Actual v33 checkpoint/session files made by the preceding installed probes reject
  through installed v34 storage with gameplay-mismatch before absent mask/invalid
  seed processing; all profile/session bytes and mtimes stay fixed. Exact base pins
  advance in examples/fixtures. No persisted sound queue/provider state is added.
- New/touched audio C++ formatting, new Python Ruff/format, affected Python/JSON
  syntax and CI YAML/embedded Python checks passed. Final driver formatting keeps
  the same AST. Source HEAD/status and all 149 captured hashes remain unchanged.
  Documentation/source-manifest and staged diff checks complete this checkpoint.

CI includes synthetic/installed checks but remote jobs were not run. Linux,
Windows, Apple Silicon, minimum compilers, physical playback/listening, native
sample/mix/latency parity and scheduling under sustained stalls remain unverified.
Next is **M10d4b gateway and boot effects**, followed by other UI consumers and
saved volume/mute settings. Remaining M10/M11/M12/M13/M14 acceptance and the overall
migration goal stay active.

## M10d4b gateway and boot sounds, 2026-11-04

Selected gateway Lua now requests reverse/arrival and accepted 1/2/7/1 digits at
native quarter gain, with silent acknowledgement/completion. Selected boot Lua
requests done once per fourteen check rows, with silent download/terminal phases.
SoundCommandQueue shares bounded invocation/pending delivery with initial loading.
Frontend checks Return before execution and drains before completion/save handling.
Prepared boot requests wait for publication; failure/retry cannot replay them.

[Evidence](docs/evidence/gateway-sounds.md) records fresh Script34/35/93/36/40/41/42,
PhoneDialler::UpdateDisplay and SgPlaySound reads, with unchanged strict dialler
cadence and explicit preload/publication differences. The [four-path source record](docs/source-revisions/2026-11-04-gateway-sounds.json)
remains read-only. No dependency/toolchain or display-text change is introduced.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed with
  `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`.
  A duplicate Dev invocation was stopped; the subsequent sequential rebuild passed.
  Dev passed **112/112** with
  `uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure`.
  Release and ASan each passed **11/11** with
  `uv run --no-project --with cmake==3.28.4 ctest --preset PRESET --parallel 2 --output-on-failure -R '^gateway-sounds-contract$|^loading-sounds-contract$|^gateway-connection-contract$|^gateway-boot-contract$|^session-startup-contract$|^desktop-contract$|^login-restore-contract$|^audio-output-contract$|^behavior-selection$|^session-record-contract$|^session-storage-contract$'`.
  Changed UI/frontend/new contract sanitizer flags were verified. Project wrappers
  and MikMod are instrumented; SDL retains normal vendor flags. Final build logs
  contain no compiler/linker warnings.
- Synthetic checks cover native cue/preload order and gain, timer equality,
  repeated departure, exact-640 silence, filtered digits and fourteen boot rows.
  Independent custom/silent/error providers cover context grant denial, invalid
  inputs/results, module-time calls, rollback, queue bounds and cancellation.
  Frontend checks cover normal gateway execution, queued Return cancellation,
  publication silence, completion-save retry and completed restoration without
  replay. POSIX write limits fail a real first save after boot preparation;
  the configured Windows branch uses an occupied slot for earlier rejection.
- Installed Release with `cmake --install build/release --prefix '/tmp/hacker élite M10d4b install'`.
  From /tmp, tests/gateway_sounds.py passed against the built Release contract and
  installed app/ICU/base on dummy/software and Cocoa/Metal, both with dummy audio.
  Contract navigation is distinct from real installed-app startup/close checks.
  Base bytes, three NOTICE copies and gameplay identity match source. Runtime
  inputs are synthetic resources and disposable storage, without personal data.
- Base **0.35.0**/runtime **org.hackerelite.lua-5.5.1.v35** add the two sound features.
  API 1 and save wire versions stay fixed. Resolved base gameplay SHA-256 is
  `24989e0d09df63923616db60dec6d76fde8375b991eba1a280e1296b75412a34`.
  Actual v34 checkpoint/session files created by the preceding installed probes
  reject through installed v35 storage as gameplay-mismatch before absent mask/
  invalid seed work; bytes and mtimes remain unchanged. Existing examples/fixtures
  advance exact dependency pins. No persisted sound/provider state is added.
- New C++ formatting, Python Ruff/format, affected Python/JSON syntax and CI YAML/
  embedded Python checks passed. Source HEAD/status and all 149 captured hashes
  remain unchanged. Documentation links, source inventory/architecture checksum
  and staged diff/whitespace checks complete this checkpoint.

CI includes the new synthetic/installed driver; remote jobs were not run. Linux,
Windows, Apple Silicon, minimum compilers, physical playback/listening, native
sample/mix/latency parity and scheduling under sustained stalls remain unverified.
Next is **M10d5 saved audio settings**, with other UI cues alongside their consumers.
Remaining M10/M11/M12/M13/M14 acceptance and the overall migration goal stay active.

## M10d5 saved audio settings, 2026-11-04

Preferences v2 adds source music/effects volumes, global mute and music enable,
preserving first-time state, including unset. Valid v1 reads remain unchanged;
explicit audio writes upgrade them. Frontend applies one snapshot before playback,
including login override, and retains login/silence on invalid initial reads until
explicit retry. Public setAudioPreferences saves first; preference failures retain
playback. Track/sample gains multiply independent user masters, so selected Lua
cannot overwrite user volume. Global mute/zero leaves playback running silently;
default music disable stops/resets. Options UI and live file watching remain unsupported.

[Evidence](docs/evidence/audio-settings.md) distinguishes the native music toggle
from inherited source master controls and records fresh Options defaults/change
and SgPlaySound reads. The [seven-path source record](docs/source-revisions/2026-11-04-audio-settings.json)
includes inherited Engine/defaults/mixer references. Source master defaults
192/256 replace temporary unity frontend gains; direct mechanism callers retain
unity. No dependency/toolchain or VM/host/gameplay rule change is introduced.

Validation on Intel macOS, AppleClang 21, CMake 3.28.4 and Ninja 1.13.2:

- Dev, Release and ASan builds passed with
  `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`.
  Dev passed **113/113** with
  `uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure`.
  Release and ASan each passed **11/11** with
  `uv run --no-project --with cmake==3.28.4 ctest --preset PRESET --parallel 2 --output-on-failure -R '^audio-preferences-contract$|^preferences-contract$|^startup-routing-contract$|^menu-music-contract$|^audio-output-contract$|^frontend-music-contract$|^click-sound-contract$|^gateway-sounds-contract$|^loading-sounds-contract$|^session-record-contract$|^session-storage-contract$'`.
  Changed preferences/probe, frontend, music/output and contract sanitizer flags
  were verified. Final builds contain no compiler/linker warnings.
- Fresh-process storage checks cover defaults, v1 read/v2 upgrade, nullable
  first-time, independent writes, no-op bytes/mtimes, strict fields/types/ranges,
  invalid CLI values and partial-write retry. SDL dummy postmix checks exact
  effect/track/master gain products, mute ownership, default disable/reset and
  custom policy under the same user master constraint. Removed music input checks
  guard against reload on mute/volume changes. Failure/retry, invalid startup,
  login override and first-time bootstrap checks pass.
- Existing startup fault cases now inject write failure after initial settings
  load; the deferred roster notice checks the selected catalog caption. Two older
  app fixtures now create their explicit preferences directories. Earlier runs
  exposed those assumptions and were stopped/corrected before the final full run.
- Installed Release with `cmake --install build/release --prefix '/tmp/hacker élite M10d5 install'`.
  From /tmp, tests/audio_preferences.py passed against the built Release contract
  and installed preferences probe/app/ICU/base on dummy/software and Cocoa/Metal,
  both with dummy audio. Installed app startup/close preserves configured bytes;
  storage and direct Frontend signal checks remain distinct. Inputs are authored
  resources and disposable profiles/settings. Base bytes and three NOTICE copies
  match source; no personal data or native executable was used at runtime.
- Base **0.35.0**/runtime **org.hackerelite.lua-5.5.1.v35**, API 1 and session/
  checkpoint wire versions stay fixed. Resolved gameplay SHA-256 remains
  `24989e0d09df63923616db60dec6d76fde8375b991eba1a280e1296b75412a34`.
  Actual preceding v35 checkpoint/session files open through installed storage
  before absent-mask/invalid-seed factory work; bytes and mtimes stay unchanged.
  Only application preference format v2 and an existing authored English/pseudo
  caption evolve. No new string ID or persistent provider state is added.
- New/touched mechanism C++ formatting, new Python Ruff/format, affected Python/
  JSON syntax and CI YAML/embedded Python checks passed. Source HEAD/status and
  all 153 captured hashes remain unchanged, including four inherited references
  beyond the preceding 149. Source inventory/architecture hash, documentation
  links and complete staged diff/whitespace checks complete this checkpoint.

CI includes the new driver; remote jobs were not run. Linux, Windows, Apple
Silicon, minimum compilers, physical playback/listening and native sample/mix/
latency parity remain unverified. Next is **M11b1 expanded map**, with remaining
UI cues alongside their consumers. Remaining M10/M11/M12/M13/M14 acceptance and
the overall migration goal stay active.

## M11b1a prepared expanded viewport, 2026-11-04

[WorldMapViewport/View](src/ui/world_map_viewport.h) now prepare the selected
ordinary/DEFCON large bitmap, camera and clipped opaque background/border.
Copyable camera state supports texture preparation before publication; pan reuses
the cache. The component is not yet composed into Desktop. PLAN splits M11b1 into
viewport, locations/controls and mode handoff so each has a separate checkpoint.

- Fresh read-only Ghidra checks establish the pinned Linux program identity and
  saved revision. Bounds, centre-preserving zoom, scroll clamps, strict >20ms pan,
  inclusive edges and native float/truncation stages are recorded in
  [evidence](docs/evidence/expanded-viewport.md). A fused residual preserves the
  stored-double pan threshold even where long double is double. No native
  executable was run or Ghidra annotation changed.
- On **macOS 26.7.1 x86-64, AppleClang 21**, all dev/release/asan builds pass with
  `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`.
  Final build logs have no compiler/linker warnings. Pins/toolchain minima stay
  fixed. ASan/UBSan apply to the new target through the existing project list.
- For each preset, `uv run --no-project --with cmake==3.28.4 ctest --preset PRESET --parallel 2 --output-on-failure -R '^(world-map-viewport-contract|compact-map-contract|desktop-contract|resources-lifecycle|resources-probe|archive-probe|tiff-probe|image-rendering|image-transforms|window-lifecycle)$'`
  passes **10/10**. These focused runs cover the new contract and shared resource,
  image, compact-map/Desktop and shell boundaries. The entire 114-test suite was
  not rerun for this isolated component; existing CI discovers the new CTest.
- New synthetic checks cover projection oracles that distinguish float storage,
  the 419-versus-420 pan threshold, zoom/scroll/clamp/finite inputs, rejection
  atomicity, timer/no-catch-up/clock-wrap behavior, camera copying, selected-only
  image loading, missing/corrupt rejection, opaque RGB, owned pixels after source
  removal, staged zoom, pan cache reuse, clipping and floating render-state
  restoration. Allocation failure is not fault-injected. The first run exposed
  an unsupported TIFF fixture tag; it was corrected to the existing admitted
  format before all final checks.
- `SDL_VIDEO_DRIVER=cocoa SDL_RENDER_DRIVER=metal python3 tests/world_map_viewport.py "$PWD/build/release/world-map-viewport-contract"`
  passes for ordinary/DEFCON authored fixtures and rejection cases. CTest uses
  dummy/software. No retail assets, personal saves or physical input are used.
- Installed Release with `cmake --install build/release --prefix '/tmp/hacker élite M11b1a install'`
  through the pinned wrapper. From /tmp, the installed asset-free app's
  `--smoke-test` passes on dummy/software and Cocoa/Metal with dummy audio.
  These are shell lifecycle checks; the built viewport harness is separate and
  does not establish an expanded frontend screen. Installed base bytes and all
  three NOTICE copies match source.
- Installed pack-probe --selection confirms resolved gameplay SHA-256
  `24989e0d09df63923616db60dec6d76fde8375b991eba1a280e1296b75412a34`.
  Base **0.35.0**/runtime **org.hackerelite.lua-5.5.1.v35**, API 1, Lua/numeric
  patches, session/checkpoint wire formats and save compatibility stay fixed.
  No host/export, string ID or persisted provider state is added.
- C++ formatting, Python Ruff/format and affected Python/JSON syntax checks pass.
  Source HEAD/status and all 153 captured hashes remain unchanged. The dated
  source record, unchanged initial inventory, architecture hash, documentation
  links and complete staged diff/whitespace checks complete this checkpoint.

Remote CI, Linux, Windows, Apple Silicon, minimum compilers, native GL raster/
sampling parity and other floating-point edges remain unverified. Next is
**M11b1b locations and controls**, followed by Desktop expansion/return handoff.
Route edits/snapshots and dialling follow separately. M10/M11/M12/M13/M14 acceptance
and the overall migration goal remain active.

## M11b1b1 map label placement, 2026-11-04

[WorldMapLayout](src/ui/world_map_layout.h) now adapts the source's separate
placement owner with eight candidates, weighted occupancy, bounded annealing,
timeout continuation and temporary-route bookkeeping. It consumes coordinates
and measured widths; rendering, text and selected controls remain next. PLAN
records this boundary within M11b1b.

- Fresh read-only Ghidra identity/options/analysis checks and candidate, objective,
  layout, RNG and destructor reads establish the pinned Linux contract.
  [Evidence](docs/evidence/map-label-layout.md) records addresses, float stages,
  20-proposal updates, the 1500ms batch-boundary clock and native temporary-count
  defect. No native executable or Ghidra mutation was used.
- Owned seeded UI mt19937 replaces source Common::RandomSource and native libc
  rand; no session RNG is touched. Wider counts/costs avoid source overflow.
  Temporary occupancy repair and no-fitting-label omission retain source safety
  choices. These differences do not establish exact native random placement.
- On macOS 26.7.1 x86-64/AppleClang 21, full dev/release/asan builds pass through
  `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`.
  Final compiler/linker logs have no warnings. Toolchain/dependency pins are fixed.
- For each preset, `uv run --no-project --with cmake==3.28.4 ctest --preset PRESET --parallel 2 --output-on-failure -R '^(world-map-layout-contract|world-map-viewport-contract|compact-map-contract|image-transforms|resources-lifecycle)$'`
  passes **5/5**, including ASan/UBSan. The new check independently measures total
  overlap, verifies native candidates/containment, omission/extreme coordinates,
  crowded-layout improvement, deterministic copies, termination, temporary
  add/remove during/after layout, timeout continuation/wrap and rejection without
  state/RNG changes. No retail assets or display are needed by the solver check.
  The full 115-test suite was not rerun; existing CI discovers the new target.
- Installed Release with the pinned wrapper and
  `cmake --install build/release --prefix '/tmp/hacker élite M11b1b1 install'`.
  From /tmp, installed `--smoke-test` passes with dummy/software/dummy audio.
  This checks the shell; the solver is still a separate component. Installed
  base files and all three NOTICE copies match, preserving the source notices.
  Installed pack-probe --selection confirms unchanged gameplay SHA-256
  `24989e0d09df63923616db60dec6d76fde8375b991eba1a280e1296b75412a34`.
- Base 0.35.0/runtime v35, API 1, Lua/numeric patches and save formats stay fixed;
  no host, catalog key, content bytes or persisted field changes. C++ format,
  affected JSON syntax, documentation links, source inventory/architecture hash
  and complete staged diff/whitespace checks pass. Source HEAD/status and all
  153 captured hashes remain unchanged; the adapted files retain source notices.

Remote CI, Linux/Windows/Apple Silicon/minimum compilers, alternate-font visual
acceptance and exact native placement remain unverified. Next is **M11b1b2 location
rendering and controls**, then Desktop mode handoff. M10/M11/M12/M13/M14 acceptance
and the overall migration goal remain active.

## M11b1b2 prepared expanded-map locations and controls, 2026-11-04

[ExpandedMap](src/ui/expanded_map.h) composes the prepared viewport/layout with
labels, colored markers, clipped route strips, IP/owner hover panels and shared
controls. Selected Lua owns visibility/color, cadence and intents; catalogs own
control/status/hover text. The component emits checked requests without changing
routes, connection state, RNG or storage. Desktop expansion is still unavailable.

- Fresh read-only Ghidra identity/options/analysis checks, create/draw/hover/action
  reads and zoom disassembly establish the supported Linux contract. [Evidence](docs/evidence/expanded-map.md)
  records addresses, distinct marker/control transforms, factor-two strict >200ms
  phase, gateway action boundaries and deferred native effects. No native program
  execution or Ghidra mutation was performed.
- Measured label height extends the existing 13px API for localized fonts. English
  base ASCII payloads retain source 63-byte limits; other text stays UTF-8 and
  uses shaping/fallback, clipping and whole-grapheme reveal. Stored float reveal
  at 50ms/unit is empty at 50ms and shows the first character at 51ms. Reveal runs
  while paused; map animation/pan/layout pause. UI randomness remains independent.
- Base **0.36.0**/runtime **org.hackerelite.lua-5.5.1.v36** add the transient
  desktop-expanded-map-v1 contract through ContentSet::activate. API 1, Lua 5.5.1,
  numeric patches, dependency/toolchain pins and save wire formats stay fixed.
  No persisted provider state or session field is added. Fixture/example exact
  dependencies are updated. Installed resolved gameplay SHA-256 is
  `bb1cab970b84fb1e81d7d947289612b895f8e22b019dcddebcb5f7afa8b3c9d8`.
- On **macOS 26.7.1 x86-64, AppleClang 21**, full dev/release/asan builds pass using
  `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`.
  Final compiler/linker logs have no warnings. The existing target flags apply
  ASan/UBSan to the new contract.
- Full Dev CTest passes **116/116** with
  `uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure`.
  This covers the shared pointer change and v36 content selection across existing
  frontend, profile, session, audio and localization flows.
- Focused Release and ASan each pass **12/12** with the pinned wrapper and
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(expanded-map-contract|world-map-layout-contract|world-map-viewport-contract|compact-map-contract|desktop-contract|login-pointer-contract|tooltip-contract|message-box-contract|base-catalog-contract|behavior-selection|behavior-lifecycle|session-record-contract)$'`.
  The new contract covers ordinary/DEFCON pixels, geometry, marker priority,
  hover, press feedback, clipping/floating-state restoration, strict cadence,
  pause/no-catch-up, zoom/pan/window leave, temporary refresh, stale route/saved
  snapshot/clicked input, same-agent republication, modal/cancel and owned assets.
  Custom providers cover suppression/redirection, visible/hidden replacement,
  accented reveal and scope/type/schema/budget/error rejection with discarded
  effects, once-only feedback and no fallback. No retail/personal fixtures are used.
- Installed Release through the pinned wrapper with
  `cmake --install build/release --prefix '/tmp/hacker élite M11b1b2 install'`.
  From /tmp, the built expanded-map-contract driver passes with installed ICU/base
  on both dummy/software and Cocoa/Metal. These exercise the prepared component;
  the installed app's separate asset-free --smoke-test passes on both renderers
  with dummy audio. Installed base bytes and all three NOTICE copies match source.
  Existing CI now invokes the new driver with installed content, but remote jobs
  were not run.
- Authentic v35 checkpoint/session files created by the preceding installed build
  reject through installed v36 storage with gameplay-mismatch before an absent
  mask/zero seed could invoke creation. All file bytes/mtimes stay unchanged.
  This checks checkpoint compatibility before opening; it is not save conversion.
- New C++ format and Python Ruff/format checks, affected Python/JSON syntax and
  CI YAML/embedded-Python parsing pass. Six source hashes match the initial
  inventory; source HEAD/status and all 153 captured hashes remain unchanged.
  Documentation links, original inventory/current architecture hash and staged
  diff/whitespace checks complete this checkpoint. Existing source notices remain.

Linux, Windows, Apple Silicon, minimum compilers, physical input/audio, alternate
language visual acceptance and exact native font/random/GL parity remain
unverified. Allocation failure is not fault-injected. Next is **M11b1c Desktop
expansion/return**, with prepared control replacement, retained camera/phase and
explicit selected VM suspension/lifetime. Route mutation/snapshots, dialling,
close/addlink audio and native access/task/trace/revelation overlays remain later
work. M10/M11/M12/M13/M14 acceptance and the overall migration goal remain active.

## M11b1c Desktop map expansion and return, 2026-11-04

Desktop now publishes selected expansion/return over the retained remote page,
preserves camera/stipple state and keeps both selected VMs with hidden owners
suspended. The close cue reaches the existing shared frontend playback owner only
after successful mode publication. Route edits/snapshots and connection actions
still report unavailable through selected navigation.

- Fresh read-only Ghidra project/program/options/analysis checks establish the
  pinned Linux identity and saved revision. Create/remove, FullScreenClick,
  LocalInterface::RunScreen, CloseClick, remote collapse and SgPlaySound reads
  establish local clear, remote retention and quarter-gain cue differences.
  [Evidence](docs/evidence/map-handoff.md) separates native and standalone contracts.
  No native execution or Ghidra annotation was used.
- ButtonManager::Replacement stages non-editable controls while retaining original
  order; failure restores the old registrations. Commit clears interaction without
  replacing the manager or press feedback. Reentry restores actual map priority,
  refreshes inputs/localhost geometry and clears status. First expansion's UI time
  seeds layout independently of gameplay RNG. Cached assets and VM locals remain
  Desktop-owned, with session-publication guards intact.
- Cocoa/Metal initially exposed black textured quads after queued preflight draws
  and a frame clear. Source inspection of pinned SDL 3.4.18 identifies the clear
  encoder/cache mismatch. Flushing pending preflights before Desktop clears the
  frame fixes exact RGB checks; no tolerance, SDL pin or library source changes.
  The evidence records the source path and why the public flush API is used here.
- Base **0.37.0**/runtime **org.hackerelite.lua-5.5.1.v37** add opt-in desktop-map-v1
  set_map/play_sound hosts to the existing selected navigation exports. API 1,
  Lua/numeric patches, dependency/toolchain pins and save wire formats stay fixed.
  No catalog key, sample, session field or persisted provider state is added.
  Fixture/example exact dependencies are updated. Installed resolved gameplay is
  `abf5d9feddf9ef1a0e7358b5b7d1e1939099976dad9e5a34625823eb0b9cddfd`.
- On **macOS 26.7.1 x86-64, AppleClang 21**, full dev/release/asan builds pass with
  `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`.
  Final builds include the Metal correction. Compiler/linker logs have no warnings.
- Full Dev CTest passes **117/117** with the pinned wrapper and
  `ctest --preset dev --parallel 2 --output-on-failure`, before the Metal correction.
  After the correction, focused Dev/Release/ASan each pass **16/16**, using the
  pinned wrapper and
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(map-handoff-contract|expanded-map-contract|world-map-layout-contract|world-map-viewport-contract|compact-map-contract|desktop-contract|links-contract|login-restore-contract|session-startup-contract|login-pointer-contract|tooltip-contract|message-box-contract|base-catalog-contract|behavior-selection|behavior-lifecycle|session-record-contract)$'`.
  These final runs cover the corrected Desktop frame boundary and boot/restoration,
  shared controls, selected providers and map consumers. The full suite was not
  repeated after that renderer correction.
- The authored handoff contract checks ordinary/DEFCON overlay pixels, remote Links
  retention/callback blocking, phase and accepted-boundary transfer, cached image
  reopening, camera retention, paused reveal wakes, cleared status and unchanged
  route/snapshot/RNG/files. Custom cases verify mode/cue suppression/redirection,
  remote collapse/failed-page retention, both VM lifetimes, no hidden advances,
  script/type/scope/budget errors and partial/missing/corrupt preparation rollback.
  The existing Desktop frontend driver now loads an authored close WAV through
  its real consumer and confirms commands are drained. It does not measure
  physical output or native sample/mix parity.
- Release install uses the pinned wrapper and
  `cmake --install build/release --prefix '/tmp/hacker élite M11b1c install'`.
  After reinstalling the correction, the installed shell passes dummy/software
  and Cocoa/Metal --smoke-test with dummy audio. From /tmp, the built handoff
  driver passes both renderers with installed ICU/base inputs; the full Frontend
  Desktop driver also passes Cocoa/Metal with dummy audio. These built harnesses
  are distinct from the installed application executable. All 74 source base-pack
  files and three NOTICE copies match. Existing CI invokes the handoff driver
  with installed inputs; remote jobs have not been run.
- Authentic v36 checkpoint/session files from the preceding installed build reject
  through installed v37 storage with gameplay-mismatch before absent-mask/zero-seed
  creation. Every file's bytes/mtime remain unchanged. This checks checkpoint
  compatibility before opening, not conversion of the old session envelope.
- New C++ format and Python Ruff/format checks, affected Python/JSON syntax and
  CI YAML/embedded Python parsing pass. The dated five-path record preserves the
  original inventory; Desktop/HUD match the earlier adopted source record and
  world_map.* match the initial inventory. Source HEAD/status and all 153 captured
  reference hashes remain unchanged. Documentation/source hashes and the complete
  staged diff are checked before commit; copied notices remain.

Linux, Windows, Apple Silicon, minimum compilers, physical input/audio and full
native font/random/GL parity remain unverified. Allocation failure is not
fault-injected. Next is **M11b2 route edits and snapshots**, followed by M11b3
connection/dialling. Later local-pane collapse exceptions and native access/task/
trace/revelation overlays still need their own state. M10/M11/M12/M13/M14 acceptance
and the overall migration goal remain active.

## M11b2a selected saved-route snapshot, 2026-11-04

Expanded-map Save now copies the complete ordered route, including localhost,
while connected or disconnected, and reveals selected success text. This slice
separates snapshot publication from M11b2b route edit/reset/load so its mutation
and rollback can be checked without changing map registrations or route geometry.

- Fresh read-only Linux Ghidra SaveConnectionClick/SaveCurrentConnection reads
  establish unconditional deep copy followed by "Connection saved", with no audio
  or filesystem call. The caption overload supplies 50 ms per byte. Exact binary,
  saved revision, manager identity limitation and source/native persistence
  difference are in [evidence](docs/evidence/route-snapshot.md). No native execution
  or Ghidra annotation was performed.
- Opt-in desktop-route-snapshot-v1 adds save_route() to the existing selected
  desktop.expanded-map provider. One optional status can follow the copy. C++
  validates the candidate and prepares feedback before nonthrowing publication;
  failed script/type/budget/host/preflight calls discard both. Default/custom
  providers use the same API. No route/clock/RNG mutation, new sound command or
  direct file write is added. Existing save consumers retain ownership of storage.
- Base **0.38.0**/runtime **org.hackerelite.lua-5.5.1.v38** record the host change.
  API 1, Lua/numeric patches, dependency/toolchain pins and save wire versions
  stay fixed. One native English key and authored en-xa translation are added.
  The existing savedRoute field and transient provider schema remain unchanged.
  Installed resolved gameplay is
  `b44b2c7d61816b0b9ab11f55925fa00dcfe607172919182af2da07f56b32c665`.
- On **macOS 26.7.1 x86-64, AppleClang 21**, full dev/release/asan builds pass
  using `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel 2`.
  Dev was rebuilt after the final test edits. Compiler/linker logs have no warnings.
- Full Dev CTest passes **117/117** using the pinned wrapper and
  `ctest --preset dev --parallel 2 --output-on-failure`.
  Focused Release and ASan each pass **10/10**, using the pinned wrapper and
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(expanded-map-contract|map-handoff-contract|desktop-contract|links-contract|behavior-selection|behavior-lifecycle|session-record-contract|session-startup-contract|login-restore-contract|base-catalog-contract)$'`.
- Authored map checks cover disconnected/connected/localhost-only snapshots,
  hop order, replacement and independence, exact default reveal timing while
  paused, custom Unicode/omitted feedback and suppression/redirection. Negative
  cases cover candidate integrity, feature prerequisites/grants, scope, duplicate
  effects/status, bad result, script/budget errors and caption layout/rate failures.
  Cancellation, modal and publication guards preserve state. The composed Desktop
  check verifies real Save consumption, feedback, no added cue and unchanged files.
  Existing session-record tests preserve the savedRoute round trip.
- Release installs with the pinned wrapper and
  `cmake --install build/release --prefix '/tmp/hacker élite M11b2a install'`.
  From /tmp, the installed asset-free --smoke-test exits zero on dummy/software
  and Cocoa/Metal with dummy audio. Built expanded-map and handoff drivers pass
  Cocoa/Metal with installed ICU/base inputs. These are built test executables,
  separate from the installed app. All 75 source pack files and three NOTICE
  copies match. Existing CI invokes these drivers; no remote job was executed.
- Authentic v37 checkpoint/session files created by the preceding installed build
  reject through installed v38 --open with gameplay-mismatch before absent-mask/
  zero-seed creation. All three files retain bytes and nanosecond mtimes. This
  checks the checkpoint boundary before opening, not old-session conversion.
- Changed C++ format, expanded-map Python Ruff/format and changed Python/JSON
  syntax checks pass. Other fixture/example changes are exact base dependency
  updates. The two source paths match the initial inventory, and source clean
  HEAD/status plus all 153 captured hashes remain unchanged. Documentation links,
  source inventory/architecture hash and the full staged diff are checked before
  commit; copied notices remain.

Linux, Windows, Apple Silicon, minimum compilers, physical input/audio and exact
native font/random/GL/save parity remain unverified. Allocation failure is not
fault-injected. Next is **M11b2b disconnected route edit/reset/load**, including
post-mutation addlink feedback; connection/dialling remain M11b3. M10/M11/M12/M13/
M14 acceptance and the overall migration goal remain active.

## M11b2b selected route edit/reset/load, 2026-11-04

Disconnected location clicks now toggle a single hop, Cancel resets a planned
route while keeping the map open, and Load restores the saved order. Selected
policy and feedback use checked public hosts; route/UI preparation failure
preserves the previous state and discards queued cues.

- Fresh read-only Ghidra identity/analysis/options and function reads establish
  LocationClick, membership/toggle, Load/Reset, Cancel/target and quarter-gain
  playback order. [Evidence](docs/evidence/route-edits.md) records exact binary/
  revision, the manager basename limitation, supported gateway semantics and
  unrepresented native Reset/remote state. No binary execution or annotation.
- Opt-in desktop-route-edit-v1 adds route_contains, change_route and play_sound to
  the existing selected desktop.expanded-map exports. Default Lua owns toggle,
  reset/load choice, connected rejection and addlink. Candidate integrity,
  selected present, copied layout, caption and sound capacity prepare before
  route/control publication. Present cannot call activate hosts. Retained address/
  ID controls keep identity, callbacks and interaction; temporary IDs capture
  addresses independently of captions/reindexing. Replacement::Retain preserves
  pointer/tooltip and clears removed targets, while mode switches still reset.
- Map sound commands use the standard 16-per-call/64-pending queue. Desktop joins
  navigation and map queues, at most 128, for the existing frontend consumer after
  each event/update. Valid edits publish addlink at quarter gain afterward.
  Default Load/reset add no success text or cue. Failed/retired/hidden owners
  discard undrained commands; unavailable samples skip through existing feedback.
- Base **0.39.0**/runtime **org.hackerelite.lua-5.5.1.v39** record the host change.
  API 1, Lua/numeric patches, dependency/toolchain pins and wire formats stay fixed.
  No catalog, session field or provider-state schema is added. Live revision,
  generation, agent, clock/RNG, snapshot and files remain owned by existing flows.
  Installed resolved gameplay is
  `66dadcd0d7eaf562d05c9c5536b67e8e55547a28f040b1cc7d4b283bde2b51ec`.
- On **macOS 26.7.1 x86-64, AppleClang 21**, full dev/release/asan builds pass
  using `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel N`,
  with N=4 for dev and N=2 for release/asan. Final builds include the corrected
  frontend test target. Final compiler/linker logs have no warnings.
- Full Dev CTest passes **118/118** with the pinned wrapper and
  `ctest --preset dev --parallel 4 --output-on-failure`.
  Focused Release and ASan each pass **14/14**, with the pinned wrapper and
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(route-edit-contract|expanded-map-contract|map-handoff-contract|desktop-contract|links-contract|behavior-selection|behavior-lifecycle|session-record-contract|session-startup-contract|login-restore-contract|base-catalog-contract|login-pointer-contract|tooltip-contract|message-box-contract)$'`.
- The new route driver reuses the expanded-map fixture/executable in a separate
  invocation. Checks cover native ordering, temporary removal/reindex, retained
  pointer/control identity, snapshot independence, empty/hidden-hop Load and
  connected rejection. Custom reset/load/Unicode/cues, feature/scope/operation
  rejection, wrong results, script/budget failures, queue limits, selected-present
  failure and control conflict discard attempted changes/cues. Prepared-failure pixel
  samples remain unchanged. Existing snapshot/reveal/zoom and shared input/dialog
  tests pass. The frontend driver loads an authored addlink WAV through the real
  consumer. Its overlapping four-point mask requires the frontmost registered
  link; the initial assertion was corrected without changing hit-test behavior.
- Release installs with the pinned wrapper and
  `cmake --install build/release --prefix '/tmp/hacker élite M11b2b install'`.
  From /tmp, the installed asset-free app passes --smoke-test on dummy/software
  and Cocoa/Metal with dummy audio. Built route, handoff and frontend drivers pass
  Cocoa/Metal using installed ICU/base. These harnesses are separate from the
  installed application executable. All 76 pack files and three NOTICE copies
  match. CI now invokes the installed route driver; remote jobs were not run.
- Authentic v38 checkpoint/session files from the preceding installed build reject
  through installed v39 --open with gameplay-mismatch before absent-mask/zero-seed
  creation. All three files retain bytes/nanosecond mtimes. This checks checkpoint
  compatibility before opening, not conversion of the old session envelope.
- New/touched expanded-map, Desktop and test C++ format, affected Python Ruff/
  format/syntax, JSON, CI YAML and installed-check Python parsing pass. Manager/
  parser changes retain their module style. Other fixture/example edits update
  exact base dependencies. Source HEAD/status and all 153 captured reference hashes
  remain unchanged; the two-path record matches the initial inventory. Markdown
  links, source inventory/architecture hash and staged whitespace/diff are checked
  before commit. Existing copied notices remain.

Linux, Windows, Apple Silicon, minimum compilers, physical input/listening and
exact native font/GL/random/save parity remain unverified. Allocation failure is
not fault-injected. Next is **M11b3 connection/dialling**, with native remote and
additional Reset state still explicit. M10/M11/M12/M13/M14 acceptance and the
overall migration goal remain active.

## M11b3a selected map disconnection, 2026-11-04

A connected compact/expanded map now disconnects through selected navigation,
resets the live route to localhost and shows the localized gateway notice. The
saved route remains. Expanded mode survives until acknowledgement returns to Links.

- Fresh read-only Ghidra reads establish the connected ConnectClick branch,
  Disconnect/Reset, remote replacement, generated notice and acknowledgement.
  [Evidence](docs/evidence/desktop-disconnect.md) records exact identity/revision,
  native addresses, source pause/Return ordering and unsupported world effects.
  No native execution or annotations. The dated six-path source record retains
  the initial inventory; Desktop matches its already adopted source revision.
- Opt-in desktop-disconnect-v1 adds disconnect(five catalog IDs, duration_ms) to
  selected desktop.navigation requests. Default Lua owns the IDs, 2000-ms reveal
  and acknowledgement to Links. Full candidate/header/text/layout/draw preparation
  and reversible remote/map registrations precede publication. Failures retain
  connected state and registrations, cancel navigation once and never fall back.
  Retained expanded camera/phase/VM is the existing standalone adaptation.
- Header location updates immediately without a clock tick. Reveal uses real UI
  time, including pause, and whole graphemes; Return/keypad Enter is pause-gated,
  mouse OK is not. Retired/failed reveals cancel. No extra disconnect cue, immediate
  save or session/provider field is added. Agent, generation/revision, clock/RNG
  and savedRoute remain unchanged. Native logs/security/trace/LAN/account effects,
  optional revoked-login rows and extra remote/Reset metadata remain unsupported.
- Base **0.40.0**/runtime **org.hackerelite.lua-5.5.1.v40** record the added host.
  API 1, Lua/numeric patches, dependency/toolchain pins and wire versions remain.
  Installed gameplay digest is
  `4b9b8d1f46648f67c2e7d46decff1e199b76a5b207203768a668a3ee6cc76206`.
- On **macOS 26.7.1 x86-64, AppleClang 21**, full dev/release/asan builds pass
  with `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel N`,
  N=4 for dev and N=2 for release/asan. Final incremental Release/ASan builds
  report no work; successful build logs have no compiler/linker warnings.
- Full Development checks pass **119/119** with the pinned wrapper and
  `ctest --preset dev --parallel 4 --output-on-failure`.
  Focused Release passes **16/16** with the pinned wrapper and
  `ctest --preset release --parallel 2 --output-on-failure -R '^(desktop-disconnect-contract|hud-header-contract|route-edit-contract|expanded-map-contract|map-handoff-contract|desktop-contract|links-contract|behavior-selection|behavior-lifecycle|session-record-contract|session-startup-contract|login-restore-contract|base-catalog-contract|login-pointer-contract|tooltip-contract|message-box-contract)$'`.
  ASan/UBSan passes **16/16** with the same filter and `--preset asan`.
- The new contract reuses the handoff executable and authored assets. Default
  compact/expanded, immediate paused header, reveal timing/pixels, pseudo-locale,
  early/paused acknowledgement, retained camera/control identity and untouched
  session/files pass. Custom suppression/redirect/Unicode notice, invalid feature/
  scope/arguments/results, budget/script errors, duplicate effects, registration
  conflict and selected map presentation failure check replacement and rollback.
  Failed acknowledgement retains the accepted notice/map and cancels reveal once.
- Release installs using the pinned wrapper and
  `cmake --install build/release --prefix '/tmp/hacker élite M11b3a install'`.
  From /tmp, installed asset-free app --smoke-test passes dummy/software and
  Cocoa/Metal with dummy audio. Built disconnect, handoff and Desktop drivers pass
  Cocoa/Metal against installed ICU/base; these are separate from the installed
  app executable. All 77 source pack files, four explicit installed provenance/
  license files and three NOTICE copies match. CI configures the installed
  disconnect driver; no remote job was executed.
- Authentic v39 checkpoint/session files from the preceding installed build reject
  through installed v40 --open with gameplay-mismatch before absent-mask/zero-seed
  creation. All three files retain bytes and nanosecond mtimes. This proves the
  checkpoint boundary, not conversion of an older session envelope.
- Touched C++ format, new Python Ruff/format, changed Python/JSON syntax and CI
  YAML/embedded Python parsing pass. Existing fixture/example edits are exact
  base dependency updates. Source clean HEAD/status and all 153 captured hashes
  remain unchanged. Documentation links, immutable source inventory/current
  architecture hash and staged whitespace/diff are checked; existing notices remain.

Tests seed a valid authored connected SessionState; normal Connect cannot yet
establish it. Linux, Windows, Apple Silicon, minimum compilers, physical input/
listening and exact native font/GL/random/save parity remain unverified. Allocation
failure is not fault-injected. Next is **M11b3b Connect/dialling**; split quick-link
connection if independently reviewable. M10/M11/M12/M13/M14 acceptance and the
overall migration goal remain active.

## M11b3b1 prepared selected gameplay dialler, 2026-11-04

The new DesktopDialler drives the shared keypad through selected Lua and reports
completion once while retaining its controls for the caller's destination change.
This dependency is split from live Desktop routing; the normal Connect action
still reports unavailable.

- Fresh read-only Ghidra reads and timing disassembly establish zero boundary,
  truncated >109-ms eligibility, one valid digit per update, skipped-byte/tail
  behavior, callbacks before removal and positive-speed update gating.
  [Evidence](docs/evidence/desktop-dialler.md) records binary/revision, source hashes,
  API mappings and deliberate clock/ownership differences. No native execution or
  annotations. The original widget/notice is reused without a Common/App adapter.
- New transient desktop.dialler uses desktop-dialler-v1 and checked start(string)/
  advance(integer) -> nil exports. Default Lua owns geometry request, byte/index/
  clock policy, quarter-gain digit cues and completion. C++ supplies prepared
  presentation, external pause gating and standard bounded command transport.
  Accepted updates retain controls. Shared PhoneDialler rejects foreign IDs before
  mutation and allocates captions before changing controls.
- Start failures restore registrations. Failed updates discard attempted display/
  completion/cues, freeze the accepted keypad and cancel once without fallback.
  Explicit/external cancellation and destruction remove only owned controls and
  discard undrained requests. Lost registrations fail without a late completion;
  foreign replacement controls survive. No session/RNG/storage reference or new
  string/persistent schema is added.
- Base **0.41.0**/runtime **org.hackerelite.lua-5.5.1.v41** record the added surface.
  API 1, Lua/numeric patches, dependency/toolchain pins and wire versions remain.
  Installed gameplay digest: `752287dab8a6fd5f4fbf2ae864b93be62553feebff748d13f2df215572c7f0ba`.
- New Development desktop-dialler-contract passes **1/1** with the pinned wrapper
  `uv run --no-project --with cmake==3.28.4 ctest --preset dev --output-on-failure -R '^desktop-dialler-contract$'`.
  It checks native/default geometry/pixels/timing, pause/resume, invalid tails,
  wrap, retained controls, completion-before-removal, cancellation/assets/ownership
  failures, custom/silent/immediate providers and discarded errors/queue overflows.
- On **macOS 26.7.1 x86-64, AppleClang 21.0.0**, full dev/release/asan builds pass
  with `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel N`,
  N=4 for dev and N=2 for release/asan. Final incremental builds include the
  delivery-time ownership guard found during staged review; logs have no compiler/
  linker warnings. That guard discards a pending completion if controls disappear
  before takeCompletion, with a new regression.
- Full Development CTest passed **120/120** before that review guard, using the
  pinned wrapper and `ctest --preset dev --parallel 4 --output-on-failure`.
  Final focused Development and Release each pass **14/14** after the guard, using
  the pinned wrapper and
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(desktop-dialler-contract|initial-loading-contract|gateway-connection-contract|loading-sounds-contract|gateway-sounds-contract|desktop-contract|desktop-disconnect-contract|behavior-selection|behavior-lifecycle|base-catalog-contract|session-record-contract|session-startup-contract|login-restore-contract|message-box-contract)$'`.
  Final ASan/UBSan also passes **14/14** with the same filter and `--preset asan`.
- Release installs with the pinned wrapper and
  `cmake --install build/release --prefix '/tmp/hacker élite M11b3b1 install'`.
  From /tmp, final installed asset-free app --smoke-test passes dummy/software
  and Cocoa/Metal with dummy audio. Built gameplay-dialler, initial-loading and
  gateway-connection drivers pass Cocoa/Metal using installed ICU/base, separately
  from the installed app executable. All 79 source pack files, four explicit
  installed provenance/license files and three NOTICE copies match. CI configures
  the installed gameplay-dialler driver; no remote jobs were run.
- Authentic v40 checkpoint/session files created by the preceding installed build
  reject under installed v41 --open with gameplay-mismatch before absent-mask/
  zero-seed creation. All three retain bytes and nanosecond mtimes. This checks the
  checkpoint identity boundary, not conversion of an older session envelope.
- New C++ format, Python Ruff/format, changed Python/JSON and CI YAML/embedded Python
  checks pass. Existing fixture/example edits are exact base pin updates. Source
  clean HEAD/status and all 153 captured hashes are checked unchanged. Documentation
  links, immutable source inventory/current architecture hash and complete staged
  whitespace/diff are checked before commit. Existing notices remain.

The component does not yet receive normal Desktop intents, route sessions or
execute commands through frontend audio. **Next: M11b3b2 live connection/dialling**,
including supported public-page composition, singleton replacement, live-route
recheck, page lifetime, pause, errors and shared playback. Split public-page
composition/quick-link work when independently reviewable. Native world side
effects, physical input/listening, exact native font/GL/fractional-clock/overflow
parity, Linux/Windows, Apple Silicon and minimum compilers remain unverified.
Allocation failure is not fault-injected. M10/M11/M12/M13/M14 acceptance and the
overall migration goal remain active.

## M11b3b2 live map connection and shared public pages, 2026-11-05

Normal map Connect now opens the selected gameplay keypad, collapses the expanded
map silently and retains the old remote while dialling. Completion rechecks the
live route and opens gateway Links or public About. Unknown destinations report
unavailable before mutation and again at completion. Route edits during dialling
remain observable; a reset can therefore complete back at localhost.

- Fresh read-only Ghidra checks establish map dial/callback order, live-target
  selection, public page mapping, positive-speed dial/Return gating and independent
  UI animation. [Evidence](docs/evidence/desktop-connection.md) records exact binary/
  revision, qualified anchors, source hashes and the separate authored destination/
  registration boundaries. No native execution or annotations were performed.
- Selected desktop.navigation owns dial/root-page choice and unavailable feedback.
  The new desktop-connection-v1 hosts validate capabilities, completion scope and
  prepared publication. Existing selected public providers require transient state
  and desktop-public-server-v1 for embedding. PublicServerControls gives them scoped
  controls/dialogs on Desktop's shared services; onboarding retains its own services
  and Return. Accepted menu CPU images cache for the Desktop lifetime.
- Successful preparation publishes destination/header/caption together. Navigation/
  preparation errors retain the previous model/page, cancel uncertain navigation
  and require a new Desktop. Valid replacement retires the old keypad; a custom
  completion redial survives its predecessor. Public page replacement keeps pending work; teardown
  and successful logoff cancel it. Failed logoff retains the same keypad. Page-owned
  dialogs retire with their page; unrelated Desktop dialogs survive handoff.
- Frontend drains bounded navigation/map/dialler commands through existing playback.
  The authored digit WAV reaches SDL dummy postmix at quarter sample gain and saved
  effects gain. This is PCM delivery evidence, not a physical listening result.
  Pause gates digit progression/completion and Return; public text/menu animations
  continue on UI time. No clock/RNG/revision/generation change or implicit save is
  introduced by the UI; route snapshots and the existing wire schema remain.
- Base **0.42.0**/runtime **org.hackerelite.lua-5.5.1.v42** record new hosts and
  embedded bindings. API 1, Lua/numeric patches, toolchain/dependency pins and save
  wire formats remain fixed. Installed gameplay digest: `b038e8b4bf9c65aab1b6acf0cf55359fb435e314df4a42f199a26ba3fad1d299`.
- On **macOS 26.7.1 x86-64, AppleClang 21.0.0**, full dev/release/asan builds pass
  with `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel N`,
  N=4 for the initial dev build and N=2 otherwise. Final incremental builds include
  only comment/whitespace review after the code checks. Logs have no compiler/linker
  warnings.
- Full Development CTest ran with the pinned wrapper and
  `ctest --preset dev --parallel 4 --output-on-failure`: **119/121** passed;
  message-probe and wrap-probe timed out while builds ran concurrently. Both pass
  unchanged **2/2** after builds, using the pinned wrapper and
  `ctest --preset dev --parallel 1 --output-on-failure -R '^(message-probe|wrap-probe)$'`.
  Final focused Development and Release each pass **18/18** using the pinned wrapper
  and `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(desktop-connection-contract|desktop-contract|desktop-dialler-contract|desktop-disconnect-contract|public-server-about-contract|public-server-menu-contract|public-server-membership-contract|map-handoff-contract|expanded-map-contract|route-edit-contract|behavior-selection|behavior-lifecycle|base-catalog-contract|session-record-contract|session-startup-contract|login-restore-contract|tooltip-contract|message-box-contract)$'`.
  Final ASan/UBSan also passes **18/18** with the same filter and `--preset asan`;
  the captured test log contains no sanitizer diagnostics.
- Default connection tests use ordinary map clicks and authored assets. They cover
  native cadence/cues, public/gateway completion, live reset/unsupported routes,
  replacement, pause, immediate HUD/map pixels, scoped dialogs and teardown.
  Separate custom root/suppression/redial and provider/feature/scope/result/budget
  cases check the extension contract without default fallback. Existing standalone
  public pages and failed-save/logoff retry remain covered.
- Release installs with the pinned wrapper and
  `cmake --install build/release --prefix '/tmp/hacker élite M11b3b2 install'`.
  From /tmp, installed asset-free app --smoke-test passes dummy/software and
  Cocoa/Metal with dummy audio. Built connection and Desktop drivers pass
  Cocoa/Metal using installed ICU/base, separately from the installed executable.
  All 80 source pack files, four explicit installed provenance/license files and
  three NOTICE copies match. CI configures the installed connection driver;
  no remote jobs were executed.
- Authentic v41 checkpoint/session files from the preceding installed build reject
  through installed v42 --open with gameplay-mismatch before absent-mask/zero-seed
  creation. All three files retain bytes and nanosecond mtimes. This establishes
  the checkpoint identity boundary, not conversion of an older session envelope.
- Changed Python/JSON syntax, CI YAML/embedded Python, new C++ format and semantic
  Python Ruff/format checks pass. Other fixture/example edits are exact base pin
  changes. Source clean HEAD/status and all 153 captured hashes remain unchanged;
  the native disk hash matches. Documentation links, immutable source inventory,
  current architecture hash and complete staged whitespace/diff are checked before
  commit. Existing license notices remain.

**Next: M11b3c quick-link connection**, retaining the released row's address through
reset/dial/completion, with unsupported destinations rejected before mutation.
Account/bank routing and native log/timestamp/trace/security/LAN/plot/remote metadata
remain unsupported. Linux/Windows, Apple Silicon, minimum compilers, physical
input/listening and exact native font/GL/fractional-clock/RNG/save parity remain
unverified. Allocation/GPU failure after publication is not fault-injected.
M10/M11/M12/M13/M14 acceptance and the overall migration goal remain active.

## M11b3c selected quick-link connection, 2026-11-05

Released saved-link rows now dial their retained address through selected navigation.
Supported requests reset to disconnected localhost after preparation, retain the old
remote during dialling, then reset again and connect to the original address.
Editing the live route or deleting the saved row does not change that target.

- Fresh read-only Ghidra checks establish expanded-map blocking, released row lookup,
  owned-number copying, disconnect/reset before dial, reset/add/connect on callback
  and singleton/game-before-dialler order. [Evidence](docs/evidence/quick-link.md)
  records binary/revision, source hashes and authored capability/transaction choices.
  No native execution, annotations or retail resource checks were performed.
- desktop-quick-link-v1 requires desktop-connection-v1. Four scoped hosts expose the
  released/completing address, supported capability, staged dial and staged completion.
  Default Lua owns dial/root/feedback decisions. Existing start/request shapes and
  destination-unavailable text stay fixed; custom suppression/errors/redial use the
  same selected provider without fallback. Map and quick completion scopes are disjoint.
- C++ validates row identity, prepares reset/header/caption/keypad before mutation,
  and retains the target as transient widget identity. Unsupported rows preserve
  prior state/page/keypad. Preparation errors retain prior state/page and cancel
  uncertain navigation. Later completion errors keep the already accepted start
  reset. Replacement sets its own map/quick mode; page, dialog, pause, logoff,
  teardown and frontend audio ownership reuse the preceding contracts.
- Base **0.43.0**/runtime **org.hackerelite.lua-5.5.1.v43** record the new hosts.
  API 1, Lua/numeric patches, toolchain/dependency pins, catalogs and save wire
  formats remain unchanged. There is no new persisted field/schema or immediate
  write. Installed gameplay digest: `ac5956bd72766e67be73eb1ad96517f17777926c5fb9eb25132031701d667c2b`.
- On **macOS 26.7.1 x86-64, AppleClang 21.0.0**, full dev/release/asan builds pass
  with `uv run --no-project --with cmake==3.28.4 cmake --build --preset PRESET --parallel N`,
  N=4 for dev and N=2 otherwise. Build logs contain no compiler/linker warnings.
  Initial focused Development checks passed **5/5** before the added map/quick
  replacement and frontend regressions. Final Development and Release pass **14/14**
  using the pinned wrapper and
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(desktop-quick-link-contract|desktop-connection-contract|desktop-contract|desktop-dialler-contract|desktop-disconnect-contract|links-contract|map-handoff-contract|expanded-map-contract|route-edit-contract|behavior-selection|behavior-lifecycle|session-record-contract|session-startup-contract|login-restore-contract)$'`.
  Final ASan/UBSan passes **5/5** with inherited UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1
  and ASAN_OPTIONS=halt_on_error=1, using the pinned wrapper and
  `ctest --preset asan --parallel 2 --output-on-failure -R '^(desktop-quick-link-contract|desktop-connection-contract|desktop-contract|links-contract|behavior-lifecycle)$'`.
  Captured output contains no sanitizer diagnostics. This is focused verification;
  the full CTest suite was not rerun for this slice.
- Default authored checks cover connected/disconnected release, press/release target,
  expanded-map blocking, unsupported initial/pending requests, live route edits,
  deletion, localhost, pause and quick/map replacement. Custom cases cover suppression,
  results/budgets/feature/scope/argument failures, keypad constructor/control conflict,
  discarded completion and redial. Existing frontend now consumes a real quick-link
  request and drains its commands before checked logoff.
- Release installs using the pinned wrapper and
  `cmake --install build/release --prefix '/tmp/hacker élite M11b3c install'`.
  From /tmp, installed asset-free app --smoke-test passes dummy/software and
  Cocoa/Metal with dummy audio. Built quick-link, map and Desktop driver modes pass
  Cocoa/Metal using installed ICU/base, separately from the installed executable.
  All 81 source pack files, four explicit installed provenance/license files and
  three NOTICE copies match. CI configures the installed quick-link driver;
  no remote jobs were executed.
- The v42 fixture uses authored checkpoints carrying the preceding installed
  selection and a session written by its storage probe. Installed v43 --open rejects
  it with gameplay-mismatch before absent-mask/zero-seed creation. All three files
  retain bytes and nanosecond mtimes. This proves checkpoint identity rejection,
  not conversion of an older session envelope.
- Changed Python/JSON, CI YAML/embedded Python, new Python Ruff/format and touched
  C++ format checks pass. Existing Python fixture/example edits are exact base pin
  updates. Original binary hash matches; source clean HEAD/status and all 153
  captured hashes are checked unchanged. Documentation links, immutable source
  inventory/current architecture hash and complete staged whitespace/diff are
  checked before commit. Existing notices remain.

**Next: M11b3d account connection**, recovering the bank menu/account overview and
current-account authentication path as reviewable slices. Generic bank quick links
remain unavailable pending their entry rules. Native logging/timestamp/trace/security/
LAN/plot effects and remote metadata/restrictions remain outside the model. Linux/
Windows, Apple Silicon, minimum compilers, physical input/listening and exact native
font/GL/fractional-clock/RNG/save parity remain unverified. Allocation/GPU failure
after publication is not fault-injected. M10/M11/M12/M13/M14 and the migration goal
remain active.

## Recording subsequent slices

Update the stage table and add a short entry with the slice's observable result,
source/native evidence, exact checks, limits and next action. Commit that update
with the slice. Mark a stage complete only when its acceptance conditions in
[PLAN.md](PLAN.md) are covered. Put durable native findings and decisions in the
architecture/evidence documents, so this file can be deleted after migration.

## M11b3d1 financial local pane, 2026-11-05

The FINANCIAL toolbar now opens an independent local pane for the supported
current account. This M12 prerequisite is brought forward because its row is the
native trigger for the next M11 account dial. Account activation deliberately
reports unavailable until that callback and bank pages migrate.

- Fresh read-only Linux Ghidra reads verify Create/Update, local geometry/close
  and split drawing. Disassembly resolves x87 truncation and signed 32-bit delta
  subtraction. [Evidence](docs/evidence/finance.md) records exact program/hash/
  revision, source differences and the deferred callback. The source reference
  uses a wider delta; default Lua follows native wrap, including both int32 edges.
- `FinancePane` borrows Desktop's session/content/fonts/shared controls and dialogs.
  Desktop owns its view/selection, services input/overlays once and polls local
  before remote at positive speed. Remote changes and pending dialling preserve
  local lifetime; map expansion closes it after successful preparation. Opening
  finance keeps expanded mode. Retiring a pane removes only its controls/dialog.
- The selected transient desktop.finance rule owns first/strict >5 integral-second
  polling, previous-balance/-1 sentinel, one-poll delta and action intents. C++
  supplies a captured read-only account and typed formatting/publication. Thirteen
  contextualized keys in English/en-xa keep protocol account/bank values separate
  from display text. Localized loading stays a whole message.
- desktop-finance-v1 requires behaviors/messageformat; desktop-local-v1 requires
  desktop-navigation. The latter adds set_local(finance/none), with existing
  play_sound allowed after a staged local change. Typed nil and complete UI
  preparation precede selection/cue publication. Failure cancels without fallback,
  retains the accepted view and discards attempted effects. Cancellation is checked
  before initial publication and prevents late poll/action delivery.
- Base **0.44.0**/runtime **org.hackerelite.lua-5.5.1.v44** capture these bindings.
  API 1, Lua/numeric patches, dependencies, session fields and save formats stay
  fixed. [Pack contract](docs/CONTENT_PACKS.md#implemented-m11b3d1-financial-local-pane),
  [provenance](packs/org.hackerelite.base/provenance/finance.json), source record,
  README and architecture map policy, text, mechanism and compatibility.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest below use
`uv run --no-project --with cmake==3.28.4`:

- Full dev/release/asan builds pass with
  `cmake --build --preset PRESET --parallel 2`. Final rebuilds include the
  cancellation guard and Frontend fixture timing correction.
- Debug/Release check the same 17 selected contracts with
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(finance-contract|desktop-contract|map-handoff-contract|desktop-connection-contract|desktop-quick-link-contract|desktop-dialler-contract|desktop-disconnect-contract|hud-toolbar-contract|links-contract|expanded-map-contract|route-edit-contract|behavior-selection|behavior-lifecycle|base-catalog-contract|session-record-contract|session-startup-contract|login-restore-contract)$'`.
  Release passes 17/17. Debug passes the other 15 and the final finance/Desktop
  rerun passes 2/2 after correcting the test clock for measured HUD publication
  delay. Its initial fixed timestamp hit overlapping animated icons; the test
  now checks pane presence before reading its caption. No routing change was made.
- Fatal sanitizer checks use `ASAN_OPTIONS=halt_on_error=1` and
  `UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1` with
  `ctest --preset asan --parallel 2 --output-on-failure -R '^(finance-contract|desktop-contract|map-handoff-contract|desktop-connection-contract|behavior-lifecycle)$'`.
  Finance, map-handoff and behavior-lifecycle pass. Frontend/connection wrappers
  time out under heavy host load. Their serial rerun with the same environment
  and `--parallel 1 -R '^(desktop-contract|desktop-connection-contract)$'` passes
  2/2, completing all five selected contracts across runs. Frontend takes 215 s
  serially; its enlarged fixture now uses a bounded 280 s wrapper/300 s CTest/CI
  budget, matching other Desktop integration checks. Connection's existing
  budget is retained. No sanitizer finding is reported in the completed checks.
- Release installation passes with
  `cmake --install build/release --prefix '/tmp/hacker élite M11b3d1 install'`.
  Outside the checkout, the installed asset-free app passes --smoke-test with
  SDL dummy/software and Cocoa/Metal, both with dummy audio. Built Release finance,
  Desktop, map-connection and quick-link drivers pass with installed ICU/base
  content on Cocoa/Metal. These are driver runs, not an automated financial flow
  through the installed app executable. All 83 source pack files match installation;
  four explicitly installed files and three NOTICE copies also match. CI adds the
  installed-content finance driver; no hosted CI or other-platform run is claimed.
- A v43 checkpoint fixture and actual session written by the previously installed
  v43 storage probe are rejected by installed v44 --open with exactly
  `Session storage: record (gameplay-mismatch)`. All three profile files retain
  their bytes and nanosecond mtimes. The absent mask stays unused. This checks
  standalone compatibility rejection, not native/legacy save conversion.
- Python AST/JSON parsing, CI YAML/embedded Python parsing, Ruff and focused
  clang-format checks pass. Manifest/catalog review confirms one new behavior,
  two new grants and 13 new keys per locale; prior declarations/messages remain.
  Other example/fixture edits are exact base-version pins, except the documented
  Frontend wrapper deadline. Markdown links/anchors, source-inventory integrity,
  architecture hash and staged whitespace checks pass.
- Source HEAD/status and all 153 captured hashes match the before/after snapshots.
  The native disk SHA matches the verified Ghidra import. No source checkout,
  retail input, native program annotation or personal profile is changed.

**Next: M11b3d2 bank entry/menu and account dial**, starting from the financial
row and the recovered account callback. Split the account overview into M11b3d3
if independently reviewable. The remaining inspection panes stay in M12.

This slice does not establish native interactive, visual, font/GL raster, audible,
physical-device or cross-platform parity. Multiple accounts, bank connection/pages,
transactions, interest, full simulation and allocation/GPU fault injection remain
unsupported or unverified. M10/M11/M12/M13/M14 and the migration goal remain active.

## M11b3d2 account dial and bank menu, 2026-11-05

Clicking the current FINANCIAL row now resets/dials its bank and opens the
five-choice Manage Existing Account menu. Account overview is the next slice;
all five menu destinations currently report an explicit unavailable boundary.

- Fresh Linux Ghidra reads prove current-row trigger, retained bank/account info,
  reset before/after dial, authentication callback and page 3. WorldGenerator and
  MenuScreenInterface establish company heading, captions/tooltips, destinations,
  five movements and release routing. Record construction confirms security 3 and
  that remote Name identifies the account number, separately from its human owner.
  [Evidence](docs/evidence/bank-menu.md) records exact identity/revision and the
  source/native/standalone boundaries; no native execution or annotations occurred.
- Desktop uses explicit Map/Link/Account modes and retains agent/bank/number.
  Default navigation Lua chooses dial/menu/unavailable feedback; C++ validates
  captured identity and prepares state/headers/controls before publication. Route
  edits cannot retarget account completion. Changing account number or agent
  rejects authentication. Other completion modes cannot consume that callback.
- A transient current-account grant represents the source's supported model,
  without importing RecordBank/security simulation or exposing credential setters.
  Accepted dial/reset/disconnection and remote replacement revoke it. Persisted
  connected state alone cannot recreate it. No save field/schema or wire changes.
- BankMenu/View reuses scoped controls/dialogs, remote text and the shared three
  menu images. Lua owns IDs/order/durations/intents. Start must prepare five unique
  rows; failures retain the accepted remote/state and discard attempts. Runtime
  errors cancel without fallback. Bank-origin messages retire with their page,
  including a pending completion beneath a dialog; Desktop errors remain separate.
- Local finance stays independent, including close during pending dial. Account
  dial preserves an expanded map and updates its reset feedback; accepted bank
  publication collapses it. All gateway/Links/disconnection replacement paths
  retire bank controls and grants. A frame check catches missing bank painting
  after the normal Desktop clear. Default English and en-xa are checked separately
  from custom catalogs, suppression, feature/mode errors and publication rollback.
- Base **0.45.0**/runtime **org.hackerelite.lua-5.5.1.v45** add desktop-account-v1
  and desktop-bank-menu-v1. Four account hosts and the staged bank-menu API use
  ContentSet's public activation path. Fourteen contextualized catalog keys keep
  company text, actions and protocol identities separate. API 1, Lua/numeric
  patches and dependencies stay fixed. [Pack contract](docs/CONTENT_PACKS.md#implemented-m11b3d2-account-dial-and-bank-menu),
  [provenance](packs/org.hackerelite.base/provenance/bank-menu.json), architecture
  and README describe the implemented boundary and current authoring pins.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest commands use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug build passes with `cmake --build --preset dev --parallel 3`.
  Release builds the app and bank/finance/Desktop/connection/map-handoff,
  behavior-lifecycle and session-record contract targets plus their pack/session/
  storage probes with --parallel 2. Sanitizers build bank-contract,
  finance-contract and desktop-contract with --parallel 2. All 18 installed
  executable targets are also rebuilt in Release before final installation.
- Debug passes **12/12** with
  `ctest --preset dev --parallel 2 --output-on-failure -R '^(bank-contract|finance-contract|desktop-contract|desktop-connection-contract|desktop-quick-link-contract|map-handoff-contract|desktop-disconnect-contract|behavior-selection|behavior-lifecycle|session-record-contract|session-startup-contract|login-restore-contract)$'`.
- Release passes **10/10** with
  `ctest --preset release --parallel 1 --output-on-failure -R '^(bank-contract|finance-contract|desktop-contract|desktop-connection-contract|desktop-quick-link-contract|map-handoff-contract|desktop-disconnect-contract|behavior-selection|behavior-lifecycle|session-record-contract)$'`.
- `cmake --install build/release --prefix '/tmp/hacker élite M11b3d2 install'`
  passes. All 18 installed executables match their current Release hashes.
  Outside the checkout the installed asset-free app passes --smoke-test on
  dummy/software and Cocoa/Metal with dummy audio. Built Release bank and Desktop
  drivers pass using installed ICU/base content on Cocoa/Metal; this is not an
  automated bank flow through the installed app binary. All 85 source pack files,
  four explicitly installed files and three NOTICE copies match. CI configures
  the installed-content bank driver; hosted CI and other platforms are not run.
- A checkpoint fixture and actual session written by the prior installed v44
  storage probe reject under installed v45 --open with exactly
  `Session storage: record (gameplay-mismatch)`. All three profile bytes and
  nanosecond mtimes are unchanged. The absent mask remains unused. This is a
  standalone compatibility check, not native/legacy save conversion.
- Fatal AddressSanitizer/UBSan checks pass **3/3**, serially:
  `ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ctest --preset asan --parallel 1 --output-on-failure -R '^(bank-contract|finance-contract|desktop-contract)$'`.
  No sanitizer finding is reported. The inherited bounded deadlines are retained.
- Python/JSON parsing, Ruff, focused clang-format, CI YAML/embedded Python and
  Markdown target/anchor checks pass. Manifest/catalog review confirms one added
  behavior, two grants and fourteen new keys per locale. Prior text/argument
  contracts remain; an obsolete finance-tooltip context note is removed. That
  metadata correction leaves the resolved gameplay identity unchanged, and all
  installed pack bytes are rechecked afterward. Other example/fixture edits are
  exact base-version pins. Source inventory and architecture hash stay coherent.
- Original source HEAD/status and all 153 captured reference hashes match the
  before/after snapshots. Native disk SHA matches the imported program. Complete
  staged diff and whitespace checks pass before the automatic local commit.

**Next: M11b3d3 account overview**, recovering owner/number/balance/loan/APR,
first/strict polling and OK/Escape return through selected bank navigation. The
native remote Name is an account identifier; display owner is a separate field.

This does not establish native interactive, visual/font/GL, audible/physical-device,
numeric/RNG/save or other-platform parity. Bank overview, statement, transfers,
loan/interest operations, main bank menu, arbitrary accounts/login, native world
security/logging/trace/plot effects and allocation/GPU failure injection remain
unsupported or unverified. M10/M11/M12/M13/M14 and the full migration goal remain
active; this checkpoint does not complete those milestones.

## M11b3d3 account overview, 2026-11-05

View Account now opens the read-only current account page. OK or Escape returns
to Manage Existing Account while preserving local finance and the accepted grant.

- Fresh read-only Ghidra Create/Update/CloseClick/EscapeKeyPressed and SetOwner
  reads establish human owner versus numeric identity, field/tooltip geometry,
  first/strict polls and inclusive APR thresholds. Update disassembly confirms
  3000/7000/10000 at 20/40/70%, otherwise 100%. The source's immediate-first-poll
  and UI-uptime adaptation remain distinct from native epoch seconds. [Evidence](docs/evidence/bank-account.md)
  records exact program/hash/revision and unsupported record/world branches.
- Selected desktop.navigation show_bank(account/menu) requires the existing
  one-account grant. It prepares text, controls and first drawing before remote
  publication. Failure preserves the accepted page, route and local pane. Dial,
  disconnection and other remote replacement revoke access; connected saved state
  alone cannot authorize a page. Page-owned messages and weak callbacks retire
  with their owner. Desktop services shared input/overlays once and retains its
  existing Metal pre-clear flush.
- The transient desktop.bank-account provider owns presentation IDs, immediate
  first/strict later polling, APR and menu-return intent. C++ owns read-only
  snapshots, typed formatting, source bounds, drawing and validated publication.
  Initial-poll errors reject preparation; runtime errors retain accepted text,
  cancel once and discard attempts without fallback. Pause gates later polls and
  input. There is no transaction, interest, storage or credential API.
- Base **0.46.0**/runtime **org.hackerelite.lua-5.5.1.v46** add two grants, one
  behavior and 18 contextualized keys per locale. English preserves native field
  wording/formatting; en-xa uses supported accented glyphs and abbreviates narrow
  fields. Its initial check caught missing glyphs/overflow before those authored
  strings were corrected. API 1, Lua/numeric patches, dependencies, persisted
  fields/schemas and wire formats stay fixed. [Pack contract](docs/CONTENT_PACKS.md#implemented-m11b3d3-account-overview)
  and [provenance](packs/org.hackerelite.base/provenance/bank-account.json) describe
  default and custom ownership independently of native evidence.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug and Release builds pass with
  `cmake --build --preset PRESET --parallel 2` for dev and --parallel 3 for release.
  Final targeted rebuilds include the grant-rejection and modal-Escape checks.
  Sanitizers build bank-account-contract, bank-contract and desktop-contract with
  --parallel 2. The final grant check is rebuilt separately with --parallel 1.
- Release passes **12/12** with
  `ctest --preset release --parallel 1 --output-on-failure -R '^(bank-account-contract|bank-contract|finance-contract|desktop-contract|desktop-connection-contract|desktop-quick-link-contract|map-handoff-contract|desktop-disconnect-contract|behavior-selection|behavior-lifecycle|session-record-contract|base-catalog-contract)$'`.
  The connected-bank-route fixture also rejects page access without a grant.
  After the snapshot-pointer correction, the complete Release graph rebuilds and
  the affected bank-account/bank/Desktop checks pass **3/3**, using the same preset
  and --parallel 1, before reinstallation.
- Debug passes **12/12** with the same contract expression, --preset dev and
  --parallel 2. After the review correction, the complete Debug graph rebuilds and
  `ctest --preset dev --parallel 2 --output-on-failure -R '^(bank-account-contract|bank-contract|desktop-contract)$'`
  passes **3/3** on the final code. The validated session pointer is retained for
  each call; cancellation cannot turn a second lookup into a null dereference.
- Fatal AddressSanitizer/UBSan checks initially pass all three account/bank/
  Desktop contracts. After the snapshot correction, the affected account/bank
  drivers rebuild and pass **2/2** on final code with
  `ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ctest --preset asan --parallel 1 --output-on-failure -R '^(bank-account-contract|bank-contract)$'`.
  No sanitizer finding is reported. Existing bounded deadlines are unchanged.
- `cmake --install build/release --prefix '/tmp/hacker élite M11b3d3 install'`
  passes. All 18 installed executables match current Release outputs. Outside the
  checkout, the installed asset-free app passes --smoke-test on dummy/software and
  Cocoa/Metal with dummy audio. Built Release account, bank and Desktop drivers
  pass with installed ICU/base on Cocoa/Metal. These are driver checks, not an
  automated bank flow through the installed app executable. All 87 source pack
  files, four explicit additional files and three NOTICE copies match. The final
  connected-route grant case is included. These checks use the final reviewed
  code after reinstallation.
- An actual session created by the installed prior v45 storage probe rejects under
  installed v46 --open with exactly Session storage: record (gameplay-mismatch).
  All three profile bytes and nanosecond mtimes remain unchanged; the absent mask
  remains unused. Editing only the new account subtitle catalog preserves resolved
  gameplay digest ad8993e04d01aa0ab88b4af4270d567ccb4ceb817b533c489a294ac26b2786cf.
  This is standalone compatibility, not original/legacy save conversion.
- Python AST/JSON, Ruff, focused clang-format, CI YAML/embedded installed-driver
  Python, catalog/manifest scope and Markdown checks pass. Prior declarations and
  catalog entries are unchanged; other example/fixture edits are exact base pins.
  Original source HEAD/status and all 153 captured hashes remain unchanged;
  native disk SHA matches the imported program. Complete staged diff and
  whitespace checks pass before the automatic local commit.

**Next: M11b4 Links filtering and scrolling**, recovering the source gateway list's
filter/apply/scroll contract at its row threshold before extending selected rules.
Split the scrollbar mechanism and live consumer when independently reviewable.

This does not prove native interactive, visual/font/OpenGL, audible/physical-device,
clock-adjustment/epoch-overflow, numeric/RNG/save or other-platform parity. Hosted
CI is configured but not run here. Other bank pages, transactions/interest,
arbitrary accounts/login, native world/security effects and allocation/GPU failure
injection remain unsupported or unverified. M10/M11/M12/M13/M14 and the full
migration goal remain active.

## M11b4a shared scrollbar, 2026-11-05

The prepared ScrollBar/ScrollBarView supplies real arrow, track paging and drag
controls for long Links. Live Links integration remains M11b4b; its threshold
rejection is unchanged.

- Fresh read-only ScrollBox, Links threshold and native mouse-dispatch reads prove
  geometry, single-row arrows, page releases, centered dragging and ungrab before
  release-position dispatch. Disassembly confirms x87 intermediates and truncation
  despite decompiled float temporaries. [Evidence](docs/evidence/scroll-bar.md)
  records exact program/hash/revision and source/native differences.
- The C++ mechanism shares ButtonManager and preloaded arrow images. Weak callbacks,
  retained dispatch handles and scoped identity-based retirement permit callback/
  press-time deletion without removing foreign or replacement controls. Failed
  preparation preserves shared interaction. It owns no game state or Lua VM.
- SDL observation converts an event copy before shared dispatch. Drag continues
  outside the track; left release/focus loss ends it. Foreign/right releases do
  not. Bounded source setters, empty/short-list thumbs, zero-height drawing and
  overflow-safe input handling are explicit adapters. Callback errors propagate
  after index publication. No repeat, wheel or global capture policy is added.
- View drawing copies textures, uses existing gradient services and restores clip,
  blend and draw color. The caller supplies selected tooltip strings. Filtering,
  catalog IDs and row publication belong to the next consumer. Base **0.46.0**,
  runtime **org.hackerelite.lua-5.5.1.v46**, API 1, scripts/catalogs, dependencies,
  persisted fields/schemas and wire formats remain unchanged.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0, 64-bit long-double mantissa;
CMake/CTest use `uv run --no-project --with cmake==3.28.4`:

- Full Debug/Release builds pass with `cmake --build --preset PRESET --parallel 3`.
  Sanitizers build scroll-bar-contract with --parallel 2. The per-file contraction
  flag is verified in compile_commands.json; MSVC's configured equivalent is
  /fp:strict. No other-platform compilation is claimed.
- Debug and Release pass **5/5** with
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(scroll-bar-contract|links-contract|login-pointer-contract|theme-contract|hud-cpu-contract)$'`.
  After adding the two down-arrow pixel assertions, each rebuilt scrollbar target
  passes its focused 1/1 check. No existing production/test contract changes.
- Fatal ASan/UBSan scroll-bar-contract passes **1/1** on final code using
  `ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ctest --preset asan --output-on-failure -R '^scroll-bar-contract$'`.
  The same final sanitizer driver passes directly on Cocoa/Metal with those fatal
  settings. Checks cover all six arrow images, thumb/panel/border pixels, scaled
  input, clamping/invalid input, state restoration, callback errors and retirement.
- Release installation passes with
  `cmake --install build/release --prefix '/tmp/hacker élite M11b4a install'`.
  Outside the checkout the installed asset-free app passes --smoke-test on
  dummy/software and Cocoa/Metal with dummy audio; the built Release scrollbar
  driver passes both backends. The widget is not a live app/Links consumer yet.
  All 18 installed executable hashes, 87 pack files, four explicit additional
  files and three NOTICE copies match. CI adds the standalone driver; hosted jobs
  and other platforms are configured but not run here.
- Complete resolved selection matches the prior install, including gameplay
  digest ad8993e04d01aa0ab88b4af4270d567ccb4ceb817b533c489a294ac26b2786cf.
  An actual record written by the prior v46 storage probe restores identically
  through the new installed probe. All three profile bytes/nanosecond mtimes
  remain unchanged, and no mask is needed for restore. These are authored records,
  not original/legacy save conversion or personal-profile checks.
- Focused clang-format, CI YAML/embedded Python, JSON, Markdown targets/anchors,
  source inventory/architecture hash and complete staged whitespace/diff checks
  pass. Original source HEAD/status and all 153 captured reference hashes remain
  unchanged; native disk SHA matches the imported program.

**Next: M11b4b live Links filtering and scrolling**, with selected filter policy,
editable text, persistent-in-view scroll/row-offset semantics and actual widget
publication. Follow fresh Ghidra evidence for filter/deletion callback ordering.

Native interactive/GL pixel parity, boundary rounding on other toolchains,
keyboard/wheel/repeat policies, allocation/GPU failure injection and other-platform
runtime remain unverified or outside this slice. Live long lists are still pending;
this component does not complete M11/M12 or the full migration goal.

## M11b4b1 editable control replacement, 2026-11-05

Prepared remote-page replacement now supports editable controls. This prerequisite
was split from live Links because the existing transaction rejected its new field.

- ButtonManager::Replacement snapshots registration and Tab order before detaching
  outgoing controls and their editable roles. Failed preparation restores both;
  committed candidates keep their own roles. Stale teardown preserves reused IDs.
  Default/Retain interaction and shared press feedback keep their existing meaning.
- Existing input drivers check rollback, resumed editing, ordered Tab traversal,
  successful editor publication, Unicode input, one submit dispatch and SDL input
  retirement. The transaction owns registrations only; the old editor survives
  preparation and retires before the replacement acquires focus. attach requires
  explicit editable-role registration for reattached fields.
- Fresh read-only Linux recovery establishes full-name literal matching, ASCII
  lowercase, apply triggers, separate row offset/thumb index and the two-filter
  deletion refresh. [Evidence](docs/evidence/links-filter.md) records exact binary/
  revision, native strings/geometry, error paths and source event-order differences.
  [Eight reference paths](docs/source-revisions/2026-11-05-links-filter.json) retain
  provenance. No additional source implementation was copied.
- Live Links still rejects threshold-sized lists. Lua/catalogs, VM surface,
  dependencies, persisted fields and wire formats stay fixed at base **0.46.0**,
  runtime **org.hackerelite.lua-5.5.1.v46**, API 1. The next consumer must extend
  selected desktop.links and document its actual pack API when implemented.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug/Release builds pass with `cmake --build --preset PRESET --parallel 3`.
  Final input drivers rebuild with --parallel 2; sanitizers build the two targets
  with --parallel 2. No other-platform compilation is claimed.
- Debug/Release each pass **9/9** with
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(login-input-contract|configured-input-contract|login-pointer-contract|scroll-bar-contract|map-handoff-contract|desktop-contract|links-contract|registration-contract|window-lifecycle)$'`.
  Fatal ASan/UBSan passes **2/2** using
  `ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ctest --preset asan --output-on-failure -R '^(login-input-contract|configured-input-contract)$'`.
- Release installation passes with
  `cmake --install build/release --prefix '/tmp/hacker élite M11b4b1 install'`.
  Outside the checkout, the installed asset-free app passes --smoke-test on
  dummy/software and Cocoa/Metal with dummy audio. Both final built Release input
  drivers pass on Cocoa/Metal using installed ICU/base and authored resources via
  tests/login_pointer.py. These are driver checks, not live Links interaction.
- All 18 installed executables match the Release build. All 87 pack files, four
  additional files and three NOTICE copies match. Complete resolved selection
  equals the prior install, including gameplay digest
  ad8993e04d01aa0ab88b4af4270d567ccb4ceb817b533c489a294ac26b2786cf.
  Save/legacy conversion checks were not repeated for this registration change.
- Focused formatting, JSON, Markdown links/anchors, source inventory/architecture
  hash and complete staged whitespace/diff checks pass. Original source HEAD/status
  and all 153 captured hashes remain unchanged; native disk SHA matches the import.

**Next: M11b4b2 live Links filtering and scrolling**, consuming the shared scrollbar
and configured editor through selected filter/apply policy. Preserve native apply/
delete ordering and saved-index/address identity after visible-row filtering.

Hosted CI remains configured and was not run here. Native interactive/pixel parity,
allocation/GPU failure injection, live/custom filtering and other-platform runtime
remain unverified or pending. M11/M12 and the full migration remain active.

## M11b4b2 live Links filtering and scrolling, 2026-11-06

Long gateway lists now use the shared scrollbar, configured editor and selected
filter behavior. The prior threshold rejection is removed.

- desktop.links adds filter/matches and the phase-checked apply_filter host.
  Default Lua folds ASCII A-Z and matches literal full-name substrings before the
  reference display cap. It uses bounded byte/sub loops; Lua pattern routines
  remain unavailable. Seven native header/filter strings live in catalogs.
- C++ keeps full/filtered addresses, applied/typed text and separate row offset/
  thumb index. Visible rows retain saved index/address identity for connection,
  removal and display. Explicit application, valid-thumb retention, two-filter
  deletion refresh and restored offset follow the recovered native/source order.
  Controls persist below the threshold. Filter/offset/VM state is transient.
- Shared SDL dispatch runs once through Links. Drag observation precedes pointer
  dispatch; outside release ends a grab. Window lifecycle still reaches the editor
  while input is blocked. Paused Return, IME/grapheme editing, expanded-map retention
  and real quick-connect retirement use the existing owners. Another remote page
  removes the field's SDL input and editable/scroll registrations.
- Selected calls/text/captions and deletion data prepare before publication. The
  final owner/cancellation check precedes swaps and bounded widget updates.
  Scrollbar callbacks retain one prepared callable through retirement, avoiding
  copy allocation at commit and preserving mutable callback state. Bad providers
  preserve attempted rows/session state, cancel once and never run a default rule.
- [Native/source evidence](docs/evidence/links-filter.md),
  [source comparison](docs/source-revisions/2026-11-05-links-filter-live.json),
  [pack API](docs/CONTENT_PACKS.md#implemented-m11b4b2-links-filtering-and-scrolling)
  and [provenance](packs/org.hackerelite.base/provenance/links-filter.json) map the
  implementation. Fresh exact-path Ghidra reads retain the prior saved revision.
  Original source HEAD/status and all 153 captured hashes remain unchanged.
- Base **0.47.0**/runtime **org.hackerelite.lua-5.5.1.v47** version the new binding
  contract. Current fixture/example exact base pins follow it. API 1, Lua/numeric
  patches, dependencies and persisted fields/schema/wire formats stay fixed.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug/Release builds pass with `cmake --build --preset PRESET --parallel 3`.
  Sanitizers build Links, Desktop, scrollbar and configured-input targets with
  --parallel 2.
- Debug/Release each pass **14/14** with
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(links-contract|links-filter-contract|desktop-contract|scroll-bar-contract|configured-input-contract|map-handoff-contract|desktop-quick-link-contract|bank-account-contract|login-input-contract|login-pointer-contract|window-lifecycle|base-catalog-contract|behavior-lifecycle|session-storage-contract)$'`.
  Checks include long/empty lists, real pointer drag/release, delayed application,
  name/address distinction, row identity, deletion clamp/order, shrinking controls,
  source-cap/full-name fixtures, pseudo-locale rendering, modal focus, custom
  suppression/predicate/type/phase/budget errors, full-list storage and retirement.
- Fatal ASan/UBSan passes **5/5** with
  `ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ctest --preset asan --parallel 2 --output-on-failure -R '^(links-contract|links-filter-contract|desktop-contract|scroll-bar-contract|configured-input-contract)$'`.
- Release install passes with
  `cmake --install build/release --prefix '/tmp/hacker élite M11b4b2 install'`.
  Outside the checkout the installed asset-free app passes --smoke-test on
  dummy/software and Cocoa/Metal with dummy audio. Final built Release Links,
  live-filter and Desktop drivers pass on Cocoa/Metal with installed ICU/base and
  authored resources. These are driver checks, not an automated long-list flow
  through the installed app executable. All 18 executable hashes, 88 source pack
  files, four additional files and three NOTICE copies match.
- Resolved gameplay digest is
  1f0f673abe01510ee229008bb630c1b56903ec4575cc7a1203896768e548443c.
  An actual record created by the installed prior v46 writer rejects with exactly
  Session storage: record (gameplay-mismatch). All three profile files retain their
  bytes and nanosecond mtimes; the absent mask is not used. Base-catalog
  and translation-only full-name changes retain gameplay identity. This does not
  implement original or legacy save conversion.
- Focused formatting/Ruff, Python/JSON, CI YAML/embedded Python, Markdown links,
  provenance/scope, architecture hash and complete staged diff/whitespace checks
  pass. Hosted CI adds the installed filter driver but was not run here.

**Next: M12a1 hardware inspection entry/summary**, recovering the source local-pane
trigger, contents and close/navigation ownership before its first read-only view.
Layout/memory and unsupported purchase/task actions remain separate.

Other list types, expired hosts, new-link storage, wheel/repeat, allocation/GPU
failure injection, native interactive/pixel parity and other-platform runtime
remain unsupported or unverified. M12/M13/M14 and the full migration remain active.

## M12a1a gateway definition catalog, 2026-11-06

Complete locally. Hardware inspection needs definition bandwidth, which had no
standalone owner. This prerequisite supplies the catalog/probe before the pane.

- GatewayDefinitions loads data/gatewaydefs.txt through Resources or borrowed
  bytes. It retains exact padded legacy names, diagram order, bandwidth,
  dimensions and ordered slot coordinates. A failed read/parse retains the old
  catalog and borrowed entry pointers; a successful load replaces it completely.
- Parsing adapts the source's bounded unsigned subset. Exact group labels,
  complete coordinate pairs, duplicate rejection and allocation bounds are
  checked. The shared 64 MiB input limit and explicit NUL rejection are standalone
  validation. Cost/description presentation and signed/dynamic formats remain out
  of scope. The existing probe adds --gateways with lossless name_hex JSON.
- [Native evidence](docs/evidence/gateway-definitions.md) distinguishes ordered
  World loading, definition fields/coordinates and the modem/definition cap from
  source validation choices. [Source comparison](docs/source-revisions/2026-11-06-gateway-definitions.json)
  finds all six consulted files unchanged from the initial inventory. Original
  notices/provenance are retained; no retail bytes are tracked.
- The resource library gains no dependency. The probe reuses pinned JSON.
  C++20, toolchain minimums and other dependencies stay fixed. Base 0.47.0,
  runtime org.hackerelite.lua-5.5.1.v47, saved fields/schema and resolved gameplay
  identity stay fixed. No Desktop load, Lua host, rule or localized text is added.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug/Release builds pass with
  `cmake --build --preset PRESET --parallel 3`.
- Debug/Release each pass **8/8** with
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(gateway-definitions-contract|gateway-definitions-probe|archive-probe|resources-probe|resources-lifecycle|tiff-probe|window-lifecycle|base-catalog-contract)$'`.
  New synthetic contracts cover exact/padded/legacy names, image and slot order,
  empty groups, continuation, numeric/count boundaries, malformed/truncated input,
  failed-reload pointer retention and both dataset manifests/precedence. A malformed
  loose override fails without fallback; reports publish no partial catalog.
- Sanitizer targets build with --parallel 2. Fatal ASan/UBSan passes the six
  resource checks above, excluding window-lifecycle/base-catalog-contract. Final
  new contracts rerun **2/2** with
  `ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ctest --preset asan --parallel 2 --output-on-failure -R '^gateway-definitions-(contract|probe)$'`.
- Release installs with
  `cmake --install build/release --prefix '/tmp/hacker élite M12a1a install'`.
  Outside the checkout, the installed probe passes all three synthetic scenarios
  and matches built-probe metadata for ten definitions from each optional Linux
  and macOS retail dataset. Both retain indices 0..9, padded first name and first
  bandwidth 1. Retail checks ran on macOS, not on those game platforms.
- The installed asset-free app passes --smoke-test on dummy/software and
  Cocoa/Metal with dummy audio. All 18 executable hashes, 88 source pack files,
  four additional files and three NOTICE copies match. Prior/current installed
  v47 selections retain gameplay digest
  1f0f673abe01510ee229008bb630c1b56903ec4575cc7a1203896768e548443c.
- Focused clang-format/Ruff, Python/JSON, Markdown links, source inventory/hash,
  provenance and staged diff/whitespace checks pass. Original source HEAD/status
  and all 153 captured hashes remain unchanged. Existing hosted CI runs the added
  CTest entries; Linux/GCC and Windows/MSVC were not executed here.

**Next: M12a1b hardware inspection entry/summary.** Integrate the catalog owner
and selected definition before publishing the read-only pane through the finance
local-pane boundary. Missing metadata must fail explicitly. Layout/memory,
purchase/task actions, native interactive/visual/audio parity and other-platform
runtime remain separate. M12/M13/M14 and the migration stay active.

## M12a1b hardware inspection, 2026-11-06

Complete locally. Desktop now opens a selected read-only hardware summary using
its retained gateway definition catalog. Missing/malformed metadata preserves the
old pane and reports failure through the existing navigation boundary.

- HardwarePane/View use the finance local-pane replacement transaction. Remote,
  expanded-map and pending-dialler siblings survive entry; expansion retires the
  pane. Title/repeated toolbar selection closes through selected navigation and
  publishes one quarter-gain close cue. Layout reports explicit unavailability.
- Base desktop.hardware Lua owns CPU aggregation, the modem/definition cap,
  ordered lists, empty/newline rules and caption rates. Fourteen catalog IDs have
  translator context and typed arguments. Saved security/upgrade labels remain
  verbatim under the source model adapter; native bitfield conversion is deferred.
- C++ owns checked snapshot reads, scoped controls, formatting and shared caption/
  text mechanisms. It prepares complete targets before entry and batches changed
  prefixes before publication. Animation uses UI time during pause. Custom rules
  can replace presentation or suppress actions. Failures cancel without fallback,
  preserve accepted captions and discard pending intents.
- [Evidence](docs/evidence/hardware-pane.md), [source comparison](docs/source-revisions/2026-11-06-hardware-pane.json),
  [pack API](docs/CONTENT_PACKS.md#implemented-m12a1b-hardware-inspection) and
  [provenance](packs/org.hackerelite.base/provenance/hardware-pane.json) record the
  native/source/extension boundaries. Consulted later mail/mission/autosave/exit
  source changes are excluded. Original source HEAD/status and 153 captured
  hashes stay fixed.
- Base 0.48.0/runtime org.hackerelite.lua-5.5.1.v48 version the new hosts and
  set_local(hardware). Current fixture/example exact pins follow it. API 1,
  Lua/numeric patches, dependencies, toolchains, saved fields/schema and wire
  versions stay fixed. No pane/animation state is persisted.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug/Release builds pass with
  `cmake --build --preset PRESET --parallel 3`. Sanitizer hardware, finance,
  Desktop and map-handoff targets build with --parallel 2.
- Release passes **13/13** with
  `ctest --preset release --parallel 2 --output-on-failure -R '^(hardware-contract|finance-contract|desktop-contract|map-handoff-contract|desktop-connection-contract|desktop-quick-link-contract|bank-account-contract|public-server-about-contract|public-server-menu-contract|base-catalog-contract|behavior-lifecycle|session-storage-contract|window-lifecycle)$'`.
  Debug passes the twelve other contracts from this selection and the final
  Desktop rerun with `ctest --preset dev --output-on-failure -R '^desktop-contract$'`.
  Final Release Desktop also reruns 1/1. After correcting mini-title clipping, all
  four affected pane/Desktop/map checks rerun 4/4 on Debug and Release with
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(hardware-contract|finance-contract|desktop-contract|map-handoff-contract)$'`.
  The frontend entry check activates the
  named control during toolbar entrance; the hardware driver checks settled mouse
  hit regions. The original fixture map helper is retained alongside the new
  authored definition helper.
- Fatal ASan/UBSan passes **3/3** for hardware-contract, finance-contract and
  map-handoff-contract, plus final Desktop **1/1**, using
  `ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ctest --preset asan --parallel 2 --output-on-failure -R '^(hardware-contract|finance-contract|map-handoff-contract)$'`
  and a separate `-R '^desktop-contract$'` run. All four rerun 4/4 after the final
  mini-title correction with the four-contract selection above and fatal flags.
- New contracts cover aggregation/cap branches, exact list ordering/newlines,
  fixed/default reveal timing, paused UI animation, modal input, sibling identity,
  replacement/rollback, metadata caching and errors, maximum model counts,
  translated combining text, unclipped mini-title font/baseline/color against direct
  drawing, custom replacement/suppression, phase/type/budget
  errors, cancellation and stale controls. Read-only use retains encoded session
  state and profile bytes/mtimes. No test needs retail assets.
- Release installs with
  `cmake --install build/release --prefix '/tmp/hacker élite M12a1b install'`.
  Outside the checkout the asset-free installed app passes --smoke-test on
  dummy/software and Cocoa/Metal with dummy audio. Final Release hardware and
  Desktop drivers pass on Cocoa/Metal with installed ICU/base and authored
  resources. These are drivers, not a retail playthrough through the installed
  app. All 18 executable hashes, 90 source pack files, four extra files and three
  NOTICE copies match.
- Resolved gameplay digest is
  102d94e27d151b5ea020918d708ad596967db0a62c3cb08c0e9e8eebeb25ffa1.
  Translation-only hardware text retains it. An actual record made by the prior
  installed v47 writer rejects with Session storage: record (gameplay-mismatch)
  under v48, preserving all three profile files' bytes and nanosecond mtimes.
  This adds no original/legacy save conversion.
- Focused clang-format/Ruff, Python/JSON, CI YAML/embedded Python, Markdown links,
  provenance/pin scope, source inventory/hash and staged diff/whitespace checks
  pass. CI adds an installed-content hardware driver; hosted Linux/GCC and
  Windows/MSVC were not run here.

**Next: M12a2 gateway layout overlay**, including native map/local-pane handoff,
image ownership, diagram scaling and occupied/empty slots. Memory inspection,
purchases/tasks, native interactive/pixel/audio parity and other-platform runtime
remain separate. M12/M13/M14 and the migration stay active.

## M12a2 gateway layout overlay, 2026-11-06

Complete locally. View Gateway now opens a selected read-only diagram with
occupied/empty component slots and localized tooltips. Entry retires the local
pane and hides map controls; close restores compact controls while preserving
independent newer local/remote pages and pending diallers.

- GatewayLayout activates desktop.gateway-layout through ContentSet. Lua owns
  occupancy, memory division, modem cap, tooltip IDs/arguments and close intent.
  C++ owns checked snapshots, definition geometry, formatting, scoped controls
  and intrinsic clipped images. Nine catalog IDs have translator context.
- Desktop prepares required images/text and reversible registrations before
  publication. Both map owners survive; hidden compact updates, requests and
  drawing suspend. Repeated default View Gateway neither retires a newer local
  pane nor plays another cue. Close restores compact mode, retaining expanded
  camera state for later expansion. Overlay input/drawing stays below the dialler.
- Start/resource/navigation failure preserves the previous view and discards
  audio. Runtime close failure cancels once without fallback, retaining the
  overlay and discarding pending intent. Custom providers can change occupancy
  or suppress close. Teardown restores no map and emits no user-close cue.
- [Evidence](docs/evidence/gateway-layout.md), [source comparison](docs/source-revisions/2026-11-06-gateway-layout.json),
  [pack API](docs/CONTENT_PACKS.md#implemented-m12a2-gateway-layout) and
  [provenance](packs/org.hackerelite.base/provenance/gateway-layout.json) record
  fresh native Create/Remove/draw/scaling recovery. Numeric CPU/saved security
  labels retain the source-model adapter. Selected/occupied image loading is
  lazy rather than the source eager all-definition cache.
- Base 0.49.0/runtime org.hackerelite.lua-5.5.1.v49 version the new layout and
  navigation hosts. Exact current fixture/example pins follow 0.49.0. API 1,
  dependencies/toolchains, Lua numeric patches, saved fields/schema and wire
  versions stay fixed. Transient overlay state is not persisted.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug/Release builds pass with
  `cmake --build --preset PRESET --parallel 3`. Sanitizer layout, hardware,
  Desktop and map-handoff targets build with --parallel 2.
- Debug and Release each pass **14/14** with
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(gateway-layout-contract|hardware-contract|finance-contract|desktop-contract|map-handoff-contract|desktop-connection-contract|desktop-quick-link-contract|bank-account-contract|public-server-about-contract|public-server-menu-contract|base-catalog-contract|behavior-lifecycle|session-storage-contract|window-lifecycle)$'`.
- Fatal ASan/UBSan passes **4/4** with
  `ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ctest --preset asan --parallel 2 --output-on-failure -R '^(gateway-layout-contract|hardware-contract|desktop-contract|map-handoff-contract)$'`.
- New authored contracts cover separate-half centering, selected diagram index,
  stored-float truncation, slot occupancy/tooltips, filled/empty pointer drawing,
  intrinsic image size, required-image rollback, read-only state/files, local/
  map/remote handoff, repeated entry, hidden-provider suspension, pending-dialler
  order, custom replacement/suppression, translation, phase/type/budget failure,
  cancellation and stale controls. Hardware/frontend tests traverse the real
  overlay. No check requires retail assets or native execution.
- Release installs with
  `cmake --install build/release --prefix '/tmp/hacker élite M12a2 install'`.
  Outside the checkout, the installed asset-free app passes --smoke-test on
  dummy/software and Cocoa/Metal with dummy audio. Final Release layout,
  hardware and Desktop drivers pass on Cocoa/Metal using installed ICU/base and
  authored resources. All 18 executable hashes, 92 source pack files, four
  additional files and three NOTICE copies match. These are driver/lifecycle
  checks, not an installed retail playthrough.
- Resolved gameplay digest is
  06f8e7c4b11aac89f4aade09b1d602f715a0866369601d3ccdc0ac413931de67.
  Translation-only layout text retains it. A record made by the actual prior
  installed v48 writer rejects under v49 with gameplay-mismatch, preserving all
  three profile files' bytes and nanosecond mtimes. No save conversion is added.
- Focused clang-format/Ruff, Python/JSON, CI YAML/embedded Python, Markdown links,
  provenance/pin scope, original inventory/architecture hash and diff/whitespace
  checks pass. Source HEAD/status and 153 captured hashes remain unchanged.
  CI adds the installed-content layout driver. Linux/GCC and Windows/MSVC were
  configured but not executed here.

**Next: M12a3 memory inspection**, recovering native rows, grouping and local-pane
lifetime. Memory, hardware purchases/tasks, native interactive/pixel/audio parity
and other-platform runtime remain separate. M12/M13/M14 and the migration stay
active.

## M12a3 memory inspection, 2026-11-06

Complete locally. Memory now opens a selected read-only slot view with native
numbering, program groups, first-block captions and scrolling. Desktop retains
offset/hover group between local views; no transient state enters saves.

- Selected desktop.memory Lua owns slot-to-file lookup, palettes, group edges,
  captions and hover/close intents. C++ supplies checked snapshot reads, atomic
  rows/capacity publication, fixed geometry and shared scroll/input/rendering.
  Ten catalog IDs have typed arguments and translator context. Saved file names
  remain verbatim under the source-model adapter.
- Local replacement prepares before retiring the old pane. Remote, expanded map,
  layout overlay and pending dialler remain independent; expansion/layout entry
  retires memory. Title/repeated toolbar selection closes through navigation and
  one post-publication quarter-gain cue. Row releases do not dispatch tasks.
- Running updates refresh only when capacity/software fields change; scrolling
  also refreshes the live model. Pause suspends polling while hover/scroll input
  remains active. Failed refresh freezes the page, offset and thumb without
  fallback/retry. Failed hover/close discards intent. Poll-failure dialogs use
  current UI time. Cancellation retires only owned registrations.
- Shared image/text drawing adds per-draw opacity with modulation reset. Cached
  source gradients and group strokes use byte alpha 217; caption baselines and
  opacity reuse the existing glyph backend. The formatter adds exact minimum
  three-digit and half-even one-decimal number styles without truncating slots.
- [Evidence](docs/evidence/memory-pane.md), [nine-path source comparison](docs/source-revisions/2026-11-06-memory-pane.json),
  [pack API](docs/CONTENT_PACKS.md#implemented-m12a3-memory-inspection) and
  [provenance](packs/org.hackerelite.base/provenance/memory-pane.json) record fresh
  native Create/Update/Draw/Highlight/Click/Remove, DataBank and task-target reads.
  Native file types/catalog identities, five-byte version-buffer limits and
  NumDataFiles-only dirty tracking are separated from the source-model adapters.
- Base 0.50.0/runtime org.hackerelite.lua-5.5.1.v50 version the hosts and number
  formats. Exact current fixtures/examples follow 0.50.0. API 1, dependencies,
  toolchains, Lua numeric patches, saved fields/schema and wire versions stay fixed.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug/Release builds pass with
  `cmake --build --preset PRESET --parallel 3`; final extended memory targets
  build with `--target memory-contract`. Sanitizer memory, Desktop, layout,
  hardware and map-handoff targets build with --parallel 2.
- Debug and Release each pass **21/21** with
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(memory-contract|gateway-layout-contract|hardware-contract|finance-contract|desktop-contract|map-handoff-contract|desktop-connection-contract|desktop-quick-link-contract|bank-account-contract|public-server-about-contract|public-server-menu-contract|base-catalog-contract|behavior-lifecycle|session-storage-contract|window-lifecycle|image-rendering|text-rendering|unicode-rendering|message-contract|message-probe|scroll-bar-contract)$'`.
  After the UI-time/modal-release corrections and final lifetime checks, both pass **2/2** with
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(memory-contract|desktop-contract)$'`.
- Fatal ASan/UBSan passes **5/5** with
  `ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ctest --preset asan --parallel 2 --output-on-failure -R '^(memory-contract|desktop-contract|gateway-layout-contract|hardware-contract|map-handoff-contract)$'`.
  After the UI-time/modal-release corrections, the same flags pass final
  Memory/Desktop **2/2** with the two-contract selection above.
- Authored checks cover slot/group geometry and drawing, source caption alpha/
  baselines, continuation labels, offset/group restoration, pause/clamping, modal drag release,
  frozen-thumb rollback, required-image failure, custom palettes/suppression,
  phase/type/budget errors, translation, maximum inventory/slot bounds,
  cancellation/stale controls and unchanged records/files. Final lifetime checks
  retain Memory, layout and a pending dialler together. A poll-error regression
  checks dialog reveal against current UI time. Formatter tests check padding,
  non-truncation, half-even rounding and decimal-comma output. No retail assets
  or native execution are required.
- Release installs with
  `cmake --install build/release --prefix '/tmp/hacker élite M12a3 install'`.
  Outside the checkout, installed --smoke-test passes on dummy/software and
  Cocoa/Metal with dummy audio. Release Memory/layout/hardware/Desktop drivers
  pass with installed ICU/base on Cocoa/Metal; final Memory/Desktop drivers rerun
  after the clock/lifetime changes. All 18 executable hashes, 94 source pack files,
  four extra files and three NOTICE copies match. These are driver/lifecycle
  checks, not an installed retail playthrough.
- Resolved gameplay digest is
  c7098a6674337633b5aa68abddd39eb33dc76622016657c75cd42ccb34876002.
  Translation-only memory text retains it. A record made by the actual prior
  installed v49 writer rejects unchanged under v50 with gameplay-mismatch,
  preserving all three files' bytes and nanosecond mtimes. No conversion is added.
- Focused clang-format, Ruff for Memory/Desktop fixtures, Python/JSON and CI
  YAML/embedded Python, Markdown links, provenance/pin scope, source inventory/
  architecture hash and diff/whitespace checks pass. Source HEAD/status and all
  153 captured hashes remain unchanged. CI adds the installed-content memory
  driver. Linux/GCC and Windows/MSVC remain configured, not executed here.

**Next: M12b status inspection**, recovering its fields, formatting and local
lifetime before implementation. Tasks, purchases, native visual/audio parity and
other-platform runtime remain separate. M12/M13/M14 and the migration stay active.

## M12b agent status inspection, 2026-11-06

Complete locally. Status now opens a selected snapshot of ratings, grade and the
source model's initial legal status, using shared caption/text mechanisms.
Reopening reads changed ratings; UI reveals continue during game pause.

- Selected desktop.status Lua owns label tables/default bounds, grade 17-index,
  initial legal None and reveal rates. C++ provides checked entry reads,
  formatting, scoped controls and shared CaptionReveal/RemoteText. Thirty-five
  catalog IDs extract all new static text and 28 native labels, preserving
  Veteren and TERMINAL. Native convictions, awards and rating progression remain
  outside the source adapter; no fake state hosts are added.
- Entry prepares complete targets/font/layout before replacing a local pane.
  Animation batches changed prefixes before publication. Failure cancels once,
  freezes accepted text, discards close intent and never invokes a fallback.
  Default unsupported indices preserve the old pane; custom providers may
  define presentation within the wider validated model range or suppress close.
- Remote, expanded-map, layout and pending-dialler owners remain independent.
  Expansion/layout entry retires status. Selected title/repeated toolbar close
  uses local none and one post-publication quarter-gain cue. Teardown removes
  only owned controls and emits no cue. No view/reveal state is saved.
- [Evidence](docs/evidence/status-pane.md), [source comparison](docs/source-revisions/2026-11-06-status-pane.json),
  [pack API](docs/CONTENT_PACKS.md#implemented-m12b-status-inspection) and
  [provenance](packs/org.hackerelite.base/provenance/status-pane.json) record
  fresh status/rating/record/caption reads. Individual native label addresses
  map to catalog IDs. Caption instructions retain the native float-rate detail:
  a nominal 50 ms step first reveals at 51 ms. Unicode uses complete graphemes.
- Base 0.51.0/runtime org.hackerelite.lua-5.5.1.v51 version the hosts and rule.
  Exact current fixtures/examples follow 0.51.0. API 1, dependencies, toolchains,
  Lua numeric patches, saved fields/schema and wire versions stay fixed.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug/Release builds pass with
  `cmake --build --preset PRESET --parallel 3`. Sanitizer status, Desktop,
  hardware, memory and map-handoff targets build with --parallel 2.
- Debug and Release each pass **14/14** with
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(status-contract|hardware-contract|memory-contract|finance-contract|desktop-contract|map-handoff-contract|gateway-layout-contract|desktop-connection-contract|desktop-quick-link-contract|bank-account-contract|base-catalog-contract|behavior-lifecycle|session-storage-contract|window-lifecycle)$'`.
- Fatal ASan/UBSan passes **5/5** with
  `ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ctest --preset asan --parallel 2 --output-on-failure -R '^(status-contract|desktop-contract|hardware-contract|memory-contract|map-handoff-contract)$'`.
- Authored contracts check every native label/grade, exact float-rate/finish
  timing, no-op snapshot updates, paused reveals, read-only records/files,
  local/map/overlay/dialler lifetime, unsupported indices, phase/type/budget and
  preparation errors, custom presentation/suppression, combining-text rendering,
  cancellation and stale controls. The frontend enters/closes the real pane and
  consumes its cue. No retail assets or native execution are required.
- Release installs with
  `cmake --install build/release --prefix '/tmp/hacker élite M12b install'`.
  Outside the checkout, installed --smoke-test passes on dummy/software and
  Cocoa/Metal with dummy audio. Release status/Desktop drivers pass with installed
  ICU/base on Cocoa/Metal. All 18 executable hashes, 96 source pack files, four
  extra files and three NOTICE copies match. These are driver/lifecycle checks,
  not an installed retail playthrough.
- Resolved gameplay digest is
  a54918226ee621918068c121c547cb2b9b38971bc536b959f5e52f85591bb435.
  Translation-only status text retains it. A record from the actual prior
  installed v50 writer rejects under v51 with gameplay-mismatch, preserving
  all three profile files' bytes and nanosecond mtimes. No conversion is added.
- Focused clang-format/Ruff, Python/JSON, CI YAML/embedded Python, Markdown links,
  provenance/label/pin scope, original inventory/architecture hash and
  diff/whitespace checks pass. Source HEAD/status and 153 captured hashes stay
  unchanged. CI adds an installed-content status driver. Linux/GCC and
  Windows/MSVC remain configured, not executed here.

**Next: M12c software browsing**, recovering menu selection/grouping and the
explicit task-launch boundary. Convictions, awards, rating progression, native
visual/audio parity and other-platform runtime remain separate. M12/M13/M14 and
the migration stay active.

## M12c1 launcher input prerequisite, 2026-11-06

Complete locally. Fresh launcher recovery exposed its dependency on the native
current-control name, which survives blank/passive motion independently of
visible highlight. ButtonManager now provides that contract and exposes the
same frontmost inclusive hit query used by dispatch.

- Default move and validated map/link/notification callbacks use shared hover.
  Memory-group, dialler and keyboard feedback remain highlight-only. Current-name
  lookup resolves live registrations, including removal and later name reuse.
  Stale owners cannot overwrite a newer control. Replacement rollback/Retain
  preserve the name; explicit screen reset/clear discard it as a source-adapter
  lifecycle choice. No platform mouse polling or second hit-test path is added.
- [Evidence](docs/evidence/launcher-input.md) records native input, caller and
  launcher anchors, including x87 hover-time truncation for M12c2. The
  [eleven-path comparison](docs/source-revisions/2026-11-06-launcher-input.json)
  records manager/callback/launcher inputs without adopting later mail, task or
  save helpers. Source HEAD/status and 153 captured hashes remain unchanged.
- No Lua hosts, rules, catalogs, pack files, saved fields or dependencies change.
  Base 0.51.0/runtime v51 and gameplay identity stay fixed. The software toolbar
  still reports unavailable; menus and their task-launch boundary remain M12c2.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug/Release builds pass with
  `cmake --build --preset PRESET --parallel N`, N=3/2 respectively. Sanitizer
  input/map/notification/link/memory/Desktop targets build with --parallel 2.
- Debug passes **11/11** with
  `ctest --preset dev --parallel 2 --output-on-failure -R '^(login-pointer-contract|tooltip-contract|configured-input-contract|compact-map-contract|expanded-map-contract|hud-notifications-contract|links-contract|memory-contract|desktop-contract|desktop-dialler-contract|click-sound-contract)$'`.
  A focused rebuild/recheck of the final pointer contract also passes **1/1**.
  Changed C++ objects are current in all three build directories.
- Release and fatal ASan/UBSan each pass **7/7** with
  `ctest --preset PRESET --parallel 2 --output-on-failure -R '^(login-pointer-contract|compact-map-contract|expanded-map-contract|hud-notifications-contract|links-contract|memory-contract|desktop-contract)$'`.
  Sanitizer execution uses ASAN_OPTIONS=halt_on_error=1 and
  UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1.
- Authored checks cover passive/blank motion, direct/keyboard feedback, live
  name reuse, stale owners, replacement rollback/Retain, lifecycle clearing and
  non-dispatching inclusive queries. Affected map/link/notification drivers
  verify custom hover; memory verifies that group highlight retains the name.
- Release installs with
  `cmake --install build/release --prefix '/tmp/hacker élite M12c1 install'`.
  Outside the checkout, installed --smoke-test passes on dummy/software and
  Cocoa/Metal with dummy audio. Release pointer/Desktop drivers pass with
  installed ICU/base on Cocoa/Metal. All 18 executable hashes, 96 pack files,
  four additional files and three NOTICE copies match.
- The installed gameplay digest matches the prior v51 install:
  a54918226ee621918068c121c547cb2b9b38971bc536b959f5e52f85591bb435.
  Markdown targets, JSON/provenance, original inventory/architecture hash and
  diff/whitespace checks pass. No retail assets or native execution are required.

**Next: M12c2 software browsing**, migrating selected category/program/version
menus, native grouping/hover timing and the explicit task-launch boundary.
Native visual/audio and retail-playthrough acceptance remain separate. Linux/GCC
and Windows/MSVC remain configured, not executed here. M12/M13/M14 and the
migration stay active.

## M12c2 installed-software launcher, 2026-11-06

Complete locally. The Software toolbar now opens selected category/program/version
menus independently of local, remote, map, layout and pending-dialler owners.

- Default desktop.software Lua owns availability, first-slot/highest-version
  grouping, duplicate-preserving versions, one-shot strict >1000 ms hover,
  motion durations, cues and launch intent. C++ owns bounded snapshots, scoped
  controls, checked staging, shared gradients/text and live launch integrity.
  The source HUD pause gate controls policy while UI motion keeps advancing.
- Fresh visibility recovery corrects the source's empty-list early return while
  a launcher is open: an initially available category still selects/plays after
  losing all its entries, and repeated hover rescans. Lua explicitly supplies
  category selection; C++ does not infer it or suppress cues from row count.
  Reopening starts fresh view/provider state as in the source adapter, rather
  than retaining a native static empty-menu marker.
- Twenty-three catalog IDs extract labels, tooltips, number text and boundary
  notices. Raw saved titles and canonical one-decimal float selection stay
  independent of translations. Fixed-English ICU normalization retains the
  existing macOS deployment/toolchain requirements. Shaped labels stay on one
  line with their ink inside the title/version regions.
- Typed successful return and live ownership precede reversible publication.
  Failure freezes accepted rows, stops watches and discards intent/cues without
  fallback. MessageBox raises only its own registrations above retained menus.
  Cancellation removes only owned controls/dialogs. No transient state is saved.
- The source model maps only File_Copier/File_Deleter/Tutorial. Unknown titles
  report missing catalogue support before controls publish. Exact live matches
  report task execution unavailable; removed/unmatched rounded versions close
  silently. No task, inventory mutation, save or runsoftware.wav is invented.
- [Evidence](docs/evidence/software-launcher.md), [twelve source inputs](docs/source-revisions/2026-11-06-software-launcher.json),
  [pack API](docs/CONTENT_PACKS.md#implemented-m12c2-software-launcher) and
  [provenance](packs/org.hackerelite.base/provenance/software-launcher.json)
  record native facts, adapter choices and custom-provider differences.
  Base 0.52.0/runtime v52 version the hosts/rule; dependencies, toolchains, Lua
  numeric patches, saved fields/schemas and wire versions stay fixed.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug/Release builds pass with
  `cmake --build --preset PRESET --parallel N`, N=3/2 respectively. Sanitizer
  software/Desktop/memory/map-handoff/message-box targets build with --parallel 2.
- Debug passes **15/15** with
  `ctest --preset dev --parallel 2 --output-on-failure -R '^(software-launcher-contract|desktop-contract|status-contract|hardware-contract|memory-contract|finance-contract|map-handoff-contract|expanded-map-contract|compact-map-contract|links-contract|hud-notifications-contract|message-box-contract|login-pointer-contract|click-sound-contract|gateway-layout-contract)$'`.
  After the empty-menu/row-layout refinements, the final launcher/frontend pair
  passes **2/2** with `-R '^(software-launcher-contract|desktop-contract)$'`.
- Release passes **9/9** with
  `ctest --preset release --parallel 2 --output-on-failure -R '^(software-launcher-contract|desktop-contract|memory-contract|map-handoff-contract|message-box-contract|base-catalog-contract|behavior-lifecycle|session-storage-contract|window-lifecycle)$'`.
  Fatal ASan/UBSan passes **5/5** with the software/Desktop/memory/map-handoff/
  message-box subset. Final shaped-row launcher checks pass **1/1** in Release
  and ASan with `-R '^software-launcher-contract$'`. Sanitizer commands use
  ASAN_OPTIONS=halt_on_error=1 and UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1.
- Authored checks cover grouping/rounding/duplicates, geometry/motion, retained
  names/deadlines/pause, blank/passive/foreign/right releases, empty-category
  drawing/cues, live revalidation, provider phases/types/budgets and rollback,
  custom routing/suppression, translation, scoped modal order and cancellation.
  The real frontend opens/closes the launcher and consumes its authored WAV cue.
- Release installs with
  `cmake --install build/release --prefix '/tmp/hacker élite M12c2 install'`.
  Installed --smoke-test passes outside the checkout on dummy/software and
  Cocoa/Metal with dummy audio. Release launcher/Desktop drivers pass using
  installed ICU/base on Cocoa/Metal. All 18 executable hashes, 98 pack files,
  four additional files and three NOTICE copies match.
- Gameplay digest is
  06d0c0dd8fe1985e779a532c3822f6302af56a878964f4b58eaf922fdd404dda.
  Translation-only changes retain it. A record from the actual prior installed
  v51 writer rejects under v52 with gameplay-mismatch, preserving all three
  profile files' bytes and nanosecond mtimes. No converter is added.

Focused formatting/Ruff, Python/JSON, CI YAML/embedded Python, Markdown links,
provenance/pin scope, original inventory/architecture hash and diff checks pass.
Source HEAD/status and 153 captured hashes remain unchanged. CI adds the installed
launcher driver; Linux/GCC and Windows/MSVC remain configured, not executed here.

**Next: M13a mail reader**, recovering message selection, scrolling and reader
lifetime from current source/native evidence. M12 inspection is complete locally
within the source adapters. Arbitrary catalog metadata, purchases, tasks, native
visual/audio parity, retail playthrough and other-platform acceptance remain
separate. M13/M14 and the migration stay active.

## M13a mail reader, 2026-11-06

Complete locally. A mail notification opens the selected reader in Desktop's
local slot. The reader is prepared/drawn before replacing the old pane and
acknowledging selection. Its captured index/ID protects actions after compaction.

- Default desktop.mail Lua owns header/body framing, link order, raw-byte code
  sorting, 100 ms reveals, strict integral-second polling and action intent.
  C++ resolves saved SessionText under its producer authority, provides copied
  snapshots, prepares controls/text and validates deletion again after typed
  return. Code ordering is independent of host locale.
- Close/title/selected-icon preserve mail. Valid Delete removes only the captured
  current entry and requests close. Failed/custom actions cannot partially
  publish deletion or fall back. A stale-reader close stays pending behind a
  modal; release/focus-loss observation still ends scrollbar grabs.
- Read-only ScrollText reuses shared ScrollBar/input/gradients and retained text
  rendering. Reference English keeps native wrapping/range/baselines/clipping;
  Unicode uses measured shaped lines and reachable ranges. Header reveal retains
  graphemes and clipped overflow. Body preparation is bounded to 65536 bytes.
- Twenty-three new catalog IDs extract controls/framing and temporary reply
  notices; calendar.short is reused. Original message/host SessionText retains
  its producer authority. View state is transient; no read/unread field or
  unsolicited save is introduced. Existing records round-trip deleted mail.
- Reply reports the pending composer without changing the draft. Composer,
  pickers, sending and incoming attached-data transfer remain later slices.
- [Evidence](docs/evidence/mail-reader.md), [eleven source inputs](docs/source-revisions/2026-11-06-mail-reader.json)
  and [pack API](docs/CONTENT_PACKS.md#implemented-m13a-mail-reader) record native
  anchors, old/new ownership and deliberate adapters. Base 0.53.0/runtime v53
  version hosts/rule; dependencies, toolchains, Lua numeric patches and saved
  fields/schemas/wire versions stay fixed. Forty-one existing fixture/example
  files change only their base/runtime pins.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest commands use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug/Release builds pass with
  `cmake --build --preset PRESET --parallel N`, N=3/2. Sanitizer
  mail-reader/Desktop/memory/map-handoff/message-box targets build with --parallel 2.
- Debug passes **11/11** with
  `ctest --preset dev --parallel 2 --output-on-failure -R '^(mail-reader-contract|desktop-contract|hud-notifications-contract|memory-contract|status-contract|hardware-contract|gateway-layout-contract|map-handoff-contract|message-box-contract|base-catalog-contract|session-storage-contract)$'`.
  The shared scrollbar passes **1/1** with `-R '^scroll-bar-contract$'`.
- Release passes **11/11** with
  `ctest --preset release --parallel 2 --output-on-failure -R '^(mail-reader-contract|desktop-contract|software-launcher-contract|memory-contract|map-handoff-contract|message-box-contract|base-catalog-contract|behavior-lifecycle|session-storage-contract|window-lifecycle|scroll-bar-contract)$'`.
  Fatal ASan/UBSan passes **5/5** with the mail-reader/Desktop/memory/map-handoff/
  message-box subset. Final reader refinements pass **1/1** in all three presets
  with `ctest --preset PRESET --output-on-failure -R '^mail-reader-contract$'`.
  Sanitizer commands set ASAN_OPTIONS=halt_on_error=1 and
  UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1.
- Authored checks cover headers/date/body sections and sorting, visible scrolling,
  strict polling/pause, shifted entries, close/delete/record round-trip, local/map
  ownership, modal deferral, custom framing/suppression, combining text, failed
  start/action/poll, cancellation and reused/foreign controls. Real Frontend
  opens/closes the reader and consumes its close cue.
- Release installs with
  `cmake --install build/release --prefix '/tmp/hacker élite M13a install'`.
  Installed --smoke-test passes outside the checkout on dummy/software and
  Cocoa/Metal with dummy audio. Release reader/Desktop drivers pass with installed
  ICU/base on Cocoa/Metal; the final reader driver also passes after the added
  map/custom-host checks. All 18 executable hashes, 100 pack files, four additional
  files and three NOTICE copies match.
- Gameplay digest is
  ea03803064ca5b545c1c4bafa277f904bb83c9a756c4abbd430a0f88739f757d.
  Translation-only contributions retain it. The actual prior installed v52 writer
  creates a record rejected under v53 with gameplay-mismatch; all three profile
  files retain bytes and nanosecond mtimes. No converter is added.

Focused formatting/Ruff, Python/JSON, CI YAML/embedded Python, Markdown targets,
provenance, pin scope, original inventory/architecture hash and diff checks pass.
Source HEAD/status and all 153 captured hashes remain unchanged. CI adds the
installed reader driver. Linux/GCC and Windows/MSVC remain configured, not run.
No retail assets or native execution are needed for these checks; they do not
prove native visual/audio parity or a retail playthrough.

**Next: M13b retained composer**, including reply prefill and visible-field storage
before local replacement/logoff. Pickers follow separately. M13/M14 and the
migration remain active; M10/M11/native and other-platform acceptance remain open.

## M13b1 retained composer, 2026-11-06

Complete locally. New Mail toggles an editable composer. Committed fields survive
local/mail/map/layout replacement and are captured before autosave, logoff and
exit. Failed logoff retains editing and saves the later correction on retry.
Reply prefill is split into M13b2 because it has a separate reader trigger;
pickers remain M13c.

- Selected desktop.compose Lua owns labels, Clear/close intent and unavailable
  Send/picker notices. Clear publishes the native single-space fields and cleared
  attachment together after validated typed return. C++ owns bounded raw UTF-8,
  prepared rendering, scoped input/control lifetime and retained SessionDraft.
- Append-only editing supports grapheme Backspace, Escape, shared Tab order and
  Return LF after bound remote actions. IME preview/cancel/commit keeps preview
  text separate from committed captions and storage. Body reflow clamps its
  scrollbar. Occupied attachment slots resolve titles without data transfer.
- WrappedText shares reader/editor layout and caret/IME drawing. TextInputOwner
  prevents old editor teardown from stopping a replacement editor or Links
  filter. Failed custom actions discard effects, retain committed text and stop
  editing/provider calls without default fallback.
- [Native evidence](docs/evidence/mail-composer.md), [fourteen source inputs](docs/source-revisions/2026-11-06-mail-composer.json)
  and [pack API](docs/CONTENT_PACKS.md#implemented-m13b1-retained-composer) record
  native anchors, immediate-update/Unicode adapters and publication boundaries.
  Twenty-three new catalog IDs hold labels/notices. Base 0.54.0/runtime v54
  version the rule/hosts; dependencies, toolchains, Lua numeric patches and saved
  fields/schemas/wire versions stay fixed. Forty-two existing fixture/example
  files change only base/runtime pins.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest commands use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug/Release builds pass with
  `cmake --build --preset PRESET --parallel N`, N=3/2. Sanitizer composer/reader/
  Desktop/login-input/map-handoff targets build with --parallel 2. Final
  incremental builds include the preserved upstream WrappedText notice.
- Debug passes **14/14** with
  `ctest --preset dev --parallel 2 --output-on-failure -R '^(mail-composer-contract|mail-reader-contract|desktop-contract|login-input-contract|configured-input-contract|field-captions-contract|links-contract|links-filter-contract|scroll-bar-contract|map-handoff-contract|bank-contract|bank-account-contract|base-catalog-contract|session-storage-contract)$'`.
- Release passes **11/11** with
  `ctest --preset release --parallel 2 --output-on-failure -R '^(mail-composer-contract|mail-reader-contract|desktop-contract|login-input-contract|map-handoff-contract|links-filter-contract|scroll-bar-contract|session-storage-contract|base-catalog-contract|behavior-lifecycle|window-lifecycle)$'`.
- Fatal ASan/UBSan passes **5/5** with
  `ctest --preset asan --parallel 2 --output-on-failure -R '^(mail-composer-contract|mail-reader-contract|desktop-contract|login-input-contract|map-handoff-contract)$'`.
  Commands set ASAN_OPTIONS=halt_on_error=1 and
  UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1.
- Authored checks cover restored/raw fields, byte/grapheme limits, multiline
  input/scrolling, IME preview exclusion/cancel/commit, foreign-window events,
  input takeover, Clear/record round-trip and no unsolicited save. Selected
  custom suppression/reset/translation, failed start/action/budgets and
  cancellation/reused controls pass. Real Frontend checks capture the draft
  before autosave, exit and failed-logoff retry. The initial Links handoff fixture
  needed 42 links to expose its filter; the corrected final contract passes.
- Release installs with
  `cmake --install build/release --prefix '/tmp/hacker élite M13b1 install'`.
  Installed --smoke-test passes outside the checkout on dummy/software and
  Cocoa/Metal with dummy audio. Release composer/Desktop drivers pass with
  installed ICU/base on Cocoa/Metal. All 18 executable hashes, 102 pack files,
  four additional files and three NOTICE copies match.
- Gameplay digest is
  f8ed1c5e0024f91b47328646c7e85383fa15c016f30bc295ea744e15c518bce8.
  Translation-only contributions retain it. An actual record from the prior
  installed v53 writer rejects under v54 with gameplay-mismatch; all three
  profile files retain bytes and nanosecond mtimes. No converter is added.

Focused formatting/Ruff, Python/JSON, CI YAML/embedded Python, Markdown targets,
provenance/pin scope, original inventory/architecture hash and diff checks pass.
Source HEAD/status and all 153 captured hashes remain unchanged. CI adds the
installed composer driver. Linux/GCC and Windows/MSVC remain configured, not run.
No retail assets or native execution were used. These checks do not prove native
visual/audio parity, OS-level IME usability or a retail playthrough.

**Next: M13b2 reply prefill**, recovering the reader-to-composer handoff, framing
and reveal/cancellation rules. M13c pickers, sending/data transfer and remaining
M10/M11/native/other-platform acceptance stay separate. M13/M14 and the migration
remain active.

## M13b2 reply prefill, 2026-11-06

Complete locally. Reply hands the current reader to the selected composer, using
the original sender and localized reply subject/body framing. It quotes only
the original subject, preserves the original message and retains attachment
metadata. Pickers, recipient routing, sending and data transfer stay deferred.

- Selected desktop.mail stages copied fields after typed return; selected
  navigation carries the captured request and selected desktop.compose schedules
  prefill. Identity checks precede publication, and the new owner/first draw
  prepare before reader retirement. Failed reader/navigation/composer effects
  retain accepted state without default fallback.
- Lua chooses 1 ms for To, bounded Subject byte count times 50 ms, and 1000 ms for
  Body. C++ fit/animate hosts enforce UTF-8, whole-grapheme truncation within
  existing byte limits, prepared layouts and bounded durations. Existing
  CaptionReveal supplies float timing and whole-grapheme prefixes.
- Typing does not cancel pending reveals; completion stops overwrites. Empty
  targets never assign text. Clear/explicit replacement, failure and retirement
  cancel work. Reveals continue while paused. Storage captures visible committed
  prefixes without finishing targets, and reopening keeps that partial value.
- [Evidence](docs/evidence/mail-reply.md), [twelve source inputs](docs/source-revisions/2026-11-06-mail-reply.json)
  and [pack API](docs/CONTENT_PACKS.md#implemented-m13b2-reply-prefill) record native
  anchors, safe stale-reader return and Unicode/source adapters. Two new catalog
  IDs hold reply framing. Base 0.55.0/runtime v55 version hosts/exports and policy;
  dependencies, toolchains, Lua numeric patches and saved fields/schema/wire
  versions stay fixed. Forty-one fixture/example files change only version pins;
  reader/composer fixtures also add contract cases.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest commands use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug/Release builds pass with
  `cmake --build --preset PRESET --parallel N`, N=3/2. Sanitizer composer/reader/
  Desktop targets build with --parallel 2. Final incremental builds include fit
  and its bounded-duration contract.
- Debug passes **10/10** with
  `ctest --preset dev --parallel 2 --output-on-failure -R '^(mail-composer-contract|mail-reader-contract|desktop-contract|caption-reveal-contract|field-captions-contract|catalog-format|base-catalog-contract|session-storage-contract|map-handoff-contract|login-input-contract)$'`.
- Release passes **12/12** with
  `ctest --preset release --parallel 2 --output-on-failure -R '^(mail-composer-contract|mail-reader-contract|desktop-contract|caption-reveal-contract|field-captions-contract|catalog-format|base-catalog-contract|session-storage-contract|map-handoff-contract|login-input-contract|window-lifecycle|behavior-lifecycle)$'`.
- Fatal ASan/UBSan passes **3/3** with
  `ctest --preset asan --parallel 2 --output-on-failure -R '^(mail-composer-contract|mail-reader-contract|desktop-contract)$'`.
  Commands set ASAN_OPTIONS=halt_on_error=1 and
  UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1.
- Authored checks cover current/stale reply identity, native framing/deadlines,
  bounded Subject duration, pending typing overwrite, finished/empty targets,
  paused reveal, partial storage, attachment retention, Clear/retirement,
  record round-trip and no unsolicited saves. Selected reader/composer/navigation
  failures, suppression/custom prefill, incompatible exports and translated
  combining-text truncation/framing pass. The translation fixture now declares
  its required formatter metadata; missing exports are checked at pack selection.
- Release installs with
  `cmake --install build/release --prefix '/tmp/hacker élite M13b2 install'`.
  Installed --smoke-test passes outside the checkout on dummy/software and
  Cocoa/Metal with dummy audio. Release composer/reader/Desktop drivers pass with
  installed ICU/base on Cocoa/Metal. All 18 executable hashes, 103 pack files,
  four additional files and three NOTICE copies match.
- Gameplay digest is
  00bc2e8f007cb19d68848b48ae21c4c72be8d51af473a1f94c0b61ea998f374c.
  Translation-only contributions retain it. A record from the actual prior
  installed v54 writer rejects under v55 with gameplay-mismatch; all three
  profile files retain bytes and nanosecond mtimes. No converter is added.

Focused formatting/Ruff, Python/JSON, CI YAML/embedded Python, Markdown targets,
provenance/pin scope, original inventory/architecture hash and diff checks pass.
Source HEAD/status and all 153 captured hashes remain unchanged. Existing CI
installed reader/composer drivers cover the new checks. Linux/GCC and Windows/MSVC
remain configured, not run. No retail assets or native execution were used.
Native visual/audio parity, OS-level IME usability, allocation fault injection,
retail playthrough and native animation speed options remain unverified or
unsupported.

**Next: M13c1 address picker**, recovering contact ordering, empty/toggle behavior
and recipient selection/reveal. File/attachment selection follows as M13c2.
M13/M14 and the migration remain active; remaining M10/M11/native and other-platform
acceptance stay separate.

## M13c1 composer address picker, 2026-11-06

Complete locally. To toggles a transient list of mission contacts. Default rows
preserve source order and duplicate values, move from the native anchor on
staggered deadlines, and select the captured recipient through a To-only reveal.
An empty list displays a passive No contacts row.

- Selected desktop.compose Lua owns ordering, empty/toggle behavior, durations
  and recipient intent. MailComposer captures contacts and stages effects until
  typed return. MailAddressBook owns prepared rows, scoped registrations and
  linear motion, using existing rendering/input services.
- Display framing is separate from raw contact values. Reopening refreshes the
  snapshot; existing rows retain their values if missions change. Custom policy
  can reorder/subset rows, change labels or replace/suppress selection through
  the same API. No default fallback occurs after provider errors.
- Per-field caption clocks preserve pending Subject/Body deadlines when To is
  replaced. Clear cancels text work while keeping the picker open. Pane retirement
  stores committed visible fields and removes owned rows, preserving unrelated
  or reused controls. No attachment change, dispatch or unsolicited save is added.
- [Evidence](docs/evidence/mail-address-book.md), [ten source inputs](docs/source-revisions/2026-11-06-mail-address-book.json)
  and [pack API](docs/CONTENT_PACKS.md#implemented-m13c1-address-picker) record native
  anchors and source adapters. Three new catalog IDs hold address presentation;
  the existing unavailable notice now describes only file selection. Native
  positions remain unclamped/unscrolled under the existing 256-contact state
  limit. Base 0.56.0/runtime v56 version hosts/export and policy; dependencies,
  toolchains, Lua numeric patches and saved fields/schema/wire versions stay fixed.
  Forty-two fixture/example files change only pins. The composer fixture also
  corrects its earlier wrong-result script to use valid Lua.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest commands use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug/Release builds pass with
  `cmake --build --preset PRESET --parallel N`, N=3/2. Sanitizer address-book/
  composer/reader/Desktop targets build with --parallel 2. Final incremental
  builds include the new contract's diagnostic context.
- Debug passes **8/8** with
  `ctest --preset dev --parallel 2 --output-on-failure -R '^(mail-address-book-contract|mail-composer-contract|mail-reader-contract|desktop-contract|base-catalog-contract|session-storage-contract|map-handoff-contract|field-captions-contract)$'`.
- Release passes **10/10** with
  `ctest --preset release --parallel 2 --output-on-failure -R '^(mail-address-book-contract|mail-composer-contract|mail-reader-contract|desktop-contract|base-catalog-contract|session-storage-contract|map-handoff-contract|field-captions-contract|window-lifecycle|behavior-lifecycle)$'`.
- Fatal ASan/UBSan passes **4/4** with
  `ctest --preset asan --parallel 2 --output-on-failure -R '^(mail-address-book-contract|mail-composer-contract|mail-reader-contract|desktop-contract)$'`.
  Commands set ASAN_OPTIONS=halt_on_error=1 and
  UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1.
- Authored checks cover geometry, duplicate/captured/refreshed order, intermediate
  movement, paused deadlines, empty/toggle behavior, recipient timing, sibling
  reply reveals, Clear/retirement, record round-trip and no unsolicited save.
  Selected custom ordering/labels/recipient/suppression, translated framing,
  staged failures and reused/foreign teardown pass. Wrong-result fixtures now
  return a value from valid Lua after staging, exercising typed-result rejection
  rather than a load-time syntax error.
- Release installs with
  `cmake --install build/release --prefix '/tmp/hacker élite M13c1 install'`.
  Installed --smoke-test passes outside the checkout on dummy/software and
  Cocoa/Metal with dummy audio. Release address-book/composer/reader/Desktop
  drivers pass with installed ICU/base on Cocoa/Metal. All 18 executable hashes,
  104 pack files, four additional files and three NOTICE copies match.
- Gameplay digest is
  0115270fc758a6ba14995e5244df1b1ed961919b9573f7a7860e48dda0bb79f1.
  Translation-only contributions retain it. A record from the actual prior
  installed v55 writer rejects under v56 with gameplay-mismatch; all three profile
  files retain bytes and nanosecond mtimes. No converter is added.

Focused formatting/Ruff, Python/JSON, CI YAML/embedded Python, Markdown targets,
provenance/pin scope, original inventory/architecture hash and diff checks pass.
Source HEAD/status and all 153 captured hashes remain unchanged. CI adds the
installed address-book driver. Linux/GCC and Windows/MSVC remain configured,
not run. No retail assets or native execution were used. Native visual/audio
parity, OS-level IME usability, allocation fault injection, retail playthrough
and native animation-speed options remain separate acceptance work.

**Next: M13c2 file/attachment picker**, recovering file order, empty/toggle behavior,
selection and retained attachment metadata. Sending/data transfer remain deferred.
M13/M14 and the migration remain active; remaining M10/M11/native and other-platform
acceptance stay separate.

## M13c2 composer file picker, 2026-11-06

Complete locally for the source-model attachment adapter. File toggles installed
rows in ascending memory-slot order, retaining duplicate titles/versions. Default
selection resolves the captured raw title against current inventory, retains the
lowest matching slot and stores visible committed fields. Empty lists show a
passive No files row. Sending and attached-data transfer remain unsupported.

- Selected desktop.compose Lua owns order, empty/toggle behavior, durations and
  attachment intent. MailComposer validates snapshots, phases, start slots and
  staged effects. MailPicker generalizes the adapted address view to share
  prepared text, scoped controls and linear motion. Both pickers coexist; Clear
  keeps them open and detaches. Retirement removes both. Pending reply reveals
  retain their deadlines; there is no unsolicited save.
- Custom providers can reorder/subset rows, change labels, suppress selection or
  choose another current file. Translated labels remain separate from raw titles.
  Failures after staging retain accepted controls/state without default fallback.
- Fresh DataBank recovery distinguishes sparse file indices from memory placement.
  Native scans file-array order and copies Data; the source model has only slots
  and metadata. Missing-title selection clears source metadata but native retains
  the previous copy. These are explicit acceptance gaps. Earlier native slot-order
  claims are corrected, including rechecked launcher callers, without changing
  launcher code. Native file identities/holes and copied attachments need later
  model work.
- [Evidence](docs/evidence/mail-files.md), [eleven source inputs](docs/source-revisions/2026-11-06-mail-files.json)
  and [pack API](docs/CONTENT_PACKS.md#implemented-m13c2-file-picker) record the
  mapping. Three new catalog IDs and choose_file extend desktop.compose. Base
  0.57.0/runtime v57 version the hosts/export and policy. Dependencies, toolchains,
  Lua numeric patches and saved fields/schema/wire versions stay fixed. Forty-four
  existing fixture/example files change only compatibility pins. The composer
  regression now expects a file picker rather than an unavailable notice.

Verification on Intel macOS 26.7.1, AppleClang 21.0.0; CMake/CTest commands use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug/Release builds pass with
  `cmake --build --preset PRESET --parallel N`, N=3/2. Focused sanitizer mail-files,
  address-book, composer, reader and Desktop targets build with --parallel 2.
  The final Debug file-picker target rebuild includes the boundary-case checks.
- Debug passes **9/9** with
  `ctest --preset dev --parallel 2 --output-on-failure -R '^(mail-files-contract|mail-address-book-contract|mail-composer-contract|mail-reader-contract|desktop-contract|base-catalog-contract|session-storage-contract|map-handoff-contract|field-captions-contract)$'`.
  The final `ctest --preset dev --output-on-failure -R '^mail-files-contract$'`
  rerun passes **1/1**, including 256-file and wrong-phase rejection checks.
- Release passes **11/11** with
  `ctest --preset release --parallel 2 --output-on-failure -R '^(mail-files-contract|mail-address-book-contract|mail-composer-contract|mail-reader-contract|desktop-contract|base-catalog-contract|session-storage-contract|map-handoff-contract|field-captions-contract|window-lifecycle|behavior-lifecycle)$'`.
- Fatal ASan/UBSan passes **5/5** with
  `ctest --preset asan --parallel 2 --output-on-failure -R '^(mail-files-contract|mail-address-book-contract|mail-composer-contract|mail-reader-contract|desktop-contract)$'`.
  Test environments set ASAN_OPTIONS=halt_on_error=1 and
  UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1.
- Authored checks cover slot/duplicate order, current/captured title lookup,
  intermediate/final movement, paused timing, empty/toggle behavior, both pickers,
  Clear/local/map teardown, metadata round-trip, visible reply prefixes and sibling
  deadlines. Custom order/selection/labels/suppression, translation-only identity,
  staged errors, typed-result/budget/phase failures and interior-slot rejection pass.
- Release installs with
  `cmake --install build/release --prefix '/tmp/hacker élite M13c2 install'`.
  Installed --smoke-test passes outside the checkout on dummy/software and
  Cocoa/Metal with dummy audio. Release file-picker/address-book/composer/reader/
  Desktop drivers pass with installed ICU/base on Cocoa/Metal. All 18 executable
  hashes, 105 pack files, four additional files and three NOTICE copies match.
- Gameplay digest is
  e73c3efe97825ee78f140070c6b3bdd0902d36155db93844c1f70df721d2aca5.
  Translation-only contributions retain it. A record from the actual prior
  installed v56 writer rejects under v57 with gameplay-mismatch; all three profile
  files retain bytes and nanosecond mtimes. No converter is added.

Focused formatting/Ruff, Python/JSON, CI YAML/embedded Python, Markdown targets,
provenance/pin scope, original inventory/architecture hash and diff checks pass.
Source HEAD/status and all 153 captured hashes remain unchanged. CI adds the
installed file-picker driver. Linux/GCC and Windows/MSVC remain configured,
not run. Ghidra reads are static; runtime checks use authored fixtures. Native
visual/audio parity, OS-level IME usability, allocation fault injection, retail
playthrough and native animation-speed options remain separate acceptance work.

**Next: M14a migration inventory and acceptance audit.** Map supported source
behaviors to owners/checks, review policy/string extraction and record remaining
native, audible and platform gates. Keep PLAN/PROGRESS until those gates and the
retirement requirements are satisfied. The migration remains active.

## M14a migration inventory and acceptance audit, 2026-11-06

Complete locally as an audit, not migration acceptance. The new
[durable record](docs/migration-result.md) maps source families, all 43 declared
base behaviors and their Lua/C++/contract/evidence owners. It accounts for all
486 English IDs in 27 disjoint families, with 305 actual pseudo entries and 181
English fallbacks. It records representation/integrity mechanisms that remain
in C++, raw-value/developer-text exceptions and unsupported mechanics.

- Current consumers use ContentSet::activate and the selected provider. All 43
  state schemas are null; persistent mission state and mission execution APIs
  remain planned. The audit distinguishes current directory-pack capabilities
  from the broader future content-pack design. No runtime/API/schema changes.
- The audit found an in-scope gap: source HUD mail/mission refresh requests
  newmail.wav for newly registered icons; standalone notification policy has no
  cue request. M10d6 is the next implementation slice. Existing source/native
  evidence identifies the contract, which needs fresh recovery before editing.
- Three current source mission-detail files are absent from baseline HEAD and
  the captured pending inventory. [The comparison](docs/source-revisions/2026-11-06-migration-audit.json)
  records them as post-baseline exclusions, not imports. Initial mission data
  and notifications are supported; detail/execute/abandon/reward work is excluded.
- Known native file-index/copied-attachment differences remain explicit source
  adapters. The engine-created-save alternative is implemented; native/legacy
  import and gameplay-version conversion remain unsupported. No source scope or
  acceptance gate is expanded or silently marked complete.

Checks on x86_64 macOS 26.7.1, AppleClang 21.0.0, at the unchanged v57 runtime:

- With `uv run --no-project --with cmake==3.28.4`,
  `ctest --preset release --show-only=json-v1` enumerates 138 configured tests.
  The full `ctest --preset release --parallel 2 --output-on-failure` passes
  **138/138**. This replaces reliance on selected earlier suites for the local
  Release snapshot. It does not prove native gameplay or another OS.
- Production catalog-probe --format checks every English key in en and en-xa,
  **972/972** calls, with string/integer/number samples matching declared
  arguments. Owner/provider, locale, context and fallback are checked; plain
  outputs match the selected entries. Counts are 433 plain/53 formatted in en,
  282 plain/23 formatted in en-xa, with 151 plain/30 formatted fallbacks. This
  does not prove every native literal, formatting value or translated pane fit.
- The existing M13c2 installation matches all 18 built executables and 105 source
  pack files. Installed Cocoa/Metal --smoke-test passes from /tmp with dummy
  audio. Installed pack-probe confirms unchanged gameplay digest
  e73c3efe97825ee78f140070c6b3bdd0902d36155db93844c1f70df721d2aca5.
  otool -L reports only system libraries/frameworks for the app. These are local
  macOS results, not minimum-OS/Apple-Silicon/Windows/Linux coverage.
- Registry/source/contract links, 27-family exact catalog partition, all Markdown
  targets, original inventory/architecture hash, JSON and diff checks pass.
  All 153 captured source hashes plus three consulted mission hashes retain
  their bytes; source HEAD/status remain unchanged. Tracked binary inputs are
  the eight authored test fonts. No new gameplay code, dependencies or tests.

README, architecture and the pack guide link the current record so dated earlier
slices are not mistaken for today's implemented boundary. PLAN names M10d6 and
the remaining acceptance/retirement slices. Linux/GCC and Windows/MSVC CI remain
configured, with no executed results or Git remote in this checkout. Native
visual/audio checks, physical/IME usability and content/distribution review remain
open. A green synthetic suite and complete string counts do not close them.

**Next: M10d6 notification arrival effects**, with fresh Ghidra recovery and
selected Lua requests through the shared audio output. Keep PLAN/PROGRESS until
required acceptance results and the final retirement slice are complete.

## M10d6 notification arrival cues, 2026-11-06

Complete locally. Newly registered mail/mission controls request the selected
arrival cue. Default desktop.notifications Lua chooses newmail.wav at exact
quarter sample gain. Retained/rebound controls, normal refresh and mission reflow
remain silent; restoring a Desktop registers fresh controls and requests cues.

- Fresh Ghidra recovery verifies missing-control branches in HUDInterface::Update
  and SgPlaySound's cache, one-shot and volume behavior. [Evidence](docs/evidence/notification-sounds.md),
  [seven source inputs](docs/source-revisions/2026-11-06-notification-sounds.json)
  and [pack API](docs/CONTENT_PACKS.md#implemented-m10d6-notification-arrival-sounds)
  distinguish native behavior, source timing and missing-key adapters. No native
  execution or annotations. The known Doctor path mismatch remains; exact-path
  MCP reads and imported/disk identity checks succeed.
- Selected arrive(kind,index,id) stages at most one cue per new control. C++
  preflights all rows/text/durations/calls and publishes controls/commands together.
  Its bounded 512-command queue supports both 256-entry lists without changing
  the shared scene queue's 16/64 limits. Invalid phases, paths, gain, results,
  budgets or full pending queues publish no partial refresh and never fall back.
- Prepared cues wait for successful GameSession publication/start. Frontend drains
  initial/restored Desktop commands before the next draw through shared playback.
  Failed boot-save completion keeps prepared cues for explicit retry; no arrival
  rerun occurs. Failure, cancellation and owner retirement discard undrained work.
  No world, clock, RNG or unsolicited save mutation is added.
- Base 0.58.0/runtime v58 version arrive, play_sound and the sound capability.
  Existing fixture/example compatibility pins advance. Notification replacements
  now require three transient exports and both notification capabilities. No new
  strings, dependencies, toolchains, Lua numeric patches or saved schema/wire.
- Adding the base's 65th feature exposed the old independent 64-entry manifest
  limit. That count restriction is removed; the finite known-feature whitelist,
  uniqueness, 32-byte names and 1 MiB manifest bound remain. The actual 65-feature
  base loads, and existing invalid-manifest checks retain their rejection paths.

Checks on x86_64 macOS 26.7.1, AppleClang 21.0.0; CMake/CTest commands use
`uv run --no-project --with cmake==3.28.4`:

- Full Debug/Release builds pass with
  `cmake --build --preset PRESET --parallel N`, N=3/2. The final Debug build
  includes updated legacy harnesses; focused sanitizer targets and the app build
  with --parallel 2.
- Debug passes **4/4** with
  `ctest --preset dev --parallel 2 --output-on-failure -R '^(notification-sounds-contract|hud-notifications-contract|desktop-contract|gateway-sounds-contract)$'`.
- Full Release `ctest --preset release --parallel 2 --output-on-failure` passes
  **130/139** initially. Nine legacy component harnesses expected silent Desktop
  entry. They now share a helper that checks/consumes the native startup cues
  before inspecting pane/map/dialler commands; gateway checks expect two cues
  after completion retry and restoration. After rebuilding the eight affected
  executables, `ctest --preset release --parallel 2 --output-on-failure --rerun-failed`
  passes **9/9**. All current contracts are covered and relevant failures resolved;
  this is combined coverage, not a single 139/139 invocation. No production code
  changes between that full run and the harness rerun.
- Fatal ASan/UBSan passes **4/4** with the same four-name expression under
  `ctest --preset asan --parallel 2 --output-on-failure`. Environments use
  ASAN_OPTIONS=halt_on_error=1 and UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1.
- Authored checks cover empty/initial/paused/later arrivals, captured identity/order,
  silent retained/rebound/reflowed rows, missing-control recreation, 512-row bursts,
  pending overflow, custom/silent providers, preflight/phase/type/gain/path/budget
  failures, cancellation/reset and unchanged storage. Two quarter-gain commands
  reach the shared executor and sum to the expected dummy-device PCM. Real
  Frontend save failure/retry and restoration check service and voice counts.
- Release installs with
  `cmake --install build/release --prefix '/tmp/hacker élite M10d6 install'`.
  Installed --smoke-test passes from /tmp on dummy/software and Cocoa/Metal with
  dummy audio. Notification/HUD/gateway/Desktop drivers pass on Cocoa/Metal with
  installed ICU/base, including installed application startup/close with selected
  packs. All 18 executable hashes, 106 pack files, four additional files and three
  NOTICE copies match.
- Resolved gameplay digest is
  32c69c6b7b91b3c8437a33a55f837450ed7b378c3f48a6017ebabb0551116905.
  An actual record from the prior installed v57 writer rejects under v58 with
  gameplay-mismatch; all three profile files retain bytes and nanosecond mtimes.
  No converter. Catalog files are unchanged and translation-only identity checks
  remain covered by the full Release run.

Formatting/Ruff, Python/JSON, CI YAML/embedded Python, Markdown targets, provenance/
compatibility-pin scope, immutable inventory/architecture hash and diff checks
pass. Source HEAD/status and all 153 captured hashes remain unchanged. CI adds
the installed notification-sound driver; Linux/GCC and Windows/MSVC are configured,
not executed. The acceptance inventory now records the closed cue gap and current
v58 contract, while preserving M14a's scoped v57 results. Physical/audible output,
native runtime/raster parity, allocation fault injection and other-platform
execution remain separate acceptance work.

**Next: M14b installed/runtime/platform acceptance.** Reconcile remaining source
consumers, record scoped retail/localization/audible results and obtain actual
target-platform build/install/runtime evidence. Keep PLAN/PROGRESS until required
gates and the final retirement slice are complete.

## M14b1 Linux/GCC build and installed execution, 2026-11-06

Complete for the local x86_64 Linux scope. [Execution record](docs/evidence/linux-build.md)
identifies Ubuntu 24.04.5/glibc 2.39 on Docker Desktop's Linux VM, GCC 12.4,
CMake 3.28.4, Ninja 1.13.2, Python 3.12.3 and the pinned Ubuntu image. Hosted CI
and Windows/MSVC remain unexecuted; M14b and retirement are still open.

- GCC exposed MikMod's missing glibc random declaration under strict C11.
  A private Linux _DEFAULT_SOURCE definition fixes it without changing the
  source pin, patches, warning checks or C standard. The Links harness gains its
  required algorithm header. No game-policy, catalog, Lua or save-schema changes.
- The first Linux SDL configuration enabled only disk/dummy audio. CI/setup now
  install ALSA/PulseAudio headers, pkg-config and Xvfb/Xauth. Configure confirms
  dynamic ALSA/PulseAudio and X11/Wayland backends. CI runs two contracts at a
  time, allows 60 minutes overall and adds a bounded X11 window/help check.
- lua.org timed out. After canceling the stalled downloader, the existing Lua
  5.5.1 archive was reused only after its SHA-256 matched the pinned value.
  Other archives downloaded in Linux; all existing source/patch checks remain.

Checks use /opt/he-tools/bin on PATH in the Linux source archive at /work:

- `CC=gcc-12 CXX=g++-12 cmake --preset dev` and
  `cmake --build --preset dev --parallel 2` pass after both compile fixes.
- `ctest --preset dev --parallel 2 --output-on-failure` passes **139/139** in
  one run, 399.74 seconds. Tests run as ubuntu/uid 1000; profile discovery,
  onboarding and retirement permission checks have no skipped cases. Video/audio
  are dummy and rendering is software. These are synthetic contract results.
- `cmake --install build/dev --prefix '/tmp/hacker élite M14b Linux install'`
  passes. The complete installed-content Python block from the current CI
  workflow passes from /tmp using installed ICU/base and dummy/software/audio.
  This is local execution of that block, not a hosted job result.
- The new Xvfb step's installed shell and help driver pass; the latter runs
  3 tests including default/custom/pseudo and rejected providers. Its existing
  frame/cancellation contract passes with `Video: x11; renderer: software`.
- All 18 installed executables match the build; all 174 installed files match
  the manifest and expected bytes, including base/examples, added provenance,
  ICU, both NOTICE copies and 21 project/dependency notices.
- A separate clean Ubuntu container receives only those verified installed files
  and authored runtime fixtures. It has no Python, CMake, compiler or source tree.
  Shell and base/custom/pseudo/custom-pseudo login-help-exit runs pass from /tmp
  with dummy/software/audio and explicit existing state directories. Application
  ldd output contains only system loader/C/C++/math/GCC runtime dependencies.
- Installed Linux/macOS v58 probes resolve the unchanged gameplay digest
  32c69c6b7b91b3c8437a33a55f837450ed7b378c3f48a6017ebabb0551116905.
  With seed 12345 and the authored mask/checkpoint, both writers emit identical
  generation-1 bytes. Linux loads the macOS record read-only, macOS loads Linux
  generation 2 read-only, and Linux loads macOS generation 3. Checkpoints stay fixed.
- `cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON` passes; the following
  `cmake --build --preset dev --parallel 2` reports no work. No broad test repeat.

clang-format 21.1.8, CI YAML/embedded Python, Markdown targets and diff checks
pass. All 616 tracked build/test/content input hashes match the Linux build.
Original HEAD/status and 153 captured source hashes remain unchanged. The native
architecture/source inventory and all base/example content bytes stay fixed.
No retail files, personal data, native execution or Ghidra changes are involved.

Logs/input hashes are preserved under /tmp/he-m14b-*. The temporary Linux build
container/volume was removed after verification; the checked installed copy stays
in the stopped he-m14b-runtime container. Other Docker containers/volumes were
left alone. Rebuild the Linux source archive to repeat its compilation/tests.

Physical input/IME/audio, Wayland/GPU, retail/native comparison, other Linux
distributions/architectures, minimum-version combinations and actual hosted/
Windows jobs remain open. **Next: remaining M14b runtime/platform acceptance**,
starting with scoped retail/native checks and Windows/MSVC runner access.
Keep PLAN/PROGRESS until required gates and the final retirement slice are complete.

## M14b2 retail login/help/Exit comparison, 2026-11-06

Complete for the initial-screen scope. [Evidence](docs/evidence/retail-login.md)
and [metadata](docs/evidence/retail-login.json) identify native/program/library,
archive/font/capture hashes, backends, observations and remaining gates. No game
code, dependency pin, rule, catalog, host API or save schema changes. Base 0.58.0,
runtime v58 and the gameplay digest stay fixed.

- Fresh read-only Ghidra metadata, Program Information and PID 9614's Uplink.rep
  handles verify /Users/alex/Uplink.gpr and /Linux/uplink.bin.x86. Imported/disk
  SHA-256 agree; analysis is complete and revision 1792877132011:770c9b27:3 stays
  unsaved=false. Doctor retains the known basename/path mismatch. Startup/mode,
  login and field-color functions are re-read; no annotation/repair is performed.
- The exact native 32-bit 1.55 binary runs with its bundled libraries in a fresh
  Ubuntu container. A private game copy and isolated HOME preserve original data.
  Its -v check reports 1.55. The documented native flags force windowed 1024x768,
  version 155 and game_firsttime off; Xvfb advertises that same resolution.
  Dummy audio and software GL avoid claims about physical playback/GPU behavior.
- The settled native OpenGL and installed X11/software English frames compare
  all 786432 RGB pixels. Exactly 4380 differ: green is 178 versus 179 in the two
  146x15 empty field fills. Every other pixel matches. Fresh SetColour confirms
  float-to-OpenGL input; the existing source-derived RGBA8 packing remains intact.
  Each real X11 Exit click at (976,568) ends its process with status 0.
- Four installed X11/software cases pass with Linux or macOS retail datasets,
  each in English/en-xa. Pseudo uses the retail primary font
  plus explicit DejaVu Sans fallback; retained logo/icon pixels match English.
  Seven-second English and ten-second pseudo captures allow the default
  50-ms-per-grapheme help to complete. Window lookup resolves the current mapped
  caption/PID after startup instead of retaining an early transient X11 ID.
- The installed macOS Release application still hashes identically to the built
  artifact. All four --smoke-test --login cases also pass from /tmp on x86_64
  macOS 26.7.1 with SDL cocoa/metal/dummy, explicit empty profiles/retired/settings,
  --startup login, and --world-map original for macOS resources. en-xa additionally
  selects --localized and the same fallback font bytes. All eight recorded
  standalone cases leave state directories empty.

All 41 captured original retail inputs retain bytes and nanosecond mtimes. Source
HEAD/status and all 153 captured source hashes remain unchanged. No proprietary
data or images are tracked; logs/captures/private copies remain under /tmp and
the disposable container. JSON/metadata, Markdown/provenance and diff checks
cover the documentation update; no dummy test suite or broad rebuild is needed.
The he-m14b2-comparison container is stopped, retaining only this work's private
inputs, installed binaries and capture helpers for the next retail flow check.

These results cover initial login, help, localized presentation and Exit only.
Native macOS/Windows execution, full installed retail onboarding/Desktop flow,
physical/IME input, audible output and hosted/Windows builds remain open.
**Next: M14b3 installed retail onboarding -> boot -> Desktop -> restore**, using
default content and isolated profiles for each resource variant. Keep PLAN/
PROGRESS until the required gates and final retirement slice are complete.

## M14b3 installed retail onboarding and restore, 2026-11-06

Complete for the supported flow on Linux. [Evidence](docs/evidence/retail-onboarding.md)
and [metadata](docs/evidence/retail-onboarding.json) record the installed binary,
archive references, commands, record/capture hashes and comparison scope. No
production code, dependency, script, catalog, host API or save schema changes.
Base 0.58.0, runtime v58 and the gameplay digest remain unchanged.

- The installed Ubuntu/GCC build runs from /tmp on Xvfb 1024x768x24 with
  SDL x11/software/dummy. Xdotool sends actual X11 events through the application
  loop. Linux/DEFCON and macOS/ordinary resources use separate disposable
  active/retired/settings directories and reference English. The complete
  installed base pack's 110 files match checkout inputs, including notices and
  provenance. No custom/fast providers, direct frontend calls or probe-generated
  profiles replace the default UI path.
- New User completes default connection/About/menu/membership, registration,
  London selection, gateway explanation/connection and boot. Captures show the
  correct map, started page and five Links rows after declining the unsupported
  tutorial. Read-only session-storage-probe --load reports boot_complete=true,
  gateway index 0, six hosts, five links, one message and one mission for each.
  The ordinary-layout run also verifies that registration alone writes no record.
- F12 saves and quits both initial runs with status 0. Each fresh process uses
  the same installed/default-content arguments and credentials to reach the
  welcome-back page and Links without replaying boot. All active record hashes,
  sizes and nanosecond mtimes remain unchanged until the explicit exit save.
  The second F12 exits with status 0, advancing generation 3 to 4. Every inspected
  world field matches except generation, clock and storage metadata; random
  states remain 2460980477 and 543289326. Each date advances four seconds and
  age stays 21. Logs are empty and retired directories remain empty.
- Source HEAD/status and all 153 captured source hashes remain unchanged. All
  41 original retail input hashes/sizes/nanosecond mtimes remain unchanged.
  JSON consistency, local Markdown links, complete/staged diff and whitespace
  checks cover the evidence update. No broad rebuild or dummy test is added to
  this verification-only slice. Private data/captures/helpers remain under /tmp
  and in the stopped owned he-m14b2-comparison container.

The macOS resource journey ran on Linux, not Cocoa. These checks establish no
native full-flow comparison, localized full journey, physical/IME input, audible
output, Windows/MSVC or hosted-CI result. Unsupported native saves, tutorial,
tasks, missions, full simulation and mail sending stay unsupported.
**Next: M14b4 installed retail Desktop navigation/inspection**, covering map,
connections, bank, hardware/status/software and mail with isolated profiles.
The remaining runtime/platform gates keep M14 and the migration goal active;
PLAN/PROGRESS remain in use.

## M14b4 installed retail Desktop navigation, 2026-11-06

Complete for the named reference-English paths on Linux. [Evidence](docs/evidence/retail-desktop.md)
and [metadata](docs/evidence/retail-desktop.json) record commands, capture hashes,
observations and persistence comparisons. No production code, script, catalog,
dependency, host API or save schema changes; base 0.58.0/runtime v58 stay fixed.

- Installed x11/software/dummy runs from /tmp on Xvfb 1024x768x24 use the
  unmodified default pack and copies of each M14b3 case's writable directories.
  Linux/DEFCON and macOS/ordinary resources remain distinct. Xdotool drives the
  real event loop, with default timing and no probe-created records.
- Both cases render hardware/layout, 24-Gq memory with the expected software
  slots, ratings/status and software categories/files. File Copier reports
  execution unavailable. Expanded-map zoom, append/Save/Reset/Load and Connect
  reach public-server About/menu; disconnect returns to gateway Links. Finance
  dials the current account, whose owner/number, 3000 balance/loan and 20% APR
  match the model. Loans, Test Machine and mail Send show explicit unavailable
  notices. The public-server quick link also connects successfully.
- Welcome mail opens with its headers/body/links and disposable credentials.
  Reply prefills the composer. Address/file pickers select internal@Uplink.net
  and File_Copier slot 14. Editing, unavailable Send, local-pane replacement and
  F12 retain the exact synthetic draft/attachment. A fresh process restores it;
  HUD logoff saves it and returns to login. Login again, Delete removes the
  welcome message/notification, then F12 saves and exits. All four processes
  exit with status 0 and both cases' navigation/restore logs are empty.
- Independent read-only probes compare navigation, logoff and final records.
  The draft and saved public-server route persist; only Delete removes mail.
  Every inspected field except generation, clock, storage, saved route, draft
  and messages equals the M14b3 baseline. Linux generations are 4/21/22/23;
  ordinary-resource generations are 4/7/8/9. Default autosaves run during the
  navigation check. Checkpoint bytes/mtimes and original M14b3 records stay fixed.
- All 110 installed pack files match checkout inputs, and installed executable/
  probe/ICU hashes match M14b3. Source HEAD/status and all 153 captured hashes
  remain unchanged, as do 41 original retail hashes/sizes/nanosecond mtimes.
  JSON consistency, local Markdown targets, complete/staged diff and whitespace
  checks cover this evidence update. No broad rebuild or dummy test is added.
  Private assets/captures/records/helpers remain outside Git; the owned
  comparison container is stopped after verification.

These are Linux execution results for both datasets, not Cocoa/Windows or native
full-flow/raster/timing parity. Arbitrary worlds/routes, failure recovery,
physical/IME input, audible output and unsupported gameplay remain separate.
**Next: the queued Lua/gameplay ownership review**, after this checkpoint and
before further acceptance work. The next runtime check remains M14b5 installed
en-xa onboarding/Desktop with localized layout and explicit fallback fonts.
M14, the migration goal and PLAN/PROGRESS stay active until the ownership work,
remaining acceptance gates and retirement slice are complete.

## L0 Lua/gameplay ownership decision, 2026-11-06

Complete for the inventory and reusable working agreement. The queued user
decision requires game rules/updates in Lua and UI/UX flow/mechanisms in C++.
[The audit](docs/script-boundary.md) classifies every current behavior/host
surface, names its C++ destination and defines the required recurring custom
gameplay/save/reload/UI acceptance. This does not claim an implementation change.

- Read all 43 manifest-declared Lua modules, their current binding owners and
  the relevant model/identity/storage contracts. Four behaviors remain game
  rules/data: starting date, gateway coordinates, initialization and clock.
  Thirty-seven are C++ controllers/services. Two are mixed: bank-account APR
  thresholds and protected-InterNIC deletion permission must stay game rules
  when their UI flow moves to C++. Read-only formatting, slot diagrams, catalog
  labels, polling, navigation and UI audio belong to C++.
- Architecture, AGENTS, pack guidance, plan, README and acceptance now distinguish
  the current v58 surface from the target. Local Ghidra/slice skills apply the
  same classification and reject new UX Lua APIs. The queue note is adopted
  into tracked guidance with its remaining implementation status explicit.
- L1 retires UX APIs/controllers in narrow slices; L2 splits the mixed rules.
  Each removal updates manifest/features, runtime/base identity, save rejection,
  catalog authority, examples/install/docs and relevant checks together. Old
  files remain untouched without a separately tested converter. UI-only
  customization, one-time initialization and a changed clock increment do not
  satisfy the recurring-gameplay gate.
- L3 requires a real Ghidra-backed recurring contract, required dispatch and
  persisted scheduling/provider state, default/custom provider checks and
  deterministic uninterrupted versus save/restart results through unchanged
  C++ UI. Required provider state cannot be hidden in Lua locals or discarded;
  current records still reject non-null provider schemas. L4 rechecks the
  corrected runtime and keeps the existing platform/localization/audible gates.

Validation covers exact manifest/classification coverage, referenced source and
1389 local Markdown targets, 606 unchanged runtime/content/build/test/license
inputs, source HEAD/status and all 153 captured source hashes, and complete/
staged diff/whitespace checks.
No dummy tests, rebuild, native execution or fresh Ghidra claim are needed for
this documentation-only decision. Base 0.58.0/runtime v58, gameplay digest,
manifest/schema and default/custom behavior remain unchanged.

**Next: L1a C++ login.help**, preserving default cadence, localization and
cancellation while retiring its UX provider/host and updating compatibility and
affected fixtures/examples/install checks. The full correction and migration
remain active; original M14 results retain their revision-specific scope.

## L1a C++ login help, 2026-11-06

LoginHelp now takes catalogs/fonts and owns CatalogLogin/CaptionReveal as values.
C++ selects `org.hackerelite.base:login.help.body` and applies the existing
50-ms-per-grapheme adapter to native byte timing. Empty translations create no
animation. Failed preparation retains the previous screen; cancellation keeps
the current prefix. No other controller or game rule moves in this slice.

The login.help behavior, login-help-v1 host and base/example Lua modules are
removed. The help example is catalog-only version 2.0.0 with English/French
contributions. Quiet fixtures use an explicit empty translation. Existing
fixture/example dependencies now select base 0.59.0. Runtime v59 versions the
removed VM capability; 42 behaviors/modules remain. Catalog IDs, translation
resolution, save wire formats and schemas are unchanged.

[Evidence](docs/evidence/cpp-login-help.md) records fresh read-only Ghidra checks
of the exact Linux program, Create/default strlen*50 caption/Remove anchors,
source mappings and limits. The original source inventory stays fixed. Source
HEAD/status and all 153 captured hashes are unchanged; no source code is imported.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- Disconnected Debug configure and full build pass with pinned CMake 3.28.4:
  `uv run --no-project --with cmake==3.28.4 cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON`
  and `uv run --no-project --with cmake==3.28.4 cmake --build --preset dev`.
  The final `login-help-contract` target rebuild also passes after retaining its
  invalid-prefix check; production code is unchanged during the CTest run.
- `SDL_AUDIO_DRIVER=dummy uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure`
  completes with 135/139 passing and four timeouts. `pmset -g log` confirms
  clamshell/maintenance sleep from about 20:17 to 22:24 across those deadlines.
  `caffeinate -i uv run --no-project --with cmake==3.28.4 ctest --preset dev --rerun-failed --parallel 1 --output-on-failure`
  passes all four in 55.61 seconds: hud-header-contract, world-map-viewport-contract,
  session-opening-probe and game-date-probe. Existing limits and code are unchanged
  between runs. This is combined coverage, not a single 139/139 invocation.
- `SDL_AUDIO_DRIVER=dummy python3 tests/login_help.py build/dev/hacker-elite.app/Contents/MacOS/hacker-elite build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --contract build/dev/login-help-contract --native`
  passes with Cocoa/Metal. It checks 50/51-ms onset, 6100-ms completion and
  reference pixels; whole-grapheme/baseline/invalid-prefix handling; failed
  preparation, empty text, cancellation and translation-only gameplay identity.
- Fresh install passes with
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1a install'`.
  All 114 installed base/help-example files match the CMake inputs, including
  added notices/provenance. Retired Lua modules are absent. CMake does not prune
  obsolete files from older prefixes; this check uses a fresh prefix.
- `SDL_AUDIO_DRIVER=dummy SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software python3 tests/login_help.py '/tmp/hacker élite L1a install/hacker-elite.app/Contents/MacOS/hacker-elite' '/tmp/hacker élite L1a install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1a install/share/hacker-elite/packs/org.hackerelite.base' --example '/tmp/hacker élite L1a install/share/hacker-elite/examples/packs/org.example.help'`
  passes all four driver tests: default/translated/pseudo startup/close, example
  English/French, required live assets and retired feature/target rejection.
  These checks use isolated state paths and synthetic assets.
- Read-only v58 compatibility checks use copied generation-4 records from the
  actual earlier installed Linux/macOS UI runs. The retained v58 installed probe
  loads both. The new v59 session-storage probe rejects both with
  `Session storage: record (gameplay-mismatch)`; all copied file bytes and
  nanosecond mtimes remain unchanged. No converter or state discard is added.
- Python fixtures and content/provenance JSON parse. Immutable source-manifest
  fields and the current Uplink architecture hash match. All 2456 checked local
  Markdown targets exist. The complete diff, including new files, and staged
  whitespace/content checks pass before the commit.

The selected base gameplay SHA-256 is
`e3379887319199d12a8f0df171bc3c2833995efb492446cbd439dbb0d79fc89c`.
`build/dev/hacker-elite-pack-probe --selection packs/org.hackerelite.base --icu build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat`
confirms 42 providers and no login.help target. Translation-only additions keep
that identity; v58 checkpoints/sessions require their earlier runtime/content.

Linux/GCC and Windows/MSVC CI include the updated installed-example checks but
are not executed for v59 here. Earlier Linux v58 results remain historical.
No native executable playthrough, full localized journey, physical input/audio,
Apple Silicon or hosted-CI result is claimed. Remaining UX providers and the
recurring custom-gameplay/save/reload proof stay open.

Next: **L1b login.exit**, preserving native close/cancellation/error behavior
while retiring that UX provider and updating affected examples, fixtures and
compatibility. Keep the broader ownership correction and migration active.

## L1b1 C++ login Exit, 2026-11-06

LoginExit now takes only ButtonManager. Both existing icon/label releases set
one C++ close flag. The native repeated-close guard remains; cancel/destruction
makes retained weak callbacks inert, and stale teardown cannot remove a newer
binding. Missing-control preflight preserves existing callbacks. Main still
stops dispatch before the next queued event and releases owners through RAII.
Frontend's session save-before-exit, audio teardown and other UI owners remain.

Removed login.exit, login-exit-v1, the reminder example/install-license rule and
the frontend script-error branch. Keep the label/tooltip catalog IDs and shared
action-failure strings used by other controllers. Base 0.60.0/runtime v60 version
the removal; 41 behaviors/modules remain. Remaining fixtures/examples update only
their exact base dependency unless they exercise the retired Exit API. No save
wire/schema change, converter or gameplay rule is introduced.

[Evidence](docs/evidence/cpp-login-exit.md) records fresh exact-program Ghidra
Create/ExitGameClick/App::Close reads and the C++ mapping. All original Exit
reference inputs match their recovery revision; source HEAD/status and all 153
captured hashes remain unchanged. No ScummVM code is imported.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- Disconnected configure passes:
  `uv run --no-project --with cmake==3.28.4 cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON`.
  Full Debug build passes:
  `caffeinate -i uv run --no-project --with cmake==3.28.4 cmake --build --preset dev`.
- `caffeinate -i uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(login-(exit|help|screen|actions|loading|retirement|roster|restore)-(contract|window)|session-(exit|opening|record|storage)-(contract|probe)|startup-routing-contract|behavior-selection|catalog-selection|gameplay-pack-probe|message-contract|base-catalog-probe|app-lifecycle)$'`
  passes 26/26 in 173.29 seconds. This is the focused run, not a fresh complete
  139-test result. It covers Exit, shared login owners/callbacks, provider/catalog
  selection, messages, session records/restoration and save-before-exit.
- `SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/login_exit.py build/dev/hacker-elite.app/Contents/MacOS/hacker-elite build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --native`
  passes all three tests with video/render overrides cleared. They check queued
  termination, isolated empty state directories, English/pseudo/French catalogs
  and retired feature/target rejection. A competing help contribution in the
  initial negative fixture is removed so it reaches the intended target check.
- `SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/login_help.py build/dev/hacker-elite.app/Contents/MacOS/hacker-elite build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --contract build/dev/login-help-contract --native`
  passes with Cocoa/Metal, preserving the existing native timing/Unicode/frame
  and translation-only identity contracts under the new selection.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1b1 install'`.
  All 125 installed base/example files match their CMake inputs and added
  licenses/provenance. The retired module and entire reminder pack are absent.
  A fresh prefix matters because CMake does not prune an older installation.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/login_exit.py '/tmp/hacker élite L1b1 install/hacker-elite.app/Contents/MacOS/hacker-elite' '/tmp/hacker élite L1b1 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1b1 install/share/hacker-elite/packs/org.hackerelite.base'`
  passes the same three application tests with installed inputs.
- The retained installed v59 storage probe creates and reloads a generation-1
  session from independent synthetic checkpoint/mask fixtures. The v60 probe
  rejects its load with `Session storage: record (gameplay-mismatch)`; every
  copied file byte and nanosecond mtime is preserved. No fallback creation or
  identity rewrite occurs.
- Python/content/provenance syntax, local Markdown links, immutable source
  inventory/current architecture hash and complete/staged diff checks pass.

`build/dev/hacker-elite-pack-probe --selection packs/org.hackerelite.base --icu build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat`
reports 41 providers, without login.exit or login.help. Current gameplay SHA-256:
`23aac3bba6926da4261b8e2c9c050d7d7cebab0681e2fdad4e6d9dbb65c56ee6`.
v59 records require their earlier runtime/content. Catalog-only changes remain
compatible with the new identity.

Public tests use synthetic assets. Linux/GCC, Windows/MSVC and hosted CI include
the updated installed-content check but are not executed for v60 here. Full
native/retail/localized flow, physical/audible acceptance and recurring custom
gameplay/save/reload remain separate gates. The broader plan stays active.

Next: **L1b2 LoginActions navigation**, moving Name-only Proceed, New User and
explicit unavailable Options into C++ while preserving selected game initialization.


## L1b2 C++ login navigation, 2026-11-06

LoginActions now takes CatalogSet and owns Proceed, New User and Options requests
in C++. Proceed snapshots valid full UTF-8 Name and ignores Code; Return shares
that binding under a message box. New User clears tooltip; Options leaves fields/
tooltip unchanged and remains explicitly unavailable. Pending-slot replacement,
consumption, cancellation, weak callbacks and prior-owner retention stay intact.
Invalid Name preserves an earlier request, disables only Proceed and gets fixed
catalog feedback. Frontend logs no entered text or technical error detail.

Retired login.proceed/login.new-user/login.options, login-navigation-v1 and their
request/message VM hosts. Removed only their interception fixtures, including the
two initial-loading cases that suppressed or failed New User before entry.
Default entry/timing and loading-provider failure rollback remain checked.
Field-caption/loading callers now pass catalogs; the caption harness explicitly
includes ContentSet after losing its former transitive include. Other fixture/
example changes are exact base dependency updates. Shared catalog IDs, loading,
onboarding/music and selected game initialization retain their owners.

Base 0.61.0/runtime v61 version the removal; 38 behaviors/modules remain. No save
wire/schema change, converter or new game policy is introduced.
[Evidence](docs/evidence/cpp-login-navigation.md) records fresh exact-program
Ghidra Create/Return/Proceed/NewGame/Options reads, UTF-8 adaptation and source
mapping. The original navigation reference inputs, source HEAD/status and all
153 captured hashes remain unchanged. No source implementation is imported.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- Disconnected configure passes:
  `uv run --no-project --with cmake==3.28.4 cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON`.
  Full final Debug build passes:
  `caffeinate -i uv run --no-project --with cmake==3.28.4 cmake --build --preset dev`.
  The initial missing ContentSet include in field-captions-contract is resolved.
- `caffeinate -i uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(login-(actions|screen|help|exit|loading|retirement|roster|restore)-(contract|window)|initial-loading-(contract|window)|field-captions-contract|configured-input-contract|session-(exit|opening|record|storage)-(contract|probe)|startup-routing-contract|behavior-selection|catalog-selection|gameplay-pack-probe|message-contract|base-catalog-probe)$'`
  passes 30/30 in 194.34 seconds. These are focused login/field-input/loading,
  provider/catalog and session regression checks, not a full 139-test run.
- `SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/login_actions.py build/dev/login-actions-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --native`
  passes with Cocoa/Metal. It checks owned full/empty/Unicode Name, ignored Code,
  pending/error behavior, weak lifetime, catalog-preparation failure, invalid
  UTF-8/NUL and queued mouse/Return under a box. English/pseudo Options feedback
  renders; the retired capability and all three replacement targets reject.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1b2 install'`.
  All 122 installed pack/example files match CMake inputs, including added
  licenses/provenance. The three retired navigation modules are absent. A fresh
  prefix avoids obsolete files that CMake does not prune from older installs.
- `SDL_AUDIO_DRIVER=dummy SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software caffeinate -i python3 tests/login_actions.py build/dev/login-actions-contract '/tmp/hacker élite L1b2 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1b2 install/share/hacker-elite/packs/org.hackerelite.base'`
  passes the navigation contract with installed inputs.
- `SDL_AUDIO_DRIVER=dummy SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software caffeinate -i python3 tests/initial_loading.py '/tmp/hacker élite L1b2 install/hacker-elite.app/Contents/MacOS/hacker-elite' '/tmp/hacker élite L1b2 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1b2 install/share/hacker-elite/packs/org.hackerelite.base' --contract build/dev/initial-loading-contract`
  passes default Frontend New User/loading/timing and failure rollback with
  installed inputs. The three expected loading-provider initialization errors
  belong to its negative cases. No navigation-suppression provider remains.
- `SDL_AUDIO_DRIVER=dummy SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software caffeinate -i python3 tests/login_exit.py '/tmp/hacker élite L1b2 install/hacker-elite.app/Contents/MacOS/hacker-elite' '/tmp/hacker élite L1b2 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1b2 install/share/hacker-elite/packs/org.hackerelite.base'`
  passes all three installed-app startup/close, localization and retired-Exit
  checks through the new LoginScreen constructor.
- A retained installed v60 writer/reader creates and reloads a generation-1
  session from independent checkpoint/mask fixtures. The v61 storage probe rejects
  it with `Session storage: record (gameplay-mismatch)`. Every file byte and
  nanosecond mtime remains unchanged; no fallback initialization occurs.
- Python/content/provenance and CI Python syntax, local Markdown links, immutable
  source inventory/current architecture hash and complete/staged diff checks pass.

`build/dev/hacker-elite-pack-probe --selection packs/org.hackerelite.base --icu build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat`
reports 38 providers, without the five retired help/Exit/navigation targets.
Current gameplay SHA-256:
`b76bea1c266a2f22780c5573ef162ca19cc9a518342eed774630919bc6a4ab62`.
v60 records require their earlier runtime/content. Catalog-only changes remain
compatible with the new selection.

Checks use synthetic assets. Linux/GCC, Windows/MSVC and hosted CI are configured
with the installed-module assertions but are not executed for v61 here. Native
interactive/full-retail/localized journeys, physical input/audio and the recurring
custom-gameplay/save/reload requirement remain open. The broader plan stays active.

Next: **L1b3 login.select-agent**, moving roster selection into C++ while
preserving row/Name lookup, field animation, masking, cancellation and feedback.

## L1b3 C++ roster selection, 2026-11-06

LoginRoster now takes CatalogSet and owns current-row-caption selection in C++.
Name and the fixed masked PASSWORD filler use the existing guarded animation at
50 ms per grapheme. Selection reads no profile contents and does not authenticate.
Rows, geometry, rendering, Unicode validation, tooltip and fixed catalog feedback
retain their existing owners. Refresh preserves an accepted animation. Invalid
selection preserves it too, disables later selection and reports fixed feedback.
Cancel/destruction stops animation and removes only owned rows.

Retired login.select-agent, login-roster-v1, its animate_fields/show_message VM
hosts, Lua module and custom roster example, including its install-only license
rule. Frontend logs a fixed roster failure without provider/name/detail. Retained
C++ row/input/frame contracts now directly check selection, refresh, invalid
caption, lifetime and cancellation; interception fixtures are removed. Retirement
still uses its own selected provider and includes ContentSet explicitly. The 41
other test fixture files change only their exact base dependency; the two remaining
example manifests also follow the new base version.

Base 0.62.0/runtime v62 version the removal; 37 behaviors/modules remain. No saved
schema/wire change, converter or new game policy is introduced.
[Evidence](docs/evidence/cpp-login-roster.md) records fresh exact-program Ghidra
row/selection/drawing/masking/default-cadence reads. PASSWORD is masked filler,
not visible prose; catalogs retain player-visible text. Original source HEAD/
status and all 153 captured hashes remain unchanged. The source comparison and
architecture-import hash are updated without replacing the original inventory.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- Disconnected configure passes:
  `uv run --no-project --with cmake==3.28.4 cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON`.
  Full Debug build passes:
  `caffeinate -i uv run --no-project --with cmake==3.28.4 cmake --build --preset dev`.
- `caffeinate -i uv run --no-project --with cmake==3.28.4 ctest --preset dev --output-on-failure -R '^(login-(actions|screen|help|exit|loading|retirement|roster|restore)-(contract|window)|initial-loading-(contract|window)|field-captions-contract|configured-input-contract|session-(exit|opening|record|storage)-(contract|probe)|startup-routing-contract|behavior-selection|catalog-selection|gameplay-pack-probe|message-contract|base-catalog-probe)$'`
  passes 30/30 in 330.51 seconds. These are focused login/loading/input,
  provider/catalog and session regressions, not a full 139-test run.
- `SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/login_roster.py build/dev/hacker-elite.app/Contents/MacOS/hacker-elite build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --contract build/dev/login-roster-contract --native`
  passes with Cocoa/Metal, including synthetic Unicode/RTL rendering, queued
  selection, masking, refresh, failure, cancellation and retired API rejection.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1b3 install'`.
  All 115 installed pack/example files match their source inputs and added
  licenses/provenance. The roster module/example are absent. A fresh prefix
  avoids obsolete files that CMake does not prune from older installations.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/login_roster.py '/tmp/hacker élite L1b3 install/hacker-elite.app/Contents/MacOS/hacker-elite' '/tmp/hacker élite L1b3 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1b3 install/share/hacker-elite/packs/org.hackerelite.base'`
  passes all six application tests. The first privacy fixture used U+10FFFF,
  which macOS rejected during filename setup; the final U+E000 fixture reaches
  application glyph rejection and verifies that private names are not logged.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/login_retirement.py '/tmp/hacker élite L1b3 install/hacker-elite.app/Contents/MacOS/hacker-elite' '/tmp/hacker élite L1b3 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1b3 install/share/hacker-elite/packs/org.hackerelite.base' --contract build/dev/login-retirement-contract`
  passes default/custom retirement, current-Name, guarded storage, refresh,
  formatting and lifetime checks with installed inputs.
- The retained v61 installed writer/reader creates and reloads an independent
  synthetic generation-1 session. v62 rejects it with
  `Session storage: record (gameplay-mismatch)`. All 105 fixture file hashes and
  nanosecond mtimes are unchanged; no fallback initialization or rewrite occurs.
- Python/content/provenance and CI Python syntax, local Markdown links,
  immutable source inventory/current architecture hash and complete/staged diff
  checks pass.

`build/dev/hacker-elite-pack-probe --selection packs/org.hackerelite.base --icu build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat`
reports 37 providers without the six retired help/Exit/navigation/roster targets.
Current gameplay SHA-256:
`e36ee24acd646e79f905d9fba7dd25b1163ea84f4effd9d866f3ebddef134ff7`.
v61 records require their earlier runtime/content. Catalog-only changes remain
compatible with the new selection.

Checks use synthetic assets. Linux/GCC, Windows/MSVC and hosted CI include the
updated installed-content assertions but are not executed for v62 here. Native
interactive/full-retail/localized journeys, physical input/audio and recurring
custom-gameplay/save/reload acceptance remain open. The broader plan stays active.

Next: **L1b4 login.retire-agent**, moving confirmation, current-Name reread,
checked storage and roster refresh into C++ before retiring its UX API/example.

## L1b4 C++ agent retirement, 2026-11-06

LoginRetirement now takes CatalogSet and owns the bounded/grapheme prompt,
fresh exact membership, confirmation/rejection and full-current-Name Yes path.
Yes closes first, skips empty Name and otherwise attempts checked retirement
before refreshing rows, even on storage failure. Code, focus and accepted field
animation stay unchanged. No/title dismiss without file work. Missing explicit
storage shows authored feedback; directories are never inferred or created.

Retired login.retire-agent, login-retirement-v1 and its eight VM hosts, Lua module,
dry-run example and install-only license rule. Packs can translate the dialogs
through base-qualified catalogs but cannot intercept confirmation or redirect
storage. The existing checked service retains opaque/session-byte copies,
removal gates and integrity protections. Weak callbacks, owned-dialog identity
and cancellation/destruction remain C++; stale owners cannot follow replacement
Name controls or close a newer box. Fixed logs/feedback expose no Name or error
detail beyond storage stage/error codes.

Base 0.63.0/runtime v63 version the removal; 36 behaviors/modules remain. There
is no saved schema/wire change, converter or new game rule.
[Evidence](docs/evidence/cpp-login-retirement.md) records fresh exact-program
Ghidra prompt/response/storage/Yes-No/close reads and the unchanged source mapping.
Source HEAD/status and all 153 captured hashes remain unchanged; no ScummVM
implementation is imported and the original inventory remains intact.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- Disconnected configure passes:
  `uv run --no-project --with cmake==3.28.4 cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON`.
  Full Debug build passes:
  `caffeinate -i uv run --no-project --with cmake==3.28.4 cmake --build --preset dev`.
- `caffeinate -i uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(login-(actions|screen|help|exit|loading|retirement|roster|restore)-(contract|window)|profile-retirement-contract|initial-loading-(contract|window)|field-captions-contract|configured-input-contract|session-(exit|opening|record|storage)-(contract|probe)|startup-routing-contract|behavior-selection|catalog-selection|gameplay-pack-probe|message-contract|base-catalog-probe)$'`
  passes 31/31 in 190.61 seconds. These are focused login/loading/input, checked
  retirement, provider/catalog and session regressions, not the full 139-test suite.
- `SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/login_retirement.py build/dev/hacker-elite.app/Contents/MacOS/hacker-elite build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --contract build/dev/login-retirement-contract --native`
  passes with Cocoa/Metal. Retained native/default UI/storage/lifetime checks now
  call C++ directly. Added invalid-text, scan failure, disabled-owner and retired
  API checks pass. French catalogs change the wording while Yes still retires
  the full current Name; pseudo text also renders. Removed only Lua interception
  fixtures. The other 41 test files change only exact base dependencies.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1b4 install'`.
  All 108 installed pack/example files match their inputs and added licenses/
  provenance. The retirement module/example are absent. Use a fresh prefix:
  CMake does not prune obsolete files from an older installation.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/login_retirement.py '/tmp/hacker élite L1b4 install/hacker-elite.app/Contents/MacOS/hacker-elite' '/tmp/hacker élite L1b4 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1b4 install/share/hacker-elite/packs/org.hackerelite.base'`
  passes all seven installed application tests, including untouched opaque
  profiles, explicit directory options and retired feature/target rejection.
- The same command with `--contract build/dev/login-retirement-contract` passes
  the retirement contract with installed inputs under dummy/software.
- The retained installed v62 writer/reader creates and reloads an independent
  synthetic generation-1 session. v63 rejects it with
  `Session storage: record (gameplay-mismatch)` while all 108 fixture file hashes
  and nanosecond mtimes remain unchanged. No fallback initialization or rewrite.
- Python/content/provenance and CI Python syntax, local Markdown links,
  immutable source inventory/current architecture hash and complete/staged diff
  checks pass.

`build/dev/hacker-elite-pack-probe --selection packs/org.hackerelite.base --icu build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat`
reports 36 providers without the seven retired help/Exit/navigation/roster/
retirement targets. Current gameplay SHA-256:
`4dca0621595a64ce17d5acaa8b25589a1e292b31ac454f530a0771a01996383d`.
v62 records require their earlier runtime/content. Catalog-only changes remain
compatible with the new selection.

Checks use disposable synthetic assets. Linux/GCC, Windows/MSVC and hosted CI
include the updated installed-content assertions but are not executed for v63
here. Native interactive/full-retail/localized journeys, physical input/audio
and recurring custom-gameplay/save/reload acceptance remain open. The broader
plan stays active.

Next: **L1b5 login.load-feedback**, moving feedback into C++ while preserving
checked session opening, formatting, state publication and cancellation. Startup
routing follows separately.

## L1b5 C++ load feedback and restore intent, 2026-11-06

LoginLoading now takes CatalogSet and captured OnboardingIdentity without a
feedback VM. C++ maps typed read/compatibility outcomes to existing catalog IDs
or one compatible owned checkpoint. Legacy identity, gameplay mismatch and
required provider state remain explicit retryable rejections. Code is ignored.
Fresh reads clear earlier pending intent; unrelated modals prevent publication.
Cancellation/destruction clears state and closes only the owned dialog.
Presentation failure disables further reads and shows fixed feedback without
logging private detail. Frontend retains checked destination preparation,
publication, stored-session protection and explicit retry.

Retired login.load-feedback, login-load-feedback-v1, login-restore-v1 and the
show_message/request_restore hosts. Packs can translate fixed feedback but cannot
suppress/defer/redirect restoration or select decode-only mode. No distribution
example existed for this API. The screen failed-construction fixture now removes
required catalog text instead of invoking a retired module host. Restoration
checks retain default destinations, rollback/retry, saved bytes/mtimes and
remaining Desktop-provider contracts. Clock fixtures test changed identity and
required-state rejection; they do not establish recurring-gameplay acceptance.

Base 0.64.0/runtime v64 version the removal; 35 behaviors/modules remain. No saved
schema/wire change, converter or new gameplay rule is introduced.
[Evidence](docs/evidence/cpp-login-loading.md) records fresh exact-program Ghidra
Proceed/Script91/LoadGame reads and the unchanged source mapping. Synchronous
standalone formats remain distinct from native world saves. Source HEAD/status
and all 153 captured hashes remain unchanged; no source implementation is
imported and the original inventory remains intact.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- Disconnected configure passes:
  `uv run --no-project --with cmake==3.28.4 cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON`.
  Full Debug build passes:
  `caffeinate -i uv run --no-project --with cmake==3.28.4 cmake --build --preset dev`.
- `caffeinate -i uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(login-(actions|screen|help|exit|loading|retirement|roster|restore)-(contract|window)|profile-retirement-contract|initial-loading-(contract|window)|field-captions-contract|configured-input-contract|session-(exit|opening|record|storage)-(contract|probe)|startup-routing-contract|behavior-selection|catalog-selection|gameplay-pack-probe|message-contract|base-catalog-probe)$'`
  passes 30/31 in 175.93 seconds. The screen fixture initially removed a default
  entry while leaving its pseudo translation, so pack validation failed before
  construction. Removing the key from every fixture locale reaches the intended
  post-input constructor failure. The corrected rerun,
  `caffeinate -i uv run --no-project --with cmake==3.28.4 ctest --preset dev --output-on-failure -R '^login-screen-contract$'`,
  passes 1/1 in 1.21 seconds. All 31 focused contracts have passed across these
  runs; this is not a full 139-test suite result.
- `SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/login_loading.py build/dev/hacker-elite.app/Contents/MacOS/hacker-elite build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --contract build/dev/login-loading-contract --native`
  passes with Cocoa/Metal. It checks fresh reads, error mapping, completion
  consistency, owned Name, ignored Code, modal identity, cancellation, French/
  pseudo rendering, catalog-only identity, glyph failure and retired APIs.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1b5 install'`.
  All 107 installed pack/example files match inputs and added license/provenance
  files; the retired module is absent. Fresh prefixes avoid obsolete files that
  CMake does not prune from older installs.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/login_loading.py '/tmp/hacker élite L1b5 install/hacker-elite.app/Contents/MacOS/hacker-elite' '/tmp/hacker élite L1b5 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1b5 install/share/hacker-elite/packs/org.hackerelite.base'`
  passes both installed application tests, covering unchanged profile bytes and
  rejection of both retired features and the removed replacement target.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/login_restore.py build/dev/login-restore-contract '/tmp/hacker élite L1b5 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1b5 install/share/hacker-elite/packs/org.hackerelite.base'`
  passes restoration, destination rollback/retry, saved credentials/RNG/state,
  one-shot intent, cancellation, modal/failed-read protection and incompatible/
  required-state rejection with installed inputs. Only disposable data is used.
- The retained v63 installed writer/reader creates and reloads an independent
  generation-1 synthetic session. v64 rejects it with
  `Session storage: record (gameplay-mismatch)` while all 107 fixture file hashes
  and nanosecond mtimes remain unchanged. No fallback initialization or rewrite.
- Python/content/provenance and CI Python syntax, local Markdown links,
  immutable source inventory/current architecture hash and complete/staged diff
  checks pass. The other 41 test files change only exact base dependencies.

`build/dev/hacker-elite-pack-probe --selection packs/org.hackerelite.base --icu build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat`
reports 35 providers without the eight retired help/Exit/navigation/profile-UI
targets. Current gameplay SHA-256:
`cc2a2ab7c8a885141409df85aaaab7cf261f0529812970546f0d61eac740168f`.
v63 records require their earlier runtime/content. Catalog-only changes remain
compatible with the new selection.

Checks use synthetic assets. Linux/GCC, Windows/MSVC and hosted CI include the
installed-module assertion but are not executed for v64 here. Native interactive/
full-retail/localized journeys, physical input/audio and recurring custom
gameplay/save/reload acceptance remain open. The broader plan stays active.

Next: **L1b6 onboarding.startup**, moving first-time preference and roster/default
routing into C++ while preserving settings failures and explicit retry.

## L1b6 C++ startup routing, 2026-11-06

Startup choice and transition flags now use C++ startup_policy functions without
ContentSet or a VM. A saved flag wins; absence requires a fresh roster count.
Both/neither observations and unknown transition enums reject. Roster emptiness
uses size_t without the retired Lua integer-range conversion. New User sets true;
return/resume/connected/booted/logoff clear false. Source-engine clear points
remain documented adapters to the proven native Script42 boundary.

Frontend still reads checked settings, prepares/publishes destinations and then
writes preferences. Failed writes retain the computed bool for settings-only
retry while keeping the same screen/world. Removed the pending policy-event slot
and script-error reevaluation path. Read/roster failure still retains login with
explicit Yes/No retry. Newer transitions supersede pending settings; destination
failure leaves settings unchanged. Audio settings and quit/save guards retain
their owners. English/pseudo startup failure text now names settings/roster;
catalog IDs are stable and no private data is interpolated.

Retired onboarding.startup, onboarding-startup-v1 and custom inversion/error
fixtures. No host grants or distribution example existed. A real settings-read
failure now checks No dismissal without retry/defaulting/writes. The separate
loading-provider failure fixture still checks destination rollback. Base
0.65.0/runtime v65 leave 34 behaviors/modules. Preferences v1 and checkpoint/
session wire formats stay fixed; there is no converter or new gameplay rule.
[Evidence](docs/evidence/cpp-startup-routing.md) records fresh exact-program
Ghidra default-options/menu/New User/Script42 reads. Source HEAD/status and all
153 captured hashes remain unchanged; no source implementation is imported and
the original inventory remains intact.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- Disconnected configure passes:
  `uv run --no-project --with cmake==3.28.4 cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON`.
  Full Debug build passes:
  `caffeinate -i uv run --no-project --with cmake==3.28.4 cmake --build --preset dev`.
- `caffeinate -i uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(login-(actions|screen|help|exit|loading|retirement|roster|restore)-(contract|window)|preferences-contract|audio-preferences-contract|profile-retirement-contract|initial-loading-(contract|window)|field-captions-contract|configured-input-contract|session-(exit|opening|record|storage)-(contract|probe)|startup-routing-contract|behavior-selection|catalog-selection|gameplay-pack-probe|message-contract|base-catalog-probe)$'`
  passes 33/33 in 195.56 seconds. These are focused preference/audio, startup,
  login/loading/input, provider/catalog and session checks, not the full 139-test suite.
- `SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/startup_routing.py build/dev/startup-routing-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes with Cocoa/Metal. Default choices/flags, malformed observations/enums,
  retired APIs, saved-flag precedence, preference/roster failures, No/Yes retry,
  destination failure, write retry/supersession and contained glyph failure pass.
  UI-generated selected/completed records restore in a fresh process without a
  world mask or agent/session rewrites. Settings-only retry preserves the world
  and UI owner. CLI startup persists true; explicit login leaves settings intact.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1b6 install'`.
  All 106 installed pack/example files match inputs and added license/provenance
  files. The startup module is absent. A fresh prefix avoids obsolete files that
  CMake does not prune from older installations.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/startup_routing.py build/dev/startup-routing-contract '/tmp/hacker élite L1b6 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1b6 install/share/hacker-elite/packs/org.hackerelite.base' '/tmp/hacker élite L1b6 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes the same startup/restart/preferences contracts with installed inputs and
  application under dummy/software. Only disposable profiles/settings are used.
- The retained v64 installed writer/reader creates and reloads an independent
  generation-1 synthetic session. v65 rejects it with
  `Session storage: record (gameplay-mismatch)` while all 106 fixture file hashes
  and nanosecond mtimes remain unchanged. No fallback initialization or rewrite.
- Python/content/provenance and CI Python syntax, local Markdown links,
  immutable source inventory/current architecture hash and complete/staged diff
  checks pass. The other 43 test files change only exact base dependencies.

`build/dev/hacker-elite-pack-probe --selection packs/org.hackerelite.base --icu build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat`
reports 34 providers without the nine retired help/Exit/navigation/profile/startup
targets. Current gameplay SHA-256:
`77301a291bc5c57ac98fe637dc439767d215934fa4cab7057b108922164774db`.
v64 records require their earlier runtime/content. Catalog-only changes remain
compatible with the new selection.

Checks use synthetic assets. Linux/GCC, Windows/MSVC and hosted CI include the
installed-module assertion but are not executed for v65 here. Native interactive/
full-retail/localized journeys, physical input/audio and recurring custom
gameplay/save/reload acceptance remain open. The broader plan stays active.

Next: **L1c1 onboarding.public-server-about**, moving the page into C++ while
preserving catalog text/layout, caption timing, transition and cancellation.

## L1c1 C++ public-server About, 2026-11-07

PublicServerAbout now uses CatalogSet without ContentSet or a VM. C++ owns its
five fixed catalog IDs, native geometry, 2000-ms reveal and menu intent. The same
controller handles onboarding and Desktop; translation contributions preserve
whole-grapheme reveal and gameplay identity. Early OK/Return/keypad Enter, standalone
Return, checked handoff/publication, text failure feedback and cancellation remain.
Embedded preparation failure throws before Desktop publishes a destination.

PublicServerControls now takes catalogs. Menu/membership/bank callers adapt that
argument without changing their providers. A rejected dialog open no longer
claims a foreign modal, so page teardown preserves its owner. Tests retain
owned-control removal and foreign Return/dialog lifetimes. Frontend diagnostics
name the C++ page instead of a provider.

Retired onboarding.public-server-about, public-server-about-v1 and its hosts;
removed the module and old custom-UI fixtures. Catalog contribution/failure and
retired-API rejection cases replace them. No distribution example existed. Base
0.66.0/runtime v66 leave 33 behaviors/modules. No saved schema/wire change or
converter is added. [Evidence](docs/evidence/cpp-public-server-about.md) records
fresh exact-program Ghidra generator/Create/Return/Click/title/subtitle reads and
a byte comparison of all 541 ASCII body bytes. Source HEAD/status and all 153
captured hashes remain unchanged; no source implementation is imported.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- Disconnected configure passes:
  `uv run --no-project --with cmake==3.28.4 cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON`.
  Full Debug build passes:
  `caffeinate -i uv run --no-project --with cmake==3.28.4 cmake --build --preset dev`.
  An initial build exposed bank callers still passing ContentSet; both now pass
  catalogs. A subsequent rebuild also passes after the fixture-name fix below.
- Focused CTest passes 46/46 in 256.42 seconds. Exact command:
  `caffeinate -i uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(public-server-(about|menu|membership)-(contract|window)|registration-contract|gateway-(selection|explanation|connection)-contract|desktop-(connection|quick-link)-contract|bank(-account)?-contract|login-(actions|screen|help|exit|loading|retirement|roster|restore)-(contract|window)|preferences-contract|audio-preferences-contract|initial-loading-(contract|window)|field-captions-contract|configured-input-contract|session-(exit|opening|record|storage)-(contract|probe)|startup-routing-contract|behavior-selection|catalog-selection|gameplay-pack-probe|message-contract|base-catalog-probe)$'`.
  The first run passed 45/46; nested About/startup fixtures collided on a retired API
  directory name. About fixture names are now distinct. This checks focused
  onboarding/Desktop/bank, input, catalog/provider and session contracts, not the
  full 139-test suite.
- `SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/public_server_about.py build/dev/hacker-elite.app/Contents/MacOS/hacker-elite build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --contract build/dev/public-server-about-contract --native`
  passes on Cocoa/Metal after that fix. Native geometry/reveal/navigation,
  translated graphemes/digest, bad text/tooltip/layout, retired APIs, embedded
  ownership, handoff rollback and profile preservation pass. Three failure logs
  are expected negative handoff/text cases.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1c1 install'`.
  All 105 installed pack/example files match source inputs and added license/
  provenance files. About's module is absent. A fresh prefix avoids obsolete
  modules that CMake does not prune from older installations.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/public_server_about.py '/tmp/hacker élite L1c1 install/hacker-elite.app/Contents/MacOS/hacker-elite' '/tmp/hacker élite L1c1 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1c1 install/share/hacker-elite/packs/org.hackerelite.base' --contract build/dev/public-server-about-contract`
  passes the About contract with installed inputs. The same command without
  `--contract build/dev/public-server-about-contract` passes one app test covering
  retired feature/target startup rejection without creating an active directory.
- The retained v65 installed writer/reader creates and reloads an independent
  generation-1 synthetic session. v66 rejects it with
  `Session storage: record (gameplay-mismatch)` while all 105 fixture file hashes
  and nanosecond mtimes remain unchanged. No fallback initialization or rewrite.
- Python/content/provenance and CI Python syntax, local Markdown links, immutable
  source inventory/current architecture hash and complete/staged diff checks
  pass. The other 42 test files change only exact base dependencies.

`build/dev/hacker-elite-pack-probe --selection packs/org.hackerelite.base --icu build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat`
reports 33 providers without the ten retired UI targets. Current gameplay SHA-256:
`08416402c3d7ba510a8644c859989da46ac1db268bc7cd8645b13e6201b16eea`.
v65 records require their earlier runtime/content. Catalog-only changes remain
compatible with the new selection.

Checks use synthetic assets. Linux/GCC, Windows/MSVC and hosted CI include the
installed-module assertion but are not executed for v66 here. Native interactive/
full-retail/localized journeys, physical input/audio and recurring custom
gameplay/save/reload acceptance remain open. The broader plan stays active.

Next: **L1c2 onboarding.public-server-menu**, moving the menu into C++ while
preserving images, option layout/navigation, catalogs, embedded ownership and
cancellation.

## L1c2 C++ public-server menu, 2026-11-07

PublicServerMenu now takes CatalogSet without ContentSet or a VM. C++ selects
six fixed catalog IDs, concurrent 500/1000-ms movement and About/Membership
intents for onboarding/Desktop. Existing geometry, float-rate truncation,
wrap-safe timing, negative-origin suppression, bitmap states and localized text
retain their mechanisms. Icons/labels navigate during movement. Enter/keypad
Enter/Escape remain inactive; the standalone Return button remains available.

Text/tooltips/images prepare before controls publish; Frontend/Desktop prepare
the view before replacing the old page. Failure keeps standalone feedback/Return
or throws from embedded construction for checked rollback. Shared CPU images
survive page replacement and can serve reentry without resources. Cancellation
stops movement, clears intents and removes only owned controls. Menu diagnostics
now name the C++ page. General Desktop routing and membership retain their owners.

Retired onboarding.public-server-menu, public-server-menu-v1 and its four hosts;
removed the module and obsolete custom-UI fixtures. Catalog translation/failure,
retired API, shared image/control/dialog and rollback checks replace them. No
distribution example existed. Base 0.67.0/runtime v67 leave 32 behaviors/modules.
Saved schema/wire formats stay fixed without conversion. [Evidence](docs/evidence/cpp-public-server-menu.md)
records fresh exact-program Ghidra generator/Create/DrawMenuOption/Click/ECL reads,
truncation disassembly and byte equality for all six native menu strings. Source
HEAD/status and all 153 captured hashes remain unchanged. No source code imported.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- Disconnected configure passes:
  `uv run --no-project --with cmake==3.28.4 cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON`.
  Full Debug build passes:
  `caffeinate -i uv run --no-project --with cmake==3.28.4 cmake --build --preset dev`.
  The menu target rebuild also passes after improving its failure diagnostic and
  changing the French fixture wording to fit the synthetic font's coverage.
- Focused CTest passes 46/46 in 294.19 seconds. Exact command:
  `caffeinate -i uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(public-server-(about|menu|membership)-(contract|window)|registration-contract|gateway-(selection|explanation|connection)-contract|desktop-(connection|quick-link)-contract|bank(-account)?-contract|login-(actions|screen|help|exit|loading|retirement|roster|restore)-(contract|window)|preferences-contract|audio-preferences-contract|initial-loading-(contract|window)|field-captions-contract|configured-input-contract|session-(exit|opening|record|storage)-(contract|probe)|startup-routing-contract|behavior-selection|catalog-selection|gameplay-pack-probe|message-contract|base-catalog-probe)$'`.
  This checks focused onboarding/Desktop/bank, input, catalog/provider and session
  contracts, not the full 139-test suite.
- `SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/public_server_menu.py build/dev/hacker-elite.app/Contents/MacOS/hacker-elite build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --contract build/dev/public-server-menu-contract --native`
  passes on Cocoa/Metal. Geometry, movement, state pixels, translated/pseudo
  catalogs, early navigation, cancellation, cached images, shared lifetimes,
  failed destination/text/art and unchanged profile checks pass. Two menu
  initialization logs are expected negative destination cases. The first run
  exposed a missing accented glyph in the synthetic French tooltip; supported
  French wording fixes the fixture. Missing-glyph rejection remains separately
  tested; no rendering coverage requirement is relaxed.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1c2 install'`.
  All 104 installed pack/example files match source inputs and added license/
  provenance files. Menu's module is absent. A fresh prefix avoids obsolete files
  that CMake does not prune from older installations.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/public_server_menu.py '/tmp/hacker élite L1c2 install/hacker-elite.app/Contents/MacOS/hacker-elite' '/tmp/hacker élite L1c2 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1c2 install/share/hacker-elite/packs/org.hackerelite.base' --contract build/dev/public-server-menu-contract`
  passes the menu contract with installed inputs. Without
  `--contract build/dev/public-server-menu-contract`, it passes two app tests for
  login without menu art and retired feature/target rejection. Only disposable
  fixtures/settings/profiles are used.
- The retained v66 installed writer/reader creates and reloads an independent
  generation-1 synthetic session. v67 with current content rejects it with
  `Session storage: record (gameplay-mismatch)` while all 104 fixture file hashes
  and nanosecond mtimes remain unchanged. Using the old pack itself rejects its
  retired capability earlier. No fallback initialization or rewrite.
- Python/content/provenance and CI Python syntax, local Markdown links, immutable
  source inventory/current architecture hash and complete/staged diff checks
  pass. The other 44 test files change only exact base dependencies.

`build/dev/hacker-elite-pack-probe --selection packs/org.hackerelite.base --icu build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat`
reports 32 providers without the eleven retired UI targets. Current gameplay SHA-256:
`a5655f325a9a97761af2f8b8e6f118bd13aa79dfd62e877099d55bd122c51634`.
v66 records require their earlier runtime/content. Catalog-only changes remain
compatible with the new selection.

Checks use synthetic assets. Linux/GCC, Windows/MSVC and hosted CI include the
installed-module assertion but are not executed for v67 here. Native interactive/
full-retail/localized journeys, physical input/audio and recurring custom
gameplay/save/reload acceptance remain open. The broader plan stays active.

Next: **L1c3 onboarding.public-server-membership**, moving immediate text,
Cancel/Continue and registration handoff into C++ while preserving embedded
ownership and cancellation.

## L1c3 C++ public-server membership, 2026-11-07

PublicServerMembership now takes CatalogSet without ContentSet or a VM. C++
selects seven fixed catalog IDs and immediate text, Cancel/Menu and Continue/
Registration intents. Return/keypad Enter retain Continue's mouse-up callback
without synthetic pointer-down. Escape/foreign-window keys remain inactive.
Geometry, passive body, reference/Unicode layout and standalone Return stay fixed.
The 3000-credit description adds no economic rule or financial effect.

Text/tooltips prepare before controls publish. Frontend retains its menu/image
bundle on failure; embedded failure throws for checked Desktop rollback. Cancel
reuses accepted CPU images with fresh movement; Continue hands off after dispatch.
Desktop retains unavailable-registration feedback. Cancellation clears intents
and owned controls while preserving foreign overlays. Removed the last
public-page script-event timestamp path from Desktop. Diagnostics name the C++ page.

Retired onboarding.public-server-membership, public-server-membership-v1 and
present/request_menu/request_registration/show_message; removed the module and
obsolete custom-UI fixtures. Catalog/failure, retired API, shared lifetime and
actual registration-handoff checks replace them. No distribution example existed.
Base 0.68.0/runtime v68 leave 31 behaviors/modules. Saved schema/wire formats stay
fixed without conversion. [Evidence](docs/evidence/cpp-public-server-membership.md)
records fresh exact-program generator/DialogScreen/SetReturnKeyButton/Create/
Return/Escape/NextPageClick reads and byte equality for seven native strings,
including the complete 579-byte body. Source HEAD/status and all 153 captured
hashes remain unchanged. No source implementation is imported.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- Disconnected configure passes:
  `uv run --no-project --with cmake==3.28.4 cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON`.
  Full Debug build passes:
  `caffeinate -i uv run --no-project --with cmake==3.28.4 cmake --build --preset dev`.
- Focused CTest passes 46/46 in 298.35 seconds. Exact command:
  `caffeinate -i uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(public-server-(about|menu|membership)-(contract|window)|registration-contract|gateway-(selection|explanation|connection)-contract|desktop-(connection|quick-link)-contract|bank(-account)?-contract|login-(actions|screen|help|exit|loading|retirement|roster|restore)-(contract|window)|preferences-contract|audio-preferences-contract|initial-loading-(contract|window)|field-captions-contract|configured-input-contract|session-(exit|opening|record|storage)-(contract|probe)|startup-routing-contract|behavior-selection|catalog-selection|gameplay-pack-probe|message-contract|base-catalog-probe)$'`.
  This checks focused onboarding/Desktop/bank, input, catalog/provider and session
  contracts, not the full 139-test suite. Desktop's removed membership-message
  provider fixture becomes default embedded navigation/foreign-modal checks and
  a direct owned-feedback lifetime check. Default Desktop registration feedback
  remains covered separately.
- `SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/public_server_membership.py build/dev/hacker-elite.app/Contents/MacOS/hacker-elite build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --contract build/dev/public-server-membership-contract --native`
  passes on Cocoa/Metal. Immediate geometry/text, passive body, retained keyboard
  callback/press state, translated/pseudo catalogs, cancellation, embedded success/
  failure ownership, bad text/layout/tooltip, rollback, cached menu return,
  registration handoff and unchanged profile checks pass. Two initialization
  logs are expected negative destination cases.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1c3 install'`.
  All 103 installed pack/example files match source inputs and added license/
  provenance files. Membership's module is absent. A fresh prefix avoids obsolete
  files that CMake does not prune from older installations.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/public_server_membership.py '/tmp/hacker élite L1c3 install/hacker-elite.app/Contents/MacOS/hacker-elite' '/tmp/hacker élite L1c3 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1c3 install/share/hacker-elite/packs/org.hackerelite.base' --contract build/dev/public-server-membership-contract`
  passes the membership contract with installed inputs. Without
  `--contract build/dev/public-server-membership-contract`, one app test passes
  retired feature/target rejection without creating an active directory. Only
  disposable fixtures/settings/profiles are used.
- The retained v67 installed writer/reader creates and reloads an independent
  generation-1 synthetic session. v68 with current content rejects it with
  `Session storage: record (gameplay-mismatch)` while all 103 fixture file hashes
  and nanosecond mtimes remain unchanged. No fallback initialization or rewrite.
- Python/content/provenance and CI Python syntax, local Markdown links, immutable
  source inventory/current architecture hash and complete/staged diff checks
  pass. The other 44 test files change only exact base dependencies.

`build/dev/hacker-elite-pack-probe --selection packs/org.hackerelite.base --icu build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat`
reports 31 providers without the twelve retired UI targets. Current gameplay SHA-256:
`621a76a8ac62db863321edf1a3e7817bbbaa525b02bb34d5857850e8bc7e89c9`.
v67 records require their earlier runtime/content. Catalog-only changes remain
compatible with the new selection.

Checks use synthetic assets. Linux/GCC, Windows/MSVC and hosted CI include the
installed-module assertion but are not executed for v68 here. Native interactive/
full-retail/localized journeys, physical input/audio and recurring custom
gameplay/save/reload acceptance remain open. The broader plan stays active.

Next: **L1c4 onboarding.registration**, moving fields, validation feedback,
draft/cancellation and checked onboarding handoff into C++.

## L1c4 C++ registration, 2026-11-07

RegistrationScreen now owns fixed form/catalog preparation and C++ submission
without a provider/VM. Configured LoginInput retains editing, masking, IME,
keyboard Done, drawing and teardown. The form prepares page/fields/tooltips before
controls publish; Frontend retains membership until the screen/editor prepares.

C++ snapshots fields and applies whole-grapheme 63/32/32-byte prefixes without
rewriting displayed values. Native first-error order remains registered,
localized placeholder, forbidden characters, exact-case reserved names, empty
password, mismatch, then read-only/portable directory preflight. Fresh integrity
preflight and one-accept protection also guard literal NEWAGENT. Expected errors
retain editing; unexpected text/feedback failure preserves common feedback/Return
and accepted controls/data. An accepted draft passes to Frontend's existing
checked gateway preparation/retry and later profile publication. Return/shutdown
discard drafts. No native world mutation moves into C++ and no input is logged.

Retired onboarding.registration, registration-v1 and its eight hosts; removed the
module and custom UI/acceptance fixtures. Catalog/feedback failures, retired API,
Unicode placeholder and actual handoff checks replace them. No distribution
example existed. Base 0.69.0/runtime v69 leave 30 behaviors/modules. Saved schema/
wire formats stay fixed without conversion. [Evidence](docs/evidence/cpp-registration.md)
records fresh generator/Create/Return/ScriptButtonClick/Script33 reads, stack-copy
bounds and byte equality for 22 native form/validation strings. Source HEAD/status
and all 153 captured hashes remain unchanged. No source implementation imported.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- Disconnected configure passes:
  `uv run --no-project --with cmake==3.28.4 cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON`.
  Full Debug build passes:
  `caffeinate -i uv run --no-project --with cmake==3.28.4 cmake --build --preset dev`.
  `cmake --build --preset dev --target registration-contract` also passes after
  adding the localized-placeholder boundary case.
- All 47 focused CTests pass in 301.39 seconds. Exact command:
  `caffeinate -i uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(registration-contract|onboarding(-profile|-write)?-probe|new-agent-preflight-probe|public-server-(about|menu|membership)-(contract|window)|gateway-(selection|explanation|connection)-contract|desktop-(connection|quick-link)-contract|bank(-account)?-contract|login-(actions|screen|help|exit|loading|retirement|roster|restore)-(contract|window)|preferences-contract|audio-preferences-contract|initial-loading-(contract|window)|field-captions-contract|configured-input-contract|session-(exit|opening|record|storage)-(contract|probe)|startup-routing-contract|behavior-selection|catalog-selection|gameplay-pack-probe|message-contract|base-catalog-probe)$'`.
  The selector matches 47 configured tests, including onboarding-profile-probe;
  the unmatched preflight/onboarding alternatives select no additional tests.
  This is focused onboarding/Desktop/bank, input, catalog/provider and session
  coverage, not the full 139-test suite.
- `SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/registration.py build/dev/registration-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite --native`
  passes on Cocoa/Metal. Native-order validation/bounds, visible input, preflight/
  aliases/reservations, one acceptance, cancellation and pseudo layout pass.
  French contributions preserve gameplay identity and C++ acceptance. A translated
  placeholder ending in a grapheme across the byte limit compares its equally
  bounded value. Preparation/feedback failures preserve fields/Return or reject
  before form controls publish. Real events reach gateway selection and a
  disposable readable checkpoint. Four form-initialization logs are expected
  negative candidates. The optional app checks default login and retired feature/
  target rejection with isolated preferences and unchanged profile bytes/mtimes.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1c4 install'`.
  All 102 installed pack/example files match source inputs and added license/
  provenance files. Registration's module is absent. A fresh prefix avoids
  obsolete files that CMake does not prune from older installations.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/registration.py build/dev/registration-contract '/tmp/hacker élite L1c4 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1c4 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1c4 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes the same contract and three app startup checks with installed inputs.
  Only disposable fixtures/settings/profiles are used. CI now asserts the removed
  module is absent and invokes these installed-app checks.
- The retained v68 installed writer/reader creates and reloads an independent
  generation-1 synthetic session. v69 with current content rejects it with
  `Session storage: record (gameplay-mismatch)` while all 102 fixture file hashes
  and nanosecond mtimes remain unchanged. No fallback initialization or rewrite.
- Python/content/provenance and CI Python syntax, local Markdown links, immutable
  source inventory/current architecture hash and complete/staged diff checks pass.
  The other 46 test files change only exact base dependencies.

`build/dev/hacker-elite-pack-probe --selection packs/org.hackerelite.base --icu build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat`
reports 30 providers without the thirteen retired UI targets. Current gameplay SHA-256:
`e6acfb8364fdd594835da6ca03d6de1084e6886462b3e2271767bd354e00f7a8`.
v68 records require their earlier runtime/content. Catalog-only changes remain
compatible with the new selection.

Checks use synthetic assets. Linux/GCC, Windows/MSVC and hosted CI include the
installed checks but are not executed for v69 here. Native interactive/full-retail/
localized journeys, physical input/IME/audio and recurring custom gameplay/save/
reload acceptance remain open. The broader plan stays active.

Next: **L1c5 onboarding.gateway-selection**, moving map controls/selection into
C++ while preserving map assets/variant, markers, the separate world-coordinate
provider and checked profile publication.

## L1c5 C++ gateway selection, 2026-11-07

NearestGateway owns fixed gateway catalogs, eight locations, the 2000-ms
whole-grapheme help reveal and canonical index/variant requests in C++. It has no
UI behavior/VM. Selected world.gateway-locations remains shared game data for the
map and initialization. Image, text/tooltips and all validated coordinates prepare
before controls publish. Frontend retains registration until model/texture
preparation and checked profile publication before committing a choice. Failed
writes/destinations remain retryable. Cancellation drops caption/controls/requests.

Retired onboarding.gateway-selection, gateway-selection-v1 and its six UI hosts;
removed the module and custom UI fixtures. Translation, coordinate-provider
errors/budgets, late preparation failure, cancellation and publication checks
replace them. The custom publication fixture uses separated points so real mouse
dispatch selects the intended slot. Driver native/app/retail options compose
without dropping the selected dataset; a routing-only mocked check covers that
combination. CLI help and conflicting-dataset rejection also pass.

Base 0.70.0/runtime v70 leave 29 behaviors/modules. Schema/wire formats stay fixed
without a converter. [Evidence](docs/evidence/cpp-gateway-selection.md) records
fresh native Create/ClickLocation/drawing/x87 checks and source mappings. Source
HEAD/status and all 153 captured hashes remain unchanged. No source implementation
is imported.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- Targeted Debug build passes for all installed app/probe binaries and the native
  executables used by the 34 selected tests. The broad build was interrupted to
  prioritize these targets after prolonged host contention. This does not claim
  a complete local build of unrelated test executables. Exact target command:

```sh
uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target \
  base-catalog-contract behavior-lifecycle catalog-format-lifecycle catalog-selection-lifecycle \
  configured-input-contract field-captions-contract gateway-boot-contract \
  gateway-connection-contract gateway-explanation-contract gateway-selection-contract \
  hacker-elite hacker-elite-audio-probe hacker-elite-catalog-probe hacker-elite-date-probe \
  hacker-elite-font-probe hacker-elite-menu-music-probe hacker-elite-message-probe \
  hacker-elite-music-probe hacker-elite-pack-probe hacker-elite-preferences-probe \
  hacker-elite-probe hacker-elite-profile-probe hacker-elite-script-probe \
  hacker-elite-session-probe hacker-elite-session-storage-probe hacker-elite-shape-probe \
  hacker-elite-sound-probe hacker-elite-text-probe login-loading-contract login-restore-contract \
  onboarding-profile-contract public-server-about-contract public-server-membership-contract \
  public-server-menu-contract registration-contract session-creation-contract \
  session-exit-contract session-opening-contract session-record-contract \
  session-storage-contract startup-routing-contract --parallel 2
```

- All 34 focused CTests pass in 879.45 seconds. This covers routing/onboarding, both coordinate
  consumers, catalogs/providers, input, save compatibility and publication. It is
  not the full 139-test suite. Exact command:

```sh
uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract)$'
```

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/gateway_selection.py build/dev/gateway-selection-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes the gateway contract and three app checks at normal 120/40-second
  deadlines. Defaults, translations and selected coordinate providers retain
  slot/variant semantics, checked writes, rollback and retry. Errors leave Return
  available without publishing partial controls. App settings/profiles are
  disposable and their bytes/mtimes remain unchanged during startup/rejection.
- Cocoa/Metal contract assertions pass in 185.08 seconds with a 600-second local
  deadline. Earlier normal deadlines expired while host load exceeded 600.
  A separate dummy/software app replay passes in 127.43 seconds with extended
  local deadlines; the later standard driver above passes without overrides.
  Five map-preparation errors and one explanation-provider error are expected
  negative cases. Shared CI/driver defaults remain unchanged.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1c5 install'`.
  All 96 source pack/example files and five added license/provenance files match
  installed inputs. The retired module is absent. The installed v70 probe returns
  the same 29-provider selection and digest as source content.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/gateway_selection.py build/dev/gateway-selection-contract '/tmp/hacker élite L1c5 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1c5 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1c5 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes the contract and app checks at normal deadlines with installed inputs.
- The retained v69 installed writer/reader creates and reloads an independent
  generation-1 session. v70/current content rejects it with
  `Session storage: record (gameplay-mismatch)` while all 101 fixture file hashes
  and nanosecond mtimes stay unchanged. No fallback initialization or rewrite.
- Python/JSON/embedded CI Python syntax, local Markdown file links, immutable
  source inventory/current architecture hash and diff whitespace checks pass.
  The other 46 test files change only exact base dependencies. Complete/staged
  diff checks pass.

`build/dev/hacker-elite-pack-probe --selection packs/org.hackerelite.base --icu build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat`
reports runtime v70 and 29 providers without the fourteen retired UI targets.
Current gameplay SHA-256:
`24785ae51bfa5ba84ba972e1927886fd6d86bef1c090a83add0c1d0c34bd60cf`.
v69 records require their earlier runtime/content. Catalog-only changes remain
compatible with the current selection.

Checks use synthetic assets. Linux/GCC, Windows/MSVC and hosted full CI are
configured, not executed for v70 here. Native interactive/full-retail journeys,
physical input/audio and recurring custom gameplay/save/reload remain open.
The broader plan stays active.

Next: **L1c6 onboarding.gateway-explanation**, preserving immediate text,
Done/Return and checked connection preparation in C++.


### L1c6 C++ gateway explanation, complete locally, 2026-11-07

Acceptance: the fixed explanation text/server art and retained Done/Return run
in C++ without a UI provider, preserving saved-choice ownership and checked
connection preparation/retry. Game initialization and connection choreography
retain their existing owners.

Implementation retires onboarding.gateway-explanation, gateway-explanation-v1
and its three hosts under base 0.71.0/runtime v71. Catalog contributions retain
translation support and gameplay identity. Preparation errors leave feedback and
Return without partial controls. Frontend retains the map/checkpoint for retry,
or the accepted explanation when connection preparation fails. Cancellation drops
controls and pending intent.

[Evidence](docs/evidence/cpp-gateway-explanation.md) records fresh exact-program
Ghidra checks, the five native strings and 601-byte body hash, source provenance
and ownership. No source implementation is imported. The read-only source remains
clean with its captured hashes unchanged. The v70 installed writer/reader created
and reloaded a separate generation-1 session for the compatibility check.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- The 41-target Debug build command recorded for L1c5 above passes again for v71.
  It includes every installed binary and the native executables used by the
  selected 34 CTests. Unrelated test executables are outside this local build.
- The same 34-test CTest selection recorded for L1c5 passes in 883.15 seconds.
  It covers onboarding/routing, connection/boot, catalogs/providers, configured
  input and profile/session publication/compatibility. This is not the full
  139-test suite.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/gateway_explanation.py build/dev/gateway-explanation-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes the explanation contract and three app checks at normal 120/40-second
  deadlines. Default/French/pseudo text, required art, retained keyboard callback,
  cancellation, atomic failure, saved-choice retention and connection retry pass.
  App startup/rejected APIs leave isolated profile bytes and mtimes unchanged.
- `SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/gateway_explanation.py build/dev/gateway-explanation-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --native`
  passes the same contract with Cocoa/Metal at the normal 120-second deadline.
  Two explanation errors and one connection error are expected negative cases.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1c6 install'`.
  All 95 source pack/example files and five added license/provenance inputs match
  the installation. Retired gateway-selection/explanation modules are absent.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/gateway_explanation.py build/dev/gateway-explanation-contract '/tmp/hacker élite L1c6 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1c6 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1c6 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes the contract and app checks at normal deadlines using installed inputs.
- The retained v70 writer/reader creates and reloads an independent generation-1
  session. The current v71 reader rejects it with
  `Session storage: record (gameplay-mismatch)` while all 100 fixture hashes and
  nanosecond mtimes stay unchanged. No converter, initialization or rewrite.
- Python/JSON/embedded CI Python syntax, local Markdown file links, immutable
  source inventory/current architecture hash and diff whitespace checks pass.
  The other 46 test files change only exact base dependencies.

Source and installed selection probes report runtime v71 and the same 28-provider
selection without the fifteen retired UI targets. Current gameplay SHA-256:
`38dbc6de787d55f2e76933242b5bed40a197e335f15e784bb825430f0292213f`.
Catalog-only changes remain compatible with this selection. v70 records need
their preceding runtime/content.

These checks use synthetic assets. Linux/GCC, Windows/MSVC and hosted full CI
are configured, not executed for v71 here. Native interactive/full-retail journeys,
physical input/audio, complete localized journeys and recurring custom gameplay/
save/reload remain open. The broader plan stays active.

Next: **L1c7 gateway connection choreography**, preserving phase/timing,
dialler/audio, cancellation and checked completion in bounded slices.


### L1c7 C++ gateway connection, complete locally, 2026-11-07

LoadingSequence's Gateway kind runs fixed native-backed scene/digit/caption/cue
phases and completion intent in C++ without a gateway VM. Initial loading keeps
its independent legacy API. Frontend retains sound execution, checked completion,
session initialization and save/retry. The UI behavior/module and three feature
flags retire under base 0.72.0/runtime v72, leaving 27 behaviors/modules.

Translations retain the fixed flow and gameplay identity. Late caption/resource
errors discard staged effects/cues while retaining accepted controls, feedback
and Return. Cancellation and completion/failure stop work without replay. Tests
replace the former UI skip packs with a real connection prelude. Onboarding starts
one connection duration earlier and crosses uint32 rollover so boot, autosave and
session clocks reach the destination epoch together. No runtime shortcut is added.

[Evidence](docs/evidence/cpp-gateway-connection.md) records fresh exact-program
Script34/35/93, PhoneDialler, timer/order and sound reads, including x87 truncation
and >109-ms gating. Source HEAD/status, all 153 captured hashes and eleven slice
inputs remain unchanged. No source implementation is imported.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- The 48-target Debug build passes. It uses the 41-target command recorded for
  L1c5 plus initial-loading-contract, gateway-sounds-contract,
  loading-sounds-contract, session-startup-contract, session-autosave-contract,
  desktop-contract and notification-sounds-contract. A final two-target rebuild
  and the six-target clock-fixture rebuild pass. All installed binaries and the
  executables used by the focused tests are built; unrelated test binaries are
  outside this local check.
- All 43 selected contracts have current passing results. The first parallel run
  had 38 passes, one Desktop composer-autosave failure and four timeouts, taking
  2297.50 seconds. Power logs show 425/904-second maintenance sleeps during the
  timed-out checks despite idle-sleep inhibition. Desktop exposed a fixture clock
  error; rebasing boot alone left autosave/session clocks at the later time.
  The corrected prelude advances every clock together without resetting one.
- After rebuilding the six affected executables, all eight corrected/failed-test
  reruns pass serially in 167.33 seconds at existing deadlines. The 35 unaffected
  initial passes plus these eight cover the 43 selected tests. This is not a
  fresh single green batch or the full 139-test suite. Exact commands:

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -i uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract)$'
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 1 --output-on-failure -R '^(desktop-contract|notification-sounds-contract|login-restore-contract|session-startup-contract|startup-routing-contract|gateway-sounds-contract|session-opening-probe|session-storage-probe)$'
```

The retry's task-scoped `-s` assertion prevents system sleep on AC; `pmset -g
assertions` confirmed PreventSystemSleep=1 while active. No power preference or
test deadline changed. The failed results remain recorded, not counted as passes.

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/gateway_connection.py build/dev/gateway-connection-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes the connection contract and three app startup/rejection checks at normal
  120/40-second deadlines. Timers, branches, pixels/layering, retained assets,
  default/French/pseudo captions, late failure, cancellation and checked
  publication/retry are covered. Isolated app profile bytes/mtimes stay unchanged.
- `SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/gateway_connection.py build/dev/gateway-connection-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --native`
  passes the same contract with Cocoa/Metal at the normal deadline. Two gateway
  preparation errors and the missing-resource startup case are expected negatives.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1c7 install'`.
  All 94 source pack/example files and five added license/provenance inputs match
  installed bytes. Retired gateway modules are absent. Source and installed probes
  agree on runtime v72, 27 providers and gameplay SHA-256:
  `3e3c9ff2e376da0f5e70c31c93b7a831908a9eb81a5e990564d2613d2ed80982`.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -i python3 tests/gateway_connection.py build/dev/gateway-connection-contract '/tmp/hacker élite L1c7 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1c7 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1c7 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes the contract and installed app checks at normal deadlines.
- The retained v71 installed writer/reader creates and reloads an independent
  generation-1 session. v72 rejects it with
  `Session storage: record (gameplay-mismatch)`, leaving all 99 fixture file hashes
  and nanosecond mtimes unchanged. No conversion, initialization or rewrite.
- Python/JSON/embedded CI Python syntax, local Markdown file links, immutable
  source inventory/current architecture hash and diff whitespace checks pass.
  The other 48 Python test files change only exact base dependencies.

These are synthetic checks. Linux/GCC, Windows/MSVC and hosted full CI are
configured, not executed for v72 here. Native interactive/full-retail journeys,
physical input/audio, complete localized journeys and recurring custom gameplay/
save/reload remain open. The broader plan stays active.

Next: **L1c8 initial-loading choreography**, retiring the remaining Initial UI
Lua API from shared LoadingSequence before later boot/Desktop ownership work.

### L1c8 C++ initial loading, complete locally, 2026-11-07

LoadingSequence now owns both Initial and Gateway choreography in C++. Initial
retains the native scene/wait/movement/digit/caption/cue phases, cancellation,
Return and About intent. A shared digit mechanism keeps each sequence's distinct
number, timings and sounds. Frontend retains preferences/music, audio execution
and checked destination publication; later world/session creation stays put.
The Initial behavior/module, five feature flags and remaining LoadingSequence
VM/hosts retire under base 0.73.0/runtime v73, leaving 26 behaviors/modules.
Catalog IDs remain localizable without replacing UI flow or gameplay identity.
Late caption/resource failure retains accepted controls/feedback and discards
staged effects. No new game rule or persisted Lua state is introduced.

[Evidence](docs/evidence/cpp-initial-loading.md) records fresh exact-program
NewGameClick/Create, Script30/31/92/32, PhoneDialler, App::Update, timer-order and
sound reads. x87 disassembly confirms truncation and >109-ms digit gating.
The source checkout remains clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e;
all 153 captured hashes and six recovery inputs match. No source code imported.

Downstream fixtures drive real Initial loading instead of Lua handoff shortcuts.
Earlier start times preserve later screen/session clock epochs without runtime
rebasing. Failed-restore checks dispose state at Loading entry, then drive About.
Checkpoint compatibility now uses the existing custom gateway-coordinate rule
rather than depending on the retired UI shortcut for gameplay identity.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- CMake 3.28.4 Debug builds pass: the first four targets, the same 48-target set
  recorded in L1c7, and the final three-target fixture rebuild. All installed
  binaries and executables needed by the focused contracts are built. Commands
  use `uv run --no-project --with cmake==3.28.4 cmake --build --preset dev`,
  `--parallel 2`, and task-scoped `caffeinate -is`. The final targets are
  gateway-selection-contract, initial-loading-contract and login-restore-contract.
- All 43 selected contracts have current passing results. The first three-test
  run found an incorrect exact-midpoint grapheme expectation: native binary32
  rate rounds just below one. The test samples one ms later; runtime arithmetic
  is unchanged. The 43-test batch then passed 41 in 428.04 seconds and exposed
  the two obsolete shortcut assumptions described above. After correction and
  rebuild, the three serial reruns pass in 30.74 seconds. Forty unaffected batch
  passes plus those three cover the selected set. This is not a fresh single
  green batch or the full 139-test suite. Exact CTest commands:

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract)$'
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 1 --output-on-failure -R '^(gateway-selection-contract|initial-loading-contract|login-restore-contract)$'
```

- `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/initial_loading.py build/dev/hacker-elite.app/Contents/MacOS/hacker-elite build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --contract build/dev/initial-loading-contract`
  passes with Cocoa/Metal at the existing 90-second contract deadline. The
  failed-entry diagnostic is an expected negative. Timings, pixels, both resource
  variants, French/pseudo text, late failure, cancellation and handoff are checked.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1c8 install'`.
  All 93 source pack/example files and five added license/provenance inputs match
  installed bytes. initial_loading.lua is absent. Source and installed probes
  agree on runtime v73, 26 providers and gameplay SHA-256:
  `059900a12429f3e492332f3010f4b5cdf2c4ca79eeb2ed7838b24db6226f15c3`.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/initial_loading.py '/tmp/hacker élite L1c8 install/hacker-elite.app/Contents/MacOS/hacker-elite' '/tmp/hacker élite L1c8 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1c8 install/share/hacker-elite/packs/org.hackerelite.base' --contract build/dev/initial-loading-contract`
  passes the installed-content contract. The same command without `--contract`
  and its executable argument passes both app tests: startup/close and rejection
  of all five retired flags plus the old target. Disposable profile/preferences
  bytes and nanosecond mtimes stay unchanged, and retired storage stays empty.
- The retained v72 installation creates and reloads an independent generation-1
  session. The first baseline attempt timed out at 40 seconds during high host
  load; a fresh retry at the same deadline passes both operations. v73 rejects
  the fixture with `Session storage: record (gameplay-mismatch)` and preserves
  all 98 file hashes/mtimes. No conversion, initialization or rewrite occurs.
- Python/JSON and embedded CI Python syntax, local Markdown links, the behavior
  registry, immutable source inventory/current architecture hash and diff checks
  pass. Forty-seven files contain only exact dependency/runtime-version changes.
  Installed CI adds the retired-module absence check. No deadline changed.

These are synthetic checks. Linux/GCC, Windows/MSVC and hosted full CI remain
configured, not executed for v73 here. Native Uplink interactive/full-retail
journeys, physical input/IME/audio, whole-language acceptance and recurring custom
gameplay/save/reload remain open. The broader plan stays active.

Next: **L1c9 boot choreography**, moving the remaining boot UX Lua into GatewayBoot
while preserving reveal/animation/cue timing and checked Desktop publication.

### L1c9 C++ gateway boot, complete locally, 2026-11-07

GatewayBoot now owns the fixed download/package/check/cue sequence and completion
intent. The boot behavior/module, two feature flags and VM/hosts retire under
base 0.74.0/runtime v74, leaving 25 behaviors/modules. Fixed boot.* catalogs and
shared Return text remain localizable. Game rules/world state do not move here.
Frontend retains checked session publication, completion saves, Desktop preparation
and explicit retry without replaying animation or audio.

The first download title/typed percent/tooltips preflight before candidate
publication; the blank wait and resize still begin at their actual dispatch.
Later package/check failures discard staged rows/audio, freeze the accepted frame
and retain feedback/Return. [Evidence](docs/evidence/cpp-gateway-boot.md) records
fresh Script36/40/41/42, timer/resize/sound reads and Script40 x87 disassembly,
including previous-frame sampling, all eighteen bands, fourteen rows and two
terminal waits. The read-only source remains clean at
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e; all 153 captured hashes match. Five
slice inputs are recorded; no source implementation is imported.

Fast-boot replacement packs are removed. Dependent fixtures drive real boot with
earlier whole-prelude times so Desktop/session clocks keep their existing epoch.
Publication adds measured preparation/save time; the first blank-phase sample is
therefore deliberately late and asserts that download starts. Further assertions
require row 13 before completion. Direct controller tests retain exact deadlines.
Audio fixtures clear earlier voices immediately before completion to keep failed
publication/retry cues observable. Return cancellation stages a real first-row cue
and proves it never reaches the executor after the owner is discarded.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- The same 48-target Debug set recorded in L1c7/L1c8 builds with CMake 3.28.4,
  preset dev and `--parallel 2`, without compiler warnings. The final fixture
  rebuild also passes:
  `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target desktop-contract notification-sounds-contract startup-routing-contract gateway-sounds-contract session-startup-contract --parallel 2`.
  All installed binaries and the selected contract executables are built.
- All 43 selected contracts have current passing results. The first batch passed
  39 in 243.39 seconds and exposed four fixture failures: the initial 101-ms
  sample assumed publication had no elapsed preparation/save time. That left boot
  unfinished in Desktop, startup and sound tests. The corrected late first sample
  and phase assertions preserve the real timer contract. Five rebuilt serial
  reruns pass in 119.00 seconds. Thirty-eight unaffected first passes plus these
  five cover the selected set; this is not a fresh single green batch or the full
  139-test suite. Exact commands:

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract)$'
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 1 --output-on-failure -R '^(desktop-contract|notification-sounds-contract|startup-routing-contract|gateway-sounds-contract|session-startup-contract)$'
```

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/gateway_boot.py build/dev/gateway-boot-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes the contract and four source app launches: login startup/close, both
  retired feature flags and the retired target. Disposable profile bytes/mtimes
  and the empty preference directory stay unchanged.
- `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/gateway_boot.py build/dev/gateway-boot-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal at the existing 120-second deadline. Timing/resize,
  package/check/OK order, pixels, French typed percent, retained catalogs,
  preparation/late failure and cancellation are covered.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1c9 install'`.
  All 92 source pack/example files and five added license/provenance inputs match
  installed bytes. gateway_boot.lua is absent. Source and installed probes agree
  on runtime v74, 25 providers and gameplay SHA-256:
  `e7b7f376e5e93d3e7bc438e79ac9f6b15f7fcb4f1840c287bd10d3e022cc2d2a`.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/gateway_boot.py build/dev/gateway-boot-contract '/tmp/hacker élite L1c9 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1c9 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1c9 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes the installed-content contract and app startup/rejection checks at normal
  deadlines. Native contract binaries are not installed; this uses the built
  contract with installed data/content and the installed application.
- The retained v73 installation creates and reloads an independent generation-1
  session. v74 rejects it with `Session storage: record (gameplay-mismatch)` and
  preserves all 97 fixture file hashes and nanosecond mtimes. No conversion,
  initialization or rewrite occurs.
- Python/JSON and embedded CI Python syntax, local Markdown links, the 25-rule
  registry, immutable source inventory/current architecture hash and diff checks
  pass. Forty-eight files change only exact dependency/runtime versions. CI adds
  retired-module absence and installed-app rejection checks. No deadline changed.

These are synthetic checks. Linux/GCC, Windows/MSVC and hosted full CI remain
configured, not executed for v74 here. Native Uplink interactive/full-retail,
physical input/IME/audio, whole-language and recurring custom gameplay/save/reload
acceptance remain open. The broader plan stays active.

Next: **L1d1 Desktop header**, moving desktop.header into HudHeader C++ ownership
while preserving native geometry, displayed date/time/status, catalogs and drawing.
Game clock and simulation rules keep their separate owners.

### L1d1 C++ Desktop header, complete locally, 2026-11-07

HudHeader now owns speed selection, pause/resume and logoff intent in C++.
The header behavior/module, feature flag and VM/hosts retire under base
0.75.0/runtime v75, leaving 24 behaviors/modules. Date/location formatting,
images, clipping and shared UI ownership retain their existing C++ paths.
Game clock updates, checked saves/disconnection and logoff audio keep their
separate owners. No new game rule or persistent provider state is added.

Fixed hud.* catalogs remain localizable. Pause text/dialog callbacks prepare
before speed zero commits; title and Close resume at one. Other shared dialogs
block header input. Saved zero opens no modal; stored four remains valid without
a selected visible icon. Late pause-text failure preserves accepted speed and
shows common feedback. Weak callbacks and identity-scoped cancellation preserve
unrelated controls/dialogs and replacement registrations.

[Evidence](docs/evidence/cpp-hud-header.md) records fresh exact-program HUD
Create/Update, Pause/UnPause, SpeedClick/Draw, MainMenuClick/CloseGame and
Game::SetGameSpeed reads. SetGameSpeed writes only speed and does not reset the
clock boundary. Native geometry/text/draw contracts and the prior standalone
atomic-pause adaptation remain. The source checkout is clean at
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e; all 153 captured hashes and five slice
inputs match. No source implementation is imported.

The old custom-header counter fixture is removed. Desktop integration now checks
fixed speed selection and its shared pause/Close routing. The independent selected
game-clock invocation check remains. Header contracts retain native controls,
clock/date/location, pressed/opaque pixels, clip restoration, both pause responses,
logoff targets, modal blockers, preparation errors and cancellation. French pause/pseudo-date
catalogs, pause title/body failure, stored four and retired-API checks replace
obsolete custom UI routing/budget tests.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- The 49-target Debug build passes without compiler warnings: the 48-target set
  recorded in L1c7/L1c8 plus hud-header-contract. Command uses
  `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target` with those named targets and `--parallel 2`.
  All installed binaries and selected contract executables are built.
- The 44-test focused CTest batch passes in 290.51 seconds. Final review then
  retained the pseudo-date rendering path previously reached through custom
  header fixtures. The updated header target rebuilds without warnings and passes in 9.71 seconds
  with `SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --output-on-failure -R '^hud-header-contract$'`.
  The source-app, Cocoa/Metal and installed-app checks below also pass again
  after this addition. This is not the full 139-test suite. Batch command:

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract|hud-header-contract)$'
```

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/hud_header.py build/dev/hud-header-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes the contract and three app launches: login startup/close, retired feature
  rejection and retired target rejection. Disposable profile bytes/mtimes and
  the empty preferences directory stay unchanged.
- `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/hud_header.py build/dev/hud-header-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal at the existing 130-second deadline. Injected SDL events,
  rendering, translated pause, failure isolation and ownership are checked.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1d1 install'`.
  All 91 source pack/example files and five added license/provenance inputs match
  installed bytes. desktop_header.lua is absent. Source and installed probes
  agree on runtime v75, 24 providers and gameplay SHA-256:
  `4d0c246494bb62a70c425f7bab2afc1b8692c81b139aa77b10899e3f04ff17c1`.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/hud_header.py build/dev/hud-header-contract '/tmp/hacker élite L1d1 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1d1 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1d1 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes the installed-content contract and app checks at normal deadlines.
  Contract binaries are not installed; this uses the built contract with installed
  data/content and the installed application.
- The retained v74 installation creates and reloads an independent generation-1
  session. v75 rejects it with `Session storage: record (gameplay-mismatch)` and
  preserves all 96 fixture file hashes and nanosecond mtimes. No conversion,
  initialization or rewrite occurs.
- Python/JSON and embedded CI Python syntax, local Markdown links, the 24-rule
  registry, immutable source inventory/current architecture hash and diff checks
  pass. Forty-eight files change only exact dependency/runtime versions. CI adds
  retired-module absence and installed-app rejection checks. No deadline changed.

These are synthetic checks. Linux/GCC, Windows/MSVC and hosted full CI remain
configured, not executed for v75 here. Native Uplink interactive/full-retail,
physical input/IME/audio, whole-language and recurring custom gameplay/save/reload
acceptance remain open. The broader plan stays active.

Next: **L1d2 Desktop toolbar**, moving desktop.toolbar into HudToolbar C++ ownership
while preserving expansion/movement, selection intents, catalogs and cancellation.
Pane game rules keep their separate owners.

### L1d2 C++ Desktop toolbar, complete locally, 2026-11-07

HudToolbar owns fixed 200/300/400/500/600-ms movement, same-button local close
and independent software-toggle intent in C++. Shared modal/pending guards,
destination acknowledgement, catalog preparation, selected images, opaque RGB,
clock rebasing/wrap and identity-scoped cancellation retain their existing owners.
The toolbar never opens destinations or mutates sessions, RNG, clocks or saves.
Desktop navigation and pane/launcher consumers remain separate pending migrations.

Retired desktop.toolbar, desktop-toolbar-v1, its VM/hosts and obsolete event-time,
provider/error methods. Base 0.76.0/runtime org.hackerelite.lua-5.5.1.v76 leave 23
behaviors/modules: four game rules/data, seventeen pending C++ services/controllers
and two mixed cases. v75 sessions reject unchanged; no conversion, game rule,
provider state or save wire/schema change is added. Catalog-only contributions
preserve current gameplay identity.

[Evidence](docs/evidence/cpp-hud-toolbar.md) records fresh exact-program HUD
create/highlight/unhighlight, five pane clicks, software toggle, Ecl registration/
update and movement assembly. Native stored-float multiplication/truncation and
fixed durations are confirmed. Integer UI-clock/fractional-time limits remain.
The source checkout stays clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e;
all 153 captured hashes and four slice inputs match. No source code is imported.

The toolbar contract keeps native geometry/movement and image-state checks,
same-button closing, independent software intent, pending retention, modal guards,
preparation failures and cancellation. Frozen French/pseudo text and failed-tooltip
preparation replace custom UI-routing/duration/budget cases. Old feature and
replacement-target packs reject. Desktop integration retains the real consumers.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- The 50-target Debug build passes without compiler warnings: the 49-target set
  recorded in L1d1 plus hud-toolbar-contract. The invocation is
  `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target`
  with that target set and `--parallel 2`. All installed binaries are built.
- All 45 focused CTest checks pass in 303.57 seconds, including header/toolbar,
  Desktop, session publication/storage/compatibility, catalogs and onboarding flows.
  This is not the full 139-test suite. Exact batch command:

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract|hud-header-contract|hud-toolbar-contract)$'
```

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/hud_toolbar.py build/dev/hud-toolbar-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes the contract and three app launches: login startup/close, retired feature
  rejection and retired target rejection. Disposable profile bytes/mtimes and
  the empty preferences directory remain unchanged.
- `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/hud_toolbar.py build/dev/hud-toolbar-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal at the existing 130-second contract deadline. Injected
  SDL events, pixels, catalogs and shared ownership are checked.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1d2 install'`.
  All 90 source pack/example files and five added license/provenance inputs match
  installed bytes. desktop_toolbar.lua is absent. Source/installed probes agree
  on runtime v76, 23 providers and gameplay SHA-256:
  `924759365ff2900f9100cfa5084b04e81304339c75a02b244ea015113333b06d`.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/hud_toolbar.py build/dev/hud-toolbar-contract '/tmp/hacker élite L1d2 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1d2 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1d2 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes the installed-content contract and app checks. Contract binaries are not
  installed; this uses the built contract with installed content/data and app.
- The retained v75 installation creates and reloads an independent generation-1
  session. v76 rejects it with `Session storage: record (gameplay-mismatch)` and
  preserves all 95 fixture file hashes and nanosecond mtimes.
- Python/JSON and embedded CI Python syntax, local Markdown links, the 23-entry
  behavior registry, immutable source inventory/current architecture hash and
  diff checks pass. Forty-nine files change only exact dependency/runtime versions.
  CI adds retired-module absence and installed-app rejection checks. No test
  deadline changes.

These checks use synthetic inputs. Linux/GCC, Windows/MSVC and hosted full CI
remain configured, not executed for v76 here. Native Uplink interactive/full-retail,
physical input/IME/audio, fractional-time and whole-language parity remain open.
Recurring custom gameplay/save/reload acceptance is still required; the broader
plan stays active.

Next: **L1d3 Desktop notifications**, moving desktop.notifications into C++ while
preserving icon identity/order, arrival/reflow movement, localized hover,
selection/open/close intents and cancellation. Message delivery/game rules keep
their separate owners.

### L1d3 C++ Desktop notifications, complete locally, 2026-11-07

HudNotifications owns fixed 1000-ms arrivals, 300-ms deferred mission reflow,
selected-icon open/close and one newmail.wav cue at quarter gain per new control.
Mail precedes missions; compaction preserves mail geometry and rebinds identities.
Frozen catalogs, producer-scoped SessionText, publication/ID guards, modal/pending
checks, selected images/clipping, independent UI movement and cancellation retain
their owners. Positive-speed refresh, atomic row/cue preflight, 512 pending cues,
publication/start and boot-save retry contracts remain. Delivery and mission rules
stay separate; no clock/RNG/save mutation is added.

Retired desktop.notifications, both notification feature flags and all of its VM
exports/hosts. Base 0.77.0/runtime org.hackerelite.lua-5.5.1.v77 leave 22 modules:
four game rules/data, sixteen pending C++ controllers/services and two mixed cases.
v76 sessions reject unchanged; no conversion, game rule, provider state or save
wire/schema change is added. Catalog-only changes preserve current identity.

[Evidence](docs/evidence/cpp-hud-notifications.md) records fresh exact-program HUD
Update, EmailClick/MissionClick, EmailHighlight/MissionHighlight and SgPlaySound
reads. Existing movement/draw and quarter-gain/shared playback evidence remain
linked with their integer-clock and unavailable-key retry limits. The source
checkout stays clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e; all 153 captured
hashes and six slice inputs match. No source implementation is imported.

The notification contracts retain ordering, motion, selected image/clip, live
hover, compaction, stale callbacks/requests, pause, wrap, shared ownership and
cancellation. French/pseudo catalogs and failed generic-tooltip preparation replace
custom UI-flow cases. Late mission-text preflight checks no partial rows/cues,
unchanged state/storage, pending-request discard and accepted movement completion.
Sound contracts retain 512-row/overflow bounds, dummy-device PCM, failed boot-save
publication, explicit retry, immediate service and restore without duplicate cues.
Retired feature, sound-feature and replacement-target packs reject.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- The 51-target Debug build passes without compiler warnings: the 50-target set
  recorded in L1d2 plus hud-notifications-contract. Invocation uses
  `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target`
  with that set and `--parallel 2`. All installed binaries are built.
- All 46 focused CTest checks pass in 276.94 seconds, including HUD controls,
  notification audio, Desktop, sessions/storage/compatibility, catalogs and
  onboarding flows. This is not the full 139-test suite. Exact batch command:

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract|hud-header-contract|hud-toolbar-contract|hud-notifications-contract)$'
```

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/hud_notifications.py build/dev/hud-notifications-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes the contract and four app launches: login startup/close and three retired
  API rejections. Disposable profile bytes/mtimes and empty preferences remain
  unchanged.
- `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/hud_notifications.py build/dev/hud-notifications-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal at the existing 130-second deadline. Injected SDL events,
  pixels, translated hover and shared ownership are checked.
- Fresh install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1d3 install'`.
  All 89 source pack/example files and five added license/provenance inputs match
  installed bytes. desktop_notifications.lua is absent. Source/installed probes
  agree on runtime v77, 22 providers and gameplay SHA-256:
  `05424d612e1ddecfed4ea7d348e64990041cfde3b24a9c7c91dbe20e41989cf1`.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/hud_notifications.py build/dev/hud-notifications-contract '/tmp/hacker élite L1d3 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1d3 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1d3 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes the installed-content contract/app checks. Contract binaries are not
  installed; this uses the built contract with installed content/data and app.
- A retained v76 installation creates and reloads an independent generation-1
  session. v77 rejects it with `Session storage: record (gameplay-mismatch)` and
  preserves all 94 fixture file hashes and nanosecond mtimes.
- Python/JSON and embedded CI Python syntax, local Markdown links, the 22-entry
  behavior registry, immutable source inventory/current architecture hash and
  diff checks pass. Forty-eight files change only exact dependency/runtime versions.
  CI adds retired-module absence and installed-app rejection checks. No test
  deadline changes.

These checks use synthetic inputs. Linux/GCC, Windows/MSVC and hosted full CI
remain configured, not executed for v77 here. Native Uplink interactive/full-retail,
physical input/IME/audible output, fractional-time and whole-language parity remain
open. Recurring custom gameplay/save/reload acceptance remains required; the
broader plan stays active.

Next: **L1d4 Desktop compact map**, moving desktop.compact-map into C++ while
preserving hover/projection, route drawing/animation, expand/disconnect intents,
catalogs and cancellation. Route/connection consumers and world rules keep their
separate owners.

### L1d4 C++ Desktop compact map, complete locally, 2026-11-07

CompactMap owns strict elapsed >100-ms pacing, one stipple phase per eligible
update, map/corner expansion and connected-strip disconnect intent in C++.
Pause retains the boundary and resume never catches up multiple phases. Frozen
catalogs, bitmap/projection/drawing, route/publication guards, pending/modal checks
and cancellation retain their owners. Desktop keeps mode publication, shared
phase/boundary and checked connection consumers. No route/time/RNG/save mutation
or audio is added to this component.

Retired desktop.compact-map, desktop-compact-map-v1 and its VM/hosts under base
0.78.0/runtime org.hackerelite.lua-5.5.1.v78. Twenty-one modules remain: four game
rules/data, fifteen pending C++ controllers/services and two mixed cases.
v77 sessions reject unchanged; no conversion, rule/provider state or save wire/
schema change is added. Catalog-only changes preserve current gameplay identity.

[Evidence](docs/evidence/cpp-compact-map.md) records fresh exact-program small
creation, Update/CycleStipplePattern, FullScreenClick and ConnectDraw/MouseDown/
MouseMove/Click. Update assembly confirms truncation and the strict threshold.
Prior projection/raster adapters remain; native phase reset across logins is not
established. Standalone initialization and tested mode handoff remain unchanged.
The source stays clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e; all 153 captured
hashes and five slice inputs match. No source implementation is imported.

The compact contract retains both bitmaps, geometry/pixels, candidate/live route,
marker/stipple/border/clipping, timing/pause/wrap, conditional strip input,
ownership and unchanged storage. French/pseudo catalogs, failed label/tooltips
and retired feature/target packs replace custom compact UI cases. Map handoff
keeps visible phase/boundary and registration identity checks. Gateway layout now
checks hidden/retained phase and resumed pacing directly; the independent selected
expanded-provider lifetime test remains.

Checks on x86_64 macOS 26.7.1 with AppleClang 21.0.0:

- The 54-target Debug build passes without compiler warnings: the 51-target set
  recorded in L1d3 plus compact-map-contract, map-handoff-contract and
  gateway-layout-contract. Invocation uses
  `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target`
  with that set and `--parallel 2`. All installed binaries are built.
- All 49 focused CTest checks pass in 318.88 seconds, including compact/map-mode/
  layout, Desktop, HUD, sessions/storage/compatibility, catalogs and onboarding.
  This is not the full 139-test suite. Exact batch command:

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract|hud-header-contract|hud-toolbar-contract|hud-notifications-contract|compact-map-contract|map-handoff-contract|gateway-layout-contract)$'
```

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/compact_map.py build/dev/compact-map-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes the contract and three app launches: login startup/close, retired feature
  rejection and retired target rejection. Disposable profile bytes/mtimes and empty
  preferences remain unchanged.
- `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/compact_map.py build/dev/compact-map-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal at the existing 130-second deadline. Injected SDL events,
  pixels, translated input and shared ownership are checked.
- Install passes:
  `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1d4 install'`.
  All 88 source pack/example files and five added license/provenance inputs match
  installed bytes. desktop_compact_map.lua is absent. Source/installed probes agree
  on runtime v78, 21 providers and gameplay SHA-256:
  `7d87798f1bbf29ee6b1097be95a171515c3ae120ce8177b315c1a796a04cf834`.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/compact_map.py build/dev/compact-map-contract '/tmp/hacker élite L1d4 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1d4 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1d4 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes installed-content/app checks. Contract binaries are not installed; this
  uses the built contract with installed content/data and app.
- A retained v77 installation creates and reloads an independent generation-1
  session. v78 rejects it with `Session storage: record (gameplay-mismatch)` and
  preserves all 93 fixture file hashes and nanosecond mtimes.
- Python/JSON and embedded CI Python syntax, local Markdown links, the 21-entry
  behavior registry, immutable source inventory/current architecture hash and
  diff checks pass. Forty-seven files change only exact dependency/runtime versions.
  CI adds retired-module absence and installed-app rejection checks. No test
  deadline changes.

These are synthetic checks. Linux/GCC, Windows/MSVC and hosted full CI remain
configured, not executed for v78 here. Native interactive/full-retail, diagonal
GL/all-resolution, physical input/IME/audio, fractional-time and whole-language
parity remain open. Recurring custom gameplay/save/reload acceptance is still
required; the broader plan stays active.

Next: **L1d5 Desktop expanded map**, moving desktop.expanded-map into C++ while
preserving navigation/hover/status, route editing/snapshots, projection/drawing,
shared timing and cancellation. Connection consumers and game rules keep their
separate owners.

### L1d5 C++ Desktop expanded map, complete locally, 2026-11-07

ExpandedMap owns visibility/color, strict elapsed >200-ms pacing, zoom, route
editing/snapshots, status and connection intents in C++. Pause retains the phase
boundary; eligible updates advance once. Text/control/cue/state preparation,
validation and publication retain their existing ordering and failure isolation.
Desktop retains connection/mode consumers and camera/phase handoff. Frozen map.*
catalogs remain translatable; no UI behavior replacement remains in this owner.

Retired desktop.expanded-map, its module and desktop-expanded-map-v1,
desktop-route-snapshot-v1 and desktop-route-edit-v1 with all VM hosts under base
0.79.0/runtime org.hackerelite.lua-5.5.1.v79. Twenty modules remain: four game
rules/data, fourteen pending C++ controllers/services and two mixed cases.
v78 sessions reject unchanged; there is no converter, new save schema, game rule
or persisted provider state. Catalog-only changes preserve current gameplay
identity. Existing source-derived snapshot persistence remains; native snapshot
ownership/save-file equivalence is not claimed.

[Evidence](docs/evidence/cpp-expanded-map.md) records fresh exact-program layout,
marker, pacing, zoom, location/route, Save/Load/Cancel/Close and caption
reads. Earlier numerical/raster/geometry adapters remain explicitly qualified.
The source remains clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e; all 153 captured
hashes and seven slice inputs match. No source implementation is imported.

Tests retain default rendering, input, timing/pause/wrap, zoom, snapshot/route
order, connected guards, cue gain, temporary controls, publication and ownership.
French/pseudo catalogs, real text-preparation failures and pending cue overflow
replace obsolete custom expanded-provider cases. Map handoff retains direct
camera/phase/control identity and failed destination preparation; separate selected
disconnect cases remain. The first run found an incorrect pseudo-label test
expectation; it now matches the existing catalog and passes.

Checks on x86_64 macOS 26.7.1, AppleClang 21.0.0, CMake 3.28.4:

- The 55-target Debug build passes without compiler warnings. All installed
  binaries are built; a final incremental build includes the corrected test and
  backend reporting. Exact target command:

```sh
caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target base-catalog-contract behavior-lifecycle catalog-format-lifecycle catalog-selection-lifecycle configured-input-contract desktop-contract field-captions-contract gateway-boot-contract gateway-connection-contract gateway-explanation-contract gateway-selection-contract gateway-sounds-contract hacker-elite hacker-elite-audio-probe hacker-elite-catalog-probe hacker-elite-date-probe hacker-elite-font-probe hacker-elite-menu-music-probe hacker-elite-message-probe hacker-elite-music-probe hacker-elite-pack-probe hacker-elite-preferences-probe hacker-elite-probe hacker-elite-profile-probe hacker-elite-script-probe hacker-elite-session-probe hacker-elite-session-storage-probe hacker-elite-shape-probe hacker-elite-sound-probe hacker-elite-text-probe initial-loading-contract loading-sounds-contract login-loading-contract login-restore-contract notification-sounds-contract onboarding-profile-contract public-server-about-contract public-server-membership-contract public-server-menu-contract registration-contract session-autosave-contract session-creation-contract session-exit-contract session-opening-contract session-record-contract session-startup-contract session-storage-contract startup-routing-contract hud-header-contract hud-toolbar-contract hud-notifications-contract compact-map-contract map-handoff-contract gateway-layout-contract expanded-map-contract --parallel 2
```

- All 52 focused CTest checks pass in 401.41 seconds, including expanded-map,
  route edits, mode handoff, disconnect, layout, HUD/Desktop, onboarding, catalogs,
  session/storage and compatibility. This is not the full 139-test suite.

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract|hud-header-contract|hud-toolbar-contract|hud-notifications-contract|compact-map-contract|map-handoff-contract|gateway-layout-contract|expanded-map-contract|route-edit-contract|desktop-disconnect-contract)$'
```

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/expanded_map.py build/dev/expanded-map-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes the component and five app launches: login startup/close, three retired
  feature rejections and retired replacement-target rejection. Disposable profile
  bytes/mtimes and empty preferences remain unchanged.
- `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/expanded_map.py build/dev/expanded-map-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal. No test deadline changes; the driver retains 280 seconds.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1d5 install'`
  passes. All 87 pack/example inputs and five added license/provenance files match
  source bytes. desktop_expanded_map.lua is absent. Source/installed selections
  agree on v79, 20 providers and SHA-256 `27e9004f5aa457f1579a2bd48205afb7ab4d7926690c4f68981519bfef1b39cf`.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/expanded_map.py build/dev/expanded-map-contract '/tmp/hacker élite L1d5 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1d5 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1d5 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes installed-content/app checks. This uses the built contract executable;
  test executables are not installed.
- A retained v78 installation creates and reloads an independent generation-1
  session. v79 rejects it with `Session storage: record (gameplay-mismatch)` and
  preserves all 92 fixture file hashes and nanosecond mtimes.
- Python/JSON and embedded CI Python syntax, CI YAML, local Markdown links,
  20-entry behavior registry, source inventory/current architecture hash and diff
  checks pass. Forty-seven files change only exact dependency/runtime versions.
  CI adds retired-module absence and installed-app rejection checks; hosted jobs
  were not executed here.

Synthetic events/pixels and authored resources do not prove native interactive/
full-retail, OpenGL/all-resolution, physical input/IME, audible, fractional-time
or whole-language parity. Linux/GCC and Windows/MSVC were not tested for v79.
Recurring custom gameplay/save/reload acceptance remains open; the broader plan
stays active.

Next: **L1d6 Desktop dialler**, moving desktop.dialler into C++ while preserving
digit timing, UI/audio queues, acknowledgement, cancellation and checked connection
handoff. Connection mutation and game permissions keep separate owners.

### L1d6 C++ Desktop dialler, complete locally, 2026-11-07

DesktopDialler owns fixed (100,100) geometry, the zero boundary and strict
elapsed >109-ms pacing, protocol-byte scan/index, prefix/highlight, quarter-gain digit cues
and one-shot completion in C++. Each eligible update consumes at most one valid
digit; invalid tails consume a separate update before completion. Pause retains
the boundary. No onboarding ringout/pickup/acknowledgement stages are added.
Shared PhoneDialler/View and bounded cues retain preparation/publication and
control identity; errors freeze accepted presentation and discard pending work.
Desktop keeps singleton replacement, connection/destination validation and routing
before control removal. The dialler no longer receives ContentSet or activates Lua.

Retired desktop.dialler, its module, desktop-dialler-v1 and all presentation/audio
hosts under base 0.80.0/runtime org.hackerelite.lua-5.5.1.v80. Nineteen modules
remain: four game rules/data, thirteen pending C++ controllers/services and two
mixed cases. v79 sessions reject unchanged; no converter, catalog key, game rule,
provider state or save wire/schema change is added. Catalog-only changes preserve
current identity. Protocol numbers remain untranslated.

[Evidence](docs/evidence/cpp-desktop-dialler.md) records fresh exact-program
PhoneDialler construction/start/create/update/remove, App ownership/update,
positive-speed gating, map caller/continuation and audio reads. Fresh x87/FISTP/
CMP/JLE disassembly confirms truncation and exclusion of 109-ms equality. Existing
uint32 clock, nine preloads and missing-control integrity adapters remain explicit.
The source stays clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e; all 153 captured
hashes and four slice inputs match. No implementation is imported.

The component contract retains default pixels/geometry, timing/large gaps/pause/
wrap, skipped bytes/invalid tails, ownership, callback-before-removal and teardown.
Real cue overflow, cancelled preparation and retired feature/target rejection
replace obsolete custom dialler fixtures. Connection/quick-link checks drive the
real keypad; their separate custom navigation API remains tested, including
completion redial. Missing assets and lost ownership replace script-only failures.
Bank/finance destination consumers remain covered without moving their rules.

Checks on x86_64 macOS 26.7.1, AppleClang 21.0.0, CMake 3.28.4:

- The initial three dialler/connection/quick-link contracts pass. The 59-target
  Debug build passes without compiler warnings; a final incremental build includes
  explicit header dependencies and test edits. All installed binaries are built.

```sh
caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target base-catalog-contract behavior-lifecycle catalog-format-lifecycle catalog-selection-lifecycle configured-input-contract desktop-contract field-captions-contract gateway-boot-contract gateway-connection-contract gateway-explanation-contract gateway-selection-contract gateway-sounds-contract hacker-elite hacker-elite-audio-probe hacker-elite-catalog-probe hacker-elite-date-probe hacker-elite-font-probe hacker-elite-menu-music-probe hacker-elite-message-probe hacker-elite-music-probe hacker-elite-pack-probe hacker-elite-preferences-probe hacker-elite-probe hacker-elite-profile-probe hacker-elite-script-probe hacker-elite-session-probe hacker-elite-session-storage-probe hacker-elite-shape-probe hacker-elite-sound-probe hacker-elite-text-probe initial-loading-contract loading-sounds-contract login-loading-contract login-restore-contract notification-sounds-contract onboarding-profile-contract public-server-about-contract public-server-membership-contract public-server-menu-contract registration-contract session-autosave-contract session-creation-contract session-exit-contract session-opening-contract session-record-contract session-startup-contract session-storage-contract startup-routing-contract hud-header-contract hud-toolbar-contract hud-notifications-contract compact-map-contract map-handoff-contract gateway-layout-contract expanded-map-contract desktop-dialler-contract desktop-connection-contract bank-contract finance-contract --parallel 2
```

- All 57 focused CTest checks pass in 408.17 seconds. This includes dialler,
  map/quick-link connection, bank/finance, both maps/mode handoff, HUD/Desktop,
  onboarding, catalogs, sessions/storage and compatibility; not the full 139 suite.

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract|hud-header-contract|hud-toolbar-contract|hud-notifications-contract|compact-map-contract|map-handoff-contract|gateway-layout-contract|expanded-map-contract|route-edit-contract|desktop-disconnect-contract|desktop-dialler-contract|desktop-connection-contract|desktop-quick-link-contract|bank-contract|finance-contract)$'
```

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/desktop_dialler.py build/dev/desktop-dialler-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes the component and three app launches: login startup/close, retired feature
  rejection and retired replacement-target rejection. Disposable profile bytes/
  mtimes and empty preferences remain unchanged.
- `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/desktop_dialler.py build/dev/desktop-dialler-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal. The driver retains its 150-second deadline; no test
  deadline or system power-setting changes.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1d6 install'`
  passes. All 86 pack/example inputs and five added license/provenance files match
  source bytes. desktop_dialler.lua is absent. Source/installed selections agree
  on v80, 19 providers and SHA-256 `ccf85da747de87bd6d022ef4ead5615ca06a34c1da32593e66ec23fd0148e071`.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/desktop_dialler.py build/dev/desktop-dialler-contract '/tmp/hacker élite L1d6 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1d6 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1d6 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes installed-content/app checks, using the built contract executable.
- A retained v79 installation creates and reloads an independent generation-1
  session. v80 rejects it with `Session storage: record (gameplay-mismatch)` and
  preserves all 91 file hashes and nanosecond mtimes.
- Python/JSON and embedded CI Python syntax, CI YAML, local Markdown links,
  19-entry behavior registry, immutable source inventory/current architecture hash
  and diff checks pass. Forty-seven files change only exact dependency/runtime
  versions. CI adds installed-app rejection checks and retired-module absence;
  hosted jobs were not executed here.

These synthetic checks do not prove native interactive/full-retail, physical
input/IME, audible, full GL/font/fractional-time or whole-language parity.
Linux/GCC and Windows/MSVC were not tested for v80. Recurring custom gameplay/
save/reload acceptance remains open; the broader plan stays active.

Next: **L1d7 Desktop gateway layout**, moving desktop.gateway-layout into C++
while preserving map-mode handoff, gateway captions/icons, control identity,
cancellation and failure isolation. Gateway/world rules keep separate owners.

### L1d7 C++ Desktop gateway layout, complete locally, 2026-11-07

GatewayLayout owns fixed title/tooltips, read-only slot occupancy and Close intent
in C++. CPU/security slots compare installed counts, memory uses integer memory/8,
and modem/power are occupied. Displayed modem bandwidth is capped by the definition.
Numeric CPU formatting and verbatim security labels retain the source-model
adapter. Frozen catalogs, glyph/image preparation and scoped registration preserve
failure isolation. Close retains publication/ownership, modal and pending guards.
Desktop keeps actual map/local/sibling handoff, camera/phase retention and close
audio. No purchase, simulation or session mutation is added.

Retired desktop.gateway-layout, gateway_layout.lua, desktop-gateway-layout-v1 and
all layout VM hosts under base 0.81.0/runtime org.hackerelite.lua-5.5.1.v81.
Eighteen modules remain: four game rules/data, twelve pending C++ controllers/
services and two mixed cases. The separate desktop-layout-v1 navigation API
remains. v80 sessions reject unchanged; no converter, game rule, provider state,
catalog key or save wire/schema change is added. Catalog-only changes preserve
current gameplay identity.

[Evidence](docs/evidence/cpp-gateway-layout.md) records fresh exact-program
Create/Remove/Close and drawing reads, the displayed bandwidth cap, intrinsic
image drawing and HUD selection. Prior scaling/truncation and native-item/CPU
adapters remain qualified. The source stays clean at
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e; all 153 captured hashes and eight consulted
inputs match. No source implementation is imported; copied notices remain.

Default contracts retain geometry, images/pixels, numeric/empty tooltips, hover/
press feedback, inert releases, read-only state, repeated entry, map/local/remote
and dialler ownership, hidden/resumed phase, intrinsic drawing, required-image
failure and cancellation. Combining-text/numeric and pseudo translations, frozen
catalog bytes, failed title/tooltip preparation, registration loss, modal blocking,
one-shot Close and retired-API rejection replace obsolete custom layout cases.
Custom navigation open/close/remote checks retain their separate API.

Checks on x86_64 macOS 26.7.1, AppleClang 21.0.0, CMake 3.28.4:

- The initial layout/hardware contracts pass. The 60-target Debug build passes
  without compiler warnings and builds all installed binaries.

```sh
caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target base-catalog-contract behavior-lifecycle catalog-format-lifecycle catalog-selection-lifecycle configured-input-contract desktop-contract field-captions-contract gateway-boot-contract gateway-connection-contract gateway-explanation-contract gateway-selection-contract gateway-sounds-contract hacker-elite hacker-elite-audio-probe hacker-elite-catalog-probe hacker-elite-date-probe hacker-elite-font-probe hacker-elite-menu-music-probe hacker-elite-message-probe hacker-elite-music-probe hacker-elite-pack-probe hacker-elite-preferences-probe hacker-elite-probe hacker-elite-profile-probe hacker-elite-script-probe hacker-elite-session-probe hacker-elite-session-storage-probe hacker-elite-shape-probe hacker-elite-sound-probe hacker-elite-text-probe initial-loading-contract loading-sounds-contract login-loading-contract login-restore-contract notification-sounds-contract onboarding-profile-contract public-server-about-contract public-server-membership-contract public-server-menu-contract registration-contract session-autosave-contract session-creation-contract session-exit-contract session-opening-contract session-record-contract session-startup-contract session-storage-contract startup-routing-contract hud-header-contract hud-toolbar-contract hud-notifications-contract compact-map-contract map-handoff-contract gateway-layout-contract expanded-map-contract desktop-dialler-contract desktop-connection-contract bank-contract finance-contract hardware-contract --parallel 2
```

- All 58 focused CTest checks pass in 441.18 seconds, including layout/hardware,
  maps and connection consumers, bank/finance, HUD/Desktop, onboarding, catalogs
  and session/storage/compatibility. This is not the full 139-test suite.

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract|hud-header-contract|hud-toolbar-contract|hud-notifications-contract|compact-map-contract|map-handoff-contract|gateway-layout-contract|expanded-map-contract|route-edit-contract|desktop-disconnect-contract|desktop-dialler-contract|desktop-connection-contract|desktop-quick-link-contract|bank-contract|finance-contract|hardware-contract)$'
```

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/gateway_layout.py build/dev/gateway-layout-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes the component and three app launches: login startup/close, retired feature
  and retired replacement-target rejection. Disposable profile bytes/mtimes and
  empty preferences remain unchanged.
- `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/gateway_layout.py build/dev/gateway-layout-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal. The driver retains 280 seconds; no deadlines change.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1d7 install'`
  passes. All 85 pack/example inputs and five added license/provenance files match
  source bytes. gateway_layout.lua is absent. Source/installed selections agree
  on v81, 18 providers and SHA-256 `a22d965379a6303398d239f9b30713a5e1c741c40f3360b4c2d26260e2bbd60b`.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/gateway_layout.py build/dev/gateway-layout-contract '/tmp/hacker élite L1d7 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1d7 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1d7 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes installed-content/app checks, using the built contract executable.
- A retained v80 installation creates and reloads an independent generation-1
  session. v81 rejects it with `Session storage: record (gameplay-mismatch)` and
  preserves all 90 file hashes and nanosecond mtimes.
- Python/JSON and embedded CI Python syntax, CI YAML, local Markdown links,
  18-entry registry, immutable source inventory/current architecture hash and diff
  checks pass. Forty-nine files change only exact dependency/runtime versions.
  CI adds installed-app rejection and retired-module absence; hosted jobs were
  not executed here.

Synthetic checks do not establish native interactive/full-retail, full GL/font/
all-resolution, physical input/IME, audible or whole-language parity. Linux/GCC
and Windows/MSVC were not tested for v81. Recurring custom gameplay/save/reload
acceptance remains open; the broader plan stays active.

Next: **L1d8 Hardware pane**, moving desktop.hardware into C++ while preserving
catalog formatting, read-only inventory rows, Close/View Gateway intents, shared
modals, lifetime and failure isolation. Hardware/world rules keep separate owners.

### L1d8 C++ Hardware pane, complete locally, 2026-11-07

HardwarePane owns read-only CPU totals, displayed bandwidth cap, ordered/empty
inventory captions, reveal timing and fixed Close/View Gateway intents in C++.
It retains the entry snapshot and UI-clock animation while game time is paused.
Frozen catalogs and full-target/glyph/tooltip preparation precede registration;
changed caption prefixes prepare together before publication. Failure stops
captions/intents and reports once; cancellation removes owned controls/dialogs.
Desktop keeps lazy metadata, navigation, pane/map/sibling handoff and close audio.
Hardware/world rules, purchases and native item identities remain separate.

Retired desktop.hardware, desktop_hardware.lua, desktop-hardware-v1 and all eight
VM hosts under base 0.82.0/runtime org.hackerelite.lua-5.5.1.v82. Seventeen modules
remain: four game rules/data, eleven pending C++ controllers/services and two mixed
cases. v81 sessions reject unchanged; no converter, game rule, provider state,
catalog key or save wire/schema change is added. Catalog-only changes preserve
current gameplay identity. Historical API descriptions are marked as retired.

[Evidence](docs/evidence/cpp-hardware-pane.md) records fresh exact-program toolbar/
local screen, create, CPU/bandwidth, caption, text/mini-title and action reads.
Numeric CPUs and ordered security/upgrade labels retain the source-model adapter;
no native item-catalog or HUD-bitfield recovery is claimed. The source stays clean
at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e; all 153 captured hashes and nine consulted
inputs match. No source implementation is imported; copied notices remain.

Default contracts retain totals/caps, nonempty/empty line endings, entry snapshot,
1000-ms devices and default 50-ms caption duration, paused UI reveal, bounded lists,
modal/sibling/finance/layout/map ownership, cached/malformed/missing metadata,
mini-title pixel baseline and unchanged session/storage. Translation tests check
combining-grapheme prefixes, title/empty labels, frozen catalogs and unchanged
gameplay identity. Preparation failures preserve the prior pane; ownership loss
freezes captions, reports once and prevents late intents. Fixed intents are one-shot
and retain a pending request. Retired feature/target rejection replaces obsolete
custom hardware-VM cases. Separate custom navigation APIs remain.

Checks on x86_64 macOS 26.7.1, AppleClang 21.0.0, CMake 3.28.4:

- The 60-target Debug build passes without compiler warnings, including all
  installed binaries. An incremental rebuild includes the added duration/frozen
  catalog checks.

```sh
caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target base-catalog-contract behavior-lifecycle catalog-format-lifecycle catalog-selection-lifecycle configured-input-contract desktop-contract field-captions-contract gateway-boot-contract gateway-connection-contract gateway-explanation-contract gateway-selection-contract gateway-sounds-contract hacker-elite hacker-elite-audio-probe hacker-elite-catalog-probe hacker-elite-date-probe hacker-elite-font-probe hacker-elite-menu-music-probe hacker-elite-message-probe hacker-elite-music-probe hacker-elite-pack-probe hacker-elite-preferences-probe hacker-elite-probe hacker-elite-profile-probe hacker-elite-script-probe hacker-elite-session-probe hacker-elite-session-storage-probe hacker-elite-shape-probe hacker-elite-sound-probe hacker-elite-text-probe initial-loading-contract loading-sounds-contract login-loading-contract login-restore-contract notification-sounds-contract onboarding-profile-contract public-server-about-contract public-server-membership-contract public-server-menu-contract registration-contract session-autosave-contract session-creation-contract session-exit-contract session-opening-contract session-record-contract session-startup-contract session-storage-contract startup-routing-contract hud-header-contract hud-toolbar-contract hud-notifications-contract compact-map-contract map-handoff-contract gateway-layout-contract expanded-map-contract desktop-dialler-contract desktop-connection-contract bank-contract finance-contract hardware-contract --parallel 2
```

- All 58 focused CTest checks pass in 530.48 seconds, including hardware/layout,
  maps and connection consumers, bank/finance, HUD/Desktop, onboarding, catalogs
  and session/storage/compatibility. This is not the full 139-test suite.

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract|hud-header-contract|hud-toolbar-contract|hud-notifications-contract|compact-map-contract|map-handoff-contract|gateway-layout-contract|expanded-map-contract|route-edit-contract|desktop-disconnect-contract|desktop-dialler-contract|desktop-connection-contract|desktop-quick-link-contract|bank-contract|finance-contract|hardware-contract)$'
```

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/hardware.py build/dev/hardware-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes the component and three app launches: login startup/close, retired feature
  and retired replacement-target rejection. Disposable profile bytes/mtimes and
  empty preferences remain unchanged.
- `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/hardware.py build/dev/hardware-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal. The driver retains 280 seconds; no deadlines change.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1d8 install'`
  passes. All 84 pack/example inputs and five added license/provenance files match
  source bytes. desktop_hardware.lua is absent. Source/installed selections agree
  on v82, 17 providers and SHA-256 `0d0a691a867b24c272c6e1cdcd367d9bd1f73b8480ec5af992be4b850562d9a6`.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/hardware.py build/dev/hardware-contract '/tmp/hacker élite L1d8 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1d8 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1d8 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes installed-content/app checks, using the built contract executable.
- A retained v81 installation creates and reloads an independent generation-1
  session. v82 rejects it with `Session storage: record (gameplay-mismatch)` and
  preserves all 89 file hashes and nanosecond mtimes.
- Python/JSON and embedded CI Python syntax, CI YAML, local Markdown links,
  17-entry registry, immutable source inventory/current architecture hash and diff
  checks pass. Fifty files change only exact dependency/runtime versions. CI adds
  installed-app rejection and retired-module absence; hosted jobs were not run.

Synthetic checks do not establish native interactive/full-retail, full GL/font/
all-resolution, physical input/IME, audible or whole-language parity. Linux/GCC
and Windows/MSVC were not tested for v82. Recurring custom gameplay/save/reload
acceptance remains open; the broader plan stays active.

Next: **L1d9 Memory pane**, moving desktop.memory into C++ while preserving
read-only slot/group presentation, scrolling, retained selection, localization,
shared ownership and failure isolation. Task execution and world rules stay
separate.

### L1d9 C++ Memory pane, complete locally, 2026-11-07

MemoryPane owns read-only slot/group lookup, numeric/file captions, first/last
outlines, hover and Close in C++. It prepares a complete page before publishing
capacity/rows and retains snapshot/offset/thumb rollback on failure. Frozen
catalogs, images, scoped control/dialog ownership and cancellation keep their
boundaries. Only source-model empty/program palettes remain. Desktop retains
navigation, view state across local panes, sibling/map/layout/dialler ownership and
close audio. Inventory polling pauses with game time; scrolling/hover stay live.
Native task targeting, special highlights and other file types remain unsupported.

Retired desktop.memory, desktop_memory.lua, desktop-memory-v1, three exports and
all twelve query/presentation/action hosts under base 0.83.0/runtime
org.hackerelite.lua-5.5.1.v83. Sixteen modules remain: four game rules/data, ten
pending C++ controllers/services and two mixed cases. v82 sessions reject unchanged;
no converter, game rule, provider state, catalog key, formatter style or save wire/
schema change is added. Catalog-only changes preserve current gameplay identity.

[Evidence](docs/evidence/cpp-memory-pane.md) records fresh exact-program toolbar/
local screen, memory create/update/scroll/removal, block drawing/highlight/click,
title callback, DataBank lookup and separate TaskManager target reads. The
software-only interval model, versions beyond the native five-byte buffer,
all-field refresh and source pixel adapters remain qualified. The source stays
clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e; all 153 captured hashes and nine
consulted inputs match. No source implementation is imported; notices remain.

Default contracts retain geometry, group/continuation pixels, direct caption
alpha/baseline and rounding, offset/group restoration, paused polling/scrolling,
modal grab release, sibling/map/layout/dialler handoff, bounded inventory,
capacity*5 text, missing-image isolation and cancellation. A catalog-only fixture
hides labels for direct-font comparison. Real glyph-preparation failures replace
VM-error fixtures and check prior-pane retention, scroll/page/thumb rollback and
current-time poll feedback. Frozen combining-text catalogs preserve gameplay
identity. Fixed Close, modal/registration ownership and retired-API rejection
replace custom UI-provider cases; separate navigation APIs remain.

Checks on x86_64 macOS 26.7.1, AppleClang 21.0.0, CMake 3.28.4:

- The 61-target Debug build passes without compiler warnings and includes all
  installed binaries plus memory-contract.

```sh
caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target base-catalog-contract behavior-lifecycle catalog-format-lifecycle catalog-selection-lifecycle configured-input-contract desktop-contract field-captions-contract gateway-boot-contract gateway-connection-contract gateway-explanation-contract gateway-selection-contract gateway-sounds-contract hacker-elite hacker-elite-audio-probe hacker-elite-catalog-probe hacker-elite-date-probe hacker-elite-font-probe hacker-elite-menu-music-probe hacker-elite-message-probe hacker-elite-music-probe hacker-elite-pack-probe hacker-elite-preferences-probe hacker-elite-probe hacker-elite-profile-probe hacker-elite-script-probe hacker-elite-session-probe hacker-elite-session-storage-probe hacker-elite-shape-probe hacker-elite-sound-probe hacker-elite-text-probe initial-loading-contract loading-sounds-contract login-loading-contract login-restore-contract notification-sounds-contract onboarding-profile-contract public-server-about-contract public-server-membership-contract public-server-menu-contract registration-contract session-autosave-contract session-creation-contract session-exit-contract session-opening-contract session-record-contract session-startup-contract session-storage-contract startup-routing-contract hud-header-contract hud-toolbar-contract hud-notifications-contract compact-map-contract map-handoff-contract gateway-layout-contract expanded-map-contract desktop-dialler-contract desktop-connection-contract bank-contract finance-contract hardware-contract memory-contract --parallel 2
```

- All 59 focused CTest checks pass in 375.22 seconds, including memory/hardware/
  layout, maps and connection consumers, bank/finance, HUD/Desktop, onboarding,
  catalogs and session/storage/compatibility. This is not the full 139-test suite.

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract|hud-header-contract|hud-toolbar-contract|hud-notifications-contract|compact-map-contract|map-handoff-contract|gateway-layout-contract|expanded-map-contract|route-edit-contract|desktop-disconnect-contract|desktop-dialler-contract|desktop-connection-contract|desktop-quick-link-contract|bank-contract|finance-contract|hardware-contract|memory-contract)$'
```

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/memory.py build/dev/memory-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes the component and three app launches: login startup/close, retired feature
  and retired replacement-target rejection. Disposable profile bytes/mtimes and
  empty preferences remain unchanged.
- `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/memory.py build/dev/memory-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal. The driver retains 280 seconds; no deadlines change.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1d9 install'`
  passes. All 83 pack/example inputs and five added license/provenance files match
  source bytes. desktop_memory.lua is absent. Source/installed selections agree
  on v83, 16 providers and SHA-256 `ade6ec0714c4629c46c0132f099c2e176f49a6292c2a2c095924c15c1f446bd9`.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/memory.py build/dev/memory-contract '/tmp/hacker élite L1d9 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1d9 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1d9 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes installed-content/app checks, using the built contract executable.
- A retained v82 installation creates and reloads an independent generation-1
  session. v83 rejects it with `Session storage: record (gameplay-mismatch)` and
  preserves all 88 file hashes and nanosecond mtimes.
- Python/JSON and embedded CI Python syntax, CI YAML, local Markdown links,
  16-entry registry, immutable source inventory/current architecture hash and diff
  checks pass. Fifty files change only exact dependency/runtime versions. CI adds
  installed-app rejection and retired-module absence; hosted jobs were not run.

Synthetic checks do not establish native interactive/full-retail, full GL/font/
all-resolution, physical input/IME, audible or whole-language parity. Linux/GCC
and Windows/MSVC were not tested for v83. Recurring custom gameplay/save/reload
acceptance remains open; the broader plan stays active.

Next: **L1d10 Status pane**, moving desktop.status into C++ while preserving
stored rating/grade label mapping, entry snapshot, reveal timing, localization,
shared controls and failure isolation. Rating progression and world rules stay
separate.

### L1d10 C++ Status pane, complete locally, 2026-11-07

StatusPane owns stored-rating label/grade presentation, legal None, fixed 50-ms
reveal and Close in C++. It snapshots the two indices on entry; Uplink 0..16 maps
to grade 17-index and Neuromancer 0..10 maps directly. Wider indices fail before
replacing the accepted pane, without narrowing valid session fields. Frozen
catalogs, full-target/glyph/tooltip preparation, transactional prefixes and scoped
control/dialog cancellation retain their contracts. Captions advance during game
pause. Desktop keeps navigation, sibling/map/layout/dialler ownership and close
sound. Convictions, awards and rating progression remain separate gaps.

Retired desktop.status, desktop_status.lua, desktop-status-v1, two exports and five
hosts under base 0.84.0/runtime org.hackerelite.lua-5.5.1.v84. Fifteen modules remain:
four game rules/data, nine pending C++ controllers/services and two mixed cases.
v83 sessions reject unchanged; no converter, game rule, provider state, catalog
key, formatter style or save wire/schema change is added. Catalog-only changes
preserve current gameplay identity.

[Evidence](docs/evidence/cpp-status-pane.md) records fresh exact-program create/
no-op update, heading/title/toolbar, rating getters/tables and caption overload
reads. All 28 NUL-terminated native labels/order match existing catalogs; all 28
string-address mappings remain verified, including Veteren and TERMINAL. Prior
stored-float instructions and source rendering/legal/award adapters stay qualified.
The source remains clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e; all 153 captured
hashes and eight consulted inputs match. No source implementation is imported;
notices remain.

Default contracts retain every label/grade, unsupported ranges, float-rate timing,
entry snapshot/no-op updates, paused reveal, read-only session/files and local/
map/layout/dialler lifetime. Real title/tooltip/template/rating/legal preparation
failures replace obsolete VM cases and preserve the prior pane. Frozen combining
translations retain gameplay identity. Fixed Close/modal/pending guards,
registration loss, frozen failure captions, cancellation and retired-API rejection
check the C++ owner; separate navigation APIs remain.

Checks on x86_64 macOS 26.7.1, AppleClang 21.0.0, CMake 3.28.4:

- The 62-target Debug build passes without compiler warnings and includes all
  installed binaries plus the Status contract.

```sh
caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target base-catalog-contract behavior-lifecycle catalog-format-lifecycle catalog-selection-lifecycle configured-input-contract desktop-contract field-captions-contract gateway-boot-contract gateway-connection-contract gateway-explanation-contract gateway-selection-contract gateway-sounds-contract hacker-elite hacker-elite-audio-probe hacker-elite-catalog-probe hacker-elite-date-probe hacker-elite-font-probe hacker-elite-menu-music-probe hacker-elite-message-probe hacker-elite-music-probe hacker-elite-pack-probe hacker-elite-preferences-probe hacker-elite-probe hacker-elite-profile-probe hacker-elite-script-probe hacker-elite-session-probe hacker-elite-session-storage-probe hacker-elite-shape-probe hacker-elite-sound-probe hacker-elite-text-probe initial-loading-contract loading-sounds-contract login-loading-contract login-restore-contract notification-sounds-contract onboarding-profile-contract public-server-about-contract public-server-membership-contract public-server-menu-contract registration-contract session-autosave-contract session-creation-contract session-exit-contract session-opening-contract session-record-contract session-startup-contract session-storage-contract startup-routing-contract hud-header-contract hud-toolbar-contract hud-notifications-contract compact-map-contract map-handoff-contract gateway-layout-contract expanded-map-contract desktop-dialler-contract desktop-connection-contract bank-contract finance-contract hardware-contract memory-contract status-contract --parallel 2
```

- All 60 focused CTest checks pass in 487.27 seconds, including status/memory/
  hardware/layout, maps and connection consumers, bank/finance, HUD/Desktop,
  onboarding, catalogs and session/storage/compatibility. This is not the full
  139-test suite.

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract|hud-header-contract|hud-toolbar-contract|hud-notifications-contract|compact-map-contract|map-handoff-contract|gateway-layout-contract|expanded-map-contract|route-edit-contract|desktop-disconnect-contract|desktop-dialler-contract|desktop-connection-contract|desktop-quick-link-contract|bank-contract|finance-contract|hardware-contract|memory-contract|status-contract)$'
```

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/status.py build/dev/status-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes the component and three app launches: login startup/close, retired feature
  and retired replacement-target rejection. Disposable profile bytes/mtimes and
  empty preferences remain unchanged.
- `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/status.py build/dev/status-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal. The driver retains 280 seconds; no deadlines change.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1d10 install'`
  passes. All 82 pack/example inputs and five added license/provenance files match
  source bytes. desktop_status.lua is absent. Source/installed selections agree
  on v84, 15 providers and SHA-256 `ba84dda4197ab96982a8ebeb111f7ff207f12f85fd89a378983197887c496906`.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/status.py build/dev/status-contract '/tmp/hacker élite L1d10 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1d10 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1d10 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes installed-content/app checks, using the built contract executable.
- A retained v83 installation creates and reloads an independent generation-1
  session. v84 rejects it with `Session storage: record (gameplay-mismatch)` and
  preserves all 87 file hashes and nanosecond mtimes.
- Python/JSON and embedded CI Python syntax, CI YAML, local Markdown links,
  15-entry registry, immutable source inventory/current architecture hash and diff
  checks pass. Fifty files change only exact dependency/runtime versions. CI adds
  installed-app rejection and retired-module absence; hosted jobs were not run.

Synthetic checks do not establish native interactive/full-retail, full GL/font/
all-resolution, physical input/IME, audible or whole-language parity. Linux/GCC
and Windows/MSVC were not tested for v84. Recurring custom gameplay/save/reload
acceptance remains open; the broader plan stays active.

Next: **L1d11 Software launcher**, moving desktop.software into C++ while
preserving category/version menus, hover timing, metadata adaptation, localization,
shared controls and failure isolation. Task execution, purchases and world rules
stay separate.

### L1d11 C++ Software launcher, complete locally, 2026-11-07

SoftwareLauncher owns category/version menus, grouping, strict one-shot hover,
fan motion, menu cues and fixed selection/dismissal in C++. Availability freezes
on entry; subsequent scans copy fresh validated inventory in slot order. First
title order, highest version/first tie, duplicate version copies, empty available
menu selection/cues and same-category hover retain their native branches. Frozen
catalogs, canonical float selection, staged publication and scoped control/dialog
ownership retain their mechanisms. Real preparation failures preserve accepted
rows, discard staged cues and stop motion/deadlines after one error. Motion
continues while the source HUD pause gate suspends the version deadline.

Retired desktop.software, desktop_software.lua, five exports and twelve launcher
hosts under base 0.85.0/runtime org.hackerelite.lua-5.5.1.v85. The shared
desktop-software-v1 flag remains for Desktop navigation's software_open and
set_software hosts; removing it would break toggling. Fourteen modules remain:
four game rules/data, eight pending C++ controllers/services and two mixed cases.
v84 saves reject unchanged. Catalog-only changes retain gameplay identity;
no save wire/schema conversion, game rule or provider state is added.

The three-title metadata mapping remains temporary C++ adaptation. Native
catalogue recovery must establish base-pack-owned metadata and a session-model
contract separately. Sparse native file-array order remains a qualified slot-order
adapter. Tasks, purchases, world mutation and runsoftware.wav remain unsupported.
[Evidence](docs/evidence/cpp-software-launcher.md) records fresh exact-program
category/program/version, availability/visibility, highlight/update, drawing,
selection, HUD toggle and starting-software/Data reads. No Ghidra mutation or
native execution was performed. The read-only source remains clean at
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e; all 153 captured hashes and twelve compared
inputs match. No source implementation was imported; notices remain.

Checks on x86_64 macOS 26.7.1, AppleClang 21.0.0, CMake 3.28.4:

- The 63-target Debug build passes without compiler warnings and includes all
  installed binaries plus the Software launcher contract.

```sh
caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target base-catalog-contract behavior-lifecycle catalog-format-lifecycle catalog-selection-lifecycle configured-input-contract desktop-contract field-captions-contract gateway-boot-contract gateway-connection-contract gateway-explanation-contract gateway-selection-contract gateway-sounds-contract hacker-elite hacker-elite-audio-probe hacker-elite-catalog-probe hacker-elite-date-probe hacker-elite-font-probe hacker-elite-menu-music-probe hacker-elite-message-probe hacker-elite-music-probe hacker-elite-pack-probe hacker-elite-preferences-probe hacker-elite-probe hacker-elite-profile-probe hacker-elite-script-probe hacker-elite-session-probe hacker-elite-session-storage-probe hacker-elite-shape-probe hacker-elite-sound-probe hacker-elite-text-probe initial-loading-contract loading-sounds-contract login-loading-contract login-restore-contract notification-sounds-contract onboarding-profile-contract public-server-about-contract public-server-membership-contract public-server-menu-contract registration-contract session-autosave-contract session-creation-contract session-exit-contract session-opening-contract session-record-contract session-startup-contract session-storage-contract startup-routing-contract hud-header-contract hud-toolbar-contract hud-notifications-contract compact-map-contract map-handoff-contract gateway-layout-contract expanded-map-contract desktop-dialler-contract desktop-connection-contract bank-contract finance-contract hardware-contract memory-contract status-contract software-launcher-contract --parallel 2
```

- All 61 focused CTest checks pass in 565.71 seconds, including the launcher,
  Status/Memory/Hardware/layout, maps/connections, bank/finance, HUD/Desktop,
  onboarding, catalogs and session/storage/compatibility. This is not the full
  139-test suite.

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract|hud-header-contract|hud-toolbar-contract|hud-notifications-contract|compact-map-contract|map-handoff-contract|gateway-layout-contract|expanded-map-contract|route-edit-contract|desktop-disconnect-contract|desktop-dialler-contract|desktop-connection-contract|desktop-quick-link-contract|bank-contract|finance-contract|hardware-contract|memory-contract|status-contract|software-launcher-contract)$'
```

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/software_launcher.py build/dev/software-launcher-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes component contracts and three app launches: login startup/close and
  retired-target rejection with/without the legacy navigation flag. Disposable
  profile bytes/mtimes and empty preferences remain unchanged.
- `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/software_launcher.py build/dev/software-launcher-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal. The driver retains 280 seconds; no deadlines change.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1d11 install'`
  passes. All 81 pack/example inputs and five added license/provenance files match
  source bytes. desktop_software.lua is absent. Source/installed selections agree
  on v85, 14 providers and SHA-256
  `8d3ea189bdc48594e2ff23a80dabcd66206038fc4b0c3b175c852fe21209a0a5`.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/software_launcher.py build/dev/software-launcher-contract '/tmp/hacker élite L1d11 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1d11 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1d11 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes installed-content/app checks, using the built contract executable.
- A retained v84 installation creates and reloads an independent generation-1
  session. v85 rejects it with `Session storage: record (gameplay-mismatch)` and
  preserves all 86 file hashes and nanosecond mtimes.
- Python/JSON and embedded CI Python syntax, CI YAML, local Markdown links,
  14-entry registry, immutable source inventory/current architecture hash and diff
  checks pass. Fifty files change only exact dependency/runtime versions. CI adds
  installed-app rejection and retired-module absence; hosted jobs were not run.

Synthetic checks do not establish native interactive/full-retail, full GL/font/
all-resolution, physical input/IME, audible or whole-language parity. Linux/GCC
and Windows/MSVC were not tested for v85. Recurring custom gameplay/save/reload
acceptance remains open; the broader plan stays active.

Next: **L1d12 Mail reader**, moving desktop.mail presentation/reveal/scrolling and
Delete/Reply intents to C++. Delivery and world mail rules stay separate.

### L1d12 C++ Mail reader, complete locally, 2026-11-07

MailReader owns fixed framing, 100 ms header reveals, UI-second identity polling
and Close/Delete/Reply in C++. Captured mail/host values, producer-stamped
SessionText, catalogs, ScrollText, local-pane publication and composer handoff
retain their mechanisms. Close/stale actions preserve mail; Delete removes only
the captured current slot/ID without an unsolicited save. Reply prepares bounded
UTF-8 fields and rechecks identity before Desktop/selected composer preflight.
Real preparation/registration failures retain accepted controls/draft and report
once. Frozen combining translations retain gameplay identity and reveal while
paused; raw message identity remains independent of display text.

Retired desktop.mail, desktop_mail.lua, three exports and sixteen reader hosts
under base 0.86.0/runtime org.hackerelite.lua-5.5.1.v86. The shared desktop-mail-v1
flag remains for Desktop navigation's open_mail host. Thirteen modules remain:
four game rules/data, seven pending C++ controllers/services and two mixed cases.
v85 saves reject unchanged; no converter, save field/schema/wire, provider state
or game rule is added. Delivery, incoming data, sending and mission rules stay
separate. Composer prefill/editing/attachment ownership remains pending L1d13.

[Evidence](docs/evidence/cpp-mail-reader.md) records fresh exact-program Email,
HUD/local, scroll/header/date and BTree reads. Paired native key/value arrays use
root/left/right traversal. Byte-sorted codes remain an explicit source adapter;
native tree/insertion/persistence recovery is a separate acceptance gap. No
Ghidra mutation or native execution was performed. The source stays clean at
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e; all 153 captured hashes and eleven compared
inputs match. No source implementation was imported; notices remain.

Checks on x86_64 macOS 26.7.1, AppleClang 21.0.0, CMake 3.28.4:

- The 66-target Debug build passes without warnings. The resumed build reports
  no work, confirming the tested implementation did not change during the wait.

```sh
caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target base-catalog-contract behavior-lifecycle catalog-format-lifecycle catalog-selection-lifecycle configured-input-contract desktop-contract field-captions-contract gateway-boot-contract gateway-connection-contract gateway-explanation-contract gateway-selection-contract gateway-sounds-contract hacker-elite hacker-elite-audio-probe hacker-elite-catalog-probe hacker-elite-date-probe hacker-elite-font-probe hacker-elite-menu-music-probe hacker-elite-message-probe hacker-elite-music-probe hacker-elite-pack-probe hacker-elite-preferences-probe hacker-elite-probe hacker-elite-profile-probe hacker-elite-script-probe hacker-elite-session-probe hacker-elite-session-storage-probe hacker-elite-shape-probe hacker-elite-sound-probe hacker-elite-text-probe initial-loading-contract loading-sounds-contract login-loading-contract login-restore-contract notification-sounds-contract onboarding-profile-contract public-server-about-contract public-server-membership-contract public-server-menu-contract registration-contract session-autosave-contract session-creation-contract session-exit-contract session-opening-contract session-record-contract session-startup-contract session-storage-contract startup-routing-contract hud-header-contract hud-toolbar-contract hud-notifications-contract compact-map-contract map-handoff-contract gateway-layout-contract expanded-map-contract desktop-dialler-contract desktop-connection-contract bank-contract finance-contract hardware-contract memory-contract status-contract software-launcher-contract mail-reader-contract mail-composer-contract mail-files-contract --parallel 2
```

- All 64 selected CTests have passing results across runs. Desktop connection,
  expanded map, Desktop disconnect, behavior-selection, session-storage-contract
  and session-record-contract passed before the wait. The remaining 58 pass
  serially in 887.43 seconds, including reader/composer/files, Memory and the
  base catalog. This is not the full 139-test suite.

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 1 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract|hud-header-contract|hud-toolbar-contract|hud-notifications-contract|compact-map-contract|map-handoff-contract|gateway-layout-contract|expanded-map-contract|route-edit-contract|desktop-disconnect-contract|desktop-dialler-contract|desktop-connection-contract|desktop-quick-link-contract|bank-contract|finance-contract|hardware-contract|memory-contract|status-contract|software-launcher-contract|mail-reader-contract|mail-composer-contract|mail-files-contract)$' -E '^(desktop-connection-contract|expanded-map-contract|desktop-disconnect-contract|behavior-selection|session-storage-contract|session-record-contract)$'
```

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/mail_reader.py build/dev/mail-reader-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes reader contracts and three app launches: startup/close and retired-target
  rejection with/without the legacy navigation flag. Profiles/preferences stay
  unchanged. Text/tooltip/body-limit/reply failures and registration loss replace
  obsolete VM fixtures; frozen translations retain grapheme and raw-ID checks.
- `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/mail_reader.py build/dev/mail-reader-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1d12 install'`
  passes. Installed executable bytes match the build. All 80 pack/example inputs
  and five license/provenance files match; desktop_mail.lua is absent. Source/
  installed selection agrees on thirteen providers and SHA-256
  e95b9d4e697f2bb246a21dac4ea96987b54588d370d3158fc64b637987d9fe1d.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/mail_reader.py build/dev/mail-reader-contract '/tmp/hacker élite L1d12 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1d12 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1d12 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes after resuming, using the built contract executable.
- The retained v85 installation creates/reloads an independent generation-1 save.
  v86 rejects it with gameplay-mismatch and preserves all 85 file hashes/mtimes.
- Python/JSON, CI YAML/embedded Python, local links, thirteen-entry registry,
  immutable source inventory/current architecture hash and diff checks pass.
  Fifty files change only exact dependency/runtime versions. CI adds installed
  app/retired-module checks; hosted jobs were not run.

Earlier runs timed out while macOS reported CPU speed limit 22%, scheduler limit
40% and AC attached but not charging. Installed/source reader, Memory and the
base catalog all have subsequent passing results. Charging resumed with CPU
speed 60% and scheduler 100%; no test deadline or assertion was changed.

Synthetic checks do not establish native interactive/full-retail, full GL/font/
all-resolution, physical input/IME, audible or whole-language parity. Linux/GCC,
Windows/MSVC and hosted jobs were not run for v86. Recurring custom gameplay/
save/reload acceptance remains open; the full plan stays active.

Next: **L1d13 Composer**, moving desktop.compose editing, prefill, pickers, draft
capture, Clear and unavailable Send into C++. Delivery and mission rules stay
separate.

### L1d13 C++ Mail composer, complete locally, 2026-11-07

MailComposer owns fixed framing, Close/Clear/unavailable Send, reply deadlines
and contact/file menus in C++. Editing, UTF-8/grapheme bounds, IME preview/input
ownership, caption reveal, staged publication and visible-draft capture retain
their mechanisms. Clear publishes one-space fields and cleared metadata together.
Captured recipients/raw file titles stay independent of translated labels.
Preparation or registration failure retains accepted fields/rows, stops pending
work/input and reports once. Sending, delivery and mission rules stay separate.

Retired desktop.compose, desktop_compose.lua, five exports and 29 composer hosts
under base 0.87.0/runtime org.hackerelite.lua-5.5.1.v87. The shared
desktop-compose-v1 flag remains for Desktop navigation's composer_open,
open_composer and open_reply. Twelve modules remain: four game rules/data, six
pending C++ controllers/services and two mixed cases. v86 saves reject unchanged;
no converter, saved field/schema/wire, provider state or game rule is added.
Catalog-only translations preserve gameplay identity.

[Evidence](docs/evidence/cpp-mail-composer.md) records fresh exact-program composer,
Message, reply, picker, input and Ecl caption/movement reads. SessionDraft and
immediate publication remain adapters to global Message/changed-refresh. Source
memory-slot ordering/attachment metadata remain distinct from native sparse file
indices/copied Data and missing-title retention. No native execution or Ghidra
mutation was performed. The read-only source stays clean at
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e; all 153 captured hashes and 17 compared
inputs match. No source implementation was imported; notices remain.

Checks on x86_64 macOS 26.7.1, AppleClang 21.0.0, CMake 3.28.4:

- The 67-target Debug build passes without warnings. Edited test targets were
  rebuilt after fixture corrections; the final build reports no work.

```sh
caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target base-catalog-contract behavior-lifecycle catalog-format-lifecycle catalog-selection-lifecycle configured-input-contract desktop-contract field-captions-contract gateway-boot-contract gateway-connection-contract gateway-explanation-contract gateway-selection-contract gateway-sounds-contract hacker-elite hacker-elite-audio-probe hacker-elite-catalog-probe hacker-elite-date-probe hacker-elite-font-probe hacker-elite-menu-music-probe hacker-elite-message-probe hacker-elite-music-probe hacker-elite-pack-probe hacker-elite-preferences-probe hacker-elite-probe hacker-elite-profile-probe hacker-elite-script-probe hacker-elite-session-probe hacker-elite-session-storage-probe hacker-elite-shape-probe hacker-elite-sound-probe hacker-elite-text-probe initial-loading-contract loading-sounds-contract login-loading-contract login-restore-contract notification-sounds-contract onboarding-profile-contract public-server-about-contract public-server-membership-contract public-server-menu-contract registration-contract session-autosave-contract session-creation-contract session-exit-contract session-opening-contract session-record-contract session-startup-contract session-storage-contract startup-routing-contract hud-header-contract hud-toolbar-contract hud-notifications-contract compact-map-contract map-handoff-contract gateway-layout-contract expanded-map-contract desktop-dialler-contract desktop-connection-contract bank-contract finance-contract hardware-contract memory-contract status-contract software-launcher-contract mail-reader-contract mail-composer-contract mail-files-contract mail-address-book-contract --parallel 2
```

- All 65 selected CTests pass in 555.61 seconds, including composer/address/
  files/reader, Desktop/navigation, panes/maps, onboarding, catalogs and session/
  storage/compatibility. This is not the full 139-test suite.

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract|hud-header-contract|hud-toolbar-contract|hud-notifications-contract|compact-map-contract|map-handoff-contract|gateway-layout-contract|expanded-map-contract|route-edit-contract|desktop-disconnect-contract|desktop-dialler-contract|desktop-connection-contract|desktop-quick-link-contract|bank-contract|finance-contract|hardware-contract|memory-contract|status-contract|software-launcher-contract|mail-reader-contract|mail-composer-contract|mail-files-contract|mail-address-book-contract)$'
```

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/mail_composer.py build/dev/mail-composer-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes editing/prefill/failure contracts and three app launches: startup/close,
  retired-target rejection with/without the legacy navigation flag. Disposable
  profiles/preferences stay unchanged. The equivalent mail_address_book.py and
  mail_files.py component checks pass with their matching contract executables.
- All three component drivers pass with
  `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/DRIVER.py build/dev/CONTRACT build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`,
  using Cocoa/Metal. DRIVER/CONTRACT pairs are mail_composer/mail-composer-contract,
  mail_address_book/mail-address-book-contract and mail_files/mail-files-contract.
  Deadlines and assertions remain unchanged.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1d13 install'`
  passes. Installed executable bytes match the build. All 79 pack/example inputs
  and five added license/provenance files match source; desktop_compose.lua is
  absent. Source/installed selections agree on twelve providers and SHA-256
  6934e0c234ea710d5d0da7b0fa7ea1fd146b2c76b0d26098d53f5d197d775860.
- The same three drivers pass against installed ICU/base content, using built
  contract executables. Installed composer also passes `--app` with
  `/tmp/hacker élite L1d13 install/hacker-elite.app/Contents/MacOS/hacker-elite`.
- The retained v86 installation creates/reloads an independent generation-1 save.
  v87 rejects it with gameplay-mismatch, preserving all 84 file hashes and
  nanosecond mtimes.
- Python/JSON, CI YAML/embedded Python, local links, twelve-entry registry,
  retired 5-export/29-host inventory, source/architecture hash and diff checks
  pass. Forty-eight files change only exact dependency/runtime versions. CI adds
  installed composer app/rejection and retired-module checks; hosted jobs were
  not run.

Synthetic checks do not establish native interactive/full-retail, all-font/
resolution/GL, physical input/IME, audible or whole-language parity. Linux/GCC,
Windows/MSVC and hosted jobs were not run for v87. Recurring custom gameplay/
save/reload acceptance remains open; the broader plan stays active.

Next: **L1d14 Finance pane**, moving desktop.finance presentation/reveal, polling
and account intent into C++. Economic rules stay separate.

### L1d14 C++ Finance pane, complete locally, 2026-11-08

FinancePane owns fixed framing/loading, first/strict UI-second polling,
previous-balance sentinel/delta presentation and Close/Account intents in C++.
Unsigned subtraction and bit_cast preserve native signed 32-bit results without
signed overflow. Frozen catalogs, prepared page/caption publication, view geometry
and scoped controls/dialogs retain their mechanisms. Desktop keeps positive-speed
gating, local/map/remote ownership, checked account dial and close audio.

Retired desktop.finance, desktop_finance.lua, desktop-finance-v1, three exports
and five hosts under base 0.88.0/runtime org.hackerelite.lua-5.5.1.v88. The shared
desktop-local-v1 navigation API remains. Eleven providers remain: four game rules/
data, five pending C++ controllers/services and two mixed cases. v87 saves reject
unchanged without conversion or saved field/schema/wire changes. Catalog-only
translations preserve gameplay identity. No economic rule or provider state is
added; recurring custom gameplay acceptance remains open.

[Evidence](docs/evidence/cpp-finance-pane.md) records fresh exact-program Finance,
Local CreateHeight/RunScreen and account-dial reads. Update disassembly confirms
signed JG/JL selection and 32-bit SUB in both delta branches. One source-model
account, UI ticks, value-based previous display and RGBA8 rendering remain
explicit adapters. Native multiple-account/lookup/authentication and economic
simulation stay separate. No native execution or Ghidra mutation was performed.
The source stays clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e; all 153 captured
hashes and eight compared inputs match. No source implementation was imported;
notices remain.

Checks on x86_64 macOS 26.7.1, AppleClang 21.0.0, CMake 3.28.4:

- The 67-target Debug build passes without warnings. Finance source/tests were
  rebuilt after their final edits; the confirmation build reports no work.

```sh
caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target base-catalog-contract behavior-lifecycle catalog-format-lifecycle catalog-selection-lifecycle configured-input-contract desktop-contract field-captions-contract gateway-boot-contract gateway-connection-contract gateway-explanation-contract gateway-selection-contract gateway-sounds-contract hacker-elite hacker-elite-audio-probe hacker-elite-catalog-probe hacker-elite-date-probe hacker-elite-font-probe hacker-elite-menu-music-probe hacker-elite-message-probe hacker-elite-music-probe hacker-elite-pack-probe hacker-elite-preferences-probe hacker-elite-probe hacker-elite-profile-probe hacker-elite-script-probe hacker-elite-session-probe hacker-elite-session-storage-probe hacker-elite-shape-probe hacker-elite-sound-probe hacker-elite-text-probe initial-loading-contract loading-sounds-contract login-loading-contract login-restore-contract notification-sounds-contract onboarding-profile-contract public-server-about-contract public-server-membership-contract public-server-menu-contract registration-contract session-autosave-contract session-creation-contract session-exit-contract session-opening-contract session-record-contract session-startup-contract session-storage-contract startup-routing-contract hud-header-contract hud-toolbar-contract hud-notifications-contract compact-map-contract map-handoff-contract gateway-layout-contract expanded-map-contract desktop-dialler-contract desktop-connection-contract bank-contract finance-contract hardware-contract memory-contract status-contract software-launcher-contract mail-reader-contract mail-composer-contract mail-files-contract mail-address-book-contract --parallel 2
```

- All 65 selected CTests pass in 591.46 seconds, covering Finance, bank,
  Desktop/maps/panes/mail, onboarding, catalogs and session/storage/compatibility.
  This is not the full 139-test suite.

```sh
SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(gateway-(selection|explanation|connection|boot)-contract|registration-contract|public-server-(about|menu|membership)-(contract|window)|onboarding-profile-(contract|probe)|session-(creation|record|storage|opening)-(contract|probe)|behavior-(selection|lifecycle)|gameplay-pack-probe|catalog-(selection|format)|base-catalog-(contract|probe)|configured-input-contract|field-captions-contract|login-(loading|restore)-contract|session-exit-contract|startup-routing-contract|initial-loading-(contract|window)|login-loading-window|gateway-sounds-contract|loading-sounds-contract|session-startup-contract|session-autosave-contract|desktop-contract|notification-sounds-contract|hud-header-contract|hud-toolbar-contract|hud-notifications-contract|compact-map-contract|map-handoff-contract|gateway-layout-contract|expanded-map-contract|route-edit-contract|desktop-disconnect-contract|desktop-dialler-contract|desktop-connection-contract|desktop-quick-link-contract|bank-contract|finance-contract|hardware-contract|memory-contract|status-contract|software-launcher-contract|mail-reader-contract|mail-composer-contract|mail-files-contract|mail-address-book-contract)$'
```

- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/finance.py build/dev/finance-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes the component and three app launches: startup/close, retired-feature
  rejection and retired-target rejection. Disposable profiles/preferences remain
  unchanged. Real text/tooltip/column/delta failures replace retired VM cases;
  registration loss checks error-once/dialog ownership and foreign controls.
  Frozen combining translations preserve raw account values and gameplay identity.
- `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/finance.py build/dev/finance-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal. Deadlines and assertions remain unchanged.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker élite L1d14 install'`
  passes. Installed executable bytes match the build. All 78 pack/example inputs
  and five added license/provenance files match; desktop_finance.lua is absent.
  Source/installed selections agree on eleven providers and SHA-256
  b7c36dc4d65aa399da9ed38c7f2240e4967ffb1d7014cd4564c859cd4c976521.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/finance.py build/dev/finance-contract '/tmp/hacker élite L1d14 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker élite L1d14 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker élite L1d14 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes installed-content/app checks using the built contract executable.
- The retained v87 installation creates/reloads an independent generation-1 save.
  v88 rejects it with gameplay-mismatch, preserving all 83 file hashes and
  nanosecond mtimes.
- Python/JSON, CI YAML/embedded Python, local links, eleven-entry registry,
  retired 3-export/5-host inventory, source/architecture hash and diff checks pass.
  Fifty files change only exact dependency/runtime versions. CI adds installed
  Finance app/rejection and retired-module checks; hosted jobs were not run.

Synthetic checks do not establish native interactive/full-retail, all-font/
resolution/GL, physical input/IME, audible or whole-language parity. Linux/GCC,
Windows/MSVC and hosted jobs were not run for v88. The broader plan stays active.

Next: **L1d15 bank menu**, moving desktop.bank-menu row movement, fixed actions,
localization and unavailable destinations into C++. Bank-account loan terms and
economic rules remain separate.

### Default game launch, complete locally, 2026-11-09

`./hacker-elite` runs the current dev build and starts the live game without
arguments. The built/installed executable finds retail files in the working
directory's `game-data` and its ICU/base-pack pair through the build/install
layout. Patch presence selects Windows/Linux precedence and the DEFCON map;
the six-archive layout selects macOS precedence and the original map. Strict
archive validation still rejects incomplete datasets. Default profiles,
retired profiles and settings use SDL's application user-data directory.

Missing data shows a blocking native error with one OK action, then exits 1.
It rejects before creating default user storage. Bootstrap English is an
explicit architecture exception because catalogs/fonts may be unavailable.
`--play` accepts existing optional login settings. Explicit login/preview modes
and the asset-free `--smoke-test` shell retain their contracts.

This is a user-requested C++ application startup contract, not recovered native
game logic. No source implementation is imported; Lua APIs, base 0.88.0/runtime
v88, eleven providers and save compatibility remain unchanged. Runtime content
is refreshed into the build tree and is located without checkout paths.

Verification on the local macOS/AppleClang build:

- `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target hacker-elite default-launch-contract --parallel 2`
  passes, including the final UTF-8 entry-point change in the contract executable.
- `SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --output-on-failure -R '^(startup-routing-contract|window-lifecycle|preview-lifecycle|default-launch-contract|catalog-login-preview|login-help-contract)$'`
  was run as two focused batches. All six tests pass after correcting the new
  test's option-list assertion. The final `-R '^default-launch-contract$'` run
  passes again in 16.95 seconds. Checks cover missing data/runtime, build/bin/
  MSVC Debug/bundle lookup, case-insensitive patch detection, overrides/default
  storage, OK callback/exit status and both synthetic resource layouts.
- `env -u SDL_VIDEO_DRIVER -u SDL_RENDER_DRIVER SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/default_launch.py build/dev/hacker-elite.app/Contents/MacOS/hacker-elite build/dev/default-launch-contract packs/org.hackerelite.base --native`
  passes both synthetic layouts and explicit smoke startup with Cocoa/Metal.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker elite default launch install'`
  passes. Installed executable bytes match the build. Build runtime pack bytes
  match source exactly; installed pack inputs match, with the expected added
  license/provenance files. The default-launch driver passes against the
  installed app/base pack outside the checkout with dummy/software drivers.
- The root launcher passes `--smoke-test --play` against existing retail
  `./game-data`, with disposable profiles/preferences and automatic first-time
  routing on Cocoa. Retail archive hashes remain unchanged. A temporary in-app
  Cocoa harness presses the real missing-data alert's OK button: bare startup
  from an empty directory exits 1 and leaves that directory empty.
- Python syntax, CI YAML/embedded Python, shell syntax, local documentation
  links and diff checks pass. Source HEAD/status and all 153 recorded file
  hashes remain unchanged. CI now runs the installed default-startup contract.

Linux/GCC, Windows/MSVC and hosted CI were not run for this slice. Synthetic
layouts do not establish retail Windows/Linux gameplay parity. Cocoa checks
cover bounded startup and acknowledgement, not full interactive, visual or
physical-input parity; audio used the dummy driver.

Next: **L1d15 bank menu**, unchanged from the ownership plan.

### Audio refill during intro stalls, complete locally, 2026-11-09

The user reported music skipping during the new-agent intro. The audio owner
only queued 100 ms of source input and depended on UI-thread updates to refill.
A new synthetic postmix regression deliberately withholds updates for 800 ms;
the old implementation fails with `Music underruns while the UI thread is
stalled`. This reproduces a starvation path, without claiming which individual
intro frame caused the reported symptom.

AudioOutput now owns a refill worker with a 10-ms wake target. It shares one
mutex with control commands, keeping decoder/voice/stream access serialized.
Game state, Lua, resource lookup and rendering remain on their existing thread.
Pause suspends refill; destruction wakes and joins the worker before releasing
streams/device/decoder. Worker failures are latched and rethrown by control-thread
update/start. CMake links Threads::Threads for production builds too.

[The evidence record](docs/evidence/audio-refill.md) records the scheduling
contract, official SDL thread guidance and limits. No native game rules, Lua
APIs, pack inputs/identity or save compatibility change. Base 0.88.0/runtime v88
and the eleven providers remain unchanged; no ScummVM implementation is copied.

Verification on local macOS/AppleClang:

- `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target audio-output-contract hacker-elite-audio-probe frontend-music-contract menu-music-contract audio-preferences-contract initial-loading-contract gateway-boot-contract hacker-elite hacker-elite-menu-music-probe --parallel 2`
  passes. The normal root launcher now uses the corrected executable.
- `SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --parallel 2 --output-on-failure -R '^(audio-output-contract|menu-music-contract|frontend-music-contract|audio-preferences-contract|initial-loading-contract|gateway-boot-contract|default-launch-contract)$'`
  passes all seven tests in 94.29 seconds. Existing gain/mute, replacement,
  pause/drain, observer lifetime and repeated teardown checks remain intact.
  The stall regression now observes continuing signal and no silent buffers.
- The same audio-output contract passes using CoreAudio with the original
  WAV/UN05 fixture builders, through a disposable local driver. This exercises
  the CoreAudio backend/postmix path, not a recorded listening comparison.
- `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset asan --target audio-output-contract hacker-elite-audio-probe --parallel 2`
  and `SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset asan --output-on-failure -R '^audio-output-contract$'`
  pass. The ASan/UBSan contract completes in 9.93 seconds; no ThreadSanitizer
  result is claimed.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker elite audio refill install'`
  passes. Installed app/probe bytes match the build.
  `caffeinate -is python3 tests/audio_output.py '/tmp/hacker elite audio refill install/bin/hacker-elite-audio-probe' build/dev/audio-output-contract`
  passes installed-probe drain/backend failure and the built contract.
- Local documentation links, Python syntax and staged diff checks pass. Source
  HEAD/status and all 153 recorded source hashes remain unchanged. Existing CI
  audio tests include the new regression; hosted jobs were not run.

Linux/GCC and Windows/MSVC were not tested for this correction. The regression
establishes continuity across the deliberate UI stall, not hard real-time
scheduling, all devices, native mixing parity or listening through the complete
retail intro. Long audio operations holding the mutex can still delay refill.

Next: **L1d15 bank menu**, unchanged from the ownership plan.

### Tutorial T0 plan and initial native recovery, complete, 2026-11-09

Added [the tutorial plan](docs/TUTORIAL_PLAN.md) and
[initial native evidence](docs/evidence/tutorial.md). The plan delivers chapter 1
as an earlier playable checkpoint, then implements the real test hack and the
Internal Services tour. Lua owns lesson progression/objectives and the required
purchase, cracking, trace, copying and mission rules. C++ owns presentation,
input/navigation, dispatch and validated task/file/session operations.

Read-only Ghidra inspection verified Uplink.gpr /Linux/uplink.bin.x86,
x86:LE:32:default/gcc, base 0x08048000 and the expected executable SHA-256.
It covered Script43/ScriptButtonClick, task launch, all three chapter functions,
completion predicates, Tick, Next/Skip/menu/movement/Close/removal and initial
TaskManager/SvbCycle cadence/ownership. Native chapter branch ranges are
1..29, 1..75 and 1..29, including final menu returns. The task wall-clock/CPU
cadence is distinct from the current session calendar. Full transition/string
inventory, rounding/order, restore and underlying mechanic recovery remain open.

The plan maps every delivery stage to dependencies and observable checks. It
requires real files/attachments and game consequences, selected default/custom
providers, explicit state schemas/save identity, failure atomicity and the
existing recurring-gameplay/save/restart proof. It adds no general Lua UI hosts.
Tutorial captions alone do not prove prices, trace timing, payment or ratings.

Verification: live MCP project/program metadata, analyzed state, decompilation,
call relationships and host-address memory reads; local documentation links,
source provenance and full staged diff checks. Manager doctor reports a
full-path/basename program mismatch; direct MCP identity checks succeed, as
recorded in the evidence. No Ghidra program mutations were made. Source
HEAD/status and all 153 recorded hashes remain unchanged.

This is documentation/recovery only: no runtime build/test was needed or run.
Base 0.88.0/runtime v88, pack inputs and save compatibility remain unchanged.
Native execution and other-binary/platform tutorial comparisons were not run.
Neither a playable tutorial nor new gameplay mechanics are complete.

Next tutorial slice: **T1a native transition/string ledger**. The separate
migration checkpoint remains **L1d15 bank menu**; no implementation starts as
part of this planning request. The plan includes a bounded T1a handoff prompt.

### Tutorial T1a native ledger, complete, 2026-11-09

The user activated execution of the tutorial plan and all remaining migration
work. [The execution queue](docs/WORK_QUEUE.md) retains the five pending C++ UX
owners, two mixed-rule splits, recurring-gameplay proof, L4/M14 audits and real
platform/localization/input/audio acceptance. It orders their dependencies with
tutorial work. PLAN/PROGRESS remain active until the original gates actually
pass; nothing is silently retired or counted complete by the tutorial plan.

[The transition ledger](docs/evidence/tutorial-transitions.md) and its JSON
inventory now cover 133 native steps, 141 conditional entry variants and 150
original strings: 132 narrative variants plus 18 controls/tooltips. Each caption
has verified executable addresses/bytes and a UTF-8 hash. Entry records preserve
explicit/inherited Next and latch writes, caption duration, ordered highlights
and cursor redirects. Completion predicates preserve actual local/remote/task/
file observations, route reset and ContainsData version semantics.

Fresh read-only Ghidra checks confirm the expected retail Linux identity and
saved program revision. Chapter/completion/callback/menu/removal and destructor
paths were decompiled. Completion-string equality was checked in disassembly;
ContainsData accepts at-least versions or negative stored versions. Close can
leave other controls highlighted: the planned scoped C++ hint cleanup is now
an explicit standalone lifetime adapter. No general UI scripting API is added.

Validation: a disposable structural extractor exercised each entry with both
incoming flag values and all distinct conditional branches; this is not native
execution. All 150 extracted NUL-terminated strings match the hash-verified ELF.
JSON checks cover complete chapter ranges, unique IDs, 141 entries, caption
references and string hashes. Documentation links and staged diff checks pass.
Source HEAD/status and all 153 recorded file hashes remain unchanged. No Ghidra
program changes were made. No runtime code, pack identity or save format changes;
no dummy tests or application build are needed for this recovery slice.

Next: **T1b native task/lifecycle recovery**, then action the queued ownership
work beginning with L1d15 and required Desktop routing. Continue automatically
through verified slices while the goal remains active.

### Tutorial T1b task/lifecycle recovery, complete, 2026-11-09

[The task evidence](docs/evidence/tutorial-task-lifecycle.md) now specifies native
admission/identity, duplicate instances and first-match name lookup, ordered
CPU dispatch/priority operations, pause/speed, targeting/movement, hide/show,
recreation, save/load and teardown. The exact retail Linux identity and saved
Ghidra revision remain unchanged.

Key findings: Interface updates local then remote then tasks only while game
speed is positive. TaskManager admits one CPU cycle after trunc(elapsed)>99 ms,
uses summed CPU speed/10 and does not catch up missed intervals. Disassembly
proves Ghidra ROUND is x87 truncation here. Work dispatch is strictly >1, retains
explicit binary64 spills and makes one Tutorial transition per eligible call.
Priority compensation is not normalization and does not fix over-allocation.
These are Lua-owned policies with a bounded C++ transport/numeric boundary.

Native TaskManager Save/Load contain only markers. Game load constructs an
Interface/TaskManager, resets the task list and resets the connection. Saving
leaves tasks live; reloading drops them; Tutorial relaunch starts at 1.1.
Recreating hidden controls also restarts; coherent menu reset and scoped hints
are explicit standalone lifetime adapters. The plan now specifies null-schema
transient Tutorial/tasks, without silently inventing native resume. Durable
mission/world provider-state work and the original L3 recurring-rule restore
proof remain required; cancellation cannot satisfy or close that gate.

Validation: decompilation of launch, scheduler/priority, view/input, target,
constructor/save/load/removal paths; vtable memory reads resolving indirect
calls; scheduling/conversion/compensation/PID disassembly; current C++ caller
order inspection; local documentation links, source hashes and staged diff.
This is native contract recovery, not executable/runtime or platform parity.
No runtime/API/pack/save changes and no dummy tests. Source remains read-only.

Next: action **L1d15 bank menu**, then the remaining queued ownership/tutorial
slices. The old ownership handoff now links the live execution queue. Both plans
remain open; automatic local commits and continued execution remain authorized.

### L1d15 C++ bank menu, complete locally, 2026-11-09

BankMenu now owns the supported account's fixed titles, five rows, movement and
action intents in C++. Catalogs keep the named company argument, labels and
tooltips; a combining-mark translation preserves gameplay identity. All text,
tooltips and images prepare before remote publication. Weak callbacks, shared
modal/pending-action guards, registration-loss failure and scoped cancellation
preserve remote/control/dialog ownership. Desktop retains account capture,
authentication adapter, map handoff and unavailable feedback. View Account opens
the overview; other bank choices remain unavailable. Loan terms stay in Lua.

Retire desktop.bank-menu, scripts/bank_menu.lua, desktop-bank-menu-v1, two exports
and four hosts under base 0.89.0/runtime org.hackerelite.lua-5.5.1.v89. Ten providers
remain: four game rules/data, four pending C++ owners and two mixed cases. API 1
and saved fields/schema/wire formats are unchanged. v88 sessions reject read-only
without conversion. Exact fixture/example dependency/runtime requirements update
with this contract. CI now checks installed app rejection and script absence;
no hosted job was run.

Fresh read-only MenuScreenInterface Create/click/draw and bank generation reads
confirm geometry, five actions/page identities, 200..1000-ms movement and security
branches against the verified Linux program. [Evidence](docs/evidence/cpp-bank-menu.md)
records native identity, source adapters and failure boundaries.
[Eight source paths](docs/source-revisions/2026-11-09-cpp-bank-menu.json) record the
comparison; no new implementation was copied. Source HEAD/status and all 153
captured hashes remain unchanged.

Checks on macOS/AppleClang:

- `uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target hacker-elite bank-contract bank-account-contract finance-contract desktop-contract desktop-connection-contract hacker-elite-pack-probe hacker-elite-session-probe hacker-elite-session-storage-probe session-record-contract session-storage-contract session-opening-contract default-launch-contract --parallel 2`
  passes across the focused build commands.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/bank.py build/dev/bank-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes component/default/translation checks and app startup/close plus retired
  feature/target rejection. Intermediate movement, wrap/backward clock, modal and
  pending action, missing registration, foreign dialog/control retirement and
  invalid title/label/tooltip rollback are checked. Profile bytes/mtimes stay fixed.
- `SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/bank.py build/dev/bank-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal; video/render overrides are absent.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --test-dir build/dev -R '^(bank-account-contract|finance-contract|desktop-contract|desktop-connection-contract|behavior-selection|session-record-contract|session-storage-contract|session-opening-contract)$' --output-on-failure`
  passes all eight relevant regressions. After rebuilding the probes,
  `ctest --test-dir build/dev -R '^(session-record-contract|session-storage-contract|session-opening-contract|default-launch-contract|gameplay-pack-probe|window-lifecycle)$' --output-on-failure`
  passes six checks under the same dummy/software environment.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker elite L1d15 install'`
  passes. Installed app/pack bytes match the build/source, bank_menu.lua is absent
  and source/installed selections agree on ten providers and SHA-256
  f10b6fdf06161e6c1e484b0b5eda64a2e527a2d00f276e16255e2e0a5820048b.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/bank.py build/dev/bank-contract '/tmp/hacker elite L1d15 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker elite L1d15 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker elite L1d15 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes installed-content/app checks using the built contract executable.
- The retained v88 installation creates/reloads an independent generation-1 save.
  v89 rejects it with gameplay-mismatch, preserving all 82 file hashes and
  nanosecond mtimes. Python/JSON, CI YAML/embedded Python, local links, registry,
  installed files, source hashes and complete/staged diff checks pass.

These synthetic/component checks do not establish native interactive/full-retail,
font/OpenGL, physical-input, audible or other-platform parity. Linux/GCC,
Windows/MSVC and hosted CI were not run for v89. General bank security/accounts,
transactions and interest remain unsupported. Tutorial runtime and L3's recurring
custom-rule/save/reload acceptance remain open; neither plan is closed.

Next: **L1d16 Desktop navigation**, completing the single C++ dispatcher and
retiring its UX hosts/examples before tutorial execution. Then continue the
remaining ownership/rule and tutorial slices through the active execution queue.

### L1d16 C++ Desktop navigation, complete locally, 2026-11-09

Desktop now owns fixed gateway/pane/map, dial-completion, public/bank and
mail/composer routing in one C++ dispatcher. Captured link/account/message
identities, dial modes, grants, shared dialogs, staged audio and component
publication retain their mechanisms. Gateway controls register before old-page
retirement; a collision preserves Started and foreign controls. Tutorial notice
text preflights before Links replaces Setup. Existing native text remains in
catalogs, and combining translations preserve gameplay identity.

Retire desktop.navigation, scripts/desktop_navigation.lua, two exports, 28 hosts
and thirteen shared UI feature flags under base 0.90.0/runtime
org.hackerelite.lua-5.5.1.v90. Nine providers remain: four game rules/data, three
pending C++ services and two mixed cases. API 1 and saved fields/schema/wire
formats remain unchanged; v89 saves reject read-only without conversion.
Obsolete navigation-VM suppression/redirection/module/budget fixtures retire.
Real text, resource, stale-control and publication failures remain checked, with
retired flag/target admission checks covering every removed feature. Thirty-seven
other fixture/example files change only exact dependency/runtime versions.

Fresh native recovery and [eleven source paths](docs/source-revisions/2026-11-09-cpp-desktop-navigation.json)
map gateway page generation/callbacks, local/HUD routing, map/remote handoff,
account dial/completion and update order. [Evidence](docs/evidence/cpp-desktop-navigation.md)
records identity, native anchors and retained source-model adapters. Manager
status/instances and exact-path MCP reads work; doctor retains its known
basename/qualified-program mismatch. No Ghidra mutations, native execution or new
source imports occurred. Original HEAD/status and all 153 captured hashes stay
unchanged.

Checks on macOS/AppleClang:

- `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 2`
  passes for all application, probe and contract targets.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --preset dev --output-on-failure --parallel 2`
  passes **140/140**, including routing, map/dial/identity, bank, mail/drafts,
  save/reload, audio mechanisms, localization and lifecycle checks. Earlier
  focused runs exposed two obsolete feature-error expectations and a missing
  update in the removed-dialler-control fixture; both are corrected and pass.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/desktop.py build/dev/desktop-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes component/app startup/close plus all thirteen retired flags and target
  rejection. Disposable profile bytes/mtimes and preferences remain unchanged.
- `SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/desktop.py build/dev/desktop-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal and no video/render overrides.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker elite L1d16 install'`
  passes. Installed application/content match the build/source; the retired
  navigation script is absent. Source/installed selections agree on nine
  providers and SHA-256
  df155ce36d964b55e195c818f389f9234116261d678f2e3da93ffc9e53932e5b.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/desktop.py build/dev/desktop-contract '/tmp/hacker elite L1d16 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker elite L1d16 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker elite L1d16 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes installed-content/app checks using the built contract executable.
- The retained v89 installation creates/reloads a generation-1 session. v90
  rejects it with gameplay-mismatch, preserving all 81 file hashes and nanosecond
  mtimes. Python/JSON, CI YAML/embedded Python, local links, host/feature/provider
  inventories, installed files, source hashes and complete/staged diff checks pass.

These tests do not prove native interactive/full-retail, font/OpenGL, audible,
physical-input or other-platform parity. Linux/GCC, Windows/MSVC and hosted CI
were not run for v90. CI now checks installed Desktop app admission and module
absence. Existing allocation/GPU, authentication/world and gameplay limits remain.

Tutorial T2a routing is complete locally. Gateway Yes still reports unavailable
until T3b supplies the real task; the tutorial runtime and L3 recurring custom-rule
save/restart acceptance remain open. Both plans stay active. Next: **L1d17 autosave
scheduling**, followed by menu music/click, L2 rule splits and the remaining
execution queue. Do not close the original migration before its actual gates pass.

### L1d17 C++ autosave scheduling, complete locally, 2026-11-09

SessionAutosave now owns fixed strict whole-second >60 timing without ContentSet
or VM dependencies. Post-publication start, idempotent start, fractional phase,
wrap/backward guard and one-shot cancellation remain. Clearing a cancellation
token or calling start cannot revive a stopped owner. Frontend/storage retain
visible-state capture, one checked attempt, I/O-inclusive success/failure rebase,
modal-safe feedback and deferred retry. Restore starts a fresh timer; generation,
revision and retained boot completion keep their existing contracts.

Retire session.autosave, scripts/session_autosave.lua, session-autosave-v1 and the
single due(integer)->boolean export under base 0.91.0/runtime
org.hackerelite.lua-5.5.1.v91. There were no hosts. Eight providers remain: four
game rules/data, two pending C++ audio services and two mixed cases. API 1 and
saved fields/schema/wire formats stay fixed; v90 sessions reject unchanged without
conversion. Catalog-only translation remains compatible. Visible feedback wording
is unchanged; context/diagnostics now describe scheduler cancellation. Forty-eight
fixture/example files update only exact dependency/runtime versions.

Fresh Game::Update/App::SaveGame reads and Update disassembly confirm autosave
outside the positive-speed gate, strict signed JLE exclusion at equality and the
post-attempt time refresh. [Evidence](docs/evidence/cpp-autosave.md) records native
identity, boundaries and existing clock/storage adapters. [Three source paths](docs/source-revisions/2026-11-09-cpp-autosave.json)
record read-only comparison; no new implementation is imported. Source HEAD/status
and all 153 captured hashes remain unchanged. Manager status/instances and
exact-path MCP reads succeed; doctor retains its known basename/program mismatch.
No native execution or Ghidra mutation occurred.

Checks on macOS/AppleClang:

- `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 2`
  passes for the application, all probes and contract targets.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/session_autosave.py build/dev/session-autosave-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes timer/frontend checks and app startup/close plus retired feature/target
  rejection without profile/preferences changes. Retired interval/suppression/VM
  cases are removed; real timing, write failure, partial I/O, modal, retry,
  pause/boot, restart and ownership checks remain.
- `SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/session_autosave.py build/dev/session-autosave-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes with Cocoa/Metal and no video/render overrides.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --test-dir build/dev -R '^(session-exit-contract|desktop-contract|session-opening-contract|session-storage-contract|session-record-contract|session-creation-probe|behavior-selection|gameplay-pack-probe|default-launch-contract)$' --output-on-failure --parallel 2`
  passes all nine relevant regressions. The full 140-test result recorded in
  L1d16 remains its historical result; this slice uses the focused checks above.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker elite L1d17 install'`
  passes. Installed app/content match the build/source and session_autosave.lua
  is absent. Source/installed selections agree on eight providers and SHA-256
  4f3143268838c5452576459823484e4b945cf5fc27a240fd4990f49b93456943.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/session_autosave.py build/dev/session-autosave-contract '/tmp/hacker elite L1d17 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker elite L1d17 install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker elite L1d17 install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes installed-content/app checks using the built contract executable.
- The retained v90 installation creates/reloads a generation-1 save. v91 rejects
  it with gameplay-mismatch, preserving all 80 file hashes and nanosecond mtimes.
  Python/JSON, CI YAML/embedded Python, local links, provider/export/flag inventory,
  installed files, source hashes and complete/staged diff checks pass. CI adds
  installed app rejection and retired module absence; hosted jobs were not run.

These synthetic checks do not prove native interactive/world-save, audible,
physical-input or other-platform parity. Linux/GCC and Windows/MSVC were not run
for v91. Native save import and persistent recurring gameplay remain separate.
Automatic persistence does not satisfy L3's custom game-rule/save/restart gate.
Both plans remain active. Next: **L1d18 menu music**, then click feedback, L2 and
the remaining tutorial/migration execution queue.

### L1d18 C++ menu music, complete locally, 2026-11-09

MenuMusic now owns pending request, enabled state, native six-track order/index,
exact 85/128 gain and infinite current-track repeat in C++. It has no ContentSet
or VM dependency; the command-policy class and staged UI-host interface retire.
Resources/AudioOutput keep owned bytes, decoding, repeat/refill, effect voices and
master gains. Repeated request/enable preserves playback; disable/reset retains
intent. Actual missing/corrupt resources close the owner without stopping effects
or retrying after repair. Cancellation remains scoped/idempotent; denied
preparation and old cancelled destruction preserve newer playback.

Frontend retains pre-first-draw setup, idle/paused service, one device across
screens, saved controls and close-after-save lifetime. The probe now accepts only
resource variant/directory, needs no ICU/pack and reports selection/finished state.
CMake/CI/docs use that CLI. Real resource failures replace obsolete custom/silent,
host/signature/gain/budget VM cases; native PCM/master-gain/preference checks remain.
The frontend fixture removes its archived song copy so missing loose data actually
exercises failure, preserving the loader's legitimate archive fallback behavior.

Retire menu.music, scripts/menu_music.lua, menu-music-v1, three exports and two
hosts under base 0.92.0/runtime org.hackerelite.lua-5.5.1.v92. Seven providers
remain: four game rules/data, one C++ click-service migration and two mixed cases.
API 1 and saved fields/schema/wire formats stay fixed; v91 saves reject unchanged
without conversion. Catalog-only translations preserve gameplay identity. No
catalog text, gameplay rule or persistent provider state is added. Forty-seven
other fixture/example files change only exact dependency/runtime versions.

[Evidence](docs/evidence/cpp-menu-music.md) records fresh Init_Music, append/list,
playlist Play/Next/Update/Stop, Finished/PlayMod and options reads. musicVol
assembly and exact raw float/double constants prove native truncation to 85 of
128. [Three source paths](docs/source-revisions/2026-11-09-cpp-menu-music.json)
record read-only comparison; no source implementation was imported. Original
HEAD/status and all 153 captured hashes remain unchanged. Manager status/instances
and exact MCP identity/reads work; doctor retains its known basename/program
mismatch. No native execution or Ghidra mutation occurred.

Checks on macOS/AppleClang:

- `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 2`
  passes for the application, all probes and contract targets.
- `SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/menu_music.py build/dev/menu-music-contract build/dev/hacker-elite-menu-music-probe`
  passes actual native order/wrap/gain/gates, retained-byte repeat with its file
  unavailable, explicit finish, resource/decode failure, effect independence and
  scoped cancellation plus probe selection and bounded decoder error.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/frontend_music.py build/dev/frontend-music-contract build/dev/hacker-elite.app/Contents/MacOS/hacker-elite build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes first-draw/idle/screen/close, startup/later failures, audio teardown,
  retired feature/target rejection without writes and static/shell independence.
  The same command without video/render overrides passes with Cocoa/Metal.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/audio_preferences.py build/dev/audio-preferences-contract build/dev/hacker-elite-preferences-probe build/dev/hacker-elite.app/Contents/MacOS/hacker-elite build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes PCM gain products, mute, music disable/reset, independent effects, saved
  settings, failure/retry and strict first-time state.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --test-dir build/dev -R '^(click-sound-contract|notification-sounds-contract|loading-sounds-contract|un05-contract|effect-voices-contract|desktop-contract|login-restore-contract|startup-routing-contract|behavior-selection|session-record-contract|default-launch-contract)$' --output-on-failure --parallel 2`
  passes all eleven regressions. The separate audio-output-contract check passes,
  retaining the independent refill/UI-stall contract from the earlier audio fix.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker elite L1d18 install'`
  passes. Installed app/content match build/source; menu_music.lua is absent.
  Source/installed probes agree on seven providers/scripts and SHA-256
  609034d5650b230327b3aebf62c66a6c50f63eb054f953f704d80575b80d673a.
- `SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/menu_music.py build/dev/menu-music-contract '/tmp/hacker elite L1d18 install/bin/hacker-elite-menu-music-probe'`
  passes. The frontend driver also passes with installed app/ICU/pack paths and
  the built frontend contract executable under the dummy/software environment.
- Retained v91 tools create/reload a generation-1 save. v92 rejects it with
  gameplay-mismatch, preserving all 79 file hashes and nanosecond mtimes.
  Python/JSON, CI YAML/embedded Python, local links, provider/host/flag inventory,
  installed files, source hashes and complete/staged diff checks pass. Configured
  CI uses the new probe CLI and checks retired module absence; no hosted job ran.

Dummy PCM, bounded fixtures and Cocoa UI checks do not prove physical playback,
listening, native song/loop-seam/mix timing, hotplug or every retail/platform
variant. Linux/GCC and Windows/MSVC were not run for v92. Native fades/automatic
failed-load retry and decoder adapters remain explicit. Tutorial execution, L3's
recurring gameplay/save/restart proof and broader acceptance remain open.
Next: **L1d19 click feedback**, followed by L2 and the remaining execution queue.

### L1d19 C++ click feedback, complete locally, 2026-11-09

ClickSound now preloads fixed sounds/mouseclick.wav at exact native 32/128 gain
without ContentSet/VM inputs. Ready/Unavailable replace the selected silent state.
Real missing/corrupt samples remain unavailable after repair; a fresh owner can
retry. Preparation cancellation preserves existing clicks, other effects and
music. ButtonManager/Frontend retain pressed-state order, repeats, passive/
keyboard silence, stale-control guards, binding across screens and accepted-close
cancellation after required saving. AudioOutput keeps the shared fifteen voices,
owned bytes, sample/master gains and feeder. The audio-content CMake target no
longer links the content runtime; its music probe has no Lua symbols.

Retire ui.click, ui-click-v1, configure/click_sound and scripts/click_sound.lua
under base 0.93.0/runtime org.hackerelite.lua-5.5.1.v93. Six providers remain:
four game rules/data and two mixed bank/Links controllers. Their rules must stay
in Lua when their views move to C++. No catalog, game rule, saved field/schema/
wire change is added. v92 identities reject unchanged without a converter;
catalog-only contributions preserve gameplay identity. Forty-seven other fixture/
example files change only exact dependency/runtime versions. CI checks installed
module absence and reuses the revised click driver; no hosted job was run.

[Evidence](docs/evidence/cpp-click-sound.md) records fresh mouse, button_click,
EclClickButton, default callbacks, SgPlaySound and SgInitialise reads. Imported and
disk identity agree; saved revision remains unchanged. Manager status/instances
and exact MCP reads work; doctor retains the known basename/path mismatch.
[Four source paths](docs/source-revisions/2026-11-09-cpp-click-sound.json) were
compared read-only, with no source implementation imported. Original HEAD/status
and all 153 captured file hashes remain unchanged. The retained preload-once
adapter differs from native failed-load retry on later clicks.

Checks on macOS/AppleClang:

- `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 2`
  passes all application/probe/contract targets, including the subsequent relink
  after removing the audio target's content-runtime dependency.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/click_sound.py build/dev/click-sound-contract build/dev/hacker-elite.app/Contents/MacOS/hacker-elite build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes real PCM quarter/sample/master gain, cached playback, shared exhaustion,
  resource failure/repair, preparation cancellation and control/frontend lifetime.
  Live checks pass fixed startup, one unavailable diagnostic and retired feature/
  target rejection without profile/preferences writes. The same command without
  video/render overrides passes with Cocoa/Metal. Both use dummy audio.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --test-dir build/dev -R '^(audio-preferences-contract|frontend-music-contract|menu-music-contract|audio-output-contract|notification-sounds-contract|loading-sounds-contract|gateway-sounds-contract|effect-voices-contract|desktop-contract|login-restore-contract|behavior-selection|session-record-contract|default-launch-contract)$' --output-on-failure --parallel 2`
  passes all thirteen regressions, including the existing UI-stall/refill check.
  This is a focused result, not a fresh full-suite result.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker elite L1d19 install'`
  passes; installed app/content match build/source and click_sound.lua is absent.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/click_sound.py build/dev/click-sound-contract '/tmp/hacker elite L1d19 install/hacker-elite.app/Contents/MacOS/hacker-elite' '/tmp/hacker elite L1d19 install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker elite L1d19 install/share/hacker-elite/packs/org.hackerelite.base'`
  passes installed app/content checks using the built contract executable.
- Retained v92 tools create/reload a generation-1 save. v93 rejects it with
  gameplay-mismatch, preserving all 78 file hashes and nanosecond mtimes.
  Source/installed selection agrees on six providers/scripts and SHA-256
  3131690f2ff3e89fc3b626a7747983c1f6b05d451cb95e8d48cb98975df409ea.
  Changed/new Python/JSON/local links, retained provenance, CI YAML/embedded Python,
  API inventory, source hashes and complete/staged diff checks pass.

These synthetic PCM/Cocoa checks do not prove physical playback/listening, native
sample/mix/latency, every retail variant or Linux/GCC/Windows/MSVC execution.
No native runtime or Ghidra mutation was used. Tutorial execution, persistent
recurring custom gameplay and broader migration acceptance remain open. Both
plans remain active. Next: **L2a bank terms/account**, then L2b and the remaining
tutorial/migration execution queue.

### L2a bank loan terms/account split, complete locally, 2026-11-09

Selected bank.loan-terms now exposes host-free annual_rate(integer) -> integer.
Default Lua preserves the native inclusive 3000/7000/10000 thresholds for
20/40/70%, otherwise 100%. Principal and whole-percent result are nonnegative
int32, without float coercion. SessionOpening prepares BankLoanTerms for new and
restored sessions; checked publish transfers it to GameSession. The game API
works before page creation and after page cancellation. Failed replacement
preparation preserves live state, revision and selected terms. Rule errors latch
until session replacement; page reopening cannot select a fallback or revive it.

BankAccountPage owns fixed catalogs/layout, immediate/strict >5-whole-second
polling, captured values, Close/Escape and staged text publication in C++.
Desktop retains pause, transient bank access and page replacement. Rule/text/
registration failures retain accepted presentation; UI-only failure/cancellation
does not cancel the game rule. The public custom example supplies 17% through
3000 via the same API and appears in the unchanged C++ account view. Translation
contributions remain separate and preserve gameplay identity. No interest charge,
persistent provider state or recurring-gameplay acceptance is claimed.

Base 0.94.0/runtime org.hackerelite.lua-5.5.1.v94 retire desktop.bank-account,
bank_account.lua, its three exports/seven hosts and desktop-bank-account-v1;
add bank.loan-terms, bank-loan-terms-v1 and annual_rate. Six providers remain:
five game rules/data and the mixed Links case. API 1, catalog IDs and saved
fields/schema/wire formats stay fixed. v93 sessions reject unchanged without
conversion. Forty-seven other fixtures/examples change only exact version pins.
CI uses the account driver's --app checks and tests retired/new module presence;
configured jobs are not executed-platform evidence.

[Evidence](docs/evidence/bank-loan-terms.md) records fresh AccountScreenInterface
Create/Update/Close/Escape and signed threshold/strict-time disassembly. The
source immediate-first-poll/UI-uptime adapter remains explicit. Manager status/
instances and exact MCP reads work; doctor retains its known basename/path
mismatch. Binary identity and saved revision agree with earlier evidence; no
native execution or Ghidra mutation occurred. [Two source paths](docs/source-revisions/2026-11-09-bank-loan-terms.json)
were compared read-only with no new implementation imported. Original HEAD/status
and all 153 captured hashes remain unchanged; notices/provenance are preserved.

Checks on macOS/AppleClang:

- `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 2`
  passes all targets. The final account ownership fixture also passes its focused
  rebuild with --target bank-account-contract. No dependency/toolchain changes.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/bank_account.py build/dev/bank-account-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes exact default boundaries and the actual custom example, contract/result/
  host/budget/module errors, cancellation/latching, translation identity, game/view
  ownership, failed preparation, first/later errors, foreign registration and
  text/tooltip rollback. Live startup/retired API checks preserve profile/
  preferences bytes/mtimes. The final fixture configures real tooltip preflight
  and shares the existing ICU owner. The same command without video/render
  overrides passes on Cocoa/Metal, with dummy audio.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/bank.py build/dev/bank-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes English/en-xa dial/menu/account painting, native APR boundaries,
  immediate/strict/paused polling, OK/Escape/dialog handling and app checks.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --test-dir build/dev -R '^(session-opening-contract|session-clock-contract|session-exit-contract|session-autosave-contract|desktop-contract|finance-contract|login-restore-contract|session-record-contract|behavior-selection|gameplay-pack-probe|default-launch-contract)$' --output-on-failure --parallel 2`
  passes all eleven focused regressions; this is not a fresh full-suite result.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker elite L2a install'`
  passes. Installed app/content match build/source; bank_account.lua is absent
  and bank_loan_terms.lua is present. Source/installed selection agrees on six
  providers/scripts and SHA-256
  03cc36efd7c4d625bbd645384e9b81854cd88230380645db8a4192ab568d0a46.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/bank_account.py build/dev/bank-account-contract '/tmp/hacker elite L2a install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker elite L2a install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker elite L2a install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes installed content/app checks with the built contract executable.
- Retained v93 tools create/reload a generation-1 save. v94 rejects it with
  gameplay-mismatch, preserving all 77 file hashes and nanosecond mtimes.
  Changed/new Python/JSON/local links, CI YAML/embedded Python, API inventory,
  retained provenance, installed files, source hashes and full/staged diff checks
  pass. No hosted job ran.

Synthetic rule/UI checks do not prove native interactive/world/save, physical
input/IME, listening or other-platform parity. Linux/GCC and Windows/MSVC were
not run for v94. Tutorial/task execution, durable recurring game rules and broader
acceptance remain open. Both plans remain active. Next: **L2b Links policy/view**,
then the remaining tutorial/migration execution queue.

### L2b link permission/view split, complete locally, 2026-11-09

Session-owned WorldLinkPolicy now selects host-free can_remove(string) -> boolean.
Default Lua protects only InterNIC; the public custom example protects the test
machine instead. GameSession validates current saved index/address/host, prepares
original/remaining lists and commits once after ownership/revision/full-list/
policy checks. Moves invalidate old candidates; stale, foreign, consumed, reset
and cancelled commits cannot mutate links. Rule failures/cancellation latch
without fallback; UI teardown does not cancel the rule. Custom deletion and
selected protection survive ordinary save/reload without a view. This one-shot
operation does not satisfy L3's recurring-gameplay gate.

C++ Links owns literal ASCII matching before the name cap, full/filtered order,
separate row/thumb offsets, two-pass deletion refresh, editing/IME, scrolling,
display cycling and connect intents. Row/text preparation precedes game commit;
accepted list/rows survive failures. Existing map/modal/pause and transient
publication/lifetime guards remain. Catalogs and producer-owned names stay
independent of permission selection. Obsolete custom filter/UX VM cases retire;
real matching/name failures and default UI contracts remain.

Base 0.95.0/runtime org.hackerelite.lua-5.5.1.v95 retire desktop.links,
desktop_links.lua, three exports/five hosts and both UI feature flags. Add
world.link-policy/world-link-policy-v1 and can_remove. All six providers are game
rules/data. API 1, catalog IDs and saved fields/schema/wire formats stay fixed;
v94 sessions reject unchanged without conversion. Translation-only selection
preserves gameplay identity. Forty-eight other fixtures/examples change only
exact version pins. CI adds installed app rejection and retired/new file checks;
configured jobs are not executed-platform evidence.

[Evidence](docs/evidence/world-link-policy.md) records fresh DeleteLinkClick,
Agent::RemoveLink, ApplyFilter/LowerCaseString, ShowLinkClick and LinkClick reads.
Manager/exact-path MCP identity and saved revision agree; doctor retains the
known basename/path mismatch. No native execution or Ghidra mutation occurred.
[Two source paths](docs/source-revisions/2026-11-09-world-link-policy.json) were
compared read-only with no new implementation imported. Source HEAD/status and
all 153 captured file hashes remain unchanged; retired provenance is preserved.

Checks on macOS/AppleClang:

- `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 2`
  passes all targets. The final filter fixture rebuild passes with
  --target links-contract. No toolchain/dependency changes.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/links.py build/dev/links-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --app build/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
  passes rule/default/custom/error contracts, prepared removal guards, custom
  save/reload, rendering/actions/lifetime and app rejection without writes.
  The same driver with --filter-only passes literal/ASCII byte matching,
  non-ASCII case distinction, full names before cap, offsets, filtered saved
  identity, deletion/shrink order, editing, translation and failed-name rollback.
  Both modes pass without video/render overrides on Cocoa/Metal, with dummy audio.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --test-dir build/dev -R '^(desktop-contract|desktop-quick-link-contract|desktop-connection-contract|map-handoff-contract|expanded-map-contract|compact-map-contract|bank-account-contract|session-opening-contract|session-exit-contract|session-record-contract|behavior-selection|gameplay-pack-probe|default-launch-contract)$' --output-on-failure --parallel 2`
  passes all thirteen focused regressions; no fresh full-suite claim.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker elite L2b install'`
  passes. App, base content and all installed examples match source/build;
  desktop_links.lua is absent and world_link_policy.lua is present. Source/
  installed selection agrees on six providers/scripts and SHA-256
  eebb5e2f21a099f21ff8c3eab5a66fa71efa2f177b82430618325fdeaca20030.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/links.py build/dev/links-contract '/tmp/hacker elite L2b install/share/hacker-elite/icu/icudt79l.dat' '/tmp/hacker elite L2b install/share/hacker-elite/packs/org.hackerelite.base' --app '/tmp/hacker elite L2b install/hacker-elite.app/Contents/MacOS/hacker-elite'`
  passes with installed content/app and built contract executable. The same
  installed paths with --filter-only also pass. Installed pack-probe --invoke,
  typed argument JSON, base and installed custom example return the two opposite
  protection decisions for InterNIC/test-machine addresses through the public API.
- Retained v94 tools create/reload a generation-1 save. v95 rejects it with
  gameplay-mismatch, preserving all 78 file hashes and nanosecond mtimes.
  Changed/new Python/JSON/local links, CI YAML/embedded Python, API inventory,
  retained provenance, source hashes and complete/staged diff checks pass.

Synthetic checks do not prove native world/save/pixel, physical input/IME,
listening or other-platform parity. Linux/GCC, Windows/MSVC and hosted CI were
not run for v95. Tutorial/task execution, L3 recurring state/RNG/order and broader
acceptance remain open. Both plans remain active. Next: **T2b selected tutorial
rule/state**, followed by task ownership/live launch and the remaining queue.

### T2b chapter-1 tutorial rule/state, complete locally, 2026-11-10

Selected tutorial.progression now implements all 29 native chapter-1 branches
in base Lua. Next sets a latch; eligible Tick advances once. Lua preserves
inherited flags, real pane/map predicates, missing-mail/mission redirects,
Skip/menu suspension and restart at 1.1. Native subject/employer comparisons
map explicitly to stable initialized SessionText keys, independent of language.
The 29 English narratives match the ledger and hash-verified ELF bytes; en-xa
entries are authored separately. Original wording is not re-licensed.

Game-owned TutorialProgression borrows a booted GameSession and frozen content
selection. It stages an opaque nonnegative int64 token and at most one semantic
lesson/suspension outcome, validates catalog authority and cancellation/session
identity, then commits without throwing. Errors preserve the accepted snapshot
and retire the instance without fallback. No UI/navigation/reveal/hint/audio
host is added. Saving keeps the context alive; session reset/republication
invalidates it, and a new context starts 1.1. Shared task ownership, automatic
load teardown, CPU scheduling and live daemon launch remain T3a/T3b. The visible
launcher still reports unavailable.

Base 0.96.0/runtime org.hackerelite.lua-5.5.1.v96 add tutorial-progression-v1,
tutorial.progression and its advance export with lesson/suspend hosts. All seven
providers are game rules/data. API 1, saved fields/schema/wire formats and the
six other rules' signatures stay fixed. v95 saves reject unchanged without
conversion. Fifty existing test/example files change only exact version pins.
The installed public tutorial example uses a Finance objective and owned text
through the same API. This transient rule does not satisfy L3 recurring gameplay.

[Evidence](docs/evidence/tutorial-progression.md) records fresh exact-path MCP
identity/analysis and chapter/completion/Tick/Next/menu reads. Manager remains
ready; doctor retains its basename/full-path mismatch. No native execution or
Ghidra mutation occurred. [Read-only source comparison](docs/source-revisions/2026-11-10-tutorial-progression.json)
imports no implementation. Original HEAD/status and 153 baseline hashes remain
unchanged. Architecture, pack contract, source mapping, registry, README and
both plan checkpoints identify the implemented boundary and next dependencies.

Checks on macOS/AppleClang:

- `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 2`
  passes all targets, including the final borrowed-owner header refinement.
  No dependency/toolchain change.
- `caffeinate -is python3 tests/tutorial_progression.py build/dev/tutorial-progression-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes default/custom graph objectives, repeated/disabled Next, one-step Tick,
  branch/deletion/map/entry inheritance, catalog/pseudo/translation identity,
  staged errors/types/budgets/duplicate effects, cancellation/identity/lifetime,
  unchanged world/RNG/profile/storage, ordinary save and transient restore.
  Final `ctest --test-dir build/dev -R '^tutorial-progression-contract$' --output-on-failure`
  also passes through pinned CMake 3.28.4.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --test-dir build/dev -R '^(tutorial-progression-contract|session-opening-contract|session-clock-contract|session-exit-contract|session-autosave-contract|session-record-contract|session-storage-contract|session-creation-contract|login-restore-contract|behavior-selection|behavior-lifecycle|gameplay-pack-probe|gameplay-pack-contract|base-catalog-contract|catalog-selection|default-launch-contract|desktop-contract|bank-account-contract|links-contract)$' --output-on-failure --parallel 2`
  passes all nineteen focused checks. This is not a fresh full-suite result.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker elite T2b install'`
  passes. Installed app, base pack and examples match build/source. Installed
  base/custom content passes the same tutorial driver with the built contract
  executable and explicit --example installed path. Installed asset-free
  --smoke-test passes with dummy/software video and dummy audio.
- Retained v95 tools create/reload a generation-1 save. v96 rejects it with
  gameplay-mismatch, preserving all 79 file hashes and nanosecond mtimes.
  Source/installed selection agrees on seven rules/scripts and SHA-256
  0009ed420e589e4c5527c8e3783eb290875d3869d87b416d96452667855099ec.
- Changed/new Python/JSON/local links, CI YAML/embedded installed-check Python,
  version-only fixture diffs, narrative/ELF hashes, provenance, source hashes,
  installed files and complete/staged diff checks pass. CI config adds the
  installed tutorial contract/example; no hosted job ran.

Headless state checks and shell smoke prove no visual, audible, physical-input,
native-world/save or other-platform parity. Linux/GCC and Windows/MSVC were not
run for v96. Task registry/daemon, mission pane, chapters 2/3, hacking/copy/mission
mechanics, durable recurring rules and broader acceptance remain open. Both plans
remain active. Next: **T3a shared task ownership**, then T3b daemon launch and the
remaining execution queue.

### T3a1 portable task arithmetic, complete locally, 2026-11-10

ExtendedFloat supplies finite binary80 values with 64-bit-significand nearest-even
arithmetic, explicit binary64 stores and signed-32 truncation. Software modes and
exception flags are per-thread; hardware rounding/exception state is untouched,
including rejected signaling NaN input. Signed zero, gradual underflow and wider
intermediate range remain supported. Invalid/nonfinite and unrepresentable
conversions throw without changing input values. There are no task constants,
allocation rules, clocks, Lua bindings or registry operations in this helper.

CMake pins the official Berkeley SoftFloat 3e archive by SHA-256
21130ce885d35c1fe73fc1e1bf2244178167e05c6747cad5f450cc991714c746. Its 43-file C11
subset uses standard 64-bit integer operations, 8086 specialization and target
byte order, without compiler int128/intrinsic helpers. C++ constinit TLS
references match constant C definitions; no C++ initialization wrapper is
required. Existing compiler/toolchain floors stay fixed. The exact upstream
license installs in shared and macOS bundle paths; NOTICE records the dependency.

[Evidence](docs/evidence/task-arithmetic.md) records fresh native identity,
full SvbCycle and add/remove/change/compensate disassembly, explicit stores and
redistribution's multiplication order. A live total can exceed one while its
stored double equals one; using the latter would delay dispatch. The recovered
1/.05 constants were read from the hash-verified ELF. The chosen numeric profile
passes exact-rational and independent hardware x87 checks. The ambient FPU mode
of a running retail process remains unmeasured; no native runtime parity is
claimed. Ghidra was read-only and doctor's known path/basename mismatch remains.
[Source comparison](docs/source-revisions/2026-11-10-task-arithmetic.json) imports
no implementation. Original source HEAD/status and all 153 hashes stay unchanged.

Base 0.96.0/runtime v96, seven providers, script hosts, saved fields/schema/wire
formats and resolved gameplay identity remain unchanged. T3a2 must expose the
needed numeric operations through a bounded, versioned selected Lua policy
contract. T3a3 must implement shared task ownership/dispatch and CPU controls.
The live Tutorial launcher remains unavailable. Both plans stay open.

Checks on Intel macOS/AppleClang:

- `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=OFF`
  fetches/verifies the new archive. After population, the same configure with
  -DFETCHCONTENT_FULLY_DISCONNECTED=ON passes. The dev tree is left offline.
- `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 2`
  passes all targets with the final adapter. Offline reconfiguration/rebuild
  also passes; all 451 extracted upstream files match the pinned archive bytes.
- `caffeinate -is python3 tests/extended_float.py build/dev/extended-float-contract`
  passes exact Fraction references for 500 arithmetic triples and 505 work cases,
  full result bits/double stores, strict work boundary, truncation, rounding,
  errors, signed zero and four concurrent threads. Final focused rebuild/recheck
  also passes extended overflow and gradual-underflow boundaries. The independent
  x87 oracle executes under explicit 0x037f and agrees. It is test-only hardware
  arithmetic, not retail game execution or a production long-double dependency.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --test-dir build/dev -R '^(extended-float-contract|tutorial-progression-contract|session-opening-contract|session-record-contract|session-storage-contract|behavior-selection|gameplay-pack-probe|base-catalog-contract|default-launch-contract)$' --output-on-failure --parallel 2`
  passes all nine focused checks, including the final signaling-NaN guard.
  This is not a fresh full-suite result.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker elite T3a1 install'`
  passes. App/base bytes match build/source; shared and bundle SoftFloat license
  bytes match upstream COPYING.txt. Installed asset-free --smoke-test passes
  with dummy/software video and dummy audio.
- Retained pre-slice v96 tools create/reload a generation-1 save. New probes load
  it successfully with all 81 file hashes and nanosecond mtimes unchanged. The
  selection still has seven providers and SHA-256
  0009ed420e589e4c5527c8e3783eb290875d3869d87b416d96452667855099ec.
  Python/JSON/local links, CI YAML/embedded Python, source/dependency/license
  checks and full/staged diff checks pass. CI adds the arithmetic contract and
  installed-license check; no hosted job ran.

No Linux/GCC, Windows/MSVC, Apple Silicon or native retail process execution was
run for this slice. Numeric/headless/shell checks prove no live task scheduling,
physical-input, visual/audio or recurring-gameplay/save/restart acceptance.
T3a is still in progress. Next: **T3a2 selected Lua CPU policy**, then shared task
registry/dispatch and the remaining tutorial/migration queue.

### T3a2 selected Lua CPU policy, complete locally, 2026-11-10

TaskCpuPolicy activates org.hackerelite.base:tasks.cpu-policy through the public
selection API. Lua owns cycle eligibility/budget, allocation, +/-0.2 priority
adjustments, redistribution/compensation and per-task work eligibility/counts.
The default preserves positive-speed/100 ms cadence, integer CPU-speed/10 budget,
no speed multiplier, exact extended arithmetic/store order, deficit-only
compensation and strict >1 work dispatch. It does not normalize priority totals.
One invocation computes one current task so later dispatch can observe callback
changes before evaluating the next task.

C++ supplies immutable inputs, complete staged candidates, validation and ten
bounded binary80 operations. Scratch IDs expire after each call and never reset
within their owner. Partial, invalid, cancelled or failed selected output latches
the instance inactive without publishing or falling back. Caller input errors
reject before Lua without poisoning a valid owner. The 256-task/16384-value
limits are engine resource bounds, not native caps. No registry, clock owner,
callbacks, CPU control wiring or live Tutorial launch is implemented yet.

[Evidence](docs/evidence/task-cpu-policy.md) records fresh exact native identity,
full timing/cycle/priority/click disassembly, the one-ULP redistribution
counterexample and lower-clamp signed-zero detail. The chosen p64 arithmetic
profile passes rational/x87 checks; running-retail ambient FPU mode remains
unmeasured. Ghidra was read-only. [Source comparison](docs/source-revisions/2026-11-10-task-cpu-policy.json)
imports no implementation; source HEAD/status and all 153 hashes stay fixed.

Base 0.97.0/runtime v97 add the eighth game-rule provider, three exports and
fourteen context hosts. API 1, saved fields/schema/wire formats, catalogs and
seven other rule signatures stay fixed. 48 existing test drivers and four
existing public examples only repin their exact base dependency. The new
org.example.cpu-policy example changes cadence/budget/allocation/work through
the same installed API. Translation-only contributions preserve gameplay identity.
v96 saves reject unchanged; no converter is supplied.

Checks on Intel macOS/AppleClang:

- `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 2`
  passes all targets with the final cycle API. The populated dev tree remains
  configured with FETCHCONTENT_FULLY_DISCONNECTED=ON; no dependency/toolchain
  floor changed in this slice.
- `caffeinate -is python3 tests/task_cpu_policy.py build/dev/task-cpu-policy-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes 434 allocation and 505 work cases against exact Fraction references,
  full double bits, cadence/pause/speeds/budget boundaries, maximum-size default
  calls, actual custom policy, translation identity, input/staging/type/numeric
  lifetime errors, budgets, retained owner and cancellation/failure latching.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --test-dir build/dev -R '^(task-cpu-policy-contract|extended-float-contract|tutorial-progression-contract|session-opening-contract|session-clock-contract|session-exit-contract|session-autosave-contract|session-record-contract|session-storage-contract|session-creation-contract|login-restore-contract|behavior-selection|behavior-lifecycle|gameplay-pack-probe|gameplay-pack-contract|base-catalog-contract|catalog-selection|default-launch-contract|desktop-contract|bank-account-contract|links-contract)$' --output-on-failure --parallel 2`
  passes all 21 focused checks. This is not a fresh full-suite result.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker elite T3a2 install'`
  passes. Installed app/base/examples match build/source. The same CPU driver
  passes against installed base/ICU and --example installed custom pack, using
  the built contract executable. Installed asset-free --smoke-test passes with
  dummy/software video and dummy audio.
- Retained v96 tools create/reload a generation-1 save. v97 rejects it with
  gameplay-mismatch, preserving all 81 file hashes and nanosecond mtimes.
  Source/installed selection agrees on eight rules/scripts and SHA-256
  1d411e4d5389d972fbf165a95f262590084eaf812e9534691309961d53e0415f.
- Changed/new Python/JSON/local links, CI YAML/embedded Python, version-only
  repins, provenance, source inventory, installed files and full/staged diff
  checks pass. CI now checks the installed CPU script/example contract; no hosted
  job ran.

No Linux/GCC, Windows/MSVC, Apple Silicon or retail process execution ran for
this slice. Headless policy and shell smoke establish no live task ordering,
physical-input, visual/audio or durable recurring-gameplay/save/restart parity.
Both plans remain open. Next: **T3a3 shared task ownership/dispatch**, then T3b
daemon launch and the remaining tutorial/migration queue.

### T3a3a shared task registry/session dispatch, complete locally, 2026-11-10

TaskRegistry owns ordered transient payloads, owner/instance handles and current
selection. Duplicate names retain independent cursors and first-name lookup.
It consumes selected Lua CPU candidates for allocation, cadence/budget and each
current task's work. Accumulated work publishes before one Tick, remainder only
to the same surviving handle. Callback priority changes affect later tasks;
live-index removal and same-cycle append order match the recovered traversal.
Retained entries and a retained session registry defer destruction until the
executing callback returns, including reset from inside Tick. Reentrant dispatch
rejects. Task errors retire the offending payload; CPU/post-clock failures freeze
dispatch without fallback or replay. Already completed callbacks stay committed.
Frozen registries reject Tutorial intents and new launches before rule execution.

GameSession prepares an empty registry before storage/publication, owns actual
selected Tutorial tasks and supplies headless typed observations/clock inputs.
Installed launch checks live canonical title/exact finite float version; direct
Script43 launch preserves its lack of an installed-file check. Unsupported tools
remain unavailable. Tutorial ignores work units and advances at most once per
eligible callback; UI intents cannot inject Tick. The monotonic uint32 adapter
preserves wrap/pause, samples again after one due dispatch including an empty
list, and rebases ambiguous backward/half-range jumps. Lua keeps cadence/rates.

Save and failed save/logoff/publication preserve live tasks. Successful restore,
reset/logoff and destruction cancel them; relaunch starts lesson 1.1 with fresh
handles. No task, timestamp, selection or VM is saved. Base 0.97.0/runtime v97,
all eight scripts/providers, primitive bindings, catalogs and saved formats stay
fixed. Previous v97 records remain compatible. Selected content/GameSession must
outlive launched Tutorial contexts; borrowed snapshots expire at task changes.

[Evidence](docs/evidence/task-registry.md) records fresh native identity and
cycle/register/remove disassembly plus launch/update/constructor/Save/Load reads.
[Six source files](docs/source-revisions/2026-11-10-task-registry.json) were
compared; no source implementation is imported. Original source HEAD/status and
all 153 captured hashes stay unchanged. Ghidra was read-only and retail ambient
FPU mode remains unmeasured.

Checks on Intel macOS/AppleClang:

- `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 2`
  passes all targets with the final registry/session implementation. The dev tree
  remains offline with populated dependencies; toolchain floors stay fixed.
- `caffeinate -is python3 tests/task_registry.py build/dev/task-registry-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes default/custom actual dispatch, pre/post-work, callback priority changes,
  live removal/append, identity/selection, empty cycles, pause/stalls/wrap/rebase,
  reentrancy, post-clock failure, selected CPU/task failures and cancellation.
  Real session checks cover one-transition Tutorial ticks/observations, independent
  contexts, unchanged world/RNG bytes, save success/failure, restore preparation/
  cancellation/publication, restart/recreation, reset inside Tick and logoff.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --test-dir build/dev -R '^(task-registry-contract|task-cpu-policy-contract|extended-float-contract|tutorial-progression-contract|session-opening-contract|session-opening-probe|session-startup-contract|session-clock-contract|session-exit-contract|session-autosave-contract|session-record-contract|session-storage-contract|session-creation-contract|login-restore-contract|gateway-boot-contract|behavior-selection|behavior-lifecycle|gameplay-pack-probe|gameplay-pack-contract|base-catalog-contract|catalog-selection|default-launch-contract|desktop-contract|bank-account-contract|links-contract)$' --output-on-failure --parallel 2`
  passes all 25 focused checks. This is not a fresh full-suite result.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev --prefix '/tmp/hacker elite T3a3a install'`
  passes. Installed app/base/examples match build/source. The registry driver
  passes against installed base/ICU and --examples installed pack directory,
  using the built contract executable. Installed asset-free --smoke-test passes
  with dummy/software video and dummy audio.
- Retained T3a2 v97 tools create/reload a generation-1 save. New probes load it
  unchanged, preserving all 83 file hashes and nanosecond mtimes. Source/installed
  selection agrees on eight providers and SHA-256
  1d411e4d5389d972fbf165a95f262590084eaf812e9534691309961d53e0415f.
  All script/manifest/runtime/catalog bytes match the pre-slice version.
- Changed/new Python/JSON/local links, CI YAML/embedded Python, provenance,
  source inventory, installed files and complete/staged diff checks pass. CI adds
  installed registry/default/custom contract execution; no hosted job ran.

Desktop does not yet feed the registry its clock/observations. CPU controls and
view/target lifecycle remain **T3a3b**; the visible launcher/daemon remains T3b.
T3a is still in progress. No Linux/GCC, Windows/MSVC, Apple Silicon or retail
process ran. These headless/shell checks establish no physical-input, visual/audio,
full tutorial or durable recurring-gameplay/save/restart parity. Both plans and
the remaining migration/acceptance queue stay open.

### T3b1 tutorial replay flag and daemon, complete locally, 2026-11-10

`./hacker-elite --run-tutorial` now starts one fresh selected Tutorial after agent
login or completed boot. The flag also works through --play and explicit --login;
preview, duplicates and explicit login without profile storage reject it. It
uses Script43-style direct admission, keeps the current agent/world, and saves
neither request nor cursor. Close does not relaunch it; the next flagged process
starts afresh. This user-requested slice brings the visible daemon and Desktop
clock/observations forward from T3a3b/T3b without counting their remaining work
complete.

TutorialDaemon owns C++ controls, reveal, chapter menu and pointer following.
Next only latches the selected Lua rule; Desktop feeds actual pane/map
observations and the shared monotonic TaskClock into the existing registry.
There is no second scheduler or UX Lua API. Skip and chapter-one selection use
the selected rule. Later chapters show an explicit unavailable notice. Weak
callbacks validate session revision/registry/handle; Close/error/teardown remove
controls and cancel reveal. Failed preparation removes its added task when the
selected CPU registry permits cleanup, with visible feedback and no fallback.

Reference English preserves native geometry, disabled-Next feedback and reveal
durations. Localized panels grow to at most 200 pixels; oversized text rejects,
and single-line controls clip expansion. Blank-canvas logical pointer position
now survives hover clearing, fixing native pointer following. Modal and daemon
input order matches drawing. CPU columns, hide/show recreation and owned hints
remain unfinished, as do ordinary gateway/software launch and mission details.

[Evidence](docs/evidence/tutorial-replay.md) records exact native identity,
function/control/text mappings and adapters. Imported SHA-256/analyzed state and
on-disk bytes agree; Ghidra remains read-only. Eighteen native UI strings plus
one authored unavailable notice enter the catalogs/provenance. All eight scripts,
manifest, bindings/runtime v97 and save formats remain unchanged. Catalog-only
additions preserve gameplay SHA-256
1d411e4d5389d972fbf165a95f262590084eaf812e9534691309961d53e0415f.

Checks on Intel macOS/AppleClang 21, dummy/software SDL and dummy audio:

- `caffeinate -is uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 2`
  passes all targets. Populated dependencies remain offline; toolchain floors
  and dependency pins are unchanged.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is python3 tests/tutorial_replay.py build/dev/tutorial-replay-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passes restored replay, deferred boot replay, no-flag/one-shot behavior,
  unchanged stored bytes/mtimes, real default/custom Lua objectives and shared
  CPU ticks, disabled Next feedback, chapter menu, movement/right drop,
  failed-art cleanup and en-xa panel growth. It uses synthetic assets and
  temporary profiles, not personal saves.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --test-dir build/dev -R '^(tutorial-replay-contract|task-registry-contract|task-cpu-policy-contract|extended-float-contract|tutorial-progression-contract|session-opening-contract|session-opening-probe|session-startup-contract|session-clock-contract|session-exit-contract|session-autosave-contract|session-record-contract|session-storage-contract|session-creation-contract|login-restore-contract|gateway-boot-contract|behavior-selection|behavior-lifecycle|gameplay-pack-probe|gameplay-pack-contract|base-catalog-contract|catalog-selection|default-launch-contract|desktop-contract|bank-account-contract|links-contract|login-pointer-contract|login-input-contract|configured-input-contract|scroll-bar-contract|expanded-map-contract|compact-map-contract|map-handoff-contract|software-launcher-contract|message-box-contract)$' --output-on-failure --parallel 2`
  passes all 35 focused checks. This is not a fresh full-suite result.
- `uv run --no-project --with cmake==3.28.4 cmake --install build/dev` refreshes
  **out/dev**. Installed executable/base/examples/notices match build/source.
  `tests/tutorial_replay.py` passes with the built contract, installed ICU/base
  and `--examples out/dev/share/hacker-elite/examples/packs`.
  `tests/default_launch.py out/dev/hacker-elite.app/Contents/MacOS/hacker-elite build/dev/default-launch-contract out/dev/share/hacker-elite/packs/org.hackerelite.base`
  passes bare replay startup for both resource layouts and the asset-free shell.
- Retained T3a3a v97 tools create/reload generation 1. The new storage probe
  loads that save without changing any of 83 hashes or nanosecond mtimes.
  Source and installed selection agree on eight providers and the SHA above.
- Changed Python/JSON/local links, native string hashes, CI YAML/embedded Python,
  installed content/notices and complete/staged diff checks pass. CI adds the
  installed replay contract; no hosted job ran. Original source HEAD/status and
  all 153 captured hashes remain unchanged.

No Linux/GCC, Windows/MSVC, Apple Silicon, retail process, physical input,
listening or screenshot comparison ran here. The entire chapter-1 walkthrough
still needs CPU/hint/mission views; chapters 2/3 and L3 durable recurring-rule/
save/restart acceptance remain open. Both plans and migration acceptance stay
active. Next: **T3a3b CPU controls and view recreation**, then **T3b2 ordinary
launch routing and owned hints**.

### Tutorial title dragging, complete locally, 2026-11-10

Tutorial supports two C++ gestures. A title click picks up the task window and
right release drops it, as recovered in Ghidra. Holding the title and moving
starts a drag that preserves the grab point and the spacing between controls.
Left release drops the window at its last valid logical position. Desktop
captures the gesture so that dropping over a chapter button or another control
leaves that control idle. Focus loss, pause and a blocking modal end the drag.
The C++ view owns the transient position and gesture state.

The Ghidra reads confirmed native task movement and fixed Close/Yes/No boxes
whose titles dismiss them. Source comparison verified the original ScummVM
checkout at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e` and all 153 captured hashes.
The selected v97 gameplay digest still matches
`1d411e4d5389d972fbf165a95f262590084eaf812e9534691309961d53e0415f`.
See [task window movement evidence](docs/evidence/task-window-movement.md).

The checks ran on Intel macOS with CMake/CTest 3.28.4 through
`uv run --no-project --with cmake==3.28.4`.

- `cmake --build --preset dev --parallel 2` passed.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy ctest --test-dir build/dev -R '^(tutorial-replay-contract|message-box-contract|login-pointer-contract|hud-header-contract|desktop-contract|mail-composer-contract|links-contract|expanded-map-contract|map-handoff-contract|software-launcher-contract|task-registry-contract|tutorial-progression-contract|configured-input-contract|session-startup-contract|login-restore-contract)$' --output-on-failure --parallel 2`
  passed all 15 checks. The replay contract covers native pickup/drop, captured
  release over the chapter menu, pause, focus loss, foreign-window input and
  en-xa text in a resized window.
- `SDL_VIDEO_DRIVER=cocoa SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy python3 tests/tutorial_replay.py build/dev/tutorial-replay-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passed with a Cocoa window and synthetic events.
- `cmake --install build/dev` refreshed `out/dev`. The installed binary matches
  the build. Its asset-free `--smoke-test` passed from a temporary directory.
  The replay driver passed with the installed ICU, base pack and examples.
- Python syntax, local documentation links, source hashes and staged diff
  checks passed.

Validation covers synthetic input and rendering on Intel macOS. The next
scheduled tutorial slice is T3a3b CPU controls and view recreation.

### T3b2 chapter-one flashing hints, complete locally, 2026-11-10

The selected Lua lesson publishes up to eight distinct semantic hint targets.
C++ binds the targets to live controls and draws the Ghidra-backed three-pixel
halo with a shared two-second pulse. The effect follows control bounds and
clears with lesson changes, Skip, Close or task retirement. The custom Finance
provider uses the same contract. CPU priority and mission Close await their
views. See [tutorial hint evidence](docs/evidence/tutorial-hints.md).

Base 0.98.0 and runtime v98 introduce `tutorial-progression-v2` and `hint(string)`.
The v98 default gameplay identity has eight providers and SHA-256
`0d9d78601ab5f7cc2699a9e8e1d592bbb07dae47ed028c3c78ff63bbd1db27a7`.
A v97 save fixture returned `gameplay-mismatch` and all 83 files retained their
hashes and modification times. Source comparison verified the original
ScummVM checkout, including all 153 captured hashes.

The checks ran on Intel macOS with CMake/CTest 3.28.4 through
`uv run --no-project --with cmake==3.28.4`.

- `cmake --build --preset dev --parallel 4` passed.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy ctest --test-dir build/dev --output-on-failure --parallel 4`
  passed all 145 tests. The tutorial checks cover Lua publication and rollback,
  the Hardware and Finance pulses, pause, moved and replaced controls, and
  overlapping hint owners.
- `SDL_VIDEO_DRIVER=cocoa SDL_RENDER_DRIVER=metal SDL_AUDIO_DRIVER=dummy python3 tests/tutorial_replay.py build/dev/tutorial-replay-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base`
  passed with synthetic SDL input and pixel checks on Metal.
- `cmake --install build/dev` refreshed `out/dev`. The installed binary and pack
  selection matched the build. The replay test passed with the installed ICU,
  base and examples, and the installed asset-free startup smoke test passed.
- Python syntax, JSON, documentation links, exact pack dependency updates and
  staged diff checks passed.

Validation covers Intel macOS and synthetic input. CPU controls and view
recreation are the next scheduled slice, followed by ordinary tutorial launch
routing. Full retail walkthrough and other platforms remain open.

### Standalone agent restore across content updates, 2026-11-10

Login, session storage and tutorial start use the current content selection
without comparing it to the saved gameplay fingerprint. The records retain
their original metadata. Checksums, versions, agent and gateway fields, state
schemas and saved references still validate. Session preparation binds live
rules to its current selection. See [the save contract](docs/CONTENT_PACKS.md#saves-and-compatibility).

The retained v97 fixture produced identical state under the v97 and updated
v98 probes. The installed probe restored it through session publication with
an absent world mask. Save and reload on a copy advanced generation 1 to 2.
All 83 original fixture files retained their hashes and modification times.
The frontend regression opens the Desktop and starts the requested tutorial
after a gameplay change, preserving saved age, balance and file bytes.

This slice reuses HEONBD01, HESESS01 and base 0.98.0/runtime v98. The installed
pack selection matches the prior v98 fingerprint. Source checkout HEAD, status
and all 153 captured hashes match the baseline.

- `cmake --build --preset dev --parallel 6` passed with CMake 3.28.4.
- `ctest --test-dir build/dev --output-on-failure --parallel 6` passed 143 of
  145 on the first run. After correcting the two test expectations, a final
  rebuild and the 11-check login, session, tutorial and window lifecycle rerun
  passed, including both earlier failures.
- `cmake --install build/dev` refreshed `out/dev`. The installed executable
  matches the build. Its asset-free `--smoke-test` and installed v97 fixture
  open/save/reload checks passed.
- Python syntax, catalog JSON, save-contract links and staged diff checks passed.

Validation used disposable saves on Intel macOS with SDL dummy video and audio
and the software renderer. Next is T3a3b CPU controls and view recreation.

### Expanded map Close hint and caption clipping, 2026-11-10

Ghidra confirms that tutorial step 21 pulses the small X to the right of Connect
and waits for the compact map to return. The standalone lesson already targets
that icon and uses the native wording. Cancel uses a separate callback and the
full caption “Cancel.” ExpandedMap now clips captions to their control bounds,
matching the native scissor and preserving the retail font's final glyph.
See [map Close evidence](docs/evidence/tutorial-hints.md#expanded-map-close).

- The retail font probe confirmed a 29 px centering width and a final glyph at
  offset 29. A synthetic positive-bearing caption reproduced the clipped glyph
  before the fix and passed after it.
- `cmake --build --preset dev --parallel 6` and the six focused CTest contracts
  for the expanded map, map handoff, route editing, Desktop and tutorial passed
  with SDL dummy video/audio and the software renderer.
- The tutorial replay test verified the Close pulse, the stable Cancel control
  and the transition to mail after clicking the X. It also passed with Cocoa and
  Metal using the installed pack and ICU data.
- `cmake --install build/dev` refreshed `out/dev`. The installed binary matches
  the build and passed the asset-free smoke test.

Checks ran on Intel macOS with synthetic UI input. The reference executable
was inspected in Ghidra. The next tutorial slice is CPU controls and view
recreation.

### T3a3b1 running-task rows and priority controls, complete locally, 2026-11-10

The CPU display now shows live task titles and animated priority bars. Tutorial
step 18 pulses the first row. Each arrow carries its task handle to Desktop,
which validates it and delegates redistribution and compensation to the
selected Lua CPU policy. Removing a task retires its row and its hint target.
See [native geometry and width conversion](docs/evidence/hud-cpu.md#running-task-rows).

- `cmake --build --preset dev --parallel 6` passed with CMake 3.28.4.
- The focused CTest run passed task-registry, task-cpu-policy,
  tutorial-progression, hud-cpu, desktop, gateway-layout, login-restore,
  session-exit, session-startup, session-autosave and default-launch. The final
  hud-cpu and tutorial-replay rerun passed. Replay checks an empty HUD, real task
  registration, the row pulse, both arrows, the 500 ms resize, compaction,
  failed launch cleanup and Close.
- The replay driver also passed with Cocoa/Metal using the installed base pack,
  ICU and examples. `cmake --install build/dev` refreshed `out/dev`. The app
  matches the build and passed asset-free `--smoke-test`. The installed
  gameplay selection matches the previous v98 fingerprint.
- The ScummVM checkout's HEAD, status and all 153 source hashes match the
  recorded baseline.

Local execution used synthetic input on Intel macOS. Next is T3a3b task view
recreation, then ordinary tutorial launch. The migration acceptance gates
remain in [the queue](docs/WORK_QUEUE.md).

### T3a3b task view recreation, complete locally, 2026-11-10

Clicking a CPU row reopens its missing Tutorial window using the live task
handle. A visible window keeps its lesson and position. Rebuilding Desktop
reattaches live views. The selected rule handles `recreate` and the default
restarts at 1.1. [Ghidra evidence](docs/evidence/tutorial-task-lifecycle.md#standalone-task-view-recreation)
records the view callbacks and the standalone menu-mode reset.

- The CMake 3.28.4 dev build and all 12 focused CTest contracts passed with
  SDL dummy video/audio and software rendering. Coverage includes replay,
  progression, task registry/CPU policy, HUD, Desktop, Gateway layout,
  login restore, session exit/startup/autosave and default launch.
- Replay covers visible row clicks, retry after missing view art, a stale row
  request, hidden ticks and reattachment around the same task. It also passed
  on Cocoa/Metal with synthetic input and installed content.
- `cmake --install build/dev` refreshed `out/dev`. The installed executable
  matched the build and passed the asset-free smoke test. The ScummVM checkout's
  HEAD, status and all 153 recorded source hashes matched the baseline.

Runtime checks used Intel macOS and synthetic assets. Ghidra supplied the
retail Linux reference. Next is T3b2, starting with Gateway Yes and followed
by the Software menu launch. Tool-specific target handling remains with the
mechanics that use it.

### T3b2 Gateway tutorial launch, complete locally, 2026-11-10

Setup Yes uses the same direct Tutorial 1.0 launch as `--run-tutorial` before
Links replaces Setup. No opens Links directly. C++ owns routing and the
selected Lua rule supplies the lesson. The en and en-xa unavailable notices
retire. See [Gateway launch evidence](docs/evidence/cpp-desktop-navigation.md#gateway-tutorial-launch).

- The CMake 3.28.4 dev build and nine focused CTest contracts passed using
  dummy video/audio and software rendering on Intel macOS. They cover
  Desktop, tutorial replay/progression, task registry, default launch, Gateway
  layout, login restore and session startup/exit.
- Desktop exercises Yes, No, Close and launch failure on missing art. A
  failed launch keeps Setup and removes the task through the active registry.
  The Desktop run also passed on Cocoa/Metal with installed data and packs.
- Five content checks passed: base catalog contract/probe, gameplay pack
  contract/probe and catalog selection. The installed selection still has
  the v98 gameplay fingerprint.
- `cmake --install build/dev` refreshed `out/dev`. The executable matched the
  build and passed the asset-free smoke test. The ScummVM source checkout
  matched its baseline HEAD, status and 153 hashes.

Runtime checks used synthetic assets. Native behavior comes from Ghidra
reads of the retail Linux executable. Next is launching the installed
Tutorial from the Software menu, followed by mission details.

### T3b2 installed Software launch, complete locally, 2026-11-10

Software Other launches the installed Tutorial through the existing session
admission path. The selected version submenu copy works too. Desktop attaches
the task's window and CPU row before requesting the native full-gain run cue.
C++ owns this route and its lifetime. The selected Lua tutorial/CPU providers
own the resulting lesson and allocation. [Native evidence and mapping](docs/evidence/cpp-software-launcher.md#installed-tutorial-launch)
record the exact version match and unsupported-tool boundary.

- The CMake 3.28.4 dev build passed. All 12 focused CTest contracts passed with
  SDL dummy video/audio and software rendering on Intel macOS. Coverage includes
  the launcher, Desktop, tutorial replay/progression, registry/CPU policy, HUD,
  default launch, session exit/startup/autosave and login restore.
- Launcher checks exercise the program row and version submenu, removed and
  unmatched rounded versions, missing view art, cleanup and cue publication.
  The replay launches a selected custom Lua tutorial through Software Other.
  The Frontend test consumes the run cue through shared EffectPlayback using
  a synthetic WAV. Profile files remain unchanged by these launches.
- Launcher and replay drivers also passed with Cocoa/Metal and installed
  content, including the installed tutorial/CPU example packs.
- The final app/launcher/replay/Desktop targets rebuilt and installation
  refreshed `out/dev`. The installed app matched the build and passed the
  asset-free smoke test. Gameplay selection remains the previous v98 digest.
  Source HEAD, Git status and all 153 recorded ScummVM hashes matched the
  baseline. Relative document targets and the staged diff were checked.

Checks used synthetic assets and input. Retail execution and listening remain
separate acceptance gates. T3b2's launch routes are complete. Its Mission Close
hint still depends on T4, which is next, followed by the T5 chapter-one
walkthrough. Both plans and the migration acceptance queue remain active.

### T4 mission details and reply, complete locally, 2026-11-10

The mission notification opens MissionPane with the real contract's employer,
payment, description, full details and attached host names. CaptionReveal,
ScrollText and producer-scoped SessionText retain their existing mechanisms.
Close returns to local-none. Reply checks the indexed mission ID and prepares
the native claim draft through the existing composer. Abandon confirms on
the second release and then reports its unsupported gameplay effects.
[Native evidence](docs/evidence/mission-details.md) records the mapping.

Desktop now reports the Mission pane to the selected Lua tutorial and supplies
its Close control. The replay follows the complete default chapter-one route
to the chapter menu. The Close halo remains behind the opaque mission panel.
Fresh Ghidra rendering reads support that ordering; this is a control-flow
inference rather than an observed retail frame.

- The CMake 3.28.4 dev build and all 17 focused CTest contracts passed with SDL
  dummy video/audio and software rendering on Intel macOS. They cover mission,
  mail reader/composer/pickers, tutorial replay/progression, Desktop,
  notifications/cues, map/layout, session exit/startup/autosave, login restore
  and default launch.
- The final mission rerun also passed its new en-xa case. The contract checks
  reference geometry, captions/body/links, reply prefill, pane replacement,
  shifted/deleted mission identity, pause/resume, translation/scrolling and
  failed text/tooltip/reply preparation with unchanged profile files.
- Mission and tutorial replay drivers passed with Cocoa/Metal using installed
  base content and the installed custom tutorial/CPU examples.
- Installation refreshed `out/dev`. The app matched the build and passed
  asset-free smoke. Installed gameplay selection still matches v98. Source
  HEAD/status, 153 baseline hashes and three mission source hashes matched.
  Relative document links and the complete staged diff were checked.

Checks used synthetic assets/input. Retail execution, listening and other
platforms remain outside this result. T5 must finish missing/removed
mail/mission UI branches and installed walkthrough acceptance before the hack.
Both plans and the original migration acceptance queue remain active.

### T5a chapter-one automated acceptance, complete locally, 2026-11-10

The replay now completes the default desktop tour from restored entry and
Gateway Yes. Six additional scenarios cover absent/different first mail,
welcome-mail deletion through MailReader, and absent/different/removed first
missions. Each uses real Desktop controls and the selected Lua rule. Encoded
world comparisons account for the explicit fixture edits and actual deletion;
saved bytes and modification times stay unchanged. Mission removal is injected
before the gate, not claimed as implemented abandonment.

The optional `--retail VARIANT DIRECTORY` mode loads external resources and
the real initializer mask/CPU speed, with temporary profiles. It runs both
default routes and the selected custom Tutorial through Software Other.
[Evidence](docs/evidence/tutorial-chapter-one.md) records native branches,
rendering, ownership and acceptance limits. No production/API/schema change.

Gateway replay exposed an incorrect top-edge halo assertion. Fresh Ghidra
Links Create/LinkDraw/clear_draw and ECL list/highlight reads show reserved
rows clearing most of the map Close halo. The replay checks the covered top
and exposed side at a row gap; the restored route still checks the full top
pulse. Cancel stays unhighlighted. Native rendering remains a control-flow
inference; no overlay change was made to force the original assertion to pass.

- CMake 3.28.4 rebuilt `tutorial-replay-contract` with the dev preset. The final
  `ctest --test-dir build/dev -R '^tutorial-replay-contract$' --output-on-failure`
  passed with authored assets and SDL dummy video/audio/software rendering.
- Six focused CTest contracts passed: Desktop, Links, expanded map, task CPU
  policy, registry and tutorial progression.
- The final replay passed with installed ICU/base/examples and both macOS
  six-archive and Windows/Linux ten-archive retail layouts, using Cocoa/Metal
  and dummy audio on Intel macOS. Each layout ran the restored/Gateway default
  tours and distinct custom Finance objective. These are not Windows/Linux
  host tests, audible checks or a physical walkthrough.
- `cmake --install build/dev` refreshed `out/dev`; the installed executable
  matches the build and passed asset-free smoke and both resource-layout
  startup/close checks with empty temporary profiles/preferences. Installed
  gameplay selection retains v98's digest.
- The original ScummVM HEAD/status and all 153 recorded hashes match. Sizes and
  hashes of all 16 retail archives remain unchanged. Relative doc targets and
  the complete staged diff were checked.

Computer Use is disabled. The plan now separates completed T5a automation
from **T5b physical default/custom walkthrough and listening**, which remains
open. Independent next work is **T6a Internal Services authentication/menu**.
Later chapters, L3 recurring gameplay, L4 and M14 acceptance remain queued.
Neither plan is closed or removed.

### T6a1 Internal Services entry recovery, complete, 2026-11-10

[Native entry evidence](docs/evidence/internal-services-entry.md) records fresh
read-only UserID, record query, generated host/menu, Script33 and remote-location
reads. The real registered agent receives security 5. Known-code clicks only
prefill the form. Proceed queries the current computer's records, handles
failure without navigation and publishes security before the next page. New
locations reset to Guest/10. Menu thresholds disable Admin for an ordinary
agent. Semicolon sanitization, quote-count prefill, byte bounds and duplicate
record matching are explicit, not inferred from the source's opaque code text.

The record separates C++ form/navigation from selected Lua authentication and
permission decisions. No runtime/API/schema changes or dummy tests. Relative
document links and staged diff checks passed. The original ScummVM checkout
remains unchanged. No native execution or standalone authentication is claimed.

T6a remains in progress. Next is a session-owned authentication rule and checked
grant lifetime, followed by the real UserID/menu route. Focus/keyboard/masking,
connection teardown, restore and login side effects need their bounded recovery
before the runtime implementation. T5b and the migration queue stay open.

T6a1's Script33 cross-check also exposed a relevant T5a defect. Fresh
Message::SetFrom (0x081630f0) writes offset 0x90, which RunTutorial1 compares;
SetSubject (0x08162f70) writes offset 4. Native therefore checks sender, while
the current binding/provider and changed-subject replay case use subject.
The ordinary tour passes because both initial references are expected. The
[correction record](docs/evidence/tutorial-chapter-one.md#sender-mapping-correction)
supersedes the earlier native-subject claim. T5a is reopened. Next correct and
version that public binding, distinguish changed-sender from changed-subject
regressions and rerun installed default/custom acceptance before continuing
T6a authentication. T5b and both full plans remain open.

### T5a welcome sender correction, complete locally, 2026-11-10

Fresh exact-path Ghidra reads confirm that RunTutorial1 reads Message offset
0x90, written by SetFrom; SetSubject writes offset 4. C++ now passes the first
actual from.key and Lua compares session.mail.welcome.from. The ledger,
provenance and [acceptance evidence](docs/evidence/tutorial-chapter-one.md#sender-mapping-correction)
correct the earlier field mapping. No C++ welcome classification is added.

Base 0.99.0/runtime v99 and tutorial-progression-v3 version the new argument
meaning. Primitive types/arity, semantic hints and saved fields remain fixed.
v1/v2 feature requirements reject. Replacement examples and exact fixture
dependencies use the new base; the custom Tutorial example is 1.1.0. All eight
providers remain game rules/data. No UI Lua host or durable provider state.

- The new changed-sender regression failed before the fix. The focused
  tutorial-progression check then passed changed sender/subject, translated
  sender identity, custom raw-reference publication and retired-feature cases.
  Desktop replay now covers seven mail/mission scenarios through real controls.
- CMake 3.28.4 dev build passed. The full
  `ctest --test-dir build/dev --parallel 4 --output-on-failure` run passed
  145 of 146 checks and exposed an overlong authored en-xa bank-status title.
  Its title exceeded the message-box area, causing generic feedback and stopped
  navigation. The compact pseudo title now fits. The existing bank
  check verifies bank-specific feedback in both locales and reports captured
  errors. Its final rerun and five catalog/gameplay checks all passed. There is
  no remaining failure from that run; the full suite was not repeated afterward.
- Installed ICU/base/examples passed both complete default routes and the
  selected custom Finance tutorial with macOS and Windows/Linux retail data
  on Intel macOS/Cocoa/Metal with dummy audio. No hosted/platform result is
  inferred from the resource variant.
- Retained v98 tools/base created a real generation-1 save. The v99 installed
  storage probe reopened it with identical output and unchanged bytes/mtimes.
  Installation refreshed out/dev; installed app/content match build/source.
  Asset-free smoke and both retail-layout startup/close checks passed with
  empty temporary profiles/preferences. The catalog-only correction preserves
  the new v99 gameplay digest recorded in docs/migration-result.md.
- Source HEAD/status and all 153 captured hashes match the baseline. All 16
  retail archives retain their sizes/hashes. Relative doc targets, mechanical
  dependency updates and the complete staged diff were checked.

T5a automated acceptance is complete locally. T5b physical default/custom
walkthrough/listening remains open because Computer Use is disabled. Next is
T6a's session-owned authentication/permission rule and checked grant lifetime,
then the C++ UserID/main-menu route. T6a1 native entry evidence is already
recorded. Chapters 2/3, L3/L4 and M14 acceptance remain open. Keep both plans.

### T6a2 session authentication and grant lifetime, complete locally, 2026-11-10

Selected world.authentication now owns credential matching, granted security and
eight operation permissions. The default reproduces the initialized Internal
Services agent: actual saved credentials, native 127/63-byte input limits,
semicolon sanitization, case-sensitive matching and security 5. Known-code text
does not authorize an account. The custom example grants level 8 and denies
hardware purchasing through the same public API. This is a supported account
subset, not a general record bank or successful remote operation.

GameSession owns the prepared provider and publishes a grant only after checking
its session, account, route and access epoch. Desktop connection writers now use
prepared connection publications. Reconnect, including the same route, revokes
live and pending grants. Denial and failed/stale publication preserve prior
access. Provider failure/cancellation retires authentication without partial
rights or default fallback. Diagnostics identify the provider without echoing
entered credentials. Save preserves live access; successful restore/logoff/reset
retires it. No grant, VM or new field is serialized.

[Entry evidence](docs/evidence/internal-services-entry.md#session-owned-authentication),
[the pack API](docs/CONTENT_PACKS.md#remote-authentication-and-permissions) and
[provenance](packs/org.hackerelite.base/provenance/world-authentication.json)
record native anchors, the account adapter and unsupported operations. Base
0.100.0/runtime v100 add the binding; nine selected game providers remain.
Saved gameplay metadata stays diagnostic. A real v99 save reopens with identical
world output, profile bytes and modification times.

Checks on Intel macOS/AppleClang:

- CMake 3.28.4 dev build passes. The full
  `ctest --test-dir build/dev --parallel 4 --output-on-failure` run passes all
  147 checks. The final focused authentication rerun also passes after adding
  provider identity to credential-safe failure diagnostics.
- The authentication contract passes with installed base/example packs. It
  covers default/custom rules, forged known codes, malformed/budget/partial
  outcomes, stale/foreign/consumed grants and connections, same-host reconnect,
  account/host changes, cancellation and save/restore/logoff failure atomicity.
- Installed-content tutorial replay passes on Cocoa/Metal with macOS and GOG
  Windows/Linux resource layouts. These are macOS executions of both datasets.
  The HUD CPU and tutorial replay contracts also pass separately.
- `cmake --install build/dev` refreshes `out/dev`; its executable matches the
  build. Asset-free smoke and both retail-layout startup/clean-exit checks pass
  on Cocoa/Metal with dummy audio and disposable profile/preferences directories.
- Source HEAD/status and all 153 captured hashes remain unchanged. All 16 retail
  archives retain their sizes/hashes. New Markdown targets, JSON, 56 mechanical
  version-only updates and the complete staged diff were checked.

CI now includes the installed authentication example/contract; no hosted jobs or
other operating systems were run for this slice. The native app inventory is
available again, but attaching to the installed game window timed out at 30 and
60 seconds. The disposable app was stopped without touching personal profiles.
The user's missing task-row report and physical/listening acceptance remain
open; synthetic replay does not resolve them.

Next: **T6a3 C++ UserID form and main-menu route**, including known-code prefill,
focus/masking, captions, sound and checked grant/page publication. Internal
Services remains unavailable through Desktop until that route lands. Logs,
record-bank/admin/trace models and later menu operations remain unsupported.
T5b, chapters 2/3, L3/L4 and M14 acceptance stay open. Neither plan is closed.

### T6a3 Internal Services UserID and main menu, complete locally, 2026-11-10

Map and saved-link connections now reach the real Internal Services UserID
screen. The C++ InternalServicesPage owns editable/masked fields, Return/Proceed,
saved-code prefill, failure reveal and menu movement. Selected Lua still decides
authentication and operation permissions. Desktop prepares the entire menu and
success cue before publishing the grant; failed preparation retains the form
without access. Allowed menu choices report unavailable destinations; denied
choices have no input callbacks. No remote purchase or mission operation is
invented.

[Native evidence](docs/evidence/internal-services-entry.md#userid-and-main-menu-route)
records the field callbacks, keyboard order, caption timing, menu layout and
image-alpha behavior. Known-code parsing uses stored protocol values rather than
translated captions. Editing, masking, field bounds and reveal preserve whole
graphemes. Reference English retains retail form art; translated panel labels
come from catalogs. The 34 new catalog IDs add no Lua API, provider or saved
field. Base 0.100.0/runtime v100 and the nine-provider gameplay selection remain
unchanged.

Checks on Intel macOS/AppleClang:

- The dev build passes. The final full
  `ctest --test-dir build/dev --parallel 4 --output-on-failure` run passes all
  148 checks. The authentication/Internal Services focused rerun also passes.
- The Internal Services driver covers 11 synthetic scenarios: default/custom
  permissions, pseudo-locale and translated prefill, wrong credentials, Return,
  current-prefix submission, field limits, paused reveal, malformed/admin/missing
  codes, menu/provider/form failures, map entry and disconnect teardown. Profile
  bytes/times and unrelated world state remain unchanged; credentials stay out
  of diagnostics.
- Address/undefined-behavior sanitizer checks pass for the same driver with leak
  detection disabled. They exposed a Desktop teardown use-after-free: the new
  page now releases its registrations before the shared ButtonManager dies.
- Installed-content checks pass with both macOS and GOG Windows/Linux resource
  layouts on macOS/Cocoa/Metal. CI includes the installed contract but no hosted
  job or other operating system was run.
- `cmake --install build/dev` refreshes `out/dev`; its application matches the
  build. Asset-free and both retail-layout startup/clean-exit checks pass on
  Cocoa/Metal with dummy audio and disposable profile/preferences directories.
  A real v99 save restores with identical inspection output, bytes and times.
- The source checkout's HEAD/status and all 153 recorded hashes remain
  unchanged. All 16 retail archives retain their sizes/hashes. Catalog counts,
  new links, provenance and the complete staged diff were checked.

The user's missing task row remains a separate T5b acceptance issue. Fresh
Ghidra reads confirm that the list belongs beneath CPU usage, starting at
335,23, with one titled allocation bar and priority arrows per task. The HUD CPU
and tutorial replay checks pass again, including the Tutorial row and its lesson
hint. These synthetic checks do not explain its absence in the supplied window.
Physical input, listening and native raster parity remain unverified.

Next: **T6b test-machine entry**. Tool targeting, access logs, general/admin
records, tracing and the Internal Services destination pages remain separate
work. T5b, chapters 2/3, L3/L4 and M14 stay open; neither plan is closed.

### T6b test-machine entry, complete locally, 2026-11-11

Real saved-link and bounced-map connections now reach the test machine's native
welcome → UserID → main-menu route. RemoteComputerPage shares the former
InternalServicesPage's C++ input, prefill, rendering and permission controls.
The welcome reveals over two seconds; Start or Return can advance earlier.
Its three menu choices arrive at 333/666/999 ms. Failed welcome preparation
retains the previous page/connection. Failed form preparation retains the
connected welcome and allows retry; it no longer latches all Desktop navigation.
Failed authentication/menu preparation publishes no grant or accepted cue.

Selected world.authentication owns the fixed native test-machine account and
three operation thresholds. It remains the single credential authority; C++ does
not match credentials or interpret known-code text as account data. The custom
example uses a different account/security and denies logs through that same API.
This initialized-record subset must be replaced before mutable remote accounts
are supported. [Evidence](docs/evidence/test-machine-entry.md) records native
identity, page/callback mappings, timing and the supported adapters.

Base 0.101.0/runtime v101 add files.list, logs.read and console.open without new
exports, hosts, saved fields or a provider. Nine selected game providers remain.
Twelve new plain catalogs carry host-specific text and feedback. The English
welcome matches the freshly decompiled 790-byte literal exactly. The remaining
common form text retains its existing IDs. Fifty-nine manifest/fixture/runtime
updates were checked as mechanical version-only changes.

Checks on Intel macOS/AppleClang:

- The dev build passes. Final Desktop/authentication/Internal Services/test-machine
  checks pass 4/4, including the exact menu-arrival boundaries. The test driver
  covers 12 test-machine scenarios, including
  default/custom policy, accent-only pseudo text, translated prefill, failures,
  retry, native account rejection, bounced routes and disconnect teardown.
- The three focused Address/undefined-behavior sanitizer checks pass with leak
  detection disabled. The final test-machine rerun also passes after adding
  arrival-boundary assertions. Internal Services remains a regression route for
  the shared controller.
- Installed-content checks pass with macOS and GOG Windows/Linux retail layouts
  on Cocoa/Metal. These are two datasets executed on macOS, not other-OS checks.
- Install refreshes out/dev and its application matches the build. Asset-free
  and both retail-layout Cocoa/Metal startup/clean-exit checks pass with dummy
  audio and disposable profile/preferences directories.
- A save written by the v100 build restores under v101 with identical output and
  unchanged profile bytes/timestamps. Source HEAD/status and all 153 recorded
  hashes remain unchanged; all 16 retail archives retain their sizes/hashes.

The full `ctest --test-dir build/dev --parallel 4 --output-on-failure` run passed
148 of 149 checks. Its older Desktop test treated
the first link (now supported Test Machine) as unavailable. That guard now uses
the still-unsupported InterNIC host; dedicated host checks cover the real test
route. The final 4/4 focused run verifies that correction and the added menu
boundaries. Together these runs cover all 149 checks; no relevant failure
remains. Changed JSON, local Markdown targets, 59 mechanical version updates
and the complete staged diff were checked.

Native admin login's log write and BeginTrace call are recorded but remain
unimplemented with the trace/log models. File-server/log/console destinations,
password-breaking tools and chapters 2/3 remain pending. CI includes the new
installed-content check; no hosted job, Linux/Windows execution, physical input,
listening or native raster comparison was performed. T5b's missing CPU-row report
and L3/L4/M14 acceptance stay open. Neither plan closes here.

Next: **T7a file identities**, then software purchases and the hacking mechanics.

### T7a1 file-bank recovery and migration contract, complete, 2026-11-11

[Fresh native recovery](docs/evidence/file-banks.md) specifies Data's title and
six numeric metadata fields, value copies and serialization. DataBank owns
separate sparse file indices and memory-slot mappings; deletion preserves holes,
and randomized insertion/relayout can reassign indices. Native indices and
memory positions cannot provide stable engine instance identity. Ordinary
first-fit insertion and randomized capacity-growing insertion are distinct.
Placement returns the first occupied/out-of-bank failure encountered. Formatted
is persistent history, not a dirty flag or a derived empty-bank condition.

The evidence maps starting software and all three test-machine files, including
encryption, compression, type and category. It confirms native file-array order
for launcher/composer selection versus memory-slot order for Memory. A selected
attachment owns copied Data and survives a missing subsequent title match.
Message::Save/Load omit attached Data; persisting copied standalone draft data
requires an explicit extension rather than a native-save claim.

ARCHITECTURE.md and CONTENT_PACKS.md now define one bank authority, separate
stable IDs, selected Lua file definitions and C++ storage/UI ownership. T7a2
must version/convert the current software-only save and dependent consumers;
T7a3 must add real remote banks and their selected initialization/old-save upgrade.
An empty initialized bank must not be confused with absent legacy data or
silently refilled. The aggregate T7a gate remains incomplete.

Checks: exact Ghidra program identity/revision and qualified native reads;
fresh executable hash; read-only v100-save inspection under installed v101;
original source HEAD/status and all 153 recorded hashes; local Markdown targets,
section anchors and complete staged diff. The inspection confirms starts
14,15,17 and integer attachment metadata without changing bytes or timestamps.
No native execution, build or test suite is claimed for this documentation-only
slice. The application, out/dev, base 0.101.0/runtime v101, nine providers and
version-1 record remain unchanged.

Next: **T7a2 gateway bank/save/consumer migration**. Tools, file operations,
chapters 2/3, T5b physical/listening and missing-row acceptance, L3/L4 and M14
remain open. Neither plan is closed.

### T7a2 gateway file bank and saved consumers, complete locally, 2026-11-11

FileBank replaces the active software list with owned FileData, sparse entries,
a separate memory map, durable bank-local IDs and Formatted history. Placement
checks preserve native first-error order and first-fit behavior without growth;
failed insertion leaves entries/map/counter intact. Deletion preserves holes and
cannot alias a stale ID. Zero-size behavior and checked storage bounds are explicit.
[Evidence](docs/evidence/file-banks.md#t7a2-standalone-mapping) maps native contracts,
engine limits and the remaining randomized-placement gap.

Selected session.initialize now requires session-initialize-v2 and declares full
metadata/categories through gateway_file. The old feature/host and writable
software list are retired. Memory uses slots and native type colors; launcher
and composer use file-entry order. Attachments copy all metadata, survive source
deletion and retain their prior value on a missing title. This persisted draft
copy extends native Message serialization. No new UX Lua rule is introduced.

HESESS01 writes body version 2. Version 1 converts in memory without writes,
rule execution, RNG draws or delivery. It preserves valid titles, binary32
versions and occupied slots; explicit missing-field/index/history defaults are
in the [pack contract](docs/CONTENT_PACKS.md#gateway-file-bank-contract).
Base 0.102.0/runtime v102 retain nine providers; gameplay SHA-256 is
`a86d3b1b5758418d0cfcd50404d84d16347106c015b630720def6250ff8a18e9`.

Checks on Intel macOS/AppleClang 21 with CMake/CTest 3.28.4:

- `uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 2`
  passes all targets. No dependency or toolchain pin changes.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --test-dir build/dev --output-on-failure --parallel 4`
  passes all 150 checks. The initial focused run exposed two obsolete fixtures:
  unsafe temporary bank shrink and version 2 treated as unsupported. Both are
  corrected. After the final palette simplification and added source-deletion
  assertion, `ctest --test-dir build/dev -R '^(memory-contract|mail-files-contract|session-creation-contract)$' --output-on-failure --parallel 2`
  passes all three with the same dummy/software environment.
- `cmake --build --preset asan --target file-bank-contract session-record-contract --parallel 2`
  and `ctest --test-dir build/asan -R '^(file-bank-contract|session-record-contract)$' --output-on-failure`
  pass with ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 and
  UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1. These cover storage/record
  contracts, not sanitizer validation of the entire UI.
- `cmake --install build/dev` refreshes out/dev. The application/base/examples
  match build/source. The installed Cocoa/Metal asset-free lifecycle passes.
  tests/tutorial_replay.py passes default/custom chapter-one tours with installed
  ICU/base/examples and both macOS and GOG Windows/Linux retail layouts on
  Cocoa/Metal, with dummy audio. These are two datasets run on macOS.
- A save written by the frozen v100 probe loads with unchanged bytes/timestamps
  and all unrelated inspected values preserved. A disposable copy saves as
  version 2 and reloads with identical bank state and the next generation.
  Synthetic cases cover valid/invalid old attachment slots, unknown legacy
  metadata, file ordering, corrupt maps/IDs, custom initialization and failures.
- Changed JSON/Python/local links, exact fixture dependency edits and full/staged
  diff checks pass. Original source HEAD/status and all 153 captured hashes,
  plus all 16 retail archive sizes/hashes, remain unchanged.

No current Linux/GCC, Windows/MSVC, Apple Silicon, hosted CI, native process,
physical input or listening comparison ran here. The reported missing CPU row
remains open with T5b. Remote banks, purchases, file tools and chapters 2/3 remain
pending. L3/L4 and M14 acceptance also remain open; neither plan is closed.

Next: **T7a3 remote-bank initialization/upgrade**, preserving initialized empty
banks and deleted files without rerunning world initialization or delivery.

### T7a3 remote banks and one-time file initialization, complete locally, 2026-11-11

SessionHost owns an optional bank, with localhost retaining its separate gateway
authority. Selected session.initialize now exposes initialize_files() -> nil in
a fresh VM with has_host, remote_bank and remote_file. Lua declares the native
20-unit test-machine bank and its three full records. C++ prepares/validates a
copy, protects existing banks and marks initialization only after success. An
older custom world without that host stays valid and does not gain a computer.
[Fresh native evidence](docs/evidence/file-banks.md#t7a3-remote-bank-mapping)
confirms both generator values and Computer::Save/Load's owned DataBank.

Record version 3 saves host banks and remote_files_initialized. Versions 1/2
decode without rules; session preparation upgrades pending data through only
the selected file phase. It does not rerun world/date/delivery initialization,
consume RNG, advance generation or force a save. Existing capacities, sparse
entries/IDs and empty/deleted banks survive. Custom empty or absent choices stay
initialized across restore/content changes. Failures/cancellation leave inputs,
live owners and stored records intact. Normal save persists the prepared state.
The [pack guide](docs/CONTENT_PACKS.md#remote-banks-and-one-time-file-initialization)
defines the API and its intentional difference from native initialization.

Base 0.103.0/runtime v103 require session-initialize-v3 and three nil-returning
exports. Old v2 feature declarations are retired; exact examples/fixtures move
with the dependency. Nine providers remain; gameplay SHA-256 is
`e26bad4f870a6e53e68ff46badc3e9f7ba2f6d14284b1a21177201ae199ccba8`.

Checks on Intel macOS/AppleClang 21 with CMake/CTest 3.28.4:

- `uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 2`
  passes all targets. `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --test-dir build/dev --output-on-failure --parallel 4`
  passes all 151 checks. The initial focused run exposed a fixture that omitted
  the required explicit return nil; the corrected contract passes. A final
  session-files-contract run also covers live preparation, failed-provider
  isolation, normal save/restart and persisted deletion without refill.
- `cmake --build --preset asan --target session-files-contract session-record-contract session-opening-contract hacker-elite-pack-probe --parallel 2`
  and `ctest --test-dir build/asan -R '^(session-files-contract|session-record-contract|session-opening-contract)$' --output-on-failure`
  pass all three with ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 and
  UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1. The first opening harness used
  a stale pack-probe executable; rebuilding that fixture tool resolved its v3
  feature rejection. No sanitizer validation of the entire UI is claimed.
- A frozen v102 probe/content/save fixture verifies actual version-2 compatibility.
  Raw --load remains uninitialized and rule-free. --open upgrades only remote
  files, preserving all unrelated inspected values and original bytes/timestamps.
  Synthetic checks cover v1 decoding, missing hosts, existing/deleted/empty banks,
  custom definitions, ownership/placement failures and cancellation.
- `cmake --install build/dev` refreshes out/dev. Installed default/custom
  chapter-one tours pass with both macOS and GOG Windows/Linux resource layouts
  on Cocoa/Metal with dummy audio. The final installed application/content and
  gameplay identity match the build/source. These are macOS executions, not
  Linux or Windows acceptance.
- Changed JSON/Python/local links, mechanical dependency edits and complete/staged
  diffs pass. Original source HEAD/status and all 153 captured hashes remain
  unchanged, as do all 16 captured retail archive sizes/hashes.

T7a's supported file-bank state is complete locally. Remote file-server UI,
purchases, live file tasks, tracing and chapters 2/3 remain pending. No hosted CI,
current Linux/GCC or Windows/MSVC execution, Apple Silicon, native runtime,
physical input or listening comparison ran. T5b's missing CPU-row report and
L3/L4/M14 acceptance remain open. Neither plan is closed.

Next: **T7b software purchase**, recovering catalogue/pricing and the atomic
funds/capacity/inventory outcome before implementing its Lua rule and C++ view.

### T7b1 software-market recovery, complete, 2026-11-11

[Native evidence](docs/evidence/software-market.md) now records the complete
27-product/73-version catalogue, grouping/version indices, selected row/version
behavior, sales geometry/timing and purchase failure order. The
[factual table](docs/evidence/software-catalogue.json) stores every cost, size,
version/category and description hash with its source address. All 1,752 bytes
of the table match between Ghidra and the pinned Linux ELF. The tutorial pair
costs 2,100 credits and occupies 3 Gq.

The purchase handler installs a program or grants a HUD bit before debiting.
Repeated purchases remain allowed. Bypassers/LAN tools have HUD prerequisites;
HUD sales consume no memory but retain a placement-dependent error branch.
BankAccount::ChangeBalance also appends a saved log containing date, source,
owner, type/suspicious values and description, without an amount field. Native
eligibility totals all accounts while charging the current account, potentially
creating an overdraft fine. The current single-account model has no purchase
log. These effects cannot be replaced by an unlogged balance decrement.

Architecture, pack guidance and the execution queue now split T7b into this
recovery, T7b2's selected Lua catalogue/purchase plus atomic C++ persisted
transaction, and T7b3's C++ market/real route. Multi-account/current-account
charging, overdraft fines and mutable/original log tools remain explicitly queued.
The tutorial's ordinary single-account path must still include its actual log.
No new provider, host, feature, schema, runtime identity or working shop is
claimed by this checkpoint; base 0.103.0/runtime v103 remain unchanged.

Checks:

- Fresh Ghidra project/program/metadata/options and bounded function reads verify
  the analyzed Linux SHA-256 and saved revision. Exact program calls succeed;
  manager doctor retains the known basename/exact-path mismatch. No annotations
  or native executable run occurred.
- A Python 3 ELF32 PT_LOAD comparison checks all 73 row addresses, fields,
  canonical titles, version order, description pointers/hashes and table SHA-256
  against the original binary. The full MCP table read matches those ELF bytes.
  `python3 -m json.tool docs/evidence/software-catalogue.json` passes.
- `uv run --no-project --with cmake==3.28.4 ctest --test-dir build/dev -R '^(hud-cpu-contract|tutorial-replay-contract)$' --output-on-failure`
  passes both checks in 20.04 seconds on Intel macOS with their configured
  dummy video/audio and software renderer. This rechecks the user's reported
  CPU-row contract; it does not verify that row in the pictured physical window.
- Added local links/anchors resolve. Complete/new-file and staged diff checks
  pass. Original ScummVM HEAD/status and 153 captured hashes remain unchanged;
  all 16 captured retail archive sizes/hashes also remain unchanged.

This documentation/data slice requires no new build, install or dummy test.
No physical walkthrough, listening, native runtime, current Linux/Windows or
hosted-CI validation ran. T5b's missing CPU row and the remaining tutorial,
L3/L4/M14 acceptance stay open. Neither plan is closed.

Next: **T7b2 selected purchase rule and backend**, including atomic inventory/
HUD, debit and purchase-log persistence, checked authorization and save conversion.

### T7b2 selected software purchases, complete locally, 2026-11-11

Session-owned SoftwareMarket activates the selected software.market provider and
freezes its catalogue during preparation. Lua owns all 27 products/73 versions,
prices, categories, HUD prerequisites and semantic outcomes. English descriptions
match the recovered hashes. Product names, descriptions and charge text have
101 new catalog IDs, with corresponding pseudo entries. The
[API](docs/CONTENT_PACKS.md#software-market-contract) defines declaration phases,
bounds, failure retirement, provider text authority and stateless restore limits.

GameSession prepares a move-only purchase without changing live state. C++ stages
ordinary FileData/first-fit placement or canonical HUD ownership, debit and an
immutable purchase log together. Commit rechecks session/content/access identity,
current permission, date and account/gateway snapshots, validates against the live
world, then swaps only the affected fields. Failed, cancelled, foreign, stale or
consumed candidates cannot charge/install/log. Save generation and unrelated
state remain live. The eventual view must preflight before commit.

Default rule checks cover memory/funds/prerequisite order and the HUD memory-error
quirk. Repeated program purchases get different IDs; repeated HUD purchases charge
again without duplicate ownership or file consumption. The tutorial pair leaves
900 credits and installs complete native metadata. The example software-market
pack changes those prices to 700/200 and owns its charge text; its debit/log state
survives restart through the same public API.

HESESS01 body version 4 adds bounded account.logs with date, source, owner,
type/suspicious values and producer-stamped description. Native data2/data3 remain
null; unedited originals equal visible values. Versions 1/2/3 decode with an empty
log, no rules/RNG/write or invented history. Normal save writes version 4. Current
single-account debits reject unsupported negative-balance/fine effects. Multiple/
current-account spending and mutable/original log tools remain queued.

Base 0.104.0/runtime org.hackerelite.lua-5.5.1.v104 add software-market-v1 and a
tenth game provider. All existing exact example/fixture dependencies advance
mechanically. Resolved gameplay SHA-256 is
`91ffebbe09f4862e042aef48dc1ac934b0652cfe88809598778e404ada1a5034`.
CI now includes the installed market/example contract; those hosted jobs did not
run here. [Evidence](docs/evidence/software-market.md#t7b2-implementation),
provenance, ownership/acceptance records and both plans reflect this checkpoint.

Checks on Intel macOS/AppleClang 21 with CMake/CTest 3.28.4:

- `uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 2`
  passes all targets. Initial compilation exposed two JSON/string comparisons
  needing explicit extraction and two new-member initializer warnings; both are
  corrected. The final incremental build has no warnings/errors.
- `ctest --test-dir build/dev -R '^(software-market-contract|session-record-contract|session-opening-contract|session-storage-contract|file-bank-contract)$' --output-on-failure --parallel 2`
  passes all five. The first market fixture run exposed an empty example catalog
  and a loader-level signature rejection outside its expected-failure check;
  the corrected example/harness pass. Failure, authorization, cancellation,
  stale snapshots, duplicate/HUD purchases, bounds, localization and real
  GameSession save/restart use disposable synthetic profiles, not retail saves.
- `SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy caffeinate -is uv run --no-project --with cmake==3.28.4 ctest --test-dir build/dev --output-on-failure --parallel 4`
  passes all 152 checks in 487.00 seconds.
- `cmake --build --preset asan --target software-market-contract session-record-contract hacker-elite-pack-probe hacker-elite-session-probe --parallel 2`
  and `ctest --test-dir build/asan -R '^(software-market-contract|session-record-contract)$' --output-on-failure`
  pass with ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 and
  UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1, two checks in 31.31 seconds.
  This is not sanitizer coverage of the full UI.
- A frozen v103 probe/base/profile/save fixture confirms raw load and game
  preparation match v103 behavior plus an empty log, with source bytes/mtimes
  unchanged. Synthetic codec checks also cover versions 1/2/3. The first manual
  comparison incorrectly compared opening with raw load in a pending-file world;
  comparing each operation with its frozen counterpart verifies the retained
  one-time remote-file policy independently of log conversion.
- `cmake --install build/dev` refreshes out/dev. Installed base/example purchase
  contracts and the installed asset-free application lifecycle pass. The
  application bytes, pack/example files and resolved selection match the source/
  build. No visible market, retail gameplay or audible comparison is claimed.
- Changed JSON/Python parse, added local links resolve, 58 fixture/example diffs
  are exact dependency updates, and prior catalog messages remain unchanged.
  Complete/new-file and staged diff checks pass. Original ScummVM HEAD/status
  and 153 captured hashes, plus all 16 captured retail archives, stay unchanged.

T7b remains incomplete until the real C++ sales route and controls work. Purchased
tools remain unrunnable until T8/T9. No current Linux/GCC, Windows/MSVC, Apple
Silicon, hosted CI, native execution, physical input or listening comparison ran.
T5b's missing CPU row, chapters 2/3 and L3/L4/M14 acceptance remain open. Neither
plan is closed.

Next: **T7b3 C++ software market**, with authenticated entry, product/version/
scroll controls, preflighted feedback and purchase publication, full catalogue
labels, and installed default/custom integration through existing views.

### T7b3 C++ software market, complete locally, 2026-11-11

The authenticated Internal Services Software upgrades choice now opens
SoftwareMarketPage. C++ owns the 26 visible rows, absolute selection, versions,
scrolling, description/feedback reveals, failure cue and Exit/Escape return.
The selected Lua market remains the only catalogue/price/prerequisite/outcome
owner. No new Lua UI API, provider, runtime/base version or saved field is added.

The page preflights full proposed feedback and balance-dependent rows before the
atomic purchase commit. Failed entry retains the menu; failed feedback/rule
execution retains accepted state and allows Exit. Session/principal/route and
registration checks reject stale callbacks. Memory displays newly installed data,
Finance refreshes through its existing poll, and reopened Software menus resolve
names through the selected catalogue while preserving canonical launch identity.
Purchased tools explicitly remain unrunnable until T8/T9.

Thirty UI catalog IDs cover headers, controls, tooltips, units and semantic
feedback. French, pseudo-localized and expanded captions are checked. Description
reveals retain the target's locale/provider. Localized launcher rows now widen to
measured single-line text within the screen; the pseudo-localized Password Breaker
exposed the old fixed-width rejection. Market controls retain full UTF-8 captions
and clip overflow; localized action fields widen to 124 pixels. The
[native mapping](docs/evidence/software-market.md#t7b3-c-market) records fresh draw,
text/registration and quarter-gain sound evidence, plus these localization choices.

Checks on Intel macOS/AppleClang 21.0.0.21000101, CMake/CTest 3.28.4:

- `uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 2`
  passes all targets. Final builds report no compiler warnings/errors.
- `ctest --test-dir build/dev --output-on-failure --parallel 3` with an anchored
  name filter passes **22/22 in 149.31 seconds**: software-market-page,
  software-market, software-launcher, internal-services, test-machine, desktop,
  map-handoff, desktop-connection, desktop-disconnect, expanded-map, memory,
  finance, scroll-bar, bank-account, world-authentication, hud-cpu, tutorial-replay,
  base-catalog contracts, behavior-selection, catalog-selection, window-lifecycle
  and default-launch-contract. The entire 153-test suite was not rerun.
- The new software-market-page contract covers real login/menu/purchase routes,
  default/custom prices, selected/offscreen versions, live views, translations,
  declined/failed/stale operations, no placeholder tool task, explicit save/restart
  and unchanged profile bytes/mtimes before that save. Public fixtures are synthetic.
- `cmake --build --preset asan --target software-market-page-contract software-launcher-contract --parallel 2`
  and the two corresponding CTest contracts pass **2/2 in 125.19 seconds**, with
  ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 and
  UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1. After correcting the screenshot
  capture to draw before readback/present, the final market contract passes again
  under sanitizers in 32.51 seconds. Leak detection is disabled.
- `cmake --install build/dev` refreshes out/dev. The installed application matches
  the build; all source base/example files and installed licenses/provenance match.
  The runtime-data target refreshes build-tree content too. Ten providers and
  gameplay SHA-256 `91ffebbe09f4862e042aef48dc1ac934b0652cfe88809598778e404ada1a5034`
  remain unchanged. Catalog/provenance-only edits preserve body version 4.
- `tests/software_market_page.py` passes with installed ICU/base/examples and
  separately supplied macOS and GOG Windows/Linux resources on Cocoa/Metal with
  dummy audio. Each run exercises all eight default/custom/translation/failure
  scenarios using disposable profiles. The corrected macOS frame was visually
  reviewed. These are synthetic-input checks on macOS, not native raster parity.
- The installed asset-free smoke test and explicit `--smoke-test --login` startup/
  clean-exit checks pass for macos and windows-linux resource variants on Cocoa/
  Metal with disposable directories. Startup leaves profiles empty and writes the
  normal initial preferences.json. No personal saves are used or changed.
- Ruff, changed JSON/Python parsing, CI YAML/embedded Python, local link targets,
  unchanged preexisting catalog messages and diff checks pass. Three-platform CI
  now includes the installed-content market-page contract; no hosted job ran.
  The original ScummVM HEAD/status and all 153 captured hashes, plus all 16 retail
  archives, remain unchanged.

T7b is complete locally for the supported single-account market. Multi-account/
current-account charging, overdraft fines and mutable log tools remain queued.
No Linux/GCC, Windows/MSVC, Apple Silicon, native execution, physical input or
listening comparison ran. The missing CPU row remains with T5b; passing HUD/replay
checks do not explain its absence in the supplied window. Chapters 2/3 and
L3/L4/M14 acceptance stay open. Neither plan is closed.

Next: **T8a Password Breaker**, recovering native targeting, CPU-dependent work
and authentication outcomes before adding its selected rule and C++ task view.

### T8a1 Password Breaker recovery and binary32 storage, complete locally, 2026-11-11

[The new native record](docs/evidence/password-breaker.md) recovers launch,
account/field targeting, security modifiers, per-character work/RNG, retargeting,
visibility, completion and discovery. Completion reveals the captured code,
remembers it and removes the task. It does not authenticate or click Proceed.
Targeting starts tracing when a monitor runs; the shared trace remains T8b.

The numeric ledger distinguishes binary32 partial sums from the live twelfth x87
sum, direct integer loads, explicit truncation and all variance/jitter draws.
Retargeting preserves the locked cursor. Even locking the last character consumes
another variance; completion waits for the next unit. The table's 44 bytes and
five numeric constants match the hash-verified ELF and MCP. Font 2 follows the
existing font-5 fallback; the tool uses its body for selection and is not draggable.
No Ghidra changes or retail execution occurred.

ExtendedFloat::toFloat now performs a direct finite binary80-to-binary32 store,
without a binary64 intermediate or host-FPU changes. It preserves nearest-even
rounding, signed zero and gradual underflow, rejects overflow and preserves its
source on failure. Four unmodified files from the same pinned SoftFloat 3e archive
bring its C11 subset to 47; the archive hash, licenses and toolchain floors stay
fixed. No Lua binding, default rule, base/runtime identity or save schema changes.

The plans now split the remaining T8a work into selected cracking/account-query
rules, checked task/discovery publication, and C++ view/target/launcher integration.
The reserved tasks.password-breaker provider is not yet in the manifest. The
account authority must remain shared with authentication; one-code-per-host,
UTF-8 credentials, numeric scratch bounds, stale fields and native libc/session
RNG differences are explicit implementation obligations. No runnable tool or
completed chapter-two hack is claimed.

Checks on Intel macOS/AppleClang 21 with CMake/CTest 3.28.4:

- `uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --target extended-float-contract task-cpu-policy-contract task-registry-contract hacker-elite --parallel 2`
  passes. The corresponding asan build of extended-float-contract also passes.
  Neither final build reports compiler warnings/errors. No dependency was upgraded.
- `ctest --test-dir build/dev --output-on-failure --parallel 2 -R '^(extended-float-contract|task-cpu-policy-contract|task-registry-contract|window-lifecycle)$'`
  passes **4/4 in 9.99 seconds**. Final expanded binary32 boundaries pass the
  numeric contract again in 0.68 seconds. Existing 500 arithmetic and 505 CPU-work
  vectors remain; 590 binary32 sum/store vectors add normal/subnormal, both sides
  of even/odd midpoints and overflow boundaries. Fixed cases cover double rounding,
  source preservation, host-rounding independence and four-thread isolation.
- `ctest --test-dir build/asan --output-on-failure -R '^extended-float-contract$'`
  passes with ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 and
  UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1. The final boundary run passes
  in 1.05 seconds. The independent x87 FLDT/FSTPS oracle runs on this Intel host;
  other architectures still use the exact-rational checks. Retail ambient FPU mode
  and native random sequences are not measured by either oracle.
- `cmake --install build/dev` refreshes out/dev. The installed app matches the
  build and passes asset-free Cocoa/Metal smoke/clean exit. Base files and shared/
  bundle SoftFloat licenses match their sources. All ten providers and gameplay
  SHA-256 `91ffebbe09f4862e042aef48dc1ac934b0652cfe88809598778e404ada1a5034`
  remain unchanged. Existing three-platform CI runs the expanded numeric contract;
  no hosted job, Linux/GCC, Windows/MSVC or Apple Silicon execution ran here.
- Changed Python parses and passes Ruff; new local links/anchors and complete/
  staged diff checks pass. Original ScummVM HEAD/status and 153 captured hashes
  remain unchanged. No personal saves or retail resources are modified.

T8a remains in progress. T5b physical/listening and missing CPU-row acceptance,
chapters 2/3, L3/L4 and M14 remain open; neither plan is closed.
Next: **T8a2 selected cracking rule and credential query**, with a versioned
public game API, default/native numeric vectors, staged RNG and custom-provider
failure/outcome checks before real task/view integration.

### T8a2 selected cracking and shared credentials, complete locally, 2026-11-11

Base 0.105.0/runtime org.hackerelite.lua-5.5.1.v105 add the selected
org.hackerelite.base:tasks.password-breaker rule and world-authentication-v2.
The account query and login share one Lua lookup. Native test-machine difficulty
is 30; fresh GenerateUplinkInternalServicesSystem (0x0815f5e0) recovery confirms
300 for that host. The query grants no access and known-code text remains prefill
data. The [evidence](docs/evidence/password-breaker.md#t8a2-implementation-and-checks)
and [pack guide](docs/CONTENT_PACKS.md#password-breaker-rule) describe the actual
API, native mappings and remaining account limits.

Lua owns nominal difficulty, variance, byte locking/randomization, counter wrap,
retarget cursor retention and next-unit completion. C++ supplies exact numeric
operations, including the new context-only ext_store_float binding, and validates
single outcomes against signed-32/byte/event bounds. Work is transported in
consecutive 128-unit quanta with fresh scratch/budgets. Candidates use copied RNG;
a late error discards all proposed progress/RNG and retires the context. Raw guess
bytes can contain partial UTF-8 and are not rendered in this slice. No UI/audio
host, grant, discovered code or saved field is added. VM heap rollback is not
promised; abandoned custom publication must retire its context.

The original two-unit custom provider changes work and consumes no RNG through
the same selected API. Authentication's replacement example shares its custom
records with the new credential export. Old world-authentication-v1 is rejected,
not adapted or silently replaced. Exact example/fixture dependencies and the
installed CI checks move to v105. All eleven declared providers are game rules/data.
The resolved default gameplay SHA-256 is
`b34f7265417b17cd4cd32b2f19e531a67762d8bc65f78f3c77a7d8d7c384f189`.

Checks on Intel macOS/AppleClang 21 with CMake/CTest 3.28.4:

- `cmake --build --preset dev --parallel 2` passes, including the final guard
  change; final dev/ASan compiler logs contain no warnings/errors. Commands use
  `uv run --no-project --with cmake==3.28.4` for the pinned local CMake/CTest.
- `ctest --test-dir build/dev --output-on-failure --parallel 2` passes 153/154
  in 1577.03 seconds; message-probe hits its existing 120-second timeout. Its
  formatter executable predates this slice and was not rebuilt. The final serial
  `-R '^(message-probe|password-breaker-contract)$'` run passes 2/2 in 105.21
  seconds, including message-probe in 82.30 seconds under the same timeout.
  No formatter code or timeout changes are made.
- The new cracking contract compares **213** complete progress/RNG results with
  an independent Fraction rounding/store model. Default/custom, quantum
  partitioning, maximum-byte work, cursor retention, counter wrap, Unicode raw
  bytes, extra final variance and next-unit completion pass. Late/aggregate
  failures preserve caller state/RNG and identify the failed provider. Credential
  checks cover shared default/custom records, query/login phase restrictions,
  ordinary denial, invalid outcomes, cancellation and budget failures.
- ASan/UBSan cracking and authentication checks pass with leak checking disabled.
  The final cracking/aggregate-guard run passes in 46.59 seconds with
  ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 and
  UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1.
- A frozen actual v104 writer/base checkpoint loads and opens generation 5 with
  identical output. All four profile/save files retain bytes and mtimes. No wire
  format, saved state, RNG or code is migrated by this slice.
- `cmake --install build/dev` refreshes out/dev. Installed app/base/examples match
  build/source files and the selected eleven-provider identity above. Installed
  cracking and authentication contracts pass with their installed examples.
  Asset-free window smoke and both macos/windows-linux retail login smokes exit
  cleanly with isolated profiles/preferences. These do not prove audible/visual
  parity, a running cracking tool, another OS or native retail execution.
- Changed Python/JSON, Ruff, CI YAML/embedded Python, local links/anchors and
  complete/staged diff checks pass. The three-platform CI now includes installed
  cracking/replacement checks; no hosted job, Linux/GCC, Windows/MSVC or Apple
  Silicon execution ran here. Original ScummVM HEAD/status and all 153 captured
  hashes remain unchanged, as do all 16 checked retail archives. Personal saves
  are untouched.

T8a remains in progress. Next: **T8a3 task ownership and discovered codes**,
including real installed admission, scoped targets, atomic accepted progress/RNG,
code storage scope and native transient-task save/restart. T8a4 then supplies the
C++ tool/target route. No runnable Password Breaker or completed chapter-two hack
is claimed. T5b physical/listening and missing CPU-row acceptance remain open;
a read-only UI inventory omitted the newly running CLI-launched game, so no
window attachment or input was attempted. Chapters 2/3, L3/L4 and M14 remain
open; neither plan is closed.

### T8a3a remembered codes, complete locally, 2026-11-11

[Native recovery](docs/evidence/access-codes.md) proves quote-based parsing,
exact duplicate handling, parsed-key replacement and per-host insertion order.
Two quotes use the one value as storage key and code; UserID prefill separately
supplies admin. Four quotes use first and second fields. Labels are not parsed,
no escaping is invented, and malformed values remain opaque remembered data.
No retail execution or Ghidra mutation occurred.

C++ AccessCodeFields borrows protocol views. The existing UserID controller
shares that parser and copies fields for its reveal. SessionState::rememberCode
requires a known host, stages erase/append before publication, ignores exact
duplicates and replaces matching parsed keys. New values are bounded to 127
UTF-8/NUL-free bytes; persisted 128-byte values remain readable and exact
duplicates remain unchanged. A full 256-entry bank permits replacements and
duplicates, but rejects additions without mutation. Initialization reuses the
protocol constructor. Remembered text is never an account authority or grant.

HESESS01 body 5 keeps address/value fields and expands collection validity.
The player bank rejects duplicate values and parsed keys; message bundles can
carry distinct updates for one key, with delivery still pending. Versions 1–4
retain their original per-host validation and read without writes. Normal save
writes version 5. Base 0.106.0/runtime v106 capture expanded initialization output
validity; no Lua source, host signature, provider count or state schema changes.
The eleven-provider default gameplay SHA-256 is
`42424ae686fb5d58e37f6aa2447e80eefc3095c54b25c4fe45feb1caae47e6e3`.

Checks on Intel macOS/AppleClang 21 with CMake/CTest 3.28.4:

- The full dev build passes. Final dev/ASan compiler logs have no warnings/errors.
  Commands use `uv run --no-project --with cmake==3.28.4`.
- Focused CTest passes **17/17 in 302.61 seconds**: access-code, creation/record/
  storage/opening contracts and probes, both UserID hosts, authentication, task
  registry, file state, software purchase, base catalog and window lifecycle.
  This includes a selected custom initializer emitting distinct keys at one
  host, plus saved/reopened UserID rows with independent prefill and no grant.
  After consolidating initialization's protocol construction, final serial
  access-code/creation checks pass **3/3 in 81.13 seconds**.
- ASan/UBSan access-code checks pass; the final run takes 9.22 seconds with
  ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 and
  UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1.
- An actual frozen v105 writer produces body 4/generation 6. The new engine
  loads and opens it with identical output; all four saved files retain bytes
  and mtimes. No original profile/save is rewritten. Unit checks also prove v4
  rejection of multiple values at one host and v5 round-trips.
- `cmake --install build/dev` refreshes out/dev. The installed code-bank contract
  and asset-free window smoke pass. Installed app/base/examples match source/
  build. Retail-backed Internal Services/macOS-resource and test-machine/
  Windows-Linux-resource checks pass with installed content and software
  rendering. These are local dataset checks, not native execution, physical
  input, audible/visual parity or other-platform results.
- Changed Python/JSON, Ruff, CI YAML/embedded Python, local links/anchors and
  complete/staged diff checks pass. The storage-driver's pre-existing E402 is
  ignored for Ruff because it consumes its CLI argument before importing the
  shared fixture. Three-platform CI now includes installed code-bank checks;
  no hosted job, Linux/GCC, Windows/MSVC or Apple Silicon execution ran here.
- Original ScummVM HEAD/status and all 153 captured file hashes remain unchanged;
  all 16 checked retail archives remain unchanged. No new source implementation
  is imported and personal saves are untouched.

T8a3 now has explicit storage and task/publication slices. Next: **T8a3b task
ownership and checked discovery**, using the selected cracking/account rules
and this code bank. Scope actual installed tasks and targets; publish accepted
progress/RNG and codes atomically, then preserve native save/restart teardown.
T8a4 supplies the C++ tool window/target route. No runnable Password Breaker is
claimed here. T5b physical/listening and missing CPU-row acceptance, chapters
2/3, L3/L4 and M14 remain open; neither plan is closed.

### T8a3b installed Password Breaker tasks, complete locally, 2026-11-11

Actual installed Password_Breaker title/version admission now creates an
independent selected task in the shared registry. C++ scopes its UserID target
to the current session/registry, connection/access epoch, full route, profile
registration and original form controls. Lua still owns cracking work, numeric/
RNG order, retarget progress and completion. Missing accounts retire the task;
empty-name targeting prepares admin. Hidden views pause cracking and reattachment
resumes it. No second credential table or default-provider fallback is added.

Fallible window/field preparation precedes accepted progress/RNG/code publication.
Completion prepares the captured full secret and code-bank candidate, then removes
the task through selected CPU policy before no-throw publication. Immediate
custom target completion/retirement uses the same path. Stale or failed preparation
retires the task without publishing candidates; failed CPU cleanup cancels the
old registry and preserves the original work error. Reset/restore during callbacks
cannot mutate a new session owner. Completion never authenticates or invokes
Proceed. See [the native and standalone mapping](docs/evidence/password-breaker.md#t8a3b-task-ownership-and-checked-discovery).

Checks on Intel macOS:

- Fresh read-only Ghidra Tick/SetTarget reads confirm the recovered contract at
  revision 1792877132011:770c9b27:3, with the expected project/program and SHA-256.
  No Ghidra mutation or retail executable execution occurred.
- `uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 6`
  passes. Sixteen focused CTest contracts pass with `--parallel 2` in 85.51 s:
  password task/rule, task registry/CPU policy, authentication, software market,
  session files/record/storage/opening/creation, tutorial replay, Desktop, HUD CPU,
  base catalogs and window lifecycle. The separate cracking contract retains its
  independent rational native arithmetic checks.
- The new asset-free integration contract buys the real installed tool, checks
  dispatched default progress/RNG, separate instances, retargeting, hiding,
  reattachment, missing accounts, foreign/stale form/connection/profile/session
  targets, prepared-view failures, completion atomicity and provider/CPU cleanup
  errors. Custom account and cracking packs run together; immediate terminal
  targets work without a default fallback. Save/failed-save/cancelled-restore
  preserve live work, while restore/logoff/reset drop it and retain saved codes/RNG.
- Final task contract passes in 4.31 s after the persistence check was tightened
  to save the actual accepted RNG. AddressSanitizer passes in 8.91 s with
  `ASAN_OPTIONS=detect_leaks=0`, including owner replacement during preparation
  and the work-error/cleanup-error regression. No leak claim is made.
- `cmake --install build/dev` refreshes out/dev. The installed base/ICU/custom
  examples pass the task integration contract. Installed app/base/examples match
  build/source, and the installed asset-free smoke exits cleanly using SDL dummy
  video/audio and software rendering.
- The retained actual v105 writer's body-4/generation-6 save loads and opens with
  identical output; all four files retain bytes and mtimes. Current body-5 and
  base/runtime v106 contracts are unchanged. No new Lua host/export or provider
  declaration is added.
- Changed Python, Ruff, CI YAML/embedded Python and new local Markdown links/
  anchors pass, as do complete/staged diff checks. CI now includes the installed
  task contract; hosted CI, Linux/GCC, Windows/MSVC and Apple Silicon were not run.
- The original ScummVM checkout's HEAD/status and all 153 captured hashes remain
  unchanged. All 16 checked retail archives are unchanged. No source tool,
  personal save or retail asset is imported.

T8a3 is complete locally; T8a remains in progress. Next: **T8a4 C++ tool and
UserID click integration**, including waiting/body/close presentation, selection,
CPU row recreation, whole-grapheme guesses, completion reveal and lock cues.
The player-facing Password Breaker is not exposed by this backend slice.
Tracing remains T8b. Physical input/listening, native raster/audio parity and the
reported missing CPU row remain unverified. T5b, chapters 2/3, L3/L4 and M14 stay
open; neither plan is closed or removed.

### T8a4 C++ Password Breaker and UserID route, complete locally, 2026-11-11

Purchased Password Breaker now launches its real window and CPU row. Body clicks
select it; the UserID image, Name and Code controls target it. C++ owns waiting/
work captions, Close, hidden-view recreation, character-lock cues and prepared
Code reveal. Lua retains cracking work, CPU/numeric semantics, RNG and outcomes.
Completion remembers the captured code without authenticating; Proceed remains
separate. See [the native and standalone mapping](docs/evidence/password-breaker.md#t8a4-c-tool-and-userid-route).

Prepared field publication preserves unrelated Name animation, composition and
focus. Old caption guards cannot cancel the new Code reveal. Whole-grapheme
captions and wrapped long secrets keep UTF-8 valid and Close reachable. Shared
task drawing/control order preserves Tutorial movement without inventing a
Password Breaker raise-on-selection operation. Five catalog IDs cover tool text
and its compact CPU caption. Base 0.106.0, runtime v106 and body-5 saves are unchanged.

Checks on Intel macOS:

- Fresh read-only Ghidra window, targeting, selection, CPU-row and bitmap-alpha
  reads confirm the expected Linux program/hash at revision
  1792877132011:770c9b27:3. No native binary execution or Ghidra mutation occurred.
- `uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 6`
  passes. Focused CTest with `--test-dir build/dev --parallel 2 --output-on-failure`
  passes 21/21 in 130.87 s: software-market-page, test-machine, internal-services,
  login-input, configured-input, tutorial-replay, password-task, password-breaker,
  task-registry, task-cpu-policy, world-authentication, desktop, hud-cpu,
  session-files, session-record, base-catalog, window-lifecycle, session-startup,
  session-exit, session-autosave and login-restore contracts.
- Integration cases exercise purchase/launch, default/custom rules and accounts,
  all target controls, waiting/reveal timing, lock cues, hidden recreation, stale
  fields, mixed task stacking, pseudo/French text, combining characters and a
  63-byte secret. Missing-art failure retires partial task/controls and permits
  retry. Pixel checks caught and now guard the title clip hiding body/Close.
- The final test-machine and login-input contracts pass under AddressSanitizer,
  2/2 in 77.32 s, with `ASAN_OPTIONS=detect_leaks=0` and `--parallel 1`.
  This does not establish leak freedom.
- `cmake --install build/dev` refreshes out/dev. Installed app/base/examples
  match build/source; installed asset-free smoke passes with SDL dummy video/
  audio and software rendering. Four installed-content scenarios pass with
  actual Cocoa/Metal rendering: macOS default, French and Unicode content, plus
  Windows/Linux retail resources with custom rules. The captured default frame
  visibly contains its working cells, Close and CPU row. These are macOS runs,
  not Windows/Linux execution; audio uses the dummy driver.
- The current storage probe with installed content loads/opens the retained
  v105 writer's body-4/generation-6 save with unchanged expected output. All four
  profile files retain bytes and mtimes. The original checkout's HEAD/status
  and 153 captured hashes, and all 16 checked retail archives, are unchanged.
- Python/Ruff, catalogs, new Markdown links/anchors and complete/staged diff
  checks pass. Existing configured CI exercises the expanded contracts; hosted
  CI, Linux/GCC, Windows/MSVC and Apple Silicon were not run.

T8a is complete locally. Next is **T8b shared security/tracing and Trace Tracker**,
starting with native recovery of direct and bounced connections and the
test-machine exception. T5b physical input/listening and the reported missing
Tutorial CPU row remain open; the Password Breaker capture does not close that
report. Native raster/audio parity, chapters 2/3, L3/L4 and M14 also remain open.
Neither plan is closed or removed.

### T8b1 connection tracing recovery, complete, 2026-11-11

[The native evidence](docs/evidence/connection-tracing.md) now establishes trace
start triggers, strict calendar/sweep deadlines, one-hop advancement, account
validation and modifiers, terminal variance ordering, monitor scans, caught
action bits, save omissions and the separate Trace Tracker presentation.
The direct test attempt reaches the caught branch on its first eligible trace
update. Bounced routes add delays; a tracker does not drive that progression.
The test-machine action 1 disconnects without legal/rating branches, while
recent-hack counters still increment. There is no tutorial-address exemption.

Lua security data/rules and C++ session/view ownership are mapped explicitly.
T8b is split into shared execution/state, C++ tracker and installed acceptance.
The work queue's stale T8a2 handoff is corrected. Restoring a standalone session
currently disconnects it, and native Connection Save/Load omit the trace deadline.
The runtime slice must resolve state/restore and durable counters before claiming
support. No recurring saved gameplay or L3 gate is completed by this recovery.

Checks on Intel macOS:

- `ghidra-manager status`, `instances --json` and exact-project/program doctor
  were inspected. Ready PID 9614 uses Ghidra 12.2/MCP 7.0.0. Doctor retains its
  basename/exact-path mismatch; exact MCP project/metadata/options and function
  reads succeed for the expected analyzed Linux program/hash, revision
  1792877132011:770c9b27:3, unsaved false. No mutation or retail execution occurred.
- Decompilation and focused disassembly establish trace/monitor/update order,
  strict comparisons and truncation. The relay-revocation loop decrements its
  counter despite the decompiler's increment. Native generator defaults and
  Computer/Connection Save/Load were read separately from presentation.
- The disk ELF SHA-256 and PT_LOAD constant bytes match MCP. Twenty-one
  binary64-coefficient products agree between the existing exact-rational
  binary80 reference and a temporary local x87 C probe with control word 0x037f.
  Native 0.7 times 30 truncates to 20, and times 100 to 69. This probe does not
  execute the game or establish its ambient FPU mode.
- New local Markdown links/anchors, complete/staged diff and source/retail
  provenance checks pass. The original checkout's HEAD/status and 153 captured
  hashes, and all 16 checked retail archives, remain unchanged.

This slice changes documentation only. No app build, install, gameplay test,
physical input/listening, other-platform run or CI execution was performed;
out/dev remains the preceding playable T8a4 build. No manifest, catalog, VM or
save identity changes. Next is **T8b2 selected shared security/trace execution
and session state**, including default/custom checks independent of a tracker.
T8b, T5b's missing Tutorial CPU row/physical acceptance, chapters 2/3, L3/L4 and
M14 remain open. Neither plan is closed or removed.

### T8b2a selected security candidates, complete locally, 2026-11-11

WorldSecurity activates the selected world.security provider through the public
world-security-v1 API. Default Lua describes the recovered host subset and owns
trace eligibility, strict sweep/scan/hop timing, binary80 account delays,
variance/RNG order, nominal estimates and the caught signal. C++ validates
captured context and one state/RNG candidate; no caller or live world changes
on discard or failure. The monitor snapshot retains the native single flagged
system as an index. [The contract](docs/CONTENT_PACKS.md#security-rule) records
inputs, host phases, bounds, errors and ownership.

The practice replacement delays the first and later hops by 90 game seconds,
consumes no RNG and omits periodic scans. It uses the same selection/API as the
default. Base 0.107.0/runtime v107 add this twelfth game-rule provider and its
bindings. Active fixture/example dependency pins follow that version; catalogs
and body-5 storage stay unchanged. No UI host or duplicate account table is added.

Checks on Intel macOS:

- Fresh read-only Ghidra Player::Update/TimeToTrace and SecurityMonitor::Update
  reads match the expected analyzed Linux program/hash and revision
  1792877132011:770c9b27:3. Manager status/instances succeed; doctor retains the
  known basename/exact-path mismatch. No native execution or mutation occurred.
- `uv run --no-project --with cmake==3.28.4 cmake --build --preset dev --parallel 6`
  passes, including the final full build. Twenty focused CTest contracts pass
  with `--test-dir build/dev --parallel 2 --output-on-failure` in 138.72 s:
  security, cracking/task/CPU/registry, authentication, clock, file/record/storage/
  opening/creation, catalogs, Desktop, test-machine/Internal Services, market,
  login restore, tutorial replay and window lifecycle. Six additional behavior/
  gameplay-pack/script selection and lifecycle checks pass in 4.79 s.
- The security contract checks 480 independent rational binary80 delay/variance
  cases, terminal draws, discarded/repeated candidates, direct/bounced routes,
  strict deadlines, large time jumps, scan phases, bypass/disable distinction,
  admin matching, limits, default/custom outcomes and malformed/partial/late
  provider errors. Budgets, cancellation, phase access, sensitive diagnostics,
  overflow and post-publish RNG capture are included. Two fixture setup errors
  were corrected: the practice pack uses the existing catalog-free gameplay
  format, and incompatible public signatures reject during selection.
- The same contract passes under AddressSanitizer in 23.41 s with
  `ASAN_OPTIONS=detect_leaks=0`; this is not a leak-freedom claim.
- `cmake --install build/dev` refreshes out/dev. Installed app/base/examples
  match build/source; installed security/default/custom checks and the asset-free
  SDL dummy/software smoke pass. The resolved base digest is
  288b628087e43151ec593bd8def565d4bde3dc27c17b6bba06174abfccf7e357, with 12 providers.
- Installed load/open preserves expected output from retained actual v105
  body-4/generation-6 and v106 body-5/generation-7 writers. All four files in each
  fixture retain bytes and mtimes. No personal save was used.
- Changed Python/JSON, Ruff, CI YAML/embedded Python, new Markdown links/anchors
  and complete/staged diff checks pass. The original checkout's HEAD/status and
  153 captured hashes, and all 16 checked retail archives, are unchanged.
- Configured CI now runs the new contract with installed base/example content.
  Hosted CI, Linux/GCC, Windows/MSVC and Apple Silicon were not run. There was no
  physical input/listening, live trace or native raster comparison in this slice.

T8b2 remains in progress. Next is **T8b2b session authority and durable state**,
then T8b2c live trigger/dispatch/consequence publication. The current game does
not yet trace connections; Trace Tracker remains T8b3. Saved counters and legal/
mutable-account/log effects are not implemented by the candidate evaluator.
T5b's missing Tutorial CPU row/physical acceptance, chapters 2/3, L3/L4 and M14
remain open. Neither plan is closed or removed.

### T8b2b session authority and durable security state, complete locally, 2026-11-11

SessionSecurity now owns the selected rule, host metadata, scoped connection
snapshot and transient trace/monitor/sweep state. GameSession queries parsed
route codes through the existing selected authentication authority and chooses
the lowest valid Security without publishing an access grant. The same public
API serves base and practice packs; no second account authority was introduced.

Security commands prepare candidate RNG, caught counters and supported
connection changes before publication. Commit rechecks owner/revision, access,
route, credentials, date, RNG and target counters; it preserves unrelated live
fields and save generation. Reconnect, reset and successful restore invalidate
old work. Failed save/opening leave accepted security state intact. Caught
provider errors cannot publish partial results or trigger a default fallback.
Unsupported legal consequences reject explicitly.

World-security-v2 adds a caught export under base 0.108.0/runtime v108. Default
action 1 increments recent/current-period counters once and prepares disconnect;
the practice provider increments twice under its own no-RNG timing. Body 6 saves
all three per-host counters. Bodies 1..5 gain zeros through pure decoding. Save
keeps transient tracing live; restore disconnects and discards deadlines/scan
state, preserving the existing standalone policy. Period rollover is not added.
See [the native mapping](docs/evidence/connection-tracing.md#t8b2b-session-authority-and-durable-counters)
and [the public contract](docs/CONTENT_PACKS.md#security-rule).

Checks on Intel macOS:

- Pinned CMake 3.28.4 dev build passed, including the final build after formatting.
  The focused CTest run passed 28/28 in 177.23 seconds: session/rule security,
  record/storage/opening/creation/files, access codes, cracking/task/CPU policy,
  authentication, software market, Desktop/connection/dialler, restore, clock,
  autosave/startup/exit, tutorial/replay and HUD CPU. The final security/record
  rerun passed 3/3 in 6.85 seconds.
- The sanitizer build and both security contracts passed in 28.12 seconds with
  ASAN_OPTIONS=detect_leaks=0. This is not leak validation.
- Session checks cover validated/stale/multiple relay accounts, two-quote parser
  semantics, unpublished candidates, discard/retry, terminal RNG/counters,
  consumed/moved/stale commands, failed save/opening, same-route reconnect,
  owner replacement/reset, unsupported effects and selected-provider failures.
  Record checks reject malformed/negative/overflow counters and check older-body
  defaults. The rule check retains 480 rational trace arithmetic/RNG cases.
- Install refreshed out/dev. The installed session and rule drivers passed from
  /tmp with installed base/practice content. Asset-free dummy/software lifecycle
  passed. Application/base/examples match build/source; selection has twelve
  providers and the migration record stores its current gameplay digest.
- Frozen actual-writer v105/body-4, v106/body-5 and v107/body-5 saves at generations
  6, 7 and 8 load/open with zero counters and otherwise identical inspection
  fields. All four files per fixture retain bytes and nanosecond mtimes. New
  default/custom nonzero counters survive checked save/restore.
- Changed JSON/Python and CI YAML/embedded Python parse; focused Ruff checks pass.
  The 56 other changed Python drivers only update exact dependency pins. Source
  HEAD/status/153 hashes and all 16 retail archive sizes/hashes remain unchanged.

CI includes the installed session contract for its configured Linux/GCC,
Windows/MSVC and macOS/AppleClang jobs; no hosted job or other OS ran here. No
physical input, listening or native raster comparison ran. Actual Desktop
security events and prepared disconnect presentation remain T8b2c, which is next;
Trace Tracker follows. T5b's missing Tutorial CPU row/physical acceptance,
chapters 2/3 and L3/L4/M14 remain open. Neither plan is closed.

### T8b2c live security dispatch, complete locally, 2026-11-11

Connection, accepted-login and successful Password Breaker targeting now prepare
and publish their selected security triggers with the operation. Missing accounts,
denial, immediate task retirement and failed presentation do not begin tracing.
Same-route reconnect replaces target state. Desktop services security after the
calendar and before pane/task work; pause stops dispatch. Tracing continues after
the tool closes and consumes shared RNG before cracking in the same frame.

World-security-v3 adds idle(now,next_update)->integer for disconnected sweeps
under base 0.109.0/runtime v109. Connected and disconnected default paths use the
same Lua strict-date cadence helper. The host-free idle callback returns a
validated uint32 date; no computer, route or RNG is invented. Active examples and
fixture pins now use v109/v3. This is the security portion of world dispatch,
not a full NPC/world scheduler or durable provider-state mechanism.

C++ preflights the disconnected page/header/map against a caught candidate, then
publishes route, RNG, counters and access revocation together. Failed destination
preparation keeps accepted state and controls and reports failure without a
fallback provider. Unsupported legal/account/log effects remain explicit.

Final Ghidra UI recovery distinguishes gateway page 2 from manual page 1. The
remote-host notice has its own English/pseudo catalog ID, 2000-ms reveal and
page-0 acknowledgement. Caught disconnection collapses expanded map mode; manual
disconnection retains its existing contract. The literal at 0x081cb3fc matches
unique NUL-terminated ELF bytes and the PT_LOAD address. The
[evidence and mapping](docs/evidence/connection-tracing.md#t8b2c-live-dispatch-and-disconnect-presentation)
and pack provenance record the qualified functions, text hash and supported
boundary. Map handoff fixtures now establish connections through the real
prepared API rather than bypassing its security owner.

Checks on Intel macOS:

- Pinned CMake 3.28.4 dev builds pass. The 30-contract focused CTest run passed in
  207.12 seconds, covering security/session records and ownership, authentication,
  cracking/tasks/CPU, purchases, Desktop/connections/dialler, clock/autosave/exit,
  restore/startup, tutorial/replay, default launch and HUD CPU.
- After the native notice/collapse correction, the final five CTest contracts
  passed in 35.52 seconds with
  `ctest --preset dev --parallel 2 --output-on-failure -R '^(test-machine|map-handoff|base-catalog|pseudo-locale)-contract$|^behavior-selection$'`.
  They cover default/custom direct and bounced traces, strict sweep/hop deadlines,
  pause, same-frame security-before-cracking RNG, no observer task, failed
  preparation, localized reveal, map-mode handling and acknowledgement without
  repeated consequences. Existing manual disconnection remains checked.
- The sanitizer build and session-security, world-security and password-task
  contracts passed 3/3 in 21.12 seconds. The final sanitized UI drivers also pass
  direct, expanded, pseudo, RNG-order and failed-view cases with
  ASAN_OPTIONS=detect_leaks=0. These checks do not establish leak freedom.
- Install refreshes out/dev. Eight test-machine scenarios pass from /tmp with
  installed base/examples/ICU, Cocoa/Metal and macOS retail resources: direct,
  bounced, expanded, pseudo, RNG order, custom direct/bounced and failed view.
  Input is synthetic and audio uses the dummy driver. Installed session security
  with the shipped practice pack and asset-free dummy/software lifecycle pass.
  Application/base/examples match build/source. Selection retains twelve game
  providers; the migration record has its current gameplay digest.
- Frozen actual-writer v105/body-4, v106/body-5, v107/body-5 and v108/body-6 fixtures
  at generations 6..9 load/open without changes to existing inspection fields,
  four files per fixture or nanosecond mtimes. Pre-body-6 fixtures gain zero
  counters only. Body 6 and disconnected restore policy are unchanged.
- Changed JSON/Python parse and focused Ruff checks pass. The 55 other changed
  Python drivers only update exact dependency pins. CI YAML/embedded Python parse;
  existing configured Linux/GCC, Windows/MSVC and macOS/AppleClang checks consume
  the updated contracts, but no hosted job or other OS ran here. Source
  HEAD/status/153 hashes and all 16 retail archive sizes/hashes remain unchanged.

T8b2 is complete locally. Next is **T8b3: purchased C++ Trace Tracker observer**,
then T8b4 installed trace acceptance and the remaining file/mission mechanics.
Physical input/listening, native raster comparison, T5b's missing Tutorial CPU
row, chapters 2/3 and L3/L4/M14 remain open. Neither plan is closed.

### T8b3 purchased Trace Tracker, complete locally, 2026-11-11

Purchased versions 1..4 launch through Software > Security and the shared
registry. C++ owns the passive display, native status/prediction/beep timing,
mute, entrance movement and CPU-row recreation. The task retains timing/mute
when hidden; hidden or zero-CPU observers stop updating while shared Lua tracing
continues. Close removes only the tracker. Captions use twelve new English/pseudo
catalog entries with named numeric arguments. No Lua UX API, dependency,
runtime/base version or saved field changes. [Evidence](docs/evidence/trace-tracker.md)
and [provenance](packs/org.hackerelite.base/provenance/trace-tracker.json) record
the native functions, assembly, strings and transport bounds.

Checks:

- Pinned CMake 3.28.4 Dev build/install passes and refreshes out/dev. Installed
  app/base/examples match. The twelve selected providers and gameplay digest
  595c958ff2af9467e7281686280c8cd2f6e5aafd29bc5db9d27b41e5acdc531c are unchanged.
- Twenty-seven focused CTest contracts pass across tracker, purchase/launch,
  cracking, shared security, tasks/CPU, tutorial/replay, HUD/Desktop, sessions,
  restore and default launch. The new headless trace-tracker-contract checks
  timing, mute/recreation, rollover/failure atomicity and all 32,385 bounded
  nonterminal percentages against recovered binary80/binary32 operations.
  test-machine-contract adds twelve purchased tracker scenarios: versions 1..4,
  pseudo/custom, recreation, pause, zero CPU and construction/update failures.
  It checks staged quarter-gain cues, clicked/off bitmap blending, no implicit
  saves and native transient task/trace teardown with purchased inventory retained.
- ASAN with leak detection disabled passes the observer and eight integrated
  tracker scenarios. Sixteen installed-content retail scenarios pass on
  macOS/Cocoa/Metal using both macOS and Windows/Linux resource layouts and
  dummy audio. Pre-present retail readbacks show the working tracker and CPU row.
  These use synthetic input; no physical-input, listening, native raster or
  actual Windows/Linux runtime result is claimed.
- Frozen v105..109 load/open inspections retain expected output, profile bytes
  and nanosecond mtimes. Body 6 is unchanged. Installed Cocoa/Metal asset-free
  lifecycle passes. Ruff/Python/JSON, 2,066 documentation links, caption provenance,
  source HEAD/status/153 hashes and 16 retail archive hashes pass. Existing CI
  consumes the expanded test-machine contract; no hosted CI job ran here.

Next: **T8b4 installed trace acceptance**, then the file server/copy/mission
mechanics. T5b's missing Tutorial CPU row remains unresolved; a visible tracker
row does not close that report. Chapters 2/3, L3/L4/M14 and both plans remain open.

### T8b4 installed tracing acceptance, complete locally, 2026-11-11

Fresh Ghidra reads verify chapter-two steps 44..49 and the test machine's
speed/action/caught branches. The retry uses InterNIC → Public Access → Internal
Services → Test Machine, with three intermediate waiting hops. The direct case
targets a purchased Password Breaker before authentication and closes it before
controlled trace dispatch. Bounced cases authenticate through UserID. Existing
password-trace-order checks concurrent crack/security ordering separately.

Eight tracker-caught-* scenarios check strict game-date boundaries, visible
percentages/No Traces, hidden/closed/zero-CPU independence, supported caught
counters, localized disconnect/acknowledgement and exactly-once effects. Zero CPU
uses the HUD arrows. Full saved-record comparison permits only the expected date,
RNG, route/connected and target counter changes. Save/reload retains durable
effects and drops transient tasks/tracing; reconnecting authenticates with the
unchanged actual test credential. The custom selected security provider changes
first/subsequent hop delays to 90 seconds and increments counters twice without
variance RNG, using the same C++ UI. [The acceptance record](docs/evidence/connection-tracing.md#t8b4-installed-trace-acceptance)
separates these supported contracts from mutable account/log and non-test gaps.

Checks:

- Pinned CMake 3.28.4 Dev/ASAN internal-services-contract builds pass.
  `ctest --test-dir build/dev -R '^test-machine-contract$' --output-on-failure`
  passes all existing scenarios plus the eight new cases in 65.25 seconds.
- All eight cases pass against installed base/examples/ICU on Cocoa/Metal with
  macOS and Windows/Linux retail resource layouts: sixteen runs, dummy audio.
  ASAN with leak detection disabled passes hidden, closed, zero-CPU and custom
  direct attempts. These use controlled game dates and synthetic input; no
  physical/listening, native raster or Windows/Linux runtime result is claimed.
- Source HEAD/status/153 path hashes, all 16 retail archives, installed app/base/
  examples and gameplay digest remain unchanged. Documentation links, the complete
  staged diff and whitespace checks pass. No product code, API, pin, catalog,
  runtime/base version or body-6 save field changes. Existing CI consumes these
  cases; no hosted job ran.

T8b is complete locally for the supported test-machine contract. Next: **T9a
authorized file server**, then File Copier/storage and mission submission.
T5b's missing Tutorial CPU row/physical/listening, chapters 2/3, L3/L4/M14 and
both plans remain open. A working trace is not a completed test hack.

### T9a1 native file-server rows, complete locally, 2026-11-11

[Fresh recovery](docs/evidence/file-server.md) establishes native memory-order
file/free rows, fifteen-row scrolling, metadata, Close/Escape and the mixed
firewall/target/access-log path. Disassembly proves that GetNbRows preserves
the count in EAX despite its void decompilation. Firewall means an enabled,
unbypassed type-2 system. Targeting passes a bank and memory start, not a title
or file-array index; eligibility needs selected game policy before it is enabled.

The C++ fileServerRows helper projects the existing validated FileBank into
optional stable file IDs and memory ranges. It preserves leading/middle/trailing
free space, sparse/reversed file order, duplicate titles and replacement IDs;
unmapped zero-sized data has no row. It stores no borrowed pointer or game state.
T9a remains in progress: the authorized page, catalogs, graphics and row/target
handoff are T9a2. No file-server screen or copying is enabled by this helper.

Checks:

- Pinned CMake 3.28.4 Dev build and install pass, refreshing out/dev.
  `ctest --test-dir build/dev -R '^file-server-rows-contract$' --output-on-failure`
  passes in 0.44 seconds. The same headless contract passes under ASAN with leak
  detection disabled. Synthetic banks cover the native test-bank intervals,
  empty/zero-capacity memory, zero-sized data, deletion/free-run merging, slot
  reuse, adjacent equal titles, formatting, maximum capacity and no mutation.
- Installed app/base/examples match build/source; twelve providers and the
  v109 gameplay digest are unchanged. Body 6, Lua/public hosts, catalogs,
  dependency pins and retail resources are unchanged. Installed asset-free
  Cocoa/Metal lifecycle passes. No file-server rendering, input, audio or native
  runtime comparison is claimed. Existing CI discovers the new CTest; no hosted
  job or other operating system ran here.
- Source HEAD/status/153 path hashes and all 16 retail archives remain unchanged.
  Documentation links, new-file formatting and the complete staged diff pass.

T5b retry: LaunchServices exposed the installed Hacker Elite bundle to native
inventory. Binding its exact out/dev path timed out after 30 and 45 seconds;
the process was verified live rather than restarted. Only its disposable
profile/preferences instance was terminated and its exit verified. No Tutorial
row or audible behavior was observed through computer use; the report remains open.

Next: **T9a2 authorized file-server page and selection**, followed by File
Copier/storage and mission submission. T5b, chapters 2/3, L3/L4/M14 and both
plans remain open.

### T9a2a selected file-target permission, complete locally, 2026-11-11

The selected world.security provider now exposes file_target_allowed through
WorldSecurity::fileTargetAllowed. Default Lua denies targeting only for an
enabled, non-bypassed type-2 firewall. The practice replacement always allows
it. C++ validates a captured computer and gates its getters to the invocation;
route/account, publication, RNG and extended-math hosts remain unavailable.
Failures/cancellation retire the selected provider without fallback. This
prepares the mixed file click without enabling a page or fabricating copying.
[Fresh native evidence](docs/evidence/file-server.md#t9a2a-selected-file-target-permission)
proves the firewall-before-row/target ordering and Password Breaker's wrong-type
return before timer/RNG/trace setup. The source checkout remains read-only.

Base 0.110.0/runtime v110 and world-security-v4 version the added export/host
phases. Nine examples and current fixtures carry the exact dependency; v3
requirements reject. Twelve providers, null rule state_schema, catalogs and
body-6 records remain unchanged. Architecture, pack authoring, source/native
mappings and both queues record the delivered boundary and remaining page.

Checks:

- Full Dev build/install and focused ASAN builds pass using pinned CMake 3.28.4.
  Ten focused CTests pass: security/session authority, authentication, Password
  Task, CPU policy/registry, market, record and gameplay pack contract/probe.
  HUD CPU/tutorial replay and Internal Services/test-machine CTests also pass.
  The last pair exposed a fixture's dependency on the renamed private Lua
  helper; its marker is updated and the full rerun passes in 60.52 seconds.
- WorldSecurity checks retain 480 rational trace vectors and add native
  enabled/bypassed/type combinations, later/empty/64-system inputs, replacement
  and read-only context, invalid signatures/retired feature, forbidden hosts,
  wrong return, instruction budget, script error and cancellation. Security
  and session-security ASAN/UBSAN checks pass with leak detection disabled;
  the final permission rerun includes forbidden numeric hosts/cancellation.
- Installed base/example permission checks pass. Four installed-content
  direct/custom caught scenarios pass on macOS/Cocoa/Metal using macOS and
  Windows/Linux resource layouts. Installed asset-free window/clean shutdown
  passes with dummy audio. No other OS, hosted CI, physical input, listening or
  native runtime/raster comparison was performed.
- Installed application/base/examples match build/source. The selected digest
  is ace28ad6c4a03913c45a72a36a9c7d190e76ccdb6ecda268234653c443b37274.
  Frozen v105..v109 profiles load/open with identical inspection output and
  unchanged bytes/timestamps. Older pre-body-6 inputs gain only the already
  documented in-memory zero caught counters.
- Source HEAD/status/153 path hashes and all 16 retail archives remain unchanged.
  Manifest parsing, version-only fixture review, Ruff, new documentation links
  and complete staged diff checks pass.

Next: T9a2b authorized file-server presentation and checked bank/task targeting,
then File Copier/storage and mission submission. Remote mutable access logs
remain unsupported. The missing Tutorial CPU row and T5b physical/listening,
chapters 2/3, L3/L4/M14 and both full plans remain open.

### T9a2b authorized file-server page and targeting, complete locally, 2026-11-11

The real test-machine Files menu now opens FileServerPage. It reads the owned
remote bank in memory order, shows files/free intervals, sizes and positive
encryption/compression levels, supports the native fifteen-row scrollbar and
returns to menu page 2 on Close/Escape. Selected files.list permission gates
entry/targeting; the existing v4 Lua security query owns firewall eligibility.
C++ owns headings, rendering, localization, input, modal and target integrity.
[Fresh evidence](docs/evidence/file-server.md#t9a2b-authorized-page-and-targeting)
confirms default centered heading callbacks and Trace Tracker's inherited empty
SetTarget slot, as well as the earlier bank-target ordering.

SessionFileTarget prepares a bank click before presentation, then rechecks the
session/grant/route/security, complete bank and selected task handle at commit.
Stable FileIds and interval starts replace native untyped pointers. Bank/offset
changes replace row controls and invalidate callbacks; a stale display refreshes
without consuming selection. Matching values after reconnect do not revive an
old page. Known non-file tools ignore bank targets without work/RNG/trace
changes; unmodeled tasks reject explicitly. No file copying, placement, fake
selection highlight or access-log records are added. Those logs remain distinct
from purchase-account logs.

Checks:

- Full Dev build/install pass with pinned CMake 3.28.4. Thirteen focused CTests
  pass in 108.10 seconds: the new page, row projection, session/security rules,
  Password Task, market page, Internal Services/test machine, Tutorial replay,
  expanded map, message box and base/pseudo catalogs. The older test-machine
  check now requires Files/Close instead of its retired unavailable response.
- The new page contract runs twelve cases through real Links, welcome, UserID
  and menu input. It covers default/custom firewall, firewall-before-invalid-row,
  custom files.list denial, translated/pseudo text, sparse/duplicate rows,
  null/empty/zero banks, scrollbar thresholds and shrinking contents, changed
  FileIds, moved/consumed commands, retired/unmodeled tasks, reconnect epochs and
  page/modal/rule failures. Tool target checks purchase through the real market
  rule. Profile bytes and timestamps remain unchanged. The same contract passes
  ASAN/UBSAN with leak detection disabled in 34.20 seconds.
- Both installed macOS and Windows/Linux resource-layout tours pass all twelve
  cases on Intel macOS/Cocoa/Metal with dummy audio. English and pseudo page
  captures were inspected; pseudo glyph appearance is limited by the synthetic
  fallback font. Asset-free installed window/clean shutdown also passes. No
  Windows/Linux OS execution, hosted CI, physical input, listening or native
  runtime/raster comparison was performed. Existing CTest discovery and the
  configured installed-content CI step include the new contract.
- Sixteen en/en-xa remote.files entries and provenance cover display aliases,
  labels and size/level templates. Base/runtime v110, twelve providers and body
  6 are unchanged. The installed application/base/examples match build/source;
  gameplay digest remains
  ace28ad6c4a03913c45a72a36a9c7d190e76ccdb6ecda268234653c443b37274.
  Frozen v105..v109 load/open output and profile bytes/timestamps remain unchanged.
- Source HEAD/status/153 path hashes and all 16 retail archives remain unchanged.
  Ghidra identity/hash/revision were rechecked read-only; doctor retains only its
  known basename/path mismatch. Ruff, JSON/CI YAML, new documentation links,
  formatting and complete staged diff checks pass. No retail data/capture or
  personal profile is tracked.

T9a is complete locally for the supported test bank and checked target path.
Next: T9b File Copier recovery, selected Lua work and the shared C++ task/view,
then T9c placement and mission submission. T5b's missing Tutorial CPU row and
physical/listening check, chapters 2/3, L3/L4/M14 and both full plans remain open.

## T9b1 File Copier phase/work rule, 2026-11-11

Added the selected tasks.file-copier candidate rule through ContentSet::activate.
Lua owns bandwidth-capped required work, visible-only phase transitions and
source/disconnect/store/attachment outcomes. C++ supplies bounded facts and
validates event-specific hosts, source bindings and effect capabilities before
returning a candidate. This slice cannot change a bank or launch a task.

[Native recovery](docs/evidence/file-copier.md) proves source-slot retention and
late metadata cloning at destination targeting. It also records view recreation,
conditional last-target selection and the numeric instruction sequence. A
non-popping binary32 store leaves the live binary80 ratio intact; the rule keeps
that value. Required work may be zero and still consumes the first positive unit.
Exact zero-denominator progress conversion/rendering remains with T9b2.

- Developer build/install and twelve focused CTests pass in 45.50 seconds,
  covering copier/file-server, security, password tasks, CPU/registry, market,
  gameplay selection, records and Tutorial replay. After adding target-capability
  cases, the final copier contract passes again in 7.16 seconds. ASAN/UBSAN with
  leak detection disabled passes that contract in 15.96 seconds.
- The same driver passes against installed base content and the installed fast
  copy example. It checks 288 independent rational work vectors, including the
  7/3 case that distinguishes retained binary80 from a prematurely rounded ratio,
  zero/partial/huge work, hidden phases, source/disconnect order, delayed reset,
  default/custom results, cancellation, budgets and rejected provider outcomes.
  Errors discard candidates, retire the provider and never fall back to default.
- Installed asset-free Cocoa/Metal lifecycle and the existing bounced-tracker
  regression pass on Intel macOS with dummy audio. These runs do not exercise a
  File Copier window or real file copying. Linux/Windows OS execution, hosted CI,
  physical input, listening and native raster/runtime parity remain unverified.
- Base 0.111.0/runtime v111 add file-copier-v1 and thirteen selected game providers.
  Ten replacement examples install with matching exact pins. Body 6 and catalogs
  are unchanged. Installed gameplay digest is
  2819feef023d902dd3ea9d3b8e58abc58a9d93c12763b106741a78f2c0a786eb.
  Frozen v105..v110 load/open results and profile bytes/timestamps are unchanged;
  the existing pre-v108 zero-counter upgrade remains the only expected delta.
- Source HEAD/status/153 path hashes and sixteen retail archives remain unchanged.
  Native project/program/hash/revision were checked read-only. CI adds the
  installed copier driver; configured jobs have not run. Ruff, manifest JSON,
  CI YAML/embedded Python, Markdown links and staged whitespace checks pass.
  All 69 existing fixture/example diffs contain only current version-pin updates.
  No retail data or personal profile is tracked.

T9b1 is complete locally. Next: resolve the reported missing Tutorial CPU row,
then T9b2's session-owned task and C++ window, followed by placement and mission
effects. T5b physical/listening, chapters 2/3, L3/L4/M14 and both plans stay open.

## T5b rendered task-row investigation, 2026-11-11

The reported screenshot omits the Tutorial task beneath CPU usage. Fresh native
SvbCreateColumn/SvbUpdateInterface/Svb_column_draw reads confirm that the lesson
means the program list at 335,23, with allocation bars and priority arrows.
The current registry, synchronization and drawing code already implements it.

Extended tutorial-replay-contract to inspect one complete final-frame readback
for the task's white text and blue allocation. Coverage includes the replay flag
through two fresh Frontend instances, direct launch, Gateway Yes, custom Software
launch and the CPU lesson with Finance open. Retail mode now also exercises the
frontend replay path, using disposable profiles. Optional HE_TUTORIAL_CAPTURE
writes the same checked frame to an external BMP checkpoint.

- The targeted build and software-rendered CTest pass in 22.13 seconds. Existing
  default/custom tutorial, hint, priority, movement, lifetime and unchanged-profile
  checks remain in that contract.
- The driver passes with installed base/examples and both macOS and Windows/Linux
  retail resource layouts on Intel macOS/Cocoa/Metal with dummy audio. Inspected
  readbacks show Tutorial and both priority arrows beneath the meter, including
  the reported lesson with Finance open. These are shared frontend/controller
  checks, not physical input through the installed application window.
- No production behavior, pack API, saved state or catalog changed. App/base/
  examples under out/dev remain at the verified v111 checkpoint. Documentation
  links, changed-range formatting and staged whitespace checks pass. Captures
  and disposable profiles stay outside Git.

The missing-row failure is not reproduced, and its cause remains unknown. No
fix or native raster parity is claimed. Earlier window attachment attempts timed
out; physical walkthrough/listening, Windows/Linux OS execution and hosted CI
remain unverified. T5b stays open. Continue T9b2's File Copier task/window while
retaining this report; T9c/T10, chapters 2/3, L3/L4/M14 and both plans remain open.

## T9b2a completed task targets, 2026-11-11

Added native selected/last/completed target ownership to TaskRegistry. A checked
target records its selected live handle before clearing selection. Only that
origin remains eligible for conditional pickup while the registry is active.
Explicit selection/admission, dropping an already empty selection and retirement
prevent later pickup. CPU priority/work changes and unrelated removal preserve it.
Remote file targets and surviving Password Breaker targets now record completion
instead of manual deselection. Password target completion precedes durable
RNG/security/code publication, preserving existing failure cleanup.

[Fresh Ghidra evidence](docs/evidence/file-copier.md#t9b2a-last-target-ownership)
records TaskManager field/order semantics and the copier's conditional helper.
The native project/program, analyzed state, imported/disk hash and saved revision
match the reference. The known doctor basename/path mismatch remains; exact-path
MCP reads succeed. No native execution or annotations were performed.

- Full developer build/install passes. Seven focused CTests pass in 76.84 seconds:
  registry, Password Task, file-server page, Tutorial replay, Trace Tracker,
  session security and Desktop. Registry cases use both default and custom CPU
  providers and cover completed/manual drops, same/other-task selection,
  invalid/foreign/stale handles, launch, removal, self-removal and cancellation.
  Existing file-server/Password Task checks assert the completed origin.
- Registry, Password Task and file-server contracts pass ASAN/UBSAN in 47.14
  seconds with leak detection disabled. The registry driver also passes against
  installed base/example packs. The file-server driver passes all twelve cases
  with macOS retail resources on Intel macOS/Cocoa/Metal and dummy audio.
- Installed asset-free Cocoa/Metal window/shutdown passes. App, base and examples
  under out/dev match build/source. Frozen v110 load/open JSON and profile
  bytes/timestamps remain unchanged. Base/runtime v111, thirteen providers,
  body 6 and catalogs are unchanged; no selection host or save field was added.
- Original checkout HEAD/status/153 hashes remain unchanged. Documentation links,
  changed-range formatting and staged whitespace checks pass. No retail data,
  capture or personal profile is tracked. Linux/Windows execution, hosted CI,
  physical input, listening and native runtime/raster parity remain unverified.

T9b2a is complete locally. T9b2 remains in progress: next is T9b2b's runnable
File Copier task/window, including the remaining animation and zero-work
presentation recovery. No copier launch or file publication is enabled here.
T9c/T10, T5b's unreproduced missing-row report and physical/listening gates,
chapters 2/3, L3/L4/M14 and both full plans remain open.

## T9b2b runnable File Copier, 2026-11-11

Software / File Utilities now launches the installed copier and its C++ window.
An authorized file-server row binds the actual remote bank/memory slot, then
the selected Lua provider advances source/downloading/ready phases through the
shared CPU scheduler. C++ owns caption/progress/movement, close, hidden/recreated
view lifetime and conditional last-target pickup. The task keeps a source
reference, not an early cloned Data object. It stops at the destination prompt;
store/attach candidates remain explicitly unavailable without consuming the
ready task or publishing a file.

[Native evidence](docs/evidence/file-copier.md#t9b2b-runnable-task-and-c-window)
records fresh FileCopier/animation recovery, binary80 width calculation and
masked zero-work conversion. The window retains independent caption/game state
on recreation. Localized reveal uses whole graphemes and preserves an old shaped
caption during transition. Seven catalog keys have native use-site provenance.
Base/runtime v111, thirteen providers, Lua hosts and body 6 are unchanged.

Checks performed:

- Full Dev build/install pass using `uv run --no-project --with cmake==3.28.4`
  with `cmake --build --preset dev` and `cmake --install build/dev`. The installed
  app under out/dev matches the build; 92 base files, four declared license/
  provenance additions and 29 example files match their sources.
- Sixteen focused Dev checks pass across the suite and targeted reruns. The
  suite uses `ctest --preset dev --parallel 2 --output-on-failure -R
  'file-copier|file-server|software-launcher|task-registry|password-task|trace-tracker|tutorial-replay|hud-cpu|security|base-catalog|session-storage'`.
  It exposed a stale storage fixture calling supported body version 6 unknown;
  the same failure reproduced with the pre-slice installed probes. The fixture
  now tests the next version, and `-R '^session-storage-probe$'` passes in 50.18
  seconds. No storage behavior changed.
- The six affected task/view contracts pass ASAN/UBSAN in 157.14 seconds, using
  `ASAN_OPTIONS=detect_leaks=0`, `ctest --preset asan --parallel 2
  --output-on-failure -R
  '^(file-copier-task|file-server-page|software-launcher|task-registry|password-task|tutorial-replay)-contract$'`.
  The final file-server check also asserts white caption/CPU-row pixels in one
  full-frame readback, rather than only registered controls.
- The new task driver checks default/installed fast providers, replacement of a
  source slot, hidden/disconnected work, ready-phase source loss, stale view
  commands, selected-provider failures and reset during preparation. It checks
  native view recreation, source movement, zero-work signed rendering, 64
  independent rational width vectors, pseudo text, a partial translation,
  failed caption preflight and valid custom immediate completion/discard.
- Installed-content task checks pass with synthetic dummy/software and both
  macOS and Windows/Linux retail layouts on Intel macOS/Cocoa/Metal. The real
  Software/menu/file-row driver passes both layouts; raw copier readbacks are
  pixel-identical across those Metal layouts and contain the caption and both
  Tutorial/File_Copier CPU rows. These use synthetic input/disposable profiles,
  not physical walkthroughs. Installed asset-free dummy/software lifecycle passes.
- Frozen pre-slice v111 generation-12 load/open JSON matches, with profile bytes
  and mtimes unchanged. Installed selection retains digest
  `2819feef023d902dd3ea9d3b8e58abc58a9d93c12763b106741a78f2c0a786eb`
  and thirteen providers. Source HEAD/status/153 hashes and sixteen guarded
  retail files remain unchanged. Ruff, affected C++ formatting, catalog hashes,
  Markdown targets, CI YAML/embedded Python and staged whitespace checks pass.

T9b2 is complete locally through remote-download readiness. Next is **T9c:
gateway-memory targeting and late Data publication**, then T10 attachment/send.
Gateway-memory source selection and remote access logs remain unsupported.
Native process FPU mode/raster, physical input/listening, Linux/Windows execution
and hosted CI remain unverified. The missing Tutorial-row report stays with T5b;
this slice does not establish its cause. Chapters 2/3, L3 recurring gameplay,
L4/M14 and both full plans remain open.

## T9c1 checked bank placement and Memory targets, 2026-11-12

A ready File Copier can now store into gateway memory or an authorized remote
bank. Memory row releases select the absolute slot, including continuation
blocks when choosing a local source. The selected Lua rule still decides
store/reset; C++ clones current source metadata at destination targeting and
validates a copied destination before publication. Remote permission/firewall
ordering remains unchanged. Local targets do not borrow a remote grant.

SessionFileTarget now shares the checked commit path across both bank types and
offers a read-only proposed bank for C++ view preparation. Memory preflights its
new captions/glyphs and accepts the prepared page with the bank. File Server
preflights candidate rows and newly required scrollbar assets. Stale commands
cannot publish or consume another file/task; full/occupied/outside placement
retains readiness. Store enters phase 3, which can remain paused; the next visible
eligible Tick resets and conditionally reselects the tool. Copied metadata uses
existing body-6 storage and survives reload; running tasks remain transient.
[The native mapping](docs/evidence/file-copier.md#t9c1-bank-placement-2026-11-12)
records the recovered trigger/order and ownership adaptation.

Checks performed:

- Full Dev build and install pass with the pinned CMake 3.28.4 wrapper,
  `cmake --build --preset dev` and `cmake --install build/dev`. out/dev is refreshed.
- Fourteen focused Dev contracts pass in 153.63 seconds with
  `ctest --preset dev --parallel 2 --output-on-failure -R
  '^(file-copier(-task)?|file-server-(rows|page)|memory|software-launcher|task-registry|tutorial-replay|password-task|trace-tracker|session-files|session-record|session-security|world-security)-contract$'`.
  Copier, File Server and Memory pass ASAN/UBSAN in 161.38 seconds using
  `ASAN_OPTIONS=detect_leaks=0` and the asan preset. The final rendered-file
  assertion passes targeted File Server reruns in 34.16 seconds on Dev and
  69.20 seconds on ASAN/UBSAN.
- Default and fast-copy providers check late source replacement/all metadata,
  first fit, full/outside rejection, changed source/destination, competing and
  consumed commands, local-source work after disconnect, remote placement,
  failed copier/Memory presentation and save/reload without task revival.
  The real Software/File Server/Memory input path checks paused storage, reset,
  right-drop and Close. Final-frame pixels verify the stored filename after
  moving the following tool away from it.
- Installed-content task checks pass with synthetic dummy/software and both
  retail layouts on Intel macOS/Cocoa/Metal. The real click-path driver also
  passes both layouts with installed base content. An inspected readback shows
  Uplink test data in gateway memory while the remote source remains present.
  These use synthetic input and disposable profiles. Installed asset-free
  dummy/software lifecycle passes; no physical input or listening is claimed.
- Pre-slice v111 load/open JSON and profile hashes/mtimes remain unchanged.
  Gameplay digest remains
  `2819feef023d902dd3ea9d3b8e58abc58a9d93c12763b106741a78f2c0a786eb`.
  Base/runtime v111, thirteen providers, Lua hosts, catalogs and body 6 are
  unchanged. Source HEAD/status/153 hashes and sixteen retail files are unchanged.
  Formatting, documentation targets, installed bytes and staged diff checks pass.

T9c1's placement mechanism is complete locally. T9c's committed-file tutorial
observation remains a T11 requirement. Next is **T10a: owned Data attachments**,
then actual mail dispatch/mission evaluation and chapter-two progression.
Chapters 2/3, remote access logs, L3/L4/M14, T5b physical/listening and the
unreproduced missing Tutorial row remain open. No actual Linux/Windows execution,
hosted CI or native runtime/raster comparison ran here. Neither full plan closes.

## T10a copied Data attachment integration, 2026-11-12

Fresh Ghidra ToggleFileList/AttachFileClick recovery confirms the native sparse
file-array scan and first-current-raw-title match. The existing T7a2 C++ composer
already copies full FileData, including non-program files, into an owned draft.
T10a adds the missing integration proof instead of another attachment owner.
The actual File Copier download/store now continues through Mission Reply and
the File picker, preserving native recipient/subject and all attachment metadata.
Attaching leaves the bank/account/mission intact; deleting the gateway copy does
not invalidate the owned draft. Explicit save/load preserves its fields and Data.

- The expanded file-server-page-contract passes Dev in 69.02 seconds and
  ASAN/UBSAN in 153.94 seconds, with leak detection disabled. Both use the pinned
  CMake 3.28.4 wrapper and `ctest --preset PRESET --output-on-failure -R
  '^file-server-page-contract$'`. The three existing mail-files, mail-composer and
  mission-pane Dev contracts pass in 106.88 seconds, covering native duplicate/missing-title selection,
  UTF-8 editing, translations, prefill and preparation failures.
- The expanded click-path driver passes both retail resource layouts on Intel
  macOS/Cocoa/Metal against installed content. It uses synthetic input/disposable
  profiles. No physical input, listening, Windows/Linux execution or hosted CI
  is claimed. Production code and out/dev remain at the verified T9c1 runtime.
- No Lua host/provider, catalog, base/runtime v111 identity or body-6 field
  changes. Standalone draft persistence remains the documented extension to
  native Message serialization, which omits attached Data. Original checkout
  and retail resources remain read-only. Documentation targets and staged diff
  checks pass.

T10a is complete locally for the tutorial's picker path. Next is **T10b: actual
mail dispatch and selected Lua mission evaluation**. File Copier's direct Message
target and incoming attachments remain unsupported. T9c's chapter-two observation,
T11/T12/T13, T5b, L3/L4/M14 and both full plans remain open.

## T10b1 native mail dispatch and mission recovery, 2026-11-12

Recovered [the real Send-to-mission path](docs/evidence/mission-mail.md) in the
verified Linux Ghidra reference. Message::Send queues known-recipient mail;
Person::Update evaluates it later under the strict world-date gate. Mission
matching requires the contact and a complete description substring in the body,
not a particular subject. The test needs the exact attached title and encryption
zero. It does not validate the source, type, size or compression.

The test pays zero but still appends a bank log. Difficulty adds one Uplink score
point and promotes a fresh agent from Registered to Beginner. Completion mail
precedes promotion mail; Neuromancer and credit ratings stay unchanged. A later
duplicate has no mission left to award. Unknown recipients bounce immediately;
known contacts without a matching mission consume the mail silently. Native
queued attachments and the next-update date do not survive serialization.

Split T10b into recovered contract, selected candidates/claim identity, durable
dispatch/effects and C++ Send/installed acceptance. Architecture/content guidance
now records the missing queue/score/cursor fields and the localized-claim design
requirement. No API/schema, rule, production code, catalog or installed build
changes in this slice. Send remains unavailable.

- Fresh manager/MCP project, program, language/base, executable SHA-256 and saved
  revision checks identify the intended reference. Exact-path function reads,
  MissionCompleted disassembly, rating tables and setter/save cross-checks
  establish the recorded contract. Doctor retains its known basename/path
  mismatch; exact-path reads work. No native execution or Ghidra writes occurred.
- The original checkout is clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e;
  all 153 guarded source hashes match. No source import or retail asset changes.
- All 1,715 relative link targets in the changed documents resolve; staged
  whitespace/full-diff review passes. No
  build or runtime tests are needed for this documentation-only recovery; no
  new runtime, visual, audible, native or platform acceptance is claimed.

T10b1 is complete. Next is **T10b2: the selected mail/mission candidate and claim
contract**, followed by saved dispatch and real Send integration. T10b overall,
T9c's tutorial observation, chapters 2/3, T5b's unreproduced missing CPU row and
physical/listening acceptance, L3/L4/M14 and both full plans remain open.

## T10b2a selected file-mission acceptance, 2026-11-12

Added [FileMissionRule](src/game/file_mission.h) and selected
missions.file-copy under file-mission-v1. Lua owns recipient/body/title matching
and encrypted/missing/completed/unsupported outcomes. C++ validates mission/claim
identity, UTF-8 and full owned Data before invoking the selected provider.
MissionClaim captures description bytes with the mission ID; evaluation does
not retranslate them. The native ALL marker remains explicitly unsupported.
The authored replacement adds metadata restrictions through the same API.

The initial check exposed the sandbox's deliberate exclusion of string.find.
The rule now uses a bounded literal contains host; pattern functions remain
disabled. Unknown results, provider errors, budgets and cancellation retire the
instance without a fallback or mutation. Invalid caller inputs preserve a healthy
instance. There is no UI, reward, response or queue publication host.

Base 0.112.0/runtime v112 adds the fourteenth game provider and versions the new
binding. Catalogs, Lua/numeric patches, toolchains and body 6 remain unchanged.
Seventy-two existing fixture/example files only advance their exact base pins.
The example installs with the other packs, and hosted jobs are configured to run
the same candidate contract against installed content.

- Full Dev and targeted ASAN builds pass with CMake 3.28.4. The focused Dev
  command uses `ctest --preset dev --parallel 2 --output-on-failure -R
  '^file-mission-contract$|^file-copier-contract$|^behavior-selection$|^gameplay-pack-(contract|probe)$|^script-(program-contract|probe)$|^base-catalog-(contract|probe)$|^session-(opening|storage|record)-(contract|probe)$|^tutorial-(progression|replay)-contract$'`:
  **17/17 pass in 216.27 seconds**. The new contract passes Dev in 7.81 seconds
  and ASAN/UBSAN in 14.31 seconds, with leak detection disabled.
- `cmake --install build/dev` updates out/dev. The documented file-mission.py
  command passes against installed base/example/ICU. Installed selection resolves
  fourteen providers; its digest is
  aa77afec0916b5fcfcb3bb72f9bbe7a28aee1b3ce4e439689f31aa9432871b2f.
  Installed `--smoke-test` exits zero with dummy video/audio and software rendering.
- The frozen v111 generation-12 profile has identical inspection output under
  the new build; all four profile files retain their hashes and mtimes. Original
  checkout HEAD/status/153 hashes and both retail layouts' 16 archive sizes/hashes
  remain unchanged. New C++/Python formatting, Python lint, all 2,269 relative
  links in changed documents, workflow/embedded Python syntax and the complete
  staged diff are checked.

These are Intel macOS candidate/compatibility checks with synthetic data. No
physical input, listening, native execution/raster comparison, Linux/Windows
execution or hosted CI is claimed. This query does not satisfy L3. Composer
capture, legacy-draft conversion and serialized claims are not implemented;
current drafts still use body 6 and Send remains unavailable.

T10b2a is complete locally. Next is **T10b2b: selected mailbox routing, cadence
and payment/score/log/narrative candidates**, followed by saved dispatch and C++
Send. T10b overall, T9c's tutorial observation, chapters 2/3, T5b's missing-row
and physical/listening acceptance, L3/L4/M14 and both full plans remain open.

## T10b2b selected mail routing and result candidates, 2026-11-12

Added [MailRule](src/game/mail_rule.h) and selected world.mail. Lua owns exact
mailbox routing, score initialization, the live-list mission scan and payment/
rating/log/narrative candidates around the selected file evaluator. It preserves
zero-credit logs, signed half-payment truncation, completion-before-promotion
mail and the exact-Skilled information gate. Raw sender is separate from the
From caption; employer/rank references resolve at display time. Twenty-two
catalog keys and provenance map native wording and authored exceptions.

There is no second timer: the existing security owner already carries the shared
world-update gate. T10b3 must run recipient heads after computers under that
same cursor. Current input includes explicit payment/targetable facts; no caption
or file-origin guess supplies them. Unsupported branches discard earlier staged
effects; provider/formatter/limit failures return no partial result and no default
fallback. Overdraft fine generation, ALL and other mission families stay explicit
gaps. The first check exposed formatted lookup before its arguments existed;
reply recipes now validate after all typed values/references are staged.

Base 0.113.0/runtime v113 adds world-mail-v1 and the fifteenth game provider.
Seventy-three existing fixture/example files only advance their exact base pin.
Body 6, Lua/numeric patches and toolchain/dependency pins stay unchanged. The
training replacement changes mailboxes, payment, scores and response text through
the same public API. The installed-content job is configured for it; remote jobs
were not run.

- Full Dev and targeted ASAN builds pass with the pinned CMake 3.28.4 wrapper.
  Focused Dev CTest uses `--preset dev --parallel 2 --output-on-failure -R
  '^world-mail-contract$|^world-security-contract$|^file-mission-contract$|^file-copier-contract$|^behavior-selection$|^gameplay-pack-(contract|probe)$|^script-(program-contract|probe)$|^base-catalog-(contract|probe)$|^session-(opening|storage|record)-(contract|probe)$|^tutorial-(progression|replay)-contract$'`:
  **19/19 pass in 139.02 seconds**. The new contract passes Dev in 4.67 seconds
  and ASAN/UBSAN in 11.94 seconds with leak detection disabled. Defaults and custom
  changes, score tables, removal order, deferred translations, nested file-provider
  dispatch, capacities, overflow and failed-candidate preservation are checked.
- Installed through `cmake --install build/dev` to out/dev. The documented
  world_mail.py command passes against installed base/example/ICU, and the
  installed asset-free `--smoke-test` exits zero with dummy video/audio and
  software rendering. The fifteen-provider installed selection digest is
  cf714f5abd74492a394e1c7ca4725e606086bad12cdb0769ed4fcd24f42ccfcc.
- Frozen v111 generation-12 inspection is identical; four profile files retain
  their hashes and mtimes. Source HEAD/status/all 153 guarded hashes and both
  retail layouts' 16 archive sizes/hashes remain unchanged. New C++/Python
  formatting, Python lint, documentation links, catalog provenance, CI syntax and
  the complete staged diff are checked.

These are Intel macOS candidate/compatibility checks with synthetic inputs.
No original native execution, physical input, listening, raster comparison,
actual Linux/Windows execution or hosted CI is claimed. No queue, score, sender,
claim or text-recipe save fields are written; live publication and Send remain
unimplemented. This does not satisfy L3 or independently prove duplicate/save-
retry safety in the running game.

T10b2b is complete locally. Next is **T10b3: saved queues/facts/text and checked
publication under the shared world gate**, followed by C++ Send and the complete
chapter-two path. T10b/T11/T12/T13, T9c's tutorial observation, T5b's missing-row
and physical/listening acceptance, L3/L4/M14 and both full plans remain open.
