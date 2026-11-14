# M10b WAV decoding and effect voices

The device-free sound probe decodes complete retail PCM WAVs to owned s16 PCM.
EffectVoices adds immutable cached PCM and independent one-shot cursors in a
shared 15-voice pool. The app still has no audio playback. This slice does not
connect clicks, dialling or notifications to sound, mix voices or apply gain.

## Native and source evidence

Read-only Ghidra checks on 2026-11-04 verified the live Uplink project and program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000, 6,710 functions,
analyzed and idle. Program Information's executable SHA-256 and fresh on-disk
hash both equal `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Manager status/instances and PID 9614's Uplink.rep handles identify
`/Users/alex/Uplink.gpr`. Doctor reports the known basename/qualified-program
mismatch; explicit MCP project/metadata/options/analysis and function reads
supply the program identity. The decompiled revision is
`1792877132011:770c9b27:3`, with no unsaved changes. No Ghidra mutation or native
runtime execution occurred.

- `SgInitialise` at 0x081737a0 initializes audio, opens 22,050-Hz signed-16
  little-endian stereo with a 512-frame buffer, allocates 16 channels and reserves
  one. These are native settings, not a tested standalone device configuration.
- `SgPlaySound` at 0x08173680 does nothing before initialization. A missing cache
  key defaults to the filename. A cache miss loads via SDL_RWFromFile and
  Mix_LoadWAV_RW; load failure returns without playback. Successful data is cached.
  A null cached entry is removed and playback returns.
  It sets Mix_VolumeChunk to 32/128 and calls Mix_PlayChannelTimed with channel -1,
  loops 0 and ticks -1. The bool argument is unused. The implementation requests
  an available channel; exact SDL_mixer allocation behavior is not recovered here.
- `SgShutdown` at 0x08173770, when initialized, stops music, halts all effect
  channels and closes audio. Standalone device shutdown remains later work.

The [source comparison](../source-revisions/2026-11-04-wav-effects.json) checks
engine audio.cpp/.h and sounds.h at clean source HEAD
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`. The source validates a replacement
before publication, stops voices retaining only that previous buffer, shares
fifteen voices across all effect keys, skips full/missing playback and gives
streams separate cursors. Its tests cover these source contracts as well as
quarter gain, device readiness, music separation and live UI sound triggers.
Only decoding/cache/voice contracts migrate here. The source retains encoded
WAV bytes and decodes per play; standalone caches decoded immutable PCM, closer
to the native Mix_Chunk boundary. No ScummVM parser, mixer or test framework is copied.

## Format, bounds and ownership

The pinned SDL 3.4.18 supplies [SDL_LoadWAV_IO](https://wiki.libsdl.org/SDL3/SDL_LoadWAV_IO)
and [SDL_ConvertAudioSamples](https://wiki.libsdl.org/SDL3/SDL_ConvertAudioSamples).
The loader closes its borrowed-memory IO object on both success and failure;
returned buffers are released with SDL_free through RAII. Conversion runs once
on the whole decoded sample, as the official API requires for continuous output.
No sample-rate conversion occurs here. Future streamed conversion must use
SDL_AudioStream rather than converting blocks independently.

SDL's [WAV truncation default](https://wiki.libsdl.org/SDL3/SDL_HINT_WAVE_TRUNCATION)
accepts some partial files. A bounded admission check rejects incomplete RIFF
containers before the loader allocates PCM, without changing process-global
hints. It checks exact RIFF length, chunk bounds/padding, at most 1,024 chunks,
one fmt and data chunk, PCM format 1, mono/stereo, 8/16 bits, 8,000..96,000 Hz,
byte rate, block alignment and nonempty whole frames. Unknown bounded metadata
chunks are skipped. SDL still owns decoding and sample conversion.

Input is at most 8 MiB. Uncompressed 8/16-bit admission limits owned s16 output
to at most 16 MiB. Compressed, float, extensible, 24/32-bit and RF64 WAVs are
explicitly unsupported. This is a project input contract; native generic format
support is not claimed. Samples preserve source rate/channel count and use
native-endian signed-16 internally. The sound probe serializes portable s16le.
Returned PCM remains valid after the input span expires. Decode failures preserve
an existing output file because decoding finishes before opening the destination.

EffectVoices owns the cache and voice references. A successful load stops only
voices using the replaced entry; malformed or over-budget input changes neither
cache nor active cursors. Independent keys stay independent even for identical
PCM. Cache growth cannot invalidate a voice. The cache allows 256 keys of at
most 1,024 bytes and 64 MiB retained PCM. These are standalone resource limits,
not native constants. Decode/replacement may temporarily allocate beyond the
retained-cache budget. Allocation/resource limits are not a sandbox guarantee.

Each play takes the first free slot. Missing/full returns no handle; no voice
stealing occurs. Handles are scoped to their owner and include a generation,
so stale stop/read cannot affect a reused slot. Reads clear valid output, require
whole frames and at most 16,384 frames, and return only available frames. Unused
output after EOF is zeroed. Natural completion releases the voice.
Stop-all and destruction release effect owners without any music owner access.
Calls are confined to one thread. No callback/device or wall-clock advance exists.
PCM is read at unity gain; native quarter gain and mute/volume are deferred.

## Checks and limits

The [synthetic driver](../../tests/effect_voices.py) authors unsigned-8 mono,
signed-16 mono and signed-16 stereo with odd padded metadata. Python checks
exact PCM values/geometry/hash independently. Public checks reject malformed,
truncated, unsupported, partial-frame and oversized WAVs and preserve input or
previous output on failure. The [C++ contract](../../tests/effect_voices.cpp)
checks source lifetime, independent positions, selective/failed replacement,
cache growth, 15-voice exhaustion/reuse, stale handles, whole-frame EOF and
repeated teardown. It also fills the entry and PCM budgets and replaces an
existing key at those boundaries. CTest halts on ASan/UBSan errors. The project
wrapper and MikMod are instrumented; SDL retains its existing normal build flags.

Optional local retail comparison used Linux sounds.dat SHA-256
`99cc6b65ac4bda8f2215b9c2576a1f259714b3a1cab792791dbbbdde3ae6ae54`.
Python zipfile extracted its 48 WAV members outside Git. Python wave read each
PCM payload; unsigned 8-bit converted by `(value - 128) * 256`, and signed-16
little-endian bytes were retained. All 48 probe outputs matched these full
reference buffers byte for byte, with equal channels, rates and frame counts.
Observed files are mono 8/16-bit at 11,025, 22,050 or 22,255 Hz. This includes
all eighteen preloaded source effects. The archive remains unchanged. No retail
bytes or captures are tracked. Other retail variants were not checked here.

[historical slice log](../STATUS.md#historical-checks) records exact build/test/install checks. Linux,
Windows and macOS CI include this synthetic contract and installed probe, but
remote runs were not executed. Local Intel macOS checks do not establish other
platforms, audible output, native device/resampler/mixing parity, callback timing,
source live sound triggers or full M10 acceptance. No new dependency, Lua host
call, behavior/catalog, persisted state or gameplay identity is introduced.
Native/source quarter gain, enabled state and sound requests must map to selected
pack policy with validated host operations during integration. Next is M10c
SDL device/mixing ownership, before policy/UI integration and audible acceptance.
