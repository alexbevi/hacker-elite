# Password administration

Read-only recovery uses `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, image base 0x08048000 and SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The responding project contains that exact open program; metadata and the source
executable hash match. Analysis is complete with 6710 functions and revision
1792877132011:770c9b27:4, without unsaved changes. Manager doctor still reports
its basename/path mismatch despite the exact-path MCP response. No analysis or
native state was mutated. These are control-flow findings, not native execution.

## InterNIC entry

WorldGenerator::GenerateInterNIC at 0x0815cb20 creates welcome 0, public menu 1,
search 2, PasswordScreen 3, administration menu 4 and computer Logs 5. Public
Admin requires security 10 and leads to 3. PasswordScreen uses title InterNIC,
subtitle Password authorisation required, GeneratePassword's secret, difficulty
70 and next page 4. No admin RecordBank account is created. Menu 4 contains
Access Logs/5 and Exit/1, both at security 10. Logs 5 returns to 4.

NameGenerator::GeneratePassword at 0x0813fd80 chooses an index from the world's
password DArray, retrying invalid slots, and returns that existing word. It does
not use GenerateComplexPassword's additional selection/mutation draws. The selected
standalone initializer preserves this distinction; its preparation order is
defined separately from native full-world generation.

World constructors at `0x08171c30` and `0x081715f0` load `data/wordlist.txt`
with `fscanf("%s\n")` and retain the final word. They set the password array's
growth step to 100. `World::CreatePassword` `0x08170990` copies each word into
the first vacant slot via `DArray::PutData` `0x0804f420`. The array starts at
size zero and grows only when full. `DArray::Size` `0x08050a00` returns the
allocated extent, so `GeneratePassword` retries draws that land beyond the
populated words.

`GenerateComplexPassword` `0x0813fe10` checks and discards one selected word,
copies another truncated to eight bytes, then draws R(5) and that many
R(8)/R(26) index/letter pairs. Writes beyond an earlier NUL remain invisible.
The standalone rule rejects a discarded word longer than eight bytes.

### Scaled credential draws

In the pinned Linux program, `GeneratePassword` at `0x0813fd80` and
`GenerateComplexPassword` at `0x0813fe10` call
`NumberGenerator::RandomNumber(int)` at `0x08143e80` for each slot,
mutation count, byte offset and letter. `GenerateEasyPassword` at
`0x0813fa60` makes one bound-5 draw. The game uses the same word selector
in Agent Directory script 71 at `0x0805df90` and the complex generator
in `Computer::ChangeSecurityCodes` at `0x0810ac40`.

The default company, population, financial, initialized-computer,
criminal, security reset and Agent Directory providers apply the
[Linux bounded conversion](session-start-date.md#bounded-draw-arithmetic-across-builds)
on the portable stream. They retry vacant slots before accepting a word.
Complex credentials keep the separate discarded-word check and
the eight-byte buffer. Existing credentials are restored from the save
until the applicable reset or other game rule writes a new one.

### Fixed-service challenge draw order

On the pinned Linux x86 program at revision `1792877132011:57ded7a6:3`,
`WorldGenerator::GenerateSpecifics` at `0x081625e0` calls InterNIC after the
record databases and before `GenerateCompanyUplink` at `0x081622c0`.
`GenerateInterNIC` at `0x0815cb20` draws one `NameGenerator::GeneratePassword`
word at `0x0813fd80` for its difficulty-70 password page. Uplink's Internal
Services factory at `0x0815f5e0` draws a complex administrator password before
the company initializer reaches its public bank. `GeneratePublicBankServer`
at `0x08157500` draws a separate `GenerateComplexPassword` value at
`0x0813fe10` for the difficulty-300 administration child.

The selected services phase captures those challenges in that order before
ordinary companies. The fixed-service initializer and missing-challenge
rule use the allocated extent and retry vacant slots for each word selection.
Independent vectors check simple and complex credentials, later locations,
the bank cursor and final RNG with a partial block, plus selected replacement
and known challenge preservation across encoding and reopening. [Ordered fixed sites](initialized-computers.md#remaining-fixed-site-births)
draw positions at each service before its local credentials.
[Opening contract](../content/world.md#fixed-services-during-session-opening).

The same `GeneratePublicBankServer` path constructs each generated bank
after its owning company is complete. It generates a location, calls
`BankComputer::BankComputer` `0x081096f0` to seed the account cursor, then
stores one complex password in administration page 13 at difficulty 300.
The parent also has voice and a difficulty-300 cypher. Full standalone
opening now calls the selected public-bank factory for these banks.
The opening check verifies the factory's password and parent before
registration. A later challenge preparation receives the same RNG and
has no password resource to read. [Financial opening](../content/financial-world.md#financial-session-opening).

### Company and LAN password draws

In the same Linux x86 program, `GenerateInternalServicesMachine` `0x08159230`
calls the simple word selector. `GenerateCentralMainframe` `0x081587f0`,
`GeneratePublicBankServer` `0x08157500`, `GenerateLAN` `0x0812d5c0` and
`LoadLAN` `0x0812da90` call the complex generator. The terminal, modem and
authentication constructors select the easy, simple or complex generator
according to the node's security. The selected company factories share the
100-slot wordlist retry rule for the simple and complex paths.

The company vector compares successive births and their final RNG. The
Internal Services, mainframe and LAN constructor checks also compare
credentials and RNG with an independent model of the vacant-slot draws.

The macOS 1.6.9 complex generator at `0x1001154a0`, saved revision
`1792887617858:2b0e7620:3`, calls its word selector at `0x1001153e0` once and
then calls `RandomNumber(5)`. This differs from the pinned Linux generator's
separate length-check selection. The [opening comparison](session-start-date.md#comparing-the-standalone-opening)
reaches this difference in Government's central mainframe.

### Record database password draws

In the same Linux x86 program, `GenerateInternationalAcademicDatabase`
`0x0815cf60` and `GenerateInternationalSocialSecurityDatabase` `0x0815dbe0`
each call `GeneratePassword` for admin, readwrite and readonly in that order.
`GenerateGlobalCriminalDatabase` `0x0815e470` calls `GenerateComplexPassword`
for admin and readwrite, then `GeneratePassword` for readonly. Each simple and
complex word selection uses the same array extent and vacant-slot check. The
population, social-security-world and criminal-world vectors compare the
account records, subsequent record generation and final RNG.

## Password screen mechanism

PasswordScreen::PasswordScreen at 0x08111180 initializes next page -1, difficulty
1 and an empty 64-byte password buffer. SetPassword at 0x08111050 accepts fewer
than 64 bytes and terminates the copied buffer. SetDifficulty at 0x08110d20 copies
a signed int without restricting its value. Save/Load at 0x08110e20/0x08110ec0
persist next page, password and difficulty. This is independent of UserID's
account records and login difficulty. Standalone persistence stores logical facts,
not native object layout, menu cursors or UI callbacks.

PasswordScreenInterface::Create at 0x080a9420 creates title 150,120,350,25,
subtitle 150,140,350,20, passwordscreen.tif panel 168,185,220,110 and editable
password field 206,251,145,14. Clicking the field targets a selected program;
PasswordClick at 0x080a9bb0 passes the actual PasswordScreen and field identity.
There is no UserID name field or Proceed/Back control. ReturnKeyPressed at
0x080a92b0 returns zero. CodeButtonDraw at 0x080a9990 masks bytes with asterisks,
uses PasswordBoxBackground/DefaultText and draws the border on press/highlight.

Create shows a remembered access-code row when one exists. AccessCodeClick at
0x080a9d30 extracts text between the first two apostrophes and schedules the
existing caption change. A zero-length target has a zero caption rate in
EclRegisterAnimation at 0x08178450; EclUpdateAllAnimations at 0x08178a20 skips
caption replacement at that rate. Clicking an empty quoted code therefore
retains the existing caption. Update at 0x080a98e0 checks connection and exact password
caption equality on each update. A match plays login.wav and calls NextPage.
NextPage at 0x080a9780 sets Admin/1, creates the password-accepted access log and
runs the configured next page. It makes no UserID account lookup. Remove at
0x080a93c0 retires the screen's title, panel, field and remembered-code controls.

NextPage calls AccessLog::SetProperties at 0x0811aef0 with the world date,
Connection::GetGhost, PLAYER, 0 and 1. Following the setter proves its fourth
argument is suspicion and its fifth is TYPE: the entry is type 1, suspicion 0.
GetGhost at 0x0811fa80 returns connection element Size()-2, the preceding hop.
SetData1 at 0x0811add0 copies Password authentication accepted; data2/data3 stay
null. LogBank::AddLog at 0x0811b7b0 appends at the physical extent and creates an
independent original copy through AccessLog::SetProperties(AccessLog*) at
0x0811b000, which copies all properties and three data fields. No entered password
is passed into this log.

The raw password and entered caption must stay out of diagnostics.

PasswordBreaker::SetTarget at 0x080d6810 distinguishes PasswordScreen object ID
0x20 from UserID ID 0x25. PasswordScreen uses its raw difficulty and secret, with
no account security modifier or fallback name. UserID retains its separate
record lookup and security multiplier. Both share variance, character work and
Monitor-triggered trace admission. Tick at 0x080d64e0 fills the original field
on completion, remembers the password-only access-code protocol and retires the
task. PasswordScreen Update subsequently authenticates; tool completion does
not itself grant access. The existing UserID-only target contract cannot be
reused by inventing an admin record or multiplying this difficulty by security 1.

The PasswordScreen branch also clears any retained UserID name when retargeting.
It copies the signed difficulty directly, then uses the common variance setup,
with -1 retaining its special threshold. A separate raw target entry is required;
passing a synthetic account security level would reuse the wrong native branch.
Tick's outer guard requires secret length greater than zero and positive work.
A zero-length secret therefore performs no work, completion, code grant or task
removal through Tick. PasswordScreen's independent exact-caption acceptance still
handles an empty caption matching a known empty secret.

On nonempty completion, a null retained name selects
Computer::GenerateAccessCode(char*, char*, unsigned) at 0x08109c70, which writes
CODE:'secret' into the 128-byte output buffer. A retained UserID name instead
selects the NAME/CODE overload at 0x08109bd0. Neither overload escapes quotes.
Tick requests the original field's caption change, gives the code to the player
and removes the task. These paths do not call PasswordScreen::NextPage.

The standalone tasks.password-breaker v2 provider exposes separate account and
raw-password target entries. Lua owns direct difficulty/variance and zero-length
idle outcomes. GameSession's shared PasswordTarget token distinguishes UserID and
PasswordScreen modes and scopes the latter to current standalone InterNIC facts.
The shared task prepares the selected Monitor event and presentation before
publishing progress/RNG/codes. passwordAccessCode preserves the raw native CODE
protocol. Completed work updates the captured field and code bank, without
calling authentication. Known empty challenges remain idle under the default;
C++ retires work when its field scope ends, including empty targets. Native Tick's
zero-length guard cannot reach missing-button removal. This is the shared engine
lifetime rule, so a retired field cannot leave a live task scope. Other native
teardown paths for empty targeted tasks have not been recovered. Bank raw targeting now requires its live password-child proof. [Rule vectors](../../tests/password_breaker.py)
and [installed default/custom task checks](../../tests/password_screen_task.py)
cover the distinction, publication failures and changed-provider restart. These
checks do not execute the native binary or establish native UI/audio parity.

Computer::ChangeSecurityCodes at 0x0810ac40 rotates the relevant record-backed
accounts for ordinary/record systems and re-enables systems. It does not change
PasswordScreen's independent secret. Adding this secret must not add a second
password-rotation rule.

## InterNIC controller

The [Lua form](../content/authentication.md#remote-password-form) lays out
the panel, masked field and remembered-code row, and requests evaluation
after each enabled update. PasswordScreenPage binds the current field and
advances caption reveals. PublicServicePage owns
the administration menu. Desktop checks selected password authentication
and Logs permission and prepares the complete
destination before committing the grant and password log. Failed text, image or
rendering preparation retains the field and publishes neither grant, log nor
accepted-login cue. The original field registrations stay live through that
preflight and are checked again immediately before authentication commit.

The native keyboard dispatcher at 0x08050e80 passes unhandled Return to
textbutton_keypress at 0x08054280. PasswordScreen's zero return therefore appends
LF to the highlighted password caption. Escape clears the highlighted caption;
unfocused Escape reaches RemoteInterfaceScreen::EscapeKeyPressed at 0x080af290,
which returns zero. Neither PasswordScreen nor MenuScreen overrides that method.
The standalone masked LoginCode field uses the existing Newline return policy
while retaining one masked display line. Shared Unicode input deliberately edits
whole graphemes instead of native bytes. These are independent of automatic
password checking, which runs on each enabled update, including a known empty
secret matching an empty field. A mismatch gives no invalid-password dialog.

Create uses one BTree::LookupTree result for the target IP, not every remembered
code. The standalone ordered code bank selects its first matching host datum.
No NAME/CODE validation filters that datum. AccessCodeClick copies between the
first pair of apostrophes even in NAME/CODE or otherwise opaque protocol text.
EclRegisterCaptionChange at 0x08178780 uses strlen(value) times 50 ms. Both clicked
codes and completed tool work reveal into the same original field. Completion
itself grants no login; the next field update applies selected authentication.

The public Admin row leads to PasswordScreen without a UserID or Proceed button.
Administration retains physical next-page IDs 5 and 1 for Access Logs and Exit.
The [public menu](../content/authentication.md#public-service-menus) dims and
disables Logs on a selected `logs.read` denial. Exit requests the public menu.
Native Admin/1 satisfies both menu thresholds of 10. A custom provider
can deny Logs while retaining Exit, an explicit extension of the native fixed
grant. LogScreenInterface::Create at 0x080a3a90 reads the screen subtitle;
GenerateInterNIC supplies Log Screen, so this route uses its own catalog ID.
Close/Escape returns to administration, then Exit returns to the public menu
without another authentication log.

Catalog IDs remote.password.* own password captions and tooltips;
public-service.internic.admin.* and public-service.internic.logs.subtitle own
administration and Logs text. The title reuses public-service.internic.title;
known.value formats opaque code data through a named argument. Reference English
retains passwordscreen.tif. The form uses a filled panel and shaped text
when a pack replaces panel.heading. The raster inventory records the observed
wording and hash. The native string inventory records executable literals and
their Ghidra use sites. Raw secrets,
entered captions and private provider failures stay out of diagnostics.

[Desktop and restoration scenarios](../../tests/lua/scenarios/remote_password.lua) cover
literal, known-empty and custom authentication, first remembered-code selection,
raw Password Breaker targeting, Return/Escape, selected Logs denial, Close/Exit,
and failed view/provider publication. The shared
[input check](../../tests/configured_input.cpp) covers masked LF retention and
single-field teardown. Related checks include remote-password-contract, configured-input-contract,
base-catalog-contract, base-catalog-probe, remote-logs-contract and
bank-transfer-page-contract. The optional ELF check verifies identity and 68 literal
mappings. The earlier public-entry record comparison now permits only connection
log changes at the gateway and two public destinations; all other saved facts
remain exact. Synthetic captures check rendering separately from native
control-flow recovery. These do not establish physical-input, audible or native
pixel parity.

## Bank administration is a parent challenge

WorldGenerator::GeneratePublicBankServer at 0x08157500 sends public
Administration to HighSecurityScreen 6. Its three children are password 13,
voice-print identification 14 and cypher 15; successful parent review leads to
menu 16. Password 13 uses GenerateComplexPassword, difficulty 300 and returns to
6. It is separate from the customer UserID 2 at difficulty 100. Menu 16 contains
View All Accounts/17, View access logs/18 and Done/0 at security 10. Computer Logs
18 returns to 16. A password-only shortcut to bank Logs would bypass the native
voice/cypher requirements. Recover those child/parent outcomes before enabling
bank administration; existing criminal two-child acceptance is insufficient.

### Bank parent scope and state

The same GeneratePublicBankServer recovery at 0x08157500 places customer UserID
on page 2, returning directly to management page 3. Its difficulty is 100.
Administration instead enters parent 6. Its ordered children are password 13,
voice 14 and cypher 15; both password and cypher have difficulty 300. Customer
account authentication does not pass through the administrator password screen.
The two paths share a computer, not a challenge entry.

HighSecurityScreen::AddSystem at 0x0810ed50 appends each option with security 10.
HighSecurityScreenInterface::Create at 0x0809b8c0 walks options in list order. It
copies current remote security below 10 only into the option whose child-page
number equals the previous remote page. Each option with a retained level other
than 10 independently requests BeginTrace when the Monitor is running. Row status
also tests inequality with 10; it does not test the final aggregate threshold.

ProceedClick at 0x0809bf40 computes max(1, all option levels). Only an aggregate
below 10 and a configured next page supply Valid/aggregate and run the destination.
It then calls ResetSecurity at 0x0810eb30 and increments the player's high-security
count. ResetSecurity writes 10 to every option. No success/reset/count operation
runs on incomplete or unavailable-destination paths. HighSecurityScreen::Load at
0x0810ecb0 restores the option list and destination without a completion decision.
These generic functions impose no two-option limit.

The standalone account mechanism now preserves this entry distinction.
[prepareAuthentication](../../src/game/game_session.cpp) requires an explicit
live password-child presentation for protected non-bank UserID. A canonical
criminal role without configuration cannot fall back to full account access.
RemoteComputerPage exposes that child kind only for its criminal input page;
Desktop passes its actual source. Customer bank UserID instead keeps full account
scope even with captured parent requirements, and supplying a password-child
page for that bank account rejects. Selected Lua account/permission rules remain
unchanged. The raw PasswordScreen operation now requires the bank password-child proof;
customer UserID cannot supply it.

The source captures its access epoch when created. The candidate retains a weak
source and rechecks its session owner, epoch and live password kind before
publication. Source closure, destruction, a changed owner/kind or same-route
reconnection rejects without publishing prepared Login/world/RNG effects. Accepted publication clears the proof,
as the existing cypher mechanism does, so a committed partial identity survives
navigation. This is a deliberate standalone lifetime/authority mechanism, not a
new native game rule or Lua UI API.

Body 40 now preserves the symbolic `voice` requirement alongside password and
cypher, in order with its raw nonnegative level. Bodies 22..39 reject voice tags.
This is a standalone format boundary; native Load retains the linked option list.
The selected high-security-v3 initializer receives a captured `criminal` or `bank`
family and whether cypher difficulty is known. Its missing-only `cypher` operation
and ordered requirements produce one private setup candidate. The default bank
provider supplies missing difficulty 300 and password/10, voice/10, cypher/10.
Default review and finish iterate all rows with the native capture, Monitor trace,
maximum/floor, denial and reset semantics established above. Custom providers may
choose another order, subset, levels and missing difficulty.

Opening prepares only missing requirement arrays on canonical criminal and
captured financial-bank/Player-bank computers. Known arrays, including empty,
skip initialization; known cypher difficulty stays unchanged. Raw TYPE-8 metadata
alone does not establish a captured bank role. The whole cohort returns only after
validation, without changing log/record banks, score, date or RNG. Failure on a
later target discards earlier private candidates. This preparation order is an
explicit compatibility adaptation; it does not rerun native bank construction.

The live bank implementation below now composes child returns and final navigation
through the checked session mechanism. Customer UserID remains independent of the
parent. Actual child provenance comes from page/grid/result proofs rather than a
matching name. Default/custom full-flow checks cover the three native requirements,
retired/reconnected sources, failed parent/menu preflight, reset reentry and saved
partial continuation. The criminal parent still rejects custom voice navigation.
Pure setup/review vectors and codecs separately retain row order/levels, including
known legacy lists, without claiming full native execution.

### Live bank administration

The password Update/NextPage, parent Create/Proceed and bank constructor were
re-read on 2026-11-18 in the pinned program and clean revision above. NextPage
0x080a9780 sets Admin/1 and appends the type-1, suspicion-0 Password authentication
accepted pair before returning. Update 0x080a98e0 compares the raw caption and
requests login.wav; it makes no account lookup. Proceed 0x0809bf40 still requires
the maximum/floor aggregate below 10, then runs the destination, resets every row
and increments the high-security counter. Neither path authenticates another child
from a retained name alone.

GeneratePublicBankServer 0x08157500 configures parent 6 with children 13/14/15
and destination 16. Menu 16 has subtitle Admin Menu and the exact rows:

| Label | Tooltip | Destination | Security |
| --- | --- | --- | --- |
| View All Accounts | View all accounts | 17 | 10 |
| View access logs | View activity logs | 18 | 10 |
| Done | Close admin options menu | 0 | 10 |

Computer Logs 18 returns to 16.
MenuScreenInterface::Create 0x080a4830 dims an option when its required security
is below the current remote level; equality remains interactive. ClickMenuScreenOption
0x080a5060 follows the configured destination. These branches establish the bank
menu's inclusive level-10 threshold.
The standalone now exposes the native bank parent,
all three child kinds, aggregate destination and computer Logs through Desktop.
View All Accounts remains explicitly unavailable. Bank title/subtitles, rows and
tooltips use English catalogs; no new Lua UI behavior is introduced.

[The canonical flow](../content/authentication.md#bank-administration-and-computer-logs)
maps the raw password to PasswordScreenPage plus a weak password-child proof.
Both authentication and raw tool targeting require that proof on a configured
captured bank. InterNIC retains its standalone branch. Parent preflight keeps the
actual source registrations alive; accepted-password evidence, selected review,
Monitor trace requests and partial identity publish together. Voice uses the
current VoiceAnalysisPage, selected exact-name outcome and per-playback proof.
Bank cypher uses the existing grid/Decypher/cell-proof mechanism. Rows dispatch
by captured kind, so custom order cannot become an account or cypher shortcut.

Final publication preflights the administration view and selected permissions
before reset/count/grant. C++ distinguishes completed bank-administration entry
from customer account entry. Only completed bank parent aggregation creates that
transient scope. Default Lua supplies native bank logs.read/host.admin threshold
10; custom providers retain their permission query and denial. GameSession requires
the administration scope for bank host operations even when a customer identity
would satisfy the numeric threshold. This explicit standalone API constraint
preserves the native UI gate without identifying authority by the literal name
Valid or adding a second permission rule.

Known custom/legacy requirement lists remain intact. Saved rows and known counters
use the current body 46; grants, page proofs, task state and entry scope do not
survive restore. No VM/export/save contract changes accompany this wiring.
The [synthetic bank journey](../../tests/bank_administration.py) uses installed
Password Breaker, Voice Analyser file input/playback and Decypher through their
normal controls. It checks native default order, custom order/voice level,
incomplete denial, reset reentry, computer Logs/version-4 deletion, menu returns,
selected denial, failed parent/menu preparation, expired/reconnected password
proofs, customer isolation and a fresh process continuing saved password capture
without another acceptance log. Captures use synthetic resources. These checks
do not establish native raster, physical-input, audible or full-world parity.

### Company administrator identity

VoiceAnalysisScreenInterface::FinishVoicePlayback at 0x080b8410 resolves the
current computer's company and compares the supplied person name exactly with
Company's administrator buffer at offset 0xf8. A match sets interface state 3
and accessgranted.tif; a mismatch sets state 4 and accessdenied.tif.
ClickAccess at 0x080b84e0 accepts only state 3, supplies Admin/1 and runs the
child's configured return page. This is partial identity for bank parent review,
not authority to bypass its other children. The bank voice child is GenericScreen
type 27, with subtitle Voice print analysis required and return page 6.
The selected standalone query now prepares that identity without a live grant.
[Voice recovery](voice-identification.md) records playback/acquisition dependencies
and the default/custom candidate boundary. Voice task/page lifetime, acquisition and bank UI integration now use the checked
controllers and journey described above.

Company::SetAdmin at 0x08102e40 checks strlen less than 128, copies the raw name
into that buffer and terminates byte 127. It does not require a nonempty name,
resolve a Person or look up an account record. Company::Company at 0x081030d0
initializes the administrator to Unlisted. Save/Load at 0x08102960/0x08102ad0
write/read it as a dynamic string bounded by 128 bytes. This field is independent
of Company::SetBoss and every computer RecordBank admin login.

WorldGenerator::GenerateRandomWorld at 0x0815abb0 assigns boss then administrator
using two GetRandomPerson calls for each eligible company. Government, Uplink
and Player are excluded; the Uplink literal at 0x081ad065 was read back from the
same pinned program. GetRandomPerson at 0x08156ed0 walks the native person-tree
index array, retains targetable status-zero people, chooses one by R(count), or
calls GeneratePerson if none qualify. ConvertIndexToDArray at 0x081627f0 and its
recursive helper at 0x08162770 traverse root, left subtree, then right subtree.
Person::SetIsTargetable at 0x08163880 confirms the filtered flag at offset 0x220.
Native full-world ordering and special company setup must be preserved when a selected assignment rule is designed.

Person::SetStatus at 0x08164a20 invokes ReplaceAdminCompanies for nonzero status.
ReplaceAdminCompanies at 0x081571e0 walks companies in reverse native array order
and replaces every exact administrator-name match through GetRandomPerson.
World::Load at 0x08170530 calls ReplaceInvalidCompanyAdmins at 0x081570e0. That
pass replaces a resolved administrator only when its status is nonzero; a missing
Person or status zero leaves the captured name unchanged. These decisions belong
in selected gameplay rules. A stored name can remain unresolved or be shared
across companies.

Standalone SessionCompany.administrator stores the optional captured raw name.
Known empty and Unlisted values survive exactly; older uncaptured worlds remain
unknown. The UTF-8/NUL-free 127-byte bound is explicit standalone validation.
Body 33 preserves this fact without a default, lookup, assignment, RNG draw or
Lua call. Complete-world comparison and checked slot saves include it. The
[record contract](../content/records.md#company-administrator-storage) owns the
wire schema. Selected missing assignment is defined below; voice/parent providers
remain separate.

[Codec/wire checks](../../tests/session_record.cpp) cover absent/empty/unresolved
names, shared administrator names, byte bounds, old-body rejection and changed
world authority. The [CLI matrix](../../tests/session_record.py) checks forged
wire values. [Slot checks](../../tests/session_storage.cpp) retain administrator
changes across failed and successful saves; [fresh-process checks](../../tests/session_storage.py)
compare full resaved state and unchanged files under original/reselected providers.
These checks do not execute the native program or prove live bank access.

## Standalone ownership

C++ validates challenge storage, targeting and publication, and supplies input,
timing and audio primitives. Lua owns menu navigation, missing-secret generation,
authentication outcomes, tool work and log-producing game decisions. English
captions belong in catalogs. A captured password challenge is separate from
RecordBank credentials, cypher setup and high-security completion levels. Unknown
older state must remain unknown during decoding, without Lua, RNG or invented
credentials. Known empty password and unknown challenge are distinct facts.

Body 30 stores an optional password_challenge object on the canonical computer,
with a UTF-8/NUL-free password of at most 63 bytes and full signed-32 difficulty.
UTF-8 is the standalone save contract, not a recovered native encoding guarantee.
Unknown values are omitted; explicit null also decodes as unknown. Known empty
secrets remain captured. Bodies 1..29 leave this field unknown and reject the new
key. Codec/storage operations neither generate it nor execute a provider.
Complete-world equality includes both fields; no account or screen identity is
inferred from their presence. See the [storage contract](../content/records.md#password-only-challenge-storage).

Selected initialized-computers-v3 password_challenges prepares only missing
canonical InterNIC/player-bank/financial-bank challenges, with scoped kind/write,
resource and RNG hosts. Default Lua uses the recovered simple/complex password
paths and 70/300 difficulties. The provider allows 65,536 host calls. The cohort
check pairs 255 missing challenges with a one-word pool to cover repeated
vacant-slot draws. C++ requires exactly one write per authorized
missing target and validates the whole candidate before returning it. The phase
runs after financial preparation when opening has its mounted source, in captured
computer-vector order. That is a deliberate standalone new/legacy preparation
order, not a native full-startup RNG claim. Known values skip the provider; missing
source/roles do not infer a secret. The selected provider cannot change accounts,
log evidence, worlds or UX from this scope.

[Preparation checks](../../tests/password_challenges.py) compare default values
and final RNG with an independent oracle, including maximum cohort/resource,
known/relocated scopes, custom empty/UTF-8/signed values, host misuse, limits,
cancellation, failed opening and fresh-process known-provider replacement.
The selected world-authentication-v10 password query compares captured raw secret
bytes without UserID normalization, emits a selected identity and invalidates on
secret/difficulty edits. GameSession admits canonical standalone InterNIC screens
and proven bank password children, staging the identity with the selected
access-logs-v2 password event. The default log preserves the native fields above. The mechanism
copies current trace/monitor state without evaluating a security event or tick;
commit checks complete world and both epochs before publishing. Bank child returns
add the selected parent capture/Monitor work and retain partial access until
final aggregation, as described above.
[Authority checks](../../tests/password_authority.py) cover exact/empty inputs,
account separation, relocated role, custom identity/logging, forbidden host phases,
partial failure, stale/competing/cancelled publication, logging-off/on state/RNG
identity and changed-provider save/restart. They do not exercise the native binary
or the live controller. The separate bank journey covers that flow; the
[tracing plan](../TRACING_PLAN.md) retains combined investigation acceptance.

[Record checks](../../tests/session_record.cpp) cover unknown/empty/UTF-8 values,
signed difficulty boundaries, strict malformed fields, legacy conversion and
complete-world comparison. [Slot checks](../../tests/session_storage.cpp) include
failed publication/retry and fresh-process inspection with separate account,
log, NPC and mission facts. Independent [record](../../tests/session_record.py)
and [storage](../../tests/session_storage.py) CLI cases author body-29/30 input,
check unchanged source bytes/timestamps, suppress secret output and preserve known
values across saves under a changed erroring initializer. These checks establish
storage behavior, not secret generation, native execution or gameplay/UI parity.

## Selected administrator preparation

Read-only recovery reuses /Linux/uplink.bin.x86, the pinned identity above and
revision 1792877132011:770c9b27:4. The initial trigger remains
WorldGenerator::GenerateRandomWorld 0x0815abb0 after twenty initial mission
attempts. It snapshots companies and walks forward native tree preorder. Each
eligible company calls GetRandomPerson twice, boss first and administrator second,
then SetBoss/SetAdmin. Government, Uplink and Player are excluded.

BTree<Company*>::ConvertToDArray 0x080b2430 and
RecursiveConvertToDArray 0x080b23b0 emit node, left subtree, right subtree.
GetRandomPerson 0x08156ed0 builds person-tree index preorder, filters targetable
status-zero actors, draws R(count) once, or calls GeneratePerson 0x08156cc0 when
the eligible array is empty. The returned new person is used directly. Player
and mailbox nodes remain part of the tree even when they are untargetable.
GeneratePlayer 0x08155e70 explicitly makes PLAYER untargetable.

Company constructors 0x081030d0/0x081031f0 set both director at +0x78 and
administrator at +0xf8 to Unlisted. Re-read Company::SetBoss 0x08102f00 bounds
the director to 127 bytes before copying its 128-byte buffer. Company::Save
0x08102960 and Load 0x08102ad0 store/load both buffers independently. Loading
neither resolves a person nor chooses a name. Person::SetStatus 0x08164a20 writes
status and invokes ReplaceAdminCompanies for nonzero status, without replacing
the director. Story/LAN SetBoss callers remain outside this mapping.
GenerateCompanyGovernment 0x0815adf0 delegates to GenerateCompany 0x0815a770,
which does not change administrator metadata. CompanyUplink constructor
0x08103ca0 calls the second Company constructor and sets only its company name;
GenerateCompanyUplink 0x081622c0 leaves that administrator unchanged.
GenerateSpecifics 0x081625e0 creates Player through World::CreateCompany(char*)
0x08170d70, which constructs and names it without assigning an administrator.
Thus the three excluded companies retain Unlisted in this initial path.

The [canonical API](../content/records.md#selected-company-administrators) maps
selection and migration policy to world.company-administrators, ordinary creation
to the selected person factory, and canonical identity/candidate validation to
C++. Normal opening runs the missing-only phase after initial offers. Existing
captured names skip assignment, including empty/unresolved values and saved names
under an erroring replacement. Person creation merges its complete records, actor,
NPC and RNG state and supplies its exact returned index without another draw.

The selected v2 initializer now retains the first chosen identity as the optional
company managing director. Both missing names use the same two selections and
factory effects as before. A known director skips its selection while a missing
administrator is prepared; this partial-preparation path is a standalone adaptation.
All-known administrators skip the initializer even when historical directors are
unknown. Body 44 stores directors independently; earlier bodies retain unknown
without Lua or RNG. The default dynamic person factory also captures constructor
Unlisted for its new company, without selecting a director.

Missing metadata uses captured standalone company/actor creation order, whose
supported cohort and initial generation order remain documented adaptations.
The initializer preserves captured values. Separate selected status replacement
and restored repair are defined below. Custom providers may author empty/shared/unresolved
names or use a different selection policy. Failed child rules never fall back to base behavior.

The owner compares 96 default selection/preorder/RNG vectors against independent
pointer insertion trees, checks the first native factory fallback and subsequent
draws, and separately replaces both assignment and creation. Full 256-company,
256-person, 256-mailbox and Player bounds use the same selected API and VM budget.
Scoped errors, missing status, late nested financial failure, cancellation,
rollback and changed-provider fresh-process inspection are checked. Full opening
covers selected assignment, legacy missing metadata, saved preservation, failed
first-save retry and late preparation failure. These checks do not establish
voice/parent access, live status replacement, NPC mission dispatch, native complete
world-generation parity, physical input or another platform.

## Status replacement and load repair

Read-only recovery reuses the same pinned program and revision
1792877132011:770c9b27:4. Person::SetStatus 0x08164a20 first writes the raw signed
status at +0x224. Zero returns immediately. Every nonzero value calls
WorldGenerator::ReplaceAdminCompanies 0x081571e0, including a repeated value.
That function snapshots company-tree preorder and walks it backward, replacing
every exact raw administrator-name match through GetRandomPerson 0x08156ed0.
There is no fixed-company exclusion or boss draw in replacement.

World::Load 0x08170530 loads date, scheduler, plot generators and all four world
trees before calling ReplaceInvalidCompanyAdmins 0x081570e0. Software-upgrade
refresh follows repair. Repair walks companies in the same reverse order. It
leaves an unresolved name or resolved status zero unchanged, and calls
GetRandomPerson only for resolved nonzero status. It does not call SetStatus or
change the actor's stored status. Company::SetAdmin 0x08102e40 only checks/copies
the bounded raw name; it performs no person lookup or RNG draw.

The [canonical contract](../content/records.md#selected-status-and-administrator-replacement)
maps raw status application to a validated C++ mechanism, and the zero gate,
matching, repair eligibility, reverse traversal and RNG to the separate selected
world.company-admin-replacement behavior. Both administrator providers share the
same Lua person selector. An empty eligible set retains the ordinary factory's
returned actor without rerunning selection. Its name/device/record/NPC/actor/RNG
effects remain in the same candidate as the original status and replacements.

Standalone missing facts remain explicit. Replacement can use an existing actor
without initialized/social/criminal/financial facts; those are required only if
creation requests them. Status application rejects unknown canonical ownership or
administrator metadata. Repair defers incomplete canonical facts and rejects a
resolved unknown status rather than inventing a value. The existing captured
creation-order model and consumed-name persistence remain documented adaptations.
Neither helper advances a clock, changes old grants/queues or chooses arrest,
death, counters, rewards or delayed legal events.

The selected restore phase follows missing-state preparation and precedes Contact
and schedule preparation. Native load repair is not moved into pure decoding.
New-world opening does not invoke it. Custom replacements may apply a different
zero gate or repair policy; provider failures never invoke a base fallback.

The owner compares 180 ordinary/mailbox/Player status vectors and 24 repair
vectors against independent insertion trees and reverse traversal. Signed bounds,
exact case, the registered-handle/PLAYER distinction, preserved unknown metadata,
existing-person operation with missing record domains, default/custom factory
fallback, late child failure and cancellation cover the atomic boundary.
The complete 256-company/513-actor bound covers replacement and repair under the
same public API and VM limits. Changed-provider slot inspection and fresh-process
selected continuation retain profile bytes/mtimes. Full opening checks default
and custom invalid-admin repair, no repair during creation, explicit saves and
late repair failure without changing accepted storage or a live session.
These checks do not establish live NPC dispatch, legal-event execution,
voice/bank-parent authority, native complete-world parity or another platform.
