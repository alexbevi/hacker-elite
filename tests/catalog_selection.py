# SPDX-License-Identifier: GPL-3.0-or-later

import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from catalog_fixture import message, write_json
from catalog_selection_fixture import owner_fixture, translation_fixture


class CatalogSelection(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite selection ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.owner = self.root / "owner"
        self.french = self.root / "french"
        self.owner_manifest, self.english, self.owner_french = owner_fixture(self.owner)
        self.translation_manifest, self.translation = translation_fixture(self.french)

    def invoke(
        self, directories=None, locale="fr", key="org.example.fixture:sample.greeting"
    ):
        return subprocess.run(
            [
                PROBE,
                "--selection",
                locale,
                key,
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
            timeout=10,
        )

    def selected(
        self, directories=None, locale="fr", key="org.example.fixture:sample.greeting"
    ):
        result = self.invoke(directories, locale, key)
        self.assertEqual(result.returncode, 0, result.stderr)
        return json.loads(result.stdout)

    def rejected(self, diagnostic, directories=None):
        result = self.invoke(directories)
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn(diagnostic, result.stderr)
        return result.stderr

    def test_locale_coverage_lists_default_fallback_by_owner(self):
        def coverage(locale, directories):
            result = subprocess.run(
                [PROBE, "--coverage", locale, *map(str, directories)],
                capture_output=True, text=True, check=True, timeout=10,
            )
            return json.loads(result.stdout)

        selected = coverage("fr", (self.owner, self.french))
        english = set(self.english["messages"])
        french = set(self.owner_french["messages"]) | set(self.translation["messages"])
        expected = {"default_locale": "en", "total": len(english),
                    "fallback": sorted(english - french)}
        self.assertEqual(selected, {"requested_locale": "fr",
                                    "namespaces": {"org.example.fixture": expected}})
        self.assertEqual(coverage("fr", (self.french, self.owner)), selected)
        regional = coverage("fr-ca", (self.owner, self.french))
        self.assertEqual(regional["namespaces"]["org.example.fixture"]["fallback"], sorted(english))
        self.assertEqual(coverage("en", (self.owner, self.french))["namespaces"]["org.example.fixture"]["fallback"], [])

    def test_translation_replacement_owner_fallback_and_order(self):
        result = self.selected()
        self.assertEqual(result["text"], "Traduction externe é 👩🏽‍💻")
        self.assertEqual(
            (result["pack"], result["provider"], result["locale"], result["fallback"]),
            ("org.example.fixture", "org.example.french", "fr", False),
        )
        self.assertEqual(result["packs"], ["org.example.fixture", "org.example.french"])
        self.assertEqual(self.selected([self.french, self.owner]), result)
        self.translation["messages"]["sample.greeting"] = "Traduction externe é 👩🏽‍💻"
        write_json(self.french / "locales/fr.json", self.translation)
        self.assertEqual(self.selected(), result)
        self.translation_manifest["requires"].reverse()
        write_json(self.french / "manifest.json", self.translation_manifest)
        self.assertEqual(self.selected(), result)
        result = self.selected(locale="de")
        self.assertEqual(
            (result["text"], result["provider"], result["locale"], result["fallback"]),
            ("Hello, pilot!", "org.example.fixture", "en", True),
        )
        self.assertEqual(
            self.selected(locale="fr-ca")["provider"], "org.example.fixture"
        )
        independent = self.root / "independent"
        owner_fixture(independent, "org.alpha.independent")
        order = self.selected([self.french, self.owner, independent])["packs"]
        self.assertEqual(
            order,
            ["org.alpha.independent", "org.example.fixture", "org.example.french"],
        )

    def test_additions_empty_text_and_other_namespace(self):
        other = self.root / "other"
        owner_fixture(other, "org.other.fixture")
        self.translation["messages"] = {
            "sample.fallback": message("Texte ajouté"),
            "sample.empty": message(""),
        }
        self.translation_manifest["translations"][0]["replaces"] = ["sample.empty"]
        write_json(self.french / "manifest.json", self.translation_manifest)
        write_json(self.french / "locales/fr.json", self.translation)
        directories = [self.french, other, self.owner]
        self.assertEqual(
            self.selected(directories, key="org.example.fixture:sample.fallback")[
                "text"
            ],
            "Texte ajouté",
        )
        self.assertEqual(
            self.selected(directories, key="org.example.fixture:sample.empty")["text"],
            "",
        )
        result = self.selected(directories, key="org.other.fixture:sample.fallback")
        self.assertEqual(
            (result["text"], result["provider"], result["fallback"]),
            ("Default text", "org.other.fixture", True),
        )
        self.translation_manifest.update(
            default_locale="en", catalogs={"en": "locales/own-en.json"}
        )
        write_json(self.french / "manifest.json", self.translation_manifest)
        write_json(
            self.french / "locales/own-en.json",
            {
                "format_version": 1,
                "locale": "en",
                "messages": {"sample.greeting": message("Provider's own text")},
            },
        )
        result = self.selected(key="org.example.french:sample.greeting")
        self.assertEqual(
            (result["text"], result["provider"], result["fallback"]),
            ("Provider's own text", "org.example.french", True),
        )
        result = self.selected(locale="de")
        self.assertEqual(
            (result["text"], result["provider"]),
            ("Hello, pilot!", "org.example.fixture"),
        )

    def test_short_owner_id_with_dotted_translation_provider(self):
        base = self.root / "base"
        translation = self.root / "translation"
        owner_fixture(base, identity="hacker-elite")
        translation_fixture(translation, namespace="hacker-elite")
        result = self.selected([translation, base], key="hacker-elite:sample.greeting")
        self.assertEqual((result["pack"], result["provider"]), ("hacker-elite", "org.example.french"))
        self.rejected("duplicate pack id", [base, base])

    def test_retired_pack_id_and_dependency_require_an_explicit_rename(self):
        old = "org.hackerelite.base"
        owner_fixture(self.root / "retired", identity=old)
        self.rejected("reserved pack id 'org.hackerelite.base' was renamed to 'hacker-elite'", [self.root / "retired"])
        translation_fixture(self.root / "stale", namespace=old)
        self.rejected("dependency 'org.hackerelite.base' was renamed to 'hacker-elite'", [self.root / "stale"])

    def test_duplicate_pack_ids_and_missing_or_changed_dependency(self):
        self.rejected("duplicate pack id", [self.owner, self.owner])
        duplicate = self.root / "duplicate"
        owner_fixture(duplicate)
        self.rejected("duplicate pack id", [duplicate, self.owner])
        self.rejected("missing dependency 'org.example.fixture'", [self.french])
        self.translation_manifest["dependencies"]["org.example.fixture"] = "2.0.0"
        write_json(self.french / "manifest.json", self.translation_manifest)
        self.rejected("version '2.0.0'")
        self.translation_manifest["dependencies"] = {"org.example.french": "1.0.0"}
        write_json(self.french / "manifest.json", self.translation_manifest)
        self.rejected("self dependency")

    def test_dependency_cycle_and_direct_namespace_permission(self):
        bridge = self.root / "bridge"
        bridge_manifest, _, _ = owner_fixture(bridge, "org.example.bridge")
        bridge_manifest.update(
            requires=["catalogs-v1", "translations-v1"],
            dependencies={"org.example.fixture": "1.0.0"},
            translations=[],
        )
        write_json(bridge / "manifest.json", bridge_manifest)
        self.translation_manifest["dependencies"] = {"org.example.bridge": "1.0.0"}
        write_json(self.french / "manifest.json", self.translation_manifest)
        self.rejected("must be a direct dependency", [bridge, self.owner, self.french])
        self.translation_manifest["dependencies"]["org.example.fixture"] = "1.0.0"
        write_json(self.french / "manifest.json", self.translation_manifest)
        self.assertEqual(
            self.selected([self.french, bridge, self.owner])["packs"],
            ["org.example.fixture", "org.example.bridge", "org.example.french"],
        )
        self.owner_manifest.update(
            requires=["catalogs-v1", "translations-v1"],
            dependencies={"org.example.french": "1.0.0"},
            translations=[],
        )
        write_json(self.owner / "manifest.json", self.owner_manifest)
        error = self.rejected("dependency cycle", [self.owner, bridge, self.french])
        self.assertIn("org.example.fixture", error)
        self.assertIn("org.example.french", error)

    def test_explicit_replacement_and_stale_declarations(self):
        self.translation_manifest["translations"][0]["replaces"] = []
        write_json(self.french / "manifest.json", self.translation_manifest)
        self.rejected("requires an explicit replacement")
        self.translation_manifest["translations"][0]["replaces"] = ["sample.fallback"]
        write_json(self.french / "manifest.json", self.translation_manifest)
        self.rejected("unknown or duplicate replacement key")
        spanish = self.root / "spanish"
        translation_fixture(spanish, "org.example.spanish", locale="es")
        self.rejected("no owner-locale replacement target", [self.owner, spanish])
        self.translation["messages"] = {"sample.unknown": message("Unknown")}
        self.translation_manifest["translations"][0]["replaces"] = []
        write_json(self.french / "manifest.json", self.translation_manifest)
        write_json(self.french / "locales/fr.json", self.translation)
        self.rejected("unknown owner key")

    def test_competing_providers_fail_for_every_input_order(self):
        second = self.root / "second"
        translation_fixture(second, "org.example.second")
        errors = {
            self.rejected("competing providers", list(order))
            for order in itertools.permutations([self.owner, self.french, second])
        }
        self.assertEqual(len(errors), 1)
        self.assertIn("org.example.french", next(iter(errors)))
        self.assertIn("org.example.second", next(iter(errors)))
        self.assertEqual(
            self.selected([self.owner, second])["provider"], "org.example.second"
        )
        manifest = json.loads((second / "manifest.json").read_text())
        manifest["translations"][0]["replaces"] = []
        write_json(second / "manifest.json", manifest)
        write_json(
            second / "locales/fr.json",
            {
                "format_version": 1,
                "locale": "fr",
                "messages": {"sample.fallback": message("Separate key")},
            },
        )
        self.assertEqual(
            self.selected([second, self.french, self.owner])["provider"],
            "org.example.french",
        )
        self.assertEqual(
            self.selected(
                [second, self.french, self.owner],
                key="org.example.fixture:sample.fallback",
            )["provider"],
            "org.example.second",
        )

    def test_default_locale_replacement_applies_to_owner_fallback(self):
        english = self.root / "english"
        translation_fixture(
            english,
            "org.example.english",
            locale="en",
            messages={"sample.greeting": message("Changed English")},
        )
        result = self.selected([self.owner, english], locale="de")
        self.assertEqual(
            (result["text"], result["provider"], result["locale"], result["fallback"]),
            ("Changed English", "org.example.english", "en", True),
        )
        result = self.selected([self.owner, english], locale="fr")
        self.assertEqual(
            (result["provider"], result["fallback"]), ("org.example.fixture", False)
        )

    def test_translation_only_namespace_and_unused_bad_contribution(self):
        third = self.root / "third"
        translation_fixture(third, "org.example.third", namespace="org.example.french")
        self.rejected("no owned catalog namespace", [third, self.french, self.owner])
        (self.french / "locales/fr.json").write_bytes(b"broken")
        result = self.invoke(locale="en", key="org.example.fixture:sample.literal")
        self.assertEqual(result.returncode, 1)
        self.assertIn("org.example.french", result.stderr)

    def test_feature_gates_and_translation_declaration_errors(self):
        mutations = [
            (lambda d: d.update(requires=["catalogs-v1"]), "require translations-v1"),
            (lambda d: d.update(requires=["translations-v1"]), "include catalogs-v1"),
            (
                lambda d: d.update(requires=["catalogs-v1", "catalogs-v1"]),
                "duplicate required feature",
            ),
            (lambda d: d.update(default_locale="en"), "null default_locale"),
            (lambda d: d.pop("translations"), "requires dependencies and translations"),
            (lambda d: d.update(translations=[]), "need a contribution"),
            (
                lambda d: d["translations"][0].update(path="../outside.json"),
                "portable path",
            ),
            (
                lambda d: d["translations"][0].update(locale="de"),
                "locale does not match",
            ),
            (
                lambda d: d["translations"].append(copy.deepcopy(d["translations"][0])),
                "duplicate translation namespace/locale",
            ),
        ]
        for mutate, diagnostic in mutations:
            with self.subTest(diagnostic=diagnostic):
                data = copy.deepcopy(self.translation_manifest)
                mutate(data)
                write_json(self.french / "manifest.json", data)
                self.rejected(diagnostic)
        write_json(self.french / "manifest.json", self.translation_manifest)
        self.assertEqual(self.invoke([self.owner] * 129).returncode, 1)

    def test_frozen_selection_and_failed_replacement(self):
        if not CONTRACT:
            self.skipTest("C++ selection lifecycle executable was not supplied")
        result = subprocess.run(
            [CONTRACT, str(self.root)],
            capture_output=True,
            encoding="utf-8",
            timeout=10,
        )
        self.assertEqual(result.returncode, 0, result.stderr)


if __name__ == "__main__":
    PROBE = str(Path(sys.argv.pop(1)).resolve())
    CONTRACT = str(Path(sys.argv.pop(1)).resolve()) if len(sys.argv) > 1 else None
    unittest.main()
