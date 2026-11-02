# Original shaping font

`shaping.ttf` is a 2,184-byte original synthetic TrueType/OpenType font under
GPL-3.0-or-later, like [its generator](../../tools/make_shaping_fixture.py) and
the project [license](../../COPYING). It contains fourteen rectangle/empty glyphs;
it is not a game font, copied retail asset or readable Arabic typeface.

Regenerate from the repository root with the optional development tool:

```sh
uv run --no-project --with fonttools==4.68.0 python tools/make_shaping_fixture.py tests/fixtures/shaping.ttf
```

Normal builds/tests use the checked-in file and need no fontTools installation.
The generator fixes timestamps; regeneration with this version was byte-identical.
SHA-256: `e5f1bd7ae678c1f134244e633706c32816950bc02c4a259ba3575434d4554328`.

At 12pt/96 DPI, 1,024 design units correspond to 1,024 units of 1/64 pixel:

| Feature | Original fixture behavior |
| --- | --- |
| `liga` | `f`/`i` become glyph 6, advance 640 instead of 512+256. |
| `kern` | A/V applies -64 to A's 640 advance, giving total 1,216. |
| `mark` | Acute glyph 7 attaches to A at (256,768), yielding offset (-384,768) after A's advance. |
| `locl` | Turkish `i` selects glyph 3; English keeps glyph 5. This tests explicit language selection, not authentic letter design. |
| `init`/`medi`/`fina` | Three Arabic beh characters use glyphs 9/10/11 in logical order; RTL output reverses them to 11/10/9 with byte clusters 4/2/0. |

Greek/cyrillic A aliases exercise script metadata. Space has advance but no ink.
M4c3b2 adds parentheses at glyph IDs 12/13 to check RTL glyph mirroring.
M4c3b3 adds NBSP and two Han character aliases for break/width checks, without
adding glyphs or claiming readable CJK typography.
Rectangles make indexed monochrome masks independently checkable. The test suite
checks shaping and ownership, not visual typography or whole-language coverage.
