# ALL file-theft completion

## Reference and boundary

Read-only recovery uses `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, `x86:LE:32:default`, gcc, image base `0x08048000`,
SHA-256 `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The connection identity/readiness was verified before recovery. Returned revision
is `1792877132011:770c9b27:4`, unsaved false. Evidence is decompiled control flow,
setters proving field identity, and assembly for parsing, signed comparisons and
x87 conversion. No retail executable was run and the database was not mutated.

| Function | Address | Evidence |
| --- | --- | --- |
| BBSScreenInterface::AcceptClick | 0x0808b7f0 | Shared automatic rank/type-6-self gates, with no ALL theft branch. |
| BBSScreenInterface::ContactClick / ContactScreenInterface::AskQuestion | 0x0808b580 / 0x08094380 | Shared Contact entry and direct GiveMission agreement. |
| Agent::GiveMission | 0x08101cf0 | Append same mission, pay signed half/full advance by status, then grant links/codes. |
| MissionGenerator::MissionNotCompleted | 0x0812f380 | Retry body suffix, recipient, subject and send. |
| MissionGenerator::MissionCompleted | 0x0812f480 | Common reply, payment, ratings, consequence, then hidden links/sound. |
| MissionGenerator::IsMissionComplete_StealFile | 0x081323e0 | Exact ALL marker dispatch precedes attachment lookup. |
| MissionGenerator::IsMissionComplete_StealAllFiles | 0x08131cb0 | Delivery-bank scan, failure messages, partial payment and common completion. |
| Computer::SetCompanyName | 0x0810b4b0 | Raw company name at +0x54; strncpy zero-pads short names to 64 bytes. |
| Computer::SetName | 0x0810b400 | Display computer name is a separate field at +0x14. |
| ConsequenceGenerator::MissionCompleted_StealFile | 0x081226f0 | ALL news precedes Player/unconditional or NPC/30-percent investigation. |
| NewsGenerator::AllFilesStolen | 0x08142090 | Type 4 news, captured source/category/total and hack-count variants. |
| Computer::NumRecentHacks | 0x08109a90 | Returns the existing signed counter at +4 without summing periods. |
| News::SetData | 0x08106620 | A null metadata argument becomes a single-space string. |
| News::News / Date::Date | 0x08106a40 / 0x08121da0 | New news has the default year-1000 date sentinel. |
| CompanyUplink::CreateNews | 0x08103730 | Replaces that sentinel with world date and inserts at list start. |
| Mission::SetCompletion | 0x08104e80 | Five independent completion strings, each limited to 63 bytes. |
| MissionGenerator::Generate_StealAllFiles | 0x0813dc10 | Captures delivery address, count, size and category; creates the delivery server. |

