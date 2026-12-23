# Theme and static login preview

The 1024×768 single-player preview shows ordinary image states, empty fields and fully
revealed text. The checks cover static presentation.

## Evidence and native boundary

Read-only Ghidra checks used `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
`x86:LE:32:default`, gcc, base `0x08048000`, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Program Information reported analyzed state and this hash. Function bundles
reported saved revision `1792877132011:770c9b27:3`, without unsaved changes.
The live project/program and PID 9614's open Uplink database were checked;
the manager's doctor still confuses the qualified path with the basename.
No repair, annotation or other Ghidra mutation was needed.

| Native function | Contract used |
| --- | --- |
| `Options::SetThemeName` `0x080fc480` | Reads three metadata lines, parses float RGB rows, inserts or replaces colors without clearing the tree. |
| `Options::GetColour` `0x080fadd0` | Returns a named color or the default at `0x08206a14`; its twelve bytes are zero. |
| `Init_Fonts` `0x080fdd70` | Loads Dungeon font IDs 5/6/7 at nominal 9/11/16 and selects default 5. [M3c](fonts.md) establishes the 7/8/12-point conversion. |
| `MainMenuScreen::Create` `0x080ecae0` | Places the unscaled logo at scaled X 320 minus 170, Y 75, in a 425x60 control. |
| `LoginInterface::Create` `0x080eb6f0` | Sidebar anchors, image families, panel/field/help/title/version geometry and registration order. |
| `LoginInterface::LargeTextBoxDraw` `0x080eab70` | TitleText, font 7, baseline at top plus 5 plus half the control height. |
| `text_draw` `0x08054f10` | DefaultText, default font, baseline at left/top plus 10, 15-pixel line spacing, control clipping. |
| `LoginInterface::UserIDButtonDraw` `0x080ead80` / `CodeButtonDraw` `0x080eabc0` | PasswordBoxBackground over the empty fields; rightmost column remains outside the fill. |

Source theme/font/login files and the theme tests at
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e` still match their initial inventory
hashes. The standalone implementations were written against these contracts;
they use standalone resource and rendering owners.

## Theme and font ownership

[Theme](../../src/ui/theme.h) consumes bytes from `graphics/theme.txt`. It requires
ordered `NAME:`, `AUTHOR:` and `COMMENT:` prefixes, preserves trailing metadata
spaces, accepts LF/CRLF/CR, and skips empty or semicolon-comment rows. Color names
are case-sensitive; the last duplicate wins. Successful loads replace metadata
and merge colors; parse failure preserves the previous value. References expire
on successful load or destruction.

Parsing uses the classic number locale even when the process uses a comma.
Channels must be finite. NUL and input beyond the resource limit are rejected.
These checks retain the source's stricter failure policy rather than the native
fixed-buffer parser's unchecked states. Extra fields after the third float are
ignored, as in the source. Missing names return black without the native repeated
warning. `ThemeColor::rgb` retains the source's clamped float-times-255, add-0.5
conversion; float contraction is disabled for this file. This is the selected
RGBA8 packing contract, not a claim about every original OpenGL framebuffer.

[FontSet](../../src/ui/font_set.h) owns three independent Font instances at
7/8/12 points, 96 DPI. Construction completes all three or throws before publishing
the set. It is immutable after startup and borrows no resource storage. There
is no live reload API; future locale replacement must stage a new owner and
retire its old TextRenderers before their fonts.

[LoginAssets](../../src/ui/login_assets.h) loads the theme and fonts and retains
a resource reader for the selected images. The reader keeps the resource
snapshot alive after the original Resources object is destroyed.

## Composition and text boundary

[CatalogLoginPreview](../../src/ui/catalog_login.cpp) owns the textures and
draws the [pack layout](../../packs/hacker-elite/src/ui/screens/login.lua) at
1024x768. The base layout records the integer positions obtained from the
native float scale, wide multiply and truncation. Images retain the recovered
alpha overwrite of 216 and opaque drawing. The logo
stays 340x60 inside its 425x60 control; icons clip to 32x32. Title text clips only
to the canvas. Help and version text clip to their controls. Both empty 147x15
fields fill 146 columns, preserving the panel's right border.
SDL [rectangle filling](https://wiki.libsdl.org/SDL3/SDL_RenderFillRect) uses the
current draw color on the main thread. The native check renders into a 1024x768
[target texture](https://wiki.libsdl.org/SDL3/SDL_SetRenderTarget), whose clip,
viewport and [logical presentation](https://wiki.libsdl.org/SDL3/SDL_SetRenderLogicalPresentation)
state are independent of the window. That avoids treating a desktop-constrained
window size as a 1024x768 pixel oracle.

[Localized rendering](catalog-login-preview.md) replaces the English panel and
Proceed bitmaps with themed fields and catalog labels.

## Checks and limits

Public tests generate their own TTF, theme and TIFF dataset. Theme checks cover
reload rollback/merge, case, whitespace/line endings, finite values, clamping,
rounding and a non-default number locale. The login check compares every RGB
pixel in a 1024x768 frame against fixture geometry. It covers native anchors,
title/small font selection, image clipping, field borders, help clipping, copied
image lifetime, font bytes after resource teardown and alpha preparation.
Live application checks cover present/close and malformed catalog/theme/font/image
errors. No retail assets are required by CTest or CI.

Local software captures with both retail datasets were visually inspected. They
show the supplied Linux-reference captions, including its supplied version, for
both resource variants; this does not establish macOS executable behavior.
Original framebuffer/rasterizer parity, interactive login, animation,
profiles, audio, Unicode shaping and unexecuted platforms remain outside M3.

See [catalog rendering evidence](catalog-login-preview.md) for catalog selection
and presentation; the reference geometry above remains tested.
