# Prepared initial gateway Links

The [Links browser](../content/authentication.md#links-browser) selects
layout and actions. The [removal rule](world-link-policy.md) decides whether
the player can delete a saved address.

## Native identity

Read-only project /Users/alex/Uplink.gpr, program /Linux/uplink.bin.x86,
x86:LE:32:default, gcc, image base 0x08048000; 6,710 analyzed functions.
Imported and freshly hashed on-disk SHA-256:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Manager status/instances/doctor and PID 9614 project handles were checked. Doctor
retains its basename-versus-exact-program mismatch; exact MCP project/program
metadata establish the selection. Program Information reports Analyzed true.
Reads use saved revision 1792877132011:770c9b27:3, unsaved false. No Ghidra mutation
or native runtime execution was performed.

| Native anchor | Linux address | Adopted contract |
| --- | --- | --- |
| WorldGenerator::GenerateLocalMachine / LinksScreen constructor | 0x081557a0 / 0x0810f3b0 | Gateway page 0, type 2, Close target -1 and headings. |
| LinksScreenInterface::Create / NumLinksOnScreen | 0x0809f8e0 / 0x0809e890 | All row/delete/show slots, capacity (height-265)/15, row width GetScaledYPosition(375). |
| CreateScrollBarAndFilter | 0x0809eb90 | Native controls start at count >= capacity; absent for the initial five links. This threshold is the current explicit unsupported boundary. |
| SetFullList overloads | 0x0809f670 / 0x0809f780 | Owned address copies in order and fresh empty filter. |
| LinkDraw / LinkMouseDown / LinkMouseMove | 0x080a0e20 / 0x080a0410 / 0x080a0360 | Clear reserved slots, alternating gradient, address/name columns, highlight-only border and valid-row pointer feedback. |
| ShowLinkDraw / ShowLinkClick / ShowLinkMouseMove / UpdateTooltip | 0x080a0740 / 0x080a05e0 / 0x080a0510 / 0x080a04c0 | Hidden/normal/coloured icons, blank active target, cycle and immediate tooltip update. |
| DeleteLinkClick / Agent::RemoveLink | 0x080a0c10 / 0x080ff9c0 | Protect InterNIC 458.615.48.651; remove only the saved address; refresh ordering, no confirmation/save. |
| LinkClick | 0x080a1300 | Expanded-map guard; native disconnect/reset and dialler. Only an intent is implemented here. |
| EclDrawButton | 0x08179350 | Press has priority: highlighted=false, pressed=true; pressed rows omit the hover border. |
| GetScaledYPosition | 0x080520e0 | Integer multiplied by stored binary32 height scale with extended precision until truncation. |

GetScaledYPosition disassembly uses FILD at 0x080520e9, FMUL float at 0x080520ec,
control-word AH=0x0c at 0x080520f6 and FISTP at 0x080520ff. The standalone adapter
retains the existing long-double convention around the stored float height/480.
At 768px height: 33 slots, row width 600; rows (30,145+15*i), 600x14; delete icons
(15,145+15*i), 13x13; display icons (634,145+15*i), 13x13. At 480px: 14 slots,
width 375. Alternate floating-point behavior across all resolutions is unverified.

Native rows draw address at x+10/name at x+120, baseline y+10. Even rows use
DarkPanelA/B opposed corners, odd rows reverse them. Row hover alone draws
PanelHighlightBorder; press has priority and removes that border. Dispatch
disassembly sets [ESP+8]=1 at 0x081793a3 and [ESP+4]=0 at 0x081793ab before
Button::Draw. A merely highlighted row gets [ESP+8]=0 at 0x08179420 and
[ESP+4]=1 at 0x08179428. Reserved row controls
have no pointer feedback, while reserved delete/show slots retain ordinary press/
hover but no action. Native names use a 64-byte buffer and assert on sources longer
than 63 bytes before forcing termination. The standalone reference ASCII cap follows
the source's safe bounded rendering; localized names retain complete UTF-8.

## Expired saved bookmarks

Read-only Ghidra recovery used the same Linux x86 program and imported hash at
revision `1792877132011:0c9fe5fc:47`, with unsaved database changes already
present. `LinksScreenInterface::LinkDraw` (`0x080a0e20`) draws the saved
address and “This link has expired” when `World::GetVLocation` (`0x08170700`)
misses in the location tree. The branch uses address presence alone.
`Agent::Save` (`0x080ff870`) and `Agent::Load` (`0x081012b0`) serialize the
address list independently of the location tree. The inspected world and
location-tree methods did not establish an ordinary-play trigger for removing
a location and leaving its bookmark behind.

`DeleteLinkClick` (`0x080a0c10`) checks the saved list without resolving a
location. The map controls dereference a missing location, and a non-null
filter aborts on that lookup. `LinkClick` (`0x080a1300`) dials the saved
address. `PhoneDialler::UpdateDisplay` (`0x0807cc60`) dispatches the completion
to `LinksScreenInterface::AfterPhoneDialler` (`0x080a1200`), which reaches
`Connection::Connect` (`0x08120520`). That call asserts on a missing target.
See the [saved Links contract](../content/tutorial.md#l2b-link-permission-and-c-links-view)
for how the standalone handles these paths.

## InterNIC public directory

Read-only recovery on 2026-11-20 uses the same project, program, language,
compiler, base and imported hash above, at saved revision
1792877132011:770c9b27:4 with no unsaved changes. No database mutation or native
runtime observation was made. The paid remove-computer journey exposed this
missing entry path: a mission grants its private target, while the owning
company's public server must be discovered separately before contact acquisition.
The current map requires saved Links or an existing route; a displayed host alone
does not create a selectable map control.

| Native anchor | Linux address | Contract |
| --- | --- | --- |
| WorldGenerator::GenerateInterNIC | 0x0815cb20 | Public menu page 1 has Browse/Search leading to page 2 at security 10. Page 2 is LinksScreen type 1, title InterNIC, subtitle Search list and Close destination 1. |
| LinksScreenInterface::Create | 0x0809f8e0 | Type 1 snapshots every listed VLocation from the global index. It does not require a saved link, displayed location, running computer, company or authentication grant. Type 2 instead uses saved Player Links; type 3 has a separate company-prefix list. |
| VLocation::SetListed | 0x0816f670 | Writes the byte at +0x64 tested by the type-1 list builder. It is separate from the displayed byte at +0x65. |
| BTree<VLocation*>::ConvertToDArray / RecursiveConvertToDArray | 0x080a1d10 / 0x080a1c90 | Emit a populated node before its left and right subtrees. This is index traversal order, not a lexical sort of addresses. |
| LinksScreenInterface::SetFullList | 0x0809f780 | Copy bounded addresses into the full list, then apply a null filter. The view owns its copied list. |
| LinksScreenInterface::ApplyFilter | 0x0809f080 | Nonnull input lowercases the pattern and location name and uses substring matching for type 1. It searches names, not addresses or company fields. Null input restores the full list. Reset base offset to zero, dirty rows/Add controls and update the scrollbar. |
| LinksScreenInterface::CreateScrollBarAndFilter | 0x0809eb90 | Type 1 always has address/name headers. Scrollbar and Filter/input appear when the unfiltered list count is at least the visible row count. A Close destination shortens the filter field by 50 pixels. |
| LinksScreenInterface::NumLinksOnScreen | 0x0809e890 | Truncate (screen height - 265) / 15. Rows begin at y=145, advance 15 pixels and use x=30 for text and x=15 for Add. |
| LinksScreenInterface::AddLinkDraw / AddLinkClick | 0x080a09d0 / 0x080a08a0 | Draw Add only for a missing Player link. Reject actions while the expanded map is visible. Resolve the filtered row plus base offset; call GiveLink only when absent. An existing hidden link therefore remains hidden on this action. |
| Agent::GiveLink | 0x08100cf0 | Prepend a missing bounded address and reveal its location. No gameplay RNG, account authority or target connection is added. The direct routine also reveals an existing link, but the directory callback skips that call for duplicates. |
| LinksScreenInterface::LinkClick / AfterPhoneDialler | 0x080a1300 / 0x080a1200 | Clicking a row disconnects and resets the existing route, dials the selected address, then connects directly and opens its new location. It does not save the link. |
| LinksScreenInterface::CloseClick | 0x080a0150 | Follow the captured nonnegative next page on the same computer; InterNIC returns to public menu page 1. |
| LinksScreenInterface::LinkDraw | 0x080a0e20 | Draw address and location name at row x+10/x+120 and y+10, alternating DarkPanel gradients. Hover adds PanelHighlightBorder. |

The [Lua browser](../content/authentication.md#links-browser) shares layout
and filtering across saved and remote lists. GameSession checks directory
Add and company phone discovery before publication. New directory links use
native normal visibility. Phone discovery preserves colored visible markers.
See the [directory contract](../content/authentication.md#internic-directory).

The standalone does not preserve the complete native VLocation tree or startup
insertion sequence. Its canonical cohort order must remain an explicit index
adaptation until that construction is recovered. Do not replace the native
preorder observation with an assumed alphabetical sort.

The [directory/contact check](../../tests/company_contact.py) covers listed hidden,
private, offline and location-only sources, unlisted exclusion, name filtering
and scrolling, Add versus direct connection, saved discovery, failed/stale
publication and Close/menu return. [Gateway checks](../../tests/links.py) protect
saved removal/display/filter behavior; [public entry](../../tests/public_service_entry.py)
protects InterNIC, relocated roles and bank routing. These are synthetic macOS
checks, not native pixel, audio or physical-input comparisons. The paid journey
must still compose directory discovery with contacts, voice recording and the
mission; the complete paid continuation remains open.

## Company Internal Services Links

Read-only Ghidra recovery on 2026-11-21 used the exact Linux program and hash
above at saved revision `1792877132011:57ded7a6:3`.

| Native anchor | Linux address | Observed behavior |
| --- | --- | --- |
| WorldGenerator::GenerateInternalServicesMachine | `0x08159230` | Type-2 company menu row 2 opens page 6 at security 10. The page uses a type-3 LinksScreen, company title, Links subtitle and next page 1. |
| LinksScreenInterface::Create / ApplyFilter | `0x0809f8e0` / `0x0809f080` | Walk the global location index, skip object ID 9 and apply a case-insensitive raw location-name prefix from the source company. The zero-argument SetFullList captures that filtered result before later user input. Type 3 also uses prefix matching for user input. |
| VLocationSpecial::GetOBJECTID | `0x0816f6f0` | Returns 9. The standard VLocation class returns 1 at `0x0816f6b0`. |
| LinksScreenInterface::CreateScrollBarAndFilter / AddLinkClick / LinkClick / CloseClick | `0x0809eb90` / `0x080a08a0` / `0x080a1300` / `0x080a0150` | Shared address/name rows and remote Add, direct dial and Close behavior. Store skips an already owned address. |

The company list uses canonical computers in saved cohort order. This
is the same ordering adaptation as the InterNIC directory. Standalone LAN modem
locations are excluded because they are special aliases without a canonical
computer at that address. Other location-only entries do not participate in the
company list. Names used to select rows remain independent of translated captions
and exact company ownership. The [current authentication contract](../content/authentication.md#ordinary-target-interface)
owns permissions and checked link discovery.

## Standalone ownership and content

The [source](../../src/app/link_source.cpp) borrows GameSession. The
[list](../../src/app/filtered_list.cpp) shares controls, dialogs and fonts.
Preparation checks the selected view, captions, tooltips, names, requested
images and control IDs. Candidate rows
can draw but cannot act. Scalar-only start() binds the publication revision after
destination preflight and successful publication. Live actions and consumed
requests recheck revision, agent/gateway and clicked index/address. Stale rows
cannot remove a different address after compaction. RNG/storage generation changes
are independent; reset or successful republication retires old views/requests.

Links copies textures and restores clip/blend state. English ASCII names retain
native bounds; Unicode names shape complete UTF-8, clip horizontally and retain
vertical ink. Titles/tooltips are catalog-owned. Saved SessionText producer
authority governs host names; resolved captions do not enter saved world facts.

The [saved Links contract](../content/tutorial.md#l2b-link-permission-and-c-links-view)
defines removal permission and display publication. Neither change saves
implicitly. Existing session fields carry explicit saves.

## Verification boundary

Public tests use authored icons/fonts and temporary profiles. They check
row and icon pixels, hover versus press, reserved slots, cancellation,
stale requests and failed publication. A catalog-only long combining-name
contribution exercises localization without changing gameplay identity.
The [browser journeys](../content/authentication.md#links-browser) exercise
filtering, scrolling, route changes and dialing. These checks leave native
OpenGL and font parity, full language coverage and audio unverified.
