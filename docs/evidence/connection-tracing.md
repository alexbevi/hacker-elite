# Connection tracing and Trace Tracker

This records the shared active trace, monitor and caught contracts used by the
standalone session. Passive access-log recovery has a
[separate contract](access-log-tracing.md).
[Tracing acceptance](../TRACING_PLAN.md) maps the implemented mechanics and combined
saved UI checks.

## Active-trace diagnostics

GameSession publishes tracing-component lifecycle, hop and caught records from
the accepted security command. It retains the pre-teardown terminal snapshot so
the final reached host/cursor survives disconnection. Rejected destinations do
not publish their prepared trace, and stale/discarded commands cannot report
successful progress. Connection/session replacement retires an accepted trace
once. This is C++ observation of world.security results; it adds no game rule,
host, scheduling change, RNG draw or save field. Trigger names are actual inputs,
not a reconstruction of Lua eligibility or delay decisions.

[The logging contract](../DEBUG_LOGGING.md) owns levels and safe fields.
Session security checks compare encoded accepted worlds and transient progress
with output off, tracing v1/v2/v3 and connections-only filtering, separately for
the default and a fixed-delay/no-variance custom provider. They cover prepared,
stale and terminal candidates, same-route reconnect, manual disconnect, restore,
reset and a custom refused destination with an otherwise prepared trace.
Focused Desktop checks cover a closed/retired observer and repeated failed
disconnect presentation without publishing caught progress. The hidden/recreated
fixture retires Desktop-owned controls after navigation reveals the task; it
does not create a competing external window. These checks are synthetic and do
not establish native raster, audible or physical-input parity.

## Shared active caught composition

Read-only recovery on 2026-11-19 rechecked Player::Update at `0x08165760` in
`/Users/alex/Uplink.gpr`, exact `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc,
base `0x08048000`, imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The healthy connection retained revision `1792877132011:770c9b27:4`, unsaved false.
No executable run, database mutation or instance switch was performed.

Player::Update first calls Agent::Update. While connected it updates both
monitors, then checks connection state again. For a target with nonnegative trace
speed and an active trace, it advances at most one due hop. It computes
TimeToTrace and ApplyVariance and updates the deadline before checking the terminal
cursor. The CaughtHacking call is outside the hop-advancement branch. A fully
traced Player who remains connected can therefore be caught on a later eligible
update without another hop. This caller has no status gate, unlike passive
MissionCompleted_TraceUser at `0x08123be0`.

The recovered CaughtHacking contract at `0x08122ff0` maps to the independently
selected world.caught-immediate prefix, world.caught-response disconnect/response
and world.caught-legal phases, in that order. GameSession supplies the live Player
disconnect operation for `0x0811fff0`/Reset `0x08120a40`, retaining the already
advanced cursor through monitor retirement. The response then observes the reset
route before code rotations, fine generation and legal scheduling. The action is
the canonical computer action; a custom world.security trace description does
not substitute a different consequence mask. Replacements own each phase's
semantic operations, with no C++ reapplication of the default bit decisions.

world-security-v10 removes the duplicate caught export/host. Runtime v250 records
that API and composition change; the base pack remains 0.1.0. No provider state,
catalog entry or save field is added. Unknown required canonical history rejects
the complete command rather than reporting counter-only success. Even a
SecurityOnly Update is promoted to guarded complete-world publication when caught.
Descriptions, record authority, exposed-route resets, mail, fines, legal requests,
RNG and live teardown are prepared before commit. Desktop preflights the
disconnected view before publishing any of them.

[The active check](../../tests/active_caught.py) covers masks 1..31 with a nonzero
Player status, independent legal bits, fines/warnings/criminal edits, repeated
no-disconnect catches, selected admission suppression that does not affect the
active caller, selected omitted/forced disconnect, stale and late-error rollback,
unknown gateway identity, SecurityOnly promotion, canonical action under a custom
trace description and save/open without replay. Mask zero does not start
a default active trace; the phase checks cover its direct contract. Logging on/off
runs compare encoded result hashes. [Desktop checks](../../tests/desktop_world.cpp)
cover active action 9 and 31 alongside passive teardown, failed-view rollback and
retry. The existing rule/session checks cover selected timing/counters and safe
failure. These synthetic checks do not establish native execution, physical-input,
raster or audible parity.

## Reference and anchors

Read-only inspection on 2026-11-11 uses `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, 6,710 functions,
analyzed true. Imported and disk SHA-256 are
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Revision is 1792877132011:770c9b27:3, unsaved false. Manager status/instances
identify ready PID 9614 with Ghidra 12.2/MCP 7.0.0. Doctor still reports the
basename/exact-path mismatch; exact MCP project, metadata and option reads succeed.
No annotations, retail executable run or retail asset changes occurred.

