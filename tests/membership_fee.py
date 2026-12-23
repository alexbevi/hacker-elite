# SPDX-License-Identifier: GPL-3.0-or-later
"""Check monthly membership charges, fresh-process continuation and Desktop mail."""

import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import replace_text, write_json
from catalog_selection_fixture import translation_fixture
from desktop_connection import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from links import scroll_images


def replacement(root, model, source):
    manifest = gameplay_pack(root)
    manifest["requires"].append("membership-fee-v1")
    manifest["dependencies"] = {"org.hackerelite.base": model["version"]}
    behavior = copy.deepcopy(model["behaviors"]["world.membership-fee"])
    behavior["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"fee": behavior}
    manifest["replacements"] = {"org.hackerelite.base:world.membership-fee": "fee"}
    write_json(root / "manifest.json", manifest)
    (root / behavior["script"]).write_text(source, encoding="utf-8")


if __name__ == "__main__":
    binary, icu, base = (Path(arg).resolve() for arg in sys.argv[1:])
    font = Path(__file__).resolve().parent / "fixtures/calendar-fallback.ttf"
    with tempfile.TemporaryDirectory(prefix="he membership fee é ") as directory:
        root = Path(directory)
        fixtures(root, base)
        scroll_images(root)
        model = json.loads((base / "manifest.json").read_text())
        source = behavior_script(base, "world.membership-fee").read_text()
        custom = source.replace("charge(actor, 300", "charge(actor, 125").replace(
            "return date + month", "return date + month + 19")
        replacement(root / "membership-custom", model, custom)
        replacement(root / "membership-error", model, custom.replace(
            "    return nil", '    error("private membership fixture failure")'))
        catalog = json.loads((base / "locales/en.json").read_text())["messages"]
        translations = {
            "membership-fee.subject": "Localized monthly membership fee",
            "membership-fee.receipt": "Localized membership receipt",
            "membership-fee.body": replace_text(catalog["membership-fee.body"],
                                                "Localized " + catalog["membership-fee.body"]["text"]),
        }
        manifest, _ = translation_fixture(root / "membership-translation", namespace="org.hackerelite.base",
                                          locale="en", messages=translations, replaces=list(translations))
        manifest["requires"].append("messageformat-v1")
        manifest["dependencies"]["org.hackerelite.base"] = model["version"]
        write_json(root / "membership-translation/manifest.json", manifest)
        command = [str(binary), str(root), str(icu), str(base), str(font), "--membership"]
        for mode in ("live", "resume"):
            run = subprocess.run([*command, mode], capture_output=True, text=True, timeout=100)
            assert "private membership fixture failure" not in run.stdout + run.stderr
            if run.returncode:
                raise RuntimeError(run.stderr)
        for name in ("fee-default", "fee-custom"):
            records = [json.loads(path.read_bytes()[8:-4]) for path in (root / name).glob("Agent.state[01]")]
            wire = max(records, key=lambda record: record["state"]["generation"])
            assert wire["version"] == 82
            assert sum(e["kind"] == "membership-fee" for e in wire["state"]["world_schedule"]["events"]) == 1
        print("Default and custom membership fees, exact account scope, two due boundaries, rollback and restored mail passed")
