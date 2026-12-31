# Internal Services hardware orders

Reference `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, x86 ELF,
`x86:LE:32:default`, image base `0x08048000`, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Ghidra revision `1792877132011:57ded7a6:3`.

| Native entry | Address | Observation |
| --- | --- | --- |
| `WorldGenerator::GenerateUplinkInternalServicesSystem` | `0x0815f5e0` | The Hardware upgrades row targets page 7 at maximum security value 10. Page 7 is generic screen type 10 and returns to page 1. |
| `WorldGenerator::GenerateCompanyUplink` | `0x081622c0` | Reads 19 hardware entries with stride 24 at `0x081903e0`. Category, price and hardware value are words 1, 2 and 4. Seven are CPUs, six modems, four memory modules and two security devices. |
| `HWSalesScreenInterface::Create` | `0x0809cdb0` | Sets hardware type to -1 and opens the category selector. |
| `HWSalesScreenInterface::CreateMenu` | `0x0809c8c0` | Registers processors and modems in the left column at x=80, and memory and security in the right column at x=280. The two category rows start at y=180 and y=230. Exit sits below the right column at y=320. The 32×32 icon buttons carry types 1, 2, 4 and 5. Adjacent captions have a draw callback only. |
| `HWSalesScreenInterface::ShowSalesMenuClick` | `0x0809dca0` | Retires the selector, sets the target type and opens its sales list. |
| `HWSalesScreenInterface::CreateSalesMenu` | `0x0809cdf0` | Filters sales by category. Registers Name and Cost headers, twelve rows, a details panel, purchase, exit and scroll arrows. The track has no drag callback. Starts at offset zero with no selection. |
| `HWSalesScreenInterface::DrawHWButton` | `0x0809df90` | Draws the name and cost of version 1 in separate columns. Highlights the selected offer and dims rows when the player's balance is below the price. |
| `HWSalesScreenInterface::ClickHWButton` | `0x0809e300` | Selects the offer at the list offset plus row index and reveals the version's description with a 2,000 ms caption change. Dimmed rows retain this callback. |
| `HWSalesScreenInterface::HighlightHWButton` | `0x0809dd70` | Calls the shared tooltip handler for populated rows, independent of selection. |
| `HWSalesScreenInterface::DrawDetails` | `0x0809deb0` | Draws the panel background, border and current caption. |
| `HWSalesScreenInterface::ScrollDownClick`, `ScrollUpClick` | `0x0809d320`, `0x0809d460` | Move one row within the valid offsets and redraw the rows while retaining the selection and description. |
| `HWSalesScreenInterface::ExitClick` | `0x0809db50` | A category exit clears its controls, resets the type to -1 and reopens the selector. Selector exit runs the screen's stored return page. |
| `HWSalesScreenInterface::AcceptClick` | `0x0809d520` | Reads version 1 of the selected sale. Checks credits first, then memory in Gq against eight times the gateway slot count, or modem value against bandwidth. CPU purchase has no full-slot rejection. Shows feedback in the details panel. Debits at order time and queues warning then install with the selected sale/version. |
| `InstallHardwareEvent::RunWarning` | `0x0816a800` | Sends commencement mail and adds one to gateway proximity. Warning is 810 minutes after order, 30 minutes before installation. |
| `InstallHardwareEvent::Run` | `0x0816a9b0` | Installs at order date plus 840 minutes. Rechecks memory capacity and refunds the captured price if it no longer fits. Modem overwrites the current value. Sends completion or failure mail, then subtracts one from proximity with a zero floor. |
| `Gateway::GiveCPU` | `0x08114000` | Appends if a slot is free. Otherwise replaces the first CPU with the lowest speed, including when the newly ordered CPU is slower. |
| `Gateway::IncrementProximity`, `Gateway::DecrementProximity` | `0x081135e0`, `0x081135f0` | 32-bit addition and subtraction. Subtraction floors a negative result at zero. |

## Selector input and captions

`CreateMenu` assigns three bitmaps to each icon and sets its tooltip using
`EclRegisterButton` (`0x081797e0`). `button_assignbitmaps` (`0x08053400`) sets
the draw callback. `EclRegisterButtonCallback` (`0x08179510`) sets mouse-up.
Both retain default mouse-move, installed as `button_highlight` by
`opengl_initialise` (`0x08051970`). `button_highlight` (`0x080538b0`) forwards
the icon's descriptive text to the shared bottom [tooltip](tooltips.md).
The exit icon follows the same path with return text. The labels start 35
pixels to the right of the icon origins, with the same top coordinate.
They use `RemoteInterfaceScreen::DrawMainTitle` (`0x080af550`) and have no
pointer callbacks. The selector has no separate title above the grid.

Hacker Elite loads `cpu`, `memory`, `modem`, `security` and `exit` from the
mounted `graphics/upgrades/` resources. The `.tif`, `_h.tif` and `_c.tif`
suffixes select normal, highlighted and pressed drawing. The textures are
prepared before the selector opens and reused when returning from a category.
The scene draws the bitmap inside its own icon frame. It keeps separate icon
hitboxes and passive labels with authored captions and hover text. The shared
tooltip service owns the reveal and the icon's mouse-up opens its market or
returns to Internal Services. The selector clears its text clip before the
tooltip draws.

## Market layout

`CreateSalesMenu` registers Name at `(20, 30, 328, 15)`, Cost at
`(350, 30, 60, 15)` and a header pad at `(412, 30, 15, 15)`. The twelve row
slots are `(20, 50 + 20*i, 390, 17)`. `DrawHWButton` puts the name at x=25 and
the cost at x=350, both at row y+10. The details panel is `(20, 290, 330, 110)`.
Purchase and Exit Market are in a column beside the panel at `(355, 290, 72, 15)`
and `(355, 387, 72, 15)`. The up arrow, track and down arrow are always
registered at x=412, each 15 pixels wide, at y=50, 67 and 270 respectively.
Only the arrows have input callbacks.

In Linux revision `1792877132011:57ded7a6:15`, the first word of each
24-byte hardware entry is the title pointer. `GenerateCompanyUplink` gives
it to `Sale::SetTitle`. `DrawHWButton` at `0x0809df90` draws that title from
`Sale+4` and formats the version 1 price separately. The six type-2 entries
at `0x08190488` through `0x08190500` point to `0x0818f9c5`, `0x0818f9d8`,
`0x0818f9eb`, `0x0818f9fe`, `0x0818fa11` and `0x0818fa24`. The title bytes
follow `Modem ( N Gq / s )` for bandwidths 1, 2, 4, 6, 8 and 10 in that order.
The macOS `/macOS/Uplink` image stores the same titles at `0x1002bd397`
through `0x1002bd59c`. Its 32-byte records at `0x100341d20` through
`0x100341dc0` point to those titles with the same category, prices and
bandwidths.

The sixth word of each hardware entry at `0x081903e0` points to the description
passed to `Sale::AddVersion` for version 1. `ClickHWButton` passes that whole
caption to the details panel. The processor, modem and memory captions start
with the model on its own line, leave a blank line and give a description
specific to the model. The memory entries state their storage capacity. Hover
over a populated row requests the separate item-details tooltip.

`BBSScreenInterface::Create` (`0x0808b000`) uses the same header and first-row
anchors, row pitch and details/side-action arrangement. The
[mission board](mission-board.md#native-reference) sizes its list from screen
height and uses a scroll box. The hardware view has a fixed twelve-row list.

The default pack preserves the supported numeric sale order, balance check,
capacity checks and scheduled mutations. The [Lua view](../content/services.md#hardware-market-view)
follows the two-level navigation with a two-column selector and a category market. The category
market uses the header, row and panel anchors above with Hacker Elite's arrow
glyphs and control widths. The side actions are labelled Purchase and Exit
Market. The scroll rail stays visible for short lists. The details panel
reveals the selected model and its authored description over two seconds and
shows order feedback. CPU and modem models without a dedicated description
get category text. Exit Market and Escape share the return path.
An order stores a category, value and paid price in two scheduled events.
Delivery uses the active rule and current gateway limits. Earlier unknown
proximity stays unknown. See [Gateway exchange](gateway-catalogue.md#gateway-exchange)
for replacing the gateway itself.

## Security devices

At revision `1792877132011:57ded7a6:3`, the last two records in the hardware
table at `0x08190578` are type 5. The order is Gateway Self Destruct (20,000
credits), then Gateway Motion Sensor (10,000 credits). Both use version 1.
The software sales list does not sell their drivers.

`HWSalesScreenInterface::AcceptClick` checks balance, then a free security
slot and 1 Gq for the driver. `Gateway::GetNumSecurity` (`0x08113da0`) counts
type-5 upgrades, including repeat purchases. `InstallHardwareEvent::Run`
rechecks security slots and refunds a device that no longer fits.
`Gateway::GiveHardware` (`0x08113ca0`) appends the installed device name.
The installer attempts to place `Gateway_Nuke` or `Motion_Sensor` in the
gateway data bank as executable type 2, Drivers category 2, size 1, version
1.0, with zero encryption and compression. It ignores the return from
`DataBank::PutData(Data*)` (`0x08112540`), which can fail when no placement
remains. The device then stays installed and receives the completion mail.
The warning and completion keep the same schedule and proximity adjustment
as the other categories.

Hacker Elite uses the existing installed security list and file bank.
The market rule owns the checks and outcomes through
`hardware-market-v2`. The bundled Lua delivery rule explicitly accepts a
missing driver when placement fails. Body 117 retains the distinct model
and paid price in the scheduled order. The Drivers menu lists the installed
file.

### Security device drivers

| Native entry | Address | Observation |
| --- | --- | --- |
| `TaskManager::RunSoftware` | `0x080dbd50` | Dispatches both installed driver titles through the ordinary task factory. |
| `MotionSensor::CreateInterface` | `0x080d5540` | Registers a 40×5 indicator at (280, 20). Clicking it removes the task. |
| `MotionSensor::Tick`, `SensorDraw` | `0x080d5640`, `0x080d59b0` | On a changed proximity reading while visible and running, selects speed 1 and updates the tooltip. Grey, yellow and red represent proximity 0, 1 and 2 or higher. |
| `GatewayNuke::CreateInterface`, `YesClick`, `NoClick` | `0x080c55e0`, `0x080c5a00`, `0x080c59d0` | Registers the Yes/title/No controls at y=20. Two Yes releases reach the installed-device check. Confirmation and failure captions reveal at 50 ms per character through `EclRegisterCaptionChange` (`0x08178780`). No closes. Missing hardware changes the title and the next Yes closes. |
| `GatewayNuke::NukeGateway`, `Gateway::Nuke` | `0x080c5910`, `0x081152c0` | Replaces the gateway, then disconnects and resets the route. The reset formats memory, clears hardware and HUD flags, advances the instance ID, sets the saved flag at 0x3c and zeros the proximity counter at 0x40. |
| `Gateway::SetGatewayStart`, `GiveStartingHardware`, `GiveStartingSoftware` | `0x08114af0`, `0x08114c00`, `0x08113b20` | Selects Gateway ALPHA or the first definition. Restores one 60 GHz CPU, bandwidth 1, 24 Gq and File Copier, File Deleter and Tutorial at slots 14, 15 and 17. |

The [driver contract](../content/services.md#gateway-device-drivers) maps the
controls to the shared task canvas and `gateway.devices.ui.*`. The selected
`gateway.devices` provider supplies the slowdown and starter inventory.
Body 118 saves the native self-destruct flag. Unknown older instance IDs
stay unknown. The confirmation uses the standalone theme.

The [hardware-market page check](../../tests/hardware_market_page.cpp) exercises
the authenticated selector's grid, three bitmap states and passive captions,
icon clicks, tooltip requests and the rendered bottom tooltip, market header
and row alignment, the scroll rail, side action labels and offer tooltips,
offer dimming, timed model descriptions, bounded scrolling, both return levels, cleared
selection, retired controls, declined orders, the charge and paired deadlines,
warning and delivery after reopening, memory contention/refund, preserved file
identity and CPU/modem changes. A synthetic gateway with security slots checks
both installations, a contending order refund, driver launches after
reopening, the motion indicator, both confirmation outcomes and replacement of
the gateway during a live connection. A replacement changes market offers and
deadlines, the sensor speed and the replacement CPU. See the
[runtime contract](../content/services.md#hardware-upgrades).
