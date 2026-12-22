# Initialized computers and local Proxy work

<a id="ms8d3b2a-native-recovery"></a>

## Native reference and scope

This checkpoint recovers the six-host starting subset currently represented by
read-only adapters, plus the registration records needed to replace those adapters.
It implements no initializer, saved field, authentication host or new tool target.
MS8d3b2b/c remain required before the parent playable-tool slice is complete.

The responding project is `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, GOG Linux retail, x86:LE:32:default/gcc, base
0x08048000, 6710 functions, analyzed=true. Program Information reports SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Read-only function responses retain revision `1792877132011:770c9b27:4`, without
unsaved changes. Manager status/instances identify ready PID 9614 at port 8089;
doctor verifies the project/instance but retains the known basename/full-path
program mismatch. Exact MCP project, program, metadata and hash checks identify
the binary independently. No analysis mutation or native execution was performed.

## Computer construction and initial security

World::CreateComputer 0x08170c80 allocates the ordinary Computer class, inserts
it by raw name, sets name/company/IP and binds its VLocation. Computer constructors
0x0810b920/0x0810bb80 construct an empty RecordBank and Security, initialize TYPE,
trace speed and action to zero, and set targetable/open/running true. The flag
setters at 0x08109a30/0x08109a50 identify externally-open/running at +0xb5/+0xb6.
Security::AddSystem 0x0811e540 constructs an unbypassed system and enables it.

| Generator | Address | Raw name / owner / address | Initial security |
| --- | --- | --- | --- |
| GenerateLocalMachine | 0x081557a0 | Gateway / Player / 127.0.0.1 | TYPE 0, speed/action 0, no systems. Unlisted and not targetable. |
| GenerateInterNIC | 0x0815cb20 | InterNIC / Government / 458.615.48.651 | TYPE 0, speed 15, action 3, no systems. Not targetable. |
| GenerateUplinkPublicAccessServer | 0x08161640 | Uplink Public Access Server / Uplink / 234.773.0.666 | TYPE 0, speed -1, action 0, no systems. Not targetable. |
| GenerateUplinkInternalServicesSystem | 0x0815f5e0 | Uplink Internal Services System / Uplink / 128.185.0.8 | TYPE 0, speed 5, action 9. Ordered Proxy/Firewall/Monitor types 1/2/4, each level 5. Not targetable. |
| GenerateUplinkTestMachine | 0x0815efb0 | Uplink Test Machine / Uplink / 128.185.0.4 | TYPE 0, speed 30, action 1. One level-1 Monitor, type 4. Not targetable. |
| GeneratePublicBankServer | 0x08157500 | Uplink International Bank / Uplink / generated bank address | BankComputer TYPE 8, speed 5, action 9. Ordered Proxy/Monitor types 1/4, each level 5. GenerateCompanyUplink marks this bank not targetable. |

NameGenerator::GeneratePublicAccessServerName 0x0813f9e0 formats
`%s Public Access Server`; GenerateInternationalBankName 0x0813f7e0 formats
`%s International Bank`. These are raw world identities, separate from display
catalogues. Default/custom initialization must keep names and owners in Lua.

InterNIC explicitly sets TYPE 0 after constructing Computer. The other ordinary
fixed generators rely on the constructor's TYPE 0. Their public/menu purpose
does not make them ordinary TYPE-1 public servers or TYPE-2 company machines.
The existing standalone restriction that company public_host references TYPE 1
therefore cannot be extended to these facts without revisiting that contract.

The local computer is separate from the Player's Gateway hardware/files object.
GenerateLocalMachine creates an ordinary Computer and its local screens.
GeneratePlayer 0x08155e70 creates PLAYER, sets localhost, installs Gateway hardware
and software, then resets/connects the connection and delivers initial links.
Do not duplicate Gateway file storage in the local Computer's RecordBank/host.

## Record-backed accounts and separate password screens

The Computer constructor does not create a Guest/admin record. The local,
InterNIC and Uplink public generators add no RecordBank account. InterNIC does
create a PasswordScreen with a generated password and difficulty 70. The bank's
admin PasswordScreen similarly has a generated complex password and difficulty
300. These screen secrets are not administrator records in the Computer's bank.
Their later UI/tool implementation must retain that distinction.

GenerateUplinkTestMachine appends exactly the supported admin/rosebud/security-1
record and sets UserID difficulty 30. GenerateUplinkInternalServicesSystem
appends admin, a GenerateComplexPassword result, and Security 1, with UserID
difficulty 300. The initial generated admin secret is not the agent's profile
password. Its pool parsing and ordered draws use the existing recovered
[complex-password contract](proxy-disable.md#ms8d3a3a-selected-reset-candidates).

Registration ScriptLibrary::Script33 0x08060ea0 later appends this distinct
Internal Services record, after creating the player's bank account:

| Field | Native source |
| --- | --- |
| Name | Bounded registered agent name. |
| Account Number | Returned bank account number, stored through integer AddField. |
| Password | Bounded registered password. |
| Security | String 5. |
| Created | Current world Date::GetLongString. |

Date::GetLongString 0x08121a00 formats `%.2d:%.2d.%.2d, %d %s %d`, using
hour/minute/second, day, month name and year. Created is raw saved record data;
restoring an older save does not establish its original registration timestamp.
A migration must preserve that unknown fact, not label the current restore date
as the native creation date. UI catalogue changes must not rewrite saved data.

BankComputer::BankComputer 0x081096f0 constructs Computer and its account tree,
then seeds its account-number counter with R(999999). GenerateUniqueAccountNumber
0x081091b0 adds another R(999999), testing the formatted number against existing
bank accounts and drawing again on collision. Person::CreateNewAccount
0x08164460 calls BankComputer::CreateBankAccount with Security 3, balance
cash+loan and the loan. Registration passes cash 0/loan 3000, as already recovered
in [session creation](session-creation.md).

Script33 disassembly at 0x08061244..0x08061268 passes the bounded password at
EBP-0x2d, name at EBP-0x8e, the bank IP, cash 0 and loan 3000 to the virtual
CreateNewAccount slot. The customer's starting bank password is therefore the
registered password, rather than a second generated secret.

BankComputer::CreateBankAccount 0x08109500 creates the BankAccount and calls the
pointer overload at 0x08109300. That overload appends a record sorted by Name:
Name is the decimal account number, Password is the BankAccount password,
Security is its numeric security and Account Number is the same account number.
The customer's owner name remains BankAccount data, not the RecordBank login key.
The existing SessionAccount balance/loan/logs stay a separate functional owner;
new credential facts must reference that account rather than duplicate finances.

Agent::HasAccount 0x08101b70 parses remembered codes and checks the live remote
RecordBank with GetRecordFromNamePassword, choosing the lowest valid Security.
Thus the saved bank code can contribute Security 3 to route observations. A
known-code string alone is insufficient, and the current adapter's missing bank
account observation must not remain a second active authority after migration.
The guest UI identity does not imply a Guest record or remembered account.

## Ordering, resets and the local tool path

`WorldGenerator::GenerateAll` at `0x08162650` calls GenerateSpecifics,
GeneratePlayer, GenerateRandomWorld and LoadDynamics. GenerateSpecifics at
`0x081625e0` first calls `World::CreateCompany` at `0x08170d70` for Player,
then `WorldGenerator::GenerateLocalMachine` at `0x081557a0`. The latter creates
the local location and its Player-owned computer and clears their listed and
targetable flags respectively. Government, criminal/social/academic databases,
InterNIC, other fixed services and CompanyUplink follow. GenerateCompanyUplink
at `0x081622c0` creates its public, internal, test and credits computers, then
its bank. Confirmed in the pinned Linux x86 program at revision
`1792877132011:57ded7a6:3`.

The [default standalone opening](../content/world.md#fixed-services-during-session-opening)
inserts Player and the gateway before Government.

#### Government company opening

`WorldGenerator::GenerateCompanyGovernment` at `0x0815adf0` calls the ordinary
company constructor at `0x0815a770` with size 5, type 1, growth 10 and
alignment -20. It registers the company, calls public access at `0x08159e60`,
Internal Services at `0x08159230`, central mainframe at `0x081587f0` and the
LAN wrapper at `0x08155110` in that order. Size 5 selects level zero and
skips the size/20 access-terminal loop. Both the Internal Services and
mainframe constructors mark Government's computers untargetable. The parent
creates an untargetable mailbox person at the public server and calls
[`Company::Grow(0)`](ordinary-missions.md#company-stock-initialization)
before returning to the fixed-service sequence.

The default opening keeps the mailbox identity on the company record until
actor preparation. It uses the selected Internal Services, mainframe, LAN
and stock rules before creating the three record databases. The LAN uses the
standalone level-zero layouts. The [opening fixture](../../tests/financial_opening.py)
checks the four computer positions, ownership, saved contents and a replaced
stock quote. The complete native tree and location order, remaining fixed
service screens and unsupported world updates during the
[warm-up](session-start-date.md#native-world-warm-up) are open.

Computer::ChangeSecurityCodes 0x0810ac40 rechecks the existing contract: TYPE 2/4
rotate admin; TYPE 0 rotates the three accounts only at the three recovered
government-database addresses. Other types/addresses return false while still
enabling every nonnull system. Therefore these six built-in computers, including
Internal Services and the TYPE-8 bank, re-enable systems without rotating either
admin/member/customer credentials. The initialized admin's initial complex
password draw is distinct from later reset policy. Bypass flags remain separate.
The running-computer disabled-system breach sweep and exposed-route disconnect
selection use the same rules; no artificial immediate reconnect reset is added.

ProxyDisable::GoClick/Tick 0x080d8080/0x080d7b20 look up the current endpoint's
VLocation/computer, not a login grant. At 127.0.0.1 the generated computer exists
with zero systems. Both default work budgets are zero; successive visible
admitted ticks reach the terminal Success path. Native progress division gives
the recovered integer-indefinite conversion. This is not an unavailable-home
branch. Standalone support must observe the local computer without fabricating a
remote connection, principal or trace route. Hidden/terminal/Close behavior stays
with the existing C++ task/window.

#### Remaining fixed-site births

In revision `1792877132011:57ded7a6:3`, `GenerateSpecifics` at
`0x081625e0` creates InterNIC, the stock market, Protovision, OCP, Steve
Jackson Games, Introversion, then the Uplink company. `GenerateCompanyUplink`
at `0x081622c0` places its credits computer after the test machine and before
the bank. All six added locations use `GenerateValidMapPos` at `0x08155fd0`.
It draws X before Y, rejects water and tests the one-pixel margin against
existing locations. It accepts the 33rd land candidate even if occupied.
The default location is listed. The Introversion constructor clears that flag.

| Constructor | Address | Birth facts |
| --- | --- | --- |
| Stock market | `0x0815c020` | Government, type 0, speed 20/action 9, Proxy and Monitor level 1. UserID difficulty 120. Draw one simple admin password, then add the level-10 guest account. |
| Protovision | `0x0815bc50` | Reserve the site location, then create the owning company and its ordinary services. Install the type-0 site computer with speed 30/action 9 and a fixed password at difficulty -1. |
| OCP | `0x0815b950` | Type-2 company size 20, growth 10, alignment -30. Initialize stock before adding its type-0 computer, then register an untargetable mailbox at that computer. |
| Steve Jackson Games | `0x0815b650` | Same construction sequence as OCP, with size 3, growth 1 and alignment 0. |
| Introversion | `0x0815ae30` | Same company and mailbox sequence, with size 10, growth 50 and alignment 0. The computer draws a complex password at difficulty 30. |
| Uplink credits | `0x0815ee60` | Untargetable type-0 site with default trace fields. |

All six computers are untargetable. The three fixed companies use selected
stock initialization. InterNIC `0x0815cb20` and the Uplink public `0x08161640`,
internal `0x0815f5e0` and test `0x0815efb0` constructors also call
`GenerateValidMapPos` before their local setup. The bank constructor
`0x08157500` calls `GenerateLocation` `0x081564c0`, which draws the position,
then four `RandomNumber(1000)` values in reverse displayed order.
`BankComputer::BankComputer` `0x081096f0` draws the cursor with
`RandomNumber(999999)` before the separate administration password.

In Linux x86 revision `1792877132011:57ded7a6:3`, `GenerateProtoVision`
calls `GenerateCompany` `0x0815a770` with type 2, size 20, growth 10 and
alignment 0. The site location is already in the placement index. The
ordinary constructor builds the public server, Internal Services, mainframe,
LAN and one access terminal, creates an untargetable mailbox at public
access and calls `Grow(0)`. The fixed-site constructor sets a temporary
director, then appends the site computer. `GenerateRandomWorld`
`0x0815abb0` later selects the director and administrator through its
ordinary officer loop. Full standalone opening calls the same selected
company services as its ordinary company births, then fills both officers
in the ordinary phase. The [opening check](../../tests/financial_opening.cpp)
verifies location reservation, computer order, stock and provider selection.

The selected opening leaves those five locations out of bootstrap and places
them with these draws during services. It uses the portable generator and
redraws a generated address that matches an existing host. Native
`World::CreateVLocation` `0x08170aa0` inserts the generated address without an
explicit retry. The fixture checks constructor-relative draws from one seed,
including a water rejection.
Actor preparation places Government and the later fixed mailboxes before
Player, preserving their captured addresses. In full opening, Protovision's
mailbox follows Government and precedes OCP.
[Standalone contract](../content/world.md#fixed-services-during-session-opening)

#### Remaining fixed-site screens

`MessageScreen::MessageScreen` `0x08110c60` initializes its next page to
−1 and its message and button fields to null. The following constructors
each supply a single message without setting a button caption or next page:

| Site | Constructor | Initial page |
| --- | --- | --- |
| OCP | `0x0815b950` | Monitoring notice with public directives and a classified entry. First appended page. |
| Steve Jackson Games | `0x0815b650` | Seizure notice with a connection-logging warning. First appended page. |
| Uplink credits | `0x0815ee60` | Development credits with team names and production statistics. Explicit page 0. |

The Steve Jackson Games constructor supplies the warning through the caption.
It installs no special log callback. Connection logging remains a separate
runtime contract.

The [standalone public-service controller](../../src/app/public_service_page.cpp)
routes the three [fixed-site notices](../content/authentication.md#fixed-site-notices)
from saved roles. The catalog uses original captions and the recovered
subjects. Each page has no onward action and uses the normal connection log.

`WorldGenerator::GenerateProtoVision` `0x0815bc50` appends the fixed
password challenge at page 0. Acceptance opens page 1 at security 1.
Its menu leads to generic screen type `0x23` at page 2 and an Introversion
address hint at page 3. The hint acknowledgement returns to page 1.
Page 4 uses generic type `0x24`. `RemoteInterface::RunScreen` `0x080ae120`
dispatches those generic types to separate game controllers.

| Function | Observed behavior |
| --- | --- |
| `ProtovisionScreenInterface::Create(ComputerScreen *)` `0x080aa180` | Reveals the page 2 briefing over 5,000 ms, then `NuclearWarStart` `0x080aa150` reveals the launcher caption over 1,000 ms. The launcher callback at `0x080aa550` resolves the same location's computer and opens page 4. |
| `ProtovisionScreenInterface::ReturnKeyPressed` `0x080aa600` | Uses the generic screen's configured next page, which is 1. |
| `NuclearWarScreenInterface::Create(ComputerScreen *)` `0x080a7e50` | Presents a separate full-window map with eight selectable markers. `ClickLocation` `0x080a8520` queues a visual event and plays its cue. Return at `0x080a7c30` does not close it. |
| `NuclearWarScreenInterface::CloseClick` `0x080a8390` | Queries special mission 11. When incomplete, sets bit `0x800` at World `+0x2d4` and publishes one Uplink news article. It then disconnects and resets the Player connection and runs the local page. Later closes skip the bit change and article. |

`PlotGenerator::PlayerCompletedSpecialMission` `0x08143f20` reads that bit
from its own `+0x270` field at World `+0x64`. `CompanyUplink::CreateNews`
`0x08103730` stamps an unset article date with the current world date and
prepends the article. In Linux x86 revision `1792877132011:0c9fe5fc:47`,
the marker callback allocates and timestamps an event before appending it
to the screen's presentation list. Repeated clicks on one marker each add an event and
request `sounds/zap.wav` through the mounted resource system. A click
does not mark the special mission complete.

`PlotGenerator::GetSpecialMissionsCompleted` `0x08143f40` returns the complete
mask. `GameObituary::Evaluate` `0x0805c430` copies it to the obituary. The
`News` constructor `0x08106a40` initializes type 0 and single-space data fields.
The close callback supplies headline and details without changing those fields.

The [standalone game server](../content/authentication.md#protovision-game-server)
routes the saved difficulty −1 challenge through the shared password controller.
The briefing, hints, and the exercise use original captions and an abstract
signal grid. Each click starts a separate 1,200 ms pulse on the UI clock
and requests the mounted cue. The pulses consume no session RNG.
Completion sets bit 11 in the existing saved mask and prepends the dated news
recipe with the checked disconnect. The default rule preserves the native
first-close condition. A selected replacement can decline completion.

`WorldGenerator::GenerateIntroversion` `0x0815ae30` installs a welcome at
page 0, a captured difficulty-30 password challenge at page 1 and
the authorized project menu at page 2. The six topic rows, in order,
open pages 3, 4, 5, 6, 8 and 7 at security levels through 10. Each
topic page acknowledges back to page 2. The world location is unlisted.

PasswordScreen update and acceptance at `0x080a98e0` and `0x080a9780` sample the
field and follow its configured page on an exact match. They set Admin/1 and
append the password-accepted log. Menu creation at `0x080a4830` dims rows whose
required level is lower than the current level. See the [shared password and
menu evidence](password-administration.md). The [standalone
notebook](../content/authentication.md#introversion-notebook) maps the six topics
in constructor order to a distinct menu and original captions. The selected
authentication rule owns the threshold, and C++ owns the page transitions.

These constructor and dispatcher reads used Linux x86 revision
`1792877132011:57ded7a6:3`.

#### Stock market browsing

`WorldGenerator::GenerateStockMarket` `0x0815c020` creates a welcome at
page 0 and an entry menu at page 1. The menu offers Log in (page 4), New User
(page 2) and Information (page 0), each at security level 10. The welcome
explains that the guest name and password are both `guest` for browsing and
that trades require a registered account. `MenuScreenInterface::ClickMenuScreenOption`
`0x080a5060` opens the configured page on the same computer.
`MessageScreenInterface::Click` `0x080a59e0` and `ReturnKeyPressed` `0x080a5890`
follow the welcome's configured next page back to the menu. This path changes
only the displayed page.

Page 4 has a UserID challenge with difficulty 120. Authentication opens page 5.
Its shares option admits security level 10 and goes to page 7. Its
administration option requires level 1 and goes to page 8. The stock list uses
mode 1, returns to page 5 and opens the selected company's detail at page 11.
Account registration takes the separate page 2 route through
`ScriptLibrary::Script12` `0x08061e00`. Successful registration adds an account
record and gives the player its access code and link.

`SharesListScreenInterface::Create` `0x080b0f30` reads the world's company
tree. `RecursiveConvertToDArray` `0x080b23b0` visits root, left and right.
The list keeps company types 1 through 3 in that order and supplies 14 rows.
`ApplyFilter` `0x080b0c00` lowercases the company name and search text and
keeps substring matches in list order. `ShareDraw` `0x080b1980` reads the
current share price and monthly percentage change. It consults the player's
holdings at security levels below 10.

`Company::GetSharePrice` `0x08102830` uses the recorded month at `+0x34`
when its argument is -1. `GetShareChange` `0x08102790` compares that price
with the previous month's quote, wrapping January to December. A zero
previous quote gives zero percent. Otherwise it subtracts the signed
32-bit quotes, scales the difference by 100, divides by the previous quote
and truncates toward zero using the x87 control word. `ShareClick`
`0x080b1eb0` opens the detail route and passes the selected company to
`SharesViewScreenInterface::SetCompanyName` `0x080b2fd0`, which snapshots twelve
monthly quotes for that company. In Linux x86 revision
`1792877132011:0c9fe5fc:47`, `SharesViewScreenInterface::Create` `0x080b2a10`
registers a passive chart before testing eligibility for trade controls.
`DrawPriceGraph` `0x080b36c0` plots those captured quotes at evenly spaced
positions, with the newest on the right. It wraps the month index and labels
the vertical axis at 0 and 150. The detail lists the last saved month first with the
current world year, walks backward through the months and labels wrapped months
with the prior year. Verified in Linux x86 revision
`1792877132011:57ded7a6:3`. The standalone
[quote pages](../content/authentication.md#stock-market-quotes) use the
shared Desktop login and a distinct list, history and chart layout.

#### Stock market registration

`WorldGenerator::GenerateStockMarket` `0x0815c020` adds the registration
option to public page 1 with a security threshold of 10. Page 2 is a dialog
with a Name field and two password fields. Cancel returns to page 1. Submit
calls `ScriptLibrary::Script12` `0x08061e00`. A password mismatch reports an
error before any mutation. On equality the script truncates the Name and
password to 32 bytes each, then adds a record with those fields and security
3 to the current computer. `RecordBank::AddRecord` `0x0811c480` passes it
directly to the list without a Name lookup. `Record::AddField` `0x0811c9d0`
copies empty strings as field values.

`DialogScreenInterface::Create` `0x08097a80` puts the configured captions
in the editable buttons. The Name button starts with a prompt as its
value and the password buttons start empty. Making a button editable
leaves its caption unchanged. `ScriptButtonClick` `0x08098820` dispatches
the submit script without checking for empty fields. Submitting the
untouched form stores the Name prompt and an empty password. Clearing
the Name also reaches the script, which takes matching passwords as its
acceptance condition.

`Computer::GenerateAccessCode` `0x08109bd0` serializes the credentials in a
128-byte buffer. `Agent::GiveLink` `0x08100cf0` prepends the market address
when missing. `Agent::GiveCode` `0x08101540` keeps an identical code and
replaces an existing code at that address when the parsed account Name
matches. The script then grants security 3 to the entered Name and opens
confirmation page 3. Its acknowledgement leads to authenticated menu 5.
Later UserID login queries Name and Password together through
`RecordBank::GetRecordFromNamePassword` `0x0811d7c0`. The equality terms
in `GetRecords` `0x0811cfe0` compare the stored and queried strings with
`strcmp`, including empty values. `GetRecord` `0x0811d590` returns the
first exact match in bank order. Standalone
[market registration](../content/authentication.md#stock-market-registration)
uses the role-scoped canonical account bank for these cases. The standalone
form supplies an original initial Name caption and clips the 32-byte limit
at a UTF-8 boundary.

#### Stock market administration and trading

Menu 5 admits security levels at most 1 to administration page 8. Its Logs option leads
to page 10, which reads the market computer's logs and returns to page 8.
Done returns to menu 5. The constructor also creates Records page 9 with
Return to page 8. Page 8 has no option targeting page 9. The standalone
[administration menu](../content/authentication.md#stock-market-administration)
maps the Logs and return paths to the shared Desktop controllers.

`SharesViewScreenInterface::Create` `0x080b2a10` installs trading controls
only below security 10. `BuyClick` `0x080b3590` and `SellClick` `0x080b34f0`
pass +10 and −10 respectively to `Player::TradeShares` `0x08165e50`, then
refresh the displayed position. The player's company-keyed holdings store
two signed integers, quantity and total paid. `UpdateStatus` `0x080b27e0`
uses the current quote times quantity as the position value and subtracts
total paid to show profit.

Buying checks the aggregate balance against the current quote times quantity.
`Person::GetBalance` `0x081642c0` sums the linked account list.
An accepted buy increases quantity and total paid and debits the same cost
through `Person::ChangeBalance` `0x08164610`, which uses the selected entry
in that list and can generate an overdraft fine. A sell with positive holdings
credits the current quote times the sold quantity and reduces total paid in
proportion to the retained quantity. The x87 sequence at `0x081660be` through
`0x081660ed` computes `paid × (1 + delta / held)` and truncates toward zero.
A full sale retains a zero position entry. Trade quantity products and
balance deltas use signed 32-bit machine arithmetic. The standalone
[trade rule](../content/authentication.md#stock-market-holdings-and-trades)
uses these arithmetic and account boundaries.

The registration, administration and trade reads used the pinned Linux x86
program at revision `1792877132011:57ded7a6:3`.

## Mapping into the next implementation

The following are required integration decisions, not active APIs or saved fields:

- Add a selected `org.hackerelite.base:world.initialized-computers` initializer
  with initialize as its game boundary. Lua owns raw names/owners, native initial
  fields/accounts, resource paths, password parsing/draws and semantic roles.
  C++ supplies captured session/profile/account/date facts and validated
  company/computer/system/record declarations. Activate through ContentSet;
  provider errors must not resume a hardcoded adapter or default initializer.
- Retain one canonical SessionComputer/RecordBank per address. An independent
  initialized_world preparation/role fact can reference those computers; it must
  not contain a second bank or security override. Unknown, known-empty and known
  role references need explicit saved semantics. Keep ordinary/population/social
  preparation independently known; adding fixed metadata cannot mark an unknown
  ordinary world generated or rerun existing providers.
- Extend codec/storage structurally in a new body. Older bodies decode the new
  fact as unknown without rules or writes. Selected opening preparation fills
  only missing initialized facts using the retained dataset reader. Preserve
  known hosts/locations, companies, computer banks/IDs, codes, finances, mission
  boards and queue phases. Do not redraw bank addresses/numbers or manufacture a
  historical Created value. Specify any new-world ordering/RNG changes explicitly.
- Make authentication, credential discovery, HasAccount route observations,
  security descriptions, reset traversal/publication and Proxy work consume the
  same canonical facts. Fixed TYPE-0 roles must retain their own permissions and
  controllers, instead of accidentally becoming academic or ordinary file hosts.
  A known-absent selected role must not revive a legacy IP fallback. The local
  tool path needs a local description and safe publication, not a fake connection.
- Keep physical files and financial data with their existing owners. Support
  bank customer credentials without inventing an admin record. PasswordScreen
  secrets, additional bank customers and further fixed services remain separate
  domains until their mechanisms are implemented. Do not infer their presence
  from an account or screen title.

The initializer, typed preparation fact and combined C++ authority publication
must be specified in CONTENT_PACKS with their actual hosts, roles, schema and
runtime change when implemented. No Lua UX behavior or presentation host is
needed. Company/name-list configuration remains the existing Lua contract.

Default checks must compare independent account fields/password/RNG and supported
creation/reset order, distinguish member 5 from customer 3, and retain Guest
absence. Custom checks must replace initialized metadata and password sources
without fallback. Combined checks must cover missing/known/known-empty restore,
conflicts and rollback, saved IDs/flags/accounts, route tracing, exposed disconnect,
periodic re-enablement and authenticated UI behavior after a fresh process. Local
zero-system Go, built-in remote partial disables and changed active providers
must use the real task/window before MS8d3b2 can close.

<a id="ms8d3b2b1-role-storage"></a>

## Role storage

The [storage contract](../content/records.md#initialized-computer-role-storage)
implements only the independent preparation/reference portion of this mapping.
Body 20 stores null, prepared-empty or sparse initialized roles. Each reference
uses the existing canonical SessionComputer/RecordBank; no second security,
account, physical-file or financial owner is introduced. Localhost requires the
gateway role. The player's bank role must reference the existing financial bank
address, and initialized roles cannot alias each other or academic/social roles.
These reference checks are standalone integrity decisions, not recovered native
Lua APIs or hardcoded names. Role spellings are independent of raw/display names.

The recovered public TYPE-0 server needs an explicit exception to the older
company public-host TYPE-1 restriction. Body 20 permits the same-owner canonical
computer referenced as uplink-public, without granting that status to other
TYPE-0 computers. Physical local files stay with SessionGateway. Existing host
metadata, bank IDs/fields, credentials, flags and RNG remain ordinary saved data.
The codec never inserts a missing Created field or runs an initializer.

Bodies 1..19 leave this phase unknown on pure inspection. Current output uses
body 20; missing fields, unsupported role keys/shapes/types, duplicate keys or
addresses, dangling references and role conflicts reject. The selected initializer
is still pending under MS8d3b2b2, followed by b2c authentication/reset/UI roles and
real local/built-in tool integration. No pack/VM/catalog change is needed for
this storage-only step. Existing Lua company naming remains configurable through
resource paths or replacement tables, with no C++ token pool or fallback.

All six selected local checks passed: session-record-contract, session-record-probe,
session-storage-contract, session-storage-probe, mission-board-contract and
company-world-contract. The focused targets built successfully. Changed Markdown
links/anchors and Python syntax also passed validation.

The codec checks cover unknown/empty/sparse/six-role round trips, canonical bank
IDs and deleted-ID gaps, credentials and raw fields, missing Created, preserved
RNG/date/files/finances and malformed/legacy boundaries. Storage checks cover
failure/stale-save rollback and repeated fresh-process inspection/saves, retaining
the private original slot. The company-world check also exercises alternate name
resource paths and Lua-authored names. These checks establish storage and existing
configuration behavior, not live initialized authority, native startup/RNG or
UI/tool parity. The pinned Ghidra recovery above is reused; this step adds no new
native behavior claim or analysis mutation.

<a id="ms8d3b2b2-selected-initialized-candidates"></a>

## Selected computer initialization

The selected world.initialized-computers boundary now prepares owned candidates
through initialize(new_world), with the [authoring API](../content/records.md#selected-initialized-computer-candidates).
Lua chooses raw identities, company/service metadata, computer/security fields,
record-backed accounts, roles, resource keys, password parsing/draws and raw Created.
C++ supplies captured facts, bounded source/RNG operations and declarations scoped
to existing physical hosts/new canonical computers. It validates the whole copied
state and returns it without live publication. Known phases skip activation and
resources; changed providers do not refill known-empty preparation. Errors and
cancellation publish nothing and do not resume an adapter/default provider.

This slice rechecked the same exact project/program, x86/gcc metadata, image base,
6710 functions, analyzed state and SHA-256 recorded above. Read-only responses keep
revision 1792877132011:770c9b27:4 with no unsaved changes. Manager still reports the
known basename/full-path doctor mismatch; exact MCP identity independently matches.
Date::GetMonthName 0x081215b0 indexes twelve-byte rows from base 0x08205c94 plus
one-based month times 12. Raw bytes 0x08205ca0..0x08205d2f contain January through
December in full English. Lua uses those spellings with the recovered GetLongString
format for newly declared registered accounts in new worlds. Restored unknown
Created remains absent, and existing canonical records are never edited.

GenerateCompanyUplink 0x081622c0 calls CompanyUplink::CompanyUplink 0x08103ca0,
which invokes Company::Company 0x081031f0 and sets the raw name Uplink. The base
constructor clears +0x178/+0x17c/+0x180/+0x184 metadata. Existing recovery maps size
and TYPE to the first two offsets. Missing supported owners use zero metadata;
the standalone mailbox/public-host references explicitly describe supported
services rather than preserving native Unlisted sentinel strings. Known company
metadata is retained. Internal/InterNIC generators were reread to confirm the
UserID versus separate PasswordScreen distinction and the recorded systems/accounts.

Default preparation declares Gateway, InterNIC, Uplink public/Internal/test and
the existing player bank in that supported order. It preserves known canonical
computers and creates missing ones only at existing hosts; ordinary/population/
social phases, host locations/display recipes, records/IDs, physical banks,
finances, saved codes, missions and schedules remain intact. The only included
complex-password draw creates Internal admin. Member/customer passwords come from
registration at Security 5/3 respectively, and test admin remains rosebud/1.
Gateway/InterNIC/public have no RecordBank accounts. The bank gains no administrator
record or duplicate financial account. Its and InterNIC's separate PasswordScreen
secrets remain unmodeled. This checkpoint stored zero login_difficulty for both
nodes; the bank customer UserID was subsequently recovered and corrected below.

Base 0.158.0/runtime v152 introduce initialized-computers-v1 with 34 behaviors/
modules, 69 exports and 36 runtime files, all null schemas. Body 20 and English
1289 messages remain unchanged; the pack guide records the changed selection SHA.
The C++ host contract has no raw name/password path/pool or fallback. Alternate
Lua paths and table-supplied custom names/owners/metadata/roles are checked.
This adds candidate preparation only. Opening activation, authoritative login/
credential/security/reset observations, role-aware UI and local/built-in Proxy
work remain MS8d3b2c. Startup order and omitted native draws remain standalone
adaptations, not full native RNG parity.

Local macOS verification built the focused targets and passed
initialized-computers-contract, company-world-contract, session-record-contract,
behavior-selection, gameplay-pack-contract and gameplay-pack-probe. The new check
uses 104 independent Python password/RNG vectors, exact native account/system/date
expectations, all month names, custom metadata/RNG and source paths/cache, known/
empty/existing-bank preservation, scoped failure/rollback/cancellation and a second
process under a broken changed provider. Fresh inspection retains saved bytes and
timestamps. Existing pack checks cover resolution/feature/runtime identity, while
the codec check retains legacy/malformed/storage boundaries. No native execution,
live opening, visual/audio/tool parity, other OS or hosted CI is claimed.

<a id="ms8d3b2c1-core-initialized-authority"></a>

## Core initialized authority

The [core contract](../content/authentication.md#initialized-authority-and-known-absence)
now connects the saved initialized phase/roles to WorldAuthentication and
WorldSecurity. Authentication copies the role map beside its canonical computer/
account snapshot. initialized_known/computer_role observe that captured target
during all four authentication exports. Description-only security observations
carry the same known phase/role with canonical facts and are cleared after the
synchronous call. Module-time and out-of-phase hosts still reject.

Default Lua reads canonical credentials before any compatibility adapter. A known
phase disables profile/test-IP fallback even when empty, and known absence without
canonical facts emits no legacy security description. uplink-internal/uplink-test
permissions follow their roles before generic TYPE dispatch, retaining the native
TYPE-0 services. Raw names/display text and fixed IPs do not select those canonical
permissions. Unknown older phases retain the existing compatibility path until
selected opening preparation is activated. Custom authentication/connection and
security providers can inspect the same phase/roles and choose different outcomes.

This step rechecked /Linux/uplink.bin.x86, x86/gcc/base 0x08048000, 6710 functions,
analyzed state and the pinned SHA-256 above. Read-only function responses retain
revision 1792877132011:770c9b27:4 with no unsaved changes. Agent::HasAccount
0x08101b70 rereads remembered codes against the live RecordBank and chooses minimum
valid Security; this confirms customer/member route observations at 3/5, with no
gateway/Guest record inferred. Computer::ChangeSecurityCodes 0x0810ac40 again
confirms fixed supported TYPE-0/8 re-enablement without password rotation or a true
lost-login result. No binary mutation or native execution was performed.

Session security/reset preparation now forwards all six initialized role strings.
Canonical records, derived descriptions/trace and copied authentication authority
continue through the existing checked transaction. Flag/reset publication preserves
RecordBank addresses/IDs and valid fixed-service grants. External role/preparation
changes fail the authority comparison used by authentication, credential tools and
security commands. Restoring edited bytes cannot revive a grant after observation
has revoked its epoch. No mutable role operation or second credential table is added.

Base 0.159.0/runtime v153 introduce authentication-v5/security-v7 host semantics
with unchanged exports, 34 providers/modules, 69 exports, 36 runtime files, null
schemas, body 20 and 1289 English messages. The former v4/v6 feature tags reject;
saved gameplay metadata remains diagnostic and structural decoding is unchanged.
The pack guide records the new resolved selection fingerprint. This core change
does not activate the initializer during opening or route the C++ service pages.

Focused macOS targets built, and eight selected checks passed:
initialized-authority-contract, world-authentication-contract, world-security-contract,
session-system-security-contract, session-security-reset-contract, behavior-selection,
gameplay-pack-contract and gameplay-pack-probe. The new scenario exercises default
canonical login/credentials, fixed-service permissions and relocated role references,
known-empty adapter suppression, selected auth/connection/description/reset roles,
HasAccount {-1,3,5}, atomic flags/description/access, saved breach recurrence,
exposed-route disconnect, stable banks/credentials/RNG and stale role scopes.
A second process reopens under a broken changed initializer and retains exact
saved bytes/timestamps while canonical login/permissions still work.

The scenario invokes validated disable/publication mechanisms directly; it is not
a Proxy task/window acceptance result. Opening activation, role-based C++ domain/
page routing, local observation without a fake connection and real default/custom
local/built-in tool/UI/saved continuation remain MS8d3b2c2/c3. Native startup/RNG,
visual/audio/physical parity, other OS and hosted CI remain unverified.

<a id="ms8d3b2c2-role-routing-local-tool-and-opening"></a>

## Role routing, local tool and opening

The [opening/tool contract](../content/authentication.md#initialized-opening-and-local-tool-routing)
now activates selected initialized preparation after company/population/social
preparation when the application supplies its world source. New worlds receive
new_world=true. Restored missing phases preserve unknown historical Created data;
known phases skip selected execution/resources, including changed broken providers.
Preparation/publication remains atomic and restore does not save implicitly.
Tools with no world source may retain unknown initialized facts.

The responding project/program identity, pinned SHA-256, x86/gcc/base, analysis
state and revision were rechecked without mutation or native execution.
ProxyDisable::GoClick/Tick 0x080d8080/0x080d7b20 again resolve the current endpoint's
real computer and NumSystems, then BeginTrace, terminal Success and timer handling.
The local zero-system result comes from this real computer, not an unavailable
endpoint or synthetic remote route. Full native startup order/draws remain outside
the supported subset.

C++ now binds Internal Services/test/public pages through initialized roles before
TYPE dispatch. Internal Services board/Contact/Help/market/gateway-catalogue guards
use the same role binding, while selected Lua still owns permissions. Known absence
suppresses fixed-IP routing; only an unknown phase retains compatibility dispatch.
Help control IDs use the captured actual address. The physical gateway remains
the owner of files/hardware, separately from its canonical local computer.

GameSession::securityComputer observes the known canonical gateway at the sole
localhost route with live matching authentication/security authority. It creates
no SessionSecurity::Connection. Checked local flag changes use the existing copied
world, selected description/evaluation and atomic authentication publication.
Base 0.160.0/runtime v154/security-v8 extend evaluation to a singleton route only
for trace-request/systems-changed. Other events still require remote routes.
Local publication rejects caught outcomes, nonzero remaining time or remote
trace/monitor progress; custom next_update/RNG remain selected candidates. The
default action-zero computer stays quiescent. No selected error silently invokes
a default provider. Provider/export/file counts, null schemas, body 20 and English
message count remain unchanged.

Focused macOS targets and the app built successfully. Eighteen selected checks
passed. CTest covered initialized-computers-contract, initialized-authority-contract,
proxy-disable-task-contract, company-world-contract, world-population-contract,
social-security-world-contract, world-security-contract, behavior-selection,
gameplay-pack-contract, gameplay-pack-probe, mission-board-page-contract,
help-page-contract, software-market-page-contract, gateway-catalogue-page-contract,
startup-routing-contract and session-startup-contract. The Internal Services
and test-machine drivers also passed their named default Desktop scenarios.

The added checks cover missing/new/known/known-empty opening and rollback;
unchanged saves and unknown historical Created; real local default/custom Proxy
windows and flags without a grant/connection; local custom trace/RNG rejection;
canonical Internal remote work; and relocated Internal login, mission visibility
and Help control identities. Existing Proxy restart checks retain saved flags
without a transient task. The selection probe confirms the v154 fingerprint in
the pack guide. Mechanical fixture edits only update base/security requirements.

Full default/custom initialized Desktop login, credential/tool work, exposed
disconnect, saved restart continuation and periodic re-enablement remain c3.
The parent initialized/tool slices stay open. Native execution, full startup/RNG,
retail visual/audio/physical parity and other-OS/hosted-CI results are not claimed.

<a id="ms8d3b2c3a-supported-initialized-ui-and-recurrence"></a>

## Supported initialized UI and recurrence

The initialized-service-journey-contract selection reuses the real Desktop journey
controller with new initialized scenarios. Synthetic fixtures install Proxy Disable
v5 and Password Breaker v1 and supply discovered ordinary links. They retain the
normal session clock, selected work budgets, canonical systems and trace policy.
Internal Services work uses forty actual relays selected through map controls,
then the real target; exact control activation avoids overlapping generated icons.
This is not a physical-pointer or native full-startup timing comparison.

The default path uses the selected base initializer and reset rules. The custom
pack changes raw initialized metadata, its password resource path, the test admin
password and recurring reset behavior. Its sweep enables Internal systems and
changes the test credential with the session RNG; disconnect intentionally makes
no reset, and recurrence uses four hours after an initial one-hour deadline.
These are declared custom differences, not recovered default behavior.

The scenarios cover local/public/test/Internal work and real terminal captions,
member login at Security 5, test password discovery/login at Security 1, exposed
versus unexposed disconnect and repeated periodic policy. Fixed Internal/customer
bank addresses, IDs and credentials are checked throughout. Bank Finance entry
covers canonical Go setup and cancellation only. The current bank account dial
uses a direct route; generic bank map entry and InterNIC pages are unavailable in
Desktop. Full bank/InterNIC tool journeys remain c3b/c and keep the parent open.
Their entry controllers need native recovery; no account auto-login or fabricated
successful attack is introduced here.

A fresh process selects a broken changed initializer with all world phases known
and source callbacks that throw if read. It checks the complete saved record,
fixed banks, test password and deadline before UI work. Three controlled recurring
boundaries compare full record hashes, including RNG and ordered events, against
the uninterrupted projection. Continued UI work checks selected credential
validity, discovery, member access and disabled flags without rewriting saved
bytes or timestamps. The saved recurring rule remains active; initialization is
not replayed. No VM or record schema changes are needed by this acceptance check.

Local macOS verification built mission-journey-contract without warnings. The
mission_journey.py --initialized driver passed both named initialized-default
and initialized-custom scenarios, including their fresh processes. The registered
initialized-service-journey-contract command and security/extended labels were
checked with CTest discovery. Existing ordinary, academic and reset fixture payloads
were compared against HEAD; they are unchanged apart from ZIP timestamps. No other
paid journey matrix was repeated because its inputs and controller code are
unchanged. Native execution, retail visual/audio/physical parity, other OS and
hosted CI remain unverified.

### Remaining public service entry

[Password administration](password-administration.md) now records the independent
secret/difficulty storage and bank three-child parent contract. Live password
preparation and administration entry remain separate from the public routes below.

A further read of GenerateInterNIC 0x0815cb20 confirms welcome MessageScreen 0
leading to MenuScreen 1. Its public Browse/Search row leads to LinksScreen 2;
Admin leads to separate PasswordScreen 3 with difficulty 70, then admin MenuScreen
4 and logs 5. No RecordBank account is created for these public entry pages.

GeneratePublicBankServer 0x08157500 constructs public MenuScreen 0 with About Us,
Create New Account, Manage Existing Account and Administration, targeting 1/4/2/6.
Customer UserIDScreen 2 has difficulty 100 and leads to account MenuScreen 3.
Admin PasswordScreen 13 has a distinct generated complex secret and difficulty
300, separate from those customer credentials. The earlier canonical bank
login_difficulty=0 placeholder differs from that customer screen. The correction
below retains known-fact compatibility while supplying 100 for missing banks.
Full public/admin/search/account operations are not established
by the initialized Proxy acceptance above.

## Bank customer UserID correction

GeneratePublicBankServer 0x08157500 was reread in the pinned project/program.
The same x86/gcc language and revision 1792877132011:770c9b27:4 were returned,
without unsaved changes. Its customer UserIDScreen at page 2 receives difficulty
100 and leads to account menu page 3. The distinct admin PasswordScreen at page
13 receives a generated complex secret and difficulty 300. No native execution
or analysis mutation was performed.

The selected default world.initialized-computers Lua declaration now sets the
missing player bank's login_difficulty to 100. This corrects the earlier zero
placeholder; it does not model the separate admin screen or add a bank UI flow.
C++ credential observations still read the canonical field without an override.
Known preparation and existing computers, including older zero values, remain
unchanged. The correction adds no RNG draw, credential rotation, migration or
second account owner. Replacement initializers retain the existing public API.

See [public company, bank and InterNIC entry](../content/authentication.md#public-company-bank-and-internic-entry)
for current routes and permissions.

Focused macOS targets built and five selected checks passed:
initialized-computers-contract, initialized-authority-contract, behavior-selection,
gameplay-pack-contract and gameplay-pack-probe. The initializer retains its 104
independent password/RNG vectors with native bank difficulty 100, custom difficulty
17, older known/missing-phase zero preservation and exact fresh-process saved
records under broken initialization. Canonical credential checks observe new 100
and saved zero directly. The pack probe confirms the new content fingerprint.
Mechanical fixture changes only update base-version requirements. The preceding
0.160.0 Desktop journeys were not repeated for this metadata correction; they did
not exercise bank customer UserID. No bank screen flow, native execution, full
startup/RNG, retail raster/audio/physical input or other-OS/hosted-CI parity is claimed.

## Public bank and InterNIC entry

The next C++ controller now implements public entry independently of a login
principal. The current Ghidra project/program, x86/gcc/base, analyzed state and
pinned SHA-256 were verified again. Manager doctor still reports the known
basename/full-path mismatch; exact MCP project/program and metadata independently
identify /Users/alex/Uplink.gpr and /Linux/uplink.bin.x86. No native execution or
analysis mutation was performed. Function responses retain revision
1792877132011:770c9b27:4 without unsaved changes.

| Native function | Entry contract |
| --- | --- |
| WorldGenerator::GenerateInterNIC 0x0815cb20 | Welcome MessageScreen 0, InterNIC / InterNet Information Center, native welcome body and OK to page 1. Menu 1 has Browse/Search to 2 and Admin to 3, both security 10. |
| WorldGenerator::GeneratePublicBankServer 0x08157500 | Public MenuScreen 0 uses the raw company title and Welcome to our Online Banking Server. Ordered About Us / Create New Account / Manage Existing Account / Administration rows target 1/4/2/6 at security 10. |
| RemoteInterface::RunNewLocation 0x080aed20; Create 0x080aea40 | Retire the old page, set Guest/security 10 and current page zero, then create it. Running/private admission is separate. This transient Guest identity is not a RecordBank account. |
| RemoteInterface::RunScreen 0x080ae120 | Reject another connected computer; retire the old page, collapse expanded map, create the target interface and restore task visibility. |
| MenuScreenInterface::Create 0x080a4830 | Titles at 80,60 / 80,80; icon/text rows move from -350,120+30i / -300,115+30i to 100,130+30i / 140,125+30i. Two rows arrive at 500/1000 ms; four at 250/500/750/1000 ms. Security above the threshold dims/disables; Guest 10 admits these public rows. |
| MenuScreenInterface::ClickMenuScreenOption 0x080a5060 | Icon/text identities encode row, next page and the same computer. Movement completion is not a callback guard. |
| MenuScreenInterface::DrawMenuOption 0x080a5170; button_assignbitmaps 0x08053400 | Text uses font 7 and MenuText at y+20 without a hover color/background. Filename-based normal/highlight/pressed menu images each receive alpha 0.85. |
| MessageScreenInterface::Create 0x080a5400; ReturnKeyPressed 0x080a5890; Click 0x080a59e0 | Passive headings, body at 50,120,400,245 and a 2000-ms reveal. OK gives 40x20 at 300,370. Return and click immediately target page 1 independently of reveal. |

[PublicServicePage](../../src/app/public_service_page.cpp) owns the public bank
menu and InterNIC welcome/menu. Desktop binds known initialized roles before
legacy compatibility, preserves the chosen map/link route, and publishes connection,
header/map state and prepared controls only after the new frame succeeds. InterNIC
welcome-to-menu replacement also collapses the map. Revision, route, preparation
and the published access epoch bind callback lifetime. Reconnecting to the same
address does not revive an old page. Dialogs retire with their page.

Known absence suppresses old fixed-address service routing. Unknown phases retain
their explicit compatibility path; mutation still requires canonical computers.
Bank titles format the canonical raw company through a catalog argument, so Lua
names remain authoritative rather than being inferred from captions or a fixed
Uplink name. Existing selected connection admission still owns running/private
outcomes. Entry creates no authentication grant, finance identity or new saved fact.

Nineteen public-service.internic/public-service.bank English catalog IDs add the
native captions/tooltips and parameterized bank title, for 1308 messages. This is
C++ UI/navigation with catalog additions, not a Lua UX behavior. Base 0.161.0,
runtime v154, providers/exports/files, feature tags, null schemas, body 20 and
resolved gameplay identity are unchanged. The selection probe retains the pack
guide's 0.161.0 SHA-256. Retail resource selection remains separate.

Public entry does not implement its bank About/Create/Manage/Admin or InterNIC
Browse/Admin destinations. Their native identities stay enabled, with explicit
unavailable feedback that retains the current page and world/access state. Finance
continues to use its separate owned-account route/menu. PasswordScreen secrets,
financial/account mutation and InterNIC search/discovery remain separate work.
Full bank/InterNIC Proxy, reset and fresh-process acceptance remains c3c.

Local macOS verification:

- Built hacker-elite, public-service-entry-contract, desktop-contract,
  bank-contract, base-catalog-contract and internal-services-contract.
- Ran tests/public_service_entry.py with the contract binary, ICU/base paths,
  --capture and --retail pointing to the extracted GOG dataset. Synthetic default,
  Lua-name, catalog, relocated/unknown/empty-role, private admission, glyph/image
  failure and retry scenarios pass. Real bank map routes retain forty relays.
  InterNIC zero-system Proxy reaches Success; bank Go checks Analyze/cost 100 and
  Close only. Encoded world records remain unchanged by entry/cancel/unavailable
  actions. Same-address reconnect rejects old controls. Menu pixel checks require
  visible text and prove unchanged text hover versus changed icon art, using both
  synthetic and retail resources. Retail bank/menu/welcome captures were inspected.
- Ran the full ctest --preset dev -R '^desktop-contract$' selection, plus named
  --frontend and --direct driver scenarios. The existing direct-logoff fixture had
  changed its route without publishing matching security authority; it now uses
  prepareConnection/commitConnection. Production guards remain intact. Full matrix
  passes after the fix. The Python/CTest watchdogs allow 420/450 seconds after an
  earlier 280-second timeout; no assertions were removed from the default matrix.
- bank-contract, base-catalog-contract and the Internal Services default scenario
  pass. The current selection probe retains gameplay SHA-256
  36073883fde487cab6a85c8f36022cee339db5ef7036d805a21e5a763c0e9440.

SDL software/dummy video/audio checks and retail asset rendering do not prove
physical input, audible output, native execution or full gameplay parity. No
other-OS or hosted-CI check was run. The following original recovery limits refer
to the initial documentation-only checkpoint, not the implemented entry checks.

<a id="ms8d3b2c3c-bank-and-internic-continuation"></a>

## Bank and InterNIC continuation

The initialized Desktop journey now includes real public bank and InterNIC map
entry through forty discovered relays. Ghidra identity was verified again against
the pinned project/program, x86/gcc/base, analyzed state and SHA-256. Manager
doctor retains its basename/path reporting mismatch. Read-only responses for
ProxyDisable::GoClick/Tick 0x080d8080/0x080d7b20, Agent::HasAccount 0x08101b70
and Computer::ChangeSecurityCodes 0x0810ac40 retain the same saved revision.
They confirm endpoint work without a login grant, zero-system completion,
remembered-code validation against the live bank, and TYPE-8 re-enablement without
password rotation. This check adds no native analysis mutation or new rule API.

The bank journey completes both tool stages, observes disabled Proxy and enabled
Monitor/trace, and retains public access without a financial grant. An exposed
disconnect re-enables the default bank through its remembered customer credential;
an unexposed disconnect leaves it disabled. Repeated breach events re-enable it
before further real tool/window work. InterNIC reaches Success through the two
zero-budget phases without adding systems, a principal or a trace. The separate
Finance setup/cancel check is retained.

The custom initializer also changes the raw Uplink company name to Lua Uplink,
which the bank title displays. Its existing custom sweep enables Internal systems
and changes test credentials but deliberately leaves the bank disabled; disconnect
remains a no-op and cadence remains four hours. Default and custom saved worlds
retain canonical bank objects, complete customer/member records, IDs and credentials.
Three uninterrupted/fresh-process record hashes now include both bank and Internal
system work, RNG and ordered events at each recurrence boundary.

A further fresh process reselects a bank-only sweep with a two-hour cadence and
no disconnect reset. It checks the original complete saved record before work,
then verifies two recurring UI continuations under the new provider. Initialization
is replaced with an erroring provider and source callbacks reject reads, so known
facts cannot be regenerated. Saved fingerprint differences remain diagnostic;
the active selection owns future rules. Both default-origin and custom-origin
records are checked without rewriting save bytes or timestamps.

The public-entry driver now explicitly saves unknown and known-empty role phases
and opens them in another process. Known-empty restoration uses an erroring changed
initializer and source callbacks that reject reads; both old public destinations
remain unavailable. Unknown restoration without a world source retains public
compatibility entry but rejects mutable Proxy work with feedback and task
retirement. A second opening supplies the selected source, prepares missing facts,
and supports canonical entry/work without inventing a historical Created value.
Complete retained records and unchanged storage are checked separately from these
deliberate missing-state additions.

These are acceptance extensions in tests/mission_journey.cpp/.py and
tests/public_service_entry.cpp/.py. Product code, base/runtime identity, APIs,
schemas, body 20 and the English inventory remain unchanged. Bank menu destinations,
InterNIC search/admin and PasswordScreen secrets remain explicitly unsupported;
they are not prerequisites for Proxy's native endpoint targeting. Social search/
edit and generated jobs are subsequent slices.

Local macOS verification:

- Built mission-journey-contract and public-service-entry-contract without
  warnings. No product code or packaging changed, so no application rebuild or
  install was needed.
- Ran mission_journey.py --initialized with named initialized-default and
  initialized-custom selections. Both complete journeys and fresh-process
  restarts pass, including three exact recurring-record comparisons and unchanged
  storage. The custom driver also passes its reselected phase. The default
  reselected phase used a retained copy of the completed fixture with the same
  changed-reset provider; both origins pass two further bank/InterNIC UI recurrences.
- After adding the post-flag bank-menu callback assertion, rebuilt the journey
  target and reran the retained default reselected phase. Both recurring bank
  menus remain usable after Proxy publication; storage remains unchanged. Earlier
  full-journey results remain valid for their unchanged work/reset assertions.
- Ran ctest --preset dev -R '^public-service-entry-contract$'. Synthetic entry,
  scope/rollback/pixel checks and fresh-process unknown/empty/missing preparation
  pass. Existing retail-asset rendering evidence from the entry slice is retained;
  this test-only extension changes no renderer.
- Changed Python drivers parse. Ordinary, academic and reset fixture payloads
  match HEAD, excluding ZIP timestamps, so those unrelated journey matrices were
  not repeated. Documentation links/anchors and complete diffs were checked.

These checks close the supported initialized-target and playable Proxy gates.
Native execution, physical input, audio and other-OS/hosted-CI parity remain
unverified. Social search/edit and broader mission families remain open.

## Verification limits

Qualified initializers, constructors/setters, registration/bank insertion paths,
name/date formatting, live account lookup and security-code branches were read
from the pinned binary. Current SessionState/CompanyWorld validation,
authentication copies and fallback rules, reset publication, opening preparation
and Proxy lifetime were inspected to identify integration changes. This is a
documentation-only recovery slice; validation is local links/anchors, provenance
and diff review. No build or gameplay suite is claimed. Native execution, full
startup/RNG, retail visual/audio, physical input and other-OS/hosted-CI parity
remain unverified.
