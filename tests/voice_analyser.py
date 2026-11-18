# SPDX-License-Identifier: GPL-3.0-or-later
"""Live analyser acquisition, native deadlines, file targets and C++ controls."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from desktop import fixtures
from gameplay_pack_fixture import gameplay_pack
from tiff_probe import tiff


def packs(root, base):
    model = json.loads((base / "manifest.json").read_text())
    for name, values in {
        "text": {"status.recording": "Capture de voix é..."},
        "bad-text": {"status.played": "\U0010ffff"},
    }.items():
        folder = root / name
        m = gameplay_pack(folder)
        m["dependencies"] = {"org.hackerelite.base": model["version"]}
        m["requires"].append("translations-v1")
        messages = {"voice-analyser.ui." + k: message(v) for k, v in values.items()}
        m["translations"] = [{"namespace": "org.hackerelite.base", "locale": "en",
                              "path": "locales/override.json", "replaces": list(messages)}]
        write_json(folder / "manifest.json", m)
        write_json(folder / "locales/override.json", {"format_version": 1, "locale": "en", "messages": messages})
    for name, source in {
        "custom": "return {required=function()return 3 end,advance=function(r,c,u)return math.min(r,c+2*u) end}",
        "error": 'return {required=function()error("analyser-private-marker")end,advance=function()return 0 end}',
        "bad-work": 'return {required=function()return 3 end,advance=function()error("analyser-private-marker")end}',
    }.items():
        folder = root / name
        m = gameplay_pack(folder)
        m["dependencies"] = {"org.hackerelite.base": model["version"]}
        m["requires"].append("voice-transfer-v1")
        declaration = copy.deepcopy(model["behaviors"]["tasks.voice-transfer"])
        declaration["script"] = "scripts/flow.lua"
        m["behaviors"] = {"transfer": declaration}
        m["replacements"] = {"org.hackerelite.base:tasks.voice-transfer": "transfer"}
        write_json(folder / "manifest.json", m)
        (folder / "scripts/flow.lua").write_text(source)


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite analyser ") as directory:
        root = Path(directory)
        fixtures(root, base)
        packs(root, base)
        for index, suffix in enumerate(("", "_h", "_c")):
            (root / f"graphics/software/play{suffix}.tif").write_bytes(
                tiff(15, 15, 3, bytes([50 + index * 40, 120, 50]) * 225))
            (root / f"graphics/close{suffix}.tif").write_bytes(
                tiff(13, 13, 3, bytes([60, 70 + index * 40, 120]) * 169))
        font = Path(__file__).parent / "fixtures/calendar-fallback.ttf"
        result = subprocess.run([str(binary), str(root), str(data), str(base), str(font)],
                                capture_output=True, text=True, timeout=240)
        print(result.stdout, end="")
        assert "analyser-private-marker" not in result.stdout + result.stderr
        assert result.returncode == 0, (result.returncode, result.stderr)
        restored = subprocess.run([str(binary), str(root), str(data), str(base), str(font), "restore"],
                                  capture_output=True, text=True, timeout=120)
        assert restored.returncode == 0, (restored.returncode, restored.stderr)
        if "--capture" in sys.argv:
            out = Path(sys.argv[sys.argv.index("--capture") + 1])
            out.mkdir(parents=True, exist_ok=True)
            for path in root.glob("*.bmp"):
                shutil.copyfile(path, out / path.name)
