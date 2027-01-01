# SPDX-License-Identifier: GPL-3.0-or-later
"""Walk every native Help document through the real desktop with disposable state."""

from pathlib import Path
import copy
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
from zipfile import ZipFile

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from mission_expiry import expiry_script, remove_old_offers
from tiff_probe import tiff


def reload_fixture(root, base, sources, news):
    editable = root / "editable"
    shutil.copytree(base, editable)
    original = json.loads((editable / "locales/en.json").read_text())
    original["messages"]["remote.help.gateways.title"] = "Live edit"
    write_json(root / "edited.json", original)

    rule = behavior_script(editable, "bank.loan-interest")
    (editable / "changed.lua").write_bytes(rule.read_bytes() + b"\n-- changed\n")
    manifest = json.loads((editable / "manifest.json").read_text())
    manifest["behaviors"]["bank.loan-interest"]["script"] = "changed.lua"
    write_json(root / "changed.json", manifest)

    if not news:
        briefing = shutil.copytree(sources / "briefing", root / "briefing")
        manifest = json.loads((briefing / "manifest.json").read_text())
        write_json(root / "briefing.json", manifest)
        del manifest["views"]["briefing"]["replaces"]
        write_json(briefing / "manifest.json", manifest)
        write_json(root / "original.json", manifest)

    pack = root / "reload"
    shutil.copytree(sources / "guide", pack)
    manifest = json.loads((pack / "manifest.json").read_text())
    entry = manifest["views"]["bulletins" if news else "panel"]
    shutil.copyfile(pack / entry["script"], pack / "live.lua")
    if news or not os.getenv("HE_BENCHMARK_EDITS"):
        manifest["id"] = "reload"
        manifest["views"]["alternate"] = {"script": entry["script"]}
        shutil.copyfile(sources / "router.lua", root / "router.lua")
        rejected = {
            "removed": 'return ""',
            "missing": 'return "reload:missing"',
            "forbidden": 'host.collection("news") return "reload:alternate"',
            "checkout": 'host.collection("software") return "hacker-elite:software-market"',
            "mixed": 'host.snapshot("campaign.versions") host.collection("news") return "reload:alternate"',
        }
        for name, body in rejected.items():
            (root / f"{name}.lua").write_text(
                'return {open = function() ' + body + ' end, handle = function() end, compose = function() end}'
            )
    if news:
        manifest["requires"].append("messageformat-v1")
        manifest["default_locale"] = "en"
        manifest["catalogs"] = {"en": "dates.json"}
        recipe = original["messages"]["calendar.short"].copy()
        recipe["text"] = "Filed " + recipe["text"]
        write_json(root / "preview-dates.json", {
            "format_version": 1, "locale": "en", "messages": {"story-date": recipe},
        })
        write_json(root / "missing-preview-date.json", {
            "format_version": 1, "locale": "en", "messages": {"unused": "No date"},
        })
        shutil.copyfile(root / "preview-dates.json", pack / "dates.json")
    entry["script"] = "live.lua"
    write_json(pack / "manifest.json", manifest)
    shutil.copyfile(sources / "preview.lua", root / "preview.lua")
    (root / "broken.lua").write_text("return {")
    (root / "rejected.lua").write_text(
        'return {open = function() return "view" end, handle = function() return "" end, '
        'compose = function() host.region("partial", 60, 90, 50, 50, "", "") '
        'error("failed preview") end}'
    )


