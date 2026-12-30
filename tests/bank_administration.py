# SPDX-License-Identifier: GPL-3.0-or-later
"""Three-child bank administration, checked return and fresh-process continuation."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from public_service_entry import prepare
from tiff_probe import tiff
from view_fixture import record_scenario, reload_fixture, challenge_child_routes


def packs(root, base):
    reload_fixture(root, "waveform", routing=True)
    pack = root / "waveform"
    invalid = json.loads((pack / "routing.json").read_text())
    invalid["views"]["routes"]["script"] = "src/app/invalid.lua"
    write_json(pack / "bad-source.json", invalid)
    manifest = json.loads((pack / "replacement.json").read_text())
    manifest["views"]["waveform"]["script"] = "src/ui/screens/broken.lua"
    write_json(pack / "broken.json", manifest)
    (pack / "src/ui/screens/broken.lua").write_text("""
return {
  open = function() return "trial" end,
  handle = function() return "" end,
  compose = function()
    host.gradient("trial", 30, 200, 100, 50, 0x000000, 0x000000, 0xffffff, "", "")
    host.sample_plot(50, 40, 0.1, 0.1, 0.0, 0.0, 0.0, 1.0)
    host.indicator("trial_match", 30, 275, 100, 20, "check", "",
                   "hacker-elite:remote.voice.denied", "",
                   "hacker-elite:remote.voice.granted", "absent.tif")
    return "form"
  end,
}
""")

    no_plot = json.loads((pack / "replacement.json").read_text())
    view_dir = pack / "src/ui/screens"
    source = (view_dir / "waveform.lua").read_text()
    no_plot["views"]["waveform"]["script"] = "src/ui/screens/no_plot.lua"
    write_json(pack / "no-plot.json", no_plot)
    (view_dir / "no_plot.lua").write_text("\n".join(
        line for line in source.splitlines() if "host.sample_plot(" not in line and "host.plot_baseline(" not in line
    ) + "\n")

    model = json.loads((base / "manifest.json").read_text())
    folder = root / "custom"
    manifest = gameplay_pack(folder)
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].extend(["voice-identification-v1", "high-security-v3"])
    manifest["behaviors"] = {}
    manifest["replacements"] = {}
    for target, source in {
        "world.high-security": behavior_script(base, "world.high-security").read_text().replace(
            'host.require("password", 10)\n        if family == "bank" then host.require("voice", 10) end',
            'if family == "bank" then host.require("voice", 10) end\n        host.require("password", 10)'),
        "world.voice-identification": 'return {authenticate=function(name) if name=="Speaker" then host.grant("Lua voice",7) else host.deny() end;return nil end}',
    }.items():
        key = target.removeprefix("world.")
        declaration = copy.deepcopy(model["behaviors"][target])
        declaration["script"] = f"scripts/{key}.lua"
        manifest["behaviors"][key] = declaration
        manifest["replacements"]["hacker-elite:" + target] = key
        (folder / declaration["script"]).parent.mkdir(parents=True, exist_ok=True)
        (folder / declaration["script"]).write_text(source)
    write_json(folder / "manifest.json", manifest)
    declaration = copy.deepcopy(model["behaviors"]["records.bank-access"])
    declaration["script"] = "scripts/bank-access.lua"
    manifest["requires"].append("bank-record-access-v1")
    manifest["behaviors"]["bank-access"] = declaration
    manifest["replacements"]["hacker-elite:records.bank-access"] = "bank-access"
    (folder / declaration["script"]).write_text('return {permits=function() return "access-denied" end}')
    write_json(folder / "manifest.json", manifest)
    folder = root / "denied"
    manifest = gameplay_pack(folder)
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].append("world-authentication-v10")
    declaration = copy.deepcopy(model["behaviors"]["world.authentication"])
    declaration["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"authentication": declaration}
    manifest["replacements"] = {"hacker-elite:world.authentication": "authentication"}
    write_json(folder / "manifest.json", manifest)
    source = behavior_script(base, "world.authentication").read_text().replace(
        "permits = function(address, name, security, operation)",
        'permits = function(address, name, security, operation)\n        if operation == "logs.read" then return false end')
    (folder / "scripts/flow.lua").write_text(source)
    folder = root / "bad-parent"
    manifest = gameplay_pack(folder)
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].append("high-security-v3")
    declaration = copy.deepcopy(model["behaviors"]["world.high-security"])
    declaration["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"parent": declaration}
    manifest["replacements"] = {"hacker-elite:world.high-security": "parent"}
    write_json(folder / "manifest.json", manifest)
    source = behavior_script(base, "world.high-security").read_text().replace(
        "satisfied = satisfied,",
        'satisfied = function(kind,security) if security ~= 10 then error("bank-private-marker") end; return false end,')
    (folder / "scripts/flow.lua").write_text(source)
    for name, key in (("bad-final", "public-service.bank.admin.subtitle"),):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].append("translations-v1")
        manifest["translations"] = [{"namespace": "hacker-elite", "locale": "en",
                                     "path": "locales/override.json", "replaces": [key]}]
        write_json(folder / "manifest.json", manifest)
        write_json(folder / "locales/override.json", {"format_version": 1, "locale": "en", "messages": {key: message("\U0010ffff")}})

    for name in ("records-denied", "record-log-error", "commit-log-error", "proxy-records", "allow-proxy"):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["behaviors"] = {}
        manifest["replacements"] = {}
        if name == "records-denied":
            target, feature = "world.authentication", "world-authentication-v10"
            source = behavior_script(base, "world.authentication").read_text().replace(
                "permits = function(address, name, security, operation)",
                'permits = function(address, name, security, operation)\n        if operation == "records.read" then return false end')
        elif name in ("record-log-error", "commit-log-error"):
            target, feature = "world.access-logs", "access-logs-v5"
            operation = "records" if name == "record-log-error" else "record_commit"
            source = behavior_script(base, "world.access-logs").read_text()
            marker = f"{operation} = {operation}"
            replacement = f'{operation} = function(...) {operation}(...); error("bank-private-marker") end'
            assert marker in source
            source = source.replace(marker, replacement)
        else:
            target, feature = "records.bank-access", "bank-record-access-v1"
            source = 'return {permits=function(operation,security,proxy) return "allowed" end}' if name == "allow-proxy" else behavior_script(base, "records.bank-access").read_text()
        manifest["requires"].append(feature)
        declaration = copy.deepcopy(model["behaviors"][target]); declaration["script"] = "scripts/flow.lua"
        if target == "world.access-logs":
            declaration["exports"].pop("console")
            declaration["exports"].pop("file_row")
        manifest["behaviors"]["selected"] = declaration
        manifest["replacements"]["hacker-elite:" + target] = "selected"
        (folder / declaration["script"]).write_text(source)
        write_json(folder / "manifest.json", manifest)
    folder = root / "bad-records"
    manifest = gameplay_pack(folder); manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].append("translations-v1")
    manifest["translations"] = [{"namespace":"hacker-elite","locale":"en","path":"locales/override.json","replaces":["remote.bank-records.subtitle"]}]
    write_json(folder / "manifest.json",manifest)
    write_json(folder / "locales/override.json",{"format_version":1,"locale":"en","messages":{"remote.bank-records.subtitle":message("\U0010ffff")}})


if __name__ == "__main__":
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite bank administration ") as directory:
        root = Path(directory)
        record_scenario(root)
        prepare(root, base)
        shutil.copyfile(Path(__file__).parent / "lua/scenarios/voice.lua", root / "voice.lua")
        packs(root, base)
        challenge_child_routes(root, base, "bank", "password")
        for name in ("accessdenied", "accessgranted"):
            color = [140, 0, 0] if name == "accessdenied" else [0, 140, 0]
            (root / f"graphics/{name}.tif").write_bytes(tiff(100, 20, 3, bytes(color) * 2000))
        (root / "graphics/software/dec.tif").write_bytes(tiff(20, 15, 3, bytes([20, 120, 200]) * 300))
        (root / "graphics/software/log.tif").write_bytes(tiff(20, 15, 3, bytes([20, 180, 80]) * 300))
        for index, suffix in enumerate(("", "_h", "_c")):
            for name, width, height in (("proceed", 80, 15), ("software/play", 15, 15)):
                (root / f"graphics/{name}{suffix}.tif").write_bytes(
                    tiff(width, height, 3, bytes([50, 80 + index * 50, 130]) * width * height))
        font = Path(__file__).parent / "fixtures/calendar-fallback.ttf"
        modes = ([], ["restore"], ["records-restore"])
        if "--case" in sys.argv:
            modes = (["--case", sys.argv[sys.argv.index("--case") + 1]],)
        for mode in modes:
            before = {str(p.relative_to(root)):(p.read_bytes(),p.stat().st_mtime_ns) for home in root.glob("*-records") for p in home.iterdir() if p.is_file()}
            result = subprocess.run([str(binary), str(root), str(data), str(base), str(font), *mode],
                                    capture_output=True, text=True, timeout=300)
            assert "bank-private-marker" not in result.stdout + result.stderr
            assert "bank-private-secret" not in result.stdout + result.stderr
            assert "private-bank-password" not in result.stdout + result.stderr
            assert "Must not edit" not in result.stdout + result.stderr
            assert result.returncode == 0, (result.returncode, result.stderr)
            if mode == ["records-restore"]:
                assert before == {str(p.relative_to(root)):(p.read_bytes(),p.stat().st_mtime_ns) for home in root.glob("*-records") for p in home.iterdir() if p.is_file()}, "Record restore rewrote captured files"
            print(result.stdout, end="")
        if "--capture" in sys.argv:
            out = Path(sys.argv[sys.argv.index("--capture") + 1])
            out.mkdir(parents=True, exist_ok=True)
            for image in root.glob("*.bmp"):
                shutil.copyfile(image, out / image.name)
