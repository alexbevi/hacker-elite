# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise selected clock policy and prepared-session clock ownership."""

import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def fixtures(root):
    sources = {
        "custom": "return {advance=function(speed,elapsed) if elapsed<=10 then return 0 end; return 7 end}",
        "silent": "return {advance=function() return 0 end}",
        "negative": "return {advance=function() return -1 end}",
        "large": "return {advance=function() return 4294967296 end}",
        "fraction": "return {advance=function() return 1.5 end}",
        "wrong": "return {advance=function() return true end}",
        "budget": "return {advance=function() while true do end end}",
        "failure": 'local n=0; return {advance=function() n=n+1; if n==1 then return 7 end; error("clock fault") end}',
        "module": 'error("clock module")',
        "host": "return {advance=function() host.save(); return 1 end}",
        "boot-gate": 'return {advance=function() error("boot gate") end}',
        "feature": "return {advance=function() return 7 end}",
        "signature": "return {advance=function() return 7 end}",
    }
    for name, source in sources.items():
        pack = root / name
        manifest = gameplay_pack(pack)
        manifest["id"] = "org.example.clock"
        if name != "feature":
            manifest["requires"].append("session-clock-v1")
        manifest["dependencies"] = {"org.hackerelite.base": "0.122.0"}
        manifest["behaviors"] = {
            "clock": {
                "script": "scripts/flow.lua",
                "exports": {
                    "advance": {
                        "function": "advance",
                        "arguments": ["integer", "integer"],
                        "result": "boolean" if name == "signature" else "integer",
                    }
                },
                "state_schema": None,
            }
        }
        manifest["replacements"] = {"org.hackerelite.base:session.clock": "clock"}
        write_json(pack / "manifest.json", manifest)
        (pack / "scripts/flow.lua").write_text(source, encoding="utf-8")


if __name__ == "__main__":
    contract, data, base = [str(Path(value).resolve()) for value in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite session clock ") as temp:
        fixtures(Path(temp))
        result = subprocess.run(
            [contract, data, base, temp],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=100,
            check=False,
        )
        assert "clock-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
