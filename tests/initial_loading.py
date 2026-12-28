# SPDX-License-Identifier: GPL-3.0-or-later
"""Pack initial loading, translation and retired pack API contracts."""
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from catalog_fixture import catalog_fixture, message, write_json
from gameplay_pack_fixture import gameplay_pack
from login_fixture import login_dataset
from public_server_menu_fixture import menu_images
from tiff_probe import tiff

FIXTURES = Path(__file__).parent / "fixtures"
FEATURES = ["initial-loading-v1", "initial-loading-scene-v1", "initial-loading-dialler-v1",
            "initial-loading-handoff-v1", "initial-loading-sounds-v1"]


def translation(root, entries, locale="fr"):
    root.mkdir()
    manifest, _, _ = catalog_fixture(root)
    entries = {key: message(text) for key, text in entries.items()}
    manifest.update({"id": "org.example.initial-text", "requires": ["catalogs-v1", "translations-v1"],
        "default_locale": None, "catalogs": {}, "dependencies": {"hacker-elite": "0.1.0"},
        "translations": [{"namespace": "hacker-elite", "locale": locale,
                          "path": f"locales/{locale}.json", "replaces": list(entries) if locale=="en" else []}]})
    write_json(root / "manifest.json", manifest)
    write_json(root / f"locales/{locale}.json", {"format_version": 1, "locale": locale, "messages": entries})


def retired(root, feature=None):
    manifest = gameplay_pack(root)
    manifest["id"] = "org.example.initial"
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    if feature:
        manifest["requires"].append(feature)
    manifest["behaviors"] = {"old.loading": {"script": "scripts/flow.lua", "state_schema": None,
        "exports": {name: {"function": name, "arguments": [], "result": "nil"} for name in ("start", "advance")}}}
    manifest["replacements"] = {"hacker-elite:onboarding.initial-loading": "old.loading"}
    write_json(root / "manifest.json", manifest)
    (root / "scripts/flow.lua").write_text("return {start=function() return nil end,advance=function() return nil end}", encoding="utf-8")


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
    translation(root / "translation", {"onboarding.loading.connecting": "A\u0301V",
                                       "onboarding.loading.acknowledging": "Reprise"})
    for phase in ("connecting", "acknowledging"):
        translation(root / ("failed-"+phase), {"onboarding.loading."+phase: "\U0010ffff"}, "en")
    translation(root / "failed-entry", {"onboarding.return.label": "\U0010ffff"}, "en")
    for index, feature in enumerate([*FEATURES, None]):
        retired(root / ("retired-"+str(index)), feature)


class IntroWindow(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite intro app ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        fixtures(self.root)
        self.preferences = self.root / "preferences"
        self.preferences.mkdir()
        write_json(self.preferences / "preferences.json", {"format": "hacker-elite.preferences.v1", "game_firsttime": True})

    def invoke(self, pack=None):
        args = [APP, "--smoke-test", "--login", "macos", str(self.root), DATA, BASE,
                "--profiles", str(self.root / "active"), "--retired-profiles", str(self.root / "retired"),
                "--preferences", str(self.preferences), "--fallback", str(FIXTURES / "pseudo-fallback.ttf")]
        if pack:
            args += ["--pack", str(self.root / pack)]
        before = {p: (p.read_bytes(),p.stat().st_mtime_ns) for folder in (self.root / "active", self.preferences) for p in folder.iterdir()}
        result = subprocess.run(args, cwd=self.root, capture_output=True, encoding="utf-8", timeout=40, check=False)
        self.assertEqual(before, {p: (p.read_bytes(),p.stat().st_mtime_ns) for folder in (self.root / "active", self.preferences) for p in folder.iterdir()})
        self.assertFalse(list((self.root / "retired").iterdir()))
        return result

    def test_initial_startup_and_close(self):
        result = self.invoke()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")

    def test_retired_feature_and_target_reject_before_startup(self):
        for index, expected in enumerate([*FEATURES, "onboarding.initial-loading"]):
            result = self.invoke("retired-"+str(index))
            self.assertEqual(result.returncode, 1, result.stderr)
            self.assertIn(expected, result.stderr)


if __name__ == "__main__":
    APP, DATA, BASE = (str(Path(value).resolve()) for value in sys.argv[1:4])
    if "--contract" in sys.argv[4:]:
        contract = str(Path(sys.argv[sys.argv.index("--contract") + 1]).resolve())
        with tempfile.TemporaryDirectory(
            prefix="hacker élite initial loading "
        ) as temporary:
            root = Path(temporary)
            fixtures(root)
            for pack in ("headline", "membership", "detour", "startup-form"):
                shutil.copytree(FIXTURES / "view-packs" / pack, root / pack)
            shutil.copyfile(Path(__file__).parent / "lua/scenarios/initial_loading.lua", root / "initial_loading.lua")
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
