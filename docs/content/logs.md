# Computer logs, deletion and recovery

[Content pack contracts](../CONTENT_PACKS.md)

### Computer access-log storage

HESESS01 body 25 requires logs on every canonical company-world computer. Null
means uncaptured evidence; an empty array is a prepared empty bank. Bodies 1..24
leave this field unknown and reject the added key. Current decoding rejects a
missing key. Pure conversion never creates evidence, calls Lua, draws RNG or
writes a file. Computer log banks are independent of account-owned financial
logs and the current player's catalog-backed purchase logs.

[AccessLogBank](../../src/game/access_log.h) is the shared C++ owner for computer and
financial-account raw logs. Its array has at most 4096 slots. Every slot has exactly
visible and original, each null or a raw log. A visible log requires an original;
holes and original-only slots retain their indices. A raw log has exactly date,
source, owner, type, suspicious and data. Date is nonzero unsigned-32;
type/suspicious are signed-32. Source is at most 23 bytes and owner at most 127.
data is exactly three nullable UTF-8 strings of at most 32768 bytes each. Null and
allocated empty strings differ. Text rejects embedded NUL. Append uses the array
extent and owns an independent original copy; it never fills a hole implicitly.

Computer banks participate in complete-world equality and validation. The codec
preserves every visible/original value, including raw historical sources and
owners that no longer resolve to live hosts or accounts. These strings are
stored evidence, not live access grants or developer-log payloads. Financial
account serialization keeps its existing fields and uses the same bank codec.

