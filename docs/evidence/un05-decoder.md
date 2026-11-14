# M10a device-free UN05 decoding

The observable result is owned UN05 input converted to bounded stereo PCM,
with explicit replacement failure, rewind and backend teardown. The application
still has no audio device or playback integration.

## Native and source contract

Read-only Ghidra checks on 2026-11-04 verified project `/Users/alex/Uplink.gpr`
through the live project, metadata/options, analysis status and decompilation.
The open program is `/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base
`0x08048000`, 6,710 functions, analyzed and idle. Imported and fresh on-disk
SHA-256 both equal
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The saved revision is `1792877132011:770c9b27:3`, with no unsaved changes. The
manager process/project handles confirmed Uplink.rep. Manager doctor reports a
basename-versus-qualified-program-path mismatch; live MCP checks supplied the
exact program identity. No annotations or native runtime state were changed.

- `SgPlayMod` at `0x08173630`, when initialized, calls `SgStopMod` before
  `Mix_LoadMUS`. Only a successful load applies `musicVol` and calls
  `Mix_PlayMusic(currentmod, -1)`.
- `SgStopMod` at `0x081735c0`, when initialized with a current module, halts,
  frees and clears that module. A failed replacement leaves old music stopped.

These reads prove native order and ownership. They do not establish native
sample output, gain mapping, all tracker effects or callback/device timing.
Infinite outer playback and volume are deferred policy/playback contracts.

The [dated source record](../source-revisions/2026-11-04-un05-decoder.json)
compares audio.cpp/.h, the shared UniversalTracker backend and source music tests
at clean source HEAD `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`. The original
inventory remains immutable. The shared backend uses MikMod's no-sound driver,
64 maximum voices, soft music/noise reduction, signed-16 output and one global
player. Existing tests reject bad headers/streams but provide no authored valid
UN05 fixture. No ScummVM parser, mixer or Common compatibility layer is copied.

## Selected mechanism

[MikMod's official release page](https://mikmod.sourceforge.net/) lists 3.3.16,
released 2026-10-28. Its source archive SHA-256 is
`7b24e41468b0dfe7fae1104ae6a0d7c52e04a65e1851b268c7074e4d06685a53`.
The release's [CMake configuration](https://github.com/sezero/mikmod/blob/libmikmod-3.3.16/libmikmod/CMakeLists.txt)
and [UNI loader](https://github.com/sezero/mikmod/blob/libmikmod-3.3.16/libmikmod/loaders/load_uni.c)
support the chosen static build and legacy UN05 format. This validates the
planned backend without selecting a second tracker library.

[The build recipe](../../cmake/MikMod.cmake) disables device/file drivers,
depackers, threads, SIMD, shared output and the high-quality mixer. Only `drv_nos`
and `load_uni` are registered, once per process. Registrations survive exit.
Windows consumers receive `MIKMOD_STATIC`; C11 is already a project requirement.
Generated local config.h confirms no physical/file driver or pthread enable.
Upstream install rules are excluded. Shared and macOS bundle installs retain
AUTHORS, COPYING.LESSER and [local notices](../../LICENSES/MikMod-NOTICES.txt).

Two hash-checked [source edits](../../cmake/patches/MikMod3316.cmake) are required:

- Reset normal-mixer noise history at play start. The exact rewind test failed
  without this reset, even after full library exit/reinitialization. This is a
  deliberate deterministic restart contract, not a claim about native DSP reset.
- Multiply signed 8-bit samples by 256 during 16-bit conversion. The original
  negative left shift fails UBSan; the product preserves every representable result.

Unexpected source or patched bytes reject configuration. Upstream source notices
remain intact. No sanitizer suppression is added.

`Un05Decoder` accepts 4 bytes through 32 MiB with the UN05 signature, owns the
bytes, validates loaded geometry and produces native-endian signed-16 stereo.
Rates are 8,000..65,535 Hz, matching the library's 16-bit rate field. Reads require
whole frames, at most 16,384 per call. They clear valid output and include any
silent end tail in the returned block. Subsequent reads return zero frames.
One process-wide owner is enforced; a second constructor rejects without touching
active state. Calls remain confined to one thread. Rewind reloads retained input
and resets the mixer. Replacement frees/stops first, including on invalid input.
The decoder uses single-pass module playback; outer repeat/playlist policy is later.

These byte/block caps are not a total decoded-heap budget or an untrusted-content
sandbox. General tracker formats, arbitrary malformed-file fuzzing, exact EOF
sample count and bit-identical output across different platforms are unverified.

## Verification boundary

The public [Python fixture](../../tests/un05.py) authors a one-note UN05 module
with original triangle/square sample bytes. It supplies no retail bytes. The
[C++ contract](../../tests/un05.cpp) checks nonzero PCM, exclusive ownership,
repeated construction/destruction, exact rewind/replacement, block partitioning,
finite end/restart, failed/truncated/oversized replacement and invalid reads.
The Python driver independently verifies little-endian PCM, metadata, size and
SHA-256, fresh-process repeatability, protected input and output failure behavior.
CTest halts on ASan/UBSan findings. Installed CI uses the same fixture/driver.

Optional local retail checks use Linux `music.dat` SHA-256
`a46188ce35fa865ea44eeb259c237c1ed8524a2c39e945cbdd8d1ab72dccb038`.
All six members decoded 96,000 stereo frames at 48 kHz with nonzero output and
source-recorded channel/pattern/instrument/sample counts. Dev and ASan/UBSan
PCM match. [Member and PCM hashes](un05-retail-prefixes.json) record the exact
prefixes. The archive remains unchanged; extracted modules/PCM stay outside Git.
Only two-second prefixes were checked, not complete songs, listening or a native
SDL_mixer capture. macOS/Windows resource variants were not rechecked here.

Local build/test/install results and exact commands are in [historical slice log](../STATUS.md#historical-checks).
Linux/GCC, Windows/MSVC and macOS CI are configured, not remotely executed by this
slice. Intel macOS is the only locally tested platform. No SDL audio device,
effect/voice pool, playlist, gain/mute, Lua host operation, pack behavior, catalog
or saved-state schema is introduced. Base 0.31.0/runtime v31 and gameplay identity
remain unchanged. Next is a bounded WAV/effects mechanism before device playback
and selected playlist policy. Earlier flow audio remains pending M10 acceptance.
