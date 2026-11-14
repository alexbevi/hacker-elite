# Configured registration input

M8b4a gives the existing input owner explicit field IDs/styles and an Enter target.
This is the three-field mechanism for the upcoming registration form. Membership
Continue still reports that pending destination; no registration rule or profile
operation is implemented here.

## Native and source evidence

Read-only manager status/instances and exact MCP queries verified
`/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base
`0x08048000`, 6710 functions, analyzed state and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Doctor retains its
known basename/path mismatch; exact-path metadata/options/decompilation worked.
No Ghidra mutation was made.

| Native anchor | Address | Adopted observation |
| --- | --- | --- |
| `DialogScreenInterface::PasswordBoxDraw` | `0x08098a50` | Control scissor, full clear, white alpha 0.85, one star per byte, x+10/y+10 baseline, font 2, highlight/press border and no cursor. |
| `clear_draw` | `0x08052ae0` | Background clear covers all columns. |
| `border_draw` | `0x080529a0` | Retains the current color and draws to right/bottom minus one. |
| `Init_Fonts` | `0x080fdd70` | Loads Dungeon IDs 5/6/7 and selects default 5. |
| `GciDrawText` / `GciFallbackDrawText` | `0x081742c0` / `0x08176630` | Unloaded font 2 resolves to default 5, using the existing small face. |
| `opengl_initialise` | `0x08051970` | Disables GL_BLEND; password drawing does not enable it. White RGB remains opaque. |

The [registration reference](../../UPLINK-ARCHITECTURE.md#agent-registration-form)
records generated widget types/order and native geometry. The
[source record](../source-revisions/2026-11-03-configured-input.json) compares
registration.cpp, button.cpp and button_manager.cpp at clean inspected HEAD
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e` with the original inventory.
Source Text/Password roles clear Background across the field; Password uses white
glyphs/border. Text uses DefaultText/TextBorder and the existing cursor/wrap path.
Login Name/Code retain PasswordBoxBackground, DefaultText and right-column coverage.
Editable registration order and retained callback activation are source mechanisms.
Later field-limit/reset additions are not imported.

## Standalone contract

[LoginInput](../../src/ui/login_input.h) retains a vector of independently prepared
values. InputConfiguration lists IDs/styles and a submit control ID; the caller
owns the controls and their editable registration order. It rejects empty,
duplicate or missing bindings and unknown styles before starting platform input.
The legacy constructor delegates to the existing Name/Code/Proceed configuration.

Each prepared field retains its role across replacements, animation and IME
preview. Roles determine masking, palette, full-width clearing, native cursor
eligibility and SDL username/password hints. Name-like roles retain byte wrapping
for reference ASCII; localized text uses the existing measured line/fallback.
Hidden roles never render original secret glyphs, including preedit. Both use one
star per whole grapheme, retaining the existing Unicode extension to native bytes.
Backspace/Escape, hover focus, forward Tab, input rejection, clipping and candidate
anchors remain in the same owner. Values retain the 65536-byte rendering ceiling;
registration's bounded submission copies are separate future policy.

Return/keypad Enter activates the configured control's retained mouse-up callback
unless an IME composition owns confirmation. The callback may destroy the input
owner; dispatch touches no instance state afterward. Field removal invalidates
focus by retained control identity. Construction assigns no initial focus, and
rejected construction does not stop another active input session.

The existing two-target caption API explicitly rejects other field counts before
indexing its state or replacing work. Login roster/caption users keep their
existing API and behavior. No script host, default behavior, catalog, runtime/base
version, dependency, saved schema or profile operation changes. M8b4b must bind
the live form and selected validation/draft policy through content packs.

## Checks and limits

The configured-input contract runs three original synthetic fields through real
SDL events and rendering. It checks independent Unicode values, Tab/wrap/removal,
whole-grapheme backspace, password-only masks and preedit, IME confirmation,
configured submit dispatch and destruction during that callback. Pixel checks
distinguish themed text/border, full-width Background and opaque white password
glyph/border. It also checks rejected duplicate construction alongside an active
owner and safe rejection of the two-target animation API on three fields.

Existing login/input, caption, lifetime and affected UI checks cover regressions.
Installed/native results are in [historical slice log](../STATUS.md#historical-checks). These checks do
not establish native executable raster parity, whole-language IME behavior,
registration validation/submission, profile creation or other-platform execution.