[Scheduled housekeeping](mission-scheduling.md#type-8-housekeeping) ages computer logs
by their visible dates and removes each expired pair. It compacts both
columns in order, discarding empty and original-only slots. Account log banks
and unknown computer banks retain their captured state.

The [selected log-writing rule](#selected-access-log-writes) prepares missing banks
during live opening and records accepted connection/login/password/disconnect actions.
Pure decoding still preserves unknown banks. Logs presentation, deletion and
passive lookup are defined below; [tracing acceptance](../TRACING_PLAN.md) maps
their combined default/custom and saved UI checks.
[Native ownership/persistence and adaptations](../evidence/access-log-tracing.md#computer-storage)
record the recovered computer/account owner and standalone bounds.

Selected campaign scenes can add type-1 entries to captured computer banks
using the same append and original-copy mechanism.
[Campaign computer logs](sessions.md#campaign-computer-logs)

### Selected access-log writes

The stateless target hacker-elite:world.access-logs requires access-logs-v5.
Its eight required exports are prepare() -> nil, connect() -> boolean, login(name: string,
security: integer) -> boolean, password() -> boolean, file_server() -> boolean,
records() -> boolean, record_commit(ordinal: integer) -> boolean and
disconnect(tracing: boolean, traced: boolean) -> boolean. The optional feature
access-logs-console-v1 adds console() -> boolean. Without it a console event
rejects rather than falling back to another writer. A declared console export
without the feature stays unavailable; older eight-export providers remain
compatible. The base enables the feature and marks the target export optional. The
[runtime inventory](../runtime-inventory.md) owns current selection counts. Every call
activates the selected provider through ContentSet. An error or cancellation
discards all candidate edits and makes the live writer inactive; there is no
default fallback. The rule cannot change the clock, RNG, credentials or route.
These events add no saved fields or provider-state schemas.
The base budgets are 8 MiB heap, one million instructions and 32768 host calls,
covering all 512 computers and a complete 4096-slot bank traversal.

prepare runs after canonical domain/high-security preparation and before live
owners are created, including on restore without a dataset. It must capture every
unknown canonical bank as empty and preserve all known banks. It cannot append
past activity. The default creates empty banks without RNG. The selected
[computer factories](world.md#selected-central-mainframe-creation) generate
background entries at birth through their own host.

The per-invocation host API uses zero-based computer, route, slot and data indices:

| Host operation | Result and scope |
| --- | --- |
| computer_count(); computer_address(computer); known(computer) | Canonical computer count/address and bank preparation flag. |
| capture_empty(computer) | nil; preparation only, rejects a known bank. |
| route_count(); route_address(hop); route_computer(hop) | Captured route; computer index is -1 when the host has no canonical computer. |
| connection_owner() | Captured raw Connection owner; unavailable during preparation. |
| now() | Current nonzero unsigned-32 game date. |
| count(computer); present(computer, slot) | Sparse bank extent and visible-slot presence. Missing banks or out-of-range slots reject. |
| date(computer, slot); type(computer, slot); source(computer, slot); owner(computer, slot) | Visible raw fields; holes reject. |
| append(computer, date, source, owner, type, suspicious) | Appends independent copies with three null data fields and returns the new slot. Existing raw value bounds apply. |
| set_data(computer, slot, field, value) | nil; fills a string in both copies of a slot appended during this invocation. Existing evidence cannot be rewritten through this operation. |
| mark_suspicious(computer, slot, value) | nil; disconnect only, sets both copies' signed-32 flag on a visible slot. |
| password_text() | Password only; formats hacker-elite:access-log.password through the selected target's catalog authority. It receives no entered caption or credential. |
| login_text(name, security) | Login only; formats hacker-elite:access-log.login through the selected target's catalog authority. Level uses ungrouped signed decimal text. |
| file_server_text() | File-server entry only; formats hacker-elite:access-log.file-server without receiving input fields, filenames or credentials. |
| console_text() | Console entry only; formats hacker-elite:access-log.console without receiving command input. |
| records_text() | Record entry only; formats hacker-elite:access-log.records without receiving record values. |
| record_commit_text(ordinal) | Record Commit only; the argument must match the captured nonnegative signed-32 context ordinal. Formats hacker-elite:access-log.record-commit using ungrouped decimal text. |

Mutation is limited to route computers for connect and the target for login, password, file-server/record/console entry, record Commit or
disconnect. Preparation cannot use append/set_data/mark_suspicious. Boolean
results report the selected writer's handled/unavailable outcome, independently
of how many records it chooses to append. The default skips noncanonical route
hosts and returns false for incomplete connection scope or an unavailable target;
it does not fabricate a second log owner for legacy adapters. A canonical unknown
bank rejects live writes instead of silently dropping them.

Default connect writes type 4/source LOCAL at the gateway, type 5/previous source
at relays and type 2/previous source at the destination, in route order. Routing
entries store the next host in data[0]. A successful UserID login writes type 1
with the preceding source and catalog-formatted raw login metadata before the
admin trace evaluation. PasswordScreen acceptance separately writes type 1,
suspicion 0, owner PLAYER and the ghost source with data[0] Password authentication
accepted; the other data fields remain null. It runs without UserID Login or
Monitor evaluation and without any entered caption/secret in the log. Invalid
credentials write nothing. Console entry writes a paired type-1, suspicion-0
entry owned by PLAYER, with the ghost source and data[0] Accessed console.
Disconnect always appends type 3. An unfinished trace scans visible entries
backward in physical slot order until a populated entry is more than
300 seconds old. The first type-2 match on raw owner and source gets suspicion
1 in both copies. The scan uses the visible record's date, owner and source.
If no match is found, the new disconnect entry gets suspicion 1. An entry
exactly 300 seconds old can match. Quiet and fully traced disconnects use 0.

AccessLogContext defaults to Player. Live writes require a connected route.
Disconnect also accepts a captured route of at least two hops independently of
the connected flag, for passive caught work. The writer leaves connection
retirement to its caller. Phased warm-up uses the same Connect export with
the captured gateway and Uplink public-server roles on a private candidate.
It creates either route bank if needed and passes only those two hosts as the
write scope. The two banks publish together after the writer returns.
For a non-Player Connect or Disconnect it resolves a canonical population or mailbox actor,
requires known saved Connection history with at least two hops, and captures that
route and raw owner. The trace byte is active when nonzero; traced requires exact
cursor equality with the last hop. The context's Player trace booleans do not
replace these saved facts. Other events reject non-Player contexts before
activation. Unknown history is not reconstructed from grants or remote-host text.
Only computer banks change. The operation leaves both actors' routes, remote
hosts, trace state, grants, monitors, RNG and clock to the parent transaction.
The [saved trace-attempt publisher](npc.md#saved-trace-attempt-execution) now
composes these changes with caught effects. Selected
[NPC file attempts](npc.md#npc-file-attempts-and-bounce-evidence) now compose
connect, visible cleanup and disconnect evidence through the same writer.
The v5 contract retains connection_owner and adds the two record events/text hosts.
Retired v4 requirements reject at load; replacements must declare both new exports.

Record entry appends one type-1/suspicion-0 pair with the preceding source,
owner PLAYER and data[0] Accessed logs. Record Commit similarly writes Changed
Record #N, where N is the captured zero-based ordinal, not a RecordId or account
number. Other data fields remain null. Browsing does not write another event.
The [bank record publisher](records.md#bank-administration-records) composes these
events with view preflight and any record mutation. Denied/failed preparation
publishes no log or changed authentication facts. The log writer chooses evidence;
it cannot change record fields or the Commit permission.

Dedicated file-server UserID acceptance next runs file_server in the same private
authentication candidate, after the login entry. Failed permission, log writer
or file-page preflight discards both entries and the grant. Committed
authentication diagnostics use event file-server and counts only.

Opening Files from an authenticated menu runs the same event after page
preflight, once per successful open. The event writes to the physical computer,
including for a LAN main-server menu, when a paired bank is captured. If the
writer fails, Desktop keeps the menu and the prior bank. The default appends
type 1, suspicion 0, owner PLAYER, the preceding route address and data[0]
Accessed fileserver. The other data fields are null, and the paired original is
independent. [Native page entry](../evidence/file-servers.md#file-server-entry-from-a-menu)

#### File Server row access

`access-logs-file-row-v1` requires `access-logs-v5`
and the `file_row() -> boolean` export. The base declares the export
optional for earlier providers. `file_row_text() -> string` is available
inside that callback. It formats the selected file's raw title through
`access-log.file-row` or the zero-based absolute display row through
`access-log.free-row`.

The File Server page invokes the selected writer on a valid occupied or
free-space row after the Firewall check. The base appends one type-1 pair to
the physical computer, with the current date, preceding hop, `PLAYER`,
suspicion zero and the detail in data[0]. Clicking without a selected
task still logs the access. Scrolling changes the absolute index used in a
free-space detail. A blocked, stale or empty display row writes nothing.
A caller with an older writer can target files without this event.

`GameSession::prepareRemoteFileTarget` snapshots the destination's log bank
and stages the writer before the tool target. The task change and log pair
publish after view preflight and the live date, bank and permission checks.
Writer or tool failure discards the prepared pair. The existing paired-bank
save fields retain the entry. The retained LAN Files page keeps the same
Firewall check, paired logging and task targeting at Guest security.
[Native row access](../evidence/file-servers.md#file-row-access)

GameSession includes all bank edits in the connection/authentication/security
candidate and complete-world guard. Refused destinations get no connect records;
replacing an existing connection keeps its disconnect effects in the same
transaction. Caught teardown captures the terminal trace before selecting its
disconnect evidence. Publication swaps only banks, preserving canonical computer
and record-bank addresses. Stale commands and failed presentation publish no logs,
grant, trace, RNG or route. Accepted writes emit counts/changed slots and selected
provider at tracing v2, without raw source/owner/data or entered login text.
[Native contract and adaptations](../evidence/access-log-tracing.md#connection-login-and-disconnect-writes).

### Remote computer Logs

GameSession::remoteComputerLogs returns an owned address/title/AccessLogBank
snapshot only for the connected canonical computer under selected logs.read
permission. A missing bank remains unavailable, independently of an empty known
bank. The copy grants no subsequent read/edit authority and preserves the current
account, financial banks, RNG and evidence. No new Lua host, feature, provider,
runtime identity or saved field is added by this C++ read boundary.

The [shared remote view](../../src/app/remote_view.cpp) hosts computer Logs
and [customer statements](authentication.md#customer-bank-pages). It checks
session revision, registration, route, access epoch and principal. The
[log adapter](../../src/app/remote_log_rows.cpp) binds the captured computer
or account. A retained LAN menu may open computer Logs as Guest without
writing an entry. The retained page can still target its own physical bank
after Proxy and tool checks. Close returns to the authenticated menu or bank
account menu for the current source. Failed entry keeps the prior page and
world. Company, InterNIC and bank administration use the same host.

The [remote-logs view](../../packs/hacker-elite/src/ui/screens/remote_logs.lua)
lays out fifteen stable rows in reverse physical order. Visible first/last
slots bound the scrollbar span; interior holes remain blank, while original-only
leading/trailing slots do not extend it. Native geometry, parity gradients and
short-date/action formats are retained. Appends preserve the old base and scroll
index until interaction; shrinking may clamp the index and counts below fifteen
reset to newest. Existing scrollbar controls retain an active thumb grab.
Row refresh and compound world publication preflight text before changing the
view. Entering a [File Server without an entry page](authentication.md#saved-lan-file-server-without-an-entry-page)
on the same LAN keeps the prepared computer Logs rows visible after access is
revoked. Scheduled changes still publish to SessionState and refresh the retained
view.

The [game entry](runtime.md#game-entry) routes `logs.read` and
`bank.statement.read` independently. Both select `hacker-elite:remote-logs`
with the `logs` collection by default. Both report `other` for the `list`
role. The entry maps button actions and Escape. The [sparse list](runtime.md#sparse-lists) keeps the
row slot or scroll offset with the action. The captured computer or account
determines which bank the view can read and target.
The [adapter](../../src/app/remote_log_rows.cpp) supplies the common list
arguments followed by `site, name, last, previous, base, offset, scroll`.

- Site is `computer`, `statement`, `internic`, `uplink`, `lan-main` or
  `lan-log`. The name comes from the captured computer or bank. Lua chooses
  the titles, images, row colors, date format and error keys.
- Count is the physical span. Last is the last visible physical index or −1.
  Previous is the prior count or −1 on entry. Base is the physical index at
  the top, independent of the zero-based scrollbar offset. Scroll is the
  requested new offset or −1 on a refresh. Call `host.anchor(base)` once.
  A one-based slot maps to `base - slot + 1` for both reading and targeting.
- Use `host.selected(index)` to test presence. Occupied rows expose
  `host.number(index, field)` for `date`, `type` and `fields`. The low two bits of
  `fields` distinguish present data1 and data2 from null, even for empty text.
  `host.value(index, field, word)` reads `source`, `data1` or `data2`. Use zero
  for the whole value or 1–64 for an ASCII whitespace-delimited word.
  Absent values and missing words read as empty strings.
  The [Lua formatter](../../packs/hacker-elite/src/ui/log_description.lua)
  selects the action message and bounds transfer tokens for both Logs and
  [Console](security.md#console-view). Neither sees originals, suspicion,
  owner or data3.
- On entry, use `host.feedback(reason, titleKey, bodyKey)` for `denied` and
  `unsupported`. `handle(state, action, canClose, index, count, current, site)`
  accepts a row slot or requested scroll offset. Issue `target` and `scroll`
  with an empty argument. On `close`, the view selects `bank.customer-menu` for
  a statement or `logs.parent` for the connected computer's menu. An empty
  destination from an older view uses the corresponding parent. The adapter
  checks the requested destination against the captured source. Escape requires
  the current grant even when a retained LAN page allows a click on Close.
  Before attaching a selected tool, the session checks the captured bank,
  grant and Proxy permission.
- F5 preserves both base and offset. A candidate that changes either or fails
  to render leaves the previous page active. Reload never runs a target
  command or advances tool work. See the [replacement fixture](../../tests/fixtures/view-packs/logbook/src/ui/screens/logbook.lua).

remote.logs.* owns headings, tooltips, title/subtitle and action templates;
calendar.short owns dates. Type -1 renders a deleted marker. Types 2..5 describe
connections; type 6/7 retain raw amounts and two bounded data1 tokens. Malformed
transfer metadata gets native invalid-transfer wording. Other missing required
data1 gets an explicit Invalid log label. Actor, suspicious flags, data3 and
original copies never become row text. Catalog edits affect presentation, not
stored evidence. Row clicks capture the physical slot and pass through the
selected Proxy permission before dispatch, including blank rows and clicks with
no selected tool. Denied access preserves selection and publishes the catalog
error. TaskManager consumes an allowed selected tool even when that tool ignores
the log target. The live deletion contract follows below.
[Native evidence and presentation adaptations](../evidence/access-log-tracing.md#computer-logs-presentation).

Uplink's Admin row requires `host.admin`. The [cypher view](software.md#cypher-view)
uses the 420-cell grid on page 13. The selected `world.authentication` rule
grants full access on success. The base rule grants Admin at security 1
when no cells remain unlocked. C++ checks the live grid, unchanged count,
computer metadata, connection and access epoch. The [game entry](runtime.md#game-entry)
prepares the administrator submenu before the grant commits. Proceed adds
no Login entry, trace request, parent review or high-security score.

The [submenu](authentication.md#internal-services-presentation) opens
[Files](authentication.md#internal-services-administrator-file-server),
[Security](authentication.md#internal-services-administrator-security) or
Logs. Close and Escape from Logs restore the submenu. Main Menu keeps
the grant, and the next Admin visit creates a fresh grid. Disconnect and
restore retire the grid and access.
[Native mapping](../evidence/access-log-tracing.md#uplink-administration) and
[Desktop scenarios](../../tests/lua/scenarios/administration.lua).

### Log Deleter rule

The log-deleter-v1 feature provides hacker-elite:tasks.log-deleter,
implemented in log_deleter.lua. Its
state_schema is null. C++ creates a fresh VM per call and retains no hidden
provider state. The exports
are target(number version, integer slot) -> nil and advance(number version,
integer units, boolean connected) -> nil. LogDeleterRule activates the selected
provider through ContentSet::activate and rejects missing features, extra or
changed exports and non-null schemas. Failure/cancellation retires that rule;
there is no default fallback.

Targeting returns LogDeletionAdmission with work and semantic outcome only.
Advance returns a private bank, work, session RNG state, outcome, ordered edit
descriptors and semantic work samples. Input banks and RNG remain unchanged.
Preparing a result grants no live read/edit authority and is not committed deletion.

The host surface is confined to one copied AccessLogBank:

| Host operation | Contract |
| --- | --- |
| work(string field) -> integer | Captured phase, slot, cursor, required, completed or shift_work. Phase 0/1/2/3 means target/removing/shifting/finished. Slot is -1 or 0..4095, cursor 0..4096 and counters nonnegative signed 32-bit values. |
| count() -> integer; present(integer slot) -> boolean | Physical extent and visible occupancy. present returns false outside the extent; other slot operations require an existing physical slot. |
| date(integer slot) -> integer; source(integer slot) -> string | Require a visible entry. Original evidence is not readable by this tool provider. |
| replace(integer slot, integer date, string source, string owner, integer type, integer suspicious) -> nil | Replace visible properties, with null data fields, retaining the existing original. Require an original and valid raw fields. |
| copy(integer slot, integer source_slot, integer date, integer suspicious) -> nil | Copy a visible entry and its three owned optional data values into another slot, replacing date/suspicion while retaining the destination original. |
| set_data(integer slot, integer field, string value) -> nil | Set field 0..2 on a visible replacement made by this invocation only. Preserve its original. |
| clear(integer slot) -> nil | Clear visible evidence only. Preserve an original-only slot. |
| shift(integer slot) -> nil | Move the next visible/original pair into this visible hole, overwrite its previous original and clear the next pair. Both slots must exist and the next must be visible. |
| resize(integer extent) -> nil | Truncate both arrays together, never grow them. |
| location_count() -> integer; location(integer index) -> string | Retained host insertion order supplied by the caller, up to the [world host limit](sessions.md#saved-world-capacity) of 512 unique bounded addresses. |
| random(integer minimum, integer maximum) -> integer | Existing inclusive session RNG, private until accepted publication. |
| file_access_text() -> string | Producer-authorized English access-log.file-access text for generated replacement evidence. |
| sample(integer phase, integer slot, integer cursor, integer required, integer completed, integer shift_work, string outcome) -> nil | Advance only, before publish; append validated semantic work observations, at most 8200 per call. No mutation. C++ can present intermediate work even if this invocation resets to idle. A provider may omit samples; the final work then supplies presentation. |
| publish(integer phase, integer slot, integer cursor, integer required, integer completed, integer shift_work, string outcome) -> nil | Exactly one validated result, after all reads/edits. No host bank operation may follow publication. |

Mutation and RNG hosts are unavailable during target, module initialization and
after publish. advance may edit only its candidate bank; no host can read or edit
another computer/account, credentials or financial values. Outcome values are
unchanged, admitted, busy, empty, unsupported, removing, shifting, modified,
compacted, finished, disconnected and lost-slot. Ordered edit descriptors contain
kind and physical indices only, including explicit data edits after a pair shift.
Diagnostics observe accepted edits;
a provider's outcome alone does not establish that evidence changed.

The default admits versions 1..4 and sets 60 removal units. It preserves the
separate initial unit, 21-unit shift steps, physical holes, intermediate retained
originals, disconnection and finished reset. Versions 1/2 make native markers;
version 3 copies the first qualifying visible record or draws one location from
native tree preorder and makes Accessed File evidence. Version 4 clears and shifts
both arrays in separate steps. Unsupported versions explicitly reject admission.
The existing session RNG replaces native libc rand, and the two unused initial
shift counters start at zero instead of uninitialized native memory. Large CPU
allocations batch repeated increments without changing the unit boundaries.
Default limits are 8 MiB heap, 10,000,000 instructions and 32768 host calls, covering
4096-slot replacement scans, complete compaction and 512 maximum-length locations. Custom providers can change
admission, work and edits within these bounds; C++ does not infer default outcomes
from counters. Body 25 and existing persistent-state schemas are unchanged.
The runtime/provider change affects live gameplay identity; saved fingerprints
remain diagnostic under the save contract.
[Native contract and deliberate adaptations](../evidence/access-log-tracing.md#log-deleter-work).

### Selected Log Undeleter

The stateless target hacker-elite:tasks.log-undeleter requires
log-undeleter-v1. Its exports are target(number version, integer slot) -> nil
and advance(number version, integer units, boolean connected) -> nil.
[LogUndeleterRule](../../src/game/log_undeleter.h) activates a fresh selected VM
per call. The declaration requires exactly these exports and a null state schema.
Errors or cancellation retire the rule and discard the private candidate, with
no default fallback. Base budgets are 1 MiB heap, 100,000 instructions and 256
host calls. This host addition changes scriptRuntimeContract; saved gameplay
fingerprints remain diagnostic under the save contract.

C++ supplies one immutable bank and captured work. Admission returns work and an
outcome. Advance returns an owned bank, work, outcome, optional restored physical
slot and ordered semantic samples. Inputs remain unchanged. A result grants no
live authority; the [live task](#live-log-tools) supplies checked publication.
It has no RNG, clock, payment, credential, navigation or save operation.

| Host operation | Contract |
| --- | --- |
| work(string field) -> integer | Captured phase, slot, required or completed. Phases 0/1/2 mean target/recovering/finished. Slot is -1 or 0..4095, counters are nonnegative signed-32. Slot -1 requires idle phase and zero counters. |
| pair(integer slot) -> boolean | Both visible and original exist at this physical slot; false for holes or out-of-range slots. Does not expose original text. |
| restore() -> nil | Advance only, once per invocation. Copies every original field into the visible entry at the captured work slot. Requires both entries. Cannot select another slot, alter the original, grow the bank or resurrect an original-only hole. |
| sample(integer phase, integer slot, integer required, integer completed, string outcome) -> nil | Advance only; append at most 16 validated semantic samples before publication. A restored outcome requires an actual restore request. |
| publish(integer phase, integer slot, integer required, integer completed, string outcome) -> nil | Exactly once, after all other hosts. Admitted target work must name the clicked paired slot; non-admission retains work. Advance retains the captured slot or clears it to -1. A restored outcome requires an actual restore request. |

All hosts reject module-time and post-publication calls. C++ validates signed
work bounds and the private bank; it does not infer success from counters.
Outcomes are unchanged, admitted, busy, empty, unsupported, recovering, restored,
finished, disconnected and lost-slot. The restored-slot descriptor survives a
batched transition that also resets work to idle, so the live adapter can
preserve catalog-backed original recipes without decoding them into Lua.

The default admits an idle paired slot independently of version, sets required
work to 60 and completed work to zero. One unit selects recovery without adding
completed work. Each subsequent connected unit increments work; reaching 60
restores all original fields and selects finished. The following unit clears the
source slot and counters. A disconnected recovery returns before incrementing or
copying. Large allocations batch increments while retaining the startup, restored
and reset samples. Lost pairs finish without copying, a safe adaptation of the
native invalid-access branch. Custom rules can change admission, work and whether
to request restoration within the captured-slot integrity constraint. Work and
samples are transient; the candidate introduces no saved schema.
[Native contract](../evidence/access-log-tracing.md#log-undeleter-work).

### Selected Log Modifier

The stateless `hacker-elite:tasks.log-modifier` target requires
`log-modifier-v1` and declares these exports. It receives no host operations,
record text, clock or RNG. Each call activates the selected provider in a
fresh VM. Provider failure or cancellation discards the candidate and retires
the rule.

| Export | Contract |
| --- | --- |
| `target(string phase, boolean visible) -> boolean` | Optional compatibility export. A replacement work provider that declares it still owns target admission. |
| `commit(number version, integer log_type) -> integer` | Return zero to decline an existing visible row or a positive signed-32 CPU cost. The default returns 50 for both versions. C++ captures the physical slot and submitted fields before work begins. |
| `advance(integer remaining, integer units, boolean present, boolean connected) -> string` | Return idle to retain pending work, working to spend positive units below the remaining cost, or apply to produce a paired edit. Apply and working require a visible row and live connection. Lost-slot and disconnected end work for the corresponding missing fact after positive CPU allocation. Cancelled ends work without an edit. These result names are lowercase protocol values. |
| `retire(integer units) -> boolean` | Optional compatibility export. A replacement work provider that declares it still owns the retirement decision. |

The bundled work provider and replacements that omit `target` use the selected
`hacker-elite:tasks.log-modifier-target` behavior. It uses the same export
signature. The phases are `target`, `editing`, `working` and `finished`.
The bundled Lua decision admits visible rows in target or editing. C++
rejects admission without a visible row or during work or completion.

The bundled work provider and replacements that omit `retire` use
`hacker-elite:tasks.log-modifier-retire`. On each visible CPU update after
completion, `retire(units)` receives the nonnegative CPU allocation. The
bundled Lua rule returns true and C++ retires the task. A false result retains
the completed panel and its Close action without processing more bank work.

The default checks zero allocation, lost row, disconnection and elapsed work
in that order. A valid apply updates only type, source and Data1 of the
captured visible row and copies the resulting row to its original. The draft
accepts the editor's type range -1..7 and retains the text before the first LF.
Source and Data1 are bounded to 23 and 32,768 bytes using a whole UTF-8 prefix.
An absent visible row cannot be committed, including a slot retaining only
its original. An empty Data1 is an allocated empty string.

[LogModifierRule](../../src/game/log_modifier.h) returns an owned bank
candidate. The live task binds the editor and draft to one physical row of
the authenticated computer or statement. It accepts targets through the same
Proxy check used by the other log tools. After that check, the selected rule
receives the phase and a visibility flag. It receives no row content. C++
captures the authorized pair after admission and rechecks it at publication.
A modifier target consumes the pointer selection without starting Monitor.
A declined target leaves the editor and bank as they were.

Commit submits the draft, closes the form on admission and shows CPU progress.
Before applying an edit, C++ verifies the captured pair, connection and access
epoch and preflights the status caption and visible Logs or statement. A replaced
row or lost authority ends pending work. The [desktop task router](runtime.md#desktop-task-window-routing)
decides whether Close cancels the task and discards its draft. A hidden task
pauses.

Raw banks retain their existing format. A current or additional Player
statement can edit a catalog-backed row, initially showing its English recipe
text. Its edited pair becomes raw evidence, and neighboring catalog recipes
retain their representation. Pending editor and task work are transient.
[Native contract](../evidence/access-log-tracing.md#log-modifier-commit).

### Log Modifier view

The [selected Log Modifier view](../../packs/hacker-elite/src/ui/tasks/log_modifier.lua)
uses the [file-tool bindings](file-tools.md#file-tool-window-bindings) and declares
the editor in the same composition. The native adapter anchors the editor to
the task panel, clips placement to the viewport, and uses shared canvas input
and text rendering. Submission uses the checked session command.

| Host | Contract |
| --- | --- |
| `caption_route(phase, recipe)` | Declare a suggested caption recipe for `target`, `editing`, `working` or `finished`. Supply all four routes or omit them all. |
| `editor_panel(dx, dy, w, h, background, field, active, ink)` | Panel offset from the task title and four packed RGB colors. |
| `editor_control(role, x, y, w, h)` | One rectangle for each of `from`, `data`, `type`, and `submit`, relative to the editor. |
| `editor_id(role, stem)` | Declare a unique ID stem for `panel`, `from`, `data`, `type`, and `submit`. The host appends the task instance and validates the stems against the main window's IDs. Omit all five to use the legacy names. |
| `editor_command(role, command)` | Bind `type` or `submit` once to `cycle-type`, `submit`, or the empty string to disable pointer activation. |
| `editor_submit_label(key)` | Supply the catalog key for the submit control caption. |
| `editor_type(value, key, destination_label)` | Declare each type ID from −1 through 7 once. The boolean chooses whether the second field uses the `to` or `details` label. |

The [editor drawing view](../../packs/hacker-elite/src/ui/tasks/log_modifier_editor_drawing.lua)
exports `open`, `handle` and
`compose(destination, type_key, submit_key, type_id)`.
The adapter caches each declared type's composition before accepting a view.
Call `host.fill(role)` with a declared panel or control and
`host.text(key, x, y, width, height, baseline)` for a single-line catalog
label relative to the panel. The text rectangle clips the glyphs and its
baseline is relative to the rectangle. The current type and submit catalog
keys come from the window layout. Call `host.editable_text()` once to draw
both fields with their caret and composition preview. Draw calls run in
declaration order. Each fill can appear once. Return `"editor"`. An invalid
composition rejects the reload.

Move older replacements' `editor_label` rectangles and keys to `host.text`
calls in the drawing view. Keep the submit control's key in
`editor_submit_label`.

The [editor type view](../../packs/hacker-elite/src/ui/tasks/log_modifier_editor_types.lua)
receives all nine type IDs in layout declaration order through `compose`. It
calls `host.next_type(current, successor)` once for each current ID and returns
`"type-cycle"`. Both IDs must be declared types. The bundled view follows
declaration order and wraps to the first entry. C++ validates the complete
mapping before accepting the editor layout and uses it on each Next Type click.

The [phase caption view](../../packs/hacker-elite/src/ui/tasks/log_modifier_phase_caption.lua)
exports `caption(previous, phase, layout_recipe) -> string` and selects a
declared recipe before a phase change publishes. An invalid result rejects the
candidate. If the layout omits all routes, the adapter preflights each phase
with empty `previous` and `layout_recipe` to resolve its default. The bundled
defaults are `status.target`, `status.edit`, `status.working` and
`status.finished` in phase order. The opening caption policy receives the
resolved route. The adapter formats the selected text and applies the recipe's
reveal timing.

The [progress view](../../packs/hacker-elite/src/ui/tasks/log_modifier_progress.lua)
exports `progress(previous, phase, previous_completed, required, completed) -> string`.
The adapter calls it when opening and for each checked work change. On opening,
`previous` is empty and `previous_completed` is zero. Return `update` to use the
checked counters, `reset` to restore the tool's [resting fill](file-tools.md#file-tool-work-presentation),
or `retain` to keep the current bar. The bundled policy updates when required work is positive and
resets otherwise. An invalid decision rejects the candidate before progress or
log edits publish. Reload retains the displayed counters and adopts the
replacement policy for future observations.

The [editor visibility view](../../packs/hacker-elite/src/ui/tasks/log_modifier_editor_visibility.lua)
exports `visible(phase, has_draft) -> boolean`. The adapter checks opening,
changes to phase or draft availability, and development reload. A true result
requires the editing phase and a checked draft. A false result hides the
controls. The bundled policy opens the panel while editing. Hiding it through
reload retains unsaved field values and the selected type in the window.
Hiding clears focus and ends native text input. Showing the editor again
creates fresh controls and restores the field values and type. Retargeting or
retiring the task discards the suspended edit.

If a layout omits a command, the
[editor commands view](../../packs/hacker-elite/src/ui/tasks/log_modifier_editor_commands.lua)
supplies it through `compose()`. The view exports `open`, `handle` and
`compose`, declares both roles with `host.editor_command` and returns
`"editor-commands"`. The bundled bindings cycle the type and submit the draft,
respectively. The adapter validates the candidate map before publishing it.
Retained controls read the accepted map when clicked and send the selected
request through the editor input policy. Changing a pointer binding leaves
keyboard Enter routing with the input policy.

The [editor input view](../../packs/hacker-elite/src/ui/tasks/log_modifier_editor_input.lua)
exports `accept(action, field, type_id, running)`. The actions are `key`,
`enter`, `text`, `composition`, `cycle-type` and `submit`. The field is
`from`, `data` or `none`. Lua receives the selected type ID and running flag.

- Return `"input"` to deliver a key, text or preedit event to the native text
  editor. Return `""` to decline an event or command.
- For Enter, Type or Commit, return `"cycle-type"` to change the type or
  `"submit"` to queue the current draft for the checked session command.
- Older boolean policies retain their behavior. True accepts the requested
  action, and an accepted Enter consults `submit` before queuing the draft.

The bundled view delivers typing and accepts Enter with an editor field focused.
It maps Type and Commit to their corresponding commands. The native input
handler resolves window focus and ongoing IME composition before offering
Enter. Modal blocking and draft publication stay in C++. An invalid policy
result disables the input view and preserves the draft for a later reload.

Development reload can move, restyle, reorder or rename the live editor
controls. A validated rename preserves control identity, field values, focus,
and active IME composition. The [ID fallback](../../packs/hacker-elite/src/ui/tasks/log_modifier_editor_ids.lua)
uses the bundled stems for layouts without `editor_id` declarations. An invalid
or conflicting ID leaves the accepted controls and draft in place. Reload
keeps the current caption and adopts the new type mapping and phase routes.

### Live log tools

The [installed software rule](software.md#installed-software-launch-rule)
maps a program to Log Deleter, Log Undeleter or Log Modifier. GameSession
constructs the typed task with the file's title and version. The selected
`tasks.log-deleter`, `tasks.log-undeleter`, or `tasks.log-modifier` provider
supplies its rules. The shared C++ lifecycle owns cancellation,
source capture, work guards and publication; each Lua rule retains its own
work states and decisions. SessionLogTarget accepts a typed computer or
financial-account reference only under the current Logs/statement read authority.
It captures the physical slot, task selection, world, principal and session/access/
security epochs. The selected `log_target_allowed` Proxy check runs first,
including on a blank row or when no task is selected. C++ preflights the tool
window and any security presentation before publication. Stale, dropped or failed
commands publish no target, trace, bank or RNG change. Failed tool preparation
retires that task. Private provider and presentation payloads stay within the
transaction.

The selected [`hacker-elite:tasks.log-target`](../../packs/hacker-elite/src/game/software/log_target.lua)
behavior requires `log-target-task-v1` and exports
`choose(task: string, statement: boolean, editable: boolean) -> string`.
It receives the selected task's stable capability and whether the current bank
is a statement and supports editing through the raw or mixed-log adapter. The
rule has no host operations or saved state.

- `keep` preserves selection and work. `complete` completes the selection
  without passing the slot to the task.
- `deliver` passes the captured slot to the selected tool. `deliver-and-trace`
  also requests a log-target security event if the tool admits that slot.
  Both require a registered native tool operation and an editable bank.
- `reject` rejects the click. A rejected or invalid policy result leaves the
  task, bank and trace intact.

The default uses `deliver-and-trace` for Log Deleter and Log Undeleter,
`deliver` for Log Modifier, and `complete` for other selected tasks.
A replacement uses the same checked source and slot. It can change the
response without loading another account's logs or invoking another task.

The task retains its accepted source bank, not the subsequently displayed route.
Visible work uses the live connected flag and the original captured source;
hiding the view pauses work. The rule's private world candidate preflights both
the tool caption and affected Logs view, then rechecks task/view/world authority.
Commit swaps only the bank and the selected deletion RNG candidate; recovery
preserves the existing RNG. A provider or presentation failure publishes
no candidate edit and retires the task. Close cancels remaining work without
rolling back earlier accepted compaction steps. The selected
[log-tool reselection rule](../../packs/hacker-elite/src/game/software/log_tool_reselect.lua)
decides whether to pick up the Log Deleter or Log Undeleter after work.
Transient task state drops on restore. Accepted raw-bank edits persist in body 25;
current-account mixed catalog/raw pairs use body 50. Recovery uses those paired
values and adds no save fields or provider-state schema.

The stateless `hacker-elite:tasks.log-tool-reselect` behavior has one selected
instance per task. Providers declaring `log-tool-reselect-v2` can export
`select_pickup(source_bound, finished, resetting, retired, eligible) -> boolean`.
The five booleans describe the source binding before publication, the resulting
phase and reset, retirement, and last-target eligibility. The default requests
pickup with no source, on completion, or on reset when the task is eligible and
will stay live. C++ rejects an invalid request before publication and rechecks
eligibility before changing selection. Legacy providers implementing
`pickup(source_bound, finished, resetting) -> boolean` still receive only
eligible work steps that keep the task alive.

Current-account statements target the selected tool rule. For deletion,
SessionAccountLogBank supplies visible/original metadata for catalog entries and
exact raw values for receipts. The rule cannot read description data. C++ replays its ordered edit
descriptors against the mixed bank, retaining untouched catalog recipes and
moving both typed copies on shifts. A copied catalog visible entry becomes raw
evidence with its English description captured at edit time; explicit set_data
values, including empty strings, take precedence. Originals retain their original
representation. Formatting or storage validation failures reject the private
bank/RNG candidate before presentation. This adapter adds no Lua hosts, exports,
state schema or save fields. Body 57 gives current and additional Player histories
the shared 4,096-slot bound; older current-account wire bodies retain 256 slots.

Recovery instead copies the original SessionAccountLogValue into the visible
slot, preserving its raw or catalog-backed representation and null/empty fields.
The adapter compares its projected bank with the selected result before
publication. It never formats, parses or replaces the original catalog recipe.
Computer and NPC-account banks use exact AccessLog copies through the same
captured-source and complete-world guards.

### Log tool views

The selected [Log Deleter](../../packs/hacker-elite/src/ui/tasks/log_deleter.lua)
and [Log Undeleter](../../packs/hacker-elite/src/ui/tasks/log_undeleter.lua) views
use the [shared file-tool bindings](file-tools.md#file-tool-window-bindings).
They select controls, artwork and phase captions. Both start at y=450 by
default. The shared tooltip view formats the installed version. The bundled
Undeleter preserves the native Log Deleter title tooltip. Targeting moves
the panel to the clicked row over 1000 ms while work advances.

The [file-tool work presentation](file-tools.md#file-tool-work-presentation)
supplies the outcome name and physical slot for both log tools. Deletion also
supplies the cursor positions and bank extent. Recovery uses zero for these
fields. The bundled views update the bar when completed work changes on a bound
slot and retain it at terminal reset. Older views use the same rules in the
adapter. Computer, NPC-account and current-account logs share each tool's typed
task.
The `remote.logs.denied.*` and `remote.logs.unsupported.body` catalog entries
supply the corresponding log-access errors.

Tracing diagnostics identify selected providers and physical indices. Rejected
Proxy/unavailable-bank/stale commands, interruption, failure and completion use
v1; accepted edits and phase transitions use v2. Only checked publication emits
edit success. Completion states whether this candidate changed its bank and
counts retained originals; it never claims that an investigation chain broke.

### Passive log lookup

The current runtime uses log-trace-v2, introduced under runtime v179/base 0.185.0, and
hacker-elite:world.log-trace, implemented in log_trace.lua, with null
state_schema. It exports step(string destination, integer incident_date,
integer skill, integer computer_type, integer company_type) -> nil;
attempt(string hacker, integer skill, integer suspect_index) -> nil; and
attribute(string endpoint, integer suspect_index) -> integer. Replacements
provide all three exports; the prior log-trace-v1 surface is retired.
LogTraceRule uses ContentSet::activate for default and replacement providers,
creating a fresh VM for each bank and attribution query. No fallback runs after
a provider error.

Each step owns a copy of one computer AccessLogBank and observes a supplied set
of canonical source-computer addresses. These are computer-owned logs, including
on TYPE 8 computers, rather than a financial account's separate bank. Addresses
are unique, nonempty bounded raw strings; at most 512 source computers are
captured. Incident dates are nonzero uint32 game seconds, skill is signed int32,
and computer/company types are nonnegative int32. The rule has no RNG, clock,
credential, UI, financial-value or live-world host.

| Host | Contract |
| --- | --- |
| next_visible(integer after) -> integer | Next increasing visible physical slot, or -1. after is -1..extent. Original-only holes stay holes. |
| integer(integer slot, string field) -> integer | Visible type, date or suspicious value. |
| equal_original(integer slot, string field) -> boolean | Compare visible/original type, date, suspicious, source, owner or data1/data2/data3. Null and allocated empty data differ. Lua chooses which fields matter. |
| matches(integer slot, string field, string value) -> boolean | Visible source/owner/data1/data2/data3 byte equality. Null data never matches. |
| has_source(integer slot) -> boolean | Whether the visible source address names a captured canonical computer. It grants no read authority or bank access. |
| restore(integer slot, string kind) -> nil | Copy the original over the visible entry, retaining the original and physical extent. kind is marker or modified. Once per slot; record the index, selected kind and actual value change without raw contents. |
| reject(integer slot, string reason) -> nil | Record one rejected routing candidate per slot. Reasons are source-unavailable, computer-skill or company-skill. It does not stop scanning or mutate evidence. |
| publish(string outcome, integer slot) -> nil | Exactly once. origin/follow require a visible slot; follow additionally requires a captured source and returns that exact address. gateway/missing require slot -1. No lookup host may follow publication. |

All lookup hosts require the active step; module-load calls reject. Failure/cancellation
retires this owner and returns no candidate. Caller input validation does not
retire a valid rule. Default limits are 8 MiB heap, 1,000,000 instructions and
65536 host calls per invocation. Nested bank steps and person-attribution
queries use separate fresh VMs, keeping dense target scans and worst-case
person-tree construction within the existing bounds. Output is a private bank plus
semantic continuation,
matched slot, recoveries and rejected-match descriptors. Preparation changes no
input and emits no committed tracing diagnostic.

The default scans physical order and restores markers at skill >6, modified
non-markers at skill >8. Its modification predicate compares type, suspicion,
source, owner and date, excluding data fields. Recovery happens before the date
test. Candidates must be strictly within incident date minus/plus ten seconds.
Matching type 4 returns the current bank. Matching type 5 follows a valid source
only if current computer TYPE 8 has skill >5 and current company TYPE 6 has
skill >7. A blocked candidate permits scanning later entries. Exhaustion returns
the current bank only for computer TYPE 16; otherwise it is missing.

LogTraceRule::trace captures canonical computer/company metadata and collects
the selected steps without re-evaluating lookup for diagnostics. Continuation
passes the current bank as the next known destination, preserving incident date
and skill. It does not backtrack to later parent records after following a child.
The candidate retains earlier recovery even when the final lookup is missing.
Unknown initial computers, companies and banks have separate unavailable stops;
known empty banks still run the selected policy. Replacements may choose other
valid matches, recovery thresholds or outcomes through the same scoped API.

Native recursion has no proven cycle/depth limit. Standalone traversal stops on
a repeated (bank, destination) pair, then enforces at most 256 admitted steps.
Cycle and depth-limit are explicit unsupported-continuation outcomes, never an
invented origin or missing-match claim. A bank may be revisited with a different
destination. Changed banks are returned in captured world order, observations in
visit order. No candidate is a live edit or a saved investigation. Scheduling,
breach admission and consequences remain separate.
[Native findings and adaptations](../evidence/access-log-tracing.md#route-lookup).

#### Target-bank attempts

LogTraceRule::attempt accepts a stable copied company world, one target computer,
a captured person list in native creation order, an index naming the resolved
suspect and signed investigator skill. Each person supplies name and localHost;
remoteHost is not an attribution key. At most 513 unique, nonempty names are
captured, matching the complete canonical Player/population/mailbox bound. Raw name/host
bounds and UTF-8 validation match stored log owners/sources. The suspect name
and any attributed name must fit the native 63-byte mission field. These are
borrowed synchronous facts, not another player/person owner or persisted schema.
The SessionState overload captures every reference in actor_world.order through
canonical actorFacts, without targetability/status/subclass filtering or another
Player insertion. It requires a known company world, complete cohort, known local
host for every actor and a uniquely resolved suspect name. Unknown facts reject
before rule activation; no public-host guessing or dropped actors are permitted.
Its result's person index refers to that saved actor order. The caller retains a
stable snapshot and owns checked publication. No status, reward, queue, deadline
or terminal consequence is changed by capture or attempt preparation.

[Selected preparation](npc.md#selected-actor-preparation) supplies missing facts
during opening; pure decoding stays separate. C++ validates all 513 references
against their canonical owners. The default attribution query sorts indices using
raw-name comparison, then reconstructs the insertion tree with creation index as
heap order. This yields the same root/children/preorder as repeated native-style
insertion while avoiding quadratic host calls. Unique names make ties impossible.
The default 8 MiB/one-million-instruction/65536-host-call budgets are unchanged.
Independent insertion-tree oracles cover maximum, sorted/reverse/shuffled cohorts,
shared endpoint ambiguity and dense log banks. Separate custom-provider checks
retain selected attribution through canonical capture.
[Saved type-6 execution](npc.md#saved-trace-attempt-execution) publishes
accepted banks and consequences with removal of the selected mission.
[Checked NPC uptake](npc.md#checked-npc-uptake) and the supported
[file, bank-transfer and shutdown commands](npc.md#npc-attempt-commands-and-bounce-evidence)
now publish through the same world dispatcher.
[Recovery and required boundary](../evidence/npc-trace-publication.md#complete-attribution-cohort).

A missing target computer or unknown target bank returns a distinct unavailable
candidate without running a VM. A known bank activates the selected attempt
export in a fresh VM. It shares next_visible, integer, equal_original, matches
and restore with step; has_source and reject are step-only. Attempt registers:

| Host | Contract |
| --- | --- |
| clear_suspicion(integer slot) -> nil | Set visible and present original suspicion to zero, once per visible slot. Record actual changes to each copy. Lua chooses which slots qualify. |
| lookup(integer slot) -> string | Once per visible slot. Use its current source/date, the captured target as destination and the unchanged skill to run selected chain steps on the cumulative private world. Return an endpoint or empty string; retain the exact chain stop, visited steps and recoveries. A source absent from the captured computers records computer-unavailable without fabricating a bank. |
| unattributed(integer slot) -> nil | Once after a lookup returned a nonempty endpoint at this slot. Record the selected decision that no person was attributed; no evidence changes. |
| attribute(integer slot) -> integer | After lookup returned a nonempty endpoint, run selected attribute in a fresh VM with that endpoint and the captured suspect. Return a valid captured index or -1. No bank host is available in that query. |
| publish(string outcome, integer slot, integer person) -> nil | Exactly once. attributed requires a visible slot and valid person index/name capacity; exhausted requires slot/person -1. No attempt host may follow publication. |

The attribute export observes only person_count() -> integer,
person_host(integer index) -> string and person_name_compare(integer a,
integer b) -> integer. The comparison uses raw name bytes, normalized to -1/0/1,
with no locale/display sorting. Domain calls during module loading reject. A query
returns a captured person index or -1; other values reject the whole attempt.
It has no bank mutations, publish host, RNG, clock or persistent VM state.

The default restores target evidence before suspicion/owner filtering, with the
same predicate/skill thresholds as step. Matching nonzero suspicion clears both
copies. Only type 2 initiates lookup. It first compares a returned endpoint to
the expected person's local host; otherwise it selects the first matching person
in tree preorder reconstructed from captured creation order. The attempt caches
attribution results by endpoint for that invocation, without repeating lookup or
changing selection.
A nonempty unattributable endpoint emits its semantic observation and scanning
continues; missing/unavailable/bounded chain results remain explicit in the
lookup observations. An attributed result ends the scan immediately. Exhaustion
means the selected target scan ended, not proof that a log was deleted or that
all intervening metadata was available.

Target recovery, paired clearing, nested lookup and unattributed observations
retain invocation order. Nested lookup can revisit the target and change later
physical slots; the outer scan continues over those candidate edits. Earlier
changes survive a valid exhausted result. The final changed banks retain captured
world order. A provider failure, including one after earlier nested recovery,
cancels the entire attempt candidate and retires the shared owner without a
fallback. Invalid caller facts leave a valid owner active. All phases reject
module-load/domain calls, duplicate publication and operations from the other
phase. Logging off/on yields identical candidates and no committed-success record.

Custom providers may choose other valid suspicion/recovery, matching and
attribution outcomes through this same API. C++ validates identities, bounds and
publication shape; it does not enforce the default gameplay predicate. There is
no admission, NPC queue, attempt event, legal effect, save mutation or live
publication here. The future checked publisher must retain these candidates and
handle unsupported lookup metadata/continuations explicitly, rather than treating
an exhausted scan as proof of a complete investigation. See
[native attempt and attribution](../evidence/access-log-tracing.md#investigation-attempts-and-attribution).
