# SPDX-License-Identifier: GPL-3.0-or-later
"""Live breach publication, selected policy, failed transactions and restart."""
from pathlib import Path
import copy
import json
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from session_security_reset import fixtures as reset_fixtures


def fixtures(root, base):
    reset_fixtures(root, base)
    model = json.loads((base / "manifest.json").read_text())
    source = behavior_script(base, "missions.generate").read_text()
    sources = {
        "breach-custom": source.replace('"trace-action") < 8', '"trace-action") < 0')
                                .replace('host.hack_incident(target, 1)', 'host.hack_incident(target, 2)')
                                .replace('host.offer_priority(id, hacker == "PLAYER")', 'host.offer_priority(id, false)'),
        "breach-declined": source.replace('computer_hacked=computer_hacked', 'computer_hacked=function()return "declined" end'),
        "breach-error": source.replace('return "created"', 'error("reset-publication-private-marker")'),
        "breach-budget": source.replace('computer_hacked=computer_hacked', 'computer_hacked=function()while true do end end'),
        "breach-news-error": source.replace('    hacked_news(target)',
            '    hacked_news(target)\n    host.hack_news_argument("details", "occurred", "news-private-marker")'),
    }
    for name, script in sources.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = "org.example.breach"
        manifest["requires"] += ["mission-generation-v15", "messageformat-v1"]
        manifest["dependencies"] = {"org.hackerelite.base": model["version"]}
        declaration = copy.deepcopy(model["behaviors"]["missions.generate"])
        declaration["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"rule": declaration}
        manifest["replacements"] = {"org.hackerelite.base:missions.generate": "rule"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(script)


def run(command):
    result = subprocess.run(command, capture_output=True, text=True, timeout=150)
    assert result.returncode == 0, result.stderr
    for value in ["reset-publication-private-marker", "reset-owner-key", "ordinary-private-key", "NAME:'", "CODE:'", "PLAYER"]:
        assert value not in result.stderr, (value, result.stderr)
    print(result.stdout, end="", flush=True)
    return result.stderr


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite live breach ") as directory:
        root = Path(directory)
        records = []
        for logging in [False, True]:
            target = root / ("logged" if logging else "quiet")
            target.mkdir()
            fixtures(target, base)
            command = [str(binary), str(data), str(base), str(target)]
            diagnostic = run([*command, "breach-logged" if logging else "breach"])
            if logging:
                assert diagnostic.count("Investigation admission committed") == 3, diagnostic
                assert "outcome=created" in diagnostic and "outcome=declined" in diagnostic
                assert "Breach evidence committed" in diagnostic and "news=skipped" in diagnostic
                assert diagnostic.count("news=published") == 2, diagnostic
                assert diagnostic.count("Breach news committed") == 2, diagnostic
            else:
                assert diagnostic == "", diagnostic
            saved = {str(p.relative_to(target)): (p.read_bytes(), p.stat().st_mtime_ns)
                     for folder in target.glob("*-saved") for p in folder.rglob("*") if p.is_file()}
            assert saved
            run([*command, "breach-restart"])
            assert saved == {str(p.relative_to(target)): (p.read_bytes(), p.stat().st_mtime_ns)
                             for folder in target.glob("*-saved") for p in folder.rglob("*") if p.is_file()}, "Breach inspection wrote storage"
            records.append({p.name: p.read_bytes() for p in target.glob("*-continued.bin")})
        assert records[0] == records[1], "Tracing changed complete world/RNG/event continuation"
