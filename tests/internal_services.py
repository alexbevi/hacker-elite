# SPDX-License-Identifier: GPL-3.0-or-later
"""Connect and authenticate through the real Desktop UserID and menu controls."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from gameplay_pack_fixture import gameplay_pack
from tiff_probe import tiff


def variants(root, base, test_machine=False):
    site = "remote.test." if test_machine else "remote.internal."
    for name, messages in [
        ("translated", {"remote.internal.userid.known-code": {
            "format": "icu-mf1", "text": "Display 'only': {code}", "arguments": {"code": "string"},
            "context": "Changed display quotes must not affect credential parsing."}}),
        ("menu-failure", {site + "menu.subtitle": message("Too many lines\n" * 20)}),
        ("welcome-failure", {"remote.test.welcome.subtitle": message("Too many lines\n" * 20)}),
    ]:
        manifest, _ = translation_fixture(root / name, namespace="org.hackerelite.base", locale="en",
                                           messages=messages, replaces=list(messages))
        manifest["dependencies"]["org.hackerelite.base"] = "0.106.0"
        if any(value["format"] == "icu-mf1" for value in messages.values()):
            manifest["requires"].append("messageformat-v1")
        write_json(root / name / "manifest.json", manifest)
    folder = root / "permission-error"
    manifest = gameplay_pack(folder)
    manifest["requires"].append("world-authentication-v2")
    manifest["dependencies"] = {"org.hackerelite.base": "0.106.0"}
    behavior = copy.deepcopy(json.loads((base / "manifest.json").read_text())["behaviors"]["world.authentication"])
    behavior["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"authentication": behavior}
    manifest["replacements"] = {"org.hackerelite.base:world.authentication": "authentication"}
    write_json(folder / "manifest.json", manifest)
    (folder / "scripts/flow.lua").write_text('return {authenticate=function(a,n,c,r,k) if (a=="128.185.0.8" and n==r and c==k) or (a=="128.185.0.4" and n=="admin" and c=="rosebud") then host.grant(n,5) else host.deny() end; return nil end, permits=function() error("permission preflight failed") end, credential=function() host.deny(); return nil end}')


if __name__ == "__main__":
    contract, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    test_machine = "--test-machine" in sys.argv
    examples = Path(sys.argv[sys.argv.index("--examples") + 1]).resolve() if "--examples" in sys.argv else Path(__file__).resolve().parent.parent / "examples/packs"
    retail = []
    if "--retail" in sys.argv:
        i = sys.argv.index("--retail")
        retail = [sys.argv[i+1], str(Path(sys.argv[i+2]).resolve(strict=True))]
    with tempfile.TemporaryDirectory(prefix="hacker élite Internal Services ") as directory:
        root = Path(directory)
        variants(root, base, test_machine)
        if not retail:
            fixtures(root, base)
            for name, width, height in [("userid",220,120),("proceed",80,15),("proceed_h",80,15),("proceed_c",80,15)]:
                (root / f"graphics/{name}.tif").write_bytes(tiff(width,height,3,bytes([30,60,90])*width*height))
        result = subprocess.run([str(contract), directory, str(data), str(base),
                                 str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"), str(examples), *retail,
                                 *(["--test-machine"] if test_machine else [])],
                                cwd=directory, capture_output=True, encoding="utf-8", timeout=150, check=False)
        assert "userid-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(f"Internal Services exited {result.returncode}: {result.stderr}")
