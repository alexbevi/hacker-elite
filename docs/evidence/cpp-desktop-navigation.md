# C++ Desktop navigation

L1d16 moves the remaining UI dispatcher into [Desktop](../../src/app/desktop.cpp).
Its component controllers, model validation, captured targets and reversible
publication mechanisms keep their owners. The [eleven-path source comparison](../source-revisions/2026-11-09-cpp-desktop-navigation.json)
records read-only inputs. No new ScummVM implementation or retail text was copied.

## Native reference

Read-only Ghidra recovery on 2026-11-09 verifies project `/Users/alex/Uplink.gpr`,
exact program `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000,
analyzed. Program options and disk agree on SHA-256
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Function responses retain saved revision 1792877132011:770c9b27:3, unsaved false.
Manager status/instances identify Ghidra 12.2, MCP 7.0.0 and ready PID 9614.
Doctor still reports the known basename/qualified-program mismatch; exact MCP
project/program/hash reads succeed. No native execution, annotation or binary
mutation occurred.

| Qualified Linux anchor | Recovered contract |
| --- | --- |
| WorldGenerator::GenerateLocalMachine 0x081557a0 | Local page 6 is Started with OK to page 7. Setup page 7 has Yes/script43/next0 and No/next0. Restored Login is page 3 with OK to page 0. Page 0 is Links; disconnected pages 1/2 return there. Existing captions/tooltips and geometry match the generated definitions. |
| DialogScreenInterface::NextPageClick 0x08098940 | Parse internal next-page/computer identity and call RemoteInterface::RunScreen for a nonnegative page. Display text is not routing identity. |
| DialogScreenInterface::ScriptButtonClick 0x08098820 / ScriptLibrary::Script43 0x0805f430 | Run the script first, then the declared next page. Script43 starts Tutorial 1.0 through TaskManager. |
| HUDInterface::Create 0x0806b010 | Register separate Software, Hardware, Memory, Status, Finance, Send Mail and main-menu callbacks. This UI dispatch is independent of game-rule evaluation. |
| LocalInterface::RunScreen 0x08079ad0 | Retire the preceding local pane, store screen/index, move the HUD selector, create the selected interface and show tasks. None requests close.wav. Special IDs 16/17 collapse the expanded map; the supported panes retain their existing boundaries. |
| WorldMapInterface::FullScreenClick 0x08087170 / CloseClick 0x08086ba0 | Expansion first selects local-none and creates expanded mode; Close recreates compact mode then requests close.wav. |
| RemoteInterface::RunScreen 0x080ae120 | Remote replacement collapses expanded-map mode and restores task visibility. No additional collapse cue is introduced. |
| FinanceInterface::ClickAccountButton 0x08068aa0 / AfterPhoneDialler 0x080687c0 | Current-account release captures bank/account, resets and dials mode 4. Completion reconnects to the retained bank, restores account security and opens management page 3. General bank records remain outside the source model. |
| Interface::Update 0x08062ef0 | Update local, remote, then tasks. Tutorial observation/task work will reuse this order; UI navigation does not become a new simulation loop. |
| HUDInterface::CloseGame 0x0806c7a0 | Existing native save/close/reset behavior remains distinguished from the standalone checked save-before-retirement adapter. |

The earlier [Desktop](desktop.md), [map handoff](map-handoff.md),
[connection](desktop-connection.md), [disconnect](desktop-disconnect.md),
[quick-link](quick-link.md), [bank](bank-menu.md), and individual pane/mail records
retain detailed native/source contracts. Their selected-UI descriptions are
historical. L1d16 changes ownership, not supported game destinations or effects.

## Standalone ownership and retained adapters

Desktop dispatches fixed component intents in C++. It stages one effect and its
sound commands, validates/prepares the destination and publishes through the
existing owners. Failure discards staged sound/candidates, freezes failed
navigation and reports once. No fallback provider or second dispatcher remains.
Initialization still prepares Started or restored Login before checked frontend
publication. Subsequent gateway routing reads the actual current Gateway page.

Gateway controls register inside ButtonManager::Replacement before retiring the
old page. Identity-based cleanup preserves replacement/foreign controls. Bad
Setup text/tooltips and registration collisions retain Started. The original
L1d16 slice used an unavailable notice for Yes. The launch described below
replaces it. Disconnect retains the fixed 2000-ms caption,
UTF-8 reveal, paused UI updates and acknowledgement to compact Links.

Map/link/account dial modes, released-row identity, retained target/account
ownership, current notification/reply identity and remote/page grants remain
validated independently of captions. Completion can still run beneath a
Desktop-owned dialog. Missing dialler controls, missing images, stale account or
route changes and failed destination preparation cannot publish a connection.
Public/bank-owned messages retire with their page; unrelated dialogs remain owned
by their creator. Existing mail draft capture and checked save/logoff stay intact.

The source model still supports only gateway/public-server connection destinations
and the current-account adapter. General authentication, security/logging/trace,
mission detail/execution, arbitrary tasks and bank operations are not added.
Integral UI clocks, retained map/camera/float movement and RGBA8 renderer/audio
adapters remain. Quarter-gain close/map/layout cues are fixed C++ presentation;
loan-rate and protected-link policy stay in their separate Lua providers until L2.

All display keys resolve through frozen base-qualified catalogs. Translation-only
contributors remain compatible with gameplay identity and cannot redirect a page,
change an action ID, movement duration or connection mode. Producer-owned message
and company text retain their selected provider authority.

Retire desktop.navigation, scripts/desktop_navigation.lua, two exports, 28 hosts
and thirteen shared UI feature flags under base 0.90.0/runtime v90. The current
[pack guide](../CONTENT_PACKS.md#l1d16-c-desktop-navigation) lists these flags.
Nine providers remain: four game rules/data, three pending C++ services and two
mixed cases. API 1 and saved fields/schema/wire formats stay fixed. v89 gameplay
identities reject unchanged without conversion. Removed feature/target requests
reject before startup or storage writes; installed content omits the old script.

## Checks and limits

[Desktop/frontend checks](../../tests/desktop.cpp) now inject real catalog and
registration failures in place of retired UI VM faults. They retain default
Started/Setup/Tutorial-unavailable/Links, modal input, clock ownership, checked
completion/logoff/retry, paused behavior and draft-save checks. [Retired API fixtures](../../tests/navigation_fixture.py)
and [app checks](../../tests/desktop.py) reject every removed flag and target.
[Restore](../../tests/login_restore.cpp) checks translated Login and failed glyph
preparation without writes or default fallback. Default map, quick-link, bank,
local pane, software, mail/composer, ownership, resource and rollback tests remain;
obsolete suppression/redirection/module/budget tests for the removed VM retire.
Combining characters and translated disconnect text keep canonical control IDs.

[historical slice log](../STATUS.md#historical-checks) records exact builds, focused/installed checks, save rejection and
observed backends. These synthetic tests do not prove native interactive,
full-retail, font/OpenGL, audible, physical-device or other-platform parity.
Final allocation/GPU failure injection, full native authentication/world state
and Tutorial execution remain outside this slice. Existing L3 recurring custom
rule/save/restart and platform acceptance gates remain open.

## Gateway tutorial launch

Fresh reads of the same Linux program confirm that
`WorldGenerator::GenerateLocalMachine` (0x081557a0) registers Yes as a script
button with script 43 and next page 0. No is a plain next-page button to page 0.
`DialogScreenInterface::ScriptButtonClick` (0x08098820) runs the script before
the page change. `ScriptLibrary::Script43` (0x0805f430) calls
`TaskManager::RunSoftware("Tutorial", 1.0)` directly. No's
`NextPageClick` (0x08098940) performs only the page change.

Desktop prepares Links and restores the compact map before requesting the
direct launch used by `--run-tutorial`. It publishes Links after attaching
the task's window and CPU row. A launch error uses the existing navigation
feedback and retains Setup. The discarded task is removed through the task
registry if presentation preparation fails. Catalogs retain the Gateway
prompt and tooltips. The obsolete unavailable notice is retired.

The existing selected `org.hackerelite.base:tutorial.progression` controls the
lesson. The route adds no Lua host, saved state or admission rule. Default
frontend checks exercise Yes, No, Close and missing window art with synthetic
assets. Retail evidence comes from decompilation.
