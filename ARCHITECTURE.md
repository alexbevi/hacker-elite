# Standalone architecture

Hacker Elite is a C++20 application. [README](README.md) covers building/running;
[AUDIT](AUDIT.md) tracks capabilities; [STATUS](docs/STATUS.md) records open
acceptance; [the runtime inventory](docs/runtime-inventory.md) maps active rules,
owners and hosts. Read the contract for the affected module rather than a slice log.

The selected Proxy/Firewall work rules share SecurityDisableRule's captured
system observations and private result validation. Each Lua provider owns its
budgets, eligibility and trace policy. Both tools use the same C++ task and
window lifecycle; checked security publication keeps live permissions consistent.
[Contract](docs/content/file-tools.md#security-disable-work-candidates).

## Runtime ownership

| Owner | Responsibility |
| --- | --- |
| [Application](src/app/main.cpp) | SDL lifetime, launch options, frame loop and platform integration. |
| [Frontend](src/app/frontend.cpp) | Login, onboarding, profile/session preparation and screen handoffs. Presents the [loading frame](docs/evidence/login-loading.md#loading-frame) before synchronous Login restore. |
| [Desktop](src/app/desktop.cpp) | HUD, maps, local/remote panes, task windows and presentation of committed effects. |
| [GameSession](src/game/game_session.cpp) | Canonical world, session clock/RNG, transient tasks, access authority and checked game operations. |
| [ContentSet](src/content/content_set.cpp) | Pack resolution, explicit replacements and selected rule activation. |
| [Resources](src/resources/resources.cpp) | Retail archives, loose-file precedence and explicit dataset variants. |
| [UI](src/ui/) | Controls, input/focus, text/layout, rendering, animation and callback lifetime. |
| [Audio](src/audio/) | Decode/mix/output, music and UI cues. |

Lua owns game-state decisions, world data, gameplay timing and outcomes. C++ owns
UI/UX flow and mechanisms. Mixed operations separate rules from presentation;
rules emit semantic results rather than opening screens or playing sounds.
The [ownership contract](docs/script-boundary.md) defines this boundary.

Use values, standard containers and RAII. Prefer unique ownership; document
borrowed lifetimes. Keep module boundaries tied to callers and state ownership.
Do not add a service locator, an engine-wide context or a compatibility framework.

## State and publication

[SessionState](src/game/session_state.h) owns durable world facts. Prepared
operations capture their input values and authority, run the selected rule and
validate the candidate. Desktop prepares affected views and cues before one
checked publication. Failure, cancellation or stale authority leaves the accepted
world and views intact. Commit does not rerun Lua or consume more RNG.

New games use the pinned Linux game's glibc draw stream implemented in C++.
The candidate owns the generator state, and each prepared operation copies
it with the rest of its inputs. Standalone saves restore the original
per-session stream, including the xorshift stream in older saves.
[State and wire format](docs/content/sessions.md#session-random-stream).

The [Links and Records ADR](docs/adr/0001-links-and-records-publication.md)
records their borrowed lifetimes and the order of session and view publication.

### Session commands and presentation

[Session commands](src/game/session_command.h) are the Desktop entry point for
speed and pause, world dispatch, draft storage, mail submission, abandonment and document
delivery. A command owns its inputs. Preparation returns a move-only result tied
to the accepting session revision. Presentation may borrow the proposed state
until publication. Progress-only world ticks also require explicit commit, with
no replacement world or views. A terminal result commits through the checked
save-before-publication path.

[World updates](src/game/session_world_updates.h) keep one prepared proposal
with a session revision and sequence. Desktop borrows its preview for
presentation and answers with acceptance or rejection. A duplicate or stale
reply leaves the accepted session and any newer proposal intact. Terminal
acceptance uses the same proposal identity and saves before publication.
The SDL owner prepares views and consumes replies. A single worker evaluates
due ticks at Very Fast while disconnected with bundled gameplay providers.
Each job captures the accepted world and security descriptions. The worker
uses private rule instances and returns a prepared result that requires
the original revision, security and access epochs, and current world facts
before presentation. Mounted readers serialize extraction within each archive
because miniz mutates its error state during reads. The clock holds its current date while the job is pending.
Connected, idle and replacement-provider ticks use their live rule owners.

Desktop publishes [HUD state](src/game/session_hud_state.h) for the header and
notifications. The header receives the date, speed and visible location. It
sends speed requests back to Desktop for dispatch. Notifications own the IDs
and text recipes for their accepted rows. Desktop prepares changed rows
alongside world commands and publishes them after commit. The HUD owns local
animation, controls and cues.

Desktop supplies [file-tool state](src/game/session_file_tool.h) to the shared
task window. The window owns its controls, animation and editor. Selection,
close and log-edit commands return through the session's revision and task
identity checks. Task results still preflight captions and affected world
views on the SDL thread before publishing their gameplay changes.

### Opening and world preparation

New-world preparation gives the selected opening calendar access to the shared
recipient, event and starter-mission commands on one disconnected candidate.
Selected registration creates the account and Player records on the warmed
candidate. Delivery then uses its date, RNG and mail/board counters. First-save
retry retains that completed candidate.
Recurring interest captures the saved Player account list for one Lua event call.
Lua owns iteration, charges and the successor; BankLoanInterest composes the actual
current/additional loans and ordered notices in a private world. SessionSecurity
retains queue admission and checked publication. [Contract](docs/content/banking.md).
Current-account selection stages owner promotion/demotion with selected security
bank descriptions. Checked publication preserves connection/trace and customer
lifetimes, advances the security command epoch and retains the session revision.
Finance, pending dials and bank pages use captured account references.
GameSession's publication scope checks session ownership, lifetime, cancellation
and, for connection-bound work, the access epoch. The caller still checks its
provider, target and captured dependencies. Compare those values directly in
memory. Prefer the affected fields or bank for local changes. Keep a complete
typed comparison for effects spanning the world, ignoring storage generation.
Encoding belongs to the save boundary or an explicit capacity check before a
size-growing publication. It is not a freshness check.
A physical LAN connection owns the current node and checked staged path.
The selected pursuit rule uses the same path and can start an active trace or
prepare a catch. A catch publishes the investigation assignment, scheduler and
disconnect together. Switching nodes revokes remote authority while keeping the
physical connection and its discovery tasks. A dial-up location owns its
route address and entry node. The LAN computer owns security, logs and files.
[LAN access contract](docs/content/authentication.md#lan-dial-up-entry).
WorldSchedule retains copied person legal event payloads independently of warning
copies. SessionState owns optional ordered news, with raw metadata and literal or
catalog text. Body 46 persists these facts without running legal/news
rules; unknown older history stays unknown. Selected legal candidates compose
status/administrator replacement, any new actors, arrest news and RNG in one
owned world result. New-session news capture is selected policy; known history
skips initialization. The due-event dispatcher publishes complete legal candidates
with queue removal.

### Orders, tools and scheduled effects

Hardware orders use the selected `hardware.market` policy for offers, eligibility,
warning and installation. C++ retains the Internal Services grant and publishes
the charge and queue together. World dispatch applies checked hardware and mail
changes with queue consumption. Body 64 retains the paid price and hardware
value. [Contract](docs/content/services.md#hardware-upgrades).

Gateway exchange uses the selected catalogue quote and exchange policy.
Desktop preflights confirmation and mail before the session publishes payment.
World dispatch moves the ordered definition to a ready slot. Session opening
applies that slot before Desktop prepares the restored views.
[Contract](docs/content/services.md#gateway-exchanges).

Connection Analysis routes a device ordinal to the selected bypass task.
The selected Lua behavior decides whether the installed program can bypass
that device. The C++ task changes the live security description and releases
the flag on pause, close or connection replacement.
[Contract](docs/content/software.md#security-bypass-tasks).

Selected `missions.frame-user` reads ordered news metadata for the saved type-5
objective. `world.mail` owns retry, score penalty and payment decisions. C++
scopes the query and counters to the captured assignment and validates their
publication with the reply and pending-mail removal. [Claim contract](docs/content/mail.md#frame-user-completion-mail).

Framing generation composes selected person, Internal Services and public-bank
birth in the existing mission update. The public-bank factory stages the new
computer, administration requirements and empty account bank. The world
publication commits those facts with the offer, RNG and next deadline.
[Generation contract](docs/content/missions.md#frame-user-generation).

Running security sweeps compose pending file-deletion news after log admission
and before credential rotation. Lua owns the category draw and selected news
query; C++ stages the captured bank flag, news and RNG in the same guarded world.
Refilling a bank preserves its pending flag until accepted news consumes it.
[Contract](docs/content/security.md#all-deletion-news-candidates).

### Boot and restore

Opening and boot completion reserve bounded canonical storage before views borrow
it, so checked births append without moving existing host/computer/actor owners.
New security descriptions and authentication authority are prepared before commit.
The public server can prepare a private world with an unregistered Player.
The first menu update runs the clock before admitting a world sweep. The
frontend keeps the same world through Player registration and gateway setup.
A registration action in the input batch completes before the next frame
updates that world.
At the connected checkpoint, opening rebuilds authentication and security
before publishing the first save.
Selected caught-legal scheduling owns both native legal bits, event kinds, catalog
reason keys, dates and request order. C++ supplies invocation-only event captures,
immutable canonical payloads and validated private queue insertion. Warning copies
retain complete values independently of queued terminals. Seizure warning/resolve
remain a separate policy; its old ordinary-only scheduling export is retired.
Complete caught admission must compose the earlier effects before publication.
See [the storage contract](docs/content/sessions.md#saved-person-legal-events-and-news)
and [candidate API](docs/content/security.md#person-legal-candidates).
Desktop commits ordinary security progress through a scoped frame update without
copying the world. An admitted sweep with known empty recipient queues and no
strictly due event publishes its selected cursor directly. It needs no world
snapshot, complete validation or replacement views. A selected dispatch or caught
effect creates owned world snapshots and retains the presentation-preflight and
checked-publication boundary.
Authentication reuses validated account authority when record banks match by
value; changed banks still validate and compare their account projections.

Tasks, connection grants, tool windows and tutorial cursors are transient.
Restore shares one decoded storage snapshot between terminal/live routing and
session preparation. Publication re-reads slot bytes and decodes only changed
records, retaining generation, recovery and same-generation edit checks.
After a successful Login restore, [GameSession::publishLogin](src/game/game_session.cpp)
resets the world update cursor so the next eligible tick can run immediately.
Direct publication and quickload retain the prepared cursor.
Restore rebuilds transient owners from saved facts.
Callback retirement follows the owner lifetime; closed/replaced views cannot
publish through old callbacks. C++ owns navigation and presentation clocks;
game clocks and recurring schedules belong to game rules and saved world state.

### Authentication and identity

Authentication tracks entry scope separately from a principal's name and level.
Configured high-security password/cypher identities remain partial and cannot
authorize remote operations. Lua supplies identity and level; C++ binds a cypher
proof to the live page, connection and unchanged cell count. Parent review stages
levels and ordered trace requests together. Authenticated child return combines
the unpublished identity, Login security effects and parent capture/tracing;
destination preflight retains the original source registrations until commit.
Final publication stages selected
levels/principal with one known-score increment, preserving unknown history.
Both recheck the full world and live page before publishing. Desktop and
HighSecurityPage own welcome, parent, UserID, cypher and menu transitions;
weak page proofs cannot keep retired controls alive. The transient grid uses
presentation time and RNG. Full-world creation defers Contact facts until
selected criminal preparation supplies canonical registered history. The default
[record opening](docs/content/records.md#new-session-record-opening) creates the
fixed record roles before people and runs each selected record rule during that
person's creation. The [fixed-service opening](docs/content/world.md#fixed-services-during-session-opening)
prepares the supported fixed services before ordinary companies. C++ stages all
phases and their RNG with the opening candidate.
Purchased Decypher work and bounded
controller acceptance are implemented; criminal search/edit operations follow
separately.

Password-only challenge facts have their own optional computer value, separate
from account records and cypher/parent levels. Storage preserves known secrets and
signed difficulty; older unknown facts stay unknown without executing a rule.
Selected opening prepares missing canonical public-service challenges after
financial facts, using a scoped initializer and staged RNG. Known values skip the
provider and resources. The selected password query prepares InterNIC authority
with a separate access-log event in one checked transaction, without a UserID
security event. The shared scoped Password Breaker task targets raw challenge
facts through a distinct selected entry, without an account multiplier or
authentication grant. PasswordScreenPage now owns InterNIC's single-field input,
remembered-code reveal and scoped raw targeting. Desktop preflights administration
before publishing the password grant/log; PublicServicePage and LogScreenPage own
administration/Logs return navigation. Bank raw password returns use the same
mechanism with a live password-child proof and checked parent capture. [The contract](docs/content/records.md#password-only-challenge-storage)
keeps persistence separate from missing preparation and live authorization.

Voice Analyser download arithmetic has a separate selected candidate rule.
Lua computes required work and bounded completion counts; C++ owns file identity,
placement, task visibility/cancellation and recording/analysis/playback phases,
accurate-time deadlines, waveform RNG and audio. The candidate API exposes scalar
work facts and bounded numeric helpers without UI phases or file handles.
[The contract](docs/content/file-tools.md#voice-analyser-download-work) retains
zero required work and live extended precision. VoiceAnalyserTask binds scoped
files and publishes stored recordings after preflight. VoiceAnalyserWindow owns
native controls, caption reveal and retained selection/follow state. Desktop supplies a current typed phone observation.
Playback can preflight the current VoiceAnalysisPage through a typed callback.
The child owns selected identity candidates with per-playback weak proofs; replay
retires pending returns without replacing controls. Access preparation retains
the candidate for retry without rerunning Lua, and checked parent capture supplies
only partial voice identity. Desktop wires that callback to the bank voice page
and combines each child return with destination preflight. [The child contract](docs/content/authentication.md#voice-child-and-playback-publication)
keeps displayed success separate from authority.

Companies separately own optional raw administrator and managing-director names.
Storage retains known and unknown facts without resolving people, choosing defaults or running native
replacement policy. Selected missing assignment now stages administrator names
and any ordinary-person factory fallback with the same world/RNG candidate. Lua
owns selection and draw order; C++ resolves the complete actor cohort and restricts
writes to missing names. The v2 initializer retains the first native selection as
the director before selecting an administrator, without another RNG draw. Dynamic
company creation captures the default constructor director Unlisted. Known
administrators skip this phase even when historical directors are unknown.
Opening prepares this phase after initial offers and before Contact/schedule facts. Known names skip initialization. A separate selected
policy now handles reverse-order administrator replacement after an explicit raw
status request and repairs resolved nonzero administrators during restored opening.
C++ stages the requested canonical status; Lua owns its administrator consequences.
Status, administrator names, factory effects and RNG remain one candidate.
Status replacement and restored repair preserve director names. Pending legal
events use the shared checked status/administrator publisher. Caught-event
admission remains separate.
[Contract](docs/content/records.md#selected-company-administrators).

The separate selected voice-identification query observes the owning company's
captured administrator and returns an owned child identity or denial. It leaves
the existing six-entry authentication API intact. Lua owns name matching and the
identity outcome; C++ validates canonical facts and supplies no live grant, RNG
or UI operations. The C++ voice page binds playback lifetime to a retained
partial result and checked bank-parent publication.
[Contract](docs/content/authentication.md#voice-identification-candidates).

VoicePhonePage owns phone presentation and accurate-time audio steps. The selected,
host-free world.voice-phone query owns status-based answering; C++ resolves the
canonical phone/person and rejects unknown status. Desktop preflights the complete
transcript before publishing the normal connection and access logs. Hidden controls
pause observation; disconnect retires the page. Presentation RNG is separate from
saved gameplay RNG. Phone state is transient and grants no remote authority.
CompanyContactPage now owns the bank's contact directory and phone Add controls.
GameSession prepares raw-name phone-link/reveal candidates without Lua, RNG or
authority changes. Desktop preflights the view and publishes under complete-world
and connection guards; the page owns Back/Escape and callback retirement.
The analyser and bank voice child use their separate C++ presentation owners.
[Contract](docs/content/authentication.md#voice-phone-calls).

Bank customer UserID and administrator verification are distinct entry scopes on
one computer. Protected account password candidates now carry a weak live-page
proof with their password-child origin. Closed, expired or retyped pages cannot
publish them. Accepted identities release the proof at checked publication.
Customer bank UserID keeps full account scope independently of captured parent
requirements and cannot supply that administrator password child. Existing Lua
authentication/permission rules keep their contract. Body 40 stores voice as a
third requirement kind. Selected high-security-v3 prepares missing criminal/bank
requirements and bank cypher difficulty without changing known setup. C++ returns
one private cohort candidate; Lua owns order, levels and missing difficulty.
Desktop now routes bank password, voice and cypher children through checked
returns, then preflights administration before publishing the aggregate/reset/count.
A separate transient bank-administration scope authorizes bank host Logs;
customer identity and partial children cannot supply it. Lua still owns the
permission threshold and selected denial. Bank menus, Logs return and installed
Log Deleter use these scoped operations. The same administration scope now
protects View All Accounts and Commit. HostRecordPage owns the noneditable
ordinal browser and cached owner projection; selected records.bank-access owns
Commit permission, and world.access-logs owns its entry/Commit evidence.
GameSession publishes record/log banks and the authentication capture together
after presentation preflight and complete-world/lifetime guards.
For a File Server row click, GameSession stages the selected access-log write
alongside the file target. The page supplies the absolute display row and
preflights the visible result before either change publishes.
Company Internal Services shares that browser and access-log publisher.
Its separately selected records.company-access rule owns Commit permission.
The company Links page reuses C++ directory navigation and checked discovery
under the existing links.list permission.
Bank customer Names are independent of unique numeric account references.
Selected Lua authentication finds the first joint Name/Password match; C++
customer reads independently resolve the first sanitized Name match to its
Account Number. Duplicate bank Names retain record order through saves.
[Native boundary](docs/evidence/password-administration.md#bank-parent-scope-and-state).
[The bank record contract](docs/content/records.md#bank-administration-records)
defines its saved-field ordering adaptation and the distinct login/account keys.

### Actor history and population

Actor-history opening phases share one private candidate and validate its complete
world before and after ratings, connections and incoming-mail preparation.
Standalone domain calls retain their copied-candidate contract.

Population and mailbox people own nullable raw ratings independently of status
and identity. Population agent facts own the handle; financial facts own account
references. Their retained rank and credit move structurally into the canonical
person rating owner when decoding older records. Unknown fields remain unknown.
Player observations continue using its existing displayed/mail owners. Generation
hosts preserve their numeric contracts while writing the canonical person.
New person/agent and mailbox creation now compose selected world.actor-ratings
queries. The default owns constructor/setter values in Lua and shares thresholds
with default mail policy. Opening prepares only missing old fields; complete
actors skip rule activation. Per-actor queries use fresh VMs without RNG or UI hosts.
Selected uniform preservation keeps missing history through one separate query
per domain; omitted or false policies retain per-actor preparation.
C++ validates the scoped result and publishes it with the parent world candidate.
Selected world.rating-change now composes signed score transitions and canonical
notices for all actor kinds. world.caught-immediate composes counters, existing
criminal-record edits and ordered rating changes in one private candidate. Lua
owns formulas and notice decisions; C++ validates/scopes operations and delivery.
world.caught-response composes scoped warnings, selected fine assignments and
direct code changes in one private world, preserving shared IDs/RNG and canonical
inbox order. Lua owns company-size fine amounts, deadline rounding and call order;
C++ composes the selected factory with assignment and RNG. Independently selected
missions.fine-assignment supplies optional upfront policy; its account balance/log
effects share the assignment candidate. Selected daily phase initialization now
prepares only unknown history. Complete caught action bits and live admission remain separate.
Selected missions.fine-failure now prepares unpaid-fine legal requests. Lua owns
178/180-minute timing, seizure/arrest choice and signed jail-year terms; C++ shares
owned warning copies and insertion handles with caught legal requests. The caller
still owns publication. Selected missions.fine-expiry now composes strict due-list
traversal, the existing fine-failure child and assignment removal in one private
world. Its host-free cadence query does not seed an event. Body 48 now retains
unknown/disabled/enabled daily phase history in WorldSchedule with one queued
cursor when enabled. Pure storage and opening do not activate expiry. Known
enabled events now run through selected expiry and legal requests in the shared
mail-first/two-pass dispatcher. Queue-aware private candidates preserve detached
periodic entries; full validation and publication retain removals, requests and
the prior-event successor together. Host-free fine-expiry-v2 initialization chooses
a date or disabled policy only for unknown phases. New worlds default to now;
restored unknown history defaults to a documented one-day migration delay.
Committed diagnostics use prepared provider identifiers and actual removal/request
counts; dropped candidates emit no success. [Contract](docs/content/missions.md#selected-fine-expiry).
FineObjective now owns the captured payer, destination, signed amount, due date
and short offence under body 47. The common mission target remains the destination
host; the payer is an independent captured name. Pure storage and inspection do
not resolve accounts or seed a daily phase. Selected missions.fine now creates a
private typed mission/RNG result for a parent to assign atomically. Lua owns bank/account selection and generation
values; C++ validates captured observations, formats text and returns the value.
Opening preserves assigned Player fines. Saved type-6 attempts now publish
caught fine assignments and matching Player teardown. Active tracing now composes
the same selected caught phases. Fine offers and NPC fine execution remain gated.
[Storage contract](docs/content/sessions.md#saved-fine-objectives).
Selected missions.fine-payment now evaluates original receipts with deferred
Player/linked-owner fallback. Lua owns the predicate; C++ captures immutable
observations and validates source failures. This read-only query does not publish
confirmation mail or assignment removal by itself. world-mail-v10 now composes
the query with captured claim/body matching, fine replies and assignment removal
in the existing complete mail candidate. Current statement type-1 metadata is
observed without converting catalog text into receipts. world-mail-v11 adds
explicit fine abandonment through the selected unpaid-fine child. Lua owns
score/notices, legal-request decisions and the distinct failure reply; C++
scopes the captured amount and publishes queue/mail/removal together under the
existing complete-world guard. [Abandonment contract](docs/content/mission-contact.md#explicit-fine-abandonment).
Live fine admission remains unfinished. [Query contract](docs/content/missions.md#selected-fine-payment-query),
[mail contract](docs/content/mail.md#fine-confirmation-mail).

[Contract](docs/content/npc.md#canonical-non-player-ratings).

Population and mailbox owners also retain optional incoming-message queues,
separate from the Player inbox and pending submissions. C++ owns ordered storage,
local IDs and complete-world validation. Older missing queues remain unknown.
New actors capture empty containers. Selected Lua prepares missing old queues
and decides notice-head retention; C++ stamps delivery and preserves combined
order with Player submissions through captured predecessor IDs. Incoming PLAYER
evaluation and unknown mixed history remain unavailable. [Contract](docs/content/npc.md#non-player-incoming-mail-storage).

Population and mailbox people also own optional connection history. C++ retains
the raw trace byte, signed cursor and ordered host route under the canonical
actor, independently of granted links and host metadata. Unknown differs from
known empty. The codec and normal opening never normalize these observations.
Native NPC updates process mail; Player owns automatic trace advancement.
Selected world.actor-connections now captures distinct Person/Agent/mailbox
births and prepares only missing history. C++ queries final actor kinds once,
validates scoped results and retains them in the parent candidate. The default
leaves old unknown history untouched. Caught disconnect/reset execution remains
unfinished.
[Contract](docs/content/npc.md#non-player-connection-storage).

SessionState separately owns optional person naming pools. Storage preserves
their consumed order and exhausted state without resource access or Lua. Saving
these native global lists is an explicit adaptation for deterministic standalone
continuation. Selected initial population reads captured pools or chosen resources
and publishes consumed pools with the same candidate and RNG.
[Contract](docs/content/records.md#person-naming-pool-storage).
The separate [person factory](docs/content/records.md#selected-person-and-agent-creation)
returns one stable person ID and a complete owned candidate. Lua owns naming,
attributes, status and record order; C++ restricts writes to the new identity and
scoped records, captures empty grants/queues and appends its canonical actor.
Existing status, player facts and actor order remain intact. The caller still
owns live eligibility, assignment and atomic publication.

### Storage, quicksaves and terminal reports

Profiles and session records use bounded formats, checksums, identity/reference
validation and generation-checked storage. Pure decode performs no Lua calls,
RNG draws or writes. Selected opening preparation fills only missing facts;
known saved facts are preserved. Gameplay fingerprints are diagnostic: current
pack selection owns live rules. Native retail save import and arbitrary
serialized provider state remain unsupported. Exact versions and conversion
rules live in [Saves and compatibility](docs/content/sessions.md#saves-and-compatibility).

Frontend captures the Desktop draft and an owned session snapshot on the main
thread. One background autosave job runs checked storage on that snapshot using
the immutable content selection. The main thread collects the result and updates
only the save generation, scheduler and notices. Explicit saves and session
replacement collect any pending job first. See the
[autosave contract](docs/content/sessions.md#background-autosave).

Frontend also owns the explicit quicksave actions. SessionStorage publishes
each quicksave separately from the primary slots, and GameSession reuses
checked restore while keeping the live primary generation.
Terminal recovery verifies the quicksave and the selected terminal record
before restoring gameplay with that record's generation.
[Quicksave contract](docs/content/sessions.md#quicksaves)

SessionGateway also owns an optional raw instance counter, independently of its
definition and hardware. Unknown identity remains unknown during decoding;
complete-world guards and slot publication preserve known IDs. Selected player-runtime
preparation now supplies missing new-session facts. Identity advances and delayed
caught-event admission remain separate.
[Contract](docs/content/sessions.md#gateway-instance-identity).
GatewaySeizureRule prepares selected deadline, warning-increment and terminal
outcome candidates over captured identity facts. Lua owns delays, ID comparison
and semantic score/outcome choices; C++ validates typed results and supported
operations. Queries publish no event or world/UI state. The
[policy contract](docs/content/security.md#gateway-seizure-candidates) remains
separate from the [checked pending-event executor](docs/content/security.md#pending-seizure-execution-and-ordinary-endings).
Pending seizures and warnings now own captured payload values in the world queue,
including the warning's separate wrapped-event date. SessionGateway keeps optional
raw proximity. SessionObituary owns the point-in-time terminal result, independently
of later world statistics. Shared SessionText moved into a value header for queue
and session use; catalog validation/rendering remain with the session/content owner.
Pure decoding initializes nothing. Gameplay opening rejects known terminal state;
Frontend separately prepares a frozen report without a live GameSession. It checks
original saved bytes after preparing the report and before replacing Login.
Pending changed-ID escapes stage selected world.mail rating/message effects with
their event removal in the same private update. Shared Lua helpers own the rating
thresholds and notices; C++ permits only those bounded effects. Later same-pass
work preserves a frozen terminal result until another explicit fatal call.
Supported pending fatal seizures now save the complete candidate before Desktop
retirement and the timed Disavowed screen. The source model stays alive through
view teardown. Admission of caught events remains unfinished.
[Report presentation](docs/evidence/obituary-ui.md).
[Storage contract](docs/content/sessions.md#saved-seizures-and-terminal-results).
Selected prepareObituary calculates a private terminal result from explicit captured
facts. Lua owns the money cap, raw-mask interpretation and wrapping score formula;
C++ preserves handle/date/reason/flags and validates typed results. It does not
collect unknown live statistics or publish game-over state.
[captureObituary](src/game/obituary.h) now assembles known canonical session facts
through the selected balance and obituary rules. It preserves existing terminal
flags for repeated explicit requests and rejects missing history. It returns a
private result without altering Person status, queues, money or live game state.
[Capture contract](docs/content/security.md#canonical-obituary-capture).
[Calculation contract](docs/content/security.md#obituary-calculation-candidates).
SessionProgress separately owns optional current counts of lives ruined and systems
destroyed and the raw special-mission mask. Body 37 preserves these values and
complete-world guards without initializing history or copying terminal results.
[Progress storage](docs/content/sessions.md#current-progress-storage).
PlayerRuntime preparation now owns selected construction/restore decisions over
these facts. SessionGateway also captures optional definition value in body 38.
Lua chooses defaults and native negative-cost restore normalization; C++ provides
cached exact-key resource observations, typed candidate writes and checked opening.
Normal opening uses the mounted runtime reader independently of company generation;
Reader::mounted distinguishes an absent snapshot from a failed resource read.
Missing historical facts remain unknown by default. The original C++ creation-time
high-security-count zero remains separate extraction work.
[Preparation contract](docs/content/sessions.md#player-runtime-preparation-and-gateway-value).

### Access logs and bank transfers

[AccessLogBank](src/game/access_log.h) owns sparse visible/original evidence for
canonical computers and financial accounts. SessionComputer's optional bank
keeps unknown distinct from captured empty state. The codec preserves both owners
without generating logs; computer evidence participates in complete-world guards.
[The storage contract](docs/content/logs.md#computer-access-log-storage) defines
bounds and compatibility. Selected AccessLogRule owns missing-bank capture and
connection/login/disconnect decisions. SessionSecurity stages its edits with
connection/authentication/teardown and publishes only bank values after a complete
world check. Non-Player disconnect evidence uses the same selected rule with
canonical saved Connection history and its raw owner. The separate selected
caught-response disconnect invocation composes this evidence with remote-host
change and reset for non-Players. Body 54 retains optional mailbox remote-host
observations; old history remains unknown. The complete parent still owns
prefix/response/legal order and live publication. C++ formats login metadata
through catalogs.
LogScreenPage owns the shared computer/statement view and captured read scope. Current-account
rows format the existing immutable catalog recipes without another raw log bank;
rows never become a second evidence owner. RemoteComputerPage owns the company
administration submenu under existing selected permissions, with a captured grant
epoch. Logs returns to that submenu; failed preflight retains the preceding page.
Uplink administration uses a standalone cypher proof under the existing host.admin
permission. Its full grant is bound to the live grid and access epoch; Proceed
preflights the submenu before publication and adds no Login effects or score.
Missing canonical Uplink cypher difficulty is prepared by the selected initializer,
independently of known initialized-world facts. InterNIC/bank administration and
investigations remain separate work. [The view contract](docs/content/logs.md#remote-computer-logs)
defines presentation and physical-slot targeting.

Selected bank.transfer policy owns amount/funds/refusal decisions.
[The candidate mechanism](docs/content/financial-world.md#npc-bank-transfer-candidates)
resolves canonical NPC or captured Player actors and account references, wraps balances and
prepares paired raw logs in one owned world candidate. Its caller supplies the
publication guard. Player attempts preserve raw submission keys and compose
selected robbery admission before selected settlement, including refused attempts.
All canonical owner representations support paired writes; candidates grant no
live access authority. SessionBankTransfer separately binds customer
and management grants, the connected source bank and selected transfer-access
policy. It checks the full world, session/access/security epochs, registry and
cancellation before swapping the current account, financial domain and queue. Lua owns Proxy/access and
funds decisions; C++ keeps publication and actor identity consistent. Current-account
catalog recipes and raw evidence now share one paired SessionAccountLogBank
under body 50. Statements format visible recipes/raw rows; fine payment reads
owned originals without converting catalog text to receipts. Old flat catalog
entries gain identical copies through structural decoding, with no Lua or new
script interface. [Storage](docs/content/financial-world.md#current-account-log-storage).
[Player balance-change candidates](docs/content/financial-world.md#selected-player-balance-changes)
apply a requested current-account change with wrapped arithmetic and one paired
catalog log. Selected Lua owns overdraft eligibility, fine terms and the offence;
C++ composes the selected fine factory/assignment, mission ID and RNG in the same
private world. This supplies no live purchase, daily phase or account selection.
Live primary-account transfers now preserve their admitted robbery events with
money/evidence. Current-account editing uses the shared Log Deleter below;
additional-account opening remains separate. BankTransferPage owns customer form/result flow and
catalogs. It parses exact protocol prefixes, presents selected decisions and
preflights result controls before session publication. Missing exact account keys
reach the same selected funds rule as missing canonical accounts, without a
sentinel identity. The shared input owner has an explicit newline Return policy;
existing submit flows retain their default. Unfinished forms and commands are
transient; accepted money and evidence persist.

SessionMission owns typed account-change references and captured signed values.
The [save contract](docs/content/record-missions.md#account-change-objective-storage) checks
source/target identity and canonical hosts without replacing missing historical
accounts. Decoding runs no rule. Typed offers now use the shared automatic/Contact
assignment publisher, preserving captured references/balances, selected advances
and grants. Deferred completion composes remaining payment and the required
bank investigation atomically. Default mission generation now chooses the bank
accounts and terms in Lua; its narrow host captures canonical references and both
balances into that same objective without transferring money.
[Generation contract](docs/content/missions.md#account-change-generation).

### Log tools and investigations

LogDeleterRule evaluates selected admission, work and evidence changes in Lua.
C++ validates one copied log bank, work values and session RNG candidate; ordered
edit descriptors carry physical indices without raw evidence. Preparing this
candidate grants no live authority. SessionLogTarget binds the exact computer or
financial account under its current read grant, asks selected security for Proxy
permission and prepares the Monitor event only after selected tool admission.
The deletion LogToolTask checks the complete world and task/view scope before swapping the
captured bank and RNG. FileToolWindow owns movement, controls and captions;
ordered semantic work samples preserve presentation across a batched CPU tick.
The [rule and task contract](docs/content/logs.md#log-deleter-rule) defines
failure and hidden-view behavior. Current-account catalog/raw pairs use the
same rule input and ordered edits. The C++ adapter retains untouched recipes,
materializes copied visible descriptions and moves originals with their pairs.
Formatting and validation complete before bank/RNG publication.

IpLookupTask/IpLookupWindow own canonical address lookup and its UI in C++.
Go queues or cancels work; a visible task tick resolves the current field and
prepares a producer-owned name plus checked saved-link/visibility changes.
Desktop preflights new gateway Links before publication. Existing link order,
colour, unrelated world values and RNG remain intact; transient text and timers
are not saved. This mechanism adds no UI Lua or execution-contract change.
[Lookup contract](docs/content/tutorial.md#ip-lookup-and-discovered-links).

LogUndeleterRule prepares selected recovery work over one copied paired log bank.
Lua decides eligibility, work and whether to request restoration; C++ copies the
captured original into its existing visible slot without exposing original text
to the provider. The result carries a restored-slot descriptor and semantic
samples, preserving a completed copy across a batched reset. This boundary has
no RNG or saved task state. The recovery LogToolTask shares deletion's guarded
lifecycle and uses SessionLogTarget for selected Proxy permission and the accepted
Monitor event. Its adapter restores the original typed Player-account value,
preserving catalog recipes, while raw banks retain every original field.
FileToolWindow owns the recovery profile, controls and captions. The
[recovery contract](docs/content/logs.md#selected-log-undeleter) owns the host API;
the [live contract](docs/content/logs.md#live-log-tools) defines publication.

LogModifierRule asks selected Lua for commit work and the decision on each CPU
allocation. FileToolWindow owns the editor and submits a draft to
LogModifierTask. The task binds the draft to the selected access epoch and
physical row, checks the captured pair and preflights the bank's display before
publishing both copies. SessionLogTarget checks Proxy and dispatches the modifier
without a Monitor event. The selected rule receives no log text and introduces
no save state. [Modification contract](docs/content/logs.md#selected-log-modifier).

Saved NPC type-6 events now resolve the current population queue head and feed
LogTraceRule's canonical actor capture. The owned attempt composes selected
status admission, caught prefix, connection, response and legal requests before
removing the head. The dispatcher retains its detached due batch and passes the
remaining schedule separately through legal preparation. SessionSecurity
publishes its complete candidate and tracing observations only after the guard
passes, preserving canonical object addresses.
Matching Player teardown is a synchronous operation supplied by GameSession.
It prepares log evidence, monitor retirement, exposed-route codes and route reset
on the private world before later caught phases. The same mechanism serves the
active caught caller, which composes the shared prefix, connection, response and
legal phases without passive status admission. world-security-v10 removes the
duplicate caught export; canonical computer action owns consequences independently
of the selected trace description. Desktop preflights the disconnected view before
world publication, including a matching draft route. Manual and caught
disconnects carry owned lost-login addresses into C++ presentation preflight.
Desktop formats names from the captured world and owns the independent list
reveal and one-use view lifetime; no UI queue enters saved state or Lua.
[Native list contract](docs/evidence/connection-tracing.md#disconnected-lost-login-list).
Checked NPC uptake now
publishes selected investigator creation, assignment, advances, grants and timing.
Selected NPC ALL-file attempts now compose bounce/log cleanup, formatting and
file consequences. NPC bank-transfer attempts compose the same bounce mechanism,
selected bank.transfer settlement and money-transfer consequences. Shutdown
attempts publish the target running flag through the same guard.
[Execution contract](docs/content/npc.md#saved-trace-attempt-execution).

LogTraceRule prepares passive log-chain and target-attempt candidates. Selected
Lua steps own matching, skill gates and original recovery on one copied computer
bank. Selected attempts clear paired suspicion and request chain lookup; a fresh
selected attribution query matches endpoints against captured local hosts in native
person-tree order. The SessionState adapter captures the entire canonical saved
cohort, including untargetable mailboxes, and rejects unknown local hosts. Selected
Lua reconstructs the same tree within its existing VM budgets at the 513-actor
bound. C++ follows explicit continuations, carries nested changes back
into the outer scan, preserves changed banks and ordered observations, and bounds
repeated/deep traversal. Preparing this value grants no live authority
and emits no success diagnostic. Scheduled attempts and terminal consequences
remain separate. The
[lookup contract](docs/content/logs.md#passive-log-lookup) defines that boundary.

The existing security-reset event also scans captured computer logs for breaches.
Selected Lua advances suspicion and requests investigation admission through the
selected mission generator. C++ composes password/system prefixes, temporary
accounts, offers, recent-hack counters, selected hacked-computer news, paired banks
and RNG in one private world. The breach callback carries the visible incident's
date independently of the sweep/publication date. Lua selects variants and draw
order; C++ validates bounded news storage and catalog recipes before publication.
Each computer check uses a fresh selected reset VM; generation has a separate
fresh VM and shares only the candidate and session RNG. The world publisher
rechecks the full captured state before adopting all effects and emitting ordered
diagnostics. Appending a temporary account preserves an unchanged connected
principal; changing or removing existing credentials still revokes it. Pending
type-6 missions use the ordinary board and save owner. Checked NPC uptake and
saved type-6 attempts now publish through the same world owner, including caught
legal requests. ALL-file attempts now use selected NPC connection/evidence
processing and the existing file-consequence provider. NPC bank transfers now
compose the selected settlement and investigation factory under the same guard.
NPC shutdown now publishes running state and updates captured authentication;
news UI remains unfinished.
ALL deletion claims now use selected news predicates and a separate selected
completion factory. C++ captures their mission and publishes rewards, removal,
temporary records, trace offers and RNG through the same checked world boundary;
[the contract](docs/content/missions.md#all-deletion-investigation-admission) keeps
this path separate from breach admission.

### Mission claims and generation

ALL theft has a separate selected read-only delivery query. Lua owns byte-prefix
matching, physical duplicate selection, acceptance and partial-payment arithmetic;
C++ supplies immutable source-company/delivery-bank captures and validates the
result. Fresh queries have no session, mail, RNG or publication authority. Body 49
retains optional typed delivery/count/total/category facts in assignments, offers
and NPC queues; older history remains unknown. Pure inspection/resaving do not
run the query. The selected completion factory now prepares theft news before
its investigation chance, preserving distinct source/first-link identities and
returning news, temporary accounts, offers and RNG as one private candidate.
world-mail-v12 now composes deferred claims, partial notices and common rewards
with this consequence through the existing checked world publisher. Its lazy
source captures delivery-time facts; per-invocation identity caching avoids
repeating a selected query. Automatic and Contact admission now pass known typed
ALL theft offers through their existing selected rules and shared assignment
helper. Older unknown objectives stay unsupported. Default ALL theft generation
now composes its selected child through the existing checked world publisher.
[Paid Desktop acceptance](docs/evidence/all-file-theft.md#paid-desktop-continuation)
covers default/custom low-security targets, transfers, rewards and saved recurring
boundaries through the existing controllers. [Contract](docs/content/mail.md#all-theft-completion-mail).

Canonical computers retain optional Revelation-version observations in the save
owner. Exact binary32 zero is distinct from uncaptured history; decoding/resaving
never supplies a clean default or invokes plot/recovery behavior. Native
constructor zero is captured explicitly by selected Lua birth rules through a
host restricted to the current birth candidate. Replacements may capture another
valid value or omit it. The atomic reset publisher stages the selected recovery
effects with running state and deletion-flag consumption. Faith and offline
recovery clear the active version while preserving a known infection date.
Body 130 preserves that date on a clean computer. Activity rules use the date
only while the computer's infection version is positive.
[Save contract](docs/content/sessions.md#saved-revelation-observations).

world-mail-v15 composes the selected remove-computer news predicate and full-only
Player destruction tracking with deferred rewards. The query consumes ordered
news metadata and the captured completion address in a fresh VM. Lua owns
full/partial/retry outcomes, signed partial settlement and native rating policy;
C++ validates canonical identity and publishes counters, money/logs, replies,
visibility and removal together. The existing news/progress/save owners remain
canonical. [Contract](docs/content/mail.md#remove-computer-completion-mail).

world-mail-v13 adds typed account-change queries and an explicit transfer
consequence operation. The default composes payment and ratings before the
selected bank investigation, then hides links and removes the assignment.
C++ supplies current canonical account facts and publishes the complete private
world through SessionSecurity; Lua owns the completion decision, rewards and
investigation request. No transfer is performed by a claim. Legacy mail host
sets remain unchanged. [Contract](docs/content/mail.md#account-change-completion-mail).

Trace-user claims use the same deferred publisher. Lua selects the captured-name
predicate, replies, rewards and caught request. C++ enforces once-only
identification, updates known lives-ruined progress before rewards and composes
selected caught stages after ratings. This preserves one counter and one checked
world result. [Contract](docs/content/mail.md#trace-user-completion-mail).

A separate selected world.file-server factory now prepares the delivery-host
prerequisite. It shares the Lua company location policy and the C++ world-birth
mechanism. C++ permits immutable captured-name lookup and one new computer/bank;
Lua owns reuse, placement, fields and RNG. The result owns its whole world and
address, with known empty logs and no temporary account or committed authority.
C++ captures its dedicated file-server layout at birth; body 52 retains that fact
without inferring layouts for older computers. [Contract](docs/content/world.md#selected-empty-file-servers).
A separate selected world.internal-services factory creates a fresh ordinary
type-2 computer with its background files, paired logs and admin account. It
shares Lua location/numeric helpers and the scoped C++ creation mechanisms.
Rules own every draw and generated value; C++ limits writes to that one new
computer and returns its world/RNG together. The ALL-theft empty-pool caller
now composes it before checking employer ownership. A same-employer result keeps
the new computer and RNG without an offer; later attempts observe appended
computers through the same scoped getters and refreshed eligibility pools.
[Contract](docs/content/world.md#selected-internal-services-creation).
Selected missions.all-theft-generation now composes the delivery-server child at its native RNG
position with temporary accounts/codes, victim files, delivery growth and a typed
offer. Lua owns policy and text selection; C++ scopes source/delivery edits and
returns one validated world candidate. Selected child failures retain their typed
reason and discard the whole parent candidate.
C++ now routes captured dedicated layouts through UserID directly to the file page.
The selected authentication rule owns file-list permission for the captured role;
C++ preflights the pending page before publishing its grant and paired login/page
logs together. Dedicated Close/Escape preserves the native absent return page.
Unknown layouts retain existing adapters. [Interface contract](docs/content/authentication.md#dedicated-file-server-interface).
The default parent now selects the ALL family and broader captured target pool,
then imports the selected child at the shared RNG position. Opening and recurring
dispatch supply scoped resources; the existing checked world transaction publishes
files, appended delivery owners, accounts, offers and recurrence together. Saved
opening does not replay generation. Empty-pool computer fallback and complete paid
UI journeys remain open. [Contract](docs/content/missions.md#all-theft-generation-candidates).
Normal population plus delivery births exceeds the old 256-host limit. C++ now
uses one 512-host storage bound across birth, authentication, reset, lookup and
actor captures. Body 53 versions the larger arrays; older bodies retain their
original bounds. Generation stages new security descriptions and refreshed account
authority, then shares stable append publication with legal births. The legal-only
actor/status edits keep their separate owner. Both publication checks validate
reserved capacity. [Save contract](docs/content/sessions.md#saved-world-capacity).

The same selected generator has a distinct money-transfer investigation command.
Lua owns its admission, terms, priority and RNG order; C++ captures canonical
actors, receiver and existing numeric source-account credentials. Its private
candidate may add one offer and change RNG, with all other world facts retained.
It neither settles the transfer nor records a computer breach. Live completion
publication remains separate. [Contract](docs/content/missions.md#money-transfer-investigation-candidates).

### NPC dispatch and uptake

NpcMissionDispatchRule controls investigator and mission choices from the complete
Player/population/mailbox cohort and board facts. Lua owns tree-order eligibility,
priority, age/difficulty selection and game-time deadlines. C++ validates captured
indices and runs a synchronous private assignment at the selected boundary before
later attempt-delay draws. A -1 investigator choice composes the independently
selected Agent factory without rerunning eligibility. The owned uptake candidate
moves one offer to the queue tail, applies selected NPC advance/grant operations
and prepares the named attempt plus recurring deadline. The advance uses that
person's captured current account and shared paired-log/code storage mechanisms.
This adds no UI Lua or second actor/account owner. The independent optional
[NPC domain](docs/content/npc.md#npc-status-queues-and-attempt-storage) saves raw
player/person status, grants and ordered mission queues against canonical people.
Named attempt events share the ordered world queue and resolve its current head
at execution. Pure decoding leaves missing status unknown. When population is
known, opening asks selected NPC initialization for player/person status and
constructs empty grants/queues. The default's zero is explicit legacy policy;
known domains skip the provider. C++ validates all writes before checked opening
publication. The shared schedule seeds missing uptake through the selected
deadline rule, after the daily fine phase and before expiry. Known phases stay
unchanged; the default restored migration waits eight hours. Checked event
publication retains births, authority, grants, queues, accounts and RNG together
without moving borrowed person/computer/host owners. Selected attempt dispatch
now composes ALL-file connection/evidence, format and consequence operations;
native no-op kinds consume their heads without rank/evidence queries. NPC
connection setup composes the existing Internal Services factory for relay births
and reuses the shared connect/disconnect log writer. Visible cleanup leaves
original evidence intact. C++ publishes any new relay authority, files and nested
investigation credentials with the entire world. NPC type-7 dispatch now composes
selected settlement before money-transfer consequences, including default refusal.
Settlement outcomes, investigation outcomes and head consumption remain separate.
No source prefunding, Player claim reward or Player robbery admission is introduced.
NPC shutdown composes selected bounce setup and a scoped running-flag change.
Computer publication updates captured authentication even when only running changes,
without retiring the Player connection. Later selected connection admission sees
the new flag and the existing offline page presents its default outcome.
Selected [actor preparation](docs/content/npc.md#selected-actor-preparation) follows
NPC status preparation. Lua chooses missing combined attribution order and mailbox
host/status facts. C++ exposes immutable canonical references, protects known facts
and validates complete coverage before opening publication. Unknown owner domains
remain unknown; pure decoding activates no rules.
The [dispatch contract](docs/content/npc.md#checked-npc-uptake) defines checked
uptake, native operation order and the remaining actor/attempt limits.

### Financial accounts and robbery events

Financial banks bind canonical computer credentials to person-owned accounts,
ordered account references and raw paired logs. The player's current-account
entry references the existing money/log owner. The independent financial domain
retains unknown versus prepared-empty state; decoding never generates accounts.
Body 39 separately preserves optional ordered Player account references and raw
additional Player-owned values. The current account remains a value-free alias,
and old records do not gain inferred links. Body 57 gives all Player histories
the same owned catalog/raw log bank and 4,096-slot bound, preserving valid older
raw histories without formatting descriptions into evidence. Receipt projections,
statement reads and log edits resolve the actual history owner. Current-account
selection now has a private C++ ownership candidate, with body-58 signed
current values and a separate starting-bank role. Finance publishes selection
and accepts saved additional accounts through the checked session mechanism.
Selection preserves connection, trace and customer authority; it changes account ownership and the security bank binding together.
Existing world guards cover all values.
[Player storage](docs/content/financial-world.md#player-account-storage).
[preparePlayerFinancial](src/game/player_financial.h) activates selected link
preparation after financial-world preparation. Lua owns missing-link policy and
the ordered signed-int32 total; C++ supplies immutable account observations and
validates complete ownership/coverage before returning a private candidate.
Unknown balance history rejects without a primary-account fallback. Finance reads
each saved Player reference and the selected total. Account creation,
borrowing and withdrawal remain unavailable.
[Policy contract](docs/content/financial-world.md#selected-player-links-and-balance).
[The storage contract](docs/content/financial-world.md#financial-world-storage) defines its
references and bounds. [Selected preparation](docs/content/financial-world.md#selected-financial-world-preparation)
lets Lua choose banks, account terms and history in one checked candidate. The
[default opening](docs/content/financial-world.md#financial-session-opening)
composes bank creation before people and uses the selected per-person financial
rule during population. C++ validates the candidate and its record ownership
before publication. Missing restored financial facts use the saved date and
known financial worlds retain their records.
The same [per-person entry](docs/content/financial-world.md#selected-per-person-financial-records)
can populate one uncaptured person's financial facts against existing banks without
creating another world. Its scoped hosts preserve the player's current account.
Remote customer reads
bind the selected permission and live principal to the login record's exact bank/
account reference, independently of Finance's current-account owner. Desktop owns
the public/UserID/management/account page flow and prepares views before publishing
login authority. Pages retain the connection/principal scope; same-bank navigation
preserves authentication and disconnect retires it. Finance dial completion reads
Name/Security from the retained account key and prepares the same customer scope
with selected permissions, without a password query or Login event. Customer reads
then resolve the first matching Name. Type-3 objectives retain a
bank/account/mode and, for TraceTransfer, a bounded captured receiver name.
Numeric modes observe current account values at delivery; trace matching uses the
saved name with ASCII-only case folding. SessionMail supplies source-account facts
for the selected read-only financial predicate, then stages
the common reward/reply/removal candidate. Selected mission generation reads the
same canonical account preorder/owners. Numeric offers leave money/logs alone;
trace offers compose Lua-requested silent credit and selected NPC settlement with
the captured receiver, offer and RNG in one checked candidate. Live world
publication swaps the prepared financial domain with the board and schedule under
the same stale-state guard; readers retain account references or owned snapshots.
Default/custom paid, recurring and changed-rule saved Balance/Loan journeys use these same mechanisms,
including local retail-asset views without implicit profile writes. Paid generated
transfer-tracing gameplay acceptance follows separately.

The selected bank.robbery query now inspects deferred original evidence for a
captured transfer attempt. Lua owns source-first type-6/type-7 substring/amount
matching; C++ retains the exact submitted bank/account strings, scopes and owns
immutable account captures, preserves missing versus unavailable history and
propagates failures. Only byte-identical keys share one capture. It does not publish ratings, money,
events or endings. WorldSchedule now retains captured BankRobberyEventData under
body 51, sharing raw request validation with the query. Decoding and resaving do
not activate rules. Playable opening retains pending robberies, and the shared
mail-first scheduler now composes selected outcomes through checked publication.
Live primary-account transfers now compose raw-key robbery admission before
settlement, with refused attempts retaining their event. Publication swaps the
current account, financial domain and queue under one authority/world guard.
Current-account log editing uses the shared selected tool; additional-account opening remains separate work. [Storage](docs/content/financial-world.md#saved-bank-robbery-events).
Selected bank.robbery-admission now owns eligibility and delay before settlement.
C++ binds canonical actor identity, exact Player links and raw submission text,
then prepares one owned queue candidate without financial effects. The Player
transfer parent composes it before selected settlement, preserving native refusal
order.
[Admission](docs/content/financial-world.md#selected-bank-robbery-admission).
Selected bank.robbery-outcome now chooses a private clear/caught/unsupported
result. C++ captures exact canonical originals, composes selected Player ratings
in native order or current obituary facts, and preserves all input on failure.
SessionSecurity consumes successful due events with their complete world effects;
unsupported or failed outcomes reject the whole pass. Fatal candidates use the
existing save-before-publication terminal handoff and Disavowed/report UI.
[Dispatch](docs/content/financial-world.md#live-bank-robbery-dispatch).
[Outcomes](docs/content/financial-world.md#selected-bank-robbery-outcomes).
[Contract](docs/content/financial-world.md#selected-bank-robbery-evidence).

## Scripts and content

The base pack is `org.hackerelite.base`. Default and custom rules use
`ContentSet::activate`, explicit replacements, typed exports and the same host
validation. Provider errors never fall back silently to a default rule.
The selection lazily compiles provider source in memory and reuses immutable
chunks across fresh execution VMs. The
[activation contract](docs/content/runtime.md#implemented-m5b2-selection-and-activation)
defines cache ownership and heap limits.
Host operations expose semantic inputs and candidate outputs, not writable
world pointers or UI controls. The [pack guide](docs/CONTENT_PACKS.md) owns
manifest structure, authoring APIs, schemas and compatibility.

The [software market](docs/content/software.md#software-market-contract) uses the
same selected Lua quote for the displayed price and purchase debit. C++ composes
the selected Player balance change after delivery preparation and checks the
complete captured world. Delivery, money, paired log, overdraft fine, assignment
ID and RNG publish together after Desktop preflights affected presentation.
Automatic Accept and Contact agreement share the same selected balance operation
between assignment and link/code grants. Their checked publication includes any
fine, mission ID and RNG without replacing borrowed world/file-bank owners.
Deferred mail rewards compose it at each pay host call. Completion applies
private removals and ALL-file consequences before later payments; reply recipes
remain editable until the parent returns. One publication includes the resulting
money, fine/mission IDs, replies, queue consumption and RNG. Desktop compares
notification identities before preflight, including replacements with unchanged
list counts.
Fine-assignment advances also use the selected operation after appending their
assignment. Nested fines retain the same private world and current-account
authority; list/log/ID capacities bound custom chains. Child failures discard
the whole candidate with their typed reason.

The restricted Lua VM has bounded memory/instructions/host calls and no general
filesystem, networking, process or wall-clock access. Session RNG and recovered
numeric conversions are explicit mechanisms. Update `scriptRuntimeContract`
when VM/binding/numeric semantics change. [Task arithmetic](docs/evidence/task-arithmetic.md)
records binary80/binary32 requirements; do not substitute host floating-point
expressions where their stores or rounding differ.

C++ presentation randomness uses a UI-owned generator, separate from saved
gameplay RNG. World-map motion and the transient CypherGrid digit/lock mechanism
follow this ownership; Lua work and variance use the session RNG. This differs
from native Uplink's shared random stream so redraw and reveal history cannot
change later gameplay draws. The purchased Decypher uses weak current-page
resolution and staged cell/window publication. Its native one-second movement
does not suspend admitted work.

Only the English catalog ships. Stable semantic IDs and named arguments separate
display text from resource paths, save keys, button IDs and raw protocol values.
Persisted narrative references retain producer authority; catalog-only changes
do not redefine gameplay identity. Custom-provider fixtures live in tests and
are not installed as samples.

## Resources, text and audio

World, record and access-log validation share a strict UTF-8 scan in i18n, retaining
their own field-size and NUL constraints without allocating serialized text.

Retail resource precedence is independent of pack selection and host OS.
Windows/Linux and macOS datasets have separate identities; equal member names
do not imply equal bytes. Assets stay outside tracked files.
Mounted directory discovery retains archive traversal order and loose overrides
through the same reader. [Resource mounts](docs/evidence/resource-mounts.md#directory-discovery)
The C++ LAN decoder retains the geometry and legacy bytes declared by those
files for import into the world. [Mounted LAN definitions](docs/content/world.md#mounted-lan-definitions)

Legacy external formats retain their bytes. New text uses UTF-8, ICU boundaries
and formatting, and HarfBuzz/FreeType shaping and fallback. Reveal never exposes
partial UTF-8. Preparation validates glyphs and layout before replacing a view.
Native geometry and measured Unicode layout are separate presentation paths.

SDL owns device/window/event lifetime. MikMod decodes tracker music; the audio
owner mixes decoded data and applies preferences. Playback and cues remain C++
presentation mechanisms. Decoder tests do not establish audible quality.

Normal startup uses the saved first-time preference and agent roster. Tutorial
launches belong to the in-game Gateway Setup and Software controls.
The [Login Options screen](docs/evidence/audio-settings.md#options-screen)
stages window, font, button motion and audio choices in application preferences.
Frontend prepares a replacement Login with an immutable font set before saving
a font change. It releases the old screens before replacing their borrowed assets.

The application opens the real Frontend or an asset-free smoke window. Asset,
legacy-text, Unicode and static-login command-line previews are retired.
Developer probes own resource/text inspection; renderer contracts retain their
independent pixel checks. Explicit `--login` locations and bounded smoke runs
remain available for acceptance fixtures alongside normal data discovery.

## Build and dependencies

Ninja/Makefile builds optionally select ccache through CMake's C/C++ compiler
launchers before dependency targets are created. For GCC and Clang builds under
the checkout, the launcher sets `CCACHE_BASEDIR` to that checkout and the compiler
maps its debug directory to `.`. Matching worktree layouts can share cached
objects and depend on their own source and header files. Explicit launchers take
precedence, and `HACKER_ELITE_COMPILER_CACHE=OFF` disables automatic selection.
The configuration applies to the build without editing the user's ccache settings.

[CMake](CMakeLists.txt) defines targets around resource, UI, content, script,
profile, session, audio and frontend dependencies. Private headers stay private
unless another target consumes them. Third-party source archives and hashes
are pinned in [cmake](cmake/); their adapters and patches remain project-owned.
Builds require neither an external engine checkout nor Ghidra.

The focused check helper derives test commands from generated CTest files and
executable artifacts from CMake's File API. CTest remains the execution owner;
the helper adds target selection and rejects builds from another checkout.

The main executable is standalone on Linux, Windows and macOS. Dependency and
minimum toolchain versions belong in [README](README.md) and CMake. Installed
packs contain manifests, scripts, catalogs and licenses. Evidence, test fixtures
and development tracking are repository-only. [NOTICE](NOTICE) and [LICENSES](LICENSES/)
retain attribution; preserve original notices in adapted code.

## Development verification

During development, test only on the local macOS host. Build/install and focused
checks suffice for a slice. Windows/Linux execution, other architectures,
containers/VMs, remote hosts and hosted CI need a new explicit user request.
Portable source and existing cross-platform build/CI configuration remain.
Deferred platform results do not block development.

Follow [test selection](docs/TESTING.md): identify the changed contract and owner,
build only required targets, run the smallest relevant checks, and stop once
they pass. Broaden only for changed shared contracts, failures or an explicit
acceptance checkpoint. Documentation changes need link/diff checks, not gameplay
suites. Report checks and limits; synthetic tests and builds do not prove native
visual, audible, physical-input or full gameplay parity.

## Diagnostics and evidence

`Debug::ErrorReport` carries safe failure causes and operation context across
task, thread and presentation boundaries. The module that detects the failure
supplies the cause. The recovery owner logs it once and gives the dialog the
same reference. The [logging contract](docs/DEBUG_LOGGING.md#error-references-and-operation-traces)
describes the first callers and the record format.

[Debug logging](docs/DEBUG_LOGGING.md) defines components and levels. Logging is
disabled by default. Log bounded transitions and failures, distinguish prepared
candidates from committed effects, and exclude secrets and entered text.
Dialogs emit their displayed title/body once on publication: normal messages at
v2 and explicit errors at v1. VM readiness is v3. Failed VM calls report safe
cause categories and source locations at v1; typed budget failures survive the
content/initialization boundary for actionable C++ startup feedback. Arbitrary
Lua error payloads stay private. Logging changes no VM bindings or saved schema.

[The native index](UPLINK-ARCHITECTURE.md) identifies the reference binary and
links recovered contracts under docs/evidence. Ghidra proves native behavior;
existing implementation and symbol names are leads. Keep observed facts,
deliberate adaptations and unresolved questions separate. Update current
contracts in place; Git retains retired APIs and per-slice history.
