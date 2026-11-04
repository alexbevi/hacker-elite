# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the installed calendar boundary with synthetic catalog contributions."""

import copy
import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture

PROBE, DATA, BASE = (Path(sys.argv.pop(1)).resolve() for _ in range(3))


class GameDateProbe(unittest.TestCase):
    def invoke(self, *arguments, locale=None, packs=None, success=True, env=None):
        command = [str(PROBE), *map(str, arguments)]
        if locale is not None:
            command += ["--format", str(DATA), locale, *map(str, packs or [BASE])]
        result = subprocess.run(
            command,
            check=False,
            capture_output=True,
            encoding="utf-8",
            timeout=15,
            env={**os.environ, "LC_ALL": "C", "TZ": "Pacific/Honolulu", **(env or {})},
        )
        if success:
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stderr, "")
            return json.loads(result.stdout)
        self.assertNotEqual(result.returncode, 0, result.stdout)
        self.assertEqual(result.stdout, "")
        return result

    def encode(self, *fields, **options):
        return self.invoke("--encode", *fields, **options)

    def test_serial_boundaries_and_non_gregorian_date(self):
        zero = self.invoke("--decode", 0)
        self.assertEqual(zero["calendar"], "uplink-360")
        self.assertEqual(
            zero["fields"],
            {"year": 1970, "month": 1, "day": 1, "hour": 0, "minute": 0, "second": 0},
        )
        maximum = self.invoke("--decode", 4294967295)
        self.assertEqual(
            maximum["fields"],
            {"year": 2108, "month": 2, "day": 1, "hour": 6, "minute": 28, "second": 15},
        )
        self.assertEqual(self.encode(2108, 2, 1, 6, 28, 15)["seconds"], 4294967295)
        self.assertEqual(self.encode(1970, 2, 30, 0, 0, 0)["seconds"], 59 * 86400)
        self.assertEqual(self.encode(1971, 1, 1, 0, 0, 0)["seconds"], 360 * 86400)
        self.assertNotIn("formatted", zero)

    def test_native_text_and_environment_independence(self):
        result = self.encode(2010, 3, 24, 8, 6, 5, locale="en")
        self.assertEqual(result["seconds"], 1251360365)
        formatted = result["formatted"]
        self.assertEqual(formatted["short"]["text"], "08:06, 24-3-2010")
        self.assertEqual(formatted["long"]["text"], "08:06.05, 24 March 2010")
        self.assertEqual(formatted["month"]["text"], "March")
        self.assertEqual(
            result,
            self.invoke(
                "--decode",
                1251360365,
                locale="en",
                env={"TZ": "UTC", "LC_ALL": "en_US.UTF-8"},
            ),
        )
        months = [
            "January",
            "February",
            "March",
            "April",
            "May",
            "June",
            "July",
            "August",
            "September",
            "October",
            "November",
            "December",
        ]
        for index, name in enumerate(months, 1):
            with self.subTest(month=index):
                text = self.encode(2010, index, 30, 0, 0, 0, locale="en")["formatted"]
                self.assertEqual(text["long"]["text"], f"00:00.00, 30 {name} 2010")

    def test_pseudo_and_selected_translation(self):
        pseudo = self.encode(2010, 3, 24, 8, 6, 5, locale="en-xa")["formatted"]
        self.assertEqual(pseudo["long"]["text"], "[08:06.05, 24 Márçh 2010]")
        self.assertEqual(pseudo["long"]["locale"], "en-xa")
        with tempfile.TemporaryDirectory(prefix="hacker élite date ") as directory:
            root = Path(directory)
            owner = json.loads((BASE / "locales/en.json").read_text(encoding="utf-8"))[
                "messages"
            ]
            short = copy.deepcopy(owner["calendar.short"])
            long = copy.deepcopy(owner["calendar.long"])
            short["text"] = (
                "{year,number,::precision-integer group-off}/{month}/{day} à {hour}:{minute}"
            )
            long["text"] = (
                "{month_name} {day}, {year,number,::precision-integer group-off} à {hour}:{minute}:{second}"
            )
            messages = {
                "calendar.short": short,
                "calendar.long": long,
                "calendar.month.march": message("mars"),
            }
            manifest, catalog = translation_fixture(
                root / "français",
                namespace="org.hackerelite.base",
                messages=messages,
                replaces=[],
            )
            manifest["requires"].append("messageformat-v1")
            manifest["dependencies"]["org.hackerelite.base"] = json.loads(
                (BASE / "manifest.json").read_text()
            )["version"]
            write_json(root / "français/manifest.json", manifest)
            packs = [root / "français", BASE]
            translated = self.encode(2010, 3, 24, 8, 6, 5, locale="fr", packs=packs)
            self.assertEqual(translated["seconds"], 1251360365)
            text = translated["formatted"]
            self.assertEqual(text["short"]["text"], "2010/3/24 à 8:6")
            self.assertEqual(text["long"]["text"], "mars 24, 2010 à 8:6:5")
            self.assertTrue(
                all(v["provider"] == "org.example.french" for v in text.values())
            )
            del catalog["messages"]["calendar.month.march"]
            write_json(root / "français/locales/fr.json", catalog)
            fallback = self.encode(2010, 3, 24, 8, 6, 5, locale="fr", packs=packs)[
                "formatted"
            ]
            self.assertEqual(fallback["long"]["text"], "March 24, 2010 à 8:6:5")
            self.assertEqual(fallback["long"]["provider"], "org.example.french")
            self.assertEqual(fallback["month"]["provider"], "org.hackerelite.base")
            self.assertTrue(fallback["month"]["fallback"])

    def test_bad_fields_decimal_tokens_and_usage(self):
        for fields in [
            (1969, 1, 1, 0, 0, 0),
            (2108, 2, 1, 6, 28, 16),
            (2010, 1, 31, 0, 0, 0),
            (2010, 2, 30, 24, 0, 0),
        ]:
            self.assertEqual(self.encode(*fields, success=False).returncode, 1)
        for token in ["-1", "4294967296", "1.0", "1x", "", "+1"]:
            self.assertEqual(
                self.invoke("--decode", token, success=False).returncode, 1
            )
        for arguments in [
            (),
            ("--decode",),
            ("--encode", 1970),
            ("--decode", 0, "--format", DATA, "en"),
        ]:
            self.assertEqual(self.invoke(*arguments, success=False).returncode, 2)
        self.assertEqual(
            self.invoke(
                "--decode", 0, "--format", DATA, "en", BASE / "absent", success=False
            ).returncode,
            1,
        )


if __name__ == "__main__":
    unittest.main()
