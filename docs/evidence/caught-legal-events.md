# Caught-event legal consequences

## Scope and identity

Read-only recovery on 2026-11-18 uses `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000`, imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Responses retain revision `1792877132011:770c9b27:4`, unsaved false. No native
execution or database mutation was performed. This extends
[the immediate caught prefix](npc-trace-publication.md#immediate-caught-candidates)
and [Player seizure recovery](gateway-seizure.md).

## Admission and captured payloads

ConsequenceGenerator::CaughtHacking (`0x08122ff0`) performs the counter/criminal/
rating prefix, then bits 1, 2, 4, 8 and 16 in that order. These are independent
tests. Bit 8 does not exclude bit 16, and neither tests the person's current status.
The investigation caller's separate status-zero guard must remain at that caller.

| Bit | Event date | Warning date | PLAYER event | Other person's event |
| --- | --- | --- | --- | --- |
| 8 | Current world date +180 minutes | Event date -2 minutes | SeizeGatewayEvent | ArrestEvent |
| 16 | Current world date +5 minutes | Event date -1 minute | SeizeGatewayEvent | ShotByFedsEvent |

Both Player events capture the current signed gateway ID independently. Each
reason is `Hacking into the ` + raw computer name + `.\n`. The NPC reasons instead
start with lowercase `hacking`. Arrest additionally captures the caught computer's
address; shooting has no address field. All branches capture the person's raw
protocol name, not an agent handle or a registered Player handle.

ArrestEvent::SetName (`0x08167b40`) and ShotByFedsEvent::SetName (`0x0816eb70`)
assert names fit 127 bytes and copy into 128-byte buffers. Their SetReason methods
(`0x08167af0`, `0x0816eb20`) own dynamic copies. ArrestEvent::SetIP
(`0x08167aa0`) separately owns its dynamic address copy.

Each branch calls EventScheduler::ScheduleWarning (`0x08169ed0`) before
ScheduleEvent (`0x08169de0`). ScheduleWarning creates and immediately inserts a
WarningEvent with a separate date and the event pointer. ScheduleEvent inserts
before the first strictly later date, retaining insertion order for equal dates.
For both bits the request order is therefore ordinary warning, ordinary event,
fast warning, fast event. Date sorting subsequently places fast work first.

The default world.caught-legal provider now owns both independent request pairs.
Its event capture, warning-copy and terminal insertion hosts preserve these facts
and request order. world.gateway-seizure v2 retains warning/resolve only; the old
ordinary-only scheduling export and v1 feature are retired. This keeps one active
scheduling policy. [The public contract](../content/security.md#caught-legal-request-candidates)
separates the captured payload mechanism from Lua-owned kinds, dates and ordering.

## Warning and due execution

| Qualified function | Address | Observed behavior |
| --- | --- | --- |
| WarningEvent::Run | `0x0816f1f0` | Returns for a null wrapped event; otherwise invokes virtual slot +0x24. |
| UplinkEvent::RunWarning | `0x0816ed40` | Returns without effects. |
| ArrestEvent::Run | `0x08167960` | Resolve the saved name; set status 1; resolve a nonnull saved address to its location/computer; invoke Arrested with the captured reason. |
| ShotByFedsEvent::Run | `0x0816eaa0` | Resolve the saved name; set status 2; invoke ShotByFeds with the captured reason. |
| Person::SetStatus | `0x08164a20` | Write the supplied signed status; every nonzero request invokes ReplaceAdminCompanies. |
| ConsequenceGenerator::Arrested | `0x08122f80` | Assert nonnull person, then call NewsGenerator::Arrested. |
| ConsequenceGenerator::ShotByFeds | `0x08122200` | Assert nonnull person; otherwise no effects. |

Raw virtual-table reads prove both NPC types use the base no-op warning method:
slot +0x24 at ArrestEvent table `0x081d3f88` and ShotByFedsEvent table `0x081d53a8`
contains `0x0816ed40`. They do not increment Player gateway proximity.

Neither event runner checks previous status or suppresses a repeated assignment.
An already-shot person can later receive status 1 from a pending arrest. The
default combined-bit schedule therefore shoots at +5 minutes and arrests at
+180 minutes, with status 1 after both execute. Administrator replacement
precedes arrest's computer lookup and news generation.
Native asserts on a missing person or on a captured address without a location/
computer. Arrest with a null address passes a null computer to news generation.
A standalone failure must discard the entire candidate, including status,
administrator replacement, any newly created people, RNG and queue removal.
Reuse [preparePersonStatus](../../src/game/company_administrators.h) and its
selected replacement policy; do not add a second administrator policy here.

ArrestEvent::Save/Load (`0x08167630`, `0x081676a0`) retain base event date, name,
reason and nullable address. ShotByFedsEvent::Save/Load (`0x0816e7a0`, `0x0816e810`)
retain base date, name and reason. Required-read failures fail loading. Warning
serialization retains its own complete wrapped copy as described in the shared
seizure record. Do not reconstruct a warning from a still-pending terminal event.

## Arrest news and RNG

NewsGenerator::Arrested (`0x08140ac0`) requires a person and a nonnull reason.
It reads the current canonical Uplink rank at Person+0x20c after the status change
and administrator replacement. Disassembly at `0x08140b3c..0x08140b56` confirms
signed comparisons: exactly zero selects the innocence branch, other ranks below
3 select amateur, 3..10 experienced, and ranks above 10 select leader. A negative
nonzero rank follows amateur, not innocence. This is a rank test, not a subclass
or targetable-person test. Nonzero branches read the alias at Agent+0x260.

Every branch first calls scaled RandomNumber(3) for one of three headlines. The
calls are at `0x08140b63`, `0x08140bff`, `0x08140c9b` and `0x08140d37`. Only rank
zero calls scaled RandomNumber(2) at `0x08140cfa` afterward for the final paragraph.
Administrator replacement can consume RNG before either draw. The same private
world candidate carries the RNG through all three operations.

| Rank branch | Headline choices in draw order 0, 1, 2 | Detail arguments |
| --- | --- | --- |
| Exactly 0 | Man arrested for Computer Crime; Police arrest suspect in Computer fraud crime; Federal agents arrest suspect in dawn raid | Raw person name, captured reason and the second draw's court paragraph. |
| Other signed values below 3 | Amateur hacker caught and arrested; Federal Agents catch hacker red handed; Part-time hacker brought to justice | Raw person name, alias and captured reason. |
| 3..10 | Experienced computer hacker finally caught; Federal Agents catch up with underground Hacker; High-ranked Uplink Agent arrested | Raw person name, alias and captured reason. |
| Above 10 | Hacker ring-leader arrested in dawn raid; Police arrest hacker 'Demi-God'; Federal Agents pleased with arrest of hacker leader | Raw person name, alias and captured reason. |

Details concatenate the opening paragraph containing the reason, two LF bytes,
the rank-specific identity/history paragraph, two LF bytes and the sentencing
paragraph. Preserve the reason's existing trailing LF. Disassembly at
`0x08140e3b..0x08140ea0` resolves the decompiler's unlabeled stream temporaries
and establishes this order.

News::SetData (`0x08106620`) captures type 2, raw person name in data1 and the
computer address in data2. A null address becomes one ASCII space, not an empty
string; both raw data fields have 127-byte bounds. These are saved metadata,
independent of the visible headline/details. News::News (`0x08106a40`) starts with
a default Date. CompanyUplink::CreateNews (`0x08103730`) stamps the current world
date when its year is 1000, then prepends the item to Uplink's news list.
News::Save/Load (`0x08106420`, `0x081064e0`) preserve date, signed type, headline,
both data strings and dynamic details. Loading does not regenerate text or RNG.
SaveDynamicString(char*, FILE*) (`0x08056d40`) delegates to the bounded overload
(`0x08056bd0`) with -1. The latter writes length -1 for a null pointer, or
strlen+1 including the NUL for allocated text. Its absolute 0x4000-byte limit
truncates oversize output to 16383 payload bytes plus NUL. LoadDynamicStringInt's
dynamic-pointer overload (`0x08057050`) restores null on the -1 sentinel and
rejects lengths above 0x4000. Body 46 retains the null/empty distinction and
rejects oversize news details instead of truncating UTF-8 bytes. These helper
responses retain the same binary and revision as the event recovery above.
CompanyUplink::Save/Load (`0x08103540`, `0x081035c0`) serialize the ordered list
at +0x1c4 after the company's other three lists; any failed list load fails the
company load. CompanyUplink::CompanyUplink (`0x08103ca0`) constructs that list
empty. CompanyUplink::Update (`0x08103310`) returns without aging or expiring it.
Initial dynamic/plot news producers were not recovered here; an empty constructor
does not establish that a fully generated native world's news history is empty.

## Standalone implementation boundary

WorldSchedule now retains typed arrest/shooting/warning payloads alongside
seizure/warning. SessionState owns optional ordered news, preserving unknown
history independently of known empty state. Body 46 retains raw news type/data,
date and literal/catalog text with null details preserved. Warning copies remain
independent of terminal payloads. Codec, comparison and slot/restart checks cover
this boundary; [the canonical contract](../content/sessions.md#saved-person-legal-events-and-news)
defines integrity bounds and older-body handling. Catalog recipes are a standalone
adaptation; native saves retain rendered headline/details bytes. Storage adds no
Lua execution while reading or writing saved facts.

A status-only arrest executor would omit news and native RNG consumption.
[world.person-legal](../content/security.md#person-legal-candidates) now owns
private status/news candidates and missing-news preparation in person_legal.lua.
Its default new-world preparation captures the empty constructor list; old unknown
history stays unknown. Full native dynamic/plot news and warm-up are outside this
supported initialization, rather than inferred from the empty constructor.
C++ [preparePersonLegal](../../src/game/person_legal.cpp) resolves non-warning
people, composes selected preparePersonStatus and then queries the selected arrest
policy against that resulting world/RNG. Warning defaults perform no person
lookup or proximity change. Nonnull address lookup precedes news activation.

The 12 news.arrest.headline.* and five details.* English messages retain native
wording and paragraph spacing. Semantic keys identify headline/sentencing variants;
Lua preserves R(3), then rank-zero-only R(2), after administrator replacement.
Raw names, aliases and metadata remain game facts. The default news captures the
reason's formatted text at execution as an argument, preserving its LF bytes.
Ordinary people/mailboxes with a nonzero rank still lack an Agent alias in the
standalone model and reject the default alias read. Existing Agent storage requires
a known nonnegative rank; this API does not widen that domain or invent aliases.

[person-legal-contract](../../tests/person_legal.py) compares independent signed
rank/error paths, RNG continuation, all default headlines, paragraph text,
status/administrator order, null/known addresses, repeated statuses, complete
custom fallback birth, custom policy, nested limits, rollback and fresh-process
preservation. Base 0.226.0/runtime v212 add one provider with three exports;
body 46 is unchanged. The [pack event registry](../content/mission-scheduling.md#handler-registration)
routes all four saved kinds to the selected person legal rule. Queue removal
and effects use [checked pending publication](../content/security.md#pending-person-legal-publication).
Opening/boot completion reserve saved world bounds before any view borrows the
canonical owners. New elements append without moving old owners; selected new-host
descriptions and authentication authority are prepared with existing record-bank
updates. This is a C++ lifetime/publication mechanism, not another legal rule.
Runtime resources retain the mount rather than borrowed opening callbacks.

[scheduled-legal-contract](../../tests/scheduled_legal.py) checks strict deadline
admission, warning independence, shooting followed by unconditional arrest,
complete default/custom replacement births, owner addresses, late/stale/cancel
rollback and saved changed-provider continuation. The existing ending check also
stages a prior shooting: failed terminal presentation/storage retains its old
status and queue; accepted saving includes that legal effect. Selected ordinary/fast request candidates are implemented; complete caught
admission remains unfinished.

Default/custom checks must include both bits together, separate warning copies,
equal-date insertion, NPC warnings without proximity changes, repeated status
assignments, nullable arrest addresses, missing references, signed rank boundaries,
exact RNG continuation and failure after administrator replacement or news work.
Nonzero custom ranks without a captured alias need an explicit supported policy
or rejection, not an invented alias. Full caught admission must still compose
disconnect/reset, warnings, code changes and fines before these legal requests.
Live NPC investigation and type-7 publication remain subsequent requirements.

## Selected request mapping

world.caught-legal schedule observes the canonical mask/date/Player classification.
The C++ candidate captures raw names, address and requested gateway identity once;
Lua selects the supported event kind, catalog reason key and absolute dates.
Invocation-only handles retain unscheduled events until return. Warning captures
keep their own wrapped terminal date even when no terminal is queued. Native's
shared live event pointer becomes independent saved values, consistent with body
46. The catalog recipe/raw computer-name argument is a standalone text adaptation.
No private event handle or VM state is saved.

[caught-legal-contract](../../tests/caught_legal.py) compares every 0..31 mask for
Player, ordinary person, Agent and mailbox actors against an independent request
oracle. It covers nonzero statuses, both bits, exact sorted and insertion order,
raw names/IDs/address/reason bytes, uint32 date boundaries, missing identity,
queue/sequence exhaustion and failed-candidate preservation. Custom providers
change kind, dates, order and text, emit no requests or independent warning-only/
terminal-only captures, and exercise phase, handle, duplicate, authority, limit
and cancellation failures. Fresh-process continuation reselects a failing
scheduling provider while executing its saved prior NPC requests through warnings,
shooting, later arrest/news and checked saving. No live caught caller is enabled.
Base 0.229.0/runtime v214 add the request provider and retire one seizure export;
body 46 is unchanged.
