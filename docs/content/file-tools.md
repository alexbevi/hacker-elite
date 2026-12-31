# File tools and file missions

[Content pack contracts](../CONTENT_PACKS.md)

## File-click task response

The selected [`hacker-elite:tasks.file-target`](../../packs/hacker-elite/src/game/software/file_target.lua)
behavior requires `file-target-task-v1`. It exports
`choose(task: string, remote: boolean, occupied: boolean) -> string` and uses
no host operations or saved state. A valid Memory or File Server click with
a selected task calls it after bank and row validation. The
[remote firewall gate](security.md#file-target-permission) still runs first.
The task supplies its stable capability, such as `file-copier` or `tutorial`.
Unknown task types supply `unsupported`. Display names do not select capabilities.

- `deliver` calls the selected task's registered native file-target operation.
  C++ rejects the response if the task has no such operation.
- `complete` completes the selection without sending a target to the task.
- `keep` leaves the selection and task state intact.
- `reject` rejects the click.

Default Lua delivers to File Copier, File Deleter, Decrypter and Voice
Analyser. It completes Tutorial, Password Breaker, Trace Tracker, Decypher,
Log Deleter and security disablers, and rejects other tasks. A replacement
may change those choices without gaining access to any other task or bank.
The [session transaction](../../src/game/session_file_target.cpp) rechecks
file, task, and access lifetime before committing the chosen response with
any prepared access log. An invalid response or rule failure discards the
candidate without a fallback. A valid click can still log access with an
empty selection or a `keep` response.

## Decrypter work rule

The [installed software rule](software.md#installed-software-launch-rule)
selects the Decrypter task. It uses the verified installed title and version.

The selected `hacker-elite:tasks.decrypter` provider requires
`decrypter-v1`, `behaviors-v1` and a null state schema. It exports:

```text
required(size: integer) -> integer
advance(required, completed, units: integer, version: number, encrypted: integer) -> nil
```

DecrypterRule activates the selected provider with a fresh VM per call. Content
outlives the owner. required receives size 0..65536 GQ and returns nonnegative
signed-32 work. It has no domain hosts. advance receives nonnegative signed-32
required/completed/units/encrypted values and the task's binary32 version as a
number, finite and greater than zero through 1000, matching FileData bounds.
It must return nil after exactly one scoped candidate declaration:

```text
publish(completed: integer, outcome: string) -> nil
```

Completed is 0..INT32_MAX. Outcome is exactly progress, decrypted or failed.
Completed may exceed required: native work retains its crossing-unit overshoot,
and replacements can choose a different completion predicate. C++ does not clamp
counts, compare levels or infer completion. Missing/duplicate/out-of-phase
publication, wrong types/results, unknown outcome, bounds, provider errors,
budget exhaustion or cancellation retire the owner without fallback. Invalid
caller inputs reject before invocation without retiring a healthy owner. VM
locals do not survive calls. Default limits are 1 MiB heap, 100,000 instructions
and sixteen host calls. The common bounded debug binding remains available;
there is no file, bank, phase, UI, clock, RNG or storage host.

The default chooses size*90 work. Zero units preserve count/progress. Each positive
unit adds one, except that a higher version adds trunc(version-encrypted). The
first count at or above required selects decrypted if version >= encrypted,
otherwise failed. It stops at that unit, retains overshoot and discards surplus
allocation. Fractional differences below one produce a zero increment; zero-size
work still completes after the first positive allocation. Bulk arithmetic avoids
iteration proportional to a large allocation while preserving those results.
The default source costs stay below 5,898,241; an output outside the public
nonnegative signed-32 counter range fails explicitly.
The [Lua vectors](../../tests/lua/game/software/decrypter_test.lua) compare
work and outcomes with the recovered per-unit loop. The
[native adapter check](../../tests/decrypter.cpp) exercises caller bounds,
replacement contracts, cancellation and fresh VM lifetimes.

The selected [Decrypter flow](../../packs/hacker-elite/src/game/software/decrypter_flow.lua)
requires `decrypter-flow-v1` and exports
`tick(phase, bound, available, remote, connected, eligible) -> string`.
`host.advance() -> boolean` requests one work step on the live source and reports
whether it finished. `host.pickup()` requests reselection when eligible.
The rule returns `hold`, `start`, `work`, `finish`, `missing`, `retire`, or `reset`.
The default starts work on the first visible bound tick without spending
allocation. During work, remote disconnection retires the tool and a missing
source finishes as failed. A later visible terminal tick clears the fields.
The rule requests pickup on completion, on reset, and while waiting for a source.

[DecrypterTask](../../src/game/decrypter_task.cpp) owns binding, file identity,
visibility, and checked publication. It captures required work at binding and
observes the same file ID's current encryption on each work tick. It rejects
actions that disagree with the work result, unauthorized pickup, and work
without an accessible source. Successful candidates set only the captured
file's encryption to zero on a copied bank.
Before publication, C++ rechecks session and access authority, the target file
and its bank, selection and view. Changes outside the target bank and storage-only
generation advances may occur during preflight. Affected bank views and task
captions prepare before mutation. Publication keeps the live bank's address. Provider,
caption, bank-view or stale-publication errors retire the task without fallback.
Closing cancels it. The task and view are transient. Canonical encryption
metadata persists under save body 14.

### Decrypter view

The [selected Decrypter panel](../../packs/hacker-elite/src/ui/tasks/decrypter.lua)
uses the [shared file-tool bindings](#file-tool-window-bindings). It declares
artwork and captions, and selects captions and progress actions through the
[work presentation handler](#file-tool-work-presentation). It shows Decrypting
immediately, updates width on work, and reveals Finished at 50 milliseconds per
grapheme. A missing source restores the full bar and reveals Failed at the same
rate. Terminal reset retains the last width and caption. Reselection requires the
task to remain the last target. The renderer uses the authored progress extent
and preserves crossing-unit overshoot and masked x87 integer-indefinite
conversion for zero or overflow. The work rule checks zero-size arithmetic
independently of Memory's selectable file intervals. See [native mapping](../evidence/decrypter.md).

## Security Disable work candidates

Selected hacker-elite:tasks.proxy-disable and tasks.firewall-disable
require proxy-disable-v1 and firewall-disable-v1 respectively, plus behaviors-v1,
API 1/Lua 5.5 and null state_schema. Both use SecurityDisableRule with an explicit
kind and the same two fresh-VM exports:

```text
required(stage: string, system_count: integer) -> integer
advance(stage: string, required, completed, units: integer, version: number) -> nil
```

Stage is analyze or disable. required receives count 0..64 and returns
0..INT32_MAX work, without domain hosts. advance receives nonnegative signed-32
work/units, a positive finite binary32 tool version at most 1000 and an immutable
captured system list of at most 64 entries. Types and levels are nonnegative
signed-32 values; enabled/bypassed are independent flags. Its hosts are:

```text
system_count() -> integer
system_type(index: integer) -> integer
system_level(index: integer) -> integer
system_enabled(index: integer) -> boolean
system_bypassed(index: integer) -> boolean
disable(index: integer) -> nil
publish(completed: integer, outcome: string, trace: boolean) -> nil
```

Indices are zero-based and refer only to that captured list. disable stages each
index at most once. It changes no live or saved system. publish must occur exactly
once, last among domain host calls, with completed 0..INT32_MAX. Analyze permits
progress or ready; disable permits progress, succeeded or failed. This typed
result distinguishes finished analysis from finished disabling. A complete export
returns explicit nil. C++ returns owned completed/outcome/trace/disabled-index
candidates; the caller retains responsibility for checked world publication.

The default Proxy Lua budgets are count*50 and count*100, including all systems. Each
advance increments work by one regardless of admitted units. It returns progress
below the budget. Completed analysis returns ready and requests tracing when any
enabled, unbypassed type-4 Monitor exists. Completed disabling visits enabled,
unbypassed type-1 Proxies in captured order. It stages levels at most the tool
version and reports failed if any eligible higher level remains. Earlier disables
survive that semantic failure. No eligible Proxy is succeeded. A zero budget still
requires one advance; bar division/rendering is outside this rule.

The Firewall provider uses count*40 and count*80 and selects type-2 systems.
Analysis requests a trace for a running Monitor. Disabling also requests a trace
when at least one Firewall is disabled and a Monitor is running, including an
overall failed partial result. With no eligible Firewall, disabling succeeds
without that request. Its default performs no RNG work. Each behavior is selected
independently; a custom error never invokes the other tool or a default provider.

Replacements can choose budgets, unit consumption, early/delayed outcomes, trace
requests and other captured systems. C++ does not infer completion from work,
enforce a native type/version predicate or undo a valid partial failed outcome.
Disable indices and trace requests may accompany progress or analysis candidates
as an explicit custom-policy extension. The default preserves native timing and
selection. No resource, RNG, bank, session mutation or UX host is available.

Content outlives SecurityDisableRule; input systems are borrowed only for advance.
Each export gets a fresh selected ContentSet::activate instance. Module-time or
post-publish host use, invalid/duplicate indices, missing/duplicate/wrong-stage
outcomes, bad work values, errors, exhaustion and cancellation retire the owner.
Diagnostics suppress private script errors and never fall back. Caller input
validation does not retire a healthy owner. Clearing an observed cancellation
token cannot revive it. Default limits are 1 MiB heap, 100,000 instructions and
512 host calls.

The work API adds no saved field, UI host or caption. Both tools use the shared
[live task](security.md#playable-security-disabling-tools-on-canonical-targets) for checked
publication and C++ presentation. The
[Proxy recovery](../evidence/proxy-disable.md) and
[Firewall recovery](../evidence/firewall-disable.md) separate native rules,
lifecycle and the private checks from live acceptance.

## Defrag

Launch the installed Defrag tool, then start compaction.
`hacker-elite:defrag-window` selects the
[Lua view](../../packs/hacker-elite/src/ui/tasks/defrag.lua) through the
[shared file tool window bindings](#file-tool-window-bindings). The view
selects captions and progress actions from scan observations. The task uses
the local gateway's Memory bank. It keeps files in memory order and consolidates
free slots after them. The existing file IDs, contents, capacity and format
history carry through the operation.

The selected host-free `hacker-elite:files.defrag` behavior requires
`file-defrag-v1` and a null state schema. Its exports are:

- `required(capacity: integer) -> integer`
- `scan(capacity: integer, completed: integer, required: integer) -> integer`

The default budgets three work units per slot and advances by one per
scheduled task call. Scan returns the rounded slot reached at that progress.
C++ validates the bounded work total and monotonic scan position. The work
provider can change the scan pace.

The selected [`hacker-elite:files.defrag-completion`](../../packs/hacker-elite/src/game/software/defrag_completion.lua)
provider uses the same feature and exports
`finished(completed: integer, required: integer) -> boolean`. The default
finishes at the work limit. A replacement can finish a pass after its first
work step or any later step within the budget. A zero-work pass must finish
at start. Reaching the budget without finishing rejects the pass without
publishing the private bank. Existing work providers keep the same exports.

The selected [`hacker-elite:files.defrag-settlement`](../../packs/hacker-elite/src/game/software/defrag_completion.lua)
provider uses `file-defrag-v1` and exports
`settle(reason: string, completed: integer, required: integer) -> string`.
The task calls it when a work step finishes the scan (`finish`) or Close
ends an active scan (`close`). Return `publish` to commit the staged layout
or `discard` to end the scan while keeping the live layout. The bundled
provider publishes in both cases. An invalid result rejects the operation
before publication. Unstarted and already finished tasks can close directly.

The selected [`hacker-elite:files.defrag-placement`](../../packs/hacker-elite/src/game/software/defrag_placement.lua)
provider uses the same feature and exports
`place(size: integer, available: integer) -> boolean`. The host asks once
per scanned slot when the transit queue has a file waiting. The provider
receives the first file's size and the number of scanned slots beyond the
packed prefix. The default places it as soon as it fits. A replacement may
defer the move. The host rejects a move outside the scanned space or over
occupied slots, and it preserves the queue order.

The selected [`hacker-elite:files.defrag-final-placement`](../../packs/hacker-elite/src/game/software/defrag_final_placement.lua)
provider uses the same feature and exports
`choose(size: integer, count: integer) -> integer`. When settlement requests
publication, it chooses one free range for each pending file in queue order. During
each call, `host.free_size(index)` reports the length of a free range. Range
indices run from 1 through `count` in ascending slot order. The default
returns the first range large enough, or 0 if none fits. C++ requires a valid
fitting range, places the file at its start, and updates the ranges before
calling the rule for the next file.

C++ validates the entire private layout before publishing it through the task
and Memory views. An invalid final choice or a changed live bank discards the
prepared layout. Completion prepares the view before publishing any bank
change. The default view reveals Complete and fills its progress bar. A replacement
can retain the last displayed width or select a different caption. Saving
while the task is active retains the last published layout. Completed
layouts use the existing save format.
The [native scan and close evidence](../evidence/file-banks.md#gateway-memory-defragmentation)
documents the original live transit behavior.

## File Deleter work rule

The selected `hacker-elite:tasks.file-deleter` provider requires
`file-deleter-v1`, `behaviors-v1` and a null state schema. It exports:

```text
required(size: integer) -> integer
advance(required, completed, units: integer) -> nil
```

FileDeleterRule activates the selected provider through ContentSet::activate
with a fresh VM per call. Content outlives the owner. required receives a size
0..65536 GQ and returns 0..INT32_MAX work. It has no domain hosts. advance receives
nonnegative signed-32 work values, with completed at most max(1,required), and
must explicitly return nil after exactly one scoped declaration:

```text
publish(completed: integer, erase: boolean) -> nil
```

The declared count is 0..max(1,required). Publication during module loading or
another export, missing/duplicate publication, wrong types/results, bounds,
provider errors, budget exhaustion or cancellation retire the rule without
fallback. Invalid caller inputs reject before invocation without poisoning a
live owner. VM locals are not carried between queries. Default budgets are 1 MiB
heap, 100,000 instructions and sixteen host calls. The common bounded debug
binding remains available; no file, UI, phase, clock, RNG or storage host exists.

The default chooses size*9 work. Zero units preserve the current count with
erase=false. Positive units advance by their allocation, capped at max(1,required),
and emit erase when the count reaches required. This retains native completion
on the first positive unit for a zero-size file and discards surplus work.
Replacement providers can change cost/progress or suppress/request deletion
independently of that default comparison. C++ validates a candidate, without
repeating the factor or deciding completion from the count itself.

Before binding a file, the selected
[`hacker-elite:tasks.file-deleter-target`](../../packs/hacker-elite/src/game/software/file_deleter_target.lua)
exports `accept(phase: string, size: integer, remote: boolean) -> boolean`
under the same feature. The offered size is −1 for an empty slot or
0..65536 GQ for a live file. The default accepts files in the `target` phase.
The host rejects acceptance of an empty slot or a busy task. It requests a
cost from the work provider only after acceptance. A declined offer leaves
the prior source and counters intact and completes ordinary target selection
when the caller commits the command.

The selected [`hacker-elite:tasks.file-deleter-state`](../../packs/hacker-elite/src/game/software/file_deleter_state.lua)
uses the same feature and exports
`tick(phase, bound, available, remote, connected) -> string`. The phase is
`target`, `deleting` or `finished`. `bound` reports a captured source and
`available` reports whether its FileId still resolves. The rule can request
work once with `host.advance() -> boolean`. This runs the selected progress
provider against the current count and allocation and returns its erase
decision. The count remains a candidate until the state step publishes.
A provider declaring `file-deleter-pickup-v2` can read
`host.pickup_eligible() -> boolean` before calling `host.pickup()` once to request
reselection. Lua chooses when to request pickup. The host rejects an ineligible
request and rechecks the captured eligibility before publishing. For legacy
providers, an ineligible request is ignored.

Return `hold` to retain the phase, `start` to start a bound target, `erase`
after an affirmative advance to finish and remove the source, `reset` to
clear a finished task, or `retire` when the deleting source is missing or
disconnected. The host rejects invalid transitions and checks authorization
against the captured bank and file before changing either. A replacement may
defer start, work or reset by returning `hold`. The state and work providers
run in separate fresh VMs, and existing cost and progress replacements
continue to use the same exports.

## File Deleter task and window

Installed File_Deleter runs through GameSession's FileDeleterTask.
`hacker-elite:file-deleter-window` selects the
[Lua layout](../../packs/hacker-elite/src/ui/tasks/file_deleter.lua) through the
[shared file tool window bindings](#file-tool-window-bindings). The default
layout starts with aligned control tops and moves the progress and Close
controls one pixel below the title when the window moves.

The task binds an authorized Memory/File Server selection through the shared
SessionFileTarget command. FileTargetPosition includes row height for the native
move below the clicked row; FileTaskTargetCommit serves both file tools. The
command captures the selected handle, source bank and current remote principal/
route/access epoch, rechecking them before publication. Lua sees only the
phase, offered size and remote flag. C++ retains the offered FileId and bank.
Discarding a prepared command leaves the binding and selection intact.

The default Lua rule spends the first visible bound tick entering Deleting
without spending allocation. Later ticks check the captured source and
remote connection before requesting work.
The source retains its bank/address, memory slot and FileId. Replacement Data
cannot inherit deletion work. The same file may change encryption between ticks
without cancelling deletion; the full current FileInstance is captured across
each publication preparation, so a metadata change during preflight still
rejects. Native remote
work requires a connection, without requiring that the current route still
ends at the original host. Target authorization remains distinct from these
later source-lifetime checks. A later visible Finished tick resets the source
and counters. The native task skips rule calls without a live view. The
default rule requests pickup when eligible while waiting for a target, on work
completion, and on reset. Close removes the task without
deleting anything.

An erase outcome prepares a validated bank clone and candidate world. The window
prepares its next caption/progress/movement; Desktop preflights affected Memory
and File Server pages before one checked publication. The task checks current
session/task/view, source and selection, then compares the captured world
directly, ignoring only an intervening storage generation. Publication swaps
the bank while retaining its address, then publishes prepared task/view state.
FileBank preserves capacity, other files and monotonic IDs, and records
formatted when the last file is gone.
Preparation/provider failure retires the task with no unpublished deletion;
explicit relaunch can retry a presentation failure. There is no implicit save.

C++ uses input time for the 1000-ms target movement, independent of the last
rendered frame. The File Deleter view selects its caption and progress updates
through the [shared work presentation](#file-tool-work-presentation). The default
view shows Deleting... immediately, reveals other status changes at 50 ms per
grapheme, and restores a full bar when the task resets to Target. Its phases
are `target`, `deleting` and `finished`. Its work observation has an empty
outcome, slot −1, and zero cursor positions and bank extent.
Task phases, handles, source snapshots and views remain transient across restore;
normal body-14 saves retain the resulting bank.

Six hacker-elite:file-deleter.ui.* keys own title/progress/close tooltips
and Target/Deleting/Finished captions. See the
[native task/UI mapping](../evidence/file-deleter.md#ms8a2-task-and-window).

<a id="named-file-deletion-missions"></a>
## File-deletion mission claims

Selected `hacker-elite:missions.file-delete` uses
`file-delete-mission-v3`, `behaviors-v1`, API 1/Lua 5.5 and a null state schema.
Its one export is:

```text
evaluate(recipient, body, contact, description, filename: string,
         bank_known, file_present: boolean, target: string,
         target_known, news_known: boolean) -> string
```

The claim can read these facts during evaluation:

```text
file_presence() -> string  # "present", "absent" or "unavailable"
news_count() -> integer
news_type(index: integer) -> integer
news_target(index: integer) -> string
```

FileDeleteMissionRule activates the selected provider through ContentSet::activate.
Inputs carry the exact recipient/contact, body, captured claim description and
raw filename. `file_presence` reads the private delivery candidate when called.
It resolves the claim's target computer, including dial-up locations, and checks
for its exact filename. A valid entry of any type counts as present. Unavailable
target banks are distinct from known empty banks. Existing
`file-delete-mission-v2` providers receive `bank_known` and `file_present` at
predicate invocation. For v3 both fields are reserved and set to false, so the
provider uses `file_presence` to query the bank.

The host `contains(body, needle: string) -> boolean` performs literal byte matching
with the same 32,768-byte UTF-8/NUL validation as file-copy claims. Contact is
bounded to 127 bytes and filename to 63. The target-location fact is available
separately from file-bank presence. News is an optional owned metadata snapshot
in MailInput, borrowed synchronously by the predicate. Zero-based news reads
expose signed type and raw first data field with the saved 4096-entry/127-byte
bounds. They reject unknown history, out-of-range access and module-time calls.
The default provider reserves 1,000,000 instructions and 16,384 host calls so a
4096-entry scan can read both fields of every entry. Replacement limits are explicit.

Results are exactly `unmatched`, `file-present`, `completed`, `rejected`,
`unsupported` or `awaiting-news`. The default requires exact contact and description
substring before consulting file presence for named files. ALL requires a
known target location and known news, then scans for type 3 or 6 whose first data field
exactly matches the target. It applies no date filter and does not inspect the
file bank or attachment. No match returns awaiting-news; unknown facts return
unsupported. The query is a candidate only. Wrong results,
provider errors, invalid host calls, budget exhaustion or cancellation retire the
owner without fallback. Caller validation fails before invocation without retiring
a healthy rule. An explicit replacement can change the predicate using the same
observations; C++ does not repeat the absence decision.

`world-mail-v5` introduced `file_result(index)` dispatch to file-copy for type 1
and file-delete for type 2. Current mail retains this dispatch, with separate
record_result and financial_result hosts. The default handles
file-present with `mail.incomplete.not-deleted`, consumes the queued reply and
keeps the assignment for retry. Awaiting-news uses mail.incomplete.damage and also
retains the assignment. Completed type 2 uses the existing full/half/
already-paid payment, log and response order, then Uplink difficulty score and
Neuromancer score +5 with signed-32 wrap and no stored-score clamp. Lua recomputes
rank and selects rank-change mail before link hiding/removal. Abandonment uses
the existing -2*difficulty Uplink policy without a Neuromancer change, refund or
target deletion. C++ validates the compound outcome and publishes through the
existing captured queue/session/full-record guard. For ALL, C++ requests the
[selected completion investigation](missions.md#all-deletion-investigation-admission)
after preparing the mail result. Payment, scores, replies, removal, temporary
records, pending trace job and RNG publish together. Missing admission support or
any failed consequence discards the entire candidate. Changing a bank or news
after preparation invalidates publication. Neither evaluation nor publication implicitly saves.

The existing session.initialize `mission` and missions.board `offer` hosts now
accept types 1 and 2. Automatic admission uses the existing selected thresholds
and signed upfront payment policy. Contact-facts supports type 2 with the existing
binary80 payment-times-1.1 truncation, and `missions.deletion.money_reason` only
above difficulty 4. Known Contact facts remain authoritative. These APIs let Lua
author supported deletion assignments/offers; the default generator still emits
its supported theft/deletion subset. Automatic/Contact admission now accepts
authored or restored type-2 ALL jobs. Default ALL generation and destruction-news
production remain unsupported; known news can support a restored/authored job.
The separate ALL theft delivery query is available below. Its optional objective
now persists under body 49; [deferred claims](mail.md#all-theft-completion-mail)
compose rewards, news and investigation through checked publication.

Record body 14 expands the validated mission type domain to 1/2 with no added
fields. Assigned and available missions retain raw names, Contact terms, payment
status and canonical IDs. Bodies 1..13 remain type-1-only and reject type 2 even
when their remaining fields have a valid legacy shape. Pure decoding invokes no
rule, fills no bank/terms, consumes no RNG and writes nothing. Active provider
selection owns subsequent claims/rewards; saved fingerprints remain diagnostic.
See [native evidence and checks](../evidence/file-deleter.md#ms8a3a-named-file-claims).

## ALL file-theft delivery query

`hacker-elite:missions.all-file-theft` requires `all-file-theft-v1`,
`behaviors-v1` and null `state_schema`. Its sole export is
`evaluate(integer count, integer total, integer payment, string category) -> string`.
[AllFileTheftInput](../../src/game/all_file_theft.h) captures optional raw source
company name and optional delivery FileBank. Count, total and current total payment
are signed-32 values. Category/company are UTF-8, NUL-free and at most 63 bytes;
empty company names retain native substring semantics. Query inputs are immutable.

C++ activates a fresh selected provider per query and supplies invocation-only hosts:

| Host | Contract |
| --- | --- |
| `source_known() -> boolean` / `source_company() -> string` | Presence and raw source company name; reading absent data fails. |
| `delivery_known() -> boolean` | Whether the captured destination bank is available. |
| `file_count() -> integer` | Physical slot count, including holes; requires known delivery. |
| `file_exists(integer slot) -> boolean` | Zero-based bounded slot presence. |
| `file_title(integer slot) -> string` | Raw title of a populated slot. |
| `file_encrypted(integer slot) -> integer` / `file_size(integer slot) -> integer` | Validated stored values of a populated slot. |
| `payment(integer amount) -> nil` | Exactly one signed-32 payment result for partial completion only. |

The bounded common extended-math helpers retain binary80 intermediate values.
Module-time host/math calls, absent-data reads, holes read as files and invalid
indices fail. There is no RNG, clock, attachment, source-bank, mail, storage or
live-world host. The default reserves 1 MiB heap, 1,000,000 instructions and 4096
host calls for the 256-slot bank bound. Replacements declare their own limits.

Outcomes are exactly `completed`, `partial`, `missing-files`, `encrypted-files`,
`insufficient-data`, `insufficient-encrypted-data`, `source-unavailable`,
`delivery-unavailable`, `unsupported-category`, `unsupported-count` or
`indeterminate-index`. Only partial carries payment. C++ validates this shape and
signed range; it does not impose native eligibility or the native 100-credit
minimum on replacements. Provider failure, cancellation, bad results or budgets
return no candidate and never fall back. Diagnostics exclude provider payloads.

The default scans delivery slots in order for a substring built from the first
four company bytes and category suffix. It counts the first decrypted instance
of each usable index, ignores attachment/type/version/compression, and preserves
native last-space decimal parsing. Zero data, encryption and insufficient data
have distinct results. Nonzero data at or above signed half the captured total
completes; exact size preserves payment and other accepted sizes calculate partial payment with
binary80 division/multiplication, signed truncation and the 100-credit minimum.
The [native evidence](../evidence/all-file-theft.md) records byte-prefix quirks,
unchecked parsing, masked-invalid arithmetic and explicit unsupported cases.

The optional [saved objective](sessions.md#saved-all-file-theft-objectives) retains
destination/count/total/category. The caller owns contact/body matching, objective
capture, payment application, partial notice before common
completion, removal and checked publication. The shared
[completion factory](missions.md#all-theft-news-and-investigation-candidates) now
prepares news then investigation together as a private candidate.
The [deferred mail owner](mail.md#all-theft-completion-mail) now composes claims
and publishes the complete candidate atomically. Automatic/Contact admission
accepts known typed ALL theft offers while older unknown objectives remain
unsupported. See [live ALL theft generation](missions.md#live-all-theft-generation)
for base offer preparation and [ALL-theft checks](../../tests/all_file_theft.py)
for default vectors and custom failure/replacement cases.

## Voice Analyser download work

`hacker-elite:tasks.voice-transfer` requires `voice-transfer-v1`,
`behaviors-v1` and a null state schema.
[VoiceTransferRule](../../src/game/voice_transfer.h) activates the provider.
[Native recovery](../evidence/voice-analyser.md#version-2-file-loading-and-storage)
establishes this version-2 work calculation separately from the C++ analyser UI.

```text
required(size, modem, bandwidth_limit: integer) -> integer
advance(required, completed, units: integer) -> integer
```

Inputs are signed-32 integers. Size is 0..65536, modem 1..100000 and bandwidth
limit positive. Required work is 0..INT32_MAX. Advance takes a pending transfer:
completed is nonnegative and strictly below max(required, 1); units is nonnegative.
It returns completed work between the incoming completed count and
max(required, 1). Invalid caller facts reject before invoking the provider and
do not retire it. Custom providers may change work or complete on zero units
within these bounds; C++ must not silently substitute the default.

Default required stores size as binary32, divides by min(modem, bandwidth_limit)
in binary80, multiplies the live quotient by 45 and truncates. Native's
non-popping binary32 quotient store does not round that live value. Default
advance matches increment-then-test work, stops at completion, and preserves
zero required work until its first positive unit. The native task supplies the
accepted counters to the separate download progress rule.

Only required enables the existing bounded extended-math hosts, including
ext_store_float; scratch handles expire at export return. Advance has no usable
domain hosts. Both exports use normal ContentSet activation, budget/type checking
and cancellation. Invalid returns, script errors and expired/forbidden host use
retire the selected instance without fallback. Diagnostics name the provider and
omit private script error text. Candidate queries expose no source identity,
file title, bank, UI phase, visibility, timing, RNG or publication authority.

The [download source rule](../../packs/hacker-elite/src/game/software/voice_analyser_download_source.lua)
`hacker-elite:voice.analyser-download-source` requires
`voice-download-source-v1`. It has no domain hosts or saved state.
Each task invokes `choose(phase, source, connected, present)` on visible
`download-start` and `downloading` observations. Source is `unbound`,
`gateway` or `remote`. `present` reports the live slot lookup during
`downloading` and is always false during `download-start`.

`hold` keeps the current phase and counters. `begin` enters downloading
with zero displayed progress from a pending, bound source and spends no work.
`transfer` advances work only with a present source and a live connection
for a remote source. `retire` closes an active download with an unavailable
source. The bundled rule begins from a bound source and retires on disconnect
or source loss before considering work. Only the checked host resolves file
slots and publishes the task state.

The [download progress rule](../../packs/hacker-elite/src/game/software/voice_analyser_download.lua)
`hacker-elite:voice.analyser-download` requires `voice-analyser-download-v1`.
It exports `update(required, completed, units: integer) -> boolean` and has
no saved state. Each download uses its own rule instance. The host calls it
after work advances. If a policy keeps the download open at its work cap,
later observations keep the same work count and still call the progress rule.
`true` enters Ready and clears the deadline. On a `false` result, the rule
can report one signed-32 display value with `host.report_percentage(value)`.
An omitted report preserves the last percentage. A completion cannot also
report progress.

The bundled rule completes at max(required, 1). Before completion it reports
a percentage only on positive units, using extended division, multiplication
by 100 and truncation. For zero required work it reports INT32_MIN if a custom
work rule leaves the download pending after positive units. Extended arithmetic
handles expire when the invocation returns.

This API returns work candidates. The C++ session task below owns their live use;
a completed work candidate alone does not create a recording or authenticate a child.
No saved fields or Lua state schema change; transient task state is not saved.
The [focused check](../../tests/voice_transfer.py) compares native arithmetic,
custom replacements and failure boundaries without retail resources.

## Voice Analyser task and window

The [software launch rule](software.md#installed-software-launch-rule) selects
[VoiceAnalyserTask](../../src/game/voice_analyser.cpp) through the shared task
registry. The [selected view](../../packs/hacker-elite/src/ui/tasks/voice_analyser.lua)
declares the five controls, assets, captions, waveform style, movement offsets,
and actions through the shared canvas.
[VoiceAnalyserWindow](../../src/app/voice_analyser_window.h) supplies the task's
samples, pointer and movement state, text reveal, and checked audio publication. Desktop reads the current live timed form’s phone observation on demand.
Only version >=2 file download invokes the selected work rule above.

A new window stays at its native initial position. Title selection enables the
retained follow-mouse flag and selects the task. Closing removes the task;
hiding controls pauses observations. Recreating controls returns to awaiting input
without clearing the stored sample, waveform or deadlines. All task state is
transient and disappears on session restore. CPU allocation still gates Tick.
The selected
[recording rule](../../packs/hacker-elite/src/game/software/voice_analyser_recording.lua)
`hacker-elite:voice.analyser-recording` requires `voice-analyser-recording-v1`.
It exports `choose(phase: string, observation: string) -> string` and has no
domain hosts. Each task uses its own instance. Only `awaiting` and `recording`
receive observations. The input is `other`, `speaking` or `hung-up` for a
checked current phone, and `unavailable` otherwise.

`hold` leaves the phase alone. `record` starts recording from `awaiting`
and captures the checked phone's identity. `analyse` starts timing from
`recording` with a checked phone and preserves the captured sample.
`cancel` returns a recording task to awaiting input. The host rejects an
action outside these phases or a request to record or analyse without a current
phone. The bundled rule records on speech, analyses on the final speech
state, and cancels when the phone becomes unavailable.

At the start of analysis or playback the selected
[timing rule](../../packs/hacker-elite/src/game/software/voice_analyser_timing.lua)
`hacker-elite:voice.analyser-timing` receives the phase (`analysing` or
`playing`) and the sampled monotonic presentation clock in milliseconds.
The stateless `voice-analyser-timing-v1` rule exports
`deadline(phase: string, now: number) -> integer` and has no domain hosts.
It must return a positive, exactly representable integer from the truncated
sample time through 2⁵³−1. The bundled rule adds 5000 ms for analysis and
8000 ms for playback, then truncates. An invalid deadline rejects the
candidate before media preparation.

On each admitted observation of a timed phase, the
[completion rule](../../packs/hacker-elite/src/game/software/voice_analyser_completion.lua)
`hacker-elite:voice.analyser-completion` receives
`choose(phase: string, now: number, deadline: number) -> string`.
`voice-analyser-completion-v1` has no domain hosts, and each task uses its own
instance. Return `hold` to keep the phase or `complete` to clear the deadline
and enter ready. The bundled rule completes on the first observation strictly
after a positive deadline. The host prepares the presentation and, for
playback, delivers the finish action with the state transition. Packs can
replace deadline creation and completion independently.

Ready playback resolves the sample's raw name against current ordinary population
voice facts. Missing people reject before state/audio publication. Playback can
finish after navigation or disconnect; it does not depend on its original phone
page or downloaded source. The [playback view](#voice-analyser-view) selects
the cue from the resolved voice index. A playback completion alone grants
no identity or bank access. The
[voice child](authentication.md#voice-child-and-playback-publication) now prepares
its own status and partial return through the optional current-child callback;
Desktop wires that callback to the current bank child and publishes each return
through the three-child administration flow.

Targets use the shared scoped gateway/remote file-target operation,
including selected remote file permissions and bank/selection checks.
The [target rule](../../packs/hacker-elite/src/game/software/voice_analyser_file_target.lua)
`hacker-elite:voice.analyser-file-target` requires `voice-analyser-file-target-v1`
and exports `choose(version: number, phase: string, loadable: boolean, storable: boolean) -> string`.
It runs in a fresh VM without file or bank access. Returns are `ignore`, `load`,
and `store`. The bundled rule loads from awaiting input and stores from ready
when the installed version is at least 2. A replacement may enable either
operation on an earlier installed version.

The host exposes `loadable` in awaiting or ready for a present file whose
first ASCII-whitespace-delimited title token resolves to a canonical type-32
computer. `storable` requires a ready sample, a valid recording proposal and
free placement for that proposal. The host rejects
a request to load or store when the corresponding fact is false.
Data type, encryption, compression, version and title suffix do not supply
sample identity or a work multiplier. The phone's current raw company field
supplies the name. Download binding leaves
the caption unchanged until the next visible Tick, which enters downloading at
zero without spending work. Subsequent positive CPU work uses the selected rule.
A missing source slot or observed remote disconnect retires a downloading task;
ready samples have no source dependency. Binding uses the physical slot, matching
native source rereads, with complete-world guards for deferred targets.

For a ready sample the selected [recording metadata rule](../../packs/hacker-elite/src/game/software/voice_analyser_file.lua)
`hacker-elite:voice.analyser-file` requires `voice-analyser-file-v1`.
It exports `compose(phone: string, name: string) -> nil` and proposes exactly
one file with `host.recording(title, type, size, encrypted, compressed, version, software_type)`.
Title is text, version is a number, and the other fields are integers.
The host checks the proposed fields as file data, requires positive size,
and limits the UTF-8 title to 63 bytes at a complete character boundary.
The bundled rule joins the phone and raw name with a space and proposes a
type-1, size-1, unencrypted, uncompressed, version-1 file with software type 0.

A store request inserts the validated proposal into the destination bank.
Slot -1 requests first placement. Occupied or full destinations leave the
sample available. Bank and task phase publish
once after preflight and current-world/view/selection checks. Changed captions
or movement invalidate retained presentation preparations. Stored files use
existing body-45 file storage and survive fresh-process reload.

The [tick rule](../../packs/hacker-elite/src/game/software/voice_analyser_tick.lua)
`hacker-elite:voice.analyser-tick` requires `voice-analyser-tick-v1`.
Each task invokes `choose(phase: string) -> string` on visible ticks.
The bundled routes are `phone` for awaiting and recording, `timed` for analysing
and playing, `download` for download-start and downloading, `ready` for stored,
and `idle` for ready. The host accepts the corresponding route for the current
phase or `idle` in any phase. `ready` keeps the sample for playback or storage.
After the chosen service runs, waveform sampling still uses the incoming phase,
including during idle ticks. Retirement ends the observation before sampling.

English voice-analyser.ui IDs own captions and tooltips. The default Lua view
reveals captions at 50 ms per grapheme and moves to a file source over 1,000 ms.
The default [caption policy](#voice-analyser-view) restarts the download
caption on positive work even at an unchanged percentage. The Analyser and
Voice Analysis page use the same
[waveform rule](#voice-waveform-rule) with separate presentation random streams.
Preparation validates complete catalog text and resources before attachment;
retired callbacks cannot operate replacement controls. Tasks diagnostics report
committed phase/count changes and actual source/disconnect retirement, without
sample names, phone text, file contents or caption-reveal logs.

The [focused synthetic check](../../tests/voice_analyser.py) covers native default
and replacement work, real phone acquisition, strict timing, reveal, title/follow
behavior, hidden/recreated controls, bounded audio publication, selected catalog
preflight, remote-source retirement, file metadata/placement/stale guards,
UTF-8 title adaptation, logging state/RNG equality, Desktop launch/Close/CPU raising and
fresh-process stored-file playback. Synthetic captures check rendering; they do
not prove native raster, physical-input or audible parity. The live voice child
and bank administration parent are covered by the separate
[bank journey](../../tests/bank_administration.py).


### Voice waveform rule

`hacker-elite:voice.waveform` requires `voice-waveform-v1` and has no save
schema. Each Analyser task and Voice Analysis page activates its own instance.
`observe(phase, now, previous, count)` receives the phase at the start of the
tick, a sampled clock in milliseconds, the last accepted sample time, and the
number of heights. The voice page also requests an `initial` frame on opening.

- `host.height(index)` reads a height from the previous frame. Indices start at 1.
- `host.draw(maximum)` draws an integer from zero through the inclusive maximum
  using the caller's presentation RNG. The maximum must fit in a nonnegative
  signed 32-bit integer, and at most `count` draws are allowed per invocation.
  A zero maximum still consumes a draw.
- `host.sample(index, height)` stages a height in 0–40. Return true after
  supplying every height once. Return false to skip a frame without writing
  samples or advancing the random stream.

The default rule samples once when the clock is strictly more than 75 ms after
the previous frame. It uses density 40 for recording and playback, 10 for
awaiting, analysis, ready, and voice page results, and zero for file phases.
Initial voice page heights range from zero to 39. The host validates the frame
and publishes its heights, truncated sample time, and RNG together with the
caller's existing checked update. These streams are independent of saved game
RNG.

### Voice Analyser view

The task router selects `hacker-elite:voice-analyser-window`. `open()` returns a
nonempty state. `compose(state, instance)` uses the [canvas bindings](runtime.md#presentation-views)
and returns `"window"`. Use the instance in each registration ID.

- Create the title with `text`, the close and play controls with `image`, and
  the status and waveform regions with `gradient`. After creating each
  control, call `anchor(role, dx, dy)` once with a unique role ID. The offsets
  position the control during pointer movement and source targeting. A layout
  may register up to 32 anchored controls.
- Use `window_origin()` and `play_control()` on the anchors that supply the
  reload origin and Play visibility. Use `control_order(roles)` to choose the
  hit-test stacking order, from back to front. Without an order, explicit layouts use
  registration order. Legacy layouts can keep their five original roles and
  omit these declarations.
- Use `live_body()` after anchoring the control that receives the revealed body
  caption. Register up to 64 recipes with `caption_template(recipe, key)`.
  Recipe IDs use lowercase identifiers with digits, hyphens or dot-separated
  segments, up to 64 characters. After declaring a template, call
  `caption_argument(recipe, name, source)` for each named catalog argument.
  The available integer sources are `percentage` and `work_units` from the
  observation that selected the recipe. The host validates each recipe during
  layout preparation. Legacy `caption(recipe, key)` still binds `percentage`
  for `downloading`.
- Use `sample_plot` on the waveform region to style the task's current sample
  data. The selected Play policy controls drawing and hit testing for the
  Play control.
- Call `timing(grapheme_ms, source_move_ms)` once. Both values are integers
  from 1 to 60,000 ms. By default, the first caption appears immediately and
  later captions use the declared grapheme interval. After declaring a recipe,
  call `caption_timing(recipe, grapheme_ms)` at most once to override that
  default. Use 0 to display the complete caption immediately or 1 to 60,000 ms
  per grapheme. Reload preserves an active reveal's deadline. The new timing
  applies to subsequent captions. Moves to a file source use the declared
  movement duration. Declare
  `source_motion(profile)` once to choose `float-rate`, `integer-offset`, or
  `absolute` from the [shared panel profiles](security.md#progress-tool-view).
  The bundled layout declares `float-rate`. Older layouts without this
  declaration use the same profile. Reload translates any running slide to the
  new layout and preserves its profile and deadline. Future slides use the
  newly selected profile.

`handle(state, action, ready)` returns the same state and can emit one
`host.command` with an empty argument. `select` and `close` request focus and
retirement through the [desktop task router](runtime.md#desktop-task-window-routing).
`play` requires a ready sample. The host validates the entire layout before
attaching the view. The Analyser uses the shared task panel release queue,
which discards releases when modal input blocks the window and rejects layout
replacement while releases are pending. The selected
[input-order view](../../packs/hacker-elite/src/ui/tasks/voice_analyser_input_order.lua)
`hacker-elite:voice-analyser-input-order` returns every declared control role
exactly once from `handle()`, in a space-separated order. The bundled order is
`close title play status waveform`. That order applies only to queued releases.
Before dispatch, the host checks the control and task again. An accepted Close
ends dispatch for the retired task.

The [Play visibility view](../../packs/hacker-elite/src/ui/tasks/voice_analyser_play.lua)
`hacker-elite:voice-analyser-play` returns `show` or `hide` from `handle(phase)`.
The host prepares all phase decisions at attachment and reload. Drawing,
pointer routing, and activation use the same published visibility. The bundled
policy shows Play in ready. Playback commands still require a ready sample.

The selected [pointer-follow view](../../packs/hacker-elite/src/ui/tasks/pointer_follow.lua)
`hacker-elite:voice-analyser-pointer-follow` declares the offsets from the
pointer through `follow(mode, dx, dy)`, once per `running` or `paused` mode.
Its `compose()` returns `"pointer-follow"`. The shared binding validates
offsets within ±1024 horizontally and ±768 vertically. A declared mode applies
only to the selected Analyser with follow enabled, a known pointer and
unblocked input. The bundled rule follows at positive game speed with
offset (3, 0), before applying the individual control anchors. Reload
validates the replacement before accepting its offsets.

The selected [caption view](../../packs/hacker-elite/src/ui/tasks/voice_analyser_captions.lua)
calls `host.require_caption(recipe)` from `compose()` and returns
`caption-requirements`. Legacy policies may return an empty string from
`compose()` without declaring requirements. Reload also requires the
currently displayed recipe to remain available. The caption view runs at
window creation and for each prepared task observation, including unchanged
phases and zero work. An empty previous phase marks creation and requires a
recipe. For later observations, return a declared recipe to start a reveal or
an empty string to retain the current one. The bundled view retains the reveal
when the phase stays the same unless the download receives positive work.
The phases are `awaiting`, `recording`, `analysing`, `ready`, `playing`,
`download-start`, `downloading` and `stored`. C++ validates and prepares the
selected caption before committing the task observation.

The selected [playback audio view](../../packs/hacker-elite/src/ui/tasks/voice_analyser_audio.lua)
runs when Play has a checked sample. It must call
`host.play(wav, gain_percent)` once and return an empty string. The bundled
view selects `analyser/verifyme<voice_index>.wav` at full gain. C++ validates
the relative WAV path and integer gain through the shared view audio bindings.
It reserves queue capacity and checks it again before publishing the cue with
the analyser and any current Voice Analysis child. A rejected cue leaves the
sample ready, preserves queued audio, and keeps the child unchanged.

Both `handle` functions can read the same candidate observation through
`host.task_version()`, `host.previous_phase()`, `host.phase()`,
`host.work_units()`, and `host.percentage()`. `host.sample_count()` and
`host.sample_height(index)` read the waveform with one-based indexing.
`host.playback_event()` returns `none`, `start`, or `finish`.
`host.voice_index()` returns the pending playback index or −1, and
`host.source_move_pending()` reports whether a source move is staged.
These bindings expose no file, contact, or playback handles. Existing
caption scripts can still use `handle(version, previous_phase, phase, work_units, percentage)`.
Existing audio scripts can still use `handle(voice_index)`.

In [development mode](runtime.md#development-reload), point at the analyser and
press **F5**. The selected layout replaces that instance's controls around the
live title position and retains its movement deadline. The live task keeps
its sample, waveform, playback deadline, and pending caption reveal. A new
catalog caption applies immediately when there is no reveal in progress.
The shared canvas retains the visible graphemes and remaining reveal time,
as it does for file tools. New timing and caption choices apply to subsequent
observations. An accepted
audio view applies on the next Play. An incomplete layout, invalid timing, or
unavailable asset leaves the previous view in place.

## File Copier rule

The selected `hacker-elite:tasks.file-copier` provider requires
`file-copier-v1`, `behaviors-v1` and a null state schema.
[Native evidence](../evidence/file-copier.md) records the phases and work rules.
See [file banks](files.md) for placement and [mail](mail.md#composer-send)
for sending a copied file.

```text
evaluate(event: string, phase, required, completed: integer) -> nil
host.publish(phase, required, completed: integer, action: string) -> nil
```

Events are target and tick. Phases are 0 selecting source, 1 downloading,
2 awaiting destination and 3 stored. Counts are nonnegative signed-32 integers;
completed is at most max(required, 1), preserving the native zero-work case.
Without a source binding, state must be phase/counts 0. A bound source may be
unavailable; a remote/available source must also be bound. C++ owns those facts
and rejects invalid caller extents before invoking the provider.

| Read-only host | Scope and contract |
| --- | --- |
| source_bound(), source_remote(), source_available() -> boolean | Either event. A scoped reference exists, came from a remote file-server target, or still resolves to the intended source. No pointer or FileId is exposed. |
| target_kind() -> string | target only; other, bank or message. Native object IDs do not become a script ABI. |
| target_available() -> boolean; target_size() -> integer | target only; an actual file at the candidate bank interval, with size 0..65536 from the supported FileBank model. Free memory is not a file. |
| placement_free() -> boolean | target only; C++ has validated the requested/automatic destination for the current source metadata. This is not publication authority. |
| modem(), bandwidth_limit() -> integer | target only; installed modem 1..100000 and positive signed-32 definition cap. Default Lua takes their minimum. |
| units() -> integer; visible(), connected() -> boolean | tick only; nonnegative signed-32 CPU work and observed view/connection facts. The rule cannot change visibility or navigate. |

Target evaluation alone enables the existing bounded extended-math hosts and
binary32 store. Handles expire at return. Default Lua stores size as binary32,
divides by effective bandwidth in binary80, multiplies the live ratio by 45 and
truncates to required work. A non-popping native ratio store does not round that
live value. Required zero remains zero; its first positive download work unit
sets completed to 1 and phase to 2. C++ progress rendering must separately recover
the native divide-by-zero conversion rather than invent a minimum duration.

Exactly one publish is required, returning nil within 1,000,000 instructions,
8 MiB heap and 32,768 host calls. Actions are none, bind-source, store, attach,
clear-source or retire. Bind requires a real bank file. Store requires a bound,
available source, bank target and valid placement; attach requires that source
and a message target. Clear releases the source and must publish unbound state.
These are candidate requests, not successful file writes. The C++ session must
recheck source/destination identities and publish the file plus rule state once.
Missing/duplicate results, invalid state/action, forbidden hosts, wrong types,
budget errors, cancellation or a late script error retire the provider without
fallback or partial publication. Diagnostics omit provider error text.

The default preserves one phase transition per Tick, visible-only work,
source/remote checks before the phase-1 units gate, phase-2 connection-only checks,
and next-visible-Tick reset after placement. A ready copy rereads/clones its source
at destination targeting; it does not own a downloaded snapshot. Copying preserves
metadata, with no encryption/compression/version work multiplier. Movement,
captions and progress colors remain native presentation. No filename, UI
control, clock, RNG, arbitrary file or navigation host is exposed.

The selected [`hacker-elite:tasks.file-copier-reselect`](../../packs/hacker-elite/src/game/software/file_copier_reselect.lua)
supports `file-copier-reselect-v2`. Its optional
`select_pickup(phase: integer, action: string, visible: boolean, eligible: boolean) -> boolean`
receives the candidate outcome and current last-target eligibility after each
work step. The default requests pickup in phases 0 and 2 when the view is
visible, the task is eligible, and the outcome keeps the task alive. The session
rejects an invalid request and rechecks eligibility and liveness before
publishing. A provider failure discards the candidate. A legacy replacement
implementing only `pickup(phase: integer, action: string) -> boolean` still
receives only visible, eligible steps that keep the task alive.

[The fast-copy test fixture](../../tests/fixtures/rule-packs/org.example.file-copier/manifest.json) halves
required work and uses a minimum of one. That is a deliberate custom difference;
its other phases/outcomes match the default. Script overrides cannot bypass the
validated C++ effect capabilities. The copier task and its counters are transient.

Checked
file/UserID targets record completion separately from manual deselection. A
view can reselect only its still-live completed origin, with no intervening
selection or explicit empty drop. Lua requests reselection without receiving a
handle or editing the registry.

The [File Copier launch capability](software.md#installed-software-launch-rule)
retains the gateway definitions at admission. Source targeting uses the
current modem and gateway bandwidth. File-server
permission still runs before row/task evaluation. Source binding retains the
session's remote host identity and memory slot; subsequent work rereads that
slot, so replacing its file does not silently turn it into an early snapshot.
The initial row click still validates its FileId and bank/grant/task scope.

Target preparation evaluates a fresh selected instance and accepts it only at
commit. Stale preparations discard it; provider/preflight failures retire the
task without partial progress or fallback. Work dispatch supplies visible=false
when no active view exists; default Lua then preserves the native hidden-task
return. Keep copy state in the explicit arguments/outcomes, not private Lua
locals. The transient source reference, counters and VM are not saved.

T9c1 accepts store candidates through checked gateway-memory and remote-bank
targets. A source can be local or remote. C++ supplies source_remote from the
typed bank reference, not a translated control/file name. Gateway targets can
select any occupied block, and an explicit destination -1 uses native first fit.
The remote page still requires a displayed interval start and runs the selected
firewall query before target evaluation. Local targets do not acquire or require
remote grants. Default remote disconnection checks remain in visible work, not
an extra C++ target policy.

Placement clones current source metadata at target preparation and exposes a
read-only candidate bank for C++ presentation preflight. Validation covers the
changed bank and its gateway capacity, when applicable. A slot replacement
accepted before this preparation therefore supplies the new Data; changes during
preparation make the command stale. Commit rechecks the bank/task/source/view
scope and swaps the prepared bank with its new bank-scoped FileId. No accepted
copy points into the original bank. Occupied, full and outside placements retain
the ready state, record native target completion and permit conditional pickup.
Successful storage enters phase 3; the next visible eligible Tick clears the
source/counters and requests pickup. Pausing can retain phase 3 after storage.

Memory and File Server preflight their proposed text before durable publication;
Memory also accepts its prepared page at commit. Provider/preflight failure does
not insert a file or call another provider. Copied Data survives save and reload. The copier task is transient.
See the [mail contract](mail.md) for attachments.

### File Copier window

`hacker-elite:file-copier-window` selects the
[task view](../../packs/hacker-elite/src/ui/tasks/file_copier.lua) independently of
the copy rule. Creation starts with Select source and a full progress width
independently of the task's current phase. The view selects captions and
progress actions through the [work handler](#file-tool-work-presentation).
The default shows Downloading immediately on entry, updates width while
downloading and on arrival at the destination phase, then reveals Select
memory slot. Storing retains the display until the next visible tick resets
it to Select source and full width.
[Native geometry and timing](../evidence/file-copier.md#presentation-mapping-for-t9b2)

### File tool window bindings

File Copier, File Deleter, Decrypter, the [log tools](logs.md#log-tool-views),
[Log Modifier](logs.md#log-modifier-view), and Defrag share the window contract. On open, the
adapter invokes `open()` and passes its result and the tool kind to
`compose(state, capability)`. Composition
returns `"window"` and declares each control role once. The
[shared canvas](../../src/app/view_canvas.cpp) owns the main control group,
retires its callbacks with that group and restores renderer state after the
ordered file-tool layers draw. Desktop supplies the same checked publication
operations to the shared window host. The host accepts a file-bank publication
for Decrypter and Defrag and a world publication for Deleter and the log
tools. Copier publishes through its own staged transfer.

| Host | Contract |
| --- | --- |
| `control(role, x, y, w, h, action)` | Declare a rectangle inside the 1024×768 canvas for `title`, `border`, `progress`, or `close`. Progress is at least six pixels wide. Set the release action to `close`, the empty string, or the tool's primary action. Defrag uses `start`. The other views use `select`. |
| `control_id(role, stem)` | Declare a unique ID stem for each of the four controls. Stems are 1–128 ASCII letters, digits, dots, underscores or hyphens. The host appends a space and the task instance. Omit all stems to use the legacy IDs and order. |
| `sprite(role, path)` | Image-based panels each declare a mounted TIFF under `graphics/` for `icon`, `close`, `close-hover` and `close-pressed`. |
| `sprite_style(role, opacity, fit)` | Optional style after declaring a sprite. Opacity is a percentage or −1 to preserve source alpha. `fit` scales artwork to the control rectangle. Defaults are 100 and true. |
| `border(state, lowR, lowG, lowB, highR, highG, highB)` | Declare normalized RGB corner colors once per `normal`, `hover` or `pressed` state. Low is the top-left and bottom-right color. |
| `border_outline(r, g, b)` | Declare the normalized RGB outline for hovered and pressed borders once. |
| `progress_fill(width, r, g, b, a, hoverR, hoverG, hoverB, hoverA)` | Declare the normal and hover fills as normalized RGBA for a signed integer width. Declare consecutive widths in ascending order. Widths outside the supplied range use the nearest endpoint color. |
| `tooltip(role, key)` | Optional qualified catalog key for a control's tooltip. |
| `version_tooltip(role, key)` | The same lookup with the installed tool version as a numeric `version` argument. |
| `caption(recipe, key, millisPerGrapheme)` | Declare a `status.*` caption recipe with a qualified catalog key and reveal delay. Zero displays the full caption immediately. |
| `caption_offset(inset, baseline)` | Optionally declare the progress caption's left inset and baseline relative to the progress rectangle once. Leave at least one pixel of the authored width after the inset. The baseline must be in 0…767. |
| `work_captions()` | Opt in to selecting recipes from [work observations](#file-tool-work-presentation). |
| `work_progress_policy()` | With work captions enabled, let the sample handler choose when to update the progress bar. |
| `label(role, key)` | Defrag declares authorized catalog keys for `title` and `close`. Both text controls are at least six pixels wide. |
| `label_fill(role, state, rgb)` | Set a Defrag text button's fill for `normal`, `hover` or `pressed` once per state. Use packed RGB from 0 to 0xffffff. |
| `label_offset(role, x, baseline)` | Set a Defrag text button's horizontal origin and baseline relative to its rectangle once. The origin must leave at least six pixels of width, and the baseline must be in 0…767. |
| `move_duration(milliseconds)` | Optionally declare travel time once for a targetable panel. Use a positive signed 32-bit value. |
| `move_offset(role, x, y)` | Optionally declare a non-title control's offset from the title once. Signed offsets in −1023…1023 horizontally and −767…767 vertically apply after movement begins. |

The [ID fallback](../../packs/hacker-elite/src/ui/tasks/file_tool_control_ids.lua)
uses the same stems as the bundled layouts.

When a layout omits a tooltip, the
[tooltip view](../../packs/hacker-elite/src/ui/tasks/file_tool_tooltips.lua)
can supply one through `tooltip` or `version_tooltip`. It exports `open`, `handle`
and `compose`. The adapter calls only `compose(capability)`, which returns
`"tooltips"`. Explicit layout declarations take precedence. Roles omitted by
both views have no tooltip. Catalog lookup uses the declaring view's namespace
permissions and the accepted locale. An invalid tooltip rejects opening or
reload before publishing controls.

Bundled and custom layouts can omit border states, the outline, or the
progress fill table. The
[palette view](../../packs/hacker-elite/src/ui/tasks/file_tool_palette.lua)
then fills those omissions. It exports `open`, `handle` and `compose`. The adapter
calls only `compose()`, which must return `"palette"` and declare all three border
states, an outline, and a consecutive fill table using the same bindings.
Explicit layout declarations take precedence. The
adapter validates the merged palette before publishing or reloading controls.
It builds border textures, blends the accepted colors, and clips the bar using
its signed width. Drawing reuses the composed palette.

The [layer view](../../packs/hacker-elite/src/ui/tasks/file_tool_layers.lua)
exports `order(capability) -> string`. List each of `icon`, `border`,
`progress`, `caption`, `buttons` and `editor` once, back to front, separated
by whitespace. `buttons` draws the close sprite or the Defrag text buttons.
Inactive layers have no visible output. The window validates and caches the
order on open or reload. An invalid order leaves the live window in place
during reload.

The [pointer order view](../../packs/hacker-elite/src/ui/tasks/file_tool_pointer_order.lua)
exports `order(capability, declared) -> string`. With explicit IDs, `declared`
contains the layout's control declaration order. Layouts that omit IDs supply
an empty string. The bundled policy uses the declared order when present and
uses title, border, progress, close for older layouts. A replacement can
return any order that lists the four roles once, back to front, separated by
whitespace. The frontmost control receives the hit, including passive controls.
Registration is scoped to the window's main controls. The Log
Modifier editor keeps its own controls and focus. Reload keeps the window's
stack position, suppresses the pending release after a successful replacement,
and keeps the accepted registrations if validation fails.

Defrag's `title` and `close` buttons can omit any fill state or label offset.
The [label style view](../../packs/hacker-elite/src/ui/tasks/file_tool_label_style.lua)
supplies the missing values. It exports `open`, `handle` and `compose`. The
adapter calls only `compose()`, which returns `"label-style"` and supplies
defaults using the same bindings. C++ validates the merged style and prepares
the labels before publishing the window or accepting a reload.

The title anchors movement. When needed, the
[travel view](../../packs/hacker-elite/src/ui/tasks/file_tool_travel.lua)
supplies defaults through the same movement bindings. It exports `open`,
`handle` and `compose`. The adapter calls
`compose(capability, title_x, title_y, border_x, border_y, progress_x, progress_y, close_x, close_y)`
with the layout's initial positions and expects `"travel"`. The bundled view
uses 1,000 ms for targetable panels and derives offsets from the rectangles.
Explicit layout declarations take precedence. Before publishing, the adapter
requires an offset for each moving control and a duration for targetable panels.

C++ interpolates the controls together while the selected task continues to
work. It computes signed progress width from the authored extent and checked work
counters. Invalid composition or art retires candidate controls before the
window can be published.

The [action controller](../../packs/hacker-elite/src/ui/tasks/file_tool_action.lua)
receives `handle(capability, pending, running, started)` when the window
services an unblocked release. It uses a fresh view from the window's
accepted selection. Return `capability` and issue `host.command(pending, "")`
to request the action. Returning the capability without a command declines
the release. Existing views can still return a matching action or an empty
string.

For `select` or `close`, `host.window_allowed()` consults the selected
[desktop task router](runtime.md#desktop-task-window-routing). For Defrag's
`start`, `host.start_allowed()` consults the selected start view. The host
accepts one command with an empty argument. The command must match the
pending release. The handler must make a successful permission query in the
same call. Invalid commands and script errors report a view failure. C++ applies an authorized command
through the checked session operation.

When a second valid release arrives before service, the
[release view](../../packs/hacker-elite/src/ui/tasks/file_tool_release.lua)
receives `replace(capability, pending, incoming) -> boolean`. Both actions
come from live controls and are `select`, `start` or `close`. True replaces
the pending action. False keeps it. The bundled policy retains a pending
close and otherwise takes the latest release. An error discards both requests
and reports a view failure. The window uses the selected policy instance from
open or its most recent accepted reload. Modal service discards pending actions,
and retired controls cannot submit requests.

Defrag selects the [start view](../../packs/hacker-elite/src/ui/tasks/defrag_start.lua)
with the window's accepted pack selection. It exports
`start(running, started) -> boolean`. The flags report positive game speed and
whether the window has accepted any scan observation. The bundled view accepts
only while running and before the first observation. The checked start command
validates the live task and game speed. Opening and F5 reload require the start
export before publishing a window.

The [file-tool placement view](../../packs/hacker-elite/src/ui/tasks/file_tool_follow.lua)
exports `follow(capability, selected, running, editing, moving) -> boolean`.
The capability identifies the native panel. The flags report task selection,
positive game speed, an open Log Modifier draft phase, and an active move.
The bundled rule follows a selected, running task except for Defrag.
A true result follows the current pointer if available and ends the target
move. A false result leaves native interpolation active. The Desktop excludes
pointer following under a modal. The adapter reuses the decision while these
facts match and preflights a replacement at reload. A later policy failure
disables following for that window until a successful reload.

The [caption requirements view](../../packs/hacker-elite/src/ui/tasks/file_tool_caption_requirements.lua)
receives `compose(capability, work_captions)` before a layout opens or reloads.
It calls `host.require_caption(recipe)` for each required declaration and
returns `"caption-requirements"`. The bundled view requires `status.source`
for an opted-in File Copier and `status.target` for other opted-in tools.
It also requires the legacy work recipes for Decrypter, Log Deleter and Log
Undeleter. C++ validates each requested recipe against the candidate layout.
A missing declaration rejects that candidate before controls are published.

The [opening caption view](../../packs/hacker-elite/src/ui/tasks/file_tool_initial_caption.lua)
exports `initial(capability, phase, layout_recipe) -> string`. A new window
passes `target`. A restored Log Modifier also passes its restored phase and
the recipe declared for that phase. Ordinary tools pass an empty layout
recipe. Return a recipe declared by the layout or the compatibility recipes
`status.source` and `status.target`. The bundled policy uses the supplied recipe
when present and otherwise selects `status.source` for File Copier and
`status.target` for other tools. C++ validates and resolves the recipe before
publishing the window. An invalid result rejects the opening.

The [fallback caption view](../../packs/hacker-elite/src/ui/tasks/file_tool_fallback_caption.lua)
resolves recipes the layout leaves undeclared. Its
`handle(capability, recipe, immediate)` returns a qualified catalog key and
calls `host.caption_delay(milliseconds_per_grapheme)` once with a value from
0 to 1,000. The bundled view uses the matching tool catalog and a 50 ms delay,
or zero when the legacy handler requests an immediate caption. Catalog lookup
uses the fallback provider's declared namespaces and the accepted selection.
Explicit layout recipes use their own catalog permissions and timing.

Lua selects subsequent recipes through the
[work caption handler](#file-tool-work-presentation). A layout that omits
`caption_offset` uses the [caption placement view](../../packs/hacker-elite/src/ui/tasks/file_tool_caption_placement.lua).
The adapter calls `compose(capability, width, height)` with the authored control
size. The view declares one offset and returns `"caption-placement"`. The
bundled view uses a five-pixel inset and a baseline three pixels below half the
control height. The offset is validated before opening or reload and stays
relative to the progress control during movement and work.

The [shared canvas painter](../../src/ui/remote_text.cpp) draws the prepared
single-line captions. The shared canvas applies the accepted progress width
and owns the visible line and its reveal. Reference English stays unclipped.
Localized captions reveal whole graphemes and clip between the inset and the
authored right edge. Right-to-left text aligns to that edge. A reload
repositions the visible line within the new extent while the reveal continues.

In [development mode](runtime.md#development-reload), point at a file tool
window and press **F5**. The replacement can update selection and close policy
with the layout. It keeps the window origin, current caption reveal and task.
An active movement keeps its original trajectory and duration. The next target
uses the newly accepted duration. File and log tools retain their target and
accepted work. Defrag retains its active private scan. Progress width uses the
new layout's extent, and future caption transitions use the accepted view. Log
Modifier also reloads from any editor control. It retains the draft and keeps
the input controls while the replacement still shows the editor. Failed layout or art
preparation keeps the accepted controls.
A successful reload discards the held release and keeps that tool's
accepted layout and opening caption policy for later openings.


#### File tool work presentation

File Copier, File Deleter, Defrag, Decrypter, Log Deleter and Log Undeleter can
opt in during composition. C++ calls
`handle(version, previousPhase, phase, outcome, slot, previousCursor, cursor, extent, previousCompleted, required, completed)`
once per ordered work observation using one VM for the prepared update. Return
a declared caption recipe name or an empty string to keep the caption. Call
`caption_percent(integer)` once if the recipe needs a percent argument.

- File Copier phases are `source`, `downloading`, `destination` and `stored`.
  Its outcome is the checked action, one of `none`, `bind-source`, `store`,
  `attach`, `clear-source` or `retire`. Retired changes skip the handler.
  The trailing `event` argument is `target` or `work`.
- Decrypter phases are `target`, `decrypting` and `finished`. Outcomes are
  `progress`, `decrypted` and `failed`. The two trailing booleans are
  `sourceMissing` and `worked`.

- Defrag phases are `target`, `working` and `finished`. Its outcome is empty,
  and its completion observation supplies full counters for the progress bar.

File Copier, Decrypter and Defrag pass −1 for slot and zero for the cursor and
extent fields.

Layouts without `work_captions()` use the
[compatibility view](../../packs/hacker-elite/src/ui/tasks/file_tool_legacy_work_caption.lua),
whose `handle(capability, ...)` receives the same observations after the tool
capability. It can return a recipe declared by the layout or a `status.*`
recipe for the fallback caption view. Call `caption_percent(integer)` for
a parameterized recipe or `caption_immediately()` to request immediate
fallback timing. The bundled views and compatibility view share
[caption rules](../../packs/hacker-elite/src/ui/tasks/file_tool_work_captions.lua).

With `work_progress_policy()`, call `update_progress()` to display the current
observation's counters or `reset_progress()` to restore the resting fill.
Supply at most one request per observation. Leaving both out retains the
previous counters. Layouts without that declaration use the
[compatibility progress view](../../packs/hacker-elite/src/ui/tasks/file_tool_legacy_work_progress.lua).
Its `handle(capability, ...)` takes the tool capability and the same work
observation. Return `update`, `reset` or `retain`. Both paths share the bundled
[progress rules](../../packs/hacker-elite/src/ui/tasks/file_tool_work_progress.lua).

The [progress eligibility view](../../packs/hacker-elite/src/ui/tasks/file_tool_progress_eligibility.lua)
exports `eligible(capability, phase, slot) -> boolean`. Both work-progress paths
consult it when they request an update. The bundled view admits File Copier
outside `source`, Log Deleter and Log Undeleter with a nonnegative slot, and
the other tools outside `target`. Log Modifier uses its editor progress policy.
A false or invalid decision rejects the proposed update before publication.
The window resolves the export on open and reload and uses the accepted view
for future observations. C++ still validates the counters used for width conversion.

The [resting fill view](../../packs/hacker-elite/src/ui/tasks/file_tool_resting_fill.lua)
exports `fill(capability) -> integer` from 0 to 100. The bundled policy starts
Defrag empty and the other tools full. C++ scales the percentage by the authored
width and rounds down. Reload retains any displayed work counters and
uses the replacement fill when the bar is resting or resets.

The [work width view](../../packs/hacker-elite/src/ui/tasks/file_tool_work_width.lua)
exports `conversion(capability) -> string`. The bundled policy selects
`integer` for Defrag and `x87` for the other tools. C++ checks the counters and
converts them using the accepted mode. Integer conversion truncates the
proportion and fills the bar for a zero divisor. The x87 mode rounds in
binary80 before truncating and uses signed integer-indefinite for a zero
divisor. Overflow uses signed integer-indefinite in both modes. Reload
converts the retained work counters with the newly accepted mode. The renderer
clips the signed rectangle.

The adapter validates each requested caption in order, including intermediate
captions in a batched update. The last successful request becomes visible on
checked publication with the task and bank changes.

## File-mission acceptance

The selected `hacker-elite:missions.file-copy` provider evaluates
claims under `file-mission-v1` and uses a null state schema.

[FileMissionRule](../../src/game/file_mission.h) activates the selected provider
through ContentSet::activate and exports exactly:

```text
evaluate(recipient, body, contact, description, target: string,
         attached: boolean, title: string, file_type, size, encrypted, compressed: integer,
         version: number, software_type: integer) -> string
```

The only host is `contains(body: string, needle: string) -> boolean`, a literal
byte search. Both inputs must be valid UTF-8 without NUL and at most 32,768 bytes.
It uses no pattern syntax, normalization or case folding; an empty needle matches.
It is callable only during evaluate and consumes the normal host-call budget.
Lua decides when to use the query and what a match means. The sandbox's pattern
functions remain disabled. No locale, time, RNG, filesystem, UI or publication
capability is exposed. All arguments are copied primitive values. For an absent attachment,
title is empty and all numeric metadata is zero, including version. Present
metadata is the actual owned FileData; binary32 version is widened exactly to
binary64. The subject is intentionally absent because native matching ignores it.

The C++ call requires a supported type-1 SessionMission and an owned
[MissionClaim](../../src/game/mission_claim.h) with that mission's nonzero ID. The
claim description is a snapshot captured with the body, not an active catalog
lookup during evaluation. Recipient/contact are bounded to 127 UTF-8 bytes,
body/description to 32,768 and target to 63. NUL/invalid UTF-8 and invalid present
FileData reject before invoking Lua. An empty description retains native
`strstr(body, "")` matching. Limits and identity checks are integrity constraints,
not game acceptance policy. Other mission families need their own supported rule
boundary rather than passing through this binding.

The default checks exact recipient/contact equality and a literal, case-sensitive
description substring in the body. It then returns `unsupported` for the native
ALL marker, `missing-file` for absent/wrong-title Data, `encrypted-file` for
positive encryption and `completed` for matching unencrypted Data. It does not
check type, size, compression, version or source. C++ already excludes negative
encryption. See [native recovery](../evidence/mission-mail.md).

The accepted results are `unmatched`, `missing-file`, `encrypted-file`,
`completed`, `rejected` and `unsupported`. `rejected` lets a replacement decline
data for its own conditions. A replacement can change matching/acceptance using
the same complete metadata. Unknown values, wrong return types, callback errors,
limits or cancellation discard the result and retire that instance. There is no
default fallback or retry. Invalid caller inputs leave a healthy instance usable.

Capture claim identity/text when composing a mission reply and retain both with
the raw body through later edits, dispatch and save/reload. Lua searches the
actual submitted body, so deleting/changing the claimed description no longer
matches. Translation changes must not regenerate an already captured claim.
New localized replies capture their own description. This extends native English
matching without turning a rendered caption into a mission identity. A claim
whose ID differs from the supplied mission is rejected before invocation. Live
dispatch must also validate the current session and active mission lifetime.

T10b3/T10b4 now capture and persist claims with drafts and queued Data. The
query itself sends no message and awards nothing: selected world.mail supplies
routing/payment/score/log/narrative candidates, and C++ stages ordered
publication with Desktop preflight. Candidate checks remain separate from the
live Send/restore checks. This stateless query does not satisfy L3 recurring
gameplay acceptance.

The [replacement test fixture](../../tests/fixtures/rule-packs/org.example.file-mission/manifest.json)
requires type-1, uncompressed version-2 data of at least six units and software
type zero. It declares an explicit replacement and exact base dependency. The
focused `file-mission-contract` checks that changed acceptance separately from
native defaults, captured Unicode claims and failures. No new display strings
are added; result names and file identities are protocol data.
