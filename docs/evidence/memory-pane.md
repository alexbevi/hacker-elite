# Memory inspection

Historical M12a3 API. [L1d9](cpp-memory-pane.md) replaces the Lua controller
with C++ and preserves the native/source contracts below.

M12a3 adds the read-only local Memory pane. The
[source comparison](../source-revisions/2026-11-06-memory-pane.json) records the
memory/local/Desktop, session and drawing inputs. Later mail/mission/autosave
changes in consulted source files are excluded.

## Native reference

Read-only recovery on 2026-11-06 used `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, 6710 functions.
Fresh metadata and decompilation identify saved revision 1792877132011:770c9b27:3,
unsaved false. Disk SHA-256 is
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Manager status/instances and PID 9614's open Uplink.rep files identify the project.
Doctor retains its basename/qualified-path mismatch; exact-path MCP queries work.
No native execution or annotations were performed.

| Qualified anchor | Recovered contract |
| --- | --- |
| HUDInterface::MemoryClick 0x0806c3f0 | Repeated selection runs local none; otherwise screen 6. |
| LocalInterface::RunScreen 0x08079ad0 | Retires the old local pane, changes selection and creates memory. Selecting none plays close.wav. Memory does not close the expanded map. |
| MemoryInterface::Create 0x0807ac30 | Creates title/capacity, ten-pixel rows and a scrollbar using retained baseoffset. |
| MemoryInterface::Update 0x0807a720 | Updates capacity text; native scrollbar count/row invalidation follows changes in NumDataFiles. |
| MemoryInterface::ScrollChange 0x0807a990 / Remove 0x0807aad0 | Changes baseoffset and dirties visible rows; removal retires only pane/scroll controls, retaining presentation globals. |
| MemoryInterface::MemoryBlockDraw 0x0807b2a0 | Slot number, type gradient, grouped outline and first-block title/version. Out-of-capacity rows are blank except slot capacity*5. |
| MemoryInterface::MemoryBlockHighlight 0x0807afa0 | Sets currentprogramindex from the hovered slot, or -1; outlines its visible group. Leaving the pane does not clear the group. |
| MemoryInterface::MemoryBlockClick 0x0807af10 | Passes bank, button identity and absolute slot to TaskManager::SetProgramTarget. |
| MemoryInterface::TitleClick 0x0807b8b0 | Selects local none. |
| DataBank::GetDataIndex 0x081125c0 / GetData 0x08112640 | Invalid/out-of-bank slots return -1/null. Adjacent slots determine actual group boundaries. |
| TaskManager::SetProgramTarget 0x080dbce0 | Calls the task only when one is waiting for a target; no file operation otherwise. |

At 1024x768 the source adapter has panel 725,187,296,533; title
728,190,289,15; capacity 728,210,289,15; 48 rows at 733,237,264,10 with ten-pixel
steps. The scrollbar is 1002,237,15,480. Zero-based slot numbers use at least three
digits and baseline row y+9. Bars start at x+30. Empty starts at .3,.3,.5; native
data type 1 uses .2,.8,.2, program type 2 uses .8,.2,.2, and other types .4,.4,.4.
Right colour is .3,.3,.8, or .6,.6,.8 for the directly highlighted row. Alpha is
.85. White group outlines use the same alpha, with top/bottom only at the actual
first/last slot. A continuation scrolled into view has neither a new top edge nor
a repeated caption. Native special task highlighting is outside this adapter.

First-block titles use white alpha .85 at x+30/y+8, with program versions at
right-23/y+8 formatted v%1.1f. The source model contains only SessionSoftware,
so all installed items use the program branch. Titles remain saved UTF-8 labels;
there is no reconstructed native file-type/item catalog. Source version values up
to 1000 remain supported, beyond the native five-byte version buffer's assertion
boundary. The recovered capacity*5 caption is preserved in a catalog.

## Standalone and pack mapping

[MemoryPane](../../src/ui/memory_pane.h) activates selected
org.hackerelite.base:desktop.memory through ContentSet. Lua reads a bounded
inventory snapshot, maps slots to file groups, chooses styles and first/last
boundaries, supplies catalog IDs/typed arguments and requests highlight/close.
C++ owns geometry, validation, atomic presentation, scroll controls and SDL
textures. [The pack API](../CONTENT_PACKS.md#implemented-m12a3-memory-inspection)
defines the extension independently of the native function layout.

The pane uses the existing local replacement transaction. Failed preparation
preserves the old pane. Desktop retains offset/hover state between panes and
clears it with Desktop; native globals live more broadly. Remote, expanded map,
layout overlay and pending dialler remain independent. Map expansion/layout
entry retires memory. Close routes through selected navigation and publishes one
quarter-gain close cue after success. Row releases have no task action here.

Running updates compare capacity and all source-model inventory fields before
refreshing. Scroll input also refreshes from the current model. This follows the
source adapter's live capacity clamping, beyond native NumDataFiles-only dirty
tracking. Polling suspends during game pause; scrollbar observation and hover
remain live. Release/focus-loss observations still end a grab beneath a modal
dialog. Refresh prepares every row and caption before publishing, rolls back
offset/thumb on failure and cancels the provider without fallback. Hover/close
intents publish only after a successful typed return. Poll failures start dialogs
on the current UI update time. No transient state is saved.

Cached RGBA bars preserve the source's .125-pixel interpolation phase and byte
alpha 217. Shared ImageTexture/TextRenderer/RemoteTextPainter accept per-draw
opacity, resetting modulation on every draw. Caption rendering reuses glyph
caches; it does not add a second font backend. English uses native baselines;
translated/custom text uses measured shaped layout and fit checks. Arbitrary
translations are not promised to fit the fixed panel.

Two exact MessageFormat number styles are added: ungrouped integers with a
minimum three digits and fixed one-decimal, half-even numbers. The
[official ICU skeleton reference](https://unicode-org.github.io/icu/userguide/format_parse/numbers/skeletons.html)
defines their syntax. Base 0.50.0/runtime v50 version the new hosts/formatter
contract without saved fields or wire changes. Translation-only changes preserve
gameplay identity. [Provenance](../../packs/org.hackerelite.base/provenance/memory-pane.json)
lists the ten catalog IDs and source/native adapters.

## Checks and limits

[Synthetic contracts](../../tests/memory.cpp) check live entry/close, geometry,
grouped outlines, caption alpha/baselines, scroll continuation/state restoration,
pause/clamping, rollback, custom palettes/suppression, translation, bounded maximum
inventory, cancellation and stale controls. The frontend driver traverses the
pane. Formatter checks cover padding, non-truncation, half-even rounding and a
decimal-comma locale. [PROGRESS.md](../../PROGRESS.md) records exact commands and
installed-content checks. These do not establish native pixel/audio parity,
task targeting, arbitrary file types, original save import or untested platforms.
