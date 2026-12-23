# Criminal authentication and Decypher lifetime

## Reference and scope

Read-only recovery uses /Users/alex/Uplink.gpr, exact program
/Linux/uplink.bin.x86, x86:LE:32:default/gcc, base 0x08048000, imported SHA-256
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Project/program metadata, imported hash and idle analyzed state were reverified.
There are 6,710 functions; revision 1792877132011:770c9b27:4 has no unsaved changes.
No Ghidra annotations, analysis changes or retail execution were performed.

The [criminal foundation](criminal-records.md#database-and-entry-dependency)
records database creation and entry pages. These reads resolve partial challenge
persistence, task/interface lifetime and numeric details required before opening
activation. Standalone storage and entry controllers are implemented below;
the purchased Decypher task and its bounded acceptance are implemented below.

## Authentication state

| Function | Address | Contract |
| --- | --- | --- |
| HighSecurityScreen::AddSystem | 0x0810ed50 | Append an option with its child page and security 10. |
| HighSecurityScreenInterface::Create | 0x0809b8c0 | Capture current remote security below 10 into an option whose child page equals the previous page. Existing completed options on a monitored computer start tracing. |
| HighSecurityScreenInterface::SystemClick | 0x0809c0e0 | Open the chosen child page on the current computer. |
| HighSecurityScreenInterface::ProceedClick | 0x0809bf40 | Compute max(1, all option security levels). Below 10 with a configured destination, set Valid/aggregate, open the destination, reset options and increment the high-security score. |
| HighSecurityScreen::ResetSecurity | 0x0810eb30 | Set every option to 10; its only direct caller is final Proceed. |
| UserIDScreenInterface::ProceedClick | 0x080b75b0 | A correct account sets its name/security and returns to its configured parent. Invalid credentials stay on the child page. Exact admin starts tracing. This child does not increment the high-security score. |
| CypherScreenInterface::ProceedClick | 0x08096ed0 | All 420 cells must be locked. Set Admin/1, then return to the configured parent. |
| RemoteInterface::RunScreen | 0x080ae120 | Reject a supplied computer different from the connected one. Destroy the old interface, retain previous/current page identity, create the new interface and show all tasks. It does not reset name/security. |
| RemoteInterface::RunNewLocation | 0x080aed20 | Destroy the interface, reset page indices and set Guest/10. It does not clear the computer's completed challenge options. |
| Computer::ChangeSecurityCodes | 0x0810ac40 | Rotate supported account passwords and re-enable systems; it neither visits high-security options nor resets their completion. |
| Connection::BeginTrace | 0x0811fe60 | Start only when not already tracing and the connected target has positive trace speed. Repeated completed-row requests do not restart an active trace. |

A completed password challenge at level 4 and cypher at level 1 produce final
level 4. An incomplete level 10 blocks final Proceed. The initial floor of 1 also
applies to custom zero-valued completed levels. Reconnect and credential rotation
preserve captured partial levels. Reentering HighSecurity can therefore start
Monitor tracing from an already completed option, without a new child success.
Only the matching previous child can update its row, and Guest/10 does not erase
an older completed row. Cypher-first and password-first entry retain separate
option levels. The capture happens when the parent interface is created, not
when its Proceed button is pressed.

The native bypass callbacks are separate paths. HighSecurity bypass 0x0809be70
sets Admin/1 and opens the destination without resetting options or incrementing
the score. Cypher bypass 0x08097000 sets Admin/1 without requiring locked cells.
Their existence does not authorize a free bypass control in the ordinary UI.

## Saved facts and transient state

| State | Native persistence | Standalone requirement |
| --- | --- | --- |
| Required child pages and completed levels | HighSecurityScreen Save/Load 0x0810ec40/0x0810ecb0 saves its option list; MenuScreenOption Save/Load 0x0810fdf0/0x0810fe90 saves page and security. | Body 22 preserves canonical requirements/levels independently of a UI or live grant. |
| Cypher configuration | CypherScreen Save/Load 0x0810ce20/0x0810cea0 saves next page and difficulty. | Keep difficulty separate from password difficulty; existing body 21 already does this. |
| Digits, cell locks/count and animation timestamp | Fields of the allocated CypherScreenInterface, absent from CypherScreen Save. RunScreen constructs a fresh interface. | Transient C++ presentation state, retired with its page. |
| Running task phase/work/target/window | TaskManager Save/Load 0x080dbaf0/0x080dbb30 writes/reads ID markers only. Interface Save/Load 0x08062fa0/0x08063010 invokes this owner. | Retain the existing transient-task restore contract. |
| Remote page indices and name/security | RemoteInterface Save/Load 0x080addd0/0x080aea80 saves them and recreates the page. | Existing standalone opening deliberately disconnects and retires grants. This is an adaptation, not native field omission. |
| High Security Hacks score | Player::Print 0x08165a40 names +0x358; Save 0x08165ad0 writes its four bytes; constructor 0x081664a0 initializes zero. | Body 22 preserves the optional signed score. New-player creation starts at zero; checked final publication increments known totals. Older uncaptured totals stay unknown. |

Final Proceed uses a 32-bit ADD at 0x0809c064. Native signed score overflow wraps;
a standalone implementation must avoid C++ signed-overflow undefined behavior.
The score advances once on final success, not once per child or reconnect.

The [standalone storage contract](../content/world.md#high-security-challenge-and-score-storage)
uses optional per-computer SessionSecurityChallenge vectors and independent
SessionState::highSecurityHacks. It represents supported child mechanisms by
semantic kind instead of native page indices. Null and known-empty requirements
remain distinct. Pure older decoding leaves both facts unknown. Selected
preparation and checked challenge publication preserve that distinction.

## Grid and presentation

The grid has 30 columns and 14 rows, indexed column*14+row. Constructor
0x080975f0 draws R(10) once per cell in that order and clears locks/count/time.
Create 0x08096b40 registers a 380x250 grid at 50,130 and Proceed at 350,380.
DrawCypher 0x08097200 uses font ID 6, the existing Medium role, nominal 11 pixels
and 8 points at 96 DPI as recovered in [font initialization](fonts.md).
Its x offset truncates width times a stored binary32 column/30 ratio. The y
baseline is y+12+truncate(row*height/14), without that intermediate binary32
store. At width 380, column 21 starts at x+265, not x+266. The x87 stores and
conversions at 0x080972df and 0x08097408..0x08097444 establish this distinction.
Unlocked digits are gray 0.6. Locked cells draw white digits over a quad with
brightness min(1, digit/10+0.2). At the recovered bounds, each quad is 13x18 at
the cell's x and baseline-10. Hover/press adds the outer white border.

CypherLock(column,row) 0x080969a0 marks an unlocked cell once, increments the
count and sets its digit to 9. Random CypherLock 0x08096d60 draws R(30), R(14),
retrying already locked cells; it draws nothing when all cells are locked.
Cycle 0x08096dc0 counts locked digits down toward zero. For an unlocked digit it
copies a right-neighbor '1' without a random draw when the current digit is not
'1'; otherwise it draws R(10). The last column's neighbor storage is the first
lock column, whose boolean bytes cannot equal ASCII '1'. Update
0x08096e70 cycles once only when lastTime+75 < current accurate time, then stores
a fresh truncated time. A new interface starts lastTime at zero, not creation time.

Update disassembly 0x08096e7f..0x08096ebb adds 75 as a wrapping 32-bit ADD,
compares the signed result with the accurate clock, calls Cycle once and samples
the clock again. It sets x87 truncation before FISTP into the signed timestamp.
Out-of-range storage uses integer indefinite under masked x87 exceptions.
EclGetAccurateTime 0x08177bb0 derives fractional milliseconds from gettimeofday;
the cycle gate must therefore admit 75.001 after zero, while rejecting 75.

[CypherGrid](../../src/ui/cypher_grid.h) implements these transient digits,
conditional draws, idempotent/random locks, countdown and sampled-clock updates.
Its seed constructor owns an independent Mersenne Twister UI stream; its bounded
callable constructor lets a presentation owner supply that same UI service.
No session, saved RNG, game clock, Lua host, principal or persisted field is
available to the model. Coordinates preserve column*14+row. The final column
always draws rather than interpreting native adjacent lock bytes as ASCII '1'.
The focused [grid contract](../../tests/cypher_grid.cpp) checks conditional draw
counts/positions, occupied-coordinate retries, completion/countdown, fractional
and fresh-sample deadlines, no catch-up and signed timestamp conversions.
HighSecurityPage renders these cells with the Medium text renderer in the
clipped bounds supplied by the [Lua form](../content/software.md#cypher-view).
The [entry check](../../tests/criminal_entry.cpp) observes bright and dark
locked quads, unchanged gameplay state and retired controls and proofs.
It does not establish native executable pixel equivalence.

Prepared CypherGrid::Locks snapshots clone the seed constructor's owned UI RNG,
cells and count without changing the source. Accepted snapshots preserve native
column/row retries and digit 9, then publish cells and the continued RNG stream
by swaps. A weak source scope and nonwrapping revision reject foreign, retired
or changed grids. Animation and direct locks invalidate older snapshots; unchanged
ticks and idempotent locks do not. Discarded preparations consume no source RNG.
Injected random callables may borrow external mutable services, so their staged
locking is explicitly unsupported. Direct callable-driven operations remain
available. This C++ transaction adapts native immediate cell mutation so later
task/world/view preflight can fail before accepting cells. It adds no rule,
gameplay RNG draw, saved state or authority.
The grid check compares staged and direct seeded streams through later locking
and animation, and checks discard, stale/foreign/consumed/moved commands, source
expiry, full counts and borrowed-source rejection. HighSecurityPage's tool helper
and Decypher task publication use the same prepared operation.

These choices use native global NumberGenerator randomness. Game::LoadGame
0x0805b270 reseeds libc rand from time. The standalone presentation owner uses
a separate C++ UI RNG for digits and lock positions, as other UI randomness
does; it must not consume saved gameplay RNG according to frame rate or reveal
history. Lua work/variance still uses session RNG. This adaptation prevents a
claim of complete native UI/global-RNG stream equivalence.

## Entry navigation

HighSecurity SystemClick 0x0809c0e0 reads the selected option's configured child
page and calls RunScreen on the same computer. UserID Create 0x080b69b0 registers
the name/code inputs, Proceed, known-code rows and targeting image. Cypher Create
0x08096b40 registers its matrix and Proceed. Neither Create registers Back or
Cancel. Successful child Proceed returns to its configured parent; failed
credentials or an unfinished grid stay on the child page. The BackClick found
at 0x0808f850 belongs to CompanyInfo, not these entry forms. This inspection does
not establish global keyboard navigation; it does not justify adding a child
Back/Cancel control.

RunScreen 0x080ae120 rejects a supplied different computer, removes/deletes the
old interface, updates previous/current page, creates the destination and shows
all tasks. It retains the remote identity. Standalone controllers must prepare
the destination before publication and retire callbacks/scopes with the old
page. Reopening a cypher creates fresh digits, locks and animation time, while
canonical captured challenge levels remain independent.

RunNewLocation 0x080aed20 normally calls Create without SvbShowAllTasks. Its
offline/private error branches subsequently invoke RunScreen, which does show
tasks. A connection change alone is therefore not evidence that native reveals
a hidden Decypher. Preserve the recovered RunScreen boundary when testing
hidden work and wrong-page retirement.

GenerateGlobalCriminalDatabase 0x0815e470 supplies welcome page 0, parent 1,
UserID 2 and cypher 3, with both children returning to 1. The parent opens menu
4. Search Records opens 7 at level 10; View Logs opens 6 at level 1; Security
opens 9 at level 1. Native welcome/body/child/menu strings map to the English
remote.criminal.* catalogue. The C++ role router uses canonical facts rather
than this native fixed address or display name.

Parent Create 0x0809b8c0 positions the title/subtitle at 80,60 and 80,80,
option titles at 30,140+40*i and statuses at 335,140+40*i. Either row control
opens its child. SystemTitleDraw 0x0809c1f0 draws two width-2 lines at y+10 and
y+15. Unsatisfied lines use 0.2/0.2/0.7 and white text; satisfied lines use
0/0/0.3 and gray 0.5 text. It ignores hover/press. Proceed is at 335,350 and
uses the three proceed bitmaps. Its registration occurs inside the option loop;
standalone custom empty requirements deliberately retain Proceed to reach
their selected finish rule. The default two-row layout is unchanged.

[HighSecurityPage](../../src/app/high_security_page.h) and RemoteComputerPage
handle the challenges. Desktop prepares and draws the destination, including
the [pack menu](../content/software.md#criminal-entry-presentation), while
the original source controls remain registered. It commits the checked child
or final command before retiring the source. Weak proofs cannot keep an old
page's SDL resources or controls alive. Failed status or menu preparation leaves
the original page, identity, levels, score and Login/trace state intact.
Task reveal uses Desktop's existing attachment and raising pass before the next
task dispatch, matching RunScreen's show-all boundary.

The [menu journeys](../../tests/lua/scenarios/criminal_menu.lua) exercise default
and custom grants, permissions and child return. The [entry check](../../tests/criminal_entry.py)
covers incomplete challenges, incorrect passwords, preparation rollback,
fresh same-ID cypher replacement,
retired scopes, hidden task reveal and separate-process disconnected restore
without storage writes. Its optional --capture and --retail paths inspect the
standalone renderer with local retail assets on macOS. Purchased Decypher work,
physical input, audible output and native executable parity are outside this
check. Normal criminal opening prepares canonical roles through the
[opening contract](criminal-records.md#normal-session-opening).

## Remote Security settings

In the same Linux retail x86 ELF, `SecurityScreenInterface::ScreenID`
(0x080af6d0) returns 17. `WorldGenerator::GenerateGlobalCriminalDatabase`
(0x0815e470) routes its level-1 Security menu entry to page 9 of that type.
It creates a proxy and monitor with level 1 at 0x0815e54d and 0x0815e56d.
`WorldGenerator::GenerateInternalServicesMachine` (0x08159230) puts a level-1
Security entry on the company Admin menu and uses screen type 17 on page 5.

The Uplink Internal Services constructor at `0x0815f5e0` adds Proxy, Firewall
and Monitor at level 5 in that order. Its administrator menu 2 routes
Access Security to page 9 at threshold 1. The page has screen type 17 and
next page 2. The shared Close callback at `0x080b0330` passes the current
computer and configured next page to RunScreen. These static reads used
Ghidra revision `1792877132011:0c9fe5fc:41`.

`SecurityScreenInterface::Create` (0x080afd60) puts each device's type, level
and status in separate fields. At 0x080aff31 it reads the level from device
offset +0x08 and passes it to `snprintf` with the `level %d` string at
0x081a0b05. The native Close callback returns to the source menu. Create registers
`StatusClick` (`0x080b03f0`) for the device row. The callback resolves the
current page's computer and its indexed system. An absent computer or slot
asserts. A running Proxy denies the action before any mutation.
`Security::IsRunning` (`0x0811e310`) requires a matching type with its enabled
flag set and its bypass flag clear.

`SecuritySystem::Enable` (`0x0811f620`) and `Disable` (`0x0811f630`) change
only the enabled flag. After flipping it, StatusClick checks whether any
Monitor is running. If one is, `Connection::BeginTrace` (`0x0811fe60`)
requests a trace when the target has a positive trace-action value and a trace is
not already active. It preserves an active trace. StatusClick clears the
page's refresh timestamp after an accepted toggle. `SecuritySystem::Save`
(`0x0811f760`) stores the enabled and bypass flags independently.

Read-only inspection used `/Linux/uplink.bin.x86`, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`
and Ghidra revision `1792877132011:0c9fe5fc:15`, which already had
unsaved annotations. No native execution was used for this check.

The [standalone view](../content/security.md#remote-security-view)
uses one status button per device and keeps names and levels passive.
The original registers all three fields for the same action. A read-only
check at revision `1792877132011:0c9fe5fc:47` confirmed those bindings,
the Close destination and the running Proxy and Monitor checks.
The [toggle contract](../content/security.md#administrator-device-toggles)
describes the selected rule and checked publication.

## Decypher work and screen lifetime

SetTarget 0x080bce80 acts only in idle phase and only for CypherScreen object ID
42. It moves the controls for 1000 ms to the clicked grid's right edge minus 300,
bottom edge, then computes ApplyVariance(truncate(difficulty*42),15), clears work,
starts monitored tracing, reveals Decyphering... and enters work phase. There is
no movement-completion wait before admitted work.

Tick 0x080bc680 first requires its own interface to be visible. Idle does nothing.
Work reads the current remote interface and requires ScreenID 26. Another screen
type retires the task; a missing interface is a native assertion. The task retains
no original computer/screen pointer for this check. Same-class replacement can
therefore direct the old work/total to the new current cypher. Preserve that
observable binding with checked current-page transactions, without retaining a
stale pointer or silently adding original-endpoint cancellation.

Each admitted work tick adds truncate(CPU units * installed binary32 version).
Disassembly 0x080bc76f..0x080bc7a3 performs the multiplication in x87 and changes
the control word for truncation, without a binary32 product store. Progress width
is truncate(work/total*120). For incomplete work, let p=truncate(work*100/total).
Lock random cells while locked*100/420 <= p, so the target count is
floor(p*420/100)+1, including one cell at zero percent. Completion locks all
remaining cells and enters terminal phase 2. The next visible admitted Tick
retires the task. Hidden work and terminal retirement both wait for visibility.
The [shared CPU admission](task-cpu-policy.md#arithmetic-and-timing-decisions)
remains strict >99 ms with no elapsed catch-up multiplier.

MoveTo 0x080bd0a0 moves existing controls and brings them forward; it does not
hide or pause work. ShowInterface 0x080bbec0 recreates missing controls and raises
them. RunScreen's SvbShowAllTasks 0x0817ad40 calls ShowInterface for every live
task. Screen replacement can therefore reveal a hidden Decypher before its next
admitted type check. Same-class retarget tests must control that ordering.
Close 0x080bc970 removes the task. Task constructor 0x080bd400 initializes idle,
zero total and zero work. Reopening a cypher creates a new grid, independently
of saved HighSecurity completion.

Work and progress instructions use the existing x87 numeric contract. The
partial-percent sequence is 0x080bc807..0x080bc850; lock comparison is
0x080bc860..0x080bc888. It computes locked*100/420 in extended precision and
compares inclusively to the stored integral percent. The selected rule below
implements these candidates. Actual CPU/controller checks and paid market/tool
entry remain implementation gates; recovery alone proves no gameplay or rendering
acceptance.

### Selected Decypher candidates

Read-only reinspection of SetTarget 0x080bce80, Tick 0x080bc680 and
ApplyVariance 0x08143e10 confirms the rule boundary. SetTarget loads difficulty
with FILD, multiplies by binary32 42.0 at 0x081a21ac and performs a truncating
signed-32 FISTP at 0x080bcf56 before ApplyVariance. Its percentage is 15.
Tick loads integer CPU units directly, multiplies by the installed binary32
version without a product store, truncates to signed 32 bits and adds with
wrapping ADD at 0x080bc7a3. Partial percentage multiplies completed work by 100
before dividing by required work and truncating. The inclusive lock comparison
uses binary64 constants 100 and 420 at 0x081a21b0/0x081a21b8. No binary32
work/ratio store is present. The decompiler's float casts do not establish such
a store. Variance uses the [recovered twelve-draw/live-final-sum contract](password-breaker.md#numeric-and-rng-ledger).

Zero-denominator percent conversion produces signed integer indefinite under
the recovered masked/truncating x87 profile. A negative required total combined
with smaller completed work can instead produce an incomplete integral percent
at or above 100. The native loop then keeps requesting locks after all 420 cells
are locked. CypherLock changes nothing at capacity, so that branch cannot
terminate. The default Lua provider rejects this unsupported arithmetic case
before publication rather than claiming completion or hanging. Normal positive
work retains the native inclusive threshold, including its first zero-percent
cell. This is a deliberate error-path adaptation; no native execution was run.

[DecypherRule](../../src/game/decypher.h) and selected tasks.decypher expose
owned target/work candidates through the [public API](../content/software.md#decypher-work-candidates).
Lua owns required work, variance/draw order, trace request, signed arithmetic,
completion and desired locked count. C++ validates supported count/range/phase
bounds, supplies scoped numeric operations and returns a copied RNG candidate.
Every query activates a fresh selected VM. There are no page, UI timing,
coordinate, live-authority or storage hosts. The following C++ coordinator
connects these candidates to purchased work.

The [rule check](../../tests/decypher.py) compares candidates with independent
rational binary80/binary32-store vectors, including every partial percentage,
zero CPU/version fractions, signed wrapping, integer indefinite, all-lock
boundaries and unsupported native loops. Target vectors compare required work,
trace and the final twelve-draw RNG state. Custom outcomes, fresh VMs, module
and invocation phases, malformed contracts/candidates, provider errors, budgets,
cancellation and discarded input RNG have separate checks. This establishes
candidate behavior; the task check below owns integration, and neither establishes
native gameplay parity.

### Task controls and targeting

CreateInterface 0x080bc300 registers title/icon at 265,450 with size 20x15,
border at 285,450 with size 120x15, progress at 285,450 with size 120x13 and
Close at 405,450 with size 13x13. The icon is software/dec.tif. Progress starts
at width 120 with Select target, and its tooltip is Shows the progress of the
decypher. Close uses the three close bitmaps and Close the Decypher (and stop).
No Go control or completion caption is registered.

BorderClick 0x080bc910 selects the task through SetTargetProgram. Both border
and progress use it. ClickCypher 0x08097120 passes the current ComputerScreen
and clicked grid to TaskManager::SetProgramTarget 0x080dbce0. That manager drops
selection and records the last target after invoking SetTarget, even if the
task ignores the object or is already working. Create/initial selection is
separate from later pointer following; a launched selected task can move away
from its creation coordinates before a frame is drawn.

MoveTo 0x080bd0a0 independently animates title to x,y, border to x+20,y,
progress to x+20,y+1 and Close to x+140,y+1. The initial progress/Close y is
450, so their movement starts differ from simply offsetting the title's path.
It raises all four controls. SetTarget's recovered duration is 1000 ms, with no
work wait. ProgressDraw 0x080bc9b0 uses width/100 as its color factor, doubles it
on hover, then draws green 1.5-factor, blue factor and alpha 0.6. Text uses font
ID 5 at x+5,y+3+height/2. BorderDraw 0x080bcb70 supplies normal/hover/pressed
gradients with alpha 0.85; hovered/pressed borders add a 0.3/0.3/0.7 outline.

CPU row Svb_column_click 0x0817c780 resolves the indexed task and calls
SvbShowTask 0x0817aea0, dispatching CreateInterface. CreateInterface returns
immediately when already visible. IsInterfaceVisible 0x080bbe30 checks the border
registration. Missing controls are recreated at the initial bounds with Select
target and width 120; retained work/phase are not reset or reflected in that
initial caption. RemoveInterface 0x080bc0e0 removes controls without removing the
task. Tick 0x080bc680 checks visibility before both work and terminal retirement.

SvbShowAllTasks 0x0817ad40 instead invokes each task's ShowInterface;
Decypher::ShowInterface 0x080bbec0 recreates missing controls and raises all four.
RemoteInterface::RunScreen 0x080ae120 creates its new page before calling this
show-all operation. RunNewLocation 0x080aed20 creates an initial page without
show-all on the normal path. Its offline/private error branches later invoke
RunScreen. Desktop's connected-computer installation therefore requests task
reveal only for navigation without a new connection, before admitted task
work. A hidden task can survive reconnect, then be shown by page navigation and
retired on its next visible admitted tick if the current page is not a cypher.

The C++ task and window use a current-page resolver. Target preparation chains
selected Decypher RNG before requested TraceRequest evaluation, then validates
the source/window and complete world. Work does not copy the world or consume
gameplay RNG; it prepares the selected work/count, scoped grid snapshot and
window packet, then rechecks session/task/access/security lifetimes and both
presentations. The task retains no original grid/endpoint across ticks. These
checked transactions adapt native immediate work/UI updates without moving
navigation, animation or text policy into Lua.

[The task check](../../tests/decypher_task.py) separates kernel rollback/current-page
cases from actual Desktop launcher, target controls, movement and selected-caption
cases. Default and custom work complete the real two-part child/final publication;
a custom early completion retains unlocked cells and remains denied. Partial and
completed saves reopen in another process with canonical levels and unchanged
storage, without tasks, cell state or remote grants. The movement check samples
999 and 1000 ms while admitted work continues. Optional retail-asset captures run
the standalone renderer on macOS. These checks do not execute the native binary
or establish physical input, audible output or full native pixel equivalence.
The acceptance mode also buys Decypher through the actual Internal Services
market, checks CPU recreation and hidden/finished ticks, then exercises navigation
and fresh same-ID work. Hide setup removes the native registrations through
ButtonManager; no player-facing hide control is invented.

## Ownership and implementation order

C++ owns canonical levels and score, transient grants and cells, task
registration and lifetime, movement and checked publication. The
[challenge view](../content/software.md#high-security-challenge-view) owns
parent layout and child selection. Lua rules own configured requirements,
permissions, aggregate and completion policy, work and variance. [world.high-security](../content/software.md#high-security-challenge-policy)
defines fresh initialization, returned-child review and final-aggregation
candidates through the selected provider. The default script preserves option
order, below-10 capture, one trace request per completed row, max/floor denial
and successful reset. C++ validates supported kinds, metadata, indices, phases
and candidate ownership. No candidate changes a live computer or grants access.
Parent Create 0x0809b8c0 selects accessdenied.tif for security 10 and
accessgranted.tif otherwise. This numeric predicate is a game-rule observation;
the Lua view chooses the bitmap or caption. Selected high-security-v3 therefore
exports satisfied(kind,security) as a pure boolean query. The default shares
the native predicate with its completed-row trace logic. Custom providers may
change it without editing the view or rewriting stored levels.
The query exposes no domain hosts, grant or mutation. It is a standalone
content API derived from this native use case, not an existing native script API.
[world.authentication](../content/authentication.md#criminal-and-cypher-child-authority)
now supplies role-aware permissions and cypher child identities. Default cypher
authorization requires known metadata and zero unlocked cells, matching native
Proceed. C++ CypherTarget binds the actual presentation count, session, route,
registration and epoch; pending results recheck visibility/lifetime and count.
GameSession retains a partial phase independently of the principal name/level.
Child publication cannot authorize an operation or increment the saved score.
Native UserID Login effects remain on password success; cypher success emits
no extra UserID Login event.

The checked child-return candidate consumes an unpublished child result and
stages its identity, parent capture and tracing together. Password return reuses
the already prepared Login security candidate before evaluating parent traces;
cypher return retains its live source/count proof without adding Login. This
preserves the recovered native order while allowing destination preflight to
fail without accepting the child result first. The controller must retain the
source registrations until publication, then retire the child. The result stays
partial and does not increment the score. This is a C++ transaction mechanism;
the Lua contracts and saved schema are unchanged. General parent review still
uses the retained identity independently of its originating child.

GameSession now stages parent capture/trace and final levels/grant in checked
commands. The parent uses the actual previous child and retained identity level;
it does not require that identity to originate from that child. Requested traces
chain selected world.security progress/RNG in order. Zero requests run no event.
The final grant counts once in C++, with signed-32 wrap and no guessed historical
total; new-player creation starts the counter at zero. A denied custom finish can
still publish level changes. Commands retain complete-world/connection/account
guards and a weak live-page registration scope. Commit rechecks both before
swapping facts and publishing access, with no Lua or further draws. This is an
atomic standalone adaptation of native final Proceed's sequential grant,
navigation, reset and increment. The entry controllers preflight their
destination before invoking it.

Missing requirements on a known canonical criminal role use selected
initialization before authentication capture. Known configurations skip it,
without rerolling records or changing RNG/score. The reset rule receives the
canonical criminal role so relocated databases retain the native three-account
password rotation while preserving partial levels. This role mapping is a
standalone content API, not native support for arbitrary address relocation.
Checked parent/final publication supplies score counting and full authority;
the entry controllers preserve the source proof until it publishes.

Parent capture uses the actual previous child and retained remote security,
not the origin of that identity. UserID Create does not reset security. Controller
recovery must establish the available Back/Cancel paths before defining those
transitions; do not require a new same-kind login solely from the standalone
identity marker.

Implement saved challenge/score facts and selected authority before normal
criminal opening. New full-world creation must defer the legacy history
initializer so selected registered criminal records own the first history;
restored worlds preserve known history. Existing Contact bank authority and the
candidate builder are prerequisites, not a substitute for two-part entry.
