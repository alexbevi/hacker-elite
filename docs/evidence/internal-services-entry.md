# Internal Services entry

T6a1 records the native login, known-code and main-menu contract before adding
the standalone authentication model. The host is initialized today, but Desktop
still rejects it as an unsupported destination. This record does not claim a
working login page or chapter-two progression.

## Reference

Read-only Ghidra inspection on 2026-11-10 uses the same analyzed Linux retail
program as [chapter-one acceptance](tutorial-chapter-one.md#native-reference):
`/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc,
base 0x08048000, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision is `1792877132011:770c9b27:3`, unsaved false. No annotation or
native executable run was performed. Decompiler output, not retail execution,
establishes the contracts below.

## Account and connection

`WorldGenerator::GenerateUplinkInternalServicesSystem` at `0x0815f5e0`
creates host 128.185.0.8, with UserID page 0 leading to menu page 1. The UserID
difficulty is 300. Its generated administrator has security 1. Security systems,
trace behavior, administrator authentication and later page families require
their own supported models; the current initializer does not create them.

`ScriptLibrary::Script33` at `0x08060ea0` creates the registered agent's record
on this computer, with Name, Password, Account Number, Created and Security
fields. The agent security value is **5**, not the Guest default. Welcome mail
grants a known access code for this host. The existing standalone initializer
retains the profile and opaque known-code string but has no remote record bank.
A known code is a convenience for entering credentials, not an authorization.

`RemoteInterface::RunNewLocation` at `0x080aed20` removes the old page, resets
page IDs and sets name Guest/security 10 before creating the new location's
page. `RemoteInterface::RunScreen` at `0x080ae120` checks any supplied computer
against the actual remote host before replacing its page. It closes the large
map on page replacement. Navigation within one host does not itself reset the
security fields. Standalone grants must be scoped to the live connection and
session so they cannot survive a host change, disconnect or replacement.

## UserID form and validation

| Native function | Address | Observed contract |
| --- | --- | --- |
| UserIDScreenInterface::Create | 0x080b69b0 | Register remote headings, userid.tif, editable name/code fields, message, Proceed art and host-matching known-code rows. Both input fields start empty. |
| UserIDScreenInterface::AccessCodeClick | 0x080b79b0 | Count single quotes in the row caption. Two quotes fill admin/code; four fill name/code; other counts leave fields alone. It fills captions without calling Proceed. |
| UserIDScreenInterface::ProceedClick | 0x080b75b0 | Ignore when disconnected. Truncate name/code to 127/63 bytes, query the current computer's records, and reveal Invalid Name or Code when no record matches. |
| RecordBank::GetRecordFromNamePassword | 0x0811d7c0 | Sanitize both inputs and query Name and Password together. |
| RecordBank::MakeSafeField | 0x0811ca20 | Copy the input and replace each semicolon with a period. No trimming or case folding occurs here. |
| RecordBank::GetRecords / GetRecord | 0x0811cfe0 / 0x0811d590 | Equality uses strcmp against the stored field. All query conditions must match; duplicate matches return the first record in list order. |
| RemoteInterface::SetSecurity | 0x080aec60 | Copy the accepted name and store its security value. This is distinct from page navigation. |

Proceed success plays sounds/login.wav, reads Security from the matched record
and uses 10 if the field is absent. It stores the accepted identity/security,
appends a login access log and begins a trace for the exact name admin. A
UserID next page other than -1 is then opened on the same computer. Failure does
not publish a new grant or navigate. The visible failure caption uses the
default caption-change duration; no authentication timer was found in Proceed.
Do not copy the native unchecked malformed Security conversion into a new API.

Reference geometry is fixed: headings at 130,90 and 130,110; image at
168,155,220×120; name/code fields at 227,210 and 227,236, each 148×15;
message at 168,280,120×15; Proceed at 308,280,80×15. Known-code title is
200,310,250×15 and rows begin at 200,330 with 15-pixel spacing. IDs are
`useridscreen_name`, `useridscreen_code`, `useridscreen_proceed` and
`useridscreen_code <index>`. Catalog captions must not become those identities.

## Main menu

The generated page has these ordered rows. The threshold is the maximum
permitted numeric security value, so level 5 can use ordinary rows but not Admin.

| Row | Native page | Threshold |
| --- | --- | --- |
| News Server | 11 | 10 |
| Mission list | 4 | 10 |
| Software upgrades | 6 | 10 |
| Hardware upgrades | 7 | 10 |
| Gateway upgrades | 8 | 10 |
| Rankings | 12 | 10 |
| Help | 20 | 10 |
| Admin | 13 | 1 |

`MenuScreenInterface::Create` at `0x080a4830` dims rows and omits their input
callbacks when the current security exceeds the row threshold. Other rows bind
both icon and text. Eight rows use successive 125 ms arrival intervals.
`ClickMenuScreenOption` at `0x080a5060` carries the internal page and host,
then calls RunScreen; labels are not lookup keys. The existing
[C++ bank/public menu evidence](cpp-bank-menu.md) records shared geometry/art.
This UI gate alone must not be the authority for future game operations.

## Standalone implementation boundary

Lua must own credential matching, granted security and operation permission
decisions, selected through ContentSet::activate. C++ owns fields, known-code
prefill, focus, caption timing, menu movement, audio, route/page publication and
validated grant lifetime. Use the actual profile/host/connection snapshot,
not a tutorial-only account. The default and custom providers must use the
same public contract; a provider error must not invoke a default fallback.

No authentication target, export, host, catalog key or state schema is introduced
by this evidence slice. Define those contracts in CONTENT_PACKS.md when adding
the rule. Decide explicitly how supported profile credentials supply the native
record subset; known-code text must never become that record source. Preserve
the semicolon and quote-count cases deliberately, and bound any UTF-8 field
adaptation without splitting a displayed character.

Before runtime publication, finish the form's focus/keyboard/masking callbacks,
the connection/disconnect consumer and login sound/log side-effect recovery.
Determine grant restore behavior separately from saved world data. Later trace,
record-bank/admin and sales/mission/help mechanics remain separate work. Public
checks should cover wrong/case-sensitive credentials, known-code prefill without
login, stale/disconnected callbacks, failed publication, default/custom rules
and grant revocation. A build or this evidence record proves none of those
runtime contracts.
