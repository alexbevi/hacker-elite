# Current automated platform checks

## Checkpoint, 2026-11-13

Source `01013515e4d4234ffb6b14c86becbe8b4cd7d5a5` passes the complete Dev
build and CTest suite on local Linux/GCC and Intel macOS/AppleClang. These are
local results, not hosted CI. The base remains 0.124.0, runtime contract v123,
18 stateless providers and record body 9.
L4b4b subsequently adds a catalog-backed Tutorial caption and verifies focused
checks on both platforms; see [the caption evidence](hud-cpu.md#tutorial-task-caption-localization-2026-11-13).
The complete-suite results below remain scoped to 0101351.

| Environment | Complete CTest | Scope |
| --- | --- | --- |
| Ubuntu 24.04.5 x86_64, GCC/G++ 12.4 | 177/177, 984.35 s | Two jobs, unprivileged ubuntu user, synthetic fixtures and configured dummy SDL backends. |
| Intel macOS 26.7.1, AppleClang | 177/177, 1333.65 s | Two jobs, current Dev binaries and synthetic fixtures. Physical input and audible output remain separate. |

Both runs include the three-chapter tutorial mechanics, default/custom rules,
recurring interest, session/process restarts, storage failures, localization and
callback lifetime contracts. Passing those contracts does not establish every
displayed frame or native executable parity. Subsequent installed X11 journeys
now cover localized onboarding/Desktop, all default chapters and custom mail;
see [the current ledger](../tutorial-acceptance.md). The initial suspected
rendering failure was an inspection error, as established below.

## Linux inputs and setup

The new SDK container has no bind mounts. Its source archive contains 1,175
files, all verified byte for byte against the committed archive. Eleven cached
dependency archives are verified and used through the normal pinned CMake
dependency declarations. This is not a fresh-download or byte-identical
system-package claim. The original ScummVM checkout is not a build dependency.

- Ubuntu image digest fe81560990fae86dc4743202b2cb4d3df98d0bcf949173cecef15ce1127ef852.
- Linux 7.0.14-linuxkit, Docker engine 29.9.2, GCC/G++ package
  12.4.0-2ubuntu1~24.04.1 and glibc 2.39-0ubuntu8.12.
- CMake 3.28.4, Ninja 1.13.2 and Python 3.12.3. Development packages follow
  the Linux CI list, with Xvfb, xdotool and DejaVu fonts for optional UI checks.
- SDL config enables X11, Wayland, ALSA and PulseAudio. This does not prove
  Wayland or physical audio execution.

Using the pinned tool directory in PATH, run from the archived source root:

```sh
CC=gcc-12 CXX=g++-12 cmake --preset dev
cmake --build --preset dev --parallel 2
ctest --preset dev --parallel 2 --output-on-failure
cmake --install build/dev --prefix /home/ubuntu/he-l4-install
```

The fresh run exposed interpreter discovery after early test registration.
Commit 0014c2a fixes the empty launchers; all 177 commands exist and all 153
Python drivers use the discovered interpreter. Commit 0101351 updates legacy
record and mission-ID fixtures to the current state contracts. The targeted four
fixtures pass on both platforms before the full runs. Production rules and
validation are unchanged.

## Storage recovery and installation

A host space shortage interrupted the first macOS full run and stopped Docker.
That macOS run is discarded as acceptance evidence. The earlier Linux suite had
passed 177/177 in 919.15 s, but recent SDK metadata was zero-filled after recovery.
The table above uses complete post-recovery reruns on both platforms.

Recovery removes generated test executables and temporary archives, preserving
application installs, sources, retail data and profiles. Source bytes are verified
again. A fresh install replaces the generated pre-recovery prefix; sync completes
before the files stream directly to the runtime container. No large intermediate
install archive is retained. Free host space is checked during subsequent work.

All 201 installed files match between the SDK prefix and the separate runtime
prefix by SHA-256. The installed shell passes --smoke-test from /tmp with dummy
video/software/audio. Its pack probe reports 18 selected base providers, runtime
v123 and gameplay SHA-256
0e54ea5804bab651882b16fc48d32f77250f4d9a10504e1134d25bc835d56de6.
These checks do not substitute for the real installed journey.

## Initial installed journey and rendering inspection

The current en-xa journey uses X11/software under Xvfb at 1024x768, generated
xdotool input, dummy audio and explicit DejaVuSans.ttf. Login, About, membership
and registration are reached through the application event loop with default
rules and disposable directories. Expanded labels and body paragraphs are
inspected in private captures. The registration draft has written no profile.

Initial visual inspection incorrectly reported disappearing static text at idle
or password focus. A raw-pixel audit disproves that diagnosis. All seven static
regions match the initial registration capture byte for byte in ten saved PNGs,
including the alleged failures and independent diagnostic runs:

| Region | Pixels with every RGB channel greater than 230 |
| --- | --- |
| Title, 80,60,350,25 | 694 |
| Subtitle, 80,80,350,20 | 359 |
| Body, 80,270,360,100 | 2,731 |
| Name label, 80,140,170,20 | 203 |
| Password label, 80,170,170,20 | 250 |
| Done, 270,400,100,20 | 90 |
| Return, 864,10,150,20 | 185 |

These counts accompany exact cropped RGB comparisons, rather than replacing
them. Separate software-buffer and X11 presented-window reads both retain 694
heading pixels. The unmodified installed executable also retains all 694 pixels
in 24 consecutive captures on each of two Xvfb servers, alternating Name hover
and an empty region with 120-ms delays. One server has MIT-SHM enabled; the other
disables it. Both comparison runs explicitly disable framebuffer acceleration.
Disabling it alone had appeared to fail under the same mistaken visual reading.

No production renderer, text-input, script or catalog change results. The cause
of the misleading tool-image appearance is not established. Diagnostic binaries
and retail captures remain outside Git. The separately supplied missing Tutorial
row remains unresolved; the registration inspection neither reproduces nor
explains it.

The initial journey subsequently completes through L4b4a..f: installed
onboarding/Desktop and all three default chapters with both asset layouts,
catalog changes/removal and a selected custom mail consequence with fresh
restoration. These run on Linux/X11 with generated input and dummy audio.
L4b/M14b5 and T13c/T5b retain their Cocoa/physical/IME/listening and missing-row
gates in [the current ledger](../tutorial-acceptance.md). Windows/MSVC, hosted CI
and Apple Silicon remain unverified. Keep both plans and progress records.
