# Launcher input prerequisite

M12c1 separates native current-control identity from visible highlight. The
software menu's delayed version check needs this distinction. The menus, their
selected policy and task-launch boundary remain M12c2.

## Native reference

Read-only recovery on 2026-11-06 used `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, 6710 functions.
Imported executable options and the disk SHA-256 agree on
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Manager status/instances and PID 9614's open Uplink.rep files identify the project.
Doctor retains its basename/qualified-program mismatch; exact-path MCP reads
work. Reads retain saved revision 1792877132011:770c9b27:3, unsaved false. No
annotations or native execution were performed.

| Native anchor | Contract |
| --- | --- |
| button_highlight 0x080538b0 / getcurrentbutton 0x080521a0 | Hover highlights, updates tooltip and copies the control name. Lookup resolves that name through EclGetButton each time. |
| passivemouse 0x08051150 | Blank motion clears visible highlight/tooltip without clearing the name. A registered passive control dispatches its null move callback and leaves feedback alone. |
| EclRegisterButton 0x08179710 / EclGetButtonAtCoord 0x08177820 | Newest registration goes first; lookup uses inclusive right/bottom edges and does not require a callback. |
| mouse 0x08051640 | Blank left release closes an open software menu. Release over a registered control, including a passive one, dispatches that control instead. |
| SWInterface::SoftwareHighlight 0x0807fef0 / Update 0x0807fda0 | A different program starts a timer; after strictly more than 1000 ms the live current-name lookup must still identify that row. The check is one-shot. |
| LinksScreenInterface::LinkMouseMove 0x080a0360 / ShowLinkMouseMove 0x080a0510 | Validated link hover delegates to button_highlight; display hover updates its tooltip first. |
| WorldMapInterface::ConnectMouseMove 0x08086de0 / CreateWorldMapInterface_Large 0x08083520 / ProgramLayoutEnginePartial 0x08083dc0 | Eligible connect, large-map and location controls use shared hover; native location registrations use button_highlight. |
| HUDInterface::EmailHighlight 0x0806c530 / MissionHighlight 0x0806bd30 | Read the live message/mission, set its tooltip and call button_highlight. |
| MemoryInterface::MemoryBlockHighlight 0x0807afa0 / PhoneDialler::UpdateDisplay 0x0807cc60 | Direct EclHighlightButton feedback does not write currentbuttonname. |

SoftwareHighlight instructions 0x0807ff99..0x0807ffaf set x87 truncation,
FISTP the accurate time and restore the control word. M12c2 must preserve that
timer conversion, strict deadline, retained name and live registration check.
The full category/program/version grouping and selection recovery remains
separate from this input implementation.

## Standalone mapping

[ButtonManager](../../src/ui/button_manager.h) adds hover(button, now),
getCurrentButton and findAt. Default move and validated map/link/notification
callbacks use hover. Direct highlight and keyboard selection remain independent.
No generic pointer cache or platform mouse polling is added.

Blank motion clears visible feedback while retaining the name. Passive motion
preserves both. Removing the named registration makes lookup null; registering
the same name later makes lookup resolve the new control. Stale hover cannot
overwrite a newer registration. The existing replacement transaction preserves
the name across rollback and Retain commit. Explicit screen reset and clear
discard it, matching the source adapter rather than claiming native EclReset
clears the application-owned name.

findAt exposes the same reverse-registration, inclusive query used by dispatch.
It includes passive, zero-size and negative-origin controls and uses wide edge
arithmetic. Calling it does not dispatch or change pointer, press, hover or
tooltip state. The future launcher can observe blank releases through this query
while the shared manager still owns normal dispatch once.

[Source comparison](../source-revisions/2026-11-06-launcher-input.json) records
the inspected manager/callback/launcher inputs at clean source revision
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. Original notices remain in the adapted
manager. No ScummVM framework, later mail reader or task subsystem is imported.

There are no Lua hosts, rules, strings or persistent fields in this slice.
Base 0.51.0/runtime v51 and gameplay identity remain fixed. The future selected
software provider will own category mapping, grouping, presentation, timing and
launch requests; C++ retains input, rendering and state-integrity mechanisms.

## Checks and limits

The existing [pointer contract](../../tests/login_pointer.cpp) checks passive and
blank motion, direct/keyboard feedback, live name reuse, stale owners, replacement
rollback/Retain, lifecycle clearing and inclusive hit queries. Affected map,
link and notification drivers check their custom hover integration; memory hover
checks that group highlighting does not change the current name.
[historical slice log](../STATUS.md#historical-checks) records actual builds and execution. These
contracts do not implement software menus or prove native visual/audio parity,
task execution or runtime behavior on untested platforms.
