# Hacker Elite

A standalone C++20 reimplementation of Uplink for Linux, Windows and macOS.
Ghidra establishes native behavior; selected Lua providers implement game rules,
and C++ owns UI/UX flow, mechanisms and validated state publication. Display text
uses external catalogs. Only English ships with the project.

Standalone onboarding and all three tutorial chapters are implemented. Remaining
input, audio and interactive acceptance checks are tracked in
[development status](docs/STATUS.md), alongside future game features. This is
still a partial reimplementation, not a complete Uplink replacement.

Hacker Elite supports its own saves. It will never import original Uplink saves
or support IRC. See the [capability audit](AUDIT.md) for the full scope.

See [Enhancements](ENHANCEMENTS.md) for intentional changes from the original game.

## Build

Requirements: CMake 3.28+, a C++20 compiler (GCC 12+, Clang/AppleClang 15+ or
MSVC 19.36+/Visual Studio 2022 17.6+), and Ninja 1.11+ for Ninja presets.
Tests require Python 3.10+ with standard `zipfile`/`zlib`; use
`-DBUILD_TESTING=OFF` when configuring without tests. Python is not a runtime
dependency. macOS needs Xcode or Command Line Tools and targets macOS 13.0+.

```sh
cmake --preset dev
cmake --build --preset dev --target hacker-elite
./hacker-elite
```

The checkout launcher runs `build/dev`, so rebuilding updates what it launches.
For a complete developer installation, build the installed probes as well:

```sh
cmake --build --preset dev
cmake --install build/dev
```

Installed paths are `out/dev/hacker-elite.app/Contents/MacOS/hacker-elite` on
macOS and `out/dev/bin/hacker-elite` on Linux. Build all targets with
`cmake --build --preset dev` when you need the developer probes as well.

For Windows, install Visual Studio's Desktop development with C++ and a Windows
SDK. The shared preset uses the Visual Studio generator, without Ninja:

```powershell
cmake --preset windows
cmake --build --preset windows --config Debug
cmake --install build/windows --config Debug
& .\out\windows\bin\hacker-elite.exe
```

