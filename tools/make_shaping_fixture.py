# SPDX-License-Identifier: GPL-3.0-or-later
"""Regenerate the original test font with fonttools 4.68.0; no retail inputs."""

import sys
from pathlib import Path

from fontTools.feaLib.builder import addOpenTypeFeaturesFromString
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen


def make_font(path, profile="full"):
    if profile not in {
        "full",
        "primary",
        "fallback",
        "broken-liga",
        "marks-only",
        "pseudo-primary",
        "pseudo-fallback",
        "calendar-fallback",
    }:
        raise ValueError("Unknown fixture profile")
    names = [
        ".notdef",
        "space",
        "A",
        "V",
        "f",
        "i",
        "fi",
        "acuteComb",
        "beh",
        "beh.init",
        "beh.medi",
        "beh.fina",
        "parenleft",
        "parenright",
    ]
    font = FontBuilder(1024, isTTF=True)
    font.setupGlyphOrder(names)
    glyphs = {}
    for i, name in enumerate(names):
        pen = TTGlyphPen(None)
        if name != "space":
            width = 256 if name == "acuteComb" else 256 + 32 * i
            height = 128 if name == "acuteComb" else 768
            pen.moveTo((0, 0))
            pen.lineTo((width, 0))
            pen.lineTo((width, height))
            pen.lineTo((0, height))
            pen.closePath()
        glyphs[name] = pen.glyph()
    font.setupGlyf(glyphs)
    metrics = {name: (640, 0) for name in names}
    if profile in {"fallback", "pseudo-fallback", "calendar-fallback"}:
        metrics = {name: (768, 0) for name in names}
    metrics.update(
        space=(256, 0), f=(512, 0), i=(256, 0), fi=(640, 0), acuteComb=(0, 0)
    )
    font.setupHorizontalMetrics(metrics)
    font.setupHorizontalHeader(ascent=1024, descent=-256)
    cmap = {
        32: "space",
        40: "parenleft",
        41: "parenright",
        0xA0: "space",
        0x4E00: "A",
        0x4E8C: "V",
        65: "A",
        86: "V",
        102: "f",
        105: "i",
        0x301: "acuteComb",
        0x391: "A",
        0x410: "A",
        0x628: "beh",
    }
    if profile in {"primary", "broken-liga"}:
        cmap = {
            code: name for code, name in cmap.items() if code < 256 or code == 0x628
        }
    elif profile == "marks-only":
        cmap = {32: "space", 0x301: "acuteComb"}
    elif profile == "fallback":
        cmap[0x64E] = "acuteComb"
    elif profile in {"pseudo-primary", "pseudo-fallback", "calendar-fallback"}:
        # ASCII aliases test whole catalog output; these rectangles are not a readable font.
        cmap = {code: cmap.get(code, "A") for code in range(32, 127)}
        if profile in {"pseudo-fallback", "calendar-fallback"}:
            cmap.update({ord(char): "A" for char in "éóáë·"})
            cmap.update({0x301: "acuteComb", 0x27E6: "parenleft", 0x27E7: "parenright"})
    if profile == "calendar-fallback":
        cmap.update({ord(char): "A" for char in "úçí’"})
    font.setupCharacterMap(cmap)
    suffix = "" if profile == "full" else "-" + profile
    font.setupNameTable(
        {
            "familyName": "Hacker Elite Shaping Fixture" + suffix,
            "styleName": "Regular",
            "uniqueFontIdentifier": "HackerEliteShapingFixture" + suffix,
            "fullName": "Hacker Elite Shaping Fixture Regular" + suffix,
            "psName": "HackerEliteShapingFixture-Regular" + suffix,
            "copyright": "Original synthetic test font, GPL-3.0-or-later",
        }
    )
    font.setupOS2(
        sTypoAscender=1024, sTypoDescender=-256, usWinAscent=1024, usWinDescent=256
    )
    font.setupPost()
    features = """
        languagesystem DFLT dflt;
        languagesystem latn dflt;
        languagesystem arab dflt;
        feature liga { sub f i by fi; } liga;
        feature locl { script latn; language TRK; sub i by V; } locl;
        feature kern { pos A V -64; } kern;
        markClass acuteComb <anchor 0 0> @TOP;
        feature mark { pos base A <anchor 256 768> mark @TOP; } mark;
        feature init { sub beh by beh.init; } init;
        feature medi { sub beh by beh.medi; } medi;
        feature fina { sub beh by beh.fina; } fina;
    """
    if profile == "broken-liga":
        features = features.replace("sub f i by fi", "sub f i by .notdef")
    addOpenTypeFeaturesFromString(font.font, features)
    font.font["head"].created = font.font["head"].modified = 0
    font.font.recalcTimestamp = False
    font.save(path)


if __name__ == "__main__":
    make_font(Path(sys.argv[1]), sys.argv[2] if len(sys.argv) > 2 else "full")
