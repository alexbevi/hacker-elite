# Theme and static login preview

M3d2 composes the single-player login screen at 1024x768. It renders normal image
states, empty fields and fully revealed supplied text. It does not create a game
session, read profiles, dispatch actions, animate captions or play music.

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
no ScummVM framework or implementation file was copied.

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

[LoginAssets](../../src/ui/login_preview.h) loads theme, fonts and seven normal
images in that order. Images use the recovered alpha overwrite of 216, then
opaque drawing. Only normal images are needed by this static view. Highlighted
and pressed families, control routing and cursor behavior belong to M6.

## Composition and text boundary

[LoginPreview](../../src/ui/login_preview.cpp) borrows assets and renderer and
owns copied image/glyph textures. It owns the whole frame's draw/clip state;
the caller selects the full 1024x768 logical canvas. Textures die before the
renderer, and assets/fonts outlive their borrowed text renderers. Resources can
be destroyed after asset loading.

Anchors retain a stored float width/640 or height/480 scale before wide multiply
and truncation. Fixed offsets and image sizes follow those anchors. The logo
stays 340x60 inside its 425x60 control; icons clip to 32x32. Title text clips only
to the canvas. Help and version text clip to their controls. Both empty 147x15
fields fill 146 columns, preserving the panel's right border.
SDL [rectangle filling](https://wiki.libsdl.org/SDL3/SDL_RenderFillRect) uses the
current draw color on the main thread. The native check renders into a 1024x768
[target texture](https://wiki.libsdl.org/SDL3/SDL_SetRenderTarget), whose clip,
viewport and [logical presentation](https://wiki.libsdl.org/SDL3/SDL_SetRenderLogicalPresentation)
state are independent of the window. That avoids treating a desktop-constrained
window size as a 1024x768 pixel oracle.

The app accepts `--login-preview VARIANT DIRECTORY TEXT_FILE`, optionally after
`--smoke-test`. The temporary developer file has exactly nine legacy-byte lines:
four sidebar labels, roster heading, three separate help lines and version.
LF/CRLF and an optional final newline are accepted; NUL, embedded CR, extra or
missing lines and lines beyond 65,536 bytes fail. Empty lines are allowed.
This input is not a catalog, pack format or Unicode layout API. It supplies no
hardcoded English fallback. M4 must replace it with pack-owned catalog lookup
and wrapping; M5 owns the `org.hackerelite.base:login.help` flow. The preview's
fixed C++ scene is a rendering checkpoint, not a second active login rule.

Retail panel/proceed images contain English raster text. They remain retail
artwork, outside the new text input. M4's string inventory must identify those
labels as an asset-localization limit; catalog lookup alone cannot translate
them. Asset replacement still needs the separate contract described in
[CONTENT_PACKS.md](../CONTENT_PACKS.md).

## Checks and limits

Public tests generate their own TTF, theme and TIFF dataset. Theme checks cover
reload rollback/merge, case, whitespace/line endings, finite values, clamping,
rounding and a non-default number locale. The login check compares every RGB
pixel in a 1024x768 frame against fixture geometry. It covers native anchors,
title/small font selection, image clipping, field borders, help clipping, copied
image lifetime, font bytes after resource teardown and alpha preparation.
Application tests cover upload/present/close and malformed text/theme/font/image
errors. No retail assets are required by CTest or CI.

Local software captures with both retail datasets were visually inspected. They
show the supplied Linux-reference captions, including its supplied version, for
both resource variants; this does not establish macOS executable behavior.
[historical slice log](../STATUS.md#historical-checks) records the backends and installed lifecycle
checks. Original framebuffer/rasterizer parity, interactive login, animation,
profiles, audio, Unicode shaping and unexecuted platforms remain outside M3.

M4d2 supersedes the temporary nine-line CLI with catalog selection. See
[catalog preview evidence](catalog-login-preview.md) for current inputs and
localized presentation; the reference renderer and geometry above remain tested.
