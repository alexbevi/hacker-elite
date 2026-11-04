# SPDX-License-Identifier: GPL-3.0-or-later

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from catalog_fixture import message, write_json
from login_actions import custom as navigation
from login_fixture import login_dataset
from login_help_fixture import custom_help
from public_server_menu_fixture import menu_images
from tiff_probe import tiff

FIXTURES = Path(__file__).parent / "fixtures"
REVEAL = 'host.reveal_status("org.example.intro:first", 2)'
VARIANTS = {
    "silent": "return {start=function() return nil end,advance=function() return nil end}",
    "unicode": "return {start=function() "
    + REVEAL
    + "; return nil end,advance=function() return nil end}",
    "custom": """local phase=0; return {
      start=function() host.wait(0); return nil end,
      advance=function() phase=phase+1
        host.reveal_status(phase==1 and "org.example.intro:first" or "org.example.intro:second",2)
        if phase==1 then host.wait(0) end
        return nil end}""",
    "module": "host.wait(0); return {start=function() return nil end,advance=function() return nil end}",
    "replace-failure": """local phase=0; return {start=function() host.wait(0); return nil end,
      advance=function() phase=phase+1
        if phase==1 then host.reveal_status("org.example.intro:first",2); host.wait(100); return nil end
        host.reveal_status("org.example.intro:second",2); host.wait(0); error("after replacement") end}""",
    "missing-feature": "return {start=function() return nil end,advance=function() return nil end}",
    "maximum": """return {start=function() host.wait(2147483646); return nil end,
      advance=function() host.reveal_status("org.example.intro:first",0); return nil end}""",
    "advance-failure": "return {start=function() host.wait(0); return nil end,advance=function() "
    + REVEAL
    + '; host.wait(0); error("after caption") end}',
}
for name, body in {
    "after-wait": 'host.wait(0); error("after wait")',
    "after-caption": REVEAL + '; host.wait(0); error("after caption")',
    "wrong-result": "host.wait(0); return true",
    "duplicate-wait": "host.wait(0); host.wait(1); return nil",
    "duplicate-caption": REVEAL + "; " + REVEAL + "; return nil",
    "foreign": 'host.reveal_status("org.other:intro",2); return nil',
    "negative": "host.wait(-1); return nil",
    "ambiguous-wait": "host.wait(2147483647); return nil",
    "loop": "host.wait(0); while true do end",
    "no-navigation-api": "host.request_login(); return nil",
    "layout": 'host.reveal_status("org.example.intro:long",2); return nil',
}.items():
    VARIANTS[name] = (
        "return {start=function() " + body + " end,advance=function() return nil end}"
    )


def custom(root, source, feature=True, scene=False, dialler=False, sounds=False):
    (root / "scripts").mkdir(parents=True)
    (root / "locales").mkdir()
    (root / "scripts/intro.lua").write_text(source, encoding="utf-8")
    write_json(
        root / "manifest.json",
        {
            "format_version": 1,
            "requires": ["catalogs-v1", "behaviors-v1"]
            + (["initial-loading-v1"] if feature else [])
            + (["initial-loading-scene-v1"] if scene or dialler else [])
            + (["initial-loading-dialler-v1"] if dialler else [])
            + (["initial-loading-sounds-v1"] if sounds else []),
            "id": "org.example.intro",
            "version": "1.0.0",
            "title": "Original initial-loading fixture",
            "default_locale": "en",
            "catalogs": {"en": "locales/en.json", "fr": "locales/fr.json"},
            "dependencies": {"org.hackerelite.base": "0.36.0"},
            "script_api": 1,
            "lua": "5.5",
            "behaviors": {
                "intro": {
                    "script": "scripts/intro.lua",
                    "exports": {
                        name: {"function": name, "arguments": [], "result": "nil"}
                        for name in ("start", "advance")
                    },
                    "state_schema": None,
                }
            },
            "replacements": {
                "org.hackerelite.base:onboarding.initial-loading": "intro"
            },
            "provenance": {
                "author": "Hacker Elite contributors",
                "source": "Original test",
                "license": "GPL-3.0-or-later",
            },
        },
    )
    for locale, second in (("en", "Again"), ("fr", "Reprise")):
        write_json(
            root / f"locales/{locale}.json",
            {
                "format_version": 1,
                "locale": locale,
                "messages": {
                    "first": message("A\u0301V"),
                    "second": message(second),
                    "long": message("X" * 2000),
                },
            },
        )


