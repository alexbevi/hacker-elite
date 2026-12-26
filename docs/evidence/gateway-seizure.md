# Gateway identity and delayed seizure

## Scope and identity

Read-only recovery on 2026-11-17 uses `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, image base `0x08048000`, imported
SHA-256 `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Responses retain revision `1792877132011:770c9b27:4`, unsaved false. No native
execution, annotation or binary mutation was performed.

This extends the [passive caught boundary](npc-trace-publication.md#passive-caught-consequences).
Body 34 stores only the optional current gateway identity. Selected legal
policies prepare private request/warning/outcome candidates. Body 36 now preserves
pending captures, proximity and terminal snapshots. Supported pending fatal
seizures now use the [ordinary terminal handoff](obituary-ui.md#live-ordinary-handoff).
Caught-event admission and gateway replacement/destruction remain separate.
Pending escapes now use the selected mail policy described below. Saved obituary presentation keeps its independent read-only route.

## Native gateway identity

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| Gateway::Gateway | `0x08115520`, `0x08115620` | Initializes the four-byte instance counter at offset 0x34 to zero, separately from the definition and hardware. |
| Gateway::GenerateNewID | `0x081135d0` | Increments that counter by one. |
| Gateway::Save | `0x08113810` | Writes those four bytes independently of the gateway definition and hardware. |
| Gateway::Load | `0x081143b0` | Reads the saved four-byte counter; failed reads fail loading. |
| Gateway::Nuke | `0x081152c0` | Restores starting gateway/hardware, advances the ID and sets the saved byte at 0x3c. The proximity field at 0x40 stays in place. |
| Gateway::ExchangeGatewayComplete | `0x08114cc0` | Advances the ID during completed exchange and resets proximity. |

GenerateNewID's recovered callers are Nuke and ExchangeGatewayComplete. The ID
is a saved counter, not the gateway definition, hardware inventory, resource name
or a newly generated random identity. Native construction does not establish the
identity of an older standalone world that never captured the counter.

## Native seizure event

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| ConsequenceGenerator::CaughtHacking | `0x08122ff0` | The Player seizure branch captures the current gateway ID in an event due 180 minutes later, with its warning two minutes earlier. |
| SeizeGatewayEvent::SeizeGatewayEvent | `0x0816e630` | Initializes captured ID to zero, reason pointer to null and the bounded name buffer to empty. |
| SeizeGatewayEvent::SetGatewayID | `0x0816dd40` | Stores the supplied raw four-byte ID at event offset 0xac. |
| SeizeGatewayEvent::Save / Load | `0x0816de30`, `0x0816deb0` | Persist name, reason and captured gateway ID after the base event. Failed required reads fail loading. |
| SeizeGatewayEvent::RunWarning | `0x0816e1d0` | Increments the current Player gateway's proximity by two without checking the captured ID. |
| Gateway::IncrementProximity | `0x081135e0` | Adds the supplied integer directly to the proximity counter at offset 0x40. |
| SeizeGatewayEvent::Run | `0x0816e210` | Resolves the captured name, asserts it exists, calls the consequence hook, then compares IDs only for protocol name PLAYER. |
| ConsequenceGenerator::SeizeGateway | `0x081221c0` | Asserts a nonnull Person; otherwise does no work in this binary. |
| Game::GameOver | `0x0805b5d0` | Sets game state to -1, creates an obituary if missing, stores the supplied reason and evaluates the obituary. |

Run returns after the consequence hook for a non-Player name. For PLAYER, equal
captured/current IDs construct the disavowal reason from the current world date
and captured reason, then call Game::GameOver with that string. Different IDs send
the Player a Gateway seizure message about the old gateway, then change Neuromancer score by +150 and Uplink score by
-30. The escaped branch performs no game-over call. The warning method contains
no matching-ID guard. The executor preserves that ordering and must not
invent gateway, account or inventory confiscation in the empty consequence hook.

## Escape rating and mail order

Read-only follow-up at the same binary and revision inspected
SeizeGatewayEvent::Run (`0x0816e210`), Rating::ChangeNeuromancerScore
(`0x08166b60`) and Rating::ChangeUplinkScore (`0x08166e00`). Disassembly confirms
32-bit ADD/store instructions and signed comparisons for score updates.

The different-ID Player branch sends from Uplink Corporation with subject
Gateway seizure and body:

```text
Your old gateway was recently seized by federal agents, shortly after you blew it up.
It seems that no evidence remains of the crime that you didn't commit.

A very lucky escape, if you ask us.
```

The body ends with a newline. Message::Send precedes ChangeNeuromancerScore(+150),
which precedes ChangeUplinkScore(-30). No gateway reset, account confiscation,
status change or GameOver occurs in this branch.

Neuromancer stores the wrapping raw sum and recomputes rank using the eleven
existing thresholds, including explicit low/high bounds. A changed rank sends
Neuromancer rating change from internal@Uplink.net. The upward body substitutes
the registered Player handle; the downward body uses only the new rating.
Uplink ignores a negative delta when the old rank is below 3 and ignores zero.
Otherwise it stores the wrapping sum, clamps negative-delta results below 2,
then recomputes rank. An eligible rise to exactly rank 6 emits Information for
Skilled Agents before Congratulations. Falling ranks emit Uplink WARNING;
credit is raised only after an upward rank notice and never reduced.

The standalone mapping keeps deltas in world.gateway-seizure and all shared
rating/mail policy in world.mail. C++ MailRule exposes the copied deltas only
for world-mail-v9 gateway-escape; SessionMail stages the selected result in the
same candidate as due-event removal. The two new English entries are
mail.gateway_seizure.subject/body, using the existing sender template and
rating messages. Provider exports and body 39 remain unchanged; runtime v202
records the new host. Older v8 replacement providers remain usable for their
existing events and explicitly do not support escape. Custom rules may change
valid deltas, ratings or notices; those are extension choices, not native claims.

[world-mail-contract](../../tests/world_mail.py) compares independent score/rank
and ordered-message cases, low-rank immunity, wrapping, selected deltas,
replacement/refusal, forbidden effects/phases, failures, limits and cancellation.
[seizure-ending-contract](../../tests/seizure_ending.py) checks live atomic
publication, stale authority, saved notices/ratings, old-provider rejection and
same-pass fatal/escape/repeated-fatal capture. Synthetic local checks do not
prove a retail gameplay or pixel comparison.

## Warning wrapper and scheduler

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| EventScheduler::ScheduleWarning | `0x08169ed0` | Asserts event/date are nonnull, creates a WarningEvent, assigns the wrapped event and a separate run date, then schedules the wrapper. |
| WarningEvent::SetEvent | `0x0816f1e0` | Stores the supplied event pointer. |
| WarningEvent::Run | `0x0816f1f0` | Does nothing for a null wrapped event; otherwise invokes its virtual RunWarning. |
| WarningEvent::Save | `0x0816f2e0` | Saves its base event/date, wrapped-presence flag and, when present, the wrapped type and complete serialized event. |
| WarningEvent::Load | `0x0816f390` | Reads those fields and constructs/loads a separate wrapped object through CreateUplinkObject. Failed required reads fail loading. |
| UplinkEvent::Save / SetRunDate | `0x0816eeb0`, `0x0816eff0` | Base serialization stores the run Date; SetRunDate copies the supplied Date. |
| EventScheduler::UpdateProcessEvents | `0x08169b70` | Detaches the strictly due prefix before running/deleting the collected events, in that order. Newly inserted pending events are outside that detached prefix. |

A warning is not a saved warned-bit on the terminal event. Its serialized wrapped
copy and independent run date can survive a restart. Native pointer identity is
not a required standalone save reference. The existing outer scheduler loop
retains its native pass limit. The [ordinary terminal handoff](obituary-ui.md#live-ordinary-handoff)
maps checked saving and presentation for supported pending fatal events.

GameObituary::Evaluate (`0x0805c430`) copies the Player handle, balance and several
rating/progress values into the obituary when GameOver runs. Its Print method
(`0x0805be00`) labels the captured values as money, Uplink, Neuromancer, special
missions, people's lives ruined, systems destroyed and high-security hacks, plus
the derived score and reason. Evaluate caps captured money above 10000000 and
computes a score using additional Player, gateway and plot facts. The calculation mapping below is recovered; live input capture and terminal
presentation remain pending.
These are snapshot facts, not a reason to recompute the obituary from later world
state when displaying it after another due event or reload.

GameObituary::Save (`0x0805bf00`) writes the bounded handle, eight separate four-byte
values at offsets 0x88..0xa4, demo/warez bytes at 0xa8/0xa9 and the dynamic reason.
GameObituary::Load (`0x0805c0b0`) reads those saved values without Evaluate; failed
required reads fail loading. SetGameOverReason (`0x0805c750`) replaces its owned
string with a copy. Evaluate's three recovered callers are the normal, demo and
warez GameOver methods. These establish a retained result, not an instruction to
recompute values whenever an obituary is viewed.

## Terminal calculation

Read-only follow-up at the same imported identity/revision checked Evaluate's
assembly as well as its decompilation. Captured money comes from Person::GetBalance
(`0x081642c0`), which resolves each linked bank account, asserts if one is missing
and adds its raw balance with 32-bit arithmetic. It is not just the primary
account balance. [Player account storage](player-financial-accounts.md) now retains
the ordered references and additional values. The selected
[Player link and balance policy](player-financial-policy.md) preserves the linked
sum independently of the obituary calculation. Evaluate copies Uplink rating at
Player+0x20c, Neuromancer at +0x214, lives ruined at +0x350, systems destroyed at +0x354 and high-security hacks
at +0x358. The score instead reads raw Uplink score at +0x210. A missing gateway
definition asserts before reading its value at +0x384.

PlotGenerator::GetSpecialMissionsCompleted (`0x08143f40`) returns the raw signed
mask at +0x270. PlayerCompletedSpecialMission (`0x08143f20`) extracts one bit from
that same mask. Evaluate stores the raw mask in the obituary, but loops only
indices 0..15 for the score bonus. A high bit or negative mask is not a separate
job counter.

Evaluate's signed comparison caps money only above 10000000. The multiply/shift
sequences at 0x0805c671..0x0805c692 implement signed division by 100 and 1000 with
truncation toward zero. ADD/LEA/IMUL use low 32-bit results. The score is the
wrapping signed-int32 result of:

```text
(raw Uplink score + lives ruined + systems destroyed + high-security hacks
 + capped money / 100 + gateway-definition value / 1000
 + popcount(special-mission mask & 0xffff) * 200) * 100
```

Warez at obituary+0xa9 overrides the result to zero; demo is not read by Evaluate.
The selected [obituary policy](../content/security.md#obituary-calculation-candidates)
preserves that default arithmetic over required captured facts. Its C++ owner
validates the private result and retains identity/date/reason/flags. It does not
collect unknown world statistics or publish a game-over transition.

Game::GameOver writes Game+0x10 to -1; it does not write the Person status. The
empty SeizeGateway consequence hook does not change that status either. Every
explicit GameOver call replaces the reason and runs Evaluate, including when an
obituary already exists. Ordinary report loading does not do so.

GameObituary::GameObituary (`0x0805c840`) clears demo/warez flags. Ordinary
GameOver leaves existing flags unchanged. DemoGameOver/WarezGameOver at
`0x0805b650`/`0x0805b540` separately set their own flag before Evaluate. The
constructor, Evaluate and Save contain no obituary Date field. Seizure renders
the current date into its reason; body 36's explicit processing date is standalone
metadata rather than another recovered native field.

[captureObituary](../../src/game/obituary.h) now assembles known current facts
through the selected balance and calculation rules for an explicit ordinary
request. It retains existing flags, rejects missing history and returns a private
result. It neither publishes the game-state transition nor changes Person status.
Repeated explicit capture reads current facts; saved reporting retains the frozen
result. [Canonical contract](../content/security.md#canonical-obituary-capture).

EventScheduler::Update (`0x08169ce0`) runs UpdateProcessEvents at most twice and
returns early when that method reports no net new pending entries. Neither method
checks GameOver state between detached due events. A future executor must capture
the terminal result at the GameOver call, preserve later permitted same-pass
world work and avoid reevaluating the frozen result merely because the queue
continues. Terminal presentation and publication still need their own mapping.

## Current progress inputs

Player constructors (`0x081664a0`, `0x08166530`) initialize lives ruined at +0x350,
systems destroyed at +0x354 and high-security hacks at +0x358 to zero. Player::Save
(`0x08165ad0`) writes each as four bytes; Player::Load (`0x08165ba0`) reads those
fields separately and fails on a required-read failure. PlotGenerator construction
(`0x081515d0`) initializes its +0x270 special-mission mask to zero. Its Save/Load
(`0x08144340`, `0x081446f0`) retain that four-byte mask in the corresponding native
save-version branch.

Body 37 now owns the first two Player counters and the raw plot mask as optional
[current progress](../content/sessions.md#current-progress-storage). The existing
high-security counter retains its prior canonical owner. These facts are inputs
to a future live obituary capture, not a second obituary. Native new-object zeroes
do not prove the history of an older standalone session. Pure decoding leaves
missing progress unknown and does not copy it from a frozen terminal result.
Selected new-world/legacy preparation and live terminal capture remain separate.

## Player runtime preparation

The same binary/revision was rechecked for construction and load. Gateway::Gateway
(`0x08115520`) zeroes the instance counter at +0x34 and proximity at +0x40.
Player::Player (`0x081664a0`) zeroes the three progress counters, and
PlotGenerator::PlotGenerator (`0x081515d0`) zeroes the special-mission mask.
These establish new-object defaults, not the past of a standalone save that
never stored those facts.

Gateway::Save (`0x08113810`) serializes the current definition object at +0x30;
modern-version Gateway::Load (`0x081143b0`) constructs and loads that object.
GatewayDef::Save (`0x08115a40`) writes cost at +0x384 as four bytes.
GatewayDef::Load (`0x08115e90`) reads the cost and replaces a negative value with
zero. SetCost (`0x08115720`) itself stores the supplied raw int. Thus raw stored
cost and its active post-load normalization are separate boundaries. The cost is
part of the captured definition, not a new market quote derived on every read.

Body 38 captures the optional raw definition value. Selected
[world.player-runtime](../content/sessions.md#player-runtime-preparation-and-gateway-value)
uses constructor zeroes only for missing new-session fields, observes the mounted
current definition value and applies the negative-cost load rule on restore.
Pure storage preserves raw values without running that policy. Missing legacy
identity/proximity/progress/value remains unknown by default, an explicit
standalone compatibility boundary. Supplied known construction facts remain
known; custom preparation can choose a different policy.

C++ owns exact resource-key lookup, the cached observation, typed writes and
checked publication. Lua owns defaults, whether to request the observation and
restored-value normalization. The normal application supplies a mounted runtime
reader; resource-less partial API callers may retain unknown value. Existing
createSession high-security-count initialization remains separate C++ extraction
work. No seizure, identity advance, game-over transition or terminal UI is enabled
by this startup phase.

## Standalone mapping and checks

[SessionGateway::instanceId](../../src/game/session_state.h) owns the optional raw
signed-int32 value. [Body-34 storage](../content/sessions.md#gateway-instance-identity)
preserves it independently of definition/hardware and includes it in complete-world
comparison. Unknown remains unknown during pure inspection; no rule, RNG, default
initialization or identity advance occurs. Pure storage adds no Lua export, feature,
provider state or runtime-contract change.

Selected [world.gateway-seizure policy](../content/security.md#gateway-seizure-candidates)
owns the unconditional warning increment and non-Player/equal-ID/changed-ID
outcomes. The [pack registry](../content/mission-scheduling.md#handler-registration)
routes both saved event kinds to the selected rule.
[world.caught-legal](../content/security.md#caught-legal-request-candidates) now owns
the complete independent 180/178-minute and 5/4-minute requests for Player/NPCs.
C++ validates scoped facts, numeric bounds and private results. The default
requests each warning before its terminal event, matching CaughtHacking's
ScheduleWarning before ScheduleEvent. Its old ordinary-only scheduling export
and v1 feature are retired so there is one active scheduling provider.
Custom providers can change request kinds/deadlines/order, warning increments and
supported Player outcomes through the corresponding explicit replacements.
Neither query publishes live state or UI.

Record checks cover missing/null/zero/negative/extreme values, strict malformed
fields, older-body rejection and complete-world comparison. Slot/restart checks
cover ID changes, failed publication and changed/erroring-provider inspection
without writes or initialization. These checks prove storage, not native gameplay,
seizure execution or visual/audible parity.

The retained selected seizure check compares independent default/custom vectors
over ID/proximity extremes and unknown identity. It verifies supported outcome/
score changes, fresh-query state and provider/phase/result/budget/cancellation
failures, including rejection of the retired export/feature. The caught-legal
check owns independent deadline/order/capture vectors and saved request execution.
These policy checks do not establish native visual or audible parity.

## Body-36 state boundary

[Saved seizure/terminal state](../content/sessions.md#saved-seizures-and-terminal-results)
now preserves raw gateway proximity, independent seizure/warning payloads and the
complete obituary result fields. The explicit fatal-processing date and catalog
references are standalone representations of captured narrative data; native
obituaries save a rendered reason string. A warning can retain its wrapped
seizure's nominal date independently of its own due date. No native pointer alias
is needed across serialization, and raw captured names are resolved only when a
executor runs.

C++ owns these values, numeric/reference validation and atomic slot publication.
Lua policy still owns deadlines, increments and outcomes. The codec executes no
rule and invents no ID, proximity, victim or score. Normal opening rejects a
captured terminal result before world preparation. Unsupported legal branches
reject the entire private update. Supported pending warnings/fatal seizures use the
[checked executor](../content/security.md#pending-seizure-execution-and-ordinary-endings). Record/slot/restart,
opening and security checks establish these boundaries. Decoding alone enables
no event or presenter; checked execution owns their publication.
