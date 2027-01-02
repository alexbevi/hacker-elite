# Record screens and Internal Services

View All Accounts uses the [bank record browser](records.md#bank-administration-records).

[Content pack contracts](../CONTENT_PACKS.md)

### Social-security screens

The [Social Security view](../../packs/hacker-elite/src/ui/screens/social_security_records.lua)
uses the shared [record form](records.md#academic-and-social-security-record-forms).
Desktop resolves
the saved social_security.host role, including custom Lua addresses and raw
names. RemoteComputerPage handles welcome and UserID before the
[pack menu](authentication.md#remote-computer-menus) opens.
The social screen title is catalog text, independently of raw computer identity.
View Logs uses the [shared computer view](logs.md#remote-computer-logs). The
[retail menu](../evidence/social-security.md#generic-records-reachability) offers
Search Records and View Logs. It has no entry for the separate generic Records page.

The two databases retain independent scan clocks. Photos resolve to the
default-theme graphics/photos/imageN.tif resource keys, matching native
button_assignbitmap through Options::ThemeFilename.
A detached or retired frame does not scan. Fields are Social Security, D.O.B,
Marital Status and Personal Status, with the native ss_* control identities.
All four drafts remain editable regardless of Commit permission. They use
LoginInput BoxedText: single-line text, permanent borders, existing Tab/grapheme/
IME ownership and no newline insertion. Name is a passive bordered caption.
The shared single-line renderer rejects control characters and unavailable glyphs
without replacing fields or changing the bank; the raw record kernel does not
introduce date, number or status validation.

Selected records.social-security-access supplies Commit eligibility and live
Proxy outcomes. C++ preflights every row and result before checked publication.
Done or unfocused Escape discards drafts; focused Escape clears a field.
Only accepted raw record bytes persist. Reopen starts disconnected and recreates
search/fields from the canonical saved bank, without storing scan/focus/drafts.
The `remote.social-security.*` catalog owns labels and results. The value
recipe takes a named string `value`. The title is plain text. The 80-pixel
Log in button is shared by the academic and social welcome screens. Test Machine retains its
160-pixel Start the test button. [Evidence](../evidence/social-security.md#ms8d4b-social-screens)
records native mappings and the local verification scope.

## Internal Services news reader

The authenticated Internal Services menu opens the [Lua reader](../../packs/hacker-elite/src/ui/screens/news.lua)
through the existing selected `news.read` permission. It presents the saved
[news list](sessions.md#saved-person-legal-events-and-news) in stored order.
The Date and Subject headings are centered over the ten-row headline list.
Each preview sits under its headline in the Subject column. The archive
scrollbar moves one row at a time with its arrows and by a window with its
track. The article pane starts blank. Selecting a headline resets the article
scrollbar and reveals the text over two seconds. The scrollbar uses the full
article's length as the text appears. Selecting another headline starts a new
reveal. New reports and expiry refresh the list while the article stays open.
Exit News sits one logical pixel below the article and aligns with the outer
edge of its scrollbar. Exit News and Escape reopen the authenticated menu.

The [game entry](runtime.md#game-entry) registers the reader, requests the
`news` collection and maps keys to actions. The reader owns layout, scroll
offset, selection, colors, timing and exit. Replace `hacker-elite:news` through
the [list interface](runtime.md#list-views). The [row projection](../../src/app/remote_rows.cpp)
provides saved headlines and article text as literals or authorized catalog
recipes. The reader selects the date recipe with `host.date_cell(index, key)`.
Existing views can still read the short date through `host.cell(index, "date")`.
A count of -1 means missing history. An empty list has count zero.
The view uses `remote.news.*` for labels and distinguishes a missing article
from an explicitly empty one.

`host.command("select", index)` takes a decimal, one-based index into the
displayed archive. Only rows read by the latest accepted composition can
be selected. The reader retains that report independently of later insertion
or expiry. A failed refresh preserves the displayed rows and article.
The next change in visible content or count triggers a retry.
`host.command("close", "")` returns to the authenticated menu.
Reading leaves the save, world and RNG untouched.

The [native news reader](../evidence/internal-services-entry.md#news-reader)
scales the row count to the screen height. Hacker Elite uses ten rows and
reveals whole graphemes.

The `news-reader-contract` fixture opens saved deletion reports after the
default and replacement [recent-hack rules](security.md#scheduled-recent-hack-updates).
It checks the footer anchor, labels, row and article gradients, and the
blank, partial and complete article frames. It also exercises replacement of
an active reveal, one-row scrolling, literal Unicode, denied access and return
to the menu.
It checks default and replacement [news retention](mission-scheduling.md#type-8-housekeeping)
with the reader open, including when a new report replaces an expired one at
the same count.
The `internal-services-contract` also checks News Server entry after login,
return to the same authenticated menu, and saved world equality.

## Agent Rankings

From the authenticated Internal Services menu, select Rankings. The page
shows up to ten Agents, including the Player when ranked in those positions.
Rows show the Agent's handle and current status. The Player is highlighted
and gets a separate position beneath the leaders when outside the top ten.
Exit returns to the same authenticated menu.

The selected `hacker-elite:world.agent-rankings` behavior requires
`agent-rankings-v1` and a null state schema. `open(player_rank: integer)`
returns nil. It can read `count()`, `score(index)` and `player(index)` for a
zero-based cohort index. `row(index, rank)` emits the standings and
`draw(bound)` can consume one scaled session sample for an outside Player
row. Rows must identify distinct actors and include the Player exactly once.
The default orders the cohort by descending signed raw Uplink score. An equal
score goes to the actor visited later in the selected
[agent roster order](tasks.md#agent-roster-order). Only the outside-top-ten
Player row at Uplink rating 1 or 2 uses a session random draw. The separate row
presents the Player as active.

The [game entry](runtime.md#game-entry) selects the view and requests
`host.snapshot("rankings")`. The [host](../../src/app/remote_rows.cpp)
prepares the standings from saved actor facts. After the view draws
successfully, the session checks the grant, route and original seed before
publishing any draw with the page. Failed entry leaves the RNG unchanged.
Drawing, exiting and [F5](runtime.md#development-reload) use the existing
snapshot. A fresh open recalculates the standings. The page
is unavailable when saved actor order, Player rank or a raw score is unknown.

The [Rankings view](../../packs/hacker-elite/src/ui/screens/agent_rankings.lua)
targets `hacker-elite:agent-rankings`. Its `compose(state, address, initial,
count, outside, changed)` returns `"form"`. Indices 1 through `count` are the
leaders. `host.selected(i)` identifies the Player among them. When `outside`
is true, index 0 supplies the separate Player row. Read `handle` with
`host.cell` and `rank` and `status` with `host.number`. The model supplies
the saved status even for the separate row. The view maps 0, 1 and 2 to
active, in jail and deceased, falls back to unknown and labels the separate
row active. `handle(state, action, running)` accepts Exit or Escape even
while paused and requests `host.command("close", "")`. Return is ignored.

[Native ranking and draw evidence](../evidence/internal-services-entry.md#agent-rankings).

## Campaign program version report

[Act 3 scene 2](sessions.md#publishing-the-program-version-report) adds the
report as the sixth item in the authenticated Uplink Internal Services menu.
The selected `campaign.versions.read` permission defaults to security level 10.
Each repeat publication adds another report entry before the following
ordinary menu items. All entries use the same permission and open the shared
report with the latest published row definitions. The authenticated main
menu refreshes when the entry count changes.

The [campaign scene](../../packs/hacker-elite/src/game/campaign/plot_scene.lua) publishes
Faith first and Revelation second. The [game entry](runtime.md#game-entry)
routes the authorized operation to the report and requests
`host.snapshot("campaign.versions")`. The [host](../../src/app/remote_rows.cpp)
captures the published label recipes and current program versions.
[F5](runtime.md#development-reload)
checks that the report is still unlocked, keeps the snapshot, resolves labels
against the selected catalogs and restarts the reveal. Reopening any report entry reads fresh rows and values.

The [report view](../../packs/hacker-elite/src/ui/screens/campaign_versions.lua)
targets `hacker-elite:campaign-versions`. Its `compose(state, address, initial,
count)` returns `"form"`. For each index from 1 to `count`, read the label
with `host.cell(index, "label")`. When
`host.decimal_arg("version", index, "version")` succeeds, format
`hacker-elite:remote.internal.versions.value` to one decimal place. Otherwise
show Unknown. The view packs three or four rows more closely and reveals
the explanation over two seconds. Close and Escape request
`host.command("close", "")` even while paused. Both return to the same
authenticated menu. [Native page](../evidence/ordinary-missions.md#act-3-services-update)

## Internal Services Help

The [native evidence](../evidence/internal-services-help.md) and
[content ledger](../../tests/fixtures/internal-services-help-pages.json)
cover five menus and 24 documents. The selected [Help view](../../packs/hacker-elite/src/ui/screens/help.lua)
owns the graph, navigation, text and image selection, geometry and timing.
The [game entry](runtime.md#game-entry) registers `help.read`, maps input
and turns committed page roles into tutorial observations. The shared
[remote view](../../src/app/remote_view.cpp) checks session, connection,
principal, frame and access lifetimes.

Replace `hacker-elite:help` to change presentation independently of game
rules. The view starts at state `"20"`. Its nonempty state is at most 256
bytes. Composition gets the remote address and returns `root`, `menu` or
`document` for the tutorial observation. A page can ask once whether to show
mail with `host.allowed("document.mail", id)`. The action handler receives
the bound action or a normalized `return` or `escape`, plus whether the
game is running. Menu Return and Escape are inert. Keyboard Return leaves
a document only while running. The Back button also works while paused.
`host.command("close", "")` requests the Internal Services menu.
`host.command("document.mail", id)` requests a checked receipt without
leaving the document or restarting its reveal.

Catalogs use the qualified `hacker-elite:remote.help.` prefix. Each ledger
page's semantic ID owns `.title` and `.subtitle`; documents add `.body` and
`.return`. Menus own `.option.<destination-id>.label` and `.tooltip`, with
`main-menu` for the external return. Shared `mail.label`/`mail.tooltip` retain
native wording. The English catalog contains 174 Help entries. Native text hashes and attribution are in
[the provenance](../evidence/internal-services-help.md).

Translation packs can replace these catalog entries through the existing catalog
selection API. Reference base English uses native geometry. A translated entry,
non-English locale or forced localized mode selects the measured layout for its
whole page: wider headings/menu rows, a 640-pixel body region up to 480 pixels
high and measured footer widths below the accepted body. Invalid glyphs or a page
that cannot fit fail before replacing the previous page. Revealed prefixes remain
valid UTF-8. Catalog selection affects neither the graph nor saved gameplay state.
The route checks the selected ReadHelp permission and rejects stale callbacks.

### Help document receipts

The [document rule](../../packs/hacker-elite/src/game/services/help_documents.lua)
owns the eligible IDs and receipt text. Target `hacker-elite:services.help-documents`
uses `behaviors-v1`, null state schema and one host-free export,
`lookup(id, field) -> string`. Both inputs are strings. On each document
open and again on request, a fresh instance resolves `subject` then `body`.
An empty subject declines the request and skips the body query. The default
accepts only Getting Started pages 42 through 47. Their subject is the page
subtitle and their body is the complete document, independent of reveal.

The view submits only the semantic ID, such as `getting-started.tools`.
`GameSession::prepareDocumentMail` checks the current Internal Services
connection, principal and ReadHelp permission. The selected rule supplies
qualified catalog keys. Empty bodies, inaccessible references and provider
errors reject delivery without fallback. Both the selected document rule and
the source host's initializer must have access to the keys. The initializer
remains the producer of the stored references and sender identity.

The candidate uses the current date, a new monotonic inbox ID, PLAYER as
recipient, the source host's existing From recipe and empty links and codes.
Each accepted click appends another message. It leaves the draft, attachments,
claims, queue, cursor, RNG, ratings, balances, missions and page reveal intact.
The selected `session.initialize` operation `message_sender` receives the new
inbox ID and qualified From and Subject keys in a fresh host-free context.
The default returns the raw name Uplink Internal Services System.
Custom initializers can supply distinct canonical data through the same query.
Empty/invalid output or provider failure rejects the receipt without fallback.
Known saved identities are not queried again. Display names remain localizable.

Existing selected world.mail routing must resolve PLAYER to PLAYER. Other results
are explicitly unsupported here; a server-authored receipt is not silently
converted to a queued player draft or bounce. Bounds and catalog validation run
before publishing. The SessionMailSend handle is one-shot/move-only and binds the
complete original world plus remote principal/access epoch. No rules rerun at
commit. Changes in world, access, session or cancellation reject stale candidates.
The existing save-generation exception remains: a storage-only generation advance
does not invalidate an otherwise unchanged candidate.

Desktop preflights the proposed notification controls/tooltip glyphs and prepares
the arrival sound command before commit. Playback retains the existing audio
device/cache failure contract. Preparation failure retains the page/reveal/draft and consumes
no inbox identity or cue. Success publishes the notification alongside the inbox;
there is no additional receipt-success sound. Body/Subject remain qualified
references through body-8 save/reload and locale/catalog changes. Raw sender stays
the captured fact used by Reply, independently of the rendered From caption.

See [native receipt evidence](../evidence/internal-services-help.md).

## Hardware upgrades

The [game entry](runtime.md#game-entry) opens the Hardware Market under
the current Internal Services grant. The [offer adapter](../../src/app/hardware_offers.cpp)
supplies rows and checks orders against the session's selected rules. The
[pack view](../../packs/hacker-elite/src/ui/screens/hardware_market.lua)
puts Processors and Modems on the left, Memory and Security on the right,
and Exit below the right column. The selector loads normal, hover and pressed icons from the mounted
`graphics/upgrades/` assets. The labels beside the icons are passive. Hovering
an icon shows its tooltip in the shared bottom bar. Clicking an icon opens
its category or returns to Internal Services. Each supported category opens a
market with Name and Cost headers under the HUD and up to twelve visible
offers. The details panel sits below the list with Purchase and Exit Market to its
right. The right-hand arrow rail stays visible. Its arrows move one row at a time and retain the
selected offer. Each market opens with no initial selection. The current
Player balance dims unaffordable offers. Selecting any offer reveals its
localized details over two seconds. The purchase action checks the current
order terms and shows its outcome in the details panel. Back or Escape returns from a category to the selector,
or from the selector to Internal Services. The entry ignores key repeats.
The [remote view](../../src/app/remote_view.cpp) restores the original selector
controls on Back. A failed switch leaves the active controls and selection
intact. Desktop prepares notifications before publishing an authorized order
with its feedback. Session revision, access
epoch and the captured world bind the order candidate. Stale, consumed or
unauthorized candidates cannot charge or queue work.

### Hardware Market view

Replace `hacker-elite:hardware-market` through the
[view API](runtime.md#presentation-views). The game keeps the selected
[hardware rule](#selected-hardware-market) across a view reload.

Opening a category calls
[`hacker-elite:hardware-market-rows`](../../packs/hacker-elite/src/ui/screens/hardware_market_rows.lua)
with `select(category, count) -> "rows"`. A view can read each one-based
catalogue entry's category with `host.offer_category(index)` and call
`host.include_offer(index)` in display order. The host rejects duplicates
and offers from other categories. The bundled view includes every matching
offer in catalogue order. Checkout uses the same listed offer and its
gameplay price.

- `handle(state, action, running, slot, count, selected, category)` receives a
  one-based row slot, a zero-based offset for a scrollbar, or zero for
  other controls and Escape. The selected
  offer is a one-based model index or zero. Send `browse` with `cpu`,
  `memory`, `modem` or `security` to open a table, or an empty argument to
  restore the selector. Each browse resets state through `open()`.
  `inspect` takes a visible model index as decimal text. The host publishes its
  new Lua state only after the inspection renders successfully. `purchase` can name
  a visible index or the retained selection, also as decimal text. An empty
  purchase argument uses the retained selection for earlier views.
  `close` takes an empty argument. The bundled view keeps the cursor and
  selected offer in its Lua state, including when scrolling hides that offer.
- `compose(state, address, initial, count, selected, changed, category, amount, balance, outcome)`
  returns `"selector"` for an empty category. Only the
  [canvas](runtime.md#view-execution) is available there. For a category,
  return `"list"` and compose a [table](runtime.md#table-views) with integer
  fields `amount` and `price`. The selection flags are booleans. The selected
  amount is zero before inspection.
- Selection and scroll actions recompose the visible rows. When account
  data changes, the host sends `refresh` to the offer sheet. The bundled view
  returns its current state to redraw. Return an empty string to defer the
  redraw until an interaction or later change. Checkout reads the live balance.
  During purchase preview, use the proposed balance and outcome of `ordered`,
  `credits`, `capacity`, `denied`, `security-slot` or `driver-space`.
  Otherwise the outcome is empty. A failed preview keeps the last accepted
  controls, feedback, funds and event queue.

### Selected hardware market

`hacker-elite:hardware.market` is a stateless `hardware-market-v2`
behavior. It keeps the version 1 exports and arguments. It runs through `ContentSet::activate` for the base and replacements.
Invocations accept these arguments in order.

| Export | Arguments | Result |
| --- | --- | --- |
| `catalogue` | None | Nil. Calls `offer(category, amount, price)` in display order within each category. |
| `order` | Category, amount, price, Player balance, installed memory, memory capacity, bandwidth capacity, current date | `ordered`, `credits`, `capacity` or `denied`. Version 2 also supports the security refusals below. |
| `deliver` | Category, amount, installed CPU count, CPU capacity, installed memory, memory capacity, warning flag, proximity | Nil. Calls `complete(action, cpuSlot, proximity)` once. May read existing CPU speeds via `cpu_speed(slot)` for a CPU install. |

Categories `cpu`, `memory` and `modem` take a positive integer speed, Gq
increment or bandwidth respectively, bounded at 65,536. Offer prices are
nonnegative signed 32-bit credits. Each category accepts up to 16 unique
amounts. Dates are absolute game seconds with current < warning < install.
CPU slots are one-based. CPU completion supplies an existing slot or the next
free slot. Other actions use slot zero. The warning phase requires `warning`.
Installation accepts a category-matching `cpu`, `memory` or `modem` action,
or `refund`. A memory expansion must fit the current definition. Proximity is
a signed 32-bit result. An older unknown observation stays unknown.

With `hardware-order-scheduling-v1`, an accepted order calls
`host.charge_hardware_order(description_key)` once with a qualified catalog
key available to the provider. It then calls `host.queue_hardware_event(name,
deadline)` for `hardware-warning` followed by `hardware-install` and returns
`ordered`. The host checks the phase and deadline of each event and binds both
to the selected offer. The debit and both events publish together. A refusal
stages no effects. An error or incomplete order discards the entire candidate.

Earlier providers call `host.schedule(warning_date, install_date)`. With
`hardware-order-effects-v1`, they call it after charging. For older providers,
the host applies the debit and delivery after they return `ordered`. Both paths
use `hardware.order-legacy-scheduling` to translate the dates into the same
Lua event sequence.

The default rejects insufficient credit before capacity. It charges immediately
and schedules a warning at +810 minutes and installation at +840 minutes.
The warning adds one proximity and sends mail. Installation removes one
proximity with a zero floor and sends the outcome. CPU installation appends a
processor if room is available, or replaces the first slowest processor. Memory
installation checks capacity again and refunds the paid price if it no longer
fits. Successful memory growth retains file IDs, placements and the next ID.
Modem installation replaces bandwidth after the order-time check. Capacity comes
from the retained resource mount and the gateway's exact definition name.

Both stages carry the captured order price, category and amount. The shared
queue dispatches by pack and event name through the [Lua delivery handler](../../packs/hacker-elite/src/game/hardware/delivery_event.lua) for
`hacker-elite:events.hardware-warning` and `hacker-elite:events.hardware-install`.
Both declarations register `"event_effect": "hardware-delivery"`.
Replacement handlers inherit this effect. The host checks the saved event
identity to determine which stage of the paid order is due. The
[hardware binding](../../src/game/hardware_market.cpp) owns delivery preparation
and its notice. The world dispatcher checks that the event applied once and
consumed its queue entry.

The handler reads the stage with `host.hardware_warning()` and the captured
fields with `host.order_kind()`, `host.order_amount()` and `host.order_price()`.
With `pack-hardware-delivery-rule-v1` the handler passes a rule ID to
`host.select_hardware_delivery(rule)`. The rule may belong to the event
owner or the selected handler's pack. The bundled handler selects
`hacker-elite:hardware.market`. A separate stateless rule declaring
`hardware-delivery-v1` exports only the required `deliver` function with
the arguments above. It has the same checked `complete`, `cpu_speed`
and `has_security_slot` operations as market v2. The host prepares the outcome
from the saved order and reports whether it is a refund.

With `hardware-delivery-refund-v1`, an installation rule reads the captured
paid price from `host.order_price()`. After completing with `refund`, it
calls `host.refund_hardware_order(amount, description_key)` once. The
amount must equal the paid price. With `hardware-delivery-refund-v2`, the
rule may also credit a positive amount below the paid price. The description
is a qualified catalog key readable by the delivery rule. The host stages the
selected credit with the notice and queue consumption.

With `hardware-refund-select-v1`, a delivery rule can call
`host.select_hardware_refund(rule)` once after completing with `refund`.
The recipe may belong to the delivery rule's owner or the selected provider's
pack. The bundled delivery chooses
[`hardware.delivery-refund`](../../packs/hacker-elite/src/game/hardware/delivery_refund.lua).
Earlier rules with `hardware-default-refund-v1` can call
`host.default_hardware_refund()` for that recipe. Rules without a refund
operation also use that recipe.

A refund recipe requires `hardware-default-refund-v1` and exports stateless
`describe(paid) -> nil`. It calls `host.refund_hardware_order(amount, description_key)`
once. The bundled recipe credits the full paid price. A replacement may
credit a positive amount below that price and choose a catalog key visible
to the refund provider.

After preparation, handlers declaring `pack-hardware-delivery-notice-v1`
call `host.select_hardware_notice(rule)` to choose the notice recipe from
the event owner's pack or the handler provider's pack. The bundled handler
chooses [`hardware.delivery-notice`](../../packs/hacker-elite/src/game/hardware/delivery_notice.lua),
then calls `host.complete_hardware_delivery()` to apply the outcome and
deliver the notice together. A notice rule declaring
`hardware-delivery-refund-v2` can query `host.partial_refund()` and is required
for a partial refund to use this notice route. The bundled notice uses a
separate recipe for a partial refund. A custom handler can instead call
`host.warning_notice(from_key, subject_key, body_key, item_key)` or
`host.installation_notice(from_key, subject_key, body_key, item_key)` for
the current stage.

Earlier handlers with `hardware-delivery-effects-v1` and
`hardware-default-notice-v1` call `host.default_hardware_notice()` to use
the bundled recipe's selected provider. `hardware-default-notice-v1` also
identifies the stateless notice rule, whose `describe(kind, warning, refunded)` export
calls `host.notice` once and returns nil. With `hardware-notice-sender-v1`,
the call is `notice(sender, from_key, subject_key, body_key, item_key)`. The
sender is the stored non-Player identity. The visible From caption still uses
`from_key`. The bundled rule chooses `Uplink Corporation`. Earlier notice
providers omit the sender and retain that identity. The saved order supplies
the kind and the prepared outcome supplies both flags. The same rule supplies
compatibility notices for earlier handlers, which retain the market's catalog
scope. Default keys must be readable by the producer that stores the notice.

Earlier handlers with `hardware-delivery-effects-v1` pass the exact saved
fields to `host.prepare_hardware_delivery(kind, amount, price)`. Starting
in runtime v1259, this operation and the earlier immediate callbacks choose
their rule through the stateless
[legacy delivery selector](../../packs/hacker-elite/src/game/hardware/delivery_compatibility.lua).
It requires `hardware-delivery-selector-v1` and exports
`select(warning: boolean) -> nil`. Call `host.bind(rule)` once with a bare
name in Hacker Elite or a qualified name in Hacker Elite or the selector
provider's pack. The bundled selector binds `hardware.market` for both stages.
Earlier handlers can use `host.warn_hardware_order(kind, amount, price)` or
`host.install_hardware_order(kind, amount, price)`. With
`hardware-warning-notice-v1` the handler supplies the notice before issuing
the warning. With `hardware-install-notice-v1` the install operation returns
whether it refunded the order and the handler then supplies the notice.
The host attaches the captured amount as the item's `amount` argument and
binds the item recipe to the body's `item` argument in both stages.
The selected event provider must have catalog access to each key. The legacy
authored notice calls retain the historical sender. Providers without these
capabilities use the shared notice rule and may call `host.apply()` for
their stage.

Starting in runtime v1267, older immediate operations use the stateless
[legacy hardware delivery flow](../../packs/hacker-elite/src/game/hardware/delivery_legacy_effects.lua).
It requires `legacy-hardware-delivery-v1` and exports
`run(authored_warning, authored_install) -> nil`. The shared
[Lua sequence](../../packs/hacker-elite/src/game/hardware/delivery_effects.lua)
prepares the delivery, describes the default notice when needed, and
completes the delivery. For an authored installation, the flow stages the
effect on the candidate and returns to the handler so it can read the refund
flag and supply the notice. Legacy default notices retain the market's
catalog scope. A missing required effect or notice rejects the candidate.

Opening converts typed hardware events in place, preserving both deadlines
and insertion sequences. Each event consumes its queue entry with the checked
effects in one world transaction. If a notice cannot fit in the inbox, the
event stays queued.
Deleting a message allows the next update to retry. Invalid, failing or
cancelled providers abort preparation.
`hardware.market.*` English keys own item, credit, status and mail text.
The modem title follows `Modem ( N Gq / s )` from the native hardware table.
The `ui.details.cpu` and `ui.details.modem` keys take the
displayed `item` and a string `model` derived from the numeric offer amount.
The `ui.details.memory` key takes the displayed `item` and integer `amount`.
Base remains 0.1.0. See [native evidence](../evidence/hardware-market.md).

Version 2 adds the `security` category. Amounts 1 and 2 identify the Self
Destruct device and Motion Sensor. In `order`, `has_security_slot()` and
`has_driver_space()` observe the installed count against the current gateway
definition and the presence of a free 1 Gq slot. The default returns
`security-slot` or `driver-space` after checking credit. Delivery can call
`has_security_slot()` during installation and use `complete("security", 0,
proximity)` to install. The default refunds the captured price when the
slot has been taken. Warning and completion use the same queue and proximity
rules. Legacy version 1 providers keep their original hosts. Body 117 carries
pending security orders.

With `hardware-delivery-driver-v1`, a rule that completes with `security`
calls `host.security_driver(title, size, version)` once. Supply the size as
an integer and the version as a floating-point number such as `1.0`. The
host validates the file fields and attempts to place the file
as an unencrypted, uncompressed executable in the Drivers category.

With `hardware-slot-select-v1`, a security installation calls
`host.select_driver_placement(rule, required)` once after describing the file.
The placement rule may belong to the delivery rule's owner or selected
provider's pack. The bundled delivery selects `hardware.driver-slot` and
passes `false` to retain the installed device and notice if the file cannot fit.
Earlier providers using `hardware-driver-placement-v1` call
`host.require_driver_placement(required)` to use the default rule. With `true`,
failed placement rolls back the whole pending world update so the queued order
can retry when space is available.

With `hardware-driver-select-v1`, a delivery provider can use
`host.select_security_driver(rule)` in place of `host.security_driver(...)`
after completing with `security`. The descriptor may belong to the delivery
rule's owner or selected provider's pack. The bundled delivery chooses
[`hardware.security-driver`](../../packs/hacker-elite/src/game/hardware/security_driver.lua).
Earlier delivery providers can request that rule with
`host.default_security_driver()` under `hardware-default-driver-v1`.
The host also uses it for older delivery providers that omit driver selection.

Descriptors require `hardware-default-driver-v1` and export stateless
`describe(kind) -> nil`. The host passes the saved order's security kind.
The rule calls `host.driver(title, size, version)` once. The bundled descriptor
supplies the stock 1 Gq version 1.0 files.

Immediately before insertion, the placement rule chooses the memory position
using the bank left by earlier deliveries.
[`hacker-elite:hardware.driver-slot`](../../packs/hacker-elite/src/game/hardware/driver_slot.lua)
and its alternatives require `hardware-driver-slot-v1` and export stateless
`select(size, layout) -> integer`.
The layout has one byte per slot, with `.` for free and `#` for occupied.
Return a zero-based starting slot, or `-1` when placement should be skipped.
The bundled rule chooses the first contiguous fit. An invalid or overlapping
slot rejects the batch. A skipped placement uses the delivery rule's existing
required-placement policy. The file bank validates and publishes the insertion.

The retail starter Gateway ALPHA has no security slots. The market uses the
mounted definition to determine capacity. See [Gateway exchanges](#gateway-exchanges)
for changing the mounted model.

### Gateway device drivers

The selected [device identity rule](../../packs/hacker-elite/src/game/hardware/device_identity.lua)
requires `gateway-device-identity-v1`. Its stateless `name(kind)` export
maps `self-destruct` and `motion-sensor` to distinct, nonempty UTF-8
names of up to 127 bytes with no NULs. Delivery appends the selected name
to the saved security list. Self-destruct confirmation checks for that same
name. The bundled rule retains the existing saved names. A replacement
must keep those names if it needs to recognize devices already saved by
the bundled rule.

Software → Drivers launches the installed `Motion_Sensor` and `Gateway_Nuke`
files through the [installed driver rule](software.md#installed-software-launch-rule).
The [desktop task router](runtime.md#desktop-task-window-routing)
selects the indicator or confirmation view on launch or reopen and decides
whether to accept dismissal. Clicking the sensor sends a close request.
The [shared task canvas](../../src/app/canvas_task_window.cpp) services both
drivers in the [`gateway-devices` phase](runtime.md#desktop-task-view-services). It updates
captions and sensor appearance while a modal is open and holds queued
confirmation or dismissal requests until the modal closes.

The selected [Motion Sensor view](../../packs/hacker-elite/src/ui/tasks/motion_sensor.lua)
defines the indicator bounds, colors and tooltips. C++ supplies proximity
after a visible task observes a change. The bundled indicator uses grey for
zero, yellow for one and red for higher values.

- `open()` supplies the view state. `compose(state, instance)` declares one
  stationary [canvas region](runtime.md#view-execution) and returns `"window"`.
  The bundled view uses `host.paint_box("active-outline", rgb)` for hover and
  press and binds the region to the `"cancel"` action.
- `handle(state, phase, proximity)` publishes one
  `host.appearance(fill_rgb, tooltip_key)` and returns the state. The initial
  phase is `"initial"`. Changes use `"proximity"` with the signed observation.
  The tooltip comes from the selected view's catalog scope. Use an empty key
  to clear it. Updates retain the existing button and apply color and tooltip
  together.
- `handle(state, "cancel")` can request dismissal through
  `host.command("close", "")`, which is subject to the desktop task router.

Reload retains the sensor's last accepted reading and resumes any active
confirmation reveal from its original start time. Closing either window
retires its input callbacks.

The selected [Gateway confirmation view](../../packs/hacker-elite/src/ui/tasks/gateway_confirmation.lua)
owns the three controls, dialog state and responses. C++ resolves the catalog
keys and prepares all labels before publishing the window.

- `open()` supplies a nonempty state of at most 256 bytes.
  `compose(state, instance)` uses the [shared canvas](runtime.md#view-execution)
  and returns `"window"`. Use the task instance to make control IDs unique.
  The bundled dialog names its control actions `confirm` and `cancel`.
  A replacement layout can choose its own action names of up to 64 ASCII
  letters, digits, dots, underscores or hyphens. `hover` highlights a control
  without submitting a release. The host reserves `initial`, `device-unavailable`
  and the active observation event for its own notifications.
- `host.caption_reveal(name, control_id, label, milliseconds_per_grapheme)`
  declares a reveal for an existing canvas caption. Use its name with
  `host.reveal_title(name)`.
- `handle(state, event)` receives the layout's control action or
  `device-unavailable` and returns the next nonempty state. Call
  `host.reveal_title(key)` once to start a declared reveal on the existing
  title control. Reveal names and state names belong to the view.
- `host.command("replace", "")` requests the checked Gateway operation from
  a live control release on a confirmation task. C++ defers publication while
  a world update is pending.
  A newer input supersedes the deferred request. When the operation returns
  no replacement, the view receives `device-unavailable`.
  `host.command("close", "")` asks the desktop router in the window's
  accepted content selection to dismiss the task.
  A command retains the current state and cannot also start a reveal.
- The bundled view reveals the armed title on the first Yes and requests
  replacement on the second. No requests dismissal. A missing device starts
  the failure caption and the next Yes requests dismissal. Replacement views
  supply their own `handle` to respond to these inputs.

The stateless `hacker-elite:gateway.devices` behavior requires
`gateway-devices-v1`. `motion(previous, current) -> integer` receives a changed
signed proximity value. It returns a speed from 0 through 4 or -1 to leave
speed alone. The default returns Normal speed. `destruct(installed) -> boolean`
runs after the second Yes. True requires an installed device and one
`replace_gateway(name, cpu, modem, memory)` call. The stateless
[`hacker-elite:gateway.replacement-definition`](../../packs/hacker-elite/src/game/hardware/gateway_replacement_definition.lua)
requires `gateway-replacement-select-v1` and exports
`select(preferred) -> integer`. It reads the mounted names with
`host.definition_count()` and `host.definition_name(index)`. The bundled rule
selects the exact preferred name, including padding, or the first mounted
definition. The host validates the one-based index against the same loaded
table before changing any gateway fields. The device rule may then place
executable files using `gateway_file(title, size, category, slot)`. The
default returns false when the device is missing.

Runtime v437 adds `gateway-revelation-v1` for gateway device providers. The
same hosts are available to `revelation(elapsed_seconds, released) -> boolean`.
Elapsed whole seconds come from the running task's launch and CPU dispatch
clocks. The stateless
[`hacker-elite:world.revelation-release-fact`](../../packs/hacker-elite/src/game/campaign/revelation_release_fact.lua)
requires `revelation-release-fact-v1` and exports `released() -> boolean`.
Its `outbreak_marker()` and `scene_marker()` hosts read `revelation-released`
from the respective active providers, or return zero when absent. The
bundled rule treats either nonzero marker as a release. The default gateway
rule calls the shared reset when `elapsed_seconds > 10` and the flag is clear. Installed Revelation
requires this feature in the selected provider.

Successful replacement clears the old hardware and HUD upgrades, installs the
starting hardware and selected starter files, advances the known instance ID and
records the self-destruct flag and zero proximity. File IDs continue from the
prior bank's next ID.
The same candidate clears the live route through the checked disconnect path.
Pending orders and legal events retain their saved payloads. Both driver
confirmation and Revelation's gateway reset use the selected
[gateway-loss destination](../../packs/hacker-elite/src/app/desktop/gateway_loss_destination.lua).
Its `handle(ending_available)` receives true when the host can present the
interstitial and save. Return `connection-lost` to use that route or `desktop`
to continue in place. The default uses Connection Lost when available.
It prepares the screen and saves the playable replacement before leaving the
session. The Desktop route uses the normal autosave and logoff lifecycle.
Its [toolbar selector](runtime.md#hud-toolbar), [pane policy](runtime.md#gateway-loss-pane-policy)
and [overlay policy](runtime.md#gateway-loss-overlay-policy) run before the
checked disconnect. An invalid route, failed preflight or failed checked save
leaves the live gateway in place.
The [timed form](runtime.md#timed-endings) begins blank, reveals its message
after more than four whole seconds and enables Return to Login more than
four whole seconds later.

On login the saved gateway flag is consumed during playable recovery. A ready
exchange takes precedence. Recovery opens the [upgrade notice](#gateway-upgrade-notice)
and connects to the known Uplink Public Access Server. A missing host or
refused connection leaves the page usable while disconnected. See the [native recovery
sequence](../evidence/obituary-ui.md#gateway-connection-loss) and the [driver
evidence](../evidence/hardware-market.md#security-device-drivers).

## Gateway catalogue recovery

The C++ [gateway catalogue](../evidence/gateway-catalogue.md) preserves source
order, resource precedence, image indices, costs, upgrade capacities and raw
legacy descriptions. Same-line descriptions are limited to 255 bytes regardless
of translation. The parser does not correct descriptions, decide admission or
quote prices. The [fixture](../../tests/fixtures/gateway-catalogue.json)
records the native definitions and expected behavior.

### Gateway catalogue contract

The stateless target `hacker-elite:gateway.catalogue` uses
`gateway-catalogue-v1` and `ContentSet::activate` for defaults
and explicit replacements. It declares exactly these exports:

| Export | Arguments | Result |
| --- | --- | --- |
| catalogue | none | nil |
| quote | candidate source index, current source index, both integers | integer credits |

Each export returns exactly one primitive value. catalogue must explicitly
return nil, as in the existing script execution contract.

The C++ GatewayCatalogue owner copies the parsed definitions before activating
the provider. The snapshot stays fixed if the original resource owner reloads.
Lua source indices are one-based declaration indices, independent of sorted row,
translated text and the attached source image index. There is no VM or catalogue
cursor in a save. An unloaded resource catalogue rejects before activation.

| Host | Contract |
| --- | --- |
| count() | Number of available source definitions. Catalogue sees 1–128 mounted definitions. Quote may also see one installed definition. |
| name(index) | Exact legacy name bytes, including padding; never a translated caption. |
| description(index) | Raw legacy description bytes, before correction or localization. |
| value(index, field) | Integer metadata. Fields are cost, cpus, memory, upgrades, security, bandwidth, width, height and dynamic. `dynamic` is 1 for a discovered definition and 0 for a stock definition. Memory is the slot count. |
| offer(index, nameId, descriptionId) | Append a catalogue row for the source definition. Pass qualified plain-text catalog IDs, or two empty strings for the authored text of a discovered model. Only valid during catalogue. |

Read hosts work only inside either export, never at module load. Indices must
identify a source definition; unknown fields reject. Each source may be offered
once. Offered definitions require positive CPU/memory capacity and bandwidth as
an engine integrity constraint. Empty offer lists are allowed. Supplied catalog IDs must both resolve in English
through the selected provider's own namespace or direct dependencies. Other locales resolve when
the C++ view presents them. No filesystem, presentation, mutation, RNG or clock
host is provided.

C++ quote callers identify an offered row and the current gateway. Lua receives
the two source indices and may query their frozen data. Runtime v509 appends a
quote-only current source when the installed definition differs from its mounted
entry or the mounted entry is missing. The current index identifies this copy.
Catalogue providers still receive only mounted definitions. Older profiles use
the matching mounted definition and require it to be usable for a quote.
Its integer result must fit signed 32-bit credits, including negative values.
Quote is a read-only query; authors must return the same result for the same
source pair within the frozen snapshot. It must not advance a gameplay rule.
Provider error, wrong result, exhausted budget or cancellation retires that
owner without retrying the default. Calling offer during quote rejects. Quotes
do not debit, grant, schedule or authorize an exchange.

The default provider skips unusable definitions and sorts by cost, then unsigned
legacy name bytes as native strcmp does. Each row keeps its source definition
and image identity. Its quote is candidate cost minus current cost times three
integer-divided by four. The bounded nonnegative resource costs make this exact
for the recovered x87 expression, including truncation; no binary32 store or
new numeric host is introduced.

Known stock names map to `gateway.catalogue.definition.<id>.name/description`
catalog entries. English preserves native name padding and corrected description
text, including VIRTUANET. An unknown stock model still requires an explicit
text mapping. For a discovered definition, the default shows its authored name
and description. A replacement provider can offer either its own qualified
catalog IDs or the authored pair.

The mounted catalogue also loads single model definitions from `data/gateways/`.
A definition starts with the model name, followed by its numeric fields,
description and slot coordinates. The same filename stem identifies the
thumbnail `<stem>_t.tif` and layout image `<stem>.tif` under `graphics/gateway/`.
The trade-in quote, hardware capacity and save reopening use the same exact
model name as the catalogue. Legacy names retain their original bytes in the
[save record](sessions.md#saves-and-compatibility) and use the resource text
conversion for display. Purchased gateways retain their definition. Keep their artwork mounted. [Native discovery and admission](../evidence/gateway-catalogue.md#additional-gateway-definitions).

Runtime v508 adds the discovered-model metadata field and authored label pair
to the existing host signatures. The catalogue is transient. Saved exchanges
retain the model name and capacities through the existing save contract.

Default availability/order/quote data belong in the base pack; the view, reveal,
scrolling, input and localization layout belong in C++. Native description
correction must map to default data/catalogs, with raw external bytes retained
separately. Legacy names and image indices remain resource identity, independent
of translations and sorted rows. Defaults/custom providers must use the same
ContentSet::activate path and reject unsupported identities/errors without
silently calling defaults. Viewing/quotes do not authorize or complete an exchange.
The evidence ledger is kept with the native observations.

### Gateway catalogue presentation

The [Lua screen](../../packs/hacker-elite/src/ui/screens/gateway_catalogue.lua)
owns the layout, navigation, text, reveal times and confirmation flow for
Internal Services → Gateway upgrades. Replace `hacker-elite:gateway-catalogue`
through the [view API](runtime.md#presentation-views). The
[game entry](runtime.md#game-entry) maps both the list and confirmation
form to the `gateway-catalogue` tutorial observation. The
[remote view](../../src/app/remote_view.cpp) checks the connection,
principal, access epoch, session revision and registration. It keeps the
original list controls while the form is open and restores them on Cancel.
The [offer adapter](../../src/app/gateway_offers.cpp) uses the session's
selected catalogue and exchange rules across view reloads.

`handle(state, action, running, value, count, selected, offset, quote, balance, mode, pending)`
receives a one-based slot or a zero-based scrollbar position during input.
The selected offer is a one-based index or zero. `pending` reports a queued
order. On Upgrade the default opens the matching confirmation for an
affordable selection. A view can leave the catalogue open by returning without a
command. The default view ignores Return and paused Escape. Pointer Close
works while paused. Use these commands.

| Command | Effect |
| --- | --- |
| `inspect` | Pass the absolute one-based index of a visible slot as decimal text. An empty slot clears selection and retains the details. |
| `review` | Open purchase confirmation for the affordable selection when the order queue is empty. |
| `show-pending` | Open the Cancel-only confirmation for a queued order. |
| `cancel` | Restore the catalogue with the selection and offset intact. |
| `purchase` | Recheck the reviewed quote and prepare an [exchange](#gateway-exchanges). Only available on confirmation. |
| `close` | Return to the same host menu. |

All commands in the table except `inspect` take an empty argument.
Before the first composition on open or reload, `handle` receives
`catalogue-opening`. For this event, `value` is the installed model's
one-based offer index, matched by exact saved name, or zero if absent.
Use `host.command("select-initial", index)` with the chosen index as decimal
text. The default selects the installed offer. Zero or an omitted command
starts with an empty selection. The host checks the index against the
catalogue before publishing controls.

`compose(state, address, initial, count, selected, changed, mode, previous, balance, outcome, selection)`
uses the [sheet and form bindings](runtime.md#sheets-and-forms). Return
`"list"` in the empty mode and `"form"` in `review` or `pending`. The selection
flags are booleans. `previous` is the process-local row offset, retained
across visits and session replacement. `selection` is the one-based offer index
or zero when no offer is selected. Scrolling leaves the selected gateway unchanged.

The host sends `refresh` when the visible catalogue's account data or
installed gateway changes. The bundled view returns its current state to
recompose the list. Return an empty string to keep the current presentation
until an interaction or a later change. The host records a deferred change
and checks the live quote before opening a purchase review.

Use `cell` for `name` and `description` and `number` for `quote`, `cpus`,
`memory`, `security` and `bandwidth`. Index zero reads the selection or the
`pending` name. Memory slots each represent eight Gq. Call `host.picture`
with `source:N` for the Nth mounted definition or `offer:N` for the Nth
offer. Both indices start at one. The bundled view draws `source:1` on open
and uses the selected offer for the preview. Earlier views can use `first`
and `thumbnail` for the same lookups.

The [thumbnail artwork view](../../packs/hacker-elite/src/ui/screens/gateway_thumbnail_artwork.lua)
`hacker-elite:gateway-thumbnail-artwork` exports `select(key, selected)`.
It interprets the picture key and returns a stem without an extension.
It can read `host.image_index(list, row)` and `host.artwork_stem(list, row)`
for the `source` or `offer` list. Rows are one-based. The selected definition's
image index is zero-based and its authored artwork stem is empty for numbered
definitions. The bundled policy uses `gateway_t<index>` for numbered thumbnails
and appends `_t` to authored stems. C++ validates the selected stem and loads
`graphics/gateway/<stem>.tif` from mounted resources during candidate preparation.
Reloading the catalogue can replace this selector while retaining the current
gameplay providers. An invalid selection or failed load leaves the accepted
catalogue in place.

The [reference layout and timing](../evidence/gateway-catalogue.md#view-and-input)
apply to stock English. Other providers and locales use measured columns.

During purchase preview, the view receives the proposed balance and
`ordered`, `credits`, `quote`, `denied` or `pending`. Otherwise the outcome
is empty. Use `host.alert(titleKey, bodyKey)` once on refusal.

When Proceed finds an already queued order, `handle` receives
`purchase-pending` with the current review facts and input value zero.
The default issues `host.command("show-pending", "")` to replace the
review with the pending confirmation. Returning without a command restores
the catalogue and passes the `pending` outcome to its composition.
Both destinations retain the selected offer and existing order. An invalid
action or failed preview retains the current confirmation.

### Gateway exchanges

The bundled view opens a separate confirmation for an affordable selection. The displayed
quote is bound to the definition and rechecked on Proceed. A change to the
installed gateway's name or saved definition refreshes the trade-in prices
when the list returns. Cancel preserves the selected offer and scroll position.
If an order is already scheduled, the page identifies it and offers Cancel
without another Proceed. The balance
check uses the selected Player balance when linked accounts are captured.
The signed charge posts against the current account. Negative quotes credit it.

`hacker-elite:gateway.exchange` uses `gateway-exchange-v2` and
`behaviors-v1` with no private VM state. `order(price, balance, date, pending)`
returns a future integer deadline, 0 for insufficient credits, -1 for an
existing order, or -2 for a declined order. `random_minute()` provides at most
one draw from 0 to 59 on the candidate. The default schedules preparation for
24 game hours plus that draw in minutes.

With `gateway-order-effects-v1`, an accepted order calls
`host.charge_gateway()`, `host.queue_gateway_exchange(deadline)` and
`host.order_notice(from_key, subject_key, body_key)` once each in that order,
then returns the same future deadline. Draw the random minute before charging.
The host binds the charge and queue operations to the confirmed quote and
captured definition. The notice keys must be qualified and readable by the
selected provider. C++ assigns the gateway service sender identity and publishes
the charge, RNG, scheduled definition and mail together. A refusal must return
before staging effects. An error discards the candidate, including any staged mail.

After an earlier provider returns a positive deadline,
[`hacker-elite:gateway.order-legacy-effects`](../../packs/hacker-elite/src/game/hardware/gateway_exchange.lua)
runs the same charge and queue steps, then calls `host.send_gateway_order_notice()`.
The adapter requires `gateway-order-legacy-v1` and one stateless
`run(deadline) -> nil` export. Providers declaring `gateway-order-notice-v1`
supply a recipe through the same three-key call during `order`. For older
providers, the send operation uses the shared recipe for `ordered`.

On a world update strictly after the deadline, the shared queue dispatches
the order by pack and event name. The
[Lua handler](../../packs/hacker-elite/src/game/hardware/gateway_exchange_event.lua)
for `hacker-elite:events.gateway-exchange` requests one checked Ready transition.
The owning declaration registers `"event_effect": "gateway-exchange"`.
Replacement handlers inherit this effect and receive the saved paid order.
The host requires the canonical exchange event identity when it decodes the
order. The native delivery binding tracks the staged exchange and Ready
notice through completion.

A handler can read the saved name with `host.exchange_definition()`, the
captured limits with `host.exchange_cpu_limit()`, `host.exchange_memory_limit()`
and `host.exchange_security_limit()`, and the model value with
`host.exchange_value()`. With `pack-gateway-delivery-rule-v1` the handler
calls `host.select_gateway_delivery(rule)` to stage the order once. The rule
may belong to the event owner or the selected handler's pack. It can name
`hacker-elite:gateway.exchange`, as the bundled handler does, or a stateless
behavior declaring `gateway-delivery-v1` with one required export,
`deliver(date, deadline) -> boolean`. The host passes the candidate clock
and saved deadline. The export has no host operations.

After staging, a handler declaring `gateway-ready-sender-v1` calls
`host.send_gateway_ready_notice(sender, from_key, subject_key, body_key)` once.
The saved sender identity must be nonempty UTF-8 of at most 127 bytes, with
no NUL and distinct from `PLAYER`. The display fields use qualified catalog
keys available to the handler. The bundled handler supplies `Uplink Corporation`.
Earlier staged handlers pass only the three catalog keys.
The host commits the Ready state, mail and queue consumption together.
A false delivery result, unavailable rule, invalid or missing notice, or full
inbox aborts the candidate and leaves the paid event queued for retry.

The [exchange sender policy](../../packs/hacker-elite/src/game/hardware/gateway_exchange_sender.lua)
`hacker-elite:gateway.exchange-sender` declares `gateway-exchange-sender-v1` and
exports stateless `sender() -> string`. It supplies the sender for order
confirmations and removal notices. A staged Ready handler declaring the feature
can call `host.select_gateway_ready_sender(rule)` to read an eligible sender
policy from the event owner or the selected handler's pack. The bundled handler
selects `gateway.exchange-sender`. Earlier handlers can read that same rule with
`host.gateway_exchange_sender()`. A handler can also send an explicit identity.
Sender identity is stored separately from the catalog keys.

Earlier handlers declaring `gateway-ready-effects-v1` can stage the exact
saved name with `host.stage_gateway_exchange(definition)`. Handlers with
`gateway-ready-notice-v1` can use
`host.deliver_gateway_exchange(definition, from_key, subject_key, body_key)`.
Legacy handlers use the one-argument delivery operation or `host.apply()`
and receive the shared recipe for `ready`. Starting in runtime v1260, these
operations select their rule through the stateless
[legacy delivery selector](../../packs/hacker-elite/src/game/hardware/gateway_delivery_compatibility.lua).
It requires `gateway-delivery-selector-v1` and exports `select() -> nil`.
Call `host.bind(rule)` once with a bare name in Hacker Elite or a qualified
name in Hacker Elite or the selector provider's pack. The bundled selector
binds `gateway.exchange`.

Starting in runtime v1266, the one-call delivery operations use the stateless
[legacy ready flow](../../packs/hacker-elite/src/game/hardware/gateway_delivery_legacy_effects.lua).
It requires `legacy-gateway-ready-effects-v1` and exports
`run(authored: boolean) -> nil`. The flow calls `host.stage_gateway_exchange()`
once for the captured order, followed by `host.send_gateway_ready_notice()`
for supplied keys or `host.send_legacy_gateway_ready_notice()` for the
selected legacy recipe. The authored notice retains the event handler as
its producer. The legacy recipe retains `hacker-elite:gateway.exchange`.
Missing, premature, or mismatched notices reject delivery.

The payload retains the purchased order and optional definition snapshot.
Opening converts typed orders in place, preserving the saved deadline and
insertion sequence. The default `gateway.exchange` rule accepts the first due
dispatch. Legacy providers using `gateway-exchange-v1` accept delivery
automatically. The current gateway remains live until the exchange is installed.

The stateless
[`hacker-elite:gateway.restore`](../../packs/hacker-elite/src/game/hardware/gateway_restore.lua)
behavior requires `gateway-restore-v1` and exports
`restore(restored, ready_exchange, self_destructed) -> string`. The default
returns `exchange` for a ready order on restore, `recover` for a saved
self-destruct flag if no order is ready, and `keep` otherwise.
`exchange` requires the captured ready order and `recover` requires the
saved flag. Both require a restored session. A replacement may return
`keep` to defer the transition or recover a gateway while retaining a ready
order.

The host applies the selected transition to the pending session. Exchange
installs the captured definition, clears the self-destruct flag and advances
the instance ID. The bundled install rule resets proximity to zero. Recovery
clears the flag and preserves the
captured gateway. Both lead to the [upgrade notice](#gateway-upgrade-notice).
A rejected policy discards the candidate and leaves the stored session intact.
The [native restore evidence](../evidence/obituary-ui.md#gateway-connection-loss)
records the precedence used by the bundled rule.

`install(cpu_count, memory, security_count, max_cpus, max_memory, max_security)`
may inspect and remove CPUs by one-based index, trim memory to the captured
capacity and remove security by one-based index. The default removes the
slowest CPUs first and preserves the positions and identities of files that fit.
A provider declaring `gateway-install-effects-v1` uses
`host.prepare_gateway_removal_notice()` once after the devices fit, then
`host.complete_gateway_install()` once to transfer the captured definition.
The device operations close when notice preparation succeeds.
With `gateway-install-removal-rule-v1`, pass a composer to
`host.prepare_gateway_removal_notice(rule)`. Bare IDs resolve in Hacker Elite.
Qualified IDs can name a behavior in Hacker Elite or the selected installation
provider's pack. The bundled installation names `gateway.exchange-removals`.
The zero-argument operation uses that same target for older providers.
With `gateway-install-proximity-v1`, use
`host.complete_gateway_install_with_proximity(proximity)` for completion.
The value must fit signed int32. Before completion, the rule can read the
old proximity through `host.gateway_proximity_known()` and
`host.gateway_proximity()`. Reading an unknown value fails. The older
completion operation preserves the zero reset.

With `gateway-install-notice-v1`, the install rule may call
`host.send_gateway_removal_notice()` once after completion. The call stages
the prepared mail if the composer supplied one. The default rule calls it
after every completed installation. A replacement can omit it to suppress
delivery.

Older install rules use the stateless
[`hacker-elite:gateway.install-legacy-effects`](../../packs/hacker-elite/src/game/hardware/gateway_exchange.lua)
after their callback returns. It requires `gateway-install-legacy-v1` and
exports `run(already_completed) -> nil`. The bundled rule prepares the removal
notice and completes installation when the provider only fits the hardware.
It then requests removal mail. A provider that completed installation itself
receives only the remaining mail step through this compatibility rule.

The completed transfer and any removal mail stay on the private restore
candidate until publication. Missing a required completion step or failing
after staging the mail rejects the whole candidate.

If hardware was removed, the selected composer uses `gateway-exchange-v1`
with no state schema and sees the removed items in operation order.
`host.item_kind(index)` returns `cpu`, `memory` or `security` for a one-based
item index. `host.item_label(index, key)` formats an authorized English
catalog key with the item's named argument (`speed`, `amount` or `name`
respectively). Security items also accept an empty key for the saved device
name. The [bundled composer](../../packs/hacker-elite/src/game/hardware/gateway_exchange_removals.lua)
joins the labels with newlines.

With `gateway-removal-notice-v1`, `compose_notice(count)` returns nil and may call
`host.removal_notice(from_key, subject_key, body_key, items)` once. The keys
must be qualified and readable by the selected provider. The host supplies
the `items` body argument, assigns the gateway service sender identity and
stages the mail with the completed exchange. Older providers return a
string from `compose(count)`. The stateless
[`hacker-elite:gateway.exchange-removal-admission`](../../packs/hacker-elite/src/game/hardware/gateway_exchange_legacy_notice.lua)
requires `gateway-removal-admission-v1` and exports `admits(items) -> boolean`.
The bundled rule admits a nonempty summary to the shared `removed` recipe.
An authored composition that omits the notice call suppresses mail. An error
rejects the proposed restore and leaves the saved Ready transfer available
for retry.

The bundled order, Ready and removal handlers import the same
[notice recipes](../../packs/hacker-elite/src/game/hardware/gateway_exchange_notices.lua).
Compatibility calls use the stateless `hacker-elite:gateway.exchange-legacy-notice`
behavior, which requires `gateway-legacy-notice-v1`. Its `describe(stage)`
export takes `ordered`, `ready` or `removed`, calls
`host.notice(from_key, subject_key, body_key)` once, and returns nil.
Compatibility notices retain the exchange provider's catalog scope, including
the `items` argument on removal notices.

Body 146 retains the full purchased definition in the pending order, the Ready
transfer and the installed gateway. After purchase, editing or removing the
mounted definition leaves the bought model's limits and slot layout intact.
Hardware limits, tool bandwidth and trade-in value use the installed snapshot.
The existing player-runtime rule still owns the valuation used by the obituary.
The market continues to list mounted offers. Earlier records use their existing
mounted-definition lookup where a definition is needed. Artwork is still loaded
from mounted resources. [Native evidence](../evidence/gateway-catalogue.md#owned-definitions-through-exchange)

### Gateway upgrade notice

The default [Desktop entry](runtime.md#gateway-dialogs) selects `gateway.upgrade` for a completed
[exchange](#gateway-exchanges) or [recovery](#gateway-device-drivers).
The [view](../../packs/hacker-elite/src/ui/screens/gateway_upgrade.lua)
receives the local gateway address as the second argument to `compose`
and returns `"form"`. It uses the shared message layout,
a 2000 ms reveal and the `desktop.gateway.continue.tooltip` hint.
If preparation fails, the existing desktop or login and saved session survive.

Recovery attempts the pack-selected connection once after session publication. The
[notice controls](security.md#disconnection-notice) use the connection at
dismissal. Lua requests `open` with `public-server.menu` after a successful
reconnect. Desktop validates that the public server is still connected.
An exchange or failed reconnect returns to `gateway.links`. F5 preserves
the reveal start time and route without reinstalling hardware or redialling.

### Chapter-three progression

`select-future` starts chapter three through the same selected `advance`
export. See the [tutorial contract](tutorial.md).
There is no saved chapter or VM state.

Default Lua owns 28 narrated entries and the final menu return, inherited Next/
latch values and all objective predicates from
[the native contract](../evidence/tutorial-chapter-three.md). Existing invocation
snapshots gain five semantic page tags. The game entry maps Help, Mission Board
and Gateway Catalogue roles to tags independently of translations. For native
ComputerScreen type 33, Lua accepts main-menu, help-root or help-menu at Internal
Services. The exact Help/ gate accepts only help-root; the exact Internal
Services Main Menu gate accepts only main-menu. Mission-board and gateway-
catalogue gates require those actual pages at the correct host. The accepted
empty mission bank needs no fabricated offer to progress.

C++ owns chapter-picker input, the existing speed-control hints and the five
1000-ms reveals; other chapter-three captions use 3000 ms. Next may latch during
reveal, and each eligible task Tick advances once. Menu entry, Skip, cancellation
and Close retain owned-hint cleanup. Both chapter-three labels dispatch the
public select-future event; the custom Finance provider replaces its objective
and narrative through that same API. Temporary unsupported-chapter intent,
request and catalog feedback are removed.

Twenty-eight tutorial.future.* English/pseudo entries retain native text and
[provenance](../evidence/tutorial-chapter-three.md).
Descriptions of pay, ratings, gateway exchange and security remain narration.
The tutorial cannot grant software, generate/accept a mission, debit a gateway,
change ratings or alter RNG. Restore/recreation starts fresh chapter one.
T13's whole-plan acceptance and L3's recurring-rule save/restart proof remain
separate gates.
