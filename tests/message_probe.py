#!/usr/bin/env python3
"""Exercise the real formatter with original strings and pinned locale data."""

import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

PROBE = Path(sys.argv.pop(1)).resolve()
DATA = Path(sys.argv.pop(1)).resolve()


class MessageProbe(unittest.TestCase):
    def invoke(self, locale, pattern, *arguments, data=DATA, success=True):
        result = subprocess.run(
            [str(PROBE), str(data), locale, pattern, *arguments],
            capture_output=True,
            encoding="utf-8",
            timeout=10,
            env={**os.environ, "ICU_DATA": "/absent/host/data", "LC_ALL": "C"},
        )
        if success:
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stderr, "")
            return result.stdout.removesuffix("\n")
        self.assertEqual(result.returncode, 1, result.stderr)
        self.assertEqual(result.stdout, "")
        return result.stderr

    def test_named_reordering_unicode_and_literal_values(self):
        self.assertEqual(
            self.invoke(
                "fr",
                "{destination} ← {user}",
                "--string",
                "user",
                "Zoë e\u0301 👩🏽‍💻",
                "--string",
                "destination",
                "保管庫",
            ),
            "保管庫 ← Zoë e\u0301 👩🏽‍💻",
        )
        value = "{count,plural,other {do not evaluate}}"
        self.assertEqual(self.invoke("en", "{user}", "--string", "user", value), value)
        self.assertEqual(self.invoke("en", ""), "")

    def test_cardinal_rules(self):
        cases = {
            "en": [(0, "other"), (1, "one"), (2, "other")],
            "fr": [(0, "one"), (1, "one"), (2, "other")],
            "ru": [
                (0, "many"),
                (1, "one"),
                (2, "few"),
                (5, "many"),
                (11, "many"),
                (21, "one"),
                (22, "few"),
            ],
            "ar": [
                (0, "zero"),
                (1, "one"),
                (2, "two"),
                (3, "few"),
                (11, "many"),
                (100, "other"),
            ],
        }
        pattern = "{count,plural,zero {zero} one {one} two {two} few {few} many {many} other {other}}"
        for locale, values in cases.items():
            for count, expected in values:
                with self.subTest(locale=locale, count=count):
                    self.assertEqual(
                        self.invoke(locale, pattern, "--integer", "count", str(count)),
                        expected,
                    )
        self.assertEqual(
            self.invoke("ru", pattern, "--number", "count", "1.5"), "other"
        )

    def test_ordinal_offset_select_and_nested_arguments(self):
        ordinal = "{n,selectordinal,one {#st} two {#nd} few {#rd} other {#th}}"
        for n, expected in [
            (1, "1st"),
            (2, "2nd"),
            (3, "3rd"),
            (11, "11th"),
            (21, "21st"),
        ]:
            self.assertEqual(
                self.invoke("en", ordinal, "--integer", "n", str(n)), expected
            )
        nested = "{kind,select,shared {{n,plural,offset:1 =1 {only {user}} one {{user} and # peer} other {{user} and # peers}}} other {private}}"
        for n, expected in [
            (1, "only 阿明"),
            (2, "阿明 and 1 peer"),
            (4, "阿明 and 3 peers"),
        ]:
            self.assertEqual(
                self.invoke(
                    "en",
                    nested,
                    "--string",
                    "kind",
                    "shared",
                    "--integer",
                    "n",
                    str(n),
                    "--string",
                    "user",
                    "阿明",
                ),
                expected,
            )

    def test_number_locale_and_quoting(self):
        self.assertEqual(
            self.invoke("fr", "{n,number}", "--number", "n", "1234.5"), "1\u202f234,5"
        )
        self.assertEqual(
            self.invoke("de", "{n,number}", "--number", "n", "1234.5"), "1.234,5"
        )
        self.assertEqual(
            self.invoke("en", "{n, number, percent }", "--number", "n", "0.25"), "25%"
        )
        self.assertEqual(
            self.invoke(
                "en", "L'agent {user}: '{'ok'}', 100%.", "--string", "user", "Zoë"
            ),
            "L'agent Zoë: {ok}, 100%.",
        )

    def test_memory_number_styles(self):
        padded = "{n,number,::precision-integer group-off integer-width/*000}"
        for value, expected in [("5", "005"), ("65535", "65535")]:
            self.assertEqual(self.invoke("en", padded, "--integer", "n", value), expected)
        version = "v{n,number,::.0 rounding-mode-half-even group-off}"
        for value, expected in [("1.25", "v1.2"), ("1.75", "v1.8"), ("1000", "v1000.0")]:
            self.assertEqual(self.invoke("en", version, "--number", "n", value), expected)
        self.assertEqual(self.invoke("fr", version, "--number", "n", "1.25"), "v1,2")

    def test_calendar_number_styles(self):
        plain = "{n,number,::precision-integer group-off}"
        padded = "{n,number,::precision-integer group-off integer-width/*00}"
        for locale in ["en", "fr", "de"]:
            self.assertEqual(
                self.invoke(locale, plain, "--integer", "n", "2010"), "2010"
            )
            self.assertEqual(self.invoke(locale, padded, "--integer", "n", "5"), "05")
            self.assertEqual(
                self.invoke(locale, padded, "--integer", "n", "2010"), "2010"
            )
        self.assertEqual(
            self.invoke("ar-u-nu-arab", padded, "--integer", "n", "5"), "٠٥"
        )
        for style in [
            "currency",
            "00",
            "::currency/USD",
            "::precision-integer group-off integer-width/00",
        ]:
            self.assertIn(
                "Unsupported format",
                self.invoke(
                    "en",
                    "{n,number," + style + "}",
                    "--integer",
                    "n",
                    "5",
                    success=False,
                ),
            )

    def test_unselected_branches_and_argument_errors(self):
        self.assertIn(
            "Undeclared",
            self.invoke(
                "en",
                "{kind,select,yes {ok} other {{missing}}}",
                "--string",
                "kind",
                "yes",
                success=False,
            ),
        )
        self.assertIn(
            "incompatible",
            self.invoke(
                "en", "{n,plural,other {many}}", "--string", "n", "2", success=False
            ),
        )
        self.assertIn(
            "Every declared",
            self.invoke("en", "Hello", "--string", "unused", "x", success=False),
        )
        self.assertIn("Positional", self.invoke("en", "{0}", success=False))
        self.assertIn(
            "Duplicate",
            self.invoke(
                "en",
                "{user}",
                "--string",
                "user",
                "x",
                "--string",
                "user",
                "y",
                success=False,
            ),
        )
        for number in ["1x", "1,5", "", "9223372036854775808"]:
            self.assertIn(
                "Invalid numeric",
                self.invoke("en", "{n}", "--integer", "n", number, success=False),
            )

    def test_data_integrity_and_no_host_fallback(self):
        with tempfile.TemporaryDirectory(prefix="hacker élite message ") as directory:
            root = Path(directory)
            missing = root / "missing.dat"
            self.assertIn(
                "Could not open",
                self.invoke("en", "Hello", data=missing, success=False),
            )
            damaged = root / "corrupt.dat"
            damaged.write_bytes(b"short")
            self.assertIn(
                "unmodified ICU",
                self.invoke("en", "Hello", data=damaged, success=False),
            )
            copied = root / "icudt79l.dat"
            copied.write_bytes(DATA.read_bytes())
            self.assertEqual(self.invoke("en", "Hello", data=copied), "Hello")
            with copied.open("r+b") as stream:
                stream.seek(1024)
                original = stream.read(1)[0]
                stream.seek(1024)
                stream.write(bytes([original ^ 1]))
            self.assertIn(
                "unmodified ICU", self.invoke("en", "Hello", data=copied, success=False)
            )


if __name__ == "__main__":
    unittest.main()
