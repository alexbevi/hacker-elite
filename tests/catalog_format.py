# SPDX-License-Identifier: GPL-3.0-or-later

import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from catalog_fixture import message, write_json
from catalog_format_fixture import format_fixture, formatted
from catalog_selection_fixture import translation_fixture


class CatalogFormat(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite formatted ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.owner, self.french = self.root / "owner", self.root / "french"
        (
            self.manifest,
            self.english,
            self.own_french,
            self.contributor,
            self.translation,
        ) = format_fixture(self.root)
        self.arguments = self.root / "arguments.json"
        write_json(self.arguments, {"count": 0})

    def test_locale_coverage_validates_patterns_without_rendering_them(self):
        command = [PROBE, "--coverage", "fr", str(self.owner), str(self.french), "--icu", str(DATA)]
        good = subprocess.run(command, capture_output=True, text=True, check=True, timeout=15)
        coverage = json.loads(good.stdout)["namespaces"]["org.example.fixture"]
        self.assertNotIn("sample.greeting", coverage["fallback"])
        self.translation["messages"]["sample.greeting"] = formatted(
            "{other,number}", {"other": "integer"}
        )
        write_json(self.french / "locales/fr.json", self.translation)
        bad = subprocess.run(command, capture_output=True, text=True, timeout=15)
        self.assertEqual(bad.returncode, 1)
        self.assertIn("format/signature differs", bad.stderr)

    def invoke(self, locale="fr", key="sample.greeting", directories=None):
        return subprocess.run(
            [
                str(PROBE),
                "--format",
                str(DATA),
                str(self.arguments),
                locale,
                "org.example.fixture:" + key,
                *map(
                    str,
                    directories
                    if directories is not None
                    else [self.owner, self.french],
                ),
            ],
            cwd=self.root,
            capture_output=True,
            encoding="utf-8",
            timeout=15,
        )

    def selected(self, **options):
        result = self.invoke(**options)
        self.assertEqual(result.returncode, 0, result.stderr)
        return json.loads(result.stdout)

    def rejected(self, diagnostic, **options):
        result = self.invoke(**options)
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertEqual(result.stdout, "")
        self.assertIn(diagnostic, result.stderr)
        return result.stderr

    def test_selected_entry_locale_provider_and_literal_plain_text(self):
        result = self.selected()
        self.assertEqual(
            (result["text"], result["provider"], result["locale"], result["fallback"]),
            ("0 requête", "org.example.french", "fr", False),
        )
        self.assertEqual(self.selected(directories=[self.french, self.owner]), result)
        fallback = self.selected(key="sample.fallback")
        self.assertEqual(
            (
                fallback["text"],
                fallback["provider"],
                fallback["locale"],
                fallback["fallback"],
            ),
            ("other", "org.example.fixture", "en", True),
        )
        self.assertEqual(self.selected(locale="fr-ca")["text"], "0 tasks")
        self.assertEqual(self.selected(locale="zz")["locale"], "en")
        write_json(self.arguments, {})
        self.assertEqual(
            self.selected(key="sample.literal")["text"],
            "Literal {count} and L'agent %s",
        )
        self.assertEqual(self.selected(key="sample.empty")["text"], "")
        write_json(self.arguments, {"amount": 1234.5})
        self.assertEqual(self.selected(key="sample.number")["text"], "1\u202f234,5")
        self.assertEqual(
            self.selected(locale="de", key="sample.number")["text"], "1,234.5"
        )

    def test_contributed_default_locale_fallback_and_conflict(self):
        other = self.root / "english"
        manifest, _ = translation_fixture(
            other,
            identity="org.example.english",
            locale="en",
            messages={
                "sample.fallback": formatted(
                    "{count,plural,one {single} other {multiple}}"
                )
            },
            replaces=["sample.fallback"],
        )
        manifest["requires"].append("messageformat-v1")
        write_json(other / "manifest.json", manifest)
        result = self.selected(
            key="sample.fallback", directories=[other, self.french, self.owner]
        )
        self.assertEqual(
            (result["text"], result["locale"], result["provider"], result["fallback"]),
            ("multiple", "en", "org.example.english", True),
        )
        conflicting = self.root / "conflicting"
        conflict, _ = translation_fixture(
            conflicting,
            identity="org.example.conflict",
            messages=self.translation["messages"],
        )
        conflict["requires"].append("messageformat-v1")
        write_json(conflicting / "manifest.json", conflict)
        self.rejected(
            "competing providers", directories=[self.owner, conflicting, self.french]
        )

    def test_named_translation_arguments_and_literal_values(self):
        signature = {"user": "string", "target": "string"}
        self.english["messages"]["sample.greeting"] = formatted(
            "{user} → {target}", signature
        )
        self.own_french["messages"]["sample.greeting"] = formatted(
            "{target} ← {user}", signature
        )
        self.translation["messages"]["sample.greeting"] = formatted(
            "{target} / {user}", signature
        )
        write_json(self.owner / "locales/en.json", self.english)
        write_json(self.owner / "locales/fr.json", self.own_french)
        write_json(self.french / "locales/fr.json", self.translation)
        write_json(self.arguments, {"user": "Zoë 👩🏽‍💻", "target": "保管庫 {count}"})
        self.assertEqual(self.selected()["text"], "保管庫 {count} / Zoë 👩🏽‍💻")

    def test_owned_and_contributed_contract_mismatches(self):
        cases = [
            message("plain"),
            formatted("{count,number}", {"count": "number"}),
            formatted("{other}", {"other": "integer"}),
        ]
        for contribution in [False, True]:
            for entry in cases:
                with self.subTest(contribution=contribution, entry=entry):
                    catalog = copy.deepcopy(
                        self.translation if contribution else self.own_french
                    )
                    catalog["messages"]["sample.greeting"] = entry
                    target = (
                        self.french if contribution else self.owner
                    ) / "locales/fr.json"
                    write_json(target, catalog)
                    self.rejected("format/signature differs from owner default")
                    write_json(
                        target, self.translation if contribution else self.own_french
                    )
        self.english["messages"]["sample.empty"] = message("")
        self.own_french["messages"]["sample.empty"] = formatted("", {})
        write_json(self.owner / "locales/en.json", self.english)
        write_json(self.owner / "locales/fr.json", self.own_french)
        self.rejected("format/signature differs", key="sample.empty")

    def test_feature_schema_and_explicit_runtime(self):
        self.manifest["requires"] = ["catalogs-v1"]
        write_json(self.owner / "manifest.json", self.manifest)
        self.rejected("requires messageformat-v1")
        self.manifest["requires"].append("messageformat-v1")
        write_json(self.owner / "manifest.json", self.manifest)
        legacy = subprocess.run(
            [str(PROBE), str(self.owner), "en", "org.example.fixture:sample.literal"],
            capture_output=True,
            encoding="utf-8",
            timeout=10,
        )
        self.assertEqual(legacy.returncode, 1)
        self.assertIn("explicit ICU data owner", legacy.stderr)
        for entry, error in [
            ({**formatted("{count}"), "arguments": []}, "arguments object"),
            (
                {
                    key: value
                    for key, value in formatted("{count}").items()
                    if key != "arguments"
                },
                "arguments object",
            ),
            (formatted("{count}", {"count": "boolean"}), "unsupported argument type"),
            ({**message("plain"), "arguments": {}}, "plain entries cannot"),
        ]:
            catalog = copy.deepcopy(self.english)
            catalog["messages"]["sample.greeting"] = entry
            write_json(self.owner / "locales/en.json", catalog)
            self.rejected(error)

    def test_eager_pattern_validation_and_unknown_entry_language(self):
        for value, diagnostic in [
            (formatted("{count,plural,one {one}}"), "Message pattern"),
            (formatted("{count,plural,one {ok} other {{missing}}}"), "Undeclared"),
            (formatted("{count,date}"), "Unsupported format"),
        ]:
            catalog = copy.deepcopy(self.translation)
            catalog["messages"]["sample.greeting"] = value
            write_json(self.french / "locales/fr.json", catalog)
            error = self.rejected(diagnostic, key="sample.literal")
            self.assertIn("org.example.french", error)
            self.assertIn("sample.greeting", error)
        write_json(self.french / "locales/fr.json", self.translation)
        self.manifest["catalogs"]["zz"] = "locales/zz.json"
        write_json(self.owner / "manifest.json", self.manifest)
        write_json(
            self.owner / "locales/zz.json",
            {"format_version": 1, "locale": "zz", "messages": self.english["messages"]},
        )
        self.rejected("Language is absent", key="sample.literal")

    def test_typed_arguments_and_strict_json_input(self):
        for arguments, error in [
            ({}, "Names/types"),
            ({"count": 0.0}, "wrong type"),
            ({"count": "0"}, "wrong type"),
            ({"wrong": 0}, "Missing"),
            ({"count": 0, "extra": 1}, "Names/types"),
            ({"count": True}, "Values must be"),
            ({"count": None}, "Values must be"),
            ({"count": []}, "Values must be"),
            ({"count": 9223372036854775808}, "signed 64-bit"),
            ({"count": 9007199254740992}, "exact plural-number range"),
        ]:
            write_json(self.arguments, arguments)
            self.rejected(error)
        for value, error in [
            (b'{"count":0,"count":1}', "duplicate JSON key"),
            (b'{"count": "\xff"}', "invalid JSON or UTF-8"),
            (b'{"count":"\\ud800"}', "invalid JSON or UTF-8"),
            (b"[]", "Expected an object"),
        ]:
            self.arguments.write_bytes(value)
            self.rejected(error)

    def test_snapshot_lifecycle(self):
        if LIFECYCLE is None:
            self.skipTest("C++ lifecycle executable was not supplied")
        result = subprocess.run(
            [str(LIFECYCLE), str(self.root), str(DATA)],
            capture_output=True,
            encoding="utf-8",
            timeout=20,
        )
        self.assertEqual(result.returncode, 0, result.stderr)


if __name__ == "__main__":
    PROBE = Path(sys.argv.pop(1)).resolve()
    DATA = Path(sys.argv.pop(1)).resolve()
    LIFECYCLE = Path(sys.argv.pop(1)).resolve() if len(sys.argv) > 1 else None
    unittest.main()
