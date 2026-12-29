# Installed-software launcher

## Native reference

Read-only Ghidra queries used the [Linux x86 reference](../../UPLINK-ARCHITECTURE.md#binary-and-resource-identities)
at saved revision `1792877132011:770c9b27:3` with no unsaved changes.
The local executable matched the recorded hash.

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

[Input evidence](launcher-input.md) establishes blank-release dismissal,
retained name versus visible highlight, and x87 hover-time truncation. The source
HUD adapter skips map/software policy updates while paused. Standalone motion
continues on UI time while that source pause gate controls the deadline rule.
Menu opening at all three levels requests softwaremenu.wav. Repeated same-category
hover with a visible program row and closing do not request it.

ToggleSubMenu sets currentsubmenu and requests its cue even when its fresh scan
finds no entries. IsVisibleSubMenu then returns false, so repeated hover rescans
and replays. An unavailable-category hover cannot clear that selected ID because
its removal branch requires a visible submenu. The default view preserves that
selection until the launcher closes. Reopening resets the menu even when the
native static marker would have survived.

## Source adapter and pack mapping

The [launcher](../content/runtime.md#software-launcher) holds category availability
from opening time. The [inventory helper](../../packs/hacker-elite/src/ui/widgets/installed_software.lua)
reads type-2 programs in current sparse file-entry order on each scan.
It uses the saved category and title to select rows. Market labels and
fallback keys affect presentation only.

Canonical selection reproduces native one-decimal formatting followed by float
parsing. A pinned ICU Message in locale en formats the raw saved float promoted
to double, using half-even rounding and one decimal. ASCII tenths convert back to
float. This protocol format is engine-owned; translated text is never parsed.
It avoids floating-point charconv's newer macOS availability while retaining the
existing macOS 13 deployment target. Labels and displayed version suffixes use
separately authorized catalogs. Reference English retains native overflow; shaped
translations must fit the title/version regions before a row publishes.

The [standalone launch contract](../content/software.md#installed-software-launch-rule)
checks the released row's bound file against the live inventory. The default
view closes silently when the bound file is absent. A valid selection
without a supported task lets the view select an unavailable notice. A preparation error
leaves the old controls in place and discards the new cues. A toolbar toggle
can retire a failed launcher. Desktop keeps it below the dialler and modal.

The read of `TaskManager::RunSoftware` at `0x080dbd50` on revision
`1792877132011:0c9fe5fc:47` confirms the distinct constructor branches for
`IP_Lookup`, `IP_Probe`, `File_Copier`, `File_Deleter`, `Defrag`,
`Uplink_Agent_List`, `Revelation_Tracker`, `Voice_Analyser`, and
`Trace_Tracker` before shared registration. The [standalone launch rule](../content/software.md#installed-software-launch-rule)
selects those capabilities after the installed-file check. Its Probe and Trace
Tracker version ranges preserve the standalone policy.

## Checks and limits

[Lua scenarios](../../tests/lua/scenarios/software_launcher.lua) cover the
animation and deadline boundaries, file order, duplicates, stale selection,
pause, empty-menu rescans and replacement behavior. [Task and rendering
checks](../../tests/software_launcher.cpp) exercise translated labels,
publication failures and task windows. They do not establish retail
pixel or audio parity.
