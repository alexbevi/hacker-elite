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


def custom(root, source, feature=True):
    (root / "scripts").mkdir(parents=True)
    (root / "locales").mkdir()
    (root / "scripts/intro.lua").write_text(source, encoding="utf-8")
    write_json(
        root / "manifest.json",
        {
            "format_version": 1,
            "requires": ["catalogs-v1", "behaviors-v1"]
            + (["initial-loading-v1"] if feature else []),
            "id": "org.example.intro",
            "version": "1.0.0",
            "title": "Original initial-loading fixture",
            "default_locale": "en",
            "catalogs": {"en": "locales/en.json", "fr": "locales/fr.json"},
            "dependencies": {"org.hackerelite.base": "0.8.0"},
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


def fixtures(root):
    login_dataset(root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
    (root / "active").mkdir()
    (root / "retired").mkdir()
    (root / "active/Agent.usr").write_bytes(b"opaque\x00\xff")
    for name, source in VARIANTS.items():
        custom(root / name, source, name != "missing-feature")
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
