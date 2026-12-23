# SPDX-License-Identifier: GPL-3.0-or-later
"""Default ALL selection, checked publication and fresh-process recurrence."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from all_theft_generation import fixtures as child_fixtures
from archive_probe import archive
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff


def fixtures(root, base, name):
    model = json.loads((base / "manifest.json").read_text())
    native = behavior_script(base, "missions.generate").read_text()
    marker = 'initialize=function(date, rank) return attempts(date, rank, 20, true, "") end'
    assert marker in native
    source = native.replace(marker, 'initialize=function() return nil end')
    for kind, script in {
        "generator": source,
        "parent-error": source.replace('host.all_theft(employer, target)',
            'host.all_theft(employer, target);error("generation-private-parent-body")'),
        "cadence-error": source.replace('return initial and date or date + 720 * 60',
            'return initial and date or date'),
        "poison": 'local function fail()error("generation-private-replayed")end\nreturn {' +
            ','.join(key + '=fail' for key in model["behaviors"]["missions.generate"]["exports"]) + '}',
    }.items():
        folder = root / kind
        manifest = gameplay_pack(folder)
        manifest["id"] = "org.example.all-dispatch"
        manifest["dependencies"] = {"org.hackerelite.base": model["version"]}
        manifest["requires"].append("mission-generation-v24")
        rule = copy.deepcopy(model["behaviors"]["missions.generate"])
        rule["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"generate": rule}
        manifest["replacements"] = {"org.hackerelite.base:missions.generate": "generate"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(script)
    child_fixtures(root / "children", base)
    custom = root / "children/custom/scripts/generate.lua"
    # Recurrence needs distinct temporary identities on a reused delivery server.
    custom.write_text(custom.read_text().replace('host.account("fixture",', 'host.account("fixture"..date,').replace(
        'host.file_put(', 'host.file_resize(host.file_capacity()+3)\nhost.file_put(', 1))
    late = root / "children/late/scripts/generate.lua"
    late.write_text(late.read_text().replace('host.file_put(', 'host.file_resize(host.file_capacity()+3)\nhost.file_put(', 1))
    resource_fixtures(root, name)


def resource_fixtures(root, name):
    resources = root / "resources"
    resources.mkdir()
    for item in ["data", "graphics", "loading", "sounds", "music", "fonts"]:
        (resources / (item + ".dat")).write_bytes(archive([]))
    (resources / "data").mkdir()
    (resources / "data/wordlist.txt").write_text("alpha beta gamma\n")
    (resources / "graphics").mkdir()
    if name != "missing-mask":
        for kind in ["new", "defcon"]:
            (resources / ("graphics/worldmaplarge_mask_" + kind + ".tif")).write_bytes(tiff(1, 1, 3, bytes([255, 255, 255])))


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix="hacker élite ALL dispatch ") as temporary:
        for name in ["opening", "opening-error", "native", "custom", "large", "reuse", "protected", "mainframe", "lan", "same-company", "offline", "untargetable", "child-error", "child-budget", "parent-error", "cadence-error", "missing-mask", "stale", "capacity", "capacity-prepare"]:
            outputs = []
            for index, flags in enumerate([[], ["--logging"]]):
                root = Path(temporary) / (name + str(index))
                root.mkdir()
                fixtures(root, base, name)
                command = [str(binary), str(data), str(base), str(root), "--all-dispatch", name]
                prepared = subprocess.run([*command, "prepare", *flags], text=True, capture_output=True, timeout=90)
                assert prepared.returncode == 0, (name, prepared.stderr)
                assert not any(value in prepared.stderr for value in ["generation-private", "all-theft-private-marker", "ordinary-private-key", "custom-secret"]), prepared.stderr
                if flags and name not in ["same-company", "offline", "untargetable"]:
                    assert "ALL theft generation candidate target=" in prepared.stderr, (name, "Missing candidate diagnostic")
                outputs.append(prepared.stdout)
                if name in ["opening", "native", "custom", "large", "reuse", "protected", "mainframe", "lan"]:
                    restored = subprocess.run([*command, "restore", *flags], text=True, capture_output=True, timeout=90)
                    assert restored.returncode == 0, (name, restored.stderr)
                    assert restored.stdout == prepared.stdout, (name, "Saved continuation differs", prepared.stdout, restored.stdout)
            assert outputs[0] == outputs[1], (name, "Tracing changed ALL generation or recurrence")
    print("ALL opening/dispatch, selected child, typed failure, rollback, stale guard and fresh-process recurrence passed")
