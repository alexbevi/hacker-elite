# Public-server membership

The [pack form](../content/runtime.md#uplink-public-server-membership) presents
the offer in onboarding and on the live public server. Continue requests
[registration](registration.md) without creating signup or financial state.

## Native evidence

Read-only manager status/instances and exact MCP queries verified project
`/Users/alex/Uplink.gpr`, program `/Linux/uplink.bin.x86`, x86:LE:32:default, gcc,
base `0x08048000`, 6710 functions, analyzed state and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Doctor retains
its known basename/path mismatch; exact-path metadata/options/decompilation worked.
No Ghidra mutation was made.

| Native anchor | Address | Adopted contract |
| --- | --- | --- |
| `WorldGenerator::GenerateUplinkPublicAccessServer` | `0x08161640` | Page 2 has Uplink/Registration headings, the exact package description, Cancel to page 1 and Continue to page 3. Continue is the configured Return button. |
| `DialogScreen::DialogScreen` | `0x0810e0b0` | Return/Escape button names initially null. The membership generator configures Return only. |
| `DialogScreen::SetReturnKeyButton` | `0x0810d830` | Retains a copy of the named widget identity. |
| `DialogScreenInterface::Create` | `0x08097a80` | Type 2 registers immediate passive text. Type 5 registers ordinary button rendering and NextPageClick/down/highlight callbacks. Remote heading geometry is reused. |
| `DialogScreenInterface::ReturnKeyPressed` | `0x080985d0` | Finds the configured widget/control and calls Button::MouseUp directly. No synthetic mouse-down or press change. |
| `DialogScreenInterface::EscapeKeyPressed` | `0x08098380` | Returns without action when no Escape widget is configured. |
| `DialogScreenInterface::NextPageClick` | `0x08098940` | Resolves the destination and calls RunScreen. Standalone uses semantic actions and owned requests. |

The generated body concatenates two native strings around the integer 3000.
The reconstructed catalog value matches those bytes exactly: 579 ASCII bytes,
including paragraph breaks, double spaces and the space before the first break.
This is descriptive text, with no loan/state API here. `Registration`, `Cancel`,
`Cancel registration`, `Continue` and `Continue registration` are native values.
The shared Uplink heading was already catalog-owned.

Body bounds are 100,110,380x270; Cancel is 160,380,100x20 and Continue is
270,380,100x20. Reference English reuses native byte wrapping, x+10/y+10 body
baseline and 15-pixel line step. No caption animation is registered. Custom and
localized values use measured Unicode layout/fallback within the same regions.

## Source and standalone mapping

The [Lua screen](../../packs/hacker-elite/src/ui/screens/public_server_membership.lua)
selects the shared title and `public-server.membership.*` catalog strings,
positions the text and buttons and chooses destinations. Cancel returns to the
[menu](public-server-menu.md#source-and-standalone-mapping) with fresh movement
and cached art. The [widget](../../packs/hacker-elite/src/ui/widgets/public_server.lua)
maps the entry's Return action to Continue while running and offers the
standalone login exit during onboarding.

[PublicServerForm](../../src/app/public_server_form.cpp) checks control ownership
and dispatches the retained release callback. Frontend prepares the draft form.
Desktop requires a current public connection and uses the
[returning-agent form](../content/authentication.md#returning-agent-registration).
A failed destination preserves the source page.

## Checks and limits

[Lua action tests](../../tests/lua/ui/screens/public_server_test.lua) cover both
hosts and pause. The [desktop scenario](../../tests/lua/scenarios/public_server.lua)
checks captions, bounds, rollback, replacement, a pack-defined extra page and
registration without changing the route or writing a save.
[Host tests](../../tests/public_server_membership.cpp) check callback identity,
window filtering, translation and glyph failures, control lifetime, onboarding
reload, cached art and the draft handoff. These synthetic checks do not establish
retail raster parity, completed signup or financial outcomes.
