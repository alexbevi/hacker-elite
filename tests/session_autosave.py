# SPDX-License-Identifier: GPL-3.0-or-later
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from desktop import behavior_pack
from login_restore import fixtures as restore_fixtures


def fixtures(root, base):
    restore_fixtures(root, base)
    for name, source in {
        "off": "return {due=function() return false end}",
        "fast": "return {due=function(elapsed) return elapsed>2 end}",
        "retained": "local n=0; return {due=function() n=n+1; return n==2 end}",
        "wrong": "return {due=function() return 1 end}",
        "error": 'return {due=function() error("selected autosave failed") end}',
        "budget": "return {due=function() while true do end end}",
        "module": "host.save(); return {due=function() return false end}",
        "feature": "return {due=function() return true end}",
    }.items():
        target = root / ("autosave-" + name)
        manifest = behavior_pack(
            target,
            "org.hackerelite.base:session.autosave",
            "session-autosave-v1",
            {"due": ["integer"]},
            source,
        )
        manifest["id"] = "org.example.autosave"
        manifest["behaviors"]["flow"]["exports"]["due"]["result"] = "boolean"
        if name == "feature":
            manifest["requires"].remove("session-autosave-v1")
        write_json(target / "manifest.json", manifest)


if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite autosave ") as temp:
        fixtures(Path(temp), Path(base))
        result = subprocess.run(
            [
                contract,
                temp,
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
            ],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=180,
            check=False,
        )
        assert "autosave-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
