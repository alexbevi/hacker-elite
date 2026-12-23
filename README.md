# Hacker Elite

Hacker Elite is a work-in-progress reimplementation of Uplink for Linux,
Windows and macOS. Bring your own retail game data.

You can onboard an agent, play all three tutorial chapters, take supported jobs
for payment and resume progress from standalone saves. Campaign branches, LAN
routes and some tools are still partial. Original Uplink save import and IRC
are permanently out of scope. See the [capability audit](AUDIT.md),
[open acceptance](docs/STATUS.md) and [intentional changes](ENHANCEMENTS.md).

## Build and run

Use CMake 3.28+ and a C++20 compiler (GCC 12+, Clang or AppleClang 15+, or
MSVC 19.36+). The Ninja presets use Ninja 1.11+. Tests are enabled by default
and require Python 3.10+ at configure time. Set `-DBUILD_TESTING=OFF` to build
without tests.

CMake downloads pinned dependencies on the first configure. See
[dependency and build decisions](ARCHITECTURE.md#build-and-dependencies).

Put your retail Uplink data files in `game-data/` under the checkout. Run the
commands below from the checkout root. The application looks for `game-data/`
relative to the working directory and stores profiles, quicksaves and preferences
in SDL's application user-data directory. The retail data layout is independent
of the host OS. See [resource mounts](docs/evidence/resource-mounts.md).

### macOS and Linux

On macOS, install Xcode or the Command Line Tools. The deployment target is
macOS 13.0 or later. On Linux, install `pkg-config` and the development packages
for your display and audio backends. See the
[Ubuntu package list](.github/workflows/build.yml).

```sh
cmake --preset dev
cmake --build --preset dev --target hacker-elite
./hacker-elite
```

The checkout launcher runs the executable from `build/dev`. To install it
with the developer probes, build all targets and install:

```sh
cmake --build --preset dev
cmake --install build/dev
```

The installed executable is `out/dev/hacker-elite.app/Contents/MacOS/hacker-elite`
on macOS and `out/dev/bin/hacker-elite` on Linux. Launch it from the checkout root
to use the same `game-data/` directory.

### Windows

Install Visual Studio 2022 17.6+ with **Desktop development with C++** and a
Windows SDK. The `windows` preset uses the Visual Studio generator for x64.

```powershell
cmake --preset windows
cmake --build --preset windows --config Debug
cmake --install build/windows --config Debug
& .\out\windows\bin\hacker-elite.exe
```

### Launch options

Run the executable with `--help` for asset paths, profile overrides, pack
selection and smoke testing. With the checkout launcher, for example:

```sh
./hacker-elite --help
./hacker-elite -vv --debug graphics,sound 2>debug.log
```

To iterate on Help, News or the Software Market, [launch with an editable pack](docs/TESTING.md#edit-a-source-pack-without-rebuilding)
and press **F5** in the open screen.

See the [logging guide](docs/DEBUG_LOGGING.md) for component names and levels.

## Contribute

Use a separate worktree and build directory for each slice. Verify the change
locally on macOS, then commit, integrate and push it to the configured upstream.
Follow the [working agreement](AGENTS.md) and
[development-slice workflow](.agents/skills/development-slice/SKILL.md).

- Select focused checks in [TESTING.md](docs/TESTING.md).
- Find C++ and Lua ownership in [ARCHITECTURE.md](ARCHITECTURE.md) and
  [the runtime inventory](docs/runtime-inventory.md).
- Find native behavior in the [Uplink contract index](UPLINK-ARCHITECTURE.md#native-contract-index).
- Start with the [content pack guide](docs/CONTENT_PACKS.md) for rules, catalogs
  and modding.

Licensed under GPL-3.0-or-later. See [COPYING](COPYING) and [NOTICE](NOTICE).
