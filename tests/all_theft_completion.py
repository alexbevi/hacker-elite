# SPDX-License-Identifier: GPL-3.0-or-later
"""Deferred ALL theft claims and atomic news/investigation publication."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from all_deletion_completion import fixtures as completion_fixtures
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    completion_fixtures(root, base)
    model = json.loads((base / "manifest.json").read_text())
    generation_feature = next(feature for feature in model["requires"] if feature.startswith("mission-generation-v"))
    generation = behavior_script(base, "missions.generate").read_text()
    first, last = generation.index("    file_completed=function"), generation.index("    money_transferred=money_transferred")
    native = generation[first:last]
    for name in ["theft-custom", "theft-declined", "theft-error", "theft-late", "theft-caught-error",
                 "theft-cache", "theft-admission", "theft-legacy-mail", "theft-omit-consequence", "theft-duplicate-consequence"]:
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["behaviors"], manifest["replacements"] = {}, {}
        def replace(target, feature, script):
            key = "rule" + str(len(manifest["behaviors"]))
            manifest["requires"].append(feature)
            declaration = copy.deepcopy(model["behaviors"][target])
            declaration["script"] = "scripts/" + key + ".lua"
            manifest["behaviors"][key] = declaration
            manifest["replacements"]["hacker-elite:" + target] = key
            (folder / declaration["script"]).write_text(script)
        if name == "theft-admission":
            source = behavior_script(base, "missions.board").read_text()
            assert source.count('host.pay(half,') == 1
            replace("missions.board", "mission-board-v6", source.replace('host.pay(half,', 'host.pay(17,', 1))
        elif name == "theft-cache":
            source = behavior_script(base, "world.mail").read_text()
            source = source.replace('outcome = host.theft_result(i)',
                'outcome = host.theft_result(i); assert(host.theft_result(i) == outcome)', 1)
            replace("world.mail", "world-mail-v12", source)
        elif name in ("theft-legacy-mail", "theft-omit-consequence", "theft-duplicate-consequence"):
            source = behavior_script(base, "world.mail").read_text()
            request = '  if host.all_file_claim and host.all_file_claim(index) then host.file_consequence(index) end'
            assert source.count(request) == 1
            if name == "theft-omit-consequence":
                source = source.replace(request, "")
            elif name == "theft-duplicate-consequence":
                source = source.replace(request, request + "\n" + request)
            replace("world.mail", "world-mail-v19" if name == "theft-legacy-mail" else "world-mail-v20", source)
        elif name == "theft-custom":
            replace("missions.all-file-theft", "all-file-theft-v1", 'return {evaluate=function() host.payment(794); return "partial" end}')
        elif name in ["theft-error", "theft-caught-error"]:
            replace("missions.all-file-theft", "all-file-theft-v1", 'return {evaluate=function() error("theft-private-marker") end}')
            if name == "theft-caught-error":
                source = behavior_script(base, "world.mail").read_text()
                source = source.replace('  process = function(event)\n',
                    '  process = function(event)\n    if event == "recipient" then pcall(host.theft_result, 0); return "processed" end\n', 1)
                replace("world.mail", "world-mail-v12", source)
        else:
            command = ('    file_completed=function() return "declined" end,\n' if name == "theft-declined" else
                native.replace('return "created"', 'error("theft-private-marker")'))
            replace("missions.generate", generation_feature, generation[:first] + command + generation[last:])
        write_json(folder / "manifest.json", manifest)


def run(binary, data, base, root, mode):
    result = subprocess.run([str(binary), str(data), str(base), str(root), mode],
        capture_output=True, text=True, timeout=300)
    assert result.returncode == 0, result.stderr
    for value in ["mail-private-marker", "theft-private-marker", "theft-private-code", "Fixt-softw", "CODE:'", "NAME:'"]:
        assert value not in result.stderr, result.stderr
    return result.stderr


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite ALL theft completion ") as directory:
        records = []
        for logging in [False, True]:
            root = Path(directory) / ("logged" if logging else "quiet")
            root.mkdir()
            fixtures(root, base)
            diagnostic = run(binary, data, base, root, "--theft-logged" if logging else "--theft")
            if logging:
                assert diagnostic.count("File-completion investigation committed") == 13, diagnostic
                assert diagnostic.count("File-completion news committed") == 12, diagnostic
                assert diagnostic.index("File-completion news committed") < diagnostic.index("File-completion investigation committed"), diagnostic
            else:
                assert not diagnostic, diagnostic
            saved = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                for folder in root.glob("*-saved") for p in folder.rglob("*") if p.is_file()}
            assert saved
            assert not run(binary, data, base, root, "--theft-restart")
            assert saved == {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                for folder in root.glob("*-saved") for p in folder.rglob("*") if p.is_file()}
            records.append({p.name: p.read_bytes() for p in root.glob("*-continued.bin")})
        assert records[0] == records[1], "Tracing changed complete ALL theft state or RNG"
        print("Default/custom ALL theft claims, partial rewards, atomic publication and fresh-process equality passed")
