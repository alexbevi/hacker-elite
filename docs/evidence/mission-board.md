# Internal Services mission board

## Automatic admission

MS1 reverified the exact program/binary identity below on 2026-11-14 at source
revision ac699dd. Ghidra reads retain saved token 1792877132011:770c9b27:3,
unsaved false. Manager status/instances/doctor and a fresh executable SHA-256
agree with the existing reference, retaining the known basename/path doctor
mismatch. No annotations or native execution were performed.

Reinspection on 2026-11-17 at saved revision 1792877132011:770c9b27:4 confirms
that AcceptClick and ContactClick 0x0808b580 compare the type-6 captured hacker
at Mission+0x184 with PLAYER. Earlier contact-address wording was incorrect;
[the admission evidence](access-log-tracing.md#investigation-admission) records
the recovered field and independent pending-board ownership.

Fresh BBSScreenInterface::AcceptClick 0x0808b7f0 confirms that -1 requires
Contact, type-6 captured hacker PLAYER excludes the player, and automatic admission uses the
acceptance rank independently of viewing rank. Success calls Agent::GiveMission
0x08101cf0 and removes the same object from the board. GiveMission appends the
assignment, pays signed payment/2 for status 1 or full payment for status 2, then
grants links/codes. Agent::GiveLink 0x08100cf0 prepends only unknown links and
always reveals their locations. VLocation::SetDisplayed 0x0816f680 changes the
displayed boolean, preserving the independent color flag.

Read-only follow-up on 2026-11-19 retains revision
`1792877132011:770c9b27:4`, unsaved false, in the exact Linux reference below.
Agent::GiveMission decompilation and its callers confirm both AcceptClick and
ContactScreenInterface::AskQuestion `0x08094380` use this path. Payment calls
Person::ChangeBalance `0x08164610`, including zero and signed odd halves, rather
than writing an aggregate balance. The existing
[balance recovery](fines.md#player-balance-change-candidates) owns wrapped
arithmetic, paired logs and Player overdraft generation.

The [pack contract](../content/missions.md#automatic-admission) defines the single
selected board API. GameSession stages a complete captured-world
candidate; MissionBoardPage prepares its replacement while Desktop preflights
new notifications and affected account/rating views. Commit preserves the
SessionState address and swaps only accepted fields without running Lua again.
Advances now compose selected player.balance-change between assignment and
grants for both automatic Accept and Contact agreement. Wrapped money, paired
log, any fine, mission ID and RNG publish together. To keep one owner for each
identity during child validation, the private offer is removed before invoking
the balance child; native removes it after GiveMission. Nothing publishes early,
and this changes none of the child's declared host facts.
Capacity, missing required history, child errors and stale/cancelled/unauthorized preparations leave
both offers and assignments intact. No automatic storage write is introduced.

The [mission contract](../content/missions.md#automatic-admission) owns supported
families and remaining admission gates. Success clears selected details
immediately; rejection uses the native feedback/default caption duration through
the existing UTF-8 reveal mechanism. Stable IDs replace native pointer/index
identity checks. Existing display mode 2 retains its color when revealed.

Default/custom checks cover distinct rank policies, signed odd half payments,
later deferred completion, no duplicate payment, dropped/stale/repeated commands,
account/log bounds, access loss and record reload.
[Advance checks](../../tests/mission_advance_balance.py) separately compare
authored signed terms under default rules and custom balance/fine policy for
both callers, including independent fine draws, late child failures, stale-world
rejection, intervening saves and saved fine reopening. These checks do not prove
default generation of negative-payment offers or earned advance-fine UI parity.
The actual board tests cover
Accept, notification publication and rollback on late notification preparation
failure. These use synthetic worlds, not native execution, ordinary generated
jobs, physical input, audible output or full retail parity.

T12a1a, 2026-11-12. Read-only recovery establishes the board's data source and
view contract before adding the missing standalone offer bank. No page, rule,
catalog or save format is implemented by this checkpoint.

## Native reference

The responding project is `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000`, 6,710 functions.
Program Information and the freshly hashed original ELF agree on SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Reads retain saved revision `1792877132011:770c9b27:3`, unsaved false. No native
annotations, bytes or runtime state change. Manager's known basename/exact-path
doctor mismatch does not affect exact-program MCP reads.

| Function | Address | Recovered contract |
| --- | --- | --- |
| WorldGenerator::GenerateUplinkInternalServicesSystem | 0x0815f5e0 | Main-menu Mission list selects computer page 4. Its BBSScreen returns to page 1 and contacts through page 5. |
| BBSScreenInterface::Create / Remove / ScreenID | 0x0808b000 / 0x0808af00 / 0x0808ac60 | Register/remove the board's owned controls; interface type is 4. Entry resets offset to zero and selection to -1. |
| CompanyUplink::GetMission | 0x08103340 | Read the company's available-mission list, not the player's assigned missions. Invalid index returns null. |
| CompanyUplink::CreateMission | 0x08103920 | Supply current date for an uninitialized creation date. Insert newest first using strict Date::After; equal dates retain insertion order. |
| CompanyUplink::Save / Load | 0x08103540 / 0x081035c0 | Persist the company's available list separately from its software, hardware and news lists. |
| BBSScreenInterface::DrawBBSButton / ClickBBSButton | 0x0808bbc0 / 0x0808c060 | Read live offer at offset+row. Show date/description or encrypted/unknown captions according to minimum Uplink rank. Selection reveals public details over 2000 ms, or the insufficient-rating message. |
| BBSScreenInterface::AcceptClick / ContactClick | 0x0808b7f0 / 0x0808b580 | Separate eligibility/contact branches described below. Both return without effects when no offer is selected. |
| BBSScreenInterface::ExitClick / ScrollChange / Update | 0x0808b4c0 / 0x0808b420 / 0x0808ada0 | Return to the saved next page on the same computer; offset scrolls live rows; list-size changes update the scrollbar. Row dirtying uses strict wall-clock previousupdate<now, then stores now+1. |
| BBSScreenInterface::NumItemsOnScreen | 0x0808ad60 | Truncate `(screenHeight-245)/20` for the supported positive height. |

The view always registers its row slots, even with no offers. Date and Subject
headers are at (20,30,100,15) and (125,30,W-88,15). Rows are (20,50+20*i,W,17).
For N rows, details are (20,50+20*N,W-55,110); Accept, Contact and Exit BBS are
(W-32,50+20*N,70,15), (W-32,70+20*N,70,15) and
(W-32,145+20*N,70,15). The scrollbar begins at (W+22,47), width 15, height 20*N,
with window size twelve passed to SetWindowSize through CreateScrollBox
0x080b9ca0. Preserve that argument separately from N; do not infer it from height.

W is GetScaledYPosition(388), deliberately using Y scaling. Init_Options
0x080fe410 and SetWindowScaleFactor 0x08052090 use height/480. Disassembly
0x080520e0–0x08052109 proves integer-times-binary32 scaling followed by x87
truncation, not rounding to nearest. At the current 1024×768 logical desktop,
W=620 and N=26. Date/subject text starts at row x+5/x+110, baseline y+10.
DrawDetails 0x0808bae0 uses the panel gradient/border and shared text renderer.
Empty slots draw no offer or empty-list caption.

Minimum viewing rank and automatic-accept rank are distinct fields. Person's
constructor 0x081650b0 puts Rating at +0x188; SetUplinkRating 0x08166720 writes
rank at +0x84, identifying the board's player+0x20c comparison as Uplink rank.
SetMinRating/SetAcceptRating 0x08104130/0x08104150 confirm the two offer fields.
Locked rows display `Encrypted (Insufficient Uplink Rating)` and `Unknown`.
Eligible row brightness is max(0.5, 1-0.1*(rank-minimum)); this is presentation.
The selected public details are not the full assigned-mission instructions.
Selection is recorded even when viewing is denied. Automatic acceptance uses
its own threshold; it does not add the viewing threshold as another condition.
Clicking an invalid/empty row leaves the existing selection and details intact.

Accept rank -1 requires Contact. Type 6 with captured hacker PLAYER rejects acceptance
and contact with separate messages. Other automatic acceptance requires the
accept rank, then Agent::GiveMission transfers the same mission and removes the
offer, clears selection and replaces details with a space. Contact requires its
configured page and the viewing rank, then opens contact mode 1 with the selected
mission. These operations are not implemented by opening a read-only board.
The vtable's inherited 0x080af280 is ReturnKeyPressed returning false, not an
Escape override. Escape behavior needs its own caller check before adaptation.

## Initial state and standalone boundary

CompanyUplink's constructor 0x08103ca0 creates an empty list. That does not prove
the playable native world's board is empty. Game::NewGame 0x0805b6f0 generates
the world and runs a date-warmup loop with probabilistic calls to starting
mission generators A/B, 0x0815a520/0x0815a450. They use real companies and low
security computers. The single-file generator 0x0813cfb0 creates target Data,
mission descriptions/details and links, then calls CompanyUplink::CreateMission.
The BBS view itself generates nothing. This recovery does not reproduce that
world-generation algorithm or its RNG sequence.

Current SessionState::missions and body-7 records contain assigned missions only.
They have no company offer bank, creation date, public details, viewing threshold
or automatic-accept threshold. Desktop still reports the menu action unavailable.
Do not project the assigned test mission into the board or equate absent offer
state with a verified native empty list.

The implementation will separate three owners:

- Selected Lua supplies supported offer data and viewing/acceptance decisions.
  Fresh current-world content may explicitly initialize an empty supported bank,
  with native startup generation remaining unsupported. Custom/authored offers
  exercise the same API. Do not populate the default with fabricated jobs.
- C++ owns the bounded available bank, stable mission identities, validated
  candidates and persistence. Offer and assigned state stay separate; a future
  transfer preserves identity. Allocation must also consider saved draft/queued
  claim IDs so a retired mission cannot be reused. Codec inspection runs no Lua;
  selected missing-state preparation must preserve known saved offers.
- A C++ MissionBoardPage owns registration, scrolling/selection, localized
  dates/text, reveal, colors, close and prepared Desktop handoff. It consumes
  semantic visibility outcomes, not hardcoded gameplay thresholds. Canonical
  `BBmessage`/`bbs_*` identities remain independent of translations.

T12a1b must define and implement the offer-bank, selected data/visibility and save
contract, including missing versus known-empty state. T12a1c then adds the real
page and authenticated menu/return routes. Accept/Contact gameplay and recurring
retail mission generation remain explicitly unsupported until separately
implemented. No Lua navigation/presentation host is needed. Exact new signatures,
schema version and qualified catalog IDs are not frozen by this recovery.
Chapter-three progression must observe the published board page, not a click or
dialog. T12a1 stays incomplete until that working route is checked.

## Checks and limits

Fresh exact-program decompilation, vtable reads and scaling disassembly establish
the branches above. The standalone field/codec/initializer/menu inspection
establishes the missing state. The original source checkout and guarded retail
archives remain unchanged. Documentation links, source provenance and diff checks
apply here; no dummy runtime test is added. No native execution, standalone
board, visual/audio parity, platform result or tutorial completion is claimed.

## T12a1b selected data and saved bank

Base 0.118.0/runtime v118 adds missions.board/mission-board-v1, the sixteenth
selected game provider. Fresh exact-program ClickBBSButton at 0x0808c060 retains
the saved revision above and reconfirms the inclusive player Uplink-rank versus
minimum-rating branch. The original ELF hash still matches. The native available
list, public versus assigned instructions and stored thresholds motivate the
world fields; the primitive authoring API and standalone ID cursor are new
engine contracts, not native functions mirrored into Lua.

SessionState now owns optional SessionMissionBoard state, separate from assigned
missions. [prepareMissionBoard](../../src/game/mission_board.cpp) creates an
isolated candidate through ContentSet::activate when the bank is unknown.
Selected initialization explicitly declares the bank and emits supported type-1
offers through bounded hosts. The candidate carries ordered offers, public text,
creation date and both thresholds. C++ owns allocated IDs, references and final
validation; no host can mutate the caller, consume RNG, navigate or write files.
The default declares an empty supported subset and visible returns rank >=
minimum. It does not claim native NewGame generates no work. The independent
visibility owner exposes no initialization hosts.

Body 8 retains the bank and a monotonic next-mission cursor. Assigned/offered IDs
are disjoint, and offers cannot reuse draft/queued claim IDs. Missing-state
preparation starts above all existing identities; the cursor survives deletion
and supports an exhausted UINT32_MAX+1 sentinel. Bodies 1..7 decode with unknown
board state. Inspection never activates an initializer or writes files. Known
banks, including empty banks, survive provider changes. Normal explicit saves
publish body 8. No persistent Lua VM/schema is introduced.

The [pack guide](../content/missions.md#mission-board-data-and-visibility) defines
signatures, host phases, typed text/reference arguments and failure semantics.
The [public fixture](../../tests/fixtures/rule-packs/org.example.mission-board/manifest.json)
emits two authored offers in newest-first order and deliberately changes viewing
to one rank earlier. Its catalogs remain separate from mission identity.

Checks on Intel macOS:

- Full Dev build passes. The new board contract plus session-record/storage,
  session opening/creation/files, mail/file-mission, tutorial progression,
  gameplay-pack, base-catalog and script-program checks pass. Two mail fixtures
  were corrected to advance the cursor when authoring extra assigned missions;
  their existing mail/reward expectations are unchanged, and both reruns pass.
- Board and record contracts pass ASAN/UBSAN. Board cases include native/custom
  boundaries, typed public/assigned text, candidate rollback, missing/known-empty
  preparation, retained IDs/claims, 256/257 capacity, exhaustion, malformed wire
  data, provider failures/cancellation and explicit save/read-only restore.
- CMake install, installed board checks and the complete default/pseudo/custom
  chapter-two hack pass with macOS retail resources and dummy/software SDL.
  The installed asset-free smoke check passes. Frozen v111 inspection preserves
  decoded output and all bytes/mtimes; guarded source and sixteen retail archives
  remain unchanged. Current selection resolves sixteen providers.

T12a1b is complete locally. T12a1c must bind live visibility to GameSession and
add the actual authenticated C++ page. No board interaction, native generation,
Accept/Contact, native runtime/raster/audio parity, physical-window acceptance,
other OS or hosted CI result is established here. T5b and both full plans remain
open.

## T12a1c authenticated C++ page

Fresh exact-program reads retain the reference identity/revision above.
BBSScreenInterface::Create 0x0808b000 supplies the row/header/action geometry,
tooltips and separate scrollbar window size twelve. DrawBBSButton 0x0808bbc0
confirms whole-row clipping, Subject-before-Date drawing, selected gradient,
hover border, locked intensity 0.2 and eligible intensity max(0.5,1-0.1*delta).
DrawDetails 0x0808bae0 uses the shared panel/text mechanism. Date::GetShortString
0x08121b40 matches the existing calendar.short recipe, including padded hour/minute.

BBSScreenInterface::EscapeKeyPressed at 0x0808b560 calls ExitClick 0x0808b4c0 and
returns handled. The earlier recovery's inherited Return entry is not Escape.
keyboard 0x08050e80 offers Escape to an editable field first, then calls the
remote Escape slot only when Game::IsRunning 0x0805a590 is true. GameSpeed and
SetGameSpeed 0x0805a580/0x0805a570 confirm that IsRunning tests positive game speed
at the same field. Board Return remains unassigned.

[MissionBoardPage](../../src/app/mission_board_page.cpp) owns controls, scrolling,
selection, dates/colors, two-second CaptionReveal and native Exit/Escape return.
[GameSession](../../src/game/game_session.cpp) retains the selected visibility
owner prepared before publication. Its query requires the current Internal
Services principal/ListMissions permission and a still-available stable ID.
The page never compares ranks for permission; its rank delta is presentation only.
C++ SessionText formatting can now return CatalogSelection metadata, preserving
producer authority, typed arguments/references and resolved language for shaping.

Desktop prepares text, controls and the first unpresented frame before replacing
the authenticated menu. Errors retain that menu or the prior page, with a latched
failure and usable Exit/Escape. Session/access epochs and weak callback owners
prevent stale requests. Invalid/empty rows preserve selection. A removed offer
clears details/selection rather than retargeting its old index; that stable-ID
guard is a deliberate standalone difference. Localized action widths expand to
124 pixels; reference English retains native 70-pixel controls.

Accept/Contact with no selection do nothing. With a selection they report that
those operations are not implemented, without world effects. The compact authored
feedback fits the shared fixed dialog in the pseudo locale. New pseudo strings,
including the earlier example, use the existing fixture/profile alphabet. A
full-locale check caught the earlier inconsistent accents and oversized feedback.
No Lua UX host, API/schema, provider, numeric patch, runtime/base version or body
change is added. v118, sixteen providers and body 8 remain.

Focused synthetic and retail rendering results are recorded in [historical slice log](../STATUS.md#historical-checks).
No native execution, native raster/audio parity, Accept/Contact implementation,
startup/recurring generation or physical/listening acceptance is implied.
Chapter-three observations and the other Internal Services pages follow.
