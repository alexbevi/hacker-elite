# SPDX-License-Identifier: GPL-3.0-or-later
"""Check generated company access, password work and copying through Desktop."""
import copy
import json
import os
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from gameplay_pack_fixture import gameplay_pack
from tiff_probe import tiff


def variants(root, base):
    repository = Path(__file__).resolve().parent.parent
    example = repository / "tests/fixtures/rule-packs/org.example.companies"
    for name in ("companies", "companies-private", "companies-offline"):
        folder = root / name
        (folder / "scripts").mkdir(parents=True)
        manifest = json.loads((example / "manifest.json").read_text())
        shutil.copytree(example / "locales", folder / "locales")
        source = (example / "scripts/companies.lua").read_text()
        source = source.replace("Scripted Research", "Example {Labs}")
        source = source.replace("10 + i * 10, 10", "100 + i * 100, 50")
        source = source.replace("10 + i * 10, 20, false, 0", "100 + i * 100, 150, true, 1")
        source = source.replace('host.account(internal, "admin", "fixture-password", 1)',
            'host.account(internal, "admin", "fixture-password", 1)\n'
            '        host.account(internal, "reader", "read-code", 10)\n'
            '        host.account(internal, "limited", "limited-code", 11)')
        if name != "companies-private":
            source = source.replace("12, true, false)", "12, false, true)" if name == "companies-offline" else "12, true, true)")
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/companies.lua").write_text(source)
    folder = root / "custom-denial"
    manifest = gameplay_pack(folder)
    manifest["dependencies"] = {"org.hackerelite.base": "0.165.0"}
    manifest["requires"].append("world-authentication-v5")
    declaration = copy.deepcopy(json.loads((base / "manifest.json").read_text())["behaviors"]["world.authentication"])
    declaration["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"authentication": declaration}
    manifest["replacements"] = {"org.hackerelite.base:world.authentication": "authentication"}
    source = (base / "scripts/world_authentication.lua").read_text().replace("        local threshold\n",
        '        if operation == "files.list" then return false end\n        local threshold\n')
    write_json(folder / "manifest.json", manifest)
    (folder / "scripts/flow.lua").write_text(source)
    for name, key in (("bad-menu", "remote.company.menu.subtitle"), ("bad-files", "remote.company.files.subtitle")):
        manifest, _ = translation_fixture(root / name, namespace="org.hackerelite.base", locale="en",
            messages={key: message("\U0010ffff")}, replaces=[key])
        manifest["dependencies"]["org.hackerelite.base"] = "0.165.0"
        write_json(root / name / "manifest.json", manifest)
    manifest, _ = translation_fixture(root / "reader", namespace="org.hackerelite.base", locale="en",
        messages={"remote.files.name.test-data": message("Test-only display alias")}, replaces=["remote.files.name.test-data"])
    manifest["dependencies"]["org.hackerelite.base"] = "0.165.0"
    write_json(root / "reader/manifest.json", manifest)


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite ordinary target ") as directory:
        root = Path(directory)
        fixtures(root, base)
        variants(root, base)
        for name, width, height in (("userid", 220, 120), ("proceed", 80, 15), ("proceed_h", 80, 15), ("proceed_c", 80, 15)):
            (root / f"graphics/{name}.tif").write_bytes(tiff(width, height, 3, bytes([30, 60, 90]) * width * height))
        environment = os.environ.copy()
        if "--capture" in sys.argv:
            capture = Path(sys.argv[sys.argv.index("--capture") + 1]).resolve()
            capture.mkdir(parents=True, exist_ok=True)
            environment["HE_ORDINARY_TARGET_CAPTURE"] = str(capture)
        result = subprocess.run([str(binary), directory, str(data), str(base),
            str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")],
            cwd=root, env=environment, capture_output=True, text=True, timeout=240, check=False)
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
