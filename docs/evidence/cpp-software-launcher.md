# C++ Software launcher

L1d11 retires the launcher UI Lua API. [SoftwareLauncher](../../src/ui/software_launcher.cpp)
owns categories, grouping, version menus, hover, motion, cues and fixed selection/
dismissal. Text stays in base-qualified catalogs. [Source comparison](../source-revisions/2026-11-07-cpp-software-launcher.json)
records read-only inputs; no new source code was imported.

## Native reference

Read-only recovery on 2026-11-07 verified `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, 6710 functions,
analyzed and idle. Disk and imported SHA-256 match
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Fresh function reads report saved revision 1792877132011:770c9b27:3, unsaved false.
Manager status/instances identify Ghidra 12.2, MCP 7.0.0 and PID 9614. Doctor retains
the known basename/qualified-program mismatch; exact-path reads work. No program
edits or native execution were performed.

| Qualified anchor | Recovered contract |
| --- | --- |
| HUDInterface::SoftwareClick 0x0806c780 / SWInterface::ToggleSoftwareMenu 0x08080760 | Toggle seven categories 1/2/3/4/5/6/10, with fan durations 498/415/332/249/166/83/0 ms. Category up callbacks are null; File Utilities/empty down callbacks are null. |
| SWInterface::ToggleSubMenu 0x08080000 | Ascending sparse file indices; first title order, highest version, first copy on ties. Program fan uses row*trunc(500/count), 17-pixel steps and 140-pixel rows. Sets selection and cues even when its fresh scan is empty. |
| SWInterface::ToggleVersionMenu 0x0807f8a0 / HasVersionMenu 0x0807f770 | All matching copies in file order, including equal versions. More than one copy permits versions; rows are 120 pixels with the same fan pacing. |
| SWInterface::HasSoftwareType 0x0807f810 / IsVisibleSubMenu 0x0807f6d0 / IsVisibleVersionMenu 0x0807f700 | Availability uses application type 2/category field. Visible first rows and selected category/title determine menu visibility. |
| SWInterface::StartMenuItemHighlight 0x08080690 / StartMenuItemHighlightUnavailable 0x08080610 | Available hover replaces different submenus; same-category visible programs preserve versions and clear the retained anchor. Empty/unavailable hover removes visible submenus. |
| SWInterface::SoftwareHighlight 0x0807fef0 / Update 0x0807fda0 | Different program starts a one-shot UI-clock check; strictly after 1000 ms test the retained current control and then clear the deadline. Same-program revisit does not restart it. |
| SWInterface::StartMenuItemDraw 0x08080f30 / SoftwareDraw 0x08080fb0 | Selected category background is highlighted. Retained program affects text opacity without forcing background highlight. Native baselines, suffix position and no row scissor remain. |
| SWInterface::SoftwareClick 0x080812f0 | Reparse one-decimal caption to float and match live title/version. Native match dispatches a task/run cue; every outcome closes. |
| Gateway::GiveStartingSoftware 0x08113b20 / Data::SetDetails 0x08111960 | File_Copier/File_Deleter category 1 and Tutorial category 10; native type/version/category fields are separate. |

The [prior record](software-launcher.md) retains geometry, input and stored-clock
recovery. Sparse file-array order differs from the standalone slot-order adapter.
The empty-menu selection/cue consequences and lack of a visible first row are
intentional native branches. Per-owner reset across reopen remains a source
adapter for native static markers. UI motion continues while the source HUD pause
gate suspends the deadline; existing integer-clock limits are unchanged.

## Standalone mapping

The three starting-title descriptions remain a temporary adapter for the model's
missing catalogue metadata. Moving this adapter to C++ does not define a new
modding API or an arbitrary software catalogue. Native catalogue recovery must
establish base-pack-owned data and a session-model contract before other identities
are supported. It must not grow a second C++ world catalogue. Unknown initial
titles report catalogue unavailable before controls publish.

Entry availability freezes per owner. Subsequent program/version scans validate
and copy fresh inventory in slot order. Grouping preserves first-title order and
highest version with strict comparison; copies retain duplicates. Same-category
hover, empty available categories and unavailable-category selection/cue behavior
retain their recovered branches.

All 23 catalog IDs/argument signatures remain. Frozen base-qualified labels,
tooltips, version suffixes and notices prepare before publication. The existing
transaction commits menu/category/anchor/notice/close and bounded cues after
preparation and live registration checks. Failure retains accepted rows, stops
motion/deadline, discards staged cues and reports once. Cancellation removes only
owned controls/dialogs. Desktop keeps toggle/navigation and sibling/modal order.

Canonical fixed-English one-decimal formatting and float normalization remain
independent of translated labels/version text. The live integrity check remains.
A matching installed selection closes and reports Software unavailable. Missing
or unmatched rounded versions close silently. Tasks, purchases, inventory mutation,
saves and runsoftware.wav remain unsupported. Menu openings request the existing
full-gain softwaremenu.wav cue through shared playback, with no new decoder.

Retired: desktop.software, scripts/desktop_software.lua, five
exports and twelve query/presentation/action/audio hosts. [Provenance](content-origins.json)
lists the retained IDs and removed API. Base 0.85.0/runtime v85 mark the removal;
v84 sessions require the previous installation and reject unchanged here. No save
schema/wire change, formatter style, game rule or provider state is added.
Catalog-only changes preserve identity. The shared desktop-software-v1 flag still
gates the two legacy Desktop navigation hosts; it grants no launcher API.
Fourteen providers remain: four game
rules/data, eight pending C++ controllers/services and two mixed cases. Recurring
custom gameplay acceptance remains open.

## Verification boundary

[Launcher contracts](../../tests/software_launcher.cpp) retain grouping/duplicates,
geometry/motion, hover timing/name retention/pause, empty-menu selection/cues,
canonical revalidation, blank dismissal, rendering/opacity/clipping, sibling/modal
lifetime, unknown metadata and cancellation. Real category/tooltip/label/version/
notice failures replace VM-error cases. A version-only glyph failure checks late
deadline rollback and cue discard. Frozen translation checks retain raw selection
identity and gameplay digest; registration loss freezes motion and reports once.

[The driver](../../tests/software_launcher.py) accepts an app path for startup/close
and storage-preserving retired-target rejection with and without the legacy
navigation flag. [historical slice log](../STATUS.md#historical-checks)
records actual build, render drivers, install, prior-v84 compatibility and static
checks. Synthetic results do not establish native interactive/full-retail,
all-resolution/font/GL, physical input/IME, audible or whole-language parity.
Linux/GCC, Windows/MSVC and hosted jobs require separate execution.

## Installed Tutorial launch

Fresh reads of `SWInterface::SoftwareClick` (0x080812f0) in the Linux binary
identified above confirm the title and one-decimal float match against live
DataBank entries. On a match it calls `TaskManager::RunSoftware`
(0x080dbd50), requests `sounds/runsoftware.wav` and closes the menu.
An absent exact match closes silently. RunSoftware selects a constructor by
canonical title, registers the task and selects its handle.

SoftwareLauncher stages the canonical title/version after checking current
inventory and control ownership. Its Desktop-owned callback calls the existing
GameSession::runInstalledSoftware admission path. Desktop reserves the cue,
attaches the new Tutorial view and CPU row, then publishes the full-gain cue.
The menu closes after success. Failure retains accepted menu controls and
uses the existing one-shot error path. A presentation failure removes the
new task through the active registry. Unsupported tools keep their authored
Software unavailable notice.

C++ owns selection, view lifetime and UI audio. The same selected
`org.hackerelite.base:tutorial.progression` and `tasks.cpu-policy` providers
serve direct, Gateway and installed-menu launch. The callback introduces
no Lua binding or save-schema change. Existing grouping, version formatting,
translation and stale-control checks remain in the launcher.

Focused checks cover direct and version-menu Tutorial launches, rounded and
removed copies, missing view art and discarded cues. The replay contract
launches its selected custom tutorial through the Software menu. The Frontend
check exercises the accepted cue through EffectPlayback with synthetic WAVs.

## Selected market labels

T7b3 replaces the temporary three-title label lookup when the selected
software.market catalogue contains an installed canonical title. The launcher
uses that product's provider-authorized name ID, while launch/version matching
continues to use the original FileData title and numeric version. Starting-title
aliases remain fallbacks, including Tutorial, which is not sold in the default
market. Unknown titles retain their raw identity.

Localized program/version rows widen to measured names and suffixes within the
logical screen. The existing RemoteText wrapping inset is included in the width.
Text that cannot fit still rejects before publication. Reference English rows
retain their native widths, baselines and motion. This is a C++ localization
choice, not a new Lua UI API. Purchases appear in newly opened launchers; category
availability keeps its existing per-owner snapshot. Purchased tool execution
remains a later slice. The [market evidence](software-market.md#t7b3-c-market)
and [historical slice log](../STATUS.md#historical-checks) record the real-route/default/custom/translation checks.
