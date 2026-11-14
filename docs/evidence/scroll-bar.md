# Shared scrollbar mechanism

M11b4a supplies a prepared C++ scrollbar and renderer for the next Links slice.
It does not remove the live list's filter/scroll threshold rejection.
[Eight reference paths](../source-revisions/2026-11-05-scroll-bar.json) identify
source revision 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The original checkout
and captured inventory remain unchanged.

## Native identity

Fresh read-only MCP calls identify project Uplink and exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, analyzed and idle
with 6710 functions. Program Information and the disk agree on SHA-256
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Decompilation reports saved revision 1792877132011:770c9b27:3, unsaved false.
Manager status/instances identify ready GUI PID 9614. Its open database files
under `/Users/alex/Uplink.rep` confirm `/Users/alex/Uplink.gpr`. Doctor retains
its basename/qualified-program mismatch; exact MCP metadata establishes the
responding program separately. No native execution or annotations occurred.

## Recovered contract

| Qualified Linux anchor | Findings |
| --- | --- |
| ScrollBox::CreateInterface 0x080b9370 | Three controls named scrollup/scrollbar/scrolldown plus the widget name. Arrow controls are 15x15. Track starts top+15 and has totalHeight-30 pixels. The six image names are up/down with normal, _h and _c suffixes. |
| DrawScrollBar 0x080b9fd0 | PanelBackgroundA/B track, ButtonNormalA/B thumb, then PanelBorder. Thumb height is trunc(trackHeight * window/count), capped at track height; top is trunc(index/count * trackHeight + top+15). The thumb can have zero height. |
| ScrollUp 0x080b92a0 / ScrollDown 0x080b9250 | One row per release, only within the valid range; notify only when a step is possible. No repeat timer or wheel policy appears in these handlers. |
| ClickScrollBar 0x080b9dd0 | Release above the thumb pages up by window, below pages down, clamped to the list. Exact bottom equality does not page. |
| MouseDownScrollBar 0x080b9d80 / GrabScrollBar 0x080b9b60 | Use ordinary press feedback and retain grab identity. There is no offset from the initial grab point. |
| UpdateGrabScroll 0x080b98c0 | When count>window, center the thumb on the current pointer using the full scrollbar height, clamp the fraction to 0..1, multiply by count and truncate, then cap at count-window and notify. Motion can continue outside the track. |
| SetCurrentIndex 0x080b92e0 / SetNumItems 0x080b9320 | Native raw index assignment dirties without notifying. Count assignment can clamp and notify; short counts can notify zero even when the prior index is already zero. |
| mousemove 0x08051490 / mouse 0x08051640 | Motion updates an active grab before other pointer work. Left release clears pressed/grab state before looking up and dispatching to the control under the release position. |
| LinksScreenInterface::CreateScrollBarAndFilter 0x0809eb90 | The live consumer creates the scrollbar at full-list count >= row capacity. At 768px: x650, top145, width15, total height495; track top160,height465. That integration remains M11b4b. |

UpdateGrabScroll disassembly uses integer loads and x87 arithmetic without the
binary32 stores suggested by its decompiled float temporaries. FISTP at
0x080b9939 and 0x080b998a runs with control-word AH=0x0c, truncating toward zero.
DrawScrollBar likewise uses x87 division/multiplication and FISTP at 0x080ba0fa
and 0x080ba113 under that mode. Standalone follows the source's long-double
convention and disables contraction for this file. The tested Intel toolchain has
64 mantissa bits. Other toolchains' long-double precision, boundary rounding and
native GL pixels are unverified; ordinary contract checks do not prove bit parity.

## Source adapters and ownership

The standalone [ScrollBar](../../src/ui/scroll_bar.h) borrows one ButtonManager,
retains six immutable shared images and uses weak callbacks with scoped retirement.
It has no second registry, global mouse cache, capture service, timer or game state.
The caller supplies already selected tooltip strings; this component introduces
no display prose or catalog fallback. Internal control identities are separate.

Public setIndex clamps and notifies even at an unchanged index, matching the
ScummVM adapter rather than native's raw setter. setNumItems retains a valid index
and notifies only if it exceeds max(0,count-window), also matching the source.
Arrow handlers do not notify at a limit. Empty/short lists use a full-track thumb,
avoiding native zero-count division. Large window/count ratios clamp before integer
conversion, and page arithmetic avoids signed overflow. Supported geometry is
width15, height31..16384, positive window and signed-coordinate bounds without overflow.
These are explicit engine integrity contracts, not additional recovered game rules.

The owner calls event before shared ButtonManager dispatch. The observer converts
its own SDL event copy; it never dispatches controls itself. Matching left release
ends the grab before the release-position callback, including a sibling control.
Right/foreign-window releases do not. Matching focus loss ends a grab as a platform
adaptation. Invalid motion coordinates reject before index mutation. Retired or
replaced registrations cannot act. Programmatic track activation without a known
pointer does nothing instead of consulting global mouse state.

Callbacks retain their dispatch handle and owner state while calling out, including
when the callback deletes the widget or press feedback retires it. Cancel removes
only owned controls and preserves replacements with reused names. A callback error
propagates after the index change, matching the source mutation order; the widget
does not claim to roll back a caller's work. Constructor failures preserve foreign
controls and shared interaction. The caller can compose bar/view preparation with
the existing ButtonManager::Replacement for publication of a complete page.

[ScrollBarView](../../src/ui/scroll_bar.h) copies image bytes into SDL textures,
uses existing opposed-corner gradients and paints only the widget. It restores
clip, draw blend and draw color. Arrow press takes priority over hover. Zero-height
thumbs skip texture drawing. It cannot draw another widget's state.

This is a UI mechanism in C++. Filtering decisions, strings, row selection and
live view publication remain with the next Links/content slice. No Lua exports,
features, scripts, catalogs, save fields or schemas change. Base 0.46.0/runtime v46
and resolved gameplay identity remain unchanged.

## Verification boundary

[Authored checks](../../tests/scroll_bar.cpp) exercise native bounds/ratios,
release paging and exact edge, drag/clamp, scaled coordinate copies, focus/window/
button routing, empty/short/large lists, invalid inputs, six image states, pixel
palettes/border, caller renderer state, conflicting registrations, callback errors
and callback/press-time destruction. Software and Cocoa/Metal runs are recorded
separately in [historical slice log](../STATUS.md#historical-checks), alongside unchanged-content restore.
No retail assets, fonts, native execution or personal profiles are required.

Live long Links/filtering, other list types, keyboard/wheel/repeat policies, native
interactive/GL parity, other platforms and allocation/GPU fault injection remain
outside this slice. CI configuration does not establish a remote platform pass.


M11b4b2 retains callbacks in a prepared shared cell. Notifications preserve the
callable's mutable state and can keep it alive through self-retirement without a
copy allocation. Numeric/count/grab behavior and callback-error propagation after
index publication are unchanged. The live Links consumer suppresses its own
notification body while committing prepared row/list state. The authored widget
checks cover retained callable state alongside the existing retirement/error cases.