def variants(root, base):
    replacements = {
        "translated": {
            "remote.help.getting-started.introduction.body": message(
                "Révision localisée. " * 80
            )
        },
        "bad-entry": {"remote.help.root.title": message("\U0010ffff")},
        "bad-document": {
            "remote.help.getting-started.introduction.body": message("\U0010ffff")
        },
        "overflow": {"remote.help.getting-started.tools.body": message("é\n" * 100)},
    }
    for name, entries in replacements.items():
        manifest, _ = translation_fixture(
            root / name,
            namespace="hacker-elite",
            locale="en",
            messages=entries,
            replaces=list(entries),
        )
        manifest["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(root / name / "manifest.json", manifest)
    original = json.loads((base / "locales/en.json").read_text())["messages"]
    hover = copy.deepcopy(original["hud.notification.message.hover"])
    hover["text"] = "{subject, select, receipt {\U0010ffff} other {{subject} {sender}}}"
    entries = {
        "remote.help.getting-started.tools.subtitle": message("receipt"),
        "hud.notification.message.hover": hover,
    }
    manifest, _ = translation_fixture(
        root / "mail-preflight",
        namespace="hacker-elite",
        locale="en",
        messages=entries,
        replaces=list(entries),
    )
    manifest["requires"].append("messageformat-v1")
    manifest["dependencies"]["hacker-elite"] = "0.1.0"
    write_json(root / "mail-preflight/manifest.json", manifest)
    shutil.copytree(Path(__file__).parent / "fixtures/rule-packs/restricted-services", root / "denied")

    folder = root / "news-custom"
    manifest = gameplay_pack(folder)
    manifest["requires"] += ["recent-hacks-v1", "recent-hack-host-selection-v1", "optional-exports-v1",
                             "mission-expiry-v1", "world-housekeeping-v1", "plot-scene-v1"]
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    behavior = copy.deepcopy(json.loads((base / "manifest.json").read_text())["behaviors"]["world.recent-hacks"])
    behavior["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"recent": behavior}
    manifest["replacements"] = {"hacker-elite:world.recent-hacks": "recent"}
    expiry = copy.deepcopy(json.loads((base / "manifest.json").read_text())["behaviors"]["missions.expire"])
    expiry["script"] = "scripts/expiry.lua"
    manifest["behaviors"]["expiry"] = expiry
    manifest["replacements"]["hacker-elite:missions.expire"] = "expiry"
    upkeep = """
host.expire_logs(now - 40 * 86400)
host.expire_news(now - 90 * 86400, true)
"""
    (folder / "scripts/expiry.lua").write_text(expiry_script(upkeep + remove_old_offers(30 * 86400) + "return nil"))
    scene = copy.deepcopy(json.loads((base / "manifest.json").read_text())["behaviors"]["world.plot-scene"])
    scene["script"] = "scripts/scene.lua"
    manifest["behaviors"]["scene"] = scene
    manifest["replacements"]["hacker-elite:world.plot-scene"] = "scene"
    (folder / "scripts/scene.lua").write_text('''return {run=function(date, act, scene)
        assert(act == 2 and scene == 1)
        host.news(1, "org.example.flow:scene-headline", "org.example.flow:scene-details")
        return nil
    end}''')
    catalog = folder / "locales/en.json"
    messages = json.loads(catalog.read_text())
    messages["messages"].update({"scene-headline": "New report", "scene-details": "New article text"})
    write_json(catalog, messages)
    write_json(folder / "manifest.json", manifest)
    rule = behavior_script(base, "world.recent-hacks").read_text()
    (folder / "scripts/flow.lua").write_text(rule.replace(
        "recent - quarter", "recent"
    ))

if __name__ == "__main__":
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    repository = Path(__file__).resolve().parent.parent
    retail = []
    if "--retail" in sys.argv:
        i = sys.argv.index("--retail")
        retail = [sys.argv[i + 1], str(Path(sys.argv[i + 2]).resolve(strict=True))]
    with tempfile.TemporaryDirectory(prefix="hacker élite Help ") as directory:
        root = Path(directory)
        variants(root, base)
        sources = repository / "tests/fixtures/view-packs"
        shutil.copytree(sources / "guide", root / "guide")
        reload_fixture(root, base, sources, "--news" in sys.argv)
        benchmark = bool(os.getenv("HE_BENCHMARK_EDITS")) and "--news" not in sys.argv
        if benchmark:
            digest = hashlib.sha256(binary.read_bytes()).hexdigest()
            source = (root / "reload/live.lua").read_text()
            (root / "original.lua").write_text(source)
            (root / "moved.lua").write_text(source.replace("155, 100 + i", "205, 100 + i"))
        if not retail:
            fixtures(root, base)
            if "--news" in sys.argv:
                with ZipFile(root / "graphics.dat") as archive:
                    theme = archive.read("graphics/theme.txt").decode("utf-8")
                (root / "graphics/theme.txt").write_text(
                    theme + "\nDarkPanelA 0.24 0.09 0.13\nDarkPanelB 0.02 0.10 0.18\n"
                    "PanelHighlightA 0.16 0.31 0.52\nPanelHighlightB 0.42 0.12 0.48\n"
                    "PanelBackgroundA 0.09 0.24 0.27\nPanelBackgroundB 0.17 0.11 0.44\n"
                    "PanelBorder 0.23 0.59 0.72\n", encoding="utf-8")
            for name, width, height in [
                ("userid", 220, 120),
                ("proceed", 80, 15),
                ("proceed_h", 80, 15),
                ("proceed_c", 80, 15),
            ]:
                (root / f"graphics/{name}.tif").write_bytes(
                    tiff(width, height, 3, bytes([30, 60, 90]) * width * height)
                )
        result = subprocess.run(
            [
                str(binary),
                directory,
                str(data),
                str(base),
                str(repository / "tests/fixtures/calendar-fallback.ttf"),
                str(repository / "tests/fixtures/internal-services-help-pages.json"),
                *(["--news"] if "--news" in sys.argv else []),
                *retail,
            ],
            cwd=root,
            capture_output=True,
            encoding="utf-8",
            timeout=270,
            check=False,
        )
        assert "help-page-private-key" not in result.stdout + result.stderr
        if benchmark:
            assert digest == hashlib.sha256(binary.read_bytes()).hexdigest()
            print(f"Help driver {digest}")
        print(result.stdout, end="")
        if "--capture" in sys.argv:
            destination = Path(sys.argv[sys.argv.index("--capture") + 1])
            destination.mkdir(parents=True, exist_ok=True)
            for pattern in ("news-reader.bmp", "*-help.bmp"):
                for capture in root.glob(pattern):
                    shutil.copy2(capture, destination / capture.name)
        if result.returncode:
            raise RuntimeError(result.stderr)
