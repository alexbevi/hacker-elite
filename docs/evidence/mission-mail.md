# Mission mail dispatch and evaluation

This record covers the native path from Send through mission evaluation,
payment and completion effects. The [mail contract](../content/mail.md) owns
current routing, selected rules, private effect composition and publication.

## Reference and scope

Read-only recovery on 2026-11-12 verifies `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000` and 6,710
functions. Program Information and the original executable agree on SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Function reads retain saved revision `1792877132011:770c9b27:3`, unsaved false.
Manager identifies ready PID 9614. Doctor reports its known basename/exact-path
mismatch; exact-path MCP reads work. No annotations or native execution occurred.

MS2c adds [canonical employer routing](ordinary-missions.md#employer-mail-delivery)
for saved company mailboxes. The earlier initialized-recipient results below
retain their checkpoint scope. Current routing observations, per-recipient
semantics and the raw-key cross-recipient ordering adaptation are recorded there.

## Send and deferred delivery

| Native anchor | Recovered contract |
| --- | --- |
| SendMailInterface::SendClick `0x0807dee0` | Capture current To, Subject and Body, truncate To at 127 bytes, set From to PLAYER and call Message::Send. Replace the draft with a fresh Message and return local screen zero. There is no mission-success check in this callback. |
| Message::Send `0x08163620` | Stamp the current world date and resolve To through World::GetPerson. A known person receives the message through virtual GiveMessage. An unknown recipient creates a MAIL SERVER reply with subject Failed to deliver this email - unknown recipient and the original body. That reply is sent to the original From. |
| World::GetPerson `0x08170870` | Resolve the player's handle alias first, then exact person-name lookup. There is no email parsing, domain normalization or case folding. |
| GenerateCompanyUplink `0x081622c0` | Create the ordinary Person internal@Uplink.net at 128.185.0.8 independently of the player's active missions. Completing/removing the test mission does not make that mailbox unknown. |
| Person::GiveMessage `0x081645f0` | Append to that person's message list. It does not evaluate the mission inline. |
| World::Update `0x081702f0`, Date::After `0x08120fa0` | After updating the game date, run object trees only when current date is strictly after the next-update date. Run locations, companies, computers, then people, followed by events/plot. Set the next-update date to the current date plus two seconds. Do not replay missed intervals. |
| Person::Update `0x08163a20` | PLAYER returns without consuming inbox mail. Each other person consumes at most the first queued message per world update. Only a message from PLAYER reaches the mission scan. |

The person scans the player's live mission list in index order. A mission is
eligible when its contact exactly equals that person's name and `strstr` finds
the entire mission description in the message body. Subject is ignored. A
matching body can contain surrounding text. Case and line breaks matter.
Without a matching mission, the queued message is consumed silently. ARC and
Arunmor contacts have plot hooks before this scan; those are outside T10.

A successful evaluator removes/destroys the mission at the current index. The
loop still increments its index, so an adjacent mission shifted into that slot
is skipped. Failed evaluation retains the mission and scanning continues. The
incoming message is destroyed and removed after the scan. A second queued copy
cannot award the already removed mission, even if processed in a later update.

[Named recipient routing](../content/mail.md#named-recipient-routing) uses the
exact Person lookup from World::GetPerson for captured actors. Read-only
verification used the pinned Linux program at revision
1792877132011:57ded7a6:3. A live Send and save/reopen test checks that a personal
mission reply reaches the same ordinary evaluator as an employer reply.

## Test file acceptance and effects

Script33 at `0x08060ea0` creates a type-1 mission with difficulty 1, employer
Uplink, contact internal@Uplink.net, payment 0 and target data title
`Uplink test data`. Its completion address is 128.185.0.8 even though its attached
link points to the test machine at 128.185.0.4. Do not replace that native value
with an assumed file-origin requirement.

Mission::SetDifficulty `0x08104110` writes the score award; SetPayment
`0x081040e0` writes the amount. The constructor `0x08105ae0` initializes payment
status to zero. Mission::SetDescription `0x08104dc0` stores the full description,
including its LF, at the field searched by Person::Update.

MissionGenerator::IsMissionComplete `0x081325e0` dispatches type 1 to
IsMissionComplete_StealFile `0x081323e0`:

- A present attachment with an exact matching raw title and encryption zero
  succeeds. Type, size, compression, version, originating host, access logs and
  the existence of a remaining gateway copy are not tested in this branch.
- A matching title with positive encryption produces Mission NOT completed mail
  identifying the level and requesting decryption. The mission remains active.
- Missing/wrong-title data reaches the missing-attachment response. Negative
  encryption reaches that response too; the standalone FileData validator
  currently excludes negative encryption.
- The all-files data marker takes a different handler. T10's single test file
  does not establish all-files mission support.

MissionNotCompleted `0x0812f380` sends the response from the contact to the
original sender and appends the automated-response footer. It does not change
balance or ratings. Subject/body claim alone is not success.

MissionCompleted `0x0812f480` performs these effects in order:

1. Send Mission completed mail from the contact, reporting the payment and
   employer. Payment status zero reports/pays the full amount; status one uses
   signed division by two. Other payment statuses omit the payment operation.
2. Call Person::ChangeBalance `0x08164610` with Anonymous benefactor, even for
   zero. BankAccount::ChangeBalance `0x08107ff0` changes the current account and
   appends its ordinary access log with source unknown, owner the account
   holder, suspicious 0 and type 1. Thus the test adds a log without adding cash.
3. Add difficulty to the Uplink score through Rating::ChangeUplinkScore
   `0x08166e00`; then apply the type-indexed Neuromancer score change through
   Rating::ChangeNeuromancerScore `0x08166b60`.
4. Run ConsequenceGenerator::MissionCompleted `0x08123d90`. Its steal-file
   handler `0x081226f0` returns for this single-file case. Its all-files
   news/trace/random branch is not reached.
5. Hide attached locations only when their computers have the relevant native
   targetable flag, then request sounds/success.wav. GenerateUplinkTestMachine
   `0x0815efb0` sets that flag false, so the test link remains displayed. C++ must
   own the UI cue.

Read-only follow-up on 2026-11-19 retains revision
`1792877132011:770c9b27:4`, unsaved false, in the same exact Linux reference.
Person::Update `0x08163a20` removes a successful assignment after the family
evaluator returns and advances the index even after removal. MissionCompleted
has no affordability check before Person::ChangeBalance: signed negative and
zero rewards use the same operation as other changes. Its consequence runs
before a later mission evaluation. The
[balance contract](fines.md#player-balance-change-candidates) supplies wrapped
money, paired logs and the selected overdraft/fine policy.

SessionMail now stages each pay through that selected operation and returns the
post-child balance to the parent Lua rule. A fine-assignment advance is therefore
visible to later balance reads and payments. Each complete call applies private
ratings, requested hiding and new removals, then composes its ALL-file child
before a later reward. This retains shared RNG order. As in the prior standalone
mapping, the ALL child receives a captured mission after private removal/hiding;
its declared hosts do not observe the location's display flag. Replies stay
editable and unstamped until the parent finishes, and queue consumption follows
by captured ID. These are atomic-presentation/integrity adaptations, not early
publication or a second game rule. The captured claim/index set does not acquire
newly assigned fines during this same submission.

[Reward checks](../../tests/mission_reward_balance.py) compare authored signed
terms with an independent fine oracle, separately from custom consequence and
fine-advance policies. A synthetic completion draw proves interleaving with two
fine-generating payments; the existing ALL checks cover the actual consequence
providers. Failure, stale publication and saved reopening retain complete state.
The [Desktop check](../../tests/desktop_world.cpp) also covers a silent one-mission
to one-fine replacement and unrenderable replacement rollback without relying
on changed list counts. These synthetic checks do not establish earned default
negative-reward missions, physical input or native gameplay parity.

The Uplink table at `0x0818fac0` has score thresholds 0, 1, 2, 6, 15, 35, 60,
90, 125, 160, 220, 300, 400, 600, 1000, 1500 and 2500. Reads at `0x0818f660`
confirm Registered at index 1 and Beginner at index 2. SetUplinkRating
`0x08166720` initializes the score to the chosen rank's threshold. The fresh
test mission therefore changes score 1 to 2 and rank 1 to 2. The promotion
handler sends Congratulations from internal@Uplink.net after the completion
mail. Its body names the player handle and new rating. The table read and
instruction at `0x0812f61c` establish the type-1 Neuromancer delta as zero from
`0x0818fbc4`. Initial Neuromancer rank 5/score 0 and credit rating 10 stay fixed.
No RNG draw is reached by this fresh-agent single-file result.

Tutorial chapter-two step 69 only checks local screen zero. Step 70 announces
completion and two emails without checking the mission result. See the
[transition ledger](tutorial-transitions.md). T11 must test the real result
separately from this optimistic narrative gate.

## Saved state and standalone mapping

Person::Save/Load `0x08163d60` / `0x08163f10` include the queued message list.
Rating::Save `0x081668f0` includes scores as well as displayed ranks and credit.
Message::Save/Load `0x08162cb0` / `0x08162d60` omit attached Data. World::Save/Load
`0x08170470` / `0x08170530` persist the current date but omit the next-update
date. Saving native queued mail therefore does not establish attachment or
scheduling continuity. Standalone pending submissions retain owned Data.
[Saved ordinary Player replies](../content/mail.md#saved-player-replies) in
canonical inboxes use the attachment-free contract and the same recipient rule.
The pinned executable checks two campaign To values before the ordinary scan.
Those branches remain separate from ordinary reply evaluation.

Agent::GiveMessage at 0x081019e0 appends through Person::GiveMessage, then
imports links in list order and codes from the message tree. Player::GiveMessage
at 0x081661d0 calls that Agent path and separately copies Data on arrival.
Message::Save retains both grant collections, and Person::Update does not import
them again. The standalone evaluator preserves this distinction when processing
a saved head. The already saved ownership data supplies access after restart.

Lua must own recipient availability, claim/mission matching, update eligibility,
acceptance, score/payment policy and narrative outcomes. C++ must own draft
capture/editing, mailbox/mission identities, ordered dispatch, owned Data,
validated candidate publication, storage, pane closure and UI cues. Use selected
providers through ContentSet::activate for base and replacements; custom errors
must never run a default evaluator.

T10b2 defines the public rule boundary from this contract. It must cover:

- Stable mailbox and mission/behavior IDs, including a mailbox that outlives
  its last active mission. Do not derive known recipients from current contacts.
- A claim representation that preserves native body matching in English while
  keeping translated replies and saved drafts usable after a locale change.
  The existing raw draft has no semantic claim metadata. Feeding the active
  translated caption into a rule would make content-only translations change
  gameplay. This needs an explicit contract before live dispatch.
- Bounded ordered mail candidates and producer-authorized SessionText outcomes,
  with matching, payment/rating data and response IDs owned by the selected pack.
  Subjects and file titles must not become translated routing identities.
- Actual score values, queued owned attachments, accepted effect identities and
  the next world-update cursor in the save contract. Infer older missing scores
  only through an explicit selected migration; inspection must not write saves.
- One publication of queue consumption, mission removal, account/logs, ratings
  and resulting mail. Failed validation/preflight/provider calls or save retries
  must not leave partial or repeated rewards. Preserve the native scan order.

These are implementation requirements, not a shipped API/schema or claimed
restore behavior. Base/runtime v111, thirteen providers and body 6 are unchanged.
Mutable access logs, plot recipients, other mission families, incoming player
attachments and retail save import remain outside this recovery's supported scope.

## Checks and limits

Evidence comes from the reachable decompilation, MissionCompleted payment/index
disassembly, native setter cross-checks and raw table/string reads. Source
HEAD/status and all 153 guarded source hashes are unchanged. No runtime code,
catalog, installed build or save is changed by this slice. There is no new test suite
for a documentation-only recovery. Native execution, audible/raster parity,
other-platform behavior and T10b dispatch remain unverified or unimplemented.

<a id="t10b2a-selected-file-acceptance"></a>

## Selected file acceptance

[FileMissionRule](../../src/game/file_mission.h) now activates
org.hackerelite.base:missions.file-copy under file-mission-v1. Its type-1 input
uses the actual SessionMission, raw draft and owned MissionClaim. C++ validates
the nonzero matching ID, field bounds/UTF-8 and FileData. Lua decides exact
recipient/body/title matching and encryption outcomes. The sole contains host
is a bounded literal-byte search; it leaves Lua pattern functions disabled.
Fresh reads confirm the native ALL marker at 0x081b7f24. The default returns
unsupported for that separate family instead of inventing completion.

MissionClaim captures description bytes with a stable mission ID. Evaluation
does not resolve catalogs, so previously composed English or translated bodies
remain matched to their captured text after a catalog/locale change. Edited
bodies are searched again. Empty descriptions and pattern metacharacters retain
literal native substring semantics. The value/query contract exists; composer
capture, old-draft conversion and saved claim fields remain T10b3/T10b4.

Default/custom candidates share ContentSet::activate. The authored replacement
adds type/size/compression/version/software restrictions that the native default
does not have. No reward, message, queue or file mutation is exposed. The
[public contract](../content/file-tools.md#file-mission-acceptance) specifies the
thirteen arguments, semantic results and failure lifetime. Base/runtime v112
adds the fourteenth provider; body 6/catalogs and source inventory are unchanged.
Focused checks cover default acceptance/order, UTF-8 capture, custom metadata
and invalid/provider/cancellation failures. Exact results belong to [historical slice log](../STATUS.md#historical-checks);
candidate success is not mission execution or native runtime parity.

<a id="t10b2b-routing-and-result-candidates"></a>

## Routing and result candidates

Fresh read-only Rating::ChangeUplinkScore/ChangeNeuromancerScore and
MissionCompleted/MissionNotCompleted recovery confirms response order, the
exact-Skilled/analyser information gate and zero-change Neuromancer recomputation.
The full table at 0x0818fb60 has thresholds -1024, -512, -128, -32, -16, 0, 32,
64, 256, 1024 and 2048. Native label catalog IDs retain the existing status-pane
mapping. No floating-point or RNG primitive is required for this single-file path.

[MailRule](../../src/game/mail_rule.h) now activates world.mail. Its default
routes PLAYER/handle aliases and the persistent internal contact independently
of active missions. A recipient candidate scans ordered current missions and
delegates file/body acceptance to the independently selected file provider.
Successful removal preserves the shifted-index skip. Missing/encrypted files
retain the mission and produce the native incomplete response. A custom rejected
result uses explicitly authored feedback. Unknown-recipient bounce preserves the
raw body and does not evaluate missions.

Full, half and other payment-status branches preserve zero-value logging and
signed truncation. Lua owns score/rank/credit results and response order. Employer
and rank arguments remain producer-authorized text references, resolved at display
time; raw sender identity is separate from the From caption. The catalog IDs,
their native use sites and authored exceptions are in
[the provenance record](content-origins.json).
Negative payments now compose selected balance/fine consequences through the
private dispatcher. Current supported families and ALL mechanisms are defined
by the [mail contract](../content/mail.md); unsupported plot families remain gated.

The existing security owner already carries the shared world-update cursor and
selected idle gate. This slice adds no mail timer. T10b3 must run recipient heads
after computer updates under that same prepared gate and publish the combined
world result once. Current candidate input does not prove live session/queue
lifetime. It contains explicit payment status and targetable facts; these are
not inferred from a display caption or file origin.

Candidate checks cover exact default mail, routing, signed amounts, all positive
Uplink thresholds, Neuromancer initialization/recomputation, native scan order,
deferred translations, selected file replacement and custom mailbox/rewards/text.
Provider, formatter and capacity failures return no partial result. Balance
overflow uses the selected current-account mechanism's wrapped arithmetic.
The first formatted-message check caught lookup before typed arguments existed;
complete recipes now validate after staging. Unsupported results discard earlier
effects without retiring a healthy owner. These are authored C++/Lua checks, not
retail execution or saved dispatch acceptance.

Base/runtime v113 adds the fifteenth provider and world-mail-v1. Catalog wording
is transcribed from the recovered functions; pseudo text and the training example
are authored. Body 6 and installed game behavior remain unchanged until the queue/
state/publication and C++ Send slices. Raw sender, scores, payment/targetable facts,
claims, text recipes and the shared cursor require explicit save conversion.

<a id="t10b3a-durable-mail-records"></a>

## Durable mail records

Fresh read-only Person::Save 0x08163d60, Message::Save 0x08162cb0,
Rating::Save 0x081668f0, World::Save 0x08170470 and World::Update 0x081702f0
confirm the persistence/update mapping above. The same exact Linux program,
compiler, image base and saved revision are used; no Ghidra mutations occur.
Message serialization omits Data; World saves its current date but not the date
at offset 4 used by Update's strict gate. The standalone body-7 format preserves
both, as an explicit continuity extension rather than a retail-save claim.

SessionState now owns the shared next-update cursor; SessionSecurity's prepared
result reads and publishes that value and rejects changed input cursors. Its
transient connection/trace data still resets. SessionText owns one-level deferred
references used by both candidates and saved inbox messages. Drafts/queued mail
own Data and captured claims; records also carry score totals, raw sender,
payment status, nullable targetability and monotonic queue/inbox IDs.

The codec does not infer gameplay facts. Older bodies decode without rules or
writes, leaving absent scores/queues and unknown targetability for the next
selected preparation. Existing unpaid missions retain status zero. Synthetic
checks cover record round trips, translation after reload, malformed fields,
owned snapshots, stale cursors and strict-gate reload continuity. These are
storage/security checks; live recipient dispatch, one-time mission publication,
C++ Send, original native execution and physical/raster/audio parity remain open.

<a id="t10b3b1-prepared-world-dispatch"></a>

## Prepared world dispatch

Fresh read-only queries use the same /Users/alex/Uplink.gpr, exact
/Linux/uplink.bin.x86, x86:LE:32:default/gcc/base 0x08048000 and saved revision
1792877132011:770c9b27:3, unsaved false. The original executable hash remains
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Doctor retains its known basename/exact-path mismatch; exact metadata/function
calls succeed. No Ghidra mutation or original executable execution occurs.

| Native read | Backend mapping |
| --- | --- |
| MissionCompleted 0x0812f480; VLocation::SetDisplayed 0x0816f680 | Targetable attached locations receive SetDisplayed(false), writing offset 0x65. Preserve the saved link; the current standalone display model becomes 0/hidden. |
| GenerateUplinkTestMachine 0x0815efb0; Computer::SetIsTargetable 0x08109a10 | The test machine explicitly stores false at computer offset 0xb4. The selected targetable query reports protected for this address; unverified addresses remain unsupported. |
| Rating::ChangeUplinkScore 0x08166e00; Gateway::HasHUDUpgrade 0x08113620 | Skilled information checks bit 2 of the gateway HUD byte. Supply the actual canonical HUD_ConnectionAnalysis upgrade fact, not an inventory caption. |
| World::Update 0x081702f0; Person::Update 0x08163a20 | Strict shared gate; computers precede people, one queued head per non-player person. Mission removal still skips the shifted adjacent index. |
| UpdateBTree 0x08058860; ConvertToDArray 0x08059f80; RecursiveConvertToDArray 0x08059f00 | Convert using node/left/right preorder and update valid array entries in order. This does not establish sorted-key traversal of a general native people tree. |

SessionMail prepares missing scores/targetability through selected world.mail
queries and processes owned queue snapshots using the selected file evaluator.
The v2 targetable export is new standalone API; it does not mirror a native method
or grant permission to regenerate saved facts. Known values persist across pack
changes. Other targetability/world-recipient families remain explicit gaps.
The default supported person subset has one processing recipient. Multiple custom
recipients use deterministic raw-key order, an authored extension with separate
checks. Canonical queued mailboxes must remain available; changed selection cannot
silently bounce/drop their previously accepted submissions.

GameSession::prepareWorldUpdate stages the existing computer result, then mail
when the selected shared cursor changes. commitSecurity binds the complete source
world with transport generation normalized, then swaps/assigns the owned result
without replacing the SessionState allocation. It publishes queue consumption,
mission removal, account/logs, score/rank/credit, messages/raw sender/references,
host display, caught effects, RNG and cursor together. Failed/unsupported dispatch
retires its mail owner and publishes nothing; there is no default retry.

Synthetic checks cover one head, duplicates, stale queues/funds, save-generation
continuity, failed-save retry, uninterrupted/restarted equality, missing facts,
selected failures after staged computer effects, and combined caught/completed
publication. Custom rewards/narrative, targetability, preserved saved facts and
multiple-mailbox ordering are checked separately from the native default.
These are backend checks. Desktop notification/view/audio preflight and adoption
remain T10b3b2; admission, raw-sender reply routing, claim capture and Send remain
T10b4. No physical, audible, raster or general native people parity is claimed.

<a id="t10b3b2-desktop-publication"></a>

## Desktop publication

Read-only recovery on 2026-11-12 uses the same project, exact Linux program,
language/compiler/base, original executable hash and saved revision recorded
above. Manager reports Uplink PID 9614 ready; doctor retains its known
basename/exact-path mismatch. Exact project, metadata and function reads succeed.
The source checkout, 153 guarded source hashes, original executable and sixteen
retail archives remain unchanged. No native execution or Ghidra mutation occurs.

| Native read | C++ presentation contract |
| --- | --- |
| MissionCompleted 0x0812f480; SgPlaySound 0x08173680 | Completion requests sounds/success.wav. SgPlaySound uses Mix_VolumeChunk(0x20), one quarter of SDL_mixer's full 128. Failed loading returns without reversing mission effects; the third boolean is unused. |
| StatusInterface::Update 0x0807ebe0 | Empty function. Preserve the ratings captured when the pane opens; reopening reads the accepted world. |
| FinanceInterface::Update 0x08067af0 | Poll only when lastPoll + 5 < time(NULL). Keep existing signed balance comparisons, previous -1 sentinel and account delta behavior. |

Existing [notification timing and cues](notification-sounds.md) remain with
HudNotifications: new rows arrive over 1000 ms with one quarter-gain newmail.wav
command per row; retained rows do not repeat cues. Native World updates before
the HUD, so completion commands precede arrivals in Desktop's output.

Desktop::serviceSecurity now uses GameSession::prepareWorldUpdate. Before commit,
it prepares notification rows, deferred tooltip text, preallocated callback
bindings, arrival cues and an unpresented image draw. Preparation retains existing
buttons, callbacks, selection and motion; rollback restores registrations. A
successful commit publishes the prepared rows without allocation or rebinding
failure. The ordinary post-update HUD pass keeps its existing animation behavior.

FinancePaneView validates/render-prepares a prospective account page, then restores
the visible page without changing previous balance or poll time. The inspection
adapter previews Status with proposed ratings without changing its entry snapshot/reveal.
Success commands pass existing queue bounds before publication. Any required
caught-disconnect destination is prepared before the same game commit. The normal
Desktop frame clears these preparation draws before presentation. Cached render
resources may remain; game state and visible controls remain authoritative.

This is a C++ UI/mechanism slice. Lua keeps all mission, payment, score, routing
and security decisions through the existing selected providers. No new gameplay
behavior, host, catalog key, saved schema, base version or runtime contract is
introduced. Existing sound bounds can reject a large completion burst as a whole;
the submission remains queued. WAV availability/playback remains best effort in
the existing audio owner, independently of command publication.

The synthetic desktop-world contract covers paused/default/custom publication,
one-time cues/order/gain, current notification callbacks, native Finance polling,
Status entry snapshots/reopening, preserved links for custom hiding and saved
custom effects reaching the same Finance UI after reload. Failure fixtures cover
foreign notification controls, missing glyphs in future Finance/Status text,
cue capacity and both early/late caught-disconnect rejection. They compare the
full encoded world and profile bytes/mtimes, verify no leaked controls/cues and
exercise retained callbacks plus retry after removing a foreign control.

Queues are authored fixtures. Send/admission, raw-sender reply routing and claim
capture remain T10b4. These checks do not establish original-game raster/audio
parity, physical input/listening, other OS execution, full chapters 2/3 or L3.

<a id="t10b4a-composed-mission-claims"></a>

## Composed mission claims

Fresh read-only manager/project/metadata/function queries on 2026-11-12 verify
the same exact Linux program, architecture/compiler/base, original executable
hash and saved revision recorded above. PID 9614 is ready; doctor retains its
known basename/path mismatch. No native execution or Ghidra mutation occurs.

MissionInterface::ReplyClick 0x0807c5e0 checks the captured mission pointer
against the indexed live entry. A mismatch closes the local pane. On a match,
it copies the raw contact at offset 0x60 and the exact description at offset
0xe0 into the existing completion-claim body, then opens SendMail and stages
the To/Subject/Body caption changes. SendMailInterface::SendClick 0x0807dee0
later reads the visible captions, not an unrevealed target string.
Person::Update 0x08163a20 retains the literal description/body substring predicate
already recovered above; capturing a claim is not a completion event.

C++ MissionPane resolves one description for both the reply body and owned
MissionClaim. MailPrefill transports the stable mission ID and that exact text;
MailComposer retains it independently of the current catalog and its caption
animation. Visible-draft capture, editing, attachment selection, pane changes
and save/reload retain the value. Clear and a new unrelated email reply reset
claims. Failed prefill leaves the source pane and saved draft intact.
The existing desktop.mission.reply.subject/body catalogs still frame the reply;
the mission description retains its existing selected producer/catalog identity.
SessionDraft::validate reuses the existing field/Data/claim constraints without
changing body 7. There is no new game policy, Lua API, catalog key or runtime ID.

The existing selected missions.file-copy evaluator receives the owned snapshot.
Default checks prove that a partial reveal and an edited-away description remain
unmatched. A French reply saved through SessionStorage reopens under the base
catalog and en-xa locale with the same body/claim and passes the default candidate
predicate with matching Data. The real File Copier/Memory/Reply/attachment path
also retains its claim and reaches the selected evaluator. These checks publish
no mail, reward or mission completion. Existing file-mission checks separately
cover custom replacement through the same API.

EmailInterface::EmailReply 0x080667c0 copies raw sender offset 0x90, whereas the
current standalone reader still uses displayed From text. Message::Send
0x08163620 distinguishes direct delivery from the MAIL SERVER bounce. Those
fresh findings remain T10b4b/T10b4c work, including explicit missing-sender
preparation for older worlds and new manually composed claim capture. Do not
infer sender identities from translated captions. Full Send/tutorial, physical,
audible, native-raster and other-platform acceptance remain open.

<a id="t10b4b-raw-sender-facts-and-reply-routing"></a>

## Raw sender facts and reply routing

Fresh read-only recovery on 2026-11-12 verifies the exact Linux program and
original executable SHA-256 above. ScriptLibrary::Script33 0x08060ea0 calls
SetTo with PLAYER, SetFrom with Uplink public access system and SetSubject with
Welcome to Uplink. Its later mission uses internal@Uplink.net as a different raw
contact. EmailInterface::EmailReply 0x080667c0 copies the message's raw sender at
offset 0x90 into a 128-byte buffer, then schedules sendmail_to over 1 ms. It does
not resolve a translated From caption or substitute the mission contact.
Saved function revision remains 1792877132011:770c9b27:3, unsaved false. No Ghidra
mutation or native execution occurs.

The existing Message::Send 0x08163620 and World::GetPerson 0x08170870 recovery
still governs delivery. A sender need not be a supported recipient. In the
ordinary default world the welcome sender resolves to unknown, so a future
submission to it can bounce. Preserve GetPerson's player-handle alias precedence;
do not describe that raw value as universally unrouteable for every player name.

This is mixed data/UI ownership. Selected session.initialize supplies the native
raw value; C++ owns missing-fact preparation, validation and Reply presentation.
The new standalone API is message_sender(message_id, from_key, subject_key),
not a recovered native export. It receives qualified references and no hosts.
The default matches its welcome pair and returns the native literal; custom
providers use the same public activation and signature. A deterministic lookup
needs no durable VM state, RNG, world body or credential access.

prepareMessageSenders in session_creation.cpp considers only empty sender fields
whose From and Subject producer is session.initialize. Known saved values and
other producers are untouched. Unrecognized references remain empty. The full
candidate is validated before return; errors, invalid values and cancellation
discard it. prepareMailState integrates this with new/restored world preparation.
Structural record inspection remains rule-free. Restore keeps the original
record for stale-publication checks; initialization neither writes a save nor
regenerates world/file state. Explicit save persists accepted facts in body 7.

MailReader uses the captured raw sender for Reply's To and independently formats
From, Subject and reply framing through existing catalogs. An unknown raw fact
uses ui.action.failed.title/body and leaves the reader and retained draft intact;
that feedback is a standalone unsupported-case policy, not a native empty-sender
behavior claim. Tutorial's sender-reference objective is unchanged.

Base 0.115.0/runtime v115 require session-initialize-v4 and retire v3. Fifteen
providers, null initializer schema, body 7, numeric patches, existing initialization
hosts and catalog keys remain unchanged. Existing custom packs/fixtures advance
their exact base pins; initializer replacements add the typed query. See
[the authoring contract](../content/mail.md#raw-sender-facts).

Focused checks cover default/custom new worlds and restored missing facts,
known-fact preservation under replacement/failing modules, producer/reference
ownership, malformed/oversized/NUL results, absent hosts, cancellation and late
rollback. Reader/composer checks cover raw routing with translated From, retained
drafts and usable Close after unknown-sender feedback. SessionStorage checks
separate in-memory preparation from unchanged files and subsequent explicit save.
Installed-content/default/custom checks and ASAN/UBSAN pass locally. These do not
exercise real Send, mission publication, native raster/audio, physical input,
Windows/Linux execution, hosted CI or L3 recurring-gameplay acceptance. T10b4c
retains actual admission/Send and the parent T10b4 installed gameplay gate.

<a id="t10b4c1-checked-mail-admission"></a>

## Checked mail admission

Fresh read-only SendMailInterface::SendClick 0x0807dee0, Message::Send 0x08163620,
Person::GiveMessage 0x081645f0, Agent::GiveMessage 0x081019e0 and Message::Save
0x08162cb0 queries on 2026-11-12 retain the exact project/program, original hash,
architecture/compiler/base and saved revision above. PID 9614 remains ready;
doctor retains only its basename/exact-path mismatch. No native execution or
Ghidra mutation occurs.

SendClick reads the visible To/Subject/Body, sets raw From to PLAYER and invokes
Send before replacing the draft and returning local screen zero. Send stamps
the current world date. A known recipient's virtual GiveMessage receives the
owned message immediately; ordinary Person only appends it. Unknown routing
creates a new MAIL SERVER message to the original sender with the recovered
failure subject and original body, then repeats routing for that response.
Agent::GiveMessage appends the message and imports its links/codes. It does not
evaluate a mission or move an attached Data object into the gateway. Native
Message::Save still omits Data. Incoming player attachments remain outside the
supported inbox scope established in T10b1; they are not silently discarded here.

SessionMail::prepareSend uses the existing selected route/bounce API. It returns
an owned queued/direct/bounced candidate, clearing only the candidate draft.
Recipient Data remains owned; its missing claim snapshots are captured once in
the composing locale without a C++ matching predicate. Existing claims survive
locale changes. The later selected file/mail rules still decide the actual
body/Data result under the existing shared world gate. Bounce inputs carry no
mission/link facts. No timer or inline recipient evaluator is introduced.

GameSession::prepareMailSend captures the original encoded world and validates
candidate encoding before exposing it for presentation preflight. commitMailSend
checks session/revision, rule owner, cancellation and every captured world field,
allowing a changed transport generation alone. A consumed/moved/reset/stale
candidate cannot publish again. Publication swaps only mail/draft and possible
bounce-effect fields, retaining the SessionState allocation and current clock,
security and task owners. A dropped preparation writes nothing. Capacity and
unsupported incoming-Data failures leave healthy rules available for retry.

Direct player fields use the new mail.authored value template. This is authored
formatting machinery, not recovered narrative. Both catalogs preserve the literal
argument, including braces/apostrophes. Existing world.mail and missions.file-copy
activation, features, hosts, schemas, numeric patches, body 7 and base/runtime
v115 are unchanged. Default/custom admitted submissions, restart/gate ordering,
immediate delivery/bounce, failed-save retry, duplicate/stale/move/reset/cancel,
capacity and provider-error checks pass locally.

T10b4c is split at this publication boundary. T10b4c2 must connect actual visible
click capture, notification/UI preflight and composer retirement without storing
the old draft again, then complete all parent installed default/custom/locale
acceptance. No Send button is enabled by this backend slice. These checks do not
complete a physical tutorial or establish native raster/audio, other-platform,
hosted CI or L3 acceptance.

<a id="t10b4c2-composer-send"></a>

## Composer Send

Fresh read-only SendMailInterface::SendClick 0x0807dee0 and Message::Send
0x08163620 queries on 2026-11-12 retain the exact Linux identity above, original
executable hash and saved revision 1792877132011:770c9b27:3, unsaved false.
Current project/open-program metadata still identify Uplink and
/Linux/uplink.bin.x86, x86:LE:32:default/gcc at 0x08048000 with 6,710 functions.
No native execution or Ghidra mutation occurs.

SendClick takes To/Subject/Body from the current controls, sets raw From PLAYER
and calls Send. It then replaces the draft with a fresh Message and returns
local screen zero. No Close or mission-success sound is requested by this
callback. Recipient evaluation remains deferred as recovered above.

MailComposer stages an owned SessionDraft at the click. It reads committed visible
captions, including a partial reveal, with owned claims/Data. IME preedit and
future caption targets do not enter the request. Pending requests coalesce and
retired/failed owners cannot hand them off. C++ owns this UX; selected rules
retain routing, bounce narrative and later mission evaluation.

Desktop::sendMail uses checked admission, then detaches composer/picker controls
through ButtonManager::Replacement. prepareWorldPresentation is shared with
the existing world publisher and preflights notification registration, callbacks,
tooltips and rendering plus any active Finance/Status view. A failed preflight
restores the old controls and leaves state/files untouched. Existing feedback
permits explicit editing/repair/retry without automatically resending.
Selected-provider failure retains retirement and no default fallback.

An interleaving regression first reproduced a computer-only Update command
prepared before Send publishing its cursor afterward without recipient work.
SessionSecurityChange now retains its event and rechecks pending mail at commit.
That old command rejects once Send admits a queue entry. The existing combined
world command retains full-world binding and computer-before-person publication,
as confirmed by a fresh World::Update 0x081702f0 read. This is a standalone
command-lifetime fix, not a new native scheduling rule or Lua API.

After accepted commit, C++ publishes notifications and destroys the composer
without ordinary draft storage. Selection/input retire afterward. Immediate
delivery/bounce uses native HUD arrival cues; queued completion retains world
success-before-arrival ordering. No send-success shortcut is added.
The two temporary desktop.compose.send.unavailable title/body entries retire.
Fifteen providers, null schemas, body 7, numeric patches and base/runtime v115
are unchanged.

Checks cover actual UI Reply/attachment/Send, manual and partial/edited claims,
missing/wrong/encrypted Data, direct/unknown recipients, duplicate clicks and
IME preedit. Late registration/glyph/capacity failures preserve the composer
and permit explicit repair/retry; a failed custom route cannot use PLAYER as a
default fallback. Default/custom queued saves reopen under en-xa and reach the
same selected results and Finance UI. A French reply still completes after its
translation pack is removed. Accepted Send is not repeated by failed-save retry
or a later restart.

The existing real File Copier/Memory/Reply/picker route now submits its owned
copy through Send, completes the test mission and reopens the saved result.
The zero-credit reward preserves the balance after earlier tool purchases and
adds one log to that existing account. Earlier page Escape coverage runs before
advancing world time, since the later computer update may disconnect the hack.
Installed-content and both retail resource-layout checks are listed in PROGRESS.

These are synthetic input/controlled-date checks on Intel macOS, not physical
application input, listening, native raster comparison, other OS execution or
hosted CI. T10b4 is complete locally; T11 must still connect chapter two and its
committed-file observation. T5b, L3/L4/M14 and both full plans stay open.
