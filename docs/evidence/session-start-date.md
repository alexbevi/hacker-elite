# Selected session starting date and owned RNG

M9a2 extracts the supported source engine's date warmup into selected Lua and
supplies a portable generator owned by the candidate. An explicit input state
produces a checked date and final RNG state. It does not create a complete session,
advance live time, save state or select boot.

## Native evidence

Read-only manager status/instances/doctor, PID 9614's Uplink.rep handles and exact
metadata/options/functions verify `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
x86:LE:32:default, gcc, base `0x08048000`, analyzed state and 6710 functions.
Imported and on-disk SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Doctor retains
the known basename/path mismatch; exact queries work. No program mutation or
native executable run was performed.

| Anchor | Address | Observed contract |
| --- | --- | --- |
| World::World | `0x08171c30` | Initializes active world date to midnight, 24 February 2010. NewGame's callee list identifies this constructor; the equivalent `0x081715f0` constructor was also read. |
| Game::NewGame | `0x0805b6f0` | Sets a 24 March 2010 midnight target. Each do/while iteration updates the world, advances one day, draws RandomNumber(12)-6 hours, then RandomNumber(60) minutes. Two subsequent RandomNumber(5) gates can generate missions before Date::Before checks the target. |
| Date::SetDate / Before | `0x08121490` / `0x08120f30` | SetDate stores second/minute/hour/day/month/year and normalizes through AdvanceSecond(0). Before compares those fields lexically with strict less-than, so equality ends warmup. |
| NumberGenerator::RandomNumber | `0x08143e80` | Calls libc rand, scales through floating point and clamps the result below the supplied positive upper bound. It is not the source engine's integer generator. |

<a id="scaled-opening-calendar"></a>
In Linux x86 revision `1792877132011:0c9fe5fc:4`, `Game::NewGame` at
`0x0805b6f0` calls the same bounded scaler for the hour, minute, theft gate
and deletion gate, in that order. A zero gate can generate a starter and
advance the stream before the next gate. Both gates run before `Date::Before`
checks the March target. At `0x08143e80`, the x87 instructions multiply the
raw integer by `2^-31` and the bound, then truncate towards zero. The
bundled `session.start-date` rule uses that conversion on the portable RNG
for the same four draws, and for the two calendar draws on the date-only
path. It uses the existing portable RNG and stores its state in the same
session field.

The date probe checks final time and RNG across six seeds. The warm-up
contract checks interleaving with child draws and runs both starter gates
on the last iteration. The creation probe checks the resulting date,
initial mail timestamp and RNG state on the date-only path.

In the pinned Linux x86 build at revision `1792877132011:57ded7a6:3`,
`Init_Game` `0x080fe1d0` seeds the process RNG with `srand(time(NULL))`
before allocating the game. `Game::NewGame` reuses that stream.
`Game::LoadGame` `0x0805b270` reseeds it from wall time before loading the
world. Standalone reopening retains the saved portable RNG state. Native
draw order can be compared from a controlled entry state, while saved
continuation follows the standalone storage contract.

### Native world warm-up

The pinned Linux x86 program at saved revision `1792877132011:57ded7a6:3`
establishes this opening order:

1. `Game::NewGame` `0x0805b6f0` fills four byte lanes at `Game+0x30`
   with `RandomNumber(254) + 1`, advancing the shared RNG four times.
   `Game::Save` `0x0805acd0` writes the four bytes, `Game::Load`
   `0x0805af20` restores them, and `Game::GetWinningCode` `0x0805a680`
   reads the mask when revealing a winning code. The Linux loop passes 254
   at `0x0805b773` and shifts the scaled result plus one by 0, 8, 16 and 24
   bits at `0x0805b787`. Standalone scales each portable 31-bit sample
   before packing the byte. The opening check uses seed 12,345 to verify
   mask `0x3882485c` and the portable RNG state after exactly four draws.
   [Winning-code storage](../content/sessions.md#campaign-victory) uses those
   saved bytes when a victory records a code.
   New Game then creates the world at midnight on 24 February 2010, loads
   dynamic gateway definitions, and calls
   `NotificationEvent::ScheduleStartingEvents` `0x0816b5a0`.
   Notification types 1, 2, 3, 4, 6, 8 and 9 share the current date in that
   insertion order. Types 5 and 7 are inserted for the first day of the
   following month at 01:01:01, in that order. The [notification dispatch](ordinary-missions.md#ms5a-scheduled-generation)
   and [strict due-prefix processing](gateway-seizure.md#warning-wrapper-and-scheduler) own
   subsequent dispatch.
2. `WorldGenerator::GenerateAll` `0x08162650` generates the specific world,
   the Player and the random world, then loads dynamic assets.
   `GeneratePlayer` `0x08155e70` resets the Player route, appends the Uplink
   public server and calls `Connection::Connect` `0x08120520` before random-world
   generation. Connect sets the remote host and appends a local route log
   (type 4) and a remote connection log (type 2) at the opening date.
   These calls were rechecked in Linux revision `1792877132011:57ded7a6:8`.
   The [standalone opening](../content/sessions.md#session-starting-date-and-world-warm-up)
   runs its selected access-log writer at that point. The first save retains
   both paired entries. The warm-up continues on a disconnected candidate.
   The [fixed-site phase](initialized-computers.md#remaining-fixed-site-births)
   constructs the fixed game site's company and services before its computer.
   `GenerateLocalMachine` `0x081557a0` creates localhost at `(284, 73)`.
   `GenerateValidMapPos` `0x08155fd0` checks the localhost entry along with
   the other world locations. The selected city is written later by
   [`NearestGatewayScreenInterface::ClickLocation`](gateway-map.md#native-evidence)
   `0x080a61c0`, after `Game::NewGame` finishes the warm-up.
   `WorldGenerator::Initialise` `0x08162680` selects the theme's mask from the
   world-map variant, scales its bottom-up rows to 594×315, then flips the
   rows for the map stored at `0x08206d2c`.
   `GenerateValidMapPos` reads that same image for initial and scheduled births.
   `GenerateRandomWorld` `0x0815abb0` creates 30 companies, seven bank
   companies, 50 people and 30 agents before 20 rank-weighted mission
   attempts and ordinary boss/administrator selection. Full standalone opening
   now passes the remaining ordinary company name tokens into bank generation.
   The selected Internal Services factory stages the ordinary and bank
   companies' background files and logs before each administrator draw.
   The public bank factory captures each generated bank's administration
   challenge at birth. [Opening financial records](financial-missions.md#financial-account-selection)
   choose account and history banks in computer-name preorder.
   [Native bank company naming](financial-missions.md#native-bank-company-naming),
   [bank challenge draws](password-administration.md#fixed-service-challenge-draw-order).
3. `PlotGenerator::Initialise` `0x081514f0` creates the
   [plot-company world](ordinary-missions.md#plot-company-opening) and
   schedules act 1 scene 2. Demo plot initialization and native interface
   construction follow before the warm-up loop. The demo initializer
   `0x08123e90` returns immediately in this build. `Interface::Create`
   `0x080630a0` opens the initial Gateway Links screen and skips local HUD
   creation when `game_firsttime` is 1. When the HUD creates the map,
   `HUDInterface::Create` `0x0806b010` requests mode 1, the small map.
   The large-map path at `0x08083520` can consume the shared RNG through
   `FullLayoutLabels` `0x08088c60` and `PartialLayoutLabels` `0x08088a60`.
   That path is outside this opening interface setup. `Game::NewGame` sets
   `Game+0x10` to one before entering the loop. Since
   `Game::IsRunning` `0x0805a590` reads that field, scheduled ordinary
   offers use their live creation dates during warm-up.
4. Each loop starts with `World::Update` `0x081702f0`. It advances the
   calendar, checks the strict world-update gate, and if due updates the
   location, company, computer and person trees, then the scheduler and
   plot. It sets the next-update cursor to the current date plus two seconds.
5. After the update, advance one day, then `RandomNumber(12) - 6` hours,
   then `RandomNumber(60)` minutes. Draw `RandomNumber(5)` and run starter
   A on zero. Draw again only after that call returns, then run starter B
   on zero. Compare the date with midnight on 24 March. Equality or overshoot
   exits the loop after both gates. There is no final world update in this loop.

The macOS 1.6.9 reference `/macOS/Uplink` at revision
`1792887617858:2b0e7620:3` matches the Linux draw order at New Game entry.
`0x100010b00` draws four times with bound 254 before constructing the world.
Its warm-up calls the world update before draws with bounds 12, 60, 5 and 5,
with the first optional starter call between the two gates. The bounded
draw routine at `0x10011ac10` calls the platform `rand`. Startup
`0x1000cdb80` seeds it from wall-clock time.

<a id="windows-opening-rng-and-scheduler"></a>
The pinned GOG Windows x86 program `/Windows/uplink.exe` also draws four
times with bound 254 before world construction. `Game::NewGame` at
`0x00437830` adds one to each result and stores the first in the least
significant byte of the mask. Its warm-up calls `World::Update` at
`0x004d3170` before the hour (12), minute (60), and starter gate (5 and 5)
draws. The first starter can run before the second gate consumes a draw.
The loop tests the same midnight on 24 March after both gates.

The Windows `World::Update` runs the four object trees before calling the
scheduler at `0x0042f3c0` through the object at `World+0x4c`. The scheduler's
pass at `0x0042f110` detaches the strictly due prefix and compares the
post-dispatch size with the original size less the number detached. It
permits one more pass when they differ. Both GOG Linux builds use the same
pass limit. These are static findings from the executable identified in the
[Windows LAN reference](ordinary-missions.md#lan-file-server-slot).

Windows `_rand` at `0x00543cac` advances a 32-bit state by multiplying by
214,013 and adding 2,531,011, then returns bits 16 through 30.
`0x0048cb70` divides that 15-bit result by 32,767.0 at `0x00580118`,
multiplies by the requested bound and truncates. It clamps a result equal
to the bound to one below it. Replacing the divisor with 32,768 changes 126,
4, 28 and 2 of the 32,768 raw inputs for bounds 254, 12, 60 and 5 respectively.

| Initial state | First four raw draws | Mask bytes in draw order | Mask |
| ---: | --- | --- | --- |
| 7 | 61, 17422, 15215, 7040 | 1, 136, 118, 55 | `0x37768801` |
| 123456 | 9977, 22818, 10150, 16017 | 78, 177, 79, 125 | `0x7d4fb14e` |

The Windows normal sampler at `0x0048cbc0` uses the same divisor for each
of twelve `_rand` draws and stores the running sum as binary32 on each
iteration. Static inspection on macOS establishes the call order and
arithmetic. The mask table is calculated from the inspected instructions.

`GenerateSimpleStartingMissionA` `0x0815a520` and B `0x0815a450` draw
an employer and a low-security type-2 target. If they share an owner, the
next iteration redraws both. The target's low-security filter checks enabled
proxy/firewall and trace action at most 7. The helpers call the single-file
theft or deletion constructor directly, then set viewing rank to 2 if it
returns an offer. They retain the constructor's acceptance rank and other
terms. When the child returns null the helper returns without another attempt.

Native `WorldGenerator::GeneratePlayer` at `0x08155e70` sets Uplink rating
zero. The initial 20 attempts and scheduled type 2 both call
`MissionGenerator::GenerateMission()` at `0x0813ef70`, which reads the
Player rank. The type-7 membership fee tests positive rank before its debit and
notice. Registration `Script33` at `0x08060ea0` sets rank one and creates the
starting bank account after the opening loop.

The standalone [opening calendar](../content/sessions.md#session-starting-date-and-world-warm-up)
starts default world construction at midnight on 24 February. It runs the
supported recipient and scheduler updates before each daily calendar step,
then interleaves the type-1 theft and type-2 deletion starter constructors with
the next gate draw. The standalone uses deterministic game dates and the
portable RNG. It does not sample native real-time `Date::Update` during setup.
The default begins its first sweep one second after midnight to match the
captured retail tick. Midnight events can run before the first hour draw
without changing the strict scheduler gate. The initial and recurring offers
and fee events see the opening rank. Opening interest evaluates the existing
loan rule against an empty Player account list. Before saving the prepared
session the standalone installs the rank supplied by the initializer for the
registered agent.

The initial 20 offers still precede ordinary officials. A starter with no
possible distinct low-security pair yields no offer in the standalone. The
native loop can fail to terminate with that pool. The saved date, queue, files,
offers and RNG describe the supported opening and restore without replay.

#### Linux warm-up calendar replay

A Ghidra replay of the pinned Linux x86 program ran the calendar loop
inside `Game::NewGame` from `0x0805b8a7` to its loop exit at
`0x0805b9af`. The native instructions set the March deadline, advance
the calendar through 30-day months, dispatch both starter gates and
compare the final date. The probe supplied the portable RNG sequence at
libc `rand`. Ghidra's emulated `FISTP` rounded some scaled values up
despite the native truncate control word, so the probe set the conversion
result to `(raw * bound) >> 31` before resuming the native code.

The native and standalone runs shared synthetic callbacks. Each world
update consumes one draw, a theft starter consumes one, and a deletion
starter consumes two. The native fixture advances the clock one second
on the first update, matching the shipped calendar's initial offset.
The replay compares the date and draw cursor after every callback and
the final RNG state.

| Seed | World updates | Theft starters | Deletion starters | Last draw | Final date |
| ---: | ---: | ---: | ---: | ---: | --- |
| 32 | 30 | 7 | 4 | 165 | 24 March 13:21:01 |
| 7 | 29 | 7 | 9 | 170 | 24 March 00:14:01 |
| 123456 | 30 | 7 | 6 | 169 | 25 March 03:21:01 |
| 22852 | 31 | 8 | 7 | 177 | 24 March 00:00:00 |

All 175 callback checkpoints matched. The last case starts one second
earlier to arrive at midnight. It runs both starter calls at the
deadline and exits without a further world update. The
`session-start-date-contract` checks this case and the seed-32
overshoot against the bundled calendar. The replay covers the warm-up
loop after construction with the synthetic callback inputs above.

#### Windows warm-up calendar replay

The [pinned Windows x86 build](#windows-opening-rng-and-scheduler)
sets the 24 March 2010 midnight deadline at `0x00437a53` and compares
the world date against it at `0x00437b88`. A macOS diagnostic
interpreted the executable's loop instructions and its Date helpers
for month, day, hour, minute and comparison. It supplied the Windows
CRT stream at the bounded draw call. The world update and two starter
bodies used the same synthetic draw counts as the Linux calendar
replay above. The first update supplied a one-second offset unless
the fixture tested exact deadline equality.

| Initial state | World updates | Theft starters | Deletion starters | Draws | Final date |
| ---: | ---: | ---: | ---: | ---: | --- |
| 7 | 30 | 5 | 6 | 167 | 24 March 06:44:01 |
| 42 | 30 | 4 | 9 | 172 | 24 March 04:48:01 |
| 123456 | 30 | 5 | 6 | 167 | 24 March 19:37:01 |
| 161803 | 30 | 7 | 8 | 173 | 24 March 05:30:01 |
| 271828 | 29 | 3 | 8 | 164 | 24 March 00:56:01 |
| 314159 | 30 | 5 | 6 | 167 | 24 March 03:15:01 |
| 1296 | 30 | 6 | 6 | 168 | 24 March 00:00:00 |
| 13 | 31 | 6 | 4 | 169 | 24 March 21:58:01 |

The bundled `session_start_date.lua` matched all 334 callback
checkpoints and all eight final RNG states with an adapted host draw.
Mapping the Windows sample to the portable range with a divisor of
32,767 and a cap at the portable maximum reproduced all 98,304
bounded results for the three calendar bounds. At state 13, sample
18,022 gives 33 minutes on draw 35. Dividing by 32,768 gives 32
minutes and leaves the final date one minute earlier. State 1296
reaches the deadline exactly and exits after both starter gates.

This comparison checks the calendar loop on supplied callback inputs.
A continuous Windows run still needs the draw effects of world
construction, the live scheduler and the actual starter constructors.

#### Linux starting queue replay

Ghidra emulated the pinned Linux x86 scheduler constructor, starting
notifications at `0x0816b5a0`, and the inquiry seed in
`Run_Act1Scene1` at `0x0814d4c0`. A standalone probe ran the
bundled initial scheduling and plot rules on a staged copy of a
generated world dated 24 February 2010. Both used raw draw 1,144,701,458
for the inquiry's bound-12 hour. Both retained phase (0, 0), Revelation
0.2, and the same ten insertion positions and run dates. The seven
24 February callbacks sorted as 1, 2, 3, 4, 6, 8 and 9. Types 5 and 7
followed at 01:01:01 on 1 March, and the inquiry was last at 06:00:00
on 25 March. The inquiry consumed the only draw in both queue setups.

The native scheduler at `0x08169ce0` dispatched nothing at the current
head's exact date. One second later it ran the due batch in order. A
synthetic callback queued an overdue successor in each of the two passes.
The first successor joined the second pass, and the second stayed queued
for the next sweep. The monthly pair and inquiry also waited past
equality. The standalone `session-clock-contract` covers that same
two-pass limit and saved carryover with a selected scene provider.

A second native run let the actual type-2 handler at `0x0816cf80`
run against a mission factory that returned no offer. The handler
advanced the 24 February midnight event to noon. The noon event waited
at equality. At 05:10:01 on 25 February, the two scheduler passes ran
the overdue noon and midnight events and left 25 February noon queued.
The bundled mission deadline rule produced all three successors from
the same event dates. The probe substitutes the other notification
bodies and the inquiry callback, so this comparison covers their
scheduling and the type-2 recurrence with a null offer.

#### Windows starting queue comparison

The [pinned Windows x86 build](#windows-opening-rng-and-scheduler)
creates the world at midnight on 24 February 2010 (`0x004d3c19`).
Its starting notification callback at `0x00489f00` gives types 1, 2,
3, 4, 6, 8 and 9 that date, and types 5 and 7 the first of the next
month at 01:01:01. The insertion routine at `0x0042ef50` inserts before
the first strictly later date. Tied events retain their insertion order.

The campaign initializer calls `Run_Act1Scene1` at `0x00498ae0`. It
sets Revelation to 0.2 and schedules Act 1 scene 2 on 25 March 2010
with one bounded hour draw. The Windows raw samples 0, 17,422 and
32,767 give hours 0, 6 and 11 with bound 12. On the middle sample
the initial queue's ten dates and positions match the Linux replay above.

The Windows notification dispatcher at `0x0048bc30` uses the following
recurrences, calculated from the dispatched event's date. An NPC
dispatch can also queue a separate Agent attempt.

| Kind | Handler | Recurring successor |
| ---: | --- | --- |
| 1 | `0x0048ac40` | First of the next month at the same time |
| 2 | `0x00489c40` | 720 minutes later |
| 3 | `0x0048ae00` | 480 minutes later |
| 4 | `0x00489e10` | 1,440 minutes later |
| 5 | `0x0048b750` | Seven days later before day 22. From day 22, the first of the next month at 01:01:01. |
| 6 | `0x0048a460` | 480 minutes later |
| 7 | `0x0048b900` | One calendar month later |
| 8 | `0x0048af80` | 10,080 minutes later |
| 9 | `0x0048b2b0` | 43,200 minutes later |

A calendar replay of these recurrences runs no event at the initial
deadline and runs the seven midnight notifications one second later.
On 25 February at 05:10:01, pass one runs types 3, 6, 2 and 4. Pass
two runs 3, 6 and 2. Types 3 and 6 at midnight on the 25th remain
pending for the next sweep. The next type 2 is due at noon.
This is a replay of the static scheduling rules with the callback
effects stubbed.

#### Placement mask filtering

Linux revision `1792877132011:57ded7a6:8` confirms that
`Image::LoadTIF` `0x08175900` keeps the TIFF RGBA reader's bottom-up raster.
`Image::Scale` `0x081755c0` passes those rows to GLU before
`Image::FlipAroundH` `0x081756f0`. The order matters at the red-channel
threshold used by `GenerateValidMapPos`.

The standalone loader uses [the GLU filter port](image-transforms.md) in
that order. In the company-world fixture, a 1×358 mask with red value 1
at zero-based rows 308 and 309 yields red 1 at map row 271. Filtering
top-down yields zero there and would require another pair of coordinates. A direct
comparison of both orders with the same filter found zero red-channel
differences for the original and DEFCON masks from the Humble Linux x86
and macOS 1.6.9 datasets. All four source rasters were 256×256.

#### Scaled world placement

In the pinned Linux x86 program, `WorldGenerator::GenerateValidMapPos` at
`0x08155fd0` calls `NumberGenerator::RandomNumber(int)` at `0x08143e80`
with 593 for x and 314 for y. It repeats both draws while the red mask
channel is zero. It rejects land within one pixel on both axes of an
existing location, up to 32 occupied land samples. If all 32 are occupied,
the 33rd land sample is accepted. Water samples do not count toward that
limit.

InterNIC (`0x0815cb20`), the Uplink public server (`0x08161640`), and the
academic, Social Security and criminal databases (`0x0815cf60`,
`0x0815dbe0`, `0x0815e470`) call this routine directly. The stock market,
special sites, Uplink Internal Services, Test Machine and credits use the
same routine at birth. `GeneratePersonalComputer` at `0x081565f0` and
`GeneratePublicBankServer` at `0x08157500` call it through
`GenerateLocation` at `0x081564c0`. `GenerateVoicePhoneSystem` at
`0x08156190` calls it directly.

The default Lua providers `world.initialized-computers`, `world.population`,
`world.criminal` and `world.financial` now scale coordinate draws the same
way as the [company factory](ordinary-missions.md#scaled-company-placement-and-modem-digits).
They use the saved portable RNG and check locations captured on the current
candidate. The ordered-service fixture derives its coordinates from the
portable samples, rejects the first water point and checks the credential
and cursor draws between sites.

##### Linux opening through Government services

A read-only Ghidra replay of the pinned Linux x86 binary starts at
`Game::NewGame` `0x0805b6f0` and follows `GenerateSpecifics` `0x081625e0`
through Government's construction and the Criminal Database location.
The probe supplies portable raw values at libc `rand` and substitutes
allocation, app setup, scheduling, container access, mailbox publication
and UI construction. It uses the native map sampling and collision
branches in `0x08155fd0`. As in the [calendar replay](#linux-warm-up-calendar-replay),
it compensates for the emulator's integer conversion at `FISTP`. For
normal draws, the correction uses the observed binary32 intermediate
sum stores and rejects results near an integer boundary.

The replay records localhost at `(284, 73)` from `GenerateLocalMachine`
`0x081557a0`. The public constructor at `0x08159e60` places the server,
formats the address in reverse draw order, then consumes 12 raw values
for its trace-speed calculation. The Internal Services constructor
`0x08159230` requests its own location next.

| Input | Winning mask | Public Access location | Draws through Public Access placement | Internal Services location | Draws through Internal Services placement |
| --- | --- | --- | ---: | --- | ---: |
| Seed 12345, all land | `0x3882485c` | `827.534.599.239` at (369, 75) | 10 | `185.5.185.171` at (501, 75) | 28 |
| Seed 34872, all land | `0xfe13d259` | `24.531.957.309` at (475, 126) | 12 | `757.377.259.319` at (273, 258) | 30 |
| Seed 34872, water at (475, 126) | `0xfe13d259` | `149.283.24.531` at (183, 300) | 14 | `218.840.757.377` at (189, 81) | 32 |

Seed 34872 first samples `(285, 73)` and rejects it beside localhost.
Internal Services then writes bank capacity, file records, log sources and
the admin account in that order. Central Mainframe at `0x081587f0`
follows the same sequence with its own parameters and uses
`GenerateComplexPassword` at `0x0813fe10`. The native replay observes
the first word selection at `0x0813fe19` and the separate selection
at `0x0813fe31` before mutation. The synthetic wordlist presents 3,750
populated slots and 50 vacant slots to the native lookup.

| Input | Central Mainframe location | Draws through Central Mainframe placement | Draws at LAN entry |
| --- | --- | ---: | ---: |
| Seed 12345, all land | `542.934.764.310` at (391, 18) | 246 | 480 |
| Seed 34872, all land | `697.867.527.892` at (197, 80) | 240 | 504 |
| Seed 34872, water at (475, 126) | `891.128.58.822` at (117, 50) | 228 | 371 |

The LAN wrapper at `0x08155110` selects level zero for Government's
size of five. `LanGenerator::GenerateLAN` `0x0812d5c0` places the LAN
before `GenerateLANCluster` `0x0812d2f0` builds and rotates the graph.
The replay executes the native node constructors and the merge at
`0x08125c80`, including the second threshold draw for each wire.
In the mixed case, choice 5 yields seven nodes and six wires. The
guarded terminal retains subnet references 1, 2 and 3 after the merge.

| Input | LAN location | Layout choice | Quarter-turns | Draws through merge | Draws through LAN contents |
| --- | --- | ---: | ---: | ---: | ---: |
| Seed 12345, all land | `820.276.626.883` at (495, 188) | 1 | 3 | 503 | 686 |
| Seed 34872, all land | `587.636.566.237` at (366, 130) | 4 | 0 | 531 | 739 |
| Seed 34872, water at (475, 126) | `670.153.226.813` at (146, 272) | 5 | 0 | 403 | 580 |

After the LAN, `GenerateCompany` calls `Company::Grow(0)` at
`0x0815a937`. The February quote and eleven historical quotes
consume 23 draws. The Criminal Database constructor `0x0815e470`
then places its fixed address `785.234.87.124` at (568, 91),
(383, 281), or (117, 38) on draws 711, 764, or 605 respectively.
The replay stops at that location's insertion.

The [financial opening check](../../tests/financial_opening.cpp)
matches the mixed case's three file banks, admin accounts and ordered
logs before warm-up. It also compares the LAN nodes, wire anchors,
discovery thresholds, subnet references, initial stock history and
Criminal Database location against the [captured vector](../../tests/fixtures/opening_government_services.txt).
The normal session path checks the winning mask and the first two
Government locations after warm-up, then saves and reopens.

###### Linux opening through the fixed record hosts

The same native replay continues through the Criminal, Social Security
and Academic database constructors at `0x0815e470`, `0x0815dbe0` and
`0x0815cf60`, then through InterNIC at `0x0815cb20` and the stock market
at `0x0815c020`. It records the account fields passed to
`Record::AddField` and the InterNIC password supplied to
`PasswordScreen::SetPassword`. UI calls, including the stock market
screen's text formatting, use stand-ins. The native constructors
still place the hosts and run both password generators on the same
supplied draw stream. See [record database password draws](password-administration.md#record-database-password-draws).

| Input | After Criminal | After Social Security | After Academic | After InterNIC | After stock market | Protovision location |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Seed 12345, all land | 726 | 731 | 736 | 739 | 742 | (173, 140) at draw 744 |
| Seed 34872, all land | 783 | 788 | 793 | 796 | 799 | (219, 200) at draw 801 |
| Seed 34872, water at (475, 126) | 624 | 629 | 634 | 637 | 640 | (258, 125) at draw 642 |

The [opening fixture](../../tests/fixtures/opening_government_services.txt)
matches the mixed case's five locations, login settings, security
systems and account order before warm-up. It also checks the
`Social Security = -1` field on the Social Security login records, the
separate InterNIC password challenge and the stock market's level-10 guest.
The placement at `0x0815bc91` in `GenerateProtoVision` checks that the
next location still uses the recorded stream.

###### Linux opening through Protovision

The mixed-terrain replay continues from that location into
`GenerateProtoVision` at `0x0815bc50`. It calls `GenerateCompany`
`0x0815a770` with type 2, size 20, growth 10 and alignment 0.
The company creates Public Access, Internal Services, Central Mainframe,
the LAN and one access terminal before backfilling its stock history.
The test compares those services before warm-up.

| Protovision service | Native address and position | Draws through placement |
| --- | --- | ---: |
| Public Access | `650.833.486.165` at (581, 187) | 648 |
| Internal Services | `319.934.750.239` at (331, 148) | 666 |
| Central Mainframe | `746.665.258.834` at (446, 260) | 899 |
| LAN | `86.324.523.917` at (126, 16) | 1,144 |
| Access terminal | `48.568.588.442` at (177, 123) | 1,494 |

The level-two constructor `0x0812cad0` takes choice 0 on draw 1,145.
`GenerateModem` at `0x08127150` creates `08378-322466` at (218, 154).
The final native merge at `0x08125c80` leaves the dial-up location
linked to node 3 in Protovision's LAN. The radio clue passed to
`HideData` at `0x08126660` identifies receiver 14's 153.4 GHz channel
at terminal 11. The probe captures that clue at the call and substitutes
the screen text append. After the merge there are 18 nodes and 17 wires
at draw 1,248. The LAN's files, logs and admin word finish at draw 1,488.

The [Protovision fixture](../../tests/fixtures/opening_protovision.txt)
checks the locations and LAN contents, ordered nodes and wires, modem
link, radio clue, bridge and authentication controls, and initial stock
history in the standalone opening. Stock backfill finishes at draw
1,517 in the native replay. `GenerateOCP` at `0x0815b950` then
places `265.125.767.1` at (530, 221) on draw 1,519.

###### Linux opening through the Player connection

The mixed-terrain replay continues from OCP through the rest of
`GenerateSpecifics`. It executes the stock updates for OCP
(`0x0815b950`), Steve Jackson Games (`0x0815b650`) and Introversion
(`0x0815ae30`), followed by the Uplink company at `0x081622c0`.
The mailbox calls give those three companies their own notice sites
and give Uplink its Internal Services address. Introversion is unlisted
and draws its password after stock initialization.

| Fixed site | Native address and position | Draws through setup |
| --- | --- | ---: |
| OCP | `265.125.767.1` at (530, 221) | 1,542 |
| Steve Jackson Games | `849.23.459.24` at (499, 247) | 1,567 |
| Introversion | `128.128.128.128` at (31, 115) | 1,595 |
| Uplink Public Access | `234.773.0.666` at (117, 273) | 1,597 |
| Uplink Internal Services | `128.185.0.8` at (140, 223) | 1,610 |
| Uplink Test Machine | `128.185.0.4` at (584, 209) | 1,612 |
| Uplink Credits | `128.185.0.2` at (222, 81) | 1,614 |
| Player bank | `265.858.261.200` at (536, 40) | 1,626 |

`BankComputer::BankComputer` at `0x081096f0` draws the initial
account cursor of 567,532 on draw 1,621. The bank administration
password follows. The fixture checks the empty pending bank and
the separate password and cypher challenges. The normal standalone
session supplies the bank and Internal Services cypher facts before
publishing the ready session.

The replay supplies scratch actor and route storage and substitutes
catalog publication, gateway provisioning and screen construction.
`GeneratePlayer` at `0x08155e70` resets the route to localhost, adds
Uplink Public Access and calls `Connection::Connect` at `0x08120520`.
The native call records type 4 at localhost with source `LOCAL` and
the destination in its first data field. Uplink gets type 2 with source
`127.0.0.1`. Both records belong to `PLAYER`. The cursor stays at
1,626 through the connection and into `GenerateRandomWorld`.

On the startup fixture's prefix and suffix lists, the first ordinary
company consumes 40 draws for its two names and three normal values.
The retained name is Prefix60 Research with type 2, size 19, growth 9
and alignment 10. Its Public Access address, `252.361.705.602` at
(4, 169), is inserted at draw 1,672.
The [late fixed-site fixture](../../tests/fixtures/opening_late_fixed_sites.txt)
checks the placements, initial stock and account records, bank seed and
first ordinary company. The macOS opening check compares both connection
records in the ready world and verifies the public-server logs on reopen.

###### Linux opening through the ordinary companies

The same Linux x86 GOG image and seed 34872 supply a continuous
`GenerateRandomWorld` (`0x0815abb0`) replay with the synthetic map, company
prefixes and suffixes, and password words used for the fixed sites.
`GenerateCompany` at `0x0815aab0` draws a separate name for the length
check and retains the second result, then draws size, growth and
alignment. Its service constructors register Public Access, Internal
Services, Central Mainframe and LAN locations, plus access terminals
when the LAN generates one. LAN builders can register dial-up endpoints.
`Company::Grow(0)` initializes the stock history after service construction.

The 30th company's stock initialization completes at draw 25,547 with
portable RNG state 1,777,246,145. The replay stops at the first bank
company constructor. The
[ordinary company fixture](../../tests/fixtures/opening_ordinary_companies.txt)
records the retained company order, attributes, 134 ordered service
locations and 12 stock quotes per company. It also records the eight
dial-up locations and their owning LAN and modem node. The
`financial-opening-contract` compares these outputs before warm-up.
Ordinary company file contents, individual background log sources, full
LAN graphs and the standalone cursor at the bank handoff are outside
this comparison.

###### Linux opening through the bank companies

The same synthetic Linux opening reaches `GenerateCompany_Bank`
(`0x0815a9a0`) at draw 25,547 with portable RNG state 1,777,246,145.
`NameGenerator::GenerateBankName` (`0x081409b0`) jumps to the shared company
name generator, which removes a prefix for both the length-check name and
the retained name. The bank wrapper truncates the three normal values
before calling `GenerateCompany` and then adds an International Bank
through `GeneratePublicBankServer` (`0x08157500`).
The first two companies exhaust the four prefixes left by the ordinary
companies. A pre-population snapshot matched their account cursors and
the RNG state at bank entry.

`NameGenerator::LoadNames` (`0x0813ff40`) reloads the prefix resource when
that list is empty. On the third bank, at draw 27,201, the synthetic
prefixes reload in their source order and produce `Prefix27 Research`
again. `World::CreateCompany` (`0x08170a40`) inserts that second record.
`BTree<Company*>::PutData` (`0x08172b80`) descends left on an equal key
and `LookupTree` (`0x08172390`) returns on the first equality.
Internal Services, Central Mainframe and LAN look up the company by name
and use the earlier ordinary company's size 16. The bank company keeps
its own size 3 for stock initialization. The same pattern recurs in the
seventh bank, where the three service constructors use size 18 and the
bank company keeps size 5. Each repeated company adds a mailbox with
the same name as its earlier counterpart. `World::CreatePerson` (`0x08170be0`) inserts each mailbox in the person
tree. `BTree<Person*>::PutData` (`0x081729c0`) descends left on equality.

The replay model preserves first-match company lookup and supplies the
synthetic resource reload. After the seventh bank it reaches the first
`GeneratePerson` call at draw 31,091 with portable RNG state 1,081,922,769.

| Bank | Retained name | International Bank address | Initial account cursor | Ending draw |
| --- | --- | --- | ---: | ---: |
| 1 | Prefix35 Systems | 752.479.89.711 | 448231 | 26,421 |
| 2 | Prefix25 Systems | 855.572.706.571 | 638388 | 27,201 |
| 3 | Prefix27 Research | 609.898.259.596 | 936760 | 27,957 |
| 4 | Prefix18 Research | 264.73.92.224 | 194095 | 28,694 |
| 5 | Prefix8 Systems | 39.420.917.27 | 820194 | 29,508 |
| 6 | Prefix30 Research | 158.172.187.733 | 600011 | 30,296 |
| 7 | Prefix29 Research | 101.601.614.536 | 939626 | 31,091 |

The [opening bank fixture](../../tests/fixtures/opening_bank_companies.txt)
checks all seven companies' attributes, service locations, stock quotes,
bank challenges and LAN modem registrations in the default macOS opening.
The first-save check compares the company and mailbox records after reopen.
A standalone snapshot before population creation matches all seven account
cursors above and the RNG state 1,081,922,769 at the population handoff.

###### Linux first person before record creation

The same replay enters `WorldGenerator::GeneratePerson` (`0x08156cc0`)
on draw 31,091 and supplies the startup fixture's fore- and surname
lists to `NameGenerator::GeneratePersonName` (`0x081406a0`). The
constructor generates the personal computer and phone, truncates the
age draw, assigns photo and voice, inserts the person, and resets the
connection. The replay stops at the call to
`RecordGenerator::GenerateRecords` (`0x08156e43`).

Both the native replay and a standalone snapshot before record creation
produce Robin Surname3, age 35, photo 11, and voice 3. Both host fields
are `53.158.905.80` and the phone is `(03204)513204`. The native replay
calls the record generator at draw 31,125. Both streams reach RNG state
155,982,744 at the record boundary.

###### Linux opening through the population

`RecordGenerator::GenerateRecords` (`0x081549f0`) runs Social Security
(`0x08153260`), Criminal (`0x08154470`), Academic (`0x08153a00`) and
Financial (`0x08152980`) in that order. The replay executes those
constructors for all 50 ordinary people and 30 Agents and records their
field writes.
The scratch model supplies the computer-name tree index and standard
library string streams. `GenerateCompanyUplink` calls
`Computer::SetIsTargetable` (`0x08109a10`) at `0x0816232c`, so Uplink
International Bank is absent from the seven eligible banks.

| Record completed | Draw | Portable RNG state |
| --- | ---: | ---: |
| Social Security | 31,130 | 1,986,480,482 |
| Criminal | 31,192 | 3,768,264,983 |
| Academic | 31,231 | 502,467,210 |
| Financial | 31,283 | 1,827,399,271 |

Social Security inserts by the identifier field. Criminal and Academic
insert by Name. `GetRandomComputer` (`0x0815a0d0`) selects
`609.898.259.596` at draw 31,232. `Person::CreateNewAccount`
(`0x08164460`) creates account 1508568 with balance 7,289 and loan zero.
The separate bank login has security 3. The person's credit rating is 12.
The first account's history pass makes no log entries.

The standalone snapshots match the birth and four record cursors for every
ordinary person, plus the fields, account balances, loans and transaction
counts at account birth. The last financial record finishes at draw 40,601
with portable RNG state 2,348,421,542. The native replay then reaches
`GenerateAgent` (`0x08156780`). That constructor draws both the person's
name and alias twice for its length checks. It sets the Uplink rating before
record generation. The standalone snapshots match all 30 Agent births,
aliases, Uplink ratings, record fields, account results, transaction counts
and record cursors. The last financial record ends at draw 47,467, with
portable RNG state 3,869,200,301. The replay stops at the first initial
`MissionGenerator::GenerateMission` call (`0x0813ef70`).

The [population fixture](../../tests/fixtures/opening_population.txt) checks
all 80 births, database records, accounts and bank logins before warm-up.
It also checks each Agent's alias and Uplink rating. The fixture retains the
trailing line breaks in convictions and college fields.

###### First Linux opening employer

`WorldGenerator::GenerateRandomWorld` calls `MissionGenerator::GenerateMission`
at `0x0815ac03` 20 times. Both openings reach the first attempt at draw
47,467, state 3,869,200,301, for synthetic mixed-terrain seed 34872.
The replay reads the rank-zero weights from `0x081b8580 + type * 0x60`
and runs the compiled `Probability::GetValue` at `0x08055f30`.
Draw 47,468 selects the theft family.

`WorldGenerator::GenerateSpecifics` calls `World::CreateCompany(char*)`
at `0x08170d70` for Player. `GeneratePersonalComputer` calls the same
factory at `0x08156656` for each personal owner. The factory inserts each
owner into the world company tree at `World+0x370` through
`BTree<Company*>::PutData` at `0x08172b80`. The plain constructor sets
the type at `Company+0x17c` to zero at `0x081031b2`.

`GetRandomCompany` at `0x08154c80` samples the full name index from
`0x08162990`, resolves the key through `World::GetCompany`, and rejects
type zero at `0x08154d8a`. This leaves Player, the 80 personal owners,
and repeat company names in the 124-position draw extent. A repeat key
resolves to its first registration. At draw 47,469, zero-based slot 81
selects Prefix49 Systems. On attempt two, slot 100 draws Robin Surname113
and rejects the type-zero owner. Draw 47,550 selects Prefix12 Systems
from slot 58.

The earlier 43-company scratch model omitted the plain company overload.
Its employer comparisons across the initial 20 attempts are superseded.

###### First two Linux opening offers

The full-index replay executes the single-file theft constructor
(`0x0813cfb0`) and the ALL-deletion constructor (`0x0813b820`) through
`CompanyUplink::CreateMission` at `0x08103920`. The model supplies the
company and computer tree contents and uses the compiled selectors and
file constructors.

| Attempt | Employer | Objective | Payment and maximum | Viewing and acceptance ranks | Creation date | RNG after publication |
| --- | --- | --- | --- | --- | --- | --- |
| 1, single-file theft | Prefix49 Systems | `Pre-data-10679` at `299.201.327.357` | 2,000 and 2,200 | 2 and 2 | 23 Feb 2010 22:53 | draw 47,547, state 563,099,750 |
| 2, ALL deletion | Prefix12 Systems | Scientific data at `805.218.624.413` | 7,200 and 7,920 | 5 and 6 | 21 Feb 2010 20:25 | draw 47,762, state 1,624,894,229 |

For the first offer, `GetRandomLowSecurityComputer` at `0x0815a400`
rejects 14 candidates before choosing Prefix18 Research Internal Services
at draw 47,485. The second offer targets Prefix39 Systems and creates ten
scientific files.

###### Linux complete initial batch and company officials

The full-index replay publishes 19 offers in 20 attempts. Attempt 15
produces no offer. The compiled board insertion and standalone publication
give the same order, numbering the offers by publication:
1, 4, 16, 3, 8, 14, 12, 9, 10, 13, 11, 2, 7, 5, 18, 15, 19, 17, 6.
The offers agree on employer, type, target, date, payment, maximum and
viewing and acceptance ranks. The sampled objectives include criminal,
Social Security and academic changes, bank balance and loan queries, and
named or ALL file jobs. Both ALL-theft offers point to the same delivery
addresses in both runs. Attempt 19 picks Ada Surname0 from the 33
academic records matching `University ! None ; University - 1`.
Both runs reach draw 49,371, state 3,225,708,613, at `0x0815ac0d`.

`GenerateRandomWorld` converts the company tree to preorder and excludes
Government, Uplink and Player from assignment. For each remaining
company, it calls `GetRandomPerson` at `0x08156ed0` twice, then stores the
director at `0x08102f00` and the administrator at `0x08102e40`. The
replay supplies the captured company and actor trees and executes the
native selector, including the targetability and status checks. The
standalone opening picks the same 242 names for 121 companies, including
repeated bank names and personal computer owners. Ada Surname63 is the
first company assigned, with Robin Surname2 as director and Ada
Surname136 as administrator. Both runs leave the phase at draw 49,613,
state 3,803,943,664.

###### Linux authored Sample Company handoff

For the same opening seed, both runs load `data/lans/sample.txt` from the
Linux retail patch data. The member SHA-256 is
`59581d39bfa4a13903c5624b327856ce47b6f0f11b0aac042c7dd6e7105e57fc`.
`GenerateAll` enters `LoadDynamics` at `0x081556e0` with draw 49,613.
It lists `data/lans/` for `.txt` and calls `LanGenerator::LoadLAN` at
`0x0812da90`. The native replay supplies the archive stream and executes
the loader's header, reservation, company construction and officer calls.

The header reserves `127.432.543.123` at (20, 20). The size, growth and
alignment draws reach `GenerateCompany` at draw 49,649 with values
26, 5 and 3. The growth draw is about 5.657 before the native truncating
`FISTP` at `0x0812ded3`. The x86 p-code emulator rounded that store to
6. The replay records the truncated result of 5 and preserves the original
RNG state.

| Generated facility | Address | Map position |
| --- | --- | --- |
| Public Access | `157.439.292.360` | (444, 76) |
| Internal Services | `914.933.673.608` | (428, 215) |
| Central Mainframe | `267.371.151.189` | (327, 251) |
| Generated LAN | `395.937.233.352` | (44, 139) |
| Access Terminal | `693.468.833.495` | (325, 165) |

The facility addresses and positions match. Both runs assign Ada Surname64
as director and Robin Surname26 as administrator and reach draw 50,521,
state 3,034,503,859, before the authored LAN computer is constructed at
`0x0812df83`.

The replay continues through the slot parser, `LanCluster::Merge` at
`0x08125c80`, and the authored databank, log and account constructors.
The resulting topology matches all 16 node kinds, positions, visibility values
and discovery thresholds. Subnet counts and the lengths of the two
terminal notes also match. All 17 links agree on endpoints, visibility,
discovery thresholds and difficulty, and both anchors. The native run
reaches the `LoadDynamics` epilogue at `0x0815576a` on draw 50,854,
state 2,871,208,869. Standalone leaves the authored loader at the same
state.

###### Linux opening plot-company construction

`Game::NewGame` calls `PlotGenerator::Initialise` at `0x081514f0`
after `LoadDynamics` returns. The replay follows the compiled company
and terminal constructors with the same resource and world inputs.
The bundled [company rule](../../packs/org.hackerelite.base/scripts/company_world.lua)
uses the same order through `preparePlotCompanies`.

| Phase | Native entry | Draw at return | Portable RNG state |
| --- | --- | ---: | ---: |
| ARC | `0x08150dc0` | 51,700 | 1,332,716,777 |
| Andromeda Access Terminal | `0x08151140` | 51,706 | 4,269,375,067 |
| Arunmor | `0x08150a30` | 52,504 | 1,349,672,678 |
| Darwin Research Associates | `0x08150750` | 53,292 | 3,406,742,419 |

All 32 generated site addresses and positions match in construction order,
including the Andromeda terminal at `860.736.466.184` (171, 162). Both
runs assign the same directors and administrators to ARC, Arunmor and
Darwin. The standalone stock-initialization cursors match the three
company returns. Native reaches `0x0815151a` with the same RNG state
as standalone after world construction.

###### Linux scene 2 deadline after plot-company construction

Continuing the seed-34872 replay through `Run_Act1Scene1` at `0x0814d4c0`
consumes draw 53,293. Raw value 205,706,978 scales to 1 with bound 12.
The compiled date instructions pass 25 March 2010 at 01:00:00 to
`UplinkEvent::SetRunDate` and submit Act 1 scene 2 to the scheduler.
The standalone startup path uses the same hour and retains that scene
as insertion 10. Both leave the initializer at RNG state 3,082,710,774.
The native replay captures the scheduler call and ends before the first
world update. The standalone schedule enters warm-up with seven earlier
midnight notifications and two monthly callbacks due on 1 March.

###### Linux first warm-up computer activity

The seed-34872 standalone sweep starts at 00:00:01 on 24 February 2010.
At that date the native replay calls the compiled `Computer::Update` at
`0x08109de0` for each computer in the constructed world. It rebuilds the
native computer-name preorder from the recorded registrations. The
location roster contains 407 entries, and all 393 computers run in the
same order in both traces.

Exactly 132 databanks admit a file-creation draw. Two of the recorded
constructor lists include file insertions that exceed the bank's free
space. Applying native first-free placement leaves 13 files at
`159.397.614.237` (capacity 77) and 12 files at `943.833.893.757`
(capacity 63), matching standalone. Both banks remain eligible for the
file-creation check. The other computer file counts agree directly.

The 132 file checks and 393 log checks consume 525 draws. No check
creates a file or log in this sweep. Both traces leave computer activity
at draw 53,818, RNG state 2,292,741,858. Person and scheduled-event
dispatch begin after this boundary.

###### Linux first scheduled company growth

The standalone first scheduled callback enters company growth at the
post-computer RNG state, 2,292,741,858. From that state the native replay
runs `NotificationEvent::ApplyMonthlyGrowth` at `0x0816d050` against the
128 constructed company records. It executes the native company preorder
loop, `Grow(30)` and `VaryGrowth`, and captures the successor passed to
the scheduler. The replay evaluates the size conversion at `0x08102d84`
with the binary's truncation rule.

Both runs reach draw 57,796, state 4,144,220,411. The ending size, growth,
stock month and all 12 quotes agree for every company, including the
type-zero personal owners and both repeated bank names. Both schedule
the next growth event at midnight on 1 March.

###### Linux first scheduled offer during warm-up

The first type-2 callback starts at draw 57,796 and calls the compiled
`NotificationEvent::GenerateNewMission` at `0x0816cf80` with the game
running and the opening Player rank still zero. Both runs publish an
ALL-files theft offer from Prefix39 Systems for `369.938.597.229`,
with delivery at `509.520.226.580`. They agree on difficulty and viewing
rank 7, acceptance rank 8, payment 10,500 and maximum 11,550 credits.

The native mission constructor's year-1000 sentinel lets
`CompanyUplink::CreateMission` copy the live date, 24 February 2010 at
00:00:01. Standalone records the same date. The native insertion places
offer 20 before the 19 existing offers. Both runs consume 218 draws
and leave the callback at draw 58,014, state 2,367,556,832. Its successor
is due at noon on 24 February, twelve hours after the original deadline.

###### Linux first security and mission due checks

At draw 58,014, the type-3 callback at `0x0816cd70` traverses 394
computers, including the new delivery server, and visits 583 visible
log entries. The replay supplies captured constructor log records and
initially enabled devices to `Computer::CheckForSecurityBreaches`.
The native run makes no suspicion or credential writes. Standalone
retains the same log count, devices and credentials. Both schedule
the next check for 08:00 on 24 February.

The following type-4 callback at `0x0816c4c0` calls
`Agent::CheckMissionDueDates` once for the Player and finds an empty
assignment list. Both runs retain the offers and Player assignments
and schedule the next due check for midnight on 25 February. The two
callbacks leave the RNG at draw 58,014, state 2,367,556,832.

###### Linux first NPC dispatch, housekeeping and loan interest

The first type-6 callback runs `NotificationEvent::GiveMissionToNPC`
at `0x0816bcf0`. `WorldGenerator::GetRandomAgent` at `0x08156aa0`
builds a pool of 29 eligible Agents from the native person-name tree.
Both runs spend one draw selecting Robin Surname6 at rank 6. Neither
assigns an offer from the opening board, and both schedule the next
dispatch for 08:00 on 24 February.

The type-8 callback at `0x0816ca70` runs `Computer::ManageOldLogs`
on all 394 computers. The native run removes no log, news item or
offer. The standalone run also leaves those records intact. Both
schedule the next housekeeping check for midnight on 1 March.

The type-9 callback at `0x0816c590` finds no Player bank accounts before
registration. Neither run changes the financial records. Both schedule
the next interest check for midnight on 24 March. The matched first
sweep ends at draw 58,015, state 253,462,364, with 20 offers remaining.

###### Linux second warm-up entry and computer activity

The compiled calendar loop in `Game::NewGame` takes the verified
first-sweep RNG state and consumes four draws. The hour and minute
draws advance the date to 25 February 2010 at 00:27:01. Neither starter
gate calls its mission factory. At the start of the second sweep, both
runs have 20 offers and the RNG is at draw 58,019, state 708,713,157.

The native replay continues with the retained world and uses the calendar
result as the next activity input. Both computer passes cover 394 hosts
and consume 528 draws. The additional location draws select
`96.589.867.558` for `92.311.674.669` and `436.906.259.895` for
`267.371.151.189`. The compiled file-access log branch of
`Computer::Update` at `0x08109fd0` sets type 1 and appends
“Accessed File” at each recipient. Standalone adds the same log pairs.
Both end at draw 58,547, state 1,520,133,813, before scheduled events.

###### Linux second warm-up notification batch

The compiled scheduler at `0x08169ce0` runs types 3, 6, 2 and 4 in
the first pass at 00:27:01 on 25 February. Types 3, 6 and 2 follow in
the second pass. The queue replay supplies the previously recovered
recurrences for types 3, 4 and 6 and runs the native type-2 handler
with an empty mission factory. It leaves the next two midnight
callbacks queued for the following sweep.

A separate replay runs each compiled handler in that order on the
retained world. Both resets leave the RNG unchanged. Each NPC
dispatch consumes one draw and assigns no mission. The first selects
Ada Surname137 at rank 8 and the second selects Ada Surname32 at rank
6. The Player due check finds no assignments and queues the next
check for midnight on 26 February.

Both runs publish two offers dated 25 February at 00:27:01. The first
is a transfer trace from Prefix2 Systems for account 4076800 at
`752.479.89.711`, with Robin Surname27 as the completion answer.
It requires rank 5 and offers 5,700 credits with a 6,270 maximum.
The second is an ALL customer-data deletion from Prefix31 Systems
at `668.648.675.777`, with viewing rank 6, acceptance rank 7,
and payment of 7,200 with a 7,920 maximum. Both runs end at draw
58,826, state 1,545,002,831, with 22 offers and the next mission
generation due at noon on 25 February.

###### Linux first warm-up starter offer

The compiled calendar loop continues from draw 58,826. It advances
the date to 26 February 2010 at 00:42:01. The theft gate scales its
draw to zero and calls `GenerateSimpleStartingMissionA` at
`0x0815a520` on draw 58,829, state 2,263,183,332.

Both runs publish a single-file theft from Prefix46 Systems for
`Pre-data-35576` at `821.435.295.334`. The offer requires rank 2
to view and accept and pays 1,900 credits with a 2,090 maximum. The
native helper sets the viewing rank after publication. The offer
consumes 90 draws and brings the board to 23. The following gate
skips the deletion factory. Both enter the third sweep at draw
58,920, state 831,462,499.

###### Linux third warm-up computer activity

After the first starter offer, both computer passes traverse 394
hosts. There are 132 file checks and 394 log checks. All 526 checks
leave the file and log banks unchanged. Both runs reach draw 59,446,
state 2,529,962,608, before the third notification batch.

###### Linux third and fourth warm-up notifications

The compiled scheduler runs on the retained native world from the
third sweep onward. At 26 February 2010 00:42:01, both runs dispatch
types 3, 6, 2 and 4 in the first pass and types 3, 6 and 2 in the
second. Both select Ada Surname51 and Ada Surname114 for uptake and
assign neither an offer. Both generate an academic qualification job
and a transfer trace for account 4215730 at `264.73.92.224` with
Robin Surname2 as its answer. The batch ends with 25 offers at draw
59,537, state 2,007,513,487.

Both runs generate one more starter and enter the fourth sweep that
day at 21:53:01. The callbacks run in order 3, 6 and 2, then 3 and 6.
The mission offer is an ALL-files theft from Prefix27 Research.
It creates the same running delivery server at `289.474.198.476`.
Both NPC selections leave the board intact. The batch ends with
27 offers at draw 60,371, state 340,180,642.

The fifth sweep starts on 27 February at 19:54:01. Both runs
start at draw 60,375 with 395 computers and finish computer
activity at draw 60,902, state 1,888,215,536. Both run the first
security reset and select Robin Surname113 in the following NPC
dispatch.

###### Linux first NPC assignment during warm-up

The five-sweep replay reaches the first successful type-6 uptake.
Both runs assign offer 15, a single-file deletion from Prefix49
Systems, to Robin Surname113 at rank 4. Native
`Agent::GiveMission` at `0x08101cf0` receives the same offer
that the board removes. The attempt is due on 26 February at
09:00, one hour after the dispatch event's scheduled time. The
next NPC dispatch is due at 16:00 that day.

The attempt deadline is already past when the fifth sweep runs.
The native scheduler and standalone both reach it in the second pass,
after the Player due check and mission generation. The attempt enters
at draw 60,987, state 1,420,355,872.

The native `Agent::AttemptMission_DeleteFile` at `0x081009e0` checks
the stored `Pre-data-35915` objective on `984.202.481.313`. It
returns immediately because the objective is a single file. Both
runs consume the transfer from the Agent's queue without opening a
connection or changing the file bank. Both leave 27 available
offers and the RNG at draw 60,987.

###### Linux warm-up through the first NPC connection

The continuous native scheduler and standalone match 57 callback
entries from the third sweep onward. The traces agree on callback
order, scheduled dates and RNG at each entry. They also match the
RNG and offer count at every completed batch through the eighth sweep.
The replay includes recurring uptake and attempts that consume
single-file assignments without connecting.

The ninth sweep begins on 1 March 2010 at 15:41:01. Its first pass
includes company growth, offer expiry, the Player due check, mission
generation, the recent-hack check and the membership fee. Both runs
retain the same draw cursor through the batch's first pass. The
compiled monthly growth callback schedules April 1 at midnight.

In the second pass, both runs reach Ada Surname32's ALL-files theft
at `133.72.758.363` on draw 67,275, state 2,256,201,252. The compiled
`Agent::EstablishConnection` at `0x080ffab0` starts at the Agent's
home, `229.619.816.957`, then selects `997.760.242.982` and
`562.279.286.328` before appending the target. Standalone takes the
same four-hop route. Native route construction reaches draw 67,278,
state 1,019,492,020, at entry to `Connection::Connect`.

The native connection, cleanup and disconnect produce the same five
log pairs as standalone. The home records the route start, both relays
record the next hop, and the target records a connect and disconnect.
At the first relay, `997.760.242.982`, both runs keep the route entry in
the original bank and replace visible slot 9 with an Accessed File log
from `843.134.794.506`. Both mark the visible and original target connect
at slot 2 suspicious and leave the disconnect at slot 3 clear. The
native connection returns at draw 67,279, state 778,050,607.

The compiled theft consequence at `0x081226f0` publishes a type-4 report
for `133.72.758.363` on 1 March at 15:41:01. Both runs create the same
investigation offer from Prefix10 Research against Ada Surname32. It
targets the same computer, requires rank 7 to view and accept, and pays
11,000 credits. Both runs leave 30 offers at draw 67,310, state
3,339,248,473.

The following security reset raises both copies of the target's connect
log at slot 2 from suspicion 1 to 2. Native
`Computer::ChangeSecurityCodes` at `0x0810ac40` replaces the target's
admin password. The same computer's record bank changes in standalone.
Both spend seven draws and retain 30 offers at draw 67,317, state
3,054,169,366, before the next NPC dispatch.

###### Linux warm-up after the first connected theft

Native and standalone match a further 28 callback entries after the
first connected NPC attempt, bringing the continuous comparison from
sweep three to 85 entries. Each entry matches the scheduled date,
callback order and RNG state. Both end sweep twelve with 30 offers at
draw 69,886, state 3,657,384,046.

Both enter sweep thirteen on 4 March at 23:55:01, with 30 offers at
draw 69,890, state 1,457,999,940. The native computer pass creates
`com-data-91162` at `863.660.606.719` with size 7. The next ambient
writes produce size-9 `com-data-49821` at `706.729.145.634` and
size-8 `com-data-13192` at `857.837.818.968`. All three files
appear at the same hosts with the same sizes in the standalone
first save.

The comparison reaches 138 matched callback entries from sweep three
and retains the same RNG and offer count through sweep eighteen.
On 10 March at 04:23:01, both begin sweep nineteen at draw 74,617,
state 2,360,615,087, with 33 offers. Ada Surname32 takes the same
five-hop route toward the ALL-files deletion at `222.217.149.820`.
The native attempt reaches `DataBank::Format` at draw 75,153,
state 3,219,291,745. Both runs clear all 21 file entries and set the
pending deletion flag. The callback spends one more draw and leaves
33 offers at draw 75,154, state 2,444,604,802, ahead of the next security
reset.

###### Linux warm-up after the first ALL-files deletion

On sweep nineteen, the scheduled security check raises the visible and
original connect logs at `222.217.149.820` from suspicion 1 to 2. Both
runs publish a type-3 report for that host dated 10 March 2010 at
04:23:01, with a single space as its second data field. In the Linux
binary, `Computer::CheckForSecurityBreaches` at `0x0810aec0` clears
the deletion flag before changing credentials. Standalone also clears
the flag. Both reach the next callback with 33 offers at draw 75,158,
state 499,815,973.

The paired traces match the scheduler entries and NPC attempts through
sweep twenty-one. This includes Ada Surname96's ALL-files theft at
`181.429.610.216` on 11 March and Ada Surname81's ALL-files deletion
at `805.218.624.413` on 12 March. Both end sweep twenty with 33
offers at draw 76,205, state 1,687,277,764. Sweep twenty-one ends with
34 offers at draw 77,046, state 1,156,765,226.

In sweep twenty-two, `ConsequenceGenerator::ComputerHacked` calls
`MissionGenerator::Generate_TraceHacker` at `0x081343b0` after the
security check at `993.531.330.490`. The offer targets Ada Surname51
for Prefix32 Research. It matches the standalone first save on the
target host, employer, difficulty 7, view rank 7, acceptance rank 9,
and payment of 12,600 credits with a 13,860 maximum. Both runs leave
35 offers at draw 77,666, state 883,690,493, before the next dispatch.

The continuous comparison from sweep three matches all 258 scheduler
entries, including 51 NPC attempt recipients. It also matches the
RNG and offer counts at all 29 completed batches and the entry
cursor for all 13 starter factories. In the last sweep,
`NotificationEvent::CheckRecentHackCount` at `0x0816c330` advances
its 22 March 01:01:01 deadline to 1 April at the same time. The
membership fee is first in the queue at that shared deadline. The
calendar then reaches the 24 March cutover at 00:55:01 in both runs.
Both retain 39 offers at draw 84,947, state 2,894,548,238.

###### Linux pre-registration update and account allocation

The replay runs the compiled computer and scheduler callbacks at the
cutover date. This update leaves 38 offers at draw 85,546,
state 3,853,509,525. The 11 pending event kinds and dates, including
their order at equal dates and the Agent due to attempt a mission,
match the standalone first save.

The replay then invokes the compiled Player-bank allocator
`BankComputer::GenerateUniqueAccountNumber` at `0x081091b0`.
It finds no collision and advances the cursor from 567,532 to
685,964 in one draw. That is the account in the standalone first
save, with matching RNG state 955,241,459 at draw 85,547.

###### Linux registration records and welcome handoff

The replay continues from the matched pre-registration boundary
through `ScriptLibrary::Script33` at `0x08060ea0` to the handoff to
the next remote screen. The account starts with a 3,000-credit balance
and loan. The replay matches the non-credential fields in all five
standalone records. The bank login uses security 3, the Uplink Internal
Services record uses security 5 and the current in-game date, and
`RecordGenerator::GenerateRecords_Player` at `0x08153720` writes the
social, criminal and academic rows in that order.

The Player receives one welcome message for `PLAYER`, with the
Internal Services link and a code for that host. The separate Test
Machine assignment uses type 1, difficulty 1, zero payment, and
the Internal Services completion address. It grants the Test Machine
link. The five remembered links match the standalone save in order.
The remembered code sites are the bank and Internal Services.
Registration ends at the same account draw, 85,547, with RNG state
955,241,459. The replay then runs the compiled DEFCON map click,
`NearestGatewayScreenInterface::ClickLocation` at `0x080a61c0`, for
New York. It moves the Player's local host to (175, 94), matching the
standalone first save, with the same RNG state.

###### Linux first-save scheduler round trip

A separate Ghidra probe reconstructs the 11 matched pending events
in insertion order with the compiled event constructors and
`EventScheduler::ScheduleEvent` at `0x08169de0`. The native
`EventScheduler::Save` at `0x08169d40` writes 386 bytes. The
native loader at `0x08169d90` restores the event kinds and deadlines
in the same order, including both pairs that share a deadline.
It retains Ada Surname126 as the pending attempt recipient and act 1,
scene 2 as the plot event. Saving the restored scheduler produces the
same bytes.

###### Linux first-save Player and bank round trips

A Ghidra fixture builds the Player with the matched registration
identity, bank account reference, rank, links and access codes. It
installs the welcome message and starter assignment through the
native object constructors and setters. Compiled `Player::Save` at
`0x08165ad0` writes 1,771 bytes. `Player::Load` at `0x08165ba0`
restores the identity, local and remote host references, bank
reference, rank, five ordered links and both code values.

The reopened welcome message retains its sender, recipient,
subject, body, date, link and code. The reopened test assignment
retains its type, difficulty, completion host, data name, contact,
unpaid status, payment bounds and Test Machine link. Re-saving
the reconstructed Player yields identical bytes. The fixture
isolates the Player record with a named gateway definition and
starting DataBank capacity.

A separate native bank fixture creates the matched account with a
3,000-credit balance and loan. `BankComputer::Save` at `0x08108f80`
writes 353 bytes. The loader at `0x08108ff0` replaces a different
temporary constructor cursor with the saved account cursor, 685,964.
The reopened account retains its owner, number, balance, loan, security
level and credential. Re-saving the reconstructed bank yields
identical bytes.

###### Linux native profile publication and cold reopen

A combined opening fixture includes the matched Player and bank,
Gateway location, linked sites, and the full pending scheduler.
Compiled `World::Save` and `World::Load` at `0x08170470` and
`0x08170530` reopen these owners together. The Player's saved
account reference resolves to the reloaded Bank Account through
the native world and location lookups.

With the stock Gateway screens installed by the native local
machine factory, `App::SaveGame` at `0x0804d880` publishes
a 6,408-byte REDSHRT2 profile through a scratch filesystem adapter.
Its decoded SAV62 payload is 6,379 bytes. The probe writes the
published bytes to disk and starts a fresh emulator. Native
`App::LoadGame` at `0x0804de90` opens the profile, loads the
game and closes the stream before desktop startup. It restores
the New York gateway, DEFCON selection, world date, bank account,
five known links, welcome message, test assignment and all 11
pending events, including equal-deadline order. The published
profile bytes survive reopening unchanged.

This fixture supplies the opening owners needed by the save path
and runs the display setup headlessly.

###### Linux generated World registries and location save

The continuous seed-34872 replay reaches the first-save boundary
with the previously matched scheduler and registration results.
Its registries match the standalone first save on 412 location
addresses and coordinates, 398 computer address and name pairs,
128 actor names and 128 native company names. The company name
comparison uses the native labels for both bank names that collide
with existing companies.

The location capture also matches the listed and displayed flags.
There are 143 listed locations, and all 412 are displayed with the
colour flag clear. The replay records the computer names of five
fixed sites through the adapted computer constructor. The save probe
sets those location bindings with native `VLocation::SetComputer`
at `0x0816fdc0`, following `World::CreateComputer`.

The native World location tree serializers at `0x08058a70` and
`0x08059460` write and reload 38,260 bytes. Each reopened location
retains its address, computer binding, coordinates and flags.
All 14 `VLocationSpecial` modem aliases retain the owning LAN, page
and node recorded during generation. Re-saving the entire location
tree produces identical bytes.

###### Linux generated Company tree and Uplink lists

The same continuous opening captures all 128 Company records at
the first-save boundary. Their officers, size, type, growth,
alignment, active stock month and all 12 stock prices per company
match the standalone save. The replay uses the live world date
when `Company::Grow` at `0x08102d40` reads its month. The native
default officer label comes from the Company constructor.

Uplink retains 38 board offers in the same order as the standalone
save. Each matches its date, type, difficulty, view and acceptance
rank, contact, links, payment and payment cap. The capture also
retains 19 hardware rows, 73 software rows and seven news reports.
The native deletion and theft report constructors pass a null second
data argument. `News::SetData` at `0x08106620` stores a single
space in that field. All seven reopened reports match the standalone
type, host, second data field and date.

The save probe reconstructs the Company tree and Uplink-owned lists
from the captured values. The compiled `Company::Save` and
`CompanyUplink::Save` at `0x08102960` and `0x08103540` produce
a 53,404-byte tree. Its native load restores all 128 company records
and the four Uplink list counts. Re-saving produces identical
bytes. The [generated Person check](#linux-generated-person-tree-and-retained-assignments)
verifies the Person tree independently.

###### Linux generated Person tree and retained assignments

At gateway selection in the seed-34872 opening, the pinned Linux replay retains
50 generated `Person` records, 30 `Agent` records, 47 company mailboxes
and one `Player`. The 80 generated people match the standalone save on
name, age, portrait, voice, phone, local and remote host, targetability,
status, account reference and credit rating. The 30 agents also match
their starting handle and Uplink rating. All 80 retained connection
routes, cursors and trace values match. The agents' 52 remembered links
match in order, and all 34 remembered codes match by site and value.
Two bank mailboxes share names with ordinary company mailboxes. The
comparison uses both name and host to distinguish all four records.

The only NPC with an assignment at first save is Ada Surname126. Its
file theft matches the standalone type, target, file, recipient,
difficulty, link, payment and cap. The Player also retains the opening
test assignment and one welcome message.

`World::Save` and `World::Load` at `0x08170470` and `0x08170530`
delegate to the typed tree writer and reader at `0x08058a70` and
`0x08059460`. The Person tree sits at World offset `0x390`. Native
`Person::Save` and `Person::Load` at `0x08163d60` and `0x08163f10`
persist the mailbox, account references, connection and rating. The
`Agent` layer at `0x080ff870` and `0x081012b0` adds its handle,
remembered links, code tree and assigned missions. `Player` adds its
gateway and player-specific state at `0x08165ad0` and `0x08165ba0`.

The save probe reconstructs the 128 actors with the captured locations
and companies available for native lookups. It uses the boot-close
state where the Player's local and remote hosts are both localhost and
the route contains only localhost. That follows `ScriptLibrary::Script36`
at `0x08060500`, which disconnects and resets the opening route.
`Connection::Disconnect` passes the owner's local host to
`Person::SetRemoteHost` at `0x0812012e`.

The Player carries five remembered links, two codes, both hosts, the
account reference, the welcome message and the test assignment. The
probe uses the stock ALPHA definition from Linux `data/gatewaydefs.txt`
and verifies the installed CPU, modem, 24 Gq memory and all three
starting files. The native loader restores all 128 records, including
both pairs of same-name mailboxes. Re-saving writes the same 36,199
bytes. This check covers the Person tree with reference locations
and companies. The [Computer file and log check](#linux-generated-computer-fields-files-and-opening-logs)
covers file banks and opening access logs in the Computer tree.

###### Linux generated Computer fields, files and opening logs

The seed-34872 replay captures all 398 Computers at gateway selection.
Their addresses, names, owners, types, trace settings, targetability,
externally open and running flags, and DataBank capacities match the
standalone first save. The comparison resolves the two colliding bank
owners to their native names. All 1,462 files match in order, title,
type, size, encryption, compression, version and software type. The
139 allocated file banks have 14,871 memory cells in total. Occupied
cells match the file list. Four zero-length files occupy list entries
and no cells. `DataBank::PutData` at `0x081124a0` inserts the file
before testing its length and writing the allocation.

`World::Save` at `0x08170470` writes the Computer tree at offset
`0x380`. `Computer::Save` and `Computer::Load` at `0x0810a340` and
`0x0810a570` include the file bank. `DataBank::Save` at `0x08112370`
stores the typed file array and its separate allocation array.
`BankComputer` and `LanComputer` add their own data at `0x08108f80`
and `0x08118930`. The reconstructed tree uses their native classes for
eight banks and 44 LANs.

All 638 pre-boot visible/original log pairs match the standalone save
in slot order. The comparison includes type, date, source, owner,
suspicion and all three data fields. The native save probe restores
the opening route on the Player, executes `Connection::Disconnect`
and `Connection::Reset`, and checks both new copies of the Uplink
Public Access Server disconnect. They match the standalone first save
at 00:55:01 on 24 March 2010.

`LogBank::Save` and `LogBank::Load` at `0x0811bbb0` and
`0x0811b450` preserve the visible and original copies.
`AccessLog::Save` at `0x0811a6f0` stores all three optional data
fields. With reference locations, the native loader restores all 398
Computers, 1,462 files and 639 log pairs. Re-saving the reconstructed
Computer tree writes the same 307,806 bytes. The [record and account check](#linux-generated-computer-record-banks-and-bank-accounts)
extends that tree with record fields, accounts and transaction logs.

###### Linux generated Computer record banks and bank accounts

The seed-34872 replay retains 478 records across 151 Computer
record banks. Every field and row order matches the standalone first
save. `RecordBank::Save` at `0x0811cf40` writes the record list.
`Record::Save` at `0x0811c620` writes each field tree.
`RecordBank::AddRecordSorted` at `0x0811c820` orders selected rows
by their named field. The bank login row's Name is the decimal account
number. The `BankAccount` record carries the holder separately.

All eight `BankComputer` account-number cursors and all 81 account
identities match. `BankComputer::Save` at `0x08108f80` adds the
cursor and account tree to the Computer record.
`BankAccount::Save` at `0x08107af0` stores the holder, access code,
security level, account number, balance, loan and transaction log bank.

The replay captures 682 opening receipt pairs and 44 warm-up pairs.
`NotificationEvent::PayUplinkMonthlyFee` at `0x0816ba40` walks the
generated Person registry and debits 300 credits for positive Uplink
rating. The fee was due at 01:01:01. For this seed the scheduler
dispatches it at 15:41:01 on 1 March 2010. The replay supplies the
captured actor registry and stubs notice delivery while retaining the
native debit and receipt. All 30 debits match the standalone accounts.
With the native fee caption mapped to the standalone label, all
balances, loans and both copies of all 726 receipts match.

The save probe adds the captured record and account state to the
previous Computer file and log tree. The native loader restores all
81 accounts, both copies of their 726 receipts and every field in the
478 records. Re-saving the reconstructed tree writes the same
458,963 bytes. The [Computer graph check](#linux-generated-computer-security-devices-and-lan-graphs)
extends that tree with security devices and LAN graphs.

###### Linux generated Computer security devices and LAN graphs

At gateway selection the seed-34872 Linux replay contains 360 devices
on the 398 Computers. Device order, type and level match the standalone
first save. `Security::AddSystem` at `0x0811e540` sets the type and
level and enables the constructed device. `SecuritySystem::Save` at
`0x0811f760` keeps type, level, enabled flag and bypass flag. The save
probe verifies the enabled and clear bypass flags on the reconstructed
devices.

All 44 stored LAN graphs match the standalone opening on their 545
node slots and 511 ordered links. The comparison covers node kind,
coordinates, visibility and scan values, and link endpoints, visibility,
probe values and attachment offsets. It also checks subnet lists,
authentication and bridge lock slots, main-server guards, the primary
lock flags and receiver frequencies. All 545 entry references and 411
return references resolve in the captured native Computer screen roster.

`LanComputer::Save` at `0x08118930` owns the two sparse arrays.
`LanComputerSystem::Save` at `0x08118410` writes the node fields and
subnet array. `LanComputerLink::Save` at `0x08117dc0` writes the
link fields. The save probe adds those native objects and the security
devices to the Computer tree with its files, logs, records and bank
accounts. The native loader restores all slots and saved fields.
Re-saving the reconstructed Computer tree writes the same 518,783
bytes. The [Computer screen check](#linux-generated-computer-screen-payloads)
adds the native screen arrays to that tree.

###### Linux generated Computer screen payloads

The pinned Linux opening captures 2,635 screens in 12 native classes
and 11,226 setter calls. `Computer::AddComputerScreen` at
`0x0810b220` uses the requested index when supplied. Otherwise it
puts the screen in the first free slot. Applying those native insertion
rules leaves 12 vacant slots across three Computer screen tables.

The captured pages match 100 Computer login difficulties, 12 Computer
cipher difficulties and 11 non-LAN password challenges. The LAN page
routes match 123 terminal and 14 modem challenges, 62 authentication
password and cipher pairs, and 44 main-server challenges. Terminal and
modem passwords advance to their recorded return page. Both parts of
an authentication challenge return to its high-security page.

`LanGenerator::HideData` at `0x08126660` resolves the node's assigned
MessageScreen and appends its note. The save probe calls that routine
for all 19 captured notes. The two authored note values match the
standalone save. The same replay records zero calls that disable or
bypass a Computer security device.

`Computer::Save` and `Computer::Load` at `0x0810a340` and
`0x0810a570` keep the sparse screen array at Computer offset `0xe0`.
The native loader restores all 2,635 screens and their owning Computers,
the checked settings and the complete note text. Re-saving the
reconstructed Computer tree writes the same 1,082,930 bytes. The
[full profile check](#linux-full-opening-profile-publication-and-cold-reopen)
adds the native Gateway pages and reopens all four trees together.

###### Linux full opening profile publication and cold reopen

The pinned `/Linux/uplink.bin.x86` opening supplies four reconstructed
World trees. The Computer tree includes the ten Gateway pages created by
`WorldGenerator::GenerateLocalMachine` at `0x081557a0`. The factory
installed them on the existing Gateway record. Only that screen array
changed in the serialized Computer tree. Native
`RemoteInterface::VerifyScreen` at `0x080adee0` requires the saved
Gateway page during load.

`World::Load` at `0x08170530` calls
`WorldGenerator::UpdateSoftwareUpgrades` at `0x08154f50`. This replaces
the fixture's 73 individual software rows with 27 native Sale records
that group versions by title. The expanded 73 versions match the
original order, software types, descriptions, prices, sizes and version
numbers. The Company bytes outside the software list match exactly.
The direct `Game::LoadGame` check at `0x0805b270` verified that rebuild
before publication. The full profile uses the native grouping.

`App::SaveGame` at `0x0804d880` published a 1,211,228-byte REDSHRT2
profile. Its decoded 1,211,199-byte SAV62 payload contains all four
input trees.

| Native tree | Records | Bytes |
| --- | ---: | ---: |
| Location | 412 | 38,260 |
| Company | 128 | 50,708 |
| Computer | 398 | 1,085,464 |
| Person | 128 | 36,199 |

A separate emulator process opened the published file through
`App::LoadGame` at `0x0804de90`. The native BTree writer at
`0x08058a70` reserialized all four trees byte for byte. The reopened
world retained 24 March 2010 at 00:55:01 and all 11 pending events
in order. The Player's local and remote links resolved to the same
Gateway. The public-bank account retained the 3,000-credit balance and
loan. Uplink retained 38 offers. The Player retained the welcome
message, starter assignment and five known links. All 14 modem
aliases resolved to their stored LAN nodes and owning screens.

The harness supplied the recorded trees and scheduler state to a native
World instance and adapted filesystem and platform calls. The check
stopped before drawing the desktop.

###### Standalone first-save endpoint for the Linux replay inputs

The seed-34872 standalone run with the mounted Linux Sample LAN
finishes 31 warm-up sweeps on 24 March 2010 at 00:55:01. It runs 272
scheduled callbacks and calls the two starter factories 13 times in
total. At warm-up exit it has 39 offers and RNG state 2,894,548,238
at draw 84,947.

The checkpoint boot path advances the world before registration and
writes the first registered save at the same game date. That save
contains 38 offers and 11 pending events at draw 85,547, state
955,241,459. The fixture reopens it and verifies the RNG state, full
pending schedule, paired opening-route logs, selected gateway location,
company world and actor identities. This endpoint supplies the
standalone reference for the remaining native replay.

###### Linux seed 7 through the first warm-up sweep

A second read-only Ghidra replay of the pinned Linux x86 executable uses
seed 7, the same portable draw source and synthetic inputs as the seed-34872
replay above, and the same mounted Sample Company LAN. The probe verifies
`/Linux/uplink.bin.x86` at image base `0x08048000` and SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.

The scratch harness captures the generated rows as they are inserted. It
executes the retail record filter at
`0x0811cfe0` against those rows, preserving the insertion order and the
lexical order for sorted fields. Financial offers use the bank, account
number, owner, balance and loan captured at `0x08152aee`.

| Matched checkpoint | Draws | RNG state |
| --- | ---: | ---: |
| Population before the initial board | 48,505 | 1,231,958,921 |
| Twentieth initial offer | 51,079 | 3,502,798,951 |
| Authored LAN loader return | 52,288 | 3,848,610,931 |
| Plot companies before the opening deadline draw | 54,936 | 235,601,330 |
| First warm-up sweep entry | 54,937 | 2,998,720,692 |
| First warm-up sweep return | 59,492 | 3,835,318,413 |

The standalone opening includes the financial world preparation used by the
seventh offer, a transfer inquiry. It matches the publication order, type,
contact, target, difficulty, acceptance rating, payment, maximum payment and
date of all 20 offers. It also matches the captured file objectives. The first
sweep reaches 21 offers on both paths.

###### Linux seed 7 through the registration handoff

The continuation runs the compiled New Game calendar from `0x0805b8a7`
and feeds the first sweep's retained events to the retail scheduler at
`0x08169ce0`. It keeps the starting monthly deadlines of 01:01:01 on
1 March. The live date adapter supplies the current month to
`Company::Grow` at call return `0x08102da0`. The access-log adapter
uses the occupied-slot check from `0x080936c0`. The starter path uses
the running game flag read by `Game::IsRunning` at `0x0805a590`.

The earlier replay omitted Sample Company's Internal Services machine
from the first starter's target pool. The replay recorded the value 2
passed to `Computer::SetTYPE` at `0x081099c0`. The emulated type at
`+0x10` stayed zero. The targetable and running bytes were both set.
The corrected replay restores captured type, targetable and trace-action
writes for the late-created computers before the starter runs. It
retains the current running flags.

The first pool from the native computer index has the same 39 entries
in the same order as standalone. The probe uses
`BTree<Computer*>::PutData` at `0x08172aa0` and
`ConvertIndexToDArray` at `0x081628c0`. Both runs select the employer
on draw 59,500. The next raw draw, 2,002,183,273, selects Prefix55
Research's Internal Services machine. The low-security check at
`0x0815a400` rejects it. Both runs accept `211.858.607.601` on draw
59,510 and issue `Pre-data-39018` for 1,700 credits.

Sweeps two through thirty match the calendar times, entry and exit RNG
states, and board counts. The kind, deadline and entry RNG state match
for each of the 263 callbacks. That includes sweep nine after the
starter deletion of `Pre-data-13435` at `355.7.1.218`. The first live
update after warm-up matches all ten callbacks through the registration
entry.

| Checkpoint | Shared result | Draw cursor | RNG state |
| --- | --- | ---: | ---: |
| Warm-up return | 24 March 2010 at 11:19:01, 41 offers | 86,533 | 3,564,853,581 |
| Registration entry | Live update complete, 41 offers | 87,378 | 407,506,620 |
| Registration handoff | Bank account 800933 | 87,379 | 2,245,686,709 |

Both runs deliver one welcome message and one test assignment. Standalone
publishes and reopens the first save with 41 offers and 11 pending events
at the recorded RNG state.

At the registration handoff, native `EventScheduler::Save` at `0x08169d40`
writes 385 bytes from the live queue. A fresh emulator process loads those
bytes with `EventScheduler::Load` at `0x08169d90` and writes them back
unchanged. All 11 events match the standalone first save in order, with
the same deadlines, NPC recipient and plot payload. This includes all
three pairs of events with equal deadlines.

The live Player's bank reference resolves to account 800933 at
`799.533.197.440`, and the bank's allocation cursor is 800933. Both
match the standalone first save. Native `BankAccount::Save` at
`0x08107af0` writes 64 bytes from that account. A fresh emulator
process loads them with `BankAccount::Load` at `0x08107bf0` and
resaves them byte for byte. The reopened record retains its owner,
security level 3, 3,000-credit balance, 3,000-credit loan and empty
transaction history. The owner, balance, loan and history match the
standalone save. After the probe installs the reopened account in a
bank and location fixture, `BankAccount::GetAccount` at `0x08108230`
resolves the captured reference to it.

The replay runs the compiled Player and starter assignment constructors.
It populates the native lists and code trees with the entries recorded
by the registration adapter. `Agent::Save` at `0x080ff870` writes
1,442 bytes from the Player's Agent base. A fresh emulator process
supplies the saved location references and opens those bytes through
`Agent::Load` at `0x081012b0`. Saving again produces identical bytes.
The reopened identity, rank, bank reference, ordered links and grant
sites match the standalone first save. The welcome sender, recipient,
date and link also match. The starter assignment retains its kind,
target, contact, difficulty, payment, unpaid status and link.

A separate probe loads that Agent record into a native Player. It reads
the starter definition from `data/gatewaydefs.txt` in retail `data.dat`
through `GatewayDef::LoadGatewayDefinition` at `0x081174f0`. The
stream adapter passes the text with LF line endings. The compiled
`Gateway::GiveStartingHardware` and `GiveStartingSoftware` factories
at `0x08114c00` and `0x08113b20` install the Gateway. The definition
identifier, 60 GHz CPU, bandwidth 1, 24 Gq bank and all three initial
files match the seed-7 standalone save. File entries 0, 1 and 2 begin
at memory slots 14, 15 and 17 and match the saved metadata.

`Player::Save` at `0x08165ad0` writes the 2,143-byte assembled Player
record. In a fresh emulator process, `Player::Load` at `0x08165ba0`
restores the Gateway definition, hardware and files. The reopened
Agent retains its original 1,442 bytes. Resaving the whole Player
record produces identical bytes.

After registration, the replay calls the native Gateway choice handler at
`0x080a61c0` with saved DEFCON city index 3. The Gateway moves to
(175, 94) at the same draw cursor. At that boundary, all 423 location
addresses and coordinates, 407 computer addresses, names and owners,
and 128 actor names match the standalone first save. The 128 company
names also match when the comparison uses the saved native name for
the bank that shares the Prefix16 Systems name.

The replay captures 147 listed locations with all 423 displayed and
the colour flag clear. All 16 modem aliases match the standalone LAN
owners and node indices. The native tree fixture applies five fixed
computer bindings recorded through the adapted constructor, following
`World::CreateComputer` at `0x08170c80`. The native location-tree writer
and loader at `0x08058a70` and `0x08059460` save and cold-reopen all
39,310 bytes. Each location retains its flags and binding, including
the native page and node of each modem alias. Saving the reopened
tree produces identical bytes.

The Company capture matches the 128 saved officer pairs, sizes, growth
rates, alignments, active stock months and 12 monthly quotes per company.
The native constructor at `0x081030d0` supplies the default officer label
for the Player's company. The replay models the 64-bit x87 significand in
`Company::Grow` at `0x08102d40` and truncation at the two investigation
conversions at `0x08134402` and `0x08134468`. Prefix38 Systems grows
from 30 to 31 in March, with a quote of 29. The 21 March investigation
has difficulty 7 and offers 11,400 credits. The corrected replay
preserves the matched callback order and RNG states.

The probe rebuilds the captured Company tree with the verified native
location tree and the recorded contact names. In a fresh emulator
process it reopens 54,352 bytes through the native Company tree loader.
The 41 offers match their dates, types, difficulty, ratings, payment
bounds, contacts, targets and links. The comparison uses the typed
account and suspect fields for targets encoded differently in the
standalone save. All ten news rows match their dates, types and data
fields. The native tree also retains 19 hardware and 73 software
entries. Resaving it produces identical bytes.

The Person capture matches the insertion order of all 128 actors,
including 80 generated people, 47 company mailboxes and the Player.
The 80 generated records match their identities, home and remote
locations, phones, demographics, ratings, status, connection routes
and bank references. The replay runs the credit setter at
`0x081665f0` and supplies the four observed mission code grants to
`Agent::GiveMission` at `0x08101cf0`. Its link lookup follows
`Agent::HasLink` at `0x080ffa40` for native lists. The corrected
capture matches all 56 ordered NPC links, 34 remembered grant values
and the retained NPC assignment.

The probe rebuilds the Person tree with the verified Location and
Company trees and the 2,143-byte Player record. The native writer
and loader at `0x08058a70` and `0x08059460` cold-reopen the
36,398-byte tree with the same actors and owned state. Re-saving
produces identical bytes, including the embedded Player record.

The Computer capture at Gateway selection matches all 407 names,
owners, types, trace settings and access flags against the standalone
first save. It also matches the 1,486 file entries, all 15,676 memory
cells in 144 DataBanks and 629 visible/original log pairs before the
bootstrap disconnect. The zero-length file keeps its list entry and
occupies no memory cells, as in `DataBank::PutData` at `0x081124a0`.

The saved Player had an empty route in the probe. To exercise the
bootstrap transition, the probe restores the localhost and public-site
hops through `Connection::GiveLink` at `0x08120950`, then runs
`Connection::Disconnect` at `0x0811fff0` and `Connection::Reset` at
`0x08120a40`. The public site gains one type-3 log pair from localhost
at 11:19:01 on 24 March 2010. The Player returns to localhost with one
route hop, matching the standalone first save.

A fresh emulator process reopens the 314,490-byte Computer tree and
the 36,408-byte Person tree through the native tree loader. It checks
the files, all 630 log pairs and the closed route. Saving both trees
again reproduces their bytes.

The seed-7 record capture matches all fields and row order for 485
records across 156 banks. The probe captures numeric fields through
`Record::AddField` at `0x0811ca80`, including academic IQ and the bank
login's account number and security fields. It passes the original
sort field and insertion order to `RecordBank::AddRecordSorted` at
`0x0811c820`.

All eight bank cursors, 81 account balances and loans, and both copies
of all 750 transaction receipts match the standalone save. The eight
warm-up transfer receipts are captured from the accounts used by the
transfer calls. The debit probe runs `NotificationEvent::PayUplinkMonthlyFee`
at `0x0816ba40` with the observed 1 March 2010 dispatch time of
09:06:01 and the Player's pre-registration fee eligibility. It verifies
30 debits of 300 credits and their receipts, with the native receipt
caption mapped to the standalone label.

The native loader restores the records, accounts and receipts from the
470,493-byte Computer tree. Saving the restored tree produces identical
bytes.

The seed-7 graph capture matches the order, type and level of 355
security devices. All 44 LANs match the standalone node slots,
positions, visibility and scan values, as well as link endpoints,
attachment coordinates, visibility and probe values. The native loader
restores all 596 nodes and 568 links, including native slot fields and
subnet lists, and checks the security devices' enabled and bypass
flags. Saving the restored Computer tree reproduces its 535,667 bytes.

The probe restores 2,740 captured screens and 16 terminal notes.
`Computer::AddScreen` at `0x0810b220` keeps an explicit slot and
uses the screen array's allocator for a request of -1. Three seed-7
screen banks contain gaps between explicitly assigned slots. The probe
keeps those slots and checks the screen classes, ownership, captured
text and access fields after reload. Saving the restored tree produces
the same 1,126,532 bytes.

The native Gateway factory `WorldGenerator::GenerateLocalMachine` at
`0x081557a0` adds ten pages to the existing Gateway Computer. Its
screen array keeps slot 4 empty. The Location tree reserializes to
its verified 39,310 bytes. The Computer tree contains 1,129,066 bytes.

`App::SaveGame` at `0x0804d880` publishes a 1,259,732-byte REDSHRT2
profile. Its 1,259,703-byte SAV62 payload contains the four verified
input trees and the 385-byte scheduler. A fresh emulator process opens
the archive through `App::LoadGame` at `0x0804de90`. The Company tree
changes only in the software market. The 73 input version rows and the
27 resulting grouped Sale records match the software sections in the
[seed-34872 profile check](#linux-full-opening-profile-publication-and-cold-reopen)
byte for byte.

A second fresh process reads the decoded payload from that same archive
through `Game::LoadGame` at `0x0805b270`. It verifies the saved clock
and all 11 pending events. Reserializing the four trees produces the
verified Location, normalized Company, Computer and Person bytes.
The Player's local and remote links resolve to the Gateway. The bank
account retains its 3,000-credit balance and loan. The board retains
41 offers, and the Player retains the welcome mail, starter assignment
and five remembered links. All 16 modem aliases resolve to their
saved LAN nodes and owning screens.

#### Generated world addresses

In the pinned Linux x86 program, `WorldGenerator::GenerateLocation` at
`0x081564c0` draws the coordinates first, then calls the bounded scaler four
times with 1000. It writes unpadded decimal fields in reverse draw order.
Its callers include `GenerateEmptyFileServer` at `0x081572e0`,
company services, personal computers and `GeneratePublicBankServer` at
`0x08157500`, which also creates the Player's bank.

`GenerateVoicePhoneSystem` at `0x08156190` draws the coordinates and then
scales ten draws with bound 10. The first draw becomes the rightmost digit
in the `(0dddd)dddddd` format. Both constructors pass their new location
to `World::CreateVLocation(VLocation*)` at `0x08170aa0`, then
`BTree<VLocation*>::PutData` at `0x080f9a70`. An equal key descends
the left subtree and neither constructor draws a replacement on collision.

The default company, population, financial and initialized-computer
providers apply the Linux conversion on the portable stream. Standalone
requires distinct addresses. The ordinary candidate rejects a duplicate
and the Player-bank constructor retries its four address draws at the
already selected coordinates. The non-deferred bootstrap has its existing
compatibility draw order for providers that supply fixed locations early.

### Recorded macOS opening draws

Local captures recorded calls to `rand()` from the macOS 1.6.9 game
executable, from entry to `Game::NewGame` at `0x100010b00` through its
return to `0x100013d55`. LLDB delimited the capture and redirected the
game's writable paths to a temporary profile directory. A trace library
recorded the game call sites, integer bounds where present, and raw libc
results for the controlled run. The re-signed test copy retained the retail
`__TEXT,__text` section byte for byte. Its section SHA-256 was
`a28f6a89a9955bbec74e193401b6245d36be41598076587dbab1a29b36200fe5`.

| Measurement | Native wall-clock seed | Seed 123456 at New Game entry |
| --- | ---: | ---: |
| Observed calls to `rand()` | 84,348 | 86,354 |
| Calls through the bounded wrapper at `0x10011ac10` | 40,713 | 41,771 |
| Normal draws of 12 calls each at `0x10011ac70` | 3,632 | 3,711 |
| Rank-weighted mission draws at `0x10000a510` | 51 | 51 |
| Calls before the first warm-up hour draw | 59,114 | 60,670 |
| Warm-up iterations | 31 | 31 |
| Calls after the final starter gate | 0 | 174 |

All 86,354 raw outputs in the controlled run matched an independent replay
of macOS libc from seed 123456. A second run at that seed reproduced the
same call sites, bounds and raw values. Both seeds began with four draws of
bound 254 and used the order 12, 60, 5, 5 at the four direct warm-up call sites.
Each made 21 rank-weighted mission draws by the first hour draw. The controlled
repeat placed 20 of them before the first `World::Update` call and one inside
it. That update used 4,755 draws and advanced the date from midnight to
00:00:01 on 24 February. `Date::Update` can advance the date using elapsed
time in retail. The standalone default calendar uses the observed one-second
offset on entry to warm-up and does not sample elapsed time.
The controlled run advanced the stream through the final starter candidate
before returning. The [HUD gate](#hud-label-draws-before-warm-up) distinguishes
this controlled capture from the later live registration runs.

Both seeds made one recurring mission attempt per warm-up tick. In the macOS
reference, the scheduler at `0x1001427f0` detaches one due prefix, runs it,
and returns. The type-2 callback at `0x100143d10` reschedules from the event's
own date plus 720 minutes. The pinned Linux scheduler at `0x08169ce0` can
process a second due prefix if a callback adds an event. Standalone follows
that Linux rule. Later warm-up ticks can therefore consume different numbers
of mission draws across the two native builds. The [full callback comparison](#comparing-all-warm-up-callbacks-and-carryover)
checks the order and draw spans of the dispatched events and the final queue.

#### Comparing the standalone opening

A temporary probe linked against the standalone session libraries prepared a
new session using the macOS retail data and the base pack. A second run
supplied the recorded libc values for seed 123456 and compared each requested
draw range. The first 460 requests aligned, from the four opening draws
through Government's location retries, address draws and the first word
selection for its central mainframe.

At draw 461 the base pack requested another word from the 2,500-slot pool.
macOS requested the mutation count with bound 5. Its complex password
generator at `0x1001154a0` selects one word before mutating it. The pinned
Linux function at `0x0813fe10` checks the length of a separate word before
selecting the word to mutate. The base pack follows the Linux behavior.
[Password evidence](password-administration.md#company-and-lan-password-draws)

The diagnostic run used a temporary pack copy that omitted the Linux-only
word checks, and supplied the raw draw to standalone stock backfill where
macOS maps it to a bound in `Company::Grow` at `0x1000d3560`. With those
adjustments the requests aligned through draw 1,336. That draw selected
index 3 from four level-two choices in both runs. The next macOS draw
selects a level-zero subcluster with bound 7 at `0x1000fe267`, inside the
level-two LAN constructor at `0x100100e30`. The pinned Linux x86 constructor
`LanGenerator::GenerateLAN_Level2Cluster` at `0x0812cad0` also dispatches
choice 3 straight to `GenerateLAN_Level0Cluster` at `0x0812a3b0`, which
starts with bound 7. The earlier level-two layout in `world.lan` started
with a node threshold of bound 1,024. The two retail builds share this
subcluster draw. Ghidra revisions `1792887617858:2b0e7620:3`
and `1792877132011:57ded7a6:28`.

The native constructor breakpoint places this fork in fixed-service
generation for the game site's owning company. The native run made 1,794
draws before the Player and random-world constructors.

The original startup probe reproduced both fork positions. Its ordinary
standalone run reaches the end of opening at 84,858 draws with 400
computers. `lan-factory-contract` checks the four base-pack choices.
These checks cover one captured opening path and the original layouts.

##### Rejoining after the fixed-service LAN graph

A diagnostic run at `7bea04c7` used the captured macOS draws through
the shared choice at 1,336. The temporary provider kept the authored
choice-3 graph and used 59 portable draws to build its nodes and links.
The corresponding macOS graph used 72 draws at indices 1,337–1,408,
including three level-zero selections and 20 final link thresholds.
The macOS factory at `0x1000fd730` calls the graph builder at
`0x1000fdb30` before drawing the file-bank capacity. The last captured
link draw returns to `0x1000e762f`. Both functions were checked at
revision `1792887617858:2b0e7620:3`.

The probe resumed reading the capture at 1,409, using the same
password and stock adjustments as the prefix comparison. All 386
requests matched through LAN file and log generation, the administrator
password, and the remaining fixed services. The first ordinary company
then made the same prefix and suffix requests at 1,795 and 1,796.
At 1,797 the base pack requested another prefix from the 123 remaining
entries, as in Linux `GenerateCompany` at `0x0815aab0`. The macOS
constructor at `0x10012db00` started its normal draw for company size.
[Company naming comparison](#comparing-ordinary-and-bank-company-construction)

The replay checks draw ranges across the boundary on one session candidate.
It uses the original standalone graph and stops at the second company-name
request, before first-save publication.

The bundled level-two generator now composes three level-zero sections
for choices 2 and 3. With the same macOS password and stock adapters,
the recorded choice-3 replay matches all 72 graph requests in order,
including the three section choices, rotation and 20 final link draws.
The next 386 requests still match through the fixed-service constructors.
The replay stops at the second company-name request at draw 1,797.
This checks the bounds and consumption of the recorded path with the
bundled graph generator.

Two windowed macOS 1.6.9 runs forced level-two choices 0 and 1 at draw
1,336. Each forced level-zero choice 5 and level-one choice 1 at the
respective nested chooser, keeping the same raw stream for the remaining
requests. The replay used the bundled generator and the same password
and stock adapters.

| Level-two choice | Graph draws matched | Final link draws | Next mismatch |
| --- | ---: | ---: | ---: |
| 0, parallel | 65 | 15 | 1,777 |
| 1, serial | 50 | 12 | 1,752 |

The serial run includes four temporary merge threshold draws at
`0x100103932`. Both replays match the remaining fixed services and reach
the second Linux company-name request. These cases use the same two
lower-level variants in opposite orders.

Two additional runs forced level-one radio choice 3 in the parallel route
and choice 4 in the serial route. Before the generator change, the parallel
replay diverged at draw 1,370, where macOS draws a whole-GHz frequency at
`0x10010317b`. The serial replay diverged at draw 1,340, where macOS
draws the authentication node's regular password at `0x100115408`.
In each case the earlier standalone graph asked for an easy password.

With the updated radio constructors, the same captures match all 65
parallel and 91 serial graph requests and reach the second Linux
company-name request at draws 1,777 and 1,802. These replays used the same
password and stock adapters and compare the draw order on the two
captured paths.

In the portable standalone run, the eight sites after the game site's
company and computer follow the same constructor order as macOS.
The probe marked each standalone location, stock update, completed
password and bank cursor. Both traces use X then Y for each placement attempt.

| Fixed site | macOS draws | Standalone portable draws |
| --- | ---: | ---: |
| OCP | 31 | 31 |
| Steve Jackson Games | 27 | 43 |
| Introversion | 35 | 36 |
| Uplink public access | 4 | 12 |
| Uplink Internal Services | 10 | 17 |
| Uplink test machine | 2 | 4 |
| Uplink credits | 6 | 8 |
| Player bank | 11 | 16 |

OCP, Steve Jackson Games and Introversion each take twelve quote-variance
draws and eleven stock backfill draws after placing their site. macOS
passes the company size to the bounded draw at `0x1000d363c`. Standalone
applies the stock bound to a raw draw in its selected rule. At the Player
bank both runs place the site, draw four address components, seed the
allocation cursor with bound 999,999 and then generate the password.
Introversion, Uplink Internal Services and the Player bank follow the
complex-password variant described above. Placement retries, word selections
and mutation counts account for the differences in these eight totals.
Exact generated locations and credentials remain outside this comparison.
[Fixed-site births](initialized-computers.md#remaining-fixed-site-births)

#### Bounded draw arithmetic across builds

Linux `NumberGenerator::RandomNumber` at `0x08143e80` loads the raw
result and bound with `FILD`, multiplies on the x87 stack and selects
truncation toward zero before `FISTP`. The macOS wrapper at `0x10011ac10`
converts both integers with `CVTSI2SS`, uses two `MULSS` operations and
truncates with `CVTTSS2SI`. Both load the binary32 constant `2^-31` and
clamp a result at or above a positive bound to the last slot. Reinspection used Linux
revision `1792877132011:57ded7a6:28` and macOS revision
`1792887617858:2b0e7620:3`.

Replaying the 41,771 bounded calls from the macOS seed-123456 capture with
both wrappers changes 69 mapped values on the same raw inputs. The first
508 bounded calls, through raw draw 1,336, agree. The first change is raw
draw 13,273 at the data-name call site `0x1001155cf`. Raw value 480,718,993
with bound 99,999 gives 22,384 in the Linux arithmetic and 22,385 in the
macOS arithmetic.

| Field | Bound | Changed values | Largest difference |
| --- | ---: | ---: | ---: |
| Generated file suffix through macOS `0x100115540` and Linux `0x0813fae0` | 99,999 | 5 | 1 |
| Bank account allocation increment through macOS `0x1000d88f0` and Linux `0x081091b0` | 999,999 | 3 | 1 |
| Social Security identifier offset through macOS `0x10012b350` and Linux `0x08153260` | 99,999,999 | 61 | 7 |

The replay applies the exact scaled integer product for the observed
positive Linux bounds and rounds each macOS conversion and multiply to
binary32. These counts cover arithmetic on the captured macOS requests.

##### Carrying bounded arithmetic differences through the first save

The continuous [seed-7](#seed-7-campaign-handoff-before-registration) and
[seed-123456](#carrying-the-hud-enabled-retail-stream-through-registration)
replays each ran twice with the same raw draws, macOS constructor and
traversal inputs, dates, map gaps and one-pass scheduler. One run used
the macOS bounded conversion. The other applied the Linux x87 result
for positive bounds. Direct raw requests retained their captured values.
The Linux x86-64 build's bounded conversion uses the macOS arithmetic.
[Scheduler and arithmetic by binary](#testing-the-second-pass-on-matched-opening-prefixes)

| Result | Seed 7 | Seed 123456 |
| --- | ---: | ---: |
| Changed file suffix draws | 3 | 5 |
| Changed bank cursor or increment draws | 3 | 3 |
| Changed Social Security identifier draws | 64 | 61 |
| Changed background log gate draws | 1 | 0 |
| Matching callback boundaries | 202 | 200 |
| Draw cursor at first-save reopen | 96,830 | 95,062 |

The changed log gate was draw 71,520 at `0x1000db088`. Its result was
618 with the macOS conversion and 617 with Linux. Both skipped the
zero-only log branch. Both versions of each replay matched every sweep's
draw cursors, callback kinds, order and deadlines. Their campaign
phase and queue contents matched through registration and the first save.

The saved differences were the file suffixes, Social Security offsets,
bank cursors and the account numbers derived from them. The account
changes propagated to saved financial records, paired receipts and
Agent access codes. Seed 7 also changed three retained query targets.
Each briefing's account number matched the query and resolved to the
account at the saved target bank in its own replay. Each seed produced
the same Player account number and balance across the conversions. Each run
reopened its own complete standalone world. The comparison isolates
the bounded conversion on the two macOS streams.

#### Linux x86-64 constructor order and normal draws

The GOG x86-64 complex password generator at `0x004dc1a0` follows the
x86 call order. Its valid path draws one word for the length check
and another to mutate. The ordinary and bank company wrappers
(`0x004f36d0` and `0x004f35e0`) draw separate names for the check
and the kept value. `GenerateAgent` (`0x004eff30`) does the same for
the person name and alias. `GeneratePerson` (`0x004f0390`) draws one
name. The Social Security record at `0x004ed070` draws month (bound 12)
before day (bound 28).

The x86-64 location and bank-account conversions (`0x00451250` and
`0x0041a8c0`) append the current node, then visit left and right.
`RandomizeDataPlacement` (`0x004b2bc0`) copies live files to a new array,
whose constructor (`0x004b3430`) sets a growth increment of one.
The shuffle draws two indices per allocated slot. The stock routine
(`0x004a4780`) uses the newly calculated size as the backfill bound.
These findings come from Ghidra revision `1792874149574:69fb315e:4`.

Linux x86 `RandomNormalNumber` (`0x08143d90`)
stores each accumulating sum to binary32 and keeps the final extended
sum on the x87 stack for scaling and clamping. Its company wrappers
round size and growth to binary32 before truncating to integers and
truncate alignment directly. `ApplyVariance` (`0x08143e10`) uses the
extended result through its final integer conversion. Linux x86-64
(`0x004df7b0` and `0x004df840`) rounds the draw conversion, sums, scaling
and variance in binary32. Each Linux normal call consumes twelve raw draws.
macOS `0x10011ac70` uses binary32 in the normal calculation.

On each of the existing macOS seed-7 and seed-123456 streams, the
arithmetic comparison used all 37 company births in order. It located
the three normal calls after the two name selectors and the
stock variance before the eleven consecutive backfill calls. The first
three rows count differences after projecting the normal result to
binary32. Saved fields use the actual caller's truncation.

| Comparison | Seed 7 | Seed 123456 |
| --- | ---: | ---: |
| Size results differing in binary32 | 20 | 23 |
| Growth results differing in binary32 | 21 | 32 |
| Alignment results differing in binary32 | 33 | 34 |
| Changed saved dimensions out of 111 | 0 | 0 |
| Changed opening quotes out of 37 | 0 | 0 |
| Changed backfill quotes out of 407 | 0 | 0 |

These are conditional comparisons on the same raw inputs. The Linux
constructor order and libc streams can select other inputs. A synthetic
company of size 43, with portable seed 69809, crosses the truncation
boundary. The x87 quote is 39 and the x86-64 quote is 40. The
[stock vector](../../tests/fixtures/company-stock-vectors.json) checks
the bundled x87 quote, all eleven backfill quotes and the final draw
state in `company-world-contract`.

##### Windows constructor normal draws

The [pinned Windows x86 build](#windows-opening-rng-and-scheduler)
constructs 30 ordinary companies at `0x004ded90`, then seven banks at
`0x004deda0`. Both wrappers draw their size, growth and alignment in
that order. The ordinary wrapper (`0x004de7a0`) uses mean and spread
`(20, 20)` for size, and the bank wrapper (`0x004de880`) uses `(4, 4)`.
Both use `(10, 20)` for growth and `(0, 50)` for alignment.

The sampler at `0x0048cbc0` divides each of twelve raw draws by
32,767, adds it to the sum in the [CRT's 53-bit x87 precision](ordinary-missions.md#directory-payout-rounding-across-builds)
and saves each sum to binary32. It reloads the twelfth stored sum,
subtracts six, multiplies by spread divided by three and adds the
mean. The Windows sampler stores this result to binary32 before
applying the lower and upper clamps. The company wrappers then
truncate to integer fields. Internal Services uses the same sampler
for capacity and file count at `0x004ddb2c` and `0x004ddb57`.

A macOS x87 probe replayed those stages. Before each call it reset
the Windows RNG state to 70,088 and consumed the same twelve draws.
The binary32 column rounds the same normalized fractions to binary32
before summing, as a controlled comparison of arithmetic.

| Output | Windows arithmetic | Binary32 comparison |
| --- | ---: | ---: |
| Ordinary company size | 19 | 20 |
| Bank company size | 3 | 4 |
| Company growth | 9 | 10 |
| Internal Services capacity | 99 | 100 |
| Internal Services file count | 9 | 10 |
| Stock quote with base 43 and spread 30 | 42 | 43 |

The quote call at `0x0041678e` uses the variance wrapper at
`0x0048cc60`. It saves the normal result plus 100 to binary32 before
dividing by 100, multiplying by the integer base and truncating. The
replay isolates the conversions at each call. A continuous Windows
opening interleaves these draws with the other constructors.

##### Normal draws through first save

Two windowed macOS 1.6.9 probes repeated the
[two-pass experiment](#carrying-the-two-pass-probe-through-the-first-save).
At the first draw of each normal call, `0x10011ac87`, the probe read
the caller and the saved binary32 mean and spread from the current frame.
Each call then matched all twelve draw sites. Seed 123456 reopened its first
save. Seed 7 reached the ninth gateway-picker sweep at the recorded first-save
cursor. Both reproduced every original call site, bound and raw value
through their respective cursors. The windows measured 923 × 717 on a
1792 × 1120 display.

An independent replay rounded the macOS and Linux x86-64 operations to
binary32 and the Linux x86 operations to extended precision with the observed
binary32 sum stores. It compared both normal results as binary32 and, for
calls outside `ApplyVariance`, as integers truncated toward zero.

| Comparison | Seed 7 | Seed 123456 |
| --- | ---: | ---: |
| Opening cursor | 99,610 | 99,083 |
| Normal calls | 3,969 | 3,968 |
| Different normal results as binary32 | 2,210 | 2,268 |
| Different truncated results outside `ApplyVariance` | 1 | 0 |

The seed-7 change at draw 48,769 was the raw TraceTransfer amount.
MacOS truncates to 1,483,754 at `0x100109d8d`. The Linux x86 conversion
at `0x0813b51b` on the same inputs produces 1,483,753. Both then divide
and multiply by 100,000, preserving the 1,400,000-credit transfer. The
seed-7 probe also read the integer base passed to all 553 stock
`ApplyVariance` calls. Replaying their final scaling and truncation
changed no integer result. The seed-123456 probe recorded the normal
operands through this wrapper without recording its integer base.

Internal Services truncates the normal bank capacity and file count
directly at Linux x86 `0x08159a45` and `0x08159a84`. MacOS uses
`CVTTSS2SI` at `0x100138787` and `0x1001387af`, and Linux x86-64
uses it at `0x004f2916` and `0x004f2947`. Synthetic portable-RNG
seed 11042 gives capacity 95 under the bundled rule and 96 with binary32
normal arithmetic. Seed 876486 places nine files under the bundled rule
and ten with binary32 arithmetic. A temporary copy of the base pack with
binary32 normal operations confirmed both differences. The existing
[`internal-services-factory-contract`](../../tests/internal_services_factory.py)
now checks both seeds with its independent x87 oracle and save round trip.

#### Comparing ordinary and bank company construction

The macOS capture and a standalone probe with the same retail data and
seed 123456 both finished fixed services and the Player connection before
the 30 ordinary and seven bank companies. The standalone draw ranges
matched the earlier portable warm-up trace through the complete opening.

| Phase | macOS draws | Standalone portable draws |
| --- | ---: | ---: |
| From New Game through the Player connection | 1,794 | 1,762 |
| 30 ordinary companies | 24,445 | 24,032 |
| Seven bank companies | 5,388 | 5,604 |

In macOS revision `1792887617858:2b0e7620:3`, the random-world constructor
`0x10012db00` calls the shared name generator at `0x100114990` once per
company, including through the bank wrapper at `0x1001153c0`. The captured
prefix pool started at 124 entries and fell to 94 at the first bank. The
suffix pool remained at 16. The pinned Linux ordinary and bank wrappers
(`0x0815aab0` and `0x0815a9a0`) draw a separate name for the length check
before the kept name. Standalone followed that Linux order in all 37
constructors. Its first bank drew from 64 prefixes for the check and 63 for
the kept name. [Bank company naming](financial-missions.md#native-bank-company-naming)

Both builds drew size, growth and alignment as three twelve-draw groups
after the name. A second standalone run supplied those 36 raw macOS values
at each company's dimension draws while retaining standalone names and
child factories. The base rules matched the size, growth and alignment
reconstructed from the macOS arithmetic for all 37 companies. They created
the expected `size / 20` access terminals and finished each bank with one
allocation-cursor draw of bound 999,999 after stock initialization.

The macOS company constructor at `0x100137860` orders public access,
Internal Services, mainframe, LAN, access terminals and stock before the
bank wrapper adds its public bank. The standalone trace verified that
order.

##### Carrying the opening trace through ordinary companies

A diagnostic probe at `f09acb4b` carried one candidate forward from the
[fixed services](#rejoining-after-the-fixed-service-lan-graph). It removed
the extra Linux name selection from the temporary ordinary-company rule
and used the capture for the retained prefix and suffix. The first ordinary
company matched all 761 draw requests, including its level-one LAN.

The second company chose level-one radio layout 4 at draw 3,122. At
3,125 the authored graph requested an easy password from five slots.
The macOS level-one builder at `0x1000ff2c0` used the word selector at
`0x1001153e0` with a bound of 2,500. Using portable draws for this graph
and resuming at its file bank matched the rest of the second company.
The third selected level-two choice 3 and repeated the fixed-site fork.

The extended run used portable draws in 14 graph spans, including the
fixed-site graph and the encountered authored level-one radio and upper
layouts. After each graph the probe resumed reading the capture at the
file-bank capacity draw. It matched 19,493 requests outside those spans
and completed 22 ordinary companies. At draw 20,335, the first LAN log in
company 23 requested a source from 126 locations. The macOS selector at `0x1001399e0`
drew from 127. Its level-two layout selected a level-one dial-up subcluster.
The modem builder at `0x1000fca30` placed the dial-up entry and inserted it
in the location index through `0x10014b430`. The authored split route has
no modem. Reinspection used macOS revision `1792887617858:2b0e7620:3`.

The comparison reaches the log-source count on one candidate. The two
builds also traverse their location trees differently, so equal bounds
alone leave individual log sources unchecked. The probe stopped before
the first save.

With the bundled level-one radio and level-two section generators, an
unforced replay of the same capture matches every request through the
first 23 ordinary companies. It keeps the macOS password, stock and
company-name adapters and uses the bundled graphs without skipping draw
spans or inserting modem locations. The earlier upper-tier graph diverged
at company 24, draw 20,866. macOS upper-tier choice 3 at `0x100101780`
entered the level-zero constructor with bound 7. The previous bundled
graph started with a node threshold of bound 1,024.

The bundled serial upper-tier generator matches all 89 graph requests
for company 24, which drew sections 1, 0, and 0 in order. The trace
includes seven temporary merge threshold draws at `0x100103932` and 20
final link draws at `0x1000e762f`. The replay completes all 30 ordinary
companies without graph skips. It reaches the first bank's extra
Linux name selection at draw 26,242.

##### Replaying the upper-tier modem route

A windowed capture on macOS revision `1792887617858:2b0e7620:3` selects
upper-tier choice 1 at company 24, draw 20,865. The three unforced
level-one choices are 1, 3 and 0. The next 126 draws include the
modem's two placement draws, ten phone digits and password, and 24
final link draws. The [bundled modem route](ordinary-missions.md#default-level-three-and-four-layouts)
matches the graph requests at 20,866–20,991 with the same macOS
name, password and stock adapters. The replay continues through all
37 company births to the Social Security date difference at 31,672.

##### Replaying the four-section upper-tier route

A windowed capture on macOS revision `1792887617858:2b0e7620:3` selects
upper-tier choice 0 at company 24, draw 20,865. The unforced section
choices are 1, 5, 0 and 0. The bundled generator matches all 112
requests at 20,866–20,977 with the macOS name, password and stock
adapters. The trace includes four thresholds at the second-section merge,
seven at the fourth-section merge and 25 final link draws. The replay
continues through all 37 company births to the Social Security date
difference at 31,672.

##### Replaying the upper-tier radio route

A windowed capture on macOS revision `1792887617858:2b0e7620:3` selects
upper-tier choice 2 at company 24, draw 20,865. The unforced level-one
choices are 5, 5 and 3. The bundled generator matches all 185 requests
at 20,866–21,050 with the macOS name, password and stock adapters. The
trace includes two modem placements, the nested radio frequency, three
branch frequencies, 18 merge thresholds and 30 final link draws. The
replay continues through all 37 company births to the Social Security
date difference at 31,949 on this stream.

##### Carrying the opening trace into the first person record

A probe at `4c6f2bf9` inserted an unlisted location at the captured modem
coordinates after company 23's graph. The extra location restored the
seven log-source requests there. With that placement alone the next
mismatch was the first LAN log at company 27, where the authored graph
offered 145 sources and macOS offered 146. The captured level-two graph
at draw 23,385 calls the modem builder again, with placement draws at
23,406–23,407 and its ten phone-digit draws starting at 23,408.

With both locations, the replay reached the end of all 30 ordinary and
seven bank companies at draw 31,627. It kept all authored LAN graphs,
using portable draws in the 20 graph spans identified by their entries
and final link draws. The temporary financial provider used the same
one-name and one-word adjustments as ordinary generation. The native
bank wrapper at `0x1001153c0` calls the shared name selector once, while
Linux `GenerateCompany_Bank` at `0x0815a9a0` draws a separate name for the
length check. The replay reached the retained bank password after each
of the seven allocation cursors.

The first ordinary person's name, home, phone, age, photo and voice draw
requests matched at 31,628–31,671. The next request was the known Social
Security birth-date ordering difference. At 31,672 the base rule drew
the month with bound 12, while macOS `0x10012b350` drew the day with bound
28. Linux `GenerateRecord_SocialSecurity` at `0x08153260` draws month
before day. Ghidra revisions `1792887617858:2b0e7620:3` and
`1792877132011:57ded7a6:28`.

The probe matched 30,436 draw requests outside the 20 graph spans. The
added locations model placement and source-pool membership. They have
synthetic identifiers and no dial-up routes. The comparison stops during
construction, before first-save publication.

With the bundled serial upper-tier generator and the same name, password
and stock adapters, the current replay matches 31,671 consecutive
requests. It reaches the same Social Security birth-date ordering
difference after all 37 company births, using the bundled LAN generators
for every graph and their modem locations for the later source pools.

##### Comparing generated computer contents

The macOS capture and the standalone run with matched company dimensions
both construct 37 computers of each kind below. The native address draws
at `0x100137e52` identify the start of each computer after placement.
Standalone records each selected factory's entry and return. The totals
include placement, files, logs and administrator passwords.

| Factory | macOS draws | Standalone draws |
| --- | ---: | ---: |
| Internal Services | 8,618 | 8,291 |
| Central mainframe | 8,559 | 8,381 |
| LAN | 9,370 | 9,083 |

The LAN totals include 1,725 draws for native layouts and 1,349 for the
original standalone layouts. The files and logs that follow the layout can
be compared separately. A replay used the native draws for bank capacity,
file count and file properties, and used the raw log draws to select from
each standalone location pool. The macOS location converter
`0x10013b010` walks left subtree, node, right subtree. The pinned Linux
converter walks node, left subtree, right subtree, as standalone does.
[Constructor log source order](ordinary-missions.md#constructor-log-source-order)

The macOS Internal Services, mainframe and LAN constructors
(`0x100138100`, `0x100138a80` and `0x1000fd730`) draw the optional
encryption level before compression. The value at `Data+0x50` comes from
the first level draw when both flags are set. The macOS Decrypter at
`0x100078910` clears that field. The pinned Linux builders draw compression
first. The probe put those two draws in Linux order for the 278 files that
set both flags. [Linux mainframe construction](ordinary-missions.md#central-mainframe-construction)

All 111 replayed file banks matched the capacity and first-fit placements
reconstructed from the native draws. The standalone factories retained
1,064 files with matching types, sizes, encryption and compression levels.
The 540 log entries had equal visible and original copies. The comparison
covers the sampled banks, which had room for every file. Exact names, log
source addresses, LAN layouts and constructor credentials remain outside
the replay.

#### Comparing person and Agent construction

In the macOS 1.6.9 binary at revision `1792887617858:2b0e7620:3`,
the repeat capture at seed 123456 brackets the first ordinary person
(`0x10012e7e0` to `0x10012e92f`) and the first Agent
(`0x10012e980` to `0x10012eb00`). Each endpoint is the call to the common
record generator. The capture reproduced the prior 86,354 draws. A
standalone run with the same data and the portable RNG marked the
corresponding boundaries for all 50 people and 30 Agents.

Both builds draw a name, home location and address, phone location and
ten digits, then age, photo and voice. Agent rank follows voice. The
standalone run verified that sequence for all 80 constructors. In the macOS
sample the first person's home and phone needed four and three placement
attempts, and the first Agent's needed five and three. The standalone sample
needed two and three for its first person, and one and eleven for its first
Agent. The samples use different RNG algorithms and reach different
occupied maps before these births.

The macOS Agent constructor draws one person name and one alias. The pinned
Linux constructor at `0x08156780` consumes a separate name and alias for
length checks on its valid path. Standalone follows that Linux sequence.
At the start of record generation, macOS draws birth day then month.
The Linux and standalone paths draw month then day. [Social Security record
evidence](social-security.md#database-and-population)

#### Comparing the records after each birth

The macOS record generator at `0x10012b2f0` calls Social Security
(`0x10012b350`), criminal (`0x10012b5b0`), academic (`0x10012bca0`),
and financial (`0x10012cbe0`) in that order. The capture and standalone
probe covered the first 50 people and 30 Agents at seed 123456. Every
Social Security record used five draws. Both builds then drew with bound
100 for the criminal gate. Financial generation started with a selection
from seven eligible banks in both samples. Standalone instrumentation at
each provider boundary verified the order and the academic ability draw
for every birth. Its logged draw requests matched the earlier warm-up
probe's requests through the complete opening.

##### Carrying the opening trace through population records

A diagnostic probe at `0765e94e` continued from the same generated companies
and bank cursors. Using macOS birth-date order in the temporary provider
reached the financial history of person 13. Both runs selected index 1 from
three accounts at draw 34,137. The Linux-style account traversal hit the
person's own account and advanced the date. The macOS capture drew a
transaction amount first. The bank-name and account selectors use sorted
tree traversal in macOS `0x10013b110` and `0x100018280`. Sorting the account
numbers as decimal strings was enough to carry the replay through all 50
ordinary people. Changing only the bank-name order reproduced the mismatch.

The first Agent then reached draw 41,849, where Linux starts another
person-name selection and macOS draws the alias. The temporary provider
used one name and alias per Agent. At draw 45,347, the macOS academic
handler at `0x10012bca0` called the bounded draw with zero and consumed a
raw sample. Standalone already consumes one raw sample and returns -1 for
this case. The comparator treated those calls as equivalent.

The continuous replay then reached the first mission attempt. All 80
generated account numbers, opening balances and loans matched the
[native snapshot](#matching-opening-account-numbers) on the candidate that
created the companies and people. With the earlier graph and placement
adjustments, 48,041 requests matched through the first employer draw.
The separate replay below covers receipt contents.

At draw 49,277 the macOS employer selector at `0x10012f130` drew again
from its 124 company names after rejecting the first selection. The base
mission rule had already accepted an employer and requested the two-way
file-theft subtype draw. Reinspection used macOS revision
`1792887617858:2b0e7620:3` and Linux revision `1792877132011:57ded7a6:28`.
This probe stops before first-save publication.

##### Comparing record providers separately

| Record | First person, macOS | First person, standalone | First Agent, macOS | First Agent, standalone |
| --- | ---: | ---: | ---: | ---: |
| Social Security | 5 | 5 | 5 | 5 |
| Criminal | 1 | 26 | 1 | 1 |
| Academic | 39 | 54 | 15 | 80 |
| Financial | 57 | 61 | 112 | 158 |

The first standalone person entered the criminal gate and made two
conviction attempts, at 12 raw draws each. The first macOS person and
both first Agents took the one-draw path. Academic choices, bank accounts
and generated transaction histories depend on the sampled person and
world.

A separate academic replay used the native age for each of the 80 people.
It fed the 31-bit samples to standalone's normal calculation and mapped
the bounded choices with the macOS conversion at `0x10011ac10`. The base
rule consumed every recorded academic draw at the expected width. It matched
the ability score and the count and presence of qualifications reconstructed
from the macOS ability and age thresholds. The probe covered ages on either
side of the college gate and abilities 6 through 98. It checked 36 university
and 36 professional qualification selections. This compared the draw stream
and branch outcomes for those records. Field bytes and floating-point
rounding boundaries remain outside this check.

A financial replay supplied the macOS draws to standalone's opening
record provider while retaining standalone's seven banks. The first 20
records consumed every draw at the recorded width and matched the
credit, loan and opening balance reconstructed from the native draws.
The replay stopped at person 21's second history iteration. Both builds
drew index zero from the two accounts in that person's own bank. macOS
advanced the date without drawing a transaction amount. Standalone's
index zero selected the earlier account and drew an amount.

The macOS account selector at `0x1000d8de0` fills its selection array by
walking left subtree, node, then right subtree (`0x100018280`). The
pinned Linux selector at `0x08109090` walks node, left subtree, then right
subtree (`0x08062c80`). Standalone follows that Linux order.
[Financial account selection](financial-missions.md#financial-account-selection)

A second replay aligned counterparties by the person who owned each account.
The capture supplied all seven opening bank cursors and the subsequent
allocation increments. Sixteen assignments of those cursors to bank slots
fit the observed self-account skips and history draws. All sixteen identified
the same counterparties for the sampled history selections. The temporary
probe selected those owners across the two traversal orders, changing 128
index resolutions. All 80 records then consumed their captured draw widths
and matched reconstructed credit, loans, opening balances and counts of
outgoing history entries (347 total).

##### Matching opening account numbers

The [first-sweep snapshot](#carrying-account-history-through-warm-up)
records the account numbers, balances, loans and receipt counts grouped
by native bank. For each of the seven captured bank slots, adding its
recorded increments to each possible starting cursor gives exactly one
match to a bank in that snapshot. The resulting mapping resolves the
16 permutations allowed by the self-account skips and draw widths alone.
The macOS allocator at `0x1000d88f0` and Linux
`BankComputer::GenerateUniqueAccountNumber` at `0x081091b0` both advance
the bank's existing cursor by a draw with bound 999,999 and retry on
collision. Ghidra revisions `1792887617858:2b0e7620:3` and
`1792877132011:57ded7a6:28`.

A standalone probe at `b71be889` seeded the seven generated banks with
those captured cursors in selection order. It used the captured financial
draws and projected the same counterparty identities into the Linux-style
account index, changing 117 index resolutions for these numbers.
The production allocator matched the 80 account numbers, balances and
loans at the end of population. Every account's paired receipt count
matched the first-sweep snapshot, for 694 pairs in all. The probe finished
opening and verified all 80 bank and number references after first-save
publication and reopening. The banks and people used projected identities
for this macOS capture. The later [Linux production replay](#resuming-the-production-linux-stream-from-the-game-save)
generates and reopens its own bank and population records.

Applying [Linux bounded arithmetic](#bounded-draw-arithmetic-across-builds)
to the mapped banks keeps their initial cursors and changes three
allocation increments by one. The changes carry into 17 of the 80 account
numbers in two banks. The two arithmetic replays agree on the 362
counterparty selections, including the 15 self-account skips.

##### Matching opening bank receipts

A windowed macOS 1.6.9 run with a temporary profile matched the first
55,915 draw records. LLDB dispatched the existing New Game menu action,
then stopped before the first computer sweep at `0x10014be53`. The probe
read the visible and original receipt entries in each of the 80 accounts,
in stored order. The two entries of each pair had equal fields.

The macOS financial generator at `0x10012cbe0` and Linux
`GenerateRecord_Financial` at `0x08152980` build a type-6 receipt on
the sending account and a type-7 receipt on the receiving account.
Both use the transaction date, the sending bank and the sending actor.
Data 1 is the other bank and account number, data 2 is the amount, and
data 3 repeats the sending actor. The selected financial rule creates
the same fields. Ghidra revisions `1792887617858:2b0e7620:3` and
`1792877132011:57ded7a6:28`.

The standalone replay at `ce409c46` used the resolved bank cursors,
captured financial draws and counterparties from the opening account
replay. It joined accounts by projected bank and exact number and
mapped the actor names by account holder. All 347 outgoing and 347
incoming receipts matched in account order, date, type, suspicion,
source bank, counterparty bank and exact account number, amount and
both actor fields. All 694 pairs were present in the standalone first
save, and the reopened world matched the published state. The native
capture ends before the warm-up transfers and fee. The [shared account replay](#carrying-account-history-through-warm-up)
continues from the generated receipt histories.

##### Social Security birth dates

Linux `RecordGenerator::GenerateRecord_SocialSecurity` at `0x08153260`
draws month then day with bounds 12 and 28. The macOS routine at
`0x10012b350` draws day then month. Both then draw the identifier offset
with bound 99,999,999 and both statuses with bound 5 each. Linux calls
`NumberGenerator::RandomNumber` `0x08143e80` for all five draws and adds
10,000,000 to the identifier offset. Each inserts the record before the
first lexically greater identifier through Linux `0x0811c820` or macOS
`0x1000eca50`. The reads used Linux revision `1792877132011:57ded7a6:28`
and macOS revision `1792887617858:2b0e7620:3`. The Linux follow-up at
`1792877132011:0c9fe5fc:4` confirms the bounds and matches the record and
RNG instruction ranges against the pinned executable. The [base record rule](../content/records.md#selected-social-security-record-generation)
scales the portable draws in Linux order. The field vectors check every
month, both day endpoints, both identifier lengths and all status pairs.
The [six-seed comparison](#social-security-record-order-across-builds)
checks the resulting mission selection order across builds.

#### Comparing plot-company officers and stock

In macOS revision `1792887617858:2b0e7620:3`, the campaign-company initializer
`0x10011b270` calls ARC (`0x10011b2a0`), Andromeda (`0x10011b5b0`),
Arunmor (`0x10011b8f0`) and Darwin (`0x10011bc10`) in that order. The
selector at `0x10012eb50` rebuilds the eligible cohort from the person tree
for each draw. Its random call returns to `0x10012edb0`. ARC and Arunmor
select and retire their officers before generating their eight terminals.
Darwin selects after its three terminals and keeps both officers eligible.
The [Linux constructors](ordinary-missions.md#plot-company-opening) use the
same order and eligibility.

The last six calls to the macOS selector before the opening scene's hour draw
occurred at 54,034–54,035, 54,870–54,871 and 55,890–55,891. A standalone
seed-123456 replay of the same mounted data captured the private candidate
at each officer write. The captured draw ranges matched the independently
enumerated eligible positions in every case. Positions below are zero-based
in each run's own eligible cohort.

| Company | Eligible counts, both runs | macOS director / administrator | Standalone director / administrator |
| --- | ---: | ---: | ---: |
| ARC | 80 / 79 | 32 / 75 | 52 / 22 |
| Arunmor | 78 / 77 | 1 / 39 | 18 / 19 |
| Darwin Research Associates | 76 / 76 | 36 / 41 | 60 / 28 |

Standalone began the campaign-company phase with 358 computers. ARC reached
362 at the officer writes and 370 at stock initialization. Andromeda added
one computer. Arunmor then reached 375 and 383 at those same boundaries.
Darwin reached 390 before both officer writes and kept that count through
stock initialization. The observed order matches the four-server setup,
terminal counts and timing of the officer writes in the native constructors.

Each macOS `Grow(0)` at `0x1000d3560` made one normal draw using 12 raw
outputs and 11 February history draws bounded by company size, returning to
`0x1000d363c`. The bounds were 50, 50 and 20 respectively. The corresponding
standalone stock calls also each consumed 23 raw draws. The last one ended at
draw 53,353, immediately before the campaign hour draw.

Replaying the macOS binary32 operations in `0x10011ac70` and `0x10011ae30`
from the recorded outputs gives February quotes of 54, 45 and 18. An
independent replay of the portable draws matched all 36 observed standalone
quote slots, including February values of 54, 41 and 21. Only ARC's February
quote coincides across those two histories. The [continuous replay below](#carrying-the-generated-world-through-the-first-two-sweeps)
compares its initialized stocks with the native rows read before growth and
reconstructs the officer selections. `session-startup-contract` covers the
standalone officers, servers, mailboxes and stock on creation and reopening.

#### Comparing the first warm-up sweep

The macOS 1.6.9 capture at seed 123456 bracketed the first
`World::Update` at `0x10014be20` and read each notification type on entry
to its dispatcher at `0x1001438f0`. The instrumented run reproduced the
earlier controlled RNG trace byte for byte. The standalone probe used
the same retail data and seed with the portable RNG. Both runs entered
the sweep one second after midnight and dispatched notifications in the
order 1, 2, 3, 4, 6, 8 and 9 after the computer and person updates.

| First sweep phase | macOS draws | Standalone draws |
| --- | ---: | ---: |
| Computer activity | 516 | 519 |
| Person updates | 0 | 0 |
| Type 1, company growth | 3,954 | 3,970 |
| Type 2, mission generation | 284 | 75 |
| Type 6, NPC uptake | 1 | 1 |
| Types 3, 4, 8 and 9 combined | 0 | 0 |

The computer update in macOS (`0x1000dadf0`) drew 128 times for the
background-file check and 387 times for the log check. Only a log check
succeeded, drawing once from 397 locations. Standalone made 517 combined
checks. Only a file check succeeded, drawing a filename suffix and size.
The resulting file and log activity depends on the generated hosts and RNG
state when the sweep starts.

The rank draw for the first mission attempt mapped to 3 percent in macOS
and 30 percent in standalone. The macOS dispatcher entered its kind-1
theft branch (`0x1001043b0`) and took the all-files path (`0x100106d80`).
The standalone rule entered its kind-2 deletion branch and took the
single-file path. The different draw totals include those different target
and file decisions. The first NPC uptake callback in each run made one
selection draw and assigned no offer.

Full callback outcome replay still requires matching worlds at the start
of the sweep.

Across the 30 standalone ticks, the mission-generation callback ran once
on the first tick and twice on each later tick. An independent count from
the recorded tick dates matched all 59 attempts using the pinned Linux
scheduler's two-pass limit and the type-2 callback's 43,200-second advance
from its prior deadline (`0x0816cf80`). The macOS scheduler ran one attempt
on each of its 31 ticks.

##### Carrying the generated world through the first two sweeps

A diagnostic probe at `e9b485fe` continued from the generated initial
board. It kept the authored ARC, Arunmor and Darwin LAN graphs and used
portable draws within their three captured graph spans. It added an
unlisted location at each captured modem placement. The resulting world
entered warm-up with 387 computers and 397 locations after the campaign
hour draw at 55,915.

The macOS officer selector walks the person tree in order through
`0x10013b190`. The probe used that order and matched all six officer
identities reconstructed from the captured account-holder roster and
the six draw positions. Linux-style preorder selected six different
people on the same world. All 36 initialized plot-company quotes and
the three month positions matched rows read before the first growth
callback in macOS. Using the captured case-insensitive company order
for growth also matched all 127 company rows before and after the first
callback, including size, growth, month and price history.

The temporary provider used the captured sparse shuffle for the first
scheduled ALL theft. Both sweeps matched their pass-one callback order
and draw spans, with ten dispatches in total. The first two scheduled
offers matched the captured ALL-theft and criminal-record objectives,
offer terms and links on the carried board. The first computer sweep
consumed the same 516 draws and appended one ambient log, with a
different destination and source under the standalone indexes.

Sweep 2 exposed the scheduler difference at draw 61,231. Both runs
ended the pass-one mission callback at draw 61,230. Linux-style dispatch
then ran the 16:00 security check and began the 16:00 NPC dispatch on
pass two. Its investigator request used bound 28. macOS had already
returned to New Game and requested the next hour with bound 12 at
`0x100010d55`. A one-pass diagnostic followed the macOS path to draw
61,281, where the starter offer requested a 64-slot file insertion
and the standalone bank exposed six slots. The two-pass default follows
Linux `EventScheduler::Update` at `0x08169ce0`. The macOS scheduler at
`0x1001427f0` dispatches one detached prefix. Reinspection used macOS
revision `1792887617858:2b0e7620:3` and Linux revision
`1792877132011:57ded7a6:28`. These probes stopped before first-save publication.

#### Matching initial offer dates and single-file offers

The windowed macOS 1.6.9 capture reproduced all 86,354 opening draws.
The twenty calls from `0x10012e059` through `0x10012e0b8` in the
opening world factory all used rank 0, with the world clock at midnight
on 24 February 2010 and the game-running flag clear. The initial batch
used draws 49,275 through 52,950. Ghidra macOS revision
`1792887617858:2b0e7620:3`.

The probe read the date and board before and after each publication at
`0x1000d4020`. All 19 published dates matched an independent subtraction
of the captured hour and minute draws from the opening date, and each
insertion followed the resulting newest-first order. The final dates ran
from 20 February at 11:07 to 22 February at 23:19.

| Initial path | Attempt numbers | Published |
| --- | --- | ---: |
| Single-file theft | 1 | 1 |
| ALL-file theft | 2, 3, 6, 10, 11, 17 | 5 |
| Single-file deletion | 7, 14, 18 | 3 |
| ALL-file deletion | 4, 5, 9, 20 | 4 |
| Financial | 12, 15, 16 | 3 |
| Record change | 8, 13, 19 | 3 |

Attempt 3 spent six draws on the family, company, subtype and target.
The employer and target owner compared equal at `0x100104427`. It
returned before the ALL-theft constructor or delivery factory, with the
two existing board entries intact.

The standalone `MissionGeneration::generate(state, true)` replay ran
the four single-file cases and the same-owner decline at their captured
attempt numbers. Each case projected the candidate indexes and staged
the board's earlier dates. The other 19 iterations used synthetic
academic attempts with no academic host. The default initializer still
ran all 20 iterations. The four file cases used the captured source
banks and translated the macOS shuffles into equivalent dense Linux
swaps. The replay matched the four backdated offers, their terms and
positions, and the placement and capacity for four new files and 42
existing file entries. The same-owner case consumed all six captured
draws and left the board and world intact.

The [ALL-file replay](#matching-initial-all-file-offers) and
[financial and record replay](#matching-initial-financial-and-record-offers)
cover the other 15 published offers. The [combined replay](#replaying-the-complete-initial-batch)
runs all 20 captured attempts in one initializer.

##### Generating the first offer on the continuous opening world

A probe at `9f54f05f` continued from the generated population and account
banks. The macOS employer selector walks the company tree in order through
`0x10013b090`. Case-insensitive ordering matched all 124 captured
company-index entries. It reproduced the rejection of the type-0
entry at index 3 and selected FourCom Corporation at index 43. Bytewise
sorting puts the lowercase `e-trade Technology` later and selects FreeService
Software at index 43. The same case-insensitive traversal of the computer
index through `0x10013b110` selected the captured Adelphi Internal Services
Machine from the 38 mask-2 candidates. Keeping the Linux computer order
required another target draw at 49,280.

The source bank started with capacity 100 and ten generated files. The
probe exposed 64 table slots for native insertion at draw 49,318 and used
the captured slot 57. The macOS shuffle at `0x1000e0d30` packs the eleven
live entries before drawing 64 pairs. It applies a pair only when both
slots are occupied. The temporary comparison used those rules with the
generated bank. The insertion and shuffle were rechecked in Ghidra at
macOS revision `1792887617858:2b0e7620:3`.

The first offer matched the captured contact, target after address-component
conversion, filename, backdate, 1,800-credit payment, difficulty and both
rank thresholds. The new file matched every stored field. All eleven files
matched in order and memory placement, with the same three inherited
encryption and compression field differences before and after generation.
The next mismatch at draw 49,639 is the second attempt's ALL-file bank
shuffle, which uses 64 slots in macOS and 19 in the standalone candidate.
The probe stopped before first-save publication.

#### Matching initial ALL-file offers

A windowed macOS 1.6.9 run reproduced all 86,354 opening draws and the
previous capture's publication dates and board positions for all 19
offers. The probe followed the five successful ALL theft attempts at
`0x100106d80` and four ALL deletion attempts at `0x1001086f0`. It read
their source file banks on entry, at insertion `0x100107113` or
`0x100108c46`, and before and after the shuffle. Ghidra macOS revision
`1792887617858:2b0e7620:3`.

| Path | Attempt numbers | New files | Existing file entries |
| --- | --- | ---: | ---: |
| ALL theft | 2, 6, 10, 11, 17 | 49 | 51 |
| ALL deletion | 4, 5, 9, 20 | 33 | 42 |

The standalone initializer used the captured source banks, a 124-entry
company index, and a 114-entry source pool. Projected names retained the
selected identities and all 23 rejected employer draws. Each captured
attempt ran at its original position, with earlier offers staged by date
and synthetic no-op academic attempts in the other 19 iterations.
The replay matched the backdated offer terms, objectives, source links
and board positions. It also matched the 82 new files and 93 existing
entries, including order, memory placement and growth in all nine
source banks.

Each theft attempt built a delivery server and added one temporary
security-3 account. Attempt 6 enlarged its empty delivery bank from
100 to 101 GQ to fit the requested total. The other four kept 100 GQ.
The replay used a synthetic mask to preserve the recorded placement
attempts and final coordinates, and a synthetic wordlist to preserve
the selected password slot. It matched the server addresses, names,
capacities, usernames and security levels. Each grant resolved to the
corresponding synthetic login.

The replay reversed the four address and temporary username draws for
the Linux-based rule and used equivalent dense Linux shuffle swaps.
The nine constructor streams went from 2,687 native draws to 1,885
replay inputs, with 59 dispatcher draws in either case. The five theft
cases cover new delivery servers. Reuse requires a different capture.

#### Matching initial financial and record offers

A windowed macOS 1.6.9 run reproduced all 86,354 opening draw records
and the earlier capture's publication dates and board positions.
The probe followed the financial factory at `0x1001092d0` and the
criminal, academic and social security factories at `0x10010bfd0`,
`0x10010a130` and `0x10010b3c0`. It captured the ordered bank and
account pools at `0x10013a3d7` and `0x1000d8ec6`, and the full and
eligible record lists around `0x1000ee970`. Ghidra macOS revision
`1792887617858:2b0e7620:3`.

| Attempt | Objective | Result pool | Payment | Draws |
| ---: | --- | ---: | ---: | ---: |
| 8 | Add a high-tech fraud conviction | 55 records | 7,300 | 32 |
| 12 | Query balance | 11 accounts | 5,300 | 33 |
| 13 | Add an academic qualification | 73 records | 2,900 | 42 |
| 15 | Query balance | 6 accounts | 6,000 | 32 |
| 16 | Query balance | 6 accounts | 5,400 | 33 |
| 19 | Restore a social security identity | 20 records | 5,500 | 32 |

An independent filter matched the eligible rows of each 83-row record
bank. The standalone initializer used the captured account keys,
owners, balances and loans in order, and the captured record fields.
Synthetic company and bank names retained the selected identities
and eleven rejected employer draws. Each replay supplied one captured
attempt at its original position and staged the earlier board dates.
The other 19 iterations used synthetic record attempts without the
requested database.

The replay consumed all 204 captured draws at their observed bounds.
The six offers matched the selected employer, account or record and
typed objective, payment, Contact maximum, ranks, link, backdate and
insertion position. Generating the offers left the financial and
record banks intact. The capture contains three Balance offers.
The [scheduled financial replay](#matching-scheduled-financial-offers)
also covers Loan and successful TraceTransfer offers.

#### Replaying the complete initial batch

The three windowed macOS captures reproduced the same 3,676 draws from
the initial batch and covered all twenty attempts. A single standalone
`MissionGeneration::generate(state, true)` call started with an empty
board and ran those attempts in order. The fixture used the first
captured state of each affected file bank, two observed financial
account pools, the three record banks and one synthetic map and
wordlist for the five delivery births.

The company index had 124 entries. The fixture retained every observed
company selection and remapped its position to the standalone name
tree. It did the same for the 38 mask-2 targets, 114 mask-`0x46` targets
and seven banks. Unobserved host facts used fixture values. Each rejected
draw still selected the same company or host. The existing
shuffle and address-order conversions reduced the native stream to
2,454 replay draws.

Attempts 1 and 18 used the same source bank. The native bank after
attempt 1 matched the bank read on entry to attempt 18. The replay used
the packed 11-entry standalone array in place of the native 64-slot
array and kept the observed index 3. Both displaced the occupied entry
before installing the new file. The two Balance offers in attempts 15
and 16 shared one account pool, which remained intact.

The final board matched all 19 published offers in order, including
objectives, terms, backdates and links. The same-owner decline left no
offer, consumed no ID and created no server. The five delivery births
and their temporary accounts and links matched. The 12 source banks
matched final capacity, file order and memory placement for 86 new and
124 existing file entries. Financial and record banks stayed intact.
This verifies the initial batch on a common fixture. Whole-world
construction and the warm-up callback sequence have separate checks.

##### Generating the full initial board on the continuous world

A probe at `f1ebd168` continued from the generated companies, population
and account banks. It used the captured case-insensitive name order and
extended the [sparse shuffle comparison](#generating-the-first-offer-on-the-continuous-opening-world)
to all 13 file offers. Each shuffle consumed 64 pairs and applied only
swaps between occupied slots. The four single-file offers also used the
64-slot insertion draw before packing. The probe generated its source
banks during opening and carried each mutation into later attempts.

All 3,676 requests matched across the 20 attempts. The same-owner decline
at attempt 3 preserved the board and next offer ID. The 19 offers matched
their insertion positions, dates, contacts, payments, difficulty, rank
thresholds, typed objectives and links after the address projection.
All five ALL-theft delivery banks matched the captured capacities, and
each grant resolved to its generated security-3 account.

The twelve final source banks matched capacity, file order and all 210
file placements. All 86 newly generated files matched every stored field.
The remaining differences were encryption and compression fields on 29
existing files. The two Adelphi offers used the same generated bank and
carried the first mutation into the second.

The replay continued through draw 53,672, into ARC's level-four LAN.
At 53,673 the macOS choice-2 constructor at `0x100101780` enters a
level-one subcluster with bound 6. The authored upper-level graph draws
from the password word list. Ghidra macOS revision `1792887617858:2b0e7620:3`.
The probe stopped before first-save publication.

#### Carrying the generated board into NPC uptake

The first scheduled type-2 callback runs before the first NPC dispatch
in the captured warm-up. Its ALL-file theft sees the 19 initial offers.
The standalone replay kept the initializer's output and supplied the
first scheduled callback's company facts and source bank. Its company
pool grew from 124 to 127 after the captured growth callback. The 114
mask-`0x46` candidates kept the same membership. The replay projected
the captured draws onto the standalone name indexes.

`MissionGeneration::generate` consumed all 186 projected draws for the
scheduled callback. The new offer matched the captured terms, source
files and delivery site. It inserted at the head and preserved the
earlier 19 offers unchanged. The resulting 20 rows matched the first
captured NPC board in order.

The [shared NPC replay](#matching-retail-npc-grants-and-queue-carryover)
loaded that private generated checkpoint. It mapped the offers' host
references to the replay fixture and retained their standalone mission
IDs and typed objectives. It also carried the six generated delivery
sites, accounts and matching codes. Across 416 board appearances the
replay used those generated offers. Ten reached handoff, including both
initial active objectives and the active theft from the first scheduled
callback. All three executed in the shared session. The
[full board replay](#replaying-the-complete-warm-up-board) carries the
remaining ordinary publications and housekeeping on the same board.

#### Comparing scheduled mission generation during warm-up

The macOS initializer at `0x100103f40` reads the rank weights from the table
rows beginning at `0x100303ea0`. All 187 weights match the standalone
default. At rank zero the weights are 30 for theft, 30 for deletion, 15
for financial and 25 for records. The macOS probability draw at
`0x10000a510` converts the raw integer to binary32 before scaling. Linux
`Probability::GetValue` at `0x08055f30` loads the integer directly into x87,
multiplies by 2⁻³¹ and 100, and truncates. Standalone uses that Linux
arithmetic. At the rank-zero theft boundary, raw draw 644,245,094 maps
to 30 in macOS and 29 under the Linux rule. The largest raw draw can
round to 100 in macOS and take the kind-zero path. Revisions
`1792887617858:2b0e7620:3` and `1792877132011:57ded7a6:8`.

The macOS trace separates the 20 initial rank draws from the 31 scheduled
ones at return address `0x10000a51f`. Each scheduled attempt reaches its
family's consecutive backdate draws with bounds 96 and 60. That pair lies
after the family's decline checks and leads to insertion at `0x1000d4020`.
The family and subtype draws agree with those insertion paths across all
31 callbacks. One of the 20 initial attempts declined before insertion.

The standalone probe reproduced its previous draw trace, then compared
each scheduled result with the rank and subtype calculated from its
starting RNG state. It verified every produced offer's ID, family,
subtype and current-date stamp. One single-file theft attempt declined.
Both runs produced 19 initial offers. The table excludes the separate
starter gates.

| Scheduled mission family | macOS attempts / offers | Standalone attempts / offers |
| --- | ---: | ---: |
| Single-file theft | 4 / 4 | 9 / 8 |
| ALL-file theft | 3 / 3 | 12 / 12 |
| Single-file deletion | 4 / 4 | 9 / 9 |
| ALL-file deletion | 5 / 5 | 10 / 10 |
| Financial | 4 / 4 | 7 / 7 |
| Academic records | 5 / 5 | 1 / 1 |
| Social security records | 3 / 3 | 6 / 6 |
| Criminal records | 3 / 3 | 5 / 5 |
| Total | 31 / 31 | 59 / 58 |

The comparison verifies branch selection and whether the attempt reached
offer insertion. Separate replays match the employers, targets, objectives
and payment terms for all 31 scheduled offers. See the
[ALL-file theft replay](#matching-scheduled-all-file-theft-offers),
[ALL-file deletion replay](#matching-scheduled-all-file-deletion-offers),
[record offer replay](#matching-scheduled-record-change-offers),
[financial offer replay](#matching-scheduled-financial-offers) and
[single-file offer replay](#matching-scheduled-single-file-offers).

#### Matching scheduled ALL-file theft offers

A windowed macOS 1.6.9 run reproduced all 86,354 opening draw records.
Three scheduled rank-0 attempts took the ALL-file branch from
`0x1001043b0` to `0x100106d80`. Each used a 127-entry company index and
114-entry mask-`0x46` target pool. The company draws rejected seven entries
before accepting the three employers. Each selected source had a different
owner from its employer. Ghidra macOS revision `1792887617858:2b0e7620:3`.

| Sweep | Source | Category | Files / size (GQ) | Payment | Viewing / acceptance rank |
| ---: | --- | --- | ---: | ---: | ---: |
| 1 | Internal Services | Software | 7 / 71 | 6,500 | 5 / 6 |
| 3 | LAN | Corporate | 7 / 71 | 10,100 | 7 / 8 |
| 17 | Internal Services | Corporate | 8 / 77 | 7,500 | 5 / 6 |

The delivery factory at `0x100139b70` created an empty type-0 server with
100 GQ for each offer. The caller added one security-3 temporary account
at `0x100106f73` and attached one grant at `0x100107a4e`. The probe read
source files at insertion `0x100107113` and before the shuffle at
`0x100107170`. After board insertion at `0x100107a75`, all three offers
had the current date and linked the source first. Sweeps 1 and 17
inserted at the head. Sweep 3 followed an equal-date offer.

The standalone `MissionGeneration::generate` dispatcher used the captured
selected hosts, source files, and employer and target positions, with
synthetic names elsewhere in the candidate indexes. A synthetic mask
accepted each captured final delivery coordinate after the observed number
of attempts. A synthetic 2,500-word list preserved the password draw
bound and selected slot.

macOS used the four address and username draws in forward order. The
replay supplied them in reverse to the Linux-based rule. It also translated
each set of 128 macOS shuffle draws into equivalent dense Linux swaps.
These adaptations mapped 845 native constructor draws to 559 replay
inputs, in addition to the 19 dispatcher draws.

The replay matched 22 new and 27 retained source files, including order,
memory placement and capacity. It matched the delivery coordinates,
address, name, temporary username and security level, and the empty
delivery bank. The offer grant resolved to that account using the
synthetic word. The typed objective, terms, links, date and board
position matched in every case. This covers the three scheduled offers
and their server births. The [initial replay](#matching-initial-all-file-offers)
checks five more births and one case of delivery-bank growth. Delivery-server
reuse requires a different capture.

#### Matching scheduled ALL-file deletion offers

A windowed macOS 1.6.9 capture reproduced all 86,354 opening draw records.
The probe read the rank-weighted choice at `0x10010423e`, the company selector's
array at `0x10012f221` and the mask-`0x46` target array at `0x10013a3d7`.
All five scheduled ALL deletions used a 127-entry company index and a
114-entry target pool. The company draws rejected nine entries before
accepting the five employers. Each selected target had a different owner
from its employer. Ghidra macOS revision `1792887617858:2b0e7620:3`.

| Sweep | Target | Category | Payment | Minimum / automatic rank | New files |
| ---: | --- | --- | ---: | ---: | ---: |
| 9 | LAN | Customer | 8,300 | 7 / 8 | 11 |
| 11 | LAN | Corporate | 10,000 | 7 / 8 | 9 |
| 15 | Mainframe | Customer | 8,100 | 6 / 6 | 10 |
| 26 | LAN | Software | 10,500 | 7 / 8 | 9 |
| 30 | LAN | Corporate | 9,300 | 7 / 8 | 8 |

The probe read the target bank before the child at `0x1001086f0`, the
file attributes at insertion `0x100108c46`, and the bank and offer after
publication through `0x10010910e`. Each offer used the current date and
one source link. Four went at the head of the board. Sweep 11 followed
one existing offer with the same date.

Standalone probes ran both the selected ALL-deletion constructor and
the normal `MissionGeneration::generate` dispatcher. The dispatcher used
synthetic name indexes with the captured selection bounds and rejection
positions. The selected employer, target and source-bank contents came
from the capture. Both probes matched the contact, source link, category,
payment, Contact maximum, ranks, date and board position. They matched
47 new files and 69 retained files, including the final order, memory
placement and capacity of each target bank.

Retail macOS drew 128 shuffle indices in each of these five banks and swapped
only pairs of occupied slots. The probe calculated the permutation from those
draws, then supplied equivalent swaps to the standalone's dense Linux
loop. This changed the five constructor streams from 1,464 native draws
to 1,056 replay inputs. The comparison establishes the five scheduled
ALL-file deletion offers and file banks on matched inputs. The
[initial replay](#matching-initial-all-file-offers) covers all four
pre-warm-up offers in this family.

#### Matching scheduled record change offers

A windowed macOS 1.6.9 run reproduced the 86,354 opening draw records.
The rank-0 dispatcher at `0x100104280` sent 11 type-4 offers through the
record factories. The trace captured the company index and employer
draws, including 31 rejected positions. At `0x1000ee970` it captured the
relevant fields from each of the 83 rows in bank order. At `0x1000ee987`
it read the filtered list before the draw for the target person. The
insertions at `0x10010af83`, `0x10010bd7c` and `0x10010cbf6` supplied
the published offer fields and board positions. Ghidra macOS revision
`1792887617858:2b0e7620:3`.

| Factory | Entry | Sweeps | Observed objectives |
| --- | --- | --- | --- |
| Academic | `0x10010a130` | 5, 7, 10, 23, 27 | Improve a degree twice and add a qualification three times |
| Social security | `0x10010b3c0` | 13, 22, 24 | Restore two identities and mark one person deceased |
| Criminal | `0x10010bfd0` | 2, 18, 29 | Add one high-tech fraud conviction and two robbery convictions |

An independent filter on the captured banks matched the native eligibility
list in all 11 cases. The standalone `MissionGeneration::generate` replay
used those banks and the captured employer positions, with synthetic
company names at unused or rejected positions. It consumed all 386 draws
at the expected bounds, including both backdate draws on each offer. It
matched the selected employer, target person and database, both objective
fragments, payment and Contact maximum, viewing and acceptance ranks, the
current-date stamp and the source link. Nine offers went at the head of
the board. Two followed an equal-date offer. Standalone left the record
banks and unrelated world state intact.

The [initial replay](#matching-initial-financial-and-record-offers) covers
the three pre-warm-up record offers.

Three additional 1024 × 796 retail runs used isolated profiles and
New Game seeds 7, 42 and 161803. The debugger supplied the seed and
called New Game. The ordinary scheduler selected all offer subtypes and
record rows. The captures used the same executable text section and
factory boundaries, checked at Ghidra macOS revision
`1792887617858:2b0e7620:81`. A separate libc replay matched all
87,902, 86,113 and 85,184 raw draws in those openings.

| Newly observed scheduled type-4 objective | Seed | Sweep | Eligible rows | Completion fields |
| --- | --- | --- | --- | --- |
| Create a degree | 42 | 22 | 40 | University, Systems Engineering, 1 |
| Create a degree | 42 | 26 | 40 | University, Software Engineering, 1 |
| Downgrade a degree | 161803 | 11 | 9 | University, 3, 3 |
| Clear convictions | 42 | 28 | 17 | Convictions, None, None |

An independent filter checked each captured eligibility list and selected
row. The standalone diagnostic at `ef07aaf2` replayed the 18 additional
offers and the 11 original offers through `MissionGeneration::generate`.
It matched all 1,005 bounded or normal-operand draws, the typed objectives,
payment and maximum, ranks, dates and board positions. Each result retained
its generated offer through the standalone save codec. The four captures cover all nine scheduled record-change subtypes.
The diagnostic supplies matched record banks, employer positions and
draws separately to each offer. The continuous opening and its later
callback effects remain a separate comparison.

#### Matching scheduled financial offers

A windowed macOS 1.6.9 run reproduced the 86,354 opening draw records.
The rank-0 dispatcher selected type 3 on four scheduled sweeps.
`Generate_FindData_FinancialRecord` at `0x1001092d0` received the chosen
employer and source bank. The probe read the seven-bank candidate pool at
`0x10013a3d7` and the account arrays at `0x1000d8ec6`. It captured the
source and receiver accounts at returns `0x1001093c7` and `0x100109c78`,
the balance changes across `TransferMoney` at `0x100109dfd`, and both
copies of each new receipt at the insertions starting at `0x1000d7bbd` and
`0x1000d7c40`. The offer was published at `0x100109c44`. Ghidra macOS
revision `1792887617858:2b0e7620:3`.

| Sweep | Objective | Payment | Contact maximum | Viewing / acceptance rank | Draws |
| --- | --- | ---: | ---: | --- | ---: |
| 4 | Balance | 5,500 | 6,050 | 5 / 5 | 37 |
| 6 | TraceTransfer | 6,100 | 6,710 | 5 / 6 | 47 |
| 16 | Loan | 4,900 | 5,390 | 5 / 5 | 32 |
| 19 | TraceTransfer | 5,600 | 6,160 | 5 / 5 | 47 |

The standalone `MissionGeneration::generate` replay used the captured
account keys, owners, balances and loans in the observed order. It used
synthetic names to preserve the company and bank selection positions,
keeping the chosen employer, source bank name and both bank addresses.
It consumed all 163 draws at the observed bounds, including seven rejected
employer draws and both backdate draws per offer. The typed objectives,
terms, single source-bank link and current-date stamp matched. Three
offers went at the head of the board and sweep 6 followed an equal-date
offer.

Balance and Loan left the financial world intact. The two trace offers
transferred 800,000 and 1,000,000 credits. The source returned to its
pre-credit balance, the receiver gained the transfer amount, and both
standalone copies of each type-6 and type-7 receipt matched the captured
date, source address, actor, flags, counterpart, amount and owner. The
replay used empty preexisting histories to isolate the new entries.
The [initial replay](#matching-initial-financial-and-record-offers)
covers the three pre-warm-up Balance offers. Declines and matched
scheduler and account-history replay remain separate checks. See the
[type-3 financial contract](financial-missions.md#type-3-offer-generation).

#### Matching scheduled single-file offers

A windowed macOS 1.6.9 capture reproduced all 86,354 opening draw records.
The eight scheduled single-file attempts reached the theft constructor at
`0x100106220` or the deletion constructor at `0x100107c40`. The probe read
the company and mask-2 target pools at `0x10012f221` and `0x10013a3d7`.
The company draws rejected 19 entries in total. The target pool held 38
computers, and all 31 target rejections took the enabled-proxy branch at
`0x10012f3bf`. Each accepted target passed the proxy, firewall and
trace-action checks and belonged to a company other than the employer.
Ghidra macOS revision `1792887617858:2b0e7620:3`.

| Kind | Sweeps | File sizes (GQ) | Payment range | Viewing rank |
| --- | --- | --- | --- | ---: |
| Theft | 8, 12, 21, 31 | 2–3 | 1,600–1,800 | 2 |
| Deletion | 14, 20, 25, 28 | 2–3 | 1,200–1,900 | 2 |

The probe captured each file at insertion `0x10010641e` or `0x100107dd3`
and read the bank before and after the shuffle. All eight insertion
draws selected a vacant slot in a 64-slot array. Each bank kept its
capacity. The published offers kept the current date and a single
source link. Five went at the head of the board and three followed one
or two equal-date offers.

The standalone `MissionGeneration::generate` replay used the captured
source banks and projected company and computer indexes. It preserved the
selected employer and target identities, the draw bounds and all observed
rejection positions. Each 128-draw macOS shuffle was converted into
equivalent swaps for the dense Linux loop. The eight constructor streams
went from 1,360 native draws to 524 replay inputs, with 82 dispatcher
draws in either case.

The replay matched all eight unencrypted objective files and 86 existing
file entries, including final order, memory placement and capacity. It
also matched each description variant, source link, payment, Contact
maximum, viewing and acceptance ranks, date and board position. This
comparison covers the captured scheduled single-file path. The
[initial replay](#matching-initial-offer-dates-and-single-file-offers)
covers the four single-file offers before warm-up. The
[starter replay](#matching-the-retail-starter-offers) covers occupied
insertion slots and one encrypted theft.

#### Comparing the starter gates during warm-up

The macOS hour, minute, theft and deletion draws return to
`0x100010d55`, `0x100010d7d`, `0x100010d95` and `0x100010da8`.
The theft handler at `0x10012f060` runs before the deletion gate is drawn.
Both it and the deletion handler at `0x10012f3f0` redraw the employer and
low-security target if they share an owner. They call their single-file
constructor and set the resulting offer's viewing rank to 2.

The seed-123456 macOS trace has 31 pairs of starter gates. Every successful
gate reaches the constructor's pre-insertion backdate draws. Standalone
ran 30 pairs. An independent replay of its calendar draws from the
captured RNG states matched each gate, the date sent to its constructor
and the RNG used for the following gate. Every resulting standalone
offer kept its current-date stamp, viewing rank 2 and generated target
file. Both runs retried targets that failed the low-security filter.
Every completed employer and low-security target pair had distinct owners.

| Starter result | macOS | Standalone |
| --- | ---: | ---: |
| Theft offers | 8 | 8 |
| Deletion offers | 6 | 4 |
| Constructor draws after the gates | 2,491 | 900 |
| Shuffle draws within the constructors | 1,792 | 300 |

The macOS shuffle at `0x1000e0d30` places live Data in a temporary sparse
array. Its allocator at `0x1000e1770` starts at 64 slots, and the shuffle
draws two slot indices per allocated slot while swapping occupied slots.
Every captured starter used 64 pairs. The Linux shuffle at `0x08112720`
uses a temporary array that grows by one per entry. Standalone followed
the Linux loop in all 12 captured offers. The destination banks held 1–18
live entries after insertion, and the shuffle drew exactly twice that
entry count in each case. Revisions `1792887617858:2b0e7620:3` and
`1792877132011:57ded7a6:8`.

The final macOS gates returned 1 and 0. The deletion constructor used
174 draws through the end of the New Game trace. The final standalone
gates both returned 4. Both final iterations evaluated the deletion
gate before the date test ended warm-up.

##### Repeated employer names in starter selection

The pinned Windows x86 theft and deletion entry points at
`0x004df000` and `0x004df0c0` compare the employer and target owner
names byte by byte. A match returns to the employer selector at
`0x004dc8a0`, then starts a fresh type-2 target selection. The target
helper at `0x004ded30` rejects a running security system of kind 1 or
2, or a trace action of 8 or higher. With a different owner, each
entry point runs its single-file constructor and sets viewing rank 2
on a returned offer. The native redraw has no exhaustion check.

The standalone guard checks whether the eligible employer names and
type-2 targets can form a pair before drawing. Two indexed employer
entries for one name retain both probability slots, but cannot supply
a distinct owner for a target with that name. The mission-generation
fixture leaves a single eligible target with that owner. Both starter
gates return with the same board, world and RNG state.

###### Linux starter redraws after a same-owner pair

A local Ghidra replay of the pinned GOG Linux x86 game ran the theft entry
`0x0815a520` and deletion entry `0x0815a450`. Two eligible companies and
one running type-2 target supplied a same-owner pair on the first attempt
and a different employer on the second. The probe ran the compiled
company, computer and low-security selectors. Its adapters supplied the
indexes, clear security observations and libc samples inside the intended
selection buckets.

Both entry points consumed four draws, one employer and one target per
attempt. Each called its single-file constructor once with the second
employer and the original target. A staged returned offer went through
the native viewing-rank setter `0x08104130` and changed from 5 to 2.
Returning null from the constructor adapter ended the starter after the
same four draws. The probe isolated selection and the rank override.

The standalone [mission generation check](../../tests/mission_generation.cpp)
uses portable seed 8 to select the same pairs, then runs the full
single-file constructors. It compares the resulting world with the same
input advanced past the two rejected draws and verifies the one published
offer, its new viewing rank and its original constructor terms.

#### Matching the retail starter offers

A windowed macOS 1.6.9 capture reproduced all 86,354 opening draws.
All fourteen zero gates published offers, eight theft and six deletion.
An independent calculation using the 30-day calendar matched the
constructor dates. The probe captured the selected employers at
`0x10012f085` and `0x10012f415`, the target pools at `0x10013a3d7`,
and the offers before and after the viewing-rank setter. The
127-entry company pool produced 34 rejected draws. The 38-entry target
pool produced 37 enabled-proxy rejections. All accepted targets had a
different owner from the employer. Ghidra macOS revision
`1792887617858:2b0e7620:3`.

The standalone `MissionGeneration::starter` replays used the captured
source banks and earlier board dates. Projected indexes preserved the
selected employers, targets and rejection outcomes. Equivalent dense
Linux swaps reduced the 2,491 native draws after the gates to 1,037 replay
inputs. The replays matched all fourteen offer terms, current-date stamps,
description variants, file objectives and board positions. The 14 new
files and 155 existing entries matched in final order, memory placement
and capacity. Five inserted into occupied slots and displaced the
existing file. Tick 19's theft generated a level-2 encrypted file.

Both gates fired on tick 19, with the deletion gate following the theft
constructor. A second replay ran the two constructors on one starting
board. It matched both source banks and kept the deletion offer behind
the theft at their shared timestamp. The two offers had difficulty 3
and a viewing rank of 2 after the starter override. The deletion offer
on tick 31 also matched, including its file and board insertion before
warm-up ended.

##### Carrying starter offers into the first NPC attempts

A one-pass probe at `1b784147` kept the [generated world from the first two sweeps](#carrying-the-generated-world-through-the-first-two-sweeps)
and extended the sparse insertion and shuffle comparison to starter
offers. It matched the first starter at draw 61,234 through publication
at 61,412. With the standalone computer order, the zero at 61,731 ran
the log branch and requested a source from 398 locations. Retail ran the
file branch and requested a suffix with bound 99,999.

The macOS world update at `0x10014be20` walks the computer tree through
`0x10000b9a0` and the in-order converter at `0x10000f540`. Each computer
checks the file bank before the log gate in `0x1000dadf0`. Case-insensitive
computer order matched the file-check eligibility at every position in
the first seven sweeps. The first ambient log then matched the destination
computer. Its source still differed under the standalone location index.
The first ambient file matched its destination, filename, size, placement
and bank capacity. Reinspection used macOS revision `1792887617858:2b0e7620:3`.

The probe published six scheduled offers and four starters on the carried board.
Their contacts, objective fields, payments, difficulty, rank thresholds and
links matched. The financial selector needed the captured decimal account
order for the first TraceTransfer. The 800,000-credit transfer matched
both account references, resulting balances and the named receiver.
Seven publication timestamps differed in seconds across captures. At
sweep 4 the native Balance offer was one second newer than the preceding
starter. The replay's timestamps tied and the Balance offer followed it.

The replay reached the second NPC attempt at the same deadline during
sweep 7. Its rank-4 Agent held a single-file deletion on Diagnostic Labs
and consumed no draws. The native attempt held an ALL deletion on Signal
Solutions. Its connection at `0x1000d1b70` requested the relay count with
bound 3 at draw 64,989. The replay had already advanced to the next NPC
dispatch. The probe stopped before first-save publication.

##### Matching the investigator order through the last warm-up sweep

The macOS investigator selector at `0x10013a630` builds its ranked cohort
using the case-insensitive in-order person traversal at `0x10013b190`.
The standalone dispatch provider visits the node before its left subtree.
With only the captured sweep timestamps, the probe still selected Adam
Lacey at rank 4 for the single-file deletion. In-order traversal matched
the first six retail Agent selections with either clock. The sixth
dispatch assigned Alex Balthazor at rank 9 the ALL deletion on Signal
Solutions. His sweep 7 attempt opened a connection, reported file deletion,
and matched the native callback's five draws through 64,993.

The following security reset requested a second password word under the
Linux rule. The macOS reset at `0x1001154a0` draws one word, then requests
the mutation count with bound 5. Skipping the Linux-only discarded word
in the probe matched the reset boundary at 64,996. With that change, the
captured sweep timestamps and the existing opening projections, the
probe matched the kinds and draw boundaries of all 162 scheduler callbacks
and the names and ranks of all 31 investigator selections. The comparison
checked the range widths and scaled values of all 30,439 warm-up draws
through draw 86,354. Reinspection used macOS revision
`1792887617858:2b0e7620:3`.

The comparison used temporary providers and recorded random values.
The draw capture ends at New Game return. The replay reached registration,
where the first request beyond the capture stopped that run.

##### Carrying the generated board and source banks through the first save

A follow-up replay switched to the standalone RNG after checking the
retail capture's New Game return marker at draw 86,354. Standalone
registration consumed one draw. `GameSession::publish` wrote generation 1
and `prepareSession` reopened it with identical saved world state. The
retail comparison uses New Game return as its cutoff.

The [board capture](#replaying-the-complete-warm-up-board) and the company
capture contained identical random draws but differed in their recorded
clock seconds. The company clock dated the sweep 14 scheduled deletion
one second after the preceding starter. The board clock gave both
offers the same date. With the company clock, handoffs 22 and 31 took
those two offers in the opposite order. With the board capture's own
31 sweep timestamps, all 27 handoffs matched by Agent, kind, difficulty,
minimum rank, payment and links. The 29 retained offers matched in
order with exact dates, terms, priority and links. The sole queued
deletion and its 4 March 03:00 attempt matched by Agent, terms, links
and deadline, and both persisted on reopen.

The continuous candidate held all 406 captured files in the same order
and memory placements across the 26 tracked source banks. The first
comparison found encryption and compression exchanged on 45 files.
Changing the temporary company provider to draw encryption first, as in
the [macOS constructor order](#comparing-generated-computer-contents),
matched every stored file field. Signal Solutions had 132 empty slots
and its format flag was clear, as in the retail snapshot. The change
preserved all draw and callback records in the same-clock comparison.

The probe used captured world-construction inputs, sweep dates and
random draws through New Game. The first save verifies standalone
registration and persistence on that candidate. The retail capture
gives no registration draw for comparison.

##### Carrying routes and paired logs through the first save

The macOS relay selector at `0x10013a140` reads the computer-name tree
through the in-order converter at `0x10013b110`. The random location
selector at `0x1001399e0` uses its own in-order converter at
`0x10013b010`. Both indexes use the case-insensitive key comparator
at `0x10000fbc0`. The phone and modem builders at `0x100139710` and
`0x1000fca30` format ten digits in draw order. The standalone providers
fill the digits backwards. Rechecked against macOS revision
`1792887617858:2b0e7620:3`.

The probe sorted the generated locations using their retail address
keys. It reversed the components of generated dotted addresses,
kept fixed addresses, and used the native digit order for the 80 person
phones and ten modem locations. All seven captured location arrays
matched in order. The probe matched the nine ambient appends in their
original slots, including both copies' source, owner, type, suspicion
and file-access caption. Dates used the board capture's sweep seconds.

Case-insensitive relay order produced all three captured routes and
their first-relay cleanup slots. All 17 original appends matched by
computer, source, Agent, type and payload presence. Both target copies
reached confirmed suspicion 3 on the type-2 entries. The first pass
still selected different sources for the three visible cleanup copies.
It also differed on 13 of the 14 inherited log pairs at the ambient
destinations. Using the same retail location order during computer
construction matched all 14 inherited pairs and all three visible
cleanup sources. The original bounce entries survived in their slots.

The reopened candidate retained all 23 pairs at the nine ambient
destinations, the three route effects, and the two theft reports and
one deletion report. Report order, type and linked computer matched
the native events. The draw and callback traces, mission board and
source banks still passed the first-save comparison. This replay used
temporary address projections and providers.

##### Comparing the saved warm-up report text

The windowed [registration capture](#matching-the-macos-registration-draw)
saved the retail profile with the three warm-up reports. The macOS news
serializer at `0x1000d6680` writes the date, kind, headline, two data fields
and body in that order. It writes the strings with their terminated lengths
through `0x10000f1d0`. This record layout identified the three reports in
the test save by kind and linked computer. Ghidra macOS revision
`1792887617858:2b0e7620:3`.

The standalone session probe reopened the generated first save and
resolved each saved report through the English catalog. The two
first-occurrence software theft reports and the first-occurrence Customer
deletion report matched their retail headlines and bodies byte for byte.
The comparison joined them by kind and computer, checked their stored
order and verified the dates to the minute. The two captures used
different sweep seconds. The check covers these three generated reports.

##### Carrying accounts, company histories and the schedule through the first save

The continuous candidate matched all 80 captured NPC account holders,
bank and account references, balances and loans at the first save.
All 694 opening receipt pairs matched in order and by stored fields.
With the board capture's clock, the 34 later pairs matched after mapping
the authored fee caption, with clock seconds differing by one at the
first transfer and March fee and by four at the second transfer.

The receipt capture places both transfers and the fee at second 1.
The replay used second 1 through sweep 19, bounded by the first speed-one
update and the second transfer. It used the board capture's seconds for
the later sweeps. All 728 receipt pairs then matched their captured
fields and dates after the address and fee-caption projections. Only
the 30 retail fee recipients advanced their inbox cursor once. Their
inboxes were empty at the first save. The draw trace and NPC assignments
matched the board-clock replay. One surviving offer moved ahead of two
others when their same-minute publication seconds changed. The board
comparison uses the board capture's own clock.

The replay also matched the size, growth, quote month and all twelve
prices for the 127 companies before and after both growth callbacks.
All 127 closing histories and the 11 pending event kinds and deadlines
matched the retail New Game snapshot in the saved record. Generation 1
reopened with identical world state. The
[registration capture](#matching-the-macos-registration-draw) checks the
separate registration boundary.

#### Replaying the complete warm-up board

A windowed macOS 1.6.9 capture reproduced all 86,354 draw records.
The probe read the board around publication at `0x1000d4020`, before each
NPC dispatch at `0x100144367` and at the end of New Game. Warm-up
published 31 scheduled offers, 14 starter offers and one investigation.
The probe joined each ordinary publication to the corresponding
generator replay by draw position and checked the offer kind, ordered
links, difficulty and payment. Ghidra revision `1792887617858:2b0e7620:3`.

The same draws can select a different equal-difficulty offer across runs.
Two difficulty-2 thefts paying 1,800 and 1,700 appeared in the opposite
order in two captures after their timestamps changed. Dispatch 23 chose
the offer in the same slot both times. The combined replay uses one
capture's publication order and board dates. For the changed handoff it
projects the observed link under the recovered prepend and deduplication
rules.

The shared board started with the 20 generated offers, then imported
the remaining 44 ordinary outputs from the matched production generator
fixtures at their captured insertion positions. Each kept its typed
objective and terms. The eight generated delivery sites and their
accounts followed the offers. The replay generated the investigation
from the theft attempt, matched all 31 pre-dispatch board orders and ran
`MissionExpiry` at the five captured housekeeping callbacks. Twenty-seven
offers went to NPCs and nine expired. The final 29 offers matched in
order, including the last scheduled theft and starter deletion after the
final dispatch. That board survived the save round trip.

##### Carrying the source banks through warm-up

The shared replay takes 13 source banks from the combined initializer and
first scheduled offer. It carries 29 later source-bank updates from the
verified generator outputs at their publication points. It also runs
`applyComputerActivity` for the four captured file insertions at their
computer sweeps. Liberty Computers' ambient file enters the starter
generator's input bank later in the same sweep and survives its shuffle.
At all 20 later updates to a tracked bank, the replay compares the carried
input with the capture, including named file entries and the exact memory map.
It keeps the existing standalone file IDs through each shuffle and gives
new files IDs from the destination bank's counter.

The three active NPC attempts receive those carried banks. Their 18, 20
and 15 occupied slots and memory maps match the captured attempt inputs.
The deletion clears the first bank's 132 memory slots and its detection
callback acknowledges the format. Both thefts leave the files in place.

A separate windowed macOS 1.6.9 run reproduced the same 86,354 draw
records. At the return from New Game, the probe enumerated the computer
trees used by the warm-up callback at `0x10014be20` and read each tracked
computer's file bank at offset `0x128`. All 26 banks matched the shared
replay, including the 406 remaining file entries, memory placements and
acknowledged deletion. The shared state's save and reopen retained those
banks. Ghidra revision `1792887617858:2b0e7620:3`.

This replay uses captured inputs for the separately executed generators
and the first use of each bank outside the starting checkpoint. It
checks composition from those inputs through the save. The
[continuous replay](#carrying-the-generated-board-and-source-banks-through-the-first-save)
also checks the generated banks at the first save.

##### Carrying account history through warm-up

A windowed macOS 1.6.9 run reproduced all 86,354 opening draw records.
The probe read the seven account trees before the first computer sweep
at `0x10014be53`, on both sides of the membership event at
`0x1001450e0` and `0x100145563`, and on return from New Game.
It read account number, holder, balance, loan and both log counts
for all 80 accounts. It also identified the account used by each
membership debit at `0x1000d7d80`. The two captured mission transfers
and 30 charges account for every change in those snapshots. Ghidra
revision `1792887617858:2b0e7620:3`.

The shared replay starts with those 80 accounts and imports the 694
receipt pairs produced by the [opening replay](#matching-opening-bank-receipts).
Twenty-eight fee payers are the Agents already in the NPC replay. The
replay projects the other account holders into the same state and checks
65 account visits across the six pools used by the four
[scheduled financial offers](#matching-scheduled-financial-offers).
At each transfer publication it applies the captured temporary source
credit and calls `prepareNpcBankTransfer` on the carried accounts.
The 800,000-credit transfer settles before the March fee. The
1,000,000-credit transfer settles after it. The balance and loan
offers reference the carried accounts at their publication points.

The replay runs `prepareMembershipFee` at the captured dispatch time.
All 30 charges and notices match their recorded recipients and dates.
The rule schedules its next deadline for 1 April at 01:01:01. All
80 balances, loans and paired log counts match before and after
collection and at the first save.

A second windowed macOS run reproduced all 86,354 draws and read both
copies of all 728 final receipts in account order. It captured the world
clock at the two transfer calls at `0x100109dfd` and at the fee callback
at `0x1001450e0`. The seconds at the transfer calls can vary between runs.
The shared replay at `bcefb659` supplied the dates from the same run as
the final receipt capture. All 694 opening pairs and 34 later pairs
matched the final receipt order and fields after projecting bank and
actor identities and mapping the native fee caption to the authored
catalog entry. Save and reopen preserved the full histories alongside
the mission board and pending attempt.

The probe imports the verified typed offers from their separate
generation replays. The [continuous comparison](#carrying-accounts-company-histories-and-the-schedule-through-the-first-save)
checks the same receipts when those selectors and callbacks run on the
generated world.

#### Comparing background computer activity during warm-up

The seed-123456 macOS trace contains 31 computer sweeps before the
corresponding calendar hour draws. In `Computer::Update` at `0x1000dadf0`,
the file and log check return addresses are `0x1000db007` and
`0x1000db088`. A zero file check immediately consumes the filename suffix
at `0x1001155ac` and size at `0x1000db046`. A zero log check draws from
the current locations at `0x100139ad5`. The pinned Linux x86 code at
`0x08109de0` has the same draw sequence. Revisions
`1792887617858:2b0e7620:3` and `1792877132011:57ded7a6:8`.

| Background activity in warm-up | macOS | Standalone |
| --- | ---: | ---: |
| Sweeps | 31 | 30 |
| File checks | 3,944 | 3,769 |
| Log checks | 12,069 | 11,880 |
| File requests | 4 | 4 |
| Log requests | 9 | 8 |
| Total draws | 16,030 | 15,665 |

The standalone probe reproduced the prior portable trace. An independent
calculation starting with each sweep's seed, computer order and bank
occupancy predicted every request, the four successful file placements,
the eight paired log inserts and every final RNG state.

A second probe replayed the 16,030 macOS draws through the standalone
activity rule on synthetic per-sweep worlds with the captured file and
log check order. It checked the normalized suffix and size, first-free
placement for two file requests, and rejection without losing draws for
two deliberately full banks. It also checked all nine paired log
appends and their source ranks, including locations without computers.
The [matched-bank replay](#matching-retail-background-file-and-log-banks)
also compares the original banks and source addresses.

The earlier standalone comparison used a missing Uplink Internal Services
bank. After adding the [Agent Directory source](ordinary-missions.md#agent-directory-program-and-data),
a seed-123456 replay retained the same pre-warm-up state and entered the
first sweep after draw 53,354. That sweep consumed 520 draws instead of 519.
The populated bank enables a file-activity check during the computer sweep.
Both standalone runs had 30 sweeps. The new run finished registration at draw
84,858 with 400 computers. The earlier run finished at draw 85,082 with 402.
The older standalone callback counts in this evidence describe the
pre-directory opening.

##### Matching retail background file and log banks

A windowed macOS capture reproduced all 86,354 opening draws. The probe
read the four affected file banks across `PutData` at `0x1000db06c`.
The filename factory at `0x100115540` takes the first three bytes of the
literal `companyname`, so the four names began with `com-data-`. The Linux
caller at `0x08109de0` supplies the same literal. The standalone default
now uses that prefix. Revisions `1792887617858:2b0e7620:3` and
`1792877132011:57ded7a6:28`.

The probe read the native location array at `0x100139ad5` and the chosen
address at `0x1000db0b9`. At the paired log insertion at `0x1000db0f9`,
it recorded the nine visible and original rows and checked that all
14 prior pairs retained their slots, pointers and metadata. It
captured the new file-access caption and the presence of payload fields
on existing rows.

The standalone activity replay used captured banks at the affected
addresses and projected the other computers into the observed check
order. For log draws it remapped the selected location to the
standalone address tree. It consumed all 16,030 ambient draws across
31 sweeps. All four file requests succeeded on their original banks.
The new file fields, first-free memory positions, capacities and 32
existing file entries matched. All nine new log pairs matched the
source address, date, actor, type, suspicious flag and caption.
The replay preserved the prior slots and metadata, using placeholder
strings for their existing payloads.

##### Carrying ambient logs through housekeeping

A windowed macOS 1.6.9 run reproduced all 86,354 opening draw records.
It captured the nine destination banks before the first computer sweep
at `0x10014be53`, around each paired append at `0x1000db0f9`, on
entry and return from housekeeping at `0x100145630`, and on return
from New Game. The nine destinations are distinct from the computers on
the three active NPC routes. Ghidra revision `1792887617858:2b0e7620:3`.

The shared replay starts with the 14 existing pairs. For each captured
write, it calls `applyComputerActivity` on the carried bank and the
projected location list. The nine updates consume the observed file
and log checks for those computers and the nine source selections.
Each append matches the source, date, owner, type, suspicion, and
file-access text in both copies. The replay keeps the earlier slots
and their metadata, using placeholders for the earlier payload text.

All 45 bank visits match the native before and after snapshots across
the five `MissionExpiry` callbacks. All earlier rows and nine new pairs
survive in slot order. The 23 final pairs match the retail bank
snapshots and survive the shared save round trip with the mission board,
account histories and pending NPC attempt. The replay projects only the
computer updates that produced the nine writes within the full warm-up.

#### Comparing NPC uptake during warm-up

In macOS 1.6.9, type 6 at `0x100144310` calls the Agent selector at
`0x10013a630` before scanning board offers. After an ordinary handoff it
schedules an attempt one to four hours after the notification's due date.
The priority path schedules one to two hours after that date. The callback
adds 480 minutes to the prior deadline for its successor. The pinned Linux
x86 `NotificationEvent::GiveMissionToNPC` at `0x0816bcf0` has the same
branch structure. Revisions `1792887617858:2b0e7620:3` and
`1792877132011:57ded7a6:8`.

The seed-123456 macOS trace has one Agent-selection draw per warm-up tick at
return address `0x10013a897`, always with bound 28. The first four callbacks
have no handoff. Each of the next 27 has twelve variance draws immediately
after selection, followed by the ordinary attempt-delay draw at
`0x100144d6f` with bound 4. None has the priority delay draw at
`0x100144a2b`. That accounts for 382 draws across all 31 callbacks.

The standalone opening probe captured the selected Agent's rating and the
board seen by the [checked uptake rule](../content/npc.md#checked-npc-uptake).
It reproduced the earlier standalone opening trace. The two-pass scheduler
ran 59 dispatches, each with a selection draw from 29 eligible Agents and
no Agent birth. The first seven dispatches left the board alone. The other
52 took an ordinary offer, including the twelve variance draws and the
attempt delay. None took a priority offer. That accounts for 735 draws.
An independent calculation from the captured boards and starting RNG states
matched every selected offer ID, attempt date, successor deadline and final
RNG state. The first dispatch had 17 otherwise eligible offers, all within
the seven-day gate.

#### Matching the retail NPC uptake decisions

A windowed macOS 1.6.9 capture reproduced all 86,354 opening draw records.
At `0x10013a878` and `0x10013a892`, the probe read the 127 person keys
and the 28 eligible Agents before the selection draw. It recorded the
chosen Agent at `0x100144330` and the board at `0x100144367`. The board
snapshot included each offer's date, type, difficulty, minimum rating,
priority flag and type-6 target name. The handoff at `0x100144bbf` took
the exact board object. Comparing state at `0x100144ed1` confirmed that
the same object left the board and joined the Agent's queue tail in all
27 handoffs. The other four calls changed neither list.

macOS enumerates the name tree in order at `0x10013b190` and compares
keys with `strcasecmp` at `0x10000fbc0`. The Linux selector
`WorldGenerator::GetRandomAgent` at `0x08156aa0` calls the index
enumerator at `0x081627f0`, whose routine at `0x08162770` emits each root
before its children. The base rule follows the Linux preorder. The
matched replay supplies the eligible Agents in captured order, preserving
the selection pool without assuming equivalent trees. Ghidra revisions
`1792887617858:2b0e7620:3` and `1792877132011:57ded7a6:28`.

The replay called `NpcMissionDispatchRule` with the captured board, Agent
ranks and calendar inputs. It supplied the macOS bounded selection and
delay results and all twelve raw variance draws per handoff. The base rule
matched all 31 Agent selections, all 27 exact offer positions and the four
no-offer results. It requested assignment at the captured draw boundary,
consumed all 382 draws and matched each attempt and successor deadline
captured at `0x100144dcb` and `0x100144e65`. This comparison covers the
selected decisions on matched inputs. The [coupled replay](#matching-retail-npc-grants-and-queue-carryover)
follows the resulting assignments and attempts.

#### Comparing NPC attempts during warm-up

In macOS 1.6.9, the scheduled attempt at `0x100140900` resolves the saved
Agent name and calls the queue-head dispatcher at `0x1000d0cc0`. The
dispatcher consumes the head after its case runs. Its kind-1 and kind-2
handlers at `0x1000d0e40` and `0x1000d0f70` establish a connection only for
raw ALL objectives. Their shared connection draws the relay count at
`0x1000d1bbb` and later chooses the cleanup segment at `0x1000d1c65`.
The theft and deletion consequence draws return to `0x1000f7294` and
`0x1000f7188`, respectively. Revision `1792887617858:2b0e7620:3`.

The seed-123456 macOS trace shows three such connections during warm-up.
One ALL deletion used two relays. The two ALL thefts used four and two
relays. The four-relay theft drew 21 at the consequence gate and entered
investigation generation. The other two drew 56 and 69, above the gate.
The draw trace reveals the active connection cases. The
[scheduler trace](#comparing-all-warm-up-callbacks-and-carryover) also counts
the attempts that consumed no draws. The
[retail attempt capture](#retail-attempt-effects-and-breach-counters) follows
the resulting head removal, format and breach evidence.

The standalone probe matched 51 attempts to the Agents and deadlines
from the earlier uptake capture. All 51 consumed their current queue head.
The 29 named-file jobs and 14 financial or record jobs did so without
other world changes or RNG draws. Three ALL thefts preserved their target
file banks and published three news items. Five ALL deletions cleared 96
files while retaining their banks' capacities. The eight connections
appended 46 route logs. Three attempts published investigation offers.
Together the active attempts used 130 draws.

The final second pass queued one already-due attempt after detaching its
due prefix. A separate probe published the first save, reopened it in a
fresh process, and verified the same event sequence, deadline, Agent and
queue head. The first live world update consumed that event and its head.

#### Matching retail NPC grants and queue carryover

A windowed macOS 1.6.9 capture at revision `1792887617858:2b0e7620:3`
reproduced all 86,354 draw records. Around the call to `Agent::GiveMission`
at `0x100144bbf`, the probe read the Agent's queue, links, codes and
current-account selector. It captured link and code requests at
`0x1000cee60` and `0x1000cf010`, and watched for a balance change at
`0x10013c440`. The 27 assignments went to 16 Agents. Every recipient had
one account at index zero. All offers had payment status zero and made no
balance-change call. The 29 link requests added 28 entries. All requested
locations were already visible and stayed visible. The two code requests
added two entries.

The attempt event at `0x100140900` resolves its stored Agent name before
calling the queue-head dispatcher at `0x1000d0cc0`. For every attempt,
the captured owner and deadline resolve to an earlier assignment. Readback
at the scheduler return `0x100142973` shows 26 consumed heads. The remaining
assignment's deadline matches the only attempt in the captured final queue.

The standalone probe joined the captured dispatches, grants and attempts
by callback kind and stored deadline in the full scheduler trace. It ran
`prepareNpcMissionDispatch` with the captured board order and 28 eligible
Agents, using synthetic names in the same order. All 31 dispatches
matched the Agent, choice, draw count and successor deadline. The
27 handoffs matched queue appends, 28 added links and two codes,
preserving account state. The base rule consumed all 382 uptake draws.
The investigation created by the sweep 11 theft remained on the board
through 21 captured dispatches. Those dispatches used the produced offer
with its retained ID, date and target.

The attempt entry point consumed the same 23 named-file, financial and
record heads with no other state changes. It also executed the
[three active attempts](#matching-the-active-retail-npc-attempts) with
their captured routes and draws. When the last theft targeted a computer
used as a relay by the previous theft, it retained the earlier paired
bounce and appended its own connection and disconnect. The two theft
reports and investigation offer survived the later assignments and
attempts. The formatted bank carried its flag into
[deletion detection](#matching-attempt-detection-and-counter-rollover).

The probe encoded the shared world at the captured final date and
decoded it with the same head and already-due event. The next dispatch
used that event's Agent and consumed the retained head. The recurring
uptake deadline also survived decoding. The
[generated checkpoint](#carrying-the-generated-board-into-npc-uptake)
supplies the first 20 ordinary offers. The
[full board replay](#replaying-the-complete-warm-up-board) uses later
generator outputs in their observed order. The replay still supplies
the eligible cohort, relay and source-bank inputs.

#### Retail attempt effects and breach counters

A windowed macOS 1.6.9 capture at seed 123456 reproduced all 86,354 draw
records. At the entry of `0x1000d0cc0` and the return to the scheduler at
`0x100142973`, the probe read the Agent mission queue at `+0x2c0`. All
26 attempts removed exactly one head and kept the remaining missions in order.
The 23 attempts outside the ALL branches consumed no draws and added no
news or offers. The three ALL attempts wrote 17 connection and
disconnect log rows. The two ALL thefts added two stories and one
investigation offer in total.

The ALL deletion called the DataBank format routine `0x1000e0b90` from
`0x1000d1089`. At that call and its return, the file bank went from 18
occupied file slots to zero. It kept 132 memory slots, cleared all 127
occupied memory references and set the pending deletion flag. The attempt
added no immediate story or offer.

The probe recorded the visible row passed to the log append at
`0x1000ea880`, then matched the same row in the same bank at each later
breach call to `0x1000f6e80`. All three ALL attempts wrote a type-2 row
that the breach scheduler later visited with suspicion 2 in both copies.
The breach increment at `0x1000da9e0` raised the recent and current-period
counters from zero to one. Both log copies then had suspicion 3. The
capture registered three calls to the increment routine. The first came from
the deletion target in the March 1 sweep, before that sweep's
[monthly rollover](#matched-retail-recent-hack-replay). The two later
increments came from the theft targets. These reads used macOS revision
`1792887617858:2b0e7620:3`.

#### Matching the retail NPC routes and cleanup

A windowed macOS 1.6.9 capture reproduced all 86,354 opening draw records
with the temporary tracer isolating the game's main-thread RNG stream.
For the three ALL attempts, the probe read the rank at entry to
`Agent::EstablishConnection` (`0x1000d1b70`), the ordered mask-14 pool before
its draw at `0x10013a3d7` and the completed route before connect at
`0x1000d1c4d`. The same 83 candidates appeared in the same order in all
three cases. Every relay draw supplied a usable address, so none needed a
retry or a new Internal Services computer. Ghidra macOS revision
`1792887617858:2b0e7620:3`.

| Warm-up sweep | Objective | Agent rank | Relays | Route draws | Log appends |
| ---: | --- | ---: | ---: | ---: | ---: |
| 7 | ALL deletion | 9 | 2 | 64,989–64,992 | 5 |
| 11 | ALL theft | 9 | 4 | 70,748–70,753 | 7 |
| 13 | ALL theft | 10 | 2 | 72,524–72,527 | 5 |

All three connections started a trace and selected the first relay for
cleanup. The bank read after selection at `0x1000d1ffb` contained the new
type-5 bounce in both copies. Before disconnect at `0x1000d24ff`, the
visible slot took the first row from a different source, a type-1 entry,
with the bounce timestamp and suspicion zero. The original bounce remained
intact. At return `0x1000d250c`, both copies of the target's type-2 entry
had suspicion 1 and both copies of the type-3 disconnect had suspicion 0.
The route contained only the local address after reset.

A standalone probe ran `prepareNpcConnection` with the captured pool order,
rank, date, trace flag, relay log slots and 14 bounded draws. It matched the
route addresses, cleanup slot and paired log states, all 17 appends and the
final local route. The probe used synthetic computer names to reproduce the
macOS pool order and synthetic log owners and payloads. The comparison
covers log types, sources, timestamps, suspicion, actor ownership and field
presence. Opening-wide pool construction and unobserved cleanup branches
remain outside this replay.

#### Matching the active retail NPC attempts

A windowed macOS 1.6.9 capture reproduced all 86,354 opening draws. At
`0x1000d250c`, after each connection, the probe read the target file bank
and the assigned mission's numeric fields and first link. At the attempt
return `0x100142973` it compared the bank, board and news counts. The theft
handler at `0x1000f71d0` passes the captured category and total to the story
publisher at `0x100118640` before the chance draw. The deletion branch at
`0x1000f70e0` makes that draw after the attempt has formatted the target.
The accepted theft calls `0x10010ec70` with the computer on the first
mission link. Ghidra revision `1792887617858:2b0e7620:3`.

| Warm-up sweep | Objective | Draws | Chance draw | Stories | Investigation offers |
| ---: | --- | ---: | ---: | ---: | ---: |
| 7 | ALL deletion | 5 | 56 | 0 | 0 |
| 11 | ALL theft | 37 | 21 | 1 | 1 |
| 13 | ALL theft | 5 | 69 | 1 | 0 |

A private standalone probe ran `prepareNpcMissionAttempt` with the
captured routes, file-bank slots and 47 draws. It kept synthetic existing
filenames, log text, account values and word-list contents. It matched
the 17 log appends and cleanup pairs, all three head removals, and the
bank outcomes. Deletion cleared 18 entries and 127 occupied positions,
retained capacity 132 and set the format flag. Both thefts preserved their
bank layouts and published type-4 reports for the captured sources.

The sweep 11 theft inserted the same kind-6 investigation at the head of
the board for the assigned Agent. It matched the date, first link,
difficulty 7, minimum 7, acceptance 8, payment 12,800, maximum 14,080 and
ordinary priority. One security-3 account and its usable code were issued
on the target. The replay compared the account and code together using
the synthetic word list and the base rule's username draw order. The
existing board entries kept their order and fields. The
[shared session replay](#matching-retail-npc-grants-and-queue-carryover)
also executes these three attempts in order and carries their results
through the subsequent NPC callbacks. The
[security replay](#matching-attempt-detection-and-counter-rollover) follows
their generated logs through confirmation and monthly rollover.

#### Matching detection, deletion news and the admin reset

A windowed capture followed the first detection of the same three type-2
logs. It read the paired 1-to-2 writes at `0x1000da2e8`, the deletion
publisher at `0x1001192e0` and the reset at `0x1000da430`. The first target
entered with its deletion flag set. The sweep drew the Customer category,
published one report and cleared the flag before resetting the admin
credential. The other two targets entered with the flag clear and published
no report. Each reset wrote one admin credential and enabled three systems
that were already on. The probe counted writes without recording credentials.

The macOS capture used one word selection and 0, 2 and 1 mutations,
respectively. The relevant RNG prefix through draw 72,532 matched the
earlier seed-123456 run. The instrumented opening returned after 30 sweeps,
so this comparison uses the three observed detection calls. Ghidra
macOS revision `1792887617858:2b0e7620:3` confirms the ordering.
The Linux reference checks and discards a word before selecting the
base word. The base pack uses that extra draw.
[Complex password evidence](password-administration.md#company-and-lan-password-draws)

A standalone probe replayed the actual target type, log slots, pending
deletion flag, system states and bounded draws, with a valid extra word
draw before each macOS reset stream. All three runs matched the paired
suspicion 2, one admin update and unchanged enabled systems. The first
staged one Customer deletion report before the password change. A second
probe ran each single due callback through the normal world update. It
checked the paired logs, the published admin change and the retained
132-slot bank with its deletion flag cleared. The deadline was placed one
second before the captured world date to isolate one sweep. Both probes
used synthetic accounts and compared reset effects and ordering.

#### Matching the three confirmed breaches

Another windowed capture reproduced the same draw stream and tracked writes
to the suspicion field at `0x1000ebd40`. In all three log pairs, the NPC
attempt moved both copies from 0 to 1. The breach sweep later in that
world update moved both to 2. The next sweep moved both to 3. The probe
read the inputs and effects of the confirmed-breach call to `0x1000f6e80`
at `0x1000da281` and `0x1000da286`. Each target was a running ordinary type-2 computer.
Each log identified the NPC who had attempted the mission.

The deletion target had trace action 5, below the investigation gate of 8.
The two theft targets had action 9. Their chance draws at `0x1000f6f15`
returned 85 and 64, outside the qualifying range of 0 through 29. The
three confirmed-breach calls added no news or offers. Each incremented
the recent and current-period counts by one.

A temporary standalone probe used the captured dates, target type, action,
log slots and suspicion 2 inputs with synthetic identities. It supplied the
recorded chance results to the normal world-update path. All three cases
matched the paired suspicion 3, counter increments and unchanged news and
offer counts. The probe checked that the prepared update left the live
state untouched until commit. Each overdue standalone update ran a second
sweep under the Linux scheduler rule and advanced the stored deadline
twice by eight hours. The consumed row produced one result across both
passes. The retail macOS update ran one sweep.

#### Matching attempt detection and counter rollover

The combined standalone replay joins the attempt, detection, confirmation
and counter captures in recorded scheduler order. The independent
captures differ in their within-sweep clock readings. The joined replay
advances earlier readings to the preceding callback's date when needed.
These adjustments were at most seven seconds and stayed within the same
day. The shared state retains the exact log date produced by each active
attempt.

The replay ran the public `GameSession::prepareSecurityReset` command on
checkpoints of that state. Each command received the type-2 log with the
original Agent and date from `prepareNpcMissionAttempt`. Detection changed
both copies from suspicion 1 to 2 and reset the target's admin credential.
The deletion produced one Customer report, consumed the format flag and
kept the empty 132-slot bank. Confirmation advanced both copies to 3 and
incremented each target's recent and current-period counts once. The six
security commands used the captured action gates and draw results, including
the base pack's extra discarded password draw for each detection. Each
commit matched its prepared snapshot. The resulting logs, accounts, banks,
news and counters fed the subsequent steps of the shared replay.

The first confirmation fed the March 1 recent-hack rollover in the same
sweep. The deletion target moved from `(1, 1, 0)` to `(1, 0, 1)` in
recent, current-period, previous-period order. All four recent-hack callbacks
matched the captured nonzero counters and successor deadlines without draws.
The final save round trip retained the three confirmed log pairs, counters,
reports and pending attempt. Other opening callbacks still need to generate
the input world and its full event stream.

#### Comparing housekeeping and interest during warm-up

The macOS type-8 handler at `0x100145630` visits computer logs through
`0x1000da5f0`, then scans Uplink news and offers backwards through
zero-based index one. It uses 40 days for logs, 30 days for news and offers, and
adds 10,080 minutes to its own due date. Type 9 at `0x1001460e0`
skips the account loop when the Player's account list is empty and adds
43,200 minutes to its due date. The pinned Linux handlers at
`0x0816ca70` and `0x0816c590` use the same cutoffs and advances.
The first macOS sweep brackets both callbacks at draw 60,670 with
no intervening draws. Revisions `1792887617858:2b0e7620:3` and
`1792877132011:57ded7a6:8`.

The seed-123456 standalone opening probe reproduced the earlier trace
and recorded the banks, board and news list around all five type-8
dispatches. Independent cutoff and compaction checks matched the
retained offer IDs, news dates and paired log dates in order. The first four callbacks retained
every offer. The fifth processed its 22 March deadline that evening
and removed two initial offers, taking the board from 40 to 38. No
computer log or news row expired in this run. Every successor was
seven days after the previous due date. Type 8 left the RNG cursor
unchanged on all five dispatches.

The standalone type-9 callback ran just after midnight on 24 February
with registration pending. It left the balance, loan, inbox and RNG
cursor unchanged and queued 24 March at midnight. The last sweep ran
on 23 March at 21:54:01. The separate [first-save check](#checks-and-limits)
verifies that registration opens the 3,000-credit account with the
scheduled March deadline intact. The [interest comparison](#comparing-unregistered-player-deadlines-and-interest)
checks the native empty-account path.

#### Matched retail housekeeping replay

A windowed LLDB capture at seed 123456 recorded the five type-8 visits in
macOS 1.6.9. The capture reproduced the earlier 86,354 draw records byte for
byte. It read each computer's two log arrays around the call at
`0x100145744` and return at `0x100145749`, keeping both dates and slot order.
At `0x10014578b` it captured the Uplink offer and news lists in list order.
Their heads are at Uplink `+0x190` and `+0x208`, and the dates are at Mission
`+0x180` and News `+0x28`. The probe read the lists again at scheduler return
`0x100142973`. These fields were checked against macOS revision
`1792887617858:2b0e7620:3`.

The first four native board counts stayed at 20, 27, 31 and 34 respectively.
The fifth pass removed nine offers, leaving 28 of 37. News counts were
0, 1, 3, 3 and 3 and remained unchanged. The 3,200 visible log entries
kept the same paired dates in slot order across 1,946 bank visits. No
captured bank had a log old enough to expire or a hole to compact. Each
event used zero RNG draws and advanced its stored deadline by seven days.

A temporary standalone probe passed the captured dispatch dates, dated rows
and paired log slots to the base `MissionExpiry` rule with synthetic text
and stable per-snapshot IDs. It matched the retained offer and news order,
all 613 nonempty bank snapshots, the five successor deadlines and zero RNG
consumption. This replay compares the housekeeping inputs and effects.
The [scheduled synthetic checks](ordinary-missions.md#type-8-log-and-news-housekeeping)
cover expired news rows, expired logs and compaction.

##### Two pending housekeeping callbacks

A windowed macOS 1.6.9 check staged two type-8 deadlines one second apart
on May 20 in a copy of the seed-123456 save. The save retained both events.
At equality neither ran. At the second deadline, the first callback kept
the offer and news rows exactly 30 days old and the paired log exactly
40 days old. The first offer and news rows survived even though they were
older. The callback left three offers, three stories and two visible logs
across 396 computer banks. It compacted the remaining visible and original
rows together, using the visible dates for retention.

After reopening, the second callback ran one second later and removed the
three boundary entries. Two offers, two stories and one paired log remained.
Both successors were seven days from their respective stored deadlines.
The resulting order and all retained rows survived a final reload. Neither
callback consumed a draw. Ghidra revisions `1792887617858:aebc3458:3` for
`/macOS/Uplink` (`0x100145630`, per-computer call `0x1000da5f0`) and
`1792877132011:0c9fe5fc:3` for `/Linux/uplink.bin.x86`
(`NotificationEvent::ExpireOldStuff` at `0x0816ca70`) confirm the
separate reads of the world date and the event's deadline.

The standalone `mission-expiry-contract` checks both dispatches across saved
boundaries using synthetic entries. Each successor keeps its own insertion
sequence, and opening preserves the other queued work.

#### Comparing breach checks, deadlines and monthly notices

The macOS type-3 handler at `0x100143de0` visits the computer index,
then advances its due date by 480 minutes. Type 4 at `0x100143fe0`
checks the Player's assigned deadlines and advances by 1,440 minutes.
Linux handlers `0x0816cd70` and `0x0816c4c0` use the same intervals.
The macOS trace brackets both first-sweep callbacks at draw 60,669.
The macOS type-5 handler at `0x1001440c0` uses the day-22 recurrence
boundary. Type 7 at `0x1001450e0` charges actors with positive Uplink
rank and advances the prior deadline by one month. Revisions
`1792887617858:2b0e7620:3` and `1792877132011:57ded7a6:8`.

The seed-123456 standalone probe reproduced the earlier RNG and phase
trace. Its 59 type-3 dispatches made eight record-bank changes and 16
computer log-bank changes across the run. They published five news items
and one investigation offer. Fourteen dispatches consumed RNG, for
89 draws in total. The 30 daily type-4 dispatches found no Player
assignments and left the world and RNG unchanged.

Type 5 ran four times, starting on 1 March before the equal-date
membership callback. Independent calculation from the prior event date
matched the weekly successors and the rollover to 1 April at
01:01:01. Recomputing the counters from the current world day and
captured inputs matched every result. The counters were unchanged
in these sweeps.

Type 7 visited 127 actors at its March dispatch. Comparing the
captured ranks, current-account balances and inbox sizes verified
30 NPC debits of 300 credits and 30 corresponding notices. Each
debit appended a bank log. The Player still had rank zero and
received neither a debit nor a notice. Type 7 queued 1 April at
01:01:01. Types 5 and 7 consumed no RNG. The
[full callback comparison](#comparing-all-warm-up-callbacks-and-carryover)
records later native dispatches and the membership calls.

#### Comparing unregistered Player deadlines and interest

A windowed LLDB capture of the same macOS 1.6.9 executable at seed 123456
read the Player's account, assigned-mission and inbox list counts at each
type-4 and type-9 callback. The probe read the pointer returned by the
Player lookup at `0x100144007` and `0x100146120`, then read the same lists
after each callback returned to the scheduler at `0x100142973`.
The account list count is at Player `+0x128`, the assigned-mission count
at `+0x2e0` and the inbox count at `+0x100`. The first two fields also
gate the account and mission loops at `0x100146120` and `0x1000d0a1e`
respectively. This used the pinned macOS program at revision
`1792887617858:2b0e7620:3`.

All three counts were zero before and after every one of the 30 deadline
checks and the one interest callback. The comparisons with the standalone
notification and housekeeping probes matched the scheduled dates, empty
mission and account inputs, absence of related changes, and zero RNG
consumption in both callbacks. Type 4 advanced the previous deadline by one
day on each call. Type 9 advanced the single February 24 deadline by 30 days.
At New Game return, both queued deadlines were March 24 at midnight.
The capture that included the final queue used 87,209 draws across the
entire warm-up. The matched outcomes here cover the empty Player lists.
Other callbacks ran on different draw streams across the two builds.

Accounts with outstanding loans and overdue assignments during live play
have separate [interest](loan-interest.md) and
[mission deadline](fines.md#selected-fine-expiry) contracts.

#### Comparing the first campaign deadline

In Linux revision `1792877132011:57ded7a6:8`, `Run_Act1Scene1`
`0x0814d4c0` schedules Act 1 scene 2 for 25 March 2010 plus one hour
draw below 12. macOS revision `1792887617858:2b0e7620:3` uses the same
calculation in `0x10011be30`. The seed-123456 macOS trace records raw
`2013951776` at draw 55,915, returning to `0x10011be8d`. The bounded
wrapper yields hour 11. In the earlier standalone run, draw 53,354
immediately before warm-up reached state `3532499386`. The modulo mapping
assigned hour 10. Applying the [scaled inquiry draw](ordinary-missions.md#scaled-inquiry-draws)
to its raw value `670876462` gives hour 3. The recorded dates below use
the original runs.

Both native New Game loops set speed 1 before warm-up. At that speed the
date update (Linux `0x08121e00`, macOS `0x1000f4df0`) adds at most one
second per call. The body starts before
midnight on 24 March, runs the world and scheduler, then draws the
calendar advance and both starter gates. Only a date still before that
midnight enters another iteration. The scheduler can therefore test
the campaign deadline as late as 24 March at midnight. The Linux
second pass uses the same world date.

Replaying the macOS hour and minute draws bounds the date after the
last iteration to 25 March between 01:17:01 and 01:17:31, allowing for
the observed first one-second update and any later ticks. The trace
ends at New Game return, before registration. Standalone's last sweep
ran at 21:54:01 on 23 March. Its final calendar draws advanced the
date to 23:44:01 on 24 March. The synthetic startup check separately
verifies that creation and reopening preserve the deadline. The
default opening scene remains strictly due and its effects occur in live play.

#### Comparing all warm-up callbacks and carryover

Two additional macOS 1.6.9 captures at seed 123456 reproduced the previous
86,354 draw records byte for byte. The LLDB probe read the callback target
from the event vtable at `0x100142970` and the draw cursor before that call
and at `0x100142973`. Notifications dispatch at `0x1001438f0` using the
type at event offset `+0x30`. NPC attempts dispatch at `0x100140900`.
The second capture read the outstanding list at New Game return. The game
ran against a temporary profile. These reads used Ghidra revision
`1792887617858:2b0e7620:3` and the executable section hash above.

A standalone probe on baseline `6725530d` instrumented the current
session and RNG code outside the source tree. With the base pack, macOS
resources and portable seed 123456, it reproduced 84,858 draws through
registration. Standalone numbers in this table include the Directory file
bank added after the earlier warm-up comparisons.

| Callback | macOS calls | macOS draws | Standalone calls | Standalone draws | Standalone second-pass calls |
| --- | ---: | ---: | ---: | ---: | ---: |
| Type 1, growth | 2 | 7,002 | 2 | 7,018 | 0 |
| Type 2, mission generation | 31 | 4,348 | 57 | 6,951 | 27 |
| Type 3, breach checks | 31 | 15 | 59 | 200 | 29 |
| Type 4, assigned deadlines | 30 | 0 | 30 | 0 | 3 |
| Type 5, recent hacks | 4 | 0 | 4 | 0 | 0 |
| Type 6, NPC uptake | 31 | 382 | 59 | 696 | 29 |
| Type 7, membership fee | 1 | 0 | 1 | 0 | 0 |
| Type 8, housekeeping | 5 | 0 | 5 | 0 | 0 |
| Type 9, loan interest | 1 | 0 | 1 | 0 | 0 |
| NPC attempt | 26 | 47 | 48 | 61 | 25 |
| Total | 162 | 11,794 | 266 | 14,926 | 113 |

The independent replay starts from the nine opening notifications and
the campaign deadline in each build. It uses the 30-day calendar, strict
due comparison and insertion order for equal deadlines. It reconstructs
every recurring deadline and each ordinary NPC attempt delay from the
captured draws. The macOS scheduler detaches one due prefix. Linux
`EventScheduler::UpdateProcessEvents` at `0x08169b70` reports whether
the queue size changed after detaching and dispatching the prefix.
`Update` at `0x08169ce0` repeats on a change, up to two passes total.
Those reads used revision `1792877132011:57ded7a6:28`.
The replay matches every observed callback and deadline and the eleven
queued events in both runs. The measured callback spans account for every
scheduler draw.

The macOS run schedules 27 NPC attempts, runs 26 and carries one into
live play. Twenty-three attempts consume no draws. Standalone schedules
49, runs 48 and also carries one. The final dates are 25 March at 01:17:07
in the second macOS capture and 24 March at 08:14:01 in standalone.
In both queues the pending attempt and five recurring notifications are
already due by those dates. The campaign scene has yet to reach its deadline,
25 March at 11:00 in macOS and 10:00 in standalone. The observed native
campaign event uses the scene dispatcher at `0x100147c30`.

The [monthly fee replay](#monthly-membership-fee) compares the March
balances, paired logs and delivered notices under matched inputs. The
[empty Player lists](#comparing-unregistered-player-deadlines-and-interest)
match through all assigned-deadline and interest visits. The
[housekeeping replay](#matched-retail-housekeeping-replay) uses the captured
native board, news and log dates. The
[growth replay](#matched-retail-company-growth-replay) matches both monthly
passes on the retail company histories and draw order. The
[recent-hack replay](#matched-retail-recent-hack-replay) compares all four
visits on the captured computer counters. The [NPC uptake replay](#matching-the-retail-npc-uptake-decisions)
matches the Agent, offer and dates on each captured board. Comparing the
coupled callback effects still requires matching their starting worlds.

##### Isolating the second warm-up pass

A local probe linked the standalone session at `6fff3d3a` against the
macOS resource set with portable seed 123456. In its diagnostic run it
limited `SessionSecurity::prepareEvents` to one pass during warm-up. Both
runs used the same base pack, world construction, calendar and callbacks.
The traces agree through 11 callbacks and 58,648 RNG range requests.
The first differing callback was the security reset due on 24 February
at 16:00. The default ran it on its second pass on 25 February at
05:10:01. The diagnostic reached it in the next sweep, on 26 February
at 08:51:01. Draw 58,649 had range 1 through 29 in the two-pass NPC
dispatch and range −6 through 5 in the one-pass run.

| Standalone measurement | Default two passes | Diagnostic one pass |
| --- | ---: | ---: |
| Warm-up sweeps | 30 | 31 |
| Scheduled callbacks | 266 | 162 |
| Scheduler draws | 14,926 | 10,360 |
| Total draws through first save | 84,858 | 80,809 |
| Computers at first save | 400 | 393 |
| Board offers at first save | 37 | 30 |

An independent replay reconstructed both callback sequences and all
eleven pending deadlines. Both runs wrote and reopened the first save
with the same world and RNG cursor as at publication. The diagnostic
one-pass run saved at 22:15:01 on 24 March. The default saved at 08:14:01
that day.

The one-pass run matched every per-kind callback count in the macOS
capture. Kind and scheduled deadline matched at 47 of the 162 dispatch
positions. Ten of the eleven pending events matched in order and
deadline, including all six overdue events. The campaign deadline was
10:00 on 25 March in the probe and 11:00 in the capture. Mission
generation used 2,949 scheduler draws in the probe and 4,348 in the
capture. The earlier construction differences and the callback state
and timing differences remain part of the continuous comparison.

###### Testing the second pass on matched opening prefixes

The GOG Linux x86-64 program `/Linux/uplink.bin.x86_64` in
`/Users/alex/Uplink.gpr` uses base `0x00400000`, language
`x86:LE:64:default` and SHA-256
`528ad882edf20519c6b8243512eca0c5aab81a5528ac2506558899fcd157b3db`.
In Ghidra revision `1792874149574:69fb315e:3`,
`Game::NewGame` at `0x00413cf0` creates the opening queue and runs the
world update before the calendar and both starter draws. `World::Update`
at `0x00506b60` calls the scheduler at `0x00500ff0` after the object
updates. The pass at `0x00500ea0` detaches the strict due prefix and compares
the final queue length with its length after detachment. A change permits
one more pass. Insertion at `0x005010e0` keeps equal dates in arrival
order. In the pinned Linux x86 listing, `0x08169cba` subtracts the detached
count from the original queue length. `0x08169cc0` reports whether that
remainder differs from the live count after dispatch. The update tests
that result at `0x08169cf9` and caps dispatch at two passes at `0x08169d00`.
`NumberGenerator::RandomNumber` at `0x004df890` uses two `CVTSI2SS`,
two `MULSS` and one `CVTTSS2SI`, with scale `2^-31` at `0x00522f08`.
Its bounded arithmetic matches macOS on equal raw inputs.

<a id="archived-linux-scheduler-variants"></a>
The Linux scheduler changed across releases. The archived 1.54 and 1.55
builds call scheduler update at `0x0817ac0e` and `0x08167e04` respectively.
Their update bodies at `0x08174846` and `0x08161b6c` detach the due prefix,
run that batch and return. Each works like the pinned macOS release for
events queued during a callback. The one-pass update leaves them queued
for a later sweep.

The unpacked 1.31 static and dynamic builds call the scheduler at
`0x08132157` and `0x0812dfc7`. In its update bodies at `0x0812b780` and
`0x081275f0`, the scheduler calls each due head directly, removes slot zero
and reads the live head again. That loop uses neither a detached batch nor
a fixed pass count. This comparison uses the same patch binaries as the
[LAN constructor audit](ordinary-missions.md#stock-creation-and-profile-loading).

Standalone follows the pinned GOG scheduler. The session clock check queues
an already-due successor during pass two, saves it, and executes it on the
next admitted sweep before the two equal-date successors.

The matched macOS seed-7 and seed-123456 replays enabled the two-pass
scheduler from world construction and used the captured first two sweep
dates. On sweep two, both dispatched the second security reset due at
16:00 on 24 February. The reset consumed no draws. Both then entered the
NPC dispatch for that same deadline. Seed 7 requested an investigator
from 29 slots on draw 61,685. Seed 123456 requested one from 28 slots on
draw 61,298. The captured macOS scheduler had already returned to New
Game, whose next call at `0x100010d55` used bound 12 for the calendar hour.

A continuation used the same Park–Miller recurrence, independently
checked against every raw value in both captures. After the width change
it let the standalone rules choose the bounds and calendar. The diagnostic
kept the macOS constructor and traversal inputs and stopped inserting
captured map draws. Within each seed, using either bounded conversion gave
the same callback sequence and counts.

| Two-pass diagnostic result | Seed 7 | Seed 123456 |
| --- | ---: | ---: |
| Warm-up sweeps | 31 | 30 |
| Warm-up callbacks | 276 | 270 |
| Warm-up callbacks on the second pass | 116 | 113 |
| Live callbacks through sweep nine | 54 | 58 |
| Draw cursor at first-save reopen | 97,899 | 97,444 |
| Queued events at first save | 14 | 11 |

Both saves reopened with their first inquiry deadline still queued.
The [one-pass seed-7 replay](#seed-7-campaign-handoff-before-registration)
had already dispatched it before registration. The continuation checks
the schedule effect on the same raw stream with the standalone rules.
The Linux binary findings come from static inspection.

###### Applying the second pass in retail macOS

Two windowed macOS 1.6.9 probes repeated the native scheduler call during
the second warm-up sweep. At `0x10014be85` the debugger returned to the
call setup at `0x10014be7c` when the queue length differed from the length
after detaching the due events. This used the Linux two-pass criterion
with the macOS scheduler body at `0x1001427f0`. Both probes supplied the
first two dates from the original captures. The original call site,
bound and raw value matched on every draw before the extra pass. Ghidra
macOS revision `1792887617858:2b0e7620:51`.

| Seed | Matched original prefix | Extra second-sweep draws | Next calendar draw |
| ---: | ---: | ---: | ---: |
| 7 | 61,684 | 37 | 61,722 |
| 123456 | 61,297 | 1 | 61,299 |

The extra pass handled a security reset and NPC dispatch in both runs.
Seed 7 then handled one mission-generation event. The standalone
diagnostic matched both callback sequences and all the extra draw bounds
and values through the next calendar draw.

The probes repeated the same conditional pass on every warm-up sweep.
The standalone diagnostic matched the pass number, kind, deadline and
draw span for all 276 seed-7 callbacks and all 270 seed-123456 callbacks.
It matched all 61,102 continued draw requests and results through New Game
return at draws 92,846 and 91,237. The first sweep-clock difference was
one elapsed second in sweep five. At return the retail clock was eight
seconds ahead for seed 7 and seven seconds ahead for seed 123456. Both
probes stopped before live menu updates and registration.

###### Carrying the two-pass probe through the first save

Two more windowed macOS 1.6.9 probes continued seeds 7 and 123456
through nine live sweeps using the same conditional second pass at
`0x10014be85`. The replay supplied the native map draws after sweep one
and after registration. Each run matched the other draw requests and
results, the pass, kind, deadline and draw span of every scheduler
callback, and the ordered pending queue after each sweep.

| Seed | New Game return draw | Retail clock lead during live sweeps | Map draws after sweep one / registration | Matched draws | Matched callbacks |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 7 | 92,846 | 8 seconds | 357 / 1,259 | 5,148 | 55 |
| 123456 | 91,237 | 9 seconds | 712 / 1,075 | 6,059 | 58 |

The debugger invoked registration at `0x100013df0` after sweep seven.
After sweep nine it selected New York at (171, 98) through the marker
callback `0x100064cb0`, then invoked the gateway and boot callbacks
`0x100014950` and `0x100015490`. It called the retail save and load
routines `0x1000024d0` and `0x100002020` against private profiles.
Ghidra macOS revision `1792887617858:2b0e7620:81`.

For each seed, both executables saved and reopened the same account
number, 3,000-credit balance and loan, one welcome message, one test
assignment, gateway location, campaign phase and ordered event deadlines.

| Seed | Registration draw at `0x1000d891c` | Account number | First-save draw | Pending events |
| ---: | ---: | ---: | ---: | ---: |
| 7 | 97,274 | 1,427,389 | 99,610 | 10 |
| 123456 | 96,896 | 497,270 | 99,083 | 11 |

Retail reopening consumed eight additional draws per seed at
`0x1000d87b2`. The saved-object factory's bank case at `0x10000af10`
constructs the bank and initializes `PreviousAccountNumber` at offset
`+0x268`. The bank loader at `0x1000d90d0` overwrites it with the
value written by `0x1000d9120`. The seed-123456 probe measured
497,270 before save and after reopen. These comparisons used
debugger-triggered UI callbacks and the modified macOS scheduler.

###### Comparing saved pending event payloads

In Linux x86, `EventScheduler::Save` (`0x08169d40`) calls `SaveLList`
(`0x08056e70`). It writes the count and each event's class tag and data
in list order. `UplinkEvent::Save` (`0x0816eeb0`) writes the deadline
through `Date::Save` (`0x08121740`). `NotificationEvent::Save`
(`0x0816b1c0`, tag `0x46`) adds the notification number.
`RunPlotSceneEvent::Save` (`0x0816d9a0`, tag `0x4d`) adds the act and
scene. `AttemptMissionEvent::Save` (`0x08167e20`, tag `0x4c`) adds
the actor name. Ghidra Linux x86 revision `1792877132011:0c9fe5fc:3`.

Reading the two raw macOS first saves with that layout matched all 21
pending entries against the paired standalone replay saves by list
position, deadline and payload. Each save held the nine recurring
notifications and Act 1 scene 2. Seed 123456 also held a named NPC
attempt. The saved date was past the reset and NPC dispatch deadlines
in both seeds and past the attempt deadline in seed 123456.

The named Agent in seed 123456 resolves to the same actor in both
saves. Its only queued mission was type 4. The native record under
`Agent::Save` (`0x080ff870`), `Person::Save` (`0x08163d60`) and
`Mission::Save` (`0x081044b0`) matched the standalone objective, contact,
payment and advance status, optional reply flags, code-grant count,
ordered links and absent deadline.

###### Running the reopened due batches

A separate macOS 1.6.9 probe copied both first saves to a temporary
profile and reopened them through `0x100002020`. It verified the
executable's recorded `__TEXT,__text` hash and checked the window's SDL
flags. At each saved world date it invoked the stock scheduler at
`0x1001427f0` twice. The standalone probe reopened the paired records,
completed gateway boot and published one world update at the first
eligible game second, three seconds after the saved date.

The first macOS call consumed the overdue reset and NPC dispatch in
both seeds. In seed 123456 it also consumed the saved type-4 NPC
assignment. The standalone attempt diagnostic recorded that assignment
as consumed with outcome `ignored`. Each macOS call advanced both
recurring deadlines by eight hours. After two macOS calls and one
standalone update, all four recurring deadlines had advanced by 16
hours and the 16 original future entries remained in the same order.
This matches the [one-pass macOS and two-pass GOG scheduler split](#testing-the-second-pass-on-matched-opening-prefixes).

New uptake decisions differed across the resumed RNG streams. For
seed 7, the first retail dispatch declined an assignment in one run
and selected a trace mission in another. The latter left another
attempt pending after the second call. Standalone declined both
dispatches. In seed 123456, the second retail call ran a newly
assigned type-1 attempt. Standalone
ran a newly assigned type-6 attempt in its second pass, caught a
culprit and added an arrest warning and arrest. Retail reseeded at
reopen, while standalone retained the saved RNG. The comparison covers
scheduler calls and the published queue. The native calls used a fixed
saved date and bypassed the enclosing computer and person updates.

###### Checking the first world update after reopen

In the pinned Linux x86 build, `World::Save` (`0x08170470`) and
`World::Load` (`0x08170530`) serialize the game date at `World+0x28`.
The next-update cursor at `World+4` is outside that layout. The
`World` constructor (`0x08171c30`) default-constructs that `Date` via
`0x08121da0`, which initializes it to 1 January 1000 at 01:01:01.
`World::Update` (`0x081702f0`) admits each sweep only when the game date
is later than the cursor, then sets the cursor to that date plus two
seconds. Ghidra revision `1792877132011:0c9fe5fc:3`.

The seed-7 Linux profile's decoded payload reopens through
`Game::LoadGame` at `0x0805b270`. With the clock held at the saved
11:19:01 on 24 March 2010, `World::Update` admits the first sweep.
It visits 423 locations, 128 companies, 407 computers and 128 people
in that order. The Person tree selects 97 Person, 30 Agent and one
Player callback target.

The first scheduler pass detaches the pending NPC attempt, security
reset, NPC dispatch and mission generation in saved order. Seven
future events remain, with the Act 1 scene ahead of the mission due
check at their tied deadline. The probe intercepts the tree and event
callback bodies at their virtual calls, so the results cover dispatch
and queue removal. The native scheduler takes one pass in this case.
It takes a second pass when the resulting queue size differs from the
starting size minus the detached prefix. The standalone
`SessionSecurity::prepareEvents` uses the same size check and pass cap.

The native cursor advances to 11:19:03. A repeat at the saved date and
a call at exact cursor equality both defer the sweep. At 11:19:04 the
next sweep keeps the seven future events pending and moves the cursor
to 11:19:06.

A second Linux probe runs the first saved event's native body.
`AttemptMissionEvent::Run` at `0x08168240` resolves Ada Surname69
and enters `Agent::AttemptMission` at `0x08100b10`. Her only
assignment is the named-file theft of `Pre-data-54984` at
`355.7.1.218`. `Agent::AttemptMission_StealFile` at `0x081000e0`
runs before the dispatcher removes the queue head. The trace records
zero calls to connection setup or the random scaler. All three
Location, Company and Computer trees reserialize to their verified
bytes. The other three overdue callback bodies are intercepted.

A standalone probe loads the matching seed-7 session and detaches the
same four overdue events. `prepareNpcMissionAttempt` reports an
ignored attempt and removes the same assignment. The complete
resulting state matches a copy of the input after detaching the four
events and removing the assignment. A session record round trip retains
the result.

The next Linux probe also runs notification type 3 through
`NotificationEvent::CheckForSecurityBreaches` at `0x0816cd70`. The
first reset, due on 14 March at 08:00, sweeps all 407 computers through
`Computer::CheckForSecurityBreaches` at `0x0810aec0`. It schedules
16:00 from the stored deadline, and the second scheduler pass runs
that reset in the same computer order. The next reset, due on 15 March
at midnight, stays overdue at the head of the queue. The probe runs
the saved NPC attempt and intercepts NPC dispatch and mission generation.
The trace records zero random-scaler requests. The Location, Company
and Computer trees reserialize to their verified bytes.

The standalone comparison restores two copies of the seed-7 save and
completes boot through `GameSession::complete`. Both copies postpone
NPC dispatch and mission generation. One also postpones the reset.
`GameSession::prepareWorldUpdate` in the other copy consumes exactly
two resets and retains the same overdue successor. After aligning
the queues, the two resulting world states match, including RNG.
The standalone result survives a session record round trip.

The next Linux probe runs the first NPC attempt and security reset,
then executes `NotificationEvent::GiveMissionToNPC` at `0x0816bcf0`.
The emulator supplies raw draws from the standalone save's cursor
`2245686709` and uses the verified Linux scaled conversion. The
standalone replay detaches the same due batch, resolves the first
NPC attempt and queues the first reset's successor before calling
`prepareNpcMissionDispatch`.

Both paths select Robin Surname43 and the 39th saved offer, an
ALL-files deletion at `837.147.541.825`. The offer moves from the
board to the Agent's empty assignment queue. The remaining 40 offers
keep their order. The Agent gains the target link at the front of the
known links. Both paths preserve account balances and histories,
and the native Location and Computer trees reproduce their verified
bytes. The dispatch consumes 14 draws and ends at cursor `392685357`.

The attempt is due at 09:00 on 14 March. The next NPC dispatch is
due at 16:00 on 14 March, after the tied reset in queue order. The
standalone result survives a session record round trip. The native
probe stops at the return from NPC dispatch, before mission generation
and the second pass.

The next probe continues through the type-2 notification in the same
first pass. It runs the three preceding native callbacks, enters
`MissionGenerator::GenerateMission()` at `0x0813ef70` and stops at
the callback return at `0x08169c71`. The headless setup calls the
native rank-table initializer at `0x0813f020` and restores the
archived placement mask and password slots. The standalone comparison
loads the verified post-dispatch state and runs `MissionGeneration::generate`
and its deadline calculation at the saved world date.

Both runs insert a fourth board row for ALL-files theft at
`91.733.470.820`, bringing the board from 40 to 41 offers and
preserving the other offers' relative order. The payment is 8,300
credits with a 9,130 maximum. Both runs create the Prefix47 Research
File Server at `821.499.221.871` and map position (275, 17).
The callback consumes the same 228 raw draws from cursor `392685357`
and ends at `4266280180` on the controlled stream. Its next deadline
is 12:00 on 24 March 2010, twelve hours after the fired deadline.
The standalone result survives a session record round trip.

The full scheduler probe starts from the same decoded save and lets
the native update return after both passes. It retains the controlled
clock and random stream and intercepts the Location, Company, Computer
and Person callback bodies. The standalone comparison loads the checked
generation result, detaches the same second batch and applies its three
callbacks.

The attempt due at 09:00 on 14 March consumes Robin Surname43's
assignment. Native `Agent::AttemptMission_DeleteFile` at `0x081009e0`
connects to `837.147.541.825` and calls `DataBank::Format` at
`0x08112ca0`. Both runs clear all 19 file entries, set the
pending deletion flag, and leave 41 offers. The callback consumes
five draws and ends at `389816034`.

The reset due at 16:00 checks 408 native computers, including the
new File Server. Both runs clear the deletion flag and publish one
type-3 report at the held world date, using the target address and a
single space as its second field. Native `News::SetData` at
`0x08106620` derives the space from a null argument. The reset
consumes ten draws and leaves cursor `2418854714`.

The tied redispatch runs after the reset. Both runs give Robin
Surname139 the existing theft of `Pre-data-74883` at
`355.7.1.218` and leave 40 board offers. Redispatch consumes
14 draws and leaves cursor `3648402780`. The two-pass limit leaves
the new attempt overdue at 17:00 on 14 March, followed by the next
reset and dispatch at midnight on 15 March in that order. The final
standalone candidate survives a session record round trip.

A windowed macOS 1.6.9 probe reopened copies of both first saves.
It read the cursor at `World+8` and called stock `World::Update` at
`0x10014be20` with the clock and all tree updates enabled. Both loads
left the cursor at the constructor date. The call advanced the game
date by one second, admitted the sweep and moved the cursor two
seconds ahead. An immediate repeat left the date, cursor and ordered
queue intact. The draw trace starts with computer activity, followed
by the due callbacks.

| Seed | File checks | Log checks | Log-source draws | Scheduler draws |
| ---: | ---: | ---: | ---: | ---: |
| 7 | 120 | 395 | 1 | 1 |
| 123456 | 125 | 396 | 1 | 40 |

Both saves had one Player message and empty non-Player inboxes before
and after the tick. The capture therefore covers an idle recipient
sweep. The enclosing UI frame was bypassed.

The stock macOS app frame at `0x100002970` uses the positive-speed test
`0x100010f80` before dispatching the game update. World::Update
`0x10014be20` calls the clock at `0x1000f4df0`, which can return without
advancing the date. World::Update still compares that date against its
cursor. The first unpaused frame can therefore admit a sweep at the saved
date. The earlier runtime probe advanced one game second. This same-date
case follows from the frame and update control flow at revision
`1792887617858:aebc3458:3`.

The standalone [save contract](../content/sessions.md#saves-and-compatibility)
keeps the recorded cursor in storage and starts a fresh live cursor when
Login publishes a restored profile. The `login-restore-contract` fixture
checks a paused profile and the first unpaused frame at the saved date.
`session-security-contract` checks the recorded cursor and equality boundary
for direct checkpoint resumes. Quickload and direct checkpoint resumes use
the recorded cursor. Standalone retains its saved RNG.

###### Running the complete Linux seed-7 resumed tick

The pinned Linux x86 replay cold-loaded the same decoded seed-7 profile
used above. It enabled all four object callbacks in `World::Update`
(`0x081702f0`) and ran both scheduler passes. The standalone probe ran
`GameSession::prepareWorldUpdate` on the paired checkpoint. Both
started at 11:19:01 on 24 March 2010 with portable RNG cursor 2,245,686,709.
The native harness supplied the shared raw stream and synthetic short
password words. The standalone probe used the shipped pack and mounted
resources.

A separate standalone computer-activity call and the complete native
object sweep both used 534 draws before scheduler dispatch. Both reached
cursor 4,190,830,952. Native visited 423 locations, 128 companies,
407 computers and 128 people. Ambient activity moved the second-pass
attempt due on 14 March from 09:00 in the scheduler-only replay to
11:00 in the complete replay.

The first dispatch selected the same rank-8 investigator in both
builds. All 41 board rows matched by type, minimum rating, difficulty,
creation date and priority. The 21 eligible rows matched in order, as did
the 12 raw draws used for selection. The x87 calculation with mean 5 and
variation 10 produced about 7.70686555.

At `0x0816bee0`, the native dispatcher saves the x87 control word.
It loads rounding control `0x0c00` before `FISTP` at `0x0816befc`
and restores the original word afterward. Ghidra's p-code for that
`FISTP` applies `ROUND` followed by `TRUNC` without consulting the
control word. This gave the earlier replay index 8 and board row 34.
A local x87 hardware probe confirmed that the game's control word
produces index 7, while round-to-nearest produces 8.
[Intel x87 rounding modes](https://cdrdv2-public.intel.com/812382/253665-sdm-vol-1.pdf#page=104)

The corrected harness applied hardware truncation at that conversion
in both dispatches. The first handoff then selected board row 32, a
type-4 record objective, in both builds. Both ran the second-pass
attempt at 11:00 and ended with 596 draws, cursor 2,228,201,641,
40 board offers and 10 news rows. All 11 pending event kinds and deadlines
matched in order, including the next NPC attempt at 17:00 on 14 March.
The native probe serialized the resulting World. The standalone result
survived a session record round trip.

A fresh native emulator reopened the complete World stream through
`World::Load` (`0x08170530`). A standalone readback decoded the saved
session after running the same tick again. All 40 offers matched in
order by type, creation date, base and maximum payment, minimum rating,
difficulty, priority, target and primary objective data. The three record
changes store the person in a typed objective in standalone. Five financial
queries split
the native bank and account string and store the query mode separately.
Four investigations store the suspect and destination in named fields.
Reconstructing those twelve raw target and data pairs matched the native
records.

All ten news rows matched by type, date, both metadata fields and
presence of a details body. The next attempt kept the same recipient and
deadline. That Agent's single assignment matched by type, difficulty,
payment, priority, target and data. All four remembered links matched in
list order.

###### Continuing the reopened Linux seed-7 queue

Both probes reopened the result of the complete resumed tick. The native
probe restored the preceding live cursor because the native World stream
does not store it. At 11:19:03 on 24 March, exact cursor equality left
the object sweep, queue and RNG untouched. At 11:19:04 both admitted the
next sweep and moved the cursor to 11:19:06.

The computer-activity stage again consumed 534 draws in both builds.
The first scheduler pass took the retained named-file assignment due at
17:00 on 14 March, then the tied midnight security reset and NPC dispatch.
The second pass took the resulting 02:00 attempt and the tied 08:00 reset
and dispatch. Native removed the retained Agent's assignment, and the
standalone trace reported consumption without a connection or file change.
The calibrated x87 harness applied truncation in both dispatches.

Both finished at draw 562 of this tick, with RNG cursor 684,683,961,
38 board offers and ten news rows. All eleven pending kinds and deadlines
matched in order. The two-pass cap left three overdue entries queued:
the 10:00 NPC attempt followed by the 16:00 reset and dispatch on 15 March.
The native probe wrote the World stream, and the standalone result survived
another session record round trip. The comparison used a held clock and
shared RNG stream.

###### Running the Linux inquiry and mission-due tie

Both probes reopened the second resumed checkpoint and held the World
clock at 00:00:01 on 25 March 2010. The saved Act 1 scene 2 and daily
mission-due notification had the same midnight deadline. Native ran
`Run_Act1Scene2` (`0x0814cd40`) first, followed by notification type 4.
The standalone event trace matched all ten dispatches by kind, deadline
and RNG cursor at entry, in both passes.

The scene used draw 813. Raw value 1,467,423,788 with bound 12 produced
eight hours. Both worlds selected the same lead and runner-up, protected
the same home at difficulty 50, and added one news row. Both queued
scene 3 at 08:00:01 on 29 March, in the same position among eleven pending
events. The mission-due check kept its midnight successor on 26 March.
The native World stream was written, and the standalone state survived
a session record round trip. The native setup used the controlled raw
stream, the calibrated x87 harness and synthetic password words.

The final ordinary generation callback starts at draw 827 in both
runs. It creates an [ALL-files deletion offer](file-deleter.md#all-generation-and-destruction-news).
The uncorrected emulator rounded the file-count draw of about 11.593 to
12 at `0x0813bc7f`. The instruction runs with the x87 control word set
to truncate toward zero. The extra file used twelve size draws and two
placement draws. The replay applies the specified conversion at the six
integer stores in this callback.

With that correction, the callback consumes the same 210 raw draws and
produces an eleven-file offer at difficulty 6, with payment of 8,900
and a maximum of 9,790. Both runs finish at draw 1,037 with RNG cursor
4,164,572,025, 38 offers, eleven news rows and the same eleven pending
events.

###### Reopening through Act 1 scene 3

Both probes reopened the 25 March result at RNG cursor 4,164,572,025.
They ran both passes of the world scheduler at 08:00:02 on 29 March.
In the first pass, the mission-due and housekeeping callbacks ran
before `Run_Act1Scene3` at `0x0814a050`. Scene 3 consumed draw 736.
The bound-12 result was four hours, so both queued scene 4 for
12:00:02 on 1 April and added one news row.

The first mission generation entered at draw 550. With the mounted
594 by 315 DEFCON mask supplied to the emulated red-channel sampler at
`0x081751f0`, both rejected (324, 257) and (337, 294), then placed the
[delivery server](file-servers.md#native-behavior) at (558, 44). The
earlier fixed sampler had accepted the first point and skipped four
draws. The corrected capture also applied x87 truncation at the
[ALL-files theft integer stores](all-file-theft.md#selected-generation-candidates).
It matched the two offers by type, difficulty and payment. The first
was an ALL-files theft at difficulty 5 for 6,700 credits. The second
was a social-record change at difficulty 4 for 5,200 credits.

All twelve dispatches matched by kind, deadline and entry RNG cursor,
including 218 matching raw draws across the two generation callbacks.
Both finished after 783 draws with RNG cursor 3,050,207,750, 36 offers,
twelve news rows and the same eleven pending events. The native run
used the pinned Linux x86 program, a held clock, the shared draw stream,
synthetic password words and the mounted mask. Standalone used its
normal session update and saved the resulting queue.

###### Running the April notifications before Act 1 scene 4

The native replay continued the matched scene 3 sweep. Standalone opened
its saved result. Both started the next sweep at RNG cursor 3,050,207,750
and held the clock at 12:00:03 on 1 April 2010. All fourteen dispatches
matched by kind, deadline and entry RNG cursor. Type 1 company growth
used 3,072 draws. The tied type 7 membership and type 5 recent-hack
callbacks ran in that order and consumed no draws. The replay used the
native account lookup for the membership debit. This comparison covered
its dispatch and successor deadline.

`Run_Act1Scene4` at `0x0814c7c0` entered at draw 3,702. The three ARC
mainframe log writes matched in source order, including the dial-up
location in the second entry. All three used type 1, a single-space
owner and zero suspicion. The native World save contains all three
entries in that order with the exact dispatch date. Standalone preserved
the visible and original pairs through a session record round trip. The
scene added one news row and scheduled scene 5 for 15:00:03 on 8 April.

Both completed the two scheduler passes after 3,934 draws with
RNG cursor 234,265,868, 36 offers, thirteen news rows and the same
eleven pending deadlines. The pinned Linux x86 run used the mounted
mask, shared draw stream and synthetic password words from the previous
replay.

###### Preserving live offer order through Act 1 scene 5

The 8 April replay first diverged at the opening NPC attempt. Both
checkpoints had the same Agent and deadline. Native held an ALL-files
theft that consumed five draws. Standalone held a type-3 financial
assignment that the NPC dispatcher consumed without drawing. The April
readback showed that the native fixture had backdated newly generated
offers. It had loaded the World stream with the game speed still zero.
`Game::IsRunning` at `0x0805a590` tests whether `Game+0x10` is positive.
The mission constructors retain the backdated result when that test is
false, changing the order used by NPC uptake.

The corrected fixture called `Game::SetGameSpeed(1)` at `0x0805a570` and
held the clock at each of the same four sweep dates from 25 March to
8 April. It retained the prior RNG endpoints through scene 4. Both
worlds then gave the same Agent the type-3 assignment with the same
target and 6,000-credit payment. The first attempt at the 8 April
sweep consumed no draws in either world.

`Run_Act1Scene5` at `0x0814bfd0` ran after draw 633. It used the same
three relays and produced six route logs and the separate ARC copy
log. The native save retained all seven dated records with the same
suspicion values as the standalone originals. Both grew the lead's
home bank from zero to five units and accepted the size-three type-1
file with encryption five, compression zero and binary32 version 0.7.
The native scene installed both mail
rows and their View and Cancel controls. Standalone retained both
pending rows across a session record round trip. Both set the lead's
status to 2 and queued scene 7 for 17:00:04 on 13 April.

All thirteen callback entries matched by kind, deadline and RNG cursor.
The sweep finished after 712 draws at cursor 277,376,632 with 30 offers,
eleven news rows and eleven matching pending deadlines. This was a
controlled Linux x86 replay with the mounted mask, shared draw stream
and synthetic password words.

###### Carrying the inquiry warning through home closure

Both builds reopened the matched scene 5 saves. The replay held the
world clock one second after each of the saved scene 7, scene 8 and
Act 2 scene 1 deadlines. The pinned Linux x86 run used normal game speed,
the shared draw stream and the mounted placement mask.

`Run_Act1Scene7` at `0x0814bb70` delivered one warning with an ARC
mainframe link and code. The native Player inbox contained the warning.
The attached code and the Player's remembered code matched. Both
copies and the warning survived the native World save. The save kept
all three controls for the first mail row and omitted the second row's
three controls. Standalone kept the first row pending and the second
sent through a session record round trip. The headless native fixture
bypassed the Links-screen refresh after storing the grant and ran the
native stored-widget removal with no displayed remote dialog. Both
queued scene 8 for 23:00:05 on 13 April 2010.

`Run_Act1Scene8` at `0x08149e50` published one bulletin and queued
Act 2 scene 1 for 10:00:06 on 17 April. `Run_Act2Scene1` at
`0x0814b4e0` replaced the lead's home and queued scene 2 for
12:00:07 on 24 April. The native save held the replacement page and
Revelation version 1.0. It retained the Player's warning and grants
and removed the home deposit and both sets of mail controls. The
standalone save kept the empty home file bank, cleared home mail and
Revelation version 1.0.

Across the three sweeps, all 35 callback entries matched by kind,
deadline and RNG cursor. Each sweep finished with the same eleven
pending deadlines. The final cursor was 4,235,697,899, with 29 offers
and twelve news rows in both worlds.

###### Routing campaign replies from the saved home closure

The seed-7 standalone save after home closure held 47 company
mailbox rows and 46 distinct addresses. Two generated bank companies
shared one address. Linux x86 `Message::Send` at `0x08163620` resolves
the recipient through the person tree in `World::GetPerson` at
`0x08170870`. The paired native save resolved the repeated mailbox
and accepted the ARC reply. Standalone now supplies each raw mailbox
once to mail routing and retains both company records.

The paired worlds processed the ARC recruitment, Arunmor invitation
and purchase through their ordinary scheduler sweeps. ARC credited
10,000 and delivered Revelation 1.0 into gateway storage. Both runs
copied that executable into the Arunmor reply. The purchase credited
15,000, set Faith to 1.0 and saved Act 2 scene 4. The original Act 2
launch stayed queued for 24 April. Act 3 scene 1 was due at 19:02:14
on 17 April 2010.

All 31 callbacks matched by kind, date, scheduler pass and RNG cursor.
The 35 pending entries also agreed. Both saves retained a balance of
27,700. The paired runs ended at RNG cursor 3,797,129,416.

###### Carrying the Arunmor purchase through Act 3

The paired purchase saves resumed at Act 2 scene 4. The pinned Linux
x86 `World::Load` at `0x08170530` restored the native world. The replay
advanced to one second after each saved campaign deadline and ran
`World::Update` at `0x081702f0` with both ordinary scheduler passes. The
standalone replay reopened the paired profile, used the session world
update and read each next deadline from the resulting queue.

The five sweeps matched 58 callbacks by kind, scheduler pass, date and
RNG draw position and 59 pending entries in queue order. Balances,
board counts and news counts also matched. Scene 1 retired
Maiden Flight in standalone. Native scene 2 added menu option 5 at
access level 10 and installed report type `0x19` at slot 3 with a return
to slot 1. Standalone published its corresponding version report.

The delayed Act 2 launch ran on 24 April, after Act 3 scene 4.
`PlotGenerator::Run_Scene` at `0x081503d0` records the dispatched phase
before `Run_Act2Scene2` at `0x0814ded0` checks faction. Both worlds then
recorded phase 2/2. The Arunmor faction skipped the infection and
kept Revelation and Faith at 1.0. The Act 4 scene 1 deadline remained
17:02:18 on 25 April 2010. The last sweep ended at RNG cursor
2,077,132,219. Separate reopens retained the phase, 27,700-credit balance,
version report and Act 4 deadline in both saves. Native retained zero
infection attempts.

###### Issuing Tracer from the earned Arunmor save

The paired Act 4 entry saves reached Tracer at 17:02:19 on 25 April 2010,
one second after the saved scene 1 deadline. The pinned Linux x86
`World::Update` at `0x081702f0` ran both ordinary scheduler passes.
`Run_Act4Scene1` at `0x0814aee0` used the direct grant through
`Agent::GiveMission` at `0x08101cf0`. Both worlds assigned Tracer with
difficulty 10, payment 10,000 and a ceiling of 11,000. The first link led
to ARC Internal Services and the second to Arunmor's File Server, which
held RevelationTracer 1.0 in a 3 Gq file.

All eleven callbacks matched by kind, scheduler pass, date and RNG draw
position. The eleven pending entries also matched in queue order.
Darwin was the sole campaign deadline, due at 19:02:19 on 29 April 2010.
Both balances stayed at 27,700. The sweep ended at RNG cursor 940,677,271.

Both saves reopened with the assignment, program and Darwin deadline.
Native `Agent::HasAccount` at `0x08101b70` validated the saved File Server
grant at security level 3. Standalone authenticated with its saved grant.

###### Settling Tracer from the earned Arunmor save

The paired issuance saves processed three claims through outgoing mail and
the ordinary world update. The initial claim sent a retry. The native
`RunRevelationTracer` at `0x08146340` and standalone program rule then
recorded the ARC Internal Services address from the issued assignment.
`PlayerContactsARUNMOR` at `0x08151950` reached the Tracer checker at
`0x08150110` for the first two claims and skipped it after settlement.
The qualified claim paid 10,000, retired the assignment, raised Faith
from 1.0 to 2.0 and scheduled scene 4 for 22:02:25 on 25 April 2010.

The four sweeps matched all 32 callbacks by kind, date, scheduler pass
and RNG draw position. Across those sweeps, 45 queued entries matched by
kind, date and order.
The duplicate retained the payment and deadlines. `Run_Act4Scene4` at `0x08145dd0`
published the Tracer bulletin one second after its deadline. The paired
runs ended at 37,700 credits and RNG cursor 3,653,261,048, with Darwin
still due at 19:02:19 on 29 April 2010. Both saves reopened with the ARC
address, retired assignment, payment and Darwin deadline.

A separate standalone run used the saved File Server grant, File Copier
and ARC Console. The fixture supplied ARC administrator credentials and
bypass equipment. That run earned the same Tracer payment and queued a
caught-player gateway seizure before the bulletin. Its paid checkpoint
retains the seizure.

###### Native Console route through investigation and seizure

A windowed macOS 1.6.9 replay opened a private copy of the seed-7
first save. ARC Internal Services at `204.565.233.393` was running
with action 9. The probe used the native route and connection
functions to connect through ARC Public Access. It started the trace
at `0x1000f24f0`, placed a Tracer executable in the existing file
bank, opened Console page 8 and entered the RUN continuation at
`0x10004f130`. The continuation recorded the target address and
removed the file from slot 7. These reads used macOS Ghidra revision
`1792887617858:aebc3458:3`.

Native connect wrote the relay's type-5 row from localhost and the
target's type-2 connection in both log copies. The unfinished trace
made native Disconnect at `0x1000f3430` mark the target connection's
paired suspicion 1. Its disconnect row had suspicion 0. The first
stock scheduler sweep at 05:27:26 on 25 March advanced both copies
to 2. At 05:27:29 the next sweep called the breach handler, advanced
both copies to 3 and inserted a priority investigation for PLAYER
at the board head. The tied type-6 dispatch gave slot zero to rank-9
Agent Aston Wood and scheduled his attempt for 17:00 on 7 March,
one hour after the stored dispatch deadline.

The first admitted sweep after that assignment ran at 05:27:32 on
25 March. The named attempt consumed the investigation, cleared
both suspicion flags and traced the relay to PLAYER. This reached
the caught handler at `0x1000f5780` with the same draw cursor as
the attempt's entry. It inserted a warning at 08:25:32 and seizure
at 08:27:32, respectively 178 and 180 minutes after attribution.
Both referenced gateway ID 0. Reopening the native save in the same
process and in a fresh process retained the Tracer address, cleared
log pair, ordered events and wrapped seizure payload.

The replay staged the executable and invoked the trace starter and
RUN continuation directly. It used the game's connection, disconnect,
security, dispatch and attempt handlers for the subsequent effects.
The [earned Linux replay](#running-the-earned-tracer-console-route-in-linux-x86)
compares those effects from a shared Act 4 checkpoint and draw stream.
`console-page-contract` covers standalone Tracer launch and concealment.
`gateway-seizure-contract` covers the standalone warning, ID guard
and terminal outcome.

###### Running the earned Tracer Console route in Linux x86

A Ghidra replay opened the pinned Linux x86 Act 4 issuance World archive
(SHA-256 `51b08f917e4343a7578757a154744d045c323f61aea64cf30eebad797ac2be31`).
The matching standalone profile started with the same phase, 27,700
credits and RNG cursor 940,677,271. The early claim in both runs kept
the assignment, 24 board offers and 18 news rows at 17:02:22 on
25 April, with cursor 3,314,810,581.

The Linux replay verified the saved Arunmor File Server grant and
copied its issued type-2, 3 GQ RevelationTracer 1.0 to the target's
file bank. The route used the game's Connection handlers
`0x08120a40`, `0x08120950` and `0x08120520` to dial
`312.106.263.601` through `220.643.874.259`, then started the trace
with `0x0811fe60`. The Console RUN continuation at `0x08090990`
recorded ARC's address and removed the uploaded file. The program copy
and Console object were staged in the emulator. The Console command,
relay bounce record, target connection and disconnect used the game's
own routines. The Linux functions were checked at revision
`1792877132011:0c9fe5fc:4`.

The standalone replay staged the same file and used its checked
connection, captured administrator account, Firewall Bypass and
Console command on the same route. The disconnect on both builds
left the target's type-2 connection from the relay with suspicion
1 in both copies, at the same clock and RNG cursor.

At 17:02:25, the successful reply paid 10,000, removed Tracer from the
Player's assignments and raised Faith to 2.0. The Linux sweep advanced
the paired log flags to 3 and assigned the investigation due at 09:00 on
27 March. The next sweep at 17:02:28 reached `CaughtHacking` at
`0x08122ff0` for PLAYER on ARC Internal Services. Both builds cleared
the paired flags and queued the warning at 20:00:28 and seizure at
20:02:28, respectively 178 and 180 minutes after the catch. The Tracer
bulletin and Darwin stayed queued.

All three sweep snapshots matched in clock, campaign phase, balance,
RNG cursor, board count and news count. The 11, 12 and 14 pending
event kinds and deadlines matched in order. The final balance was 37,700
and the RNG cursor was 1,441,765,270. The Linux harness ran both
scheduler passes with the shared portable draw stream and corrected
emulated x87 truncation at the recorded stores.

Fresh processes reopened both results and retained the Tracer address,
payment, Faith increase and ordered seizure events for PLAYER and the
current gateway. Native reload reconstructed the warning's wrapped
seizure with the recorded actor, deadline and gateway ID.
`console-page-contract` and `gateway-seizure-contract` passed on macOS.

###### Calibrating the Darwin to Leader replay

From the paired Tracer settlement saves, Darwin's alternate outcome
matched all eleven callbacks and eleven pending entries. Revelation
rose from 1.0 to 3.0 and scene 10 stayed due at 00:02:20 on 30 April.
The scene 10 sweep exposed a difference in the recorded NPC handoff.
Both queues named Robin Surname84. The native replay assigned a type-4
record change, while standalone assigned an all-files theft. The
standalone attempt consumed five draws and published one extra news row.

The ordered offer comparison traced the difference upstream to the
reference board. Its 21 April criminal-record offer had difficulty 6
and payment 8,900. Standalone retained difficulty 5 and payment 7,400
for the same target and date. After the captured twelve draws,
`Generate_ChangeData_CriminalRecord` at `0x08136de0` set x87 rounding
to truncation before `FISTP` at `0x08136e27`. An isolated replay of
those instructions reproduced the emulator's 6 and the x87 value's
truncated result of 5. The calibration also covers the payment
conversion at `0x08136f6c`, which uses the same control-word mode.
The corrected replay from the Act 2 purchase regenerated the offer
at difficulty 5 for 7,400 credits with a ceiling of 8,140. All 58
callbacks and 59 pending entries matched across the five sweeps through
the delayed Act 2 launch. The corrected 21 April offer survived a native
reopen at Act 4 entry. The corrected native and continuous standalone
replays matched all ten sweeps from direct Tracer issuance through the
Leader bulletin. The comparison covered 99 callbacks and 112 queued
entries, with matching RNG, balances, board sizes and news counts at
each sweep. The Darwin bulletin included the formerly divergent NPC
attempt.

Both worlds issued Leader with the same links and a usable File Server
grant. The 300-credit membership fee left 37,400 before the claim. Both
paid 30,000, retired Leader and dispatched the bulletin at 02:02:25 on
4 May 2010. Independent reopen checks preserved 67,400 credits, Faith
and Revelation 3.0, the usable Leader credential and Jury due at
23:02:21 on 7 May 2010. The earlier uncalibrated run put Jury two hours
earlier and exercised the same grant and settlement checks.

###### Reaching the Arunmor launch warning after Leader

The corrected Linux x86 and standalone Leader saves advanced through
Jury's alternate outcome and the direct Infiltration assignment. Both
issued nine encrypted research fragments on the ARC LAN and granted
access to Arunmor's File Server. The probe staged three readable copies
in the delivery bank. The ordinary queued reply paid 30,000, retired
the assignment and raised Faith to 3.0. The scene 6 bulletin ran before
ShinyHammer's alternate outcome and its report. Faith returned to 2.0.

The eight sweeps through the launch warning matched 90 callbacks and
90 queued entries, with matching RNG, balances, board sizes and news
counts at each sweep. Both reached 97,400 credits and queued launch for
00:02:25 on 27 May 2010. The standalone save reopened with the bulletin,
all four paid objectives, the three readable fragments, Faith 2.0 and
Revelation 3.0.

###### Continuing standalone CounterAttack from the launch warning

The standalone warning save reached the CounterAttack raid after four
recurring outbreak sweeps. The Console run used the saved File Server
grant, downloaded the issued Faith and cleared all fourteen infected
sites. The last cleanup retired CounterAttack, credited 50,000 and
stored the victory code. The reopened paid save held 147,400 credits,
zero infections and the pending containment report.

The Console route queued caught-player gateway seizures. Continuing
from the paid save reached containment, then reproduced a disavowal
obituary on the sweep for the first investigation report. That branch
retains the paid checkpoint before the seizure.

A second replay used the selected Faith program handler directly with
the issued program and the same raid targets. It earned the same
CounterAttack award. The ordinary scheduler published containment and
all three investigation reports. Reopening after scene 6/3 retained
the victory code, all five paid objectives, all four reports and 147,100
credits after the next membership fee.

The Console rerun used InterNIC as its first relay. The fixture supplied
the saved PasswordScreen value and installed Log Deleter 4.0. The live
log task cleared fourteen relay entries before the next world update.
The run cleared all fourteen infections, paid CounterAttack and reached
all four reports. Its reopened scene 6/3 save retained 147,100 credits,
all five paid objectives and the victory code. No obituary or Act 5 or 6
callback remained.

Linux x86 reopened the paired warning save and matched the standalone
launch, four outbreaks and raid through 60 callbacks and 69 queued
entries. The probes invoked the Faith handler directly. They cleared the
same sixteen tracked hosts in order, paid 50,000 credits at the last
cleanup, retired CounterAttack, recorded the Arunmor victory and queued
containment three hours later. Both started the next sweep at the same
RNG cursor.

On that sweep the native NPC attempt used five draws before the
security-reset notification. The corresponding standalone attempt
used none, both with and without intermediate reopens. The later
RNG cursors and Act 6 report dates differed. Both saves reopened at
scene 6/3 with 147,100 credits, five completed objectives, no tracked
infection and no pending campaign scene.

The first differing NPC heads appear during the first outbreak. The two
heads use types 3 and 4, which the attempt dispatcher consumes without
an action. The mismatch becomes observable after the award when the
native head is an ALL theft and the standalone head is a record change.
The warning boards differ by one retained offer that can affect NPC
selection. The native board keeps a loan offer. Standalone keeps a
Social Security record-change offer.

The controlled replay restored that loan to the native board position
with its observed difficulty and payment. All eleven sweeps then matched
116 callbacks and 122 queued entries, including the ALL theft, each
report deadline and the final RNG. The issue sweep's draw callers locate
the record-change offer in `Generate_ChangeData_SocialSecurity`.
Native disassembly shows x87 truncation there at `0x08138127` and in
financial generation at `0x0813a93d`. The headless replay corrected
the emulator's rounding at those conversions. The Social Security
offer became difficulty 4 with payment 5,400. The loan became difficulty
5 with payment 6,000. Both values matched standalone.

The corrected pre-claim save reopened with all 23 offers matching in
order, type, difficulty, minimum rating, priority, payment and date.
All eight warning sweeps matched again. The reopened warning board
matched all 16 ordered offers in those fields and in the native target
and data fields.

The native replay from the regenerated warning save matched the
standalone Faith-handler route through all eleven ending sweeps,
covering 116 callbacks and 122 queued entries. The last Faith cleanup
paid 50,000, and the next NPC attempt used zero draws in both worlds.
The four reports ran at matching deadlines. Both saves reopened at
scene 6/3 with all five objectives, 147,100 credits, zero tracked
infections and the same ten ordinary pending deadlines.

###### Carrying the unaligned launch through Act 3

The paired saves after home closure continued through the unaligned Act 2
launch and all four Act 3 scenes. The headless fixture used
the compiled Linux x86 world scheduler, the same RNG stream as
standalone, the mounted placement mask and a fixture wordlist. Each
sweep ran one second past the next campaign deadline.

`Run_Act2Scene2` at `0x0814ded0` sent Revelation 1.0 to the same
Arunmor server in both runs. The native infection routine called
`SetIsRunning(false)` before formatting the file bank. Standalone
recorded a stopped server and an empty bank immediately after the
launch. Both published the launch bulletin and queued Act 3 scene 1.

The four Act 3 scenes published five campaign bulletins, including two
in scene 2. That scene installed the version report with access level 10.
The native trace records menu entry 5, report type `0x19` in slot 3
and return to menu slot 1. The native World save retained the new menu
and report strings, and the standalone session record retained one
report entry after every subsequent round trip.

The first replay exposed a Ghidra x87 conversion error in the last
sweep's single-file theft callback. With the captured draws, Ghidra
stored difficulty 3 at `0x0813d02d` in `Generate_StealSingleFile`.
The control word requested truncation toward zero, which gives
difficulty 2. The emulator entered the encryption sampler and used
twelve extra draws. The rerun applied the requested truncation at the
theft routine's integer stores.

All 59 dispatches matched by kind, deadline and RNG cursor. Each sweep
ended with the same eleven pending deadlines. After scene 4 both worlds
held Revelation 1.0, Faith 0.2, eleven offers and fourteen news rows.
The final RNG cursor was 1,861,254,036. Act 4 scene 1 was due at
05:00:12 on 3 May 2010.

###### Carrying the board route through Tracer and Leader

The paired Act 3 exit saves continued through six Act 4 sweeps with the
same Linux x86 fixture and shared RNG stream. Both worlds ran Tracer,
Darwin, the Darwin bulletin, Tracer expiry, the intrusion bulletin and
Leader in that order.

Tracer created the Arunmor File Server and posted a 10,000-credit offer
with a ceiling of 11,000. Darwin raised Revelation to 3.0 on the
unaligned route. Tracer expiry removed the board offer and raised
Faith from 0.2 to 1.2. The Darwin and intrusion scenes each published
one campaign bulletin.

Leader reused the File Server and posted a 30,000-credit offer with a
ceiling of 33,000. The native archive and reopened standalone profile
held the same server address and both 3 Gq version 1.0 program copies.
The saved Leader offer kept viewing rank 10 and auto-accept rank 99.
Standalone retained both security-3 accounts and kept the Leader grant
on the offer.

All 70 dispatches matched by kind, deadline and RNG cursor, along with
the 72 pending entries across the six sweeps. The final RNG cursor was
2,386,200,233. The queue held Jury at 09:00:15 on 15 May 2010 and
Leader expiry at 10:00:15 on 18 May 2010.

###### Carrying the board route through the launch warning

The paired Leader saves continued through Jury, Leader expiry,
Infiltration, ShinyHammer and Infiltration expiry. Jury queued its
bulletin at 09:00:16 on 15 May 2010, the time of its own sweep.
Native `World::Update` at `0x081702f0` advanced the world-update
cursor to 09:00:18 and required a later time. Both replays published
the bulletin at 09:00:19.

Infiltration added a delivery account at the existing Arunmor File
Server and deposited nine encrypted 10 Gq fragments on the same ARC
LAN. ShinyHammer lowered Faith on the unaligned route. Infiltration
expiry removed its offer, raised Faith to 2.2 and queued the research
bulletin. Revelation remained 3.0.

The first replay used a synthetic native password pool with 3,750
occupied words and 3,800 slots. A security reset after the research
bulletin sampled a vacant slot, and the retry shifted the number
of password edits. Matching the mounted wordlist's 2,492 occupied
slots out of 2,500 restored the seven-draw reset and the following
NPC dispatch.

Across ten sweeps, all 118 callbacks matched by kind, deadline and
RNG cursor. The 118 pending entries and the five campaign bulletins
also agreed. Both saves retained all nine fragments and the program
versions. The final RNG cursor was 1,081,354,102, with launch due
at 10:00:19 on 4 June 2010.

###### Completing the unaligned route through Act 6

Both runs continued from the paired launch-warning saves. Scene 5/2
called native `PlayerFailsSpecialMission` at `0x08146510` for
objectives 1, 2, 3, 6, 7 and 8 in order. It queued the unaligned
damage report for the same game time, 10:00:20 on 4 June 2010. The
next world sweep ran at 10:00:23. Both worlds published the damage
report and the three Act 6 reports in order.

All 57 callbacks and 52 pending entries matched across the five
sweeps. The final RNG cursor was 2,242,175,183. Both saves ended at
Act 6 scene 3 with Revelation 3.0, Faith 2.2, one recorded launch
attempt and an empty infection list. Ten ordinary deadlines remained
after the last campaign report.

Reopening both terminal saves preserved the final campaign phase.
The ordinary sweep at 20:00:29 on 17 June matched all ten callbacks,
the RNG cursor and all nine remaining deadlines.

###### File and log effects of the first resumed update

A separate windowed macOS 1.6.9 run seeded libc with 7924 after each
load and ran the first stock world update. The draw trace grouped the
ambient requests by computer in the reopened name tree. It matched the
libc stream through all 520 ambient draws for opening seed 7 and all
529 for seed 123456. The file and log gates returned to `0x1000db007`
and `0x1000db088`, and location requests returned to `0x100139ad5`.
Linux x86 `Computer::Update` at `0x08109de0` calls `NumDataFiles`,
`GetRandomLocation` and `LogBank::AddLog` on the corresponding branches.
Ghidra revision `1792877132011:0c9fe5fc:3`.

The reopened standalone records had the same 791 computer addresses
and file-check eligibility. The replay supplied the captured bounded
results to `applyComputerActivity` in standalone traversal order and
mapped each selected source address to its standalone location index.
It consumed every request. All seven ambient log appends matched by
computer, slot, source, date, owner, suspicion, type and data fields in
both copies. Each build preserved the preceding rows. The retail banks
retained their pairs after another save and reopen, and the standalone
banks survived a session codec round trip.

All three file requests occurred in the seed-123456 update. The two
insertions matched the title, type, size, encryption, compression,
version, subtype, file index and occupied memory slots. The third
request left its bank unchanged in both builds. All three banks kept
their capacities. This comparison covers the computer sweep on matched
inputs. Retail used a controlled reseed, and the standalone replay ran
the activity rule outside the scheduler and recipient cycle.

###### World-object callbacks in the two reopened openings

At macOS revision `1792887617858:aebc3458:3`, World::Update
(`0x10014be20`) runs the four tree sweeps through `0x10000b9a0`
before entering the scheduler. The sweep invokes virtual slot `+0x28`
on each object in a captured value array. The final plot update at
`0x10012ae10` returns immediately. The pinned Linux x86 counterparts
`0x081702f0` and `0x08058860` have the same phase order and call
slot `+0x14` in revision `1792877132011:0c9fe5fc:3`.

The windowed macOS 1.6.9 probe loaded private copies of the two first
saves, counted each tree's occupied objects by virtual target, and
called the four sweeps in stock order at the saved date plus one
second. Both location classes use the no-op at `0x1000104c0`.
The two company callbacks (`0x1000d3ae0` and `0x1000d51d0`) also
return immediately. The bank and LAN callbacks at `0x1000d91c0`
and `0x1000e77c0` delegate to the same base computer activity routine
at `0x1000dadf0`. The 127 people in each save use the Person,
Agent and Player callbacks at `0x10013d690`, `0x1000d2d50` and
`0x10013ec30`. Person handles recipient mail. Agent delegates to Person, and Player
adds its connected-world checks at its own tree position.

| Seed | Locations | Companies | Base / bank / LAN computers | People | Computer draws |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 7 | 403 | 127 | 345 / 8 / 42 | 127 | 520 |
| 123456 | 406 | 127 | 346 / 8 / 42 | 127 | 529 |

The location, company and idle people sweeps used zero draws in both
saves. After the same controlled reseed, every computer draw matched
the prior full-tick capture by return address, bound and raw value.
The current standalone replay projected those results into its own
traversal order on the two matched saves. It verified all seven paired
log appends, both successful file placements and the refused insertion,
including unchanged capacities. The resulting banks survived the
standalone record round trip. The connected recipient check below follows
the same person sweep with active mail and a trace. Other active-world
effects remain open.

###### Recipient inboxes around a live trace hop

In Linux x86 revision `1792877132011:0c9fe5fc:3`, `World::Update`
(`0x081702f0`) calls the person tree sweep before the scheduler.
`Person::Update` (`0x08163a20`) skips the Player inbox and processes one head
per other recipient. `Player::Update` (`0x08165760`) then runs the monitors
and trace at the Player's position in that tree. The macOS counterparts
are `0x10014be20`, `0x10013d690` and `0x10013ec30`, revision
`1792887617858:aebc3458:3`.

A windowed macOS 1.6.9 probe queued two synthetic non-Player messages
for a recipient before the Player and two for one after the Player in
the seed-7 person tree. Both queues survived reopening. The debugger
dialled through a relay, started the trace and staged its deadline at
the world-update deadline. One call at equality left both inboxes and
the cursor unchanged. With the world clock one second later, the native
update observed these values at callback entry:

| Callback entry | Trace cursor | Earlier inbox | Later inbox |
| --- | ---: | ---: | ---: |
| Earlier recipient | 0 | 2 | 2 |
| Player | 0 | 1 | 2 |
| Later recipient | 1 | 1 | 2 |
| Scheduler | 1 | 1 | 1 |

The Player inbox was unchanged. The trace moved one hop and set a new
deadline. Each remaining inbox row survived another save and reopen.
The debugger supplied the clock and entered `World::Update` directly.
`incoming-mail-contract` checks the matching order in the standalone
world update using selected callbacks that draw on either side of the
trace. It also checks rollback when the later callback fails.

###### Reopened bank histories after the two-pass replay

Both retail first saves reopened in a 1024 × 796 window. The probe
enumerated the named computer tree used by `0x10014b850`, then read
each type-8 computer's allocation cursor and account tree. The retail
bank save and load routines at `0x1000d9120` and `0x1000d90d0` use
fields `+0x268` and `+0x270` for those values. Ghidra macOS revision
`1792887617858:2b0e7620:81`.

For each seed, the reopened retail world and the standalone first save
matched eight bank allocation cursors and 81 account numbers, holders,
balances and loans. Both copies of each receipt matched in account order
after mapping generated bank addresses and the membership fee caption.

| Seed | Membership fee receipt pairs | Transfer debit pairs | Transfer credit pairs |
| ---: | ---: | ---: | ---: |
| 7 | 30 | 363 | 363 |
| 123456 | 30 | 349 | 349 |

All receipt dates matched using the corresponding sweep clocks for
the 60 membership receipts and the 12 debit and credit receipts from
six scheduled transfers with a clock offset. The other dates matched
as stored. This comparison used the modified macOS scheduler and the
captured opening inputs from the two-pass experiment above.

A follow-up read all 2,968 occupied account-log rows across both copies
after saving and reopening the windowed macOS captures again. On the adapted
standalone replays used for the [LAN access comparison](#router-and-modem-reach-under-lock-and-spoof-changes),
all 162 account numbers, holders, balances and loans and all 16 bank cursors
matched by saved address and account number. Every log timestamp and source
matched as stored. The only differences were the first data field in both
copies of the 60 membership receipts, where the standalone catalog supplies
its own caption.

Ghidra macOS revision `1792887617858:aebc3458:3` identifies the
[in-order account selection pool](financial-missions.md#financial-account-selection).
For each comparison the debugger used the same seed for a direct bounded
draw and for the native selector at `0x1000d8de0`. It checked the first,
middle and last selection indices on each reopened bank, using one index
for a singleton. All 44 selections matched decimal-string key order. The
standalone GOG Linux preorder differs at 29 positions across three seed-7
banks and 33 positions across four seed-123456 banks. The macOS replay uses
a key-ordered projection for account draws.

###### Reopened mission boards with the captured sweep clocks

The first saves from the two-pass macOS experiment retained the same
29 offers for seed 7 and 26 offers for seed 123456 as the original
standalone replays. Seed 7 differed at three consecutive positions.
Its starter theft and two later scheduled offers tied in standalone.
In retail the next sweep advanced the world clock by one second, so
its scheduled deletion and record-change offers sorted ahead of the
starter theft. Seed 123456 already matched in order.

The macOS New Game loop at `0x100010b00` applies the calendar draws
after the world update and runs the starter gates at the resulting
date. The next update at `0x10014be20` runs the time check at
`0x1000f4df0` before admitting scheduled work. Offer insertion at
`0x1000d4020` appends at a date tie. At seed 7, draws 91,900 and
91,901 applied after sweep 30 produce the retained theft's date one
second before sweep 31. Ghidra macOS revision
`1792887617858:2b0e7620:81`.

Two otherwise identical standalone replays supplied the captured
warm-up sweep clocks. Both preserved every recorded draw and all
659 callback kinds, deadlines and draw spans. A seed-7 control repeated
the original clock and reproduced the entire original saved state,
including the three-row difference.

With the captured clocks, all 55 reopened offers matched in order,
including employer, contact, payments, difficulty, both rating
thresholds, objective fields and links. The comparison reversed the
components of generated addresses and kept the fixed addresses. Seed 7 matched all offer dates
exactly. Seed 123456 matched 20 dates as stored and the other six at
the one-second offset in its live menu sweeps. Seed 7 had no pending
NPC attempt. Seed 123456 retained the same Agent, deadline and one
assigned objective. The comparison uses the modified macOS scheduler
and the recorded opening draws and map gaps.

###### Reopened news after the two-pass replay

Both macOS first saves reopened in 1024 × 796 windows. The probe
walked the Uplink news list at `+0x208`, which the housekeeping
handler at `0x100145630` scans. The story load and save routines at
`0x1000d65f0` and `0x1000d6680` retain its date, type, headline,
article and two data fields. Ghidra macOS revision
`1792887617858:2b0e7620:81`.

The retail and standalone lists matched in order by type and source.
Seed 7 retained ten theft and nine deletion stories, all at the exact
same dates. Seed 123456 retained nine theft and three deletion stories.
Five dates matched as stored, and seven matched at the one-second
offset in the live menu sweeps. The comparison reversed the
components of generated addresses. Retail stores a space in the
second field of a deletion story, where standalone stores an empty
string. The ALL-deletion claim uses the type and first data field.

The English catalog probe formatted the saved arguments. All 31
article bodies and 26 headlines matched the macOS text exactly. The
other five headlines selected the scientific deletion category.
The macOS generator at `0x1001192e0` uses “blamed”. The pinned Linux
generator at `0x08141aa0` uses “blaimed”, which the English catalog
preserves. Ghidra Linux revision `1792877132011:57ded7a6:28`.
The comparison uses the captured inputs and modified macOS scheduler
from the two-pass experiment.

###### Reopened file banks after the two-pass replay

Both retail first saves reopened in 1024 × 796 windows. The probe
walked the named computer tree used by `0x10014b850`. Computer load
and save at `0x1000daa80` and `0x1000dabc0` use the file bank at
`+0x128`. Its serializer at `0x1000e1220` writes the file array,
memory array and Formatted byte. The native DataBank print routine at
`0x1000e1270` labels that byte `Formatted`. Ghidra macOS revision
`1792887617858:2b0e7620:81`.

The comparison paired computers by name and address. It reversed the
components of generated dotted addresses and the ten generated
telephone digits, leaving fixed addresses and the telephone prefix
in place. This distinguished LAN terminals that share a name.

| Seed | Named computers | Stored standalone banks | Live file entries | Memory slots |
| ---: | ---: | ---: | ---: | ---: |
| 7 | 395 | 139 | 1,330 | 15,227 |
| 123456 | 396 | 142 | 1,465 | 15,403 |

Every live entry matched its physical index, title, type, software
subtype, version, size, encryption and compression. Internal holes,
memory slot references and Formatted flags matched. Retail
retained trailing empty entries in 245 banks where the standalone
file table was shorter. All 510 computers without a stored standalone
bank had empty retail arrays and a clear flag.

This comparison covers named computers after reopening, using the
captured clocks, draws and modified macOS scheduler. The gateway and
log banks have separate storage and are outside this comparison.

###### Reopened gateway software and memory

Both windowed macOS 1.6.9 first saves retained the gateway file bank
after a second save and reopen. The probe read the bank at
`Player+0x350` by physical file index through `0x1000e0ac0`. It also
read the independent memory map and formatted flag. The probe used the
same executable text section and private profiles as the earlier
two-pass comparison.

Both standalone replays matched every field of the three live records,
their indices 0–2, the mapping of all 24 memory slots and the clear
formatted flag. File Copier starts at slot 14, File Deleter at 15,
and Tutorial occupies slots 17–20. The reopened macOS file arrays
have 64 entries, including 61 trailing holes. The standalone arrays
contain the three live records.

On Linux x86, `Player::Save` and `Player::Load` at `0x08165ad0` and
`0x08165ba0` call the gateway serializers at `0x08113810` and
`0x081143b0`. They in turn serialize the DataBank. Its default sparse
file array starts empty and grows one entry at a time in
`DArray<Data*>::PutData` at `0x08113210`. The macOS placement path at
`0x1000dff50` calls the allocator at `0x1000e1770`, whose initial
allocation in the default growth mode is 64 entries. The Linux
inspection used Ghidra revision `1792877132011:0c9fe5fc:3`.
[Starting records and storage contract](file-banks.md#initial-records-and-consumers)

###### Closing the opening route at gateway boot

The reopened macOS first saves for both seeds contain a type-3
disconnect on the Uplink Public Access Server after the opening
type-2 connect. A windowed seed-7 replay sampled the log bank before
and after gateway selection, before and after the boot start at
`0x100014950`, at boot completion and after reopening. The boot start
added one type-3 row with source localhost, owner `PLAYER`, suspicion
zero and three null data fields. Both copies use the current world
date. Boot completion and save retained both copies and the draw
cursor. Reopening retained both copies. Ghidra macOS revision
`1792887617858:2b0e7620:81`.

The pinned Linux boot start, `ScriptLibrary::Script36` at
`0x08060500`, calls `Connection::Disconnect` at `0x0811fff0` and
`Connection::Reset` at `0x08120a40` before entering boot. Rechecked
at Ghidra Linux revision `1792877132011:0c9fe5fc:3`.

`SessionOpening::finishOpeningMenus` invokes the selected
`world.access-logs` disconnect on the private localhost-to-public route.
It keeps the session's live connection state local. Boot preparation
publishes the candidate once and the first save retains it. The startup
check compares the two copies, date, RNG, retry and reopen.
When a connected checkpoint prepares the world at boot, the phased
world builder tells `prepareLoadedSession` whether it opened the public
route. The same selected writer closes that route after registration.
`financial-opening-contract` checks the ordered connection and disconnect,
both copies of each log, and the first save. The
[terminal replay](#equal-computer-names-in-the-activity-sweep)
accounts for the two ambient destination differences.

###### Equal computer names in the activity sweep

Both two-pass openings placed one ambient log on a different Arunmor
access terminal in the standalone replay. Their names, log dates,
sources and payloads agreed. The physical terminal addresses differed.

Read-only disassembly of the pinned builds establishes the tie order.
The macOS computer insertion
call at `0x10014b4e6` passes the tree at `World+0x3d8` to
`0x10014b100`. That routine inserts an equal name on the left before
rebalancing. Its comparator at `0x10000fbc0` calls `strcasecmp`.
The computer sweep reaches `0x10000f540` through `0x10000b9a0`.
The converter visits the left subtree, node, then right subtree, so
successive equal names are visited in reverse insertion order.
Rebalancing preserves this in-order sequence.

Linux x86 insertion at `0x08172aa0` also puts equal names on the left.
Its update at `0x08058860` calls `0x08059f80` and the pre-order converter
at `0x08059f00`, which emits the node before its two children. This is
the order reconstructed by the standalone computer activity sweep.
The macOS replay had stably sorted that pre-order result by folded
name, preserving the Linux order at ties.

Two macOS 1.6.9 captures checked the actual computer update array after
conversion at `0x10000ba66`. Both visited the eight Arunmor access
terminals in reverse insertion order. Both ran in 923 × 717 windows with
private profiles, the conditional second scheduler pass, a controlled
clock and the earlier map draw counts. Independent libc-stream arithmetic
matched all 99,610 and 99,083 draws through the first saves. The captures
matched the earlier New Game return and registration draw positions.

The log gate at `0x1000db088` drew once per terminal. The successful
gate used the next draw for the source and appended through
`0x1000db0f9`. The eight gates and one source draw form a contiguous
span in each capture. Replaying those same gates in the two tie orders
produced these destinations, expressed in retail address order.

| Seed | Successful gate draw | Position among eight terminals | Earlier replay order | macOS order and reopened destination |
| ---: | ---: | ---: | --- | --- |
| 7 | 95,583 | 1 | `688.485.100.950` | `799.427.414.709` |
| 123456 | 66,123 | 2 | `45.410.318.775` | `695.129.951.367` |

Each reopened save held one type-1 file-access row in both banks at
the expected address. The seven other terminals had empty banks.

###### Generated log sources after the two-pass replay

Windowed macOS 1.6.9 captures repeated both openings through the first
save and reopen. They used the same conditional second scheduler pass,
controlled clock and recorded map draw counts as the terminal comparison.
The probe recorded the location keys at insertion and the complete
selection array and chosen index at `0x100139ad5`. At `0x100139b17`
it checked the address of the resolved location. It read the source and
physical slot at `LogBank::AddLog` (`0x1000ea880`).

Every source index matched an independent bounded conversion on the
captured raw draw. The Linux x86 extended and macOS binary32 conversions
gave the same index at each of these bounds. Sorting the captured locations
by their retail address keys reproduced every source. The projection
reverses the components of generated dotted addresses and the ten generated
telephone digits. Fixed addresses and telephone punctuation are preserved.
The capture checked the text produced by each address generator against
its raw draws.

| Location selection | Seed 7 | Seed 123456 |
| --- | ---: | ---: |
| Source draws | 562 | 641 |
| Different sources when sorting by standalone address spelling | 520 | 615 |
| Different sources using standalone's Linux preorder on the captured locations | 545 | 620 |

The Linux x86 ambient append calls `WorldGenerator::GetRandomLocation`
at `0x08109fe6`. It uses the same address tree as the
[constructor calls](ordinary-missions.md#constructor-log-source-order).
The default standalone rule uses that preorder. The source replay uses
the captured location cohorts to compare its order with macOS.

The NPC relay cleanup probe read the donor slot at `0x1000d23db` and
the visible replacement at `0x1000d2473`. The fallback draws a source at
`0x1000d212c` and replaces the visible slot at `0x1000d2293`. The
[relay cleanup contract](ordinary-missions.md#lead-agents-connection-and-log-cleanup)
preserves the original bounce in both cases.

| File-access rows by source | Seed 7 | Seed 123456 |
| --- | ---: | ---: |
| Constructor and ambient rows per bank | 561 | 640 |
| Visible replacements using a donor entry | 17 | 11 |
| Visible replacements using a new source draw | 1 | 1 |
| Visible rows after reopening | 579 | 652 |

The replay matched the source of every type-1, single-space-owner row in
both reopened banks by computer and physical slot.

###### Carrying generated log banks through the first save

A standalone diagnostic at `1c6a656e` ran
`prepareUnregisteredOpening` with the mounted retail data and a private copy
of the base pack. It used the recorded raw draws with macOS adapters for
passwords, names, address formatting, record and bank selection, file
shuffles and traversal order. The standalone constructors built the
location indexes and log banks as the world grew. Their insertion order
matched all 359 seed-7 and 357 seed-123456 locations before the first
mission attempt.

The replay matched the source, destination and slot at each of the 549
and 623 constructor writes, including the plot companies. It matched all
12 and 17 ambient writes through warm-up and the nine opening menu
sweeps. It supplied the captured menu dates and carried the HUD and map
draw gaps. New Game returned at draws 92,846 and 91,237. Registration and
each menu sweep reached its captured draw cursor.

`GameSession::publish` wrote the two first saves at draws 99,610 and
99,083. Loading each save back through `SessionStorage` preserved the
standalone world. Across both copies of each reopened log bank, all 1,140
seed-7 and 1,292 seed-123456 file-access sources matched retail by
computer, bank and physical slot. This includes the visible replacements
made during NPC relay cleanup. The comparison covers source fields on
these two controlled streams.

###### Comparing complete computer log records at first save

In the pinned Linux x86 program at revision `1792877132011:0c9fe5fc:3`,
`AccessLog::Save` at `0x0811a6f0` and `AccessLog::Load` at `0x0811a7d0`
write and read the date, source, owner, type, suspicion and three optional
data strings. `LogBank::Save` at `0x0811bbb0` walks physical slots and
writes the original separately for a modified entry.
`LogBank::Load` at `0x0811b450` restores both copies.

A windowed macOS 1.6.9 probe loaded private copies of both controlled
first-save captures. It read both computer log arrays by physical slot,
saved and reopened each profile again, and verified that the arrays and
fields survived the second load.

The standalone comparison read the checksummed first saves from the
[board and news replay](#comparing-the-saved-board-and-news-rows). Their
reopen cursors were 99,610 and 99,083. After converting the retail date
fields through the 30-day calendar, it matched every record field and
both array extents at each computer address. Null data fields remained
distinct from stored strings.

| Opening seed | Computer addresses | Occupied records across both copies | Pairs with different visible and original records |
| ---: | ---: | ---: | ---: |
| 7 | 395 | 1,336 | 19 |
| 123456 | 396 | 1,420 | 12 |

This compares the computer log state at first save for those two adapted
openings, including NPC routes, background file-access records, the
opening Player connection and disconnect, and visible relay replacements.

###### Comparing saved computer security and hack counters

The pinned Linux x86 `Computer::Save` at `0x0810a340` writes the trace
parameters, three hack counters, targetable, externally open and running
flags, Revelation version and date. It delegates the ordered device array
to `Security::Save` at `0x0811e190`. Each `SecuritySystem::Save` at
`0x0811f760` writes the type, level, enabled and bypassed fields. Ghidra
revision `1792877132011:0c9fe5fc:3`. The macOS 1.6.9 computer
serializer at `0x1000dabc0` writes the same values and calls the
device-bank serializer at `0x1000f0280`.

A probe reopened both controlled macOS first saves in a 1024 × 796 window
and compared the resulting computer state with the checksummed standalone
[board and news replay saves](#comparing-the-saved-board-and-news-rows).
The computer type, trace speed and action, targetable, externally open and
running flags, and all three hack counters matched by computer address.
The installed device types, levels, order and enabled states matched.

| Opening seed | Computers | Installed devices | Computers with nonzero hack counters |
| ---: | ---: | ---: | ---: |
| 7 | 395 | 340 | 17 |
| 123456 | 396 | 343 | 11 |

Every device was enabled and no retail device was bypassed. All computers
were running with Revelation version zero. Retail stored the default
infection date on every computer, and the corresponding standalone records
had no infection date. The retail field snapshots were identical after a
second save and reload. This comparison covers the computer state at the end
of the two adapted openings. The [disabled-device probe](#comparing-callback-effects-through-the-first-save)
covers device changes during a security sweep.

###### Comparing saved computer records and board grants

Linux x86 `Computer::Save` at `0x0810a340` and `Computer::Load` at
`0x0810a570` serialize the RecordBank at `Computer+0x13c`.
`RecordBank::Save` at `0x0811cf40` writes its ordered record list.
Ghidra revision `1792877132011:0c9fe5fc:3`. The macOS 1.6.9 path
uses the bank at `Computer+0x200`, with save and load routines at
`0x1000eeb80` and `0x1000eebb0`.

Two windowed macOS probes reopened copies of both adapted first saves
and checked the record banks and the Uplink mission board's access codes
again after a second save and reload. The standalone comparison paired
banks by computer address and records by physical list position. It
paired offers by board position and codes by address within each offer.
Ephemeral keyed digests compared field and code values.

| Opening seed | Computer banks | Records | Fields | Board offers | Codes | Temporary login and code pairs with a different suffix |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 7 | 395 | 482 | 1,775 | 29 | 6 | 1 |
| 123456 | 396 | 485 | 1,784 | 26 | 9 | 5 |

The six differing names belonged to security-3 temporary accounts on type-2
computers. Each differed only in the order of the four letters after
`temp`. Linux `Generate_TraceHacker` at `0x081343b0` passes the four
draws to the formatter in reverse order at `0x08134529`. The macOS
factory at `0x10010ec70` passes them in draw order at
`0x10010ed4e..0x10010eda2`. Reversing the suffix on those six
standalone pairs made all 3,559 fields and all 15 codes match, with
each code still referring to its saved account. The shipped
[investigation rule](access-log-tracing.md#investigation-admission)
uses the pinned Linux ordering. The suffix conversion was applied only
for comparing the two controlled opening captures.

###### Comparing saved NPC grants and mailbox locations

Linux x86 `World::CreatePerson` at `0x08170be0` passes its location to
both `Person::SetLocalHost` at `0x08164c60` and `Person::SetRemoteHost`
at `0x08164b50`. Its callers include the ordinary, Uplink, fixed-site
and plot-company mailbox factories. `Person::Save` at `0x08163d60` stores
both addresses, status, ratings and the inbox. `Agent::Save` at
`0x080ff870` adds the handle, ordered links, code tree and mission
list. Ghidra revision `1792877132011:0c9fe5fc:3`. The macOS
1.6.9 counterparts at `0x10013d4b0` and `0x1000d2c60` save the
same fields.

The windowed macOS probe reopened both controlled first saves and read
the person tree, Agent lists and code trees. It checked the same fields
after saving and reopening each copy again. Each save contained
50 ordinary people, 30 Agents, 46 mailboxes and the Player.
The standalone comparison paired people by name and mailboxes by
email address. The 160 NPCs matched their class, locations,
targetability, status, ratings and inbox counts. Agent handles and
all 144 ordered Agent links and 79 remembered codes matched.
Codes were compared with an ephemeral keyed digest. One Agent in
seed 123456 retained an assignment. Its type, difficulty, payment,
advance status and ordered links matched.

Every retail mailbox saved the same address in both host fields.
The standalone opening already matched its local host, status,
targetability, ratings and inbox count, and omitted the remote host.
Fresh ordinary, authored-LAN and plot-company mailboxes now
initialize their remote host from their local host. A replay of both
adapted openings matched all 92 remote-host fields after publication
and reload. The remote-host additions were the only changes to the
two saved world states. The RNG cursors and ordered schedules matched
the earlier replays.
[Actor-world owner](../content/npc.md#selected-actor-preparation)

###### Comparing saved Player standings and board rank gates

Linux x86 `Player::Save` and `Player::Load` at `0x08165ad0` and
`0x08165ba0` reach the Person serializers through Agent. `Person::Save`
and `Person::Load` call `Rating::Save` and `Rating::Load` at `0x081668f0`
and `0x081669e0` on the object at `Person+0x188`. The rating serializers
retain five 32-bit fields. `BBSScreenInterface::ClickBBSButton` at
`0x0808c060` reads the signed Uplink rank at `Person+0x20c` and compares
it to the offer's minimum viewing rank. `AcceptClick` at `0x0808b7f0`
uses the separate automatic acceptance threshold after checking mandatory
Contact and the trace target. Both comparisons admit equality. The static
reads used Ghidra revision `1792877132011:0c9fe5fc:3`.

The reopened macOS save snapshots and checksummed standalone replays agree
on the Player's five values in both openings. Uplink rank and score are 1,
Neuromancer rank is 5 and score is 0, and credit rating is 10. Standalone
reads the ranks and credit rating from `ratings` and the scores from `mail`.
All 29 offers at seed 7 and 26 at seed 123456 have viewing and acceptance
thresholds above the saved rank. Their details are unreadable at rank 1
and none passes the automatic acceptance threshold.

An offline replay paired the offers by saved slot, date, type, payment,
difficulty and links. Linux `Mission::Save` at `0x081044b0` writes the
mission type, five objective fields, date and terms in that order. The
comparison read the same fields from the two macOS save payloads and matched
all 13 type-6 rows to the reopened retail board by unique date and terms in
board order. The captured hacker and compromised computer agreed with the
standalone records. The compromised computer was the first saved link in
all 13 cases. Every captured hacker resolved to an NPC in the saved roster.

The replay ran the shipped Lua board rule at ranks 0 through 10 and matched
all 605 viewing and 605 automatic admission decisions derived from the
native comparisons. All 55 offers had payment status zero. The synthetic
`mission-board-contract` and `mission-contact-contract` checks supplement
the saves by exercising the `PLAYER` trace-target rejection on both paths.
The native decisions come from static code inspection and saved values.
The replay drives Lua directly.
[Board rule](../content/missions.md#mission-board-data-and-visibility),
[trace-target evidence](access-log-tracing.md#investigation-admission)

###### Comparing saved company histories and officers

Linux x86 `Company::Save` at `0x08102960` and `Company::Load` at
`0x08102ad0` retain the director and administrator names independently
of the company type, size, growth, alignment and monthly quotes. Ghidra
revision `1792877132011:0c9fe5fc:3`. The macOS company serializer at
`0x1000d3850` stores the same fields. The Uplink company uses its
wrapper at `0x1000d5110`.

A windowed macOS 1.6.9 probe read both first saves and verified that
all 127 company records in each capture survived a second save and
reload. The standalone replay matched every company by name, with
equal type, size, growth, alignment, quote month and all twelve
quotes. It used the existing opening adapters and the bundled Linux
officer order.

| Opening seed | Companies | Directors differing under Linux preorder | Administrators differing under Linux preorder |
| ---: | ---: | ---: | ---: |
| 7 | 127 | 117 | 118 |
| 123456 | 127 | 120 | 118 |

The Linux initializer `0x0815abb0` reads company-tree preorder through
`0x080b2430`. Its person selector `0x08156ed0` uses the person index
in preorder. In macOS the calls at `0x10012e186` and `0x10012ec36`
convert the company and person trees through `0x100070b00` and
`0x10013b190`. Both converters visit the left subtree, node and
right subtree in order. The initializer still draws the director before
the administrator.

A private replay used that macOS name order for both lists in the
ordinary officer initializer. All 254 saved company records then
matched, including the two officer fields. The replays reached the
same first-save cursors and changed only the two officer fields.
The [bundled officer rule](password-administration.md#selected-administrator-preparation)
uses the Linux traversal.

###### Comparing saved telephone contacts

In Linux x86, `Person::Save` at `0x08163d60` writes the phone at
`Person+0xc0`. The company contact page at `0x0808ed70` resolves the
saved officer names through `World::GetPerson` and reads that field.
The administrator's Add callback at `0x0808f910` resolves the officer
again before passing the phone to `Agent::GiveLink`. These calls were
checked in Ghidra revision `1792877132011:0c9fe5fc:3`.

A comparison joined the earlier [actor](#comparing-saved-npc-grants-and-mailbox-locations),
[company officer](#comparing-saved-company-histories-and-officers) and
[location](#comparing-saved-locations-and-modem-bindings) snapshots for
both reopened macOS saves. The checksummed standalone replays used the
macOS officer traversal described above. All 160 people with a telephone
matched by name and complete phone string. Each phone resolved to the same
computer name, integer map position, listed flag and display mode.

In each opening, 124 directors and 124 administrators resolved to people
with phones, including 41 of each on companies with known public hosts.
All 496 resolved officer references matched across the two openings.
The remaining three companies in each save had neither officer resolved
on either side. This checks saved contact inputs. The
[company contact journey](../content/authentication.md#company-contact-discovery)
exercises the standalone page, link acquisition and reopening.

###### Comparing saved locations and modem bindings

Linux x86 `VLocation::Save` at `0x0816f8d0` writes the address,
bound computer name, integer coordinates, and separate listed, displayed
and colour bytes. `VLocationSpecial::Save` at `0x0816f9d0` adds the
stored page and LAN node IDs. Ghidra revision
`1792877132011:0c9fe5fc:3`. The macOS 1.6.9 serializers at
`0x100149870` and `0x100149b70` write the same fields.

A windowed macOS probe read the location tree at `World+0x3a8` from
both first saves. For each modem it also resolved the physical computer
through `0x100149580`. A second save and reload retained the coordinates,
flags, bindings and modem page IDs. The standalone comparison matched
locations by address against the checksummed saves from the
[company officer replay](#comparing-saved-company-histories-and-officers).

| Opening seed | Locations | Listed locations | Modem aliases |
| ---: | ---: | ---: | ---: |
| 7 | 403 | 138 | 8 |
| 123456 | 406 | 136 | 10 |

All 809 locations matched their integer coordinates, listed flag,
display mode and bound computer name. Both first saves had every
location displayed with the colour flag clear. All 18 modem aliases
matched their resolved physical LAN address and node ID.
The [modem dial-up check](ordinary-missions.md#lan-modem-dial-up)
covers entry through those bindings separately.

###### Comparing saved LAN graphs and guarded reach

Linux x86 `LanComputer::Save` at `0x08118930` writes the sparse node
and link arrays. `LanComputerSystem::Save` at `0x08118410` retains
coordinates, discovery parameters, page IDs, guard slots and subnet
entries. `LanComputerLink::Save` at `0x08117dc0` retains ordered
endpoints, visibility, probe parameters and attachment offsets.
Ghidra revision `1792877132011:0c9fe5fc:3`. The corresponding macOS
1.6.9 serializers are `0x1000e7730`, `0x1000e7b00` and
`0x1000e7dc0`.

A windowed macOS probe read the arrays on both first saves and confirmed
that the native nodes, links and page IDs survived a second save and
reload. It compared each graph by computer address against the adapted
standalone opening with the same draw cursor. All 1,023 sparse node IDs,
kinds, visibility and scan parameters matched. Valid subnets, mapped
guard slots and the 215 locks' enabled states matched. All 966 link
visibility and probe values matched in slot order.

Before the choice-4 transmitter branch change, the comparison found
these differences.

| Opening seed | LANs | Nodes | Links | Nodes with different coordinates | Link slots with different endpoints | LANs with different adjacency |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 7 | 42 | 518 | 488 | 382 | 54 | 12 |
| 123456 | 42 | 505 | 478 | 372 | 52 | 11 |

The endpoint differences remain on those 23 LANs when comparing
unordered pairs. The compared standalone saves had no generated link
anchors, and the retail saves contained attachment offsets for every
link. Standalone draws from the node centres when anchors are absent.

A graph check followed wired paths from each router with nodes and links
fully revealed. With the saved locks active and no spoofed subnet,
retail paths reached an extra radio transmitter in six seed-7 LANs
and five seed-123456 LANs. The access model used the lock, main-server
guard and subnet checks in `LanMonitor::IsAccessable` at `0x08119ad0`.
Ignoring those gates gave both versions the same reachable node sets
and router-to-main-server distances. This measures the effect of
saved adjacency under static guard conditions. The
[LAN journeys](ordinary-missions.md#lan-radio-traversal) cover live
traversal and radio timing separately.

Moving the choice-4 transmitter branch to the entrance side in the
standalone layout restored the retail reachable node sets under those
same conditions. Replaying both openings moved one endpoint on seven
transmitter links per seed. After reload, all eleven earlier reach
differences were gone. The link changes were the only differences from
the earlier standalone saves. Coordinate, anchor and endpoint
parity remains open.

###### Router and modem reach under lock and spoof changes

The LAN graphs from both windowed macOS 1.6.9 saves and the corresponding
standalone replays with the choice-4 fix at `5743c33f` were checked from
every router and modem. For each entry, the comparison enumerated every
enabled-lock subset and each spoof ID named by a subnet list, with one
additional case for no spoof. It required the same entry IDs, lock
references and subnet lists on both sides.

Linux x86 `LanMonitor::IsAccessable` at `0x08119ad0` checks the target's
lock, main-server guard slots and allowed spoof IDs.
`LanMonitor::ExtendConnection` at `0x08119ec0` also requires a fully
discovered link from the current hop. Both were rechecked at Ghidra
revision `1792877132011:0c9fe5fc:3`. The comparison treats all nodes and
wired links as discovered and holds the lock and spoof state fixed for
each route. It uses the two sets of saved links separately. A
breadth-first traversal and an independent shortest-path calculation by
repeated relaxation agreed.

| Opening seed | Router cases | Modem cases | Cases with different reachable nodes | Cases with different shortest wired hops |
| ---: | ---: | ---: | ---: | ---: |
| 7 | 2,317 | 188 | 0 | 116 |
| 123456 | 2,076 | 1,028 | 0 | 36 |

The 152 shortest-path differences affect terminals, authentication nodes,
locks and radio transmitters across 22 graphs. Every reachable main
server had the same minimum hop count. This comparison covers fixed
access states on the two saved openings. Discovery order, radio hops,
pursuit and changes to a path already in progress were outside the model.

###### Probe discovery in the saved opening LANs

Linux `LanProbe::Tick` at `0x080c9910` checks accessibility before
testing incident links. The conversion at `0x080c9ca7` truncates work
scaled to 1,024. A link at or below the resulting threshold is processed.
An insufficient version proposes visibility 1 from the first endpoint or
2 from the second. `LanComputerLink::IncreaseVisibility` at `0x08117c60`
retains the greater value. A full reveal sets the link to 3 and promotes a
hidden neighbor to visibility 1. Ghidra revision `1792877132011:0c9fe5fc:3`.

All 966 link slots match the standalone replays on initial visibility,
threshold and difficulty. The first work unit that reaches each stored
threshold agrees with the integer calculation used by the base Probe rule.
The discovery model repeatedly completes Probe work at each visible node,
in ascending and descending slot order, until visibility stops changing.
It checks Probe versions 1–3, each router and modem entry, and every lock
subset and named spoof option, including no spoof. The active node stays
at the entry during probing. The final traversal check uses identified
nodes and fully discovered wired links.

| Opening seed | Cases | Node visibility or reachable sets differ | Fully discovered edge sets differ | Cases with different link visibility values |
| ---: | ---: | ---: | ---: | ---: |
| 7 | 15,030 | 0 | 696 | 72 |
| 123456 | 18,624 | 0 | 216 | 48 |

Every differing visibility slot has different saved endpoints. The retail
link reaches visibility 3 while the corresponding standalone slot stays
hidden. The model holds guards and spoof fixed and omits radio and other
discovery tools. `lan-probe-task-contract` separately drives the selected
rule, including both partial masks and parallel links. `lan-main-server-guard-contract`
checks the locked-node gate. [Probe contract](../content/tasks.md#lan-probe)

###### Router and modem reach with radio jumps

`RadioTransmitterScreenInterface::Connect` at `0x080aa870` reads receiver
kind `0x0e` and the whole and fractional tuning fields at offsets `0x24`
and `0x28`. The first matching occupied slot wins. Its call to
`LanMonitor::ForceExtendConnection` at `0x08119e20` appends a hop without
the wired access check in `ExtendConnection` at `0x08119ec0`. The Linux
reads used Ghidra revision `1792877132011:0c9fe5fc:3`.

The two saved openings and the standalone replays have the same 27
transmitters, 31 receivers and tuning values in the corresponding slots.
The model checked all 410 tuning values at each transmitter. All 11,070
decisions agreed, including 39 hits. Each LAN in these saves has distinct
receiver frequencies.

The route comparison enumerated every saved router and modem entry, lock
subset and named spoof ID, including no spoof, on the 24 LANs with radio.
It counted a radio jump as one directed hop to the matching receiver and
applied the original guards to subsequent wired moves. Breadth-first
search and repeated relaxation agreed on both sets of saved links.

| Opening seed | Cases | Reachable node sets differ | Shortest hop counts differ | Shortest main-server hop counts differ |
| ---: | ---: | ---: | ---: | ---: |
| 7 | 1,600 | 0 | 116 | 50 |
| 123456 | 696 | 0 | 356 | 18 |

All reachable main servers agree. With radio enabled, the minimum
standalone route to a main server is one hop longer in 22 cases and two
hops longer in 46. The same cases agree on minimum main-server hop count
with wired moves alone. In both builds the tuner offers the same jumps, so
these route length differences come from the saved wired adjacency.
The model assumes discovered wired links and known tuning values. It holds
locks and spoof selection fixed and omits discovery order and pursuit.
[Radio traversal and synthetic checks](ordinary-missions.md#lan-radio-traversal)

###### Radio reach using terminal clues

Linux `LanGenerator::HideData` at `0x08126660` appends a clue to the
MessageScreen referenced by the terminal's secondary page slot.
`LanComputerSystem::Save` at `0x08118410` retains that slot and
`MessageScreen::Save` at `0x08110900` writes the page body. The static
inspection used revision `1792877132011:0c9fe5fc:3`.

An offline read matched each computer by its saved name, company and
address. The read used the saved terminal's secondary slot to locate the
MessageScreen record inside that computer. It compared the ordered tuning
values to the standalone terminal's receiver references. All 245 terminals
matched. Of those, 27 terminals contained clues giving 31 frequencies,
including two clues that each gave three frequencies.

The route model starts with no known frequencies. Each pass adds the clues
from reachable terminals, then allows jumps for those frequencies and repeats
until reach stops growing. The 2,296 router and modem cases agree on the
frequencies learned, the number of passes that add clues and the final
reachable nodes. Knowing every tuning value in advance adds reachable
nodes in 183 cases, including 14 where it adds a main server. The model
assumes discovered wired links, successful password entry at each reachable
terminal and the ability to rewind routes. Lock and spoof state stay fixed.
[Terminal and radio contracts](../content/authentication.md#lan-radio)

###### Bridge commands on staged opening routes

Linux `Script82` at `0x0805d410` and `Script83` at `0x0805d070` write the
two bridge lock slots, then call `LanMonitor::IsInConnection` at `0x08119310`
for the lock the command closes. The test observes the whole staged path.
On a match, `LanMonitor::BeginAttack` at `0x0811a070` starts over at the
router or dialled modem and clears the spoof. `SetCurrentSpoof` at
`0x08119270` changes only the spoof ID. `ConnectClick` at `0x08076590` can
enter a staged hop without checking the new identity. The static reads
used Ghidra revision `1792877132011:0c9fe5fc:3`.

The two opening saves and their standalone replays agreed on both lock
references for all 33 bridges. For each router or modem entry, lock
subset, and named spoof or no spoof, the model checked both bridge commands.
It searched for admissible wired paths that reached the bridge with and
without the affected lock. It also checked staged paths that continue past
the bridge while the bridge remains the active node.

| Opening seed | Command cases | Reset possible only with an additional staged hop | Reach differs after reset |
| ---: | ---: | ---: | ---: |
| 7 | 4,192 | 23 | 0 |
| 123456 | 7,424 | 830 | 0 |

The two builds allow the same keep and reset outcomes in all 11,616
cases. Among the 3,831 cases where a reset is possible, 338 leave the bridge
unreachable from the entry after both lock writes and spoof clearance.
This models discovered wires and paths without repeated nodes. It holds
discovery fixed and omits radio jumps, pursuit and other concurrent updates.
The local `lan-bridge-contract` checks command publication and reset in
Desktop. `lan-subnet-contract` checks that replacing a spoof retains an
existing staged step while gating a new extension.
[Bridge and lock rules](../content/authentication.md#lan-isolation-bridge)

###### Retail Disable with an extra staged hop

Two fresh GOG macOS 1.6.9 processes opened the same seed-7 first save.
The target at `266.837.595.711` had router 4, bridge 1, locks 0 and 2,
modem 3 and main server 5. The saved wires were `0–1`, `1–2`, `1–3`,
`4–0` and `2–5`. The bridge slots held 0 and 2 in that order. Lock 0
started open and lock 2 started closed.

Both runs dialled the saved address and started at the router through the
native connection and LAN monitor. The probe staged discovery and opened
lock 2 before traversal. The native extension and Connect handlers staged
`4 → 0 → 1` and entered the bridge. Both runs set the spoof to 0 through
the native setter. The second run extended the path to 2 and selected it
without pressing Connect again. Both then invoked the native Disable
handler with bridge 1 still active.

| Staged path before Disable | Active node after | Staged path after | Spoof after |
| --- | ---: | --- | --- |
| `4 → 0 → 1` | 1 | `4 → 0 → 1` | 0 |
| `4 → 0 → 1 → 2` | 4 | `4` | cleared |

Both commands left lock 0 open and lock 2 closed, with the remote address
unchanged. The matched run also reset the selected node to 4. In
`/macOS/Uplink`, Disable at `0x1000172b0` writes both locks before testing
the second slot against the staged path at `0x1000e9530`. A match calls
`BeginAttack` at `0x1000e8840` and opens the router page. Extension at
`0x1000e8ce0` and Connect at `0x1000314b0` were checked at revision
`1792887617858:aebc3458:3`.

The standalone `lan-bridge-contract` reproduces both paths with the same
node kinds, slots and wires, using synthetic coordinates and a fixture
modem password. It checks both lock states, the active node, the staged
path and the retained physical connection through Desktop's Disable
command. The native probe staged discovery, the opened lock and node
selection, so the comparison covers the command boundary and its effects.

###### Radio branches behind the saved LAN link differences

The same two opening saves, compared after the choice-4 fix at
`5743c33f`, locate every remaining directed endpoint difference in the
level-one radio choices 3 and 4. This includes occurrences nested in
larger LANs. The comparison matches the occupied node slots and kinds
before counting each link in its saved slot.

| Opening seed | Choice 3 occurrences | Choice 4 occurrences | Link slots with different endpoints | LANs with different adjacency | LANs with different relative node positions |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 7 | 6 | 7 | 54 | 12 | 23 |
| 123456 | 5 | 7 | 52 | 11 | 23 |

Linux `GenerateLAN_Level1Cluster` at `0x081289c0` connects the
entrance hub directly to the authentication server and lock in choice 3.
The standalone path reaches them through the clue terminal. In choice
4, the retail transmitter links to the entrance hub and the lock.
The standalone path reaches the transmitter from the authentication
server and adds a lock-to-terminal link. Every choice-3 occurrence
accounts for two link slot differences. Every choice-4 occurrence
accounts for six, including links written in a different slot order.
The Linux branches and `LanCluster::Merge` at `0x08125c80` were
checked at Ghidra revision `1792877132011:0c9fe5fc:3`.

Substituting the matching radio edges in the comparison accounted for
all differences in the unordered edge sets. All other endpoint slots
matched as stored. Every LAN with moved nodes still had a relative
position difference after testing a common translation at each of the
four quarter-turn rotations. The [guarded reach check](#router-and-modem-reach-under-lock-and-spoof-changes)
records the effect on reach and minimum wired hops.

###### Routing effects of each radio branch

The comparison used the two windowed macOS 1.6.9 opening saves and the
corresponding standalone replays with the choice-4 fix at `5743c33f`.
It tested the standalone saved graphs as stored, with each radio choice's
differing ordered endpoints replaced separately, and with both choices'
endpoints replaced. The comparison kept every link slot's initial
visibility, Probe threshold and difficulty. It also kept node visibility,
guards, entries and receiver frequencies. All 106 changed slots belong to
the two branches identified in the [slot comparison](#radio-branches-behind-the-saved-lan-link-differences).

The same 5,609 wired, 33,654 Probe and 2,296 radio routing cases reproduced
the original differences. Each table entry counts cases with a difference
from the macOS graph.

| Endpoint pairs substituted in the model | Wired shortest hops | Probe discovered edge sets | Probe link visibility values | Radio shortest hops | Radio shortest main-server hops |
| --- | ---: | ---: | ---: | ---: | ---: |
| None | 152 | 912 | 120 | 472 | 68 |
| Choice 3 | 40 | 240 | 120 | 366 | 22 |
| Choice 4 | 112 | 672 | 0 | 116 | 46 |
| Both choices | 0 | 0 | 0 | 0 | 0 |

The default now uses both recovered radio link patterns on newly
generated graphs. Existing saves retain their stored links.
[Generated radio branches](ordinary-missions.md#default-radio-layouts)

Every variant preserved reachable node sets and Probe node visibility.
The wired minimum to each reachable main server also agreed. Both choices
affected route lengths and Probe edge sets. Choice 4 accounted for every
case with a different link visibility value. These are static graph and
completed-work results. Live traversal, partial Probe work and generated
node coordinates and link anchors remain outside this comparison.

###### Generated LAN entrance and exit anchors

Linux `LanGenerator::GenerateLANCluster` at `0x0812d2f0` adds the
router-to-cluster link with source anchor (0.5, 1) and destination anchor
(0.5, 0). On levels zero and one it adds the cluster-to-main-server link
using the same pair. The shared `LanCluster::Rotate` at `0x08125b10`
applies (1 − y, x) at each anchor per quarter-turn. `LanCluster::Merge`
at `0x08125c80` passes those fractions through while drawing the final
link thresholds in order. These functions were checked at Ghidra
revision `1792877132011:0c9fe5fc:3`.

The rotated midpoint rule matched all 42 router links in each windowed
macOS opening capture and all 25 and 27 shared main-server exit links,
respectively. The [generated LAN provider](../content/world.md#selected-lan-creation)
uses that rule for these links in new worlds. The existing save fields
and LAN View retain and display the offsets. The factory check exercises
all four rotations, checks the unchanged discovery draws and verifies
valid and invalid offsets from replacement providers. The
[level-zero sections](ordinary-missions.md#level-zero-node-positions-and-anchors)
and [level-one sections](ordinary-missions.md#level-one-node-positions-and-anchors)
also use captured interior anchors and local node coordinates.

###### Comparing the current factory against a retail save

A macOS 1.6.9 probe reopened the private `LanProbe` checkpoint in a
verified 1024 × 768 window. It read the sparse node and link arrays
through the [saved graph fields](#comparing-saved-lan-graphs-and-guarded-reach).
The windowed executable's file-backed Mach-O sections matched the
pinned `/macOS/Uplink` executable, including `__TEXT,__text`.
[Executable identity](../../UPLINK-ARCHITECTURE.md#binary-and-resource-identities)

The probe recovered 42 graphs with 561 nodes and 535 wires. It used
the native node-kind sequences, directed endpoints and router
anchors to find the corresponding layout choices, section exits and
final quarter-turns. Portable seeds selecting those geometries
produced 37 distinct standalone graphs through the compiled
`internal-services-factory-contract` driver and the default pack at
`b61ad06e`. The driver's encode and decode check succeeded for every
generated candidate.

| Compared fields | Records | Differences |
| --- | ---: | ---: |
| Node ID, kind, x/y, visibility, scan difficulty and subnet list | 561 | 0 |
| Ordered wire endpoints, binary32 anchors, visibility and Probe difficulty | 535 | 0 |
| Primary and auxiliary lock flags | 126 | 0 |
| Authentication lock slots | 68 | 0 |
| Main-server guards | 42 | 0 |
| Isolation bridge lock slots | 20 | 0 |

The sample covers nine level-zero graphs, nine level-one graphs,
21 level-two graphs and three upper-tier graphs. The latter cover
two radio layouts and one serial layout. The existing
`lan-factory-contract` covers the other upper-tier layouts and all
four final turns against the native constructor evidence. The
[generated entry journeys](ordinary-missions.md#default-level-three-and-four-layouts)
exercise the modem, radio and guarded paths through LAN View.

This comparison matches the same layouts across different random streams.
The [recovered stream replay](#replaying-lan-layouts-on-the-saved-retail-stream)
checks the layout choices, thresholds and frequencies for this save.

###### Replaying LAN layouts on the saved retail stream

The private `LanProbe` capture above retained the launch and save times,
the generated computer addresses and the final link thresholds. The
macOS 1.6.9 executable's `__TEXT,__text` hash matched the
[recorded opening binary](#recorded-macos-opening-draws).
An offline search of 34 wall-clock seeds around the checkpoint found
one libc seed, `1796059374`, that reproduced all 535 thresholds in the
42 ordered link arrays. Each array matched at a unique position. The four address
draws before each array also matched the saved address at a unique
position. The macOS location routine at `0x100137e20` uses four
bound-1000 draws in written component order.

The replay supplied the current bundled LAN generator with that stream,
the mounted macOS land mask and its wordlist. It started each graph at
the accepted coordinate pair before the four address draws and tried
each supported tier. No layout choice, exit, turn or discovery value
was supplied. The replay used the macOS [single-word password
draw](password-administration.md#company-and-lan-password-draws).
It found one matching tier per graph and began every final merge at
the reconstructed cursor.

| Matched records | Count |
| --- | ---: |
| Complete generated graphs | 42 |
| Node slots, kinds, positions, visibility, difficulty and thresholds | 561 |
| Wire slots, endpoints, anchors, visibility, difficulty and thresholds | 535 |
| Receiver frequencies | 15 |

The result was identical with the Linux integer-scaled and macOS
binary32 bounded conversions. Keeping the Linux password draw order
matched 25 graphs. Supplying the macOS password order and permitting
every map point matched 35. The seven mismatches in the latter replay
each had a modem. Using the mounted land mask reproduced their modem
placement draw counts. The replay stops at the last wire of each LAN.
The [recovered HUD opening](#saved-lan-graphs-from-the-recovered-hud-opening)
carries the same stream through construction, warm-up, registration and
first save, and compares the stored graphs.

###### Separating generated LAN placement from rotation

The same Linux `LanCluster::Rotate` rotates integer node positions around
the pivot stored by the layout generator. The level-two generator
(`0x0812cad0`) and shared upper-tier generator (`0x0812b320`) set different
pivots by layout branch. The earlier standalone comparison used one pivot per
tier. The [level-two provider](ordinary-missions.md#default-level-two-layouts)
and the [upper-tier provider](ordinary-missions.md#default-level-three-and-four-layouts)
now use the selected branch's pivot. Changing only a final pivot translates
the graph.
These branches were checked at Ghidra revision `1792877132011:0c9fe5fc:3`.

For each saved graph, the retail router link's anchor pair identified
one of four quarter-turns. The router-to-entrance displacement agreed
with that turn in both saves, for all 84 graphs. Comparing the remaining
positions relative to the entrance removes any translation that the
final pivot could introduce.

| Opening seed | Graphs with placement differences and zero turns | Node positions still different after aligning entrances | Interior links | Interior links with an off-midpoint anchor | Off-midpoint links with the same endpoint slot |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 7 | 8 | 334 | 421 | 107 | 81 |
| 123456 | 3 | 315 | 409 | 95 | 71 |

All 46 graphs with differing coordinates still had at least one relative
position difference. The interior counts exclude the generated router
and shared main-server links. Within each capture, some interior links
with the same ordered node kinds and displacement had different anchor
pairs. The outer midpoint rule covers the shared boundary links. The
interior comparison needs the layout's own attachment choices.

<a id="scaled-lan-layout-selection"></a>

In the pinned Linux program, `GenerateLAN_Level0Cluster` at `0x0812a3b0`
and `GenerateLAN_Level1Cluster` at `0x081289c0` call
`RandomNumber(int)` at `0x08143e80` with bounds 7 and 6. The level-two
constructor at `0x0812cad0` and shared level-three and level-four
constructor at `0x0812b320` each use bound 4. Composed layouts pass through the
same lower-tier selectors. The four-terminal exit and three-terminal
radio clue use bounds 4 and 3, and `GenerateLANCluster` at `0x0812d2f0`
draws the final quarter-turn with bound 4 before merging the graph.

The default LAN generator scales portable 31-bit draws for those choices.
The factory check covers all tiers and turns, both terminal selectors,
and saved geometry and guarded links. The level-zero and level-one
comparisons cover each layout's node positions and interior anchors.
The [level-two layouts](ordinary-missions.md#default-level-two-layouts)
and [upper-tier layouts](ordinary-missions.md#default-level-three-and-four-layouts)
also cover section placement, joining anchors and final pivots. The
[current factory comparison](#comparing-the-current-factory-against-a-retail-save)
checks 42 retail graphs at matching layout selections. The
[recovered stream replay](#replaying-lan-layouts-on-the-saved-retail-stream)
checks those choices and thresholds from the same raw draws.

###### LAN viewport scaling and overlap

Linux `LanInterface::CreateLayout` (`0x080756e0`) places node
controls at their saved coordinates and sets the map offset from the
active node and viewport center. `PositionLayout` (`0x08075470`)
adds that shared offset to each node's saved coordinates.
`ScrollClick` (`0x08075bc0`) changes one offset by 100 units and
repositions the controls. `LanBackgroundDraw` (`0x08076ee0`) uses
the same offsets when placing wire anchors. These functions use
translation for map movement and leave the saved positions and links
intact. Ghidra revision `1792877132011:0c9fe5fc:3`.

The two opening saves and their corresponding standalone replays show
how much the view's projection adds to the saved geometry differences.
The comparison projects each set of 84 LANs into the standalone view.
It uses the standalone 85 × 27 control rectangles and counts coverage
in their draw order with all nodes visible. The common-scale fit keeps
positions in the current 303 × 211 origin range. The unscaled projection
keeps the saved displacements. The link angles use node centers, so
this comparison measures the position transform independently of
individual wire anchors.

| Saved layouts | Projection | Link angles changed by more than 15° | Covered control centers | Completely covered controls | LANs extending past the current view |
| --- | --- | ---: | ---: | ---: | ---: |
| macOS retail | Current fit by axis | 182 | 115 | 1 | 0 |
| macOS retail | Common-scale fit | 0 | 187 | 6 | 0 |
| macOS retail | Unscaled | 0 | 10 | 0 | 84 |
| Standalone | Current fit by axis | 274 | 136 | 0 | 0 |
| Standalone | Common-scale fit | 0 | 218 | 0 | 0 |
| Standalone | Unscaled | 0 | 0 | 0 | 84 |

Each set contains 1,023 nodes and 966 links. A common-scale fit removes
the large angle changes but covers more button centers. Unscaled
placement reduces overlap and needs panning on all 84 layouts in each
set. The unscaled coverage counts compare rectangles on the full map
before clipping to a viewport. These are measurements from saved
coordinates.

Standalone uses the same translation model for its Full size view. It
retains a fitted overview and stops panning at the captured graph's
coordinate limits. The synthetic router journey checks saved displacements,
clipped hit areas, the translated pixels of an anchored wire, connection
through the panned view and recentering on reopen.

###### Comparing callback effects through the first save

Two windowed macOS 1.6.9 captures used the same controlled opening dates,
two-pass scheduling and menu draw gaps as the source-bank replay. The
probe sampled state at the event call and return, `0x100142970` and
`0x100142973`. Ghidra's Linux x86 reference at revision
`1792877132011:0c9fe5fc:3` identifies `NotificationEvent::Run`
(`0x0816d1f0`) and the type-3 computer sweep (`0x0816cd70`). The
macOS reads used the same executable section hash as the previous captures.

A standalone diagnostic at `9db57648` ran the mounted retail opening
with the previous macOS adapters and instrumented the session's world
event loop. It matched every callback by kind, deadline, dispatch date,
pass and RNG span. The before and after counts matched for board offers,
news, named computers, locations and the Player's assignments, inbox
and accounts. The last three counts stayed constant within each callback.
Registration and the opening delivery still occurred between callbacks.

| Observation | Seed 7 | Seed 123456 |
| --- | ---: | ---: |
| Warm-up callbacks | 276 | 270 |
| Menu callbacks before save | 55 | 58 |
| New ordinary offers from type 2 | 60 | 62 |
| New computers and locations from type 2, each | 7 | 9 |
| Type-2 log writes from suspicion 1 to 2 | 38 | 24 |
| Type-2 log writes from suspicion 2 to 3 | 38 | 22 |
| Stored password values matched by callback, computer and account | 13 | 10 |
| Retail writes to already enabled devices | 43 | 34 |
| Device state changes in either replay | 0 | 0 |

The suspicion comparison matched all 122 transitions at
`0x1000ebd40` by callback, computer address, physical slot, visible or
original bank, log type and old and new value. The password comparison
counted the complex-generator calls made inside each reset at
`0x1000da430`. Its credential-writing branches call `0x1001154a0`
before setting the password field. Six seed-7 and two seed-123456 reset
calls skipped that path.

A follow-up at `b533c555` read the record's stored field immediately after
the macOS setter returned to the reset routine at `0x1000da515`,
`0x1000da547` or `0x1000da579`. The standalone probe read the same field
after `RecordBank::setField` on each candidate. All 23 writes matched by
callback start cursor, computer address, write order, account name and
stored bytes. The probes used an ephemeral keyed comparison and retained
only match counts. The [macOS word-selection adapter](password-administration.md#company-and-lan-password-draws)
supplied the captured draw order.

The device-enable loop at `0x1000da57c` runs even when a reset skips
password generation. The follow-up probe read the device's enabled byte
at `+0x10` before the setter call at `0x1000da5bc`. All 77 writes
targeted devices that were already enabled. Standalone's reset rule
omits already enabled devices from the candidate writes. Both builds
had zero device state changes in these openings.

A separate windowed macOS probe loaded a private copy of the seed-123456
first save. It selected one running type-2 company computer and one
running type-8 bank with no unprocessed suspicious logs, no pending
deletion and all devices enabled. The probe disabled the first device of each through
`0x1000f1370` and called the computer's breach check at `0x1000d9f20`.
Both restored the disabled device to enabled and preserved the bypass
flags. The type-2 check changed the stored admin password and consumed two draws. The bank
restored its device without drawing. Rechecking either computer used
zero draws, and the new admin password stayed in place. This probe
isolated the two checks outside scheduler dispatch.

Ghidra Linux revision `1792877132011:0c9fe5fc:3` shows
`Computer::CheckForSecurityBreaches` at `0x0810aec0` calling
`ChangeSecurityCodes` at `0x0810ac40`, which has a separate device-enable
loop. The standalone `security-reset-contract` and
`session-security-reset-contract` checks passed in the macOS Release
build. Their synthetic cases cover re-enabling a disabled device,
preserving bypass state and rotating passwords only on eligible kinds.
The Linux path draws a word to check its length before selecting the
password's base word.

The standalone runs published and reopened both first saves at the same
draw cursors as the source-bank comparison. Both again matched all
2,432 reopened file-access sources by computer, bank and slot.

###### Paired security checks across reload

Ghidra Linux revision `1792877132011:0c9fe5fc:3` at `0x0816cd70`
and macOS revision `1792887617858:aebc3458:3` at `0x100143de0`
show each type-3 callback sweeping the current computer index and
scheduling its own successor 480 minutes after its stored date.

The windowed macOS 1.6.9 replay postponed the original queue by 90 native
days, disabled one device on a running type-2 computer and scheduled two
checks at 17 March 2010 09:00:00. It ran with equal dates and with the
second date one second later. Neither check ran at equality. The first
sweep restored the device, changed the target's administrator password
and used 28 draws across the computer index. The second used zero draws.
The tied batch left the same device flags and password as the staggered
batch under the same seed. Saving between staggered dispatches preserved
the completed reset, its successor and the pending second check. Both
17:00 successors survived a final reopen, keeping the original gap.

The standalone `security-reset-schedule-contract` covers both gaps,
including dispatch equality, one restoration, the RNG cursor and both
saved successor identities. It uses a synthetic computer and the Linux
word-selection rule.

###### Comparing the saved board and news rows

The windowed macOS 1.6.9 probe opened copies of both first saves from
the callback capture. It read the Uplink company's offer and news
lists from `+0x190` and `+0x208` in saved order, then saved and reopened
each copy again. The compared fields survived the second reload.

All 55 retained offers, 29 at seed 7 and 26 at seed 123456, matched the
standalone replay by position, creation date, mission type, difficulty,
viewing and acceptance ratings, payment and advance status, priority and
ordered links. All 31 retained news entries matched by position, date,
type, first data field and presence of details. This comparison uses the
captured opening inputs and checks saved rows at the end of the replay.

The 12 type-3 deletion reports were the only mismatches in the fields
compared. The macOS `News::SetData` at `0x1000d6530` writes a single
space for a null second data argument. The Linux x86 function
`0x08106620` does the same at Ghidra revision `1792877132011:0c9fe5fc:3`.
The standalone producer had stored an empty string in these rows.
[ALL deletion news](file-deleter.md#all-generation-and-destruction-news)
now uses the native value for new reports. Both adapted standalone
openings were replayed through publication and reload with that change.
All compared fields matched in both saves. All 659 callbacks still
matched by kind, deadline, dispatch date, pass, draw span and collection
counts. Existing saves retain their original field. News headlines,
article bodies and mission briefings were outside the field comparison.

###### Comparing saved offer objectives and Contact terms

Linux `CompanyUplink::Save` at `0x08103540` stores the available offers in
list order through `Mission::Save` at `0x081044b0`. The mission serializer
writes five objective strings before the date. It writes the payment
ceiling and advance status after the optional deadline. The three Contact
answer strings follow the public and assigned details in the order money,
security, target. `ContactScreenInterface::AskQuestion` at `0x08094380`
resolves these fields through `Mission::GetWhySoMuchMoney` at `0x08104180`,
`Mission::GetHowSecure` at `0x08104190` and `Mission::GetWhoIsTheTarget` at
`0x081041a0`. Ghidra revision `1792877132011:0c9fe5fc:3`.

An offline comparison found one complete serialized list per macOS save
whose count, order and recorded terms matched the reopened retail board.
Across the 55 matched offers, all five objective fields agreed with the
checksummed standalone replays. The comparison used typed bank and account
references, the captured financial mode and receiver, and the bulk theft
delivery location, file count, size and category. It also checked the
deletion category, both required record fragments and the trace targets.

Both saves matched every employer name, contact address, payment ceiling
and grant count. All offers had absent deadlines. The 41 money answers,
41 target answers and 16 security answers matched by presence. This check
covers the saved inputs to Contact. It leaves wording and negotiation
outcomes outside the comparison.
[Contact contract](../content/mission-contact.md#contact-fact-preparation)

###### Confirmed breaches with a repeated investigation target

The Ghidra Linux x86 recheck at revision `1792877132011:0c9fe5fc:3`
traced the paired suspicion writes in `Computer::CheckForSecurityBreaches`
(`0x0810aec0`) and the numeric trace-action gate and pending-board
check in `ConsequenceGenerator::ComputerHacked` (`0x081228b0`).
Each incident increments the counters before admission. The NPC
chance draw precedes the pending-offer check for the same hacker
and first link. The PLAYER path skips the chance draw.
[Investigation admission](access-log-tracing.md#investigation-admission)

A windowed macOS 1.6.9 probe reopened private copies of the seed-123456
first save. It staged type-2 logs owned by PLAYER on the same running
type-2 company computer. The probe inserted each visible and original
pair through `LogBank::AddLog` (`0x1000ea880`) and invoked that
computer's check (`0x1000d9f20`) directly. Each pair started at
suspicion 2. The probe seeded the same native random stream in each
branch and counted draws around the check.

| Trace action | Log pairs | New offers and temporary accounts, each | Draws |
| ---: | ---: | ---: | ---: |
| 7 | 2 | 0 | 0 |
| 8 | 1 | 1 | 30 |
| 8 | 2 | 1 | 30 |

Each check moved both copies to suspicion 3 and incremented the
recent and current-period counters once per incident. At action 8
the factory (`0x10010ec70`) issued one priority type-6 offer with
the target's address as its first link. Its code referenced the new
security-3 account on that computer. The second incident in the
two-pair run left the existing offer and account in place. The next
check had no further effect. Reload retained the processed flags,
counters, account and matching offer code. No hacked-computer story
appeared for this target. The probe output recorded counts and match
results.

A follow-up staged the same log pairs with the name of an NPC
resolved from the save and held trace action at 8. It read the
bound-100 draw at `0x1000f6f15` and reseeded before each case.

| NPC chance results | New offers and temporary accounts, each | Total draws |
| --- | ---: | ---: |
| 30 | 0 | 1 |
| 29 | 1 | 31 |
| 29, 29 | 1 | 32 |

The second qualifying roll consumed one draw before the duplicate
check. Both incidents still advanced their paired flags and counters.
The offer lacked PLAYER priority and kept its account code after
reload. Rechecking processed logs changed neither the board nor the
account bank. Both retail probes used staged incidents and invoked the
owning computer's check directly.

The standalone [breach fixture](../../tests/session_security_reset.cpp)
runs both sets of cases through a scheduled update. It checks the
portable RNG state after each NPC sequence, verifies the offer code
against the generated record and reloads the board, records and logs.

###### RNG and queue behavior on retail reopen

The stock Linux builds reseed libc with `srand(time(NULL))` at the start
of `Game::LoadGame`, before reading the saved world. On macOS the same
calls occur at `0x100011140`. The pinned Windows loader at `0x004370e0`
reads wall-clock seconds at `0x00437102` and seeds the CRT at
`0x00437108`, before the game header and the World load.

In each windowed macOS probe, all eight bank constructor draws match the
first eight outputs of macOS libc seeded at the
wall-clock second recorded by the save's modification time. The first
constructor draw in each run differs from the next value of the opening
stream.

In Linux, `World::Save` writes the date, scheduler and plot state before
the world trees. `EventScheduler::Save` writes occupied entries in list
order. `EventScheduler::Load` constructs and loads each event, then appends
it to the tail. This preserves equal-deadline order for the next scheduler
update. The saved-object factory's bank case
`0x1b` calls the BankComputer constructor, which consumes one
`RandomNumber(999999)` draw. The bank loader replaces the drawn cursor
with the saved four-byte value and loads the account tree.

| Native function | Linux x86 | Linux x86-64 | Windows x86 |
| --- | --- | --- | --- |
| Game::LoadGame | `0x0805b270` | `0x00413920` | `0x004370e0` |
| World::Save / Load | `0x08170470` / `0x08170530` | `0x00506cc0` / `0x00506d60` | `0x004d3020` / `0x004d2f50` |
| EventScheduler::Save / Load | `0x08169d40` / `0x08169d90` | `0x00501050` / `0x00501090` | `0x004a8d30` / `0x0042ed30` |
| SaveLList / LoadLList | `0x08056e70` / `0x08057aa0` | `0x0040fb30` / `0x00410680` | `0x004bad50` / `0x004bb9f0` |
| CreateUplinkObject | `0x080572b0` | `0x0040ff10` | `0x004ba1b0` |
| BankComputer constructor | `0x081096f0` | `0x004aadf0` | `0x0040df80` |
| BankComputer::Save / Load | `0x08108f80` / `0x08108ff0` | `0x004aa700` / `0x004aa760` | `0x0040ddd0` / `0x0040dd60` |

The Windows World reader uses the same field order. The list loader
allocates each event, calls its virtual Load, and appends it with
`0x0041ccd0`, preserving the order of equal-deadline entries. The Windows
object factory's case `0x1b` calls the BankComputer constructor, which
draws with bound 999,999 and
writes the temporary cursor at `+0x168`. Bank Load replaces that
four-byte cursor before reading the account tree at `+0x16c`.

A host replay of two tied list orders kept each order. With eight
synthetic bank records, wall-clock seeds 7 and 123,456 produced
different constructor draws and next raw samples. Both retained the
same eight saved cursors. The replay isolates these readers from the
rest of the Windows opening and does not establish the complete
live reload draw count.

The Linux revisions `1792877132011:57ded7a6:28` and
`1792874149574:69fb315e:4`, and the pinned Windows disassembly,
establish these save and load paths by static inspection. Standalone
preserves the ordered schedule, bank state and its owned RNG across
reopen under the [session record contract](session-record.md#record-and-ownership).
The retail stream after reopen starts from wall time. Matching first-save
world state therefore does not predict matching post-reopen draws.

##### Matching the macOS warm-up dates

A probe at `336162ae` repeated the one- and two-pass comparisons with a
temporary copy of the start-date provider. It used the 31 scheduler dates in the
second macOS capture, including the elapsed seconds recorded by the game.
For each sweep it reconstructed the date of the starter checks from the
two captured calendar draws and the time at scheduler return. Together
they reproduced the captured opening endpoint, 25 March at 01:17:07.
The probe still made the standalone hour and minute requests. The
temporary provider supplied the recorded dates and left the starter
gates, world construction and callback RNG on the standalone stream.

| Calendar | Passes | Total callbacks | Recurring notifications matching the macOS sweep, kind and deadline | Scheduler draws |
| --- | ---: | ---: | ---: | ---: |
| Standalone | 1 | 162 | 113 of 136 | 10,360 |
| Standalone | 2 | 266 | 30 of 136 | 14,926 |
| Captured macOS | 1 | 162 | 136 of 136 | 10,360 |
| Captured macOS | 2 | 278 | 23 of 136 | 13,949 |

The captured-date, one-pass run also matched the order of all 136 recurring
notifications. Its first difference in the full queue came at dispatch 23
on sweep 6. Both runs assigned the first NPC attempt from the 25 February
08:00 notification. The variance draw in the standalone callback at draw
60,432 added one hour, while macOS's bound-4 draw at `0x100144d6f`, index
63,494, added three. Six of the 26 NPC attempt deadlines matched. The
pending queues still agreed on ten entries, with the campaign deadline
one hour earlier in standalone.

The two one-pass runs requested the same 80,809 draw ranges, in order, and
saved the same RNG state. Their boards retained 30 offers with generated
dates and 29 with captured dates. Two offer IDs appeared only with the
generated calendar and one only with captured dates. All four probes saved
and reopened the world, and an independent queue replay checked every
dispatch and pending deadline. The comparison isolates calendar and
scheduler effects. Matching the NPC deadlines and callback state changes
requires the same world, offer and RNG inputs.

##### Matching NPC attempt deadlines during warm-up

A probe at `d3315cda` repeated the captured-calendar, one-pass run.
The macOS capture and this standalone run left the first four NPC
dispatches without an assignment and took one offer on each of the next
27. Seven of those 27 delays matched, including the attempt still queued
at the end of warm-up.

The probe joined the 27 productive notifications to their original
one-to-four-hour delay draws at macOS address `0x100144d6f` and checked
the resulting dates against the [captured assignment edges](#matching-retail-npc-grants-and-queue-carryover).
It supplied each captured delay to a temporary copy of the standalone
uptake rule. The rule still consumed its own attempt-delay draw. It chose
the Agent and offer and let the scheduler run the resulting attempt.
A separate run also used the captured Act 1 opening hour from
`0x10011be8d` while consuming the standalone draw at that site. Read-only
reinspection of Linux `NotificationEvent::GiveMissionToNPC` at
`0x0816bcf0`, revision `1792877132011:57ded7a6:28`, confirmed that the
ordinary branch schedules one to four hours after the notification deadline.

| Captured inputs supplied | Dispatches matching by position, sweep, kind and deadline | Pending entries matching by position, kind and deadline |
| --- | ---: | ---: |
| Calendar | 142 of 162 | 10 of 11 |
| Calendar and NPC delays | 162 of 162 | 10 of 11 |
| Calendar, NPC delays and opening campaign hour | 162 of 162 | 11 of 11 |

All three runs retained the same 80,809 standalone draw requests and RNG
state. Each published and reopened its first save. An independent schedule
replay checked all dispatches and pending entries in each run. Their
dispatch and pending comparisons cover event kinds and times. The same
mission type appeared in 10 of the 27 corresponding handoffs. The first
assignment, from the 25 February 08:00 notification, took a type-2 deletion
offer in standalone and a type-1 theft offer in macOS. Standalone attempts
used six draws in one callback. macOS used 47 in three. The remaining
coupled comparison needs matched Agent, offer and attempt inputs.

##### Tracing the first NPC handoff to the board

The captured calendar and delays put the first productive dispatch on
sweep 5 in both runs, for the 25 February 08:00 notification. At the
offer scan on 28 February at 00:09:01, macOS selected a rank-10 Agent
from 28 candidates. Standalone selected a rank-6 Agent from 29. The
macOS board held 25 offers and the standalone board held 24.

A probe at `c24c0209` used the fifth-dispatch board from the
[macOS uptake capture](#matching-the-retail-npc-uptake-decisions) and
the board read before the matching standalone publication. It ran
`NpcMissionDispatchRule::chooseMission` with all eight combinations of
the two boards, the two selected Agent ranks and the two recorded sets
of variance draws. The scan date and notification deadline were the
same in every combination. An independent calculation applied the
seven-day and rank gates, sorted by difficulty while preserving board
order for ties, and checked the chosen offer against the rule.

| Board | Eligible offers at rank 10 | Eligible offers at rank 6 | First eligible difficulty-2 offer |
| --- | ---: | ---: | --- |
| macOS | 7 | 4 | Type 1, theft |
| Standalone | 5 | 5 | Type 2, deletion |

Every combination drew index zero in the filtered, difficulty-ordered
list. The macOS list put theft ahead of deletion at difficulty 2. The
standalone list put deletion ahead of its two thefts at that difficulty.
Each board therefore produced its observed handoff with either selected
rank and either set of draws. The instrumented opening also reproduced
the prior 80,809 draw requests and the first-save checkpoint.

This locates the first handoff difference in the board presented to the
callback. The [initial-batch replay](#replaying-the-complete-initial-batch)
and the [generated board replay](#carrying-the-generated-board-into-npc-uptake)
match the retail board and its first handoffs when supplied captured
generation inputs. The [continuous replay](#carrying-the-generated-board-and-source-banks-through-the-first-save)
matches the handoffs from world construction through the last warm-up sweep
using the retail board capture's clock.

### Opening notifications and object updates

On the pinned Linux x86 program at revision `1792877132011:57ded7a6:3`,
`NotificationEvent::Run` `0x0816d1f0` maps opening types 1–9 to growth, mission
generation, breach checks, mission due checks, recent-hack checks, NPC uptake,
membership fees, housekeeping and loan interest. Types 10 and 11 dispatch demo
behavior. Types 12 and 13 invoke
script callbacks `0x47` and `0x48` through `BuyAgentList` `0x0816b4f0` and
`AgentsOnListDie` `0x0816b4e0`. Type 14 takes the copy-check ending path.
The opening scheduler does not seed types 10–14. In the standalone startup
check, a date-only provider leaves the initial queue intact for inspection in
the first save. The test compares all nine types, deadlines and insertion IDs,
then checks the separately retained campaign scene's later insertion ID.

Read-only reinspection of `/Linux/uplink.bin.x86` at revision
`1792877132011:57ded7a6:8` confirmed the demo and copy-check boundaries.
`DemoPlotGenerator::Initialise` `0x08123e90` returns immediately. The type-10
setter in `DemoPlotGenerator::Update` `0x08123f20` sits outside the retail
`World::Update` call sequence. The type-11 handler `0x0816cea0` reschedules
itself 240 minutes from its event date, and the ordinary opening provides
no first event. Type 14 appears in the dispatch table. The setter
cross-references cover types 1–13. This was a static analysis.

The two scripted notifications join the live queue after play begins.
`TaskManager::RunSoftware` `0x080dbd50` dispatches the Agent List executable
to the gateway task constructor at `0x080e51a0`. The [Internal Services constructor](ordinary-missions.md#agent-directory-program-and-data)
puts that executable and nine numbered encrypted fragments in its file bank. `UplinkAgentList::CreateInterface` `0x080e43f0` invokes
`ScriptLibrary::Script70` `0x0805e4c0` after updating its displayed list.
That callback schedules type 12 at the current world date plus seven days
if special mission 10 is incomplete. Script70 has no existing-deadline
or active-assignment check, so two launches can create same-date events.
The successful list-delivery path in
`MissionGenerator::IsMissionComplete_Special` `0x0812f940` sets bit
`0x400` in the campaign completion mask, then schedules type 13 seven days
from that completion. Both use the ordinary scheduler and preserve the time
of day.

In Linux revision `1792877132011:57ded7a6:8`, the type-12 callback
`Script71` `0x0805df90` rechecks objective 10 at dispatch. It also returns
if the Player already has an assignment whose raw title matches
`SpecialMissionDescription(10)`. Both checks precede the random company draw.
The active path selects a company through `GetRandomCompany` at
`0x08154c80` and returns if the result is null. It calls
`GenerateEmptyFileServer` at `0x081572e0` for the chosen company. The factory
reuses the generated server name if it exists and leaves that file bank
intact. A new server is unlisted and untargetable, with a 100-unit bank,
trace speed 0 and trace action 1. The callback then draws a password and
draws four characters with bound 26. The generated login places the fourth draw first and the
first draw last. Its account uses security 3. The mission gets that
server's link and access code and attaches directly through
`Agent::GiveMission` at `0x08101cf0`, which appends the mission and imports
its grants. `SetPayment` at `0x081040e0` sets the current and maximum payment
to 10. Settlement calculates the delivery award separately.
At Linux revision `1792877132011:57ded7a6:28`, `Script71` formats the File
Server address and generated access code into the assignment briefing. It
states the 50,000-credit maximum for the full data and reader, a smaller
payment for partial delivery, and the absence of a rating penalty on
abandonment. The default scene supplies these facts through the existing
credentialed assignment host and `plot.directory.credentialed-briefing`.
The directory check compares the rendered credentials with the File Server
record and access grant, reopens the assignment, and checks abandonment.
The [selected assignment query](../content/sessions.md#special-assignments)
uses the saved objective number in place of the raw title. The scheduled scene
test reopens with the first assignment and a pending repeat, then checks that
dispatch consumes the repeat without an extra draw or mission ID.

<a id="directory-loss-report"></a>
Type 13 calls `Script72` `0x0805de70`. It makes five calls to
`GetRandomAgent` `0x08156aa0`, setting each selected person's status to 2
before the next draw. The selector requires targetability, positive Uplink
rating and active status, and generates an Agent if its pool is empty.
`Person::SetStatus` `0x08164a20` calls administrator replacement for each
nonzero status. Those changes can therefore affect the next draw. After the
fifth change the script publishes one news item through Uplink.
`News::News` at `0x08106a40` initializes type 0, and `Script72` only sets
its headline and details. `CompanyUplink::CreateNews` at `0x08103730`
assigns the current date when missing and prepends the item.

Linux revision `1792877132011:57ded7a6:28` and macOS revision
`1792887617858:2b0e7620:81` agree on the five status changes and the
article's separate account. The macOS callback at `0x100016be0` calls
the selector at `0x10013a630` and status setter at `0x10013c2d0` before
publishing through `0x1000d4fd0`. The story describes a federal
investigation into the deaths of eight active or retired Uplink Agents
over two days. It mentions murders and suicides, withheld identities,
and Uplink's practice of keeping handles separate from real names.
The catalog's `plot.directory.losses-headline` and
`plot.directory.losses-details` convey those facts in newly written copy.

Selected scenes already support direct [assignments](../content/sessions.md#special-assignments),
and news. The [scene status host](../content/sessions.md#campaign-agent-status)
can draw and apply one person change at a time through the selected investigator
and administrator rules. The synthetic scheduled-scene check exercises
two selections, an Agent birth on the second, failure rollback and reopening.
The [directory launch rule](../content/tasks.md#agent-directory-launch-rule)
captures the type-12 deadline as scene (12, 1). The selected scene rule
publishes the mission and grants without advancing the main campaign phase.
The default type-13 scene applies five selected status changes and publishes
the dated news item after reopening the paid delivery.
`agent-directory-contract` checks the five status changes and renders the
separate story from the saved news item after reopening again.

The selected scene dispatcher shares ordinary `EventScheduler::ScheduleEvent`
`0x08169de0`, `UpdateProcessEvents` `0x08169b70` and `Update` `0x08169ce0`
ordering. A synthetic scene provider checks an equal-date ordinary event, the
fast clock shifting the scene head, an already due successor on pass two, and
restore before and after execution. A failing provider checks rollback after
requesting news, RNG and a successor. The Internal Services news reader shows
the scheduled headline and article from a selected provider.

`World::Update` calls `UpdateBTree` `0x08058860` for each tree in order.
`UpdateBTree` converts the current tree into a value array before invoking
virtual `Update` at vtable offset `0x14`. The first call takes the location
tree at `World+0x360`. Both `World::CreateVLocation` overloads
(`0x08170aa0`, `0x08170e20`) insert there. The ordinary, phone and modem
generators insert `VLocation` or `VLocationSpecial` objects. Slots
`0x081d571c` and `0x081d56dc` for those classes both point to
`UplinkObject::Update` `0x0805a2a0`, which returns immediately. That
location sweep consumes no RNG.

`Company::Update` `0x081026f0` and
`CompanyUplink::Update` `0x08103310` return immediately. Company growth comes
from the scheduled type-1 update. The post-scheduler `PlotGenerator::Update`
`0x08143f50` also returns immediately.

<a id="scaled-computer-activity-draws"></a>
`Computer::Update` `0x08109de0` returns for offline computers. On a running
computer it considers infection first. For the ordinary activity branch, it
draws `RandomNumber(1000)` for file creation only if the file bank contains a
live entry. `NumDataFiles` `0x081119d0` counts occupied entries. On a zero draw,
the name generator consumes its suffix draw, then `RandomNumber(10) + 1` sets
the size of the type-1, uncompressed, unencrypted file. The name call uses a
fixed input, independent of the computer's owner. `DataBank::PutData`
`0x08112540` tries first-free placement without increasing capacity. A failed
placement leaves the random draws consumed.

The same running-computer update then makes a separate `RandomNumber(1000)`
draw for a background log, even if the file bank was empty or insertion
failed. A zero draw takes a source via `GetRandomLocation` `0x08154e50` from
the converted location index, including locations without computers. It
appends one current-date, single-space-owner file-access log at the bank's
extent. Visible and original history are paired. `BankComputer::Update`
`0x08108f20` and `LanComputer::Update` `0x081188e0` delegate to `Computer::Update`.
The [selected sweep](../content/world.md#computer-activity) supports the ambient
file and log branches during opening and live updates, with a standalone
generated filename. Linux x86 revision `1792877132011:0c9fe5fc:4` confirms
that both gates and the size in `0x08109de0`, the suffix in
`NameGenerator::GenerateDataName` at `0x0813fae0` and the source in
`GetRandomLocation` at `0x08154e50` use the [bounded scaler](#bounded-draw-arithmetic-across-builds).
The bundled rule applies it to the portable stream. The startup fixture
checks the exact suffix, size, paired non-computer source and RNG state
with room for a new file and with a full bank.

The activity rule also supports timed local shutdown,
bank clearing and disconnection. The native infection branch can
start two transmissions, shut down the source, clear files and logs, notify the
plot owner and disconnect a Player dialed to the source's primary address
before the ordinary log draw. Standalone runs the selected version 2 plot callback
and the checked connection teardown before that draw in the same private
sweep. It also dispatches both propagation draws before the source
shutdown. [Timed transmission at the release threshold](ordinary-missions.md#release-during-timed-transmission)
checks the victory deadline when the source leaves the tracked list after
the twentieth infection.

In revision `1792877132011:57ded7a6:8`, `World::Update` `0x081702f0` walks
the computer tree at `World+0x380` before the person tree at `World+0x390`.
`Computer::Update` `0x08109de0` can disconnect the Player through
`Connection::Disconnect` `0x0811fff0` during the computer pass. The Player's
later update sees the disconnected state. The shutdown compares the address
on the Player's remote location with the computer's primary address using
`strcmp`. `Connection::Connect` `0x08120520` saves the last route address
through `Person::SetRemoteHost` `0x08164b50`. `Person::GetRemoteHost`
`0x08164380` looks up that location, so a modem alias keeps its own address.
The macOS update at `0x1000dadf0` makes the same comparison. Rechecked
revisions `1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:3`.

The synthetic startup contract puts a direct endpoint's shutdown and the
final physical trace hop on the same tick and checks the disconnect, log
ordering, RNG and rollback on a late error. It also dials an authored modem
to that computer and checks the retained route and ordinary access log when
the physical computer goes offline.

The [stock macOS modem check](ordinary-missions.md#retail-revelation-on-stock-modem)
confirms that `Computer::Update` leaves the computer online at exactly
180 seconds. At 181 seconds the computer shuts down on both routes. Only
the primary address triggers a disconnect.

`Agent::Update` `0x080ff800` delegates to `Person::Update` `0x08163a20`.
`Person::GiveMessage` `0x081645f0` appends to a single message list through
`LList<Message*>::PutData` `0x08165520`. `Person::Update` skips the Player
inbox and processes at most one head per other person. For a PLAYER sender,
it compares the raw To bytes, then calls
`PlayerContactsARC` `0x08151e90` for `internal@ARC.net` or
`PlayerContactsARUNMOR` `0x08151950` for `internal@Arunmor.net`. These
are alternate branches. A zero return advances to the ordinary assignment
scan for the same head. A nonzero return skips the scan. Both paths remove
the head on return.

In Linux revision `1792877132011:57ded7a6:28`, ARC declines outside Acts 2
and 4. Arunmor declines outside Acts 2 through 4. Both consume Act 4
mail even without a matching claim. Arunmor consumes Act 3 mail after checking
for a program submission. The [base reply](../content/mail.md#campaign-replies)
applies these gates when the phase is known. `incoming-mail-contract` compares
matching ordinary claims at both addresses across these gates after reopening
a two-message queue. It also checks that older records with no phase defer
instead of guessing a gate. Replacement checks cover explicit deferral,
fallthrough, publication order and rollback.
The [recipient sweep](ordinary-missions.md#employer-mail-delivery) uses the
captured person-name tree preorder and skips the Player's inbox.
`UpdateBTree` `0x08058860` visits the captured values, including the Player
that `GeneratePlayer` `0x08155e70` inserts under `PLAYER`. The monitor,
pursuit and physical trace in `Player::Update` `0x08165760` run at that node.
The connected mail check puts a callback on either side of a due trace hop.
It compares both draws around the twelve trace-variance draws, checks the
strict world gate and rejects the whole update on a late recipient error.
Other built-in contact outcomes remain open.

#### Linux 1.55 demo notification differences

The [archived Linux x86 1.55 demo](ordinary-missions.md#stock-creation-and-profile-loading)
has a different opening queue. `Game::NewGame` (`0x0805aba8`) calls
`ScheduleStartingEvents` (`0x08158d1e`) before the first warm-up update.
After scheduling types 1–9, the initializer adds a type-11 notification
with the current world date. Its handler (`0x08158b36`) calls
`DemoPlotGenerator::GenerateNewMission(false)` and queues another type 11
240 minutes after the dispatched event's date.

The demo's `World::Update` (`0x0815d8dc`) calls the scheduler at
`0x0815764c`. It detaches events strictly before the world date, runs the
detached batch and returns. A successor already due waits for a later
world update. After the scheduler, the demo plot update (`0x0811d78c`)
queues type 10 at the current world date if a Player connection trace
is active and the Player field at `+0x210` is at least 15. Type 10
dispatches the demo game-over path (`0x08158cfa` to `0x0805aa18`).

These are static reads of the archived demo executable. The standalone
default uses the pinned GOG retail startup queue and two-pass dispatch.

### Registration delivery

In the pinned Linux program at revision `1792877132011:57ded7a6:3`,
`ScriptLibrary::Script33` at `0x08060ea0` validates registration, sets the
Player handle, looks up the existing Uplink bank and creates the account.
It adds the linked Internal Services record and the Player records and sets
Uplink rank one. It then sends the welcome message with its Internal Services
link and access code, and assigns the test mission with its separate test
machine link. `Message::Send` at `0x08163620` stamps the current world date
before delivery. Menu navigation follows through the native interface.

In Linux `uplink.bin.x86` at `1792877132011:57ded7a6:28`,
`WorldGenerator::GeneratePlayer` (`0x08155e70`) gives the Player the
public-server link followed by InterNIC. `Agent::GiveLink` (`0x08100cf0`)
prepends new entries through `LList::PutDataAtStart` (`0x08081790`),
deduplicates existing links and makes the linked computer visible. During
registration, `Script33` gives the bank link after account creation.
`Message::GiveLink` (`0x08163010`) attaches Internal Services and the send
routes through `Player::GiveMessage` (`0x081661d0`) to `Agent::GiveMessage`
(`0x081019e0`), which imports the link and code. `Mission::GiveLink`
(`0x08105220`) attaches the Test Machine and `Agent::GiveMission`
(`0x08101cf0`) imports it on assignment.

The macOS 1.6.9 callback (`0x100013df0`, revision
`1792887617858:2b0e7620:81`) calls the link insertion routine (`0x1000cee60`)
for the bank. It attaches the Internal Services link at `0x10013b710` and
sends at `0x10013b8d0`. The test assignment routine (`0x1000ce960`) imports
its link through the same insertion routine. A windowed seed-7 run walked
the Player's link list at `+0x280` after warm-up and before registration. Both
reads gave InterNIC then the public server. After the native registration
callback, the list started with `128.185.0.4`, `128.185.0.8` and the bank
`461.907.680.759`, followed by the original pair. In the standalone full opening,
the fixed services provider declares the initial two links and C++ grants the
rest on the private registration and delivery candidates. This accounts for
which links the Player knows at each stage. The macOS map draws remain a separate
[comparison](#map-layout-draws-between-opening-sweeps).

The [selected delivery phase](../content/sessions.md#opening-delivery) runs after
the standalone warm-up, using the registration date, candidate RNG and any
earlier mail and offers. It retains the existing catalog entries and credential
mechanism.
`BankComputer::BankComputer` at `0x081096f0` seeds the numeric cursor once.
The registration call at `0x08061268` passes zero cash and a 3000 loan.
Player vtable slot `+0x24` resolves to `Agent::CreateNewAccount` at
`0x08101950`. It delegates to `Person::CreateNewAccount` at `0x08164460`,
which adds those values for the balance. `BankComputer::GenerateUniqueAccountNumber`
at `0x081091b0` advances the cursor by a draw below 999999, repeating on a
collision. On return the Agent keeps the account code.
`BankComputer::CreateBankAccount(BankAccount*)` at `0x08109300` inserts the
numeric login record sorted by Name. `GenerateRecords_Player` at `0x08153720`
inserts social, criminal and academic records in that order, sorted by Name.
These registered-record constructors consume no RNG in the inspected binary.

The standalone [registration rule](../content/sessions.md#opening-player-registration)
seeds the cursor at Player-bank initialization and inserts the account after
warm-up. Both use [scaled draws](financial-missions.md#scaled-account-number-draws)
on the portable generator. The default then adds
the Internal Services record with the current date and calls the existing
selected Player record constructors. Registration and welcome delivery publish
through the first-save candidate.

#### Matching the macOS registration draw

The windowed macOS 1.6.9 test profile reproduced all 86,354 draws through
New Game return and registered through the public-server form. The
registration callback at `0x100013df0` invokes the Player vtable slot
`+0x48` at `0x100014148`, passing zero cash and a 3,000-credit loan.
The slot resolved to `0x1000d04e0`. It calls the account-creation function
at `0x10013ca00`, which passes cash plus loan as the balance and sets
bank login security 3. The allocator at `0x1000d88f0` adds a draw below
999,999 to the signed cursor at bank `+0x268` and repeats on a collision.
Ghidra revision `1792887617858:2b0e7620:3`.

The captured callback consumed one draw. The bank had seeded its cursor
to 24,052 at draw 1,792. The registration draw added 399,417 and produced
account 423,469. Internal Services registration used security 5. The
Player record function at `0x10012d1c0` inserted the social, criminal and
academic records. The welcome send at `0x10013b8d0` stamped the current
world date and carried the Internal Services link and access code. The
subsequent type-1, difficulty-1 test assignment carried the separate
Test Machine link. Neither the records nor the delivery drew randomness.
The retail profile completed gateway setup and reopened its saved gateway.

The standalone diagnostic replayed the isolated registration draw
immediately after the matched New Game prefix. Its first save and
reopen preserved the matching account and terms, registered records,
welcome grant and test assignment. Its welcome message used the
standalone candidate's cutover date.

##### Saved welcome and test mission handoff

Linux x86 `ScriptLibrary::Script33` at `0x08060ea0` sends the
Internal Services link and code before giving the Player the Test
Machine assignment. `Message::Send` at `0x08163620` stamps the
world date. The welcome and assignment persist their own links and
codes through `Message::Save` at `0x08162cb0` and `Mission::Save`
at `0x081044b0`. `Mission::SetPayment` at `0x081040e0` copies
the payment to the maximum when its second argument is -1. Both
starter amounts are zero. Ghidra revision
`1792877132011:0c9fe5fc:3`. The macOS 1.6.9 registration callback
uses `0x10013b8d0` for the send, `0x1000d5a60` for the payment
fields and `0x1000ce960` to give the mission.

A debugger probe reopened private copies of the
[two adapted first saves](#carrying-the-two-pass-probe-through-the-first-save)
in a 1024 × 796 retail window and checked them again after saving and
reopening. Each matched the corresponding standalone save on the
welcome's raw sender, recipient, registration timestamp, ordered link
and code, and absence of a file attachment. The welcome link was the
Internal Services site. The test assignment matched its type, employer,
contact, difficulty, payment fields, unpaid status, completion address
and file identifier. Its sole grant was the separate Test Machine link.
The Player's five remembered links in order and both remembered codes
also matched. Code values were compared with an ephemeral keyed
digest. The check covers the saved handoff fields on both controlled
openings. [Test file settlement](mission-mail.md#test-file-acceptance-and-effects)

##### Live updates before retail registration

macOS New Game (`0x100010b00`) sets speed 1 before returning. The app
frame (`0x100002970`) checks for positive speed and invokes the game update
via vtable slot `+0x28`, which resolves to `0x1000116d0`. That update
runs the world, view and interface updates before the app ticks the
active menu. The world update (`0x10014be20`) advances its clock, then
applies the strict update threshold before visiting objects and dispatching
the scheduler. A completed sweep sets the threshold to its date plus two
game seconds. The game-update positive-speed gate and world-first order
also appear in Linux `Game::Update` at `0x0805ab80`. These paths were
checked in macOS revision `1792887617858:2b0e7620:3` and Linux revision
`1792877132011:57ded7a6:28`.

In the captured macOS session, New Game returned at draw 86,354 and the
registration callback began after draw 104,914. The 18,560 intervening
draws contain 10,565 computer log gates and 3,428 file gates in
`0x1000dadf0`, 2,176 FileBank shuffle requests in `0x1000e0d30`, and
1,872 draws across 156 calls to the normal sampler at `0x10011ac70`.
The other 519 include 27 weighted mission choices and 27 ranked Agent
selections. A separate run of macOS libc `rand()` from seed 123456 matched
all 104,915 consecutive raw values through the account draw. The replay
establishes continuity of the retail RNG stream in this capture.

Two windowed runs invoked the native New Game action at `0x100013d40`
and observed the first five admitted live sweeps before registration.
In the immediate-resume run, New Game returned with the world threshold
earlier than its current date, so the first live sweep ran at that date.
In the run held at the debugger prompt, the first frame advanced the
clock by one second before admitting the sweep. The elapsed wall time
in the held run produced one step. At speed 1, the clock at
`0x1000f4df0` advances one game second when more than 1,000 ms have
elapsed, then stores a new time sample. In both runs, the next four
sweeps were three game seconds apart.

A local replay fed the captured dates, thresholds and wall-clock
intervals to the bundled `session.clock` and `world.security` rules.
They matched all ten sweep admissions, including the first admission
without a clock advance.

Read-only Ghidra checks of `Game::NewGame` at `0x0805b6f0` (Linux x86),
`0x00413cf0` (Linux x86-64) and `0x100010b00` (macOS) found that all three
return after the last cutoff comparison without another world update.
The Linux x86 New Game menu callback `Script32` at `0x0805fce0` and the
macOS callback at `0x100013d40` play the pickup sound and remove menu
controls on return. The next world update comes through the live frame
path described above. Revisions `1792877132011:57ded7a6:28`,
`1792874149574:69fb315e:4` and `1792887617858:2b0e7620:81`, respectively.

Standalone's interactive warm-up returns with the prior cursor. The first
menu update advances the clock before evaluating the world gate. The
campaign startup check holds the first update to 1,000 and 1,001 ms and
checks the different first sweep dates with the bank still pending.

The input pump is earlier than the world update. Linux
`GciMainLoop` at `0x08176200` dispatches mouse events through
`mouse` at `0x08051640` and `Button::MouseUp` at `0x08176fe0` while
draining SDL. It calls `idle` at `0x08050d10` after the event queue and
timer callbacks. macOS `0x1000a4820` calls the mouse handler
`0x100005cc0` and the widget's release callback through `0x100099b60`
before entering the idle handler `0x1000064e0`, which calls the app
frame. Revisions `1792877132011:57ded7a6:28` and
`1792887617858:2b0e7620:81`.

In a windowed macOS 1.6.9 run, the debugger opened and filled the
registration form in a private profile. It set the world gate to the
current date and queued an SDL mouse release after the wall-clock
threshold had elapsed. The poller reached registration at
`0x100013df0` on the carried date. The next world update advanced one
game second and admitted the sweep at `0x10014be53` with the bank account,
welcome mail and test assignment already present. The retail window
measured 923 × 717 on a 1792 × 1120 display.

Registration uses the date and RNG already carried by the opening world.
The startup check sends the acceptance click after the wall-clock threshold
has elapsed, before that frame's clock update. It verifies the earlier date
on the welcome message and follows the registered world through later menu
sweeps and the first save.

An opening prepared directly at connection evaluates its first due sweep at
cutover before registering the Player. The frontend publishes the first
save after the connected checkpoint.
[Interactive opening contract](../content/sessions.md#session-starting-date-and-world-warm-up)

###### Windows New Game and the first live sweep

Static disassembly of the [pinned Windows x86 build](#windows-opening-rng-and-scheduler)
locates New Game at `0x00437830`. It selects speed 1 at `0x00437a33`
before warm-up. When the current date reaches or passes the 24 March
cutoff, the final comparison at `0x00437b88` falls through to local Date
cleanup and returns without a further world update. The interactive
callback at `0x004b0e70` plays the pickup sound and removes the opening
controls after that return.

The event loop polls SDL at `0x004ee84b` and calls its registered idle
callback after input and timer processing. Idle `0x0048e360` dispatches the
app frame at `0x0040a570`, which calls `Game::Update` at `0x004375a0`
while the game is running. Its world call reaches the same update at
`0x004d3170` used during warm-up. That update calls the current Date
update before testing whether the world sweep is due.

At speed 1, `Date::Update` at `0x00424390` advances by one game second
only when the elapsed sample exceeds 1,000 ms. After advancing it stores
a fresh timer sample. `World::Update` compares the resulting date with
the sweep cursor at `0x004d3188`. A strict greater-than admits the sweep
and replaces the cursor with the current date plus two seconds. An
already overdue cursor can therefore admit a live sweep at the existing
date, even when the first frame does not advance the clock.

Six synthetic cases compared the shipped `session.clock` and
`world.security` rules with those conditions. The cases cover 1,000 and
1,001 ms, an elapsed interval large enough for multiple seconds, and
overdue, equal and future sweep cursors. They check only the clock and
sweep decision. This static comparison leaves the actual Windows first
frame sample and saved registration output unmeasured.

##### World changes on both sides of registration

A separate windowed macOS 1.6.9 probe used `/macOS/Uplink` revision
`1792887617858:2b0e7620:3` and followed nine admitted sweeps after the
native New Game action. Public server dispatch action `0x20` at
`0x100012610` calls `0x100013d40`, whose New Game call leaves the remote view
on public access page 0. The first sweep ran at the cutover date and each next
sweep ran three game seconds later. During the first seven the Player still
had the provisional identity and no welcome mail or test assignment.

The public access constructor at `0x1001334a0` routes membership Continue
from page 2 to the registration form at page 3. Page 4 selects the gateway.
The probe opened page 3 and filled the fields through the debugger. The native registration action
at `0x100013df0` took one account draw, sent the welcome and assigned the
test mission before opening page 4. It did not advance the world date.
The next two sweeps ran at speed 1 with the registered Player while page 4
was still active.

The computer phase made 4,685 draws across the nine sweeps. The trace
recorded no ambient file request and six background log appends with a copy
in each log bank. Five appends had before-and-after captures preserving
the earlier rows. The sixth pair was read after the sweep. Replaying the
recorded gate draws and source ranks through the base computer activity
rule produced six paired logs on synthetic banks.

The native world-map animation update at `0x100043870` calls the animation
routine at `0x100046480`, which uses the same random source as the world.
The trace counted 825 animation draws between the first two sweeps and
1,246 between registration return and the next sweep. The computer replay
uses the captured draw ranges at each sweep and excludes these draws.
A second windowed capture on the same revision recorded every callback at
`0x100142970` and its return at `0x100142973`. The first sweep ran an
NPC attempt and notification types 3, 6, 2, 9 and 4 in order. The next
eight ran an attempt and types 3, 6 and 2. The captured deadlines and
NPC delay draws reconstruct the 11 pending entries after each sweep.
Registration left that queue in the same order with the same deadlines.
The next four callbacks were already overdue after each pass. macOS
left them queued for the next sweep. The standalone scheduler can
dispatch them on its Linux-style second pass.

The 38 callbacks used 1,829 draws. Independent libc replay matched all
95,062 raw values through sweep nine, including the object updates,
scheduler, menu-frame gaps and account draw.

##### NPC handoffs around registration

A third windowed macOS capture at revision `1792887617858:2b0e7620:3`
reproduced all 95,062 draw records through the ninth live sweep. The probe
recorded nine type-6 dispatches at `0x100144310`, seven before registration
and two on the gateway picker. The pool at `0x10013a892` held 28 eligible
Agents and the board at `0x100144367` held 28 offers on every dispatch.
At `0x100144bbf` the Agent took the selected board object. The snapshots
at `0x100144ed1` show that each object left the board and joined the
selected Agent's queue tail. The nine assignments were two theft,
two deletion, three financial and two record offers.

Each handoff used an Agent draw, twelve variance draws and an attempt
delay draw. The replay passed those 126 draws and the captured Agent
order, board and dates to the bundled
[NPC dispatch rule](../content/npc.md#checked-npc-uptake). It matched all
nine selected Agents, board positions and assignment draw positions.
The attempt deadlines matched at one to four hours after their original
notification dates. All nine type-6 successors matched at eight hours
after their original dates.

This verifies handoff selection and scheduling on the captured inputs.

###### Paired NPC handoffs across reload

Ghidra Linux revision `1792877132011:0c9fe5fc:3` at
`NotificationEvent::GiveMissionToNPC` (`0x0816bcf0`) and macOS
revision `1792887617858:aebc3458:3` at `0x100144310` show the Agent
selection before the board scan. A priority handoff removes the offer and
queues a named attempt one or two hours after the saved notification
date. Both assignment and no-assignment branches queue a type-6
successor eight hours after their own saved date.

A windowed macOS 1.6.9 replay used a private first-save copy with one
eligible priority offer and postponed the original queue by 90 native
days. Two type-6 notifications at 17 March 2010 09:00:00 waited at
equality. The first used a selection draw and a delay draw, moved the
offer to the investigator's queue and scheduled one named attempt.
The second took one selection draw and left the board and assignments
as the first had left them. Both eight-hour successors survived
reopening. Repeating with one second between deadlines preserved the
gap after dispatch and allowed a save and reopen between the two
notifications. The same seed produced the same assignment and
attempt in both cases.

The standalone `npc-mission-uptake-contract` exercises this schedule
with a synthetic eligible investigator and one priority offer. It
checks that the first handoff's money advance occurs once, and that
the exact attempt, both successor identities and the RNG survive reload.

##### NPC attempts around registration

A fourth windowed run reproduced the live draws and queue deadlines. At
`0x100140900` the scheduled event resolved its saved Agent name, then
`0x1000d0cc0` read that Agent's queue head. Returning to the scheduler
at `0x100142973` left each of those queues empty. The first attempt had
been pending at New Game return. The other eight took the exact object
that the preceding sweep handed to the same Agent. The ninth handoff
retained its queue head and attempt deadline at the end of the capture.

The nine attempts comprised two named-file thefts, two named-file
deletions, three financial queries and two record changes. The named-file
handlers compare the objective with `ALL` at `0x1000d0e40` and
`0x1000d0f70` before establishing a connection. Kinds 3 and 4 reach
the dispatcher's head removal without a case handler. All nine kept the
draw cursor, board, news, observed mail counts and Agent scores intact.
None called the connection setup at `0x1000d1b70`. Ghidra revision
`1792887617858:2b0e7620:3`.

A local replay gave the current `prepareNpcMissionAttempt` the captured
kinds and file objectives, with synthetic actors, banks and record targets.
Each call consumed one queue head and preserved the rest of the world,
the RNG and the detached schedule. The capture and replay cover the
observed head kinds and effects.

##### Mission offers around registration

A windowed macOS capture at revision `1792887617858:2b0e7620:3`
reproduced all 95,062 draws and recorded the nine type-2 callbacks at
`0x100143d10`. The generator at `0x100104200` read Player rank 0 for
the first seven callbacks and rank 1 for both callbacks on the gateway
picker. Each generated one offer and inserted it at the front through
`0x1000d4020`, retaining the 27 other entries in order. The offers
used the dispatch date after both backdate draws. The callback scheduled
each successor 720 minutes after its prior deadline.

| Captured family | Offers |
| --- | ---: |
| ALL-file theft | 4 |
| Named-file deletion | 2 |
| Financial | 2 |
| Academic record change | 1 |

The callbacks used 1,703 draws. The bundled generator replays matched
all nine objectives, insertion positions, dates, payment and admission
ranks. They also matched the deposited source files and their final
bank order and capacity. Three theft offers created delivery servers.
Sweep 8 reused the sweep 3 server and added a second temporary account.
The replay carried that server and its first account into sweep 8.
The financial offers were Loan and TraceTransfer. The latter seeded
an 800,000-credit transfer, matching the captured balances and both
paired receipts.

The fixtures use captured selection positions with projected Linux
name indexes and feed the native sparse shuffles to the default rules
as equivalent dense permutations. They compare the observed generation
effects at each callback.

###### Two pending mission generation callbacks

A windowed macOS 1.6.9 probe staged two type-2 events in a private copy of
the seed-123456 profile and left unrelated events pending after them. With
the deadlines one second apart and the native RNG seeded to 19, the first
attempt consumed nine draws and left the offer board intact. Its final
requests came from the theft family's ALL-file selection at `0x1001043b0`
and the target selector. The next branch returns on a matching owner
before the constructor's initial difficulty draw. The second attempt
consumed 186 draws and prepended one offer. Each scheduled a successor
720 minutes from its own deadline.

The probe repeated the run with tied deadlines, reopened before dispatch
and verified that both waited at equality. Dispatch reproduced all 195
raw draws, bounds and caller positions from the staggered run. The new
offer and the prior board order matched by date, kind, payment and
difficulty. Both successors shared the next deadline and survived
another reload with the board. Ghidra confirms the one-attempt recurrence
in `0x100143d10` and generator `0x100104200` for `/macOS/Uplink` at
revision `1792887617858:aebc3458:3`. Linux uses
`NotificationEvent::GenerateNewMission` at `0x0816cf80` in
`/Linux/uplink.bin.x86` at revision `1792877132011:0c9fe5fc:3`.

The standalone generation check uses a portable seed that first declines
a same-owner named-file job and then publishes a second attempt. It checks
the resulting board, target bank, RNG and both successor insertion IDs
across reload.

##### Security checks around registration

A windowed macOS capture at revision `1792887617858:2b0e7620:3`
reproduced all 95,062 draw records. It bracketed the computer checks
at `0x100143ec4` and `0x100143ef3` in the type-3 callback. The
computer index grew from 391 entries to 394, for 3,536 visits.
Every computer was running, every installed device was enabled
and every deletion flag and infection version was zero. The
visible and original log slots had identical suspicion values.
One already-processed pair had flag 3 in each sweep. All other
occupied pairs had flag 0.

The native check at `0x1000d9f20` left the observed computer fields,
log flags, counters, board, news and Player list counts intact.
None of the nine callbacks called the suspicion setter, breach
consequence or reset routine. The Player had one account and
one assignment during the two checks on the gateway picker.
Each callback advanced its own prior deadline by 480 minutes
and consumed zero draws.

A replay passed the captured flags, device enable states, running
states and prior deadlines to the current `SecurityResetRule`. It
used synthetic computer names and log text. All nine sweeps returned
no writes or observations, retained the supplied seed and matched
the next deadlines. These checks cover the observed inputs around
registration.

##### Continuous standalone opening through first save

A local probe at `2679b4fc` ran the bundled pack and mounted macOS data
through `prepareUnregisteredOpening`, `updateOpeningMenus`,
`registerOpeningPlayer` and the first publication. It used portable seeds
7 and 123456 and advanced the menu clock in 1,001 ms steps. Registration
followed sweep 7, with two more sweeps before the gateway checkpoint.
For each seed, a diagnostic run capped the scheduler at one pass. All
four runs used the bundled constructors and portable RNG without draw
substitution.

| Seed | Run | Draws before first live sweep | Before registration | At first save | Live scheduler callbacks | Live generation callbacks |
| ---: | --- | ---: | ---: | ---: | ---: | ---: |
| 7 | macOS retail | 87,902 | 94,015 | 96,830 | 40 | 9 |
| 7 | Standalone, two passes | 86,510 | 90,945 | 92,087 | 56 | 4 |
| 7 | Standalone, one pass | 81,826 | 86,102 | 87,296 | 38 | 9 |
| 123456 | macOS retail | 86,476 | 92,277 | 95,062 | 38 | 9 |
| 123456 | Standalone, two passes | 83,215 | 87,474 | 88,601 | 57 | 4 |
| 123456 | Standalone, one pass | 80,424 | 84,869 | 86,177 | 38 | 9 |

All four standalone runs retained the warm-up date, queue and draw state
until the first live frame. The first sweep ran one game second after
warm-up, and the remaining sweeps ran at three-second intervals. Both
retail traces had the same relative sweep dates. Registration ran 19
seconds after warm-up in each run, consumed one account draw and kept
the pending queue. The standalone registration produced one account
with a 3,000-credit balance and loan, one welcome message and one
assignment. First save and reopen consumed no additional draws and
preserved the complete standalone world. An independent calculation
verified the portable RNG state and bounded result at every draw.

A repeat at `a4fa98ee` used the bundled pack, the mounted macOS resources
and the same portable seeds and menu cadence. Both registrations consumed
one draw. Gateway selection, first save and reopen retained the final draw
cursor and the complete standalone world.

| Portable seed | Draws before first live sweep | Before registration | At first save | Generated LANs | Nodes | Links |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 7 | 86,789 | 90,711 | 91,835 | 42 | 583 | 547 |
| 123456 | 86,863 | 90,904 | 92,105 | 42 | 509 | 469 |

The native reference in the preceding table uses macOS libc. These counts
measure the standalone opening after the scaled selection changes. The
[matched-input replay](#carrying-the-hud-enabled-retail-stream-through-registration)
describes the platform adapters needed for a same-stream comparison.

The original modulo-based standalone baseline mapped the first 1..254
result to 24 versus 1 in retail for seed 7, and 38 versus 246 for seed
123456. Standalone now applies the pinned Linux conversion to its portable
sample. The generators still start from different raw values. In that
baseline the first differing bound was at draw 7 for both seeds. For seed 7,
macOS retries the coordinate pair
at `0x10012e53a` while standalone starts its four address draws. For seed
123456, standalone retries and macOS starts its address at `0x100137e52`.
The coordinate and address routines are
`0x10012e360` and `0x100137e20` in macOS revision
`1792887617858:2b0e7620:81`. The pinned Linux equivalents are
`0x08155fd0` and `0x081564c0` in revision `1792877132011:57ded7a6:28`.

A diagnostic supplied the recorded macOS results to the same opening
code, returning raw values for normal samples and applying the macOS
conversion to bounded calls. It matched every request through draw 477
for seed 7 and 460 for seed 123456. The next native request, at
`0x1001154d9`, has bound 5 for the password mutation count. Standalone
requests a second word with bound 2,500, following the Linux generator's
separate length-check word at `0x0813fe10`.
[Password draw order](password-administration.md#company-and-lan-password-draws)

The first extra pass in both portable openings handled the 24 February
16:00 security reset during warm-up. The next draw selected an NPC
investigator at draw 59,725 for seed 7 and 58,133 for seed 123456.
The one-pass runs used those draws for the calendar hour. During the live
sweeps, the two-pass runs dispatched 25 and 28 callbacks on their second
passes. With one pass, seed 123456 matched all 38 retail callback kinds
in order by sweep. Seed 7 ran one fewer mission due check and retained
its Act 1 inquiry deadline after the ninth sweep, while retail dispatched
that scene during the first live sweep. Both one-pass runs matched the
retail count of nine live mission generation callbacks. Matching the
schedule limit and menu cadence still leaves the world and pending
queues dependent on the earlier draws.

The two retail map gaps account for 2,208 draws at seed 7 and 2,071 at
seed 123456. The standalone layout has its own RNG. Even within the
sweeps, at seed 123456 the single-pass scheduler used 1,060 draws for
the same callback count that used 1,829 in retail. The draw deficit
therefore extends to the work done by the scheduled callbacks.

The [matched-input replay](#carrying-the-hud-enabled-retail-stream-through-registration)
checks the opening with the macOS draws and inputs.

###### First placement on the scaled seed-7 opening

The macOS 1.6.9 retail sampler at `0x10012e360` rejected
(432, 167) at draw 6 and accepted (195, 236) at draw 8. It used the
next four draws for Government Public Access's address. The current
standalone opening with the same original-map resources rejected
(136, 276), (19, 187), (540, 154) and (25, 16). It accepted
(382, 104) at draw 14. In this scaled seed-7 comparison the first
different request is draw 9, with bound 1,000 in retail and 593 in
standalone. Draw 7 still marks the earlier modulo baseline.

A native probe supplied only the portable coordinate samples at
`0x10011ac1d`. The mask branch at `0x10012e4a9` rejected the same
four points and accepted (382, 104) at draw 14, leaving the native
winning-code mask unchanged. Replacing just the first pair still
rejected water and left the second, accepted point unchanged. The
standalone mounted mask returned red zero at all five rejected
positions and red 255 at both accepted positions. Supplying only
the two retail coordinate pairs to the standalone opening put
Government Public Access at (195, 236) and preserved its portable
winning-code mask. Both standalone openings completed warm-up.

The native checks used Ghidra revision `1792887617858:aebc3458:3`
and stopped at the first location write. They isolate the difference
in placement to the supplied samples before either build formats the
address. `financial-opening-contract` separately checks placement,
retries, and first-save publication with synthetic common inputs.

###### Linux first placement with seeded libc draws

The pinned GOG Linux x86 ELF imports `time`, `srand` and `rand` from
`libc.so.6` with symbol version `GLIBC_2.0`. `Init_Game` at
`0x080fe1d0` seeds the process stream, and `Game::LoadGame` at
`0x0805b270` reseeds it. `Game::NewGame` at `0x0805b6f0` uses the
current stream for the four winning-code bytes before world construction.

A read-only Ghidra replay on macOS set the stream at `Game::NewGame`
entry. One run per seed supplied the first draws from glibc 2.39's default
128-byte generator, compiled as a local reference from
[`random_r.c`](https://github.com/bminor/glibc/blob/glibc-2.39/stdlib/random_r.c).
The other supplied the standalone portable samples for the same numeric seed.
Both runs used the mounted original-map red channel, the native placement branch
at `0x08155fd0`, and the first location written by `GenerateLocation` at
`0x081564c0`. The replay used the [Government services harness](#linux-opening-through-government-services)
for app and runtime adapters, including the x87 truncation correction at
`0x08143eb7`.

| Seed | Stream at New Game | First raw draw | Winning-code mask | Government Public Access location | Draws through location |
| ---: | --- | ---: | --- | --- | ---: |
| 7 | glibc | 1,045,618,677 | `0x3797dd7c` | `66.788.787.215` at (527, 51) | 20 |
| 7 | Portable | 977,571,093 | `0x0a5cc374` | `791.374.497.435` at (382, 104) | 18 |
| 123456 | glibc | 1,303,402,199 | `0xbf2fa79b` | `621.292.690.459` at (319, 167) | 16 |
| 123456 | Portable | 694,773,849 | `0xe821a053` | `10.114.549.981` at (117, 116) | 14 |

Standalone matched the winning-code mask and first location for both seeds
with the portable stream and with the first 24 raw samples supplied by the
glibc reference. For each seed the two streams already differ at draw 1.
The first request change comes when the portable opening starts the address
and glibc requests another x coordinate, at draw 15 for seed 7 and draw 11
for seed 123456. The placement replay enters New Game directly.
The later [world construction](#seeded-linux-opening-through-government-and-the-fixed-sites)
and [registered campaign ending](#seeded-linux-registered-ticks-through-act-6)
continue the seed-7 comparison on shared inputs.

###### Linux RNG from the menu to New Game

A read-only Ghidra replay on macOS used the pinned Linux x86 game and the
same glibc seed-7 reference. It followed `Init_Game` through its calls to
`time` and `srand`, then ran `Init_Music` at `0x080fdff0` and
`Run_MainMenu` at `0x080fda70`. With the current game version and the
first-time flag set, the menu opened screen 3 directly. With the flag
clear, it opened Login and registered `NewGameClick` at `0x080ec110`.
Invoking that callback also opened screen 3. Both paths scheduled the
same [loading sequence](loading-scene.md).

| Scheduled script | Delay | Observed action |
| --- | ---: | --- |
| 30 | 2,000 ms | Start the loading caption. |
| 31 | 1,500 ms | Create the local computer, key and link. |
| 31 | 800 ms | Create and move the server, lock and link. |
| 31 | 800 ms | Start the dialler. |
| 32 | 900 ms | Enter `Game::NewGame` after the dialler completes and runs Script92. |

The automatic opening and the Login path with music each selected the
first track and advanced sequentially to the second via `SgUpdate` at
`0x08172f40` and `SgPlaylist_NextSong` at `0x08172ea0`. Both paths
consumed zero draws before New Game, as did Login with music disabled.
In all three cases New Game used samples 1–4 and produced the same
`0x3797dd7c` mask as the direct-entry placement replay. A control called
`SgPlaylist_RandomSong` at `0x08172e30` from Login before the click.
`SgPlaylist::GetRandomSong` called libc `rand` at `0x08173edb`, so
New Game used samples 2–5 and produced `0x033797dd`.

The harness supplied the clock and options, dispatched recorded timers
after their due tick, and adapted controls, graphics and audio output.
It modelled an empty save directory and a completed first music track.
This covers the first-launch and Login-click paths in the replay. Other
startup branches and uninterrupted execution under Linux remain outside
the capture.

###### Seeded Linux opening through Government and the fixed sites

The [Government services harness](#linux-opening-through-government-services)
replayed the pinned Linux x86 game on macOS with glibc seed-7 samples, the
mounted original-map mask and the mounted wordlist. The wordlist supplied
2,492 occupied slots in the native 2,500-slot array. The standalone opening
used the same mask and words and received the first 2,048 glibc samples at
its RNG boundary.

| Government service | Shared location | Native draw at placement |
| --- | --- | ---: |
| Public Access | `66.788.787.215` at (527, 51) | 20 |
| Internal Services | `509.788.890.982` at (171, 230) | 42 |
| Central Mainframe | `482.179.475.271` at (538, 193) | 288 |
| LAN | `732.75.588.683` at (459, 57) | 496 |

Standalone matched the three capacities and administrator accounts, the
31 ordered file records passed to the native banks and 18 log sources.
The LAN matched the five node
placements, authentication lock reference, main-server password and four
wires with their anchors and discovery thresholds. Government's stock month
and twelve price slots also matched.

The Criminal, Social Security and Academic databases, InterNIC and the
stock market matched placements, login settings, security systems and
account order. The comparison also matched InterNIC's separate password
challenge and the Social Security login records' `-1` sentinel. The next
placement at `GenerateProtoVision` `0x0815bc91` was (535, 230) at native
draw 864. This checkpoint precedes Protovision's company construction and
the opening mission board.

###### Seeded Linux opening through the first Player connection

The seed-7 replay continues through Protovision and the [remaining fixed
sites](#linux-opening-through-the-player-connection) with the same mounted
mask, wordlist and glibc samples. Standalone records its state just after
the opening connection and before ordinary-company generation. The retail
probe stops at `GenerateRandomWorld` `0x0815abb0`.

| Protovision service | Shared location | Native draw at placement |
| --- | --- | ---: |
| Public Access | `220.85.899.677` at (200, 201) | 870 |
| Internal Services | `212.83.62.874` at (95, 109) | 896 |
| Central Mainframe | `595.714.391.144` at (166, 151) | 1,151 |
| LAN | `707.433.428.420` at (335, 199) | 1,440 |
| Access terminal | `597.712.972.872` at (429, 62) | 1,710 |

The level-two constructor took choice 2 at draw 1,441. Its 16 nodes and
16 wires matched by location, visibility and discovery values, including
the wire anchors and the authentication and main-server lock references.
The LAN matched its file-bank capacity, ten file records, seven ordered
log sources and administrator account. Protovision, OCP, Steve Jackson
Games and Introversion matched their company and stock records. Their
mailbox homes matched after standalone actor preparation.

The eight fixed sites from OCP through the Player bank matched their
locations, login settings, account records and security systems. Standalone's
later preparation supplied the same Uplink Internal Services and Player-bank
cypher difficulties. The pending bank at `680.836.443.276` had cursor 343,909.
Both worlds recorded the opening route log at localhost and the connection
log at Uplink Public Access. The standalone probe consumed 1,858 supplied
samples through that connection. The retail trace reached the same count
and the replay's portable cursor had the same value, 1,593,672,653.
This is the end of fixed-site construction before ordinary companies.

###### Seeded Linux opening through the company cohorts

The seed-7 replay continues from the first Player connection through
`GenerateRandomWorld` at `0x0815abb0`, stopping at entry to the first
`GeneratePerson` at `0x08156cc0`. Both builds used the same glibc samples,
original-map mask, wordlist and mounted `data/companya.txt` and
`data/companyb.txt`. The native naming arrays held 124 prefixes and 16
suffixes after omitting the final token from each resource.

| Phase | Companies | Service locations | Modem bindings | Ending draw | Portable cursor at the boundary |
| --- | ---: | ---: | ---: | ---: | ---: |
| Ordinary companies | 30 | 130 | 17 | 26,164 | 1,827,447,212 |
| Bank companies | 7 | 35 | 1 | 31,852 | 3,324,970,111 |

Both builds matched the retained company names, attributes and twelve
stock quotes per company, the ordered service locations and each modem's
LAN and node. The seven banks matched their initial account cursors and
password and cypher challenges. Both opening paths handed the same ordered
64 prefixes and 16 suffixes to the bank constructors. Seven bank companies
used fourteen prefixes, so this mounted cohort needed no prefix reload.
The draw counts and portable cursors matched at both handoffs. This checks
the world before the first person is generated.

###### Seeded Linux opening through population

The seed-7 replay continued from the bank handoff with the same glibc
samples, original map and mounted resources. After dropping the final
token from each list, the native naming pools had 26 forenames,
234 surnames and 55 aliases. Native `NameGenerator::LoadNames` at
`0x0813ff40` reloaded the alias list during Agent 28, after draw 48,768.
Both builds matched the resulting aliases and the draw order through the
birth and record calls.

| Boundary | Paired draw count | Portable cursor |
| --- | ---: | ---: |
| First ordinary birth begins | 31,852 | 3,324,970,111 |
| Ordinary person 50 completes | 41,571 | 491,946,788 |
| Agent 30 completes | 49,522 | 1,822,621,528 |

Both builds matched all 80 births, home and voice-phone locations, the
30 Agent ratings and aliases, and 320 database and bank login records.
The paired check preserved field text, including line endings, and
compared the draw count and portable cursor after each birth and each of
its four records. The bank accounts matched their owner, number, balance,
loan and credit rating, including 43 accounts with loans. The final
account banks also matched 702 ordered history logs by date, type, source,
owner and data fields. The retail replay stopped at entry to the first
`MissionGenerator::GenerateMission` call at `0x0813ef70`.

###### Seeded Linux initial mission board and company officials

The mounted seed-7 replay continued from the captured population with
opening rank zero and the same glibc samples. The pinned GOG Linux x86
program (SHA-256 `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`)
ran in Ghidra's p-code emulator on macOS. The retail selectors used the
generated companies, records and bank accounts through the replay's
collection and field adapters. The standalone probe observed the shipped
rules through `prepareUnregisteredOpening` and supplied the shared samples
at the RNG boundary.

| Boundary | Paired draw count | Portable cursor |
| --- | ---: | ---: |
| First `MissionGenerator::GenerateMission` call (`0x0813ef70`) | 49,522 | 1,822,621,528 |
| Initial board complete (`0x0815ac0d`) | 50,976 | 2,243,998,316 |
| Company officials complete (`0x0815ad1d`) | 51,218 | 4,102,804,150 |

All 20 attempts matched their starting draw and the chosen family at
`0x0813efaa`. Each published an offer. The comparison covered dates,
difficulties, view and acceptance ranks, employer contacts, payments and
maximums, links, and file, record and account objectives. The compiled
`RecordBank::GetRecords` at `0x0811cfe0` ran six queries over the generated
records, including tests for deceased status, university and qualifications,
and `Convictions = None`. The ALL-file theft delivery address and the
financial query modes matched. Numbered by publication, the offers appeared
in the same order on both boards (16, 4, 20, 13, 11, 19, 9, 6, 15, 18, 1, 8,
14, 3, 2, 10, 5, 7, 17, 12).

The company pass matched the ordered director and administrator pairs for
121 companies and the draw boundary after each pair. Retail
`GetRandomPerson` at `0x08156ed0` selects both names before `Company::SetBoss`
at `0x08102f00` and `Company::SetAdmin` at `0x08102e40` store them. The fixed
`Unlisted` values for Government, Uplink and Player consume no draws. The
paired comparison ends before authored LAN loading. The
[full-index batch](#linux-complete-initial-batch-and-company-officials)
retains a no-offer example.

###### Seeded Linux authored LAN and opening events

The same mounted seed-7 comparison continued through `LoadDynamics` at
`0x081556e0` and `PlotGenerator::Initialise` at `0x081514f0`. Both builds
loaded the Sample LAN from `data/lans/sample.txt` (SHA-256
`59581d39bfa4a13903c5624b327856ce47b6f0f11b0aac042c7dd6e7105e57fc`).
The retail parser received the mounted member through the replay's archive
stream adapter. `prepareUnregisteredOpening` read the same file from the
retail mount through the normal resource reader.

| Boundary | Paired draw count | Portable cursor |
| --- | ---: | ---: |
| Company officials complete | 51,218 | 4,102,804,150 |
| Authored LAN loader returns (`0x0815576a`) | 52,298 | 91,807,685 |
| Plot companies complete (`0x0815151a`) | 55,032 | 1,573,038,481 |
| Opening scene queued | 55,033 | 2,908,090,252 |

The Sample Company constructor received size 15, company type 2, growth
9 and alignment 2. The four generated facilities matched by address and
map position. At the authored address `127.432.543.123` the standalone
topology matched all 16 native node kinds, positions, visibility values,
discovery thresholds, valid-subnet counts and note lengths. All 17 links
matched endpoints, visibility, threshold, difficulty and anchors. The
32 plot sites matched in construction order, including the Andromeda
Access Terminal at `139.319.791.729` (360, 62). Both officials, the stock
month and all twelve quotes matched for Sample Company, ARC, Arunmor and
Darwin Research Associates.

Retail `Game::NewGame` calls `NotificationEvent::ScheduleStartingEvents`
at `0x0816b5a0` before world generation. The replay supplied the opening
date to the native date routines and captured the scheduler's inputs.
Standalone prepared the same nine deadlines and insertion order by event
kind. Seven notifications shared midnight on 24 February 2010. Recent
hack checks and the membership fee were due on 1 March at 01:01:01.
`Run_Act1Scene1` at `0x0814d4c0` scaled sample 1,543,635,094 to 8 with
bound 12. Both runs queued Act 1 scene 2 for 25 March 2010 at 08:00:00 as
the tenth insertion. The retail replay stopped at the return from
`PlotGenerator::Initialise`, at `0x0805b826`, before warm-up.

###### Seeded Linux first warm-up computer activity

The mounted seed-7 trace supplied 24 February 2010 at 00:00:01 for
the first warm-up sweep. The Ghidra replay invoked the compiled
`Computer::Update` at `0x08109de0` in native computer-name preorder.
The standalone `SessionSecurity::sweepOpening` ran the bundled activity
rule at the same game time. The 406 location entries and 387 computers
matched in count. All 387 computer names, addresses, running flags and
draw positions matched in traversal order.

Starting at draw 55,033, the pass took 132 file-creation checks and
387 log-creation checks. All 519 samples matched and none triggered an
ambient file or log. Both runs reached draw 55,552, portable cursor
3,515,345,016, before recipient mail and the first scheduled callbacks.

###### Seeded Linux first warm-up due events

At 00:00:01 on 24 February 2010, the seed-7 replay restored the ten
captured starting entries to the retail queue with
`EventScheduler::ScheduleEvent` at `0x08169de0`. It ran the compiled
`EventScheduler::Update` at `0x08169ce0` on the world from the first
computer sweep. Standalone reached `SessionSecurity::prepareEvents`
through that same opening sweep. Both dispatched the seven midnight
notifications in the same order. All successor deadlines and the RNG
positions at each callback boundary matched.

| Callback in dispatch order | Paired ending draw | Successor |
| --- | ---: | --- |
| Company growth | 59,541 | 1 March 00:00 |
| Mission generation | 59,573 | 24 February 12:00 |
| Security reset | 59,573 | 24 February 08:00 |
| Mission due check | 59,573 | 25 February 00:00 |
| NPC mission dispatch | 59,574 | 24 February 08:00 |
| Offer expiry | 59,574 | 1 March 00:00 |
| Loan interest | 59,574 | 24 March 00:00 |

The 128 company sizes, growth rates, stock months and twelve quotes per
company matched after growth. `NotificationEvent::GenerateNewMission` at
`0x0816cf80` produced Adelphi Corporation's criminal-record offer to
change Ed Lacey's convictions. Both boards inserted it ahead of the 20
opening offers. Its creation date was 24 February at 00:00:01. Difficulty
and both ranks were 5, payment was 8,800 and the maximum was 9,680.
`NotificationEvent::GiveMissionToNPC` at `0x0816bcf0` picked Gareth Barnard
on one draw and left the board intact. Both ended the batch with 21 offers
at draw 59,574, portable cursor 3,186,064,850, before advancing the
warm-up calendar.

###### Seeded Linux warm-up calendar

The mounted seed-7 replay continued from draw 59,574 through the compiled
`Game::NewGame` loop at `0x0805b8a7`. It retained the world and scheduler
from the first sweep. The replay invoked `Computer::Update` in native
name preorder and the compiled two-pass `EventScheduler::Update` for
each later sweep. Standalone ran `runWorldWarmup` through the usual
opening entry point on the same glibc samples. The four calendar draws
after the first sweep led to 25 February 2010 at 05:38:01, draw 59,578,
with 21 offers.

The 30 later sweeps matched by game time, board count, and RNG at entry,
after computer activity and after scheduled events. They matched the
kind, deadline and entry cursor of 218 notifications and 54 NPC attempt
callbacks. The theft and deletion starter paths entered on the same 14
draw positions. Both runs returned on 24 March 2010 at 19:38:01 with 32
offers at draw 86,697 and portable cursor 1,054,256,454.

For the March growth pass, the `Company::Grow` month lookup returning to
`0x08102da0` used the current world date. A stock quote at draw 66,867
reached the integer boundary at 26. The replay evaluated the divide and
multiply in the x87 instruction order at `0x08143e37` and `0x08143e43`
before truncating. The following offer-expiry callback matched at draw
67,671. This comparison ends at the warm-up return, before menu updates
and Player registration.

###### Seeded Linux registration and first standalone save

The seed-7 registration replay continued from the mounted warm-up return.
Standalone advanced its opening menus by one game second. The retail
adapter supplied the same game time, 24 March 2010 at 19:38:02, then ran
the native computer pass and `EventScheduler::Update`. The ten callbacks
matched by kind, deadline, order and entry RNG position. Both reached
registration at draw 87,515, portable cursor 1,553,425,536, with the
same 32 offers in board order.

The retail replay ran the registration callback `Script33` at
`0x08060ea0` to its gateway-screen handoff at `0x08061508`. Standalone
called `SessionOpening::registerOpeningPlayer` after the corresponding
menu update. Both used one draw and ended at draw 87,516, cursor
1,543,437,963. They opened account 1090485 at `680.836.443.276` with a
3,000-credit balance and a 3,000-credit loan. The five links and two
code sites matched in order. Both delivered one welcome message and one
test assignment of type 1. Reading the native scheduler's linked list at
the handoff produced the same eleven events in order, with matching
deadlines, NPC recipient and Act 1 scene 2 payload.

The standalone probe selected original-map gateway index 3 at (171, 98),
completed the opening menus and published generation 1. The save reopened
in a fresh process at the same game time and cursor without taking a draw.
It retained the account and empty transaction history, all 32 offers in
their original order, the eleven pending events, the welcome message and
test assignment, and the paired disconnect log at Uplink Public Access.
The retail portion of this comparison ends at the registration handoff.

###### Seeded Linux registered ticks through the inquiry

The mounted seed-7 comparison resumed at draw 87,516. Standalone published
the first save in a new process, completed boot, and ran `GameSession::updateWorld`
with the clock held at each comparison time. The retail replay retained the
registered world and queue, supplied the selected gateway position and paired
opening disconnect record, and ran the compiled `Computer::Update` pass and
two-pass `EventScheduler::Update` at the same times.

| Held game time in 2010 | Starting draw | Ending draw | Ending board offers |
| --- | ---: | ---: | ---: |
| 24 March 19:38:05 | 87,516 | 88,075 | 30 |
| 25 March 00:00:01 | 88,075 | 88,715 | 30 |
| 25 March 08:00:01 | 88,715 | 89,301 | 28 |

All 21 callback kinds, deadlines, entry cursors and NPC attempt recipients
matched. The published boards matched in order after each tick. The retail
mission dispatcher at `0x0813ef70` used the registered Player's rank-one row.
The comparison numbered the registration test assignment before the later
offers, as the standalone save does.

`Run_Act1Scene2` at `0x0814cd40` started at draw 89,273. Both builds
selected Tom Clark as lead and Paul Pidgeon as runner-up. The game configured
Tom Clark's home at `690.511.226.698` with password difficulty 50. The retail
replay captured the inquiry article and installation calls for slots 0–3.
The standalone inquiry added one news item and retained the protected home.
Both used one draw to schedule Act 1 scene 3 for 29 March at 17:00:01.
The retail scene calls `SetActAndScene(1, 3)` before enqueuing at `0x0814d3d9`,
which identifies the successor independently of its date.

After the third tick, all eleven pending events matched in order by kind,
deadline and recipient or plot payload. The two-pass limit left the next
NPC attempt, security reset and dispatch overdue at the head. The portable
cursor was 2,442,538,485. Standalone saved the published state and reopened
it in a fresh process with the same board, queue, campaign roles, home
protection and RNG cursor.

###### Generating the Linux opening stream from a seed

A macOS C++ probe regenerated the glibc 128-byte stream from the seed
with a 31-word additive recurrence and separation 3. Its initialization
uses signed seed expansion modulo 2,147,483,647 and advances 310 times
before the first public draw. Each step adds two words modulo 2³² and
returns the new word shifted right by one. This matched all 145,000
reference samples for seed 7 and the first 1,024 for seeds 0, 1, 123456,
2147483647, 2147483648 and 4294967295. The reference was the glibc 2.39
source used by the [first placement replay](#linux-first-placement-with-seeded-libc-draws).

| Completed draws, seed 7 | Next raw sample |
| ---: | ---: |
| 87,516 at registration | `0x072b476f` |
| 89,301 after the inquiry | `0x128104ee` |

The registration probe supplied draws from the generator at the standalone
RNG boundary. It matched ten retail menu callbacks, the registration
handoff and all eleven pending events. A second opening used the bundled
pack and instrumented only the RNG boundary. It produced the same RNG
snapshot and reopened first-save records.

A separate process reopened the game save and read the generator's 31 words
and ring position from a diagnostic file. The three
[registered ticks](#seeded-linux-registered-ticks-through-the-inquiry)
matched 21 native callbacks, the board order and the inquiry state through
draw 89,301. The game save reopened with those effects. The standalone save
still stored its legacy portable cursor, so the generated stream depended on
the separate snapshot across processes.

###### Resuming the production Linux stream from the game save

The mounted seed-7 opening used the bundled pack and production
`SessionRandom::fromLinuxSeed`. The first save retained the registered
world at draw 87,516. A new process completed boot and replayed the three
held ticks through the inquiry, matching all 21 native callbacks, board
order, campaign roles, home protection, bulletin and pending deadlines.
The first and final saves reopened with the same fields as the earlier
diagnostic run. The boot-completed slot and the slot after the inquiry
stored the reference ring index and all 31 words at draws 87,516 and
89,301 respectively. The standalone game save alone supplied the state
for each new process.

The storage probe also loaded the earlier body-129 registration slot with
the current pack. It retained the saved xorshift cursor 1,543,437,963 and
left the profile bytes intact.

###### Independent Linux opening at seed 123456

The pinned GOG Linux x86 game ran in the read-only Ghidra replay on
macOS with seed 123456 samples from the glibc 2.39 reference. Standalone
ran the bundled pack and production `SessionRandom::fromLinuxSeed`.
The winning-code mask was `0xbf2fa79b` and the first Government location
matched the [placement replay](#linux-first-placement-with-seeded-libc-draws)
at draw 16. At draw 49,492, both had generated the same 80 people, their
home and phone locations, and their records in all four record families.
The 20 initial offers matched in board order, including their types,
difficulties, acceptance thresholds, payments, dates, contacts and links.
The initial offer batch ended at draw 51,420.

The Linux `Generate_ChangeData_AcademicRecord` at `0x08138f10` selects
x87 rounding toward zero for the integer conversions at `0x08138f57`
and `0x0813909c`. The replay applied that mode to the emulated stores.
For offer 10 the difficulty sample was approximately 3.538, which
truncates to 3, and the payment sample was approximately 2,439.904,
which gives a 2,400-credit offer after rounding down to hundreds.
With those terms, Warren Redman selected offer 10 in both builds at
draw 64,426, before the draw for his attempt delay.

The 30 subsequent warm-up sweeps matched their dates, RNG positions
and board sizes. The comparison matched 227 ordinary scheduler entries
from the end of the first due batch through the registration menu tick
by deadline, kind and RNG position. Warm-up returned on 25 March 2010
at 00:59:01 with 38 offers at draw 87,516. The next menu tick matched
11 callbacks, including the NPC attempts, and handed off to registration
at 00:59:02 and draw 88,195.

Registration consumed one draw and created account 473851 at the same
in-game bank, with 3,000 credits and a 3,000-credit loan. Both runs
matched all 38 board IDs and all 11 pending events in order, along with
the starter links, access-code sites, welcome message and test assignment.
The standalone save reopened in a fresh process with the same profile,
account, ordered board, queue, mail, mission and disconnect record. All
31 saved random words and ring index 1 matched the glibc reference at
draw 88,196. This comparison ends at the first save.

###### Independent Linux registered ticks through the inquiry

The seed-123456 Linux replay retained the registered world. Standalone
reopened the registration save, completed boot and ran
`GameSession::updateWorld` at the same held times as the native computer
and two scheduler passes. The first held time is one second after the
standalone save's world-update cursor at 00:59:04. The replay used the
registered player's live rank and included the new account in the
financial mission index.

| Held game time on 25 March 2010 | Starting draw | Ending draw | Ending board offers |
| --- | ---: | ---: | ---: |
| 00:59:05 | 88,196 | 88,805 | 37 |
| 00:59:08 | 88,805 | 89,362 | 36 |
| 11:00:01 | 89,362 | 89,923 | 34 |

All 19 callbacks matched by kind, deadline, entry cursor and NPC recipient
where present. Both builds kept the same board order after each tick.
`Run_Act1Scene2` at `0x0814cd40` entered at draw 89,908. It picked
James Smyth as lead and Tim Clegg as runner-up, raised the lead's home
challenge to difficulty 50 and published one bulletin. One draw set the
next scene for 29 March at 11:00:01.

Standalone reopened the first tick's save before the second tick. A
fresh process reopened the final save with the same board, campaign
roles, home challenge, bulletin count and all 11 pending events in order.
The glibc reference matched all 31 saved words and ring indices 21 and
23 at draws 88,805 and 89,923. The game saves supplied the RNG state
for both continuations.

###### Independent Linux inquiry response at seed 123456

Standalone reopened the seed-123456 inquiry save at draw 89,923. The
pinned GOG Linux x86 replay reproduced the three verified registered
ticks to reconstruct its in-memory world and queue. Each continuation
advanced the clock to one second after the next saved scene deadline
and ran the ordinary computer update and two scheduler passes.

| Held game time in 2010 | Starting draw | Ending draw | Callbacks | Ending offers |
| --- | ---: | ---: | ---: | ---: |
| 29 March 11:00:02 | 89,923 | 90,643 | 12 | 30 |
| 1 April 21:00:03 | 90,643 | 94,590 | 14 | 30 |

The replays matched all 26 callbacks by kind, deadline, order, RNG position
and NPC recipient where present. Board IDs matched in order after both
ticks. `Run_Act1Scene3` at `0x0814a050` used Tim Clegg's alias Predator
at draw 90,513 and used one draw to queue scene 4. The next tick ran
the membership fee before the response scene and debited the Player's
current account from 3,000 to 2,700 credits.

`Run_Act1Scene4` at `0x0814c7c0` entered at draw 94,492. Both runs
published the response bulletin and appended three type-1 ARC mainframe
entries in the same source order. They matched the target address, source
addresses, single-space owner and zero suspicion. The engine, samples
and notes entries have their established standalone filenames. The
scene used four draws and queued scene 5 at 01:00:03 on 9 April.

A fresh standalone process reopened at scene 4 with the same balance,
two dated bulletins, all three visible/original log pairs, 30 ordered
offers and 11 ordered pending events. The Linux end cursor was draw
94,590.

###### Independent Linux inquiry loss at seed 123456

Standalone reopened the scene 4 save at draw 94,590. The pinned Linux
replay reproduced the five accepted ticks and retained the result in
memory. Both advanced to 01:00:04 on 9 April 2010, one second after the
saved scene 5 deadline. The 13 callbacks matched by kind, order, deadline,
entry draw and recipient where applicable. The expiry callback removed
1,292 aged log rows, counting both banks. The tick ended at draw 95,209
with the same 25 ordered offers and 11 pending events.

`Run_Act1Scene5` at `0x0814bfd0` entered at draw 95,177. James Smyth
connected from his home through three relays to ARC. Both builds kept
seven visible/original log pairs, including the separate copy entry.
One relay's visible row named Tim Clegg while the original retained
Smyth's route. Both copies of the ARC connection had suspicion 1 at
scene exit. The second scheduler pass ran the security reset and raised
both to 2 before the tick ended.

The home bank grew from zero to five units and kept the encrypted
three-unit manifest at version 0.7. Retail added both sets of mail
controls and standalone saved both rows as pending. The callback set
Smyth's status to 2, replaced him with John Lovegrove as Duncan Hoar's
administrator, and published the bulletin naming TinTin. Seven draws
queued scene 7 for 14 April at 10:00:04. A fresh standalone process
reopened the saved manifest, mail rows, status, log pairs, board and
queue.

###### Independent Linux inquiry warning at seed 123456

Standalone reopened the scene 5 save at draw 95,209. The pinned Linux
replay reconstructed the same checkpoint in memory through the six
accepted ticks. Both advanced one second past each stored deadline.

| Held game time in 2010 | Scene | Ending draw | Ending cursor | Ordered offers |
| --- | --- | ---: | ---: | ---: |
| 14 April 10:00:05 | Act 1 scene 7 | 96,063 | 3,876,510,737 | 23 |
| 14 April 12:00:06 | Act 1 scene 8 | 96,919 | 4,251,489,303 | 23 |

All 12 warning-tick callbacks and 11 bulletin-tick callbacks matched by
kind, order, deadline, entry cursor and recipient where applicable.
The first tick retired three visible/original log pairs, the news item
dated 10 March at 03:52:01 and three offers. The retail news-list
adapter preserved the compiled expiry loop's indexed reads and removals.

`Run_Act1Scene7` at `0x0814bb70` entered at draw 95,844 and delivered
one warning from Agent TinTin. Both runs kept its ARC link and
alias-derived code in the message and the Player's remembered grants.
The headless retail probe preserved the stored grants and skipped
refreshing the Links screen. Retail removed the second home mail
row's three controls. Standalone marked that row sent and kept the
first row pending. One draw queued scene 8 for 12:00:05 on the same
day. Standalone saved and reopened before dispatching it.

`Run_Act1Scene8` at `0x08149e50` entered at draw 96,832 and published
the formal warning bulletin dated at dispatch, bringing the news count
to 13. One draw queued Act 2 scene 1 for 17 April at 12:00:06. A fresh
standalone process reopened with the warning and grants, both home
mail rows, bulletin, board and all 11 pending events.

###### Independent Linux home closure at seed 123456

The pinned Linux replay reconstructed the eight accepted ticks and
standalone reopened the scene 8 save at draw 96,919. Both held the
clock at 12:00:07 on 17 April 2010. `Run_Act2Scene1` at `0x0814b4e0`
entered at draw 97,578 and replaced James Smyth's home at the same
address with the single “404 error” notice page. The replacement
had computer type 16, trace speed 0 and trace action 1. It was
non-targetable, with empty file, log and record banks and no home
mail rows. Standalone also checked the unchanged home name, map
position and gateway files.

The Player had no gateway manifest, had left the warning enabled and
had yet to visit ARC. Closure sent no new mail. Both runs retained
the existing warning, grants and 13 news items. The scene set
Revelation to 1.0 and spent one draw to queue Act 2 scene 2 for
24 April at 14:00:07.

All 12 callbacks matched by kind, deadline, entry cursor and recipient
where applicable. The tick ended at draw 97,698 and portable cursor
1,049,367,800 with 23 ordered offers and 11 pending events. The retail
probe read the replacement page from the in-memory computer index.
A fresh standalone process reopened the closed home, warning,
bulletin, grants, version, board and queue.

###### Independent Linux Arunmor launch at seed 123456

Standalone reopened the home-closure save at draw 97,698. The pinned
Linux replay reconstructed the nine accepted ticks. Both held the game
clock at 14:00:08 on 24 April 2010. Offer expiry retired 18 log pairs,
five news items and twelve offers, leaving eleven ordered offers.

`Run_Act2Scene2` at `0x0814ded0` entered at draw 98,285 and stopped
Arunmor Internal Services at `683.855.176.541`. Both runs emptied and
formatted the site's 110-unit, eleven-file bank, cleared its log bank
and recorded Revelation 1.0 and the dispatch date. The scene tracked
the site once, published a linked type-6 bulletin and set Faith to 0.2.
One draw queued Act 3 scene 1 for 15:00:08.

The next security reset restored the site's running state, cleared its
Revelation version and format flag and removed the tracking entry. The
launch timestamp, empty banks, bulletin, attempt count and Faith version
persisted. Standalone sampled the site on both sides of the reset and
the retail probe sampled the corresponding scene and tick boundaries.

All 14 callbacks matched by kind, deadline, entry cursor and recipient
where applicable. The tick ended at draw 98,494 and portable cursor
1,160,433,521 with eleven ordered offers, nine news items and eleven
pending events. A fresh standalone process reopened the recovered site,
both bulletins, the closed home, warning grants, board and queue.

###### Independent Linux Arunmor incident at seed 123456

Standalone reopened the recovered launch scene at draw 98,494. The
pinned Linux replay reconstructed the ten accepted ticks. Both held
the clock at 15:00:09 on 24 April 2010. `Run_Act3Scene1` at
`0x08149be0` entered at draw 99,074 and invoked
`PlayerFailsSpecialMission(5)`. Both kept the Player's single existing
assignment through the objective check. Standalone also checked
progress, account, messages and grants at the scene boundary.

The unaligned scene published one type-0 Arunmor incident bulletin
dated at dispatch and sent no mail. One draw queued Act 3 scene 2 for
26 April at 00:00:09. All eleven callbacks matched by kind, deadline,
entry cursor and recipient where applicable. The tick ended at draw
99,202 and portable cursor 3,540,226,806 with eleven ordered offers,
ten news items and eleven pending events.

A fresh standalone process reopened the bulletin, assignment, prior
warning and grants, closed home, recovered Arunmor site, board and queue.

###### Independent Linux Act 3 reports at seed 123456

The pinned Linux replay reconstructed the eleven accepted ticks.
Standalone started from the reopened incident save at draw 99,202.
Both held the clock one second past each stored scene deadline.
Standalone saved each report separately and reopened it in a fresh
process before advancing to the next report.

| Held game time in 2010 | Scene | Callbacks | Ending draw | Ending cursor | Offers | News | Pending events |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 26 April 00:00:10 | Act 3 scene 2 | 11 | 100,015 | 3,091,239,745 | 11 | 13 | 11 |
| 28 April 03:00:11 | Act 3 scene 3 | 12 | 100,746 | 3,474,413,341 | 13 | 13 | 10 |
| 30 April 11:00:12 | Act 3 scene 4 | 9 | 101,686 | 724,148,865 | 15 | 14 | 10 |

`Run_Act3Scene2` at `0x0814b140` entered at draw 99,944. On Uplink
Internal Services, the retail callback installed menu option 5 for
report slot 3 at access level 10. The report has screen type
`0x19` and returns to page 1. Standalone reopened the Faith and
Revelation rows in that order with values 0.2 and 1.0. Both news
lists placed the service bulletin ahead of the research bulletin.
One draw queued scene 3 for 28 April at 03:00:10.

`Run_Act3Scene3` at `0x08149980` entered at draw 100,672 for the
unaligned Player. The retail bulletin advertised the 25,000c reward
for another 48 hours and announced the federal investigation.
Standalone selected the corresponding open findings text. The tick
retired 27 log pairs and two news items. One draw queued scene 4 for
30 April at 11:00:11.

`Run_Act3Scene4` at `0x08149760` entered at draw 101,480. Both
dated their investigation bulletin at dispatch and used James
Smyth's saved Person name. TinTin remained the Agent handle from the
earlier warning. One draw queued Act 4 scene 1 for 2 May at 11:00:12.

Callback order, stored deadlines, entry cursors, recipients where
applicable, boards and pending queues matched at each checkpoint.
Retail retained its world in memory. The standalone readbacks kept
the new report at each boundary alongside the earlier warning,
closed home and recovered Arunmor site.

###### Independent Linux Tracer offer at seed 123456

The pinned Linux replay reconstructed the fourteen accepted ticks.
Standalone reopened the federal bulletin save at draw 101,686. Both
held the clock at 11:00:13 on 2 May 2010. The membership callback
charged 300c and left the Player with 2,400c.

`Run_Act4Scene1` at `0x0814aee0` entered at draw 105,337. The factory
at `0x08148b50` added the unaligned Tracer offer with objective 1,
difficulty 10, payment 10,000c, Contact ceiling 11,000c, visibility
rank 10 and acceptance rank 99. Both runs linked ARC Internal Services
first and the newly generated Arunmor File Server second. The delivery
account used security level 3. Its code and type-2, 3 Gq
RevelationTracer 1.0 file matched. Standalone also checked the Player's
existing assignments and grants across the callback.

The scene used twenty draws and inserted its 9 May 11:00:13 expiry
before the 6 May 15:00:13 follow-up. Both queues sorted the follow-up
ahead of the expiry. All thirteen callbacks matched by kind, deadline,
entry cursor and recipient where applicable. The tick ended at draw
105,451 and portable cursor 2,169,074,226 with seventeen ordered
offers, fourteen news items and eleven pending events. A fresh
standalone process reopened the offer, account, program and queue.

###### Independent Linux Tracer follow-ups at seed 123456

The pinned Linux replay reconstructed the fifteen accepted ticks.
Standalone reopened the Tracer offer at draw 105,451. Both held
the game clock one second past each stored deadline. Standalone
saved and reopened each new checkpoint in a fresh process.

| Held game time in 2010 | Dispatch | Callbacks | Ending draw | Ending cursor | Offers | Pending events |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 4 May 00:00:01 | Ordinary expiry | 10 | 106,206 | 4,246,421,432 | 16 | 12 |
| 6 May 15:00:14 | Act 4 scene 7 | 11 | 106,856 | 2,469,170,658 | 16 | 13 |
| 6 May 20:00:15 | Act 4 scene 10 | 11 | 107,564 | 3,289,472,238 | 18 | 11 |
| 9 May 11:00:14 | Act 4 scene 13 | 11 | 108,310 | 2,947,606,919 | 17 | 12 |

The type-8 expiry callback at `0x0816ca70` removed offer 99, five log
pairs and four news items without using a draw. Both boards retained
the Tracer offer and the queue kept both of its deadlines.

`Run_Act4Scene7` at `0x0814a820` set the unaligned Darwin resolution
flag and raised Revelation from 1.0 to 3.0. Faith stayed at 0.2.
The two draws queued the Digital Life bulletin for 6 May at 20:00:14
and Act 4 scene 2 for 10 May at 19:00:14. `Run_Act4Scene10` at
`0x08145b90` published the type-0 Digital Life bulletin at dispatch.
It used no draws. Both queues retained the existing campaign deadlines.

`Run_Act4Scene13` at `0x08146230` used `RemoveSpecialMission` at
`0x08145250` to remove Tracer offer 124. It set the Tracer resolution
flag and raised Faith to 1.2. Revelation stayed at 3.0, and the
delivery account and program remained at the same site. One draw
queued the ARC intrusion bulletin for 9 May at 13:00:14.

The ordered callbacks, boards and queues matched at all four
boundaries. The reopened standalone saves retained the new state at
each checkpoint, including both follow-ups after the Tracer expiry.

###### Independent Linux intrusion and Leader offer at seed 123456

The pinned Linux replay reconstructed the nineteen accepted ticks.
Standalone reopened the Tracer-expiry save at draw 108,310. Both
held the clock one second past each stored deadline.

`Run_Act4Scene4` at `0x08145dd0` entered at draw 108,940 on 9 May
2010 at 13:00:15. It published the type-0 ARC intrusion bulletin at
dispatch. The scene used no draws and queued no successor. Both kept
the expired Tracer outcome and the existing Act 4 scene 2 deadline.
The eleven callbacks ended at draw 109,184 and portable cursor
584,991,181 with seventeen ordered offers, thirteen news items and
eleven pending events.

`Run_Act4Scene2` at `0x0814ac80` entered at draw 109,787 on 10 May
at 19:00:15. The unaligned board received the Leader offer with
objective 2, difficulty 10, payment 30,000c, Contact ceiling 33,000c,
visibility rank 10 and acceptance rank 99. Both linked Arunmor
Internal Services and reused the Tracer delivery site. The new
security-level-3 account and type-2, 3 Gq Revelation 1.0 file matched.
Standalone also checked the retained Tracer account and file across
the scene boundary.

Six draws queued Act 4 scene 8 for 14 May at 21:00:15 and Leader
expiry for 17 May at 19:00:15. The ten callbacks ended at draw 109,868
and portable cursor 2,414,385,833 with nineteen ordered offers,
fourteen news items and twelve pending events. Callback entries,
boards and queues matched on both ticks. Standalone reopened each
checkpoint in a fresh process, including the new bulletin and offer,
the retained delivery site and both deadlines.

###### Independent Linux Jury and Leader expiry at seed 123456

The pinned Linux replay reconstructed the twenty-one accepted ticks.
Standalone reopened the Leader offer save at draw 109,868 and saved
each new checkpoint for fresh readback.

| Held game time in 2010 | Dispatch | Callbacks | Ending draw | Ending cursor | Offers | Pending events |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 11 May 00:00:01 | Ordinary expiry | 11 | 110,625 | 2,224,280,989 | 19 | 12 |
| 14 May 21:00:16 | Act 4 scene 8 | 11 | 111,314 | 1,392,580,282 | 19 | 13 |
| 14 May 21:00:19 | Act 4 scene 11 | 11 | 112,333 | 2,968,829,154 | 19 | 12 |
| 17 May 19:00:16 | Act 4 scene 14 | 12 | 113,180 | 488,601,148 | 18 | 12 |

The ordinary expiry callback retired 22 log pairs and one news item
without drawing RNG or removing an offer. It rescheduled for 18 May.

`Run_Act4Scene8` at `0x0814a600` set the unaligned Jury resolution
flag and lowered Faith by 1.0. The stored binary32 value was
`0x3e4cccd0`, just above 0.2. Revelation remained at 3.0. Two draws
queued the Jury bulletin for the current game time and the Act 4
scene 3 follow-up for 18 May at 23:00:16. The next replay tick held
21:00:19, the first eligible second after the world cursor at 21:00:18.
`Run_Act4Scene11` at `0x08145ad0` dated the type-0 bulletin at dispatch,
used no draws and queued no successor.

`Run_Act4Scene14` at `0x08146120` removed Leader offer 138 and set the
resolution flag. Faith returned to 1.2. The delivery account and file
stayed in place. One draw queued the Act 4 scene 5 bulletin for
17 May at 20:00:16. The Act 4 scene 3 deadline remained queued.
Callbacks, ordered boards and queues matched on all four ticks.
Fresh standalone processes reopened the version and offer states,
bulletin, delivery contents and deadlines.

###### Independent Linux Leader bulletin and Infiltration offer at seed 123456

The pinned Linux replay reconstructed the twenty-five accepted ticks.
Standalone reopened the Leader-expiry save at draw 113,180 and saved
each subsequent checkpoint for fresh readback.

| Held game time in 2010 | Dispatch | Callbacks | Ending draw | Ending cursor | Offers | Pending events |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 17 May 20:00:17 | Act 4 scene 5 | 11 | 113,940 | 1,761,514,695 | 18 | 11 |
| 18 May 00:00:01 | Ordinary expiry | 11 | 114,799 | 1,334,382,289 | 16 | 11 |
| 18 May 23:00:17 | Act 4 scene 3 | 11 | 115,823 | 3,151,903,574 | 17 | 12 |

`Run_Act4Scene5` at `0x08145d10` published one type-0 bulletin about
the arrest of ARC's chief at dispatch. It used no draws and scheduled
no successor. The next ordinary expiry callback retired four log
pairs, two offers and the April warning bulletin. The warning mail
and its grants survived the callback and fresh standalone readback.

`Run_Act4Scene3` at `0x0814aa20` issued the unaligned Infiltration
offer. Both runs matched objective 3, the offer terms, both delivery
links and the new security-level-3 account. The nine 10 Gq fragments
with encryption level 5 started at slots 48, 58, 68, 78, 88, 98, 108,
118 and 128 of the 139-slot ARC LAN bank. Standalone checked that the
scene preserved the existing files and their placements. Six draws
queued Act 4 scene 9 for 23 May at 00:00:17 and offer expiry for
25 May at 23:00:17. Callback entries, boards and queues matched at
all three checkpoints.

###### Independent Linux ShinyHammer bulletin at seed 123456

The pinned Linux replay reconstructed the twenty-eight accepted ticks.
Standalone resumed the Infiltration offer save at draw 115,823.
The next three two-pass updates matched callback entries, ordered
boards and pending queues. Fresh standalone processes reopened each
checkpoint.

| Held game time in 2010 | Dispatch | Callbacks | Ending draw | Ending cursor | Offers | Pending events |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 22 May 01:01:02 | Recent activity check | 11 | 116,656 | 1,935,899,695 | 17 | 12 |
| 23 May 00:00:18 | Act 4 scene 9 | 11 | 117,426 | 1,612,072,785 | 18 | 12 |
| 23 May 01:00:19 | Act 4 scene 12 | 9 | 118,388 | 969,081,640 | 19 | 12 |

The type-5 activity check at `0x0816c330` visited 408 computers and
changed no counters. It used no draws and set the next deadline to
1 June at 01:01:01.

`Run_Act4Scene9` at `0x0814a3e0` used two draws and changed Faith
from 1.2 to approximately 0.2. Revelation stayed at 3.0. The scene
queued the ShinyHammer bulletin for 23 May at 01:00:18 and the Act 5
warning for 3 June at 01:00:18. Scene 12 at `0x08145a10` published
the dated type-0 bulletin without a draw or a successor. The
Infiltration offer, new account and nine fragments survived in the
same slots, and the offer stayed due to expire on 25 May at 23:00:17.

###### Independent Linux Act 4 ending at seed 123456

The pinned Linux replay reconstructed the thirty-one accepted ticks.
Standalone reopened the ShinyHammer bulletin at draw 118,388 and
ran four more two-pass updates. Callback entries, ordered boards and
pending queues matched. Fresh processes reopened each standalone save.

| Held game time in 2010 | Dispatch | Callbacks | Ending draw | Ending cursor | Offers | Pending events |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 24 May 00:00:01 | Loan interest | 11 | 119,172 | 947,865,520 | 21 | 11 |
| 25 May 00:00:01 | Ordinary expiry | 10 | 119,934 | 1,032,162,197 | 21 | 12 |
| 25 May 23:00:18 | Act 4 scene 15 | 9 | 120,779 | 497,552,619 | 20 | 12 |
| 26 May 02:00:19 | Act 4 scene 6 | 10 | 121,606 | 2,382,031,502 | 21 | 10 |

The type-9 loan callback at `0x0816c590` charged 101 credits to
principal, increasing it from 3,050 to 3,151, with cash at 2,400.
The dated interest notice carried the account reference, charge and
new principal. The callback took no draws and scheduled the next
charge for 24 June at 00:00:00. The ordinary expiry on 25 May
removed two news rows and sixteen log rows. The Infiltration offer
survived that pass.

`Run_Act4Scene15` at `0x08146010` retired the Infiltration offer
and raised Faith to 2.2. The delivery account and all nine fragments
retained their placements. One draw set the bulletin deadline for
26 May at 02:00:18. Scene 6 at `0x08145c50` published the dated
type-0 bulletin without a draw or a successor. The final reopened
save retained the Act 5 deadline.

###### Independent Linux June callbacks and Act 5 warning at seed 123456

The pinned Linux replay reconstructed the thirty-five accepted ticks.
Standalone resumed the Infiltration bulletin save. The four updates
matched callback entries, ordered boards and pending queues, and the
standalone saves reopened in fresh processes.

| Held game time in 2010 | Dispatch | Callbacks | Ending draw | Ending cursor | Offers | Pending events |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 1 June 00:00:01 | Monthly company growth | 10 | 125,558 | 2,673,916,961 | 21 | 11 |
| 1 June 01:01:02 | Membership fee and activity check | 12 | 126,238 | 1,751,682,568 | 21 | 11 |
| 2 June 00:00:01 | Ordinary expiry | 11 | 126,977 | 2,273,236,595 | 20 | 11 |
| 3 June 01:00:19 | Act 5 scene 1 | 10 | 128,025 | 3,153,993,967 | 20 | 11 |

Monthly growth at `0x0816d050` used 3,072 draws. Size, growth,
stock month and twelve prices matched before and after for all
128 companies. The successor was 1 July at 00:00:00.

At the shared 1 June 01:01:01 deadline the membership fee at
`0x0816ba40` ran before the activity check at `0x0816c330`.
The fee reduced cash from 2,400 to 2,100 and kept the 3,151-credit
loan. The activity check visited 410 computers and matched the
nineteen changed counter rows. Neither callback drew. The next
fee was 1 July and the next activity check was 8 June, both
at 01:01:01.

Ordinary expiry at `0x0816ca70` retired one board offer,
six news rows and four log rows. The Infiltration account and
nine fragments survived. The pending warning date was unchanged.

`Run_Act5Scene1` at `0x08145e90` published the dated type-0
Revelation warning and used one draw to queue the launch for
3 June at 03:00:19. The unaligned faction and versions, Faith
2.2 and Revelation 3.0, survived the update and reopen.

###### Independent Linux unaligned ending at seed 123456

The pinned Linux replay reconstructed the thirty-nine accepted ticks.
Standalone resumed from the Act 5 warning. The five subsequent
two-pass updates matched callback entries, ordered boards and pending
queues. Fresh standalone processes reopened each checkpoint.

| Held game time in 2010 | Scene | Callbacks | Ending draw | Ending cursor | Offers | Pending events |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 3 June 03:00:20 | 5/2 | 9 | 128,893 | 1,622,986,892 | 20 | 11 |
| 3 June 03:00:23 | 5/4 | 9 | 129,739 | 3,771,855,257 | 21 | 10 |
| 5 June 13:00:24 | 6/1 | 10 | 130,467 | 2,765,239,122 | 22 | 11 |
| 12 June 23:00:25 | 6/2 | 13 | 131,369 | 4,100,140,514 | 22 | 11 |
| 17 June 05:00:26 | 6/3 | 13 | 132,058 | 559,202,645 | 21 | 10 |

`Run_Act5Scene2` at `0x0814d700` checked objectives 1, 2, 3,
6, 7 and 8. The unaligned branch used one draw with bound two
and queued the damage report at the held clock. Scene 4 at
`0x08149440` ran on the next eligible update, published the dated
type-0 report and used one draw with bound twelve to schedule
the first investigation report.

Act 6 scenes 1, 2 and 3 at `0x081492b0`, `0x08149120` and
`0x08145950` published the statement, convictions and retrospective
reports in that order. The first two each used one draw with
bound twelve. The final report used no draws and left only ten
ordinary events queued. The terminal save reopened with all four
ending reports. Faith stayed at 2.2, Revelation at 3.0, and the
world kept one recorded launch attempt, zero tracked infections
and all nine Infiltration fragments in their original slots.

Across the 44 ticks, 473 callback entries matched by kind, deadline,
order, entry cursor and payload. The native harness ran the pinned
Linux executable in Ghidra and modeled its scheduler and containers.
It retained the offer description for the native removal lookup and
used the truncating x87 operand result at the loan store. Standalone
resumed from its saved production Linux RNG state at each new held
clock.

###### Seeded Linux registered ticks through Act 1 scene 3

The mounted replay retained the scene 2 world and scheduler at draw
89,301. Standalone reopened that checkpoint in a new process and ran
two `GameSession::updateWorld` ticks. Retail ran the compiled computer
pass and two scheduler passes at the same held times.

| Held game time in 2010 | Starting draw | Ending draw | Ending board offers |
| --- | ---: | ---: | ---: |
| 25 March 08:00:04 | 89,301 | 89,850 | 27 |
| 29 March 17:00:02 | 89,850 | 90,676 | 26 |

All 17 callbacks matched by kind, deadline, entry cursor and recipient for
NPC attempts. `Run_Act1Scene3` at `0x0814a050` entered at draw 90,615.
Both runs used the saved runner-up Paul Pidgeon and his alias Fluf for
the bulletin. One draw scheduled Act 1 scene 4 for 2 April at 02:00:02.
The subsequent financial-offer callback used the mounted bank account
index, which includes the account inserted at Player registration.

Both ordered boards matched at the end of each tick. The final 11 queued
events matched in order, including the scene 4 payload and deadline. Both
ended at portable cursor 1,458,182,666. The standalone state reopened in a
fresh process with the same queue, board, campaign roles and cursor.

###### Seeded Linux April notifications and Act 1 scene 4

The mounted seed-7 replay continued at draw 90,676. Standalone reopened
the scene 3 save and ran `GameSession::updateWorld` at 02:00:03 on 2 April
2010. Retail retained the same world and ran the compiled computer pass
and two scheduler passes with the clock held at that time.

All 14 callbacks matched by kind, deadline, entry cursor and recipient for
NPC attempts. Company growth consumed 3,072 draws. At draw 94,394, the
membership fee and recent-hack callbacks ran in that order with the same
stored deadline of 1 April at 01:01:01. Neither advanced the RNG. The
retail replay passed the bank address and account number to the native
lookup in `Person::ChangeBalance` at `0x08164610`. Both debited the
registered Player's account from 3,000 to 2,700 credits. The membership
successor was 1 May at 01:01:01.

`Run_Act1Scene4` at `0x0814c7c0` also entered at draw 94,394. Both runs
added the response bulletin and wrote three ARC mainframe logs in source
order. The source addresses were `254.489.287.769`, `212.83.62.874` and
`53.619.349.663`. Each entry had type 1, a single-space owner, zero suspicion
and the actual dispatch time. The native log writes and standalone paired
entries represent the engine, sample and notes records in that order.
The scene used four draws and queued Act 1 scene 5 for 9 April at 07:00:03.

The tick ended at draw 94,445 and portable cursor 1,018,359,411. Both
retained the same 26 offers and eleven pending events in order. A fresh
standalone process reopened the published save with the same queue, the
2,700-credit balance, the original fee receipt and all three matching
visible/original ARC log pairs.

###### Seeded Linux April offer expiry

The mounted seed-7 replay continued from draw 94,445 at 07:00:04 on
9 April 2010. The first eight callbacks matched by kind, deadline, entry
cursor and recipient where applicable, through the entry to Act 1
scene 5. The offer-expiry callback ran at draw 95,020 with the stored
deadline of 6 April at midnight.

The compiled type-8 callback at `0x0816ca70` used
`Computer::ManageOldLogs` at `0x0810a9e0`. The retail replay observed
570 visible rows more than 40 game days old and their 570 originals
being removed. The standalone expiry probe matched all 1,140 removals
by computer, bank, slot and log type. Both boards lost four expired
offers and queued the next expiry for 13 April at midnight. Expiry used
no draws. The following recent-hack check and scene 5 entered at the
same portable cursor, 389,189,454.

###### Seeded Linux registered tick through Act 1 scene 5

`Run_Act1Scene5` at `0x0814bfd0` used the retained lead Tom Clark and
connected from his home through four relays to ARC. Both runs matched
the seven route records and the separate ARC copy log. At relay
`259.173.766.893`, the visible record became a type-1 entry from
`158.286.776.485` while the original kept the lead's type-5 entry.
The end-of-tick comparison checked both copies of all eight records,
including suspicion 2 on the ARC connection.

The home bank grew from zero to five units and stored the type-1
manifest with size three, encryption five, compression zero and
binary32 version 0.7. The retail replay observed the two mail rows
and their View and Cancel controls being added to the home dialog.
Standalone retained both rows as pending. The scene set the lead's
status to 2 and published one bulletin naming DanTheMan. Ten draws
advanced the cursor to 2,467,391,884 and queued scene 7 for 14 April
2010 at 14:00:04.

All 13 callback entries matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 95,245 and portable
cursor 4,164,975,998 with the same 22 ordered offers, 13 news items and
eleven pending events. A fresh standalone process reopened the board,
queue, campaign roles, manifest, mail and both sides of each log. The
retail side ran the pinned Linux game code in Ghidra on macOS with the
mounted seed-7 stream and storage adapters. Mail coverage here is
limited to retail widget construction and standalone save readback.

###### Seeded Linux registered tick through Act 1 scene 7

The mounted seed-7 replay resumed from draw 95,245 and held the clock
at 14:00:05 on 14 April 2010, one second beyond the stored warning
deadline. `Run_Act1Scene7` at `0x0814bb70` entered at draw 95,972.
Agent DanTheMan sent one warning to the Player. The retail inbox held
one ARC mainframe link and one code derived from the lead's alias. Both
grants reached the Player's remembered lists, and the attached and
remembered code agreed. Standalone retained the corresponding link,
alias-derived code and sender in its warning and remembered grants.

The retail replay skipped the Links-screen refresh after storing the
link. It observed the removal of the warning row and its View and
Cancel controls from the home dialog while the first row and its
controls remained. Standalone kept row 1 pending and row 2 sent.
Both used one draw to schedule scene 8 for 15 April at 00:00:05,
without adding a news item during scene 7.

All 12 callback entries matched by kind, deadline, entry cursor and
recipient where applicable. Both retired the same aged log pair.
The tick ended at draw 96,222 and portable cursor 3,888,168,640 with
the same 22 ordered offers, 13 news items and eleven pending events.
A fresh standalone process reopened the warning, both grants, mail
rows, board and queue.

###### Seeded Linux registered tick through Act 1 scene 8

Both runs advanced the matched scene 7 world from draw 96,222 and
held the clock at 00:00:06 on 15 April 2010. `Run_Act1Scene8` at
`0x08149e50` entered at draw 96,776 and published the formal warning
bulletin dated at dispatch. The news count rose from 13 to 14.
One draw advanced the cursor to 1,842,568,269 and queued Act 2 scene 1
for 18 April at 10:00:06.

The earlier warning remained in the Player inbox with its ARC link
and code, and both grants remained in the Player's remembered state.
The first home mail row was still pending and the warning row sent
in the reopened standalone save. The retail replay still held the
first row's controls and the warning row remained absent.

All eleven callback entries matched by kind, deadline, entry cursor
and recipient where applicable. The tick ended at draw 96,878 and
portable cursor 2,103,511,912 with the same 21 ordered offers and
eleven pending events. A fresh standalone process reopened the
bulletin, earlier warning and grants, board and queue.

###### Seeded Linux registered tick through Act 2 scene 1

Both runs held the scene 8 world at 10:00:07 on 18 April 2010.
`Run_Act2Scene1` at `0x0814b4e0` entered at draw 97,694. It
replaced Tom Clark's home at the same address with a single notice
page. The replacement was non-targetable, with computer type 16,
trace speed 0 and trace action 1. The file, log and record banks
were empty, and neither of the old home mail rows remained.

The Player had no gateway manifest, had not visited ARC and had
left the warning enabled. Closure sent no new mail and left the
earlier warning, its grants and the bulletin in place. Standalone
also verified the unchanged home name, map position and gateway
files. The scene set Revelation to 1.0 and used one draw to
schedule Act 2 scene 2 for 25 April at 18:00:07.

All 12 callback entries matched by kind, deadline, entry cursor
and recipient where applicable. The tick ended at draw 97,895 and
portable cursor 3,152,284,829 with the same 21 ordered offers,
14 news items and eleven pending events. A fresh standalone
process reopened the closed home, warning, grants, version, board
and queue. The retail probe checked the stored replacement page.

###### Seeded Linux registered tick through Act 2 scene 2

Both runs advanced the reopened home-closure checkpoint from draw
97,895 and held the game clock at 18:00:08 on 25 April 2010. The
offer-expiry callback matched six retired log pairs, the dates of
ten expired news items and the removal of thirteen offers.

The unaligned launch at `Run_Act2Scene2` (`0x0814ded0`) entered at
draw 98,543. It stopped Arunmor Internal Services at `340.580.37.960`,
set its Revelation version to 1.0 and recorded the dispatch date.
Both runs cleared the eleven files in its 97-unit bank, marked it
formatted, emptied the logs and tracked the site once. The first
attempt published one linked type-6 bulletin and set Faith to 0.2.
One draw scheduled Act 3 scene 1 for 19:00:08 on the same day.

The later security reset restored the site's running state, cleared
its Revelation version and format flag and removed the tracking entry.
Standalone sampled the site immediately before and after that callback.
Both end-of-tick states kept the launch timestamp and the empty banks,
along with the linked bulletin, attempt count and Faith version.

All 14 callback entries matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 98,826 and portable
cursor 809,567,127, with the same eight ordered offers, five news items
and eleven pending events. Fresh standalone readback retained the
recovered site, launch bulletin, closed home and earlier warning grants.

###### Seeded Linux registered tick through Act 3 scene 1

Both runs held the recovered launch checkpoint at 19:00:09 on
25 April 2010. `Run_Act3Scene1` at `0x08149be0` entered at draw
99,450 and called `PlayerFailsSpecialMission(5)`. The Player's one
active assignment did not match objective 5 and survived the check.
Standalone also checked the unchanged account, progress, messages
and remembered grants at the scene boundary.

The unaligned scene published one type-0 Arunmor incident bulletin dated
at dispatch and delivered no new mail. One draw scheduled Act 3
scene 2 for 26 April at 20:00:09. The earlier warning, grants, launch
bulletin, recovered site and closed home stayed in the world.

All eleven callback entries matched by kind, deadline, entry cursor
and recipient where applicable. The tick ended at draw 99,747 and
portable cursor 1,618,249,392 with nine ordered offers, eight news items
and eleven pending events. A fresh standalone process reopened the
bulletin, retained assignment, earlier campaign state and queue.

###### Seeded Linux registered tick through Act 3 scene 2

Both runs held the incident checkpoint at 20:00:10 on 26 April 2010.
`Run_Act3Scene2` at `0x0814b140` entered at draw 100,369. The
research and service bulletins used that dispatch time. The stored
news list placed the service bulletin immediately ahead of the
research bulletin.

The retail replay installed option 5 on the retained Uplink Internal
Services menu at `128.185.0.8`. It opened report slot 3 at access level
10. The slot used screen type `0x19` and returned to page 1. Standalone
reopened one report with ordered Faith and Revelation rows and the
unchanged live values 0.2 and 1.0. The local `help-page-contract`
separately exercised report access, row display and the return to the
authenticated menu.

One draw scheduled Act 3 scene 3 for 28 April at 23:00:10. All eleven
callback entries matched by kind, deadline, entry cursor and recipient
where applicable. The tick ended at draw 100,621 and portable cursor
2,054,795,272 with the same nine ordered offers, eleven news items and
eleven pending events. A fresh standalone process reopened the report,
both new bulletins and the earlier campaign state.

###### Seeded Linux registered tick through Act 3 scene 3

Both runs held the version report checkpoint at 23:00:11 on 28 April
2010. `Run_Act3Scene3` at `0x08149980` entered at draw 101,279 with
faction 0. It published one type-0 Arunmor research bulletin dated at
that dispatch. The retail article advertised the 25,000c reward for
another 48 hours and announced the federal investigation. Standalone
selected `plot.arunmor-findings.open-details` for the same branch.

The scene used one draw to schedule Act 3 scene 4 for 1 May at 06:00:11.
The eleven callback entries matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 101,356 and portable
cursor 844,283,672 with thirteen ordered offers, thirteen news items and
ten pending events. Both traces agreed on log and news retirement. A
fresh standalone process reopened the findings bulletin, the earlier
version report and both of its bulletins, the prior campaign state and
the investigation deadline.

###### Seeded Linux registered tick through Act 3 scene 4

Both runs held the findings checkpoint at 06:00:12 on 1 May 2010.
`Run_Act3Scene4` at `0x08149760` entered at draw 104,974 after the
monthly callbacks. It published one type-0 bulletin about the federal
investigation, dated at dispatch. The retail bulletin read Tom Clark
from the plot's saved Person name at `+0x8c`. Standalone reopened
`plot.arc-investigation.named-details` with `person = Tom Clark`.
The earlier inquiry had used the separate Agent handle, DanTheMan.

One draw scheduled Act 4 scene 1 for 3 May at 09:00:12. The thirteen
callback entries matched by kind, deadline, entry cursor and recipient
where applicable. The tick ended at draw 105,192 and portable cursor
968,373,724 with thirteen ordered offers, fifteen news items and ten
pending events. A fresh standalone process reopened with the federal
bulletin, earlier findings and version report, and the Act 4 deadline.

###### Seeded Linux registered tick through Act 4 scene 1

Both runs held the federal bulletin checkpoint at 09:00:13 on 3 May
2010. `Run_Act4Scene1` at `0x0814aee0` entered at draw 105,764 with
faction 0. The factory at `0x08148b50` added one Tracer offer to the
board with objective 1, difficulty 10, payment 10,000, Contact ceiling
11,000, visibility rank 10 and acceptance rank 99. Both runs linked
ARC Internal Services first and the new Arunmor File Server second.
They agreed on the generated account, its security level 3, its sole
mission code, and the type-2, 3 Gq RevelationTracer 1.0 file. The
scene left the Player's assignments and grants alone.

The scene consumed 14 draws. It scheduled the offer expiry for 10 May
at 10:00:13 and then the Act 4 scene 7 follow-up for 7 May at 09:00:13.
The queue stored the earlier deadline first. All ten callbacks matched
by kind, deadline, entry cursor and recipient where applicable. The
tick ended at draw 105,863 and portable cursor 1,012,711,690 with
fifteen ordered offers, fifteen news items and eleven pending events.
A fresh standalone process reopened the unaccepted offer, delivery
account and file, both deadlines and the earlier campaign reports.

###### Seeded Linux May offer expiry

Both runs held the clock at 00:00:01 on 4 May 2010 after the Tracer
checkpoint. Type 8, `NotificationEvent::ExpireOldStuff` at `0x0816ca70`,
entered at draw 106,479. The two traces retired the same twenty log rows and
two news items. The callback consumed no draws and removed zero offers.
It kept the board's order and advanced ordinary expiry to 11 May at
00:00:00, seven days after its previous deadline. The younger Tracer
offer and both Act 4 deadlines stayed in place.

The ten callback entries matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 106,593 and portable
cursor 294,900,278 with fifteen ordered offers, thirteen news items and
twelve pending events. A fresh standalone process reopened the remaining
board and news, including the unaccepted Tracer offer, delivery account
and file, and the 7 May campaign deadline.

###### Seeded Linux registered tick through Act 4 scene 7

Both runs held the clock at 09:00:14 on 7 May 2010 after the May expiry
checkpoint. An NPC attempt ran before the plot callback. The retail
adapter reconstructed the name index from the recorded registrations
and restored company fields for the compiled selection at `0x0815a0d0`.
`Run_Act4Scene7` at `0x0814a820` entered at draw 107,417 with faction 0.
The scene set the Darwin resolution flag and raised Revelation from 1.0
to 3.0. Faith remained at 0.2. Both runs kept the Tracer offer and its
10 May expiry. The standalone save retained the version report and the
scene made no new Player assignment or grant.

The two draws scheduled the Digital Life bulletin for 7 May at 11:00:14
and Act 4 scene 2 for 11 May at 19:00:14. All eleven callbacks matched
by kind, deadline, entry cursor and recipient where applicable. The tick
ended at draw 107,466 and portable cursor 847,411,778 with sixteen
ordered offers, fourteen news items and thirteen pending events. A fresh
standalone process reopened the resolution flag, program versions, Tracer
offer and both new deadlines.

###### Seeded Linux registered tick through Act 4 scene 10

Both runs held the clock at 11:00:15 on 7 May 2010 after the Darwin
resolution. `Run_Act4Scene10` at `0x08145b90` entered at draw 108,099.
It published one type-0 bulletin about the theft of Digital Life
research from Darwin Research Associates. The article used the dispatch
time. The scene drew nothing and scheduled no successor. Faith stayed
at 0.2, Revelation at 3.0, and the Tracer offer stayed on the board
with its original expiry deadline.

The ten callback entries matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 108,357 and portable
cursor 4,147,627,702 with seventeen ordered offers, fifteen news items
and twelve pending events. A fresh standalone process reopened the
bulletin, the Tracer offer and both pending Act 4 deadlines.

###### Seeded Linux registered tick through Act 4 scene 13

Both runs held the clock at 10:00:14 on 10 May 2010 after the Digital
Life bulletin. `Run_Act4Scene13` at `0x08146230` entered at draw 109,018.
`RemoveSpecialMission` at `0x08145250` matched the Tracer description in
the retail board and removed the same offer as the standalone objective
lookup. The scene set the Tracer resolution flag and raised Faith from
0.2 to 1.2. Revelation stayed at 3.0. Standalone preserved the Player's
balance, completion record, assignments and grants at the scene boundary.
Both runs retained the delivery account and program.

One draw scheduled the ARC intrusion bulletin for 10 May at 14:00:14.
The 11 May Act 4 scene 2 deadline remained queued. All twelve callbacks
matched by kind, deadline, entry cursor and recipient where applicable.
The tick ended at draw 109,169 and portable cursor 2,701,965,745 with
seventeen ordered offers, sixteen news items and twelve pending events.
A fresh standalone process reopened the board without the expired offer
and retained the updated version report, both deadlines and the earlier
Digital Life bulletin.

###### Seeded Linux registered tick through Act 4 scene 4

Both runs held the clock at 14:00:15 on 10 May 2010 after Tracer expiry.
`Run_Act4Scene4` at `0x08145dd0` entered at draw 109,744 and published
one type-0 bulletin about the intrusion at ARC Internal Services, dated
at dispatch. The scene drew nothing and scheduled no successor.
The Tracer offer stayed expired and the save retained the resolution flag
and program versions. Act 4 scene 2 remained queued for 11 May at 19:00:14.

All ten callbacks matched by kind, deadline, entry cursor and recipient
where applicable. The tick ended at draw 109,972 and portable cursor
3,101,273,639 with eighteen ordered offers, seventeen news items and
eleven pending events. A fresh standalone process reopened with the
intrusion and Digital Life bulletins, the retained delivery setup and the
Act 4 deadline.

###### Seeded Linux 11 May offer expiry

Both runs held the clock at 00:00:01 on 11 May 2010 after the ARC
intrusion bulletin. Type 8, `NotificationEvent::ExpireOldStuff` at
`0x0816ca70`, entered at draw 110,741. It retired the same seventy-four
log rows and one news item. It removed zero offers, consumed no draws
and rescheduled ordinary expiry for 18 May at 00:00:00. The pending
Act 4 scene 2 deadline stayed queued for 11 May at 19:00:14.

The ten callback entries matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 110,819 and portable
cursor 861,396,075 with twenty-one ordered offers, seventeen news items
and ten pending events. A fresh standalone process reopened with the
same board, the pending Leader dispatch and the earlier Tracer expiry
outcome.

###### Seeded Linux registered tick through Act 4 scene 2

Both runs held the clock at 19:00:15 on 11 May 2010 after the ordinary
expiry pass. `Run_Act4Scene2` at `0x0814ac80` entered at draw 111,624
with faction 0. The factory at `0x08148520` reused the Arunmor File
Server and added the Revelation 1.0 executable and a security-3
account alongside the Tracer delivery contents. The dispatch published
objective 2 at difficulty 10, with a 30,000-credit payment, 33,000-credit
Contact ceiling, visibility rank 10 and acceptance rank 99. Both runs recorded
the Arunmor Internal Services link first and the File Server second,
with the code for the File Server alone. No Player assignment or access
grant was published at issue.

Four draws supplied the login suffix. The next draw scheduled Leader
expiry for 18 May at 19:00:15 and the final draw scheduled Act 4 scene 8
for 15 May at 21:00:15. The queue stored the scene 8 deadline first.
All ten callbacks matched by kind, deadline, entry cursor and recipient
where applicable. The tick ended at draw 111,894 and portable cursor
1,611,941,175 with twenty-two ordered offers, seventeen news items and
twelve pending events. A fresh standalone process reopened the
unaccepted offer, both deliveries and both new deadlines.

###### Seeded Linux 15 May recent-hack check

Both runs held the clock at 01:01:02 on 15 May 2010 after issuing the
Leader offer. Type 5, `NotificationEvent::CheckRecentHackCount` at
`0x0816c330`, entered at draw 112,507. It visited 403 computers, changed
zero counter rows and consumed no draws. It rescheduled the check for
22 May at 01:01:01. The Leader offer and both pending Act 4 deadlines
stayed in place. An earlier NPC callback on the same tick queued Adam
Baly's arrest warning for 03:59:02 and arrest for 04:01:02. Both queues
retained the same subject, location and wrapped deadline.

The eleven callback entries matched by kind, deadline, entry cursor
and recipient where applicable. The tick ended at draw 112,636 and
portable cursor 659,221,379 with twenty-two ordered offers, seventeen
news items and fourteen pending events. A fresh standalone process
reopened with the Leader delivery and the pending Jury dispatch.

###### Seeded Linux registered tick through Act 4 scene 8

Both runs held the clock at 21:00:16 on 15 May 2010 after the recent-hack
check. The warning and arrest for Adam Baly ran before the plot callback.
The arrest published a type-2 bulletin with the same subject, computer
and dispatch date in both runs. `Run_Act4Scene8` at `0x0814a600` entered
at draw 113,275 with faction 0. The scene set the Jury resolution flag
and lowered Faith by 1.0. Both runs stored the same binary32 value just
above the 0.2 floor
and kept Revelation at 3.0. The Leader offer and its expiry remained
pending. The scene issued no Jury assignment or access grants to the
unaligned Player.

The two draws scheduled the arrest bulletin for 15 May at 23:00:16
and Act 4 scene 3 for 20 May at 06:00:16. All thirteen callbacks matched
by kind, deadline, entry cursor and recipient where applicable. The
tick ended at draw 113,343 and portable cursor 3,115,368,504 with
twenty-two ordered offers, twenty news items and thirteen pending events.
A fresh standalone process reopened the resolution and version report,
the Leader offer and its expiry, and both new deadlines.

###### Seeded Linux registered tick through Act 4 scene 11

Both runs held the clock at 23:00:17 on 15 May 2010 after the Jury
resolution. `Run_Act4Scene11` at `0x08145ad0` entered at draw 114,010
and published one type-0 bulletin about the arrest of Arunmor's
technical director. It used the dispatch date, drew nothing and
scheduled no successor. The Leader offer, its 18 May expiry and the
Act 4 scene 3 deadline stayed queued.

All eleven callback entries matched by kind, deadline, entry cursor
and recipient where applicable. The tick ended at draw 114,131 and
portable cursor 2,122,820,918 with twenty-two ordered offers,
twenty-two news items and twelve pending events. A fresh standalone
process reopened the bulletin, both remaining Act 4 deadlines and the
earlier campaign state.

###### Seeded Linux 18 May offer expiry

Both runs held the clock at 00:00:01 on 18 May 2010 after the Jury
bulletin. Type 8, `NotificationEvent::ExpireOldStuff` at `0x0816ca70`,
entered at draw 114,899. It retired the same eight log rows and the
formal warning bulletin dated 15 April at 00:00:06. The Player's
separate warning mail of 14 April and its installed grants survived.
The callback removed zero offers, consumed no draws and rescheduled
ordinary expiry for 25 May at 00:00:00.

All eleven callbacks matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 114,964 and
portable cursor 1,490,957,405 with twenty-three ordered offers,
twenty-one news items and twelve pending events. A fresh standalone
process reopened the Leader offer and its 18 May expiry alongside
the earlier warning mail and Jury bulletin.

###### Seeded Linux registered tick through Act 4 scene 14

Both runs held the clock at 19:00:16 on 18 May 2010 after ordinary
housekeeping. `Run_Act4Scene14` at `0x08146120` entered at draw 115,589.
The retail description lookup and the standalone objective lookup both
removed offer 140. The scene set the Leader resolution flag and raised
Faith by 1.0 to 1.2. Revelation stayed at 3.0. Standalone preserved the
Player's balance, completion record, assignments and grants at dispatch.
Both runs retained the delivery account and executable.

One draw scheduled Act 4 scene 5 for 18 May at 23:00:16. The Act 4
scene 3 deadline stayed queued for 20 May at 06:00:16. All eleven
callbacks matched by kind, deadline, entry cursor and recipient where
applicable. The tick ended at draw 115,830 and portable cursor
2,781,341,616 with twenty-two ordered offers, twenty-one news items and
twelve pending events. A fresh standalone process reopened with the
Leader offer expired, the updated version report, both deadlines and the
earlier Jury bulletin.

###### Seeded Linux registered tick through Act 4 scene 5

Both runs held the clock at 23:00:17 on 18 May 2010 after Leader
expiry. `Run_Act4Scene5` at `0x08145d10` entered at draw 116,505 and
published one type-0 bulletin about the arrest of ARC's chief. The
scene used the dispatch date, drew nothing and scheduled no successor.
The Leader offer stayed expired and the Act 4 scene 3 deadline remained
queued for 20 May at 06:00:16.

All ten callbacks matched by kind, deadline, entry cursor and recipient
where applicable. The tick ended at draw 116,790 and portable cursor
2,561,085,044 with twenty-three ordered offers, twenty-three news items
and eleven pending events. A fresh standalone process reopened with the
bulletin, the Leader expiry outcome and the next campaign deadline.

###### Seeded Linux registered tick through Act 4 scene 3

Both runs held the clock at 06:00:17 on 20 May 2010 after the Leader
arrest bulletin. `Run_Act4Scene3` at `0x0814aa20` entered at draw
117,528 with faction 0. The factory at `0x08147ce0` added a security-3
account to the existing Arunmor File Server and nine encrypted
Revelation fragments to the ARC LAN. Both runs matched every fragment
and its starting slot, from 59 through 139 in steps of ten, in a bank
with 153 slots. Each fragment was 10 Gq with encryption level 5.
Standalone kept the prior ARC files at their existing placements.

The board recorded one unaccepted offer for objective 3 with a
30,000-credit payment, 33,000-credit Contact ceiling, difficulty 10,
visibility rank 10 and acceptance rank 99. Both runs recorded the LAN
link first, the File Server link second and only the File Server code.
The scene used four draws for the account, one to schedule offer expiry
on 27 May at 07:00:17 and one to schedule Act 4 scene 9 on 24 May at
06:00:17. The Player received no assignment or access grant at issue.

All ten callbacks matched by kind, deadline, entry cursor and recipient
where applicable. The tick ended at draw 117,580 and portable cursor
2,294,243,645 with twenty-five ordered offers, twenty-three news items
and twelve pending events. A fresh standalone process reopened the
offer, the fragments, both deadlines and the earlier deliveries.

###### Seeded Linux 22 May recent-hack check

Both runs held the clock at 01:01:02 on 22 May 2010. The pending
type-5 notification entered `CheckRecentHackCount` at `0x0816c330`
at draw 118,207. Each run visited 404 computers, changed no counter
rows and consumed no draws in the callback. The callback scheduled
its next pass for 1 June at 01:01:01.

All eleven callbacks matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 118,310 and
portable cursor 2,856,390,712 with twenty-five ordered offers and
twelve pending events. The standalone save reopened with the
Infiltration offer, its nine fragments and both plot deadlines.

###### Seeded Linux registered loan interest

The Linux replay passed the Player's two-field account reference to
the retail bank lookup. Ghidra's FISTP emulation rounds to nearest, so
the probe read the live x87 operand and used the truncation mode set
by the retail handler at `0x0816c5ec` before resuming the native loan
write and notice delivery. At the 25 April tick the type-9 callback at
`0x0816c590` charged 50 credits on a 3,000-credit principal, appended an
interest notice and kept cash at 2,700. It scheduled 24 May at 00:00:00.

Both runs dispatched the next charge at 00:00:01 on 24 May. The loan
rose from 3,050 to 3,151 and the Player received a notice for 101 credits.
Cash stayed at 2,400. The callback consumed no draws and rescheduled from
its stored deadline to 24 June at 00:00:00. A fresh standalone process
reopened with the compounded loan, both notices and the next deadline.

###### Seeded Linux registered tick through Act 4 scene 9

The preceding [loan tick](#seeded-linux-registered-loan-interest)
matched all eleven callbacks, twenty-six ordered offers and fourteen
pending events.

At 06:00:18 on the same day, `Run_Act4Scene9` at `0x0814a3e0`
entered at draw 119,853. Both runs took the faction-0 branch, set the
Shiny Hammer resolution flag and reduced the displayed Faith version
from 1.2 to 0.2. Revelation stayed at 3.0. The scene used two draws
and queued the bulletin at 06:00:18 that day and Act 5 scene 1 at
15:00:18 on 4 June. The bulletin stayed pending at equality. The
standalone scene left assignments, access grants and mail intact.

All thirteen callbacks matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 120,086 and
portable cursor 1,113,849,796 with twenty-six ordered offers and
thirteen pending events. A fresh standalone process reopened with the
resolution, both successors, the Infiltration offer and its original
expiry deadline.

###### Seeded Linux registered tick through Act 4 scene 12

The Shiny Hammer bulletin was queued for 06:00:18 on 24 May 2010,
the time of the preceding tick. The next eligible world update was at
06:00:21, after the world gate at 06:00:20. `Run_Act4Scene12` at
`0x08145a10` entered at draw 120,738 and published one type-0 story
about the disruption at Arunmor. The bulletin used the dispatch date,
consumed no draws and scheduled no successor. The Infiltration offer,
its expiry and the Act 5 deadline survived.

All ten callbacks matched by kind, deadline, entry cursor and recipient
where applicable. The tick ended at draw 120,989 and portable cursor
477,644,072 with twenty-seven ordered offers and eleven pending events.
A fresh standalone process reopened with the bulletin and both campaign
deadlines.

###### Seeded Linux 25 May offer expiry

Both runs held the clock at 00:00:01 on 25 May 2010 after the Shiny
Hammer bulletin. Type 8, `NotificationEvent::ExpireOldStuff` at
`0x0816ca70`, entered at draw 121,561. It removed aged offer 107
and fourteen log rows, retired no news and used no draws. The next
ordinary expiry was 2 June at 00:00:00. Infiltration remained on the
board with its original deadline.

All nine callbacks matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 121,675 and portable
cursor 3,748,512,311 with twenty-six ordered offers and twelve pending
events. A fresh standalone process reopened with the Infiltration
offer, the Shiny Hammer bulletin and both campaign deadlines.

###### Seeded Linux registered tick through Act 4 scene 15

Both runs held the clock at 07:00:18 on 27 May 2010.
`Run_Act4Scene15` at `0x08146010` entered at draw 122,460 and
removed unaccepted objective 3. Both runs set its resolution flag,
raised Faith from 0.2 to 2.2 and kept Revelation at 3.0. One draw
queued Act 4 scene 6 for 07:00:18 on the same day. The Act 5 deadline
survived. The existing File Server account and all nine research
fragments stayed in place. Standalone kept the Player's assignments
and grants intact.

All eleven callbacks matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 122,562 and
portable cursor 3,178,928,257 with twenty-five ordered offers and
twelve pending events. A fresh standalone process reopened with
the resolved objective, the delivery data and both remaining plot
deadlines.

###### Seeded Linux registered tick through Act 4 scene 6

Both runs held the world clock at 07:00:21 on 27 May 2010, the first
eligible update after Infiltration expiry. `Run_Act4Scene6` at
`0x08145c50` entered at draw 123,290 and published one type-0 article
about ARC's central mainframe. The dispatch supplied the article date.
The callback used no draws and added no successor. Act 5 scene 1
remained queued for 4 June at 15:00:18.

All nine callbacks matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 123,535 and portable
cursor 529,913,494 with twenty-five ordered offers and eleven pending
events. A fresh standalone process reopened with the bulletin, both
versions, the nine fragments and the Act 5 deadline.

###### Seeded Linux 1 June company growth

Both runs held the world clock at 00:00:01 on 1 June 2010. Type 1,
`NotificationEvent::ApplyMonthlyGrowth` at `0x0816d050`, entered
at draw 124,318. The size, growth rate, stock month and twelve price
slots matched for all 128 companies before and after the callback.
The callback used 3,072 draws and inserted its successor for 1 July
at 00:00:00. The membership and recent-hack checks were still pending
at their shared 01:01:01 deadline on 1 June.

All eleven callbacks matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 127,511 and portable
cursor 2,354,627,439 with twenty-five ordered offers and eleven pending
events. A fresh standalone process reopened with the same world and queue.

###### Seeded Linux 1 June membership and counter checks

Both runs held the clock at 01:01:02 on 1 June 2010. At draw
128,116, the scheduler dispatched `PayUplinkMonthlyFee` at `0x0816ba40`
before `CheckRecentHackCount` at `0x0816c330`. Both notifications
had the same stored deadline of 01:01:01. The fee reduced Player cash
from 2,400 to 2,100. Standalone appended the membership notice and
kept the loan balance. The next fee was 1 July at 01:01:01.

The counter callback visited 406 computers and matched all nineteen
changed rows. It advanced its deadline to 8 June at 01:01:01.
Neither callback used a draw. All twelve callback entries matched by
kind, deadline, entry cursor and recipient where applicable. The tick
ended at draw 128,423 and portable cursor 99,212,174 with twenty-six
ordered offers and eleven pending events. The standalone save reopened
with both successors, the membership debit and the Act 5 deadline.

###### Seeded Linux 2 June offer expiry

Both runs held the clock at 00:00:01 on 2 June 2010. Type 8,
`NotificationEvent::ExpireOldStuff` at `0x0816ca70`, entered at draw
129,198. It removed three aged offers, eleven news items and four log
rows without consuming a draw. The Act 5 warning stayed queued for
4 June, and ordinary expiry moved to 9 June at 00:00:00.

All ten callbacks matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 129,461 and portable
cursor 2,705,843,710 with twenty-three ordered offers and eleven
pending events. The standalone save reopened with the Infiltration
outcome and pending Act 5 warning.

###### Seeded Linux registered tick through Act 5 scene 1

Both runs held the clock at 15:00:19 on 4 June 2010.
`Run_Act5Scene1` at `0x08145e90` entered at draw 130,113 and
published a type-0 warning about Revelation. It drew once with a
bound of six and queued scene 5/2 for 16:00:19. Revelation stayed
at 3.0 and Faith at 2.2. The Infiltration resolution and delivery
files survived the update.

All eleven callbacks matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 130,160 and portable
cursor 4,079,818,078 with twenty-three ordered offers and eleven
pending events. A fresh standalone process reopened with the warning
and the launch deadline.

###### Seeded Linux registered tick through Act 5 scene 2

Both runs held the clock at 16:00:20 on 4 June 2010.
`Run_Act5Scene2` at `0x0814d700` entered at draw 131,016.
The retail scene checked objectives 1, 2, 3, 6, 7 and 8 for
assignment retirement, in that order. The unaligned branch used
one draw with a bound of two and scheduled its damage report for
17:00:20. The versions, one recorded launch attempt and the empty
infection list were unchanged.

All nine callbacks matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 131,277 and portable
cursor 3,794,605,000 with twenty-four ordered offers and eleven pending
events. A fresh standalone process reopened with the same damage-report
deadline.

###### Seeded Linux registered tick through Act 5 scene 4

Both runs held the clock at 17:00:21 on 4 June 2010.
`Run_Act5Scene4` at `0x08149440` entered at draw 131,903
and published the type-0 damage report. It drew once with a
bound of twelve and scheduled the first investigation report
for 6 June at 17:00:21.

All nine callbacks matched by kind, deadline, entry cursor and
recipient where applicable. The tick ended at draw 132,075 and
portable cursor 72,600,539 with twenty-five ordered offers and
eleven pending events. The standalone save reopened with the
damage report, the earlier warning and the Act 6 deadline.

###### Seeded Linux registered ticks through Act 6

The pinned Linux callbacks `Run_Act6Scene1` at `0x081492b0`,
`Run_Act6Scene2` at `0x08149120` and `Run_Act6Scene3` at
`0x08145950` published their type-0 articles in the same order as
standalone. The first two scenes used one draw each with bound
twelve to schedule the following report. The final scene consumed
no draws and queued no successor.

| Scene | Dispatch time in 2010 | Callback entry draw | Matching callbacks in tick |
| --- | --- | ---: | ---: |
| 6/1 | 6 June 17:00:22 | 132,718 | 11 |
| 6/2 | 13 June 17:00:23 | 133,733 | 13 |
| 6/3 | 17 June 23:00:24 | 134,396 | 13 |

The final tick ended at draw 134,497 and portable cursor 674,010,647
with twenty-four ordered offers and ten ordinary deadlines. Both
runs kept Faith 2.2, Revelation 3.0, one recorded launch attempt,
zero tracked infections and the nine Infiltration fragments in their
original slots. A separate standalone process reopened each checkpoint.
The terminal readback had no pending plot event and retained the
damage, statement, convictions and retrospective reports.

The [production Linux stream](#resuming-the-production-linux-stream-from-the-game-save)
continued the same seed-7 opening through Act 6 scene 3. The replay used
the recorded game clocks and the bundled pack. Across 46 world updates,
493 callback entries matched the native trace by kind, date, order, draw
position and payload. The published board matched in order after every
tick. Fresh processes resumed at the inquiry and Act 5 warning from the
standalone save. The final save reopened at draw 134,497, with the four
reports, 24 offers and ten remaining deadlines.

###### Comparing the mounted resource sets

A local macOS probe at `6ed00147` used the bundled rules and portable
seeds 7 and 123456 with both GOG resource sets. It used the shipped two-pass
scheduler, registered after menu sweep 7, and made the first save after
sweep 9. The probe counted draws using the bundled recurrence and checked
the first 24 results and the four packed mask bytes independently. Both
mounts produced the same mask for each seed. Each of the four sessions
reopened with the same world and consumed no draw on restore.

| Seed | Mounted resources | Warm-up return draw | Before registration | First-save draw | LANs / nodes / wires | Pending events |
| ---: | --- | ---: | ---: | ---: | --- | ---: |
| 7 | macOS | 86,789 | 90,711 | 91,835 | 42 / 583 / 547 | 11 |
| 7 | Windows/Linux | 88,525 | 92,553 | 93,683 | 44 / 599 / 565 | 10 |
| 123456 | macOS | 86,863 | 90,904 | 92,105 | 42 / 509 / 469 | 10 |
| 123456 | Windows/Linux | 87,138 | 91,220 | 92,372 | 44 / 546 / 504 | 15 |

The Windows/Linux saves add Sample Company's generated LAN and the
authored Sample Local Area Network from `data/lans/sample.txt`.
The pinned Linux x86 `WorldGenerator::GenerateAll` at `0x08162650` calls
`GenerateRandomWorld` at `0x0815abb0` and then enters `LoadDynamics` at
`0x081556e0`, which dispatches matching members to `LoadLAN` at
`0x0812da90`. The [archive inventory](ordinary-missions.md#stock-creation-and-profile-loading)
identifies the stock LAN member and the absence of a corresponding member
from the macOS mount.

A private Windows/Linux mount shadowed only `data/lans/sample.txt` with a
malformed loose definition that startup skipped. For each seed, all
recorded checkpoints, including the full pending scheduler order, then
matched the macOS-resource run. Both first-save files matched byte for
byte. This isolates the mounted LAN contribution for these seeds while
keeping both sets of archives intact. The [independent Linux replay](#independent-linux-opening-at-seed-123456)
compares the mounted Linux construction and warm-up with matching inputs.

###### Starting the current opening on the recovered retail stream

The [recovered LAN stream](#replaying-lan-layouts-on-the-saved-retail-stream)
also matches the four winning-code draws in the retained checkpoint.
In macOS 1.6.9, New Game at `0x100010b00` assembles them at
`Game+0x60`. The writer at `0x1000114f0` saves that value as the last
four bytes of the decoded payload. Those bytes match the bound-254
results plus one at stream positions 243 through 246. This was the only
match before the first generated LAN's final wire sequence.

A standalone probe began at position 243 and sent subsequent samples
through the current pack. Only the session random source was replaced.
The four opening bytes matched retail. The probe registered after
seven menu sweeps, selected a gateway after nine, then reopened its
first save.

| Standalone checkpoint | Last raw draw position |
| --- | ---: |
| Warm-up return | 88,056 |
| Before registration | 92,304 |
| After registration | 92,305 |
| First save and reopen | 93,370 |

The first standalone save held 42 LANs with 483 nodes and 451 wires.
The retained retail checkpoint held 42 LANs with 561 nodes and 535 wires.
The standalone reopen reproduced its saved world without taking another
draw. The retail checkpoint was written just after registration. The
standalone run continued through gateway selection. The shared starting
stream now has a verified position. The continuous comparison still
needs to align variant-specific construction and scheduler events.

###### Matching the first retail raw draws with the portable generator

The four opening samples at `0x100010b00` are captured at positions
243–246. The macOS and Linux x86 bounded conversions both reproduce
the saved winning-code mask on those inputs. The portable generator
cannot reproduce even the first two raw samples by a seed change.

`SessionRandom::draw(0, INT32_MAX)` multiplies the post-transition
state by `0xDEADBF03` and returns the low 31 bits. The multiplier is
invertible modulo `2^32`. The first retail raw sample, 1,328,494,584,
allows two full products, one for each high bit. Inverting the
multiplication gives the only two possible states after that draw.

| Portable state after the first draw | Next portable raw sample |
| ---: | ---: |
| 743,525,032 | 286,103,413 |
| 2,891,008,680 | 2,075,203,829 |

The next retail raw sample is 620,995,429. A compiled check of the
production generator and an independent Lua replay both reproduce the
candidate values. The adapted comparison supplies the captured stream
at the opening draw boundary.

###### Carrying the recovered stream through construction

The retained macOS 1.6.9 registration save provides construction
checkpoints on the recovered stream. The computer writer at
`0x1000dabc0` stores the name and address. The location writer at
`0x100149870` stores those fields and the two coordinates. The offline
comparison found 303 computer locations whose four address draws
matched at a unique position and whose preceding coordinate pair
matched the saved location. It compared name, address and both
coordinates in draw order.

The current standalone opening matched the first accepted coordinates
at raw draws 247 and 248. Its first four address components, at 249–252,
were written in the reverse order from macOS. The pinned Linux x86
routine at `0x081564c0` writes its fourth draw first. The macOS
routine at `0x100137e20` writes its first draw first.

A temporary pack applied the documented macOS constructor differences
to the same opening stream. Each row adds the listed adapter to the
preceding replay.

| Temporary adapter | Consecutive saved locations matched | First unmatched address draw |
| --- | ---: | ---: |
| Address order, one password word and one company name | 199 | 35,067 |
| Decimal-string bank account order, day-before-month and one Agent name and alias | 265 | 51,518 |
| Case-insensitive board selection and 64-slot file insertion and shuffle | 299 | 73,727 |

The first row matched 185 company and service locations and the first
14 personal computers. The second matched all 80 personal computers.
Sorting the banks by company name as well left that replay's output
identical. The third matched both initial-board File Servers and the
plot-company locations. Its 42 generated LANs contained the saved 561
nodes and 535 wires. The first unmatched location was a File Server
born during warm-up. These checks use the saved location facts.
Mission terms, file-bank contents and record fields have separate
comparisons.

The native Player bank address starts at draw 1,947. Its constructor
at `0x1000d8760` follows those four draws with a bound-999,999 draw,
giving an initial cursor of 676,073. The bank writer at `0x1000d9120`
stores the final cursor and account tree. The decoded save has one
account, numbered 1,171,006, with a 3,000-credit balance and loan.
The allocation at `0x1000d88f0` adds 494,933 to the initial cursor.
Only raw draw 88,936 produced that increment between the last
matched constructor and draw 125,000.

At the native save date of 24 March 2010, 12:20:01, the scheduler
writer at `0x100142790` stored 11 rows. The first four were overdue,
in the order NPC attempt, notifications 3, 6 and 2. At the next
deadline, Act 1 scene 2 came before notification 4. The rest were
notifications 8, 1, 7, 5 and 9.

Two runs of the scratch build used the final construction adapter
and a one-pass scheduler. The second consumed three HUD draws before the
first computer sweep. The standalone menu sequence still registered
after sweep seven, selected a gateway after sweep nine and reopened
its first save.

| Standalone scheduler | Last draw at warm-up return | Last draw after registration | Last draw at first save |
| --- | ---: | ---: | ---: |
| Linux two-pass | 90,453 | 94,733 | 95,805 |
| One pass | 87,357 | 92,491 | 93,888 |
| One pass with three HUD draws | 87,361 | 92,764 | 94,178 |

All three retained the same 299 matching construction locations.
Every reopen retained its world and consumed zero draws. The
later replays below use a live windowed trace to align the warm-up
inputs and dates.

###### Windowed replay through the first registration save

A private macOS 1.6.9 copy used a scratch profile and verified
SDL flags `0x2` at window creation. Its `__TEXT,__text` hash matched
the pinned binary. The trace observer recorded each raw return,
bounded call site and world date. The scratch binary used the original
instructions, a separate configuration key for its profile root and a
window and draw observer.

From stream position 243 through New Game return at 88,190, all
87,948 raw values matched the recovered stream. A second 1024 × 768
run reproduced the warm-up records byte for byte. It reached New Game
return at 12:20:01 on 24 March 2010. One live menu sweep at that same
date used positions 88,191–88,935. Registration drew at 88,936 from
bound 999,999 at `0x1000d891c`. The native save consumed zero draws.
This path kept the first-time HUD gate active and used no map draws
between New Game and save.

The one-pass standalone replay used the recovered construction
adapters and the [macOS computer tree order](#equal-computer-names-in-the-activity-sweep).
The computer and location arrays used case-insensitive in-order keys
with reverse insertion order at equal names. That carried the same
stream through all 31 warm-up admissions and the one live sweep.
Every sweep matched its date and entry cursor. All 32 scheduled
mission-generation calls matched their entry cursors.

After the live sweep the standalone registration used draw 88,936.
The account number was 1,171,006 and the balance and loan were 3,000
each, matching the retained retail save. All 303 comparable saved
locations matched. The 11 pending rows matched by kind, deadline and
queue order, including the Agent on the pending attempt and the act
and scene on the inquiry. The standalone probe then selected a
gateway, published its first save and reopened it. It retained the
entire standalone world at draw 88,936. The native capture was saved
during gateway selection.

###### Recovered seed with the HUD enabled

A windowed macOS 1.6.9 capture enabled the HUD before the startup
menu scheduled timers. The probe rejected fullscreen flags before
creating a window and verified SDL flags `0x2` at 1024 × 768. Its
instruction-section hash matched the pinned retail binary. All 96,554
recorded raw draws, at stream positions 243–96,796, matched the recovered
libc stream. This run used the same private seed as the first-time replay.

The HUD setup used three label-placement draws at `0x1000440b6` before
warm-up. New Game returned at 17:59:01 on 24 March 2010 after draw 87,951.
The first live sweep ran at that date. The next eight ran three game
seconds apart. Registration followed sweep 7.

| Retail sweep | First draw | Last draw |
| ---: | ---: | ---: |
| 1 | 87,952 | 88,801 |
| 2 | 89,039 | 89,884 |
| 3 | 89,885 | 90,610 |
| 4 | 90,611 | 91,322 |
| 5 | 91,323 | 92,191 |
| 6 | 92,192 | 93,084 |
| 7 | 93,085 | 93,801 |
| 8 | 95,227 | 95,939 |
| 9 | 95,940 | 96,796 |

The gap after sweep 1 used 237 map draws for three initial placements, 80
label proposals, 80 position proposals and 74 uniform samples. The
registration account draw at `0x1000d891c` used position 93,802 with bound
999,999. The gap immediately after registration used 1,424 map draws for
six label creations, six initial placements, 480 label proposals, 480
position proposals and 452 uniform samples. Their call sites match the
[map update evidence](#map-layout-draws-between-opening-sweeps). The
native first save consumed no further draws.

The initial standalone replay matched all 32 warm-up admissions but
returned at draw 87,807. An earlier pair of differences had canceled out
at the sweep boundaries. On one NPC route, retail drew a cleanup source
at position 84,512 through `0x100139ad5` before the deletion consequence
gate at `0x1000f7188`. The standalone replay skipped that draw. Its
Linux-order password reset then consumed an extra draw. On the final
warm-up sweep the reset again moved the replay one draw past the native
dispatch entry, with no preceding cleanup difference to offset it.

Applying the [macOS NPC relay and location order](#carrying-routes-and-paired-logs-through-the-first-save)
and [single-word complex password generation](password-administration.md#company-and-lan-password-draws)
together matched all 32 warm-up and nine live sweep admissions and all
41 scheduled mission-generation starts. The adapter consumed the captured
map calls in order at their verified starting cursors. Registration
produced standalone account 1,648,470 with a balance and loan of 3,000
each. The standalone save reopened with the same world and 11 queued
events at draw 96,796, with zero further draws.

<a id="recovered-hud-save-queue"></a>
A windowed readback reopened a private copy of the retained HUD save with
the native loader at `0x100002020`. The raw serializer at `0x1000114f0`
recorded the state at 17:59:25 on 24 March before another world update.
The saved account number, balance and loan matched the replay. Using the
[pending event layout](#comparing-saved-pending-event-payloads), all 11
event kinds, dates and positions matched, including the act and scene
of the inquiry. The first NPC attempt named Benjamin Hawkins in retail
and Aston Knight in the initial standalone replay.

A second readback inspected the eligible list assembled by the macOS
investigator selector at `0x10013a630`. It supplied the raw value
304,822,917 from the last live dispatch at draw 96,465 using the recovered
stream. The verified macOS in-order [investigator traversal](#matching-the-retail-npc-uptake-decisions)
selected index 4 from 29 Agents. Using the same order in the scratch
replay exposed a difference in eligibility. The standalone roster
contained the other 28 Agents in that order, but Dan Thomson was
untargetable despite having rank 4 and status zero. With bound 28 the
same raw value selected index 3.

The Linux-order plot-company selection had removed Dan Thomson from
eligibility in that replay. The macOS plot officer selector at
`0x10012eb50` enumerates the person tree in order through
`0x10013b190`. The ARC and Arunmor constructors at
`0x10011b2a0` and `0x10011b8f0` retire their selected officers.
Using the [macOS plot-officer order](#comparing-plot-company-officers-and-stock)
in the scratch pack kept Dan Thomson eligible. All 29 Agent names then
matched the captured list in order, including Benjamin Hawkins at index 4.
The replay matched all 11 pending entries including the NPC's name and
the two inquiry fields. It retained the same 41 sweep entries and
first-save cursor, and the standalone reopen consumed no draws. The
readbacks used private 1024 × 768 windows and the pinned native
instructions. The two actor traversal adapters were used only in the
same-stream comparison.

###### Saved LAN graphs from the recovered HUD opening

The [windowed save readback](#recovered-hud-save-queue) retained a profile
from the macOS 1.6.9 opening on recovered libc seed `1796059374`. The
native instruction section matched the pinned binary. The standalone
comparison used the first-save profile from the continuous replay with
the private macOS adapters described above.

The native Computer serializer at `0x1000dabc0` supplies the owner name
and address. `LanComputer::Save` at `0x1000e7730` writes two sparse slot
arrays using `0x10000e560`. The node writer at `0x1000e7b00` stores the node
fields and subnet slots. The wire writer at `0x1000e7dc0` stores visibility,
from and to slots, threshold, difficulty and four binary32 attachment
offsets. The LAN, node and wire records have IDs 15, 16 and 17.

All 42 native LANs matched standalone by computer name and address.
Across 561 nodes, the slots, kinds, coordinates, visibility, discovery
fields and subnet slots agreed. All 535 wires matched in slot order,
including endpoints, attachment offsets, visibility and discovery fields.
All 42 main-server guards, 68 authentication lock arrays, 20 isolation
bridge lock arrays, 126 pairs of lock flags and 15 receiver frequencies
also agreed. The standalone world matched on reopen after 96,554 draws
from the replay start. Reopen consumed zero draws.

The comparison covers stored topology and guard state for this adapted
opening. Default portable draws, raw page IDs and live traversal are
outside this comparison.

###### Saved company records from the recovered HUD opening

The same native first save contains 126 Company objects and one Uplink
company. The object IDs are 50 and 52. The macOS base serializer at
`0x1000d3850` writes the company name, director, administrator, size,
type, growth, alignment, twelve quotes and quote month. The Uplink wrapper
at `0x1000d5110` calls the same writer. The decoder enumerated those two
object types and confirmed the preceding tree key against each saved name.
All 127 names paired uniquely with the checksummed standalone first save.

| Compared field | Retail and replay differences |
| --- | ---: |
| Company type, alignment and quote month | 0 each |
| Size | 1 |
| Growth | 32 |
| Monthly quotes | 68 slots across 38 companies |
| Director | 117 |
| Administrator | 118 |

The numeric differences cover 43 companies. The version of the replay
before the macOS plot-officer adapter differed on 119 directors and
121 administrators. The adapter brought both officer fields into agreement
at ARC, Arunmor and Darwin Research Associates. It left the numeric
differences unchanged.

The recovered replay still uses Linux name-tree preorder for both monthly
growth callbacks. macOS traverses the tree in order at `0x1001439b0`.
The [earlier seed comparisons](#comparing-saved-company-histories-and-officers)
used macOS order to match the saved histories and ordinary officers.
The retained draw trace identifies February's 3,969 growth draws at
positions 57,370–61,338, including 921 backfill draws. March uses 3,048
draws at 66,932–69,979 with no backfill. All 127 March visits use twelve
quote draws followed by twelve growth-variance draws.

Replaying the March quote arithmetic with each save's company sizes
reproduces all 127 prices in each save. The native inorder starts with
Action Software. The standalone preorder starts with Player. The first
group starts at draw 66,932 in both. Only ten of the 127 companies
receive the same draw group in both traversals.

Applying standalone's order to the native sizes and arithmetic changes
29 prices. Substituting Linux x86 arithmetic on those inputs changes
none of them. Using the standalone size changes one price within
the same 29 companies. For Datalink Computers, native order gives 29
credits, standalone order with native size gives 31, and standalone
order and size give 32.

The March-only replay takes sizes from the saves. A two-month replay
then worked backward from the saved sizes and growth, reversing each
integer truncation as a range of possible inputs. The February
quote and retained backfill slots constrain those ranges. The native
draw trace identifies its per-company backfills directly. For standalone,
searching the possible splits between quote and growth draws leaves one
complete 127-company split between the logged callback boundaries.

Using the zero constructor size and growth for the 82 type-zero companies,
the two inversions have a shared pre-February size and growth for each
company. The shared pair is unique for 125 companies. Two companies have
multiple candidates, and some pre-February quote slots are missing because
the callbacks overwrote them. One compatible shared starting table
reproduces every size, growth value, quote month and quote in the two
first saves after both callbacks finish. Each replay consumes the same
number of draws as its capture and matches its per-company backfill groups.

Company traversal alone reproduces the numeric differences in these saved
records. Swapping the arithmetic with traversal fixed has no effect on
either callback's outputs on this table. After February the two replays
differ on 30 growth fields and 39 quote slots, with equal sizes. March
produces the one saved size difference.

###### Recovering the company stock state at birth

The same native trace contains 45 stock initializer groups before the first
monthly callback. Each consists of twelve variance draws and eleven
backfill draws at `0x1000d363c`. The eleven backfill bounds agree on the
company's original size. The initial quote is written in February. The
remaining 82 companies retain the constructor's zero stock state.

The 37 ordinary and bank companies each have three 12-draw normal groups
after the two name draws that return to `0x1001149c2` and `0x1001149cc`.
The ordinary constructor at `0x10012db00` and bank path at `0x10012dba0`
assign the results to size, growth and alignment in that order. Replaying
the macOS instructions and the standalone constructor arithmetic gives the
same values for all 111 fields. All 37 sizes also match their stock backfill
bounds, and all 37 alignments match the first save. The remaining eight
stock initializers use the fixed-service and plot constructor sizes and
growth. The macOS growth setter at `0x1000d3540` writes the field saved
at object offset `+0x184`.

The constructor draws resolve the two ambiguous pre-February pairs.
Electronica Corporation starts at size 18 and growth −1. Network
Corporation starts at size 16 and growth 0. Replaying the 45 stock
initializer groups fills the quote slots overwritten during warm-up.
Both arithmetic paths produce the same birth table. Beginning with that
table and using each build's traversal reproduces every saved size, growth
value and historical quote in both first saves. The comparison replays the
retained raw draws and inspected arithmetic.

###### Recovering saved officers from the opening draws

The recovered retail stream has 242 consecutive draws at positions
53,808–54,049 that return to the person selector at `0x10012edb0`.
Each has bound 80. The ordinary initializer at `0x10012e186` visits
companies in name order, skips Government, Player and Uplink, then draws
the director at `0x10012e20d` and administrator at `0x10012e215`.

The native Person serializer at `0x10013d4b0` writes the real name first.
The retained save has 96 Person records, 30 Agents and one Player.
Removing the 46 company mailbox names and the Player leaves the same
80 names as the standalone population. The native tree's saved record
order supplies the eligible name order. Picking from those names with
the captured draws reproduces all 121 director and 121 administrator
fields written by the ordinary initializer.

| Company traversal | Person traversal | Directors differing from retail | Administrators differing from retail |
| --- | --- | ---: | ---: |
| Linux preorder | Linux preorder | 117 | 118 |
| Linux preorder | macOS in order | 104 | 106 |
| macOS in order | Linux preorder | 102 | 107 |
| macOS in order | macOS in order | 0 | 0 |

The two bounded conversions map all 242 draws to the same indices.
A local Lua replay of the shipped initializer with the standalone
insertion order and captured draws reproduced all 124 company rows
present at that point, including the three companies with unlisted
officers. It exercised the rule through test hosts.

The six later plot draws select the ARC, Arunmor and Darwin officers
from bounds 80, 79, 78, 77, 76 and 76. Removing each ARC and Arunmor
selection before the next draw and retaining both Darwin selections
matches all six native fields and the adapted standalone profile.
Together the three cases account for all 254 saved officer fields in
each profile.

###### Saved mission board from the recovered HUD opening

The native Uplink company writer at `0x1000d5110` saves its offer list
before the hardware, software and news lists. The Mission writer at
`0x1000d5f10` saves object ID 56's payload, including all five objective
fields, the date, offer terms and grants. The decoder walked all 31
offers in list order and reached the next list's 19 hardware entries.

All 31 offers match by slot in type, date, employer, contact, payment,
payment ceiling, difficulty, viewing and acceptance ranks, advance
status, deadline presence, Contact answer presence and ordered links.
The 26 nonfinancial offers match all objective fields. Eight access
codes use the same endpoints and passwords. Seven temporary login
suffixes differ by reversal. The eighth is unchanged under reversal.

The five financial offers use the same source banks and subtypes, with
three Balance and two TraceTransfer queries. All five select different
source holders. The BankComputer and BankAccount writers at
`0x1000d9120` and `0x1000d8580` store the account tree and owner names.
The save contains 81 accounts paired by bank and owner. Of these,
73 retain the same account number.

Matching the saved dates and subtypes to the recorded subtype draw at
`0x10010978e` identifies the five source draws immediately before it.
Those draws select the saved accounts when replayed in each build's own
order. The macOS selector at `0x1000d8de0` visits decimal account keys in
order. Standalone uses its saved Linux preorder. Replaying the two
receiver draws through the same pools also produces both saved receiver
names in each build. The two replays use the same raw draws and source
banks.

###### Saved bank ledgers from the recovered HUD opening

The native LogBank writer at `0x1000eb8d0` stores the physical ledger
extent, occupied slot indices and a flag for a separate original. The
receipt writer at `0x1000ec610` stores the date, source, owner, type,
suspicion and three optional values. The retained first saves each
have 766 occupied slots across the 81 accounts. The visible and original
receipt values agree within each ledger.

Pairing debits and credits by date, amount, and the bank and holder at
each end gives 368 transfers in each save. Of these, 363 match across
saves after resolving account numbers to their bank and holder. The
30 monthly fee receipts also match after mapping their caption.

The other five transfers correspond to the five TraceTransfer subtype
draws in the recovered trace. Their amount draws start at positions
52,353, 61,374, 72,629, 84,565 and 86,898. The native and standalone
numeric replays recover the same five amounts and the saved dates pair
each debit with its credit. Four transfers change source holder and
three change destination holder. These changes explain all 14
differences in per-account ledger extents.

TraceTransfer credits its selected source before settling the transfer.
The pre-credit and debit cancel in each successful branch. Applying
the three changed destination credits explains all six final balance
differences exactly. All 81 loan values match. The comparison uses the
retained saves and draw capture.

###### Account numbering in the recovered HUD opening

The macOS bank constructor uses the bounded draw returning to
`0x1000d87b2` to initialize its account cursor. Allocation at
`0x1000d88f0` adds the draw returning to `0x1000d891c` to that cursor.
Both sites request bound 999,999. The retained trace contains eight
initial cursor draws and 81 allocation draws. The allocation sequence
follows the 80 saved NPCs in creation order and then the Player on
registration at draw 93,802. The [bank save writer](#saved-mission-board-from-the-recovered-hud-opening)
stores the cursor before the account tree. Each decimal key matched its
account's saved number.

Replaying those draws in the saved bank and holder order reproduces all
81 account numbers and eight final cursors in both saves. The two
[bounded conversions](#bounded-draw-arithmetic-across-builds) agree
on all initial cursors and all but two allocation increments.

| Draw | Bank | Linux x86 increment | macOS increment |
| ---: | --- | ---: | ---: |
| 38,622 | WebPower Technology International Bank | 213,083 | 213,084 |
| 46,029 | Interware Inc International Bank | 194,297 | 194,298 |

Each one-unit increment difference affects the current account
number, the bank's next three numbers and its final cursor. The other
six bank cursors agree. Decimal-key ordering yields the same holder
order in both sets of account numbers across all eight banks. The
financial offers' [different selections](#saved-mission-board-from-the-recovered-hud-opening)
follow from preorder versus key order on that pool.

###### Saved computers and locations from the recovered HUD opening

The retained macOS 1.6.9 SAV62 and adapted standalone first save
contain the same 399 computers by name and company. The native
`Computer::Save` writer at `0x1000dabc0` stores the type, identity,
trace speed and action, three hack counters, and the targetable,
externally open and running flags before the Revelation version.
All 399 computers agree on the trace fields, counters, flags and
Revelation version. The roster has 319 dotted addresses and 80 voice
phones. Each dotted address agrees as saved.

Each of the 80 voice phones and nine modem aliases matches a unique
run of ten bound-10 draws in the recovered trace. For voice phones,
the macOS draws return to `0x100139779` through `0x1001397f9`. For
modems they return to `0x1000fcae9` through `0x1000fcb73`. Both
scalers give the same digit for each of the 890 draws. macOS writes
the ten drawn digits in order, while the Linux x86 providers used by
standalone reverse them. The fixed leading zero and punctuation
stay in place. Applying each build's order reproduces all 89 saved
phone and modem numbers in both saves.

The [location writers](#comparing-saved-locations-and-modem-bindings)
store 399 ordinary locations and nine modem aliases in the macOS
location tree. Pairing the dial-up addresses by their draws accounts
for all 408 locations. Each ordinary location binds the same computer.
Every modem alias resolves to the same physical LAN address and
node ID. The listed and displayed flags agree for all locations, and
all 408 native colour bytes are clear. Both coordinates agree at 406
locations. The other two points are recorded below.

| Location | macOS first save | Adapted standalone first save |
| --- | --- | --- |
| Gateway | (284, 73) | (514, 104) |
| International Social Security Database | (88, 73) | (327, 120) |

The standalone checkpoint includes gateway selection, and the retail
gateway still has the opening localhost coordinates.

The macOS Social Security constructor at `0x100130380` calls the
map placement routine before creating its login records. Both builds
place the preceding Criminal Database with draws 929–930. The two
[Criminal Database complex passwords](password-administration.md#record-database-password-draws)
then consume one word draw each on macOS and two each in the replay's
Linux x86 rule. On this stream macOS draws zero mutations for both
passwords. The replay draws one and two, adding six more draws on top
of the two additional word draws. The readonly password uses one word
draw in both builds. No word selection lands in a vacant slot.

| Build | Social Security placement draws | Social Security login draws | First Academic placement attempt |
| --- | ---: | ---: | ---: |
| macOS 1.6.9 | 936–937 | 938–940 | 941–942 |
| Adapted standalone | 944–945 | 946–948 | 949–950 |

Applying bounds 593 and 314 to the placement draws reproduces both
saved Social Security points. The mounted mask rejects the six macOS
Academic samples before draw 953, including the two samples tried by
standalone. Both accept (421, 44) at draws 953–954, restoring the shared
cursor before the Academic logins. The replay's Criminal Database
password rule accounts for the Social Security coordinate difference
on this macOS seed. This comparison covers the recovered input stream
and the adapted standalone replay.

###### Saved file banks from the recovered HUD opening

The macOS 1.6.9 writer at `0x1000e1220` stores the sparse file
array, then the memory map and formatted flag. The file writer at
`0x1000e15a0` stores the title, type, size, encryption, compression,
binary32 version and software subtype. Each occupied memory slot refers
to a physical file index. See the [storage contract](file-banks.md#bank-identity-placement-and-deletion).

The recovered first-save comparison pairs all 136 banks stored by the
adapted standalone computers. All 1,425 live file indices, all 14,465
memory slots and all formatted flags agree. The 126 native arrays with
extent 64 keep additional trailing holes. The gateway's three software
files and 24 memory slots also agree in both first saves.

Of the computer files, 1,181 match every field. For the other files,
241 differ only in their encryption and compression values. Each pair
matches a unique filename draw followed by two level draws in the
retained trace. These are 69 Internal Services, 87 mainframe and 85
LAN files. Both builds draw the same levels, and the
[constructor order](#comparing-generated-computer-contents) assigns
the first level to encryption on macOS and compression in the Linux
x86 provider used by standalone.

The remaining three files differ only by a one-unit suffix increase
on macOS. Each comes from the same raw value with bound 99,999.

| Draw | Computer | File index | Linux x86 suffix | macOS suffix |
| ---: | --- | ---: | ---: | ---: |
| 857 | Government Local Area Network | 6 | 89180 | 89181 |
| 8,740 | e-trade Computers Internal Services Machine | 10 | 87457 | 87458 |
| 25,559 | Palmtop Inc Central Mainframe | 7 | 77512 | 77513 |

The [bounded conversion difference](#bounded-draw-arithmetic-across-builds)
reproduces all three names. The file type, size, slot and memory
placement remain the same for each of the three files.

###### Saved computer logs from the recovered HUD opening

The macOS 1.6.9 LogBank writer at `0x1000eb8d0` stores its extent,
the occupied physical slots and a flag for a separate original. The
AccessLog writer at `0x1000ec610` stores the date, source, owner,
type, suspicion and three nullable data strings. The recovered
comparison pairs all 129 populated computer log banks in the adapted
standalone save. All 588 occupied slots and 1,176 visible and original
records pair. Extents, dates, owners, types, suspicion and payloads
agree. Source addresses account for the 524 differing slots after
normalizing the phone and modem digit order.

The 557 constructor source draws return to `0x100139ad5`. The replay
takes the address prefix at each recorded bound from the saved
insertion order. Sorting the projected retail keys in order and
walking the standalone keys in Linux x86 preorder reproduces both
saved sources for every constructor row, in destination and slot
order. These traversals select different sources for 519 rows.

The same return site supplies 18 saved ambient appends and one relay
cleanup fallback. The replay sorts the standalone address keys for
these later draws. The appends match their dates and sources after
applying each build's sort to its address spelling. Four select a
different dial-up endpoint because the generated digits are reversed
before sorting. Draw 84,512 produces the same fallback source in
both saves.

The other edited pair is slot 8 on the Optical Solutions Central
Mainframe. Its visible replacement uses the source already stored in
slot 0, where constructor draw 9,827 selected different addresses
under the two traversals. The original bounce record agrees. This
replay covers the recovered HUD seed and uses the
[native source and relay rules](#carrying-routes-and-paired-logs-through-the-first-save).

###### Saved computer records from the recovered HUD opening

The native RecordBank writer at `0x1000eeb80` calls the list serializer
at `0x10000c600`. It writes the record count and each class-25 record in
list order. The recovered comparison pairs all 148 populated computer
record banks with the adapted standalone first save. All 473 rows and
1,748 field positions agree in record order and key. Each of the three
record databases has 81 person rows and three login rows. All Academic
Database fields agree.

| Saved field difference | Changed rows | Replay |
| --- | ---: | --- |
| Social Security identifier | 60 | The two bounded conversions reproduce all 80 NPC identifiers from their unique bound-99,999,999 draws. The registered Player's identifier agrees. |
| Temporary login name | 8 | Four bound-26 draws reproduce each suffix in macOS draw order and Linux x86 reverse order. Seven are on File Servers, with draws returning to `0x100106eb0` through `0x100106ed9`. The Internal Services login uses `0x10010ed58` through `0x10010ed81`. |
| Bank login Name and Account Number | 8 | The [account numbering replay](#account-numbering-in-the-recovered-hud-opening) changes four rows each at WebPower and Interware. Both fields store the same decimal number within each save. |
| Criminal and Social Security login passwords | 6 | The two complex Criminal selections follow the [build-specific password rules](password-administration.md#record-database-password-draws). The extra draws also shift the Criminal readonly word and the three Social Security login words. |

The four differences account for all 90 changed fields across 82 rows.
The [placement replay](#saved-computers-and-locations-from-the-recovered-hud-opening)
shows where the Criminal password paths separate and where the map
draws rejoin before Academic Database login creation. The retained word
list and each build's draw order reproduce the six changed passwords.

###### Saved NPC state from the recovered HUD opening

The native Person writer at `0x10013d4b0` stores the three contact
addresses, age, photo and voice indices, status, targetability, inbox,
bank links, connection and ratings. The Agent writer at `0x1000d2c60`
adds the alias, ordered links, remembered codes and mission list.
The recovered first saves pair 50 ordinary people and 30 Agents by
name, and 46 mailboxes by email address.

All 80 NPCs match their class, age, photo and voice indices, local and
remote hosts, targetability, status, five ratings and saved route and
cursor. The 80 phone fields match after the
[dial-up digit projection](#saved-computers-and-locations-from-the-recovered-hud-opening).
All 80 bank links and current-account indices agree after resolving the
account numbers. The 46 mailboxes match both hosts, status,
targetability, ratings and route. All 126 inboxes are empty.

All 30 aliases and 37 ordered Agent links match. The 30 remembered
bank codes resolve to the same account holders and have the same
passwords. Six code names carry the changed decimal numbers from the
[account numbering replay](#account-numbering-in-the-recovered-hud-opening).

The Mission writer at `0x1000d5f10` stores the only queued NPC mission
under the same Agent in both saves. It is a Loan query with the same
source bank, ordered link, employer, contact, 5,900-credit payment,
difficulty 5 and unpaid status. Both saved account numbers resolve at
that bank. The [financial selection order](#saved-mission-board-from-the-recovered-hud-opening)
reproduces the different holders. Both select zero-based index 4 from
eight accounts at draw 74,997. macOS visits the decimal account keys in
order, and the adapted standalone save uses Linux x86 preorder. The
next draw selects Loan in both builds. This checks the saved assignment
before its pending attempt.

###### Saved news and Player handoff from the recovered HUD opening

The native News writer at `0x1000d6680` stores the date, kind,
headline, two data strings and optional body. The recovered first
saves hold two type-3 deletion reports in the same order. Both
report dates and target addresses agree, and both second data fields
contain a single space. The two reports resolve to computers whose
file banks are empty in both saves, with their 160 and 154 memory
slots respectively retained and the Formatted flag clear.

Both article bodies match the English catalog output. The corporate
headline matches exactly. The scientific headline differs at the
[documented macOS and Linux x86 spelling](#reopened-news-after-the-two-pass-replay).

The Player entry holds one welcome message. The native Message
writer at `0x10013bb50` stores the recipient, sender, subject, body,
date, ordered links and code tree. Every one of those fields matches
after resolving the standalone catalog entries. The Player's five
ratings, saved route, five remembered links and both code values
also agree.

Both Player saves hold one Test Machine assignment. The type,
target, contact, link, code count, difficulty and payment status
agree. The native payment and maximum payment are zero, and no
deadline is present. These checks extend the earlier
[welcome and test mission handoff](#saved-welcome-and-test-mission-handoff)
comparison to the recovered HUD seed.

###### Saved security devices and LAN pages from the recovered HUD opening

The native Security writer at `0x1000f0280` stores a sparse array.
Each class-29 device at `0x1000f1420` stores its type, enabled flag,
bypass flag and level. The recovered first saves match all 344 devices
in order across the 139 computers with devices. They contain 129
Monitors, 76 Proxies and 139 Firewalls. Every native device is enabled
with bypass clear. The 139 native infection dates are at their defaults.

The Computer writer at `0x1000dabc0` places the screen array before the
file bank. Reading the native screen arrays resolves all 561 node
entry references and 420 note references from the
[saved LAN graphs](#saved-lan-graphs-from-the-recovered-hud-opening).
All 42 arrays end at their owning computer's file-bank record.
Of the entry pages, 521 are Message, 20 Dialog, nine Password,
and 11 Generic subtype 37. All 420 note pages are Message.

Each LAN owns one Generic subtype-6 Files page. Its saved return slot
resolves to a Menu page in the same array. No node entry or note
references any of those 42 Files pages, and the 42 graphs contain
no kind-7 node. This extends the [earlier page inventory](ordinary-missions.md#resolution-of-saved-lan-page-ids)
to the recovered HUD seed. A live entry and return through a stock
kind-7 node still need an unstaged source.

###### Saved mission board text from the recovered HUD opening

The retail Mission records at `0x1000d5f10` preserve the board
description, public and assigned briefings, and the three Contact
answers. Resolving the paired standalone catalog entries, including
the referenced rank labels and investigation date, matches all 31
descriptions and public briefings. The 22 money answers, 22 target
answers and three security answers all match. The other 46 answer
fields are absent in both saves.

Nineteen assigned briefings match as rendered. Six bulk-theft
briefings differ only in the temporary login suffix. The investigation
briefing has the same suffix reversal and one spelling difference.
All seven suffixes match their corresponding saved grants after
applying each build's letter order.

The five financial briefings use the account number and holder obtained
by each build's [account selector](#saved-mission-board-from-the-recovered-hud-opening).
Resolving the native holder through its saved BankAccount record
reproduces the three Balance briefings and both TraceTransfer briefings
after applying the macOS spelling to the latter two. The Linux x86
investigation formatter references `0x081b8049` from `0x081347a0` and
uses “occured”. The financial formatter references `0x081b6cb0` from
`0x0813b64b` and uses “transfered”. The macOS save uses “occurred” and
“transferred”. These substitutions account for every difference in this
saved list. This comparison covers saved text before Contact negotiation.

###### Seed 7 inquiry deadline at the menu boundary

The macOS seed-7 capture returned from warm-up on 25 March at 05:27:05
with scene 2 due at 01:00 that day. The standalone one-pass opening at
`5af4b924` returned on 24 March at 02:09:01 with scene 2 due at midnight
on 25 March. Even the two-pass baseline ended on 24 March at 23:13:01,
before the earliest possible scene 2 deadline.

Four private one-pass runs used the bundled pack, macOS resources and
portable seed 7. The first kept the original queue. Each other run
changed only the scene 2 deadline before the first live frame, keeping
its insertion ID and every other queued event. Substituting the retail
01:00 deadline produced the same draw log and dispatched callbacks as
the baseline. Each retained scene 2 at first-save reopen.

Setting the deadline to the warm-up return time made the scene run at
the end of sweep 1. Setting it one second later gave equality on sweep 1
and dispatch on sweep 2. The macOS scheduler at `0x1001427f0` uses the
strict comparison at `0x1000f45f0`. Both standalone dispatches used one
hour draw, recorded both roles, set the lead's home challenge to
difficulty 50, and published a story before registration. Registration
delivered one message and one assignment in each run. Both standalone
successors were due four days and five hours after dispatch. The retail
successor used nine hours. Standalone retained its roles, challenge and
exact successor deadline through registration and first-save reopen.

Every standalone run dispatched the first live mission due check and
left the second queued at 25 March midnight. The macOS capture
dispatched that second check on sweep 2. The handlers in macOS
`0x100143fe0` and Linux `0x0816c4c0` both schedule the successor
1,440 minutes after the previous event's deadline. The inquiry deadline
change leaves this difference in place. Ghidra revisions
`1792887617858:2b0e7620:81` and `1792877132011:57ded7a6:28`.
The comparison isolates the calendar boundary. It uses the existing
windowed retail trace and leaves the portable draw stream in use.

A separate seed-7 replay at `986477d3` isolated the calendar inputs.
The macOS New Game loop at `0x100010b00` advances a day, draws an hour
offset at return site `0x100010d55` and a minute offset at
`0x100010d7d`, then evaluates the starter gates. At Normal speed
`Date::Update` at `0x1000f4df0` can add one second per update call.
The capture contains 31 hour and minute pairs and five elapsed seconds,
on sweeps 1, 8, 14, 20 and 26. Those inputs reproduce the recorded
return date.

The private standalone runs substituted the captured calendar pairs,
elapsed seconds, or both. Each run still consumed the two portable
calendar draws per iteration and kept the bundled starter gates and
the original inquiry deadline. Adding the four extra elapsed seconds
alone produced the baseline draw log and left both callbacks pending.
Substituting the hour and minute pairs moved the opening past both
deadlines even with the standalone's single initial second. The
recorded seconds moved the return time from 05:27:01 to 05:27:05 on
25 March, with no further change in the draw log.

With one scheduler pass and both calendar inputs, all 31 warm-up and
nine live sweep dates matched. The 202 callbacks matched by kind,
order and sweep. All 166 recurring notification deadlines matched.
Seven of 35 NPC attempt deadlines matched and the inquiry kept its
standalone midnight deadline. It still ran on sweep 1, followed by
the second daily mission check on sweep 2. The portable draw log
matched the one-pass baseline through all 81,826 warm-up draws. Both
roles, the home challenge and the scene 3 deadline survived first-save
reopen. With two passes and the same calendar, the scheduler ran
274 warm-up and 59 menu callbacks, compared with retail's 162 and
40. Matching the opening dates accounts for the two late callbacks.
Matching overall cadence also requires the scheduler's pass limit.

###### Seed 7 NPC attempt deadlines and offer selection

On macOS, the ordinary NPC dispatch at `0x100144310` removes the chosen
offer and draws a delay of one to four hours at return site
`0x100144d6f`. Linux `NotificationEvent::GiveMissionToNPC` at
`0x0816bcf0` uses the same range. Both add the delay to the
notification's stored deadline. In the seed-7 opening trace, the first
four dispatches made no assignment. The next 36 each drew an ordinary
delay. Thirty-five attempts ran by first save and one remained queued.

Two private one-pass standalone runs used the matched calendar and
consumed their own delay draws at the original call sites. One
substituted the 36 recorded delay values by notification date. The other
also substituted the recorded scene 2 hour. Both matched all 35 executed
attempt deadlines and the final pending attempt. The two runs and the
calendar-only control produced identical portable draw logs through the
first save. With the inquiry hour supplied, all 202 dispatches matched by
kind, sweep and deadline. Ten of eleven pending entries matched on reopen.
Scene 3 remained four hours early because its portable hour draw gave five
where macOS drew nine.

A separate windowed macOS capture instrumented the first eight choices.
The 1024 × 796 run reproduced the first 66,605 raw draws and the first
eight dispatch boundaries. Both worlds chose a difficulty-2 deletion on
the fifth dispatch. On the sixth, due on 25 February at 16:00, retail
chose a rank-5 Agent and a difficulty-5 financial offer. Standalone chose
a rank-9 Agent and a difficulty-6 deletion offer. Its initial attempt on
that notification was due at 18:00, one hour before retail's. Substituting
the delay matched the deadline and retained the deletion.

The bundled NPC rule replayed all eight combinations of the two boards,
the two ranks and the two sets of normal draws at the sixth dispatch.
An independent stable-sort and draw calculation checked every choice.
At rank 5, retail's board gave a financial offer and standalone's board
gave a difficulty-2 theft with either draw set. At rank 9 on the standalone
board, the retail draws chose the financial offer and the standalone draws
chose the deletion. Deadline matching alone leaves differences in board
contents, Agent selection and offer variance. Ghidra revisions
`1792887617858:2b0e7620:81` and `1792877132011:57ded7a6:28`.

###### Seed 7 investigator selection at the sixth dispatch

The macOS seed-7 capture had 29 eligible Agents at each of the first eight
dispatches. The calendar-and-deadline-matched standalone run had 26.
Four of its 30 generated Agents were untargetable. All 26 eligible Agents
had positive ranks and status zero. Capturing their input rows left the
portable draw log, callback boundaries and first-save state identical to
the earlier diagnostic run.

The macOS selector at `0x10013a630` enumerates the name tree in order
through `0x10013b190` and draws one bounded index. Its key comparison
uses `strcasecmp` at `0x10000fbc0`. The Linux selector at `0x08156aa0`
enumerates root, left and right through `0x08162770`. Its person-tree
lookup at `0x08172340` uses `strcmp`. The bundled rule reconstructs the
Linux traversal from the saved actor order. These reads used revisions
`1792887617858:2b0e7620:81` and `1792877132011:57ded7a6:28`.

An independent replay reconstructed the ordered pools and matched the
selected Agent in each of the first eight captures. For the sixth dispatch,
the table shows the one-based index and the rank selected by each draw
rule on each pool.

| Eligible Agents in selection order | Count | Retail draw: slot, rank | Portable draw: slot, rank |
| --- | ---: | --- | --- |
| macOS, in order | 29 | 6, 5 | 7, 12 |
| Standalone, sorted as on macOS | 26 | 5, 5 | 14, 9 |
| Standalone, bundled preorder | 26 | 5, 5 | 14, 9 |

Changing traversal alone leaves the sixth rank at 9. A private opening
substituted slot 5 for slot 14 at that dispatch, while still consuming the
portable draw. Its first five dispatches and all raw draws through the
sixth matched the control. The sixth then assigned a difficulty-2 theft
to a rank-5 Agent at the same attempt deadline. The altered opening saved
and reopened its world without replaying warm-up. The retail difficulty-5
financial offer was already on the board at the first dispatch. Matching
the rank changes the standalone choice, and matching the retail choice
also requires the earlier board inputs.

The macOS Agent factory at `0x10012e980` calls the Agent constructor at
`0x1000ce600`, which calls the Person constructor at `0x10013bc90`.
The Person constructor sets targetability at offset `+0x278` to one and
status at `+0x27c` to zero. ARC and Arunmor call `0x10013cdf0` with zero
for each selected officer. That write clears the same targetability byte
read by the investigator selector. The macOS checks used Ghidra revision
`1792887617858:aebc3458:3`.

Two instrumented standalone openings used seed 7, the original map and
the mounted macOS data, with the bundled scheduler and no substitutions.
Each captured all 30 Agent rows before choosing an investigator at its
sixth dispatch. Every Agent had positive rank and status zero. In
`84477d41`, the four untargetable Agents held the two ARC and two Arunmor
offices. In `f73a9246`, the sole untargetable Agent held an ARC office.
The sixth dispatches saw 25 and 26 board offers respectively and ran at
different world dates. The current count of 29 matches the retail count.

Two fresh macOS 1.6.9 openings with seed 7 in 1024 × 796 windows produced
byte-identical traces. Each ran 31 dispatches and used 87,902 draws before
New Game returned. An independent libc replay matched every raw value.
The executable's instruction section matched the pinned retail image.
The probe read the Agent roster and ordered board during the selection
draw returning to `0x10013a897`. It observed the removed board object and
investigator at the delay draw returning to `0x100144d6f`. These reads used
Ghidra revision `1792887617858:aebc3458:3`.

At the sixth dispatch, 29 of 30 Agents were eligible. ARC administrator
Matt Henderson was the sole exclusion. His rank was 1 and his status
zero when the selector skipped his cleared targetability flag. The
notification was due on 25 February at 16:00 and ran on 28 February at
23:18:01. Draw 64,930 selected the sixth eligible Agent, rank-5 Ed Nash.
The handoff removed zero-based slot 17 of 25, the initial difficulty-5
TraceTransfer for 5,500 credits. The ordinary delay draw at 64,943 gave
three hours from the notification date, which computes an attempt at
19:00 on 25 February.

The bundled `missions.npc-dispatch` Lua rule ran with the captured
rosters, boards, dates and samples. The replay supplied macOS roster
order at the comparison host and used the standalone extended arithmetic
for mission choice. It matched the four native no-offer results and all
four observed investigator names and board slots, consuming all 60
draws. Its four attempt dates matched the dates calculated from the raw
native delay draws.

A debugger run matched the opening trace through the sixth attempt.
Scheduler insertion at `0x100142270` received Ed Nash's event with the
stored deadline of 25 February at 19:00. The next world sweep, on
29 February at 19:25:01, found it first among 11 pending events.
The attempt at `0x100140900` resolved Ed Nash and passed his sole
queued mission to `0x1000d0cc0`. The kind-3 head had no mission-specific
branch and was removed before the scheduler returned to `0x100142973`.
The raw draw cursor stayed at 65,690 across that callback.

The source bank's 12 account numbers, balances and loans matched across
the callback, as did the visible and original bank and account log rows.
The bundled `npc-mission-attempt-contract` now puts a typed TraceTransfer
ahead of another mission on a synthetic bank fixture. It checks that
removing that head preserves the entire remaining world, including the
queue tail, RNG and bank. The native run did not reopen a save at this
boundary.

###### Seed 7 initial board and first TraceTransfer

A macOS 1.6.9 probe ran in a 1024 × 796 window and reproduced the first
66,605 draws of the seed-7 capture. It recorded all twenty rank-zero calls
beginning at `0x10012e059`, the type choice at `0x10010423e` and each
insertion through `0x1000d4020`. The first attempt consumed draws 48,729
through 48,782 and issued a difficulty-5 TraceTransfer for 5,500 credits.
The same offer object stayed on the board until the sixth NPC dispatch.
Attempt 11 issued a Loan query. Attempt 4 returned without an offer.
Ghidra revision `1792887617858:2b0e7620:81`.

The first TraceTransfer selected a source account from 12 and a receiver
account from 15. At the call at `0x100109dfd`, retail credited the source
before transferring 1,400,000. The source finished at its original 7,545
and the receiver rose from 4,371 to 1,404,371. The existing seed-7
opening replay with captured draws and macOS adapters matches both account
references, the receiver recorded in the offer, the transfer amount and
both resulting balances. At all 20 initial boundaries it matches the
published positions, employer contacts, source links, dates, payments,
difficulty and viewing and acceptance ranks for all 19 offers. The
comparison reverses the components of generated addresses to account
for the two builds' formatting order.

A separate standalone probe retained the portable stream and captured
each attempt in the same calendar-and-deadline diagnostic used above.
On the initial rank-zero type selection, the macOS draw at 48,729 maps to
ticket 65 of 100 and selects type 3. The portable draw at 49,106 maps to
ticket 29 and selects type 1. Substituting only the retail sample at that
call, while consuming the portable draw, produced a TraceTransfer for
5,600 credits with a different date. The substituted opening saved and
reopened its world without replaying warm-up. The type selection accounts
for the first board branch. Matching the offer's terms and the rest of the
board requires the other constructor and draw inputs.

The archived standalone revision `84477d41` reproduces the 5,600-credit
offer with the original map and only the first type sample substituted.
The first employer draw already differs. macOS consumes 139,294,745 at
48,730, and the archived portable attempt uses the unsigned value
2,757,730,262 at 49,107. On macOS, `0x100104200` chooses the employer
through `0x10012f130` before dispatching type 3. The dispatcher
`0x100104280` chooses the bank through `0x10013a140` before entering the
financial constructor at `0x1001092d0`. The native span has nine employer
draws and one bank draw before the first normal. The standalone trace
has two employer draws and one bank draw there.

| Seed-7 inputs | Difficulty draws | Payment draws | Payment before truncation | Offer |
| --- | ---: | ---: | ---: | ---: |
| macOS 1.6.9 | 48,740–48,751 | 48,752–48,763 | 5,512.584 | 5,500 |
| Portable, `84477d41` | 49,110–49,121 | 49,122–49,133 | 5,612.027 | 5,600 |
| Portable, `039eb323` | 50,038–50,049 | 50,050–50,061 | 6,562.398 | 6,500 |

All three difficulty samples truncate to 4, so the paths use the
difficulty-5 floor and payment inputs 6,000 and 1,800. Recomputing each
payment from the same draws with the macOS single-precision operations
at `0x10011ac70` and with the Linux x87 model yields the same rounded
amount for that stream. The difference in payment comes from the RNG
inputs. The native reconstruction backdates the offer by 60 hours and
23 minutes. The archived run draws 17 hours and 9 minutes using modulo.
The portable opening at `039eb323` on the same map reaches the first
type draw at 50,030. Its ticket 72 already selects type 3. With the same
type substitution, it publishes a 6,500-credit Balance inquiry, with
a backdate of 77 hours and 41 minutes from scaled draws.

An observation-only standalone opening at `d3b54a6f` used the same original
map, mounted macOS resources and bundled two-pass scheduler. It called
`prepareUnregisteredOpening` with seed 7 for each bundled random stream,
without injecting any samples. The current New Game uses the Linux-compatible
stream. Xorshift retains the historical probe's input semantics.

| Seed-7 stream | First raw sample | First mission-type cursor | Raw sample at that cursor | First offer | Initial board size |
| --- | ---: | ---: | ---: | --- | ---: |
| Retained macOS 1.6.9 | 117,649 | 48,729 | 1,413,818,400 | TraceTransfer, 5,500 | 19 |
| Standalone legacy xorshift | 977,571,093 | 50,030 | 1,551,841,333 | Balance, 6,500 | 20 |
| Standalone Linux-compatible | 1,045,618,677 | 49,523 | 1,204,512,834 | Type-2 deletion, 1,500 | 20 |

The macOS libc sequence reproduced the retained type and employer samples.
Replaying the standalone generators locates the first observed initialization
samples at the cursors above. Two runs per standalone stream produced identical
initialization traces, first offers and warm-up completion dates. The streams
differ at their first raw sample, before selection and construction. The
equal-seed comparison leaves any constructor difference on shared inputs
unresolved.

The native reconstruction uses the retained attempt boundaries and
reproduces the recorded transfer of 1,400,000.
The read-only macOS program was `/macOS/Uplink` in `/Users/alex/Uplink.gpr`
at revision `1792887617858:aebc3458:3`, SHA-256
`05d9fbee1da9aa4690354ceee20fc9c1d1df7a5103dab9568be6a7931994386c`.

##### Carrying the HUD-enabled retail stream through registration

A windowed macOS 1.6.9 capture at seed 123456 recorded the dates and draw
cursors at all 31 warm-up sweeps in the world update at `0x10014be20`
and all 162 dispatches through the scheduler at `0x1001427f0`. Its
86,476 draw records through New Game return match the prefix of the
[nine-sweep live capture](#world-changes-on-both-sides-of-registration)
byte for byte, including call sites, bounds and raw results. Ghidra
revision `1792887617858:2b0e7620:3`.

One private standalone world replayed that stream through
`prepareUnregisteredOpening`, the live menu sweeps, registration after
sweep 7 and gateway selection after sweep 9. The replay supplied macOS
constructor, traversal and arithmetic adapters, the captured warm-up
dates and the macOS single-pass limit. The diagnostic
consumed the three HUD-only draws before warm-up and checked every
map call site and bound in the 825-draw gap after sweep 1 and the
1,246-draw gap after registration.

The initial replay substituted 23 graph draw spans and inserted five
modem locations for later lookups. A repeat at `df6b04d4` used the
[bundled LAN generator](ordinary-missions.md#default-level-three-and-four-layouts)
and its modem records throughout. It matched all 2,177 draw bounds in
42 LAN intervals, including ARC, Arunmor and Darwin at 53,672–53,876,
54,638–54,747 and 55,555–55,640. It retained the other macOS adapters
and used the same queue, registration and reopen checks.

The replay matched the draw cursors at sweep admission, scheduler entry
and scheduler return for all 31 warm-up and nine live sweeps. All 200
callbacks matched kind, order, absolute deadline and entry and return
cursors. The live sweep dates in the candidate retain the warm-up
capture's clock and are four seconds later than the separate live trace.
Both advance three game seconds between live sweeps. The ordered queue
of 11 kinds and deadlines matched at New Game return, after every live
sweep and immediately after registration.

Registration consumed draw 92,278. The captured increment of 758,321
added to the opening Player-bank cursor of 24,052 and produced account
782,373 in the replay, with a 3,000-credit balance and loan. Each run
reported one welcome message and one test assignment after registration.
The standalone world reached draw 95,062 after sweep 9. Gateway selection,
first save and reopen preserved that cursor. The generation-1 reopen
matched the complete standalone world. The retail comparisons cover
stream and scheduler boundaries, queue entries and registration counts.

##### Replaying independent retail seeds through startup

The six [fresh-world captures](ordinary-missions.md#macos-fresh-world-inventory)
all reach the first Social Security record with the bundled LAN generator
and the macOS company-name, password and stock adapters. The next request
is the birth day at `0x10012b37e` in macOS and the birth month in the
Linux-order standalone rule. The six boundaries range from draw 31,047
to 32,655.

Applying the earlier population and traversal adapters carries all six
into the initial board. At the first single-file insertion, macOS
`0x1000e00a7` draws from 64 allocated slots. Standalone supplies 8 to 13
slots on these inputs. The pinned Linux `DArray<Data*>` constructor at
`0x08112fb0` starts with a growth increment of one.
`DataBank::RandomizeDataPlacement` `0x08112720` visits the allocated
extent of a fresh array after copying its live entries. The macOS
insertion routine at `0x1000e0070` uses 64 then doubles when its growth
field is -1. With the macOS sparse shuffle adapter, all six replays reach
warm-up through the generated population and initial board.

A separate windowed seed-7 run recorded 31 world sweeps and 162 callback
boundaries on macOS revision `1792887617858:2b0e7620:3`. Feeding those
dates to the same single-pass replay matched each callback's kind,
deadline and entry and return draw cursors, plus the final New Game date
and draw 87,902. The comparison accounts separately for three HUD draws
and ends at New Game return. The seed-123456 replay above also covers the
later live sweeps and registration.

###### Seed 7 campaign handoff before registration

A windowed macOS 1.6.9 run continued seed 7 from New Game through seven
menu sweeps before registration and two after it. The Player was still
`NEWAGENT` with an empty inbox and assignment list when the first live
sweep ran. Act 1 scene 2 was already due. The last callback of that
sweep entered `0x10011c200`, saved both inquiry roles and drew one hour
at `0x10011cae2` on draw 88,740. It queued scene 3 four days and nine
hours after dispatch. The phase and both role slots remained populated
through the registration callback at `0x100013df0`. Registration used
draw 94,016 and delivered one message and one assignment. Ghidra revision
`1792887617858:2b0e7620:3`.

The continuous standalone replay retained the macOS adapters, captured
warm-up dates and one-pass scheduler. It accounted for three HUD draws
and two map gaps of 951 and 1,257 draws. All 31 warm-up sweeps and nine
live sweeps matched at admission, scheduler entry and scheduler return.
All 202 callbacks matched by kind, order, deadline and draw span.
The standalone first live sweep ran one game second earlier. The scene 3
successor matched by delay. All other queued deadlines matched as stored.

The standalone cutover reached phase `(1, 2)` and retained both role
references through registration and the first save. The diagnostic
replayed the Player bank cursor and registration draw as 439,269 plus
59,127, yielding account 498,396 with a 3,000-credit balance and loan.
Gateway selection, publication and a fresh decode retained the complete
standalone world at draw 96,830.

A repeat in a 1024 × 796 retail window and a temporary profile reproduced
all 96,830 draw records through that point. Ghidra macOS revision
`1792887617858:2b0e7620:81`. It recorded the 30 inquiry candidates at
`0x10011c3cd` and `0x10011c3d2`, the difficulty argument at
`0x10011c8f5`, and both name fields at plot offsets `+0x90` and
`+0x10`. All names, active statuses and raw Uplink scores matched the
earlier standalone checkpoint. The lead scored 400. The last visited of
five Agents scoring 160 became runner-up. Both selected names matched
the standalone replay and remained identical across the nine menu sweeps,
registration and first save.

The probe selected gateway marker 3 through `0x100064cb0`, completed
boot and called retail save and load at `0x1000024d0` and `0x100002020`.
Reopen kept both exact names, all 11 queued entries, the registration account
with its balance and loan, one message and one assignment. The direct named-computer and page
lookup at `0x10014b850` and `0x1000d9ee0` read difficulty 50 from
the reopened home screen at offset `+0xcc`. The standalone checkpoint
also retained difficulty 50. Both saves placed the gateway at (171, 98).
The ordered queues match after allowing for the one-second difference
in the inquiry dispatch and its scene 3 deadline. Native save consumed
no draws, and native load consumed eight. Standalone reopen retained its
saved RNG. The current session probe also decoded the earlier standalone
body 129 with the same date, RNG and registration data. This comparison
uses the captured macOS inputs and adapters from the earlier replay.

###### Seed 7 mission board and NPC assignment after reopening

The retail first save reopened in a 1024 × 796 window with 32 offers.
The probe read the Uplink company's ordered mission list used by
`0x100144310` and resolved the pending attempt's Agent by the name used
at `0x100140900`. Ghidra macOS revision `1792887617858:2b0e7620:81`.

The same seed-7 standalone checkpoint retained all 32 offers in order.
The comparison matched employer, contact, payment, maximum payment,
difficulty, both rating thresholds, objective fields and ordered links
for seven thefts, 13 deletions, six financial inquiries, four record
changes and two trace-hacker offers. It reversed the components of
generated addresses and kept the fixed record-server addresses.
Fourteen offer dates matched exactly. Eighteen were one game second
later in retail, the same offset as the nine live sweep clocks.

Both saves also retained the same Agent, attempt deadline and one
assigned scientific all-deletion mission with the same objective,
terms and link. This comparison uses the captured macOS inputs and
does not check rendered mission text or credentials.

###### Seed 7 pending NPC attempt after cold reopen

The macOS 1.6.9 replay registered after seven live menu sweeps, selected
gateway marker 3 after sweep nine and saved at 05:27:25 on 25 March,
after draw 96,830. The 11 pending entries survived both a same-process
load and a fresh process opening a private copy. The first was Ed Nash's
scientific ALL deletion, due at 04:00 on 7 March.

Game load at `0x100011140` seeds libc from wall time before loading the
world. The cold load consumed eight bank-constructor draws and six
additional presentation draws. The raw samples reconstruct load seed
1,796,899,599. A second cold reopen fixed the seed at that call and
reproduced the draw stream and dispatch boundaries through the sweep.
Cursor numbers count calls across load.

The first admitted world sweep ran at 05:27:26 on 25 March. The
scheduler called the named attempt first, then notification types 3
and 6 with equal deadlines at 08:00 on 7 March, followed by type 2
due on 14 March. The attempt entered at cursor 97,363 and returned
at 97,369. It consumed Ed Nash's only queue head, cleared 20 files and
145 occupied memory slots and retained the bank's 150-slot capacity.
The format flag was set. The connection added one local log, two relay
logs and the target's connection and disconnect logs. Each had both log
copies. The first relay kept its original bounce row and replaced the
visible row with file-access text. The target's connection had suspicion
1 in both copies. The final draw scaled to 30, at the boundary of the
strict less-than-30 investigation gate. The board and news counts
stayed at 32 and six during the attempt.

The standalone `npc-file-attempt-contract` saves and reopens a synthetic
rank-5 scientific ALL deletion at the same dates and with the same
target capacity and initial occupancy. Its seed supplies two relays,
six attempt draws and a consequence ticket of 30. The first admitted
sweep consumes the named event and queue head, formats the bank while
retaining capacity and writes five original/visible pairs for the
same log types, with the visible relay cleanup and paired target
suspicion. It preserves the board and news. The synthetic case
isolates the attempt and projects the branch inputs onto portable
draws and synthetic relay hosts.

The next native callback, type 3 at `0x100143de0`, entered with
the target's format flag set and the reset due at 08:00 on 7 March.
The computer scan at `0x1000d9f20` advanced suspicion from 1 to 2 in
both copies of the type-2 connection at slot 3. Its first draw chose
SOFTWARE for the deletion story at `0x1001192e0`. It appended one
type-3 story for `608.884.930.14` stamped 05:27:26 on 25 March and
cleared the format flag. The type-2 computer made one password record
write via `0x1000da430`. The sweep scheduled the successor at 16:00 on
7 March, eight hours after the previous deadline. The cursor advanced
from 97,369 to 97,378.

A standalone probe supplied the observed log pair, pending deletion,
computer type, dates and macOS word-list resource to the bundled
`SecurityResetRule`. The probe fed the nine captured samples to the
rule's random host and repeated the accepted macOS word sample once
for the Linux rule's discarded length check. The ten adapted draws
produced the paired suspicion change, a SOFTWARE type-3 story for
the same address and sweep date, one admin write and the 16:00
successor. The company, recent-hack count and installed system in
the probe were synthetic. The comparison checks the write count and
scope without comparing credential values or the rest of the world.
See the [macOS word-selection variant](password-administration.md#company-and-lan-password-draws).

`security-reset-contract` covers candidate order, and
`all-deletion-journey-contract` covers publication, including clearing
the format flag after a saved ALL deletion.

The type-6 callback at `0x100144310` was also due at 08:00 on 7 March.
It selected rank-9 Agent John Hornibrook from 29 eligible Agents.
Board slot 25, counting from zero, held Compusoft Corporation's
7,000-credit TraceTransfer. The offer required rank 5 and named
Gareth White as the receiver. The callback moved that object from the
32-offer board into Hornibrook's empty queue and kept the other
offers in order. It scheduled a named attempt at 09:00 and its
successor at 16:00 on 7 March. The cursor advanced from 97,378 to
97,392 over one selection draw, twelve variance draws and one
ordinary delay draw at `0x100144d6f`.

Two cold reopens agreed on the roster, board, selected handoff and
all 14 samples. A bundled dispatch replay used those inputs and
projected the captured macOS Agent order onto the rule's traversal.
It selected Hornibrook and slot 25, consumed all 14 samples and
requested the same named attempt time. The rule's deadline method
returned the observed 16:00 successor. This comparison checks the
decision with the captured inputs. The retail queue transfer was
observed on callback return. `npc-mission-dispatch-contract`
covers standalone rule selection and recurrence on synthetic inputs.

The final callback, type 2 at `0x100143d10`, was due at midnight on
14 March. Generator `0x100104200` used Player rank 1 and selected theft.
The company selector rejected five entries from a 127-slot pool before
selecting Smart Networks. The ALL branch selected Excel Labs' LAN at
`104.311.772.736` from 114 candidates. The different owners admitted
the theft constructor at `0x100106d80`. These reads used macOS Ghidra
revision `1792887617858:aebc3458:3`.

The constructor added nine SOFTWARE files totaling 95 GQ to the eight
existing source files. The source bank grew from 107 to 147 GQ and the
shuffle packed all 17 files into it. The new Smart Networks File Server
at `107.891.882.455` had an empty 100 GQ bank and one security-3
temporary account. The 10,500-credit offer had a Contact maximum of
11,550, difficulty 7 and both rank thresholds at 7. It linked the
source before the delivery server and entered at the head at 05:27:26
on 25 March. All 31 existing offers kept their order. The cursor
advanced from 97,392 to 97,702. The successor was due at noon on 14 March.

A standalone `MissionGeneration::generate` replay used the observed
rank, employer choices, source bank, clock and constructor samples.
It projected the selected companies and host into a smaller world
with a synthetic board, land mask and 2,500-word resource. The replay
preserved all six employer draws and adapted the macOS address and
temporary-name draw order. It translated the 128 sparse shuffle
draws into 34 dense draws that reproduced the effective swaps. The
result consumed 216 adapted samples and matched the offer terms,
objective, links and insertion position. It matched all 17 source
files in order, their memory positions, the final capacity and the
new delivery server's address, coordinates, account scope and empty
bank. The generation rule returned the same noon successor from the
stored deadline. The projected candidate survived a standalone
save-record round trip.

`all-theft-generation-contract` checks construction on synthetic
inputs. This callback comparison leaves the full retail indexes, map
and credential values outside its scope. The first cold-reopen sweep
has focused replays for all four callbacks. The default opening stream
and continuous saved-world replay remain separate acceptance work.

###### The next seed-7 sweep and the saved TraceTransfer attempt

Starting from the same macOS 1.6.9 reopen, the first sweep assigned the
7,000-credit Compusoft TraceTransfer to John Hornibrook. A save at
05:27:26 on 25 March retained the queue head and the 09:00 on 7 March
named attempt. A fresh process loaded both. The saved queue head named
Gareth White and linked bank `287.831.26.918`, account 6256064.

The next uninterrupted sweep ran at 05:27:29. Its first callback was
Hornibrook's attempt at cursor 98,221. The native named event at
`0x100140900` resolved the Agent and called the attempt at `0x1000d0cc0`.
The kind-3 head went straight to destruction and queue removal at
`0x1000d0da0` and `0x100035010`. Both reads used revision
`1792887617858:aebc3458:3`. The callback retired the only assignment
without drawing. The 15 accounts, balances, loans and log pairs in the
linked bank, the computer logs, the Agent's rank, and the sampled
board, news and pending queue fields agreed across callback entry and
return.

The native cold resume also consumed the head without drawing. Its
first sweep ran two seconds earlier and started from the load seed
again. Saving and cold-reopening after the resumed sweep kept the head
absent and preserved the ordered deadlines and sampled board and news
fields. In the standalone `npc-mission-attempt-contract`, a typed
TraceTransfer head survives reopening and waits at equality. Three
tied named events then consume the financial head, run the following
investigation and visit the empty queue. An isolated attempt checks
whole-candidate equality after accounting for the removed financial
head.

The following native type-6 dispatch chose the same 5,900-credit Beta
Software TraceTransfer in both runs. The uninterrupted sweep assigned
board slot 24 to John Cadwallader, due at 19:00 on 7 March. The cold
resume assigned slot 25 to Tim Lock, due at 20:00. The bundled
`missions.npc-dispatch` rule replayed both captured rosters, board
orders and all 14 draws per callback. It matched each Agent, board
slot and deadline, and both recurring deadlines at midnight on
8 March.

The cold loader reset the world-update deadline. A second reopen
advanced the clock by two extra seconds and discarded 858 raw libc
samples before calling World::Update. The resulting sweep ran at the
uninterrupted time of 05:27:29 from cursor 97,702. All 710 samples
matched by call site and value. The four callbacks matched by kind,
stored deadline and entry and return cursor. The saved queue order,
sampled board and news fields, and Hornibrook's attempt observations
also matched. With only the clock aligned, the dispatch still chose
Lock. With only the draws aligned, it chose Cadwallader but the board
projection still differed. These controls compare the native
continuations. The standalone attempt and dispatch comparisons are
complemented by the [reset and backfill replay](#second-sweep-security-reset-and-named-file-backfill).

###### Second-sweep security reset and named-file backfill

The aligned macOS 1.6.9 sweep at 05:27:29 ran the reset due at 16:00 on
7 March. The breach handler at `0x1000f6e80` processed Ed Nash's type-2
connection at slot 3 on `608.884.930.14`. Both copies went from suspicion
2 to 3. The recent and current-period counters each rose from 0 to 1.
The sole draw at cursor 98,222 scaled to 80, above the investigation
cutoff. The reset left the board, news, password records and the
already cleared format marker as they were. The successor was midnight
on 8 March.

The type-2 backfill due at noon on 14 March selected single-file deletion
for rank 1 and MAF Labs. The selector at `0x10012f380` rejected two of
the 38 available targets because their Proxies were running. It then
selected Cyberlink Plc's Internal Services at `327.907.473.413`.
The constructor at `0x100107c40` inserted the unencrypted 2 GQ
`Cyb-data-85700` at sparse slot 55. The file bank stayed at 103 GQ.
The new offer led the board with difficulty 2, both thresholds at 2,
payment 1,600 and a Contact ceiling of 1,760. Its sole link was the
source. The existing 31 offers kept their order. The callback consumed
176 draws and scheduled midnight on 15 March. Native reads used
revision `1792887617858:aebc3458:3`. A fresh native process retained the
paired log state and counters, the offer, all 16 files and their
placements, and both deadlines.

A standalone probe ran the two captured callbacks through
`GameSession::prepareWorldUpdate` with the saved clock and their relevant
state in a smaller world. It represented the employer and target draws
at their projected indexes, preserved both Proxy rejects, and translated
the 128 sparse shuffle samples into 32 dense samples carrying the four
effective swaps. Over 81 adapted draws it matched the breach counters,
both log copies, the lack of a news or investigation addition, the
offer's terms and leading position, all 16 occupied file positions and
both deadlines. The result survived standalone save and load.

The probe used the [macOS single scheduler pass](#testing-the-second-pass-on-matched-opening-prefixes).
The default two-pass build admits the overdue successors in the same
update and needs the next draw stream. This comparison preserves the
two callback outcomes on captured inputs. The native world indexes,
other callbacks and the default continuous stream remain outside the
projection. The local contracts are `security-reset-contract`,
`trace-admission-contract` and `mission-generation-contract`.

###### Standalone inquiry on the first menu sweep

A synthetic opening provider schedules the inquiry for midnight on 24 March.
It consumes the usual deadline draw and leaves the bundled calendar and
inquiry callback selected. The deadline is pending when warm-up ends. The
first menu update advances the clock by one second and runs the inquiry
while the Player is still unregistered.

`campaign-startup-contract` verifies both Agent roles, the lead's home
challenge, the dated bulletin and the scene 3 deadline. It registers the
Player, selects a gateway and publishes the first save. Reopening retains
the entire world, including the phase, deadline and RNG. This exercises
the ordering seen in the seed-7 macOS capture on a separate standalone
world.

###### Social Security record order across builds

The six captures each supplied the five native draws for the first 80
Social Security records. With these inputs, the shipped Lua generator
requested the five Linux bounds in order and matched the fields computed
using Linux's [bounded arithmetic](#bounded-draw-arithmetic-across-builds).
The birth year check used supplied ages. A fresh windowed seed-7 capture
matched the 56,177 draws before HUD label creation. At the start of the
first warm-up sweep, all 80 stored identifiers, birth days and months,
and both statuses matched the macOS replay in database order. The bank
also held three access accounts without a Personal Status field.

| Seed | Different birth days or months | Different identifier values | Deceased records |
| --- | ---: | ---: | ---: |
| 7 | 76 | 64 | 15 |
| 42 | 76 | 53 | 19 |
| 123456 | 76 | 61 | 20 |
| 161803 | 78 | 59 | 17 |
| 271828 | 78 | 57 | 9 |
| 314159 | 74 | 63 | 19 |

Both arithmetic replays put the same people in the same lexical identifier
order for every seed. The matching Personal Status values give the two
mission filters identical ordered cohorts. Each replay consumes five draws
per record. The comparison covers matched Social Security inputs. The later
criminal, academic and financial calls have separate replays above.

##### Loan interest on the gateway picker

The macOS type-9 callback at `0x1001460e0` reads the Player's account list
at `Player+0x108` and its count at `+0x128`. It uses the bank and account
number to find each loan. The pinned Linux handler at `0x0816c590` follows
the same account list. On the public page, the first live type-9 visit
found no Player account and advanced the deadline by 30 days.

After registration, the probe invoked the saved type-9 callback from
the debugger while gateway page 4 was active. The 3,000-credit loan
became 3,050, the inbox gained one interest notice, the callback queued a
deadline 30 days after the old one, and the RNG cursor stayed at 95,062.
Invoking the callback ahead of its deadline isolates the account and menu
boundary. Standalone passes the registered accounts to the selected
interest rule on live menu sweeps after registration.

##### HUD label draws before warm-up

The macOS New Game routine at `0x100010b00` calls interface setup
at `0x100018fd0` before the first world update. That setup skips the
HUD when `game_firsttime` is 1. On the live registration path with
the flag at 0, the first 55,915 draws match the controlled opening.
The next three, at `0x1000440b6` with bound 8, place HUD map labels
before the first computer update. The first file gate moves from
draw 55,916 to 55,919. Ghidra revision `1792887617858:2b0e7620:3`.

A repeat in a windowed process changed the flag to 1 immediately before
the same New Game action. All 86,354 draw records through New Game
return matched the earlier controlled capture. The first difference
in file or log decisions appears at gate 294 of the first computer
sweep. The 216th running computer's log gate returns 219 without the
HUD draws and 0 with them. The live opening requests a log there.

##### Map layout draws between opening sweeps

On macOS, the world-map update at `0x100043870` checks for changed links
through `0x1000432c0` before running label optimization at `0x100046480`.
Label creation and initialization request a fitting position at
`0x1000440b6` and `0x1000460fe`. Each proposal draws a label at
`0x1000464f7` and a position at `0x1000466b6`. A non-improving move
also requests a uniform sample through `0x10011ac50`. The Linux
world-map update at `0x08084b30` calls its equivalent partial layout at
`0x08088a60` before its repaint check. Both index and uniform draws use
the same libc RNG as the world. Ghidra revisions
`1792887617858:2b0e7620:3` and `1792877132011:57ded7a6:28`.

The two windowed macOS traces above contain identical draw records.
The map accounted for every draw in these two gaps.

| Draw use | After sweep 1 | After registration |
| --- | ---: | ---: |
| Label creation | 0 | 6 |
| Layout initialization | 3 | 6 |
| Proposed label | 280 | 420 |
| Proposed position | 280 | 420 |
| Uniform sample | 262 | 394 |
| Total | 825 | 1,246 |

The first set of proposals drew from three labels, and the second drew
from six. A diagnostic replay fed the current computer-activity rule
the recorded running computers' file-presence prefix. It applied the
macOS bounded draw to raw values from two cursors, one immediately
after layout and one at the start of the gap. All earlier gates in
each replay stayed closed. With the earlier cursor, sweep 2 requested
a log on its 65th running computer at gate 86. Retail skipped that
request. In sweep 8, retail requested a log on its 61st running
computer at gate 82, and the earlier cursor skipped it.

This comparison isolates the effect of the draw cursor on the first
changed gate. It uses synthetic computer inputs and stops there. The
current [standalone layout](map-label-layout.md#standalone-boundary-and-deliberate-differences)
uses an independent UI seed. Full opening comparison still needs to
account for map draws, world construction and scheduler differences.

### Monthly company growth

In the pinned Linux x86 program, `ScheduleStartingEvents` at `0x0816b5a0`
inserts type 1 at the opening date, before the rank-weighted type 2 event.
`NotificationEvent::ApplyMonthlyGrowth` at `0x0816d050` walks the company
index in root-left-right order via `0x080b2430` and `0x080b23b0`. At each
company it calls [`Grow(30)`](ordinary-missions.md#company-stock-initialization)
and then `Company::VaryGrowth` at `0x08102d10`. The latter applies
`ApplyVariance(growth, 20)` at `0x08143e10` to the signed growth field
at +0x180. The stock rule takes the month from the actual world date.
The successor uses the previous deadline's time of day and day one of
its following month. Revision `1792877132011:57ded7a6:3`.

The [selected recurrence](../content/world.md#monthly-company-growth)
uses saved histories and the session's RNG.

#### Comparing the first growth callback

In the macOS 1.6.9 build, type 1 calls `0x1001439b0`. It extracts the
company tree in left-root-right order through `0x100070b00`, then calls
`Grow(30)` at `0x1000d3560` and `VaryGrowth` at `0x1000d3670` for each row.
Both read the signed growth at +0x184. The quote and growth variation each
consume 12 draws through `0x10011ae30`. Between them, `Grow` fills preceding
zero quotes backwards, wrapping at January, with one size-bounded draw per
slot through `0x10011ac10`. The current month's quote is always positive,
so the scan fills at most 11 slots. Revision `1792887617858:2b0e7620:3`.

At seed 123456, all draws 56,432–60,385 in the macOS opening trace split into
127 quote and growth pairs with intervening backfill draws. A standalone
probe bracketed the same phases for each company. Its opening matched the
earlier standalone trace's requested draw ranges and phase boundaries.

| Companies by backfill during type 1 | macOS | Standalone |
| --- | ---: | ---: |
| No preceding quotes filled | 41 | 37 |
| One quote filled for positive size | 4 | 6 |
| Three quotes filled for positive size | 0 | 1 |
| Eleven quotes filled for positive size | 0 | 1 |
| Eleven quotes filled at size zero | 82 | 82 |
| **Total backfill draws** | **906** | **922** |

Backfill accounts for the entire 16-draw difference. Both runs made 3,048
quote and growth draws. The four positive macOS backfill bounds were 3,
5, 5 and 11.

The macOS construction trace contains 45 stock initializations before the
first sweep, each with eleven backfill draws. Recomputing those quotes
with the native bounded draw gives 41 nonzero January quotes. The other four are zero and each
has a nonzero December quote, predicting one backfill each when type 1
updates February. The standalone probe read all 127 histories before growth.
Their preceding zero runs predict every backfill, including 20 draws for
positive-size companies. Of those 20, 17 are for bank companies. Both runs
used February for stock initialization and the first growth event.

A separate probe replayed all 3,954 macOS draws through the standalone
monthly rule on 127 synthetic company states in captured draw order. The
fixtures used the known backfill bounds and preceding zero runs. For rows
without backfill, the fixture used an arbitrary positive size and filled
history. The resulting size, growth, month and all 12 quotes matched an
independent calculation of the captured macOS routine on those same inputs.
This verifies the observed backfill shapes and their numeric results on the
fixtures. The [retail replay below](#matched-retail-company-growth-replay)
uses the actual histories at both monthly callbacks.

The next macOS growth sequence uses draws 65,762–68,809. Those 3,048 draws
repeat the variance call sites for 127 quote and growth pairs without any
backfill call. The standalone March callback uses draws 63,450–66,497
with the same counts. The newly positive February quotes stop the backward
scan at its first slot in both runs.

#### Matched retail company growth replay

A windowed LLDB capture at seed 123456 reproduced all 86,354 macOS 1.6.9
draw records. At `0x100143ac7`, `0x100143acc` and `0x100143af0`, the probe
read each company immediately before Grow, after Grow and after VaryGrowth.
The twelve quotes start at object `+0x08`. The month index, size and growth
are at `+0x38`, `+0x17c` and `+0x184`. The probe associated the three
reads with the same company and draw cursor. Ghidra revision
`1792887617858:2b0e7620:3` confirms the call order and field accesses.

Both events visited the same 127 company objects in the same order. Every
company's February size, growth, month index and quote table carried over
to the March callback. The February event took 3,954 draws, including 906
backfills. The March event took 3,048 draws, with each preceding February
quote already nonzero.

A standalone probe replayed the captured input fields and raw draws through
the base stock and monthly growth rules. The individual replays matched
the size and quote table after Grow and the growth field after VaryGrowth
for all 254 visits. The batch replay used synthetic names to preserve each
captured macOS traversal position. It consumed both complete draw streams
and matched every final row. The base cadence produced the March 1 and
April 1 midnight deadlines found in the native queue. Normal standalone
scheduling still uses the Linux name-tree traversal, and the two openings
can reach these callbacks with different starting company histories.

##### Carrying company histories through warm-up

A windowed macOS 1.6.9 run reproduced all 86,354 random draw records.
The probe identified each company by the name at object `+0x3c` and
read the same 127 histories again on return from New Game. The world
company tree starts at `+0x3c0`. The growth callback at `0x1001439b0`
passes its root at `+0x3c8` to `0x100070b00`, which reads the company
pointer at node `+0x20`. Ghidra revision `1792887617858:2b0e7620:3`.

The shared opening replay seeded each named company once, before the
February growth callback. At each recorded dispatch it applied
`applyMonthlyCompanyGrowth` in the observed macOS order and checked
size, growth, quote month and all twelve prices for every company.
All 127 February results supplied the March inputs. The two calls
consumed the full 7,002 captured draws. After March, the retained
histories matched the native snapshot on return from New Game.
The shared save and reopen preserved those histories, the 1 April
midnight successor, and the previously matched board, files, logs,
accounts and pending NPC attempt.

The replay uses a captured starting stock state and projects the
127-company cohort into the macOS traversal order for each callback.
Companies used only by the shared fixture keep placeholder stock
slots. The native snapshot was taken one second after the cutover in
the shared replay. The [continuous comparison](#carrying-accounts-company-histories-and-the-schedule-through-the-first-save)
checks both callbacks and their retained histories on the generated world.

#### Tied monthly growth callbacks

A windowed macOS 1.6.9 run staged two type-1 events on a private copy of
the seed-123456 first save. After reloading, the scheduler at `0x1001427f0`
left both pending at equality. One second later it ran both callbacks and
queued two successors for 1 April at the original time of day. It retained
the other events in order. The probe compared this batch against two direct
calls to `0x1001439b0` on the same saved inputs, processing date and RNG seed.
Each call drew 3,048 values. Both paths agreed on the size, growth, quote month
and all twelve quotes for all 127 companies. The second call changed at least
one of those fields on 42 companies relative to the first call's results.
The batch's histories and queue survived reload. Ghidra revision
`1792887617858:aebc3458:3`.

The standalone `monthly-company-growth-contract` reopens a tied batch on
a synthetic world and checks both applications against an independent
calculation for the same processing month. It checks the final RNG, both
successor dates and sequence IDs, and reloads the result.

### Recent-hack notification

In `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`
(SHA-256 `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`,
revision `1792877132011:57ded7a6:3`), `ScheduleStartingEvents` at
`0x0816b5a0` seeds type 5 for day 1 of the following month at 01:01:01, ahead
of the equal-date type-7 event. `NotificationEvent::CheckRecentHackCount`
at `0x0816c330` visits the world computer index. It advances the event's
stored run date by seven days when its day is below 22, or sets it to the first
day of the following month at 01:01:01.

`Computer::UpdateRecentHacks` at `0x0810a910` branches on the current world
date. On day 1 it moves the counter at +8 into +0xc and zeroes +8. Otherwise
it subtracts the signed +0xc counter divided by four, truncated toward zero,
from +4 with 32-bit wrapping. Both branches clamp negative values at +4 and
+0xc to zero. This path consumes no RNG and emits no text.

[SessionSecurity](../../src/game/session_security.cpp) visits the captured
canonical computer cohort. The selected
[world.recent-hacks](../content/security.md#scheduled-recent-hack-updates) rule
updates each host's saved counters and chooses the successor. The focused
schedule check uses synthetic counters, calendar boundaries, a replacement
provider across restart, and a callback failure after staging a computer.
It checks the occurrence text selected for deletion news. The
[Internal Services reader](../content/services.md#internal-services-news-reader)
renders a saved deletion report after either the default decay or a
replacement that retains the higher count.

#### Matched retail recent-hack replay

A windowed macOS 1.6.9 capture at seed 123456 read the signed counters at
computer offsets `+0x08`, `+0x0c` and `+0x10` immediately before the call
to `0x1000da9f0` at `0x1001441c2` and after its return at `0x1001441c7`.
The routine uses the current world day for the rollover. The parent
`0x1001440c0` uses its stored deadline for scheduling. Ghidra revision
`1792887617858:2b0e7620:3` confirms both reads. The capture reproduced
the earlier 86,354 raw random draws byte for byte.

The four callbacks visited 389, 389, 390 and 390 computers. Across those
1,558 visits, ten input rows were nonzero and belonged to three computers.
On March 1 one row changed from `(1, 1, 0)` to `(1, 0, 1)`, in recent,
current-period, previous-period order. The later weekly passes kept their
counter values because every previous-period count was zero or one. All
four events consumed zero draws. The queued successor after the final
pass was April 1 at 01:01:01.

A temporary standalone probe supplied those counters and actual world dates
to `updateRecentHacks` and used `recentHackDeadline` with the stored
deadlines. The base rule matched all output counters and all four successors
and left the RNG unchanged. The separate standalone opening had no counter
changes on its own inputs. The
[native counter origins](#retail-attempt-effects-and-breach-counters) trace
all three increments to breach processing of NPC attempt logs.

#### Tied recent-hack callbacks

A windowed macOS 1.6.9 run staged two type-5 events with the same deadline in
copies of the seed-123456 save. Both persisted across reload and waited at
deadline equality. Dispatch on March 15 updated the weekly decay twice. One
computer went from `(56, 20, 4)` to `(54, 20, 4)`, and each event queued a
March 22 successor at 01:01:01. Dispatching a tied March 29 pair just after
midnight on April 1 ran two rollovers. The same input became `(56, 0, 0)`, and
both successors were due on April 1 at 01:01:01. The second callback used the
first callback's output. The capture checked all 396 computer rows in each
case and confirmed that the successors survived a second reload and that
neither pair advanced the RNG.

Ghidra revision `1792887617858:aebc3458:3` of `/macOS/Uplink` confirms the
stored deadline read in `0x1001440c0` and the dispatch date read in
`0x1000da9f0`. The standalone schedule check covers both cases, including
separate successor sequences and retention of the unrelated queue entries.

### Monthly membership fee

On the pinned Linux x86 program at revision `1792877132011:57ded7a6:3`,
`ScheduleStartingEvents` at `0x0816b5a0` inserts type 7 for 01:01:01 on the
first day of the next month, after the equal-date type 5. The callback
`NotificationEvent::PayUplinkMonthlyFee` at `0x0816ba40` visits the Person tree
in root-left-right order via `0x080ac930` and `0x080ac8b0`. It debits 300
credits and sends a notice only when the signed Uplink rating at Person+0x20c
is positive. `Date::AdvanceMonth` at `0x08121070` advances the previous
deadline by one month while retaining its day and time.

`Person::ChangeBalance` at `0x08164610` uses the selected current account.
An empty account list returns before the debit, but the fee callback still
sends the notice. A nonempty list with an unresolved selected account fails.
`BankAccount::ChangeBalance` at `0x08107ff0` wraps the signed balance and
appends a type-1 log at the actual world date. The overdraft branch is
[Player-only](fines.md#player-balance-change-candidates) and runs before
the monthly notice. `Message::Send` at `0x08163620` stamps the actual world
date and resolves the recipient by name. `Person::GiveMessage` at
`0x081645f0` appends to the recipient's queue. The Player and Agent wrappers
process attachments and links, which the fee notice does not carry.

At seed 123456, a macOS 1.6.9 capture inspected all 127 rank checks at
`0x100145230`. The March event was due on 1 March at 01:01:01 and ran
at 04:43:01. Thirty non-Player recipients with positive rank had a
current account. Each balance fell by 300 credits at `0x1000d7d80`.
The log append at `0x1000ea880` added one visible and one original
type-1 entry dated at dispatch. Both copies had source `unknown`,
the account holder as owner, zero suspicion and the fee receipt.
`Message::Send` at `0x10013b8d0` stamped the same dispatch date and
reached the Agent handler at `0x1000d0070`. That handler called the
inbox append at `0x10013c300`. The capture checked the new tail and
one additional message for each recipient. The Player's rank was zero.
The event consumed no draws and its successor was 1 April at 01:01:01.
These reads used revision `1792887617858:2b0e7620:3`.

[The standalone rule](../content/financial-world.md#monthly-membership-fee)
uses the saved actor order to reconstruct the native name traversal. It
uses existing C++ account and inbox owners. The English notice uses standalone
wording, with the charged amount as a catalog argument.

A temporary standalone probe used each captured payer's rank, starting
balance, prior log counts and inbox length, with standalone identities and
placeholder prior entries. At the captured date, the default callback
matched all 30 ending balances, paired log counts, appended log fields
and notice delivery counts and dates. The Player account and inbox stayed
unchanged. The probe confirmed that the default rule preserved the RNG
state and computed the same successor deadline. All captured payers had
funded accounts.

[The membership check](../../tests/membership_fee.py) compares default and
replacement charges across two due dates and a fresh process. It verifies
selected accounts, accountless notices, overdraft fines and late failure
rollback. An English catalog overlay changes the rendered mail while the
saved NPC receipts and the continued world match uninterrupted play.

#### Tied fees with an overdraft and an accountless member

The macOS 1.6.9 monthly callback at `0x1001450e0` calls the balance
routine `0x10013c440` before sending the notice through `0x10013b8d0`.
An empty account list returns from the balance routine. A Player debit
that leaves a negative balance reaches the fine factory at `0x10010e480`.
Ghidra revision `1792887617858:aebc3458:3`.

A windowed retail run staged two tied type-7 events on a private copy
of the seed-123456 save. The only positive-rank recipients were the Player,
whose selected account held 100 credits, and a person without accounts.
Both events survived reload and waited at equality. One second later,
the scheduler debited 600 credits in two transactions, appended two
paired receipts, and assigned two 500-credit fines due at midnight on the
seventh day. Both recipients received two notices from Uplink Corporation
dated at dispatch. The other member's account list stayed empty. The
account, fines, inboxes and both equal-date successors survived another
reload. The probe staged the ranks, balance and deadlines in the debugger.

`membership-fee-contract` covers the same due batch in a synthetic
standalone save, including the paired receipts, each notice's recipient
and processing date, and both successors from the original deadline.

## Mechanism, policy and publication

[SessionRandom](../../src/game/session_random.h) adapts only Common's portable
32-bit transition: xor right 13, xor left 21, xor right 11; multiply by 0xDEADBF03
with uint32 wrap for the output, then modulo the inclusive range width. Stored
state is the scrambled value before multiplication. A zero constructor seed
normalizes to one, matching source construction. This is not a saved-state reader;
future persistence must reject invalid zero state before construction.

Signed int32 bounds use a 64-bit difference/width, including the full signed range.
Reversed bounds throw before drawing. A singleton interval still consumes a draw.
The modulo mapping retains source bias; no std::random distribution, libc global
state, Lua math.random, wall clock, OSystem or recorder participates. Cross-platform
sequence stability is a defined contract, with actual platform execution reported
separately. Changing game-visible RNG semantics requires a new runtime contract.

[chooseSessionStartDate](../../src/game/session_start_date.h) takes a generator by
value, resolves `org.hackerelite.base:session.start-date`, validates its capability/
export and creates it through ContentSet::activate. The transient context exposes
only checked random/date operations, only while choose is active. Top-level host
calls are rejected. Its scope guard clears activation before error unwinding or
VM destruction; the synchronous instance cannot outlive borrowed locals.

Successful choice returns GameDate, the copied generator's final state and provider
metadata. Zero and values beyond uint32 are invalid session dates, even though
calendar zero is valid. Bad dates/ranges, wrong types, script errors, cancellation
or limits publish no result and leave the caller's RNG unchanged. There is no
fallback to a base rule, live model, filesystem write or automatic retry. Future
session creation must pass the generator after its earlier world draws and publish
both returned values only with the fully validated candidate.

Base [session_start_date.lua](../../packs/org.hackerelite.base/scripts/session_start_date.lua)
owns dates, daily/hour/minute rules and termination. C++ has no duplicate warmup
constants or loop. No display strings are added; the existing calendar catalogs
remain presentation-only. Custom providers can change policy through exactly the
same host API and cannot bypass result validation.

## Pack and compatibility contract

`session-start-date-v1` requires behaviors-v1. The selected behavior exports exactly
`choose() -> integer` and has null base state_schema. Hosts are
`random(minimum: integer, maximum: integer) -> integer` and
`date(year, month, day, hour, minute, second: integer) -> integer`.
Date fields use the M9a1 full-year, one-based calendar contract. Both hosts reject
arguments outside int32, and calendar construction also checks representability.
The script has no reseed, raw state, wall-clock or live clock operation.

Base 0.19.0 and runtime `org.hackerelite.lua-5.5.1.v19` identify the new behavior,
portable draw semantics and hosts. API 1, Lua/numeric patches and HEONBD01 stay
fixed. Current examples/fixtures update exact base dependencies. The new behavior
and runtime change gameplay identity; existing v18 checkpoints are not automatically
compatible or relabeled. M9b owns any explicit migration. Catalog-only edits still
preserve gameplay identity, dates and draws.

## Checks and limits

`session-start-date-contract` checks independent RNG vectors, singleton/full signed
ranges, zero-seed normalization, failed-range preservation, deterministic choice,
pre-cancellation and failure after a draw without caller mutation. The probe driver
compares six seeds with an independent Python expectation, checks native date bounds,
custom policy, February 30, selected-provider errors, eager host restrictions,
types/ranges, resource limits, capability/export rejection and translation-only
invariance. CI runs the same driver against installed ICU/base and the installed
session probe.

The date probe takes an explicit seed. Normal session creation acquires a
portable seed and saves the resulting RNG state after the warm-up. Restore
retains that state. `session-creation-contract` checks the four draws before
the world factories and the unchanged date-only path. `financial-opening-contract`
checks the prefix and the fixed-service draw vector that follows it, including
password-array retries before later locations and the bank cursor. Its gateway
placement case draws land within one pixel of the native localhost position and
checks the retry, the next address draws and the selected city's final position.
The case runs through scheduled delivery-server births using the opening's
supplied world source.
On synthetic assets, `session-startup-contract` checks
the warm-up, the first-save deadlines and insertion order for all nine
ordinary notifications, and saved world reopening.
[Replays of macOS opening draws](#replaying-independent-retail-seeds-through-startup)
document the adapters and the boundaries they reach. The paired Linux replays
match the draw stream and ordered notifications through the final unaligned
report at [seed 7](#seeded-linux-registered-ticks-through-act-6) and
[seed 123456](#independent-linux-unaligned-ending-at-seed-123456).
The [mission plan](../MISSIONS_PLAN.md#open-work) tracks remaining campaign
acceptance.
[Session opening](../content/sessions.md#session-starting-date-and-world-warm-up),
[startup driver](../../tests/session_startup.py).
