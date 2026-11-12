# Internal Services Help

T12a2a, 2026-11-12. Read-only recovery covers the complete Help graph and its
mail-to-self action before implementation. T12a2b implements the C++ tree and
catalogs; T12a2c adds checked receipts through the existing mail machinery.

## Native reference

The responding project is `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000`, 6,710 functions.
Program Information reports analyzed=true and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`, matching the
freshly hashed original ELF. Function reads retain saved revision
`1792877132011:770c9b27:3`, unsaved false. No annotations or native execution.

[The content ledger](internal-services-help-pages.json) records 29 reachable
pages, their exact text, ordered links and mail flags. The pages' 172 text fields reduce
to 118 distinct ASCII strings, all matched as complete NUL-terminated bytes in
file-backed ELF sections. Each unique text has a byte count, SHA-256 and matching
file/virtual addresses. Multiple matches are not assigned to individual call
sites. Generator calls establish which field owns each text. The ledger's semantic
IDs now map to C++ pages and catalogs; the runtime does not load this ledger.

| Native anchor | Address | Contract |
| --- | --- | --- |
| WorldGenerator::GenerateUplinkInternalServicesSystem | 0x0815f5e0 | Main-menu Help opens page 20 with security threshold 10; creates the complete static tree below. |
| MenuScreenInterface::Create / ClickMenuScreenOption / Remove | 0x080a4830 / 0x080a5060 / 0x080a4730 | Ordered animated icon/text rows, security dimming, same-computer destinations and owned removal. |
| MessageScreen::MessageScreen / SetMailThisToMe | 0x08110c60 / 0x081107f0 | Next page defaults -1, text/button pointers null, mail flag false; six generated pages set it true. |
| MessageScreenInterface::Create / Remove | 0x080a5400 / 0x080a5320 | Headings/body, 2000-ms reveal, Return and optional mail control; remove all owned registrations. |
| MessageScreenInterface::ReturnKeyPressed / Click | 0x080a5890 / 0x080a59e0 | Return and the labeled button take the configured next page on the same computer, independently of reveal completion. |
| MessageScreenInterface::MailMeClick | 0x080a5900 | Send the complete source document to PLAYER without leaving the page or changing its reveal. |
| Message::Message / Send | 0x08163530 / 0x08163620 | New message has no Data/links/codes; Send stamps current world date and hands it to the recipient. |
| World::GetPerson / Agent::GiveMessage | 0x08170870 / 0x081019e0 | PLAYER resolves to the live agent; append immediately and import any links/codes, which are empty here. |

## Tree and navigation

All nested menu options have security 10 and shortcut -1. These are generated
screen links, not gameplay rules or Lua navigation callbacks.

| Menu | Native page | Ordered destinations |
| --- | --- | --- |
| Help/ | 20 | Getting Started 40, Secure Connections 21, Gateway Computers 28, Security Systems 35, Main Menu 1 |
| Help/Secure Connections | 21 | Introduction 22, Call bouncing 23, Active Traces 24, Passive Traces 25, Trace tracking 26, Active Tips 48, Passive Tips 27, Help Menu 20 |
| Help/Gateway Computers | 28 | Introduction 29, Why use Gateways 30, Physical specs 31, Upgrading your Gateway 32, Return to Help Menu 20 |
| Help/Security Systems | 35 | Introduction 36, the Proxy 37, the Firewall 38, the Monitor 49, Voice print ID Systems 50, Elliptic Curve Systems 51, Help Menu 20 |
| Help/Getting Started | 40 | Introduction 41, Basic tools 42, the Connection 43, Password Breaking 44, Stealing 45, Hide 46, Missions 47, Help Menu 20 |

Each of the 24 documents has a Return button and returns to its own category.
Shared [menu evidence](public-server-menu.md) supplies the existing movement
contract: icon (-350,120+30i) to (100,130+30i), label (-300,115+30i) to
(140,125+30i), with successive `(i+1)*trunc(1000/N)` durations. Five-row menus
arrive every 200 ms; eight-row menus every 125 ms; Security's seven rows every
142 ms, ending at 994 ms. Both icon and label activate the same edge. The existing
selected ReadHelp permission covers this uniformly gated tree; C++ must not add
another hardcoded security comparison or a Lua UX provider.

Message headings are (80,60,350,25) and (80,80,350,20); body is (50,120,400,245).
Native Return width is strlen("Return")*10+20=80, centered at x=320, y=370,
height 20. The mail control is 100x20 at (160,370), 120 pixels left of Return,
with caption "Mail this to me" and tooltip
"Click to send this information to yourself in an email".
Full document text, including original spelling and spacing, belongs in catalogs.
Reference English retains native geometry; localized layout needs measured,
bounded reflow and checks across all documents, not just the root menu.

Vtables at 0x0819eba8 and 0x0819ed68 identify the keyboard slots. Menu Return and
Escape point to inherited false handlers 0x080af280/0x080af290. Message Return
points to 0x080a5890; Escape remains inherited false. Do not reuse the board's
Escape-to-menu behavior. The shared keyboard/pause/modal/foreign-window gates
still apply. Removal cancels pending controls/animations through the existing
Ecl lifetime contract.

Tutorial chapter-three step 13 checks the current computer-screen name exactly
against Help/, on Internal Services. It does not accept a category prefix or
one of the document subtitles. The [tutorial ledger](tutorial-steps.json) already
records this predicate. Future C++ observations must identify the published root
page; a menu click, unavailable dialog or nested document must not satisfy it.

## Mail this to me

Only pages 42..47 enable this control. MailMeClick reads the ComputerScreen's
complete body, not the currently revealed caption. It constructs a new message
with To=PLAYER, From=the source computer's raw name, Subject=the document subtitle
and Body=the complete source text, then calls Send. Every click creates another
message. There is no deduplication, mission claim, attachment, link/code grant,
funds/rating change, page transition, reveal restart or explicit success sound.
The normal HUD mail-count update supplies arrival presentation.

For this computer the raw sender identity is Uplink Internal Services System.
It is distinct from internal@Uplink.net and from the localized host-name caption.
Do not derive a protocol sender by formatting translated display text. The stored
message needs to retain sender identity and localizable document references after
save/reload and locale changes. It must also preserve any existing composer draft.

Current SessionMail::prepareSend cannot be reused unchanged: it constructs
PLAYER-authored draft mail and clears the saved draft. A native Help receipt is
server-authored and does neither. Implement a separately checked incoming-document
candidate, preserving current mail IDs/bounds, reference authority and notification
preflight. Reuse selected mail policy where it governs delivery, without a default
fallback. Define its exact API/producer authority and any new canonical sender
fact in the implementation slice; this evidence does not invent a Lua UI host or
freeze an unimplemented storage/API contract.

## Implementation order and limits

T12a2b adds the complete C++ Help tree, catalogs, live authenticated route, native
menu/message input and rollback. It keeps the recovered mail control explicitly
unsupported until T12a2c supplies checked server-authored document receipt,
notification and save/reload/draft-preservation checks. The parent T12a2 remains
open until both are verified. Neither narration nor viewing a document delivers
mail. Gateway catalogue and chapter-three progression follow independently.

Graph/reachability, native text/hash, source guards, documentation links and diff
checks validate T12a2a's recovery. The original ScummVM code has no Help tree or
document-copy action to import. That documentation checkpoint adds no runtime
test or standalone page. It establishes no native runtime/raster/audio or
platform/physical/listening acceptance. The original checkout stays unchanged.

## T12a2b C++ navigation and catalogs

`HelpPage` owns the complete tree through scoped frame controls, prepared text,
menu motion and CaptionReveal. Desktop prepares entry/return before replacing
the current remote page. Each subsequent edge prepares its full destination
before retiring the current frame. Frame generations, session/agent/route and
principal/access epochs reject stale controls. Current selected ReadHelp is
rechecked without introducing a second security rule.

Base English retains the recovered geometry and integer menu cadence. Drawing
uses the existing standalone menu's negative-origin suppression and clipped
opaque icons; no native raster-equivalence claim is added. Documents reveal over
2000 ms and Return navigates immediately, including before reveal completion.
Positive game speed gates keyboard Return; menu Return and Help Escape stay inert.
Localized pages preflight wider headings/rows, a bounded measured body and footer,
and complete glyph rendering before publication. Prefixes reveal whole graphemes
with the accepted full-body baseline metrics. Catalogs preserve all native text;
only unsupported receipt feedback is authored.

The eight-scenario Desktop contract walks all 29 pages in English/pseudo and with
a translation-only document override. It checks each menu's motion boundaries,
negative-origin drawing, every document's initial/1999/2000-ms caption, final-frame
body pixels, native or measured bounds, early Return, inert Escape, foreign/paused/
modal input, six unsupported mail controls, retained draft/world/storage and main
menu return. Invalid glyph/overflow entry and document rollback, selected denial
and stale/reset access are checked separately. The overflow fixture uses 100 hard
lines, below the shared 128-line safety bound, so it tests layout rejection with
both fixture and retail font metrics.

Full Dev build/install and focused regressions pass on Intel macOS. The final
Help contract passes in 53.26 s and under ASAN/UBSAN in 129.35 s. All eight routes
also pass with installed content and macOS retail data on Cocoa/Metal, and with
the Windows/Linux resource layout on macOS dummy/software. English and pseudo
retail readbacks were inspected. These use synthetic input/dummy audio and do not
establish native raster/timing/audio parity, physical input, Windows/Linux OS or
hosted CI results. CI adds the installed-content driver to the existing matrix.
Base/runtime v118, sixteen providers, body 8 and gameplay digest are unchanged.
T12a2c receipts, chapter-three observations and both plans remain open.

## T12a2c document receipts

Fresh read-only MailMeClick 0x080a5900 and Message::Send 0x08163620 reads retain
the exact analyzed program and saved revision above. They confirm To=PLAYER,
computer raw name as From, subtitle as Subject, complete source body and current
world date, followed by immediate GiveMessage. Nothing reads the partial caption
or clears a draft, navigates, deduplicates or adds a success cue.

`GameSession::prepareDocumentMail` requires the current selected ReadHelp grant
and captures its principal/access epoch. SessionMail builds the checked incoming
candidate through the existing mail publication handle. From retains the source
host's SessionText recipe; C++ stamps Subject/Body catalog keys with the same
initializer producer. Existing selected namespace/dependency authorization covers
these references. The v4 message_sender data query runs without hosts using the
new inbox ID and qualified From/Subject keys. The default adds the verified raw
host.internal identity; custom data can differ. Unknown, invalid or failed sender
queries do not fall back or publish. Known saved sender facts remain unchanged.

Selected world.mail routing must resolve PLAYER to its inbox. Other results are
explicitly unsupported for this immediate server receipt. The engine's existing
256-message and ID-exhaustion bounds apply; these are standalone limits. Complete
world validation precedes publication. Commit checks the original world and
remote access without rerunning rules; storage-only save generations remain valid.
Draft text/Data/claims, queue/cursor, RNG, account, missions and the Help frame's
caption/reveal are retained. Each successful click receives another ID.

Desktop prepares notification controls, tooltip glyphs and the normal arrival
sound command before commit. A late failure rolls back all proposed controls and
consumes no identity or cue; a later healthy document can retry. Accepted receipts
use normal notification publication, with no extra success sound. Audio playback
keeps its existing best-effort device/cache contract. MailReader resolves saved
document references under the new locale/catalog, while Reply retains raw sender
identity independently of the displayed From name.

Base 0.119.0 versions this canonical-data addition and updates exact public
example/fixture dependencies. Existing Lua signatures/hosts, numeric/VM surface,
runtime v118, sixteen providers and body 8 are unchanged. Receipt provenance is
recorded in [help-receipts.json](../../packs/org.hackerelite.base/provenance/help-receipts.json).

Final Dev Help/mail checks pass in 46.03 s; ASAN/UBSAN pass 2/2 in 175.29 s.
Backend cases cover default/custom sender data, routing rejection without fallback,
capacity/ID bounds, move/duplicate/stale/access/reset/cancellation, storage-only
generation changes and saved locale/catalog replacements. UI cases check early
and repeated delivery, exact inbox-only changes, retained draft/Data/claims,
normal arrival commands, late notification rollback/retry and actual localized
MailReader body pixels after save/reload. The notification stress fixture now
keeps its mission cursor valid when injecting 256 assigned IDs; production record
validation is unchanged. Startup cues are drained before counting one receipt.

All nine UI scenarios also pass with installed content/macOS retail data on
Cocoa/Metal and with the Windows/Linux resource layout on macOS dummy/software.
The saved localized receipt readback was inspected. These are synthetic-input
checks, not physical/listening, native raster/audio parity, other-OS or hosted CI
results. Frozen v111 inspection preserves facts/bytes/mtimes; original source,
retail archives and ELF remain unchanged. T12a2 is complete locally. Gateway
catalogue, chapter-three progression, T13 and the original acceptance gates remain
open; neither full plan is retired.
