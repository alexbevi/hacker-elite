# Retail login runtime check

Historical acceptance record. Its command-line startup/tutorial overrides are
retired; current launches use saved startup preferences and in-game controls.

M14b2, 2026-11-06. The installed standalone application opens the initial login,
reveals help and exits with both Linux and macOS retail resources. Four cases
pass on Linux/X11/software and four on macOS/Cocoa/Metal: each dataset in English
and en-xa, using dummy audio and disposable state directories. A separate run of
the exact Linux native reference provides the English comparison below.

[Input and result metadata](retail-login.json) records archive/library/font hashes,
capture hashes, backends and scope. Retail bytes and captures remain outside Git.
No runtime code, rule, catalog, API or save-schema changes accompany this check.
Base 0.58.0/runtime v58 and the resolved gameplay digest remain unchanged.

## Native identity and setup

Read-only Ghidra queries verify project /Users/alex/Uplink.gpr, exact program
/Linux/uplink.bin.x86, x86:LE:32:default/gcc at 0x08048000. Imported and disk
SHA-256 agree on ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Analysis is complete with 6710 functions, 33 blocks and 54338 symbols. Function
reads retain revision 1792877132011:770c9b27:3, unsaved=false. PID 9614 holds the
Uplink.rep database. Doctor retains its known basename/path mismatch; exact-path
MCP metadata and reads succeed. No annotations or repairs were performed.

| Anchor | Setup or comparison contract |
| --- | --- |
| RunUplink 0x080ff050 | Options, data, game, graphics, fonts, sound and music initialize before the menu. |
| Init_Options 0x080fe410 | A minus disables a boolean; an exclamation mark accepts a following integer. Requested resolution sets the scale. |
| Run_MainMenu 0x080fda70 | Version 155 with game_firsttime disabled selects login, bypassing first-run and patch-intro screens. |
| opengl_initialise 0x08051970 | The closest advertised screen mode can replace the requested dimensions. Use a 1024x768 Xvfb screen for this comparison. |
| LoginInterface::Create 0x080eb6f0 | Registers the reference sidebar, panel, help, roster heading and footer. |
| UserIDButtonDraw 0x080ead80 / CodeButtonDraw 0x080eabc0 | Both fills leave the rightmost column untouched and use PasswordBoxBackground. |
| SetColour 0x0804fe00 | Sends stored float RGB values to glColor3f; it does not pack an RGBA8 integer first. |

The native run uses a private copy of the GOG Linux game and its bundled 32-bit
libraries, with a fresh container HOME. The original dataset is not mounted in
the successful container. Native options/debug logs stay in that private home.
Ubuntu 24.04.5 supplies glibc 2.39 and i386 Mesa 25.2.8; software GL is forced.
The SDL_mixer log reports version 1.2.11. Bundled SDL 1.2, FreeType, TIFF, MikMod,
JPEG, PNG, zlib and GLU files are identified by hashes, not inferred release names.

The standalone Linux installation is the GCC 12 Debug build checked in
[M14b1](linux-build.md). The macOS application matches the validated Release
artifact on x86_64 macOS 26.7.1/AppleClang 21.

## English frame and Exit

At 1024x768, with help complete and no selected field, all 786432 RGB pixels
were compared between the native OpenGL and standalone X11/software captures.
The logo, all four sidebar icons/labels, roster heading, help, panel art, Proceed
and version footer match. An X11 click at the Exit icon's center, (976,568),
closes each process with status 0.

Exactly 4380 pixels differ, all inside the two 146x15 credential fills at
(461,479) and (461,505). Their native RGB is (33,178,212); standalone is
(33,179,212). Every pixel outside those fills matches, including the untouched
rightmost columns. This is the existing
[source-derived packed-color contract](login-preview.md#theme-and-font-ownership):
float-times-255/add-0.5 packing differs from this native OpenGL framebuffer by
one green level. The rule is retained; this result does not establish universal
OpenGL raster parity or justify calibrating packing to one driver.

Both standalone dataset variants also pass the same initial-screen Exit check.
The macOS-resource case tests that resource layout on Linux; it is not execution
or parity evidence for the original macOS executable.

## Localized presentation

The en-xa cases use the actual retail Dungeon font with explicit DejaVu Sans
fallback, package fonts-dejavu-core 2.37-8, hash recorded in the metadata.
These are readable fonts, unlike the rectangular glyphs in synthetic fixtures.
The localized layout replaces the English panel/Proceed artwork with catalog
labels, preserves logo/icons, and renders expanded/accented help, field labels
and sidebar text. Retained logo/icon pixels match the English reference in both
dataset captures. Exit remains the same semantic action.

English captures wait seven seconds. Pseudo captures wait ten: default login.help
requests 50 ms per grapheme and its expanded text is longer. The earlier
seven-second pseudo frame was still revealing, not clipped. Cocoa/Metal smoke
runs wait through the application's help completion and Exit path. All eight
recorded standalone cases leave their explicit profile/settings directories empty.

This covers initial login presentation and one action, not a full language
release, OS-level IME input, physical input/audio, onboarding/Desktop playthrough
or every migrated pane's fit. Windows/MSVC and hosted CI remain unexecuted.

## Repeating the check

Use a disposable Linux environment and a private copy of the GOG game, including
world.dat and lib/. Its bundled ABI libraries are needed alongside the system
i386 loader, C/C++ runtimes and GL libraries. The native version check is
`LD_LIBRARY_PATH=./lib ./uplink.bin.x86 -v`, which reports 1.55.

With Xvfb's screen set to 1024x768x24, launch from that private game directory:

```sh
DISPLAY=:101 SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy \
LIBGL_ALWAYS_SOFTWARE=1 LD_LIBRARY_PATH=./lib \
./uplink.bin.x86 -graphics_fullscreen \
  '!graphics_screenwidth' 1024 '!graphics_screenheight' 768 \
  '!game_version' 155 -game_firsttime
```

The recorded standalone runs used copied datasets, isolated state directories
and a startup override. The layouts were windows-linux for Linux data or
macos/--world-map original for the macOS data. For pseudo presentation, add
--locale en-xa --localized --fallback with the recorded font file. Select SDL
x11/software/dummy on Linux or cocoa/metal/dummy on macOS.

Resolve the current mapped window after startup; do not retain an early X11
window ID. The native caption is uplink. SDL3's Hacker Elite window can be
matched by both caption and PID. Capture its client RGB pixels with Pillow's
ImageGrab on the private display, then click Exit and check status/state files.
Normal CI remains asset-free; these retail checks are optional and local.
