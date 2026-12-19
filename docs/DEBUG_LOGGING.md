# Debug logging

Implemented, 2026-11-13. The core, CLI, Lua bridge and initial component sites
are complete. Git retains the completed instrumentation checklist.

Debug output is off by default. Numeric verbosity is cumulative, from 1 through
5. It is independent of error severity; essential errors remain visible when
debugging is off.

Failure records should name the operation, its stage and the rejected
condition. Include safe observed values and expected limits when they help
diagnose the failure. Translate provider failures into engine-owned categories
and keep raw exception payloads private.

### Error references and operation traces

Use [`Debug::ErrorReport`](../src/debug/error_report.h) for handled failures
that cross a subsystem boundary. The report carries a stable cause code, safe
details, a C++ file and line, and the enclosing operations. Add frames from the
failure outward. Emit the report at the recovery boundary, with the outermost
frame printed first. Reports start their message with `error: ` and are visible with
debug output off. Source paths are trimmed to repository-relative names where
available. For an unclassified exception, capture the reporting site and name
the operation that failed.

The `HE-` reference identifies one occurrence within the process. Log Deleter
allocates it for the task and includes it in the targeting and failure records.
Autosave retains it with the worker's result until the main thread handles the
failure. The dialog displays the same reference and catalog recovery text. The
first users are Log Deleter, profile and session load, autosave, logoff and quit.
Use stable identifiers and counts in the trace. Exclude profile names, absolute
paths, entered text and arbitrary `what()` payloads.

| Command | Debug output |
| --- | --- |
| No debug options | Off |
| -v | All components, level 1 |
| -vvv | All components, levels 1–3 |
| --debug | All components, level 1 |
| -vv --debug graphics,sound | Graphics and sound, levels 1–2 |
| -vvvvv --debug scripts | Scripts, levels 1–5 |

Repeated -v options add together. More than five, unknown component names, empty
comma-separated entries and invalid Lua levels are rejected. --debug=NAME,NAME
is equivalent to --debug NAME,NAME. Repeated component selections form a union;
a bare --debug selects all. An explicit verbosity overrides the level-1 default
of --debug. Debug options are parsed before existing launch-mode options.

### Slow frame phases

Use `hacker-elite --play -vv --debug=general` to investigate pauses. The frame loop
measures input dispatch, update, draw and present independently. A phase taking
at least 25 ms records elapsed microseconds and the calling thread's session
encode count. Each phase reports at most once per second. The timer excludes
SDL event waits. The count excludes encodes on worker threads.

Add `world` to the component filter to see world preparation, recipient mail,
computer publication preparation and individual scheduled events taking at least
25 ms. Event timings are included in the world preparation total when that
dispatch admits the event.

## Components

One central registry supplies the C++ enum, CLI names and descriptions, and Lua
lookup. C++ logging accepts the enum rather than arbitrary component strings.

| Name | Scope |
| --- | --- |
| general | Startup, shutdown and slow frame phases. |
| resources | Mounts, precedence, resource origins and decode failures. |
| content | Dependencies, replacements, selected providers, catalogs and identity. |
| graphics | Renderer/viewport, SDL texture failures, font setup and layout bounds. |
| sound | Output setup, track/effect transitions and playback failures. |
| scripts | VM preparation, failed loads/exports/contracts, cancellation and budgets. |
| ui | Published frontend views, control replacement and modal lifetime. |
| input | Focus/composition and targeted pointer dispatch/coordinate conversion. |
| saveload | Profile discovery, record stages, generations and autosave. |
| connections | In-game routes, authentication and disconnects. |
| tracing | Active trace progress, access-log evidence and deletion outcomes as each mechanism exists. |
| tasks | Task launch, CPU share, callback failures and retirement reasons. Decrypter reports bound targets and final results at v1, and ignored targets at v2. Voice Analyser v2 logs committed phase/count transitions. Waveform and caption reveal stay quiet. |
| tutorial | Chapter/lesson transitions, objectives, replay and cleanup. |
| world | Initialization, time changes, purchases, mail and recurring interest. Level 3 records which scene prepared a campaign ending and its game date. A later scene can replace that candidate in the same update. |
| mission | Admission, Contact negotiation, assignment, progress, outcomes and stats. |

Successful texture uploads stay quiet at every verbosity. If SDL fails a
texture operation, the graphics error identifies the failed step, texture
type (image, glyph mask or button background), source dimensions, sampling
mode, renderer and SDL reason. Glyph mask diagnostics omit the glyph ID and
the text being rendered.