| Qualified native function | Address | Contract |
| --- | --- | --- |
| Connection::Connect / BeginTrace | 0x08120520 / 0x0811fe60 | Initialize trace cursor/deadline at connection; start an eligible target's trace without resetting that deadline. |
| Connection::Traced / EndTrace | 0x0811fa50 / 0x0811fa10 | Active and cursor equals route size minus one; EndTrace clears only the active flag. |
| Player::Update / TimeToTrace / TimeRemaining | 0x08165760 / 0x081655c0 / 0x08165980 | Advance one eligible hop, choose its delay, and expose a separate nominal estimate. |
| World::Update / ForceNextUpdate | 0x081702f0 / 0x081703a0 | Strict game-date sweep gate; forced updates can bring it forward. |
| Date::After / Update | 0x08120fa0 / 0x08121e00 | Strict comparison, separate calendar advancement and event-aware fast speeds. |
| Agent::HasAccount | 0x08101b70 | Validate remembered credentials against actual records; return the lowest matching Security or -1. |
| SecurityMonitor::BeginAttack / Update / EndAttack | 0x0811f160 / 0x0811ec50 / 0x0811ec20 | Cycle checks of remote security; begin traces when a monitored system is disabled or bypassed. |
| ConsequenceGenerator::CaughtHacking | 0x08122ff0 | Recent-hack counters, action-bit consequences and conditional disconnection. |
| Connection::Disconnect / Reset | 0x0811fff0 / 0x08120a40 | Logs, monitor shutdown, account loss, return to gateway and trace reset. |
| TraceTracker::Tick / CreateInterface / TraceDraw | 0x080dcd30 / 0x080dca00 / 0x080dd950 | Observe the connection; update captions, predicted beep timing and display. |
| Connection::Save / Load | 0x0811fc00 / 0x0811fcf0 | Save/load owner, active flag, cursor and route, but not the trace deadline. |

## Start, schedule and completion

Connection::Connect sets cursor 0, active false and deadline to the current game
date. It starts a trace if Security::IsAnythingDisabled at 0x0811e230 finds an
actually disabled system; bypass alone does not satisfy that test. For the
player it also starts the security and LAN monitors.

BeginTrace is idempotent while active. Otherwise it starts only when the target's
trace-action value is positive, setting active true and cursor 0. It neither
sets a fresh deadline nor consumes RNG. Thus the first hop can already be due.
PasswordBreaker::SetTarget at 0x080d6810 calls it after successful target setup
when a monitor is running. Security::IsRunning_Monitor at 0x0811e3a0 uses system
type 4, enabled and not bypassed, through IsRunning at 0x0811e310. A rejected
missing-account target returns before that trigger. UserID Proceed at 0x080b75b0
also calls BeginTrace after successful login for the exact name admin; that
branch has no monitor test. Invalid credentials do not start it.

World::Update first advances the calendar. Its ordinary sweep runs only when
current date is strictly after its next-update date, then sets that date
to current date plus two seconds. There is no elapsed-time catch-up loop.
ForceNextUpdate instead sets the next date to current date minus one second.
Within Player::Update, Agent::Update precedes SecurityMonitor and LanMonitor,
which precede trace advancement. The trace uses game date, independently of CPU
work and the task manager's wall-clock cadence.

