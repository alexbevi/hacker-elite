# Owned Name/Code caption animation

M7a2a supplies the field-animation mechanism needed before roster selection.
The next slice connects rows and selected Lua policy. This slice adds no roster
trigger, profile I/O, default PASSWORD rule or hardcoded selection pace in C++.

## Native evidence

Read-only queries verified `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
`x86:LE:32:default`, gcc, base `0x08048000`, 6,710 analyzed functions and SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` had no unsaved changes. Manager
status/instances responded; doctor retains its basename/path mismatch. Exact-path
MCP queries succeeded. No Ghidra mutation was made.

| Native anchor | Address | Recovered contract |
| --- | --- | --- |
| `LoginInterface::UserNameClick` | `0x080ea9a0` | Registers Name from row caption and Code PASSWORD; does not force field focus or immediately assign captions. |
| `EclRegisterCaptionChange` overloads | `0x08178710`, `0x08178780` | Explicit duration delegates to animation; default duration is byte count times 50 ms. |
| `EclRegisterAnimation` | `0x08178450` | Copies target, replaces pending caption work, clamps zero duration to 1 ms and stores a float rate. |
| `EclUpdateAllAnimations` | `0x08178a20` | Updates prefixes, completes full targets and removes finished work. Empty targets have zero rate and never assign captions. Disabled animation completes without reveal. |
| `textbutton_keypress` | `0x08054280` | Edits the current caption without cancelling pending animations. |
| `Button::SetCaption` | `0x08177280` | Replaces owned bytes without removing animations. |
| `LoginInterface::ProceedClick` | `0x080eaf30` | Copies the current Name before changing screens; does not finish its reveal or read Code. |

Disassembly at `0x08178cd0..0x08178cfc` confirms the float current clock and
rate product, with x87 truncation mode before FISTP. The existing CaptionReveal
mechanism is reused. At the tested epoch, 50-ms pacing leaves the first prefix
empty at elapsed 50 ms and exposes its first character at 51 ms. Full completion
uses the duration boundary. This preserves the existing recovered numeric model;
integer-millisecond clocks and grapheme-safe Unicode remain explicit adaptations.

[Source review](../source-revisions/2026-11-03-field-captions.json) compares login,
manager and animation inputs with the initial inventory. The generic ScummVM
animation queue, movement and completion callbacks are not imported. The active
input session owns field preparation/rendering; CaptionReveal owns timing/text.

## Standalone mechanism

[LoginInput](../../src/ui/login_input.h) now accepts `animateFields(name, code,
millisecondsPerGrapheme, now)` and returns a unique FieldCaptions guard. Both full
targets, durations, glyph coverage and field registration validate before any
pending request is replaced. Failed construction preserves values and older work.
Pace is explicit, 0..2147483647 ms per grapheme, and each duration must fit that
range. Zero duration becomes 1 ms through CaptionReveal.

The guard owns shared animation state; input holds a weak reference. Replacement
cancels the old state. Guard cancellation/destruction stops its own work without
changing visible values, and cannot cancel a newer request. Input destruction
cancels its current request even if a guard survives. Removed field identities
cancel their own reveal rather than following a replacement control with the
same ID. Other field work continues independently.

Scheduling preserves current values/focus until update. The event loop updates
captions after queued input and before the next frame. Input's animation wake
includes pending captions even without editable focus. Each active nonempty
target writes the current prefix on every update, so typed edits are visible
until the next update replaces them. Proceed snapshots that live value. Finished
or cancelled targets stop overwriting later edits. Empty targets never write,
even when the user changes the live field while their minimum-duration request
is pending. No completion callback is exposed.

Both changed prefixes prepare before either value/caption is published. Late
layout/preparation failure cancels the pair and uses existing catalog-owned input
rejection feedback, preserving the previous visible values. No entered text is
logged. Rendering still uses the shared clipped field editor, with one Code
asterisk per grapheme. Name and Code can finish at different times.

Unicode extensions reveal whole graphemes rather than partial legacy bytes.
New requests discard pending IME composition; an update overwriting the composed
field also clears preedit. Neither operation forces a focus change. Candidate
placement uses the next draw's synchronized field data. This is an explicit IME
extension to native byte input, not recovered native composition behavior.

## Content boundary

This is C++ timing, field validation and ownership mechanism. M7a2b will bind
selected roster policy through ContentSet and a staged host request. The default
Lua provider will choose Name, PASSWORD and pace 50, using the same public API as
custom providers. It must publish field work only after a successful invocation;
it must retain the returned guard and cancel its context on screen replacement.
No second active selection rule is added here.

There are no new Lua exports/host features, catalog entries, pack/runtime
versions, dependencies or saved schema. Current default/custom help, Exit and
navigation remain unchanged. Existing `ui.input.rejected.title`/`.body` own the
failure text; technical diagnostics are not interpolated into it.

## Checks and limits

[The field contract](../../tests/field_captions.cpp) checks native prefix boundaries,
no initial focus/value change, live typing and Proceed snapshots, independent
completion, zero/empty/disabled behavior, replacement/cancellation, rejected-pair
rollback, stale/dead owners, removed/recreated controls, IME cancellation and
combining-grapheme Code masks. Actual SDL windows render partial/full Name and
compare masked Code pixels. [historical slice log](../STATUS.md#historical-checks) records executed
presets, installed-data checks and regressions.

These are controlled clocks and queued SDL data, not OS input injection or native
interactive parity. Roster rendering/selection, legacy filename decoding, profile
load/retirement, original byte-limit assertions, faster-animation settings and
complete language/font coverage remain outside this slice.
