# Internal Services gateway catalogue

T12a3a, 2026-11-12. Read-only recovery establishes the catalogue before adding
its missing definition data, selected rules and C++ view. Exchange/purchase stays
unsupported; viewing a catalogue must not schedule or complete an exchange.

## Native reference

Project `/Users/alex/Uplink.gpr`, program `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, base 0x08048000, 6,710 functions. The analyzed/imported
identity and original ELF match SHA-256
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Reads retain revision 1792877132011:770c9b27:3, unsaved false. The manager's
basename/path doctor mismatch remains; exact-program MCP reads succeed. No
annotations, repairs or native execution were performed.

| Qualified native function | Address | Observed contract |
| --- | --- | --- |
| WorldGenerator::GenerateUplinkInternalServicesSystem | 0x0815f5e0 | Gateway upgrades opens page 8, security 10. Generic screen type 32 has title Uplink, subtitle Exchange gateway and next page 1. |
| ChangeGatewayScreenInterface constructor / Create | 0x0808e070 / 0x0808cfc0 | Constructor selects index 0. Create registers ten rows and details, then selects the definition whose exact padded name matches the current gateway. |
| ChangeGatewayScreenInterface::ShowGateway | 0x0808cd00 | Store the selected absolute index, dirty all ten rows, reveal stats/description and replace the thumbnail. Invalid selection retains previous details. |
| ChangeGatewayScreenInterface::GatewayButtonDraw / Click | 0x0808dc40 / 0x0808db70 | Resolve row plus baseOffset. Draw real names/quotes and affordability; clicking selects regardless of funds. Invalid rows clear their rectangle. |
| ChangeGatewayScreenInterface::GetGatewayPrice | 0x0808c540 | New definition cost minus the truncated 75-percent credit for the current definition. Invalid candidate returns zero; missing current definition asserts. |
| ChangeGatewayScreenInterface::ScrollChange | 0x0808cc60 | Change baseOffset and dirty rows; selection/details do not change. |
| ChangeGatewayScreenInterface::InfoTextDraw / GatewayPictureDraw | 0x0808c520 / 0x0808d6b0 | Description forces bordered text drawing; picture uses image drawing and a white border. |
| ChangeGatewayScreenInterface::CloseClick / EscapeKeyPressed | 0x0808dab0 / 0x0808db50 | Run the configured next page on the same computer; Escape invokes Close and returns true. |
| ChangeGatewayScreenInterface::ReturnKeyPressed / Remove | 0x0808c280 / 0x0808c3f0 | Return is false. Remove retires headings, rows, scrollbar, picture, stats, description and buttons. |
| GatewayDef::LoadGatewayDefinition / VerifyCorrectness | 0x081174f0 / 0x081158a0 | Retain exact name, eight numbers and description; clamp negative cost and rewrite the anonymity claim below. World admission requires positive CPU/memory/bandwidth. |
| World::CreateGatewayDef / GatewayDef::GatewayDefComparator | 0x08170910 / 0x081162a0 | Admit valid definitions and sort ascending cost, then strcmp of exact names. |

The vtable at 0x0819b3e8 confirms Create, false Return and Escape-to-Close at
slots +0x38/+0x3c/+0x40. ScreenID 0x0808c290 returns 32. Tutorial chapter-three
step 20 requires Internal Services and remote interface type 32; clicking an
unavailable menu option does not satisfy it.

## View and input

Reference geometry is fixed; localization needs measured layout before publication.

| Control | Rectangle / drawing |
| --- | --- |
| Headings | (80,60,350,25), (80,80,350,20) |
| Gateway Name and Cost | (20,120,220,15) |
| Ten row slots | (20,140+20*i,220,15); name at x+5/baseline y+10, quote right-aligned with ten-pixel inset |
| Optional scrollbar | (5,140,15,200), total definitions, visible 10; absent for ten or fewer |
| Picture | (245,120,200,140), selected thumbnail, white border |
| Stats | (245,270,110,30), (355,270,110,30) |
| Description | (245,315,200,70), cleared/clipped text with TextBorder forced on |
| Upgrade / Close | (20,350,220,15), (20,370,220,15) |

Rows alternate DarkPanelA/B by absolute catalogue index. Hover uses
PanelHighlightBorder; otherwise selection uses PanelBorder. Names and quotes use
DimmedText only when balance is below the quote, otherwise DefaultText. Selecting
an unaffordable gateway still displays its details. Invalid row selection removes
the selected-row highlight while retaining prior details; the selected index is
written before validation. No automatic scroll-to-selection is present.

Stats read Max CPUs, memory slots times eight Gq, Max Security and bandwidth Gqs.
Their caption duration is byte-length times 50 ms through EclRegisterCaptionChange
0x08178780. Description duration is 1500 ms. Selecting the same row restarts these
captions and thumbnail preparation. C++ owns this presentation timing and UTF-8
reveal; the default values/text must retain the native contract.

baseOffset is process-global at 0x082067e4, initialized zero. Its only recovered
write is ScrollChange; Create reads it for the scrollbar and both row callbacks
read it for their absolute indices. Constructor/Remove do not reset it. Preserve
this transient UI ownership explicitly rather than adding a saved Lua cursor.
The usual positive-speed keyboard, modal and foreign-window gates still apply.

## Price and definition data

The GetGatewayPrice assembly at 0x0808c5c4..0x0808c5f7 loads the current integer
cost with FILD, multiplies by the binary32 constant 0.75 at 0x0819b3dc, changes
the x87 rounding control to truncate, FISTPs to an integer, restores the old
control word and subtracts that credit from the new cost. There is no intermediate
binary32 store. The decompiler's float cast and ROUND spelling must not be used
as evidence for narrowing or nearest rounding. Under the recovered x87 profile,
bounded nonnegative costs permit an exact integer three-quarters calculation in
Lua; no new floating-point host is justified by this expression.

Quotes can be negative and are not clamped to zero. Selecting the current gateway
still quotes its unreimbursed quarter. ALPHA costs 15000, so its current-gateway
quote is 3750, above the initial 3000 balance. Native GetBalance is the person's
balance; standalone currently supports one account. Future multi-account charging
and actual exchange need their own implementation/evidence.

[The metadata ledger](gateway-catalogue.json) records all ten retail definitions,
exact padded identity bytes, source image indices, costs/capacities and raw versus
native descriptions. Both resource layouts supply the same 5087-byte
data/gatewaydefs.txt, SHA-256
360840be305207ad463cdc14cc31c03b856a7ef0c39bd64f9f73845e4ea9ed04.
Native sorting currently leaves their declaration order unchanged; images remain
attached to their declaration indices, not a later sorted row number.

The VIRTUANET description contains the exact claim that its embedded broadband
radio makes capture impossible. Native loading replaces that entire description
with A good small all rounder. Preserve the raw external bytes and the recovered
default text decision separately. This is not justification for adding the claim
or its replacement as unexplained C++ presentation literals.

WorldGenerator::LoadDynamicsGatewayDefs 0x08155180 also reads data/gateways/*.txt,
derives gateway/<basename>.tif and <basename>_t.tif and admits/sorts them through
the same world operation. The current standalone resource catalogue loads only
the base table. Dynamic-definition discovery/authoring remains unsupported and
must not be silently advertised as implemented by the base-table view.

## Standalone slices and limits

At recovery, GatewayDefinitions discarded cost, upgrade capacity and description.
T12a3b1 below now retains them. Its existing stricter numeric,
allocation and legacy-name constraints are documented in
[the parser evidence](gateway-definitions.md); native admission/sorting is a
separate contract. Both recovery-time installed reports match the recovered names,
image indices, slot counts, bandwidth and dimensions, but expose none of the
discarded fields.

- **T12a3b1:** retain raw resource metadata and expose it through the probe below.
- **T12a3b2:** define selected catalogue/quote rules through
  ContentSet::activate. Keep stable resource identity separate from localized
  names/descriptions. Define the catalogue/string contract before enabling it,
  including the native description correction, unknown/custom definitions and
  current single-account/dynamic-loader limits. Default quote, availability and
  catalogue ordering belong in base Lua/data; parsing, usable-definition
  integrity, identity and bounds belong in C++.
- **T12a3c:** add the authenticated C++ page, selected data/quotes, real thumbnails,
  caption timing, scrolling, input, measured localization and checked replacement.
  Check current/invalid selections, live funds, stale callbacks, rollback and
  custom rules separately. Upgrade must report unsupported rather than deduct,
  schedule or fabricate an exchange.

BuyClick 0x0808d9b0 admits confirmation only when funds cover the quote. The
recovered BuyConfirmClick 0x0808d750 changes balance, schedules an event after
1440 plus RandomNumber(60) minutes and sends a notice. Full pending exchange,
cancellation, completion/equipment transfer and reconnect behavior are outside
this slice. Return-to-menu and catalogue viewing do not require them.

T12a3a changed no production code, Lua API, runtime, provider, catalog or save
field. Static control flow, assembly, vtable/global
reads and resource byte/probe comparisons do not establish native runtime,
raster/audio, physical input or other-platform parity. Both full plans stay open.

## T12a3b1 retained resource metadata

GatewayDefinition now owns cost, maxUpgrades and the raw legacy description.
Fresh LoadGatewayDefinition recovery confirms the eight integer fields and
256-byte description buffer under the same reference revision, unsaved false.
The standalone parser retains its stricter same-line/unsigned dialect: it takes
the numeric line's remainder after leading ASCII whitespace, retains internal
and trailing bytes and permits an empty description without consuming slot data.
More than 255 bytes reject rather than truncate or partially replace the catalogue.
Cost/upgrade capacity retain the existing 0..999999999 bounds.

Resource precedence, declaration order, exact names, source image indices and
coordinate semantics are unchanged. This mechanism does not apply the VIRTUANET
rewrite, admit/sort usable definitions or calculate quotes. Those decisions and
their localized text contract remain selected-rule work in T12a3b2. C++ owns byte
validation; base Lua/catalogs will own game content and price policy.

The public --gateways probe adds cost, max_upgrades and description_hex. Both
legacy byte fields are hex so non-UTF-8 input cannot corrupt JSON output. It
prepares the whole report before printing; rejected input has no partial report.
Synthetic checks cover high-bit bytes, whitespace, empty/bounded/oversized
descriptions, numeric bounds, retained old entries and both dataset precedences.
Retail checks compare all ten entries against the committed ledger, including
the uncorrected VIRTUANET description. Exact commands/results and limitations
are recorded in [PROGRESS.md](../../PROGRESS.md).

No original implementation or retail files are imported. No new dependency,
Lua API/host, provider, catalog entry, saved field or gameplay identity is added.
The catalogue view, actual exchange and dynamic definition discovery stay pending.

## T12a3b2 selected catalogue and quotes

[GatewayCatalogue](../../src/game/gateway_catalogue.h) owns a copied resource
snapshot and activates the selected gateway.catalogue provider. Fresh read-only
VerifyCorrectness, GatewayDefComparator and GetGatewayPrice/disassembly reads
retain the same reference identity/revision, unsaved false. The implementation
uses the proven integer cost/load/multiply/truncate order; no decompiler float
cast or binary32 intermediate is carried into the default rule.

The [public API](../CONTENT_PACKS.md#gateway-catalogue-contract) defines five
phase-scoped read/declaration hosts, one-based source indices and stateless
catalogue/quote exports. C++ validates usable capacity, unique source identities,
catalog authority and signed 32-bit quote results. It does not sort, calculate a
credit, replace description text or fall back after a provider error.

Default Lua skips unusable definitions, sorts cost then unsigned name bytes and
quotes new cost minus current cost times three divided by four, truncated. This
is exact within the supported nonnegative resource bounds. Catalogs map the ten
known names to twenty semantic name/description IDs. English retains native
padding and the recovered corrected descriptions; pseudo-localization is
authored separately. Raw descriptions remain available to rules without
overriding catalogs. Unknown usable names require explicit selected text mappings.
The [provenance](../../packs/org.hackerelite.base/provenance/gateway-catalogue.json)
records all twenty English hashes against the resource ledger/native correction.

The public replacement changes ordering, the credit to 80 percent and ALPHA's
description. It uses the same activation, source and text-authority contract as
the default. Synthetic checks compare all ten native entries, shuffled sources,
equal-cost names, current/negative quotes and exact truncation boundaries at
16777219 and 999999999. Other checks cover owned snapshot/selection lifetimes,
raw legacy bytes, empty/custom mappings, invalid phases/indices/fields/text,
schema/signature/features, budgets, result bounds, cancellation and no fallback.
Optional retail mode repeats the default comparison through each resource loader.

Base 0.120.0/runtime v119 version the new host surface and seventeenth provider.
Numeric patches and body 8 are unchanged; no catalogue cursor, VM or quote is
saved. No additional source implementation or retail files are imported. This
headless contract does not implement interface type 32, prove native rendering
or satisfy chapter three. T12a3c, exchange/dynamic discovery and both plans remain
open. Exact local/installed/sanitizer checks are recorded in PROGRESS.md.

## T12a3c authenticated page

Fresh read-only Create/ShowGateway/row drawing, caption, image and scrollbar
reads use the reference identity/revision above. Create always prepares source
thumbnail 0 and accessing captions, then selects the offered definition matching
the current raw name. It creates ten row controls even for fewer offers. A valid
selection replaces the thumbnail and starts three independent caption changes;
an invalid index retains the previous picture/captions after changing selection.
ScrollChange changes only the global offset and dirties the rows.

Additional drawing/lifetime anchors:

| Function | Address | Observed contract |
| --- | --- | --- |
| imagebutton_draw | 0x08055b00 | Scissor to the control and draw the bitmap at its origin without stretching. |
| Image::Draw | 0x08175530 | Disable blending and glDrawPixels with the image's original dimensions. |
| textbutton_draw / text_draw | 0x080554b0 / 0x08054f10 | Clear the scissored control, wrap using its full width, then draw at x+10 and y+10+15*line. |
| clear_draw | 0x08052ae0 | Fill Theme Background, not the panel gradient. |
| ScrollBox::CreateScrollBox | 0x080b9ca0 | Set item/window/current indices before installing the callback. Initial widget clamping must not write the global offset. |

The source thumbnail-0 probe reports 200x140 for the macOS resource layout.
This confirms that the native control dimensions match that resource; the view
still clips source-sized images rather than assuming every custom image matches.
No native execution or raster comparison is claimed.

GatewayCataloguePage is authored around existing standalone caption, remote-text,
control ownership, scrollbar and checked Desktop replacement mechanisms. Default
and replacement providers share GatewayCatalogue. C++ performs no quote arithmetic
or game-content correction. Each page captures route/principal/access/session
identity and rechecks current permission for selections, scrolling and Upgrade.
A new model refreshes quotes; live balance changes refresh dimming. Failed
preparation retains the old selection/frame; a failed provider retires the owner.
No page or offset is serialized.

Reference English uses the geometry above. Other providers/locales measure full
names and quotes before choosing row/column sizes, stack stats in a separate
column and preflight all glyphs/regions. UTF-8 reveals retain full-target baseline
metrics. Overflow is an explicit preparation error. This layout is a standalone
localization decision, not a recovered native localized mode.

Seventeen UI entries and argument signatures are mapped in
[pack provenance](../../packs/org.hackerelite.base/provenance/gateway-catalogue.json).
Native wording retains Introversion attribution; scrollbar wording reuses the
shared widget labels, and purchase-unavailable feedback is authored. The
unsupported Upgrade notice deliberately does not reproduce BuyClick's affordable
confirmation or any purchase policy. No funds, event or world state changes.
T12b must add the tutorial's actual type-32 observation and chapter-three rule.

The page contract checks the real authenticated route, selected default/custom
content, reference/measured layout, caption boundaries, live funds, unsupported
Upgrade, permission/lifetime, empty rows and retained offset. Authored oversized
transparent thumbnails distinguish opaque clipping from blending/rescaling.
Bad captions/images and quote failures check rollback and retry without fallback.
Synthetic/ASAN checks and both installed retail resource layouts pass on Intel
macOS; inspected final-frame readbacks show English and pseudo text/details.
Exact checks and limits are recorded in [progress](../../PROGRESS.md#t12a3c-authenticated-gateway-catalogue-2026-11-12).
These results do not establish physical input, listening, native raster parity or
other-platform execution. Both full plans remain open.
