# SPDX-License-Identifier: GPL-3.0-or-later

import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from catalog_fixture import catalog_fixture, message, write_json
from gameplay_pack_fixture import SOURCE, gameplay_pack


class CatalogProbe(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite catalogs ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.pack = self.root / "pack"
        self.pack.mkdir()
        self.manifest, self.english, self.french = catalog_fixture(self.pack)

    def invoke(
        self, locale="fr", key="org.example.fixture:sample.greeting", directory=None
    ):
        return subprocess.run(
            [PROBE, str(directory or self.pack), locale, key],
            cwd=self.root,
            capture_output=True,
            encoding="utf-8",
            timeout=10,
        )

    def selected(self, locale="fr", key="org.example.fixture:sample.greeting"):
        result = self.invoke(locale, key)
        self.assertEqual(result.returncode, 0, result.stderr)
        return json.loads(result.stdout)

    def rejected(self, *diagnostics):
        result = self.invoke()
        self.assertEqual(result.returncode, 1, result.stdout)
        for diagnostic in diagnostics:
            self.assertIn(diagnostic, result.stderr)

    def test_utf8_exact_fallback_empty_and_literal_text(self):
        self.assertEqual(
            self.selected(),
            {
                "pack": "org.example.fixture",
                "version": "1.0.0",
                "key": "org.example.fixture:sample.greeting",
                "requested_locale": "fr",
                "locale": "fr",
                "fallback": False,
                "text": "Salut, opérateur 👩🏽‍💻",
            },
        )
        selected = self.selected("fr", "org.example.fixture:sample.fallback")
        self.assertEqual(
            (selected["locale"], selected["fallback"], selected["text"]),
            ("en", True, "Default text"),
        )
        selected = self.selected("fr-ca")
        self.assertEqual(
            (selected["locale"], selected["fallback"], selected["text"]),
            ("en", True, "Hello, pilot!"),
        )
        self.assertFalse(self.selected("en")["fallback"])
        self.assertEqual(
            self.selected("fr", "org.example.fixture:sample.empty")["text"], ""
        )
        self.assertEqual(
            self.selected("en", "org.example.fixture:sample.literal")["text"],
            "Literal {name} and %s",
        )
        self.assertEqual(
            self.selected("fr", "org.example.fixture:sample.combining")[
                "text"
            ].encode(),
            b"e\xcc\x81",
        )

    def test_namespace_and_missing_key_errors(self):
        for key in [
            "sample.greeting",
            "org.other.pack:sample.greeting",
            "org.example.fixture:sample:bad",
            "org.example.fixture:Sample",
        ]:
            with self.subTest(key=key):
                result = self.invoke(key=key)
                self.assertEqual(result.returncode, 1)
                self.assertIn("org.example.fixture", result.stderr)
                self.assertIn("qualified", result.stderr)
        result = self.invoke(key="org.example.fixture:sample.missing")
        self.assertEqual(result.returncode, 1)
        self.assertIn("sample.missing", result.stderr)
        self.assertIn("default 'en'", result.stderr)
        for locale in ["", "FR", "fr_CA", "../en", "en-x-private", "zh-hant-tw-extra"]:
            self.assertEqual(self.invoke(locale).returncode, 1)
        for locale in ["de", "pt-br", "es-419", "zh-hant-tw"]:
            self.assertTrue(self.selected(locale)["fallback"])
        base = copy.deepcopy(self.manifest)
        base["id"] = "hacker-elite"
        write_json(self.pack / "manifest.json", base)
        result = self.invoke(key="hacker-elite:sample.greeting")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(json.loads(result.stdout)["text"], "Salut, opérateur 👩🏽‍💻")
        self.assertEqual(self.invoke().returncode, 1)

    def test_plain_string_and_object_forms_are_interchangeable(self):
        for english in ["Hello, pilot!", {"text": "Hello, pilot!"},
                        {"format": "plain", "text": "Hello, pilot!"}]:
            for french in ["Salut, opérateur 👩🏽‍💻", {"text": "Salut, opérateur 👩🏽‍💻"},
                           {"format": "plain", "text": "Salut, opérateur 👩🏽‍💻"}]:
                with self.subTest(english=english, french=french):
                    self.english["messages"]["sample.greeting"] = english
                    self.french["messages"]["sample.greeting"] = french
                    write_json(self.pack / "locales/en.json", self.english)
                    write_json(self.pack / "locales/fr.json", self.french)
                    self.assertEqual(self.selected()["text"], "Salut, opérateur 👩🏽‍💻")
                    self.assertEqual(self.selected("fr-ca")["text"], "Hello, pilot!")
        for value in ["", "Literal {name} and %s", "e\u0301"]:
            self.french["messages"]["sample.greeting"] = value
            write_json(self.pack / "locales/fr.json", self.french)
            self.assertEqual(self.selected()["text"], value)

    def test_manifest_versions_features_types_and_provenance(self):
        for field, value in [
            ("format_version", 2),
            ("format_version", True),
            ("format_version", 1.0),
            ("requires", []),
            ("requires", ["catalogs-v1", "lua-v1"]),
            ("id", "-single"),
            ("id", "single-"),
            ("id", "single_id"),
            ("id", "org..fixture"),
            ("id", "Org.example"),
            ("version", "01.0.0"),
            ("version", "1.0.0-beta"),
            ("version", "^1.0"),
            ("title", ""),
            ("default_locale", "EN"),
            ("default_locale", "de"),
            ("provenance", {"author": "A"}),
            ("provenance", {"author": "", "license": "MIT", "source": "S"}),
            ("catalogs", []),
        ]:
            with self.subTest(field=field, value=value):
                data = copy.deepcopy(self.manifest)
                data[field] = value
                write_json(self.pack / "manifest.json", data)
                self.rejected("manifest.json")
        data = copy.deepcopy(self.manifest)
        data["scripts"] = ["rules.lua"]
        write_json(self.pack / "manifest.json", data)
        self.rejected("unsupported field 'scripts'")
        del data["scripts"]
        del data["id"]
        write_json(self.pack / "manifest.json", data)
        self.rejected("missing field 'id'")

    def test_catalog_validation_is_eager_and_preserves_default_key_set(self):
        for mutate, diagnostic in [
            (lambda d: d.update(locale="de"), "locale does not match"),
            (lambda d: d.update(format_version=2), "format_version"),
            (lambda d: d.update(extra=True), "unsupported field"),
            (
                lambda d: d["messages"].update({"sample.new": message("Extra")}),
                "no default entry",
            ),
            (
                lambda d: d["messages"].update({"org.other:sample": message("Other")}),
                "invalid local string id",
            ),
            (
                lambda d: d["messages"]["sample.greeting"].update(format="icu"),
                "unsupported message format",
            ),
            (
                lambda d: d["messages"]["sample.greeting"].update(text=12),
                "expected string",
            ),
            (
                lambda d: d["messages"]["sample.greeting"].update(text="x\0y"),
                "embedded NUL",
            ),
            (
                lambda d: d["messages"]["sample.greeting"].update(context=""),
                "unsupported field 'context'",
            ),
            (lambda d: d["messages"].update({"sample.greeting": 12}), "expected object"),
            (lambda d: d["messages"].update({"sample.greeting": None}), "expected object"),
            (lambda d: d["messages"].update({"sample.greeting": []}), "expected object"),
            (lambda d: d["messages"].update({"sample.greeting": True}), "expected object"),
            (lambda d: d["messages"].update({"sample.greeting": {}}), "missing field 'text'"),
            (lambda d: d["messages"]["sample.greeting"].update(format=None), "expected string"),
            (lambda d: d["messages"]["sample.greeting"].update(arguments={}), "plain entries cannot"),
            (lambda d: d["messages"].update({"sample.greeting": "x\0y"}), "embedded NUL"),
            (lambda d: d["messages"].update({"sample.greeting": "x" * 65537}), "invalid string size"),
        ]:
            with self.subTest(diagnostic=diagnostic):
                data = copy.deepcopy(self.french)
                mutate(data)
                write_json(self.pack / "locales/fr.json", data)
                self.rejected(diagnostic)
                # Even an English request validates the broken declared French file.
                self.assertEqual(self.invoke("en").returncode, 1)
        write_json(self.pack / "locales/fr.json", {**self.french, "messages": {}})
        self.assertTrue(self.selected()["fallback"])
        write_json(self.pack / "locales/en.json", {**self.english, "messages": {}})
        self.rejected("default catalog cannot be empty")
        write_json(self.pack / "locales/en.json", self.english)
        (self.pack / "locales/fr.json").unlink()
        self.rejected("org.example.fixture", "locales/fr.json", "missing")

    def test_duplicate_keys_invalid_utf8_and_json_syntax(self):
        path = self.pack / "locales/fr.json"
        for content, diagnostic in [
            (
                b'{"format_version":1,"locale":"fr","locale":"en","messages":{}}',
                "duplicate JSON key",
            ),
            (
                b'{"format_version":1,"locale":"fr","messages":{"a":{"format":"plain","text":"x","te\\u0078t":"y","context":"C"}}}',
                "duplicate JSON key",
            ),
            (b'{"format_version":1,"locale":"fr","messages":{},}', "parse_error"),
            (b"{// comment\n}", "parse_error"),
            (b'{"text":"\xff"}', "parse_error"),
            (b'{"text":"\\ud800"}', "parse_error"),
            (b'{"text":"\xc0\x80"}', "parse_error"),
            (b'{"a":' + b"[" * 40 + b"0" + b"]" * 40 + b"}", "nesting exceeds"),
        ]:
            with self.subTest(content=content):
                path.write_bytes(content)
                self.rejected("fr.json", diagnostic)

    def test_paths_are_portable_contained_and_distinct(self):
        for path in [
            "../outside.json",
            "/tmp/outside.json",
            "locales\\en.json",
            "Locales/en.json",
            "locales//en.json",
            "./locales/en.json",
            "locales/nul.json",
            "locales/com1.json",
            "locales/en.json.",
        ]:
            with self.subTest(path=path):
                data = copy.deepcopy(self.manifest)
                data["catalogs"]["en"] = path
                write_json(self.pack / "manifest.json", data)
                self.rejected("portable path")
        data = copy.deepcopy(self.manifest)
        data["catalogs"]["fr"] = "locales/en.json"
        write_json(self.pack / "manifest.json", data)
        self.rejected("paths must be distinct")
        write_json(self.pack / "manifest.json", self.manifest)
        (self.pack / "locales/en.json").rename(self.pack / "locales/EN.json")
        self.rejected("differently cased")

    def test_symlink_below_root_is_rejected(self):
        source = self.pack / "locales/en.json"
        outside = self.root / "outside.json"
        source.rename(outside)
        try:
            source.symlink_to(outside)
        except OSError as error:
            self.skipTest(f"Host cannot create test symlink: {error}")
        self.rejected("symlink below pack root")

    def test_case_collision_on_case_sensitive_filesystems(self):
        alias = self.pack / "locales/EN.json"
        if alias.exists():
            self.skipTest("Host filesystem cannot hold both en.json and EN.json")
        alias.write_bytes((self.pack / "locales/en.json").read_bytes())
        self.rejected("ambiguous")

    def test_explicit_root_symlink_is_canonicalized(self):
        alias = self.root / "selected pack"
        try:
            alias.symlink_to(self.pack, target_is_directory=True)
        except OSError as error:
            self.skipTest(f"Host cannot create test symlink: {error}")
        result = self.invoke(directory=alias)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(json.loads(result.stdout)["locale"], "fr")

    def test_input_limits(self):
        path = self.pack / "manifest.json"
        original = path.read_bytes()
        path.write_bytes(b" " * (1024 * 1024) + original)
        self.rejected("MiB limit")
        path.write_bytes(original)
        path = self.pack / "locales/fr.json"
        path.write_bytes(b" " * (8 * 1024 * 1024) + path.read_bytes())
        self.rejected("MiB limit")

    def test_owned_snapshot_and_failed_replacement(self):
        if not CONTRACT:
            self.skipTest("C++ lifecycle executable was not supplied")
        owner = self.root / "owner"
        former = gameplay_pack(owner)
        former["id"] = "org.hackerelite.base"
        former["requires"].append("fixture-workflows-v1")
        former["workflows"] = {"example": "sample.flow"}
        write_json(owner / "manifest.json", former)
        addon = self.root / "addon"
        custom = gameplay_pack(addon)
        custom["dependencies"] = {former["id"]: former["version"]}
        custom["replacements"] = {former["id"] + ":sample.flow": "sample.flow"}
        custom["workflows"] = {"example": "sample.flow"}
        write_json(addon / "manifest.json", custom)
        (addon / "scripts/flow.lua").write_text(SOURCE.replace("x+1", "x+5"), encoding="utf-8")

        def run_lifecycle():
            return subprocess.run(
                [CONTRACT, str(self.pack), str(owner), str(addon)],
                cwd=self.root,
                capture_output=True,
                encoding="utf-8",
                timeout=10,
            )

        self.manifest["requires"].append("fixture-catalog-v1")
        write_json(self.pack / "manifest.json", self.manifest)
        self.rejected("unsupported or duplicate required feature 'fixture-catalog-v1'")
        invalid = run_lifecycle()
        self.assertEqual(invalid.returncode, 1, invalid.stdout)
        self.assertIn("fixture-catalog-v1 requires fixture-base-v1", invalid.stderr)

        self.manifest["requires"].append("fixture-base-v1")
        write_json(self.pack / "manifest.json", self.manifest)
        undeclared = run_lifecycle()
        self.assertEqual(undeclared.returncode, 1, undeclared.stdout)
        self.assertIn("workflows and fixture-workflows-v1 require each other", undeclared.stderr)

        custom["requires"].append("fixture-workflows-v1")
        write_json(addon / "manifest.json", custom)
        result = run_lifecycle()
        self.assertEqual(result.returncode, 0, result.stderr)


if __name__ == "__main__":
    PROBE = str(Path(sys.argv.pop(1)).resolve())
    CONTRACT = str(Path(sys.argv.pop(1)).resolve()) if len(sys.argv) > 1 else None
    unittest.main()
