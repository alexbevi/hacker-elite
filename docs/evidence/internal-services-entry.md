# Internal Services entry

See the [news reader contract](../content/services.md#internal-services-news-reader)
for standalone behavior and test coverage.

## Reference

Read-only Ghidra inspection on 2026-11-10 uses the same analyzed Linux retail
program as [chapter-one acceptance](tutorial-chapter-one.md#native-reference):
`/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc,
base 0x08048000, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision is `1792877132011:770c9b27:3`, unsaved false. No annotation or
native executable run was performed. Decompiler output, not retail execution,
establishes the login and main-menu contracts. The news reader uses the later
revision identified below.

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
[Bank menu evidence](bank-menu.md) records shared geometry/art.
In Linux x86 revision `1792877132011:0c9fe5fc:47`, the x87 conversion at
`0x080a49d9`–`0x080a49fe` sets truncation before converting 1000 divided
by the number of options to an integer. Both disabled and enabled branches
advance by that interval. The [Lua menu](../../packs/hacker-elite/src/ui/screens/remote_menu.lua)
uses integer division before multiplying by the one-based row index.
The [standalone menu contract](../content/authentication.md#internal-services-presentation)
describes the layout adjustment at the visible row limit.

## Agent Rankings

The Linux x86 retail constructor at `0x0815f5e0` registers Rankings on page 12
with access threshold 10. The page uses screen type 19 and returns to page 1.
`RankingScreenInterface::ExitClick` at `0x080ac180` passes that destination
and the current computer to RunScreen.

`RankingScreenInterface::Create` at `0x080ab600` snapshots the standings.
It enumerates the Person tree in root-left-right order via `0x080ac930` and
`0x080ac8b0`. It includes Agents and the Player regardless of status.
Descending order uses the signed raw score at Person+0x210. Insertion before
an equal score puts the later visited actor first. Labels use the handles at
Person+0x260. The first ten positions display one-based ordinals. Status
values 0, 1 and 2 display active, jailed and deceased states. Other values
use an unknown state. The Player's row is highlighted when it appears there.

Outside the first ten, the Player gets a separate row marked active.
Let i be the Player's zero-based position in the full ranking. Uplink
rating at Player+0x20c changes the displayed ordinal to i*3 + R(20) + 1
at rating 1 or i*2 + R(10) + 1 at rating 2. In all other cases the ordinal
is i + 1. The two adjusted cases take exactly one draw on Create through
`NumberGenerator::RandomNumber` at `0x08143e80` with the
[Linux scaled conversion](session-start-date.md#bounded-draw-arithmetic-across-builds).
The callback takes no draw for a Player listed in the first ten.

The [pack rule](../../packs/hacker-elite/src/game/world/agent_rankings.lua)
orders the actors and requests the draw. The
[view](../../packs/hacker-elite/src/ui/screens/agent_rankings.lua) keeps the
standalone column positions and chooses the status captions and highlight.
The comparison establishes ordering and draw behavior only. Pixel placement
remains unverified.

This static comparison used `/Linux/uplink.bin.x86` at Ghidra revision
`1792877132011:0c9fe5fc:15`.

## News reader

In the pinned Linux x86 reference at revision `1792877132011:57ded7a6:15`,
`WorldGenerator::GenerateUplinkInternalServicesSystem` at `0x0815f5e0`
links the security-10 News menu row to page 11. `NewsScreenInterface::ExitClick`
at `0x080a6f30` runs the screen's saved next page, page 1, on the same computer.
`NewsScreenInterface::Create` at `0x080a6b60` registers Date and Subject,
places the archive scrollbar beside the headline rows, then puts the article
and Exit News below them. It starts with no selection and calculates its row
count from the scaled height. The draw callback at `0x080a7400` adds the archive
offset to the row index and draws the first line of multi-line articles below
the subject. It swaps `DarkPanelA` and `DarkPanelB` at each successive archive
index and uses `PanelHighlightA/B` for the selected row. `DrawDetails` at
`0x080a7130` paints `PanelBackgroundA/B` and `PanelBorder` before wrapping the
current caption. `create_stextbox` at `0x08054d30` includes the scrollbar in
the supplied width. `NewsScreenInterface::Create` subtracts the scaled
70-unit exit width from that right edge and places the 15-unit button one
unit below the article. Click at `0x080a7930` resets the article scrollbar,
measures the full text and registers a 2,000 ms caption change.
`EclRegisterAnimation` at `0x08178450` cancels a
previous caption change on the same control. `CompanyUplink::CreateNews` at
`0x08103730` prepends stories. Hacker Elite uses its own desktop spacing and
reveals whole graphemes to preserve Unicode.

Read-only reinspection of the same program at `1792877132011:0c9fe5fc:47`
with pre-existing unsaved analysis changes confirmed the creation, drawing,
click, animation replacement and exit paths. The [Lua reader](../../packs/hacker-elite/src/ui/screens/news.lua)
keeps the standalone ten-row geometry. Archive changes preserve the selected
report snapshot. The [list canvas](../content/runtime.md#list-views) owns
control lifetime, drag capture and full-text measurement.

## Standalone implementation boundary

The selected authentication rule owns credential matching, security and
permissions. The [UserID form](../content/authentication.md#remote-userid-form)
and [remote menu](../content/authentication.md#remote-computer-menus) choose
layout, resources, controls, timing and requested actions. C++ retains text
editing, grant lifetime, control registration, animation execution and
transactional page publication.

## Session-owned authentication

T6a2 implements the rule/mechanism portion under base 0.100.0/runtime v100.
Fresh read-only ProceedClick, MakeSafeField, RunNewLocation and Script33 reads
retain the reference identity above. The exact primitive exports, hosts, bounds
and operation IDs are specified in
[CONTENT_PACKS.md](../content/authentication.md#remote-authentication-and-permissions).
The initialized profile supplies the registered-agent record subset. Default
Lua matches only that account on Internal Services and grants security 5.
It truncates entered name/code to 127/63 bytes, sanitizes semicolons in the
inputs only and compares case-sensitively. The eight semantic permissions use
the recovered menu thresholds. A custom provider can change both decisions.

WorldAuthentication activates the selected provider; GameSession prepares it
with the other session rules. Authentication returns an unpublished grant, then
commit rechecks owner/revision, route, profile credentials and access epoch.
Denial leaves an existing grant alone. Invalid/missing/duplicate outcomes,
provider failure and cancellation never publish partial rights and retire that
rule. Diagnostics name the provider but omit its exception text to protect entered credentials.
The other session rules remain independently owned.

Desktop's bank/public connection, dial setup and disconnection consumers now
publish through GameSession's prepared connection operation. Each successful
publication revokes grants and pending authentications, including reconnect to
the same route. Stale/foreign/consumed changes publish nothing. Navigation inside
one connection does not itself revoke access. Ordinary save keeps the live grant;
successful restore disconnects and starts with none, following the existing
standalone restore policy. Failed restore/logoff preserves access. Grants and
VMs are not serialized, and this slice makes no native security-save claim.

The [public contract driver](../../tests/world_authentication.cpp) checks native
credential vectors, known-code independence, security thresholds, default/custom
rules, staged publication, stale/foreign/consumed values, same-host reconnect,
host/account changes, save/restore/logoff and cancellation. Its fixtures also
check provider errors, budget/type/host restrictions and unchanged storage. The
installed custom example grants level 8 and denies hardware purchases; these
are deliberate differences from native behavior. They do not establish L3.

The API accepts valid UTF-8 only; a byte-truncated grant name that splits a
character rejects rather than publishing invalid text. Future field presentation
must preserve whole displayed characters. No native runtime, physical input,
listening or other-platform parity is established by these checks.

## UserID and main-menu route

T6a3 uses the same analyzed binary/revision. Fresh Create, AccessCodeClick,
CodeButtonClick, field draw, keyboard, menu creation/draw and generator reads
confirm the contracts above. Additional anchors are:

| Native function | Address | Observed contract |
| --- | --- | --- |
| UserIDScreenInterface::ReturnKeyPressed | 0x080b7990 | Call ProceedClick and return true, consuming Return. |
| keyboard | 0x08050e80 | Remote Return precedes generic field editing; Tab traverses editable controls, Escape clears the current field and Backspace edits it. |
| UserIDScreenInterface::CodeButtonClick | 0x080b7020 | Target the selected task at the UserID screen and useridscreen_code; this is separate from editable-field focus. |
| UserIDScreenInterface::CodeButtonDraw / UserIDButtonDraw | 0x080b7100 / 0x080b72c0 | PasswordBoxBackground, clipped fields, default text and hover/press border. Code draws one star per native byte; name uses text_draw. |
| textbutton_draw / text_draw | 0x080554b0 / 0x08054f10 | Clear the text-button region, wrap text at native width, draw at x+10/y+10 and clip to the control. |
| EclRegisterCaptionChange | 0x08178780 | Default duration is target byte length times 50 ms; shared animation retains current text until update. |
| MenuScreenInterface::DrawMenuOptionDimmed / DrawMenuOption | 0x080a5130 / 0x080a5170 | Font 7 at x/y+20, DimmedText for denied rows and MenuText for allowed rows. |
| SgPlaySound | 0x08173680 | Cache by key and play a successful load at mixer volume 32/128. |

WorldGenerator sets UserID titles Uplink / Internal Services System and menu
titles Uplink / Internal Services Main Menu. The eight rows/tooltips map to
`remote.internal.menu.*`; the form maps to `remote.internal.userid.*`.
Proceed/name/code tooltips and Invalid Name or Code retain the recovered
English. The panel labels share the retail login form's native wording.
New unavailable/denied feedback is standalone text, not a native quotation.

Desktop's map and saved-link routes dial 128.185.0.8 and stage the
unauthenticated form before committing the connection. Lua maps each
shortcut to a stored record and chooses the two-quote fallback name.
The adapter parses that record independently of its translated caption. Native
two/four-quote extraction and current-prefix submission are preserved. Lua
chooses submission for Return and keypad Enter after the native text input
layer handles focus and composition. UserID caption timing uses the shared
C++ mechanism. Field/prefill bounds and
masking adapt native bytes to whole UTF-8 graphemes. Cursor blinking uses the
same whole-second wall clock as the existing composer.

On successful authentication, C++ previews the permissions using the
unpublished grant. The selected view composes the menu before the grant
and login sound are committed. Failure retains the form and connection.
Allowed selections recheck authorization before opening a service.

Menu rows use native 125..1000-ms arrivals and final icon/text positions
100,130+30*i and 140,125+30*i. Reference English uses userid.tif and the three
Proceed images. Localized fields keep native positions inside a wider 340-pixel
panel whose text comes from catalogs; this avoids the bitmap's English labels.
Menu dimming uses DimmedText and passive callbacks. Denied icons receive the
native 0.5 alpha. A fresh Image::Draw read at 0x08175530 confirms that it disables
blending: this changes stored alpha without darkening the icon's RGB. The
[existing image mechanism](image-presentation.md) preserves that distinction.
Full OpenGL raster parity is not claimed.

The [Lua scenarios](../../tests/lua/scenarios/internal_services.lua) drive SDL events,
exercise the selected rules and check connection publication. They cover default and custom
permissions, wrong credentials, Return, field limits, early submission, paused
prefill, malformed/admin/no-known-code branches, translated captions, denial,
failed menu preparation, sound publication and disconnect teardown.
The [connection driver](../../tests/internal_services.cpp) checks missing form art.
Fixtures and temporary profiles contain no retail data. Retail resources can be
supplied separately. The [replacement view](../../tests/fixtures/view-packs/shortcuts/src/ui/screens/shortcuts.lua)
requests a denied operation and opens News through a permitted one. The check
also covers recovery from a failed edit and return to the accepted menu.

Internal Services and the [test machine](test-machine-entry.md) share
the UserID adapter. The [game entry](../content/runtime.md#game-entry)
selects the Internal Services menu and handles its keys. The Test Machine
still uses RemoteComputerPage for its menu.
