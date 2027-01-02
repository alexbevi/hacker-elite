# Remote authentication and permissions

[Content pack contracts](../CONTENT_PACKS.md)

Jump to [bank customer pages](#customer-bank-pages), [public entry](#public-company-bank-and-internic-entry),
[LAN entry](#external-lan-router) or [remembered codes](#remembered-code-storage).

## Remote authentication and permissions

`hacker-elite:world.authentication` requires behaviors-v1,
world-authentication-v10 and null state_schema. It exports exactly:

```text
authenticate(address, name, code, registered_name, registered_code: string) -> nil
permits(address: string, name: string, security: integer, operation: string) -> boolean
credential(address, name, registered_name, registered_code: string) -> nil
connection(address, source_address, company, source_company: string,
           running, externally_open: boolean) -> string
cypher(unlocked: integer) -> nil
password(code: string) -> nil
```

The game-owned [WorldAuthentication](../../src/game/world_authentication.h) activates
the selected provider through ContentSet::activate. GameSession prepares it
before session publication and owns it until replacement/reset. C++ supplies
the actual remote address and current saved profile's registered credentials.
Known-code strings are UI prefill data and never supply the account record.
Authentication owns a snapshot of the companies and computer fields it checks,
including complete record banks. Login and security updates omit access logs,
LAN topology, infection history and site notices from that copy.
The default reads known canonical accounts before considering the initializer's
registered-agent/test-machine adapter. An existing canonical computer with no
matching account denies; it cannot fall back to a fixed address's credentials.
The adapter remains only while initialized_world is unknown and no canonical
computer exists. A prepared phase, including an empty role map, disables that
fallback. There is one selected authentication/credential authority.

Authentication must emit exactly one outcome through these hosts, then return
explicit nil:

```text
grant(name: string, security: integer) -> nil
deny() -> nil
```

grant is available during authenticate, cypher or password. deny is available during
authenticate, credential, cypher or password. Neither is available during module load,
permits or connection.
Names are UTF-8 with at most 127 bytes and no NUL. Stock market UserID
grants accept an empty Name. Other grants require a nonempty Name. Security is an
integer in 0..INT32_MAX. Input strings are UTF-8/NUL-free and bounded by 65536
bytes, with addresses at most 23 bytes. These are engine bounds. Default account authentication
preserves native input truncation to 127/63 bytes and semicolon-to-period
sanitization before case-sensitive comparison. It grants the registered agent
level 5 on 128.185.0.8. At 128.185.0.4 the fixed admin/rosebud account receives
level 1; the agent's credentials do not apply there. Ordinary canonical accounts
use their stored passwords/security and the computer's login difficulty.
The canonical query finds the first record matching both sanitized Name and
Password in bank order. File Server, TYPE-8 and stock market credential
names may repeat. Stock market credentials also accept empty Name and
Password. Other credential banks retain unique names. The granted principal retains the bounded entered name,
including semicolons. Default provider limits allow 1,024 host calls so the
joint query can scan all 256 credential rows, including duplicate names.
UserID login and password-only acceptance have separate [access-log events](logs.md#selected-access-log-writes).

The credential query returns the first Name match without a password predicate.
It emits one `credential(name: string, code: string, security: integer,
difficulty: integer) -> nil` or deny(), then returns nil. The query cannot call
grant, and authenticate cannot call credential. The queried name is
UTF-8/NUL-free and at most 127 bytes; its lookup sanitizes semicolons to periods,
as recovered in RecordBank::GetRecordFromName. The returned name retains the
query bytes and is nonempty with the same
bound, code is nonempty UTF-8/NUL-free up to 63 bytes, security is 0..INT32_MAX,
and difficulty is signed-32. Registered inputs retain the authenticate bounds.
The default returns security 5/difficulty 300 for the registered Internal Services
account and security 1/difficulty 30 for test-machine admin/rosebud. Unknown
records deny without retiring the rule. Malformed, missing, duplicate or errored
outcomes retire it; errors omit credentials and never fall back. This component
query creates no grant, discovered code, task target or saved mutation. T8a3
must bind the returned value to live session/connection/field identity before
publication. The unknown-phase initialized account adapter does not support mutable
remote record banks. Known phases use canonical records and role authority below.
world-authentication-v1/v2/v3/v4/v5/v6/v7/v8/v9 are rejected; fixtures and checks use v10. Existing standalone saves remain structurally compatible
under the current diagnostic-fingerprint policy.

### Voice phone calls

`hacker-elite:world.voice-phone` requires behaviors-v1 and voice-phone-v1.
It is stateless and exports `answer(integer status) -> boolean`, with no hosts.
Each call activates the selected provider afresh. The base rule answers only
status 0. Custom rules may choose another availability condition over that status;
errors reject preparation without a default fallback.

C++ `prepareVoicePhone` validates a canonical type-32 computer and resolves its
company field to the exact ordinary population name, independently of that person's
phone reference. It captures the voice index and requires known NPC status. Missing
people, unknown status and unsupported non-population voice sources reject rather
than inventing a person or status. The query changes no world, game date or RNG.
The existing six-entry authentication and voice-identity APIs remain unchanged.
The query adds no saved field or provider-state schema. The
[runtime inventory](../runtime-inventory.md) records the current execution contract.

The [game entry](runtime.md#game-entry) selects `phone.call` for a phone
connection. The default operation opens
[`hacker-elite:remote-phone`](../../packs/hacker-elite/src/ui/screens/remote_phone.lua)
before the connection publishes. The entry declares `host.snapshot("voice-phone")`
and reports `none` to the tutorial. The default landing resolver still accepts
`call` as an alias for `phone.call`. Custom landing providers use `timed-form`.
The form has no input actions. It receives the destination address and
one extra argument, the person's name. It lays out headings and one
`host.caption_region(id, x, y, w, h, action, tip)` with positive dimensions.
Pass empty action and tip strings for the transcript. The shared canvas draws
the transcript as local text. The view selects the `remote.phone.*` messages,
ring and speech counts, sample paths and delays.

[The phone snapshot adapter](../../src/app/phone_presentation.cpp) supplies
`handle(state, "start", answered, voice, ringRoll, speechRoll)` to the
[shared caption host](runtime.md#caption-cues). The adapter samples the
presentation RNG once for rings (0–2), then speech (0–1), even for unanswered
calls. The bundled view appends catalog fragments, repeats the caption during
speech and advances strictly after each deadline. Replacement views can
choose a different caption at each step.

The first cue starts in `ringing`. Answered calls go from ringing to
`connecting` and `speaking`. Unanswered calls skip both. Each sequence ends
with `hung-up` followed by `complete`. The default view signals hangup on the
last speech sample, before playback. The selected
[phone phase view](../../packs/hacker-elite/src/ui/screens/remote_phone_phases.lua)
validates the sequence and labels each cue for the recorder. It exports
`select(previous, phase, has_sound, delay, answered)`, where `previous` is
empty for the first cue. Return `other`, `speaking` or `hung-up`.
The shared caption host checks each result before publishing the sequence.
A timing error presents an error dialog
at the last published step.

Hiding the page preserves its absolute deadline. F5 recomposes the current
call with the same draws, cursor, deadline and queued sounds. Changing the
sequence of phases or delays requires a new call so the recorder keeps its
window. The phone exposes the next wake and redraw request through the
[on-demand pane interface](runtime.md#frontend-redraw-policy).

Desktop quick links and map routes recognize canonical phone computers and use
the existing connection and logging rules. If routing, answer selection or
caption preparation fails, Desktop keeps the source page and publishes no
connection logs. Global disconnect retires the call. Phone calls grant no
authentication and require a saved link. The bank Company data page
supplies both native phone Add controls
through the [company contact action](#company-contact-discovery). Voice Analyser
recording/analysis and playback feed the checked bank voice child below.
IP Lookup is a separate optional discovery tool.
Reconnecting starts a fresh call with new facts and timing.
[Native mapping](../evidence/voice-identification.md#phone-routing-and-presentation),
[call scenarios](../../tests/lua/scenarios/phone.lua).

### Company contact discovery

The [Bank menu](#public-service-menus) requests `bank.contacts` and the
[Company welcome](#public-welcome-view) requests `company.contacts`. The
adapter checks the source before the [game entry](runtime.md#game-entry)
resolves the requested form. Each operation has its own reload selection.
The default entry forwards button actions and maps Escape to `escape` only at
a bank.

The selected [company-contacts view](../../packs/hacker-elite/src/ui/screens/company_contacts.lua)
chooses the layout, catalog messages, Add artwork and navigation. The
[shared public-service host](../../src/app/public_service_page.cpp) supplies the
raw company name, a bank flag and two groups of facts in director
then administrator order. Each group contains the name, phone and Add availability.
Unknown strings arrive as `nil`. The view's `handle(state, action, bank)` can
emit `add` with `director` or `administrator`, or `back` with `bank.public-menu`.
The [action policy](../../packs/hacker-elite/src/app/company_contact_actions.lua)
receives `handle(bank, action, argument, director, administrator)` from the
accepted view pack. The final two arguments report which Add actions can run
on the current visit. The policy selects `director`, `administrator` or
`bank.public-menu`. The default follows the view command, including the
legacy empty argument for Bank Back. The host checks the selected role against
the captured facts and allows the return destination on the Bank form.

Ordinary type-1 computers enter the public welcome described below, then open
contacts on OK or Return. Their native contact page has no return destination,
so it has no Back control and Escape leaves it open. Bank Back/Escape returns
to the public bank menu.
The English catalog supplies `remote.company-contact.*`. Names remain raw
identity values. Email presentation replaces spaces, periods and
apostrophes with underscores, preserving case, then joins person@company.net.
Phone captions add tel. to the raw phone. Text is UTF-8 and clipped to native rows.

If either role lacks available person/phone facts, both email and telephone
captions show Unlisted. Raw name captions remain independent. Add controls are
independent too: each known population phone with no saved link gets its own
button, including the native single-space sentinel. Missing historical directors
therefore do not hide a known administrator's Add action. Non-population phone
facts are not captured by the current actor model and remain unavailable; the
page does not infer them from mailbox identities or Player.

[GameSession's contact action](../../src/game/session_company_contacts.cpp)
captures the complete before/after world, session revision and connection epoch.
The [link discovery rule](#link-discovery) handles a valid phone. The default
reveals a hidden location even when the link already exists. A single-space
phone or unresolved person is a no-op.
Invalid candidate state rejects the whole operation. Desktop preflights replacement
controls, images, catalogs and rendering before checked publication. Failure
retains the source page, link list, map visibility and RNG. Publication swaps only
the prepared links and target visibility; it creates no login, access log or
authentication grant. Save generation can advance without invalidating the world.

The [controls policy](../../packs/hacker-elite/src/ui/screens/company_contact_controls.lua)
`hacker-elite:company-contact-controls` returns two `0` or `1` flags in director,
administrator order. On `handle("open", directorHasPhone, adminHasPhone,
directorSaved, adminSaved)`, the default shows each Add control for a known
phone without a saved link. On `handle(role, directorAvailable, adminAvailable)`
it hides the selected role and keeps the other flag, including a shared phone
or a successful no-op. The host preflights the flags and replacement form
together with discovery. F5 retains the flags and rejects changed contact facts.
Reopening reads current links. Replaced, disconnected or retired callbacks cannot act. Changed role/phone facts reject
a captured Add request instead of granting a different phone behind stale text.
That source check is a standalone integrity adaptation.

Contact discovery persists through the existing link and host records.
[Native mapping](../evidence/voice-identification.md#administrator-phone-discovery),
[contact and saved-phone scenarios](../../tests/lua/scenarios/company_contacts.lua).

### Voice identification candidates

`hacker-elite:world.voice-identification` is a separate stateless behavior
requiring behaviors-v1 and voice-identification-v1. Its sole export is
`authenticate(name: string) -> nil`. Existing six-entry world.authentication
providers keep their contract and do not provide this entry.

[identifyVoice](../../src/game/world_authentication.h) validates a captured session
and resolves the requested canonical computer's owning company. It activates the
selected provider afresh for each query. The sample name is UTF-8, NUL-free and
at most 127 bytes; empty is allowed. Missing computers or company references
reject before activation. These bounds are standalone validation rules.

During authenticate, the provider can observe `administrator_known() -> boolean`
and `administrator_name() -> string`. The latter requires captured metadata.
These hosts are unavailable during module evaluation. The provider must emit
exactly one `grant(name: string, security: integer) -> nil` or `deny() -> nil`,
then return nil. Granted names are nonempty UTF-8, NUL-free and at most 127 bytes;
levels are 0..INT32_MAX. No account, credential, RNG, status-write or UI hosts are
provided. Errors and cancellation discard the candidate and omit private
provider/sample data from diagnostics. There is no default-provider fallback.

Default Lua rejects unknown administrator metadata. For known metadata it
compares the complete raw sample name with the company administrator and supplies
Admin/1 on equality, otherwise denies. It does not trim, fold case, sanitize
semicolons, resolve a Person or check that person's current status. Known-empty,
Unlisted and unresolved names retain their literal meaning. Replacements may
choose different outcomes, including explicit policy for unknown metadata.

The result is an owned child-identity candidate. It grants no live session access,
completes no parent requirement, emits no login/log/security event and changes no
world, clock, RNG, score or saved state. The C++ child below now binds this result
to playback and checked partial identity. The bank still requires password, voice
and cypher children; Desktop now wires their live returns. Recording, sample-file
transfer and playback are implemented by the [analyser](file-tools.md#voice-analyser-task-and-window).
[Native mapping](../evidence/voice-identification.md) and
[default/custom checks](../../tests/voice_identification.py).

### Voice child and playback publication

The [game entry](runtime.md#game-entry) selects
[`hacker-elite:remote-voice`](../../packs/hacker-elite/src/ui/screens/remote_voice.lua)
for `<site>.voice`. It requests no data, maps the form's control actions and
reports `none` to the tutorial. The type-27 challenge form chooses the
headings, background, waveform layout and colors, sentence and reveal pace,
both Access captions and their artwork. The [adapter](../../src/app/voice_analysis_page.cpp)
supplies samples to the canvas and validates playback and returns.

- `open()` returns a nonempty state of at most 256 bytes.
  `compose(state, address, initial, count, selected, changed, site, name)`
  receives no rows or selection. The site is `bank`, `mainframe`,
  `lan-main-server` or `computer`. The name is the company, or the computer
  name for the last case. Declare the waveform with `gradient`, `sample_plot`
  and, for a zero line at the bottom edge, `plot_baseline(0)`. Include one
  [indicator](runtime.md#view-execution). Return `"form"`.
- `handle(state, action, running, phase)` receives `awaiting`, `playing`,
  `denied` or `granted`. Only the granted phase accepts `command("access", "")`.
  The default view has no Return shortcut. A replacement may change the
  action or artwork. It never receives the recorded name or selects a match.
- The selected [playback presentation view](../../packs/hacker-elite/src/ui/screens/voice_analysis_indicator.lua)
  receives `handle(phase, event, previous)`. The event is `attach`, `reload`,
  `start` or `finish`. The previous waveform profile is empty on attachment.
  The view returns `"on"` or `"off"` for the indicator and can call
  `host.waveform(profile)` once to select `awaiting`, `playing`, `denied`
  or `granted` for subsequent sampling. If omitted, the profile follows the
  checked phase, including with older indicator views. The bundled view
  explicitly uses that mapping and selects `"on"` on grant. Display and
  waveform choices carry no proof for Access.
- [F5](runtime.md#development-reload) reconstructs the form using elapsed
  time since entry. It keeps the current waveform samples, playback deadline
  and result, and selects the profile for future samples. A successful
  reload retires old callbacks, prepared playback changes and
  pending returns. A match transfers to a fresh proof without another
  identification query. A failed reload retains the working controls.

The analyser window resolves the current child for each Start or Finish action.
It retains no starting page. Finish can reach a newly created child that did
not observe Start. A missing current child changes only the analyser.

Start marks the current child as playing and retires its preceding result.
Finish invokes the selected identity query once against the current computer and
prepares its granted or denied result. Lua selects the indicator and waveform
profile during preparation. The analyser phase, child result, presentation
and audio request publish only after both views are current. A deferred Finish also compares
the complete world captured for that query. Failed text/resource preparation,
retired/replaced controls, replay and same-route reconnection cannot publish an
old result. Provider failure has no fallback; the shared task registry retires a
failed analyser without publishing a child result.

Comparison success does not publish session identity. Access requests only arise
from a granted child. `GameSession::prepareVoiceReturn` retains that checked result
for destination-preflight retries without repeating the identity query. The result's weak
page proof includes a separate per-playback lifetime, so replay invalidates a
pending return even when all controls still exist. `prepareHighSecurityReturn`
captures only the voice requirement and selected Monitor trace requests. Checked
publication supplies partial identity. It cannot authorize Logs, satisfy
password or cypher, reset requirements or increment the high-security score. It generates
no Login or Password event. Final parent aggregation remains a separate operation.

All child state and identity are transient. Requirement levels use the existing
save format. The `remote.voice.*` catalog owns the fallback title, subtitle,
instructions, sentence, starting space and access captions. Both indicator
states and the complete sentence are prepared before attachment.
The default view reveals one grapheme every 50 ms. Waveform
initialization and strictly overdue 75 ms samples use separate presentation RNG.

The [synthetic analyser check](../../tests/voice_analyser.py) exercises the real
child/window together, current-page replacement, default/custom identity and
catalogs, audio and text failures, replay/stale-world rejection, retryable parent
preparation, partial access, same-route epochs and retired callbacks. It captures
default/custom child images without retail fixtures. The
[Lua scenario](../../tests/lua/scenarios/voice.lua) drives bank, mainframe and
LAN playback. It checks a remapped Access action, rollback during playback and
after a match, and retention across LAN hops. Native raster, physical-input
and audible parity remain unverified.

### Bank administration and computer Logs

Desktop routes public bank Administration to the [challenge list](software.md#high-security-challenge-view) with captured
requirements. The bank must belong to the canonical financial cohort or the
initialized Player-bank role and have known requirements. Unknown setup stays
unavailable. Known arrays, including custom order/subsets and known-empty lists,
retain their meaning. The default remains password, voice, cypher, each at 10.
Rows route by kind; customer UserID is a separate public-menu destination.

PasswordScreenPage uses the bank's raw challenge and a weak live-page proof.
Both raw Password Breaker targeting and `preparePasswordAuthentication` require
that proof for bank use. Wrong owners, closed/replaced controls and same-route
reconnection reject. Raw difficulty has no account multiplier. Automatic caption
acceptance prepares its Password access log and partial identity, then parent
review captures only the password row. The source field remains registered until
the parent view, log, selected trace requests and partial identity can publish
together. InterNIC keeps its independent password-only full grant.

Voice entry installs VoiceAnalysisPage; analyser Start/Finish resolves that
current child on each action. Access returns its retained selected voice result.
Cypher entry uses the shared grid, installed Decypher and checked cell proof.
Each return uses the selected high-security review and preserves the other rows.
Default Monitor trace admission runs for every retained non-10 row, as in native
parent creation. Child identities cannot authorize host operations.

Proceed uses the selected aggregate/reset result. Destination text/resources and
permissions are prepared before commit. Success publishes the reset rows, one
known high-security-count increment and bank-administration authority together;
failure retains the parent and its prior world/access state. An incomplete
default result supplies no new grant, reset or count. Public-menu reentry does
not identify a returned child from the retained principal alone.

Bank-administration authority is a transient C++ entry scope, independent of the
principal's name and level. Only successful bank parent aggregation creates it.
The selected permission query still owns thresholds and denials. Default Lua now
permits logs.read/host.admin at level <=10 on Player-bank and canonical TYPE-8
computers. GameSession requires bank-administration scope for those host operations
even if a custom rule would permit a numeric customer principal. Customer account
and statement permissions keep their existing full account scope and never
capture an administrator row. This scope preserves the native three-child UI gate
for direct session operations; it is not a new Lua host or saved field.

The native administration menu exposes View All Accounts/17, View access logs/18
and Done/0. Computer Logs uses the ordinary selected ReadLogs and scoped Log
Deleter mechanisms. Close/Escape returns to administration without authentication
or score changes. Done returns to the public bank menu. View All Accounts
requires the separate bank Records permission described below.
Current-account statements use a separate log bank.

The [synthetic default/custom journey](../../tests/bank_administration.py) uses
normal installed tools, memory-row targeting, live password/voice/cypher pages,
version-4 bank-log deletion and final administration/Logs navigation. It checks
selected row order and voice level, denial, destination failure, stale password
proofs, customer isolation, reset reentry and fresh-process continuation from a
saved partial parent. English bank administration captions use the `remote.bank` and
`public-service.bank.admin` catalogs.
Synthetic captures do not establish native raster, physical-input or audible parity.

Bank administration separately permits records.read at security <=10 in the
default provider. C++ requires its complete administration scope for bank Records,
host Logs and AdministerHost. Customer identity cannot supply these operations.
The [bank record contract](records.md#bank-administration-records) owns View All
Accounts and Commit policy, presentation and publication.

### Customer bank account authority

The operation vocabulary includes `bank.account.read`, `bank.account.manage`
and `bank.statement.read`, using the permission query above.
Default Lua permits each at security <=10 on the PlayerBank role and on otherwise unassigned canonical TYPE-8
computers. Manage controls management-menu navigation independently of account
reads and statement reads. Other bank operations remain unsupported. Stored
customer Names/passwords use the canonical account/credential queries and each
bank's login difficulty. Creation uses numeric Names; retained Names may differ
from Account Number and repeat. Human owner text authenticates only when it is
the stored login Name. A replacement may change the permission threshold or deny it.

[GameSession::remoteBankAccount](../../src/game/game_session.cpp) queries that selected
permission under a current full remote principal. It then requires a declared
canonical financial bank at the connected endpoint, sanitizes semicolons in the
principal's Name to periods, and finds the first exact Name match. It resolves
that record's Account Number as a canonical signed-32 decimal
key in that bank. TYPE alone, a remembered code, a public connection, an unpublished
login or a custom principal without a matching account record supplies no account.
Unknown/empty financial domains return no result, without an implicit player-account
fallback. Partial, stale, disconnected or retired authentication supplies no result.
Permission errors retire the grant and propagate a sanitized failure without fallback.
The account lookup is independent of the accepted password row. With duplicate
Names it can resolve a different record; it does not cache the authentication
record ID or require Name to equal Account Number. This preserves the recovered
[native queries](../evidence/bank-records.md#name-rewrite-and-standalone-prerequisites).
Bank authority captures the complete ordered RecordBank: external changes to an
account number or a Name-only row also retire the grant. Checked record mutations
must publish rebuilt authentication facts with their candidate.

The returned RemoteBankAccount owns a reference, raw human owner/company and current
signed balance/loan values. It is a read snapshot, not an access token. Controllers
must keep their page/session/access lifetime and requery for later polls. Subsequent
queries see current values; existing returned strings/numbers do not alias mutable
world storage. Equal account numbers at different banks remain distinct. A current
account tag reads SessionAccount; it never duplicates or selects a second money
owner. This query changes no Finance selection, account, RNG, route, log or save.
The selected bank.loan-terms query remains the APR authority for the observed loan.

### Customer bank statement authority

[GameSession::remoteBankStatement](../../src/game/game_session.cpp) uses the same
canonical account lookup under the independent `bank.statement.read` permission.
Read Account or Manage permission alone grants no statement access. Lua owns the
default security <=10 decision; replacements may deny it or allow a higher level.
The query requires the current full principal and connection/credential scope,
with no fallback to Finance's account or a remembered password.

RemoteBankStatement owns the exact bank/account reference, raw company name and
a variant of `AccessLogBank` or `SessionAccountLogBank`. Both preserve sparse
visible/original pairs, original-only slots and null versus allocated-empty
fields. The current account can hold both raw receipts and catalog recipes.
A prepared empty bank returns an empty value. Unavailable financial data or
authority returns no snapshot.

Snapshots are observations, not access grants or editing targets. Controllers
must retain their own page/access lifetime and requery for later observations.
Queries consume no RNG and change no account, log, route, Finance selection or
saved file. Permission errors retire authority and propagate a sanitized failure.
[Tool targeting](logs.md#live-log-tools) requires a separate checked operation.
[Native binding](../evidence/financial-missions.md#account-statement-binding-and-presentation)
and the [access check](../../tests/financial_access.py) cover this boundary.

### Customer bank pages

The [public menu](#public-service-menus) opens the [UserID form](#remote-userid-form)
with subtitle `hacker-elite:public-service.bank.userid.subtitle`. The password
task can target the stored customer Name using selected credentials, work and
security rules. Discovering a password supplies no grant.

Login, account creation and Finance dialling all request `bank.customer-menu`.
The [game entry](runtime.md#game-entry) selects the
[customer menu](../../packs/hacker-elite/src/ui/screens/bank_menu.lua)
(`hacker-elite:bank-menu`), forwards control actions, leaves keys unbound and
reports `other` to the tutorial. A replacement entry can map keys to actions
under the same permissions.

The [form](runtime.md#sheets-and-forms) takes five extra arguments.
`bank` is the formatted host owner. `customer` distinguishes authenticated
access from the legacy Finance route. `manage`, `account` and `statement`
carry the three selected permissions. Login preflights the menu before
publishing authentication.

`handle(state, action, customer, manage, account, statement)` can call
`host.command("navigate", operation)` for a registered destination. The
entry registers each destination with `host.adapter(name)`. The available
adapters and default operations are `bank.account-overview`,
`bank.statement.read`, `bank.payment` and `bank.public-menu`. A pack can
register another operation with one of those adapters. The default menu
uses the default operations and sends an empty argument for `unavailable`.
Older views can still send `account`, `statement`, `transfer` or `done`
with an empty argument or the corresponding default operation.

The [shared form host](../../src/app/desktop.cpp) checks each command against
the prepared permissions, the requested operation and the live grant. Manage
gates the whole menu. Account and Statement also require their respective
read permissions. A denied row has dimmed text and icon with no action. Loans gives unavailable feedback. The
legacy route opens only Account and gives the same feedback for other rows.
F5 preserves the grant, permissions and elapsed slide time. Reload rejects
a missing or changed adapter for an open destination alias. The last accepted
provider is used again when a child page closes.

The [navigation policy](../../packs/hacker-elite/src/app/bank_navigation.lua)
receives `handle(source, action, customer, ...)` after the host checks the
view command and active bank scope. Sources are `menu`, `account`, `payment`
and `statement`. The trailing arguments name the available destinations. An
authenticated menu can offer `account`, `statement`, `transfer` and `done`
under the permissions above. The legacy Finance menu offers `account`.
Child pages offer `menu` and the overview can also offer the requested
`borrow` or `repay` after its own validation.

The policy returns an offered destination or an empty string to show the
unavailable notice. The default follows the requested action when offered.
The original view operation is retained for the requested destination.
A redirect uses the destination's default operation. The host validates the
selection and checks the bank scope again before preparing publication.

The menu and [account overview](banking.md#account-overview) capture the session
revision, connection endpoint, access epoch and full principal for customer access.
Each poll rechecks the authenticated account reference. Closing Account returns
to management. Done returns to the public menu on the same connection,
preserving authentication. Disconnect/reconnect retires that authority. View
preparation failure retains the source page; a provider failure still retires its
authority according to the authentication contract. No customer navigation selects
or changes Finance's current account.

For known Player references, Finance dial completion prepares the connection and
customer scope together. It reads Name/Security from the first canonical record
matching the retained Account Number and queries the selected account-read,
statement-read and manage permissions. It does not query a password or emit a
Login event. Publication validates the captured world and connection before
installing the grant; errors publish neither connection nor identity, and denied
permissions stay denied. Denied connection admission uses the existing
offline/private failure screen with no customer scope. This grant supplies no bank-administration
proof. Customer reads still resolve the first matching Name, including duplicate
owner names projected by Records. Later Finance selection preserves the scope
and any open page's resolved reference. Unknown legacy financial histories keep
the explicit current-account overview adapter.

View Statement opens the [shared Logs view](logs.md#remote-computer-logs)
with the captured account reference, canonical bank company and
`remote.logs.statement.subtitle`. Visible catalog recipes resolve to the
description used by the From template. Transfer rows omit data3 receiver names.
Browsing and F5 preserve the account and its log bank.

Close/Escape returns to the same authenticated customer menu. Updates requery the
captured bank/account under live authority, and compound world changes preflight
their new rows before publication. Failed entry keeps the source menu and world;
retired callbacks cannot act after a connection/grant changes. The Finance
shortcut supplies canonical authority only through the checked dial completion
above; its legacy overview adapter does not supply statement access.

Known financial worlds restore disconnected without grants or tasks. Reauthentication
and inspection do not rewrite profiles or regenerate saved financial facts.
Transfers use the [checked financial path](financial-world.md#player-bank-transfer-attempts).
Loans and account creation/closure remain unsupported. Bank administration uses
its separate challenge proof above. Computer login logs use the separate
[access-log rule](logs.md#computer-access-log-storage). [Evidence](../evidence/financial-missions.md#customer-account-access)
records native destinations, thresholds, binding and lifetime; the
[customer UI check](../../tests/financial_customer.py) covers supported default/custom
flows and failure preservation on the local macOS host.

### Password-only authority

The password export receives the complete UTF-8/NUL-free entered caption, bounded
by 65,536 bytes. Only this phase may call password_known() and password_code().
The first distinguishes unknown from known-empty challenge facts; the second
returns the captured secret or rejects unknown metadata. Account/credential and
cypher hosts are unavailable. Default Lua compares exact bytes without account
lookup, truncation or semicolon substitution and emits Admin/1 only on equality.
Every call must emit one grant/deny and return nil. Invalid outcomes, errors and
cancellation retire the owner, suppress private payloads and never fall back.
A custom provider may select another condition, identity or level. Secret and
signed-difficulty edits invalidate captured authority just like account edits.

`GameSession::preparePasswordAuthentication` uses the canonical initialized
role for standalone InterNIC, Introversion and Protovision challenges. The two
fixed sites require live password field proof. Protected passwords use their own bank or LAN
child proof and retain the access scope of that child. The connection and
captured challenge must still be current when the rule runs.

Accepted preparation captures a separate selected access-log password event and
the current authentication/security epochs. Commit rechecks complete world,
connection, registration, authority and cancellation before publishing the log and
grant together. Discarded, failed, stale, consumed or competing preparations
publish neither. This path never evaluates UserID Login, SystemsChanged, Monitor
or a world tick. Default trace/monitor state, RNG, date, score and schedules remain
unchanged. InterNIC host.admin and logs.read use the native menu threshold 10;
other operations deny. The default Admin/1 grant satisfies both. Restoring a save
restores evidence and secrets, never a live grant. The current selection owns
subsequent authentication.

The [Password landing policy](../../packs/hacker-elite/src/app/password_landing.lua)
receives `handle(site, scope, ...)` after a successful password check.
The remaining arguments are the destination IDs offered for that scope.
The policy returns one offered ID or its supported form operation. It
receives no entered password or grant details. Password submission uses the
form’s accepted view selection for the landing and authentication cue. F5
reloads those policies for the next submission.

| Grant scope | Default destination | Other offered destination |
| --- | --- | --- |
| `standalone` at InterNIC | `administration` through the [public form policy](#public-service-menus) | `internic.public-admin`, `logs.read` (legacy `logs`) |
| Other `standalone` | `administration` | |
| `topics` | `topic-index` | |
| `challenge` | `challenges` | |
| `lan-log-server` | `logs` | |
| `lan-node` | `resume-lan` | |

The host offers the short destination IDs to preserve existing policies.
Logs checks `logs.read` against the pending grant. The host prepares the
selected form before committing the grant, logs and
[login cue](#remote-userid-form). An unavailable destination keeps the password
form and session intact. [Native mapping](../evidence/password-administration.md),
[default/custom/publication/restart check](../../tests/password_authority.py).

### Criminal and cypher child authority

A present canonical criminal role reports computer_role as criminal, independently
of address, raw name, owner or TYPE. criminal_known observes its preparation
phase. Unknown and known-absent roles stay distinct; neither invents a role from
cypher metadata or a retail address. Role edits, cypher-difficulty edits and
challenge configuration/level edits invalidate captured authentication authority.
Default criminal permissions use records.read at level 10 and logs.read/host.admin
at level 1. Other operations deny. This corrects the generic TYPE-0 threshold
without changing academic/social permissions.

During cypher only, cypher_known() reports captured metadata presence and
cypher_difficulty() returns its nonnegative signed-32 value or rejects unknown
metadata. Account/credential hosts are unavailable. The cypher export receives
an integer count in 0..420 and must emit exactly one grant or denial. Default Lua
grants Admin/1 only with known metadata and zero unlocked cells. Custom rules may
choose another count condition, identity or level. Errors retire the owner with
no fallback; activation preserves typed VM-limit reasons while hiding arbitrary
provider error text.

[prepareHighSecurityFacts](../../src/game/high_security.h) initializes only missing
requirements on the present canonical criminal computer and captured banks,
through selected world.high-security. Bank identity comes from the financial
cohort or the initialized Player-bank role, not raw TYPE-8 metadata. Known-empty
and populated requirements skip activation, even under an erroring initializer.
Unknown/absent roles do not initialize a computer from its address or metadata.
The selected initializer also supplies missing bank cypher difficulty and retains
known values. Preparation returns one validated cohort candidate and preserves
record/log banks, score, time and RNG; a later target failure publishes none of
the earlier candidates. Normal opening prepares these facts before capturing
authentication. It does not activate criminal world generation or bank navigation.

[C++ cypher page tokens](../../src/game/cypher_target.h) bind the owning session,
revision, route, registration, access epoch and weak current presentation.
Closing the token or retiring/replacing the page invalidates pending results.
The presentation active predicate includes current visibility and the original
control registrations.
GameSession::prepareCypherAuthentication reads the real presentation count and
rechecks its lifetime and unchanged count at publication. Accepted identities
release the page proof, so the child identity can survive return to its parent.
No Lua host opens a page or sets a cell.

GameSession binds a protected account password to the actual live child entry.
prepareAuthentication's optional C++ passwordChild presentation must be active,
belong to the requesting GameSession and access epoch through belongsTo, and
report a Password challenge through HighSecurityPresentation::challenge.
The canonical computer must have a configured password requirement, and it must
not be a customer bank. RemoteComputerPage reports this challenge only for its
criminal or mainframe UserID input; welcome, menu and other account pages do not. Desktop
supplies that page for protected account entry. A protected non-bank account without the
page rejects, including a canonical criminal role or type-4 mainframe with missing configuration.

Customer bank UserID remains full account authentication when that host has
captured administrator requirements. It cannot be submitted as an administrator
password child. Selected account/operation permissions remain unchanged. A
customer login completes no parent requirement and cannot use bank host Logs,
even when its selected level would satisfy the menu's numeric threshold.
The initialized Player-bank role keeps this entry scope even when financial
history is unknown or known empty; credentials do not invent account data.
The separate bank PasswordScreen/voice/cypher parent supplies bank-administration
scope through the checked flow above.

The password candidate keeps a weak page proof. Publication rejects an expired,
retired, foreign, reconnected or retyped source, in addition to the existing
session/world/access guards. Accepted publication releases that proof, so a partial identity survives
the child page's retirement. Cypher identities retain their count/page proof
until the same publication boundary. These are C++ mechanism changes; the
six-entry world.authentication Lua contract is unchanged.
A child identity is observable through remoteIdentity. remotePrincipal supplies
full authority only, so record/mail/file helpers and both live/prepared
permitsRemote reject child access until final aggregation. These
identities do not update requirements or the high-security score. Cypher identity
publication emits no UserID Login event; parent review owns its trace requests.
Connection/session changes, modified metadata, closed views and cancellation
reject stale publication. Restore recreates no partial or full grant.

The C++ CypherGrid owns transient digit/lock animation and samples the accurate
presentation clock twice for an admitted cycle. Its UI random stream is separate
from saved gameplay RNG. The [Lua form](software.md#cypher-view) places the
grid without access to its cells. The grid has no serialized state. Native
navigation, draw order and timing are recorded in the
[cypher evidence](../evidence/criminal-authentication.md#grid-and-presentation).

The selected reset rule receives the criminal role, so relocated TYPE-0 criminal
computers rotate admin/readwrite/readonly with the same native password draws.
Reset publication preserves challenge levels and score, and invalidates exposed
account identities. Existing fixed-address reset compatibility remains unchanged.
[Checked parent/final publication](software.md#checked-high-security-publication) supplies
the final authority boundary. The [challenge view](software.md#high-security-challenge-view)
selects a child or requests Proceed. Desktop publishes checked transitions.

### Captured mainframe access

A canonical type-4 computer with known parent requirements opens directly on
the [challenge list](software.md#high-security-challenge-view). Opening
requires saved or generated requirements, even for a known computer type. The selected factory captures the native password
and voice requirements. Custom factories may change their order or provide a
known empty list. Known cypher children use the existing checked controller.

GameSession::prepareMainframeConnection composes the selected connection policy,
connection evidence and initial parent review in one private candidate. The
source is the preceding route computer. Default Lua rejects a private target
unless that computer has the same raw company name, and rejects offline targets.
For admitted entry, selected review retains each captured level and requests
Monitor traces in requirement order. Destination text/layout preflight precedes
one checked publication of route, logs, requirements, trace and RNG. Failed,
stale or cancelled preparation publishes none of these effects.

The UserID child uses actual account credentials and supplies partial identity
with Login effects. The voice child compares the sample with the target company's
captured administrator through world.voice-identification. Both return through
the shared selected parent review. Default Proceed requires all levels below
10, grants Valid at their maximum with a minimum of 1, resets requirements to 10
and increments known high-security count once. A failed menu preflight retains
the original parent, levels and score. Restore retains facts and recreates no grant.
A [scheduled credential reset](security.md#scheduled-security-resets) that
retires the current access returns the live route to the challenge screen.
If that screen is already open, Desktop rebuilds its controls for the new
access epoch. The reset preserves the saved challenge levels and score.
The player can complete the challenges with the rotated credential.

On final Proceed, the [high-security landing policy](../../packs/hacker-elite/src/app/high_security_landing.lua)
receives `handle(site, ...)` once the completed grant has been prepared.
It receives the site key and offered destination IDs without any credentials
or grant details. The default chooses `main-menu` for ordinary completed
challenges, `administration` for bank administration, and `resume-lan`
for a LAN authentication node. Mainframe and LAN Main Server can also choose
`files` when the pending grant permits `files.list`.

The host prepares the selected view before publishing the grant and reset
challenge levels. An incompatible selection, denied permission or failed
view retains the challenge screen and its current proof. The default
[Mainframe menu](#remote-computer-menus) opens File Server, Logs and Console
on native pages 4, 5 and 6. Each returns to page 3 with the last accepted
menu selection.

The default `world.authentication` provider allows `files.list` through level 3
and `logs.read` and `console.open` through level 1. It denies other operations.
C++ checks the full parent grant, current page and connection before dispatch.
Mainframe text uses `remote.mainframe.*` and the shared company title.

[Native evidence](../evidence/ordinary-missions.md#central-mainframe-access),
[login and recovery checks](../../tests/mainframe_access.py) and
[menu journeys](../../tests/lua/scenarios/mainframe_menu.lua) cover captured target access.
Generated mission birth/admission and a paid mainframe mission remain separate.

### Initialized authority and known absence

WorldAuthentication copies initialized_world and the independent criminal role
with its canonical computer/account snapshot, including cypher metadata and
high-security requirements/levels. Its initialized_known and computer_role hosts observe only captured
facts during authenticate/credential/permits/connection/cypher, never module load.
computer_type is now available during connection as well; account hosts and
outcome grants remain forbidden there. The target role comes from the selected
address, independently of raw name, display text or TYPE. Role/preparation edits
invalidate cached authority, accepted/pending grants, password scopes and security
observations. Checked flag/password publication replaces the canonical snapshot
while retaining the unchanged role authority. It does not duplicate credentials
or create a mutable role host.

Default Lua still reads the one canonical RecordBank for authentication and tool
credentials. Internal Services' uplink-internal role uses its service thresholds;
uplink-test retains test file/log/console thresholds even when TYPE is zero.
Other initialized roles do not inherit generic TYPE-0 record permissions. This
keeps the registered member at Security 5, the bank customer at 3 and the generated
Internal admin separate. Guest is not a record or remembered account. HasAccount
route observations revalidate saved codes through this same selected authority;
a bank credential string alone creates no grant.

WorldSecurity::describe receives InitializedSecurityFacts with canonical metadata.
Both description preparation and later flag/reset refreshes use the same captured
phase/role. The role is borrowed for that synchronous call, nonempty only with known
preparation and canonical facts, and bounded to 31 UTF-8/NUL-free bytes. Default
Lua emits canonical security when supplied. Otherwise known preparation returns
unavailable, suppressing all legacy fixed-address descriptions. Only an unknown
phase can use the existing read-only adapters. Trace/caught/RNG rules are unchanged.

Security reset snapshots now include initialized role strings and canonical bank
IDs. Default resets for the six fixed computers re-enable without rotating
admin/member/customer credentials, consuming password RNG or reporting lost-login. Changed flags,
derived descriptions/trace and authentication publish through the existing checked
transaction, preserving RecordBank addresses/IDs and valid grants. Selected custom
reset rules may distinguish roles and choose different outcomes through the same
hosts. Account, finance, files and scheduling retain their existing owners.

This records the MS8d3b2c1 core authority/publication integration. The subsequent
[opening and local tool integration](#initialized-opening-and-local-tool-routing)
activates these facts and routes the C++ pages. [Core native mapping and checks](../evidence/initialized-computers.md#ms8d3b2c1-core-initialized-authority)
remain distinct from full saved Desktop acceptance.

### Initialized opening and local tool routing

prepareSession now prepares initialized facts after ordinary company, population
and social preparation when supplied the application's world source. Creation
passes new_world=true; restoring a missing phase passes false, preserving unknown
historical Created fields. Known phases skip selected activation/resources. All
preparation remains a copied candidate; later failure writes nothing and does not
publish a partial opening. Tools without a world source may retain an unknown
phase. A selected empty initializer remains known-empty without default fallback.

C++ binds Internal Services/test/public controllers through saved roles. Internal
Services board, Contact, Help, software-market and gateway-catalogue domain guards
use that same service binding. Known absence suppresses fixed-address dispatch;
only unknown phases retain the old routing. Help button identities use the live
address. This binding chooses a controller, while selected authentication still
owns operation permissions. Physical gateway files/hardware and financial accounts
retain their separate owners.

GameSession::securityComputer observes a disconnected canonical local computer
only for the known gateway role at the sole localhost route, with live matching
authentication and security authority. It creates no remote connection. Checked
local disables use the existing canonical flag/description/authentication transaction
and the one-entry security evaluation context. Local results may change RNG or
next_update, but must leave remote trace/monitor state quiescent, with no caught
outcome and zero remaining time. Invalid local outcomes reject before publication;
they are not discarded or replaced by another rule. Default local action zero
leaves those fields and RNG unchanged. Default zero-system work reaches Success
through the same two admitted task phases and real C++ window.

[Evidence and checks](../evidence/initialized-computers.md#ms8d3b2c2-role-routing-local-tool-and-opening)
cover local default/custom work, real flags, built-in remote work, relocated Help
and missing/known opening. Supported default/custom Desktop continuation now
passes below, including public bank/InterNIC entry, full tool continuation and
remaining unknown/empty role UI outcomes.

### Initialized service UI acceptance

MS8d3b2c3a checks selected initialized metadata, real local/public/test/Internal
Proxy windows, canonical member/test login and password discovery, exposed versus
unexposed disconnect, repeated default/custom reset policy and fresh-process UI
continuation. The custom initializer changes raw metadata, password resource path
and initial test credentials. Its recurring reset changes test credentials with
session RNG, enables Internal systems, keeps disconnect a no-op and recurs every
four hours. These are deliberate custom outcomes through the public APIs.

Synthetic fixtures install tools and provide discovered relays. Internal work uses
forty actual map relays, normal game time and native budgets/trace semantics.
Fixed Internal/customer banks retain addresses, IDs and credentials. Fresh-process
checks compare the whole saved record and three recurring-boundary hashes,
including RNG and ordered events, while changed broken initialization stays inactive.
Continued UI work rejects stale selected credentials, discovers current ones and
retains canonical service permissions. Saved bytes/timestamps remain unchanged.

Bank Finance entry retains its canonical Go setup/cancel check. Public bank map
entry and InterNIC pages use the [entry controller](#public-company-bank-and-internic-entry).
MS8d3b2c3c now completes their actual tool/window, exposed/unexposed disconnect,
recurring reset and fresh-process paths. Bank titles display the Lua-owned raw
company name, and public callbacks remain live after Proxy flag publication.
Three complete recurring-record comparisons include both bank and Internal work.
An additional fresh process reselects a bank-only two-hour reset rule and checks
two recurring UI continuations, preserving saved initialization under an erroring
provider. Save bytes/timestamps remain unchanged.

The public-entry check separately saves/restores unknown and known-empty roles.
Known-empty preparation skips changed initialization/resources and suppresses old
public destinations. Unknown preparation without a world source retains read-only
compatibility; mutable tool work rejects with feedback and retirement. Supplying
the selected source prepares missing canonical facts without inventing historical
Created values. No VM/export/schema/catalog or save-body changes accompany these
acceptance extensions. [Earlier supported-target checks](../evidence/initialized-computers.md#ms8d3b2c3a-supported-initialized-ui-and-recurrence)
and [bank/InterNIC continuation](../evidence/initialized-computers.md#ms8d3b2c3c-bank-and-internic-continuation)
close the supported initialized-target gate. Other bank destinations remain
unavailable. InterNIC search uses the [public directory](#internic-directory).
Bank administration uses the separate
three-child flow above rather than the password-only InterNIC route.

### Fixed-site notices

The [service notice](#service-notice-view) shows the OCP monitoring notice,
Steve Jackson Games seizure notice and Uplink development credits for the
corresponding saved roles. The opening assigns these roles at birth.
[Restore can identify existing sites](world.md#fixed-services-during-session-opening)
in older sessions. See the [native entry mapping](../evidence/initialized-computers.md#remaining-fixed-site-screens).

### Service notice view

The [game entry](runtime.md#game-entry) resolves `service.notice` to a
[read-only form](../../packs/hacker-elite/src/ui/screens/service_notice.lua).
After the six standard [form arguments](runtime.md#sheets-and-forms),
`compose` receives `site` and `company`. It returns `"form"`.

| Site | Message source |
| --- | --- |
| `ocp-notice`, `sjgames-notice`, `uplink-credits` | [Catalog keys](../../packs/hacker-elite/src/ui/service_message.lua) under `hacker-elite:public-service.<site>.` |
| `access-terminal` | The same keys with the owning company formatted into the title. Only terminals supply a company name. |
| `closed-site` | `host.cell(0, field)` returns a text handle for the saved `title`, `subtitle` or `body`. |

The [welcome widget](../../packs/hacker-elite/src/ui/widgets/welcome.lua)
reveals the body over 2000 ms of UI time, including while paused. The default
view has no action button. Both Return keys map to `return` and leave the
page in place. Desktop rejects navigation commands from replacement notices.
F5 preserves elapsed reveal time. Failed reload keeps the existing controls.
A successful dial logs on the destination computer and grants no principal.

### Introversion notebook

Introversion is unlisted. IP Lookup accepts its known address and adds a saved
link. The [staff welcome](#public-welcome-view) leads to the shared password
field. The captured challenge has difficulty 30 in the default
opening. Manual input and raw Password Breaker work use the same field proof.
Acceptance prepares the Password access log and a full remote principal, then
publishes both with the preflighted [notebook menu](#service-topic-indexes).

The selected authentication rule permits `project.read` through security
level 10 by default. The six rows follow the recovered order. A denied result
leaves the rows disabled. Each enabled row opens an original English note and
returns to the menu by click or Return. The page and grant retire on disconnect.
See the [native entry mapping](../evidence/initialized-computers.md#remaining-fixed-site-screens).

### Protovision game server

Dialling the saved `protovision` role opens a standalone password field. The
default opening assigns the fixed challenge at difficulty −1. Password Breaker
can bind to the field but the default rule makes no cracking progress. Manual
acceptance publishes the password log with the [game-server menu](#service-topic-indexes). The selected
authentication rule permits `games.browse` through security level 1 by default.

The first row opens the [topic reader](#read-only-service-topics) with a
five-second briefing. Lua schedules the launcher caption over the following
second. The button accepts clicks from its first visible grapheme, even while
paused. Only the briefing can issue `host.command("exercise", button_id)`.
The adapter requires a revealed button with that ID in the current view.
Desktop rechecks the live `games.browse` grant before opening the exercise.
The second row shows the clue about the unlisted Introversion site without
displaying its address.

The [topic form selector](#service-topic-indexes) chooses the exercise operation
after those checks. The bundled `protovision.exercise` operation opens the
[signal grid](../../packs/hacker-elite/src/ui/screens/signal_exercise.lua).
The selected form needs a stationary `region` covering the full window so clicks cannot
reach the desktop. Lua lays out eight nodes. Each click starts an independent
1,200 ms [outline and cue](runtime.md#local-view-effects). Return leaves the
grid open. F5 preserves active effects and the grant. A rejected layout keeps
the previous controls. The only accepted command is `host.command("close", "")`.

Close evaluates the selected stateless `world.protovision-completion` rule.
The public export remains `finish(completed)`. Providers with
`protovision-completion-v2` receive false in the legacy parameter and use
`objective_completed(number) -> boolean` to check their own objective.
They can call `complete(number, headline, details)` once with qualified
catalog keys.
The base provider chooses objective 11 and publishes its article once.
Legacy providers receive the completion flag for objective 11 as the
`finish(completed)` argument and use `complete(headline, details)`.
C++ preflights the save payload and destination, then publishes the article,
objective completion and normal disconnect together. A repeated
close still disconnects and keeps the existing article. A failed or stale
candidate leaves the connection and progress intact. [Native entry and close
mapping](../evidence/initialized-computers.md#remaining-fixed-site-screens).

### Closed campaign site

A [campaign scene](sessions.md#closing-the-inquiry-home) can replace an
Agent's home with one public notice at the same address. The
[service notice](#service-notice-view) uses the saved title, subtitle and body.
An open connection keeps its route while the old password authority and
remote controls retire. A later dial opens the notice directly. The
notice has no menu action. The map's normal disconnect stays available.

### Plot personal computer

A type-16 computer with the saved `plot-personal` layout opens a standalone
password field. The password and difficulty come from its captured challenge.
Manual entry and Password Breaker require the current field and connection.
An accepted password records the normal access log and opens the
[personal menu](#service-topic-indexes).

The selected authentication rule admits `personal.browse` and `files.list`
through security level 10 by default. The menu lists Files, then Mail settings.
Files opens the computer's saved bank in the shared Files page.
[Mail Settings](../../packs/hacker-elite/src/ui/screens/personal_mail.lua)
opens the [pending queue](sessions.md#personal-computer-mail) through
`plot-personal.topic.mail`. The [form](runtime.md#sheets-and-forms) receives
the owner after the standard arguments. The list exposes the current visit's
rows. The reader sets `selected` and exposes only the open message.
Use `host.value(i, field, 0)` for the string ID (`id`) or `recipient` and
`host.cell(i, field)` for the saved `subject` or the reader's `body`.

`handle(state, action, running, reading, first, capacity, last)` receives the
[measured text window](runtime.md#sheets-and-forms). In the list, `view` and
`cancel` require a pending ID from this visit. The reader accepts `line`
with a zero-based first line in range. Back sends `back` in the reader and
`menu` in the list, both with an empty argument. Either Return key performs
the same action while running.

The [Mail Settings action policy](../../packs/hacker-elite/src/app/personal_mail_actions.lua)
receives `handle(reading, action, argument)` from the accepted view pack. It
calls one of `host.view(id)`, `host.cancel(id)`, `host.parent()` or
`host.scroll(first)` and returns nil. IDs and line offsets are strings. The
host checks visit membership and queue status for view and cancel, and the
current text window for scroll. It applies the staged choice only after the
policy returns successfully with one operation. Cancellation still uses the
checked session publication path.

F5 keeps the visit's IDs and clamps the first line to the new layout.
When a staged delivery removes rows from the visit, the
[delivery policy](../../packs/hacker-elite/src/app/personal_mail_delivery.lua)
receives `handle(removed, reading, reader_pending)` from the accepted view
pack. It may return `list` to rebuild the list or `keep-reader` while the
open message survives. The default keeps a surviving reader and rebuilds
the list after delivery of the open message. A failed choice or layout keeps
both the previous view and the staged delivery uncommitted. The host owns
the visit's row IDs and publishes the view with the prepared world update.

New rows and remaining copies appear on the next visit. Closing the list
keeps the authenticated menu. Disconnect retires the grant.

Body 96 saves the layout on the existing computer. It requires a type-16
computer, a standalone challenge, and a file bank. A
[selected scene](sessions.md#opening-campaign-state) can install or rotate the
challenge during play. The UI journey covers staged installation, preservation
of an existing bank, Files and Mail Settings after authentication, cancellation,
delivery while viewing a message, and queued rows appearing on reopening.
It also checks grant retirement on password rotation.
[Native mail callbacks](../evidence/ordinary-missions.md#campaign-personal-mail)

### Andromeda bulletin

Dialling the saved Andromeda Access Terminal opens a
[public welcome](#public-welcome-view). The
[shared service adapter](../../src/app/public_service_page.cpp) verifies
the ARC-affiliated, untargetable type-0 computer using its saved identity.
The [Lua form selector](#service-topic-indexes) chooses the welcome, index and
announcements. The default index lists Charter, Directory and Support network
in that order. Each announcement returns to the index by click or Return.
The welcome and announcements use the shared two-second caption reveal.

The connection uses normal access logging. The index and announcements need
no login and publish no gameplay changes. Reconnecting starts at the welcome.
The English catalog owns the original captions under `public-service.andromeda`.
[Native constructor and pages](../evidence/ordinary-missions.md#plot-company-opening)

### Stock market quotes

Desktop routes the saved `stock-market` role to its public welcome. The Lua
welcome selects the public menu, and the Lua menu's Information row selects
the welcome. It explains guest browsing and registered trading. The round trip
keeps the same connection and accounts, with no sign-in.

The canonical computer owns its accounts and login difficulty. The selected
`world.authentication` rule evaluates `stocks.browse` at the authenticated menu
and again at quote entry. The default rule admits market security levels 0
through 10. A replacement can deny the operation without changing login.

The [game entry](runtime.md#game-entry) selects the
[stock-market view](../../packs/hacker-elite/src/ui/screens/stock_market.lua)
for `stock-market.quotes`. It forwards control actions and reports `other` to
the tutorial. On the list the editor keeps typing private and Return activates
the configured filter control. On detail the entry also receives key presses.
The default entry ignores these keys.

[StockMarketPage](../../src/app/stock_market_page.cpp) snapshots company identities
and names in saved insertion order. The
[Lua quote selection](../../packs/hacker-elite/src/ui/screens/stock_quote_selection.lua)
rebuilds the name-tree preorder and keeps names of types 1 through 3 that
match a case-insensitive ASCII substring. The list displays fourteen rows per
page, the current saved quote and the percentage change from the preceding
month. The display uses signed 32-bit subtraction and division truncated
toward zero. The detail page captures the twelve quotes on entry. It shows
the latest saved month first and labels wrapped months with the previous
year. The chart uses the same snapshot for guests and traders and plots the
oldest month on the left. Its vertical scale starts at 0–150 credits and
extends when a captured quote falls outside that range. Back returns to the
same filtered page. The connection and principal scope the page.
Prices, money and RNG are unchanged by browsing. The English catalog uses
`public-service.stock-market.*`, `remote.stock-market.*` and `stock-market.*`.
[Native evidence](../evidence/initialized-computers.md#stock-market-browsing)
[Guest and chart checks](../../tests/lua/scenarios/stock_market.lua).

The `hacker-elite:stock-market` form receives
`detail, offset, trading` after the standard composition arguments. In detail
it also receives the captured year and zero-based month (−1 if unavailable).
Indices start at zero.

- On the list, bind the `filter` editor and call `host.search(firstType, lastType)`
  once with an inclusive range within 1–3. It returns the match count from
  `hacker-elite:stock-quote-selection`. Its `select(count, firstType, lastType,
  filter) -> nil` export receives the submitted filter. It can read
  `name(index)`, `company_type(index)` and `name_compare(left, right)` by
  one-based captured index. `include(index)` appends a match in display order.
  The host rejects repeated indices, indices outside the snapshot and entries
  outside the requested type range. The editor draft stays separate until submission.
- `host.company(index)` returns the display name. Detail uses index zero for
  the selected company. `host.fact(index, field)` reads live `month` (−1 if
  absent) and `price`. Only traders can read `shares` and `paid`.
  `host.price(index, month)` reads the quote series, frozen on detail entry.
- `handle(state, action, detail, offset, count, trading)` can request `filter`,
  `page` with an offset, `inspect` with a displayed match index, `list` to
  return from detail, `menu` to leave, or `buy` and `sell` on an authorized detail.
  Filter submits the draft. Filter and List accept a zero-based list offset
  as a decimal string. Zero opens the first page, including an empty result.
  Other offsets must identify a row in the resulting list. An empty argument
  starts Filter at zero or keeps the prior position on List. The default view
  starts a submitted search at zero and retains the prior position on Back.
  An invalid position keeps the current controls, filter and draft.
- F5 retains the applied filter, draft, page, selection and captured history.
  Reload and quote refresh only compose the view. A trade prepares and draws
  the proposed position before committing money, holdings and notifications.
  A failed draw keeps the existing controls and discards the proposal.

### Stock market holdings and trades

The selected `stocks.trade` permission controls position display and the Buy
and Sell actions. The default admits market security levels 0 through 9.
The quote list shows the number held. The detail page shows quantity, total
paid, current value and profit alongside the saved price history.

The stateless `hacker-elite:world.stock-market-trade` rule exports
`trade(buy: boolean, shares, paid, quote: integer) -> string`. It accepts
signed 32-bit quantities, totals and current prices. Its hosts are
`balance() -> integer` for the selected linked-account total,
`retained_cost(paid, delta, shares: integer) -> integer` for the binary80
proration with positive original shares, and
`settle(shares, paid, amount: integer) -> nil` for one signed 32-bit
position and selected-account change. `executed` requires one settlement.
`insufficient-funds` and `no-shares` leave holdings, money and receipts intact.

The default trades ten shares. A buy checks the linked balance and adds
cost using signed 32-bit wrapping. A sale with positive holdings credits the
current quote and prorates total paid with truncation toward zero. The
final sale retains a zero entry. The [balance-change owner](financial-world.md#selected-player-balance-changes)
publishes the receipt and any overdraft fine together with the holding,
after checking session and permission freshness. The
[save format](sessions.md#saves-and-compatibility) retains all positions.
[Native trading](../evidence/initialized-computers.md#stock-market-administration-and-trading)
[Default and replacement trade checks](../../tests/lua/scenarios/stock_market.lua).

### Stock market administration

The [game entry](runtime.md#game-entry) opens `stock-market.menu` after
login or registration and `stock-market.admin` under the selected
`host.admin` permission. The default provider admits security levels 0
and 1. Administration opens under the current UserID grant. Its Logs
entry requires `logs.read` and rechecks `host.admin` when opened.
Logs reads the connected market computer's canonical bank. Closing Logs
returns to Administration while `host.admin` still permits it. Back
returns to the signed-in market menu. The two routes keep independent
F5 selections. Returning from Quotes or Logs restores the respective menu.
[Native route](../evidence/initialized-computers.md#stock-market-administration-and-trading)
[Default and replacement checks](../../tests/lua/scenarios/stock_market_menu.lua).

### Account registration view

The public menu selects `bank.registration` or `stock-market.registration`.
Older menus can still return `open-account` or `register`, respectively.
The [game entry](runtime.md#game-entry) maps both operations to the
[registration screen](../../packs/hacker-elite/src/ui/screens/account_registration.lua)
(`hacker-elite:account-registration`). The edit and confirmation operations
share the accepted view selection, including F5, and report `other` to the tutorial.

While editing, the entry receives only control actions. Return activates the
configured submit control. On confirmation the entry maps Return and Keypad
Enter to `return` and forwards button actions unchanged.

`compose` receives two extra arguments after the standard form arguments.
`confirmed` distinguishes the acknowledgment from the entry form and
`service` is `bank` or `stock`. The [editors](runtime.md#editable-forms) are
`name`, `password` and `confirm`. The last two are private. Use `rejected`
for feedback when the selected rule declines.

`handle(state, action, confirmed, service)` issues a command. The
[registration navigation policy](../../packs/hacker-elite/src/app/account_registration_navigation.lua)
selects the destination for `cancel` and `continue` using
`handle(service, phase, requested, ...)`. The service is `bank` or
`stock-market` and the phase is `editing` or `confirmed`. The remaining
arguments list the available destinations. Return an offered destination or
an empty string to keep the form open. Editing offers the public menu.
Confirmation also offers the authenticated menu. The host checks both the
form's requested operation, if supplied, and the policy's choice.

| Command | Bank | Stock Market |
| --- | --- | --- |
| `submit` | `bank.registration-confirmation` | `stock-market.registration-confirmation` |
| `cancel` | `bank.public-menu` | `stock-market.public-menu` |
| `continue` | `bank.customer-menu` | `stock-market.menu` |

The table shows the default destinations. Forms may omit cancel and continue
arguments to let the policy choose. For legacy submission with an empty
argument, the current form also renders the acknowledgment. The [shared form host](../../src/app/view_form.cpp)
keeps entered text out of view calls. On submission the selected
[bank opening](financial-world.md#opening-an-additional-bank-account) or
[market registration](#stock-market-registration) rule receives the fields.
The [Desktop transaction](../../src/app/desktop.cpp) prepares the confirmation
before publishing the account and grant. A rejected layout leaves the original
form usable for retry. F5 on an acknowledgment keeps the grant without running
registration again.

### Stock market registration

The public market menu offers an editable Name and two password fields.
Cancel returns to the public menu. The stock market's selected
`hacker-elite:world.stock-market-registration` behavior has no
state schema. Its `register(name, password, confirmation: string) -> boolean`
export accepts three UTF-8 strings with no NUL and at most 65,536 bytes each.
The following hosts are available during `register`:

| Host | Contract |
| --- | --- |
| `utf8_prefix(value: string, bytes: integer) -> string` | Return a prefix ending on a UTF-8 boundary within the requested byte count. |
| `accept(name: string, password: string, security: integer) -> nil` | Stage one credential and matching grant. Each string is at most 32 bytes and security is in 0..INT32_MAX. |

A true result requires one accepted account. A false result leaves the
form open with its fields intact. The default compares the full passwords
before taking the 32-byte prefixes and emits security 3 on a match.
Both empty fields and duplicate Names are valid market records. The
initial editable name uses the English catalog's "New market user" value.

GameSession validates the current public connection and prepares the record
append, remembered market link and associated access code on a candidate.
Desktop preflights the confirmation page before the transaction publishes
the record, link, code and immediate grant. Continue opens the authenticated
menu. The save stores the canonical credentials, link and code. Reopening
requires UserID sign-in.
[Native registration](../evidence/initialized-computers.md#stock-market-registration)
[Registration and restore checks](../../tests/lua/scenarios/registration.lua).

### Bank customer UserID difficulty

The initialized Player bank uses customer login difficulty 100. GeneratePublicBankServer 0x08157500 sets customer UserIDScreen 2 to that value,
separately from its generated admin PasswordScreen 13 at difficulty 300. This is
Lua initial metadata in world.initialized-computers. C++ observes it through the
same canonical credential query; it adds no difficulty override or fallback.

Known preparation and already canonical computers remain unchanged. Older saved
zero values, custom values, records/IDs, credentials, systems, RNG and schedules
are preserved. Missing banks receive 100; custom initializers can choose another
value through the initializer.
[Native evidence and checks](../evidence/initialized-computers.md#bank-customer-userid-correction).

### Public company, bank and InterNIC entry

Desktop selects banks by canonical financial declaration or initialized role,
and InterNIC by initialized role. Fixed-address compatibility applies only
when preparation is unknown. A type-1 computer with a known owning company
uses the ordinary welcome after those checks. Selected `world.authentication`
connection admission still applies. Entry creates no Guest record, authentication
grant or financial identity.

### Public welcome view

The [game entry](runtime.md#game-entry) selects the
[public welcome](../../packs/hacker-elite/src/ui/screens/public_welcome.lua)
by site and maps both Return keys to `return`. The [form](runtime.md#sheets-and-forms)
receives three extra arguments, `site`, `company` and `server`. For `company`,
the last two values are the raw company and computer names. The view formats
`public-service.company.title` and `public-service.company.welcome.body`
with the corresponding named arguments. Other sites receive empty names and
use fixed catalog messages.

| Site | Allowed command | Button bounds (x, y, width, height) |
| --- | --- | --- |
| `company` | `company.contacts` (legacy `contacts`) | 300, 370, 40, 20 |
| `internic` | `menu` | 300, 370, 40, 20 |
| `stock-market` | `stock-market.public-menu` (legacy `menu`) | 300, 370, 40, 20 |
| [`introversion`](#introversion-notebook) | `introversion.password` (legacy `password`) | 288, 365, 134, 27 |
| [`andromeda`](#andromeda-bulletin) | `menu` | 288, 365, 134, 27 |

The [shared welcome widget](../../packs/hacker-elite/src/ui/widgets/welcome.lua)
reveals the body over two seconds of UI time, including while paused.
Introversion and Andromeda use measured text. `handle(state, action, running, site)`
accepts `ok` immediately and `return` while running. The adapter requires an
empty argument and checks the command against the current site before calling
the [shared navigation policy](#public-service-menus). InterNIC passes
`internic.public-menu` to that policy even when the view sends `menu`.
Navigation from a welcome preserves the existing grant. F5 preserves elapsed
reveal time. A failed reload or destination setup keeps the connected
welcome and its controls.

Invalid welcome text leaves Links and the disconnected world intact. The
[native mapping](../evidence/voice-identification.md#ordinary-company-public-entry)
records the contact page's absent return destination.

### Service topic indexes

The [topic definitions](../../packs/hacker-elite/src/app/service_topics.lua)
supply row order and register the [index](../../packs/hacker-elite/src/ui/screens/topic_index.lua)
and [reader](#read-only-service-topics) with the [entry](runtime.md#game-entry).
The `<site>.topic-index` [form](runtime.md#sheets-and-forms) receives
`site`, `owner` and `enabled`. Only the personal computer passes an owner
for the catalog title. The default view uses measured text and the
[menu heading](../../packs/hacker-elite/src/ui/widgets/menu.lua). Rows slide
from x = −310 to 70. The first row starts at y = 121 with 36 pixels between
rows. Each successive row takes another `1000 // row_count` ms of UI time.

| Site | Default topic order | Access |
| --- | --- | --- |
| [`introversion`](#introversion-notebook) | `overview`, `review`, `field-teams`, `network`, `multiplayer`, `other` | `project.read` |
| [`andromeda`](#andromeda-bulletin) | `charter`, `directory`, `support` | Public |
| [`protovision`](#protovision-game-server) | `briefing`, `hints` | `games.browse` |
| [`plot-personal`](#plot-personal-computer) | `files`, `mail` | `personal.browse` |

[`hacker-elite:public-topic-form`](../../packs/hacker-elite/src/app/public_topic_form.lua)
receives `handle(site, phase, topic)` and returns a registered game-entry operation.
The phase is `welcome`, `index`, `topic`, or `exercise` for the authorized
Protovision launcher. The last argument is empty except for a topic. The
bundled provider uses `<site>.public-welcome`, `<site>.topic-index`,
`<site>.topic.<id>` and `protovision.exercise`. C++ supplies the current site's
authority and the original topic ID to the selected form. F5 reloads a form
without replacing this routing policy. Relaunch to change the policy.

`host.permitted(topic)` checks the prepared index access and site. Denied
rows are dimmed and inert. `handle(state, action, running, site)` requests
`host.command("topic", id)`. [PublicServicePage](../../src/app/public_service_page.cpp)
checks the ID and access even for a replacement. [Desktop](../../src/app/desktop.cpp)
checks the live grant before opening protected content and also requires
`files.list` to open Files. F5 keeps the grant and elapsed slide time.
A failed reload or destination setup keeps the old controls. Returning from
a topic uses the last accepted index provider.

The [topic navigation policy](../../packs/hacker-elite/src/app/public_topic_navigation.lua)
receives `handle(site, phase, topic, action, argument, launch_ready)` from the
accepted view pack. At the index, `topic` is empty and the policy returns a
topic ID. In the reader it can return `index` or request `exercise` when
`launch_ready` is true. An empty or unavailable destination leaves the current
view open with a navigation error. The host checks that a selected topic is
registered for the current site and checks the live grant before opening it.
Launching the exercise also requires a revealed launcher on the current
briefing. The default policy follows the bundled view's command.

### Read-only service topics

Each bundled notebook note, bulletin announcement and game-server topic
uses its default `<site>.topic.<id>` route. The [reader](../../packs/hacker-elite/src/ui/screens/service_topic.lua)
takes `site` and `id` after the standard form arguments in both `compose` and
`handle`. The [shared widget](../../packs/hacker-elite/src/ui/widgets/welcome.lua)
reveals the body over two seconds by default and continues while paused.
Back always works. Both Return keys work while running. All three send
`host.command("menu", "")`. The [simulation briefing](#protovision-game-server)
also offers the exercise launcher.

To add a note, insert an ID in the `introversion` array in
[`service_topics.lua`](../../packs/hacker-elite/src/app/service_topics.lua).
Add `public-service.introversion.topic.<id>.title` and
`public-service.introversion.topic.<id>.body` to the
[English catalog](../../packs/hacker-elite/locales/en.json).
Reload the index with F5. A new topic opens from the index's accepted pack.
F5 inside the reader changes only that topic and keeps elapsed reveal time.
[Mail Settings](#plot-personal-computer) has its own form and checked commands.

### Public service menus

The [game entry](runtime.md#game-entry) selects the
[public menu](../../packs/hacker-elite/src/ui/screens/public_menu.lua)
separately for each site and administrator page. The default entry forwards
button actions and ignores keys. The [form](runtime.md#sheets-and-forms)
receives `site`, `admin` and `company` after the standard arguments.
When a checked transition has no explicit operation, the
[public form policy](../../packs/hacker-elite/src/app/public_service_form.lua)
receives `handle(site, phase)`. Phase is `welcome`, `menu` or `administration`.
It returns a registered operation for that service and phase. An operation
with a different name must declare the matching canonical operation through
`entry.open` and `host.adapter`. Form preparation still checks the site, grant
and view source. Topic welcomes use the [topic form selector](#service-topic-indexes).
F5 keeps the selected operation and accepts only a compatible provider. A
return from Logs or the directory uses the provider accepted for that operation.

Banks format `public-service.bank.title` with the canonical company or the
legacy host owner. Other sites receive an empty name. The
[menu widget](../../packs/hacker-elite/src/ui/widgets/menu.lua) shares headings,
icon states, row spacing and staggered slides with [remote menus](#remote-computer-menus).

| Site | Public destinations | Administrator destinations |
| --- | --- | --- |
| `bank` | `bank.contacts`, `bank.registration`, `bank.userid`, `administration` | `records.read`, `logs.read`, `menu` |
| `internic` | `internic.directory`, `internic.password` | `logs.read`, `menu` |
| `stock-market` | `stock-market.userid`, `stock-market.registration`, `stock-market.public-welcome` | [Authenticated remote menu](#stock-market-administration) |

During composition, `host.permitted(destination)` checks prepared access.
Public rows without an available destination still respond with `unavailable`.
Administrator rows without permission are dimmed and inert. Both icon and
label use the same action. Native page numbers identify controls only.

`handle(state, action, running, site, admin)` requests
`host.command("select", destination)`. [PublicServicePage](../../src/app/public_service_page.cpp)
checks the destination against the current site and access before Desktop
prepares navigation. For commands outside the native page's canonical operation
IDs, the [command resolver](../../packs/hacker-elite/src/app/public_menu_command.lua)
receives `handle(site, phase, command)`. Phase is `welcome`, `public` or
`administration`. The bundled resolver maps older commands such as
`contacts`, `directory`, `open-account` and `logs` to their canonical
operations. Return an operation for that page or an empty string to decline.
`host.permitted` uses the same resolution and permission checks. The host
checks the live grant again before opening Logs or Records. Bank About
requires a canonical company. Manage requires a financial bank.
[Create](financial-world.md#opening-an-additional-bank-account)
checks that the bank can open another account. InterNIC Admin needs a known
password challenge. A failed transition keeps the current menu and connection.

Public welcome screens, ordinary public menus and public administrator
menus call the
[public navigation policy](../../packs/hacker-elite/src/app/public_menu_navigation.lua)
after resolving and validating the view command. `handle(site, requested, ...)` receives
the canonical requested operation, or `unavailable`, and the available
operations as trailing arguments. Administrator menus offer `menu` and only
the granted Logs and Records operations. The policy can select an available
operation or return an empty string to show the unavailable notice. A
cross-site or unavailable selection fails before navigation. The host
rechecks the prepared menu scope before taking the request. A resolved alias
that keeps its destination still uses the legacy form preparation path. The
host keeps the destination's own connection and permission checks at publication.

F5 preserves elapsed motion and the administrator grant. Returning from a
child uses the last accepted menu provider.

### Returning-agent registration

On a live Desktop connection to Uplink Public Access, Register as an Agent
opens Membership and Continue opens the shared
[agent registration form](runtime.md#agent-registration). Done or Return
reports that the player is already registered and keeps the form open. The
refusal leaves the active profile and saved game intact.
[Native route](../evidence/registration.md#returning-agent-refusal).

### Ordinary-company access terminals

Dialling a computer with the saved `access-terminal` layout opens a
[service notice](#service-notice-view) with the company title and terminal
status. Same-named terminals retain separate addresses and log banks.
[Native mapping](../evidence/ordinary-missions.md#ordinary-company-access-terminals).

### External LAN router

A canonical TYPE `0x40` computer with the saved `lan-router` layout can be
reached through normal dialling. The [game entry](runtime.md#game-entry)
selects the [LAN status form](../../packs/hacker-elite/src/ui/screens/lan_status.lua)
for `lan.status`. After the six [form arguments](runtime.md#sheets-and-forms),
`compose` receives the company, node kind, saved note and terminal dial-up
number. Missing strings are empty. The address argument holds the local
number for `modem` and is empty for `modem-welcome`.

| Kind | Message |
| --- | --- |
| `router`, `modem` | External entry or a return to the node. A wired modem shows the message after password verification. |
| `hub`, `lock`, `receiver` | Status of the entered node. |
| `modem-welcome` | Shared [modem prompt](#lan-dial-up-entry) with no number or note. |
| `terminal-welcome` | Shared password prompt with empty notes, no number and zero receivers. |
| `terminal` | [Authorized message](#captured-lan-terminals) with the terminal's notes and receiver list. |
| `transmitter` | Immediate instructions above the [radio panel](#lan-radio). |
| `main-server`, `log-server`, `authentication` | Welcome before the separate authentication gate. |
| `lock-dialog` | Message above the [lock controls](#captured-lan-authentication-servers-and-locks) after completing both challenges. |
| `bridge` | Immediate message above the [isolation bridge controls](#lan-isolation-bridge). |
| `fax-printer`, `session-key-server` | [Service status](#captured-fax-printers-and-session-key-servers). `host.cell(0, "note")` returns a catalog reference for a saved fax clue or an empty string. |

The form returns `"form"` with one or more passive `host.text` regions.
The bundled form names them `messagescreen_maintitle`, `messagescreen_subtitle`
and `messagescreen_message`. Packs can add or replace those IDs. An ID reused
across cards or reloads keeps its passive or actionable role. Each compatible
text region can declare its own `host.reveal`. The bundled modem
prompt, transmitter, lock dialog and bridge messages appear immediately.
Other bundled pages reveal the body, catalog clue and saved note together
over two seconds.

Status messages also work without LAN View. The pack declares each card's
controls with stationary `host.text` entries of style `center` and nonempty
actions. Cards can use any number of controls within the view budget.
The bundled prompts use one button, lock dialogs and bridges use two, and
other bundled cards are passive.

`handle(state, action, running, button_action, card)` receives the clicked
control's declared action or the mapped keyboard action on an interactive card.
`card` identifies the displayed composition, including shared variants.
For compatibility, `button_action` identifies the declared action on a
single-button card and is empty on a card with multiple controls.
The game entry maps Return and Keypad Enter to `return`. The default
modem button handles clicks and wired entry still opens its password
form directly. Return can acknowledge the other four prompts during
or after the reveal.

The handler can request `host.command("password", "")` or
`host.command("authenticate", "")`. The session checks the current
challenge or parent. F5 on a visible status page preserves elapsed time
and the staged path. A rejected layout preserves the previous regions
and controls. A region that disappears from the form is retired on a
successful reload. Lock and bridge handlers can request
`host.command("enable-locks", "")` or `host.command("disable-locks", "")`.
The active bridge or an active, authorized authentication server can
apply those requests. A retained dialog stays visible after a hop and
its controls have no effect.

After preparing a lock change, Desktop asks the selected status form for
`handle(state, "lock-confirmation", enable, kind)`. The kind is
`authentication` or `bridge`. Return the form state and
`host.command("confirm", prefix)`, where the qualified catalog prefix has
`.title` and `.body` messages. Desktop resolves both through the selected
view before committing the lock change.

Manual Reset and a lock-triggered reset both ask the selected form
`handle(state, "arrive", true, kind)` at the point of use. Return the form
state and issue `status` or `password` with an empty argument. `password`
requires a captured modem challenge. Desktop prepares the entry status
and LAN map, including the password form when selected, before publishing
the path reset or any associated lock changes. Either outcome reopens LAN
View. A rejected decision or failed layout leaves the current page and
path in place. Direct dial-up starts on the Guest status form.

For ordinary hops, the default form returns its state without a command
from `handle(state, "arrive", false, kind)` and uses the
[session's arrival decision](#lan-view-navigation). Existing replacement
views can still issue the original `status`, `password` or `retain`
command with an empty argument. The adapter validates these commands at
view preparation, including on F5. An explicit modem command controls when
to open the pending challenge without changing the session's admission
state.

When LAN View is available, the
[preflight policy](../../packs/hacker-elite/src/app/desktop/lan_status_preflight.lua)
receives `handle(kind, required_phase)` for each captured node kind with its
own status page. The required phase is `pending` for
terminal and modem password prompts, `granted` for the authentication server's
accepted lock dialog, or an empty string. Return `open` to prepare an optional
open-state variant or an empty string to use the per-node status while open.
The bundled policy offers the override on node kinds with a required phase.

The adapter calls `handle(state, "admission", phase, kind)` on the selected
status form for each required or selected phase before publication.
An accepted terminal or modem returns to `open`. A retained page keeps its
phase until the challenge completes or another page takes its place.

Return the form state and `host.command("node", "")` to use the per-node
status in the `open` phase, or `host.command("shared", variant)` to compose
a named variant. Shared variants receive empty address, note and dial-up
strings and zero rows. The view declares the controls for each variant.
The session checks the actual challenge or lock authority when handling
their commands.

Desktop preflights the page through the usual connection transaction and selected
admission. Successful entry publishes the paired connection log and gives
the Player no principal, file access or Console access. Disconnect retires
the router page. [Native entry mapping](../evidence/ordinary-missions.md#external-lan-router-entry)

The [HUD toolbar](runtime.md#hud-toolbar) keeps the LAN View control across
connections while its selected upgrade is installed. On entry, Desktop
prepares the LAN map when the destination has a captured topology and the
connection candidate owns that upgrade. Opening the map selects the active
node through ordinary path staging. If Back retracted it, opening the view can
restore its hop when the current path tail has a fully discovered link to it
and its lock and subnet conditions allow entry. The active node and remote
page stay in place. The first router in slot order is the ordinary dialling
entry. A successful dial sets the entry node's saved visibility to level 2.
Additional routers can be reached through discovered links and have their
own status notes.

#### LAN View labels and previews

The [preview form](../../packs/hacker-elite/src/ui/screens/lan_preview.lua)
at `lan.preview` chooses the node labels, inspection heading, description,
reveal duration, draw order and palette. Inspecting a level-1 node shows its kind immediately
and reveals its description over two seconds. Its map label stays Unknown
and the staged path stays intact. Back and panning keep the preview running.
A new inspection restarts the reveal. Closing the map retires the caption.
Reopening starts the active node's preview.
[Native node preview](../evidence/ordinary-missions.md#lan-node-preview-reveal)

After the six [form arguments](runtime.md#sheets-and-forms), `compose`
receives a bridge flag. Each one-based row
represents a distinct combination of `host.value(i, "kind", 0)` and
`host.number(i, "subnet")`. Kinds use the [status names](#external-lan-router)
plus `authentication`, `bridge`, `file-server`, `terminal` and `transmitter`.
A subnet value of 1 requests a heading that explains the underlined nodes.

Return `"form"` with five passive `host.region(id, x, y, w, h, "", "")`
rectangles, the label declarations below and the [navigation controls](#lan-view-navigation).
Use `node` for the common node size at (0, 0). Allow at least 9 × 5 pixels
for the subnet underline. Use `overview` and `full` for the two panel bounds.
Inside `overview`, `fitted` encloses the projected node rectangles from the
first origin to the last node's far edge. Inside `full`, `viewport` clips
nodes and wires. Each inner area must fit a whole node.

Call `host.frame_nodes(minimum_visibility)` once during composition to
choose which captured nodes set the fitted extent. The default uses 0 to
include the whole captured graph. Use 1 for discovered nodes or 2 for
identified nodes. The entry always contributes. The host updates the
fitted extent as discoveries change and clips all nodes and wires at the
map edge. Target admission uses the live discovery state. Reload may
replace this choice while retaining the open map and route.
Full-size panning keeps the captured graph's limits.

Call `host.layer(name)` once for each map layer. The default order is
`panel`, `pursuit`, `links`, `nodes`, `preview` and `controls`.
The panel must come first. Within the node pass, call
`host.node_layer(name)` once for each layer. The default order is
`background`, `caption`, then `markers` for each node, including its
relationship outline and subnet underline. The host clips each draw pass
and preserves node hit areas independently of draw order.

Choose the background for a discovered node with
`host.node_background(selected, staged, style)`. The inputs say whether the
node is selected and whether it appears anywhere on the staged route. The
default uses `pressed` for selection, `highlighted` for other staged nodes,
and `normal` otherwise. Use an empty style or omit a case to skip the fill.

Choose markers with
`host.node_markers(administrator, related, subnet, outline_ink, underline_ink)`.
The flags identify a visible administrator, a controller, guard or lock
relationship, and a subnet relationship, respectively. At least one flag
must be true. Each marker uses a declared ink role, or an empty string to
hide it. An omitted case draws no markers. The default gives the administrator
outline priority and draws the subnet underline independently. A hidden
node can show related or subnet markers while its hit area stays inactive.

Assign wire ink with
`host.wire_style(complete, anchored, staged, followed, line_ink, endpoint_ink)`.
A partial wire has one discovered end. It can draw an endpoint mark there
and must leave the line ink empty. A complete wire has two discovered ends
and may draw a line and endpoint marks with independent inks. `anchored`
means the link supplies authored endpoint offsets. A complete link is staged
when its endpoints first appear next to each other in the staged path.
It is followed when the later endpoint is at or before the administrator's
first position on that path. Use empty ink names or omit a case to leave
its geometry undrawn. Wire styling never reveals a node or changes a route.

Call `host.ink(role, rgb)` once for each role. The value is an opaque
24-bit RGB integer from `0x000000` to `0xffffff`.

| Role | Use |
| --- | --- |
| `partial-link` | A marker at the single discovered end of a link. |
| `discovered-link` | Fully discovered link outside the staged path. |
| `staged-link` | Discovered link on the staged path. |
| `followed-link` | Staged link reached by the administrator. |
| `administrator` | Outline on the administrator's visible node. |
| `related` | Outline for a lock or controller relationship. |
| `subnet` | Underline on a related subnet node. |

The host derives facts from topology, discovery, path and pursuit state.
Changing a color leaves visibility and hit areas intact.

Register a stationary passive caption with
`host.node_caption(row, discovery, slots, label_id)`. The declared label
matches the `node` rectangle and the host positions it over its target.
Use discovery 0 for hidden, 1 for unidentified and 2 for identified.
The first two levels use row 0, so their captions cannot vary with the
concealed kind. Identified nodes use their one-based kind and subnet row.
The slot mask is 0 for no relationship, 1 for the first lock of the
inspected bridge, 2 for the second and 3 for both. A nonzero mask requires
the bridge flag. Hidden nodes can have a caption only for a nonzero mask,
and their hit area stays inactive. Omit a case to draw no caption, or reuse
a label ID for multiple cases.

For each row, declare passive captions with `host.text` in canvas
coordinates and assign them in draw order with
`host.preview_text(i, region_id, label_id)`. Each label declaration is
used once. A region ID can be reused across rows so the control stays
stable as inspection moves. Keep region IDs distinct from map buttons and
other live controls. Each caption can have its own `host.reveal` duration,
measured from the start of the inspection. The default pack declares two
regions for the heading and description.

Declare [administrator warnings](#lan-administrator-pursuit) as stationary
passive labels and assign them to a phase with
`host.pursuit_text(phase, region_id, label_id)`. The phases are `dormant`,
`alert`, `following` and `caught`. Each phase can have zero or more regions,
drawn in declaration order. A region ID can be shared across phases. Keep
pursuit IDs distinct from inspection regions and map buttons. The default
pack declares one notice in each phase except dormant.

F5 targets the open map even above an authenticated menu. A successful
reload keeps the inspected node, preview elapsed time, scale, pan center,
active page and pursuit deadline. The new geometry, captions, actions,
draw order and palette take effect together. A rejected layout leaves
the previous controls and reveal running. Releasing a button held during a
successful reload clears its pressed state without invoking the new action.

#### LAN View navigation

The [navigation widget](../../packs/hacker-elite/src/ui/widgets/lan_navigation.lua)
declares static captions with a nonempty action using
`host.text(id, key, "center", x, y, w, h, action, "")`. During the same
`compose`, call `host.show(id, source, full_size, has_hops, different_node)`
for each combination where the button should appear. Both IDs must name
previously declared action labels. The first identifies the live button.
The second supplies its bounds, caption and action.

`has_hops` means the staged path extends past the entry node.
`different_node` compares the selection with the active node regardless
of reachability. Omit a combination to hide the button. Each button may
appear once per combination. If you declare actions, show at least one.
The first `show` for each ID establishes drawing and hit order.

F5 reuses buttons with unchanged IDs and retires removed buttons and their
callbacks. A conflict with an existing control outside the map rejects the
replacement and leaves the previous map active.

| Default label ID | When shown | Default action |
| --- | --- | --- |
| `lan_title` | While open | Close the map |
| `lan_back`, `lan_cancel` | Staged path has more than one node | Back, Reset |
| `lan_connect` | Selection differs from the active node | Connect |
| `lan_scale`, `lan_fit` | Overview, full size respectively. Both use the live `lan_scale` button. | Full size, Fit map |
| `lan_pan_left`, `lan_pan_right`, `lan_pan_up`, `lan_pan_down` | Full size | Pan in that direction |

`handle(state, action, full_size, current, selected, inspected, entry, path_size)`
receives the action, relevant node IDs and the number of nodes in the staged
path. Call at most one action binding and return `state` when proposing a
change. Call `host.close_map()` to close the overlay and reveal the underlying
page. Call `host.reset_path()` to request a prepared Reset when the staged
path has a hop. The host publishes only after the handler succeeds.

To change scale or pan, call `host.viewport(full_size, center, dx, dy)`
once and return `state`. Use a visible node ID for
`center`, or `-1` to keep the current center before applying the offsets.
Offsets are signed 32-bit integers and must both be zero in overview.
Positive offsets move the camera right or down. The default recenters on
the active node when switching scale and pans 100 units per click in full
size. The host clamps the camera and applies the scale and center together
after the handler succeeds. F5 retains the current scale and center.

To retract the staged path, read node IDs by one-based position with
`host.path_node(index)`. Call `host.retract_path(keep, selection)` once
and return `state`. The host checks
that at least the entry remains, the route gets shorter, and the selected
node is in the retained prefix. The default Back action drops one hop and
selects the new tail. Retraction preserves the active page, inspection
and pursuit state.

#### LAN node input

On a click the form receives
`handle(state, "node", full_size, kind, visibility, in_path)`.
The kind uses the [preview names](#lan-view-labels-and-previews).
Hidden nodes receive no input. Call
`host.node_edit(select, extend, offer_tool, dx, dy)` once and return `state`. The
clicked node is the inspection target.
`select` requires an identified node and `extend` also requires selection.
The default inspects unidentified nodes and selects identified nodes.
It requests a hop only when the node is absent from the staged path.
A refused hop preserves the path while the clicked node stays selected.

Set `offer_tool` to offer the clicked node to the currently selected tool.
The signed logical-pixel offsets `dx` and `dy` place the tool title relative
to the bottom-left corner of the projected node before clipping. Their
ranges are −1024 through 1024 and −768 through 768. The offsets affect
placement only when the edit offers a target. The default uses −20 and 5.
The tool's checked target admission governs whether that offer starts work.
An omitted edit leaves the selection, inspection, path and tool alone.
The host prepares the preview and checks the Lua result before publishing
any effects. When an offered tool errors during a new hop, the staged path
and inspection stay intact.

Opening or reopening the map sends
`handle(state, "open-map", full_size, current, selected, inspected, entry, tail, resetting)`.
Node arguments are captured IDs. `host.node_visibility(id)` reports discovery
and `host.node_in_path(id)` reports membership in the current staged path.
Call `host.open_map(inspection, destination, camera, extend)` once and return
`state`. The inspection and camera targets must be visible. A camera ID of
`-1` keeps the current center. The destination must be identified. If
`extend` is true, the host attempts to append the destination when it is
absent from the path. A refused hop keeps the existing path and the
selected destination. The default inspects and centers on the active
node, and selects and restages it when identified.

For Reset, `resetting` is true and the path contains only the entry.
The current, selected and tail arguments refer to that entry, while
`inspected` still identifies the previous inspection. Lua can change the
inspection and camera, but must select the entry with `extend` false. The
same policy runs for a lock-triggered reset before the lock writes or
modem prompt are published.

The host prepares the caption and validates the plan before publishing.
A rejected plan leaves the path and remote page intact. F5 targets the
failed map even while it is closed so a developer can correct the provider
and retry. An opening triggered by a lock change validates any requested
hop against the proposed lock state before committing it.

The session accepts an ordinary new hop to a fully visible node over a
fully discovered link from the path tail. It rejects repeated nodes. Parallel
links each keep their own discovery state. Finding opposite ends on two
separate links leaves the hop unavailable until at least one link is fully
discovered.

The selected `hacker-elite:world.lan-hop` behavior requires `lan-hop-v1` and
a null state schema. Its only export is
`allow(locked, restricted, matches_subnet) -> boolean`, with three boolean
inputs and no host operations. The session supplies the current lock or
main-server guard state, whether the node lists allowed subnets, and whether
the live spoof matches that list. The default rule requires an unlocked node
and a matching spoof when the node is restricted. A refusal or provider
failure leaves the staged path intact. Retained hops skip this decision.
[LAN Probe](tasks.md#lan-probe) checks eligibility for its own link work.

Connect uses `host.connect_path(index)` with the one-based position of
the destination in the staged path. Return `state`. Use `host.path_index(node, last)` to find the
first or last occurrence. It returns zero for an absent node. The default
uses the last occurrence of the selected node and does nothing when it is
active or absent from the path. The host captures the requested prefix and checks that it is still
staged under the same access epoch before preparing arrival. The prefix is
published only when arrival succeeds.

After validating the proposed path, the session invokes the selected
`hacker-elite:world.lan-arrival` behavior. It requires `lan-arrival-v1`, a
null state schema and one export
`select(current_kind, destination_kind, has_challenge) -> string` with no
host operations. The first two inputs use the [preview names](#lan-view-labels-and-previews).
The last input is a boolean indicating a captured node password challenge.

| Decision | Effect |
| --- | --- |
| `status` | Show the node's status. A Log Server uses its Password action for the captured challenge. |
| `pending` | Show status and keep the captured admission challenge pending. |
| `password` | Open the captured modem challenge on arrival. |
| `retain` | Preserve the existing page and its pending challenge or radio tuner when entering a page-less File Server. |

The default rule retains the page on a File Server, prompts at a guarded
modem, defers admission at a guarded terminal and shows status elsewhere.
The session accepts only a supported decision for the destination and its
captured facts. Desktop prepares the status page or modem password form
before publishing the hop. A page-less arrival keeps the existing page and
tool target. A successful hop revokes the previous access grant. A rejected
decision or failed layout preserves the active node, staged path, page and
access epoch, including when LAN View is open over a challenge.

The default widget hides Back and Reset at entry. Reset reopens LAN View over the entry page,
including when the previous page was a password challenge. Hub entry starts
the same two-second caption reveal and stays at Guest authority on the
existing physical connection. Disconnect discards the current path. The
catalog text uses the router prefix under `.hub` and `.view`.
[The saved status-node check](../../tests/mainframe_access.cpp) keeps both
partial links distinct after reload. Inspecting their visible destination before
and after closing LAN View leaves the active page and staged route in place.
[Native traversal mapping](../evidence/ordinary-missions.md#staged-lan-paths)

[LAN Scan](tasks.md#lan-scan) can reveal nodes with captured
scan parameters while this view is open or closed. [LAN Probe](tasks.md#lan-probe)
targets a visible node and can reveal its incident links. The view uses committed
node and link visibility for the next selection. [LAN Spoof](tasks.md#lan-spoof)
sets the live subnet identity. Inspecting a restricted node underlines its
allowed subnets on the map, including at positions of undiscovered nodes.
The markers leave discovery and traversal to the usual checks. Existing path
prefixes remain available.
Reset and disconnect clear the spoof.

LAN View opens in the fitted overview on a new connection. **Full size**
centers on the active node and displays saved displacements directly. The
pan buttons move the viewport in 100-unit steps within the captured graph's
extent. Nodes, link anchors and hit areas move together and are clipped at the
map edge. A node stays clickable down to its last visible pixel. The node
preview and staged route stay in place when panning.
Reopening or resetting the view recenters it on the active node. **Fit map**
returns to the overview. The display mode belongs to the active connection.
`PublicServicePage` owns projection and clipping. The pack chooses the step
and the captions under `.view`.
[Native viewport movement](../evidence/session-start-date.md#lan-viewport-scaling-and-overlap)

Saved link anchors place each end relative to its node rectangle. Wire
visibility controls drawing independently of node discovery. A fully
discovered wire joins both anchors, and a one-sided wire shows its known
endpoint marker. Unidentified and hidden nodes keep their usual preview and
traversal restrictions. For links without saved anchors, one-sided
discovery marks the midpoint of the known node's bottom edge. A fully
discovered link without anchors joins the node centers. The default generated
router entrance and level-zero and level-one main-server exit carry rotated
edge anchors.
[Native geometry](../evidence/ordinary-missions.md#authored-lan-link-anchors)

[Mounted LAN notes](world.md#mounted-lan-definitions) appear on the router, hub,
lock, receiver and fax status pages, and on the terminal after authentication.
A modem shows its note on direct dial-up or after the wired password challenge.
Router and direct modem notes also appear when the gateway lacks LAN View.

### Captured LAN main server

A saved `main-server` node requires known PasswordScreen difficulty 500 and an
ordered password/voice parent. The ordinary dial still opens the first router.
A fully discovered staged path opens the main server's welcome and starts its
two-second caption reveal. OK or Return opens the parent during or after the
reveal. The first row uses the separate password field, including the checked
Password Breaker target. The voice row uses the captured company administrator
and the shared Voice Analyser. Both child returns publish only their scoped
result. Proceed calls the selected high-security rule, which aggregates the
default child levels, grants `Valid` on success, resets the rows and increments
the count when captured.

A hop to a node without an entry page leaves the main-server welcome or
challenge usable. The password target, voice playback and accepted voice
result stay attached to the original page. On Proceed the [game entry](runtime.md#game-entry)
opens `lan-main-server.menu` with the pending grant, keeping the active node.
The selected authentication provider receives
`computer_role() == "lan-main-server"` for its permission queries. The default
grants Files at level 3 or lower, Logs and Console at level 1 or lower. Those
pages return to the main menu. LAN View stays attached to the physical
connection through all these screens. A later node change clears the principal.
The retained menu keeps the callbacks registered when it opened. Enabled rows
can open their services at Guest security. Closing Files or Logs or exiting
Console then opens a fresh main menu with all three services disabled. Disconnect
retires the graph and current node. Discovery tasks use the physical connection
epoch.

[F5](runtime.md#development-reload) can replace the menu while signed in or
on the fresh Guest menu. It rejects replacement of a menu still holding
choices from a retired grant. The [Lua journeys](../../tests/lua/scenarios/lan_menu.lua)
cover replacement, retained choices and return to Guest.

The [native mapping](../evidence/ordinary-missions.md#lan-main-server) covers the
entry, challenge gates, menu and [shutdown behavior](security.md#selected-console-operations).

#### Main-server guard locks

A main server can reference up to three locks in the same topology. If any
referenced lock has its primary flag enabled, LAN View refuses to extend the
path to the server. A probe can still identify the server and finish, including
when the save lacks probe parameters for hidden links. Each link work tick
rechecks the current guard flags. Work accumulates while a guard is enabled
and can reveal eligible links on the first tick after the last guard opens.
When Force runs earlier in the same CPU cycle, Probe sees the opened guard
in that cycle.
Inspecting a visible server outlines its guard locks before either the server
or locks are identified.
An undiscovered lock remains unavailable for selection. The locks can sit on
separate branches of the network.

Once every guard is open, the usual discovery, path and password/voice
checks apply. An authored LAN with multiple main servers gives each one its own
password, challenge progress and remembered code. Changing nodes retires a
pending authentication result. The servers share the physical computer's
files, logs and console. Single-server topologies can still use the computer's
stored password and requirements. Guards, lock state, node-local requirements
and remembered codes survive saving.
[The synthetic restore check](../../tests/mainframe_access.cpp) reopens the
same fully discovered approach with one guard enabled and with both guards
open. The remaining guard blocks staging and keeps the router page. The
all-open save admits the main server's welcome on the existing connection
with authentication still pending. Closing and reopening LAN View keeps the
active page and staged route in both cases. The all-open replay completes the
two challenges, opens Files, and closes it back to the main-server menu.
Returning to the hub on the same connection drops the main-server grant.
[Native mapping](../evidence/ordinary-missions.md#main-server-guard-locks)
· [Force and Probe timing](../evidence/ordinary-missions.md#force-and-probe-in-one-cpu-cycle)

### LAN administrator pursuit

The physical LAN connection retains the staged path while the current screen
can belong to another node. Retracting the path changes where the administrator
can go and leaves the Player's current node in place. The path, administrator
position, timer and phase are transient.

The stateless selected behavior `hacker-elite:world.lan-pursuit`
requires `lan-pursuit-v1`. It exports
`advance(phase, elapsed_ms, wait_ms, sensitive_node, at_player, has_next)`
returning an action string, and `investigation_date(game_date)` returning an
integer game date. The phase strings are `dormant`, `alert`, `following` and
`caught`. After entry to a captured sensitive node, the default security rule
checks timer boundaries and meetings on admitted world ticks. The timer uses
elapsed milliseconds. If it expires while the game date is at or before the
world-update deadline, pursuit waits for the next admitted tick. Supported
actions are `none`, `alert`, `follow`,
`advance`, `restart`, `meet` and `catch`. Alert, follow, advance and restart
each publish one `wait_for(milliseconds)` in 0 through INT32_MAX. The host exposes
the session `random31` draw and extended arithmetic with binary32 stores.

The selected [LAN alert behavior](../../packs/hacker-elite/src/game/lan/alert.lua)
exports `run(node_kind, previous_phase, highlighted) -> nil`. It receives
the same node IDs as the LAN view and an empty string when no node is active.
It can query `host.owns_upgrade(id)` and must call
`host.stage_alert(sensitive, alarm, highlight)` once. The result controls
node sensitivity, the alert cue, and the LAN View highlight for this tick.
The host publishes these with the accepted world update.

The bundled policy treats a main server, a dedicated log server and a saved
File Server as sensitive. At the alert deadline the administrator
enters at the beginning of the staged path and starts an active trace. At
successive deadlines the administrator advances one node or returns to the
alert phase if the current path has no next node. A meeting is checked before
the next deadline. The following update catches the Player and prepares the
[trace-user investigation](fines-and-investigations.md#lan-catch-investigation) and disconnect
together. A LAN catch resets pursuit. A disconnect clears the path and
highlight, and the next dial resets the monitor. The first admitted connected
update after the wake plays the alert cue and highlights an installed
LAN View button. Once highlighted, the button stays lit without another cue.
Without the upgrade, each admitted tick with an active pursuit can request the
cue again. This announcement also runs on a public connection after
[LAN Force](tasks.md#lan-force) wakes the inactive monitor. While open, LAN View
marks the administrator's visible node and displays
[pack-declared warnings](#lan-view-labels-and-previews) for the committed pursuit
phase. The default [wire style](#lan-view-labels-and-previews) highlights
the part of the staged route that the administrator has already followed.
The default [security rule](security.md#security-rule) runs the monitor before
pursuit and advances the physical trace afterward while still connected. A
trace started by the monitor can therefore affect the LAN catch's disconnect logs.

The [native mapping](../evidence/ordinary-missions.md#lan-administrator-pursuit)
records the timers, state branches and default and replacement checks.

### Captured LAN log servers

The `log-server` node reveals its welcome over two seconds. OK or Return
can open the separate difficulty-300 PasswordScreen as soon as the welcome
appears, including after a hop to a node with no entry page. In that case,
the password belongs to the retained log server and the new node stays
active. If the prompt is already open, it keeps its input and any active
Password Breaker target across the hop. The challenge stays scoped to the
same log server and physical connection. Successful entry prepares the
password evidence and the physical LAN's Logs page before publishing the
grant. The selected `world.authentication` rule sees the `lan-log-server` role for
`logs.read`. The node's scoped grant exposes Logs, including the normal log
tool checks, until the Player moves to another node, resets or disconnects.
Close has no next page. LAN View remains available for navigating away.
The node and its password persist in [body 79](sessions.md#saves-and-compatibility).

[Native mapping and verification](../evidence/ordinary-missions.md#lan-log-servers).

### Saved LAN File Server without an entry page

A `file-server` node in a [body 135 record](sessions.md#saves-and-compatibility)
represents the native kind with no entry page. After the Player stages a path
and selects Connect, the File Server becomes the active node. LAN View and
the previous page stay open. The connection stays in place and any previous
node's grant is revoked. Files, [computer Logs](logs.md#remote-computer-logs)
and [Console](security.md#selected-console-operations) keep drawing their
prepared rows. A retained main-server Files row still checks the physical
LAN's Firewall and records paired access entries. The retained Console
accepts input and completes its queued commands on that physical LAN.
LAN authentication menus, masked password prompts, cypher grids and voice
prompts keep drawing their last prepared state. Main-server, log-server,
terminal and authentication-server welcomes retain their OK controls.
Retained log-server and terminal welcomes can start their challenges.
Open log-server, terminal and modem prompts stay usable on the same
physical LAN. The [authentication server](#captured-lan-authentication-servers-and-locks)
can still open and complete its checks. The [main server](#captured-lan-main-server)
can complete its password and voice checks and grant scoped service access.
If the hop takes place while the main-server menu is opening, its registered
rows and icons finish sliding into place after the grant is revoked.
[RemoteView](../../src/app/remote_view.cpp) checks that the original menu
requested and received permission for the service. The retained choice binds
that service to the original node, physical connection, session and access epoch.
The chosen controller stays on the physical LAN with Guest authority. File Server and Console entry write their usual paired
access logs. Logs opens the physical bank without writing an entry.
A retained radio transmitter keeps its tuner
and pending signal on the same physical LAN.
Hiding LAN View exposes its controls, and a successful reply enters the
receiver from the current staged path. A retained page lasts until another
page opens or the connection ends. Retained Files and computer Logs rows
can target their tools subject to the physical Firewall or Proxy. World
and file changes continue to publish. The next admitted world tick can
start administrator pursuit.

[Native node dispatch and pursuit](../evidence/ordinary-missions.md#administrator-wake-with-no-entry-page)

### Captured fax printers and session key servers

Both node kinds use staged LAN traversal and a two-second status message
reveal. A fax printer can append a [catalog-backed authored clue](world.md#selected-lan-creation)
to its own status message. Session key servers show their service status.
Entering either node keeps the physical connection and grants no remote
permissions. The administrator remains dormant if pursuit has yet to begin.
Use LAN View to move to the next node.

[Native mapping and verification](../evidence/ordinary-missions.md#lan-fax-printers-and-session-key-servers).

### LAN dial-up entry

A captured modem number is a distinct unlisted location. Its saved
`lan_dial_up` records the owning computer and modem node. Normal Links or map
dialling preserves the number in the route. The selected connection rule sees
the actual location addresses and the owning computers' company and admission
facts. A successful dial starts at the modem with Guest authority, saves it
as identified and opens its company-titled status even without the LAN View
upgrade. The status body reveals the dial-up number and any authored note
over two seconds.

LAN View uses the modem as the entry node on that connection. Reaching a modem
through a staged path, or resetting an alternate connection to its modem,
normally opens its separate difficulty-200 PasswordScreen. The
[selected arrival policy](#external-lan-router) can defer opening that
screen until the player clicks Password. Reset preserves the dialled
route and reopens LAN View. The modem password is distinct from the main
server's challenge. Password Breaker binds to the current field and keys
remembered modem codes by dial-up number. A match grants Admin/1 within the
modem and writes the password acceptance log. The accepted modem status
starts the same two-second reveal. A hop to a node with no entry page
leaves an open modem prompt and its tool target usable. On acceptance the
modem status opens without moving the active node. Access to the main-server
services requires entering and finishing that server's parent. A later hop
or disconnect revokes the modem's grant.

With LAN View, the [status form](#external-lan-router) defaults to one
shared `modem-welcome` for pending modems. Its labels stay hidden while
the [password form](#remote-password-form) is active. F5 on the open map
preserves the password field and tool target.
Closing the map returns F5 to the password form's own reload rules.

Files, the security systems and log banks belong to the canonical computer.
Access-log route fields keep the literal dialled addresses. The selected
log-trace lookup resolves a dial-up source to its owning bank and retains
the native exact comparison of the recorded next destination.
The [selected LAN factory](world.md#selected-lan-creation) creates a modem and
its dial-up location for level-zero choice 6.
See [native evidence](../evidence/ordinary-missions.md#lan-modem-dial-up) and
[save storage](sessions.md#saves-and-compatibility).

### Captured LAN terminals

A terminal node carries its own difficulty-75 password challenge. Selecting a
known terminal over a discovered path opens its company status page. OK and
Return open the password field during or after the two-second caption reveal,
including when a hop leaves the welcome in place.
Password Breaker targets that live field and remembers its raw CODE under the
dialled address. The selected `world.authentication` password operation checks
the captured node challenge through the existing password API.

Acceptance publishes the paired password log to the owning LAN computer and
opens the terminal's access-granted page. An already-open prompt stays usable
across a hop that preserves the page. Its Admin/1 result opens the original
terminal's status without moving the active node. Reset and disconnect retire
the field. Later node changes revoke the grant. Main-server services require
that server's separate authentication.

Body 70 holds the [captured terminal facts](sessions.md#saves-and-compatibility).
The [native evidence](../evidence/ordinary-missions.md#lan-terminal-entry) maps
the screens, password, and log. A new route to a [subnet-restricted terminal](tasks.md#lan-spoof)
also needs a matching live spoof.

[LAN status](#external-lan-router) prepares both pages during connection
and F5 reload. Only the `terminal` composition receives the protected notes.
Its `count` is the number of receivers. Read each frequency in tenths of a
GHz with `host.number(i, "frequency")` for `i` from 1 through `count`.
The default appends the dial-up number, one block of [receiver
frequencies](#lan-radio) and the saved note in that order, skipping empty
parts. The session controls which page is visible. Reloading preserves the
current password gate, staged path and elapsed reveal time.

The dial-up number comes from the referenced modem's location. The player
can dial it directly. Reading the note leaves saved Links unchanged.
[Native mapping](../evidence/ordinary-missions.md#level-one-terminal-dial-up-note)

### LAN radio

A terminal can append up to three receiver frequencies after password
acceptance. Multiple frequencies appear in authoring order. The transmitter
starts at 160.0 GHz. Its four controls adjust it by 1 or 0.1 GHz and clamp
it to 140.0–180.9 GHz. Whole-GHz steps retain the fraction within the band.

The [radio form](../../packs/hacker-elite/src/ui/screens/lan_radio.lua)
at `lan.radio` owns the tuner panel. After the six
[form arguments](runtime.md#sheets-and-forms), `compose` receives the
frequency in tenths of a GHz and the status (`ready`, `testing` or `miss`).
Declare controls on the initial call and update field captions on every
call. The adapter checks the ready and miss captions before accepting a
panel or tuning change. Composition can run without publishing the result.

`handle(state, action, running, frequency, waits)` receives the number of
waits scheduled for this signal, starting at zero. Return `state` with
one command, or an empty string to ignore input. The default accepts
Test at any speed and Return or keypad Enter while running.

| Command | Effect |
| --- | --- |
| `host.command("tune", value)` | Set the frequency in tenths, within the band and within 10 units of the current value. Input only. |
| `host.command("after", value)` | Queue a callback in 1–2,147,483,647 ms and increment `waits`. At most 256 callbacks may be pending. |
| `host.command("reply", "")` | Ask the selected gameplay provider to match the current frequency. |

Use decimal integer strings for values. Each due callback delivers the
`timer` action, even while paused. It requires `after` or `reply`. An invalid
timer result cancels the pending signal, restores the ready caption and
reports an error.

F5 replaces the visible tuner and its actions while keeping the frequency,
`waits` and pending deadlines. The next callback uses the new handler.
A rejected replacement retains the live controls and handler. When LAN
View covers the tuner, F5 targets the map.

The default sequence has 13 delays totalling 3.1 seconds.
A step runs on the first update after its deadline and starts its next delay
from that update. A repeat activation advances the sequence and queues another
step. When several callbacks become due together on a miss, they finish the
same signal. The sequence resets after that callback pass. Replacing the
transmitter page, parking it or disconnecting retires the callbacks. Entering
a node without an entry page keeps the transmitter and its signal active.
The final step uses the frequency at that time. The default Desktop
[frame order](runtime.md#desktop-frame-order) runs presentation timers
before the world tick, so pursuit observes the receiver after a successful
reply on that frame.
While the simulation is paused, the tuner supplies its next deadline to the
[frontend wake policy](runtime.md#frontend-wake-policy). It requests a frame
after delivery, including the final caption or receiver arrival.
[Radio callback order](../evidence/ordinary-missions.md#radio-reply-on-a-pursuit-tick)

The selected `hacker-elite:world.lan-radio` provider uses lan-radio-v1,
behaviors-v1, API 1 and null state_schema.

```text
select_receiver(tuned_frequency, node_count: integer) -> integer
receiver_frequency(ordinal: integer) -> integer
```

Frequencies are tenths of a GHz. Ordinals are zero-based and cover the current
LAN's ordered nodes. The read-only host returns `-1` for a node without a
frequency, including untunable authored receivers. A wired path can still reach
those receivers. The default picks the first matching receiver and returns `-1`
on a miss. The session validates the result before changing the path and
rejects an invalid receiver without falling back to another provider.

A hit prepares the receiver's Lua status page before publishing its
discovery, path and access changes. Each receiver page composes on its
first arrival under the selected layout, over the air or by wire. A rejected layout cancels the current
signal and returns the retained tuner to Ready with its frequency, map,
path and receiver discovery intact. A successful hit closes LAN View.
Its wired subnet restriction still applies to any new wired step. Status
text and authored notes reveal over two seconds on either arrival. Reopen LAN View from the HUD to
continue along the receiver's wired links. Each hit appends a hop, including
a return to a receiver already on the route. Back removes the last hop.
A pending signal appends its receiver to the staged path present at the
reply, including after Back and a new selection.
[Retraction check](../evidence/ordinary-missions.md#radio-reply-after-path-retraction).
Connect keeps the route through the latest visit to the selected node.
If the route visits the administrator's node twice, pursuit continues from
the first visit. Reset clears the wireless steps and retains receiver
discovery. Entering a receiver clears the previous node's authorization.
The link bank keeps its wired topology.
[Native radio mapping](../evidence/ordinary-missions.md#lan-radio-traversal)

### Captured LAN authentication servers and locks

A known authentication server opens a status page. OK or Return opens its
high-security parent. The parent owns an ordered difficulty-150 password and
difficulty-180 cypher. The shared password and Decypher controls bind to that
server's page. When a hop opens no new page, the retained welcome can open the
parent and any open challenge can finish. Password acceptance appends a paired
log on the physical LAN computer. The two requirements update the owning server
and open its lock dialog without changing the active node. Both commands require
the active authentication node and its grant. Returning to the server opens its
welcome page again. After a completed authentication, the requirements reset.
Inspecting the server in LAN View outlines its first lock, including when
that lock is still undiscovered.

The [status form](#external-lan-router) prepares the welcome and lock dialog
on connection and reload. A hop to a node without a page can leave the
dialog visible after the grant expires. F5 preserves that distinction.
The session checks the current node and grant before either command runs.

An enabled lock blocks an extension that would newly add it to the staged
path. Connect can enter a retained lock step after the lock is enabled.
Once Back removes the step, adding it again requires opening the lock.
LAN Probe can identify the lock. Its link stage skips discovery while the lock
is enabled. Inspecting a visible lock outlines any authentication server or
isolation bridge that references it. An undiscovered controller appears as an
outline and remains unavailable for selection. Entering the lock reveals its
status and any authored note over two seconds.

The selected `hacker-elite:world.lan-locks` provider uses
lan-locks-v1, behaviors-v1, API 1, and null state_schema.

```text
apply(enable: boolean) -> boolean
present(slot: integer) -> boolean
on_path(slot: integer) -> boolean
set(slot: integer, field: string, value: boolean) -> nil
```

Slots 0 through 2 are ordered, nullable references to lock nodes on the same
computer. The selected provider emits changes to present slots only. The field
is `enabled` or `auxiliary`. The default enable action sets the primary
state for the first two slots and the auxiliary state for the third. Disable
clears the primary state in all assigned slots. Only the primary state gates
traversal. The default result reports whether the enable command addresses
an assigned lock in the staged path, including the third slot. Desktop opens
LAN View when the third slot is the only match and its lock remains traversable.
The checked command publishes the lock
facts together and rejects a stale path or grant.

Body 71 stores the [node and lock facts](sessions.md#saves-and-compatibility).
The [native evidence](../evidence/ordinary-missions.md#lan-authentication-and-lock-controls)
covers the ordered requirements, open and closed paths, and the three slot
writes. [Third-slot path check](../evidence/ordinary-missions.md#third-authentication-lock-on-the-staged-path).
[Generated level-zero choices 1, 2 and 4](world.md#selected-lan-creation)
use the same authentication and lock contracts.

### LAN isolation bridge

An entered bridge presents Enable and Disable without a credential challenge.
The selected `hacker-elite:world.lan-isolation` provider uses
lan-isolation-v1, behaviors-v1, API 1 and null state_schema. Its `apply(enable)`
operation shares the [lock hosts](#captured-lan-authentication-servers-and-locks).
Only slots 0 and 1 are available, and the only writable field is `enabled`.
Each slot is a nullable lock node reference on the same computer. The default
[LAN View](#lan-view-labels-and-previews) captions the assigned locks as
Lock A and Lock B, or combines the captions when both slots point to one lock.
Inspecting the bridge does not discover the locks or change their state.

The default Enable closes the first lock and opens the second. Disable opens
the first and closes the second. The provider tests staged path membership
for the first slot on Enable and the second on Disable. If both slots point
to the same lock, the second write determines its final state. Either command
can still trigger a reset through that shared slot. On a path match, C++ returns
the current node and path to the entry, clears pursuit, revokes access, and
reopens LAN View. An active connection trace continues on the same route with
its existing cursor and deadline.
For a dialled modem, Desktop prepares the modem password field before committing
the lock changes, then opens it with LAN View.
If the path is unaffected, the page stays on the bridge. The command rejects
stale world, node, page and path before publishing either lock change.
Entering a node without an entry page keeps the bridge dialog visible.
F5 can still replace the [status labels](#external-lan-router) on this page.
Enable and Disable take effect only while the bridge is the active node.

[Body 72](sessions.md#saves-and-compatibility) retains the ordered assignments
and the separately saved lock flags. The [native evidence](../evidence/ordinary-missions.md#lan-isolation-bridge)
maps the command and the factory's level-zero choice 3. The
[generated modem](../evidence/ordinary-missions.md#generated-lan-modem) exercises
the same reset at a dial-up location.
The [bridge replay](../../tests/mainframe_access.cpp) reopens with the first
approach locked, follows the alternate route, and uses Disable to reopen the
original approach on the same connection. The replay leaves the saved profile
and lock state on disk intact.

### Links browser

The [game entry](runtime.md#game-entry) requests the `links` collection for
`gateway.links` (saved), `internic.directory` (directory) and `links.list`
(company). The selected [view](../../packs/hacker-elite/src/ui/screens/links.lua)
returns a page from `open()`. Its `compose(page, source, height)` returns
that page after declaring the layout. A replacement of `hacker-elite:links`
must support all three sources. Replace one route to change just that source.

- `host.rows(capacity, pitch, keyX, nameX, filter, headers, hideMarked, legacyLimit, missingKey)`
  sets visible count, spacing and text offsets. Filters use ASCII case folding
  with `display-contains` on localized names or `canonical-prefix` on canonical
  names. The flags keep headers visible below capacity and hide the action
  for stored rows. The byte limit applies to legacy ASCII display only.
  Missing hosts use the supplied catalog key and never match a nonempty filter.
- `host.box(role, x, y, width, height, key, tip, id)` declares each control
  once. Supply `title`, `subtitle`, `key`, `value`, `corner`, `scroll`, `filter`,
  `input`, `row` and `action`. Remote pages add `close` and saved Links adds
  `status`. The list repeats row, action and status boxes by pitch, appending
  the zero-based slot to each ID. Icon keys name TIFF stems under `graphics/`.
  Supply qualified catalog keys for text and tips. Company titles receive
  the named `company` argument.
- `host.status_icons(alternate, hiddenTip, normalTip, colouredTip)` supplies
  the second image and the three tooltip keys. Mode zero hides the icon.
- `host.filter_key(key, while_paused)` binds a named key to the filter control.
  Declare up to eight distinct keys. The bundled view binds Return and Keypad
  Enter while running, which remains the default for views without declarations.
  The editor gives active IME composition priority over these bindings.
- `handle(page, action, stored, source, display, available)` receives the
  mapped role and current row facts. The view can request `dial`, `filter`,
  remote `store` or `close`, or saved `remove` with an empty argument.
  Saved `display` takes the next mode as a string from `"0"` to `"2"`.
  The [adapter](../../src/app/link_source.cpp) checks the captured index,
  address and session before publication. The default view hides Store on
  stored rows. A replacement can expose Store there and the host passes the
  checked request to the selected [link discovery rule](#link-discovery).
  [Removal permission](tutorial.md#l2b-link-permission-and-c-links-view) belongs
  to the selected game rule.

With the expanded map active, Desktop calls the
[remote Links map policy](../../packs/hacker-elite/src/app/desktop/remote_links_map_handoff.lua)
with `handle(operation, action)`. The operation is `internic.directory` or
`links.list`, and the action is `open` or `close`. Return `keep` to publish the
destination beneath the expanded map or `collapse` to restore the compact map.
On Close, `stay` leaves Links and the map open. The default collapses on open
and stays on close. Row and filter input remains blocked while the map is
expanded. Desktop validates the close destination against the current
connection and prepares its controls before retiring Links. An invalid choice
or failed destination preparation preserves the source controls, map,
connection and grant.

F5 rebuilds the active route with the applied filter, editable draft, focus
and separate row and thumb offsets. Remote lists retain their opening snapshot.
Failure keeps the old controls and selection. Success retires their callbacks.
The [saved](../../tests/lua/scenarios/saved_links.lua) and
[remote](../../tests/lua/scenarios/remote_links.lua) journeys cover all three
routes and an independent two-row company layout.

### Link discovery

The [selected rule](../../packs/hacker-elite/src/game/world/link_discovery.lua)
`hacker-elite:world.link-discovery` has no state schema and exports
`choose_display(source: string, saved: boolean, display: integer) -> integer`.
The source is `company-phone`, `company-links` or `internic-directory`.
The host supplies only whether the validated target is already saved and its
current map marker. The rule has no host operations.

Return `-1` to keep both the link list and map marker as they are. Return
`0`, `1` or `2` to store the link and set its marker to hidden, normal or
colored. The host prepends only missing addresses, preserving the order of
existing links. By default, Company Links and Directory store missing
addresses with a normal marker and skip duplicates. Phone discovery reveals
hidden markers and retains existing colors. An invalid result or provider
failure rejects the entire candidate. The same saved link and host fields
persist the result.

### InterNIC directory

The directory captures listed SessionHosts
in canonical cohort order. Listed is independent of displayed, running, private,
saved-link and canonical-computer facts. The native VLocation index order remains
an explicit standalone adaptation. The [Links browser](#links-browser)
selects the display-name filter. Opening it consumes no RNG and adds no saved field.

The directory shares gateway row geometry, alternating backgrounds, hover borders
and case-insensitive ASCII name substring filtering. Headers always appear;
Filter/input and the scrollbar appear when the captured full list reaches the
visible-row count. The filter field leaves room for Close, which returns to
InterNIC's public menu. links.directory.subtitle, links.store.tooltip and
links.close.label/tooltip supply the new English captions; existing links.header.*,
links.filter.* and public-service.internic.title remain shared. Names use the
owning host's selected display recipe and retain UTF-8 rendering.

GameSession::prepareDirectoryLink requires the current InterNIC connection and a
listed target. Its SessionLinkDiscovery candidate captures the complete world,
session revision and connection epoch. It applies the selected
[link discovery rule](#link-discovery) to the checked target. Publication
preserves borrowed file banks, credentials, connection, authority and RNG.
Stale, consumed or foreign candidates reject before swapping prepared links and visibility.

Clicking a directory row requests a direct dial, independent of saved Links.
The old connection is retired through the existing checked dial flow. It does
not store the selected link; selected connection admission still owns access to
the destination. Expanded-map actions remain suppressed. Directory callbacks
capture the connection epoch and cannot act after reconnection. IP Lookup can
publish a discovered link while this view is open without replacing it with
gateway Links. Failed directory preflight retains the InterNIC menu and world.
[Native mapping and limits](../evidence/links.md#internic-public-directory).

### Public password administration

The [password form](#remote-password-form) checks the visible caption through
the selected authentication rule after each enabled update. A mismatch is quiet.
A known empty secret can accept the initial empty caption. Return inserts LF in
the highlighted field and Escape clears it. Unfocused Escape does not navigate.

Desktop preflights the administration page and accepted-login cue before publishing
the checked grant and distinct password log. Original password controls remain
registered through that preflight; stale/failed sources publish nothing. Selected
logs.read permission controls the dimmed/active Access Logs row. Close/Escape
returns from computer Logs to administration; Exit returns to the public menu.
The [public menu](#public-service-menus) keeps Exit usable when a provider denies Logs.
Bank entry retains its separate three-child parent requirement. The
[native controller record](../evidence/password-administration.md#internic-controller)
owns geometry, keyboard, remembered-code and timing evidence.

Customer permissions use the selected authentication contract above. The
[entry check](../../tests/public_service_entry.py) covers selected names/text/admission,
role relocation/absence, actual map/link routes, stale callbacks, cancellation,
preparation rollback and menu pixels. Optional --retail reads local assets on the
macOS host. [Native mapping and limits](../evidence/initialized-computers.md#public-bank-and-internic-entry).

### Connection admission

The `connection` export receives the target and immediate
preceding route address, their raw canonical company identities, and the target's
running/externally-open facts. Missing canonical companies are empty strings;
initialized targets without canonical facts receive true for both flags. No
caption is treated as an owner. Raw ownership of initialized adapter hosts is
not modeled by this API yet; they cannot establish company trust for a canonical
private target. The default ordinary population uses canonical public hosts for
such routes.

The selected rule returns exactly `allowed`, `offline` or `private`. These are
semantic outcomes, not screen names. Default Lua checks running first, then denies
an externally closed target unless the preceding computer's company matches
exactly. Intermediate hops' running/external flags are not admission checks.
No RNG, clock or account observations are available to this export. Custom
providers can replace the decision from the same facts. Invalid output, forbidden
host use, provider failure or cancellation retires the owner without fallback.

GameSession prepares connection security first, then admission, matching the
native Connect/RunNewLocation order. It stages the final route as either the
requested route or the single local gateway. Commit revalidates the captured
security/account/world facts, applies prepared security effects and retires a
rejected connection's transient security binding. Explicit disconnect does not
invoke admission and remains available after a rule failure. A rejected candidate
never creates an active principal or a briefly visible connected target.

An admitted map or quick-link dial asks the [game entry](runtime.md#game-entry)
for its requested screen and resolves it through the selected landing view.
The [rejected dial policy](../../packs/hacker-elite/src/app/rejected_dial.lua)
instead receives `handle(outcome)` with `offline` or `private`, including
on the account shortcut. It returns a registered form operation with no data
source or parent. Desktop prepares the form, header and map before committing
the already-checked outcome. A failed selection or preparation preserves the
previous page and session.

The default returns `gateway.connection-failure`. The
[form](../../packs/hacker-elite/src/ui/screens/connection_failure.lua) receives
`compose(page, address, initial, count, selected, changed, outcome)` with
the local gateway address and the original outcome. It returns `"form"`
and selects `desktop.gateway.connection.<outcome>.{title,subtitle,body}`.
The message reveals over 2000 ms. The [shared dismissal controls](security.md#disconnection-notice)
return to Links even during the reveal. F5 keeps the selected operation,
outcome and reveal start time without retrying admission or writing a save.

### Internal Services administrator File Server

The authenticated Internal Services Admin menu opens the computer's existing
File Server bank when the selected `files.list` permission allows it.
The default requires security 1. Entry records the normal paired access log
after successful page preparation. File rows use the same Firewall check,
access logs and targeting as other File Servers. With File Copier, the player
can copy the reader to gateway Memory and launch
[Agent Directory](tasks.md#agent-directory) from the software menu.

Close or Escape returns to the Admin menu under the same grant. A failed page
preparation keeps the preceding menu and leaves the bank and logs intact.
[Native page and bank evidence](../evidence/file-servers.md#uplink-internal-services-administrator-file-server).

### Internal Services administrator Security

The authenticated Internal Services Admin menu opens Security under the
selected `host.admin` permission. The [shared Security view](security.md#remote-security-view)
shows the current computer's device levels and states. Close or Escape
returns to the same authenticated Admin menu.
[Native page and controls](../evidence/criminal-authentication.md#remote-security-settings).

### Dedicated file-server interface

ComputerLayout::FileServer is a captured C++ layout fact. File-server factory
births set it independently of script-selected security fields; exact-name reuse
preserves the existing layout. [Body 52](sessions.md#saved-computer-layout) retains
it. Missing older facts stay unknown. C++ never infers this layout from type 0,
a displayed name, a file bank or a mission's delivery reference. Other computers
keep their existing role/type adapters.

The captured file-server layout selects the normal UserID form and direct file
bank destination. Company titles use remote.company.title and both subtitles use
remote.files.subtitle, preserving native "File Server" capitalization. Known
codes fill the fields without granting access. Invalid credentials retain the
same form and reveal the existing caption. There is no welcome or intermediate
menu. The file bank uses the existing native rows, free intervals, scrollbar,
Firewall policy, scoped targeting, File Copier and file-change preflight.

world.authentication's existing computer_role() host reports file-server for a
captured layout. The default permits only files.list, for any authenticated
security value. The native direct page has no menu threshold; the temporary
account's security 3 is not a new file-list cutoff. Other operations remain
denied. Custom authentication policy can deny or replace that permission; there
is no default fallback or C++ duplicate permission rule.

Desktop first prepares authentication, selected file permission and the next
[remote view](security.md#authorized-remote-file-server). It borrows the pending
result only during construction,
renders a preflight without active callbacks, and expects the next grant epoch.
Only successful publication commits authentication, login/file-entry paired logs,
security, page replacement and login sound. A failed permission, writer, missing
bank, view preparation or stale layout preserves the source form and world.
Callbacks require the committed principal, session/revision, route, epoch and
current registrations. Disconnect and restore retain no live authority or task.

The dedicated page's Close identity uses next page -1. Close and Escape consume
their action but leave the page and grant intact. They do not invent a menu or
log out. Existing company/test screens retain their respective return pages.
The [Lua view](security.md#authorized-remote-file-server) selects the Close
identity and handles both actions. The [native mapping](../evidence/file-servers.md#live-dedicated-file-servers)
and [default/custom, transfer, rollback and restore check](../../tests/delivery_server.py)
cover the path. Default ALL target selection and checked live generation remain
separate work. Other file-page producers and row-access logs retain their current
limits; this slice adds entry evidence for the dedicated UserID transition.

### Ordinary target interface

Desktop and RemoteComputer select a canonical type-2 computer before considering
initialized IP adapters. Other canonical types do not acquire a type-2 screen
through an address match. Public type-1 computers can be route hops; their own
public/company-info screens are not implemented yet. Display names and raw company
identities do not select capabilities.

An accepted type-2 connection opens UserID directly with the canonical company
title and Log in subtitle. The selected credential/authentication/permission
owner remains authoritative. Password Breaker uses the same C++ field targeting,
work and discovery flow. Successful login preflights a four-entry menu before
publishing the grant. File Server, View records, View links and Admin retain native
page identities 2/4/6/7 and 250/500/750/1000ms row arrivals. Selected denial dims
an entry and removes its callbacks.

Admin opens the company administration menu under the existing host.admin
permission. It retains the company title, Admin menu subtitle and native ordered
View logs/page 3, Security/page 5, Console/page 8 and Exit/page 1 identities.
The first three rows use selected logs.read, host.admin and console.open
permissions, respectively. Exit requests a return to the authenticated main menu
without granting an operation. Security displays device names, numeric levels and
states under the current administrator grant. Use the status control to
request a [device toggle](security.md#administrator-device-toggles).
Close returns to the Admin menu. The Global Criminal Database exposes the
same page from its main menu under `host.admin`.
Console uses the shared [command interface](../../src/app/console_page.h).
[RemoteView](../../src/app/remote_view.cpp) captures the grant epoch for both
menus. Authenticating the same principal again retires the old actions.

View Logs opens the shared remote view over the canonical computer bank.
Its title is the company name, rather than the computer's longer raw name.
Close/Escape preflights the administration menu and its current child permissions;
Exit then preflights the main menu. Navigation changes no grant, evidence, RNG or
storage. Failed text, image or renderer preparation preserves the preceding page.
The existing live Log Deleter runs through these rows without a separate tool
implementation. The [remote menu](#remote-computer-menus) selects the
`remote.company.admin.*` submenu text.
Bank PasswordScreen uses the separate three-child contract above. [Evidence](../evidence/access-log-tracing.md#company-administration).

File Server reuses the actual SessionHost FileBank, row generation, firewall/tool
permissions, File Copier and Memory placement. Its company title, File server
subtitle and Close-to-page-1 identity replace the test-machine adapter's headers
and next page. Test-file display aliases apply only to the initialized test
screen; an ordinary file with the same raw title keeps its own name. Return and
disconnect preserve the existing grant/route/cancellation checks. Missing banks
or failed text/renderer preparation retain the preceding page and world state.

View records opens the [company record browser](records.md#company-host-records).
View links uses the shared [Links browser](#links-browser) under the
selected `links.list` permission. It captures eligible canonical computers in
saved cohort order, independently of listed or saved status. The selected
`hacker-elite:world.company-link-eligibility` rule has no state schema or game
host operations. Its `matches(company: string, name: string) -> boolean` export
receives the connected company's raw name and the candidate computer's raw
name. The default compares the prefix, folding ASCII letters only. Store
checks the same rule against the current canonical target before preparing
[link discovery](#link-discovery). A provider failure aborts the operation.

Filter narrows the captured list by raw name prefix. The renderer uses the
existing catalog names. Close returns to the authenticated company menu. A row
click dials through the existing disconnect/dial flow. Opening, filtering and
closing leave access logs and grants unchanged.
[Native evidence](../evidence/links.md#company-internal-services-links) covers
the location index and the standalone ordering.

The English catalog provides `remote.company.title` with a named company
string, the UserID, menu, file, Records and Links subtitles, menu labels,
tooltips and feedback. Lua owns the raw company name and stored account/security facts. The
[native and source mapping](../evidence/ordinary-missions.md#ordinary-target-interface)
records delivered scope and the generated-target UI/copy check.

### Canonical account observations

GameSession captures canonical company/computer
facts when preparing its rule owners. Known facts, including empty account/system
lists, are explicit data. They do not trigger an initializer fallback.

| Authentication host | Scope and result |
| --- | --- |
| computer_type() -> integer | All four exports; stored target type, or -1 when no canonical computer was supplied for this address. |
| initialized_known() -> boolean; computer_role() -> string | All four exports; captured initialized preparation and target role. Empty role means unknown or known absence, distinguished by initialized_known. Role strings include the stored identities and runtime roles. The live main-server permission query reports `lan-main-server`. No account or mutation capability. |
| account_count() -> integer | authenticate or credential; count of canonical accounts, zero for an absent record. |
| account_name(index), account_code(index: integer) -> string | authenticate or credential; raw name/password at a zero-based checked index. |
| account_security(index: integer) -> integer | authenticate or credential; that account's nonnegative security level. |
| login_difficulty() -> integer | authenticate or credential with a known canonical computer; its stored UserID difficulty. |

The snapshot is owned C++ data, not mutable provider state. Inputs are validated
before activation, and scripts receive no pointers or container mutation API.
Permission calls cannot read passwords or use grant/deny. Default authentication
and credential lookup share the canonical account function, including native
semicolon sanitization; credential results retain the requested name for known
code identity. C++ wraps provider errors without entered or stored credentials.
Invalid indices/phases, malformed results or provider errors retire the owner
without publishing or falling back.

The same selected account authority validates remembered codes for every route
entry and chooses the lowest valid security level. Password Breaker uses the
stored password/security/difficulty; its progress, RNG, discovery and login remain
separate checked operations. Security describe receives a copied SecurityComputer
for known canonical hosts. The default preserves its type/speed/action/ordered
systems; custom rules can return different valid descriptions or unavailable.
No secret is passed to the security rule. Its existing trace, monitor and firewall
permission mechanisms consume the accepted description.

External mutation of these facts invalidates current opened rule owners. Connected-target
preparation, login and security publication require the captured canonical facts.
Changed facts invalidate access/password work; disconnect remains available.
Restore prepares fresh owners from the saved facts.
The [checked system publication](security.md#checked-system-disable-publication) below can
update flag authority without discarding unchanged credentials or valid access.
There is no live account or metadata editing API yet. Private/offline connection
outcomes and their C++ screens are implemented. Ordinary C++ destination routing
and type-2 target UI are implemented. Active tracing now composes
[selected caught phases](security.md#active-caught-publication) for warning, code,
fine and legal effects. Consequences read the canonical computer action even
when a custom security description changes trace metadata.

Default permits uses the native menu thresholds for these semantic game
operations. C++ passes canonical values from RemoteOperation, not translated
captions or control IDs.

| Operation | Maximum permitted level |
| --- | --- |
| news.read, missions.list, software.purchase, hardware.purchase | 10 |
| gateway.exchange, rankings.read, help.read | 10 |
| host.admin | 1 |
| files.list, logs.read, console.open (test machine only) | 10 |
| files.list, records.read, links.list (ordinary type-2 internal services) | 10 |
| logs.read, console.open (ordinary type-2 internal services) | 1 |

host.admin also uses level 1 on ordinary type-2 internal services. Uplink's
news/mission/purchase/gateway/rank/help operations remain specific to Uplink
Internal Services. Host identity is part of the decision; a level-1 principal
alone grants no operation on another host. Permission calls remain queries,
not game progression.

Permission is not successful execution. T7b implements software purchases;
other destination mechanics remain separate work. Their future validated backend operations must enforce
permission themselves; dimming a menu is not that authority.

GameSession::prepareAuthentication returns a move-only accepted outcome, or
no value on denial. It changes no live rights/world/storage. Commit checks the
owner, session revision, access epoch, complete route, connection, account
snapshot, active provider and any live password-child proof, then publishes once.
The session outlives its preparations. Another grant supersedes old preparations. Denial retains a
valid same-connection grant. Provider/type/budget/duplicate/missing outcome
failures publish nothing, latch the context and revoke effective access with
diagnostics naming the selected provider without its exception text or entered
credentials. There is no fallback.

Every runtime connection publication uses prepareConnection/commitConnection.
It validates the route and rechecks its source before one swap. Successful
publication revokes access and advances the epoch, including same-route
reconnects. Failed/stale/foreign/consumed publications preserve the live state.
Mutable SessionState remains a legacy C++/fixture interface; connection writers
must use this publication API. Observed profile/host/route changes invalidate
grants too. Arbitrary unobserved mutation and restoration of raw C++ fields is
outside this API contract.

remotePrincipal is absent for Guest. permitsRemote requires a current committed
principal. Save preserves live access; successful restore disconnects and starts
with none, following the existing standalone restore policy. Failed restore or
logoff preserves it. Successful logoff/reset destroys it. No principal, epoch,
candidate or authentication VM is serialized. Native security serialization is
not claimed. Existing supported saves retain their field layout and reopen
with fresh selected rules; saved gameplay metadata remains diagnostic.

The
[custom test fixture](../../tests/fixtures/rule-packs/org.example.authentication/manifest.json)
deliberately grants level 8 and rejects hardware purchasing through the same
public API. It is transient authentication policy, not L3 recurring saved-game
acceptance. The [contract](../../tests/world_authentication.py) checks native default
vectors separately from custom rules, publication, failure and save/restore.
[Evidence](../evidence/internal-services-entry.md) records the native mapping and
remaining record-bank, log and trace work. No UI flow, widget or presentation
host is added.

### Remote welcome screens

After connection approval the [game entry](runtime.md#game-entry) chooses
the first form. By default it opens
[`hacker-elite:remote-welcome`](../../packs/hacker-elite/src/ui/screens/remote_welcome.lua)
for the Test Machine, Academic, Social Security and Criminal databases. It
maps Return and Keypad Enter to `return`, passes button actions through
and reports `welcome` to the tutorial. The form shares a layout widget with
[public welcomes](#public-company-bank-and-internic-entry). Each view owns
its actions and button labels.

`compose(state, address, initial, count, selected, changed, site, computer)`
returns `"form"`. The [form](runtime.md#sheets-and-forms) has zero records.
`site` is `test`, `academic`, `social-security` or `criminal`. Academic and
Criminal supply the computer name for the title. The others pass an empty
string. The view chooses catalog keys, starts the two-second body reveal
and centers Start the test or Log in below it.

`handle(state, action, running, site)` accepts `start` or `return` immediately,
including while paused. It sends `host.command("continue", "")`. The
[sign-in policy](../../packs/hacker-elite/src/app/remote_welcome_sign_in.lua)
receives `handle(site, requested, ...)`. The remaining arguments are the
entry operations allowed by the current site. Return an offered operation
or an empty string to keep the welcome open. A site with required challenges
offers `challenges` for the [challenge list selector](software.md#high-security-challenge-view)
and `<site>.challenges` for direct form selection. Other sites offer
`<site>.userid`. Existing welcome forms may still request a specific offered
operation. The host checks the result and the live connection before opening
a child. Choosing an entry issues no grant. Failed entry leaves the welcome open.
[Reload](runtime.md#development-reload) resolves the site's route again
and restarts the welcome without reconnecting. A missing view, a request
for data or a parent menu, or an invalid tutorial tag leaves the previous
selection in place.

### Remote computer menus

The [remote computer classifier](../../packs/hacker-elite/src/app/desktop/remote_computer_kind.lua)
receives `handle(role, ...)`. The role is `initialized` when the host has a
captured initialized role, or `unassigned` otherwise. The remaining arguments
are eligible screen keys backed by the captured host and computer facts.
An active LAN main server offers only `lan-main-server` for its current route.
Return an offered key or an empty string. The host rejects unavailable keys
and checks connection, challenge and access authority independently.

The bundled classifier gives file and personal layouts priority, then banks,
then supported initialized roles. Without a captured role it uses the
criminal, academic, social security, mainframe and company adapters in that
order, followed by the legacy internal and test adapters where eligible.
The classifier uses the desktop's loaded selection across form reloads.

The [menu route policy](../../packs/hacker-elite/src/app/remote_menu_route.lua)
receives `handle(site, admin)` when a checked transition requests a menu.
It returns an operation registered through the [game entry](runtime.md#game-entry).
The [bundled definitions](../../packs/hacker-elite/src/app/remote_menus.lua)
map `<site>.menu` and `<site>.admin` to the shared
[remote menu](../../packs/hacker-elite/src/ui/screens/remote_menu.lua)
and supply ordered actions and page numbers.

A replacement may use a scoped variant such as `test.menu.shortcuts`.
The operation is limited to 128 bytes. The host validates the site, menu
role and operations collection before publishing the view or its pending
grant. Reload uses the published operation. Returning from a child
selects the menu again and applies that route's accepted reload selection.

When a child requests its parent, the
[source policy](../../packs/hacker-elite/src/app/desktop/remote_return_source.lua)
receives `handle(source, branch)`. The source is the current operation ID
or `remote-menu`. The branch is the active route variant, or empty. Call
`host.command(page, role)` once and return `source`. The page is a nonempty
name of up to 128 lowercase ASCII letters, digits, and hyphens. The role is empty or
`native-child`. The bundled policy uses `native-child` for Links, stock
quotes, and console requests.

The [eligibility policy](../../packs/hacker-elite/src/app/remote_return_eligibility.lua)
receives `handle(page, site, parent, native_child, ...)`. The parent is the
view's declared menu or an empty string. The remaining arguments give the
available destinations based on the current connection and access.
Return a space-separated list of eligible destinations, with each listed
once. The host rejects an unknown, repeated or unavailable destination.

The [remote return policy](../../packs/hacker-elite/src/app/remote_return.lua)
receives `handle(page, site, parent, ...)` with the eligible destinations
as separate arguments and returns one of those names. The bundled policy
prefers the page's usual parent when eligible and otherwise uses the first
eligible destination. Computer destinations use `main-menu` and
`administration` and resolve through the menu route policy. Service
destinations use `public-menu`, `public-administration`, `personal-menu`
and `bank-menu`. The host rechecks the selected destination against the
offer list and current access before the adapter's publication checks.
An invalid choice leaves the child published.

`compose(state, address, initial, count, selected, changed, site, admin, name, reports)`
returns `"form"`. The first six arguments follow the [form contract](runtime.md#sheets-and-forms).
The menu has no list records. It receives these extra inputs.

- `site` identifies `internal`, `test`, `company`, `mainframe`, `lan-main-server`,
  `academic`, `social-security`, `criminal` or `stock-market`.
- `admin` selects the submenu for Internal Services, company or stock market.
- `name` gives the company for company and mainframe titles, the computer
  for academic and criminal titles, or an empty string for a fixed title.
- `reports` counts [campaign entries](services.md#campaign-program-version-report)
  on the Internal Services main menu. All other menus receive zero.

During composition, `host.permitted(operation)` checks the pending login or
current grant. Entry menus cache each result for that composition and
accept only operations requested and allowed there. Logs requires the
administrator submenu on company computers and the Stock Market. The
company Console also requires this submenu. Missing and denied operations
return false. The base view dims
the icon and label and omits both actions for a denied operation. It binds
an enabled pair to the same action. `handle(state, action, running)` requests
`host.command("select", operation)` or, on a submenu, `host.command("close", "")`.
The adapter rejects selections outside the allowed set. Desktop rechecks
the grant or the [retained LAN choice](#captured-lan-main-server)
before dispatch. A replacement cannot authorize itself.

Desktop supplies candidate child adapters for authorized operations on the
published menu. The session and adapters validate the connected resources.
The
[child eligibility policy](../../packs/hacker-elite/src/app/remote_menu_child_eligibility.lua)
receives `handle(site, admin, operation, ...)` with those adapter names as
trailing arguments. It returns an ordered, space-separated subset. The default
owns visibility by site and menu for Files, Console, Records, Links and Quotes.
It offers entry to Administration from a main menu and offers the security page
from Administration or directly from the Criminal Database. Most adapter names
match their operation. `host.admin` can also use `administration-cypher`,
`administration-menu` or `security`.

If the subset omits every destination for the clicked operation, the menu
stays open and reports that the page is unavailable. Otherwise, the
[menu child policy](../../packs/hacker-elite/src/app/remote_menu_child.lua)
receives the same signature with the filtered names. The default opens the
selected operation and prefers a registered `host.admin` view when offered.
A replacement can choose another offered destination. For Files and Logs
it can return the offered name and a registered operation separated by
one space, such as `files.list files.list.compact`. A custom operation starts
with the adapter name and a period, is at most 128 bytes, and declares that
adapter with [`host.adapter`](runtime.md#game-entry). Returning the offered name
alone opens its default operation.

The host rechecks authorization for the offered adapter and binds the data
from the current connection. A retained LAN menu must supply a choice for
the target operation. Reload keeps the published operation and rejects a
changed adapter or data source. An invalid selection leaves the current
page and game state in place.

With the expanded map active, the
[child map policy](../../packs/hacker-elite/src/app/desktop/remote_child_map_handoff.lua)
receives `handle(site, admin, child)` after the destination passes the access
check. It returns `collapse` to restore the compact map with its animation
phase, or `keep` to open the child beneath the expanded map. The default
collapses. The Links adapter uses its [own open and close policy](#links-browser).
An invalid choice or failed page preparation leaves the menu controls, map
and grant intact. The player can dismiss the error and retry.

[Development reload](runtime.md#development-reload) applies to the shared
menu provider. It restarts row motion and keeps the current login. During
login the menu and sound must prepare before the grant is published.
A failed composition leaves the previous page in place.

### Remote password form

The [game entry](runtime.md#game-entry) resolves `<site>.password` to
`hacker-elite:remote-password`, requests `codes`, maps control actions and
reports `other` for the tutorial. A missing route, another source or a parent
menu cancels navigation. Each site keeps its own accepted F5 selection.

The [single-field Lua form](../../packs/hacker-elite/src/ui/screens/remote_password.lua)
chooses the panel image or measured layout, headings, field bounds, tooltips,
remembered-code control and actions. The [adapter](../../src/app/password_screen_page.cpp)
keeps entered text, editing and the current challenge in the host.

- `open()` returns a nonempty state of at most 256 bytes.
  `compose(state, address, initial, count, selected, changed, site, name)`
  receives the company or owner and one of `internic`, `introversion`,
  `protovision`, `plot-personal`, `bank`, `lan-main-server`, `lan-authentication`,
  `lan-modem`, `lan-terminal` or `lan-log-server`. Return `"form"`.
- Bind one stationary, nonempty region with `host.input(id, pace)`.
  This masked field receives both tool results and remembered codes. The pace
  is 1 to 60,000 ms per UTF-8 byte. The default form uses 50. The host
  reveals whole graphemes.
- When `count` is one, `host.cell(1, "value")` gives a text reference to the
  first stored record for this host and node scope. Otherwise there is no row.
  `handle(state, action, running)` can request `command("prefill", "")` to
  reveal the first quoted value without interpreting NAME/CODE fields, or
  `command("target", "")` to target the selected tool. Both require a running
  session. Neither action submits credentials or grants access.
- Declare `host.password_submission()` once during composition to choose
  submission timing. On an enabled update after the visible reveal advances,
  the host calls `handle(state, "poll", true, elapsed_ms)` in an instance
  retained for this form. Time is measured from construction. Issue
  `command("submit", "")` and return the same state to evaluate the visible
  field, or return an empty string to wait. The form can also request that command
  from a control action. The host delivers at most one request per update.
  Entered text and the captured secret stay in the host. The bundled form
  requests evaluation on every eligible poll, including on an empty field.
  Forms without the declaration keep automatic evaluation. An invalid
  poll stops that instance's submission policy until reload.
- [F5](runtime.md#development-reload) prepares and draws a fresh form before
  replacing the old one. Failed preparation keeps the typed text and controls.
  Success clears the input, retires pending access proofs and invalidates tasks
  bound to the old field. The current site still determines whether success
  returns to a [parent](software.md#high-security-challenge-view) or enters
  the destination directly.

### Remote UserID form

The [game entry](runtime.md#game-entry) resolves `<site>.userid` to
[`hacker-elite:remote-userid`](../../packs/hacker-elite/src/ui/screens/remote_userid.lua).
It requests the `codes` collection, maps control actions and reports `user-id`
to the tutorial. The form chooses the headings, panel art, editable regions,
shortcuts, submission control and denial feedback.
Reference English uses the retail panel and Proceed images. Translated labels
use a 340-pixel panel and a text button. Both keep the 148×15 input fields.

`compose(state, address, initial, count, selected, changed, site, name, denied)`
returns `"form"`. The [form](runtime.md#sheets-and-forms) receives the
[menu site and title data](#remote-computer-menus). The additional sites
`files` and `bank` receive the company name. LAN nodes use separate challenges. Records 1 through
`count` are the connection's remembered codes in storage order, excluding
LAN entries. On initial composition, use the following operations.

- `host.inputs(name, code, submit, pace)` binds two distinct stationary
  regions and a third control on this form. Tab follows the declared order.
  The second field is masked. A discovered password reveals at `pace` ms per
  stored byte.
- `host.return_action()` opts the form into keyboard submission policy once
  per initial composition. After native focus and IME handling, the form
  receives `handle(state, action, running, repeated)` with `"return"` or
  `"keypad-enter"`. This call goes directly to the form. Returning an empty
  state without a command consumes the key. Forms that omit the binding
  activate the declared submit control after IME handling.
- `host.cell(i, "value")` returns a text reference. Pass it to `host.text_arg`
  as `code` for `remote.internal.userid.known-code`. The caption clips
  horizontally. Changing its wording or quotes leaves the stored value intact.
- `host.shortcut(key, i, fallback, pace)` associates a key with one record,
  a default name for a password-only record and a pace in ms per grapheme.
  A [replacement form](../../tests/fixtures/view-packs/signin/src/ui/screens/signin.lua)
  can change the controls, names and pace without changing authentication.

For pointer input, the game entry maps the control action before calling
`handle(state, action, running)`. The form requests `prefill` with the shortcut key.
The other commands take an empty argument. `target` assigns the selected
task to this form. `submit` passes the visible fields to `world.authentication`.
The view script cannot read entered values. A denial calls `compose` again
with `denied` true to update feedback. [F5](runtime.md#development-reload)
selects the site's route again and starts a fresh form on success. Failed
preparation preserves the current controls, field values and action mapping.
Other sites and the welcome and menu on the same site retain their own routes.

Known-code clicks retain the native two-quote admin and four-quote name/code
branches. Other quote counts leave fields alone. They animate whole graphemes
at 50 ms each, without an authentication call or forced focus. The bundled
form maps Proceed, Return and keypad Enter to `submit`. This submits the
current visible fields, bounded to 127/63 bytes without splitting
graphemes. It does not finish pending prefill. A denied login reveals the
failure caption at the same pace. An accepted grant and its destination
publish together after all fallible presentation work.

After credentials prepare a grant, the [UserID landing options](../../packs/hacker-elite/src/app/userid_landing_options.lua)
receive `handle(site)` and return a space-separated list of destination IDs
in preference order. The host checks those IDs before passing them to the
[landing policy](../../packs/hacker-elite/src/app/userid_landing.lua) as
`handle(site, ...)`. That policy returns one offered ID. The bundled policy
takes the first. Both receive only the site key and presentation options.
UserID uses the form's accepted view selection for these policies and the
authentication cue. F5 applies changes to the next submission.

| Site | Default destination | Other offered destination |
| --- | --- | --- |
| Dedicated File Server | `files` | |
| Bank | `customer-menu` | |
| Criminal and Mainframe | `challenges` | |
| Test Machine and Company Internal | `main-menu` | `files` |
| Other supported UserID sites | `main-menu` | |

The host requires `challenges` for a protected login and `customer-menu`
for a bank login. Ordinary logins can offer `main-menu` and `files`.
`files` requires `files.list` under the pending grant. A rejected option,
denied permission or failed destination leaves the current form and
session intact.

The [authentication audio policy](../../packs/hacker-elite/src/app/authentication_audio.lua)
receives `handle(method, site)` for a prepared UserID or Password grant.
The method is `userid` or `password`. The policy receives the site's route key
without the submitted values or grant details. It returns an empty string
and can request `host.play(file, percent)` with a canonical relative WAV
name under `sounds/` and a gain from 0 to 100. The default plays `login.wav`
at 25 percent. Denied attempts skip the policy. A failed cue request or
destination discards the staged sounds and leaves the grant unpublished.

### Internal Services presentation

The [UserID form](#remote-userid-form) and [menu](#remote-computer-menus)
use the `remote.internal.*` catalog IDs.

During login and the [administrator challenge](logs.md#remote-computer-logs),
the [remote view](../../src/app/remote_view.cpp) resolves
`host.permitted(operation)` against the pending grant and caches each result
for that menu. A replacement must query each operation it wants to select
during composition. Unknown operations and unavailable reports return false.
The menu accepts only a positive result from its own composition. Desktop
rechecks the live grant before navigation. A new grant invalidates the old
controls even for the same account.

A change to the report count refreshes only the main menu before the world
update commits. F5 selects each menu independently. Files, Logs and Security
return to the selected administrator submenu. Its close command restores the
main menu with the same grant. Permission queries can repeat, so providers
must keep them free of gameplay effects.

The [remote menu](#remote-computer-menus) displays the eight recovered rows
and inserts campaign reports before Rankings. It limits the visible list
to 22 entries. At that limit it reduces the row spacing from 30 to 29 pixels
to keep the final control inside the 768-pixel canvas.
The [Rankings page](services.md#agent-rankings) uses the selected Rankings
permission and returns to this menu. Permission failure does not publish a grant.

The [evidence record](../evidence/internal-services-entry.md#userid-and-main-menu-route)
maps native callbacks, clocks, art and explicit adaptations. Tool targeting,
login logs, administrator records/traces and later destination pages remain
separate work. Neither these transient permissions nor translated UI close L3.

### Test-machine presentation

Dialling the test machine from Links or a bounced map route opens its
[welcome](#remote-welcome-screens). Continuing reaches an empty UserID form
without authentication or fabricated known codes.
Native form behavior and connection-scoped grants are shared with Internal
Services.

The selected authentication rule supplies the account and permissions. The
custom example accepts tester/practice at level 7, permits Files and Console
and denies Logs. The [game entry](runtime.md#game-entry) selects `test.menu`
during login and on return from each child. The [remote menu](#remote-computer-menus)
asks for permissions against the pending login. Its three rows arrive at
333, 666 and 999 ms with empty tooltips.

Publish the grant, login cue and [trace trigger](security.md#security-rule)
together after the menu draws successfully. Failed preparation keeps the
form and publishes none of them. F5 reopens the menu under the current grant.
[Native evidence](../evidence/test-machine-entry.md) records the page numbers,
timing, text and limits.

## Remembered-code storage

The [remembered-code mechanism](../../src/game/access_codes.h) stores
discoveries on a prepared world candidate. Recording a code does not
authenticate an account, consume RNG or write a save. See
[native evidence](../evidence/access-codes.md).

The player's bank can hold multiple codes per host. Exact host/value duplicates
are unchanged. Two- or four-quote values use the first quoted field as their
storage key; matching host/key replaces the old entry by erase/append. Other
values append as opaque data. Labels do not define the key. A password-only
value's key is its password, while UserID prefill separately supplies admin.
No escaping is invented; extra apostrophes can make a value unparseable.
New insertions and protocol construction require UTF-8/NUL-free values up to
127 bytes. A full 256-entry bank permits duplicates/replacements, but rejects an
additional entry without mutation. Persisted legacy values retain their 128-byte
bound. Keys and protocol bytes are independent of translated captions.

HESESS01 body version 5 keeps address/value entries and expands their collection
validity. The player bank rejects duplicate values and colliding parsed keys;
message bundles permit distinct updates to the same key, with delivery still
unimplemented. Versions 1–4 retain their original per-host uniqueness checks
when decoded. Read/open converts in memory without writes; normal save writes
version 5. Base 0.106.0/runtime v106 record expanded initialization output validity.
Host signatures, Lua sources, eleven providers and null state schemas stay fixed.
Initialization's existing code(address, role) host can now declare distinct
account/agent keys for one host. Exact duplicate definitions still fail candidate
validation; this host is not GiveCode. message_link(..., true) still attaches the
first declared matching-host value. Remembered values never create account records.
Existing agents reopen with the selected content under the diagnostic-fingerprint
policy. The UserID controller shares the quote parser and preserves independent
row values; its existing viewport bound remains, with no new scrolling.