The standalone query implements the predicate and numeric result only. Its
[authoring contract](../content/file-tools.md#all-file-theft-delivery-query)
separates immutable observations from rule policy. Body 49 now preserves the
optional captured objective. Deferred typed claims now compose retry/partial
notices, common rewards and the selected news/investigation consequence through
checked publication. Automatic/Contact admission now supports known typed
objectives; older unknown offers remain unsupported. [Default theft generation](#live-generation-selection-and-publication)
now composes the selected child through checked world publication. The existing
named-file rule stays independent.

## Native observations

Mission +0x184 identifies the source location. +0x1c4 is the exact ALL marker,
+0x204 the delivery computer, +0x244 raw count/total formatted as `%d %d`,
+0x284 the category and +0x2c4 current total payment. The predicate resolves the
source and delivery locations/computers with assertions. It scans the delivery
DataBank, not the current source bank, player bank or message attachment.

SCIENTIFIC and RESEARCH map to `rsrch`, CORPORATE to `corp`, CUSTOMER to `custmr`
and SOFTWARE to `softw`. Other categories abort natively. The case-sensitive
substring prefix is the first four raw bytes of the source company's name,
a hyphen and that suffix. It is not a computer display name or four Unicode
characters. With a shorter zero-padded company name, the first embedded NUL
terminates the effective prefix, so only the short company string is matched.
An empty company therefore matches every title. Matching does not require the
prefix at the beginning of the title.

Physical bank slots are visited in ascending order and holes skipped. A matching
file with nonzero encryption sets a flag regardless of its index or size and
cannot contribute. A decrypted match uses the last literal space, then
`sscanf(space, " %d.dat", &index)`. No space skips the row. The conversion return
is unchecked: any signed decimal prefix suffices even if the `.dat` literal or
remaining suffix differs. Assembly at 0x08131f09 immediately reads the stack
index at 0x08131f0e. The first decrypted occurrence of an index in `[0,count)`
contributes its signed size once. Even a zero-size copy marks the index seen;
later copies cannot replace it. Type, version and compression are not consulted.
The size addition at 0x08131f34 is signed-32 wrap.

A failed conversion retains the prior stack value. Following a successful
conversion this cannot add a new index: that value was already seen or was out
of range. Before any successful conversion, the value is uninitialized. Decimal
conversion overflow is also outside the recovered portable contract. Neither
case justifies inventing a successful index.

Zero accumulated size returns the encrypted-files message if the flag is set,
otherwise missing-files. Nonzero size below signed `total/2`, truncated toward
zero, returns insufficient-encrypted-data or insufficient-data. The shift/add
sequence at 0x08131fb7 proves the division. Equality with total completes without
changing payment. Every other value at or above half completes partially,
including over-delivery. There is no upper clamp at the original payment.

## Partial-payment arithmetic and output order

Assembly 0x08131fdb..0x0813201c loads signed payment, size and total with FILD,
divides size by total and multiplies by payment in x87 extended precision. There
is no intermediate binary32/binary64 store. FISTP uses an explicitly changed
control word to truncate toward zero. The signed result is divided by 100,
truncated toward zero, multiplied by 100, then raised to 100 if below 100.
With masked invalid conversion, integer indefinite is INT32_MIN; this includes
nonfinite or unrepresentable products, and the final minimum gives 100. The
standalone default handles total zero and out-of-range products before invoking
the bounded extended-math truncation helper, preserving that final result.

Partial completion changes the total payment field, sends the Player a notice
with subject `Your recent mission` and the reduced-payment body, then calls
MissionCompleted at 0x081320f3. This query returns the proposed payment and sends
nothing. The later caller must retain that notice before common completion and
must not confuse total payment with the remaining unpaid amount.

The common theft consequence returns immediately for named files. ALL publishes
AllFilesStolen news first, then calls Generate_TraceHacker unconditionally for
Player or after RandomNumber(100)<30 for another actor. This is the distinct
completed-mission gate, not breach-action eligibility or deduplication. News
uses type 4, source address as data1, a null SetData argument for data2 and captured total rounded by
signed `/10*10`. Hack counts 0/1, 2, 3 and all other values select ordinary,
second, third and repeated wording. SCIENTIFIC/CORPORATE/CUSTOMER/SOFTWARE have
category text. RESEARCH is accepted by the predicate but has no corresponding
category-news branch. Do not silently substitute SCIENTIFIC news. The native
metadata setter turns that null argument into a single-space string, not empty
text. The selected consequence below preserves the complete text/metadata.

## Deliberate adaptations and checks

The public query takes typed signed count/total/payment rather than parsing raw
mission bytes. Source and delivery availability are explicit outcomes instead of
native assertions. Unknown category and negative count are unsupported outcomes;
the latter avoids native unsigned allocation from a negative value. A sparse
seen table bounds memory by the 256-slot validated standalone bank, even with
INT32_MAX count. The valid bank's total capacity is 65536, so signed size overflow
is unreachable with current storage bounds. The Lua addition still retains the
native wrap operation.

A first failed index conversion or decimal overflow with positive count returns
indeterminate-index. With count zero no index can contribute, so these values
cannot affect the result. No address, title, company or provider payload is
logged. The query makes no committed trace claim and has no persistent effects.

[The synthetic check](../../tests/all_file_theft.py) independently scans byte
prefixes and uses rational binary80 rounding for each division/multiplication.
It covers sparse physical order, encrypted/zero-size duplicates, substring and
last-space parsing, signed/overflow/indeterminate indices, all categories,
short/empty/Unicode company bytes, half thresholds, exact/partial/over-delivery,
signed limits, masked-invalid results and binary64 disagreement vectors.
Selected replacements can change acceptance/payment without default fallback;
scoped hosts reject absent facts, holes, invalid indices and module-time calls.
Wrong signatures/results, duplicate/missing payment, budgets, heap, host-call
limits, cancellation and late failures preserve caller inputs. Repeated fresh
queries and tracing-off/on runs agree. These are synthetic rule checks, not
native runtime, live mail or UI parity.

## Saved objective mapping

Fresh exact-path recovery of Generate_StealAllFiles, IsMissionComplete_StealAllFiles
and Mission::SetCompletion retains the reference/revision above. The generator
passes source, ALL marker, delivery address, raw count/total and category as the
five SetCompletion arguments. That setter writes independent 64-byte slots at
+0x184, +0x1c4, +0x204, +0x244 and +0x284, each NUL-terminated with a 63-byte limit.
Generation narrows its source/delivery copies to 23 bytes and formats count/total
into an 8-byte buffer. Those generation limits do not redefine the completion
setter or the typed storage range. The claim predicate parses signed count/total
and reads category, current source company and the current delivery DataBank.
IsMissionComplete_StealAllFiles (`0x08131cb0`) resolves +0x184 and +0x204
independently via World::GetVLocation and VLocation::GetComputer. It derives
the file-name prefix from the source computer's company and scans the owning
computer's delivery bank. The 2026-11-26 recheck used Linux revision
`1792877132011:0c9fe5fc:3`. The deferred mail fixture uses separate source
and delivery modems and compares uninterrupted settlement with a fresh-process
reopen. Runtime v485 records the location-aware file claim bindings.

[AllFileTheftObjective](../../src/game/session_state.h) owns delivery address,
signed count/total and raw category. Source remains the mission target; payment
remains its generic payment. The body-49 codec stores this optional object on the
mission value shared by Player assignments, offers and NPC queues. Missing older
history stays unknown. Storage validates structure, byte bounds and canonical
host references, not category/count gameplay eligibility. It does not capture a
company-name prefix, file-bank copy, attachment, formatted text or parsed retail
save blob. Computer/bank availability remains a later observation.

This C++ storage mechanism has no new Lua provider/host or catalog IDs.
Complete-world equality includes every field. Known typed automatic/Contact
admission and deferred claims now compose the selected delivery query and
news/investigation transaction described below. Older offers without captured
objectives remain unsupported. Storage decoding itself does not run those rules
or add an opening execution path.

Codec tests retain three mission owners, signed extremes, empty/unknown categories,
unknown objectives, exact encoding and delivery-query results after restore.
Independent wire tests reject mixed/malformed/narrowing shapes and the body-48
boundary. Fresh-process slot checks retain all owners after provider reselection;
a replacement that errors at module load proves inspection/resaving do not run
the rule. Read-only bytes/mtimes and time/RNG stay unchanged, invalid newer slots
do not fall back. These tests
do not establish generation, mail, news, investigation or native runtime parity.

## News and investigation consequence

Fresh exact-path recovery retains the identity/revision above. AllFilesStolen
allocates four streams for headline, incident paragraph, category paragraph and
response. Assembly 0x08142268..0x081422d5 proves the body order is incident,
`\n\n`, category, `\n\n`, response. There is no final newline beyond the
separators when category text is absent. SCIENTIFIC alone has a newline between
the three-year research sentence and Around. RESEARCH and unrecognized category
strings leave headline/category/response empty while keeping the incident text.
The four headline strings and all paragraphs are retained in two English catalog
messages with named company/category/occurrence/size arguments. Native typos,
capitalization, repeated spaces and signed numeric text remain unchanged.

NumRecentHacks reads only the existing counter at computer +4; this consequence
never increments it. AllFilesStolen performs no random draw. SetData writes type 4
and source address and replaces its null second argument with `" "`. News starts
with Date's year-1000 sentinel. CreateNews stamps world time for that sentinel and
uses PutDataAtStart, without sorting existing dates. The caller then reaches
Generate_TraceHacker for Player or after the scaled NPC R(100) draw is below 30.
News survives a failed NPC chance. A missing source fails before that draw.
The first attached trace link is resolved later and may differ from the news
source in the captured mission target.

mission-generation-v14 extends the existing selected file_completed command,
not its export signatures. C++ supplies the immutable captured fields, current
source company/counter, bounded news/trace setters and portable RNG. Lua selects
wording arguments, signed size rounding, news declaration and the existing chance/
factory path. The semantic theft-news host stamps canonical metadata/date; it
cannot write arbitrary world fields. News, account/code, offer and RNG stay in one
private candidate. News is adopted at command success; no exposed read observes
it during factory execution. This adaptation supports the standalone checked
parent transaction without changing native draw or list order.

Default vectors check every category/count branch, signed rounding extremes,
empty text/separators, exact metadata/date, prior order and unchanged counters.
A deletion-completion control proves news adds no factory/RNG/grant/offer changes,
including distinct source/first-link targets and both Player/NPC paths. Existing
independent trace-factory vectors remain separate checks. Replacement tests cover
custom text/decline, omitted news/source reads, module/host scope, bad or duplicate
arguments, catalogs, budgets, late failure after complete factory staging and
cancellation. Save round trips retain prepared news/offers/accounts without replay;
tracing off/on agrees. These are private consequence checks, not live theft mail,
admission, generation, news UI or native runtime parity.

## Deferred mail publication

Fresh recovery at the same pinned identity/revision confirms
IsMissionComplete_StealFile dispatches exact ALL before reading message data.
IsMissionComplete_StealAllFiles sends one of the four exact retry bodies through
MissionNotCompleted, which appends the common automated-response suffix. A
partial success first mutates mission payment, then sends Your recent mission
with the adjusted amount, before entering MissionCompleted. This preliminary
notice has no automated-response suffix and always targets Player, independently
of the incoming attachment.

MissionCompleted sends the ordinary completion reply, transfers full or signed
truncated-half payment for statuses 0/1 and skips payment otherwise. It changes
Uplink then Neuromancer ratings, invokes the consequence dispatcher for Player,
and only afterward hides targetable attached locations and plays success audio.
The recovered theft consequence prepares news before its tracing factory.

world-mail-v12 maps this mixed caller to selected Lua mail policy plus C++
mechanisms. Lua checks contact/body/claim matching, invokes the selected delivery
query, chooses retry/partial text and passes an adjusted payment into the existing
award function. C++ supplies a lazy delivery-time source and caches one query per
mission identity in that invocation. Its immutable assignment keeps the original
payment until removal; the adjusted local value drives both notice and reward.
This replaces the native intermediate mutation without duplicating its formula
or adding persistent state. Captured news total remains the original objective.

SessionMail applies the mail candidate and removes the assignment/submission
inside an owned world, then composes the selected theft consequence. As with ALL
deletion, hidden-link values are already staged at this point. The consequence
has no display-state host, so this private ordering does not change its native
default inputs. SessionSecurity adopts the complete world only after preflight;
the existing C++ caller reports successful completion for presentation/audio.
No intermediate mail, money, log, news, credential or offer becomes live. This is
a standalone atomic-publication adaptation, not native transactional storage.

The live synthetic journey checks exact retry keys and partial-notice text/order,
full/partial amounts under all three payment statuses, per-invocation query caching,
selected acceptance/payment and consequence decline, late provider failure, caught child-query failure,
unknown objective/history, stale delivery evidence and unchanged borrowed state.
Fresh processes compare exact complete-world records and preserve saved bytes and
mtimes. Tracing off/on agrees; committed news/investigation messages occur only
after adoption. The admission boundary is described below. These checks do not
establish default ALL generation, NPC completion, news UI, actual input/audio behavior or
native runtime parity. The [mail contract](../content/mail.md#all-theft-completion-mail)
and [focused journey](../../tests/all_theft_completion.py) own the implemented boundary.

## Automatic and Contact admission

Fresh exact-program recovery at the pinned identity/revision confirms the ALL
marker and theft delivery fields are not examined by either board action.
AcceptClick checks automatic rating -1, the type-6 PLAYER exclusion and current
Uplink rank against automatic rating, then calls GiveMission and removes the
same offer. ContactClick separately checks its configured page, minimum viewing
rank and type-6 PLAYER exclusion before opening Contact. AskQuestion's agreement
branch calls GiveMission and removes the offer without rerunning automatic rank
or Contact-only gates. Existing Convictions/negotiation recovery remains in
[ordinary mission evidence](ordinary-missions.md#ms7a3-contact-eligibility-and-negotiation).

GiveMission appends the same mission first, then requests a signed truncated-half
advance for status 1 or full advance for status 2. It next grants attached links
in order and credentials from the mission's code tree. It does not parse a file
name, require an attachment, change the captured theft objective or run a
completion consequence. There is no additional ALL-specific RNG or eligibility.

The standalone now passes validated type-1 ALL offers with a known
AllFileTheftObjective through the existing selected missions.board and
missions.contact rules and shared assignMissionOffer mechanism. C++ still rejects
older ALL theft offers whose destination/count/total/category were never captured.
That is an explicit unknown-history adaptation, not a native ALL rejection.
The selected rules retain rank, Contact, criminal facts and upfront policy; no
rule, VM host, catalog or record field is added here. Existing integrity bounds,
full-world stale checks, credential/link publication and failure rollback apply.

The focused board/Contact checks retain default/custom policy, native signed
advances and unknown-objective rejection. The paid theft journey now starts both
automatic Accept and Contact-only negotiation, grants the captured code/links,
rejects changed typed objectives, and prevents repeated advance publication.
A 1001-credit half-upfront job advances 500. Full completion pays another 500;
the Contact partial-delivery case adjusts the total to 600 and pays another 300.
A separate selected-board replacement advances 17 and still pays the captured
500 on full completion, explicitly testing custom policy without default fallback.
These independent assertions preserve native rounding rather than compensating
for the odd credit or applying the original remaining half after a reduction.
Both admission journeys disconnect through the session operation before saving,
matching the existing restore contract that retires active connections.
Fresh-process continuation compares complete world records with uninterrupted
execution; tracing off/on agrees and saved bytes/mtimes stay fixed during restore.
Default ALL generation, NPC completion, physical-input/audio behavior and native
runtime parity remain unverified by these synthetic checks.

## Selected generation candidates

Fresh read-only recovery on the pinned program and revision above follows
Generate_StealAllFiles 0x0813dc10 through GeneratePassword 0x0813fd80,
FindValidPlacement 0x08111b80, PutData(Data*) 0x08112540,
PutData(Data*,int) 0x081124a0 and RandomizeDataPlacement 0x08112720.
Disassembly of the caller resolves stores, truncation and call order; no native
executable was run or database changed. The [empty-server factory](file-servers.md)
retains its separate native contract.

The caller truncates normal(5,2), clamps to 5, then adds 1 for type 4 or 2 for
type 64. It stores normal(difficulty*1500, float(difficulty*1500 * double(0.3)))
to binary32 before truncating and rounding payment down toward zero to hundreds.
The 0.3 constant at 0x081b8988 is binary64 333333333333d33f. R(2) acceptance
precedes GenerateEmptyFileServer. The call at 0x0813dd32 enters GeneratePassword,
which samples the wordlist's allocated 100-slot blocks and retries vacant slots.
Four R(26) calls form temp plus letters in reverse draw order. A security-3 record
and UserID code are then created.

R(4)+1 selects SCIENTIFIC/rsrch, CORPORATE/corp, CUSTOMER/custmr or SOFTWARE/softw.
The last suffix bytes at 0x081b83a6 are 736f66747700. Count is truncated
normal(10,5); encryption is truncated normal(difficulty,difficulty), capped at 7.
For each zero-based file index, the first four raw company bytes prefix
`-%s %d.dat`. Size is another directly truncated normal(10,5), without an
intermediate binary32 store. Type is 1, compression 0, version 1 and software 0.
While first-free placement fails, victim capacity grows by exactly this file's
size, potentially repeatedly for fragmented memory. PutData inserts at the first
unused file-array index, otherwise appends, without an index RNG draw.

Unless the player is connected to the victim address, RandomizeDataPlacement
collects live files, makes two R(live_count) draws per live entry and swaps them,
then rebuilds packed file/memory arrays. Neither insertion nor final repacking
adds RNG. Existing data participates in the shuffle. Delivery capacity grows to
the generated total only when smaller. Offer construction consumes R(96)/R(60)
for both running and initial worlds; only the initial offer uses that backdate.
It retains native category texts, LAN hint for type 64, total rounded to tens in
the storage hint, payment*double(1.1) negotiation limit, source-first links and
the delivery code. The Contact money reason is "There will be a lot of data to copy".

<a id="scaled-all-theft-draws"></a>

Read-only Linux revision `1792877132011:0c9fe5fc:4` confirms that each
bounded draw above reaches `RandomNumber(int)` at `0x08143e80`, including the
draws inside GeneratePassword and RandomizeDataPlacement. The default ALL theft
provider applies the [Linux bounded conversion](session-start-date.md#bounded-draw-arithmetic-across-builds)
to portable 31-bit draws and passes the resulting RNG state through child
creation and save. The delivery-server factory has its own draw contract.

The selected [generation contract](../content/mission-generation.md#all-theft-generation-candidates)
now composes this whole caller as a private world candidate. Lua owns these rules;
C++ scopes captured reads, child activation/RNG composition, account and file-bank
mechanisms, recipes and complete result validation. It shares the existing
numeric/password helpers rather than creating another active default rule.
Selected child failures retain their typed reason through the outer host bridge.
Candidate preparation publishes no tracing success or live authority.

Independent rational/binary32 vectors cover difficulty/type increments, payment,
vacant wordlist retries, password/temp-name order, four categories, file count,
encryption and size, fragmented placement/growth, preserved file IDs,
shuffle/no-shuffle, delivery reuse/growth,
both dates and resulting portable RNG. Custom output and error/budget/heap/child/
cancellation cases cover the extension separately. Successful candidates survive
generic save/load and their decrypted files satisfy the selected completion query;
tracing off/on agrees. Existing generation and delivery-factory checks cover the
shared Lua helpers. These checks do not prove default target selection, checked
live host publication, full paid UI journeys, audio,
physical input or native runtime parity. Portable RNG and explicit failure for
unsupported raw bytes/collisions remain deliberate adaptations. The later
[dedicated interface](file-servers.md#live-dedicated-file-servers)
now captures/saves C++ layouts and checks UserID, direct page/log publication,
transfers and restoration. The later [parent integration](#live-generation-selection-and-publication)
now supplies default selection and checked publication for supported worlds.

## Live generation selection and publication

Fresh read-only decompilation on the same pinned identity/revision follows
MissionGenerator::Generate_StealFile 0x0813ed20 and
WorldGenerator::GetRandomComputer 0x0815a0d0. StealFile first draws R(2). Zero
uses GetRandomLowSecurityComputer(2); one uses GetRandomComputer(0x46). Both
compare the chosen raw computer company with the employer and return null on a
match, without retrying or invoking a file-generation child.

GetRandomComputer traverses the converted computer index, retaining entries with
nonzero type-mask intersection, targetable/running flags and non-Government raw
ownership. It then draws once from that filtered pool. There is no external-open,
Proxy, Firewall or trace-action gate on this branch. If the pool is empty, native
GetRandomCompany and GenerateComputer create a new target. The standalone now
composes that birth before the employer check, retaining it even when the check
rejects the job. Ordered captured indices retain the existing standalone world-order contract;
this does not infer native tree order by sorting names or addresses.

### Empty-pool native target birth

Fresh read-only recovery at the same identity/revision follows GenerateComputer
0x0815a050 into GenerateInternalServicesMachine 0x08159230. GenerateComputer tests
type bits in ascending order; mask 0x46 therefore chooses type 2 without a kind
draw. The empty-pool branch calls GetRandomCompany and returns the factory result
directly, without an additional one-element target draw. Creation precedes the
caller's same-employer rejection, so that rejection does not undo native birth.

The internal factory never looks up/reuses an existing computer name. It composes
`company + " Internal Services Machine"` through NameGenerator 0x0813f8e0, creates
a location, then constructs/registers a type-2 computer. Location flags start
listed/displayed/uncoloured; only Government makes the computer untargetable.
Trace speed truncates extended normal(15,1.5). Company sizes greater than 1/8/10
add Monitor/Proxy/Firewall in that order, with level clamp((size-threshold)/3,1,5).
Trace action is 3 below size 5, 5 below 12, otherwise 9. UserID difficulty truncates
extended normal(45,6.75), and the ordinary menu/file/log/admin screens follow.

Bank capacity truncates extended normal(100,40), then file count truncates
normal(10,5). Each file draws kind R(2)+1, size trunc(normal(6,6)), encryption
flag R(2), compression flag R(2), then the company-byte-prefix name's R(99999).
The conditional compression R(5) precedes the conditional encryption R(5).
Data has version 1 and software 0. Disassembly 0x08159a26..0x08159bfd proves direct
truncation and argument/draw order. PutData 0x08112540 tries first-free placement;
this caller ignores failure and does not enlarge the bank.

Next, R(10) chooses the log count. Each GetRandomLocation 0x08154e50 selects from
the converted VLocation index, including the newly created location. The log uses
world date, chosen source, owner `" "`, type 1, suspicious 0 and data1
`"Accessed File"`; data2/3 stay null. LogBank::AddLog 0x0811b7b0 retains an
independent original. The final admin record draws GeneratePassword and stores
security 1. The empty delivery-server factory omits these files/logs/password
draws and cannot substitute for this target factory.

The selected world.internal-services factory returns this complete private
birth with its files, logs, account and shared RNG. The live empty-pool caller
composes it before checking employer ownership. Native BTree insertion
0x08172aa0 accepts equal keys on the left; the factory does not resolve raw-name
collisions. Standalone unique-name integrity remains a separate boundary on that
path. [Delivery visibility](file-servers.md#native-behavior) uses the same verified
location flags, independently of the target-factory work.

Read-only reinspection on 2026-11-19 retains revision 1792877132011:770c9b27:4,
unsaved false, for the same exact Linux reference. Data::SetDetails 0x08111960
stores its signed fields unchanged, including size zero. GenerateDataName
0x0813fae0 consumes R(99999), then uses the company's first three raw bytes and
data/prog suffix. An embedded zero terminates the effective name for a short
zero-padded company. GetRandomLocation 0x08154e50 draws from the converted index
after the new location exists. GeneratePassword 0x0813fd80 draws a slot from the
existing word array, retrying holes. The selected factory uses the same vacant
slot retries for the admin password. Log sources follow
[address-tree order](ordinary-missions.md#constructor-log-source-order).

[prepareInternalServices](../../src/game/company_world.h) activates the same
selected API for defaults and replacements. Lua shares normal/location helpers
with company initialization and the empty-server factory, but requests the
internal constructor's complete files/logs/admin sequence. C++ restricts writes
to one new captured-company type-2 computer and validates its catalog authority,
files, paired logs, records, references and RNG as one private candidate. Raw
log data1 resolves the existing access-log.file-access English catalog caption;
data2/3 remain null. Other game domains stay unchanged. No UI/Lua flow or new
saved field is introduced. The [canonical contract](../content/world.md#selected-internal-services-creation)
defines the new feature, hosts and execution identity.

[Independent checks](../../tests/internal_services_factory.py) use rational
binary32/binary80 arithmetic and synthetic sources for security thresholds,
blocked/land placement, raw-name edges, file memory/identity, failed insertion,
log sources/originals, password and final RNG. Custom providers separately cover
owned fields/text, alternate resource paths, write-scope rejection, late errors
and limits. Codec continuation and fresh-process inspection under an erroring
replacement retain the saved result without executing creation. These checks
cover the private constructor. Live composition is checked separately below.
Neither establishes a paid UI journey, native index traversal/libc seed
equivalence, physical input/audio or native gameplay parity.

### Live empty-pool composition

Read-only recovery on 2026-11-19 at the same identity and revision follows
WorldGenerator::GetRandomCompany 0x08154c80 and PlotGenerator::IsPlotCompany
0x08144680. Company selection repeatedly draws from the full converted company
index until type is nonzero and the raw name is outside Player, Government,
Uplink, Sample Company, ARC, Arunmor and Darwin Research Associates. Rejected
companies still consume draws. GetRandomComputer returns the new machine
directly; Generate_StealFile then compares its raw owner with the employer.

The default missions.generate v16 rule now requests the selected Internal
Services constructor at that point. Lua owns company eligibility, rejection
sampling and employer comparison. C++ passes the current private candidate and
RNG into prepareInternalServices, then imports its hosts, company world and RNG
without replacing the parent's board object. No extra target draw occurs after
construction. Same-employer rejection retains the birth and consumes no offer ID.
Later attempts refresh their captured target pools after computer counts change,
so ordinary low-security selection can observe the newborn. A separate selected
ALL-theft child composes source-file changes and delivery creation when an offer
is produced. All fields publish through the existing checked world transaction.
The [current API](../content/mission-generation.md#live-all-theft-generation) defines the
new host and retains the v15 provider contract without that host.

[Caller checks](../../tests/all_theft_birth.py) compose the independent constructor
and ALL-theft models. Fifteen scenarios cover native default draws and file/log
metadata, full-array company rejection, same-employer birth without an offer,
later low-security visibility, selected custom construction, current account/file
authority, stale publication, name collisions, source/delivery capacity, late
child/parent/cadence failures, instruction limits and v15 host denial. Preparation
and failure preserve live state and disk bytes; publication preserves borrowed
file-bank owners. Saved results reopen in a fresh process under erroring parent,
constructor and theft replacements without replay. These are synthetic macOS
checks. Paid UI journeys, native tree traversal/libc RNG equivalence, physical
input/audio and native gameplay parity remain unproven.

### Captured-pool standalone publication

The standalone default now makes that family/target choice and invokes
missions.generate's new all_theft host. The selected child returns files,
delivery birth/reuse/layout, temporary account/code, typed offer and RNG at the
same point in the parent's sequence. C++ imports only those owned domains,
retaining the board object and the child's recipe authority. Typed nested failures
survive the Lua host boundary and retire the parent without a default retry.
Lua owns eligibility and cadence. C++ owns source readers, validation and the
existing checked world publisher. Atomic publication is a deliberate standalone
mechanism, not a claim that native generation itself is transactional.

The local default-world journey exposed a separate storage limit. Its normal
population had 252 physical hosts before ordinary offers, and the fifth delivery
birth failed when the world reached 256. This is a standalone observation, not a
native count limit. Read-only recovery of World::CreateComputer(Computer*)
0x08170b00 and World::CreateComputer(char*,char*,char*) 0x08170c80 shows insertion
into the computer tree followed by existing VLocation binding/assertion, with no
256-count guard in either entry point. This does not prove every native tree or
save path is unbounded.

The C++ storage/publication adaptation now uses one 512-host/computer bound.
Body 53 permits those larger arrays; bodies through 52 retain their 256-entry
wire limit. Companies, people, routes, codes and financial banks keep their
independent limits. Generation and legal events share checked append publication,
retaining existing borrowed file-bank owners and preparing new security descriptions
and authentication facts before adoption. [Capacity checks](../content/sessions.md#saved-world-capacity)
cover current/older wire limits, read-only inspection, save continuation and the
changed mechanism consumers. This capacity is not a Lua gameplay rule or a claim
of native numeric parity.

Opening uses the supplied source or retained reader without populating unrelated
unknown domains solely to make generation resources available. Restoring captured
worlds skips initial generation, even under a changed failing parent. Recurring
attempts use SessionSecurity's existing queue and predecessor-date cadence; they
add no second clock. A failed parent, child, resource or successor cadence drops
all prepared fields. Stale publication and source file-bank owner preservation
use the same world transaction as ordinary generation.

The parent oracle now composes the independent rational/binary32 child oracle
with initial/live/sparse file work, storage and RNG. The private child's 71 vectors
remain separate. [Live checks](../../tests/all_theft_dispatch.py) cover default
opening and dispatch, protected/type-mask targets, selected custom children,
no-job draw order, typed child failure, late parent/cadence failure, stale work,
logging equality and fresh-process recurrence. The [canonical API](../content/mission-generation.md#live-all-theft-generation)
defines the extension and deliberate limits. Empty-pool fallback has its own
[caller checks](#live-empty-pool-composition). The paid journeys below exercise
source and delivery access, the file tools and the deferred claim.

## Paid Desktop continuation

Read-only reinspection on 2026-11-19 of Agent::GiveMission 0x08101cf0,
Generate_StealAllFiles 0x0813dc10 and IsMissionComplete_StealAllFiles 0x08131cb0
retains the exact reference and revision above. GiveMission appends the same
mission and grants its links/codes. The standalone retains these through its
typed assignment. Completion scans the current delivery bank,
excludes encrypted matches and enters the common reward path after the native
size threshold. The existing copy, decryption and mail owners implement these
steps; this acceptance adds no Lua/UI interface or second completion rule.

[The Desktop journey](../../tests/all_theft_journey.py) starts with captured rank
6, installed tools, two ordinary companies, one current financial account and
80 discovered relay computers. This fixture isolates ordinary ALL theft from
onboarding, purchases, other mission families and caught outcomes. Its captured
NPC-uptake phase stays beyond these generation boundaries, so restored opening
retains the same isolated schedule. A scheduled
default attempt selects either an existing target or a new Internal Services
machine after the captured target pool is made empty. Independent constructor
and theft models select bounded native seeds and check payment and resulting RNG.
The custom child draws the native count and encryption values before replacing
them with two files at encryption level 1. It sets payment to 777 credits through
the same selected API; its shorter file loop deliberately consumes fewer draws.

The journey opens the board, accepts the actual offer and reads its assigned
brief. A claim before delivery retains the assignment without payment or news.
It then uses the existing long-bounce controls, Password Breaker, File Copier,
Decrypter, dedicated delivery UserID/files page and local File Deleter to transfer
every generated file. Source-file scrolling, local capacity, encryption metadata
and delivery authority are checked. The --protected check uses the same selected
birth with company size 12, producing native Monitor/Proxy/Firewall systems and
trace action 9. A real file-row click first shows the native Firewall refusal
without consuming the File Copier selection or changing source Data. Installed
Firewall Disable then runs its 40/80 stages through the real Go/Close controls.
Only the Firewall enabled flag changes; Proxy remains enabled and no bypass is
invented. Copying then uses the same file row and canonical permission query.
Later source reconnects retain the disabled Firewall while tracing remains live.
The journey saves after delivery, before claiming the reward. The captured start
uses contiguous software placement so the selected files fit its existing
gateway capacity.

Both uninterrupted and fresh-process continuations inspect the saved brief and
delivery bank, send the claim through Mission Reply and publish exactly one
payment, difficulty score, theft news item and Player investigation offer. Finance,
status and completion-mail controls display the accepted values. Complete encoded
state, RNG and schedules agree after payment and two further generation
boundaries. The restarted run leaves profile bytes and mtimes unchanged. The
normal session clock runs during gameplay and due dispatch; presentation-only
inspection holds the test clock fixed to compare both continuations.

These are local macOS checks with synthetic resources, captured rank and tools,
and generated SDL events. LAN navigation and physical input remain open.

### Paid mainframe ALL theft

Read-only recovery in the pinned Linux x86 program at revision
`1792877132011:57ded7a6:3` confirms `Generate_StealAllFiles` at `0x0813dc10`
captures the delivery site and temporary UserID code and applies the
TYPE 4 difficulty bonus. `IsMissionComplete_StealAllFiles` at `0x08131cb0`
checks the live delivery bank. The source's [private route and File Server
permission](ordinary-missions.md#central-mainframe-access) are shared with
[mainframe deletion](file-deleter.md#paid-mainframe-all-deletion).

The [mainframe journey](../../tests/all_theft_journey.py) exercises the selected
constructor and ordinary offer draw, with the captured mainframe as the only
eligible source. The fixture starts with a known company relay, a satisfied voice
challenge and a 128-slot gateway. The Player earns the password and parent grant,
disables Firewall, and copies the generated set in one session with Proxy still
enabled. The default run uses the Memory scroll controls for copies beyond the
first page. The source bank retains its background and mission files.

The Player decrypts the local copies, opens the delivery bank with the assigned
code, uploads the complete set and clears the local copies. Default and
replacement runs save before replying, then verify the reward, theft news,
Player investigation and two more generation boundaries. Fresh processes agree
with the uninterrupted world and leave their input saves intact. The test holds
the game clock during file and authentication work and advances it for claims
and the recurring scheduler.

### Paid generated LAN ALL theft

The same pinned reference at revision `1792877132011:57ded7a6:3` confirms
`Generate_StealFile` at `0x0813ed20` includes TYPE 0x40 through mask 0x46.
`Generate_StealAllFiles` at `0x0813dc10` adds two to difficulty for that type
and identifies the LAN in the public brief. `IsMissionComplete_StealAllFiles`
at `0x08131cb0` uses the same delivery-bank query. Source authority follows the
[LAN main-server route](ordinary-missions.md#lan-main-server), with private files
behind the parent grant.

`all-theft-lan-journey-contract` uses an original generated level-zero topology
with one eligible source at rank 7. It compares the offer payment and RNG with
the independent fixture, then uses Desktop acceptance, LAN Scan, LAN Probe,
the password child and parent grant to collect the actual files. An upgraded
gateway can transfer the bounded batch while pursuit runs on the UI clock.
The fixture starts with a satisfied voice challenge. The
[LAN access check](ordinary-missions.md#lan-main-server) covers voice playback.
The Player decrypts and delivers the files with the issued UserID code. Both
rulesets save before claiming payment. A fresh process compares the paid state,
theft news, the Player investigation and two further generation boundaries.
The [paid LAN deletion journey](file-deleter.md#paid-generated-lan-all-deletion)
uses the same level-zero route.
