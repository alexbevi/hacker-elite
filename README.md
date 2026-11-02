# Hacker Elite

A standalone C++ reimplementation of Uplink for Linux, Windows and macOS,
grounded in the original executable through Ghidra. Game rules will move into
scripts, with display text in separately localizable string tables.

The first standalone shell opens a resizable window and exits on window-close
or application-quit events. It needs no retail assets. A separate asset probe
reads individual archives or a selected retail dataset. Game systems, Lua and
content packs remain planned. The migration starts from the ScummVM Uplink
implementation, including its pending work. Original game data is not included.

## Build requirements

Use CMake 3.28 or newer and a C++20 compiler. The configured compiler floors
are GCC 12, Clang/AppleClang 15 and MSVC 19.36, available in Visual Studio 2022
17.6. Ninja presets require Ninja 1.11 or newer. The Windows preset uses the
Visual Studio generator and does not need Ninja. CI pins CMake 3.28.4 and Ninja
1.13.2. These are project requirements; the compiler/OS coverage actually checked
is recorded in [PROGRESS.md](PROGRESS.md). Tests also require Python 3.10+
with its standard `zipfile`/`zlib` modules; use `-DBUILD_TESTING=OFF` for a build
without tests. Python is not needed to run either executable.

- On macOS, install Xcode or its Command Line Tools. The deployment target is
  macOS 13.0; the default build uses the host CPU architecture.
- On Windows, install Visual Studio 2022 with Desktop development with C++ and
  a Windows SDK. Use the `windows` preset below from PowerShell. Ninja presets
  also work from an x64 Native Tools command prompt.
