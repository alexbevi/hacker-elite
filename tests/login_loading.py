# SPDX-License-Identifier: GPL-3.0-or-later

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from catalog_fixture import message, write_json
from login_fixture import login_dataset
from login_help_fixture import custom_help
from onboarding_profile import record

FIXTURES = Path(__file__).parent / "fixtures"
SHOW = 'host.show_message("org.example.loading:title", "org.example.loading:first")'
VARIANTS = {
    "silent": "return {report=function(status,stage) return nil end}",
    "custom": """local count=0; return {report=function(status,stage)
      assert(status=="ready" and stage==2); count=count+1
      host.show_message("org.example.loading:title", count==1 and
        "org.example.loading:first" or "org.example.loading:second")
      return nil end}""",
    "module": SHOW + "; return {report=function() return nil end}",
    "missing-feature": "return {report=function() return nil end}",
    "foreign": """return {report=function()
      host.show_message("org.example.other:title", "org.example.loading:first")
      return nil end}""",
    "no-file-api": """return {report=function()
      host.read_profile("Agent"); return nil end}""",
    "missing-glyph": "return {report=function() " + SHOW + "; return nil end}",
}
for name, tail in {
    "after-message": 'error("after message")',
    "wrong-result": "return true",
    "duplicate": SHOW + "; return nil",
    "loop": "while true do end",
}.items():
    VARIANTS[name] = "return {report=function() " + SHOW + "; " + tail + " end}"


def custom(root, source, feature=True, french_first="Premier essai"):
    (root / "scripts").mkdir(parents=True)
    (root / "locales").mkdir()
    (root / "scripts/load.lua").write_text(source, encoding="utf-8")
    write_json(
        root / "manifest.json",
        {
            "format_version": 1,
            "requires": ["catalogs-v1", "behaviors-v1"]
            + (["login-load-feedback-v1"] if feature else []),
            "id": "org.example.loading",
            "version": "1.0.0",
            "title": "Original loading fixture",
            "default_locale": "en",
            "catalogs": {"en": "locales/en.json", "fr": "locales/fr.json"},
            "dependencies": {"org.hackerelite.base": "0.38.0"},
            "script_api": 1,
            "lua": "5.5",
            "behaviors": {
                "feedback": {
                    "script": "scripts/load.lua",
                    "exports": {
                        "report": {
                            "function": "report",
                            "arguments": ["string", "integer"],
                            "result": "nil",
                        }
                    },
                    "state_schema": None,
                }
            },
            "replacements": {"org.hackerelite.base:login.load-feedback": "feedback"},
            "provenance": {
                "author": "Hacker Elite contributors",
                "source": "Original test",
                "license": "GPL-3.0-or-later",
            },
        },
    )
    for locale, words in {
        "en": ("Custom", "First response", "Second response"),
        "fr": ("Chargement", french_first, "Second essai"),
    }.items():
        write_json(
            root / f"locales/{locale}.json",
            {
                "format_version": 1,
                "locale": locale,
                "messages": dict(
                    zip(("title", "first", "second"), map(message, words))
                ),
            },
        )


def fixtures(root):
    login_dataset(root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
    records = root / "records"
    records.mkdir()
    selected = record()
    corrupt = bytearray(selected)
    corrupt[-1] ^= 1
    for name, data in {
        "selected": selected,
        "connected": record(stage=2),
        "opaque": b"REDSHIRT original bytes",
        "corrupt": corrupt,
        "version": record(version=2),
        "fields": record(index=8),
        "short": b"UPLKONBD",
        "compression": b"\x1f\x8b broken wrapper",
        "mismatch": record(stage=2, password=b"different"),
    }.items():
        (records / (name + ".bin")).write_bytes(data)
    for name, source in VARIANTS.items():
        custom(
            root / name,
            source,
            name != "missing-feature",
            "Première réponse" if name == "missing-glyph" else "Premier essai",
        )


class LoadingWindow(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite loading app ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        login_dataset(self.root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
        self.active = self.root / "active"
        self.active.mkdir()
        (self.active / "Agent.usr").write_bytes(record())
        custom_help(self.root / "quiet", "return {start=function() return nil end}")

    def invoke(self, extra=()):
        return subprocess.run(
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
                "--fallback",
                str(FIXTURES / "pseudo-fallback.ttf"),
                "--startup",
                "login",
                "--profiles",
                str(self.active),
                *extra,
            ],
            cwd=self.root,
            capture_output=True,
            encoding="utf-8",
            timeout=40,
            check=False,
        )

    def test_smoke_leaves_profile_bytes_and_directory_contents_unchanged(self):
        result = self.invoke()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")
        self.assertEqual((self.active / "Agent.usr").read_bytes(), record())
        self.assertEqual([p.name for p in self.active.iterdir()], ["Agent.usr"])

    def test_incompatible_feedback_provider_is_identified_at_startup(self):
        custom(self.root / "custom", VARIANTS["missing-feature"], False)
        result = self.invoke(["--pack", str(self.root / "custom")])
        self.assertEqual(result.returncode, 1)
        for text in (
            "org.example.loading:feedback",
            "scripts/load.lua",
            "login-load-feedback-v1",
        ):
            self.assertIn(text, result.stderr)

    def test_module_time_effect_is_rejected_without_profile_changes(self):
        custom(self.root / "custom", VARIANTS["module"])
        result = self.invoke(["--pack", str(self.root / "custom")])
        self.assertEqual(result.returncode, 1)
        self.assertIn("host calls require an exported invocation", result.stderr)
        self.assertEqual((self.active / "Agent.usr").read_bytes(), record())


if __name__ == "__main__":
    APP, DATA, BASE = (str(Path(value).resolve()) for value in sys.argv[1:4])
    if "--contract" in sys.argv[4:]:
        contract = str(Path(sys.argv[sys.argv.index("--contract") + 1]).resolve())
        with tempfile.TemporaryDirectory(
            prefix="hacker élite loading contract "
        ) as tmp:
            root = Path(tmp)
            fixtures(root)
            subprocess.run(
                [
                    contract,
                    str(root),
                    DATA,
                    BASE,
                    str(FIXTURES / "pseudo-fallback.ttf"),
                ],
                cwd=root,
                timeout=75,
                check=True,
            )
    else:
        unittest.main(argv=[sys.argv[0]])