Use `./hacker-elite -vv --debug mission` for admission and Contact decisions.
Level 1 distinguishes published outcomes from rejected or interrupted actions.
Level 2 records candidate decisions with the selected provider, rank and rating
requirements, payment terms, negotiation attempt flags and reply catalog IDs.
The reply ID distinguishes an agreed increase, refusal or already-used attempt
without logging the conversation text. `-vvv --debug mission` also records each
candidate negotiation draw with its inclusive bounds and result. Candidate
records can precede a dropped or rejected change; only publication records
confirm session effects. Custom rules report their selected outcomes without
assuming they use the default policy. Criminal-history diagnostics record only
availability and the presence of a newline, never the record text.

Use `-vv --debug tracing` for accepted active-trace hops, or add connections to
include route/authentication changes. Start, stop, caught and rejected-publication
records use v1; hop/deadline changes use v2; monitor changes use v3. Progress
includes the target, reached host, completed/total steps, game date and actual
deadline. Nominal remaining time is labeled separately and is not a countdown.
The session emits these records after checked publication, including the terminal
hop before caught teardown. Active caught records include canonical action,
selected immediate/response/legal providers and the counts of fines, notices and
legal requests added by those phases. Counts describe accepted operations; a later
mail/event phase can consume an added item before the same world command publishes.
A still-connected terminal trace can report another native caught call on a later
eligible update. Repeated unchanged requests and ticks stay quiet.
Closing or hiding Trace Tracker does not stop diagnostics. Session replacement,
restore and reset report retirement of a live trace once.

Company contact actions report committed phone availability, actual link insertion,
location reveal and resulting link count under connections v2. Stale or consumed
publication reports a safe v1 reason. Prepared/discarded actions emit no success,
and no role name, phone caption or credential is included.

Bank parent completion reports the committed bank-administration access scope under
connections v1. Password/voice/cypher returns retain the child scope until final
aggregation. Entered credentials, sample names and verification-caption reveal
stay out of diagnostics. Computer-log deletion uses the existing tracing records.
Bank Records entry and Commit report committed target, ordinal, stable record ID,
field count, appended-log count, handled/unavailable scope and selected providers
under tracing v2. A denied permission preparation names Proxy or access at v1
and is labeled as preparation.
Displayed field keys/values, owner names and passwords stay private. Discarded
allowed candidates emit no publication success.

