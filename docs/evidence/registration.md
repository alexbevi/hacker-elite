# Registration form and draft submission

L1c4 retires this historical provider API. C++ registration ownership
records the current controller, validation, catalogs and compatibility.

M8b4b connects membership Continue to the live Name/password/confirmation form.
Done and Enter dispatch the selected registration provider. Acceptance transfers
an owned draft to Frontend; gateway selection remains pending. No profile, world,
bank account, mail or mission is created by this slice.

## Native evidence

Read-only manager status/instances and exact-path MCP queries verified project
`/Users/alex/Uplink.gpr`, program `/Linux/uplink.bin.x86`, x86:LE:32:default, gcc,
base `0x08048000`, analyzed state and 6710 functions. Imported SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Doctor retains
its known basename/path mismatch; exact-path metadata/options/decompilation work.
No Ghidra mutation was made.

| Anchor | Address | Observation |
| --- | --- | --- |
| `WorldGenerator::GenerateUplinkPublicAccessServer` | `0x08161640` | Page 3 has headings, three passive labels, editable types 3/4/4, immediate type-2 body and a type-8 Done widget carrying script 33, next page -1. Return targets Done. |
| `DialogScreenInterface::Create` | `0x08097a80` | Types 1/2 are passive; 3/4 register editable fields in widget order. Type 8 binds ScriptButtonClick. |
| `DialogScreenInterface::ReturnKeyPressed` | `0x080985d0` | Resolves the retained button and calls MouseUp; does not synthesize mouse-down. |
| `DialogScreenInterface::ScriptButtonClick` | `0x08098820` | Runs script before optional next-page navigation. Registration's -1 page leaves that navigation to Script33. |
| `ScriptLibrary::Script33` | `0x08060ea0` | Copies bounded fields, computes an access code, validates, then mutates the player and enters page 4. |

Script33 disassembly resolves the misleading decompiler array extents. Name
copies 0x40 bytes to EBP-0x8e and explicitly zeros EBP-0x4f, leaving 63 bytes.
Password copies 0x21 to EBP-0x2d and zeros EBP-0xd; confirmation copies 0x21 to
EBP-0x4e and zeros EBP-0x2e. Both leave 32 bytes. Bounds apply before validation;
there is no trim or case folding of submitted values.

The first failing branch wins: player handle differs from NEWAGENT; name is
`Fill this in`; name contains any of `: / \ ? . , " < > | *`; name is exactly
admin/readwrite/readonly; password is empty; bounded passwords differ. Each
branch uses Error and its recovered message. Native has no explicit empty-name
or filename availability check at this point. Successful native Script33 sets
the player handle, adds links/records, generates player records, sets rating,
sends welcome mail, assigns a test mission and opens gateway page 4. Those world
mutations and GenerateAccessCode are deferred to their actual consumers.

The generator supplies the exact form strings/geometry now in the base catalog.
Labels are at 80,140/170/200,170x20; fields at 270,140/170/200,170x20. Headings
are at 80,60 and 80,80; body at 80,270,360x100; Done at 270,400,100x20.
[Configured input evidence](configured-input.md) records field drawing/masking.

## Returning-agent refusal

A read-only check of Linux x86 revision `1792877132011:0c9fe5fc:47`
confirmed that Script33 reports an existing registration before checking any
submitted field. The refusal returns directly, retaining the form and leaving
world and profile state intact. Membership Continue opens the same form on an
existing Desktop connection. Done and Return use the configured script button.

## Source and standalone mapping

Registration checks duplicate agent names after native field validation.
Frontend retains an owned registration copy; the later gateway checkpoint
creates the profile.

[RegistrationScreen](../../src/app/registration_screen.h) combines the selected
scoped VM, prepared form, existing LoginInput and concrete drawing owners.
Frontend constructs the whole candidate before replacing membership. Start may
suppress presentation; a partial/failed form is rejected without publishing it.
Presentation is start-only, so later Lua cannot desynchronize a live editor.
Each successful submit publishes at most one message or draft after explicit
nil. A failed call cancels its VM and preserves fields and prior accepted data;
engine Return stays available. Owner cancellation drops pending drafts.

The historical default registration.lua
owns limits, validation order, selected placeholder comparison and feedback IDs.
The [pack contract](../script-boundary.md#accepted-ownership) defines the
public host surface. Custom replacements use the same preparation and integrity
checks, with no default fallback. Text is scoped to the selected provider and
its dependencies. Passwords and entered text never appear in diagnostics.

C++ enforces strict UTF-8/NUL rejection, portable flat profile names, 63/32-byte
draft limits, nonempty password, fresh directory preflight and one acceptance
per visit. The directory is explicit: missing/unreadable storage reports io;
it is never created. ASCII-insensitive .usr-prefix/.tmp/.state0/.state1 names,
including non-file entries, reserve a name. Direct filesystem status checks also
catch case/normalization aliases for those exact suffixes. There is no engine target prefix.
This advisory check does not reserve a filename; later writes must check again.
Portable device names and trailing spaces are rejected, extending the source
storage guard. No Unicode normalization or case folding is imposed on values.

The native ASCII limits are exact. UTF-8 input stops at the last whole grapheme
within the byte budget rather than creating invalid partial text. A localized
placeholder is compared with its equally bounded selected translation. These
are explicit localization extensions; legacy record-byte encoding for future
writes remains a separate boundary. An accepted draft, including literal
NEWAGENT, cannot be accepted twice. Successful Return discards it; shutdown drops
it with Frontend. Pending gateway feedback makes the incomplete destination
visible without claiming a profile has been saved.

## Verification boundary

The registration contract exercises native ASCII rules/order/bounds, Unicode
prefixes, directory preflight, custom replacement and rollback, cancellation,
real frontend handoff/Return, visible field pixels and unchanged disposable
storage. Existing input
contracts cover grapheme masking, IME and palette pixels. Native runtime
raster/timing, audible parity, full
language coverage and other operating systems remain unverified.

## Additional native disassembly

Script33 disassembly 0x08060eb8 through 0x08060f31 copies 0x40 Name bytes to
EBP-0x8e, then zeros EBP-0x4f, leaving 63. Password/confirmation copy 0x21 bytes
to EBP-0x2d/-0x4e and zero EBP-0xd/-0x2e, leaving 32 each.
