# Internal Services hardware orders

Reference `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, x86 ELF,
`x86:LE:32:default`, image base `0x08048000`, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Ghidra revision `1792877132011:57ded7a6:3`.

| Native entry | Address | Observation |
| --- | --- | --- |
| `WorldGenerator::GenerateUplinkInternalServicesSystem` | `0x0815f5e0` | The Hardware upgrades row targets page 7 at maximum security value 10. |
| `WorldGenerator::GenerateCompanyUplink` | `0x081622c0` | Reads 19 hardware entries with stride 24 at `0x081903e0`. Category, price and hardware value are words 1, 2 and 4. Seven are CPUs, six modems, four memory modules and two security devices. |
| `HWSalesScreenInterface::CreateSalesMenu` | `0x0809cdf0` | Filters sales by hardware category. |
| `HWSalesScreenInterface::AcceptClick` | `0x0809d520` | Reads version 1 of the selected sale. Checks credits first, then memory in Gq against eight times the gateway slot count, or modem value against bandwidth. CPU purchase has no full-slot rejection. Debits at order time and queues warning then install with the selected sale/version. |
| `InstallHardwareEvent::RunWarning` | `0x0816a800` | Sends commencement mail and adds one to gateway proximity. Warning is 810 minutes after order, 30 minutes before installation. |
| `InstallHardwareEvent::Run` | `0x0816a9b0` | Installs at order date plus 840 minutes. Rechecks memory capacity and refunds the captured price if it no longer fits. Modem overwrites the current value. Sends completion or failure mail, then subtracts one from proximity with a zero floor. |
| `Gateway::GiveCPU` | `0x08114000` | Appends if a slot is free. Otherwise replaces the first CPU with the lowest speed, including when the newly ordered CPU is slower. |
| `Gateway::IncrementProximity`, `Gateway::DecrementProximity` | `0x081135e0`, `0x081135f0` | 32-bit addition and subtraction. Subtraction floors a negative result at zero. |

The default pack preserves the supported numeric sale order, balance check,
capacity checks and scheduled mutations. The C++ market uses authored navigation,
spec labels and messages. An order stores a category, quantity and paid price in
two scheduled events. Delivery uses the active rule and current gateway limits.
Earlier unknown proximity stays unknown. Gateway exchange and the two security
devices have separate effects, including driver placement, and remain open.

The [hardware-market page check](../../tests/hardware_market_page.cpp) exercises
the authenticated menu, declined orders, the charge and paired deadlines,
warning and delivery after reopening, memory contention/refund, preserved file
identity and CPU/modem changes. A separate synthetic provider changes the CPU
price and both deadlines. See the [runtime contract](../content/services.md#hardware-upgrades).
