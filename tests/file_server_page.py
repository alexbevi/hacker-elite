# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise authorized remote banks, targeting and page replacement."""

import copy
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tutorial_observation_fixture import observation_pack
from tiff_probe import tiff
from view_fixture import reload_fixture


def variants(root, base):
    reload_fixture(root, "storage", routing=True)
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/file_server.lua", root / "file_server.lua")
    folder = root / "storage"
    manifest = json.loads((folder / "replacement.json").read_text())
    view = manifest["views"]["storage"]
    view["script"] = "src/ui/screens/reset.lua"
    write_json(folder / "reset.json", manifest)
    invalid = json.loads((folder / "routing.json").read_text())
    invalid["views"]["routes"]["script"] = "src/app/source.lua"
    write_json(folder / "bad-source.json", invalid)
    for name, entries in {
        "translated": {
            "remote.files.header.filename": message("Fichiers " + "é" * 70),
            "remote.files.name.test-data": message("Données e\u0301"),
        },
        "bad-entry": {"remote.files.header.filename": message("invalid\nheader")},
        "bad-denial": {"remote.files.denied.body": message("invalid\n" * 30)},
    }.items():
        manifest, _ = translation_fixture(
            root / name,
            namespace="hacker-elite",
            locale="en",
            messages=entries,
            replaces=list(entries),
        )
        manifest["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(root / name / "manifest.json", manifest)
    folder = root / "file-denied"
    manifest = gameplay_pack(folder)
    manifest["requires"].append("world-authentication-v10")
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    declaration = copy.deepcopy(
        json.loads((base / "manifest.json").read_text())["behaviors"][
            "world.authentication"
        ]
    )
    declaration["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"authentication": declaration}
    manifest["replacements"] = {
        "hacker-elite:world.authentication": "authentication"
    }
    write_json(folder / "manifest.json", manifest)
    auth = behavior_script(base, "world.authentication").read_text()
    auth = auth.replace(
        "        local threshold",
        '        if operation=="files.list" then return false end\n        local threshold',
        1,
    )
    (folder / "scripts/flow.lua").write_text(auth)
    source = behavior_script(base, "world.security").read_text()
    for name in ["firewall", "override", "permission-error"]:
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["requires"].append("world-security-v10")
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        declaration = copy.deepcopy(
            json.loads((base / "manifest.json").read_text())["behaviors"][
                "world.security"
            ]
        )
        declaration["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"security": declaration}
        manifest["replacements"] = {"hacker-elite:world.security": "security"}
        write_json(folder / "manifest.json", manifest)
        script = source.replace(
            "host.computer(0, 30, 1)",
            "host.computer(0, 30, 1); host.system(2, 1, true, false)",
        )
        if name == "override":
            script = script.replace(
                "return not running_system(2, host.system_count())", "return true"
            )
        if name == "permission-error":
            script = script.replace(
                "return not running_system(2, host.system_count())",
                'error("permission failure")',
            )
        (folder / "scripts/flow.lua").write_text(script)

    target = "tasks.file-target"
    declaration = json.loads((base / "manifest.json").read_text())["behaviors"][target]
    declaration["script"] = "scripts/flow.lua"
    for name, script in {
        "target-policy": """
return {choose = function(task, remote, occupied)
    assert(task == "file-copier")
    if remote and occupied then return "keep" end
    if not remote and not occupied then return "complete" end
    error("unexpected file target")
end}
""",
        "target-policy-invalid": """
return {choose = function(task, remote, occupied)
    assert(task == "tutorial" and remote and occupied)
    return "deliver"
end}
""",
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["requires"].append("file-target-task-v1")
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        manifest["behaviors"] = {"file-target": declaration}
        manifest["replacements"] = {f"hacker-elite:{target}": "file-target"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(script, encoding="utf-8")

    declaration = json.loads((base / "manifest.json").read_text())["behaviors"]["world.access-logs"]
    declaration["script"] = "scripts/flow.lua"
    source = behavior_script(base, "world.access-logs").read_text()
    for scenario, formatter in [("entry-log-error", "file_server_text"), ("row-log-error", "file_row_text")]:
        folder = root / scenario
        manifest = gameplay_pack(folder)
        manifest["requires"] += ["access-logs-v5", "access-logs-file-row-v1", "optional-exports-v1"]
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        manifest["behaviors"] = {"access-logs": declaration}
        manifest["replacements"] = {"hacker-elite:world.access-logs": "access-logs"}
        write_json(folder / "manifest.json", manifest)
        line = f"    append(c, host.route_address(last - 1), 1, 0, host.{formatter}())"
        assert source.count(line) == 1
        (folder / "scripts/flow.lua").write_text(source.replace(line, line + '\n    error("file log failed")'))


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    repository = Path(__file__).resolve().parent.parent
    retail = []
    if "--retail" in sys.argv:
        i = sys.argv.index("--retail")
        retail = [sys.argv[i + 1], str(Path(sys.argv[i + 2]).resolve(strict=True))]
    with tempfile.TemporaryDirectory(prefix="hacker élite file server ") as directory:
        root = Path(directory)
        variants(root, base)
        observation_pack(root / "observations", base)
        if not retail:
            fixtures(root, base)
            for name, width, height in [
                ("userid", 220, 120),
                ("proceed", 80, 15),
                ("proceed_h", 80, 15),
                ("proceed_c", 80, 15),
            ]:
                (root / f"graphics/{name}.tif").write_bytes(
                    tiff(width, height, 3, bytes([30, 60, 90]) * width * height)
                )
        environment = os.environ.copy()
        if "--case" in sys.argv:
            environment["HE_FILE_SERVER_CASE"] = sys.argv[sys.argv.index("--case") + 1]
        else:
            environment.pop("HE_FILE_SERVER_CASE", None)
        if "--capture" in sys.argv:
            capture = Path(sys.argv[sys.argv.index("--capture") + 1]).resolve()
            capture.mkdir(parents=True, exist_ok=True)
            environment["HE_FILE_SERVER_CAPTURE"] = str(capture)
        result = subprocess.run(
            [
                str(binary),
                directory,
                str(data),
                str(base),
                str(repository / "tests/fixtures/calendar-fallback.ttf"),
                *retail,
            ],
            cwd=root,
            env=environment,
            capture_output=True,
            text=True,
            timeout=150,
            check=False,
        )
        assert "file-page-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        if "--capture" in sys.argv:
            for frame in root.glob("*.bmp"):
                shutil.copy2(frame, capture / frame.name)
