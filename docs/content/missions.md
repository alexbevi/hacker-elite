# Mission board and offers

The board shows offers at the required rank and publishes accepted assignments.
Choose a contract by the part of the mission lifecycle you are changing.

| Area | Contract |
| --- | --- |
| Starter, ordinary, file and financial offers | [Mission generation](mission-generation.md) |
| Event order, deadlines and expiry | [Mission scheduling](mission-scheduling.md) |
| Contact, negotiation and abandonment | [Contact and failure](mission-contact.md) |
| Fines, overdue requests and investigation offers | [Fines and investigations](fines-and-investigations.md) |
| Record, financial and destruction claims | [Mission objectives and claims](record-missions.md) |
| File completion and deferred delivery | [File missions](file-tools.md#file-mission-acceptance), [mail](mail.md) |
| Pack-authored jobs | [Author a mission](mission-authoring.md) |

Campaign scenes and replies can issue [special assignments](sessions.md#special-assignments)
directly or list [offers on the board](sessions.md#campaign-board-offers). These
type-0 records use the shared mission ID counter. Confirmed Abandon uses the
[shared failure rule](mission-contact.md#campaign-assignment-abandonment).

## Mission board data and visibility

`hacker-elite:missions.board` uses mission-board-v6, behaviors-v1,
API 1/Lua 5.5 and null state_schema. The board owns visibility and automatic admission. It retains captured objectives,
Contact terms and detail arguments. Numeric and captured-name financial objectives use offer_financial and
offer_financial_trace. Older board features reject. The three exports retain
null state_schema; admit now receives the captured hacker independently of contact.
Providers export exactly:

```text
initialize(next_mission_id: integer, world_date: integer) -> nil
visible(uplink_rank: integer, minimum_rating: integer) -> boolean
admit(uplink_rank, accept_rating, type, payment, payment_status: integer,
      contact, captured_hacker: string) -> string
```

[prepareMissionBoard](../../src/game/mission_board.cpp) activates the selected
initializer only for unknown board state, during new/restored session preparation.
It operates on an isolated candidate. Call bank exactly once, emit any offers,
and return explicit nil. Module-load calls, omitted/duplicate declarations,
invalid data, errors, budget exhaustion or cancellation reject the candidate;
there is no default fallback. The caller's world and RNG remain unchanged.
A known bank, including a known-empty bank, is validated and retained without
instantiating the initializer. Catalog/producer references must still resolve.

Only initialization has these hosts:

```text
bank() -> nil
offer(created_date, minimum_rating, accept_rating, type, difficulty, payment: integer,
      employer_id, contact, description_id, public_details_id, assigned_details_id,
      target_host, data_title, display_file: string) -> integer
offer_link(offer_id: integer, address: string) -> nil
offer_text(offer_id: integer, field, argument, value: string) -> nil
offer_integer(offer_id: integer, field, argument: string, value: integer) -> nil
offer_reference(offer_id: integer, field, argument, qualified_string_id: string) -> nil
```

C++ allocates the returned nonzero uint32 identity. Lua cannot supply or reuse it.
A bank holds at most 256 offers, in emission order. Native CreateMission inserts
newest first, retaining equal-date insertion order; a provider must emit its
ordered candidate because C++ does not impose game-policy sorting. Types 1/2/3/4
are supported. Type 3 requires offer_financial before initialization returns. Creation dates are 1..UINT32_MAX;
minimum rating/difficulty are 0..65535; accept rating is -1..65535; payment is
signed int32. Viewing and acceptance thresholds remain distinct facts. The latter
is used by automatic admission; [Contact negotiation](mission-contact.md#contact-eligibility-and-negotiation)
uses its separately selected rule.

Text IDs are qualified catalog IDs, independent of resource paths and translated
captions. The recipe producer is the stable missions.board target, resolved to
the selected provider by the existing authority checks. Fields for the argument
hosts are exactly public-details, description, employer and details. Argument names are
unique across literal/reference maps, 1..64 UTF-8 bytes, with at most 64 per
recipe. Text/integer hosts retain their primitive type. A reference supplies a
leaf SessionText recipe under the same producer; nested reference emission is
not exposed. File details retain exact target_file/contact string arguments,
populated from display_file/contact. Type-4 details begin with contact only;
offer_text can add named arguments. The typed objective and Contact setters
are documented under [record authoring](record-missions.md#authored-and-delivered-record-missions). Links use known host
addresses. Existing SessionState bounds, UTF-8, formatting and producer checks
apply to every completed candidate.

[MissionBoardRule](../../src/game/mission_board.h) activates the same selected
provider for visible with no permitted hosts. Inputs are rank/minimum 0..65535. The default
returns rank >= minimum, including equality. Bad caller inputs reject before Lua;
provider failures or cancellation retire that rule owner. UI code must consume
the result without duplicating the threshold. T12a1c retains one owner per
prepared GameSession. missionOfferVisible checks the current Internal Services
principal/ListMissions permission and live offer identity before querying rank.
The [board view](#mission-board-presentation) receives only permitted fields.

Body 8 introduced mission_board, retained in current body 28, as null for unknown state or an object containing
next_mission_id and offers. Each offer holds the existing mission payload, date,
public_details, minimum_rating and accept_rating. Offers and assigned missions
have disjoint IDs; no offer may use a saved draft or queued claim's identity.
The cursor is strictly above every assigned/offered/claim ID, survives emptying
the bank and never decreases. UINT32_MAX+1 is a saved exhausted sentinel; further
allocation rejects. Initial preparation seeds it above every existing assigned
mission and draft/queued claim. This reserves retired claim identities without
inventing an available job. Acceptance transfers the same identity.

Bodies 1..7 decode with unknown bank state, without running Lua or writing files.
Session preparation fills only that missing state; normal explicit saves write
body 22. A changed provider cannot refill an already known-empty bank. These are
canonical world values, not persistent provider state; non-null state_schema
remains unsupported. The HESESS01 envelope/checksum is unchanged.

The [native evidence](../evidence/mission-board.md) separates the constructor's
empty list from populated NewGame startup. The default board initializer
declares an empty bank. [Ordinary generation](mission-generation.md#ordinary-generation-context)
populates it during new-session preparation and scheduled updates. Full
career and startup parity remain open in the [mission plan](../MISSIONS_PLAN.md#open-work).
The [custom-provider fixture](../../tests/fixtures/rule-packs/org.example.mission-board/manifest.json)
emits two authored offers and permits viewing one rank earlier. It owns an
English catalog and uses typed arguments and references. The board contract
checks both initialization policies, bounds, failures, unchanged caller and
RNG, identity exhaustion, known and unknown restore, and read-only inspection.

### Mission contribution offer preparation

After base offers and opening warm-up, new-game preparation activates
`hacker-elite:missions.contribution-selection`. The stateless provider declares
`board-contribution-selection-v1` and selects from the registered definitions.

```text
select(definition_count, date, free_board_slots: integer) -> nil
definition_id(index: integer) -> string
select_definition(index: integer) -> nil
```

The definitions are indexed from 1 in qualified ID order. The bundled policy
selects all of them in that order. A replacement can omit definitions and
choose the evaluation order by requesting each chosen index once.
The host completes selection before evaluating any offer. Free slots are
advisory because a selected definition may decline to add an offer.

A [registered mission](manifest.md#mission-declarations) exports
`offer(date: integer) -> nil`. The selected behavior may add one file job.
Contributed jobs belong to the Player board.

```text
file_offer(target, file, contact, employer_key, title_key, public_key, briefing_key: string,
           minimum_rating, accept_rating, reward: integer) -> nil
```

The target must exist in the world. The file is a literal name. Caption keys
are authorized through the selected behavior. The briefing receives `contact`
and `target_file`. The board assigns the instance ID and current date, retains
the qualified definition and links the target. Contact terms are captured
with the offer using the selected Contact facts rule. Errors, cancellation
and capacity limits discard the candidate board. Restore reuses the saved
offer records and their IDs. The selector and offer callbacks run during
new-game preparation.

On acceptance, the [assignment scheduler](mission-scheduling.md#authored-assignment-deadlines)
can use the definition's optional `deadline(accepted_at: integer) -> integer`
export to choose an absolute game date. Zero declines expiry. A nonzero date
must follow acceptance. Equal dates follow insertion order.
The [selected deadline rule](mission-scheduling.md#authored-assignment-deadlines)
decides whether to expire the assignment at dispatch. Recipient mail settles
before due events in the same sweep.
Completion and abandonment remove the pending deadline with the assignment.

### Automatic admission

MS1 adds the selected admit export. It returns exactly accepted, contact-required,
insufficient-rating, denied or unsupported. The default tests accept_rating=-1
first, then excludes type 6 whose captured hacker is PLAYER, then compares Uplink rank to
accept_rating inclusively. Viewing rank is not an admission requirement. The
default admits supported type-1/2/3/4/6/7 payloads, including type-2 ALL and type-1
ALL with a known captured AllFileTheftObjective. Older ALL theft offers with
unknown objectives remain unsupported. Non-self type-6 jobs retain their captured
culprit/receiver, payment terms and first-link target through assignment. Their
[deferred claims](mail.md#trace-user-completion-mail) publish identification and
caught effects only after a successful query. Trace missions are generated
through the investigation export, not the board initializer. Mission-owned codes survive storage and are granted
through the existing checked automatic/Contact assignment mechanism.
Typed account-change offers retain source/destination references, amount and both
captured balances through that same mechanism. Admission performs no transfer
or completion query. Full/half advances precede link/code grants, and later
[deferred claims](mail.md#account-change-completion-mail) settle the captured
remaining payment and selected investigation. The default now generates typed
[account-change offers](mission-generation.md#account-change-generation).
[Generated default/custom paid UI checks](../evidence/account-change-missions.md#generated-paid-ui-continuation)
cover admission, transfers, retries and rewards across saved boundaries.

Only admit may call `pay(amount: integer, description_id: string) -> nil`, at
most once and only with an accepted outcome. Amount is signed int32, including
zero. Description is a producer-authorized catalog recipe with no arguments.
The default requests signed payment/2 for payment_status=1, full payment for
status=2 and no payment otherwise. Division truncates toward zero. Status stays
on the assigned mission so deferred world.mail completion pays the remaining
native amount once. For odd amounts, two half payments deliberately total one
less than the full positive amount. Custom admission/payment differences remain
custom; C++ does not substitute native policy after a provider error.

GameSession::prepareMissionAdmission requires current Internal Services access
and a live offer ID. It copies and validates the world, stages the original
mission into the assigned list, removes its offer, prepends newly granted links
in native order, reveals their map locations and remembers their codes. Existing links are not duplicated
or reordered; existing orange display flags remain. A requested payment composes
the selected [Player balance change](financial-world.md#selected-player-balance-changes)
after assignment and before grants. It changes only the current account, wraps
int32 arithmetic and stages a paired log even at zero. The selected consequence
may generate and assign a fine, consuming the shared mission ID and RNG.
Account-log/assignment capacity, required missing history, child failures and
cancellation discard the complete candidate.

The offer moves out of the private board before the balance child validates
the world, so its identity has one owner. Native removes it after GiveMission.
This integrity adaptation publishes nothing early and changes no callback host
facts. The accepted mission's links/codes are granted after the balance child;
child validation never receives a duplicate assignment/offer identity.

Commit rechecks the complete captured world, selected owner, session/access
epochs and authorization, allowing save-generation changes only. It publishes
account, assigned missions, available bank, RNG, known links and display flags once
without replacing SessionState or rerunning Lua. Dropped, stale, repeated and
failed preparations leave live state/storage intact. Provider errors retire the
rule; expected host-capacity failures leave it available for a later retry.
Balance/fine child failures do not retire the selected board rule. Its lifetime
cancellation token also reaches those child activations. Contact agreement uses
this same mechanism with the selected Contact amount and description authority.
[Advance checks](../../tests/mission_advance_balance.py) compare native signed
terms and fine draws independently from custom consequence policy, including
zero/no-payment distinctions, saved reopening and stale/failing publication.

The board requests admission through Desktop. Board text, scrollbar replacement,
callbacks, notifications and any affected Finance/Status presentation preflight
before the session commits. C++ then publishes prepared controls without new
allocation. Success clears selection/details while retaining the board page.
Rejected admission animates the native feedback in bbs_details using the default
50 ms/byte duration. New English IDs are mission.board.ui.accept.contact-required,
mission.board.ui.accept.insufficient-rating and mission.board.ui.accept.denied.
Contact uses the [negotiation contract](mission-contact.md#contact-eligibility-and-negotiation).
These actions do not save automatically.

### Mission board presentation

The [game entry](runtime.md#game-entry) routes Internal Services → Mission list
to the [Lua screen](../../packs/hacker-elite/src/ui/screens/mission_board.lua).
Its list role supplies the `mission-board` tutorial observation.
Replace `hacker-elite:mission-board` through the [view API](runtime.md#view-execution).
The screen owns layout, scrolling, actions, reveal timing and catalog choices.
The [offer adapter](../../src/app/mission_offers.cpp) retains selection by mission
ID. The [remote view](../../src/app/remote_view.cpp) checks session access and
prepares the board before publishing an expiry, admission or Contact agreement.

- `handle(state, action, running, value, count, selected)` receives a one-based
  slot or a zero-based scrollbar value and a boolean selection. On `refresh`,
  return a valid state for the new count without issuing a command.
  `inspect` takes a visible one-based offer index. `accept` and `contact`
  act on the current selection. These two and `close` take an empty argument.
- `compose(state, address, initial, count, selected, changed, rank, operation, outcome)`
  returns `list`. Use the [list helpers](runtime.md#list-views). A click,
  including a repeat click, or a change in the selected offer's visibility
  sets `changed` so the screen replaces the briefing. Read `minimum` and `date` as
  numbers and `subject` as text. Row zero provides selected public `details`.
  A hidden offer returns −1 for `minimum`, empty text references and no date.
  Assigned instructions are never exposed. Session text keeps its original
  catalog authority, typed arguments and resolved language.
- Operation and outcome are empty during browsing. An `accept` or `contact`
  result supplies the corresponding rule outcome. Only `unsupported` permits
  one `host.alert(titleKey, bodyKey)`. The base view uses `mission.board.ui.*`
  messages and keeps `BBmessage` and `bbs_*` identities independent of captions.

The 1024x768 view retains native W=620, 26 slots, a separate scrollbar window
size of twelve and 2000-ms details reveal. Localized action controls expand from
70 to 124 pixels; bounded row/details layout shapes complete UTF-8. Native Escape
returns to the same computer's menu only at positive game speed. Return has no
assigned action. Modal, foreign-window, session/access-epoch and stale-control
checks prevent old requests. Invalid/empty rows retain selection. A removed offer
clears selection/details instead of silently targeting the replacement at its
old index; that stable-ID guard is an explicit standalone safety choice.

Candidate text/layout/rendering precede page publication. Provider errors never
fall back; failed entry retains the authenticated menu. A failed row/details
preparation latches feedback while keeping Exit/Escape available. Accept and Contact require a selected offer.
An unsupported Contact request shows feedback. Accept uses
[automatic admission](#automatic-admission).

## Links for older bookmarks

- <a id="initial-ordinary-mission-generation"></a> [Initial ordinary mission generation](mission-generation.md#initial-ordinary-mission-generation)
- <a id="generation-feature-compatibility"></a> [Generation feature compatibility](mission-generation.md#generation-feature-compatibility)
- <a id="employer-and-fallback-owner-draws"></a> [Employer and fallback-owner draws](mission-generation.md#employer-and-fallback-owner-draws)
- <a id="frame-user-generation"></a> [Frame-user generation](mission-generation.md#frame-user-generation)
- <a id="remove-user-generation"></a> [Remove-user generation](mission-generation.md#remove-user-generation)
- <a id="remove-computer-generation"></a> [Remove-computer generation](mission-generation.md#remove-computer-generation)
- <a id="account-change-generation"></a> [Account-change generation](mission-generation.md#account-change-generation)
- <a id="all-theft-generation-candidates"></a> [ALL theft generation candidates](mission-generation.md#all-theft-generation-candidates)
- <a id="all-deletion-generation-candidates"></a> [ALL deletion generation candidates](mission-generation.md#all-deletion-generation-candidates)
- <a id="live-all-deletion-generation"></a> [Live ALL deletion generation](mission-generation.md#live-all-deletion-generation)
- <a id="single-file-target-selection"></a> [Single-file target selection](mission-generation.md#single-file-target-selection)
- <a id="live-all-theft-generation"></a> [Live ALL theft generation](mission-generation.md#live-all-theft-generation)
- <a id="selected-fine-generation"></a> [Selected fine generation](fines-and-investigations.md#selected-fine-generation)
- <a id="selected-player-fine-assignment"></a> [Selected Player fine assignment](fines-and-investigations.md#selected-player-fine-assignment)
- <a id="selected-fine-payment-query"></a> [Selected fine payment query](fines-and-investigations.md#selected-fine-payment-query)
- <a id="unpaid-fine-legal-requests"></a> [Unpaid-fine legal requests](fines-and-investigations.md#unpaid-fine-legal-requests)
- <a id="selected-fine-expiry"></a> [Selected fine expiry](fines-and-investigations.md#selected-fine-expiry)
- <a id="known-daily-phase-dispatch"></a> [Known daily phase dispatch](fines-and-investigations.md#known-daily-phase-dispatch)
- <a id="daily-phase-initialization-and-diagnostics"></a> [Daily phase initialization and diagnostics](fines-and-investigations.md#daily-phase-initialization-and-diagnostics)
- <a id="money-transfer-investigation-candidates"></a> [Money-transfer investigation candidates](fines-and-investigations.md#money-transfer-investigation-candidates)
- <a id="breach-investigation-admission"></a> [Breach investigation admission](fines-and-investigations.md#breach-investigation-admission)
- <a id="lan-catch-investigation"></a> [LAN catch investigation](fines-and-investigations.md#lan-catch-investigation)
- <a id="all-deletion-investigation-admission"></a> [ALL deletion investigation admission](fines-and-investigations.md#all-deletion-investigation-admission)
- <a id="all-theft-news-and-investigation-candidates"></a> [ALL theft news and investigation candidates](fines-and-investigations.md#all-theft-news-and-investigation-candidates)
- <a id="remove-computer-completion-query"></a> [Remove-computer completion query](record-missions.md#remove-computer-completion-query)
- <a id="ordinary-generation-context"></a> [Ordinary generation context](mission-generation.md#ordinary-generation-context)
- <a id="opening-starter-missions"></a> [Opening starter missions](mission-generation.md#opening-starter-missions)
- <a id="scheduled-world-events"></a> [Scheduled world events](mission-scheduling.md#scheduled-world-events)
- <a id="offer-ageing-and-expiry"></a> [Offer ageing and expiry](mission-scheduling.md#offer-ageing-and-expiry)
- <a id="type-8-housekeeping"></a> [Type-8 housekeeping](mission-scheduling.md#type-8-housekeeping)
- <a id="financial-generation-policy"></a> [Financial generation policy](mission-generation.md#financial-generation-policy)
- <a id="file-mission-acceptance"></a> [File-mission acceptance](file-tools.md#file-mission-acceptance)
