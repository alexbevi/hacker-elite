# Installed-software launcher

Historical M12c2 API. [L1d11](cpp-software-launcher.md) replaces the Lua controller
with C++ and preserves the native/source contracts below.

M12c2 migrates the launcher through selected org.hackerelite.base:desktop.software.
It belongs to Desktop's HUD, independently of local panes, remote pages, map,
layout and pending dialler. Task execution remains an explicit unavailable result.

## Native reference

Fresh read-only recovery on 2026-11-06 used `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, 6710 functions.
Imported executable options and the freshly hashed disk input agree on SHA-256
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Manager status/instances and PID 9614's open Uplink.rep files identify the project.
Doctor retains its basename/qualified-program mismatch; exact-path MCP reads
work. Reads retain revision 1792877132011:770c9b27:3, unsaved false. No annotations
or native execution were performed.

| Native anchor | Contract |
| --- | --- |
| HUDInterface::SoftwareClick 0x0806c780 / Update 0x0806a710 | Toggle a separate launcher; update it after the map. |
| SWInterface::ToggleSoftwareMenu 0x08080760 | Seven categories 1/2/3/4/5/6/10. Start at 3,H-90,100,15 and fan to H-192+17*row over 498/415/332/249/166/83/0 ms. All category up callbacks are null. Available File Utilities and empty categories also have null down callbacks. |
| HasSoftwareType 0x0807f810 / HasVersionMenu 0x0807f770 | Native application type is 2. Categories use Data +0x58; versions require more than one matching installed copy. |
| ToggleSubMenu 0x08080000 | Scan ascending sparse file-array indices. Keep first title order and highest version, retaining the first copy on ties. Program rows are 140x15, anchored at category right+2. Row i moves up 17*i over i*trunc(500/count) ms. |
| ToggleVersionMenu 0x0807f8a0 | Keep every matching copy in file-array order, including duplicate versions. Rows are 120x15, anchored at program right+2, with the same fan motion. |
| IsVisibleSubMenu 0x0807f6d0 / IsVisibleVersionMenu 0x0807f700 | Submenu visibility requires hud_software 0 and the selected category ID. Version visibility requires hud_version 0, optionally matching the retained title. |
| StartMenuItemHighlight 0x08080690 / StartMenuItemHighlightUnavailable 0x08080610 | Different available category replaces submenus; empty category clears them. Same-category hover preserves an existing version menu but clears the retained program anchor. |
| SoftwareHighlight 0x0807fef0 / Update 0x0807fda0 | Different program clears versions and starts a UI-clock deadline. Strictly after 1000 ms, check the retained live control name once. Revisiting the same program does not restart the check. |
| StartMenuItemDraw 0x08080f30 / SoftwareDraw 0x08080fb0 | Active category uses highlighted button drawing. Program title baseline is x+5,y+3+h/2; version suffix starts at x+w-30, including its leading space. No row scissor. Normal text opacity is 0.85; actual hover/press or retained program makes text opaque. Retention alone does not highlight its background. |
| SoftwareClick 0x080812f0 | Parse the one-decimal caption version into float, then check a live installed title/version. Match invokes TaskManager::RunSoftware and runsoftware.wav; every outcome closes the menu. |
| Gateway::GiveStartingSoftware 0x08113b20 / Data::SetDetails 0x08111960 | File_Copier/File_Deleter are category 1; Tutorial is category 10. Data fields store type, size, version and category separately. |

[M12c1 input evidence](launcher-input.md) establishes blank-release dismissal,
retained name versus visible highlight, and x87 hover-time truncation. The source
HUD adapter skips map/software policy updates while paused. Standalone motion
continues on UI time while that source pause gate controls the deadline rule.
Menu opening at all three levels requests softwaremenu.wav. Repeated same-category
hover with a visible program row and closing do not request it.

ToggleSubMenu sets currentsubmenu and requests its cue even when its fresh scan
finds no entries. IsVisibleSubMenu then returns false, so repeated hover rescans
and replays. An unavailable-category hover cannot clear that selected ID because
its removal branch requires a visible submenu. Default Lua preserves these
control-flow consequences while open. The ScummVM adapter's early empty-list return skipped
them; C++ no longer infers category selection or cue eligibility from row count.
Retirement starts fresh view/provider state, as in the source adapter. It does
not retain the native static category marker left by an empty menu across reopen.

## Source adapter and pack mapping

[Source comparison](../source-revisions/2026-11-06-software-launcher.json) records
the launcher, HUD/Desktop, model and shared drawing/input references at clean
source revision 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. Later mail, mission,
autosave and exit changes in consulted files are excluded. The original notice
remains in [SoftwareLauncher](../../src/ui/software_launcher.cpp).

The source model contains applications but lacks arbitrary native category
metadata. Default Lua maps only the three verified starting titles. An unmapped
title reports the source adapter's catalogue-unavailable notice before publishing
controls. Existing menus retain their entry availability; program/version scans
read a new bounded inventory snapshot in slot order. Custom providers may map
additional saved identities without modifying C++.

M13c2 rechecked these callers and DataBank storage. File indices and memory
placements live in separate arrays. The source-model slot ordering above is an
adapter, not native file-order parity. No launcher behavior changes in that slice.
See [the file picker evidence](mail-files.md) for the storage anchors and gap.

Lua owns category availability, grouping/order, maximum-version selection,
one-shot hover policy, row motion durations, menu sounds and the requested launch
outcome. C++ owns the snapshot, scoped controls, checked staging, shared text and
gradient rendering, motion interpolation and live launch-integrity check.
Twenty-three catalog IDs extract headings/tooltips, the starting program display
labels, version formatting and source-adapter notices. Saved titles, row IDs and
selection values stay independent of translations.

Canonical selection reproduces native one-decimal formatting followed by float
parsing. A pinned ICU Message in locale en formats the raw saved float promoted
to double, using half-even rounding and one decimal. ASCII tenths convert back to
float. This protocol format is engine-owned; translated text is never parsed.
It avoids floating-point charconv's newer macOS availability while retaining the
existing macOS 13 deployment target. Labels and displayed version suffixes use
separately authorized catalogs. Reference English retains native overflow; shaped
translations must fit the title/version regions before a row publishes.

Every exported call stages menu/anchor/notice/close and bounded sound commands.
Typed successful return and live ownership precede publication. Failure cancels
once, keeps accepted rows, stops animation/deadline and discards new intent/cues.
There is no default fallback. A toolbar toggle uses the independently selected
navigation provider to retire a failed launcher. Owned dialogs and foreign or
reused controls have separate lifetimes. Desktop keeps menu draw/hit order below
the dialler and modal; shared MessageBox raises only its own registrations.

The native task manager has not migrated. A selected default match closes the
launcher and displays the source's Software unavailable notice, with no task,
inventory mutation, save or runsoftware.wav. A removed or unmatched rounded
version closes silently. Existing EffectPlayback loads/caches menu WAVs on demand;
there is no new decoder or startup preload dependency.

Base 0.52.0/runtime v52 version the new hosts and selected behavior. Dependencies,
toolchains, Lua numeric patches, saved fields/schemas and wire versions stay
fixed. v51 records require their previous runtime/content; translations retain
gameplay identity. The [pack guide](../CONTENT_PACKS.md#implemented-m12c2-software-launcher)
defines the new API rather than treating native functions as an authoring API.

## Checks and limits

[Authored contracts](../../tests/software_launcher.cpp) cover grouping, duplicates,
motion, hover deadlines/name retention/pause, selection revalidation, sibling and
dialog lifetime, custom providers, translation and failed preparation/invocation.
[historical slice log](../STATUS.md#historical-checks) records actual build, sanitizer and installed
checks. These do not prove native visual/audio parity, retail playthrough, an
arbitrary software catalogue, purchases, task execution or untested platforms.