Trace triggers name the actual security input, not an inferred Lua reason.
Failed Desktop world/security updates identify the evaluation, presentation or
publication stage once until an update succeeds. Provider diagnostics under
scripts retain their separate safe error categories. A stale security command
reports rejected publication, without a successful trace outcome. Accepted access
log writes report action, target, appended/marked counts, handled/unavailable scope
and provider at v2. They omit raw log metadata and entered text. Saved type-6
passive attempts report committed log-led discovery below. NPC uptake reports
its published assignment and schedule. The
[combined journey](evidence/access-log-tracing.md#combined-diagnostic-journey)
checks bounces, live deletion, scheduled discovery, warning UI and fresh-process
continuation with output off/on for default/custom recovery. [Tracing acceptance](TRACING_PLAN.md)
maps the supported callers; active hops do not claim log-led discovery.

Log targeting reports Proxy, unavailable-log-bank and stale-preparation
rejection at v1, with the selected security provider. Allowed clicks with no
selected tool or an unrelated tool report their distinct reason at v2. The live
Log Deleter reports admitted targeting, interruption, retirement, failure
and completion at v1. Failure records include the stage, selected provider and
any safe input or policy rejection, such as the observed host count and world
limit or a Lua budget failure. Phase transitions and committed index-only edits
use v2. Completion reports actual
bank change and retained-original count, without claiming a broken trace chain.
Prepared rule candidates emit no success record. Hidden views pause work without
poll diagnostics. Neither rows nor tool records emit descriptions, actors,
original contents, entered text or private exception payloads.

The breach sweep reports committed admission outcomes at v1 with target, physical
slot, mission ID, date and selected generation provider. Committed paired/visible
suspicion transitions use v2 with old/new flags and reset provider; unavailable
legacy banks and trace-action/incident/news context use v3. Published news emits
one v2 record with target, slot, publication date and generation provider; no
headline, body, actor or log contents are included. Unsupported categories and
replacement omissions say news=skipped. Dropped, stale or failed preparation emits
no successful admission or evidence transition. There are no per-slot polling records, actor names,
temporary usernames/passwords or raw evidence payloads.

ALL theft/deletion completion reports its committed investigation at v1, with source
mission ID, first-link target, outcome, new mission ID, publication date and
selected generation provider. Committed theft news emits one v2 record with source
mission ID, publication date and generation provider, before the investigation
record. Neither message includes news text or captured file-bank contents.
Declined custom policy stays distinct from created.
Preparation, stale publication and failed consequences produce no successful
completion record. These records do not imply that an NPC has accepted the job
or traced a log. Mail-completion records precede breach-event records from the
same world publication, matching their preparation order.

Ordinary generation emits an ALL-theft candidate record at mission v3 with
source target, selected child provider, resource/bank availability and current
host/computer counts. It precedes child preparation and makes no committed
publication claim. It omits file titles, account names and passwords.

Saved NPC type-6 attempts emit one committed v1 outcome with investigator ID,
actual head ID, target, attributed actor index, selected providers, event sequence,
scheduled date and execution date. Empty, exhausted, admission-skipped and caught
remain distinct. At v2, ordered evidence operations and log lookup/hop progress
report recovery, clearing, actual next hops and stop reasons. V3 adds rejected
candidate-slot reasons. Only captured host IDs are printed for hops; raw owners,
log data, credentials and message text are omitted. Evidence-operation records
describe accepted operations, including clearing that a later caught disconnect
may mark again. Dropped, stale and failed preparations emit no successful attempt
record. File, bank-transfer and shutdown attempts have their distinct records
below; [tracing acceptance](TRACING_PLAN.md) maps their owning checks.

NPC uptake reports accepted assignments at v1 and no-assignment notifications at
v2. Records include investigator/mission IDs, birth status, attempted/recurring
dates, actual grant counts, optional advance amount, cohort/offer counts, selected
providers and event sequence/due/execution dates. A no-assignment notification can
still create an investigator, matching native ordering. Preparation, dropped
commands and failed later phases emit no successful uptake record. Actor names,
account identities, credentials and rendered log descriptions remain private.

Deletion news emits committed v2 target/date/provider records. Failed preparation
emits v1 engine-owned phase/provider and runtime, instruction, heap, host-call or
cancellation cause. Arbitrary Lua error payloads and news text remain private.
The committed records follow earlier breach observations in native order.

NPC ALL-file execution adds committed v2 connection route/hop, cleanup position,
visible-edit and appended-log counts, relay births and selected child providers.
The v1 attempt record includes selected policy, head consumption, removed-file
count and file-consequence investigation/news outcomes. No-op, retained heads
and consequences without formatting have distinct outcomes. Original evidence
remains independent of visible cleanup.
Failed later children and stale/dropped commands emit no successful connection,
file or attempt record. Failure context preserves engine-owned child phase/provider
identifiers without raw Lua payloads.

NPC bank-transfer execution adds committed v1 settlement outcome and selected
settlement-provider fields to the attempt record. Transferred, refused and omitted
settlement remain separate from investigation outcome and head consumption. A
refused default transfer can still create an investigation. Custom consequence-only
execution has a distinct outcome. Amounts, account numbers, owners and receipt
payloads remain private. Failed later consequences or stale publication emit no
successful settlement or attempt record.

NPC shutdown emits a committed v2 target/provider/event record with was-running
and changed flags. An already offline target reports changed=0. The v1 attempt
outcome remains separate from head consumption, including custom retention.
Prepared, dropped, stale and failed commands emit no successful shutdown record.
Only the resolved target ID is logged; display text stays private.

Matching Player teardown additionally reports a committed v1 target, reached
cursor/route extent and lost-login count. A trace hop prepared before passive
attribution is logged before retirement with reason passive-caught. This does
not emit an Active trace caught record. Failed preparation retains the existing
safe parent phase/provider diagnostics.

Caught warning/code preparation emits no tracing success. Its notices,
credentials and RNG remain private until a complete caught transaction publishes.
Unsupported fines and failed preparation must not be reported as sent warnings or
committed code changes.

Daily fine callbacks report committed removal/request counts and both selected
providers at tracing v1; v2 reports removed mission IDs. Empty scans, preparation,
dropped/stale candidates and failures emit no successful expiry record. These
records do not claim that queued legal requests have executed or found a hop.
No offence, payer, destination, receipt or message text is logged.

Account-change claim consequences report source mission, bank target, selected
factory outcome, created investigation ID and date at tracing v1, with provider
attribution. These records publish only with the checked world. Retry/unmatched
claims, dropped candidates, stale publication and failures emit no successful
investigation record. A declined factory is labelled declined. No account number,
owner, transfer amount, credential or claim text is logged.

Explicit fine abandonment reports its committed fine ID, added message/request
counts, date, mail provider and selected failure provider at tracing v1.
failure-selection names the configured child even when a custom parent omits
that child; counts describe actual publication. First-release confirmation,
ordinary abandonment, preparation, cancellation, stale candidates and failures
emit no successful fine-abandonment record. Queued requests are separate from
their later execution. No caption, employer, payer or mail text is logged.

Passive LogTraceRule lookup/attempts return ordered recovery, paired clearing,
next-hop, rejection and unattributed-endpoint observations in private candidates.
They emit no committed record. Live scheduled
investigation publication remains separate; its owner must consume those actual
observations and must not repeat the mutating lookup to reconstruct diagnostics.

## Useful output

Level 1 records lifecycle, failures and significant outcomes. Level 2 records
meaningful state transitions and reasons. Level 3 adds targeted identifiers,
bounds and validation context. Levels 4 and 5 are available without initial call
sites. Never log each frame, mouse move, clock tick, work iteration or audio
refill. Log a blocked tutorial objective on a relevant action or changed state,
not on every predicate poll. Report a failure at the owner that can explain it;
do not repeat the same error at every layer.

At every level, name the operation and include enough safe context to tell why
the event occurred and distinguish it from another occurrence. Use verbosity to
choose which events to emit. Keep each emitted record interpretable on its own.
For task logs, the owner and instance identify one launch. The registry records
resource allocation and retirement reasons. Task owners report target decisions
and committed outcomes using safe identifiers. Releasing cursor selection alone
does not report a completed operation.

Output goes to stderr with each component padded to the width of the longest
registered name. Verbosity controls which messages appear. C++ and Lua share
the same stream, and disabled C++ messages avoid formatting.

```text
[general    ] Application exited status=0
[saveload   ] error: ref=HE-1 ...
```

The small standard-library core introduces no SDL dependency into resources or
scripts, and no new third-party dependency. Output must not throw into gameplay.
No formatting, allocation or console writes belong in real-time audio callbacks.

Use stable internal IDs and counts. Do not log entered text, passwords, cracking
guesses, message bodies, attachment contents or complete save records. Diagnostic
strings are developer text and do not enter player catalogs. Escape line breaks
and control bytes so a script cannot forge another log record.

Dialogs log the displayed title and body once after successful
publication. Normal messages and questions use `ui` v2; errors use
`MessageBox::showError` and v1, including through PublicServerControls. Rejected
opens, caption reveal and repeated drawing do not log the text again. This
applies to dialog copy, not input fields or private mail views.
The logger's usual record-size bound and control-byte escaping still apply.

HUD notification arrivals use `ui` v2 for published row counts, the arrival cue
and prepared motion starts with kind/slot/ID, origin, target, duration and queued
time before the first HUD update.
Completion uses v3 with elapsed time. These are lifecycle records, not per-frame
motion or mail-content logs. Accepting a mission creates a mission icon and uses
the same newmail.wav arrival cue as email.

VM readiness uses `scripts` v3. Person-record generation creates a scoped VM per
record, so many readiness records during world creation are expected at that
level. Failed loads/exports/contracts use v1 with provider, behavior, script,
export, configured limits, source line and host name when available. Budget/cancellation reasons
are reported explicitly. Arbitrary Lua error payloads stay private because they
can contain host-returned credentials; the diagnostic location still identifies
the failing code. C++ carries the failure category through initialized-computer
preparation so startup can distinguish a limit failure from generic content errors.

## Lua contract

The binding is host.debug(component, level, message), returning nil.
It uses the registered names and integer levels 1..5, with bounded messages and
the existing host-call/instruction limits. It is available to selected custom
providers through the same path as base rules. The host adds provider/behavior
and current export identity; script text cannot override those fields. The
existing sandbox still excludes print, warn, io and Lua's debug library.

Logging configuration never enters saved state, gameplay fingerprints or RNG.
Changing this exposed host surface versions scriptRuntimeContract and content
requirements. Rule source changes retain their normal content identity. Verify
matching outcomes with logging off and on, and custom-provider attribution and
failure separately. Diagnostics are not an alternate publication path.

## Adding diagnostics

Use `HE_DEBUG(2, Debug::Component::Mission, "Board offer selected mission-id=%u", id)` in C++.
Register a new component in `src/debug/components.def`; do not add private string
channels. Lua uses `host.debug("mission", 2, "Offer candidate id=" .. id .. " type=" .. kind)`
and declares `debug-log-v1`. The common binding adds the selected provider and behavior IDs.

The standard-library implementation meets the current needs with bounded printf
formatting, a mutex for complete records and atomic filters. A separate C++ or
Lua logging package would add configuration and dependencies without replacing
the registry, CLI validation or sandbox binding. There is no runtime log file
manager; use stderr redirection.

Initial instrumentation covers existing mechanisms only. Sound has no starvation
counter. Routine task work and world ticks stay quiet. Mission logs cover supported
offer preparation, admission, Contact and file claims/completions. Future
campaign mechanics remain unimplemented. UI movement and further task phases
can gain logs when a concrete diagnostic need appears. Levels 4 and 5 currently
have no production sites.
