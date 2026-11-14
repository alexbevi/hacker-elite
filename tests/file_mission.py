# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the selected file-mission acceptance boundary without retail assets."""

import copy
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    base_manifest = json.loads((base / "manifest.json").read_text())
    declaration = base_manifest["behaviors"]["missions.file-copy"]
    for name, body in {
        "unknown": 'return "invented"',
        "nil": "return nil",
        "type": "return true",
        "error": 'error("mission-private-marker")',
        "budget": "while true do end",
        "heap": 'local value=string.rep("x",9000000);error(value)',
        "host": 'host.write_save();return "completed"',
        "pattern": 'string.find("a", "a");return "completed"',
        "large-query": 'host.contains(string.rep("a",32769),"a");return "completed"',
        "invalid-query": 'host.contains(string.char(255),"a");return "completed"',
        "signature": 'return "completed"',
        "schema": 'return "completed"',
        "feature": 'return "completed"',
        "module": 'return "completed"',
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"org.hackerelite.base": base_manifest["version"]}
        if name != "feature":
            manifest["requires"].append("file-mission-v1")
        selected = copy.deepcopy(declaration)
        selected["script"] = "scripts/flow.lua"
        if name == "signature":
            selected["exports"]["evaluate"]["arguments"] = ["string"]
        if name == "schema":
            selected["state_schema"] = 1
        manifest["behaviors"] = {"file-mission": selected}
        manifest["replacements"] = {
            "org.hackerelite.base:missions.file-copy": "file-mission"
        }
        write_json(folder / "manifest.json", manifest)
        prefix = 'host.contains("a","a");' if name == "module" else ""
        (folder / "scripts/flow.lua").write_text(
            prefix + "return {evaluate=function(...) " + body + " end}"
        )
    manifest, _ = translation_fixture(
        root / "translation",
        namespace="org.hackerelite.base",
        locale="en",
        messages={
            "session.mission.test.description": message(
                "Mission d’essai -\nCopiez le fichier é e\u0301"
            )
        },
        replaces=["session.mission.test.description"],
    )
    manifest["dependencies"] = {"org.hackerelite.base": base_manifest["version"]}
    write_json(root / "translation/manifest.json", manifest)


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    example = (
        Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve()
        if "--rule-pack" in sys.argv
        else Path(__file__).resolve().parent.parent
        / "tests/fixtures/rule-packs/org.example.file-mission"
    )
    with tempfile.TemporaryDirectory(prefix="hacker élite file mission ") as directory:
        root = Path(directory)
        fixtures(root, base)
        result = subprocess.run(
            [str(binary), str(data), str(base), str(root), str(example)],
            cwd=root,
            capture_output=True,
            text=True,
            timeout=90,
            check=False,
        )
        verbose = subprocess.run(
            [str(binary), str(data), str(base), str(root), str(example), "--debug"],
            cwd=root, capture_output=True, text=True, timeout=90, check=False,
        )
        assert verbose.returncode == result.returncode == 0, verbose.stderr + result.stderr
        assert verbose.stdout == result.stdout
        assert not result.stderr
        assert "candidate file claim outcome=" in verbose.stderr
        assert "candidate mission=7" in verbose.stderr
        assert "provider=org.hackerelite.base:" in verbose.stderr
        assert "provider=org.example.file-mission:" in verbose.stderr
        assert all(re.match(r"^\[\+\d+ms\]\[mission\]\[v[123]\] ", line) for line in verbose.stderr.splitlines())
        assert "mission-private-marker" not in verbose.stdout + verbose.stderr
        assert "module-private" not in verbose.stdout + verbose.stderr
        assert "mission-private-marker" not in result.stdout + result.stderr
        assert "module-private" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