For a connected target with nonnegative trace speed, active trace, route size n
and cursor p below n-1, a strict current-date-after-deadline test advances exactly
one step:

1. Increment p.
2. Read route[n-p-1], working backward toward the gateway.
3. Compute TimeToTrace(target, that address), then ApplyVariance(delay, 10).
4. Set deadline to current game date plus that varied delay.
5. Check the terminal cursor and call CaughtHacking in this same update.

The terminal check also runs when no hop advances. A connected, already traced
Player can therefore receive another caught call on a later eligible update.

The terminal step still consumes the variance draws and constructs an unused
deadline before CaughtHacking. ApplyVariance uses the same twelve-draw normal
calculation already recovered for [Password Breaker](password-breaker.md#numeric-and-rng-ledger),
with spread 10 instead of 15. Keep those draws in the shared session RNG order.
Do not drain several overdue hops after a large calendar jump.

A direct route has n=2 and therefore reaches CaughtHacking on its first eligible
trace update. It does not first wait the target's nominal trace speed. Extra
route entries add waiting steps. This proves control flow, not an exact number
of wall-clock seconds before a live retail disconnection.

## Account delay and numeric boundaries

TimeToTrace takes a tracer address and a relay address. It reads speed, action
and TYPE from the tracer's computer. HasAccount validates all stored codes for
the relay against the current record bank and returns the lowest valid Security.
An unverified remembered string is not an account.

Start with the tracer speed and apply these branches in order:

- No valid account: if tracer action is at least 5, multiply by binary64 0.1 and
  truncate; otherwise retain the original speed. Skip the TYPE adjustments.
- Valid account: retain speed for Security 1, otherwise multiply by binary64
  0.7 and truncate. For tracer TYPE 4, multiply that integer by four. For Security
  1 and tracer TYPE 8, multiply by binary64 1.6 and truncate.
- Clamp the final integer to at least 2.

The TYPE checks are on the tracer, not the relay. Do not derive them from map
icons or reinterpret the help prose as a different formula.

Disassembly at 0x0816563b..0x081656e6 loads the original integer with FILD,
multiplies by a binary64 memory constant using x87 and selects truncation for
FISTP, then restores the control word. There is no intervening binary64 product
store. Decompiler ROUND means truncation here. The constants match raw MCP bytes
and an independent ELF32 PT_LOAD lookup in the hashed disk input:

| Address | Binary64 bits | Value |
| --- | --- | --- |
| 0x081d3620 | 3fb999999999999a | 0.1 |
| 0x081d3628 | 3fe6666666666666 | 0.7 |
| 0x081d3630 | 3ff999999999999a | 1.6 |

Under the existing [binary80 profile](task-arithmetic.md), truncating speed 30
times the native 0.7 gives **20**, and speed 100 gives **69**. Multiplying with
ordinary binary64 arithmetic can round those products to 21 and 70 instead.
An exact-rational 64-significand reference and a local Intel x87 probe under
control word 0x037f agree for all three coefficients at speeds
2, 5, 10, 15, 30, 100 and 300. Those 21 product checks do not observe the retail
process's ambient FPU control word. Reuse the portable ExtendedFloat mechanism
and explicit conversions when implementing the Lua rule; do not use Lua's normal
multiply followed by floor for this contract.

TimeRemaining sums nominal TimeToTrace values for route indices n-p-1 down to
0 inclusive. It draws no RNG and does not subtract time already spent on the
current hop or use its varied deadline. It is a presentation estimate, not the
source of trace progression or terminal consequences.

## Host defaults and caught effects

The generators and base Computer constructor establish this initial subset.
The generated bank address is not a fixed literal.

| Generator | Address | TYPE | Speed | Action | Initial security systems |
| --- | --- | --- | --- | --- | --- |
| GenerateUplinkTestMachine | 0x0815efb0 | 0 | 30 | 1 | Monitor, type 4, level 1 |
| GenerateUplinkInternalServicesSystem | 0x0815f5e0 | 0 | 5 | 9 | Types 1, 2 and 4, level 5 |
| GenerateInterNIC | 0x0815cb20 | 0 | 15 | 3 | No AddSystem in this generator |
| GenerateUplinkPublicAccessServer | 0x08161640 | 0 | -1 | 0 | No AddSystem in this generator |
| GeneratePublicBankServer | 0x08157500 | 8 | 5 | 9 | Types 1 and 4, level 5 |

Computer constructors at 0x0810b920/0x0810bb80 initialize TYPE, speed and action
to zero. Security::AddSystem at 0x0811e540 constructs an unbypassed system and
enables it. This table is a native default, not new persisted standalone state.

CaughtHacking always first calls Computer::AddToRecentHacks at 0x08109a70,
incrementing the counters at +4 and +8. Computer::Save/Load at
0x0810a340/0x0810a570 persist both and the older counter at +0xc. Counter
maintenance has a separate caller through CheckRecentHackCount at 0x0816c330;
its scheduling and world effects are outside this recovery.

Action values are bit sets, not an ordinal penalty level. Action bit 1
disconnects/resets if the person's current target still matches the caught host.
For PLAYER this runs RemoteInterface::RunNewLocation and page 2. Numeric action
at least 4 also affects criminal/rating state. Bit 2 sends warning mail and
changes codes; bit 4 creates a fine and changes codes; bits 8 and 16 schedule
gateway seizure/arrest or lethal consequences. The shared selected caught phases
now compose these branches for active tracing and saved type-6 attempts; remaining
callers and interactive acceptance are tracked separately.

The test machine's action 1 therefore disconnects but does not apply those
legal, rating, fine, warning-mail or code-change branches. There is no tutorial
flag or test-address exemption in CaughtHacking. Its recent-hack increments still
occur. Internal Services and the bank have action 9, which includes an independent
legal consequence after disconnect. The shared composition preserves both bits.

Connection::Disconnect also writes access logs, ends both monitors, can revoke
compromised relay accounts and clears active/cursor before returning home.
Reset retains only the owner's gateway route. Those log/account effects cannot
be replaced by deleting remembered-code captions. Their full mutable-record/log
requirements remain explicit alongside [the current account adapter](internal-services-entry.md).

For relay revocation the initial counter is p-trunc((n-1)/2); it walks down to
zero, checking route[n-counter-1]. Disassembly at 0x08120352 decrements the
counter, despite the decompiler's increment. ChangeSecurityCodes at 0x0810ac40
changes records only for TYPE 2, TYPE 4 and three special TYPE-0 addresses, then
enables security systems on every path. The test-machine address is not one of
those special cases. Do not invent a password change for it.

## Security monitor

BeginAttack allocates one flag per security system, clears them, sets index 0,
status 1 and next date to now plus integer 30/system-count seconds. With no
systems it does not initialize a scan. EndAttack empties the flags and sets
status 0. All Update deadline tests are strict Date::After comparisons.

At status 1, a running monitor flags the selected system, sets next date to now
plus four seconds and enters status 2. Without a running monitor it stays in
status 1 and reschedules 30/count seconds, or 30 when count is zero. At status 2,
if a monitor is still running, each flagged system that is bypassed or disabled
starts the connection trace. It then advances/wraps the index, clears flags,
reschedules the normal interval and returns to status 1. It does not catch up
multiple scan phases in one call. Disable and bypass are distinct states.

## Trace Tracker presentation

TraceTracker::Tick returns immediately when its interface is hidden. It observes
the current connection and ignores its work-unit argument. It neither starts a
trace nor advances a hop. Closing it removes only the task. Hiding it pauses
its observations and beeps, not the connection trace. Multiple instances observe
the same state; do not create a trace per tracker.

On a changed active cursor it sets a predicted end to accurate wall-clock time
plus 1000 times TimeRemaining. It emits tracebleep.wav when the next beep is due
and audio is enabled, then schedules the next beep using truncated milliseconds
remaining divided by 20. The instructions at 0x080dd0ab..0x080dd0c6 do not store
the numerator to float despite the decompiler cast. Audio starts enabled and
AudioClick at 0x080dd760 toggles it. The existing SgPlaySound contract gives
quarter gain; the boolean does not mean looping.

The previous-cursor value starts at -1 and is not reset by an inactive trace.
Do not silently turn the prediction into a new exact deadline on every frame.

Status precedence is Traced, No Traces, Trace begun at cursor 0, then a caption
updated no faster than every 500 wall-clock milliseconds:

| Installed version | Active caption |
| --- | --- |
| 1 | In progress until cursor reaches n-2, then Trace Imminent |
| 2 | Trace: percentage, truncating the native binary32 numerator 100*cursor divided by n-1 |
| 3 | Trace: nominal TimeRemaining seconds |
| 4 | Nominal seconds and a nonnegative predicted wall-clock countdown |

CreateInterface registers display (25,300,100,13), Close (125,300,13,13) and
audio (5,300,20,13), then moves the display to screen-width minus 115 and
screen-height minus 15 over 500 ms. Audio stays 20 pixels left and Close 100
pixels right. Callback-free display does not select a cracking target or drag.
TraceDraw uses a blue gradient with a beep-phase highlight, centered Small text
and clipping. Close/audio use close and software/audioon/audiooff bitmap states.
Do not reuse the Password Breaker body-selection or title-drag behavior here.

## Standalone ownership

T8b2a's rule ID is `org.hackerelite.base:world.security`, selected through
ContentSet::activate for both defaults and replacements. Lua owns host security
data, trace-start eligibility, scan/trace scheduling, delay/RNG order and caught
outcomes. C++ owns scoped connection/account snapshots, game-date dispatch,
portable arithmetic, validation and atomic publication. No tutorial-only timer
or hidden default-provider fallback is permitted. Export/host signatures and
state schemas must be explicit, not inferred from function addresses or added
as undocumented globals. The current candidate and shared caught composition are
defined below; session owners retain complete-world publication and saved
consequence authority.

Validated relay account facts must come from the existing selected account
authority, including credential validity. Do not copy a second account table
into security or trust SessionCode presence. The
[canonical authentication owner](../content/authentication.md) supplies initialized,
company, bank and mutable-record account facts to security. Unknown required
history rejects through the explicit supported-operation boundary.

A C++ Trace Tracker task/view observes accepted shared trace state and owns
geometry, interpolation, caption refresh, prediction and audio. It needs no Lua
UX provider. Catalog family trace-tracker.ui owns status captions with
named percentage/seconds/estimate arguments, tooltips and compact CPU caption.
Canonical Trace_Tracker, resource paths, trace reasons and action bits remain
independent of translations. Implement these IDs with the view, not in this
recovery-only slice.

Native Connection Save/Load omit its deadline and global monitor scan phase;
do not claim native saves preserve their exact timing. The current standalone
prepareSession explicitly disconnects restored sessions, while saving a live
session leaves it connected. Trace restoration, durable caught counters and any
new record conversion must be decided and checked with T8b2. No VM locals may
substitute for required saved state. A transient trace that resets on restore
does not complete [L3 recurring gameplay acceptance](../script-boundary.md#required-gameplay-acceptance).

Next checks must cover direct and bounced routes without a tracker, repeated
start, strict deadlines, one-hop updates after time jumps, terminal variance
draws, native numeric boundaries, valid versus stale codes, simultaneous
cracking/trace RNG order, monitor phases, prepared-disconnect failures and owner
replacement. Default and custom rules need separate assertions. Tracker
launch/hide/recreate/close/mute, localization and installed chapter-two routes
follow. Physical/audio, other-platform and native raster comparisons remain
unverified. The T8b1 recovery itself changed no runtime contract.

<a id="t8b2a-selected-security-candidates"></a>

## Selected security candidates

T8b2a added [WorldSecurity](../../src/game/world_security.h) with the selected
world.security provider, initially requiring world-security-v1. Lua describes the native
host subset, computes account delays through existing binary80 hosts, and owns
trace/monitor transitions, sweep timing, nominal estimates and copied RNG order.
The caller supplies validated account-security facts; no account definitions or
credentials are copied into this rule. Unknown hosts explicitly return unavailable.

The C++ owner validates bounded descriptions/state and returns one candidate.
Its monitor snapshot compacts the native one-flag scan into a flagged index.
Provider failure/cancellation publishes nothing, retires the instance and never
falls back. Module/description/evaluation hosts are phase-scoped. See
[the public contract](../content/security.md#security-rule) for signatures and ranges.

Base 0.107.0/runtime v107 add the provider/host contract; catalogs and record
version 5 remain unchanged. The practice provider deliberately waits 90 seconds
before every hop and consumes no RNG. Neither candidate evaluator executes a
live disconnect, persists counters, applies legal effects or satisfies L3.
Those consequences and session authority remain T8b2b/c, followed by the C++
tracker and installed route acceptance.

<a id="t8b2b-session-authority-and-durable-counters"></a>

## Session authority and durable counters

Fresh read-only calls to the same reference/revision above recheck
Agent::HasAccount at 0x08101b70, Agent::ParseAccessCode at 0x08100f20,
Computer::AddToRecentHacks at 0x08109a70, Computer::Save at 0x0810a340 and
ConsequenceGenerator::CaughtHacking at 0x08122ff0. HasAccount parses each stored
code, checks RecordBank::GetRecordFromNamePassword and selects the minimum
valid Security, or -1. Two quotes supply identical name/password values; they
do not imply administrator access. AddToRecentHacks increments +4 and +8;
Computer::Save persists +4/+8/+c. CaughtHacking calls the increment before
branching on the action mask. Action 1 follows the disconnect-only path for the
player; other masks require the shared legal/account/world effects described
[above](#shared-active-caught-composition).

[SessionSecurity](../../src/game/session_security.h) owns the selected rule and
captured metadata. GameSession queries its existing selected authentication
owner for each parsed route code, without publishing a remote principal. This
uses initialized account authority, not mere saved-code presence or a second
security account table. Unknown account banks still deny explicitly.

The original world-security-v2 adapter supported counters and action 0/1.
The [current contract](../content/security.md#active-caught-publication) retires that
duplicate export and composes all selected caught phases. The practice replacement
uses no-RNG trace timing and a separate selected immediate-counter replacement.
C++ prepares complete world/authority/route/RNG effects, rechecks scope and touched
inputs, then publishes without an implicit save except for a terminal ending.

HESESS01 body 6 persists these three counters per host; bodies 1..5 gain zeros
in memory. [The type-5 notification](session-start-date.md#recent-hack-notification)
updates those same counters. Live save retains tracing; restore still disconnects and drops all
trace/monitor/sweep state. This is the standalone restore policy, not exact
native trace restoration or durable Lua state. T8b2c still must dispatch actual
target/login/calendar events and preflight the C++ disconnect presentation;
tracker observation and installed gameplay acceptance follow. [historical slice log](../STATUS.md#historical-checks)
records the executed default/custom, record and lifecycle checks.

## Disconnected lost-login list

Read-only inspection on 2026-11-19 rechecked DisconnectedScreenInterface::Create
at 0x08098e60 and Click at 0x080993e0 in the pinned Linux x86 reference above,
revision 1792877132011:770c9b27:4, with no database changes. Create tests the
captured DisconnectedScreen::loginslost array extent. When nonzero, it registers
disconnectedscreen_loginslost at 50,180,400,200 with text drawing and no pointer
callbacks. The prefix is `Your username and password was revoked on these systems:`
followed by two newlines. It visits valid array indices in increasing order,
resolves each location and appends four spaces, `- `, the computer's raw name and
a newline. Missing locations are skipped; a missing computer asserts. It starts
an independent 2000-ms caption reveal and clears the captured array. Click uses
the existing OK next-page/address route; the list adds no action or navigation.

Desktop consumes the owned lostLogins from SessionConnectionChange for manual
disconnects and SessionSecurityChange for active/passive caught publication.
It formats the ordered list before publishing the world or replacing controls,
using desktop.gateway.disconnected.lost-logins with a systems argument and
desktop.gateway.disconnected.lost-system with a system argument. Canonical
computers supply their raw names. Supported legacy hosts without canonical
computers use their catalog-formatted host names, an explicit standalone
adaptation. Unresolved hosts are skipped. C++ owns the independent reveal,
native bounds, clipping and acknowledgement retirement; no Lua API, runtime
version, save field or persisted presentation queue is added. A failed preflight
or registration leaves the source world and controls intact. An acknowledgement
failure retains the accepted world and list. Captions do not produce tracing
records; existing diagnostics retain their lost-login count.

The focused desktop-disconnect-contract covers a real default credential reset,
custom reverse-route resets and translated rows, UTF-8 reveal, native geometry,
rendered glyph pixels, empty captures, failed list/row glyph preparation, control
collisions and acknowledgement lifetime without storage writes. The
desktop-npc-trace-contract covers the same captured list for active and passive
caught paths, including draft-route teardown and failed publication. These are
synthetic controller checks, not native execution or physical-input parity.

<a id="t8b2c-live-dispatch-and-disconnect-presentation"></a>

## Live dispatch and disconnect presentation

Fresh read-only calls to the same project/program/revision recheck
Connection::Connect 0x08120520, PasswordBreaker::SetTarget 0x080d6810,
UserIDScreenInterface::ProceedClick 0x080b75b0, World::Update 0x081702f0,
Game::Update 0x0805ab80, Interface::Update 0x08062ef0 and
ConsequenceGenerator::CaughtHacking 0x08122ff0. Game gates world, view and
interface updates on positive speed. Interface updates local, remote, then task
manager. World advances the date before its strict sweep, including when the
player is disconnected. The player-monitor/trace order remains as recovered
above. Caught action 1 disconnects/resets and requests RunNewLocation and remote
screen 2. It does not use a tutorial timer or a Trace Tracker callback.

Session connection preparation now includes the selected Connect candidate.
Authentication preparation carries the selected login trigger; commit publishes
it with the grant after destination preflight. PasswordTask stages its trigger
against candidate cracking RNG/codes, then commits it with target publication.
Missing accounts, denied login, failed field/window/menu preparation and retired
target setup publish no trace trigger. Exact-name admin and monitor eligibility
remain in selected Lua. Same-route reconnect resets target state and preserves
the retained sweep cursor.

World-security-v3 adds idle(now,next_update)->integer under base/runtime v109.
It advances disconnected sweeps without a fabricated computer/context or RNG.
The default connected/disconnected paths share the same Lua cadence helper;
strict equality does not advance, and jumps set one new cursor rather than
catching up missed intervals. The C++ transport validates uint32 results and
rejects host calls in idle. This is the security portion of world dispatch;
other NPC/world rules and their RNG are still absent.

Desktop services security after the calendar and before pane/task updates.
Positive speed admits dispatch. A supported caught candidate preflights the
disconnected page, header and map using the candidate, then commits
state and controls together. Failed rendering/catalog preparation retains the
source page, connection, accepted trace/RNG and counters and reports failure.
Errors are reported once until an update succeeds; no default rule is called.
Caught consequences are supported only from a world-update event. Unsupported
legal/account/log effects still reject explicitly.

The synthetic test-machine route checks direct and bounced traces without an
observer task, strict sweep/hop deadlines, pause, selected 90-second/no-RNG and
double-counter policy, failed disconnect preparation, and same-frame
security-before-cracking RNG. Existing login/target contracts check unpublished
and rejected triggers. These are standalone mechanism and default/custom rule
checks; installed route, physical input, audio and native raster acceptance
retain their separate gates. Body 6 is unchanged and restore still drops all
transient security timing.

Final UI recovery also rechecks WorldGenerator::GenerateLocalMachine at
0x081557a0 and DisconnectedScreenInterface::Create/Click at
0x08098e60/0x080993e0. Gateway page 1 says Connection terminated by Gateway;
page 2 says Connection terminated by remote host. Both have blank headings,
2000-ms reveal and next page 0. The page-2 literal at 0x081cb3fc matches a unique
NUL-terminated ELF string and its PT_LOAD virtual address. RemoteInterface's
screen change collapses expanded mode; manual map disconnection explicitly
restores that mode, while CaughtHacking does not. The C++ owner now distinguishes
those causes and keeps the shared acknowledgement controls. English/pseudo text
uses desktop.gateway.disconnected.remote.body; no Lua UI contract is added.
[Catalog provenance](content-origins.json)
records the literal hash and qualified anchors. Automated checks cover reveal,
expanded-mode collapse/failed-preflight retention and acknowledgement without
repeating consequences.

<a id="t8b4-installed-trace-acceptance"></a>

## Installed trace acceptance

Fresh read-only checks use the same Linux program/hash/revision above.
Tutorial::RunTutorial2 at 0x080e03d0, steps 44..49, prescribes InterNIC → Uplink
Public Access Server → Internal Services → Test Machine. The resulting route is
127.0.0.1, 458.615.48.651, 234.773.0.666, 128.185.0.8, 128.185.0.4. A single relay
does not establish this acceptance condition. WorldGenerator::GenerateUplinkTestMachine
at 0x0815efb0 sets speed 30/action 1. ConsequenceGenerator::CaughtHacking at
0x08122ff0 unconditionally calls Computer::AddToRecentHacks at 0x08109a70,
then selects consequences by the action bits. Action 1 disconnects/resets the
current target and opens player page 2;
it does not enter the rating, warning, fine or password-change branches.

tests/internal_services.cpp exercises eight tracker-caught-* scenarios through
purchases, Software controls, map/link connection, UserID and real Desktop
dispatch. Direct attempts purchase/target Password Breaker before authentication,
then close it to isolate tracing from subsequent cracking RNG. Bounced attempts
use the prescribed three relays and accepted administrator login. Existing
password-trace-order separately checks concurrent cracking/security order.
The driver supplies controlled game-date boundaries and increasing task-clock
samples; it does not substitute a tutorial timer or claim a timed physical run.

Each case checks strict equal/later sweep and hop boundaries, all intermediate
waiting hops, visible percentage/No Traces captions or frozen hidden/zero-CPU
observation, final access revocation/home route and localized remote-host notice.
CPU-zero uses actual HUD arrows. Closing either observer or direct-attempt
breaker cannot stop tracing. Full-record comparison allows only date, RNG,
route/connected and target recent/current counters to change. Acknowledgement
cannot repeat effects. Explicit save/reload preserves counters, inventory,
remembered codes and funds, drops transient tasks/tracing and writes nothing
during inspection. Reconnecting and authenticating after restore proves the
test administrator credential remains usable.

The custom fixture replaces the selected world.security provider through the
current explicit activation contract. It sets first/subsequent actual hop delays
to 90 seconds, increments caught counters by two and consumes no variance RNG. The same C++
views/operations handle it. No provider, host, public API, catalog, runtime
version or save field is added by these observer checks.

Mutable [log banks](../content/logs.md), exposed-route account revocation and
supported [caught/legal consequences](npc-trace-publication.md) now have separate
owners and checks. Unchanged remembered-code records in this observer fixture do
not prove those operations. Physical input/listening and native raster comparison
remain separate. Tutorial and paid recurring mission acceptance retain their own
contracts.