- On Linux, install the compiler, CMake, Ninja, `pkg-config` and development
  packages for your display backend. The Ubuntu 24.04 CI job lists its X11 and
  Wayland packages in [build.yml](.github/workflows/build.yml). See SDL's
  [Linux build dependencies](https://github.com/libsdl-org/SDL/blob/release-3.4.18/docs/README-linux.md)
  for other distributions or additional backends.

## Configure, build and run

For Linux and macOS:

```sh
cmake --preset dev
cmake --build --preset dev --parallel
ctest --preset dev
cmake --install build/dev
```

The installed executable is `out/dev/bin/hacker-elite` on Linux and
`out/dev/hacker-elite.app/Contents/MacOS/hacker-elite` on macOS. Run that path
directly; macOS also supports opening `out/dev/hacker-elite.app` in Finder.
Close the window or quit the application to exit.

For Windows:

```powershell
cmake --preset windows
cmake --build --preset windows --parallel
ctest --preset windows
cmake --install build/windows --config Debug
& .\out\windows\bin\hacker-elite.exe
```

`release` selects an optimized Ninja build under `build/release`, installed to
`out/release`. `asan` enables AddressSanitizer and UndefinedBehaviorSanitizer on
the application, archive reader, probe and miniz with GCC/Clang, under
`build/asan` and `out/asan`. Use the matching configure/build/test preset and install directory for each. For a
Visual Studio Release build, pass `--config Release` to build/install and
`-C Release` to CTest instead of using the Debug build/test presets.
Sanitizer builds need the compiler's sanitizer runtime and are for development.

Configure downloads SDL 3.4.18 and miniz 3.1.2 release archives and verifies
the SHA-256 pins in [SDL.cmake](cmake/SDL.cmake) and
[Miniz.cmake](cmake/Miniz.cmake). Both libraries are built statically; no system
library fallback is selected. Build products, downloaded sources and installation
trees stay under ignored `build/` and `out/` directories. After both dependencies have been
populated in a build directory, reconfigure it without network access using:

```sh
cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON
```

A clean build directory needs the initial downloads. When a slice adds a new
dependency, configure once with `-DFETCHCONTENT_FULLY_DISCONNECTED=OFF`. Preserve
the populated dependency directory for offline rebuilds. Use `CMakeUserPresets.json` for local
compiler/SDK choices; keep it untracked. If configuring through a temporary
Python environment, select a persistent test interpreter with
`-DPython3_EXECUTABLE=/absolute/path/to/python3`.

## Lifecycle checks and installation

`--smoke-test` creates the window and renderer, presents a frame, then queues a
window-close request through the normal event loop. CTest runs this mode with
SDL's dummy video/software renderer and a ten-second timeout. This checks
startup, event handling and teardown without needing a display server or assets.
It does not establish native visual or game behavior parity.

Run the installed executable from a directory outside the checkout to check its
independence. Pass `--smoke-test` for a bounded lifecycle check, or omit it to
inspect the native window. Installation includes the application and project/SDL
license notices. The probe and its miniz/project notices install under `bin/`
and `share/licenses/hacker-elite/` on all platforms. macOS installs an `.app`;
other platforms install into `bin/`.
The MSVC runtime is linked statically. System display/graphics libraries remain
platform requirements. Signing, notarization and release installers are later
delivery work.

[CI](.github/workflows/build.yml) configures Ubuntu 24.04/GCC 12,
Windows Server 2022/MSVC and macOS 15/AppleClang jobs. Each builds, runs the
headless lifecycle and synthetic archive tests, installs, then checks both
installed executables from the runner's temporary directory. These jobs are configured; their results must be recorded
after execution. See [PROGRESS.md](PROGRESS.md) for local results.

## Probe one archive

After building, read a member without starting the application:

```sh
build/dev/hacker-elite-probe /path/to/Uplink/data.dat data/agentaliases.txt
# Installed form, including on macOS:
out/dev/bin/hacker-elite-probe /path/to/Uplink/data.dat data/agentaliases.txt
```

Windows uses `build/windows/Debug/hacker-elite-probe.exe` or the installed
`out/windows/bin/hacker-elite-probe.exe`. Output is `bytes=<count>` and
`crc32=<eight hexadecimal digits>`. Exit codes are 0 for success, 1 for read
errors and 2 for incorrect arguments. The tool opens archives read-only and
does not extract files. Use your own retail installation; none is distributed.

The reader accepts plain ZIP and `REDSHIRT\0`-wrapped ZIP, stored/deflated
members, ASCII case-insensitive names and either slash direction. The earliest
physical duplicate wins. Reads validate CRC; unsupported encryption, malformed
archives and missing members report errors. Limits are 256 MiB per archive and
64 MiB per expanded member. Image decoding and content packs remain later work.
See the [archive evidence and differences](docs/evidence/archive-reader.md).

Read through the ordered dataset and loose-file index with an explicit asset
variant, regardless of the OS running the probe:

```sh
out/dev/bin/hacker-elite-probe --dataset windows-linux /path/to/Uplink data/agentaliases.txt
out/dev/bin/hacker-elite-probe --dataset macos /path/to/Uplink/Resources data/agentaliases.txt
```

`windows-linux` requires data, graphics, loading, sounds, music, fonts, patch,
patch2 and patch3 `.dat` files, in that order. `macos` requires only the six base
archives. Extra archives, including `world.dat`, are not mounted. Earlier
archives win duplicate members. An indexed loose file wins over every archive,
including when it is empty. A corrupt selected member or failed loose read
reports an error instead of trying lower-priority data.

Loose paths and archive filenames use ASCII case folding and either slash
form. The index includes root files and up to three nested directories. It skips
links below the selected root and rejects ambiguous normalized paths. Loose
contents are read anew; discovering added paths requires reload. The API clears
its mounts on a failed reload. See the
[mount contract and native differences](docs/evidence/resource-mounts.md).

`ctest --preset dev` runs nine single-archive scenarios, ten dataset scenarios
and a C++ reload/lifetime check through the public API. Filesystem-dependent
cases skip explicitly when their required filenames or symlink privileges are
unavailable. No test requires retail files. Sanitizers include miniz and the
reader but exclude SDL sources; use the `asan` preset for those checks.

## Working documents

| Document | Purpose |
| --- | --- |
| [AGENTS.md](AGENTS.md) | Reusable working agreement, verification and automatic local commits. |
| [ARCHITECTURE.md](ARCHITECTURE.md) | Standalone libraries, layout, ownership, toolchains, scripting and localization decisions. |
| [Content packs](docs/CONTENT_PACKS.md) | Evolving default/custom pack contract, script APIs, replacement, catalogs and save compatibility. |
| [UPLINK-ARCHITECTURE.md](UPLINK-ARCHITECTURE.md) | Copied native findings and ScummVM behavior/source mappings, updated as migration lands. |
| [PLAN.md](PLAN.md) | Migration stages and acceptance conditions. |
| [PROGRESS.md](PROGRESS.md) | Current checkpoint, completed work, checks and next slice. |
| [Migration source](docs/migration-source.md) | Source revision, pending work, provenance and known gaps. |
| [Kickoff prompt](docs/migration-kickoff.md) | Original M1 shell request; use PROGRESS.md to resume subsequent slices. |

The source reference is currently the sibling `/Users/alex/Workspace/scummvm-uplink`
checkout. Its code links and optional Ghidra workflow links need that local
workspace; the standalone build will not. The
[source manifest](docs/source-manifest.json) identifies the inspected bytes.

## Iterating

Ask for one slice at a time, or explicitly name a larger scope. Each slice
includes implementation, relevant documentation and tests where they establish
a useful contract. Successful slices are committed locally with short
Conventional Commit messages. Read `PROGRESS.md` to resume without repeating
completed work. After migration acceptance, move lasting findings into the
architecture/evidence docs and remove the temporary plan and progress files.

Repository skills are available at
[ghidra-uplink](.agents/skills/ghidra-uplink/SKILL.md) and
[migration-slice](.agents/skills/migration-slice/SKILL.md). Agents that do not
discover local skills can read those files directly through `AGENTS.md`.

## License and inputs

The project uses GPL-3.0-or-later. See [COPYING](COPYING) and [NOTICE](NOTICE).
Retain upstream notices when importing code. Retail executables, archives,
fonts, music and personal saves stay outside the repository. Ghidra supports
development and evidence gathering; it is not a runtime dependency.