SCENES = {
    "scene-custom": 'host.show_image("art","key",10,40,1,1); host.show_link("edge",1020,50,10); host.move("art",8,42,4); host.show_image("overlay","key",864,10,150,20)',
    "scene-later-failure": 'host.show_link("accepted",10,50,10); host.move("accepted",110,50,100); host.wait(0)',
    "scene-error": 'host.show_link("staged",10,50,10); host.wait(0); error("discard")',
    "scene-duplicate": 'host.show_link("same",10,50,10); host.show_link("same",20,50,10)',
    "scene-missing": 'host.move("missing",10,50,1)',
    "scene-unknown-image": 'host.show_image("art","../private",10,40,1,1)',
    "scene-invalid-id": 'host.show_link("../private",10,50,10)',
    "scene-negative": 'host.show_link("line",-1,50,10)',
    "scene-zero": 'host.show_image("art","key",10,40,0,1)',
    "scene-duration": 'host.show_link("line",10,50,10); host.move("line",0,0,2147483648)',
    "scene-duplicate-move": 'host.show_link("line",10,50,10); host.move("line",0,0,1); host.move("line",1,1,1)',
    "scene-limit": 'for i=1,65 do host.show_link("line"..i,10,50,10) end',
    "scene-without-feature": 'host.show_link("line",10,50,10)',
}


DIALLERS = {
    "dialler-custom": 'host.show_dialler(400,170); host.set_dialler("1.0.22",2); host.wait(0)',
    "dialler-redial": 'host.show_dialler(400,170); host.set_dialler("1",1); host.wait(0)',
    "dialler-rollback": 'host.show_dialler(400,170); host.set_dialler("1",1); host.wait(0); error("discard")',
    "dialler-later-failure": 'host.show_dialler(400,170); host.set_dialler("1",1); host.wait(0)',
    "dialler-missing": 'host.set_dialler("1",1)',
    "dialler-bad-digit": 'host.show_dialler(400,170); host.set_dialler("1",0)',
    "dialler-bad-prefix": "host.show_dialler(400,170); host.set_dialler(string.char(10),1)",
    "dialler-long-prefix": 'host.show_dialler(400,170); host.set_dialler(string.rep("1",64),1)',
    "dialler-duplicate": "host.show_dialler(400,170); host.show_dialler(410,170)",
    "dialler-origin": "host.show_dialler(9,170)",
    "dialler-without-feature": "host.show_dialler(400,170)",
    "dialler-small-diagonal": 'host.show_diagonal("bad",10,10,2)',
}


def scene_images(root):
    for name, width, height in (
        ("start/localhost_mac", 64, 78),
        ("start/localhost_linux", 64, 78),
        ("analyser/nonsecure", 32, 32),
        ("start/publicaccessserver", 100, 100),
        ("start/gateway", 64, 80),
        ("analyser/secure", 32, 32),
    ):
        path = root / "graphics" / (name + ".tif")
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(
            tiff(
                width,
                height,
                4,
                bytes([80 if name.endswith("_linux") else 180, 90, 30, 15])
                * width
                * height,
            )
        )


def dialler_images(root):
    for name in (
        "one",
        "two",
        "three",
        "four",
        "five",
        "six",
        "seven",
        "eight",
        "nine",
    ):
        for suffix, color in (
            ("", bytes([40, 60, 80, 15])),
            ("_h", bytes([210, 30, 40, 15])),
        ):
            path = root / "graphics/dialler" / (name + suffix + ".tif")
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(tiff(29, 29, 4, color * 29 * 29))


