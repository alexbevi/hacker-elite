# Domain check recipes

[Selection policy](../TESTING.md). Use the affected owner only.

## Add or remove coverage

### Tracing and log tools

Use the [tracing plan](../TRACING_PLAN.md#scope-and-owning-checks) to choose
the rule, task or UI check. For a trace that ends while its window is hidden
or closed, run the applicable Internal Services scenario:

```sh
python3 tests/internal_services.py --scenario NAME --trace-logging --test-machine
```

Use the CTest environment and working directory from the
[test selection guide](../TESTING.md). Choose `password-trace-view-failure`,
`tracker-caught-hidden`, `tracker-caught-closed` or `tracker-recreate`.

Pair storage changes with `session-record-contract` and
`session-storage-contract`. For access-log admission, use
`session-access-logs-contract`. Include `financial-world-contract` when changing
the shared log owner or codec and `security-reset-schedule-contract` for the
legacy unknown-bank reset path.

Use the Log Deleter or Undeleter rule check for arithmetic and cancellation,
the task check for publication and saved continuation, and the UI check for
window lifetime and captions. Run the other tool's checks when changing their
shared window or lifecycle. The UI scenarios use synthetic resources.

### Remote entry and other controllers

Run `python3 tools/check.py internal-services-contract --case admin-code`
for UserID action remapping, retired shortcuts and failed reload with filled
fields. Use `--case form-failure` on internal-services-contract to check
rollback to Links and on test-machine-contract to check retry from the welcome.
In synthetic Lua scenarios, `host.graphic("userid.tif", false)` hides the
fixture image. Restore it with `true` before retrying.

Use `python3 tools/check.py test-machine-contract --case welcome-reload`
for a replacement welcome, key mapping and rollback. Use `--case welcome-missing`
for a failed connection and `--case no-known-code` for early Return while paused.
Run `python3 tools/check.py criminal-entry-contract --case welcome` to verify
that the replacement still requires both challenges.

Run `python3 tools/check.py test-machine-contract --case menu-reload` to check
the [Test Machine shortcut](../../tests/lua/scenarios/test_machine.lua),
failed replacement and return from Files. Use `--case connection-direct` for a
pack-selected UserID start or `--case connection-cancel` for a retired dialler.
Run `python3 tools/check.py criminal-entry-contract --case blocked-landing`
to check that a direct UserID request cannot bypass the required challenges.
The full test-machine-contract includes private and offline sites, bounced
connections, failed preparations and the native log and tool cases.
Use remote-logs-contract and console-page-contract for their child return paths.

lan-menu-contract runs the [LAN main server journeys](../../tests/lua/scenarios/lan_menu.lua).
Use `python3 tools/check.py lan-menu-contract --case files` for a node change
during menu animation or `--case reload` for F5 before and after losing the grant.
Use lan-main-server-contract for password and voice challenges, tool targeting,
Console shutdown and restore.

mainframe-menu-contract checks [mainframe menus](../../tests/lua/scenarios/mainframe_menu.lua)
at security levels 1 through 4, including failed publication, stale input and
return from Files, Logs and Console. Use
`python3 tools/check.py mainframe-menu-contract --case reload` for F5 and
shortcut handling. Use mainframe-access-contract for private entry, passwords,
voice playback, credential reset and restore.

stock-market-menu-contract runs the [signed-in Stock Market journeys](../../tests/lua/scenarios/stock_market_menu.lua).
Use `python3 tools/check.py stock-market-menu-contract --case reload` for the
independent main and administrator menu selections. The full group covers
guest and operator permissions, stale controls, failed publication, the
market log bank and return from Quotes and Logs. Use stock-market-browsing-contract
for public entry, role recovery, quote pages, registration and trading.

database-menu-contract runs the [Academic and Social Security journeys](../../tests/lua/scenarios/database_menu.lua).
Use `python3 tools/check.py database-menu-contract --case academic-reload` or
`--case social-reload` to check replacement and return from Records or Logs.
The full group checks both sites with default and custom permissions, stale
grants and failed menu or search preparation. Use academic-page-contract and
social-security-page-contract for scans, edits and fresh-process restore.

company-menu-contract runs the [Lua company journeys](../../tests/lua/scenarios/company_menu.lua)
through desktop-scenario. Use `python3 tools/check.py company-menu-contract --case menu-reload`
for independent main and administrator menu reloads, including a replacement
that omits the active route. Use `--case userid-missing` to check an uncommitted
connection and `--case menu-missing` to check an uncommitted login. The group
also checks timing, titles, custom denial, failed publication, grant replacement
and return from Security and Logs. Pair ordinary-target-contract for Files,
Records, Links, live log deletion and device changes, and console-page-contract
for Console return. Both company fixtures use a synthetic wordlist and empty
population and financial inputs.
Shared navigation changes also select internal-services-contract,
remote-logs-contract and log-deleter-ui-contract. Text additions select
base-catalog-contract.

uplink-administration-contract reuses Internal Services for admin/member entry,
420-cell native gating, live installed Decypher, custom cypher authorization,
cypher/menu/Logs preflight failure, grant-epoch retirement and authenticated
Close/Escape/Main Menu returns without implicit saves. Build desktop-scenario
and run the named CTest. The [Lua cases](../../tests/lua/scenarios/administration.lua)
also exercise F5 and rollback on both the submenu and Security page.
Pair high-security-authority-contract for scoped full
versus child proofs, initialized-computers-contract/initialized-authority-contract
for missing-only metadata and opening, world-authentication-contract for thresholds,
and company-menu-contract for shared company submenu navigation. Pack/catalog
changes also select gameplay-pack-contract and base-catalog-contract. These are
synthetic macOS checks, not native execution or physical-input parity.

Password-only challenge storage selects session-record-contract and
session-storage-contract, plus the named independent record/storage CLI cases.
They cover unknown/empty/UTF-8 byte bounds, signed difficulty, strict fields,
body-29 conversion, complete-world comparison, failed publication and fresh-process
slot inspection/saves without secret output or implicit writes. These checks do
not initialize secrets, authenticate a password page or enable a tool/UI route.

log-trace-contract compares selected Lua lookup with an independent physical-slot
oracle across strict date boundaries, skill gates, marker/modified restoration,
ignored data-only changes, null data, holes and maximum banks. Chain checks cover
ordered continuation, failed-child return without parent backtracking, retained
recovery on missing results, unavailable metadata, legitimate revisits, cycles
and the 256-step boundary. Independent target-attempt vectors cover nonzero
suspicion/owner filtering, pre-filter recovery, paired clearing, expected/alternate
person attribution, tree preorder, unowned endpoints, continued target scanning,
child re-entry into later target slots and maximum banks/people. Custom providers
can replace matching and attribution separately through the same behavior's exports;
fresh VMs, invalid hosts/results, late failure, cancellation, logging equality and
candidate silence have focused checks. Build log-trace-contract and run its
same-named CTest. Feature/VM changes also select gameplay-pack-contract. These
checks do not admit, schedule, save or publish a live investigation.

trace-admission-contract compares selected ComputerHacked admission with independent
numeric/RNG/order, complete offer/text, credential and recent-counter expectations.
It distinguishes action/actor/chance/duplicate gates, pending versus held jobs,
temporary account effects, capacities and failed preparation. trace-breach-contract
uses session-security-reset-contract's executable for strict due boundaries,
two-sweep detection/admission, default/custom/declined policy, full prepared versus
committed records, unchanged reader authority, stale/late failures, logging equality
and fresh-process saved continuation without storage writes. Both require a known
empty receiver on newly generated computer/file investigations; old missing facts
stay unknown. These checks do not select an NPC or publish a lookup/terminal
outcome. Shared body-27 changes also
select session-record/session-storage and board/Contact code-grant checks; shared
generation changes select the financial and other affected generator contracts.

npc-mission-dispatch-contract compares selected private choices with independent
person-tree preorder, targetability/rating/status, priority/self-target/age gates,
stable difficulty order, normal-index truncation/clamping, draw order and prior-date
attempt deadlines. It includes maximum cohorts/offers, unknown status, empty/factory
requests, fresh VMs, custom decisions/cadence, invalid phases/results, budgets,
cancellation, logging equality and candidate silence. Build its target and run
the same-named CTest. Its new feature/runtime also selects gameplay-pack-contract
and base-catalog-contract. Initialization checks cover zero/one/maximum cohorts,
custom raw statuses, complete exactly-once writes, fresh VMs, missing/duplicate/
invalid writes, late errors, budgets and cancellation. Opening checks retain unknown
population, initialize only missing NPC facts, preserve known queues/grants/events
under a failed replacement, retry failed publication and inspect saved facts in a
fresh process without writes. Shared opening changes also select
session-opening-contract and financial-opening-contract. These checks do not run
an NPC attempt; live execution needs its later integration and journey checks.

npc-mission-uptake-contract checks default/custom assignment advances, grants,
births, rollback and three recurring boundaries with process restart and account
UI. Its native half-advance and custom-assignment cases start with actual generated
offers and retain their empty receiver through assignment, saved reopening and
changed-provider inspection. tracing-journey-contract composes actual bounces,
Log Deleter, admission,
uptake and scheduled investigation through Desktop. Its uptake-v1 scenario changes
missions.npc-dispatch to select the lower-ranked person, then checks different
recovery/attribution under the default log-trace rule. The post-assignment process
uses a failing dispatch producer while retaining the accepted queue and named
attempt. Select --scenario uptake-v1 for that complete logging/restart matrix.
The other four scenarios retain native/custom recovery and version-1/version-4
deletions. Use both checks for an NPC uptake acceptance checkpoint; the full
tracing driver compares complete worlds across two saved boundaries with logging
off/on. No native-execution or physical-input parity follows from these fixtures.

Body-28 NPC storage changes select session-record-contract, session-storage-contract,
session-record-probe, session-storage-probe, session-clock-contract and
session-security-contract. The codec checks unknown/empty/complete cohorts,
raw status bounds, grants, typed queue order/IDs/catalog authority, named events,
legacy rejection and malformed fields. Two-slot storage checks failed/stale saves,
retry and fresh-process read-only inspection. Clock checks preserve repeated
named attempts and fast-head ordering without consuming identities on invalid
insertion. Security checks keep world/queue/RNG/disk unchanged when an unsupported
NPC event becomes due. These checks do not implement or prove live NPC gameplay.

The session-interest driver accepts `--benchmark` for an opt-in comparison of
encoded/value guards, snapshot/scoped ordinary updates and dispatch using one
synthetic world.
It reports timings without pass/fail thresholds; fixture creation is excluded.
Use the same binary, flags and machine conditions when comparing slices.

Give each assertion an owner. Test parsing and state transitions at the owning
API, CLI parsing/output at the executable boundary, and cross-owner publication
or persistence in an integration scenario. Keep regressions, failure rollback,
callback lifetime and compatibility coverage where those contracts live.

Before adding a test, identify the failure it would catch and check whether an
existing scenario already catches it. Before removing one, identify the retained
owner of every meaningful assertion. Do not replace an independent expected
result with a value computed by the implementation under test. Test count and
elapsed time alone are not reasons to delete assertions.

## Session fixture lifetime

The Desktop tests share one executable. Select `desktop-contract` for
navigation, logoff, direct completion and Finance, `desktop-recovery-contract`
for tutorial launch, failed saves and draft capture, `desktop-gateway-contract`
for custom and broken gateway screens, and `desktop-clock-contract` for pause,
clock updates and failure feedback.

`session-autosave-contract` owns scheduler, worker and failure coverage. For
draft capture, build `desktop-contract` and pass `--autosave` to its Python
driver with the registered arguments and SDL environment. That scenario checks
the two persisted drafts without running the other Desktop journeys.

The record and creation CLI suites prepare their default mask/profile bytes once
per Python invocation. Record cases also reuse the initial world's JSON bytes.
Each case writes its own temporary files and decodes fresh objects. Keep custom
pack selection and authored script mutations outside this cache so their next
invocation observes the changed input. The cache does not survive the test
process.

The C++ record contract owns the numeric/reference and file-bank rejection
tables. It mutates framed JSON directly, preserving invalid wire types that a
validating encoder would refuse to produce. The CLI suite retains independent
wire construction, legacy conversions, catalog/provider changes, framing errors,
credential-mismatch reporting, secret exclusion and unchanged-file checks.

Population and social generation fixtures keep unrelated initialized, criminal
and financial phases known empty. Their sources cover only the domains under
test. Company opening assertions compare the generated world after selected
computer-log preparation, which runs before publication. Financial/initialized
opening integration has separate owners; adding a new preparation phase must not
make a focused fixture depend on that phase's resources by accident.

The shared Frontend fixture supplies synthetic company/person/alias/password
token resources and dense land masks. Native company generation draws grid points until they are
land; the four-point masks used by isolated creation vectors exhaust its host-call
budget. Keep those vector masks separate. Restore-only Frontend fixtures prepare
known company/population/social/initialized/offer/schedule facts before checking
that an absent mask is never read. Missing-fact migration has separate owner checks.

The Desktop driver accepts --frontend for navigation/InterNIC/logoff and --direct
for direct completion/filter/logoff ownership. Its default command retains the
complete matrix. The Python/CTest watchdogs allow 420/450 seconds for its repeated
complete-world openings. Connection-changing fixtures use prepareConnection and
commitConnection so security authority matches the route, including before logoff.

public-service-entry-contract owns public bank/InterNIC map/link entry, selected
names/text/admission, motion/hover pixels, scope retirement and preparation
rollback. It saves unknown and known-empty roles, then checks missing-state
preparation and unchanged storage in a fresh process.

remote-password-contract runs the [InterNIC journeys](../../tests/lua/scenarios/remote_password.lua).
Use `python3 tools/check.py remote-password-contract --case password-tool`
for action remapping, filled-field rollback and retirement of a pending target.
Use `--case password-default` for remembered codes, Return/Escape, Logs, exit
and fresh-process restore. The group also checks empty and custom login,
denied access, failed publication and a translated panel caption.

Both drivers accept `--capture DIR` and optional `--retail DIR`. The macOS
test binary reads retail assets from the windows-linux dataset layout.
This checks assets and the standalone renderer. It provides no evidence
about execution of the native Linux program.

bank-administration-contract owns the three-child parent and its separate host
Logs and View All Accounts paths. The record journey checks inherited ordinals,
owner projection, noneditable fields, Proxy denial/custom permission, atomic
Name/log/authentication publication, duplicate Names, repeated Commit evidence,
retired callbacks and late rendering/rule failure. Fresh processes open captured
accepted/custom-denied record worlds without rewriting their stored files.
Prepared candidates agree with tracing disabled/enabled. The driver accepts
--capture DIR using CTest's executable/data/base arguments. Pair with
session-access-logs-contract when changing the selected record events/hosts,
and money-transfer-investigation-contract for numeric grants after Name rewrites.

initialized-service-journey-contract uses mission_journey.py --initialized, with
--scenario initialized-default or initialized-custom for a named path. Its journey
and restart phases cover all supported initialized targets, actual bank/InterNIC
windows, exposed/unexposed disconnect and recurring saved effects. A further
reselected phase opens the same save with a bank-only two-hour reset provider.
Initial facts remain known under an erroring initializer, while the active rule
owns two further recurring UI continuations. Record hashes and storage snapshots
have separate assertions; correct pixels alone do not establish persistence.

financial-mission-journey-contract uses mission_journey.py --financial. It earns
rank 5 through paid file work before checking generated Balance/Loan jobs. Set
HE_MISSION_FIXTURE to a new directory to retain its actual earned checkpoint and
assets. If a later financial assertion fails, use that same directory with
--financial --resume-paid to rerun the financial and fresh-process phases without
repeating the unchanged paid prerequisites. The resumed path loads the saved world;
it does not author rank, funds, installed tools or missions. Default invocations
still run the complete journey.
The default and custom paths retain a further assignment, compare three complete
world/RNG projections and continue after catalog and gameplay-rule replacement in
separate processes. Reopening checks the UI readings against the account values
at the saved checkpoint. World activity can change those values after a claim.
--scenario selects one path. With the same retained fixture,
--financial --inspect-only repeats only restored and reselected UI continuation;
add --retail macos PATH for local retail-asset views. Each inspection checks
unchanged profile bytes and modification times, including after in-memory rewards
and further recurring assignments.

### Career progression

`skilled-career-journey-contract` runs `mission_journey.py --career`. It opens
a fresh synthetic world with the default pack, completes the test assignment
and earns Intermediate through paid file work. It then accepts live bank-balance
jobs, reads the account values through the Desktop and earns Skilled by
submitting the answers. The Status pane shows the earned rank, and the board
shows a newly generated remove-computer offer.

A fresh process checks the complete Skilled record and accepts a generated
shutdown job. It frees space with File Deleter, buys the required tools with
career earnings, and finds the generated administrator's phone through the
company page. The recorded voice, password and same-company route grant
Console access. After shutdown, the scheduler publishes the target's recovery
report. The reply settles the job with payment, rank credit and one destruction
count. A third process verifies the paid record and receipt and displays
another live shutdown offer. It earns Experienced by completing more
bank-balance jobs, then accepts a generated account-change assignment. The
bank UI transfers the objective amount and the check verifies both original
receipts, the employer payment, rank changes and the priority investigation.
A fourth process verifies the paid record and receipt, then advances the
live scheduler until an NPC takes that exact investigation from the board.
The attempt consumes the assignment, clears suspicion from the visible and
original bank connection log, and issues no warning, fine or legal event for
the Player. The career then displays another live account-change offer. The
same world assigns two NPC ALL jobs. The theft writes paired connection
evidence and preserves the source files. The deletion formats a populated
file bank. A later NPC job connects to its running target and takes it offline.
The scheduler eventually assigns a funded NPC bank transfer. It moves the job's
amount between its two accounts and writes paired receipts naming that NPC.
Further paid bank-balance claims bring the same career to Knowledgeable. The
Status pane shows the earned rank. A fresh process reopens the complete
Knowledgeable record and follows new account-change, shutdown and remove-user
offers while checking that ordinary offers stay within the native rank-8
mix. Internal Services displays the generated remove-user brief.
The same career completes funded account-change offers and checks the
employer pay and score for each. Status shows the earned Uber-Skilled rank.
The scheduler generates a framing offer visible at rank 9. The next process
verifies the complete saved record and opens the same framing brief.
Further funded transfers earn Professional. New ordinary jobs stay within
the native rank-10 mix, including framing, account-change and remove-user
offers. A fresh process checks the complete Professional record and Status.
That career continues through paid transfers to Elite. The recurring board
adds earlier-rank work and still generates framing, account-change, shutdown
and remove-user offers. The next process checks the complete Elite record
and Status, then earns Mage through further paid transfers. It uses the
world map's Save and Load controls to reuse the relay route and checks the
selected destination before connecting. A fresh process verifies the Mage
record and Status. The driver checks the bytes and modification times of all
input checkpoints.

Keep the synthetic career with `HE_MISSION_FIXTURE`. Use `--career
--resume-paid` with the same directory to start at the paid shutdown save.
Use `--career --resume-knowledgeable` to start at the earned Knowledgeable save.
Use `--career --resume-uberskilled` to start at the earned Uber-Skilled save.
Use `--career --resume-career professional` to start at the Professional save
or `--career --resume-career elite` to continue from Elite. Use
`--career --resume-career mage` to inspect the Mage checkpoint.

Add `--through-terminal` to continue through Expert, Veteren, Techno-mage
and TERMINAL. This opt-in run completes funded transfers and checks the
employer payment, score and Status at each promotion. It saves each rank
and reopens it in a fresh process before advancing. With a retained fixture,
`--career --through-terminal --resume-career mage` starts at Mage. Replace
`mage` with `expert`, `veteran`, `techno-mage` or `terminal` to resume
from the corresponding earned checkpoint.

The route fixture prepares a bounded set of discovered relays. The recurring
checks allow an unexpired job to leave the board when its ID appears in an NPC's
queue. Complete native startup parity remains open.

### Financial transfer tracing

financial-trace-mission-journey-contract selects --financial-trace on the same
driver. It earns the prerequisites afresh, accepts generated TraceTransfer work,
reads the source statement's bank/account, enters that receiver with Password
Breaker and replies with its displayed owner. Default/custom retry, full rewards,
a retained trace assignment, complete record/projection comparisons and original/
reselected rule/catalog continuation follow the same contracts. Its fixture,
--resume-paid, --inspect-only, --scenario and optional --retail flags work as
above. Retail inspection checks that the complete counterpart text fits the row;
financial-customer-contract separately catches accidental description wrapping
with pixels. These are standalone macOS checks, not native execution parity.

## Controller assertion ownership

Run a single subnet Probe case with
`python3 tools/check.py lan-subnet-contract --case lan-probe-redial-custom`.
For a Force redial, use
`python3 tools/check.py lan-force-contract --case lan-force-public-redial`.
The helper builds the registered target and runs its driver with the CTest
environment, working directory and timeout. Each subnet case can run alone.
Selecting `lan-force-restore` also runs `lan-force` to create the profile it
reopens. Omit `--case` to verify the full registered group through CTest
(eight subnet cases or six Force cases).

Application startup checks use the real Frontend or the asset-free smoke window.
`default-launch-contract` checks normal discovery, both retail resource layouts,
help without video, and rejection of retired preview/image flags. Catalog login
window checks run the live login path; `catalog-login-rendering`, `image-rendering`,
`text-rendering` and `unicode-rendering` retain independent pixel assertions.
Preview-only application checks are removed. Asset/font/shaping probes retain
their own inspection options and validation.

Login smoke fixtures prepare a saved returning-agent preference before launching
with an explicit settings directory. Startup routing checks retain empty/new-agent
cases separately. Tutorial controls are checked through the in-game launch paths.
The default-launch Python driver accepts `--cli-only` after its three executable/pack
arguments to check help and retired flags without repeating launch scenarios.

criminal-entry-contract runs the [Lua Criminal Database journeys](../../tests/lua/scenarios/criminal_entry.lua).
Use `python3 tools/check.py criminal-entry-contract --case default` for a
replacement list, remapped controls, failed reloads, task reveal, fresh grids
and disconnected restore. Use `--case retry` for a menu conflict followed by
one score increment, `--case adjust` for a denial that updates the levels and
`--case bad-adjust` for rollback. The group also checks an empty list, custom
permissions, retired controls and return from Records, Logs and Security.
The driver accepts `--capture DIR` and optional `--retail DIR` for the
windows-linux resource layout on macOS. Lua locks cells through the task
mechanism. The [renderer check](../../tests/decypher_task.cpp) covers clip
state, brightness, reload timing and retirement of the old grid proof.

decypher-task-contract owns the purchased task's selected-rule/RNG/trace/cell
transaction, current-page replacement, hidden work/retirement, ignored targets
and failure rollback. Its UI and separate-process phases exercise actual purchase,
launcher controls, target selection, the 999/1000 ms movement boundary, default/custom
work, full two-part entry and disconnected restore without storage writes.
Its acceptance phase buys through the actual market, recreates controls through
the CPU row and checks hidden/finished work, reconnect without reveal, navigation
reveal and fresh same-ID work. Hidden setup removes native registrations through
ButtonManager, rather than an added player control. Use --acceptance-only for
that phase. The driver accepts --capture DIR and optional --retail DIR for
Windows/Linux-layout assets on the macOS host. This is standalone execution,
not native retail parity.
ASan/UBSan checks of this target and criminal-entry-contract cover the borrowed
button-manager cleanup boundary as well as their ordinary scenarios.

Separate text selection from a controller's full workflow when reviewing repeated
scenarios. The current Finance/Hardware checks retain these owners:

| Contract | Retained check |
| --- | --- |
| Finance pause/poll, toolbar/map transitions, remote replacement and cues | One English controller workflow in `tests/finance.cpp`. |
| Finance missing-locale captions and numeric rendering | A short fallback preparation/draw case in the same driver. |
| Hardware pause/reveal with fallback text | One paused fallback case in `tests/hardware.cpp`. |
| English geometry, authored Unicode text, preparation rollback and callback lifetime | Existing independent cases in each controller driver. |
| Catalog fallback metadata, authority and provider resolution | Catalog selection/format contracts. |

Changing a caption provider does not require replaying every navigation step.
Keep controller-specific layout checks where bounds, text or timing can fail;
retain the affected workflow when the change touches its transitions or lifetime.


## Social record screens

Build social-security-page-contract and run the same-named CTest for the C++
welcome/UserID/menu/search and four-field workflow. Its selected Lua fixtures
supply people, social roles, fields, account admission and edit outcomes.
The default case earns write access through the real Proxy Disable launcher,
work clock and canonical security transaction over a long actual map route.
The custom case changes the endpoint, owner, raw name and permission policy.
The check also covers read-only drafts, strict scan boundaries, unknown-person
caption retention, hidden/stale/retired forms, catalog/photo/provider failures,
IME bytes, field/border pixels and fresh-process UI restoration without writes.
The driver accepts --capture DIRECTORY and optional --retail DIRECTORY to
present the saved synthetic default/custom worlds with Windows/Linux-layout
retail assets on the macOS host. This does not execute the native binary or
prove physical-input, audible or full native gameplay parity.

social-mission-journey-contract reuses the mission-journey-contract build target
with mission_journey.py --social. Default/custom cases earn rank through paid
file work, buy Proxy Disable and complete a generated social job through Contact,
password discovery, retry, Proxy denial/work, editing, deferred payment and
Finance/Status/mail. Fresh processes compare the complete saved record, three
controlled recurring projections and four restored field captions. Profile
bytes, names and mtimes must remain unchanged. File and academic journey checks
retain their own paid workflows under the expanded generator.

Use --scenario social-default or social-custom for one case and set
HE_MISSION_CAPTURE to a directory for BMP captures. HE_MISSION_TASK_DEBUG enables
only task diagnostics at level 2; it is off by default. The controller harness
consumes sound commands as Frontend does without playing audio. These synthetic
checks do not establish audible output, retail rendering, physical input or
native gameplay parity.

The social journey also accepts recurring work before saving, reopens its brief
under changed catalog text and accepts further work after a fresh-process reload.
A separate fresh process reselects a fifteen-minute social generator with a
different UTF-8 objective and payment. It compares three full-record projections
under that selection and accepts two further live jobs. Controlled projections
and live-frame observations have separate assertions. Saved profile bytes, names
and mtimes remain unchanged after each inspection.

Set HE_MISSION_FIXTURE to a new directory to retain the generated packs and paid
saves for diagnosis. Existing directories are rejected. The default still uses
an automatically removed temporary directory. Optional --retail windows-linux DIR
uses retail resources for the saved phases on the macOS host; it does not execute
the retail binary. The synthetic fallback font supports the fixture's é glyph;
arbitrary Unicode font coverage is a separate contract.

## Financial claims

Use [Lua form cases](../../tests/lua/ui/screens/bank_transfer_test.lua) for
signed amount prefixes, conversion limits and loan syntax.
bank-transfer-page-contract covers exact account keys, protocol truncation,
queued and stale transfers, result reload, native keyboard and source editing.
It checks selected access/settlement outcomes, private result preflight, retained
fields/Tab/callbacks after layout failure, full money/original-evidence publication
and fresh-process continuation under changed permission without profile writes.
Use its Python driver with --capture DIR for synthetic BMPs; --retail DIR reads
a Windows/Linux retail dataset on the macOS host. This does not execute a retail binary.
Pair with configured-input-contract for the explicit Return mode and unchanged
submit/IME/Unicode behavior, plus bank-transfer/access contracts for mechanisms.
The existing financial_customer.py driver accepts --scenario default to check
Desktop form replacement, focus, cancellation and saved navigation without its other
permission variants. Resolve its registered command using tools/check.py --list.

bank-transfer-access-contract owns the selected access/Proxy query and live
SessionBankTransfer command. It checks threshold/source membership, default/custom
permissions, fresh VMs, safe errors/limits, numeric customer/management grants,
edited source, private preflight, exact candidate publication and consumed/moved/
world/access/security/task/cancellation guards, including a failed security rule
whose rejection leaves canonical facts unchanged. A fresh process preserves saved
Player evidence under changed permission while inspection retains bytes/mtimes.
Select it with tools/check.py; pair with bank-transfer-contract for the shared
settlement mechanism and gameplay-pack-contract for feature registration.
It does not exercise form parsing, rendering, physical input or theft events.

bank-transfer-contract compares NPC and actual-Player candidates with independent
signed arithmetic and explicit visible/original log values in complete records.
It checks default/custom outcomes, wrapping, cross-bank/self transfers, canonical
actor identity, name collisions, unknown/missing facts, errors, cancellation and
both append failures. Player current-account endpoints reject before selected
activation, including refused-looking requests. The candidate supplies no live
authority. Build bank-transfer-contract and run its same-named CTest; pair with
financial-mission-generation-contract when changing their shared NPC mechanism.
These checks do not exercise transfer controls, Proxy authority or theft events.

financial-mission-generation-contract compares the default financial branch and
rank/employer/family draws with an independent rational arithmetic/RNG oracle.
Its selected fixture parent retains those draws while skipping file-family
requests, which need their own source-birth fixtures. It covers direct payment truncation,
preorder, player rejection, subtype/date draws, filters, native text, custom terms/
cadence and malformed/late rollback. A boundary vector distinguishes 5400 credits
from an incorrect 5500 after an extra binary32 store. TraceTransfer compares
complete financial values, wrapping pre-credit, selected settlement/refusal and
paired logs/originals with the independent oracle. Source/receiver-name versus
Player-reference rejection, same-account/cross-bank choices, custom credit and
zero-value settlement, late errors, first/second log capacity and nested VM failure
categories are checked. Generated records round-trip; unrelated world facts stay
unchanged. Build its target and run the same-named CTest. Pair with other generation owners for shared host/contract
changes and financial-opening-contract/session-startup-contract when the initial
offer stream changes. These checks do not close paid financial UI acceptance.

financial-opening-contract also checks live dispatch publication of a selected
credit/settlement/trace offer. It compares the complete prepared/committed record,
rejects stale duplicate publication, saves/restores the money/log effects and
preserves safe VM categories plus state/storage on scheduled failures. Pair with
session-security-contract when changing this shared publication path.

trace-user-mission-contract owns the selected read-only captured-name query.
Fixed native expectations and an independent ASCII byte oracle cover culprit-first
substring decisions, receiver-only retries, non-ASCII bytes, empty versus unknown
receivers and maximum UTF-8 bounds. It checks selected replacements, fresh VMs,
invalid declarations/host calls, errors, budgets and cancellation. Run it through
tools/check.py. Pair with financial-mission-contract when changing their shared
ASCII matching mechanism, and gameplay-pack-contract for feature registration.
It does not exercise Player admission, persistence, mail publication,
completion counters, caught effects, rewards or UI.

trace-user-mail-contract owns deferred type-6 claims with authored saved non-self
assignments. Independent vectors check retry text, culprit identification before
rewards, full/half/paid terms, -30 moral change, wrapped/unknown progress, selected
caught status/timing and duplicate/stale publication. Replacements cover query,
payment and optional consequence policy; nested errors, missing/unconsumed tracking
and saved fresh-process continuation check complete-world/storage isolation.
Build its target and run the same-named check. For a first focused scenario, use
the mapped driver command with `--case full`. Pair with world-mail-contract,
session-mail-contract, account-change-mail-contract and mission-reward-balance-contract
when changing the shared parent or callbacks; base-catalog-contract and
gameplay-pack-contract own catalog and binding declarations. This is backend
coverage. Authored offer cases also cover automatic/Contact admission, ordinary
and selected advances, self-target denial, stale receivers, saved agreement and
subsequent paid claims. Pair with mission-board-contract and mission-contact-contract
when changing admission policy.

trace-user-journey-contract uses mission-journey-contract and the existing Desktop
controls. A scheduled NPC ALL-deletion creates the actual investigation, followed
by automatic/Contact acceptance, granted and cracked log access, four rendered
relay hops, installed Log Undeleter recovery of forged evidence, retry, payment
and Finance/Status/mail captions. Custom rules change payment, recovery work
and recurring reset phase. Fresh processes continue accepted,
queued and paid checkpoints through two further reset boundaries under a changed
catalog, comparing complete state/RNG/queues without modifying input storage.
Start with the mapped driver command plus `--scenario trace-user-default
--play-only`, then run the registered check for both providers and all saved
boundaries. Four relays and the origin start hidden and absent from saved Links;
installed IP Lookup resolves their rendered addresses before navigation. Its
missing-address case also checks Enter/input isolation over a UserID form. The
synthetic network does not prove arbitrary-network recovery, physical input or
retail visual parity.

Known-empty trace receivers select session-record-contract and
session-storage-contract. The focused CLI cases
SessionRecord.test_known_empty_trace_receivers_and_body_59_boundary and
SessionStorage.test_known_empty_trace_receivers_remain_distinct_after_resaving
cover independent wire acceptance, legacy nonempty-only boundaries, explicit
two-slot saves and read-only fresh-process inspection under a failing selected
query. Pair with the existing captured-receiver cases and future-version rejection
when changing this codec. Missing history stays missing; these storage checks do
not execute a live trace claim or enable Player admission.

financial-mission-contract owns the selected Balance/Loan/TraceTransfer query and
its connection to deferred mail. Independent signed substring vectors cover zero, extremes,
negative signs and non-token matches. The same driver checks Lua-authored objectives,
custom predicates/rewards, delivery-time value changes, retry, full/half/paid terms,
stale/late rollback and separate-process continuation under current/reselected rules.
It compares complete saved records and retains profile bytes/mtimes during inspection.
A private selected generation replacement skips opening attempts so synthetic
claim fixtures do not require a retail land mask; recurring generation is retained.
Build its target and run the same-named CTest. Pair it with world-mail-contract and
session-mail-contract for dispatcher changes, mission-board-contract for authoring/
admission changes, and the record/storage owners for persisted-objective changes.
Default generated financial jobs and their paid UI journeys have separate acceptance.

account-change-mission-contract owns the selected read-only type-7 candidate.
Its independent byte/decimal and modular-integer oracle covers either-side
originals, visible/original differences, holes and malformed data, short-circuit
order, captured-balance fallback, retry precedence, signed limits and aliased
references. Full-bank and maximum-field cases check the host-call/heap bounds.
Custom rules prove replacement and fresh-VM behavior, while invalid facts,
module/host/result errors, instruction limits and cancellation preserve inputs
and safe failure categories. Build its target and run the same-named CTest;
pair with gameplay-pack-contract for its feature/signature registration. This
does not check saved type-7 objectives, mail rewards, transfers or paid UI.

session-record-contract covers type-7 objectives across assignments, offers and
NPC queues, signed/zero/alias values, body-28 preservation, strict malformed
wire and world guards. session-storage-contract carries the same objectives
through failed/stale writes, slot alternation and fresh-process inspection.
For independent CLI input and changed-query inspection, select
SessionRecord.test_account_change_objectives_and_body_28_boundary and
SessionStorage.test_account_change_objectives_survive_reselected_inspection_and_saves
through their Python drivers with the registered executable/data/base arguments.
The storage case verifies full wire state and profile bytes/mtimes, including
invalid higher-generation records that must not fall back. Pair with
mission-board-contract and mission-contact-contract for the supported-operation
gates; a stored objective cannot enable negotiation, upfront payment or grants.

fine-payment-journey-contract and fine-additional-payment-journey-contract share
mission-journey-contract and fine_journey.py. Both earn fines through active tracing,
transfer the captured amount, then compare confirmation mail and two daily
boundaries against fresh-process continuation. The additional case saves a funded
Player account at another bank before gameplay, selects/dials it through Finance,
then restores the current selection while retaining the payer scope. It checks
actual debit/credit, original receipts, unchanged current-account history and
no account changes during confirmation. The custom caught provider supplies 777;
the receipt predicate stays default. The driver accepts --additional and
--scenario fine-additional-default/fine-additional-custom for a focused case.
These fixtures do not test account creation or raw-owner alias fallback.

fine-payment-reselection-journey-contract adds --additional --reselected to that
driver. Separate processes select unpaid for an actual paid receipt and paid for
an earned unpaid checkpoint, then check the default outcome from each original
checkpoint. It preserves complete opening facts, account values/histories and
profile bytes/mtimes; it reads new confirmation mail and advances two daily
boundaries. Custom payment outcomes are deliberate policy changes. The caught
amount also retains its default/custom coverage. Select --scenario
fine-additional-default to run one amount with both receipt states.

fine-expiry-journey-contract and fine-abandonment-journey-contract share the
fine-failure-journey-contract executable and the mission journey's unpaid
checkpoint mode. Both continue earned fines through Frontend, pending/warned
process restarts, changed producer selection, committed diagnostic counts,
Disavowed and the frozen report. Expiry checks native daily removal and custom
half-day cadence. Abandonment checks both releases, closing/reopening confirmation,
the employer's failure mail and default/custom legal timing before the deadline.
fine-abandonment-contract independently checks committed diagnostic counts for
private success, stale/cancelled and failing candidates.

Gameplay comparisons exclude only independent storage generations;
opening/report checks retain exact file bytes and mtimes. Use tools/check.py for
both executable targets and CTest's environment. The shared Python driver accepts
--abandon, --scenario fine-expiry-default/fine-expiry-custom or
fine-abandon-default/fine-abandon-custom, and --capture DIR. Pair with
fine-payment-journey-contract when changing their shared earned-fine setup.
The additional-account registrations, fine-additional-expiry-journey-contract and
fine-additional-abandonment-journey-contract, pass --additional to the same driver.
Their unpaid checkpoint selects the second-bank account, retains unequal balances
and checks combined Finance/terminal money alongside complete account/history
preservation. Wait until Finance owns its click point while paused: Frontend
rebases toolbar presentation after loading, so a fixed frame count can leave
Send Mail over that point. Select --additional --scenario fine-additional-expiry-default or
--additional --abandon --scenario fine-additional-abandon-custom for a focused case.
The rule-selection registrations, fine-expiry-reselection-journey-contract and
fine-abandonment-reselection-journey-contract, add --reselected. Both reload the
earned unpaid world with an expiry initializer that must not run for a known
phase and selected failure timing of 181/183 minutes. Active expiry changes
eligibility to one day before the captured deadline and subsequent cadence to
six hours. Saved pending/warned requests remain usable under failing producers.
Use --additional --reselected --scenario fine-additional-expiry-reselected-default
or --additional --reselected --abandon --scenario fine-additional-abandon-reselected-custom
for a focused case. Default/custom here identify the original caught rule; both
reload with the new expiry/failure selection.
These checks use synthetic assets and generated input.

account-change-generation-contract owns default type-7 initial/live generation.
It compares independent numeric/RNG/order vectors, native texts and Contact,
source-only links, same-account/cross-bank selection, owner-name rejection,
unknown/empty banks and no account mutations. Default/custom saved objectives,
selected negative amounts/terms/cadence, invalid arguments, late/module failure
and legacy/cadence host isolation cover the v18 publication boundary. The
fallback-bank fixture also drives type-3 and type-7 declines at a scheduled
deadline and compares uninterrupted and reopened continuation. Pair with
financial-mission-generation-contract and mission-generation-contract when
changing their shared parent/host context. These synthetic vectors do not prove
native libc-seed parity or earned recurring paid UI acceptance.

account-change-journey-contract uses the mission-journey executable's
account-change-default/custom scenarios. The selected recurring parent supplies
the assignment. Existing Desktop controls perform automatic/Contact admission,
password discovery, Proxy work, two actual transfers, both native retry replies,
paid Finance/Status/mail and two further generated offers. Custom generation
changes amount/payment/family/cadence. Full stored worlds, RNG and event order
agree across accepted, partially transferred and paid process restarts and
tracing modes. A catalog-only reload changes the retained description. Replay
saves use copied stores; source checkpoint bytes/mtimes remain unchanged. The
fixture starts at rank 10, holds world time during UI presentation and postpones
unrelated events. It does not replay career progression or native trace capture
during tools. Use --scenario account-change-default/custom or --play-only for a
focused run. Pair with account-change-generation-contract and
account-change-mail-contract when their generation, objective or claim contracts
change. These checks use synthetic assets and generated controller input.

account-change-mail-contract uses the session-mail executable with typed assigned
jobs and canonical financial accounts. Its fixture suppresses unrelated startup
generation while retaining the default investigation factory. It checks exact
native retry bodies, original-only evidence, captured-balance fallback, full/odd-half/
already-paid rewards, -10 moral changes and consequence ordering before link hiding
and removal. Selected predicate/declined-factory cases, nested/late errors, missing
accounts, legacy mail and stale publication preserve their explicit outcomes.
Fresh processes replay saved queued claims into byte-identical worlds; tracing
on/off agrees and source profile bytes/mtimes remain unchanged. Earned paid UI
acceptance remains separate from these typed admission/claim checks. It also
accepts typed offers through automatic/Contact publication, checks native/custom advances and grants,
rejects stale objective changes, executes the source-account transfer and then
continues the paid claim across a fresh process. Pair with world-mail-contract,
session-mail-contract and all-theft-completion-contract when changing shared mail
hosts or the completion callback. The independent predicate and factory vectors
remain account-change-mission-contract and money-transfer-investigation-contract.

## Financial account values

financial-access-contract owns the authenticated customer read boundary. It checks
numeric principals versus human owners, equal numbers at different banks, current
money reads, selected/default thresholds, missing financial facts, stale authority,
provider failure and disconnected fresh-process restore under changed permissions.
Build financial-access-contract and run its same-named CTest. Pair it with
world-authentication-contract when changing the operation vocabulary, feature or
shared credential/permission rules. These checks do not exercise customer pages.

financial-customer-contract owns the Desktop public/UserID/management/account flow.
It uses real SDL events and password work, custom bank names/endpoints and selected
permissions. It checks wrong login, dimmed rows, same-bank Done/OK, current value
polling, failed menu/account preparation and retired callbacks. Statement pixels
must retain the visible glyphs of a directly rendered single-line description.
Separate processes reopen default/custom saved worlds disconnected, require fresh login and compare
complete records plus profile bytes/mtimes. Build its target and run the same-named
CTest. For pixel review, its Python driver accepts --capture DIRECTORY with the
same three executable/data/base arguments as CTest. Pair with bank-contract and
bank-account-contract for changes to their shared current-account pages, and
public-service-entry-contract for changes to shared public routing. Captures use
synthetic assets and do not establish retail visual or native gameplay parity.

financial-bank-contract checks the internal C++ account/log value owner without
packs, resources or session opening. It compares decimal-key preorder against an
independent pointer tree, retains cursor/zero/signed keys, rejects invalid restore
order and checks duplicate/capacity/value rollback. Raw log cases cover independent
visible/original ownership, sparse slots, optional data and bounds. Build only
financial-bank-contract and run its same-named CTest for that mechanism. It does
not establish selected world preparation or playable bank missions.

financial-world-contract owns selected world and per-person financial preparation,
including delegation through records.financial. Its Python reference uses
independent rational binary80/binary32 arithmetic and pointer trees for numeric/order/RNG expectations.
Initialization and appended-person vectors compare the complete bank, account,
credential, dated paired-history and RNG results. Per-person checks preserve unrelated
facts, reject creation/foreign-person/recursive hosts and cover nested replacement
failures, cancellation, unsupported empty banks and fresh-process saved continuation.
Custom Lua names/resources/terms, rejected/cancelled candidates, an 80-person
cohort and fresh-process known/empty restoration are covered without UI. Build
financial-world-contract and run its same-named CTest for this boundary. Changes
to the shared company-world dispatcher also select its affected existing domain
checks. financial-opening-contract covers the complete normal opening, explicit
new/legacy history policy, known/empty restoration under changed providers and
first-save retry. Select session-startup-contract for Frontend publication and a
paid ordinary mission journey when new world phases change target/RNG/offer
ordering. Select campaign-startup-contract for the shipped campaign from the
generated first save through its scheduled scenes, mailbox replies and reopening.
For a focused iteration on a configured Release build, run
`python3 tools/check.py --build-dir build/release campaign-startup-contract --case arc-ending-tie`.
This starts from the generated first save and stages the ARC ending deadlines.
It checks the GrandTour grant, event order, award and terminal reload.
Use `arc-launch-notifications` to check both saved orders of GrandTour launch
against the batch of nine ordinary callbacks. Use `act3-findings-notifications`
for the saved findings bulletin. Use `act3-investigation-notifications` for
the named federal report and Tracer deadline in both orders. Use
`act4-tracer-notifications` for both orders of the Tracer handoff on the ally
and board paths, the overdue offer contested by housekeeping, and the
controlled-test handoff reusing Tracer's server and its overdue offer. Use
`act4-darwin-notifications` for the ARC fragment handoff and the Arunmor
Revelation update in both saved orders. Use `act4-jury-notifications` for
Jury target selection and NPC births from both saved orders. Use
`act4-infiltration-notifications` for the Infiltration fragments, access and
ShinyHammer deadline in both saved orders, plus the overdue Infiltration
offer. Use `act4-shinyhammer-notifications`
for the Faith files, Arunmor report and launch warning in both orders. The
`act5-launch-warning-notifications` case also checks publication of the warning
and retention of a zero-hour launch. Use `act5-outbreak-report-notifications`
for the unaligned report and first Act 6 deadline in both saved orders. Use
`act5-close-window-notifications` for the ARC terminal save and the Arunmor
raid notice in both orders. Use
`act6-investigation-notifications` for the statement, verdict and final
retrospective across both orders. Use
`directory-tie` for Directory retirement and Agent creation. Use `inquiry-tie`
for both saved orders of the inquiry response against housekeeping alone and
the full batch of ordinary callbacks. It also ties investigator selection at
the inquiry loss to NPC dispatch alone and to the full batch. Use
`grand-tour-journey` for the standalone journey from the generated first save
through the inquiry, earned ARC assignments and GrandTour terminal save. It
also runs the Arunmor branch checks that share that opening. Omit `--case`
for the complete campaign group.

<a id="grand-tour-resume"></a>

Set `HE_GRAND_TOUR_FIXTURE` to a new directory path when running
`grand-tour-journey` to retain the generated save after the paid ShinyHammer
bulletin. With the same path, `grand-tour-resume` opens a temporary copy, checks
the launch warning against the ordinary callbacks in both saved orders, and runs
both endings from the earned launch. The victory path reopens after the
nineteenth infection, uses the issued file in Console for the twentieth, and
reopens again with the release queued before checking the award.
It also checks the award and frozen terminal balance when the queued victory
runs before and after all nine ordinary callbacks.
A separate save branch lets the deadline expire and
checks that the assignment and balance survive the defeat. It also ties the
ARC closure with the ordinary callbacks in both orders. A branch with only
one free 3 Gq run at launch verifies that Tracker installs and both attachments
survive reload before the defeat deadline. Each path reopens its terminal save.

```sh
export HE_GRAND_TOUR_FIXTURE="$PWD/evidence-local/paid-shiny-hammer"
mkdir -p evidence-local
python3 tools/check.py --build-dir build/release campaign-startup-contract --case grand-tour-journey
python3 tools/check.py --build-dir build/release campaign-startup-contract --case grand-tour-resume
```

<a id="counterattack-resume"></a>

Set `HE_COUNTERATTACK_FIXTURE` to a new directory path when running the full
campaign group or `grand-tour-journey` to retain the earned Arunmor save after
the raid. Reuse that path with `counterattack-resume` to check the partial
cleanup, final award and aftermath, with the raid's stop flag consumed before
or after settlement. It also checks the outbreak stop and the containment report
before and after the nine ordinary callbacks at the same saved deadline. The
resume case works on temporary copies.

```sh
export HE_COUNTERATTACK_FIXTURE="$PWD/evidence-local/counterattack-raid"
mkdir -p evidence-local
python3 tools/check.py --build-dir build/release campaign-startup-contract
python3 tools/check.py --build-dir build/release campaign-startup-contract --case counterattack-resume
```

Use a fresh fixture path after changing the opening, save preparation or pack
inputs. Each resume case assumes the captured opening and uses the currently
built rules for the continuation. The driver allows seven minutes per selected
case and 22 minutes for the group. Playable customer-account acceptance remains
separate.

For financial world/reference changes, financial-record-contract selects the
financial cases from session-record-contract. These cover renamed duplicate Names
with unique numeric references, typed fields, credentials/person references,
account/list order, current-money
aliasing, raw logs, unknown/empty and malformed-wire boundaries. Its compatibility
fixtures explicitly start with uncaptured hack history; known score vectors remain
separate. session-storage-contract checks financial facts through failed/stale
publication and retry. The two financial cases in session-storage-probe author
complete records independently and compare fresh-process saved bodies plus
read-only bytes/mtimes. Probe output continues to hide credentials and raw history.
Select those named methods for a financial-only scenario; use the record/storage
matrices when the shared wire parser or version boundary changes.

## Criminal record candidates

Build criminal-record-contract and run its same-named CTest for selected raw
fields and conditional RNG, independently of world insertion or UI. The Python
model uses exact rationals and explicit binary80/binary32 stores; a cheap search
selects probability/count/conviction boundaries before constructing final vectors.
The C++ check compares fields and RNG, then tests selected list/input changes,
fresh VM locals, signature/feature errors and failure/cancellation retirement.
Academic/social record contracts own the shared field-validation regressions.
Neither the rule check nor an app build proves criminal gameplay or persistence.

criminal-opening-contract runs full new default/custom/absent world preparation,
checks deferred compatibility history and canonical password-only authority,
then explicitly saves history and partial levels. A missing-phase case migrates
known legacy bytes without an implicit write. Another process reopens known
roles under erroring criminal providers with forbidden sources, compares the
complete record and checks unchanged storage bytes/mtimes. The ordinary
criminal-world-contract retains the independent native metadata/record/RNG vectors.
Frontend creation and known-world restore remain in session-startup-contract;
its restore fixtures prepare all known phases before hiding their mask.

criminal-edit-contract compares 896 independent Python Add/Clear candidates with
selected Lua, including security/Proxy gates, absent/empty fields, literal None
and raw newlines. C++ cases cover legacy bytes, field/value bounds, fresh VMs,
malformed/late-error/budget/cancellation cases, canonical partial/full authority,
custom permissions, checked bank-only publication and stale/foreign/moved/reset
commands. An in-session save changes generation without invalidating a candidate;
publication writes no storage. A new process reopens default/custom saved edits
under an erroring provider, checks the expected disconnected world and retains
saved bytes/mtimes. This is a rule/kernel check; it does not exercise record
controls, physical input or an actual Proxy task.

criminal-record-page-contract owns the criminal query/scan/Add/Clear controller,
advanced cursor versus displayed record, strict clock boundaries, missing-field
caption/input behavior, read-only and custom permissions, real installed Proxy
work, preparation rollback and hidden/stale/retired controls. Pixel assertions
cover permanent history borders and long Unicode name/history clipping. Return
submits search and leaves Add unbound. Its fresh-process phases reconnect and
show default/custom saved history without storage writes or restored grants/tasks.
Entry uses the C++ cypher lock mechanism; purchased Decypher acceptance remains
in decypher-task-contract. Use --capture DIR and optional --retail DIR to inspect
saved views with Windows/Linux-layout assets on macOS. This does not execute the
native binary or prove physical input, audio or full native parity.

criminal-mission-generation-contract owns the generation-v7 criminal lookup and
three subtype/numeric/filter/text outcomes. Its independent Python model compares
complete offers and RNG for initial/live, absent/unknown, empty, singleton/player,
case-sensitive and maximum-field inputs. C++ checks canonical bank preservation,
custom terms/fragments/cadence, typed-record round trip and module/cadence/late
failure retirement. Academic/social/file generation checks retain shared host,
capacity and malformed-offer coverage. Dependency/feature-only fixture updates
use byte-replacement and syntax checks rather than their unrelated UI suites.
This contract does not prove paid criminal gameplay or recurring UI acceptance.

criminal-mission-journey-contract uses the mission-journey-contract target with
mission_journey.py --criminal. Default/custom scenarios earn Intermediate rank
through paid file work, buy Decypher and Proxy Disable, and complete a generated
criminal job through Contact, actual password/cypher work, Proxy denial/work,
Add/Clear, incomplete retry and deferred rewards. Full-bank comparisons protect
credentials, unrelated records and IDs. Finance, Status and employer mail show
the paid consequences. This is an extended acceptance path; ordinary controller
and generator edits use their focused owner checks above.

Both scenarios accept a recurring assignment before saving. Fresh processes
compare the complete saved record, three controlled world/RNG/queue projections,
restored history and briefs under changed catalog text, then accept more live
work. Reselection changes cadence to fifteen minutes, payment and a UTF-8
conviction and produces two further assignments through the existing C++ UI.
Known custom criminal facts reopen under an erroring initializer and forbidden
world sources. Saved profile bytes and mtimes remain unchanged. Use --scenario
criminal-default or criminal-custom for one case, HE_MISSION_CAPTURE for BMPs
and optional --retail windows-linux DIR for saved views with retail assets on
macOS. These checks do not prove native execution, physical input or audio parity.

password-challenges-contract owns missing-only simple/complex password preparation,
independent values/RNG, scoped host failures, maximum cohort/resource, cancellation,
checked opening and fresh-process changed-provider preservation. Changes to its
shared initializer/resource boundary also select initialized-computers-contract
and initialized-authority-contract. Opening integration selects financial-opening-contract
and session-opening-contract; feature/VM changes select gameplay-pack-contract.
Use tools/check.py to resolve/build/run these named checks. They do not establish
password-only authentication, live targeting or UI parity.

password-authority-contract owns raw password-only comparison, independent
accepted-password log fields, selected replacements, scope/errors, atomic stale
publication, no UserID/security event, logging-off/on equality and changed-provider
restart. Select world-authentication-contract and initialized-authority-contract
for shared authority, high-security-authority-contract for existing child grants,
session-access-logs-contract for shared log writing, gameplay-pack-contract for
feature/VM validation and bank-transfer-access-contract for retained bank authority.
It does not prove live PasswordScreen navigation, tools or native execution.

password-screen-task-contract owns installed raw PasswordScreen targeting, direct
difficulty, no account/name fallback, scoped Monitor admission, CODE-only completion,
no automatic login, pause/empty/stale/failing presentation and changed-provider
restart. Select password-breaker-contract for independent raw/account arithmetic
and empty-work vectors, password-task-contract for retained UserID behavior,
access-code-contract for native protocol boundaries and gameplay-pack-contract
for feature/VM validation. It does not establish a visible InterNIC route or
native execution, visual or audible parity.

## IP Lookup

ip-lookup-contract selects the C++ lookup task, exact canonical resolution,
Go toggles, visible dispatch, strict whole-second reset, duplicate/coloured links,
late failures, stale input/world, diagnostic equality and fresh-process discovery.
Start with this check. trace-user-journey-contract then exercises the installed
window and shared input over four undiscovered relay hops and a recovered forged
log through saved payment/recurrence. Its missing-address case runs over a live
UserID form and verifies that lookup Enter does not submit that form. Input-style
changes also select login-input-contract and configured-input-contract; fixed
text selects base-catalog-contract. These local synthetic checks do not prove
retail pixels, physical input or IME delivery.


## Additional bank account opening

The [Lua registration scenarios](../../tests/lua/scenarios/registration.lua)
drive both services through the local SDL backend. Run
`bank-account-opening-contract` for the public bank form. It checks default number allocation, duplicate and invalid input,
stale publication, replacement terms, masked editor reload, failed confirmation
and retry, and saved customer login. Use `stock-market-browsing-contract` for the
market prompt, empty credentials and confirmation reload. Its replacement
entry accepts F9 to continue and preserves the grant without a second record.
Use financial-access-contract for current customer authority. Use session-record-contract for old save
versions and base-catalog-contract for English lookup.

## Remove-computer claims

Start with remove-computer-mission-contract for first-match exact news metadata,
full/partial/no-news outcomes and independent bounded/replacement/VM failures.
Then run remove-computer-mail-contract for deferred full/partial/already-paid
settlement, signed odd payments, +30 moral changes, full-only progress, delivery-time
news, failure rollback, stale/cancelled publication and default/custom saved
continuation with logging equality. Both checks use synthetic facts. They do
not supply generation, admission, console commands or offline recovery.

Mail-parent or host changes also select world-mail-contract, session-mail-contract,
trace-user-mail-contract, account-change-mail-contract and
mission-reward-balance-contract for retained claim/reward consumers.
Changes to feature, export or host surfaces select `gameplay-pack-contract`.
Changes to English text select `base-catalog-contract`.


## Revelation observations in saves

The owning checks are session-record-contract/probe and
session-storage-contract/probe. Start with the mapped session-record command
plus `--revelation` for known/unknown binary32 round trips, legacy rejection and
malformed values. The parser's
`SessionRecord.test_revelation_versions_and_body60_boundary` independently checks
the wire; `SessionStorage.test_revelation_known_clean_and_unknown_survive_saved_restart`
checks two saved generations and fresh read-only processes. Run the four full
record/storage checks for the changed body version and retained legacy/slot
contracts. This is storage coverage; it does not initialize infection state or
prove recovery, destruction news or storyline behavior.


## Revelation observations at computer birth

Start with company-world-contract and initialized-computers-contract for default
clean values, custom positive observations, omission, feature gates, invalid
binary32/range inputs, repeated/foreign writes, source rollback and saved
continuation. The shared generated-world adapter and changed default scripts
also select world-population-contract, social-security-world-contract,
criminal-world-contract, financial-world-contract, person-factory-contract,
file-server-factory-contract and internal-services-factory-contract. Existing
copied-script replacements in public-service-entry-contract and ALL birth checks
must declare the new feature. `gameplay-pack-contract` owns feature admission.
These checks establish birth observations and retained RNG, not infection,
offline recovery, destruction news or plot completion.


## Offline recovery and destruction news

Start with offline-recovery-contract. Its native stream fixture is independent
of catalogs; the query checks five ordered session RNG draws, full/partial types,
exact text/paragraphs, owned authority and malformed/budget/cancellation errors.
Live checks cover private candidates, dropped/stale/cancelled publication,
known clean and unknown history, pending flags independent of current rows,
parent/child/later-event rollback, tracing equality and fresh offline/online
continuation without storage writes. The selected plot case tracks two infected
computers in a scene, reopens Body 101 and verifies callback order, RNG, the
successor and rollback after a late failure. A manual sweep also covers a
positive computer already absent from the known list. The recurring NPC branch selects
npc-shutdown-attempt-contract for earned default/custom shutdown, two saved
reset boundaries and the live recovered UserID view. Append `--recovery-connected`
to its mapped driver command to check the Player connection and grant through
shutdown and recovery. Carry the unchanged running
paths with security-reset-contract, session-security-reset-contract,
security-reset-schedule-contract, trace-breach-contract and all-deletion-news-contract.
`gameplay-pack-contract` checks feature admission. `base-catalog-contract` checks
the English recipes. The recovery checks use synthetic worlds and selected
rules. Built-in campaign disinfection outcomes remain open.

Timed shutdown uses session-startup-contract for the strict deadline, the
legacy activity provider, both plot callback phases and the disconnect-before-log
order. The connected fixture checks rollback after the disconnect and both
log entries have been staged. Its modem case keeps the dial-up route when the
physical computer goes offline. The transmission cases cover duplicate draws,
counted resistance, custom decline and rollback, and publication of a computer
born from an empty pool. The outbreak fixture checks selected news, scheduling
and RNG, including rollback after a late error. `session-record-contract` checks
infection dates, known and unknown attempt totals, and malformed records.
