# SPDX-License-Identifier: GPL-3.0-or-later
"""ALL deletion claims, native completion admission and atomic saved publication."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from archive_probe import archive
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    dataset = root / "dataset"
    dataset.mkdir()
    gateway = (b"Columns\nnumgateways 1\nGateway ALPHA       \n0 4 4 0 2 7 200 200 Test\n"
               b"cpu 1 2 3 4 5 6 7 8\nmem 1 2 3 4 5 6 7 8\nsec 1 2 3 4\nmodem 1 2\npower 3 4\n")
    for name in ["data", "graphics", "loading", "sounds", "music", "fonts"]:
        entries = [("data/wordlist.txt", b"amber birch cedar dawn ember\n"),
                   ("data/gatewaydefs.txt", gateway)] if name == "data" else []
        (dataset / f"{name}.dat").write_bytes(archive(entries))
    model = json.loads((base / "manifest.json").read_text())
    generation = next(feature for feature in model["requires"] if feature.startswith("mission-generation-v"))
    source = behavior_script(base, "missions.generate").read_text()
    start, end = source.index("    file_completed=function"), source.index("    money_transferred=money_transferred")
    scripts = {
        "all-custom": source.replace('host.offer_priority(id, hacker == "PLAYER")', 'host.offer_priority(id, false)'),
        "all-declined": source[:start] + '    file_completed=function() return "declined" end,\n' + source[end:],
        "all-error": source.replace('trace_hacker(date, host.completed_target(), hacker)',
            'trace_hacker(date, host.completed_target(), hacker); error("mail-private-marker")'),
        "all-budget": source[:start] + '    file_completed=function() while true do end end,\n' + source[end:],
        "all-host": source[:start] + '    file_completed=function() return host.hack_recent() end,\n' + source[end:],
    }
    for name, script in scripts.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = "org.example.all-deletion"
        manifest["requires"] += [generation, "messageformat-v1"]
        manifest["dependencies"] = {"org.hackerelite.base": model["version"]}
        declaration = copy.deepcopy(model["behaviors"]["missions.generate"])
        declaration["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"generation": declaration}
        manifest["replacements"] = {"org.hackerelite.base:missions.generate": "generation"}
        if name == "all-custom":
            manifest["requires"].append("file-delete-mission-v2")
            deletion = copy.deepcopy(model["behaviors"]["missions.file-delete"])
            deletion["script"] = "scripts/deletion.lua"
            manifest["behaviors"]["deletion"] = deletion
            manifest["replacements"]["org.hackerelite.base:missions.file-delete"] = "deletion"
            (folder / "scripts/deletion.lua").write_text(behavior_script(base, "missions.file-delete").read_text()
                .replace('(kind == 3 or kind == 6)', 'kind == 42'))
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(script)


def run(binary, data, base, root, mode):
    result = subprocess.run([str(binary), str(data), str(base), str(root), mode],
        capture_output=True, text=True, timeout=180)
    assert result.returncode == 0, result.stderr
    for value in ["mail-private-marker", "PLAYER", "CODE:'", "NAME:'"]:
        assert value not in result.stderr, result.stderr
    return result.stderr


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite ALL completion ") as directory:
        records = []
        for logging in [False, True]:
            root = Path(directory) / ("logged" if logging else "quiet")
            root.mkdir()
            fixtures(root, base)
            diagnostic = run(binary, data, base, root, "--all-logged" if logging else "--all")
            if logging:
                assert diagnostic.count("File-completion investigation committed") == 5, diagnostic
                assert diagnostic.count("outcome=created") == 4 and "outcome=declined" in diagnostic, diagnostic
                assert diagnostic.count("Investigation admission committed") == 1, diagnostic
                assert diagnostic.count("Deletion news committed") == 1, diagnostic
                assert diagnostic.index("Investigation admission committed") < diagnostic.index("Deletion news committed"), diagnostic
                assert diagnostic.index("File-completion investigation committed") < diagnostic.index("Investigation admission committed"), diagnostic
            else:
                assert not diagnostic, diagnostic
            saved = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                     for folder in root.glob("*-saved") for p in folder.rglob("*") if p.is_file()}
            assert saved
            assert not run(binary, data, base, root, "--all-restart")
            assert saved == {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                             for folder in root.glob("*-saved") for p in folder.rglob("*") if p.is_file()}
            records.append({p.name: p.read_bytes() for p in root.glob("*-continued.bin")})
        assert records[0] == records[1], "Tracing changed complete ALL completion state or RNG"
        print("Default/custom ALL deletion completion, native caller separation, rollback and fresh-process equality passed")