def fixtures(root):
    login_dataset(root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
    scene_images(root)
    dialler_images(root)
    menu_images(root)
    (root / "active").mkdir()
    (root / "retired").mkdir()
    (root / "active/Agent.usr").write_bytes(b"opaque\x00\xff")
    for name, source in VARIANTS.items():
        custom(root / name, source, name != "missing-feature")
    for name, body in SCENES.items():
        custom(
            root / name,
            "return {start=function() "
            + body
            + "; return nil end,advance=function() "
            + (
                'host.show_link("rejected",20,60,10); host.move("accepted",200,50,1); error("discard")'
                if name == "scene-later-failure"
                else "return nil"
            )
            + " end}",
            scene=name != "scene-without-feature",
        )
    for name, body in DIALLERS.items():
        advance = (
            'host.hide_dialler(); host.show_diagonal("done",1010,760,20); return nil'
        )
        if name == "dialler-later-failure":
            advance = 'host.hide_dialler(); host.show_diagonal("rejected",20,20,10); error("discard")'
        if name == "dialler-redial":
            advance = 'if not redial then redial=true; host.show_dialler(410,180); host.wait(0) else host.hide_dialler(); host.show_dialler(410,180); host.set_dialler("3",3) end; return nil'
        custom(
            root / name,
            "local redial=false; return {start=function() "
            + body
            + "; return nil end,advance=function() "
            + advance
            + " end}",
            dialler=name != "dialler-without-feature",
        )
    for name, number in (
        ("number-empty", ""),
        ("number-trailing", "1.0"),
        ("number-invalid", ".0"),
    ):
        source = (Path(BASE) / "scripts/initial_loading.lua").read_text(
            encoding="utf-8"
        )
        source = source.replace(
            'local number = "234.773.0.666"', 'local number = "' + number + '"'
        )
        custom(root / name, source, dialler=True, sounds=True)
    navigation(
        root / "skip",
        "return {activate=function() return nil end}",
        behavior="new-user",
    )
    navigation(
        root / "failed-request",
        'return {activate=function() host.request_new_user(); error("after request") end}',
        behavior="new-user",
    )


class IntroWindow(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite intro app ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        login_dataset(self.root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
        custom_help(self.root / "quiet", "return {start=function() return nil end}")

    def test_loading_module_is_lazy_before_new_user_entry(self):
        custom(self.root / "custom", VARIANTS["module"])
        result = subprocess.run(
            [
                APP,
                "--smoke-test",
                "--login",
                "macos",
                str(self.root),
                DATA,
                BASE,
                "--pack",
                str(self.root / "quiet"),
                "--pack",
                str(self.root / "custom"),
                "--fallback",
                str(FIXTURES / "pseudo-fallback.ttf"),
            ],
            cwd=self.root,
            capture_output=True,
            encoding="utf-8",
            timeout=40,
            check=False,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")
        self.assertFalse((self.root / "active").exists())


if __name__ == "__main__":
    APP, DATA, BASE = (str(Path(value).resolve()) for value in sys.argv[1:4])
    if "--contract" in sys.argv[4:]:
        contract = str(Path(sys.argv[sys.argv.index("--contract") + 1]).resolve())
        with tempfile.TemporaryDirectory(
            prefix="hacker élite initial loading "
        ) as temporary:
            root = Path(temporary)
            fixtures(root)
            subprocess.run(
                [
                    contract,
                    str(root),
                    DATA,
                    BASE,
                    str(FIXTURES / "pseudo-fallback.ttf"),
                    *(
                        [str(Path(sys.argv[sys.argv.index("--retail") + 1]).resolve())]
                        if "--retail" in sys.argv
                        else []
                    ),
                ],
                cwd=root,
                timeout=90,
                check=True,
            )
    else:
        unittest.main(argv=[sys.argv[0]])