Linux needs `pkg-config` and development packages for its display/audio backends;
the configured Ubuntu package list is in [build.yml](.github/workflows/build.yml).
SDL can configure with only dummy/disk audio when backend headers are missing;
inspect its configure summary. See the pinned release's
[Linux guidance](https://github.com/libsdl-org/SDL/blob/release-3.4.18/docs/README-linux.md).

`release` and `asan` use their own `build/` and `out/` subdirectories. `asan`
enables AddressSanitizer/UndefinedBehaviorSanitizer on supported GCC/Clang builds.
Use untracked `CMakeUserPresets.json` for local compiler/SDK choices.

Dependencies are source/hash-pinned in [cmake/](cmake/): SDL 3.4.18, miniz 3.1.2,
libtiff 4.7.2, FreeType 2.15.0, HarfBuzz 15.0.0, nlohmann/json 3.12.0, ICU4C 79.1,
Lua 5.5.1, PicoSHA2 1.0.1, libmikmod 3.3.16 and Berkeley SoftFloat 3e. Configure
downloads them initially; a populated build supports offline reconfiguration:

```sh
cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON
```

Set that option back to `OFF` when populating a new dependency. Builds need
neither an external engine checkout nor Ghidra. Pins do not imply byte-identical builds
across SDKs and machines. Dependency choices and numeric patches are documented
in [ARCHITECTURE.md](ARCHITECTURE.md).

## Run

Put legally obtained retail archives in `./game-data`, relative to the current
working directory, then run `./hacker-elite` or the installed executable without
arguments. Missing data produces a native error dialog; **OK** exits.
Retail data is not bundled. Resource layout (`windows-linux` or `macos`) is
independent of the host OS. ICU and the base pack are found beside the executable;
saves, retired profiles and settings use SDL's application user-data directory.

```sh
./hacker-elite
./hacker-elite -vv --debug graphics,sound
```

Gateway Setup **Yes** and Software **Other** launch the Tutorial.
Gameplay facts persist; transient tool/tutorial tasks do not restore.
Running programs appear beneath CPU usage; their arrows adjust CPU shares.

Use `--play` before optional login settings such as `--locale`, `--pack`,
`--profiles`, `--retired-profiles`, or `--preferences`.
For explicit data/ICU/pack locations, use the development `--login` mode shown
by `--help`. `--smoke-test` presents and closes the app for automated checks;
used alone, it checks the asset-free window lifecycle. Use disposable
profile/preferences directories for acceptance work. Asset and text inspection
use the separate developer probes in `tools/`.

Debug logging is off by default. `-v` through `-vvvvv` select cumulative
levels 1–5. `--debug` alone enables all components at level 1, while a
comma-separated list filters components. Output goes to stderr with aligned
component names. Error reports start with `error: ` after the component name.
Use `2>debug.log` to capture it. See [debug logging](docs/DEBUG_LOGGING.md) for
the registry, logging policy and shared Lua support.

## Develop and verify

Use a separate worktree for each coding task:

```sh
git worktree add -b codex/TASK ../hacker-elite-TASK HEAD
cd ../hacker-elite-TASK
```

Configure/build there with the same presets. Each task owns its build directory;
integrate verified commits after checking the main checkout. Work independently
under [the cross-thread policy](AGENTS.md#work-in-slices); shared repository work
does not require messages between sessions. Keep retail data and personal
profiles outside task commits.

Ninja/Makefile builds use `ccache` when installed. Clang and GCC worktrees using
the same preset can reuse C and C++ objects through the shared cache. Use the
real checkout path and keep the build at the same relative location in each
worktree, such as `build/dev`. Run `cmake --preset dev` to reconfigure an existing
build. The first build may need to repopulate the cache.
Compare `ccache --show-stats` before and after a build to check reuse.

Debug source paths are relative to the build directory. Start the debugger from
that directory for source lookup. Explicit compiler launchers take precedence.
Configure with `-DHACKER_ELITE_COMPILER_CACHE=OFF` to disable automatic selection.

Read [AGENTS.md](AGENTS.md) and use the
[development-slice workflow](.agents/skills/development-slice/SKILL.md): one
observable result, relevant docs and useful checks, then a local Conventional
Commit. [Ghidra recovery](.agents/skills/ghidra-uplink/SKILL.md) precedes changes
to native behavior. Keep game decisions in Lua and UI flow in C++.

Select checks by changed contract using [TESTING.md](docs/TESTING.md). For example:

```sh
cmake --preset dev
python3 tools/check.py --list session-record-contract
python3 tools/check.py session-record-contract
```

The helper derives required executable targets from CMake/CTest, builds only
those targets and runs the exact named tests with their registered properties.
`--list --json` also shows commands; `--build-dir` selects another build owned by
this checkout. Multi-config builds require `--config`. Existing `check-startup`,
`check-catalog` and `check-record` presets remain available. Unfiltered
`ctest --preset dev` runs the complete registered suite and needs all its targets.

During development, run only local macOS checks. Windows/Linux execution, test
containers/VMs, other architectures and hosted CI require an explicit request.
[CI](.github/workflows/build.yml) remains configured for Linux/GCC,
Windows/MSVC and macOS/AppleClang; configuration is not evidence of execution.
[Status](docs/STATUS.md) links actual revision-scoped results and open checks.

Resource, catalog, message, text/shaping, script/pack, date/session/storage and
audio probes are defined in [CMakeLists.txt](CMakeLists.txt). Their usage is in
[tools/](tools/), with synthetic invocation examples in the owning tests. Build
only the probe or contract target needed for the issue.

## Reference

| Document | Purpose |
| --- | --- |
| [STATUS](docs/STATUS.md) | Open acceptance, development priorities and historical check locations. |
| [Game audit](AUDIT.md) / [missions plan](docs/MISSIONS_PLAN.md) | Game capabilities and current mission-development work. |
| [ARCHITECTURE](ARCHITECTURE.md) | Dependencies, build decisions, structure and runtime ownership. |
| [UPLINK-ARCHITECTURE](UPLINK-ARCHITECTURE.md) | Reference binary identity and a native-contract index. |
| [Script boundary](docs/script-boundary.md) | Lua/C++ ownership and recurring gameplay acceptance. |
| [Runtime inventory](docs/runtime-inventory.md) | Selected rule IDs, owning code and focused checks. |
| [Content packs](docs/CONTENT_PACKS.md) | Topic index for manifests, replacement, script APIs, catalogs and saves. |
| [Native evidence](docs/evidence/README.md) | Focused recovery records and deliberate adaptations. |

GPL-3.0-or-later; see [COPYING](COPYING) and [NOTICE](NOTICE). Installed runtime
content includes scripts, English catalogs and license notices, excluding tests,
recovery records, retail executables/assets and personal saves. Signing,
notarization and release installers remain future delivery work.
