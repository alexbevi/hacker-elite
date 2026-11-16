# Linux/GCC build and installed runtime

M14b1, 2026-11-06. Local x86_64 Linux execution extends the macOS results;
this is not a hosted CI result or retail/native playthrough.

## Environment and inputs

- Ubuntu 24.04.5 LTS, glibc 2.39-0ubuntu8.9, GCC/G++ 12.4.0 from
  12.4.0-2ubuntu1~24.04.1, Python 3.12.3.
- CMake 3.28.4 and Ninja 1.13.2 from a Python virtual environment.
- Docker Desktop 4.95.0, engine 29.8.2, Linux 7.0.14-linuxkit, x86_64.
  The VM has 12 CPUs and about 8 GiB RAM; build/test parallelism is two.
- Ubuntu image digest
  `sha256:fe81560990fae86dc4743202b2cb4d3df98d0bcf949173cecef15ce1127ef852`.
  Ubuntu package repositories remain external inputs; this does not promise
  byte-identical future toolchains.
- Source archive at b027084 plus this slice's build/include changes. All 616
  tracked build, implementation, test and content input hashes match the working
  checkout. No external engine checkout, Ghidra, retail files or personal profiles are
  present in the Linux build.

The [CI package list](../../.github/workflows/build.yml) supplies X11/Wayland,
ALSA/PulseAudio and Xvfb. Audio headers are libasound2-dev 1.2.11-1ubuntu0.3 and
libpulse-dev 1:16.1+dfsg1-2ubuntu10.1. The pinned SDL 3.4.18
[Linux guidance](https://github.com/libsdl-org/SDL/blob/release-3.4.18/docs/README-linux.md)
was rechecked. SDL's resulting summary lists x11/wayland dynamic backends and
alsa/pulseaudio dynamic audio, alongside dummy/offscreen/disk drivers.
Those system display/audio libraries are not bundled by the install rules.

One acquisition exception: lua.org timed out and its stalled downloader was
canceled. The existing Lua 5.5.1 archive was copied into FetchContent's download
cache after verifying pinned SHA-256
1c4b4068d67061f2a2231ad2b5422e77acea1487ea9890f6320af614f4373dce.
The other dependency archives downloaded in Linux. Source/hash/patch checks
remain enabled; this is not evidence of fresh Lua acquisition.

## Build fixes

MikMod's configuration finds `srandom`, but its player calls `random` under strict
C11. glibc hides the declaration and GCC rejects the implicit call. The Linux
target now privately requests `_DEFAULT_SOURCE`, retaining C11 and the upstream
warning checks. No source patch or dependency pin changes. glibc documents this
selection in its [feature-test macro guide](https://sourceware.org/glibc/manual/latest/html_node/Feature-Test-Macros.html).
The Links test also gains its required `<algorithm>` header.

Without audio development headers, the initial SDL configuration succeeded with
only disk/dummy audio. CI/setup now include ALSA/PulseAudio headers. The full CI
job allows 60 minutes and runs two contracts at a time; individual timeouts remain.
A five-minute Xvfb step adds the installed X11 window/help paths and the existing
help frame/cancellation contract. No new test harness or game policy is added.

## Commands and results

From the archived project root, using the virtual environment's tools:

```sh
python3 -m venv /opt/he-tools
/opt/he-tools/bin/pip install cmake==3.28.4 ninja==1.13.2
export PATH="/opt/he-tools/bin:$PATH"
CC=gcc-12 CXX=g++-12 cmake --preset dev
cmake --build --preset dev --parallel 2
ctest --preset dev --parallel 2 --output-on-failure
cmake --install build/dev --prefix '/tmp/hacker élite M14b Linux install'
```

Package/virtual-environment setup and the initial build ran as root. Before
tests/install, /work ownership transferred to ubuntu; those commands used
`docker exec --user ubuntu` with HOME=/home/ubuntu.

The full Debug build passes after the fixes. All **139/139 CTest entries pass**
in one run, 399.74 seconds. Tests and installed applications run as the
unprivileged ubuntu user, so POSIX permission-denial branches are exercised.
CTest selects dummy video/software rendering and dummy audio. Existing contracts
cover selected rules, storage failures/restart, lifetime/cancellation, resource
decoding, text/localization and dummy-device mixing; they do not prove gameplay
or native raster/audio parity.

The complete installed-content Python block from the CI workflow also passes,
executed from /tmp with installed ICU/base content and dummy/software/audio.
The executed block matches the current workflow after resolving its dev preset.
`cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON` succeeds afterward;
the subsequent `cmake --build --preset dev --parallel 2` reports no work.

All 18 installed executables match their built bytes. All 174 installed files
match the install manifest. Base/example pack files, ICU data, both NOTICE copies
and all 21 project/dependency notices match their source bytes.

The installed window closes cleanly on X11 through Xvfb. The existing help driver
passes 3 tests, including base/custom/pseudo paths and rejected providers. The
help frame/cancellation contract reports `Video: x11; renderer: software` and
passes with installed ICU/base content. These are the commands in the new CI step.

A separate clean Ubuntu container receives only installed files and authored
runtime fixtures. It has no Python, CMake, compiler or source tree. From /tmp,
the installed shell and base/custom/pseudo/custom-pseudo login-help-exit runs pass
with dummy/software/audio. Explicit profile, retired-profile and settings
directories are created before launch, as those APIs require. ldd lists only
the system loader, glibc, libm, libstdc++ and libgcc_s for the application.

## Cross-platform saves

Installed Linux and macOS v58 pack probes agree on gameplay digest
32c69c6b7b91b3c8437a33a55f837450ed7b378c3f48a6017ebabb0551116905.
Using the authored [session fixture](../../tests/session_creation.py), seed
12345 and the same checkpoint/mask, both installed writers produce identical
generation-1 record bytes. Linux loads the macOS record without byte/mtime
changes. Linux then writes generation 2, which macOS loads without changes;
macOS writes generation 3, which Linux loads. Checkpoint bytes remain unchanged.
Generation-1 SHA-256 is
33d66b29538392d1a469c1a25208c664359d3a56da91c2edef06bc2233c43194.
This checks the supported engine-created state, not original retail saves.

Base 0.58.0, runtime v58, Lua patches, catalogs and save schemas stay fixed.
Wayland/GPU execution, physical input/IME/audio, retail/native comparison,
other Linux distributions/architectures and minimum-version combinations remain
unverified. Hosted CI and Windows/MSVC execution still need actual results.
