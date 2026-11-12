# SPDX-License-Identifier: GPL-3.0-or-later
"""A selected tutorial that reports observed facts without changing the world."""
import copy
import json
from pathlib import Path

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def observation_pack(folder, base):
    manifest = gameplay_pack(folder)
    base_manifest = json.loads((base / "manifest.json").read_text())
    manifest["requires"].append("tutorial-progression-v4")
    manifest["dependencies"] = {"org.hackerelite.base": base_manifest["version"]}
    declaration = copy.deepcopy(base_manifest["behaviors"]["tutorial.progression"])
    declaration["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"tutorial": declaration}
    manifest["replacements"] = {"org.hackerelite.base:tutorial.progression": "tutorial"}
    write_json(folder / "manifest.json", manifest)
    source = Path(__file__).parent / "fixtures/tutorial_observations.lua"
    (folder / "scripts/flow.lua").write_text(source.read_text())
